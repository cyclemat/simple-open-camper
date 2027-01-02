// Satellit: Weboberflaeche zum Einrichten (WLAN, Sendewege, Bluetooth-Geraete, Firmware)
#include "sat_web.h"
#include "sat_config.h"
#include "rd_client.h"
#include "../updater_link.h"
#include "sat_io.h"
#include "sat_send.h"
#include "../can.h"
#include "../vehcan.h"   // vor sat_page.h (Karte Fahrzeug-CAN nur mit WITH_VEHCAN)
#include "../swiftcan.h"   // vor sat_page.h (Karte Swift/Sterling nur mit WITH_SWIFTCAN)
#include "../cibus.h"      // vor sat_page.h (Karte CI-BUS nur mit WITH_CIBUS)
#include "../dometic_cibus.h"
#include "sat_page.h"
#include "sat_display.h"
#include "sat_oled.h"
#include "sat_sens.h"
#include "sat_shunt.h"
#include "../sat_proto.h"
#include "../truma.h"
#include "../mopeka.h"
#include "../victron.h"
#include "../hymer.h"
#include "../bms.h"
#include "../lin_heat.h"
#include "sat_ir.h"
#include "sat_trumac.h"
#include "../autoterm.h"
#include "../wbus.h"
#include "sat_heat.h"
#include "../i18n/i18n.h"
#include "../devsetup.h"

#include <ArduinoJson.h>
#include <Update.h>
#include "esp_ota_ops.h"
#include "driver/gpio.h"
#include <WebServer.h>
#include <WiFi.h>
#include <new>
#include <functional>

static WebServer s_srv(80);
static uint32_t s_restart_at = 0;

// In Stuecken senden statt als ein grosser Textblock: beim CYD (ohne PSRAM, zerstueckelter Speicher) fand sich fuer
// grosse Antworten (z. B. 36 Kacheln) kein zusammenhaengender Block mehr -> Absturz nach dem Anmelden
static void send_json(const JsonDocument &d, int code = 200) {
  struct Chunks : Print {
    char b[512];
    size_t n = 0;
    size_t write(uint8_t c) override {
      b[n++] = (char)c;
      if (n == sizeof(b)) flush();
      return 1;
    }
    size_t write(const uint8_t *p, size_t k) override {
      for (size_t i = 0; i < k; i++) write(p[i]);
      return k;
    }
    void flush() {
      if (n) s_srv.sendContent(b, n);
      n = 0;
    }
  } w;
  s_srv.setContentLength(measureJson(d));
  s_srv.send(code, "application/json", "");
  serializeJson(d, w);
  w.flush();
}
// Angemeldete Zugriffe: Display entlaedt waehrenddessen seine Kacheln (Zusatzdisplay, wenig RAM)
static std::function<void()> G(std::function<void()> fn) {
  return devsetup::guard([fn] {
    sat_display_web_touch();
    fn();
  });
}
static void send_ok() { s_srv.send(200, "application/json", "{\"ok\":true}"); }
static void send_err(const String &msg) {
  JsonDocument d;
  d["error"] = msg;
  send_json(d, 400);
}
static bool body(JsonDocument &d) {
  if (deserializeJson(d, s_srv.arg("plain"))) {
    send_err("Ungültiges JSON");
    return false;
  }
  return true;
}

static const char *vic_type(VicKind k) { return k == VIC_SOLAR ? "solar" : k == VIC_SHUNT ? "shunt" : k == VIC_DCDC ? "dcdc" : "other"; }

#if WITH_VEHCAN
// ---------------------------------------------------------------- Fahrzeug-CAN (src/vehcan.h): Zustand, Werte, Assistent
static void vc_json(JsonObject o) {
  VehCanCfg c = vehcan_cfg();
  VehCanInfo i = vehcan_info();
  CanConfig cc = can_config();
  o["on"] = c.on;
  o["file"] = c.file;
  o["type"] = c.type;
  o["tx"] = cc.tx;
  o["rx"] = cc.rx;
  o["state"] = i.state;
  o["tname"] = i.type_name;
  o["hint"] = i.hint;
  o["br"] = i.bitrate;
  o["sigs"] = i.sigs;
  o["frames"] = i.frames;
  o["hits"] = i.hits;
  o["quiet"] = i.quiet;
  JsonArray va = o["vals"].to<JsonArray>();
  for (auto &v : vehcan_values()) {
    JsonObject x = va.add<JsonObject>();
    x["k"] = v.key;
    x["n"] = v.name;
    x["u"] = v.unit;
    x["b"] = v.bin;
    x["d"] = v.door;
    x["s"] = v.seen;
    x["on"] = v.on;
    if (!v.bin && v.seen) x["v"] = v.value;
    x["a"] = v.age_s;
  }
  VehCanLearn l = vehcan_learn_state();
  JsonObject lo = o["learn"].to<JsonObject>();
  lo["ph"] = l.phase;
  lo["br"] = l.bitrate;
  lo["ids"] = l.ids;
  lo["fr"] = l.frames;
  lo["noisy"] = l.noisy;
  lo["secs"] = l.secs;
  lo["msg"] = l.msg;
  JsonArray ca = lo["cand"].to<JsonArray>();
  for (auto &k : l.cand) {
    JsonObject x = ca.add<JsonObject>();
    x["id"] = k.id;
    x["ext"] = k.ext;
    x["by"] = k.byte;
    x["bit"] = k.bit;
    x["act"] = k.act;
  }
}

// GET: Herstellerdateien mit Typen (einmal beim Laden der Seite)
static void h_vehcan_get() {
  JsonDocument d;
  d["lic"] = vehcan_license();   // opendbc (MIT) – Lizenztext gehoert zu den eingebetteten Dateien
  JsonArray fa = d["files"].to<JsonArray>();
  for (auto &f : vehcan_files()) {
    JsonObject x = fa.add<JsonObject>();
    x["file"] = f.file;
    x["name"] = f.name;
    JsonArray ta = x["types"].to<JsonArray>();
    for (auto &ty : vehcan_types(f.file)) {
      JsonObject y = ta.add<JsonObject>();
      y["key"] = ty.key;
      y["name"] = ty.name;
      y["br"] = ty.bitrate;
      y["hint"] = ty.hint;
    }
  }
  send_json(d);
}

