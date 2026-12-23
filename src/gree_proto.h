// Gree-Klimaanlagen im WLAN: Rahmen bauen, lesen und auswerten (UDP 7000). Beschreibung: docs/protokolle/gree_wlan.md
// Ohne Arduino und Netzwerk, damit sich der Teil am PC testen laesst (tools/test_gree.cpp). AES (ECB)
// liefert das Panel mit mbedTLS (gree.cpp), der Test mit OpenSSL; GCM ist hier darauf aufgesetzt: so braucht es die
// GCM-Hardware nicht, und die Rechnung laesst sich am PC pruefen.
//
// Aussen JSON {"t":"pack","i":…,"cid":"app","tcid":"<mac>","uid":0,"pack":"<base64>"[,"tag":"<base64>"]}, innen (pack)
// verschluesseltes JSON. Verschluesselung 1 = AES-128-ECB mit PKCS#7, 2 = AES-128-GCM (dann mit "tag").
// Suche und Schluesseltausch ("bind") laufen mit einem festen Schluessel, alles danach mit dem des Geraets.
#pragma once
#include <ArduinoJson.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>

// n = Vielfaches von 16
bool gree_aes_ecb(bool enc, const uint8_t key[16], const uint8_t *in, uint8_t *out, size_t n);
static const char GREE_KEY1[] = "a3K8Bx%2r8Y7#xDh";
static const char GREE_KEY2[] = "{yxAHAY_Lm6pbC/<";
static const uint8_t GREE_IV[12] = {0x54, 0x40, 0x78, 0x44, 0x49, 0x67, 0x5a, 0x51, 0x6c, 0x5e, 0x63, 0x13};
static const char GREE_AAD[] = "qualcomm-test";
static const char GREE_SCAN[] = "{\"t\":\"scan\"}";
static const uint16_t GREE_PORT = 7000;
static const int GREE_TURBO = 6;   // GreeCmd.fan

// AES-128-GCM mit 12-Byte-IV. tag: beim Verschluesseln Ausgabe, beim Entschluesseln Eingabe (false, wenn er nicht passt)
static inline void gree_ghash(uint8_t y[16], const uint8_t h[16], const uint8_t *d, size_t n) {
  for (size_t o = 0; o < n; o += 16) {
    for (size_t i = 0; i < 16 && o + i < n; i++) y[i] ^= d[o + i];
    uint8_t z[16] = {0}, v[16];
    memcpy(v, h, 16);
    for (int b = 0; b < 128; b++) {
      if (y[b / 8] & (0x80 >> (b % 8)))
        for (int i = 0; i < 16; i++) z[i] ^= v[i];
      bool lsb = v[15] & 1;
      for (int i = 15; i > 0; i--) v[i] = (uint8_t)(v[i] >> 1 | v[i - 1] << 7);
      v[0] >>= 1;
      if (lsb) v[0] ^= 0xE1;
    }
    memcpy(y, z, 16);
  }
}

static inline bool gree_aes_gcm(bool enc, const uint8_t key[16], const uint8_t iv[12], const uint8_t *aad, size_t aad_n,
                                const uint8_t *in, uint8_t *out, size_t n, uint8_t tag[16]) {
  uint8_t h[16] = {0}, ctr[16] = {0}, ks[16], y[16] = {0}, len[16] = {0}, t[16];
  if (!gree_aes_ecb(true, key, h, h, 16)) return false;
  memcpy(ctr, iv, 12);
  ctr[15] = 1;
  if (!gree_aes_ecb(true, key, ctr, t, 16)) return false;   // Maske fuer den Tag
  gree_ghash(y, h, aad, aad_n);
  if (!enc) gree_ghash(y, h, in, n);
  for (size_t o = 0; o < n; o += 16) {
    for (int i = 15; i >= 12 && !++ctr[i]; i--) {}
    if (!gree_aes_ecb(true, key, ctr, ks, 16)) return false;
    for (size_t i = 0; i < 16 && o + i < n; i++) out[o + i] = in[o + i] ^ ks[i];
  }
  if (enc) gree_ghash(y, h, out, n);
  for (int i = 0; i < 8; i++) {
    len[7 - i] = (uint8_t)((uint64_t)aad_n * 8 >> (8 * i));
    len[15 - i] = (uint8_t)((uint64_t)n * 8 >> (8 * i));
  }
  gree_ghash(y, h, len, 16);
  uint8_t diff = 0;
  for (int i = 0; i < 16; i++) {
    t[i] ^= y[i];
    if (enc) tag[i] = t[i];
    else diff |= t[i] ^ tag[i];
  }
  return diff == 0;
}

