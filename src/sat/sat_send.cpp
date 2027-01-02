#include "sat_send.h"
#include "sat_config.h"
#include "sat_io.h"
#include "sat_heat.h"
#include "sat_ptx.h"
#include "sat_sens.h"   // Befehl "Flasche gewechselt" an die Gasflaschen-Waage
#include "../sat_proto.h"
#include "../truma.h"
#include "../mopeka.h"
#include "../victron.h"

#include <WiFi.h>
#include <WiFiUdp.h>
#include <NimBLEDevice.h>
#include <map>
#include <set>
#include <vector>
#include "mqtt_client.h"
#include "rd_client.h"
#include "esp_random.h"
#include <ctype.h>
#include <Preferences.h>
#include "esp_ota_ops.h"          // Firmware-Update ueber das Kabel: Start des Kabel-Updaters
#include "esp_partition.h"
#include "esp_system.h"

// ---------------------------------------------------------------- Momentaufnahme aller Geraete
struct Snap {
  SatType type;
  std::string mac, name, model;   // name/model fuer Home Assistant
  std::string sig;                // Werte ohne "age" – aendert sich nur bei neuen Messwerten
  std::string json;               // komplette Nachricht
  uint8_t adv[31];
  size_t adv_len = 0;
  std::string kind;               // Victron: "solar", "shunt", "dcdc"; Mopeka: Einheit
  SatPoint pt;                    // eigene Anschluesse (SAT_T_SENSOR/SAT_T_SWITCH)
};

static const char *type_name(SatType t) {
  switch (t) {
    case SAT_T_TRUMA: return "truma";
    case SAT_T_MOPEKA: return "mopeka";
    case SAT_T_SENSOR: return "sensor";
    case SAT_T_SWITCH: return "switch";
    case SAT_T_BMS: return "bms";
    case SAT_T_HEAT: return "heat";
    default: return "victron";
  }
}
static std::string dev_key(const Snap &s) { return std::string(type_name(s.type)) + "/" + s.mac; }

// Alle Quellen, deren Werte der Satellit weitergibt: steigt bei neuen Werten
static uint32_t values_version() {
  uint32_t v = truma_version() * 7 + mopeka_version() * 13 + victron_version() * 31 + sat_io_version() * 61;
#if WITH_BMS
  v += bms_version() * 97;
#endif
  return v + sat_heat_version() * 89;
}

template <class T>
static void fill(Snap &s, const T &info) {
  JsonDocument d;
  sat_to_json(d.to<JsonObject>(), info);
  serializeJson(d, s.json);
  d.remove("age");
  serializeJson(d, s.sig);
  s.adv_len = sat_adv_encode(s.adv, sizeof(s.adv), info);
}

// Akkus und Heizungen: keine Kurzform fuer Bluetooth-Werbepakete (zu viele Werte) – nur MQTT, UDP und RS485
template <class T>
static void fill_long(Snap &s, const T &info) {
  JsonDocument d;
  sat_to_json(d.to<JsonObject>(), info);
  serializeJson(d, s.json);
  d.remove("age");
  serializeJson(d, s.sig);
  s.adv_len = 0;
}

static std::vector<Snap> collect() {
  std::vector<Snap> out;
  for (auto &t : truma_list()) {
    Snap s;
    s.type = SAT_T_TRUMA;
    s.mac = t.mac;
    s.name = t.name;
    s.model = "LevelControl";
    fill(s, t);
    out.push_back(std::move(s));
  }
  for (auto &m : mopeka_list()) {
    Snap s;
    s.type = SAT_T_MOPEKA;
    s.mac = m.mac;
    s.name = m.name;
    s.model = m.model_text;
    s.kind = m.unit;
    fill(s, m);
    out.push_back(std::move(s));
  }
  for (auto &v : victron_list()) {
    Snap s;
    s.type = SAT_T_VICTRON;
    s.mac = v.mac;
    s.name = v.name;
    s.model = victron_is_solarsense(v) ? "SolarSense 750" : victron_kind_text(v.kind);
    s.kind = v.kind == VIC_SOLAR ? "solar" : v.kind == VIC_SHUNT ? "shunt" : v.kind == VIC_DCDC ? "dcdc" : "";
    fill(s, v);
    out.push_back(std::move(s));
  }
#if WITH_BMS
  // Akku-Modul: Akkus, Power Stations, Renogy-Geraete, Dieselheizung, Kuehlbox, Klima- und Tanksensoren
  for (auto &b : bms_list()) {
    Snap s;
    s.type = SAT_T_BMS;
    s.mac = b.mac;
    s.name = b.name;
    s.model = b.model_text;
    s.kind = b.dev == BMS_DEV_BATTERY || b.dev == BMS_DEV_SHUNT || b.dev == BMS_DEV_PSTATION ? "bat" : "";
    fill_long(s, b);
    out.push_back(std::move(s));
  }
#endif
  // Heizungen (Truma CP Plus/Combi, iNet X, iNet Box, Alde) – Art = Schluessel ohne "trumaheat:"
  for (auto &h : sat_heat_list()) {
    Snap s;
    s.type = SAT_T_HEAT;
    s.mac = h.key.substr(strlen(TRUMA_HEAT_PREFIX));
    s.name = h.source;
    s.model = h.source;
    s.kind = "heat";
    fill_long(s, h);
    out.push_back(std::move(s));
  }
  for (auto &p : sat_io_points()) {
    Snap s;
    s.type = p.kind == SP_SWITCH ? SAT_T_SWITCH : SAT_T_SENSOR;
    s.mac = p.id;
    s.name = p.name;
    // Name, Einheit und Klasse: aendert sich etwas davon, meldet der Satellit die Entitaet in HA neu
    s.model = std::string(sat_kind_name(p.kind)) + "|" + p.unit + "|" + std::to_string(p.cls) + "|" + std::to_string(p.lt);
    s.kind = sat_kind_name(p.kind);
    s.pt = p;
    fill(s, p);
    out.push_back(std::move(s));
  }
  return out;
}

// ---------------------------------------------------------------- MQTT
static esp_mqtt_client_handle_t s_mqtt = nullptr;
static volatile bool s_mqtt_conn = false;
static volatile bool s_mqtt_fresh = false;     // gerade verbunden: alles neu senden
static String s_mqtt_status = "aus";
static std::string s_m_host, s_m_user, s_m_pass, s_m_id, s_m_lwt;
static std::map<std::string, std::string> s_pub_sig;           // Topic -> zuletzt gesendete Werte
static std::map<std::string, uint32_t> s_pub_ms;
static std::map<std::string, std::vector<std::string>> s_ha;   // Geraet -> Discovery-Topics
static bool s_ha_sat = false;

static void publish(const std::string &topic, const std::string &payload, bool retain = true) {
  if (s_mqtt && s_mqtt_conn) esp_mqtt_client_enqueue(s_mqtt, topic.c_str(), payload.data(), payload.size(), 1, retain, true);
}

// Fuer das Zusatzdisplay (rd_client.cpp): ohne Speichern beim Broker (retain = false); sat_mqtt_connected weiter unten
bool sat_mqtt_connected();
bool sat_mqtt_sub(const std::string &topic, bool on) {   // Zusatzdisplay: einzelne Kacheln abonnieren
  if (!sat_mqtt_connected()) return false;
  return (on ? esp_mqtt_client_subscribe(s_mqtt, topic.c_str(), 0) : esp_mqtt_client_unsubscribe(s_mqtt, topic.c_str())) >= 0;
}
bool sat_mqtt_publish(const std::string &topic, const std::string &payload) {
  if (!sat_mqtt_connected()) return false;
  publish(topic, payload, false);
  return true;
}

