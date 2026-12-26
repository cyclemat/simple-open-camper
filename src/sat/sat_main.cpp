// Satellit: eigener ESP32, liest Truma LevelControl, Mopeka und Victron per Bluetooth und schickt die Werte
// per MQTT, UDP und/oder Bluetooth-Werbepaketen an das Panel (siehe sat_proto.h).
// Einrichten: Ohne WLAN-Zugang spannt der Satellit das WLAN "SOC-<id>" auf (Standardpasswort "panelsat", beim
// ersten Oeffnen muss ein eigenes vergeben werden), die Einstellungsseite oeffnet sich von selbst (http://4.3.2.1/).
// Notfall: 3x schnell aus/ein = Einrichtungs-WLAN sofort, 5x = WLAN und Passwort zuruecksetzen (devsetup.h).
// Einrichten vom Panel aus: BOOT 3 s halten (oder 3x schnell aus/ein) -> das Panel uebertraegt WLAN und Passwort
// per Bluetooth (sat_pair.h).
#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include "sat_config.h"
#include "../devsetup.h"
#include "../hymer.h"
#include "sat_io.h"
#include "sat_send.h"
#include "sat_web.h"
#include "sat_display.h"
#include "sat_oled.h"
#include "sat_sens.h"
#include "sat_shunt.h"
#ifndef SAT_BLE_SENS
#define SAT_BLE_SENS 1   // 0 = keine Bluetooth-Sensoren (Truma, Mopeka, Victron, Hymer); Bluetooth nur zum Einrichten
#endif
#include "sat_pair.h"
#include "rd_client.h"
#include "../truma.h"
#include "../mopeka.h"
#include "../victron.h"
#include "../bms.h"
#include "../lin_heat.h"
#include "sat_ir.h"
#include "sat_trumac.h"
#include "../dbglog.h"
#include "../can.h"
#include "../vehcan.h"
#include "../swiftcan.h"

static const uint32_t AP_AFTER_MS = 30000;    // so lange ohne WLAN: Einrichtungs-WLAN dazuschalten
static const uint32_t AP_OFF_MS = 120000;     // so lange verbunden und niemand im Einrichtungs-WLAN: abschalten

static uint32_t s_lost_ms = 0, s_conn_ms = 0;
// Neu einwaehlen und Ausweich-WLAN (vom Panel beim Einrichten, Betriebsart Netzwerk – z. B. Router an Bord):
// Ohne Verbindung alle 15 s neu versuchen – auch bei offenem Einrichtungs-WLAN (vorher blieb der Satellit dort haengen,
// wenn das Netz kurz weg war oder das Panel-WLAN den Kanal wechselte). Mit Ausweich-WLAN nach 30 s das andere Netz,
// danach immer abwechselnd.
// Panel und Satellit sollen IMMER im selben WLAN sein – das Panel entscheidet: Es ruft alle 10 s ein Lebenszeichen
// ins eigene Netz (UDP). Hoert der Satellit es 60 s nicht, wechselt er ins andere Netz (ist das Panel aus: nach
// 6 Wechseln nur noch alle 5 min). Ohne UDP-Empfang (kein Lebenszeichen moeglich) entscheidet er selbst: am Ausweich-
// WLAN alle 10 min kurz nach dem Haupt-WLAN suchen, zweimal gut gesehen -> zurueck.
static const uint32_t RETRY_MS = 15000, SWITCH_MS = 30000, PRIO_CHECK_MS = 600000;
static const uint32_t FOLLOW_MS = 60000, FOLLOW_SLOW_MS = 300000;
static uint8_t s_follow_n = 0;   // Wechsel ohne Lebenszeichen hintereinander
static uint8_t s_net = 0;   // 0 Haupt-WLAN, 1 Ausweich-WLAN
static uint32_t s_try_ms = 0, s_net_ms = 0, s_prio_ms = 0;
static uint8_t s_prio_seen = 0;
static bool s_mdns = false;

static void ap_on() {
  if (WiFi.getMode() & WIFI_AP) return;
  String ssid = "SOC-" + g_sat.id;   // z. B. "SOC-Satellite-AABBCCDDEEFF"
  WiFi.mode(g_sat.wifi_ssid.isEmpty() ? WIFI_AP : WIFI_AP_STA);
  devsetup::ap_start(ssid);   // 4.3.2.1, Captive Portal, eigenes Passwort
}

static void ap_off() {
  if (!(WiFi.getMode() & WIFI_AP)) return;
  devsetup::ap_stop();
  WiFi.mode(WIFI_STA);
  log_i("Einrichtungs-WLAN aus");
}

static void sta_begin(uint8_t net) {
  s_net = (net && g_sat.wifi2_ssid.length()) ? 1 : 0;
  const String &ss = s_net ? g_sat.wifi2_ssid : g_sat.wifi_ssid;
  WiFi.disconnect(false, false);
  WiFi.begin(ss.c_str(), (s_net ? g_sat.wifi2_pass : g_sat.wifi_pass).c_str());
  s_try_ms = s_net_ms = millis();
  s_prio_seen = 0;
  if (g_sat.wifi2_ssid.length()) log_w("WLAN: versuche %s \"%s\"", s_net ? "Ausweich-WLAN" : "Haupt-WLAN", ss.c_str());
}

