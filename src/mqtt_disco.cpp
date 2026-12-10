// Fremde Geraete aus MQTT: Discovery (ESPHome, Tasmota …), Tasmota-Discovery, Zigbee2MQTT – siehe mqtt_disco.h
#include "mqtt_disco.h"
#if WITH_MQTT_DISCO
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <math.h>
#include <algorithm>
#include <map>
#include <set>
#include <unordered_map>
#include "app_config.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "i18n/i18n.h"
#include "z2m.h"

namespace {

const size_t MAX_ENTS[2] = {250, 400};   // je Quelle
const char *const Z2M_CACHE = "/z2m_extra.json";

// PSRAM fuer grosse JSON-Dokumente (Zwischenspeicher der Zigbee2MQTT-Geraete)
struct PsAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }
};
PsAlloc s_ps;

// Waehrend des Aufbaus duerfen auch kleine Bloecke in den PSRAM (viele kurze Texte, siehe z2m.cpp)
struct ExtMem {
  ExtMem() { heap_caps_malloc_extmem_enable(16); }
  ~ExtMem() { heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN); }
};

enum Comp : uint8_t {
  C_SENSOR, C_BINARY, C_SWITCH, C_LIGHT, C_BUTTON, C_NUMBER, C_SELECT, C_TEXT, C_COVER, C_CLIMATE, C_FAN, C_LOCK
};
// Was ein Zustands-Topic liefert bzw. ein Befehl setzt
enum Fld : uint8_t {
  F_STATE, F_AVAIL, F_BRI, F_CT, F_RGB, F_HS, F_HSB, F_POS, F_DIR, F_TGT, F_CUR, F_MODE, F_ACT, F_JSON,
  F_OPEN, F_CLOSE, F_STOP   // Rollo mit eigenen Befehlen (Tasmota ShutterOpen …)
};

struct Chan {
  uint8_t f;
  std::string t, tpl;   // Topic, Vorlage (Zustand: Wert herausholen; Befehl: "{{ value }}" ersetzen)
};

struct Ent {
  std::string cfg, uid, name, dev, dev_id, unit, dev_cla;
  // Inhalte: an/aus, Rollo auf/zu/stopp, Schloss zu/auf, Knopf
  std::string pl_on = "ON", pl_off = "OFF", pl_stop, st_on, st_off, st_opening, st_closing;
  std::string pl_navail = "offline";
  std::vector<Chan> st, cmd;
  std::vector<std::string> opts;   // Auswahl, Klima-Betriebsarten, Luefter-Voreinstellungen
  Comp comp = C_SENSOR;
  uint8_t src = MQD_DISCO;
  bool json_light = false;   // Lampe mit schema: json (ESPHome)
  bool json_hs = false;      // json: Farbe nur als Farbton/Saettigung
  bool kelvin = false;       // Farbtemperatur in Kelvin statt Mired
  bool door = false;         // Binaersensor Tuer/Fenster: AN = offen (am Panel: an = zu)
  bool contact = false;      // als Kontakt (zu/offen) statt an/aus
  bool esc = false;          // Befehlswert fuer JSON maskieren (Zigbee2MQTT)
  uint8_t lt = SAT_LT_NONE;  // Lampe: NONE an/aus, DIM, CCT, RGB
  uint8_t idx = 0;
  int bri_scale = 255, ct_min = 153, ct_max = 500;
  float vmin = 0, vmax = 100, vstep = 1;   // Zahl, Sollwert, Luefter-Stufenbereich, Textlaenge
  int pos_open = 100, pos_closed = 0;
  // Zustand
  bool has = false, on = false, avail = true;
  float val = NAN, tgt = NAN;
  int8_t bri = -1, hsat = -1, pos = -1, moving = 0;
  int16_t ct = -1, hue = -1;
  std::string text, mode, act, last_mode;
  uint32_t ms = 0;
};

struct Store {
  std::vector<Ent> ents;
  std::map<uint32_t, uint16_t> map;   // Hash der Kennung -> Art << 8 | Nr. (Art 0: aus aelterer Version, gilt fuer alle)
  bool map_dirty = false;
};

SemaphoreHandle_t s_mx = nullptr;
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mx); }
};

bool s_on = false;
std::string s_pre = "homeassistant";
Store s_st[2];
std::unordered_map<std::string, std::vector<uint32_t>> s_by_topic;   // Topic -> Quelle << 16 | Entitaet
std::vector<std::string> s_new_topics;
std::vector<std::pair<std::string, std::string>> s_queries;           // nach dem Abonnieren senden (Zustand abfragen)
std::set<std::string> s_soc_devs;   // Geraete von Simple Open Camper selbst (Hersteller), auch als via_device
uint16_t s_skipped = 0;
uint32_t s_ver = 1;
uint32_t s_map_save_ms = 0;
std::string s_z2m_base;      // Basis-Topic, zu dem die Zigbee2MQTT-Geraete passen
bool s_z2m_loaded = false;
// Tasmota: Topics je Geraet (aus …/config), fuer …/sensors
struct Tas {
  std::string dev, cmnd, stat, tele, onln, ofln;
};
std::map<std::string, Tas> s_tas;
std::map<std::string, std::string> s_tas_wait;   // …/sensors vor …/config angekommen

// ---------------------------------------------------------------- Hilfen
uint32_t fnv(const std::string &s) {
  uint32_t h = 2166136261u;
  for (unsigned char c : s) h = (h ^ c) * 16777619u;
  return h;
}

bool eq_ci(const std::string &a, const char *b) { return strcasecmp(a.c_str(), b) == 0; }

bool num(const std::string &v, float &x) {
  if (v.empty()) return false;
  char *end = nullptr;
  x = strtof(v.c_str(), &end);
  if (!end || end == v.c_str() || isnan(x) || isinf(x)) return false;
  while (*end == ' ' || *end == '"') end++;
  return *end == 0;
}

std::string fmt(float v, float step) {
  char b[24];
  int d = step >= 0.999f ? 0 : step >= 0.099f ? 1 : step >= 0.0099f ? 2 : 3;
  snprintf(b, sizeof(b), "%.*f", d, v);
  return b;
}

SatPointKind kind_of(Comp c) {
  switch (c) {
    case C_SENSOR: case C_NUMBER: case C_SELECT: case C_TEXT: return SP_ANALOG;
    case C_BINARY: return SP_INPUT;
    default: return SP_SWITCH;
  }
}

void map_load(Store &s, const char *key, bool legacy) {
  Preferences p;
  if (!p.begin("mqdisco", true)) return;
  size_t n = p.isKey(key) ? p.getBytesLength(key) : 0;
  if (n && n % 6 == 0 && n <= 6 * 1024) {
    std::vector<uint8_t> b(n);
    p.getBytes(key, b.data(), n);
    for (size_t i = 0; i < n; i += 6) {
      uint32_t h = b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (uint32_t)b[i + 3] << 24;
      s.map[h] = (uint16_t)b[i + 5] << 8 | b[i + 4];
    }
  } else if (legacy && p.isKey("map")) {   // bis 0.2.35: 5 Byte je Eintrag, Nummer fuer alle Arten
    n = p.getBytesLength("map");
    if (n && n % 5 == 0 && n <= 5 * 254) {
      std::vector<uint8_t> b(n);
      p.getBytes("map", b.data(), n);
      for (size_t i = 0; i < n; i += 5) {
        uint32_t h = b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (uint32_t)b[i + 3] << 24;
        s.map[h] = b[i + 4];
      }
    }
  }
  p.end();
}

void map_save(Store &s, const char *key) {
  std::vector<uint8_t> b;
  for (auto &e : s.map) {
    b.push_back(e.first);
    b.push_back(e.first >> 8);
    b.push_back(e.first >> 16);
    b.push_back(e.first >> 24);
    b.push_back(e.second & 0xFF);
    b.push_back(e.second >> 8);
  }
  Preferences p;
  if (!p.begin("mqdisco", false)) return;
  p.putBytes(key, b.data(), b.size());
  p.end();
}

// Nummer je Art (1..254), ueber Neustarts gleich
uint8_t idx_for(Store &s, const std::string &uid, SatPointKind k) {
  uint32_t h = fnv(uid);
  auto it = s.map.find(h);
  if (it != s.map.end()) {
    uint8_t kk = it->second >> 8, i = it->second & 0xFF;
    if (kk == k) return i;
    if (kk == 0) {   // aeltere Version: Nummer gilt ab jetzt fuer diese Art
      it->second = (uint16_t)k << 8 | i;
      s.map_dirty = true;
      return i;
    }
    s.map.erase(it);   // Art gewechselt: neue Nummer
  }
  if (s.map.size() >= 1000) return 0;
  std::set<uint8_t> used;
  for (auto &e : s.map) {
    uint8_t kk = e.second >> 8;
    if (kk == k || kk == 0) used.insert(e.second & 0xFF);
  }
  for (int i = 1; i < 255; i++)
    if (!used.count(i)) {
      s.map[h] = (uint16_t)k << 8 | i;
      s.map_dirty = true;
      return i;
    }
  return 0;
}

// Discovery-Felder gibt es lang und abgekuerzt (stat_t = state_topic …)
const char *str(JsonVariantConst o, const char *a, const char *b) {
  if (o[a].is<const char *>()) return o[a];
  if (b && o[b].is<const char *>()) return o[b];
  return nullptr;
}
std::string sstr(JsonVariantConst o, const char *a, const char *b, const char *def = "") {
  const char *s = str(o, a, b);
  return s ? s : def;
}
// "~" am Anfang oder Ende eines Topics = Basis-Topic
std::string topic_of(JsonVariantConst o, const char *a, const char *b, const std::string &base) {
  std::string t = sstr(o, a, b);
  if (t.empty() || base.empty()) return t;
  if (t[0] == '~') return base + t.substr(1);
  if (t.back() == '~') return t.substr(0, t.size() - 1) + base;
  return t;
}
std::string first_id(JsonVariantConst dev) {
  JsonVariantConst ids = dev["ids"].isNull() ? dev["identifiers"] : dev["ids"];
  if (ids.is<JsonArrayConst>() && ids.size()) return ids[0].as<std::string>();
  if (ids.is<const char *>()) return ids.as<std::string>();
  return std::string();
}
int ival(JsonVariantConst o, const char *a, const char *b, int def) {
  if (o[a].is<int>()) return o[a].as<int>();
  if (b && o[b].is<int>()) return o[b].as<int>();
  return def;
}
float fval(JsonVariantConst o, const char *a, const char *b, float def) {
  if (o[a].is<float>()) return o[a].as<float>();
  if (b && o[b].is<float>()) return o[b].as<float>();
  return def;
}
bool bval(JsonVariantConst o, const char *a, const char *b) {
  return (o[a].is<bool>() && o[a].as<bool>()) || (b && o[b].is<bool>() && o[b].as<bool>());
}
bool has_key(JsonVariantConst o, const char *k) {
  if (!o.is<JsonObjectConst>()) return false;
  for (JsonPairConst kv : o.as<JsonObjectConst>())
    if (!strcmp(kv.key().c_str(), k)) return true;
  return false;
}
std::vector<std::string> list_of(JsonVariantConst v) {
  std::vector<std::string> r;
  if (v.is<JsonArrayConst>())
    for (JsonVariantConst x : v.as<JsonArrayConst>())
      if (x.is<const char *>()) r.push_back(x.as<const char *>());
  return r;
}

uint8_t cls_of_dc(const std::string &dc, const std::string &unit) {
  if (dc == "temperature") return SC_TEMP;
  if (dc == "humidity" || dc == "moisture") return SC_HUMIDITY;
  if (dc == "voltage") return SC_VOLTAGE;
  if (dc == "current") return SC_CURRENT;
  if (dc == "power" || dc == "apparent_power") return SC_POWER;
  if (dc == "pressure" || dc == "atmospheric_pressure") return SC_PRESSURE;
  if (dc == "carbon_dioxide") return SC_CO2;
  if (dc == "weight") return SC_WEIGHT;
  if (dc == "volume_flow_rate") return SC_FLOW;
  if (dc == "water" || dc == "volume" || dc == "volume_storage") return SC_VOLUME;
  if (unit == "°C" || unit == "°F") return SC_TEMP;
  if (unit == "V") return SC_VOLTAGE;
  if (unit == "A") return SC_CURRENT;
  if (unit == "W") return SC_POWER;
  return SC_NONE;
}

