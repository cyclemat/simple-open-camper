// Fahrzeug-CAN (seit 0.2.47, Beta – an keinem Fahrzeug getestet): Zuendung, Motor, Tueren, Heckklappe, Handbremse …
// vom CAN-Bus des Basisfahrzeugs MITLESEN. Das Panel sendet nie etwas auf den Fahrzeugbus: solange das Modul an ist,
// laeuft der CAN-Bus zwangsweise "nur mithoeren" (can_force_listen) – auch RV-C, NMEA 2000 und Akkus senden dann nicht.
//
// Welche Nachricht was bedeutet, steht NICHT in der Firmware, sondern auf der SD-Karte: je Hersteller eine Textdatei
// <SD>/panel/fahrzeug/<hersteller>.txt (Vorlagen im Repo-Ordner FahrzeugSD_Files/, erzeugt u. a. mit
// tools/opendbc_export.py aus commaai/opendbc, MIT). Das Panel legt daneben <hersteller>.idx an (Index wie bei den
// Truma-Fehlertexten: Typ-Schluessel -> Stelle in der Datei) und liest beim Start nur den Block des gewaehlten Typs.
// Im RAM liegen nur dessen Signale (max. VEHCAN_MAX_SIG, je ~40 Byte).
//
// Datei (UTF-8, '|' getrennt, '#' = Kommentar):
//   H|<Herstellername fuer die Auswahl>
//   T|<typ-schluessel>|<Anzeigename>|<Bitrate kbit/s>|<Hinweis zum Abgriff>
//   S|<punkt>|<Kennung hex>|<Startbit>|<Laenge>|<Art>|<Bedingung>                  (Ein/Aus-Punkte)
//   S|<punkt>|<Kennung hex>|<Startbit>|<Laenge>|<Art>|<Faktor>|<Offset>[|<ungueltig ab>]   (Werte)
// S-Zeilen gehoeren zur T-Zeile darueber. Kennung mit 8 Stellen oder > 7FF = 29 Bit. Startbit/Laenge wie in einer
// DBC-Datei; Art i = Intel (little endian, @1), m = Motorola (big endian, @0), Zusatz s = mit Vorzeichen.
// Bedingung: =1, !0, >3, <2 – erfuellt heisst "offen" (Tueren, Klappen) bzw. "an" (Zuendung, Motor, verriegelt …).
// Punkte: siehe VEHCAN_POINTS in vehcan.cpp (zuendung, motor, tuer_fl, tuer_fr, tuer_hl, tuer_hr, schiebe_l,
// schiebe_r, heck, haube, verriegelt, handbremse, rueckwaerts, drehzahl, tempo, tank, tank_l, km, aussen, kuehlwasser,
// spannung).
//
// Mitschnitt-Assistent (Web + serieller Befehl "fahrzeug"): Ruhe aufnehmen -> Aktion (z. B. Fahrertuer oeffnen) ->
// rueckgaengig machen -> das Panel nennt die Bits, die genau dabei umgesprungen sind; uebernehmen schreibt eine S-Zeile
// in <SD>/panel/fahrzeug/eigene.txt (Typ "eigene"). Tabelle dafuer (~23 KB PSRAM) nur waehrend des Assistenten.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "can.h"

//
// SATELLITEN (seit 0.2.48, Beta): gleiche Auswertung, aber ohne SD-Karte. Die Herstellerdateien liegen fest in der
// Firmware (src/vehcan_emb.h, erzeugt von tools/make_vehcan_files.py aus FahrzeugSD_Files/ – nach Aenderungen dort neu
// erzeugen), eigene.txt des Assistenten im NVS. Die CAN-Pins stehen in der Fahrzeug-Karte der Satelliten-Weboberflaeche
// (der CAN-Bus des Satelliten gehoert allein dem Fahrzeug, immer nur mithoeren). Die Werte gibt der Satellit als eigene
// Punkte ab Nummer VEHCAN_SAT_IDX_BASE ans Panel weiter (MQTT, UDP, RS485, Bluetooth) – dort wie jeder Satelliten-Punkt
// fuer Kacheln, Regeln und die Alarmanlage.
#ifndef WITH_VEHCAN
#define WITH_VEHCAN WITH_CAN   // alle Panels und Satelliten mit CAN (Satelliten: -DWITH_CAN=1 in satellite/platformio.ini)
#endif

