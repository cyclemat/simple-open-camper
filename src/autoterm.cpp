// Autoterm Air 2D/4D (Planar) per UART – siehe autoterm.h. BETA, an keiner Heizung getestet.
// Protokollwissen aus timokovanen/esphome-autoterm (Apache-2.0, Copyright dessen Autoren), eigene Umsetzung.
// Rahmen: AA <Absender 03 Bedienteil | 04 Heizung> <Laenge Nutzdaten> 00 <Befehl> <Nutzdaten> <CRC hi> <CRC lo>,
// CRC-16/MODBUS ueber alles davor. 2400 Baud 8N1, Rahmenende = 20 ms Pause.
#include "app_config.h"
#include "autoterm.h"

#if WITH_AUTOTERM
#include <Arduino.h>
#include <math.h>
#include <mutex>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "heat_ext.h"
#include "lin_heat.h"
#include "autoterm_proto.h"   // Fehlertexte, Phasen (gemeinsam mit dem Bluetooth-Adapter)
#include "i18n/i18n.h"

namespace {
constexpr uint8_t PRE = 0xAA, FROM_PANEL = 0x03, FROM_HEATER = 0x04;
constexpr uint8_t C_START = 0x01, C_SET = 0x02, C_STOP = 0x03, C_STATUS = 0x0F, C_PTEMP = 0x11;
// Betriebszustand (Statusrahmen Byte 14)
constexpr uint8_t ST_OFF = 0x00, ST_STARTING = 0x01, ST_RUN = 0x04, ST_STOPPING = 0x05, ST_TEST = 0x06, ST_VENT = 0x08;
// Betriebsart (Einstellungen Byte 7): 1 Fuehler Heizung, 2 Fuehler Bedienteil, 3 externer Fuehler, 4 nach Leistung
constexpr uint8_t M_POWER = 4;
constexpr uint32_t GAP_MS = 20, POLL_MS = 2000, PANEL_GONE_MS = 5000, LOST_MS = 10000;
const uint8_t POWERS[6] = {0, 2, 4, 6, 8, 9};   // Leistungsstufen in der Luefter-Reihe
const char *const POWER_NAMES[6] = {"0", "2", "4", "6", "8", "9"};

struct Port {
  uart_port_t u = UART_NUM_MAX;
  uint8_t buf[64];
  uint8_t n = 0;
  uint32_t last = 0;
};

std::mutex s_mtx;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false, s_running = false;
Port s_heat, s_panel;                // s_panel.u == UART_NUM_MAX: Bedienteil nicht durchgeschleift
int8_t s_pins[4] = {-1, -1, -1, -1};
uint8_t s_sensor = 1;                // Temperaturbetrieb mit diesem Fuehler (1 Heizung, 3 extern)
volatile uint32_t s_ver = 1;

// Zustand (unter s_mtx)
bool s_has = false, s_has_set = false;
uint32_t s_rx_ms = 0, s_panel_ms = 0;
uint8_t s_state = 0xFF;
int8_t s_t_int = 0, s_t_ext = 0;
float s_volt = NAN;
uint8_t s_err = 0, s_ph0 = 0xFF, s_ph1 = 0xFF;   // Fehlercode, Phase (Statusdaten Byte 2 bzw. 0/1)
uint8_t s_mode = 1, s_tset = 20, s_vent = 2, s_power = 4;
std::string s_raw;
// Wunsch (fuer den naechsten Start)
uint8_t s_w_mode = 0, s_w_t = 20, s_w_pow = 4, s_w_vpow = 4;   // w_mode: 0 Temperatur, 1 Leistung, 2 Lueften
// Ein ausstehender Befehl (der neueste gewinnt)
uint8_t s_cmd[16];
uint8_t s_cmd_n = 0;

uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

size_t frame(uint8_t *out, uint8_t cmd, const uint8_t *pl, uint8_t n) {
  out[0] = PRE;
  out[1] = FROM_PANEL;
  out[2] = n;
  out[3] = 0x00;
  out[4] = cmd;
  for (uint8_t i = 0; i < n; i++) out[5 + i] = pl[i];
  uint16_t c = crc16(out, 5 + n);
  out[5 + n] = c >> 8;
  out[6 + n] = c & 0xFF;
  return 7 + n;
}

void send(Port &p, const uint8_t *d, size_t n) {
  if (p.u != UART_NUM_MAX) uart_write_bytes(p.u, (const char *)d, n);
}

// Befehl vormerken (unter s_mtx)
void queue_cmd(uint8_t cmd, uint8_t mode, uint8_t t, uint8_t vent, uint8_t pow) {
  if (cmd == C_STOP) {
    s_cmd_n = frame(s_cmd, C_STOP, nullptr, 0);
  } else {
    uint8_t pl[6] = {0xFF, 0xFF, mode, t, vent, pow};
    s_cmd_n = frame(s_cmd, cmd, pl, 6);
  }
  s_ver++;
}

bool is_on(uint8_t st) { return st == ST_STARTING || st == ST_RUN || st == ST_VENT || st == ST_TEST; }

// Wunsch an die Heizung (unter s_mtx)
void apply_want(bool on) {
  if (!on) {
    queue_cmd(C_STOP, 0, 0, 0, 0);
    return;
  }
  bool vent = s_w_mode == 2;
  uint8_t mode = vent || s_w_mode == 1 ? M_POWER : s_sensor;
  uint8_t pow = vent ? s_w_vpow : s_w_pow;
  uint8_t cmd = s_has && is_on(s_state) ? C_SET : C_START;
  queue_cmd(cmd, mode, s_w_t, vent ? 0x01 : 0x02, pow);
}

std::string hex(const uint8_t *d, size_t n) {
  static const char *H = "0123456789ABCDEF";
  std::string s;
  for (size_t i = 0; i < n; i++) {
    if (i) s += ' ';
    s += H[d[i] >> 4];
    s += H[d[i] & 15];
  }
  return s;
}

// Rahmen der Heizung auswerten
void parse_heater(const uint8_t *d, size_t n) {
  std::lock_guard<std::mutex> l(s_mtx);
  s_rx_ms = millis();
  uint8_t cmd = d[4];
  if (cmd == C_STATUS && n >= 17) {
    s_has = true;
    s_t_int = (int8_t)d[8];
    s_t_ext = (int8_t)d[9];
    s_volt = (d[10] << 8 | d[11]) / 10.0f;
    s_state = d[14];
    s_ph0 = d[5];
    s_ph1 = d[6];
    if (s_err != d[7] && d[7]) log_w("Autoterm: Fehler %u (%s)", d[7], atp::error_name(d[7]) ? atp::error_name(d[7]) : "?");
    s_err = d[7];
    s_raw = hex(d, n);
    s_ver++;
  } else if ((cmd == C_START || cmd == C_SET) && n >= 13 && d[2] == 6) {
    s_has_set = true;
    s_mode = d[7];
    s_tset = d[8];
    s_vent = d[9];
    s_power = d[10];
    s_ver++;
  }
}

// vollstaendiger Rahmen von einer Seite
void on_frame(Port &from, Port &other, bool heater_side) {
  const uint8_t *d = from.buf;
  size_t n = from.n;
  if (n < 7 || d[0] != PRE) return;
  uint16_t c = crc16(d, n - 2);
  if (d[n - 2] != (c >> 8) || d[n - 1] != (c & 0xFF)) return;
  send(other, d, n);   // durchschleifen (nur gueltige Rahmen)
  if (heater_side && d[1] == FROM_HEATER) {
    parse_heater(d, n);
    // Bedienteil dran: eigenen Befehl direkt nach einer Antwort der Heizung einfuegen
    uint8_t b[16];
    size_t bn = 0;
    {
      std::lock_guard<std::mutex> l(s_mtx);
      if (s_cmd_n && millis() - s_panel_ms < PANEL_GONE_MS) {
        bn = s_cmd_n;
        memcpy(b, s_cmd, bn);
        s_cmd_n = 0;
      }
    }
    if (bn) {
      vTaskDelay(pdMS_TO_TICKS(GAP_MS));
      send(s_heat, b, bn);
    }
  } else if (!heater_side && d[1] == FROM_PANEL) {
    std::lock_guard<std::mutex> l(s_mtx);
    s_panel_ms = millis();
  }
}

// Bytes einer Seite sammeln; nach 20 ms Pause ist der Rahmen fertig
void pump(Port &p, Port &other, bool heater_side) {
  if (p.u == UART_NUM_MAX) return;
  size_t avail = 0;
  uart_get_buffered_data_len(p.u, &avail);
  while (avail) {
    uint8_t tmp[32];
    int r = uart_read_bytes(p.u, tmp, avail < sizeof(tmp) ? avail : sizeof(tmp), 0);
    if (r <= 0) break;
    for (int i = 0; i < r; i++) {
      if (p.n < sizeof(p.buf)) p.buf[p.n++] = tmp[i];
    }
    avail -= r;
    p.last = millis();
  }
  if (p.n && millis() - p.last >= GAP_MS) {
    on_frame(p, other, heater_side);
    p.n = 0;
  }
}

void task(void *) {
  uint32_t next_poll = millis() + 500;
  uint8_t round = 0;
  while (!s_stop) {
    pump(s_heat, s_panel, true);
    pump(s_panel, s_heat, false);
    uint32_t now = millis();
    bool panel = false;
    uint8_t b[16];
    size_t bn = 0;
    {
      std::lock_guard<std::mutex> l(s_mtx);
      panel = s_panel.u != UART_NUM_MAX && now - s_panel_ms < PANEL_GONE_MS;
      // Ohne Bedienteil: Befehl sofort, sonst alle 2 s Status (jedes 4. Mal die Einstellungen)
      if (!panel && s_cmd_n && s_heat.n == 0) {
        bn = s_cmd_n;
        memcpy(b, s_cmd, bn);
        s_cmd_n = 0;
        next_poll = now + 400;
      }
    }
    if (bn) {
      send(s_heat, b, bn);
    } else if (!panel && (int32_t)(now - next_poll) >= 0 && s_heat.n == 0) {
      next_poll = now + POLL_MS;
      bn = frame(b, (round++ & 3) == 3 ? C_SET : C_STATUS, nullptr, 0);   // 02 ohne Nutzdaten = Einstellungen lesen
      send(s_heat, b, bn);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

bool open_port(Port &p, int uart, int rx, int tx) {
  uart_config_t cfg = {};
  cfg.baud_rate = 2400;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install((uart_port_t)uart, 256, 0, 0, nullptr, 0) != ESP_OK) return false;
  if (uart_param_config((uart_port_t)uart, &cfg) != ESP_OK ||
      uart_set_pin((uart_port_t)uart, tx, rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    uart_driver_delete((uart_port_t)uart);
    return false;
  }
  if (rx >= 0) gpio_pullup_en((gpio_num_t)rx);
  p.u = (uart_port_t)uart;
  p.n = 0;
  return true;
}

// ---------------------------------------------------------------- Heizungskachel (heat_ext.h)
bool at_get(TrumaHeatInfo &o) {
  if (!s_running) return false;
  std::lock_guard<std::mutex> l(s_mtx);
  o = TrumaHeatInfo();
  o.key = AUTOTERM_KEY;
  o.source = "Autoterm Air (UART)";
  uint32_t now = millis();
  o.connected = s_rx_ms && now - s_rx_ms < LOST_MS;
  o.has = s_has;
  o.mode_names[0] = "Temperatur";
  o.mode_names[1] = "Leistung";
  o.mode_names[2] = "Lüften";
  o.mode_count = 3;
  o.vent_mode = 2;
  bool venting = s_state == ST_VENT || (s_has_set && s_vent == 0x01 && is_on(s_state));
  o.heat_on = is_on(s_state);
  o.heat_mode = venting ? 2 : (s_has_set ? (s_mode == M_POWER ? 1 : 0) : s_w_mode);
  o.room_target = s_has_set && s_tset >= 1 && s_tset <= 30 ? s_tset : s_w_t;
  if (s_has) o.room_actual = (s_has_set ? s_mode : s_sensor) == 3 ? s_t_ext : s_t_int;
  o.running = s_state == ST_RUN;
  uint8_t pw = s_has_set ? s_power : s_w_pow;
  o.vent_level = (uint8_t)(pw + 1);
  for (int i = 0; i < 6; i++) o.fan_names[i] = POWER_NAMES[i];
  o.fan_count = 6;
  int best = 0;
  for (int i = 1; i < 6; i++)
    if (abs((int)POWERS[i] - pw) < abs((int)POWERS[best] - pw)) best = i;
  o.fan = best;
  o.has_water = false;
  o.has_el = false;
  o.energy_writable = false;
  o.energy_style = HES_NONE;
  o.battery_v = s_volt;
  o.busy = s_cmd_n > 0;
  o.age_s = s_rx_ms ? (int32_t)((now - s_rx_ms) / 1000) : -1;
  const char *st = !o.connected ? "Keine Antwort der Heizung"
                   : s_state == ST_OFF ? "Aus"
                   : s_state == ST_STARTING ? "Startet"
                   : s_state == ST_RUN ? "Läuft"
                   : s_state == ST_STOPPING ? "Fährt herunter"
                   : s_state == ST_TEST ? "Test"
                   : s_state == ST_VENT ? "Lüftet"
                   : "Unbekannter Zustand";
  std::string stt = tr(st);
  if (o.connected && s_has) {
    const char *ph = atp::phase_name(s_ph0, s_ph1);
    if (ph && is_on(s_state)) stt += std::string(" (") + tr(ph) + ")";
    if (s_err) {
      const char *en = atp::error_name(s_err);
      stt = std::string(tr("Fehler")) + " " + std::to_string(s_err) + (en ? std::string(": ") + tr(en) : std::string());
      o.error = s_err;
    }
  }
  o.status = stt;
  return true;
}

uint32_t at_version() { return s_ver; }

void at_set_heat(bool on, float target_c, uint8_t mode) {
  std::lock_guard<std::mutex> l(s_mtx);
  if (!isnan(target_c)) s_w_t = (uint8_t)constrain((int)lroundf(target_c), 1, 30);
  if (mode < 3) s_w_mode = mode;
  apply_want(on);
}

void at_set_vent(uint8_t level) {
  std::lock_guard<std::mutex> l(s_mtx);
  if (!level) {
    apply_want(false);
    return;
  }
  s_w_vpow = (uint8_t)constrain((int)level - 1, 0, 9);
  s_w_mode = 2;
  apply_want(true);
}

void at_set_fan(uint8_t idx) {
  std::lock_guard<std::mutex> l(s_mtx);
  if (idx >= 6) return;
  s_w_pow = POWERS[idx];
  s_w_vpow = POWERS[idx];
  // laeuft die Heizung nach Leistung bzw. lueftet sie, gleich uebernehmen
  if (s_has && is_on(s_state) && s_has_set && s_mode == M_POWER) {
    if (s_state == ST_VENT || s_vent == 0x01) s_w_mode = 2;
    else s_w_mode = 1;
    apply_want(true);
  }
  s_ver++;
}

const HeatExt AT_EXT = {AUTOTERM_KEY, "Autoterm", "UART", at_get, at_version, at_set_heat, nullptr, nullptr,
                        at_set_vent, at_set_fan};
}  // namespace

void autoterm_register() { heat_ext_add(&AT_EXT); }

bool autoterm_start(const LinCfg &c) {
  autoterm_stop();
  if (!open_port(s_heat, c.uart, c.rx, c.tx)) {
    log_e("Autoterm: UART %d liess sich nicht einrichten", c.uart);
    return false;
  }
  s_pins[0] = c.rx;
  s_pins[1] = c.tx;
  s_panel.u = UART_NUM_MAX;
  if (c.red_rx >= 0 && c.ptx >= 0 && c.red_uart != c.uart) {
    if (open_port(s_panel, c.red_uart, c.red_rx, c.ptx)) {
      s_pins[2] = c.red_rx;
      s_pins[3] = c.ptx;
    } else {
      log_w("Autoterm: Bedienteil-Schnittstelle UART %d liess sich nicht einrichten", c.red_uart);
    }
  }
  {
    std::lock_guard<std::mutex> l(s_mtx);
    s_sensor = c.combi == 3 ? 3 : 1;
    s_has = s_has_set = false;
    s_rx_ms = s_panel_ms = 0;
    s_state = 0xFF;
    s_volt = NAN;
    s_err = 0;
    s_ph0 = s_ph1 = 0xFF;
    s_raw.clear();
    s_cmd_n = 0;
  }
  s_stop = false;
  s_running = true;
  xTaskCreatePinnedToCore(task, "autoterm", 3072, nullptr, 5, &s_task, 0);
  s_ver++;
  log_i("Autoterm: UART%d (RX %d, TX %d)%s", c.uart, c.rx, c.tx, s_panel.u != UART_NUM_MAX ? ", Bedienteil durchgeschleift" : "");
  return true;
}

void autoterm_stop() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 200 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  for (Port *p : {&s_heat, &s_panel}) {
    if (p->u != UART_NUM_MAX) uart_driver_delete(p->u);
    p->u = UART_NUM_MAX;
  }
  for (auto &p : s_pins) {
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
    p = -1;
  }
  s_running = false;
  s_ver++;
}

std::string autoterm_raw() {
  std::lock_guard<std::mutex> l(s_mtx);
  return s_raw;
}
#endif
