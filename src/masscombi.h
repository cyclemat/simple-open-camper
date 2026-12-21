// Mastervolt Mass Combi am seriellen Anschluss "QRS232" (MasterAdjust-Protokoll). BETA, an keinem Geraet getestet.
// 19200 Baud 8N1, 5 V TTL (Pegelwandler bzw. galvanische Trennung noetig). Rahmen 9 Byte in beide Richtungen:
//   Anfrage  C1 F0 <Register> 00 00 00 00 01 <Summe>      Antwort  F0 C1 <Register> <Wert1 lo hi> <Wert2 lo hi> xx <Summe>
// Das Panel fragt NUR vier Messwert-Register ab (24 Batterie, 25 Anzeige-LEDs, 37 Netz-Eingang, 38 Ausgang) oder hoert
// nur mit. Protokollwissen aus oeffentlichen Forenbeitraegen und dem Projekt clickworkorange/node-red-contrib-mass-combi
// (ohne Lizenz – nur Wissen, eigene Umsetzung); belegt an einem Mass Combi 12/2200-100.
// Ab Werk NUR LESEN. Mit dem eigenen Schalter "Steuern erlauben" (ab Werk aus) kommen dazu: Lader an/aus,
// Wechselrichter an/aus und die Landstromgrenze – dieselben Schalter wie an der Original-Fernbedienung (Remote APC).
// Dann liest das Panel zusaetzlich 47 (Landstromgrenze) und 48 (Schaltzustand) und sendet den Steuerbefehl 32 nur mit
// frisch gelesenem Ist-Zustand. Einstellregister (Ladespannungen, Abschaltgrenzen) sind bewusst nicht eingebaut.
#pragma once
#include <stdint.h>
#include <string>

#ifndef WITH_MASSCOMBI
#if (defined(PANEL_SATELLITE) && PANEL_SATELLITE) || (defined(SOC_VICTRON_EDITION) && SOC_VICTRON_EDITION)
#define WITH_MASSCOMBI 0
#else
#define WITH_MASSCOMBI 1
#endif
#endif

#define MASSCOMBI_SAT_ID "Mass Combi"

struct McCfg {
  bool on = false;
  bool listen = false;   // nur mithoeren (ein Bedienpanel/PC fragt ab) – das Panel sendet dann nichts
  int8_t uart = 1;       // eingebaute UART, Zusatz-UART (10..19) oder Software-UART (20..23)
  int8_t rx = -1;
  int8_t tx = -1;
  bool ctl = false;      // Steuern erlauben (Lader, Wechselrichter, Landstromgrenze) – ab Werk aus, nicht beim Mithoeren
};

struct McInfo {
  bool running = false;
  bool data = false;       // gueltige Antworten kommen
  uint32_t frames = 0;     // gueltige Rahmen seit dem Start
  uint32_t timeouts = 0;   // Anfragen ohne Antwort
  std::string status;
};

#if WITH_MASSCOMBI
void masscombi_begin();
McCfg masscombi_cfg();
std::string masscombi_set(const McCfg &c);      // pruefen, speichern, anwenden; Fehlertext oder ""
McInfo masscombi_info();
bool masscombi_uses(int uart, int rx, int tx);  // Pin-/UART-Belegung fuer andere Kabel-Module
void masscombi_debug(const char *arg);          // serieller Befehl "masscombi" ("masscombi mithoeren": 30 s Rohbytes)
#else
inline void masscombi_begin() {}
inline McCfg masscombi_cfg() { return McCfg(); }
inline std::string masscombi_set(const McCfg &) { return "Mass Combi ist in dieser Firmware nicht enthalten"; }
inline McInfo masscombi_info() { return McInfo(); }
inline bool masscombi_uses(int, int, int) { return false; }
inline void masscombi_debug(const char *) {}
#endif
