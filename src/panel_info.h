// Panel-Info (Issue #32): Laufzeit, freier Speicher, groesster freier Block, Tiefstwert seit dem Start, PSRAM,
// WLAN-Signal und Grund des letzten Neustarts als Werte fuer Kacheln und Regeln (wie die Anschluesse eines
// Satelliten "Panel-Info", pt_ext.h).
//
// Nur solange das Debug-Log an ist (Einstellungen > Info): sonst liefert das Modul keine Werte. Kein Task, kein
// Puffer – die Werte werden erst beim Abfragen gelesen. Im Build abschaltbar (WITH_PANEL_INFO).
#pragma once
#include "app_config.h"

#ifndef WITH_PANEL_INFO
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_PANEL_INFO 0
#else
#define WITH_PANEL_INFO 1
#endif
#endif

#define PANEL_INFO_SAT_ID "Panel-Info"

#if WITH_PANEL_INFO
void panel_info_begin();
#else
static inline void panel_info_begin() {}
#endif
