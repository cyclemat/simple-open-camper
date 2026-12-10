// Zigbee direkt: ALLE Werte der Geraete als Punkte (wie die Anschluesse eines Satelliten) – wird am Ende von
// zb_direct.cpp eingebunden (gleicher anonymer Namensraum: s_devs, Lock, prop(), send_vals() …).
//
// Schluessel "satio:Zigbee/<art><nr>" ueber pt_ext.h -> Geraeteliste, Kacheln, Regeln, Home Assistant, Live-Ansicht.
//   Sensoren (Temperatur, Feuchte, Leistung, Akku …)       -> Messwert
//   Kontakte, Bewegung, Wasser, Rauch …                    -> Eingang (Kontakt: zu/offen, sonst an/aus)
//   setzbare Ein/Aus-Werte                                  -> Schalter
//   setzbare Zahlen / Auswahlen / Texte / Befehle           -> Messwert mit Bedienfenster (Zahl, Auswahl, Text, Knopf)
//   Rollo, Thermostat, Schloss, Luefter                     -> Schalter mit Bedienfenster wie bei Zigbee2MQTT
// Lampen und Steckdosen mit Ein/Aus-Cluster bleiben die bisherigen Kacheln "zb:<ieee>" (controls_of) – ihre
// Messwerte (Leistung, Energie …) kommen zusaetzlich als Punkte.
//
// Woher die Werte kommen: Treiberliste des Moduls ("drv": Name, Art, Einheit, Zugriff, Gruppe) und die Werte, die das
// Geraet tatsaechlich meldet ("state"); Grenzen und Auswahlwerte aus "config". Nummern bleiben ueber Neustarts gleich
// (NVS "zbdpts", wie die MQTT-Discovery).
#include "../zigbee-h2/include/zb_drivers.h"
#include "mqtt_disco.h"   // mqd_mode_text(): Betriebsarten lesbar
#include "panelsat.h"    // SATIO_KEY_PREFIX
#include "pt_ext.h"

