// Heizung als ganze Seite (Seiten-Art "heat" im Layout, Webeditor: Seite -> "Ganze Seite: Heizung") – grosse Uebersicht
// im Stil der Victron-Uebersicht: Raum, Boiler, Energie/Versorgung als drei Felder mit allen Bedienelementen, darunter
// Zustand und Meldungen. Fuer jede Heizung (CP Plus, Combi direkt, iNet X, iNet Box, Alde); bei der Combi direkt
// zusaetzlich Brenner, Frostschutz, 230 V, Zustand und "Stoerung zuruecksetzen" (lang druecken).
// Optional ein Knopf "EisEx" oben rechts: schaltet einen im Webeditor zugeordneten Schalter bzw. ein Relais (Satellit,
// Zigbee, Shelly, virtueller Schalter) fuer die Reglerheizung der Truma DuoControl/MonoControl CS – wie deren
// Original-Schalter; den Frostschutz-Thermostat im Regler beruehrt das nicht.
// Schalter WITH_HEATPAGE: eckige Panels ab 800 x 480 (nicht rund, nicht Victron Edition). Ab Werk ohne Wirkung –
// erscheint erst, wenn im Webeditor eine Seite darauf gestellt wird.
#pragma once
#include <lvgl.h>
#include "../app_config.h"

#ifndef WITH_HEATPAGE
#if !UI_ROUND && (LCD_H_RES >= 800 || UI_PORTRAIT) && !SOC_VICTRON_EDITION
#define WITH_HEATPAGE 1
#else
#define WITH_HEATPAGE 0
#endif
#endif

#if WITH_HEATPAGE
#include <string>
// eisex: Schalter/Relais der EisEx-Reglerheizung (Truma DuoControl/MonoControl CS), leer = kein Knopf
void ui_heatpage_build(lv_obj_t *parent, const std::string &eisex);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_heatpage_update();                  // Werte neu (nur wenn die Seite angezeigt wird)
void ui_heatpage_forget();                  // parent wurde geleert – Zeiger und Timer vergessen
#include <string>
std::string ui_heatpage_key();              // Heizung, die die Seite zeigt ("" = keine) – Live-Ansicht
#endif
