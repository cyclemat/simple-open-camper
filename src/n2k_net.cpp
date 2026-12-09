// NMEA 2000 -> WLAN fuer Navigations-Apps (siehe n2k.h). BETA, an keinem Boot getestet.
//
// NMEA 0183: TCP-Server auf Port 10110 (bis 4 Apps, z. B. OpenCPN, Navionics, Aqua Map) und UDP-Rundruf auf Port 10110.
//   Saetze einmal je Sekunde aus n2k_nav(): RMC/GGA (Position), VTG, HDG, DBT/DPT, VHW, MWV (scheinbar/wahr), MWD, MTW,
//   RSA, XDR (Luftdruck). Nur was am Bus vorhanden ist.
// Signal K: eigener kleiner Webserver auf Port 3000 (Standard fuer Signal K) mit /signalk (Erkennung) und dem
//   WebSocket /signalk/v1/stream: nach dem Hallo einmal je Sekunde ein Delta mit Navigation, Wind, Tiefe, Tanks und
//   Batterien (SI-Einheiten). Keine REST-API, keine Abos, nur Lesen.
// Beides laeuft nur, solange es eingeschaltet ist (ab Werk aus); Sockets und Server werden beim Ausschalten freigegeben.
#include "app_config.h"
#include "n2k.h"
#if WITH_N2K
#include <Arduino.h>
#include <ESPmDNS.h>
#include <esp_http_server.h>
#include <mdns.h>
#include <lwip/sockets.h>
#include <math.h>
#include <sys/time.h>
#include <time.h>
#include <mutex>
#include <string>
#include <vector>