// Uhrzeit und Zeitzone vom Hauptpanel {"tm":<Unix-Zeit>,"tz":"<POSIX-TZ>"}: Satelliten haben sonst keine Uhr
// (Verbrauch heute des Durchflusszaehlers, Uhr am Display). Kommt per UDP, MQTT (<base>/time) und RS485.
static void time_from_panel(JsonObjectConst d) {
  static std::string s_tz;
  const char *tz = d["tz"] | "";
  if (*tz && strlen(tz) < 64 && s_tz != tz) {
    s_tz = tz;
    setenv("TZ", tz, 1);
    tzset();
  }
  uint32_t tm = d["tm"] | 0u;
  if (tm < 1700000000u) return;
  time_t cur = time(nullptr);
  if (cur < 1700000000 || llabs((long long)cur - (long long)tm) > 2) {
    timeval tv = {(time_t)tm, 0};
    settimeofday(&tv, nullptr);
    sat_sens_rtc_store();   // Uhrenmodul am Satelliten (falls eingerichtet) mitstellen
    if (cur < 1700000000) log_i("Uhrzeit vom Panel uebernommen");
  }
}

// Geraete-Befehl {"dev":"bms"|"heat","id":..,"op":..} (sat_proto.h, "Geraete-Befehle") – true = ausgefuehrt
static bool dev_cmd(JsonObjectConst d) {
  std::string dev = d["dev"] | "", op = d["op"] | "", id = d["id"] | "";
  bool ok = false;
  if (dev == "sys" && op == "time") {   // Uhrzeit vom Panel (RS485, MQTT-Befehl)
    time_from_panel(d);
    return true;
  }
#if WITH_BMS
  if (dev == "bms") {
    if (op == "out") ok = (d["usb"] | false) ? bms_set_usb(id, d["on"] | false) : bms_set_output(id, d["ac"] | true, d["on"] | false);
    else if (op == "heater") ok = bms_heater_cmd(id, d["w"] | -1, d["v"] | 0);
    else if (op == "fridge") ok = bms_fridge_cmd(id, d["w"] | -1, d["v"] | 0);
    else if (op == "aqua") ok = bms_water_cmd(id, d["how"] | "", d["v"] | 0.0f);
  }
#endif
  if (dev == "heat") ok = sat_heat_cmd(d);
  if (dev == "sens" && op == "set") {   // Zahl/Auswahl einstellen (Kuehlstufe, Betriebsart am CI-BUS)
    SatPointKind k;
    uint8_t idx;
    std::string w = d["w"] | "v", v = d["v"] | "", e;
    if (sat_point_parse(id, k, idx) && sat_ptx_is_idx(idx) && w.size() == 1) {
      ok = sat_ptx_cmd(k, idx, w[0], v, &e);
      if (!ok) log_w("Einstellen %s: %s", id.c_str(), e.c_str());
    }
  }
#if SAT_SENS
  if (dev == "sens" && op == "bottle") {   // Gasflaschen-Waage: Flaschengroesse / Flasche gewechselt
    SatPointKind k;
    uint8_t idx;
    if (sat_point_parse(id, k, idx) && k == SP_ANALOG) {
      String e = sat_sens_bottle(sat_sens_slot_of(idx), d["cap"] | 0.0f, d["tare"] | -1.0f, d["full"] | false);
      ok = e.isEmpty();
      if (!ok) log_w("Flasche: %s", e.c_str());
    }
  }
  if (dev == "sens" && op == "water") {   // Durchflusszaehler/Wassertank: voll, nachgefuellt, Inhalt, Groesse …
    SatPointKind k;
    uint8_t idx;
    if (sat_point_parse(id, k, idx) && (k == SP_TANK || k == SP_ANALOG)) {
      int slot = k == SP_TANK ? sat_sens_tank_slot_of(idx) : sat_sens_slot_of(idx);
      String e = sat_sens_water(slot, d["how"] | "", d["l"] | 0.0f);
      ok = e.isEmpty();
      if (!ok) log_w("Wassertank: %s", e.c_str());
    }
  }
#endif
  log_i("Geraete-Befehl %s/%s %s: %s", dev.c_str(), id.c_str(), op.c_str(), ok ? "ausgefuehrt" : "abgelehnt");
  return ok;
}

static void handle_cmd_obj(JsonObjectConst d) {
  if (d["dev"].is<const char *>()) dev_cmd(d);
  if (d["measure"].is<const char *>()) truma_measure(d["measure"].as<const char *>());
  // {"switch":"switch1","on":true}  (ohne "on": umschalten); Dimmer: {"switch":"switch1","bri":40} (0 = aus)
  // Farblicht: {"switch":"switch1","hs":[30,80]} bzw. {"switch":"switch1","ct":250}, auch zusammen mit "bri"
  if (d["switch"].is<const char *>()) {
    SatPointKind k;
    uint8_t idx;
    if (sat_point_parse(d["switch"].as<const char *>(), k, idx) && k == SP_SWITCH) {
      bool color = false;
      if (d["hs"].is<JsonArrayConst>()) color = sat_io_light(idx, d["hs"][0] | -1, d["hs"][1] | -1, -1);
      else if (d["ct"].is<int>()) color = sat_io_light(idx, -1, -1, d["ct"].as<int>());
      if (d["bri"].is<int>() || d["on"].is<bool>() || !color) {
        uint8_t val = d["bri"].is<int>() ? SAT_VAL_BRI0 + constrain(d["bri"].as<int>(), 0, 100)
                                         : d["on"].is<bool>() ? (d["on"].as<bool>() ? 1 : 0) : 2;
        sat_io_switch(idx, val);
      }
    }
  }
  if (d["reboot"] | false) ESP.restart();
}

static void handle_cmd(const char *data, int len) {
  JsonDocument d;
  if (deserializeJson(d, data, len)) return;
  handle_cmd_obj(d.as<JsonObjectConst>());
}

// <base>/<id>/switch/<punkt>/set  "ON" / "OFF" / "TOGGLE" (auch 1/0, true/false)
// Dimmer/Farblicht (Home Assistant): .../bri/set "40" (0..100), .../hs/set "30,80", .../ct/set "250" (Mired)
static void handle_set(const std::string &topic, const char *data, int len) {
  std::string pre = sat_topic("switch/").c_str();
  if (topic.compare(0, pre.size(), pre) != 0 || topic.size() < pre.size() + 5) return;
  std::string rest = topic.substr(pre.size(), topic.size() - pre.size() - 4);   // ohne "/set"
  std::string what;
  size_t sl = rest.find('/');
  if (sl != std::string::npos) {
    what = rest.substr(sl + 1);
    rest.resize(sl);
  }
  SatPointKind k;
  uint8_t idx;
  if (!sat_point_parse(rest, k, idx) || k != SP_SWITCH) return;
  std::string v(data, len);
  if (what == "bri") {
    sat_io_switch(idx, SAT_VAL_BRI0 + constrain(atoi(v.c_str()), 0, 100));
    return;
  }
  if (what == "hs") {
    float h = -1, s = -1;
    if (sscanf(v.c_str(), "%f,%f", &h, &s) == 2) sat_io_light(idx, (int)lroundf(h), (int)lroundf(s), -1);
    return;
  }
  if (what == "ct") {
    sat_io_light(idx, -1, -1, atoi(v.c_str()));
    return;
  }
  if (!what.empty()) return;
  for (auto &c : v) c = toupper((unsigned char)c);
  uint8_t val = (v == "ON" || v == "1" || v == "TRUE") ? 1 : (v == "OFF" || v == "0" || v == "FALSE") ? 0 : 2;
  sat_io_switch(idx, val);
}

