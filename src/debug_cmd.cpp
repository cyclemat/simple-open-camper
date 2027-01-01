// Befehle ueber die serielle Schnittstelle – siehe debug_cmd.h
#include "rules.h"
#include "notify.h"
#include "debug_cmd.h"
#include "heaptrace.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ctype.h>
#include <stdarg.h>
#include <string>
#include <lvgl.h>
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_log.h"      // Screenshot: Log-Ausgabe waehrend des Sendens umleiten
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"   // USB des ESP32-S3 direkt lesen, ohne Treiber und Puffer
#include "app_config.h"
#include "net.h"
#include "z2m.h"
#include "zb_direct.h"
#include "board.h"
#include "settings.h"
#include "hymer.h"
#include "hobby.h"
#include "votronic.h"
#include "gps.h"
#include "alarm.h"
#include "weather.h"
#include "nbus.h"
#include "masscombi.h"
#include "mqtt_user.h"
#include "gx_out.h"      // Befehl "gxout": Panel-Werte an den Victron GX
#include "cc1101.h"
#include "ipixel.h"
#include "meshtastic.h"
#include "sdcard.h"
#include "modem.h"
#include "rs485.h"
#include "serport.h"
#include "can.h"
#include "canfd.h"
#include "can_bridge.h"   // CAN-Bruecke mit zwei Anschluessen (nur P4), Befehl "canbruecke"
#include "cibus.h"
#include "dometic_cibus.h"
#include "swiftcan.h"
#include "truma_inetx_can.h"
#include "masterbus.h"
#include "vehcan.h"
#include <lwip/sockets.h>
#include "dbglog.h"
#include "victron_ctl.h"
#include "truma.h"
#include "truma_inetbox.h"
#include "cerbo.h"
#include "web_server.h"
#include "board_crowpanel146.h"
#include "bms.h"         // Befehl "renogy scan" (ohne Akkus leere Ersatzfunktion)
#include "lin_sniff.h"   // LIN-Mitschnitt, Befehl "lin" (nur Panels mit CP Plus)
#include "ars_sniff.h"   // ArSilicii-Mitschnitt, Befehl "ars" (Panels mit RS485)
#include "bus_sniff.h"   // Bus-Mitschnitt fuer die Diagnose-Seite, Befehl "mitschnitt" (CAN/LIN/RS485/NMEA)
#include "btmod.h"       // externes BT-Modul, Befehl "btmod" (alle Panels; ohne Satelliten leere Ersatzfunktionen)
#include "btmod_update.h"   // Befehl "btmodupd": Modul-Firmware ueber das Kabel aufspielen
#include "panel_update.h"   // Befehl "panelupd": Panel-Firmware aus dem Internet aktualisieren
#include "h2_update.h"       // Befehl "h2upd": Zigbee-Funkmodul (ESP32-H2) ueber das Kabel aktualisieren
#if defined(BOARD_P4) && BOARD_P4
// P4: WLAN und Bluetooth laufen im ESP32-C6 (ESP-Hosted). Dessen Firmware laesst sich vom P4 aus aktualisieren:
// Befehl "c6update" laedt sie von espressif.github.io (WLAN mit Internet noetig) und schreibt sie in den C6.
#include "esp32-hal-hosted.h"
#include "c6_update.h"
#include "c6_filter.h"   // Bluetooth-Vorfilter (eigene C6-Firmware), Befehl "c6filter"
#include "wifi2.h"
#define HAS_C6 1
#else
#define HAS_C6 0
#endif


// Befehlszeile: s_line kleingeschrieben (Befehle), s_raw wie getippt (WLAN-Name/-Passwort fuer "wifi").
// 112 Zeichen reichen fuer "wifi "<32 Zeichen SSID>" <63 Zeichen Passwort>".
static char s_line[112], s_raw[112];
static uint8_t s_len = 0;
static bool s_wifi_scan = false;   // "wifi scan" laeuft: Ergebnis in debug_poll() ausgeben

// ---------------------------------------------------------------- Speicher nach jedem Startschritt
struct Mark {
  const char *name;
  uint32_t ms, free_int, min_int, min_ps;   // min_ps: Tiefstwert PSRAM in KB
};
#if BOARD_WS43B
static Mark s_marks[24];   // 4.3B: drei zusaetzliche Messpunkte im Startbild-Schritt (main.cpp, Issue #16)
#else
static Mark s_marks[20];
#endif
static uint8_t s_nmarks = 0;

