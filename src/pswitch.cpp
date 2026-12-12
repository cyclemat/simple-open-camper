// Schalter am Kabel direkt am Panel – siehe pswitch.h. Schaltlogik wie sat_io.cpp (Satellit): Dimmer quadratisch,
// Farblicht-Mischung, Zustand nach dem Start; Schieberegister zur Laufzeit einstellbar statt per Build-Schalter.
#include "pswitch.h"
#if WITH_PSWITCH
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "panel_pins.h"
#include "pt_ext.h"
#include "sat_proto.h"

#define PSW_N 16             // Schalter
#define PSW_SR_MAX 32        // Relais an Schieberegistern (4 x 74HC595)
#define PSW_SR_BASE 64       // "Pin"-Nummern der Relais: 64 = Relais 1 …

namespace {
struct SwCfg {
  std::string name;
  int8_t pin = -1;
  bool low = false;     // aktiv Low (viele Relaismodule)
  uint8_t boot = 0;     // nach dem Start: 0 aus, 1 an, 2 wie zuletzt
  uint8_t lt = 0;       // 0 Schalter, 1 Dimmer, 2 Warm/Kaltweiss, 3 RGB, 4 RGBW (SatLightType)
  int8_t p2 = -1, p3 = -1, p4 = -1;   // weitere Farbkanaele: warmweiss/gruen, blau, weiss
};
struct SrCfg {
  bool on = false;
  uint8_t bits = 8;     // 8, 16, 24, 32
  int8_t data = -1, clk = -1, latch = -1, oe = -1;   // OE optional (aktiv Low)
};
struct Cfg {
  SwCfg sw[PSW_N];
  SrCfg sr;
};
struct LightState {
  uint16_t hue = 30;
  uint8_t sat = 0;
  uint16_t ct = (SAT_CT_MIN + SAT_CT_MAX) / 2;
};

Cfg s_cfg;
bool s_on[PSW_N];
uint8_t s_bri[PSW_N];
LightState s_col[PSW_N];
uint32_t s_srbits = 0;
bool s_sr_ready = false;
std::vector<int8_t> s_pwm_pins;   // per analogWrite belegt (zum Freigeben)
volatile uint32_t s_ver = 1;
bool s_dirty = false;
uint32_t s_dirty_ms = 0;
SemaphoreHandle_t s_mtx = nullptr;

struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};

int light_pins(const SwCfg &c) { return c.lt == SAT_LT_CCT ? 2 : c.lt == SAT_LT_RGB ? 3 : c.lt == SAT_LT_RGBW ? 4 : 1; }
int8_t light_pin(const SwCfg &c, int ch) { return ch == 0 ? c.pin : ch == 1 ? c.p2 : ch == 2 ? c.p3 : c.p4; }
bool is_sr(const Cfg &c, int pin) { return c.sr.on && pin >= PSW_SR_BASE && pin < PSW_SR_BASE + c.sr.bits; }
bool pwm_of(const SwCfg &c) { return c.lt >= SAT_LT_DIM; }

// ---------------------------------------------------------------- Schieberegister
void sr_push() {
  const SrCfg &r = s_cfg.sr;
  if (!s_sr_ready) return;
  digitalWrite(r.latch, LOW);
  for (int b = r.bits - 1; b >= 0; b--) {   // hoechstes Bit zuerst: Bit 0 landet am ersten Register, Q0
    digitalWrite(r.data, (s_srbits >> b) & 1);
    digitalWrite(r.clk, HIGH);
    digitalWrite(r.clk, LOW);
  }
  digitalWrite(r.latch, HIGH);
}
void sr_begin() {
  const SrCfg &r = s_cfg.sr;
  s_sr_ready = r.on && r.data >= 0 && r.clk >= 0 && r.latch >= 0;
  if (!s_sr_ready) return;
  if (r.oe >= 0) {
    pinMode(r.oe, OUTPUT);
    digitalWrite(r.oe, HIGH);   // Ausgaenge erst frei, wenn alles auf aus steht (kein Relais-Klacken)
  }
  pinMode(r.data, OUTPUT);
  pinMode(r.clk, OUTPUT);
  pinMode(r.latch, OUTPUT);
  digitalWrite(r.clk, LOW);
  s_srbits = 0;
  sr_push();
  if (r.oe >= 0) digitalWrite(r.oe, LOW);
}