// Farbe: r/g/b (0..255) <-> Farbton 0..359 / Saettigung 0..100 (Helligkeit getrennt)
void rgb_to_hs(int r, int g, int b, int16_t &h, int8_t &s) {
  int mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b));
  if (mx <= 0) return;
  float d = mx - mn, hh = 0;
  if (d > 0) {
    if (mx == r) hh = fmodf((g - b) / d, 6);
    else if (mx == g) hh = (b - r) / d + 2;
    else hh = (r - g) / d + 4;
    hh *= 60;
    if (hh < 0) hh += 360;
  }
  h = (int16_t)(lroundf(hh) % 360);
  s = (int8_t)lroundf(d * 100.0f / mx);
}
void hs_to_rgb(float h, float s, int &r, int &g, int &b) {
  float S = s / 100.f, C = S, X = C * (1 - fabsf(fmodf(h / 60.f, 2) - 1)), m = 1 - C, R = 0, G = 0, B = 0;
  if (h < 60) R = C, G = X;
  else if (h < 120) R = X, G = C;
  else if (h < 180) G = C, B = X;
  else if (h < 240) G = X, B = C;
  else if (h < 300) R = X, B = C;
  else R = C, B = X;
  r = (int)lroundf((R + m) * 255), g = (int)lroundf((G + m) * 255), b = (int)lroundf((B + m) * 255);
}
// "255,0,0" (auch mit weiteren Kanaelen) oder "FF0000" / "#FF0000"
bool parse_rgb(const std::string &v, int &r, int &g, int &b) {
  if (v.empty()) return false;
  if (v.find(',') != std::string::npos) return sscanf(v.c_str(), "%d,%d,%d", &r, &g, &b) == 3;
  std::string h = v[0] == '#' ? v.substr(1) : v;
  if (h.size() < 6) return false;
  unsigned x = strtoul(h.substr(0, 6).c_str(), nullptr, 16);
  r = x >> 16 & 255, g = x >> 8 & 255, b = x & 255;
  return true;
}
int mired_of(const Ent &e, float v) { return e.kelvin ? (v > 0 ? (int)lroundf(1e6f / v) : -1) : (int)lroundf(v); }
int ct_out(const Ent &e, int mired) { return e.kelvin ? (int)lroundf(1e6f / std::max(1, mired)) : mired; }

// Luefter: Stufe (Bereich min..max) <-> Prozent, wie Home Assistant
int ranged_to_pct(const Ent &e, float v) {
  float n = e.vmax - e.vmin + 1;
  return n > 0 ? std::max(0, std::min(100, (int)((v - (e.vmin - 1)) * 100 / n))) : 0;
}
int pct_to_ranged(const Ent &e, int pct) {
  float n = e.vmax - e.vmin + 1;
  return (int)ceilf(n * pct / 100.f + (e.vmin - 1));
}

// ---------------------------------------------------------------- Vorlagen
// Nachricht: JSON hoechstens einmal auswerten, egal wie viele Entitaeten am Topic haengen
struct Msg {
  const char *p;
  size_t n;
  JsonDocument doc;
  int8_t parsed = 0;
  Msg(const char *pp, size_t nn) : p(pp), n(nn), doc(&s_ps) {}   // PSRAM: viele Nachrichten, knapper interner RAM
  bool root(JsonVariantConst &out) {
    if (!parsed) parsed = (n && (p[0] == '{' || p[0] == '[') && !deserializeJson(doc, p, n)) ? 1 : -1;
    if (parsed < 0) return false;
    out = doc.as<JsonVariantConst>();
    return true;
  }
};

// Ausdruck zwischen {{ }} ohne Filter; false = keine Vorlage
bool tpl_expr(const std::string &tpl, std::string &e) {
  size_t a = tpl.find("{{"), b = tpl.find("}}");
  if (a == std::string::npos || b == std::string::npos || b < a) return false;
  e = tpl.substr(a + 2, b - a - 2);
  size_t bar = e.find('|');
  if (bar != std::string::npos) e = e.substr(0, bar);
  while (!e.empty() && (e.front() == ' ' || e.front() == '(')) e.erase(0, 1);
  while (!e.empty() && (e.back() == ' ' || e.back() == ')')) e.pop_back();
  return true;
}

// Wert aus einer einfachen Vorlage: "{{ value }}", "{{ value_json.a.b }}", "{{ value_json['a'].b }}" (Filter und
// Bedingungen dahinter werden uebergangen: "value_json.x if … else …" liefert value_json.x)
bool eval(const std::string &tpl, Msg &m, std::string &out) {
  std::string e;
  if (tpl.empty() || !tpl_expr(tpl, e) || e == "value") {
    out.assign(m.p, m.n);
    return true;
  }
  if (e.compare(0, 10, "value_json") != 0) return false;   // andere Ausdruecke kann das Panel nicht
  JsonVariantConst v;
  if (!m.root(v)) return false;
  size_t i = 10;
  while (i < e.size()) {
    std::string k;
    if (e[i] == '.') {
      size_t j = i + 1;
      while (j < e.size() && (isalnum((unsigned char)e[j]) || e[j] == '_' || e[j] == '-')) j++;
      k = e.substr(i + 1, j - i - 1);
      i = j;
      if (i < e.size() && e[i] == '(') break;   // Methode (Tasmota: Color.split(...)) -> Wert bis hier
    } else if (e[i] == '[') {
      size_t j = e.find(']', i);
      if (j == std::string::npos) return false;
      k = e.substr(i + 1, j - i - 1);
      if (!k.empty() && (k[0] == '\'' || k[0] == '"')) k = k.substr(1, k.size() - 2);
      i = j + 1;
    } else {
      break;   // Rest (Bedingung o. ae.) uebergehen
    }
    if (k.empty()) break;
    if (isdigit((unsigned char)k[0]) && v.is<JsonArrayConst>()) v = v[atoi(k.c_str())];
    else v = v[k];
    if (v.isNull()) return false;
  }
  if (v.is<const char *>()) out = v.as<const char *>();
  else if (v.is<bool>()) out = v.as<bool>() ? "ON" : "OFF";
  else {
    out.clear();
    serializeJson(v, out);
  }
  return true;
}

// Befehl: "{{ value }}" in der Vorlage ersetzen (andere Ausdruecke: Wert pur)
std::string subst(const std::string &tpl, const std::string &v) {
  if (tpl.empty()) return v;
  std::string r;
  size_t i = 0;
  for (;;) {
    size_t a = tpl.find("{{", i);
    if (a == std::string::npos) {
      r += tpl.substr(i);
      break;
    }
    size_t b = tpl.find("}}", a);
    if (b == std::string::npos) return v;
    std::string e;
    tpl_expr(tpl.substr(a, b - a + 2), e);
    if (e != "value") return v;
    r += tpl.substr(i, a - i);
    r += v;
    i = b + 2;
  }
  return r;
}

std::string json_esc(const std::string &v) {
  std::string r;
  for (char c : v) {
    if (c == '"' || c == '\\') r += '\\';
    if ((unsigned char)c >= 0x20) r += c;
  }
  return r;
}

// ---------------------------------------------------------------- Bestand
const Chan *cmd_of(const Ent &e, uint8_t f) {
  for (auto &c : e.cmd)
    if (c.f == f) return &c;
  return nullptr;
}
bool has_st(const Ent &e, uint8_t f) {
  for (auto &c : e.st)
    if (c.f == f) return true;
  return false;
}

void rebuild_topics() {
  s_by_topic.clear();
  for (uint8_t s = 0; s < 2; s++)
    for (size_t i = 0; i < s_st[s].ents.size(); i++)
      for (auto &c : s_st[s].ents[i].st) {
        auto &v = s_by_topic[c.t];
        uint32_t id = (uint32_t)s << 16 | i;
        if (std::find(v.begin(), v.end(), id) == v.end()) v.push_back(id);
      }
}

// neue Topics merken (zum Abonnieren), dann Verzeichnis neu
void note_topics(const Ent &e) {
  for (auto &c : e.st)
    if (!s_by_topic.count(c.t) && std::find(s_new_topics.begin(), s_new_topics.end(), c.t) == s_new_topics.end())
      s_new_topics.push_back(c.t);
}

void copy_state(Ent &to, const Ent &from) {
  to.has = from.has || to.has;
  to.on = from.on;
  to.avail = from.avail;
  to.val = from.val;
  to.tgt = from.tgt;
  to.bri = from.bri;
  to.hsat = from.hsat;
  to.pos = from.pos;
  to.moving = from.moving;
  to.ct = from.ct;
  to.hue = from.hue;
  to.text = from.text;
  to.mode = from.mode;
  to.act = from.act;
  to.last_mode = from.last_mode;
  to.ms = from.ms;
}

// Entitaet uebernehmen (neu oder aktualisiert; Zustand und Nummer bleiben)
bool upsert(Ent &e) {
  Store &s = s_st[e.src];
  bool any_state = false;
  for (auto &c : e.st) any_state |= c.f != F_AVAIL;
  if (!any_state && e.cmd.empty()) {
    s_skipped++;
    return false;
  }
  if (!any_state) e.has = true;   // nur Befehle (Knopf, ohne Rueckmeldung): sofort bedienbar
  for (auto &x : s.ents)
    if (x.uid == e.uid) {
      if (x.comp == e.comp) {
        copy_state(e, x);
        e.idx = x.idx;
      } else {
        e.idx = idx_for(s, e.uid, kind_of(e.comp));
        if (!e.idx) return false;
      }
      note_topics(e);
      x = std::move(e);
      rebuild_topics();
      s_ver++;
      return true;
    }
  if (s.ents.size() >= MAX_ENTS[e.src]) {
    s_skipped++;
    return false;
  }
  e.idx = idx_for(s, e.uid, kind_of(e.comp));
  if (!e.idx) {
    s_skipped++;
    return false;
  }
  note_topics(e);
  const uint8_t src = e.src;
  s.ents.push_back(std::move(e));
  uint32_t id = (uint32_t)src << 16 | (s.ents.size() - 1);
  for (auto &c : s.ents.back().st) {
    auto &v = s_by_topic[c.t];
    if (std::find(v.begin(), v.end(), id) == v.end()) v.push_back(id);
  }
  s_ver++;
  return true;
}

// Entitaeten einer Konfiguration entfernen: cfg == key oder "key|…"; keep = diese Kennungen behalten
void remove_cfg(uint8_t src, const std::string &key, const std::set<std::string> *keep = nullptr) {
  auto &v = s_st[src].ents;
  size_t n = v.size();
  v.erase(std::remove_if(v.begin(), v.end(),
                         [&](const Ent &e) {
                           bool m = e.cfg == key || (e.cfg.size() > key.size() && e.cfg.compare(0, key.size(), key) == 0 &&
                                                     e.cfg[key.size()] == '|');
                           return m && !(keep && keep->count(e.uid));
                         }),
          v.end());
  if (v.size() != n) {
    rebuild_topics();
    s_ver++;
  }
}

Ent *find(uint8_t src, SatPointKind k, uint8_t idx) {
  if (src > 1) return nullptr;
  for (auto &e : s_st[src].ents)
    if (e.idx == idx && kind_of(e.comp) == k) return &e;
  return nullptr;
}

// ---------------------------------------------------------------- Zustaende
bool is_on(const Ent &e, const std::string &v) {
  if (!e.st_on.empty()) return v == e.st_on || eq_ci(v, e.st_on.c_str());
  if (!e.st_off.empty() && v == e.st_off) return false;
  return v == e.pl_on || eq_ci(v, "on") || eq_ci(v, "true") || v == "1";
}

bool unknown_txt(const std::string &v) {
  return v.empty() || eq_ci(v, "None") || eq_ci(v, "unknown") || eq_ci(v, "unavailable") || eq_ci(v, "null");
}

void climate_mode(Ent &e, const std::string &v) {
  e.mode = v;
  if (!eq_ci(v, "off")) e.last_mode = v;
  if (!cmd_of(e, F_STATE) && !has_st(e, F_STATE)) e.on = !eq_ci(v, "off");
}

