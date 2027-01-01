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
#include "dbglog.h"
#include "level.h"

namespace {

// Werte gelten so lange als aktuell; Geraete mit Verbindung kommen reihum dran, deshalb grosszuegig
const uint32_t LOST_ADV_MS = 300000, LOST_CONN_MS = 300000, SEARCH_MS = 60000;
const uint32_t SHORT_EVERY_MS = 120000;  // Kurzverbindung (Batteriewaechter): so oft lesen (selten: jeder Aufbau haelt den Scan an)
const uint32_t SLICE_MS = 60000;         // Dauerverbindung: so lange, wenn ein anderes Geraet wartet
const uint32_t SLICE_LEVEL_MS = 300000;  // ... beim Sensor der Wasserwaage
const uint32_t SLICE_MIN_MS = 15000;     // mindestens so lange, bevor eine Kurzverbindung dazwischen darf
const uint32_t TILT_FRESH_MS = 15000;    // Wasserwaage: so alt darf die Neigung sein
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
  float hgt[4] = {NAN, NAN, NAN, NAN};   // HY-Kreisel: Ausgleich je Ecke (cm)
  float kg = NAN, wheel = NAN;           // HY-Waage
  float raw[4] = {NAN, NAN, NAN, NAN};   // HY-Reifendruck: Rohwerte (Spannung, Druck, Temperatur, Beschleunigung)
  float acc[3] = {NAN, NAN, NAN};        // WitMotion: Beschleunigung in g (geglaettet)
  // Reihum verbinden: naechste Kurzabfrage, Sperre nach Fehlern, letzte Runde
  uint32_t due = 0, retry_at = 0, turn = 0;
  uint8_t fails = 0;
  // Debug-Log: letzte Rohdaten (nur bei eingeschaltetem Debug-Log gefuellt)
  std::string raw_last;
  uint32_t raw_ms = 0;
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
// Junctek-Datenstrom
uint32_t s_jt_num = 0;
bool s_jt_in = false;
// Xantrex: Kennwerte lesen (kein Notify), Wechselrichter schalten
NimBLERemoteCharacteristic *s_xa1 = nullptr, *s_xa2 = nullptr, *s_xaset = nullptr;
uint32_t s_xa_next = 0;
int8_t s_xa_want = -1;
// SkyRC: Echtzeitwerte lesen (FFF2). HY: Notify auf FFF3, jeder Bericht wird bestaetigt.
NimBLERemoteCharacteristic *s_rd = nullptr, *s_hy = nullptr;
uint32_t s_rd_next = 0;
uint8_t s_hy_buf[64];
size_t s_hy_n = 0;
int16_t s_hy_ack = -1;
uint32_t s_conn_since = 0;   // seit wann die aktuelle Verbindung steht
bool s_short_done = false;   // Kurzverbindung hat gelesen

std::string lower(std::string s) {
  for (auto &c : s) c = (char)tolower((unsigned char)c);
  return s;
}
Dev *find(const std::string &mac) {
  for (auto &d : s_devs)
    if (d.mac == mac) return &d;
  return nullptr;
}
bool needs_conn(uint8_t t) {
  return t == BS_JUNCTEK || t == BS_LEVELMATE || t == BS_XANTREX || t == BS_SKYRC_LEVEL || t == BS_SKYRC_BATT ||
         t == BS_HY_LEVEL || t == BS_HY_SCALE || t == BS_WITMOTION;
}
bool short_conn(uint8_t t) { return t == BS_SKYRC_BATT; }   // verbinden, lesen, trennen
bool unclear(uint8_t t) { return t >= BS_SKYRC_LEVEL; }      // Protokoll nur aus der App/Doku – Rohdaten ins Debug-Log

// Debug-Log (nur wenn eingeschaltet): Rohdaten, bei Aenderung hoechstens alle 2 s, sonst jede Minute
void raw_log(Dev &d, const char *what, const uint8_t *p, size_t n) {
  if (!dbglog_on() || !n) return;
  uint32_t now = millis();
  std::string cur((const char *)p, n);
  if (d.raw_ms && (now - d.raw_ms < 2000 || (cur == d.raw_last && now - d.raw_ms < 60000))) return;
  d.raw_last = cur;
  d.raw_ms = now;
  char hx[3 * 48 + 1];
  size_t k = 0;
  for (size_t i = 0; i < n && i < 48; i++) k += snprintf(hx + k, sizeof(hx) - k, "%02X ", p[i]);
  log_w("BT-Geraet %s [%s] %s %s, %u Byte: %s", d.name.c_str(), d.mac.c_str(), blesens_type_name(d.type), what,
        (unsigned)n, hx);
}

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
float s16be(const uint8_t *p) { return (float)(int16_t)((p[0] << 8) | p[1]); }
float u16be(const uint8_t *p) { return (float)(uint16_t)((p[0] << 8) | p[1]); }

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
  // HY (Berger Smart): Firmenkennung 0x02FC, Produkt 0x0101 Waage, 0x0102 Kreisel
  if (md.size() >= 4 && (uint8_t)md[0] == 0xFC && (uint8_t)md[1] == 0x02) {
    uint16_t pid = (uint8_t)md[2] | ((uint8_t)md[3] << 8);
    if (pid == 0x0102) return BS_HY_LEVEL;
    if (pid == 0x0101) return BS_HY_SCALE;
    if (pid == 0x0301 && md.size() >= 23) return BS_HY_TPMS;
  }
  if (ln == "rvleveler" || ln.rfind("hy_easylevel", 0) == 0) return BS_HY_LEVEL;
  if (ln.rfind("berger smart scale", 0) == 0 || ln.rfind("hy_pressure_dev", 0) == 0 || ln == "nb-d") return BS_HY_SCALE;
  if (ln.rfind("rvlevel", 0) == 0 || ln.rfind("rvbalance", 0) == 0) return BS_SKYRC_LEVEL;
  if (ln.rfind("wt901ble", 0) == 0 || ln.rfind("wt9011", 0) == 0) return BS_WITMOTION;   // WT901BLE67/68
  if (ln.rfind("batterysense", 0) == 0 || ln.rfind("batmonitor", 0) == 0 || ln.rfind("bvm02", 0) == 0 ||
      ln.rfind("bvm48", 0) == 0 || ln.rfind("carcell", 0) == 0)
    return BS_SKYRC_BATT;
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
// HY: Rahmen AA 55 Befehl Laenge Daten Summe 0D (Summe = Bytes davor & 0xFF). Bericht = Befehl 01.
void hy_frame(Dev &d, uint8_t cmd, const uint8_t *q, uint8_t n) {
  if (cmd != 0x01) return;
  uint8_t bars;
  if (d.type == BS_HY_LEVEL && n >= 14) {
    d.side = s16be(q) / 100.0f;
    d.front = s16be(q + 2) / 100.0f;
    for (int k = 0; k < 4; k++) d.hgt[k] = s16be(q + 4 + 2 * k) / 10.0f;
    bars = q[12];
    d.t = (float)(int8_t)q[13];
  } else if (d.type == BS_HY_SCALE && n >= 7) {
    bars = q[0];
    d.wheel = q[2];
    d.kg = u16be(q + 3);
  } else {
    return;
  }
  d.bat = bars <= 4 ? bars * 25.0f : 100.0f;   // 0..4 Balken, 5 laedt, 6 voll
  s_hy_ack = cmd;
  s_ver++;
}
void hy_parse(Dev &d) {
  while (s_hy_n >= 6) {
    size_t st = 0;
    while (st + 1 < s_hy_n && !(s_hy_buf[st] == 0xAA && s_hy_buf[st + 1] == 0x55)) st++;
    if (st) {
      memmove(s_hy_buf, s_hy_buf + st, s_hy_n - st);
      s_hy_n -= st;
    }
    if (s_hy_n < 6) return;
    size_t len = s_hy_buf[3], tot = 4 + len + 2, used = 2;
    if (tot <= sizeof(s_hy_buf)) {
      if (s_hy_n < tot) return;   // Rest kommt im naechsten Paket
      uint8_t sum = 0;
      for (size_t k = 0; k < 4 + len; k++) sum += s_hy_buf[k];
      if (sum == s_hy_buf[4 + len] && s_hy_buf[5 + len] == 0x0D) {
        hy_frame(d, s_hy_buf[2], s_hy_buf + 4, (uint8_t)len);
        used = tot;
      }
    }
    memmove(s_hy_buf, s_hy_buf + used, s_hy_n - used);
    s_hy_n -= used;
  }
}

// WitMotion: 20-Byte-Paket 55 61, int16 LE: [2..7] Beschleunigung x/y/z (/32768*16 g), [8..13] Drehrate,
// [14..19] Winkel Roll/Pitch/Yaw (/32768*180 °). Keine Pruefsumme; eine Benachrichtigung kann mehrere Pakete oder ein
// halbes enthalten -> puffern und an 55 61 ausrichten. Andere Pakete (55 71 = Registerantwort) werden uebersprungen.
void wit_parse(Dev &d) {
  while (s_hy_n >= 20) {
    size_t st = 0;
    while (st + 1 < s_hy_n && !(s_hy_buf[st] == 0x55 && (s_hy_buf[st + 1] == 0x61 || s_hy_buf[st + 1] == 0x71))) st++;
    if (st) {
      memmove(s_hy_buf, s_hy_buf + st, s_hy_n - st);
      s_hy_n -= st;
    }
    if (s_hy_n < 20) return;
    const uint8_t *q = s_hy_buf;
    if (q[1] == 0x61) {
      float g[3], n2 = 0;
      for (int k = 0; k < 3; k++) {
        g[k] = s16le(q + 2 + 2 * k) / 32768.0f * 16.0f;
        n2 += g[k] * g[k];
      }
      float roll = s16le(q + 14) / 32768.0f * 180.0f, pitch = s16le(q + 16) / 32768.0f * 180.0f;
      if (n2 > 0.25f && n2 < 2.25f) {   // 0,5..1,5 g: sonst gerade bewegt oder Unsinn
        // leicht glaetten (10 Meldungen je Sekunde), damit die Anzeige ruhig steht
        for (int k = 0; k < 3; k++) d.acc[k] = isnan(d.acc[k]) ? g[k] : d.acc[k] * 0.8f + g[k] * 0.2f;
        d.side = roll;
        d.front = pitch;
        d.ms = millis();
        s_ver++;
      }
    }
    memmove(s_hy_buf, s_hy_buf + 20, s_hy_n - 20);
    s_hy_n -= 20;
  }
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
  } else if (d->type == BS_HY_LEVEL || d->type == BS_HY_SCALE) {
    raw_log(*d, "FFF3", p, n);
    for (size_t i = 0; i < n; i++) {
      if (s_hy_n >= sizeof(s_hy_buf)) s_hy_n = 0;
      s_hy_buf[s_hy_n++] = p[i];
    }
    hy_parse(*d);
  } else if (d->type == BS_WITMOTION) {
    raw_log(*d, "FFE4", p, n);
    for (size_t i = 0; i < n; i++) {
      if (s_hy_n >= sizeof(s_hy_buf)) s_hy_n = 0;
      s_hy_buf[s_hy_n++] = p[i];
    }
    wit_parse(*d);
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
    s_rd = s_hy = nullptr;
    s_hy_n = 0;
    s_hy_ack = -1;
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
      case BS_SKYRC_LEVEL:
      case BS_HY_LEVEL: {
        add(SP_ANALOG, base, "Neigung seitlich", SC_NONE, "°", d.side);
        add(SP_ANALOG, base + 1, "Neigung vorn/hinten", SC_NONE, "°", d.front);
        add(SP_ANALOG, base + 2, "Batterie", SC_LEVEL, "%", d.bat);
        if (d.type != BS_HY_LEVEL) break;
        static const char *pos[4] = {"Ausgleich vorne links", "Ausgleich vorne rechts", "Ausgleich hinten links",
                                     "Ausgleich hinten rechts"};
        for (int k = 0; k < 4; k++) add(SP_ANALOG, base + 3 + k, pos[k], SC_NONE, "cm", d.hgt[k]);
        add(SP_TEMP, s + 1, "Temperatur", SC_TEMP, "°C", d.t);
        break;
      }
      case BS_WITMOTION:
        add(SP_ANALOG, base, "Neigung seitlich", SC_NONE, "°", d.side);
        add(SP_ANALOG, base + 1, "Neigung vorn/hinten", SC_NONE, "°", d.front);
        break;
      case BS_SKYRC_BATT:
        add(SP_ANALOG, base, "Spannung", SC_VOLTAGE, "V", d.volt);
        add(SP_TEMP, s + 1, "Temperatur", SC_TEMP, "°C", d.t);
        break;
      case BS_HY_TPMS:   // Umrechnung unbekannt: Rohwerte, bis ein Mitschnitt sie klaert
        add(SP_ANALOG, base, "Spannung (roh)", SC_NONE, "", d.raw[0]);
        add(SP_ANALOG, base + 1, "Druck (roh)", SC_NONE, "", d.raw[1]);
        add(SP_ANALOG, base + 2, "Temperatur (roh)", SC_NONE, "", d.raw[2]);
        add(SP_ANALOG, base + 3, "Beschleunigung (roh)", SC_NONE, "", d.raw[3]);
        break;
      case BS_HY_SCALE:
        add(SP_ANALOG, base, "Gewicht", SC_NONE, "kg", d.kg);
        add(SP_ANALOG, base + 1, "Rad", SC_NONE, "", d.wheel);
        add(SP_ANALOG, base + 2, "Batterie", SC_LEVEL, "%", d.bat);
        break;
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
    case BS_SKYRC_LEVEL: return "SkyRC Wasserwaage";
    case BS_SKYRC_BATT: return "SkyRC Batteriewächter";
    case BS_HY_LEVEL: return "Berger/HY Nivellier-Kreisel";
    case BS_HY_SCALE: return "Berger/HY Achslast-Waage";
    case BS_HY_TPMS: return "Berger/HY Reifendruck (roh)";
    case BS_WITMOTION: return "WitMotion Neigungssensor";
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
    else if (conn && s_client && s_conn_mac != d.mac) v.status = tr("Wartet (nur eine Verbindung gleichzeitig, reihum)");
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
    if (type < BS_GOVEE || type > BS_LAST || mac.size() != 17 || find(mac) || s_devs.size() >= BLESENS_MAX) return false;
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
      case BS_HY_TPMS: {   // Firmenkennung 0x02FC, Produkt 0x0301: [16..17] Spannung, [18..19] Druck, [20] Temperatur, [21..22] Beschl.
        const uint8_t *q = (const uint8_t *)md.data();
        raw_log(*d, "Werbung", q, md.size());
        if (md.size() >= 23 && q[0] == 0xFC && q[1] == 0x02 && q[2] == 0x01 && q[3] == 0x03) {
          d->raw[0] = u16be(q + 16);
          d->raw[1] = u16be(q + 18);
          d->raw[2] = q[20];
          d->raw[3] = u16be(q + 21);
          got = true;
        }
        break;
      }
      default:   // Geraete mit Verbindung: nur Adresse/RSSI (unklare: Werbepaket ins Debug-Log)
        if (unclear(d->type) && !md.empty()) raw_log(*d, "Werbung", (const uint8_t *)md.data(), md.size());
        return true;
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

// Naechstes Geraet fuer die (einzige) Verbindung: faellige Kurzabfragen zuerst, sonst das Geraet mit Dauerverbindung,
// das am laengsten nicht dran war. Geraete nach Fehlern warten ihre Sperre ab.
static Dev *pick_next(uint32_t now) {
  Dev *best = nullptr;
  for (auto &d : s_devs)
    if (short_conn(d.type) && (int32_t)(now - d.due) >= 0 && (int32_t)(now - d.retry_at) >= 0 &&
        (!best || (int32_t)(d.due - best->due) < 0))
      best = &d;
  if (best) return best;
  for (auto &d : s_devs)
    if (needs_conn(d.type) && !short_conn(d.type) && (int32_t)(now - d.retry_at) >= 0 &&
        (!best || (int32_t)(d.turn - best->turn) < 0))
      best = &d;
  return best;
}

// Wartet ein anderes Geraet? 1 = faellige Kurzabfrage, 2 = anderes Geraet mit Dauerverbindung, 0 = keins
static int others_waiting(uint32_t now, const std::string &cur) {
  int w = 0;
  for (auto &d : s_devs) {
    if (d.mac == cur || !needs_conn(d.type) || (int32_t)(now - d.retry_at) < 0) continue;
    if (short_conn(d.type)) {
      if ((int32_t)(now - d.due) >= 0) return 1;
    } else {
      w = 2;
    }
  }
  return w;
}

static bool is_level_src(const std::string &mac) {
#if WITH_LEVEL
  LevelCfg c = level_cfg();
  return c.on && c.src == BLESENS_KEY_PREFIX + mac;
#else
  (void)mac;
  return false;
#endif
}

#ifndef CONFIG_BT_NIMBLE_MAX_CONNECTIONS
#define CONFIG_BT_NIMBLE_MAX_CONNECTIONS 3
#endif

bool blesens_want_connect() {
  Lock l;
  if (s_client || (int32_t)(millis() - s_next_try) < 0) return false;
  if (!pick_next(millis())) return false;
  // Einen Platz frei lassen: Powerstations, Akkus (BMS) und Victron verbinden sich kurz zwischendurch
  if ((int)NimBLEDevice::getConnectedClients().size() >= CONFIG_BT_NIMBLE_MAX_CONNECTIONS - 1) {
    s_next_try = millis() + 10000;
    return false;
  }
  return true;
}

void blesens_connect_now() {
  Dev d;
  {
    Lock l;
    Dev *f = pick_next(millis());
    if (!f) return;
    f->turn = millis();
    d = *f;
    s_conn_mac = d.mac;
    s_lost = false;
    s_jt_in = false;
    s_short_done = false;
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
  } else if (d.type == BS_SKYRC_LEVEL || d.type == BS_SKYRC_BATT) {
    NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
    NimBLERemoteCharacteristic *ch = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF2)) : nullptr;
    if (!ch) why = "Dienst FFF0 fehlt";
    else {
      Lock l;
      s_rd = ch;
      s_rd_next = 0;
    }
  } else if (d.type == BS_HY_LEVEL || d.type == BS_HY_SCALE) {
    NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
    NimBLERemoteCharacteristic *ch = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF3)) : nullptr;
    if (!ch || !(ch->subscribe(true, on_notify, true) || ch->subscribe(false, on_notify, true))) why = "Dienst FFF0 fehlt";
    else {
      Lock l;
      s_hy = ch;
      s_hy_n = 0;
      s_hy_ack = -1;
    }
  } else if (d.type == BS_WITMOTION) {   // sendet von selbst (10 Hz), wir schicken nichts
    {
      Lock l;
      s_hy_n = 0;
    }
    NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFE5));
    NimBLERemoteCharacteristic *ch = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFE4)) : nullptr;
    if (!ch || !(ch->subscribe(true, on_notify, true) || ch->subscribe(false, on_notify, true))) why = "Dienst FFE5 fehlt";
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
    {
      Lock l;
      Dev *x = find(d.mac);
      if (x) {
        x->note = why;
        if (x->fails < 8) x->fails++;
        x->retry_at = millis() + x->fails * 15000UL;   // dieses Geraet sperren, die anderen sind sofort dran
        if (short_conn(x->type)) x->due = x->retry_at;
      }
    }
    log_i("BT-Geraet %s: %s", d.mac.c_str(), why);
    drop(2000);
    return;
  }
  Lock l;
  s_up = true;
  s_conn_since = millis();
  Dev *x = find(d.mac);
  if (x) {
    x->note = nullptr;
    x->fails = 0;
  }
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

