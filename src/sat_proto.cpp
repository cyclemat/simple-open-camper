#include "sat_proto.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <ctype.h>
#include <mutex>
#include <set>
#include "mbedtls/aes.h"
#include "mbedtls/sha256.h"

static void put(JsonObject o, const char *k, float v, float scale = 100) {
  if (!isnan(v)) o[k] = roundf(v * scale) / scale;
}
static float getf(JsonObjectConst o, const char *k) { return o[k].is<float>() ? o[k].as<float>() : NAN; }

// ---------------------------------------------------------------- Truma LevelControl
void sat_to_json(JsonObject o, const TrumaInfo &t) {
  o["name"] = t.name;
  o["has"] = t.has_reading;
  if (t.has_reading) {
    o["percent"] = t.percent;
    put(o, "kg", t.kg);
    o["battery"] = t.battery;
    o["temp"] = t.temperature;
    o["quality"] = t.quality;
  }
  o["age"] = t.age_s;
  o["busy"] = t.busy;
  o["status"] = t.status;
}

void sat_from_json(JsonObjectConst o, TrumaInfo &t) {
  t.name = o["name"] | "Gasflasche";
  t.has_reading = o["has"] | false;
  t.percent = o["percent"] | 0;
  t.kg = o["kg"] | 0.0f;
  t.battery = o["battery"] | 0;
  t.temperature = o["temp"] | 0;
  t.quality = o["quality"] | 0;
  t.age_s = o["age"] | -1;
  t.busy = o["busy"] | false;
  t.status = o["status"] | "";
}

// ---------------------------------------------------------------- Mopeka
void sat_to_json(JsonObject o, const MopekaInfo &m) {
  o["name"] = m.name;
  o["model"] = m.model;
  o["model_text"] = m.model_text;
  o["medium"] = (int)m.medium;
  o["tank"] = m.tank;
  o["empty_mm"] = m.empty_mm;
  o["full_mm"] = m.full_mm;
  put(o, "capacity", m.capacity);
  o["unit"] = m.unit;
  o["has"] = m.has;
  if (m.has) {
    o["percent"] = m.percent;
    o["mm"] = m.level_mm;
    put(o, "amount", m.amount);
    o["quality"] = m.quality;
  }
  if (m.age_s >= 0) {
    o["battery"] = m.battery;
    put(o, "battery_v", m.battery_v);
    o["temp"] = m.temperature;
  }
  o["rssi"] = m.rssi;
  o["age"] = m.age_s;
  o["status"] = m.status;
}

void sat_from_json(JsonObjectConst o, MopekaInfo &m) {
  m.name = o["name"] | "Tank";
  m.model = o["model"] | 0;
  m.model_text = o["model_text"] | "";
  m.medium = (MopekaMedium)(o["medium"] | 0);
  m.tank = o["tank"] | 0;
  m.empty_mm = o["empty_mm"] | 38;
  m.full_mm = o["full_mm"] | 366;
  m.capacity = o["capacity"] | 0.0f;
  // unit zeigt auf eine feste Zeichenkette (MopekaInfo speichert nur den Zeiger)
  m.unit = strcmp(o["unit"] | "kg", "kg") == 0 ? "kg" : "l";
  m.has = o["has"] | false;
  m.percent = o["percent"] | 0;
  m.level_mm = o["mm"] | 0;
  m.amount = o["amount"] | 0.0f;
  m.quality = o["quality"] | 0;
  m.battery = o["battery"] | 0;
  m.battery_v = o["battery_v"] | 0.0f;
  m.temperature = o["temp"] | 0;
  m.rssi = o["rssi"] | 0;
  m.age_s = o["age"] | -1;
  m.status = o["status"] | "";
}

// ---------------------------------------------------------------- Victron
void sat_to_json(JsonObject o, const VictronInfo &v) {
  o["name"] = v.name;
  o["kind"] = (int)v.kind;
  o["record"] = v.record;
  o["model"] = v.model;
  o["has"] = v.has;
  o["age"] = v.age_s;
  o["rssi"] = v.rssi;
  o["status"] = v.status;
  if (!v.has) return;
  if (v.state >= 0) o["state"] = v.state;
  if (v.error >= 0) o["error"] = v.error;
  put(o, "v", v.bat_v);
  put(o, "i", v.bat_i);
  switch (v.kind) {
    case VIC_SOLAR:
      put(o, "pv", v.pv_w, 1);
      put(o, "yield", v.yield_kwh);
      put(o, "load", v.load_i, 10);
      put(o, "irr", v.irr, 10);    // SolarSense 750
      put(o, "ct", v.cell_t, 10);
      break;
    case VIC_SHUNT:
      put(o, "soc", v.soc, 10);
      put(o, "consumed", v.consumed_ah, 10);
      o["remaining"] = v.remaining_min;
      o["aux_mode"] = v.aux_mode;
      if (v.aux_mode < 3) put(o, "aux", v.aux);
      if (v.alarm) o["alarm"] = v.alarm;
      break;
    case VIC_DCDC:
      put(o, "in_v", v.in_v);
      put(o, "in_i", v.in_i, 10);
      if (v.off_reason) o["off_reason"] = v.off_reason;
      break;
    default:
      break;
  }
}

void sat_from_json(JsonObjectConst o, VictronInfo &v) {
  v.name = o["name"] | "Victron";
  v.kind = (VicKind)(o["kind"] | 0);
  v.record = o["record"] | 0;
  v.model = o["model"] | 0;
  v.has = o["has"] | false;
  v.age_s = o["age"] | -1;
  v.rssi = o["rssi"] | 0;
  v.status = o["status"] | "";
  v.state = o["state"] | -1;
  v.error = o["error"] | -1;
  v.bat_v = getf(o, "v");
  v.bat_i = getf(o, "i");
  v.pv_w = getf(o, "pv");
  v.yield_kwh = getf(o, "yield");
  v.load_i = getf(o, "load");
  v.irr = getf(o, "irr");
  v.cell_t = getf(o, "ct");
  v.soc = getf(o, "soc");
  v.consumed_ah = getf(o, "consumed");
  v.remaining_min = o["remaining"] | -1;
  v.aux_mode = o["aux_mode"] | 3;
  v.aux = getf(o, "aux");
  v.alarm = o["alarm"] | 0;
  v.in_v = getf(o, "in_v");
  v.in_i = getf(o, "in_i");
  v.off_reason = o["off_reason"] | 0;
}

// ---------------------------------------------------------------- eigene Anschluesse ("Punkte")
static const char *const KIND_NAMES[] = {"", "tank", "temp", "analog", "tilt", "input", "switch"};
static const char *const CLASS_NAMES[SC_COUNT] = {"", "temperature", "humidity", "level", "voltage", "pressure", "current", "tilt", "binary", "onoff",
                                                   "power", "co2", "weight", "flow", "volume"};
