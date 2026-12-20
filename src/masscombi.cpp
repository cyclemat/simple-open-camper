// Mastervolt Mass Combi am seriellen Anschluss QRS232 – siehe masscombi.h und docs/protokolle/mastervolt_qrs232.md.
// BETA, an keinem Geraet getestet. NUR LESEN.
#include "app_config.h"
#include "panel_pins.h"
#include "masscombi.h"
#include "btmod.h"
#if WITH_MASSCOMBI
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <string.h>
#include <vector>
#include "driver/gpio.h"
#include "soc/soc_caps.h"
#include "serport.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"
// andere Kabel-Module fuer die Belegungspruefung
#include "gps.h"
#include "lin_heat.h"
#include "hobby.h"
#include "votronic.h"
#include "meshtastic.h"
#include "modem.h"
#include "nbus.h"
#include "zb_direct.h"

namespace {
std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

const uint32_t MC_BAUD = 19200;
const uint32_t POLL_MS = 5000;       // eine Runde (vier Anfragen) alle 5 s
const uint32_t REPLY_MS = 500;
const uint32_t STALE_MS = 30000;
// Die EINZIGEN Register, die das Panel je anfragt. Andere Register koennen am Geraet schalten (0x32 schaltet bei
// jeder Uebertragung) – deshalb gibt es hier keinen Weg, ein beliebiges Register zu senden.
const uint8_t REGS[4] = {0x24, 0x25, 0x37, 0x38};
enum { R_BATT = 0, R_LED = 1, R_ACIN = 2, R_ACOUT = 3 };

McCfg s_cfg;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
uint32_t s_ver = 1;
uint32_t s_frames = 0, s_tmo = 0, s_other = 0;
uint32_t s_sniff_until = 0;           // serieller Befehl "masscombi mithoeren"
std::string s_status;
struct Reg {
  uint8_t raw[9] = {};
  uint32_t ms = 0;                    // 0 = noch nie
} s_reg[4];

bool pin_hit(int a, int b) { return a >= 0 && a == b; }
uint8_t sum8(const uint8_t *p) {
  uint8_t s = 0;
  for (int i = 0; i < 8; i++) s += p[i];
  return s;
}
uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
bool fresh(const Reg &r) { return r.ms && millis() - r.ms < STALE_MS; }
void set_status(const std::string &s) {
  Lock l;
  s_status = s;
}

// Gueltige Antwort (F0 C1 Register … Summe) ablegen. true = eines unserer vier Register.
bool store(const uint8_t *f) {
  Lock l;
  s_frames++;
  for (int i = 0; i < 4; i++)
    if (f[2] == REGS[i]) {
      if (!s_reg[i].ms || memcmp(s_reg[i].raw, f, 9) != 0) s_ver++;
      memcpy(s_reg[i].raw, f, 9);
      s_reg[i].ms = millis() | 1;
      return true;
    }
  s_other++;   // Antwort auf die Anfrage eines anderen Geraets (PC, Bedienpanel) – nicht ausgewertet
  return false;
}

void task(void *) {
  McCfg c;
  {
    Lock l;
    c = s_cfg;
  }
  std::string err;
  SerPort *sp = serport_open(c.uart, c.rx, c.listen ? -1 : c.tx, MC_BAUD, 256, &err);
  if (!sp) {
    set_status(err.empty() ? std::string(tr("Schnittstelle nicht verfügbar")) : err);
    Lock l;
    s_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  SerPort &ser = *sp;
  set_status("");
  uint8_t win[9];
  size_t wl = 0;
  uint8_t got_reg = 0;
  bool got = false;
  char line[56];
  size_t ll = 0;
  uint32_t line_ms = 0;
  auto flush_line = [&]() {
    if (!ll) return;
    line[ll] = 0;
    log_printf("Mass Combi <- %s\n", line);
    ll = 0;
  };
  // Empfangene Bytes durch ein 9-Byte-Fenster schieben; passt Kopf und Summe, ist es eine Antwort des Geraets.
  auto pump = [&]() {
    bool any = false;
    while (ser.available() > 0) {
      int b = ser.read();
      if (b < 0) break;
      any = true;
      if (s_sniff_until) {
        ll += snprintf(line + ll, sizeof(line) - ll, "%02X ", b);
        line_ms = millis();
        if (ll >= 48) flush_line();
      }
      win[wl++] = (uint8_t)b;
      if (wl < 9) continue;
      if (win[0] == 0xF0 && win[1] == 0xC1 && sum8(win) == win[8]) {
        store(win);
        got_reg = win[2];
        got = true;
        wl = 0;
      } else {
        memmove(win, win + 1, 8);
        wl = 8;
      }
    }
    if (ll && millis() - line_ms > 100) flush_line();
    if (s_sniff_until && (int32_t)(millis() - s_sniff_until) > 0) {
      flush_line();
      s_sniff_until = 0;
      log_printf("Mass Combi: Mithoeren beendet\n");
    }
    return any;
  };
  uint32_t next = millis() + 1500;
  while (!s_stop) {
    if (!c.listen && (int32_t)(millis() - next) >= 0) {
      next = millis() + POLL_MS;
      for (int i = 0; i < 4 && !s_stop; i++) {
        uint8_t f[9] = {0xC1, 0xF0, REGS[i], 0, 0, 0, 0, 0x01, 0};   // Byte 7 = 01: lesen
        f[8] = sum8(f);
        pump();
        wl = 0;
        got = false;
        ser.write(f, 9);
        uint32_t t0 = millis();
        while (!s_stop && millis() - t0 < REPLY_MS && !(got && got_reg == REGS[i])) {
          if (!pump()) vTaskDelay(pdMS_TO_TICKS(5));
        }
        if (!(got && got_reg == REGS[i])) {
          Lock l;
          s_tmo++;
        }
        vTaskDelay(pdMS_TO_TICKS(150));
      }
    }
    if (!pump()) vTaskDelay(pdMS_TO_TICKS(10));
  }
  delete sp;
  Lock l;
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void start_task() {
  Lock l;
  if (s_task || !s_cfg.on) return;
  if (!serport_is_ext(s_cfg.uart) && (s_cfg.rx < 0 || (!s_cfg.listen && s_cfg.tx < 0))) return;
  s_stop = false;
  s_frames = s_tmo = s_other = 0;
  for (auto &r : s_reg) r.ms = 0;
  if (xTaskCreatePinnedToCore(task, "masscombi", 4096, nullptr, 2, &s_task, 1) != pdPASS) s_task = nullptr;
}
void stop_task() {
  {
    Lock l;
    if (!s_task) return;
    s_stop = true;
  }
  for (int i = 0; i < 100; i++) {
    {
      Lock l;
      if (!s_task) break;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void load() {
  Preferences p;
  if (!p.begin("mcombi", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.listen = p.getBool("li", false);
  s_cfg.uart = p.getChar("un", 1);
  s_cfg.rx = p.getChar("rx", -1);
  s_cfg.tx = p.getChar("tx", -1);
  p.end();
}
void save() {
  Preferences p;
  if (!p.begin("mcombi", false)) return;
  p.putBool("on", s_cfg.on);
  p.putBool("li", s_cfg.listen);
  p.putChar("un", s_cfg.uart);
  p.putChar("rx", s_cfg.rx);
  p.putChar("tx", s_cfg.tx);
  p.end();
}

// Lastbalken der Fernbedienung (5 LEDs) -> Prozent; -1 = unbekanntes Muster
int load_pct(uint8_t bits) {
  switch (bits) {
    case 0: return 0;
    case 16: return 5;
    case 24: return 25;
    case 28: return 50;
    case 30: return 75;
    case 31: return 100;
  }
  return -1;
}

SatPoint mk(SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, const Reg &r) {
  SatPoint p;
  p.kind = k;
  p.idx = idx;
  p.id = sat_point_id(k, idx);
  p.name = name;
  p.cls = cls;
  p.unit = unit;
  p.age_s = r.ms ? (int32_t)((millis() - r.ms) / 1000) : -1;
  if (!fresh(r)) p.status = tr("Kein Empfang");
  return p;
}
void num(std::vector<SatPoint> &o, uint8_t idx, const char *name, uint8_t cls, const char *unit, const Reg &r, float v) {
  SatPoint p = mk(SP_ANALOG, idx, name, cls, unit, r);
  if (fresh(r)) {
    p.value = v;
    p.ok = true;
  }
  o.push_back(std::move(p));
}
void flag(std::vector<SatPoint> &o, uint8_t idx, const char *name, const Reg &r, bool on) {
  SatPoint p = mk(SP_INPUT, idx, name, SC_ONOFF, "", r);
  if (fresh(r)) {
    p.on = on;
    p.value = on ? 1 : 0;
    p.ok = true;
  }
  o.push_back(std::move(p));
}

std::vector<SatPoint> mc_points() {
  std::vector<SatPoint> o;
  Lock l;
  if (!s_cfg.on) return o;
  o.reserve(14);
  const Reg &b = s_reg[R_BATT], &led = s_reg[R_LED], &in = s_reg[R_ACIN], &out = s_reg[R_ACOUT];
  num(o, 1, tr("Batteriespannung"), SC_VOLTAGE, "V", b, le16(b.raw + 3) / 100.0f);
  num(o, 2, tr("Batteriestrom"), SC_CURRENT, "A", b, (int16_t)le16(b.raw + 5) / 10.0f);
  num(o, 3, tr("Netz-Eingang Spannung"), SC_VOLTAGE, "V", in, le16(in.raw + 3));
  num(o, 4, tr("Netz-Eingang Strom"), SC_CURRENT, "A", in, le16(in.raw + 5) / 10.0f);
  num(o, 5, tr("Ausgang Spannung"), SC_VOLTAGE, "V", out, le16(out.raw + 3));
  num(o, 6, tr("Ausgang Strom"), SC_CURRENT, "A", out, le16(out.raw + 5) / 10.0f);
  // Anzeige-LEDs der Fernbedienung (Register 25)
  const uint8_t b3 = led.raw[3], b4 = led.raw[4], b5 = led.raw[5], b6 = led.raw[6];
  const bool chg = b3 & 0x80, inv = b4 & 0x02;
  flag(o, 1, tr("Landstrom"), led, !(b6 & 0x01));
  flag(o, 2, tr("Lader"), led, chg);
  flag(o, 3, tr("Wechselrichter"), led, inv);
  flag(o, 4, tr("Störung"), led, (b3 & 0x01) || (b4 & 0x04) || (b5 & 0x40));
  {
    SatPoint p = mk(SP_ANALOG, 7, tr("Ladephase"), SC_NONE, "", led);
    if (fresh(led)) {
      p.ctl = SPC_TEXT;
      const uint8_t n = b4 >> 4;
      p.status = !chg ? tr("Aus") : n == 0x0F ? "Float" : (n == 0x0C || n == 0x0E) ? "Absorption" : (n == 0x00 || n == 0x08) ? "Bulk" : "?";
      p.ok = true;
    }
    o.push_back(std::move(p));
  }
  {
    int pct = load_pct((b3 >> 1) & 0x1F);
    SatPoint p = mk(SP_ANALOG, 8, tr("Last"), SC_NONE, "%", led);
    if (fresh(led) && pct >= 0) {
      p.value = pct;
      p.ok = true;
    }
    o.push_back(std::move(p));
  }
  return o;
}
uint32_t mc_version() { return s_ver; }
const PtExt MC_EXT = {MASSCOMBI_SAT_ID, "Mastervolt Mass Combi (QRS232)", mc_points, mc_version, nullptr};
}  // namespace

// ---------------------------------------------------------------- oeffentlich
void masscombi_begin() {
  {
    Lock l;
    load();
  }
  pt_ext_add(&MC_EXT);
  start_task();
}

McCfg masscombi_cfg() {
  Lock l;
  return s_cfg;
}

bool masscombi_uses(int uart, int rx, int tx) {
  Lock l;
  if (!s_cfg.on) return false;
  const int mytx = s_cfg.listen ? -1 : s_cfg.tx;
  return uart == s_cfg.uart || pin_hit(s_cfg.rx, rx) || pin_hit(s_cfg.rx, tx) || pin_hit(mytx, rx) || pin_hit(mytx, tx);
}

std::string masscombi_set(const McCfg &in) {
  McCfg c = in;
  if (c.on) {
    const int tx = c.listen ? -1 : c.tx;
    if (serport_is_ext(c.uart)) {
      if (!serport_ext_ok(c.uart)) return tr("Diesen SC16IS752 unter „Sensoren am Kabel“ einrichten");
      c.rx = c.tx = -1;   // Pins haengen am Baustein
    } else {
      if (!serport_pin_uart_ok(c.uart, SOC_UART_HP_NUM) || c.rx < 0 || (!c.listen && c.tx < 0))
        return tr("Schnittstelle, RX- und TX-Pin einstellen");
      if (!GPIO_IS_VALID_GPIO(c.rx) || (tx >= 0 && !GPIO_IS_VALID_GPIO(tx))) return tr("Diesen Pin gibt es nicht");
      if (c.rx == tx) return tr("RX und TX müssen verschieden sein");
      std::string e = panel_pins_io_conflict({c.rx, (int8_t)tx});
      if (!e.empty()) return e;
    }
    if (btmod_hci_uart() >= 0 && btmod_hci_uart() == c.uart) return tr("Diese Schnittstelle nutzt schon das BT-Modul");
    if (gps_uses(c.uart, c.rx, tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der GPS-Empfänger");
    LinCfg lc = lin_cfg();
    if (lin_dev() != LIN_OFF) {
      const int mine[2] = {c.rx, tx};
      bool hit = lc.uart == c.uart;
      for (int p : mine) hit |= pin_hit(lc.rx, p) || pin_hit(lc.tx, p) || pin_hit(lc.en, p);
      if (hit) return tr("Diese Schnittstelle oder dieser Pin nutzt schon die Heizung am Kabel");
    }
    if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart))
      return tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)");
    if (mesh_uses(c.uart, c.rx, tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon Meshtastic");
    if (modem_uses(c.uart, c.rx, tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon das Mobilfunk-Modem");
    if (nbus_uses(c.uart, c.rx, tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der N-BUS (Büttner / Dometic)");
#if WITH_ZB_DIRECT
    if (zbd_enabled() && (c.uart == (int)ZBD_UART || c.rx == ZBD_RX || c.rx == ZBD_TX || tx == ZBD_RX || tx == ZBD_TX))
      return tr("Diese Schnittstelle oder dieser Pin nutzt schon das Zigbee-Modul");
#endif
  }
  bool restart;
  {
    Lock l;
    restart = c.on != s_cfg.on || c.listen != s_cfg.listen || c.uart != s_cfg.uart || c.rx != s_cfg.rx || c.tx != s_cfg.tx;
  }
  if (restart) stop_task();
  {
    Lock l;
    s_cfg = c;
    save();
    s_ver++;
  }
  if (restart) start_task();
  return "";
}

McInfo masscombi_info() {
  McInfo i;
  Lock l;
  i.running = s_task != nullptr;
  i.frames = s_frames;
  i.timeouts = s_tmo;
  for (auto &r : s_reg) i.data |= fresh(r);
  if (!s_cfg.on) i.status = tr("Aus");
  else if (!i.running) i.status = s_status.empty() ? std::string(tr("Schnittstelle, RX- und TX-Pin einstellen")) : s_status;
  else if (i.data) i.status = tr("Empfängt");
  else if (s_cfg.listen) i.status = tr("Hört mit – noch keine Antwort des Geräts gesehen");
  else i.status = tr("Keine Antwort vom Gerät");
  return i;
}

void masscombi_debug(const char *arg) {
  if (arg && !strncmp(arg, "mith", 4)) {   // 30 s lang jedes empfangene Byte ausgeben
    Lock l;
    if (!s_task) {
      log_printf("Mass Combi: laeuft nicht (erst einschalten und Pins einstellen)\n");
      return;
    }
    s_sniff_until = (millis() + 30000) | 1;
    log_printf("Mass Combi: gebe 30 s lang alle empfangenen Bytes aus\n");
    return;
  }
  McInfo i = masscombi_info();
  Lock l;
  log_printf("Mass Combi: %s, %s, UART %d, RX %d, TX %d\n", s_cfg.on ? "an" : "aus",
             s_cfg.listen ? "nur mithoeren" : "fragt ab (nur Register 24, 25, 37, 38)", s_cfg.uart, s_cfg.rx, s_cfg.tx);
  log_printf("  Zustand: %s; Rahmen %lu, ohne Antwort %lu, fremde Register %lu\n", i.status.c_str(),
             (unsigned long)s_frames, (unsigned long)s_tmo, (unsigned long)s_other);
  if (s_task) log_printf("  Stack-Reserve %u Byte\n", (unsigned)uxTaskGetStackHighWaterMark(s_task));
  for (int k = 0; k < 4; k++) {
    const Reg &r = s_reg[k];
    if (!r.ms) {
      log_printf("  Register %02X: noch keine Antwort\n", REGS[k]);
      continue;
    }
    log_printf("  Register %02X: %02X %02X %02X %02X %02X %02X %02X %02X %02X (vor %lu s)\n", REGS[k], r.raw[0], r.raw[1],
               r.raw[2], r.raw[3], r.raw[4], r.raw[5], r.raw[6], r.raw[7], r.raw[8], (unsigned long)((millis() - r.ms) / 1000));
  }
  log_printf("  Rohbytes mitschneiden: masscombi mithoeren\n");
}
#endif
