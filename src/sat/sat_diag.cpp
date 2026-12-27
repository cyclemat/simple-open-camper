// Diagnose-Befehle des Satelliten – siehe sat_diag.h. Ausgabe wie bei den Panels (gleiche Befehle, gleiche Zeilen),
// damit die Diagnose-Seite Bericht, Befehlsknoepfe und Bus-Mitschnitt auch am Satelliten nutzen kann.
#include "sat_diag.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ctype.h>
#include <string.h>
#include <string>
#include <vector>
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
// Victron-Display (SAT_VICTRON_ONLY): dieselbe Konsole, aber ohne Satelliten-Teil (kein Panel, keine Bus-Module)
#ifndef SAT_VICTRON_ONLY
#define SAT_VICTRON_ONLY 0
#endif
#if SAT_VICTRON_ONLY
#include "../soc_version.h"
#else
#include "sat_config.h"
#include "sat_send.h"
#endif
#include "../devsetup.h"
#include "../dbglog.h"
#include "../hymer.h"
#include "../truma.h"
#include "../truma_inetbox.h"
#include "../bms.h"
#if !SAT_VICTRON_ONLY
#include "../can.h"
#include "../vehcan.h"
#include "../swiftcan.h"
#include "../bus_sniff.h"
#include "../cibus.h"
#include "../dometic_cibus.h"
#else   // diese Module sind im Victron-Display nicht mitgebaut
#undef WITH_CAN
#define WITH_CAN 0
#undef WITH_VEHCAN
#define WITH_VEHCAN 0
#undef WITH_SWIFTCAN
#define WITH_SWIFTCAN 0
#undef WITH_BUS_SNIFF
#define WITH_BUS_SNIFF 0
#undef WITH_CIBUS
#define WITH_CIBUS 0
#endif
#ifndef WITH_HYMER
#define WITH_HYMER 0
#endif
#ifndef WITH_TRUMA_INETBOX
#define WITH_TRUMA_INETBOX 0
#endif
#ifndef WITH_BMS
#define WITH_BMS 0
#endif

#ifndef SAT_DISPLAY
#define SAT_DISPLAY 0
#endif

namespace {

const char *reset_reason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Einschalten";
    case ESP_RST_SW: return "Neustart (Software)";
    case ESP_RST_PANIC: return "Absturz";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "Watchdog";
    case ESP_RST_BROWNOUT: return "Unterspannung";
    case ESP_RST_DEEPSLEEP: return "Tiefschlaf";
    default: return "sonstiges";
  }
}

void ram_line(const char *name, uint32_t caps) {
  size_t tot = heap_caps_get_total_size(caps);
  if (!tot) return;   // z. B. kein PSRAM
  log_printf("  %-8s frei %5u KB, Tiefstwert %5u KB, groesster Block %5u KB, gesamt %5u KB\n", name,
             (unsigned)(heap_caps_get_free_size(caps) / 1024), (unsigned)(heap_caps_get_minimum_free_size(caps) / 1024),
             (unsigned)(heap_caps_get_largest_free_block(caps) / 1024), (unsigned)(tot / 1024));
}

void print_info() {
  uint32_t up = millis() / 1000;
#if SAT_VICTRON_ONLY
  log_printf("\n===== Simple Open Camper Victron-Display %s - Status =====\n", SOC_VERSION);
#else
  log_printf("\n===== Simple Open Camper Satellit %s - Status =====\n", SAT_FW_VERSION);
  log_printf("Name \"%s\", Kennung %s\n", g_sat.name.c_str(), g_sat.id.c_str());
#endif
  log_printf("Laufzeit %luh %02lum %02lus, letzter Start: %s\n", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60),
             (unsigned long)(up % 60), reset_reason());
  {
    std::string cr = dbglog_crash();   // Absturzstelle des letzten Starts (Panic-Haken, dbglog.cpp)
    if (!cr.empty()) log_printf("%s", cr.c_str());
  }
  log_printf("Speicher:\n");
  ram_line("intern", MALLOC_CAP_INTERNAL);
  ram_line("DMA", MALLOC_CAP_DMA);
  ram_line("PSRAM", MALLOC_CAP_SPIRAM);
  wifi_mode_t m = WiFi.getMode();
  if (WiFi.status() == WL_CONNECTED)
    log_printf("WLAN \"%s\" %d dBm, Kanal %d, IP %s\n", WiFi.SSID().c_str(), WiFi.RSSI(), WiFi.channel(),
               WiFi.localIP().toString().c_str());
  else