// ---------------------------------------------------------------- Ausgaenge
void out_level(int pin, bool level) {
  if (is_sr(s_cfg, pin)) {
    uint32_t m = 1UL << (pin - PSW_SR_BASE);
    s_srbits = level ? (s_srbits | m) : (s_srbits & ~m);
    sr_push();
    return;
  }
  digitalWrite(pin, level ? HIGH : LOW);
}
void pwm_write(int pin, int duty) {
  if (std::find(s_pwm_pins.begin(), s_pwm_pins.end(), (int8_t)pin) == s_pwm_pins.end()) s_pwm_pins.push_back((int8_t)pin);
  analogWrite(pin, duty);
}

// Farblicht: Anteile je Kanal 0..1 (der hellste Kanal = 1) – wie sat_io.cpp
void light_mix(const SwCfg &c, const LightState &s, float ch[4]) {
  ch[0] = ch[1] = ch[2] = ch[3] = 0;
  if (c.lt == SAT_LT_CCT) {
    float t = constrain(((float)s.ct - SAT_CT_MIN) / (SAT_CT_MAX - SAT_CT_MIN), 0.0f, 1.0f);   // 0 kalt, 1 warm
    float m = fmaxf(t, 1 - t);
    ch[0] = (1 - t) / m;
    ch[1] = t / m;
    return;
  }
  float h = (s.hue % 360) / 60.0f, sv = s.sat / 100.0f;
  float f = h - floorf(h), p = 1 - sv, q = 1 - sv * f, u = 1 - sv * (1 - f);
  float r, g, b;
  switch ((int)h) {
    case 0: r = 1; g = u; b = p; break;
    case 1: r = q; g = 1; b = p; break;
    case 2: r = p; g = 1; b = u; break;
    case 3: r = p; g = q; b = 1; break;
    case 4: r = u; g = p; b = 1; break;
    default: r = 1; g = p; b = q; break;
  }
  if (c.lt == SAT_LT_RGBW) {
    float w = fminf(r, fminf(g, b));
    r -= w; g -= w; b -= w;
    float m = fmaxf(w, fmaxf(r, fmaxf(g, b)));
    if (m > 0) { r /= m; g /= m; b /= m; w /= m; }
    ch[3] = w;
  }
  ch[0] = r; ch[1] = g; ch[2] = b;
}

void sw_out(int i) {
  const SwCfg &c = s_cfg.sw[i];
  if (c.pin < 0) return;
  int b = s_bri[i] ? s_bri[i] : 100;
  if (c.lt >= SAT_LT_CCT) {
    float lvl = s_on[i] ? b * b / 10000.0f : 0;   // Helligkeit quadratisch (das Auge sieht unten feiner)
    float ch[4];
    light_mix(c, s_col[i], ch);
    for (int k = 0; k < light_pins(c); k++) {
      int8_t pin = light_pin(c, k);
      if (pin < 0) continue;
      float x = ch[k] * lvl;
      int duty = x > 0 ? std::max(1, (int)lroundf(x * 255)) : 0;
      pwm_write(pin, c.low ? 255 - duty : duty);
    }
    return;
  }
  if (c.lt == SAT_LT_DIM && !is_sr(s_cfg, c.pin)) {
    int duty = s_on[i] ? std::max(1, b * b * 255 / 10000) : 0;
    pwm_write(c.pin, c.low ? 255 - duty : duty);
    return;
  }
  out_level(c.pin, s_on[i] != c.low);
}

