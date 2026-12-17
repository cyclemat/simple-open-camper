// Lauftext-Kacheln am Panel (Daten: ../ticker.h). Eine Kachel mit Text, der nach links durchlaeuft (LVGL-Laufschrift,
// kein Task), fest steht oder blinkt – Farbe, Groesse, Tempo und Symbol aus den Einstellungen des Lauftexts.
// Schalter WITH_TICKER_UI: eckige Panels (nicht rund). Ohne Lauftext-Kacheln auf der Seite: keine Objekte, keine Arbeit.
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../layout.h"
#include "../ticker.h"

#ifndef WITH_TICKER_UI
#if WITH_TICKER && !UI_ROUND
#define WITH_TICKER_UI 1
#else
#define WITH_TICKER_UI 0
#endif
#endif

#if WITH_TICKER_UI
bool ui_ticker_tile(lv_obj_t *parent, const Tile &t);   // true = war eine Lauftext-Kachel und ist gebaut
void ui_ticker_update(bool force);                       // Text/Einstellung geaendert? (aus tiles_update)
void ui_ticker_forget();                                 // parent wurde geleert – Zeiger vergessen
#endif
