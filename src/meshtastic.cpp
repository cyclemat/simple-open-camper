// Meshtastic-Funkgeraet – siehe meshtastic.h und docs/protokolle/meshtastic.md
#include "app_config.h"
#include "panel_pins.h"
#include "meshtastic.h"
#if WITH_MESHTASTIC
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <ctype.h>
#include <deque>
#include "psram_alloc.h"
#include <math.h>
#include <time.h>
#include <mutex>
#include <string.h>
#include "driver/gpio.h"
#include "soc/soc_caps.h"
#include "esp_random.h"
#include "serport.h"
#include "gps.h"
#include "modem.h"
#include "nbus.h"
#include "masscombi.h"
#include "btmod.h"
#include "lin_heat.h"
#include "cibus.h"
#include "votronic.h"
#include "hobby.h"
#include "zb_direct.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint8_t START1 = 0x94, START2 = 0xC3;   // Rahmen: 0x94 0xC3 Laenge(2, BE) Protobuf
const size_t MAX_FRAME = 512;
const uint32_t BCAST = 0xFFFFFFFF;
const size_t MAX_NODES = 40;
const size_t MAX_TEXT = 200;                  // Meshtastic erlaubt ~228 Byte Nutzdaten
const size_t MAX_QUEUE = 8;
const uint32_t GAP_MS = 3000;                 // Abstand zwischen zwei Nachrichten
const uint32_t DUP_MS = 60000;                // gleiche Nachricht an dasselbe Ziel hoechstens 1x je Minute
const int PER_HOUR = 30;
const uint32_t HB_MS = 300000;                // Lebenszeichen an das Geraet
const uint32_t CFG_WAIT_MS = 15000;           // so lange auf die Konfiguration warten
const uint32_t IDLE_MS = 900000;              // so lange nichts empfangen -> Konfiguration neu anfordern
const uint32_t BAUDS[] = {115200, 57600, 38400, 19200, 9600};
const uint32_t POS_ASK_MS = 30000;            // GPS-Quelle Meshtastic: eigene Position so oft beim Geraet anfragen
const uint32_t POS_FRESH_MS = 1800000;        // verfolgter Knoten: Position gilt 30 min als aktuell
// Protobuf-Feldnummern (meshtastic/protobufs mesh.proto)
enum : uint32_t {
  TR_PACKET = 1, TR_WANT_CONFIG = 3, TR_HEARTBEAT = 7,                                      // ToRadio
  FR_PACKET = 2, FR_MY_INFO = 3, FR_NODE_INFO = 4, FR_CONFIG_DONE = 7, FR_REBOOTED = 8,     // FromRadio
  MP_FROM = 1, MP_TO = 2, MP_CHANNEL = 3, MP_DECODED = 4, MP_ID = 6, MP_HOP_LIMIT = 9, MP_WANT_ACK = 10,   // MeshPacket
  DT_PORTNUM = 1, DT_PAYLOAD = 2, DT_WANT_RESPONSE = 3,                                     // Data
  PORT_TEXT = 1, PORT_POS = 3,                                                              // TEXT_MESSAGE_APP, POSITION_APP
  NI_POSITION = 3,                                                                          // NodeInfo.position
};

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
};

struct Out {
  uint32_t to;
  uint8_t ch;
  std::string text;
};
struct Recent {
  uint32_t to;
  std::string text;
  uint32_t ms;
};

MeshCfg s_cfg;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
LazyPsDeque<Out> s_q;
std::vector<Recent> s_recent;
LazyPsDeque<uint32_t> s_hour;
bool s_conn = false;
uint32_t s_my = 0;
std::vector<MeshNode> s_nodes;
std::string s_status;
uint32_t s_sent = 0, s_dropped = 0;
std::string s_last_sent, s_last_err, s_rx, s_rx_from;
uint32_t s_rx_ms = 0;
volatile bool s_want_pos = false;   // GPS-Quelle Meshtastic: eigene Position regelmaessig anfragen
uint32_t s_pver = 1;                // Positionen/verfolgte Knoten geaendert (pt_ext)

void set_status(const std::string &t) {
  Lock l;
  s_status = t;
}

// ---------------------------------------------------------------- Protobuf (nur was gebraucht wird)
void pb_varint(std::string &b, uint64_t v) {
  do {
    uint8_t c = v & 0x7F;
    v >>= 7;
    if (v) c |= 0x80;
    b += (char)c;
  } while (v);
}
void pb_tag(std::string &b, uint32_t f, uint8_t wt) { pb_varint(b, ((uint64_t)f << 3) | wt); }
void pb_uint(std::string &b, uint32_t f, uint64_t v) {
  pb_tag(b, f, 0);
  pb_varint(b, v);
}
void pb_fixed32(std::string &b, uint32_t f, uint32_t v) {
  pb_tag(b, f, 5);
  for (int i = 0; i < 4; i++) b += (char)(v >> (8 * i));
}
void pb_bytes(std::string &b, uint32_t f, const std::string &d) {
  pb_tag(b, f, 2);
  pb_varint(b, d.size());
  b += d;
}

