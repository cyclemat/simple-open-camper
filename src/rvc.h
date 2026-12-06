// RV-C (Recreational Vehicle CAN, offener Standard der RVIA) am CAN-Bus. BETA, an keinem Fahrzeug getestet.
// Eigene Umsetzung nach der oeffentlichen RV-C-Spezifikation (docs/protokolle/rvc.md). Laeuft ueber can.h
// (250 kbit/s, Pins dort); ab Werk aus. Werte wie die Anschluesse eines Satelliten "RV-C" (pt_ext.h):
// Batterien (DC_SOURCE_STATUS_1/2), Tanks (TANK_STATUS), Raumtemperaturen (THERMOSTAT_AMBIENT_STATUS),
// Lichter/Dimmer (DC_DIMMER_STATUS_3). Lichter schalten (DC_DIMMER_COMMAND_2) nur, wenn ausdruecklich erlaubt –
// dann sendet das Panel auf dem Bus.
#pragma once
#include <stdint.h>
#include "can.h"

#ifndef WITH_RVC
#define WITH_RVC WITH_CAN
#endif

#define RVC_SAT_ID "RV-C"

struct RvcCfg {
  bool on = false;
  bool tx = false;      // Lichter schalten (sendet)
  uint8_t sa = 0xF9;    // eigene Quelladresse beim Senden
};

#if WITH_RVC
void rvc_begin();
RvcCfg rvc_cfg();
void rvc_set_cfg(const RvcCfg &c);
int rvc_count();        // erkannte Werte
#else
static inline void rvc_begin() {}
static inline RvcCfg rvc_cfg() { return RvcCfg(); }
static inline void rvc_set_cfg(const RvcCfg &) {}
static inline int rvc_count() { return 0; }
#endif
