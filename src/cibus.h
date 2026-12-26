// CI-BUS (CIVD-Standard, LIN 12 V, 19200 Baud) – eigener Anschluss NEBEN der Heizung am LIN-Bus (lin_heat.h).
// Beides laeuft gleichzeitig: Truma CP Plus / Combi / Alde auf der einen Schnittstelle, der CI-BUS mit dem
// Kuehlschrank auf einer zweiten (eigener UART, eigene Pins, eigener LIN-Transceiver).
//
// Geraete am CI-BUS (seit 0.2.66, BETA, an keinem Geraet getestet):
//   CI_THETFORD    Thetford N3000/N4000/T2000 – nur lesen (thetford.cpp; vor 0.2.66 im LIN-Platz, wird uebernommen)
//   CI_DOMETIC_RC  Dometic RC10 / RCL10.4 (Kompressor) – lesen, schalten nur mit "Schalten erlauben" (dometic_cibus.cpp)
//   CI_DOMETIC_RM  Dometic RM/RML (Absorber) – lesen, schalten nur mit "Schalten erlauben"
//   CI_NO_FRIDGE   kein Kuehlschrank, nur weitere Geraete
// Weitere Geraete am selben Bus (CiCfg.ext, nur lesen): Dometic-Wechselrichter, -Solarregler, -Ladegeraet,
// Klimaanlage Dometic oder Truma Aventa/Saphir (Rahmen 0x08/0x17, je eigene Belegung). Nicht zusammen mit Thetford.
// Fragt schon ein Bordpanel (Master) den Kuehlschrank ab, hoert das Panel nur mit; sonst ist es selbst Master.
// Ab Werk aus; Einstellung im NVS "cibus", Weboberflaeche Gas/Heizung -> "Kühlschrank am CI-BUS" (/api/heat {"cibus":…}).
#pragma once
#include <stdint.h>
#include <string>
#include "thetford.h"

#ifndef WITH_CIBUS
#define WITH_CIBUS WITH_THETFORD   // Panels und Satelliten mit LIN-Heizung (seit 0.2.66 auch Satelliten, ohne CYD)
#endif
// Satellit (seit 0.2.66): Werte/Schalter gehen als eigene Punkte ans Panel (src/sat/sat_ptx.h), die Truma-Klimaanlage
// als Klima-Kachel (heat_ext). Einstellung in der Weboberflaeche des Satelliten (Karte "Kühlschrank am CI-BUS").

enum CiDev : uint8_t { CI_OFF = 0, CI_THETFORD = 1, CI_DOMETIC_RC = 2, CI_DOMETIC_RM = 3, CI_NO_FRIDGE = 4 };
#define CI_DEV_MAX 4
// CiCfg.ext: weitere Geraete (Bits)
enum : uint8_t { CI_X_INV = 1, CI_X_SOLAR = 2, CI_X_CHG = 4, CI_X_AC_DOM = 8, CI_X_AC_TRUMA = 16 };

struct CiCfg {
  uint8_t dev = CI_OFF;
  int8_t uart = 1;                 // Hardware-UART (1 …), nicht dieselbe wie die LIN-Heizung
  int8_t rx = -1, tx = -1;         // RX = TX-Ausgang des Transceivers, TX = dessen RX-Eingang
  int8_t en = -1;                  // Treiberfreigabe (SLP/EN), -1 = fest verdrahtet
  bool ctl = false;                // Dometic-Kuehlschrank: Schalten erlauben (nur wenn das Panel Master ist)
  uint8_t ext = 0;                 // weitere Geraete (CI_X_*), nur lesen
};

#if WITH_CIBUS
void cibus_begin();                          // nach lin_begin aufrufen
CiCfg cibus_cfg();
void cibus_set_cfg(const CiCfg &c);          // speichern und sofort anwenden
std::string cibus_status();                  // leer = laeuft
bool cibus_uses(int uart, int rx, int tx);   // belegt der CI-BUS diese Schnittstelle oder diese Pins? (-1 = egal)
// Geraet am Bus erkennen (LIN-Diagnose 0x3C/0x3D, Read By Identifier): haelt das Geraet kurz an, fragt und startet es
// wieder. Sendet nur, wenn kein anderer Master zu hoeren ist. Leer = gestartet, sonst Fehlertext.
std::string cibus_scan_start();
bool cibus_scanning();
std::string cibus_scan_result();             // letztes Ergebnis (Hersteller, Funktion, Variante) bzw. Hinweis
#else
inline void cibus_begin() {}
inline CiCfg cibus_cfg() { return CiCfg(); }
inline void cibus_set_cfg(const CiCfg &) {}
inline std::string cibus_status() { return ""; }
inline bool cibus_uses(int, int, int) { return false; }
inline std::string cibus_scan_start() { return ""; }
inline bool cibus_scanning() { return false; }
inline std::string cibus_scan_result() { return ""; }
#endif