// POST: {"on","file","type","tx","rx"} | {"learn":"ruhe|aktion|zurueck|suche|stopp","br"} | {"save":{"pt","idx"}}
static void h_vehcan_post() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["learn"].is<const char *>()) {
    std::string e = vehcan_learn(d["learn"].as<const char *>(), d["br"] | 0u);
    if (!e.empty()) return send_err(e.c_str());
    return send_ok();
  }
  if (d["save"].is<JsonObject>()) {
    std::string e = vehcan_learn_save(d["save"]["pt"] | "", d["save"]["idx"] | 0u);
    if (!e.empty()) return send_err(e.c_str());
    return send_ok();
  }
  int tx = d["tx"] | -1, rx = d["rx"] | -1;
  bool on = d["on"] | false;
  bool pins = tx >= 0 || rx >= 0;
  if (pins) {
    if (tx < 0 || rx < 0) return send_err("Bitte RX- und TX-Pin eintragen (oder beide leer).");
    if (tx == rx) return send_err("RX und TX müssen verschiedene Pins sein.");
    if (!GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)tx) || !GPIO_IS_VALID_GPIO((gpio_num_t)rx))
      return send_err("Diesen GPIO gibt es auf diesem Chip nicht (oder er kann nicht senden).");
    for (int p : {tx, rx}) {
      String o = sat_io_pin_owner(p);
      if (!o.isEmpty() && o != "CAN-Bus") return send_err("GPIO " + String(p) + " ist schon belegt: " + o);
    }
  }
  if (on && !pins) return send_err("Erst RX- und TX-Pin des CAN-Transceivers eintragen.");
  VehCanCfg c;
  c.on = on;
  c.file = d["file"] | "";
  c.type = d["type"] | "";
  if (on && (c.file.empty() || c.type.empty())) return send_err("Bitte Hersteller und Fahrzeug wählen.");
  CanConfig cc = can_config();
  if (cc.tx != tx || cc.rx != rx || cc.on != pins || !cc.listen_only || cc.inv_reply) {
    cc.on = pins;   // der CAN-Bus des Satelliten gehoert allein dem Fahrzeug: immer nur mithoeren
    cc.tx = (int8_t)tx;
    cc.rx = (int8_t)rx;
    cc.listen_only = true;
    cc.inv_reply = false;
    cc.bitrate = 500000;
    can_set_config(cc);
  }
  std::string e = vehcan_set_cfg(c);
  if (!e.empty()) return send_err(e.c_str());
  send_ok();
}
#endif

#if WITH_SWIFTCAN
// ---------------------------------------------------------------- Swift/Sterling-CAN (src/swiftcan.h): Werte + Lichter
static void sw_json(JsonObject o) {
  SwiftCfg c = swiftcan_cfg();
  CanConfig cc = can_config();
  o["on"] = c.on;
  o["tx"] = c.tx;
  o["rx"] = cc.rx;
  o["ctx"] = cc.tx;
  o["n"] = swiftcan_count();
  JsonArray va = o["pts"].to<JsonArray>();
  for (auto &p : swiftcan_page_points()) {
    JsonObject x = va.add<JsonObject>();
    x["n"] = p.name;
    x["k"] = (int)p.kind;
    x["u"] = p.unit;
    x["ok"] = p.ok;
    x["on"] = p.on;
    if (p.kind != SP_SWITCH && p.kind != SP_INPUT && p.ok) x["v"] = p.value;
  }
  if (c.on) {   // Rohdaten je Nachricht (Fehlersuche: fehlt ein Wert, sieht man hier, was der Wohnwagen sendet)
    JsonArray ra = o["raw"].to<JsonArray>();
    for (auto &s : swiftcan_raw()) ra.add(s);
  }
}

// POST: {"on","tx" (Lichter schalten erlauben),"rx","ctx" (CAN-Pins)}
static void h_swiftcan_post() {
  JsonDocument d;
  if (!body(d)) return;
  int rx = d["rx"] | -1, ctx = d["ctx"] | -1;
  bool on = d["on"] | false, tx = d["tx"] | false;
  bool pins = ctx >= 0 || rx >= 0;
  if (pins) {
    if (ctx < 0 || rx < 0) return send_err("Bitte RX- und TX-Pin eintragen (oder beide leer).");
    if (ctx == rx) return send_err("RX und TX müssen verschiedene Pins sein.");
    if (!GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)ctx) || !GPIO_IS_VALID_GPIO((gpio_num_t)rx))
      return send_err("Diesen GPIO gibt es auf diesem Chip nicht (oder er kann nicht senden).");
    for (int p : {ctx, rx}) {
      String o = sat_io_pin_owner(p);
      if (!o.isEmpty() && o != "CAN-Bus") return send_err("GPIO " + String(p) + " ist schon belegt: " + o);
    }
  }
  if (on && !pins) return send_err("Erst RX- und TX-Pin des CAN-Transceivers eintragen.");
#if WITH_VEHCAN
  if (on && vehcan_cfg().on) {   // ein CAN-Bus: Fahrzeug-CAN und Swift/Sterling nicht gleichzeitig
    VehCanCfg v = vehcan_cfg();
    v.on = false;
    vehcan_set_cfg(v);
  }
#endif
  CanConfig cc = can_config();
  // Der CAN-Bus des Satelliten gehoert dann Swift/Sterling: 125 kbit/s; nur senden, wenn Lichter schalten erlaubt ist.
  if (cc.rx != rx || cc.tx != ctx || cc.on != (pins && on) || cc.bitrate != 125000 || cc.listen_only != !(on && tx) ||
      cc.inv_reply) {
    cc.on = pins && on;
    cc.rx = (int8_t)rx;
    cc.tx = (int8_t)ctx;
    cc.bitrate = 125000;
    cc.listen_only = !(on && tx);
    cc.inv_reply = false;
    can_set_config(cc);
  }
  SwiftCfg c;
  c.on = on;
  c.tx = tx;
  swiftcan_set_cfg(c);
  send_ok();
}
#endif

