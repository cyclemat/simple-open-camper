#include "app_config.h"
#include "panelsat.h"
#include "mqtt_disco.h"
#include "ha_link.h"
#include "sat_proto.h"
#include "hymer.h"
#include "hobby.h"
#include "pt_ext.h"   // weitere Wertequellen (CARAWATER, Starlink …)
#include "votronic.h"
#include "level.h"
#include "audio.h"
#include "cerbo.h"
#include "net.h"
#include "wifi2.h"
#include "settings.h"
#include "rs485.h"
#include "board.h"   // Ein-/Ausgaenge an der Schraubklemme (Waveshare 4.3B)
#include "z2m.h"   // ControlView (panelsat_ctl_get) – auch ohne Satelliten (Victron-Edition)

#if WITH_SATELLITES
#include <Arduino.h>
#include <algorithm>
#include <map>
#include <memory>
#include <Preferences.h>
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/semphr.h"
#include "lwip/sockets.h"
#include "esp_random.h"
#include "esp_heap_caps.h"
#include "i18n/i18n.h"
#include "z2m.h"
#include "settings.h"
#include "truma.h"
#include <NimBLEDevice.h>
#include "ui/ui_remote.h"

static const uint32_t NODE_STALE_MS = 5 * 60 * 1000;   // UDP/Bluetooth: so lange ohne Paket gilt der Satellit als weg
static const uint8_t VIA_MQTT = 1, VIA_UDP = 2, VIA_BLE = 4, VIA_RS485 = 8;

struct Dev {
  std::string sat;          // Kennung des Satelliten ("" = nur per Bluetooth bekannt)
  SatType type;
  std::string mac;
  TrumaInfo t;
  MopekaInfo m;
  VictronInfo v;
  SatPoint p;               // eigene Anschluesse des Satelliten (Sensor/Schalter)
  std::shared_ptr<BmsInfo> b;         // Akku-Modul (nur SAT_T_BMS – spart Speicher bei allen anderen)
  std::shared_ptr<TrumaHeatInfo> h;   // Heizung (nur SAT_T_HEAT)
  uint32_t pending_ms = 0;  // Schalter: Befehl unterwegs (Anzeige vorab umgestellt)
  bool named = false;       // Name kam per MQTT/UDP (Bluetooth bringt keinen mit)
  int32_t age_rx = -1;      // "age" beim Empfang
  uint32_t rx_ms = 0;
  uint8_t via = 0;
};

struct Node {
  std::string name, ip, fw;
  std::string ble;          // Bluetooth-MAC des Satelliten (Ziel verschluesselter Schaltbefehle)
  // Der Satellit hat EINE Nonce fuer alle Schalter, neu nach jeder Schaltung. Die zuletzt empfangene gilt fuer alle
  // seine Schalter (je Schalter gemerkt war sie nach dem Schalten eines anderen bis zu 15 s veraltet -> Befehl verworfen).
  uint32_t sw_nonce = 0;
  bool has_nonce = false;
  int rssi = 0;
  int mqtt_online = -1;     // -1 unbekannt, 0 offline, 1 online
  uint32_t seen_ms = 0;
  uint8_t via = 0;
};

static SemaphoreHandle_t s_mtx = nullptr;
namespace {   // dateilokal: gleichnamige Typen anderer Dateien duerfen sich nicht vermischen
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};
}  // namespace

static std::map<std::string, Dev> s_devs;    // "truma/<mac>" ...
static std::map<std::string, Node> s_nodes;  // Kennung -> Satellit
static volatile uint32_t s_ver = 1;
static volatile uint32_t s_dev_ver = 1;   // nur Akku-Modul und Heizungen (bms_version/ui_heat_version)

// Bluetooth: gemeinsames Passwort aller Satelliten (Schluessel fuer die Verschluesselung der Werbepakete).
// Satelliten mit passendem Passwort werden automatisch aufgenommen und gemerkt ("Satellite-<MAC>").
static std::string s_pw = SAT_DEFAULT_PASSWORD;
static uint8_t s_key[16];
static std::vector<std::string> s_known;     // automatisch aufgenommene Bluetooth-Satelliten

static void save_known() {
  Preferences p;
  p.begin("panelsat", false);
  std::string all;
  for (auto &id : s_known) all += (all.empty() ? "" : ",") + id;
  p.putString("known", all.c_str());
  p.end();
}

static void load_config() {
  Preferences p;
  p.begin("panelsat", true);
  s_pw = p.getString("pw", SAT_DEFAULT_PASSWORD).c_str();
  std::string all = p.getString("known", "").c_str();
  p.end();
  sat_key_from_password(s_pw, s_key);
  size_t a = 0;
  while (a < all.size()) {
    size_t b = all.find(',', a);
    if (b == std::string::npos) b = all.size();
    if (b > a) {
      std::string id = all.substr(a, b - a);
      s_known.push_back(id);
      Node &n = s_nodes[id];
      n.name = id;
      n.via = 4;
    }
    a = b + 1;
  }
}

std::string panelsat_password() {
  Lock l;
  return s_pw;
}

void panelsat_set_password(const std::string &pw) {
  {
    Lock l;
    s_pw = pw.empty() ? SAT_DEFAULT_PASSWORD : pw;
    sat_key_from_password(s_pw, s_key);
    s_ver++;
  }
  Preferences p;
  p.begin("panelsat", false);
  p.putString("pw", s_pw.c_str());
  p.end();
}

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
static bool type_of(const std::string &s, SatType &t) {
  if (s == "truma") t = SAT_T_TRUMA;
  else if (s == "mopeka") t = SAT_T_MOPEKA;
  else if (s == "victron") t = SAT_T_VICTRON;
  else if (s == "sensor") t = SAT_T_SENSOR;
  else if (s == "switch") t = SAT_T_SWITCH;
  else if (s == "bms") t = SAT_T_BMS;
  else if (s == "heat") t = SAT_T_HEAT;
  else return false;
  return true;
}
static bool is_point(SatType t) { return t == SAT_T_SENSOR || t == SAT_T_SWITCH; }
// Geraete eines Sensors gehoeren allen (MAC), Anschluesse nur ihrem Satelliten ("tank1" gibt es mehrfach)
// Heizungen ebenfalls je Satellit ("cpplus" kann an mehreren haengen)
static std::string dev_key(const std::string &sat, SatType t, const std::string &mac) {
  if (t == SAT_T_HEAT) return "heat/" + sat + "/" + mac;
  return is_point(t) ? "point/" + sat + "/" + mac : std::string(type_name(t)) + "/" + mac;
}

static std::string point_default_name(SatPointKind k, int idx) {
  if (const char *hn = hymer_point_name(idx)) return tr(hn);   // Hymer-Wert eines Satelliten
  char b[48];
  switch (k) {
    case SP_TANK: snprintf(b, sizeof(b), tr("Tank %d"), idx); break;
    case SP_TEMP: snprintf(b, sizeof(b), tr("Temperatur %d"), idx); break;
    case SP_ANALOG: snprintf(b, sizeof(b), tr("Analog %d"), idx); break;
    case SP_TILT: return idx == 1 ? tr("Neigung längs") : tr("Neigung quer");
    case SP_INPUT: snprintf(b, sizeof(b), tr("Eingang %d"), idx); break;
    case SP_SWITCH: snprintf(b, sizeof(b), tr("Schalter %d"), idx); break;
    default: return tr("Sensor");
  }
  return b;
}

static std::string lower(std::string s) {
  for (auto &c : s) c = tolower((unsigned char)c);
  return s;
}

// ---------------------------------------------------------------- Werte uebernehmen
static void store_json(const std::string &sat, SatType type, const std::string &mac_in, JsonObjectConst d, uint8_t via) {
  std::string mac = lower(mac_in);
  std::string k = dev_key(sat, type, mac);
  Lock l;
  Dev &x = s_devs[k];
  x.sat = sat;
  x.type = type;
  x.mac = mac;
  x.named = true;
  x.via |= via;
  x.rx_ms = millis();
  switch (type) {
    case SAT_T_TRUMA: sat_from_json(d, x.t); x.age_rx = x.t.age_s; break;
    case SAT_T_MOPEKA: sat_from_json(d, x.m); x.age_rx = x.m.age_s; break;
    case SAT_T_VICTRON: sat_from_json(d, x.v); x.age_rx = x.v.age_s; break;
    case SAT_T_BMS:
      if (!x.b) x.b = std::make_shared<BmsInfo>();
      sat_from_json(d, *x.b);
      x.age_rx = x.b->age_s;
      s_dev_ver++;
      break;
    case SAT_T_HEAT:
      if (!x.h) x.h = std::make_shared<TrumaHeatInfo>();
      sat_from_json(d, *x.h);
      x.age_rx = x.h->age_s;
      s_dev_ver++;
      break;
    case SAT_T_SENSOR:
    case SAT_T_SWITCH: {
      bool keep = x.pending_ms && millis() - x.pending_ms < 5000 && x.p.on != (d["on"] | false);
      bool on = x.p.on;
      SatPoint p;
      sat_from_json(d, p);
      p.id = mac;
      sat_point_parse(mac, p.kind, p.idx);
      if (p.name.empty()) p.name = point_default_name(p.kind, p.idx);
      x.p = p;
      if (keep) x.p.on = on;   // Befehl noch unterwegs: nicht zurueckspringen
      else x.pending_ms = 0;
      x.age_rx = x.p.age_s;
      break;
    }
    default: break;
  }
  if (!sat.empty()) {
    Node &n = s_nodes[sat];
    n.seen_ms = millis();
    n.via |= via;
    if (type == SAT_T_SWITCH && x.p.kind == SP_SWITCH) {
      n.sw_nonce = x.p.nonce;
      n.has_nonce = true;
    }
  }
  s_ver++;
}

