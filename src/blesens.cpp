// Weitere Bluetooth-Geraete – siehe blesens.h und docs/protokolle/blesens.md
#include "app_config.h"
#include "blesens.h"
#if WITH_BLESENS
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <math.h>
#include <mbedtls/aes.h>
#include <mbedtls/ccm.h>
#include <mutex>
#include <string.h>
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t LOST_ADV_MS = 300000, LOST_CONN_MS = 30000, SEARCH_MS = 60000;
// BM2: AES-128-CBC, IV 0 – Schluessel "leagend" FF FE "1882466"
const uint8_t BM2_KEY[16] = {0x6c, 0x65, 0x61, 0x67, 0x65, 0x6e, 0x64, 0xff, 0xfe, 0x31, 0x38, 0x38, 0x32, 0x34, 0x36, 0x36};

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;

struct Dev {
  std::string mac, name;
  uint8_t type = 0, addr_type = 0;
  uint8_t key[16] = {};
  bool has_key = false;
  // Werte (NAN = nicht gemeldet)
  float t = NAN, h = NAN, bat = NAN, volt = NAN, amp = NAN, pw = NAN, ah = NAN, mins = NAN, side = NAN, front = NAN;
  int8_t dir = 0;          // Junctek: 1 laden, -1 entladen, 0 unbekannt
  // Xantrex
  float acin = NAN, acout = NAN, hz = NAN, loadw = NAN, loadpct = NAN, chg = NAN, dis = NAN, soc = NAN;
  int8_t inv_on = -1;      // Wechselrichter laut Einstellung 2A0E Byte 15
  char mode = 0;           // P/S/L/B/F/H
  uint8_t chg_st = 0xFF;
  uint32_t warn = 0;
  int rssi = 0;
  uint32_t ms = 0;
  const char *note = nullptr;
};
std::vector<Dev> s_devs;
std::vector<BleSensView> s_cands;
uint32_t s_search_until = 0;

// Verbindung (Junctek, LevelMate): hoechstens eine
NimBLEClient *s_client = nullptr;
std::string s_conn_mac;
volatile bool s_lost = false;
bool s_up = false;
uint32_t s_next_try = 0;
uint8_t s_fails = 0;
// Junctek-Datenstrom
uint32_t s_jt_num = 0;
bool s_jt_in = false;
// Xantrex: Kennwerte lesen (kein Notify), Wechselrichter schalten
NimBLERemoteCharacteristic *s_xa1 = nullptr, *s_xa2 = nullptr, *s_xaset = nullptr;
uint32_t s_xa_next = 0;
int8_t s_xa_want = -1;

std::string lower(std::string s) {
  for (auto &c : s) c = (char)tolower((unsigned char)c);
  return s;
}
Dev *find(const std::string &mac) {
  for (auto &d : s_devs)
    if (d.mac == mac) return &d;
  return nullptr;
}
bool needs_conn(uint8_t t) { return t == BS_JUNCTEK || t == BS_LEVELMATE || t == BS_XANTREX; }

void save() {
  Preferences p;
  if (!p.begin("blesens", false)) return;
  p.clear();
  p.putUChar("n", (uint8_t)s_devs.size());
  for (size_t i = 0; i < s_devs.size(); i++) {
    char k[4] = {'m', (char)('0' + i), 0};
    p.putString(k, s_devs[i].mac.c_str());
    k[0] = 'n';
    p.putString(k, s_devs[i].name.c_str());
    k[0] = 't';
    p.putUChar(k, s_devs[i].type);
    k[0] = 'a';
    p.putUChar(k, s_devs[i].addr_type);
    if (s_devs[i].has_key) {
      k[0] = 'k';
      p.putBytes(k, s_devs[i].key, 16);
    }
  }
  p.end();
}

// ---------------------------------------------------------------- Werbepakete
float s16le(const uint8_t *p) { return (float)(int16_t)(p[0] | (p[1] << 8)); }
float u16le(const uint8_t *p) { return (float)(uint16_t)(p[0] | (p[1] << 8)); }