void debug_mark(const char *name) {
  heaptrace_step(name);
  if (s_nmarks >= sizeof(s_marks) / sizeof(s_marks[0])) return;
  s_marks[s_nmarks++] = {name, millis(), (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                         (uint32_t)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
                         (uint32_t)(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024)};
#if CONFIG_IDF_TARGET_ESP32S3
  // S3: interner RAM knapp (Issue #16: Neustart-Schleife, weil beim Start nichts mehr frei war). Die Tabelle oben kommt
  // erst mit "debug" bzw. nach 65 s – bei einem Absturz im Start nie. Darum bei Knappheit sofort eine Zeile.
  const Mark &m = s_marks[s_nmarks - 1];
  if (m.free_int < 40 * 1024)
    log_w("Wenig interner RAM nach \"%s\": frei %u KB, groesster Block %u KB, Tiefstwert %u KB", name,
          (unsigned)(m.free_int / 1024),
          (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024),
          (unsigned)(m.min_int / 1024));
#endif
}

// Ausgabe der Startschritte/Tasks: seriell (Befehl) oder gesammelt direkt ins Debug-Log (Block von ~5 KB passt nicht
// in den Zwischenpuffer des Logs, dort gingen sonst Zeilen verloren)
static std::string *s_sink = nullptr;
static void outf(const char *fmt, ...) {
  char b[192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  if (s_sink) *s_sink += b;
  else log_printf("%s", b);
}

static void print_boot() {
  outf("\nInterner RAM beim Start (frei nach dem Schritt, Verbrauch des Schritts, Tiefstwert bis dahin):\n");
  uint32_t prev = 0;
  for (uint8_t i = 0; i < s_nmarks; i++) {
    const Mark &m = s_marks[i];
    long used = i ? (long)prev - (long)m.free_int : 0;
    outf("  %6lu ms  %-14s frei %4u KB  Verbrauch %6ld B  Tiefstwert %4u KB  PSRAM-Tiefstwert %5u KB\n",
               (unsigned long)m.ms, m.name, (unsigned)(m.free_int / 1024), used, (unsigned)(m.min_int / 1024),
               (unsigned)m.min_ps);
    prev = m.free_int;
  }
  outf("  jetzt              frei %4u KB, Tiefstwert %u KB\n\n",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 1024));
}

// ---------------------------------------------------------------- Tasks (Liste nur waehrend der Ausgabe im PSRAM)
static void print_tasks() {
  UBaseType_t n = uxTaskGetNumberOfTasks() + 4;
  TaskStatus_t *t = (TaskStatus_t *)heap_caps_malloc(n * sizeof(TaskStatus_t), MALLOC_CAP_SPIRAM);
  if (!t) return;
  n = uxTaskGetSystemState(t, n, nullptr);
  outf("\n%u Tasks (Reserve = nie benutzter Stack in Byte):\n", (unsigned)n);
  for (UBaseType_t i = 0; i < n; i++) {
    int core = t[i].xCoreID == tskNO_AFFINITY ? -1 : (int)t[i].xCoreID;
    outf("  %-16s Prio %2u  Kern %2d  Reserve %6u\n", t[i].pcTaskName, (unsigned)t[i].uxCurrentPriority, core,
               (unsigned)(t[i].usStackHighWaterMark * sizeof(StackType_t)));
  }
  outf("\n");
  heap_caps_free(t);
}

// ---------------------------------------------------------------- Screenshot (alle Panels mit Bildspeicher)
// Schickt den Bildspeicher ueber die Schnittstelle, auf der der Befehl kam:
//   "SOCSHOT <b> <h> RLE565\n", dann Laeufe [Anzahl 1..255][Pixel RGB565, little endian], am Ende "\nSOCEND\n".
// Die Lauflaengen machen es bei der Oberflaeche (grosse gleichfarbige Flaechen) meist viel kleiner – wichtig ueber
// UART mit 115200 Baud. Abholen mit tools/screenshot.py. Liest direkt aus dem PSRAM, nur ein kleiner Puffer auf dem
// Stack. Ohne Bildspeicher (SPI-Displays: CrowPanel 1.46", Freenove 2.8") gibt es nur einen Hinweis.
#ifndef WITH_SCREENSHOT
#define WITH_SCREENSHOT 1
#endif
static uint8_t s_src = 0;   // woher der letzte Befehl kam: 0 = USB des Chips (Serial/JTAG), 1 = Serial
#if WITH_SCREENSHOT
static bool jtag_write(const uint8_t *p, size_t n) {
  while (n) {
    uint32_t t0 = millis();
    while (!usb_serial_jtag_ll_txfifo_writable()) {
      if (millis() - t0 > 1000) return false;   // niemand liest mit
      delayMicroseconds(50);
    }
    uint32_t k = usb_serial_jtag_ll_write_txfifo(p, n);
    usb_serial_jtag_ll_txfifo_flush();
    p += k;
    n -= k;
  }
  return true;
}

static bool shot_write(const uint8_t *p, size_t n) {
  if (s_src == 0) return jtag_write(p, n);
  return Serial.write(p, n) == n;
}

static int shot_null_vprintf(const char *, va_list) { return 0; }   // Log-Ausgabe waehrend des Bildschirmfotos

static void send_screenshot() {
  const uint16_t *fb = (const uint16_t *)board_framebuffer();
#if UI_PORTRAIT
  // Hochkant: Bildspeicher liegt quer (Panel-Lage) – beim Senden zurueckdrehen, wie flush_rot (board_p4_hw.cpp)
  int pw = 0, ph = 0, rot = 0;
  if (!fb) fb = (const uint16_t *)board_framebuffer_rot(&pw, &ph, &rot);
  auto at = [&](size_t i) -> uint16_t {
    if (!rot) return fb[i];
    const int x = (int)(i % LCD_H_RES), y = (int)(i / LCD_H_RES);
    const int px = rot == 90 ? pw - 1 - y : y, py = rot == 90 ? x : ph - 1 - x;
    return fb[(size_t)py * pw + px];
  };
#else
  auto at = [&](size_t i) -> uint16_t { return fb[i]; };
#endif
  if (!fb) {
    log_printf("Screenshot: dieses Display hat keinen Bildspeicher\n");
    return;
  }
  // Waehrend des Sendens keine Log-Ausgabe auf dieselbe Leitung: die Log-Funktionen warten aktiv auf Platz im
  // Sende-FIFO und geben die CPU nicht ab. Ein Bildschirmfoto dauert ueber UART 20-30 s – loggte Bluetooth dabei
  // (nimble_host auf CPU 0, z. B. fehlgeschlagene Akku-Verbindung), kam der Leerlauf nicht dran und der Watchdog
  // startete das Panel nach 5 s neu (P4, 2026-12-26). Ausserdem verdarben eingestreute Zeilen das Bild.
  // Danach wieder wie vorher (auch das Debug-Log haengt sich hier ein und wird wiederhergestellt).
  vprintf_like_t old_vp = esp_log_set_vprintf(shot_null_vprintf);
#if !ARDUINO_USB_CDC_ON_BOOT
  const bool dbg_uart = s_src == 1 && uartGetDebug() == 0;   // Arduino-Logs (log_w, log_printf) gehen auf UART0
  if (dbg_uart) Serial.setDebugOutput(false);
#endif
  char head[48];
  int hn = snprintf(head, sizeof(head), "SOCSHOT %d %d RLE565\n", LCD_H_RES, LCD_V_RES);
  uint32_t t0 = millis();
  bool ok = shot_write((const uint8_t *)head, hn);
  const size_t total = (size_t)LCD_H_RES * LCD_V_RES;
  uint8_t buf[384];   // 128 Laeufe
  size_t bn = 0, pos = 0, bytes = 0;
  uint8_t flushes = 0;
  while (ok && pos < total) {
    const uint16_t px = at(pos);
    size_t run = 1;
    while (run < 255 && pos + run < total && at(pos + run) == px) run++;
    buf[bn++] = (uint8_t)run;
    buf[bn++] = px & 0xFF;
    buf[bn++] = px >> 8;
    pos += run;
    if (bn == sizeof(buf)) {
      ok = shot_write(buf, bn);
      bytes += bn;
      bn = 0;
      if (++flushes == 0) vTaskDelay(1);   // alle 256 Puffer kurz abgeben (Watchdog der Leerlauf-Tasks)
    }
  }
  if (ok && bn) {
    ok = shot_write(buf, bn);
    bytes += bn;
  }
  if (ok) ok = shot_write((const uint8_t *)"\nSOCEND\n", 8);
#if !ARDUINO_USB_CDC_ON_BOOT
  if (dbg_uart) Serial.setDebugOutput(true);
#endif
  esp_log_set_vprintf(old_vp);
  log_printf("Screenshot %s (%u KB, %lu ms)\n", ok ? "gesendet" : "abgebrochen", (unsigned)(bytes / 1024),
             (unsigned long)(millis() - t0));
}
#endif

#if HAS_C6
// Funkchip (ESP32-C6) aus einer Datei auf der SD-Karte aktualisieren – z. B. zurueck auf Elecrows Original
// (network_adapter.bin, V2.12.3) als /sd/c6.bin. Prueft vorher, ob es wirklich eine C6-Firmware ist.
#endif

// ---------------------------------------------------------------- Status
// Interne Reserve (P4, main.cpp reserve_internal_pool): eigener Bereich ohne MALLOC_CAP_DEFAULT. Er steckt als belegter
// Block im normalen internen Heap UND ist als eigener Heap angemeldet -> "gesamt" zaehlte ihn doppelt. Erkennung nur
// ueber oeffentliche Funktionen: alles Interne minus das Interne, das malloc() offensteht, ist die Reserve.
static size_t reserve_total() {
#ifdef APP_DMA_RESERVE
  size_t all = heap_caps_get_total_size(MALLOC_CAP_INTERNAL), def = heap_caps_get_total_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DEFAULT);
  return all > def && all - def >= APP_DMA_RESERVE / 2 ? all - def : 0;
#else
  return 0;
#endif
}
static void ram_line(const char *name, uint32_t caps) {
  size_t tot = heap_caps_get_total_size(caps), res = (caps & MALLOC_CAP_SPIRAM) ? 0 : reserve_total();
  if (res < tot) tot -= res;
  outf("  %-8s frei %5u KB, Tiefstwert %5u KB, groesster Block %5u KB, gesamt %5u KB\n", name,
             (unsigned)(heap_caps_get_free_size(caps) / 1024), (unsigned)(heap_caps_get_minimum_free_size(caps) / 1024),
             (unsigned)(heap_caps_get_largest_free_block(caps) / 1024), (unsigned)(tot / 1024));
}
// Zeile nur, wenn es die Reserve gibt: wie viel davon frei ist (in "intern"/"DMA frei" enthalten; Tiefstwert zaehlt
// die IDF fuer nachtraeglich angemeldete Bereiche nicht)
static void reserve_line() {
  size_t res = reserve_total();
  if (!res) return;
  size_t all = heap_caps_get_free_size(MALLOC_CAP_INTERNAL), def = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DEFAULT);
  outf("  Reserve  frei %5u KB von %u KB (nur fuer Treiber: intern/DMA; in \"intern\" und \"DMA\" enthalten)\n",
       (unsigned)((all > def ? all - def : 0) / 1024), (unsigned)(res / 1024));
}

static const char *reset_reason() {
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

static void print_info() {
  uint32_t up = millis() / 1000;
  log_printf("\n===== %s %s - Status =====\n", FW_NAME, FW_VERSION);
  log_printf("Laufzeit %luh %02lum %02lus, letzter Start: %s\n", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60),
             (unsigned long)(up % 60), reset_reason());
  {
    std::string cr = dbglog_crash();   // Absturzstelle des letzten Starts (Panic-Haken, siehe dbglog.cpp)
    if (!cr.empty()) log_printf("%s", cr.c_str());
  }
  log_printf("Speicher:\n");
  ram_line("intern", MALLOC_CAP_INTERNAL);
  ram_line("DMA", MALLOC_CAP_DMA);
  reserve_line();
  ram_line("PSRAM", MALLOC_CAP_SPIRAM);
  log_printf("Netz: %s, WLAN \"%s\" %d dBm, IP %s\n", net_status_text(), net_ssid().c_str(), net_rssi(), net_ip().c_str());
  log_printf("Panel-WLAN: %s \"%s\", Kanal %u, %d Teilnehmer, %s\n", net_ap_active() ? "an" : "aus", g_settings.ap_ssid.c_str(),
             g_settings.ap_channel, net_ap_clients(), net_ap_ip().c_str());
  log_printf("MQTT: %s (%s), %u Geraete\n", z2m_connected() ? "verbunden" : "getrennt", z2m_status_text(), (unsigned)z2m_count());
  log_printf("Bluetooth-Protokolle:%s%s%s%s%s%s\n", ble_proto_on(BLE_P_TRUMA) ? " Truma" : "", ble_proto_on(BLE_P_MOPEKA) ? " Mopeka" : "",
             ble_proto_on(BLE_P_VICTRON) ? " Victron" : "", ble_proto_on(BLE_P_INETX) && WITH_TRUMA_INETX ? " iNetX" : "",
#if SOC_VICTRON_EDITION
             "", "");
#else
             ble_proto_on(BLE_P_SAT) ? " Satelliten" : "", ble_proto_on(BLE_P_HYMER) ? " Hymer" : "");
#endif
  log_printf("Bluetooth-Scan: %s\n", truma_scan_status().c_str());
  if (hymer_enabled() && ble_proto_on(BLE_P_HYMER)) log_printf("Hymer: %s\n", hymer_status().c_str());   // nur wenn eingeschaltet
  if (cerbo_configured()) log_printf("Cerbo GX: %s – %s\n", cerbo_status().c_str(), cerbo_debug_text().c_str());
#if HAS_C6
  {
    uint32_t a = 0, b = 0, c = 0, x = 0, y = 0, z = 0;
    hostedGetHostVersion(&a, &b, &c);
    hostedGetSlaveVersion(&x, &y, &z);
    bool upd = hostedIsInitialized() && hostedHasUpdate();
    log_printf("Funkchip %s: Firmware %u.%u.%u, passend zum P4 waere %u.%u.%u%s\n", hostedGetSlaveTargetName(), (unsigned)x,
               (unsigned)y, (unsigned)z, (unsigned)a, (unsigned)b, (unsigned)c, upd ? " – Update verfuegbar (Befehl c6update)" : "");
    log_printf("%s%s\n", c6f_status().c_str(), bt_panel_off() ? " – Bluetooth am Panel ausgeschaltet (Einstellung)" : "");
  }
#endif
  float bv = board_battery_voltage();
  if (bv > 0) log_printf("Akku: %.2f V\n", bv);
  log_printf("Hintergrundbeleuchtung: %u %%%s\n", board_backlight(), board_is_dimmed() ? " (Ruhezustand)" : "");
#if WITH_BMS
  {   // eingerichtete Bluetooth-Geraete: Name, Treiber, Adressende – so lassen sich Log-Zeilen mit Adresse zuordnen
    std::vector<BmsInfo> l = bms_list();
    if (!l.empty()) log_printf("Bluetooth-Geraete (%u):\n", (unsigned)l.size());
    for (auto &b : l)
      log_printf("  %s [%s \xC2\xB7 %s] %s\n", b.name.c_str(), b.model_text.empty() ? bms_model_text(b.model) : b.model_text.c_str(),
                 b.mac.c_str(), b.status.c_str());
  }
#endif
  log_printf("==========================================\n\n");
}