#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
#define VEHCAN_NO_SD 1         // Dateien in der Firmware, eigene.txt im NVS
#else
#define VEHCAN_NO_SD 0
#endif
#define VEHCAN_SAT_IDX_BASE 200   // Satellit: Punkte input201…, analog201…, temp201… (frei: Hymer ab 100, IR 90)

#define VEHCAN_DIR "/sd/panel/fahrzeug"
#define VEHCAN_SAT_ID "Fahrzeug"
#define VEHCAN_OWN_FILE "eigene.txt"
#define VEHCAN_OWN_TYPE "eigene"
#define VEHCAN_MAX_SIG 40

struct VehCanCfg {
  bool on = false;          // ab Werk aus
  std::string file;         // Herstellerdatei ohne Pfad, z. B. "vw.txt"
  std::string type;         // Typ-Schluessel, z. B. "vw-mqb"
};

struct VehCanInfo {
  std::string state;        // Klartext
  std::string type_name, hint;
  uint32_t bitrate = 0;     // aus der Typzeile (bps)
  int sigs = 0;             // geladene Signale
  uint32_t frames = 0;      // Nachrichten seit dem Laden
  uint32_t hits = 0;        // davon mit einem Signal des Typs
  bool quiet = true;        // Bus ruht (Fahrzeug schlaeft) bzw. noch nichts empfangen
};

struct VehCanVal {
  std::string key, name, unit;
  bool bin = true;          // Ein/Aus-Punkt (sonst Wert)
  bool door = false;        // Tuer/Klappe: on = offen
  bool seen = false;
  bool on = false;
  float value = 0;
  int32_t age_s = -1;
};

struct VehCanFile {
  std::string file, name;
  long size = 0;
};

struct VehCanType {
  std::string key, name, hint;
  uint32_t bitrate = 0;
};

struct VehCanCand {          // Kandidat des Assistenten: ein Bit, das bei der Aktion umsprang und danach zurueck
  uint32_t id = 0;
  bool ext = false;
  uint8_t byte = 0, bit = 0;
  bool act = false;          // Wert waehrend der Aktion
};

struct VehCanLearn {
  int phase = 0;             // 0 aus, 1 Ruhe, 2 Aktion, 3 Rueckgaengig, 4 Ergebnis, 5 Bitrate wird gesucht
  uint32_t bitrate = 0;
  int ids = 0;               // verschiedene Kennungen gesehen
  uint32_t frames = 0;
  int noisy = 0;             // Bits, die sich schon in Ruhe aendern (werden ignoriert)
  uint32_t secs = 0;         // Sekunden in der aktuellen Phase
  std::string msg;
  std::vector<VehCanCand> cand;
};

void vehcan_begin();
VehCanCfg vehcan_cfg();
std::string vehcan_set_cfg(const VehCanCfg &c);   // "" = ok, sonst Fehlertext
VehCanInfo vehcan_info();
std::vector<VehCanVal> vehcan_values();
std::vector<VehCanFile> vehcan_files();
std::vector<VehCanType> vehcan_types(const std::string &file, std::string *err = nullptr);
// Assistent: "ruhe" (Start, bitrate 0 = die des Typs bzw. aktuelle), "aktion", "zurueck", "suche" (Bitrate suchen),
// "stopp". Liefert "" oder einen Fehlertext.
std::string vehcan_learn(const std::string &what, uint32_t bitrate = 0);
VehCanLearn vehcan_learn_state();
// Kandidat idx als Punkt in eigene.txt speichern (ersetzt eine vorhandene Zeile fuer diesen Punkt)
std::string vehcan_learn_save(const std::string &point, size_t idx);
bool vehcan_point_known(const std::string &key);
void vehcan_debug(const char *arg);               // serieller Befehl "fahrzeug"

#if VEHCAN_NO_SD
struct SatPoint;
// Satellit: Punkte (Nummern ab VEHCAN_SAT_IDX_BASE) an die Liste haengen, Aenderungszaehler fuer das Weitergeben
void vehcan_sat_points(std::vector<SatPoint> &out);
uint32_t vehcan_sat_version();
const char *vehcan_license();   // Lizenztext der eingebetteten opendbc-Daten (MIT) fuer die Weboberflaeche
#endif
