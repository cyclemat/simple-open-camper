// Truma iNet X ueber CAN (statt Bluetooth): das Panel spricht den iNet-X-Bus direkt und braucht keine Bluetooth-
// Verbindung zur iNet Box mehr. Der obere Teil (iNet-X-IPC + CBOR, Datenmodell) ist derselbe wie beim Bluetooth-Weg
// (truma_inetx.cpp); hier liegt nur der CAN-Transport darunter: J1939-Mehrpaket (PROPA1, PGN 0xEF00) ueber TP.CM/TP.DT
// (RTS/CTS und BAM) wird zu einem vollstaendigen IPC-Rahmen zusammengesetzt. Protokollwissen aus eigener Auswertung,
// eigene Umsetzung.
//
// Schalter: -DWITH_TRUMA_INETX_CAN=1 (wird immer mitgebaut). Braucht WITH_CAN und einen CAN-Transceiver
// (SN65HVD230/TJA1051) an frei waehlbaren GPIOs. Mithoeren/Lesen ist harmlos und laeuft, sobald der CAN-Bus an ist;
// Bedienen und die Batterie-Nachbildung SENDEN nur, wenn in der Weboberflaeche "Senden erlaubt" gesetzt ist (ab Werk
// aus).
//
// Drei Betriebsarten (NVS "inetxcan" "mode"):
//   0 LISTEN  – nur mithoeren (listen-only, 0 Byte auf den Bus). Bitrate/Broker/Geraete erkennen, protokollieren.
//               Harmlos, braucht kein "Senden erlaubt". Ab Werk.
//   1 CLIENT  – vollwertiger Teilnehmer NEBEN der echten iNet-Box (die Box bleibt Broker/Master): anmelden,
//               abonnieren, Werte lesen, bedienen. Kann sich dabei als Geraet (Bedienteil) ausgeben. Sendet nur
//               mit "Senden erlaubt"; ohne das verhaelt es sich wie LISTEN.
//   2 MASTER  – das Panel ist SELBST Message-Broker + Bedienteil und bildet bei Bedarf Geraete nach, sodass KEINE
//               iNet-Box / kein iNet-X-Display noetig ist. Sendet nur mit "Senden erlaubt".
// Das eigentliche Geraet-Emulieren (CLIENT) und die Broker-Nachbildung (MASTER) werden erst nach einem echten
// Mitschnitt scharf (Discovery-Antwort, Broker-Heartbeat, Bitrate) – bis dahin ist MASTER als Geruest angelegt und
// verhaelt sich passiv (siehe .cpp). Panelartig (Geraete-Sicherungen bleiben aktiv) -> normale Rueckfrage, kein
// sicherheitskritisches Umgehen; das Truma-Entriegeln bleibt bewusst draussen.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_TRUMA_INETX_CAN
#define WITH_TRUMA_INETX_CAN 0
#endif

static inline bool inetx_can_enabled() { return WITH_TRUMA_INETX_CAN; }

#define INETX_CAN_NVS "inetxcan"

// Betriebsart (siehe oben). Reihenfolge = NVS-Wert, nicht aendern.
enum InetxCanMode : uint8_t {
  INETX_CAN_LISTEN = 0,   // nur mithoeren (passiv)
  INETX_CAN_CLIENT = 1,   // Teilnehmer neben der iNet-Box, kann ein Geraet emulieren
  INETX_CAN_MASTER = 2,   // Panel als Broker + Bedienteil, bildet Geraete nach (keine iNet-Box noetig)
};

// Kurzer Name der Betriebsart (Diagnose/Weboberflaeche).
static inline const char *inetx_can_mode_name(uint8_t m) {
  switch (m) {
    case INETX_CAN_CLIENT: return "Teilnehmer";
    case INETX_CAN_MASTER: return "Master";
    default:               return "mithoeren";
  }
}