// ---------------------------------------------------------------- Zustand
static void h_state() {
  JsonDocument d;
#if WITH_VEHCAN
  vc_json(d["vc"].to<JsonObject>());   // Fahrzeug-CAN
#endif
#if WITH_SWIFTCAN
  sw_json(d["sw"].to<JsonObject>());   // Swift/Sterling-CAN
#endif
  sat_ir_json(d["ir"].to<JsonObject>());   // IR-Sender (MaxxFan …)
#if WITH_SAT_TRUMAC
  sat_trumac_json(d["tc"].to<JsonObject>());   // Truma Trumatic C
#endif
  d["id"] = g_sat.id;
  d["name"] = g_sat.name;
  d["fw"] = SAT_FW_VERSION;
  d["chip"] = sat_io_chip();
  d["uptime"] = millis() / 1000;
  d["heap"] = ESP.getFreeHeap();
  d["display"] = sat_display_present();
  d["oled"] = (bool)SAT_OLED;
  d["upd_slot"] = (uint32_t)updater_slot_size();   // 0 = Aufteilung ohne Updater (Upload ersetzt die Firmware direkt)
  d["upd_ok"] = updater_available();
  // partitions_max.csv (Satelliten ab 0.2.27): nur ein Programmbereich -> kein Update ueber WLAN, nur per USB
  d["ota"] = esp_ota_get_next_update_partition(nullptr) != nullptr;
#if SAT_REMOTE
  d["remote"] = true;   // Zusatzdisplay: Kacheln vom Hauptpanel
  d["rd"] = rd_status();
#endif
  if (sat_display_present()) sat_display_light(d["light"].to<JsonObject>());
  JsonObject w = d["wifi"].to<JsonObject>();
  w["ssid"] = g_sat.wifi_ssid;
  w["connected"] = WiFi.isConnected();
  w["ip"] = WiFi.isConnected() ? WiFi.localIP().toString() : "";
  w["rssi"] = WiFi.isConnected() ? WiFi.RSSI() : 0;
  w["ap"] = (WiFi.getMode() & WIFI_AP) != 0;
  w["ap_ssid"] = WiFi.softAPSSID();
  if (sat_ant_avail()) w["ant"] = g_sat.ant_ext;
  JsonObject m = d["mqtt"].to<JsonObject>();
  m["host"] = g_sat.mqtt_host;
  m["port"] = g_sat.mqtt_port;
  m["user"] = g_sat.mqtt_user;
  m["has_pass"] = !g_sat.mqtt_pass.isEmpty();
  m["base"] = g_sat.base;
  m["connected"] = sat_mqtt_connected();
  m["status"] = sat_mqtt_status();
  m["ha"] = g_sat.ha;
  m["ha_prefix"] = g_sat.ha_prefix;
  JsonObject md = d["modes"].to<JsonObject>();
  md["mqtt"] = (g_sat.modes & SAT_M_MQTT) != 0;
  md["udp"] = (g_sat.modes & SAT_M_UDP) != 0;
  md["ble"] = (g_sat.modes & SAT_M_BLE) != 0;
  md["rs485"] = (g_sat.modes & SAT_M_RS485) != 0;
  JsonObject rs = d["rs485"].to<JsonObject>();
  rs["uart"] = g_sat.rs_uart;
  rs["rx"] = g_sat.rs_rx;
  rs["tx"] = g_sat.rs_tx;
  rs["de"] = g_sat.rs_de;
  rs["baud"] = g_sat.rs_baud;
  rs["uarts"] = sat_rs485_uart_count();
  rs["status"] = sat_rs485_status();
  rs["connected"] = sat_rs485_connected();
  d["udp_target"] = g_sat.udp_target;
  d["udp_sent"] = sat_udp_sent();
  d["adv_count"] = sat_adv_count();
  d["ble_name"] = sat_ble_name_now();
  d["ble_pw"] = g_sat.ble_pw;
  JsonObject b = d["ble"].to<JsonObject>();
  b["truma"] = (g_sat.ble & BLE_P_TRUMA) != 0;
  b["mopeka"] = (g_sat.ble & BLE_P_MOPEKA) != 0;
  b["victron"] = (g_sat.ble & BLE_P_VICTRON) != 0;
#if WITH_BMS && (!defined(SAT_BLE_SENS) || SAT_BLE_SENS)
  b["bms"] = (g_sat.ble & BLE_P_BMS) != 0;
#endif
  if (hymer_enabled()) {
    b["hymer"] = (g_sat.ble & BLE_P_HYMER) != 0;
    JsonObject hy = d["hymer"].to<JsonObject>();
    hy["paired"] = hymer_paired();
    hy["pairing"] = hymer_pairing();
    hy["connected"] = hymer_connected();
    hy["status"] = hymer_status();
    JsonArray hv = hy["values"].to<JsonArray>();
    for (auto &p : hymer_points()) {
      JsonObject o = hv.add<JsonObject>();
      o["id"] = p.id;
      o["name"] = p.name;
      if (p.kind == SP_SWITCH || p.kind == SP_INPUT) o["on"] = p.on;
      else if (!isnan(p.value)) o["value"] = roundf(p.value * 100) / 100;
      o["unit"] = p.unit;
      o["switch"] = p.kind == SP_SWITCH;
      o["onoff"] = p.cls == SC_ONOFF;
    }
  }
  d["cmd_count"] = sat_cmd_count();
  sat_io_state_json(d["io"].to<JsonObject>());

  JsonObject tr = d["truma"].to<JsonObject>();
  tr["interval"] = truma_interval();
  tr["scanning"] = truma_scan_running();
  tr["max"] = TRUMA_MAX_SENSORS;
  JsonArray ts = tr["sensors"].to<JsonArray>();
  for (auto &t : truma_list()) {
    JsonObject o = ts.add<JsonObject>();
    o["mac"] = t.mac;
    o["name"] = t.name;
    o["has"] = t.has_reading;
    o["percent"] = t.percent;
    o["kg"] = t.kg;
    o["battery"] = t.battery;
    o["age"] = t.age_s;
    o["busy"] = t.busy;
    o["status"] = t.status;
  }
  JsonArray tf = tr["found"].to<JsonArray>();
  for (auto &f : truma_scan_results()) {
    JsonObject o = tf.add<JsonObject>();
    o["mac"] = f.mac;
    o["addr_type"] = f.addr_type;
    o["rssi"] = f.rssi;
    o["configured"] = f.configured;
  }

  JsonObject mo = d["mopeka"].to<JsonObject>();
  mo["scanning"] = mopeka_discovery_running();
  mo["max"] = MOPEKA_MAX_SENSORS;
  JsonArray tanks = mo["tanks"].to<JsonArray>();
  for (size_t i = 0; i < mopeka_tank_count(); i++) tanks.add(mopeka_tank(i).name);
  JsonArray ms = mo["sensors"].to<JsonArray>();
  for (auto &x : mopeka_list()) {
    JsonObject o = ms.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["model"] = x.model_text;
    o["tank"] = x.tank;
    o["empty"] = x.empty_mm;
    o["full"] = x.full_mm;
    o["capacity"] = x.capacity;
    o["unit"] = x.unit;
    o["has"] = x.has;
    o["percent"] = x.percent;
    o["mm"] = x.level_mm;
    o["amount"] = x.amount;
    o["battery"] = x.battery;
    o["age"] = x.age_s;
    o["status"] = x.status;
    if (x.app_capable) {   // Rotarex DIMES: Umschalter Rohwert <-> Anzeige wie App
      o["app"] = true;
      o["appscale"] = x.app_scale;
    }
  }
  JsonArray mf = mo["found"].to<JsonArray>();
  for (auto &f : mopeka_found()) {
    JsonObject o = mf.add<JsonObject>();
    o["mac"] = f.mac;
    o["model"] = f.model_text;
    o["rssi"] = f.rssi;
    o["button"] = f.button;
    o["configured"] = f.configured;
  }

  JsonObject vi = d["victron"].to<JsonObject>();
  vi["scanning"] = victron_discovery_running();
  vi["max"] = VICTRON_MAX_DEVICES;
  JsonArray vs = vi["devices"].to<JsonArray>();
  for (auto &v : victron_list()) {
    JsonObject o = vs.add<JsonObject>();
    o["mac"] = v.mac;
    o["name"] = v.name;
    o["vtype"] = vic_type(v.kind);
    o["kind_text"] = victron_kind_text(v.kind);
    o["has"] = v.has;
    o["age"] = v.age_s;
    o["status"] = v.status;
    if (v.has) {
      if (!isnan(v.bat_v)) o["v"] = v.bat_v;
      if (!isnan(v.bat_i)) o["i"] = v.bat_i;
      if (v.kind == VIC_SOLAR && !isnan(v.pv_w)) o["pv"] = v.pv_w;
      if (v.kind == VIC_SHUNT && !isnan(v.soc)) o["soc"] = v.soc;
      if (v.state >= 0) o["state_text"] = victron_state_text(v.state);
    }
  }
  JsonArray vf = vi["found"].to<JsonArray>();
  for (auto &f : victron_found()) {
    JsonObject o = vf.add<JsonObject>();
    o["mac"] = f.mac;
    o["name"] = f.name;
    o["vtype"] = vic_type(victron_kind_of(f.record, f.model));
    if (f.model == VICTRON_MODEL_SOLARSENSE) o["nokey"] = true;   // SolarSense: ohne Schluessel
    o["rssi"] = f.rssi;
    o["configured"] = f.configured;
  }
#if WITH_LIN
  // Heizung am LIN-Bus: Einstellungen und Zustand (die Bedienung laeuft ueber das Panel)
  {
    LinCfg lc = lin_cfg();
    JsonObject l = d["lin"].to<JsonObject>();
    l["cp"] = (bool)WITH_TRUMA_CPPLUS;
    l["alde"] = (bool)WITH_ALDE;
    l["combi"] = (bool)WITH_TRUMA_COMBI;
    l["at"] = (bool)WITH_AUTOTERM;
    l["wb"] = (bool)WITH_WBUS;
    l["wmin"] = lc.wmin;
    if (lc.dev == LIN_WBUS) l["raw"] = wbus_info();
    l["ptx"] = lc.ptx;
    if (lc.dev == LIN_AUTOTERM) l["raw"] = autoterm_raw();
    l["uart_n"] = (int)SOC_UART_HP_NUM;
    l["dev"] = lc.dev;
    l["uart"] = lc.uart;
    l["rx"] = lc.rx;
    l["tx"] = lc.tx;
    l["en"] = lc.en;
    l["model"] = lc.model;
    l["baud"] = lc.baud;
    l["cks"] = lc.cks;
    l["red_uart"] = lc.red_uart;
    l["red_rx"] = lc.red_rx;
    l["cv"] = lc.combi;
    l["status"] = lin_status();
    for (auto &h : sat_heat_list()) {
      if (h.key != TRUMA_HEAT_KEY_CPPLUS && h.key != TRUMA_HEAT_KEY_ALDE && h.key != AUTOTERM_KEY && h.key != WBUS_KEY) continue;
      JsonObject s = l["state"].to<JsonObject>();
      s["src"] = h.source;
      s["con"] = h.connected;
      s["has"] = h.has;
      s["on"] = h.heat_on;
      if (!isnan(h.room_actual)) s["room"] = h.room_actual;
      if (!isnan(h.room_target)) s["tgt"] = h.room_target;
      if (!isnan(h.water_actual)) s["wat_t"] = h.water_actual;
      s["err"] = h.error;
      s["status"] = h.status;
    }
  }
#endif
#if WITH_CIBUS
  // CI-BUS (Kuehlschrank, Klima): eigener Anschluss neben der Heizung – wie im Panel (/api/heat {"cibus":…})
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
#if WITH_BMS && (!defined(SAT_BLE_SENS) || SAT_BLE_SENS)
  // Akku-Modul: wie im Victron-Display (vicdisp/vd_main.cpp) – Akkus, Power Stations, Sensoren, Heizung, Kuehlbox
  JsonObject bm = d["bms"].to<JsonObject>();
  bm["scanning"] = bms_discovery_running();
  bm["max"] = BMS_MAX;
  bm["supersense"] = (bool)BMS_SUPERSENSE_ON;
  bm["ecoflow"] = (bool)BMS_ECOFLOW_ON;
  bm["ef_uid_set"] = bms_ef_uid_set();
  bm["ef_uid_hint"] = bms_ef_uid_hint();
  bm["ef_login_state"] = bms_ef_login_state();
  bm["ef_login_text"] = tr_parts(bms_ef_login_text());
  JsonArray bd = bm["devices"].to<JsonArray>();
  for (auto &x : bms_list()) {
    JsonObject o = bd.add<JsonObject>();
    o["mac"] = x.mac;
    o["name"] = x.name;
    o["model"] = x.model_text;
    o["kind"] = (int)x.model;
    o["connected"] = x.connected;
    o["has"] = x.has;
    o["age"] = x.age_s;
    o["pin"] = x.pin_set;
    o["pin_need"] = x.pin_need;
    o["status"] = tr_parts(x.status);
    o["dev"] = x.dev;
    o["sum"] = tr_parts(bms_value_text(x));
    if (x.can_ac) o["ac"] = x.ac_on;
    if (x.can_dc) o["dc"] = x.dc_on;
    if (x.can_usb) o["usb"] = x.usb_on;
    if (x.dev == BMS_DEV_HEATER) {
      o["hon"] = x.ht_on;
      o["hmode"] = x.ht_mode;
      if (x.ht_level > 0) o["hlv"] = x.ht_level;
      if (x.ht_set > 0) o["hset"] = x.ht_set;
    }
    if (x.dev == BMS_DEV_FRIDGE && x.fr_zones) {
      o["fon"] = x.fr_on;
      o["fset"] = x.fr_set[0];
      if (x.fr_zones > 1) o["fset2"] = x.fr_set[1];
    }
  }
  JsonArray bf = bm["found"].to<JsonArray>();
  for (auto &f : bms_found()) {
    JsonObject o = bf.add<JsonObject>();
    o["mac"] = f.mac;
    o["name"] = f.name;
    o["addr_type"] = f.addr_type;
    o["rssi"] = f.rssi;
    o["model"] = (int)f.model;
    o["service"] = f.service;
    o["product"] = f.product;
    o["cap"] = f.capacity_ah;
    o["cells"] = f.cells;
    o["configured"] = f.configured;
  }
  JsonArray bl = bm["log"].to<JsonArray>();
  for (auto &line : bms_log()) bl.add(line);
#endif
  send_json(d);
}