static const char *const CLASS_UNITS[SC_COUNT] = {"", "\xC2\xB0" "C", "%", "%", "V", "bar", "A", "\xC2\xB0", "", "",
                                                   "W", "ppm", "kg", "l/min", "l"};

const char *sat_kind_name(SatPointKind k) { return k <= SP_SWITCH ? KIND_NAMES[k] : ""; }
const char *sat_class_name(uint8_t cls) { return cls < SC_COUNT ? CLASS_NAMES[cls] : ""; }
const char *sat_class_unit(uint8_t cls) { return cls < SC_COUNT ? CLASS_UNITS[cls] : ""; }
uint8_t sat_class_of(const char *name) {
  if (!name) return SC_NONE;
  for (uint8_t i = 1; i < SC_COUNT; i++)
    if (!strcmp(name, CLASS_NAMES[i])) return i;
  return SC_NONE;
}
bool sat_point_is_switch(SatPointKind k) { return k == SP_SWITCH; }

std::string sat_point_id(SatPointKind k, uint8_t idx) { return std::string(sat_kind_name(k)) + std::to_string(idx); }

bool sat_point_parse(const std::string &id, SatPointKind &k, uint8_t &idx) {
  for (uint8_t i = 1; i <= SP_SWITCH; i++) {
    size_t n = strlen(KIND_NAMES[i]);
    if (id.size() > n && id.compare(0, n, KIND_NAMES[i]) == 0 && isdigit((unsigned char)id[n])) {
      int v = atoi(id.c_str() + n);
      if (v < 1 || v > 254) return false;   // ab 100: Hymer-Werte (hymer.h)
      k = (SatPointKind)i;
      idx = (uint8_t)v;
      return true;
    }
  }
  return false;
}

void sat_to_json(JsonObject o, const SatPoint &p) {
  o["name"] = p.name;
  o["kind"] = sat_kind_name(p.kind);
  if (p.cls) o["class"] = sat_class_name(p.cls);
  if (!p.unit.empty()) o["unit"] = p.unit;
  o["ok"] = p.ok;
  if (p.kind == SP_SWITCH || p.kind == SP_INPUT) o["on"] = p.on;
  else if (p.ok && !isnan(p.value)) o["value"] = roundf(p.value * 100) / 100;
  if (p.kind == SP_TANK) {
    o["probes"] = p.probes;
    o["n"] = p.probes_n;
    if (p.odd) o["odd"] = true;
  }
  if (p.kind == SP_SWITCH) o["nonce"] = p.nonce;
  if (p.kind == SP_SWITCH && p.confirm_off) o["cof"] = true;   // Ausschalten am Panel nur nach Rueckfrage
  if (p.ctl) o["ctl"] = p.ctl;                                   // Bedienart (Zahl, Auswahl, Text)
  if (p.ctl && !p.cx.empty()) o["cx"] = p.cx;
  if (p.kind == SP_SWITCH && p.bri >= 0) o["bri"] = p.bri;
  if (p.kind == SP_SWITCH && p.lt >= SAT_LT_CCT) {
    o["lt"] = p.lt;
    if (p.lt == SAT_LT_CCT) o["ct"] = p.ct;
    else {
      o["hue"] = p.hue;
      o["sat"] = p.hsat;
    }
  }
  if (!isnan(p.sc_cap)) {   // Gasflaschen-Waage bzw. Durchflusszaehler (sc_kind 2)
    o["scap"] = roundf(p.sc_cap * 10) / 10;
    if (!isnan(p.sc_tare)) o["stare"] = roundf(p.sc_tare * 10) / 10;
    if (!isnan(p.sc_kg)) o["skg"] = roundf(p.sc_kg * 100) / 100;
    if (!isnan(p.sc_tot)) o["stot"] = roundf(p.sc_tot * 10) / 10;
    if (!isnan(p.sc_day)) o["sday"] = roundf(p.sc_day * 10) / 10;
    if (!isnan(p.sc_yday)) o["syday"] = roundf(p.sc_yday * 10) / 10;
    if (!isnan(p.sc_rate)) o["srate"] = roundf(p.sc_rate * 10) / 10;
    o["scal"] = p.sc_cal;
    if (p.sc_kind) o["skind"] = p.sc_kind;
  }
  if (!p.status.empty()) o["status"] = p.status;
  o["age"] = p.age_s;
}

// ---------------------------------------------------------------- RS485: Zeilen mit Pruefsumme
uint16_t sat_crc16_modbus(const uint8_t *d, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

std::string sat_line_seal(const std::string &json) {
  char b[8];
  snprintf(b, sizeof(b), "*%04X\n", (unsigned)sat_crc16_modbus((const uint8_t *)json.data(), json.size()));
  return json + b;
}

bool sat_line_open(char *line, size_t &len) {
  while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) len--;
  if (len < 7 || line[len - 5] != '*' || line[0] != '{') return false;
  char hex[5] = {line[len - 4], line[len - 3], line[len - 2], line[len - 1], 0};
  char *end = nullptr;
  unsigned long want = strtoul(hex, &end, 16);
  if (end != hex + 4) return false;
  len -= 5;
  if (sat_crc16_modbus((const uint8_t *)line, len) != want) return false;
  line[len] = 0;
  return true;
}

void sat_from_json(JsonObjectConst o, SatPoint &p) {
  p.name = o["name"] | "";
  const char *k = o["kind"] | "";
  for (uint8_t i = 1; i <= SP_SWITCH; i++)
    if (!strcmp(k, KIND_NAMES[i])) p.kind = (SatPointKind)i;
  p.cls = sat_class_of(o["class"] | "");
  p.unit = o["unit"] | sat_class_unit(p.cls);
  p.ok = o["ok"] | false;
  p.value = o["value"].is<float>() ? o["value"].as<float>() : NAN;
  p.on = o["on"] | false;
  p.probes = o["probes"] | 0;
  p.probes_n = o["n"] | 0;
  p.odd = o["odd"] | false;
  p.nonce = o["nonce"] | 0u;
  p.confirm_off = p.kind == SP_SWITCH && (o["cof"] | false);
  {
    int c = o["ctl"] | 0;
    p.ctl = c > SPC_NONE && c <= SPC_LOCK ? (uint8_t)c : SPC_NONE;
  }
  p.cx = p.ctl ? (o["cx"] | "") : "";
  p.bri =(int8_t)std::max(-1, std::min(100, (int)(o["bri"] | -1)));
  int lt = o["lt"] | 0;
  p.lt = lt >= SAT_LT_CCT && lt <= SAT_LT_RGBW ? (uint8_t)lt : 0;
  p.hue = (int16_t)std::max(-1, std::min(359, (int)(o["hue"] | -1)));
  p.hsat = (int8_t)std::max(-1, std::min(100, (int)(o["sat"] | -1)));
  p.ct = (int16_t)std::max(-1, std::min(1000, (int)(o["ct"] | -1)));
  p.sc_cap = o["scap"].is<float>() ? o["scap"].as<float>() : NAN;
  p.sc_tare = o["stare"].is<float>() ? o["stare"].as<float>() : NAN;
  p.sc_kg = o["skg"].is<float>() ? o["skg"].as<float>() : NAN;
  p.sc_tot = o["stot"].is<float>() ? o["stot"].as<float>() : NAN;
  p.sc_day = o["sday"].is<float>() ? o["sday"].as<float>() : NAN;
  p.sc_yday = o["syday"].is<float>() ? o["syday"].as<float>() : NAN;
  p.sc_rate = o["srate"].is<float>() ? o["srate"].as<float>() : NAN;
  p.sc_cal = o["scal"] | false;
  p.sc_kind = o["skind"] | 0;
  p.status = o["status"] | "";
  p.age_s = o["age"] | -1;
}

