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
#include <vector>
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

// Fuer die ganze Seite "Alarmanlage" (ui/ui_alarmpage.cpp) – threadsicher, Aufruf aus dem UI-Task
struct AlarmDetView {
  std::string name;
  uint8_t t = 6;                      // 0 Tuer, 1 Fenster, 2 Bewegung, 3 Erschuetterung, 4 Gas, 5 GPS, 6 Sonstiges
  bool ok = false, act = false;       // Wert da / loest gerade aus (offen, Bewegung …)
  bool away = false, night = false;   // gilt bei Abwesend / Nacht
  bool delayed = false;               // Betreten-Zeit
};
struct AlarmView {
  bool on = false, has_pin = false, has_gas = false;
  uint8_t mode = 0;                   // 0 aus, 1 Abwesend, 2 Nacht
  uint8_t phase = 0;                  // 0 aus, 1 Verlassen-Zeit, 2 scharf, 3 Betreten-Zeit, 4 Alarm
  uint32_t left = 0;                  // Sekunden bis Ende der Verlassen-/Betreten-Zeit
  bool mem = false;                   // Alarmspeicher (hat ausgeloest)
  std::string mem_time, cause, warn;  // mem_time "HH:MM" oder ""
  bool gas = false, gas_mute = false;
  std::string gas_cause;
  std::vector<AlarmDetView> det;
};
AlarmView alarm_view();
std::string alarm_set_mode(uint8_t mode);           // 1 Abwesend, 2 Nacht, 0 aus (ohne Code – Aufrufer fragt nach)
bool alarm_disarm_pin(const std::string &pin, std::string *err);
void alarm_mute_gas();
#else
inline void alarm_begin() {}
inline void alarm_loop() {}
#endif
