// Alarmanlage des Panels (seit 0.2.46, BETA – an keinem Fahrzeug getestet). Ab Werk aus, kein eigener Task: laeuft in
// der Hauptschleife (alarm_loop, gleicher Task wie die Oberflaeche), Speicher nur fuer die Einstellungen.
//
// Melder = beliebige Punkte der Geraeteliste ("satio:<sat>/<punkt>"): Kontakte am Kabel, Eingaenge der Satelliten,
// Zigbee direkt (Kontakt, Bewegung, Vibration, Gas, Rauch, CO …), Zigbee2MQTT/MQTT, der Wegfahr-Alarm des GPS
// ("satio:GPS/input3"). Je Melder: Art (Tuer, Fenster, Bewegung, Erschuetterung, Gas, GPS, Sonstiges), in welchem Modus
// er gilt (Abwesend / Nacht), verzoegert (Betreten-Zeit, z. B. Eingangstuer) und wann er ausloest (automatisch:
// Kontakt bei "offen", alles andere bei "an").
// Ausgaenge = beliebige schaltbare Kacheln: Sirene aussen, Sirene innen, Licht.
//
// Ablauf: Scharf schalten (Abwesend oder Nacht) -> Verlassen-Zeit -> scharf. Ein verzoegerter Melder startet die
// Betreten-Zeit (Panel zeigt den Ziffernblock), jeder andere loest sofort aus: Sirenen + Licht fuer die Alarmdauer,
// Hinweis, Ton und Nachricht aufs Handy (mit GPS-Kartenlink). Danach bleibt die Anlage scharf (Alarmspeicher).
// Gasmelder gelten immer (24 h): Innensirene + Nachricht, am Panel ohne Code leise schaltbar, KEIN Licht (Funken).
// Ausschalten am Panel nur mit Code (Ziffernblock, pincode.h); Webinterface, App und Regeln ohne Code.
//
// Punkte "Alarmanlage" (pt_ext.h): switch1 Abwesend, switch2 Nacht, input1 Alarm (Zustand als Text),
// switch3 Gasalarm (nur mit Gasmeldern; aus = leise).
#pragma once
#include "app_config.h"
#include <ArduinoJson.h>
#include <string>
#include "rules.h"

#ifndef WITH_ALARM
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_ALARM 0
#else
#define WITH_ALARM WITH_RULES
#endif
#endif

#define ALARM_SAT_ID "Alarmanlage"

#if WITH_ALARM
void alarm_begin();
void alarm_loop();                                  // Hauptschleife (UI-Task): Melder, Zeiten, Ausgaenge
void alarm_json(JsonObject out);                    // /api/alarm GET: Einstellungen, Zustand, has_pin
// /api/alarm POST: {"cfg":{…}} | {"pin":"1234"|""} | {"mode":"away|night|off"} | {"mute":true} | {"test":"out|in|light"}
std::string alarm_post(JsonObjectConst in);         // Fehlertext oder ""
void alarm_debug();                                 // serieller Befehl "alarm"
#else
inline void alarm_begin() {}
inline void alarm_loop() {}
#endif