// SkyRC: Echtzeitwerte lesen (Wasserwaage jede Sekunde, Batteriewaechter alle 5 s)
static void rd_poll() {
  NimBLERemoteCharacteristic *ch;
  uint8_t type;
  {
    Lock l;
    ch = s_rd;
    Dev *d = find(s_conn_mac);
    if (!ch || !d || (int32_t)(millis() - s_rd_next) < 0) return;
    type = d->type;
    s_rd_next = millis() + (type == BS_SKYRC_LEVEL ? 1000 : 5000);
  }
  std::string v = ch->readValue();
  const uint8_t *p = (const uint8_t *)v.data();
  Lock l;
  Dev *d = find(s_conn_mac);
  if (!d || d->type != type) return;
  raw_log(*d, "FFF2", p, v.size());
  if (type == BS_SKYRC_LEVEL && v.size() >= 7) {
    // [0] 1 = bergauf, [1..2] Laengsneigung, [3] 1 = nach links, [4..5] Querneigung (je 1/100 Grad, App zeigt 1/10), [6] Akku %
    float fr = (int)(u16be(p + 1) / 10) / 10.0f, sd = (int)(u16be(p + 4) / 10) / 10.0f;
    d->front = p[0] == 1 ? fr : -fr;
    d->side = p[3] == 1 ? -sd : sd;
    d->bat = p[6] > 100 ? 100 : p[6];
  } else if (type == BS_SKYRC_BATT && v.size() >= 3) {
    d->volt = u16be(p) / 100.0f;   // [0..1] Spannung /100 V, [2] Temperatur (0x80 = keine), [3] 24-V-System
    d->t = p[2] == 0x80 ? NAN : (float)(int8_t)p[2];
    s_short_done = true;
  } else {
    return;
  }
  d->ms = millis();
  s_ver++;
}