static void mqtt_event(void *, esp_event_base_t, int32_t id, void *data) {
  auto *ev = (esp_mqtt_event_handle_t)data;
  switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
      s_mqtt_conn = true;
      s_mqtt_fresh = true;
      s_mqtt_status = "verbunden";
      esp_mqtt_client_subscribe(s_mqtt, sat_topic("cmd").c_str(), 0);
      esp_mqtt_client_subscribe(s_mqtt, sat_topic("switch/+/set").c_str(), 0);
      esp_mqtt_client_subscribe(s_mqtt, sat_topic("switch/+/+/set").c_str(), 0);   // Helligkeit/Farbe (Home Assistant)
      esp_mqtt_client_subscribe(s_mqtt, (std::string(g_sat.base.c_str()) + "/time").c_str(), 0);   // Uhrzeit vom Panel
#if SAT_REMOTE
      esp_mqtt_client_subscribe(s_mqtt, sat_topic("rd/tile").c_str(), 0);    // Kacheln vom Hauptpanel (alt)
      esp_mqtt_client_subscribe(s_mqtt, sat_topic("rd/keys/#").c_str(), 0);  // eigene Kachelliste (gespeichert, in Teilen)
      rd_mqtt_reconnected();   // Kachel-Abos neu anlegen (rd_loop)
#endif
      break;
    case MQTT_EVENT_DISCONNECTED:
      s_mqtt_conn = false;
      s_mqtt_status = "getrennt, verbinde neu …";
      break;
    case MQTT_EVENT_ERROR:
      if (ev->error_handle && ev->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED)
        s_mqtt_status = "Zugang abgelehnt – Benutzer/Passwort prüfen";
      else if (ev->error_handle && ev->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT)
        s_mqtt_status = "Broker nicht erreichbar";
      break;
    case MQTT_EVENT_DATA:
      if (ev->current_data_offset == 0 && ev->data_len == ev->total_data_len && ev->data_len < 2048) {
        std::string topic(ev->topic, ev->topic_len);
        if (topic == std::string(g_sat.base.c_str()) + "/time") {   // Uhrzeit vom Panel (alle Satelliten)
          JsonDocument td;
          if (!deserializeJson(td, ev->data, ev->data_len)) time_from_panel(td.as<JsonObjectConst>());
#if SAT_REMOTE
          rd_mqtt_in("time", ev->data, ev->data_len);
#endif
          break;
        }
#if SAT_REMOTE
        std::string rdp = sat_topic("rd/").c_str(), base = g_sat.base.c_str();
        if (topic.compare(0, rdp.size(), rdp) == 0) {
          rd_mqtt_in(topic.substr(rdp.size()), ev->data, ev->data_len);
          break;
        }
        if (topic.compare(0, base.size() + 7, base + "/tiles/") == 0) {   // abonnierte Kachel
          rd_mqtt_in("tile", ev->data, ev->data_len);
          break;
        }
#endif
        if (ev->data_len >= 512) break;
        if (topic.size() > 4 && topic.compare(topic.size() - 4, 4, "/set") == 0) handle_set(topic, ev->data, ev->data_len);
        else handle_cmd(ev->data, ev->data_len);
      }
      break;
    default:
      break;
  }
}

static void mqtt_stop() {
  if (!s_mqtt) return;
  // Sauber abmelden: sonst bleibt die gespeicherte "online"-Meldung auf dem Broker stehen und das Panel schickt
  // weiter Befehle per MQTT, obwohl hier niemand mehr zuhoert
  if (s_mqtt_conn) {
    esp_mqtt_client_publish(s_mqtt, sat_topic("online").c_str(), "offline", 0, 1, 1);
    delay(200);
  }
  esp_mqtt_client_stop(s_mqtt);
  esp_mqtt_client_destroy(s_mqtt);
  s_mqtt = nullptr;
  s_mqtt_conn = false;
}

static void mqtt_start() {
  mqtt_stop();
  s_pub_sig.clear();
  s_pub_ms.clear();
  s_ha.clear();
  s_ha_sat = false;
  if (!(g_sat.modes & SAT_M_MQTT)) {
    s_mqtt_status = "aus";
    return;
  }
  if (g_sat.mqtt_host.isEmpty()) {
    s_mqtt_status = "kein Broker eingetragen";
    return;
  }
  s_m_host = g_sat.mqtt_host.c_str();
  s_m_user = g_sat.mqtt_user.c_str();
  s_m_pass = g_sat.mqtt_pass.c_str();
  s_m_id = std::string("panelsat-") + g_sat.id.c_str();
  s_m_lwt = sat_topic("online").c_str();
  esp_mqtt_client_config_t cfg;
  memset(&cfg, 0, sizeof(cfg));
  cfg.broker.address.hostname = s_m_host.c_str();
  cfg.broker.address.port = g_sat.mqtt_port;
  cfg.broker.address.transport = MQTT_TRANSPORT_OVER_TCP;
  cfg.credentials.client_id = s_m_id.c_str();
  if (!s_m_user.empty()) cfg.credentials.username = s_m_user.c_str();
  if (!s_m_pass.empty()) cfg.credentials.authentication.password = s_m_pass.c_str();
  cfg.session.last_will.topic = s_m_lwt.c_str();
  cfg.session.last_will.msg = "offline";
  cfg.session.last_will.qos = 1;
  cfg.session.last_will.retain = 1;
  cfg.session.keepalive = 30;
  cfg.network.reconnect_timeout_ms = 5000;
  cfg.buffer.size = 2048;
  cfg.buffer.out_size = 2048;
  cfg.task.stack_size = 6144;
  s_mqtt = esp_mqtt_client_init(&cfg);
  if (!s_mqtt) {
    s_mqtt_status = "MQTT-Client konnte nicht starten";
    return;
  }
  esp_mqtt_client_register_event(s_mqtt, MQTT_EVENT_ANY, mqtt_event, nullptr);
  esp_mqtt_client_start(s_mqtt);
  s_mqtt_status = "verbinde …";
}

bool sat_mqtt_connected() { return s_mqtt_conn; }
String sat_mqtt_status() { return s_mqtt_status; }

// ---------------------------------------------------------------- Home-Assistant-Discovery
struct HaField {
  const char *key, *name, *unit, *dev_class, *state_class;
};
static const HaField HA_TRUMA[] = {
    {"percent", "Füllstand", "%", nullptr, "measurement"},
    {"kg", "Gas", "kg", "weight", "measurement"},
    {"battery", "Batterie", "%", "battery", "measurement"},
    {"temp", "Temperatur", "°C", "temperature", "measurement"},
};
static const HaField HA_MOPEKA_KG[] = {
    {"percent", "Füllstand", "%", nullptr, "measurement"},
    {"amount", "Inhalt", "kg", "weight", "measurement"},
    {"battery", "Batterie", "%", "battery", "measurement"},
    {"temp", "Temperatur", "°C", "temperature", "measurement"},
};
static const HaField HA_MOPEKA_L[] = {
    {"percent", "Füllstand", "%", nullptr, "measurement"},
    {"amount", "Inhalt", "L", "volume_storage", "measurement"},
    {"battery", "Batterie", "%", "battery", "measurement"},
    {"temp", "Temperatur", "°C", "temperature", "measurement"},
};
static const HaField HA_SOLAR[] = {
    {"pv", "PV-Leistung", "W", "power", "measurement"},
    {"v", "Batteriespannung", "V", "voltage", "measurement"},
    {"i", "Ladestrom", "A", "current", "measurement"},
    {"yield", "Ertrag heute", "kWh", "energy", "total_increasing"},
};
static const HaField HA_SHUNT[] = {
    {"soc", "Ladestand", "%", "battery", "measurement"},
    {"v", "Spannung", "V", "voltage", "measurement"},
    {"i", "Strom", "A", "current", "measurement"},
    {"consumed", "Verbraucht", "Ah", nullptr, "measurement"},
    {"remaining", "Restlaufzeit", "min", "duration", "measurement"},
};
static const HaField HA_BAT[] = {
    {"soc", "Ladestand", "%", "battery", "measurement"},
    {"v", "Spannung", "V", "voltage", "measurement"},
    {"a", "Strom", "A", "current", "measurement"},
    {"t", "Temperatur", "°C", "temperature", "measurement"},
};
static const HaField HA_HEAT[] = {
    {"room", "Raumtemperatur", "°C", "temperature", "measurement"},
    {"tgt", "Solltemperatur", "°C", "temperature", nullptr},
    {"wat_t", "Wassertemperatur", "°C", "temperature", "measurement"},
};
static const HaField HA_DCDC[] = {
    {"v", "Ausgang Spannung", "V", "voltage", "measurement"},
    {"i", "Ausgang Strom", "A", "current", "measurement"},
    {"in_v", "Eingang Spannung", "V", "voltage", "measurement"},
};

static std::string nocolon(const std::string &mac) {
  std::string r;
  for (char c : mac)
    if (c != ':') r += c;
  return r;
}

static void ha_clear(const std::string &key) {
  auto it = s_ha.find(key);
  if (it == s_ha.end()) return;
  for (auto &t : it->second) publish(t, "");
  s_ha.erase(it);
}