static inline std::string gree_b64enc(const std::string &s) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  for (size_t i = 0; i < s.size(); i += 3) {
    uint32_t v = (uint32_t)(uint8_t)s[i] << 16;
    if (i + 1 < s.size()) v |= (uint32_t)(uint8_t)s[i + 1] << 8;
    if (i + 2 < s.size()) v |= (uint8_t)s[i + 2];
    o += T[v >> 18 & 63];
    o += T[v >> 12 & 63];
    o += i + 1 < s.size() ? T[v >> 6 & 63] : '=';
    o += i + 2 < s.size() ? T[v & 63] : '=';
  }
  return o;
}

static inline bool gree_b64dec(const char *s, std::string &o) {
  o.clear();
  uint32_t v = 0;
  int bits = 0;
  for (; *s && *s != '='; s++) {
    int c = *s >= 'A' && *s <= 'Z' ? *s - 'A' : *s >= 'a' && *s <= 'z' ? *s - 'a' + 26 : *s >= '0' && *s <= '9' ? *s - '0' + 52
            : *s == '+' ? 62 : *s == '/' ? 63 : -1;
    if (c < 0) return false;
    v = (v << 6 | (uint32_t)c) & 0xFFFFFF;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      o += (char)(v >> bits & 0xFF);
    }
  }
  return true;
}

// Fertiges Telegramm aus dem inneren JSON; key leer = fester Schluessel (nur "bind"). "" = Fehler
static inline std::string gree_wrap(const std::string &inner, const std::string &mac, int ver, const std::string &key) {
  const char *k = key.empty() ? (ver == 2 ? GREE_KEY2 : GREE_KEY1) : key.c_str();
  if (strlen(k) != 16) return "";
  std::string c, tag;
  if (ver == 2) {
    uint8_t t[16];
    c.resize(inner.size());
    if (!gree_aes_gcm(true, (const uint8_t *)k, GREE_IV, (const uint8_t *)GREE_AAD, sizeof(GREE_AAD) - 1,
                      (const uint8_t *)inner.data(), (uint8_t *)&c[0], inner.size(), t))
      return "";
    tag.assign((const char *)t, 16);
  } else {
    std::string p = inner;
    size_t pad = 16 - p.size() % 16;
    p.append(pad, (char)pad);
    c.resize(p.size());
    if (!gree_aes_ecb(true, (const uint8_t *)k, (const uint8_t *)p.data(), (uint8_t *)&c[0], p.size())) return "";
  }
  JsonDocument d;
  d["cid"] = "app";
  d["i"] = key.empty() ? 1 : 0;
  d["t"] = "pack";
  d["uid"] = 0;
  d["tcid"] = mac;
  d["pack"] = gree_b64enc(c);
  if (ver == 2) d["tag"] = gree_b64enc(tag);
  std::string o;
  serializeJson(d, o);
  return o;
}

// Empfangenes Telegramm entschluesseln; key leer = fester Schluessel. in = inneres JSON, ver = benutzte Verschluesselung
static inline bool gree_unwrap(const char *buf, size_t n, const std::string &key, JsonDocument &in, int *ver = nullptr) {
  JsonDocument o;
  if (deserializeJson(o, buf, n)) return false;
  const char *pk = o["pack"] | "", *tg = o["tag"] | "";
  std::string c, p;
  if (!*pk || !gree_b64dec(pk, c) || c.empty()) return false;
  int v = *tg ? 2 : 1;
  const char *k = key.empty() ? (v == 2 ? GREE_KEY2 : GREE_KEY1) : key.c_str();
  if (strlen(k) != 16) return false;
  p.resize(c.size());
  if (v == 2) {
    std::string t;
    if (!gree_b64dec(tg, t) || t.size() != 16) return false;
    if (!gree_aes_gcm(false, (const uint8_t *)k, GREE_IV, (const uint8_t *)GREE_AAD, sizeof(GREE_AAD) - 1,
                      (const uint8_t *)c.data(), (uint8_t *)&p[0], c.size(), (uint8_t *)&t[0]))
      return false;
  } else {
    if (c.size() % 16 || !gree_aes_ecb(false, (const uint8_t *)k, (const uint8_t *)c.data(), (uint8_t *)&p[0], c.size()))
      return false;
  }
  size_t e = p.rfind('}');   // Fuellbytes (PKCS#7, manche Geraete Nullen) abschneiden
  if (e == std::string::npos || deserializeJson(in, p.data(), e + 1)) return false;
  if (ver) *ver = v;
  return true;
}

