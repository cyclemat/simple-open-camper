// iPixel-Color-LED-Anzeigen per Bluetooth – siehe ipixel.h (Beta, an keiner Anzeige getestet)
//
// GATT: Dienst 00FA, Schreiben FA02, Meldungen FA03. Befehlsrahmen [Laenge LE16 inkl. Laengenbytes][Cmd][Sub][Daten].
//   Info/Uhrzeit  08 00 01 80 HH MM SS 00   -> Antwort [2]=01 [3]=80 [4]=Typ-Byte (Groesse) [10]=PIN noetig
//   PIN pruefen   07 00 05 02 p1 p2 p3      (PIN in Zweiergruppen dezimal)
//   an/aus        05 00 07 01 xx            Helligkeit 05 00 04 80 xx (0..100)
//   Uhr           0B 00 06 01 ST FM DT JJ MM TT WT
//   Platz zeigen  07 00 08 80 01 00 NN      -> Antwort 05 00 08 80 01
// Grosse Daten (Text/Bild/GIF) in Bloecken (4096 bzw. 12288 Byte) mit 15-Byte-Kopf: Blocklaenge+15, Typ (Text 00 01,
// Bild 02 00, GIF 03 00), 00 erster / 02 Folgeblock, Gesamtlaenge LE32, CRC32 aller Daten LE32, 00 bzw. 02 (GIF), Platz
// (0 = nur zeigen). Quittung je Block 05 00 T0 T1 ST (01 Block ok, 03 fertig).
// Text: im Panel gerendert, je Zeichenzelle CODE R G B + 1-Bit-Bitmap (Zeile auf 8 Bit aufgefuellt, linkes Pixel Bit 0).
#include "app_config.h"
#include "ipixel.h"
#if WITH_IPIXEL
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <deque>
#include "psram_alloc.h"
#include <mutex>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include "lvgl.h"
#include "fonts/fonts.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "sdcard.h"
#include "dbglog.h"
#include "i18n/i18n.h"