// Govee: md = Hersteller-ID (2, LE) + Nutzdaten
bool govee_parse(const std::string &name, const std::string &md, Dev &d) {
  if (md.size() < 3) return false;
  uint16_t mid = (uint8_t)md[0] | ((uint8_t)md[1] << 8);
  const uint8_t *p = (const uint8_t *)md.data() + 2;
  size_t n = md.size() - 2;
  auto packed = [&](const uint8_t *q) {   // 3 Byte gepackt + Batterie (Bit 7 = Fehler)
    uint32_t base = (q[0] << 16) | (q[1] << 8) | q[2];
    bool neg = base & 0x800000;
    uint32_t v = base & 0x7FFFFF;
    if (q[3] & 0x80) return false;
    float t = (int)(v / 1000) / 10.0f;
    d.t = neg ? -t : t;
    d.h = (v % 1000) / 10.0f;
    d.bat = q[3] & 0x7F;
    return d.t >= -40 && d.t <= 100;
  };
  auto hhb = [&](const uint8_t *q) {   // int16 °C/100, uint16 %/100, Batterie
    d.t = s16le(q) / 100.0f;
    d.h = u16le(q + 2) / 100.0f;
    d.bat = q[4];
    return d.t >= -40 && d.t <= 100;
  };
  std::string ln = lower(name);
  if (mid == 0xEC88 && n == 6) return packed(p + 1);   // H5072, H5075
  if (mid == 0xEC88 && (n == 7 || n == 9)) return hhb(p + 1);   // H5074, H5051/H5052/H5071
  if (mid == 0x8801 && n == 9) return hhb(p + 4);   // H5179
  bool gv = ln.rfind("gvh5", 0) == 0 || ln.rfind("govee_h5", 0) == 0 || ln.rfind("gv5", 0) == 0;
  if (gv && (n == 6 || n == 8)) return packed(p + 2);   // H5101, H5102, H5177 …
  return false;
}
bool govee_hint(const std::string &name, const std::string &md) {
  std::string ln = lower(name);
  if (ln.rfind("gvh5", 0) == 0 || ln.rfind("govee_h5", 0) == 0 || ln.rfind("gv5", 0) == 0) return true;
  if (md.size() < 2) return false;
  uint16_t mid = (uint8_t)md[0] | ((uint8_t)md[1] << 8);
  return (mid == 0xEC88 && (md.size() == 8 || md.size() == 9 || md.size() == 11)) || (mid == 0x8801 && md.size() == 11);
}

// Inkbird: Puffer = komplette Herstellerdaten (die "Hersteller-ID" ist schon die Temperatur)
bool inkbird_name(const std::string &ln) {
  return ln == "sps" || ln == "tps" || ln == "ith-11-b" || ln == "ith-13-b" || ln == "ith-21-b" || ln == "ibs-p02b";
}
bool inkbird_parse(const std::string &md, Dev &d) {
  const uint8_t *b = (const uint8_t *)md.data();
  if (md.size() == 9) {
    d.t = s16le(b) / 100.0f;
    uint16_t h = b[2] | (b[3] << 8);
    d.h = (h == 0 || h == 0xFFFF) ? NAN : h / 100.0f;
    d.bat = b[7];
    return true;
  }
  if (md.size() == 18) {
    d.t = s16le(b + 6) / 10.0f;
    uint16_t h = b[8] | (b[9] << 8);
    d.h = h ? h / 10.0f : NAN;
    d.bat = b[10];
    return true;
  }
  return false;
}

// BM2: 14 Byte Nutzdaten + ID = ein AES-Block
bool bm2_parse(const std::string &md, Dev &d) {
  if (md.size() != 16) return false;
  uint8_t out[16];
  mbedtls_aes_context a;
  mbedtls_aes_init(&a);
  mbedtls_aes_setkey_dec(&a, BM2_KEY, 128);
  int r = mbedtls_aes_crypt_ecb(&a, MBEDTLS_AES_DECRYPT, (const uint8_t *)md.data(), out);   // CBC mit IV 0 = ECB
  mbedtls_aes_free(&a);
  if (r) return false;
  float v = ((out[6] << 8) | out[7]) / 100.0f;
  if (v < 6 || v > 20 || out[8] > 100) return false;
  d.volt = v;
  d.bat = out[8];
  return true;
}