// ---------------------------------------------------------------- Bluetooth (verschluesselt)
static const uint8_t ADV_VER = 2;
static const size_t ADV_ENC = 6;     // ab hier verschluesselt
static const size_t ADV_HDR = 13;    // bis hier Kopf (Kennung, Typ, Zaehler, MAC des Sensors, Bits)
static const size_t ADV_MAX = 26;    // Herstellerdaten in einem normalen Werbepaket

static void w16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = v >> 8; }
static uint16_t r16(const uint8_t *p) { return p[0] | (p[1] << 8); }
static uint16_t u16f(float v, float scale) { return isnan(v) || v < 0 ? 0xFFFF : (uint16_t)fminf(65534.f, roundf(v * scale)); }
static int16_t i16f(float v, float scale) { return isnan(v) ? 0x7FFF : (int16_t)fmaxf(-32767.f, fminf(32766.f, roundf(v * scale))); }
static float fu16(uint16_t v, float scale) { return v == 0xFFFF ? NAN : v / scale; }
static float fi16(int16_t v, float scale) { return v == 0x7FFF ? NAN : v / scale; }

static bool mac_bytes(const std::string &mac, uint8_t *out) {
  unsigned b[6];
  if (sscanf(mac.c_str(), "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) != 6) return false;
  for (int i = 0; i < 6; i++) out[i] = (uint8_t)b[i];
  return true;
}

static uint16_t crc16(const uint8_t *p, size_t n) {   // CRC-16/CCITT-FALSE
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= (uint16_t)(*p++) << 8;
    for (int i = 0; i < 8; i++) c = (c & 0x8000) ? (c << 1) ^ 0x1021 : c << 1;
  }
  return c;
}

void sat_key_from_password(const std::string &pw, uint8_t key[16]) {
  std::string in = "PanelSat:" + (pw.empty() ? std::string(SAT_DEFAULT_PASSWORD) : pw);
  uint8_t h[32];
  mbedtls_sha256((const unsigned char *)in.data(), in.size(), h, 0);
  memcpy(key, h, 16);
}

std::string sat_ble_name(const std::string &ble_mac) {
  std::string r = "Satellite-";
  for (char c : ble_mac)
    if (c != ':') r += (char)toupper((unsigned char)c);
  return r;
}

static void ctr(uint8_t *p, size_t n, const uint8_t key[16], const uint8_t sender[6], uint16_t counter, uint8_t type) {
  uint8_t nonce[16] = {0}, block[16];
  memcpy(nonce, sender, 6);
  w16(nonce + 6, counter);
  nonce[8] = type;
  nonce[9] = 0x50;
  nonce[10] = 0x53;
  size_t off = 0;
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, key, 128);
  mbedtls_aes_crypt_ctr(&aes, n, &off, nonce, block, p, p);
  mbedtls_aes_free(&aes);
}

static size_t header(uint8_t *out, size_t cap, size_t payload, SatType type, const std::string &mac, uint8_t flags,
                     const uint8_t *raw6 = nullptr) {
  if (cap < ADV_HDR + payload) return 0;
  if (raw6) memcpy(out + 6, raw6, 6);
  else if (!mac_bytes(mac, out + 6)) return 0;
  out[0] = 0xFF;
  out[1] = 0xFF;
  out[2] = 0x50;   // 'P'
  out[3] = (uint8_t)(type << 4) | ADV_VER;
  out[4] = out[5] = 0;
  out[12] = flags;
  return ADV_HDR;
}

size_t sat_adv_encode(uint8_t *out, size_t cap, const TrumaInfo &t) {
  if (!header(out, cap, 8, SAT_T_TRUMA, t.mac, (t.has_reading ? 1 : 0) | (t.busy ? 2 : 0))) return 0;
  uint8_t *p = out + ADV_HDR;
  p[0] = (uint8_t)t.percent;
  w16(p + 1, u16f(t.kg, 10));
  p[3] = (uint8_t)t.battery;
  p[4] = (uint8_t)(int8_t)t.temperature;
  p[5] = (uint8_t)t.quality;
  w16(p + 6, t.age_s < 0 ? 0xFFFF : (uint16_t)std::min<int32_t>(65534, t.age_s / 60));
  return ADV_HDR + 8;
}

size_t sat_adv_encode(uint8_t *out, size_t cap, const MopekaInfo &m) {
  uint8_t flags = (m.has ? 1 : 0) | (strcmp(m.unit, "kg") ? 4 : 0);
  if (!header(out, cap, 10, SAT_T_MOPEKA, m.mac, flags)) return 0;
  uint8_t *p = out + ADV_HDR;
  p[0] = (uint8_t)m.percent;
  w16(p + 1, m.capacity > 0 ? u16f(m.amount, 10) : 0xFFFF);
  p[3] = (uint8_t)m.battery;
  p[4] = (uint8_t)(int8_t)m.temperature;
  p[5] = (uint8_t)m.quality;
  p[6] = (uint8_t)m.medium;
  w16(p + 7, (uint16_t)std::max(0, m.level_mm));
  p[9] = m.age_s < 0 ? 0xFF : (uint8_t)std::min<int32_t>(254, m.age_s);
  return ADV_HDR + 10;
}

size_t sat_adv_encode(uint8_t *out, size_t cap, const VictronInfo &v) {
  if (!header(out, cap, 11, SAT_T_VICTRON, v.mac,
              (v.has ? 1 : 0) | (v.error > 0 ? 8 : 0) | (victron_is_solarsense(v) ? 16 : 0)))   // 16 = SolarSense
    return 0;
  uint8_t *p = out + ADV_HDR;
  memset(p, 0xFF, 11);
  p[0] = (uint8_t)v.kind;
  p[1] = v.state < 0 ? 0xFF : (uint8_t)v.state;
  w16(p + 2, u16f(v.bat_v, 100));
  w16(p + 4, (uint16_t)i16f(v.bat_i, 10));
  switch (v.kind) {
    case VIC_SOLAR:
      w16(p + 6, u16f(v.pv_w, 1));
      w16(p + 8, u16f(v.yield_kwh, 100));
      break;
    case VIC_SHUNT:
      w16(p + 6, u16f(v.soc, 10));
      w16(p + 8, v.remaining_min < 0 ? 0xFFFF : (uint16_t)std::min(65534, v.remaining_min));
      break;
    case VIC_DCDC:
      w16(p + 6, u16f(v.in_v, 100));
      w16(p + 8, (uint16_t)i16f(v.in_i, 10));
      break;
    default:
      break;
  }
  p[10] = v.age_s < 0 ? 0xFF : (uint8_t)std::min<int32_t>(254, v.age_s);
  return ADV_HDR + 11;
}

