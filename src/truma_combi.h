// Truma Combi direkt am LIN-Bus – OHNE CP Plus: Das Panel ist selbst der Master auf dem Bus und spielt das
// Bedienteil (CP-Plus-Ersatz). BETA, an echter Hardware noch nicht getestet.
// Protokollwissen nach olivluca/TruMinus (GPL-3.0, getestet dort an der Combi D) – eigene Umsetzung, kein Code
// uebernommen. Zwei Varianten (Weboberflaeche, Gas/Heizung): Combi Gas und Combi D (Diesel).
// Combi ab 2018 (Gas 0x0340, Diesel 0x0320): erkennt das Panel selbst per Produkt-ID (B2) und spricht sie mit den
// neuen Rahmen an – Befehl 0x20, Rueckmeldung 0x21/0x22, Fehlerinfo B2 0x23, Ein/Aus B8. BETA: Erkennung und Lesen
// an einer Combi-Gas-Platine (2018) geprueft, das Uebernehmen der Befehle noch nicht (Platine stand auf Stoerung).
//
// Ablauf je Runde (Master): Status 0x16 lesen, Sollwerte schreiben (0x02 simulierte Raumtemperatur = aus,
// 0x03 Raum-Soll, 0x04 Wasser-Soll, 0x05 Energievorrang, 0x06 Leistungsgrenze, 0x07 Geblaese/Pumpe, Gas zusaetzlich
// 0x1D Bedienelemente), dann ein Diagnoserahmen 0x3C/0x3D (Ein/Aus, Diesel abwechselnd Fehlerabfrage).
// Sicherheit: Vor dem Senden wird gelauscht – sendet schon ein anderer Master (CP Plus), bleibt das Panel stumm.
// Hardware: LIN-Transceiver wie beim CP Plus, aber als MASTER (Master-Jumper/1-kOhm-Widerstand am Modul gesetzt,
// LIN und INH gebrueckt). Das CP Plus muss abgesteckt sein.
// Nach aussen sieht es aus wie das CP Plus (cpplus_get/cpplus_set_* leiten hierher, gleiche Kachel).
#pragma once
#include "truma_heat.h"

// Einstellung "cv": Bit 0 Diesel, Bit 1 Elektro-Heizstab (E). 0 Combi, 1 Combi D, 2 Combi E, 3 Combi D E
enum CombiVariant : uint8_t { COMBI_GAS = 0, COMBI_DIESEL = 1, COMBI_E = 2 };

bool combi_start(int uart, int rx, int tx, int en, uint8_t variant);   // von lin_heat.cpp
void combi_stop();
uint32_t combi_version();
bool combi_get(TrumaHeatInfo &out);
void combi_set_heat(bool on, float target_c, uint8_t mode);   // mode: 0 Eco, 1 Hoch, 2 Lueften (letzte Stufe)
void combi_set_vent(uint8_t level);                           // Lueften Stufe 1..10 (Raumheizung aus), 0 = aus
void combi_set_water(TrumaWater w);
void combi_set_energy(TrumaEnergy e, uint16_t el_power);
void combi_reset_error();                                      // Stoerung zuruecksetzen (aus, 10 s Bus still)

// Zusatzwerte fuer die Vollbildseite / Weboberflaeche
struct CombiExtra {
  bool valid = false;
  uint8_t variant = COMBI_GAS;
  bool antifreeze = false, supply230 = false, window = false, room_demand = false, water_demand = false, error = false;
  uint8_t req_state = 0, cur_state = 0;   // 0 kein TIN, 1 bereit, 2 an, 3 faehrt herunter, 4 faehrt hoch
  uint8_t err_class = 0, err_code = 0, err_short = 0;   // nur Diesel
  bool resetting = false;
  int boost_min = 0;                      // verbleibende Minuten Boiler-Boost (0 = keiner)
};
bool combi_extra(CombiExtra &out);
