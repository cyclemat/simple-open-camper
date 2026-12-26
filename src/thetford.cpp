// Thetford-Kuehlschrank am CI-Bus – siehe thetford.h und docs/protokolle/thetford_cibus.md
//
// LIN 19200 Baud, Rahmen 0x0C (PID 0x4C), Antwort 8 Byte vom Kuehlschrank:
//   0 Betriebsart: 01 Auto, 02 aus, 03 Gas, 05 12 V, 07 230 V, 04/06 Stoerung; Bit 3 (0x08) = Nacht
//     (T2090: 08 = aus)
//   1 Kuehlstufe 0–4 (= 1–5); T2000: oberes Halbbyte Gefrierfach, unteres Kuehlteil
//   2 Bit 6 (0x40) = D+ liegt an
//   3 Fehler: 0 keiner, 3 Gas, 4 12-V-Heizung, 6 12 V, 7 D+, 8 230-V-Heizung, 9 Steuerung, 10 230 V,
//     11 keine Energiequelle, 13 Temperaturfuehler
//   4 Netzspannung V, 5 Bordspannung ×0,1 V, 6–7 00
// Pruefsumme: nicht dokumentiert – klassisch und erweitert werden beide angenommen.
#include "app_config.h"
#include "thetford.h"
#if WITH_THETFORD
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

const uint8_t ID_STATUS = 0x0C;
const uint32_t POLL_MS = 5000, LISTEN_MS = 3000, LOST_MS = 30000, OTHER_MASTER_MS = 15000;

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
uart_port_t s_uart = UART_NUM_1;   // wird beim Start aus der Einstellung gesetzt (C3/C6 haben kein UART2)
int s_rx = -1, s_tx = -1, s_en = -1;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
bool s_running = false;

struct St {
  bool has = false;
  uint8_t d[8] = {};
  uint32_t ms = 0;
  uint32_t other_ms = 0;   // zuletzt einen fremden Master gesehen
  bool master = false;     // Panel fragt selbst ab
} s_st;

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
bool sum_ok(const uint8_t *d, uint8_t ck) { return ck == sum(0, d, 8) || ck == sum(pid_of(ID_STATUS), d, 8); }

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

// Kopf senden (Break, 0x55, PID) und die Antwort einsammeln
bool poll(uint8_t id, uint8_t out[8]) {
  uint8_t h[2] = {0x55, pid_of(id)};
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
      if (b[i] == 0x55 && b[i + 1] == h[1] && sum_ok(b + i + 2, b[i + 10])) {
        memcpy(out, b + i + 2, 8);
        return true;
      }
  }
  return false;
}

// Mithoeren: 0x55 4C + 8 Byte + Pruefsumme im Datenstrom suchen
void listen(uint32_t ms) {
  static uint8_t b[64];
  static int n = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < ms && !s_stop) {
    int r = uart_read_bytes(s_uart, b + n, sizeof(b) - n, pdMS_TO_TICKS(20));
    if (r <= 0) continue;
    n += r;
    int i = 0;
    for (; i + 11 <= n; i++)
      if (b[i] == 0x55 && b[i + 1] == pid_of(ID_STATUS) && sum_ok(b + i + 2, b[i + 10])) {
        take(b + i + 2, false);
        i += 10;
      }
    // unverbrauchten Rest (hoechstens 10 Byte) nach vorn
    int keep = n - i;
    if (keep > 10) keep = 10;
    memmove(b, b + n - keep, keep);
    n = keep;
  }
}

