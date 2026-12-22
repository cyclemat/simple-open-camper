// GPS-Empfaenger am Kabel (u-blox NEO-6M, NEO-7M, NEO-M8N und andere NMEA-Module wie ATGM336H). BETA, an keinem
// Modul getestet. Eigene Umsetzung, keine Bibliothek: NMEA 0183 (RMC, GGA, GSV) von jedem Satellitensystem
// ($GP GPS, $GL GLONASS, $GA Galileo, $GB/$BD BeiDou, $GN gemischt) und u-blox UBX nur fuer MON-VER (welches Modul)
// und, wenn eingeschaltet, CFG-GNSS (Galileo beim M8 einschalten – nur im RAM des Moduls, nach dem Ausschalten weg).
// Protokoll: docs/protokolle/gps_nmea_ubx.md.
//
// Ab Werk aus. Eigener Task nur, solange eingeschaltet (liest den UART, 4 KB Stapel). Liefert:
//   - Uhrzeit fuer das Panel, wenn es keine aus dem Internet hat (net_set_time_gps)
//   - Werte wie die Anschluesse eines Satelliten "GPS" (pt_ext.h): Geschwindigkeit, Hoehe, Fahrtrichtung, Satelliten,
//     GPS-Position (Standort im Zustandstext), Faehrt, Wegfahr-Alarm, Schalter "Wegfahr-Alarm scharf", Abstand
//   - Wegfahr-Alarm: scharf geschaltet merkt er sich den Standort; ist das Fahrzeug 10 s lang weiter als der Radius weg,
//     gibt es Meldung, Ton und (falls eingerichtet) eine Nachricht aufs Handy (notify.h).
// Quelle (ab 0.2.48, Beta): statt eines Moduls am Kabel kann die Position vom Meshtastic-Geraet kommen (meshtastic.h,
// GPS im Meshtastic-Geraet). Dann kein Task und kein UART: gps_loop() uebernimmt die Position jede Sekunde.
// Quelle Handy (ab 0.2.50, Beta): die App S.O.C. Live schickt auf Knopfdruck „GPS erneuern“ (und beim Oeffnen) den
// Standort des Handys (POST /api/gps {"phone":{…}}). Gilt 24 h als aktuell, kein Faehrt, KEIN Wegfahr-Alarm (das Handy
// ist ja meist nicht im Fahrzeug).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string>

#ifndef WITH_GPS
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_GPS 0
#else
#define WITH_GPS 1
#endif
#endif

#define GPS_SAT_ID "GPS"

#define GPS_SRC_UART 0   // GPS-Modul am Kabel
#define GPS_SRC_MESH 1   // GPS im Meshtastic-Geraet
#define GPS_SRC_PHONE 2  // Standort vom Handy (App S.O.C. Live)

struct GpsCfg {
  bool on = false;
  uint8_t src = GPS_SRC_UART;
  int8_t uart = 1;
  int8_t rx = -1, tx = -1;     // RX = TX-Ausgang des Moduls; TX (Panel -> Modul) nur fuer Modulkennung/Galileo, -1 = keiner
  uint32_t baud = 0;           // 0 = automatisch (9600, 38400, 115200, 57600, 4800)
  bool galileo = false;        // u-blox M8: Galileo zusaetzlich einschalten
  uint16_t radius = 50;        // Wegfahr-Alarm: Radius in m (10 … 5000)
  bool push = true;            // Wegfahr-Alarm: Nachricht aufs Handy
};

struct GpsInfo {
  bool running = false;        // Task laeuft
  bool data = false;           // gueltige NMEA-Zeilen kommen
  bool fix = false;            // aktuelle Position
  double lat = NAN, lon = NAN;
  float alt = NAN, kmh = NAN, course = NAN, hdop = NAN;
  int used = -1, view = -1;    // Satelliten benutzt / sichtbar
  std::string systems;         // "GPS + GLONASS"
  std::string module;          // "u-blox 6 (NEO-6M)" – nur mit TX-Leitung, sonst ""
  uint32_t baud = 0;           // erkannte Geschwindigkeit
  int32_t age_s = -1;          // Zeit seit der letzten Uebernahme (Meshtastic/Handy: jede Sekunde neu, also ~0)
  int32_t src_age_s = -1;      // echtes Alter der Position an der Quelle (Modul wie age_s, Meshtastic: seit dem Paket,
                               // Handy: seit dem Eingang); -1 = keine
  bool moving = false;
  bool armed = false;
  double alat = NAN, alon = NAN;   // Abstellort
  float dist = NAN;            // Abstand zum Abstellort (m)
  bool alarm = false;
  bool time_set = false;       // Uhrzeit des Panels kam vom GPS
  std::string status;
  uint32_t lines = 0, bad = 0; // gueltige / verworfene Zeilen
};

#if WITH_GPS
void gps_begin();
void gps_loop();                              // Hauptschleife: Wegfahr-Alarm (Meldung, Ton, Handy)
GpsCfg gps_cfg();
std::string gps_set(const GpsCfg &c);         // pruefen, speichern, anwenden; Fehlertext oder ""
GpsInfo gps_info();
std::string gps_arm(bool on);                 // Wegfahr-Alarm scharf/aus; Fehlertext oder ""
// Code zum Ausschalten am Panel (Ziffernblock, 4-8 Ziffern). Gespeichert nur als SHA-256 mit Zufalls-Salz.
// Webinterface/App/Regeln brauchen ihn nicht (Panel-Passwort bzw. vom Besitzer eingerichtet).
bool gps_pin_set();                           // ist ein Code eingerichtet?
std::string gps_set_pin(const std::string &pin);   // "" = Code entfernen; Fehlertext oder ""
bool gps_disarm_pin(const std::string &pin, std::string *err);   // Code pruefen und ausschalten (Sperre nach 5 Fehlern)
// Standort vom Handy (App): ist GPS aus, wird es mit Quelle Handy eingeschaltet; bei Quelle Modul/Meshtastic abgelehnt.
// alt/acc NAN = unbekannt, epoch 0 = keine Uhrzeit. Fehlertext oder ""
std::string gps_phone(double lat, double lon, float alt, float acc, uint32_t epoch);
bool gps_uses(int uart, int rx, int tx);      // fuer andere Kabel-Module: belegt GPS diese Schnittstelle/Pins?
int gps_uart_count();
void gps_debug();                             // serieller Befehl "gps"
#else
inline void gps_begin() {}
inline void gps_loop() {}
inline GpsCfg gps_cfg() { return GpsCfg(); }
inline std::string gps_set(const GpsCfg &) { return "GPS ist in dieser Firmware nicht enthalten"; }
inline GpsInfo gps_info() { return GpsInfo(); }
inline std::string gps_arm(bool) { return "GPS ist in dieser Firmware nicht enthalten"; }
inline bool gps_pin_set() { return false; }
inline std::string gps_set_pin(const std::string &) { return "GPS ist in dieser Firmware nicht enthalten"; }
inline bool gps_disarm_pin(const std::string &, std::string *) { return false; }
inline std::string gps_phone(double, double, float, float, uint32_t) { return "GPS ist in dieser Firmware nicht enthalten"; }
inline bool gps_uses(int, int, int) { return false; }
inline int gps_uart_count() { return 0; }
inline void gps_debug() {}
#endif