// Xiaomi MiBeacon (Dienstdaten 0xFE95). mac: "aa:bb:…" – im Nonce umgedreht.
bool mi_objects(const uint8_t *p, size_t n, Dev &d) {
  bool any = false;
  for (size_t j = 0; j + 3 <= n;) {
    uint16_t ty = p[j] | (p[j + 1] << 8);
    uint8_t len = p[j + 2];
    const uint8_t *v = p + j + 3;
    if (j + 3 + len > n) break;
    switch (ty) {
      case 0x1004: if (len >= 2) { d.t = s16le(v) / 10.0f; any = true; } break;
      case 0x1006: if (len >= 2) { d.h = u16le(v) / 10.0f; any = true; } break;
      case 0x100A: if (len >= 1) { d.bat = v[0]; any = true; } break;
      case 0x100D: if (len >= 4) { d.t = s16le(v) / 10.0f; d.h = u16le(v + 2) / 10.0f; any = true; } break;
      case 0x4801:
      case 0x4C01: if (len >= 4) { float f; memcpy(&f, v, 4); d.t = roundf(f * 100) / 100; any = true; } break;
      case 0x4802:
      case 0x4C02: if (len >= 1) { d.h = v[0]; any = true; } break;
      case 0x4803:
      case 0x4C03: if (len >= 1) { d.bat = v[0]; any = true; } break;
      default: break;
    }
    j += 3 + len;
  }
  return any;
}
bool mi_parse(const std::string &sd, const std::string &mac, Dev &d) {
  const uint8_t *s = (const uint8_t *)sd.data();
  size_t n = sd.size();
  if (n < 5) return false;
  uint16_t fc = s[0] | (s[1] << 8);
  uint8_t ver = fc >> 12;
  if ((fc & 0x80) || ver < 2) return false;
  size_t i = 5;
  if (fc & 0x10) i += 6;
  if (fc & 0x20) {
    if (i >= n) return false;
    uint8_t cap = s[i++];
    if (cap & 0x20) i++;
  }
  if (!(fc & 0x40) || i >= n) return false;   // keine Werte (nur Anmeldung)
  if (!(fc & 0x08)) return mi_objects(s + i, n - i, d);
  if (ver < 4) {
    d.note = "Alte Verschlüsselung (MiBeacon v2/v3) wird nicht unterstützt";
    return false;
  }
  if (!d.has_key) {
    d.note = "Bindkey fehlt";
    return false;
  }
  if (n < i + 7 + 3) return false;
  uint8_t mac_rev[6];
  unsigned m[6];
  if (sscanf(mac.c_str(), "%x:%x:%x:%x:%x:%x", &m[0], &m[1], &m[2], &m[3], &m[4], &m[5]) != 6) return false;
  for (int k = 0; k < 6; k++) mac_rev[k] = (uint8_t)m[5 - k];
  uint8_t nonce[12];
  memcpy(nonce, mac_rev, 6);
  memcpy(nonce + 6, s + 2, 3);
  memcpy(nonce + 9, s + n - 7, 3);
  size_t clen = n - i - 7;
  uint8_t out[32];
  if (clen > sizeof(out)) return false;
  const uint8_t aad = 0x11;
  mbedtls_ccm_context c;
  mbedtls_ccm_init(&c);
  int r = mbedtls_ccm_setkey(&c, MBEDTLS_CIPHER_ID_AES, d.key, 128);
  if (!r) r = mbedtls_ccm_auth_decrypt(&c, clen, nonce, 12, &aad, 1, s + i, out, s + n - 4, 4);
  mbedtls_ccm_free(&c);
  if (r) {
    d.note = "Bindkey passt nicht";
    return false;
  }
  d.note = nullptr;
  return mi_objects(out, clen, d);
}

uint8_t detect(const NimBLEAdvertisedDevice *dev, const std::string &name) {
  std::string ln = lower(name);
  if (dev->haveServiceData() && !dev->getServiceData(NimBLEUUID((uint16_t)0xFE95)).empty()) return BS_XIAOMI;
  if (inkbird_name(ln)) return BS_INKBIRD;
  std::string md = dev->haveManufacturerData() ? dev->getManufacturerData() : std::string();
  if (govee_hint(name, md)) return BS_GOVEE;
  if (ln.find("battery monitor") != std::string::npos || ln == "bm2" || ln.rfind("bm2", 0) == 0) return BS_BM2;
  if (ln.rfind("btg", 0) == 0 || ln.find("junctek") != std::string::npos) return BS_JUNCTEK;
  if (dev->isAdvertisingService(NimBLEUUID((uint16_t)0xAA10)) || ln.find("levelmate") != std::string::npos) return BS_LEVELMATE;
  if (dev->isAdvertisingService(NimBLEUUID((uint16_t)0x1910)) || ln.find("xantrex") != std::string::npos ||
      (name.size() >= 6 && name.rfind("ID", 0) == 0 && isdigit((unsigned char)name[2])))
    return BS_XANTREX;
  return BS_NONE;
}