// ---------------------------------------------------------------- Inhalt
struct GreeState {
  bool has = false;
  int pow = -1;     // 0 aus, 1 an
  int mod = -1;     // 0 Auto, 1 Kuehlen, 2 Entfeuchten, 3 Lueften, 4 Heizen
  int tem = -1;     // Soll in °C
  int sen = 0;      // Raumfuehler roh, 0 = keiner
  int fan = -1;     // 0 Auto, 1..5 (Geraete mit drei Stufen: 1, 3, 5)
  int tur = -1;     // Turbo
  int slp = -1;     // Schlafmodus; die drei bleiben -1, wenn das Geraet sie nicht kennt (fehlt dann in der Antwort)
  int lig = -1;     // Licht ("Light")
  int led = -1;     // LED-Licht ("LED Light")
  int fw = 0;       // Hauptversion des WLAN-Moduls aus "hid" ("…V1.45.bin" = 1), 0 = unbekannt
};
struct GreeCmd {    // -1 = nicht aendern
  int pow = -1, mod = -1, tem = -1, slp = -1, lig = -1, led = -1;
  int fan = -1;     // 0 Auto, 1..5, GREE_TURBO
  bool empty() const { return pow < 0 && mod < 0 && tem < 0 && fan < 0 && slp < 0 && lig < 0 && led < 0; }
};

static inline std::string gree_bind_req(const std::string &mac) {
  JsonDocument d;
  d["mac"] = mac;
  d["t"] = "bind";
  d["uid"] = 0;
  std::string o;
  serializeJson(d, o);
  return o;
}

static inline std::string gree_status_req(const std::string &mac) {
  JsonDocument d;
  JsonArray c = d["cols"].to<JsonArray>();
  for (const char *n : {"Pow", "Mod", "SetTem", "TemSen", "WdSpd", "Tur", "SwhSlp", "Lig", "LedLig", "hid"}) c.add(n);
  d["mac"] = mac;
  d["t"] = "status";
  std::string o;
  serializeJson(d, o);
  return o;
}

static inline std::string gree_cmd_req(const std::string &mac, const GreeCmd &c) {
  JsonDocument d;
  JsonArray k = d["opt"].to<JsonArray>(), v = d["p"].to<JsonArray>();
  auto put = [&](const char *n, int x) {
    k.add(n);
    v.add(x);
  };
  if (c.pow >= 0) put("Pow", c.pow ? 1 : 0);
  if (c.mod >= 0) put("Mod", c.mod);
  if (c.tem >= 0) put("SetTem", c.tem < 16 ? 16 : c.tem > 30 ? 30 : c.tem);
  if (c.fan >= 0) {   // eine Stufe waehlen beendet Turbo und Leise, sonst bliebe sie ohne Wirkung
    if (c.fan < GREE_TURBO) put("WdSpd", c.fan);
    put("Quiet", 0);
    put("Tur", c.fan >= GREE_TURBO ? 1 : 0);
  }
  if (c.slp >= 0) {
    put("SwhSlp", c.slp ? 1 : 0);
    put("SlpMod", c.slp ? 1 : 0);
  }
  if (c.lig >= 0) put("Lig", c.lig ? 1 : 0);
  if (c.led >= 0) put("LedLig", c.led ? 1 : 0);
  d["t"] = "cmd";
  d["sub"] = mac;
  std::string o;
  serializeJson(d, o);
  return o;
}

static inline void gree_put(GreeState &s, const char *k, JsonVariantConst v) {
  if (!strcmp(k, "hid")) {
    const char *h = v | "", *p = strrchr(h, 'V');
    if (p) s.fw = atoi(p + 1);
    return;
  }
  if (!v.is<int>()) return;
  int x = v.as<int>();
  if (!strcmp(k, "Pow")) s.pow = x ? 1 : 0;
  else if (!strcmp(k, "Mod")) s.mod = x;
  else if (!strcmp(k, "SetTem")) s.tem = x;
  else if (!strcmp(k, "TemSen")) s.sen = x;
  else if (!strcmp(k, "WdSpd")) s.fan = x;
  else if (!strcmp(k, "Tur")) s.tur = x ? 1 : 0;
  else if (!strcmp(k, "SwhSlp")) s.slp = x ? 1 : 0;
  else if (!strcmp(k, "Lig")) s.lig = x ? 1 : 0;
  else if (!strcmp(k, "LedLig")) s.led = x ? 1 : 0;
}

// Antwort auf "status" ("dat") bzw. "cmd" ("res", r = 200) in den Zustand uebernehmen
static inline bool gree_apply(const JsonDocument &d, GreeState &s) {
  const char *t = d["t"] | "";
  bool dat = !strcmp(t, "dat"), res = !strcmp(t, "res");
  if ((!dat && !res) || (d["r"] | 200) != 200) return false;
  JsonArrayConst k = d[dat ? "cols" : "opt"], v = d[dat ? "dat" : d["val"].is<JsonArrayConst>() ? "val" : "p"];
  if (k.isNull() || v.isNull() || k.size() != v.size()) return false;
  for (size_t i = 0; i < k.size(); i++) gree_put(s, k[i] | "", v[i]);
  if (dat) s.has = s.pow >= 0;
  return true;
}

// Raumtemperatur: die meisten Module melden °C + 40, solche mit Version 4 direkt °C
static inline bool gree_room(const GreeState &s, float &t) {
  if (!s.sen) return false;
  t = (float)(s.fw == 4 ? s.sen : s.sen - 40);
  return t > -40 && t < 80;
}