// Einstellung (NVS "inetxcan"). Pins und Bitrate des Busses stehen in der allgemeinen CAN-Einstellung (can.h);
// hier nur, was iNet-X-ueber-CAN betrifft.
struct InetxCanConfig {
  bool on = false;          // Modul an (ab Werk aus): haengt sich an den CAN-Bus
  uint8_t mode = INETX_CAN_LISTEN;  // Betriebsart (LISTEN/CLIENT/MASTER), ab Werk LISTEN
  bool tx_allowed = false;  // Senden erlaubt (Bedienen + Batterie-Nachbildung) – ab Werk aus; ohne dies kein Senden
  bool auto_bitrate = true; // Bitrate selbst erkennen (listen-only 500/250/1000/125 kbit/s durchprobieren)
  uint8_t sa = 234;         // eigene J1939-Adresse (Adressanspruch); 234 = Adresse des Truma-Diagnosegeraets
  uint64_t name = 0;        // eigene J1939-NAME-Kennung; 0 = automatisch (frei adressierbar + Kennung aus der MAC)
};

// Ein am Bus gesehener Parameter (fuer die Diagnose – zeigt u.a. die echten RVcore-Schalternamen).
struct InetxCanParam {
  uint16_t src = 0;         // Quelladresse (Geraet)
  std::string tn, pn;       // Thema, Parameter
  double value = 0;         // Zahlenwert (bei Schaltern: 0/1 aus dem inneren "v")
  bool is_switch = false;   // Wert war ein Schalter-Objekt {v,c}
};

// Was das Modul gerade sieht – fuer die Weboberflaeche/Diagnose.
struct InetxCanStatus {
  bool available = false;   // Firmware mit WITH_TRUMA_INETX_CAN und WITH_CAN
  bool on = false;
  uint8_t mode = INETX_CAN_LISTEN;   // aktive Betriebsart
  bool can_running = false; // der CAN-Bus laeuft (sonst: erst unter Einstellungen > CAN-Bus einschalten)
  bool tx_allowed = false;
  bool registered = false;  // beim Broker angemeldet (nur mit "Senden erlaubt")
  uint16_t my_addr = 0;     // vom Broker zugewiesene Adresse
  uint8_t sa = 0;           // eigene J1939-Adresse (nach Adressanspruch)
  bool sa_ok = false;       // Adressanspruch ohne Einspruch
  uint16_t pv_maj = 0, pv_min = 0;   // ausgehandelte Protokollversion (65535 = noch nicht)
  bool incompatible = false;         // Broker-Version passt nicht (Hauptversion > 5)
  uint32_t bitrate = 0;     // erkannte/eingestellte Bitrate (0 = noch keine Rahmen)
  bool broker_seen = false; // Broker-Lebenszeichen (DM1, SA 68) gesehen
  bool broker_alive = false;// Broker-Lebenszeichen in den letzten 3 s
  bool broker_missing = false;       // andere senden Lebenszeichen, der Broker nicht (-> ohne iNet-Box: Master noetig)
  std::vector<uint8_t> hb_peers;     // J1939-Adressen, die Lebenszeichen senden
  std::vector<std::string> events;   // letzte Ereignisse (Anmeldung, Ablehnung, Fehler …), neueste zuletzt
  uint32_t last_rx_ms = 0;  // letzter IPC-Rahmen (millis), 0 = noch keiner
  uint32_t ipc_frames = 0;  // zusammengesetzte IPC-Rahmen seit Start
  std::vector<uint16_t> devices;         // gesehene IPC-Quelladressen (Geraete am Bus)
  std::vector<InetxCanParam> params;     // gesehene Parameter (gekappt)
  std::string state;        // "aus", "mithören", "angemeldet 0x0102", ...
};

void inetx_can_begin();                       // liest die Einstellung, haengt sich bei "on" an den CAN-Bus
InetxCanConfig inetx_can_config();
void inetx_can_set_config(const InetxCanConfig &c);   // speichert (NVS) und haengt sich an/ab
InetxCanStatus inetx_can_status();

// Einen Parameter schreiben (nur Betriebsart CLIENT, "Senden erlaubt" + angemeldet). Wie das Original-Tool:
// MSG_BROKER Typ 1 {tn, pn, v} direkt an die UniqueId des Geraets, dem der Parameter gehoert. dest 0 = automatisch
// (Besitzer aus der Parameter-Suche); sonst fest vorgegebene UniqueId.
// val_is_bool: Wert als CBOR-Bool senden (fuer Schalter), sonst als Ganzzahl.
bool inetx_can_write(const std::string &tn, const std::string &pn, int32_t val, bool val_is_bool,
                     uint16_t dest, std::string *err);
