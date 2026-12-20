// E-Block als ganze Seite (Seiten-Art "eblock" im Layout, Webeditor: Seite -> "Ganze Seite: E-Block"):
// oben gross die Schalter (CBE: 12-V-Verbraucher mit Rueckfrage, Wasserpumpe; Nordelettronica: Licht innen/aussen,
// Wasserpumpe), darunter Tanks, Temperaturen, Spannungen und Eingaenge. Quellen: CBE DS-300 (cbe.cpp, nur P4) und
// Nordelettronica NE185/NE355 (rs485.cpp) sowie Swift/Sterling-Wohnwagen am CAN-Bus (swiftcan.cpp). Schalter WITH_EBPAGE: eckige Panels ab 800 Pixel Breite mit einer der
// beiden Anbindungen. Ab Werk ohne Wirkung – erscheint erst, wenn im Webeditor eine Seite darauf gestellt wird.
// Frischt sich nur auf, solange die Seite angezeigt wird (eigener Timer, beim Verlassen weg).
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../cbe.h"
#include "../rs485.h"
#include "../swiftcan.h"

#ifndef WITH_EBPAGE
#if (WITH_CBE || WITH_RS485 || WITH_SWIFTCAN) && !UI_ROUND && (LCD_H_RES >= 800 || UI_PORTRAIT) && !SOC_VICTRON_EDITION
#define WITH_EBPAGE 1
#else
#define WITH_EBPAGE 0
#endif
#endif

#if WITH_EBPAGE
void ui_ebpage_build(lv_obj_t *parent);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_ebpage_forget();                  // parent wurde geleert – Zeiger und Timer vergessen
#endif
