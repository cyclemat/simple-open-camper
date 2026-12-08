// Externes BT-Modul am Panel (Beta): eigene Satelliten-Firmware (src/btmod/) auf einem kleinen ESP32 direkt an zwei
// GPIOs des Panels, Satelliten-Modus auf einem RS485-Anschluss (ohne Wandler). Bei "Bluetooth am Panel aus" uebernimmt
// es die Bluetooth-Arbeit des Funkchips: Das Panel sagt ihm, was es hoeren soll (Suche aus/passiv/aktiv, Adressliste),
// das Modul reicht die Werbepakete ueber das Kabel weiter, und das Panel wertet sie aus wie vom eigenen Funkchip.
// Verbindungen (GATT) gehen noch nicht ueber das Modul.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#include "app_config.h"
#include <ArduinoJson.h>

struct BtAdv {
  uint8_t a[6];      // wie ble_addr_t.val
  uint8_t atype;     // BLE_ADDR_*
  uint8_t etype;     // BLE_HCI_ADV_RPT_EVTYPE_*
  int8_t rssi;
  uint8_t len;
  uint8_t data[62];
};

#ifndef WITH_SATELLITES
#define WITH_SATELLITES 1   // wie panelsat.h
#endif
#if WITH_SATELLITES && !defined(PANEL_SATELLITE)
#define WITH_BTMOD_PANEL 1
#else
#define WITH_BTMOD_PANEL 0
#endif

#if WITH_BTMOD_PANEL
class NimBLEAdvertisedDevice;
// aus dem Bus-Task (rs485.cpp): Zeile eines BT-Moduls ({"btmod":1,...}); true = verarbeitet (nicht weitergeben)
bool btmod_rx(const std::string &sat, JsonObjectConst d);
// aus dem Bluetooth-Task (truma.cpp)
bool btmod_online();                                         // Modul hat sich in den letzten 15 s gemeldet
bool btmod_pop(BtAdv &a);
NimBLEAdvertisedDevice *btmod_make_dev(const BtAdv &a);      // mit new – Aufrufer gibt frei
void btmod_want(uint8_t mode, const uint8_t *macs, size_t n);   // 0 aus, 1 passiv, 2 aktiv; macs je 6 Byte
// fuer die Weboberflaeche: Kennung ("" = keins), letzte Info des Moduls (JSON), Zahl der empfangenen Pakete
std::string btmod_id();
std::string btmod_info();
uint32_t btmod_packets();
// Diagnose (serieller Befehl "btmod")
void btmod_debug(int lvl);
std::string btmod_status();
#else
inline bool btmod_rx(const std::string &, JsonObjectConst) { return false; }
inline bool btmod_online() { return false; }
inline std::string btmod_id() { return ""; }
inline std::string btmod_info() { return ""; }
inline uint32_t btmod_packets() { return 0; }
inline void btmod_debug(int) {}
inline std::string btmod_status() { return "BT-Modul: Satelliten sind in dieser Firmware nicht enthalten"; }
#endif