void task(void *) {
  listen(LISTEN_MS);
  // Wecken (Rahmen 0x00 ohne Daten), wenn niemand sonst den Kuehlschrank abfragt
  bool woke = false;
  uint32_t last = 0;
  while (!s_stop) {
    bool other;
    {
      Lock l;
      other = s_st.other_ms && millis() - s_st.other_ms < OTHER_MASTER_MS;
      if (s_st.master == other) {
        s_st.master = !other;
        s_ver++;
      }
    }
    if (!other && millis() - last >= POLL_MS) {
      last = millis();
      if (!woke) {
        uint8_t h[2] = {0x55, pid_of(0x00)};
        send_break();
        uart_write_bytes(s_uart, (const char *)h, 2);
        uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
        vTaskDelay(pdMS_TO_TICKS(200));
        woke = true;
      }
      uint8_t d[8];
      if (poll(ID_STATUS, d)) take(d, true);
    }
    listen(200);
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
const char *mode_text(uint8_t m) {
  switch (m & 0x07) {
    case 1: return "Auto";
    case 2: return "aus";
    case 3: return "Gas";
    case 5: return "12 V";
    case 7: return "230 V";
    default: return "Störung";
  }
}
const char *err_text(uint8_t e) {
  switch (e) {
    case 3: return "Störung Gas";
    case 4: return "Störung 12-V-Heizung";
    case 6: return "Störung 12 V";
    case 7: return "Störung D+";
    case 8: return "Störung 230-V-Heizung";
    case 9: return "Störung Steuerung";
    case 10: return "Störung 230 V";
    case 11: return "Keine Energiequelle";
    case 13: return "Störung Temperaturfühler";
    default: return "Störung";
  }
}

std::vector<SatPoint> th_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_running) return r;
  const uint8_t *d = s_st.d;
  bool ok = s_st.has && millis() - s_st.ms < LOST_MS;
  auto add = [&](SatPointKind k, uint8_t idx, const std::string &name, uint8_t cls, const char *unit, float v, bool on) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && (k == SP_INPUT || !isnan(v));
    p.value = v;
    p.on = on;
    p.age_s = s_st.ms ? (int32_t)((millis() - s_st.ms) / 1000) : -1;
    if (!ok) p.status = s_st.has ? tr(TXT_SAT_OFFLINE) : tr("Kein Kühlschrank am Bus");
    r.push_back(p);
  };
  uint8_t m = d[0];
  bool on = ok && m != 0x08 && (m & 0x07) != 2;
  add(SP_INPUT, 1, tr("Kühlschrank"), SC_ONOFF, "", on ? 1 : 0, on);
  if (ok) {
    std::string st = std::string(tr("Energie:")) + " " + tr(mode_text(m));
    if (m & 0x08 && m != 0x08) st += std::string(" · ") + tr("Nacht");
    if (d[3]) st += std::string(" · ") + tr(err_text(d[3]));
    r.back().status = st;
  }
  bool err = ok && d[3] != 0;
  add(SP_INPUT, 2, tr("Kühlschrank Störung"), SC_BINARY, "", err ? 1 : 0, err);
  if (err) r.back().status = tr(err_text(d[3]));
  bool dplus = ok && (d[2] & 0x40);
  add(SP_INPUT, 3, tr("D+ (Motor läuft)"), SC_ONOFF, "", dplus ? 1 : 0, dplus);
  bool t2000 = (d[1] >> 4) != 0;
  add(SP_ANALOG, 1, tr("Kühlstufe"), SC_NONE, "", ok ? (float)((d[1] & 0x0F) + 1) : NAN, false);
  if (t2000) add(SP_ANALOG, 2, tr("Gefrierfach-Stufe"), SC_NONE, "", ok ? (float)((d[1] >> 4) + 1) : NAN, false);
  add(SP_ANALOG, 3, tr("Kühlschrank Netzspannung"), SC_VOLTAGE, "V", ok ? (float)d[4] : NAN, false);
  add(SP_ANALOG, 4, tr("Kühlschrank Bordspannung"), SC_VOLTAGE, "V", ok ? d[5] / 10.0f : NAN, false);
  return r;
}
uint32_t th_version() { return s_ver; }
const PtExt TH_EXT = {THETFORD_SAT_ID, "Thetford (CI-Bus)", th_points, th_version, nullptr};

}   // namespace

void thetford_register() { pt_ext_add(&TH_EXT); }

bool thetford_start(const LinCfg &c) {
  thetford_stop();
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
    s_running = true;
    s_ver++;
  }
  s_stop = false;
  xTaskCreate(task, "thetford", 3072, nullptr, 5, &s_task);
  log_i("Thetford: CI-Bus auf UART%d (RX %d, TX %d)", c.uart, c.rx, c.tx);
  return true;
}

void thetford_stop() {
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

#endif