// Am Ausweich-WLAN: ab und zu (ohne zu blockieren) nach dem Haupt-WLAN suchen
static void prio_check(uint32_t now) {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  if (n >= 0) {
    bool seen = false;
    for (int i = 0; i < n; i++)
      if (WiFi.SSID(i) == g_sat.wifi_ssid && WiFi.RSSI(i) > -80) seen = true;
    WiFi.scanDelete();
    s_prio_seen = seen ? s_prio_seen + 1 : 0;
    if (s_prio_seen >= 2) {
      log_w("WLAN: Haupt-WLAN wieder da – wechsle zurueck");
      sta_begin(0);
    } else if (seen) {
      s_prio_ms = now - PRIO_CHECK_MS + 60000;   // in 1 min noch einmal bestaetigen
    }
    return;
  }
  if (now - s_prio_ms < PRIO_CHECK_MS) return;
  s_prio_ms = now;
  WiFi.scanNetworks(true, false, false, 120);
}

static void wifi_begin() {
  WiFi.persistent(false);
  WiFi.setHostname(g_sat.id.c_str());
  if (g_sat.wifi_ssid.isEmpty()) {
    ap_on();
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  sta_begin(0);
  s_lost_ms = millis();
  if (devsetup::force_ap()) ap_on();   // Mehrfach-Reset: Einrichtungs-WLAN sofort
}

static void wifi_loop() {
  if (g_sat.wifi_ssid.isEmpty()) return;
  uint32_t now = millis();
  if (WiFi.isConnected()) {
    if (!s_conn_ms) {
      s_conn_ms = now;
      s_prio_ms = now;
      log_i("WLAN verbunden: %s%s", WiFi.localIP().toString().c_str(), s_net ? " (Ausweich-WLAN)" : "");
      if (!s_mdns) s_mdns = MDNS.begin(g_sat.id.c_str());
      if (s_mdns) MDNS.addService("http", "tcp", 80);
    }
    s_lost_ms = 0;
    if (!devsetup::force_ap() && (WiFi.getMode() & WIFI_AP) && now - s_conn_ms > AP_OFF_MS && WiFi.softAPgetStationNum() == 0) ap_off();
    if (g_sat.wifi2_ssid.length() && !sat_pair_active()) {
      if (sat_send_udp_on()) {   // dem Panel folgen
        uint32_t hb = sat_send_panel_hb_ms();
        bool heard = hb && (int32_t)(hb - s_conn_ms) >= 0;   // auf dieser Verbindung gehoert
        if (heard) s_follow_n = 0;
        uint32_t since = heard ? hb : s_conn_ms;
        if (now - since > (s_follow_n < 6 ? FOLLOW_MS : FOLLOW_SLOW_MS)) {
          if (s_follow_n < 255) s_follow_n++;
          log_w("WLAN: Panel in diesem Netz nicht zu hoeren – wechsle ins andere");
          sta_begin(s_net ^ 1);
        }
      } else if (s_net == 1) {
        prio_check(now);
      }
    }
  } else {
    if (s_conn_ms) {   // gerade getrennt: ab jetzt zaehlen
      s_net_ms = s_try_ms = now;
      s_prio_ms = 0;
    }
    s_conn_ms = 0;
    if (!s_lost_ms) s_lost_ms = now;
    if (now - s_lost_ms > AP_AFTER_MS) ap_on();
    // beim Einrichten testet sat_pair.cpp selbst; ist jemand im Einrichtungs-WLAN, nicht dazwischenfunken (Kanalsuche)
    if (!sat_pair_active() && !((WiFi.getMode() & WIFI_AP) && WiFi.softAPgetStationNum() > 0)) {
      if (g_sat.wifi2_ssid.length() && now - s_net_ms > SWITCH_MS) {
        sta_begin(s_net ^ 1);
      } else if (now - s_try_ms > RETRY_MS) {
        s_try_ms = now;
        WiFi.begin((s_net ? g_sat.wifi2_ssid : g_sat.wifi_ssid).c_str(), (s_net ? g_sat.wifi2_pass : g_sat.wifi_pass).c_str());
      }
    }
  }
}

#if WITH_SWIFTCAN && !SAT_DISPLAY
// Serielle Befehle ueber USB (Diagnose nur auf Anfrage; Satelliten mit Display nutzen die Konsole fuer "lcd ...")
static void sat_serial() {
  static char line[64];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (n < sizeof(line) - 1) line[n++] = c;
      continue;
    }
    line[n] = 0;
    n = 0;
    if (!line[0]) continue;
    for (char *q = line; *q; q++) *q = (char)tolower((unsigned char)*q);
    if (!strncmp(line, "swift", 5) && (line[5] == 0 || line[5] == ' ')) swiftcan_cmd(line + 5);
    // Diagnose-Seite: Bus-Mitschnitt (nur CAN) und Kennzeile; boot/tasks/fs gibt es am Satelliten nicht
    else if (!strncmp(line, "mitschnitt", 10) && (line[10] == 0 || line[10] == ' ')) swiftcan_sniff_cmd(line + 10);
    else if (!strcmp(line, "info")) {
      Serial.printf("Simple Open Camper Satellit %s\n", SAT_FW_VERSION);
      swiftcan_cmd("");
    } else Serial.printf("Befehle: info | swift | swift mit [alle] [Sekunden] | swift stop | swift schalte <1-9> | mitschnitt can | mitschnitt stop\n");
  }
}
#endif