void state_value(Ent &e, const std::string &v) {
  float x;
  switch (e.comp) {
    case C_SENSOR:
      if (num(v, x)) {
        e.val = x;
        e.text.clear();
      } else {
        e.val = NAN;
        e.text = unknown_txt(v) ? std::string() : v.substr(0, 40);
      }
      break;
    case C_NUMBER:
      e.val = num(v, x) ? x : NAN;
      break;
    case C_SELECT:
    case C_TEXT:
      e.text = unknown_txt(v) ? std::string() : v.substr(0, 64);
      break;
    case C_BINARY: {
      bool on = is_on(e, v);
      e.on = e.door ? !on : on;
      break;
    }
    case C_COVER:
      if (num(v, x)) {   // Ventil mit Stellung im Zustand
        int span = e.pos_open - e.pos_closed;
        e.pos = span ? std::max(0, std::min(100, (int)lroundf((x - e.pos_closed) * 100 / span))) : 0;
        e.on = e.pos > 0;
        e.moving = 0;
      } else if (!e.st_opening.empty() && eq_ci(v, e.st_opening.c_str())) {
        e.moving = 1;
        e.on = true;
      } else if (!e.st_closing.empty() && eq_ci(v, e.st_closing.c_str())) {
        e.moving = -1;
      } else if (eq_ci(v, e.st_on.c_str())) {
        e.on = true;
        e.moving = 0;
      } else if (eq_ci(v, e.st_off.c_str())) {
        e.on = false;
        e.moving = 0;
      } else if (eq_ci(v, "stopped") || eq_ci(v, "STOP")) {
        e.moving = 0;
      }
      break;
    case C_LOCK:
      if (eq_ci(v, e.st_on.c_str())) {
        e.on = true;
        e.moving = 0;
        e.text.clear();
      } else if (eq_ci(v, e.st_off.c_str()) || eq_ci(v, "OPEN")) {
        e.on = false;
        e.moving = 0;
        e.text.clear();
      } else if (!e.st_opening.empty() && eq_ci(v, e.st_opening.c_str())) {
        e.moving = 1;
      } else if (!e.st_closing.empty() && eq_ci(v, e.st_closing.c_str())) {
        e.moving = -1;
      } else if (!unknown_txt(v)) {
        e.text = v.substr(0, 24);   // z. B. "JAMMED"
      }
      break;
    default:
      e.on = is_on(e, v);
      break;
  }
}

void json_light_state(Ent &e, Msg &m) {
  JsonVariantConst r;
  if (!m.root(r)) return;
  if (r["state"].is<const char *>()) e.on = eq_ci(r["state"].as<std::string>(), "ON");
  if (r["brightness"].is<float>())
    e.bri = (int8_t)std::max(0, std::min(100, (int)lroundf(r["brightness"].as<float>() * 100 / e.bri_scale)));
  if (r["color_temp"].is<float>()) e.ct = mired_of(e, r["color_temp"].as<float>());
  JsonVariantConst c = r["color"];
  if (c["r"].is<int>() && c["g"].is<int>() && c["b"].is<int>()) rgb_to_hs(c["r"].as<int>(), c["g"].as<int>(), c["b"].as<int>(), e.hue, e.hsat);
  else if (c["h"].is<float>() && c["s"].is<float>()) {
    e.hue = (int16_t)lroundf(c["h"].as<float>());
    e.hsat = (int8_t)lroundf(c["s"].as<float>());
  }
  e.has = true;
  e.ms = millis();
}

void on_state(Ent &e, const Chan &c, Msg &m) {
  if (c.f == F_AVAIL) {
    std::string v;
    if (!eval(c.tpl, m, v)) v.assign(m.p, m.n);
    JsonVariantConst r;
    if (!v.empty() && v[0] == '{' && m.root(r) && r["state"].is<const char *>()) v = r["state"].as<std::string>();   // Zigbee2MQTT
    e.avail = !(v == e.pl_navail || eq_ci(v, "offline"));
    s_ver++;
    return;
  }
  if (c.f == F_JSON) {
    json_light_state(e, m);
    s_ver++;
    return;
  }
  std::string v;
  if (!eval(c.tpl, m, v)) return;
  float x;
  bool isnum = num(v, x);
  switch (c.f) {
    case F_STATE:
      state_value(e, v);
      break;
    case F_BRI:
      if (!isnum) return;
      e.bri = (int8_t)std::max(0, std::min(100, (int)lroundf(x * 100 / e.bri_scale)));
      break;
    case F_CT:
      if (!isnum) return;
      e.ct = mired_of(e, x);
      break;
    case F_RGB: {
      int r, g, b;
      if (!parse_rgb(v, r, g, b)) return;
      rgb_to_hs(r, g, b, e.hue, e.hsat);
      break;
    }
    case F_HS: {
      float h, s;
      if (sscanf(v.c_str(), "%f,%f", &h, &s) != 2) return;
      e.hue = (int16_t)lroundf(h);
      e.hsat = (int8_t)lroundf(s);
      break;
    }
    case F_HSB: {   // Tasmota "HSBColor": "30,80,100"
      float h, s, b;
      if (sscanf(v.c_str(), "%f,%f,%f", &h, &s, &b) != 3) return;
      e.hue = (int16_t)lroundf(h);
      e.hsat = (int8_t)lroundf(s);
      if (!has_st(e, F_BRI)) e.bri = (int8_t)lroundf(b);
      break;
    }
    case F_POS:
      if (!isnum) return;
      if (e.comp == C_FAN) {
        e.pos = (int8_t)ranged_to_pct(e, x);
        if (!has_st(e, F_STATE)) e.on = e.pos > 0;
      } else {
        int span = e.pos_open - e.pos_closed;
        e.pos = span ? (int8_t)std::max(0, std::min(100, (int)lroundf((x - e.pos_closed) * 100 / span))) : 0;
        if (!has_st(e, F_STATE)) e.on = e.pos > 0;
      }
      break;
    case F_DIR:
      if (!isnum) return;
      e.moving = x > 0 ? 1 : x < 0 ? -1 : 0;
      break;
    case F_TGT:
      if (!isnum) return;
      e.tgt = x;
      break;
    case F_CUR:
      if (!isnum) return;
      e.val = x;
      break;
    case F_MODE:
      if (unknown_txt(v)) return;
      if (e.comp == C_CLIMATE) climate_mode(e, v);
      else e.mode = v;
      break;
    case F_ACT:
      e.act = unknown_txt(v) ? std::string() : v;
      break;
    default:
      return;
  }
  e.ms = millis();
  e.has = true;
  s_ver++;
}

// ---------------------------------------------------------------- Home-Assistant-Discovery
const char *const MODES_CLIMATE[] = {"auto", "off", "cool", "heat", "dry", "fan_only"};
const char *const MODES_WH[] = {"off", "eco", "electric", "gas", "heat_pump", "high_demand", "performance"};