static void remove_dev(const std::string &sat, SatType type, const std::string &mac) {
  Lock l;
  if (s_devs.erase(dev_key(sat, type, lower(mac)))) {
    s_ver++;
    if (type == SAT_T_BMS || type == SAT_T_HEAT) s_dev_ver++;
  }
}

static void store_info(const std::string &sat, JsonObjectConst d, uint8_t via) {
  Lock l;
  Node &n = s_nodes[sat];
  n.name = d["name"] | n.name.c_str();
  n.ip = d["ip"] | "";
  n.fw = d["fw"] | "";
  n.rssi = d["rssi"] | 0;
  if (d["ble"].is<const char *>()) n.ble = lower(d["ble"].as<const char *>());
  if (d["nonce"].is<uint32_t>()) {   // Befehls-Nonce (seit 0.2.27): auch ohne Schalter bekannt
    n.sw_nonce = d["nonce"].as<uint32_t>();
    n.has_nonce = true;
  }
  n.seen_ms = millis();
  n.via |= via;
  s_ver++;
}

// ---------------------------------------------------------------- MQTT
std::vector<std::string> panelsat_topics() { return {std::string(SAT_BASE) + "/+/#"}; }

bool panelsat_handle(const std::string &topic, const char *payload, size_t len) {
  static const std::string base = std::string(SAT_BASE) + "/";
  if (topic.compare(0, base.size(), base) != 0) return false;
  size_t a = topic.find('/', base.size());
  if (a == std::string::npos) return true;
  std::string sat = topic.substr(base.size(), a - base.size());
  std::string rest = topic.substr(a + 1);
  // Zusatzdisplays ("Display-…"): nur ihre Meldungen an ui_remote, sonst nicht als Satellit fuehren
  if (sat.rfind("Display-", 0) == 0) {
    if (rest.rfind("rd/", 0) == 0) ui_remote_mqtt_in(sat, rest, payload, len);
    return true;
  }
  if (rest == "online") {
    Lock l;
    Node &n = s_nodes[sat];
    n.mqtt_online = (len == 6 && !memcmp(payload, "online", 6)) ? 1 : 0;
    n.via |= VIA_MQTT;
    if (n.mqtt_online) n.seen_ms = millis();
    s_ver++;
    return true;
  }
  if (rest == "cmd" || rest.find("/set") != std::string::npos) return true;   // eigene Befehle
  JsonDocument d;
  if (rest == "info") {
    if (len && !deserializeJson(d, payload, len)) store_info(sat, d.as<JsonObjectConst>(), VIA_MQTT);
    return true;
  }
  size_t b = rest.find('/');
  SatType type;
  if (b == std::string::npos || !type_of(rest.substr(0, b), type)) return true;
  std::string mac = rest.substr(b + 1);
  if (!len) {
    remove_dev(sat, type, mac);
    return true;
  }
  if (deserializeJson(d, payload, len)) return true;
  store_json(sat, type, mac, d.as<JsonObjectConst>(), VIA_MQTT);
  return true;
}

// ---------------------------------------------------------------- UDP
static void udp_task(void *) {
  int sock = -1;
  char *buf = (char *)heap_caps_malloc(1500, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf) buf = (char *)malloc(1500);
  for (;;) {
    if (sock < 0) {
      sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
      if (sock >= 0) {
        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(SAT_UDP_PORT);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(sock, (sockaddr *)&addr, sizeof(addr)) < 0) {
          close(sock);
          sock = -1;
        } else {
          log_i("Satelliten: UDP-Empfang auf Port %d", SAT_UDP_PORT);
        }
      }
      if (sock < 0) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        continue;
      }
    }
    sockaddr_in from = {};
    socklen_t flen = sizeof(from);
    int n = recvfrom(sock, buf, 1499, 0, (sockaddr *)&from, &flen);
    if (n <= 0) {
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    JsonDocument d;
    if (deserializeJson(d, buf, n)) continue;
    std::string sat = d["sat"] | "";
    std::string type = d["type"] | "";
    if (sat.empty() || sat.rfind("Display-", 0) == 0) continue;   // Zusatzdisplays laufen ueber ui_remote
    // Absender = IP des Satelliten: sofort schaltbar, nicht erst mit dem naechsten Info-Paket (bis 30 s). Die
    // Bluetooth-MAC (Ziel der Schaltbefehle) steckt in der Standard-Kennung "Satellite-<MAC>".
    {
      char ipb[16];
      inet_ntoa_r(from.sin_addr, ipb, sizeof(ipb));
      Lock l;
      Node &nd = s_nodes[sat];
      if (nd.ip != ipb) nd.ip = ipb;
      if (nd.ble.empty() && sat.rfind("Satellite-", 0) == 0 && sat.size() == 22) {
        std::string m;
        for (int i = 0; i < 12; i++) {
          if (i && i % 2 == 0) m += ':';
          m += (char)tolower((unsigned char)sat[10 + i]);
        }
        nd.ble = m;
      }
    }
    if (type == "info") {
      store_info(sat, d["d"].as<JsonObjectConst>(), VIA_UDP);
      continue;
    }
    SatType t;
    std::string mac = d["mac"] | "";
    if (!type_of(type, t) || mac.empty()) continue;
    {
      Lock l;
      Node &nd = s_nodes[sat];
      if (d["name"].is<const char *>()) nd.name = d["name"].as<const char *>();
    }
    store_json(sat, t, mac, d["d"].as<JsonObjectConst>(), VIA_UDP);
  }
}

// ---------------------------------------------------------------- RS485 (Kabel): Zeilen im UDP-Format, aus rs485.cpp
void panelsat_rs485_feed(JsonObjectConst d) {
  std::string sat = d["sat"] | "";
  std::string type = d["type"] | "";
  if (sat.empty() || !s_mtx) return;
  if (type == "info") {
    store_info(sat, d["d"].as<JsonObjectConst>(), VIA_RS485);
    return;
  }
  SatType t;
  std::string mac = d["mac"] | "";
  if (!type_of(type, t) || mac.empty()) return;
  {
    Lock l;
    Node &nd = s_nodes[sat];
    if (d["name"].is<const char *>()) nd.name = d["name"].as<const char *>();
  }
  store_json(sat, t, mac, d["d"].as<JsonObjectConst>(), VIA_RS485);
}

// ---------------------------------------------------------------- Bluetooth
bool panelsat_on_adv(const std::string &sender, const uint8_t *md, size_t len, int rssi) {
  SatType type;
  std::string mac;
  TrumaInfo t;
  MopekaInfo m;
  VictronInfo v;
  SatPoint sp;
  uint8_t key[16];
  {
    Lock l;
    memcpy(key, s_key, 16);
  }
  // falsches Passwort: Pruefsumme passt nicht, Paket wird verworfen
  if (!sat_adv_decode(md, len, key, sender, type, mac, t, m, v, sp)) return false;
  std::string id = sat_ble_name(sender);
  std::string k = dev_key(id, type, mac);
  Lock l;
  if (std::find(s_known.begin(), s_known.end(), id) == s_known.end()) {   // neu: automatisch aufnehmen
    s_known.push_back(id);
    save_known();
    log_i("Satelliten: %s per Bluetooth aufgenommen", id.c_str());
  }
  Node &n = s_nodes[id];
  if (n.name.empty()) n.name = id;
  n.seen_ms = millis();
  n.via |= VIA_BLE;
  n.ble = sender;
  Dev &x = s_devs[k];
  if (x.sat.empty()) x.sat = id;
  // Bluetooth bringt keine Namen mit: bekannte Namen behalten
  std::string name = x.named ? (type == SAT_T_TRUMA ? x.t.name : type == SAT_T_MOPEKA ? x.m.name : is_point(type) ? x.p.name : x.v.name) : "";
  x.type = type;
  x.mac = mac;
  x.via |= VIA_BLE;
  x.rx_ms = millis();
  switch (type) {
    case SAT_T_TRUMA:
      t.name = name.empty() ? tr("Gasflasche") : name;
      x.t = t;
      x.age_rx = t.age_s;
      break;
    case SAT_T_MOPEKA:
      m.name = name.empty() ? tr("Tank") : name;
      m.rssi = rssi;
      if (x.named) {   // Groesse/Modell aus MQTT/UDP behalten
        m.capacity = x.m.capacity;
        m.model_text = x.m.model_text;
        m.tank = x.m.tank;
      }
      x.m = m;
      x.age_rx = m.age_s;
      break;
    case SAT_T_VICTRON:
      v.name = name.empty() ? victron_kind_text(v.kind) : name;
      v.rssi = rssi;
      x.v = v;
      x.age_rx = v.age_s;
      break;
    case SAT_T_SENSOR:
    case SAT_T_SWITCH: {
      sp.name = name.empty() ? point_default_name(sp.kind, sp.idx) : name;
      if (x.named && !x.p.unit.empty()) sp.unit = x.p.unit;   // eigene Einheit aus MQTT/UDP behalten
      bool keep = x.pending_ms && millis() - x.pending_ms < 5000 && x.p.on != sp.on;
      bool on = x.p.on;
      if (sp.kind == SP_SWITCH && sp.bri < 0 && x.p.bri >= 0) {   // aeltere Satelliten: Paket ohne Helligkeit/Farbe
        sp.bri = x.p.bri;
        sp.lt = x.p.lt;
        sp.hue = x.p.hue;
        sp.hsat = x.p.hsat;
        sp.ct = x.p.ct;
      }
      if (isnan(sp.sc_cap) && !isnan(x.p.sc_cap)) {   // Waagen-Daten kommen nur per MQTT/UDP: behalten
        sp.sc_cap = x.p.sc_cap;
        sp.sc_tare = x.p.sc_tare;
        sp.sc_kg = x.p.sc_kg;
        sp.sc_tot = x.p.sc_tot;
        sp.sc_day = x.p.sc_day;
        sp.sc_yday = x.p.sc_yday;
        sp.sc_rate = x.p.sc_rate;
        sp.sc_cal = x.p.sc_cal;
        sp.sc_kind = x.p.sc_kind;
      }
      x.p = sp;
      if (keep) x.p.on = on;
      else x.pending_ms = 0;
      x.age_rx = sp.age_s;
      break;
    }
    default:
      break;
  }
  s_ver++;
  return true;
}

