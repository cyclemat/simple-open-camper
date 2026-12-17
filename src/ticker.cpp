// Lauftext-Kacheln (siehe ticker.h)
#include "ticker.h"
#if WITH_TICKER
#include <ArduinoJson.h>
#include <Preferences.h>
#include <mutex>
#include <stdlib.h>
#include "i18n/i18n.h"

namespace {
std::vector<Ticker> s_tk;
bool s_loaded = false;
uint32_t s_ver = 1;
std::mutex s_mx;

std::string key_of(int id) { return "txt:" + std::to_string(id); }

int id_of(const std::string &key) {
  if (key.compare(0, 4, "txt:") != 0) return -1;
  return atoi(key.c_str() + 4);
}

Ticker *find(const std::string &key) {
  int id = id_of(key);
  for (auto &t : s_tk)
    if (t.id == id) return &t;
  return nullptr;
}

// Text auf TICKER_TEXT_MAX Bytes kuerzen, ohne ein UTF-8-Zeichen zu zerschneiden; Zeilenumbrueche -> Leerzeichen
// (laufend), im festen Modus bleiben sie
std::string clean(const std::string &s, bool keep_nl) {
  std::string r;
  r.reserve(s.size());
  for (char c : s) {
    if (c == '\r') continue;
    if (c == '\n' && !keep_nl) c = ' ';
    if ((unsigned char)c < 0x20 && c != '\n') continue;
    r += c;
  }
  if (r.size() > TICKER_TEXT_MAX) {
    size_t n = TICKER_TEXT_MAX;
    while (n > 0 && ((unsigned char)r[n] & 0xC0) == 0x80) n--;
    r.resize(n);
  }
  return r;
}

void norm(Ticker &t) {
  t.name = t.name.substr(0, 32);
  t.text = clean(t.text, t.mode != 0);
  t.color &= 0xFFFFFF;
  t.bg &= 0xFFFFFF;
  if (t.speed < 1) t.speed = 1;
  if (t.speed > 5) t.speed = 5;
  if (t.size > 3) t.size = 3;
  if (t.mode > 2) t.mode = 0;
  t.icon = t.icon.substr(0, 32);
}

void load() {
  if (s_loaded) return;
  s_loaded = true;
  Preferences p;
  if (!p.begin("ticker", true)) return;   // noch nie angelegt
  std::string ids = p.getString("ids", "").c_str();
  for (size_t i = 0; i < ids.size();) {
    size_t j = ids.find(',', i);
    if (j == std::string::npos) j = ids.size();
    int id = atoi(ids.substr(i, j - i).c_str());
    i = j + 1;
    if (id <= 0 || id > 99 || s_tk.size() >= TICKER_MAX) continue;
    String js = p.getString(("t" + std::to_string(id)).c_str(), "");
    JsonDocument d;
    if (deserializeJson(d, js.c_str())) continue;
    Ticker t;
    t.id = (uint8_t)id;
    t.key = key_of(id);
    t.name = d["n"] | "";
    t.text = d["t"] | "";
    t.color = d["c"] | 0xF3A43Bu;
    t.bg = d["b"] | 0u;
    t.speed = d["s"] | 3;
    t.size = d["z"] | 1;
    t.mode = d["m"] | 0;
    t.icon = d["i"] | "";
    norm(t);
    s_tk.push_back(t);
  }
  p.end();
}

void save_one(Preferences &p, const Ticker &t) {
  JsonDocument d;
  d["n"] = t.name;
  d["t"] = t.text;
  d["c"] = t.color;
  if (t.bg) d["b"] = t.bg;
  d["s"] = t.speed;
  d["z"] = t.size;
  d["m"] = t.mode;
  if (!t.icon.empty()) d["i"] = t.icon;
  std::string js;
  serializeJson(d, js);
  p.putString(("t" + std::to_string(t.id)).c_str(), js.c_str());
}

void save_ids(Preferences &p, int next) {
  std::string ids;
  for (auto &t : s_tk) ids += (ids.empty() ? "" : ",") + std::to_string(t.id);
  p.putString("ids", ids.c_str());
  if (next > 0) p.putUChar("nx", (uint8_t)next);
}
}  // namespace

bool ticker_is_key(const std::string &key) { return key.compare(0, 4, "txt:") == 0; }

bool ticker_get(const std::string &key, Ticker &out) {
  if (!ticker_is_key(key)) return false;
  std::lock_guard<std::mutex> l(s_mx);
  load();
  Ticker *t = find(key);
  if (!t) return false;
  out = *t;
  return true;
}

std::vector<Ticker> ticker_all() {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  return s_tk;
}

size_t ticker_count() {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  return s_tk.size();
}

uint32_t ticker_version() { return s_ver; }

std::string ticker_add(const Ticker &in, std::string &err) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  if (s_tk.size() >= TICKER_MAX) {
    err = tr("Höchstens 8 Lauftexte.");
    return "";
  }
  // Nummern nicht gleich wiederverwenden: Kacheln/Regeln eines geloeschten Lauftexts sollen nicht den neuen treffen
  Preferences p;
  if (!p.begin("ticker", false)) {
    err = tr("Speichern ging nicht");
    return "";
  }
  int nx = p.getUChar("nx", 1);
  auto used = [](int id) {
    for (auto &t : s_tk)
      if (t.id == id) return true;
    return false;
  };
  int id = -1;
  for (int k = 0; k < 99 && id < 0; k++) {
    int c = (nx - 1 + k) % 99 + 1;   // 1..99
    if (!used(c)) id = c;
  }
  Ticker t = in;
  t.id = (uint8_t)id;
  t.key = key_of(id);
  t.live.clear();
  if (t.name.empty()) t.name = std::string(tr("Lauftext")) + " " + std::to_string(id);
  if (t.text.empty()) t.text = tr("Willkommen an Bord!");
  norm(t);
  s_tk.push_back(t);
  save_one(p, t);
  save_ids(p, id % 99 + 1);
  p.end();
  s_ver++;
  return t.key;
}

std::string ticker_save(const std::string &key, const Ticker &in) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  Ticker *t = find(key);
  if (!t) return tr("Lauftext nicht gefunden");
  std::string live = t->live;
  uint8_t id = t->id;
  *t = in;
  t->id = id;
  t->key = key_of(id);
  t->live = live;
  if (t->name.empty()) t->name = std::string(tr("Lauftext")) + " " + std::to_string(id);
  norm(*t);
  Preferences p;
  if (!p.begin("ticker", false)) return tr("Speichern ging nicht");
  save_one(p, *t);
  p.end();
  s_ver++;
  return "";
}

bool ticker_remove(const std::string &key) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  int id = id_of(key);
  for (size_t i = 0; i < s_tk.size(); i++)
    if (s_tk[i].id == id) {
      s_tk.erase(s_tk.begin() + i);
      Preferences p;
      if (p.begin("ticker", false)) {
        p.remove(("t" + std::to_string(id)).c_str());
        save_ids(p, 0);
        p.end();
      }
      s_ver++;
      return true;
    }
  return false;
}

bool ticker_set_text(const std::string &key, const std::string &text) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  Ticker *t = find(key);
  if (!t) return false;
  std::string v = clean(text, t->mode != 0);
  if (v == t->live) return true;
  t->live = v;
  s_ver++;
  return true;
}
#endif