static void ha_sensor(std::vector<std::string> &topics, const std::string &obj, const std::string &state_topic,
                      const HaField &f, JsonObjectConst dev, bool diag = false) {
  std::string id = g_sat.id.c_str();
  std::string topic = std::string(g_sat.ha_prefix.c_str()) + "/sensor/" + id + "/" + obj + "_" + f.key + "/config";
  JsonDocument d;
  d["name"] = f.name;
  d["uniq_id"] = id + "_" + obj + "_" + f.key;
  d["stat_t"] = state_topic;
  d["val_tpl"] = std::string("{{ value_json.") + f.key + " if value_json." + f.key + " is defined else None }}";
  if (f.unit) d["unit_of_meas"] = f.unit;
  if (f.dev_class) d["dev_cla"] = f.dev_class;
  if (f.state_class) d["stat_cla"] = f.state_class;
  if (diag) d["ent_cat"] = "diagnostic";
  d["avty_t"] = sat_topic("online").c_str();
  d["dev"] = dev;
  std::string s;
  serializeJson(d, s);
  publish(topic, s);
  topics.push_back(topic);
}

static void ha_sat_device() {
  std::vector<std::string> topics;
  JsonDocument dev;
  dev["ids"].add(g_sat.id.c_str());
  dev["name"] = g_sat.name.c_str();
  dev["mf"] = "Simple Open Camper";
  dev["mdl"] = "Satellit";
  dev["sw"] = SAT_FW_VERSION;
  HaField rssi = {"rssi", "WLAN-Signal", "dBm", "signal_strength", "measurement"};
  ha_sensor(topics, "sat", sat_topic("info").c_str(), rssi, dev.as<JsonObjectConst>(), true);
  s_ha["sat"] = topics;
  s_ha_sat = true;
}

static void ha_device(const Snap &s) {
  std::string key = dev_key(s);
  ha_clear(key);
  const HaField *f = nullptr;
  size_t n = 0;
  const char *mf = "Victron";
  if (s.type == SAT_T_TRUMA) { f = HA_TRUMA; n = 4; mf = "Truma"; }
  else if (s.type == SAT_T_MOPEKA) { f = s.kind == "kg" ? HA_MOPEKA_KG : HA_MOPEKA_L; n = 4; mf = "Mopeka"; }
  else if (s.type == SAT_T_BMS) {   // nur Grundwerte; Bedienen und alle Werte ueber das Panel
    if (s.kind == "bat") { f = HA_BAT; n = 4; }
    mf = "Akku";
  } else if (s.type == SAT_T_HEAT) { f = HA_HEAT; n = 3; mf = "Truma"; }
  else if (s.kind == "solar") { f = HA_SOLAR; n = 4; }
  else if (s.kind == "shunt") { f = HA_SHUNT; n = 5; }
  else if (s.kind == "dcdc") { f = HA_DCDC; n = 3; }
  if (!f) {   // Victron-Geraeteart noch unbekannt – spaeter erneut; Akku-Modul ohne Grundwerte: nie
    if (s.type == SAT_T_BMS) s_ha[key] = {};
    return;
  }
  std::string obj = nocolon(s.mac);
  JsonDocument dev;
  dev["ids"].add(std::string(g_sat.id.c_str()) + "_" + obj);
  dev["name"] = s.name;
  dev["mf"] = mf;
  dev["mdl"] = s.model;
  dev["via_device"] = g_sat.id.c_str();
  std::vector<std::string> topics;
  std::string st = sat_topic(key.c_str()).c_str();
  for (size_t i = 0; i < n; i++) ha_sensor(topics, obj, st, f[i], dev.as<JsonObjectConst>());
  s_ha[key] = topics;
}

// Eigene Anschluesse: Entitaeten direkt am Satelliten-Geraet in Home Assistant
static void ha_point(const Snap &s) {
  std::string key = dev_key(s);
  ha_clear(key);
  const SatPoint &p = s.pt;
  std::string id = g_sat.id.c_str();
  bool light = p.kind == SP_SWITCH && p.bri >= 0;   // Dimmer und Farblicht: in HA als Licht mit Helligkeit
  const char *comp = light ? "light" : p.kind == SP_SWITCH ? "switch" : p.kind == SP_INPUT ? "binary_sensor" : "sensor";
  std::string topic = std::string(g_sat.ha_prefix.c_str()) + "/" + comp + "/" + id + "/" + p.id + "/config";
  if (p.kind == SP_SWITCH) {
    // Art gewechselt (Schalter <-> Dimmer/Licht, auch aus aelteren Versionen): den anderen Eintrag in HA loeschen,
    // sonst bleibt er als zweite Entitaet stehen (leere Konfiguration = entfernen)
    publish(std::string(g_sat.ha_prefix.c_str()) + "/" + (light ? "switch" : "light") + "/" + id + "/" + p.id + "/config", "");
  }
  std::string st = sat_topic(key.c_str()).c_str();
  JsonDocument d;
  d["name"] = p.name;
  d["uniq_id"] = id + "_" + p.id + (light ? "_light" : "");
  d["stat_t"] = st;
  d["avty_t"] = sat_topic("online").c_str();
  if (light) {
    d["stat_val_tpl"] = "{{ 'ON' if value_json.on else 'OFF' }}";
    d["cmd_t"] = st + "/set";
    d["bri_cmd_t"] = st + "/bri/set";
    d["bri_scl"] = 100;
    d["bri_stat_t"] = st;
    d["bri_val_tpl"] = "{{ value_json.bri }}";
    if (p.lt == SAT_LT_CCT) {
      d["clr_temp_cmd_t"] = st + "/ct/set";
      d["clr_temp_stat_t"] = st;
      d["clr_temp_val_tpl"] = "{{ value_json.ct }}";
      d["min_mirs"] = SAT_CT_MIN;
      d["max_mirs"] = SAT_CT_MAX;
    } else if (p.lt >= SAT_LT_RGB) {
      d["hs_cmd_t"] = st + "/hs/set";
      d["hs_stat_t"] = st;
      d["hs_val_tpl"] = "{{ value_json.hue }},{{ value_json.sat }}";
    }
  } else if (p.kind == SP_SWITCH || p.kind == SP_INPUT) {
    d["val_tpl"] = "{{ 'ON' if value_json.on else 'OFF' }}";
    if (p.kind == SP_SWITCH) d["cmd_t"] = st + "/set";
  } else {
    d["val_tpl"] = "{{ value_json.value if value_json.value is defined else None }}";
    if (!p.unit.empty()) d["unit_of_meas"] = p.unit;
    d["stat_cla"] = "measurement";
    const char *dc = p.cls == SC_TEMP ? "temperature" : p.cls == SC_HUMIDITY ? "humidity" : p.cls == SC_VOLTAGE ? "voltage"
                   : p.cls == SC_PRESSURE ? (p.unit == "hPa" ? "atmospheric_pressure" : "pressure") : p.cls == SC_CURRENT ? "current"
                   : p.cls == SC_POWER ? "power" : p.cls == SC_CO2 ? "carbon_dioxide" : p.cls == SC_WEIGHT ? "weight"
                   : p.cls == SC_FLOW ? "volume_flow_rate" : p.cls == SC_VOLUME ? "water" : nullptr;
    if (dc) d["dev_cla"] = dc;
    if (p.cls == SC_VOLUME) d["stat_cla"] = "total_increasing";   // Verbrauchszaehler
    if (p.kind == SP_TANK) d["ic"] = "mdi:water-percent";
    if (p.kind == SP_TILT) d["ic"] = "mdi:angle-acute";
  }
  JsonObject dev = d["dev"].to<JsonObject>();
  dev["ids"].add(id);
  dev["name"] = g_sat.name.c_str();
  std::string out;
  serializeJson(d, out);
  publish(topic, out);
  s_ha[key] = {topic};
}

static std::map<std::string, std::string> s_ha_sig;   // Geraet -> Name/Art, bei Aenderung neu melden

