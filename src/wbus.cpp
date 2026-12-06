// Webasto W-Bus – siehe wbus.h. BETA, an keiner Heizung getestet.
// Protokollwissen aus libwbus (SourceForge, BSD) und Moki38/webasto-wbus (MIT), eigene Umsetzung.
// Rahmen: <Kopf: Absender<<4 | Empfaenger> <Laenge = Bytes danach inkl. Pruefsumme> <Befehl> <Daten …> <XOR aller Bytes>
// Bedienteil F, Heizung 4: Anfrage F4 …, Antwort 4F … mit Befehl | 0x80. Eindraht-Bus: jedes gesendete Byte kommt als
// Echo zurueck. Vor der ersten Nachricht (und nach Fehlern) 50 ms Pause "low" + 50 ms "high" zum Aufwecken.
#include "app_config.h"
#include "wbus.h"

#if WITH_WBUS
#include <Arduino.h>
#include <math.h>
#include <mutex>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "heat_ext.h"
#include "lin_heat.h"

namespace {
constexpr uint8_t HDR_REQ = 0xF4, HDR_RESP = 0x4F;
constexpr uint8_t C_OFF = 0x10, C_PARK = 0x21, C_VENT = 0x22, C_KEEP = 0x44, C_READ = 0x50, C_ERR = 0x56;
constexpr uint8_t Q_STATUS1 = 0x03, Q_SENSORS = 0x05, Q_OPSTATE = 0x07;
constexpr uint32_t POLL_MS = 2000, KEEP_MS = 10000, ERR_MS = 15000, LOST_MS = 10000, RESP_MS = 600;

std::mutex s_mtx;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false, s_running = false;
uart_port_t s_u = UART_NUM_MAX;
int8_t s_rx = -1, s_tx = -1, s_en = -1;
volatile uint32_t s_ver = 1;
uint8_t s_minutes = 60;

// Zustand (unter s_mtx)
bool s_has = false;
uint32_t s_rx_ms = 0;
float s_temp = NAN, s_volt = NAN;
uint16_t s_power = 0;
uint8_t s_flags = 0, s_op = 0xFF, s_err = 0, s_err_n = 0;
bool s_on = false;           // eingeschaltet (laut Panel)
uint8_t s_mode_cmd = C_PARK; // C_PARK oder C_VENT
uint32_t s_on_ms = 0;        // Einschaltzeit (Restlaufzeit)
// Wunsch: 0 nichts, 1 an (Heizen), 2 an (Lueften), 3 aus
volatile uint8_t s_want = 0;

uint8_t xsum(const uint8_t *d, size_t n) {
  uint8_t x = 0;
  for (size_t i = 0; i < n; i++) x ^= d[i];
  return x;
}

// 50 ms "low", 50 ms "high" am TX-Pin (Aufwecken)
void wake() {
  if (s_tx < 0) return;
  uart_set_pin(s_u, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  gpio_reset_pin((gpio_num_t)s_tx);
  gpio_set_direction((gpio_num_t)s_tx, GPIO_MODE_OUTPUT);
  gpio_set_level((gpio_num_t)s_tx, 0);
  vTaskDelay(pdMS_TO_TICKS(50));
  gpio_set_level((gpio_num_t)s_tx, 1);
  vTaskDelay(pdMS_TO_TICKS(50));
  uart_set_pin(s_u, s_tx, s_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  uart_flush_input(s_u);
}

bool read_n(uint8_t *b, size_t n, uint32_t deadline) {
  size_t got = 0;
  while (got < n) {
    int32_t left = (int32_t)(deadline - millis());
    if (left <= 0) return false;
    int r = uart_read_bytes(s_u, b + got, n - got, pdMS_TO_TICKS(left));
    if (r > 0) got += r;
  }
  return true;
}

// Anfrage senden, Antwort lesen; out = Antwort ab Byte 0 (4F …), Rueckgabe = Laenge, 0 = keine gueltige Antwort
size_t txn(uint8_t cmd, const uint8_t *data, uint8_t n, uint8_t *out, size_t cap) {
  uint8_t f[16];
  f[0] = HDR_REQ;
  f[1] = n + 2;
  f[2] = cmd;
  for (uint8_t i = 0; i < n; i++) f[3 + i] = data[i];
  f[3 + n] = xsum(f, 3 + n);
  size_t fl = 4 + n;
  uart_flush_input(s_u);
  uart_write_bytes(s_u, (const char *)f, fl);
  uint32_t dl = millis() + RESP_MS;
  uint8_t echo[16];
  if (!read_n(echo, fl, dl) || memcmp(echo, f, fl) != 0) return 0;   // kein Echo: Transceiver/Leitung pruefen
  // Antwort: Kopf suchen
  uint8_t h = 0;
  do {
    if (!read_n(&h, 1, dl)) return 0;
  } while (h != HDR_RESP);
  uint8_t len;
  if (!read_n(&len, 1, dl) || len < 2 || (size_t)len + 2 > cap) return 0;
  out[0] = h;
  out[1] = len;
  if (!read_n(out + 2, len, dl)) return 0;
  if (xsum(out, len + 1) != out[len + 1] || out[2] != (cmd | 0x80)) return 0;
  return len + 2;
}

const char *op_text(uint8_t op) {
  switch (op) {
    case 0x00: case 0x02: case 0x03: return "Nachlauf";
    case 0x01: case 0x0E: return "Abschalten";
    case 0x04: return "Aus";
    case 0x05: return "Brennt (Teillast)";
    case 0x06: return "Brennt (Volllast)";
    case 0x07: return "Brennstoff-Förderung";
    case 0x08: case 0x13: case 0x18: return "Gebläse-Anlauf";
    case 0x14: return "Glühstift";
    case 0x15: case 0x28: case 0x29: return "Verriegelt";
    case 0x16: case 0x1E: return "Initialisierung";
    case 0x1A: return "Abkühlen";
    case 0x1C: return "Lüften";
    case 0x24: case 0x26: case 0x21: return "Startet";
    default: return nullptr;
  }
}

void task(void *) {
  wake();
  uint32_t next_poll = 0, next_keep = 0, next_err = 0;
  uint8_t turn = 0, fails = 0;
  uint8_t r[48];
  while (!s_stop) {
    uint32_t now = millis();
    uint8_t want = s_want;
    if (want) {
      s_want = 0;
      uint8_t d[1] = {s_minutes};
      bool ok;
      if (want == 3) ok = txn(C_OFF, nullptr, 0, r, sizeof(r)) > 0;
      else ok = txn(want == 2 ? C_VENT : C_PARK, d, 1, r, sizeof(r)) > 0;
      {
        std::lock_guard<std::mutex> l(s_mtx);
        if (ok) {
          s_on = want != 3;
          s_mode_cmd = want == 2 ? C_VENT : C_PARK;
          s_on_ms = now;
        }
        s_ver++;
      }
      if (!ok) log_w("W-Bus: Befehl %02X ohne Antwort", want == 3 ? C_OFF : want == 2 ? C_VENT : C_PARK);
      next_keep = now + KEEP_MS;
      next_poll = now + 300;
    } else if (s_on && (int32_t)(now - next_keep) >= 0) {
      next_keep = now + KEEP_MS;
      uint8_t d[2] = {s_mode_cmd, 0x00};
      txn(C_KEEP, d, 2, r, sizeof(r));
      // Laufzeit abgelaufen: die Heizung schaltet selbst ab
      std::lock_guard<std::mutex> l(s_mtx);
      if (now - s_on_ms > (uint32_t)s_minutes * 60000UL + 30000UL) {
        s_on = false;
        s_ver++;
      }
    } else if ((int32_t)(now - next_err) >= 0) {
      next_err = now + ERR_MS;
      uint8_t d[1] = {0x01};
      size_t n = txn(C_ERR, d, 1, r, sizeof(r));
      if (n >= 6) {
        std::lock_guard<std::mutex> l(s_mtx);
        uint8_t cnt = r[4];
        uint8_t e = cnt && n >= 8 ? r[5] : 0;
        if (e != s_err || cnt != s_err_n) s_ver++;
        s_err = e;
        s_err_n = cnt;
      }
    } else if ((int32_t)(now - next_poll) >= 0) {
      next_poll = now + POLL_MS;
      uint8_t q = turn % 3 == 0 ? Q_SENSORS : turn % 3 == 1 ? Q_STATUS1 : Q_OPSTATE;
      turn++;
      size_t n = txn(C_READ, &q, 1, r, sizeof(r));
      if (!n) {
        if (++fails >= 3) {
          fails = 0;
          wake();   // Heizung schlaeft wieder bzw. Leitung gestoert: neu aufwecken
        }
      } else {
        fails = 0;
        std::lock_guard<std::mutex> l(s_mtx);
        s_has = true;
        s_rx_ms = now;
        const uint8_t *d = r + 4;   // Daten nach Index
        size_t dn = n - 5;
        if (q == Q_SENSORS && dn >= 6) {
          s_temp = (float)d[0] - 50.0f;
          s_volt = (d[1] << 8 | d[2]) / 1000.0f;
          s_power = d[4] << 8 | d[5];
        } else if (q == Q_STATUS1 && dn >= 1) {
          s_flags = d[0];
        } else if (q == Q_OPSTATE && dn >= 1) {
          s_op = d[0];
          if (s_op == 0x04 && s_on && now - s_on_ms > 20000) s_on = false;   // Heizung ist aus (Laufzeit, Stoerung)
        }
        s_ver++;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Heizungskachel (heat_ext.h)
bool wb_get(TrumaHeatInfo &o) {
  if (!s_running) return false;
  std::lock_guard<std::mutex> l(s_mtx);
  o = TrumaHeatInfo();
  o.key = WBUS_KEY;
  o.source = "Webasto (W-Bus)";
  uint32_t now = millis();
  o.connected = s_rx_ms && now - s_rx_ms < LOST_MS;
  o.has = s_has;
  o.mode_names[0] = "Heizen";
  o.mode_names[1] = "Lüften";
  o.mode_count = 2;
  o.vent_mode = 1;
  bool burning = (s_flags & 0x40) != 0;   // Flammwaechter
  bool op_on = s_op != 0xFF && s_op != 0x04;
  o.heat_on = s_on || (s_has && op_on && s_op != 0x00 && s_op != 0x01 && s_op != 0x0E);
  o.heat_mode = s_mode_cmd == C_VENT || s_op == 0x1C ? 1 : 0;
  o.vent_level = 10;
  o.room_actual = s_temp;   // Heizungsfuehler (Thermo Top: Kuehlwasser, Air Top: Ansaugluft)
  o.running = burning;
  o.has_water = false;
  o.has_el = false;
  o.energy_writable = false;
  o.energy_style = HES_NONE;
  o.battery_v = s_volt;
  // Fehlerspeicher (0x56) enthaelt auch alte Eintraege – rot nur, wenn die Heizung verriegelt ist
  bool locked = s_op == 0x15 || s_op == 0x28 || s_op == 0x29;
  o.error = locked ? (s_err ? s_err : 1) : 0;
  o.age_s = s_rx_ms ? (int32_t)((now - s_rx_ms) / 1000) : -1;
  std::string st;
  if (!o.connected) st = "Keine Antwort der Heizung";
  else {
    const char *t = op_text(s_op);
    char b[24];
    if (!t) {
      snprintf(b, sizeof(b), "Zustand %02X", s_op);
      t = b;
    }
    st = t;
    if (s_power) st += " · " + std::to_string(s_power) + " W";
    if (s_on) {
      int left = (int)s_minutes - (int)((now - s_on_ms) / 60000);
      if (left > 0) st += " · noch " + std::to_string(left) + " min";
    }
    if (s_err_n) {
      char e[40];
      snprintf(e, sizeof(e), " · Fehlerspeicher: %u (zuletzt %02X)", (unsigned)s_err_n, s_err);
      st += e;
    }
  }
  o.status = st;
  return true;
}

uint32_t wb_version() { return s_ver; }

void wb_set_heat(bool on, float, uint8_t mode) { s_want = !on ? 3 : mode == 1 ? 2 : 1; }
void wb_set_vent(uint8_t level) { s_want = level ? 2 : 3; }

const HeatExt WB_EXT = {WBUS_KEY, "Webasto", "W-BUS", wb_get, wb_version, wb_set_heat, nullptr, nullptr, wb_set_vent,
                        nullptr};
}  // namespace

void wbus_register() { heat_ext_add(&WB_EXT); }

bool wbus_start(const LinCfg &c) {
  wbus_stop();
  s_u = (uart_port_t)c.uart;
  if (c.en >= 0) {
    gpio_reset_pin((gpio_num_t)c.en);
    gpio_set_direction((gpio_num_t)c.en, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)c.en, 1);
  }
  uart_config_t cfg = {};
  cfg.baud_rate = 2400;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_EVEN;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install(s_u, 256, 0, 0, nullptr, 0) != ESP_OK) {
    log_e("W-Bus: UART %d liess sich nicht einrichten", c.uart);
    return false;
  }
  if (uart_param_config(s_u, &cfg) != ESP_OK ||
      uart_set_pin(s_u, c.tx, c.rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    uart_driver_delete(s_u);
    log_e("W-Bus: UART %d liess sich nicht einrichten", c.uart);
    return false;
  }
  if (c.rx >= 0) gpio_pullup_en((gpio_num_t)c.rx);
  s_rx = c.rx;
  s_tx = c.tx;
  s_en = c.en;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    s_minutes = c.wmin ? c.wmin : 60;
    s_has = false;
    s_rx_ms = 0;
    s_temp = s_volt = NAN;
    s_power = 0;
    s_flags = 0;
    s_op = 0xFF;
    s_err = s_err_n = 0;
    s_on = false;
  }
  s_want = 0;
  s_stop = false;
  s_running = true;
  xTaskCreatePinnedToCore(task, "wbus", 3072, nullptr, 5, &s_task, 0);
  s_ver++;
  log_i("W-Bus: UART%d (RX %d, TX %d, EN %d), Laufzeit %u min", c.uart, c.rx, c.tx, c.en, (unsigned)s_minutes);
  return true;
}

void wbus_stop() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 200 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  uart_driver_delete(s_u);
  for (int p : {(int)s_rx, (int)s_tx, (int)s_en})
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
  s_rx = s_tx = s_en = -1;
  s_running = false;
  s_ver++;
}

std::string wbus_info() {
  std::lock_guard<std::mutex> l(s_mtx);
  if (!s_has) return "";
  char b[64];
  snprintf(b, sizeof(b), "Zustand %02X, Flags %02X, Fehler %u (erster %02X)", s_op, s_flags, (unsigned)s_err_n, s_err);
  return b;
}
#endif
