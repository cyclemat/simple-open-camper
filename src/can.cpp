// CAN-Bus (TWAI) – allgemeine Grundlage, siehe can.h
#include "can.h"
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
// Satellit (nur Fahrzeug-CAN): kein eingebauter Anschluss, Pins aus der Karte "Fahrzeug-CAN". app_config.h ist die
// Panel-Konfiguration – ohne Board-Schalter faellt sie auf das Waveshare 7B zurueck (CAN an USB-Pins, board.h/LVGL).
#define CAN_DEF_TX -1
#define CAN_DEF_RX -1
#define CAN_USB_SHARED 0
#else
#include "app_config.h"
#endif
#include <stdio.h>
#include <string.h>

#if WITH_CAN
#include <Arduino.h>
#if CAN_USB_SHARED
#include "board.h"   // board_can_select: GPIO 19/20 zwischen USB und CAN umschalten
#endif
#include <Preferences.h>
#include "driver/twai.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace {

struct Sub {
  int handle;
  uint32_t want, mask;
  CanHandler h;
};

SemaphoreHandle_t s_mtx = nullptr;
CanConfig s_cfg;
bool s_running = false;
volatile bool s_stop = false;
TaskHandle_t s_task = nullptr;
uint32_t s_rx = 0, s_tx = 0, s_rx_lost = 0, s_tx_failed = 0, s_bus_err = 0;
std::string s_state = "aus";
std::vector<Sub> s_subs;
int s_next_handle = 1;
void (*volatile s_tap)(const CanFrame &) = nullptr;   // Fahrzeug-CAN
uint32_t s_force_br = 0;                     // Fahrzeug-CAN: nur mithoeren mit dieser Bitrate
volatile uint32_t s_last_rx = 0;
std::vector<CanFrame> *s_recent = nullptr;   // nur wenn der Mitschnitt an ist
size_t s_recent_pos = 0;
const size_t RECENT_N = 16;

struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};

bool timing_for(uint32_t br, twai_timing_config_t &t) {
  switch (br) {
    case 50000: t = TWAI_TIMING_CONFIG_50KBITS(); return true;
    case 100000: t = TWAI_TIMING_CONFIG_100KBITS(); return true;
    case 125000: t = TWAI_TIMING_CONFIG_125KBITS(); return true;
    case 250000: t = TWAI_TIMING_CONFIG_250KBITS(); return true;
    case 500000: t = TWAI_TIMING_CONFIG_500KBITS(); return true;
    case 1000000: t = TWAI_TIMING_CONFIG_1MBITS(); return true;
    default: return false;
  }
}

void set_state(const char *s) {
  Lock l;
  if (s_state == s) return;
  s_state = s;
  log_w("CAN: %s", s);   // Zustandswechsel ins Log (an, aus, Busfehler …)
}

// wirksame Einstellung: Fahrzeug-CAN erzwingt nur mithoeren und seine Bitrate
bool eff_listen() { return s_cfg.listen_only || s_force_br; }
uint32_t eff_bitrate() { return s_force_br ? s_force_br : s_cfg.bitrate; }

void deliver(const CanFrame &f) {
  s_last_rx = f.ms ? f.ms : 1;
  auto tap = s_tap;
  if (tap) tap(f);
  std::vector<Sub> subs;
  {
    Lock l;
    s_rx++;
    if (s_recent) {
      if (s_recent->size() < RECENT_N) s_recent->push_back(f);
      else (*s_recent)[s_recent_pos] = f;
      s_recent_pos = (s_recent_pos + 1) % RECENT_N;
    }
    subs = s_subs;   // Kopie: Handler laufen ohne Sperre
  }
  for (auto &s : subs)
    if ((f.id & s.mask) == (s.want & s.mask) && s.h) s.h(f);
}

// Empfang und Bus-Ueberwachung; laeuft nur, solange CAN eingeschaltet ist
static const char *run_text() {
  return eff_listen() ? "läuft (nur mithören)" : s_cfg.inv_reply ? "läuft (antwortet wie ein Wechselrichter)" : "läuft";
}

// Lebenszeichen eines Wechselrichters (Pylontech-Protokoll, Kennung 0x305, 8 Byte 0): viele Akkus senden erst,
// wenn es regelmaessig kommt
static void send_inv_alive() {
  CanFrame f;
  f.id = 0x305;
  f.len = 8;
  can_send(f);
}

