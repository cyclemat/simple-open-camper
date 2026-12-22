// Panel-Werte an den Victron GX senden (seit 0.2.56, Beta) – NUR ANZEIGE.
// Ausgewaehlte Tanks/Gas, Temperaturen und Akkus des Panels gehen per MQTT an den Broker des GX (dieselbe Verbindung
// wie cerbo.cpp). Dort legt unser Treiber "soc-gx" (eigenes Projekt, laeuft auf dem GX) daraus D-Bus-Geraete an, die
// GX-Display, Remote Console und VRM wie Victron-Tanks/-Sensoren/-Akkus zeigen.
//   soc/<host>/cat  Katalog, retained: {"v":1,"name":"<Panelname>","items":[{"id","k":"tank|temp|bat","n",…}]}
//                   leer = Panel abmelden (Treiber entfernt die Geraete) – wird beim Ausschalten gesendet
//   soc/<host>/st   Werte {"<id>":{…}}: alle 5 s nur Geaendertes, alle 60 s alles
//   soc/<host>/hb   Lebenszeichen alle 30 s (der Treiber setzt nach 90 s ohne Nachricht "nicht verbunden")
// <host> = letzte 6 Stellen der MAC (fest; ein Umbenennen des Panels aendert keine Geraetenummer am GX).
// Je Eintrag eine feste Nummer (id w<n> Tank, t<n> Temperatur, b<n> Akku), damit Umbenennen nichts neu anlegt.
// Sicherheit: nur Anzeigewerte – nie Ladegrenzen, /Info/*, DVCC o. ae. Kein Kreislauf: Werte, die vom GX oder von
// Victron stammen (cerbo:, gx:, victron:, satshunt:, satio:GX/ und Bruecken wie NMEA 2000, RV-C, HA, MQTT), lassen sich
// nicht auswaehlen; cerbo.cpp liest die Dienste des Treibers (ProductName GX_OWN_PRODUCT) nie zurueck.
// Speicher: kein Task, kein Dauerpuffer. Werte werden in loop() gelesen und als kurze Nachricht (PSRAM) an den
// Cerbo-Task uebergeben, dem der MQTT-Client gehoert. Ab Werk aus (NVS "gxout": on, cfg, reg).
// Schalter: WITH_GXOUT (cerbo.h; Panels mit Cerbo-Unterstuetzung 1, Satellit/Victron-Edition 0).
#pragma once
#include <ArduinoJson.h>
#include <string>
#include "cerbo.h"

#define GXOUT_MAX 32   // Treiber: hoechstens 32 Eintraege je Panel

#if WITH_GXOUT
void gx_out_begin();                          // Einstellungen laden
void gx_out_loop();                           // aus loop(): Takt 1 s, liest Werte und legt Nachrichten ab
bool gx_out_on();
void gx_out_status(JsonObject o);             // kurz: on, Status, zuletzt gesendet (fuer /api/cerbo)
void gx_out_json(JsonObject o);               // alles: Auswahl, moegliche Werte, Status (/api/gxout)
std::string gx_out_set(JsonObjectConst o);    // {"on":bool,"items":[…]} pruefen, speichern; "" = ok (Text deutsch)
void gx_out_debug();                          // serieller Befehl "gxout"
bool gx_out_key_allowed(const std::string &key);   // false = kommt vom GX/Victron oder unbekannte Quelle
#else
inline void gx_out_begin() {}
inline void gx_out_loop() {}
inline bool gx_out_on() { return false; }
inline void gx_out_debug() {}
#endif