// ---------------------------------------------------------------- Abfragen
static int32_t age_now(const Dev &x) {
  if (x.age_rx < 0) return -1;
  return x.age_rx + (int32_t)((millis() - x.rx_ms) / 1000);
}

static std::string node_name(const std::string &sat) {
  auto it = s_nodes.find(sat);
  if (it == s_nodes.end() || it->second.name.empty()) return sat.empty() ? std::string(tr("Satellit")) : sat;
  return it->second.name;
}

static bool node_offline(const Dev &x) {
  if (x.sat.empty()) return false;
  if (x.via == VIA_RS485) return !rs485_sat_online(x.sat);   // nur am Kabel: antwortet er noch?
  auto it = s_nodes.find(x.sat);
  return it != s_nodes.end() && it->second.mqtt_online == 0 && !(x.via & (VIA_UDP | VIA_BLE));
}

static TrumaInfo truma_of(const Dev &x) {
  TrumaInfo t = x.t;
  t.key = TRUMA_KEY_PREFIX + x.mac;
  t.mac = x.mac;
  t.age_s = age_now(x);
  if (node_offline(x)) t.status = tr(TXT_SAT_OFFLINE);
  return t;
}
static MopekaInfo mopeka_of(const Dev &x) {
  MopekaInfo m = x.m;
  m.key = MOPEKA_KEY_PREFIX + x.mac;
  m.mac = x.mac;
  m.age_s = age_now(x);
  if (node_offline(x)) m.status = tr(TXT_SAT_OFFLINE);
  return m;
}
static VictronInfo victron_of(const Dev &x) {
  VictronInfo v = x.v;
  v.key = VICTRON_KEY_PREFIX + x.mac;
  v.mac = x.mac;
  // Alter = seit dem letzten Paket des Satelliten (Victron sendet laufend, die Kachel wird danach "kein Empfang")
  v.age_s = age_now(x);
  if (node_offline(x)) {
    v.status = tr(TXT_SAT_OFFLINE);
    v.age_s = 9999;
  }
  return v;
}

template <class F>
static bool find(const std::string &prefix, SatType type, const std::string &key, F fn) {
  if (key.compare(0, prefix.size(), prefix) != 0) return false;
  Lock l;
  auto it = s_devs.find(std::string(type_name(type)) + "/" + key.substr(prefix.size()));
  if (it == s_devs.end()) return false;
  fn(it->second);
  return true;
}

bool panelsat_truma_get(const std::string &key, TrumaInfo &out) {
  return find(TRUMA_KEY_PREFIX, SAT_T_TRUMA, key, [&](const Dev &x) { out = truma_of(x); });
}
bool panelsat_mopeka_get(const std::string &key, MopekaInfo &out) {
  return find(MOPEKA_KEY_PREFIX, SAT_T_MOPEKA, key, [&](const Dev &x) { out = mopeka_of(x); });
}
// ---- SmartShunt-Satellit: Punkte analog51 … analog60 (sat_shunt.h SHUNT_IDX_BASE) als Batteriewaechter-Kachel
// 51 V, 52 A, 53 W, 54 SOC %, 55 verbraucht Ah, 56 Restzeit h. Schluessel "satshunt:<satellit>". (unter Lock)
static const Dev *shunt_point(const std::string &sat, int idx) {
  auto it = s_devs.find("point/" + sat + "/analog" + std::to_string(idx));
  return it == s_devs.end() ? nullptr : &it->second;
}
static bool shunt_of(const std::string &sat, VictronInfo &v) {
  const Dev *pv = shunt_point(sat, 51), *pi = shunt_point(sat, 52), *ps = shunt_point(sat, 54);
  if (!pv || !pi || !ps || pv->p.unit != "V" || pi->p.unit != "A") return false;   // kein SmartShunt
  auto val = [&](int idx) -> float {
    const Dev *x = shunt_point(sat, idx);
    return x && x->p.ok ? x->p.value : NAN;
  };
  v = VictronInfo();
  v.key = SATSHUNT_KEY_PREFIX + sat;
  v.mac = sat;
  v.name = node_name(sat);
  v.kind = VIC_SHUNT;
  v.record = 0x02;
  v.has = pv->p.ok;
  v.bat_v = val(51);
  v.bat_i = val(52);
  v.power_w = val(53);
  v.soc = val(54);
  v.consumed_ah = val(55);
  float ttg = val(56);
  v.remaining_min = isnan(ttg) ? -1 : (int)lroundf(ttg * 60);
  v.aux_mode = 3;
  v.age_s = age_now(*pv);
  v.status = ps->p.status.empty() ? std::string("OK") : ps->p.status;   // Alarm bzw. "SOC unbekannt"
  v.alarm = ps->p.ok && !ps->p.status.empty() ? 1 : 0;
  if (node_offline(*pv)) {
    v.status = tr(TXT_SAT_OFFLINE);
    v.age_s = 9999;
  }
  return true;
}

static bool sat_victron_get_raw(const std::string &key, VictronInfo &out) {
  if (key.rfind(SATSHUNT_KEY_PREFIX, 0) == 0) {
    Lock l;
    return shunt_of(key.substr(strlen(SATSHUNT_KEY_PREFIX)), out);
  }
  return find(VICTRON_KEY_PREFIX, SAT_T_VICTRON, key, [&](const Dev &x) { out = victron_of(x); });
}

std::vector<TrumaInfo> panelsat_truma_list() {
  std::vector<TrumaInfo> r;
  Lock l;
  for (auto &e : s_devs)
    if (e.second.type == SAT_T_TRUMA) r.push_back(truma_of(e.second));
  return r;
}
std::vector<MopekaInfo> panelsat_mopeka_list() {
  std::vector<MopekaInfo> r;
  Lock l;
  for (auto &e : s_devs)
    if (e.second.type == SAT_T_MOPEKA) r.push_back(mopeka_of(e.second));
  return r;
}
static std::vector<VictronInfo> sat_victron_list_raw() {
  std::vector<VictronInfo> r;
  Lock l;
  for (auto &e : s_devs)
    if (e.second.type == SAT_T_VICTRON) r.push_back(victron_of(e.second));
  // SmartShunt-Satelliten (einer je Satellit, erkannt an Punkt analog51 = Spannung)
  for (auto &e : s_devs) {
    if (e.second.type != SAT_T_SENSOR || e.second.mac != "analog51") continue;
    VictronInfo v;
    if (shunt_of(e.second.sat, v)) r.push_back(v);
  }
  return r;
}

static const Dev *dev_of_key(const std::string &key) {
  std::string k;
  if (panelsat_is_point_key(key)) k = "point/" + key.substr(strlen(SATIO_KEY_PREFIX));
  else if (truma_is_key(key)) k = "truma/" + key.substr(strlen(TRUMA_KEY_PREFIX));
  else if (mopeka_is_key(key)) k = "mopeka/" + key.substr(strlen(MOPEKA_KEY_PREFIX));
  else if (key.rfind(VICTRON_KEY_PREFIX, 0) == 0) k = "victron/" + key.substr(strlen(VICTRON_KEY_PREFIX));
  else if (key.rfind(SATSHUNT_KEY_PREFIX, 0) == 0) k = "point/" + key.substr(strlen(SATSHUNT_KEY_PREFIX)) + "/analog51";
  else if (key.rfind(BMS_KEY_PREFIX, 0) == 0) k = "bms/" + lower(key.substr(strlen(BMS_KEY_PREFIX)));
  else if (key.rfind(TRUMA_HEAT_SAT_PREFIX, 0) == 0) k = "heat/" + key.substr(strlen(TRUMA_HEAT_SAT_PREFIX));
  else return nullptr;
  auto it = s_devs.find(k);
  return it == s_devs.end() ? nullptr : &it->second;
}

std::string panelsat_sat_of(const std::string &key) {
  Lock l;
  const Dev *x = dev_of_key(key);
  return x ? (x->sat.empty() ? std::string("?") : x->sat) : "";
}

static std::string sat_via_text_raw(const std::string &key) {
  Lock l;
  const Dev *x = dev_of_key(key);
  if (!x) return "";
  std::string via;
  if (x->via & VIA_MQTT) via += "MQTT";
  if (x->via & VIA_UDP) via += via.empty() ? "UDP" : ", UDP";
  if (x->via & VIA_BLE) via += via.empty() ? "Bluetooth" : ", Bluetooth";
  if (x->via & VIA_RS485) via += via.empty() ? "RS485" : ", RS485";
  return node_name(x->sat) + " (" + via + ")";
}

bool panelsat_measure(const std::string &key) {
  std::string sat, mac;
  {
    Lock l;
    const Dev *x = dev_of_key(key);
    if (!x || x->sat.empty() || x->type != SAT_T_TRUMA) return false;
    auto it = s_nodes.find(x->sat);
    if (it == s_nodes.end() || it->second.mqtt_online != 1) return false;
    sat = x->sat;
    mac = x->mac;
  }
  z2m_publish(std::string(SAT_BASE) + "/" + sat + "/cmd", "{\"measure\":\"" + mac + "\"}");
  return true;
}

static SatPoint point_of(const Dev &x) {
  SatPoint p = x.p;
  p.sat = x.sat;
  p.key = SATIO_KEY_PREFIX + x.sat + "/" + x.mac;
  p.age_s = age_now(x);
  if (node_offline(x)) {
    p.status = tr(TXT_SAT_OFFLINE);
    p.ok = false;
  }
  return p;
}

static std::vector<SatPoint> sat_point_list_raw() {
  std::vector<SatPoint> r;
  Lock l;
  for (auto &e : s_devs)
    if (is_point(e.second.type)) r.push_back(point_of(e.second));
  return r;
}

