// Mobilfunk-Modem am Panel (LTE/4G, z. B. SIMCom A7670E/A7608/SIM7600, Quectel EC25/EG25/BG96, SIM7070 LTE-M/NB-IoT)
// als Internetzugang. BETA, an keinem Modem getestet. Nutzt die PPP-Bibliothek des Arduino-Frameworks (esp_modem,
// Apache-2.0): AT-Befehle, dann PPP ueber die serielle Schnittstelle (CMUX, damit Signalstaerke/Netz weiter abfragbar sind).
// 5G-Module haengen meist per USB am Rechner – per UART gehen nur Module mit UART-Anschluss, die Geschwindigkeit
// begrenzt dann die serielle Schnittstelle (einige Mbit/s). Protokoll/Ablauf: docs/protokolle/modem_ppp.md.
//
// Ab Werk aus. Eigener Task nur, solange eingeschaltet (Einschalten, Anmelden, Verbindung halten, Werte alle 60 s).
// Vorrang einstellbar: Ersatz (nur ohne Camp-WLAN) oder immer ueber das Modem. Datenvolumen beachten (Tailscale,
// MQTT ins Internet, Updates laufen dann ueber Mobilfunk).
#pragma once
#include <stdint.h>
#include <string>

#if !defined(PANEL_SATELLITE) || !PANEL_SATELLITE
#include "app_config.h"
#endif

// Nur wenn das Framework PPP und esp_modem mitbringt (Arduino-ESP32 3.x fuer S3/P4: ja)
#include "sdkconfig.h"
#ifndef WITH_MODEM
#if PANEL_SATELLITE || SOC_VICTRON_EDITION || BOARD_CROWPANEL146 || BOARD_FN28
#define WITH_MODEM 0
#elif defined(__has_include)
#if __has_include("esp_modem_c_api_types.h") && CONFIG_LWIP_PPP_SUPPORT
#define WITH_MODEM 1
#else
#define WITH_MODEM 0
#endif
#else
#define WITH_MODEM 0
#endif
#endif

struct ModemCfg {
  bool on = false;
  uint8_t model = 0;           // 0 SIMCom (A76xx, SIM7600), 1 Quectel (EC2x, EG25, BG9x), 2 SIM7070/7080/7000, 3 allgemein
  int8_t uart = 2;
  int8_t rx = -1, tx = -1;     // RX = TX-Ausgang des Modems
  int8_t rts = -1, cts = -1;   // Flusssteuerung (beide gesetzt = an)
  int8_t rst = -1;             // Reset-Pin (aktiv low), -1 = keiner
  int8_t pwr = -1;             // Einschalt-Pin (PWRKEY), -1 = keiner
  bool pwr_hi = true;          // Einschalt-Pin: High = druecken (ueber Transistor, z. B. LilyGO T-A7670)
  uint32_t baud = 115200;
  std::string apn = "internet";
  std::string pin;             // SIM-PIN – wird nie ausgegeben
  uint8_t prio = 0;            // 0 = Ersatz (nur ohne Camp-WLAN), 1 = immer ueber das Modem
};

struct ModemInfo {
  bool running = false;
  bool attached = false;       // im Mobilfunknetz angemeldet
  bool online = false;         // PPP steht, IP-Adresse da
  bool is_default = false;     // Internet laeuft gerade ueber das Modem
  int rssi = -999;             // dBm
  std::string op, name, ip, status;
  uint32_t up_s = 0;
};

#if WITH_MODEM
void modem_begin();
void modem_loop();                            // Hauptschleife: Weg ins Internet (WLAN/Modem) waehlen
ModemCfg modem_cfg();
std::string modem_set(const ModemCfg &c);     // pruefen, speichern, anwenden; Fehlertext oder ""
ModemInfo modem_info();
bool modem_online();
bool modem_uses(int uart, int rx, int tx);
void modem_debug();                           // serieller Befehl "modem"
#else
inline void modem_begin() {}
inline void modem_loop() {}
inline ModemCfg modem_cfg() { return ModemCfg(); }
inline std::string modem_set(const ModemCfg &) { return "Mobilfunk-Modem ist in dieser Firmware nicht enthalten"; }
inline ModemInfo modem_info() { return ModemInfo(); }
inline bool modem_online() { return false; }
inline bool modem_uses(int, int, int) { return false; }
inline void modem_debug() {}
#endif
