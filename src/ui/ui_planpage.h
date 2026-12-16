// Grundriss als Seite (Seiten-Art "plan" im Layout, Webeditor: Seite -> "Grundriss (Camper)"): Draufsicht auf
// Kastenwagen, Wohnmobil oder Wohnwagen mit Bereichen (Fahrerhaus, Sitzgruppe, Kueche, Bad, Bett …) im Neon-Stil.
// Die Kacheln der Seite liegen ganz normal darueber (am besten als Symbol-Kacheln) – Antippen, Dimmen, Live-Ansicht
// und App funktionieren wie auf jeder Kachelseite. Ein Bereich leuchtet in der Lichtfarbe, sobald ein eingeschaltetes
// Licht (bzw. ein Schalter) darin liegt.
// Schalter WITH_PLANPAGE: eckige Panels (nicht rund, nicht Victron Edition). Ab Werk ohne Wirkung – erscheint erst,
// wenn im Webeditor eine Seite darauf gestellt wird. Nur LVGL-Objekte, solange die Seite angezeigt wird; kein Timer.
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../layout.h"

#ifndef WITH_PLANPAGE
#if !UI_ROUND && !SOC_VICTRON_EDITION
#define WITH_PLANPAGE 1
#else
#define WITH_PLANPAGE 0
#endif
#endif

#if WITH_PLANPAGE
void ui_planpage_build(lv_obj_t *parent, const Page &pg);   // Fahrzeug + Bereiche zeichnen (vor den Kacheln aufrufen)
void ui_planpage_update(bool force);                         // Bereiche nach den Lichtern einfaerben (aus tiles_update)
void ui_planpage_forget();                                   // parent wurde geleert – Zeiger vergessen
#endif
