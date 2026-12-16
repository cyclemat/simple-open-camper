// Alarmanlage als ganze Seite (Seiten-Art "alarm" im Layout, Webeditor: Seite -> "Ganze Seite: Alarmanlage"), BETA:
// grosser Zustand (Aus / Scharf in … / Scharf / Ausschalten in … / ALARM, Gasalarm, Alarmspeicher), grosse Knoepfe
// Abwesend / Nacht / Ausschalten (mit Code ueber den Ziffernblock) / Leise (Gasalarm), daneben bzw. darunter die Melder
// mit ihrem Zustand (offene zuerst). Daten: alarm.cpp (alarm_view).
// Schalter WITH_ALARMPAGE: eckige Panels mit WITH_ALARM. Ab Werk ohne Wirkung – erscheint erst, wenn im Webeditor eine
// Seite darauf gestellt wird. Eigener Timer nur, solange die Seite angezeigt wird.
#pragma once
#include <lvgl.h>
#include "../app_config.h"
#include "../alarm.h"

#ifndef WITH_ALARMPAGE
#if WITH_ALARM && !UI_ROUND && !SOC_VICTRON_EDITION
#define WITH_ALARMPAGE 1
#else
#define WITH_ALARMPAGE 0
#endif
#endif

#if WITH_ALARMPAGE
void ui_alarmpage_build(lv_obj_t *parent);   // ganze Seite (LCD_H_RES x UI_CONTENT_H)
void ui_alarmpage_forget();                  // parent wurde geleert – Zeiger und Timer vergessen
#endif
