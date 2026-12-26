// GPIOs am Panel (nicht Satellit): welche Pins frei sind und wer sie belegt.
// Eine Stelle fuer alle Module mit eigenen Pins: Schalter am Kabel (pswitch), Sensoren am Kabel (sat_sens), Zigbee-Modul,
// RS485, LIN, CAN, GPS, Mobilfunk-Modem, Meshtastic, CC1101, Hobby CI-BUS, Votronic. Jedes Modul prueft beim Speichern
// mit panel_pin_owner(), ob ein anderes den Pin schon nutzt (sich selbst ueberspringt es ueber "self").
//
// Freie Pins je Board: Waveshare ESP32-P4-WIFI6 eigene Liste (Stiftleiste, aus dem Schaltplan); andere P4-Boards alle
// GPIOs ausser denen aus der Board-Tabelle (Display, Touch, Funkchip, SD) und der Konsole; S3-Panels alle Pins des
// Chips, die nicht Flash/PSRAM/USB sind – dort belegt das Display die meisten, freie Pins siehe Wiki "Board-Infos".
#pragma once
#include <ArduinoJson.h>
#include <initializer_list>
#include <string>
#include "app_config.h"

// Verhalten beim Einschalten/Neustart, bis die Firmware den Pin uebernimmt (gut 1 s): wichtig fuer Relais
enum PanelPinBoot : uint8_t {
  PPB_FLOAT = 0,   // offen (hochohmig) – mit Pull-down am Eingang des Relaismoduls bleibt es aus
  PPB_PULL = 1,    // interner Pull-up oder Pull-down beim Start – Pegel liegt fest, Relais evtl. kurz an
  PPB_STRAP = 2,   // Startpin: Pegel beim Einschalten bestimmt die Startart – nicht von aussen ziehen
  PPB_SIGNAL = 3,  // beim Start aktiv (USB, JTAG, Konsole) – kann kurz takten/klappern
};

struct PanelPin {
  uint8_t pin;
  bool out;         // als Ausgang nutzbar
  bool adc;         // Analogeingang
  uint8_t boot;     // PanelPinBoot
  const char *note; // Hinweis (Lage an der Leiste, Besonderheit), nullptr = keiner
};

#if !PANEL_SATELLITE
const PanelPin *panel_pin_info(int pin);                 // nullptr = an diesem Board nicht frei
// Wer belegt den Pin? "" = frei. self = Bereich, der gerade speichert und sich nicht selbst melden soll
// ("Schalter", "Sensoren", "Zigbee", "RS485", "LIN", "CAN", "GPS", "Modem", "Meshtastic", "CC1101", "CAN FD", "Hobby", "Votronic")
std::string panel_pin_owner(int pin, const char *self = nullptr);
// Pruefung fuer ein Modul beim Speichern: "" = alle Pins frei und am Board nutzbar, sonst Fehlertext.
// what = Bezeichnung fuer die Meldung (z. B. "LIN RX"), out/adc = gebrauchte Faehigkeit.
std::string panel_pin_check(int pin, const char *self, const char *what, bool out, bool adc);
// Fuer die Kabel-Module (RS485, LIN, GPS …), die sich untereinander schon selbst pruefen: belegt ein Schalter am
// Kabel, ein Sensor am Kabel oder das Board einen dieser Pins? "" = nein, sonst Meldung
std::string panel_pins_io_conflict(std::initializer_list<int> pins);
void panel_pins_json(JsonArray a);                       // freie Pins mit Faehigkeiten, Startverhalten und Belegung
const char *panel_pins_board();                          // Name fuer Meldungen, z. B. "Waveshare ESP32-P4-WIFI6"
#endif