// HY: jeden Bericht bestaetigen (gleicher Befehl, Daten 00) – nicht aus dem Notify-Rueckruf heraus schreiben
static void hy_ack() {
  NimBLERemoteCharacteristic *ch;
  int16_t cmd;
  {
    Lock l;
    ch = s_hy;
    cmd = s_hy_ack;
    s_hy_ack = -1;
  }
  if (!ch || cmd < 0) return;
  uint8_t f[7] = {0xAA, 0x55, (uint8_t)cmd, 0x01, 0x00, 0x00, 0x0D};
  for (int k = 0; k < 5; k++) f[5] += f[k];
  ch->writeValue(f, sizeof(f), !ch->canWriteNoResponse());
}

bool blesens_tilt(const std::string &mac_in, float &front, float &side, int32_t *age_s) {
  std::string mac = lower(mac_in);
  Lock l;
  Dev *d = find(mac);
  if (!d || !blesens_is_tilt_type(d->type) || !d->ms || millis() - d->ms > TILT_FRESH_MS) return false;
  if (isnan(d->front) || isnan(d->side)) return false;
  front = d->front;
  side = d->side;
  if (age_s) *age_s = (int32_t)((millis() - d->ms) / 1000);
  return true;
}

bool blesens_accel(const std::string &mac_in, float *g, int32_t *age_s) {
  std::string mac = lower(mac_in);
  Lock l;
  Dev *d = find(mac);
  if (!d || d->type != BS_WITMOTION || !d->ms || millis() - d->ms > TILT_FRESH_MS) return false;
  if (isnan(d->acc[0]) || isnan(d->acc[1]) || isnan(d->acc[2])) return false;
  for (int k = 0; k < 3; k++) g[k] = d->acc[k];
  if (age_s) *age_s = (int32_t)((millis() - d->ms) / 1000);
  return true;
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
  if (!up) return;
  xa_poll();
  rd_poll();
  hy_ack();
  // Reihum: Kurzverbindung nach dem Lesen trennen; Dauerverbindung abgeben, wenn ein anderes Geraet wartet
  std::string mac;
  uint8_t type = 0;
  {
    Lock l;
    Dev *d = find(s_conn_mac);
    if (!d) return;
    mac = d->mac;
    type = d->type;
  }
  bool lvl = !short_conn(type) && is_level_src(mac);   // ausserhalb der Sperre (level.cpp fragt blesens ab)
  bool sw = false;
  {
    Lock l;
    Dev *d = find(mac);
    if (!d) return;
    uint32_t now = millis(), held = now - s_conn_since;
    if (short_conn(type)) {
      if (s_short_done || held > 20000) {
        d->due = now + SHORT_EVERY_MS;
        sw = true;
      }
    } else {
      int w = others_waiting(now, mac);
      uint32_t slice = lvl ? SLICE_LEVEL_MS : SLICE_MS;   // Wasserwaagen-Sensor: auch Kurzabfragen warten
      sw = (w == 1 && held > (lvl ? slice : SLICE_MIN_MS)) || (w == 2 && held > slice);
    }
  }
  if (sw) drop(300);
}

#endif
