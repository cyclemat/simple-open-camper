// Simple Open Camper (S.O.C.) fuer Waveshare ESP32-S3-Touch-LCD-7B
// Steuert Zigbee2MQTT-Geraete direkt per MQTT; Layout per Web-Editor (http://<panel>/)
#include <Arduino.h>
#include <LittleFS.h>
#include <lvgl.h>

#include "app.h"
#include "rules.h"
#include "notify.h"
#include "app_config.h"
#include "esp_heap_caps.h"
#include "esp_heap_caps_init.h"
#include "esp_task_wdt.h"
#include "mbedtls/platform.h"
#include "board.h"
#include "layout.h"
#include "net.h"
#include "panel_update.h"
#include "h2_update.h"
#include "settings.h"
#include "ui/ui.h"
#include "web_server.h"
#include "z2m.h"
#include "mqtt_broker.h"
#include "truma.h"
#include "victron.h"
#include "cerbo.h"
#include "gx_find.h"
#include "bms.h"
#include "panelsat.h"
#include "mqtt_disco.h"
#include "mqtt_user.h"
#include "gx_out.h"
#include "ha_link.h"
#include "mopeka.h"
#include "truma_cpplus.h"
#include "lin_heat.h"
#include "cibus.h"
#include "truma_inetx.h"
#include "truma_inetx_can.h"
#include "truma_inetbox.h"
#include "hymer.h"
#include "hobby.h"
#include "votronic.h"
#include "freshjet.h"
#include "gree.h"
#include "carawater.h"
#include "ipixel.h"
#include "lippert.h"
#include "rvc.h"
#include "swiftcan.h"
#include "masterbus.h"
#include "n2k.h"
#include "cbe.h"
#include "wsens.h"
#include "seelevel.h"
#include "blesens.h"
#include "starlink.h"
#include "panel_info.h"
#include "gps.h"
#include "alarm.h"
#include "weather.h"
#include "nbus.h"
#include "masscombi.h"
#include "cc1101.h"
#include "canfd.h"   // CAN FD ueber MCP2518FD (nur mit Schalter WITH_CANFD)
#include "meshtastic.h"
#include "modem.h"
#include "rs485.h"
#include "can.h"
#include "vehcan.h"
#include "level.h"
#include "audio.h"
#include "shelly_ble.h"
#include "alde.h"
#include "sdcard.h"
#include "user_icons.h"
#include "splash.h"
#include "debug_cmd.h"
#include "heaptrace.h"
#include "zb_direct.h"
#include "dbglog.h"
#include "tailscale.h"
#include "fs_migrate.h"
#include "headless.h"
#include "pswitch.h"

static void apply_settings_event(Settings *st) {
  Settings old = settings_copy();
  bool mqtt_changed = old.mqtt_host != st->mqtt_host || old.mqtt_port != st->mqtt_port || old.mqtt_user != st->mqtt_user ||
                      old.mqtt_pass != st->mqtt_pass || old.mqtt_base != st->mqtt_base;
  bool tz_changed = old.tz != st->tz;
  bool restart = old.net_mode != st->net_mode || old.ap_ssid != st->ap_ssid || old.ap_pass != st->ap_pass ||
                 old.ap_channel != st->ap_channel || old.hostname != st->hostname;
  mqtt_changed |= old.mqtt_auto != st->mqtt_auto || old.mqtt_on != st->mqtt_on;
  // Eingebauter Broker an/aus bzw. andere Anmeldung: Panel verbindet sich neu (mit sich selbst bzw. dem alten Broker)
  mqtt_changed |= old.broker_on != st->broker_on || old.broker_user != st->broker_user || old.broker_pass != st->broker_pass;
  bool inetx_off = (old.ble_protos & BLE_P_INETX) && !(st->ble_protos & BLE_P_INETX);
  bool hymer_off = (old.ble_protos & BLE_P_HYMER) && !(st->ble_protos & BLE_P_HYMER);
  bool inetbox_off = (old.ble_protos & BLE_P_INETBOX) && !(st->ble_protos & BLE_P_INETBOX);
  settings_apply(*st);
  if (inetx_off) inetx_disconnect();
  if (hymer_off) hymer_disconnect();
  if (inetbox_off) inetbox_disconnect();
  if (restart) {
    // Betriebsart/Panel-WLAN wirken erst nach Neustart; Antwort an den Browser ist bereits raus
    delay(800);
    ESP.restart();
  }
  board_set_backlight(st->brightness);
  if (tz_changed) configTzTime(st->tz.c_str(), "pool.ntp.org", "time.google.com");
  broker_apply();
  if (mqtt_changed) z2m_restart();
  ui_settings_changed();
}

