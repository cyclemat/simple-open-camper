// Gemeinsame, zustandslose Bausteine des iNet-X-IPC-Protokolls: Mini-CBOR (nur was gebraucht wird) + IPC-Rahmenbau +
// Konstanten. Wird vom CAN-Weg (truma_inetx_can.cpp) genutzt; der Bluetooth-Weg (truma_inetx.cpp) hat eigene,
// gleichwertige Kopien (bewusst nicht angefasst). Rein funktional, kein Zustand – nur hier zusammengefasst, damit der
// CAN-Transport dieselbe Draht-Form benutzt. Protokollwissen aus eigener Auswertung, eigene Umsetzung.
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>

namespace inetx_proto {

// ---- IPC-Adressen und Steuerfelder (wie truma_inetx.cpp) ----
static const uint16_t ADDR_BROADCAST = 0xFFFF, ADDR_BROKER = 0x0000, ADDR_PANEL = 0x0101, ADDR_HEATER = 0x0201,
                      ADDR_APP = 0x0500;
static const uint8_t C_REG = 0x01, C_DISC = 0x02, C_MBP = 0x03;
static const uint8_t S_INFO = 0x00, S_WRITE = 0x01, S_SUBSCRIBE = 0x02, S_PDISC = 0x04, S_REG_RESP = 0x02, S_PDISC_RESP = 0x84;

// ---- CBOR schreiben ----
static inline void cw_head(std::vector<uint8_t> &o, uint8_t maj, uint64_t v) {
  maj <<= 5;
  if (v < 24) o.push_back(maj | v);
  else if (v < 0x100) { o.push_back(maj | 24); o.push_back(v); }
  else if (v < 0x10000) { o.push_back(maj | 25); o.push_back(v >> 8); o.push_back(v); }
  else if (v <= 0xFFFFFFFFULL) { o.push_back(maj | 26); for (int i = 3; i >= 0; i--) o.push_back(v >> (8 * i)); }
  else { o.push_back(maj | 27); for (int i = 7; i >= 0; i--) o.push_back(v >> (8 * i)); }
}
static inline void cw_int(std::vector<uint8_t> &o, int64_t v) {
  if (v >= 0) cw_head(o, 0, v);
  else cw_head(o, 1, (uint64_t)(-1 - v));
}
static inline void cw_str(std::vector<uint8_t> &o, const char *s) {
  size_t n = strlen(s);
  cw_head(o, 3, n);
  o.insert(o.end(), s, s + n);
}
static inline void cw_bool(std::vector<uint8_t> &o, bool b) { o.push_back(0xE0 | (b ? 21 : 20)); }

// ---- CBOR lesen ----
struct CR {
  const uint8_t *p, *e;
  bool ok = true;
};
static inline bool cr_head(CR &r, uint8_t &maj, uint8_t &ai, uint64_t &v) {
  if (!r.ok || r.p >= r.e) { r.ok = false; return false; }
  uint8_t b = *r.p++;
  maj = b >> 5;
  ai = b & 31;
  v = 0;
  if (ai < 24) v = ai;
  else if (ai <= 27) {
    int n = 1 << (ai - 24);
    if (r.e - r.p < n) { r.ok = false; return false; }
    for (int i = 0; i < n; i++) v = (v << 8) | *r.p++;
  } else if (ai != 31) {
    r.ok = false;
    return false;
  }
  return true;
}
static inline bool cr_at_break(CR &r) { return r.p < r.e && *r.p == 0xFF; }
static inline float half_to_float(uint16_t h) {
  uint16_t e = (h >> 10) & 0x1F, m = h & 0x3FF;
  float s = (h & 0x8000) ? -1.0f : 1.0f;
  if (e == 0) return s * ldexpf((float)m, -24);
  if (e == 31) return m ? NAN : s * INFINITY;
  return s * ldexpf((float)(m + 1024), (int)e - 25);
}
static inline void cr_skip(CR &r, int depth = 0) {
  uint8_t maj, ai;
  uint64_t v;
  if (depth > 16 || !cr_head(r, maj, ai, v)) { r.ok = false; return; }
  bool indef = ai == 31;
  switch (maj) {
    case 2: case 3:
      if (indef) { while (r.ok && !cr_at_break(r)) cr_skip(r, depth + 1); if (r.p < r.e) r.p++; }
      else { if ((uint64_t)(r.e - r.p) < v) { r.ok = false; return; } r.p += v; }
      break;
    case 4:
      if (indef) { while (r.ok && !cr_at_break(r)) cr_skip(r, depth + 1); if (r.p < r.e) r.p++; }
      else for (uint64_t i = 0; i < v && r.ok; i++) cr_skip(r, depth + 1);
      break;
    case 5:
      if (indef) { while (r.ok && !cr_at_break(r)) { cr_skip(r, depth + 1); cr_skip(r, depth + 1); } if (r.p < r.e) r.p++; }
      else for (uint64_t i = 0; i < v && r.ok; i++) { cr_skip(r, depth + 1); cr_skip(r, depth + 1); }
      break;
    case 6: cr_skip(r, depth + 1); break;
    case 7: if (ai == 25) r.p += 2; else if (ai == 26) r.p += 4; else if (ai == 27) r.p += 8; break;
    default: break;
  }
}
static inline bool cr_num(CR &r, double &out) {
  uint8_t maj, ai;
  uint64_t v;
  const uint8_t *save = r.p;
  if (!cr_head(r, maj, ai, v)) return false;
  if (maj == 0) { out = (double)v; return true; }
  if (maj == 1) { out = -1.0 - (double)v; return true; }
  if (maj == 7) {
    if (ai == 25) { out = half_to_float((uint16_t)v); return true; }
    if (ai == 26) { uint32_t u = (uint32_t)v; float f; memcpy(&f, &u, 4); out = f; return true; }
    if (ai == 27) { double d; memcpy(&d, &v, 8); out = d; return true; }
    if (ai == 21) { out = 1; return true; }   // true
    if (ai == 20) { out = 0; return true; }   // false
  }
  r.p = save;
  return false;
}
static inline bool cr_str(CR &r, std::string &out) {
  uint8_t maj, ai;
  uint64_t v;
  const uint8_t *save = r.p;
  if (!cr_head(r, maj, ai, v) || maj != 3) { r.p = save; return false; }
  if ((uint64_t)(r.e - r.p) < v) { r.ok = false; return false; }
  out.assign((const char *)r.p, v);
  r.p += v;
  return true;
}
static inline bool cr_open(CR &r, uint8_t want_maj, int64_t &n) {
  uint8_t maj, ai;
  uint64_t v;
  if (!cr_head(r, maj, ai, v) || maj != want_maj) { r.ok = false; return false; }
  n = (ai == 31) ? -1 : (int64_t)v;   // -1 = unbestimmte Laenge
  return true;
}
static inline bool cr_more(CR &r, int64_t n, int64_t i) {
  if (!r.ok) return false;
  if (n < 0) { if (cr_at_break(r)) { r.p++; return false; } return r.p < r.e; }
  return i < n;
}

// ---- IPC-Rahmen bauen (Byte-Layout wie truma_inetx.cpp) ----
//   [0-1] Ziel, [2-3] Quelle, [4-5] Laenge-7, [6] Steuerung, [7-15] 0, [16] Subtyp, [17] Korrelation, [18..] CBOR
static inline std::vector<uint8_t> frame(uint16_t dest, uint8_t ctrl, uint8_t sub, uint8_t corr,
                                         const std::vector<uint8_t> &cbor, uint16_t src) {
  std::vector<uint8_t> f(18 + cbor.size(), 0);
  f[0] = dest & 0xFF; f[1] = dest >> 8;
  f[2] = src & 0xFF; f[3] = src >> 8;
  uint16_t ps = (uint16_t)(f.size() - 7);
  f[4] = ps & 0xFF; f[5] = ps >> 8;
  f[6] = ctrl;
  f[16] = sub;
  f[17] = corr;
  if (!cbor.empty()) memcpy(f.data() + 18, cbor.data(), cbor.size());
  return f;
}

// ParameterWrite-CBOR { tn, pn, v, id } – v als Ganzzahl, String oder Bool.
enum WVKind { WV_INT, WV_STR, WV_BOOL };
static inline std::vector<uint8_t> cbor_write(const char *tn, const char *pn, WVKind k, int64_t vi, const char *vs, bool vb) {
  std::vector<uint8_t> c;
  cw_head(c, 5, 4);
  cw_str(c, "tn"); cw_str(c, tn);
  cw_str(c, "pn"); cw_str(c, pn);
  cw_str(c, "v");
  if (k == WV_STR) cw_str(c, vs ? vs : "");
  else if (k == WV_BOOL) cw_bool(c, vb);
  else cw_int(c, vi);
  cw_str(c, "id"); cw_int(c, 0);
  return c;
}

}  // namespace inetx_proto
