// Funkmodul TI CC1101 (z. B. EBYTE E07-M1101D, 315/433/868/915 MHz) am SPI-Bus des Panels. BETA, an keinem Modul
// getestet. Seit 0.2.36 nur als GRUNDLAGE: Modul erkennen (PARTNUM/VERSION), Frequenz einstellen, im Empfang halten,
// Signalstaerke (RSSI) und Flanken am GDO0 zaehlen (Lebenszeichen, z. B. beim Druecken einer Funk-Fernbedienung).
// Noch KEINE Auswertung bestimmter Geraete und KEIN Senden – das kommt spaeter auf dieser Grundlage.
// Eigene Umsetzung nach dem TI-Datenblatt (SWRS061), keine Bibliothek. Protokoll: docs/protokolle/cc1101.md.
//
// Ab Werk aus. Kein eigener Task: Einrichtung beim Start bzw. beim Speichern, Werte nur auf Anfrage (Web, "cc1101").
// Eigener SPI-Bus (SPI3/HSPI) – die SD-Karte bzw. das Display nutzen SPI2.
#pragma once
#include <stdint.h>
#include <string>

#if !defined(PANEL_SATELLITE) || !PANEL_SATELLITE
#include "app_config.h"
#endif

#ifndef WITH_CC1101
#if PANEL_SATELLITE || SOC_VICTRON_EDITION || BOARD_CROWPANEL146 || BOARD_FN28
#define WITH_CC1101 0
#else
#define WITH_CC1101 1
#endif
#endif

struct Cc1101Cfg {
  bool on = false;
  int8_t sck = -1, miso = -1, mosi = -1, cs = -1;
  int8_t gdo0 = -1;          // Datenausgang im Empfang (asynchron seriell), -1 = keiner
  int8_t gdo2 = -1;          // frei fuer spaeter (Paketende), -1 = keiner
  uint32_t khz = 433920;     // Traegerfrequenz in kHz (300000 … 928000)
};

struct Cc1101Info {
  bool found = false;        // Modul antwortet (PARTNUM 0x00, VERSION 0x04/0x14)
  uint8_t partnum = 0xFF, version = 0xFF;
  uint8_t marcstate = 0;     // 0x0D = Empfang
  int rssi = -999;           // dBm, -999 = unbekannt
  uint32_t edges = 0;        // Flanken am GDO0 seit dem Start
  float edges_s = -1;        // Flanken je Sekunde seit der letzten Abfrage (-1 = noch keine)
  uint32_t khz = 0;          // tatsaechlich eingestellte Frequenz (aus den Registern)
  std::string status;
};

#if WITH_CC1101
void cc1101_begin();
Cc1101Cfg cc1101_cfg();
std::string cc1101_set(const Cc1101Cfg &c);   // pruefen, speichern, anwenden; Fehlertext oder ""
Cc1101Info cc1101_info();
void cc1101_debug();                          // serieller Befehl "cc1101"
#else
inline void cc1101_begin() {}
inline Cc1101Cfg cc1101_cfg() { return Cc1101Cfg(); }
inline std::string cc1101_set(const Cc1101Cfg &) { return "CC1101 ist in dieser Firmware nicht enthalten"; }
inline Cc1101Info cc1101_info() { return Cc1101Info(); }
inline void cc1101_debug() {}
#endif
