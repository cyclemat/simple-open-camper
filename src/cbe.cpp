// E-Block CBE DS-300 direkt am P4-Panel – siehe cbe.h
// Schaltung und Belegung von Stecker 17: danderik88/cbe-ds300-esphome-panel (MIT, Copyright (c) danderik88).
// Eigene Umsetzung (kein ESPHome): PCF8574 als Ausgangsbyte, ADS1115 im Einzelmessbetrieb, ±4,096 V, 128 Messungen/s.
#include "app_config.h"
#include "cbe.h"
#if WITH_CBE
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <vector>
#include <algorithm>
#include "board.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

CbeCfg s_cfg;
CbeState s_st;
uint32_t s_ver = 1;
uint8_t s_out = 0xFF;          // zuletzt geschriebenes Ausgangsbyte (PCF8574 startet mit 0xFF)
float s_hist[CBE_CH][3];       // letzte drei Rohwerte je Eingang (Median gegen Ausreisser)
uint8_t s_hn[CBE_CH];
int s_cur = -1;                // laufende Messung (Eingang), -1 = keine
uint32_t s_step_ms = 0, s_pcf_ms = 0;

const uint32_t STEP_MS = 250;  // ein Eingang je Schritt: 8 Eingaenge in 2 s

bool i2c_w(uint8_t a, const uint8_t *d, size_t n) { return board_i2c_write(a, d, n); }

uint8_t ads_addr(int ch) { return ch < 4 ? s_cfg.ads1 : s_cfg.ads2; }

bool ads_start(int ch) {
  uint8_t a = ads_addr(ch);
  if (!a) return false;
  // OS=1 | MUX=1xx (AINx gegen GND) | PGA=001 (±4,096 V) | MODE=1 (einzeln) | DR=100 (128/s) | Komparator aus
  uint16_t c = 0x8000 | ((uint16_t)(4 + (ch & 3)) << 12) | (1u << 9) | (1u << 8) | (4u << 5) | 3;
  uint8_t d[3] = {0x01, (uint8_t)(c >> 8), (uint8_t)(c & 0xFF)};
  return i2c_w(a, d, 3);
}

bool ads_read(int ch, float &v) {
  uint8_t a = ads_addr(ch), b[2];
  if (!a || !board_i2c_read(a, 0x00, b, 2)) return false;
  int16_t raw = (int16_t)((b[0] << 8) | b[1]);
  v = raw * 4.096f / 32768.0f;
  return true;
}

// Ausgangsbyte aus den Sollzustaenden: Relais Low-aktiv (Bit 0 = Relais zieht an).
// NC-Verdrahtung: an = Relais in Ruhe = Bit 1. NO-Verdrahtung: an = Relais zieht an = Bit 0.
// Kuehlschrank immer NO (an = Relais zieht an), unabhaengig von nc.
uint8_t out_byte() {
  uint8_t o = 0xFF;
  auto put = [&](uint8_t bit, bool on, bool nc) {
    if (bit > 7) return;
    bool high = nc ? on : !on;
    if (!high) o &= ~(1u << bit);
  };
  put(s_cfg.bit_main, s_st.main_on, s_cfg.nc);
  put(s_cfg.bit_pump, s_st.pump_on, s_cfg.nc);
  put(s_cfg.bit_fridge, s_st.fridge_on, false);
  return o;
}

bool pcf_write() {
  if (!s_cfg.pcf) return false;
  uint8_t o = out_byte();
  bool ok = i2c_w(s_cfg.pcf, &o, 1);
  if (ok) s_out = o;
  if (ok != s_st.pcf_ok) s_ver++;
  s_st.pcf_ok = ok;
  return ok;
}

float median3(const float *h, int n) {
  if (n <= 1) return h[0];
  if (n == 2) return (h[0] + h[1]) / 2;
  float a = h[0], b = h[1], c = h[2];
  return std::max(std::min(a, b), std::min(std::max(a, b), c));
}

float convert(const CbeChannel &c, float v) {
  if (isnan(v)) return NAN;
  switch (c.mode) {
    case CBE_CH_NTC: {
      float vr = s_cfg.vref;
      if (v < 0.03f || v > vr - 0.03f) return NAN;   // Fuehler kurzgeschlossen oder offen
      float r = c.rser * v / (vr - v);
      float t = 1.0f / (1.0f / 298.15f + logf(r / c.r25) / c.beta) - 273.15f + c.off;
      return (t > -40 && t < 90) ? t : NAN;
    }
    case CBE_CH_FRESH:
    case CBE_CH_GREY: return v < s_cfg.wet ? 1.0f : 0.0f;
    case CBE_CH_VOLT: return v * c.fac + c.off;
    case CBE_CH_INPUT: return (v * c.fac + c.off) > 6.0f ? 1.0f : 0.0f;   // 12-V-Signal (D+, Landstrom)
  }
  return NAN;
}