#if SAT_VICTRON_ONLY
    log_printf("WLAN: nicht verbunden\n");
#else
    log_printf("WLAN: nicht verbunden%s\n", g_sat.wifi_ssid.length() ? "" : " (kein WLAN eingerichtet)");
#endif
  if (m & WIFI_AP) log_printf("Einrichtungs-WLAN an, IP %s\n", WiFi.softAPIP().toString().c_str());
#if !SAT_VICTRON_ONLY
  uint32_t hb = sat_send_panel_hb_ms();
  log_printf("Panel: MQTT %s, UDP %s%s, RS485 %s, Schaltbefehle angenommen %lu, Bluetooth-Werbung %lu Geraete\n",
             sat_mqtt_connected() ? "verbunden" : sat_mqtt_status().c_str(), sat_send_udp_on() ? "an" : "aus",
             hb ? (" (Panel zuletzt vor " + std::to_string((millis() - hb) / 1000) + " s)").c_str() : "",
             sat_rs485_connected() ? "fragt ab" : "-", (unsigned long)sat_cmd_count(), (unsigned long)sat_adv_count());
#endif
#if WITH_CAN
  {
    CanStatus s = can_status();
    log_printf("CAN: %s, empfangen %lu, gesendet %lu, Sendefehler %lu, Busfehler %lu\n", s.state.c_str(),
               (unsigned long)s.rx, (unsigned long)s.tx, (unsigned long)s.tx_failed, (unsigned long)s.bus_errors);
  }
#endif
#if WITH_SWIFTCAN
  if (swiftcan_cfg().on) log_printf("Swift/Sterling-CAN an (Details: swift)\n");
#endif
#if WITH_CIBUS
  if (cibus_cfg().dev != CI_OFF) {
    std::string st = cibus_status();
    log_printf("CI-BUS an: %s (Details: cibus)\n", st.empty() ? "laeuft" : st.c_str());
  }
#endif
#if WITH_BMS
  {   // eingerichtete Bluetooth-Geraete: Name, Treiber, Adressende
    std::vector<BmsInfo> l = bms_list();
    if (!l.empty()) log_printf("Bluetooth-Geraete (%u):\n", (unsigned)l.size());
    for (auto &b : l)
      log_printf("  %s [%s \xC2\xB7 %s] %s\n", b.name.c_str(), b.model_text.empty() ? bms_model_text(b.model) : b.model_text.c_str(),
                 b.mac.c_str(), b.status.c_str());
  }
#endif
  log_printf("Debug-Log: %s\n", dbglog_on() ? "an" : "aus");
  log_printf("==========================================\n\n");
}

void print_boot() {   // Satelliten messen keine Startschritte – Ersatz: Startgrund und Speicherstand
  log_printf("\nStartschritte werden am Satelliten nicht einzeln gemessen. Letzter Start: %s, Laufzeit %lu s\n",
             reset_reason(), (unsigned long)(millis() / 1000));
  log_printf("  jetzt              frei %4u KB, Tiefstwert %u KB\n\n",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024));
}

void print_tasks() {
#if configUSE_TRACE_FACILITY
  UBaseType_t n = uxTaskGetNumberOfTasks() + 4;
  TaskStatus_t *t = (TaskStatus_t *)malloc(n * sizeof(TaskStatus_t));
  if (!t) {
    log_printf("Zu wenig Speicher fuer die Task-Liste\n");
    return;
  }
  n = uxTaskGetSystemState(t, n, nullptr);
  log_printf("\n%u Tasks (Reserve = nie benutzter Stack in Byte):\n", (unsigned)n);
  for (UBaseType_t i = 0; i < n; i++) {
#if defined(configTASKLIST_INCLUDE_COREID) && configTASKLIST_INCLUDE_COREID
    int core = t[i].xCoreID == tskNO_AFFINITY ? -1 : (int)t[i].xCoreID;
#else
    int core = 0;
#endif
    log_printf("  %-16s Prio %2u  Kern %2d  Reserve %6u\n", t[i].pcTaskName, (unsigned)t[i].uxCurrentPriority, core,
               (unsigned)(t[i].usStackHighWaterMark * sizeof(StackType_t)));
  }
  log_printf("\n");
  free(t);
#else
  log_printf("Task-Liste ist in dieser Firmware nicht verfuegbar\n");
#endif
}