static void mqtt_publish_all(const std::vector<Snap> &snaps, bool force) {
  uint32_t now = millis();
  if (force) {
    publish(sat_topic("online").c_str(), "online");
    s_pub_sig.clear();
    s_ha_sig.clear();
    s_ha_sat = false;
  }
  std::set<std::string> present;
  for (auto &s : snaps) {
    std::string key = dev_key(s);
    std::string topic = sat_topic(key.c_str()).c_str();
    present.insert(topic);
    auto it = s_pub_sig.find(topic);
    bool changed = it == s_pub_sig.end() || it->second != s.sig;
    // Messwerte eigener Sensoren hoechstens alle 5 s (Schalter und Eingaenge sofort)
    if (changed && s.type == SAT_T_SENSOR && s.pt.kind != SP_INPUT && it != s_pub_sig.end() && now - s_pub_ms[topic] < 5000)
      changed = false;
    if (changed || now - s_pub_ms[topic] > 60000) {
      publish(topic, s.json);
      s_pub_sig[topic] = s.sig;
      s_pub_ms[topic] = now;
    }
    if (g_sat.ha) {
      std::string hs = s.name + "|" + s.kind + "|" + s.model;
      if (s_ha_sig[key] != hs) {
        if (s.type == SAT_T_SENSOR || s.type == SAT_T_SWITCH) ha_point(s);
        else ha_device(s);
        if (s_ha.count(key)) s_ha_sig[key] = hs;
      }
    }
  }
  // am Satelliten entfernte Geraete: Topic und Discovery leeren
  for (auto it = s_pub_sig.begin(); it != s_pub_sig.end();) {
    if (!present.count(it->first)) {
      publish(it->first, "");
      std::string key = it->first.substr(sat_topic("").length());
      ha_clear(key);
      s_ha_sig.erase(key);
      s_pub_ms.erase(it->first);
      it = s_pub_sig.erase(it);
    } else ++it;
  }
  if (g_sat.ha && !s_ha_sat) ha_sat_device();
  if (!g_sat.ha && !s_ha.empty()) {
    std::vector<std::string> keys;
    for (auto &e : s_ha) keys.push_back(e.first);
    for (auto &k : keys) ha_clear(k);
    s_ha_sig.clear();
    s_ha_sat = false;
  }
}

// ---------------------------------------------------------------- Info
static std::string info_json() {
  JsonDocument d;
  d["name"] = g_sat.name.c_str();
  d["fw"] = SAT_FW_VERSION;
  d["chip"] = sat_io_chip();
  d["ip"] = WiFi.localIP().toString().c_str();
  d["rssi"] = WiFi.isConnected() ? WiFi.RSSI() : 0;
  d["uptime"] = millis() / 1000;
  d["heap"] = ESP.getFreeHeap();
  d["modes"] = g_sat.modes;
  d["ble"] = sat_ble_mac().c_str();   // Ziel fuer verschluesselte Schaltbefehle
  d["nonce"] = sat_io_nonce();        // Befehls-Nonce (auch ohne Schalter: Geraete-Befehle per UDP)
  std::string s;
  serializeJson(d, s);
  return s;
}

// ---------------------------------------------------------------- UDP
static WiFiUDP s_udp;
static uint32_t s_udp_count = 0;
static std::map<std::string, std::string> s_udp_sig;
static std::map<std::string, uint32_t> s_udp_ms;

static void udp_send(const std::string &payload) {
  IPAddress ip(255, 255, 255, 255);
  if (!g_sat.udp_target.isEmpty() && !ip.fromString(g_sat.udp_target)) return;
  if (g_sat.udp_target.isEmpty()) {
    // im eigenen Netz an die Broadcast-Adresse (255.255.255.255 lassen manche Router nicht durch)
    IPAddress me = WiFi.localIP(), mask = WiFi.subnetMask();
    for (int i = 0; i < 4; i++) ip[i] = (me[i] & mask[i]) | (~mask[i] & 0xFF);
  }
  if (!s_udp.beginPacket(ip, SAT_UDP_PORT)) return;
  s_udp.write((const uint8_t *)payload.data(), payload.size());
  if (s_udp.endPacket()) s_udp_count++;
}

static void udp_publish_all(const std::vector<Snap> &snaps, bool info) {
  uint32_t now = millis();
  std::string sat = g_sat.id.c_str(), satname = g_sat.name.c_str();
  bool sent_any = false;
  if (info) {
    std::string p = "{\"sat\":\"" + sat + "\",\"type\":\"info\",\"d\":" + info_json() + "}";
    udp_send(p);
    sent_any = true;
  }
  for (auto &s : snaps) {
    std::string key = dev_key(s);
    auto it = s_udp_sig.find(key);
    // bei neuen Werten sofort, sonst alle 15 s (UDP kann verloren gehen)
    if (it != s_udp_sig.end() && it->second == s.sig && now - s_udp_ms[key] < 15000) continue;
    JsonDocument d;
    d["sat"] = sat;
    d["name"] = satname;
    d["type"] = type_name(s.type);
    d["mac"] = s.mac;
    d["d"] = serialized(s.json);
    std::string p;
    serializeJson(d, p);
    // Kurze Pause zwischen den Paketen: das Panel (P4 ueber ESP-Hosted, lwIP-Empfangspuffer ~6 Pakete) verlor bei
    // schneller Folge die meisten - die Werte tauchten dann nur nach und nach (alle 15 s ein paar) auf
    if (sent_any) delay(15);
    sent_any = true;
    udp_send(p);
    s_udp_sig[key] = s.sig;
    s_udp_ms[key] = now;
  }
}

uint32_t sat_udp_sent() { return s_udp_count; }

// ---------------------------------------------------------------- Schaltbefehle vom Panel (UDP und Bluetooth)
static uint8_t s_cmd_key[16];
static std::string s_cmd_pw = "\x01", s_own_mac;
static volatile uint32_t s_cmd_ok = 0;

static void cmd_key_update() {
  if (s_own_mac.empty()) s_own_mac = sat_ble_mac().c_str();
  if (s_cmd_pw == g_sat.ble_pw.c_str()) return;
  s_cmd_pw = g_sat.ble_pw.c_str();
  sat_key_from_password(s_cmd_pw, s_cmd_key);
}

static bool cmd_handle(const uint8_t *md, size_t len) {
  if (s_own_mac.empty()) return false;
  if (len != SAT_CMD_LEN && len != SAT_CMD_LIGHT_LEN) {   // Geraete-Befehl (JSON)
    std::string json;
    uint32_t nonce;
    if (!sat_cmd_open_json(md, len, s_cmd_key, s_own_mac, json, nonce)) {
      log_w("Geraete-Befehl abgelehnt: Schluessel/Ziel passt nicht (Ziel %s)", s_own_mac.c_str());
      return false;
    }
    if (!sat_io_take_nonce(nonce)) {
      log_i("Geraete-Befehl: Nonce %08lx veraltet oder schon ausgefuehrt", (unsigned long)nonce);
      return false;
    }
    JsonDocument d;
    if (deserializeJson(d, json) || !d["dev"].is<const char *>()) return false;
    if (!dev_cmd(d.as<JsonObjectConst>())) return false;
    s_cmd_ok++;
    return true;
  }
  SatPointKind k;
  uint8_t idx, val;
  uint32_t nonce;
  if (len == SAT_CMD_LIGHT_LEN) {   // Farbe / Farbtemperatur
    int hue, sat, ct;
    if (!sat_cmd_open_light(md, len, s_cmd_key, s_own_mac, k, idx, hue, sat, ct, nonce) || k != SP_SWITCH) {
      log_w("Farbbefehl abgelehnt: Schluessel/Ziel passt nicht (Ziel %s)", s_own_mac.c_str());
      return false;
    }
    if (!sat_io_light_nonce(idx, hue, sat, ct, nonce)) {
      log_i("Farbbefehl Licht %u: Nonce veraltet, schon ausgefuehrt oder kein Farblicht", idx);
      return false;
    }
    s_cmd_ok++;
    return true;
  }
  if (!sat_cmd_open(md, len, s_cmd_key, s_own_mac, k, idx, val, nonce) || k != SP_SWITCH) {
    log_w("Schaltbefehl abgelehnt: Schluessel/Ziel passt nicht (Satelliten-Passwort am Panel und hier gleich? Ziel %s)",
          s_own_mac.c_str());
    return false;
  }
  if (!sat_io_switch_nonce(idx, val, nonce)) {
    if (nonce == sat_io_nonce())   // Nonce passte, aber das Ziel hat nicht geschaltet (Grund steht davor im Log)
      log_w("Schaltbefehl Schalter %u: nicht geschaltet (nicht erlaubt, Zustand unbekannt oder kein solcher Schalter)",
            idx);
    else
      log_i("Schaltbefehl Schalter %u: Nonce %08lx veraltet oder schon ausgefuehrt", idx, (unsigned long)nonce);
    return false;
  }
  s_cmd_ok++;
  return true;
}