static void handle_events() {
  AppEvent ev;
  while (app_poll(ev)) {
    switch (ev.type) {
      case EV_LAYOUT_CHANGED: break;  // Layout-Version wird von der Oberflaeche selbst beobachtet
      case EV_BG_CHANGED: ui_bg_changed(ev.s); break;
      case EV_ICONS_CHANGED: ui_icons_changed(); break;
      case EV_SETTINGS_CHANGED: {
        Settings *st = (Settings *)ev.ptr;
        apply_settings_event(st);
        delete st;
        break;
      }
      case EV_WIFI_CHANGED: {
        Settings *st = (Settings *)ev.ptr;
        Settings cur = settings_copy();
        cur.wifi_ssid = st->wifi_ssid;
        cur.wifi_pass = st->wifi_pass;
        settings_apply(cur);
        delete st;
        net_reconnect();
        break;
      }
      case EV_SAVER_PREVIEW: ui_saver_start(); break;
      case EV_SAVER_LOGO: ui_saver_logo_changed(); break;
      case EV_REBOOT:
        delay(400);
        ESP.restart();
        break;
    }
  }
}

// Debug-Log: Zusatz fuer die Zustandszeile alle 60 s (laeuft im Task "dbglog")
static std::string dbg_status() {
  std::string s = std::string("MQTT ") + (z2m_connected() ? "verbunden" : "getrennt") + " (" + std::to_string(z2m_count()) + ")";
  if (cerbo_configured()) s += " · Cerbo " + cerbo_status();
#if WITH_HOBBY
  if (hobby_active()) s += " · Hobby " + hobby_status() + " / " + hobby_uart_status();
#endif
#if WITH_VOTRONIC
  if (votronic_active()) s += " · Votronic " + votronic_status() + " / " + votronic_uart_status();
#endif
#if WITH_GPS
  if (gps_cfg().on) s += " · GPS " + gps_info().status;
#endif
#if WITH_HYMER && !SOC_VICTRON_EDITION
  if (hymer_enabled() && ble_proto_on(BLE_P_HYMER)) s += " · Hymer " + hymer_status();   // nur wenn eingeschaltet
#endif
#if WITH_ZB_DIRECT
  if (zbd_enabled()) s += std::string(" · Zigbee-Modul ") + (zbd_present() ? "da" : "fehlt");
#endif
  std::string ts = ts_status_line();
  if (!ts.empty()) s += " · " + ts;
  if (net_ap_active()) s += " · Panel-WLAN " + std::to_string(net_ap_clients()) + " Teilnehmer";
  s += " · " + truma_ble_status();
  int used = 0, tcp = 0, udp = 0;
  debug_sockets(&used, &tcp, &udp, false);
  s += " · Sockets " + std::to_string(used) + "/" + std::to_string(CONFIG_LWIP_MAX_SOCKETS) + " (TCP " + std::to_string(tcp) +
       ", UDP " + std::to_string(udp) + ")";
  return s;
}

// Debug-Log an: sind die Sockets fast aufgebraucht, alle mit Gegenstelle ins Log schreiben (hoechstens einmal je Minute).
// Dann weist der Webserver neue Verbindungen ab ("error in accept (23)") – so steht der Verursacher in der Datei.
static void sockets_watch() {
  static uint32_t t_check = 0, t_dump = 0;
  if (!dbglog_on() || millis() - t_check < 5000) return;
  t_check = millis();
  int used = 0;
  debug_sockets(&used, nullptr, nullptr, false);
  if (used < CONFIG_LWIP_MAX_SOCKETS - 1 || (t_dump && millis() - t_dump < 60000)) return;
  t_dump = millis();
  std::string t = "Sockets fast voll (" + std::to_string(used) + "/" + std::to_string(CONFIG_LWIP_MAX_SOCKETS) + "):\n" +
                  debug_sockets(nullptr, nullptr, nullptr, true);
  dbglog_note(t.c_str());
}

