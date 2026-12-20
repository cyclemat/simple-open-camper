// Swift / Sterling Wohnwagen (Sargent-Elektrik EC6xx mit Alde-Heizung) am CAN-Bus. BETA, an keinem Fahrzeug getestet.
// Eigene Umsetzung nach docs/protokolle/swift_sargent_can.md (Protokollwissen aus einem Projekt ohne Lizenz – kein
// Code uebernommen). Laeuft ueber can.h (125 kbit/s, 11-Bit-Kennungen); ab Werk aus. Werte wie die Anschluesse eines
// Satelliten "Swift" (pt_ext.h): Batterien, Stroeme, Temperaturen, Luftfeuchte, Warnungen, Heizungszustand, Lichter.
// Lichter schalten/dimmen (Nachricht 0x00B) nur, wenn ausdruecklich erlaubt – dann sendet das Panel auf dem Bus.
// Die Heizung (Soll, Elektro/Gas, Warmwasser) wird nur angezeigt, nicht gestellt. Als ganze Seite: Seiten-Art
// "E-Block" (ui_ebpage.cpp).
#pragma once
#include <stdint.h>
#include <vector>
#include "can.h"
#include "sat_proto.h"

#ifndef WITH_SWIFTCAN
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
#define WITH_SWIFTCAN 0
#else
#define WITH_SWIFTCAN WITH_CAN
#endif
#endif

#define SWIFT_SAT_ID "Swift"

struct SwiftCfg {
  bool on = false;
  bool tx = false;      // Lichter schalten (sendet)
};

#if WITH_SWIFTCAN
void swiftcan_begin();
SwiftCfg swiftcan_cfg();
void swiftcan_set_cfg(const SwiftCfg &c);
int swiftcan_count();   // Zahl der Nachrichtenarten, die gerade empfangen werden
void swiftcan_debug();  // serieller Befehl "swift"
// Punkte fuer die Seite "E-Block" (ui_ebpage.cpp): wie in der Geraeteliste, Warnungen/Stoerungen nur solange aktiv
std::vector<SatPoint> swiftcan_page_points();
#else
static inline void swiftcan_begin() {}
static inline SwiftCfg swiftcan_cfg() { return SwiftCfg(); }
static inline void swiftcan_set_cfg(const SwiftCfg &) {}
static inline int swiftcan_count() { return 0; }
static inline void swiftcan_debug() {}
static inline std::vector<SatPoint> swiftcan_page_points() { return {}; }
#endif
