// Serielle Schnittstelle fuer Module (GPS, Votronic, RS485): eingebaute UARTs (1..5) oder zusaetzliche UARTs ueber
// SC16IS752-Bausteine am I2C-Bus (UART 10..19, Beta, an keinem Baustein getestet).
//
// SC16IS752: zwei UARTs je Baustein, I2C-Adresse 0x48..0x57 (A0/A1 an VDD/GND/SCL/SDA), Quarz meist 14,7456 MHz.
// Eingerichtet wird er unter "Sensoren am Kabel" (sat_sens.cpp, gleicher I2C-Bus wie die Sensoren). Baustein n hat
// UART 10+2(n-1) (Kanal A) und 11+2(n-1) (Kanal B). Kein eigener Task: der Empfangs-FIFO (64 Byte) wird abgefragt,
// wenn das Modul available() aufruft – darum nur fuer langsame Verbindungen (bis 38400 Baud).
// Protokoll/Register: docs/protokolle/sc16is752.md.
#pragma once
#include <Arduino.h>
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

#define SERPORT_EXT 10            // erste Nummer der Zusatz-UARTs
#define SC16_MAX 5                // Bausteine je Panel (= UART 10..19)
#define SERPORT_EXT_MAX_BAUD 38400

class SerPort : public Stream {
 public:
  virtual ~SerPort() {}
  virtual void setBaud(uint32_t baud) = 0;
  size_t write(const uint8_t *d, size_t n) override = 0;
  size_t write(uint8_t c) override { return write(&c, 1); }
  using Print::write;
};

// Oeffnet die Schnittstelle (8N1). rx/tx nur bei eingebauten UARTs. nullptr = Fehler (Text in *err).
SerPort *serport_open(int uart, int rx, int tx, uint32_t baud, size_t rxbuf, std::string *err = nullptr);
inline bool serport_is_ext(int uart) { return uart >= SERPORT_EXT; }
bool serport_ext_ok(int uart);              // Zusatz-UART gibt es (Baustein eingerichtet)
std::string serport_name(int uart);         // "UART1" bzw. "UART10 (SC16IS752 1, Kanal A)"
std::vector<int> serport_ext_list();        // eingerichtete Zusatz-UARTs
std::string sc16_status(int chip);          // Zustand eines Bausteins fuer die Weboberflaeche