#if CONFIG_IDF_TARGET_ESP32P4
// Hauptschleife (Oberflaeche, Live-Ansicht): mit den ueblichen 8 KB blieben nur ~2,4 KB Reserve, und die Live-Ansicht
// der Victron-Seite baut dort zusaetzlich ein grosses JSON (Issue #21, Absturz). Am P4 ist genug interner RAM frei
// (~135 KB) -> 12 KB. S3-Panels bleiben bei 8 KB (interner RAM knapp).
SET_LOOP_TASK_STACK_SIZE(12 * 1024);
#endif

#if APP_MBEDTLS_PSRAM
// TLS-Puffer ins PSRAM (app_config.h); reicht das PSRAM nicht, wie bisher intern
static void *tls_calloc(size_t n, size_t size) {
  void *p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
#endif

#ifdef APP_DMA_RESERVE
// Interne Reserve (app_config.h): ein Stueck internen DMA-Speicher als eigener Bereich OHNE MALLOC_CAP_DEFAULT anmelden.
// malloc()/new kommen dort nicht hin, wohl aber alles, was ausdruecklich internen Speicher verlangt (Funkchip-Anbindung
// INTERNAL|DMA, Task-Stacks INTERNAL). Die ESP-IDF-Funktion esp_psram_extram_reserve_dma_pool taugt am P4 nicht: ihr
// Bereich traegt MALLOC_CAP_DEFAULT und stuende allen kleinen malloc() offen.
// Hinweis fuer Messungen: der "Tiefstwert intern/DMA" zaehlt diesen Bereich nie mit (nachtraeglich angemeldet) und faellt
// deshalb um bis zu APP_DMA_RESERVE niedriger aus als vor 0.2.52.
static void reserve_internal_pool() {
  void *p = heap_caps_malloc(APP_DMA_RESERVE, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
  if (!p) {
    log_w("Interne Reserve (%u KB) nicht angelegt", (unsigned)(APP_DMA_RESERVE / 1024));
    return;
  }
  const uint32_t caps[3] = {   // SOC_MEMORY_TYPE_NO_PRIOS
    0, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL, MALLOC_CAP_8BIT | MALLOC_CAP_32BIT};
  esp_err_t e = heap_caps_add_region_with_caps(caps, (intptr_t)p, (intptr_t)p + APP_DMA_RESERVE);
  if (e != ESP_OK) {
    log_w("Interne Reserve nicht angemeldet (Fehler %d)", (int)e);
    heap_caps_free(p);
  }
}
#endif

void setup() {
  heaptrace_begin();   // RAM-Spur: nur wenn mit "ramspur an" fuer diesen Start vorgemerkt (S3, ab Werk aus)
  heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN);   // kleine Speicherstuecke ins PSRAM (app_config.h)
#ifdef APP_DMA_RESERVE
  reserve_internal_pool();   // internen Speicher fuer Treiber freihalten (app_config.h)
#endif
#if APP_MBEDTLS_PSRAM
  mbedtls_platform_set_calloc_free(tls_calloc, free);
#endif
  Serial.begin(115200);
  delay(50);
  log_i("%s %s startet", FW_NAME, FW_VERSION);
  app_events_init();
  debug_mark("start");
  settings_load();
  headless_boot_check();   // nur ohne Display: Mehrfach-Reset (3x Panel-WLAN, 5x Passwort/WLAN zuruecksetzen)
  if (!LittleFS.begin(false)) {
    // Erster Start nach dem Loeschen: LittleFS formatiert die ganze Partition (fast 8 MB, viele Sekunden). Solange
    // kommen die Leerlauf-Tasks nicht dran -> Watchdog-Neustart. Darum fuer das Formatieren nur warnen statt neu starten.
    esp_task_wdt_config_t slow = {.timeout_ms = 120000, .idle_core_mask = 0, .trigger_panic = false};
    esp_task_wdt_reconfigure(&slow);
    // Umstieg von 2 x 4 MB auf 2 x 6 MB: altes Dateisystem (liegt noch an der alten Stelle) vorher einlesen
    size_t moved = fs_migrate_collect();
    if (moved) log_w("Neue Speicheraufteilung: Dateisystem zieht um …");   // log_w braucht ein festes Format
    else log_w("Dateisystem wird eingerichtet (erster Start) …");
    if (!LittleFS.begin(true)) log_e("LittleFS konnte nicht eingebunden werden");
    else if (moved) fs_migrate_restore();
    uint32_t mask = 0;
#if CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0
    mask |= 1u << 0;
#endif
#if CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU1
    mask |= 1u << 1;
#endif
    esp_task_wdt_config_t normal = {.timeout_ms = CONFIG_ESP_TASK_WDT_TIMEOUT_S * 1000, .idle_core_mask = mask,
#if CONFIG_ESP_TASK_WDT_PANIC
                                    .trigger_panic = true};
#else
                                    .trigger_panic = false};
#endif
    esp_task_wdt_reconfigure(&normal);
  }
  layout_init();
  debug_mark("layout");

  if (!board_init()) {
    log_e("Display-Initialisierung fehlgeschlagen");
  }
  debug_mark("display");
  pswitch_begin();      // Schalter am Kabel (Relais/Dimmer am Panel) – frueh, damit Ausgaenge schnell ihren Zustand haben
#if BOARD_WS43B
  debug_mark("schalter");   // nur 4.3B (Issue #16): der Schritt "startbild" frisst dort ~110 KB – fein aufgeteilt
#endif
  sd_begin();          // braucht den IO-Expander (CS) aus board_init; vor dem Startbild (eigenes Bild auf der Karte)
#if BOARD_WS43B
  debug_mark("sd-karte");
#endif
  // Startbild (splash.jpg im Projektordner): gleich zeigen, waehrend der Rest startet; unten ein Ladebalken mit echtem
  // Fortschritt (WLAN, MQTT, Geraete, Oberflaeche) – es schliesst sich selbst (splash_tick in loop)
  if (splash_show()) {
#if BOARD_WS43B
    debug_mark("bild");   // Startbild dekodiert; danach erstes Zeichnen (splash_step) und Licht an
#endif
    splash_step(2);
    board_set_backlight(g_settings.brightness);
  }
  debug_mark("startbild");
  log_i("Akkuspannung: %.2f V", board_battery_voltage());
  // Debug-Log (ab Werk aus, Editor: Einstellungen > Info): 64 KB im PSRAM, Dateien auf der SD-Karte (panel/logs)
  dbglog_begin(64 * 1024, []() -> const char * { return sd_ok() ? SD_DIR "/logs" : ""; });
  dbglog_set_status(dbg_status);
  bg_migrate();        // Hintergruende auf die SD-Karte verschieben bzw. alte Rohbilder entfernen
  debug_mark("sd");
  splash_step(5);
#if WITH_USER_ICONS
  user_icons_begin();  // eigene Kachel-Symbole aus Flash und SD-Karte (vor der Oberflaeche)
  debug_mark("symbole");
#endif
  net_begin();         // WLAN/Netzwerk-Stack zuerst – MQTT setzt darauf auf
  debug_mark("wlan");
  splash_step(10);
  panelsat_begin();    // Satelliten (MQTT/UDP/Bluetooth) – vor z2m und Bluetooth-Scan, die hineinliefern
  debug_mark(SOC_VICTRON_EDITION ? "module" : "satelliten");
  mqd_begin();
  mqtt_user_begin();   // eigene MQTT-Topics (Beta) – ab Werk keine; vor z2m_begin, damit sie beim Verbinden abonniert werden
  ha_link_begin();      // Home Assistant (WebSocket /api/ha), ab Werk aus         // MQTT-Discovery (ESPHome …): Einstellungen vor dem ersten Verbinden
  z2m_begin();         // vor der Oberflaeche, damit das Geraetemodell existiert
  debug_mark("mqtt");
  splash_step(13);
  cerbo_begin();       // Victron Cerbo GX per MQTT – nur mit WITH_CERBO, sonst leer
  gx_out_begin();      // Panel-Werte an den GX (Beta) – ab Werk aus, nur Einstellungen laden
  debug_mark("cerbo");
  victron_begin();     // Victron-Geraete (Instant Readout) – vor truma_begin, das den BLE-Scan betreibt
  debug_mark("victron");
  mopeka_begin();      // Mopeka-Tanksensoren – ebenfalls vor truma_begin
  inetx_begin();       // Truma iNet X (Bluetooth) – nur mit WITH_TRUMA_INETX, sonst leer
  inetbox_begin();     // Truma iNet Box (Bluetooth) – nur mit WITH_TRUMA_INETBOX, sonst leer
  debug_mark("inetx");
  hymer_begin();       // Hymer Connect (Bluetooth zur SCU) – nur mit WITH_HYMER, sonst leer
  debug_mark("hymer");
  hobby_begin();
  freshjet_begin();    // Dometic FreshJet (Klimaanlage per Bluetooth) – ab Werk aus
  gree_begin();        // Gree-Klimaanlage im WLAN – ab Werk aus
  carawater_begin();   // CARAWATER-Wasserpumpe per Bluetooth – ab Werk aus
  ipixel_begin();      // iPixel-LED-Anzeigen – nichts eingerichtet = nichts aktiv
  lippert_begin();     // Lippert OneControl (WLAN-Gateway) – ab Werk aus
  seelevel_begin();    // Garnet SeeLevel (Bluetooth-Werbung) – ab Werk aus
  starlink_begin();    // Starlink lokal (gRPC) – ab Werk aus
  panel_info_begin();  // Panel-Info (Laufzeit, Speicher, Neustart-Grund) – Werte nur mit Debug-Log
  cc1101_begin();      // Funkmodul CC1101 (Grundlage, Beta) – ab Werk aus
  canfd_begin();       // CAN FD ueber MCP2518FD (nur mit Schalter WITH_CANFD, Beta) – ab Werk aus, nur mithoeren
  modem_begin();       // Mobilfunk-Modem (LTE, Beta) – ab Werk aus
  mesh_begin();        // Meshtastic-Funkgeraet (Beta) – ab Werk aus
  gps_begin();         // GPS-Empfaenger am Kabel (NEO-6/7/M8) – ab Werk aus
  weather_begin();     // Wetter (Open-Meteo, Internet, Beta) – ab Werk aus
  masscombi_begin();   // Mastervolt Mass Combi am seriellen Anschluss QRS232 (nur lesen, Beta) – ab Werk aus
  nbus_begin();        // Büttner / Dometic am N-BUS-Kabel (LIN, passiv mitlesen, Beta) – ab Werk aus
  debug_mark("geraete");
  blesens_begin();     // Weitere Bluetooth-Geraete (Govee, Inkbird, Xiaomi, BM2, Junctek, LevelMate) – ab Werk keine
  votronic_begin();    // Votronic (S-BC per Bluetooth / Display-Link per Kabel) – ab Werk aus
  rs485_begin();       // RS485 (Satelliten am Kabel, Modbus-Relaisplatinen) – ab Werk aus, nach Hobby/Votronic
  lin_begin();         // Heizung am LIN-Bus (Truma CP Plus oder Alde) – ab Werk aus, nach RS485 (prueft die Pins)
  cibus_begin();       // CI-BUS (Kuehlschrank Dometic/Thetford) – eigener Anschluss neben der LIN-Heizung, ab Werk aus
  can_begin();         // CAN-Bus (nur Boards mit CAN-Pins, z. B. Waveshare 4.3B) – ab Werk aus, nur mithoeren
  vehcan_begin();      // Fahrzeug-CAN (Tueren/Motor vom Basisfahrzeug, Signale von der SD) – ab Werk aus, nie senden
  swiftcan_begin();    // Swift/Sterling-Wohnwagen am CAN-Bus – ab Werk aus
  masterbus_begin();   // Mastervolt MasterBus am CAN-Bus (nur lesen, Beta) – ab Werk aus
  rvc_begin();         // RV-C am CAN-Bus – ab Werk aus
  n2k_begin();         // NMEA 2000 am CAN-Bus (nur Firmware crowpanel-p4-n2k) – ab Werk aus
  inetx_can_begin();   // Truma iNet X über CAN (statt Bluetooth) – ab Werk aus, nur mithören (Senden extra freigeben)
  cbe_begin();         // E-Block CBE DS-300 am I2C-Stecker (nur P4) – ab Werk aus
  wsens_begin();       // Sensoren am Kabel (I2C/GPIO, Treiber wie am Satelliten) – ab Werk keiner
  level_begin();       // Wasserwaage (Satellit mit MPU-6050 oder Ruuvi Tag) – ab Werk aus
  audio_begin();       // Ton/Musik (nur P4, Verstaerker bleibt aus, bis etwas spielt) – ab Werk aus
  shb_begin();         // Shelly per Bluetooth (Gen2+, ab Werk aus)       // Hobby (HobbyConnect-Box / CI-BUS) – ab Werk aus, nur Einstellungen laden
  h2_update_once();    // Merker "Funkmodul-Update beim Start" lesen (vor Bluetooth und Zigbee direkt)
  bms_begin();         // Akkus mit BMS (nur gespeicherte Geraete laden; verbunden wird im Bluetooth-Task)
  truma_begin();       // Gasflaschen per Bluetooth (startet BLE erst, wenn ein Sensor eingerichtet ist)
  ts_begin();          // Tailscale (nur P4, ab Werk aus): eigener Task, startet mit WLAN
  zbd_begin();         // Zigbee-Funkmodul (ESP32-H2) per UART – nur mit WITH_ZB_DIRECT, sonst leer
  debug_mark("bluetooth");
  splash_step(16);
  ui_init();
  debug_mark("oberflaeche");
  lv_timer_handler();  // erstes Bild zeichnen, dann Licht an
  board_set_backlight(g_settings.brightness);
  web_begin();
  debug_mark("webserver");
  rules_begin();       // Regel-Engine (nur mit WITH_RULES): Regeln aus /rules.json
  alarm_begin();       // Alarmanlage (Beta) – ab Werk aus, nur Einstellungen laden
#if WITH_NOTIFY
  notify_begin();      // Benachrichtigungen aufs Handy (ntfy), nur Einstellungen laden
#endif
}