// ---------------------------------------------------------------- Verbindung (Junctek, LevelMate)
class CCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient *, int) override { s_lost = true; }
};
CCB s_ccb;

void jt_apply(uint8_t tag, uint32_t v, Dev &d) {
  switch (tag) {
    case 0xC0: d.volt = v / 100.0f; break;
    case 0xC1: d.amp = v / 100.0f; break;
    case 0xD1: d.dir = v == 1 ? 1 : -1; break;
    case 0xD2: d.ah = v / 1000.0f; break;
    case 0xD6: d.mins = (float)v; break;
    case 0xD8: d.pw = v / 100.0f; break;
    case 0xD9: d.t = (float)v - 100.0f; break;
    default: return;
  }
  s_ver++;
}
void on_notify(NimBLERemoteCharacteristic *ch, uint8_t *p, size_t n, bool) {
  Lock l;
  Dev *d = find(s_conn_mac);
  if (!d) return;
  d->ms = millis();
  if (d->type == BS_JUNCTEK) {
    for (size_t i = 0; i < n; i++) {
      uint8_t b = p[i];
      if (b == 0xBB) {
        s_jt_in = true;
        s_jt_num = 0;
      } else if (b == 0xEE) {
        s_jt_in = false;
        s_jt_num = 0;
      } else if (!s_jt_in) {
      } else if ((b >> 4) >= 0xA) {
        jt_apply(b, s_jt_num, *d);
        s_jt_num = 0;
      } else if (s_jt_num < 100000000u) {
        s_jt_num = s_jt_num * 100 + (b >> 4) * 10 + (b & 0x0F);
      }
    }
  } else if (d->type == BS_LEVELMATE) {
    const NimBLEUUID &id = ch->getUUID();
    if (n >= 2 && id == NimBLEUUID((uint16_t)0xAA13)) d->side = s16le(p) * 0.25f * 2.54f;   // Viertelzoll -> cm
    else if (n >= 2 && id == NimBLEUUID((uint16_t)0xAA14)) d->front = s16le(p) * 0.25f * 2.54f;
    else if (n >= 4 && id == NimBLEUUID((uint16_t)0xAA20)) memcpy(&d->t, p, 4);
    s_ver++;
  }
}

