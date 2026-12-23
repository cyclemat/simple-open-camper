// Sensoren am Kabel direkt am Panel – siehe wsens.h
#include "app_config.h"
#include "wsens.h"
#if !PANEL_SATELLITE && WITH_WSENS
#include <Arduino.h>
#include <vector>
#include "pt_ext.h"

namespace {
TaskHandle_t s_task = nullptr;

std::vector<SatPoint> ws_points() {
  std::vector<SatPoint> v;
  sat_sens_points(v);
  return v;
}
uint32_t ws_version() { return sat_sens_version(); }
// Luefter (Leistung dimmbar, Automatik an/aus)
bool ws_sw(uint8_t idx, bool on, std::string *err) {
  if (sat_sens_switch(idx, on ? 1 : 0)) return true;
  if (err) *err = "Lüfter nicht eingerichtet";
  return false;
}
bool ws_dim(uint8_t idx, int pct, std::string *err) {
  if (sat_sens_switch(idx, (uint8_t)(SAT_VAL_BRI0 + constrain(pct, 0, 100)))) return true;
  if (err) *err = "Lüfter nicht eingerichtet";
  return false;
}
const PtExt WS_EXT = {WSENS_SAT_ID, "Sensoren am Kabel", ws_points, ws_version, ws_sw, ws_dim};

// Messen blockiert je Sensor kurz (Ultraschall, ADS1115 bis ~0,2 s) – darum nicht in der Oberflaeche
void ws_task(void *) {
  for (;;) {
    sat_sens_loop();
    vTaskDelay(pdMS_TO_TICKS(sat_sens_tick_ms()));   // 20 ms nur mit Kontakten (Entprellen), sonst 200 ms
  }
}
}  // namespace

void wsens_begin() {
  sat_sens_begin();
  pt_ext_add(&WS_EXT);
  wsens_check();
}

void wsens_check() {
  if (s_task || !sat_sens_any()) return;
  // Stapel im internen RAM (der Durchflusszaehler schreibt in den Flash); Luefter lesen ihre Temperatur ueber die
  // Punktliste des Panels -> 5 KB (auch fuer spaeter angelegte Luefter)
  if (xTaskCreate(ws_task, "wsens", 5120, nullptr, 1, &s_task) != pdPASS) {
    s_task = nullptr;
    log_e("Sensoren am Kabel: Task startet nicht");
  }
}
#endif
