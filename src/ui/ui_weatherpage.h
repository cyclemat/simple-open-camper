// Wetter als ganze Seite (Seiten-Art "weather" im Layout, Webeditor: Seite -> "Ganze Seite: Wetter"), Issue #20:
// oben "Jetzt" (Symbol, Temperatur, Wetterlage, Ort, gefuehlt, Wind, Boeen, Luftfeuchte, Luftdruck, Sonne),
// darunter die naechsten Tage (quer nebeneinander, hochkant untereinander). Daten: weather.cpp (Open-Meteo).
// Schalter WITH_WEATHERPAGE: eckige Panels mit WITH_WEATHER. Ab Werk ohne Wirkung – erscheint erst, wenn im Webeditor
// eine Seite darauf gestellt wird. Eigener Timer nur, solange die Seite angezeigt wird.
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../weather.h"

#ifndef WITH_WEATHERPAGE
#if WITH_WEATHER && !UI_ROUND && !SOC_VICTRON_EDITION
#define WITH_WEATHERPAGE 1
#else
#define WITH_WEATHERPAGE 0
#endif
#endif

#if WITH_WEATHERPAGE
void ui_weatherpage_build(lv_obj_t *parent);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_weatherpage_forget();                  // parent wurde geleert – Zeiger und Timer vergessen
#endif