int next_ch(int from) {
  for (int i = 1; i <= CBE_CH; i++) {
    int ch = (from + i + CBE_CH) % CBE_CH;
    if (s_cfg.ch[ch].mode != CBE_CH_OFF && ads_addr(ch)) return ch;
  }
  return -1;
}

void reset_values() {
  for (int i = 0; i < CBE_CH; i++) {
    s_st.v[i] = NAN;
    s_st.val[i] = NAN;
    s_hn[i] = 0;
  }
  s_cur = -1;
}

// ---------------------------------------------------------------- Punkte
void add_tank(std::vector<SatPoint> &r, uint8_t mode, uint8_t idx, const char *name) {
  struct P { uint8_t lvl; float val; };
  std::vector<P> ps;
  for (int i = 0; i < CBE_CH; i++)
    if (s_cfg.ch[i].mode == mode) ps.push_back({s_cfg.ch[i].lvl, s_st.val[i]});
  if (ps.empty()) return;
  std::sort(ps.begin(), ps.end(), [](const P &a, const P &b) { return a.lvl < b.lvl; });
  SatPoint p;
  p.kind = SP_TANK;
  p.idx = idx;
  p.id = sat_point_id(SP_TANK, idx);
  p.name = tr(name);
  p.cls = SC_LEVEL;
  p.unit = "%";
  p.probes_n = (uint8_t)std::min<size_t>(ps.size(), 8);
  bool ok = true, dry_below = false;
  float lvl = 0;
  for (size_t i = 0; i < ps.size() && i < 8; i++) {
    if (isnan(ps[i].val)) { ok = false; continue; }
    if (ps[i].val > 0.5f) {
      p.probes |= 1u << i;
      lvl = ps[i].lvl;
      if (dry_below) p.odd = true;
    } else {
      dry_below = true;
    }
  }
  p.ok = ok;
  p.value = ok ? lvl : NAN;
  p.age_s = 0;
  r.push_back(p);
}

std::vector<SatPoint> cbe_points() {
  Lock l;
  std::vector<SatPoint> r;
  if (!s_cfg.on) return r;
  auto sw = [&](uint8_t idx, const char *name, bool on, bool confirm) {
    SatPoint p;
    p.kind = SP_SWITCH;
    p.idx = idx;
    p.id = sat_point_id(SP_SWITCH, idx);
    p.name = tr(name);
    p.cls = SC_BINARY;
    p.ok = s_st.pcf_ok;
    p.on = on;
    p.confirm_off = confirm;
    p.age_s = 0;
    if (!s_st.pcf_ok) p.status = tr("Relaisbaustein antwortet nicht");
    r.push_back(p);
  };
  if (s_cfg.pcf && s_cfg.bit_main < 8) sw(1, "12-V-Verbraucher", s_st.main_on, s_cfg.confirm);
  if (s_cfg.pcf && s_cfg.bit_pump < 8) sw(2, "Wasserpumpe", s_st.pump_on, false);
  if (s_cfg.pcf && s_cfg.bit_fridge < 8) sw(3, "Kühlschrank", s_st.fridge_on, false);
  add_tank(r, CBE_CH_FRESH, 1, "Frischwasser");
  add_tank(r, CBE_CH_GREY, 2, "Grauwasser");
  for (int i = 0; i < CBE_CH; i++) {
    const CbeChannel &c = s_cfg.ch[i];
    if (c.mode == CBE_CH_OFF || c.mode == CBE_CH_FRESH || c.mode == CBE_CH_GREY) continue;
    SatPoint p;
    p.idx = (uint8_t)(i + 1);
    char def[32];
    p.value = s_st.val[i];
    p.ok = !isnan(p.value);
    p.age_s = 0;
    if (c.mode == CBE_CH_NTC) {
      p.kind = SP_TEMP;
      p.cls = SC_TEMP;
      p.unit = "°C";
      snprintf(def, sizeof(def), tr("Temperatur %d"), i + 1);
      if (!p.ok && !isnan(s_st.v[i])) p.status = tr("Fühler offen oder kurzgeschlossen");
    } else if (c.mode == CBE_CH_VOLT) {
      p.kind = SP_ANALOG;
      p.cls = SC_VOLTAGE;
      p.unit = "V";
      snprintf(def, sizeof(def), tr("Spannung %d"), i + 1);
    } else {
      p.kind = SP_INPUT;
      p.cls = SC_ONOFF;
      p.on = p.ok && p.value > 0.5f;
      snprintf(def, sizeof(def), tr("Eingang %d"), i + 1);
    }
    p.id = sat_point_id(p.kind, p.idx);
    p.name = c.name.empty() ? std::string(def) : c.name;
    r.push_back(p);
  }
  return r;
}

