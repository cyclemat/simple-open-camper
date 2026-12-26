// Dometic-Kuehlschrank am CI-BUS – siehe dometic_cibus.h und docs/protokolle/cibus.md
//
// LIN 19200 Baud 8N1, erweiterte Pruefsumme (LIN 2.x, PID mitgerechnet).
// Rahmen 0x0C (PID 0x4C), Antwort 8 Byte vom Kuehlschrank:
//   RC10 / RCL10.4 (Kompressor):
//     D0 Bit 0–1 Versorgung (0 230 V, 1 24 V, 2 12 V), Bit 3–4 Betriebsart (0 Normal, 2 Silent, 3 Turbo),
//        Bit 5 immer 1, Bit 6 Kompressor laeuft
//     D1 Kuehlstufe 1–5   D2 Bit 5 Tuer offen   D3 Bit 2/3 Luefter 1/2 vorhanden
//     D6 Bit 0–6 Fehlercode (Bit 7 immer 1)   D7 Bit 7 eingeschaltet, Bit 2–4 Uebernahme-/Aenderungsmerker
//   RM/RML 10.4T (Absorber):
//     B0 Energie (9 Auto Gas, 11 Gas, 21 12 V, 25 Auto 230 V, 31 230 V), B1 Kuehlstufe, B3 Fehler
//     (6 = 12-V-Leitung getrennt, 50 = kein Gas), B4 Bit 4 (0x10) Tuer offen
// Rahmen 0x0B (PID 0x8B) vom Master an den RC10: D0 = 0x20 | Betriebsart<<3 | Versorgung, D1 = Stufe, D2 = 0x80,
//   D3–D6 = 0, D7 = an<<7 | Uebernahme (0x0C). Ablauf: zweimal mit Uebernahme-Merker, dann ohne; danach am Zustand
//   pruefen, ob der Kuehlschrank es uebernommen hat (sonst bis zu dreimal wiederholen).
// Ohne Master zeigt der Kuehlschrank "W04". Die Innentemperatur steht in keinem bekannten Rahmen.
#include "app_config.h"
#include "dometic_cibus.h"
#if WITH_CIBUS
#include <Arduino.h>
#include <math.h>
#include <mutex>
#include <string.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint8_t ID_CMD = 0x0B, ID_STATUS = 0x0C;
const uint8_t SYNC = 0x0C;   // Uebernahme-Merker in D7 (toluen-kodekrets; Morett85 nur 0x08)
const uint32_t POLL_MS = 1000, LISTEN_MS = 3000, LOST_MS = 30000, OTHER_MASTER_MS = 15000;

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
uart_port_t s_uart = UART_NUM_1;
int s_rx = -1, s_tx = -1, s_en = -1;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
bool s_running = false;
uint8_t s_dev = CI_DOMETIC_RC;
bool s_ctl = false;

struct St {
  bool has = false;
  uint8_t d[8] = {};
  uint32_t ms = 0;
  uint32_t other_ms = 0;   // zuletzt einen fremden Master gesehen
  bool master = false;     // Panel fragt selbst ab
  uint8_t fails = 0;       // unbeantwortete Abfragen in Folge
} s_st;

struct Cmd {
  bool pend = false;
  bool on = false;
  uint8_t level = 3, mode = 0;
} s_cmd;
std::string s_note;   // Ergebnis des letzten Befehls (leer = ok)

uint8_t pid_of(uint8_t id) {
  id &= 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return id | (p0 << 6) | (p1 << 7);
}
uint8_t sum(uint8_t start, const uint8_t *d, size_t n) {
  unsigned s = start;
  for (size_t i = 0; i < n; i++) {
    s += d[i];
    if (s >= 256) s -= 255;
  }
  return (uint8_t)~s;
}
bool sum_ok(uint8_t id, const uint8_t *d, uint8_t ck) { return ck == sum(pid_of(id), d, 8) || ck == sum(0, d, 8); }

bool fresh() { return s_st.has && millis() - s_st.ms < LOST_MS; }

void take(const uint8_t *d, bool own) {
  Lock l;
  if (!s_st.has || memcmp(s_st.d, d, 8)) s_ver++;
  memcpy(s_st.d, d, 8);
  s_st.has = true;
  s_st.ms = millis();
  if (!own) s_st.other_ms = millis();
}

void send_break() {
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uart_set_baudrate(s_uart, 9600);   // 0x00 mit halber Baudrate = 18 Bit dominant
  const uint8_t z = 0;
  uart_write_bytes(s_uart, (const char *)&z, 1);
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uart_set_baudrate(s_uart, 19200);
  delayMicroseconds(200);
  uart_flush_input(s_uart);
}

