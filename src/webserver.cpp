#include "web_server.h"
#include "panel_pins.h"
#include "app.h"
#include "app_config.h"
#include "board.h"
#include "layout.h"
#include "net.h"
#include "settings.h"
#include "z2m.h"
#include "vswitch.h"
#include "truma.h"
#include "victron.h"
#include "cerbo.h"
#include "gx_find.h"
#include "bms.h"
#include "bms_wire.h"
#include "zb_direct.h"
#include "rules.h"
#include "notify.h"
#if WITH_RULES
#include "generated/blockly_gz.h"
#endif
#include "panelsat.h"
#include "mqtt_disco.h"
#include "ha_link.h"
#include "panelsat_pair.h"
#include "mopeka.h"
#include "power.h"
#include "truma_cpplus.h"
#include "truma_combi.h"
#include "lin_heat.h"
#include "cibus.h"
#include "dometic_cibus.h"
#include "autoterm.h"       // Autoterm Air 2D/4D per UART (Heizungs-Schnittstelle)
#include "wbus.h"           // Webasto W-Bus (Heizungs-Schnittstelle)
#include "soc/soc_caps.h"
#include "truma_inetx.h"
#include "truma_inetbox.h"
#include "hymer.h"
#include "hymer_cloud.h"
#include "hobby.h"
#include "votronic.h"
#include "rs485.h"
#include "can.h"
#include "vehcan.h"         // Fahrzeug-CAN (Tueren/Motor vom Basisfahrzeug)
#include "level.h"
#include "audio.h"
#include "victron_ctl.h"
#include "shelly_ble.h"
#include "dbglog.h"
#include "tailscale.h"
#include "alde.h"
#include "heat_ext.h"
#include "heat_decoke.h"   // Entkoken (Combi D)
#include "freshjet.h"      // Dometic FreshJet (Klimaanlage per Bluetooth)
#include "gree.h"          // Gree-Klimaanlage (WLAN)
#include "carawater.h"     // CARAWATER-Wasserpumpe (Bluetooth)
#include "ipixel.h"        // iPixel-LED-Anzeigen (Bluetooth)
#include "lippert.h"       // Lippert OneControl (WLAN-Gateway)
#include "swiftcan.h"      // Swift/Sterling-Wohnwagen am CAN-Bus
#include "masterbus.h"     // Mastervolt MasterBus am CAN-Bus
#include "rvc.h"           // RV-C am CAN-Bus
#include "n2k.h"           // NMEA 2000 am CAN-Bus (eigene Firmware)
#include "cbe.h"           // E-Block CBE DS-300 (nur P4)
#include "wsens.h"         // Sensoren am Kabel (Treiber wie am Satelliten)
#include "pswitch.h"       // Schalter am Kabel (Relais, Dimmer, Farblicht am Panel)
#include "mqtt_user.h"     // eigene MQTT-Topics
#include "gx_out.h"        // Panel-Werte an den Victron GX (Beta)
#include "thetford.h"      // Thetford-Kuehlschrank am CI-Bus
#include "seelevel.h"      // Garnet SeeLevel (Bluetooth)
#include "blesens.h"       // Weitere Bluetooth-Geraete
#include "starlink.h"      // Starlink lokal
#include "gps.h"           // GPS-Empfaenger am Kabel
#include "alarm.h"         // Alarmanlage (Beta)
#include "weather.h"       // Wetter (Open-Meteo)
#include "ui/ui_weatherpage.h"   // WITH_WEATHERPAGE
#include "ui/ui_alarmpage.h"     // WITH_ALARMPAGE
#include "ui/ui_planpage.h"   // WITH_PLANPAGE
#include "nbus.h"          // Büttner / Dometic am N-BUS-Kabel
#include "masscombi.h"     // Mastervolt Mass Combi (QRS232)
#include "cc1101.h"        // Funkmodul CC1101 (Grundlage)
#include "canfd.h"         // CAN FD ueber MCP2518FD (nur mit Schalter WITH_CANFD)
#include "meshtastic.h"    // Meshtastic-Funkgeraet
#include "modem.h"         // Mobilfunk-Modem (LTE)
#include "serport.h"       // Zusatz-UARTs (SC16IS752) fuer GPS, Votronic, RS485
#include "i18n/i18n.h"
#include "backup.h"
#include "sdcard.h"
#include "splash.h"
#include <unistd.h>   // unlink
#include "user_icons.h"
#include "c6_update.h"
#include "btmod.h"   // Zusatz-Bluetooth-Modul (Stand in GET /api/rs485)
#include "btmod_update.h"   // Firmware-Update des BT-Moduls ueber die Leitung
#include "panel_update.h"   // Online-Update der Panel-Firmware selbst
#include "h2_update.h"       // Online-Update des Zigbee-Funkmoduls (ESP32-H2)
#if defined(BOARD_P4) && BOARD_P4
#include "board_p4.h"   // p4_board(): Vorgabe-Pins fuer das externe Bluetooth-Modul (RS485-Seite)
#endif
#include "generated/editor_html_gz.h"
#include "generated/app_icon_png.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "esp_heap_caps.h"
#include <time.h>
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include <algorithm>
#include <set>
#include "ui/ui_remote.h"
#include "ui/ui.h"
#include "ui/ui_gxov.h"   // WITH_GXOV
#include "ui/ui_heatpage.h"   // WITH_HEATPAGE
#include "ui/ui_levelpage.h"  // WITH_LEVELPAGE
#include "ui/ui_ebpage.h"     // WITH_EBPAGE
#include "ui/ui_boatpage.h"   // WITH_BOATPAGE
#include "mqtt_broker.h"
#include "wifi2.h"
#include <Preferences.h>
#include <atomic>

static httpd_handle_t s_srv = nullptr;

// JSON der Webanfragen im PSRAM: sonst landen hunderte kleine Stuecke (Geraeteliste, Layout) im knappen internen RAM
struct WebPsramAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override {
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);
  }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override {
    void *q = heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return q ? q : realloc(p, n);
  }
};
static WebPsramAlloc s_ps;

// ---------------------------------------------------------------- Helfer
// Zusatz-UARTs (SC16IS752, UART 10..19) fuer die Schnittstellen-Auswahl: "xu":[{"n":10,"name":"UART10 (…)"}]
[[maybe_unused]] static void add_ext_uarts(JsonDocument &d) {
  JsonArray a = d["xu"].to<JsonArray>();
  for (int u : serport_ext_list()) {
    JsonObject o = a.add<JsonObject>();
    o["n"] = u;
    o["name"] = serport_name(u);
  }
}

static esp_err_t send_json(httpd_req_t *req, const std::string &s, const char *status = nullptr) {
  if (status) httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  return httpd_resp_send(req, s.c_str(), s.size());
}

static esp_err_t send_err(httpd_req_t *req, const char *status, const std::string &msg) {
  JsonDocument d(&s_ps);
  d["error"] = msg;
  std::string s;
  serializeJson(d, s);
  return send_json(req, s, status);
}

static esp_err_t send_ok(httpd_req_t *req) { return send_json(req, "{\"ok\":true}"); }

// Grosse JSON-Antworten (z. B. /api/devices): direkt in den PSRAM serialisieren statt in den knappen internen RAM.
// Der JSON-Baum liegt ohnehin im PSRAM (s_ps) – so liegt auch die fertige Ausgabe dort, und eine aktive BLE-
// Verbindung/Suche kann die Antwort nicht mehr durch internen RAM-Mangel abschneiden (sonst: Demo-Mode).
static esp_err_t send_json_doc(httpd_req_t *req, JsonDocument &d, const char *status = nullptr) {
  size_t n = measureJson(d);
  char *buf = (char *)heap_caps_malloc(n + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf) {   // kein PSRAM frei: alter Weg (interner RAM)
    std::string s;
    serializeJson(d, s);
    return send_json(req, s, status);
  }
  size_t w = serializeJson(d, buf, n + 1);
  if (status) httpd_resp_set_status(req, status);
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  esp_err_t r = httpd_resp_send(req, buf, w);
  heap_caps_free(buf);
  return r;
}

static std::string query(httpd_req_t *req, const char *key) {
  char q[160] = {0}, v[64] = {0};
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) != ESP_OK) return "";
  if (httpd_query_key_value(q, key, v, sizeof(v)) != ESP_OK) return "";
  return v;
}

static char *read_body(httpd_req_t *req, size_t max, size_t &len) {
  len = req->content_len;
  if (len == 0 || len > max) return nullptr;
  char *buf = (char *)heap_caps_malloc(len + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf) return nullptr;
  size_t got = 0;
  while (got < len) {
    int r = httpd_req_recv(req, buf + got, len - got);
    if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (r <= 0) {
      heap_caps_free(buf);
      return nullptr;
    }
    got += r;
  }
  buf[len] = 0;
  return buf;
}

// ---------------------------------------------------------------- Editor
// Kennung der eingebauten Seite (Pruefsumme, einmal berechnet): Browser und App fragen mit If-None-Match nach und
// bekommen „unveraendert“ (304), solange keine neue Firmware drauf ist – statt bei jedem Oeffnen die ganze Seite
static const char *editor_etag() {
  static char tag[12] = "";
  if (!tag[0]) {
    uint32_t h = 2166136261u;   // FNV-1a
    for (size_t i = 0; i < EDITOR_HTML_GZ_LEN; i++) {
      h ^= EDITOR_HTML_GZ[i];
      h *= 16777619u;
    }
    snprintf(tag, sizeof(tag), "\"%08lx\"", (unsigned long)h);
  }
  return tag;
}

static esp_err_t h_index(httpd_req_t *req) {
  const char *tag = editor_etag();
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");   // immer nachfragen, aber nur bei neuer Kennung neu laden
  httpd_resp_set_hdr(req, "ETag", tag);
  char inm[64];
  if (httpd_req_get_hdr_value_str(req, "If-None-Match", inm, sizeof(inm)) == ESP_OK && strstr(inm, tag)) {
    httpd_resp_set_status(req, "304 Not Modified");
    return httpd_resp_send(req, nullptr, 0);
  }
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
  return httpd_resp_send(req, (const char *)EDITOR_HTML_GZ, EDITOR_HTML_GZ_LEN);
}

// App-Symbol und Manifest: „Zum Home-Bildschirm“ (iPhone-Safari, Android-Chrome) legt die Live-Ansicht wie eine
// App ab – mit eigenem Symbol und ohne Adressleiste. Beides ohne Anmeldung (kein /api/), nichts Privates darin.
static esp_err_t h_app_icon(httpd_req_t *req) {
#if APP_ICON_PNG_LEN
  httpd_resp_set_type(req, "image/png");
  httpd_resp_set_hdr(req, "Cache-Control", "max-age=604800");
  return httpd_resp_send(req, (const char *)APP_ICON_PNG, APP_ICON_PNG_LEN);
#else
  httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, nullptr);
  return ESP_OK;
#endif
}

static esp_err_t h_manifest(httpd_req_t *req) {
  static const char kManifest[] =
      "{\"name\":\"Simple Open Camper\",\"short_name\":\"S.O.C. Live\",\"start_url\":\"/live\",\"scope\":\"/\","
      "\"display\":\"standalone\",\"background_color\":\"#0F1215\",\"theme_color\":\"#0F1317\","
      "\"icons\":[{\"src\":\"/apple-touch-icon.png\",\"sizes\":\"180x180\",\"type\":\"image/png\"}]}";
  httpd_resp_set_type(req, "application/manifest+json");
  httpd_resp_set_hdr(req, "Cache-Control", "max-age=86400");
  return httpd_resp_send(req, kManifest, sizeof(kManifest) - 1);
}

// ---------------------------------------------------------------- Status
static const char *reset_text() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Einschalten";
    case ESP_RST_SW: return "Neustart per Software";
    case ESP_RST_PANIC: return "Absturz (Panic)";
    case ESP_RST_INT_WDT: return "Absturz (Interrupt-Watchdog)";
    case ESP_RST_TASK_WDT: return "Absturz (Task-Watchdog)";
    case ESP_RST_WDT: return "Absturz (Watchdog)";
    case ESP_RST_BROWNOUT: return "Unterspannung";
    case ESP_RST_EXT: return "Reset-Taste";
    case ESP_RST_DEEPSLEEP: return "Aufwachen";
    default: return "unbekannt";
  }
}