static bool sat_point_get_raw(const std::string &key, SatPoint &out) {
  if (!panelsat_is_point_key(key)) return false;
  Lock l;
  const Dev *x = dev_of_key(key);
  if (!x || !is_point(x->type)) return false;
  out = point_of(*x);
  return true;
}

// Schaltbefehl per Bluetooth: 3 s lang ein verschluesseltes Werbepaket senden
[[maybe_unused]] static void ble_send(const uint8_t *md, size_t len) {
  if (!truma_ble_init()) return;   // Bluetooth am Panel aus: nicht per Funk schalten
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  adv->stop();
  NimBLEAdvertisementData d;
  d.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  d.setManufacturerData(md, len);
  adv->setAdvertisementData(d);
  adv->setConnectableMode(BLE_GAP_CONN_MODE_NON);
  adv->setMinInterval(32);   // 20 ms
  adv->setMaxInterval(48);   // 30 ms
  adv->start(3000);
}

static bool udp_send_to(const std::string &ip, const uint8_t *md, size_t len) {
  int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock < 0) return false;
  sockaddr_in a = {};
  a.sin_family = AF_INET;
  a.sin_port = htons(SAT_UDP_PORT);
  bool ok = inet_aton(ip.c_str(), &a.sin_addr) && sendto(sock, md, len, 0, (sockaddr *)&a, sizeof(a)) == (int)len;
  close(sock);
  return ok;
}

static uint16_t s_cmd_counter = (uint16_t)esp_random();   // Zaehler verschluesselter Befehle (Schalten und Farbe)

// val: 0 aus, 1 an, SAT_VAL_BRI0 + Helligkeit 0..100 (Dimmer)
static bool sat_set_raw(const std::string &key, uint8_t val, std::string *err) {
  uint16_t &counter = s_cmd_counter;
  std::string sat, pid, ip, ble;
  uint8_t key16[16];
  uint32_t nonce;
  uint8_t idx;
  int via = 0;   // Bits: 1 MQTT, 2 UDP, 4 RS485
  bool dim = val >= SAT_VAL_BRI0;
  int bri = dim ? std::min(100, (int)val - SAT_VAL_BRI0) : 0;
  bool on = dim ? bri > 0 : val == 1;
  {
    Lock l;
    const Dev *x = dev_of_key(key);
    if (!x || x->type != SAT_T_SWITCH) {
      if (err) *err = tr("Schalter nicht gefunden.");
      return false;
    }
    auto it = s_nodes.find(x->sat);
    if (it == s_nodes.end()) {
      if (err) *err = tr("Satellit unbekannt.");
      return false;
    }
    if (dim && x->p.bri < 0) {
      if (err) *err = tr("Dieser Schalter ist nicht dimmbar.");
      return false;
    }
    const Node &n = it->second;
    sat = x->sat;
    pid = x->mac;
    idx = x->p.idx;
    nonce = n.has_nonce ? n.sw_nonce : x->p.nonce;
    ip = n.ip;
    ble = n.ble;
    memcpy(key16, s_key, 16);
    // Weg waehlen: MQTT (mit Broker) > UDP (WLAN). Bluetooth als Datenweg ist entfallen (zu langsam).
    // Mit Broker per MQTT; schickt der Satellit auch per UDP, den Befehl ZUSAETZLICH per UDP: die "online"-Meldung auf
    // dem Broker kann veraltet sein (Satellit hat MQTT abgeschaltet), dann kam bisher nichts an. Doppelt ausgefuehrt
    // wird nichts (MQTT: fester Zustand, UDP: Nonce nach der ersten Schaltung verbraucht).
    if (n.mqtt_online == 1 && z2m_connected()) via |= 1;
    if ((x->via & VIA_UDP) && !ip.empty() && !ble.empty()) via |= 2;
    if ((x->via & VIA_RS485) && rs485_sat_online(sat)) via |= 4;
  }
  // Am Kabel (RS485) mit Quittung und Wiederholung – dann nichts doppelt ueber Funk schicken
  if (via & 4) {
    std::string cmd = "{\"switch\":\"" + pid + "\"," + (dim ? "\"bri\":" + std::to_string(bri) : std::string(on ? "\"on\":true" : "\"on\":false")) + "}";
    if (rs485_sat_cmd(sat, cmd)) via = 4;
    else via &= ~4;
  }
  if (!via) {
    if (err) *err = tr("Der Satellit ist gerade nicht erreichbar.");
    return false;
  }
  if (via & 1) {
    if (dim) z2m_publish(std::string(SAT_BASE) + "/" + sat + "/cmd", "{\"switch\":\"" + pid + "\",\"bri\":" + std::to_string(bri) + "}");
    else z2m_publish(std::string(SAT_BASE) + "/" + sat + "/switch/" + pid + "/set", on ? "ON" : "OFF");
  }
  if (via & 2) {
    uint8_t md[20];
    size_t len = sat_cmd_seal(md, sizeof(md), key16, ble, ++counter, SP_SWITCH, idx, val, nonce);
    bool sent = len > 0;
    if (sent) sent = udp_send_to(ip, md, len);
    // UDP kann verloren gehen: kurz danach nochmal (der Satellit fuehrt es nur einmal aus - danach ist die Nonce verbraucht)
    if (sent) {
      vTaskDelay(pdMS_TO_TICKS(40));
      udp_send_to(ip, md, len);
    }
    if (!sent && !(via & 1)) {
      if (err) *err = tr("Senden fehlgeschlagen.");
      return false;
    }
  }
  Lock l;
  auto it = s_devs.find("point/" + sat + "/" + pid);
  if (it != s_devs.end()) {
    it->second.p.on = on;   // sofort anzeigen, der Satellit bestaetigt
    if (dim && bri > 0) it->second.p.bri = (int8_t)bri;
    it->second.pending_ms = millis();
  }
  s_ver++;
  return true;
}

static bool sat_switch_raw(const std::string &key, bool on, std::string *err) { return sat_set_raw(key, on ? 1 : 0, err); }
static bool sat_dim_raw(const std::string &key, int pct, std::string *err) {
  return sat_set_raw(key, (uint8_t)(SAT_VAL_BRI0 + std::max(0, std::min(100, pct))), err);
}

// Farblicht: Farbe (hue/sat) oder Farbtemperatur (ct in Mired); schaltet ein. Wege wie sat_set_raw.
static bool sat_light_raw(const std::string &key, int hue, int sat, int ct, std::string *err) {
  std::string sat_id, pid, ip, ble;
  uint8_t key16[16];
  uint32_t nonce;
  uint8_t idx;
  int via = 0;
  {
    Lock l;
    const Dev *x = dev_of_key(key);
    if (!x || x->type != SAT_T_SWITCH) {
      if (err) *err = tr("Schalter nicht gefunden.");
      return false;
    }
    if (x->p.lt < SAT_LT_CCT || (x->p.lt == SAT_LT_CCT) != (ct > 0)) {
      if (err) *err = tr("Dieses Licht kann das nicht.");
      return false;
    }
    auto it = s_nodes.find(x->sat);
    if (it == s_nodes.end()) {
      if (err) *err = tr("Satellit unbekannt.");
      return false;
    }
    const Node &n = it->second;
    sat_id = x->sat;
    pid = x->mac;
    idx = x->p.idx;
    nonce = n.has_nonce ? n.sw_nonce : x->p.nonce;
    ip = n.ip;
    ble = n.ble;
    memcpy(key16, s_key, 16);
    if (n.mqtt_online == 1 && z2m_connected()) via |= 1;
    if ((x->via & VIA_UDP) && !ip.empty() && !ble.empty()) via |= 2;
    if ((x->via & VIA_RS485) && rs485_sat_online(sat_id)) via |= 4;
  }
  hue = std::max(0, hue) % 360;
  sat = std::max(0, std::min(100, sat));
  std::string cmd = "{\"switch\":\"" + pid + "\"," +
                    (ct > 0 ? "\"ct\":" + std::to_string(ct) : "\"hs\":[" + std::to_string(hue) + "," + std::to_string(sat) + "]") + "}";
  if (via & 4) {
    if (rs485_sat_cmd(sat_id, cmd)) via = 4;
    else via &= ~4;
  }
  if (!via) {
    if (err) *err = tr("Der Satellit ist gerade nicht erreichbar.");
    return false;
  }
  if (via & 1) z2m_publish(std::string(SAT_BASE) + "/" + sat_id + "/cmd", cmd);
  if (via & 2) {
    uint8_t md[SAT_CMD_LIGHT_LEN];
    size_t len = sat_cmd_seal_light(md, sizeof(md), key16, ble, ++s_cmd_counter, SP_SWITCH, idx, ct > 0 ? -1 : hue,
                                    ct > 0 ? -1 : sat, ct, nonce);
    bool sent = len > 0 && udp_send_to(ip, md, len);
    if (sent) {
      vTaskDelay(pdMS_TO_TICKS(40));
      udp_send_to(ip, md, len);
    }
    if (!sent && !(via & 1)) {
      if (err) *err = tr("Senden fehlgeschlagen.");
      return false;
    }
  }
  Lock l;
  auto it = s_devs.find("point/" + sat_id + "/" + pid);
  if (it != s_devs.end()) {
    SatPoint &p = it->second.p;
    p.on = true;   // sofort anzeigen, der Satellit bestaetigt
    if (ct > 0) p.ct = (int16_t)ct;
    else {
      p.hue = (int16_t)hue;
      p.hsat = (int8_t)sat;
    }
    it->second.pending_ms = millis();
  }
  s_ver++;
  return true;
}