// Kopf senden (Break, 0x55, PID) und die Antwort des Kuehlschranks einsammeln
bool poll(uint8_t out[8]) {
  const uint8_t h[2] = {0x55, pid_of(ID_STATUS)};
  uart_flush_input(s_uart);
  send_break();
  uart_write_bytes(s_uart, (const char *)h, 2);
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uint8_t b[32];
  int n = 0;
  int64_t until = esp_timer_get_time() + 30000;
  while (n < (int)sizeof(b) && esp_timer_get_time() < until) {
    int r = uart_read_bytes(s_uart, b + n, sizeof(b) - n, pdMS_TO_TICKS(5));
    if (r > 0) n += r;
    for (int i = 0; i + 11 <= n; i++)
      if (b[i] == 0x55 && b[i + 1] == h[1] && sum_ok(ID_STATUS, b + i + 2, b[i + 10])) {
        memcpy(out, b + i + 2, 8);
        return true;
      }
  }
  return false;
}

// Rahmen mit Daten vom Master senden (Break, 0x55, PID, 8 Byte, erweiterte Pruefsumme)
void send_frame(uint8_t id, const uint8_t d[8]) {
  uint8_t f[11];
  f[0] = 0x55;
  f[1] = pid_of(id);
  memcpy(f + 2, d, 8);
  f[10] = sum(f[1], d, 8);
  send_break();
  uart_write_bytes(s_uart, (const char *)f, sizeof(f));
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(30));
  delayMicroseconds(800);
  uart_flush_input(s_uart);   // eigenes Echo verwerfen
}

// Mithoeren: Zustand (0x55 4C …) uebernehmen; fremde Befehle (0x55 8B …) zeigen einen anderen Master an
void listen(uint32_t ms) {
  static uint8_t b[64];
  static int n = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < ms && !s_stop) {
    int r = uart_read_bytes(s_uart, b + n, sizeof(b) - n, pdMS_TO_TICKS(20));
    if (r <= 0) continue;
    n += r;
    int i = 0;
    for (; i + 11 <= n; i++) {
      if (b[i] != 0x55) continue;
      if (b[i + 1] == pid_of(ID_STATUS) && sum_ok(ID_STATUS, b + i + 2, b[i + 10])) {
        take(b + i + 2, false);
        i += 10;
      } else if (b[i + 1] == pid_of(ID_CMD) && sum_ok(ID_CMD, b + i + 2, b[i + 10])) {
        Lock l;
        s_st.other_ms = millis();
        i += 10;
      }
    }
    int keep = n - i;
    if (keep > 10) keep = 10;
    memmove(b, b + n - keep, keep);
    n = keep;
  }
}

// RC10: stimmt der gemeldete Zustand mit dem Befehl ueberein?
bool matches(const uint8_t *d, const Cmd &c) {
  bool on = d[7] & 0x80;
  if (on != c.on) return false;
  if (!c.on) return true;
  return d[1] == c.level && ((d[0] >> 3) & 3) == c.mode;
}

void run_cmd() {
  Cmd c;
  uint8_t supply;
  {
    Lock l;
    c = s_cmd;
    supply = s_st.d[0] & 0x03;
  }
  uint8_t f[8] = {(uint8_t)(0x20 | (c.mode << 3) | supply), c.level, 0x80, 0, 0, 0, 0, (uint8_t)(c.on ? 0x80 : 0)};
  bool ok = false;
  for (int attempt = 0; attempt < 3 && !ok && !s_stop; attempt++) {
    f[7] = (uint8_t)((c.on ? 0x80 : 0) | SYNC);
    send_frame(ID_CMD, f);
    vTaskDelay(pdMS_TO_TICKS(50));
    send_frame(ID_CMD, f);
    vTaskDelay(pdMS_TO_TICKS(50));
    f[7] = c.on ? 0x80 : 0;
    send_frame(ID_CMD, f);
    for (int i = 0; i < 6 && !ok && !s_stop; i++) {   // bis 1,5 s auf die Uebernahme warten
      vTaskDelay(pdMS_TO_TICKS(250));
      uint8_t d[8];
      if (poll(d)) {
        take(d, true);
        ok = matches(d, c);
      }
    }
  }
  Lock l;
  // Hat jemand waehrenddessen einen neuen Befehl gegeben, bleibt der stehen
  if (s_cmd.pend && s_cmd.on == c.on && s_cmd.level == c.level && s_cmd.mode == c.mode) s_cmd.pend = false;
  s_note = ok ? "" : tr("Kühlschrank hat den Befehl nicht übernommen");
  if (!ok) log_w("Dometic CI-BUS: Befehl nicht übernommen (an %d, Stufe %u, Betriebsart %u)", c.on, c.level, c.mode);
  s_ver++;
}

