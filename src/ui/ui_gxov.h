// Victron-Uebersicht als ganze Seite (Seiten-Art "gx" im Layout) – Aufbau wie Victron GUI v2 (Kurzinfo, Uebersicht,
// Fuellstaende, Meldungen, Einstellungen), eigene Umsetzung im Simple-Open-Camper-Design.
// Schalter: WITH_GXOV (Vorgabe: alle eckigen Panels mit 1024 x 600 – Waveshare 7", Elecrow CrowPanel P4 7" und die
// 9"/10,1"-Panels mit dessen Firmware, voll und Victron Edition; das Layout ist fuer diese Groesse gebaut). Ab Werk ohne
// Wirkung: erscheint erst, wenn im Webeditor eine Seite auf "Victron-Übersicht" gestellt wird.
#pragma once
#include <lvgl.h>
#include <math.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "../app_config.h"

// Runde Panels (1,46" 360 x 360, 4" 720 x 720): eigene Kreis-Ansichten, ein Eintrag in der Kachelfolge,
// hoch/runter = Bereiche (Kurzinfo, Uebersicht, je Tank/Sensor, Meldungen, Einstellungen als Drehliste).
#ifndef WITH_GXOV
#if UI_ROUND || (LCD_H_RES == 1024 && LCD_V_RES == 600) || (LCD_H_RES == 800 && LCD_V_RES == 480) || \
    (LCD_H_RES == 600 && LCD_V_RES == 1024)   // Hochkant-Firmware (P4)
#define WITH_GXOV 1
#else
#define WITH_GXOV 0
#endif
#endif

#if WITH_GXOV
// Ein Tank oder Temperatursensor fuer "Füllstände" – vom Cerbo GX oder einem Sensor am Panel (Gas, Bluetooth).
// Ohne LVGL: auch der Webserver liest die Liste (Webeditor: Sensoren an-/abwaehlen).
struct GxLevel {
  std::string key, name, src;   // key: "gx:tank<n>", "gx:temp<n>", Gas-/Victron-Schluessel, Tankmodul "<key>#<kanal>"
  bool tank = true;             // false = Temperatursensor
  float pct = NAN;              // Tank: Fuellstand %
  std::string amount;           // Tank: "72 l von 100 l", "6,4 kg" …
  uint32_t color = 0x3C8DFF;    // Farbe des Inhalts (RGB)
  uint8_t icon = 0;             // 0 Wasser, 1 Gas, 2 Kraftstoff, 3 Abwasser, 4 Temperatur
  bool waste = false;           // Abwasser: wenig ist gut (keine rote Warnung)
  float temp = NAN, hum = NAN;  // Sensor: °C, % Luftfeuchte
};
std::vector<GxLevel> gxov_levels();
std::string gxov_level_value(const GxLevel &l);   // "72 %", "21,4 °C"

void ui_gxov_build(lv_obj_t *parent, const std::vector<std::string> &hide);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_gxov_update();                  // Werte neu (nur wenn die Seite angezeigt wird)
void ui_gxov_forget();                  // parent wurde geleert – Zeiger vergessen
std::string ui_gxov_live_json();        // Live-Ansicht: Werte aller Unterseiten als JSON (nur UI-Task)
void ui_gxov_live_page(int page);       // Live-Ansicht zeigt diese Seite der GX-Einstellungen (-1 = keine; jeder Task)
void ui_gxov_live_sync();               // deren GX-Pfade an-/abmelden (nur UI-Task)
int ui_gxov_live_set(int idx, float value);   // Wert schreiben: 0 gesendet, 1 abgelehnt, 2 GX nicht verbunden
#if UI_ROUND
#define GXOV_ROUND_KEY "gxov:"          // Eintrag der Kachelfolge: "gxov:<Seiten-ID>"
int ui_gxov_round_pages(const std::vector<std::string> &hide);   // Anzahl Bereiche (hoch/runter)
void ui_gxov_round_build(lv_obj_t *parent, const std::vector<std::string> &hide, int page);
bool ui_gxov_round_knob(int steps, int button);   // Drehknopf: true = verbraucht (Einstellungsliste, Quittieren)
#endif
#endif