void can_task(void *) {
  uint32_t t_stat = 0;
  while (!s_stop) {
    twai_message_t m;
    if (twai_receive(&m, pdMS_TO_TICKS(200)) == ESP_OK) {
      CanFrame f;
      f.id = m.identifier;
      f.ext = m.extd;
      f.rtr = m.rtr;
      f.len = m.data_length_code > 8 ? 8 : m.data_length_code;
      memcpy(f.data, m.data, f.len);
      f.ms = millis();
      deliver(f);
    }
    if (millis() - t_stat > 1000) {
      t_stat = millis();
      twai_status_info_t st;
      if (twai_get_status_info(&st) == ESP_OK) {
        {
          Lock l;
          s_rx_lost = st.rx_missed_count + st.rx_overrun_count;
          s_tx_failed = st.tx_failed_count;
          s_bus_err = st.bus_error_count;
        }
        if (st.state == TWAI_STATE_BUS_OFF) {   // zu viele Fehler: Bus abgeschaltet -> wieder anlaufen lassen
          set_state("Bus aus (zu viele Fehler) – starte neu");
          twai_initiate_recovery();
        } else if (st.state == TWAI_STATE_STOPPED) {
          twai_start();
        } else if (st.state == TWAI_STATE_RUNNING) {
          set_state(run_text());
          if (s_cfg.inv_reply && !eff_listen()) send_inv_alive();
        }
      }
    }
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void stop_bus() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 50 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(20));
  twai_stop();
  twai_driver_uninstall();
  s_running = false;
  set_state("aus");
#if CAN_USB_SHARED
  if (s_cfg.tx == CAN_DEF_TX && s_cfg.rx == CAN_DEF_RX) board_can_select(false);   // Pins wieder an USB
#endif
}

void start_bus() {
  if (s_running || !s_cfg.on) return;
  if (s_cfg.tx < 0 || s_cfg.rx < 0 || s_cfg.tx == s_cfg.rx) {
    set_state("Pins fehlen (RX/TX eintragen)");
    return;
  }
  twai_timing_config_t t;
  if (!timing_for(eff_bitrate(), t)) {
    set_state("Bitrate nicht unterstützt");
    return;
  }
#if CAN_USB_SHARED
  // eingebauter CAN (Waveshare 7"/7B): GPIO 19/20 von USB auf CAN umschalten – die Buchse „USB“ geht danach nicht, „UART“ schon
  if (s_cfg.tx == CAN_DEF_TX && s_cfg.rx == CAN_DEF_RX) board_can_select(true);
#endif
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)s_cfg.tx, (gpio_num_t)s_cfg.rx,
                                                        eff_listen() ? TWAI_MODE_LISTEN_ONLY : TWAI_MODE_NORMAL);
  g.rx_queue_len = s_force_br ? 32 : 16;   // Fahrzeugbusse sind voller
  g.tx_queue_len = eff_listen() ? 0 : 8;
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  auto usb_back = [] {
#if CAN_USB_SHARED
    if (s_cfg.tx == CAN_DEF_TX && s_cfg.rx == CAN_DEF_RX) board_can_select(false);
#endif
  };
  if (twai_driver_install(&g, &t, &f) != ESP_OK) {
    usb_back();
    set_state("Treiber startet nicht (Pins pruefen)");
    return;
  }
  if (twai_start() != ESP_OK) {
    twai_driver_uninstall();
    usb_back();
    set_state("Start fehlgeschlagen");
    return;
  }
  s_stop = false;
  s_running = true;
  set_state(run_text());
  log_w("CAN: TX %d, RX %d, %lu kbit/s", s_cfg.tx, s_cfg.rx, (unsigned long)(eff_bitrate() / 1000));
  if (xTaskCreate(can_task, "can", 3072, nullptr, 4, &s_task) != pdPASS) {
    stop_bus();
    set_state("kein Speicher für den CAN-Task");
  }
}

}   // namespace

bool can_available() { return true; }

void can_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  Preferences p;
  if (p.begin("can", true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.bitrate = p.getUInt("br", 250000);
    s_cfg.listen_only = p.getBool("lo", true);
    s_cfg.inv_reply = p.getBool("ir", false);
    s_cfg.tx = (int8_t)p.getChar("tx", CAN_DEF_TX);
    s_cfg.rx = (int8_t)p.getChar("rx", CAN_DEF_RX);
    p.end();
  } else {
    s_cfg.tx = CAN_DEF_TX;
    s_cfg.rx = CAN_DEF_RX;
  }
  start_bus();
}

CanConfig can_config() { return s_cfg; }

void can_set_config(const CanConfig &c) {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  stop_bus();
  s_cfg = c;
  Preferences p;
  if (p.begin("can", false)) {
    p.putBool("on", c.on);
    p.putUInt("br", c.bitrate);
    p.putBool("lo", c.listen_only);
    p.putBool("ir", c.inv_reply);
    p.putChar("tx", c.tx);
    p.putChar("rx", c.rx);
    p.end();
  }
  start_bus();
}