static volatile uint32_t s_panel_hb_ms = 0;   // letztes Lebenszeichen des Panels (UDP {"t":"hb"})
uint32_t sat_send_panel_hb_ms() { return s_panel_hb_ms; }
bool sat_send_udp_on();

static void udp_receive() {
  for (int i = 0; i < 4; i++) {
    int n = s_udp.parsePacket();
    if (n <= 0) return;
    uint8_t b[16 + SAT_CMD_JSON_MAX];
    int r = s_udp.read(b, sizeof(b));
    if (r >= SAT_CMD_LEN && b[0] == 0xFF && b[1] == 0xFF && b[2] == 0x43) {
      log_i("UDP-Schaltbefehl von %s", s_udp.remoteIP().toString().c_str());
      cmd_handle(b, r);
    } else if (r > 0 && b[0] == '{' && s_udp.remoteIP() != WiFi.localIP()) {   // Uhrzeit vom Panel {"t":"time",..}
      IPAddress want;
      bool from_panel = g_sat.udp_target.isEmpty() || !want.fromString(g_sat.udp_target) ||
                        want == IPAddress(255, 255, 255, 255) || want == s_udp.remoteIP();
      JsonDocument d;
      if (!deserializeJson(d, (const char *)b, (size_t)r)) {
        const char *ty = d["t"] | "";
        if (!strcmp(ty, "hb")) s_panel_hb_ms = millis() | 1;   // Lebenszeichen: von jeder Adresse (nach einem
                                                              // Netzwechsel hat das Panel eine neue IP)
        else if (from_panel && !strcmp(ty, "time")) time_from_panel(d.as<JsonObjectConst>());
      }
    } else if (s_udp.remoteIP() != WiFi.localIP()) {   // eigene Rundsendungen kommen hier auch an
      log_i("UDP-Paket %d Bytes von %s ignoriert", r, s_udp.remoteIP().toString().c_str());
    }
  }
}

// ---------------------------------------------------------------- Bluetooth-Werbepakete
static bool s_adv_on = false;
static size_t s_adv_idx = 0;
static uint32_t s_adv_n = 0;
static uint16_t s_adv_counter = (uint16_t)esp_random();
static uint8_t s_adv_key[16];
static std::string s_adv_pw = "\x01", s_adv_sender, s_adv_name;

static void adv_stop() {
  if (!s_adv_on) return;
  NimBLEDevice::getAdvertising()->stop();
  s_adv_on = false;
}

static bool s_adv_suspended = false;   // Einrichtungsmodus (sat_pair.cpp) nutzt die Werbung selbst

void sat_send_adv_suspend(bool on) {
  s_adv_suspended = on;
  if (on) adv_stop();
}

static void adv_next(const std::vector<Snap> &snaps, bool urgent) {
  if (s_adv_suspended) return;
  std::vector<const Snap *> list;
  for (auto &s : snaps)
    if (s.adv_len) list.push_back(&s);
  s_adv_n = list.size();
  if (list.empty()) {
    adv_stop();
    return;
  }
  const Snap *s = nullptr;
  if (urgent) {   // gerade geschaltet: Schalter abwechselnd mit der normalen Reihe, damit das Panel es schnell sieht
    static size_t sw_idx = 0;
    std::vector<const Snap *> sws;
    for (auto *x : list)
      if (x->type == SAT_T_SWITCH) sws.push_back(x);
    if (!sws.empty()) s = sws[sw_idx++ % sws.size()];
  }
  if (!s) s = list[s_adv_idx++ % list.size()];
  truma_ble_init();
  if (s_adv_pw != g_sat.ble_pw.c_str()) {   // Passwort geaendert (oder erster Aufruf)
    s_adv_pw = g_sat.ble_pw.c_str();
    sat_key_from_password(s_adv_pw, s_adv_key);
  }
  if (s_adv_sender.empty()) {
    s_adv_sender = NimBLEDevice::getAddress().toString();
    for (auto &c : s_adv_sender) c = tolower((unsigned char)c);
    s_adv_name = sat_ble_name(s_adv_sender);
    NimBLEDevice::setDeviceName(s_adv_name);
  }
  uint8_t md[31];
  memcpy(md, s->adv, s->adv_len);
  size_t len = sat_adv_seal(md, s->adv_len, sizeof(md), s_adv_key, s_adv_sender, ++s_adv_counter);
  if (!len) return;
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData data;
  data.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  data.setManufacturerData(md, len);
  adv->setAdvertisementData(data);
  if (!s_adv_on) {
    NimBLEAdvertisementData scan;   // Name "Satellite-<MAC>" fuer aktive Suchen (Handy-Apps, Panel-Einrichtung)
    scan.setName(s_adv_name);
    adv->setScanResponseData(scan);
    adv->setConnectableMode(BLE_GAP_CONN_MODE_NON);
    adv->setMinInterval(160);   // 100 ms
    adv->setMaxInterval(240);   // 150 ms
    s_adv_on = adv->start();
  }
}

uint32_t sat_adv_count() { return s_adv_n; }
String sat_ble_name_now() { return s_adv_name.empty() ? sat_ble_name(sat_ble_mac().c_str()).c_str() : s_adv_name.c_str(); }

// ---------------------------------------------------------------- RS485 (Kabel) – Protokoll siehe sat_proto.h
// Eigener Task, nur solange RS485 eingeschaltet und eingerichtet ist: Das Panel wartet nur kurz auf die Antwort, die
// Hauptschleife (Sensoren, Display, Web) kann laenger brauchen. Zeilenpuffer und Schnittstelle werden mit dem Task
// angelegt und wieder freigegeben.
static TaskHandle_t s_rs_task = nullptr;
static volatile bool s_rs_stop = false;
static volatile uint32_t s_rs_polled_ms = 0, s_rs_lines = 0, s_rs_bad = 0;
static int8_t s_rs_uart = -1, s_rs_rx = -1, s_rs_tx = -1, s_rs_de = -1;
static uint32_t s_rs_baud = 0;

int sat_rs485_uart_count() { return SOC_UART_HP_NUM; }
bool sat_rs485_connected() { return s_rs_task && s_rs_polled_ms && millis() - s_rs_polled_ms < SAT_RS485_WHO_QUIET_MS; }

String sat_rs485_status() {
  if (!(g_sat.modes & SAT_M_RS485)) return "";
  if (!s_rs_task) return "RX- und TX-Pin einstellen";
  if (sat_rs485_connected()) return "verbunden mit dem Panel";
  if (s_rs_polled_ms) return "das Panel fragt nicht mehr ab";
  if (s_rs_bad > 5 && !s_rs_lines) return "Empfange Daten, aber keine gültigen Zeilen – Baudrate/Pins prüfen";
  return "warte auf das Panel …";
}

static void rs_send(HardwareSerial &ser, const std::string &json) {
  std::string l = sat_line_seal(json);
  if (s_rs_de >= 0) digitalWrite(s_rs_de, HIGH);
  ser.write((const uint8_t *)l.data(), l.size());
  ser.flush();   // wartet, bis alles gesendet ist – erst dann die Leitung freigeben
  if (s_rs_de >= 0) digitalWrite(s_rs_de, LOW);
}

static void rs_send_info(HardwareSerial &ser) {
  JsonDocument d;
  d["sat"] = g_sat.id.c_str();
  d["type"] = "info";
  d["d"] = serialized(info_json());
  std::string p;
  serializeJson(d, p);
  rs_send(ser, p);
}

