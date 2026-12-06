// Webasto W-Bus (Thermo Top, Air Top …) – Panel/Satellit als Bedienteil (Uhr/Telestart-Ersatz). BETA, ungetestet.
// Protokollwissen aus libwbus (SourceForge, BSD laut Projektseite) und Moki38/webasto-wbus (MIT), eigene Umsetzung.
// Eindraht-Bus wie LIN (12 V, K-Line): LIN-Transceiver (TJA1020/1021, L9637) an der Heizungs-Schnittstelle
// (lin_heat.cpp, Geraet LIN_WBUS), 2400 Baud 8E1. Kachel: dieselbe Heizungskachel ueber heat_ext.h (WBUS_KEY),
// Modi Heizen / Lueften, Laufzeit einstellbar (Minuten).
#pragma once
#include <stdint.h>
#include <string>
#include "truma_heat.h"

#define WBUS_KEY "trumaheat:wbus"

struct LinCfg;
#if WITH_WBUS
void wbus_register();                 // einmal beim Start (heat_ext_add), von lin_begin
bool wbus_start(const LinCfg &c);     // von lin_heat.cpp
void wbus_stop();
std::string wbus_info();              // Geraetekennung/Fehler fuer die Weboberflaeche
#else
inline void wbus_register() {}
inline bool wbus_start(const LinCfg &) { return false; }
inline void wbus_stop() {}
inline std::string wbus_info() { return ""; }
#endif