// Vollen Diagnose-Bericht (RAM, Start-Verlauf, Task-Reserven) als eigene Datei auf die SD-Karte schreiben.
// Zeigt ohne serielles Kabel, wohin der interne RAM geht und welche Tasks wieviel Stack frei haben (zum Kuerzen /
// ins PSRAM Verschieben). Unabhaengig vom Debug-Log.
static void write_report() {
  if (!sd_ok()) {
    log_printf("Keine SD-Karte – Bericht nicht moeglich (%s).\n", sd_status());
    return;
  }
  std::string txt;
  s_sink = &txt;
  uint32_t up = millis() / 1000;
  outf("===== %s %s – Diagnose-Bericht =====\n", FW_NAME, FW_VERSION);
  outf("Laufzeit %luh %02lum %02lus, letzter Start: %s\n", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60),
       (unsigned long)(up % 60), reset_reason());
  { std::string cr = dbglog_crash(); if (!cr.empty()) outf("%s", cr.c_str()); }
  outf("\nSpeicher:\n");
  ram_line("intern", MALLOC_CAP_INTERNAL);
  ram_line("DMA", MALLOC_CAP_DMA);
  reserve_line();
  ram_line("PSRAM", MALLOC_CAP_SPIRAM);
  print_boot();
  print_tasks();
  s_sink = nullptr;

  std::string dir = std::string(SD_DIR) + "/diagnose";
  fs_mkdirs(dir);
  char name[80];
  snprintf(name, sizeof(name), "%s/bericht-%05lus.txt", dir.c_str(), (unsigned long)(up % 100000));
  if (fs_write(name, txt.data(), txt.size()))
    log_printf("Diagnose-Bericht geschrieben: %s (%u Byte)\n", name, (unsigned)txt.size());
  else
    log_printf("Konnte den Bericht nicht schreiben (%s).\n", name);
}

#if HAS_C6
// Selbsttest der Bluetooth-Schluesselrechnung (P-256, Secure Connections) im NimBLE-Stack des P4.
// Grund: Kopplung mit PIN scheitert am P4 mit "DHKey Check Failed"; der Stack rechnet mit dem ECC-Rechenwerk des Chips.
extern "C" int ble_sm_alg_gen_key_pair(uint8_t *pub, uint8_t *priv);
extern "C" int ble_sm_alg_gen_dhkey(const uint8_t *peer_pub_key_x, const uint8_t *peer_pub_key_y, const uint8_t *our_priv_key,
                                    uint8_t *out_dhkey);
static void hexle(const char *t, const uint8_t *d) {   // Schluessel liegen little-endian vor
  char b[65];
  for (int i = 0; i < 32; i++) snprintf(b + 2 * i, 3, "%02x", d[31 - i]);
  log_printf("  %s %s\n", t, b);
}
static void sm_selftest() {
  // Basispunkt G der Kurve P-256 (big-endian), hier little-endian abgelegt
  static const char *GX = "6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296";
  static const char *GY = "4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5";
  uint8_t gx[32], gy[32];
  for (int i = 0; i < 32; i++) {
    unsigned v;
    sscanf(GX + 2 * i, "%2x", &v);
    gx[31 - i] = v;
    sscanf(GY + 2 * i, "%2x", &v);
    gy[31 - i] = v;
  }
  int fails = 0;
  for (int run = 0; run < 3; run++) {
    uint8_t pa[64], ka[32], pb[64], kb[32], d1[32], d2[32], g1[32];
    int r1 = ble_sm_alg_gen_key_pair(pa, ka), r2 = ble_sm_alg_gen_key_pair(pb, kb);
    int r3 = ble_sm_alg_gen_dhkey(pb, pb + 32, ka, d1), r4 = ble_sm_alg_gen_dhkey(pa, pa + 32, kb, d2);
    int r5 = ble_sm_alg_gen_dhkey(gx, gy, ka, g1);   // a*G = oeffentlicher Schluessel A (x)
    bool sym = !memcmp(d1, d2, 32), pub = !memcmp(g1, pa, 32);
    log_printf("Lauf %d: Rueckgaben %d %d %d %d %d, a*B == b*A: %s, a*G == A: %s\n", run + 1, r1, r2, r3, r4, r5,
               sym ? "ja" : "NEIN", pub ? "ja" : "NEIN");
    if (!sym || !pub || r1 || r2 || r3 || r4 || r5) {
      fails++;
      hexle("a*B", d1);
      hexle("b*A", d2);
      hexle("A.x", pa);
      hexle("a*G", g1);
    }
  }
  log_printf(fails ? "ERGEBNIS: Schluesselrechnung FEHLERHAFT (%d von 3)\n" : "ERGEBNIS: Schluesselrechnung in Ordnung\n", fails);
}
#endif

// Belegte lwIP-Sockets zaehlen und (list) je Zeile mit Art, lokalem Port und Gegenstelle beschreiben
std::string debug_sockets(int *used, int *tcp, int *udp, bool list) {
  int n = 0, nt = 0, nu = 0;
  std::string out;
  for (int fd = LWIP_SOCKET_OFFSET; fd < LWIP_SOCKET_OFFSET + CONFIG_LWIP_MAX_SOCKETS; fd++) {
    int type = 0;
    socklen_t tl = sizeof(type);
    if (lwip_getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &tl) != 0) continue;
    n++;
    if (type == SOCK_STREAM) nt++;
    if (type == SOCK_DGRAM) nu++;
    if (!list) continue;
    struct sockaddr_storage la = {}, ra = {};
    socklen_t ll = sizeof(la), rl = sizeof(ra);
    char ls[32] = "-", rs[32] = "-", line[120];
    if (lwip_getsockname(fd, (struct sockaddr *)&la, &ll) == 0 && la.ss_family == AF_INET) {
      struct sockaddr_in *x = (struct sockaddr_in *)&la;
      snprintf(ls, sizeof(ls), "%s:%u", inet_ntoa(x->sin_addr), ntohs(x->sin_port));
    }
    if (lwip_getpeername(fd, (struct sockaddr *)&ra, &rl) == 0 && ra.ss_family == AF_INET) {
      struct sockaddr_in *x = (struct sockaddr_in *)&ra;
      snprintf(rs, sizeof(rs), "%s:%u", inet_ntoa(x->sin_addr), ntohs(x->sin_port));
    }
    snprintf(line, sizeof(line), "  fd %2d  %s  lokal %-21s  Gegenstelle %s\n", fd,
             type == SOCK_STREAM ? "TCP" : type == SOCK_DGRAM ? "UDP" : "RAW", ls, rs);
    out += line;
  }
  if (used) *used = n;
  if (tcp) *tcp = nt;
  if (udp) *udp = nu;
  return out;
}

// ---------------------------------------------------------------- WLAN ueber die serielle Konsole einrichten
// Fuer Geraete ohne Display (z. B. Waveshare P4-WIFI6) oder wenn die Weboberflaeche nicht erreichbar ist.
// Laeuft im Haupt-Task (debug_poll aus loop) -> settings_apply ist hier erlaubt. Das Passwort wird nie ausgegeben.
static const char *net_mode_text(uint8_t m) {
  switch (m) {
    case NET_STA: return "Netzwerk (Camp-WLAN)";
    case NET_AP: return "Router (eigenes WLAN)";
    case NET_APSTA: return "Kombi (eigenes WLAN + Camp-WLAN)";
    default: return "WLAN aus";
  }
}

static void wifi_status() {
  Settings st = settings_copy();
  log_printf("WLAN-Betriebsart: %s\n", net_mode_text(net_mode()));
  if (st.wifi_ssid.isEmpty()) log_printf("Camp-WLAN: nicht eingerichtet\n");
  else log_printf("Camp-WLAN: \"%s\" (Passwort %s)\n", st.wifi_ssid.c_str(), st.wifi_pass.isEmpty() ? "keins" : "gespeichert");
#if WITH_WIFI2
  {
    String s2 = wifi2_ssid();
    if (s2.isEmpty()) log_printf("Ausweich-WLAN: keins (\"wifi2 <Name> <Passwort>\")\n");
    else log_printf("Ausweich-WLAN: \"%s\"%s\n", s2.c_str(), net_on_wifi2() ? " - gerade in Benutzung" : "");
  }
#endif
  if (net_connected())
    log_printf("Verbunden mit \"%s\", Adresse %s, Signal %d dBm\n", net_ssid().c_str(), net_ip().c_str(), net_rssi());
  else log_printf("Nicht verbunden: %s\n", net_status_text());
  if (net_ap_active()) log_printf("Panel-WLAN an: \"%s\", Adresse %s, %d Teilnehmer\n", WiFi.softAPSSID().c_str(), net_ap_ip().c_str(), net_ap_clients());
  log_printf("Weboberflaeche: http://%s  bzw.  http://%s.local\n", net_editor_ip().c_str(), st.hostname.c_str());
}

static void wifi_help() {
  log_printf("WLAN einrichten:\n"
             "  wifi                      Stand anzeigen\n"
             "  wifi scan                 WLAN-Netze in der Naehe auflisten\n"
             "  wifi <Name> <Passwort>    mit diesem WLAN verbinden (Name mit Leerzeichen in \"...\")\n"
             "  wifi <Name>               offenes WLAN ohne Passwort\n"
             "  wifi delete               Camp-WLAN loeschen\n"
#if WITH_WIFI2
             "  wifi2 <Name> <Passwort>   Ausweich-WLAN (z. B. mobiler Router), wenn das Camp-WLAN weg ist\n"
             "  wifi2 delete              Ausweich-WLAN loeschen\n"
#endif
             );
}

