// Serielle Schnittstelle fuer Module (GPS, Votronic, RS485): eingebaute UARTs (1..5) oder zusaetzliche UARTs ueber
// SC16IS752-Bausteine am I2C-Bus (UART 10..19, Beta, an keinem Baustein getestet).
//
// SC16IS752: zwei UARTs je Baustein, I2C-Adresse 0x48..0x57 (A0/A1 an VDD/GND/SCL/SDA), Quarz meist 14,7456 MHz.
// Eingerichtet wird er unter "Sensoren am Kabel" (sat_sens.cpp, gleicher I2C-Bus wie die Sensoren). Baustein n hat
// UART 10+2(n-1) (Kanal A) und 11+2(n-1) (Kanal B). Kein eigener Task: der Empfangs-FIFO (64 Byte) wird abgefragt,
// wenn das Modul available() aufruft – darum nur fuer langsame Verbindungen (bis 38400 Baud).
// Protokoll/Register: docs/protokolle/sc16is752.md.
//
// Software-UARTs (UART 20..23, Beta): ueber den RMT-Baustein des Chips (S3/P4), Pins wie bei den eingebauten UARTs in
// den Feldern des Moduls. Empfang zerlegt die gemessenen Pegel-Laengen in Bytes (8N1), Senden erzeugt die Pegel.
// Kein Task, kein Puffer, solange kein Modul einen Software-UART oeffnet. Nur fuer langsame Geraete (bis 19200 Baud).
#pragma once
#include <Arduino.h>
#include "soc/soc_caps.h"
#include <string>
#include <vector>
#include "sat/sat_sens.h"

#ifndef WITH_SC16
#if SAT_SENS && (!defined(PANEL_SATELLITE) || !PANEL_SATELLITE)
#define WITH_SC16 1
#else
#define WITH_SC16 0
#endif
#endif

#ifndef WITH_SOFTUART
#if SOC_RMT_SUPPORT_RX_PINGPONG && (!defined(PANEL_SATELLITE) || !PANEL_SATELLITE)
#define WITH_SOFTUART 1
#else
#define WITH_SOFTUART 0
#endif
#endif

#define SERPORT_EXT 10            // erste Nummer der Zusatz-UARTs
#define SC16_MAX 5                // Bausteine je Panel (= UART 10..19)
#define SERPORT_EXT_MAX_BAUD 38400
#define SERPORT_SOFT 20           // erste Nummer der Software-UARTs
#define SOFTUART_MAX 4            // Software-UARTs (= UART 20..23)
#define SERPORT_SOFT_MAX_BAUD 19200
#define SERPORT_LAST (SERPORT_SOFT + SOFTUART_MAX - 1)

class SerPort : public Stream {
 public:
  virtual ~SerPort() {}
  virtual void setBaud(uint32_t baud) = 0;
  // Paritaet 'N', 'E' oder 'O' (8 Datenbits, 1 Stopbit) – auch zwischen zwei Bytes; false = kann die Schnittstelle
  // nicht (nur eingebaute UARTs). Vorher flush(), sonst gilt sie schon fuer noch nicht gesendete Bytes.
  virtual bool setParity(char p) {
    (void)p;
    return false;
  }
  size_t write(const uint8_t *d, size_t n) override = 0;
  size_t write(uint8_t c) override { return write(&c, 1); }
  using Print::write;
};

// Oeffnet die Schnittstelle (8N1). rx/tx nur bei eingebauten UARTs. nullptr = Fehler (Text in *err).
// who = Modulname fuer das Log (z. B. "GPS"): dann steht beim Oeffnen "GPS: UART4, RX 53, TX 54, 9600 Baud" im Log
SerPort *serport_open(int uart, int rx, int tx, uint32_t baud, size_t rxbuf, std::string *err = nullptr, const char *who = nullptr);
// SC16IS752-Kanal (UART 10..19): die Pins haengen am Baustein, die Pin-Felder des Moduls gelten nicht
inline bool serport_is_ext(int uart) { return uart >= SERPORT_EXT && uart < SERPORT_SOFT; }
// Software-UART (UART 20..23): Pins wie bei den eingebauten UARTs
inline bool serport_is_soft(int uart) { return uart >= SERPORT_SOFT && uart <= SERPORT_LAST; }
inline bool serport_soft_ok(int uart) { return WITH_SOFTUART && serport_is_soft(uart); }
// Schnittstelle mit Pin-Feldern gueltig: eingebauter UART 1..hw_count-1 oder Software-UART
inline bool serport_pin_uart_ok(int uart, int hw_count) { return (uart >= 1 && uart < hw_count) || serport_soft_ok(uart); }
// hoechste Baudrate der Schnittstelle (0 = keine Grenze)
inline uint32_t serport_max_baud(int uart) {
  return serport_is_ext(uart) ? SERPORT_EXT_MAX_BAUD : serport_is_soft(uart) ? SERPORT_SOFT_MAX_BAUD : 0;
}
bool serport_ext_ok(int uart);              // Zusatz-UART gibt es (SC16-Baustein eingerichtet bzw. Software-UART)
std::string serport_name(int uart);         // "UART1", "UART10 (SC16IS752 1, Kanal A)" bzw. "UART20 (Software-UART 1)"
std::vector<int> serport_ext_list();        // eingerichtete Zusatz-UARTs und die Software-UARTs
std::string serport_baud_err(int uart);     // Meldung "zu langsam fuer diese Geschwindigkeit" passend zur Schnittstelle
void softuart_debug();                      // serieller Befehl "softuart"
std::string sc16_status(int chip);          // Zustand eines Bausteins fuer die Weboberflaeche