void ha_entity(const std::string &comp_s, const std::string &obj_key, JsonVariantConst o, JsonVariantConst dev) {
  Comp comp;
  bool scene = false, valve = false, hum = false, wh = false;
  if (comp_s == "sensor") comp = C_SENSOR;
  else if (comp_s == "binary_sensor") comp = C_BINARY;
  else if (comp_s == "switch" || comp_s == "siren") comp = C_SWITCH;
  else if (comp_s == "light") comp = C_LIGHT;
  else if (comp_s == "button") comp = C_BUTTON;
  else if (comp_s == "scene") comp = C_BUTTON, scene = true;
  else if (comp_s == "number") comp = C_NUMBER;
  else if (comp_s == "select") comp = C_SELECT;
  else if (comp_s == "text") comp = C_TEXT;
  else if (comp_s == "cover") comp = C_COVER;
  else if (comp_s == "valve") comp = C_COVER, valve = true;
  else if (comp_s == "climate") comp = C_CLIMATE;
  else if (comp_s == "water_heater") comp = C_CLIMATE, wh = true;
  else if (comp_s == "humidifier") comp = C_CLIMATE, hum = true;
  else if (comp_s == "fan") comp = C_FAN;
  else if (comp_s == "lock") comp = C_LOCK;
  else {
    s_skipped++;
    return;
  }
  std::string mf = sstr(dev, "mf", "manufacturer"), did = first_id(dev);
  std::string via = sstr(dev, "via_device", nullptr);
  // eigene Geraete und Zigbee2MQTT ueberspringen
  if (mf == "Simple Open Camper") {
    if (!did.empty()) s_soc_devs.insert(did);
    s_skipped++;
    return;
  }
  JsonVariantConst org = o["o"].isNull() ? o["origin"] : o["o"];
  if ((!via.empty() && s_soc_devs.count(via)) || did.compare(0, 12, "zigbee2mqtt_") == 0 ||
      via.compare(0, 12, "zigbee2mqtt_") == 0 || sstr(org, "name", nullptr) == "Zigbee2MQTT") {
    s_skipped++;
    return;
  }
  const std::string base = sstr(o, "~", nullptr);
  auto T = [&](const char *a, const char *b) { return topic_of(o, a, b, base); };
  auto S = [&](const char *a, const char *b, const char *def = "") { return sstr(o, a, b, def); };
  Ent e;
  e.src = MQD_DISCO;
  e.comp = comp;
  e.cfg = obj_key;
  e.uid = S("uniq_id", "unique_id");
  if (e.uid.empty()) e.uid = obj_key;
  e.dev = sstr(dev, "name", nullptr);
  e.dev_id = did.empty() ? e.dev : did;
  std::string nm = S("name", nullptr);
  e.name = nm.empty() ? e.dev : nm;
  if (e.dev.empty()) e.dev = tr("MQTT-Gerät");
  if (e.name.empty()) e.name = e.dev;
  e.unit = S("unit_of_meas", "unit_of_measurement");
  e.dev_cla = S("dev_cla", "device_class");
  // Erreichbarkeit
  {
    std::string t = T("avty_t", "availability_topic"), tpl = S("avty_tpl", "availability_template");
    JsonVariantConst av = o["avty"].isNull() ? o["availability"] : o["avty"];
    if (t.empty() && av.is<JsonArrayConst>() && av.size()) {
      JsonVariantConst a0 = av[0];
      t = topic_of(a0, "t", "topic", base);
      tpl = sstr(a0, "val_tpl", "value_template");
      e.pl_navail = sstr(a0, "pl_not_avail", "payload_not_available", "offline");
    }
    e.pl_navail = S("pl_not_avail", "payload_not_available", e.pl_navail.c_str());
    if (!t.empty()) e.st.push_back({F_AVAIL, t, tpl});
  }
  std::string vt = S("val_tpl", "value_template");
  if (vt.empty()) vt = S("stat_val_tpl", "state_value_template");
  const std::string stt = T("stat_t", "state_topic"), cmt = T("cmd_t", "command_topic"), ctpl = S("cmd_tpl", "command_template");
  auto st = [&](uint8_t f, const std::string &t, const std::string &tpl) {
    if (!t.empty()) e.st.push_back({f, t, tpl});
  };
  auto cm = [&](uint8_t f, const std::string &t, const std::string &tpl) {
    if (!t.empty()) e.cmd.push_back({f, t, tpl});
  };
  e.pl_on = S("pl_on", "payload_on", "ON");
  e.pl_off = S("pl_off", "payload_off", "OFF");
  e.st_on = S("stat_on", "state_on");
  e.st_off = S("stat_off", "state_off");
  switch (comp) {
    case C_SENSOR:
      st(F_STATE, stt, vt);
      break;
    case C_BINARY:
      st(F_STATE, stt, vt);
      if (e.dev_cla == "door" || e.dev_cla == "window" || e.dev_cla == "opening" || e.dev_cla == "garage_door")
        e.door = e.contact = true;
      break;
    case C_SWITCH:
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      break;
    case C_BUTTON:
      e.pl_on = scene ? S("pl_on", "payload_on", "ON") : S("pl_prs", "payload_press", "PRESS");
      cm(F_STATE, cmt, ctpl);
      break;
    case C_NUMBER:
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      e.vmin = fval(o, "min", nullptr, 1);
      e.vmax = fval(o, "max", nullptr, 100);
      e.vstep = fval(o, "step", nullptr, 1);
      break;
    case C_SELECT:
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      e.opts = list_of(o["ops"].isNull() ? o["options"] : o["ops"]);
      break;
    case C_TEXT:
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      e.vmin = fval(o, "min", nullptr, 0);
      e.vmax = fval(o, "max", nullptr, 255);
      break;
    case C_LIGHT: {
      bool dim = false, rgb = false, ct = false, hs_only = false;
      e.json_light = S("schema", nullptr) == "json";
      e.bri_scale = std::max(1, ival(o, "bri_scl", "brightness_scale", 255));
      e.kelvin = bval(o, "clr_temp_kelvin", "color_temp_kelvin");
      if (e.kelvin) {
        int kmin = ival(o, "min_kelvin", nullptr, 2000), kmax = ival(o, "max_kelvin", nullptr, 6535);
        e.ct_min = (int)lroundf(1e6f / std::max(1, kmax));
        e.ct_max = (int)lroundf(1e6f / std::max(1, kmin));
      } else {
        e.ct_min = ival(o, "min_mirs", "min_mireds", 153);
        e.ct_max = ival(o, "max_mirs", "max_mireds", 500);
      }
      if (e.json_light) {   // ESPHome: supported_color_modes; aeltere Form: brightness/rgb/color_temp = true
        st(F_JSON, stt, "");
        cm(F_JSON, cmt, "");
        JsonVariantConst scm = o["sup_clrm"].isNull() ? o["supported_color_modes"] : o["sup_clrm"];
        bool any_rgb = false, any_hs = false;
        if (scm.is<JsonArrayConst>())
          for (JsonVariantConst m : scm.as<JsonArrayConst>()) {
            std::string x = m | "";
            if (x == "rgb" || x == "rgbw" || x == "rgbww" || x == "xy") any_rgb = true;
            if (x == "hs") any_hs = true;
            if (x == "color_temp") ct = true;
            if (x != "onoff") dim = true;
          }
        if (bval(o, "bri", "brightness")) dim = true;
        if (bval(o, "rgb", nullptr)) any_rgb = true;
        if (bval(o, "hs", nullptr)) any_hs = true;
        if (bval(o, "clr_temp", "color_temp")) ct = true;
        rgb = any_rgb || any_hs;
        hs_only = any_hs && !any_rgb;
      } else {              // Standard-Schema (Tasmota & Co.): eigene Topics je Eigenschaft
        st(F_STATE, stt, vt);
        cm(F_STATE, cmt, "");
        cm(F_BRI, T("bri_cmd_t", "brightness_command_topic"), S("bri_cmd_tpl", "brightness_command_template"));
        st(F_BRI, T("bri_stat_t", "brightness_state_topic"), S("bri_val_tpl", "brightness_value_template"));
        cm(F_CT, T("clr_temp_cmd_t", "color_temp_command_topic"), S("clr_temp_cmd_tpl", "color_temp_command_template"));
        st(F_CT, T("clr_temp_stat_t", "color_temp_state_topic"), S("clr_temp_val_tpl", "color_temp_value_template"));
        cm(F_RGB, T("rgb_cmd_t", "rgb_command_topic"), S("rgb_cmd_tpl", "rgb_command_template"));
        st(F_RGB, T("rgb_stat_t", "rgb_state_topic"), S("rgb_val_tpl", "rgb_value_template"));
        cm(F_HS, T("hs_cmd_t", "hs_command_topic"), "");
        st(F_HS, T("hs_stat_t", "hs_state_topic"), S("hs_val_tpl", "hs_value_template"));
        dim = cmd_of(e, F_BRI) != nullptr;
        ct = cmd_of(e, F_CT) != nullptr;
        rgb = cmd_of(e, F_RGB) || cmd_of(e, F_HS);
      }
      e.json_hs = hs_only;
      e.lt = rgb ? SAT_LT_RGB : ct ? SAT_LT_CCT : dim ? SAT_LT_DIM : SAT_LT_NONE;
      break;
    }
    case C_COVER: {
      e.pl_on = S("pl_open", "payload_open", "OPEN");
      e.pl_off = S("pl_cls", "payload_close", "CLOSE");
      e.pl_stop = S("pl_stop", "payload_stop", (has_key(o, "pl_stop") || has_key(o, "payload_stop")) ? "" : "STOP");
      e.st_on = S("stat_open", "state_open", "open");
      e.st_off = S("stat_clsd", "state_closed", "closed");
      e.st_opening = S("stat_opening", "state_opening", "opening");
      e.st_closing = S("stat_closing", "state_closing", "closing");
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      e.pos_open = ival(o, "pos_open", "position_open", 100);
      e.pos_closed = ival(o, "pos_clsd", "position_closed", 0);
      st(F_POS, T("pos_t", "position_topic"), S("pos_tpl", "position_template"));
      cm(F_POS, T("set_pos_t", "set_position_topic"), S("set_pos_tpl", "set_position_template"));
      if (valve && bval(o, "reports_position", nullptr) && !cmd_of(e, F_POS)) cm(F_POS, cmt, ctpl);
      break;
    }
    case C_CLIMATE:
      cm(F_MODE, T("mode_cmd_t", "mode_command_topic"), S("mode_cmd_tpl", "mode_command_template"));
      st(F_MODE, T("mode_stat_t", "mode_state_topic"), S("mode_stat_tpl", "mode_state_template"));
      st(F_ACT, T("act_t", "action_topic"), S("act_tpl", "action_template"));
      if (hum) {   // Luftbefeuchter/-entfeuchter: an/aus, Soll-Feuchte
        st(F_STATE, stt, vt);
        cm(F_STATE, cmt, ctpl);
        cm(F_TGT, T("hum_cmd_t", "target_humidity_command_topic"), S("hum_cmd_tpl", "target_humidity_command_template"));
        st(F_TGT, T("hum_stat_t", "target_humidity_state_topic"), S("hum_state_tpl", "target_humidity_state_template"));
        st(F_CUR, T("curr_hum_t", "current_humidity_topic"), S("curr_hum_tpl", "current_humidity_template"));
        e.vmin = fval(o, "min_hum", "min_humidity", 0);
        e.vmax = fval(o, "max_hum", "max_humidity", 100);
        e.vstep = 1;
        e.unit = "%";
        e.opts = list_of(o["modes"]);
      } else {
        cm(F_TGT, T("temp_cmd_t", "temperature_command_topic"), S("temp_cmd_tpl", "temperature_command_template"));
        st(F_TGT, T("temp_stat_t", "temperature_state_topic"), S("temp_stat_tpl", "temperature_state_template"));
        st(F_CUR, T("curr_temp_t", "current_temperature_topic"), S("curr_temp_tpl", "current_temperature_template"));
        cm(F_STATE, T("pow_cmd_t", "power_command_topic"), S("pow_cmd_tpl", "power_command_template"));
        bool fahr = S("temp_unit", "temperature_unit") == "F";
        e.unit = fahr ? "°F" : "°C";
        e.vmin = fval(o, "min_temp", nullptr, wh ? (fahr ? 110 : 43) : (fahr ? 45 : 7));
        e.vmax = fval(o, "max_temp", nullptr, wh ? (fahr ? 140 : 60) : (fahr ? 95 : 35));
        e.vstep = fval(o, "temp_step", nullptr, fval(o, "precision", nullptr, 0.5f));
        if (o["modes"].is<JsonArrayConst>()) e.opts = list_of(o["modes"]);
        else if (wh) e.opts.assign(std::begin(MODES_WH), std::end(MODES_WH));
        else if (cmd_of(e, F_MODE)) e.opts.assign(std::begin(MODES_CLIMATE), std::end(MODES_CLIMATE));
        if (!cmd_of(e, F_STATE) && !cmd_of(e, F_MODE)) e.on = true;   // nur Sollwert: immer "an"
      }
      if (e.vstep <= 0) e.vstep = 0.5f;
      break;
    case C_FAN:
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      cm(F_POS, T("pct_cmd_t", "percentage_command_topic"), S("pct_cmd_tpl", "percentage_command_template"));
      st(F_POS, T("pct_stat_t", "percentage_state_topic"), S("pct_val_tpl", "percentage_value_template"));
      e.vmin = fval(o, "spd_rng_min", "speed_range_min", 1);
      e.vmax = fval(o, "spd_rng_max", "speed_range_max", 100);
      cm(F_MODE, T("pr_mode_cmd_t", "preset_mode_command_topic"), S("pr_mode_cmd_tpl", "preset_mode_command_template"));
      st(F_MODE, T("pr_mode_stat_t", "preset_mode_state_topic"), S("pr_mode_val_tpl", "preset_mode_value_template"));
      e.opts = list_of(o["pr_modes"].isNull() ? o["preset_modes"] : o["pr_modes"]);
      break;
    case C_LOCK:
      e.pl_on = S("pl_lock", "payload_lock", "LOCK");
      e.pl_off = S("pl_unlk", "payload_unlock", "UNLOCK");
      e.st_on = S("stat_locked", "state_locked", "LOCKED");
      e.st_off = S("stat_unlocked", "state_unlocked", "UNLOCKED");
      e.st_opening = S("stat_locking", "state_locking", "LOCKING");
      e.st_closing = S("stat_unlocking", "state_unlocking", "UNLOCKING");
      st(F_STATE, stt, vt);
      cm(F_STATE, cmt, ctpl);
      break;
  }
  upsert(e);
}

// Konfiguration (unter Sperre): einzelne Entitaet oder geraetebasiert ("cmps")
void handle_config(const std::string &comp_s, const std::string &obj_key, const char *payload, size_t len) {
  if (!len) {   // leere Nachricht = entfernt
    remove_cfg(MQD_DISCO, obj_key);
    return;
  }
  ExtMem xm;
  JsonDocument d(&s_ps);
  if (deserializeJson(d, payload, len)) return;
  JsonVariantConst o = d.as<JsonVariantConst>();
  JsonVariantConst dev = o["dev"].isNull() ? o["device"] : o["dev"];
  if (comp_s != "device") {
    ha_entity(comp_s, obj_key, o, dev);
    return;
  }
  JsonVariantConst cmps = o["cmps"].isNull() ? o["components"] : o["cmps"];
  if (!cmps.is<JsonObjectConst>()) return;
  std::set<std::string> keep;
  for (JsonPairConst kv : cmps.as<JsonObjectConst>()) {
    // gemeinsame Angaben des Geraets (Topics, Erreichbarkeit …) erben, eigene gehen vor
    JsonDocument c(&s_ps);
    for (JsonPairConst top : o.as<JsonObjectConst>()) {
      const char *k = top.key().c_str();
      if (!strcmp(k, "cmps") || !strcmp(k, "components") || !strcmp(k, "dev") || !strcmp(k, "device")) continue;
      c[k] = top.value();
    }
    for (JsonPairConst x : kv.value().as<JsonObjectConst>()) c[x.key().c_str()] = x.value();
    std::string p = sstr(c.as<JsonVariantConst>(), "p", "platform");
    std::string uid = sstr(c.as<JsonVariantConst>(), "uniq_id", "unique_id");
    if (uid.empty()) {
      uid = obj_key + "|" + kv.key().c_str();
      c["uniq_id"] = uid;
    }
    keep.insert(uid);
    ha_entity(p, obj_key + "|" + kv.key().c_str(), c.as<JsonVariantConst>(), dev);
  }
  remove_cfg(MQD_DISCO, obj_key, &keep);
}

// ---------------------------------------------------------------- Tasmota (eigene Discovery)
std::string repl(std::string s, const char *what, const std::string &with) {
  size_t p;
  while ((p = s.find(what)) != std::string::npos) s.replace(p, strlen(what), with);
  return s;
}

void tas_ent_common(Ent &e, const std::string &mac, const Tas &t, const std::string &cfg) {
  e.src = MQD_DISCO;
  e.cfg = cfg;
  e.dev = t.dev;
  e.dev_id = mac;
  e.st.push_back({F_AVAIL, t.tele + "LWT", ""});
  e.pl_navail = t.ofln;
}

void tas_sensors(const std::string &mac, const char *payload, size_t len);