// ---------------------------------------------------------------- Einstellungen
static void h_config() {
  JsonDocument d;
  if (!body(d)) return;
  bool wifi_changed = false, id_changed = false;
  if (d["name"].is<const char *>()) g_sat.name = String((const char *)d["name"]).substring(0, 32);
  if (d["id"].is<const char *>()) {
    String id = d["id"].as<const char *>();
    id.trim();
    for (size_t i = 0; i < id.length(); i++) {
      char c = id[i];
      if (!isalnum((unsigned char)c) && c != '-' && c != '_') return send_err("Die Kennung darf nur a–z, 0–9, - und _ enthalten");
    }
    if (id.isEmpty()) id = sat_default_id();
    id_changed = id != g_sat.id;
    g_sat.id = id.substring(0, 32);
  }
  JsonObject w = d["wifi"];
  if (!w.isNull()) {
    if (sat_ant_avail() && w["ant"].is<bool>() && (bool)w["ant"] != g_sat.ant_ext) {
      g_sat.ant_ext = w["ant"];
      sat_ant_apply();   // wirkt sofort, gespeichert wird unten
    }
    if (w["ssid"].is<const char *>() && String((const char *)w["ssid"]) != g_sat.wifi_ssid) {
      g_sat.wifi_ssid = (const char *)w["ssid"];
      wifi_changed = true;
    }
    if (w["pass"].is<const char *>() && strlen((const char *)w["pass"]) > 0) {
      g_sat.wifi_pass = (const char *)w["pass"];
      wifi_changed = true;
    }
  }
  JsonObject m = d["mqtt"];
  if (!m.isNull()) {
    if (m["host"].is<const char *>()) { g_sat.mqtt_host = (const char *)m["host"]; g_sat.mqtt_host.trim(); }
    if (m["port"].is<int>()) g_sat.mqtt_port = constrain((int)m["port"], 1, 65535);
    if (m["user"].is<const char *>()) g_sat.mqtt_user = (const char *)m["user"];
    if (m["pass"].is<const char *>() && strlen((const char *)m["pass"]) > 0) g_sat.mqtt_pass = (const char *)m["pass"];
    if (m["clear_pass"] | false) g_sat.mqtt_pass = "";
    if (m["base"].is<const char *>()) { g_sat.base = (const char *)m["base"]; g_sat.base.trim(); }
    if (g_sat.base.isEmpty()) g_sat.base = SAT_DEFAULT_BASE;
    if (m["ha"].is<bool>()) g_sat.ha = m["ha"];
    if (m["ha_prefix"].is<const char *>()) g_sat.ha_prefix = (const char *)m["ha_prefix"];
    if (g_sat.ha_prefix.isEmpty()) g_sat.ha_prefix = "homeassistant";
  }
  JsonObject md = d["modes"];
  if (!md.isNull()) {
    auto set_bit = [&](const char *k, uint8_t b) {
      if (md[k].is<bool>()) g_sat.modes = md[k].as<bool>() ? (g_sat.modes | b) : (g_sat.modes & ~b);
    };
    set_bit("mqtt", SAT_M_MQTT);
    set_bit("udp", SAT_M_UDP);
    set_bit("rs485", SAT_M_RS485);
  }
  JsonObject rs = d["rs485"];
  if (!rs.isNull()) {
    auto pin = [&](const char *k, int8_t old) -> int8_t {
      return rs[k].is<int>() ? (int8_t)constrain(rs[k].as<int>(), -1, 48) : old;
    };
    g_sat.rs_uart = (int8_t)constrain((int)(rs["uart"] | (int)g_sat.rs_uart), 0, sat_rs485_uart_count() - 1);
    g_sat.rs_rx = pin("rx", g_sat.rs_rx);
    g_sat.rs_tx = pin("tx", g_sat.rs_tx);
    g_sat.rs_de = pin("de", g_sat.rs_de);
    uint32_t bd = rs["baud"] | g_sat.rs_baud;
    g_sat.rs_baud = bd >= 1200 && bd <= 1000000 ? bd : 115200;
  }
  if (d["ble_pw"].is<const char *>()) {
    g_sat.ble_pw = (const char *)d["ble_pw"];
    if (g_sat.ble_pw.isEmpty()) g_sat.ble_pw = SAT_DEFAULT_PASSWORD;
  }
  if (d["udp_target"].is<const char *>()) { g_sat.udp_target = (const char *)d["udp_target"]; g_sat.udp_target.trim(); }
  JsonObject b = d["ble"];
  if (!b.isNull()) {
    auto set_bit = [&](const char *k, uint8_t p) {
      if (b[k].is<bool>()) g_sat.ble = b[k].as<bool>() ? (g_sat.ble | p) : (g_sat.ble & ~p);
    };
    set_bit("truma", BLE_P_TRUMA);
    set_bit("mopeka", BLE_P_MOPEKA);
    set_bit("victron", BLE_P_VICTRON);
    if (hymer_enabled()) set_bit("hymer", BLE_P_HYMER);
#if WITH_BMS && (!defined(SAT_BLE_SENS) || SAT_BLE_SENS)
    set_bit("bms", BLE_P_BMS);
#endif
  }
  bool hymer_off = !(g_sat.ble & BLE_P_HYMER);
  sat_config_save();
  if (hymer_off) hymer_disconnect();
  if (wifi_changed || id_changed) {
    // WLAN bzw. Topics aendern sich: sauber neu starten
    s_restart_at = millis() + 1500;
    s_srv.send(200, "application/json", "{\"ok\":true,\"restart\":true}");
    return;
  }
  sat_send_reconfigure();
  send_ok();
}

