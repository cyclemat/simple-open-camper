// Truma iNet X ueber CAN (statt Bluetooth): das Panel spricht den iNet-X-Bus direkt und braucht keine Bluetooth-
// Verbindung zur iNet Box mehr. Der obere Teil (iNet-X-IPC + CBOR, Datenmodell) ist derselbe wie beim Bluetooth-Weg
// (truma_inetx.cpp); hier liegt nur der CAN-Transport darunter: J1939-Mehrpaket (PROPA1, PGN 0xEF00) ueber TP.CM/TP.DT
// (RTS/CTS und BAM) wird zu einem vollstaendigen IPC-Rahmen zusammengesetzt. Protokollwissen aus eigener Auswertung,
// eigene Umsetzung.
//
// Schalter: -DWITH_TRUMA_INETX_CAN=1 (wird immer mitgebaut). Braucht WITH_CAN und einen CAN-Transceiver
// (SN65HVD230/TJA1051) an frei waehlbaren GPIOs. Mithoeren/Lesen ist harmlos und laeuft, sobald der CAN-Bus an ist;
// Bedienen und die Batterie-Nachbildung SENDEN nur, wenn in der Weboberflaeche "Senden erlaubt" gesetzt ist (ab Werk
// aus). Phase 1 (dieser Stand): nur mithoeren, Broker/Geraete erkennen und protokollieren – noch keine Werte ins
// Datenmodell, kein Senden.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_TRUMA_INETX_CAN
#define WITH_TRUMA_INETX_CAN 0
#endif

static inline bool inetx_can_enabled() { return WITH_TRUMA_INETX_CAN; }

#define INETX_CAN_NVS "inetxcan"

// Einstellung (NVS "inetxcan"). Pins und Bitrate des Busses stehen in der allgemeinen CAN-Einstellung (can.h);
// hier nur, was iNet-X-ueber-CAN betrifft.
struct InetxCanConfig {
  bool on = false;          // Modul an (ab Werk aus): haengt sich an den CAN-Bus und hoert mit
  bool tx_allowed = false;  // Senden erlaubt (Bedienen + Batterie-Nachbildung) – ab Werk aus
  bool auto_bitrate = true; // Bitrate selbst erkennen (listen-only 125/250/500 kbit/s durchprobieren)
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
  bool can_running = false; // der CAN-Bus laeuft (sonst: erst unter Einstellungen > CAN-Bus einschalten)
  bool tx_allowed = false;
  bool registered = false;  // beim Broker angemeldet (nur mit "Senden erlaubt")
  uint16_t my_addr = 0;     // vom Broker zugewiesene Adresse
  uint32_t bitrate = 0;     // erkannte/eingestellte Bitrate (0 = noch keine Rahmen)
  bool broker_seen = false; // Broker-Lebenszeichen (DM1, SA 68) gesehen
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

// Test: einen Parameter schreiben (nur mit "Senden erlaubt" + angemeldet). dest 0 = Broker.
// val_is_bool: Wert als CBOR-Bool senden (fuer Schalter), sonst als Ganzzahl.
bool inetx_can_write(const std::string &tn, const std::string &pn, int32_t val, bool val_is_bool,
                     uint16_t dest, std::string *err);