// Name in "..." (darf Leerzeichen enthalten) oder bis zum ersten Leerzeichen, Rest der Zeile = Passwort
static bool parse_ssid_pass(const char *a, String &ssid, String &pass) {
  if (*a == '"') {
    const char *e = strchr(a + 1, '"');
    if (!e) {
      log_printf("Schliessendes \" fehlt. Beispiel: wifi \"Mein WLAN\" geheim123\n");
      return false;
    }
    ssid = String(a + 1).substring(0, e - a - 1);
    a = e + 1;
  } else {
    const char *e = strchr(a, ' ');
    ssid = e ? String(a).substring(0, e - a) : String(a);
    a = e ? e : a + strlen(a);
  }
  while (*a == ' ') a++;
  pass = a;
  while (pass.endsWith(" ")) pass.remove(pass.length() - 1);
  if (ssid.isEmpty() || ssid.length() > 32) {
    log_printf("WLAN-Name fehlt oder ist laenger als 32 Zeichen.\n");
    return false;
  }
  if (!pass.isEmpty() && (pass.length() < 8 || pass.length() > 63)) {
    log_printf("Das WLAN-Passwort muss 8 bis 63 Zeichen haben (oder leer bei offenem WLAN).\n");
    return false;
  }
  return true;
}

#if WITH_WIFI2
static void wifi2_cmd(const char *a) {   // a = Text nach "wifi2", wie getippt
  while (*a == ' ') a++;
  if (!*a) return wifi_status();
  if (!strcasecmp(a, "delete")) {
    wifi2_set("", nullptr);
    log_printf("Ausweich-WLAN geloescht.\n");
    return;
  }
  String ssid, pass;
  if (!parse_ssid_pass(a, ssid, pass)) return;
  wifi2_set(ssid.c_str(), pass.c_str());
  log_printf("Ausweich-WLAN \"%s\" gespeichert (Passwort %s). Es wird genutzt, wenn das Camp-WLAN 30 s nicht erreichbar ist.\n",
             ssid.c_str(), pass.isEmpty() ? "keins" : "gespeichert, wird nicht angezeigt");
}
#endif

static void wifi_cmd(const char *a) {   // a = Text nach "wifi", wie getippt
  while (*a == ' ') a++;
  if (!*a) return wifi_status();
  if (!strcasecmp(a, "?") || !strcasecmp(a, "hilfe") || !strcasecmp(a, "help")) return wifi_help();
  if (!strcasecmp(a, "scan")) {
    if (net_mode() == NET_OFF) {
      log_printf("WLAN ist aus - erst mit \"wifi <Name> <Passwort>\" einrichten (startet neu).\n");
      return;
    }
    net_web_scan_request();
    s_wifi_scan = true;
    log_printf("Suche WLAN-Netze ...\n");
    return;
  }
  if (!strcasecmp(a, "delete")) {
    Settings st = settings_copy();
    st.wifi_ssid = "";
    st.wifi_pass = "";
    settings_apply(st);
    net_reconnect();
    log_printf("Camp-WLAN geloescht.%s\n", UI_HEADLESS ? " Nach dem naechsten Neustart oeffnet sich das Panel-WLAN zum Einrichten." : "");
    return;
  }
  String ssid, pass;
  if (!parse_ssid_pass(a, ssid, pass)) return;
  Settings st = settings_copy();
  st.wifi_ssid = ssid;
  st.wifi_pass = pass;
  // Ohne Camp-WLAN-Teil (Router-Modus oder WLAN aus) die Betriebsart umstellen - wirkt erst nach einem Neustart
  uint8_t old = st.net_mode;
  if (old == NET_OFF) st.net_mode = NET_STA;
  else if (old == NET_AP) st.net_mode = NET_APSTA;
  settings_apply(st);
  log_printf("Camp-WLAN \"%s\" gespeichert (Passwort %s).\n", ssid.c_str(), pass.isEmpty() ? "keins" : "gespeichert, wird nicht angezeigt");
  if (st.net_mode != old) {
    log_printf("Betriebsart jetzt %s - Neustart ...\n", net_mode_text(st.net_mode));
    delay(300);
    ESP.restart();
  }
  net_reconnect();
  log_printf("Verbinde ... mit \"wifi\" nach einigen Sekunden den Stand und die Adresse abfragen.\n");
}

static void wifi_scan_poll() {
  if (!s_wifi_scan) return;
  std::vector<WifiNet> nets;
  bool failed = false;
  if (!net_web_scan_result(nets, failed)) return;
  s_wifi_scan = false;
  if (failed) {
    log_printf("WLAN-Suche fehlgeschlagen - bitte noch einmal versuchen.\n");
    return;
  }
  log_printf("%u WLAN-Netze gefunden:\n", (unsigned)nets.size());
  for (auto &n : nets) log_printf("  %4d dBm  %s  \"%s\"\n", n.rssi, n.secure ? "gesichert" : "offen    ", n.ssid.c_str());
  log_printf("Verbinden: wifi \"<Name>\" <Passwort>\n");
}

// ---- Befehl "perf": Tempo der Hauptschleife messen. Laeuft nur waehrend der Messung, kein Task, kein Heap. ----
bool g_perf_on = false;
namespace {
struct Perf {
  uint32_t end_ms, secs;
  int64_t t_loop, t_last;   // Beginn des Durchlaufs / letzte Marke (0 = Durchlauf noch nicht begonnen)
  uint32_t rest;            // Rest-Zeit des laufenden Durchlaufs
  uint32_t n;               // Durchlaeufe
  uint64_t sum[4];          // 0 = LVGL, 1 = Oberflaeche (ui_loop), 2 = Rest, 3 = ganzer Durchlauf ohne Pause (µs)
  uint32_t mx[4];
  uint32_t refr_n, refr_ms;   // LVGL: wie oft neu gezeichnet, Zeit dafuer
  uint64_t refr_px;           // ... und wie viele Bildpunkte
  lv_disp_drv_t *drv;
  void (*old_mon)(lv_disp_drv_t *, uint32_t, uint32_t);
} s_perf;

void perf_mon(lv_disp_drv_t *d, uint32_t ms, uint32_t px) {
  s_perf.refr_n++;
  s_perf.refr_ms += ms;
  s_perf.refr_px += px;
  if (s_perf.old_mon) s_perf.old_mon(d, ms, px);
}

void perf_add(int i, uint32_t us) {
  s_perf.sum[i] += us;
  if (us > s_perf.mx[i]) s_perf.mx[i] = us;
}

void perf_line(const char *name, int i) {
  Perf &p = s_perf;
  uint32_t avg = p.n ? (uint32_t)(p.sum[i] / p.n) : 0;
  uint32_t pct = p.sum[3] ? (uint32_t)(p.sum[i] * 100 / p.sum[3]) : 0;
  log_printf("  %-28s Mittel %3u.%03u ms   laengster %4u.%01u ms   Anteil %3u %%\n", name, (unsigned)(avg / 1000),
             (unsigned)(avg % 1000), (unsigned)(p.mx[i] / 1000), (unsigned)(p.mx[i] % 1000 / 100), (unsigned)pct);
}

void perf_done() {
  Perf &p = s_perf;
  g_perf_on = false;
  if (p.drv) p.drv->monitor_cb = p.old_mon;
  uint32_t ms = millis() - (p.end_ms - p.secs * 1000);
  if (!ms) ms = 1;
  log_printf("\nTempo der Hauptschleife, %u.%u s gemessen: %u Durchlaeufe (%u je Sekunde)\n", (unsigned)(ms / 1000),
             (unsigned)(ms % 1000 / 100), (unsigned)p.n, (unsigned)((uint64_t)p.n * 1000 / ms));
  perf_line("Durchlauf (ohne Pause)", 3);
  perf_line("LVGL (zeichnen, Timer)", 0);
  perf_line("Oberflaeche (ui_loop)", 1);
  perf_line("Rest (Netz, Regeln, ...)", 2);
  log_printf("  Auslastung der Schleife: %u %% (der Rest ist Pause)\n", (unsigned)(p.sum[3] / 10 / ms));
  if (p.drv)
    log_printf("  Bild neu gezeichnet: %u mal, %u.%02u Mio. Bildpunkte, %u ms Zeichenzeit\n", (unsigned)p.refr_n,
               (unsigned)(p.refr_px / 1000000), (unsigned)(p.refr_px % 1000000 / 10000), (unsigned)p.refr_ms);
  log_printf("  Zum Vergleichen: beide Firmwares auf derselben Seite, gleich lange, gleich bedienen.\n");
}

void perf_start(int secs) {
  if (g_perf_on) { log_printf("perf: Messung laeuft schon.\n"); return; }
  if (secs < 1) secs = 10;
  if (secs > 120) secs = 120;
  Perf &p = s_perf;
  memset(&p, 0, sizeof(p));
  p.secs = (uint32_t)secs;
  p.end_ms = millis() + p.secs * 1000;
  lv_disp_t *d = lv_disp_get_default();
  if (d && d->driver) {
    p.drv = d->driver;
    p.old_mon = d->driver->monitor_cb;
    d->driver->monitor_cb = perf_mon;
  }
  log_printf("perf: messe %d s - Ergebnis kommt von allein.\n", secs);
  g_perf_on = true;
}
}  // namespace

void debug_perf(uint8_t st) {
  Perf &p = s_perf;
  int64_t now = esp_timer_get_time();
  if (st == 0) {
    p.t_loop = p.t_last = now;
    p.rest = 0;
    return;
  }
  if (!p.t_loop) return;   // Messung mitten im Durchlauf gestartet: erst ab dem naechsten zaehlen
  uint32_t d = (uint32_t)(now - p.t_last);
  p.t_last = now;
  if (st == 1) perf_add(0, d);
  else if (st == 3) perf_add(1, d);
  else p.rest += d;
  if (st == 4) {
    perf_add(2, p.rest);
    perf_add(3, (uint32_t)(now - p.t_loop));
    p.n++;
    p.t_loop = 0;
    if ((int32_t)(millis() - p.end_ms) >= 0) perf_done();
  }
}

