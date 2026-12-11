// Starlink lokal – siehe starlink.h und docs/protokolle/starlink_grpc.md
//
// Ablauf je Abfrage: TCP zu Port 9200, HTTP/2-Vorspann + SETTINGS, HEADERS (HPACK nur als Klartext ohne Tabelle),
// DATA mit gRPC-Nachricht (0 + Laenge BE32 + Protobuf), Antwort aus DATA-Rahmen sammeln bis zum Trailer.
// Request:  get_status = 1004 (leer), dish_stow = 2002 { unstow = 1 }, reboot = 1001
// Response: dish_get_status = 2004 → device_info 1 { software_version 3 }, device_state 2 { uptime_s 1 },
//   pop_ping_drop_rate 1003 f, obstruction_stats 1004 { fraction_obstructed 1 f, currently_obstructed 5 b },
//   alerts 1005 { 1 motors_stuck, 2 thermal_shutdown, 3 thermal_throttle, 4 unexpected_location,
//   5 mast_not_near_vertical, 6 slow_ethernet_speeds }, downlink 1007 f, uplink 1008 f, latency 1009 f,
//   stow_requested 1010 b, azimuth 1011 f, elevation 1012 f, outage 1014 { cause 1 }, gps 1015 { valid 1, sats 2 },
//   eth_speed_mbps 1016, is_snr_above_noise_floor 1018
#include "app_config.h"
#include "starlink.h"
#if WITH_STARLINK
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <string.h>
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t POLL_MS = 10000, LOST_MS = 45000;
const uint16_t PORT = 9200;

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
bool s_on = false, s_ctl = false;
std::string s_host = "192.168.100.1";
std::string s_status;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
int8_t s_want_stow = -1;   // 1 verstauen, 0 ausfahren

struct St {
  bool has = false;
  float down = NAN, up = NAN, lat = NAN, drop = NAN, obst = NAN, az = NAN, el = NAN;
  double uptime = NAN;
  int sats = -1, eth = -1, cause = -1;
  bool gps = false, obst_now = false, stowed = false, snr_ok = true;
  uint32_t alerts = 0;
  std::string sw;
  uint32_t ms = 0;
} s_st;

void set_status(const std::string &t) {
  Lock l;
  if (s_status != t) {
    s_status = t;
    s_ver++;
  }
}

// ---------------------------------------------------------------- Protobuf lesen
struct Pb {
  const uint8_t *p, *e;
  bool varint(uint64_t &v) {
    v = 0;
    for (int s = 0; p < e && s < 64; s += 7) {
      uint8_t b = *p++;
      v |= (uint64_t)(b & 0x7F) << s;
      if (!(b & 0x80)) return true;
    }
    return false;
  }
  // naechstes Feld: Nummer, Typ; bei LEN sub/len, sonst Zahl in v (I32 roh in v)
  bool next(uint32_t &f, uint8_t &t, uint64_t &v, const uint8_t *&sub, size_t &len) {
    if (p >= e) return false;
    uint64_t k;
    if (!varint(k)) return false;
    f = (uint32_t)(k >> 3);
    t = k & 7;
    switch (t) {
      case 0: return varint(v);
      case 1:
        if (e - p < 8) return false;
        memcpy(&v, p, 8);
        p += 8;
        return true;
      case 2:
        if (!varint(v) || (uint64_t)(e - p) < v) return false;
        sub = p;
        len = (size_t)v;
        p += len;
        return true;
      case 5: {
        if (e - p < 4) return false;
        uint32_t x;
        memcpy(&x, p, 4);
        v = x;
        p += 4;
        return true;
      }
      default: return false;
    }
  }
};
float f32(uint64_t v) {
  uint32_t x = (uint32_t)v;
  float f;
  memcpy(&f, &x, 4);
  return f;
}