void loop() {
  headless_loop();    // nur ohne Display: Zaehler loeschen, Taste BOOT
  debug_poll();       // Befehle ueber die serielle Schnittstelle (debug, tasks, boot, reboot, help)
  static uint8_t marked = 0;   // Speicher nach 10 s und 60 s merken (Geraeteliste von Zigbee2MQTT ist dann da)
  if (marked == 0 && millis() > 10000) { debug_mark("nach 10 s"); marked = 1; }
  if (marked == 1 && millis() > 60000) { debug_mark("nach 60 s"); marked = 2; }
  DEBUG_PERF(0);      // Befehl "perf": Zeiten nur waehrend einer Messung
  uint32_t wait = lv_timer_handler();
  DEBUG_PERF(1);
  splash_tick();      // Startbild: Fortschritt nach echtem Stand, schliesst sich selbst
  handle_events();
  net_loop();
  web_loop();         // Webinterface "bei Bedarf": nach 15 min ohne Zugriff beenden
  sockets_watch();    // nur mit Debug-Log: volle Sockets protokollieren
  DEBUG_PERF(2);
  ui_loop();
  DEBUG_PERF(3);
  rules_loop();
  alarm_loop();       // Alarmanlage: Melder, Verlassen/Betreten, Sirenen (nur wenn eingerichtet)
  pswitch_loop();     // Schalter am Kabel: Zustaende verzoegert speichern
  swiftcan_loop();    // Swift/Sterling: Mitschnitt auf die Konsole (nur waehrend "swift mit")
  mqtt_user_loop();   // eigene MQTT-Topics: empfangene Nachrichten auswerten (nur wenn welche warten)
  gx_out_loop();      // Panel-Werte an den GX (Beta): Takt 1 s, tut nichts, solange aus und abgemeldet
  cbe_loop();         // E-Block: misst reihum (nur wenn eingeschaltet)
  n2k_loop();         // NMEA 2000: Ankeralarm und Weitergabe (nur Firmware crowpanel-p4-n2k)
  modem_loop();       // Mobilfunk: Weg ins Internet waehlen (nur wenn eingeschaltet)
  gps_loop();         // GPS: Wegfahr-Alarm (nur wenn eingeschaltet)
  weather_loop();     // Wetter: Abruf alle 30 min (nur wenn eingeschaltet)
  static uint32_t gx_ms = 0;
  if (millis() - gx_ms >= 1000) {   // GX laenger weg (neue IP?) -> automatisch neu suchen
    gx_ms = millis();
    gx_find_watch();
    panelsat_time_tick();   // Uhrzeit an die Satelliten (alle 5 min bzw. bei neuem Satelliten)
    panelsat_hb_tick();     // Lebenszeichen: Satelliten folgen dem Panel ins selbe WLAN (nur mit Ausweich-WLAN)
    panel_update_tick();    // Online-Update: einmal am Tag nach einer neuen Panel-Firmware schauen (nur Pruefung)
    h2_update_tick();       // einmal am Tag nach neuer Zigbee-Funkmodul-Firmware (H2) schauen (nur Pruefung)
    static bool brk = false;   // eingebauter Broker: einmal nach dem Start einschalten (wenn gewuenscht)
    if (!brk && millis() > 3000) {
      brk = true;
      broker_apply();
    }
  }
  DEBUG_PERF(4);
  delay(wait > 10 ? 10 : (wait < 2 ? 2 : wait));
}