void drop(uint32_t retry_ms) {
  NimBLEClient *c;
  {
    Lock l;
    c = s_client;
    s_client = nullptr;
    s_up = false;
    s_xa1 = s_xa2 = s_xaset = nullptr;
    s_xa_want = -1;
    s_next_try = millis() + retry_ms;
    s_ver++;
  }
  if (c) {
    if (c->isConnected()) c->disconnect();
    NimBLEDevice::deleteClient(c);
  }
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
std::vector<SatPoint> bs_points() {
  std::vector<SatPoint> r;
  Lock l;
  for (size_t s = 0; s < s_devs.size(); s++) {
    const Dev &d = s_devs[s];
    bool ok = d.ms && millis() - d.ms < (needs_conn(d.type) ? LOST_CONN_MS : LOST_ADV_MS);
    uint8_t base = 1 + s * 8;
    auto add = [&](SatPointKind k, uint8_t idx, const char *what, uint8_t cls, const char *unit, float v) {
      if (isnan(v) && ok) return;   // dieser Wert kommt bei dem Geraet nicht
      SatPoint p;
      p.kind = k;
      p.idx = idx;
      p.id = sat_point_id(k, idx);
      p.name = d.name + " " + tr(what);
      p.cls = cls;
      p.unit = unit;
      p.ok = ok && !isnan(v);
      p.value = v;
      p.age_s = d.ms ? (int32_t)((millis() - d.ms) / 1000) : -1;
      if (!ok) p.status = d.note ? tr(d.note) : tr(TXT_SAT_OFFLINE);
      r.push_back(p);
    };
    switch (d.type) {
      case BS_GOVEE:
      case BS_INKBIRD:
      case BS_XIAOMI:
        add(SP_TEMP, s + 1, "Temperatur", SC_TEMP, "°C", d.t);
        add(SP_ANALOG, base, "Luftfeuchte", SC_HUMIDITY, "%", d.h);
        add(SP_ANALOG, base + 1, "Batterie", SC_LEVEL, "%", d.bat);
        break;
      case BS_BM2:
        add(SP_ANALOG, base, "Spannung", SC_VOLTAGE, "V", d.volt);
        add(SP_ANALOG, base + 1, "Ladestand", SC_LEVEL, "%", d.bat);
        break;
      case BS_JUNCTEK: {
        float sgn = d.dir < 0 ? -1.0f : 1.0f;
        add(SP_ANALOG, base, "Spannung", SC_VOLTAGE, "V", d.volt);
        add(SP_ANALOG, base + 1, "Strom", SC_CURRENT, "A", isnan(d.amp) ? NAN : d.amp * sgn);
        add(SP_ANALOG, base + 2, "Leistung", SC_POWER, "W", isnan(d.pw) ? NAN : d.pw * sgn);
        add(SP_ANALOG, base + 3, "Restkapazität", SC_NONE, "Ah", d.ah);
        add(SP_ANALOG, base + 4, "Restzeit", SC_NONE, "min", d.mins);
        add(SP_TEMP, s + 1, "Temperatur", SC_TEMP, "°C", d.t);
        break;
      }
      case BS_XANTREX: {
        add(SP_ANALOG, base, "AC-Eingang", SC_VOLTAGE, "V", d.acin);
        add(SP_ANALOG, base + 1, "AC-Ausgang", SC_VOLTAGE, "V", d.acout);
        add(SP_ANALOG, base + 2, "Last", SC_POWER, "W", d.loadw);
        add(SP_ANALOG, base + 3, "Auslastung", SC_LEVEL, "%", d.loadpct);
        add(SP_ANALOG, base + 4, "Batterie", SC_VOLTAGE, "V", d.volt);
        add(SP_ANALOG, base + 5, "Ladestrom", SC_CURRENT, "A", d.chg);
        add(SP_ANALOG, base + 6, "Ladestand", SC_LEVEL, "%", d.soc);
        add(SP_ANALOG, base + 7, "Frequenz", SC_NONE, "Hz", d.hz);
        static const char *ph[6] = {"lädt nicht", "Konstantstrom", "Konstantspannung", "Erhaltung", "Ausgleich", "Pause"};
        std::string st;
        switch (d.mode) {
          case 'P': st = tr("Einschalten"); break;
          case 'S': st = tr("Bereitschaft"); break;
          case 'L': st = tr("Netzbetrieb"); break;
          case 'B': st = tr("Batteriebetrieb"); break;
          case 'F': st = tr("Störung"); break;
          case 'H': st = tr("Energiesparen"); break;
          default: break;
        }
        if (d.chg_st < 6 && d.chg_st) st += (st.empty() ? "" : " · ") + std::string(tr(ph[d.chg_st]));
        bool inv = d.inv_on == 1;
        SatPoint sw;
        sw.kind = SP_SWITCH;
        sw.idx = s + 1;
        sw.id = sat_point_id(SP_SWITCH, sw.idx);
        sw.name = d.name + " " + tr("Wechselrichter");
        sw.cls = SC_BINARY;
        sw.ok = ok && d.inv_on >= 0;
        sw.on = inv;
        sw.value = inv ? 1 : 0;
        sw.age_s = d.ms ? (int32_t)((millis() - d.ms) / 1000) : -1;
        sw.status = ok ? st : std::string(tr(TXT_SAT_OFFLINE));
        r.push_back(sw);
        break;
      }
      case BS_LEVELMATE:
        add(SP_ANALOG, base, "Neigung seitlich", SC_NONE, "cm", d.side);
        add(SP_ANALOG, base + 1, "Neigung vorn/hinten", SC_NONE, "cm", d.front);
        add(SP_TEMP, s + 1, "Temperatur", SC_TEMP, "°C", d.t);
        break;
    }
  }
  return r;
}
uint32_t bs_version() { return s_ver; }
bool bs_switch(uint8_t idx, bool on, std::string *err) {
  Lock l;
  size_t s = idx - 1;
  if (idx < 1 || s >= s_devs.size() || s_devs[s].type != BS_XANTREX) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (!s_up || s_conn_mac != s_devs[s].mac || !s_xaset) {
    if (err) *err = tr("Xantrex ist gerade nicht verbunden.");
    return false;
  }
  s_xa_want = on ? 1 : 0;
  return true;
}
const PtExt BS_EXT = {BLESENS_SAT_ID, "Bluetooth", bs_points, bs_version, bs_switch};

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void blesens_begin() {
  Preferences p;
  if (p.begin("blesens", true)) {
    uint8_t n = p.getUChar("n", 0);
    for (uint8_t i = 0; i < n && i < BLESENS_MAX; i++) {
      char k[4] = {'m', (char)('0' + i), 0};
      Dev d;
      d.mac = p.getString(k, "").c_str();
      k[0] = 'n';
      d.name = p.getString(k, "").c_str();
      k[0] = 't';
      d.type = p.getUChar(k, 0);
      k[0] = 'a';
      d.addr_type = p.getUChar(k, 0);
      k[0] = 'k';
      d.has_key = p.getBytes(k, d.key, 16) == 16;
      if (!d.mac.empty() && d.type) s_devs.push_back(d);
    }
    p.end();
  }
  pt_ext_add(&BS_EXT);
}

const char *blesens_type_name(uint8_t t) {
  switch (t) {
    case BS_GOVEE: return "Govee";
    case BS_INKBIRD: return "Inkbird";
    case BS_XIAOMI: return "Xiaomi (MiBeacon)";
    case BS_BM2: return "BM2 Batteriewächter";
    case BS_JUNCTEK: return "Junctek KG-F/KH-F";
    case BS_LEVELMATE: return "LevelMate Pro";
    case BS_XANTREX: return "Xantrex Freedom X";
    default: return "?";
  }
}

std::vector<BleSensView> blesens_list() {
  std::vector<BleSensView> r;
  Lock l;
  for (auto &d : s_devs) {
    BleSensView v;
    v.mac = d.mac;
    v.name = d.name;
    v.type = d.type;
    v.rssi = d.rssi;
    v.has_key = d.has_key;
    bool conn = needs_conn(d.type);
    if (d.note) v.status = tr(d.note);
    else if (d.ms && millis() - d.ms < (conn ? LOST_CONN_MS : LOST_ADV_MS)) v.status = tr("Empfängt");
    else if (conn && s_client && s_conn_mac == d.mac) v.status = tr("Verbinde …");
    else if (conn && !s_conn_mac.empty() && s_conn_mac != d.mac) v.status = tr("Wartet (nur eine Verbindung gleichzeitig)");
    else v.status = tr("Kein Empfang");
    r.push_back(v);
  }
  return r;
}
std::vector<BleSensView> blesens_candidates() { Lock l; return s_cands; }
bool blesens_searching() { Lock l; return s_search_until && (int32_t)(s_search_until - millis()) > 0; }
void blesens_search(bool on) {
  Lock l;
  s_search_until = on ? millis() + SEARCH_MS : 0;
  if (on) s_cands.clear();
  else {
    s_cands.clear();
    s_cands.shrink_to_fit();
  }
  s_ver++;
}
bool blesens_add(const std::string &mac_in, uint8_t type, uint8_t addr_type, const std::string &name) {
  std::string mac = lower(mac_in);
  {
    Lock l;
    if (type < BS_GOVEE || type > BS_XANTREX || mac.size() != 17 || find(mac) || s_devs.size() >= BLESENS_MAX) return false;
    Dev d;
    d.mac = mac;
    d.type = type;
    d.addr_type = addr_type;
    d.name = name.empty() ? std::string(blesens_type_name(type)) : name.substr(0, 24);
    s_devs.push_back(d);
    for (size_t i = 0; i < s_cands.size(); i++)
      if (s_cands[i].mac == mac) {
        s_cands.erase(s_cands.begin() + i);
        break;
      }
    s_ver++;
  }
  save();
  return true;
}
void blesens_remove(const std::string &mac_in) {
  std::string mac = lower(mac_in);
  bool conn;
  {
    Lock l;
    conn = s_conn_mac == mac;
  }
  if (conn) drop(0);
  {
    Lock l;
    for (size_t i = 0; i < s_devs.size(); i++)
      if (s_devs[i].mac == mac) {
        s_devs.erase(s_devs.begin() + i);
        break;
      }
    if (conn) s_conn_mac.clear();
    s_ver++;
  }
  save();
}
bool blesens_set_key(const std::string &mac_in, const std::string &hex) {
  std::string mac = lower(mac_in);
  uint8_t k[16];
  bool clear = hex.empty();
  if (!clear) {
    if (hex.size() != 32) return false;
    for (int i = 0; i < 16; i++) {
      unsigned v;
      if (sscanf(hex.c_str() + 2 * i, "%2x", &v) != 1) return false;
      k[i] = (uint8_t)v;
    }
  }
  {
    Lock l;
    Dev *d = find(mac);
    if (!d || d->type != BS_XIAOMI) return false;
    d->has_key = !clear;
    if (!clear) memcpy(d->key, k, 16);
    d->note = nullptr;
    s_ver++;
  }
  save();
  return true;
}

bool blesens_ble_needed() { Lock l; return !s_devs.empty() || blesens_searching() || s_client; }

bool blesens_on_adv(const NimBLEAdvertisedDevice *dev) {
  std::string mac = lower(dev->getAddress().toString());
  Lock l;
  Dev *d = find(mac);
  if (d) {
    d->rssi = dev->getRSSI();
    d->addr_type = dev->getAddress().getType();
    bool got = false;
    std::string md = dev->haveManufacturerData() ? dev->getManufacturerData() : std::string();
    switch (d->type) {
      case BS_GOVEE: got = govee_parse(dev->haveName() ? dev->getName() : d->name, md, *d); break;
      case BS_INKBIRD: got = inkbird_parse(md, *d); break;
      case BS_BM2: got = bm2_parse(md, *d); break;
      case BS_XIAOMI:
        if (dev->haveServiceData()) {
          std::string sd = dev->getServiceData(NimBLEUUID((uint16_t)0xFE95));
          if (!sd.empty()) got = mi_parse(sd, mac, *d);
        }
        break;
      default: return true;   // Geraete mit Verbindung: nur Adresse/RSSI
    }
    if (got) {
      d->ms = millis();
      if (d->type != BS_XIAOMI) d->note = nullptr;
      s_ver++;
    }
    return true;
  }
  if (!blesens_searching()) return false;
  std::string name = dev->haveName() ? dev->getName() : "";
  uint8_t t = detect(dev, name);
  if (!t) return false;
  for (auto &c : s_cands)
    if (c.mac == mac) {
      c.rssi = dev->getRSSI();
      if (c.name.empty() && !name.empty()) c.name = name;
      return true;
    }
  if (s_cands.size() < 16) {
    BleSensView c;
    c.mac = mac;
    c.name = name;
    c.type = t;
    c.rssi = dev->getRSSI();
    c.addr_type = dev->getAddress().getType();
    s_cands.push_back(c);
    s_ver++;
  }
  return false;   // andere Module duerfen das Paket auch sehen
}

void blesens_scan_wanted(bool &passive, bool &active) {
  Lock l;
  if (!s_devs.empty()) passive = true;
  if (blesens_searching()) active = true;   // Namen kommen in der Scan-Antwort
  for (auto &d : s_devs)
    if (d.type == BS_GOVEE) active = true;   // H5074/H5179 u. a. senden die Werte nur in der Scan-Antwort
}

bool blesens_want_connect() {
  Lock l;
  if (s_client || (int32_t)(millis() - s_next_try) < 0) return false;
  for (auto &d : s_devs)
    if (needs_conn(d.type)) return true;
  return false;
}

void blesens_connect_now() {
  Dev d;
  {
    Lock l;
    const Dev *f = nullptr;
    for (auto &x : s_devs)
      if (needs_conn(x.type)) {
        f = &x;
        break;
      }
    if (!f) return;
    d = *f;
    s_conn_mac = d.mac;
    s_lost = false;
    s_jt_in = false;
  }
  NimBLEClient *c = NimBLEDevice::createClient();
  c->setClientCallbacks(&s_ccb, false);
  c->setConnectTimeout(8000);
  {
    Lock l;
    s_client = c;
  }
  const char *why = nullptr;
  if (!c->connect(NimBLEAddress(d.mac, d.addr_type), true)) why = "nicht erreichbar – App am Handy schließen";
  else if (d.type == BS_JUNCTEK) {
    NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFE0));
    NimBLERemoteCharacteristic *ch = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFE1)) : nullptr;
    if (!ch || !ch->subscribe(true, on_notify, true)) why = "Dienst FFE0 fehlt";
  } else if (d.type == BS_XANTREX) {
    NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0x1910));
    NimBLERemoteCharacteristic *a = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x2A03)) : nullptr;
    NimBLERemoteCharacteristic *b = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x2A04)) : nullptr;
    NimBLERemoteCharacteristic *e = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x2A0E)) : nullptr;
    if (!a || !b) why = "Dienst 1910 fehlt";
    else {
      Lock l;
      s_xa1 = a;
      s_xa2 = b;
      s_xaset = e;
      s_xa_next = 0;
    }
  } else {
    NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xAA10));
    int ok = 0;
    for (uint16_t u : {(uint16_t)0xAA13, (uint16_t)0xAA14, (uint16_t)0xAA20}) {
      NimBLERemoteCharacteristic *ch = svc ? svc->getCharacteristic(NimBLEUUID(u)) : nullptr;
      if (ch && ch->subscribe(true, on_notify, true)) ok++;
    }
    if (!ok) why = "Dienst AA10 fehlt";
  }
  if (why) {
    uint8_t f;
    {
      Lock l;
      f = s_fails < 8 ? ++s_fails : s_fails;
      Dev *x = find(d.mac);
      if (x) x->note = why;
    }
    log_i("BT-Geraet %s: %s", d.mac.c_str(), why);
    drop(f * 15000UL);
    return;
  }
  Lock l;
  s_up = true;
  s_fails = 0;
  Dev *x = find(d.mac);
  if (x) x->note = nullptr;
  s_ver++;
  log_i("BT-Geraet %s verbunden", d.mac.c_str());
}