void parse_status(const uint8_t *d, size_t n, St &s) {
  Pb pb{d, d + n};
  uint32_t f;
  uint8_t t;
  uint64_t v = 0;
  const uint8_t *sub = nullptr;
  size_t len = 0;
  while (pb.next(f, t, v, sub, len)) {
    Pb in{sub, sub + len};
    uint32_t f2;
    uint8_t t2;
    uint64_t v2 = 0;
    const uint8_t *s2 = nullptr;
    size_t l2 = 0;
    switch (f) {
      case 1:   // device_info
        if (t == 2)
          while (in.next(f2, t2, v2, s2, l2))
            if (f2 == 3 && t2 == 2) s.sw.assign((const char *)s2, l2 > 40 ? 40 : l2);
        break;
      case 2:   // device_state
        if (t == 2)
          while (in.next(f2, t2, v2, s2, l2))
            if (f2 == 1 && t2 == 0) s.uptime = (double)v2;
        break;
      case 1003: if (t == 5) s.drop = f32(v); break;
      case 1004:   // obstruction_stats
        if (t == 2)
          while (in.next(f2, t2, v2, s2, l2)) {
            if (f2 == 1 && t2 == 5) s.obst = f32(v2);
            if (f2 == 5 && t2 == 0) s.obst_now = v2 != 0;
          }
        break;
      case 1005:   // alerts
        if (t == 2)
          while (in.next(f2, t2, v2, s2, l2))
            if (t2 == 0 && v2 && f2 < 32) s.alerts |= 1u << f2;
        break;
      case 1007: if (t == 5) s.down = f32(v); break;
      case 1008: if (t == 5) s.up = f32(v); break;
      case 1009: if (t == 5) s.lat = f32(v); break;
      case 1010: if (t == 0) s.stowed = v != 0; break;
      case 1011: if (t == 5) s.az = f32(v); break;
      case 1012: if (t == 5) s.el = f32(v); break;
      case 1014:   // outage
        if (t == 2) {
          s.cause = 0;
          while (in.next(f2, t2, v2, s2, l2))
            if (f2 == 1 && t2 == 0) s.cause = (int)v2;
        }
        break;
      case 1015:   // gps_stats
        if (t == 2)
          while (in.next(f2, t2, v2, s2, l2)) {
            if (f2 == 1 && t2 == 0) s.gps = v2 != 0;
            if (f2 == 2 && t2 == 0) s.sats = (int)v2;
          }
        break;
      case 1016: if (t == 0) s.eth = (int)v; break;
      case 1018: if (t == 0) s.snr_ok = v != 0; break;
      default: break;
    }
  }
}

