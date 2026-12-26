// Heizung am LIN-Bus: Truma CP Plus (truma_cpplus.cpp), Combi direkt, Alde Compact 3020/3030 (alde.cpp) und – per
// UART statt LIN – Autoterm Air 2D/4D (autoterm.cpp) sowie Webasto am W-Bus (wbus.cpp).
// Eingebaut ueber die Build-Schalter [truma] cpplus und [alde] enabled; ab Werk AUS. Geraet, Schnittstelle und Pins
// werden in der Weboberflaeche (Gas/Heizung) gewaehlt, gespeichert im NVS ("lin") und sofort angewendet – ohne
// Neustart. Vor dem Start wird geprueft, ob Schnittstelle oder Pins schon belegt sind (RS485, Hobby, Votronic, Zigbee).
#pragma once
#include <stdint.h>
#include <string>
#include "truma_heat.h"

// LIN_COMBI: Truma Combi direkt ohne CP Plus – das Panel ist Master (truma_combi.cpp, Beta)
// LIN_AUTOTERM: Autoterm Air 2D/4D (Planar) per UART, 5-V-Pegel (autoterm.cpp, Beta, seit 0.2.28)
// LIN_WBUS: Webasto W-Bus (Thermo Top, Air Top) mit LIN-Transceiver, 2400 Baud 8E1 (wbus.cpp, Beta, seit 0.2.28)
// LIN_THETFORD: nur noch fuer alte Einstellungen – seit 0.2.66 laeuft Thetford am eigenen CI-BUS-Anschluss (cibus.h)
enum LinDev : uint8_t { LIN_OFF = 0, LIN_CPPLUS = 1, LIN_ALDE = 2, LIN_COMBI = 3, LIN_AUTOTERM = 4, LIN_WBUS = 5, LIN_THETFORD = 6 };
#define LIN_DEV_MAX 6

struct LinCfg {
  uint8_t dev = LIN_OFF;
  int8_t uart = 2;                 // Hardware-UART (1 …)
  int8_t rx = -1, tx = -1;         // RX = TX-Ausgang des Transceivers, TX = dessen RX-Eingang
  int8_t en = -1;                  // Treiberfreigabe (SLP/EN/CS), -1 = fest verdrahtet
  uint16_t model = 3030;           // Alde: 3020, 3030, 3031 (= 3030 Plus)
  uint32_t baud = 19200;           // Alde: 19200 oder 9600
  uint8_t cks = 0;                 // Alde: 0 automatisch, 1 klassisch, 2 erweitert
  int8_t red_uart = 1, red_rx = -1;   // Alde 3030: roter Bus (nur lesen), -1 = nicht angeschlossen
  uint8_t combi = 0;               // Combi direkt: 0 Gas, 1 Diesel (Combi D); Autoterm: 3 = externer Fuehler
  int8_t ptx = -1;                 // Autoterm: Bedienteil durchschleifen – TX zum Bedienteil (RX = red_rx, UART = red_uart)
  uint8_t wmin = 60;               // Webasto: Laufzeit je Einschalten in Minuten (10 … 255)
  uint8_t cpv = 0;                 // CP Plus: Heizung dahinter – 0 nicht angegeben (alle Energiearten zeigen), 1 Combi,
                                   // 2 Combi E, 3 Combi D, 4 Combi D E (ohne E keine Elektro-/Mix-Knoepfe, Issue #5)
};

#if WITH_TRUMA_CPPLUS || WITH_ALDE || WITH_TRUMA_COMBI || WITH_AUTOTERM || WITH_WBUS
#define WITH_LIN 1
void lin_begin();                            // nach rs485_begin aufrufen
LinCfg lin_cfg();
void lin_set_cfg(const LinCfg &c);           // speichern und sofort anwenden
uint8_t lin_dev();                           // gewaehltes Geraet (LIN_OFF, LIN_CPPLUS, LIN_ALDE)
std::string lin_status();                    // leer = laeuft
bool lin_uses(int uart, int rx, int tx);     // fuer RS485: belegt die Heizung diese Schnittstelle oder Pins?
// belegt ein ANDERES Modul (RS485, Hobby, Votronic, GPS, Zigbee …) diese Schnittstelle/Pins? Leer = frei (auch CI-BUS)
std::string lin_port_busy(int uart, int rx, int tx);
void lin_default_pins(int &rx, int &tx);     // Werks-Buchse dieses Panels (fuer die Vorbelegung im Editor), -1 = keine
#else
#define WITH_LIN 0
inline void lin_begin() {}
inline LinCfg lin_cfg() { return LinCfg(); }
inline void lin_set_cfg(const LinCfg &) {}
inline uint8_t lin_dev() { return LIN_OFF; }
inline std::string lin_status() { return ""; }
inline bool lin_uses(int, int, int) { return false; }
inline std::string lin_port_busy(int, int, int) { return ""; }
inline void lin_default_pins(int &rx, int &tx) { rx = -1; tx = -1; }
#endif