uint32_t cbe_version() { return s_ver; }

bool cbe_sw(uint8_t idx, bool on, std::string *err) {
  if (idx < 1 || idx > 3) return false;
  return cbe_set(idx - 1, on, err);
}

const PtExt CBE_EXT = {CBE_SAT_ID, "CBE DS-300 (I2C)", cbe_points, cbe_version, cbe_sw};

// ---------------------------------------------------------------- Einstellungen
void load() {
  Preferences p;
  if (!p.begin("cbe", true)) return;
  CbeCfg &c = s_cfg;
  c.on = p.getBool("on", false);
  c.pcf = p.getUChar("pcf", 0x20);
  c.ads1 = p.getUChar("ads1", 0x48);
  c.ads2 = p.getUChar("ads2", 0);
  c.bit_main = p.getUChar("bm", 0);
  c.bit_pump = p.getUChar("bp", 1);
  c.bit_fridge = p.getUChar("bf", 255);
  s_st.fridge_on = p.getBool("fo", false);
  c.nc = p.getBool("nc", true);
  c.confirm = p.getBool("cf", true);
  c.wet = p.getFloat("wet", 1.6f);
  c.vref = p.getFloat("vref", 3.3f);
  bool any = p.isKey("m0");
  for (int i = 0; i < CBE_CH; i++) {
    char k[4] = {'m', (char)('0' + i), 0};
    CbeChannel &h = c.ch[i];
    k[0] = 'm'; h.mode = p.getUChar(k, h.mode);
    k[0] = 'n'; h.name = p.getString(k, "").c_str();
    k[0] = 'l'; h.lvl = p.getUChar(k, 100);
    k[0] = 'b'; h.beta = p.getFloat(k, 3950);
    k[0] = 'r'; h.r25 = p.getFloat(k, 9200);
    k[0] = 's'; h.rser = p.getFloat(k, 10000);
    k[0] = 'f'; h.fac = p.getFloat(k, 1);
    k[0] = 'o'; h.off = p.getFloat(k, 0);
  }
  p.end();
  if (!any) {   // Vorgabe wie danderik88: A0 Innen, A1 Aussen (CBE-Fuehler), A2 Grauwasser voll
    c.ch[0].mode = CBE_CH_NTC;
    c.ch[1].mode = CBE_CH_NTC;
    c.ch[2].mode = CBE_CH_GREY;
  }
}

void save(const CbeCfg &c) {
  Preferences p;
  if (!p.begin("cbe", false)) return;
  p.putBool("on", c.on);
  p.putUChar("pcf", c.pcf);
  p.putUChar("ads1", c.ads1);
  p.putUChar("ads2", c.ads2);
  p.putUChar("bm", c.bit_main);
  p.putUChar("bp", c.bit_pump);
  p.putUChar("bf", c.bit_fridge);
  p.putBool("nc", c.nc);
  p.putBool("cf", c.confirm);
  p.putFloat("wet", c.wet);
  p.putFloat("vref", c.vref);
  for (int i = 0; i < CBE_CH; i++) {
    char k[4] = {'m', (char)('0' + i), 0};
    const CbeChannel &h = c.ch[i];
    k[0] = 'm'; p.putUChar(k, h.mode);
    k[0] = 'n'; p.putString(k, h.name.c_str());
    k[0] = 'l'; p.putUChar(k, h.lvl);
    k[0] = 'b'; p.putFloat(k, h.beta);
    k[0] = 'r'; p.putFloat(k, h.r25);
    k[0] = 's'; p.putFloat(k, h.rser);
    k[0] = 'f'; p.putFloat(k, h.fac);
    k[0] = 'o'; p.putFloat(k, h.off);
  }
  p.end();
}

void save_fridge(bool on) {
  Preferences p;
  if (!p.begin("cbe", false)) return;
  p.putBool("fo", on);
  p.end();
}

}   // namespace

