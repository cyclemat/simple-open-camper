// Alarmanlage des Panels – Beschreibung siehe alarm.h
#include "alarm.h"
#if WITH_ALARM
#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>
#include <math.h>
#include <mutex>
#include <time.h>
#include <vector>
#include "audio.h"
#include "gps.h"
#include "i18n/i18n.h"
#include "notify.h"
#include "panelsat.h"
#include "pincode.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "ui/theme.h"
#include "ui/ui_internal.h"

namespace {

enum DetType : uint8_t { DT_DOOR = 0, DT_WINDOW, DT_MOTION, DT_VIB, DT_GAS, DT_GPS, DT_OTHER, DT_N };
const char *const TNAME[DT_N] = {"door", "window", "motion", "vib", "gas", "gps", "other"};
enum : uint8_t { MB_AWAY = 1, MB_NIGHT = 2 };
enum Mode : uint8_t { M_OFF = 0, M_AWAY = 1, M_NIGHT = 2 };
enum Phase : uint8_t { P_IDLE = 0, P_EXIT, P_ARMED, P_ENTRY, P_ALARM };

constexpr size_t MAX_DET = 24, MAX_OUT = 6;
constexpr uint32_t BOOT_GRACE_MS = 30000;   // nach dem Start nur Zustaende lernen (Werte kommen erst nach und nach)
constexpr uint8_t MAX_TRIG = 3;             // Sirene hoechstens 3x je Scharfschaltung (danach nur noch Meldung)

struct Det {
  std::string key, name;
  uint8_t t = DT_OTHER;
  uint8_t m = MB_AWAY | MB_NIGHT;
  bool d = false;     // verzoegert (Betreten-Zeit)
  int8_t trig = -1;   // -1 automatisch, 1 bei an, 0 bei aus
};
struct Cfg {
  bool on = false;
  std::vector<Det> det;
  std::vector<std::string> sir_out, sir_in, light;
  uint16_t dur = 180, exit_s = 30, entry_s = 30;
  bool push = true;
};
struct DetSt {
  bool ok = false, act = false, prev = false;
};

std::mutex s_mx;
struct Lock {   // sperrt s_mx fuer die Dauer des Blocks
  Lock() { s_mx.lock(); }
  ~Lock() { s_mx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
Cfg s_cfg;
std::vector<DetSt> s_ds;
PinCode s_pin;
Mode s_mode = M_OFF;
Phase s_ph = P_IDLE;
uint32_t s_ph_ms = 0, s_boot_ms = 0, s_ver = 1;
uint8_t s_trig_n = 0;
std::string s_cause, s_warn;
bool s_mem = false;          // Alarmspeicher: es hat ausgeloest (bis zum Ausschalten)
time_t s_mem_t = 0;
bool s_gas = false, s_gas_mute = false;
std::string s_gas_cause;
uint32_t s_gas_clear_ms = 0;
uint32_t s_test_until = 0;
uint8_t s_test = 0;          // 1 aussen, 2 innen, 3 Licht
bool s_prompt = false;       // Betreten: Ziffernblock schon gezeigt
bool s_gps_arm = false, s_gps_disarm = false;   // GPS ausserhalb der Sperre schalten
std::vector<std::pair<std::string, bool>> s_outs;   // von uns geschaltete Ausgaenge (Schluessel, an)

uint8_t mode_bit(Mode m) { return m == M_AWAY ? MB_AWAY : m == M_NIGHT ? MB_NIGHT : 0; }
bool counts(const Det &d, Mode m) { return d.t != DT_GAS && (d.m & mode_bit(m)); }
uint32_t left_s(uint32_t now, uint16_t total) {
  uint32_t el = (now - s_ph_ms) / 1000;
  return el >= total ? 0 : total - el;
}

// ---------------------------------------------------------------- Einstellungen
void cfg_to_json(const Cfg &c, JsonObject o) {
  o["on"] = c.on;
  JsonArray a = o["det"].to<JsonArray>();
  for (auto &d : c.det) {
    JsonObject x = a.add<JsonObject>();
    x["key"] = d.key;
    x["n"] = d.name;
    x["t"] = TNAME[d.t < DT_N ? d.t : DT_OTHER];
    x["m"] = d.m;
    x["d"] = d.d;
    x["trig"] = d.trig;
  }
  auto list = [&](const char *k, const std::vector<std::string> &v) {
    JsonArray l = o[k].to<JsonArray>();
    for (auto &s : v) l.add(s);
  };
  list("sir_out", c.sir_out);
  list("sir_in", c.sir_in);
  list("light", c.light);
  o["dur"] = c.dur;
  o["exit"] = c.exit_s;
  o["entry"] = c.entry_s;
  o["push"] = c.push;
}
std::string cfg_from_json(JsonObjectConst o, Cfg &c) {
  if (o["on"].is<bool>()) c.on = o["on"];
  if (o["det"].is<JsonArrayConst>()) {
    c.det.clear();
    for (JsonObjectConst x : o["det"].as<JsonArrayConst>()) {
      if (c.det.size() >= MAX_DET) return tr("Zu viele Melder (höchstens 24)");
      Det d;
      d.key = x["key"] | "";
      if (!panelsat_is_point_key(d.key) || d.key.size() > 96) continue;
      if (d.key.rfind(std::string(SATIO_KEY_PREFIX) + ALARM_SAT_ID + "/", 0) == 0) continue;   // nicht sich selbst
      d.name = x["n"] | "";
      if (d.name.size() > 40) d.name.resize(40);
      std::string t = x["t"] | "other";
      d.t = DT_OTHER;
      for (uint8_t i = 0; i < DT_N; i++)
        if (t == TNAME[i]) d.t = i;
      d.m = (uint8_t)((x["m"] | (MB_AWAY | MB_NIGHT)) & (MB_AWAY | MB_NIGHT));
      d.d = x["d"] | false;
      int tr_ = x["trig"] | -1;
      d.trig = (int8_t)(tr_ < -1 || tr_ > 1 ? -1 : tr_);
      c.det.push_back(d);
    }
  }
  auto list = [&](const char *k, std::vector<std::string> &v) {
    if (!o[k].is<JsonArrayConst>()) return;
    v.clear();
    for (JsonVariantConst s : o[k].as<JsonArrayConst>())
      if (s.is<const char *>() && v.size() < MAX_OUT && strlen(s.as<const char *>()) <= 96) v.push_back(s.as<const char *>());
  };
  list("sir_out", c.sir_out);
  list("sir_in", c.sir_in);
  list("light", c.light);
  if (o["dur"].is<int>()) c.dur = (uint16_t)constrain((int)o["dur"], 10, 900);
  if (o["exit"].is<int>()) c.exit_s = (uint16_t)constrain((int)o["exit"], 0, 300);
  if (o["entry"].is<int>()) c.entry_s = (uint16_t)constrain((int)o["entry"], 0, 300);
  if (o["push"].is<bool>()) c.push = o["push"];
  return "";
}

void load() {
  Preferences p;
  if (!p.begin("alarm", true)) return;
  String js = p.getString("cfg", "");
  s_mode = (Mode)p.getUChar("md", M_OFF);
  s_pin.load(p);
  p.end();
  if (s_mode > M_NIGHT) s_mode = M_OFF;
  if (js.length()) {
    JsonDocument d;
    if (!deserializeJson(d, js.c_str())) cfg_from_json(d.as<JsonObjectConst>(), s_cfg);
  }
  if (!s_cfg.on) s_mode = M_OFF;
}
bool save_cfg() {
  JsonDocument d;
  cfg_to_json(s_cfg, d.to<JsonObject>());
  std::string js;
  serializeJson(d, js);
  if (js.size() > 3900) return false;
  Preferences p;
  if (!p.begin("alarm", false)) return false;
  bool ok = p.putString("cfg", js.c_str()) == js.size();
  p.end();
  return ok;
}
void save_mode() {
  Preferences p;
  if (!p.begin("alarm", false)) return;
  p.putUChar("md", s_mode);
  p.end();
}

// ---------------------------------------------------------------- Melder lesen (Punkte sind threadsicher)
void read_det(const Det &d, DetSt &st) {
  if (d.t == DT_GPS && d.key == std::string(SATIO_KEY_PREFIX) + GPS_SAT_ID + "/input3") {
    GpsInfo g = gps_info();
    st.ok = g.running;
    st.act = g.alarm;
    return;
  }
  SatPoint p;
  if (!panelsat_point_get(d.key, p)) {
    st.ok = st.act = false;
    return;
  }
  st.ok = p.ok;
  bool on = p.on;
  if (d.trig < 0) st.act = p.cls == SC_BINARY ? !on : on;   // Kontakt: an = zu -> loest bei "offen" aus
  else st.act = d.trig ? on : !on;
  if (!st.ok) st.act = false;
}

bool has_gps(Mode m) {
  for (auto &d : s_cfg.det)
    if (d.t == DT_GPS && (d.m & mode_bit(m))) return true;
  return false;
}
bool has_gas() {
  for (auto &d : s_cfg.det)
    if (d.t == DT_GAS) return true;
  return false;
}

std::string push_text(const std::string &head) {
  std::string t = head;
  GpsInfo g = gps_info();
  if (g.fix && !isnan(g.lat)) {
    char b[120];
    snprintf(b, sizeof(b), " – https://www.openstreetmap.org/?mlat=%.5f&mlon=%.5f", g.lat, g.lon);
    t += b;
  }
  return t;
}
void push(const std::string &text, int prio) {
#if WITH_NOTIFY
  if (!s_cfg.push) return;
  std::string err;
  notify_send(tr("Alarmanlage"), push_text(text), prio, &err);
#else
  (void)text;
  (void)prio;
#endif
}

// ---------------------------------------------------------------- Zustaende (unter s_mx)
void start_armed(uint32_t now) {
  s_ph = P_ARMED;
  s_ph_ms = now;
  for (auto &st : s_ds) st.prev = false;   // was jetzt noch offen/aktiv ist, loest gleich aus
  s_ver++;
}
void start_alarm(uint32_t now, const std::string &cause, bool &tone, std::string &toast, std::string &msg) {
  if (s_trig_n >= MAX_TRIG) {   // Sirene schon 3x: nur noch Meldung, bleibt scharf
    s_ph = P_ARMED;
    s_ph_ms = now;
    s_cause = cause;
    s_mem_t = time(nullptr);
    if (msg.empty()) msg = std::string(tr("ALARM: ")) + cause;
    s_ver++;
    return;
  }
  s_ph = P_ALARM;
  s_ph_ms = now;
  s_cause = cause;
  s_mem = true;
  s_mem_t = time(nullptr);
  s_trig_n++;
  tone = true;
  toast = std::string(tr("ALARM: ")) + cause;
  msg = toast;
  s_ver++;
  log_w("Alarmanlage: ausgeloest (%s)", cause.c_str());
}

std::string set_mode(Mode m) {
  uint32_t now = millis();
  bool gps_on = false, gps_off = false;
  {
    Lock l;
    if (m != M_OFF && !s_cfg.on) return tr("Die Alarmanlage ist ausgeschaltet (Einstellungen > Alarmanlage)");
    if (m == M_OFF) {
      if (s_mode == M_OFF) return "";
      gps_off = has_gps(s_mode);
      s_mode = M_OFF;
      s_ph = P_IDLE;
      s_mem = false;
      s_cause.clear();
      s_warn.clear();
      s_trig_n = 0;
      s_prompt = false;
      s_ver++;
      save_mode();
      log_i("Alarmanlage: aus");
    } else {
      // nicht verzoegerte Melder muessen ruhig sein (Fenster zu); verzoegerte nur ohne Verlassen-Zeit
      std::string open;
      for (size_t i = 0; i < s_cfg.det.size() && i < s_ds.size(); i++) {
        const Det &d = s_cfg.det[i];
        if (!counts(d, m) || d.t == DT_GPS) continue;
        if (d.d && s_cfg.exit_s > 0) continue;
        if (s_ds[i].ok && s_ds[i].act) open += (open.empty() ? "" : ", ") + (d.name.empty() ? d.key : d.name);
      }
      if (!open.empty()) return std::string(tr("Nicht scharf – offen bzw. aktiv: ")) + open;
      if (s_mode != M_OFF) gps_off = has_gps(s_mode) && !has_gps(m);
      gps_on = has_gps(m);
      s_mode = m;
      s_mem = false;
      s_cause.clear();
      s_warn.clear();
      s_trig_n = 0;
      s_prompt = false;
      if (s_cfg.exit_s > 0) {
        s_ph = P_EXIT;
        s_ph_ms = now;
        s_ver++;
      } else {
        start_armed(now);
      }
      save_mode();
      log_i("Alarmanlage: scharf (%s)", m == M_AWAY ? "abwesend" : "nacht");
    }
  }
  if (gps_on) {
    std::string e = gps_arm(true);
    if (!e.empty()) {
      Lock l;
      s_warn = std::string(tr("Wegfahr-Alarm: ")) + e;
      s_ver++;
    }
  } else if (gps_off) {
    gps_arm(false);
  }
  return "";
}

bool disarm_pin(const std::string &pin, std::string *err) {
  {
    Lock l;
    if (!s_pin.check(pin, err)) {
      log_w("Alarmanlage: falscher Code am Panel");
      return false;
    }
  }
  std::string e = set_mode(M_OFF);
  if (!e.empty() && err) *err = e;
  return e.empty();
}

std::string state_text(uint32_t now) {
  std::string t;
  const char *mn = s_mode == M_NIGHT ? tr("Nacht") : tr("Abwesend");
  switch (s_ph) {
    case P_IDLE: t = tr("Aus"); break;
    case P_EXIT: t = std::string(tr("Scharf in ")) + std::to_string(left_s(now, s_cfg.exit_s)) + " s (" + mn + ")"; break;
    case P_ARMED: t = std::string(tr("Scharf")) + " (" + mn + ")"; break;
    case P_ENTRY: t = std::string(tr("Betreten – ausschalten in ")) + std::to_string(left_s(now, s_cfg.entry_s)) + " s"; break;
    case P_ALARM: t = std::string(tr("ALARM: ")) + s_cause; break;
  }
  if (s_ph == P_ARMED && s_mem) {
    char b[8] = "";
    struct tm tmv;
    if (s_mem_t > 1600000000 && localtime_r(&s_mem_t, &tmv)) strftime(b, sizeof(b), "%H:%M", &tmv);
    t += std::string(" – ") + tr("Alarm") + (b[0] ? std::string(" ") + b : "") + ": " + s_cause;
  }
  if (s_gas) t = std::string(tr("GASALARM: ")) + s_gas_cause + (s_gas_mute ? std::string(" (") + tr("leise") + ")" : "") + " · " + t;
  if (!s_warn.empty() && s_ph != P_IDLE) t += " · " + s_warn;
  return t;
}

// ---------------------------------------------------------------- Punkte "Alarmanlage"
std::vector<SatPoint> al_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_cfg.on) return r;
  uint32_t now = millis();
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, bool on) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = SC_ONOFF;
    p.ok = true;
    p.on = on;
    p.value = on ? 1 : 0;
    p.age_s = 0;
    r.push_back(p);
  };
  add(SP_SWITCH, 1, tr("Alarm Abwesend"), s_mode == M_AWAY);
  r.back().pin_off = s_mode == M_AWAY && s_pin.has;
  add(SP_SWITCH, 2, tr("Alarm Nacht"), s_mode == M_NIGHT);
  r.back().pin_off = s_mode == M_NIGHT && s_pin.has;
  add(SP_INPUT, 1, tr("Alarm"), s_ph == P_ALARM || s_ph == P_ENTRY || s_gas);
  r.back().status = state_text(now);
  if (has_gas()) add(SP_SWITCH, 3, tr("Gasalarm"), s_gas && !s_gas_mute);
  return r;
}
uint32_t al_version() {
  Lock l;
  // Countdown im Zustandstext: jede Sekunde neu
  return s_ver * 31 + ((s_ph == P_EXIT || s_ph == P_ENTRY) ? millis() / 1000 : 0);
}
bool al_switch(uint8_t idx, bool on, std::string *err) {
  std::string e;
  if (idx == 1 || idx == 2) {
    Mode m = idx == 1 ? M_AWAY : M_NIGHT;
    if (on) e = set_mode(m);
    else {
      bool cur;
      {
        Lock l;
        cur = s_mode == m;
      }
      if (cur) e = set_mode(M_OFF);
    }
  } else if (idx == 3) {
    Lock l;
    if (on) e = tr("Der Gasalarm schaltet sich nur über die Gasmelder ein");
    else if (s_gas) {
      s_gas_mute = true;
      s_ver++;
    }
  } else {
    return false;
  }
  if (!e.empty() && err) *err = e;
  return e.empty();
}
bool al_pin(uint8_t idx, const std::string &pin, std::string *err) { return (idx == 1 || idx == 2) && disarm_pin(pin, err); }
const PtExt AL_EXT = {ALARM_SAT_ID, "Alarmanlage", al_points, al_version, al_switch, nullptr, nullptr, nullptr, nullptr, al_pin};