// Xantrex: Kennwerte lesen bzw. Wechselrichter schalten (laeuft im Bluetooth-Task)
static void xa_poll() {
  NimBLERemoteCharacteristic *a, *b, *e;
  int8_t want;
  {
    Lock l;
    a = s_xa1;
    b = s_xa2;
    e = s_xaset;
    want = s_xa_want;
    s_xa_want = -1;
    if (!a || (want < 0 && (int32_t)(millis() - s_xa_next) < 0)) return;
    s_xa_next = millis() + 3000;
  }
  if (want >= 0 && e) {   // Einstellungsblock lesen, Byte 15 setzen, ganz zurueckschreiben
    std::string v = e->readValue();
    if (v.size() >= 16) {
      v[15] = want ? 1 : 0;
      bool ok = e->writeValue((const uint8_t *)v.data(), v.size(), true);
      log_i("Xantrex: Wechselrichter %s %s", want ? "ein" : "aus", ok ? "ok" : "abgelehnt");
    }
  }
  std::string s1 = a->readValue(), s2 = b->readValue(), s3 = e ? std::string(e->readValue()) : std::string();
  Lock l;
  Dev *d = find(s_conn_mac);
  if (!d) return;
  auto w = [](const std::string &s, int o) { return (float)((uint8_t)s[o] | ((uint8_t)s[o + 1] << 8)); };
  if (s1.size() >= 20) {
    d->acin = w(s1, 0) / 10;
    d->hz = w(s1, 6) / 10;
    d->acout = w(s1, 4) / 10;
    d->loadw = w(s1, 10);
    d->loadpct = w(s1, 12);
    d->volt = w(s1, 16) / 100;
    d->chg = w(s1, 18);
    d->ms = millis();
  }
  if (s2.size() >= 20) {
    d->soc = w(s2, 0);
    d->dis = w(s2, 8);
    d->chg_st = (uint8_t)s2[12];
    d->warn = (uint8_t)s2[15] | ((uint8_t)s2[16] << 8) | ((uint8_t)s2[17] << 16) | ((uint32_t)(uint8_t)s2[18] << 24);
    d->mode = s2[19];
  }
  if (s3.size() >= 16) d->inv_on = s3[15] ? 1 : 0;
  s_ver++;
}

void blesens_ble_loop() {
  bool lost, gone, up;
  {
    Lock l;
    if (!s_client) return;
    lost = s_lost;
    gone = !find(s_conn_mac);
    up = s_up;
  }
  if (lost || gone) {
    drop(gone ? 0 : 5000);
    return;
  }
  if (up) xa_poll();
}

#endif