size_t sat_adv_encode(uint8_t *out, size_t cap, const SatPoint &p) {
  uint8_t id[6] = {(uint8_t)p.kind, p.idx, p.cls, 0, 0, 0};
  // Schalter: statt des (unnoetigen) Messwerts Helligkeit und Farbe, gekennzeichnet mit Bit 4
  bool light = p.kind == SP_SWITCH;
  uint8_t flags = (p.ok ? 1 : 0) | (p.on ? 2 : 0) | (p.odd ? 8 : 0) | (light ? 16 : 0);
  SatType t = p.kind == SP_SWITCH ? SAT_T_SWITCH : SAT_T_SENSOR;
  if (!header(out, cap, 11, t, "", flags, id)) return 0;
  uint8_t *q = out + ADV_HDR;
  if (light) {
    q[0] = p.bri < 0 ? 0xFF : (uint8_t)p.bri;
    q[1] = p.lt;
    uint16_t c = 0;
    if (p.lt == SAT_LT_CCT) c = p.ct < 0 ? 0 : (uint16_t)p.ct;
    else if (p.lt >= SAT_LT_RGB) c = (uint16_t)(std::max(0, (int)p.hue) % 360) | ((uint16_t)std::max(0, std::min(100, (int)p.hsat)) << 9);
    w16(q + 2, c);
  } else {
    float v = p.value;
    memcpy(q, &v, 4);
  }
  q[4] = p.probes;
  q[5] = (p.probes_n & 0x7F) | (p.odd ? 0x80 : 0);
  q[6] = p.nonce & 0xFF;
  q[7] = (p.nonce >> 8) & 0xFF;
  q[8] = (p.nonce >> 16) & 0xFF;
  q[9] = (p.nonce >> 24) & 0xFF;
  q[10] = p.age_s < 0 ? 0xFF : (uint8_t)std::min<int32_t>(254, p.age_s);
  return ADV_HDR + 11;
}

size_t sat_adv_seal(uint8_t *md, size_t len, size_t cap, const uint8_t key[16], const std::string &sender, uint16_t counter) {
  uint8_t s[6];
  if (len < ADV_HDR || len + 2 > cap || len + 2 > ADV_MAX || !mac_bytes(sender, s)) return 0;
  w16(md + 4, counter);
  w16(md + len, crc16(md + ADV_ENC, len - ADV_ENC));
  len += 2;
  ctr(md + ADV_ENC, len - ADV_ENC, key, s, counter, md[3]);
  return len;
}

bool sat_adv_decode(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &sender, SatType &type,
                    std::string &mac, TrumaInfo &t, MopekaInfo &m, VictronInfo &v, SatPoint &sp) {
  uint8_t s[6];
  if (len < ADV_HDR + 2 || len > ADV_MAX || in[0] != 0xFF || in[1] != 0xFF || in[2] != 0x50 || (in[3] & 0x0F) != ADV_VER)
    return false;
  if (!mac_bytes(sender, s)) return false;
  uint8_t md[ADV_MAX];
  memcpy(md, in, len);
  ctr(md + ADV_ENC, len - ADV_ENC, key, s, r16(md + 4), md[3]);
  len -= 2;
  if (crc16(md + ADV_ENC, len - ADV_ENC) != r16(md + len)) return false;   // falsches Passwort oder gestoert
  type = (SatType)(md[3] >> 4);
  char b[18];
  snprintf(b, sizeof(b), "%02x:%02x:%02x:%02x:%02x:%02x", md[6], md[7], md[8], md[9], md[10], md[11]);
  mac = b;
  uint8_t flags = md[12];
  const uint8_t *p = md + ADV_HDR;
  size_t n = len - ADV_HDR;
  switch (type) {
    case SAT_T_TRUMA: {
      if (n < 8) return false;
      t.has_reading = flags & 1;
      t.busy = flags & 2;
      t.percent = p[0];
      float kg = fu16(r16(p + 1), 10);
      t.kg = isnan(kg) ? 0 : kg;
      t.battery = p[3];
      t.temperature = (int8_t)p[4];
      t.quality = p[5];
      uint16_t age = r16(p + 6);
      t.age_s = age == 0xFFFF ? -1 : age * 60;
      t.status = t.has_reading ? "OK" : "Warte auf Sensor …";
      return true;
    }
    case SAT_T_MOPEKA: {
      if (n < 10) return false;
      m.has = flags & 1;
      m.unit = (flags & 4) ? "l" : "kg";
      m.percent = p[0];
      float am = fu16(r16(p + 1), 10);
      m.amount = isnan(am) ? 0 : am;
      m.capacity = isnan(am) ? 0 : 1;   // nur "Inhalt bekannt" – die echte Groesse steht am Satelliten
      m.battery = p[3];
      m.temperature = (int8_t)p[4];
      m.quality = p[5];
      m.medium = (MopekaMedium)p[6];
      m.level_mm = r16(p + 7);
      m.age_s = p[9] == 0xFF ? -1 : p[9];
      m.status = m.has ? "OK" : "Warte auf Sensor …";
      return true;
    }
    case SAT_T_VICTRON: {
      if (n < 11) return false;
      v.has = flags & 1;
      v.error = (flags & 8) ? 1 : -1;
      v.kind = (VicKind)p[0];
      v.state = p[1] == 0xFF ? -1 : p[1];
      v.bat_v = fu16(r16(p + 2), 100);
      v.bat_i = fi16((int16_t)r16(p + 4), 10);
      v.pv_w = v.yield_kwh = v.load_i = v.soc = v.consumed_ah = v.in_v = v.in_i = v.aux = NAN;
      v.remaining_min = -1;
      v.aux_mode = 3;
      if (v.kind == VIC_SOLAR) {
        if (flags & 16) v.model = VICTRON_MODEL_SOLARSENSE;   // misst nur
        v.pv_w = fu16(r16(p + 6), 1);
        v.yield_kwh = fu16(r16(p + 8), 100);
      } else if (v.kind == VIC_SHUNT) {
        v.soc = fu16(r16(p + 6), 10);
        uint16_t rem = r16(p + 8);
        v.remaining_min = rem == 0xFFFF ? -1 : rem;
      } else if (v.kind == VIC_DCDC) {
        v.in_v = fu16(r16(p + 6), 100);
        v.in_i = fi16((int16_t)r16(p + 8), 10);
      }
      v.age_s = p[10] == 0xFF ? -1 : p[10];
      v.status = "OK";
      return true;
    }
    case SAT_T_SENSOR:
    case SAT_T_SWITCH: {
      if (n < 11 || md[6] < SP_TANK || md[6] > SP_SWITCH || !md[7]) return false;
      sp.kind = (SatPointKind)md[6];
      sp.idx = md[7];
      sp.cls = md[8] < SC_COUNT ? md[8] : SC_NONE;
      sp.id = sat_point_id(sp.kind, sp.idx);
      mac = sp.id;
      sp.unit = sat_class_unit(sp.cls);
      sp.ok = flags & 1;
      sp.on = flags & 2;
      if (sp.kind == SP_SWITCH && (flags & 16)) {   // Helligkeit und Farbe statt Messwert
        sp.value = sp.on ? 1 : 0;
        sp.bri = p[0] == 0xFF ? -1 : (int8_t)std::min<int>(100, p[0]);
        sp.lt = p[1] >= SAT_LT_CCT && p[1] <= SAT_LT_RGBW ? p[1] : 0;
        uint16_t c = r16(p + 2);
        if (sp.lt == SAT_LT_CCT) sp.ct = (int16_t)c;
        else if (sp.lt) {
          sp.hue = (int16_t)((c & 0x1FF) % 360);
          sp.hsat = (int8_t)std::min(100, c >> 9);
        }
      } else {
        float val;
        memcpy(&val, p, 4);
        sp.value = val;
      }
      sp.probes = p[4];
      sp.probes_n = p[5] & 0x7F;
      sp.odd = p[5] & 0x80;
      sp.nonce = (uint32_t)p[6] | ((uint32_t)p[7] << 8) | ((uint32_t)p[8] << 16) | ((uint32_t)p[9] << 24);
      sp.age_s = p[10] == 0xFF ? -1 : p[10];
      return true;
    }
    default:
      return false;
  }
}