namespace {

const uint16_t NMEA_PORT = 10110;
const uint16_t SK_PORT = 3000;
const int MAX_TCP = 4;

int s_lsock = -1, s_usock = -1;
int s_cli[MAX_TCP] = {-1, -1, -1, -1};
httpd_handle_t s_sk = nullptr;
std::mutex s_skm;
std::vector<int> s_skfd;   // WebSocket-Verbindungen (Signal K)
bool s_mdns_sk = false;

// ---------------------------------------------------------------- NMEA 0183
void add(std::string &out, const char *body) {   // "$" + body + "*CS\r\n"
  uint8_t cs = 0;
  for (const char *p = body; *p; p++) cs ^= (uint8_t)*p;
  char t[8];
  snprintf(t, sizeof(t), "*%02X\r\n", cs);
  out += "$";
  out += body;
  out += t;
}
std::string f1(float v, int dec) {
  if (isnan(v)) return "";
  char b[20];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  return b;
}
void latlon(double v, bool lat, std::string &val, char &hemi) {   // ddmm.mmmm / dddmm.mmmm
  hemi = lat ? (v < 0 ? 'S' : 'N') : (v < 0 ? 'W' : 'E');
  v = fabs(v);
  int d = (int)v;
  double m = (v - d) * 60.0;
  char b[20];
  snprintf(b, sizeof(b), lat ? "%02d%07.4f" : "%03d%07.4f", d, m);
  val = b;
}

std::string sentences(const N2kNav &n) {
  std::string o;
  char b[120];
  std::string tm, dt;
  if (!isnan(n.secs)) {
    int s = (int)n.secs;
    snprintf(b, sizeof(b), "%02d%02d%02d.%02d", s / 3600, s / 60 % 60, s % 60, (int)((n.secs - s) * 100));
    tm = b;
    time_t t = (time_t)n.days * 86400;
    struct tm g;
    gmtime_r(&t, &g);
    snprintf(b, sizeof(b), "%02d%02d%02d", g.tm_mday, g.tm_mon + 1, g.tm_year % 100);
    dt = b;
  }
  if (!isnan(n.lat)) {
    std::string la, lo;
    char hl, ho;
    latlon(n.lat, true, la, hl);
    latlon(n.lon, false, lo, ho);
    snprintf(b, sizeof(b), "GPRMC,%s,A,%s,%c,%s,%c,%s,%s,%s,,,A", tm.c_str(), la.c_str(), hl, lo.c_str(), ho,
             f1(n.sog, 1).c_str(), f1(n.cog, 1).c_str(), dt.c_str());
    add(o, b);
    snprintf(b, sizeof(b), "GPGGA,%s,%s,%c,%s,%c,1,,,,M,,M,,", tm.c_str(), la.c_str(), hl, lo.c_str(), ho);
    add(o, b);
  }
  if (!isnan(n.cog) || !isnan(n.sog)) {
    snprintf(b, sizeof(b), "IIVTG,%s,T,,M,%s,N,%s,K,A", f1(n.cog, 1).c_str(), f1(n.sog, 1).c_str(),
             f1(isnan(n.sog) ? NAN : n.sog * 1.852f, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.hdg)) {
    snprintf(b, sizeof(b), "IIHDG,%s,,,,", f1(n.hdg, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.depth)) {
    snprintf(b, sizeof(b), "IIDBT,%s,f,%s,M,%s,F", f1(n.depth * 3.28084f, 1).c_str(), f1(n.depth, 1).c_str(),
             f1(n.depth * 0.546807f, 1).c_str());
    add(o, b);
    snprintf(b, sizeof(b), "IIDPT,%s,0.0", f1(n.depth, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.stw)) {
    snprintf(b, sizeof(b), "IIVHW,,T,%s,M,%s,N,%s,K", isnan(n.hdg) ? "" : f1(n.hdg, 1).c_str(), f1(n.stw, 1).c_str(),
             f1(n.stw * 1.852f, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.awa) && !isnan(n.aws)) {
    snprintf(b, sizeof(b), "IIMWV,%s,R,%s,N,A", f1(n.awa < 0 ? n.awa + 360 : n.awa, 1).c_str(), f1(n.aws, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.twa) && !isnan(n.tws)) {
    snprintf(b, sizeof(b), "IIMWV,%s,T,%s,N,A", f1(n.twa < 0 ? n.twa + 360 : n.twa, 1).c_str(), f1(n.tws, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.twd) && !isnan(n.tws)) {
    snprintf(b, sizeof(b), "IIMWD,%s,T,,M,%s,N,%s,M", f1(n.twd, 1).c_str(), f1(n.tws, 1).c_str(), f1(n.tws / 1.943844f, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.wtemp)) {
    snprintf(b, sizeof(b), "IIMTW,%s,C", f1(n.wtemp, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.rudder)) {
    snprintf(b, sizeof(b), "IIRSA,%s,A,,V", f1(n.rudder, 1).c_str());
    add(o, b);
  }
  if (!isnan(n.baro)) {
    snprintf(b, sizeof(b), "IIXDR,P,%s,B,Barometer", f1(n.baro / 1000.0f, 4).c_str());
    add(o, b);
  }
  return o;
}

void nonblock(int s) {
  int fl = fcntl(s, F_GETFL, 0);
  fcntl(s, F_SETFL, fl | O_NONBLOCK);
}

void nmea_start() {
  if (s_lsock < 0) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s >= 0) {
      int one = 1;
      setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
      sockaddr_in a = {};
      a.sin_family = AF_INET;
      a.sin_port = htons(NMEA_PORT);
      a.sin_addr.s_addr = htonl(INADDR_ANY);
      if (bind(s, (sockaddr *)&a, sizeof(a)) == 0 && listen(s, 2) == 0) {
        nonblock(s);
        s_lsock = s;
      } else {
        close(s);
      }
    }
  }
  if (s_usock < 0) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s >= 0) {
      int one = 1;
      setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
      nonblock(s);
      s_usock = s;
    }
  }
}
void nmea_stop() {
  for (auto &c : s_cli)
    if (c >= 0) { close(c); c = -1; }
  if (s_lsock >= 0) { close(s_lsock); s_lsock = -1; }
  if (s_usock >= 0) { close(s_usock); s_usock = -1; }
}
void nmea_tick(const N2kNav &n) {
  if (s_lsock < 0) nmea_start();   // z. B. WLAN war beim Einschalten noch nicht da
  if (s_lsock >= 0) {
    for (;;) {   // neue Apps annehmen
      int c = accept(s_lsock, nullptr, nullptr);
      if (c < 0) break;
      int slot = -1;
      for (int i = 0; i < MAX_TCP; i++)
        if (s_cli[i] < 0) { slot = i; break; }
      if (slot < 0) { close(c); break; }
      nonblock(c);
      s_cli[slot] = c;
    }
  }
  std::string o = sentences(n);
  if (o.empty()) return;
  for (auto &c : s_cli) {
    if (c < 0) continue;
    char tmp[32];   // Eingehendes verwerfen, Verbindungsende erkennen
    int r = recv(c, tmp, sizeof(tmp), MSG_DONTWAIT);
    bool gone = r == 0 || (r < 0 && errno != EWOULDBLOCK && errno != EAGAIN);
    if (!gone) {
      int w = send(c, o.data(), o.size(), MSG_DONTWAIT);
      gone = w < 0 && errno != EWOULDBLOCK && errno != EAGAIN;
    }
    if (gone) { close(c); c = -1; }
  }
  if (s_usock >= 0) {
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(NMEA_PORT);
    a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    sendto(s_usock, o.data(), o.size(), 0, (sockaddr *)&a, sizeof(a));
  }
}

// ---------------------------------------------------------------- Signal K
std::string self_id() {
  char b[64];
  uint64_t m = ESP.getEfuseMac();
  snprintf(b, sizeof(b), "urn:mrn:signalk:uuid:5ec0c000-0000-4000-8000-%012llx", (unsigned long long)(m & 0xFFFFFFFFFFFFULL));
  return b;
}
std::string iso_now(const N2kNav &n) {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  time_t t = tv.tv_sec;
  int ms = (int)(tv.tv_usec / 1000);
  if (t < 1600000000 && !isnan(n.secs)) {   // keine Netzzeit: Zeit vom GPS
    t = (time_t)n.days * 86400 + (time_t)n.secs;
    ms = (int)((n.secs - floor(n.secs)) * 1000);
  }
  struct tm g;
  gmtime_r(&t, &g);
  char b[40];
  snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour,
           g.tm_min, g.tm_sec, ms);
  return b;
}
void val(std::string &o, const char *path, double v) {
  if (isnan(v)) return;
  char b[128];
  snprintf(b, sizeof(b), "%s{\"path\":\"%s\",\"value\":%.6g}", o.empty() ? "" : ",", path, v);
  o += b;
}
const char *TANK_SK[7] = {"fuel", "freshWater", "wasteWater", "liveWell", "lubrication", "blackWater", "gasoline"};

std::string delta(const N2kNav &n) {
  const double RAD = M_PI / 180.0, MS = 1 / 1.943844;
  std::string v;
  val(v, "environment.depth.belowTransducer", n.depth);
  val(v, "navigation.speedThroughWater", isnan(n.stw) ? NAN : n.stw * MS);
  val(v, "navigation.speedOverGround", isnan(n.sog) ? NAN : n.sog * MS);
  val(v, "navigation.courseOverGroundTrue", isnan(n.cog) ? NAN : n.cog * RAD);
  val(v, "navigation.headingMagnetic", isnan(n.hdg) ? NAN : n.hdg * RAD);
  val(v, "steering.rudderAngle", isnan(n.rudder) ? NAN : n.rudder * RAD);
  val(v, "environment.wind.speedApparent", isnan(n.aws) ? NAN : n.aws * MS);
  val(v, "environment.wind.angleApparent", isnan(n.awa) ? NAN : n.awa * RAD);
  val(v, "environment.wind.speedTrue", isnan(n.tws) ? NAN : n.tws * MS);
  val(v, "environment.wind.angleTrueWater", isnan(n.twa) ? NAN : n.twa * RAD);
  val(v, "environment.wind.directionTrue", isnan(n.twd) ? NAN : n.twd * RAD);
  val(v, "environment.water.temperature", isnan(n.wtemp) ? NAN : n.wtemp + 273.15);
  val(v, "environment.outside.pressure", isnan(n.baro) ? NAN : n.baro * 100.0);
  if (!isnan(n.lat)) {
    char b[128];
    snprintf(b, sizeof(b), "%s{\"path\":\"navigation.position\",\"value\":{\"latitude\":%.7f,\"longitude\":%.7f}}",
             v.empty() ? "" : ",", n.lat, n.lon);
    v += b;
  }
  for (auto &p : n2k_point_list()) {   // Tanks und Batterien (Nummern wie in n2k.cpp)
    if (!p.ok || isnan(p.value)) continue;
    char path[80];
    if (p.kind == SP_TANK && p.idx >= 1 && p.idx <= 112) {
      int t = (p.idx - 1) / 16, i = (p.idx - 1) % 16;
      snprintf(path, sizeof(path), "tanks.%s.%d.currentLevel", TANK_SK[t], i);
      val(v, path, p.value / 100.0);
    } else if (p.kind == SP_ANALOG && p.idx >= 1 && p.idx <= 80) {
      int i = (p.idx - 1) / 5, f = (p.idx - 1) % 5;
      static const char *F[5] = {"voltage", "current", "capacity.stateOfCharge", "temperature", "capacity.timeRemaining"};
      snprintf(path, sizeof(path), "electrical.batteries.%d.%s", i, F[f]);
      double x = p.value;
      if (f == 2) x /= 100.0;
      else if (f == 3) x += 273.15;
      else if (f == 4) x *= 3600.0;
      val(v, path, x);
    }
  }
  if (v.empty()) return "";
  return "{\"context\":\"vessels." + self_id() + "\",\"updates\":[{\"source\":{\"label\":\"simple-open-camper\",\"type\":\"NMEA2000\"},\"timestamp\":\"" +
         iso_now(n) + "\",\"values\":[" + v + "]}]}";
}

std::string local_ip(httpd_req_t *req) {
  int fd = httpd_req_to_sockfd(req);
  sockaddr_in6 a = {};
  socklen_t l = sizeof(a);
  char b[48] = "";
  if (getsockname(fd, (sockaddr *)&a, &l) == 0) {
    if (a.sin6_family == AF_INET) inet_ntoa_r(((sockaddr_in *)&a)->sin_addr, b, sizeof(b));
    else if (a.sin6_addr.un.u32_addr[0] == 0 && a.sin6_addr.un.u32_addr[1] == 0 &&
             a.sin6_addr.un.u32_addr[2] == htonl(0xFFFF)) {   // IPv4 ueber IPv6-Socket
      in_addr v4;
      memcpy(&v4, &a.sin6_addr.un.u32_addr[3], 4);
      inet_ntoa_r(v4, b, sizeof(b));
    }
  }
  return b[0] ? b : std::string("192.168.4.1");
}

esp_err_t h_disc(httpd_req_t *req) {   // GET /signalk – Erkennung durch die Apps
  std::string ip = local_ip(req), host = ip + ":" + std::to_string(SK_PORT);
  std::string s = "{\"endpoints\":{\"v1\":{\"version\":\"1.7.0\",\"signalk-ws\":\"ws://" + host +
                  "/signalk/v1/stream\"}},\"server\":{\"id\":\"simple-open-camper\",\"version\":\"" FW_VERSION "\"}}";
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  return httpd_resp_send(req, s.data(), s.size());
}

esp_err_t h_stream(httpd_req_t *req) {
  if (req->method == HTTP_GET) {   // Handshake fertig: Verbindung merken, Hallo senden
    int fd = httpd_req_to_sockfd(req);
    {
      std::lock_guard<std::mutex> l(s_skm);
      if (s_skfd.size() >= 4) return ESP_FAIL;
      s_skfd.push_back(fd);
    }
    N2kNav n = n2k_nav();
    std::string h = "{\"name\":\"Simple Open Camper\",\"version\":\"1.7.0\",\"self\":\"vessels." + self_id() +
                    "\",\"roles\":[\"master\",\"main\"],\"timestamp\":\"" + iso_now(n) + "\"}";
    httpd_ws_frame_t f = {};
    f.type = HTTPD_WS_TYPE_TEXT;
    f.payload = (uint8_t *)h.data();
    f.len = h.size();
    return httpd_ws_send_frame(req, &f);
  }
  httpd_ws_frame_t f = {};   // Eingehendes (Abos) lesen und verwerfen
  esp_err_t e = httpd_ws_recv_frame(req, &f, 0);
  if (e != ESP_OK || f.len == 0 || f.len > 1024) return e;
  std::vector<uint8_t> buf(f.len + 1);
  f.payload = buf.data();
  return httpd_ws_recv_frame(req, &f, f.len);
}

void sk_close(httpd_handle_t, int fd) {
  {
    std::lock_guard<std::mutex> l(s_skm);
    for (size_t i = 0; i < s_skfd.size(); i++)
      if (s_skfd[i] == fd) { s_skfd.erase(s_skfd.begin() + i); break; }
  }
  close(fd);
}

void sk_start() {
  if (s_sk) return;
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.server_port = SK_PORT;
  c.ctrl_port = 32770;   // anderer Steuerport als der Haupt-Webserver
  c.max_open_sockets = 5;
  c.max_uri_handlers = 3;
  c.stack_size = 6144;
  c.lru_purge_enable = true;
  c.close_fn = sk_close;
  if (httpd_start(&s_sk, &c) != ESP_OK) {
    s_sk = nullptr;
    return;
  }
  httpd_uri_t u = {};
  u.uri = "/signalk";
  u.method = HTTP_GET;
  u.handler = h_disc;
  httpd_register_uri_handler(s_sk, &u);
  httpd_uri_t w = {};
  w.uri = "/signalk/v1/stream";
  w.method = HTTP_GET;
  w.handler = h_stream;
  w.is_websocket = true;
  httpd_register_uri_handler(s_sk, &w);
  if (!s_mdns_sk) {
    s_mdns_sk = MDNS.addService("signalk-ws", "tcp", SK_PORT);
    if (s_mdns_sk) MDNS.addServiceTxt("signalk-ws", "tcp", "roles", "master,main");
  }
}
void sk_stop() {
  if (!s_sk) return;
  httpd_stop(s_sk);   // schliesst alle Verbindungen (sk_close)
  s_sk = nullptr;
  std::lock_guard<std::mutex> l(s_skm);
  s_skfd.clear();
  if (s_mdns_sk) {
    mdns_service_remove("_signalk-ws", "_tcp");
    s_mdns_sk = false;
  }
}

struct SkJob {
  std::string msg;
};
void sk_send_work(void *arg) {   // im Task des Signal-K-Servers
  SkJob *j = (SkJob *)arg;
  std::vector<int> fds;
  {
    std::lock_guard<std::mutex> l(s_skm);
    fds = s_skfd;
  }
  for (int fd : fds) {
    if (httpd_ws_get_fd_info(s_sk, fd) != HTTPD_WS_CLIENT_WEBSOCKET) continue;
    httpd_ws_frame_t f = {};
    f.type = HTTPD_WS_TYPE_TEXT;
    f.payload = (uint8_t *)j->msg.data();
    f.len = j->msg.size();
    if (httpd_ws_send_frame_async(s_sk, fd, &f) != ESP_OK) httpd_sess_trigger_close(s_sk, fd);
  }
  delete j;
}
void sk_tick(const N2kNav &n) {
  {
    std::lock_guard<std::mutex> l(s_skm);
    if (!s_sk || s_skfd.empty()) return;
  }
  std::string d = delta(n);
  if (d.empty()) return;
  SkJob *j = new SkJob{d};
  if (httpd_queue_work(s_sk, sk_send_work, j) != ESP_OK) delete j;
}

}  // namespace

void n2k_net_apply(const N2kCfg &c) {
  if (c.on && c.n0183) nmea_start();
  else nmea_stop();
  if (c.on && c.sk) sk_start();
  else sk_stop();
}

void n2k_net_tick(const N2kNav &n) {
  if (s_lsock >= 0 || s_usock >= 0) nmea_tick(n);
  if (s_sk) sk_tick(n);
}

N2kNetState n2k_net_state() {
  N2kNetState s;
  for (int c : s_cli) s.tcp_clients += c >= 0;
  std::lock_guard<std::mutex> l(s_skm);
  s.sk_clients = (int)s_skfd.size();
  return s;
}
#endif