// ---------------------------------------------------------------- Akku-Modul und Heizungen der Satelliten
static BmsInfo bms_of(const Dev &x) {
  BmsInfo b = *x.b;
  b.key = BMS_KEY_PREFIX + x.mac;
  b.mac = x.mac;
  b.age_s = age_now(x);
  b.sat = node_name(x.sat);
  if (node_offline(x)) {
    b.status = tr(TXT_SAT_OFFLINE);
    b.connected = false;
    b.age_s = 9999;
  }
  return b;
}
static TrumaHeatInfo heat_of(const Dev &x) {
  TrumaHeatInfo h = *x.h;
  h.key = TRUMA_HEAT_SAT_PREFIX + x.sat + "/" + x.mac;
  h.age_s = age_now(x);
  h.sat = node_name(x.sat);
  if (node_offline(x)) {
    h.status = tr(TXT_SAT_OFFLINE);
    h.connected = false;
  }
  return h;
}

std::vector<BmsInfo> panelsat_bms_list() {
  std::vector<BmsInfo> r;
  if (!s_mtx) return r;
  Lock l;
  for (auto &e : s_devs)
    if (e.second.type == SAT_T_BMS && e.second.b) r.push_back(bms_of(e.second));
  return r;
}
bool panelsat_bms_get(const std::string &key, BmsInfo &out) {
  if (!s_mtx || key.rfind(BMS_KEY_PREFIX, 0) != 0) return false;
  Lock l;
  const Dev *x = dev_of_key(key);
  if (!x || x->type != SAT_T_BMS || !x->b) return false;
  out = bms_of(*x);
  return true;
}
std::vector<TrumaHeatInfo> panelsat_heat_list() {
  std::vector<TrumaHeatInfo> r;
  if (!s_mtx) return r;
  Lock l;
  for (auto &e : s_devs)
    if (e.second.type == SAT_T_HEAT && e.second.h) r.push_back(heat_of(e.second));
  return r;
}
bool panelsat_heat_get(const std::string &key, TrumaHeatInfo &out) {
  if (!s_mtx || key.rfind(TRUMA_HEAT_SAT_PREFIX, 0) != 0) return false;
  Lock l;
  const Dev *x = dev_of_key(key);
  if (!x || x->type != SAT_T_HEAT || !x->h) return false;
  out = heat_of(*x);
  return true;
}
uint32_t panelsat_dev_version() { return s_dev_ver; }

// Geraete-Befehl an den Satelliten, der das Geraet liefert. Wege wie beim Schalten: RS485 mit Quittung, sonst MQTT
// und/oder UDP (verschluesselt mit der Befehls-Nonce des Satelliten).
bool panelsat_dev_cmd(const std::string &key, const std::string &fields, std::string *err) {
  std::string sat, ip, ble, json;
  uint8_t key16[16];
  uint32_t nonce = 0;
  bool has_nonce = false;
  int via = 0;   // Bits: 1 MQTT, 2 UDP, 4 RS485
  if (!s_mtx) return false;
  {
    Lock l;
    const Dev *x = dev_of_key(key);
    if (!x || (x->type != SAT_T_BMS && x->type != SAT_T_HEAT && x->type != SAT_T_SENSOR) || x->sat.empty()) {
      if (err) *err = tr("Gerät nicht gefunden.");
      return false;
    }
    auto it = s_nodes.find(x->sat);
    if (it == s_nodes.end()) {
      if (err) *err = tr("Satellit unbekannt.");
      return false;
    }
    const Node &n = it->second;
    sat = x->sat;
    ip = n.ip;
    ble = n.ble;
    nonce = n.sw_nonce;
    has_nonce = n.has_nonce;
    memcpy(key16, s_key, 16);
    json = std::string("{\"dev\":\"") + (x->type == SAT_T_BMS ? "bms" : x->type == SAT_T_SENSOR ? "sens" : "heat") + "\",\"id\":\"" +
           x->mac + "\"," + fields + "}";
    if (n.mqtt_online == 1 && z2m_connected()) via |= 1;
    if ((x->via & VIA_UDP) && !ip.empty() && !ble.empty() && has_nonce) via |= 2;
    if ((x->via & VIA_RS485) && rs485_sat_online(sat)) via |= 4;
  }
  if (json.size() > SAT_CMD_JSON_MAX) {
    if (err) *err = tr("Befehl zu lang.");
    return false;
  }
  if (via & 4) {
    if (rs485_sat_cmd(sat, json)) via = 4;
    else via &= ~4;
  }
  if (!via) {
    if (err) *err = tr("Der Satellit ist gerade nicht erreichbar.");
    return false;
  }
  if (via & 1) z2m_publish(std::string(SAT_BASE) + "/" + sat + "/cmd", json);
  if (via & 2) {
    uint8_t md[16 + SAT_CMD_JSON_MAX];
    size_t len = sat_cmd_seal_json(md, sizeof(md), key16, ble, ++s_cmd_counter, json, nonce);
    bool sent = len > 0 && udp_send_to(ip, md, len);
    if (sent) {   // UDP kann verloren gehen: kurz danach nochmal (wirkt nur einmal – die Nonce ist dann verbraucht)
      vTaskDelay(pdMS_TO_TICKS(40));
      udp_send_to(ip, md, len);
    }
    if (!sent && !(via & 1)) {
      if (err) *err = tr("Senden fehlgeschlagen.");
      return false;
    }
  }
  log_i("Satellit %s: Geraete-Befehl %s", sat.c_str(), json.c_str());
  return true;
}

void panelsat_forget(const std::string &id) {
  rs485_sat_forget(id);
  Lock l;
  s_nodes.erase(id);
  auto kn = std::find(s_known.begin(), s_known.end(), id);
  if (kn != s_known.end()) {
    s_known.erase(kn);
    save_known();
  }
  for (auto it = s_devs.begin(); it != s_devs.end();) {
    if (it->second.sat == id) it = s_devs.erase(it);
    else ++it;
  }
  s_ver++;
  s_dev_ver++;
}

std::vector<SatNode> panelsat_nodes() {
  std::vector<SatNode> r;
  Lock l;
  uint32_t now = millis();
  for (auto &e : s_nodes) {
    SatNode n;
    n.id = e.first;
    n.name = e.second.name.empty() ? e.first : e.second.name;
    n.ip = e.second.ip;
    n.fw = e.second.fw;
    n.rssi = e.second.rssi;
    n.via = e.second.via;
    n.age_s = e.second.seen_ms ? (int32_t)((now - e.second.seen_ms) / 1000) : -1;
    n.online = e.second.mqtt_online == 1 || (e.second.seen_ms && now - e.second.seen_ms < NODE_STALE_MS);
    if (e.second.via == VIA_RS485) n.online = rs485_sat_online(e.first);   // nur am Kabel: sofort wissen, ob er antwortet
    for (auto &d : s_devs)
      if (d.second.sat == e.first) n.devices++;
    r.push_back(n);
  }
  return r;
}

static uint32_t sat_version_raw() { return s_ver; }

// Uhrzeit + Zeitzone an alle Satelliten (sie haben sonst keine Uhr): alle 5 min und sofort, wenn ein neuer Satellit
// auftaucht. UDP an jede bekannte IP, MQTT <base>/time (nicht gespeichert), RS485 als Geraete-Befehl.
void panelsat_time_tick() {
  static uint32_t s_last = 0;
  static size_t s_known_n = 0;
  if (!s_mtx) return;
  time_t t = time(nullptr);
  if (t < 1700000000) return;
  uint32_t now = millis();
  std::vector<std::string> ips, ids;
  {
    Lock l;
    if (s_last && now - s_last < 300000 && s_nodes.size() == s_known_n) return;
    s_known_n = s_nodes.size();
    for (auto &kv : s_nodes) {
      ids.push_back(kv.first);
      if (!kv.second.ip.empty() && std::find(ips.begin(), ips.end(), kv.second.ip) == ips.end()) ips.push_back(kv.second.ip);
    }
  }
  s_last = now;
  std::string tz = settings_copy().tz.c_str();
  if (tz.size() >= 64) tz.clear();
  char tm[16];
  snprintf(tm, sizeof(tm), "%lu", (unsigned long)t);
  std::string tail = std::string("\"tm\":") + tm + (tz.empty() ? std::string() : ",\"tz\":\"" + tz + "\"") + "}";
  std::string udp = "{\"t\":\"time\"," + tail;
  for (auto &ip : ips) udp_send_to(ip, (const uint8_t *)udp.data(), udp.size());
  if (z2m_connected()) z2m_publish(std::string(SAT_BASE) + "/time", udp);
  std::string rs = "{\"dev\":\"sys\",\"op\":\"time\"," + tail;
  for (auto &id : ids)
    if (rs485_sat_online(id)) rs485_sat_cmd(id, rs);
}

// Lebenszeichen fuer Satelliten mit Ausweich-WLAN (Betriebsart Netzwerk): alle 10 s ein UDP-Rundruf {"t":"hb","n":0|1}
// ins aktuelle Netz. Hoert ein Satellit ihn 60 s nicht, wechselt er ins andere Netz – so landen Panel und Satelliten
// immer im selben WLAN (das Panel entscheidet). Nur mit eingetragenem Ausweich-WLAN, sonst nichts.
void panelsat_hb_tick() {
#if WITH_WIFI2
  static uint32_t s_last = 0;
  uint32_t now = millis();
  if (s_last && now - s_last < 10000) return;
  if (net_mode() != NET_STA || !net_connected() || wifi2_ssid().isEmpty()) return;
  s_last = now;
  int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock < 0) return;
  int yes = 1;
  setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));
  sockaddr_in a = {};
  a.sin_family = AF_INET;
  a.sin_port = htons(SAT_UDP_PORT);
  a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
  char m[24];
  int n = snprintf(m, sizeof(m), "{\"t\":\"hb\",\"n\":%d}", net_on_wifi2() ? 1 : 0);
  sendto(sock, m, n, 0, (sockaddr *)&a, sizeof(a));
  close(sock);
#endif
}

