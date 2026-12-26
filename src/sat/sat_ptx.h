// Satellit: weitere Wertequellen (pt_ext.h) als eigene Punkte ans Panel – seit 0.2.66 der CI-BUS (Kuehlschrank
// Thetford/Dometic, Dometic-Wechselrichter/-Solar/-Lader/-Klima, Truma Aventa/Saphir). BETA, an keinem Geraet getestet.
// Punkt-Nummern (frei: Hymer 100..139, Swift 160..191, Fahrzeug-CAN 200..239):
//   141..158  Thetford bzw. Dometic (eigene Nummern 1..5, 11..14, 21..23, 31..34, 41..42 zusammengeschoben)
//   193..199  Truma CI (eigene Nummer + 192)
// Schalten ueber den generischen Satelliten-Schaltweg (sat_io_switch), Zahl/Auswahl (Kuehlstufe, Betriebsart) ueber
// den Geraete-Befehl {"dev":"sens","op":"set","id":"analog142","w":"v","v":"3"} (sat_send.cpp).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "../sat_proto.h"

#define SAT_PTX_A_BASE 140
#define SAT_PTX_A_N 19   // 141..159
#define SAT_PTX_B_BASE 192
#define SAT_PTX_B_N 8    // 193..199 (Swift endet bei 191, Fahrzeug-CAN beginnt bei 200)

static inline bool sat_ptx_is_idx(uint8_t idx) {
  return (idx > SAT_PTX_A_BASE && idx < SAT_PTX_A_BASE + SAT_PTX_A_N) ||
         (idx > SAT_PTX_B_BASE && idx < SAT_PTX_B_BASE + SAT_PTX_B_N);
}

void sat_ptx_begin();                                      // nach lin_begin (startet den CI-BUS, falls eingerichtet)
void sat_ptx_points(std::vector<SatPoint> &out, uint32_t nonce);
uint32_t sat_ptx_version();
bool sat_ptx_switch(uint8_t idx, uint8_t val);             // val wie sat_io_switch (0 aus, 1 an, 2 umschalten)
// Zahl/Auswahl einstellen (what 'v'); err = Grund bei Ablehnung
bool sat_ptx_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err);
