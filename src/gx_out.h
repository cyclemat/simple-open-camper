// Panel-Werte an den Victron GX senden (seit 0.2.56, Beta – bisher nur mit dem Simulator am Cerbo getestet, noch nicht
// mit einem echten Panel).
// Ausgewaehlte Tanks/Gas, Temperaturen und Akkus des Panels gehen per MQTT an den Broker des GX (dieselbe Verbindung
// wie cerbo.cpp). Dort legt unser Treiber "soc-gx" (eigenes Projekt, laeuft auf dem GX) daraus D-Bus-Geraete an, die
// GX-Display, Remote Console und VRM wie Victron-Tanks/-Sensoren/-Akkus zeigen.
// Seit 0.2.56 (Beta, Treiber ab v0.5) ausserdem Schalter (Zigbee-/Shelly-/WLED-Lichter und -Steckdosen, Schalter an
// Satelliten), Heizungen/Klima (je Heizung eine Karte mit An/Aus + Solltemperatur, Modus, Luefter, Boiler, Energie –
// nur was das Bedienteil kann) als Schalterkarten, Melder (Tuer/Fenster, Bewegung, Wasser, Rauch …) als
// GenericInput (nur Anzeige) und die GPS-Position des Panels (WITH_GPS; Quelle nur gps_info(): GPS-Modul am Kabel,
// Meshtastic oder Handy – nie eine Position vom GX oder von NMEA 2000) als GPS-Dienst (nur Anzeige, hoechstens einer).
// Venus-OS-Version: Schalter, Heizungen und Melder gehen zurzeit NUR mit Venus OS v3.90-beta21 oder neuer (Update-Kanal
// "Beta" am GX); Tanks, Temperaturen, Akkus (getestet mit v3.72) und GPS auch mit der normalen Version.
//   soc/<host>/cat  Katalog, retained: {"v":1,"name":"<Panelname>","ctl":bool,"vrm":bool,"r":Revision,
//                   "items":[{"id","k":"tank|temp|bat|sw|in|gps","n",…}]}  (r = Pruefsumme von Inhalt und Geraeten)
//                   leer = Panel abmelden (Treiber entfernt die Geraete) – wird beim Ausschalten gesendet
//   soc/<host>/st   Werte {"<id>":{…}}: alle 5 s nur Geaendertes, alle 60 s alles (nach einem Befehl 5 s lang jede s;
//                   GPS {"lat","lon","alt","kmh","crs","sat","fix":1} bzw. {"fix":0} auch dann hoechstens alle 5 s)
//   soc/<host>/hb   Lebenszeichen alle 30 s (der Treiber setzt nach 90 s ohne Nachricht "nicht verbunden")
//   soc/<host>/set  Befehl vom GX {"id":"s3","s":0|1,"r":…} bzw. {"id":"h2_set","d":21.5,"r":…} – nie retained; das
//                   Panel abonniert es nur, solange "Bedienung vom GX erlauben" an ist (ab Werk aus), und lehnt Befehle
//                   ohne bzw. mit anderer Revision "r" ab (die Nummer kann inzwischen ein anderes Geraet sein)
// <host> = letzte 6 Stellen der MAC (fest; ein Umbenennen des Panels aendert keine Geraetenummer am GX).
// Je Auswahl eine feste Nummer (id w<n> Tank, t<n> Temperatur, b<n> Akku, s<n> Schalter, i<n> Melder,
// h<n>_<teil> Heizung, p<n> GPS), damit Umbenennen nichts neu anlegt; eben frei gewordene Nummern werden zuletzt neu vergeben. Hoechstens GXOUT_MAX Katalog-Eintraege (eine Heizung
// belegt bis zu 6).
// Sicherheit: nie Ladegrenzen, /Info/*, DVCC o. ae.; Schalter, die am Panel eine Rueckfrage oder einen Code brauchen
// (Alarmanlage, Wegfahr-Alarm, Schloss, Lader/Wechselrichter, E-Block-Hauptschalter …), gehen nur als Anzeige
// ("lock") raus und das Panel prueft jeden Befehl erneut. Heizung: nur was die Panel-Oberflaeche ohne Rueckfrage
// erlaubt (kein Entkoken, kein Fehler-Reset, keine Zeitschaltung). Kein Kreislauf: Werte, die vom GX oder von Victron
// stammen (cerbo:, gx:, victron:, satshunt:, satio:GX/ und Bruecken wie NMEA 2000, RV-C, HA, MQTT), lassen sich nicht
// auswaehlen; cerbo.cpp liest die Dienste des Treibers (ProductName GX_OWN_PRODUCT) nie zurueck.
// Speicher: kein Task, kein Dauerpuffer. Werte werden in loop() gelesen und als kurze Nachricht (PSRAM) an den
// Cerbo-Task uebergeben, dem der MQTT-Client gehoert; Befehle legt der MQTT-Task in eine kleine Warteschlange (PSRAM,
// nur beim Zuhoeren), ausgefuehrt werden sie in loop() (LVGL-Task) wie Antippen am Panel.
// Ab Werk aus (NVS "gxout": on, cfg; "gxctl": ctl, vrm, reg – eigener Namensraum, nicht in der Sicherung).
// Schalter: WITH_GXOUT (cerbo.h; Panels mit Cerbo-Unterstuetzung 1, Satellit/Victron-Edition 0),
// WITH_GXOUT_CTL (Bedienung vom GX, Standard = WITH_GXOUT; 0 = nur Anzeige, abonniert nichts).
#pragma once
#include <ArduinoJson.h>
#include <string>
#include "cerbo.h"

#define GXOUT_MAX 32   // Treiber: hoechstens 32 Katalog-Eintraege je Panel

#ifndef WITH_GXOUT_CTL
#define WITH_GXOUT_CTL WITH_GXOUT
#endif

#if WITH_GXOUT
void gx_out_begin();                          // Einstellungen laden
void gx_out_loop();                           // aus loop(): Befehle vom GX ausfuehren, Takt 1 s fuer die Werte
bool gx_out_on();
void gx_out_status(JsonObject o);             // kurz: on, ctl, Status, zuletzt gesendet (fuer /api/cerbo)
void gx_out_json(JsonObject o);               // alles: Auswahl, moegliche Werte, Status (/api/gxout)
// {"on":bool,"ctl":bool,"vrm":bool,"items":[…]} (alles optional) pruefen, speichern; "" = ok (Text deutsch)
std::string gx_out_set(JsonObjectConst o);
// serieller Befehl "gxout" (arg ""); "gxout set {json}" spielt einen Befehl wie vom GX ein (gleiche Pruefungen)
void gx_out_debug(const char *arg = "");
bool gx_out_key_allowed(const std::string &key);   // false = kommt vom GX/Victron oder unbekannte Quelle
#else
inline void gx_out_begin() {}
inline void gx_out_loop() {}
inline bool gx_out_on() { return false; }
inline void gx_out_debug(const char * = "") {}
#endif