// ---------------------------------------------------------------- Schaltbefehle Panel -> Satellit
static const uint8_t CMD_VER = 1;
static const size_t CMD_LEN = 16;

static void cmd_ctr(uint8_t *p, size_t n, const uint8_t key[16], const uint8_t target[6], uint16_t counter) {
  uint8_t nonce[16] = {0}, block[16];
  memcpy(nonce, target, 6);
  w16(nonce + 6, counter);
  nonce[8] = 0x43;   // 'C'
  nonce[9] = 0x4D;
  nonce[10] = 0x44;
  size_t off = 0;
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, key, 128);
  mbedtls_aes_crypt_ctr(&aes, n, &off, nonce, block, p, p);
  mbedtls_aes_free(&aes);
}

size_t sat_cmd_seal(uint8_t *out, size_t cap, const uint8_t key[16], const std::string &target_ble_mac, uint16_t counter,
                    SatPointKind kind, uint8_t idx, uint8_t val, uint32_t nonce) {
  uint8_t t[6];
  if (cap < CMD_LEN || !mac_bytes(target_ble_mac, t)) return 0;
  out[0] = 0xFF;
  out[1] = 0xFF;
  out[2] = 0x43;   // 'C'
  out[3] = CMD_VER;
  w16(out + 4, counter);
  out[6] = 1;
  out[7] = (uint8_t)kind;
  out[8] = idx;
  out[9] = val;
  out[10] = nonce & 0xFF;
  out[11] = (nonce >> 8) & 0xFF;
  out[12] = (nonce >> 16) & 0xFF;
  out[13] = (nonce >> 24) & 0xFF;
  w16(out + 14, crc16(out + 6, 8));
  cmd_ctr(out + 6, CMD_LEN - 6, key, t, counter);
  return CMD_LEN;
}

bool sat_cmd_open(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &own_ble_mac, SatPointKind &kind,
                  uint8_t &idx, uint8_t &val, uint32_t &nonce) {
  uint8_t t[6];
  if (len != CMD_LEN || in[0] != 0xFF || in[1] != 0xFF || in[2] != 0x43 || in[3] != CMD_VER) return false;
  if (!mac_bytes(own_ble_mac, t)) return false;
  uint8_t md[CMD_LEN];
  memcpy(md, in, len);
  cmd_ctr(md + 6, CMD_LEN - 6, key, t, r16(md + 4));
  if (crc16(md + 6, 8) != r16(md + 14)) return false;   // anderes Ziel oder falsches Passwort
  if (md[6] != 1) return false;
  kind = (SatPointKind)md[7];
  idx = md[8];
  val = md[9];
  nonce = (uint32_t)md[10] | ((uint32_t)md[11] << 8) | ((uint32_t)md[12] << 16) | ((uint32_t)md[13] << 24);
  return true;
}

// ---------------------------------------------------------------- Farbbefehl Panel -> Satellit (20 Byte)
size_t sat_cmd_seal_light(uint8_t *out, size_t cap, const uint8_t key[16], const std::string &target_ble_mac, uint16_t counter,
                          SatPointKind kind, uint8_t idx, int hue, int sat, int ct, uint32_t nonce) {
  uint8_t t[6];
  if (cap < SAT_CMD_LIGHT_LEN || !mac_bytes(target_ble_mac, t)) return 0;
  bool temp = ct > 0;
  out[0] = 0xFF;
  out[1] = 0xFF;
  out[2] = 0x43;   // 'C'
  out[3] = CMD_VER;
  w16(out + 4, counter);
  out[6] = 2;
  out[7] = (uint8_t)kind;
  out[8] = idx;
  out[9] = temp ? 1 : 0;
  out[10] = nonce & 0xFF;
  out[11] = (nonce >> 8) & 0xFF;
  out[12] = (nonce >> 16) & 0xFF;
  out[13] = (nonce >> 24) & 0xFF;
  w16(out + 14, (uint16_t)(temp ? std::min(1000, ct) : (std::max(0, hue) % 360)));
  out[16] = temp ? 0 : (uint8_t)std::max(0, std::min(100, sat));
  out[17] = 0;
  w16(out + 18, crc16(out + 6, 12));
  cmd_ctr(out + 6, SAT_CMD_LIGHT_LEN - 6, key, t, counter);
  return SAT_CMD_LIGHT_LEN;
}

bool sat_cmd_open_light(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &own_ble_mac, SatPointKind &kind,
                        uint8_t &idx, int &hue, int &sat, int &ct, uint32_t &nonce) {
  uint8_t t[6];
  if (len != SAT_CMD_LIGHT_LEN || in[0] != 0xFF || in[1] != 0xFF || in[2] != 0x43 || in[3] != CMD_VER) return false;
  if (!mac_bytes(own_ble_mac, t)) return false;
  uint8_t md[SAT_CMD_LIGHT_LEN];
  memcpy(md, in, len);
  cmd_ctr(md + 6, SAT_CMD_LIGHT_LEN - 6, key, t, r16(md + 4));
  if (crc16(md + 6, 12) != r16(md + 18)) return false;   // anderes Ziel oder falsches Passwort
  if (md[6] != 2) return false;
  kind = (SatPointKind)md[7];
  idx = md[8];
  nonce = (uint32_t)md[10] | ((uint32_t)md[11] << 8) | ((uint32_t)md[12] << 16) | ((uint32_t)md[13] << 24);
  uint16_t a = r16(md + 14);
  if (md[9] == 1) {
    ct = a;
    hue = sat = -1;
  } else {
    hue = a % 360;
    sat = std::min<int>(100, md[16]);
    ct = -1;
  }
  return true;
}

