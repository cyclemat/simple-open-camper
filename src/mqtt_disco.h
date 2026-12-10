// Fremde Geraete aus MQTT auf dem Panel, wie die Anschluesse eines Satelliten:
//  1. MQTT-Discovery im Home-Assistant-Format (ESPHome mit "mqtt:", Tasmota mit SetOption19 1, OpenMQTTGateway …):
//     <praefix>/<art>/[<knoten>/]<objekt>/config, auch geraetebasiert (<praefix>/device/<objekt>/config, "cmps").
//  2. Tasmota mit eigener Discovery (Werkseinstellung): tasmota/discovery/<mac>/config und …/sensors.
//  Beides unter dem Satelliten "MQTT" (Schluessel "satio:MQTT/<punkt>"), ab Werk AUS (NVS "mqdisco": on, pre).
//  3. Zigbee2MQTT-Geraete, die keine Lampe/kein Schalter sind (die kennt z2m.cpp): Sensoren, Kontakte, Rollos,
//     Thermostate, Luefter, Schloesser, einstellbare Werte – Satellit "Zigbee2MQTT" ("satio:Zigbee2MQTT/<punkt>"),
//     immer dabei, sobald Zigbee2MQTT eingerichtet ist. Geraeteliste zwischengespeichert in /z2m_extra.json.
//
// Arten: sensor, binary_sensor, switch, light (an/aus, Helligkeit, Farbtemperatur, Farbe), button, scene, number,
// select, text, cover, valve, climate, water_heater, humidifier, fan, lock, siren. Rollo/Klima/Luefter/Schloss/Knopf
// sind Schalter, Zahl/Auswahl/Text Messwerte – jeweils mit Bedienart (SatPoint::ctl) und PointCtl zum Einstellen.
// Damit gehen Kacheln, Regeln, Live-Ansicht, App und Zusatzdisplays ohne Zusatzarbeit (an/aus bzw. Wert).
//
// Kein Kreislauf: Geraete von Simple Open Camper selbst und die Discovery von Zigbee2MQTT (kennt das Panel direkt)
// werden uebergangen; das Panel meldet hieraus nichts weiter.
// Punktnummern bleiben ueber Neustarts gleich (NVS "mqdisco": "map2"/"zmap" = Hash der Kennung -> Art + Nr.).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "sat_proto.h"

#ifndef WITH_MQTT_DISCO
#define WITH_MQTT_DISCO 0
#endif
#define MQD_SAT_ID "MQTT"
#define MQD_Z2M_SAT_ID "Zigbee2MQTT"

// Quellen (eigene Punkt-Nummern je Quelle)
enum MqdSrc : uint8_t { MQD_DISCO = 0, MQD_Z2M = 1 };

struct MqdInfo {
  uint16_t entities = 0;   // uebernommene Entitaeten
  uint16_t devices = 0;    // davon Geraete
  uint16_t skipped = 0;    // uebergangen (eigene, Zigbee2MQTT, nicht unterstuetzte Art)
};

#if WITH_MQTT_DISCO
void mqd_begin();
bool mqd_enabled();
std::string mqd_prefix();
void mqd_set(bool on, const std::string &prefix);   // speichert und verbindet MQTT neu (z2m_restart)
MqdInfo mqd_info();
// fuer z2m.cpp
std::vector<std::string> mqd_topics();                // beim (Neu-)Verbinden abonnieren
std::vector<std::string> mqd_take_new_topics();       // neu entdeckte Zustands-Topics (Arbeits-Task)
void mqd_after_subscribe();                           // danach: Zustand neuer Geraete abfragen (Arbeits-Task)
bool mqd_handle(const std::string &topic, const char *payload, size_t len);   // MQTT-Task; true = erledigt
bool mqd_wants_topic(const std::string &topic);       // Topic gehoert (auch) hierher – nicht abbestellen
// Zigbee2MQTT: Geraeteliste (bridge/devices, gefiltert; zeigt auf ein JsonArrayConst) bzw. Zwischenspeicher laden
void mqd_z2m_devices(const void *json_array, const std::string &base);
bool mqd_z2m_load(const std::string &base);           // false = kein passender Zwischenspeicher
// fuer panelsat.cpp (Punkte wie ein Satellit)
std::vector<SatPoint> mqd_points(uint8_t src);
bool mqd_switch(uint8_t src, SatPointKind k, uint8_t idx, bool on, std::string *err);
bool mqd_dim(uint8_t src, SatPointKind k, uint8_t idx, int pct, std::string *err);
bool mqd_light(uint8_t src, SatPointKind k, uint8_t idx, int hue, int sat, int ct, std::string *err);
bool mqd_ctl(uint8_t src, SatPointKind k, uint8_t idx, PointCtl &out);
bool mqd_cmd(uint8_t src, SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err);
uint32_t mqd_version();
std::string mqd_device_name(uint8_t src, SatPointKind k, uint8_t idx);   // Geraet des Punkts (Gruppe in der Liste)
std::string mqd_mode_text(const std::string &mode);   // Betriebsart/Zustand lesbar ("heat" -> "Heizen")
#else
inline void mqd_begin() {}
inline bool mqd_enabled() { return false; }
inline std::string mqd_prefix() { return "homeassistant"; }
inline void mqd_set(bool, const std::string &) {}
inline MqdInfo mqd_info() { return {}; }
inline std::vector<std::string> mqd_topics() { return {}; }
inline std::vector<std::string> mqd_take_new_topics() { return {}; }
inline void mqd_after_subscribe() {}
inline bool mqd_handle(const std::string &, const char *, size_t) { return false; }
inline bool mqd_wants_topic(const std::string &) { return false; }
inline void mqd_z2m_devices(const void *, const std::string &) {}
inline bool mqd_z2m_load(const std::string &) { return true; }
inline std::vector<SatPoint> mqd_points(uint8_t) { return {}; }
inline bool mqd_switch(uint8_t, SatPointKind, uint8_t, bool, std::string *) { return false; }
inline bool mqd_dim(uint8_t, SatPointKind, uint8_t, int, std::string *) { return false; }
inline bool mqd_light(uint8_t, SatPointKind, uint8_t, int, int, int, std::string *) { return false; }
inline bool mqd_ctl(uint8_t, SatPointKind, uint8_t, PointCtl &) { return false; }
inline bool mqd_cmd(uint8_t, SatPointKind, uint8_t, char, const std::string &, std::string *) { return false; }
inline uint32_t mqd_version() { return 0; }
inline std::string mqd_device_name(uint8_t, SatPointKind, uint8_t) { return std::string(); }
inline std::string mqd_mode_text(const std::string &mode) { return mode; }
#endif
