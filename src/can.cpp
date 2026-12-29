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
// Treiber: ESP32, C3, C6, S3, P4 nutzen weiter den bisherigen TWAI-Treiber (driver/twai.h). Der ESP32-C5 hat einen
// neuen CAN-Baustein (CAN FD), fuer den es nur den neuen Treiber gibt (esp_twai.h) – dort CAN_NEW_DRV.
#if defined(CONFIG_IDF_TARGET_ESP32C5)
#define CAN_NEW_DRV 1
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "freertos/queue.h"
#else
#define CAN_NEW_DRV 0
#include "driver/twai.h"
#endif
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
bool (*volatile s_virt)(const CanFrame &) = nullptr;   // CAN-Bruecke: virtueller Bus statt des eigenen Anschlusses
volatile uint32_t s_last_rx = 0;
std::vector<CanFrame> *s_recent = nullptr;   // nur wenn der Mitschnitt an ist
size_t s_recent_pos = 0;
const size_t RECENT_N = 16;

struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};

#if !CAN_NEW_DRV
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
#endif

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

// ---------------------------------------------------------------- Treiber-Schicht (alt / neu)
// drv_install: nullptr = laeuft, sonst Fehlertext. drv_poll: Zaehler auffrischen; 0 = unbekannt, 1 = laeuft,
// 2 = Bus aus (Wiederanlauf angestossen).
#if CAN_NEW_DRV
twai_node_handle_t s_node = nullptr;
QueueHandle_t s_q = nullptr;                 // empfangene Nachrichten aus dem Interrupt
volatile uint32_t s_q_lost = 0, s_txfail_isr = 0;
// Der neue Treiber merkt sich beim Senden nur den Zeiger -> Nachricht samt Daten muss bis zum Sendeende bestehen
struct TxSlot {
  twai_frame_t fr;
  uint8_t d[8];
  volatile bool busy;
};
TxSlot s_txs[8];

bool on_rx(twai_node_handle_t h, const twai_rx_done_event_data_t *, void *) {
  uint8_t buf[8];
  twai_frame_t fr = {};
  fr.buffer = buf;
  fr.buffer_len = sizeof(buf);
  BaseType_t woken = pdFALSE;
  if (twai_node_receive_from_isr(h, &fr) == ESP_OK && !fr.header.fdf) {   // CAN-FD-Rahmen wertet hier niemand aus
    CanFrame f;
    f.id = fr.header.id;
    f.ext = fr.header.ide;
    f.rtr = fr.header.rtr;
    f.len = fr.header.dlc > 8 ? 8 : (uint8_t)fr.header.dlc;
    memcpy(f.data, buf, f.len);
    if (!s_q || xQueueSendFromISR(s_q, &f, &woken) != pdTRUE) s_q_lost = s_q_lost + 1;
  }
  return woken == pdTRUE;
}

bool on_tx(twai_node_handle_t, const twai_tx_done_event_data_t *e, void *) {
  for (auto &s : s_txs)
    if (&s.fr == e->done_tx_frame) {
      s.busy = false;
      break;
    }
  if (!e->is_tx_success) s_txfail_isr = s_txfail_isr + 1;
  return false;
}

const char *drv_install(int tx, int rx, uint32_t br, bool listen, int rxq) {
  s_q = xQueueCreate(rxq, sizeof(CanFrame));
  if (!s_q) return "kein Speicher für den CAN-Empfang";
  for (auto &s : s_txs) s.busy = false;
  s_q_lost = 0;
  s_txfail_isr = 0;
  twai_onchip_node_config_t c = {};
  c.io_cfg.tx = (gpio_num_t)tx;
  c.io_cfg.rx = (gpio_num_t)rx;
  c.io_cfg.quanta_clk_out = GPIO_NUM_NC;
  c.io_cfg.bus_off_indicator = GPIO_NUM_NC;
  c.bit_timing.bitrate = br;
  c.fail_retry_cnt = -1;   // wie der alte Treiber: wiederholen, bis es klappt oder der Bus abschaltet
  c.tx_queue_depth = 8;
  c.flags.enable_listen_only = listen;
  if (twai_new_node_onchip(&c, &s_node) != ESP_OK) {
    s_node = nullptr;
    vQueueDelete(s_q);
    s_q = nullptr;
    return "Treiber startet nicht (Pins pruefen)";
  }
  twai_event_callbacks_t cb = {};
  cb.on_rx_done = on_rx;
  cb.on_tx_done = on_tx;
  if (twai_node_register_event_callbacks(s_node, &cb, nullptr) != ESP_OK || twai_node_enable(s_node) != ESP_OK) {
    twai_node_delete(s_node);
    s_node = nullptr;
    vQueueDelete(s_q);
    s_q = nullptr;
    return "Start fehlgeschlagen";
  }
  return nullptr;
}

