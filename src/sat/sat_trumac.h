// Truma Trumatic C (C 3402, C 4002, C 6002, C 6002 EH) am Satelliten: ersetzt das analoge Bedienteil der Baureihe 2
// (seit 0.2.37, Beta, an keiner Heizung getestet). Grundlage ist Trumas "Trumatic C Bedienteil – Schnittstellen-
// beschreibung" (34000-10100, 10/2006): Schaltplan und Stueckliste des Original-Bedienteils.
//
// Der Satellit baut das Bedienteil nach, alles galvanisch getrennt vom ESP32:
//   - Betriebsart: zwei Relais statt Schiebeschalter S1 (2x E-A-E): K1 "Ein" verbindet X2-9/10 mit X2-4 (Sommer und
//     Winter), K2 "Winter" zusaetzlich X2-9/10 mit X2-7.
//   - Raumtemperatur: statt Drehknopf R6 (4k7 als Stellwiderstand) eine Kette aus vier Widerstaenden, jeder von einem
//     PhotoMOS ueberbrueckbar (dahinter R7 4k99 an X2-5 und R8 14k nach X2-1 – wie im Original).
//   - Boiler 40/60 °C: PhotoMOS ueberbrueckt R5 (10k5) in R4+R5 zwischen X2-4 und X2-8 (geschlossen = 40 °C).
//   - Kontrolllampen gelb (X2-4 -> X2-2) und rot (X2-3 -> Masse) ueber Optokoppler, optional gruen (Spannung an X2-4).
// Die Heizung erscheint am Panel als Heizungskachel (heat_ext.h, Schluessel "trumaheat:trumac"); Sollwert als Stufe
// 1–9 (TrumaHeatInfo.steps), je Stufe der am alten Drehknopf gemessene Widerstand X2-7 gegen X2-5.
//
// Sicherheit: Flammenueberwachung, Uebertemperatur-Abschaltung usw. bleiben in der Heizungselektronik – der Satellit
// ersetzt nur Schalter und Drehknopf. Nach einem Neustart bleibt die Heizung aus, ausser "nach Neustart
// wiederherstellen" ist eingeschaltet. Ab Werk aus (Modul aus, keine Pins). Verdrahtung: Wiki "Heizung-Trumatic-C".
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

#ifndef WITH_SAT_TRUMAC
#define WITH_SAT_TRUMAC 1
#endif

#define TRUMAC_KEY "trumaheat:trumac"
#define TRUMAC_STEPS 9

#if WITH_SAT_TRUMAC
void sat_trumac_begin();                     // Einstellungen laden, Ausgaenge sicher aus, Kachel anmelden
void sat_trumac_loop();                      // Kontrolllampen auswerten
void sat_trumac_json(JsonObject o);          // Einstellungen + Zustand fuer die Weboberflaeche
String sat_trumac_set(JsonObjectConst d);    // Einstellungen bzw. {"op":..} zum Ausprobieren; "" = ok
String sat_trumac_owner(int pin);            // "Trumatic C …", wenn das Modul diesen GPIO belegt
#else
inline void sat_trumac_begin() {}
inline void sat_trumac_loop() {}
inline void sat_trumac_json(JsonObject) {}
inline String sat_trumac_set(JsonObjectConst) { return "Trumatic C ist in dieser Firmware nicht eingebaut"; }
inline String sat_trumac_owner(int) { return ""; }
#endif
