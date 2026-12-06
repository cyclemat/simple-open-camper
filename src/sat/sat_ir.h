// Satellit als IR-Sender ("IR-Satellit", seit 0.2.28, Beta): eine oder mehrere IR-LEDs an einem GPIO (ueber Transistor,
// in alle Richtungen, deckt den ganzen Wohnwagen ab) steuern Geraete, die nur eine Infrarot-Fernbedienung haben.
// Ab Werk aus (kein Pin). Geraete melden sich als Heizungs-/Klima-Kachel (heat_ext.h) und werden am Panel bedient.
// Bisher: MaxxFan Deluxe (Dachluefter). IR ist eine Einbahnstrasse – angezeigt wird, was zuletzt gesendet wurde.
// Anlernen (seit 0.2.28, Beta): mit einem IR-Empfaenger (TSOP38238/VS1838B) an einem zweiten GPIO lassen sich Tasten
// einer beliebigen Fernbedienung aufnehmen (z. B. Truma Saphir, dessen Code nicht entschluesselt ist) und als Schalter
// am Panel wieder senden. Je Taste ein "An"-Code und optional ein "Aus"-Code (dann ein Schalter mit Zustand, sonst ein
// Taster). Codes liegen kompakt im NVS ("satirk"), der Aufnahmepuffer nur waehrend des Anlernens im RAM.
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>
#include "../sat_proto.h"

#ifndef WITH_SAT_IR
#define WITH_SAT_IR 1
#endif

// Geraete (Bitmaske "dev")
#define SAT_IR_MAXXFAN 0x01
#define SAT_IR_SAPHIR 0x02   // Truma Saphir (Klimaanlage) – ueber angelernte Tasten, siehe sat_ir.cpp

#define SAT_IR_KEYS 6          // angelernte Tasten
#define SAT_IR_IDX_BASE 90     // Punkt-Nummern der Tasten ("switch90".."switch95"), unter HYMER_IDX_BASE (100)

#if WITH_SAT_IR
void sat_ir_begin();                         // Einstellungen laden, Sender einrichten, Kacheln anmelden
void sat_ir_json(JsonObject o);              // Einstellungen + Stand fuer die Weboberflaeche
String sat_ir_set(JsonObjectConst d);        // {"pin":n,"dev":bits} – speichern und anwenden; "" = ok
bool sat_ir_uses(int pin);                   // GPIO belegt? (Sender oder Empfaenger)
void sat_ir_loop();                          // Anlernen auswerten
static inline bool sat_ir_is_idx(uint8_t idx) { return idx >= SAT_IR_IDX_BASE && idx < SAT_IR_IDX_BASE + SAT_IR_KEYS; }
void sat_ir_points(std::vector<SatPoint> &r, uint32_t nonce);   // angelernte Tasten als Schalter
bool sat_ir_has_keys();
bool sat_ir_key(uint8_t idx, uint8_t val);   // Taste senden (val 0 = Aus-Code, sonst An-Code; 2 = umschalten)
uint32_t sat_ir_version();
// Rohes Senden fuer weitere Geraete: Folge aus Puls/Pause-Dauern in µs (gerade Index = Puls mit Traeger)
bool sat_ir_send_raw(const uint16_t *us, size_t n, uint32_t carrier_hz = 38000, float duty = 0.33f);
#else
inline void sat_ir_begin() {}
inline void sat_ir_json(JsonObject) {}
inline String sat_ir_set(JsonObjectConst) { return "IR ist in dieser Firmware nicht eingebaut"; }
inline bool sat_ir_uses(int) { return false; }
inline void sat_ir_loop() {}
static inline bool sat_ir_is_idx(uint8_t) { return false; }
inline void sat_ir_points(std::vector<SatPoint> &, uint32_t) {}
inline bool sat_ir_has_keys() { return false; }
inline bool sat_ir_key(uint8_t, uint8_t) { return false; }
inline uint32_t sat_ir_version() { return 0; }
#endif
