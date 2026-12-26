// Dometic-Kuehlschrank am CI-BUS (LIN 19200) – BETA, an keinem Kuehlschrank getestet. Gestartet von cibus.cpp.
//   RC10 / RCL10.4 (Kompressor): Rahmen 0x0C Zustand (vom Kuehlschrank), 0x0B Befehl (vom Master). Schalten (an/aus,
//     Stufe 1–5, Betriebsart) nur mit "Schalten erlauben" und nur, wenn das Panel selbst Master ist.
//   RM/RML 10.4T (Absorber): nur Rahmen 0x0C lesen – Befehle sind nicht bekannt.
// Protokollwissen (MIT): Morett85/esphome-dometic-cibus, toluen-kodekrets/esphome-dometic-rc10; Absorber-Belegung
// aus YpsilonTM und rajiva (GPL – nur Wissen, eigene Umsetzung). Siehe docs/protokolle/cibus.md.
// Werte wie die Anschluesse eines Satelliten "Dometic" (pt_ext.h).
#pragma once
#include "cibus.h"

#define DOMETIC_CI_SAT_ID "Dometic"

#if WITH_CIBUS
void dometic_ci_register();                 // Wertequelle anmelden (einmal)
bool dometic_ci_start(const CiCfg &c);      // von cibus.cpp
void dometic_ci_stop();
std::string dometic_ci_info();              // Rohzustand fuer die Weboberflaeche/Diagnose
#else
static inline void dometic_ci_register() {}
static inline bool dometic_ci_start(const CiCfg &) { return false; }
static inline void dometic_ci_stop() {}
static inline std::string dometic_ci_info() { return ""; }
#endif