// ---------------------------------------------------------------- Akku-Modul (BmsInfo) – nur gesetzte Werte
// Kurze Feldnamen: ein Akku mit 16 Zellen und allen Werten passt so in eine RS485-Zeile (SAT_RS485_LINE_MAX).
static void puti(JsonObject o, const char *k, int v, int none) {
  if (v != none) o[k] = v;
}
static void putb(JsonObject o, const char *k, bool v, bool dflt) {
  if (v != dflt) o[k] = v;
}
static void puts_(JsonObject o, const char *k, const std::string &v) {
  if (!v.empty()) o[k] = v;
}
template <class T, size_t N>
static void put_arr(JsonObject o, const char *k, const T (&a)[N], T none) {
  bool any = false;
  for (size_t i = 0; i < N; i++) any |= a[i] != none;
  if (!any) return;
  JsonArray r = o[k].to<JsonArray>();
  for (size_t i = 0; i < N; i++) r.add(a[i]);
}
template <size_t N>
static void put_farr(JsonObject o, const char *k, const float (&a)[N], float scale) {
  bool any = false;
  for (size_t i = 0; i < N; i++) any |= !isnan(a[i]);
  if (!any) return;
  JsonArray r = o[k].to<JsonArray>();
  for (size_t i = 0; i < N; i++) {
    if (isnan(a[i])) r.add<JsonVariant>();   // null
    else r.add(roundf(a[i] * scale) / scale);
  }
}
template <class T, size_t N>
static void get_arr(JsonObjectConst o, const char *k, T (&a)[N]) {
  JsonArrayConst r = o[k].as<JsonArrayConst>();
  if (r.isNull()) return;
  for (size_t i = 0; i < N && i < r.size(); i++)
    if (r[i].is<int>()) a[i] = (T)r[i].as<int>();
}
template <size_t N>
static void get_farr(JsonObjectConst o, const char *k, float (&a)[N]) {
  JsonArrayConst r = o[k].as<JsonArrayConst>();
  if (r.isNull()) return;
  for (size_t i = 0; i < N && i < r.size(); i++) a[i] = r[i].is<float>() ? r[i].as<float>() : NAN;
}

void sat_to_json(JsonObject o, const BmsInfo &b) {
  o["name"] = b.name;
  o["model"] = (int)b.model;
  puts_(o, "mt", b.model_text);
  puts_(o, "sn", b.serial);
  puts_(o, "fw", b.firmware);
  o["dev"] = b.dev;
  o["con"] = b.connected;
  o["has"] = b.has;
  putb(o, "pin", b.pin_set, false);
  putb(o, "pinn", b.pin_need, false);
  o["age"] = b.age_s;
  puts_(o, "status", b.status);
  if (!b.has) return;
  puti(o, "soc", b.soc, -1);
  puti(o, "soh", b.soh, -1);
  put(o, "v", b.volt);
  put(o, "a", b.amp);
  puti(o, "ttg", b.ttg_s, -1);
  putb(o, "ok", b.ok, true);
  putb(o, "chg", b.charging, false);
  putb(o, "dis", b.discharging, false);
  putb(o, "low", b.low, false);
  putb(o, "chok", b.charge_allowed, true);
  putb(o, "disok", b.discharge_allowed, true);
  put(o, "t", b.temp, 10);
  puti(o, "cyc", b.cycles, -1);
  puti(o, "cap", b.capacity_ah, 0);
  if (!b.cells_mv.empty()) {
    JsonArray c = o["cells"].to<JsonArray>();
    for (uint16_t mv : b.cells_mv) c.add(mv);
  }
  if (b.alarms) o["al"] = b.alarms;
  float lim[4] = {b.lim_cv, b.lim_cc, b.lim_dv, b.lim_dc};
  put_farr(o, "lim", lim, 10);
  put(o, "pv_v", b.pv_v);
  put(o, "pv_w", b.pv_w, 1);
  put(o, "in_v", b.in_v);
  put(o, "in_a", b.in_a);
  put(o, "in_w", b.in_w, 1);
  put(o, "ld_a", b.load_a);
  put(o, "ld_w", b.load_w, 1);
  put(o, "ac_v", b.ac_v, 10);
  put(o, "ac_a", b.ac_a);
  put(o, "ac_w", b.ac_w, 1);
  put(o, "ac_hz", b.ac_hz, 10);
  put(o, "grid_v", b.grid_v, 10);
  put(o, "st_v", b.starter_v);
  puti(o, "yld", b.yield_wh, -1);
  puti(o, "cst", b.chg_state, -1);
  put(o, "ps_in", b.ps_in_w, 1);
  put(o, "ps_out", b.ps_out_w, 1);
  put(o, "ps_aci", b.ps_ac_in_w, 1);
  put(o, "ps_dci", b.ps_dc_in_w, 1);
  put(o, "ps_aco", b.ps_ac_out_w, 1);
  put(o, "ps_dco", b.ps_dc_out_w, 1);
  puti(o, "ac_on", b.ac_on, -1);
  puti(o, "dc_on", b.dc_on, -1);
  putb(o, "can_ac", b.can_ac, false);
  putb(o, "can_dc", b.can_dc, false);
  puti(o, "usb_on", b.usb_on, -1);
  putb(o, "can_usb", b.can_usb, false);
  puti(o, "rem", b.remain_min, -1);
  put_arr(o, "tk_p", b.tank_pct, -1);
  put_arr(o, "tk_r", b.tank_raw, -1);
  put_farr(o, "tk_t", b.tank_temp, 10);
  puti(o, "tk_n", b.tank_names, 0);
  // Thetford iNDUS
  const IndusVals &n = b.in;
  bool indus = b.model == BMS_INDUS;
  if (indus) {
    JsonObject x = o["indus"].to<JsonObject>();
    put_arr(x, "lvl", n.lvl, -1);
    if (n.err) x["err"] = n.err;
    put(x, "v", n.volt);
    put(x, "t", n.temp, 10);
    puti(x, "fw", n.fw, -1);
    puti(x, "crtu", n.crtu, -1);
    put_arr(x, "vol", n.vol, -1);
    put_arr(x, "full", n.full, -1);
    put_arr(x, "warn", n.warn, -1);
    put_arr(x, "cart", n.cart, -1);
  }
  put(o, "hum", b.hum, 10);
  put(o, "press", b.press, 10);
  put(o, "pm25", b.pm25, 10);
  puti(o, "co2", b.co2, -1);
  put_farr(o, "acc", b.acc, 1000);
  put(o, "tk_l", b.tank_l, 10);
  put(o, "tk_cap", b.tank_cap_l, 10);
  puti(o, "tk_k", b.tank_kind, -1);
  puti(o, "sm", b.sm_mode, 0);
  puts_(o, "note", b.note);
  if (b.dev == BMS_DEV_HEATER) {
    JsonObject x = o["ht"].to<JsonObject>();
    puti(x, "on", b.ht_on, -1);
    puti(x, "step", b.ht_step, -1);
    puti(x, "mode", b.ht_mode, -1);
    puti(x, "lvl", b.ht_level, -1);
    puti(x, "set", b.ht_set, -1);
    puti(x, "err", b.ht_err, 0);
    puti(x, "co", b.ht_co, -1);
    put(x, "case", b.ht_case, 1);
  }
  if (b.dev == BMS_DEV_FRIDGE) {
    JsonObject x = o["fr"].to<JsonObject>();
    puti(x, "on", b.fr_on, -1);
    puti(x, "eco", b.fr_eco, -1);
    x["z"] = b.fr_zones;
    put_arr(x, "set", b.fr_set, -128);
    put_arr(x, "cur", b.fr_cur, -128);
    x["min"] = b.fr_min;
    x["max"] = b.fr_max;
  }
}