static esp_err_t h_info(httpd_req_t *req) {
  Settings st = settings_copy();
  JsonDocument d(&s_ps);
  d["fw"] = FW_VERSION;
  if (SOC_VICTRON_EDITION) d["edition"] = "victron";   // Editor blendet alles aus, was die Edition nicht hat
  d["round"] = (bool)UI_ROUND;   // rundes Display (CrowPanel 1.46"): der Editor zeigt dann Kreis und Reihenfolge
  d["grid"] = UI_GRID;           // > 1: kleines Rechteck (Freenove 320x240), Ablauf wie rund, aber 2 x 2 Kacheln
  d["lcd_w"] = LCD_H_RES;
  d["lcd_h"] = LCD_V_RES;
  d["screenshot"] = board_framebuffer() != nullptr;   // Debug: /api/screenshot
  d["knob"] = (bool)UI_KNOB;
  d["ledring"] = UI_LEDRING;          // Anzahl LEDs im Ring, 0 = keiner
  d["web_setup"] = (bool)UI_WEB_SETUP; // kein Einstellungsmenue am Display: alles hier im Browser
  d["headless"] = (bool)UI_HEADLESS;   // gar kein Display: Editor bietet "WLAN aus" nicht an
  d["lang"] = i18n_lang();   // Sprache der Oberflaeche – der Editor folgt ihr
  d["hostname"] = st.hostname;
  d["ip"] = net_ip();
  d["time_valid"] = net_time_valid();
  d["net"]["mode"] = net_mode();
  d["net"]["ap_active"] = net_ap_active();
  d["net"]["ap_ssid"] = st.ap_ssid;
  d["net"]["ap_ip"] = net_ap_ip();
  d["net"]["ap_clients"] = net_ap_clients();
  d["net"]["status"] = net_status_text();
  d["wifi"]["ssid"] = net_ssid();
  d["wifi"]["connected"] = net_connected();
  d["wifi"]["rssi"] = net_rssi();
  d["mqtt"]["connected"] = z2m_connected();
  d["mqtt"]["auto"] = settings_mqtt_auto_active();
  d["mqtt"]["status"] = z2m_status_text();
  d["mqtt"]["devlist"] = z2m_diag_text();
  d["mqtt"]["bridge"] = z2m_bridge_online();
  d["mqtt"]["on"] = g_settings.mqtt_on;                  // aus bzw. nicht eingerichtet ist kein Fehler (Editor: kein Rot)
  d["mqtt"]["cfg"] = settings_mqtt_configured();
  d["devices"] = (int)z2m_count();
  d["heap"] = (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  d["heap_min"] = (int)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
  d["heap_block"] = (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  d["reset"] = reset_text();
  d["psram"] = (int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  d["uptime"] = (int)(millis() / 1000);
  d["battery"] = board_battery_voltage();
  PowerInfo pw = power_get();
  if (pw.has_battery) d["battery_pct"] = pw.percent;
  d["power"] = power_src_text(pw.src);
  d["touch"] = board_touch_info();
#if defined(BOARD_P4) && BOARD_P4
  {   // P4-Board (Revision/Variante) umstellbar: nur Boards mit gleicher Bildschirmgroesse und gleichen Pins zum C6 –
      // sonst ginge nach dem Neustart das WLAN nicht mehr und man kaeme nicht zurueck
    const P4BoardDef &cur = p4_board();
    d["board"]["id"] = cur.id;
    JsonArray bl = d["board"]["list"].to<JsonArray>();
    for (size_t i = 0; i < P4_BOARD_COUNT; i++)
      if (p4_board_switchable(P4_BOARDS[i])) {
        JsonObject o = bl.add<JsonObject>();
        o["id"] = P4_BOARDS[i].id;
        o["name"] = P4_BOARDS[i].name;
      }
  }
#endif
  d["fs_used"] = (int)LittleFS.usedBytes();
  d["fs_total"] = (int)LittleFS.totalBytes();
  d["sd"]["ok"] = sd_ok();
  d["sd"]["status"] = sd_status();
  d["sd"]["total"] = (double)sd_total();
  d["sd"]["free"] = (double)sd_free();
#if WITH_C6_UPDATE
  {   // Funkchip ESP32-C6: Firmware-Stand, Update nur auf Knopfdruck (POST /api/c6)
    C6Info ci = c6_info();
    d["c6"]["fw"] = ci.fw;
    d["c6"]["host"] = ci.host;
    d["c6"]["ready"] = ci.ready;
    d["c6"]["update"] = ci.update;
    d["c6"]["file"] = ci.file;
    d["c6"]["state"] = ci.state;
    d["c6"]["msg"] = ci.msg;
  }
#endif
#if WITH_PANEL_UPDATE
  {   // Online-Update der Panel-Firmware: Stand + ob online eine neuere Version liegt (Update nur per POST /api/panelupd)
    std::string pj;
    panel_update_info_json(pj);
    JsonDocument pd;
    if (!deserializeJson(pd, pj)) d["pupd"] = pd;
  }
#endif
#if WITH_H2_UPDATE
  {   // Online-Update des Zigbee-Funkmoduls (H2): Stand beider Programme + ob je ein Update vorliegt
    std::string hj;
    h2_update_info_json(hj);
    JsonDocument hd;
    if (!deserializeJson(hd, hj)) d["h2upd"] = hd;
  }
#endif
  d["screen"]["w"] = LCD_H_RES;
  d["screen"]["h"] = LCD_V_RES;
  d["screen"]["topbar"] = UI_TOPBAR_H;
  d["screen"]["bar_min"] = (bool)(!UI_ROUND && settings_copy().bar_min);   // Kopfleiste ausgeblendet: Kacheln bis oben
  // Was die Firmware kann – der Editor zeigt nur passende Einstellungsseiten
  d["feat"]["ha"] = (bool)WITH_HA_LINK;
  d["feat"]["rules"] = (bool)WITH_RULES;
  d["feat"]["alarm"] = (bool)WITH_ALARM;
  d["feat"]["zbd"] = (bool)WITH_ZB_DIRECT;
  d["feat"]["hymer"] = (bool)WITH_HYMER;
  d["feat"]["hobby"] = (bool)WITH_HOBBY;
  d["feat"]["carawater"] = (bool)WITH_CARAWATER;
  d["feat"]["ipixel"] = (bool)WITH_IPIXEL;
  d["feat"]["lippert"] = (bool)WITH_LIPPERT;
  d["feat"]["seelevel"] = (bool)WITH_SEELEVEL;
  d["feat"]["blesens"] = (bool)WITH_BLESENS;
  d["feat"]["starlink"] = (bool)WITH_STARLINK;
  d["feat"]["gps"] = (bool)WITH_GPS;
  d["feat"]["vehcan"] = (bool)WITH_VEHCAN;
  d["feat"]["nbus"] = (bool)WITH_NBUS;
  d["feat"]["masscombi"] = (bool)WITH_MASSCOMBI;
  d["feat"]["cc1101"] = (bool)WITH_CC1101;
  d["feat"]["canfd"] = (bool)WITH_CANFD;
  d["feat"]["mesh"] = (bool)WITH_MESHTASTIC;
  d["feat"]["modem"] = (bool)WITH_MODEM;
  d["feat"]["cbe"] = (bool)WITH_CBE;
  d["feat"]["wsens"] = (bool)WITH_WSENS;
  d["feat"]["pswitch"] = (bool)WITH_PSWITCH;
  d["feat"]["mqttuser"] = (bool)WITH_MQTT_USER;
  d["feat"]["gxout"] = (bool)WITH_GXOUT;   // Panel-Werte an den Victron GX (gx_out.cpp)
#if WITH_VOTRONIC
  d["feat"]["votronic"] = true;
#endif
#if WITH_RS485
  d["feat"]["rs485"] = true;
#endif
#if WITH_CAN
  d["feat"]["can"] = true;
#endif
#if WITH_N2K
  d["feat"]["n2k"] = true;   // eigene Firmware mit NMEA 2000
#endif
#if WITH_LEVEL
  d["feat"]["level"] = true;
#endif
#if WITH_AUDIO
  d["feat"]["audio"] = true;
#endif
  d["feat"]["bms"] = (bool)WITH_BMS;
  d["feat"]["sats"] = (bool)WITH_SATELLITES;
  d["feat"]["ts"] = (bool)WITH_TAILSCALE;
  d["feat"]["notify"] = (bool)WITH_NOTIFY;
  d["feat"]["shb"] = (bool)WITH_SHELLY_BLE;
  d["feat"]["gxov"] = (bool)WITH_GXOV;   // Seiten-Art "Victron-Übersicht" (ui/ui_gxov.cpp)
  d["feat"]["heatpage"] = (bool)WITH_HEATPAGE;   // Seiten-Art "Heizung" (ui/ui_heatpage.cpp)
  d["feat"]["levelpage"] = (bool)WITH_LEVELPAGE;   // Seiten-Art "Wasserwaage" (ui/ui_levelpage.cpp)
  d["feat"]["ebpage"] = (bool)WITH_EBPAGE;   // Seiten-Art "E-Block" (ui/ui_ebpage.cpp)
  d["feat"]["boatpage"] = (bool)WITH_BOATPAGE;   // Seiten-Art "Bootsinstrumente" (ui/ui_boatpage.cpp)
  d["feat"]["weather"] = (bool)WITH_WEATHER;     // Wetter (weather.cpp, /api/weather)
  d["feat"]["wxpage"] = (bool)WITH_WEATHERPAGE;  // Seiten-Art "Wetter" (ui/ui_weatherpage.cpp)
  d["feat"]["alpage"] = (bool)WITH_ALARMPAGE;    // Seiten-Art "Alarmanlage" (ui/ui_alarmpage.cpp)
  d["feat"]["planpage"] = (bool)WITH_PLANPAGE;   // Seiten-Art "Grundriss" (ui/ui_planpage.cpp)
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// ---------------------------------------------------------------- Victron-Hilfen
static const char *vic_type(VicKind k) {
  return k == VIC_SOLAR ? "solar" : k == VIC_SHUNT ? "shunt" : k == VIC_DCDC ? "dcdc" : k == VIC_GRID ? "grid"
       : k == VIC_CHARGER ? "charger" : k == VIC_DCSYS ? "dcsys" : k == VIC_INVERTER ? "inverter"
       : k == VIC_PSTATION ? "pstation" : k == VIC_PROTECT ? "protect" : k == VIC_LITHIUM ? "lithium"
       : k == VIC_TANK ? "tank" : k == VIC_CLIMATE ? "climate" : k == VIC_HEATER ? "heater"
       : k == VIC_FRIDGE ? "fridge" : k == VIC_LEVEL ? "level" : "other";
}

static void put(JsonObject o, const char *k, float v, float scale = 100) {
  if (!isnan(v)) o[k] = roundf(v * scale) / scale;
}

// Messwerte eines Mopeka-Sensors – dieselben Felder wie bei Truma, dazu Fuellhoehe und Einheit
static void mop_state(JsonObject st, const MopekaInfo &m) {
  if (m.has) {
    st["level"] = m.percent;
    if (m.capacity > 0) {
      st["amount"] = m.amount;
      st["unit"] = m.unit;
      if (!strcmp(m.unit, "kg")) st["kg"] = m.amount;
    }
    if (m.level_mm != MOPEKA_NO_VALUE) st["mm"] = m.level_mm;
    if (m.quality != MOPEKA_NO_VALUE) st["quality"] = m.quality;
  }
  if (m.age_s >= 0) {
    st["battery"] = m.battery;
    if (m.temperature != MOPEKA_NO_VALUE) st["temp"] = m.temperature;
  }
  st["age"] = m.age_s;
  st["busy"] = false;
  st["status"] = m.status;
  if (m.app_capable) {   // Rotarex DIMES: Umschalter Rohwert <-> Anzeige wie App
    st["app"] = true;
    st["appscale"] = m.app_scale;
  }
}

// Truma-Heizung (CP Plus / iNet X)
static const char *WATER_NAMES[4] = {"off", "eco", "hot", "boost"};
static const char *ENERGY_NAMES[4] = {"none", "gas", "electric", "mix"};

static void heat_state(JsonObject st, const TrumaHeatInfo &h) {
  st["connected"] = h.connected;
  st["has"] = h.has;
  st["on"] = h.heat_on;
  if (!isnan(h.room_target)) st["target"] = h.room_target;
  if (!isnan(h.room_actual)) st["room"] = h.room_actual;
  st["mode"] = h.heat_mode;
  JsonArray mn = st["modes"].to<JsonArray>();
  for (int i = 0; i < h.mode_count; i++) mn.add(h.mode_names[i]);
  st["running"] = h.running;
  st["water"] = WATER_NAMES[h.water & 3];
  if (!isnan(h.water_actual)) st["water_temp"] = h.water_actual;
  st["energy"] = ENERGY_NAMES[h.energy & 3];
  st["el_power"] = h.el_power;
  st["energy_writable"] = h.energy_writable;
  st["energy_style"] = h.energy_style == HES_ALDE ? "alde" : h.energy_style == HES_INETX ? "inetx" : h.energy_style == HES_NONE ? "none" : "truma";
  st["has_el"] = h.has_el;   // Combi direkt ohne E: keine Energieauswahl
  st["tstep"] = truma_heat_step(h);   // Schrittweite der Solltemperatur: 1 (Truma) bzw. 0,5 (Alde)
  if (h.steps) st["steps"] = h.steps;   // Sollwert ist eine Stufe 1..steps statt °C (Trumatic C)
  if (h.vent_mode >= 0) {      // Lueften (Combi direkt): Index des Modus und Stufe 1..10
    st["vent_mode"] = h.vent_mode;
    st["vent"] = h.vent_level;
  }
  st["diesel"] = h.diesel;
  if (truma_heat_can_decoke(h)) st["decoke"] = heat_decoke_left(h.key);   // Entkoken: Restsekunden, 0 = laeuft nicht
  st["water_hot"] = h.water_hot;
  if (!isnan(h.outdoor)) st["outdoor"] = h.outdoor;
  if (!isnan(h.fluid)) st["fluid"] = h.fluid;
  if (!isnan(h.battery_v)) st["battery_v"] = h.battery_v;
  st["error"] = h.error;
  st["busy"] = h.busy;
  if (h.aircon) st["aircon"] = true;            // Klimaanlage: Kachel "Klima" (seit 0.2.28)
  if (!h.has_water) st["has_water"] = false;    // kein Boiler
  if (h.fan_count) {
    st["fan"] = h.fan;
    JsonArray fa = st["fans"].to<JsonArray>();
    for (int i = 0; i < h.fan_count && i < 6; i++) fa.add(h.fan_names[i] ? h.fan_names[i] : "");
  }
  st["age"] = h.age_s;
  st["status"] = h.status;
}

static bool heat_get(const std::string &key, TrumaHeatInfo &h) {
  if (key == TRUMA_HEAT_KEY_CPPLUS && cpplus_enabled()) return cpplus_get(h);
  if (key == TRUMA_HEAT_KEY_INETX && inetx_enabled() && ble_proto_on(BLE_P_INETX)) return inetx_get(h);
  if (key == TRUMA_HEAT_KEY_INETBOX && inetbox_enabled() && ble_proto_on(BLE_P_INETBOX)) return inetbox_get(h);
  if (key == TRUMA_HEAT_KEY_ALDE && alde_enabled()) return alde_get(h);
  if (const HeatExt *e = heat_ext_find(key)) return e->get && e->get(h);   // weitere Quellen (heat_ext.h)
  return panelsat_heat_get(key, h);   // Heizung an einem Satelliten
}

static void vic_state(JsonObject st, const VictronInfo &v) {
  st["status"] = v.status;
  st["age"] = v.age_s;
  st["rssi"] = v.rssi;
  if (!v.has) return;
  st["has"] = true;
  if (v.state >= 0) {
    st["state"] = v.state;
    st["state_text"] = victron_state_text(v.state);
  }
  if (v.error > 0) st["error"] = v.error;
  put(st, "v", v.bat_v);
  put(st, "i", v.bat_i);
  if (v.kind == VIC_SOLAR) {
    put(st, "pv", v.pv_w, 1);
    put(st, "yield", v.yield_kwh);
    put(st, "load", v.load_i, 10);
    if (victron_is_solarsense(v)) {   // SolarSense 750: misst nur
      st["sense"] = true;
      put(st, "irr", v.irr, 10);
      put(st, "ct", v.cell_t, 10);
    }
  } else if (v.kind == VIC_SHUNT) {
    put(st, "soc", v.soc, 10);
    put(st, "consumed", v.consumed_ah, 10);
    if (v.remaining_min >= 0) st["remaining"] = v.remaining_min;
    if (v.aux_mode < 3) {
      st["aux_mode"] = v.aux_mode;
      put(st, "aux", v.aux);
    }
    if (v.alarm) st["alarm"] = v.alarm;
  } else if (v.kind == VIC_PSTATION) {
    put(st, "soc", v.soc, 10);
    put(st, "in_w", v.ps_in_w, 1);
    put(st, "out_w", v.ps_out_w, 1);
    put(st, "ac_in", v.ps_ac_in_w, 1);
    put(st, "dc_in", v.ps_dc_in_w, 1);
    put(st, "ac_out", v.ps_ac_out_w, 1);
    put(st, "dc_out", v.ps_dc_out_w, 1);
    if (v.ac_on >= 0) st["ac_on"] = v.ac_on == 1;
    if (v.dc_on >= 0) st["dc_on"] = v.dc_on == 1;
    if (v.usb_on >= 0) st["usb_on"] = v.usb_on == 1;
    if (v.remaining_min >= 0) st["remaining"] = v.remaining_min;
  } else if (v.kind == VIC_DCDC) {
    put(st, "in_v", v.in_v);
    put(st, "in_i", v.in_i, 10);
    if (v.off_reason) st["off_reason"] = v.off_reason;
  } else if (v.kind == VIC_INVERTER) {
    put(st, "ac_w", v.ac_w, 1);
    put(st, "ac_v", v.ac_v, 1);
    put(st, "ac_i", v.ac_i, 10);
  } else if (v.kind == VIC_GRID) {
    put(st, "ac_w", v.ac_w, 1);
    put(st, "ac_v", v.ac_v, 1);
    put(st, "ac_i", v.ac_i, 10);
    put(st, "ac_limit", v.ac_limit, 10);
    if (v.ac_source >= 0) {
      st["source"] = v.ac_source;
      st["source_text"] = cerbo_source_text(v.ac_source);
    }
    if (v.ac_connected >= 0) st["ac_connected"] = v.ac_connected == 1;
  } else if (v.kind == VIC_CHARGER) {
    put(st, "w", v.power_w, 1);
    if (!v.gx) {   // Ladegeraet per Bluetooth
      put(st, "ac_i", v.ac_i, 10);
      put(st, "temp", v.aux, 1);
    }
    if (v.mode > 0) {
      st["mode"] = v.mode;
      st["mode_text"] = cerbo_mode_text(v.mode);
    }
  } else if (v.kind == VIC_PROTECT) {
    put(st, "in_v", v.in_v);
    if (v.output >= 0) st["out_on"] = v.output == 1;
    if (v.alarm) st["alarm"] = v.alarm;
  } else if (v.kind == VIC_LITHIUM) {
    if (v.aux_mode == 2) put(st, "temp", v.aux, 1);
    JsonArray cl = st["cells"].to<JsonArray>();
    for (float c : v.cell_v)
      if (!isnan(c)) cl.add(roundf(c * 100) / 100);
    st["balancer"] = v.balancer;
    if (v.alarm) st["alarm"] = v.alarm;
  } else if (v.kind == VIC_DCSYS) {
    put(st, "w", v.power_w, 1);
    if (!v.gx && *victron_meter_text(v.meter)) st["meter_text"] = victron_meter_text(v.meter);
  } else if (v.kind == VIC_CLIMATE) {   // Ruuvi
    put(st, "temp", v.aux, 10);
    put(st, "hum", v.hum, 1);
    put(st, "press", v.press, 1);
    put(st, "pm25", v.pm25, 10);
    if (v.co2 >= 0) st["co2"] = v.co2;
    put(st, "v", v.bat_v);
  }
  if (v.gx) {
    st["gx"] = true;
    if (v.kind == VIC_SHUNT) put(st, "w", v.power_w, 1);
  }
}

static esp_err_t h_devices(httpd_req_t *req) {
  auto all = z2m_all();
  Layout lay = layout_get();
  JsonDocument d(&s_ps);
  d["connected"] = z2m_connected();
  d["bridge"] = z2m_bridge_online();
  JsonArray arr = d["devices"].to<JsonArray>();
  for (auto &v : all) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = v.key;
    o["ieee"] = v.ieee;
    if (!v.ep.empty()) o["ep"] = v.ep;
    o["name"] = v.name;
    o["label"] = layout_label(lay, v);
    o["model"] = v.model;
    o["vendor"] = v.vendor;
    o["description"] = v.description;
    o["kind"] = v.kind == CTL_LIGHT ? "light" : "switch";
    o["bri"] = v.has_bri;
    if (v.has_ct) {
      JsonArray ct = o["ct"].to<JsonArray>();
      ct.add(v.ct_min);
      ct.add(v.ct_max);
    }
    if (v.color) o["color"] = (v.color & COLOR_HS) ? "hs" : "xy";
    o["online"] = v.online;
    JsonObject st = o["state"].to<JsonObject>();
    if (v.known) st["on"] = v.on;
    if (v.bri >= 0) st["bri"] = v.bri_pct();
    if (v.ct >= 0) st["ct"] = v.ct;
    if (v.hue >= 0) st["hue"] = v.hue;
    if (v.sat >= 0) st["sat"] = v.sat;
    if (v.cx >= 0) st["x"] = v.cx;
    if (v.cy >= 0) st["y"] = v.cy;
    if (!v.cmode.empty()) st["mode"] = v.cmode;
  }
  // Gasflaschen (Truma LevelControl) als eigene Geraeteart
  uint16_t iv = truma_interval();
  for (auto &g : truma_list()) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = g.key;
    o["ieee"] = g.mac;
    o["name"] = g.name;
    auto it = lay.names.find(g.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : g.name;
    o["model"] = "LevelControl";
    o["vendor"] = "Truma";
    o["kind"] = "gas";
    o["online"] = g.has_reading && (g.age_s < 0 || g.age_s < iv * 60 * 3);
    JsonObject st = o["state"].to<JsonObject>();
    if (g.has_reading) {
      st["level"] = g.percent;
      st["kg"] = g.kg;
      st["battery"] = g.battery;
      if (g.temperature != MOPEKA_NO_VALUE) st["temp"] = g.temperature;
      if (g.quality != MOPEKA_NO_VALUE) st["quality"] = g.quality;
      st["age"] = g.age_s;
    }
    st["busy"] = g.busy;
    st["status"] = g.status;
  }
  // Mopeka-Tanksensoren: im Editor dieselbe Geraeteart wie die Truma-Gasflaschen
  for (auto &m : mopeka_list()) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = m.key;
    o["ieee"] = m.mac;
    o["name"] = m.name;
    auto it = lay.names.find(m.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : m.name;
    o["model"] = m.model_text;
    o["vendor"] = "Mopeka";
    o["kind"] = "gas";
    o["online"] = m.has && m.age_s >= 0 && m.age_s < 600;
    JsonObject st = o["state"].to<JsonObject>();
    mop_state(st, m);
  }
  // Truma-Heizung – nur die in der Firmware eingeschalteten Bedienteile
  for (const char *key : {TRUMA_HEAT_KEY_CPPLUS, TRUMA_HEAT_KEY_INETX, TRUMA_HEAT_KEY_INETBOX, TRUMA_HEAT_KEY_ALDE}) {
    TrumaHeatInfo h;
    if (!heat_get(key, h)) continue;
    JsonObject o = arr.add<JsonObject>();
    o["key"] = h.key;
    o["ieee"] = h.key == TRUMA_HEAT_KEY_INETX || h.key == TRUMA_HEAT_KEY_INETBOX ? "BLE" : "LIN";
    o["name"] = TXT_HEAT;
    auto it = lay.names.find(h.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : TXT_HEAT;
    bool alde = h.key == TRUMA_HEAT_KEY_ALDE;
    // als std::string: ArduinoJson merkt sich bei const char* nur den Zeiger, h lebt nicht bis zum Serialisieren
    o["model"] = alde ? h.source.substr(5) : std::string(h.key == TRUMA_HEAT_KEY_CPPLUS ? (cpplus_is_combi() ? "Combi" : "CP Plus") : h.key == TRUMA_HEAT_KEY_INETBOX ? "iNet Box" : "iNet X");
    o["vendor"] = alde ? "Alde" : "Truma";
    o["kind"] = "heat";
    o["online"] = h.connected;
    heat_state(o["state"].to<JsonObject>(), h);
  }
  // Weitere Heizungsquellen (Hobby-Box, Webasto, Autoterm …, heat_ext.h)
  for (auto *e : heat_ext_all()) {
    TrumaHeatInfo h;
    if (!e->get || !e->get(h)) continue;
    if (h.key.empty()) h.key = e->key;
    JsonObject o = arr.add<JsonObject>();
    o["key"] = h.key;
    o["ieee"] = e->link;
    std::string nm = h.aircon ? std::string(tr("Klima")) : std::string(TXT_HEAT);
    o["name"] = nm;
    auto it = lay.names.find(h.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : nm;
    o["model"] = h.source;
    o["vendor"] = e->vendor;
    o["kind"] = "heat";
    o["online"] = h.connected;
    heat_state(o["state"].to<JsonObject>(), h);
  }
  // Heizungen an Satelliten (seit 0.2.27): wie eigene, Schluessel "trumaheat:sat/<Satellit>/<art>"
  for (auto &h : panelsat_heat_list()) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = h.key;
    o["ieee"] = "SAT";
    o["name"] = TXT_HEAT;
    auto it = lay.names.find(h.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : std::string(TXT_HEAT) + " · " + h.sat;
    o["model"] = h.source;
    o["vendor"] = h.source.rfind("Alde", 0) == 0 ? "Alde" : "Truma";
    o["kind"] = "heat";
    o["online"] = h.connected;
    o["sat"] = panelsat_via_text(h.key);
    heat_state(o["state"].to<JsonObject>(), h);
  }
  // Victron (Instant Readout)
  for (auto &v : victron_list()) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = v.key;
    o["ieee"] = v.mac;
    o["name"] = v.name;
    auto it = lay.names.find(v.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : v.name;
    o["model"] = victron_kind_text(v.kind);
    o["vendor"] = "Victron";
    o["kind"] = "victron";
    o["vtype"] = vic_type(v.kind);
    o["online"] = v.has && v.age_s >= 0 && v.age_s < (v.kind == VIC_CLIMATE ? 900 : 120);   // Klimasensoren senden selten
    vic_state(o["state"].to<JsonObject>(), v);
  }
  // Akkus mit BMS (Bluetooth): wie ein Batteriewaechter
  for (auto &b : bms_list()) {
    VictronInfo v;
    victron_from_bms(b, v);
    JsonObject o = arr.add<JsonObject>();
    if (!b.sat.empty()) o["sat"] = panelsat_via_text(b.key);   // Geraet an einem Satelliten
    o["key"] = v.key;
    o["ieee"] = v.mac;
    o["name"] = v.name;
    auto it = lay.names.find(v.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : v.name;
    o["model"] = b.model_text.empty() ? std::string(bms_model_text(b.model)) : b.model_text;
    o["vendor"] = bms_model_text(b.model);
    o["kind"] = "victron";
    o["vtype"] = vic_type(v.kind);
    o["online"] = b.connected && b.has;
    vic_state(o["state"].to<JsonObject>(), v);
  }
#if WITH_SATELLITES
  // Satelliten: Gasflaschen, Tanks und Victron von eigenen ESP32 (MQTT/UDP/Bluetooth)
  {
    std::set<std::string> local;
    for (JsonObject o : arr) local.insert(o["key"].as<std::string>());
    for (auto &g : panelsat_truma_list()) {
      if (local.count(g.key)) continue;
      JsonObject o = arr.add<JsonObject>();
      o["key"] = g.key;
      o["ieee"] = g.mac;
      o["name"] = g.name;
      auto it = lay.names.find(g.key);
      o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : g.name;
      o["model"] = "LevelControl";
      o["vendor"] = "Truma";
      o["kind"] = "gas";
      o["sat"] = panelsat_via_text(g.key);
      o["online"] = g.has_reading && g.status != "Satellit offline";
      JsonObject st = o["state"].to<JsonObject>();
      if (g.has_reading) {
        st["level"] = g.percent;
        st["kg"] = g.kg;
        st["battery"] = g.battery;
        if (g.temperature != MOPEKA_NO_VALUE) st["temp"] = g.temperature;
        if (g.quality != MOPEKA_NO_VALUE) st["quality"] = g.quality;
        st["age"] = g.age_s;
      }
      st["busy"] = g.busy;
      st["status"] = g.status;
    }
    for (auto &m : panelsat_mopeka_list()) {
      if (local.count(m.key)) continue;
      JsonObject o = arr.add<JsonObject>();
      o["key"] = m.key;
      o["ieee"] = m.mac;
      o["name"] = m.name;
      auto it = lay.names.find(m.key);
      o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : m.name;
      o["model"] = m.model_text;
      o["vendor"] = "Mopeka";
      o["kind"] = "gas";
      o["sat"] = panelsat_via_text(m.key);
      o["online"] = m.has && m.age_s >= 0 && m.age_s < 600;
      mop_state(o["state"].to<JsonObject>(), m);
    }
    for (auto &v : panelsat_victron_list()) {
      if (local.count(v.key)) continue;
      JsonObject o = arr.add<JsonObject>();
      o["key"] = v.key;
      o["ieee"] = v.mac;
      o["name"] = v.name;
      auto it = lay.names.find(v.key);
      o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : v.name;
      o["model"] = victron_kind_text(v.kind);
#if WITH_VOTRONIC
      o["vendor"] = v.key.rfind("vot:", 0) == 0 ? "Votronic" : v.key == LEVEL_KEY ? "Wasserwaage" : v.key == AUDIO_KEY ? "Musik" : "Victron";
#else
      o["vendor"] = "Victron";
#endif
      o["kind"] = "victron";
      o["vtype"] = vic_type(v.kind);
      o["sat"] = panelsat_via_text(v.key);
      o["online"] = v.has && v.age_s >= 0 && v.age_s < (v.kind == VIC_CLIMATE ? 900 : 120);   // Klimasensoren senden selten
      vic_state(o["state"].to<JsonObject>(), v);
    }
  }
  // Satelliten: eigene Anschluesse (Tanksonden, DS18B20, Analog, Neigung, Eingaenge, Schalter)
  std::vector<std::string> ne_ids;   // Punkte des Nordelettronica-E-Blocks (Seite "E-Block")
  for (auto &p : rs485_ne_points()) ne_ids.push_back(p.id);
  std::vector<std::string> ars_ids;   // Punkte des ArSilicii-E-Blocks
  for (auto &p : rs485_ars_points()) ars_ids.push_back(p.id);
  std::vector<std::string> sw_ids;   // Swift/Sterling: Punkte der Seite "E-Block"
  for (auto &p : swiftcan_page_points()) sw_ids.push_back(p.id);
  std::vector<std::string> sat_nodes;   // echte Satelliten (Swift/Sterling am Satelliten gehoert auch auf die Seite)
  for (auto &x : panelsat_nodes()) sat_nodes.push_back(x.id);
  for (auto &p : panelsat_point_list()) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = p.key;
    o["ieee"] = p.sat + "/" + p.id;
    o["name"] = p.name;
    auto it = lay.names.find(p.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : p.name;
    o["model"] = std::string(sat_kind_name(p.kind));
    // aus MQTT-Discovery (ESPHome …) bzw. Zigbee2MQTT, kein echter Satellit
    const bool mq = p.sat == MQD_SAT_ID || p.sat == MQD_Z2M_SAT_ID;
    o["vendor"] = p.sat == MQD_Z2M_SAT_ID ? "Zigbee2MQTT" : mq ? "MQTT" : "Satellit";
    o["kind"] = "satio";
    o["sio"] = std::string(sat_kind_name(p.kind));
    if (p.sat == "CBE" || (p.sat == RS485_SAT_ID && std::find(ne_ids.begin(), ne_ids.end(), p.id) != ne_ids.end()))
      o["eb"] = p.sat == "CBE" ? "CBE DS-300" : "Nordelettronica";   // E-Block (ganze Seite)
    else if (p.sat == RS485_SAT_ID && std::find(ars_ids.begin(), ars_ids.end(), p.id) != ars_ids.end())
      o["eb"] = "ArSilicii";
    else if ((p.sat == SWIFT_SAT_ID && std::find(sw_ids.begin(), sw_ids.end(), p.id) != sw_ids.end()) ||
             (swiftcan_sat_page_point(p) && std::find(sat_nodes.begin(), sat_nodes.end(), p.sat) != sat_nodes.end()))
      o["eb"] = "Swift / Sterling";
    o["sat"] = panelsat_via_text(p.key);
    o["online"] = p.status != "Satellit offline" && !(mq && p.status == tr("offline"));
    JsonObject st = o["state"].to<JsonObject>();
    st["ok"] = p.ok;
    if (p.ok && !isnan(p.value)) st["value"] = p.value;
    if (!p.unit.empty()) st["unit"] = p.unit;
    if (p.cls) st["class"] = std::string(sat_class_name(p.cls));
    st["on"] = p.on;
    if (p.confirm_off) st["confirm"] = true;   // Ausschalten nur nach Rueckfrage
    if (p.ctl) {   // Bedienart fremder Geraete (SPC_*: Rollo, Klima …) und was sich einstellen laesst
      st["ctl"] = p.ctl;
      PointCtl c;
      if (panelsat_point_ctl(p.key, c)) {
        JsonObject pc = st["pc"].to<JsonObject>();
        if (c.settable) pc["set"] = true;
        if (c.has_pos) pc["hp"] = true;
        if (c.has_stop) pc["hs"] = true;
        if (c.has_target) pc["ht"] = true;
        if (c.has_mode) pc["hm"] = true;
        if (c.has_power) pc["hw"] = true;
        if (!isnan(c.value)) pc["v"] = c.value;
        if (!isnan(c.target)) pc["tg"] = c.target;
        pc["min"] = c.vmin;
        pc["max"] = c.vmax;
        pc["step"] = c.step;
        if (!c.unit.empty()) pc["u"] = c.unit;
        if (c.pos >= 0) pc["pos"] = c.pos;
        if (c.moving) pc["mv"] = c.moving;
        if (!c.text.empty()) pc["tx"] = c.text;
        if (!c.action.empty()) pc["ac"] = mqd_mode_text(c.action);
        if (!c.opts.empty()) {   // [Wert, Anzeige]
          JsonArray o = pc["o"].to<JsonArray>();
          for (auto &x : c.opts) {
            JsonArray e = o.add<JsonArray>();
            e.add(x);
            e.add(c.ctl == SPC_SELECT ? x : mqd_mode_text(x));
          }
        }
      }
    }
    if (p.kind == SP_TANK) {
      st["probes"] = p.probes;
      st["n"] = p.probes_n;
      if (p.odd) st["odd"] = true;
    }
    if (!p.status.empty()) st["status"] = p.status;
  }
#endif
  // Victron Cerbo GX (MQTT): Solar, Netz, Ladegeraet, Batterie, DC-System
  for (auto &v : cerbo_list()) {
    JsonObject o = arr.add<JsonObject>();
    o["key"] = v.key;
    o["ieee"] = "Cerbo GX";
    o["name"] = v.name;
    auto it = lay.names.find(v.key);
    o["label"] = it != lay.names.end() && !it->second.empty() ? it->second : v.name;
    o["model"] = std::string("Cerbo GX – ") + victron_kind_text(v.kind);
    o["vendor"] = "Victron";
    o["kind"] = "victron";
    o["vtype"] = vic_type(v.kind);
    o["online"] = v.age_s == 0;
    vic_state(o["state"].to<JsonObject>(), v);
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// ---------------------------------------------------------------- Layout
static esp_err_t h_layout_get(httpd_req_t *req) { return send_json(req, layout_json()); }

#if WITH_GXOV
// Victron-Uebersicht, Unterseite "Füllstände": alle Tanks und Temperatursensoren (GX und am Panel) – der Webeditor
// zeigt sie zum An-/Abwaehlen (Page::hide)
static esp_err_t h_gxov_levels(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  JsonArray a = d["items"].to<JsonArray>();
  for (auto &l : gxov_levels()) {
    JsonObject o = a.add<JsonObject>();
    o["key"] = l.key;
    o["name"] = l.name;
    o["src"] = l.src;
    o["tank"] = l.tank;
    o["value"] = gxov_level_value(l);
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
#endif

static esp_err_t h_layout_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256 * 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere oder zu große Anfrage");
  std::string msg;
  int code = layout_store_json(body, len, query(req, "force") == "1", msg);
  heap_caps_free(body);
  if (code == 409) return send_err(req, "409 Conflict", msg);
  if (code != 200) return send_err(req, code == 400 ? "400 Bad Request" : "500 Internal Server Error", msg);
  app_post(EV_LAYOUT_CHANGED);
  return send_json(req, "{\"ok\":true,\"rev\":" + std::to_string(layout_get().rev) + "}");
}


// ---------------------------------------------------------------- Hintergruende
static bool valid_page(const std::string &p) {
  if (p.empty() || p.size() > 16) return false;
  for (char c : p)
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
  return true;
}

static esp_err_t h_bg_get(httpd_req_t *req) {
  std::string page = query(req, "page");
  if (!valid_page(page)) return send_err(req, "400 Bad Request", "Seite fehlt");
  std::string path = bg_jpg_path(page);
  FILE *f = path.empty() ? nullptr : fopen(path.c_str(), "rb");
  if (!f) return send_err(req, "404 Not Found", "Kein Hintergrund");
  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  char *buf = (char *)malloc(8192);
  size_t n;
  while (buf && (n = fread(buf, 1, 8192, f)) > 0) {
    if (httpd_resp_send_chunk(req, buf, n) != ESP_OK) break;
  }
  free(buf);
  fclose(f);
  return httpd_resp_send_chunk(req, nullptr, 0);
}

static esp_err_t h_bg_post(httpd_req_t *req) {
  std::string page = query(req, "page");
  if (!valid_page(page)) return send_err(req, "400 Bad Request", "Seite fehlt");
  if (query(req, "delete") == "1") {
    bg_remove(page);
    layout_refresh_bg();
    app_post(EV_BG_CHANGED, nullptr, page.c_str());
    return send_ok(req);
  }
  if (query(req, "fmt") != "jpg") return send_err(req, "400 Bad Request", "Hintergrund muss als JPEG kommen (fmt=jpg)");
  size_t len = req->content_len;
  if (len == 0 || len > BG_JPG_MAX) return send_err(req, "400 Bad Request", "Bild ist zu groß (höchstens 2 MB)");
  bool on_sd = sd_ok();
  uint64_t room = on_sd ? sd_free() : (uint64_t)(LittleFS.totalBytes() - LittleFS.usedBytes()) + std::max<long>(0, fs_size(bg_jpg_path(page)));
  if (room < len + 128 * 1024) return send_err(req, "400 Bad Request", on_sd ? "SD-Karte ist voll" : "Zu wenig Speicher im Panel – SD-Karte einstecken");
  size_t got;
  char *buf = read_body(req, BG_JPG_MAX, got);
  if (!buf) return send_err(req, "500 Internal Server Error", "Übertragung abgebrochen");
  int w, h;
  if (!bg_jpeg_size((const uint8_t *)buf, got, w, h) || w != LCD_H_RES || h != LCD_V_RES) {
    heap_caps_free(buf);
    return send_err(req, "400 Bad Request", "Bild muss ein JPEG in der Bildschirmgröße sein");
  }
  bg_remove(page);   // auch alte Kopien (Flash bzw. Rohbild) loswerden
  bool ok = fs_write(bg_store_path(page), buf, got);
  heap_caps_free(buf);
  layout_refresh_bg();
  app_post(EV_BG_CHANGED, nullptr, page.c_str());
  if (!ok) return send_err(req, "500 Internal Server Error", on_sd ? "Schreiben auf die SD-Karte fehlgeschlagen" : "Speichern im Flash fehlgeschlagen");
  return send_ok(req);
}

// ---------------------------------------------------------------- Screenshot (Debug)
// GET /api/screenshot = Bildspeicher als BMP (24 Bit) zum Herunterladen. Liest direkt aus dem PSRAM, Puffer fuer ein
// paar Zeilen nur waehrend der Uebertragung. Ohne Bildspeicher (SPI-Displays) 404.
static esp_err_t h_screenshot_get(httpd_req_t *req) {
  const uint16_t *fb = (const uint16_t *)board_framebuffer();
  if (!fb) return send_err(req, "404 Not Found", "Dieses Display hat keinen Bildspeicher");
  const int w = LCD_H_RES, h = LCD_V_RES, rows = 4;
  const size_t stride = ((size_t)w * 3 + 3) & ~(size_t)3;
  uint8_t *buf = (uint8_t *)heap_caps_malloc(stride * rows, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf) return send_err(req, "500 Internal Server Error", "Kein Speicher");
  memset(buf, 0, stride * rows);
  uint8_t hd[54] = {'B', 'M'};
  auto le32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) hd[at + i] = (uint8_t)(v >> (8 * i)); };
  le32(2, 54 + stride * h);   // Dateigroesse
  le32(10, 54);               // Beginn der Pixel
  le32(14, 40);               // BITMAPINFOHEADER
  le32(18, w);
  le32(22, h);                // positiv = unterste Zeile zuerst
  hd[26] = 1;                 // Ebenen
  hd[28] = 24;                // Bit je Pixel
  le32(34, stride * h);
  le32(38, 2835);             // 72 dpi
  le32(42, 2835);
  char name[64];
  time_t now = time(nullptr);
  struct tm t;
  if (now > 1700000000 && localtime_r(&now, &t)) strftime(name, sizeof(name), "screenshot-%Y%m%d-%H%M%S.bmp", &t);
  else snprintf(name, sizeof(name), "screenshot-%lu.bmp", (unsigned long)(millis() / 1000));
  std::string cd = std::string("attachment; filename=\"") + name + "\"";
  httpd_resp_set_type(req, "image/bmp");
  httpd_resp_set_hdr(req, "Content-Disposition", cd.c_str());
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  esp_err_t e = httpd_resp_send_chunk(req, (const char *)hd, sizeof(hd));
  for (int y = h - 1; e == ESP_OK && y >= 0;) {
    int n = 0;
    for (; n < rows && y >= 0; n++, y--) {
      const uint16_t *src = fb + (size_t)y * w;
      uint8_t *d = buf + stride * n;
      for (int x = 0; x < w; x++) {
        uint16_t px = src[x];
        uint8_t r = (px >> 11) & 31, g = (px >> 5) & 63, b = px & 31;
        *d++ = (uint8_t)((b << 3) | (b >> 2));
        *d++ = (uint8_t)((g << 2) | (g >> 4));
        *d++ = (uint8_t)((r << 3) | (r >> 2));
      }
    }
    e = httpd_resp_send_chunk(req, (const char *)buf, stride * n);
  }
  heap_caps_free(buf);
  return e == ESP_OK ? httpd_resp_send_chunk(req, nullptr, 0) : e;
}

// ---------------------------------------------------------------- Eigenes Startbild (seit 0.2.28)
// GET /api/splash = eigenes Bild (404 = keins); POST Body = JPEG in Bildschirmgroesse (vom Editor zugeschnitten),
// ?delete=1 = zurueck zum eingebauten. Liegt auf der SD-Karte (falls gesteckt), sonst im Flash; gilt ab dem naechsten Start.
static esp_err_t h_splash_get(httpd_req_t *req) {
  std::string path = splash_custom_path();
  FILE *f = path.empty() ? nullptr : fopen(path.c_str(), "rb");
  if (!f) return send_err(req, "404 Not Found", "Kein eigenes Startbild");
  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  char *buf = (char *)malloc(8192);
  size_t n;
  while (buf && (n = fread(buf, 1, 8192, f)) > 0) {
    if (httpd_resp_send_chunk(req, buf, n) != ESP_OK) break;
  }
  free(buf);
  fclose(f);
  return httpd_resp_send_chunk(req, nullptr, 0);
}

static esp_err_t h_splash_post(httpd_req_t *req) {
  if (!splash_available()) return send_err(req, "400 Bad Request", "Diese Firmware hat kein Startbild");
  if (query(req, "delete") == "1") {
    unlink(SPLASH_SD_PATH);
    unlink(SPLASH_LFS_PATH);
    return send_ok(req);
  }
  size_t len = req->content_len;
  if (len == 0 || len > BG_JPG_MAX) return send_err(req, "400 Bad Request", "Bild ist zu groß (höchstens 2 MB)");
  bool on_sd = sd_ok();
  uint64_t room = on_sd ? sd_free() : (uint64_t)(LittleFS.totalBytes() - LittleFS.usedBytes()) + std::max<long>(0, fs_size(SPLASH_LFS_PATH));
  if (room < len + 128 * 1024) return send_err(req, "400 Bad Request", on_sd ? "SD-Karte ist voll" : "Zu wenig Speicher im Panel – SD-Karte einstecken");
  size_t got;
  char *buf = read_body(req, BG_JPG_MAX, got);
  if (!buf) return send_err(req, "500 Internal Server Error", "Übertragung abgebrochen");
  int w, h;
  if (!bg_jpeg_size((const uint8_t *)buf, got, w, h) || w != LCD_H_RES || h != LCD_V_RES) {
    heap_caps_free(buf);
    return send_err(req, "400 Bad Request", "Bild muss ein JPEG in der Bildschirmgröße sein");
  }
  if (on_sd) fs_mkdirs(SD_DIR);
  bool ok = fs_write(on_sd ? SPLASH_SD_PATH : SPLASH_LFS_PATH, buf, got);
  heap_caps_free(buf);
  if (!ok) return send_err(req, "500 Internal Server Error", on_sd ? "Schreiben auf die SD-Karte fehlgeschlagen" : "Speichern im Flash fehlgeschlagen");
  unlink(on_sd ? SPLASH_LFS_PATH : SPLASH_SD_PATH);   // nur eine Kopie behalten
  return send_ok(req);
}

// ---------------------------------------------------------------- Eigene Kachel-Symbole (PNG)
#if WITH_USER_ICONS
static esp_err_t h_icons_get(httpd_req_t *req) { return send_json(req, user_icons_json()); }

// POST /api/icons?name=<name>  Body = PNG (vom Editor auf 96 px gebracht) -> Flash; ?delete=1 loescht (nur Flash);
// ?rescan=1 liest Flash und SD-Karte neu ein (nach Kartenwechsel)
static esp_err_t h_icons_post(httpd_req_t *req) {
  if (query(req, "rescan") == "1") {
    app_post(EV_ICONS_CHANGED);
    return send_ok(req);
  }
  std::string name = query(req, "name");
  if (!user_icons_valid_name(name.c_str())) return send_err(req, "400 Bad Request", "Name: 1–20 Zeichen aus a–z, 0–9, - und _");
  if (query(req, "delete") == "1") {
    if (!user_icons_remove(name.c_str())) return send_err(req, "404 Not Found", "Symbol liegt nicht im Flash (SD-Karte am PC bearbeiten)");
    app_post(EV_ICONS_CHANGED);
    return send_ok(req);
  }
  size_t len = req->content_len;
  if (len < 8 || len > USER_ICON_PNG_MAX) return send_err(req, "400 Bad Request", "PNG fehlt oder ist zu groß (höchstens 300 KB)");
  size_t got;
  char *buf = read_body(req, USER_ICON_PNG_MAX, got);
  if (!buf) return send_err(req, "500 Internal Server Error", "Übertragung abgebrochen");
  std::string err;
  bool ok = user_icons_store(name.c_str(), (const uint8_t *)buf, got, err);
  heap_caps_free(buf);
  if (!ok) return send_err(req, "400 Bad Request", err);
  app_post(EV_ICONS_CHANGED);
  return send_ok(req);
}

// GET /api/icon?name=<name> -> die PNG-Datei (Vorschau im Editor und in der Live-Ansicht)
static esp_err_t h_icon_file(httpd_req_t *req) {
  std::string path;
  if (!user_icons_path(query(req, "name").c_str(), path)) return send_err(req, "404 Not Found", "Unbekanntes Symbol");
  FILE *f = fopen(path.c_str(), "rb");
  if (!f) return send_err(req, "404 Not Found", "Datei fehlt");
  httpd_resp_set_type(req, "image/png");
  httpd_resp_set_hdr(req, "Cache-Control", "max-age=86400");   // der Editor haengt ?v= an, wenn sich etwas aendert
  char *buf = (char *)malloc(4096);
  size_t n;
  while ((n = fread(buf, 1, 4096, f)) > 0)
    if (httpd_resp_send_chunk(req, buf, n) != ESP_OK) break;
  free(buf);
  fclose(f);
  return httpd_resp_send_chunk(req, nullptr, 0);
}
#endif

// ---------------------------------------------------------------- Sicherung (SD-Karte)
static esp_err_t h_backup_get(httpd_req_t *req) { return send_json(req, backup_list_json()); }

static esp_err_t h_backup_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string msg;
  if (d["create"] | false) {
    std::string name;
    if (!backup_create(name, msg)) return send_err(req, "400 Bad Request", msg);
    JsonDocument r(&s_ps);
    r["ok"] = true;
    r["name"] = name;
    std::string s;
    serializeJson(r, s);
    return send_json(req, s);
  }
  if (d["restore"].is<const char *>()) {
    if (!backup_restore((const char *)d["restore"], msg)) return send_err(req, "500 Internal Server Error", msg);
    app_post(EV_REBOOT);   // Einstellungen und Layout werden beim Start neu gelesen
    return send_ok(req);
  }
  if (d["delete"].is<const char *>()) {
    if (!backup_delete((const char *)d["delete"], msg)) return send_err(req, "400 Bad Request", msg);
    return send_ok(req);
  }
  return send_err(req, "400 Bad Request", "Unbekannter Befehl");
}

// ---------------------------------------------------------------- Einstellungen
static esp_err_t h_settings_get(httpd_req_t *req) {
  Settings st = settings_copy();
  JsonDocument d(&s_ps);
  d["hostname"] = st.hostname;
  d["tz"] = st.tz;
  JsonObject ble = d["ble"].to<JsonObject>();
  ble["truma"] = (st.ble_protos & BLE_P_TRUMA) != 0;
  ble["mopeka"] = (st.ble_protos & BLE_P_MOPEKA) != 0;
  ble["victron"] = (st.ble_protos & BLE_P_VICTRON) != 0;
  if (inetx_enabled()) ble["inetx"] = (st.ble_protos & BLE_P_INETX) != 0;
  if (hymer_enabled()) ble["hymer"] = (st.ble_protos & BLE_P_HYMER) != 0;
  if (inetbox_enabled()) ble["inetbox"] = (st.ble_protos & BLE_P_INETBOX) != 0;
  // Bluetooth am Panel aus: gespeicherte Einstellung und Stand seit dem Start (wirkt erst nach Neustart)
  d["bt_off"] = st.bt_off;
  d["bt_off_now"] = bt_panel_off();
  d["mqtt"]["on"] = st.mqtt_on;
  d["mqtt"]["host"] = st.mqtt_host;
  d["mqtt"]["port"] = st.mqtt_port;
  d["mqtt"]["user"] = st.mqtt_user;
  d["mqtt"]["base"] = st.mqtt_base;
  d["mqtt"]["base_def"] = DEFAULT_MQTT_BASE;   // Vorgabe: leeres Feld im Editor = dieser Wert
  d["mqtt"]["has_pass"] = !st.mqtt_pass.isEmpty();
  d["mqtt"]["auto"] = st.mqtt_auto;
  {
    MqdInfo mi = mqd_info();
    JsonObject md = d["mqd"].to<JsonObject>();
    md["avail"] = (bool)WITH_MQTT_DISCO;
    md["on"] = mqd_enabled();
    md["prefix"] = mqd_prefix();
    md["entities"] = mi.entities;
    md["devices"] = mi.devices;
    md["skipped"] = mi.skipped;
  }
  d["broker"]["avail"] = (bool)WITH_BROKER;   // eingebauter Broker (nur P4)
  d["broker"]["on"] = st.broker_on;
  d["broker"]["user"] = st.broker_user;
  d["broker"]["has_pass"] = !st.broker_pass.isEmpty();
  {
    BrokerInfo bi = broker_info();
    d["broker"]["running"] = bi.running;
    d["broker"]["clients"] = bi.clients;
    d["broker"]["retained"] = bi.retained;
    d["broker"]["retained_kb"] = (uint32_t)(bi.retained_bytes / 1024);
    d["broker"]["msgs"] = bi.msgs;
  }
  d["wifi"]["ssid"] = st.wifi_ssid;
#if WITH_WIFI2
  d["wifi2"]["ssid"] = wifi2_ssid();   // Passwort nie
  d["wifi2"]["active"] = net_on_wifi2() && net_connected();
#endif
  d["net"]["mode"] = st.net_mode;
  d["net"]["ap_ssid"] = st.ap_ssid;
  d["net"]["ap_pass"] = st.ap_pass;   // steht ohnehin am Panel; noetig, um es dem Nutzer anzuzeigen
  d["net"]["ap_channel"] = st.ap_channel;
  d["display"]["brightness"] = st.brightness;
  d["display"]["dim_after"] = st.dim_after;
  d["display"]["dim_level"] = st.dim_level;
  d["display"]["saver"] = st.saver;
  d["display"]["saver_recolor"] = st.saver_recolor;
  d["display"]["bar_min"] = st.bar_min;
  d["display"]["small_tiles"] = st.small_tiles;
  d["display"]["saver_logo"] = LittleFS.exists("/saver_logo.bin");
  d["display"]["splash_ok"] = splash_available();
  d["display"]["splash"] = !splash_custom_path().empty();
#if UI_LEDRING
  d["display"]["ring_knob"] = st.ring_knob;
  d["display"]["ring_warn"] = st.ring_warn;
  d["display"]["ring_warn_pct"] = st.ring_warn_pct;
  d["display"]["ring_bri"] = st.ring_bri;
#endif
  d["net"]["web_mode"] = st.web_mode;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

static esp_err_t h_settings_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 4096, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  Settings *st = new Settings(settings_copy());
  if (d["hostname"].is<const char *>()) st->hostname = (const char *)d["hostname"];
  if (d["tz"].is<const char *>()) st->tz = (const char *)d["tz"];
  if (!d["ble"].isNull()) {
    auto set_proto = [&](const char *k, uint16_t p) {
      if (d["ble"][k].is<bool>()) st->ble_protos = d["ble"][k].as<bool>() ? (st->ble_protos | p) : (st->ble_protos & ~p);
    };
    set_proto("truma", BLE_P_TRUMA);
    set_proto("mopeka", BLE_P_MOPEKA);
    set_proto("victron", BLE_P_VICTRON);
    set_proto("inetx", BLE_P_INETX);
    set_proto("hymer", BLE_P_HYMER);
    if (inetbox_enabled()) set_proto("inetbox", BLE_P_INETBOX);
  }
  if (d["bt_off"].is<bool>()) st->bt_off = d["bt_off"].as<bool>();   // gespeichert, wirkt nach dem Neustart
  JsonObject m = d["mqtt"];
  if (!m.isNull()) {
    if (m["host"].is<const char *>()) st->mqtt_host = (const char *)m["host"];
    if (m["port"].is<int>()) st->mqtt_port = constrain((int)m["port"], 1, 65535);
    if (m["user"].is<const char *>()) st->mqtt_user = (const char *)m["user"];
    if (m["base"].is<const char *>()) {   // Rand-Leerzeichen und "/" vorn/hinten weg; leer = Vorgabe (siehe unten)
      String b = (const char *)m["base"];
      b.trim();
      while (b.startsWith("/")) b.remove(0, 1);
      while (b.endsWith("/")) b.remove(b.length() - 1);
      if (b.indexOf('#') < 0 && b.indexOf('+') < 0) st->mqtt_base = b;   // Platzhalterzeichen: alten Wert behalten
    }
    if (m["pass"].is<const char *>() && strlen((const char *)m["pass"]) > 0) st->mqtt_pass = (const char *)m["pass"];
    if (m["clear_pass"] | false) st->mqtt_pass = "";
    if (m["auto"].is<bool>()) st->mqtt_auto = m["auto"].as<bool>();
    if (m["on"].is<bool>()) st->mqtt_on = m["on"].as<bool>();
  }
  JsonObject mdq = d["mqd"];
  if (!mdq.isNull() && (mdq["on"].is<bool>() || mdq["prefix"].is<const char *>()))
    mqd_set(mdq["on"] | mqd_enabled(), std::string(mdq["prefix"] | mqd_prefix().c_str()));
  JsonObject bk = d["broker"];
  if (!bk.isNull()) {
    if (bk["on"].is<bool>()) st->broker_on = bk["on"].as<bool>();
    if (bk["user"].is<const char *>()) st->broker_user = (const char *)bk["user"];
    if (bk["pass"].is<const char *>() && strlen((const char *)bk["pass"]) > 0) st->broker_pass = (const char *)bk["pass"];
    if (bk["clear_pass"] | false) st->broker_pass = "";
  }
  JsonObject n = d["net"];
  if (!n.isNull()) {
    if (n["mode"].is<int>()) st->net_mode = constrain((int)n["mode"], 0, UI_HEADLESS ? 2 : 3);   // ohne Display nie "WLAN aus"
    if (n["ap_ssid"].is<const char *>() && strlen((const char *)n["ap_ssid"]) > 0)
      st->ap_ssid = String((const char *)n["ap_ssid"]).substring(0, 32);
    if (n["ap_pass"].is<const char *>()) {
      String pw = (const char *)n["ap_pass"];
      if (pw.length() > 0 && (pw.length() < 8 || pw.length() > 63)) {
        delete st;
        return send_err(req, "400 Bad Request", "Das WLAN-Passwort braucht 8 bis 63 Zeichen");
      }
      if (pw.length() >= 8) st->ap_pass = pw;
    }
    if (n["ap_channel"].is<int>()) st->ap_channel = constrain((int)n["ap_channel"], 1, 13);
    if (n["web_mode"].is<int>()) st->web_mode = UI_WEB_SETUP ? 0 : ((int)n["web_mode"] ? 1 : 0);   // ohne Menue immer an
  }
  JsonObject di = d["display"];
  if (!di.isNull()) {
    if (di["brightness"].is<int>()) st->brightness = constrain((int)di["brightness"], 3, 100);
    if (di["dim_after"].is<int>()) st->dim_after = constrain((int)di["dim_after"], 0, 7200);
    if (di["dim_level"].is<int>()) st->dim_level = constrain((int)di["dim_level"], 0, 100);
    if (di["saver"].is<int>()) st->saver = constrain((int)di["saver"], 0, 4);
    if (di["saver_recolor"].is<bool>()) st->saver_recolor = di["saver_recolor"].as<bool>();
    if (di["bar_min"].is<bool>()) st->bar_min = di["bar_min"].as<bool>();
    if (di["small_tiles"].is<bool>()) st->small_tiles = di["small_tiles"].as<bool>();
#if UI_LEDRING
    if (di["ring_knob"].is<bool>()) st->ring_knob = di["ring_knob"].as<bool>();
    if (di["ring_warn"].is<bool>()) st->ring_warn = di["ring_warn"].as<bool>();
    if (di["ring_warn_pct"].is<int>()) st->ring_warn_pct = constrain((int)di["ring_warn_pct"], 1, 90);
    if (di["ring_bri"].is<int>()) st->ring_bri = constrain((int)di["ring_bri"], 0, 100);
#endif
  }
  st->hostname.trim();
  st->mqtt_host.trim();
  if (st->hostname.isEmpty()) st->hostname = DEFAULT_HOSTNAME;
  if (st->mqtt_base.isEmpty()) st->mqtt_base = DEFAULT_MQTT_BASE;
  Settings cur = settings_copy();
  bool restart = cur.net_mode != st->net_mode || cur.ap_ssid != st->ap_ssid || cur.ap_pass != st->ap_pass ||
                 cur.ap_channel != st->ap_channel || cur.hostname != st->hostname;
  if (!app_post(EV_SETTINGS_CHANGED, st)) {
    delete st;
    return send_err(req, "503 Service Unavailable", "Panel ist beschäftigt");
  }
  return send_json(req, restart ? "{\"ok\":true,\"restart\":true}" : "{\"ok\":true}");
}

static esp_err_t h_time_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (!net_time_valid()) net_set_time(d["epoch"] | 0UL);
  return send_ok(req);
}

// Im Panel-WLAN ohne Internet: alle unbekannten Adressen auf den Editor umleiten (Anmeldeseite am Handy)
// Unbekannte Adresse im Panel-WLAN: auf die Panel-Seite umleiten. Das faengt auch die Pruefadressen der Handys ab
// (Android /generate_204, Apple /hotspot-detect.html, Windows /connecttest.txt …) – das Handy zeigt dann die
// Anmeldeseite des WLANs, also den Editor (Captive Portal wie bei WLED).
static esp_err_t h_not_found(httpd_req_t *req, httpd_err_code_t) {
  if (net_ap_active()) {
    static char loc[40];
    snprintf(loc, sizeof(loc), "http://%s/", net_ap_ip().c_str());
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", loc);
    return httpd_resp_send(req, nullptr, 0);
  }
  httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Nicht gefunden");
  return ESP_FAIL;
}

static esp_err_t h_wifi_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (!e && (d["scan"] | false)) {   // {"scan":true}: WLAN-Suche anstossen, Ergebnis per GET /api/wifi
    net_web_scan_request();
    return send_ok(req);
  }
#if WITH_WIFI2
  // {"wifi2":{"ssid":"…","pass":"…"}}: Ausweich-WLAN (ssid "" = entfernen; pass fehlt/leer = Passwort unveraendert,
  // bei einem neuen Netznamen ohne Passwort = offenes WLAN)
  if (!e && d["wifi2"].is<JsonObject>()) {
    String s = d["wifi2"]["ssid"] | "";
    String p = d["wifi2"]["pass"] | "";
    if (s.length() > 32 || p.length() > 63 || (p.length() && p.length() < 8))
      return send_err(req, "400 Bad Request", "Name bis 32 Zeichen, Passwort 8 bis 63 Zeichen");
    bool same = s == wifi2_ssid();
    wifi2_set(s.c_str(), p.length() ? p.c_str() : (same ? nullptr : ""));
    return send_ok(req);
  }
#endif
  if (e || !d["ssid"].is<const char *>()) return send_err(req, "400 Bad Request", "SSID fehlt");
  Settings *st = new Settings(settings_copy());
  st->wifi_ssid = (const char *)d["ssid"];
  st->wifi_pass = d["pass"] | "";
  if (!app_post(EV_WIFI_CHANGED, st)) {
    delete st;
    return send_err(req, "503 Service Unavailable", "Panel ist beschäftigt");
  }
  return send_ok(req);
}

// Ergebnis der WLAN-Suche: {"running":true} oder {"running":false,"failed":false,"nets":[{"ssid","rssi","secure"}]}
static esp_err_t h_wifi_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  std::vector<WifiNet> nets;
  bool failed = false;
  bool done = net_web_scan_result(nets, failed);
  d["running"] = !done;
  if (done) {
    d["failed"] = failed;
    JsonArray a = d["nets"].to<JsonArray>();
    for (auto &n : nets) {
      JsonObject o = a.add<JsonObject>();
      o["ssid"] = n.ssid.c_str();
      o["rssi"] = n.rssi;
      o["secure"] = n.secure;
    }
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"devices":true}: Geraeteliste neu holen, sonst Zustaende neu abfragen
static esp_err_t h_refresh(httpd_req_t *req) {
  size_t len = 0;
  char *body = read_body(req, 256, len);
  bool devices = false;
  if (body) {
    JsonDocument d(&s_ps);
    if (!deserializeJson(d, body, len)) devices = d["devices"] | false;
    heap_caps_free(body);
  }
  if (devices) z2m_reload_devices();
  else z2m_refresh_states();
  return send_ok(req);
}

static esp_err_t h_reboot(httpd_req_t *req) {
  send_ok(req);
  app_post(EV_REBOOT);
  return ESP_OK;
}

#if defined(BOARD_P4) && BOARD_P4
// P4-Board umstellen (Revision/Variante, z. B. Guition JC1060P470 V1/V2) – gilt nach dem Neustart
static esp_err_t h_board_post(httpd_req_t *req) {
  size_t len = 0;
  char *body = read_body(req, 128, len);
  bool ok = false;
  if (body) {
    JsonDocument d(&s_ps);
    if (!deserializeJson(d, body, len)) {
      const P4BoardDef *b = p4_board_find(d["id"] | "");
      ok = b && p4_board_switchable(*b) && p4_board_select(b->id);
    }
    heap_caps_free(body);
  }
  if (!ok) return send_err(req, "400 Bad Request", "Board passt nicht zu dieser Firmware");
  send_ok(req);
  app_post(EV_REBOOT);
  return ESP_OK;
}
#endif

// ---------------------------------------------------------------- Truma LevelControl
static esp_err_t h_truma_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["interval"] = truma_interval();
  d["scanning"] = truma_scan_running();
  d["max"] = TRUMA_MAX_SENSORS;
  JsonArray sa = d["sensors"].to<JsonArray>();
  for (auto &g : truma_list()) {
    JsonObject o = sa.add<JsonObject>();
    o["key"] = g.key;
    o["mac"] = g.mac;
    o["name"] = g.name;
    o["has"] = g.has_reading;
    o["level"] = g.percent;
    o["kg"] = g.kg;
    o["battery"] = g.battery;
    if (g.temperature != MOPEKA_NO_VALUE) o["temp"] = g.temperature;
    if (g.quality != MOPEKA_NO_VALUE) o["quality"] = g.quality;
    o["age"] = g.age_s;
    o["busy"] = g.busy;
    o["status"] = g.status;
  }
  JsonArray fa = d["found"].to<JsonArray>();
  for (auto &f : truma_scan_results()) {
    JsonObject o = fa.add<JsonObject>();
    o["mac"] = f.mac;
    o["type"] = f.addr_type;
    o["rssi"] = f.rssi;
    o["configured"] = f.configured;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// Aktionen: {"interval":10} {"scan":true} {"measure":"mac"|""} {"add":{"mac","type","name"}}
//           {"remove":"mac"} {"rename":{"mac","name"}}
static esp_err_t h_truma_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 2048, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["interval"].is<int>()) truma_set_interval(d["interval"].as<int>());
  if (d["scan"] | false) truma_scan_start();
  if (d["measure"].is<const char *>()) truma_measure(d["measure"].as<const char *>());
  if (!d["add"].isNull()) {
    std::string err = truma_add(d["add"]["mac"] | "", d["add"]["type"] | 0, d["add"]["name"] | "");
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (d["remove"].is<const char *>()) truma_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) truma_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  return send_ok(req);
}

// ---------------------------------------------------------------- Mopeka
static esp_err_t h_mopeka_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["scanning"] = mopeka_discovery_running();
  d["left"] = mopeka_discovery_left_s();   // Restzeit der Suche in Sekunden
  d["max"] = MOPEKA_MAX_SENSORS;
  JsonArray ta = d["tanks"].to<JsonArray>();
  for (size_t i = 0; i < mopeka_tank_count(); i++) {
    const MopekaTank &t = mopeka_tank(i);
    JsonObject o = ta.add<JsonObject>();
    o["name"] = t.name;
    o["empty"] = t.empty_mm;
    o["full"] = t.full_mm;
    o["capacity"] = t.capacity;
  }
  JsonArray sa = d["sensors"].to<JsonArray>();
  for (auto &m : mopeka_list()) {
    JsonObject o = sa.add<JsonObject>();
    o["key"] = m.key;
    o["mac"] = m.mac;
    o["name"] = m.name;
    o["model"] = m.model_text;
    o["medium"] = m.medium == MOP_PROPANE ? "gas" : m.medium == MOP_WATER ? "water" : "air";
    o["tank"] = m.tank == MOPEKA_TANK_CUSTOM ? -1 : m.tank;
    o["empty"] = m.empty_mm;
    o["full"] = m.full_mm;
    o["capacity"] = m.capacity;
    o["rssi"] = m.rssi;
    mop_state(o, m);
  }
  JsonArray fa = d["found"].to<JsonArray>();
  for (auto &f : mopeka_found()) {
    JsonObject o = fa.add<JsonObject>();
    o["mac"] = f.mac;
    o["model"] = f.model_text;
    o["rssi"] = f.rssi;
    o["button"] = f.button;
    o["configured"] = f.configured;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// Aktionen: {"scan":true} {"add":{"mac","name","tank"}} {"remove":"mac"} {"rename":{"mac","name"}}
//           {"tank":{"mac","tank":0..n|-1,"empty","full","capacity"}} {"appscale":{"mac","on"}}
static esp_err_t h_mopeka_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 2048, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["stop"] | false) mopeka_discovery_stop();
  if (d["scan"] | false) {   // Suchdauer in Minuten (1 … 30)
    int mn = d["min"] | 3;
    mopeka_discovery_start(mn < 1 ? 3 : (uint32_t)mn);
  }
  if (!d["add"].isNull()) {
    std::string err = mopeka_add(d["add"]["mac"] | "", d["add"]["name"] | "", d["add"]["tank"] | 0, d["add"]["model"] | -1);
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (d["remove"].is<const char *>()) mopeka_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) mopeka_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (!d["tank"].isNull()) {
    int t = d["tank"]["tank"] | 0;
    std::string err = mopeka_set_tank(d["tank"]["mac"] | "", t < 0 ? MOPEKA_TANK_CUSTOM : t, d["tank"]["empty"] | 0,
                                      d["tank"]["full"] | 0, d["tank"]["capacity"] | 0.0f);
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (!d["appscale"].isNull()) {
    std::string err = mopeka_set_appscale(d["appscale"]["mac"] | "", d["appscale"]["on"] | false);
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  return send_ok(req);
}

#if WITH_HYMER
// ---------------------------------------------------------------- Hymer Connect: Konto, QR-Code, Kopplung
static esp_err_t h_hymer_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["enabled"] = hymer_enabled() && ble_proto_on(BLE_P_HYMER);
  d["paired"] = hymer_paired();
  d["pairing"] = hymer_pairing();
  d["connected"] = hymer_connected();
  d["registered"] = hymer_mobile_registered();
  d["status"] = hymer_status();
  d["has_qr"] = !hymer_cloud_qr().empty();
  d["has_token"] = !hymer_cloud_conf().empty();
  d["has_basic"] = hymer_cloud_has_basic();
  d["brand"] = hymer_cloud_brand();
  d["user"] = hymer_cloud_user();
  d["cloud_state"] = hymer_cloud_state();
  d["cloud_text"] = hymer_cloud_text();
  d["online"] = net_connected();
  if (d["enabled"] && !hymer_paired()) {   // Geraete in der Naehe: antippen = genau mit diesem koppeln
    hymer_browse();
    JsonArray ca = d["cands"].to<JsonArray>();
    for (auto &c : hymer_candidates()) {
      JsonObject o = ca.add<JsonObject>();
      o["mac"] = c.mac;
      o["name"] = c.name;
      o["rssi"] = c.rssi;
      o["hymer"] = c.score >= 2;
    }
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"login":{"user","pass","brand","qr","basic"}} | {"forget_cloud":true}
static esp_err_t h_hymer_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 4096, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  memset(body, 0, len);   // enthaelt das Passwort
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (!hymer_enabled()) return send_err(req, "400 Bad Request", "Hymer ist in der Firmware nicht eingeschaltet");
  if (d["forget_cloud"] | false) {
    hymer_cloud_forget();
    return send_ok(req);
  }
  // Kopplung wie am Panel (Einstellungen > Hymer): danach am Bedienteil "CONNECTION" druecken
  if (d["pair_with"].is<const char *>()) {
    hymer_pair_with(d["pair_with"].as<const char *>());
    return send_ok(req);
  }
  if (d["pair"] | false) {
    hymer_pair_start();
    return send_ok(req);
  }
  if (d["forget"] | false) {
    hymer_forget();
    return send_ok(req);
  }
  if (!d["login"].isNull()) {
    if (!net_connected() && !modem_online()) return send_err(req, "400 Bad Request", "Das Panel hat kein Internet – Camp-WLAN oder Mobilfunk-Modem nötig");
    HymerCloudReq r;
    r.user = d["login"]["user"] | "";
    r.pass = d["login"]["pass"] | "";
    r.brand = d["login"]["brand"] | "hymer";
    r.qr = d["login"]["qr"] | "";
    r.basic = d["login"]["basic"] | "";
    r.own_basic = d["login"]["own_basic"] | false;
    std::string err;
    bool ok = hymer_cloud_start(r, err);
    std::fill(r.pass.begin(), r.pass.end(), 0);
    if (!ok) return send_err(req, "400 Bad Request", err);
  }
  return send_ok(req);
}

#endif
// ---------------------------------------------------------------- Truma-Heizung
static esp_err_t h_heat_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  JsonObject c = d["cpplus"].to<JsonObject>();
  c["enabled"] = cpplus_enabled();
  c["combi"] = cpplus_is_combi();   // CP-Plus-Ersatz: das Panel steuert die Combi direkt
  TrumaHeatInfo h;
  if (cpplus_enabled() && cpplus_get(h)) heat_state(c["state"].to<JsonObject>(), h);
  CpTimer tmr;   // Zeitschaltung des CP Plus (seit 0.2.28)
  if (cpplus_enabled() && cpplus_timer_get(tmr)) {
    JsonObject t = c["timer"].to<JsonObject>();
    t["active"] = tmr.active;
    t["start"] = tmr.start_min;
    t["stop"] = tmr.stop_min;
    if (!isnan(tmr.room_c)) t["room"] = tmr.room_c;
    t["mode"] = tmr.mode;
    t["water"] = WATER_NAMES[tmr.water & 3];
    t["busy"] = tmr.busy;
  }
  CombiExtra cx;
  if (cpplus_is_combi() && combi_extra(cx) && cx.valid) {
    JsonObject e = c["extra"].to<JsonObject>();
    e["antifreeze"] = cx.antifreeze;
    e["supply230"] = cx.supply230;
    e["window"] = cx.window;
    e["room_demand"] = cx.room_demand;
    e["water_demand"] = cx.water_demand;
    e["error"] = cx.error;
    e["state"] = cx.cur_state;
    e["err_class"] = cx.err_class;
    e["err_code"] = cx.err_code;
    e["resetting"] = cx.resetting;
    e["boost_min"] = cx.boost_min;
  }
  JsonObject a = d["alde"].to<JsonObject>();
  a["enabled"] = alde_enabled();
  if (alde_enabled() && alde_get(h)) heat_state(a["state"].to<JsonObject>(), h);
  JsonObject x = d["inetx"].to<JsonObject>();
  x["enabled"] = inetx_enabled() && ble_proto_on(BLE_P_INETX);
  x["paired"] = inetx_paired();
  x["pairing"] = inetx_pairing();
  x["diesel"] = inetx_diesel();
  if (inetx_enabled() && inetx_get(h)) heat_state(x["state"].to<JsonObject>(), h);
  if (WITH_FRESHJET) {   // Dometic FreshJet: Einrichten (an/aus, Geraet waehlen), Werte stehen bei der Klima-Kachel
    JsonObject fj = d["freshjet"].to<JsonObject>();
    fj["on"] = freshjet_on();
    fj["mac"] = freshjet_mac();
    fj["status"] = freshjet_status();
    JsonArray ca = fj["cands"].to<JsonArray>();
    for (auto &cd : freshjet_candidates()) {
      JsonObject o = ca.add<JsonObject>();
      o["mac"] = cd.mac;
      o["name"] = cd.name;
      o["type"] = cd.type;
      o["rssi"] = cd.rssi;
    }
  }
  if (WITH_GREE) {   // Gree-Klimaanlage im WLAN: Einrichten, Werte stehen bei der Klima-Kachel
    JsonObject gr = d["gree"].to<JsonObject>();
    gr["on"] = gree_on();
    gr["mac"] = gree_mac();
    gr["ip"] = gree_ip();
    gr["status"] = gree_status();
    JsonArray ca = gr["cands"].to<JsonArray>();
    for (auto &cd : gree_candidates()) {
      JsonObject o = ca.add<JsonObject>();
      o["mac"] = cd.mac;
      o["ip"] = cd.ip;
      o["name"] = cd.name;
    }
  }
  JsonObject ib = d["inetbox"].to<JsonObject>();
  ib["enabled"] = inetbox_enabled() && ble_proto_on(BLE_P_INETBOX);
  ib["paired"] = inetbox_paired();
  ib["pairing"] = inetbox_pairing();
  ib["ondemand"] = inetbox_ondemand();
  ib["od_min"] = inetbox_ondemand_min();
  if (inetbox_enabled() && inetbox_get(h)) heat_state(ib["state"].to<JsonObject>(), h);
#if WITH_LIN
  // Heizung am LIN-Bus: Geraet, Schnittstelle, Pins (Abschnitt im Reiter Gas/Heizung)
  LinCfg lc = lin_cfg();
  JsonObject l = d["lin"].to<JsonObject>();
  l["cp"] = (bool)WITH_TRUMA_CPPLUS;
  l["alde"] = (bool)WITH_ALDE;
  l["combi"] = (bool)WITH_TRUMA_COMBI;
  l["at"] = (bool)WITH_AUTOTERM;
  l["wb"] = (bool)WITH_WBUS;
  l["th"] = (bool)WITH_THETFORD;
  l["wmin"] = lc.wmin;
  if (lc.dev == LIN_WBUS) l["raw"] = wbus_info();
  l["cv"] = lc.combi;
  l["cpv"] = lc.cpv;
  l["ptx"] = lc.ptx;
  if (lc.dev == LIN_AUTOTERM) l["raw"] = autoterm_raw();
  l["uart_n"] = (int)SOC_UART_HP_NUM;
  l["dev"] = lc.dev;
  l["uart"] = lc.uart;
  l["rx"] = lc.rx;
  l["tx"] = lc.tx;
  l["en"] = lc.en;
  int drx = -1, dtx = -1;
  lin_default_pins(drx, dtx);   // Werks-Buchse dieses Panels (Vorbelegung im Editor)
  l["def_rx"] = drx;
  l["def_tx"] = dtx;
  l["model"] = lc.model;
  l["baud"] = lc.baud;
  l["cks"] = lc.cks;
  l["red_uart"] = lc.red_uart;
  l["red_rx"] = lc.red_rx;
  l["status"] = lin_status();
#endif
#if WITH_CIBUS
  // CI-BUS (Kuehlschrank) – eigener Anschluss neben der LIN-Heizung
  {
    CiCfg cc = cibus_cfg();
    JsonObject ci = d["cibus"].to<JsonObject>();
    ci["uart_n"] = (int)SOC_UART_HP_NUM;
    ci["dev"] = cc.dev;
    ci["uart"] = cc.uart;
    ci["rx"] = cc.rx;
    ci["tx"] = cc.tx;
    ci["en"] = cc.en;
    ci["ctl"] = cc.ctl;
    ci["ext"] = cc.ext;
    ci["status"] = cibus_status();
    ci["scan"] = cibus_scan_result();
    ci["scanning"] = cibus_scanning();
    if (cc.dev >= CI_DOMETIC_RC) ci["raw"] = dometic_ci_info();
  }
#endif
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// Aktionen: {"src":"cpplus"|"inetx"|"inetbox"|"alde", "heat":{"on","target","mode"}, "water":"off|eco|hot|boost",
//            "energy":{"e":"gas|mix|electric","power":900}, "clock":true, "pair":true, "forget":true,
//            "ondemand":true, "od_min":5 (nur iNet Box)}
static esp_err_t h_heat_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
#if WITH_LIN
  // Einstellungen der Heizung am LIN-Bus: {"lin":{"dev":1,"uart":2,"rx":48,"tx":47,"en":-1,"model":3030,...}}
  if (d["lin"].is<JsonObject>()) {
    JsonObject j = d["lin"];
    LinCfg c = lin_cfg();
    auto pin = [](int v) { return (int8_t)constrain(v, -1, (int)SOC_GPIO_PIN_COUNT - 1); };
    if (j["dev"].is<int>()) c.dev = (uint8_t)constrain((int)j["dev"], 0, LIN_DEV_MAX);
    if (j["uart"].is<int>()) c.uart = (int8_t)constrain((int)j["uart"], 1, (int)SOC_UART_HP_NUM - 1);
    if (j["rx"].is<int>()) c.rx = pin(j["rx"]);
    if (j["tx"].is<int>()) c.tx = pin(j["tx"]);
    if (j["en"].is<int>()) c.en = pin(j["en"]);
    if (j["model"].is<int>()) c.model = (uint16_t)(int)j["model"];
    if (j["baud"].is<int>()) c.baud = (uint32_t)(int)j["baud"];
    if (j["cks"].is<int>()) c.cks = (uint8_t)constrain((int)j["cks"], 0, 2);
    if (j["red_uart"].is<int>()) c.red_uart = (int8_t)constrain((int)j["red_uart"], 1, (int)SOC_UART_HP_NUM - 1);
    if (j["red_rx"].is<int>()) c.red_rx = pin(j["red_rx"]);
    if (j["cv"].is<int>()) c.combi = (uint8_t)constrain((int)j["cv"], 0, 3);   // Bit 0 Diesel, Bit 1 Elektro
    if (j["cpv"].is<int>()) c.cpv = (uint8_t)constrain((int)j["cpv"], 0, 4);   // CP Plus: welche Combi dahinter
    if (j["ptx"].is<int>()) c.ptx = pin(j["ptx"]);   // Autoterm: Bedienteil durchschleifen
    if (j["wmin"].is<int>()) c.wmin = (uint8_t)constrain((int)j["wmin"], 10, 255);   // Webasto: Laufzeit
    lin_set_cfg(c);
    return send_ok(req);
  }
#endif
#if WITH_CIBUS
  // CI-BUS: {"cibus":{"dev":2,"uart":1,"rx":5,"tx":6,"en":-1,"ctl":false}}
  if (d["cibus"].is<JsonObject>()) {
    JsonObject j = d["cibus"];
    if (j["scan"] | false) {   // Geraet am Bus erkennen (LIN-Diagnose)
      std::string e = cibus_scan_start();
      if (!e.empty()) return send_err(req, "409 Conflict", e.c_str());
      return send_ok(req);
    }
    CiCfg c = cibus_cfg();
    auto pin = [](int v) { return (int8_t)constrain(v, -1, (int)SOC_GPIO_PIN_COUNT - 1); };
    if (j["dev"].is<int>()) c.dev = (uint8_t)constrain((int)j["dev"], 0, CI_DEV_MAX);
    if (j["uart"].is<int>()) c.uart = (int8_t)constrain((int)j["uart"], 1, (int)SOC_UART_HP_NUM - 1);
    if (j["rx"].is<int>()) c.rx = pin(j["rx"]);
    if (j["tx"].is<int>()) c.tx = pin(j["tx"]);
    if (j["en"].is<int>()) c.en = pin(j["en"]);
    if (j["ctl"].is<bool>()) c.ctl = j["ctl"].as<bool>();
    if (j["ext"].is<int>()) c.ext = (uint8_t)constrain((int)j["ext"], 0, 31);
    cibus_set_cfg(c);
    return send_ok(req);
  }
#endif
  // Heizung an einem Satelliten: {"key":"trumaheat:sat/…", "heat":{..}, "vent":n, "water":"…", "energy":{..}}
  std::string hkey = d["key"] | "";
  // Entkoken (Combi D): {"key":"…","decoke":true|false} – laeuft am Panel (heat_decoke.h)
  if (d["decoke"].is<bool>()) {
    if (hkey.empty()) return send_err(req, "400 Bad Request", "key fehlt");
    if (d["decoke"].as<bool>()) heat_decoke_start(hkey);
    else heat_decoke_stop(hkey);
    return send_ok(req);
  }
  if (panelsat_is_heat_key(hkey)) {
    std::string err;
    bool ok = true;
    if (!d["heat"].isNull())
      ok &= panelsat_heat_set(hkey, d["heat"]["on"] | false, d["heat"]["target"] | 20.0f, d["heat"]["mode"] | 0, &err);
    if (ok && d["vent"].is<int>()) ok &= panelsat_heat_vent(hkey, (uint8_t)constrain((int)d["vent"], 0, 10), &err);
    if (ok && d["fan"].is<int>()) ok &= panelsat_heat_fan(hkey, (uint8_t)constrain((int)d["fan"], 0, 5), &err);
    if (ok && d["water"].is<const char *>()) {
      std::string w = d["water"].as<const char *>();
      ok &= panelsat_heat_water(hkey, w == "eco" ? TW_ECO : w == "hot" ? TW_HOT : w == "boost" ? TW_BOOST : TW_OFF, &err);
    }
    if (ok && !d["energy"].isNull()) {
      std::string en = d["energy"]["e"] | "gas";
      TrumaEnergy te = en == "mix" ? TE_MIX : en == "electric" ? TE_ELECTRIC : en == "none" ? TE_NONE : TE_GAS;
      ok &= panelsat_heat_energy(hkey, te, d["energy"]["power"] | 0, &err);
    }
    return ok ? send_ok(req) : send_err(req, "503 Service Unavailable", err.c_str());
  }
  // Weitere Heizungsquellen (heat_ext.h): gleiche Felder wie oben
  if (heat_ext_find(hkey)) {
    if (!d["heat"].isNull()) heat_ext_heat(hkey, d["heat"]["on"] | false, d["heat"]["target"] | 20.0f, d["heat"]["mode"] | 0);
    if (d["vent"].is<int>()) heat_ext_vent(hkey, (uint8_t)constrain((int)d["vent"], 0, 10));
    if (d["fan"].is<int>()) heat_ext_fan(hkey, (uint8_t)constrain((int)d["fan"], 0, 5));
    if (d["water"].is<const char *>()) {
      std::string w = d["water"].as<const char *>();
      heat_ext_water(hkey, w == "eco" ? TW_ECO : w == "hot" ? TW_HOT : w == "boost" ? TW_BOOST : TW_OFF);
    }
    if (!d["energy"].isNull()) {
      std::string en = d["energy"]["e"] | "gas";
      TrumaEnergy te = en == "mix" ? TE_MIX : en == "electric" ? TE_ELECTRIC : en == "none" ? TE_NONE : TE_GAS;
      heat_ext_energy(hkey, te, d["energy"]["power"] | 0);
    }
    return send_ok(req);
  }
  std::string src = d["src"] | "";
  // Dometic FreshJet einrichten: {"src":"freshjet","on":bool} | {"pick":{"mac","type"}} | {"forget":true}
  if (src == "freshjet") {
    if (!WITH_FRESHJET) return send_err(req, "400 Bad Request", "In dieser Firmware nicht eingebaut");
    if (d["on"].is<bool>()) freshjet_set_on(d["on"].as<bool>());
    if (!d["pick"].isNull()) freshjet_pick(d["pick"]["mac"] | "", d["pick"]["type"] | 0);
    if (d["forget"] | false) freshjet_forget();
    return send_ok(req);
  }
  // Gree-Klimaanlage einrichten: {"src":"gree","on":bool} | {"pick":{"mac","ip"}} | {"forget":true}
  if (src == "gree") {
    if (!WITH_GREE) return send_err(req, "400 Bad Request", "In dieser Firmware nicht eingebaut");
    if (d["on"].is<bool>()) gree_set_on(d["on"].as<bool>());
    if (!d["pick"].isNull() && !gree_pick(d["pick"]["mac"] | "", d["pick"]["ip"] | ""))
      return send_err(req, "400 Bad Request", "Ungültige Adresse");
    if (d["forget"] | false) gree_forget();
    return send_ok(req);
  }
  bool cp = src == "cpplus", al = src == "alde", ib = src == "inetbox";
  if (cp ? !cpplus_enabled() : al ? !alde_enabled() : ib ? !(inetbox_enabled() && ble_proto_on(BLE_P_INETBOX))
         : (src != "inetx" || !inetx_enabled() || !ble_proto_on(BLE_P_INETX)))
    return send_err(req, "400 Bad Request", "Dieses Bedienteil ist nicht eingeschaltet");
  if (!d["heat"].isNull()) {
    bool on = d["heat"]["on"] | false;
    float t = d["heat"]["target"] | 20.0f;
    uint8_t m = d["heat"]["mode"] | 0;
    if (cp) cpplus_set_heat(on, t, m);
    else if (al) alde_set_heat(on, t);
    else if (ib) inetbox_set_heat(on, t, m);
    else inetx_set_heat(on, t, m);
  }
  if (cp && d["vent"].is<int>()) cpplus_set_vent((uint8_t)constrain((int)d["vent"], 0, 10));   // Lueften-Stufe
  if (d["water"].is<const char *>()) {
    std::string w = d["water"].as<const char *>();
    TrumaWater tw = w == "eco" ? TW_ECO : w == "hot" ? TW_HOT : w == "boost" ? TW_BOOST : TW_OFF;
    if (cp) cpplus_set_water(tw);
    else if (al) alde_set_water(tw);
    else if (ib) inetbox_set_water(tw);
    else inetx_set_water(tw);
  }
  if (!d["energy"].isNull()) {
    std::string en = d["energy"]["e"] | "gas";
    TrumaEnergy te = en == "mix" ? TE_MIX : en == "electric" ? TE_ELECTRIC : en == "none" ? TE_NONE : TE_GAS;
    uint16_t p = d["energy"]["power"] | 0;
    if (cp) cpplus_set_energy(te, p);
    else if (al) {
      alde_set_gas(te == TE_GAS || te == TE_MIX);
      alde_set_electric(te == TE_GAS || te == TE_NONE ? 0 : p / 1000);
    } else if (!ib) inetx_set_energy(te, p);   // iNet Box: Energieart nicht bekannt
  }
  if (src == "inetx" && d["diesel"].is<bool>()) inetx_set_diesel(d["diesel"].as<bool>());   // nur Beschriftung
  if (cp && (d["clock"] | false)) cpplus_sync_clock();
  // Zeitschaltung: {"src":"cpplus","timer":{"active":true,"start":420,"stop":480,"room":20,"mode":0,"water":"eco"}}
  if (cp && !d["timer"].isNull()) {
    CpTimer t;
    t.active = d["timer"]["active"] | false;
    t.start_min = (uint16_t)constrain((int)(d["timer"]["start"] | 0), 0, 1439);
    t.stop_min = (uint16_t)constrain((int)(d["timer"]["stop"] | 0), 0, 1439);
    t.room_c = d["timer"]["room"].is<float>() ? (float)d["timer"]["room"] : NAN;
    t.mode = (uint8_t)constrain((int)(d["timer"]["mode"] | 0), 0, 2);
    std::string w = d["timer"]["water"] | "off";
    t.water = w == "eco" ? TW_ECO : w == "hot" ? TW_HOT : w == "boost" ? TW_BOOST : TW_OFF;
    cpplus_timer_set(t);
  }
  if (cp && cpplus_is_combi() && (d["reset"] | false)) combi_reset_error();   // Stoerung der Combi zuruecksetzen
  // iNet Box: Modus "Bei Bedarf" {"src":"inetbox","ondemand":true,"od_min":5}
  if (ib && (d["ondemand"].is<bool>() || d["od_min"].is<int>()))
    inetbox_set_ondemand(d["ondemand"] | inetbox_ondemand(), (uint8_t)constrain((int)(d["od_min"] | (int)inetbox_ondemand_min()), 1, 120));
  if (d["pair"] | false) {
    if (ib) inetbox_pair_start();
    else if (!cp && !al) inetx_pair_start();
  }
  if (d["forget"] | false) {
    if (ib) inetbox_forget();
    else if (!cp && !al) inetx_forget();
  }
  return send_ok(req);
}

// ---------------------------------------------------------------- Victron
static esp_err_t h_victron_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["scanning"] = victron_discovery_running();
  d["max"] = VICTRON_MAX_DEVICES;
  JsonArray da = d["devices"].to<JsonArray>();
  for (auto &v : victron_list()) {
    JsonObject o = da.add<JsonObject>();
    o["key"] = v.key;
    o["mac"] = v.mac;
    o["name"] = v.name;
    o["vtype"] = vic_type(v.kind);
    o["kind_text"] = victron_is_solarsense(v) ? "SolarSense 750" : victron_kind_text(v.kind);
    if (v.model == VICTRON_MODEL_SOLARSENSE) o["nokey"] = true;   // sendet unverschluesselt
    if (vctl_supported(v.record)) o["pin"] = vctl_pin(v.mac);   // Orion: per Bluetooth schaltbar (PIN aus VictronConnect)
    vic_state(o["state"].to<JsonObject>(), v);
  }
  JsonArray fa = d["found"].to<JsonArray>();
  for (auto &f : victron_found()) {
    JsonObject o = fa.add<JsonObject>();
    o["mac"] = f.mac;
    o["name"] = f.name;
    o["model"] = f.model;
    o["vtype"] = vic_type(victron_kind_of(f.record, f.model));
    if (f.model == VICTRON_MODEL_SOLARSENSE) {
      o["nokey"] = true;   // SolarSense: unverschluesselt, ohne Schluessel einrichten
      if (f.name.empty()) o["name"] = "SolarSense 750";
    }
    o["rssi"] = f.rssi;
    o["configured"] = f.configured;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// Aktionen: {"scan":true} {"add":{"mac","key","name"}} {"key":{"mac","key"}} {"remove":"mac"} {"rename":{"mac","name"}}
// ---------------------------------------------------------------- Akkus mit BMS
#if WITH_BMS
static esp_err_t h_bms_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["enabled"] = true;
  d["on"] = ble_proto_on(BLE_P_BMS);
  d["scanning"] = bms_discovery_running();
  d["ef_uid_set"] = bms_ef_uid_set();
  d["ef_uid_hint"] = bms_ef_uid_hint();
  d["ef_login_state"] = bms_ef_login_state();
  d["ef_login_text"] = bms_ef_login_text();
  d["max"] = BMS_MAX;
  JsonArray bd = d["devices"].to<JsonArray>();
  for (auto &b : bms_list()) {
    JsonObject o = bd.add<JsonObject>();
    o["key"] = b.key;
    o["mac"] = b.mac;
    o["name"] = b.name;
    o["model"] = b.model_text;
    o["connected"] = b.connected;
    o["has"] = b.has;
    o["age"] = b.age_s;
    if (b.has) {
      o["soc"] = b.soc;
      if (isfinite(b.volt)) o["v"] = b.volt;
      if (isfinite(b.amp)) o["a"] = b.amp;
      if (isfinite(b.temp)) o["t"] = b.temp;
      if (b.cycles >= 0) o["cyc"] = b.cycles;
      if (b.soh >= 0) o["soh"] = b.soh;
      o["ok"] = b.ok;
    }
    o["status"] = b.status;
    // Dieselheizung / Kuehlbox: Zustand und Sollwerte fuer die Knoepfe
    if (b.dev == BMS_DEV_HEATER) {
      o["hon"] = b.ht_on;
      o["hmode"] = b.ht_mode;
      if (b.ht_level > 0) o["hlv"] = b.ht_level;
      if (b.ht_set > 0) o["hset"] = b.ht_set;
    }
    if (b.dev == BMS_DEV_FRIDGE && b.fr_zones) {
      o["fon"] = b.fr_on;
      o["fset"] = b.fr_set[0];
      if (b.fr_zones > 1) o["fset2"] = b.fr_set[1];
    }
    o["dev"] = b.dev;
    o["mtype"] = (int)b.model;   // Geraetetyp als Zahl (Editor: Schluessel-/Passkey-Feld)
    o["sum"] = bms_value_text(b);
    o["pin"] = b.pin_set;        // Kopplungs-PIN gespeichert
    o["pin_need"] = b.pin_need;  // Akku hat beim Koppeln eine PIN verlangt
    if (!b.sat.empty()) o["sat"] = b.sat;   // haengt an diesem Satelliten: dort einrichten/entfernen
  }
  JsonArray bf = d["found"].to<JsonArray>();
  for (auto &f : bms_found()) {
    JsonObject o = bf.add<JsonObject>();
    o["mac"] = f.mac;
    o["name"] = f.name;
    o["addr_type"] = f.addr_type;
    o["rssi"] = f.rssi;
    o["model"] = (int)f.model;
    o["model_text"] = bms_model_text(f.model);
    o["cap"] = f.capacity_ah;
    o["cells"] = f.cells;
    o["configured"] = f.configured;
  }
  JsonArray bs = d["seen"].to<JsonArray>();
  for (auto &x : bms_seen()) {
    JsonObject o = bs.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["addr_type"] = x.addr_type;
    o["rssi"] = x.rssi;
    if (x.mid) o["mid"] = x.mid;
    if (!x.svc.empty()) o["svc"] = x.svc;
    if (!x.md.empty()) o["md"] = x.md;
    if (!x.sd.empty()) o["sd"] = x.sd;
  }
  JsonArray bl = d["log"].to<JsonArray>();
  for (auto &line : bms_log()) bl.add(line);
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"on":bool} | {"scan":true} | {"add":{mac,addr_type,name,model,cap,cells[,pin]}} | {"remove":mac} | {"rename":{mac,name}}
// | {"pin":{mac,pin}} (Kopplungs-PIN, "" = loeschen)
static esp_err_t h_bms_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) ble_proto_set(BLE_P_BMS, d["on"].as<bool>());
  if (d["scan"] | false) {
    ble_proto_set(BLE_P_BMS, true);   // Suchen schaltet die Auswertung ein
    bms_discovery_start();
  }
  if (!d["add"].isNull()) {
    std::string err = bms_add(d["add"]["mac"] | "", d["add"]["addr_type"] | 0, d["add"]["name"] | "",
                              (BmsModel)(int)(d["add"]["model"] | 1), d["add"]["cap"] | 0, d["add"]["cells"] | 0);
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
    std::string pin = d["add"]["pin"] | "";
    if (!pin.empty()) bms_set_pin(d["add"]["mac"] | "", pin);   // Kopplungs-PIN gleich mit speichern
  }
  if (d["remove"].is<const char *>()) bms_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) bms_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (!d["pin"].isNull()) bms_set_pin(d["pin"]["mac"] | "", d["pin"]["pin"] | "");
  if (d["ef_uid"].is<const char *>()) bms_ef_set_uid(d["ef_uid"].as<const char *>());
  if (!d["ef_login"].isNull()) {
    std::string err = bms_ef_login_start(d["ef_login"]["email"] | "", d["ef_login"]["password"] | "");
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (!d["heat"].isNull() && !bms_heater_cmd(d["heat"]["mac"] | "", d["heat"]["what"] | -1, d["heat"]["value"] | 0))
    return send_err(req, "400 Bad Request", "Das ging nicht");
  if (!d["fridge"].isNull() && !bms_fridge_cmd(d["fridge"]["mac"] | "", d["fridge"]["what"] | -1, d["fridge"]["value"] | 0))
    return send_err(req, "400 Bad Request", "Das ging nicht");
  if (!d["aqua"].isNull() && !bms_water_cmd(d["aqua"]["mac"] | "", d["aqua"]["how"] | "", d["aqua"]["v"] | 0.0f))
    return send_err(req, "400 Bad Request", "Das ging nicht");
  if (!d["output"].isNull() &&
      !((d["output"]["usb"] | false) ? bms_set_usb(d["output"]["mac"] | "", d["output"]["on"] | false)
                                      : bms_set_output(d["output"]["mac"] | "", d["output"]["ac"] | true, d["output"]["on"] | false)))
    return send_err(req, "400 Bad Request", "Dieses Gerät lässt sich nicht schalten");
  return send_ok(req);
}
#endif