static void run(const char *cmd) {
  if (!strcmp(cmd, "debug") || !strcmp(cmd, "info") || !strcmp(cmd, "ram") || !strcmp(cmd, "status")) {
    print_info();
  } else if (!strcmp(cmd, "tasks")) {
    print_tasks();
  } else if (!strcmp(cmd, "boot")) {
    print_boot();
  } else if (!strcmp(cmd, "perf") || !strncmp(cmd, "perf ", 5)) {
    perf_start(atoi(cmd + 4));   // Tempo der Hauptschleife messen, ab Werk 10 s
  } else if (!strncmp(cmd, "ramspur a", 9) && (!strcmp(cmd + 9, "n") || !strcmp(cmd + 9, "us") ||
                                                   !strncmp(cmd + 9, "n ", 2) || !strncmp(cmd + 9, "us ", 3))) {
    bool on = cmd[9] == 'n';   // RAM-Spur fuer den naechsten Start vormerken bzw. zuruecknehmen (S3-Panels)
    int r = heaptrace_arm(on);
    if (r == 0)
      log_printf("RAM-Spur: in dieser Firmware nicht eingebaut (nur Release-Firmwares der ESP32-S3-Panels).\n");
    else if (r < 0)
      log_printf("RAM-Spur: Speicherfehler (NVS), nichts vorgemerkt.\n");
    else if (on)
      log_printf("RAM-Spur: beim naechsten Start einmal aufzeichnen. Jetzt 'reboot', nach etwa 1 min 'ramspur'.\n");
    else
      log_printf("RAM-Spur: Vormerkung entfernt.\n");
  } else if (!strncmp(cmd, "ramspur", 7)) {
    heaptrace_print(strstr(cmd, "alle") != nullptr, outf);   // S3-Panels, nach "ramspur an" + Neustart
  } else if (!strcmp(cmd, "report") || !strcmp(cmd, "bericht")) {
    write_report();   // RAM + Start-Verlauf + Task-Reserven als Datei auf die SD-Karte
#if WITH_VICTRON_CTL
  } else if (!strcmp(cmd, "vctl")) {
    vctl_print_debug();
#endif
#if WITH_VOTRONIC
  } else if (!strcmp(cmd, "votronic")) {
    votronic_print_debug();
#endif
#if WITH_SOFTUART
  } else if (!strcmp(cmd, "softuart")) {
    softuart_debug();   // Software-UARTs 20..23: Pins, Baud, Bytes, Rahmenfehler
#endif
#if WITH_GPS
  } else if (!strcmp(cmd, "gps")) {
    gps_debug();
#endif
#if WITH_VEHCAN
  } else if (!strcmp(cmd, "fahrzeug") || !strncmp(cmd, "fahrzeug ", 9) || !strcmp(cmd, "vehcan") || !strncmp(cmd, "vehcan ", 7)) {
    vehcan_debug(cmd + (cmd[0] == 'f' ? 8 : 6));   // Fahrzeug-CAN: Stand, Mitschnitt-Assistent
#endif
#if WITH_ALARM
  } else if (!strcmp(cmd, "alarm")) {
    alarm_debug();
#endif
#if WITH_WEATHER
  } else if (!strcmp(cmd, "wetter") || !strcmp(cmd, "weather")) {
    log_printf("%s", weather_debug().c_str());
#endif
#if WITH_MQTT_USER
  } else if (!strcmp(cmd, "mqttuser")) {
    mqtt_user_debug();
#endif
#if WITH_GXOUT
  } else if (!strncmp(cmd, "gxout", 5) && (!cmd[5] || cmd[5] == ' ')) {   // "gxout set {json}": Befehl wie vom GX (Test)
    const char *a = cmd + 5;
    while (*a == ' ') a++;
    gx_out_debug(a);
#endif
#if WITH_NBUS
  } else if (!strncmp(cmd, "masscombi", 9)) {   // Mastervolt Mass Combi (QRS232): Zustand, letzte Rohantworten; "masscombi mithoeren"
    const char *a = cmd + 9;
    while (*a == ' ') a++;
    masscombi_debug(a);
  } else if (!strcmp(cmd, "nbus")) {
    nbus_debug();
#endif
#if BMS_ECTIVE_ON
  } else if (!strcmp(cmd, "ective")) {   // ECTIVE/Olys/Antarion Solar: Diagnose des 39-Ziffern-Rahmens
    dbglog_set(true);
    log_printf("ECTIVE/Olys/Antarion-Diagnose: Debug-Log ist jetzt an.\n");
    log_printf("1) Regler unter \"Akkus\" von Hand als \"ECTIVE / Olys / Antarion Solar\" hinzufuegen\n");
    log_printf("   (beworbener Name oft \"Solar regulator\"; nur EINE BLE-Verbindung - Original-App schliessen).\n");
    log_printf("2) Das Panel verbindet alle 20 s kurz, schreibt \"OK\" an 2AF1 und liest den 39-stelligen\n");
    log_printf("   ASCII-Dezimalrahmen (Dienst 18F0, Notify 2AF0). Zur Kontrolle steht die Roh-Antwort als\n");
    log_printf("   \"ECTIVE <- <hex> (Ziffern: ...)\" im Log (\"log zeigen\" bzw. SD-Karte).\n");
    log_printf("3) Zeigt die Kachel falsche Werte: Hex-Zeile + die in der App angezeigten Werte einsenden.\n");
    log_printf("Debug-Log wieder aus mit \"log aus\".\n");
#endif
#if BMS_TBS_ON
  } else if (!strcmp(cmd, "tbs")) {   // Enerdrive ePRO / TBS: Diagnose Weg B (QuickLink)
    dbglog_set(true);
    log_printf("TBS/Enerdrive-Diagnose: Debug-Log ist jetzt an.\n");
    log_printf("Omnicharge Solar (Weg A): als \"Renogy Laderegler\" hinzufuegen - laeuft ueber den Renogy-Treiber.\n");
    log_printf("ePRO Plus / Expert Modular / Omnicharge2 / DC (Weg B ueber QuickLink-Dongle), BETA/ungetestet:\n");
    log_printf("1) Geraet unter \"Akkus\" von Hand als \"Enerdrive / TBS Dashboard\" hinzufuegen.\n");
    log_printf("2) Das Panel verbindet alle 20 s kurz, sendet NAME-Request + \"alles senden\" und wertet die\n");
    log_printf("   Live-PGNs aus. Zur Kontrolle steht die Roh-Antwort als \"TBS N Rahmen <- <hex>\" im Log.\n");
    log_printf("3) Zeigt die Kachel keine/falsche Werte: Hex-Zeile einsenden, am besten mit einem HCI-Snoop-\n");
    log_printf("   Mitschnitt der Original-App (Android-Entwickleroptionen) - siehe Wiki \"Akku Enerdrive/TBS\".\n");
    log_printf("Debug-Log wieder aus mit \"log aus\".\n");
#endif
#if WITH_IPIXEL
  } else if (!strcmp(cmd, "ipixel") || !strncmp(cmd, "ipixel ", 7)) {
    ipixel_debug(s_raw + 6);   // iPixel-LED-Anzeigen: Stand, suchen, Text/Datei senden, Rohbefehl
#endif
  } else if (!strcmp(cmd, "cibus") || !strncmp(cmd, "cibus ", 6)) {   // CI-BUS: Stand; "cibus suchen" = Geraet erkennen
#if WITH_CIBUS
    if (!strcmp(cmd, "cibus suchen") || !strcmp(cmd, "cibus scan")) {
      std::string e = cibus_scan_start();
      if (!e.empty()) {
        log_printf("CI-BUS erkennen: %s\n", e.c_str());
        return;
      }
      for (int i = 0; i < 80 && cibus_scanning(); i++) delay(50);
      log_printf("CI-BUS erkennen: %s\n", cibus_scan_result().c_str());
      return;
    }
    CiCfg c = cibus_cfg();
    static const char *const DEV[] = {"aus", "Thetford", "Dometic RC10 (Kompressor)", "Dometic RM/RML (Absorber)", "kein Kuehlschrank"};
    std::string st = cibus_status();
    log_printf("CI-BUS: %s, weitere 0x%02X (1 WR, 2 Solar, 4 Lader, 8 Klima Dometic, 16 Klima Truma), UART%d RX %d TX %d EN %d, Schalten %s, %s\n",
               DEV[c.dev <= CI_DEV_MAX ? c.dev : 0], c.ext, c.uart, c.rx, c.tx, c.en, c.ctl ? "erlaubt" : "aus",
               c.dev == CI_OFF ? "-" : st.empty() ? "laeuft" : st.c_str());
    std::string r = dometic_ci_info();
    if (!r.empty()) log_printf("  %s\n", r.c_str());
    log_printf("  Mithoeren: mitschnitt lin <rx> 19200 (Diagnose-Seite: CI-BUS) | Geraet erkennen: cibus suchen\n");
#else
    log_printf("CI-BUS ist in dieser Firmware nicht enthalten\n");
#endif
#if WITH_CC1101
  } else if (!strcmp(cmd, "cc1101")) {
    cc1101_debug();
  } else if (!strcmp(cmd, "canfd")) {   // CAN FD (MCP2518FD): Stand, Zaehler, Anschluss
#if WITH_CANFD
    canfd_debug("");
#else
    log_printf("CAN FD ist in dieser Firmware nicht enthalten (nur mit Schalter WITH_CANFD beim Selbstbauen)\n");
#endif
#endif
#if WITH_MODEM
  } else if (!strcmp(cmd, "modem")) {
    modem_debug();
#endif
#if WITH_MESHTASTIC
  } else if (!strcmp(cmd, "mesh")) {
    mesh_debug();
  } else if (!strncmp(cmd, "mesh ", 5)) {   // mesh <Text> = Testnachricht an das eingestellte Ziel
    std::string err;
    log_printf(mesh_send(cmd + 5, "", -1, &err) ? "Meshtastic: in der Warteschlange\n" : "Meshtastic: %s\n", err.c_str());
#endif
#if WITH_RS485
  } else if (!strcmp(cmd, "rs485")) {
    rs485_print_debug();
#endif
#if BOARD_DIO
  } else if (!strcmp(cmd, "dio")) {   // Ein-/Ausgaenge an der Schraubklemme (Waveshare 4.3B)
    for (int i = 0; i < board_dio_count(); i++) {
      int v = board_di_read(i);
      log_printf("DI%d: %s   DO%d: %s\n", i, v < 0 ? "nicht lesbar" : v ? "angesteuert" : "aus", i,
                 board_do_get(i) ? "ein" : "aus");
    }
  } else if (!strncmp(cmd, "do ", 3)) {   // "do 0 ein" / "do 1 aus"
    int i = atoi(cmd + 3);
    bool on = strstr(cmd + 3, "ein") || strstr(cmd + 3, " on");
    board_do_set(i, on);
    log_printf("DO%d %s\n", i, on ? "ein" : "aus");
#endif
#if WITH_CAN
  } else if (!strncmp(cmd, "masterbus", 9)) {   // Mastervolt MasterBus: Geraete, Felder, Werte ("masterbus neu" loescht die Zuordnung)
    const char *a = cmd + 9;
    while (*a == ' ') a++;
    masterbus_debug(a);
  } else if (!strncmp(cmd, "swift", 5) && (cmd[5] == 0 || cmd[5] == ' ')) {
    // Swift/Sterling-Wohnwagen am CAN-Bus: Rohdaten, "swift mit [alle] [s]" Mitschnitt, "swift schalte <1-5>"
    swiftcan_cmd(cmd + 5);
  } else if (!strcmp(cmd, "can")) {   // CAN-Bus: Stand und (falls an) die letzten Nachrichten
    CanStatus s = can_status();
    CanConfig c = can_config();
    log_printf("CAN: %s, %lu kbit/s%s, empfangen %lu, gesendet %lu, verloren %lu, Sendefehler %lu, Busfehler %lu\n",
               s.state.c_str(), (unsigned long)(c.bitrate / 1000),
               c.listen_only ? " (nur mithoeren)" : c.inv_reply ? " (Panel antwortet, 0x305 jede Sekunde)" : "",
               (unsigned long)s.rx, (unsigned long)s.tx, (unsigned long)s.rx_lost, (unsigned long)s.tx_failed,
               (unsigned long)s.bus_errors);
    for (auto &f : can_recent()) log_printf("  %s\n", can_frame_text(f).c_str());
  } else if (!strcmp(cmd, "can mit") || !strcmp(cmd, "can mon")) {   // Mitschnitt der letzten 16 Nachrichten an
    can_monitor(true);
    log_printf("CAN-Mitschnitt an (\"can\" zeigt, \"can stop\" beendet)\n");
  } else if (!strcmp(cmd, "can stop")) {
    can_monitor(false);
    log_printf("CAN-Mitschnitt aus\n");
  } else if (!strncmp(cmd, "inetxcan", 8) && (cmd[8] == 0 || cmd[8] == ' ')) {
    // Truma iNet X über CAN: Stand/Test. "inetxcan" zeigt, "inetxcan on|off",
    // "inetxcan mode listen|client|master", "inetxcan tx on|off", "inetxcan auto on|off",
    // "inetxcan sa <Adresse>", "inetxcan name <16 Hex>|auto",
    // "inetxcan write <Thema> <Parameter> <Wert|on|off> [Ziel-hex]"
    const char *a = cmd + 8;
    while (*a == ' ') a++;
    InetxCanStatus s = inetx_can_status();
    if (!s.available) {
      log_printf("iNet X (CAN): nicht in dieser Firmware (WITH_TRUMA_INETX_CAN/WITH_CAN)\n");
    } else if (!*a) {
      InetxCanConfig c = inetx_can_config();
      log_printf("iNet X (CAN): %s\n", s.state.c_str());
      log_printf("  Betriebsart %s, Senden %s, Bitrate %lu kbit/s (auto %s)\n", inetx_can_mode_name(s.mode),
                 s.tx_allowed ? "erlaubt" : "aus", (unsigned long)(s.bitrate / 1000), c.auto_bitrate ? "an" : "aus");
      log_printf("  eigene Adresse %u%s, NAME %08lX%08lX%s\n", s.sa, s.sa_ok ? "" : " (noch nicht bestätigt)",
                 (unsigned long)(c.name >> 32), (unsigned long)(c.name & 0xFFFFFFFF), c.name ? "" : " (automatisch)");
      if (s.pv_maj == 0xFFFF) log_printf("  Broker %s%s, Protokollversion noch nicht ausgehandelt\n",
                                         s.broker_alive ? "da" : s.broker_seen ? "verstummt" : "nicht gesehen",
                                         s.broker_missing ? " (andere Geräte senden Lebenszeichen – ohne iNet-Box läuft kein Broker)" : "");
      else log_printf("  Broker %s, Protokollversion %u.%u%s\n", s.broker_alive ? "da" : "verstummt", s.pv_maj, s.pv_min,
                      s.incompatible ? " (zu neu)" : "");
      log_printf("  angemeldet %s 0x%04X, IPC-Rahmen %lu, Geräte %u, Lebenszeichen von:", s.registered ? "ja" : "nein",
                 s.my_addr, (unsigned long)s.ipc_frames, (unsigned)s.devices.size());
      for (uint8_t p : s.hb_peers) log_printf(" %u", p);
      log_printf("\n");
      for (auto &e : s.events) log_printf("  · %s\n", e.c_str());
      for (auto &p : s.params)
        log_printf("  0x%04X %s.%s = %.2f%s\n", p.src, p.tn.c_str(), p.pn.c_str(), p.value, p.is_switch ? " [Schalter]" : "");
    } else if (!strncmp(a, "sa ", 3)) {
      long v = strtol(a + 3, nullptr, 0);
      if (v < 1 || v > 253 || v == 68) {
        log_printf("Adresse 1–253 (nicht 68 = Broker), z. B. 234 wie das Truma-Diagnosegerät oder 128–247 frei\n");
      } else {
        InetxCanConfig c = inetx_can_config();
        c.sa = (uint8_t)v;
        inetx_can_set_config(c);
        log_printf("iNet X (CAN): eigene Adresse %ld (Adressanspruch wird neu gesendet)\n", v);
      }
    } else if (!strncmp(a, "name ", 5)) {
      InetxCanConfig c = inetx_can_config();
      if (!strcmp(a + 5, "auto")) c.name = 0;
      else c.name = strtoull(a + 5, nullptr, 16);
      inetx_can_set_config(c);
      log_printf("iNet X (CAN): NAME %s\n", c.name ? "gesetzt" : "automatisch");
    } else if (!strcmp(a, "on") || !strcmp(a, "off")) {
      InetxCanConfig c = inetx_can_config();
      c.on = !strcmp(a, "on");
      inetx_can_set_config(c);
      log_printf("iNet X (CAN): %s\n", c.on ? "an" : "aus");
    } else if (!strncmp(a, "mode", 4) && (a[4] == 0 || a[4] == ' ')) {
      const char *m = a + 4;
      while (*m == ' ') m++;
      InetxCanConfig c = inetx_can_config();
      int nm = -1;
      if (!strcmp(m, "listen") || !strcmp(m, "mithoeren")) nm = INETX_CAN_LISTEN;
      else if (!strcmp(m, "client") || !strcmp(m, "teilnehmer")) nm = INETX_CAN_CLIENT;
      else if (!strcmp(m, "master")) nm = INETX_CAN_MASTER;
      if (nm < 0) {
        log_printf("Betriebsart: listen | client | master (aktuell %s)\n", inetx_can_mode_name(c.mode));
      } else {
        c.mode = (uint8_t)nm;
        inetx_can_set_config(c);
        log_printf("iNet X (CAN): Betriebsart %s%s\n", inetx_can_mode_name(c.mode),
                   c.mode != INETX_CAN_LISTEN && !c.tx_allowed ? " (zum Senden noch 'inetxcan tx on')" : "");
      }
    } else if (!strcmp(a, "tx on") || !strcmp(a, "tx off")) {
      InetxCanConfig c = inetx_can_config();
      c.tx_allowed = !strcmp(a, "tx on");
      inetx_can_set_config(c);
      log_printf("iNet X (CAN): Senden %s\n", c.tx_allowed ? "erlaubt" : "aus");
    } else if (!strcmp(a, "auto on") || !strcmp(a, "auto off")) {
      InetxCanConfig c = inetx_can_config();
      c.auto_bitrate = !strcmp(a, "auto on");
      inetx_can_set_config(c);
      log_printf("iNet X (CAN): Bitrate-Autoerkennung %s\n", c.auto_bitrate ? "an" : "aus");
    } else if (!strncmp(a, "write ", 6)) {
      char tn[24] = {0}, pn[24] = {0}, val[16] = {0};
      unsigned dest = 0;
      int got = sscanf(a + 6, "%23s %23s %15s %x", tn, pn, val, &dest);
      if (got < 3) {
        log_printf("Nutzung: inetxcan write <Thema> <Parameter> <Wert|on|off> [Ziel-hex]\n");
      } else {
        bool is_bool = !strcmp(val, "on") || !strcmp(val, "off");
        int32_t v = is_bool ? (!strcmp(val, "on") ? 1 : 0) : atoi(val);
        std::string err;
        bool ok = inetx_can_write(tn, pn, v, is_bool, (uint16_t)dest, &err);
        log_printf("iNet X (CAN) schreiben %s.%s = %s -> %s%s\n", tn, pn, val, ok ? "gesendet" : "FEHLER",
                   ok ? "" : (" (" + err + ")").c_str());
      }
    } else {
      log_printf("inetxcan: on|off | mode listen|client|master | tx on|off | auto on|off | sa <Adresse> | name <16 Hex>|auto | write <Thema> <Parameter> <Wert|on|off> [Ziel-hex]\n");
    }
#endif
  } else if (!strcmp(cmd, "sockets")) {   // belegte lwIP-Sockets (Vorrat ist klein, z. B. 16 fuer alles)
    int used = 0;
    std::string t = debug_sockets(&used, nullptr, nullptr, true);
    log_printf("%s%d von %d Sockets belegt\n", t.c_str(), used, CONFIG_LWIP_MAX_SOCKETS);
  } else if (!strcmp(cmd, "log on") || !strcmp(cmd, "log an")) {   // Debug-Log (SD-Karte) seriell schalten
    dbglog_set(true);
    log_printf("Debug-Log an%s\n", dbglog_dir().empty() ? " (noch keine SD-Karte/Ordner – nur Ringpuffer)" : "");
  } else if (!strcmp(cmd, "log off") || !strcmp(cmd, "log aus")) {
    dbglog_set(false);
    log_printf("Debug-Log aus\n");
  } else if (!strcmp(cmd, "log")) {
    log_printf("Debug-Log %s, Ordner %s, Datei %s, %lu Zeichen verloren\n", dbglog_on() ? "an" : "aus",
               dbglog_dir().empty() ? "-" : dbglog_dir().c_str(), dbglog_current().empty() ? "-" : dbglog_current().c_str(),
               (unsigned long)dbglog_lost());
    for (auto &f : dbglog_files()) log_printf("  %s  %ld Byte\n", f.name.c_str(), f.size);
  } else if (!strcmp(cmd, "log zeigen") || !strcmp(cmd, "log show")) {   // letzte 8 KB des Ringpuffers
    std::string r = dbglog_ring();
    if (r.size() > 8192) r = r.substr(r.size() - 8192);
    for (size_t i = 0; i < r.size(); i += 256) {   // in Stuecken, damit die Ausgabe nicht abreisst
      log_printf("%s", r.substr(i, 256).c_str());
      delay(2);
    }
    log_printf("\n----- Ende (%u Zeichen) -----\n", (unsigned)r.size());
  } else if (!strcmp(cmd, "ble")) {
    log_printf("Zaehle Bluetooth-Geraete 20 s lang ...\n");
    truma_ble_census(20);
#if WITH_HYMER
  } else if (!strcmp(cmd, "hobby")) {
    hobby_print_debug();
  } else if (!strcmp(cmd, "hymer")) {
    hymer_print_debug();
#endif
#if !(defined(BOARD_P4) && BOARD_P4) && !BOARD_CROWPANEL146 && !BOARD_FN28
  } else if (!strcmp(cmd, "lcd") || !strncmp(cmd, "lcd ", 4)) {   // Display-Timing (Flackern), board.cpp
    board_lcd_cmd(cmd + 3);
#endif
#if !BOARD_P4 && !BOARD_CROWPANEL146 && !BOARD_FN28 && !EXIO_CH422G && !BOARD_EC7S3
  } else if (!strcmp(cmd, "exio") || !strncmp(cmd, "exio ", 5)) {   // Waveshare 7B: Hilfs-Chip CH32V003 (Panel/Licht)
    board_exio_debug(cmd[4] ? cmd + 5 : "");
#endif
#if BOARD_CROWPANEL146
  } else if (!strcmp(cmd, "touch")) {
    log_printf("Touch: 20 s lang Rohwerte und Gesten ausgeben - jetzt wischen/tippen\n");
    board_touch_debug(20000);
#endif
#if WITH_SCREENSHOT
  } else if (!strcmp(cmd, "screenshot")) {
    send_screenshot();
#endif
#if HAS_C6
  } else if (!strcmp(cmd, "c6update")) {
    std::string err;   // eigener Task (c6_update.cpp), blockiert die Konsole nicht mehr
    if (c6_update_start(false, err)) log_printf("Funkchip-Update: lade %s ... Panel startet danach neu.\n", hostedGetUpdateURL());
    else log_printf("Funkchip-Update nicht moeglich: %s\n", err.c_str());
  } else if (!strcmp(cmd, "smtest")) {
    sm_selftest();
  } else if (!strcmp(cmd, "c6datei")) {
    std::string err;
    if (c6_update_start(true, err)) log_printf("Funkchip-Update aus /sd/c6.bin laeuft – Panel startet danach neu.\n");
    else log_printf("Nicht moeglich: %s\n", err.c_str());
  } else if (!strcmp(cmd, "c6soc")) {
    std::string err;   // unsere Firmware (BLE-Vorfilter + abschaltbares BT) aus dem GitHub-Release, ohne SD
    if (c6_update_soc(err)) log_printf("Funkchip-Update: lade unsere c6.bin aus dem Release ... Panel startet danach neu.\n");
    else log_printf("Funkchip-Update nicht moeglich: %s\n", err.c_str());
  } else if (!strncmp(cmd, "c6filter", 8) && (cmd[8] == 0 || cmd[8] == ' ')) {
    // c6filter | c6filter aus | c6filter an – Bluetooth-Vorfilter im C6 (nur mit eigener C6-Firmware); aus/an gilt
    // bis zum Neustart (zum Vergleichen: kommen ohne Filter mehr Werte an?)
    const char *a = cmd[8] ? cmd + 9 : "";
    if (!strcmp(a, "aus")) c6f_set_user_off(true);
    else if (!strcmp(a, "an")) c6f_set_user_off(false);
    log_printf("%s\n", c6f_status().c_str());
    uint32_t fr = 0, lb = 0;
    if (c6f_heap(fr, lb)) log_printf("Funkchip: intern frei %u Byte, groesster Block %u Byte\n", (unsigned)fr, (unsigned)lb);
    log_printf("Bluetooth-Scan: %s\n", truma_scan_status().c_str());
#endif
  } else if (!strncmp(cmd, "btmod", 5) && (cmd[5] == 0 || cmd[5] == ' ')) {
    // btmod | btmod debug 0/1/2 – externes BT-Modul: Stand; Diagnose des Moduls (1 bis zu dessen Neustart, 2 dauerhaft,
    // 0 aus) – seine Zeilen erscheinen hier im Log als "BT-Modul: …"
    const char *a = cmd[5] ? cmd + 6 : "";
    if (!strncmp(a, "debug", 5)) btmod_debug(atoi(a + 5));
    log_printf("%s\n", btmod_status().c_str());
#if WITH_BTMOD_UPDATE
  } else if (!strncmp(cmd, "btmodupd", 8) && (cmd[8] == 0 || cmd[8] == ' ')) {
    // btmodupd | btmodupd sd – Firmware des BT-Moduls ueber das Kabel aufspielen (Internet bzw. /sd/btmod.bin)
    const char *a = cmd[8] ? cmd + 9 : "";
    int src = !strcmp(a, "sd") ? 1 : 0;
    std::string err;
    if (btmod_update_start(src, err)) log_printf("BT-Modul-Update laeuft (%s) ...\n", src ? "SD-Datei" : "Internet");
    else log_printf("BT-Modul-Update nicht moeglich: %s\n", err.c_str());
#endif
#if WITH_PANEL_UPDATE
  } else if (!strncmp(cmd, "panelupd", 8) && (cmd[8] == 0 || cmd[8] == ' ')) {
    // panelupd | panelupd check – Panel-Firmware aus dem Internet aktualisieren bzw. nur nach neuer Version schauen
    const char *a = cmd[8] ? cmd + 9 : "";
    if (!strcmp(a, "check")) {
      panel_update_check_now();
      log_printf("Online-Pruefung angestossen ...\n");
    } else {
      PanelUpdInfo pu = panel_update_get();
      if (!pu.online.empty()) log_printf("Online: %s (eigene %s)%s\n", pu.online.c_str(), FW_VERSION, pu.avail ? " – Update verfuegbar" : "");
      std::string err;
      if (panel_update_start(err)) log_printf("Suche nach neuer Panel-Firmware ... (nur eine neuere Version wird installiert, danach Neustart)\n");
      else log_printf("Panel-Update nicht moeglich: %s\n", err.c_str());
    }
#endif
#if WITH_H2_UPDATE
  } else if (!strncmp(cmd, "h2upd", 5) && (cmd[5] == 0 || cmd[5] == ' ')) {
    // h2upd | h2upd check | h2upd status | h2upd sd – Zigbee-Funkmodul (H2) ueber das Kabel aktualisieren bzw. nur pruefen
    const char *a = cmd[5] ? cmd + 6 : "";
    if (!strcmp(a, "check")) {
      h2_update_check_now();
      log_printf("H2-Online-Pruefung angestossen ...\n");
    } else if (!strcmp(a, "sd force")) {
      // TEST: beide SD-Abbilder erzwungen senden (ohne Versionscheck) – fuer den Entwicklungstest
      std::string err;
      if (h2_update_force_sd(err)) log_printf("H2-TEST: beide SD-Abbilder werden erzwungen gesendet ... (etwa zwei Minuten)\n");
      else log_printf("H2-Test nicht moeglich: %s\n", err.c_str());
    } else {
      H2UpdInfo hu = h2_update_get();
      log_printf("Zigbee: %s%s, BT: %s%s\n", hu.zb_run.empty() ? "?" : hu.zb_run.c_str(),
                 hu.zb_avail ? (" -> " + hu.zb_new).c_str() : "", hu.bt_run.empty() ? "?" : hu.bt_run.c_str(),
                 hu.bt_avail ? (" -> " + hu.bt_new).c_str() : "");
      static const char *const ST[] = {"Leerlauf", "laeuft", "fertig", "Fehler"};
      log_printf("Stand: %s%s%s, online %s\n", ST[hu.state & 3], hu.msg.empty() ? "" : " – ", hu.msg.c_str(),
                 hu.checked ? "geprueft" : "noch nicht geprueft");
      std::string err;
      if (a[0] && strcmp(a, "sd")) {   // "h2upd status" und alles Unbekannte: nur anzeigen, NICHT starten
        if (strcmp(a, "status")) log_printf("Befehle: h2upd (starten) | h2upd sd | h2upd check | h2upd status\n");
      } else if (h2_update_start(!strcmp(a, "sd") ? 1 : 0, err)) log_printf("H2-Update laeuft ... (etwa zwei Minuten)\n");
      else log_printf("H2-Update nicht moeglich: %s\n", err.c_str());
    }
#endif
#if WITH_ZB_DIRECT
  } else if (!strncmp(cmd, "zb", 2) && (cmd[2] == 0 || cmd[2] == ' ')) {
    zbd_debug(cmd + 2);   // zb | zb list | zb permit [s] | zb refresh | zb trace | zb diag | zb raw {"c":…}
#endif
  } else if (!strcmp(cmd, "rules") || !strcmp(cmd, "regeln")) {
    rules_debug();
#if WITH_NOTIFY
  } else if (!strcmp(cmd, "notify") || !strcmp(cmd, "ntfy")) {
    notify_debug();
#endif
  } else if (!strncmp(cmd, "inetbox fan ", 12)) {   // Test: Geblaesewert roh an die Box
    inetbox_debug_fan((uint16_t)atoi(cmd + 12));
  } else if (!strcmp(cmd, "inetbox")) {   // Truma iNet Box: alle Werte der Box roh (z. B. Lueften suchen)
    inetbox_debug();
#if WITH_LIN_SNIFF
  } else if (!strcmp(cmd, "lin") || !strncmp(cmd, "lin ", 4)) {   // LIN-Mitschnitt am CP Plus (lin_sniff.h)
    lin_sniff_cmd(cmd + 3);
#endif
#if WITH_BUS_SNIFF
  } else if (!strcmp(cmd, "mitschnitt") || !strncmp(cmd, "mitschnitt ", 11) || !strcmp(cmd, "sniff") || !strncmp(cmd, "sniff ", 6)) {
    bus_sniff_cmd(cmd + (cmd[0] == 'm' ? 10 : 5));   // CAN/LIN/RS485/NMEA: nur Aenderungen (Diagnose-Seite)
#endif
#if WITH_CAN_BRIDGE
  } else if (!strcmp(cmd, "canbruecke") || !strncmp(cmd, "canbruecke ", 11) || !strcmp(cmd, "canbridge") || !strncmp(cmd, "canbridge ", 10)) {
    can_bridge_cmd(cmd + (cmd[3] == 'b' && cmd[4] == 'r' && cmd[5] == 'u' ? 10 : 9));   // zwei CAN-Anschluesse, zeigt die Richtung
#endif
#if WITH_ARS_SNIFF
  } else if (!strcmp(cmd, "ars") || !strncmp(cmd, "ars ", 4)) {   // ArSilicii-Mitschnitt am TTK-Bus (ars_sniff.h)
    ars_sniff_cmd(cmd + 3);
#endif
  } else if (!strcmp(cmd, "renogy scan")) {   // Renogy: Registerbereiche roh ins Debug-Log (Powerstation zuordnen)
    bms_renogy_scan();
#if WITH_WIFI2
  } else if (!strcmp(cmd, "wifi2") || !strncmp(cmd, "wifi2 ", 6) || !strcmp(cmd, "wlan2") || !strncmp(cmd, "wlan2 ", 6)) {
    wifi2_cmd(s_raw + 5);
#endif
  } else if (!strcmp(cmd, "wifi") || !strncmp(cmd, "wifi ", 5) || !strcmp(cmd, "wlan") || !strncmp(cmd, "wlan ", 5)) {
    wifi_cmd(s_raw + 4);   // wie getippt (Gross-/Kleinschreibung von WLAN-Name und Passwort bleibt)
  } else if (!strcmp(cmd, "webpw")) {
    web_password_reset();
    log_printf("Zugangspasswort der Weboberflaeche ist wieder \"panelsat\" - beim naechsten Oeffnen ein neues festlegen.\n");
  } else if (!strcmp(cmd, "reboot") || !strcmp(cmd, "neustart")) {
    log_printf("Neustart ...\n");
    delay(200);
    ESP.restart();
  } else if (!strcmp(cmd, "help") || !strcmp(cmd, "?") || !strcmp(cmd, "hilfe")) {
    log_printf("Befehle: debug (bzw. info/ram/status), tasks, boot, perf [Sekunden] (Tempo messen), report (Diagnose auf SD-Karte), ramspur [an|aus|alle], ble%s%s%s, btmod [debug 0|1|2], wifi (WLAN einrichten, \"wifi ?\" zeigt wie), webpw (Web-Passwort zuruecksetzen), reboot, help%s%s%s%s%s%s%s%s%s%s%s\n",
               WITH_VOTRONIC ? ", votronic" : "", WITH_GPS ? ", gps" : "", WITH_VEHCAN ? ", fahrzeug (Fahrzeug-CAN)" : "", WITH_CIBUS ? ", cibus" : "", WITH_WEATHER ? ", wetter" : "", WITH_CC1101 ? ", cc1101" : "", WITH_CANFD ? ", canfd" : "", WITH_MESHTASTIC ? ", mesh [Text]" : "", WITH_MODEM ? ", modem" : "", WITH_HYMER ? ", hymer" : "", WITH_HOBBY ? ", hobby" : "", WITH_SCREENSHOT ? ", screenshot (tools/screenshot.py)" : "",
               HAS_C6 ? ", c6update (Funkchip-Original aus dem Internet), c6soc (unsere Funkchip-Firmware aus dem Release), c6datei (aus /sd/c6.bin), c6filter [aus|an]" : "",
               WITH_NOTIFY ? ", notify (Benachrichtigungen)" : "");
    if (WITH_SOFTUART) log_printf("Software-UART: softuart (UART 20..23: Pins, Baud, empfangene Bytes, Rahmenfehler)\n");
    if (WITH_GXOUT) log_printf("Panel-Werte an den Victron GX (Beta): gxout (Zustand, gesendete Werte, Befehle vom GX); gxout set {\"id\":\"s1\",\"s\":1} (Befehl testen)\n");
#if WITH_BTMOD_UPDATE
    log_printf("BT-Modul-Firmware: btmodupd (aus dem Internet), btmodupd sd (aus /sd/btmod.bin)\n");
#endif
#if WITH_PANEL_UPDATE
    log_printf("Panel-Firmware online: panelupd (jetzt aktualisieren), panelupd check (nach neuer Version schauen)\n");
#endif
#if WITH_H2_UPDATE
    log_printf("Funkmodul (H2) online: h2upd (beide Programme aktualisieren), h2upd sd (aus SD-Dateien), h2upd check (pruefen), h2upd sd force (TEST: erzwungen aus SD)\n");
#endif
    if (WITH_TRUMA_INETBOX) log_printf("Truma iNet Box: inetbox (alle Werte der Box roh)\n");
#if WITH_LIN_SNIFF
    log_printf("LIN-Bus (CP Plus): lin, lin assistent [still] [alles], lin mitschnitt [still] [alles], lin stop\n");
#endif
#if WITH_ARS_SNIFF
    log_printf("ArSilicii (TTK-Bus): ars, ars assistent, ars mitschnitt [roh], ars stop; Werte: rs485\n");
#endif
#if WITH_BUS_SNIFF
    log_printf("Bus-Mitschnitt (Diagnose-Seite): mitschnitt can [kbit]%s | lin <rx> [baud] | rs485 <rx> [baud] [8e1] | nmea <rx> [baud] | stop\n", WITH_CANFD ? " | canfd" : "");
#if WITH_CAN_BRIDGE
    log_printf("CAN-Bruecke (zwei Anschluesse, zeigt wer was sendet): canbruecke start <TX A> <RX A> <TX B> <RX B> [kbit] | canbruecke | canbruecke log neu|alle|aus | canbruecke stop\n");
#endif
#endif
    if (WITH_BMS) log_printf("Renogy: renogy scan (Register des verbundenen Renogy-Geraets roh ins Log)\n");
#if !(defined(BOARD_P4) && BOARD_P4) && !BOARD_CROWPANEL146 && !BOARD_FN28
    log_printf("Display: lcd (Stand), lcd takt 14, lcd puffer 20, lcd sync pclk 0, lcd speichern, lcd zurueck\n");
#endif
#if WITH_ZB_DIRECT
    log_printf("Zigbee-Modul: zb (Stand), zb list, zb permit [Sekunden], zb refresh, zb trace, zb diag, zb raw {\"c\":\"info\"}\n");
#endif
  } else {
    log_printf("Unbekannter Befehl \"%s\" - help zeigt die Befehle\n", cmd);
  }
}