// alte Pins freigeben (Eingang, PWM abmelden), dann die neuen setzen
void release_all() {
  for (int8_t p : s_pwm_pins) ledcDetach(p);
  s_pwm_pins.clear();
  for (auto &c : s_cfg.sw)
    for (int k = 0; k < light_pins(c); k++) {
      int8_t p = light_pin(c, k);
      if (p >= 0 && p < PSW_SR_BASE) pinMode(p, INPUT);
    }
  if (s_sr_ready) {
    s_srbits = 0;
    sr_push();
    for (int8_t p : {s_cfg.sr.data, s_cfg.sr.clk, s_cfg.sr.latch, s_cfg.sr.oe})
      if (p >= 0) pinMode(p, INPUT);
    s_sr_ready = false;
  }
}
void apply_all() {
  sr_begin();
  for (int i = 0; i < PSW_N; i++) {
    const SwCfg &c = s_cfg.sw[i];
    if (c.pin < 0) continue;
    for (int k = 0; k < light_pins(c); k++) {
      int8_t p = light_pin(c, k);
      if (p >= 0 && p < PSW_SR_BASE) pinMode(p, OUTPUT);
    }
    sw_out(i);
  }
  s_ver++;
}

// ---------------------------------------------------------------- Einstellungen
int8_t pin_of(JsonVariantConst v) {
  int p = v | -1;
  return p < 0 || p >= PSW_SR_BASE + PSW_SR_MAX ? -1 : (int8_t)p;
}
void to_json(const Cfg &c, JsonObject o) {
  JsonArray a = o["switches"].to<JsonArray>();
  for (auto &s : c.sw) {
    JsonObject x = a.add<JsonObject>();
    x["name"] = s.name;
    x["pin"] = s.pin;
    x["low"] = s.low;
    x["boot"] = s.boot;
    x["lt"] = s.lt;
    x["p2"] = s.p2;
    x["p3"] = s.p3;
    x["p4"] = s.p4;
  }
  JsonObject r = o["sr"].to<JsonObject>();
  r["on"] = c.sr.on;
  r["bits"] = c.sr.bits;
  r["data"] = c.sr.data;
  r["clk"] = c.sr.clk;
  r["latch"] = c.sr.latch;
  r["oe"] = c.sr.oe;
}
void from_json(JsonObjectConst o, Cfg &c) {
  JsonArrayConst a = o["switches"];
  for (int i = 0; i < PSW_N && i < (int)a.size(); i++) {
    JsonObjectConst x = a[i];
    SwCfg &s = c.sw[i];
    s.name = std::string((const char *)(x["name"] | "")).substr(0, 32);
    s.pin = pin_of(x["pin"]);
    s.low = x["low"] | false;
    s.boot = (uint8_t)constrain((int)(x["boot"] | 0), 0, 2);
    s.lt = (uint8_t)constrain((int)(x["lt"] | 0), 0, (int)SAT_LT_RGBW);
    s.p2 = s.lt >= SAT_LT_CCT ? pin_of(x["p2"]) : -1;
    s.p3 = s.lt >= SAT_LT_RGB ? pin_of(x["p3"]) : -1;
    s.p4 = s.lt >= SAT_LT_RGBW ? pin_of(x["p4"]) : -1;
  }
  JsonObjectConst r = o["sr"];
  c.sr.on = r["on"] | false;
  int bits = r["bits"] | 8;
  c.sr.bits = (uint8_t)(bits <= 8 ? 8 : bits <= 16 ? 16 : bits <= 24 ? 24 : 32);
  c.sr.data = pin_of(r["data"]);
  c.sr.clk = pin_of(r["clk"]);
  c.sr.latch = pin_of(r["latch"]);
  c.sr.oe = pin_of(r["oe"]);
}