void setup() {
  Serial.begin(115200);
  delay(100);
  sat_fw_boot_check();  // Absturz-Schutz: dreimal abgestuerzt -> Kabel-Updater (sat_send.cpp)
  sat_config_load();
  if (devsetup::boot_check().factory) {   // 5x schnell neu gestartet: WLAN-Daten loeschen
    g_sat.wifi_ssid = "";
    g_sat.wifi_pass = "";
    g_sat.wifi2_ssid = "";
    g_sat.wifi2_pass = "";
    sat_config_save();
  }
  log_i("PanelSat %s (%s) startet", SAT_FW_VERSION, g_sat.id.c_str());
  // Debug-Log (ab Werk aus, Weboberflaeche: Fehlersuche): mit PSRAM 32 KB, sonst 8 KB; CYD mit Kartenslot: Dateien
#if DBGLOG_CYD_SD
  dbglog_begin(psramFound() ? 32 * 1024 : 8 * 1024, dbglog_cyd_sd);
#else
  dbglog_begin(psramFound() ? 32 * 1024 : 8 * 1024);
#endif
#if SAT_BLE_SENS
  victron_begin();
  mopeka_begin();
  hymer_begin();       // Hymer Connect (nur mit WITH_HYMER, sonst leer)
#if WITH_BMS
  bms_begin();         // Akkus, Power Stations, Dieselheizung, Kuehlbox … (Bluetooth-Ablauf in truma.cpp, ab Werk aus)
#endif
#endif
  // Bluetooth gleich starten, wenn der Satellit Werbepakete senden soll (sonst erst mit dem ersten Sensor)
  if (g_sat.modes & SAT_M_BLE) truma_ble_init();
  truma_begin();
  sat_io_begin();
  sat_ir_begin();       // IR-Sender (MaxxFan …) – ab Werk aus (kein Pin)
  sat_trumac_begin();   // Truma Trumatic C (Bedienteil-Ersatz) – ab Werk aus
#if WITH_CAN   // nicht in Sonderfirmwares ohne can.cpp (Zusatzdisplay rund, SmartShunt)
  can_begin();          // CAN-Bus (nur fuers Fahrzeug-CAN, nur mithoeren) – ohne Pins aus
  vehcan_begin();       // Fahrzeug-CAN (Tueren/Motor vom Basisfahrzeug, Werte ans Panel) – ab Werk aus, nie senden
  swiftcan_begin();     // Swift/Sterling-CAN (Werte ans Panel, Lichter schalten nur wenn erlaubt) – ab Werk aus
#endif
  lin_begin();          // Heizung am LIN-Bus (Truma CP Plus/Combi, Alde) – nur mit WITH_LIN, ab Werk aus
  sat_shunt_begin();    // SmartShunt (nur mit SAT_SHUNT)
  wifi_begin();
  sat_web_begin();
  sat_send_begin();
  sat_pair_begin();     // Einrichten per Knopf (BOOT 3 s) bzw. nach 3x Neustart
#if SAT_REMOTE
  rd_begin();           // Zusatzdisplay: Kacheln vom Hauptpanel
#endif
  sat_display_begin();   // nur mit Display (SAT_DISPLAY), sonst leer
  sat_oled_begin();      // nur mit kleinem OLED (SAT_OLED), sonst leer
  if (sat_display_reset_requested()) {   // beim Einschalten 10 s aufs Display gedrueckt: Passwort zuruecksetzen
    devsetup::password_reset();
    if (WiFi.getMode() & WIFI_AP) {
      ap_off();
      ap_on();
    }
  }
}

void loop() {
  wifi_loop();
  sat_io_loop();
  sat_sens_loop();      // Zusatzsensoren (nur mit SAT_SENS)
  sat_shunt_loop();     // SmartShunt (nur mit SAT_SHUNT)
  sat_ir_loop();        // IR-Tasten anlernen (nur waehrend des Anlernens)
  sat_trumac_loop();    // Trumatic C: Kontrolllampen (nur wenn eingeschaltet)
  sat_web_loop();
  sat_send_loop();
  sat_fw_boot_loop();   // nach 60 s Laufzeit gilt der Start als gelungen
  sat_pair_loop();
#if SAT_REMOTE
  rd_loop();
#endif
  sat_display_loop();
  sat_oled_loop();
#if WITH_SWIFTCAN
  swiftcan_loop();      // Mitschnitt "swift mit" auf die USB-Konsole (nur waehrend er laeuft)
#if !SAT_DISPLAY
  sat_serial();
#endif
#endif
  delay(2);
}