struct PbField {
  uint32_t f = 0;
  uint8_t wt = 0;
  uint64_t v = 0;
  const uint8_t *d = nullptr;
  size_t n = 0;
};
bool pb_varint_rd(const uint8_t *&p, const uint8_t *e, uint64_t &v) {
  v = 0;
  for (int s = 0; s < 64; s += 7) {
    if (p >= e) return false;
    uint8_t c = *p++;
    v |= (uint64_t)(c & 0x7F) << s;
    if (!(c & 0x80)) return true;
  }
  return false;
}
bool pb_next(const uint8_t *&p, const uint8_t *e, PbField &o) {
  uint64_t t;
  if (p >= e || !pb_varint_rd(p, e, t)) return false;
  o.f = (uint32_t)(t >> 3);
  o.wt = t & 7;
  o.d = nullptr;
  o.n = 0;
  o.v = 0;
  switch (o.wt) {
    case 0:
      return pb_varint_rd(p, e, o.v);
    case 1:
      if (e - p < 8) return false;
      o.d = p;
      o.n = 8;
      p += 8;
      return true;
    case 2: {
      uint64_t n;
      if (!pb_varint_rd(p, e, n) || n > (uint64_t)(e - p)) return false;
      o.d = p;
      o.n = (size_t)n;
      p += n;
      return true;
    }
    case 5:
      if (e - p < 4) return false;
      o.d = p;
      o.n = 4;
      o.v = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
      p += 4;
      return true;
    default:
      return false;
  }
}
std::string pb_str(const PbField &f, size_t max) {   // Text bereinigen (Steuerzeichen raus, Laenge begrenzen)
  std::string s;
  for (size_t i = 0; i < f.n && s.size() < max; i++) {
    uint8_t c = f.d[i];
    s += (char)(c < 0x20 ? ' ' : c);
  }
  return s;
}

std::string node_id(uint32_t n) {
  char b[12];
  snprintf(b, sizeof b, "!%08lx", (unsigned long)n);
  return b;
}
std::string node_name(uint32_t n) {   // unter Lock
  for (auto &x : s_nodes)
    if (x.num == n) return x.lname.empty() ? (x.sname.empty() ? node_id(n) : x.sname) : x.lname;
  return node_id(n);
}

// ---------------------------------------------------------------- Positionen
// Position (mesh.proto): 1 latitude_i sfixed32 (1e-7 Grad), 2 longitude_i, 3 altitude int32 (m), 4 time fixed32,
// 15 ground_speed (km/h), 16 ground_track (Firmware: 1e-5 Grad, laut .proto 1/100 Grad), 19 sats_in_view
bool parse_pos(const uint8_t *p, size_t n, MeshPos &o) {
  const uint8_t *e = p + n;
  PbField f;
  bool la = false, lo = false;
  int32_t lat = 0, lon = 0;
  while (pb_next(p, e, f)) {
    if (f.f == 1 && f.wt == 5) {
      lat = (int32_t)(uint32_t)f.v;
      la = true;
    } else if (f.f == 2 && f.wt == 5) {
      lon = (int32_t)(uint32_t)f.v;
      lo = true;
    } else if (f.f == 3 && f.wt == 0) o.alt = (float)(int32_t)(uint32_t)f.v;
    else if (f.f == 4 && f.wt == 5) o.time = (uint32_t)f.v;
    else if (f.f == 15 && f.wt == 0) o.kmh = (float)f.v;
    else if (f.f == 16 && f.wt == 0) o.course = f.v > 36000 ? (float)(f.v / 100000.0) : (float)(f.v / 100.0);
    else if (f.f == 19 && f.wt == 0) o.sats = (int)f.v;
  }
  if (!la || !lo || (!lat && !lon)) return false;   // 0/0 = Geraet kennt keine Position
  o.lat = lat * 1e-7;
  o.lon = lon * 1e-7;
  if (fabs(o.lat) > 90 || fabs(o.lon) > 180) return false;
  // Empfangszeit; kennt das Panel die Uhrzeit, nach dem Zeitstempel der Meldung zurueckdatieren (die Geraeteliste
  // enthaelt auch Stunden alte Positionen)
  uint32_t now = millis();
  o.ms = now | 1;
  time_t t = time(nullptr);
  if (o.time > 1700000000u && t > 1700000000 && (uint32_t)t > o.time) {
    uint64_t back = (uint64_t)((uint32_t)t - o.time) * 1000u;
    o.ms = back >= now ? 1 : (uint32_t)(now - back) | 1;
  }
  return true;
}

// Abstand (m, Haversine – auch fuer viele km) und Richtung (Grad) von a nach b
double geo_dist(double la1, double lo1, double la2, double lo2) {
  const double R = 6371000.0, rad = M_PI / 180.0;
  double dla = (la2 - la1) * rad, dlo = (lo2 - lo1) * rad;
  double h = sin(dla / 2) * sin(dla / 2) + cos(la1 * rad) * cos(la2 * rad) * sin(dlo / 2) * sin(dlo / 2);
  return 2 * R * asin(sqrt(h > 1 ? 1 : h));
}
double geo_bearing(double la1, double lo1, double la2, double lo2) {
  const double rad = M_PI / 180.0;
  double y = sin((lo2 - lo1) * rad) * cos(la2 * rad);
  double x = cos(la1 * rad) * sin(la2 * rad) - sin(la1 * rad) * cos(la2 * rad) * cos((lo2 - lo1) * rad);
  double b = atan2(y, x) / rad;
  return b < 0 ? b + 360 : b;
}