void drv_uninstall() {
  if (s_node) {
    twai_node_disable(s_node);
    twai_node_delete(s_node);
    s_node = nullptr;
  }
  if (s_q) {
    vQueueDelete(s_q);
    s_q = nullptr;
  }
}

bool drv_recv(CanFrame &f, uint32_t wait_ms) { return s_q && xQueueReceive(s_q, &f, pdMS_TO_TICKS(wait_ms)) == pdTRUE; }

int drv_poll() {
  twai_node_status_t st;
  twai_node_record_t rec;
  if (!s_node || twai_node_get_info(s_node, &st, &rec) != ESP_OK) return 0;
  {
    Lock l;
    s_rx_lost = s_q_lost;
    s_tx_failed = s_txfail_isr;
    s_bus_err = rec.bus_err_num;
  }
  if (st.state == TWAI_ERROR_BUS_OFF) {
    twai_node_recover(s_node);
    return 2;
  }
  return 1;
}

bool drv_send(const CanFrame &f) {
  Lock l;   // can_send kommt aus mehreren Tasks
  if (!s_node) return false;
  for (auto &s : s_txs) {
    if (s.busy) continue;
    s.fr = {};
    s.fr.header.id = f.id;
    s.fr.header.ide = f.ext;
    s.fr.header.rtr = f.rtr;
    s.fr.header.dlc = f.len;
    memcpy(s.d, f.data, f.len);
    s.fr.buffer = s.d;
    s.fr.buffer_len = f.len;
    s.busy = true;
    if (twai_node_transmit(s_node, &s.fr, 20) != ESP_OK) {
      s.busy = false;
      return false;
    }
    return true;
  }
  return false;   // alle Sendeplaetze warten noch (keine Bestaetigung vom Bus)
}
#else
const char *drv_install(int tx, int rx, uint32_t br, bool listen, int rxq) {
  twai_timing_config_t t;
  if (!timing_for(br, t)) return "Bitrate nicht unterstützt";
  twai_general_config_t g =
      TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)tx, (gpio_num_t)rx, listen ? TWAI_MODE_LISTEN_ONLY : TWAI_MODE_NORMAL);
  g.rx_queue_len = rxq;
  g.tx_queue_len = listen ? 0 : 8;
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &t, &f) != ESP_OK) return "Treiber startet nicht (Pins pruefen)";
  if (twai_start() != ESP_OK) {
    twai_driver_uninstall();
    return "Start fehlgeschlagen";
  }
  return nullptr;
}

void drv_uninstall() {
  twai_stop();
  twai_driver_uninstall();
}

bool drv_recv(CanFrame &f, uint32_t wait_ms) {
  twai_message_t m;
  if (twai_receive(&m, pdMS_TO_TICKS(wait_ms)) != ESP_OK) return false;
  f.id = m.identifier;
  f.ext = m.extd;
  f.rtr = m.rtr;
  f.len = m.data_length_code > 8 ? 8 : m.data_length_code;
  memcpy(f.data, m.data, f.len);
  return true;
}

int drv_poll() {
  twai_status_info_t st;
  if (twai_get_status_info(&st) != ESP_OK) return 0;
  {
    Lock l;
    s_rx_lost = st.rx_missed_count + st.rx_overrun_count;
    s_tx_failed = st.tx_failed_count;
    s_bus_err = st.bus_error_count;
  }
  if (st.state == TWAI_STATE_BUS_OFF) {   // zu viele Fehler: Bus abgeschaltet -> wieder anlaufen lassen
    twai_initiate_recovery();
    return 2;
  }
  if (st.state == TWAI_STATE_STOPPED) {
    twai_start();
    return 0;
  }
  return st.state == TWAI_STATE_RUNNING ? 1 : 0;
}

