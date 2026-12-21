// Mastervolt MasterBus am CAN-Bus. BETA, an keinem Mastervolt-Geraet getestet.
// Eigene Umsetzung nach docs/protokolle/mastervolt_masterbus.md; Protokollwissen aus dem Projekt
// keesverruijt/masterbus (Apache-2.0, https://github.com/keesverruijt/masterbus, docs/PROTOCOL.md) – kein Code
// uebernommen. Laeuft ueber can.h (250 kbit/s, 29-Bit-Kennungen); ab Werk aus.
//
// MasterBus-Geraete melden sich selbst und beschreiben ihre Werte (Gruppen, Feldnamen, Einheiten). Das Panel liest
// den Reiter "Monitoring" jedes Geraets ein und fragt die Werte reihum ab – dafuer muss es auf dem Bus senden
// ("Geraete abfragen"); ohne das zaehlt es nur die Geraete. Ist kein Bus-Master da (EasyView, SmartRemote …),
// sendet das Panel dessen Lebenszeichen selbst. Werte erscheinen wie die Anschluesse eines Satelliten "MasterBus"
// (pt_ext.h). Mit dem eigenen Schalter "Geraete schalten" (ab Werk aus, Rueckfrage in der Weboberflaeche) bedient
// das Panel die Felder des Monitoring-Reiters, die das Geraet selbst als bedienbar meldet – das, was auch ein EasyView
// ohne Anmeldung schalten darf (Wechselrichter, Lader, Landstromgrenze, DC-Kanaele …). Bewusst NICHT eingebaut:
// Anmelden an hoeheren Stufen und der Reiter Konfiguration (aendert Ladegrenzen und Schutzfunktionen).
#pragma once
#include <stdint.h>
#include <string>
#include "can.h"

#ifndef WITH_MASTERBUS
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
#define WITH_MASTERBUS 0
#else
#define WITH_MASTERBUS WITH_CAN
#endif
#endif

#define MBUS_SAT_ID "MasterBus"

struct MbusCfg {
  bool on = false;
  bool tx = false;      // Geraete abfragen (Panel sendet)
  bool ctl = false;     // Geraete schalten (nur mit tx; ab Werk aus)
};

#if WITH_MASTERBUS
void masterbus_begin();
MbusCfg masterbus_cfg();
void masterbus_set_cfg(const MbusCfg &c);
int masterbus_devices();          // Geraete, die sich gerade melden
int masterbus_fields();           // eingelesene Werte
std::string masterbus_status();   // eine Zeile fuer die Weboberflaeche
void masterbus_debug(const char *arg);   // serieller Befehl "masterbus" (Argument "neu": Zuordnung der Werte loeschen)
#else
static inline void masterbus_begin() {}
static inline MbusCfg masterbus_cfg() { return MbusCfg(); }
static inline void masterbus_set_cfg(const MbusCfg &) {}
static inline int masterbus_devices() { return 0; }
static inline int masterbus_fields() { return 0; }
static inline std::string masterbus_status() { return ""; }
static inline void masterbus_debug(const char *) {}
#endif