#if WITH_ZB_DIRECT
// Zigbee direkt (Funkmodul ESP32-H2): Stand, Geraete, letzte Werte, Meldungen des Moduls
static esp_err_t h_zbd_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  zbd_status_json(d.to<JsonObject>());
  if (query(req, "cfg") == "1") {   // Geraete-Einstellungen (nach {"cfg_open":ieee}), wie die Einstellungsseite am Panel
    std::vector<ZbdCfgItem> it;
    JsonObject c = d["cfg"].to<JsonObject>();
    c["done"] = zbd_config_get(it);
    JsonArray a = c["items"].to<JsonArray>();
    for (auto &x : it) {
      JsonObject o = a.add<JsonObject>();
      o["name"] = x.name;
      o["unit"] = x.unit;
      if (!x.cur.empty()) o["cur"] = serialized(x.cur);
      o["type"] = x.type;
      o["min"] = x.min;
      o["max"] = x.max;
      o["step"] = x.step;
      JsonArray v = o["values"].to<JsonArray>();
      for (auto &s : x.values) v.add(s);
    }
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"on":bool} | {"permit":Sekunden} | {"send":{"c":…}} (beliebiger Befehl ans Modul, siehe zb_link.h)
static esp_err_t h_zbd_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) {
    if (d["on"].as<bool>() && btmod_hci_claims(ZBD_RX, ZBD_TX))
      return send_err(req, "409 Conflict", tr("Der Steckplatz ist dem BT-Modul zugewiesen – erst das BT-Modul ausschalten oder andere Pins wählen"));
    if (d["on"].as<bool>() && !zbd_enabled()) {   // Pins des Moduls frei? (Schalter/Sensoren am Kabel)
      std::string pe = panel_pins_io_conflict({ZBD_TX, ZBD_RX});
      if (!pe.empty()) return send_err(req, "409 Conflict", pe.c_str());
    }
    zbd_set_enabled(d["on"].as<bool>());
  }
  if (d["permit"].is<int>()) zbd_permit(d["permit"].as<int>());
  // Geraete pflegen ohne Panel-Menue (rundes Panel): umbenennen, entfernen, Einstellungen lesen/schreiben
  if (d["rename"].is<JsonObject>()) zbd_rename(d["rename"]["ieee"] | "", d["rename"]["name"] | "");
  if (d["remove"].is<const char *>()) zbd_remove(d["remove"].as<const char *>());
  if (d["cfg_open"].is<const char *>()) zbd_config_open(d["cfg_open"].as<const char *>());
  if (d["cfg_close"] | false) zbd_config_close();
  if (d["set"].is<JsonObject>()) {
    std::string vals;
    serializeJson(d["set"]["p"], vals);
    if (!zbd_set(d["set"]["ieee"] | "", vals)) return send_err(req, "400 Bad Request", "Zigbee-Modul nicht verbunden oder zu viele Werte");
  }
  if (d["send"].is<JsonObject>() && !zbd_send_cmd(d["send"].as<JsonObjectConst>()))
    return send_err(req, "400 Bad Request", "Zigbee-Modul nicht verbunden oder Befehl ungültig");
  return send_ok(req);
}
#endif