namespace {

const uint16_t SVC = 0x00FA, CH_W = 0xFA02, CH_N = 0xFA03;
const uint32_t ACK_MS = 9000;      // App bricht nach ~8-9 s ohne Quittung ab
const size_t TEXT_MAX = 102400;    // groesster Text laut App

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

uint32_t s_ver = 1;
std::vector<IpxDev> s_devs;
std::vector<IpxFound> s_found;
uint32_t s_search_until = 0;
int s_slot = 1;   // Speicherplatz fuer den Gleichstart

enum JobKind : uint8_t { J_TEXT, J_FILE, J_CMD, J_RAW };
struct Job {
  JobKind k = J_CMD;
  std::vector<std::string> macs;
  IpxText t;
  std::string file;            // Name in IPX_DIR
  std::vector<uint8_t> cmd;    // Kurzbefehl/Rohdaten
  std::string what;            // fuer die Anzeige ("Text „…“", Dateiname, "aus" …)
  int8_t power = -1;           // J_CMD an/aus: Zustand merken
  int8_t bri = -1;             // J_CMD Helligkeit merken
};
LazyPsDeque<Job> s_jobs;
bool s_busy = false;
int s_pct = 0;
std::string s_what, s_result;
uint32_t s_next_try = 0;

// ---------------------------------------------------------------- Hilfen
std::string lower(std::string s) {
  for (auto &c : s) c = (char)tolower((unsigned char)c);
  return s;
}
void bump() { s_ver++; }

uint32_t crc32(const uint8_t *d, size_t n) {   // zlib-CRC32
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return ~c;
}

// Typ-Byte -> Groesse (aus der App-Tabelle). lt = interner Typ (Kopf 17 Byte bei 16..19 und ab 24).
bool type_size(uint8_t tb, uint8_t &lt, uint16_t &w, uint16_t &h, uint16_t &blk) {
  static const uint16_t T[][3] = {
      // lt, w, h   fuer 0x80..0xA0
      {0, 64, 64},   {2, 32, 32},   {4, 32, 16},   {3, 64, 16},   {1, 96, 16},   {5, 64, 20},   {6, 128, 32},
      {7, 144, 16},  {8, 192, 16},  {9, 48, 24},   {10, 64, 32},  {11, 96, 32},  {12, 128, 32}, {13, 96, 32},
      {14, 160, 32}, {15, 192, 32}, {16, 256, 32}, {17, 320, 32}, {18, 384, 32}, {19, 448, 32}, {20, 16, 16},
      {24, 64, 64},  {25, 96, 64},  {26, 128, 64}, {27, 160, 64}, {28, 192, 64}, {29, 256, 64}, {30, 320, 64},
      {31, 384, 64}, {32, 448, 64}, {33, 512, 64}, {34, 576, 64}, {35, 640, 64}};
  if (tb == 0x00) tb = 0x80;
  if (tb < 0x80 || tb > 0xA0) return false;
  const uint16_t *e = T[tb - 0x80];
  lt = (uint8_t)e[0];
  w = e[1];
  h = e[2];
  blk = (tb == 0x80 || tb == 0x81) ? 12288 : 4096;
  return true;
}
bool big_head(uint8_t lt) { return (lt >= 16 && lt <= 19) || lt >= 24; }

IpxDev *find_dev(const std::string &mac) {
  for (auto &d : s_devs)
    if (d.mac == mac) return &d;
  return nullptr;
}

void save() {
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  {
    Lock l;
    for (auto &x : s_devs) {
      JsonObject o = a.add<JsonObject>();
      o["m"] = x.mac;
      o["n"] = x.n;
      o["nm"] = x.name;
      o["t"] = x.type;
      o["c"] = x.cid;
      o["p"] = x.pid;
      o["s"] = x.side;
      o["g"] = x.grp;
      o["b"] = x.bri;
      o["on"] = x.on;
      o["lt"] = x.ledtype;
      o["w"] = x.w;
      o["h"] = x.h;
      if (!x.pin.empty()) o["pin"] = x.pin;
    }
  }
  std::string s;
  serializeJson(d, s);
  Preferences p;
  if (!p.begin("ipixel", false)) return;
  p.putString("devs", s.c_str());
  p.putUChar("slot", (uint8_t)s_slot);
  p.end();
}

void load() {
  Preferences p;
  if (!p.begin("ipixel", true)) return;
  String s = p.getString("devs", "[]");
  s_slot = p.getUChar("slot", 1);
  p.end();
  JsonDocument d;
  if (deserializeJson(d, s.c_str())) return;
  Lock l;
  s_devs.clear();
  for (JsonObject o : d.as<JsonArray>()) {
    IpxDev x;
    x.mac = o["m"] | "";
    if (x.mac.empty()) continue;
    x.n = o["n"] | 0;
    x.name = o["nm"] | "";
    x.type = o["t"] | 0;
    x.cid = o["c"] | 0;
    x.pid = o["p"] | 0;
    x.side = o["s"] | 0;
    x.grp = o["g"] | 0;
    x.bri = o["b"] | 80;
    x.on = o["on"] | true;
    x.ledtype = o["lt"] | 0xFF;
    x.w = o["w"] | 0;
    x.h = o["h"] | 0;
    x.pin = o["pin"] | "";
    if (x.n < 1 || x.n > IPX_MAX) x.n = 0;
    s_devs.push_back(x);
    if (s_devs.size() >= IPX_MAX) break;
  }
  for (auto &x : s_devs)   // fehlende Nummern vergeben
    if (!x.n)
      for (uint8_t k = 1; k <= IPX_MAX; k++) {
        bool used = false;
        for (auto &y : s_devs) used |= y.n == k;
        if (!used) {
          x.n = k;
          break;
        }
      }
}

void set_status(const std::string &mac, const std::string &st, const std::string *last = nullptr) {
  Lock l;
  IpxDev *d = find_dev(mac);
  if (!d) return;
  d->status = st;
  if (last) d->last = *last;
  bump();
}

// Ziele aufloesen: MAC, "g<n>" Gruppe, "*" alle
std::vector<std::string> targets(const std::string &target, bool group_too) {
  std::vector<std::string> r;
  Lock l;
  std::string t = lower(target);
  if (t == "*" || t == "alle" || t == "all") {
    for (auto &d : s_devs) r.push_back(d.mac);
  } else if (t.size() >= 2 && t[0] == 'g' && isdigit((unsigned char)t[1])) {
    int g = atoi(t.c_str() + 1);
    for (auto &d : s_devs)
      if (d.grp == g) r.push_back(d.mac);
  } else {
    IpxDev *d = find_dev(t);
    if (!d)   // auch Name erlaubt (Regeln)
      for (auto &x : s_devs)
        if (lower(x.name) == t) d = &x;
    if (!d && t.rfind("satio:", 0) == 0) {
      std::string m = ipixel_target_of_key(target);
      d = m.empty() ? nullptr : find_dev(m);
    }
    if (d) {
      if (group_too && d->grp)
        for (auto &x : s_devs) {
          if (x.grp == d->grp) r.push_back(x.mac);
        }
      else
        r.push_back(d->mac);
    }
  }
  return r;
}

std::string queue_job(Job &&j) {
  if (j.macs.empty()) return tr("Keine LED-Anzeige gefunden.");
  Lock l;
  if (s_jobs.size() >= 4) return tr("Es warten schon zu viele Aufträge.");
  // gleicher Befehl an dieselben Anzeigen ersetzt den wartenden (z. B. Helligkeit ziehen)
  if (j.k == J_CMD)
    for (auto &q : s_jobs)
      if (q.k == J_CMD && q.macs == j.macs && q.cmd.size() == j.cmd.size() && q.cmd.size() >= 4 &&
          q.cmd[2] == j.cmd[2] && q.cmd[3] == j.cmd[3]) {
        q = std::move(j);
        bump();
        return "";
      }
  s_jobs.push_back(std::move(j));
  s_next_try = 0;
  bump();
  return "";
}

// ---------------------------------------------------------------- Text in Zeichenzellen umrechnen
struct CellFmt {
  uint8_t code, cw, ch;
  const lv_font_t *font;
};
CellFmt cell_for(uint16_t h) {
  if (h >= 64) return {6, 32, 64, &font_ui_40};
  if (h >= 48) return {4, 24, 48, &font_ui_40};
  if (h >= 32) return {2, 16, 32, &font_ui_26};
  return {0, 8, 16, &font_ui_16};
}

uint32_t utf8_next(const std::string &s, size_t &i) {
  unsigned char c = s[i++];
  if (c < 0x80) return c;
  int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  uint32_t cp = c & (0x3F >> n);
  while (n-- > 0 && i < s.size()) cp = (cp << 6) | (s[i++] & 0x3F);
  return cp;
}

// Liefert die Nutzdaten (PSRAM, heap_caps_free) oder nullptr mit Fehlertext.
uint8_t *render_text(const IpxText &t, uint8_t lt, uint16_t panel_h, size_t &out_len, std::string &err) {
  CellFmt cf = cell_for(panel_h);
  // eigene Kopie der Schrift (eigener Zwischenspeicher – die Oberflaeche zeichnet gleichzeitig mit derselben Schrift)
  lv_font_t f = *cf.font;
  lv_font_fmt_txt_dsc_t fd = *(const lv_font_fmt_txt_dsc_t *)cf.font->dsc;
  lv_font_fmt_txt_glyph_cache_t cache = {};
  fd.cache = &cache;
  f.dsc = &fd;
  f.fallback = nullptr;
  if (fd.bpp != 4 || fd.bitmap_format != 0) {
    err = "Schriftformat nicht unterstuetzt";
    return nullptr;
  }
  std::vector<uint32_t> cps;
  for (size_t i = 0; i < t.text.size() && cps.size() < 500;) {
    uint32_t cp = utf8_next(t.text, i);
    if (cp == '\n' || cp == '\r' || cp == '\t') cp = ' ';
    if (cp >= 0x20) cps.push_back(cp);
  }
  if (cps.empty()) cps.push_back(' ');
  // Breite und Grundlinie
  lv_font_glyph_dsc_t g;
  int total = 0;
  for (size_t i = 0; i < cps.size(); i++) {
    uint32_t nx = i + 1 < cps.size() ? cps[i + 1] : 0;
    if (!lv_font_get_glyph_dsc(&f, &g, cps[i], nx) && !lv_font_get_glyph_dsc(&f, &g, '?', nx)) continue;
    total += g.adv_w;
  }
  int cap = 0;
  if (lv_font_get_glyph_dsc(&f, &g, 'H', 0)) cap = g.box_h + g.ofs_y;
  if (cap <= 0 || cap > cf.ch) cap = cf.ch * 3 / 4;
  int base = (cf.ch + cap + 1) / 2;   // Grossbuchstaben senkrecht mittig
  int cells = (total + cf.cw - 1) / cf.cw;
  if (cells < 1) cells = 1;
  size_t rowb = (cf.cw + 7) / 8, cellb = 4 + rowb * cf.ch;
  size_t head = big_head(lt) ? 17 : 14;
  while (cells > 1 && head + cells * cellb > TEXT_MAX) cells--;
  out_len = head + cells * cellb;
  uint8_t *p = (uint8_t *)heap_caps_calloc(1, out_len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = (uint8_t *)calloc(1, out_len);
  if (!p) {
    err = "kein Speicher";
    return nullptr;
  }
  uint8_t R = t.color >> 16, G = t.color >> 8, B = t.color;
  p[0] = cells & 0xFF;
  p[1] = cells >> 8;
  p[2] = 1;
  p[3] = 1;
  p[4] = t.effect;
  p[5] = t.speed > 100 ? 100 : t.speed;
  p[6] = t.rainbow;
  p[7] = R;
  p[8] = G;
  p[9] = B;
  p[10] = t.bg ? 1 : 0;
  p[11] = t.bg >> 16;
  p[12] = t.bg >> 8;
  p[13] = t.bg;
  uint8_t *cell0 = p + head;
  for (int c = 0; c < cells; c++) {
    uint8_t *e = cell0 + c * cellb;
    e[0] = cf.code;
    e[1] = R;
    e[2] = G;
    e[3] = B;
  }
  int maxx = cells * cf.cw;
  auto px = [&](int x, int y) {
    if (x < 0 || x >= maxx || y < 0 || y >= cf.ch) return;
    uint8_t *e = cell0 + (x / cf.cw) * cellb + 4;
    int cx = x % cf.cw;
    e[y * rowb + cx / 8] |= (uint8_t)(1u << (cx % 8));
  };
  int pen = 0;
  for (size_t i = 0; i < cps.size(); i++) {
    uint32_t cp = cps[i], nx = i + 1 < cps.size() ? cps[i + 1] : 0;
    if (!lv_font_get_glyph_dsc(&f, &g, cp, nx)) {
      cp = '?';
      if (!lv_font_get_glyph_dsc(&f, &g, cp, nx)) continue;
    }
    const uint8_t *bm = g.box_w && g.box_h ? lv_font_get_glyph_bitmap(&f, cp) : nullptr;
    if (bm) {
      int x0 = pen + g.ofs_x, y0 = base - (g.box_h + g.ofs_y);
      for (int y = 0; y < g.box_h; y++)
        for (int x = 0; x < g.box_w; x++) {
          uint32_t k = (uint32_t)y * g.box_w + x;
          uint8_t v = (k & 1) ? (bm[k >> 1] & 0x0F) : (bm[k >> 1] >> 4);
          if (v >= 7) px(x0 + x, y0 + y);
        }
    }
    pen += g.adv_w;
  }
  return p;
}

// ---------------------------------------------------------------- Verbindungen
struct Conn {
  std::string mac;
  NimBLEClient *c = nullptr;
  NimBLERemoteCharacteristic *w = nullptr, *n = nullptr;
  bool nr = false;        // ohne Antwort schreiben
  size_t chunk = 20;
  uint8_t tb = 0xFF, lt = 0;
  uint16_t pw = 0, ph = 0, blk = 4096;
  uint8_t side = 0;
  bool ok = false;
};
struct Rx {
  NimBLERemoteCharacteristic *ch = nullptr;
  uint8_t d[24];
  uint8_t n = 0;
  uint32_t seq = 0;
};
Rx s_rx[IPX_MAX];
bool s_trace = false;   // Diagnose: jede Meldung ausgeben

void on_notify(NimBLERemoteCharacteristic *ch, uint8_t *d, size_t n, bool) {
  bool tr_ = false;
  {
    Lock l;
    for (auto &r : s_rx)
      if (r.ch == ch) {
        size_t k = n < sizeof(r.d) ? n : sizeof(r.d);
        memcpy(r.d, d, k);
        r.n = (uint8_t)k;
        r.seq++;
        break;
      }
    tr_ = s_trace;
  }
  if (tr_ || dbglog_on()) {
    char h[3 * 24 + 1];
    size_t k = n < 24 ? n : 24;
    for (size_t i = 0; i < k; i++) snprintf(h + 3 * i, 4, "%02X ", d[i]);
    h[3 * k] = 0;
    log_w("iPixel <- %s", h);
  }
}

Rx *rx_of(Conn &c) {
  for (auto &r : s_rx)
    if (r.ch == c.n) return &r;
  return nullptr;
}
uint32_t rx_seq(Conn &c) {
  Lock l;
  Rx *r = rx_of(c);
  return r ? r->seq : 0;
}
// wartet auf eine Meldung, die pred erfuellt; out = Kopie
template <typename P>
bool rx_wait(Conn &c, uint32_t since, uint32_t ms, P pred, uint8_t *out = nullptr, uint8_t *out_n = nullptr) {
  uint32_t t0 = millis(), seen = since;
  while (millis() - t0 < ms) {
    uint8_t d[24], n = 0;
    bool fresh = false;
    {
      Lock l;
      Rx *r = rx_of(c);
      if (!r) return false;
      if (r->seq != seen) {
        seen = r->seq;
        memcpy(d, r->d, r->n);
        n = r->n;
        fresh = true;
      }
    }
    if (fresh && pred(d, n)) {
      if (out) memcpy(out, d, n);
      if (out_n) *out_n = n;
      return true;
    }
    if (!c.c || !c.c->isConnected()) return false;
    delay(fresh ? 0 : 5);
  }
  return false;
}

bool wr(Conn &c, const uint8_t *p, size_t n) {
  for (size_t o = 0; o < n;) {
    size_t k = n - o < c.chunk ? n - o : c.chunk;
    int tries = 0;
    while (!c.w->writeValue(p + o, k, !c.nr)) {
      if (++tries > 40 || !c.c->isConnected()) return false;
      delay(15);
    }
    o += k;
    if (c.nr) delay(3);   // Puffer der Anzeige nicht ueberrennen
  }
  return true;
}

void drop(Conn &c) {
  {
    Lock l;
    for (auto &r : s_rx)
      if (r.ch && r.ch == c.n) r = Rx();
  }
  if (c.c) {
    if (c.c->isConnected()) c.c->disconnect();
    NimBLEDevice::deleteClient(c.c);
  }
  c.c = nullptr;
  c.w = c.n = nullptr;
  c.ok = false;
}

// verbinden, Meldungen abonnieren, Info (Groesse) holen, ggf. PIN pruefen
bool open_conn(Conn &c, std::string &err) {
  IpxDev d;
  {
    Lock l;
    IpxDev *p = find_dev(c.mac);
    if (!p) {
      err = "unbekannt";
      return false;
    }
    d = *p;
  }
  c.side = d.side;
  set_status(c.mac, tr("Verbinde …"));
  c.c = NimBLEDevice::createClient();
  c.c->setConnectTimeout(8000);
  if (!c.c->connect(NimBLEAddress(d.mac, d.type), true)) {
    err = tr("nicht erreichbar – eingeschaltet, in Reichweite, iPixel-App geschlossen?");
    drop(c);
    return false;
  }
  NimBLERemoteService *svc = c.c->getService(NimBLEUUID(SVC));
  c.w = svc ? svc->getCharacteristic(NimBLEUUID(CH_W)) : nullptr;
  c.n = svc ? svc->getCharacteristic(NimBLEUUID(CH_N)) : nullptr;
  if (!c.w || !c.n) {
    err = tr("Dienst 00FA fehlt – keine iPixel-Anzeige?");
    drop(c);
    return false;
  }
  {
    Lock l;
    Rx *free_ = nullptr;
    for (auto &r : s_rx)
      if (!r.ch) {
        free_ = &r;
        break;
      }
    if (!free_) {
      err = "zu viele Verbindungen";
      drop(c);
      return false;
    }
    *free_ = Rx();
    free_->ch = c.n;
  }
  if (!c.n->subscribe(true, on_notify, true)) {
    err = tr("Meldungen nicht abonnierbar");
    drop(c);
    return false;
  }
  c.nr = c.w->canWriteNoResponse();
  if (!c.nr && !c.w->canWrite()) c.nr = true;
  uint16_t mtu = c.c->getMTU();
  c.chunk = mtu > 23 ? mtu - 3 : 20;
  if (c.chunk > 509) c.chunk = 509;
  // Info + Uhrzeit
  time_t now = time(nullptr);
  struct tm tm;
  localtime_r(&now, &tm);
  bool wd = d.cid == 1 && d.pid >= 54 && d.pid <= 57;
  uint8_t info[9] = {(uint8_t)(wd ? 9 : 8), 0, 0x01, 0x80, (uint8_t)tm.tm_hour, (uint8_t)tm.tm_min, (uint8_t)tm.tm_sec, 0,
                     (uint8_t)(tm.tm_wday == 0 ? 7 : tm.tm_wday)};
  uint32_t s0 = rx_seq(c);
  uint8_t a[24], an = 0;
  bool got = wr(c, info, wd ? 9 : 8) &&
             rx_wait(c, s0, 3000, [](const uint8_t *x, uint8_t n) { return n >= 5 && x[2] == 0x01 && x[3] == 0x80; }, a, &an);
  if (got) {
    c.tb = a[4];
    bool pin_req = an > 10 && a[10] == 1;
    if (!type_size(c.tb, c.lt, c.pw, c.ph, c.blk)) {
      log_w("iPixel %s: unbekanntes Typ-Byte %02X", c.mac.c_str(), c.tb);
      c.tb = 0xFF;
    }
    if (pin_req) {
      if (d.pin.size() != 4 && d.pin.size() != 6) {
        err = tr("Anzeige verlangt eine PIN – unter Einstellungen eintragen");
        drop(c);
        return false;
      }
      uint8_t pf[7] = {7, 0, 0x05, 0x02, 0, 0, 0};
      for (size_t i = 0; i < d.pin.size() / 2; i++) pf[4 + i] = (uint8_t)((d.pin[2 * i] - '0') * 10 + (d.pin[2 * i + 1] - '0'));
      wr(c, pf, 7);
      delay(300);
    }
  }
  if (c.tb == 0xFF) {   // ohne Antwort: zuletzt bekannte Groesse
    if (d.ledtype != 0xFF && d.w) {
      c.lt = d.ledtype;
      c.pw = d.w;
      c.ph = d.h;
      c.blk = (d.w == 64 && d.h == 64 && d.ledtype == 0) || (d.w == 32 && d.h == 32 && d.ledtype == 2) ? 12288 : 4096;
    } else {
      err = tr("Anzeige meldet ihre Größe nicht");
      drop(c);
      return false;
    }
  } else {
    Lock l;
    IpxDev *p = find_dev(c.mac);
    if (p && (p->ledtype != c.lt || p->w != c.pw || p->h != c.ph)) {
      p->ledtype = c.lt;
      p->w = c.pw;
      p->h = c.ph;
      bump();
    }
  }
  c.ok = true;
  log_i("iPixel %s verbunden: Typ %02X %ux%u, MTU %u", c.mac.c_str(), c.tb, c.pw, c.ph, mtu);
  return true;
}

// Platz waehlen (vor dem Speichern bzw. zum gleichzeitigen Start)
bool select_slot(Conn &c, uint8_t slot, bool wait) {
  uint8_t f[7] = {7, 0, 0x08, 0x80, 0x01, 0x00, slot};
  uint32_t s0 = rx_seq(c);
  if (!wr(c, f, 7)) return false;
  if (!wait) return true;
  rx_wait(c, s0, 2000, [](const uint8_t *x, uint8_t n) { return n >= 5 && x[2] == 0x08 && x[3] == 0x80; });
  return true;
}

// Text/Bild/GIF in Bloecken senden; pct0..pct1 = Fortschritt dieses Teils
bool send_payload(Conn &c, uint8_t t0, uint8_t t1, uint8_t gif, uint8_t slot, const uint8_t *data, size_t len, int pct0,
                  int pct1, std::string &err) {
  uint32_t crc = crc32(data, len);
  size_t blk = c.blk;
  uint8_t *buf = (uint8_t *)heap_caps_malloc(blk + 15, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf) buf = (uint8_t *)malloc(blk + 15);
  if (!buf) {
    err = "kein Speicher";
    return false;
  }
  bool ok = true;
  for (size_t off = 0; off < len && ok; off += blk) {
    size_t k = len - off < blk ? len - off : blk;
    size_t bl = k + 15;
    buf[0] = bl & 0xFF;
    buf[1] = bl >> 8;
    buf[2] = t0;
    buf[3] = t1;
    buf[4] = off ? 0x02 : 0x00;
    for (int i = 0; i < 4; i++) buf[5 + i] = (uint8_t)(len >> (8 * i));
    for (int i = 0; i < 4; i++) buf[9 + i] = (uint8_t)(crc >> (8 * i));
    buf[13] = gif;
    buf[14] = slot;
    memcpy(buf + 15, data + off, k);
    uint32_t s0 = rx_seq(c);
    if (!wr(c, buf, bl)) {
      err = tr("Senden abgebrochen");
      ok = false;
      break;
    }
    uint8_t a[24], an = 0;
    if (!rx_wait(
            c, s0, ACK_MS,
            [t0, t1](const uint8_t *x, uint8_t n) { return n >= 5 && x[0] == 5 && x[2] == t0 && x[3] == t1 && x[4] != 0; },
            a, &an)) {
      err = tr("Anzeige hat nicht quittiert");
      ok = false;
      break;
    }
    if (a[4] != 1 && a[4] != 3) {
      err = tr("Anzeige hat die Daten abgelehnt");
      ok = false;
      break;
    }
    {
      Lock l;
      s_pct = pct0 + (int)((pct1 - pct0) * (off + k) / len);
      bump();
    }
  }
  heap_caps_free(buf);
  return ok;
}

// Datei zur Seite einer Anzeige finden: "augen.gif" -> "augen_links.gif" / "augen_rechts.gif" (auch _l/_r, _left/_right)
const char *SUF_L[] = {"_links", "_l", "_left"};
const char *SUF_R[] = {"_rechts", "_r", "_right"};
void split_ext(const std::string &n, std::string &base, std::string &ext) {
  size_t dot = n.rfind('.');
  base = dot == std::string::npos ? n : n.substr(0, dot);
  ext = dot == std::string::npos ? "" : n.substr(dot);
}
std::string strip_side(const std::string &base) {
  std::string b = lower(base);
  for (auto *tab : {SUF_L, SUF_R})
    for (int i = 0; i < 3; i++) {
      std::string s = tab[i];
      if (b.size() > s.size() && b.compare(b.size() - s.size(), s.size(), s) == 0) return base.substr(0, base.size() - s.size());
    }
  return base;
}
std::string file_for_side(const std::string &name, uint8_t side) {
  std::string base, ext;
  split_ext(name, base, ext);
  std::string b = strip_side(base);
  auto ex = [&](const std::string &n) { return fs_size(std::string(IPX_DIR) + "/" + n) > 0; };
  if (side == 1 || side == 2)
    for (int i = 0; i < 3; i++) {
      std::string n = b + (side == 1 ? SUF_L[i] : SUF_R[i]) + ext;
      if (ex(n)) return n;
    }
  if (ex(name)) return name;
  if (ex(b + ext)) return b + ext;
  for (auto *tab : {SUF_L, SUF_R})
    for (int i = 0; i < 3; i++)
      if (ex(b + tab[i] + ext)) return b + tab[i] + ext;
  return "";
}
bool is_media(const std::string &n) {
  std::string l = lower(n);
  auto ends = [&](const char *s) {
    size_t k = strlen(s);
    return l.size() > k && l.compare(l.size() - k, k, s) == 0;
  };
  return ends(".gif") || ends(".png") || ends(".jpg") || ends(".jpeg");
}

// ---------------------------------------------------------------- Auftrag ausfuehren (Bluetooth-Task)
void run_job(Job &j) {
  std::vector<Conn> cs(j.macs.size());
  int n_ok = 0;
  for (size_t i = 0; i < cs.size(); i++) {
    cs[i].mac = j.macs[i];
    std::string err;
    if (open_conn(cs[i], err)) n_ok++;
    else {
      log_w("iPixel %s: %s", cs[i].mac.c_str(), err.c_str());
      set_status(cs[i].mac, err);
    }
    Lock l;
    s_pct = (int)(10 * (i + 1) / cs.size());
    bump();
  }
  bool group = n_ok > 1 && (j.k == J_TEXT || j.k == J_FILE);
  uint8_t slot = group ? (uint8_t)s_slot : 0;
  int done = 0;
  for (size_t i = 0; i < cs.size(); i++) {
    Conn &c = cs[i];
    if (!c.ok) continue;
    int p0 = 10 + 85 * done / n_ok, p1 = 10 + 85 * (done + 1) / n_ok;
    done++;
    std::string err, shown;
    bool ok = true;
    if (j.k == J_CMD || j.k == J_RAW) {
      ok = wr(c, j.cmd.data(), j.cmd.size());
      if (j.k == J_RAW) delay(1500);   // Antworten mitschreiben (on_notify)
      if (!ok) err = tr("Senden abgebrochen");
    } else if (j.k == J_TEXT) {
      size_t len = 0;
      uint8_t *p = render_text(j.t, c.lt, c.ph, len, err);
      ok = p != nullptr;
      if (ok) {
        if (slot) select_slot(c, slot, true);
        ok = send_payload(c, 0x00, 0x01, 0x00, slot, p, len, p0, p1, err);
        heap_caps_free(p);
      }
      shown = "„" + j.t.text + "“";
    } else {   // J_FILE
      std::string fn = file_for_side(j.file, c.side);
      size_t len = 0;
      uint8_t *p = fn.empty() ? nullptr : fs_read_all(std::string(IPX_DIR) + "/" + fn, IPX_FILE_MAX, len);
      if (!p) {
        err = fn.empty() ? tr("Datei nicht gefunden") : tr("Datei zu groß oder nicht lesbar");
        ok = false;
      } else {
        bool gif = lower(fn).find(".gif") != std::string::npos;
        if (!gif && c.lt == 16) {
          err = tr("Bilder gehen auf dieser Anzeige nur als GIF");
          ok = false;
        } else {
          if (slot) select_slot(c, slot, true);
          ok = send_payload(c, gif ? 0x03 : 0x02, 0x00, gif ? 0x02 : 0x00, slot, p, len, p0, p1, err);
        }
        heap_caps_free(p);
      }
      shown = fn;
    }
    if (ok && j.k == J_CMD) {
      Lock l;
      IpxDev *d = find_dev(c.mac);
      if (d) {
        if (j.power >= 0) d->on = j.power;
        if (j.bri >= 0) d->bri = j.bri;
      }
    }
    if (ok) set_status(c.mac, tr("Gesendet"), shown.empty() ? nullptr : &shown);
    else set_status(c.mac, err);
  }
  if (group) {   // alle gleichzeitig starten
    for (auto &c : cs)
      if (c.ok) select_slot(c, slot, false);
    log_i("iPixel: %d Anzeigen gleichzeitig gestartet (Platz %u)", n_ok, slot);
  }
  if (j.k == J_CMD && (j.power >= 0 || j.bri >= 0)) save();
  for (auto &c : cs) drop(c);
  Lock l;
  s_result = n_ok == (int)cs.size() ? std::string(tr("Gesendet")) + ": " + j.what
                                    : std::string(tr("Nicht alle Anzeigen erreicht")) + ": " + j.what;
  s_pct = 100;
  bump();
}

// ---------------------------------------------------------------- Kacheln (pt_ext.h)
std::vector<SatPoint> ipx_points() {
  std::vector<SatPoint> r;
  Lock l;
  for (auto &d : s_devs) {
    SatPoint p;
    p.kind = SP_SWITCH;
    p.idx = d.n;
    p.id = sat_point_id(SP_SWITCH, d.n);
    p.name = d.name.empty() ? std::string("iPixel ") + std::to_string(d.n) : d.name;
    p.cls = SC_BINARY;
    p.ok = true;
    p.on = d.on;
    p.value = d.on ? 1 : 0;
    p.status = d.status.empty() ? d.last : d.status;
    r.push_back(p);
  }
  return r;
}
uint32_t ipx_version() { return s_ver; }
bool ipx_switch(uint8_t idx, bool on, std::string *err) {
  std::string mac;
  {
    Lock l;
    for (auto &d : s_devs)
      if (d.n == idx) mac = d.mac;
  }
  if (mac.empty()) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  std::string e = ipixel_power(mac, on, false);
  if (!e.empty() && err) *err = e;
  return e.empty();
}
const PtExt IPX_EXT = {IPX_SAT_ID, "iPixel (Bluetooth)", ipx_points, ipx_version, ipx_switch};

bool parse_adv(const NimBLEAdvertisedDevice *dev, IpxFound &f) {
  bool hit = false;
  if (dev->haveManufacturerData()) {
    std::string md = dev->getManufacturerData();
    if (md.size() >= 4 && (uint8_t)md[0] == 0x54 && (uint8_t)md[1] == 0x52 && (uint8_t)md[2] == 0x00 &&
        (uint8_t)md[3] == 0x72) {
      hit = true;
      if (md.size() >= 9) {
        f.cid = (uint16_t)((uint8_t)md[4] * 100 + (uint8_t)md[5]);   // App: beide Bytes dezimal aneinander
        f.pid = (uint8_t)md[6];
        f.around = (uint8_t)md[7];
      }
      bool pin4 = (f.cid == 35 && f.pid == 1) || (f.cid == 1 && f.pid == 130);
      if (pin4 && md.size() >= 11) {
        uint32_t v = (((((uint8_t)md[9] << 8) | (uint8_t)md[10]) - 18332) ^ 25434) & 0xFFFF;
        char b[8];
        snprintf(b, sizeof(b), "%04u", (unsigned)(v % 10000));
        f.pin = b;
      }
    }
  }
  if (!hit && dev->haveName() && dev->getName().find("LED_BLE") != std::string::npos) hit = true;
  if (!hit) return false;
  f.mac = lower(dev->getAddress().toString());
  f.type = dev->getAddress().getType();
  f.name = dev->haveName() ? dev->getName() : std::string();
  f.rssi = dev->getRSSI();
  return true;
}

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void ipixel_begin() {
  load();
  pt_ext_add(&IPX_EXT);
  if (!s_devs.empty()) log_i("iPixel: %u Anzeige(n) eingerichtet", (unsigned)s_devs.size());
}
uint32_t ipixel_version() { return s_ver; }
std::vector<IpxDev> ipixel_list() {
  Lock l;
  return s_devs;
}
bool ipixel_get(const std::string &mac, IpxDev &out) {
  Lock l;
  IpxDev *d = find_dev(lower(mac));
  if (d) out = *d;
  return d != nullptr;
}
std::vector<IpxFound> ipixel_found() {
  Lock l;
  std::vector<IpxFound> r = s_found;
  for (auto &f : r) f.configured = find_dev(f.mac) != nullptr;
  return r;
}
void ipixel_search(uint32_t ms) {
  Lock l;
  if (ms) s_found.clear();
  s_search_until = ms ? millis() + ms : 0;
  bump();
}
bool ipixel_searching() {
  Lock l;
  return s_search_until && (int32_t)(s_search_until - millis()) > 0;
}
std::string ipixel_add(const std::string &mac_, uint8_t type, const std::string &name) {
  std::string mac = lower(mac_);
  if (mac.size() != 17) return tr("Ungültige Adresse.");
  {
    Lock l;
    if (find_dev(mac)) return "";
    if (s_devs.size() >= IPX_MAX) return tr("Höchstens 6 LED-Anzeigen.");
    IpxDev d;
    d.mac = mac;
    d.type = type;
    d.name = name;
    for (auto &f : s_found)
      if (f.mac == mac) {
        d.cid = f.cid;
        d.pid = f.pid;
        d.pin = f.pin;
        d.side = f.around == 1 ? 1 : 0;
        if (d.name.empty()) d.name = f.name;
      }
    for (uint8_t k = 1; k <= IPX_MAX && !d.n; k++) {
      bool used = false;
      for (auto &y : s_devs) used |= y.n == k;
      if (!used) d.n = k;
    }
    if (d.name.empty()) d.name = "iPixel " + std::to_string(d.n);
    s_devs.push_back(d);
    bump();
  }
  save();
  return "";
}
void ipixel_remove(const std::string &mac_) {
  std::string mac = lower(mac_);
  {
    Lock l;
    for (size_t i = 0; i < s_devs.size(); i++)
      if (s_devs[i].mac == mac) {
        s_devs.erase(s_devs.begin() + i);
        break;
      }
    bump();
  }
  save();
}
std::string ipixel_set(const std::string &mac_, const std::string &name, int side, int grp, const std::string *pin) {
  std::string mac = lower(mac_);
  {
    Lock l;
    IpxDev *d = find_dev(mac);
    if (!d) return tr("LED-Anzeige nicht gefunden.");
    if (pin && !pin->empty()) {
      for (char c : *pin)
        if (!isdigit((unsigned char)c)) return tr("Die PIN besteht nur aus Ziffern.");
      if (pin->size() != 4 && pin->size() != 6) return tr("Die PIN hat 4 oder 6 Ziffern.");
    }
    if (!name.empty()) d->name = name.substr(0, 40);
    if (side >= 0 && side <= 2) d->side = (uint8_t)side;
    if (grp >= 0 && grp <= 4) d->grp = (uint8_t)grp;
    if (pin) d->pin = *pin;
    bump();
  }
  save();
  return "";
}
std::string ipixel_send_text(const std::string &target, const IpxText &t, bool group_too) {
  Job j;
  j.k = J_TEXT;
  j.macs = targets(target, group_too);
  j.t = t;
  if (j.t.text.size() > 1000) j.t.text.resize(1000);
  j.what = "„" + j.t.text.substr(0, 40) + (j.t.text.size() > 40 ? "…“" : "“");
  return queue_job(std::move(j));
}
std::string ipixel_send_file(const std::string &target, const std::string &file, bool group_too) {
  if (file.empty() || file.find('/') != std::string::npos || file.find("..") != std::string::npos || !is_media(file))
    return tr("Ungültiger Dateiname.");
  if (!sd_ok()) return tr("Keine SD-Karte.");
  if (file_for_side(file, 0).empty()) return tr("Datei nicht gefunden");
  Job j;
  j.k = J_FILE;
  j.macs = targets(target, group_too);
  j.file = file;
  j.what = file;
  return queue_job(std::move(j));
}
std::string ipixel_power(const std::string &target, bool on, bool group_too) {
  Job j;
  j.k = J_CMD;
  j.macs = targets(target, group_too);
  j.cmd = {5, 0, 0x07, 0x01, (uint8_t)(on ? 1 : 0)};
  j.power = on;
  j.what = on ? tr("an") : tr("aus");
  {
    Lock l;   // sofort zeigen (Kachel), Auftrag folgt
    for (auto &m : j.macs)
      if (IpxDev *d = find_dev(m)) d->on = on;
    bump();
  }
  return queue_job(std::move(j));
}
std::string ipixel_brightness(const std::string &target, int pct, bool group_too) {
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  Job j;
  j.k = J_CMD;
  j.macs = targets(target, group_too);
  j.cmd = {5, 0, 0x04, 0x80, (uint8_t)pct};
  j.bri = pct;
  j.what = std::string(tr("Helligkeit")) + " " + std::to_string(pct) + " %";
  return queue_job(std::move(j));
}
std::string ipixel_clock(const std::string &target, int style, bool group_too) {
  time_t now = time(nullptr);
  struct tm tm;
  localtime_r(&now, &tm);
  if (tm.tm_year < 120) return tr("Die Uhrzeit ist noch nicht bekannt.");
  if (style < 1 || style > 8) style = 1;
  Job j;
  j.k = J_CMD;
  j.macs = targets(target, group_too);
  j.cmd = {0x0B, 0, 0x06, 0x01, (uint8_t)style, 1, 1, (uint8_t)(tm.tm_year - 100), (uint8_t)(tm.tm_mon + 1),
           (uint8_t)tm.tm_mday, (uint8_t)(tm.tm_wday == 0 ? 7 : tm.tm_wday)};
  j.what = tr("Uhr");
  return queue_job(std::move(j));
}
std::string ipixel_raw(const std::string &target, const std::vector<uint8_t> &bytes) {
  if (bytes.empty()) return "leer";
  Job j;
  j.k = J_RAW;
  j.macs = targets(target, false);
  j.cmd = bytes;
  j.what = "roh";
  return queue_job(std::move(j));
}
bool ipixel_busy(int *pct, std::string *what) {
  Lock l;
  if (pct) *pct = s_pct;
  if (what) *what = s_what;
  return s_busy || !s_jobs.empty();
}
std::string ipixel_last_result() {
  Lock l;
  return s_result;
}
int ipixel_sync_slot() {
  Lock l;
  return s_slot;
}
void ipixel_set_sync_slot(int slot) {
  if (slot < 1 || slot > 99) return;
  {
    Lock l;
    s_slot = slot;
    bump();
  }
  save();
}
std::vector<std::string> ipixel_files() {
  std::vector<std::string> r;
  if (!sd_ok()) return r;
  for (auto &n : fs_list(IPX_DIR, false)) {
    if (!is_media(n)) continue;
    std::string base, ext;
    split_ext(n, base, ext);
    std::string b = strip_side(base) + ext;   // Seiten-Paare als ein Eintrag
    bool dup = false;
    for (auto &x : r) dup |= lower(x) == lower(b);
    if (!dup) r.push_back(b);
    if (r.size() >= 200) break;
  }
  std::sort(r.begin(), r.end(), [](const std::string &a, const std::string &b) { return lower(a) < lower(b); });
  return r;
}
// Dateiname pruefen: nur Buchstaben, Ziffern, . _ - (Leerzeichen werden _), Bild-/GIF-Endung
static std::string clean_name(const std::string &in) {
  std::string r;
  for (char c : in) {
    if (isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-') r += c;
    else if (c == ' ') r += '_';
  }
  if (r.size() > 60 || r.empty() || r[0] == '.' || r.find("..") != std::string::npos || !is_media(r)) return "";
  return r;
}
std::string ipixel_store_file(const std::string &name, const uint8_t *data, size_t len) {
  std::string n = clean_name(name);
  if (n.empty()) return tr("Ungültiger Dateiname.");
  if (!sd_ok()) return tr("Keine SD-Karte.");
  if (!len || len > IPX_FILE_MAX) return tr("Datei zu groß oder nicht lesbar");
  bool gif = len >= 6 && !memcmp(data, "GIF8", 4), png = len >= 8 && data[0] == 0x89 && data[1] == 'P',
       jpg = len >= 3 && data[0] == 0xFF && data[1] == 0xD8;
  if (!gif && !png && !jpg) return tr("Nur GIF, PNG oder JPG.");
  fs_mkdirs(IPX_DIR);
  if (!fs_write(std::string(IPX_DIR) + "/" + n, data, len)) return tr("Schreiben auf die SD-Karte fehlgeschlagen");
  Lock l;
  bump();
  return "";
}
std::string ipixel_delete_file(const std::string &name) {
  std::string n = clean_name(name);
  if (n.empty()) return tr("Ungültiger Dateiname.");
  std::string base, ext;
  split_ext(n, base, ext);
  std::string b = strip_side(base);
  int k = 0;
  auto rm = [&](const std::string &x) {
    if (unlink((std::string(IPX_DIR) + "/" + x).c_str()) == 0) k++;
  };
  rm(n);
  if (b == base) {   // Paar-Eintrag: auch die Seiten-Dateien
    for (int i = 0; i < 3; i++) {
      rm(b + SUF_L[i] + ext);
      rm(b + SUF_R[i] + ext);
    }
  }
  Lock l;
  bump();
  return k ? "" : tr("Datei nicht gefunden");
}
std::string ipixel_target_of_key(const std::string &key) {
  std::string pre = std::string("satio:") + IPX_SAT_ID + "/switch";
  if (key.rfind(pre, 0) != 0) return "";
  int n = atoi(key.c_str() + pre.size());
  Lock l;
  for (auto &d : s_devs)
    if (d.n == n) return d.mac;
  return "";
}
bool ipixel_is_key(const std::string &key) { return !ipixel_target_of_key(key).empty(); }

// ---------------------------------------------------------------- Bluetooth-Verteiler
bool ipixel_ble_needed() {
  Lock l;
  return !s_jobs.empty() || s_busy || (s_search_until && (int32_t)(s_search_until - millis()) > 0);
}
bool ipixel_on_adv(const NimBLEAdvertisedDevice *dev) {
  IpxFound f;
  if (!parse_adv(dev, f)) return false;
  Lock l;
  if (IpxDev *d = find_dev(f.mac)) {
    d->rssi = f.rssi;
    d->seen_ms = millis();
    d->type = f.type;
  }
  if (s_search_until && (int32_t)(s_search_until - millis()) > 0) {
    for (auto &x : s_found)
      if (x.mac == f.mac) {
        x.rssi = f.rssi;
        if (x.name.empty() && !f.name.empty()) {
          x.name = f.name;
          bump();
        }
        return true;
      }
    if (s_found.size() < 12) {
      s_found.push_back(f);
      bump();
    }
  }
  return true;
}
void ipixel_scan_wanted(bool &, bool &active) {
  Lock l;
  if (s_search_until && (int32_t)(s_search_until - millis()) > 0) active = true;   // Name kommt in der Scan-Antwort
}
bool ipixel_want_connect() {
  Lock l;
  return !s_jobs.empty() && !s_busy && (int32_t)(millis() - s_next_try) >= 0;
}
void ipixel_connect_now() {
  Job j;
  {
    Lock l;
    if (s_jobs.empty()) return;
    j = std::move(s_jobs.front());
    s_jobs.pop_front();
    s_busy = true;
    s_pct = 0;
    s_what = j.what;
    bump();
  }
  run_job(j);
  Lock l;
  s_busy = false;
  s_next_try = millis() + 300;
  bump();
}

// ---------------------------------------------------------------- serieller Befehl "ipixel"
void ipixel_debug(const char *args) {
  while (*args == ' ') args++;
  std::string a = args, cmd, rest;
  size_t sp = a.find(' ');
  cmd = lower(a.substr(0, sp));
  rest = sp == std::string::npos ? "" : a.substr(sp + 1);
  std::string tgt, arg;
  sp = rest.find(' ');
  tgt = rest.substr(0, sp);
  arg = sp == std::string::npos ? "" : rest.substr(sp + 1);
  std::string err;
  if (cmd.empty()) {
    int pct;
    std::string what;
    bool busy = ipixel_busy(&pct, &what);
    log_printf("iPixel: %u Anzeige(n), Gleichstart-Platz %d, %s\n", (unsigned)ipixel_list().size(), ipixel_sync_slot(),
               busy ? ("sendet " + what + " " + std::to_string(pct) + " %").c_str() : "frei");
    for (auto &d : ipixel_list())
      log_printf("  %u %s \"%s\" Typ %02X %ux%u Seite %u Gruppe %u CID %04u PID %u PIN %s RSSI %d – %s\n", d.n, d.mac.c_str(),
                 d.name.c_str(), d.ledtype, d.w, d.h, d.side, d.grp, d.cid, d.pid, d.pin.empty() ? "-" : "ja", d.rssi,
                 d.status.c_str());
    log_printf("Befehle: ipixel suche | ipixel text <ziel> <Text> | ipixel datei <ziel> <name.gif> | ipixel an|aus <ziel>\n"
               "         ipixel hell <ziel> <0-100> | ipixel uhr <ziel> | ipixel roh <ziel> <hex> | ipixel spur an|aus\n"
               "         ziel = MAC, Name, g1..g4 (Gruppe) oder * (alle). Dateien im Ordner %s\n",
               IPX_DIR);
    return;
  }
  if (cmd == "suche" || cmd == "scan") {
    ipixel_search(20000);
    log_printf("iPixel: suche 20 s – danach \"ipixel gefunden\"\n");
    return;
  }
  if (cmd == "gefunden" || cmd == "found") {
    for (auto &f : ipixel_found())
      log_printf("  %s \"%s\" CID %04u PID %u Seite %u %d dBm%s\n", f.mac.c_str(), f.name.c_str(), f.cid, f.pid, f.around,
                 f.rssi, f.configured ? " (eingerichtet)" : "");
    return;
  }
  if (cmd == "spur") {
    Lock l;
    s_trace = lower(tgt) != "aus";
    log_printf("iPixel: Meldungen %s\n", s_trace ? "werden ausgegeben" : "aus");
    return;
  }
  if (cmd == "text") {
    IpxText t;
    t.text = arg;
    err = ipixel_send_text(tgt, t);
  } else if (cmd == "datei" || cmd == "file") {
    err = ipixel_send_file(tgt, arg);
  } else if (cmd == "an" || cmd == "aus") {
    err = ipixel_power(tgt, cmd == "an");
  } else if (cmd == "hell") {
    err = ipixel_brightness(tgt, atoi(arg.c_str()));
  } else if (cmd == "uhr") {
    err = ipixel_clock(tgt, arg.empty() ? 1 : atoi(arg.c_str()));
  } else if (cmd == "roh" || cmd == "raw") {
    std::vector<uint8_t> b;
    std::string h;
    for (char c : arg)
      if (isxdigit((unsigned char)c)) h += c;
    for (size_t i = 0; i + 1 < h.size(); i += 2) b.push_back((uint8_t)strtoul(h.substr(i, 2).c_str(), nullptr, 16));
    {
      Lock l;
      s_trace = true;
    }
    err = ipixel_raw(tgt, b);
  } else {
    log_printf("iPixel: unbekannter Befehl – \"ipixel\" zeigt die Hilfe\n");
    return;
  }
  log_printf(err.empty() ? "iPixel: Auftrag angenommen\n" : "iPixel: %s\n", err.c_str());
}
#endif