// Antwort auf "poll"/"cmd": geaenderte Geraete und Punkte (all = alle), sonst jedes spaetestens alle 30 s, dann "end"
static void rs_reply(HardwareSerial &ser, const std::vector<Snap> &snaps, std::map<std::string, std::string> &sig,
                     std::map<std::string, uint32_t> &sent_ms, uint32_t &info_ms, bool all) {
  uint32_t now = millis();
  if (all || !info_ms || now - info_ms > 60000) {
    info_ms = now ? now : 1;
    rs_send_info(ser);
  }
  for (auto &s : snaps) {
    std::string key = dev_key(s);
    auto it = sig.find(key);
    if (!all && it != sig.end() && it->second == s.sig && now - sent_ms[key] < 30000) continue;
    JsonDocument d;
    d["sat"] = g_sat.id.c_str();
    d["name"] = g_sat.name.c_str();
    d["type"] = type_name(s.type);
    d["mac"] = s.mac;
    d["d"] = serialized(s.json);
    std::string p;
    serializeJson(d, p);
    if (p.size() + 6 > SAT_RS485_LINE_MAX) continue;   // passt nicht in eine Zeile (kommt praktisch nicht vor)
    rs_send(ser, p);
    sig[key] = s.sig;
    sent_ms[key] = now;
  }
  JsonDocument e;
  e["sat"] = g_sat.id.c_str();
  e["end"] = 1;
  std::string p;
  serializeJson(e, p);
  rs_send(ser, p);
}

// Firmware-Update ueber das Kabel (Protokoll siehe sat_proto.h, "fw"). Nur Zeilen mit "to" = eigene Kennung kommen
// hier an – andere Satelliten am selben Bus flashen nicht mit. Geschrieben wird nicht hier, sondern im Kabel-Updater
// (src/updcable/, app1 in partitions_cab.csv): "begin" prueft die Kennung, merkt sie fuer den Updater und startet ihn.
// Der Updater schreibt app0 und startet die neue Firmware erst nach gepruefter MD5-Summe und gueltigem Abbild.
#if SAT_REMOTE
#define SAT_FW_KIND "satdisp:"
#else
#define SAT_FW_KIND "sat:"
#endif
__attribute__((used)) const char g_fw_tag[] = SOC_FW_TAG_PREFIX SAT_FW_KIND CONFIG_IDF_TARGET;
static const char *own_tag() { return g_fw_tag + strlen(SOC_FW_TAG_PREFIX); }

// Kabel-Updater vorhanden? (app1 klein – die 1-MB-Updater der Relaisplatine/des Shunts koennen nur WLAN)
static const esp_partition_t *cable_updater() {
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
  esp_app_desc_t d;
  if (!p || p->size > 0x80000 || esp_ota_get_partition_description(p, &d) != ESP_OK) return nullptr;
  return p;
}

static std::string fw_reply(bool ok, const char *err, bool reboot = false) {
  JsonDocument d;
  d["sat"] = g_sat.id.c_str();
  JsonObject f = d["fw"].to<JsonObject>();
  f["ok"] = ok;
  f["off"] = 0;
  if (reboot) f["reboot"] = 1;
  if (err) f["err"] = err;
  std::string s;
  serializeJson(d, s);
  return s;
}

static std::string fw_handle(JsonObjectConst f, bool &to_updater) {
  const char *op = f["op"] | "";
  if (!strcmp(op, "abort")) return fw_reply(true, nullptr);
  if (strcmp(op, "begin")) return fw_reply(false, "kein Update begonnen");   // data/end gehen an den Updater
  if (strcmp(f["tag"] | "", own_tag())) return fw_reply(false, "Firmware passt nicht zu diesem Satelliten (Kennung)");
  const esp_partition_t *u = cable_updater();
  if (!u) return fw_reply(false, "Update per Kabel braucht die Speicheraufteilung mit Kabel-Updater – einmal per USB komplett flashen");
  if (esp_ota_set_boot_partition(u) != ESP_OK) return fw_reply(false, "Updater lässt sich nicht starten");
  log_i("Firmware-Update per Kabel: starte den Updater");
  to_updater = true;
  return fw_reply(true, nullptr, true);
}

// Absturz-Schutz: dreimal hintereinander abgestuerzt (Panic/Watchdog) bevor die Firmware 60 s lief -> Kabel-Updater
// starten, dort kann das Panel eine neue Firmware aufspielen. Zaehler im RTC-Speicher (uebersteht den Neustart).
static RTC_NOINIT_ATTR uint32_t s_crash_magic, s_crash_n;
static bool s_boot_ok = false;

void sat_fw_boot_check() {
  esp_reset_reason_t r = esp_reset_reason();
  bool crash = r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT;
  if (s_crash_magic != 0x50C0FA11 || !crash) s_crash_n = 0;
  s_crash_magic = 0x50C0FA11;
  if (crash) s_crash_n++;
  if (s_crash_n >= 3) {
    s_crash_n = 0;
    const esp_partition_t *u = cable_updater();
    if (u && esp_ota_set_boot_partition(u) == ESP_OK) {
      log_w("Firmware dreimal abgestuerzt – starte den Kabel-Updater");
      delay(100);
      esp_restart();
    }
  }
  // Kennung fuer den Updater merken (nur bei Aenderung schreiben)
  Preferences p;
  if (p.begin("satupd", false)) {
    if (p.getString("tag", "") != own_tag()) p.putString("tag", own_tag());
    p.end();
  }
}

void sat_fw_boot_loop() {
  if (!s_boot_ok && millis() > 60000) {
    s_boot_ok = true;
    s_crash_n = 0;
  }
}

static void rs_task(void *) {
  HardwareSerial ser(s_rs_uart);
  ser.setRxBufferSize(1024);
  ser.begin(s_rs_baud, SERIAL_8N1, s_rs_rx, s_rs_tx);
  if (s_rs_de >= 0) {
    pinMode(s_rs_de, OUTPUT);
    digitalWrite(s_rs_de, LOW);
  }
  log_i("RS485: UART%d RX %d TX %d DE %d, %lu Baud", s_rs_uart, s_rs_rx, s_rs_tx, s_rs_de, (unsigned long)s_rs_baud);
  char *line = (char *)malloc(SAT_RS485_LINE_MAX + 1);
  std::vector<Snap> snaps;
  std::map<std::string, std::string> sig;
  std::map<std::string, uint32_t> sent_ms;
  uint32_t seen_ver = 0, snap_ms = 0, info_ms = 0, who_at = 0;
  size_t len = 0;
  bool skip = false;
  // Baudrate suchen (sat_proto.h): jede gueltige Zeile auf dem Bus zeigt, dass die Rate stimmt
  static const uint32_t BAUDS[] = SAT_RS485_BAUDS;
  const int NB = sizeof(BAUDS) / sizeof(BAUDS[0]);
  int bi = NB - 1;
  for (int i = 0; i < NB; i++)
    if (BAUDS[i] == s_rs_baud) bi = i;
  uint32_t valid_ms = millis(), dwell_ms = valid_ms;
  auto set_baud = [&](uint32_t b) {
    if (b == s_rs_baud) return;
    s_rs_baud = b;
    ser.updateBaudRate(b);
    len = 0;
    skip = false;
  };
  auto refresh = [&]() {
    uint32_t ver = values_version();
    uint32_t now = millis();
    if (ver != seen_ver || now - snap_ms > 5000 || snaps.empty()) {
      seen_ver = ver;
      snap_ms = now;
      snaps = collect();
    }
  };
  while (!s_rs_stop && line) {
    uint32_t t = millis();
    if (t - valid_ms > SAT_RS485_HUNT_MS && t - dwell_ms > (BAUDS[bi] == SAT_RS485_BAUD ? 30000u : 12000u)) {
      bi = (bi + 1) % NB;
      set_baud(BAUDS[bi]);
      dwell_ms = t;
      log_i("RS485: nichts Gueltiges gehoert – versuche %lu Baud", (unsigned long)BAUDS[bi]);
    }
    if (!ser.available()) {
      // Antwort auf "who" nach der Zufallswartezeit – nur wenn gerade niemand anderes sendet
      if (who_at && (int32_t)(millis() - who_at) >= 0) {
        who_at = 0;
        rs_send_info(ser);
      }
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }
    int ch = ser.read();
    if (ch < 0) continue;
    if (ch != '\n') {
      if (len < SAT_RS485_LINE_MAX) line[len++] = (char)ch;
      else skip = true;
      continue;
    }
    size_t n = len;
    bool bad = skip;
    len = 0;
    skip = false;
    if (bad || !n) continue;
    if (!sat_line_open(line, n)) {
      s_rs_bad = s_rs_bad + 1;
      who_at = 0;   // gestoerte Zeile: es sendet gerade jemand – auf den naechsten Rundruf warten
      continue;
    }
    s_rs_lines = s_rs_lines + 1;
    valid_ms = millis();
    if (s_rs_baud != g_sat.rs_baud) {   // neue Rate funktioniert: merken (auch fuer den Kabel-Updater)
      g_sat.rs_baud = s_rs_baud;
      Preferences pr;
      if (pr.begin("sat", false)) {
        pr.putULong("rsbd", s_rs_baud);
        pr.end();
      }
      log_i("RS485: %lu Baud", (unsigned long)s_rs_baud);
    }
    JsonDocument d;
    if (deserializeJson(d, line, n)) continue;
    if (!d["sat"].isNull()) {   // Zeile eines anderen Satelliten (oder das eigene Echo)
      who_at = 0;
      continue;
    }
    uint32_t now = millis();
    if (!d["baud"].isNull() && d["to"].isNull()) {   // Panel stellt die Rate fuer alle um
      uint32_t b = d["baud"] | (uint32_t)0;
      for (int i = 0; i < NB; i++)
        if (BAUDS[i] == b) {
          bi = i;
          set_baud(b);
        }
      continue;
    }
    if (d["who"] | 0) {
      if (!s_rs_polled_ms || now - s_rs_polled_ms > SAT_RS485_WHO_QUIET_MS) {
        who_at = now + 2 + esp_random() % SAT_RS485_WHO_SLOT_MS;
        if (!who_at) who_at = 1;
      }
      continue;
    }
    if (strcmp(g_sat.id.c_str(), d["to"] | "")) continue;
    s_rs_polled_ms = now ? now : 1;
    who_at = 0;
    if (d["fw"].is<JsonObjectConst>()) {   // Firmware-Update (nur fuer diesen Satelliten, "to" ist oben geprueft)
      bool to_updater = false;
      std::string r = fw_handle(d["fw"].as<JsonObjectConst>(), to_updater);
      vTaskDelay(pdMS_TO_TICKS(2));
      rs_send(ser, r);
      if (to_updater) {
        delay(300);
        ESP.restart();
      }
      continue;
    }
    if (d["cmd"].is<JsonObjectConst>()) handle_cmd_obj(d["cmd"].as<JsonObjectConst>());
    else if (!(d["poll"] | 0)) continue;
    vTaskDelay(pdMS_TO_TICKS(2));   // dem Wandler des Panels Zeit zum Umschalten auf Empfang geben
    refresh();
    rs_reply(ser, snaps, sig, sent_ms, info_ms, (d["all"] | 0) != 0);
  }
  free(line);
  ser.end();
  if (s_rs_de >= 0) pinMode(s_rs_de, INPUT);
  s_rs_task = nullptr;
  vTaskDelete(nullptr);
}