// Debug-Log: GET = Stand + Dateien | ?ring=1 = Arbeitsspeicher als Text | ?file=log-NNNNN.txt = Datei herunterladen.
// POST {"on":bool} | {"delete":"log-NNNNN.txt"|"*"}
static esp_err_t h_dbglog_get(httpd_req_t *req) {
  if (query(req, "ring") == "1") {
    std::string r = dbglog_ring();
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, r.data(), r.size());
  }
  std::string f = query(req, "file");
  if (!f.empty()) {
    std::string dir = dbglog_dir();
    if (!dbglog_valid_name(f) || dir.empty()) return send_err(req, "404 Not Found", "Datei unbekannt");
    FILE *fp = fopen((dir + "/" + f).c_str(), "r");
    if (!fp) return send_err(req, "404 Not Found", "Datei nicht gefunden");
    char *buf = (char *)heap_caps_malloc(4096, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) buf = (char *)heap_caps_malloc(4096, MALLOC_CAP_8BIT);
    if (!buf) {
      fclose(fp);
      return send_err(req, "500 Internal Server Error", "Kein Speicher");
    }
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    std::string cd = "attachment; filename=\"" + f + "\"";
    httpd_resp_set_hdr(req, "Content-Disposition", cd.c_str());
    size_t n;
    esp_err_t e = ESP_OK;
    while (e == ESP_OK && (n = fread(buf, 1, 4096, fp)) > 0) e = httpd_resp_send_chunk(req, buf, n);
    fclose(fp);
    heap_caps_free(buf);
    return e == ESP_OK ? httpd_resp_send_chunk(req, nullptr, 0) : e;
  }
  JsonDocument d(&s_ps);
  d["on"] = dbglog_on();
  d["avail"] = (bool)WITH_DBGLOG;
  std::string dir = dbglog_dir();
  d["files_ok"] = !dir.empty();
  d["sd"] = sd_ok();
  d["current"] = dbglog_current();
  d["lost"] = dbglog_lost();
  d["ring_kb"] = (int)(dbglog_ring_size() / 1024);
  JsonArray a = d["files"].to<JsonArray>();
  for (auto &x : dbglog_files()) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = x.name;
    o["size"] = x.size;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

#if WITH_TAILSCALE
// Tailscale: GET Stand | POST {"on":bool,"name":"…","key":"tskey-…"|""} bzw. {"logout":true}
static esp_err_t h_ts_get(httpd_req_t *req) {
  TsStatus t = ts_status();
  JsonDocument d(&s_ps);
  d["avail"] = t.avail;
  d["on"] = t.on;
  d["running"] = t.running;
  d["code"] = t.code;
  d["state"] = t.state;
  d["ip"] = t.ip;
  d["url"] = t.url;
  d["name"] = t.name;
  d["has_key"] = t.has_key;
  d["peers"] = t.peers;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

static esp_err_t h_ts_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  memset(body, 0, len);   // enthaelt ggf. den Auth-Key
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["logout"] | false) {
    ts_logout();
    return send_ok(req);
  }
  bool on = d["on"] | false;
  std::string name = d["name"] | "", key = d["key"] | "";
  if (key.size() && key.rfind("tskey-", 0) != 0) return send_err(req, "400 Bad Request", "Der Auth-Key beginnt mit „tskey-“.");
  ts_set(d["on"].is<bool>() ? &on : nullptr, d["name"].is<const char *>() ? &name : nullptr,
         d["key"].is<const char *>() ? &key : nullptr);
  return send_ok(req);
}
#endif

// Live-Ansicht: {"key":"…","a":"t"} umschalten bzw. {"key","a":"b|h|c|m|l","v":Zahl} – wird im UI-Task ausgefuehrt
#if WITH_SHELLY_BLE
// Shelly per Bluetooth: GET Stand, Geraete, Funde | POST {"on"} {"search":bool} {"add":{mac,type,name,pw}} {"remove":mac}
// {"rename":{mac,name}} {"pw":{mac,pw}}
static esp_err_t h_shb_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["on"] = shb_enabled();
  d["searching"] = shb_searching();
  d["max"] = SHB_MAX;
  JsonArray a = d["devices"].to<JsonArray>();
  for (auto &x : shb_list()) {
    JsonObject o = a.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["model"] = x.model;
    o["status"] = x.status;
    o["online"] = x.online;
    o["age"] = x.age_s;
    o["has_pw"] = x.has_pw;
    o["auth"] = x.auth;
    o["bonded"] = x.bonded;
    o["rssi"] = x.rssi;
    JsonArray ch = o["ch"].to<JsonArray>();
    for (auto &c : x.ch) {
      JsonObject co = ch.add<JsonObject>();
      co["comp"] = c.comp;
      co["key"] = "shb:" + x.mac + "#" + c.comp;
      co["on"] = c.on;
      if (c.bri >= 0) co["bri"] = c.bri;
      put(co, "w", c.power, 10);
      put(co, "kwh", c.energy, 1000);
    }
    JsonArray se = o["sens"].to<JsonArray>();   // Messwerte (Plus Uni, PM Mini, EM)
    for (auto &s : x.sens) {
      JsonObject so = se.add<JsonObject>();
      so["c"] = s.comp;
      so["k"] = std::string(1, s.kind);
      put(so, "v", s.val, 100);
    }
  }
  JsonArray f = d["found"].to<JsonArray>();
  for (auto &x : shb_found()) {
    JsonObject o = f.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["rssi"] = x.rssi;
    o["configured"] = x.configured;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

static esp_err_t h_shb_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  memset(body, 0, len);   // kann ein Passwort enthalten
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) shb_set_enabled(d["on"]);
  if (d["search"].is<bool>()) {
    if (d["search"].as<bool>() && !shb_enabled()) shb_set_enabled(true);
    shb_search(d["search"].as<bool>() ? 120000 : 0);
  }
  if (d["add"].is<JsonObject>()) {
    std::string err = shb_add(d["add"]["mac"] | "", d["add"]["type"] | 0, d["add"]["name"] | "", d["add"]["pw"] | "");
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (d["remove"].is<const char *>()) shb_remove(d["remove"].as<const char *>());
  if (d["rename"].is<JsonObject>()) shb_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (d["pw"].is<JsonObject>()) shb_set_password(d["pw"]["mac"] | "", d["pw"]["pw"] | "");
  if (d["pair"].is<const char *>()) shb_pair(d["pair"].as<const char *>());
  return send_ok(req);
}
#endif

// GET: alle Kacheln wie am Panel berechnet (ui_live_snapshot) – leer, solange der UI-Task noch keinen Stand hat
static esp_err_t h_live_get(httpd_req_t *req) {
  char q[176], key[128] = "", full[8] = "", gp[8] = "";
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) == ESP_OK) {
    httpd_query_key_value(q, "key", key, sizeof(key));
    httpd_query_key_value(q, "full", full, sizeof(full));
    httpd_query_key_value(q, "gp", gp, sizeof(gp));
  }
#if WITH_GXOV && !UI_ROUND
  if (gp[0]) ui_gxov_live_page(atoi(gp));   // GX-Einstellungen in der Live-Ansicht: offene Menueseite
#endif
  std::string k = key;
  // %-Kodierung aufloesen (Schluessel wie "bms:aa:bb…" oder "zb:0x…#l2")
  std::string dk;
  for (size_t i = 0; i < k.size(); i++) {
    if (k[i] == '%' && i + 2 < k.size()) {
      dk += (char)strtol(k.substr(i + 1, 2).c_str(), nullptr, 16);
      i += 2;
    } else dk += k[i] == '+' ? ' ' : k[i];
  }
  std::string s = ui_live_snapshot(dk, full);
  return send_json(req, s.empty() ? std::string("{\"v\":0,\"t\":{}}") : s);
}

static volatile uint32_t s_last_req = 0;   // letzte Anfrage (Webinterface "nur bei Bedarf")

