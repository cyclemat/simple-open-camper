// Wasserwaage als ganze Seite (Seiten-Art "level" im Layout, Webeditor: Seite -> "Ganze Seite: Wasserwaage"):
// gross in der Mitte die Draufsicht mit den Raedern (cm zum Anheben bzw. Keilhoehe) und die Libelle, darueber, was zu
// tun ist, und die Neigung laengs/quer. Dieselbe Anzeige wie beim Antippen der Wasserwaagen-Kachel, nur groesser.
// Schalter WITH_LEVELPAGE: eckige Panels ab 800 x 480 mit Wasserwaage (nicht rund, nicht Victron Edition). Ab Werk
// ohne Wirkung – erscheint erst, wenn im Webeditor eine Seite darauf gestellt wird. Frischt sich nur auf, solange die
// Seite angezeigt wird (eigener Timer, beim Verlassen weg).
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../level.h"

#ifndef WITH_LEVELPAGE
#if WITH_LEVEL && !UI_ROUND && (LCD_H_RES >= 800 || UI_PORTRAIT) && !SOC_VICTRON_EDITION
#define WITH_LEVELPAGE 1
#else
#define WITH_LEVELPAGE 0
#endif
#endif

#if WITH_LEVELPAGE
// rot: Libelle und Fahrzeug gedreht, 0/1/2/3 = 0/90/180/270 Grad im Uhrzeigersinn (Panel quer bzw. verkehrt eingebaut)
void ui_levelpage_build(lv_obj_t *parent, uint8_t rot = 0);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_levelpage_forget();                  // parent wurde geleert – Zeiger und Timer vergessen
#endif
