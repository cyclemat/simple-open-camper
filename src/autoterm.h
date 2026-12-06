// Autoterm Air 2D/4D (frueher Planar 2D/4D/44D) – Dieselheizung per UART (2400 Baud, 5-V-Pegel!). BETA, ungetestet.
// Protokollwissen aus timokovanen/esphome-autoterm (Apache-2.0), eigene Umsetzung.
// Laeuft ueber die Heizungs-Schnittstelle (lin_heat.cpp, Geraet LIN_AUTOTERM): Panel oder Satellit ersetzt das
// Bedienteil (fragt den Status selbst ab) oder schleift es durch (zweite Schnittstelle) und fuegt nur Befehle ein.
// Kachel: dieselbe Heizungskachel ueber heat_ext.h (AUTOTERM_KEY), Modi Temperatur / Leistung / Lueften,
// Leistungsstufe in der Luefter-Reihe.
#pragma once
#include <stdint.h>
#include <string>
#include "truma_heat.h"

#define AUTOTERM_KEY "trumaheat:autoterm"

struct LinCfg;
#if WITH_AUTOTERM
void autoterm_register();                 // einmal beim Start (heat_ext_add), von lin_begin
bool autoterm_start(const LinCfg &c);     // von lin_heat.cpp
void autoterm_stop();
std::string autoterm_raw();               // letzter Statusrahmen als Hex (Weboberflaeche, Beta-Hilfe)
#else
inline void autoterm_register() {}
inline bool autoterm_start(const LinCfg &) { return false; }
inline void autoterm_stop() {}
inline std::string autoterm_raw() { return ""; }
#endif