static void h_wifiscan() {
  int n = WiFi.scanNetworks(false, false);
  JsonDocument d;
  JsonArray a = d["networks"].to<JsonArray>();
  for (int i = 0; i < n && a.size() < 30; i++) {   // Liste kommt nach Signal sortiert: erster Eintrag je Name
    if (WiFi.SSID(i).isEmpty()) continue;
    bool dup = false;
    for (int j = 0; j < i && !dup; j++) dup = WiFi.SSID(j) == WiFi.SSID(i);
    if (dup) continue;
    JsonObject o = a.add<JsonObject>();
    o["ssid"] = WiFi.SSID(i);
    o["rssi"] = WiFi.RSSI(i);
    o["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
  send_json(d);
}

// ---------------------------------------------------------------- Geraete
static void h_truma() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["scan"] | false) truma_scan_start();
  if (!d["add"].isNull()) {
    std::string err = truma_add(d["add"]["mac"] | "", d["add"]["addr_type"] | 0, d["add"]["name"] | "");
    if (!err.empty()) return send_err(err.c_str());
  }
  if (d["remove"].is<const char *>()) truma_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) truma_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (d["measure"].is<const char *>()) truma_measure(d["measure"].as<const char *>());
  if (d["interval"].is<int>()) truma_set_interval(constrain((int)d["interval"], 1, 1440));
  send_ok();
}