// ---------------------------------------------------------------- Ausgaenge (nur im UI-Task)
void outputs(bool burg, bool gas, uint8_t test) {
  std::vector<std::pair<std::string, bool>> want;
  auto put = [&](const std::vector<std::string> &v, bool on) {
    for (auto &k : v) {
      auto it = std::find_if(want.begin(), want.end(), [&](const std::pair<std::string, bool> &x) { return x.first == k; });
      if (it == want.end()) want.push_back({k, on});
      else it->second = it->second || on;
    }
  };
  put(s_cfg.sir_out, burg || test == 1);
  put(s_cfg.sir_in, burg || gas || test == 2);
  put(s_cfg.light, burg || test == 3);   // Gas: kein Licht schalten (Funken)
  for (auto &w : want) {
    auto it = std::find_if(s_outs.begin(), s_outs.end(), [&](const std::pair<std::string, bool> &x) { return x.first == w.first; });
    bool was = it != s_outs.end() && it->second;
    if (w.second == was) continue;
    if (!w.second && it == s_outs.end()) continue;   // nie von uns eingeschaltet: nicht anfassen
    std::string err;
    if (!ui_tile_switch(w.first, w.second, &err)) log_w("Alarmanlage: %s nicht schaltbar (%s)", w.first.c_str(), err.c_str());
    if (it == s_outs.end()) s_outs.push_back({w.first, w.second});
    else it->second = w.second;
  }
  // aus der Liste genommene Ausgaenge, die noch an sind, ausschalten
  for (auto it = s_outs.begin(); it != s_outs.end();) {
    bool listed = std::find_if(want.begin(), want.end(), [&](const std::pair<std::string, bool> &x) { return x.first == it->first; }) != want.end();
    if (!listed) {
      if (it->second) ui_tile_switch(it->first, false, nullptr);
      it = s_outs.erase(it);
    } else {
      ++it;
    }
  }
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void alarm_begin() {
  load();
  s_ds.assign(s_cfg.det.size(), DetSt());
  s_boot_ms = millis();
  if (s_mode != M_OFF) {
    s_ph = P_ARMED;   // nach Stromausfall scharf bleiben (ohne Verlassen-Zeit)
    s_ph_ms = millis();
    log_i("Alarmanlage: nach dem Start wieder scharf (%s)", s_mode == M_AWAY ? "abwesend" : "nacht");
  }
  pt_ext_add(&AL_EXT);
}

void alarm_loop() {
  static uint32_t tick = 0, tone_ms = 0;
  uint32_t now = millis();
  if (now - tick < 500) return;
  tick = now;
  bool tone = false, beep = false, prompt = false;
  std::string toast, msg, gas_msg;
  bool burg, gas;
  uint8_t test;
  // Melder AUSSERHALB der Sperre lesen: die Punkteliste fragt evtl. auch die Punkte der Alarmanlage ab
  std::vector<Det> dets;
  {
    Lock l;
    if (!s_cfg.on && s_outs.empty()) return;
    if (s_cfg.on) dets = s_cfg.det;
  }
  std::vector<DetSt> rd(dets.size());
  for (size_t i = 0; i < dets.size(); i++) read_det(dets[i], rd[i]);
  {
    Lock l;
    bool same = s_cfg.on && dets.size() == s_cfg.det.size();
    for (size_t i = 0; same && i < dets.size(); i++) same = dets[i].key == s_cfg.det[i].key;
    if (!same) {   // Einstellungen gerade geaendert: diesmal nur neu lernen
      dets.clear();
      rd.clear();
    }
    if (s_ds.size() != s_cfg.det.size()) s_ds.assign(s_cfg.det.size(), DetSt());
    bool learn = now - s_boot_ms < BOOT_GRACE_MS;
    std::string gas_active;
    for (size_t i = 0; i < dets.size(); i++) {
      const Det &d = s_cfg.det[i];
      DetSt &st = s_ds[i];
      st.ok = rd[i].ok;
      st.act = rd[i].act;
      bool rise = st.act && !st.prev;
      st.prev = st.act;
      if (learn || !s_cfg.on) continue;
      const std::string nm = d.name.empty() ? d.key : d.name;
      if (d.t == DT_GAS) {   // 24 h
        if (st.act) gas_active = nm;
        if (rise && (!s_gas || s_gas_mute)) {
          bool was = s_gas;
          s_gas = true;
          s_gas_mute = false;
          s_gas_cause = nm;
          s_ver++;
          if (!was) {
            tone = true;
            toast = std::string(tr("GASALARM: ")) + nm;
            gas_msg = toast;
            log_w("Alarmanlage: Gasalarm (%s)", nm.c_str());
          }
        }
        continue;
      }
      if (!rise || !counts(d, s_mode)) continue;
      if (s_ph == P_ARMED) {
        if (d.d && s_cfg.entry_s > 0) {
          s_ph = P_ENTRY;
          s_ph_ms = now;
          s_cause = nm;
          s_prompt = false;
          s_ver++;
        } else {
          start_alarm(now, nm, tone, toast, msg);
        }
      } else if (s_ph == P_ENTRY && !d.d) {
        start_alarm(now, nm, tone, toast, msg);
      }
    }
    // Gasalarm endet 60 s nachdem kein Gasmelder mehr aktiv ist
    if (s_gas) {
      if (!gas_active.empty()) s_gas_clear_ms = 0;
      else if (!s_gas_clear_ms) s_gas_clear_ms = now;
      else if (now - s_gas_clear_ms > 60000) {
        s_gas = false;
        s_gas_mute = false;
        s_gas_clear_ms = 0;
        s_ver++;
      }
    }
    switch (s_ph) {
      case P_EXIT:
        if (left_s(now, s_cfg.exit_s) == 0) start_armed(now);
        else beep = true;
        break;
      case P_ENTRY:
        if (!s_prompt) {
          s_prompt = true;
          prompt = true;
        }
        if (left_s(now, s_cfg.entry_s) == 0) start_alarm(now, s_cause, tone, toast, msg);
        else beep = true;
        break;
      case P_ALARM:
        if (now - s_ph_ms >= (uint32_t)s_cfg.dur * 1000) {   // Sirenenzeit vorbei: wieder scharf, Alarmspeicher bleibt
          s_ph = P_ARMED;
          s_ph_ms = now;
          s_ver++;
        }
        break;
      default:
        break;
    }
    if (s_test && (int32_t)(now - s_test_until) >= 0) s_test = 0;
    burg = s_ph == P_ALARM;
    gas = s_gas && !s_gas_mute;
    test = s_test;
  }
  outputs(burg, gas, test);
  if (!toast.empty()) ui_toast(toast.c_str());
  if (!msg.empty()) push(msg, 5);
  if (!gas_msg.empty()) push(gas_msg, 5);
  // Ton: Alarm alle 4 s, Verlassen/Betreten kurzer Piep alle 2 s
  if (tone) {
    audio_tone(AUDIO_TONE_ALARM);
    tone_ms = now;
  } else if ((burg || gas) && now - tone_ms >= 4000) {
    audio_tone(AUDIO_TONE_ALARM);
    tone_ms = now;
  } else if (beep && now - tone_ms >= 2000) {
    audio_tone(AUDIO_TONE_BEEP);
    tone_ms = now;
  }
  if (prompt) {   // Betreten: Ziffernblock bzw. Rueckfrage gleich zeigen
    bool has_pin;
    {
      Lock l;
      has_pin = s_pin.has;
    }
    if (has_pin)
      ui_pin_open(tr("Alarmanlage"), tr("Code eingeben, um auszuschalten."), [](const std::string &pin) {
        std::string e;
        if (!disarm_pin(pin, &e)) ui_toast(e.c_str());
      });
    else
      ui_confirm(tr("Alarmanlage"), tr("Alarmanlage ausschalten?"), tr("Ausschalten"), true, []() { set_mode(M_OFF); });
  }
}

void alarm_json(JsonObject out) {
  Lock l;
  cfg_to_json(s_cfg, out["cfg"].to<JsonObject>());
  out["has_pin"] = s_pin.has;
  uint32_t now = millis();
  JsonObject st = out["st"].to<JsonObject>();
  st["mode"] = s_mode == M_AWAY ? "away" : s_mode == M_NIGHT ? "night" : "off";
  static const char *const PH[] = {"idle", "exit", "armed", "entry", "alarm"};
  st["phase"] = PH[s_ph];
  if (s_ph == P_EXIT) st["left"] = left_s(now, s_cfg.exit_s);
  if (s_ph == P_ENTRY) st["left"] = left_s(now, s_cfg.entry_s);
  st["text"] = state_text(now);
  st["mem"] = s_mem;
  if (!s_cause.empty()) st["cause"] = s_cause;
  st["gas"] = s_gas;
  st["gas_mute"] = s_gas_mute;
  if (!s_warn.empty()) st["warn"] = s_warn;
  JsonArray ds = st["det"].to<JsonArray>();
  for (auto &d : s_ds) {
    JsonObject x = ds.add<JsonObject>();
    x["ok"] = d.ok;
    x["act"] = d.act;
  }
}

std::string alarm_post(JsonObjectConst in) {
  if (in["cfg"].is<JsonObjectConst>()) {
    bool off = false;
    Cfg c;
    {
      Lock l;
      c = s_cfg;
    }
    std::string e = cfg_from_json(in["cfg"].as<JsonObjectConst>(), c);
    if (!e.empty()) return e;
    std::vector<DetSt> ds(c.det.size());
    for (size_t i = 0; i < c.det.size(); i++) {   // Zustand gleich lesen (kein Ausloesen durch "neu")
      read_det(c.det[i], ds[i]);
      ds[i].prev = ds[i].act;
    }
    {
      Lock l;
      off = !c.on && s_mode != M_OFF;
      s_cfg = c;
      if (!save_cfg()) return tr("Speichern fehlgeschlagen");
      s_ds = ds;
      s_ver++;
    }
    if (off) set_mode(M_OFF);
  }
  if (in["pin"].is<const char *>()) {
    Lock l;
    std::string e = s_pin.store("alarm", in["pin"].as<std::string>());
    if (!e.empty()) return e;
    s_ver++;
  }
  if (in["mode"].is<const char *>()) {
    std::string m = in["mode"].as<std::string>();
    std::string e = set_mode(m == "away" ? M_AWAY : m == "night" ? M_NIGHT : M_OFF);
    if (!e.empty()) return e;
  }
  if (in["mute"].is<bool>() && in["mute"].as<bool>()) {
    Lock l;
    if (s_gas) {
      s_gas_mute = true;
      s_ver++;
    }
  }
  if (in["test"].is<const char *>()) {
    Lock l;
    if (s_ph != P_IDLE) return tr("Zum Testen erst die Alarmanlage ausschalten");
    std::string t = in["test"].as<std::string>();
    s_test = t == "out" ? 1 : t == "in" ? 2 : t == "light" ? 3 : 0;
    s_test_until = millis() + 3000;
  }
  return "";
}

AlarmView alarm_view() {
  AlarmView v;
  Lock l;
  uint32_t now = millis();
  v.on = s_cfg.on;
  v.has_pin = s_pin.has;
  v.has_gas = has_gas();
  v.mode = s_mode;
  v.phase = s_ph;
  if (s_ph == P_EXIT) v.left = left_s(now, s_cfg.exit_s);
  if (s_ph == P_ENTRY) v.left = left_s(now, s_cfg.entry_s);
  v.mem = s_mem;
  if (s_mem) {
    char b[8] = "";
    struct tm tmv;
    if (s_mem_t > 1600000000 && localtime_r(&s_mem_t, &tmv)) strftime(b, sizeof(b), "%H:%M", &tmv);
    v.mem_time = b;
  }
  v.cause = s_cause;
  v.warn = s_warn;
  v.gas = s_gas;
  v.gas_mute = s_gas_mute;
  v.gas_cause = s_gas_cause;
  v.det.reserve(s_cfg.det.size());
  for (size_t i = 0; i < s_cfg.det.size(); i++) {
    const Det &d = s_cfg.det[i];
    AlarmDetView x;
    x.name = d.name.empty() ? d.key : d.name;
    x.t = d.t;
    x.away = d.m & MB_AWAY;
    x.night = d.m & MB_NIGHT;
    x.delayed = d.d;
    if (i < s_ds.size()) {
      x.ok = s_ds[i].ok;
      x.act = s_ds[i].act;
    }
    v.det.push_back(x);
  }
  return v;
}
std::string alarm_set_mode(uint8_t mode) { return set_mode(mode == 1 ? M_AWAY : mode == 2 ? M_NIGHT : M_OFF); }
bool alarm_disarm_pin(const std::string &pin, std::string *err) { return disarm_pin(pin, err); }
void alarm_mute_gas() {
  Lock l;
  if (s_gas && !s_gas_mute) {
    s_gas_mute = true;
    s_ver++;
  }
}

void alarm_debug() {
  Lock l;
  log_printf("Alarmanlage: %s, %u Melder, Code %s\n", s_cfg.on ? "an" : "aus", (unsigned)s_cfg.det.size(),
             s_pin.has ? "eingerichtet" : "keiner");
  log_printf("  Zustand: %s\n", state_text(millis()).c_str());
  for (size_t i = 0; i < s_cfg.det.size() && i < s_ds.size(); i++) {
    const Det &d = s_cfg.det[i];
    log_printf("  %-6s m%u%s %s %s: %s\n", TNAME[d.t < DT_N ? d.t : DT_OTHER], d.m, d.d ? " verz." : "", d.key.c_str(),
               d.name.c_str(), !s_ds[i].ok ? "nicht erreichbar" : s_ds[i].act ? "AKTIV" : "ruhig");
  }
  log_printf("  Ausgaenge: aussen %u, innen %u, Licht %u, Dauer %u s, Verlassen %u s, Betreten %u s\n",
             (unsigned)s_cfg.sir_out.size(), (unsigned)s_cfg.sir_in.size(), (unsigned)s_cfg.light.size(), s_cfg.dur,
             s_cfg.exit_s, s_cfg.entry_s);
}
#endif