void print_help() {
  log_printf("Befehle: info (bzw. debug/ram/status), tasks, boot, log [an|aus|zeigen], wlan, webpw (Web-Passwort "
             "zuruecksetzen), neustart, hilfe%s%s%s%s%s%s%s\n",
             WITH_CAN ? ", can [mit|stop]" : "", WITH_SWIFTCAN ? ", swift" : "", WITH_VEHCAN ? ", fahrzeug" : "",
             WITH_HYMER ? ", hymer" : "", WITH_TRUMA_INETBOX ? ", inetbox" : "", WITH_BMS ? ", ble, renogy scan" : "",
             WITH_CIBUS ? ", cibus [suchen]" : "");
#if WITH_BUS_SNIFF
  log_printf("Bus-Mitschnitt (Diagnose-Seite): mitschnitt can [kbit] | lin <rx> [baud] | rs485 <rx> [baud] [8e1] | "
             "nmea <rx> [baud] | stop\n");
#endif
#if WITH_SWIFTCAN
  log_printf("Swift/Sterling: swift | swift mit [alle] [Sekunden] | swift stop | swift schalte <1-9> | swift sendetest\n");
#endif
}

}   // namespace

bool sat_diag_cmd(const char *line) {
  char cmd[96];
  size_t n = 0;
  while (*line == ' ') line++;
  for (; line[n] && n < sizeof(cmd) - 1; n++) cmd[n] = (char)tolower((unsigned char)line[n]);
  while (n && cmd[n - 1] == ' ') n--;
  cmd[n] = 0;
  if (!cmd[0]) return false;
  if (!strcmp(cmd, "debug") || !strcmp(cmd, "info") || !strcmp(cmd, "ram") || !strcmp(cmd, "status")) {
    print_info();
  } else if (!strcmp(cmd, "tasks")) {
    print_tasks();
  } else if (!strcmp(cmd, "boot")) {
    print_boot();
#if WITH_BUS_SNIFF
  } else if (!strcmp(cmd, "mitschnitt") || !strncmp(cmd, "mitschnitt ", 11) || !strcmp(cmd, "sniff") || !strncmp(cmd, "sniff ", 6)) {
    bus_sniff_cmd(cmd + (cmd[0] == 'm' ? 10 : 5));
#endif
#if WITH_SWIFTCAN
  } else if (!strncmp(cmd, "swift", 5) && (cmd[5] == 0 || cmd[5] == ' ')) {
    swiftcan_cmd(cmd + 5);
#endif
#if WITH_VEHCAN
  } else if (!strcmp(cmd, "fahrzeug") || !strncmp(cmd, "fahrzeug ", 9) || !strcmp(cmd, "vehcan") || !strncmp(cmd, "vehcan ", 7)) {
    vehcan_debug(cmd + (cmd[0] == 'f' ? 8 : 6));
#endif
#if WITH_CAN
  } else if (!strcmp(cmd, "can")) {
    CanStatus s = can_status();
    CanConfig c = can_config();
    log_printf("CAN: %s, %lu kbit/s%s, empfangen %lu, gesendet %lu, verloren %lu, Sendefehler %lu, Busfehler %lu\n",
               s.state.c_str(), (unsigned long)(c.bitrate / 1000), c.listen_only ? " (nur mithoeren)" : "",
               (unsigned long)s.rx, (unsigned long)s.tx, (unsigned long)s.rx_lost, (unsigned long)s.tx_failed,
               (unsigned long)s.bus_errors);
    for (auto &f : can_recent()) log_printf("  %s\n", can_frame_text(f).c_str());
  } else if (!strcmp(cmd, "can mit") || !strcmp(cmd, "can mon")) {
    can_monitor(true);
    log_printf("CAN-Mitschnitt an (\"can\" zeigt, \"can stop\" beendet)\n");
  } else if (!strcmp(cmd, "can stop")) {
    can_monitor(false);
    log_printf("CAN-Mitschnitt aus\n");
#endif
#if WITH_CIBUS
  } else if (!strcmp(cmd, "cibus suchen") || !strcmp(cmd, "cibus scan")) {   // Geraet am Bus erkennen (LIN-Diagnose)
    std::string e = cibus_scan_start();
    if (!e.empty()) {
      log_printf("CI-BUS erkennen: %s\n", e.c_str());
    } else {
      for (int i = 0; i < 80 && cibus_scanning(); i++) delay(50);
      log_printf("CI-BUS erkennen: %s\n", cibus_scan_result().c_str());
    }
  } else if (!strcmp(cmd, "cibus")) {   // wie am Panel (debug_cmd.cpp)
    CiCfg c = cibus_cfg();
    static const char *const DEV[] = {"aus", "Thetford", "Dometic RC10 (Kompressor)", "Dometic RM/RML (Absorber)", "kein Kuehlschrank"};
    std::string st = cibus_status();
    log_printf("CI-BUS: %s, weitere 0x%02X (1 WR, 2 Solar, 4 Lader, 8 Klima Dometic, 16 Klima Truma), UART%d RX %d TX %d EN %d, Schalten %s, %s\n",
               DEV[c.dev <= CI_DEV_MAX ? c.dev : 0], c.ext, c.uart, c.rx, c.tx, c.en, c.ctl ? "erlaubt" : "aus",
               c.dev == CI_OFF ? "-" : st.empty() ? "laeuft" : st.c_str());
    std::string r = dometic_ci_info();
    if (!r.empty()) log_printf("  %s\n", r.c_str());
    log_printf("  Punkte am Panel: 141..158 (Kuehlschrank/Dometic), 193..199 (Truma CI) | Mithoeren: mitschnitt lin <rx> 19200\n");
#endif
#if WITH_HYMER
  } else if (!strcmp(cmd, "hymer")) {
    hymer_print_debug();
#endif
#if WITH_TRUMA_INETBOX
  } else if (!strcmp(cmd, "inetbox")) {
    inetbox_debug();
#endif
#if WITH_BMS
  } else if (!strcmp(cmd, "ble")) {
    log_printf("Zaehle Bluetooth-Geraete 20 s lang ...\n");
    truma_ble_census(20);
  } else if (!strcmp(cmd, "renogy scan")) {
    bms_renogy_scan();
#endif
  } else if (!strcmp(cmd, "log on") || !strcmp(cmd, "log an")) {
    dbglog_set(true);
    log_printf("Debug-Log an\n");
  } else if (!strcmp(cmd, "log off") || !strcmp(cmd, "log aus")) {
    dbglog_set(false);
    log_printf("Debug-Log aus\n");
  } else if (!strcmp(cmd, "log")) {
    log_printf("Debug-Log %s, %lu Zeichen verloren (Inhalt: log zeigen)\n", dbglog_on() ? "an" : "aus",
               (unsigned long)dbglog_lost());
  } else if (!strcmp(cmd, "log zeigen") || !strcmp(cmd, "log show")) {
    std::string r = dbglog_ring();
    if (r.size() > 8192) r = r.substr(r.size() - 8192);
    for (size_t i = 0; i < r.size(); i += 256) {
      log_printf("%s", r.substr(i, 256).c_str());
      delay(2);
    }
    log_printf("\n----- Ende (%u Zeichen) -----\n", (unsigned)r.size());
  } else if (!strcmp(cmd, "wlan") || !strcmp(cmd, "wifi")) {
    if (WiFi.status() == WL_CONNECTED)
      log_printf("WLAN \"%s\" %d dBm, Kanal %d, IP %s\n", WiFi.SSID().c_str(), WiFi.RSSI(), WiFi.channel(),
                 WiFi.localIP().toString().c_str());
    else
      log_printf("WLAN: nicht verbunden. Einrichten in der Weboberflaeche des Satelliten (Einrichtungs-WLAN).\n");
  } else if (!strcmp(cmd, "webpw")) {
    devsetup::password_reset();
    log_printf("Zugangspasswort der Weboberflaeche ist wieder \"panelsat\" - beim naechsten Oeffnen ein neues festlegen.\n");
  } else if (!strcmp(cmd, "reboot") || !strcmp(cmd, "neustart")) {
    log_printf("Neustart ...\n");
    delay(200);
    ESP.restart();
  } else if (!strcmp(cmd, "help") || !strcmp(cmd, "?") || !strcmp(cmd, "hilfe")) {
    print_help();
  } else {
    log_printf("Unbekannter Befehl \"%s\" - hilfe zeigt die Befehle (am Satelliten gibt es nur seine eigenen Module)\n", cmd);
  }
  return true;
}

void sat_diag_loop() {
#if !SAT_DISPLAY   // mit Display liest sat_display.cpp die Konsole ("lcd …") und reicht den Rest an sat_diag_cmd
  static char line[96];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (n < sizeof(line) - 1) line[n++] = c;
      continue;
    }
    line[n] = 0;
    n = 0;
    sat_diag_cmd(line);
  }
#endif
#if WITH_BUS_SNIFF
  bus_sniff_poll();
#endif
}