namespace {

enum : uint8_t { ZA_NONE = 0, ZA_COVER, ZA_CLIMATE, ZA_LOCK, ZA_FAN };

struct ZName {
  const char *p, *de;
  uint8_t cls;
  const char *unit;   // Einheit, falls der Treiber keine nennt
};
const ZName ZNAMES[] = {
    {"temperature", "Temperatur", SC_TEMP, "°C"},
    {"local_temperature", "Temperatur", SC_TEMP, "°C"},
    {"device_temperature", "Gerätetemperatur", SC_TEMP, "°C"},
    {"humidity", "Luftfeuchte", SC_HUMIDITY, "%"},
    {"soil_moisture", "Bodenfeuchte", SC_HUMIDITY, "%"},
    {"pressure", "Luftdruck", SC_PRESSURE, "hPa"},
    {"battery", "Akku", SC_NONE, "%"},
    {"voltage", "Spannung", SC_VOLTAGE, ""},
    {"power", "Leistung", SC_POWER, "W"},
    {"current", "Strom", SC_CURRENT, "A"},
    {"energy", "Energie", SC_NONE, "kWh"},
    {"illuminance", "Helligkeit", SC_NONE, "lx"},
    {"illuminance_lux", "Helligkeit", SC_NONE, "lx"},
    {"co2", "CO₂", SC_CO2, "ppm"},
    {"voc", "VOC", SC_NONE, ""},
    {"pm25", "Feinstaub PM2,5", SC_NONE, ""},
    {"formaldehyd", "Formaldehyd", SC_NONE, ""},
    {"contact", "Kontakt", SC_BINARY, ""},
    {"occupancy", "Bewegung", SC_ONOFF, ""},
    {"presence", "Anwesenheit", SC_ONOFF, ""},
    {"water_leak", "Wasser", SC_ONOFF, ""},
    {"smoke", "Rauch", SC_ONOFF, ""},
    {"gas", "Gas", SC_ONOFF, ""},
    {"carbon_monoxide", "Kohlenmonoxid", SC_ONOFF, ""},
    {"vibration", "Vibration", SC_ONOFF, ""},
    {"tamper", "Sabotage", SC_ONOFF, ""},
    {"battery_low", "Akku schwach", SC_ONOFF, ""},
    {"action", "Aktion", SC_NONE, ""},
    {"state", "Schalter", SC_NONE, ""},
    {"brightness", "Helligkeit", SC_NONE, ""},
    {"position", "Position", SC_NONE, "%"},
    {"current_heating_setpoint", "Solltemperatur", SC_TEMP, "°C"},
    {"occupied_heating_setpoint", "Solltemperatur", SC_TEMP, "°C"},
    {"system_mode", "Betriebsart", SC_NONE, ""},
    {"running_state", "Zustand", SC_NONE, ""},
    {"preset", "Voreinstellung", SC_NONE, ""},
    {"child_lock", "Kindersicherung", SC_NONE, ""},
    {"power_on_behavior", "Verhalten nach Stromausfall", SC_NONE, ""},
    {"lock_state", "Schloss", SC_NONE, ""},
    {"fan_mode", "Lüfterstufe", SC_NONE, ""},
};
const ZName *zname(const std::string &base) {
  for (auto &x : ZNAMES)
    if (base == x.p) return &x;
  return nullptr;
}

// Lampen-/Schalterwerte, die schon die Kachel "zb:<ieee>" zeigt
bool light_base(const std::string &b) {
  static const char *const L[] = {"state", "brightness", "color_temp", "color", "color_mode", "color_xy", "color_hs",
                                  "hue", "saturation", "color_x", "color_y", "color_temp_startup", "level_config"};
  for (auto *x : L)
    if (b == x) return true;
  return false;
}

// ein Wert eines Geraets (aus Treiber und/oder Meldung)
struct ZVal {
  std::string name, base, ep, unit;   // name = wie gemeldet ("state_l1"), base = ohne Endpunkt
  uint8_t ty = ZBD_T_OTHER, acc = ZBD_A_STATE, g = ZBD_G_NONE;
  bool drv = false;
};

// ein Punkt
struct ZPt {
  SatPointKind k = SP_NONE;
  uint8_t idx = 0;
  uint8_t agg = ZA_NONE, ty = ZBD_T_OTHER, acc = ZBD_A_STATE, cls = SC_NONE;
  bool cl = false;               // Sammelpunkt nur ueber den Zigbee-Cluster erkannt (ohne Treiberwerte)
  std::string ieee, name, ep;    // name: Wert (leer bei Sammelpunkten), ep: Endpunkt der Sammelpunkte
  std::string label, unit;
};

std::map<uint32_t, uint16_t> s_pmap;   // FNV(ieee/wert) -> Art << 8 | Nummer
bool s_pmap_loaded = false, s_pmap_dirty = false;
std::vector<ZPt> s_pts;
uint32_t s_pts_ver = 0;

void pmap_load() {
  if (s_pmap_loaded) return;
  s_pmap_loaded = true;
  Preferences p;
  if (!p.begin("zbdpts", true)) return;
  size_t n = p.isKey("map") ? p.getBytesLength("map") : 0;
  if (n && n % 6 == 0 && n <= 6 * 1024) {
    std::vector<uint8_t> b(n);
    p.getBytes("map", b.data(), n);
    for (size_t i = 0; i < n; i += 6) {
      uint32_t h = b[i] | b[i + 1] << 8 | b[i + 2] << 16 | (uint32_t)b[i + 3] << 24;
      s_pmap[h] = (uint16_t)b[i + 5] << 8 | b[i + 4];
    }
  }
  p.end();
}

uint8_t idx_for(const std::string &uid, SatPointKind k) {
  uint32_t h = 2166136261u;
  for (char c : uid) h = (h ^ (uint8_t)c) * 16777619u;
  auto it = s_pmap.find(h);
  if (it != s_pmap.end()) {
    if ((it->second >> 8) == k) return it->second & 0xFF;
    s_pmap.erase(it);   // Art gewechselt: neue Nummer
  }
  if (s_pmap.size() >= 1000) return 0;
  std::vector<bool> used(256, false);
  for (auto &e : s_pmap)
    if ((e.second >> 8) == k) used[e.second & 0xFF] = true;
  for (int i = 1; i < 255; i++)
    if (!used[i]) {
      s_pmap[h] = (uint16_t)k << 8 | i;
      s_pmap_dirty = true;
      return i;
    }
  return 0;
}

// Speichern ausserhalb der Sperre (aus rx_task)
void zbp_save_if_dirty() {
  std::vector<uint8_t> b;
  {
    Lock l;
    if (!s_pmap_dirty) return;
    s_pmap_dirty = false;
    for (auto &e : s_pmap) {
      b.push_back(e.first);
      b.push_back(e.first >> 8);
      b.push_back(e.first >> 16);
      b.push_back(e.first >> 24);
      b.push_back(e.second & 0xFF);
      b.push_back(e.second >> 8);
    }
  }
  Preferences p;
  if (!p.begin("zbdpts", false)) return;
  p.putBytes("map", b.data(), b.size());
  p.end();
}

const ZMeta *meta_of(const ZDev &d, const std::string &n) {
  for (auto &m : d.meta)
    if (m.n == n) return &m;
  return nullptr;
}
bool eq_ci(const std::string &a, const char *b) {
  size_t n = strlen(b);
  if (a.size() != n) return false;
  for (size_t i = 0; i < n; i++)
    if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false;
  return true;
}
// Wert aus der Liste, der zu einem der Woerter passt (gross/klein egal), sonst def
std::string pick(const ZMeta *m, std::initializer_list<const char *> want, const char *def) {
  if (m)
    for (const char *w : want)
      for (auto &v : m->v)
        if (eq_ci(v, w)) return v;
  return def;
}
bool js_num(const std::string &js, float &out) {
  if (js.empty() || js[0] == '"' || js == "true" || js == "false" || js == "null") return false;
  char *e;
  out = strtof(js.c_str(), &e);
  return e != js.c_str();
}
// "an" im Sinne des Punkts: true, "ON", "OPEN", "LOCK", Zahl != 0
bool js_on(const std::string &js) {
  if (js == "true") return true;
  if (js == "false" || js == "null" || js.empty()) return false;
  if (js[0] == '"') {
    std::string v = unq(js);
    return eq_ci(v, "on") || eq_ci(v, "open") || eq_ci(v, "lock") || eq_ci(v, "locked") || eq_ci(v, "opening");
  }
  float x;
  return js_num(js, x) && x != 0;
}

std::string pretty(const std::string &base) {   // "window_detection" -> "Window detection"
  std::string s = base;
  for (auto &c : s)
    if (c == '_') c = ' ';
  if (!s.empty()) s[0] = toupper((unsigned char)s[0]);
  return s;
}
std::string dev_name(const ZDev &d) {
  return !d.name.empty() ? d.name : !d.zm.empty() ? d.zm : !d.model.empty() ? d.model : d.ieee;
}

// alle Werte eines Geraets: Treiber, dazu gemeldete Werte ohne Treibereintrag
void values_of(const ZDev &d, std::vector<ZVal> &out) {
  for (auto &e : d.exps) {
    ZVal v;
    v.name = e.full();
    v.base = e.n;
    v.ep = e.ep;
    v.unit = e.u;
    v.ty = e.ty;
    v.acc = e.acc;
    v.g = e.g;
    v.drv = true;
    out.push_back(v);
  }
  for (auto &p : d.props) {
    bool known = false;
    for (auto &v : out) known |= v.name == p.first;
    if (known) continue;
    ZVal v;
    v.name = v.base = p.first;
    for (auto &x : ZNAMES) {   // "temperature_l2" -> temperature / l2
      size_t n = strlen(x.p);
      if (p.first.size() > n + 1 && p.first.compare(0, n, x.p) == 0 && p.first[n] == '_' &&
          strcmp(x.p, "battery") != 0) {   // battery_low ist ein eigener Wert
        v.base = x.p;
        v.ep = p.first.substr(n + 1);
        break;
      }
    }
    const std::string &js = p.second;
    float x;
    if (js == "true" || js == "false") v.ty = ZBD_T_BINARY;
    else if (js_num(js, x)) v.ty = ZBD_T_NUMERIC;
    else if (js.size() >= 2 && js[0] == '"') {
      std::string s = unq(js);
      v.ty = eq_ci(s, "on") || eq_ci(s, "off") ? ZBD_T_BINARY : ZBD_T_ENUM;
    } else continue;   // Objekte (Farbe …)
    out.push_back(v);
  }
}

const char *const AGG_KEY[] = {"", "cover", "climate", "lock", "fan"};
bool agg_member(uint8_t a, const std::string &b) {
  switch (a) {
    case ZA_COVER: return b == "state" || b == "position";
    case ZA_CLIMATE:
      return b == "local_temperature" || b == "current_heating_setpoint" || b == "occupied_heating_setpoint" ||
             b == "system_mode" || b == "running_state";
    case ZA_LOCK: return b == "state" || b == "lock_state";
    case ZA_FAN: return b == "fan_state" || b == "fan_mode";
  }
  return false;
}
uint8_t agg_group(uint8_t a) {
  return a == ZA_COVER ? ZBD_G_COVER : a == ZA_CLIMATE ? ZBD_G_CLIMATE : a == ZA_LOCK ? ZBD_G_LOCK : ZBD_G_FAN;
}
uint16_t agg_cluster(uint8_t a) {
  return a == ZA_COVER ? 0x0102 : a == ZA_CLIMATE ? 0x0201 : a == ZA_LOCK ? 0x0101 : 0x0202;
}

// Punkte aller Geraete neu aufbauen (unter Lock), nur wenn sich etwas geaendert hat
void build_pts() {
  if (s_pts_ver == s_pt_ver) return;
  s_pts_ver = s_pt_ver;
  pmap_load();
  s_pts.clear();
  for (auto &d : s_devs) {
    if (!d.done) continue;
    std::vector<ControlView> cv;
    controls_of(d, cv);
    bool has_cv = !cv.empty();
    std::vector<Ep> eps = parse_eps(d.eps);
    std::vector<ZVal> vals;
    values_of(d, vals);
    std::vector<bool> used(vals.size(), false);
    // Sammelpunkte: Rollo, Thermostat, Schloss, Luefter – je Endpunkt
    for (uint8_t a = ZA_COVER; a <= ZA_FAN; a++) {
      bool by_cl = false;
      for (auto &e : eps) by_cl |= e.has(agg_cluster(a));
      std::vector<std::string> epl;
      bool any = false;
      for (size_t i = 0; i < vals.size(); i++) {
        auto &v = vals[i];
        bool grp = v.drv ? v.g == agg_group(a) : by_cl;
        if (!grp || !agg_member(a, v.base)) continue;
        if (a == ZA_LOCK && v.base == "state" && v.ty != ZBD_T_BINARY && v.ty != ZBD_T_ENUM) continue;
        any = true;
        if (std::find(epl.begin(), epl.end(), v.ep) == epl.end()) epl.push_back(v.ep);
        if (v.base != "local_temperature") used[i] = true;   // Temperatur bleibt zusaetzlich eigene Kachel
      }
      if (!any && by_cl) epl.push_back("");   // nur Cluster bekannt (Standardgeraet ohne Treiber)
      for (auto &ep : epl) {
        ZPt p;
        p.k = SP_SWITCH;
        p.agg = a;
        p.cl = !any;
        p.ieee = d.ieee;
        p.ep = ep;
        static const char *const LBL[] = {"", "Rollo", "Thermostat", "Schloss", "Lüfter"};
        p.label = std::string(tr(LBL[a])) + (ep.empty() ? "" : " " + ep);
        if (a == ZA_CLIMATE) {
          p.unit = "°C";
          p.cls = SC_TEMP;
        }
        p.idx = idx_for(d.ieee + "/" + AGG_KEY[a] + ep, p.k);
        if (p.idx) s_pts.push_back(p);
      }
    }
    // einzelne Werte
    for (size_t i = 0; i < vals.size(); i++) {
      if (used[i]) continue;
      auto &v = vals[i];
      if (v.base == "linkquality" || v.ty == ZBD_T_OTHER) continue;
      if (has_cv && (v.drv ? (v.g == ZBD_G_LIGHT || v.g == ZBD_G_SWITCH) : light_base(v.base))) continue;
      if (!(v.acc & (ZBD_A_STATE | ZBD_A_SET))) continue;
      ZPt p;
      p.ieee = d.ieee;
      p.name = v.name;
      p.ty = v.ty;
      p.acc = v.acc;
      const ZName *zn = zname(v.base);
      p.label = (zn ? std::string(tr(zn->de)) : pretty(v.base)) + (v.ep.empty() ? "" : " " + v.ep);
      p.unit = !v.unit.empty() ? v.unit : zn ? zn->unit : "";
      if (v.base == "voltage" && p.unit.empty()) p.unit = "V";
      p.cls = zn ? zn->cls : SC_NONE;
      if (p.cls == SC_VOLTAGE && p.unit == "mV") p.cls = SC_NONE;   // Batteriespannung in mV: nur Zahl
      if (v.ty == ZBD_T_BINARY) p.k = (v.acc & ZBD_A_SET) ? SP_SWITCH : SP_INPUT;
      else p.k = SP_ANALOG;
      if (p.k == SP_INPUT && p.cls != SC_BINARY) p.cls = SC_ONOFF;
      p.idx = idx_for(d.ieee + "/" + v.name, p.k);
      if (p.idx) s_pts.push_back(p);
    }
  }
}

const ZPt *pt_find(SatPointKind k, uint8_t idx) {
  build_pts();
  for (auto &p : s_pts)
    if (p.k == k && p.idx == idx) return &p;
  return nullptr;
}
const std::string *pv(const ZDev &d, const std::string &n) { return prop(d, n); }
std::string with_ep(const std::string &base, const std::string &ep) { return ep.empty() ? base : base + "_" + ep; }
// Wert eines Sammelpunkts: erster vorhandener Name
const std::string *agg_prop(const ZDev &d, const ZPt &p, std::initializer_list<const char *> names, std::string *used = nullptr) {
  for (const char *n : names) {
    std::string k = with_ep(n, p.ep);
    if (const std::string *v = pv(d, k)) {
      if (used) *used = k;
      return v;
    }
  }
  return nullptr;
}
// setzbar? (Treiber: Zugriff; nur ueber Cluster erkannt: ja – das Modul kennt die Standardbefehle ab 1.1.0)
bool settable(const ZDev &d, const ZPt &p, const std::string &n) {
  for (auto &e : d.exps)
    if (e.full() == n) return e.acc & ZBD_A_SET;
  return p.cl || d.exps.empty();
}
bool exists(const ZDev &d, const std::string &n) {
  if (pv(d, n)) return true;
  for (auto &e : d.exps)
    if (e.full() == n) return true;
  return false;
}
// Name des Sollwerts eines Thermostats (Tuya: current_heating_setpoint, Standard: occupied_heating_setpoint)
std::string setpoint_name(const ZDev &d, const ZPt &p) {
  std::string a = with_ep("current_heating_setpoint", p.ep), b = with_ep("occupied_heating_setpoint", p.ep);
  if (exists(d, a)) return a;
  if (exists(d, b)) return b;
  return p.cl ? b : a;
}
std::vector<std::string> climate_modes(const ZDev &d, const ZPt &p) {
  if (const ZMeta *m = meta_of(d, with_ep("system_mode", p.ep)))
    if (!m->v.empty()) return m->v;
  if (p.cl || exists(d, with_ep("system_mode", p.ep))) return {"off", "heat", "auto"};
  return {};
}
std::string fmt1(float v, float step) {
  char b[16];
  snprintf(b, sizeof(b), "%.*f", step > 0 && step < 1 ? (step < 0.1f ? 2 : 1) : 0, v);
  std::string s = b;
#if UI_DECIMAL_COMMA
  for (auto &c : s)
    if (c == '.') c = ',';
#endif
  return s;
}

SatPoint to_point(const ZDev &d, const ZPt &z) {
  SatPoint p;
  p.kind = z.k;
  p.idx = z.idx;
  p.id = std::string(sat_kind_name(z.k)) + std::to_string(z.idx);
  p.name = dev_name(d) + " " + z.label;
  p.unit = z.unit;
  p.cls = z.cls;
  p.age_s = d.seen_ms ? (int32_t)((millis() - d.seen_ms) / 1000) : -1;
  float x;
  if (z.agg == ZA_COVER) {
    p.ctl = SPC_COVER;
    const std::string *pos = agg_prop(d, z, {"position"});
    const std::string *st = agg_prop(d, z, {"state"});
    p.ok = pos || st;
    if (pos && js_num(*pos, x)) {
      p.value = x;
      p.on = x > 0;
    } else if (st) {
      p.on = js_on(*st);
    }
    p.unit = "%";
  } else if (z.agg == ZA_CLIMATE) {
    p.ctl = SPC_CLIMATE;
    const std::string *cur = agg_prop(d, z, {"local_temperature"});
    const std::string *mode = agg_prop(d, z, {"system_mode"});
    const std::string *act = agg_prop(d, z, {"running_state"});
    const std::string *tgt = pv(d, setpoint_name(d, z));
    if (cur && js_num(*cur, x)) p.value = x;
    p.ok = cur || tgt || mode;
    p.on = mode ? !eq_ci(unq(*mode), "off") : true;
    std::string s;
    if (tgt && js_num(*tgt, x)) s = std::string(tr("Soll")) + " " + fmt1(x, 0.5f) + "\xE2\x80\xAF°C";
    if (mode) s += (s.empty() ? "" : " · ") + mqd_mode_text(unq(*mode));
    else if (act) s += (s.empty() ? "" : " · ") + mqd_mode_text(unq(*act));
    p.status = s;
  } else if (z.agg == ZA_LOCK) {
    p.ctl = SPC_LOCK;
    p.confirm_off = true;   // Entriegeln nur nach Rueckfrage
    const std::string *ls = agg_prop(d, z, {"lock_state"});
    const std::string *st = agg_prop(d, z, {"state"});
    p.ok = ls || st;
    p.on = st ? js_on(*st) : ls ? eq_ci(unq(*ls), "locked") : false;
    if (ls && !eq_ci(unq(*ls), "locked") && !eq_ci(unq(*ls), "unlocked")) p.status = unq(*ls);
  } else if (z.agg == ZA_FAN) {
    p.ctl = SPC_FAN;
    const std::string *st = agg_prop(d, z, {"fan_state"});
    const std::string *md = agg_prop(d, z, {"fan_mode"});
    p.ok = st || md;
    p.on = st ? js_on(*st) : md ? !eq_ci(unq(*md), "off") : false;
    if (md) p.status = mqd_mode_text(unq(*md));
  } else {
    const std::string *v = pv(d, z.name);
    p.ok = v != nullptr;
    if (z.k == SP_INPUT || z.k == SP_SWITCH) {
      if (v) {
        const ZMeta *m = meta_of(d, z.name);
        p.on = m && m->v.size() >= 2 ? unq(*v) == m->v[0] : js_on(*v);
      }
    } else if (z.ty == ZBD_T_NUMERIC) {
      p.ok = v && js_num(*v, x);
      if (p.ok) p.value = x;
      if (z.acc & ZBD_A_SET) p.ctl = SPC_NUMBER;
    } else {   // Auswahl, Text, Befehl
      const ZMeta *m = meta_of(d, z.name);
      if ((z.acc & ZBD_A_SET) && !(z.acc & ZBD_A_STATE) && m && m->v.size() == 1) {
        p.ctl = SPC_BUTTON;
        p.ok = true;
      } else {
        p.ctl = z.ty == ZBD_T_ENUM && (z.acc & ZBD_A_SET) ? SPC_SELECT : SPC_TEXT;
        if (v) p.status = z.ty == ZBD_T_ENUM ? mqd_mode_text(unq(*v)) : unq(*v);
        p.ok = v != nullptr || (z.acc & ZBD_A_SET);
      }
    }
  }
  if (!zbd_present()) p.status = tr("offline");
  return p;
}

// ---------------------------------------------------------------- pt_ext-Haken
std::vector<SatPoint> zbp_points() {
  std::vector<SatPoint> r;
  if (!s_started || !s_mx) return r;
  Lock l;
  build_pts();
  r.reserve(s_pts.size());
  for (auto &z : s_pts)
    if (const ZDev *d = find(z.ieee)) r.push_back(to_point(*d, z));
  return r;
}
uint32_t zbp_version() { return s_state_ver * 31 + s_pt_ver; }

bool zbp_not_found(std::string *err) {
  if (err) *err = zbd_present() ? tr("Wert nicht gefunden.") : tr("Zigbee-Modul nicht verbunden.");
  return false;
}

// Befehl als {"name": wert} ans Modul
bool zbp_send(const std::string &ieee, const std::string &name, JsonVariantConst v, std::string *err) {
  if (!zbd_present()) {
    if (err) *err = tr("Zigbee-Modul nicht verbunden.");
    return false;
  }
  JsonDocument p;
  p[name] = v;
  send_vals(ieee, p);
  return true;
}
bool zbp_send_s(const std::string &ieee, const std::string &name, const std::string &v, std::string *err) {
  JsonDocument t;
  t.set(v);
  return zbp_send(ieee, name, t.as<JsonVariantConst>(), err);
}
bool zbp_send_f(const std::string &ieee, const std::string &name, float v, std::string *err) {
  JsonDocument t;
  t.set(v);
  return zbp_send(ieee, name, t.as<JsonVariantConst>(), err);
}
bool zbp_send_b(const std::string &ieee, const std::string &name, bool v, std::string *err) {
  JsonDocument t;
  t.set(v);
  return zbp_send(ieee, name, t.as<JsonVariantConst>(), err);
}
// Ein/Aus-Wert so schicken, wie das Geraet ihn kennt ([Ein, Aus] aus der Einstellungsliste, sonst ON/OFF bzw. true/false)
bool zbp_send_onoff(const ZDev &d, const std::string &ieee, const std::string &name, bool on, std::string *err) {
  if (const ZMeta *m = meta_of(d, name))
    if (m->v.size() >= 2) {
      const std::string &v = on ? m->v[0] : m->v[1];
      if (v == "true" || v == "false") return zbp_send_b(ieee, name, v == "true", err);
      return zbp_send_s(ieee, name, v, err);
    }
  const std::string *cur = pv(d, name);
  if (cur && (*cur == "true" || *cur == "false")) return zbp_send_b(ieee, name, on, err);
  return zbp_send_s(ieee, name, on ? "ON" : "OFF", err);
}

// Daten fuer einen Befehl unter der Sperre einsammeln, Senden danach (send_vals sperrt selbst)
struct ZCmd {
  std::string ieee, name, s;
  float f = NAN;
  int kind = 0;   // 0 nichts, 1 Text, 2 Zahl, 3 Ein/Aus (b)
  bool b = false;
};
bool zbp_exec(const ZCmd &c, std::string *err) {
  if (c.kind == 1) return zbp_send_s(c.ieee, c.name, c.s, err);
  if (c.kind == 2) return zbp_send_f(c.ieee, c.name, c.f, err);
  if (c.kind == 3) {
    ZDev copy;
    {
      Lock l;
      const ZDev *d = find(c.ieee);
      if (!d) return zbp_not_found(err);
      copy.props = d->props;
      copy.meta = d->meta;
    }
    return zbp_send_onoff(copy, c.ieee, c.name, c.b, err);
  }
  if (err && err->empty()) *err = tr("Das kann dieses Gerät nicht.");
  return false;
}

bool zbp_sw(uint8_t idx, bool on, std::string *err) {
  if (!s_mx) return zbp_not_found(err);
  ZCmd c;
  {
    Lock l;
    const ZPt *z = pt_find(SP_SWITCH, idx);
    if (!z) return zbp_not_found(err);
    const ZDev *d = find(z->ieee);
    if (!d) return zbp_not_found(err);
    c.ieee = z->ieee;
    switch (z->agg) {
      case ZA_COVER: {
        std::string st = with_ep("state", z->ep);
        if (exists(*d, st) || z->cl) {
          c.kind = 1;
          c.name = st;
          c.s = on ? pick(meta_of(*d, st), {"OPEN", "open"}, "OPEN") : pick(meta_of(*d, st), {"CLOSE", "close"}, "CLOSE");
        } else {
          c.kind = 2;
          c.name = with_ep("position", z->ep);
          c.f = on ? 100 : 0;
        }
        break;
      }
      case ZA_CLIMATE: {
        std::vector<std::string> m = climate_modes(*d, *z);
        if (m.empty()) break;
        c.kind = 1;
        c.name = with_ep("system_mode", z->ep);
        if (on) {
          ZMeta tmp;
          tmp.v = m;
          c.s = pick(&tmp, {"heat", "auto", "on"}, "");
          if (c.s.empty())
            for (auto &x : m)
              if (!eq_ci(x, "off")) {
                c.s = x;
                break;
              }
        } else {
          c.s = "off";
        }
        break;
      }
      case ZA_LOCK: {
        std::string st = with_ep("state", z->ep);
        const ZMeta *m = meta_of(*d, st);
        c.kind = 1;
        c.name = st;
        c.s = on ? pick(m, {"LOCK"}, "LOCK") : pick(m, {"UNLOCK"}, "UNLOCK");
        break;
      }
      case ZA_FAN: {
        std::string st = with_ep("fan_state", z->ep), md = with_ep("fan_mode", z->ep);
        if (exists(*d, st)) {
          c.kind = 3;
          c.name = st;
          c.b = on;
        } else {
          c.kind = 1;
          c.name = md;
          c.s = on ? pick(meta_of(*d, md), {"on", "auto", "low"}, "on") : std::string("off");
        }
        break;
      }
      default:
        if (!(z->acc & ZBD_A_SET)) break;
        c.kind = 3;
        c.name = z->name;
        c.b = on;
        break;
    }
  }
  return zbp_exec(c, err);
}

bool zbp_ctl(SatPointKind k, uint8_t idx, PointCtl &out) {
  if (!s_mx) return false;
  Lock l;
  const ZPt *z = pt_find(k, idx);
  if (!z) return false;
  const ZDev *d = find(z->ieee);
  if (!d) return false;
  out = PointCtl();
  SatPoint p = to_point(*d, *z);
  out.on = p.on;
  out.unit = z->unit;
  float x;
  switch (z->agg) {
    case ZA_COVER: {
      out.ctl = SPC_COVER;
      const std::string *pos = agg_prop(*d, *z, {"position"});
      out.pos = pos && js_num(*pos, x) ? (int)lroundf(x) : -1;
      out.has_pos = settable(*d, *z, with_ep("position", z->ep)) && (exists(*d, with_ep("position", z->ep)) || z->cl);
      std::string st = with_ep("state", z->ep);
      const ZMeta *m = meta_of(*d, st);
      out.has_stop = z->cl || (m && !pick(m, {"STOP"}, "").empty());
      out.settable = true;
      return true;
    }
    case ZA_CLIMATE: {
      out.ctl = SPC_CLIMATE;
      out.unit = "°C";
      const std::string *cur = agg_prop(*d, *z, {"local_temperature"});
      if (cur && js_num(*cur, x)) out.value = x;
      std::string sp = setpoint_name(*d, *z);
      if (const std::string *t = pv(*d, sp))
        if (js_num(*t, x)) out.target = x;
      out.vmin = 5;
      out.vmax = 30;
      out.step = 0.5f;
      if (const ZMeta *m = meta_of(*d, sp)) {
        if (m->ma > m->mi) {
          out.vmin = m->mi;
          out.vmax = m->ma;
        }
        if (m->st > 0) out.step = m->st;
      }
      out.has_target = settable(*d, *z, sp);
      if (const std::string *md = agg_prop(*d, *z, {"system_mode"})) out.text = unq(*md);
      if (const std::string *a = agg_prop(*d, *z, {"running_state"})) out.action = unq(*a);
      out.opts = climate_modes(*d, *z);
      out.has_mode = !out.opts.empty() && settable(*d, *z, with_ep("system_mode", z->ep));
      out.has_power = out.has_mode;
      out.settable = true;
      return true;
    }
    case ZA_FAN: {
      out.ctl = SPC_FAN;
      std::string md = with_ep("fan_mode", z->ep);
      if (const std::string *v = pv(*d, md)) out.text = unq(*v);
      if (const ZMeta *m = meta_of(*d, md)) out.opts = m->v;
      if (out.opts.empty() && z->cl) out.opts = {"off", "low", "medium", "high", "on", "auto"};
      out.has_mode = !out.opts.empty() && settable(*d, *z, md);
      out.has_power = true;
      out.settable = true;
      return true;
    }
    case ZA_LOCK:
      out.ctl = SPC_LOCK;
      out.text = p.status;
      out.has_power = true;
      out.settable = true;
      return true;
    default:
      break;
  }
  const ZMeta *m = meta_of(*d, z->name);
  const std::string *v = pv(*d, z->name);
  bool set = z->acc & ZBD_A_SET;
  if (z->k == SP_ANALOG && z->ty == ZBD_T_NUMERIC) {
    out.ctl = SPC_NUMBER;
    out.settable = set;
    if (v && js_num(*v, x)) out.value = x;
    out.vmin = 0;
    out.vmax = 100;
    out.step = 1;
    if (m) {
      if (m->ma > m->mi) {
        out.vmin = m->mi;
        out.vmax = m->ma;
      }
      if (m->st > 0) out.step = m->st;
    }
    return true;
  }
  if (z->k == SP_ANALOG) {
    out.ctl = p.ctl;
    out.settable = set;
    if (v) out.text = unq(*v);
    if (m) out.opts = m->v;
    out.vmin = 0;
    out.vmax = 255;
    return out.ctl != SPC_NONE;
  }
  return false;
}

bool zbp_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  if (!s_mx) return zbp_not_found(err);
  uint8_t agg;
  ZCmd c;
  {
    Lock l;
    const ZPt *z = pt_find(k, idx);
    if (!z) return zbp_not_found(err);
    const ZDev *d = find(z->ieee);
    if (!d) return zbp_not_found(err);
    agg = z->agg;
    c.ieee = z->ieee;
    float x = strtof(value.c_str(), nullptr);
    switch (what) {
      case 'o':
      case 'c':
        break;   // wie Schalter (unten)
      case 's': {
        if (agg != ZA_COVER) return false;
        std::string st = with_ep("state", z->ep);
        c.kind = 1;
        c.name = st;
        c.s = pick(meta_of(*d, st), {"STOP"}, "STOP");
        break;
      }
      case 'p':
        if (agg != ZA_COVER) break;
        c.kind = 2;
        c.name = with_ep("position", z->ep);
        c.f = std::max(0.f, std::min(100.f, roundf(x)));
        break;
      case 't': {
        if (agg != ZA_CLIMATE) break;
        c.kind = 2;
        c.name = setpoint_name(*d, *z);
        float lo = 5, hi = 30, st = 0.5f;
        if (const ZMeta *m = meta_of(*d, c.name)) {
          if (m->ma > m->mi) {
            lo = m->mi;
            hi = m->ma;
          }
          if (m->st > 0) st = m->st;
        }
        c.f = std::max(lo, std::min(hi, roundf(x / st) * st));
        break;
      }
      case 'm': {
        std::string n = agg == ZA_CLIMATE ? with_ep("system_mode", z->ep) : agg == ZA_FAN ? with_ep("fan_mode", z->ep) : "";
        if (n.empty()) break;
        c.kind = 1;
        c.name = n;
        c.s = value;
        break;
      }
      case 'v':
        if (agg != ZA_NONE || !(z->acc & ZBD_A_SET)) break;
        c.name = z->name;
        if (z->ty == ZBD_T_NUMERIC) {
          float lo = 0, hi = 100, st = 1;
          if (const ZMeta *m = meta_of(*d, z->name)) {
            if (m->ma > m->mi) {
              lo = m->mi;
              hi = m->ma;
            }
            if (m->st > 0) st = m->st;
          }
          c.kind = 2;
          c.f = std::max(lo, std::min(hi, lo + roundf((x - lo) / st) * st));
        } else {
          const ZMeta *m = meta_of(*d, z->name);
          if (z->ty == ZBD_T_ENUM && m && !m->v.empty() && std::find(m->v.begin(), m->v.end(), value) == m->v.end())
            return false;
          c.kind = 1;
          c.s = value.substr(0, 255);
        }
        break;
      case 'k': {
        if (agg != ZA_NONE) break;
        const ZMeta *m = meta_of(*d, z->name);
        c.kind = 1;
        c.name = z->name;
        c.s = m && !m->v.empty() ? m->v[0] : "";
        break;
      }
      default:
        return false;
    }
  }
  if (what == 'o' || what == 'c') return zbp_sw(idx, what == 'o', err);
  return zbp_exec(c, err);
}