void tas_config(const std::string &mac, const char *payload, size_t len) {
  const std::string cfg = "tas/" + mac;
  if (!len) {
    remove_cfg(MQD_DISCO, cfg);
    s_tas.erase(mac);
    return;
  }
  ExtMem xm;
  JsonDocument d(&s_ps);
  if (deserializeJson(d, payload, len)) return;
  std::string topic = d["t"] | "", ft = d["ft"] | "%prefix%/%topic%/";
  if (topic.empty()) return;
  std::string tp[3] = {"cmnd", "stat", "tele"};
  for (int i = 0; i < 3; i++)
    if (d["tp"][i].is<const char *>()) tp[i] = d["tp"][i].as<const char *>();
  auto full = [&](int i) {
    std::string r = repl(repl(repl(repl(ft, "%prefix%", tp[i]), "%topic%", topic), "%hostname%", d["hn"] | ""), "%id%", mac);
    if (r.empty() || r.back() != '/') r += '/';
    return r;
  };
  Tas t;
  t.dev = d["dn"] | "Tasmota";
  t.cmnd = full(0);
  t.stat = full(1);
  t.tele = full(2);
  t.onln = d["onln"] | "Online";
  t.ofln = d["ofln"] | "Offline";
  s_tas[mac] = t;
  std::string off = d["state"][0] | "OFF", on = d["state"][1] | "ON";
  JsonArrayConst rl = d["rl"];
  int npow = 0, nsh = 0;
  for (JsonVariantConst r : rl) {
    int x = r | 0;
    if (x) npow++;
    if (x == 3) nsh++;
  }
  int lt_st = d["lt_st"] | 0;
  std::set<std::string> keep;
  bool light_done = false;
  for (size_t i = 0; i < rl.size(); i++) {
    int r = rl[i] | 0;
    if (r != 1 && r != 2) continue;   // 3 = Rollo-Relais (unten)
    std::string pk = npow == 1 ? "POWER" : "POWER" + std::to_string(i + 1);
    Ent e;
    tas_ent_common(e, mac, t, cfg + "|" + pk);
    e.uid = mac + "_" + pk;
    const char *fn = d["fn"][i].is<const char *>() ? d["fn"][i].as<const char *>() : nullptr;
    e.name = fn && *fn ? std::string(fn) : (npow > 1 ? t.dev + " " + std::to_string(i + 1) : t.dev);
    e.pl_on = on;
    e.pl_off = off;
    e.st_on = on;
    e.st_off = off;
    e.cmd.push_back({F_STATE, t.cmnd + pk, ""});
    e.st.push_back({F_STATE, t.stat + pk, ""});
    e.st.push_back({F_STATE, t.stat + "RESULT", "{{ value_json." + pk + " }}"});
    e.st.push_back({F_STATE, t.tele + "STATE", "{{ value_json." + pk + " }}"});
    if (r == 2 && !light_done) {
      light_done = true;
      e.comp = C_LIGHT;
      e.bri_scale = 100;
      e.cmd.push_back({F_BRI, t.cmnd + "Dimmer", ""});
      e.st.push_back({F_BRI, t.stat + "RESULT", "{{ value_json.Dimmer }}"});
      e.st.push_back({F_BRI, t.tele + "STATE", "{{ value_json.Dimmer }}"});
      if (lt_st == 2 || lt_st == 5) {
        e.cmd.push_back({F_CT, t.cmnd + "CT", ""});
        e.st.push_back({F_CT, t.stat + "RESULT", "{{ value_json.CT }}"});
        e.st.push_back({F_CT, t.tele + "STATE", "{{ value_json.CT }}"});
      }
      if (lt_st >= 3) {
        e.cmd.push_back({F_HSB, t.cmnd + "HSBColor", ""});
        e.st.push_back({F_HSB, t.stat + "RESULT", "{{ value_json.HSBColor }}"});
        e.st.push_back({F_HSB, t.tele + "STATE", "{{ value_json.HSBColor }}"});
      }
      e.lt = lt_st >= 3 ? SAT_LT_RGB : lt_st == 2 ? SAT_LT_CCT : SAT_LT_DIM;
    } else {
      e.comp = C_SWITCH;
    }
    keep.insert(e.uid);
    upsert(e);
  }
  for (int s = 1; s <= (nsh + 1) / 2; s++) {   // Rollos: je zwei Relais
    std::string n = std::to_string(s), sh = "Shutter" + n;
    Ent e;
    tas_ent_common(e, mac, t, cfg + "|" + sh);
    e.comp = C_COVER;
    e.uid = mac + "_" + sh;
    e.name = nsh > 2 ? t.dev + " " + tr("Rollo") + " " + n : t.dev;
    e.cmd.push_back({F_OPEN, t.cmnd + "ShutterOpen" + n, ""});
    e.cmd.push_back({F_CLOSE, t.cmnd + "ShutterClose" + n, ""});
    e.cmd.push_back({F_STOP, t.cmnd + "ShutterStop" + n, ""});
    e.cmd.push_back({F_POS, t.cmnd + "ShutterPosition" + n, ""});
    e.pl_stop = "STOP";
    for (const std::string &tt : {t.stat + "RESULT", t.tele + "SENSOR"}) {
      e.st.push_back({F_POS, tt, "{{ value_json." + sh + ".Position }}"});
      e.st.push_back({F_DIR, tt, "{{ value_json." + sh + ".Direction }}"});
    }
    e.st.push_back({F_POS, t.stat + "STATUS10", "{{ value_json.StatusSNS." + sh + ".Position }}"});
    keep.insert(e.uid);
    upsert(e);
  }
  remove_cfg(MQD_DISCO, cfg, &keep);   // Sensoren ("tas/<mac>/s|…") sind nicht betroffen
  s_queries.push_back({t.cmnd + "STATE", ""});
  s_queries.push_back({t.cmnd + "STATUS", "10"});
  auto w = s_tas_wait.find(mac);   // Sensoren kamen zuerst
  if (w != s_tas_wait.end()) {
    std::string p;
    p.swap(w->second);
    s_tas_wait.erase(w);
    tas_sensors(mac, p.c_str(), p.size());
  }
}

struct TasKey {
  const char *k, *de, *unit, *dc;
};
const TasKey TAS_KEYS[] = {
    {"Temperature", "Temperatur", "°C", "temperature"},
    {"DewPoint", "Taupunkt", "°C", "temperature"},
    {"Humidity", "Luftfeuchte", "%", "humidity"},
    {"Pressure", "Luftdruck", "hPa", "pressure"},
    {"SeaPressure", "Luftdruck (Meereshöhe)", "hPa", "pressure"},
    {"Illuminance", "Helligkeit", "lx", ""},
    {"CarbonDioxide", "CO₂", "ppm", "carbon_dioxide"},
    {"eCO2", "CO₂", "ppm", "carbon_dioxide"},
    {"TVOC", "VOC", "ppb", ""},
    {"Voltage", "Spannung", "V", "voltage"},
    {"Current", "Strom", "A", "current"},
    {"Power", "Leistung", "W", "power"},
    {"ApparentPower", "Scheinleistung", "VA", ""},
    {"ReactivePower", "Blindleistung", "var", ""},
    {"Factor", "Leistungsfaktor", "", ""},
    {"Frequency", "Frequenz", "Hz", ""},
    {"Today", "Energie heute", "kWh", "energy"},
    {"Yesterday", "Energie gestern", "kWh", "energy"},
    {"Total", "Energie gesamt", "kWh", "energy"},
    {"Distance", "Entfernung", "cm", ""},
    {"Moisture", "Feuchte", "%", "moisture"},
    {"Weight", "Gewicht", "kg", "weight"},
    {"PM2.5", "Feinstaub PM2,5", "µg/m³", ""},
    {"PM10", "Feinstaub PM10", "µg/m³", ""},
};

void tas_sensor(const std::string &mac, const Tas &t, const std::string &k1, const std::string &k2, bool binary,
                const std::string &temp_unit, const std::string &press_unit, std::set<std::string> &keep) {
  Ent e;
  tas_ent_common(e, mac, t, "tas/" + mac + "/s|" + k1 + (k2.empty() ? "" : "." + k2));
  e.uid = mac + "_" + k1 + (k2.empty() ? "" : "_" + k2);
  std::string path = "['" + k1 + "']" + (k2.empty() ? "" : "['" + k2 + "']");
  e.st.push_back({F_STATE, t.tele + "SENSOR", "{{ value_json" + path + " }}"});
  e.st.push_back({F_STATE, t.stat + "STATUS10", "{{ value_json.StatusSNS" + path + " }}"});
  const std::string &leaf = k2.empty() ? k1 : k2;
  std::string label = leaf;
  if (binary) {
    e.comp = C_BINARY;
  } else {
    e.comp = C_SENSOR;
    for (auto &x : TAS_KEYS)
      if (leaf == x.k) {
        label = tr(x.de);
        e.unit = x.unit;
        e.dev_cla = x.dc;
      }
    if ((leaf == "Temperature" || leaf == "DewPoint") && temp_unit == "F") e.unit = "°F";
    if ((leaf == "Pressure" || leaf == "SeaPressure") && !press_unit.empty()) e.unit = press_unit;
  }
  e.name = t.dev + " " + (k2.empty() || k1 == "ENERGY" ? label : k1 + " " + label);
  keep.insert(e.uid);
  upsert(e);
}

void tas_sensors(const std::string &mac, const char *payload, size_t len) {
  const std::string cfg = "tas/" + mac + "/s";
  if (!len) {
    remove_cfg(MQD_DISCO, cfg);
    return;
  }
  auto it = s_tas.find(mac);
  if (it == s_tas.end()) {   // Konfiguration fehlt noch: aufheben
    s_tas_wait[mac] = std::string(payload, len);
    return;
  }
  const Tas t = it->second;
  ExtMem xm;
  JsonDocument d(&s_ps);
  if (deserializeJson(d, payload, len)) return;
  JsonObjectConst sn = d["sn"];
  std::string tu = sn["TempUnit"] | "C", pu = sn["PressureUnit"] | "";
  std::set<std::string> keep;
  for (JsonPairConst kv : sn) {
    std::string k1 = kv.key().c_str();
    if (k1 == "Time" || (k1.size() > 4 && k1.compare(k1.size() - 4, 4, "Unit") == 0)) continue;
    JsonVariantConst v = kv.value();
    if (v.is<JsonObjectConst>()) {
      for (JsonPairConst kv2 : v.as<JsonObjectConst>()) {
        std::string k2 = kv2.key().c_str();
        if (k2 == "Id" || k2 == "TotalStartTime") continue;
        if (kv2.value().is<float>()) tas_sensor(mac, t, k1, k2, false, tu, pu, keep);
        else if (kv2.value().is<const char *>()) {
          std::string s = kv2.value().as<const char *>();
          if (s == "ON" || s == "OFF") tas_sensor(mac, t, k1, k2, true, tu, pu, keep);
        }
      }
    } else if (v.is<float>()) {
      tas_sensor(mac, t, k1, "", false, tu, pu, keep);
    } else if (v.is<const char *>()) {
      std::string s = v.as<const char *>();
      if (s == "ON" || s == "OFF") tas_sensor(mac, t, k1, "", true, tu, pu, keep);   // Switch1 …
    }
  }
  remove_cfg(MQD_DISCO, cfg, &keep);
}

// ---------------------------------------------------------------- Zigbee2MQTT
struct Z2mName {
  const char *p, *de, *dc;
};
const Z2mName Z2M_NAMES[] = {
    {"temperature", "Temperatur", "temperature"},
    {"local_temperature", "Temperatur", "temperature"},
    {"device_temperature", "Gerätetemperatur", "temperature"},
    {"humidity", "Luftfeuchte", "humidity"},
    {"soil_moisture", "Bodenfeuchte", "moisture"},
    {"pressure", "Luftdruck", "pressure"},
    {"battery", "Akku", ""},
    {"voltage", "Spannung", "voltage"},
    {"power", "Leistung", "power"},
    {"current", "Strom", "current"},
    {"energy", "Energie", "energy"},
    {"illuminance", "Helligkeit", ""},
    {"illuminance_lux", "Helligkeit", ""},
    {"co2", "CO₂", "carbon_dioxide"},
    {"voc", "VOC", ""},
    {"pm25", "Feinstaub PM2,5", ""},
    {"contact", "Kontakt", ""},
    {"occupancy", "Bewegung", ""},
    {"presence", "Anwesenheit", ""},
    {"water_leak", "Wasser", ""},
    {"smoke", "Rauch", ""},
    {"gas", "Gas", ""},
    {"vibration", "Vibration", ""},
    {"tamper", "Sabotage", ""},
    {"battery_low", "Akku schwach", ""},
    {"action", "Aktion", ""},
};

Ent z2m_ent(Comp c, const std::string &ieee, const std::string &fname, const std::string &key, const std::string &label,
            const std::string &st, const std::string &av) {
  Ent e;
  e.src = MQD_Z2M;
  e.comp = c;
  e.uid = ieee + "/" + key;
  e.cfg = ieee;
  e.dev = fname;
  e.dev_id = ieee;
  e.name = fname + " " + label;
  e.esc = true;
  e.st.push_back({F_AVAIL, av, ""});
  (void)st;
  return e;
}

std::string z2m_label(JsonVariantConst f, const std::string &prop, std::string *dc) {
  std::string name = f["name"] | prop.c_str();
  for (auto &x : Z2M_NAMES)
    if (name == x.p) {
      if (dc) *dc = x.dc;
      std::string l = tr(x.de);
      const char *ep = f["endpoint"].is<const char *>() ? f["endpoint"].as<const char *>() : nullptr;
      return ep ? l + " " + ep : l;
    }
  std::string l = f["label"] | name.c_str();
  const char *ep = f["endpoint"].is<const char *>() ? f["endpoint"].as<const char *>() : nullptr;
  return ep && l.find(ep) == std::string::npos ? l + " " + ep : l;
}

std::string jv(const std::string &p) { return "{{ value_json." + p + " }}"; }
std::string jset_s(const std::string &p) { return "{\"" + p + "\": \"{{ value }}\"}"; }
std::string jset_n(const std::string &p) { return "{\"" + p + "\": {{ value }}}"; }

