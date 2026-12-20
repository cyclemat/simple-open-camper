// Eigene MQTT-Topics: siehe mqtt_user.h
#include "mqtt_user.h"

#if WITH_MQTT_USER
#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>
#include <math.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "i18n/i18n.h"
#include "pt_ext.h"
#include "rules.h"
#include "sat_proto.h"
#include "z2m.h"

namespace {

const size_t PAYLOAD_MAX = 8192;   // groessere Nachrichten (Geraetelisten …) werden nicht angesehen
const size_t TEXT_MAX = 48;        // Text-Wert, gekuerzt (Kachel zeigt ohnehin nur 16 Zeichen)

// JSON nur ueber PSRAM (Wunsch: nichts davon im internen RAM); ohne PSRAM normaler Heap
struct PsAlloc : ArduinoJson::Allocator {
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
PsAlloc s_ps;
// Kleine Stuecke (std::string der Eintraege) waehrenddessen ebenfalls ins PSRAM (P4: sonst intern)
struct ExtMem {
  ExtMem() { heap_caps_malloc_extmem_enable(16); }
  ~ExtMem() { heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN); }
};

struct Ent {
  // Einstellungen
  uint8_t n = 0;       // feste Nummer 1..MQU_MAX -> Punkt analog<n> / switch<n> (bleibt beim Loeschen anderer Eintraege)
  uint8_t kind = 0;    // 0 Wert, 1 Schalter
  bool ret = false;    // Schalter: Befehl mit retain senden
  std::string name, topic, path, unit, ct, on, off;   // ct = Befehls-Topic (leer = topic)
  // Laufzeit
  bool has = false, num = false, state = false;
  float value = NAN;
  std::string text, note;
  uint32_t ms = 0;
  char *pend = nullptr;   // letzte, noch nicht ausgewertete Nachricht (PSRAM)
  size_t pend_len = 0;
};
std::vector<Ent> s_ent;
SemaphoreHandle_t s_mtx = nullptr;
volatile uint32_t s_ver = 1;
volatile uint8_t s_count = 0;        // Zahl der Eintraege (ohne Sperre lesbar: 0 = Modul ruht)
volatile bool s_pending = false;     // mindestens eine Nachricht wartet
// Nach einer Aenderung (unter s_mtx): Topics, die der Arbeits-Task (neu) abonnieren soll – auch schon abonnierte,
// damit der Broker die gespeicherte (retained) Nachricht noch einmal schickt –, und solche, die keiner mehr braucht
std::vector<std::string> s_resub, s_dropped;

// Unter dieser Sperre nie panelsat_*/ui_tile_*/Regeln aufrufen (die fragen ueber points() wieder hier an)
struct Lock {
  Lock() { xSemaphoreTake(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s_mtx); }
};

std::string point_id(const Ent &e) { return sat_point_id(e.kind == 1 ? SP_SWITCH : SP_ANALOG, e.n); }
std::string point_key(const Ent &e) { return std::string("satio:") + MQU_SAT_ID + "/" + point_id(e); }

bool ieq(const std::string &a, const std::string &b) { return a.size() == b.size() && !strcasecmp(a.c_str(), b.c_str()); }

// Ganze Zeichenkette ist eine Zahl ("21.5", "21,5", " 3 ")?
bool parse_num(const std::string &s, double &out) {
  std::string t = s;
  for (auto &c : t)
    if (c == ',') c = '.';
  const char *b = t.c_str();
  while (*b == ' ') b++;
  if (!*b) return false;
  char *end = nullptr;
  double v = strtod(b, &end);
  if (end == b) return false;
  while (*end == ' ') end++;
  if (*end || isnan(v) || isinf(v)) return false;
  out = v;
  return true;
}

struct Got {
  bool ok = false, num = false;
  double n = 0;
  std::string s;
  const char *note = "";
};

// Text einer Nachricht: Rand-Leerzeichen/Zeilenenden weg, Steuerzeichen raus, gekuerzt (nicht mitten im UTF-8-Zeichen)
std::string clean_text(const char *p, size_t len) {
  while (len && (unsigned char)p[len - 1] <= ' ') len--;
  while (len && (unsigned char)*p <= ' ') { p++; len--; }
  if (len > TEXT_MAX) {
    len = TEXT_MAX;
    while (len && ((unsigned char)p[len] & 0xC0) == 0x80) len--;
  }
  std::string s(p, len);
  for (auto &c : s)
    if ((unsigned char)c < ' ') c = ' ';
  return s;
}

// Einfacher Pfad: Namen mit Punkt getrennt, [Zahl] fuer Listen; ein fuehrendes "$" wird geduldet
JsonVariantConst walk(JsonVariantConst v, const std::string &path) {
  size_t i = !path.empty() && path[0] == '$' ? 1 : 0;
  while (i < path.size() && !v.isNull()) {
    if (path[i] == '.') {
      i++;
    } else if (path[i] == '[') {
      size_t e = path.find(']', i);
      if (e == std::string::npos) return JsonVariantConst();
      v = v[(size_t)atoi(path.c_str() + i + 1)];
      i = e + 1;
    } else {
      size_t e = path.find_first_of(".[", i);
      if (e == std::string::npos) e = path.size();
      v = v[path.substr(i, e - i)];
      i = e;
    }
  }
  return v;
}

Got extract(const char *p, size_t len, const std::string &path) {
  Got g;
  if (path.empty()) {
    g.s = clean_text(p, len);
    g.ok = true;
  } else {
    JsonDocument d(&s_ps);   // lebt nur fuer diese Auswertung
    // 24 Ebenen statt der ueblichen 10 (laeuft in der Hauptschleife, jede Ebene kostet etwas Stack)
    if (deserializeJson(d, p, len, DeserializationOption::NestingLimit(24))) {
      g.note = "Inhalt ist kein JSON";
      return g;
    }
    JsonVariantConst v = walk(d.as<JsonVariantConst>(), path);
    if (v.isNull()) {
      g.note = "JSON-Pfad nicht gefunden";
      return g;
    }
    if (v.is<bool>()) {
      g.num = true;
      g.n = v.as<bool>() ? 1 : 0;
      g.s = v.as<bool>() ? "true" : "false";
    } else if (v.is<double>()) {
      g.num = true;
      g.n = v.as<double>();
      serializeJson(v, g.s);
    } else if (v.is<const char *>()) {
      const char *t = v.as<const char *>();
      g.s = clean_text(t, strlen(t));
    } else {
      g.note = "JSON-Pfad zeigt auf keinen einzelnen Wert";
      return g;
    }
    g.ok = true;
  }
  if (!g.num && parse_num(g.s, g.n)) g.num = true;
  return g;
}

// Zustand eines Schalters aus dem empfangenen Wert; false = nicht erkennbar
bool state_of(const Ent &e, const Got &g, bool &on) {
  if (!e.on.empty() && ieq(g.s, e.on)) { on = true; return true; }
  if (!e.off.empty() && ieq(g.s, e.off)) { on = false; return true; }
  if (g.num) { on = g.n != 0; return true; }
  if (ieq(g.s, "on") || ieq(g.s, "true") || ieq(g.s, "open")) { on = true; return true; }
  if (ieq(g.s, "off") || ieq(g.s, "false") || ieq(g.s, "closed")) { on = false; return true; }
  return false;
}

uint8_t class_of_unit(const std::string &u) {
  if (u == "\xC2\xB0" "C") return SC_TEMP;
  if (u == "V") return SC_VOLTAGE;
  if (u == "A") return SC_CURRENT;
  if (u == "W") return SC_POWER;
  if (u == "bar") return SC_PRESSURE;
  if (u == "ppm") return SC_CO2;
  if (u == "kg") return SC_WEIGHT;
  if (u == "l") return SC_VOLUME;
  return SC_NONE;
}

// ---------------------------------------------------------------- Einstellungen <-> JSON
void to_json(const Ent &e, JsonObject o) {
  o["n"] = e.n;
  o["kind"] = e.kind;
  o["name"] = e.name;
  o["topic"] = e.topic;
  if (!e.path.empty()) o["path"] = e.path;
  if (!e.unit.empty()) o["unit"] = e.unit;
  if (e.kind == 1) {
    if (!e.ct.empty()) o["ct"] = e.ct;
    o["on"] = e.on;
    o["off"] = e.off;
    if (e.ret) o["ret"] = true;
  }
}

std::string field(JsonObjectConst x, const char *k, size_t max) {
  std::string s = x[k] | "";
  while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back();
  size_t a = 0;
  while (a < s.size() && (unsigned char)s[a] <= ' ') a++;
  s.erase(0, a);
  if (s.size() > max) {   // kein halbes UTF-8-Zeichen: nicht vor einem Folgebyte abschneiden
    size_t n = max;
    while (n && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
    s.resize(n);
  }
  return s;
}

// Liste aus JSON lesen und pruefen; Fehlertext (deutsch) oder ""
std::string from_json(JsonArrayConst a, std::vector<Ent> &out) {
  if (a.size() > MQU_MAX) return "Zu viele Einträge (höchstens 16).";
  bool used[MQU_MAX + 1] = {};
  for (JsonObjectConst x : a) {
    Ent e;
    e.kind = (x["kind"] | 0) == 1 ? 1 : 0;
    e.name = field(x, "name", 32);
    e.topic = field(x, "topic", 128);
    e.path = field(x, "path", 64);
    e.unit = field(x, "unit", 12);
    if (e.kind == 1) {
      e.ct = field(x, "ct", 128);
      e.on = field(x, "on", 32);
      e.off = field(x, "off", 32);
      if (e.on.empty()) e.on = "ON";
      if (e.off.empty()) e.off = "OFF";
      e.ret = x["ret"] | false;
      e.unit.clear();
      if (e.topic.empty() && e.ct.empty()) return "Schalter: Zustands- oder Befehls-Topic fehlt.";
      if (e.on == e.off) return "Schalter: Inhalt für an und aus ist gleich.";
    } else if (e.topic.empty()) {
      return "Topic fehlt.";
    }
    if (e.topic.find_first_of("#+") != std::string::npos || e.ct.find_first_of("#+") != std::string::npos)
      return "Topics dürfen kein + oder # enthalten.";
    int n = x["n"] | 0;
    e.n = n >= 1 && n <= MQU_MAX && !used[n] ? (uint8_t)n : 0;
    if (e.n) used[e.n] = true;
    out.push_back(std::move(e));
  }
  for (auto &e : out)   // neue Eintraege: kleinste freie Nummer
    if (!e.n)
      for (int n = 1; n <= MQU_MAX; n++)
        if (!used[n]) {
          used[n] = true;
          e.n = (uint8_t)n;
          break;
        }
  return "";
}

bool save_cfg(const std::vector<Ent> &v) {
  JsonDocument d(&s_ps);
  JsonArray a = d["items"].to<JsonArray>();
  for (auto &e : v) to_json(e, a.add<JsonObject>());
  std::string s;
  serializeJson(d, s);
  Preferences p;
  if (!p.begin("mqttuser", false)) return false;
  bool ok = true;
  if (v.empty()) p.remove("cfg");
  else ok = p.putBytes("cfg", s.data(), s.size()) == s.size();
  p.end();
  return ok;
}

// ---------------------------------------------------------------- Punkte
std::vector<SatPoint> ext_points() {
  std::vector<SatPoint> r;
  if (!s_mtx || !s_count) return r;
  Lock l;
  uint32_t now = millis();
  for (auto &e : s_ent) {
    SatPoint p;
    p.idx = e.n;
    p.name = e.name.empty() ? (e.topic.empty() ? e.ct : e.topic) : e.name;
    if (e.kind == 1) {
      p.kind = SP_SWITCH;
      p.cls = SC_ONOFF;
      p.ok = true;
      p.on = e.state;
      p.value = e.state ? 1 : 0;
    } else {
      p.kind = SP_ANALOG;
      p.cls = class_of_unit(e.unit);
      p.unit = e.unit;
      if (e.has && e.num) {
        p.ok = true;
        p.value = e.value;
      } else if (e.has) {   // Text statt Zahl
        p.ctl = SPC_TEXT;
        p.status = e.text;
        p.ok = true;
      } else {
        p.status = tr("Noch keine Nachricht");
      }
    }
    p.id = sat_point_id(p.kind, p.idx);
    if (e.has) p.age_s = (int32_t)((now - e.ms) / 1000);
    if (!e.note.empty() && p.ctl != SPC_TEXT) p.status = tr(e.note.c_str());
    r.push_back(std::move(p));
  }
  return r;
}
uint32_t ext_version() { return s_ver; }
bool ext_sw(uint8_t idx, bool on, std::string *err) {
  std::string topic, pl;
  bool ret = false, optimistic = false, found = false;
  {
    Lock l;
    for (auto &e : s_ent)
      if (e.kind == 1 && e.n == idx) {
        topic = e.ct.empty() ? e.topic : e.ct;
        pl = on ? e.on : e.off;
        ret = e.ret;
        optimistic = e.topic.empty();   // ohne Zustands-Topic meldet niemand zurueck
        found = true;
        break;
      }
  }
  if (!found) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (!mqtt_user_publish(topic, pl, ret, err)) return false;
  if (optimistic) {
    Lock l;
    for (auto &e : s_ent)
      if (e.kind == 1 && e.n == idx && e.state != on) {
        e.state = on;
        e.has = true;
        e.ms = millis();
        s_ver = s_ver + 1;
      }
  }
  return true;
}
const PtExt MQU_EXT = {MQU_SAT_ID, "Eigene MQTT-Topics", ext_points, ext_version, ext_sw};

void free_pending(std::vector<Ent> &v) {
  for (auto &e : v) {
    if (e.pend) heap_caps_free(e.pend);
    e.pend = nullptr;
  }
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void mqtt_user_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateMutex();
  ExtMem x;
  Preferences p;
  std::string js;
  if (p.begin("mqttuser", true)) {
    if (size_t n = p.isKey("cfg") ? p.getBytesLength("cfg") : 0) {
      js.resize(n);
      p.getBytes("cfg", &js[0], n);
    }
    p.end();
  }
  if (!js.empty()) {
    JsonDocument d(&s_ps);
    std::vector<Ent> v;
    if (!deserializeJson(d, js) && from_json(d["items"].as<JsonArrayConst>(), v).empty()) {
      Lock l;
      s_ent = std::move(v);
      s_count = (uint8_t)s_ent.size();
    }
  }
  pt_ext_add(&MQU_EXT);
  if (s_count) log_i("Eigene MQTT-Topics: %u", (unsigned)s_count);
}

void mqu_handle(const std::string &topic, const char *payload, size_t len) {
  if (!s_count || !s_mtx || len > PAYLOAD_MAX) return;
  if (xSemaphoreTake(s_mtx, pdMS_TO_TICKS(20)) != pdTRUE) return;   // lieber eine Nachricht verlieren als den MQTT-Task aufhalten
  for (auto &e : s_ent) {
    if (e.topic != topic) continue;
    char *c = (char *)heap_caps_malloc(len + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!c) c = (char *)malloc(len + 1);
    if (!c) continue;
    memcpy(c, payload, len);
    c[len] = 0;
    if (e.pend) heap_caps_free(e.pend);   // nur die neueste zaehlt
    e.pend = c;
    e.pend_len = len;
    s_pending = true;
  }
  xSemaphoreGive(s_mtx);
}

void mqtt_user_loop() {
  if (!s_pending || !s_mtx) return;
  s_pending = false;
  ExtMem x;
  for (int n = 1; n <= MQU_MAX; n++) {
    char *p = nullptr;
    size_t len = 0;
    Ent cfg;   // Kopie der Einstellungen (ohne Laufzeit)
    {
      Lock l;
      for (auto &e : s_ent)
        if (e.n == n && e.pend) {
          p = e.pend;
          len = e.pend_len;
          e.pend = nullptr;
          cfg.n = e.n;
          cfg.kind = e.kind;
          cfg.topic = e.topic;
          cfg.path = e.path;
          cfg.on = e.on;
          cfg.off = e.off;
          break;
        }
    }
    if (!p) continue;
    Got g = extract(p, len, cfg.path);   // ausserhalb der Sperre: JSON ueber PSRAM
    heap_caps_free(p);
    bool event = false;
    {
      Lock l;
      for (auto &e : s_ent) {
        if (e.n != n || e.kind != cfg.kind || e.topic != cfg.topic || e.path != cfg.path) continue;   // inzwischen geaendert
        std::string note = g.note;
        bool on = false, st_ok = g.ok && e.kind == 1 && state_of(e, g, on);
        if (g.ok && e.kind == 1 && !st_ok) note = "Inhalt passt weder zu an noch zu aus";
        bool chg = e.note != note;
        e.note = note;
        if (st_ok) {
          chg = chg || !e.has || e.state != on;
          e.state = on;
          e.has = true;
          e.ms = millis();
          event = true;
        } else if (g.ok && e.kind == 0) {
          if (g.num) {
            chg = chg || !e.has || !e.num || e.value != (float)g.n;
            e.value = (float)g.n;
            e.text.clear();
          } else {
            chg = chg || !e.has || e.num || e.text != g.s;
            e.text = g.s;
            e.value = NAN;
          }
          e.num = g.num;
          e.has = true;
          e.ms = millis();
          event = true;
        }
        if (chg) s_ver = s_ver + 1;   // nur echte Aenderungen: sonst zeichnet die Oberflaeche staendig neu
        break;
      }
    }
    // Regel-Ausloeser "MQTT-Topic meldet" – auch bei gleichem Wert (Taster). Wert steht schon im Punkt.
    if (event) rules_mqtt_event(point_key(cfg), g.s);
  }
}

bool mqtt_user_publish(const std::string &topic, const std::string &payload, bool retain, std::string *err) {
  const char *e = topic.empty() ? "Kein Topic angegeben."
                  : topic.size() > 128 || payload.size() > 1024 ? "Topic oder Inhalt zu lang."
                  : topic.find_first_of("#+") != std::string::npos ? "Topics dürfen kein + oder # enthalten."
                  : !z2m_connected() ? "Keine Verbindung zum MQTT-Broker." : nullptr;
  if (e) {
    if (err) *err = tr(e);
    return false;
  }
  if (retain) z2m_publish_retained(topic, payload);
  else z2m_publish(topic, payload);
  return true;
}

std::vector<std::pair<std::string, std::string>> mqtt_user_keys() {
  std::vector<std::pair<std::string, std::string>> r;
  if (!s_mtx || !s_count) return r;
  Lock l;
  for (auto &e : s_ent) r.push_back({point_key(e), e.name.empty() ? (e.topic.empty() ? e.ct : e.topic) : e.name});
  return r;
}

std::vector<std::string> mqu_topics() {
  std::vector<std::string> r;
  if (!s_mtx || !s_count) return r;
  Lock l;
  for (auto &e : s_ent)
    if (!e.topic.empty() && std::find(r.begin(), r.end(), e.topic) == r.end()) r.push_back(e.topic);
  return r;
}
std::vector<std::string> mqu_take_new_topics() {
  std::vector<std::string> r;
  if (!s_mtx) return r;
  Lock l;
  r.swap(s_resub);
  return r;
}
std::vector<std::string> mqu_take_dropped_topics() {
  std::vector<std::string> r;
  if (!s_mtx) return r;
  Lock l;
  r.swap(s_dropped);
  return r;
}
bool mqu_wants_topic(const std::string &topic) {
  if (!s_mtx || !s_count) return false;
  Lock l;
  for (auto &e : s_ent)
    if (e.topic == topic) return true;
  return false;
}

void mqtt_user_json(JsonObject o) {
  o["max"] = MQU_MAX;
  o["connected"] = z2m_connected();
  JsonArray a = o["items"].to<JsonArray>();
  if (!s_mtx) return;
  Lock l;
  uint32_t now = millis();
  for (auto &e : s_ent) {
    JsonObject x = a.add<JsonObject>();
    to_json(e, x);
    x["key"] = point_key(e);
    JsonObject st = x["st"].to<JsonObject>();
    st["has"] = e.has;
    if (e.has) {
      st["age"] = (now - e.ms) / 1000;
      if (e.kind == 1) st["on"] = e.state;
      else if (e.num) st["v"] = e.value;
      else st["t"] = e.text;
    }
    if (!e.note.empty()) st["note"] = tr(e.note.c_str());
  }
}

std::string mqtt_user_set(JsonObjectConst o) {
  if (!s_mtx) return "Modul nicht gestartet.";
  if (!o["items"].is<JsonArrayConst>()) return "Ungültige Anfrage.";
  std::vector<Ent> v;
  std::string err = from_json(o["items"].as<JsonArrayConst>(), v);
  if (!err.empty()) return err;
  {
    Lock l;
    for (auto &e : v)   // unveraenderte Eintraege behalten ihren Wert
      for (auto &old : s_ent)
        if (old.n == e.n && old.kind == e.kind && old.topic == e.topic && old.path == e.path) {
          e.has = old.has;
          e.num = old.num;
          e.state = old.state;
          e.value = old.value;
          e.text = old.text;
          e.note = old.note;
          e.ms = old.ms;
          break;
        }
    auto add = [](std::vector<std::string> &to, const std::string &t) {
      if (!t.empty() && std::find(to.begin(), to.end(), t) == to.end()) to.push_back(t);
    };
    for (auto &e : v)   // neu oder geaendert (kein uebernommener Wert): (neu) abonnieren
      if (!e.has) {
        add(s_resub, e.topic);
        s_dropped.erase(std::remove(s_dropped.begin(), s_dropped.end(), e.topic), s_dropped.end());
      }
    for (auto &old : s_ent) {   // Topics, die kein Eintrag mehr nutzt
      bool used = false;
      for (auto &e : v) used = used || e.topic == old.topic;
      if (!used) {
        add(s_dropped, old.topic);
        s_resub.erase(std::remove(s_resub.begin(), s_resub.end(), old.topic), s_resub.end());
      }
    }
    free_pending(s_ent);
    s_ent.swap(v);
    s_count = (uint8_t)s_ent.size();
    s_ver = s_ver + 1;
  }
  std::vector<Ent> copy;
  {
    Lock l;
    copy = s_ent;   // pend ist hier ueberall nullptr (gerade freigegeben), Laufzeitwerte stoeren beim Speichern nicht
    for (auto &e : copy) e.pend = nullptr;
  }
  // Flash schreiben ausserhalb der Sperre (MQTT-Task wartet nur 20 ms)
  if (!save_cfg(copy)) return "Speichern fehlgeschlagen (Einstellungsspeicher voll?) – die Topics gelten nur bis zum Neustart.";
  return "";
}

void mqtt_user_debug() {
  if (!s_mtx) return;
  std::vector<Ent> copy;
  {
    Lock l;
    copy = s_ent;
    for (auto &e : copy) e.pend = nullptr;
  }
  log_printf("Eigene MQTT-Topics: %u von %u, MQTT %s\n", (unsigned)copy.size(), (unsigned)MQU_MAX, z2m_connected() ? "verbunden" : "nicht verbunden");
  uint32_t now = millis();
  for (auto &e : copy) {
    char val[72];
    if (!e.has) snprintf(val, sizeof(val), "noch keine Nachricht");
    else if (e.kind == 1) snprintf(val, sizeof(val), "%s (vor %u s)", e.state ? "an" : "aus", (unsigned)((now - e.ms) / 1000));
    else if (e.num) snprintf(val, sizeof(val), "%g %s (vor %u s)", e.value, e.unit.c_str(), (unsigned)((now - e.ms) / 1000));
    else snprintf(val, sizeof(val), "\"%s\" (vor %u s)", e.text.c_str(), (unsigned)((now - e.ms) / 1000));
    log_printf("  %s  %s  \"%s\"  Topic %s%s%s  -> %s%s%s\n", point_id(e).c_str(), e.kind == 1 ? "Schalter" : "Wert", e.name.c_str(),
               e.topic.empty() ? "-" : e.topic.c_str(), e.path.empty() ? "" : "  Pfad ", e.path.c_str(), val, e.note.empty() ? "" : "  Hinweis: ",
               e.note.c_str());
    if (e.kind == 1)
      log_printf("      Befehl an %s: an \"%s\", aus \"%s\"%s\n", (e.ct.empty() ? e.topic : e.ct).c_str(), e.on.c_str(), e.off.c_str(), e.ret ? " (retain)" : "");
  }
}

#endif   // WITH_MQTT_USER