CanStatus can_status() {
  CanStatus st;
  st.available = true;
  st.def_tx = CAN_DEF_TX;
  st.def_rx = CAN_DEF_RX;
  st.usb_shared = CAN_USB_SHARED;
  if (!s_mtx) return st;
  Lock l;
  st.running = s_running;
  st.state = s_state;
  st.rx = s_rx;
  st.tx = s_tx;
  st.rx_lost = s_rx_lost;
  st.tx_failed = s_tx_failed;
  st.bus_errors = s_bus_err;
  return st;
}

bool can_send(const CanFrame &f) {
  if (!s_running || eff_listen() || f.len > 8) return false;
  twai_message_t m = {};
  m.identifier = f.id;
  m.extd = f.ext;
  m.rtr = f.rtr;
  m.data_length_code = f.len;
  memcpy(m.data, f.data, f.len);
  if (twai_transmit(&m, pdMS_TO_TICKS(20)) != ESP_OK) return false;
  Lock l;
  s_tx++;
  return true;
}

int can_subscribe(uint32_t want, uint32_t mask, CanHandler h, const char *who) {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  Lock l;
  int hd = s_next_handle++;
  s_subs.push_back({hd, want, mask, h});
  if (who)
    log_w("CAN: %s hört mit – TX %d, RX %d, %lu kbit/s, %s", who, s_cfg.tx, s_cfg.rx, (unsigned long)(eff_bitrate() / 1000),
          s_state.c_str());
  return hd;
}

void can_unsubscribe(int handle) {
  if (!s_mtx) return;
  Lock l;
  for (auto it = s_subs.begin(); it != s_subs.end(); ++it)
    if (it->handle == handle) {
      s_subs.erase(it);
      return;
    }
}

void can_monitor(bool on) {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  Lock l;
  if (on && !s_recent) {
    s_recent = new std::vector<CanFrame>();
    s_recent->reserve(RECENT_N);
    s_recent_pos = 0;
  } else if (!on && s_recent) {
    delete s_recent;
    s_recent = nullptr;
  }
}

std::vector<CanFrame> can_recent() {
  std::vector<CanFrame> r;
  if (!s_mtx) return r;
  Lock l;
  if (!s_recent) return r;
  size_t n = s_recent->size();
  for (size_t i = 0; i < n; i++) r.push_back((*s_recent)[(s_recent_pos + i) % n]);   // aelteste zuerst
  return r;
}

void can_set_tap(void (*fn)(const CanFrame &)) { s_tap = fn; }

void can_force_listen(uint32_t bitrate) {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  twai_timing_config_t tt;
  if (bitrate && !timing_for(bitrate, tt)) bitrate = 0;
  if (bitrate == s_force_br) return;
  bool was = s_running;
  stop_bus();
  s_force_br = bitrate;
  s_last_rx = 0;
  if (was || s_cfg.on) start_bus();
}

uint32_t can_forced() { return s_force_br; }
uint32_t can_last_rx_ms() { return s_last_rx; }

#else   // ---------------------------------------------------------------- ausgebaut bzw. Board ohne CAN

bool can_available() { return false; }
void can_begin() {}
CanConfig can_config() { return CanConfig(); }
void can_set_config(const CanConfig &) {}
CanStatus can_status() {
  CanStatus st;
  st.state = "nicht verfügbar";
  return st;
}
bool can_send(const CanFrame &) { return false; }
int can_subscribe(uint32_t, uint32_t, CanHandler, const char *) { return 0; }
void can_unsubscribe(int) {}
void can_monitor(bool) {}
std::vector<CanFrame> can_recent() { return {}; }
void can_set_tap(void (*)(const CanFrame &)) {}
void can_force_listen(uint32_t) {}
uint32_t can_forced() { return 0; }
uint32_t can_last_rx_ms() { return 0; }

#endif

bool can_bitrate_ok(uint32_t br) {
  return br == 50000 || br == 100000 || br == 125000 || br == 250000 || br == 500000 || br == 1000000;
}

std::string can_frame_text(const CanFrame &f) {
  char b[64];
  int n = snprintf(b, sizeof(b), f.ext ? "%08lX [%u]" : "%03lX [%u]", (unsigned long)f.id, (unsigned)f.len);
  for (int i = 0; i < f.len && n < (int)sizeof(b) - 4; i++) n += snprintf(b + n, sizeof(b) - n, " %02X", f.data[i]);
  if (f.rtr) snprintf(b + n, sizeof(b) - n, " RTR");
  return b;
}
