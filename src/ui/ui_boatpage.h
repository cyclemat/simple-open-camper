// Bootsinstrumente als ganze Seite (Seiten-Art "boat" im Layout, Webeditor: Seite -> "Ganze Seite: Bootsinstrumente"):
// links die Windrose (scheinbarer Wind gelb, wahrer Wind blau, Bug oben, Steuerbord gruen, Backbord rot), rechts
// Karten fuer Tiefe, Fahrt, Kurs, wahren Wind, Wasser/Luftdruck und den Ankeralarm. Antippen der Anker-Karte oeffnet
// das Ankerfenster (Kreis mit Anker und Boot, Anker setzen/lichten, Radius, Alarm stumm).
// Schalter WITH_BOATPAGE: nur in der NMEA-2000-Firmware (WITH_N2K), eckige Panels ab 800 Pixel Breite. Ab Werk ohne
// Wirkung – erscheint erst, wenn im Webeditor eine Seite darauf gestellt wird. Frischt sich nur auf, solange die
// Seite angezeigt wird (eigener Timer, beim Verlassen weg). BETA, an keinem Boot getestet.
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../n2k.h"

#ifndef WITH_BOATPAGE
#if WITH_N2K && !UI_ROUND && (LCD_H_RES >= 800 || UI_PORTRAIT)
#define WITH_BOATPAGE 1
#else
#define WITH_BOATPAGE 0
#endif
#endif

#if WITH_BOATPAGE
void ui_boatpage_build(lv_obj_t *parent);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_boatpage_forget();                  // parent wurde geleert – Zeiger und Timer vergessen
#endif