// Jeder Pin nur einmal, frei am Board und bei keinem anderen Modul
std::string validate(const Cfg &c) {
  std::string used[PSW_SR_BASE + PSW_SR_MAX];
  std::string err;
  auto use = [&](int pin, const std::string &what, bool pwm) {
    if (pin < 0 || !err.empty()) return;
    if (pin >= PSW_SR_BASE) {
      if (!is_sr(c, pin)) err = what + ": Relais " + std::to_string(pin - PSW_SR_BASE + 1) + " gibt es nicht (Relaisplatine aus oder zu klein)";
      else if (pwm) err = what + ": Dimmer und Farblichter brauchen echte GPIOs (PWM), keine Relais der Platine";
    } else {
      err = panel_pin_check(pin, "Schalter", what.c_str(), true, false);
    }
    if (!err.empty()) return;
    if (!used[pin].empty()) err = (pin >= PSW_SR_BASE ? "Relais " + std::to_string(pin - PSW_SR_BASE + 1) : "GPIO " + std::to_string(pin)) +
                                  " ist doppelt belegt: " + used[pin] + " und " + what;
    else used[pin] = what;
  };
  if (c.sr.on) {
    if (c.sr.data < 0 || c.sr.clk < 0 || c.sr.latch < 0) return "Relaisplatine: bitte die Pins DATA, CLK und LATCH wählen";
    use(c.sr.data, "Relaisplatine DATA", false);
    use(c.sr.clk, "Relaisplatine CLK", false);
    use(c.sr.latch, "Relaisplatine LATCH", false);
    use(c.sr.oe, "Relaisplatine OE", false);
  }
  static const char *const CH[5][4] = {{}, {}, {"kaltweiß", "warmweiß"}, {"rot", "grün", "blau"}, {"rot", "grün", "blau", "weiß"}};
  int pwm_n = 0;
  for (int i = 0; i < PSW_N && err.empty(); i++) {
    const SwCfg &s = c.sw[i];
    if (s.pin < 0) continue;
    std::string n = "Schalter " + std::to_string(i + 1);
    if (s.lt < SAT_LT_CCT) {
      use(s.pin, n, s.lt == SAT_LT_DIM);
      if (s.lt == SAT_LT_DIM) pwm_n++;
      continue;
    }
    for (int k = 0; k < light_pins(s); k++) {
      int8_t p = light_pin(s, k);
      std::string w = "Licht " + std::to_string(i + 1) + " " + CH[s.lt][k];
      if (p < 0 && err.empty()) err = w + ": bitte einen GPIO wählen";
      use(p, w, true);
      pwm_n++;
    }
  }
  // LEDC-Kanaele: an Boards mit Display nutzt das Hintergrundlicht einen
  const int pwm_max = SOC_LEDC_CHANNEL_NUM - (UI_HEADLESS ? 0 : 1);
  if (err.empty() && pwm_n > pwm_max)
    err = "Zu viele Dimmer-/Lichtkanäle: " + std::to_string(pwm_n) + ", frei sind " + std::to_string(pwm_max) + " PWM-Kanäle";
  return err;
}

void save_cfg() {
  JsonDocument d;
  to_json(s_cfg, d.to<JsonObject>());
  std::string s;
  serializeJson(d, s);
  Preferences p;
  p.begin("pswitch", false);
  p.putBytes("cfg", s.data(), s.size());
  p.end();
}
void save_states() {
  uint32_t bits = 0;
  for (int i = 0; i < PSW_N; i++)
    if (s_on[i]) bits |= 1UL << i;
  Preferences p;
  p.begin("pswitch", false);
  if (p.getULong("on", 0) != bits) p.putULong("on", bits);
  uint8_t ob[PSW_N] = {};
  p.getBytes("bri", ob, sizeof(ob));
  if (memcmp(ob, s_bri, sizeof(ob))) p.putBytes("bri", s_bri, sizeof(s_bri));
  LightState oc[PSW_N];
  if (p.getBytes("col", oc, sizeof(oc)) != sizeof(oc) || memcmp(oc, s_col, sizeof(oc))) p.putBytes("col", s_col, sizeof(s_col));
  p.end();
}
void changed() {   // nach jeder Schaltung: Version hoch, Zustand in 5 s speichern (nur "wie zuletzt" braucht ihn)
  s_ver++;
  s_dirty = true;
  s_dirty_ms = millis();
}

