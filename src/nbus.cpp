// N-BUS (NDS / Büttner / Dometic) passiv am Kabel mitlesen – siehe nbus.h.
// Protokollwissen aus Wannesgarrevoet/nbus-esp32 (MIT) und der privaten App-Auswertung – eigene Umsetzung.
#include "app_config.h"
#include "panel_pins.h"
#include "nbus.h"
#include "btmod.h"
#if WITH_NBUS
#include <Arduino.h>
#include <Preferences.h>
#include <mutex>
#include <string.h>
#include "driver/gpio.h"
#include "soc/soc_caps.h"
#include "serport.h"
#include "i18n/i18n.h"
// andere Kabel-Module für die Belegungsprüfung
#include "gps.h"
#include "lin_heat.h"
#include "cibus.h"
#include "hobby.h"
#include "votronic.h"
#include "meshtastic.h"
#include "modem.h"
#include "zb_direct.h"
#include "masscombi.h"

namespace {
std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

NbusCfg s_cfg;
NbusHandler s_handler;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;

// Zustand (nur Anzeige)
uint32_t s_frames = 0, s_bad = 0, s_data_ms = 0;
uint8_t s_last_nad = 0;
std::string s_status;

const uint32_t NBUS_BAUD = 19200;
const uint32_t FRAME_GAP_US = 1500;   // Idle-Lücke trennt die LIN-Rahmen (ein Zeichen bei 19200 ≈ 520 µs)
const size_t RXWIN = 64;

void set_status(const std::string &s) {
  Lock l;
  s_status = s;
}

bool pin_hit(int a, int b) { return a >= 0 && a == b; }

// LIN-Classic-Prüfsumme über die Datenbytes (ohne PID): Summe mit Übertrag-Umlauf, dann invertiert.
uint8_t checksum(const uint8_t *d, int n) {
  uint16_t s = 0;
  for (int i = 0; i < n; i++) {
    s += d[i];
    if (s > 0xFF) s -= 0xFF;
  }
  return (uint8_t)~s;
}

// Ein Fenster (zwischen zwei Idle-Lücken) auswerten: erstes 0x55, PID 0x7D (Slave-Antwort), dann 8 Datenbytes
// NAD,PCI,SID,reg,d0..d3 + Prüfsumme. Nur Antwortrahmen (PCI 0x06, SID 0xF4) werden weitergereicht.
void process_window(const uint8_t *buf, size_t len, NbusHandler h) {
  for (size_t i = 0; i + 1 < len; i++) {
    if (buf[i] != 0x55) continue;
    if (buf[i + 1] != 0x7D) return;   // kein Slave-Antwort-Rahmen (z. B. 0x3C Master-Anfrage) – Fenster verwerfen
    size_t ds = i + 2;
    if (len - ds < 8) return;         // noch nicht genug Datenbytes
    const uint8_t *d = buf + ds;
    if (len - ds >= 9 && checksum(d, 8) != d[8]) {   // Prüfsumme vorhanden und falsch
      Lock l;
      s_bad++;
      return;
    }
    if (d[1] == 0x06 && d[2] == 0xF4) {   // Single Frame + positive Response
      {
        Lock l;
        s_frames++;
        s_data_ms = millis() | 1;
        s_last_nad = d[0];
      }
      if (h) h(d[0], d[3], d + 4);
    }
    return;   // nur eine Antwort je Fenster
  }
}

void task(void *) {
  NbusCfg c;
  {
    Lock l;
    c = s_cfg;
  }
  std::string err;
  SerPort *sp = serport_open(c.uart, c.rx, -1, NBUS_BAUD, 256, &err, "N-BUS");   // nur lesen: TX = -1
  if (!sp) {
    set_status(err.empty() ? std::string(tr("Schnittstelle nicht verfügbar")) : err);
    Lock l;
    s_task = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  SerPort &ser = *sp;
  set_status(tr("Warte auf Rahmen …"));
  uint8_t buf[RXWIN];
  size_t len = 0;
  uint32_t last_us = micros();
  while (!s_stop) {
    bool got = false;
    while (ser.available() > 0) {
      int b = ser.read();
      if (b < 0) break;
      if (len < RXWIN) buf[len++] = (uint8_t)b;
      last_us = micros();
      got = true;
    }
    if (len > 0 && ((micros() - last_us) > FRAME_GAP_US || len >= RXWIN)) {
      NbusHandler h;
      {
        Lock l;
        h = s_handler;   // frisch lesen: bms.cpp hängt den Handler evtl. erst nach dem Task-Start ein
      }
      process_window(buf, len, h);
      len = 0;
    }
    if (!got) vTaskDelay(pdMS_TO_TICKS(1));
  }
  delete sp;
  Lock l;
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void start_task() {
  Lock l;
  if (s_task || !s_cfg.on || s_cfg.rx < 0) return;
  s_stop = false;
  s_frames = s_bad = s_data_ms = 0;
  s_last_nad = 0;
  xTaskCreatePinnedToCore(task, "nbus", 4096, nullptr, 2, &s_task, 1);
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
  if (!p.begin("nbus", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.uart = p.getChar("un", 1);
  s_cfg.rx = p.getChar("rx", -1);
  p.end();
}
void save() {
  Preferences p;
  if (!p.begin("nbus", false)) return;
  p.putBool("on", s_cfg.on);
  p.putChar("un", s_cfg.uart);
  p.putChar("rx", s_cfg.rx);
  p.end();
}
}  // namespace

// ---------------------------------------------------------------- öffentlich
void nbus_begin() {
  {
    Lock l;
    load();
  }
  start_task();
}

NbusCfg nbus_cfg() {
  Lock l;
  return s_cfg;
}

bool nbus_available() {
  Lock l;
  return s_cfg.on && s_cfg.rx >= 0;
}

void nbus_set_handler(NbusHandler h) {
  Lock l;
  s_handler = h;
}

bool nbus_uses(int uart, int rx, int tx) {
  Lock l;
  if (!s_cfg.on) return false;
  return uart == s_cfg.uart || pin_hit(s_cfg.rx, rx) || pin_hit(s_cfg.rx, tx);
}

std::string nbus_set(const NbusCfg &in) {
  NbusCfg c = in;
  if (c.on) {
    if (serport_is_ext(c.uart)) {
      if (!serport_ext_ok(c.uart)) return tr("Diesen SC16IS752 unter „Sensoren am Kabel“ einrichten");
      c.rx = -1;   // Pins hängen am Baustein
    } else {
      if (!serport_pin_uart_ok(c.uart, SOC_UART_HP_NUM) || c.rx < 0) return tr("Schnittstelle und RX-Pin einstellen");
      if (!GPIO_IS_VALID_GPIO(c.rx)) return tr("Diesen Pin gibt es nicht");
    }
    {
      std::string e = panel_pins_io_conflict({c.rx});
      if (!e.empty()) return e;
    }
    if (btmod_hci_uart() >= 0 && btmod_hci_uart() == c.uart) return tr("Diese Schnittstelle nutzt schon das BT-Modul");
    if (gps_uses(c.uart, c.rx, -1)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der GPS-Empfänger");
    LinCfg lc = lin_cfg();
    if (lin_dev() != LIN_OFF && (lc.uart == c.uart || pin_hit(lc.rx, c.rx) || pin_hit(lc.tx, c.rx) || pin_hit(lc.en, c.rx)))
      return tr("Diese Schnittstelle oder dieser Pin nutzt schon die Heizung am Kabel");
    if (cibus_uses(c.uart, c.rx, -1)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)");
    if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart))
      return tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)");
    if (mesh_uses(c.uart, c.rx, -1)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon Meshtastic");
    if (modem_uses(c.uart, c.rx, -1)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon das Mobilfunk-Modem");
    if (masscombi_uses(c.uart, c.rx, -1)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der Mass Combi (QRS232)");
#if WITH_ZB_DIRECT
    if (zbd_enabled() && (c.uart == (int)ZBD_UART || c.rx == ZBD_RX || c.rx == ZBD_TX))
      return tr("Diese Schnittstelle oder dieser Pin nutzt schon das Zigbee-Modul");
#endif
  }
  bool restart;
  {
    Lock l;
    restart = c.on != s_cfg.on || c.uart != s_cfg.uart || c.rx != s_cfg.rx;
  }
  if (restart) stop_task();
  {
    Lock l;
    s_cfg = c;
    save();
  }
  if (restart) start_task();
  return "";
}

NbusInfo nbus_info() {
  NbusInfo i;
  Lock l;
  i.running = s_task != nullptr;
  i.frames = s_frames;
  i.bad = s_bad;
  i.last_nad = s_last_nad;
  i.data = s_data_ms && millis() - s_data_ms < 30000;
  if (!s_cfg.on) i.status = tr("N-BUS ist ausgeschaltet");
  else if (s_cfg.rx < 0 && !serport_is_ext(s_cfg.uart)) i.status = tr("RX-Pin einstellen");
  else if (i.data) i.status = tr("Empfängt");
  else i.status = s_status.empty() ? std::string(tr("Warte auf Rahmen …")) : s_status;
  return i;
}

void nbus_debug() {
  NbusInfo i = nbus_info();
  NbusCfg c = nbus_cfg();
  log_printf("N-BUS: %s, UART %d, RX %d, Rahmen %lu, verworfen %lu, zuletzt NAD 0x%02X\n",
             i.running ? "laeuft" : "aus", c.uart, c.rx, (unsigned long)i.frames, (unsigned long)i.bad, i.last_nad);
  log_printf("  Zustand: %s\n", i.status.c_str());
}
#endif