// Position eines Knotens eintragen (unter Lock); Geschwindigkeit aus zwei Positionen, wenn das Geraet keine mitschickt
void set_pos(uint32_t num, const MeshPos &np) {
  if (!num) return;
  MeshNode *x = nullptr;
  for (auto &k : s_nodes)
    if (k.num == num) x = &k;
  if (!x) {
    if (s_nodes.size() >= MAX_NODES) return;
    MeshNode nd;
    nd.num = num;
    s_nodes.push_back(nd);
    x = &s_nodes.back();
  }
  MeshPos q = np;
  const MeshPos &old = x->pos;
  if (old.ms && q.time && old.time && q.time < old.time) return;   // aeltere Meldung (z. B. Geraeteliste) nach einer neueren
  if (isnan(q.kmh) && old.ms && q.ms - old.ms >= 5000) {
    double dt = (q.time && old.time && q.time > old.time) ? (double)(q.time - old.time) : (q.ms - old.ms) / 1000.0;
    if (dt >= 5 && dt <= 600) q.kmh = (float)(geo_dist(old.lat, old.lon, q.lat, q.lon) / dt * 3.6);
  }
  if (isnan(q.course) && old.ms && geo_dist(old.lat, old.lon, q.lat, q.lon) > 20)
    q.course = (float)geo_bearing(old.lat, old.lon, q.lat, q.lon);
  x->pos = q;
  s_pver++;
}

// ---------------------------------------------------------------- Empfangene Rahmen (FromRadio)
void on_node(const uint8_t *p, size_t n) {
  const uint8_t *e = p + n;
  PbField f;
  MeshNode nd;
  while (pb_next(p, e, f)) {
    if (f.f == 1 && f.wt == 0) nd.num = (uint32_t)f.v;
    else if (f.f == 2 && f.wt == 2) {   // User
      const uint8_t *q = f.d, *qe = f.d + f.n;
      PbField u;
      while (pb_next(q, qe, u)) {
        if (u.f == 2 && u.wt == 2) nd.lname = pb_str(u, 39);
        else if (u.f == 3 && u.wt == 2) nd.sname = pb_str(u, 8);
      }
    } else if (f.f == NI_POSITION && f.wt == 2) {
      MeshPos q;
      if (parse_pos(f.d, f.n, q)) nd.pos = q;
    }
  }
  if (!nd.num) return;
  Lock l;
  for (auto &x : s_nodes)
    if (x.num == nd.num) {
      if (!nd.lname.empty() || !nd.sname.empty()) {
        x.lname = nd.lname;
        x.sname = nd.sname;
      }
      if (nd.pos.ms) set_pos(nd.num, nd.pos);
      return;
    }
  if (s_nodes.size() < MAX_NODES) {
    MeshPos q = nd.pos;
    nd.pos = MeshPos();
    s_nodes.push_back(nd);
    if (q.ms) set_pos(nd.num, q);
  }
}

void on_packet(const uint8_t *p, size_t n) {
  const uint8_t *e = p + n;
  PbField f;
  uint32_t from = 0, to = 0, port = 0;
  std::string text;
  bool has_text = false;
  const uint8_t *pl = nullptr;
  size_t pl_n = 0;
  while (pb_next(p, e, f)) {
    if (f.f == MP_FROM && f.wt == 5) from = (uint32_t)f.v;
    else if (f.f == MP_TO && f.wt == 5) to = (uint32_t)f.v;
    else if (f.f == MP_DECODED && f.wt == 2) {
      const uint8_t *q = f.d, *qe = f.d + f.n;
      PbField d;
      while (pb_next(q, qe, d)) {
        if (d.f == DT_PORTNUM && d.wt == 0) port = (uint32_t)d.v;
        else if (d.f == DT_PAYLOAD && d.wt == 2) {
          text = pb_str(d, MAX_TEXT);
          has_text = true;
          pl = d.d;
          pl_n = d.n;
        }
      }
    }
  }
  if (port == PORT_POS && pl) {   // Positionsmeldung eines Knotens (auch die eigene bzw. die Antwort auf unsere Anfrage)
    MeshPos q;
    if (parse_pos(pl, pl_n, q)) {
      Lock l;
      set_pos(from, q);
    }
    return;
  }
  if (port != PORT_TEXT || !has_text) return;
  Lock l;
  if (from == s_my) return;   // eigene Nachricht (Echo)
  if (to != BCAST && to != s_my) return;
  s_rx = text;
  s_rx_from = node_name(from);
  s_rx_ms = millis();
  log_i("Meshtastic: Nachricht von %s: %s", s_rx_from.c_str(), s_rx.c_str());
}

void on_frame(const uint8_t *p, size_t n) {
  const uint8_t *e = p + n;
  PbField f;
  while (pb_next(p, e, f)) {
    if (f.f == FR_PACKET && f.wt == 2) on_packet(f.d, f.n);
    else if (f.f == FR_NODE_INFO && f.wt == 2) on_node(f.d, f.n);
    else if (f.f == FR_MY_INFO && f.wt == 2) {
      const uint8_t *q = f.d, *qe = f.d + f.n;
      PbField m;
      while (pb_next(q, qe, m))
        if (m.f == 1 && m.wt == 0) {
          Lock l;
          s_my = (uint32_t)m.v;
        }
    } else if (f.f == FR_CONFIG_DONE && f.wt == 0) {
      Lock l;
      s_conn = true;
      s_status = tr("Verbunden");
    } else if (f.f == FR_REBOOTED) {
      Lock l;
      s_conn = false;   // Task fordert die Konfiguration neu an
    }
  }
}