void sat_from_json(JsonObjectConst o, BmsInfo &b) {
  b = BmsInfo();
  b.name = o["name"] | "Akku";
  b.model = (BmsModel)(o["model"] | 0);
  b.model_text = o["mt"] | "";
  b.serial = o["sn"] | "";
  b.firmware = o["fw"] | "";
  b.dev = o["dev"] | 0;
  b.connected = o["con"] | false;
  b.has = o["has"] | false;
  b.pin_set = o["pin"] | false;
  b.pin_need = o["pinn"] | false;
  b.age_s = o["age"] | -1;
  b.status = o["status"] | "";
  if (!b.has) return;
  b.soc = o["soc"] | -1;
  b.soh = o["soh"] | -1;
  b.volt = getf(o, "v");
  b.amp = getf(o, "a");
  b.ttg_s = o["ttg"] | -1;
  b.ok = o["ok"] | true;
  b.charging = o["chg"] | false;
  b.discharging = o["dis"] | false;
  b.low = o["low"] | false;
  b.charge_allowed = o["chok"] | true;
  b.discharge_allowed = o["disok"] | true;
  b.temp = getf(o, "t");
  b.cycles = o["cyc"] | -1;
  b.capacity_ah = o["cap"] | 0;
  for (JsonVariantConst c : o["cells"].as<JsonArrayConst>()) b.cells_mv.push_back(c.as<uint16_t>());
  b.alarms = o["al"] | 0u;
  float lim[4] = {NAN, NAN, NAN, NAN};
  get_farr(o, "lim", lim);
  b.lim_cv = lim[0];
  b.lim_cc = lim[1];
  b.lim_dv = lim[2];
  b.lim_dc = lim[3];
  b.pv_v = getf(o, "pv_v");
  b.pv_w = getf(o, "pv_w");
  b.in_v = getf(o, "in_v");
  b.in_a = getf(o, "in_a");
  b.in_w = getf(o, "in_w");
  b.load_a = getf(o, "ld_a");
  b.load_w = getf(o, "ld_w");
  b.ac_v = getf(o, "ac_v");
  b.ac_a = getf(o, "ac_a");
  b.ac_w = getf(o, "ac_w");
  b.ac_hz = getf(o, "ac_hz");
  b.grid_v = getf(o, "grid_v");
  b.starter_v = getf(o, "st_v");
  b.yield_wh = o["yld"] | -1;
  b.chg_state = o["cst"] | -1;
  b.ps_in_w = getf(o, "ps_in");
  b.ps_out_w = getf(o, "ps_out");
  b.ps_ac_in_w = getf(o, "ps_aci");
  b.ps_dc_in_w = getf(o, "ps_dci");
  b.ps_ac_out_w = getf(o, "ps_aco");
  b.ps_dc_out_w = getf(o, "ps_dco");
  b.ac_on = o["ac_on"] | -1;
  b.dc_on = o["dc_on"] | -1;
  b.can_ac = o["can_ac"] | false;
  b.can_dc = o["can_dc"] | false;
  b.usb_on = o["usb_on"] | -1;
  b.can_usb = o["can_usb"] | false;
  b.remain_min = o["rem"] | -1;
  get_arr(o, "tk_p", b.tank_pct);
  get_arr(o, "tk_r", b.tank_raw);
  get_farr(o, "tk_t", b.tank_temp);
  b.tank_names = o["tk_n"] | 0;
  JsonObjectConst x = o["indus"];
  if (!x.isNull()) {
    IndusVals &n = b.in;
    get_arr(x, "lvl", n.lvl);
    n.err = x["err"] | 0;
    n.volt = getf(x, "v");
    n.temp = getf(x, "t");
    n.fw = x["fw"] | -1;
    n.crtu = x["crtu"] | -1;
    get_arr(x, "vol", n.vol);
    get_arr(x, "full", n.full);
    get_arr(x, "warn", n.warn);
    get_arr(x, "cart", n.cart);
  }
  b.hum = getf(o, "hum");
  b.press = getf(o, "press");
  b.pm25 = getf(o, "pm25");
  b.co2 = o["co2"] | -1;
  get_farr(o, "acc", b.acc);
  b.tank_l = getf(o, "tk_l");
  b.tank_cap_l = getf(o, "tk_cap");
  b.tank_kind = o["tk_k"] | -1;
  b.sm_mode = o["sm"] | 0;
  b.note = o["note"] | "";
  x = o["ht"];
  if (!x.isNull()) {
    b.ht_on = x["on"] | -1;
    b.ht_step = x["step"] | -1;
    b.ht_mode = x["mode"] | -1;
    b.ht_level = x["lvl"] | -1;
    b.ht_set = x["set"] | -1;
    b.ht_err = x["err"] | 0;
    b.ht_co = x["co"] | -1;
    b.ht_case = getf(x, "case");
  }
  x = o["fr"];
  if (!x.isNull()) {
    b.fr_on = x["on"] | -1;
    b.fr_eco = x["eco"] | -1;
    b.fr_zones = x["z"] | 0;
    get_arr(x, "set", b.fr_set);
    get_arr(x, "cur", b.fr_cur);
    b.fr_min = x["min"] | -20;
    b.fr_max = x["max"] | 20;
  }
}

// ---------------------------------------------------------------- Heizung (TrumaHeatInfo)
// Namen der Heizstufen: TrumaHeatInfo haelt nur Zeiger – empfangene Namen werden einmal gemerkt (wenige, nie geloescht)
static const char *intern(const std::string &s) {
  static std::set<std::string> *pool = new std::set<std::string>();
  static std::mutex mtx;
  std::lock_guard<std::mutex> g(mtx);
  return pool->insert(s).first->c_str();
}

