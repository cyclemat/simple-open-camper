// Truma CP Plus ueber den LIN-Bus: Das Geraet gibt sich als iNet Box aus (LIN-Slave, NAD 0x03).
// Hardware: LIN-Transceiver (z. B. TJA1020/TJA1021-Modul) an einer UART, LIN-Leitung an Pin 3, Masse an Pin 5
// einer RJ12-Buchse am Combi bzw. per Verteiler in der Leitung Combi – CP Plus. Danach am CP Plus einmal
// "PR SET" -> Init ausfuehren, damit es die neue "iNet Box" anmeldet.
// Einbauen: [truma] cpplus in platformio.ini. Einschalten, Schnittstelle und Pins: Weboberflaeche (lin_heat.h);
// lin_uart/lin_rx/lin_tx/lin_en aus [truma] sind nur noch die Vorbelegung.
#pragma once
#include "truma_heat.h"
#include "lin_heat.h"

// Vorbelegung aus dem Abschnitt [truma] in platformio.ini
#ifndef TRUMA_LIN_UART
#define TRUMA_LIN_UART 2
#endif
#ifndef TRUMA_LIN_RX
#define TRUMA_LIN_RX -1
#endif
#ifndef TRUMA_LIN_TX
#define TRUMA_LIN_TX -1
#endif
#ifndef TRUMA_LIN_EN
#define TRUMA_LIN_EN -1           // Treiberfreigabe (CS/SLP) des Transceivers, -1 = fest verdrahtet
#endif

// in der Weboberflaeche als Heizung am LIN-Bus gewaehlt
// Auch der CP-Plus-Ersatz (Combi direkt, truma_combi.cpp) laeuft ueber diese Schnittstelle und dieselbe Kachel
static inline bool cpplus_enabled() {
  return (WITH_TRUMA_CPPLUS && lin_dev() == LIN_CPPLUS) || (WITH_TRUMA_COMBI && lin_dev() == LIN_COMBI);
}
static inline bool cpplus_is_combi() { return WITH_TRUMA_COMBI && lin_dev() == LIN_COMBI; }
bool cpplus_start(int uart, int rx, int tx, int en);   // von lin_heat.cpp
void cpplus_stop();
uint32_t cpplus_version();
bool cpplus_lin_running();                             // CP-Plus-Modus (iNet Box) laeuft am LIN-Bus
bool cpplus_get(TrumaHeatInfo &out);

// Befehle – sie gelten, sobald das CP Plus den naechsten Statuspuffer abholt (meist innerhalb weniger Sekunden)
void cpplus_set_heat(bool on, float target_c, uint8_t mode);   // mode: 0 Eco, 1 Hoch, 2 Boost
void cpplus_set_water(TrumaWater w);
void cpplus_set_vent(uint8_t level);                           // nur Combi direkt: Lueften Stufe 1..10, 0 = aus
void cpplus_set_energy(TrumaEnergy e, uint16_t el_power);
// (Zeitschaltung siehe unten)
void cpplus_sync_clock();                                      // Uhrzeit des Panels an das CP Plus geben

// Zeitschaltung des CP Plus (seit 0.2.28, Beta): einmal taeglich von Start bis Stopp mit eigenem Raum-/Boiler-Soll
struct CpTimer {
  bool known = false;      // schon vom CP Plus gemeldet
  bool active = false;
  uint16_t start_min = 0, stop_min = 0;   // Minuten seit Mitternacht
  float room_c = NAN;      // NAN = Raumheizung aus
  uint8_t mode = 0;        // 0 Eco, 1 Hoch, 2 Boost
  TrumaWater water = TW_OFF;
  bool busy = false;       // Befehl unterwegs
};
bool cpplus_timer_get(CpTimer &out);
void cpplus_timer_set(const CpTimer &t);   // active = false schaltet nur aus