// ---------------------------------------------------------------- Schalten
bool do_switch(int i, int val, int bri) {   // val 0 aus, 1 an, 2 umschalten; bri 1..100 oder -1
  Lock l;
  if (i < 0 || i >= PSW_N || s_cfg.sw[i].pin < 0) return false;
  bool on = val == 2 ? !s_on[i] : val == 1;
  if (bri >= 0) {
    on = bri > 0;
    if (on && pwm_of(s_cfg.sw[i])) s_bri[i] = (uint8_t)std::min(100, bri);
  }
  s_on[i] = on;
  sw_out(i);
  changed();
  log_i("Schalter am Kabel %d (%s): %s", i + 1, s_cfg.sw[i].name.c_str(), on ? "an" : "aus");
  return true;
}

// ---------------------------------------------------------------- Wertequelle (pt_ext.h)
std::vector<SatPoint> ext_points() {
  std::vector<SatPoint> r;
  Lock l;
  for (int i = 0; i < PSW_N; i++) {
    const SwCfg &c = s_cfg.sw[i];
    if (c.pin < 0) continue;
    SatPoint p;
    p.kind = SP_SWITCH;
    p.idx = (uint8_t)(i + 1);
    p.id = "switch" + std::to_string(i + 1);
    p.name = c.name.empty() ? "Schalter " + std::to_string(i + 1) : c.name;
    p.cls = SC_BINARY;
    p.ok = true;
    p.on = s_on[i];
    p.value = s_on[i] ? 1 : 0;
    if (pwm_of(c)) p.bri = (int8_t)(s_bri[i] ? s_bri[i] : 100);
    if (c.lt >= SAT_LT_CCT) {
      p.lt = c.lt;
      if (c.lt == SAT_LT_CCT) p.ct = (int16_t)s_col[i].ct;
      else {
        p.hue = (int16_t)s_col[i].hue;
        p.hsat = (int8_t)s_col[i].sat;
      }
    }
    p.age_s = 0;
    r.push_back(p);
  }
  return r;
}
uint32_t ext_version() { return s_ver; }
bool ext_sw(uint8_t idx, bool on, std::string *err) {
  if (do_switch(idx - 1, on ? 1 : 0, -1)) return true;
  if (err) *err = "Schalter nicht gefunden.";
  return false;
}
bool ext_dim(uint8_t idx, int pct, std::string *err) {
  {
    Lock l;
    if (idx < 1 || idx > PSW_N || !pwm_of(s_cfg.sw[idx - 1])) {
      if (err) *err = "Dieser Schalter ist nicht dimmbar.";
      return false;
    }
  }
  return do_switch(idx - 1, 1, std::max(0, std::min(100, pct)));
}
bool ext_light(uint8_t idx, int hue, int sat, int ct, std::string *err) {
  Lock l;
  int i = idx - 1;
  if (i < 0 || i >= PSW_N || s_cfg.sw[i].pin < 0 || s_cfg.sw[i].lt < SAT_LT_CCT) {
    if (err) *err = "Dieses Licht kann das nicht.";
    return false;
  }
  LightState &s = s_col[i];
  if (s_cfg.sw[i].lt == SAT_LT_CCT) {
    if (ct > 0) s.ct = (uint16_t)constrain(ct, SAT_CT_MIN, SAT_CT_MAX);
  } else {
    if (hue >= 0) s.hue = (uint16_t)(hue % 360);
    if (sat >= 0) s.sat = (uint8_t)std::min(100, sat);
  }
  s_on[i] = true;   // Farbe waehlen schaltet ein
  sw_out(i);
  changed();
  return true;
}
const PtExt PSW_EXT = [] {
  PtExt e = {PSW_SAT_ID, "Schalter am Kabel", ext_points, ext_version, ext_sw, ext_dim};
  e.light = ext_light;
  return e;
}();
}  // namespace