void cbe_begin() {
  reset_values();
  load();
  pt_ext_add(&CBE_EXT);
  if (s_cfg.on) {
    Lock l;
    pcf_write();   // nach einem Neustart sind 12 V und Pumpe wieder an (wie die CBE-Bedienteile), Kuehlschrank wie zuletzt
    s_st.ads1_ok = s_cfg.ads1 && board_i2c_probe(s_cfg.ads1);
    s_st.ads2_ok = s_cfg.ads2 && board_i2c_probe(s_cfg.ads2);
  }
}

void cbe_loop() {
  uint32_t now = millis();
  if (now - s_step_ms < STEP_MS) return;
  s_step_ms = now;
  Lock l;
  if (!s_cfg.on) return;
  // Relaisbaustein: alle 10 s nachschreiben (Wackelkontakt, Baustein nachtraeglich eingesteckt)
  if (s_cfg.pcf && now - s_pcf_ms >= 10000) {
    s_pcf_ms = now;
    pcf_write();
  }
  // vorige Messung abholen (>= 250 ms her, Wandlung dauert 8 ms)
  if (s_cur >= 0) {
    float v;
    int ch = s_cur;
    bool ok = ads_read(ch, v);
    bool &aok = ch < 4 ? s_st.ads1_ok : s_st.ads2_ok;
    if (ok != aok) s_ver++;
    aok = ok;
    if (ok) {
      float *h = s_hist[ch];
      if (s_hn[ch] < 3) h[s_hn[ch]++] = v;
      else { h[0] = h[1]; h[1] = h[2]; h[2] = v; }
      float m = median3(h, s_hn[ch]);
      float val = convert(s_cfg.ch[ch], m);
      float old = s_st.val[ch];
      bool chg = isnan(val) != isnan(old) || (!isnan(val) && fabsf(val - old) >= 0.05f);
      s_st.v[ch] = m;
      s_st.val[ch] = val;
      if (chg) s_ver++;
    } else {
      s_st.v[ch] = NAN;
      if (!isnan(s_st.val[ch])) s_ver++;
      s_st.val[ch] = NAN;
      s_hn[ch] = 0;
    }
  }
  s_cur = next_ch(s_cur);
  if (s_cur >= 0 && !ads_start(s_cur)) {
    bool &aok = s_cur < 4 ? s_st.ads1_ok : s_st.ads2_ok;
    if (aok) s_ver++;
    aok = false;
    s_st.v[s_cur] = s_st.val[s_cur] = NAN;
    s_cur = -1;
  }
}

CbeCfg cbe_cfg() { Lock l; return s_cfg; }

void cbe_set_cfg(const CbeCfg &c) {
  {
    Lock l;
    bool was = s_cfg.on;
    s_cfg = c;
    if (s_cfg.bit_fridge > 7 || s_cfg.bit_fridge == s_cfg.bit_main || s_cfg.bit_fridge == s_cfg.bit_pump) s_cfg.bit_fridge = 255;
    reset_values();
    s_st.ads1_ok = s_st.ads2_ok = false;
    s_ver++;
    if (c.on) {
      if (!was) s_st.main_on = s_st.pump_on = true;   // beim Einschalten nichts abschalten
      pcf_write();
    } else {
      s_st.pcf_ok = false;
    }
  }
  save(cbe_cfg());
}

CbeState cbe_state() { Lock l; return s_st; }
std::vector<SatPoint> cbe_point_list() { return cbe_points(); }
uint32_t cbe_ver() { return s_ver; }

bool cbe_set(uint8_t out, bool on, std::string *err) {
  Lock l;
  if (!s_cfg.on || !s_cfg.pcf) {
    if (err) *err = tr("E-Block ist nicht eingerichtet.");
    return false;
  }
  if (out > CBE_OUT_FRIDGE || (out == CBE_OUT_FRIDGE && s_cfg.bit_fridge > 7)) {
    if (err) *err = tr("E-Block ist nicht eingerichtet.");
    return false;
  }
  bool &st = out == CBE_OUT_PUMP ? s_st.pump_on : out == CBE_OUT_FRIDGE ? s_st.fridge_on : s_st.main_on;
  bool old = st;
  st = on;
  if (!pcf_write()) {
    st = old;
    if (err) *err = tr("Relaisbaustein (PCF8574) antwortet nicht.");
    return false;
  }
  if (out == CBE_OUT_FRIDGE && old != on) save_fridge(on);
  s_ver++;
  return true;
}

std::string cbe_scan() {
  std::string r;
  char b[8];
  for (uint8_t a = 0x08; a < 0x78; a++)
    if (board_i2c_probe(a)) {
      snprintf(b, sizeof(b), "%s0x%02X", r.empty() ? "" : " ", a);
      r += b;
    }
  return r;
}

#endif