// ---------------------------------------------------------------- Senden (ToRadio)
void send_frame(Stream &io, const std::string &pb) {
  uint8_t h[4] = {START1, START2, (uint8_t)(pb.size() >> 8), (uint8_t)pb.size()};
  io.write(h, 4);
  io.write((const uint8_t *)pb.data(), pb.size());
}
void want_config(Stream &io) {
  uint8_t wake[32];
  memset(wake, START2, sizeof wake);   // weckt ein schlafendes Geraet und bringt seinen Leser in Tritt (wie die Python-Bibliothek)
  io.write(wake, sizeof wake);
  vTaskDelay(pdMS_TO_TICKS(100));
  std::string b;
  pb_uint(b, TR_WANT_CONFIG, (esp_random() & 0x7FFFFFFF) | 1);
  send_frame(io, b);
}
void heartbeat(Stream &io) {
  std::string b;
  pb_tag(b, TR_HEARTBEAT, 2);
  pb_varint(b, 0);
  send_frame(io, b);
}
void send_text(Stream &io, const Out &o) {
  std::string data, pkt, b;
  pb_uint(data, DT_PORTNUM, PORT_TEXT);
  pb_bytes(data, DT_PAYLOAD, o.text);
  pb_fixed32(pkt, MP_TO, o.to);
  if (o.ch) pb_uint(pkt, MP_CHANNEL, o.ch);
  pb_bytes(pkt, MP_DECODED, data);
  pb_fixed32(pkt, MP_ID, esp_random() | 1);
  pb_uint(pkt, MP_HOP_LIMIT, 3);
  if (o.to != BCAST) pb_uint(pkt, MP_WANT_ACK, 1);
  pb_bytes(b, TR_PACKET, pkt);
  send_frame(io, b);
}

// Eigene Position beim Geraet anfragen: Paket an die eigene Knotennummer bleibt im Geraet (keine Funkzeit), die
// Antwort (POSITION_APP) kommt wie eine Positionsmeldung zurueck
void ask_own_pos(Stream &io, uint32_t me) {
  std::string data, pkt, b;
  pb_uint(data, DT_PORTNUM, PORT_POS);
  pb_uint(data, DT_WANT_RESPONSE, 1);
  pb_fixed32(pkt, MP_TO, me);
  pb_bytes(pkt, MP_DECODED, data);
  pb_fixed32(pkt, MP_ID, esp_random() | 1);
  pb_bytes(b, TR_PACKET, pkt);
  send_frame(io, b);
}

