// NMEA 2000 (Boote) am CAN-Bus. BETA, an keinem Boot getestet. Nur in der eigenen Firmware crowpanel-p4-n2k
// (p4-sock32/platformio.ini, custom_n2k = 1) – in allen anderen Builds aus (WITH_N2K 0).
//
// Laeuft ueber can.h (250 kbit/s, Pins dort frei einstellbar). Ab Werk aus. Das Panel hoert nur mit (sendet nichts,
// meldet sich nicht am Bus an). Mehrteilige Nachrichten (Fast-Packet) und das Auslesen der Werte uebernimmt die
// NMEA2000-Bibliothek von Timo Lappalainen (MIT, https://github.com/ttlappalainen/NMEA2000). Werte erscheinen wie die
// Anschluesse eines Satelliten "NMEA 2000" (pt_ext.h): Tanks, Batterien, Motoren, Tiefe, Fahrt, Wind, Temperaturen,
// Luftfeuchte, Luftdruck, Position, Schalterbaenke (nur Anzeige).
// Dazu (seit 0.2.35): Ankeralarm (Position aus 129025/129029, Kreis um den gesetzten Anker, Alarmton, Handy-Nachricht,
// Punkte "Ankeralarm" und "Abstand zum Anker" fuer Regeln/Home Assistant) und die Seite "Bootsinstrumente".
//
// Nicht als "NMEA 2000 zertifiziert" bezeichnen – der Standard ist nicht frei, das Panel ist nicht zertifiziert.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "can.h"
#include "sat_proto.h"

#ifndef WITH_N2K
#define WITH_N2K 0
#endif
#if WITH_N2K && !WITH_CAN
#error "WITH_N2K braucht WITH_CAN"
#endif

#define N2K_SAT_ID "NMEA 2000"

// Panel-Wert ins NMEA 2000 senden (z. B. Tank vom Bluetooth-Sensor, Batterie vom SmartShunt -> Kartenplotter)
struct N2kOut {
  std::string key;      // Geraet im Panel (Schluessel wie in der Geraeteliste); nie ein Wert vom NMEA 2000 selbst
  uint8_t what = 0;     // 0 Tank (127505), 1 Batterie (127508/127506), 2 Temperatur (130312/130316), 3 Luftfeuchte (130313)
  uint8_t type = 0;     // Tank: Fluessigkeit 0..6; Temperatur: Quelle 0..15; Luftfeuchte: 0 innen, 1 aussen
  uint8_t inst = 0;     // Instanz (Tank/Temperatur 0..15, Batterie 0..252)
};
#define N2K_OUT_MAX 12

struct N2kCfg {
  bool on = false;      // Werte mitlesen (ab Werk aus)
  int anc_r = 30;       // Ankeralarm: Radius in m (10..500)
  // Senden: Panel meldet sich als Geraet am Bus an (Address Claim) und sendet die Werte aus out alle 2,5 s.
  // Ab Werk aus; wirkt erst nach einem Neustart (die Bibliothek legt den Modus beim Start fest).
  bool tx = false;
  std::vector<N2kOut> out;
  // Weitergabe ins WLAN (Navigations-Apps): NMEA 0183 per TCP (Port 10110) und UDP-Rundruf (Port 10110),
  // Signal K (WebSocket ws://<Panel>:3000/signalk/v1/stream). Ab Werk aus.
  bool n0183 = false;
  bool sk = false;
};

// Navigation und Ankeralarm fuer die Bootsseite (ui_boatpage.cpp), die Weboberflaeche und die Weitergabe ins WLAN.
// NAN = kein (frischer) Wert. Winkel in Grad; Wind- und Ruderwinkel −180..180 (+ Steuerbord).
struct N2kNav {
  float depth = NAN;                  // m
  float stw = NAN, sog = NAN;         // kn
  float cog = NAN, hdg = NAN;         // 0..360
  float rudder = NAN;
  float aws = NAN, awa = NAN;         // scheinbarer Wind
  float tws = NAN, twa = NAN, twd = NAN;   // wahrer Wind (Winkel zum Bug bzw. Richtung)
  float wtemp = NAN, baro = NAN;      // Wassertemperatur °C, Luftdruck hPa
  double lat = NAN, lon = NAN;        // Position (Grad)
  uint16_t days = 0;                  // UTC-Datum (Tage seit 1970), 0 = keins
  double secs = NAN;                  // UTC-Zeit (s seit Mitternacht)
  // Ankeralarm
  bool anc = false;                   // Anker gesetzt
  double anc_lat = NAN, anc_lon = NAN;
  int anc_r = 30;                     // Radius m
  float anc_dist = NAN, anc_brg = NAN;   // Abstand Boot–Anker (m), Peilung Boot -> Anker (Grad)
  uint8_t anc_alarm = 0;              // 0 ruhig, 1 ausserhalb des Kreises, 2 keine Position
  bool anc_quiet = false;             // Alarmton abgestellt (Alarm besteht weiter)
};

struct N2kSeen {        // Diagnose: am Bus gesehene Nachrichten
  uint32_t pgn = 0;
  uint8_t src = 0;
  uint32_t n = 0;
  bool used = false;    // vom Panel ausgewertet
};

#if WITH_N2K
void n2k_begin();
void n2k_loop();                  // Hauptschleife: Ankeralarm (einmal je Sekunde)
N2kCfg n2k_cfg();
void n2k_set_cfg(const N2kCfg &c);
int n2k_count();                  // erkannte Werte
std::vector<N2kSeen> n2k_seen();  // bis zu 48 PGN/Quelle-Paare, solange NMEA 2000 an ist
N2kNav n2k_nav();
// Ankeralarm: an der jetzigen Position setzen (false + err ohne Position), lichten, Ton abstellen, Radius (m)
bool n2k_anchor_set(std::string *err);
void n2k_anchor_clear();
void n2k_anchor_quiet();
void n2k_anchor_radius(int m);
// Senden: Zustand fuer die Weboberflaeche
struct N2kTxState {
  bool node = false;        // Panel laeuft als Geraet am Bus (Modus beim Start)
  bool restart = false;     // Einstellung "Senden" weicht vom laufenden Modus ab -> Neustart noetig
  uint8_t sa = 0;           // eigene Adresse am Bus
  uint32_t sent = 0, failed = 0;
};
N2kTxState n2k_tx_state();
std::vector<SatPoint> n2k_point_list();   // aktuelle Werte (fuer Signal K)
// Weitergabe ins WLAN (n2k_net.cpp): Zustand fuer die Weboberflaeche
struct N2kNetState {
  int tcp_clients = 0, sk_clients = 0;
};
N2kNetState n2k_net_state();
void n2k_net_apply(const N2kCfg &c);      // Dienste starten/stoppen
void n2k_net_tick(const N2kNav &n);       // einmal je Sekunde aus n2k_loop
#else
static inline void n2k_begin() {}
static inline void n2k_loop() {}
static inline N2kCfg n2k_cfg() { return N2kCfg(); }
static inline void n2k_set_cfg(const N2kCfg &) {}
static inline int n2k_count() { return 0; }
static inline std::vector<N2kSeen> n2k_seen() { return {}; }
static inline N2kNav n2k_nav() { return N2kNav(); }
#endif