void panelsat_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  load_config();
  // UDP nur mit WLAN (ohne WLAN kommt nichts an); gemessen < 2 KB Stack gebraucht
  if (net_mode() != NET_OFF) {
    // Stapel im PSRAM (intern bleibt nur der Verwaltungsblock): der Task schreibt nie ins Flash – er empfaengt nur
    // und legt Werte im RAM ab (save_known laeuft in anderen Tasks). Ohne PSRAM: intern wie bisher. Der Task endet nie.
    bool ok = false;
#if CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM
    ok = xTaskCreatePinnedToCoreWithCaps(udp_task, "panelsat", 3072, nullptr, 2, nullptr, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS;
#endif
    if (!ok) xTaskCreatePinnedToCore(udp_task, "panelsat", 3072, nullptr, 2, nullptr, 0);
  }
}

#else   // ---------------------------------------------------------------- ausgebaut

void panelsat_begin() {}
void panelsat_time_tick() {}
void panelsat_hb_tick() {}
static uint32_t sat_version_raw() { return 0; }
std::vector<std::string> panelsat_topics() { return {}; }
bool panelsat_handle(const std::string &, const char *, size_t) { return false; }
std::vector<SatNode> panelsat_nodes() { return {}; }
bool panelsat_truma_get(const std::string &, TrumaInfo &) { return false; }
bool panelsat_mopeka_get(const std::string &, MopekaInfo &) { return false; }
static bool sat_victron_get_raw(const std::string &, VictronInfo &) { return false; }
std::vector<TrumaInfo> panelsat_truma_list() { return {}; }
std::vector<MopekaInfo> panelsat_mopeka_list() { return {}; }
static std::vector<VictronInfo> sat_victron_list_raw() { return {}; }
std::string panelsat_sat_of(const std::string &) { return ""; }
static std::string sat_via_text_raw(const std::string &) { return ""; }
bool panelsat_measure(const std::string &) { return false; }
void panelsat_forget(const std::string &) {}
bool panelsat_on_adv(const std::string &, const uint8_t *, size_t, int) { return false; }
std::vector<BmsInfo> panelsat_bms_list() { return {}; }
bool panelsat_bms_get(const std::string &, BmsInfo &) { return false; }
std::vector<TrumaHeatInfo> panelsat_heat_list() { return {}; }
bool panelsat_heat_get(const std::string &, TrumaHeatInfo &) { return false; }
uint32_t panelsat_dev_version() { return 0; }
bool panelsat_dev_cmd(const std::string &, const std::string &, std::string *) { return false; }
std::string panelsat_password() { return ""; }
void panelsat_set_password(const std::string &) {}
static std::vector<SatPoint> sat_point_list_raw() { return {}; }
static bool sat_point_get_raw(const std::string &, SatPoint &) { return false; }
static bool sat_switch_raw(const std::string &, bool, std::string *) { return false; }
static bool sat_dim_raw(const std::string &, int, std::string *) { return false; }
static bool sat_light_raw(const std::string &, int, int, int, std::string *) { return false; }
void panelsat_rs485_feed(JsonObjectConst) {}

#endif

// ---------------------------------------------------------------- Hymer Connect direkt am Panel
// Die Werte der SCU erscheinen wie die Anschluesse eines Satelliten namens "Hymer": Schluessel "satio:Hymer/<punkt>".
#include "settings.h"
#include "i18n/i18n.h"

static const std::string &hy_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + HYMER_SAT_ID + "/";
  return p;
}
static bool hy_key(const std::string &k) { return hymer_enabled() && k.rfind(hy_prefix(), 0) == 0; }
static bool hy_on() { return hymer_enabled() && ble_proto_on(BLE_P_HYMER); }
static SatPoint hy_local(SatPoint p) {
  p.sat = HYMER_SAT_ID;
  p.key = hy_prefix() + p.id;
  return p;
}

// ---------------------------------------------------------------- Victron GX: Relais, Tanks, Temperaturen, Eingaenge
// Was am GX eingerichtet ist, erscheint wie die Anschluesse eines Satelliten "GX": Schluessel "satio:GX/<punkt>".
#define GX_SAT_ID "GX"
static const std::string &gx_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + GX_SAT_ID + "/";
  return p;
}
static bool gx_key(const std::string &k) { return cerbo_enabled() && k.rfind(gx_prefix(), 0) == 0; }
static bool gx_on() { return cerbo_enabled() && cerbo_configured(); }
static SatPoint gx_local(SatPoint p) {
  p.sat = GX_SAT_ID;
  p.key = gx_prefix() + p.id;
  return p;
}

// ---------------------------------------------------------------- MQTT-Discovery (ESPHome, Tasmota …)
// Schluessel "satio:MQTT/<punkt>"; Gruppe in der Geraeteliste = Name des Geraets (panelsat_via_text)
static const std::string &mq_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + MQD_SAT_ID + "/";
  return p;
}
static bool mq_key(const std::string &k) { return WITH_MQTT_DISCO && k.rfind(mq_prefix(), 0) == 0; }
static SatPoint mq_local(SatPoint p) {
  p.sat = MQD_SAT_ID;
  p.key = mq_prefix() + p.id;
  return p;
}
// Zigbee2MQTT-Geraete ausser Lampen/Schaltern (Sensoren, Rollos, Thermostate …): "satio:Zigbee2MQTT/<punkt>"
static const std::string &mz_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + MQD_Z2M_SAT_ID + "/";
  return p;
}
static bool mz_key(const std::string &k) { return WITH_MQTT_DISCO && k.rfind(mz_prefix(), 0) == 0; }
static SatPoint mz_local(SatPoint p) {
  p.sat = MQD_Z2M_SAT_ID;
  p.key = mz_prefix() + p.id;
  return p;
}
// Quelle eines MQTT-Schluessels (MQD_DISCO/MQD_Z2M), -1 = kein MQTT-Punkt, -2 = Punkt unlesbar
static int mq_parse(const std::string &key, SatPointKind &k, uint8_t &idx) {
  if (mq_key(key)) return sat_point_parse(key.substr(mq_prefix().size()), k, idx) ? MQD_DISCO : -2;
  if (mz_key(key)) return sat_point_parse(key.substr(mz_prefix().size()), k, idx) ? MQD_Z2M : -2;
  return -1;
}

// ---------------------------------------------------------------- Home Assistant (bereitgestellte Entitaeten)
static const std::string &ha_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + HA_SAT_ID + "/";
  return p;
}
static bool ha_key(const std::string &k) { return WITH_HA_LINK && k.rfind(ha_prefix(), 0) == 0; }
static SatPoint ha_local(SatPoint p) {
  p.sat = HA_SAT_ID;
  p.key = ha_prefix() + p.id;
  return p;
}

// ---------------------------------------------------------------- Hobby (HobbyConnect-Box bzw. CI-BUS am LSG)
// Werte wie die Anschluesse eines Satelliten "Hobby": Schluessel "satio:Hobby/<punkt>"; Bordbatterie "hobby:bat".
static const std::string &hb_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + HOBBY_SAT_ID + "/";
  return p;
}
static bool hb_key(const std::string &k) { return WITH_HOBBY && k.rfind(hb_prefix(), 0) == 0; }
static SatPoint hb_local(SatPoint p) {
  p.sat = HOBBY_SAT_ID;
  p.key = hb_prefix() + p.id;
  return p;
}

// ---------------------------------------------------------------- weitere Wertequellen (pt_ext.h)
// Schluessel "satio:<sat>/<punkt>" – die Quelle wird am Gruppennamen erkannt.
static const PtExt *px_of(const std::string &k, std::string *rest = nullptr) {
  const size_t pl = strlen(SATIO_KEY_PREFIX);
  if (k.rfind(SATIO_KEY_PREFIX, 0) != 0) return nullptr;
  for (auto *e : pt_ext_all()) {
    size_t n = strlen(e->sat);
    if (k.size() > pl + n && k.compare(pl, n, e->sat) == 0 && k[pl + n] == '/') {
      if (rest) *rest = k.substr(pl + n + 1);
      return e;
    }
  }
  return nullptr;
}
static SatPoint px_local(const PtExt *e, SatPoint p) {
  p.sat = e->sat;
  p.key = std::string(SATIO_KEY_PREFIX) + e->sat + "/" + p.id;
  return p;
}

// ---------------------------------------------------------------- RS485: Modbus-Relaisplatinen (rs485.cpp)
// Relais wie die Schalter eines Satelliten "RS485": Schluessel "satio:RS485/switch<n>".
static const std::string &rs_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + RS485_SAT_ID + "/";
  return p;
}
static bool rs_key(const std::string &k) { return WITH_RS485 && k.rfind(rs_prefix(), 0) == 0; }
static SatPoint rs_local(SatPoint p) {
  p.sat = RS485_SAT_ID;
  p.key = rs_prefix() + p.id;
  return p;
}