// ---------------------------------------------------------------- HTTP/2 (h2c, Vorwissen) + gRPC
void frame(WiFiClient &c, uint8_t type, uint8_t flags, uint32_t stream, const uint8_t *d, size_t n) {
  uint8_t h[9] = {(uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n, type, flags,
                  (uint8_t)(stream >> 24), (uint8_t)(stream >> 16), (uint8_t)(stream >> 8), (uint8_t)stream};
  c.write(h, 9);
  if (n) c.write(d, n);
}
void hp_str(std::string &o, const char *s) {
  size_t n = strlen(s);
  o += (char)n;   // < 127, ohne Huffman
  o += s;
}

// Eine Anfrage (Protobuf), Antwort-Protobuf in out. true = gRPC-Antwort gelesen.
bool call(const std::string &host, const uint8_t *req, size_t rn, std::string &out, std::string &err) {
  WiFiClient c;
  if (WiFi.status() != WL_CONNECTED) {
    err = tr("Kein WLAN – Panel mit dem Starlink-WLAN verbinden");
    return false;
  }
  if (!c.connect(host.c_str(), PORT, 5000)) {
    err = std::string(tr("Schüssel nicht erreichbar:")) + " " + host + ":" + std::to_string(PORT);
    return false;
  }
  c.setNoDelay(true);
  c.write((const uint8_t *)"PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n", 24);
  frame(c, 4, 0, 0, nullptr, 0);   // SETTINGS (Vorgaben)
  std::string hb;
  hb += (char)0x83;   // :method POST
  hb += (char)0x86;   // :scheme http
  hb += (char)0x04;   // :path (Name aus Tabelle 4, Wert Klartext)
  hp_str(hb, "/SpaceX.API.Device.Device/Handle");
  hb += (char)0x01;   // :authority
  std::string auth = host + ":" + std::to_string(PORT);
  hp_str(hb, auth.c_str());
  hb += (char)0x0F;   // content-type (Tabelle 31)
  hb += (char)0x10;
  hp_str(hb, "application/grpc");
  hb += (char)0x00;   // te: trailers (neuer Name)
  hp_str(hb, "te");
  hp_str(hb, "trailers");
  frame(c, 1, 0x04, 1, (const uint8_t *)hb.data(), hb.size());   // HEADERS, END_HEADERS
  std::string body;
  body += (char)0;
  body += (char)(rn >> 24);
  body += (char)(rn >> 16);
  body += (char)(rn >> 8);
  body += (char)rn;
  body.append((const char *)req, rn);
  frame(c, 0, 0x01, 1, (const uint8_t *)body.data(), body.size());   // DATA, END_STREAM
  // Antwort lesen
  std::string data;
  uint32_t t0 = millis();
  uint8_t h[9];
  bool done = false;
  while (!done && millis() - t0 < 6000 && !s_stop) {
    if (c.available() < 9) {
      if (!c.connected()) break;
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    c.read(h, 9);
    size_t n = (h[0] << 16) | (h[1] << 8) | h[2];
    uint8_t type = h[3], fl = h[4];
    uint32_t sid = ((h[5] & 0x7F) << 24) | (h[6] << 16) | (h[7] << 8) | h[8];
    if (n > 16384) break;
    std::string pl;
    pl.resize(n);
    size_t got = 0;
    while (got < n && millis() - t0 < 6000) {
      int r = c.read((uint8_t *)&pl[got], n - got);
      if (r > 0) got += r;
      else if (!c.connected()) break;
      else vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (got < n) break;
    if (type == 4 && !(fl & 1)) frame(c, 4, 0x01, 0, nullptr, 0);   // SETTINGS bestaetigen
    else if (type == 6 && !(fl & 1)) frame(c, 6, 0x01, 0, (const uint8_t *)pl.data(), pl.size());   // PING
    else if (type == 0 && sid == 1) {
      size_t off = 0, pad = 0;
      if (fl & 0x08) {   // PADDED
        pad = (uint8_t)pl[0];
        off = 1;
      }
      if (n >= off + pad) data.append(pl, off, n - off - pad);
      if (data.size() > 8192) break;
      if (fl & 0x01) done = true;
    } else if (type == 1 && sid == 1 && (fl & 0x01)) done = true;   // Trailer
    else if (type == 3 || type == 7) break;                          // RST_STREAM, GOAWAY
  }
  c.stop();
  if (data.size() < 5) {
    err = tr("Schüssel antwortet nicht (gRPC)");
    return false;
  }
  size_t ml = ((uint8_t)data[1] << 24) | ((uint8_t)data[2] << 16) | ((uint8_t)data[3] << 8) | (uint8_t)data[4];
  if (data[0] != 0 || data.size() < 5 + ml) {
    err = tr("Antwort unvollständig");
    return false;
  }
  out = data.substr(5, ml);
  return true;
}

bool poll(const std::string &host) {
  const uint8_t req[] = {0xE2, 0x3E, 0x00};   // Feld 1004 (LEN), leer
  std::string resp, err;
  if (!call(host, req, sizeof(req), resp, err)) {
    set_status(err);
    return false;
  }
  Pb pb{(const uint8_t *)resp.data(), (const uint8_t *)resp.data() + resp.size()};
  uint32_t f;
  uint8_t t;
  uint64_t v;
  const uint8_t *sub = nullptr;
  size_t len = 0;
  while (pb.next(f, t, v, sub, len)) {
    if (f == 2004 && t == 2) {
      St s;
      parse_status(sub, len, s);
      s.has = true;
      s.ms = millis();
      Lock l;
      s_st = s;
      s_ver++;
      set_status(tr("Verbunden"));
      return true;
    }
  }
  set_status(tr("Keine Statusdaten in der Antwort"));
  return false;
}

void stow(const std::string &host, bool on) {
  // dish_stow = 2002: Tag (2002<<3)|2 = 16018 = 0x92 0x7D; unstow = 1 → 08 01
  uint8_t req_stow[] = {0x92, 0x7D, 0x00}, req_unstow[] = {0x92, 0x7D, 0x02, 0x08, 0x01};
  std::string resp, err;
  bool ok = on ? call(host, req_stow, sizeof(req_stow), resp, err) : call(host, req_unstow, sizeof(req_unstow), resp, err);
  log_i("Starlink: %s %s", on ? "verstauen" : "ausfahren", ok ? "ok" : err.c_str());
}

void task(void *) {
  uint32_t last = 0;
  bool first = true;
  while (!s_stop) {
    std::string host;
    int8_t want;
    {
      Lock l;
      host = s_host;
      want = s_want_stow;
      s_want_stow = -1;
    }
    if (want >= 0) {
      stow(host, want == 1);
      first = true;
    }
    if (first || millis() - last >= POLL_MS) {
      first = false;
      last = millis();
      poll(host);
    }
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500));
  }
  {
    Lock l;   // eigener Block: vTaskDelete kehrt nicht zurueck, die Sperre muss vorher frei sein
    s_task = nullptr;
  }
  vTaskDelete(nullptr);
}

void start() {
  Lock l;
  if (s_task || !s_on) return;
  s_stop = false;
  xTaskCreate(task, "starlink", 6144, nullptr, 1, &s_task);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
const char *cause_text(int c) {
  switch (c) {
    case 1: return "startet";
    case 2: return "verstaut";
    case 3: return "Überhitzt – abgeschaltet";
    case 4: return "kein Zeitplan";
    case 5: return "keine Satelliten";
    case 6: return "Hindernis";
    case 7: return "kein Empfang";
    case 8: return "keine Pings";
    case 9: return "Motor bewegt sich";
    case 10: return "Kabeltest";
    case 11: return "Ruhezustand";
    case 13: return "sucht Himmel";
    case 14: return "Funk gesperrt";
    default: return "Störung";
  }
}

std::vector<SatPoint> sk_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_on) return r;
  const St &s = s_st;
  bool ok = s.has && millis() - s.ms < LOST_MS;
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, float v, bool on) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && (k == SP_SWITCH || k == SP_INPUT || !isnan(v));
    p.value = v;
    p.on = on;
    p.age_s = s.ms ? (int32_t)((millis() - s.ms) / 1000) : -1;
    if (!ok) p.status = s_status.empty() ? std::string(tr(TXT_SAT_OFFLINE)) : s_status;
    r.push_back(p);
  };
  add(SP_ANALOG, 1, tr("Download"), SC_NONE, "Mbit/s", isnan(s.down) ? NAN : s.down / 1e6f, false);
  add(SP_ANALOG, 2, tr("Upload"), SC_NONE, "Mbit/s", isnan(s.up) ? NAN : s.up / 1e6f, false);
  add(SP_ANALOG, 3, tr("Latenz"), SC_NONE, "ms", s.lat, false);
  add(SP_ANALOG, 4, tr("Paketverlust"), SC_LEVEL, "%", isnan(s.drop) ? NAN : s.drop * 100, false);
  add(SP_ANALOG, 5, tr("Hindernisse"), SC_LEVEL, "%", isnan(s.obst) ? NAN : s.obst * 100, false);
  add(SP_ANALOG, 6, tr("Azimut"), SC_NONE, "°", s.az, false);
  add(SP_ANALOG, 7, tr("Neigung"), SC_NONE, "°", s.el, false);
  add(SP_ANALOG, 8, tr("Laufzeit"), SC_NONE, "h", isnan(s.uptime) ? NAN : (float)(s.uptime / 3600.0), false);
  add(SP_ANALOG, 9, tr("GPS-Satelliten"), SC_NONE, "", s.sats >= 0 ? (float)s.sats : NAN, false);
  add(SP_ANALOG, 10, tr("Ethernet"), SC_NONE, "Mbit/s", s.eth >= 0 ? (float)s.eth : NAN, false);
  bool online = ok && s.cause < 0;
  add(SP_INPUT, 1, tr("Starlink online"), SC_ONOFF, "", online ? 1 : 0, online);
  if (ok) r.back().status = s.cause >= 0 ? std::string(tr(cause_text(s.cause))) : (s.sw.empty() ? "" : s.sw);
  add(SP_INPUT, 2, tr("Hindernis jetzt"), SC_BINARY, "", s.obst_now ? 1 : 0, s.obst_now);
  bool warn = s.alerts != 0;
  add(SP_INPUT, 3, tr("Starlink Warnung"), SC_BINARY, "", warn ? 1 : 0, warn);
  if (ok && warn) {
    static const char *names[7] = {"", "Motor klemmt", "Überhitzt", "Gedrosselt (Hitze)", "Unerwarteter Ort",
                                   "Mast nicht senkrecht", "Ethernet langsam"};
    std::string t;
    for (int i = 1; i < 7; i++)
      if (s.alerts & (1u << i)) t += (t.empty() ? "" : ", ") + std::string(tr(names[i]));
    r.back().status = t.empty() ? std::string(tr("Warnung")) : t;
  }
  if (s_ctl) add(SP_SWITCH, 1, tr("Starlink verstaut"), SC_BINARY, "", s.stowed ? 1 : 0, s.stowed);
  return r;
}
uint32_t sk_version() { return s_ver; }
bool sk_switch(uint8_t idx, bool on, std::string *err) {
  Lock l;
  if (idx != 1 || !s_ctl || !s_task) {
    if (err) *err = tr("Verstauen ist nicht erlaubt (Einstellungen → Fahrzeug).");
    return false;
  }
  s_want_stow = on ? 1 : 0;
  xTaskNotifyGive(s_task);
  return true;
}
const PtExt SK_EXT = {STARLINK_SAT_ID, "Starlink (WLAN)", sk_points, sk_version, sk_switch};