// ---------------------------------------------------------------- Task
void task(void *) {
  MeshCfg c;
  {
    Lock l;
    c = s_cfg;
  }
  uint8_t *buf = (uint8_t *)malloc(MAX_FRAME);
  SerPort *sp = nullptr;
  WiFiClient *wc = nullptr;
  Stream *io = nullptr;
  uint32_t retry_at = millis(), t_cfg = 0, t_rx = 0, t_hb = 0, t_send = 0, t_pos = 0;
  int st = 0;
  size_t len = 0, pos = 0;
  auto drop = [&]() {
    delete sp;
    sp = nullptr;
    if (wc) wc->stop();
    delete wc;
    wc = nullptr;
    io = nullptr;
    Lock l;
    s_conn = false;
  };
  while (!s_stop && buf) {
    uint32_t now = millis();
    if (!io) {
      if ((int32_t)(now - retry_at) < 0) {
        vTaskDelay(pdMS_TO_TICKS(100));
        continue;
      }
      if (c.via == 0) {
        std::string err;
        sp = serport_open(c.uart, c.rx, c.tx, c.baud, 1024, &err, "Meshtastic");
        if (!sp) {
          set_status(err);
          retry_at = now + 30000;
          continue;
        }
        io = sp;
      } else {
        if (WiFi.status() != WL_CONNECTED) {
          set_status(tr("Warte auf WLAN"));
          retry_at = now + 5000;
          continue;
        }
        set_status(tr("Verbinde …"));
        wc = new WiFiClient();
        if (!wc->connect(c.host.c_str(), c.port, 3000)) {
          delete wc;
          wc = nullptr;
          set_status(tr("Meshtastic-Gerät nicht erreichbar"));
          retry_at = millis() + 30000;
          continue;
        }
        wc->setNoDelay(true);
        io = wc;
      }
      {
        Lock l;
        s_conn = false;
        s_my = 0;
        s_nodes.clear();
        s_status = tr("Warte auf Antwort …");
      }
      st = 0;
      want_config(*io);
      t_cfg = t_rx = t_hb = millis();
      continue;
    }
    // Lesen: Bytes ausserhalb der Rahmen sind Protokollzeilen des Geraets und werden ignoriert
    for (int budget = 2048; budget > 0 && io->available() > 0; budget--) {
      int r = io->read();
      if (r < 0) break;
      uint8_t b = (uint8_t)r;
      t_rx = millis();
      switch (st) {
        case 0:
          if (b == START1) st = 1;
          break;
        case 1:
          st = b == START2 ? 2 : b == START1 ? 1 : 0;
          break;
        case 2:
          len = (size_t)b << 8;
          st = 3;
          break;
        case 3:
          len |= b;
          pos = 0;
          st = len && len <= MAX_FRAME ? 4 : 0;
          break;
        default:
          buf[pos++] = b;
          if (pos >= len) {
            on_frame(buf, len);
            st = 0;
          }
      }
    }
    now = millis();
    bool conn;
    {
      Lock l;
      conn = s_conn;
    }
    if (wc && !wc->connected()) {
      drop();
      set_status(tr("Verbindung getrennt"));
      retry_at = now + 10000;
      continue;
    }
    if (!conn && now - t_cfg > CFG_WAIT_MS) {   // keine (oder abgebrochene) Konfiguration: neu anfordern
      set_status(tr("Meshtastic-Gerät antwortet nicht – Anschluss und Modus (PROTO) prüfen"));
      if (wc) {
        drop();
        retry_at = now + 30000;
        continue;
      }
      want_config(*io);
      t_cfg = millis();
    }
    if (conn && now - t_rx > IDLE_MS) {   // lange still: Verbindung auffrischen
      want_config(*io);
      t_cfg = t_rx = millis();
      Lock l;
      s_conn = false;
    }
    if (now - t_hb > HB_MS) {
      heartbeat(*io);
      t_hb = now;
    }
    if (conn && s_want_pos && now - t_pos >= POS_ASK_MS) {   // GPS-Quelle Meshtastic: eigene Position auffrischen
      uint32_t me, age = UINT32_MAX;
      {
        Lock l;
        me = s_my;
        for (auto &x : s_nodes)
          if (x.num == me && x.pos.ms) age = now - x.pos.ms;
      }
      if (me && age > POS_ASK_MS - 5000) ask_own_pos(*io, me);
      t_pos = now;
    }
    if (conn && now - t_send >= GAP_MS) {
      Out o;
      bool have = false;
      {
        Lock l;
        if (!s_q.empty()) {
          o = s_q.front();
          s_q.pop_front();
          have = true;
        }
      }
      if (have) {
        send_text(*io, o);
        t_send = now;
        Lock l;
        s_sent++;
        s_last_sent = o.text;
        s_last_err.clear();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  drop();
  free(buf);
  {
    Lock l;   // eigener Block: vTaskDelete kehrt nicht zurueck
    s_task = nullptr;
    s_q.clear();
    s_status = tr("aus");
  }
  vTaskDelete(nullptr);
}

void stop_task() {
  {
    Lock l;
    if (!s_task) return;
    s_stop = true;
  }
  for (int i = 0; i < 200; i++) {
    {
      Lock l;
      if (!s_task) break;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
void start_task() {
  Lock l;
  if (s_task || !s_cfg.on) return;
  s_stop = false;
  s_status = tr("Starte …");
  xTaskCreatePinnedToCore(task, "mesh", 4096, nullptr, 2, &s_task, 1);
}

// ---------------------------------------------------------------- Einstellungen
void load() {
  Preferences p;
  if (!p.begin("mesh", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.via = p.getUChar("via", 0);
  s_cfg.uart = p.getChar("un", 1);
  s_cfg.rx = p.getChar("rx", -1);
  s_cfg.tx = p.getChar("tx", -1);
  s_cfg.baud = p.getULong("bd", 115200);
  s_cfg.host = p.getString("host", "").c_str();
  s_cfg.port = p.getUShort("port", 4403);
  s_cfg.ch = p.getUChar("ch", 0);
  s_cfg.to = p.getString("to", "").c_str();
  std::string trk = p.getString("trk", "").c_str();
  p.end();
  s_cfg.track.clear();
  for (size_t a = 0; a < trk.size() && s_cfg.track.size() < MESH_TRACK_MAX;) {
    size_t b = trk.find('\n', a);
    if (b == std::string::npos) b = trk.size();
    s_cfg.track.push_back(trk.substr(a, b - a));
    a = b + 1;
  }
}
void save() {
  Preferences p;
  if (!p.begin("mesh", false)) return;
  p.putBool("on", s_cfg.on);
  p.putUChar("via", s_cfg.via);
  p.putChar("un", s_cfg.uart);
  p.putChar("rx", s_cfg.rx);
  p.putChar("tx", s_cfg.tx);
  p.putULong("bd", s_cfg.baud);
  p.putString("host", s_cfg.host.c_str());
  p.putUShort("port", s_cfg.port);
  p.putUChar("ch", s_cfg.ch);
  p.putString("to", s_cfg.to.c_str());
  std::string trk;
  for (size_t i = 0; i < s_cfg.track.size(); i++) trk += (i ? "\n" : "") + s_cfg.track[i];
  p.putString("trk", trk.c_str());
  p.end();
}

bool pin_hit(int a, int b) { return a >= 0 && a == b; }

std::string lower(std::string s) {
  for (auto &ch : s) ch = (char)tolower((unsigned char)ch);
  return s;
}
std::string trim(const std::string &s) {
  size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
// Ziel aufloesen (unter Lock): "" / "*" = alle, "!a1b2c3d4", Zahl oder Name aus der Geraeteliste
bool resolve(const std::string &t0, uint32_t &to) {
  std::string t = trim(t0);
  if (t.empty() || t == "*") {
    to = BCAST;
    return true;
  }
  char *end = nullptr;
  if (t[0] == '!' && t.size() > 1) {
    to = (uint32_t)strtoul(t.c_str() + 1, &end, 16);
    return end && !*end && to;
  }
  if (isdigit((unsigned char)t[0])) {
    to = (uint32_t)strtoul(t.c_str(), &end, 10);
    if (end && !*end && to) return true;
  }
  std::string lt = lower(t);
  for (auto &x : s_nodes)
    if (lower(x.lname) == lt || lower(x.sname) == lt) {
      to = x.num;
      return true;
    }
  return false;
}

// ---------------------------------------------------------------- Verfolgte Knoten als Werte "Meshtastic" (pt_ext.h)
std::string fmt_dist(double m) {
  char b[24];
  if (m < 1000) snprintf(b, sizeof b, "%.0f m", m);
  else snprintf(b, sizeof b, m < 10000 ? "%.1f km" : "%.0f km", m / 1000.0);
  for (char *q = b; *q; q++)
    if (*q == '.') *q = ',';
  return b;
}
const char *dir_text(double deg) {
  static const char *D[8] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
  return tr(D[((int)((deg + 22.5) / 45.0)) & 7]);
}
std::string age_text(uint32_t ms) {
  uint32_t s = ms / 1000;
  if (s < 90) return std::string(tr("gerade eben"));
  if (s < 5400) return std::string(tr("vor")) + " " + std::to_string((s + 30) / 60) + " min";
  return std::string(tr("vor")) + " " + std::to_string((s + 1800) / 3600) + " h";
}
std::string pos_text(double la, double lo) {   // wie beim GPS: "50,12345° N, 8,65432° O"
  char b[64];
  snprintf(b, sizeof b, "%.5f\xC2\xB0 %s, %.5f\xC2\xB0 %s", fabs(la), la < 0 ? tr("S") : tr("N"), fabs(lo),
           lo < 0 ? tr("W") : tr("O"));
  for (char *q = b; *q; q++)
    if (*q == '.') *q = ',';
  return b;
}
// Knoten zu einem Eintrag der Liste (unter Lock): "!a1b2c3d4", Zahl oder Name
const MeshNode *find_node(const std::string &t) {
  uint32_t n = 0;
  if (t.empty() || t == "*" || !resolve(t, n) || n == BCAST) return nullptr;
  for (auto &x : s_nodes)
    if (x.num == n) return &x;
  return nullptr;
}

std::vector<SatPoint> mp_points() {
  std::vector<SatPoint> r;
  // Bezugspunkt: Position des Panels (GPS, egal aus welcher Quelle), sonst die des eigenen Meshtastic-Geraets.
  // gps_info() vor der eigenen Sperre holen (keine verschachtelten Sperren)
  GpsInfo gi = gps_info();
  Lock l;
  if (!s_cfg.on || s_cfg.track.empty()) return r;
  uint32_t now = millis();
  double rla = NAN, rlo = NAN;
  if (gi.fix) {
    rla = gi.lat;
    rlo = gi.lon;
  } else {
    for (auto &x : s_nodes)
      if (x.num == s_my && x.pos.ms && now - x.pos.ms < POS_FRESH_MS) {
        rla = x.pos.lat;
        rlo = x.pos.lon;
      }
  }
  for (size_t i = 0; i < s_cfg.track.size() && i < MESH_TRACK_MAX; i++) {
    const std::string &t = s_cfg.track[i];
    if (t.empty()) continue;
    const MeshNode *nd = find_node(t);
    bool has = nd && nd->pos.ms;
    uint32_t age = has ? now - nd->pos.ms : 0;
    bool fresh = has && age < POS_FRESH_MS;
    double d = has && !isnan(rla) ? geo_dist(rla, rlo, nd->pos.lat, nd->pos.lon) : NAN;
    std::string label = nd ? (nd->lname.empty() ? (nd->sname.empty() ? t : nd->sname) : nd->lname) : t;
    SatPoint a;
    a.kind = SP_INPUT;
    a.idx = (uint8_t)(i + 1);
    a.id = sat_point_id(a.kind, a.idx);
    a.name = label;
    a.cls = SC_ONOFF;
    a.ok = nd != nullptr && s_conn;
    a.on = fresh;
    a.value = fresh ? 1 : 0;
    a.age_s = has ? (int32_t)(age / 1000) : -1;
    a.status = !nd ? std::string(tr("Knoten unbekannt (noch nicht in der Geräteliste)"))
             : !has ? std::string(tr("Keine Position gemeldet"))
                    : pos_text(nd->pos.lat, nd->pos.lon) + " · " + age_text(age);
    r.push_back(a);
    SatPoint b;
    b.kind = SP_ANALOG;
    b.idx = (uint8_t)(i + 1);
    b.id = sat_point_id(b.kind, b.idx);
    b.name = std::string(tr("Abstand")) + " " + label;
    b.cls = SC_NONE;
    b.unit = "m";
    b.value = isnan(d) ? NAN : (float)d;
    b.ok = !isnan(d);
    b.age_s = a.age_s;
    if (!isnan(d))
      b.status = fmt_dist(d) + (d >= 10 ? std::string(" ") + dir_text(geo_bearing(rla, rlo, nd->pos.lat, nd->pos.lon)) : "") +
                 " · " + age_text(age);
    else
      b.status = has ? std::string(tr("Eigene Position unbekannt (GPS)")) : a.status;
    r.push_back(b);
  }
  return r;
}
// "vor N min" soll weiterlaufen: zusaetzlich jede Minute eine neue Version
uint32_t mp_version() {
  Lock l;
  return s_pver * 1000u + millis() / 60000u;
}
const PtExt MP_EXT = {MESH_SAT_ID, "Meshtastic", mp_points, mp_version, nullptr};

}   // namespace

void mesh_begin() {
  {
    Lock l;
    load();
  }
  pt_ext_add(&MP_EXT);
  start_task();
}

bool mesh_own_pos(MeshPos &p) {
  Lock l;
  if (!s_cfg.on || !s_my) return false;
  for (auto &x : s_nodes)
    if (x.num == s_my && x.pos.ms) {
      p = x.pos;
      return true;
    }
  return false;
}

void mesh_want_pos(bool on) { s_want_pos = on; }

MeshCfg mesh_cfg() {
  Lock l;
  return s_cfg;
}

bool mesh_uses(int uart, int rx, int tx) {
  Lock l;
  if (!s_cfg.on || s_cfg.via != 0) return false;
  return uart == s_cfg.uart || pin_hit(s_cfg.rx, rx) || pin_hit(s_cfg.rx, tx) || pin_hit(s_cfg.tx, rx) || pin_hit(s_cfg.tx, tx);
}

std::string mesh_set(const MeshCfg &in) {
  MeshCfg c = in;
  c.host = trim(c.host);
  c.to = trim(c.to);
  {
    std::vector<std::string> t;
    for (auto &x : c.track) {
      std::string v = trim(x);
      if (v.size() > 39) v.resize(39);
      if (!v.empty() && v.find('\n') == std::string::npos && t.size() < MESH_TRACK_MAX) t.push_back(v);
    }
    c.track = t;
  }
  if (c.ch > 7) return tr("Kanal 0 bis 7");
  if (c.on && c.via == 1) {
    if (c.host.empty()) return tr("Adresse des Meshtastic-Geräts eintragen");
    if (!c.port) c.port = 4403;
  }
  if (c.on && c.via == 0) {
    bool ok_baud = false;
    for (uint32_t b : BAUDS) ok_baud |= c.baud == b;
    if (!ok_baud) return tr("Diese Baudrate gibt es hier nicht");
    if (serport_is_ext(c.uart)) {   // SC16IS752: Pins haengen am Baustein
      if (!serport_ext_ok(c.uart)) return tr("Diesen SC16IS752 unter „Sensoren am Kabel“ einrichten");
      if (c.baud > SERPORT_EXT_MAX_BAUD) return tr("Für diese Geschwindigkeit ist der SC16IS752 zu langsam (bis 38400 Baud)");
      c.rx = c.tx = -1;
    } else {
      if (!serport_pin_uart_ok(c.uart, SOC_UART_HP_NUM) || c.rx < 0 || c.tx < 0) return tr("Schnittstelle, RX- und TX-Pin einstellen");
      if (serport_is_soft(c.uart) && c.baud > SERPORT_SOFT_MAX_BAUD) return serport_baud_err(c.uart);
      if (!GPIO_IS_VALID_GPIO(c.rx) || !GPIO_IS_VALID_OUTPUT_GPIO(c.tx) || c.tx == c.rx)
        return tr("Diese Pins gibt es nicht oder sie sind doppelt");
    }
    {
      std::string e = panel_pins_io_conflict({c.rx, c.tx});   // Schalter/Sensoren am Kabel, Pins des Boards
      if (!e.empty()) return e;
    }
    if (btmod_hci_uart() >= 0 && btmod_hci_uart() == c.uart) return tr("Diese Schnittstelle nutzt schon das BT-Modul");
    if (gps_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der GPS-Empfänger");
    if (modem_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon das Mobilfunk-Modem");
    if (nbus_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der N-BUS (Büttner / Dometic)");
    if (masscombi_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der Mass Combi (QRS232)");
    LinCfg lc = lin_cfg();
    if (lin_dev() != LIN_OFF && (lc.uart == c.uart || pin_hit(lc.rx, c.rx) || pin_hit(lc.tx, c.rx) ||
                                 pin_hit(lc.rx, c.tx) || pin_hit(lc.tx, c.tx) || pin_hit(lc.en, c.rx) || pin_hit(lc.en, c.tx)))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon die Heizung am Kabel");
    if (cibus_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)");
    if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart))
      return tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)");
#if WITH_ZB_DIRECT
    if (zbd_enabled() && (c.uart == (int)ZBD_UART || c.rx == ZBD_RX || c.rx == ZBD_TX || c.tx == ZBD_RX || c.tx == ZBD_TX))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon das Zigbee-Modul");
#endif
  }
  bool restart;
  {
    Lock l;
    restart = c.on != s_cfg.on || c.via != s_cfg.via || c.uart != s_cfg.uart || c.rx != s_cfg.rx || c.tx != s_cfg.tx ||
              c.baud != s_cfg.baud || c.host != s_cfg.host || c.port != s_cfg.port;
  }
  if (restart) stop_task();
  {
    Lock l;
    s_cfg = c;
    save();
    s_pver++;
  }
  if (restart) start_task();
  return "";
}

MeshInfo mesh_info() {
  MeshInfo i;
  Lock l;
  i.running = s_task != nullptr;
  i.connected = s_conn;
  i.my_num = s_my;
  if (s_my) i.my_name = node_name(s_my);
  i.nodes = s_nodes;
  i.sent = s_sent;
  i.dropped = s_dropped;
  i.last_sent = s_last_sent;
  i.last_err = s_last_err;
  i.last_rx = s_rx;
  i.last_rx_from = s_rx_from;
  i.last_rx_age = s_rx_ms ? (int32_t)((millis() - s_rx_ms) / 1000) : -1;
  i.status = s_status.empty() ? tr("aus") : s_status;
  return i;
}

bool mesh_send(const std::string &text0, const std::string &to_s, int ch, std::string *err) {
  auto fail = [&](const std::string &e) {
    Lock l;
    s_dropped++;
    s_last_err = e;
    if (err) *err = e;
    return false;
  };
  std::string text = trim(text0);
  if (text.size() > MAX_TEXT) {   // an einer UTF-8-Grenze kuerzen
    size_t n = MAX_TEXT;
    while (n && ((uint8_t)text[n] & 0xC0) == 0x80) n--;
    text.resize(n);
  }
  if (text.empty()) return fail(tr("Leere Nachricht"));
  Lock l;
  if (!s_cfg.on) return fail(tr("Meshtastic ist ausgeschaltet"));
  uint32_t to;
  std::string target = trim(to_s).empty() ? s_cfg.to : to_s;
  if (!resolve(target, to)) return fail(tr("Ziel unbekannt (noch nicht in der Geräteliste):") + std::string(" ") + target);
  uint8_t c = ch < 0 || ch > 7 ? s_cfg.ch : (uint8_t)ch;
  uint32_t now = millis();
  for (size_t k = 0; k < s_recent.size();)
    if (now - s_recent[k].ms > DUP_MS) s_recent.erase(s_recent.begin() + k);
    else if (s_recent[k].to == to && s_recent[k].text == text) return fail(tr("Gleiche Nachricht vor weniger als 1 Minute schon gesendet"));
    else k++;
  while (!s_hour.empty() && now - s_hour.front() > 3600000) s_hour.pop_front();
  if ((int)s_hour.size() >= PER_HOUR) return fail(tr("Mehr als 30 Nachrichten in der letzten Stunde – Funkzeit schonen"));
  if (s_q.size() >= MAX_QUEUE) return fail(tr("Warteschlange voll"));
  s_q.push_back({to, c, text});
  s_recent.push_back({to, text, now});
  s_hour.push_back(now);
  return true;
}

void mesh_debug() {
  MeshCfg c = mesh_cfg();
  MeshInfo i = mesh_info();
  if (c.via == 0)
    log_printf("Meshtastic: %s, %s RX %d TX %d, %lu Baud, Kanal %u, Ziel \"%s\"\n", c.on ? "an" : "aus",
               serport_name(c.uart).c_str(), c.rx, c.tx, (unsigned long)c.baud, c.ch, c.to.c_str());
  else
    log_printf("Meshtastic: %s, WLAN %s:%u, Kanal %u, Ziel \"%s\"\n", c.on ? "an" : "aus", c.host.c_str(), c.port, c.ch,
               c.to.c_str());
  log_printf("  %s – Task %d, verbunden %d, eigenes Geraet %s (%s), %u Geraete bekannt\n", i.status.c_str(), i.running,
             i.connected, node_id(i.my_num).c_str(), i.my_name.c_str(), (unsigned)i.nodes.size());
  log_printf("  gesendet %lu, verworfen %lu, zuletzt \"%s\" %s\n", (unsigned long)i.sent, (unsigned long)i.dropped,
             i.last_sent.c_str(), i.last_err.c_str());
  if (i.last_rx_age >= 0)
    log_printf("  empfangen vor %ld s von %s: %s\n", (long)i.last_rx_age, i.last_rx_from.c_str(), i.last_rx.c_str());
  for (auto &n : i.nodes) {
    if (n.pos.ms)
      log_printf("  %s  %-5s %s  %.5f %.5f, Hoehe %.0f m, %.1f km/h, Sat %d, vor %lu s%s\n", node_id(n.num).c_str(),
                 n.sname.c_str(), n.lname.c_str(), n.pos.lat, n.pos.lon, (double)n.pos.alt, (double)n.pos.kmh, n.pos.sats,
                 (unsigned long)((millis() - n.pos.ms) / 1000), n.num == i.my_num ? " (eigenes Geraet)" : "");
    else
      log_printf("  %s  %-5s %s  (keine Position)\n", node_id(n.num).c_str(), n.sname.c_str(), n.lname.c_str());
  }
  for (size_t k = 0; k < c.track.size(); k++) log_printf("  verfolgt %u: %s\n", (unsigned)(k + 1), c.track[k].c_str());
}

#endif   // WITH_MESHTASTIC