static void h_mopeka() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["scan"] | false) mopeka_discovery_start();
  if (!d["add"].isNull()) {
    std::string err = mopeka_add(d["add"]["mac"] | "", d["add"]["name"] | "", d["add"]["tank"] | 0, d["add"]["model"] | -1);
    if (!err.empty()) return send_err(err.c_str());
  }
  if (d["remove"].is<const char *>()) mopeka_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) mopeka_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (!d["tank"].isNull()) {
    std::string err = mopeka_set_tank(d["tank"]["mac"] | "", d["tank"]["tank"] | 0, d["tank"]["empty"] | 38, d["tank"]["full"] | 366,
                                      d["tank"]["capacity"] | 11.0f);
    if (!err.empty()) return send_err(err.c_str());
  }
  if (!d["appscale"].isNull()) {
    std::string err = mopeka_set_appscale(d["appscale"]["mac"] | "", d["appscale"]["on"] | false);
    if (!err.empty()) return send_err(err.c_str());
  }
  send_ok();
}

static void h_victron() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["scan"] | false) victron_discovery_start();
  if (!d["add"].isNull()) {
    std::string err = victron_add(d["add"]["mac"] | "", d["add"]["key"] | "", d["add"]["name"] | "");
    if (!err.empty()) return send_err(err.c_str());
  }
  if (!d["key"].isNull()) {
    std::string err = victron_set_key(d["key"]["mac"] | "", d["key"]["key"] | "");
    if (!err.empty()) return send_err(err.c_str());
  }
  if (d["remove"].is<const char *>()) victron_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) victron_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  send_ok();
}

#if WITH_BMS && (!defined(SAT_BLE_SENS) || SAT_BLE_SENS)
// Akku-Modul (wie vicdisp/vd_main.cpp h_bms): {"scan":true} | {"add":{..}} | {"remove":mac} | {"rename":{mac,name}} |
// {"pin":{mac,pin}} | {"output":{mac,ac,on}} | {"heat":{mac,what,value}} | {"fridge":{mac,what,value}} | {"ef_uid":..} |
// {"ef_login":{email,password}}
static void h_bms() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["scan"] | false) bms_discovery_start();
  if (!d["add"].isNull()) {
    std::string err = bms_add(d["add"]["mac"] | "", d["add"]["addr_type"] | 0, d["add"]["name"] | "",
                              (BmsModel)(int)(d["add"]["model"] | (int)BMS_SUPERB), d["add"]["cap"] | 0,
                              d["add"]["cells"] | 0);
    if (!err.empty()) return send_err(err.c_str());
    std::string pin = d["add"]["pin"] | "";
    if (!pin.empty()) bms_set_pin(d["add"]["mac"] | "", pin);
  }
  if (d["remove"].is<const char *>()) bms_remove(d["remove"].as<const char *>());
  if (!d["rename"].isNull()) bms_rename(d["rename"]["mac"] | "", d["rename"]["name"] | "");
  if (!d["pin"].isNull()) bms_set_pin(d["pin"]["mac"] | "", d["pin"]["pin"] | "");
  if (!d["heat"].isNull() && !bms_heater_cmd(d["heat"]["mac"] | "", d["heat"]["what"] | -1, d["heat"]["value"] | 0))
    return send_err("Das ging nicht");
  if (!d["fridge"].isNull() && !bms_fridge_cmd(d["fridge"]["mac"] | "", d["fridge"]["what"] | -1, d["fridge"]["value"] | 0))
    return send_err("Das ging nicht");
  if (!d["output"].isNull() && !((d["output"]["usb"] | false) ? bms_set_usb(d["output"]["mac"] | "", d["output"]["on"] | false)
                                      : bms_set_output(d["output"]["mac"] | "", d["output"]["ac"] | true, d["output"]["on"] | false)))
    return send_err("Dieses Gerät lässt sich nicht schalten");
  if (d["ef_uid"].is<const char *>()) bms_ef_set_uid(d["ef_uid"].as<const char *>());
  if (!d["ef_login"].isNull()) {
    std::string err = bms_ef_login_start(d["ef_login"]["email"] | "", d["ef_login"]["password"] | "");
    if (!err.empty()) return send_err(err.c_str());
  }
  send_ok();
}
#endif

#if WITH_LIN
// Heizung am LIN-Bus: {"dev":0..3,"uart":1,"rx":..,"tx":..,"en":..,"model":3030,"baud":19200,"cks":0,"red_uart":..,
// "red_rx":..,"cv":0} – speichern und sofort anwenden (lin_heat.cpp prueft Pins und Belegung)
static void h_lin() {
  JsonDocument d;
  if (!body(d)) return;
  LinCfg c = lin_cfg();
  auto pin = [](int v) { return (int8_t)constrain(v, -1, (int)SOC_GPIO_PIN_COUNT - 1); };
  if (d["dev"].is<int>()) c.dev = (uint8_t)constrain((int)d["dev"], 0, LIN_DEV_MAX);
  if (d["uart"].is<int>()) c.uart = (int8_t)constrain((int)d["uart"], 1, (int)SOC_UART_HP_NUM - 1);
  if (d["rx"].is<int>()) c.rx = pin(d["rx"]);
  if (d["tx"].is<int>()) c.tx = pin(d["tx"]);
  if (d["en"].is<int>()) c.en = pin(d["en"]);
  if (d["model"].is<int>()) c.model = (uint16_t)(int)d["model"];
  if (d["baud"].is<int>()) c.baud = (uint32_t)(int)d["baud"];
  if (d["cks"].is<int>()) c.cks = (uint8_t)constrain((int)d["cks"], 0, 2);
  if (d["red_uart"].is<int>()) c.red_uart = (int8_t)constrain((int)d["red_uart"], 1, (int)SOC_UART_HP_NUM - 1);
  if (d["red_rx"].is<int>()) c.red_rx = pin(d["red_rx"]);
  if (d["cv"].is<int>()) c.combi = (uint8_t)constrain((int)d["cv"], 0, 3);
  if (d["ptx"].is<int>()) c.ptx = pin(d["ptx"]);
  if (d["wmin"].is<int>()) c.wmin = (uint8_t)constrain((int)d["wmin"], 10, 255);
  lin_set_cfg(c);
  std::string st = lin_status();
  if (c.dev && !st.empty()) return send_err(st.c_str());
  send_ok();
}
#endif

