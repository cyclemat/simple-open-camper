// Schalter am Kabel direkt am Panel (seit 0.2.38, Beta) – dasselbe wie die Schalter der GPIO-Karte eines Satelliten:
//   bis zu 16 Ausgaenge: Relais (auch aktiv Low), Dimmer (PWM), Warm-/Kaltweiss, RGB, RGBW (2–4 PWM-Kanaele),
//   Zustand nach dem Start je Schalter: aus, an oder wie zuletzt (ab Werk aus);
//   dazu optional eine Relaisplatine mit Schieberegistern 74HC595 (8–32 Relais an 3–4 Pins), deren Relais wie Pins
//   gewaehlt werden ("Relais 1" …).
// Erscheinen wie die Anschluesse eines Satelliten "Schalter" (pt_ext.h): Kacheln, Regeln, Home Assistant, Zusatzdisplays.
// Eingaenge/Kontakte, Tanksonden, DS18B20, Analog und MPU-6050 gibt es schon bei den Sensoren am Kabel (wsens.h).
// Pins prueft panel_pins (frei am Board, kein anderes Modul). Ab Werk kein Schalter eingerichtet: kein Pin wird
// angefasst. Einstellungen: Weboberflaeche, Seite "Sensoren", Karte "Schalter am Kabel" (/api/pswitch).
#pragma once
#include <ArduinoJson.h>
#include <functional>
#include <string>
#include "app_config.h"

#define PSW_SAT_ID "Schalter"

#ifndef WITH_PSWITCH
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_PSWITCH 0
#else
#define WITH_PSWITCH 1
#endif
#endif

#if WITH_PSWITCH
void pswitch_begin();                         // Einstellungen laden, Ausgaenge setzen, als Wertequelle anmelden
void pswitch_loop();                          // Zustaende verzoegert speichern (Flash schonen)
void pswitch_json(JsonObject o);              // Einstellungen, Zustaende und freie Pins fuer die Weboberflaeche
std::string pswitch_set(JsonObjectConst o);   // pruefen, speichern, anwenden; "" = ok
std::string pswitch_action(JsonObjectConst o);   // {"idx":n,"on":bool} bzw. {"idx":n,"bri":0..100} – zum Ausprobieren
void pswitch_for_pins(const std::function<void(int pin, const std::string &what)> &f);   // belegte Pins
#else
inline void pswitch_begin() {}
inline void pswitch_loop() {}
inline void pswitch_for_pins(const std::function<void(int, const std::string &)> &) {}
#endif