const PtExt ZB_EXT = {"Zigbee", "Zigbee-Modul", zbp_points, zbp_version, zbp_sw, nullptr, zbp_ctl, zbp_cmd};

}  // namespace

static void zbp_register() {
  static bool done = false;
  if (done) return;
  done = true;
  pt_ext_add(&ZB_EXT);
}

// Hauptwert je Geraet ohne Lampen-/Schalterkachel (fuer neue Kacheln nach dem Anlernen): Sammelpunkt, sonst der
// wichtigste Messwert. Erst, wenn der Treiber geholt ist (sonst waere die Wahl zufaellig).
void zbd_main_points(std::vector<std::string> &keys) {
  if (!s_started || !s_mx) return;
  Lock l;
  build_pts();
  static const char *const PRIO[] = {"temperature", "contact", "occupancy", "presence", "water_leak", "smoke", "gas",
                                     "carbon_monoxide", "co2", "humidity", "illuminance", "illuminance_lux", "pressure",
                                     "action"};
  for (auto &d : s_devs) {
    if (!d.done || !(d.drv_ok || d.drv_try >= 3)) continue;
    std::vector<ControlView> cv;
    controls_of(d, cv);
    if (!cv.empty()) continue;
    const ZPt *best = nullptr;
    int best_r = 1000;
    for (auto &z : s_pts) {
      if (z.ieee != d.ieee) continue;
      int r = 999;
      if (z.agg != ZA_NONE) r = z.agg == ZA_CLIMATE ? 0 : 1;
      else
        for (int i = 0; i < (int)(sizeof(PRIO) / sizeof(PRIO[0])); i++)
          if (z.name == PRIO[i]) r = 10 + i;
      if (r < best_r) {
        best_r = r;
        best = &z;
      }
    }
    if (best && best_r < 999)
      keys.push_back(std::string(SATIO_KEY_PREFIX) + ZB_EXT.sat + "/" + sat_kind_name(best->k) + std::to_string(best->idx));
  }
}
uint32_t zbd_points_version() { return s_pt_ver; }