static void rs_apply() {
  bool want = (g_sat.modes & SAT_M_RS485) && g_sat.rs_rx >= 0 && g_sat.rs_tx >= 0 && g_sat.rs_uart >= 0 &&
              g_sat.rs_uart < sat_rs485_uart_count();
  bool same = s_rs_uart == g_sat.rs_uart && s_rs_rx == g_sat.rs_rx && s_rs_tx == g_sat.rs_tx && s_rs_de == g_sat.rs_de &&
              s_rs_baud == g_sat.rs_baud;
  if (s_rs_task && want && same) return;
  if (s_rs_task) {
    s_rs_stop = true;
    for (int i = 0; i < 150 && s_rs_task; i++) delay(20);
  }
  s_rs_polled_ms = 0;
  s_rs_lines = 0;
  s_rs_bad = 0;
  if (!want) return;
  s_rs_uart = g_sat.rs_uart;
  s_rs_rx = g_sat.rs_rx;
  s_rs_tx = g_sat.rs_tx;
  s_rs_de = g_sat.rs_de;
  s_rs_baud = g_sat.rs_baud ? g_sat.rs_baud : SAT_RS485_BAUD;
  g_sat.rs_baud = s_rs_baud;
  s_rs_stop = false;
  xTaskCreate(rs_task, "rs485", 6144, nullptr, 3, &s_rs_task);
}

// ---------------------------------------------------------------- Ablauf
static uint32_t s_last_ms = 0, s_info_ms = 0, s_udp_info_ms = 0, s_seen_ver = 0;
static uint32_t s_info_nonce = 0, s_udp_info_nonce = 0;   // zuletzt gemeldete Befehls-Nonce (neu -> Info gleich senden)
static std::vector<Snap> s_snaps;
static uint32_t s_snap_ms = 0;
static bool s_udp_on = false;
bool sat_send_udp_on() { return s_udp_on; }

void sat_send_begin() { sat_send_reconfigure(); }

void sat_send_reconfigure() {
  mqtt_start();
  // fester Port: das Panel schickt Schaltbefehle hierher
  if ((g_sat.modes & SAT_M_UDP) && !s_udp_on) s_udp_on = s_udp.begin(SAT_UDP_PORT);
  s_udp_sig.clear();
  if (!(g_sat.modes & SAT_M_BLE)) adv_stop();
  rs_apply();
  s_seen_ver = 0;
}

static uint32_t s_adv_ms = 0;

void sat_send_loop() {
  uint32_t now = millis();
  cmd_key_update();
  // Bluetooth: Schaltbefehle des Panels nur hoeren, wenn es Schalter gibt
  sat_ble_listen((g_sat.modes & SAT_M_BLE) && sat_io_has_switches());
  if (s_udp_on && WiFi.isConnected()) udp_receive();
  uint32_t ver = values_version();
  bool fresh_io = ver != s_seen_ver && now - sat_io_last_switch_ms() < 1000;
  // Bluetooth-Rotation: je Paket 1 s, bei vielen Werten 0,5 s; nach dem Schalten sofort
  if (g_sat.modes & SAT_M_BLE) {
    uint32_t slot = s_adv_n > 8 ? 500 : 1000;
    bool urgent = now - sat_io_last_switch_ms() < 4000;
    if (fresh_io || now - s_adv_ms >= slot) {
      if (ver != s_seen_ver) {
        s_seen_ver = ver;
        s_snap_ms = now;
        s_snaps = collect();
      }
      s_adv_ms = now;
      adv_next(s_snaps, urgent);
    }
  }
  if (!fresh_io && now - s_last_ms < 1000) return;
  s_last_ms = now;
  // Werte neu einsammeln bei Aenderungen, sonst alle 5 s (fuer das Alter)
  if (ver != s_seen_ver || now - s_snap_ms > 5000 || s_snaps.empty()) {
    s_seen_ver = ver;
    s_snap_ms = now;
    s_snaps = collect();
  }
  bool wifi = WiFi.isConnected();
  if ((g_sat.modes & SAT_M_MQTT) && s_mqtt_conn) {
    bool fresh = s_mqtt_fresh;
    s_mqtt_fresh = false;
    mqtt_publish_all(s_snaps, fresh);
    if (fresh || now - s_info_ms > 60000 || s_info_nonce != sat_io_nonce()) {
      s_info_ms = now;
      s_info_nonce = sat_io_nonce();
      publish(sat_topic("info").c_str(), info_json());
    }
  }
  if ((g_sat.modes & SAT_M_UDP) && wifi && s_udp_on) {
    bool info = now - s_udp_info_ms > 30000 || !s_udp_info_ms || s_udp_info_nonce != sat_io_nonce();
    if (info) {
      s_udp_info_ms = now;
      s_udp_info_nonce = sat_io_nonce();
    }
    udp_publish_all(s_snaps, info);
  }
}

// Bluetooth-Scan (truma.cpp): Herstellerdaten 0xFFFF – im Satelliten nur Schaltbefehle des Panels ('C')
bool panelsat_on_adv(const std::string &, const uint8_t *md, size_t len, int) {
  if ((len != SAT_CMD_LEN && len != SAT_CMD_LIGHT_LEN) || md[2] != 0x43) return false;
  return cmd_handle(md, len);
}

uint32_t sat_cmd_count() { return s_cmd_ok; }