void save() {
  Preferences p;
  if (!p.begin("starlink", false)) return;
  p.putBool("on", s_on);
  p.putBool("ctl", s_ctl);
  p.putString("host", s_host.c_str());
  p.end();
}

}   // namespace

void starlink_begin() {
  Preferences p;
  if (p.begin("starlink", true)) {
    s_on = p.getBool("on", false);
    s_ctl = p.getBool("ctl", false);
    s_host = p.getString("host", "192.168.100.1").c_str();
    p.end();
  }
  pt_ext_add(&SK_EXT);
  if (s_on) start();
}
bool starlink_on() { Lock l; return s_on; }
bool starlink_ctl() { Lock l; return s_ctl; }
std::string starlink_host() { Lock l; return s_host; }
std::string starlink_status() {
  Lock l;
  if (!s_on) return "";
  return s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
}
void starlink_set(bool on, bool ctl, const std::string &host) {
  {
    Lock l;
    if (!host.empty() && host.size() < 64) s_host = host;
    s_on = on;
    s_ctl = ctl;
    s_ver++;
    if (!on) {
      s_stop = true;
      if (s_task) xTaskNotifyGive(s_task);
      s_st = St();
      s_status.clear();
    }
  }
  save();
  if (on) {
    for (int i = 0; i < 80; i++) {
      {
        Lock l;
        if (!s_task || !s_stop) break;
      }
      vTaskDelay(pdMS_TO_TICKS(50));
    }
    start();
  }
}

#endif