static void feed(char c) {
  if (c == '\r' || c == '\n') {
    if (s_len) {
      s_line[s_len] = 0;
      s_raw[s_len] = 0;
      s_len = 0;
#if WITH_LIN_SNIFF
      if (lin_sniff_line(s_line)) return;   // Antwort an den Mitschnitt-Assistenten (0..3)
#endif
#if WITH_ARS_SNIFF
      if (ars_sniff_line(s_line)) return;   // Antwort an den ArSilicii-Assistenten (0..3)
#endif
      run(s_line);
    }
  } else if (s_len < sizeof(s_line) - 1 && (uint8_t)c >= ' ') {
    s_raw[s_len] = c;
    s_line[s_len++] = tolower((unsigned char)c);
  }
}

void debug_poll() {
  uint8_t b[16];
  while (usb_serial_jtag_ll_rxfifo_data_available()) {
    uint32_t n = usb_serial_jtag_ll_read_rxfifo(b, sizeof(b));
    if (!n) break;
    s_src = 0;
    for (uint32_t i = 0; i < n; i++) feed((char)b[i]);
  }
  while (Serial.available()) {
    s_src = 1;
    feed((char)Serial.read());
  }   // UART0 (Stiftleiste / USB-Seriell-Wandler)
  wifi_scan_poll();
#if WITH_LIN_SNIFF
  lin_sniff_poll();
#endif
#if WITH_ARS_SNIFF
  ars_sniff_poll();
#endif
#if WITH_BUS_SNIFF
  bus_sniff_poll();
#endif
  // Debug-Log an: einmal gut 60 s nach dem Start (WLAN, MQTT, Bluetooth laufen dann) Startschritte und Tasks ins Log –
  // zeigt ohne serielles Kabel, wohin der interne RAM geht (Issue #9). Spaeter eingeschaltet: einmal danach.
  static bool s_mem_done = false, s_was_on = false;
  bool on = dbglog_on();
  if (on && !s_was_on) s_mem_done = false;
  s_was_on = on;
  if (on && !s_mem_done && millis() > 65000) {   // nach der Marke "nach 60 s" (main.cpp)
    s_mem_done = true;
    std::string txt;
    s_sink = &txt;
    print_boot();
    print_tasks();
    s_sink = nullptr;
    dbglog_text(txt);
  }
}
