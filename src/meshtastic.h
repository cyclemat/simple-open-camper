// Meshtastic-Funkgeraet am Panel (LoRa-Mesh, z. B. Heltec V3, LilyGO T-Beam, RAK WisBlock, Station G2). BETA, an keinem
// Geraet getestet. Eigene Umsetzung der Client-Schnittstelle (Protobuf ueber Seriell bzw. TCP, Rahmen 0x94 0xC3 + Laenge),
// keine Bibliothek – Protokollwissen aus der oeffentlichen Meshtastic-Doku/den .proto-Dateien. docs/protokolle/meshtastic.md.
//
// Wozu: Regeln schicken Textnachrichten ins Mesh – an ein bestimmtes Geraet (z. B. das eigene Handgeraet/Handy mit
// Meshtastic-App) oder an alle in einem Kanal. Ohne Internet und ohne Mobilfunk, Reichweite je nach Gelaende km-weit.
// Anschluss: UART (auch SC16IS752-UART 10–19) an die serielle Schnittstelle des Meshtastic-Geraets (Serial-Modul,
// Modus PROTO) oder per WLAN/TCP (Port 4403, nur Geraete mit WLAN).
//
// Positionen (ab 0.2.48, Beta): Das Geraet meldet die Position jedes Knotens (Geraeteliste beim Verbinden und
// Positionsmeldungen POSITION_APP). Die eigene Position kann der GPS-Teil als Quelle nutzen (gps.h, Quelle
// "Meshtastic"), bis zu 8 andere Knoten lassen sich verfolgen: Abstand + Richtung als Werte "Meshtastic" (pt_ext.h).
//
// Ab Werk aus. Eigener Task nur, solange eingeschaltet (4 KB Stapel): liest die Antworten (Geraeteliste, eigene
// Kennung, empfangene Textnachrichten) und sendet die Warteschlange. Schutz gegen Dauerfeuer: gleiche Nachricht an dasselbe
// Ziel hoechstens 1x je Minute, hoechstens 30 Nachrichten je Stunde, Abstand 3 s (Funkzeit im LoRa-Band ist knapp).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_MESHTASTIC
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_MESHTASTIC 0
#else
#define WITH_MESHTASTIC 1
#endif
#endif

struct MeshCfg {
  bool on = false;
  uint8_t via = 0;             // 0 = UART, 1 = WLAN (TCP)
  int8_t uart = 1;
  int8_t rx = -1, tx = -1;     // RX = TX-Ausgang des Meshtastic-Geraets, TX = dessen RX
  uint32_t baud = 115200;
  std::string host;            // WLAN: Adresse des Meshtastic-Geraets
  uint16_t port = 4403;
  uint8_t ch = 0;              // Kanal (0 = Hauptkanal) fuer Nachrichten an alle
  std::string to;              // Standard-Ziel der Regel-Aktion: "" = alle im Kanal, "!a1b2c3d4" oder Name
  std::vector<std::string> track;   // verfolgte Knoten (Name oder !id), max. MESH_TRACK_MAX
};

#define MESH_TRACK_MAX 8
#define MESH_SAT_ID "Meshtastic"

struct MeshPos {               // Position eines Knotens
  double lat = NAN, lon = NAN;
  float alt = NAN, kmh = NAN, course = NAN;
  int sats = -1;
  uint32_t time = 0;           // Zeitpunkt laut Geraet (Unix), 0 = unbekannt
  uint32_t ms = 0;             // millis() beim Empfang, 0 = noch keine Position
};

struct MeshNode {
  uint32_t num = 0;
  std::string lname, sname;    // langer/kurzer Name
  MeshPos pos;
};

struct MeshInfo {
  bool running = false;        // Task laeuft
  bool connected = false;      // Geraet antwortet (Konfiguration empfangen)
  uint32_t my_num = 0;
  std::string my_name;
  std::vector<MeshNode> nodes; // aus der Geraeteliste des Meshtastic-Geraets
  uint32_t sent = 0, dropped = 0;
  std::string last_sent, last_err;
  std::string last_rx, last_rx_from;   // zuletzt empfangene Textnachricht
  int32_t last_rx_age = -1;            // s
  std::string status;
};

#if WITH_MESHTASTIC
void mesh_begin();
MeshCfg mesh_cfg();
std::string mesh_set(const MeshCfg &c);       // pruefen, speichern, anwenden; Fehlertext oder ""
MeshInfo mesh_info();
// Nachricht in die Warteschlange; to: "" = Standard-Ziel, "*" = alle im Kanal, "!a1b2c3d4", Zahl oder Geraetename;
// ch < 0 = eingestellter Kanal. false + err, wenn nicht moeglich (aus, Sperre, Ziel unbekannt).
bool mesh_send(const std::string &text, const std::string &to, int ch, std::string *err);
bool mesh_uses(int uart, int rx, int tx);     // fuer andere Kabel-Module
void mesh_debug();                            // serieller Befehl "mesh"
bool mesh_own_pos(MeshPos &p);                // eigene Position des Meshtastic-Geraets (false = keine)
void mesh_want_pos(bool on);                  // GPS-Quelle "Meshtastic": eigene Position regelmaessig anfragen (lokal, keine Funkzeit)
#else
inline void mesh_begin() {}
inline MeshCfg mesh_cfg() { return MeshCfg(); }
inline std::string mesh_set(const MeshCfg &) { return "Meshtastic ist in dieser Firmware nicht enthalten"; }
inline MeshInfo mesh_info() { return MeshInfo(); }
inline bool mesh_send(const std::string &, const std::string &, int, std::string *err) {
  if (err) *err = "Meshtastic ist in dieser Firmware nicht enthalten";
  return false;
}
inline bool mesh_uses(int, int, int) { return false; }
inline void mesh_debug() {}
inline bool mesh_own_pos(MeshPos &) { return false; }
inline void mesh_want_pos(bool) {}
#endif