// ---------------------------------------------------------------- Waveshare 4.3B: Ein-/Ausgaenge an der Schraubklemme
// DI0/DI1 als Eingaenge ("satio:Klemme/input1"), DO0/DO1 als Schalter ("satio:Klemme/switch1") – wie ein Satellit.
// Die Eingaenge liest der CH422G ueber I2C: hoechstens alle 200 ms, damit Liste und Kacheln den Bus nicht dauernd belegen.
#define DIO_SAT_ID "Klemme"
static const std::string &dio_prefix() {
  static const std::string p = std::string(SATIO_KEY_PREFIX) + DIO_SAT_ID + "/";
  return p;
}
static bool dio_key(const std::string &k) { return BOARD_DIO && k.rfind(dio_prefix(), 0) == 0; }
#if BOARD_DIO
static volatile uint16_t s_dio_state = 0xFFFF;   // Bit 0/1 Eingang an, 4/5 nicht lesbar, 8/9 Ausgang ein
static volatile uint32_t s_dio_ver = 0, s_dio_t = 0;
static uint16_t dio_state() {
  uint32_t now = millis();
  if (s_dio_state == 0xFFFF || now - s_dio_t >= 200) {
    s_dio_t = now;
    uint16_t s = 0;
    for (int i = 0; i < board_dio_count(); i++) {
      int v = board_di_read(i);
      if (v > 0) s |= 1 << i;
      if (v < 0) s |= 1 << (4 + i);
      if (board_do_get(i)) s |= 1 << (8 + i);
    }
    if (s != s_dio_state) {
      s_dio_state = s;
      s_dio_ver = s_dio_ver + 1;
    }
  }
  return s_dio_state;
}
#endif
static std::vector<SatPoint> dio_points() {
  std::vector<SatPoint> r;
#if BOARD_DIO
  uint16_t s = dio_state();
  for (int i = 0; i < board_dio_count(); i++) {
    SatPoint p;
    p.kind = SP_INPUT;
    p.idx = (uint8_t)(i + 1);
    p.id = sat_point_id(SP_INPUT, p.idx);
    p.name = std::string(tr("Eingang")) + " DI" + std::to_string(i);
    p.cls = SC_ONOFF;
    bool bad = s & (1 << (4 + i));
    p.ok = !bad;
    p.on = !bad && (s & (1 << i));
    p.value = p.on ? 1 : 0;
    p.age_s = 0;
    if (bad) p.status = tr("nicht lesbar");
    p.sat = DIO_SAT_ID;
    p.key = dio_prefix() + p.id;
    r.push_back(p);
  }
  for (int i = 0; i < board_dio_count(); i++) {
    SatPoint p;
    p.kind = SP_SWITCH;
    p.idx = (uint8_t)(i + 1);
    p.id = sat_point_id(SP_SWITCH, p.idx);
    p.name = std::string(tr("Ausgang")) + " DO" + std::to_string(i);
    p.cls = SC_BINARY;
    p.ok = true;
    p.on = s & (1 << (8 + i));
    p.value = p.on ? 1 : 0;
    p.age_s = 0;
    p.sat = DIO_SAT_ID;
    p.key = dio_prefix() + p.id;
    r.push_back(p);
  }
#endif
  return r;
}
static uint32_t dio_version() {
#if BOARD_DIO
  dio_state();
  return s_dio_ver;
#else
  return 0;
#endif
}

bool panelsat_victron_get(const std::string &key, VictronInfo &out) {
  if (key == HOBBY_BAT_KEY) return hobby_battery(out);
#if WITH_VOTRONIC
  if (key.rfind("vot:", 0) == 0) return votronic_get(key, out);
#endif
#if WITH_LEVEL
  if (key == LEVEL_KEY) return level_get(key, out);
#endif
#if WITH_AUDIO
  if (key == AUDIO_KEY) return audio_get(key, out);
#endif
  return sat_victron_get_raw(key, out);
}

std::vector<VictronInfo> panelsat_victron_list() {
  std::vector<VictronInfo> r = sat_victron_list_raw();
  VictronInfo v;
  if (hobby_battery(v)) r.push_back(v);
  for (auto &x : votronic_list()) r.push_back(x);
  for (auto &x : level_list()) r.push_back(x);
  for (auto &x : audio_list()) r.push_back(x);
  return r;
}

uint32_t panelsat_version() {
  return sat_version_raw() + (hy_on() ? hymer_version() * 131 : 0) + (gx_on() ? cerbo_version() * 977 : 0) +
         hobby_version() * 7919 + votronic_version() * 15485863u + level_version() * 7727 + audio_version() * 6007 + mqd_version() * 104729 + ha_link_version() * 1299709 +
         rs485_version() * 611953 + dio_version() * 39916801u + pt_ext_version() * 2750159u;
}

std::vector<SatPoint> panelsat_point_list() {
  std::vector<SatPoint> r = sat_point_list_raw();
  if (hy_on())
    for (auto &p : hymer_points()) r.push_back(hy_local(p));
  if (gx_on())
    for (auto &p : cerbo_points()) r.push_back(gx_local(p));
  for (auto &p : hobby_points()) r.push_back(hb_local(p));
  for (auto &p : mqd_points(MQD_DISCO)) r.push_back(mq_local(p));
  for (auto &p : mqd_points(MQD_Z2M)) r.push_back(mz_local(p));
  for (auto &p : ha_link_points()) r.push_back(ha_local(p));
  for (auto &p : rs485_points()) r.push_back(rs_local(p));
  for (auto &p : dio_points()) r.push_back(p);
  for (auto *e : pt_ext_all())
    for (auto &p : e->points()) r.push_back(px_local(e, p));
  return r;
}

// Einzelabfrage eines Punkts: Die Quellen liefern nur ganze Listen. Beim Auffrischen der Kacheln wird je Kachel
// einmal gefragt – die Liste einer Quelle deshalb kurz merken (gleicher Versionsstand, hoechstens 500 ms alt),
// statt sie fuer jeden Punkt neu aufzubauen. Nur mit PSRAM; ohne (CYD) wie bisher jedes Mal neu.
namespace {
struct PtCache {
  std::vector<SatPoint> v;
  uint32_t ver = 0, ms = 0;
  bool ok = false;
};
PtCache s_pc[7];

template <class F, class L>
bool src_find(PtCache &c, uint32_t ver, F list, const std::string &key, const std::string &prefix, SatPoint &out, L local) {
  auto pick = [&](const std::vector<SatPoint> &v) {
    for (auto &p : v)
      if (key.compare(prefix.size(), std::string::npos, p.id) == 0) {
        out = local(p);
        return true;
      }
    return false;
  };
#if !WITH_SATELLITES
  (void)c;
  (void)ver;
  return pick(list());   // ohne Satelliten gibt es die Sperre nicht (Pruefbau)
#else
  if (!s_mtx || !psramFound()) return pick(list());
  uint32_t now = millis();
  {
    Lock l;
    if (c.ok && c.ver == ver && now - c.ms < 500) return pick(c.v);
  }
  std::vector<SatPoint> v = list();   // ohne Sperre holen (die Quelle nimmt ihre eigene)
  Lock l;
  c.v = std::move(v);
  c.ver = ver;
  c.ms = now;
  c.ok = true;
  return pick(c.v);
#endif
}
}   // namespace

bool panelsat_point_get(const std::string &key, SatPoint &out) {
  if (const PtExt *e = px_of(key)) {
    for (auto &p : e->points())
      if (px_local(e, p).key == key) {
        out = px_local(e, p);
        return true;
      }
    return false;
  }
  if (dio_key(key)) {
    for (auto &p : dio_points())
      if (p.key == key) {
        out = p;
        return true;
      }
    return false;
  }
  if (rs_key(key)) return src_find(s_pc[0], rs485_version(), [] { return rs485_points(); }, key, rs_prefix(), out, rs_local);
  if (ha_key(key)) return src_find(s_pc[1], ha_link_version(), [] { return ha_link_points(); }, key, ha_prefix(), out, ha_local);
  if (mq_key(key)) return src_find(s_pc[2], mqd_version(), [] { return mqd_points(MQD_DISCO); }, key, mq_prefix(), out, mq_local);
  if (mz_key(key)) return src_find(s_pc[3], mqd_version(), [] { return mqd_points(MQD_Z2M); }, key, mz_prefix(), out, mz_local);
  if (hb_key(key)) return src_find(s_pc[4], hobby_version(), [] { return hobby_points(); }, key, hb_prefix(), out, hb_local);
  if (gx_key(key)) {
    if (!gx_on()) return false;
    return src_find(s_pc[5], cerbo_version(), [] { return cerbo_points(); }, key, gx_prefix(), out, gx_local);
  }
  if (!hy_key(key)) return sat_point_get_raw(key, out);
  if (!hy_on()) return false;
  return src_find(s_pc[6], hymer_version(), [] { return hymer_points(); }, key, hy_prefix(), out, hy_local);
}

bool panelsat_dim(const std::string &key, int pct, std::string *err) {
  if (hb_key(key)) {   // Hobby: Dimmer LIGHT_DIMn bzw. Kuehlschrank-Stufe
    SatPointKind k;
    uint8_t idx;
    if (sat_point_parse(key.substr(hb_prefix().size()), k, idx) && k == SP_SWITCH && hobby_dim(idx, pct)) return true;
    if (err) *err = tr("Hobby ist gerade nicht verbunden.");
    return false;
  }
  {
    std::string rest;
    SatPointKind k;
    uint8_t idx;
    const PtExt *e = px_of(key, &rest);
    if (e && e->dim && sat_point_parse(rest, k, idx) && k == SP_SWITCH) return e->dim(idx, pct, err);
  }
  {
    SatPointKind k;
    uint8_t idx;
    int src = mq_parse(key, k, idx);   // MQTT: Lampe, Luefter, Rollo
    if (src >= 0) return mqd_dim(src, k, idx, pct, err);
  }
  if (dio_key(key) || rs_key(key) || ha_key(key) || mq_key(key) || mz_key(key) || gx_key(key) || hy_key(key) || px_of(key)) {
    if (err) *err = tr("Dieser Schalter ist nicht dimmbar.");
    return false;
  }
  return sat_dim_raw(key, pct, err);
}

bool panelsat_light(const std::string &key, int hue, int sat, int ct, std::string *err) {
  {
    std::string rest;
    SatPointKind k;
    uint8_t idx;
    const PtExt *e = px_of(key, &rest);   // z. B. Schalter am Kabel (pswitch.h)
    if (e && e->light && sat_point_parse(rest, k, idx) && k == SP_SWITCH) return e->light(idx, hue, sat, ct, err);
  }
  {
    SatPointKind k;
    uint8_t idx;
    int src = mq_parse(key, k, idx);
    if (src >= 0) return mqd_light(src, k, idx, hue, sat, ct, err);
  }
  if (dio_key(key) || rs_key(key) || ha_key(key) || mq_key(key) || mz_key(key) || hb_key(key) || gx_key(key) || hy_key(key) || px_of(key)) {
    if (err) *err = tr("Dieses Licht kann das nicht.");
    return false;
  }
  return sat_light_raw(key, hue, sat, ct, err);
}

