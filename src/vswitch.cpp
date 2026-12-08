// Virtuelle Schalter (siehe vswitch.h)
#include "vswitch.h"
#include <Preferences.h>
#include <mutex>
#include <stdlib.h>
#include "i18n/i18n.h"

namespace {
struct Vs {
  uint8_t id;
  std::string name;
  bool on;
};
std::vector<Vs> s_vs;
bool s_loaded = false;
uint32_t s_dev_ver = 1, s_st_ver = 1;
std::mutex s_mx;

// NVS: "ids" = "1,2,5", "n<id>" = Name, "st" = Zustaende als Bitmaske (Bit = id), "nx" = naechste Nummer
void load() {
  if (s_loaded) return;
  s_loaded = true;
  Preferences p;
  if (!p.begin("vsw", true)) return;   // noch nie angelegt
  std::string ids = p.getString("ids", "").c_str();
  uint32_t st = p.getUInt("st", 0);
  for (size_t i = 0; i < ids.size();) {
    size_t j = ids.find(',', i);
    if (j == std::string::npos) j = ids.size();
    int id = atoi(ids.substr(i, j - i).c_str());
    if (id > 0 && id < 32 && s_vs.size() < VSW_MAX)
      s_vs.push_back({(uint8_t)id, p.getString(("n" + std::to_string(id)).c_str(), "").c_str(), ((st >> id) & 1) != 0});
    i = j + 1;
  }
  p.end();
}

void save_state() {
  uint32_t st = 0;
  for (auto &v : s_vs)
    if (v.on) st |= 1u << v.id;
  Preferences p;
  if (!p.begin("vsw", false)) return;
  p.putUInt("st", st);
  p.end();
}

void save_list(int next) {
  std::string ids;
  for (auto &v : s_vs) ids += (ids.empty() ? "" : ",") + std::to_string(v.id);
  Preferences p;
  if (!p.begin("vsw", false)) return;
  p.putString("ids", ids.c_str());
  for (auto &v : s_vs) p.putString(("n" + std::to_string(v.id)).c_str(), v.name.c_str());
  if (next > 0) p.putUChar("nx", (uint8_t)next);
  p.end();
  save_state();
}

int id_of(const std::string &key) {
  if (key.compare(0, 4, "vsw:") != 0) return -1;
  return atoi(key.c_str() + 4);
}

Vs *find(const std::string &key) {
  int id = id_of(key);
  for (auto &v : s_vs)
    if (v.id == id) return &v;
  return nullptr;
}

void fill(const Vs &v, ControlView &o) {
  o = ControlView();
  o.key = "vsw:" + std::to_string(v.id);
  o.ieee = "vsw" + std::to_string(v.id);
  o.name = v.name;
  o.model = tr("Virtueller Schalter");
  o.vendor = "Panel";
  o.kind = CTL_SWITCH;
  o.known = true;
  o.on = v.on;
  o.online = true;
}
}  // namespace

bool vsw_is_key(const std::string &key) { return key.compare(0, 4, "vsw:") == 0; }

bool vsw_get(const std::string &key, ControlView &out) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  Vs *v = find(key);
  if (!v) return false;
  fill(*v, out);
  return true;
}

void vsw_all(std::vector<ControlView> &out) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  for (auto &v : s_vs) {
    ControlView o;
    fill(v, o);
    out.push_back(std::move(o));
  }
}

size_t vsw_count() {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  return s_vs.size();
}

void vsw_set_on(const std::string &key, bool on) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  Vs *v = find(key);
  if (!v || v->on == on) return;
  v->on = on;
  s_st_ver++;
  save_state();
}

void vsw_toggle(const std::string &key) {
  bool on;
  {
    std::lock_guard<std::mutex> l(s_mx);
    load();
    Vs *v = find(key);
    if (!v) return;
    on = !v->on;
  }
  vsw_set_on(key, on);
}

uint32_t vsw_devices_version() { return s_dev_ver; }
uint32_t vsw_state_version() { return s_st_ver; }

std::string vsw_add(const std::string &name, std::string &err) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  if (s_vs.size() >= VSW_MAX) {
    err = tr("Höchstens 16 virtuelle Schalter.");
    return "";
  }
  // Nummern nicht gleich wiederverwenden: Kacheln/Regeln eines geloeschten Schalters sollen nicht den neuen treffen
  int nx = 1;
  {
    Preferences p;
    if (p.begin("vsw", true)) {
      nx = p.getUChar("nx", 1);
      p.end();
    }
  }
  auto used = [](int id) {
    for (auto &v : s_vs)
      if (v.id == id) return true;
    return false;
  };
  int id = -1;
  for (int k = 0; k < 31 && id < 0; k++) {
    int c = (nx - 1 + k) % 31 + 1;   // 1..31
    if (!used(c)) id = c;
  }
  if (id < 0) {
    err = tr("Höchstens 16 virtuelle Schalter.");
    return "";
  }
  std::string n = name.empty() ? std::string(tr("Virtueller Schalter")) + " " + std::to_string(id) : name.substr(0, 32);
  s_vs.push_back({(uint8_t)id, n, false});
  s_dev_ver++;
  save_list(id % 31 + 1);
  return "vsw:" + std::to_string(id);
}

bool vsw_remove(const std::string &key) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  int id = id_of(key);
  for (size_t i = 0; i < s_vs.size(); i++)
    if (s_vs[i].id == id) {
      s_vs.erase(s_vs.begin() + i);
      Preferences p;
      if (p.begin("vsw", false)) {
        p.remove(("n" + std::to_string(id)).c_str());
        p.end();
      }
      s_dev_ver++;
      save_list(0);
      return true;
    }
  return false;
}

bool vsw_rename(const std::string &key, const std::string &name) {
  std::lock_guard<std::mutex> l(s_mx);
  load();
  Vs *v = find(key);
  if (!v || name.empty()) return false;
  v->name = name.substr(0, 32);
  s_dev_ver++;
  save_list(0);
  return true;
}