#if WITH_CIBUS
// CI-BUS: {"dev":2,"uart":1,"rx":5,"tx":6,"en":-1,"ctl":false,"ext":0} bzw. {"scan":true} (Geraet erkennen)
static void h_cibus() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["scan"] | false) {
    std::string e = cibus_scan_start();
    if (!e.empty()) return send_err(e.c_str());
    return send_ok();
  }
  CiCfg c = cibus_cfg();
  auto pin = [](int v) { return (int8_t)constrain(v, -1, (int)SOC_GPIO_PIN_COUNT - 1); };
  if (d["dev"].is<int>()) c.dev = (uint8_t)constrain((int)d["dev"], 0, CI_DEV_MAX);
  if (d["uart"].is<int>()) c.uart = (int8_t)constrain((int)d["uart"], 1, (int)SOC_UART_HP_NUM - 1);
  if (d["rx"].is<int>()) c.rx = pin(d["rx"]);
  if (d["tx"].is<int>()) c.tx = pin(d["tx"]);
  if (d["en"].is<int>()) c.en = pin(d["en"]);
  if (d["ctl"].is<bool>()) c.ctl = d["ctl"].as<bool>();
  if (d["ext"].is<int>()) c.ext = (uint8_t)constrain((int)d["ext"], 0, 31);
  cibus_set_cfg(c);
  std::string st = cibus_status();
  if (c.dev && !st.empty()) return send_err(st.c_str());
  send_ok();
}
#endif

// Hymer Connect: {"pair":true} | {"forget":true} | {"switch":"switch112","on":true}
static void h_hymer() {
  JsonDocument d;
  if (!body(d)) return;
  if (!hymer_enabled()) return send_err("Hymer ist in dieser Firmware nicht eingebaut.");
  if (d["pair"] | false) hymer_pair_start();
  if (d["forget"] | false) hymer_forget();
  if (d["switch"].is<const char *>()) {
    SatPointKind k;
    uint8_t idx;
    if (!sat_point_parse(d["switch"].as<const char *>(), k, idx) || k != SP_SWITCH ||
        !sat_io_switch(idx, d["on"].is<bool>() ? (d["on"].as<bool>() ? 1 : 0) : 2))
      return send_err("Schalten ging nicht – Hymer verbunden?");
  }
  send_ok();
}

// ---------------------------------------------------------------- eigene Anschluesse (GPIO)
// Display (nur Firmware mit Anzeige): Kacheln, Reihenfolge, Namen, Helligkeit
static void h_display_get() {
  try {
    JsonDocument d;
    sat_display_json(d.to<JsonObject>());
    send_json(d);
  } catch (const std::bad_alloc &) {   // nicht neu starten, wenn der Speicher knapp ist
    send_err("Zu wenig Speicher – bitte weniger Kacheln auswählen");
  }
}

static void h_display_set() {
  JsonDocument d;
  if (!body(d)) return;
  if (!sat_display_apply(d.as<JsonObjectConst>())) return send_err("Diese Firmware hat kein Display");
  send_ok();
}

// Kleines OLED (nur Firmware mit SAT_OLED): was angezeigt wird, Drehen, Kontrast
static void h_oled_get() {
  JsonDocument d;
  sat_oled_json(d.to<JsonObject>());
  send_json(d);
}
static void h_oled_set() {
  JsonDocument d;
  if (!body(d)) return;
  if (!sat_oled_apply(d.as<JsonObjectConst>())) return send_err("Diese Firmware hat kein OLED");
  send_ok();
}