void sat_to_json(JsonObject o, const TrumaHeatInfo &h) {
  o["src"] = h.source;
  o["con"] = h.connected;
  o["has"] = h.has;
  o["age"] = h.age_s;
  puts_(o, "status", h.status);
  o["on"] = h.heat_on;
  put(o, "tgt", h.room_target, 10);
  puti(o, "stp", h.steps, 0);        // Sollwert als Stufe (Trumatic C, seit 0.2.37)
  put(o, "room", h.room_actual, 10);
  o["mode"] = h.heat_mode;
  JsonArray m = o["modes"].to<JsonArray>();
  for (int i = 0; i < h.mode_count && i < 5; i++) m.add(h.mode_names[i] ? h.mode_names[i] : "");
  o["run"] = h.running;
  o["wat"] = (int)h.water;
  put(o, "wat_t", h.water_actual, 10);
  o["boost"] = h.water_boost;
  o["hot"] = h.water_hot;
  o["en"] = (int)h.energy;
  o["elw"] = h.el_power;
  o["enw"] = h.energy_writable;
  o["es"] = (int)h.energy_style;
  o["has_el"] = h.has_el;
  putb(o, "diesel", h.diesel, false);
  puti(o, "vm", h.vent_mode, -1);
  puti(o, "vl", h.vent_level, 0);
  put(o, "out", h.outdoor, 10);
  put(o, "fluid", h.fluid, 10);
  put(o, "bat", h.battery_v);
  puti(o, "err", h.error, 0);
  puti(o, "ec", h.err_code, 0);     // Truma-Fehlernummer fuer den Klartext am Panel
  puts_(o, "ef", h.err_fam);
  putb(o, "busy", h.busy, false);
  putb(o, "ac", h.aircon, false);       // Klimaanlage (seit 0.2.28)
  putb(o, "hw", h.has_water, true);
  if (h.fan_count) {
    o["fan"] = h.fan;
    JsonArray f = o["fans"].to<JsonArray>();
    for (int i = 0; i < h.fan_count && i < 6; i++) f.add(h.fan_names[i] ? h.fan_names[i] : "");
  }
}

void sat_from_json(JsonObjectConst o, TrumaHeatInfo &h) {
  std::string key = h.key;
  h = TrumaHeatInfo();
  h.key = key;
  h.source = o["src"] | "";
  h.connected = o["con"] | false;
  h.has = o["has"] | false;
  h.age_s = o["age"] | -1;
  h.status = o["status"] | "";
  h.heat_on = o["on"] | false;
  h.room_target = getf(o, "tgt");
  h.steps = o["stp"] | 0;
  h.room_actual = getf(o, "room");
  h.heat_mode = o["mode"] | 0;
  h.mode_count = 0;
  for (JsonVariantConst m : o["modes"].as<JsonArrayConst>()) {
    if (h.mode_count >= 5) break;
    h.mode_names[h.mode_count++] = intern(m.as<const char *>() ? m.as<const char *>() : "");
  }
  h.running = o["run"] | false;
  h.water = (TrumaWater)(o["wat"] | 0);
  h.water_actual = getf(o, "wat_t");
  h.water_boost = o["boost"] | true;
  h.water_hot = o["hot"] | true;
  h.energy = (TrumaEnergy)(o["en"] | 1);
  h.el_power = o["elw"] | 0;
  h.energy_writable = o["enw"] | true;
  h.energy_style = (HeatEnergyStyle)(o["es"] | 0);
  h.has_el = o["has_el"] | true;
  h.diesel = o["diesel"] | false;
  h.vent_mode = o["vm"] | -1;
  h.vent_level = o["vl"] | 0;
  h.outdoor = getf(o, "out");
  h.fluid = getf(o, "fluid");
  h.battery_v = getf(o, "bat");
  h.error = o["err"] | 0;
  h.err_code = o["ec"] | 0;
  h.err_fam = (const char *)(o["ef"] | "");
  h.busy = o["busy"] | false;
  h.aircon = o["ac"] | false;
  h.has_water = o["hw"] | true;
  h.fan = o["fan"] | 0;
  h.fan_count = 0;
  for (JsonVariantConst f : o["fans"].as<JsonArrayConst>()) {
    if (h.fan_count >= 6) break;
    h.fan_names[h.fan_count++] = intern(f.as<const char *>() ? f.as<const char *>() : "");
  }
}

// ---------------------------------------------------------------- Geraete-Befehl Panel -> Satellit (UDP, JSON)
size_t sat_cmd_seal_json(uint8_t *out, size_t cap, const uint8_t key[16], const std::string &target_ble_mac, uint16_t counter,
                         const std::string &json_in, uint32_t nonce) {
  uint8_t t[6];
  std::string json = json_in;
  if (json.empty() || json.size() > SAT_CMD_JSON_MAX || !mac_bytes(target_ble_mac, t)) return 0;
  size_t len = 13 + json.size();
  if (len == CMD_LEN || len == SAT_CMD_LIGHT_LEN) {   // nie mit den festen Schaltbefehlen verwechseln
    json += ' ';
    len++;
  }
  if (cap < len) return 0;
  out[0] = 0xFF;
  out[1] = 0xFF;
  out[2] = 0x43;   // 'C'
  out[3] = CMD_VER;
  w16(out + 4, counter);
  out[6] = 3;
  out[7] = nonce & 0xFF;
  out[8] = (nonce >> 8) & 0xFF;
  out[9] = (nonce >> 16) & 0xFF;
  out[10] = (nonce >> 24) & 0xFF;
  memcpy(out + 11, json.data(), json.size());
  w16(out + len - 2, crc16(out + 6, len - 8));
  cmd_ctr(out + 6, len - 6, key, t, counter);
  return len;
}

bool sat_cmd_open_json(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &own_ble_mac, std::string &json,
                       uint32_t &nonce) {
  uint8_t t[6];
  if (len < 14 || len > 13 + SAT_CMD_JSON_MAX + 1 || len == CMD_LEN || len == SAT_CMD_LIGHT_LEN) return false;
  if (in[0] != 0xFF || in[1] != 0xFF || in[2] != 0x43 || in[3] != CMD_VER) return false;
  if (!mac_bytes(own_ble_mac, t)) return false;
  uint8_t md[13 + SAT_CMD_JSON_MAX + 1];
  memcpy(md, in, len);
  cmd_ctr(md + 6, len - 6, key, t, r16(md + 4));
  if (crc16(md + 6, len - 8) != r16(md + len - 2)) return false;   // anderes Ziel oder falsches Passwort
  if (md[6] != 3) return false;
  nonce = (uint32_t)md[7] | ((uint32_t)md[8] << 8) | ((uint32_t)md[9] << 16) | ((uint32_t)md[10] << 24);
  json.assign((const char *)md + 11, len - 13);
  return true;
}