void z2m_generic(JsonVariantConst f, const std::string &ieee, const std::string &fname, const std::string &st,
                 const std::string &set, const std::string &av, std::vector<Ent> &out, std::string &get) {
  std::string t = f["type"] | "", p = f["property"] | "", cat = f["category"] | "";
  // Einstellungen des Geraets und Diagnose (Funkqualitaet, Spannung …) nicht – ausser dem Akkustand
  if (p.empty() || p == "linkquality" || cat == "config" ||
      (cat == "diagnostic" && p != "battery" && p != "battery_low"))
    return;
  int access = f["access"] | 1;
  bool pub = access & 1, wr = access & 2;
  if (!pub && !wr) return;
  if (access & 4) get += (get.empty() ? "\"" : ",\"") + p + "\":\"\"";
  std::string dc;
  std::string label = z2m_label(f, p, &dc);
  if (t == "numeric") {
    Ent e = z2m_ent(wr ? C_NUMBER : C_SENSOR, ieee, fname, p, label, st, av);
    e.unit = f["unit"] | "";
    e.dev_cla = dc;
    if (pub) e.st.push_back({F_STATE, st, jv(p)});
    if (wr) {
      e.cmd.push_back({F_STATE, set, jset_n(p)});
      e.vmin = f["value_min"] | 0.f;
      e.vmax = f["value_max"] | 100.f;
      e.vstep = f["value_step"] | 1.f;
      if (e.vstep <= 0) e.vstep = 1;
    }
    out.push_back(std::move(e));
  } else if (t == "binary") {
    if (!pub) return;
    JsonVariantConst vo = f["value_on"], vf = f["value_off"];
    bool isb = vo.is<bool>();
    std::string on_s = isb ? (vo.as<bool>() ? "ON" : "OFF") : vo.as<std::string>();
    std::string off_s = isb ? (vf.as<bool>() ? "ON" : "OFF") : vf.as<std::string>();
    Ent e = z2m_ent(wr ? C_SWITCH : C_BINARY, ieee, fname, p, label, st, av);
    e.st_on = on_s;
    e.st_off = off_s;
    e.st.push_back({F_STATE, st, jv(p)});
    if (wr) {
      e.pl_on = isb ? (vo.as<bool>() ? "true" : "false") : on_s;
      e.pl_off = isb ? (vf.as<bool>() ? "true" : "false") : off_s;
      e.cmd.push_back({F_STATE, set, isb ? jset_n(p) : jset_s(p)});
    }
    e.contact = p.compare(0, 7, "contact") == 0;
    out.push_back(std::move(e));
  } else if (t == "enum") {
    std::vector<std::string> vals = list_of(f["values"]);
    if (!pub && vals.size() == 1) {   // nur ein Befehl (z. B. "identify"): Knopf
      Ent e = z2m_ent(C_BUTTON, ieee, fname, p, label, st, av);
      e.pl_on = vals[0];
      e.cmd.push_back({F_STATE, set, jset_s(p)});
      out.push_back(std::move(e));
      return;
    }
    Ent e = z2m_ent(wr ? C_SELECT : C_SENSOR, ieee, fname, p, label, st, av);
    if (pub) e.st.push_back({F_STATE, st, jv(p)});
    if (wr) {
      e.cmd.push_back({F_STATE, set, jset_s(p)});
      e.opts = vals;
    }
    out.push_back(std::move(e));
  } else if (t == "text") {
    Ent e = z2m_ent(wr ? C_TEXT : C_SENSOR, ieee, fname, p, label, st, av);
    if (pub) e.st.push_back({F_STATE, st, jv(p)});
    if (wr) e.cmd.push_back({F_STATE, set, jset_s(p)});
    out.push_back(std::move(e));
  }
}

void z2m_expose(JsonVariantConst ex, const std::string &ieee, const std::string &fname, const std::string &st,
                const std::string &set, const std::string &av, std::vector<Ent> &out, std::string &get) {
  std::string t = ex["type"] | "";
  if (t == "light" || t == "switch") return;   // kennt z2m.cpp
  std::string ep = ex["endpoint"] | "";
  std::string sfx = ep.empty() ? "" : " " + ep;
  JsonArrayConst fs = ex["features"];
  auto feat = [&](const char *name) -> JsonVariantConst {
    for (JsonVariantConst f : fs)
      if (!strcmp(f["name"] | "", name)) return f;
    return JsonVariantConst();
  };
  if (t == "cover") {
    Ent e = z2m_ent(C_COVER, ieee, fname, "cover" + ep, std::string(tr("Rollo")) + sfx, st, av);
    e.pl_on = "OPEN";
    e.pl_off = "CLOSE";
    e.pl_stop = "STOP";
    e.st_on = "OPEN";
    e.st_off = "CLOSE";
    JsonVariantConst s = feat("state"), p = feat("position");
    if (!s.isNull()) {
      std::string pp = s["property"] | "state";
      e.st.push_back({F_STATE, st, jv(pp)});
      e.cmd.push_back({F_STATE, set, jset_s(pp)});
    }
    if (!p.isNull()) {
      std::string pp = p["property"] | "position";
      e.st.push_back({F_POS, st, jv(pp)});
      if ((p["access"] | 1) & 2) e.cmd.push_back({F_POS, set, jset_n(pp)});
    }
    out.push_back(std::move(e));
  } else if (t == "lock") {
    JsonVariantConst s = feat("state");
    if (s.isNull()) return;
    std::string pp = s["property"] | "state";
    Ent e = z2m_ent(C_LOCK, ieee, fname, "lock" + ep, std::string(tr("Schloss")) + sfx, st, av);
    e.pl_on = e.st_on = s["value_on"] | "LOCK";
    e.pl_off = e.st_off = s["value_off"] | "UNLOCK";
    e.st_opening.clear();
    e.st_closing.clear();
    e.st.push_back({F_STATE, st, jv(pp)});
    e.cmd.push_back({F_STATE, set, jset_s(pp)});
    out.push_back(std::move(e));
  } else if (t == "climate") {
    Ent e = z2m_ent(C_CLIMATE, ieee, fname, "climate" + ep, std::string(tr("Thermostat")) + sfx, st, av);
    e.unit = "°C";
    e.vmin = 5;
    e.vmax = 30;
    e.vstep = 0.5f;
    bool tgt = false;
    for (JsonVariantConst f : fs) {
      std::string n = f["name"] | "", pp = f["property"] | n.c_str();
      int acc = f["access"] | 1;
      if (n == "local_temperature") e.st.push_back({F_CUR, st, jv(pp)});
      else if (!tgt && (n == "occupied_heating_setpoint" || n == "current_heating_setpoint" || n == "occupied_cooling_setpoint")) {
        tgt = true;
        e.st.push_back({F_TGT, st, jv(pp)});
        if (acc & 2) e.cmd.push_back({F_TGT, set, jset_n(pp)});
        e.vmin = f["value_min"] | e.vmin;
        e.vmax = f["value_max"] | e.vmax;
        e.vstep = f["value_step"] | e.vstep;
      } else if (n == "system_mode") {
        e.st.push_back({F_MODE, st, jv(pp)});
        if (acc & 2) e.cmd.push_back({F_MODE, set, jset_s(pp)});
        e.opts = list_of(f["values"]);
      } else if (n == "running_state") {
        e.st.push_back({F_ACT, st, jv(pp)});
      }
    }
    if (e.vstep <= 0) e.vstep = 0.5f;
    if (!cmd_of(e, F_MODE)) e.on = true;
    out.push_back(std::move(e));
  } else if (t == "fan") {
    Ent e = z2m_ent(C_FAN, ieee, fname, "fan" + ep, std::string(tr("Lüfter")) + sfx, st, av);
    JsonVariantConst s = feat("state"), m = feat("mode");
    if (!s.isNull()) {
      std::string pp = s["property"] | "fan_state";
      e.st.push_back({F_STATE, st, jv(pp)});
      e.cmd.push_back({F_STATE, set, jset_s(pp)});
    }
    if (!m.isNull()) {
      std::string pp = m["property"] | "fan_mode";
      e.st.push_back({F_MODE, st, jv(pp)});
      e.cmd.push_back({F_MODE, set, jset_s(pp)});
      e.opts = list_of(m["values"]);
    }
    out.push_back(std::move(e));
  } else if (t == "numeric" || t == "binary" || t == "enum" || t == "text") {
    z2m_generic(ex, ieee, fname, st, set, av, out, get);
  }
}

// Bestand der Quelle Zigbee2MQTT ersetzen (Zustand und Nummern bleiben)
void z2m_replace(std::vector<Ent> &list) {
  Store &s = s_st[MQD_Z2M];
  std::vector<Ent> old;
  old.swap(s.ents);
  for (auto &e : list) {
    for (auto &x : old)
      if (x.uid == e.uid && x.comp == e.comp) {
        copy_state(e, x);
        break;
      }
    if (s.ents.size() >= MAX_ENTS[MQD_Z2M]) {
      s_skipped++;
      continue;
    }
    e.idx = idx_for(s, e.uid, kind_of(e.comp));
    if (!e.idx) continue;
    s.ents.push_back(std::move(e));
  }
  rebuild_topics();
  // alle Topics anbieten (der Arbeits-Task abonniert nur, was noch fehlt)
  for (auto &e : s.ents)
    for (auto &c : e.st)
      if (std::find(s_new_topics.begin(), s_new_topics.end(), c.t) == s_new_topics.end()) s_new_topics.push_back(c.t);
  s_ver++;
}