// Home Assistant: WebSocket (Anmeldung mit Zugangscode im ersten Rahmen, nicht per Cookie)
static esp_err_t h_ha_ws(httpd_req_t *req) {
  s_last_req = millis();
  return (esp_err_t)ha_link_ws(req);
}
// GET: Stand; POST {"on":bool} | {"newtoken":true}
static esp_err_t h_halink_get(httpd_req_t *req) {
  HaLinkInfo i = ha_link_info();
  JsonDocument d(&s_ps);
  d["avail"] = (bool)WITH_HA_LINK;
  d["on"] = i.on;
  d["token"] = i.token;
  d["connected"] = i.connected;
  d["ha"] = i.ha_name;
  d["subs"] = i.subs;
  d["imports"] = i.imports;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_halink_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) ha_link_set_enabled(d["on"].as<bool>());
  if (d["newtoken"] | false) ha_link_new_token();
  return h_halink_get(req);
}

static esp_err_t h_live_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string key = d["key"] | "", a = d["a"] | "t";
#if WITH_GXOV && !UI_ROUND
  if (key == "gx:set") {   // GX-Einstellung aus der Live-Ansicht (Menuepunkt i, Wert f)
    int r = ui_gxov_live_set(d["i"] | -1, d["f"] | NAN);
    if (r == 1) return send_err(req, "400 Bad Request", "Einstellung nicht angenommen");
    if (r == 2) return send_err(req, "503 Service Unavailable", tr("Nicht gesendet – GX nicht verbunden?"));
    return send_ok(req);
  }
#endif
  if (key.empty() || a.size() != 1 || !ui_live_queue(key, a[0], d["v"] | 0))
    return send_err(req, "400 Bad Request", "Befehl nicht angenommen");
  return send_ok(req);
}

static esp_err_t h_dbglog_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) dbglog_set(d["on"].as<bool>());
  if (d["delete"].is<const char *>() && !dbglog_delete(d["delete"].as<const char *>()))
    return send_err(req, "400 Bad Request", "Datei lässt sich nicht löschen (die aktuelle Datei bleibt, solange der Debug-Log läuft)");
  return send_ok(req);
}

#if WITH_HOBBY
// Hobby (HobbyConnect-Box per Bluetooth, CI-BUS per Kabel): Einstellungen, Stand, gefundene Boxen, Werte
static esp_err_t h_hobby_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  HobbyCfg c = hobby_cfg();
  d["ble_on"] = c.ble_on;
  d["mac"] = c.mac;
  d["uart_on"] = c.uart_on;
  d["uart"] = c.uart;
  d["rx"] = c.rx;
  d["tx"] = c.tx;
  d["uart_n"] = hobby_uart_count();
#if WITH_ZB_DIRECT
  d["zb_uart"] = zbd_enabled() ? (int)ZBD_UART : 0;   // UART des Zigbee-Moduls, nicht doppelt belegen
#else
  d["zb_uart"] = 0;
#endif
  d["status"] = hobby_status();
  d["uart_status"] = hobby_uart_status();
  if (c.ble_on && c.mac.empty()) hobby_search(30000);   // solange die Seite offen ist, weiter suchen
  JsonArray ca = d["cands"].to<JsonArray>();
  for (auto &x : hobby_candidates()) {
    JsonObject o = ca.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["rssi"] = x.rssi;
  }
  JsonArray pa = d["points"].to<JsonArray>();
  for (auto &p : hobby_points()) {
    JsonObject o = pa.add<JsonObject>();
    o["idx"] = p.idx;
    o["name"] = p.name;
    o["kind"] = p.kind == SP_SWITCH ? "switch" : p.kind == SP_INPUT ? "input" : "value";
    if (p.kind == SP_SWITCH && p.bri >= 0) o["bri"] = p.bri;   // Dimmer
    o["onoff"] = p.cls == SC_ONOFF;
    o["on"] = p.on;
    o["unit"] = p.unit;
    put(o, "v", p.value);
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"ble_on","uart_on","uart","rx","tx"} | {"box":{"mac","type"}} | {"forget":true} | {"switch":{"idx","on"}}
static esp_err_t h_hobby_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["switch"].is<JsonObject>()) {
    if (!hobby_switch(d["switch"]["idx"] | 0, d["switch"]["on"] | false))
      return send_err(req, "409 Conflict", tr("Hobby ist gerade nicht verbunden (Hauptschalter nur über das Kabel)."));
    return send_ok(req);
  }
  HobbyCfg c = hobby_cfg();
  if (d["ble_on"].is<bool>()) c.ble_on = d["ble_on"];
  if (d["uart_on"].is<bool>()) c.uart_on = d["uart_on"];
  if (d["uart"].is<int>()) {
    int u = d["uart"];
    if (u < 1 || u >= hobby_uart_count()) return send_err(req, "400 Bad Request", "Ungültige Schnittstelle");
    c.uart = (int8_t)u;
  }
  if (d["rx"].is<int>()) c.rx = (int8_t)constrain((int)d["rx"], -1, 60);
  if (d["tx"].is<int>()) c.tx = (int8_t)constrain((int)d["tx"], -1, 60);
  if (c.rx >= 0 && c.rx == c.tx) return send_err(req, "400 Bad Request", "RX und TX dürfen nicht derselbe Pin sein");
  if (d["box"].is<JsonObject>()) {
    c.mac = d["box"]["mac"] | "";
    c.mac_type = d["box"]["type"] | 0;
  }
  if (d["forget"] | false) {
    c.mac.clear();
    c.mac_type = 0;
  }
  if (c.uart_on) {
    std::string pe = panel_pins_io_conflict({c.rx, c.tx});   // Schalter/Sensoren am Kabel, Pins des Boards
    if (!pe.empty()) return send_err(req, "409 Conflict", pe.c_str());
  }
  hobby_set_cfg(c);
  return send_ok(req);
}
#endif

#if WITH_CARAWATER
// CARAWATER-Wasserpumpe: {"on","mac","status","cands":[..]} – die Werte stehen in der Geraeteliste ("CARAWATER")
static esp_err_t h_cw_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["on"] = carawater_on();
  d["mac"] = carawater_mac();
  d["status"] = carawater_status();
  JsonArray ca = d["cands"].to<JsonArray>();
  for (auto &x : carawater_candidates()) {
    JsonObject o = ca.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["rssi"] = x.rssi;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// {"on":bool} | {"pick":{"mac","type"}} | {"forget":true}
static esp_err_t h_cw_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) carawater_set_on(d["on"].as<bool>());
  if (!d["pick"].isNull()) carawater_pick(d["pick"]["mac"] | "", d["pick"]["type"] | 0);
  if (d["forget"] | false) carawater_forget();
  return send_ok(req);
}
#endif

#if WITH_IPIXEL
// iPixel-LED-Anzeigen: eingerichtete und gefundene Anzeigen, Dateien auf der SD-Karte, Sendestand
static esp_err_t h_ipx_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  JsonArray da = d["devs"].to<JsonArray>();
  for (auto &x : ipixel_list()) {
    JsonObject o = da.add<JsonObject>();
    o["mac"] = x.mac;
    o["n"] = x.n;
    o["name"] = x.name;
    o["side"] = x.side;
    o["grp"] = x.grp;
    o["pin"] = !x.pin.empty();
    o["w"] = x.w;
    o["h"] = x.h;
    o["bri"] = x.bri;
    o["on"] = x.on;
    o["status"] = x.status;
    o["last"] = x.last;
    if (x.seen_ms) {
      o["rssi"] = x.rssi;
      o["age"] = (millis() - x.seen_ms) / 1000;
    }
  }
  JsonArray fa = d["found"].to<JsonArray>();
  for (auto &x : ipixel_found()) {
    JsonObject o = fa.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["rssi"] = x.rssi;
    o["side"] = x.around;
    o["have"] = x.configured;
  }
  d["searching"] = ipixel_searching();
  d["sd"] = sd_ok();
  JsonArray fl = d["files"].to<JsonArray>();
  for (auto &n : ipixel_files()) fl.add(n);
  int pct = 0;
  std::string what;
  d["busy"] = ipixel_busy(&pct, &what);
  d["pct"] = pct;
  d["what"] = what;
  d["result"] = ipixel_last_result();
  d["slot"] = ipixel_sync_slot();
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static uint32_t ipx_color(JsonVariantConst v, uint32_t def) {
  if (v.is<uint32_t>()) return v.as<uint32_t>() & 0xFFFFFF;
  const char *c = v | "";
  if (*c == '#') c++;
  return strlen(c) == 6 ? (uint32_t)strtoul(c, nullptr, 16) : def;
}
// POST ?upload=<name> (Datei als Inhalt) oder JSON: {"search":ms} | {"add":{mac,type,name}} | {"remove":mac} |
// {"set":{mac,name,side,grp,pin}} | {"slot":n} | {"text":{to,text,color,effect,speed,rainbow,bg}} | {"file":{to,name}} |
// {"power":{to,on}} | {"bri":{to,v}} | {"clock":{to,style}} | {"del":name}
static esp_err_t h_ipx_post(httpd_req_t *req) {
  std::string up = query(req, "upload");
  if (!up.empty()) {
    size_t got;
    if (req->content_len > IPX_FILE_MAX) return send_err(req, "400 Bad Request", "Datei ist zu groß (höchstens 512 KB)");
    char *buf = read_body(req, IPX_FILE_MAX, got);
    if (!buf) return send_err(req, "500 Internal Server Error", "Übertragung abgebrochen");
    std::string err = ipixel_store_file(up, (const uint8_t *)buf, got);
    heap_caps_free(buf);
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
    return send_ok(req);
  }
  size_t len;
  char *body = read_body(req, 4096, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err;
  if (!d["search"].isNull()) ipixel_search(d["search"] | 0);
  if (!d["add"].isNull()) err = ipixel_add(d["add"]["mac"] | "", d["add"]["type"] | 0, d["add"]["name"] | "");
  if (!d["remove"].isNull()) ipixel_remove(d["remove"] | "");
  if (!d["set"].isNull()) {
    JsonObject o = d["set"];
    std::string pin = o["pin"] | "";
    err = ipixel_set(o["mac"] | "", o["name"] | "", o["side"] | -1, o["grp"] | -1, o["pin"].isNull() ? nullptr : &pin);
  }
  if (!d["slot"].isNull()) ipixel_set_sync_slot(d["slot"] | 1);
  if (!d["text"].isNull()) {
    JsonObject o = d["text"];
    IpxText t;
    t.text = o["text"] | "";
    t.color = ipx_color(o["color"], t.color);
    t.bg = ipx_color(o["bg"], 0);
    t.effect = o["effect"] | 1;
    t.speed = o["speed"] | 50;
    t.rainbow = o["rainbow"] | 0;
    err = t.text.empty() ? std::string("Text fehlt") : ipixel_send_text(o["to"] | "", t, o["group"] | true);
  }
  if (!d["file"].isNull()) err = ipixel_send_file(d["file"]["to"] | "", d["file"]["name"] | "", d["file"]["group"] | true);
  if (!d["power"].isNull()) err = ipixel_power(d["power"]["to"] | "", d["power"]["on"] | true, d["power"]["group"] | true);
  if (!d["bri"].isNull()) err = ipixel_brightness(d["bri"]["to"] | "", d["bri"]["v"] | 80, d["bri"]["group"] | true);
  if (!d["clock"].isNull()) err = ipixel_clock(d["clock"]["to"] | "", d["clock"]["style"] | 1, d["clock"]["group"] | true);
  if (!d["del"].isNull()) err = ipixel_delete_file(d["del"] | "");
  if (!err.empty()) return send_err(req, "400 Bad Request", err);
  return send_ok(req);
}
#endif

#if WITH_LIPPERT
// Lippert OneControl: {"on","host","port","status","n"} – die Werte stehen in der Geraeteliste ("OneControl")
static esp_err_t h_lp_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["on"] = lippert_on();
  d["host"] = lippert_host();
  d["port"] = lippert_port();
  d["status"] = lippert_status();
  d["n"] = lippert_count();
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// {"on":bool,"host":"..","port":n} – fehlende Felder bleiben
static esp_err_t h_lp_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  bool on = d["on"].is<bool>() ? d["on"].as<bool>() : lippert_on();
  std::string host = d["host"].is<const char *>() ? std::string(d["host"].as<const char *>()) : lippert_host();
  int port = d["port"] | (int)lippert_port();
  if (port < 1 || port > 65535) return send_err(req, "400 Bad Request", "Port ungültig");
  lippert_set(on, host, (uint16_t)port);
  return send_ok(req);
}
#endif

#if WITH_SEELEVEL
// Garnet SeeLevel: {"on","coach","status"} | POST {"on":bool} / {"forget":true}
static esp_err_t h_sl_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["on"] = seelevel_on();
  d["coach"] = seelevel_coach();
  d["status"] = seelevel_status();
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_sl_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>()) seelevel_set_on(d["on"].as<bool>());
  if (d["forget"] | false) seelevel_forget();
  return send_ok(req);
}
#endif

#if WITH_STARLINK
// Starlink: {"on","ctl","host","status"} | POST dieselben Felder (fehlende bleiben)
static esp_err_t h_sk_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["on"] = starlink_on();
  d["ctl"] = starlink_ctl();
  d["host"] = starlink_host();
  d["status"] = starlink_status();
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_sk_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  bool on = d["on"].is<bool>() ? d["on"].as<bool>() : starlink_on();
  bool ctl = d["ctl"].is<bool>() ? d["ctl"].as<bool>() : starlink_ctl();
  std::string host = d["host"].is<const char *>() ? std::string(d["host"].as<const char *>()) : starlink_host();
  starlink_set(on, ctl, host);
  return send_ok(req);
}
#endif

#if WITH_WEATHER
// Wetter (Open-Meteo): GET Stand + Daten | POST {"cfg":{on,src,lat,lon,place,clear}} und/oder {"refresh":true}
static esp_err_t h_weather_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  weather_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_weather_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  std::string err;
  {
    JsonDocument d(&s_ps);
    if (deserializeJson(d, body, len)) err = "Ungültiges JSON";
    else err = weather_save(d.as<JsonObjectConst>());
  }
  heap_caps_free(body);
  if (!err.empty()) return send_err(req, "400 Bad Request", err);
  return h_weather_get(req);
}
#endif

#if WITH_GPS
// GPS-Empfaenger: {"cfg":{on,uart,rx,tx,baud,galileo,radius,push},"uart_n","zb_uart","st":{…}}
static esp_err_t h_gps_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  GpsCfg c = gps_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["src"] = c.src;   // 0 = Modul am Kabel, 1 = Meshtastic-Geraet, 2 = Handy (App)
  o["uart"] = c.uart;
  o["rx"] = c.rx;
  o["tx"] = c.tx;
  o["baud"] = c.baud;
  o["galileo"] = c.galileo;
  o["radius"] = c.radius;
  o["push"] = c.push;
  o["has_pin"] = gps_pin_set();   // Code zum Ausschalten am Panel (nie der Code selbst)
  d["uart_n"] = gps_uart_count();
  add_ext_uarts(d);
#if WITH_ZB_DIRECT
  d["zb_uart"] = zbd_enabled() ? (int)ZBD_UART : 0;
#else
  d["zb_uart"] = 0;
#endif
  GpsInfo i = gps_info();
  JsonObject st = d["st"].to<JsonObject>();
  st["status"] = i.status;
  st["data"] = i.data;
  st["fix"] = i.fix;
  if (!isnan(i.lat)) {
    st["lat"] = serialized(String(i.lat, 6));
    st["lon"] = serialized(String(i.lon, 6));
  }
  if (!isnan(i.alt)) st["alt"] = i.alt;
  if (!isnan(i.kmh)) st["kmh"] = i.kmh;
  if (!isnan(i.hdop)) st["hdop"] = i.hdop;
  st["used"] = i.used;
  st["view"] = i.view;
  st["systems"] = i.systems;
  st["module"] = i.module;
  st["baud"] = i.baud;
  st["age"] = i.age_s;
  st["moving"] = i.moving;
  st["armed"] = i.armed;
  if (!isnan(i.alat)) {
    st["alat"] = serialized(String(i.alat, 6));
    st["alon"] = serialized(String(i.alon, 6));
  }
  if (!isnan(i.dist)) st["dist"] = i.dist;
  st["alarm"] = i.alarm;
  st["time"] = i.time_set;
  st["lines"] = i.lines;
  st["bad"] = i.bad;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben}} | {"arm":true|false} | {"pin":"1234"|""} (Code setzen/entfernen)
//      | {"phone":{"lat","lon","alt","acc","t"}} (Standort vom Handy, App „GPS erneuern“; t = Unixzeit des Handys)
static esp_err_t h_gps_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err;
  if (d["cfg"].is<JsonObject>()) {
    JsonObject o = d["cfg"];
    GpsCfg c = gps_cfg();
    if (o["on"].is<bool>()) c.on = o["on"];
    if (o["src"].is<int>()) c.src = (uint8_t)constrain((int)o["src"], 0, GPS_SRC_PHONE);
    if (o["uart"].is<int>()) c.uart = (int8_t)constrain((int)o["uart"], 0, SERPORT_LAST);
    if (o["rx"].is<int>()) c.rx = (int8_t)constrain((int)o["rx"], -1, 60);
    if (o["tx"].is<int>()) c.tx = (int8_t)constrain((int)o["tx"], -1, 60);
    if (o["baud"].is<uint32_t>()) c.baud = o["baud"];
    if (o["galileo"].is<bool>()) c.galileo = o["galileo"];
    if (o["radius"].is<int>()) c.radius = (uint16_t)constrain((int)o["radius"], 10, 5000);
    if (o["push"].is<bool>()) c.push = o["push"];
    err = gps_set(c);
  }
  if (err.empty() && d["pin"].is<const char *>()) err = gps_set_pin(d["pin"].as<std::string>());
  if (err.empty() && d["arm"].is<bool>()) err = gps_arm(d["arm"].as<bool>());
  if (err.empty() && d["phone"].is<JsonObject>()) {
    JsonObject p = d["phone"];
    err = gps_phone(p["lat"] | (double)NAN, p["lon"] | (double)NAN, p["alt"] | (float)NAN, p["acc"] | (float)NAN, p["t"] | 0u);
  }
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  // "phone":true sagt der App, dass das Panel den Standort genommen hat (aeltere Firmware antwortet nur "ok")
  if (d["phone"].is<JsonObject>()) return send_json(req, "{\"ok\":true,\"phone\":true}");
  return send_ok(req);
}
#endif

#if WITH_NBUS
// Büttner / Dometic am N-BUS-Kabel (LIN, passiv): {"cfg":{on,uart,rx},"uart_n","zb_uart","st":{…}}
static esp_err_t h_nbus_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  NbusCfg c = nbus_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["uart"] = c.uart;
  o["rx"] = c.rx;
  d["uart_n"] = gps_uart_count();
  add_ext_uarts(d);
#if WITH_ZB_DIRECT
  d["zb_uart"] = zbd_enabled() ? (int)ZBD_UART : 0;
#else
  d["zb_uart"] = 0;
#endif
  NbusInfo i = nbus_info();
  JsonObject st = d["st"].to<JsonObject>();
  st["status"] = i.status;
  st["running"] = i.running;
  st["data"] = i.data;
  st["frames"] = i.frames;
  st["bad"] = i.bad;
  st["nad"] = i.last_nad;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben}}
static esp_err_t h_nbus_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err;
  if (d["cfg"].is<JsonObject>()) {
    JsonObject o = d["cfg"];
    NbusCfg c = nbus_cfg();
    if (o["on"].is<bool>()) c.on = o["on"];
    if (o["uart"].is<int>()) c.uart = (int8_t)constrain((int)o["uart"], 0, SERPORT_LAST);
    if (o["rx"].is<int>()) c.rx = (int8_t)constrain((int)o["rx"], -1, 60);
    err = nbus_set(c);
  }
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif

#if WITH_MASSCOMBI
// Mastervolt Mass Combi am seriellen Anschluss QRS232 (Beta, nur lesen): {"cfg":{on,listen,uart,rx,tx},"st":{..},"uart_n":n}
static esp_err_t h_mc_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  McCfg c = masscombi_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["listen"] = c.listen;
  o["uart"] = c.uart;
  o["rx"] = c.rx;
  o["tx"] = c.tx;
  o["ctl"] = c.ctl;
  d["uart_n"] = gps_uart_count();
  add_ext_uarts(d);
#if WITH_ZB_DIRECT
  d["zb_uart"] = zbd_enabled() ? (int)ZBD_UART : 0;
#else
  d["zb_uart"] = 0;
#endif
  McInfo i = masscombi_info();
  JsonObject st = d["st"].to<JsonObject>();
  st["status"] = i.status;
  st["running"] = i.running;
  st["data"] = i.data;
  st["frames"] = i.frames;
  st["timeouts"] = i.timeouts;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben}}
static esp_err_t h_mc_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err;
  if (d["cfg"].is<JsonObject>()) {
    JsonObject o = d["cfg"];
    McCfg c = masscombi_cfg();
    if (o["on"].is<bool>()) c.on = o["on"];
    if (o["listen"].is<bool>()) c.listen = o["listen"];
    if (o["uart"].is<int>()) c.uart = (int8_t)constrain((int)o["uart"], 0, SERPORT_LAST);
    if (o["rx"].is<int>()) c.rx = (int8_t)constrain((int)o["rx"], -1, 60);
    if (o["tx"].is<int>()) c.tx = (int8_t)constrain((int)o["tx"], -1, 60);
    if (o["ctl"].is<bool>()) c.ctl = o["ctl"];
    err = masscombi_set(c);
  }
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif

#if WITH_MODEM
// Mobilfunk-Modem (Beta): {"cfg":{.. ohne PIN, has_pin},"st":{..},"uart_n":n}
static esp_err_t h_modem_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  ModemCfg c = modem_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["model"] = c.model;
  o["uart"] = c.uart;
  o["rx"] = c.rx;
  o["tx"] = c.tx;
  o["rts"] = c.rts;
  o["cts"] = c.cts;
  o["rst"] = c.rst;
  o["pwr"] = c.pwr;
  o["pwr_hi"] = c.pwr_hi;
  o["baud"] = c.baud;
  o["apn"] = c.apn;
  o["has_pin"] = !c.pin.empty();
  o["prio"] = c.prio;
  d["uart_n"] = SOC_UART_HP_NUM;
  ModemInfo i = modem_info();
  JsonObject st = d["st"].to<JsonObject>();
  st["status"] = i.status;
  st["attached"] = i.attached;
  st["online"] = i.online;
  st["default"] = i.is_default;
  if (i.rssi > -999) st["rssi"] = i.rssi;
  st["op"] = i.op;
  st["name"] = i.name;
  st["ip"] = i.ip;
  st["up"] = i.up_s;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben; "pin":"" loescht die PIN}}
static esp_err_t h_modem_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (!d["cfg"].is<JsonObject>()) return send_err(req, "400 Bad Request", "cfg fehlt");
  JsonObject o = d["cfg"];
  ModemCfg c = modem_cfg();
  auto pin = [&](const char *k, int8_t &v) { if (o[k].is<int>()) v = (int8_t)constrain((int)o[k], -1, 60); };
  if (o["on"].is<bool>()) c.on = o["on"];
  if (o["model"].is<int>()) c.model = (uint8_t)constrain((int)o["model"], 0, 3);
  if (o["uart"].is<int>()) c.uart = (int8_t)constrain((int)o["uart"], 0, 9);
  pin("rx", c.rx);
  pin("tx", c.tx);
  pin("rts", c.rts);
  pin("cts", c.cts);
  pin("rst", c.rst);
  pin("pwr", c.pwr);
  if (o["pwr_hi"].is<bool>()) c.pwr_hi = o["pwr_hi"];
  if (o["baud"].is<uint32_t>()) c.baud = o["baud"];
  if (o["apn"].is<const char *>()) c.apn = std::string(o["apn"].as<const char *>()).substr(0, 63);
  if (o["pin"].is<const char *>()) c.pin = std::string(o["pin"].as<const char *>()).substr(0, 8);
  if (o["prio"].is<int>()) c.prio = (uint8_t)constrain((int)o["prio"], 0, 1);
  std::string err = modem_set(c);
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif

#if WITH_MESHTASTIC
// Meshtastic (Beta): {"cfg":{..},"st":{..},"nodes":[..],"uart_n":n,"xu":[..]}
static esp_err_t h_mesh_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  MeshCfg c = mesh_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["via"] = c.via;
  o["uart"] = c.uart;
  o["rx"] = c.rx;
  o["tx"] = c.tx;
  o["baud"] = c.baud;
  o["host"] = c.host;
  o["port"] = c.port;
  o["ch"] = c.ch;
  o["to"] = c.to;
  JsonArray ta = o["track"].to<JsonArray>();
  for (auto &t : c.track) ta.add(t);
  d["track_max"] = MESH_TRACK_MAX;
  d["gps_mesh"] = gps_cfg().on && gps_cfg().src == GPS_SRC_MESH;   // GPS nimmt die Position vom Meshtastic-Geraet
  d["uart_n"] = gps_uart_count();
  add_ext_uarts(d);
  MeshInfo i = mesh_info();
  JsonObject st = d["st"].to<JsonObject>();
  st["status"] = i.status;
  st["conn"] = i.connected;
  if (i.my_num) {
    char b[12];
    snprintf(b, sizeof b, "!%08lx", (unsigned long)i.my_num);
    st["my_id"] = b;
    st["my_name"] = i.my_name;
  }
  st["sent"] = i.sent;
  st["dropped"] = i.dropped;
  st["last"] = i.last_sent;
  st["err"] = i.last_err;
  if (i.last_rx_age >= 0) {
    st["rx"] = i.last_rx;
    st["rx_from"] = i.last_rx_from;
    st["rx_age"] = i.last_rx_age;
  }
  JsonArray na = d["nodes"].to<JsonArray>();
  uint32_t now = millis();
  for (auto &n : i.nodes) {
    if (n.num == i.my_num) {   // eigene Position: nur das Alter (Standort zeigt die GPS-Seite)
      st["my_pa"] = n.pos.ms ? (int32_t)((now - n.pos.ms) / 1000) : -1;
      continue;
    }
    JsonObject x = na.add<JsonObject>();
    char b[12];
    snprintf(b, sizeof b, "!%08lx", (unsigned long)n.num);
    x["id"] = b;
    x["l"] = n.lname;
    x["s"] = n.sname;
    x["pa"] = n.pos.ms ? (int32_t)((now - n.pos.ms) / 1000) : -1;   // Alter der Position in s, -1 = keine
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben}} | {"test":"Text","to":"…"}
static esp_err_t h_mesh_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err;
  if (d["cfg"].is<JsonObject>()) {
    JsonObject o = d["cfg"];
    MeshCfg c = mesh_cfg();
    if (o["on"].is<bool>()) c.on = o["on"];
    if (o["via"].is<int>()) c.via = (uint8_t)constrain((int)o["via"], 0, 1);
    if (o["uart"].is<int>()) c.uart = (int8_t)constrain((int)o["uart"], 0, SERPORT_LAST);
    if (o["rx"].is<int>()) c.rx = (int8_t)constrain((int)o["rx"], -1, 60);
    if (o["tx"].is<int>()) c.tx = (int8_t)constrain((int)o["tx"], -1, 60);
    if (o["baud"].is<uint32_t>()) c.baud = o["baud"];
    if (o["host"].is<const char *>()) c.host = std::string(o["host"].as<const char *>()).substr(0, 63);
    if (o["port"].is<int>()) c.port = (uint16_t)constrain((int)o["port"], 1, 65535);
    if (o["ch"].is<int>()) c.ch = (uint8_t)constrain((int)o["ch"], 0, 7);
    if (o["to"].is<const char *>()) c.to = std::string(o["to"].as<const char *>()).substr(0, 40);
    if (o["track"].is<JsonArray>()) {
      c.track.clear();
      for (JsonVariant v : o["track"].as<JsonArray>())
        if (v.is<const char *>() && c.track.size() < MESH_TRACK_MAX) c.track.push_back(v.as<const char *>());
    }
    err = mesh_set(c);
  }
  if (err.empty() && d["test"].is<const char *>()) mesh_send(d["test"].as<const char *>(), d["to"] | "", -1, &err);
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif

#if WITH_CC1101
// Funkmodul CC1101 (Grundlage, Beta): {"cfg":{..},"st":{..}}
static esp_err_t h_cc_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  Cc1101Cfg c = cc1101_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["sck"] = c.sck;
  o["miso"] = c.miso;
  o["mosi"] = c.mosi;
  o["cs"] = c.cs;
  o["gdo0"] = c.gdo0;
  o["gdo2"] = c.gdo2;
  o["khz"] = c.khz;
  Cc1101Info i = cc1101_info();
  JsonObject st = d["st"].to<JsonObject>();
  st["status"] = i.status.empty() ? tr("aus") : i.status;
  st["found"] = i.found;
  st["part"] = i.partnum;
  st["ver"] = i.version;
  st["marc"] = i.marcstate;
  if (i.rssi > -999) st["rssi"] = i.rssi;
  if (i.khz) st["khz"] = i.khz;
  st["edges"] = i.edges;
  if (i.edges_s >= 0) st["eps"] = (int)(i.edges_s + 0.5f);
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben}}
static esp_err_t h_cc_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (!d["cfg"].is<JsonObject>()) return send_err(req, "400 Bad Request", "cfg fehlt");
  JsonObject o = d["cfg"];
  Cc1101Cfg c = cc1101_cfg();
  auto pin = [&](const char *k, int8_t &v) { if (o[k].is<int>()) v = (int8_t)constrain((int)o[k], -1, 60); };
  if (o["on"].is<bool>()) c.on = o["on"];
  pin("sck", c.sck);
  pin("miso", c.miso);
  pin("mosi", c.mosi);
  pin("cs", c.cs);
  pin("gdo0", c.gdo0);
  pin("gdo2", c.gdo2);
  if (o["khz"].is<uint32_t>()) c.khz = o["khz"];
  std::string err = cc1101_set(c);
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif

#if WITH_CANFD
// CAN FD ueber MCP2518FD (Beta, nur mit Schalter): {"cfg":{..},"st":{..}}
static esp_err_t h_canfd_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  CanFdCfg c = canfd_cfg();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["sck"] = c.sck;
  o["miso"] = c.miso;
  o["mosi"] = c.mosi;
  o["cs"] = c.cs;
  o["irq"] = c.irq;
  o["xtal"] = c.xtal;
  o["bitrate"] = c.bitrate;
  o["dbitrate"] = c.dbitrate;
  o["tx"] = c.tx;
  CanFdStatus i = canfd_status();
  JsonObject st = d["st"].to<JsonObject>();
  st["state"] = i.state;
  st["running"] = i.running;
  st["found"] = i.found;
  st["listen"] = i.listen;
  st["tx_built"] = i.tx_built;
  st["rx"] = i.rx;
  st["rx_fd"] = i.rx_fd;
  st["tx"] = i.tx;
  st["lost"] = i.lost;
  st["bus_errors"] = i.bus_errors;
  st["rec"] = i.rec;
  st["tec"] = i.tec;
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"cfg":{… fehlende Felder bleiben}}
static esp_err_t h_canfd_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (!d["cfg"].is<JsonObject>()) return send_err(req, "400 Bad Request", "cfg fehlt");
  JsonObject o = d["cfg"];
  CanFdCfg c = canfd_cfg();
  auto pin = [&](const char *k, int8_t &v) { if (o[k].is<int>()) v = (int8_t)constrain((int)o[k], -1, 60); };
  if (o["on"].is<bool>()) c.on = o["on"];
  pin("sck", c.sck);
  pin("miso", c.miso);
  pin("mosi", c.mosi);
  pin("cs", c.cs);
  pin("irq", c.irq);
  if (o["xtal"].is<int>()) c.xtal = (uint8_t)constrain((int)o["xtal"], 0, 255);
  if (o["bitrate"].is<uint32_t>()) c.bitrate = o["bitrate"];
  if (o["dbitrate"].is<uint32_t>()) c.dbitrate = o["dbitrate"];
  if (o["tx"].is<bool>()) c.tx = o["tx"];   // ohne WITH_CANFD_TX setzt canfd_set es wieder auf false
  std::string err = canfd_set(c);
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif

#if WITH_CBE
// E-Block CBE DS-300: {"cfg":{..},"st":{..},"scan":".."}
static esp_err_t h_cbe_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  CbeCfg c = cbe_cfg();
  CbeState st = cbe_state();
  JsonObject o = d["cfg"].to<JsonObject>();
  o["on"] = c.on;
  o["pcf"] = c.pcf;
  o["ads1"] = c.ads1;
  o["ads2"] = c.ads2;
  o["bm"] = c.bit_main;
  o["bp"] = c.bit_pump;
  o["bf"] = c.bit_fridge;
  o["nc"] = c.nc;
  o["cf"] = c.confirm;
  o["wet"] = c.wet;
  o["vref"] = c.vref;
  JsonArray ca = o["ch"].to<JsonArray>();
  for (int i = 0; i < CBE_CH; i++) {
    JsonObject h = ca.add<JsonObject>();
    h["m"] = c.ch[i].mode;
    h["n"] = c.ch[i].name;
    h["l"] = c.ch[i].lvl;
    h["b"] = c.ch[i].beta;
    h["r"] = c.ch[i].r25;
    h["s"] = c.ch[i].rser;
    h["f"] = c.ch[i].fac;
    h["o"] = c.ch[i].off;
  }
  JsonObject so = d["st"].to<JsonObject>();
  so["pcf"] = st.pcf_ok;
  so["ads1"] = st.ads1_ok;
  so["ads2"] = st.ads2_ok;
  so["main"] = st.main_on;
  so["pump"] = st.pump_on;
  so["fridge"] = st.fridge_on;
  JsonArray va = so["v"].to<JsonArray>(), xa = so["x"].to<JsonArray>();
  for (int i = 0; i < CBE_CH; i++) {
    if (isnan(st.v[i])) va.add(nullptr); else va.add(roundf(st.v[i] * 1000) / 1000);
    if (isnan(st.val[i])) xa.add(nullptr); else xa.add(roundf(st.val[i] * 10) / 10);
  }
  if (c.on && !query(req, "scan").empty()) d["scan"] = cbe_scan();
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// {"cfg":{..}} speichert; {"set":{"out":0..2,"on":bool}} schaltet (0 12 V, 1 Pumpe, 2 Kuehlschrank; alt: "pump":bool)
static esp_err_t h_cbe_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 2048, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["cfg"].is<JsonObjectConst>()) {
    JsonObjectConst o = d["cfg"];
    CbeCfg c = cbe_cfg();
    c.on = o["on"] | c.on;
    c.pcf = o["pcf"] | c.pcf;
    c.ads1 = o["ads1"] | c.ads1;
    c.ads2 = o["ads2"] | c.ads2;
    c.bit_main = o["bm"] | c.bit_main;
    c.bit_pump = o["bp"] | c.bit_pump;
    c.bit_fridge = o["bf"] | c.bit_fridge;
    c.nc = o["nc"] | c.nc;
    c.confirm = o["cf"] | c.confirm;
    c.wet = std::max(0.2f, std::min(3.2f, o["wet"] | c.wet));
    c.vref = std::max(2.5f, std::min(5.5f, o["vref"] | c.vref));
    JsonArrayConst ca = o["ch"];
    for (int i = 0; i < CBE_CH && i < (int)ca.size(); i++) {
      JsonObjectConst h = ca[i];
      CbeChannel &x = c.ch[i];
      x.mode = std::min<int>(h["m"] | x.mode, CBE_CH_INPUT);
      if (h["n"].is<const char *>()) x.name = std::string(h["n"].as<const char *>()).substr(0, 31);
      x.lvl = std::max(1, std::min(100, h["l"] | (int)x.lvl));
      x.beta = std::max(1000.0f, std::min(10000.0f, h["b"] | x.beta));
      x.r25 = std::max(100.0f, std::min(1000000.0f, h["r"] | x.r25));
      x.rser = std::max(100.0f, std::min(1000000.0f, h["s"] | x.rser));
      x.fac = std::max(0.01f, std::min(100.0f, h["f"] | x.fac));
      x.off = std::max(-50.0f, std::min(50.0f, h["o"] | x.off));
    }
    cbe_set_cfg(c);
  }
  if (d["set"].is<JsonObjectConst>()) {
    std::string err;
    int out = d["set"]["out"] | ((d["set"]["pump"] | false) ? 1 : 0);
    if (!cbe_set((uint8_t)std::max(0, std::min(2, out)), d["set"]["on"] | true, &err)) return send_err(req, "409 Conflict", err.c_str());
  }
  return send_ok(req);
}
#endif

#if WITH_WSENS
// Sensoren am Kabel: GET wie /api/sens des Satelliten (+ "p4bus"); POST {sda,scl,list} speichert,
// {"act":{"slot":n,"act":..}} fuehrt eine Aktion aus (Tara, Kalibrieren, voll/leer, Zaehler, Abgleichen)
static esp_err_t h_ws_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  JsonObject o = d.to<JsonObject>();
  sat_sens_json(o);
#if BOARD_P4
  o["p4bus"] = true;
#else
  o["p4bus"] = false;
#endif
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_ws_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 8192, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  String err = d["act"].is<JsonObjectConst>() ? sat_sens_action(d["act"].as<JsonObjectConst>()) : sat_sens_set(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(req, "400 Bad Request", err.c_str());
  wsens_check();
  return send_ok(req);
}
#endif

#if WITH_MQTT_USER
// Eigene MQTT-Topics: GET Eintraege + aktuelle Werte; POST {"items":[…]} speichert,
// POST {"pub":{"topic","payload","retain"}} schreibt einmal auf ein Topic (zum Ausprobieren)
static esp_err_t h_mqu_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  mqtt_user_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_mqu_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 12288, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["pub"].is<JsonObjectConst>()) {
    std::string err;
    if (!mqtt_user_publish(d["pub"]["topic"] | "", d["pub"]["payload"] | "", d["pub"]["retain"] | false, &err))
      return send_err(req, "400 Bad Request", err);
    return send_ok(req);
  }
  std::string err = mqtt_user_set(d.as<JsonObjectConst>());
  if (!err.empty()) return send_err(req, "400 Bad Request", tr(err.c_str()));
  return send_ok(req);
}
#endif

#if WITH_PSWITCH
// Schalter am Kabel: GET Einstellungen, Zustaende und freie Pins des Boards; POST {switches,sr} speichert,
// {"act":{"idx":n,"on":bool}} bzw. {"act":{"idx":n,"bri":0..100}} schaltet zum Ausprobieren
static esp_err_t h_psw_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  pswitch_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_psw_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 8192, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err = d["act"].is<JsonObjectConst>() ? pswitch_action(d["act"].as<JsonObjectConst>()) : pswitch_set(d.as<JsonObjectConst>());
  if (!err.empty()) return send_err(req, "400 Bad Request", tr(err.c_str()));
  return send_ok(req);
}
#endif

#if WITH_BLESENS
// Weitere Bluetooth-Geraete: {"devs":[..],"cands":[..],"search":bool}
static esp_err_t h_bs_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  JsonArray a = d["devs"].to<JsonArray>();
  for (auto &x : blesens_list()) {
    JsonObject o = a.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["tname"] = tr(blesens_type_name(x.type));
    o["rssi"] = x.rssi;
    o["key"] = x.has_key;
    o["status"] = x.status;
  }
  JsonArray c = d["cands"].to<JsonArray>();
  for (auto &x : blesens_candidates()) {
    JsonObject o = c.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["tname"] = tr(blesens_type_name(x.type));
    o["at"] = x.addr_type;
    o["rssi"] = x.rssi;
  }
  d["search"] = blesens_searching();
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// {"search":bool} | {"add":{"mac","type","at","name"}} | {"remove":"mac"} | {"key":{"mac","hex"}}
static esp_err_t h_bs_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["search"].is<bool>()) blesens_search(d["search"].as<bool>());
  if (!d["add"].isNull() &&
      !blesens_add(d["add"]["mac"] | "", d["add"]["type"] | 0, d["add"]["at"] | 0, d["add"]["name"] | ""))
    return send_err(req, "400 Bad Request", "Gerät nicht hinzugefügt (schon da oder Liste voll)");
  if (d["remove"].is<const char *>()) blesens_remove(d["remove"].as<const char *>());
  if (!d["key"].isNull() && !blesens_set_key(d["key"]["mac"] | "", d["key"]["hex"] | ""))
    return send_err(req, "400 Bad Request", "Bindkey: 32 Hex-Zeichen");
  return send_ok(req);
}
#endif

#if WITH_VOTRONIC
// Votronic (S-BC per Bluetooth, Display-Link per Kabel): Einstellungen, Stand, gefundene S-BC, Werte
static esp_err_t h_votronic_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  VotronicCfg c = votronic_cfg();
  d["ble_on"] = c.ble_on;
  d["mac"] = c.mac;
  d["pin"] = c.pin;
  d["uart_on"] = c.uart_on;
  d["uart"] = c.uart;
  d["rx"] = c.rx;
  d["uart_n"] = votronic_uart_count();
  add_ext_uarts(d);
#if WITH_ZB_DIRECT
  d["zb_uart"] = zbd_enabled() ? (int)ZBD_UART : 0;
#else
  d["zb_uart"] = 0;
#endif
  d["status"] = votronic_status();
  d["uart_status"] = votronic_uart_status();
  if (c.ble_on && c.mac.empty()) votronic_search(30000);   // solange die Seite offen ist, weiter suchen
  JsonArray ca = d["cands"].to<JsonArray>();
  for (auto &x : votronic_candidates()) {
    JsonObject o = ca.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["type"] = x.type;
    o["rssi"] = x.rssi;
  }
  JsonArray ra = d["rows"].to<JsonArray>();
  for (auto &r : votronic_rows()) {
    JsonObject o = ra.add<JsonObject>();
    o["dev"] = r.dev;
    o["name"] = r.name;
    o["value"] = r.value;
  }
  JsonArray ka = d["keys"].to<JsonArray>();
  for (auto &v : votronic_list()) {
    JsonObject o = ka.add<JsonObject>();
    o["key"] = v.key;
    o["name"] = v.name;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"ble_on","uart_on","uart","rx","pin"} | {"sbc":{"mac","type"}} | {"forget":true}
static esp_err_t h_votronic_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  VotronicCfg c = votronic_cfg();
  if (d["ble_on"].is<bool>()) c.ble_on = d["ble_on"];
  if (d["uart_on"].is<bool>()) c.uart_on = d["uart_on"];
  if (d["uart"].is<int>()) {
    int u = d["uart"];
    if ((u < 1 || u >= votronic_uart_count()) && !serport_ext_ok(u)) return send_err(req, "400 Bad Request", "Ungültige Schnittstelle");
    c.uart = (int8_t)u;
  }
  if (d["rx"].is<int>()) c.rx = (int8_t)constrain((int)d["rx"], -1, 60);
  if (d["pin"].is<const char *>()) {
    std::string p = d["pin"] | "";
    for (char ch : p)
      if (ch < '0' || ch > '9') return send_err(req, "400 Bad Request", "Die PIN besteht nur aus Ziffern");
    if (p.size() > 6) return send_err(req, "400 Bad Request", "Die PIN hat höchstens 6 Ziffern");
    c.pin = p.empty() ? VOTRONIC_PIN_DEFAULT : p;
  }
  if (d["sbc"].is<JsonObject>()) {
    std::string m = d["sbc"]["mac"] | "";
    for (auto &ch : m) ch = (char)tolower((unsigned char)ch);
    if (m.size() != 17) return send_err(req, "400 Bad Request", "Adresse im Format aa:bb:cc:dd:ee:ff");
    c.mac = m;
    c.mac_type = d["sbc"]["type"] | 0;
  }
  if (d["forget"] | false) {
    c.mac.clear();
    c.mac_type = 0;
  }
  if (c.uart_on) {
    std::string pe = panel_pins_io_conflict({c.rx});
    if (!pe.empty()) return send_err(req, "409 Conflict", pe.c_str());
  }
  votronic_set_cfg(c);
  return send_ok(req);
}
#endif

#if WITH_CAN
// CAN-Bus (Beta): Einstellungen, Zustand und Zaehler. Pins vorbelegt bei Boards mit eingebautem Anschluss.
static esp_err_t h_can_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  CanConfig c = can_config();
  CanStatus st = can_status();
  d["on"] = c.on;
  d["bitrate"] = c.bitrate;
  d["listen_only"] = c.listen_only;
  d["inv_reply"] = c.inv_reply;
  d["tx"] = c.tx;
  d["rx"] = c.rx;
  d["def_tx"] = st.def_tx;
  d["def_rx"] = st.def_rx;
  d["usb_shared"] = st.usb_shared;
  d["running"] = st.running;
  d["state"] = st.state;
  d["rx_n"] = st.rx;
  d["tx_n"] = st.tx;
  d["lost"] = st.rx_lost;
  d["bus_errors"] = st.bus_errors;
#if WITH_SWIFTCAN
  {
    SwiftCfg sc = swiftcan_cfg();
    d["swift"] = sc.on;
    d["swift_tx"] = sc.tx;
    d["swift_n"] = swiftcan_count();
  }
#endif
#if WITH_MASTERBUS
  {
    MbusCfg mc = masterbus_cfg();
    d["mbus"] = mc.on;
    d["mbus_tx"] = mc.tx;
    d["mbus_ctl"] = mc.ctl;
    d["mbus_st"] = masterbus_status();
  }
#endif
#if WITH_RVC
  RvcCfg rc = rvc_cfg();
  d["rvc"] = rc.on;
  d["rvc_tx"] = rc.tx;
  d["rvc_sa"] = rc.sa;
  d["rvc_n"] = rvc_count();
#endif
#if WITH_N2K
  d["n2k"] = n2k_cfg().on;
  d["n2k_n"] = n2k_count();
  JsonArray sa = d["n2k_seen"].to<JsonArray>();
  for (auto &x : n2k_seen()) {
    JsonObject o = sa.add<JsonObject>();
    o["pgn"] = x.pgn;
    o["src"] = x.src;
    o["n"] = x.n;
    o["used"] = x.used;
  }
  {   // Bootswerte und Ankeralarm (Weboberflaeche); nicht vorhandene Werte fehlen
    N2kNav n = n2k_nav();
    JsonObject nv = d["nav"].to<JsonObject>();
    auto f = [&](const char *k, float v) { if (!isnan(v)) nv[k] = roundf(v * 10) / 10; };
    f("depth", n.depth); f("stw", n.stw); f("sog", n.sog); f("cog", n.cog); f("hdg", n.hdg); f("rudder", n.rudder);
    f("aws", n.aws); f("awa", n.awa); f("tws", n.tws); f("twa", n.twa); f("twd", n.twd); f("wtemp", n.wtemp); f("baro", n.baro);
    if (!isnan(n.lat)) { nv["lat"] = n.lat; nv["lon"] = n.lon; }
    N2kCfg nc = n2k_cfg();
    d["n2k_tx"] = nc.tx;
    d["n0183"] = nc.n0183;
    d["sk"] = nc.sk;
    JsonArray oa = d["n2k_out"].to<JsonArray>();
    for (auto &o : nc.out) {
      JsonObject x = oa.add<JsonObject>();
      x["key"] = o.key;
      x["what"] = o.what;
      x["type"] = o.type;
      x["inst"] = o.inst;
    }
    N2kTxState ts = n2k_tx_state();
    d["n2k_node"] = ts.node;
    d["n2k_restart"] = ts.restart;
    d["n2k_sa"] = ts.sa;
    d["n2k_sent"] = ts.sent;
    d["n2k_failed"] = ts.failed;
    N2kNetState ns = n2k_net_state();
    d["n0183_n"] = ns.tcp_clients;
    d["sk_n"] = ns.sk_clients;
    JsonObject an = d["anchor"].to<JsonObject>();
    an["on"] = n.anc;
    an["r"] = n.anc_r;
    an["alarm"] = n.anc_alarm;
    an["quiet"] = n.anc_quiet;
    if (!isnan(n.anc_dist)) an["dist"] = roundf(n.anc_dist);
    if (!isnan(n.anc_brg)) an["brg"] = roundf(n.anc_brg);
  }
#endif
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

static esp_err_t h_can_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 4096, len);   // Sendeliste NMEA 2000: bis 12 Eintraege
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
#if WITH_N2K
  // Ankeralarm: {"anchor":"set|clear|quiet"} bzw. {"anc_r":30} – aendert nichts am CAN-Bus
  if (d["anchor"].is<const char *>() || d["anc_r"].is<int>()) {
    if (d["anc_r"].is<int>()) n2k_anchor_radius(d["anc_r"]);
    std::string a = d["anchor"] | "", err;
    if (a == "set" && !n2k_anchor_set(&err)) return send_err(req, "409 Conflict", err.c_str());
    if (a == "clear") n2k_anchor_clear();
    if (a == "quiet") n2k_anchor_quiet();
    return send_ok(req);
  }
#endif
  CanConfig c = can_config();
  if (d["on"].is<bool>()) c.on = d["on"];
  if (d["bitrate"].is<int>()) {
    uint32_t br = d["bitrate"];
    if (!can_bitrate_ok(br))
      return send_err(req, "400 Bad Request", "Bitrate: 50, 100, 125, 250, 500 oder 1000 kbit/s");
    c.bitrate = br;
  }
  // Senden nur ausdruecklich (Standard: nur mithoeren)
  if (d["listen_only"].is<bool>()) c.listen_only = d["listen_only"];
  // Panel antwortet wie ein Wechselrichter: schaltet Senden mit ein bzw. beim Ausschalten wieder auf nur mithoeren
  if (d["inv_reply"].is<bool>()) {
    c.inv_reply = d["inv_reply"];
    c.listen_only = !c.inv_reply;
#if WITH_RVC
    if (rvc_cfg().tx) c.listen_only = false;   // RV-C-Lichter schalten braucht weiter Senden
#endif
#if WITH_SWIFTCAN
    if (swiftcan_cfg().tx) c.listen_only = false;
#endif
#if WITH_MASTERBUS
    if (masterbus_cfg().tx) c.listen_only = false;   // MasterBus-Abfragen brauchen weiter Senden
#endif
  }
  if (d["tx"].is<int>()) c.tx = (int8_t)constrain((int)d["tx"], -1, 60);
  if (d["rx"].is<int>()) c.rx = (int8_t)constrain((int)d["rx"], -1, 60);
  if (c.on && c.tx >= 0 && c.tx == c.rx) return send_err(req, "400 Bad Request", "RX und TX müssen verschieden sein");
#if WITH_RVC
  // RV-C: Werte mitlesen; Lichter schalten schaltet Senden mit ein bzw. beim Ausschalten wieder auf nur mithoeren
  RvcCfg rc = rvc_cfg();
  bool rc_ch = false;
  if (d["rvc"].is<bool>()) { rc.on = d["rvc"]; rc_ch = true; }
  if (d["rvc_tx"].is<bool>()) {
    rc.tx = d["rvc_tx"];
    if (!c.inv_reply) c.listen_only = !rc.tx;
    rc_ch = true;
  }
  if (d["rvc_sa"].is<int>()) { rc.sa = (uint8_t)constrain((int)d["rvc_sa"], 1, 253); rc_ch = true; }
  if (rc_ch) rvc_set_cfg(rc);
#endif
#if WITH_N2K
  // NMEA 2000: immer 250 kbit/s; ein Protokoll je Bus – RV-C geht beim Einschalten aus (und umgekehrt)
  if (d["n2k"].is<bool>()) {
    N2kCfg nc = n2k_cfg();
    nc.on = d["n2k"];
    if (nc.on) {
      c.bitrate = 250000;
#if WITH_RVC
      RvcCfg r2 = rvc_cfg();
      if (r2.on || r2.tx) {
        r2.on = r2.tx = false;
        rvc_set_cfg(r2);
        if (!c.inv_reply) c.listen_only = true;
      }
#endif
    }
    n2k_set_cfg(nc);
  }
  {   // Senden (wirkt nach Neustart), Sendeliste, Weitergabe ins WLAN
    N2kCfg nc = n2k_cfg();
    bool ch = false;
    if (d["n2k_tx"].is<bool>()) {
      nc.tx = d["n2k_tx"];
      c.listen_only = nc.tx ? false : !c.inv_reply;   // Senden braucht einen sendenden CAN-Bus
      ch = true;
    }
    if (d["n0183"].is<bool>()) { nc.n0183 = d["n0183"]; ch = true; }
    if (d["sk"].is<bool>()) { nc.sk = d["sk"]; ch = true; }
    if (d["n2k_out"].is<JsonArrayConst>()) {
      nc.out.clear();
      const std::string own = std::string(SATIO_KEY_PREFIX) + N2K_SAT_ID + "/";
      for (JsonObjectConst x : d["n2k_out"].as<JsonArrayConst>()) {
        if (nc.out.size() >= N2K_OUT_MAX) break;
        N2kOut o;
        o.key = x["key"] | "";
        if (o.key.empty() || o.key.rfind(own, 0) == 0 || o.key.find('\n') != std::string::npos) continue;
        o.what = (uint8_t)constrain((int)(x["what"] | 0), 0, 3);
        o.type = (uint8_t)constrain((int)(x["type"] | 0), 0, o.what == 0 ? 6 : o.what == 2 ? 15 : o.what == 3 ? 1 : 0);
        o.inst = (uint8_t)constrain((int)(x["inst"] | 0), 0, o.what == 1 ? 252 : 15);
        nc.out.push_back(o);
      }
      ch = true;
    }
    if (ch) n2k_set_cfg(nc);
  }
#if WITH_RVC
  if (rvc_cfg().on && n2k_cfg().on) {
    N2kCfg nc = n2k_cfg();
    nc.on = false;
    n2k_set_cfg(nc);
  }
#endif
#endif
#if WITH_SWIFTCAN
  {   // Swift/Sterling: 125 kbit/s; ein Protokoll je Bus – RV-C und NMEA 2000 gehen beim Einschalten aus
    SwiftCfg sc = swiftcan_cfg();
    bool sc_ch = false;
    if (d["swift"].is<bool>()) { sc.on = d["swift"]; if (!sc.on) sc.tx = false; sc_ch = true; }
    if (d["swift_tx"].is<bool>()) { sc.tx = d["swift_tx"].as<bool>() && sc.on; sc_ch = true; }
    if (sc_ch) {
      if (sc.on) {
        c.bitrate = 125000;
#if WITH_RVC
        RvcCfg r3 = rvc_cfg();
        if (r3.on || r3.tx) { r3.on = r3.tx = false; rvc_set_cfg(r3); }
#endif
#if WITH_N2K
        N2kCfg n3 = n2k_cfg();
        if (n3.on) { n3.on = false; n2k_set_cfg(n3); }
#endif
      }
      if (!c.inv_reply) c.listen_only = !sc.tx;
      swiftcan_set_cfg(sc);
    }
  }
#endif
#if WITH_MASTERBUS
  {   // MasterBus: 250 kbit/s; ein Protokoll je Bus – RV-C, NMEA 2000 und Swift gehen beim Einschalten aus
    MbusCfg mc = masterbus_cfg();
    bool mc_ch = false;
    if (d["mbus"].is<bool>()) { mc.on = d["mbus"]; if (!mc.on) mc.tx = false; mc_ch = true; }
    if (d["mbus_tx"].is<bool>()) { mc.tx = d["mbus_tx"].as<bool>() && mc.on; mc_ch = true; }
    if (d["mbus_ctl"].is<bool>()) { mc.ctl = d["mbus_ctl"].as<bool>() && mc.tx; mc_ch = true; }   // Geraete schalten
    bool other = false;   // ein anderes Protokoll wurde eingeschaltet: MasterBus aus
#if WITH_RVC
    other |= rvc_cfg().on;
#endif
#if WITH_N2K
    other |= n2k_cfg().on;
#endif
#if WITH_SWIFTCAN
    other |= swiftcan_cfg().on;
#endif
    if (mc.on && other && !(d["mbus"].is<bool>() && d["mbus"].as<bool>())) { mc.on = mc.tx = false; mc_ch = true; }
    if (mc_ch) {
      if (mc.on) {
        c.bitrate = 250000;
#if WITH_RVC
        RvcCfg r4 = rvc_cfg();
        if (r4.on || r4.tx) { r4.on = r4.tx = false; rvc_set_cfg(r4); }
#endif
#if WITH_N2K
        N2kCfg n4 = n2k_cfg();
        if (n4.on) { n4.on = false; n2k_set_cfg(n4); }
#endif
#if WITH_SWIFTCAN
        SwiftCfg s4 = swiftcan_cfg();
        if (s4.on) { s4.on = s4.tx = false; swiftcan_set_cfg(s4); }
#endif
        // Der Bus gehoert dann dem MasterBus: das Panel antwortet dort nicht "wie ein Wechselrichter"
        if (d["mbus"].is<bool>() && d["mbus"].as<bool>()) c.inv_reply = false;
        if (!c.inv_reply) c.listen_only = !mc.tx;
      } else if (d["mbus"].is<bool>() && !c.inv_reply) {   // von Hand ausgeschaltet: wieder nur mithoeren,
        bool otx = false;                                    // wenn kein anderes Protokoll senden soll
#if WITH_RVC
        otx |= rvc_cfg().tx;
#endif
#if WITH_N2K
        otx |= n2k_cfg().tx;
#endif
#if WITH_SWIFTCAN
        otx |= swiftcan_cfg().tx;
#endif
        if (!otx) c.listen_only = true;
      }
      masterbus_set_cfg(mc);
    }
  }
#endif
  if (c.on) {
    std::string pe = panel_pins_io_conflict({c.tx, c.rx});
    if (!pe.empty()) return send_err(req, "409 Conflict", pe.c_str());
  }
  can_set_config(c);
  return send_ok(req);
}
#endif

#if WITH_VEHCAN
// Fahrzeug-CAN (Beta): Einstellung, Stand, Werte, Dateien auf der SD, Mitschnitt-Assistent.
// GET ?types=<datei> liefert nur die Typenliste dieser Herstellerdatei.
static esp_err_t h_vehcan_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  std::string tf = query(req, "types");
  if (!tf.empty()) {
    std::string err;
    auto ts = vehcan_types(tf, &err);
    if (!err.empty()) return send_err(req, "404 Not Found", err);
    JsonArray a = d["types"].to<JsonArray>();
    for (auto &t : ts) {
      JsonObject o = a.add<JsonObject>();
      o["k"] = t.key;
      o["n"] = t.name;
      o["br"] = t.bitrate;
      if (!t.hint.empty()) o["h"] = t.hint;
    }
  } else {
    VehCanCfg c = vehcan_cfg();
    VehCanInfo i = vehcan_info();
    JsonObject cf = d["cfg"].to<JsonObject>();
    cf["on"] = c.on;
    cf["file"] = c.file;
    cf["type"] = c.type;
    JsonObject st = d["st"].to<JsonObject>();
    st["state"] = i.state;
    st["name"] = i.type_name;
    st["hint"] = i.hint;
    st["br"] = i.bitrate;
    st["sigs"] = i.sigs;
    st["frames"] = i.frames;
    st["hits"] = i.hits;
    st["quiet"] = i.quiet;
    d["sd"] = sd_ok();
    d["can_on"] = can_config().on;
    JsonArray fa = d["files"].to<JsonArray>();
    for (auto &f : vehcan_files()) {
      JsonObject o = fa.add<JsonObject>();
      o["f"] = f.file;
      o["n"] = f.name;
      o["size"] = f.size;
    }
    JsonArray va = d["vals"].to<JsonArray>();
    for (auto &v : vehcan_values()) {
      JsonObject o = va.add<JsonObject>();
      o["k"] = v.key;
      o["n"] = v.name;
      if (!v.unit.empty()) o["u"] = v.unit;
      o["bin"] = v.bin;
      if (v.door) o["door"] = true;
      o["seen"] = v.seen;
      if (v.bin) o["on"] = v.on;
      else if (v.seen) o["v"] = roundf(v.value * 10) / 10;
      o["age"] = v.age_s;
    }
    VehCanLearn l = vehcan_learn_state();
    JsonObject lo = d["learn"].to<JsonObject>();
    lo["phase"] = l.phase;
    lo["br"] = l.bitrate;
    lo["ids"] = l.ids;
    lo["frames"] = l.frames;
    lo["noisy"] = l.noisy;
    lo["secs"] = l.secs;
    lo["msg"] = l.msg;
    JsonArray ca = lo["cand"].to<JsonArray>();
    for (auto &x : l.cand) {
      JsonObject o = ca.add<JsonObject>();
      o["id"] = x.id;
      o["ext"] = x.ext;
      o["byte"] = x.byte;
      o["bit"] = x.bit;
      o["act"] = x.act;
    }
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"cfg":{on,file,type}} | {"learn":"ruhe|aktion|zurueck|suche|stopp","br":500000} | {"save":{"point":"tuer_fl","i":0}}
static esp_err_t h_vehcan_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err;
  if (d["cfg"].is<JsonObjectConst>()) {
    JsonObjectConst x = d["cfg"];
    VehCanCfg c = vehcan_cfg();
    if (x["on"].is<bool>()) c.on = x["on"];
    if (x["file"].is<const char *>()) c.file = x["file"].as<const char *>();
    if (x["type"].is<const char *>()) c.type = x["type"].as<const char *>();
    // Einschalten schaltet auch den CAN-Bus ein (Pins vorbelegt bzw. eingetragen); gesendet wird nie
    if (c.on && !can_config().on) {
      CanConfig cc = can_config();
      if (cc.tx < 0 || cc.rx < 0) return send_err(req, "409 Conflict", "CAN-Bus: erst RX- und TX-Pin eintragen (Einstellungen → RS485 / CAN)");
      std::string pe = panel_pins_io_conflict({cc.tx, cc.rx});
      if (!pe.empty()) return send_err(req, "409 Conflict", pe.c_str());
      cc.on = true;
      can_set_config(cc);
    }
    err = vehcan_set_cfg(c);
  } else if (d["learn"].is<const char *>()) {
    err = vehcan_learn(d["learn"].as<const char *>(), d["br"] | 0);
  } else if (d["save"].is<JsonObjectConst>()) {
    err = vehcan_learn_save(d["save"]["point"] | "", (size_t)(d["save"]["i"] | 0));
  }
  if (!err.empty()) return send_err(req, "409 Conflict", err);
  return send_ok(req);
}
#endif

