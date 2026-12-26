// Swift / Sterling Wohnwagen (Sargent-Elektrik EC480/EC6xx mit Alde-Heizung) am CAN-Bus. BETA, am Sargent EC480
// von einem Nutzer getestet (Grundfunktionen laufen, 2026-12-23).
// Eigene Umsetzung nach docs/protokolle/swift_sargent_can.md (Protokollwissen aus einem Projekt ohne Lizenz – kein
// Code uebernommen). Laeuft ueber can.h (125 kbit/s, 11-Bit-Kennungen); ab Werk aus. Werte wie die Anschluesse eines
// Satelliten "Swift" (pt_ext.h): Batterien, Stroeme, Temperaturen, Luftfeuchte, Warnungen, Heizungszustand, Lichter.
// Lichter schalten/dimmen (Nachricht 0x00B) nur, wenn ausdruecklich erlaubt – dann sendet das Panel auf dem Bus.
// Die Heizung (Soll, Elektro/Gas, Warmwasser) wird nur angezeigt, nicht gestellt. Als ganze Seite: Seiten-Art
// "E-Block" (ui_ebpage.cpp).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "can.h"
#include "sat_proto.h"

#ifndef WITH_SWIFTCAN
#define WITH_SWIFTCAN WITH_CAN   // Panels und CAN-faehige Satelliten (Satellit: -DWITH_CAN=1 in satellite/platformio.ini)
#endif

#define SWIFT_SAT_ID "Swift"
// Satellit: der Swift/Sterling-Treiber gibt seine Werte und Lichter als eigene Satelliten-Punkte ab dieser Nummer
// ans Panel weiter (frei: IR 90, Hymer 100..~140, Fahrzeug-CAN 200). Schalter 1..5 -> switch161..165 usw.
#define SWIFT_SAT_IDX_BASE 160
// (auch ohne CAN gebraucht: das Panel zeigt Swift-Punkte eines Satelliten auf der Seite "E-Block")
static inline bool swiftcan_sat_is_idx(uint8_t idx) { return idx >= SWIFT_SAT_IDX_BASE && idx < SWIFT_SAT_IDX_BASE + 32; }
// Seite "E-Block": Schalter und Werte immer, Meldungen nur Pumpe (1), Landstrom (2), Motor (3), Heizung Gas (13),
// Warmwasser (14) oder wenn sie anstehen. idx = Nummer ohne SWIFT_SAT_IDX_BASE.
static inline bool swiftcan_page_keep(const SatPoint &p, int idx) {
  return p.kind != SP_INPUT || idx <= 3 || idx == 13 || idx == 14 || (p.ok && p.on);
}
// Punkt eines Satelliten mit Swift/Sterling-CAN, der auf die Seite "E-Block" gehoert (nur echte Satelliten pruefen!)
static inline bool swiftcan_sat_page_point(const SatPoint &p) {
  return swiftcan_sat_is_idx(p.idx) && swiftcan_page_keep(p, p.idx - SWIFT_SAT_IDX_BASE);
}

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
// Serieller Befehl "swift ...": Stand, Mitschnitt ("swift mit [alle] [s]", alle Kennungen auf die Konsole, endet von
// selbst), "swift stop", "swift schalte <1-6>". a = Text nach "swift".
void swiftcan_cmd(const char *a);
void swiftcan_loop();   // Mitschnitt ausgeben (aus der Hauptschleife; tut nichts, solange keiner laeuft)
std::vector<std::string> swiftcan_raw();   // Rohdaten je Nachrichtenart als Textzeilen (Weboberflaeche)
// Punkte fuer die Seite "E-Block" (ui_ebpage.cpp): wie in der Geraeteliste, Warnungen/Stoerungen nur solange aktiv
std::vector<SatPoint> swiftcan_page_points();
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
// Satellit: Werte/Lichter als eigene Punkte (Nummern ab SWIFT_SAT_IDX_BASE) weitergeben; Schalten geht ueber den
// generischen Satelliten-Schaltweg (sat_io_switch) zurueck auf den CAN-Bus.
void swiftcan_sat_points(std::vector<SatPoint> &out, uint32_t nonce);
uint32_t swiftcan_sat_version();
// idx ohne Versatz (1 Innenlicht, 2 Vorzeltlicht, 3 Eingangslicht, 4/5 Dimmer, 6 Batterie-Wahl, 7 Tankheizung, 8 Pumpe,
// 9 Versorgung – 6–9 nur EC480); val wie sat_io_switch:
// 0 aus, 1 an, 2 umschalten, >=SAT_VAL_BRI0 Helligkeit. false = nicht erlaubt/kein Zustand/CAN sendet nicht.
bool swiftcan_sat_switch(uint8_t idx, uint8_t val);
void swiftcan_sniff_cmd(const char *args);   // Satellit: "mitschnitt can|stop" fuer die Diagnose-Seite (@B-Format)
#endif
#else
static inline void swiftcan_begin() {}
static inline SwiftCfg swiftcan_cfg() { return SwiftCfg(); }
static inline void swiftcan_set_cfg(const SwiftCfg &) {}
static inline int swiftcan_count() { return 0; }
static inline void swiftcan_debug() {}
static inline void swiftcan_cmd(const char *) {}
static inline void swiftcan_loop() {}
static inline std::vector<std::string> swiftcan_raw() { return {}; }
static inline std::vector<SatPoint> swiftcan_page_points() { return {}; }
#endif