// Zwischenspeicher: nur die Beschreibung, kein Zustand
void z2m_save(const std::string &base) {
  JsonDocument doc(&s_ps);
  doc["base"] = base;
  JsonArray a = doc["e"].to<JsonArray>();
  for (auto &e : s_st[MQD_Z2M].ents) {
    JsonObject o = a.add<JsonObject>();
    o["c"] = (int)e.comp;
    o["u"] = e.uid;
    o["n"] = e.name;
    o["d"] = e.dev;
    o["i"] = e.dev_id;
    if (!e.unit.empty()) o["un"] = e.unit;
    if (!e.dev_cla.empty()) o["dc"] = e.dev_cla;
    if (e.pl_on != "ON") o["po"] = e.pl_on;
    if (e.pl_off != "OFF") o["pf"] = e.pl_off;
    if (!e.pl_stop.empty()) o["ps"] = e.pl_stop;
    if (!e.st_on.empty()) o["so"] = e.st_on;
    if (!e.st_off.empty()) o["sf"] = e.st_off;
    if (e.contact) o["ct"] = 1;
    if (e.on) o["on"] = 1;   // Thermostat ohne Betriebsart: immer an
    if (e.comp == C_NUMBER || e.comp == C_CLIMATE) {
      o["v0"] = e.vmin;
      o["v1"] = e.vmax;
      o["vs"] = e.vstep;
    }
    JsonArray s = o["s"].to<JsonArray>();
    for (auto &c : e.st) {
      JsonArray x = s.add<JsonArray>();
      x.add(c.f);
      x.add(c.t);
      x.add(c.tpl);
    }
    JsonArray m = o["m"].to<JsonArray>();
    for (auto &c : e.cmd) {
      JsonArray x = m.add<JsonArray>();
      x.add(c.f);
      x.add(c.t);
      x.add(c.tpl);
    }
    if (!e.opts.empty()) {
      JsonArray op = o["o"].to<JsonArray>();
      for (auto &x : e.opts) op.add(x);
    }
  }
  File f = LittleFS.open("/z2m_extra.tmp", "w");
  if (!f) return;
  size_t n = serializeJson(doc, f);
  f.close();
  LittleFS.remove(Z2M_CACHE);
  if (n) LittleFS.rename("/z2m_extra.tmp", Z2M_CACHE);
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich

void mqd_begin() {
  if (!s_mx) s_mx = xSemaphoreCreateRecursiveMutex();
  Preferences p;
  if (p.begin("mqdisco", true)) {
    s_on = p.getBool("on", false);
    s_pre = p.getString("pre", "homeassistant").c_str();
    p.end();
  }
  if (s_pre.empty()) s_pre = "homeassistant";
  map_load(s_st[MQD_DISCO], "map2", true);
  map_load(s_st[MQD_Z2M], "zmap", false);
}

bool mqd_enabled() { return s_on; }
std::string mqd_prefix() {
  Lock l;
  return s_pre;
}

void mqd_set(bool on, const std::string &prefix) {
  std::string pre = prefix;
  while (!pre.empty() && (pre.back() == '/' || pre.back() == ' ')) pre.pop_back();
  if (pre.empty()) pre = "homeassistant";
  bool changed;
  {
    Lock l;
    changed = on != s_on || pre != s_pre;
    s_on = on;
    s_pre = pre;
    if (changed) {
      s_st[MQD_DISCO].ents.clear();
      rebuild_topics();
      s_new_topics.clear();
      s_soc_devs.clear();
      s_tas.clear();
      s_tas_wait.clear();
      s_skipped = 0;
      s_ver++;
    }
  }
  Preferences p;
  if (p.begin("mqdisco", false)) {
    p.putBool("on", on);
    p.putString("pre", pre.c_str());
    p.end();
  }
  if (changed) z2m_restart();   // neu abonnieren
}

MqdInfo mqd_info() {
  Lock l;
  MqdInfo r;
  r.entities = s_st[MQD_DISCO].ents.size();
  std::set<std::string> devs;
  for (auto &e : s_st[MQD_DISCO].ents) devs.insert(e.dev_id);
  r.devices = devs.size();
  r.skipped = s_skipped;
  return r;
}

std::vector<std::string> mqd_topics() {
  if (!s_mx) return {};
  Lock l;
  std::vector<std::string> t;
  if (s_on) {
    t = {s_pre + "/+/+/config", s_pre + "/+/+/+/config", "tasmota/discovery/+/config", "tasmota/discovery/+/sensors"};
  }
  for (auto &e : s_by_topic) t.push_back(e.first);
  s_new_topics.clear();
  return t;
}

std::vector<std::string> mqd_take_new_topics() {
  if (!s_mx) return {};
  // Punktnummern gesammelt speichern (nicht bei jeder neuen Entitaet in den Flash schreiben)
  if (millis() - s_map_save_ms > 5000) {
    Lock l;
    for (uint8_t s = 0; s < 2; s++)
      if (s_st[s].map_dirty) {
        s_st[s].map_dirty = false;
        s_map_save_ms = millis();
        map_save(s_st[s], s ? "zmap" : "map2");
      }
  }
  Lock l;
  std::vector<std::string> t;
  t.swap(s_new_topics);
  return t;
}

void mqd_after_subscribe() {
  std::vector<std::pair<std::string, std::string>> q;
  {
    if (!s_mx) return;
    Lock l;
    q.swap(s_queries);
  }
  for (auto &x : q) z2m_publish(x.first, x.second);
}

bool mqd_wants_topic(const std::string &topic) {
  if (!s_mx) return false;
  Lock l;
  return s_by_topic.count(topic) > 0;
}

bool mqd_handle(const std::string &topic, const char *payload, size_t len) {
  if (!s_mx) return false;
  Lock l;
  if (s_on) {
    const std::string pre = s_pre + "/";
    if (topic.compare(0, pre.size(), pre) == 0 && topic.size() > 7 && topic.compare(topic.size() - 7, 7, "/config") == 0) {
      // <praefix>/<art>/[<knoten>/]<objekt>/config
      std::string rest = topic.substr(pre.size(), topic.size() - pre.size() - 7);
      size_t s = rest.find('/');
      if (s == std::string::npos) return true;
      handle_config(rest.substr(0, s), rest, payload, len);
      return true;
    }
    static const std::string TD = "tasmota/discovery/";
    if (topic.compare(0, TD.size(), TD) == 0) {
      std::string rest = topic.substr(TD.size());
      size_t s = rest.find('/');
      if (s != std::string::npos) {
        std::string mac = rest.substr(0, s), what = rest.substr(s + 1);
        if (what == "config") tas_config(mac, payload, len);
        else if (what == "sensors") tas_sensors(mac, payload, len);
      }
      return true;
    }
  }
  auto it = s_by_topic.find(topic);
  if (it == s_by_topic.end()) return false;
  Msg m(payload, len);
  for (uint32_t id : it->second) {
    uint8_t src = id >> 16;
    size_t i = id & 0xFFFF;
    if (src > 1 || i >= s_st[src].ents.size()) continue;
    Ent &e = s_st[src].ents[i];
    for (auto &c : e.st)
      if (c.t == topic) on_state(e, c, m);
  }
  return true;
}

// ---------------------------------------------------------------- Zigbee2MQTT
void mqd_z2m_devices(const void *json_array, const std::string &base) {
  if (!s_mx || !json_array) return;
  JsonArrayConst devs = *(const JsonArrayConst *)json_array;
  ExtMem xm;
  std::vector<Ent> list;
  std::vector<std::pair<std::string, std::string>> gets;
  for (JsonVariantConst d : devs) {
    if (strcmp(d["type"] | "", "Coordinator") == 0 || (d["disabled"] | false)) continue;
    JsonVariantConst def = d["definition"];
    if (def.isNull()) continue;
    std::string ieee = d["ieee_address"] | "", fname = d["friendly_name"] | "";
    if (ieee.empty() || fname.empty()) continue;
    std::string st = base + "/" + fname, get;
    for (JsonVariantConst ex : def["exposes"].as<JsonArrayConst>())
      z2m_expose(ex, ieee, fname, st, st + "/set", st + "/availability", list, get);
    if (!get.empty()) gets.push_back({st + "/get", "{" + get + "}"});
  }
  {
    Lock l;
    z2m_replace(list);
    s_z2m_base = base;
    s_z2m_loaded = true;
    for (auto &g : gets) s_queries.push_back(g);
    z2m_save(base);
  }
  log_i("Zigbee2MQTT: %u Sensoren/Bedienelemente", (unsigned)s_st[MQD_Z2M].ents.size());
}

bool mqd_z2m_load(const std::string &base) {
  if (!s_mx) return true;
  {
    Lock l;
    if (s_z2m_loaded && s_z2m_base == base) return true;
  }
  File f = LittleFS.open(Z2M_CACHE, "r");
  if (!f) return false;
  JsonDocument doc(&s_ps);
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err || base != (doc["base"] | "")) return false;
  ExtMem xm;
  std::vector<Ent> list;
  for (JsonObjectConst o : doc["e"].as<JsonArrayConst>()) {
    Ent e;
    e.src = MQD_Z2M;
    e.comp = (Comp)(o["c"] | 0);
    e.uid = o["u"] | "";
    e.name = o["n"] | "";
    e.dev = o["d"] | "";
    e.dev_id = o["i"] | "";
    e.cfg = e.dev_id;
    e.unit = o["un"] | "";
    e.dev_cla = o["dc"] | "";
    e.pl_on = o["po"] | "ON";
    e.pl_off = o["pf"] | "OFF";
    e.pl_stop = o["ps"] | "";
    e.st_on = o["so"] | "";
    e.st_off = o["sf"] | "";
    e.contact = o["ct"] | 0;
    e.on = o["on"] | 0;
    e.esc = true;
    e.vmin = o["v0"] | 0.f;
    e.vmax = o["v1"] | 100.f;
    e.vstep = o["vs"] | 1.f;
    for (JsonArrayConst x : o["s"].as<JsonArrayConst>()) e.st.push_back({(uint8_t)(x[0] | 0), x[1] | "", x[2] | ""});
    for (JsonArrayConst x : o["m"].as<JsonArrayConst>()) e.cmd.push_back({(uint8_t)(x[0] | 0), x[1] | "", x[2] | ""});
    e.opts = list_of(o["o"]);
    if (!e.uid.empty()) list.push_back(std::move(e));
  }
  Lock l;
  z2m_replace(list);
  s_z2m_base = base;
  s_z2m_loaded = true;
  return true;
}

// ---------------------------------------------------------------- Punkte
std::string mqd_mode_text(const std::string &m) {
  static const char *const T[][2] = {
      {"off", "Aus"}, {"heat", "Heizen"}, {"cool", "Kühlen"}, {"auto", "Automatik"}, {"dry", "Entfeuchten"},
      {"fan_only", "Lüften"}, {"heat_cool", "Heizen/Kühlen"}, {"eco", "Eco"}, {"electric", "Elektrisch"},
      {"gas", "Gas"}, {"heat_pump", "Wärmepumpe"}, {"high_demand", "Hoher Bedarf"}, {"performance", "Leistung"},
      {"heating", "heizt"}, {"cooling", "kühlt"}, {"idle", "Leerlauf"}, {"drying", "entfeuchtet"}, {"fan", "lüftet"},
      {"low", "Niedrig"}, {"medium", "Mittel"}, {"high", "Hoch"}, {"on", "An"}, {"smart", "Smart"},
      {"comfort", "Komfort"}, {"away", "Abwesend"}, {"boost", "Boost"}, {"sleep", "Schlafen"}, {"home", "Zuhause"},
      {"manual", "Manuell"}, {"schedule", "Zeitplan"}, {"normal", "Normal"},
  };
  for (auto &x : T)
    if (eq_ci(m, x[0])) return tr(x[1]);
  return m;
}

std::vector<SatPoint> mqd_points(uint8_t src) {
  std::vector<SatPoint> r;
  if (!s_mx || src > 1) return r;
  Lock l;
  if (src == MQD_DISCO && !s_on) return r;
  uint32_t now = millis();
  r.reserve(s_st[src].ents.size());
  for (auto &e : s_st[src].ents) {
    SatPoint p;
    p.kind = kind_of(e.comp);
    p.idx = e.idx;
    p.id = std::string(sat_kind_name(p.kind)) + std::to_string(e.idx);
    p.name = e.name;
    p.unit = e.unit;
    p.ok = e.has;
    p.on = e.on;
    p.age_s = e.has ? (int32_t)((now - e.ms) / 1000) : -1;
    switch (e.comp) {
      case C_SENSOR:
        p.cls = cls_of_dc(e.dev_cla, e.unit);
        p.value = e.val;
        p.ok = e.has && !isnan(e.val);
        if (e.has && isnan(e.val) && !e.text.empty()) {   // Text statt Zahl
          p.ctl = SPC_TEXT;
          p.status = e.text;
          p.ok = true;
        }
        break;
      case C_BINARY:
        p.cls = e.contact ? SC_BINARY : SC_ONOFF;
        break;
      case C_SWITCH:
        p.cls = SC_ONOFF;
        break;
      case C_LIGHT:
        p.cls = SC_ONOFF;
        if (e.lt >= SAT_LT_DIM) p.bri = e.bri < 0 ? 100 : std::max<int8_t>(1, e.bri);
        p.lt = e.lt >= SAT_LT_CCT ? e.lt : SAT_LT_NONE;
        p.ct = e.ct;
        p.hue = e.hue;
        p.hsat = e.hsat;
        break;
      case C_BUTTON:
        p.ctl = SPC_BUTTON;
        p.on = false;
        p.ok = true;
        break;
      case C_NUMBER:
        p.ctl = SPC_NUMBER;
        p.value = e.val;
        p.ok = e.has && !isnan(e.val);
        p.cls = cls_of_dc(e.dev_cla, e.unit);
        break;
      case C_SELECT:
        p.ctl = SPC_SELECT;
        p.status = mqd_mode_text(e.text);
        break;
      case C_TEXT:
        p.ctl = SPC_TEXT;
        p.status = e.text;
        break;
      case C_COVER:
        p.ctl = SPC_COVER;
        p.value = e.pos;
        if (e.moving > 0) p.status = tr("öffnet …");
        else if (e.moving < 0) p.status = tr("schließt …");
        break;
      case C_CLIMATE: {
        p.ctl = SPC_CLIMATE;
        p.value = e.val;
        std::string s;
        if (!isnan(e.tgt)) s = std::string(tr("Soll")) + " " + fmt(e.tgt, e.vstep) + (e.unit.empty() ? "" : "\xE2\x80\xAF" + e.unit);
        if (!e.mode.empty()) s += (s.empty() ? "" : " · ") + mqd_mode_text(e.mode);
        else if (!e.act.empty()) s += (s.empty() ? "" : " · ") + mqd_mode_text(e.act);
        p.status = s;
        break;
      }
      case C_FAN:
        p.ctl = SPC_FAN;
        if (cmd_of(e, F_POS)) p.bri = e.pos < 0 ? 100 : std::max<int8_t>(1, e.pos);
        if (!e.mode.empty()) p.status = mqd_mode_text(e.mode);
        break;
      case C_LOCK:
        p.ctl = SPC_LOCK;
        p.confirm_off = true;   // Entriegeln nur nach Rueckfrage
        if (e.moving > 0) p.status = tr("verriegelt …");
        else if (e.moving < 0) p.status = tr("entriegelt …");
        else if (!e.text.empty()) p.status = e.text;
        break;
    }
    if (!e.avail) p.status = tr("offline");
    r.push_back(p);
  }
  return r;
}

namespace {
struct Out {
  std::string t, p;
};
bool out_cmd(const Ent &e, uint8_t f, const std::string &v, std::vector<Out> &o) {
  const Chan *c = cmd_of(e, f);
  if (!c) return false;
  o.push_back({c->t, subst(c->tpl, e.esc ? json_esc(v) : v)});
  return true;
}
bool send_all(std::vector<Out> &o, std::string *err) {
  if (o.empty()) {
    if (err) *err = tr("Das kann dieses Gerät nicht.");
    return false;
  }
  if (!z2m_connected()) {
    if (err) *err = tr("Nicht verbunden.");
    return false;
  }
  for (auto &x : o) z2m_publish(x.t, x.p);
  return true;
}
bool not_found(std::string *err) {
  if (err) *err = tr("Gerät nicht gefunden.");
  return false;
}
std::string json_light_cmd(const Ent &e, const char *extra) {
  return std::string("{\"state\":\"ON\"") + extra + "}";
}
}  // namespace