// Zusatzsensoren (Karte "Weitere Sensoren"): Einstellungen, Typen, Live-Werte; Aktionen (Tara, voll/leer …)
static void h_sens_get() {
  JsonDocument d;
  sat_sens_json(d.to<JsonObject>());
  send_json(d);
}
static void h_sens_set() {
  JsonDocument d;
  if (!body(d)) return;
  String err = sat_sens_set(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(err);
  send_ok();
}
static void h_sens_act() {
  JsonDocument d;
  if (!body(d)) return;
  String err = sat_sens_action(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(err);
  send_ok();
}

static void h_shunt_get() {
  JsonDocument d;
  sat_shunt_json(d.to<JsonObject>());
  send_json(d);
}
static void h_shunt_set() {
  JsonDocument d;
  if (!body(d)) return;
  String err = sat_shunt_set(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(err);
  send_ok();
}
static void h_shunt_act() {
  JsonDocument d;
  if (!body(d)) return;
  String err = sat_shunt_action(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(err);
  send_ok();
}

static void h_io_get() {
  JsonDocument d;
  sat_io_config_json(d["config"].to<JsonObject>());
  sat_io_pins_json(d["pins"].to<JsonArray>());
  send_json(d);
}

static void h_io_set() {
  JsonDocument d;
  if (!body(d)) return;
  String err = sat_io_set_config(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(err);
  send_ok();
}

static void h_io_action() {
  JsonDocument d;
  if (!body(d)) return;
  String err = sat_io_action(d.as<JsonObjectConst>());
  if (!err.isEmpty()) return send_err(err);
  send_ok();
}

// ---------------------------------------------------------------- Firmware
static bool s_upd_ok = false, s_upd_auth = false;
static void h_update_done() {
  if (!s_upd_auth) return devsetup::deny();
  bool ota = esp_ota_get_next_update_partition(nullptr) != nullptr;
  s_srv.send(200, "application/json",
             s_upd_ok ? "{\"ok\":true,\"restart\":true}"
             : !ota   ? "{\"error\":\"Update nur per USB (Online-Flasher „Nur Firmware“, Einstellungen bleiben)\"}"
                      : "{\"error\":\"Update fehlgeschlagen\"}");
  if (s_upd_ok) s_restart_at = millis() + 1500;
}
static void h_update_data() {
  HTTPUpload &u = s_srv.upload();
  if (u.status == UPLOAD_FILE_START) {
    s_upd_auth = devsetup::upload_allowed();   // Firmware nur angemeldet
    // Mit Updater (partitions_upd.csv) liegt daneben nur der 1-MB-Updater: dort nur ihn erneuern, die Firmware selbst
    // geht ueber den Update-Modus (sonst waere der Updater halb ueberschrieben)
    size_t want = s_srv.hasArg("size") ? (size_t)s_srv.arg("size").toInt() : 0, slot = updater_slot_size();
    bool fits = !slot || (want && want <= slot);
    bool ota = esp_ota_get_next_update_partition(nullptr) != nullptr;   // ohne zweiten Bereich: nur per USB
    s_upd_ok = s_upd_auth && fits && ota && Update.begin(want ? want : UPDATE_SIZE_UNKNOWN);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (s_upd_ok && Update.write(u.buf, u.currentSize) != u.currentSize) s_upd_ok = false;
  } else if (u.status == UPLOAD_FILE_END) {
    s_upd_ok = s_upd_ok && Update.end(true);
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    s_upd_ok = false;
  }
}

// ---------------------------------------------------------------- Start/Ablauf
void sat_web_begin() {
  devsetup::begin(s_srv);   // Anmeldung, Pflicht-Passwort, Captive Portal (auch onNotFound)
  s_srv.on("/", HTTP_GET, [] {
    sat_display_web_touch();
    // Seite in Teilen (nur die Karten, die diese Firmware hat – sat_page.h)
    s_srv.setContentLength(CONTENT_LENGTH_UNKNOWN);
    s_srv.send(200, "text/html; charset=utf-8", "");
    for (const char *part : SAT_PAGE_PARTS) s_srv.sendContent_P(part);
    s_srv.sendContent("");
  });
  s_srv.on("/api/state", HTTP_GET, G(h_state));
  s_srv.on("/api/config", HTTP_POST, G(h_config));
  s_srv.on("/api/wifiscan", HTTP_GET, G(h_wifiscan));
  s_srv.on("/api/truma", HTTP_POST, G(h_truma));
  s_srv.on("/api/mopeka", HTTP_POST, G(h_mopeka));
  s_srv.on("/api/victron", HTTP_POST, G(h_victron));
  s_srv.on("/api/hymer", HTTP_POST, G(h_hymer));
#if WITH_BMS && (!defined(SAT_BLE_SENS) || SAT_BLE_SENS)
  s_srv.on("/api/bms", HTTP_POST, G(h_bms));
#endif
#if WITH_LIN
  s_srv.on("/api/lin", HTTP_POST, G(h_lin));
#endif
#if WITH_CIBUS
  s_srv.on("/api/cibus", HTTP_POST, G(h_cibus));
#endif
  // IR-Sender: {"pin":n,"dev":bits}
  s_srv.on("/api/ir", HTTP_POST, G([] {
             JsonDocument d;
             if (!body(d)) return;
             String e = sat_ir_set(d.as<JsonObjectConst>());
             if (!e.isEmpty()) return send_err(e.c_str());
             send_ok();
           }));
#if WITH_SAT_TRUMAC
  // Truma Trumatic C: Einstellungen bzw. {"op":..} zum Ausprobieren
  s_srv.on("/api/trumac", HTTP_POST, G([] {
             JsonDocument d;
             if (!body(d)) return;
             String e = sat_trumac_set(d.as<JsonObjectConst>());
             if (!e.isEmpty()) return send_err(e.c_str());
             send_ok();
           }));
#endif
#if WITH_VEHCAN
  s_srv.on("/api/vehcan", HTTP_GET, G(h_vehcan_get));
  s_srv.on("/api/vehcan", HTTP_POST, G(h_vehcan_post));
#endif
#if WITH_SWIFTCAN
  s_srv.on("/api/swiftcan", HTTP_POST, G(h_swiftcan_post));
#endif
  s_srv.on("/api/io", HTTP_GET, G(h_io_get));
#if SAT_REMOTE
  // Zusatzdisplay: Kachelliste beim Hauptpanel holen (nur durchreichen, nichts speichern) und Auswahl dort ablegen
  s_srv.on("/api/rd/avail", HTTP_GET, G([] {
             std::string ip = rd_panel_ip();
             if (ip.empty()) return send_err("Hauptpanel noch unbekannt – zuerst am Panel anlernen.");
             // Hauptpanel mit Zugangspasswort: ausweisen mit dem Pruefwert aus dem Satelliten-Passwort
             std::string body;
             int code = rd_http(std::string("/api/rdisp?avail=1&id=") + g_sat.id.c_str(),
                                rd_sign(std::string("avail|") + g_sat.id.c_str()), "", body);
             if (code < 0) return send_err("Hauptpanel nicht erreichbar");
             if (code != 200)
               return send_err(code == 401 ? String("Hauptpanel lehnt ab – Satelliten-Passwort stimmt nicht mit dem Panel überein.")
                                           : "Hauptpanel antwortet nicht (Weboberfläche dort aus?) – Code " + String(code));
             s_srv.send(200, "application/json", body.c_str());
           }));
  s_srv.on("/api/rd/sel", HTTP_POST, G([] {
             JsonDocument d;
             if (!body(d)) return;
             std::string ip = rd_panel_ip();
             if (ip.empty()) return send_err("Hauptpanel noch unbekannt");
             JsonDocument o;
             o["id"] = g_sat.id;
             o["tiles"] = d["tiles"];
             String js;
             serializeJson(o, js);
             std::string ans;
             int code = rd_http("/api/rdisp", rd_sign(std::string("sel|") + js.c_str()), js.c_str(), ans);
             if (code < 0) return send_err("Hauptpanel nicht erreichbar");
             if (code != 200) return send_err("Hauptpanel lehnt ab – Code " + String(code));
             send_ok();
           }));
#endif
  s_srv.on("/api/updater", HTTP_POST, G([] {   // in den kleinen Updater starten (nur mit partitions_upd)
             String err = updater_start(g_sat.wifi_ssid, g_sat.wifi_pass, g_sat.id);
             s_srv.send(400, "application/json", "{\"error\":\"" + err + "\"}");
           }));
  if (SAT_SENS) {
    s_srv.on("/api/sens", HTTP_GET, G(h_sens_get));
    s_srv.on("/api/sens", HTTP_POST, G(h_sens_set));
    s_srv.on("/api/sens/action", HTTP_POST, G(h_sens_act));
  }
  if (SAT_SHUNT) {
    s_srv.on("/api/shunt", HTTP_GET, G(h_shunt_get));
    s_srv.on("/api/shunt", HTTP_POST, G(h_shunt_set));
    s_srv.on("/api/shunt/action", HTTP_POST, G(h_shunt_act));
  }
  if (SAT_OLED) {
    s_srv.on("/api/oled", HTTP_GET, G(h_oled_get));
    s_srv.on("/api/oled", HTTP_POST, G(h_oled_set));
  }
  if (sat_display_present()) {
    s_srv.on("/api/display", HTTP_GET, G(h_display_get));
    s_srv.on("/api/display", HTTP_POST, G(h_display_set));
  }
  s_srv.on("/api/io", HTTP_POST, G(h_io_set));
  s_srv.on("/api/io/action", HTTP_POST, G(h_io_action));
  s_srv.on("/api/reboot", HTTP_POST, G([] {
             send_ok();
             s_restart_at = millis() + 1000;
           }));
  s_srv.on("/api/update", HTTP_POST, h_update_done, h_update_data);
  s_srv.begin();
}

void sat_web_loop() {
  devsetup::loop();
  s_srv.handleClient();
  if (s_restart_at && (int32_t)(millis() - s_restart_at) > 0) ESP.restart();
}
