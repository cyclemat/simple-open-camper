// Eigene MQTT-Topics (seit 0.2.52, Beta) – der MQTT-Broker als Drehscheibe im Camper:
//   bis zu 16 frei waehlbare Topics abonnieren; jedes wird ein Punkt "MQTT-Topics" (pt_ext.h) und damit Kachel,
//   Regel-Ausloeser/-Bedingung, Home-Assistant-Wert … Art je Eintrag:
//     Wert     – Zahl oder Text aus der Nachricht, optional aus JSON ueber einen einfachen Pfad
//                ("Temperature.value", "sensors[0].val"; nur Punkt und [Index], kein voller JSONPath)
//     Schalter – Zustand aus dem Topic, Schalten schreibt Inhalt an/aus auf das Befehls-Topic
//   Dazu die Regel-Aktion "auf MQTT-Topic schreiben" und der Ausloeser "MQTT-Topic meldet" (rules.cpp).
// Speicher: der MQTT-Task kopiert die Nachricht nur ins PSRAM; ausgewertet wird in loop() mit ArduinoJson ueber PSRAM.
// Kein Task, kein Dauerpuffer. Kein Kreislauf: Empfangenes wird nie zurueckgemeldet.
// Laeuft ueber den vorhandenen MQTT-Client (z2m.cpp). Ab Werk keine Eintraege = nichts wird abonniert.
// Einstellungen: Weboberflaeche, Einstellungen -> MQTT, Karte "Eigene MQTT-Topics" (/api/mqttuser).
#pragma once
#include <ArduinoJson.h>
#include <string>
#include <utility>
#include <vector>
#if !defined(PANEL_SATELLITE) || !PANEL_SATELLITE
#include "app_config.h"
#endif

#define MQU_SAT_ID "MQTT-Topics"   // Punkte: satio:MQTT-Topics/analog<n> bzw. /switch<n> ("MQTT" gehoert mqtt_disco)
#define MQU_MAX 16

#ifndef WITH_MQTT_USER
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_MQTT_USER 0
#else
#define WITH_MQTT_USER 1
#endif
#endif

#if WITH_MQTT_USER
void mqtt_user_begin();                          // Einstellungen laden, als Wertequelle anmelden (vor z2m_begin)
void mqtt_user_loop();                           // aus loop(): empfangene Nachrichten auswerten
void mqtt_user_json(JsonObject o);               // Eintraege + aktuelle Werte fuer die Weboberflaeche
std::string mqtt_user_set(JsonObjectConst o);    // {"items":[…]} pruefen, speichern, anwenden; "" = ok
void mqtt_user_debug();                          // serieller Befehl "mqttuser"
// Auf ein Topic schreiben (Regel-Aktion, Schalter). Wartet nie; false + Text, wenn es nicht geht.
bool mqtt_user_publish(const std::string &topic, const std::string &payload, bool retain, std::string *err);
std::vector<std::pair<std::string, std::string>> mqtt_user_keys();   // Punkt-Schluessel + Name (Auswahl im Regel-Editor)
// Haken fuer z2m.cpp
std::vector<std::string> mqu_topics();           // Arbeits-Task: alle Topics (nach dem Verbinden)
std::vector<std::string> mqu_take_new_topics();  // Arbeits-Task: nach einer Aenderung die (neu) zu abonnierenden, sonst leer
std::vector<std::string> mqu_take_dropped_topics();   // Arbeits-Task: nicht mehr gebrauchte Topics (abbestellen)
bool mqu_wants_topic(const std::string &topic);  // nicht abbestellen
void mqu_handle(const std::string &topic, const char *payload, size_t len);   // MQTT-Task: nur kopieren
#else
inline void mqtt_user_begin() {}
inline void mqtt_user_loop() {}
inline void mqtt_user_debug() {}
inline bool mqtt_user_publish(const std::string &, const std::string &, bool, std::string *err) {
  if (err) *err = "Diese Firmware kann nicht auf MQTT-Topics schreiben";
  return false;
}
inline std::vector<std::pair<std::string, std::string>> mqtt_user_keys() { return {}; }
inline std::vector<std::string> mqu_topics() { return {}; }
inline std::vector<std::string> mqu_take_new_topics() { return {}; }
inline std::vector<std::string> mqu_take_dropped_topics() { return {}; }
inline bool mqu_wants_topic(const std::string &) { return false; }
inline void mqu_handle(const std::string &, const char *, size_t) {}
#endif