#if WITH_RS485
// RS485 (Beta): Busse, gefundene Satelliten und Modbus-Relaisplatinen. Solange die Seite offen ist, sucht das Panel oefter.
static esp_err_t h_rs485_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["uart_n"] = rs485_uart_count();
  add_ext_uarts(d);
  d["sat_ok"] = (bool)WITH_SATELLITES;
  d["bms_ok"] = (bool)(WITH_BMS && BMS_RS485_ON);
  d["ports"] = RS485_PORTS;   // Board mit eigenem Hinweis zu den Buchsen (rundes CrowPanel: "c146")
#if WITH_SATELLITES
  {
    // Externes Bluetooth-Modul (direkt per UART, Pins frei waehlbar): Einstellung + Stand. Vorgabe-Pins nur beim
    // CrowPanel 7" V1.2 – dort sind GPIO 53/54 (frueher Funkmodul-Steckplatz) frei und liegen nebeneinander auf der
    // Erweiterungsleiste. Andere P4-Boards brauchen 53/54 fuer den C6 (5": SDIO, Waveshare 4C: Reset).
    int drx = -1, dtx = -1;
#if defined(BOARD_P4) && BOARD_P4
    if (!strcmp(p4_board().id, "crowpanel7-v12")) {
      drx = 53;   // P4 empfaengt: an TX des Moduls
      dtx = 54;   // P4 sendet: an RX des Moduls
    }
#endif
    Settings st = settings_copy();
    JsonObject bm = d["btmod"].to<JsonObject>();
    bm["on"] = st.btm_on;
    bm["rx"] = st.btm_rx >= 0 ? st.btm_rx : drx;
    bm["tx"] = st.btm_tx >= 0 ? st.btm_tx : dtx;
#if WITH_BTMOD_HCI
    // Stufe 2: Modul ist der Funkteil (Suche + Verbindungen); "bt_off_now" = Modul seit dem Start aktiv
    bm["hci"] = true;
    bm["bt_off_now"] = btm_boot();
    bm["status"] = btmod_hci_status();
    bm["uart"] = btmod_hci_uart();   // belegte Schnittstelle (-1 = keine) – in der Oberflaeche zur Orientierung
#if WITH_BTMOD_UPDATE
    {   // Firmware-Update des Moduls (Knopf): Stand + ob eine SD-Datei btmod.bin da ist
      std::string uj;
      btmod_update_info_json(uj);
      JsonDocument ud;
      if (!deserializeJson(ud, uj)) bm["upd"] = ud;
    }
#endif
#if WITH_ZB_DIRECT
    bm["h2_rx"] = ZBD_RX;   // Vorgabe "H2-Steckplatz": Leitung von Zigbee direkt (beide schliessen sich aus)
    bm["h2_tx"] = ZBD_TX;
#endif
    if (btmod_hci_on()) {
      JsonObject b = d["btmod_dev"].to<JsonObject>();
      b["hci"] = true;
      b["online"] = btmod_hci_alive();
      b["packets"] = btmod_hci_packets();
    }
#else
    bm["bt_off_now"] = bt_panel_off();   // Stand seit dem Start (Umschalten wirkt nach Neustart)
    bm["status"] = rs485_status(RS485_BTMOD_BUS);
#endif
  }
#endif
  JsonArray ba = d["buses"].to<JsonArray>();
  for (int b = 0; b < RS485_BUSES; b++) {
    Rs485Cfg c = rs485_cfg(b);
    JsonObject o = ba.add<JsonObject>();
    o["on"] = c.on;
    o["mode"] = c.mode;
    o["uart"] = c.uart;
    o["rx"] = c.rx;
    o["tx"] = c.tx;
    o["de"] = c.de;
    o["baud"] = c.baud;
    o["opt"] = c.opt;
    o["status"] = rs485_status(b);
    std::string bt = rs485_baud_test_msg(b);
    if (!bt.empty()) o["btest"] = bt;
  }
  if (rs485_active()) rs485_search(15000);
  JsonArray sa = d["sats"].to<JsonArray>();
  std::vector<SatNode> nodes = panelsat_nodes();
  std::string bm_id = btmod_id();
  if (!bm_id.empty()) {   // Zusatz-Bluetooth-Modul: Stand fuer den Abschnitt "Externes Bluetooth-Modul"
    JsonObject b = d["btmod_dev"].to<JsonObject>();
    b["id"] = bm_id;
    b["online"] = btmod_online();
    b["packets"] = btmod_packets();
    std::string inf = btmod_info();
    if (!inf.empty()) b["info"] = serialized(inf);
  }
  for (auto &x : rs485_sats()) {
    JsonObject o = sa.add<JsonObject>();
    o["id"] = x.id;
    o["online"] = x.online;
    o["bus"] = x.bus;
    if (x.id == bm_id) o["btmod"] = true;   // Zusatz-Bluetooth-Modul des Panels (eigener Abschnitt, kein Satellit)
    o["age"] = x.age_s;
    for (auto &n : nodes)
      if (n.id == x.id) {
        o["name"] = n.name;
        o["fw"] = n.fw;
        o["devices"] = n.devices;
      }
  }
  JsonArray da = d["devs"].to<JsonArray>();
  for (auto &x : rs485_devices()) {
    JsonObject o = da.add<JsonObject>();
    o["slot"] = x.slot;
    o["addr"] = x.addr;
    o["ch"] = x.channels;
    o["name"] = x.name;
    o["fw"] = x.fw;
    o["online"] = x.online;
    o["bits"] = x.bits;
  }
  Rs485FwState fw = rs485_sat_fw_state();   // Firmware-Update eines Satelliten ueber das Kabel
  if (fw.state) {
    JsonObject o = d["satfw"].to<JsonObject>();
    o["state"] = fw.state;
    o["sat"] = fw.sat;
    o["msg"] = fw.msg;
    o["done"] = fw.done;
    o["size"] = fw.size;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// POST /api/rs485/satfw?sat=<Kennung>, Inhalt = Firmware (.bin) des Satelliten: ins PSRAM, dann uebertraegt der
// Bus-Task sie an genau diesen Satelliten (Stand in GET /api/rs485 "satfw")
static esp_err_t h_rs485_fw_post(httpd_req_t *req) {
  std::string sat = query(req, "sat");
  if (sat.empty()) return send_err(req, "400 Bad Request", "Satellit fehlt");
  if (req->content_len < 1024 || req->content_len > 3 * 1024 * 1024)
    return send_err(req, "400 Bad Request", "Keine passende Firmware-Datei");
  uint8_t *img = (uint8_t *)heap_caps_malloc(req->content_len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!img) return send_err(req, "500 Internal Server Error", "Kein Speicher");
  size_t got = 0;
  while (got < req->content_len) {
    int r = httpd_req_recv(req, (char *)img + got, std::min((size_t)8192, req->content_len - got));
    if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (r <= 0) {
      heap_caps_free(img);
      return send_err(req, "500 Internal Server Error", "Übertragung abgebrochen");
    }
    got += r;
  }
  std::string err;
  if (!rs485_sat_fw_start(sat, img, got, err)) return send_err(req, "400 Bad Request", err.c_str());   // img ist freigegeben
  return send_ok(req);
}

// {"bus":0,"on","mode","uart","rx","tx","de","baud","opt"} | {"bus":0,"baudtest":true} | {"btmod":{"on","rx","tx"}} | {"forget_sat":"<id>"} | {"forget_dev":<slot>} | {"rename_dev":<slot>,"name":".."}
static esp_err_t h_rs485_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["forget_sat"].is<const char *>()) {
    panelsat_forget(d["forget_sat"].as<const char *>());
    return send_ok(req);
  }
  if (d["forget_dev"].is<int>()) {
    rs485_dev_forget((uint8_t)constrain((int)d["forget_dev"], 0, 255));
    return send_ok(req);
  }
  if (d["rename_dev"].is<int>()) {
    rs485_dev_rename((uint8_t)constrain((int)d["rename_dev"], 0, 255), d["name"] | "");
    return send_ok(req);
  }
  if (d["btmod"].is<JsonObject>()) {   // externes Bluetooth-Modul: an/aus und Pins (Bluetooth am Panel: nach Neustart)
    JsonObject bm = d["btmod"];
    Settings *st = new Settings(settings_copy());
    if (bm["on"].is<bool>()) st->btm_on = bm["on"].as<bool>();
    if (bm["rx"].is<int>()) st->btm_rx = (int8_t)constrain((int)bm["rx"], -1, 60);
    if (bm["tx"].is<int>()) st->btm_tx = (int8_t)constrain((int)bm["tx"], -1, 60);
    bool on = st->btm_on;
    int8_t rx = st->btm_rx, tx = st->btm_tx;
    if (on && (rx < 0 || tx < 0 || rx == tx)) {
      delete st;
      return send_err(req, "400 Bad Request", "RX- und TX-Pin für das BT-Modul angeben");
    }
    if (!app_post(EV_SETTINGS_CHANGED, st)) {
      delete st;
      return send_err(req, "503 Service Unavailable", "Panel ist beschäftigt");
    }
    rs485_btmod_set(on, rx, tx);
    return send_ok(req);
  }
  int bus = d["bus"] | -1;
  if (bus < 0 || bus >= RS485_BUSES) return send_err(req, "400 Bad Request", "Ungültiger Bus");
  if (d["baudtest"] | false) {   // Satelliten-Bus: hoehere Baudraten probieren (Ergebnis in GET buses[].btest)
    rs485_baud_test(bus);
    return send_ok(req);
  }
  Rs485Cfg c = rs485_cfg(bus);
  if (d["on"].is<bool>()) c.on = d["on"];
  if (d["mode"].is<int>()) {
    uint8_t m = (uint8_t)constrain((int)d["mode"], 0, RS485_M_MAX);
    if (m != c.mode) c.opt = 0;   // Optionen gelten je Modus (Senden nie still mitnehmen)
    c.mode = m;
  }
  if (d["opt"].is<int>()) c.opt = (uint8_t)constrain((int)d["opt"], 0, 255);   // RS485_NE_* bzw. RS485_SOL_*
  if (d["uart"].is<int>()) {
    int u = d["uart"];
    if ((u < 1 || u >= rs485_uart_count()) && !serport_ext_ok(u)) return send_err(req, "400 Bad Request", "Ungültige Schnittstelle");
    c.uart = (int8_t)u;
  }
  if (d["rx"].is<int>()) c.rx = (int8_t)constrain((int)d["rx"], -1, 60);
  if (d["tx"].is<int>()) c.tx = (int8_t)constrain((int)d["tx"], -1, 60);
  if (d["de"].is<int>()) c.de = (int8_t)constrain((int)d["de"], -1, 60);
  if (d["baud"].is<int>()) {
    int bd = d["baud"];
    c.baud = bd >= 1200 && bd <= 1000000 ? (uint32_t)bd : 0;
  }
  rs485_set_cfg(bus, c);
  return send_ok(req);
}
#endif

#if WITH_AUDIO
// Ton/Musik: Einstellungen, Zustand, Titel- und Ansagenliste
static esp_err_t h_audio_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  AudioCfg c = audio_cfg();
  AudioState st = audio_state();
  d["on"] = c.on;
  d["vol"] = c.vol;
  d["alert_vol"] = c.alert_vol;
  d["sd"] = sd_ok();
  d["playing"] = st.playing;
  d["paused"] = st.paused;
  d["title"] = st.title;
  d["idx"] = st.idx;
  d["status"] = st.status;
  if (c.on && sd_ok()) {
    JsonArray fa = d["files"].to<JsonArray>();
    for (auto &f : audio_files()) fa.add(f);
    JsonArray sa = d["sounds"].to<JsonArray>();
    for (auto &f : audio_sounds()) sa.add(f);
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"on","vol","alert_vol"} | {"cmd":"play|toggle|stop|next|prev","idx"} | {"tone":0..2} | {"sound":"datei.mp3"}
static esp_err_t h_audio_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["on"].is<bool>() || !d["vol"].isNull() || !d["alert_vol"].isNull()) {
    AudioCfg c = audio_cfg();
    if (d["on"].is<bool>()) c.on = d["on"];
    if (!d["vol"].isNull()) c.vol = d["vol"] | c.vol;
    if (!d["alert_vol"].isNull()) c.alert_vol = d["alert_vol"] | c.alert_vol;
    audio_set_cfg(c);
  }
  if (!audio_cfg().on && (d["cmd"].is<const char *>() || !d["tone"].isNull() || d["sound"].is<const char *>()))
    return send_err(req, "409 Conflict", "Ton ist ausgeschaltet.");
  std::string cmd = d["cmd"] | "";
  if (cmd == "play") audio_play(d["idx"] | -1);
  else if (cmd == "toggle") audio_toggle();
  else if (cmd == "stop") audio_stop();
  else if (cmd == "next") audio_next();
  else if (cmd == "prev") audio_prev();
  if (!d["tone"].isNull()) audio_tone((AudioTone)constrain((int)(d["tone"] | 0), 0, 2));
  if (d["sound"].is<const char *>()) {
    std::string f = d["sound"] | "";
    if (f.find('/') != std::string::npos || f.find("..") != std::string::npos) return send_err(req, "400 Bad Request", "Ungültiger Dateiname");
    audio_sound(f);
  }
  return send_ok(req);
}
#endif

#if WITH_LEVEL
// Wasserwaage: Einstellungen, Quellen, aktuelle Neigung, Assistent
static void level_state_json(JsonObject o) {
  VictronInfo v;
  float a, b;
  o["raw_ok"] = level_raw(a, b);
  if (level_get(LEVEL_KEY, v)) {
    o["has"] = v.has;
    o["status"] = v.has ? std::string() : v.status;
    if (v.has) {
      put(o, "pitch", v.lv_pitch);
      put(o, "roll", v.lv_roll);
      o["note"] = v.note;
      o["state"] = v.lv_state;
      if (v.lv_type == 0) {
        put(o, "side", v.lv_side);
        put(o, "jack", v.lv_jack);
      } else {
        JsonArray w = o["wheels"].to<JsonArray>();
        for (float x : v.lv_wheel) w.add(roundf(x * 10) / 10);
      }
    }
  }
  o["wiz"] = level_wizard_step();
}

static esp_err_t h_level_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  LevelCfg c = level_cfg();
  d["on"] = c.on;
  d["src"] = c.src;
  d["type"] = c.type;
  d["yaw"] = roundf(c.yaw * 10) / 10;
  d["mirror"] = c.mirror;
  d["track"] = c.track_cm;
  d["hitch"] = c.hitch_cm;
  d["wb"] = c.wb_cm;
  d["ramp"] = c.ramp_cm;
  d["tol"] = c.tol;
  JsonArray sa = d["sources"].to<JsonArray>();
  for (auto &x : level_sources()) {
    JsonObject o = sa.add<JsonObject>();
    o["key"] = x.key;
    o["name"] = x.name;
  }
  level_state_json(d["now"].to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"on","src","type","yaw","mirror","track","hitch","wb","ramp","tol"} | {"zero":true} | {"wiz":"start|front|right|done|cancel"}
static esp_err_t h_level_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  JsonDocument r(&s_ps);
  r["ok"] = true;
  if (d["zero"] | false) {
    std::string err = level_zero();
    if (!err.empty()) return send_err(req, "409 Conflict", err.c_str());
  } else if (d["wiz"].is<const char *>()) {
    bool ok = false;
    r["msg"] = level_wizard(d["wiz"] | "", ok);
    r["ok"] = ok;
  } else {
    LevelCfg c = level_cfg();
    if (d["on"].is<bool>()) c.on = d["on"];
    if (d["src"].is<const char *>()) c.src = d["src"] | "";
    if (d["type"].is<int>()) c.type = (int)d["type"] ? 1 : 0;
    if (!d["yaw"].isNull()) c.yaw = d["yaw"] | 0.0f;
    if (d["mirror"].is<bool>()) c.mirror = d["mirror"];
    if (!d["track"].isNull()) c.track_cm = d["track"] | c.track_cm;
    if (!d["hitch"].isNull()) c.hitch_cm = d["hitch"] | c.hitch_cm;
    if (!d["wb"].isNull()) c.wb_cm = d["wb"] | c.wb_cm;
    if (!d["ramp"].isNull()) c.ramp_cm = d["ramp"] | c.ramp_cm;
    if (!d["tol"].isNull()) c.tol = d["tol"] | c.tol;
    level_set_cfg(c);
  }
  level_state_json(r["now"].to<JsonObject>());
  std::string s;
  serializeJson(r, s);
  return send_json(req, s);
}
#endif

#if WITH_RULES
// Regel-Engine: Regeln + Blockly-Arbeitsbereich, Zustand, Auswahl (Zigbee-Geraete, Kacheln)
#if WITH_ALARM
// Alarmanlage: GET {cfg, has_pin, st}; POST siehe alarm.h
static esp_err_t h_alarm_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  alarm_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_alarm_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 8192, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err = alarm_post(d.as<JsonObjectConst>());
  if (!err.empty()) return send_err(req, "400 Bad Request", err.c_str());
  return send_ok(req);
}
#endif
static esp_err_t h_rules_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  rules_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// {"rules":[…],"ws":{…}} speichern | {"enable":{"i":n,"on":bool}} | {"run":n} (sofort ausfuehren)
// Virtuelle Schalter: {"add":"Name"} -> {"ok":true,"key":"vsw:3"}, {"remove":"vsw:3"}, {"rename":{"key":"vsw:3","name":"…"}}
static esp_err_t h_vsw_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["add"].is<const char *>()) {
    std::string err, key = vsw_add(d["add"].as<const char *>(), err);
    if (key.empty()) return send_err(req, "400 Bad Request", err);
    return send_json(req, "{\"ok\":true,\"key\":\"" + key + "\"}");
  }
  if (d["remove"].is<const char *>()) {
    if (!vsw_remove(d["remove"].as<const char *>())) return send_err(req, "404 Not Found", "Schalter nicht gefunden");
    return send_ok(req);
  }
  if (d["rename"].is<JsonObject>()) {
    if (!vsw_rename(d["rename"]["key"] | "", d["rename"]["name"] | "")) return send_err(req, "400 Bad Request", "Umbenennen ging nicht");
    return send_ok(req);
  }
  return send_err(req, "400 Bad Request", "Unbekannter Befehl");
}

static esp_err_t h_rules_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 64 * 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage oder zu gross");
  std::string err;
  {
    JsonDocument d(&s_ps);
    if (deserializeJson(d, body, len, DeserializationOption::NestingLimit(RULES_NESTING))) err = "Ungültiges JSON";
    else if (d["enable"].is<JsonObject>()) rules_set_enabled(d["enable"]["i"] | -1, d["enable"]["on"] | false);
    else if (d["run"].is<int>()) rules_run(d["run"].as<int>());
    else err = rules_save(body, len);
  }
  heap_caps_free(body);
  if (!err.empty()) return send_err(req, "400 Bad Request", err);
  return send_ok(req);
}
#if WITH_NOTIFY
// Benachrichtigungen (ntfy): GET Stand | POST {"on","server","topic","token","repeat","quiet","q_from","q_to"}
// und/oder {"test":true} (Testnachricht) – Antwort: neuer Stand
static esp_err_t h_notify_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  notify_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_notify_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 2048, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  std::string err;
  {
    JsonDocument d(&s_ps);
    DeserializationError e = deserializeJson(d, body, len);
    memset(body, 0, len);   // enthaelt ggf. den Zugangsschluessel
    if (e) err = "Ungültiges JSON";
    else err = notify_save(d.as<JsonObjectConst>());
  }
  heap_caps_free(body);
  if (!err.empty()) return send_err(req, "400 Bad Request", err);
  return h_notify_get(req);
}
#endif
// Blockly (Apache-2.0) aus dem Flash, gzip – der Browser haelt es im Zwischenspeicher
static esp_err_t send_gz_js(httpd_req_t *req, const uint8_t *p, size_t n) {
  httpd_resp_set_type(req, "application/javascript; charset=utf-8");
  httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
  httpd_resp_set_hdr(req, "Cache-Control", "max-age=604800");
  return httpd_resp_send(req, (const char *)p, n);
}
static esp_err_t h_blockly(httpd_req_t *req) { return send_gz_js(req, BLOCKLY_JS_GZ, BLOCKLY_JS_GZ_LEN); }
static esp_err_t h_blockly_msg(httpd_req_t *req) {
  if (query(req, "l") == "en") return send_gz_js(req, BLOCKLY_EN_GZ, BLOCKLY_EN_GZ_LEN);
  return send_gz_js(req, BLOCKLY_DE_GZ, BLOCKLY_DE_GZ_LEN);
}
#endif

static esp_err_t h_victron_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 2048, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["scan"] | false) victron_discovery_start();
  if (!d["add"].isNull()) {
    std::string err = victron_add(d["add"]["mac"] | "", d["add"]["key"] | "", d["add"]["name"] | "");
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (!d["key"].isNull()) {
    std::string err = victron_set_key(d["key"]["mac"] | "", d["key"]["key"] | "");
    if (!err.empty()) return send_err(req, "400 Bad Request", err);
  }
  if (d["remove"].is<const char *>()) victron_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) victron_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (!d["pin"].isNull()) {   // {"pin":{"mac","pin"}}: PIN zum Schalten per Bluetooth (6 Ziffern, leer = 000000)
    std::string pin = d["pin"]["pin"] | "";
    for (char ch : pin)
      if (ch < '0' || ch > '9') return send_err(req, "400 Bad Request", "Die PIN besteht nur aus Ziffern");
    if (pin.size() > 6) return send_err(req, "400 Bad Request", "Die PIN hat höchstens 6 Ziffern");
    vctl_set_pin(d["pin"]["mac"] | "", pin);
  }
  return send_ok(req);
}

#if WITH_SATELLITES
// ---------------------------------------------------------------- Satelliten
static esp_err_t h_sat_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["enabled"] = panelsat_enabled();
  d["ble"] = ble_proto_on(BLE_P_SAT);
  d["password"] = panelsat_password();
  JsonArray a = d["satellites"].to<JsonArray>();
  for (auto &n : panelsat_nodes()) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = n.id;
    o["name"] = n.name;
    o["ip"] = n.ip;
    o["fw"] = n.fw;
    o["rssi"] = n.rssi;
    o["online"] = n.online;
    o["mqtt"] = (n.via & 1) != 0;
    o["udp"] = (n.via & 2) != 0;
    o["bt"] = (n.via & 4) != 0;
    o["age"] = n.age_s;
    o["devices"] = n.devices;
  }
  // Satelliten im Einrichtungsmodus (BOOT 3 s am Satelliten) und Stand der Einrichtung
  JsonObject pr = d["pair"].to<JsonObject>();
  pr["wifi_off"] = settings_copy().net_mode == NET_OFF;
  pr["searching"] = satpair_searching();
  pr["left"] = satpair_search_left();
  pr["state"] = satpair_state();
  pr["status"] = satpair_status();
  pr["ip"] = satpair_ip();
  JsonArray pc = pr["cands"].to<JsonArray>();
  for (auto &c : satpair_candidates()) {
    JsonObject o = pc.add<JsonObject>();
    o["mac"] = c.mac;
    o["name"] = c.name;
    o["rssi"] = c.rssi;
  }
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

// {"forget":"<id>"} {"password":"..."}
static esp_err_t h_sat_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (d["forget"].is<const char *>()) panelsat_forget(d["forget"].as<const char *>());
  if (d["password"].is<const char *>()) panelsat_set_password(d["password"].as<const char *>());
  // Neuen Satelliten hinzufuegen: {"search":true} sucht 3 Minuten per Bluetooth
  if (d["search"] | false) {
    if (settings_copy().net_mode == NET_OFF) return send_err(req, "409 Conflict", "Satelliten brauchen WLAN – am Panel ist „WLAN aus“ eingestellt.");
    satpair_search_start();
  }
  // Neuen Satelliten einrichten: {"pair":"<mac>"} – WLAN-Daten je Betriebsart und Passwort per Bluetooth
  if (d["pair"].is<const char *>()) {
    std::string err = satpair_start(d["pair"].as<const char *>());
    if (!err.empty()) return send_err(req, "409 Conflict", err.c_str());
  }
  // Fremde Geraete (MQTT): {"point":"satio:MQTT/switch5","set":"t","value":"21.5"} – Befehle siehe PointCtl (sat_proto.h)
  if (d["point"].is<const char *>() && d["set"].is<const char *>()) {
    std::string err, v;
    if (d["value"].is<const char *>()) v = d["value"].as<const char *>();
    else if (!d["value"].isNull()) serializeJson(d["value"], v);
    if (!panelsat_point_set(d["point"].as<const char *>(), (d["set"].as<const char *>())[0], v, &err))
      return send_err(req, "409 Conflict", err.empty() ? "Nicht möglich." : err.c_str());
  }
  // Schalter am Satelliten: {"switch":"satio:<sat>/switch1","on":true}; Dimmer: {"switch":..,"bri":40} (0 = aus)
  // Farblicht: {"switch":..,"hs":[30,80]} bzw. {"switch":..,"ct":250}
  if (d["switch"].is<const char *>() && (d["hs"].is<JsonArrayConst>() || d["ct"].is<int>())) {
    std::string err;
    bool ok = d["ct"].is<int>() ? panelsat_light(d["switch"].as<const char *>(), -1, -1, d["ct"].as<int>(), &err)
                                : panelsat_light(d["switch"].as<const char *>(), d["hs"][0] | 0, d["hs"][1] | 0, -1, &err);
    if (!ok) return send_err(req, "409 Conflict", err.c_str());
  } else if (d["switch"].is<const char *>() && d["bri"].is<int>()) {
    std::string err;
    if (!panelsat_dim(d["switch"].as<const char *>(), d["bri"].as<int>(), &err)) return send_err(req, "409 Conflict", err.c_str());
  } else if (d["switch"].is<const char *>()) {
    std::string err;
    if (!panelsat_switch(d["switch"].as<const char *>(), d["on"] | false, &err)) return send_err(req, "409 Conflict", err.c_str());
  }
  return send_ok(req);
}

// ---------------------------------------------------------------- Zusatzdisplays
static bool web_authed(httpd_req_t *req);
static esp_err_t web_deny(httpd_req_t *req);
// Pruefwert eines Zusatzdisplays aus dem Kopf X-SOC-Sig
static bool rd_sig(httpd_req_t *req, const std::string &msg) {
  char h[20] = "";
  if (httpd_req_get_hdr_value_str(req, "X-SOC-Sig", h, sizeof(h)) != ESP_OK) return false;
  return ui_remote_sig_ok(msg, h);
}

// Editor (angemeldet): Liste der Displays. Zusatzdisplay (ohne Anmeldung, mit Pruefwert "avail|<id>"): Kachelauswahl
static esp_err_t h_rdisp_get(httpd_req_t *req) {
  char q[96] = "", id[48] = "", av[4] = "";
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) == ESP_OK) {
    httpd_query_key_value(q, "id", id, sizeof(id));
    httpd_query_key_value(q, "avail", av, sizeof(av));
  }
  bool authed = web_authed(req);
  if (av[0] == '1' && (authed || rd_sig(req, std::string("avail|") + id)))
    return send_json(req, ui_remote_avail_json(id));   // Auswahl am Zusatzdisplay
  if (!authed) return web_deny(req);
  return send_json(req, ui_remote_json());
}

// {"id":"Display-…","tiles":["key",…],"name":"…"} | {"forget":"Display-…"}
static esp_err_t h_rdisp_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 4096, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  bool authed = web_authed(req);
  bool dev = !authed && rd_sig(req, std::string("sel|") + std::string(body, len));   // Zusatzdisplay selbst
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (!authed && !dev) return web_deny(req);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (!authed && (!d["forget"].isNull() || !d["name"].isNull())) return web_deny(req);   // Display darf nur waehlen
  if (d["forget"].is<const char *>()) ui_remote_forget(d["forget"].as<const char *>());
  if (d["id"].is<const char *>()) {
    std::vector<std::string> keys;
    for (const char *k : d["tiles"].as<JsonArrayConst>()) keys.push_back(k);
    if (!ui_remote_set(d["id"].as<const char *>(), keys, d["name"] | "")) return send_err(req, "404 Not Found", "Display unbekannt");
  }
  return send_ok(req);
}

#endif
// ---------------------------------------------------------------- Cerbo GX
static esp_err_t h_cerbo_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  d["enabled"] = cerbo_enabled();
  CerboConfig c = cerbo_config();
  d["host"] = c.host;
  d["port"] = c.port;
  d["portal"] = c.portal;
  d["user"] = c.user;
  d["has_pass"] = !c.pass.empty();
  d["connected"] = cerbo_connected();
  d["status"] = cerbo_status();
  d["portal_id"] = cerbo_portal_id();
  d["find_running"] = gx_find_running();
  d["find_status"] = gx_find_status();
#if WITH_GXOUT
  gx_out_status(d["gxout"].to<JsonObject>());   // kurz; die ganze Auswahl liefert /api/gxout
#endif
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}

#if WITH_GXOUT
// Panel-Werte an den GX (Beta): GET Auswahl, moegliche Werte, Status; POST {"on":bool,"items":[…]} (beides optional)
static esp_err_t h_gxout_get(httpd_req_t *req) {
  JsonDocument d(&s_ps);
  gx_out_json(d.to<JsonObject>());
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
static esp_err_t h_gxout_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 12288, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  std::string err = gx_out_set(d.as<JsonObjectConst>());
  if (!err.empty()) return send_err(req, "400 Bad Request", tr(err.c_str()));
  return send_ok(req);
}
#endif