bool panelsat_ctl_get(const std::string &key, ControlView &v) {
  SatPoint p;
  if (!panelsat_point_get(key, p) || p.kind != SP_SWITCH || p.lt < SAT_LT_CCT) return false;
  v = ControlView();
  v.key = key;
  v.name = p.name;
  v.vendor = panelsat_via_text(key);
  v.model = p.lt == SAT_LT_CCT ? tr("Warm-/Kaltweiß") : p.lt == SAT_LT_RGB ? "RGB" : "RGBW";
  v.kind = CTL_LIGHT;
  v.has_bri = true;
  v.bri_max = 100;
  v.has_ct = p.lt == SAT_LT_CCT;
  v.ct_min = SAT_CT_MIN;
  v.ct_max = SAT_CT_MAX;
  v.color = p.lt >= SAT_LT_RGB ? COLOR_HS : COLOR_NONE;
  v.known = true;
  v.on = p.on;
  v.online = p.status != tr(TXT_SAT_OFFLINE);
  v.bri = p.bri < 0 ? 100 : p.bri;
  v.ct = p.ct;
  v.hue = p.hue;
  v.sat = p.hsat;
  v.cmode = v.has_ct ? "color_temp" : "hs";
  return true;
}

bool panelsat_point_ctl(const std::string &key, PointCtl &out) {
  SatPointKind k;
  uint8_t idx;
  {
    std::string rest;
    if (const PtExt *e = px_of(key, &rest)) return e->ctl && sat_point_parse(rest, k, idx) && e->ctl(k, idx, out);
  }
  int src = mq_parse(key, k, idx);
  if (src >= 0) return mqd_ctl(src, k, idx, out);
#if WITH_SATELLITES
  if (src == -1 && panelsat_is_point_key(key) && s_mtx) {   // Punkt eines Satelliten mit Bedienart (seit 0.2.66)
    Lock l;
    const Dev *x = dev_of_key(key);
    if (!x || (x->p.ctl != SPC_NUMBER && x->p.ctl != SPC_SELECT)) return false;
    const SatPoint &p = x->p;
    out.ctl = p.ctl;
    out.settable = p.ok && !p.cx.empty();
    out.unit = p.unit;
    if (p.ctl == SPC_NUMBER) {
      out.value = p.ok ? p.value : NAN;
      float a = 0, b = 100, s = 1;
      if (sscanf(p.cx.c_str(), "%f:%f:%f", &a, &b, &s) == 3 && b > a && s > 0) {
        out.vmin = a;
        out.vmax = b;
        out.step = s;
      }
    } else {
      out.text = p.status;
      for (size_t i = 0; i <= p.cx.size();) {
        size_t j = p.cx.find('|', i);
        if (j == std::string::npos) j = p.cx.size();
        if (j > i) out.opts.push_back(p.cx.substr(i, j - i));
        i = j + 1;
      }
    }
    return true;
  }
#endif
  return false;
}

bool panelsat_point_set(const std::string &key, char what, const std::string &value, std::string *err) {
  SatPointKind k;
  uint8_t idx;
  {
    std::string rest;
    if (const PtExt *e = px_of(key, &rest)) {
      if (e->cmd && sat_point_parse(rest, k, idx)) return e->cmd(k, idx, what, value, err);
      if (err) *err = tr("Das kann dieses Gerät nicht.");
      return false;
    }
  }
  int src = mq_parse(key, k, idx);
  if (src >= 0) return mqd_cmd(src, k, idx, what, value, err);
#if WITH_SATELLITES
  if (src == -1 && what == 'v' && panelsat_is_point_key(key)) {   // Zahl/Auswahl am Satelliten (seit 0.2.66)
    bool ok = false;
    if (s_mtx) {
      Lock l;
      const Dev *x = dev_of_key(key);
      ok = x && (x->p.ctl == SPC_NUMBER || x->p.ctl == SPC_SELECT) && !x->p.cx.empty();
    }
    if (ok) {
      std::string v;
      for (char c : value) {
        if (c == '"' || c == '\\') v += '\\';
        if ((unsigned char)c >= 0x20) v += c;
      }
      return panelsat_dev_cmd(key, "\"op\":\"set\",\"w\":\"v\",\"v\":\"" + v + "\"", err);
    }
  }
#endif
  if (err) *err = tr("Das kann dieses Gerät nicht.");
  return false;
}

bool panelsat_switch(const std::string &key, bool on, std::string *err) {
  SatPointKind k;
  uint8_t idx;
  {
    std::string rest;
    if (const PtExt *e = px_of(key, &rest)) {
      if (e->sw && sat_point_parse(rest, k, idx) && k == SP_SWITCH) return e->sw(idx, on, err);
      if (err) *err = tr("Schalter nicht gefunden.");
      return false;
    }
  }
#if BOARD_DIO
  if (dio_key(key)) {
    if (sat_point_parse(key.substr(dio_prefix().size()), k, idx) && k == SP_SWITCH && idx >= 1 && idx <= board_dio_count()) {
      board_do_set(idx - 1, on);
      s_dio_t = millis() - 1000;   // gleich neu lesen
      return true;
    }
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
#endif
  if (rs_key(key)) {
    if (sat_point_parse(key.substr(rs_prefix().size()), k, idx) && k == SP_SWITCH) return rs485_switch(idx, on, err);
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (ha_key(key)) {
    if (sat_point_parse(key.substr(ha_prefix().size()), k, idx) && k == SP_SWITCH) return ha_link_switch(idx, on, err);
    if (err) *err = tr("Home Assistant ist nicht verbunden.");
    return false;
  }
  if (mq_key(key) || mz_key(key)) {
    int src = mq_parse(key, k, idx);
    if (src >= 0 && k == SP_SWITCH) return mqd_switch(src, k, idx, on, err);
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (hb_key(key)) {
    if (sat_point_parse(key.substr(hb_prefix().size()), k, idx) && k == SP_SWITCH && hobby_switch(idx, on)) return true;
    if (err) *err = tr("Hobby ist gerade nicht verbunden (Hauptschalter nur über das Kabel).");
    return false;
  }
  if (gx_key(key)) {
    if (gx_on() && sat_point_parse(key.substr(gx_prefix().size()), k, idx) && k == SP_SWITCH && cerbo_set_relay(idx, on))
      return true;
    if (err) *err = tr("Der GX ist nicht verbunden oder das Relais steht nicht auf „manuell“.");
    return false;
  }
  if (!hy_key(key)) return sat_switch_raw(key, on, err);
  if (hy_on() && sat_point_parse(key.substr(hy_prefix().size()), k, idx) && k == SP_SWITCH && hymer_switch(idx, on ? 1 : 0))
    return true;
#if WITH_HYMER
  if (err) *err = tr("Hymer ist gerade nicht verbunden.");
#else
  if (err) *err = tr("Nicht verbunden.");
#endif
  return false;
}

std::string panelsat_via_text(const std::string &key) {
  if (const PtExt *e = px_of(key)) return e->via;
  if (dio_key(key)) return tr("Klemme (Ein-/Ausgänge)");
  if (rs_key(key)) {
    SatPointKind k;
    uint8_t idx;
    std::string dn;
    if (sat_point_parse(key.substr(rs_prefix().size()), k, idx)) dn = rs485_point_device(idx);
    return dn.empty() ? std::string("RS485") : dn + " (RS485)";
  }
  if (ha_key(key)) {
    SatPointKind k;
    uint8_t idx;
    std::string dn;
    if (sat_point_parse(key.substr(ha_prefix().size()), k, idx)) dn = ha_link_device_name(idx);
    return dn.empty() ? std::string("Home Assistant") : dn + " (HA)";
  }
  if (mq_key(key) || mz_key(key)) {
    SatPointKind k;
    uint8_t idx;
    std::string dn;
    int src = mq_parse(key, k, idx);
    if (src >= 0) dn = mqd_device_name(src, k, idx);
    const char *via = src == MQD_Z2M ? "Zigbee2MQTT" : "MQTT";
    return dn.empty() ? std::string(via) : dn + " (" + via + ")";
  }
  if (gx_key(key)) return tr("Victron GX (MQTT)");
  if (hy_key(key)) return tr("Hymer Connect (Bluetooth)");
  if (hb_key(key)) return tr("Hobby (Bluetooth/CI-BUS)");
  return sat_via_text_raw(key);
}

// ---------------------------------------------------------------- Heizung an einem Satelliten bedienen
#include <stdio.h>
bool panelsat_heat_set(const std::string &key, bool on, float target_c, uint8_t mode, std::string *err) {
  char f[80];
  snprintf(f, sizeof(f), "\"op\":\"heat\",\"on\":%s,\"t\":%.1f,\"m\":%u", on ? "true" : "false",
           isnan(target_c) ? 20.0f : target_c, (unsigned)mode);
  return panelsat_dev_cmd(key, f, err);
}
bool panelsat_heat_water(const std::string &key, TrumaWater w, std::string *err) {
  return panelsat_dev_cmd(key, "\"op\":\"water\",\"v\":" + std::to_string((int)w), err);
}
bool panelsat_heat_vent(const std::string &key, uint8_t level, std::string *err) {
  return panelsat_dev_cmd(key, "\"op\":\"vent\",\"v\":" + std::to_string((int)level), err);
}
bool panelsat_heat_fan(const std::string &key, uint8_t idx, std::string *err) {
  return panelsat_dev_cmd(key, "\"op\":\"fan\",\"v\":" + std::to_string((int)idx), err);
}
bool panelsat_heat_energy(const std::string &key, TrumaEnergy e, uint16_t power_w, std::string *err) {
  return panelsat_dev_cmd(key, "\"op\":\"energy\",\"e\":" + std::to_string((int)e) + ",\"p\":" + std::to_string((int)power_w), err);
}
