// Panel-Info (Issue #32): Werte zur Stabilitaet des Panels fuer Kacheln und Regeln – nur bei eingeschaltetem
// Debug-Log. Siehe panel_info.h.
#include "app_config.h"
#include "panel_info.h"
#if WITH_PANEL_INFO

#include <Arduino.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <math.h>
#include "dbglog.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

// Grund des letzten Neustarts; bad = unerwartet (Absturz, Watchdog, Spannungseinbruch)
const char *reset_reason(bool &bad) {
  bad = false;
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Einschalten";
    case ESP_RST_SW: return "Neustart per Software";
    case ESP_RST_EXT: return "Reset-Taste";
    case ESP_RST_DEEPSLEEP: return "Aufwachen";
    case ESP_RST_PANIC: bad = true; return "Absturz";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: bad = true; return "Watchdog";
    case ESP_RST_BROWNOUT: bad = true; return "Spannungseinbruch";
    default: return "unbekannt";
  }
}

std::vector<SatPoint> pi_points() {
  std::vector<SatPoint> r;
  if (!dbglog_on()) return r;   // nur mit eingeschaltetem Debug-Log
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, float v, bool on) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = k == SP_INPUT || !isnan(v);
    p.value = v;
    p.on = on;
    p.age_s = 0;
    r.push_back(p);
  };
  const uint32_t IN = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  add(SP_ANALOG, 1, tr("Laufzeit"), SC_NONE, "h", millis() / 3600000.0f, false);
  add(SP_ANALOG, 2, tr("Speicher frei (intern)"), SC_NONE, "KB", heap_caps_get_free_size(IN) / 1024.0f, false);
  add(SP_ANALOG, 3, tr("Größter freier Block (intern)"), SC_NONE, "KB", heap_caps_get_largest_free_block(IN) / 1024.0f, false);
  add(SP_ANALOG, 4, tr("Tiefstwert frei seit Start (intern)"), SC_NONE, "KB", heap_caps_get_minimum_free_size(IN) / 1024.0f, false);
  size_t ps = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
  add(SP_ANALOG, 5, tr("PSRAM frei"), SC_NONE, "KB", ps ? heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024.0f : NAN, false);
  int rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
  add(SP_ANALOG, 6, tr("WLAN-Signal"), SC_NONE, "dBm", rssi ? (float)rssi : NAN, false);
  bool bad = false;
  const char *why = reset_reason(bad);
  add(SP_INPUT, 1, tr("Letzter Neustart unerwartet"), SC_BINARY, "", bad ? 1 : 0, bad);
  r.back().status = tr(why);
  return r;
}

// Kacheln alle 5 s neu zeichnen (die Werte aendern sich laufend)
uint32_t pi_version() { return dbglog_on() ? millis() / 5000 + 1 : 0; }

const PtExt PI_EXT = {PANEL_INFO_SAT_ID, "Panel-Info (Debug-Log)", pi_points, pi_version, nullptr};

}   // namespace

void panel_info_begin() { pt_ext_add(&PI_EXT); }

#endif