void pswitch_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  for (auto &b : s_bri) b = 100;
  Preferences p;
  std::string js;
  uint32_t bits = 0;
  if (p.begin("pswitch", true)) {
    if (size_t n = p.isKey("cfg") ? p.getBytesLength("cfg") : 0) {
      js.resize(n);
      p.getBytes("cfg", &js[0], n);
    }
    bits = p.getULong("on", 0);
    p.getBytes("bri", s_bri, sizeof(s_bri));
    LightState col[PSW_N];
    if (p.getBytes("col", col, sizeof(col)) == sizeof(col)) memcpy(s_col, col, sizeof(col));
    p.end();
  }
  for (auto &b : s_bri)
    if (b < 1 || b > 100) b = 100;
  for (auto &c : s_col) {
    c.hue %= 360;
    if (c.sat > 100) c.sat = 100;
    if (c.ct < SAT_CT_MIN || c.ct > SAT_CT_MAX) c.ct = (SAT_CT_MIN + SAT_CT_MAX) / 2;
  }
  if (!js.empty()) {
    JsonDocument d;
    if (!deserializeJson(d, js)) {
      Cfg c;
      from_json(d.as<JsonObjectConst>(), c);
      // Belegung pruefen erst nach dem Start der anderen Module ist nicht moeglich – hier nur auf das Board:
      // spaeter eingeschaltete Module pruefen selbst gegen die Schalter (panel_pin_owner)
      s_cfg = c;
    }
  }
  for (int i = 0; i < PSW_N; i++) {
    uint8_t b = s_cfg.sw[i].boot;
    s_on[i] = b == 1 || (b == 2 && (bits & (1UL << i)));
  }
  {
    Lock l;
    apply_all();
  }
  pt_ext_add(&PSW_EXT);
  int n = 0;
  for (auto &c : s_cfg.sw) n += c.pin >= 0;
  if (n) log_i("Schalter am Kabel: %d eingerichtet", n);
}

void pswitch_loop() {
  if (!s_dirty || millis() - s_dirty_ms < 5000) return;
  s_dirty = false;
  Lock l;
  save_states();
}

void pswitch_json(JsonObject o) {
  Lock l;
  to_json(s_cfg, o);
  JsonArray st = o["state"].to<JsonArray>();
  for (int i = 0; i < PSW_N; i++) {
    JsonObject x = st.add<JsonObject>();
    x["on"] = s_on[i];
    x["bri"] = s_bri[i];
  }
  panel_pins_json(o["pins"].to<JsonArray>());
  o["board"] = panel_pins_board();
  o["pwm_max"] = SOC_LEDC_CHANNEL_NUM - (UI_HEADLESS ? 0 : 1);
}

std::string pswitch_set(JsonObjectConst o) {
  Cfg c;
  from_json(o, c);
  std::string err = validate(c);
  if (!err.empty()) return err;
  Lock l;
  release_all();
  // Schalter, die neu oder anders belegt sind, starten nach ihrer Einstellung fuer den Start
  for (int i = 0; i < PSW_N; i++)
    if (c.sw[i].pin != s_cfg.sw[i].pin || c.sw[i].lt != s_cfg.sw[i].lt) s_on[i] = c.sw[i].boot == 1;
  s_cfg = c;
  save_cfg();
  apply_all();
  changed();
  return "";
}

std::string pswitch_action(JsonObjectConst o) {
  int idx = o["idx"] | 0;
  bool ok = o["bri"].is<int>() ? do_switch(idx - 1, 1, (int)o["bri"]) : do_switch(idx - 1, (o["on"] | false) ? 1 : 0, -1);
  return ok ? "" : "Schalter nicht eingerichtet";
}

void pswitch_for_pins(const std::function<void(int, const std::string &)> &f) {
  if (!s_mtx) return;
  Lock l;
  if (s_cfg.sr.on) {
    for (int8_t p : {s_cfg.sr.data, s_cfg.sr.clk, s_cfg.sr.latch, s_cfg.sr.oe})
      if (p >= 0) f(p, "Relaisplatine (74HC595)");
  }
  for (int i = 0; i < PSW_N; i++) {
    const SwCfg &c = s_cfg.sw[i];
    for (int k = 0; k < light_pins(c) && c.pin >= 0; k++) {
      int8_t p = light_pin(c, k);
      if (p >= 0 && p < PSW_SR_BASE) f(p, "Schalter am Kabel " + std::to_string(i + 1) + (c.name.empty() ? "" : " (" + c.name + ")"));
    }
  }
}
#endif