// {"host","port","portal","user","pass","clear_pass"} – fehlende Felder bleiben, wie sie sind
static esp_err_t h_cerbo_post(httpd_req_t *req) {
  if (!cerbo_enabled()) return send_err(req, "400 Bad Request", "Cerbo GX ist in der Firmware ausgeschaltet");
  size_t len;
  char *body = read_body(req, 1024, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  CerboConfig c = cerbo_config();
  auto trim = [](std::string t) {
    while (!t.empty() && t.back() == ' ') t.pop_back();
    while (!t.empty() && t.front() == ' ') t.erase(0, 1);
    return t;
  };
  if (d["host"].is<const char *>()) c.host = trim(d["host"].as<const char *>()).substr(0, 64);
  if (d["port"].is<int>()) c.port = constrain((int)d["port"], 1, 65535);
  if (d["portal"].is<const char *>()) c.portal = trim(d["portal"].as<const char *>()).substr(0, 32);
  if (d["user"].is<const char *>()) c.user = trim(d["user"].as<const char *>()).substr(0, 64);
  if (d["pass"].is<const char *>() && strlen(d["pass"].as<const char *>()) > 0) c.pass = d["pass"].as<const char *>();
  if (d["clear_pass"] | false) c.pass.clear();
  if (d["find"] | false) {   // GX im Netz suchen und eintragen (Ergebnis ueber GET find_status)
    if (!gx_find_start() && !gx_find_running()) return send_err(req, "409 Conflict", gx_find_status().c_str());
    return send_ok(req);
  }
  cerbo_set_config(c);
  return send_ok(req);
}

// ---------------------------------------------------------------- Bildschirmschoner
static esp_err_t h_saver_preview(httpd_req_t *req) {
  app_post(EV_SAVER_PREVIEW);
  return send_ok(req);
}

static esp_err_t h_logo_get(httpd_req_t *req) {
  File f = LittleFS.open("/saver_logo.png", "r");
  if (!f) return send_err(req, "404 Not Found", "Kein eigenes Logo");
  httpd_resp_set_type(req, "image/png");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  char *buf = (char *)malloc(4096);
  size_t n;
  while ((n = f.read((uint8_t *)buf, 4096)) > 0)
    if (httpd_resp_send_chunk(req, buf, n) != ESP_OK) break;
  free(buf);
  f.close();
  return httpd_resp_send_chunk(req, nullptr, 0);
}

// Logo: fmt=bin (uint16 Breite, uint16 Hoehe, dann RGB565+Alpha) oder fmt=png (Vorschau fuer den Editor)
static esp_err_t h_logo_post(httpd_req_t *req) {
  if (query(req, "delete") == "1") {
    LittleFS.remove("/saver_logo.bin");
    LittleFS.remove("/saver_logo.png");
    app_post(EV_SAVER_LOGO);
    return send_ok(req);
  }
  std::string fmt = query(req, "fmt");
  bool bin = fmt == "bin";
  if (!bin && fmt != "png") return send_err(req, "400 Bad Request", "fmt muss bin oder png sein");
  size_t len = req->content_len;
  if (len < 8 || len > 400 * 300 * 3 + 4) return send_err(req, "400 Bad Request", "Logo zu groß (höchstens 400 × 300)");
  const char *tmp = bin ? "/saver_logo.bin.tmp" : "/saver_logo.png.tmp";
  File f = LittleFS.open(tmp, "w");
  if (!f) return send_err(req, "500 Internal Server Error", "Datei konnte nicht angelegt werden");
  char *buf = (char *)malloc(8192);
  size_t got = 0;
  bool ok = true;
  uint8_t hdr[4];
  while (got < len) {
    int r = httpd_req_recv(req, buf, std::min((size_t)8192, len - got));
    if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (r <= 0) {
      ok = false;
      break;
    }
    if (got < 4)
      for (int i = 0; i < r && got + i < 4; i++) hdr[got + i] = buf[i];
    f.write((const uint8_t *)buf, r);
    got += r;
  }
  free(buf);
  f.close();
  if (ok && bin) {
    uint16_t w = hdr[0] | (hdr[1] << 8), h = hdr[2] | (hdr[3] << 8);
    ok = w && h && w <= 400 && h <= 300 && len == (size_t)w * h * 3 + 4;
  }
  if (!ok) {
    LittleFS.remove(tmp);
    return send_err(req, "400 Bad Request", "Logo-Datei ist ungültig");
  }
  const char *dst = bin ? "/saver_logo.bin" : "/saver_logo.png";
  LittleFS.remove(dst);
  LittleFS.rename(tmp, dst);
  if (bin) app_post(EV_SAVER_LOGO);
  return send_ok(req);
}

// ---------------------------------------------------------------- Funkchip ESP32-C6 (P4)
#if WITH_C6_UPDATE
// POST /api/c6 {"file":false} = Update aus dem Internet (Original), {"file":true} = aus /sd/c6.bin,
// {"soc":true} = unsere Firmware (c6.bin) aus dem GitHub-Release laden (ohne SD); Stand in /api/info "c6"
static esp_err_t h_c6_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 512, len);
  bool file = false, soc = false;
  if (body) {
    JsonDocument d(&s_ps);
    if (!deserializeJson(d, body, len)) {
      file = d["file"] | false;
      soc = d["soc"] | false;
    }
    heap_caps_free(body);
  }
  std::string err;
  bool ok = soc ? c6_update_soc(err) : c6_update_start(file, err);
  if (!ok) return send_err(req, "409 Conflict", err);
  return send_ok(req);
}
#endif

#if WITH_BTMOD_UPDATE
// POST /api/btmodupd {"source":0} = aus dem Internet (oeffentliches Abbild), {"source":1} = von /sd/btmod.bin.
// Spielt die Firmware des externen BT-Moduls ueber die HCI-Leitung ein; Stand in /api/info "btmod.upd".
static esp_err_t h_btmodupd_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 256, len);
  int source = 0;
  if (body) {
    JsonDocument d(&s_ps);
    if (!deserializeJson(d, body, len)) source = d["source"] | 0;
    heap_caps_free(body);
  }
  std::string err;
  if (!btmod_update_start(source, err)) return send_err(req, "409 Conflict", err);
  return send_ok(req);
}
#endif

#if WITH_PANEL_UPDATE
// POST /api/panelupd {} = Panel-Firmware jetzt aus dem Internet laden und installieren (danach Neustart).
// {"check":true} = nur sofort nach einer neuen Version schauen (ohne zu installieren). Stand in /api/info "pupd".
static esp_err_t h_panelupd_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 128, len);
  bool check = false;
  if (body) {
    JsonDocument d(&s_ps);
    if (!deserializeJson(d, body, len)) check = d["check"] | false;
    heap_caps_free(body);
  }
  if (check) {
    panel_update_check_now();
    return send_ok(req);
  }
  std::string err;
  if (!panel_update_start(err)) return send_err(req, "409 Conflict", err);
  return send_ok(req);
}
#endif

#if WITH_H2_UPDATE
// POST /api/h2upd {} = Zigbee-Funkmodul (H2) jetzt aktualisieren (beide Programme, jedes nur bei neuerer Version).
// {"source":1} = aus SD-Dateien statt Internet. {"check":true} = nur sofort pruefen. Stand in /api/info "h2upd".
static esp_err_t h_h2upd_post(httpd_req_t *req) {
  size_t len;
  char *body = read_body(req, 128, len);
  bool check = false;
  int source = 0;
  if (body) {
    JsonDocument d(&s_ps);
    if (!deserializeJson(d, body, len)) {
      check = d["check"] | false;
      source = d["source"] | 0;
    }
    heap_caps_free(body);
  }
  if (check) {
    h2_update_check_now();
    return send_ok(req);
  }
  std::string err;
  if (!h2_update_start(source, err)) return send_err(req, "409 Conflict", err);
  return send_ok(req);
}
#endif

// ---------------------------------------------------------------- OTA
static esp_err_t h_ota(httpd_req_t *req) {
  const esp_partition_t *part = esp_ota_get_next_update_partition(nullptr);
  if (!part) return send_err(req, "500 Internal Server Error", "Keine OTA-Partition");
#if CONFIG_IDF_TARGET_ESP32P4
  if (req->content_len > part->size && part->size <= 0x600000)   // alte P4-Aufteilung 2 x 6 MB (bis 0.2.64)
#else
  if (req->content_len > part->size && part->size <= 0x400000)   // alte Aufteilung 2 x 4 MB (bis 0.2.26)
#endif
    return send_err(req, "400 Bad Request",
                    "Firmware zu groß für die alte Speicheraufteilung – einmal im Online-Flasher „Nur Firmware“ "
                    "aufspielen (Einstellungen und Kacheln bleiben), danach gehen Updates wieder hier");
  if (req->content_len == 0 || req->content_len > part->size) return send_err(req, "400 Bad Request", "Datei zu groß");
  esp_ota_handle_t h;
  // Stueckweise loeschen (beim Schreiben): OTA_SIZE_UNKNOWN loescht vorab die ganze Partition (> 3 MB, mehrere Sekunden)
  // – waehrenddessen liest niemand vom Netz, und die Verbindung riss beim P4 nach ~130 KB ab
  if (esp_ota_begin(part, OTA_WITH_SEQUENTIAL_WRITES, &h) != ESP_OK) return send_err(req, "500 Internal Server Error", "OTA-Start fehlgeschlagen");
  char *buf = (char *)malloc(8192);
  size_t got = 0;
  bool ok = true;
  while (got < req->content_len) {
    int r = httpd_req_recv(req, buf, std::min((size_t)8192, req->content_len - got));
    if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (r <= 0 || esp_ota_write(h, buf, r) != ESP_OK) {
      ok = false;
      break;
    }
    got += r;
  }
  free(buf);
  if (!ok) {
    esp_ota_abort(h);
    return send_err(req, "500 Internal Server Error", "Übertragung abgebrochen");
  }
  if (esp_ota_end(h) != ESP_OK) return send_err(req, "400 Bad Request", "Ungültige Firmware-Datei");
  if (esp_ota_set_boot_partition(part) != ESP_OK) return send_err(req, "500 Internal Server Error", "Boot-Partition nicht gesetzt");
  send_ok(req);
  app_post(EV_REBOOT);
  return ESP_OK;
}

// ---------------------------------------------------------------- Start
static const uint32_t WEB_IDLE_MS = 15UL * 60 * 1000;   // "bei Bedarf": so lange ohne Zugriff, dann aus
typedef esp_err_t (*WebHandler)(httpd_req_t *);

// ---------------------------------------------------------------- Zugangspasswort
// Wie bei Satelliten und Victron-Display (devsetup.h): ab Werk "panelsat", beim ersten Oeffnen muss ein eigenes
// vergeben werden; Anmeldung per Cookie "socauth" (4 Sitzungen, nur im RAM), 5 Fehlversuche -> 30 s Pause.
// Alles im httpd-Task; das Zuruecksetzen aus dem Panel-Menue schreibt NVS und setzt nur ein Kennzeichen.
static const char *WEB_DEFAULT_PW = "panelsat";
static std::string s_pw;
static bool s_pw_set = false, s_pw_loaded = false;
static std::string s_tok[4];
static uint8_t s_tok_next = 0, s_fails = 0;
static uint32_t s_lock_until = 0;
static std::atomic<bool> s_pw_reload{false};

static void pw_load() {
  if (s_pw_reload.exchange(false)) {
    s_pw_loaded = false;
    for (auto &t : s_tok) t.clear();   // alle abmelden
  }
  if (s_pw_loaded) return;
  Preferences p;
  bool ok = p.begin("devsetup", true);
  s_pw = ok ? p.getString("apw", WEB_DEFAULT_PW).c_str() : WEB_DEFAULT_PW;
  s_pw_set = ok && p.getBool("pwset", false);
  if (ok) p.end();
  s_pw_loaded = true;
}
static void pw_save() {
  Preferences p;
  if (!p.begin("devsetup", false)) return;
  p.putString("apw", s_pw.c_str());
  p.putBool("pwset", s_pw_set);
  p.end();
}
bool web_password_set() {
  Preferences p;
  bool ok = p.begin("devsetup", true), set = ok && p.getBool("pwset", false);
  if (ok) p.end();
  return set;
}
void web_password_reset() {
  Preferences p;
  if (p.begin("devsetup", false)) {
    p.putString("apw", WEB_DEFAULT_PW);
    p.putBool("pwset", false);
    p.end();
  }
  s_pw_reload = true;
  log_w("Zugangspasswort der Weboberflaeche zurueckgesetzt");
}

static bool web_authed(httpd_req_t *req) {
  pw_load();
  if (!s_pw_set) return false;
  char c[384];
  size_t n = httpd_req_get_hdr_value_len(req, "Cookie");
  if (!n || n >= sizeof(c) || httpd_req_get_hdr_value_str(req, "Cookie", c, sizeof(c)) != ESP_OK) return false;
  const char *p = strstr(c, "socauth=");
  if (!p || strlen(p + 8) < 32) return false;
  std::string t(p + 8, 32);
  for (auto &k : s_tok)
    if (!k.empty() && k == t) return true;
  return false;
}
static esp_err_t web_deny(httpd_req_t *req) {
  httpd_resp_set_status(req, "401 Unauthorized");
  httpd_resp_set_type(req, "application/json");
  return httpd_resp_sendstr(req, s_pw_set ? "{\"auth\":\"login\",\"error\":\"Bitte anmelden.\"}"
                                          : "{\"auth\":\"setup\",\"error\":\"Bitte zuerst ein Zugangspasswort festlegen.\"}");
}
static void new_session(httpd_req_t *req) {
  // Max-Age: die Home-Bildschirm-„App“ am iPhone verwirft Sitzungs-Cookies beim Schliessen – so bleibt sie angemeldet,
  // bis das Panel neu startet (die Kennungen liegen nur im RAM) oder sich mehr als vier Geraete angemeldet haben
  static char cookie[112];   // httpd merkt sich nur den Zeiger bis zum Senden
  char t[33];
  for (int i = 0; i < 4; i++) snprintf(t + i * 8, 9, "%08lx", (unsigned long)esp_random());
  s_tok[s_tok_next] = t;
  s_tok_next = (s_tok_next + 1) % 4;
  snprintf(cookie, sizeof(cookie), "socauth=%s; Path=/; Max-Age=2592000; HttpOnly; SameSite=Strict", t);
  httpd_resp_set_hdr(req, "Set-Cookie", cookie);
}
static bool pw_locked(httpd_req_t *req) {
  if (s_lock_until && (int32_t)(millis() - s_lock_until) < 0) {
    send_err(req, "429 Too Many Requests", "Zu viele Versuche – bitte 30 Sekunden warten.");
    return true;
  }
  s_lock_until = 0;
  return false;
}
static esp_err_t pw_wrong(httpd_req_t *req) {
  if (++s_fails >= 5) {
    s_fails = 0;
    s_lock_until = (millis() + 30000) | 1;
  }
  return send_err(req, "403 Forbidden", "Passwort falsch.");
}

// GET: {"setup":bool,"authed":bool}
static esp_err_t h_auth_get(httpd_req_t *req) {
  pw_load();
  JsonDocument d(&s_ps);
  d["setup"] = !s_pw_set;
  d["authed"] = web_authed(req);
  return send_json_doc(req, d);   // Ausgabe in den PSRAM serialisieren (nicht in den knappen internen RAM)
}
// POST {"pw":"…"} = anmelden | {"old":"…","new":"…"} = Passwort festlegen/aendern (erstes Mal mit "panelsat")
static esp_err_t h_auth_post(httpd_req_t *req) {
  pw_load();
  size_t len;
  char *body = read_body(req, 512, len);
  if (!body) return send_err(req, "400 Bad Request", "Leere Anfrage");
  JsonDocument d(&s_ps);
  DeserializationError e = deserializeJson(d, body, len);
  heap_caps_free(body);
  if (e) return send_err(req, "400 Bad Request", "Ungültiges JSON");
  if (pw_locked(req)) return ESP_OK;
  if (d["new"].is<const char *>()) {
    std::string oldp = d["old"] | "", newp = d["new"] | "";
    if (oldp != s_pw) return pw_wrong(req);
    if (newp.size() < 8 || newp.size() > 63) return send_err(req, "400 Bad Request", "Das neue Passwort braucht 8 bis 63 Zeichen.");
    if (newp == WEB_DEFAULT_PW) return send_err(req, "400 Bad Request", "Bitte ein anderes als das Standardpasswort nehmen.");
    s_fails = 0;
    s_pw = newp;
    s_pw_set = true;
    pw_save();
    for (auto &t : s_tok) t.clear();   // alle anderen abmelden
    new_session(req);
    return send_ok(req);
  }
  if (!s_pw_set) return web_deny(req);
  if (s_pw != (const char *)(d["pw"] | "")) return pw_wrong(req);
  s_fails = 0;
  new_session(req);
  return send_ok(req);
}

// Ohne Anmeldung: die Seite selbst (Editor, Captive Portal) und die Anmeldung. /api/rdisp prueft selbst (Zusatzdisplays).
static bool web_open(const char *uri) {
  if (strncmp(uri, "/api/", 5) != 0) return true;
#if WITH_SATELLITES
  return !strncmp(uri, "/api/auth", 9) || !strncmp(uri, "/api/rdisp", 10);
#else
  return !strncmp(uri, "/api/auth", 9);
#endif
}

// Jede Anfrage merkt sich die Zeit (fuer das Abschalten bei Bedarf), dann der eigentliche Handler
static esp_err_t tramp(httpd_req_t *req) {
  s_last_req = millis();
  if (!web_open(req->uri) && !web_authed(req)) return web_deny(req);
  // Waehrend der Anfrage auch kleine Speicherstuecke (Texte, Kopien der Geraeteliste) ins PSRAM legen
  heap_caps_malloc_extmem_enable(16);
  esp_err_t r = ((WebHandler)req->user_ctx)(req);
  heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN);
  return r;
}

static void reg(const char *uri, httpd_method_t m, WebHandler fn) {
  httpd_uri_t u;
  memset(&u, 0, sizeof(u));
  u.uri = uri;
  u.method = m;
  u.handler = tramp;
  u.user_ctx = (void *)fn;
  if (httpd_register_uri_handler(s_srv, &u) != ESP_OK) log_w("Webserver: %s nicht angemeldet (max_uri_handlers?)", uri);
}

void web_begin() {
  if (net_mode() == NET_OFF) return;   // ohne WLAN erreicht ihn niemand
  if (g_settings.web_mode == 0) web_start();
  else log_i("Webinterface: nur bei Bedarf (Einstellungen > Netzwerk)");
}

bool web_running() { return s_srv != nullptr; }
bool web_busy() { return s_srv && millis() - s_last_req < 10000; }

void web_stop() {
  if (!s_srv) return;
  ha_link_server(nullptr);
  httpd_stop(s_srv);
  s_srv = nullptr;
  log_i("Webinterface beendet");
}

void web_loop() {
  if (!s_srv || g_settings.web_mode == 0) return;
  if (millis() - s_last_req > WEB_IDLE_MS) web_stop();
}

uint32_t web_idle_left_s() {
  if (!s_srv || g_settings.web_mode == 0) return 0;
  uint32_t idle = millis() - s_last_req;
  return idle >= WEB_IDLE_MS ? 0 : (WEB_IDLE_MS - idle) / 1000;
}

void web_start() {
  s_last_req = millis();
  if (s_srv) return;
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.stack_size = 8192;   // gemessen mit offenem Editor max. ~2,5 KB (P4 hatte bis 0.2.67 10240)
  cfg.max_uri_handlers = 140;   // je Eintrag nur ein Zeiger; Fehler meldet reg()
  // Hoechstens 3 Besucher gleichzeitig (Editor/Live-Ansicht, HA-Integration, App); eine vierte Verbindung schliesst die
  // aelteste. So kann der Webserver den kleinen Socket-Vorrat (P4: 16 fuer alles) nicht mehr leeren.
  cfg.max_open_sockets = 3;
  cfg.lru_purge_enable = true;
  cfg.recv_wait_timeout = 20;
  cfg.send_wait_timeout = 20;
  // Verschwundene Gegenstellen (Handy ueber Tailscale weg, WLAN-Abbruch) belegen sonst ihre Verbindung, bis der
  // ganze Socket-Vorrat (lwIP, 16 fuer alles) leer ist – dann wird jede neue Verbindung abgewiesen. TCP-Keepalive
  // gibt sie nach ~45 s frei.
  cfg.keep_alive_enable = true;
  cfg.keep_alive_idle = 30;
  cfg.keep_alive_interval = 5;
  cfg.keep_alive_count = 3;
  cfg.core_id = 0;
  if (httpd_start(&s_srv, &cfg) != ESP_OK) {
    log_e("HTTP-Server konnte nicht starten");
    s_srv = nullptr;
    return;
  }
  log_i("Webinterface gestartet");
  ha_link_server(s_srv);
  reg("/", HTTP_GET, h_index);
  reg("/index.html", HTTP_GET, h_index);
  reg("/live", HTTP_GET, h_index);   // Live-Ansicht: derselbe Editor im Bedien-Modus
  reg("/apple-touch-icon.png", HTTP_GET, h_app_icon);
  reg("/manifest.webmanifest", HTTP_GET, h_manifest);
  reg("/api/info", HTTP_GET, h_info);
  reg("/api/auth", HTTP_GET, h_auth_get);
  reg("/api/auth", HTTP_POST, h_auth_post);
  reg("/api/devices", HTTP_GET, h_devices);
  reg("/api/layout", HTTP_GET, h_layout_get);
  reg("/api/layout", HTTP_POST, h_layout_post);
#if WITH_GXOV
  reg("/api/gxov", HTTP_GET, h_gxov_levels);
#endif
  reg("/api/bg", HTTP_GET, h_bg_get);
  reg("/api/bg", HTTP_POST, h_bg_post);
  reg("/api/splash", HTTP_GET, h_splash_get);
  reg("/api/screenshot", HTTP_GET, h_screenshot_get);
  reg("/api/splash", HTTP_POST, h_splash_post);
#if WITH_USER_ICONS
  reg("/api/icons", HTTP_GET, h_icons_get);
  reg("/api/icons", HTTP_POST, h_icons_post);
  reg("/api/icon", HTTP_GET, h_icon_file);
#endif
  reg("/api/settings", HTTP_GET, h_settings_get);
  reg("/api/settings", HTTP_POST, h_settings_post);
  reg("/api/wifi", HTTP_POST, h_wifi_post);
  reg("/api/wifi", HTTP_GET, h_wifi_get);
  reg("/api/refresh", HTTP_POST, h_refresh);
  reg("/api/reboot", HTTP_POST, h_reboot);
#if defined(BOARD_P4) && BOARD_P4
  reg("/api/board", HTTP_POST, h_board_post);
#endif
  reg("/api/ota", HTTP_POST, h_ota);
  reg("/api/time", HTTP_POST, h_time_post);
  reg("/api/saver", HTTP_POST, h_saver_preview);
  reg("/api/truma", HTTP_GET, h_truma_get);
  reg("/api/truma", HTTP_POST, h_truma_post);
  reg("/api/heat", HTTP_GET, h_heat_get);
  reg("/api/heat", HTTP_POST, h_heat_post);
#if WITH_HYMER
  reg("/api/hymer", HTTP_GET, h_hymer_get);
  reg("/api/hymer", HTTP_POST, h_hymer_post);
#endif
  reg("/api/live", HTTP_POST, h_live_post);
  reg("/api/live", HTTP_GET, h_live_get);
#if WITH_HA_LINK
  {
    httpd_uri_t u;
    memset(&u, 0, sizeof(u));
    u.uri = "/api/ha";
    u.method = HTTP_GET;
    u.handler = h_ha_ws;
    u.is_websocket = true;
    httpd_register_uri_handler(s_srv, &u);
  }
  reg("/api/halink", HTTP_GET, h_halink_get);
  reg("/api/halink", HTTP_POST, h_halink_post);
#endif
#if WITH_SHELLY_BLE
  reg("/api/shb", HTTP_GET, h_shb_get);
  reg("/api/shb", HTTP_POST, h_shb_post);
#endif
  reg("/api/dbglog", HTTP_GET, h_dbglog_get);
  reg("/api/dbglog", HTTP_POST, h_dbglog_post);
#if WITH_TAILSCALE
  reg("/api/ts", HTTP_GET, h_ts_get);
  reg("/api/ts", HTTP_POST, h_ts_post);
#endif
#if WITH_HOBBY
  reg("/api/hobby", HTTP_GET, h_hobby_get);
  reg("/api/hobby", HTTP_POST, h_hobby_post);
#endif
#if WITH_CARAWATER
  reg("/api/carawater", HTTP_GET, h_cw_get);
  reg("/api/carawater", HTTP_POST, h_cw_post);
#endif
#if WITH_IPIXEL
  reg("/api/ipixel", HTTP_GET, h_ipx_get);
  reg("/api/ipixel", HTTP_POST, h_ipx_post);
#endif
#if WITH_LIPPERT
  reg("/api/lippert", HTTP_GET, h_lp_get);
  reg("/api/lippert", HTTP_POST, h_lp_post);
#endif
#if WITH_STARLINK
  reg("/api/starlink", HTTP_GET, h_sk_get);
  reg("/api/starlink", HTTP_POST, h_sk_post);
#endif
#if WITH_GPS
  reg("/api/gps", HTTP_GET, h_gps_get);
  reg("/api/gps", HTTP_POST, h_gps_post);
#endif
#if WITH_ALARM
  reg("/api/alarm", HTTP_GET, h_alarm_get);
  reg("/api/alarm", HTTP_POST, h_alarm_post);
#endif
#if WITH_WEATHER
  reg("/api/weather", HTTP_GET, h_weather_get);
  reg("/api/weather", HTTP_POST, h_weather_post);
#endif
#if WITH_NBUS
#if WITH_MASSCOMBI
  reg("/api/masscombi", HTTP_GET, h_mc_get);
  reg("/api/masscombi", HTTP_POST, h_mc_post);
#endif
  reg("/api/nbus", HTTP_GET, h_nbus_get);
  reg("/api/nbus", HTTP_POST, h_nbus_post);
#endif
#if WITH_MODEM
  reg("/api/modem", HTTP_GET, h_modem_get);
  reg("/api/modem", HTTP_POST, h_modem_post);
#endif
#if WITH_MESHTASTIC
  reg("/api/mesh", HTTP_GET, h_mesh_get);
  reg("/api/mesh", HTTP_POST, h_mesh_post);
#endif
#if WITH_CC1101
  reg("/api/cc1101", HTTP_GET, h_cc_get);
  reg("/api/cc1101", HTTP_POST, h_cc_post);
#endif
#if WITH_CANFD
  reg("/api/canfd", HTTP_GET, h_canfd_get);
  reg("/api/canfd", HTTP_POST, h_canfd_post);
#endif
#if WITH_WSENS
  reg("/api/wsens", HTTP_GET, h_ws_get);
  reg("/api/wsens", HTTP_POST, h_ws_post);
#endif
#if WITH_MQTT_USER
  reg("/api/mqttuser", HTTP_GET, h_mqu_get);
  reg("/api/mqttuser", HTTP_POST, h_mqu_post);
#endif
#if WITH_PSWITCH
  reg("/api/pswitch", HTTP_GET, h_psw_get);
  reg("/api/pswitch", HTTP_POST, h_psw_post);
#endif
#if WITH_CBE
  reg("/api/cbe", HTTP_GET, h_cbe_get);
  reg("/api/cbe", HTTP_POST, h_cbe_post);
#endif
#if WITH_BLESENS
  reg("/api/blesens", HTTP_GET, h_bs_get);
  reg("/api/blesens", HTTP_POST, h_bs_post);
#endif
#if WITH_SEELEVEL
  reg("/api/seelevel", HTTP_GET, h_sl_get);
  reg("/api/seelevel", HTTP_POST, h_sl_post);
#endif
#if WITH_VOTRONIC
  reg("/api/votronic", HTTP_GET, h_votronic_get);
  reg("/api/votronic", HTTP_POST, h_votronic_post);
#endif
#if WITH_RS485
  reg("/api/rs485", HTTP_GET, h_rs485_get);
  reg("/api/rs485", HTTP_POST, h_rs485_post);
  reg("/api/rs485/satfw", HTTP_POST, h_rs485_fw_post);
#endif
#if WITH_CAN
  reg("/api/can", HTTP_GET, h_can_get);
  reg("/api/can", HTTP_POST, h_can_post);
#endif
#if WITH_VEHCAN
  reg("/api/vehcan", HTTP_GET, h_vehcan_get);
  reg("/api/vehcan", HTTP_POST, h_vehcan_post);
#endif
#if WITH_LEVEL
  reg("/api/level", HTTP_GET, h_level_get);
  reg("/api/level", HTTP_POST, h_level_post);
#endif
#if WITH_AUDIO
  reg("/api/audio", HTTP_GET, h_audio_get);
  reg("/api/audio", HTTP_POST, h_audio_post);
#endif
  reg("/api/mopeka", HTTP_GET, h_mopeka_get);
  reg("/api/mopeka", HTTP_POST, h_mopeka_post);
  reg("/api/victron", HTTP_GET, h_victron_get);
  reg("/api/victron", HTTP_POST, h_victron_post);
#if WITH_BMS
  reg("/api/bms", HTTP_GET, h_bms_get);
  reg("/api/bms", HTTP_POST, h_bms_post);
#endif
#if WITH_ZB_DIRECT
  reg("/api/zbd", HTTP_GET, h_zbd_get);
  reg("/api/zbd", HTTP_POST, h_zbd_post);
#endif
#if WITH_RULES
  reg("/api/rules", HTTP_GET, h_rules_get);
  reg("/api/rules", HTTP_POST, h_rules_post);
  reg("/api/vswitch", HTTP_POST, h_vsw_post);
#if WITH_NOTIFY
  reg("/api/notify", HTTP_GET, h_notify_get);
  reg("/api/notify", HTTP_POST, h_notify_post);
#endif
  reg("/blockly.js", HTTP_GET, h_blockly);
  reg("/blockly_msg.js", HTTP_GET, h_blockly_msg);
#endif
  reg("/api/cerbo", HTTP_GET, h_cerbo_get);
  reg("/api/cerbo", HTTP_POST, h_cerbo_post);
#if WITH_GXOUT
  reg("/api/gxout", HTTP_GET, h_gxout_get);
  reg("/api/gxout", HTTP_POST, h_gxout_post);
#endif
#if WITH_SATELLITES
  reg("/api/satellites", HTTP_GET, h_sat_get);
  reg("/api/satellites", HTTP_POST, h_sat_post);
  reg("/api/rdisp", HTTP_GET, h_rdisp_get);
  reg("/api/rdisp", HTTP_POST, h_rdisp_post);
#endif
  reg("/api/saver_logo", HTTP_GET, h_logo_get);
  reg("/api/saver_logo", HTTP_POST, h_logo_post);
#if WITH_C6_UPDATE
  reg("/api/c6", HTTP_POST, h_c6_post);
#endif
#if WITH_BTMOD_UPDATE
  reg("/api/btmodupd", HTTP_POST, h_btmodupd_post);
#endif
#if WITH_PANEL_UPDATE
  reg("/api/panelupd", HTTP_POST, h_panelupd_post);
#endif
#if WITH_H2_UPDATE
  reg("/api/h2upd", HTTP_POST, h_h2upd_post);
#endif
  reg("/api/backup", HTTP_GET, h_backup_get);
  reg("/api/backup", HTTP_POST, h_backup_post);
  httpd_register_err_handler(s_srv, HTTPD_404_NOT_FOUND, h_not_found);
}