bool mqd_switch(uint8_t src, SatPointKind k, uint8_t idx, bool on, std::string *err) {
  std::vector<Out> o;
  {
    if (!s_mx) return not_found(err);
    Lock l;
    Ent *e = find(src, k, idx);
    if (!e) return not_found(err);
    switch (e->comp) {
      case C_BUTTON:
        out_cmd(*e, F_STATE, e->pl_on, o);
        break;
      case C_LIGHT:
        if (e->json_light) {
          if (const Chan *c = cmd_of(*e, F_JSON)) o.push_back({c->t, on ? "{\"state\":\"ON\"}" : "{\"state\":\"OFF\"}"});
        } else {
          out_cmd(*e, F_STATE, on ? e->pl_on : e->pl_off, o);
        }
        break;
      case C_COVER:
        if (!out_cmd(*e, on ? F_OPEN : F_CLOSE, "", o) && !out_cmd(*e, F_STATE, on ? e->pl_on : e->pl_off, o))
          out_cmd(*e, F_POS, std::to_string(on ? e->pos_open : e->pos_closed), o);
        break;
      case C_CLIMATE:
        if (cmd_of(*e, F_STATE)) {
          out_cmd(*e, F_STATE, on ? e->pl_on : e->pl_off, o);
        } else if (cmd_of(*e, F_MODE)) {
          std::string m = "off";
          if (on) {
            m = e->last_mode;
            if (m.empty())
              for (auto &x : e->opts)
                if (eq_ci(x, "heat")) m = x;
            if (m.empty())
              for (auto &x : e->opts)
                if (!eq_ci(x, "off")) {
                  m = x;
                  break;
                }
          }
          if (!m.empty() && (e->opts.empty() || std::find(e->opts.begin(), e->opts.end(), m) != e->opts.end() ||
                             m == "off")) {
            out_cmd(*e, F_MODE, m, o);
            climate_mode(*e, m);
          }
        }
        break;
      default:
        out_cmd(*e, F_STATE, on ? e->pl_on : e->pl_off, o);
        break;
    }
    if (!o.empty() && e->comp != C_BUTTON) {
      e->on = on;   // sofort zeigen, Bestaetigung kommt ueber das Zustands-Topic
      if (e->comp == C_COVER || e->comp == C_LOCK) e->moving = on ? 1 : -1;
      s_ver++;
    }
  }
  return send_all(o, err);
}

bool mqd_dim(uint8_t src, SatPointKind k, uint8_t idx, int pct, std::string *err) {
  pct = std::max(0, std::min(100, pct));
  if (pct == 0) return mqd_switch(src, k, idx, false, err);
  std::vector<Out> o;
  {
    if (!s_mx) return not_found(err);
    Lock l;
    Ent *e = find(src, k, idx);
    if (!e) return not_found(err);
    if (e->comp == C_LIGHT) {
      int b = std::max(1, (int)lroundf(pct * e->bri_scale / 100.f));
      if (e->json_light) {
        if (const Chan *c = cmd_of(*e, F_JSON)) o.push_back({c->t, json_light_cmd(*e, (",\"brightness\":" + std::to_string(b)).c_str())});
      } else if (!out_cmd(*e, F_BRI, std::to_string(b), o)) {
        if (cmd_of(*e, F_HSB)) {
          out_cmd(*e, F_HSB, std::to_string(std::max<int>(0, e->hue)) + "," + std::to_string(std::max<int>(0, e->hsat)) + "," +
                                 std::to_string(pct), o);
        } else if (cmd_of(*e, F_RGB)) {   // nur Farbe: Helligkeit ueber die Farbwerte
          int r, g, bb;
          hs_to_rgb(std::max<int>(0, e->hue), std::max<int>(0, e->hsat), r, g, bb);
          out_cmd(*e, F_RGB, std::to_string(r * pct / 100) + "," + std::to_string(g * pct / 100) + "," + std::to_string(bb * pct / 100), o);
        }
      }
      if (!o.empty()) {
        e->bri = pct;
        e->on = true;
      }
    } else if (e->comp == C_FAN) {
      if (out_cmd(*e, F_POS, std::to_string(pct_to_ranged(*e, pct)), o)) {
        e->pos = pct;
        e->on = true;
      }
    } else if (e->comp == C_COVER) {
      int span = e->pos_open - e->pos_closed;
      if (out_cmd(*e, F_POS, std::to_string((int)lroundf(e->pos_closed + span * pct / 100.f)), o)) e->pos = pct;
    } else {
      if (err) *err = tr("Dieser Schalter ist nicht dimmbar.");
      return false;
    }
    if (!o.empty()) s_ver++;
  }
  return send_all(o, err);
}

bool mqd_light(uint8_t src, SatPointKind k, uint8_t idx, int hue, int sat, int ct, std::string *err) {
  std::vector<Out> o;
  {
    if (!s_mx) return not_found(err);
    Lock l;
    Ent *e = find(src, k, idx);
    if (!e || e->comp != C_LIGHT) return not_found(err);
    if (ct >= 0) {
      ct = std::max(e->ct_min, std::min(e->ct_max, ct));
      if (e->json_light) {
        if (const Chan *c = cmd_of(*e, F_JSON)) o.push_back({c->t, json_light_cmd(*e, (",\"color_temp\":" + std::to_string(ct_out(*e, ct))).c_str())});
      } else {
        out_cmd(*e, F_CT, std::to_string(ct_out(*e, ct)), o);
      }
      if (!o.empty()) e->ct = ct;
    } else if (hue >= 0 && sat >= 0) {
      hue %= 360;
      sat = std::min(100, sat);
      int r, g, b;
      hs_to_rgb(hue, sat, r, g, b);
      if (e->json_light) {
        char x[64];
        if (e->json_hs) snprintf(x, sizeof(x), ",\"color\":{\"h\":%d,\"s\":%d}", hue, sat);
        else snprintf(x, sizeof(x), ",\"color\":{\"r\":%d,\"g\":%d,\"b\":%d}", r, g, b);
        if (const Chan *c = cmd_of(*e, F_JSON)) o.push_back({c->t, json_light_cmd(*e, x)});
      } else if (!out_cmd(*e, F_HS, std::to_string(hue) + "," + std::to_string(sat), o) &&
                 !out_cmd(*e, F_RGB, std::to_string(r) + "," + std::to_string(g) + "," + std::to_string(b), o)) {
        out_cmd(*e, F_HSB, std::to_string(hue) + "," + std::to_string(sat) + "," + std::to_string(e->bri < 0 ? 100 : e->bri), o);
      }
      if (!o.empty()) {
        e->hue = hue;
        e->hsat = sat;
      }
    }
    if (!o.empty()) {
      e->on = true;
      s_ver++;
    }
  }
  return send_all(o, err);
}

bool mqd_ctl(uint8_t src, SatPointKind k, uint8_t idx, PointCtl &out) {
  if (!s_mx) return false;
  Lock l;
  Ent *e = find(src, k, idx);
  if (!e) return false;
  out = PointCtl();
  out.on = e->on;
  out.unit = e->unit;
  out.vmin = e->vmin;
  out.vmax = e->vmax;
  out.step = e->vstep;
  out.opts = e->opts;
  switch (e->comp) {
    case C_BUTTON: out.ctl = SPC_BUTTON; break;
    case C_NUMBER:
      out.ctl = SPC_NUMBER;
      out.value = e->val;
      out.settable = cmd_of(*e, F_STATE) != nullptr;
      break;
    case C_SELECT:
      out.ctl = SPC_SELECT;
      out.text = e->text;
      out.settable = cmd_of(*e, F_STATE) != nullptr;
      break;
    case C_TEXT:
      out.ctl = SPC_TEXT;
      out.text = e->text;
      out.settable = cmd_of(*e, F_STATE) != nullptr;
      break;
    case C_SENSOR:
      out.ctl = SPC_TEXT;
      out.text = isnan(e->val) ? e->text : fmt(e->val, 0.01f);
      break;
    case C_COVER:
      out.ctl = SPC_COVER;
      out.pos = e->pos;
      out.moving = e->moving;
      out.has_pos = cmd_of(*e, F_POS) != nullptr;
      out.has_stop = cmd_of(*e, F_STOP) || (!e->pl_stop.empty() && cmd_of(*e, F_STATE));
      out.settable = true;
      break;
    case C_CLIMATE:
      out.ctl = SPC_CLIMATE;
      out.value = e->val;
      out.target = e->tgt;
      out.text = e->mode;
      out.action = e->act;
      out.has_target = cmd_of(*e, F_TGT) != nullptr;
      out.has_mode = cmd_of(*e, F_MODE) != nullptr && !e->opts.empty();
      out.has_power = cmd_of(*e, F_STATE) != nullptr || out.has_mode;
      out.settable = true;
      break;
    case C_FAN:
      out.ctl = SPC_FAN;
      out.pos = e->pos;
      out.text = e->mode;
      out.has_pos = cmd_of(*e, F_POS) != nullptr;
      out.has_mode = cmd_of(*e, F_MODE) != nullptr && !e->opts.empty();
      out.has_power = cmd_of(*e, F_STATE) != nullptr;
      out.settable = true;
      break;
    case C_LOCK:
      out.ctl = SPC_LOCK;
      out.moving = e->moving;
      out.text = e->text;
      out.has_power = true;
      out.settable = true;
      break;
    default:
      return false;
  }
  return true;
}

bool mqd_cmd(uint8_t src, SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  if (what == 'p') {   // Position/Prozent wie Dimmen
    float x;
    if (!num(value, x)) return false;
    {
      if (!s_mx) return not_found(err);
      Lock l;
      Ent *e = find(src, k, idx);
      if (!e) return not_found(err);
      if (e->comp == C_COVER && x <= 0) {   // ganz zu: Position 0 (nicht "aus")
        std::vector<Out> o;
        if (out_cmd(*e, F_POS, std::to_string(e->pos_closed), o)) {
          e->pos = 0;
          s_ver++;
        }
        return send_all(o, err);
      }
    }
    return mqd_dim(src, k, idx, (int)lroundf(x), err);
  }
  if (what == 'o') return mqd_switch(src, k, idx, true, err);
  if (what == 'c') return mqd_switch(src, k, idx, false, err);
  if (what == 'k') return mqd_switch(src, k, idx, true, err);
  std::vector<Out> o;
  {
    if (!s_mx) return not_found(err);
    Lock l;
    Ent *e = find(src, k, idx);
    if (!e) return not_found(err);
    float x;
    switch (what) {
      case 's':
        if (!out_cmd(*e, F_STOP, "", o) && !e->pl_stop.empty()) out_cmd(*e, F_STATE, e->pl_stop, o);
        if (!o.empty()) e->moving = 0;
        break;
      case 't':
        if (!num(value, x)) return false;
        x = std::max(e->vmin, std::min(e->vmax, roundf(x / e->vstep) * e->vstep));
        if (out_cmd(*e, F_TGT, fmt(x, e->vstep), o)) e->tgt = x;
        break;
      case 'm':
        if (!e->opts.empty() && std::find(e->opts.begin(), e->opts.end(), value) == e->opts.end()) return false;
        if (out_cmd(*e, F_MODE, value, o)) {
          if (e->comp == C_CLIMATE) climate_mode(*e, value);
          else e->mode = value;
        }
        break;
      case 'v':
        if (e->comp == C_NUMBER) {
          if (!num(value, x)) return false;
          float st = e->vstep > 0 ? e->vstep : 1;
          x = std::max(e->vmin, std::min(e->vmax, e->vmin + roundf((x - e->vmin) / st) * st));
          if (out_cmd(*e, F_STATE, fmt(x, st), o)) e->val = x;
        } else if (e->comp == C_SELECT) {
          if (!e->opts.empty() && std::find(e->opts.begin(), e->opts.end(), value) == e->opts.end()) return false;
          if (out_cmd(*e, F_STATE, value, o)) e->text = value;
        } else if (e->comp == C_TEXT) {
          std::string v = value.substr(0, (size_t)std::max(0.f, e->vmax));
          if (v.size() < (size_t)std::max(0.f, e->vmin)) {
            if (err) *err = tr("Text zu kurz.");
            return false;
          }
          if (out_cmd(*e, F_STATE, v, o)) e->text = v;
        }
        break;
      default:
        return false;
    }
    if (!o.empty()) s_ver++;
  }
  return send_all(o, err);
}

uint32_t mqd_version() { return s_ver; }

std::string mqd_device_name(uint8_t src, SatPointKind k, uint8_t idx) {
  if (!s_mx) return std::string();
  Lock l;
  Ent *e = find(src, k, idx);
  return e ? e->dev : std::string();
}

#endif