void task(void *) {
  listen(LISTEN_MS);
  uint32_t last = 0;
  while (!s_stop) {
    bool other, pend;
    {
      Lock l;
      other = s_st.other_ms && millis() - s_st.other_ms < OTHER_MASTER_MS;
      if (s_st.master == other) {
        s_st.master = !other;
        s_ver++;
        log_i("Dometic CI-BUS: %s", other ? "anderer Master am Bus – nur mithören" : "Panel ist Master");
      }
      pend = s_cmd.pend;
    }
    if (!other) {
      if (pend && s_ctl && s_dev == CI_DOMETIC_RC) {
        run_cmd();
        last = millis();
      } else if (millis() - last >= POLL_MS) {
        last = millis();
        uint8_t d[8];
        if (poll(d)) {
          take(d, true);
          Lock l;
          s_st.fails = 0;
        } else if ([] { Lock l; return ++s_st.fails >= 5; }()) {   // Leitung haengt? Pins neu setzen (wie Morett85)
          { Lock l; s_st.fails = 0; }
          uart_set_pin(s_uart, s_tx, s_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
          if (s_rx >= 0) gpio_pullup_en((gpio_num_t)s_rx);
          uart_flush_input(s_uart);
        }
      }
    } else if (pend) {
      Lock l;
      s_cmd.pend = false;
      s_note = tr("Ein anderes Bedienteil ist Master – Schalten geht nur ohne");
      s_ver++;
    }
    listen(100);
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
const char *mode_name(uint8_t m) { return m == 2 ? "Silent" : m == 3 ? "Turbo" : m == 0 ? "Normal" : "?"; }
const char *supply_name(uint8_t s) { return s == 0 ? "230 V" : s == 1 ? "24 V" : s == 2 ? "12 V" : "?"; }
std::string rc_err(uint8_t e) {
  char b[48];
  const char *t = e == 4 ? tr("kein CI-Master") : e == 10 ? tr("Tür länger als 2 min offen") : "";
  const char *pre = (e == 3 || e >= 32) ? "E" : "W";
  snprintf(b, sizeof(b), "%s%02u%s%s", pre, e, *t ? " " : "", t);
  return b;
}
const char *rm_energy(uint8_t b) {
  switch (b) {
    case 9: return "Auto Gas";
    case 11: return "Gas";
    case 21: return "12 V";
    case 25: return "Auto 230 V";
    case 31: return "230 V";
    default: return nullptr;
  }
}
std::string rm_err(uint8_t e) {
  if (e == 6) return tr("12-V-Leitung getrennt");
  if (e == 50) return tr("Kein Gas");
  return std::string(tr("Störung")) + " " + std::to_string(e);
}

std::vector<SatPoint> dc_points() {
  std::vector<SatPoint> r;
  r.reserve(8);   // add() gibt eine Referenz zurueck – kein Umkopieren
  Lock l;
  if (!s_running) return r;
  const uint8_t *d = s_st.d;
  const bool ok = fresh();
  const bool rc = s_dev == CI_DOMETIC_RC;
  const bool ctl = rc && s_ctl && s_st.master;
  auto add = [&](SatPointKind k, uint8_t idx, const std::string &name, uint8_t cls, const char *unit, float v, bool on) -> SatPoint & {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && (k == SP_INPUT || k == SP_SWITCH || !isnan(v));
    p.value = v;
    p.on = on;
    p.age_s = s_st.ms ? (int32_t)((millis() - s_st.ms) / 1000) : -1;
    if (!ok) p.status = s_st.has ? tr(TXT_SAT_OFFLINE) : tr("Kein Kühlschrank am Bus");
    r.push_back(p);
    return r.back();
  };
  if (rc) {
    const bool on = ok && (d[7] & 0x80);
    const uint8_t err = d[6] & 0x7F;
    SatPoint &p = add(ctl ? SP_SWITCH : SP_INPUT, 1, tr("Kühlschrank"), SC_ONOFF, "", on ? 1 : 0, on);
    if (ctl) p.confirm_off = true;
    if (ok) {
      p.status = std::string(tr("Versorgung:")) + " " + supply_name(d[0] & 3) + " · " + tr(mode_name((d[0] >> 3) & 3));
      if (!s_st.master) p.status += std::string(" · ") + tr("nur mithören");
      if (!s_note.empty()) p.status += " · " + s_note;
    }
    SatPoint &e = add(SP_INPUT, 2, tr("Kühlschrank Störung"), SC_BINARY, "", ok && err ? 1 : 0, ok && err);
    if (ok && err) e.status = rc_err(err);
    const bool comp = ok && (d[0] & 0x40);
    add(SP_INPUT, 3, tr("Kompressor läuft"), SC_ONOFF, "", comp ? 1 : 0, comp);
    const bool door = ok && (d[2] & 0x20);
    add(SP_INPUT, 4, tr("Kühlschranktür offen"), SC_BINARY, "", door ? 1 : 0, door);
    SatPoint &lv = add(SP_ANALOG, 1, tr("Kühlstufe"), SC_NONE, "", ok && d[1] >= 1 && d[1] <= 5 ? (float)d[1] : NAN, false);
    if (ctl) lv.ctl = SPC_NUMBER;
    SatPoint &md = add(SP_ANALOG, 2, tr("Betriebsart"), SC_NONE, "", NAN, false);
    md.ctl = ctl ? SPC_SELECT : SPC_TEXT;
    if (ok) {
      md.ok = true;
      md.status = tr(mode_name((d[0] >> 3) & 3));
    }
  } else {
    const char *en = rm_energy(d[0]);
    const bool on = ok && d[0] != 0;
    SatPoint &p = add(SP_INPUT, 1, tr("Kühlschrank"), SC_ONOFF, "", on ? 1 : 0, on);
    if (ok) {
      char hx[8];
      snprintf(hx, sizeof(hx), "0x%02X", d[0]);
      p.status = std::string(tr("Energie:")) + " " + (en ? tr(en) : hx);
      if (!s_st.master) p.status += std::string(" · ") + tr("nur mithören");
    }
    SatPoint &e = add(SP_INPUT, 2, tr("Kühlschrank Störung"), SC_BINARY, "", ok && d[3] ? 1 : 0, ok && d[3]);
    if (ok && d[3]) e.status = rm_err(d[3]);
    const bool door = ok && (d[4] & 0x10);
    add(SP_INPUT, 4, tr("Kühlschranktür offen"), SC_BINARY, "", door ? 1 : 0, door);
    add(SP_ANALOG, 1, tr("Kühlstufe"), SC_NONE, "", ok && d[1] >= 1 && d[1] <= 5 ? (float)d[1] : NAN, false);
  }
  return r;
}
uint32_t dc_version() { return s_ver; }

// Befehl vormerken (der Task sendet ihn). Ausgangspunkt ist der zuletzt gemeldete bzw. noch offene Zustand.
bool queue(int on, int level, int mode, std::string *err) {
  Lock l;
  const char *e = nullptr;
  if (!s_running || s_dev != CI_DOMETIC_RC) e = "Dieser Kühlschrank lässt sich nicht schalten";
  else if (!s_ctl) e = "Schalten ist für den Kühlschrank nicht erlaubt (Gas/Heizung → CI-BUS)";
  else if (!s_st.master) e = "Ein anderes Bedienteil ist Master – Schalten geht nur ohne";
  else if (!fresh()) e = "Zustand des Kühlschranks noch nicht gelesen";
  if (e) {
    if (err) *err = tr(e);
    return false;
  }
  if (!s_cmd.pend) {
    s_cmd.on = s_st.d[7] & 0x80;
    s_cmd.level = s_st.d[1] >= 1 && s_st.d[1] <= 5 ? s_st.d[1] : 3;
    s_cmd.mode = (s_st.d[0] >> 3) & 3;
    if (s_cmd.mode == 1) s_cmd.mode = 0;
  }
  if (on >= 0) s_cmd.on = on;
  if (level >= 1) s_cmd.level = (uint8_t)level;
  if (mode >= 0) s_cmd.mode = (uint8_t)mode;
  s_cmd.pend = true;
  s_note.clear();
  s_ver++;
  return true;
}
bool dc_sw(uint8_t idx, bool on, std::string *err) {
  if (idx != 1) return false;
  return queue(on ? 1 : 0, -1, -1, err);
}
const char *const MODES[3] = {"Normal", "Silent", "Turbo"};
const uint8_t MODE_VAL[3] = {0, 2, 3};
bool dc_ctl(SatPointKind k, uint8_t idx, PointCtl &out) {
  if (k != SP_ANALOG || (idx != 1 && idx != 2)) return false;
  Lock l;
  if (!s_running || s_dev != CI_DOMETIC_RC || !s_ctl || !s_st.master) return false;
  out.settable = fresh();
  if (idx == 1) {
    out.ctl = SPC_NUMBER;
    out.value = fresh() ? (float)(s_cmd.pend ? s_cmd.level : s_st.d[1]) : NAN;
    out.vmin = 1;
    out.vmax = 5;
    out.step = 1;
  } else {
    out.ctl = SPC_SELECT;
    for (const char *m : MODES) out.opts.push_back(tr(m));
    out.text = tr(mode_name(s_cmd.pend ? s_cmd.mode : (s_st.d[0] >> 3) & 3));
  }
  return true;
}
bool dc_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  if (k != SP_ANALOG || what != 'v') return false;
  if (idx == 1) {
    char *end = nullptr;
    float v = strtof(value.c_str(), &end);
    if (end == value.c_str() || isnan(v) || v < 0.5f || v > 5.5f) {
      if (err) *err = tr("Kühlstufe 1 bis 5");
      return false;
    }
    return queue(-1, (int)lroundf(v), -1, err);
  }
  if (idx == 2) {
    for (int i = 0; i < 3; i++)
      if (value == MODES[i] || value == tr(MODES[i])) return queue(-1, -1, MODE_VAL[i], err);
    if (err) *err = tr("Wert außerhalb des Bereichs");
    return false;
  }
  return false;
}
const PtExt DC_EXT = {DOMETIC_CI_SAT_ID, "Dometic (CI-BUS)", dc_points, dc_version, dc_sw, nullptr, dc_ctl, dc_cmd};

}   // namespace

void dometic_ci_register() { pt_ext_add(&DC_EXT); }

bool dometic_ci_start(const CiCfg &c) {
  dometic_ci_stop();
  s_uart = (uart_port_t)c.uart;
  if (c.en >= 0) {
    gpio_reset_pin((gpio_num_t)c.en);
    gpio_set_direction((gpio_num_t)c.en, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)c.en, 1);
  }
  uart_config_t cfg = {};
  cfg.baud_rate = 19200;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install(s_uart, 256, 0, 0, nullptr, 0) != ESP_OK) return false;
  if (uart_param_config(s_uart, &cfg) != ESP_OK || uart_set_pin(s_uart, c.tx, c.rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    uart_driver_delete(s_uart);
    return false;
  }
  if (c.rx >= 0) gpio_pullup_en((gpio_num_t)c.rx);
  uart_set_rx_full_threshold(s_uart, 1);
  uart_set_rx_timeout(s_uart, 1);
  s_rx = c.rx;
  s_tx = c.tx;
  s_en = c.en;
  {
    Lock l;
    s_st = St();
    s_cmd = Cmd();
    s_note.clear();
    s_dev = c.dev;
    s_ctl = c.ctl && c.dev == CI_DOMETIC_RC;
    s_running = true;
    s_ver++;
  }
  s_stop = false;
  xTaskCreate(task, "dometic_ci", 3072, nullptr, 5, &s_task);
  log_i("Dometic CI-BUS: %s auf UART%d (RX %d, TX %d)%s", c.dev == CI_DOMETIC_RC ? "RC10" : "RM/RML", c.uart, c.rx, c.tx,
        s_ctl ? ", Schalten erlaubt" : "");
  return true;
}

void dometic_ci_stop() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 100 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  uart_driver_delete(s_uart);
  for (int p : {s_rx, s_tx, s_en})
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
  s_rx = s_tx = s_en = -1;
  Lock l;
  s_running = false;
  s_ver++;
}

std::string dometic_ci_info() {
  Lock l;
  if (!s_running) return "";
  if (!s_st.has) return s_st.master ? tr("Panel ist Master – noch keine Antwort vom Kühlschrank") : tr("Höre mit …");
  char b[96];
  const uint8_t *d = s_st.d;
  snprintf(b, sizeof(b), "0x0C: %02X %02X %02X %02X %02X %02X %02X %02X · %s · %lu s", d[0], d[1], d[2], d[3], d[4], d[5], d[6],
           d[7], s_st.master ? "Master" : tr("nur mithören"), (unsigned long)((millis() - s_st.ms) / 1000));
  return b;
}

#endif
