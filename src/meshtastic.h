// Meshtastic-Funkgeraet am Panel (LoRa-Mesh, z. B. Heltec V3, LilyGO T-Beam, RAK WisBlock, Station G2). BETA, an keinem
// Geraet getestet. Eigene Umsetzung der Client-Schnittstelle (Protobuf ueber Seriell bzw. TCP, Rahmen 0x94 0xC3 + Laenge),
// keine Bibliothek – Protokollwissen aus der oeffentlichen Meshtastic-Doku/den .proto-Dateien. docs/protokolle/meshtastic.md.
//
// Wozu: Regeln schicken Textnachrichten ins Mesh – an ein bestimmtes Geraet (z. B. das eigene Handgeraet/Handy mit
// Meshtastic-App) oder an alle in einem Kanal. Ohne Internet und ohne Mobilfunk, Reichweite je nach Gelaende km-weit.
// Anschluss: UART (auch SC16IS752-UART 10–19) an die serielle Schnittstelle des Meshtastic-Geraets (Serial-Modul,
// Modus PROTO) oder per WLAN/TCP (Port 4403, nur Geraete mit WLAN).
//
// Ab Werk aus. Eigener Task nur, solange eingeschaltet (4 KB Stapel): liest die Antworten (Geraeteliste, eigene
// Kennung, empfangene Textnachrichten) und sendet die Warteschlange. Schutz gegen Dauerfeuer: gleiche Nachricht an dasselbe
// Ziel hoechstens 1x je Minute, hoechstens 30 Nachrichten je Stunde, Abstand 3 s (Funkzeit im LoRa-Band ist knapp).
#pragma once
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
};

struct MeshNode {
  uint32_t num = 0;
  std::string lname, sname;    // langer/kurzer Name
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
#endif