bool drv_send(const CanFrame &f) {
  twai_message_t m = {};
  m.identifier = f.id;
  m.extd = f.ext;
  m.rtr = f.rtr;
  m.data_length_code = f.len;
  memcpy(m.data, f.data, f.len);
  return twai_transmit(&m, pdMS_TO_TICKS(20)) == ESP_OK;
}
#endif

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
    CanFrame f;
    if (drv_recv(f, 200)) {
      f.ms = millis();
      deliver(f);
    }
    if (millis() - t_stat > 1000) {
      t_stat = millis();
      int r = drv_poll();
      if (r == 2) {
        set_state("Bus aus (zu viele Fehler) – starte neu");
      } else if (r == 1) {
        set_state(run_text());
        if (s_cfg.inv_reply && !eff_listen()) send_inv_alive();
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
  drv_uninstall();
  s_running = false;
  set_state("aus");
#if CAN_USB_SHARED
  if (s_cfg.tx == CAN_DEF_TX && s_cfg.rx == CAN_DEF_RX) board_can_select(false);   // Pins wieder an USB
#endif
}

void start_bus() {
  if (s_running || !s_cfg.on || s_virt) return;   // CAN-Bruecke laeuft: der eigene Anschluss ruht
  if (s_cfg.tx < 0 || s_cfg.rx < 0 || s_cfg.tx == s_cfg.rx) {
    set_state("Pins fehlen (RX/TX eintragen)");
    return;
  }
  if (!can_bitrate_ok(eff_bitrate())) {
    set_state("Bitrate nicht unterstützt");
    return;
  }
#if CAN_USB_SHARED
  // eingebauter CAN (Waveshare 7"/7B): GPIO 19/20 von USB auf CAN umschalten – die Buchse „USB“ geht danach nicht, „UART“ schon
  if (s_cfg.tx == CAN_DEF_TX && s_cfg.rx == CAN_DEF_RX) board_can_select(true);
#endif
  // Empfangspuffer: Fahrzeugbusse sind voller
  const char *err = drv_install(s_cfg.tx, s_cfg.rx, eff_bitrate(), eff_listen(), s_force_br ? 32 : 16);
  if (err) {
#if CAN_USB_SHARED
    if (s_cfg.tx == CAN_DEF_TX && s_cfg.rx == CAN_DEF_RX) board_can_select(false);
#endif
    set_state(err);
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
  st.running = s_running || s_virt;
  st.state = s_state;
  st.rx = s_rx;
  st.tx = s_tx;
  st.rx_lost = s_rx_lost;
  st.tx_failed = s_tx_failed;
  st.bus_errors = s_bus_err;
  return st;
}

bool can_send(const CanFrame &f) {
  if (auto v = s_virt) {   // CAN-Bruecke: an beide Seiten, nur wenn Senden erlaubt ist
    if (eff_listen() || f.len > 8 || !v(f)) return false;
    Lock l;
    s_tx++;
    return true;
  }
  if (!s_running || eff_listen() || f.len > 8) return false;
  if (!drv_send(f)) return false;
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
  if (bitrate && !can_bitrate_ok(bitrate)) bitrate = 0;
  if (bitrate == s_force_br) return;
  bool was = s_running;
  stop_bus();
  s_force_br = bitrate;
  s_last_rx = 0;
  if (was || s_cfg.on) start_bus();
}

uint32_t can_forced() { return s_force_br; }
uint32_t can_last_rx_ms() { return s_last_rx; }

void can_virtual_begin(bool (*send)(const CanFrame &), const char *state) {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  stop_bus();
  s_last_rx = 0;
  s_virt = send;
  set_state(state);
}

void can_virtual_end() {
  if (!s_virt) return;
  s_virt = nullptr;
  set_state("aus");
  start_bus();
}

void can_virtual_rx(const CanFrame &f) {
  if (s_virt) deliver(f);
}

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
void can_virtual_begin(bool (*)(const CanFrame &), const char *) {}
void can_virtual_end() {}
void can_virtual_rx(const CanFrame &) {}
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
