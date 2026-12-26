// Thetford-Kuehlschrank (N3000/N4000, T2000) am CI-Bus (LIN, 19200 Baud). BETA, an keinem Kuehlschrank getestet.
// Nur Protokollwissen aus skrebber/thetford (GPL-2.0, Code von horchi/linux-homectld) – eigene Umsetzung, kein
// fremder Code (docs/protokolle/thetford_cibus.md). NUR LESEN: Schreibbefehle (Rahmen 0x0B) sind in der Quelle
// nicht geprueft und deshalb nicht eingebaut.
// Laeuft am eigenen CI-BUS-Anschluss (cibus.h, Geraet CI_THETFORD; bis 0.2.65 im Platz der LIN-Heizung). Fragt ein anderes Geraet den Kuehlschrank
// ab (Bordpanel als Master), hoert das Panel nur mit; sonst fragt es selbst alle 5 s ab (Rahmen 0x0C).
// Werte wie die Anschluesse eines Satelliten "Thetford" (pt_ext.h).
#pragma once
#include <stdint.h>
#include "lin_heat.h"

#ifndef WITH_THETFORD
#if PANEL_SATELLITE && defined(SAT_DISPLAY) && SAT_DISPLAY
#define WITH_THETFORD 0   // Display-Satelliten (CYD): Speicher voll, kein CI-BUS
#else
#define WITH_THETFORD WITH_TRUMA_CPPLUS
#endif
#endif

#define THETFORD_SAT_ID "Thetford"

#if WITH_THETFORD
void thetford_register();                  // Wertequelle anmelden (einmal)
bool thetford_start(const LinCfg &c);      // von lin_heat.cpp
void thetford_stop();
#else
static inline void thetford_register() {}
static inline bool thetford_start(const LinCfg &) { return false; }
static inline void thetford_stop() {}
#endif
