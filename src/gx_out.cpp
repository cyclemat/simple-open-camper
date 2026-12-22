// Panel-Werte an den Victron GX senden (Beta, nur Anzeige): siehe gx_out.h
#include "gx_out.h"

#if WITH_GXOUT
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <string.h>
#include <vector>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "app_config.h"   // APP_EXTMEM_MIN
#include "bms.h"
#include "i18n/i18n.h"
#include "mopeka.h"
#include "panelsat.h"
#include "psram_alloc.h"
#include "sat_proto.h"
#include "settings.h"
#include "truma.h"
#include "victron.h"

namespace {

typedef std::basic_string<char, std::char_traits<char>, PsramAllocator<char>> PsStr;

// JSON nur ueber PSRAM (ohne PSRAM normaler Heap)
struct JAlloc : ArduinoJson::Allocator {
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
JAlloc s_ja;
// Kleine Stuecke (std::string der Eintraege) waehrenddessen ebenfalls ins PSRAM (P4: sonst intern)
struct ExtMem {
  ExtMem() { heap_caps_malloc_extmem_enable(16); }
  ~ExtMem() { heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN); }
};

enum Kind : uint8_t { K_TANK = 0, K_TEMP = 1, K_BAT = 2 };
const char *const KIND_NAME[3] = {"tank", "temp", "bat"};
const char KIND_ID[3] = {'w', 't', 'b'};   // id am GX: w<n> Tank, t<n> Temperatur, b<n> Akku

const uint32_t TICK_MS = 1000, ST_MS = 5000, FULL_MS = 60000, HB_MS = 30000;
const size_t ST_CHUNK = 900;   // Werte-Nachrichten klein halten (MQTT-Ausgangspuffer 512 B, Rest gestueckelt)
const char *NBSP = "\xE2\x80\xAF";   // schmales Leerzeichen vor Einheiten

struct Ent {
  uint8_t n = 0;          // feste Nummer 1..GXOUT_MAX (bleibt beim Entfernen anderer Eintraege)
  uint8_t k = K_TANK;
  uint8_t fluid = 1;      // Tank: Victron FluidType 0..11 (8 = Fluessiggas)
  uint8_t tt = 2;         // Temperatur: TemperatureType 0..6 (2 = allgemein)
  uint16_t cap = 0;       // Tank: Liter (Gas: kg); Akku: Ah; 0 = unbekannt bzw. aus der Quelle
  std::string key, name;
  std::string hk;         // Temperatur: Feuchte-Punkt dazu (optional)
};

SemaphoreHandle_t s_mtx = nullptr;
std::vector<Ent> s_ent;          // unter s_mtx
volatile bool s_on = false;      // Einstellung "Werte an den GX senden"
volatile bool s_dirty = true;    // Auswahl/Schalter geaendert: Katalog neu senden

// nur loop()
bool s_reg = false;              // retained Katalog liegt am GX (NVS "reg") -> beim Ausschalten abmelden
bool s_unreg_sent = false;
bool s_cat_due = true;
uint32_t s_tick_ms = 0, s_st_ms = 0, s_full_ms = 0, s_hb_ms = 0;
uint32_t s_hash[GXOUT_MAX + 1];  // zuletzt gesendete Werte je Nummer (FNV-1a), 0 = noch nie
uint8_t s_cells[GXOUT_MAX + 1];  // Akku: Zellenzahl im Katalog
uint16_t s_capah[GXOUT_MAX + 1]; // Akku: Kapazitaet im Katalog
char s_host[8] = "";             // Topic-Teil: letzte 6 Stellen der MAC

// Status (deutsch, tr() bei der Ausgabe); von loop() geschrieben, vom Webserver gelesen (Zeiger auf feste Texte)
const char *volatile s_status = "Aus";
volatile uint32_t s_sent_ms = 0, s_sent_n = 0;
volatile uint8_t s_cat_items = 0;

struct Lock {
  Lock() { xSemaphoreTake(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s_mtx); }
};

bool starts(const std::string &s, const char *p) { return s.rfind(p, 0) == 0; }

// ---------------------------------------------------------------- Herkunft (kein Kreislauf)
// Werte, die vom GX bzw. von Victron kommen oder ueber Bruecken vom GX stammen koennen, gehen nie an den GX.
bool from_gx(const std::string &k) {
  static const char *const NO[] = {
      CERBO_KEY_PREFIX,        // Kacheln des GX (cerbo.cpp)
      "gx:", "gxov:",          // Victron-Uebersicht (ui_gxov.cpp)
      VICTRON_KEY_PREFIX,      // Victron Instant Readout (Bluetooth, auch ueber Satelliten)
      SATSHUNT_KEY_PREFIX,     // SmartShunt-Satellit (VE.Direct)
      "satio:GX/",             // Ein-/Ausgaenge des GX (panelsat.cpp GX_SAT_ID)
      "satio:NMEA 2000/",      // GX gibt Tanks/Batterien/Temperaturen auf NMEA 2000 aus (n2k.h N2K_SAT_ID)
      "satio:RV-C/",           // dito RV-C (rvc.h RVC_SAT_ID)
      "satio:HA/",             // Home Assistant hat oft die Victron-Integration (ha_link.h HA_SAT_ID)
      "satio:MQTT/",           // MQTT-Discovery: Broker kann der GX sein (mqtt_disco.h MQD_SAT_ID)
      "satio:MQTT-Topics/",    // eigene Topics, z. B. N/<portal>/… des GX (mqtt_user.h MQU_SAT_ID)
  };
  for (const char *p : NO)
    if (starts(k, p)) return true;
  return false;
}

// SmartShunt-Satellit: seine Punkte analog51..60 sind Victron-Werte (VE.Direct)
bool shunt_point(const std::string &key) {
  if (!starts(key, SATIO_KEY_PREFIX)) return false;
  size_t a = strlen(SATIO_KEY_PREFIX), s = key.find('/', a);
  if (s == std::string::npos || key.compare(s + 1, 6, "analog") != 0) return false;
  int idx = atoi(key.c_str() + s + 7);
  if (idx < 51 || idx > 60) return false;
  VictronInfo v;
  return panelsat_victron_get(SATSHUNT_KEY_PREFIX + key.substr(a, s - a), v);
}

// "bms:<mac>#<suffix>" -> Grundschluessel und Suffix
std::string base_of(const std::string &key, std::string *suffix = nullptr) {
  size_t h = key.find('#');
  if (suffix) *suffix = h == std::string::npos ? "" : key.substr(h + 1);
  return h == std::string::npos ? key : key.substr(0, h);
}

// Passt die Art zur Quelle? (Akkus nur aus dem Akku-Modul, Temperaturen nicht von Gas-Sensoren)
bool kind_fits(const std::string &key, uint8_t k) {
  std::string suf;
  bool bms = starts(key, BMS_KEY_PREFIX);
  base_of(key, &suf);
  if (k == K_BAT) return bms && suf.empty();
  if (k == K_TEMP) return starts(key, SATIO_KEY_PREFIX) || (bms && (suf.empty() || suf[0] == 'k'));
  return starts(key, SATIO_KEY_PREFIX) || starts(key, MOPEKA_KEY_PREFIX) || starts(key, TRUMA_KEY_PREFIX) ||
         (bms && !suf.empty() && suf[0] >= '1' && suf[0] <= '4');
}

std::string lower(const std::string &s) {
  std::string r = s;
  for (auto &c : r)
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  return r;
}
bool has(const std::string &s, const char *w) { return s.find(w) != std::string::npos; }

// Vorschlag Fluessigkeit (Victron FluidType) aus dem Namen
uint8_t fluid_guess(const std::string &name) {
  std::string n = lower(name);
  if (has(n, "schwarz") || has(n, "black") || has(n, "wc") || has(n, "toilet") || has(n, "kassette") || has(n, "cassette") || has(n, "fäkal")) return 5;
  if (has(n, "grau") || has(n, "grey") || has(n, "gray") || has(n, "abwasser") || has(n, "waste")) return 2;
  if (has(n, "gas") || has(n, "propan") || has(n, "lpg") || has(n, "butan")) return 8;
  if (has(n, "diesel")) return 7;
  if (has(n, "benzin") || has(n, "petrol") || has(n, "gasoline")) return 6;
  if (has(n, "kraftstoff") || has(n, "fuel") || has(n, "sprit")) return 0;
  return 1;
}
// Vorschlag Temperaturart (Victron TemperatureType) aus dem Namen
uint8_t tt_guess(const std::string &name) {
  std::string n = lower(name);
  if (has(n, "gefrier") || has(n, "freez")) return 6;
  if (has(n, "kühl") || has(n, "fridge") || has(n, "kuehl")) return 1;
  if (has(n, "außen") || has(n, "aussen") || has(n, "outdoor") || has(n, "outside")) return 4;
  if (has(n, "boiler") || has(n, "warmwasser") || has(n, "water")) return 5;
  if (has(n, "akku") || has(n, "batter")) return 0;
  if (has(n, "innen") || has(n, "raum") || has(n, "wohn") || has(n, "indoor") || has(n, "inside")) return 3;
  return 2;
}

// UTF-8-sicher kuerzen und Leerzeichen am Rand entfernen
std::string field(JsonObjectConst x, const char *k, size_t max) {
  std::string s = x[k] | "";
  while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back();
  size_t a = 0;
  while (a < s.size() && (unsigned char)s[a] <= ' ') a++;
  s.erase(0, a);
  if (s.size() > max) {
    size_t n = max;
    while (n && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
    s.resize(n);
  }
  return s;
}

int kind_of(const char *s) {
  for (int i = 0; i < 3; i++)
    if (s && !strcmp(s, KIND_NAME[i])) return i;
  return -1;
}

// ---------------------------------------------------------------- Einstellungen <-> JSON
void to_json(const Ent &e, JsonObject o) {
  o["n"] = e.n;
  o["k"] = KIND_NAME[e.k];
  o["key"] = e.key;
  o["name"] = e.name;
  if (e.k == K_TANK) o["fluid"] = e.fluid;
  if (e.k == K_TEMP) o["tt"] = e.tt;
  if (e.k != K_TEMP && e.cap) o["cap"] = e.cap;
  if (e.k == K_TEMP && !e.hk.empty()) o["hk"] = e.hk;
}

// Liste lesen und pruefen; Fehlertext (deutsch) oder ""
std::string from_json(JsonArrayConst a, std::vector<Ent> &out) {
  if (a.size() > GXOUT_MAX) return "Zu viele Werte (höchstens 32).";
  bool used[GXOUT_MAX + 1] = {};
  for (JsonObjectConst x : a) {
    Ent e;
    int k = kind_of(x["k"] | "");
    if (k < 0) return "Ungültige Art.";
    e.k = (uint8_t)k;
    e.key = field(x, "key", 96);
    if (!gx_out_key_allowed(e.key)) return "Dieser Wert stammt vom GX oder von Victron – er wird nie an den GX gesendet.";
    if (!kind_fits(e.key, e.k)) return "Diese Art passt nicht zum gewählten Wert.";
    bool dup = false;
    for (auto &o : out) dup = dup || (o.key == e.key && o.k == e.k);
    if (dup) continue;
    e.name = field(x, "name", 40);
    int fl = x["fluid"] | 1, tt = x["tt"] | 2;
    long cap = x["cap"] | 0L;
    e.fluid = (uint8_t)(fl >= 0 && fl <= 11 ? fl : 1);
    e.tt = (uint8_t)(tt >= 0 && tt <= 6 ? tt : 2);
    e.cap = (uint16_t)(cap > 0 && cap <= 65000 ? cap : 0);
    if (e.k == K_TEMP) {
      e.hk = field(x, "hk", 96);
      if (!e.hk.empty() && (!starts(e.hk, SATIO_KEY_PREFIX) || !gx_out_key_allowed(e.hk)))
        return "Dieser Wert stammt vom GX oder von Victron – er wird nie an den GX gesendet.";
    }
    int n = x["n"] | 0;
    e.n = n >= 1 && n <= GXOUT_MAX && !used[n] ? (uint8_t)n : 0;
    if (e.n) used[e.n] = true;
    out.push_back(std::move(e));
  }
  for (auto &e : out)   // neue Eintraege: kleinste freie Nummer
    if (!e.n)
      for (int n = 1; n <= GXOUT_MAX; n++)
        if (!used[n]) {
          used[n] = true;
          e.n = (uint8_t)n;
          break;
        }
  return "";
}

bool save_cfg(const std::vector<Ent> &v, bool on) {
  JsonDocument d(&s_ja);
  JsonArray a = d["items"].to<JsonArray>();
  for (auto &e : v) to_json(e, a.add<JsonObject>());
  PsStr s;
  serializeJson(d, s);
  Preferences p;
  if (!p.begin("gxout", false)) return false;
  bool ok = p.putBool("on", on) > 0;
  if (v.empty()) p.remove("cfg");
  else ok = p.putBytes("cfg", s.data(), s.size()) == s.size() && ok;
  p.end();
  return ok;
}

void save_reg(bool reg) {
  Preferences p;
  if (!p.begin("gxout", false)) return;
  p.putBool("reg", reg);
  p.end();
}

// ---------------------------------------------------------------- Werte lesen
bool sat_get(const std::string &key, SatPoint &p) {
  return starts(key, SATIO_KEY_PREFIX) && !from_gx(key) && !shunt_point(key) && panelsat_point_get(key, p) && p.ok &&
         isfinite(p.value);
}
bool bms_fresh(const std::string &key, BmsInfo &b) { return bms_get(key, b) && b.has && b.age_s <= 300; }
bool mop_get(const std::string &key, MopekaInfo &m) {
  return (mopeka_get(key, m) || panelsat_mopeka_get(key, m)) && m.has && m.age_s <= 1800;
}
bool tru_get(const std::string &key, TrumaInfo &t) {
  return (truma_get(key, t) || panelsat_truma_get(key, t)) && t.has_reading;
}

float temp_c(const SatPoint &p) {   // MQTT-Discovery/HA koennen °F liefern
  return p.unit.find('F') != std::string::npos ? (p.value - 32.0f) * 5.0f / 9.0f : p.value;
}

struct Num {
  PsStr *s;
  bool first = true;
  void add(const char *k, double v, int dec) {
    if (!isfinite(v)) return;
    char b[48];
    snprintf(b, sizeof(b), "%s\"%s\":%.*f", first ? "" : ",", k, dec, v);
    first = false;
    *s += b;
  }
  void raw(const char *k, const char *v) {
    *s += first ? "\"" : ",\"";
    *s += k;
    *s += "\":";
    *s += v;
    first = false;
  }
};

// Werte eines Eintrags als JSON-Objekt ("{}" = gerade kein gueltiger Wert -> am GX ungueltig).
// cells/capah: Akku-Angaben fuer den Katalog (0 = unbekannt).
void frag(const Ent &e, PsStr &out, uint8_t &cells, uint16_t &capah) {
  out = "{";
  Num w{&out};
  cells = 0;
  capah = e.cap;
  std::string suf;
  std::string base = base_of(e.key, &suf);
  if (e.k == K_TANK) {
    float pct = NAN;
    SatPoint p;
    BmsInfo b;
    MopekaInfo m;
    TrumaInfo t;
    if (starts(e.key, SATIO_KEY_PREFIX)) {
      if (sat_get(e.key, p) && (p.kind == SP_TANK || p.cls == SC_LEVEL)) pct = p.value;
    } else if (starts(e.key, BMS_KEY_PREFIX)) {
      int c = atoi(suf.c_str()) - 1;
      if (c >= 0 && c < BMS_TANKS && bms_fresh(base, b) && b.dev == BMS_DEV_TANK && b.tank_pct[c] >= 0) pct = b.tank_pct[c];
    } else if (starts(e.key, MOPEKA_KEY_PREFIX)) {
      if (mop_get(e.key, m)) pct = m.percent;
    } else if (starts(e.key, TRUMA_KEY_PREFIX)) {
      if (tru_get(e.key, t)) pct = t.percent;
    }
    if (isfinite(pct)) w.add("l", pct < 0 ? 0 : pct > 100 ? 100 : pct, 1);
  } else if (e.k == K_TEMP) {
    SatPoint p;
    BmsInfo b;
    if (starts(e.key, SATIO_KEY_PREFIX)) {
      if (sat_get(e.key, p) && p.cls == SC_TEMP) w.add("t", temp_c(p), 1);
    } else if (bms_fresh(base, b)) {
      if (suf.empty() && b.dev == BMS_DEV_CLIMATE) {
        w.add("t", b.temp, 1);
        w.add("h", b.hum, 1);
        w.add("p", b.press, 1);
      } else if (!suf.empty() && suf[0] == 'k' && b.dev == BMS_DEV_FRIDGE) {
        int z = atoi(suf.c_str() + 1) - 1;
        if (z >= 0 && z < 2 && z < b.fr_zones && b.fr_cur[z] != -128) w.add("t", b.fr_cur[z], 1);
      }
    }
    if (!e.hk.empty() && !w.first) {   // Feuchte nur zusammen mit einer Temperatur
      SatPoint h;
      if (sat_get(e.hk, h) && h.cls == SC_HUMIDITY) w.add("h", h.value < 0 ? 0 : h.value > 100 ? 100 : h.value, 1);
    }
  } else {
    BmsInfo b;
    if (bms_get(base, b)) {   // auch ohne frische Werte: Zellenzahl/Kapazitaet fuer den Katalog
      cells = (uint8_t)(b.cells_mv.size() > 32 ? 32 : b.cells_mv.size());
      if (!capah && b.capacity_ah > 0 && b.capacity_ah <= 65000) capah = (uint16_t)b.capacity_ah;
    }
    if (b.has && b.age_s <= 300) {
      float soc = b.soc >= 0 && b.soc <= 100 ? (float)b.soc : NAN;
      w.add("soc", soc, 0);
      if (b.dev == BMS_DEV_PSTATION) {
        if (isfinite(b.ps_in_w) && isfinite(b.ps_out_w)) w.add("p", b.ps_in_w - b.ps_out_w, 0);
      } else {
        w.add("v", b.volt, 2);
        w.add("i", b.amp, 2);
        if (isfinite(b.volt) && isfinite(b.amp)) w.add("p", b.volt * b.amp, 0);
      }
      w.add("t", b.temp, 1);
      int32_t ttg = b.ttg_s > 0 ? b.ttg_s : (b.remain_min > 0 ? b.remain_min * 60 : -1);
      if (ttg > 0) w.add("ttg", ttg, 0);
      if (capah && isfinite(soc)) {
        double rem = capah * soc / 100.0;
        w.add("rem", rem, 1);
        w.add("ah", rem - capah, 1);   // verbraucht (negativ wie bei Victron)
      }
      if (!b.cells_mv.empty()) {
        out += w.first ? "\"c\":[" : ",\"c\":[";
        w.first = false;
        for (size_t i = 0; i < b.cells_mv.size() && i < 32; i++) {
          char c[12];
          snprintf(c, sizeof(c), "%s%.3f", i ? "," : "", b.cells_mv[i] / 1000.0);
          out += c;
        }
        out += "]";
      }
    }
  }
  out += "}";
}

uint32_t fnv(const PsStr &s) {
  uint32_t h = 2166136261u;
  for (char c : s) h = (h ^ (uint8_t)c) * 16777619u;
  return h ? h : 1;
}

std::string topic(const char *what) { return std::string("soc/") + s_host + "/" + what; }

std::string ent_id(const Ent &e) { return std::string(1, KIND_ID[e.k]) + std::to_string(e.n); }

std::string ent_name(const Ent &e) {
  if (!e.name.empty()) return e.name;
  static const char *const DEF[3] = {"Tank", "Temperatur", "Akku"};
  return std::string(tr(DEF[e.k])) + " " + std::to_string(e.n);
}

std::vector<Ent> copy_cfg() {
  Lock l;
  return s_ent;
}

// Katalog bauen und ablegen
bool put_cat(const std::vector<Ent> &v) {
  JsonDocument d(&s_ja);
  d["v"] = 1;
  d["name"] = g_settings.hostname.length() ? g_settings.hostname.c_str() : "Simple Open Camper";
  JsonArray a = d["items"].to<JsonArray>();
  for (auto &e : v) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = ent_id(e);
    o["k"] = KIND_NAME[e.k];
    o["n"] = ent_name(e);
    if (e.k == K_TANK) {
      o["fluid"] = e.fluid;
      if (e.cap) o["cap"] = e.cap;
    } else if (e.k == K_TEMP) {
      o["tt"] = e.tt;
    } else {
      o["cells"] = s_cells[e.n];
      if (s_capah[e.n]) o["cap"] = s_capah[e.n];
    }
  }
  PsStr s;
  serializeJson(d, s);
  if (!cerbo_out_put(CERBO_OUT_CAT, topic("cat").c_str(), s.data(), s.size())) return false;
  s_cat_items = (uint8_t)v.size();
  return true;
}

void note_sent() {
  s_sent_ms = millis() | 1;
  s_sent_n = s_sent_n + 1;
}

// Abmelden: leerer retained Katalog (Treiber entfernt die Geraete); erst wenn er uebergeben ist, gilt es
void unregister_tick() {
  s_cat_due = true;   // beim Wiedereinschalten Katalog neu senden
  if (!s_reg) {
    s_unreg_sent = false;
    return;
  }
  if (!cerbo_configured()) {   // GX ausgetragen: cerbo.cpp hat beim alten GX schon abgemeldet (falls verbunden)
    s_reg = false;
    s_unreg_sent = false;
    save_reg(false);
    return;
  }
  if (!cerbo_connected()) {
    s_status = "Abmelden wartet auf den GX …";
    return;
  }
  if (!s_unreg_sent) {
    if (cerbo_out_put(CERBO_OUT_CAT, topic("cat").c_str(), "", 0)) s_unreg_sent = true;
    s_status = "Melde ab …";
  } else if (cerbo_out_idle()) {
    s_reg = false;
    s_unreg_sent = false;
    save_reg(false);
    s_status = "Abgemeldet";
    log_i("GX: Panel-Werte abgemeldet");
  }
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
bool gx_out_key_allowed(const std::string &k) {
  if (k.empty() || k.size() > 96 || from_gx(k)) return false;
  return starts(k, SATIO_KEY_PREFIX) || starts(k, BMS_KEY_PREFIX) || starts(k, MOPEKA_KEY_PREFIX) || starts(k, TRUMA_KEY_PREFIX);
}

bool gx_out_on() { return s_on; }

void gx_out_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateMutex();
  snprintf(s_host, sizeof(s_host), "%06llx", (unsigned long long)((ESP.getEfuseMac() >> 24) & 0xFFFFFF));   // MAC-Bytes 4..6
  ExtMem x;
  Preferences p;
  std::string js;
  bool on = false, reg = false;
  if (p.begin("gxout", true)) {
    on = p.getBool("on", false);
    reg = p.getBool("reg", false);
    if (size_t n = p.isKey("cfg") ? p.getBytesLength("cfg") : 0) {
      js.resize(n);
      p.getBytes("cfg", &js[0], n);
    }
    p.end();
  }
  if (!js.empty()) {
    JsonDocument d(&s_ja);
    std::vector<Ent> v;
    if (!deserializeJson(d, js) && from_json(d["items"].as<JsonArrayConst>(), v).empty()) {
      Lock l;
      s_ent = std::move(v);
    }
  }
  s_on = on;
  s_reg = reg;
  s_dirty = true;
  s_status = on ? "Warte auf den GX …" : "Aus";
  if (on || reg) log_i("GX: Panel-Werte senden %s, %u Werte%s", on ? "an" : "aus", (unsigned)s_ent.size(), reg ? ", am GX angemeldet" : "");
}

void gx_out_loop() {
  if (!s_mtx) return;
  uint32_t now = millis();
  if (now - s_tick_ms < TICK_MS) return;
  s_tick_ms = now;
  bool want;
  {
    Lock l;
    want = s_on && !s_ent.empty();
  }
  if (!want) {
    unregister_tick();
    if (!s_reg && !s_unreg_sent) s_status = s_on ? "Keine Werte ausgewählt" : "Aus";
    return;
  }
  s_unreg_sent = false;
  if (!cerbo_configured()) {
    s_status = "Kein GX eingetragen";
    return;
  }
  if (!cerbo_connected()) {
    s_status = "GX nicht verbunden";
    return;
  }
  if (cerbo_out_take_fresh()) s_cat_due = true;   // (wieder) verbunden: alles neu
  if (s_dirty) {
    s_dirty = false;
    s_cat_due = true;
    memset(s_hash, 0, sizeof(s_hash));
    memset(s_cells, 0, sizeof(s_cells));   // Nummern koennen jetzt zu anderen Akkus gehoeren
    memset(s_capah, 0, sizeof(s_capah));
  }
  bool full = s_cat_due || !s_full_ms || now - s_full_ms >= FULL_MS;
  bool hb = !s_hb_ms || now - s_hb_ms >= HB_MS;
  if (!full && now - s_st_ms < ST_MS && !hb) return;

  ExtMem x;
  if (full || now - s_st_ms >= ST_MS) {
    std::vector<Ent> v = copy_cfg();
    // Werte zuerst lesen (ausserhalb jeder Sperre): Zellenzahl/Kapazitaet der Akkus gehoeren in den Katalog
    std::vector<PsStr, PsramAllocator<PsStr>> fr(v.size());
    for (size_t i = 0; i < v.size(); i++) {
      uint8_t cells;
      uint16_t capah;
      frag(v[i], fr[i], cells, capah);
      if (v[i].k == K_BAT) {
        uint8_t n = v[i].n;
        // Zellenzahl nur bei echter Aenderung uebernehmen (getrennter Akku meldet keine Zellen -> nicht neu anlegen)
        if ((cells && cells != s_cells[n]) || capah != s_capah[n]) {
          if (cells) s_cells[n] = cells;
          s_capah[n] = capah;
          s_cat_due = true;
        }
      }
    }
    if (s_cat_due) {
      if (!put_cat(v)) return;   // Warteschlange voll/kein Speicher: naechster Takt
      s_cat_due = false;
      full = true;
      if (!s_reg) {
        s_reg = true;
        save_reg(true);
      }
    }
    // Werte: Teilnachrichten bis ST_CHUNK Byte
    PsStr msg;
    std::vector<uint8_t> part;   // Nummern in msg (Pruefsumme erst nach erfolgreicher Uebergabe merken)
    bool fail = false, any = false;
    auto flush = [&]() {
      if (msg.empty()) return;
      msg += "}";
      if (cerbo_out_put(CERBO_OUT_ST, topic("st").c_str(), msg.data(), msg.size())) any = true;
      else {
        fail = true;
        for (uint8_t n : part) s_hash[n] = 0;
      }
      msg.clear();
      part.clear();
    };
    for (size_t i = 0; i < v.size(); i++) {
      uint32_t h = fnv(fr[i]);
      uint8_t n = v[i].n;
      if (!full && h == s_hash[n]) continue;
      std::string id = ent_id(v[i]);
      if (!msg.empty() && msg.size() + fr[i].size() + id.size() + 4 > ST_CHUNK) flush();
      msg += msg.empty() ? "{\"" : ",\"";
      msg += id.c_str();
      msg += "\":";
      msg += fr[i];
      s_hash[n] = h;
      part.push_back(n);
    }
    flush();
    s_st_ms = now;
    if (full) s_full_ms = fail ? 0 : now;   // nicht alles angekommen: naechstes Mal wieder alles
    if (any) note_sent();
    s_status = fail ? "Warteschlange voll – sende später" : "Verbunden, sendet";
  }
  if (hb) {
    char b[16];
    snprintf(b, sizeof(b), "%lu", (unsigned long)(now / 1000));
    if (cerbo_out_put(CERBO_OUT_HB, topic("hb").c_str(), b, strlen(b))) s_hb_ms = now;
  }
}

void gx_out_status(JsonObject o) {
  o["on"] = (bool)s_on;
  o["status"] = tr(s_status);
  uint32_t sent = s_sent_ms;
  o["sent_ago"] = sent ? (int32_t)((millis() - sent) / 1000) : -1;
  o["items"] = (unsigned)s_cat_items;
  o["reg"] = s_reg;
}

void gx_out_json(JsonObject o) {
  if (!s_mtx) return;
  gx_out_status(o);
  o["max"] = GXOUT_MAX;
  o["host"] = s_host;
  o["cerbo"] = cerbo_configured();
  o["connected"] = cerbo_connected();
  o["sent"] = (uint32_t)s_sent_n;
  std::vector<Ent> v = copy_cfg();
  JsonArray it = o["sel"].to<JsonArray>();
  for (auto &e : v) {
    JsonObject x = it.add<JsonObject>();
    to_json(e, x);
    x["id"] = ent_id(e);
  }
  // Moegliche Werte (ausserhalb jeder Sperre; Punktlisten fragen andere Module ab)
  JsonArray c = o["cands"].to<JsonArray>();
  JsonArray hum = o["hums"].to<JsonArray>();
  char b[64];
  auto cand = [&](const std::string &key, uint8_t k, const std::string &name, const std::string &src, const std::string &val) {
    JsonObject x = c.add<JsonObject>();
    x["key"] = key;
    x["k"] = KIND_NAME[k];
    x["name"] = name;
    x["src"] = src;
    x["val"] = val;
    return x;
  };
  auto pct_txt = [&](float p) {
    snprintf(b, sizeof(b), "%d%s%%", (int)lroundf(p), NBSP);
    return std::string(b);
  };
  auto dec_txt = [&](float f, int dec, const char *unit) {
    snprintf(b, sizeof(b), "%.*f%s%s", dec, f, NBSP, unit);
    for (char *q = b; *q; q++)
      if (*q == '.') *q = ',';
    return std::string(b);
  };
  // Punkte (Satelliten, Sensoren am Kabel, Bluetooth-Sensoren, Zigbee, Fahrzeug-Busse …)
  for (auto &p : panelsat_point_list()) {
    if (!gx_out_key_allowed(p.key) || p.kind == SP_SWITCH || p.kind == SP_INPUT || p.ctl != SPC_NONE) continue;
    size_t a = strlen(SATIO_KEY_PREFIX), s = p.key.find('/', a);
    std::string src = s == std::string::npos ? p.sat : p.key.substr(a, s - a);
    bool tank = p.kind == SP_TANK || (p.cls == SC_LEVEL && p.unit == "%");
    if (tank) {
      if (shunt_point(p.key)) continue;
      JsonObject x = cand(p.key, K_TANK, p.name, src, p.ok ? pct_txt(p.value) : std::string("–"));
      if (p.sc_kind == 2 && isfinite(p.sc_cap) && p.sc_cap > 0) {   // Durchfluss-Tank: Tankgroesse in l
        x["fluid"] = fluid_guess(p.name);
        x["cap"] = (int)lroundf(p.sc_cap);
      } else if (p.sc_kind <= 1 && isfinite(p.sc_cap) && p.sc_cap > 0) {   // Gasflaschen-Waage: Fuellmenge kg
        x["fluid"] = 8;
        x["cap"] = (int)lroundf(p.sc_cap);
      } else {
        x["fluid"] = fluid_guess(p.name);
      }
    } else if (p.cls == SC_TEMP) {
      JsonObject x = cand(p.key, K_TEMP, p.name, src, p.ok ? dec_txt(temp_c(p), 1, "°C") : std::string("–"));
      x["tt"] = tt_guess(p.name);
    } else if (p.cls == SC_HUMIDITY) {
      JsonObject x = hum.add<JsonObject>();
      x["key"] = p.key;
      x["name"] = p.name;
      x["src"] = src;
    }
  }
  // Akku-Modul: Akkus, Power Stations, Tankmodule, Klima-Sensoren, Kuehlboxen (auch an Satelliten)
  for (auto &d : bms_list()) {
    std::string src = d.sat.empty() ? std::string(tr("Bluetooth")) : d.sat;
    if (!gx_out_key_allowed(d.key)) continue;
    if (d.dev == BMS_DEV_BATTERY || d.dev == BMS_DEV_SHUNT || d.dev == BMS_DEV_PSTATION) {
      std::string val = d.soc >= 0 ? pct_txt((float)d.soc) : std::string("–");
      if (isfinite(d.volt)) val += "  ·  " + dec_txt(d.volt, 2, "V");
      JsonObject x = cand(d.key, K_BAT, d.name, src, val);
      if (d.capacity_ah > 0) x["cap"] = d.capacity_ah;
      if (!d.cells_mv.empty()) x["cells"] = (int)d.cells_mv.size();
    } else if (d.dev == BMS_DEV_TANK) {
      int cnt = 0;
      for (int k = 0; k < BMS_TANKS; k++) cnt += d.tank_pct[k] >= 0;
      for (int k = 0; k < BMS_TANKS; k++) {
        if (d.tank_pct[k] < 0 && !(d.tank_names == 1 && k < 3)) continue;
        std::string nm = d.tank_names == 1 ? std::string(tr(vic_tank_name(1, k))) : cnt > 1 ? d.name + " " + std::to_string(k + 1) : d.name;
        JsonObject x = cand(d.key + "#" + std::to_string(k + 1), K_TANK, nm, src, d.tank_pct[k] >= 0 ? pct_txt((float)d.tank_pct[k]) : std::string("–"));
        int fl = fluid_guess(nm);
        if (d.tank_names == 1) fl = k == 0 ? 5 : k == 1 ? 2 : 1;   // iNDUS: Schwarz-, Grau-, Frischwasser
        else if (d.tank_kind >= 0) fl = d.tank_kind == 1 ? 1 : d.tank_kind == 2 ? 2 : d.tank_kind == 3 ? 5 : d.tank_kind == 4 ? 0 : fl;   // Simarine
        x["fluid"] = fl;
        if (d.tank_names == 1 && k < 2 && d.in.vol[k] > 0) x["cap"] = d.in.vol[k];
        else if (isfinite(d.tank_cap_l) && d.tank_cap_l > 0) x["cap"] = (int)lroundf(d.tank_cap_l);
      }
    } else if (d.dev == BMS_DEV_CLIMATE) {
      if (!isfinite(d.temp) && d.has) continue;   // Sensor ohne Temperatur (z. B. Tuerkontakt)
      JsonObject x = cand(d.key, K_TEMP, d.name, src, isfinite(d.temp) ? dec_txt(d.temp, 1, "°C") : std::string("–"));
      x["tt"] = tt_guess(d.name);
    } else if (d.dev == BMS_DEV_FRIDGE) {
      int zones = d.fr_zones > 0 ? (d.fr_zones > 2 ? 2 : d.fr_zones) : 1;
      for (int z = 0; z < zones; z++) {
        std::string nm = zones > 1 ? d.name + " " + std::to_string(z + 1) : d.name;
        JsonObject x = cand(d.key + "#k" + std::to_string(z + 1), K_TEMP, nm, src,
                            d.fr_cur[z] != -128 ? dec_txt((float)d.fr_cur[z], 0, "°C") : std::string("–"));
        x["tt"] = 1;
      }
    }
  }
  // Gasflaschen und Tanks per Bluetooth (am Panel und an Satelliten)
  std::vector<std::string> seen;
  auto once = [&](const std::string &k) {
    for (auto &s : seen)
      if (s == k) return false;
    seen.push_back(k);
    return true;
  };
  auto mop = [&](const MopekaInfo &m, const std::string &src) {
    if (!once(m.key) || !gx_out_key_allowed(m.key)) return;
    JsonObject x = cand(m.key, K_TANK, m.name.empty() ? std::string(tr("Gasflasche")) : m.name, src, m.has ? pct_txt((float)m.percent) : std::string("–"));
    x["fluid"] = m.medium == MOP_PROPANE ? 8 : 1;
    if (m.capacity > 0) x["cap"] = (int)lroundf(m.capacity);
  };
  auto tru = [&](const TrumaInfo &t, const std::string &src) {
    if (!once(t.key) || !gx_out_key_allowed(t.key)) return;
    JsonObject x = cand(t.key, K_TANK, t.name.empty() ? std::string(tr("Gasflasche")) : t.name, src, t.has_reading ? pct_txt((float)t.percent) : std::string("–"));
    x["fluid"] = 8;
    x["cap"] = t.has_reading && t.percent > 5 && t.kg > 0 ? (int)lroundf(t.kg * 100.0f / t.percent) : 11;
  };
  for (auto &m : mopeka_list()) mop(m, "Mopeka");
  for (auto &t : truma_list()) tru(t, "Truma LevelControl");
  for (auto &m : panelsat_mopeka_list()) mop(m, panelsat_via_text(m.key));
  for (auto &t : panelsat_truma_list()) tru(t, panelsat_via_text(t.key));
}

std::string gx_out_set(JsonObjectConst o) {
  if (!s_mtx) return "Modul nicht gestartet.";
  ExtMem x;
  bool has_items = o["items"].is<JsonArrayConst>();
  std::vector<Ent> v;
  if (has_items) {
    std::string err = from_json(o["items"].as<JsonArrayConst>(), v);
    if (!err.empty()) return err;
  }
  bool on = o["on"].is<bool>() ? o["on"].as<bool>() : (bool)s_on;
  std::vector<Ent> copy;
  {
    Lock l;
    if (has_items) s_ent.swap(v);
    copy = s_ent;
  }
  bool was = s_on;
  s_on = on;
  if (has_items || on != was) s_dirty = true;
  if (on && !was) s_status = "Warte auf den GX …";
  // Flash schreiben ausserhalb der Sperre
  if (!save_cfg(copy, on)) return "Speichern fehlgeschlagen (Einstellungsspeicher voll?) – gilt nur bis zum Neustart.";
  return "";
}

void gx_out_debug() {
  if (!s_mtx) return;
  std::vector<Ent> v = copy_cfg();
  uint32_t sent = s_sent_ms;
  log_printf("GX-Ausgabe (Beta): %s, Status \"%s\", Topics soc/%s/…, am GX angemeldet: %s\n", s_on ? "an" : "aus", s_status, s_host,
             s_reg ? "ja" : "nein");
  log_printf("  Cerbo %s, %u Werte gewählt, Katalog mit %u, %lu Mal gesendet, zuletzt vor %ld s\n",
             cerbo_connected() ? "verbunden" : (cerbo_configured() ? "nicht verbunden" : "nicht eingetragen"), (unsigned)v.size(),
             (unsigned)s_cat_items, (unsigned long)s_sent_n, sent ? (long)((millis() - sent) / 1000) : -1L);
  ExtMem x;
  for (auto &e : v) {
    PsStr f;
    uint8_t cells;
    uint16_t capah;
    frag(e, f, cells, capah);
    log_printf("  %-4s %-4s \"%s\"  %s%s  -> %s\n", ent_id(e).c_str(), KIND_NAME[e.k], ent_name(e).c_str(), e.key.c_str(),
               e.hk.empty() ? "" : (" + " + e.hk).c_str(), f.c_str());
  }
}

#endif   // WITH_GXOUT
