// GPS-Empfaenger am Kabel – siehe gps.h und docs/protokolle/gps_nmea_ubx.md
#include "app_config.h"
#include "panel_pins.h"
#include "gps.h"
#if WITH_GPS
#include <Arduino.h>
#include <Preferences.h>
#include <ctype.h>
#include <math.h>
#include <mutex>
#include <string.h>
#include <time.h>
#include "driver/gpio.h"
#include "soc/soc_caps.h"
#include "pt_ext.h"
#include "serport.h"
#include "sat_proto.h"
#include "app.h"
#include "audio.h"
#include "net.h"
#include "notify.h"
#include "lin_heat.h"
#include "cibus.h"
#include "votronic.h"
#include "hobby.h"
#include "zb_direct.h"
#include "meshtastic.h"
#include "modem.h"
#include "nbus.h"
#include "masscombi.h"
#include "btmod.h"
#include "i18n/i18n.h"
#include "pincode.h"
#include <esp_random.h>

namespace {

const uint32_t FIX_MS = 10000;        // so lange gilt eine Position als aktuell
const uint32_t DATA_MS = 10000;       // so lange ohne gueltige Zeile: "keine Daten"
const uint32_t SCAN_MS = 2500;        // automatische Baudrate: so lange je Geschwindigkeit lauschen
const uint32_t TIME_EVERY_MS = 600000;   // Uhrzeit hoechstens alle 10 min nachstellen
const uint32_t OUT_MS = 10000;        // Wegfahr-Alarm: so lange ausserhalb (GPS-Spruenge)
const uint32_t IN_MS = 30000;         // … und so lange wieder innen, bis er endet
const uint32_t MESH_FIX_MS = 900000;  // Quelle Meshtastic: Position gilt so lange (das Geraet meldet seltener)
const uint32_t PHONE_FIX_MS = 86400000;   // Quelle Handy: Position gilt 24 h (kommt nur beim Oeffnen der App / Knopf)
const uint32_t TONE_FOR_MS = 120000;  // Alarmton hoechstens 2 min (die Nachricht aufs Handy ist das Wichtige)
const uint32_t BAUDS[] = {9600, 38400, 115200, 57600, 4800};

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

GpsCfg s_cfg;
uint32_t s_ver = 1;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;

enum : uint8_t { SYS_GPS = 1, SYS_GLO = 2, SYS_GAL = 4, SYS_BDS = 8, SYS_QZS = 16 };

struct St {
  uint32_t data_ms = 0, fix_ms = 0, time_ms = 0;
  // Zeitpunkt der Position an der Quelle: Modul = fix_ms; Meshtastic = Empfang des Pakets, Handy = Eingang des
  // Standorts (fix_ms wird dort jede Sekunde mit der alten Position erneuert und sagt nichts ueber ihr Alter)
  uint32_t src_ms = 0;
  bool fix = false;
  double lat = NAN, lon = NAN;
  float alt = NAN, kmh = NAN, course = NAN, hdop = NAN;
  int used = -1;
  int view[5] = {-1, -1, -1, -1, -1};   // je System (GSV)
  uint32_t sys_ms[5] = {0, 0, 0, 0, 0};
  std::string module;
  uint8_t gen = 0;                      // u-blox-Generation 6/7/8/9/10, 0 = unbekannt
  bool gal_done = false;
  std::string gal_note;
  uint32_t baud = 0, lines = 0, bad = 0;
  bool moving = false;
  uint32_t mv_since = 0;
  bool time_set = false;
  std::string status;
} s;

// Wegfahr-Alarm (gespeichert: scharf + Abstellort)
bool s_armed = false;
constexpr float GPS_MIN_KMH = 10.0f;   // darunter Geschwindigkeit 0 (Positions-Zittern im Stand)
double s_alat = NAN, s_alon = NAN;
float s_dist = NAN;
uint32_t s_mesh_ms = 0;   // Quelle Meshtastic: Empfangszeit der zuletzt uebernommenen Position
// Quelle Handy: zuletzt von der App geschickter Standort (nur RAM – nach einem Neustart schickt ihn die App beim Oeffnen neu)
struct Phone {
  bool have = false;
  double lat = NAN, lon = NAN;
  float alt = NAN, acc = NAN;
  uint32_t ms = 0;
} s_ph;
bool s_alarm = false;
uint32_t s_out_since = 0, s_in_since = 0, s_alarm_ms = 0, s_tone_ms = 0;
// Code zum Ausschalten am Panel (pincode.h): nur SHA-256(Salz + Code), NVS "pinh"/"pins"
PinCode s_pin;

void set_status(const std::string &t) {
  Lock l;
  if (s.status != t) {
    s.status = t;
    s_ver++;
  }
}

std::string num(double v, int dec, bool comma = true) {   // comma = false: mit Punkt (Adressen)
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  for (char *p = b; comma && *p; p++)
    if (*p == '.') *p = ',';
  return b;
}

// Standort als Text: "50,12345° N, 8,65432° O"
std::string pos_text(double la, double lo) {
  return num(fabs(la), 5) + "\xC2\xB0 " + (la < 0 ? tr("S") : tr("N")) + ", " + num(fabs(lo), 5) + "\xC2\xB0 " +
         (lo < 0 ? tr("W") : tr("O"));
}

// Abstand (m) – flache Naeherung wie beim Ankeralarm (n2k.cpp), genau genug fuer einige Kilometer
float dist_m(double la1, double lo1, double la2, double lo2) {
  const double R = 6371000.0, rad = M_PI / 180.0;
  double dx = (lo2 - lo1) * rad * cos((la1 + la2) / 2 * rad) * R, dy = (la2 - la1) * rad * R;
  return (float)sqrt(dx * dx + dy * dy);
}

std::string systems_text() {   // unter Lock
  static const char *N[5] = {"GPS", "GLONASS", "Galileo", "BeiDou", "QZSS"};
  std::string t;
  for (int i = 0; i < 5; i++)
    if (s.sys_ms[i] && millis() - s.sys_ms[i] < 30000) t += (t.empty() ? "" : " + ") + std::string(N[i]);
  return t;
}
int view_total() {   // unter Lock
  int n = -1;
  for (int i = 0; i < 5; i++)
    if (s.view[i] >= 0 && s.sys_ms[i] && millis() - s.sys_ms[i] < 30000) n = (n < 0 ? 0 : n) + s.view[i];
  return n;
}

// ---------------------------------------------------------------- NMEA
int sys_of(const char *talker) {   // Index in view/sys_ms, -1 = gemischt/unbekannt
  if (!strncmp(talker, "GP", 2)) return 0;
  if (!strncmp(talker, "GL", 2)) return 1;
  if (!strncmp(talker, "GA", 2)) return 2;
  if (!strncmp(talker, "GB", 2) || !strncmp(talker, "BD", 2)) return 3;
  if (!strncmp(talker, "GQ", 2)) return 4;
  return -1;
}

// "4807.038" + "N" -> 48,1173 Grad
double nmea_deg(const char *v, const char *h) {
  if (!*v || !*h) return NAN;
  double x = atof(v);
  int d = (int)(x / 100);
  double r = d + (x - d * 100) / 60.0;
  return (*h == 'S' || *h == 'W') ? -r : r;
}

int64_t days_civil(int y, unsigned m, unsigned d) {   // Tage seit 1970-01-01 (Howard Hinnant)
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

// neue Position uebernehmen (unter Lock): Faehrt-Erkennung, Geschwindigkeit im Stand 0
void fix_update(double la, double lo, float kmh, float crs, uint32_t now) {
  bool moved = !s.fix || fabs(la - s.lat) > 1e-5 || fabs(lo - s.lon) > 1e-5;
  s.fix = true;
  s.fix_ms = now;
  s.src_ms = now;   // Meshtastic/Handy setzen danach die echte Empfangszeit
  s.lat = la;
  s.lon = lo;
  s.kmh = kmh;
  s.course = crs;
  if (moved) s_ver++;
  // Faehrt: ab 10 km/h fuer 5 s, steht wieder: unter 3 km/h fuer 60 s
  bool fast = !isnan(kmh) && kmh >= GPS_MIN_KMH, slow = isnan(kmh) || kmh < 3;
  if (s.moving ? slow : fast) {
    if (!s.mv_since) s.mv_since = now;
    if (now - s.mv_since >= (s.moving ? 60000u : 5000u)) {
      s.moving = !s.moving;
      s.mv_since = 0;
      s_ver++;
    }
  } else {
    s.mv_since = 0;
  }
  // Im Stand zittert die Position um einige Meter -> billige Module melden dann 1-9 km/h. Unter 10 km/h immer 0
  // anzeigen (Wunsch: GPS zaehlt erst ab 10 km/h); Losfahren erkennt die Faehrt-Logik oben ab 10 km/h
  if (!isnan(kmh) && kmh < GPS_MIN_KMH) s.kmh = 0;
}

void on_rmc(char **f, int n) {
  if (n < 10) return;
  bool valid = f[2][0] == 'A';
  double la = nmea_deg(f[3], f[4]), lo = nmea_deg(f[5], f[6]);
  float kmh = *f[7] ? (float)(atof(f[7]) * 1.852) : NAN;
  float crs = *f[8] ? (float)atof(f[8]) : NAN;
  uint32_t now = millis();
  bool want_time = false;
  int64_t epoch = 0;
  {
    Lock l;
    if (valid && !isnan(la) && !isnan(lo)) {
      fix_update(la, lo, kmh, crs, now);
    } else if (s.fix) {
      s.fix = false;
      s_ver++;
    }
    // Uhrzeit: hhmmss(.ss) + ddmmyy, nur mit gueltigem Fix (vorher kann das Datum vom Modul geraten sein)
    if (valid && strlen(f[1]) >= 6 && strlen(f[9]) == 6 && (!s.time_ms || now - s.time_ms >= TIME_EVERY_MS)) {
      int hh = (f[1][0] - '0') * 10 + f[1][1] - '0', mi = (f[1][2] - '0') * 10 + f[1][3] - '0',
          ss = (f[1][4] - '0') * 10 + f[1][5] - '0';
      int dd = (f[9][0] - '0') * 10 + f[9][1] - '0', mo = (f[9][2] - '0') * 10 + f[9][3] - '0',
          yy = (f[9][4] - '0') * 10 + f[9][5] - '0';
      if (dd >= 1 && dd <= 31 && mo >= 1 && mo <= 12 && yy >= 24 && hh < 24 && mi < 60 && ss < 61) {
        epoch = days_civil(2000 + yy, mo, dd) * 86400 + hh * 3600 + mi * 60 + ss;
        s.time_ms = now;
        want_time = true;
      }
    }
  }
  if (want_time && net_set_time_gps((uint32_t)epoch)) {
    Lock l;
    s.time_set = true;
  }
}

void on_gga(char **f, int n) {
  if (n < 10) return;
  Lock l;
  int q = atoi(f[6]);
  if (*f[7]) s.used = atoi(f[7]);
  s.hdop = *f[8] ? (float)atof(f[8]) : NAN;
  s.alt = q > 0 && *f[9] ? (float)atof(f[9]) : NAN;
  if (q > 0 && isnan(s.lat)) {   // Module ohne RMC
    s.lat = nmea_deg(f[2], f[3]);
    s.lon = nmea_deg(f[4], f[5]);
    s.fix = !isnan(s.lat) && !isnan(s.lon);
    s.fix_ms = millis();
    s.src_ms = s.fix_ms;
  }
}

void on_gsv(const char *talker, char **f, int n) {
  int i = sys_of(talker);
  if (i < 0 || n < 4) return;
  Lock l;
  s.view[i] = atoi(f[3]);
  s.sys_ms[i] = millis();
}

// eine Zeile "$GPRMC,…*hh" – Pruefsumme, Felder, Auswertung
void nmea_line(char *ln) {
  char *star = strrchr(ln, '*');
  if (!star || star - ln < 7 || !isxdigit((unsigned char)star[1]) || !isxdigit((unsigned char)star[2])) {
    Lock l;
    s.bad++;
    return;
  }
  uint8_t x = 0;
  for (char *p = ln + 1; p < star; p++) x ^= (uint8_t)*p;
  if (x != (uint8_t)strtoul(star + 1, nullptr, 16)) {
    Lock l;
    s.bad++;
    return;
  }
  *star = 0;
  char *f[24];
  int n = 0;
  for (char *p = ln + 1; n < 24;) {   // Felder an den Kommas trennen (leere Felder bleiben "")
    f[n++] = p;
    char *c = strchr(p, ',');
    if (!c) break;
    *c = 0;
    p = c + 1;
  }
  {
    Lock l;
    s.lines++;
    s.data_ms = millis();
  }
  const char *id = f[0];   // "GPRMC"
  if (strlen(id) < 5) return;
  const char *type = id + strlen(id) - 3;
  int sys = sys_of(id);
  if (sys >= 0 && strcmp(type, "GSV")) {
    Lock l;
    s.sys_ms[sys] = millis();   // auch ohne GSV: das System ist dabei (NEO-6 meldet nur $GP…)
  }
  if (!strcmp(type, "RMC")) on_rmc(f, n);
  else if (!strcmp(type, "GGA")) on_gga(f, n);
  else if (!strcmp(type, "GSV")) on_gsv(id, f, n);
}

// ---------------------------------------------------------------- UBX (nur u-blox)
struct Ubx {
  uint8_t st = 0, cls = 0, id = 0, ca = 0, cb = 0;
  uint16_t len = 0, at = 0;
  uint8_t buf[300];
};

void ubx_send(SerPort &ser, uint8_t cls, uint8_t id, const uint8_t *p, uint16_t n) {
  uint8_t h[6] = {0xB5, 0x62, cls, id, (uint8_t)n, (uint8_t)(n >> 8)};
  uint8_t a = 0, b = 0;
  for (int i = 2; i < 6; i++) b += (a += h[i]);
  for (uint16_t i = 0; i < n; i++) b += (a += p[i]);
  ser.write(h, 6);
  if (n) ser.write(p, n);
  uint8_t ck[2] = {a, b};
  ser.write(ck, 2);
}

// UBX-MON-VER: swVersion[30], hwVersion[10], extension[30] * n ("MOD=NEO-M8N", "PROTVER=18.00" …)
void on_monver(const uint8_t *p, uint16_t n) {
  if (n < 40) return;
  std::string hw((const char *)p + 30, strnlen((const char *)p + 30, 10));
  uint8_t gen = hw == "00040007" ? 6 : hw == "00070000" ? 7 : hw == "00080000" ? 8 : hw == "00190000" ? 9 : hw == "000A0000" ? 10 : 0;
  std::string mod;
  for (uint16_t o = 40; o + 30 <= n; o += 30) {
    std::string e((const char *)p + o, strnlen((const char *)p + o, 30));
    if (e.rfind("MOD=", 0) == 0) mod = e.substr(4);
  }
  std::string t = gen == 6 ? "u-blox 6" : gen == 7 ? "u-blox 7" : gen == 8 ? "u-blox M8" : gen == 9 ? "u-blox M9"
                : gen == 10 ? "u-blox M10" : "u-blox (HW " + hw + ")";
  if (!mod.empty()) t += " (" + mod + ")";
  Lock l;
  if (s.module != t) s_ver++;
  s.module = t;
  s.gen = gen;
}

// UBX-CFG-GNSS (Antwort auf die Abfrage): Galileo (gnssId 2) einschalten, Signal E1 – nur im RAM des Moduls
bool on_cfg_gnss(SerPort &ser, uint8_t *p, uint16_t n) {
  if (n < 4) return false;
  uint8_t blocks = p[3];
  if (n < 4 + 8 * blocks) return false;
  for (uint8_t k = 0; k < blocks; k++) {
    uint8_t *b = p + 4 + 8 * k;
    if (b[0] != 2) continue;
    uint32_t fl = b[4] | b[5] << 8 | b[6] << 16 | (uint32_t)b[7] << 24;
    if (!(fl & 1)) {
      fl = (fl & ~0x00FF0000u) | 0x00010000u | 1u;
      b[4] = (uint8_t)fl;
      b[5] = (uint8_t)(fl >> 8);
      b[6] = (uint8_t)(fl >> 16);
      b[7] = (uint8_t)(fl >> 24);
      ubx_send(ser, 0x06, 0x3E, p, n);
    }
    Lock l;
    s.gal_note.clear();
    return true;
  }
  Lock l;
  s.gal_note = tr("Die Firmware des Moduls kennt kein Galileo");
  return true;
}

void ubx_frame(SerPort &ser, Ubx &u) {
  if (u.cls == 0x0A && u.id == 0x04) on_monver(u.buf, u.len);
  else if (u.cls == 0x06 && u.id == 0x3E) {
    if (on_cfg_gnss(ser, u.buf, u.len)) {
      Lock l;
      s.gal_done = true;
    }
  }
}

// ein Byte ausserhalb einer NMEA-Zeile: UBX-Rahmen B5 62 cls id lenL lenH payload ckA ckB
void ubx_byte(SerPort &ser, Ubx &u, uint8_t c) {
  switch (u.st) {
    case 1: u.st = c == 0x62 ? 2 : 0; break;
    case 2: u.cls = c; u.ca = c; u.cb = c; u.st = 3; break;
    case 3: u.id = c; u.cb += (u.ca += c); u.st = 4; break;
    case 4: u.len = c; u.cb += (u.ca += c); u.st = 5; break;
    case 5:
      u.len |= (uint16_t)c << 8;
      u.cb += (u.ca += c);
      u.at = 0;
      u.st = u.len > sizeof(u.buf) ? 0 : u.len ? 6 : 7;
      break;
    case 6:
      u.buf[u.at++] = c;
      u.cb += (u.ca += c);
      if (u.at >= u.len) u.st = 7;
      break;
    case 7: u.st = c == u.ca ? 8 : 0; break;
    case 8:
      u.st = 0;
      if (c == u.cb) ubx_frame(ser, u);
      break;
    default: u.st = 0;
  }
}

// ---------------------------------------------------------------- Task: UART lesen
void task(void *) {
  GpsCfg c;
  {
    Lock l;
    c = s_cfg;
  }
  const bool ext = serport_is_ext(c.uart);   // SC16IS752: Pins am Baustein
  const uint32_t maxb = serport_max_baud(c.uart);   // SC16IS752 bis 38400, Software-UART bis 19200 Baud
  int bi = 0;
  uint32_t baud = c.baud ? c.baud : BAUDS[0];
  std::string err;
  SerPort *sp = serport_open(c.uart, c.rx, c.tx, baud, 512, &err, "GPS");
  if (!sp) {
    set_status(err);
    {
      Lock l;   // eigener Block: vTaskDelete kehrt nicht zurueck
      s_task = nullptr;
    }
    vTaskDelete(nullptr);
    return;
  }
  SerPort &ser = *sp;
  {
    Lock l;
    s.baud = 0;
  }
  char line[100];
  size_t ln = 0;
  bool in_line = false;
  Ubx *u = new Ubx();
  uint32_t t_baud = millis(), t_ask = 0, good_since_baud = 0;
  int asks = 0, gal_asks = 0;
  while (!s_stop) {
    int avail = ser.available();
    if (avail <= 0) {
      vTaskDelay(pdMS_TO_TICKS(30));
    }
    while (avail-- > 0) {
      int ch = ser.read();
      if (ch < 0) break;
      if (u->st) {
        ubx_byte(ser, *u, (uint8_t)ch);
        continue;
      }
      if (!in_line && ch == 0xB5) {
        u->st = 1;
        continue;
      }
      if (ch == '$') {
        in_line = true;
        ln = 0;
        line[ln++] = '$';
        continue;
      }
      if (!in_line) continue;
      if (ch == '\r' || ch == '\n') {
        line[ln] = 0;
        in_line = false;
        if (ln > 7) {
          uint32_t before;
          {
            Lock l;
            before = s.lines;
          }
          nmea_line(line);
          Lock l;
          if (s.lines != before) good_since_baud++;
        }
        continue;
      }
      if (ln < sizeof(line) - 1) line[ln++] = (char)ch;
      else in_line = false;   // zu lang: keine NMEA-Zeile
    }
    uint32_t now = millis();
    bool data;
    {
      Lock l;
      data = s.data_ms && now - s.data_ms < DATA_MS;
      if (good_since_baud >= 2 && s.baud != baud) {
        s.baud = baud;
        s_ver++;
      }
    }
    // automatische Baudrate: ohne gueltige Zeilen die naechste Geschwindigkeit probieren
    if (!c.baud && good_since_baud < 2 && now - t_baud >= SCAN_MS) {
      do bi = (bi + 1) % (int)(sizeof(BAUDS) / sizeof(BAUDS[0]));
      while (maxb && BAUDS[bi] > maxb);
      baud = BAUDS[bi];
      ser.setBaud(baud);
      t_baud = now;
      good_since_baud = 0;
      in_line = false;
      u->st = 0;
    }
    if (!c.baud && good_since_baud >= 2 && !data) {   // Daten weg: wieder suchen
      good_since_baud = 0;
      t_baud = now;
    }
    // Modul fragen (nur u-blox, nur mit TX-Leitung): welches Modul, ggf. Galileo einschalten
    if ((c.tx >= 0 || ext) && data && now - t_ask >= 5000) {
      uint8_t gen;
      bool gal_done;
      bool known;
      {
        Lock l;
        known = !s.module.empty();
        gen = s.gen;
        gal_done = s.gal_done;
      }
      if (!known && asks < 3) {
        ubx_send(ser, 0x0A, 0x04, nullptr, 0);   // MON-VER abfragen
        asks++;
        t_ask = now;
      } else if (known && gen == 8 && c.galileo && !gal_done && gal_asks < 3) {
        ubx_send(ser, 0x06, 0x3E, nullptr, 0);   // CFG-GNSS abfragen, Antwort schaltet Galileo ein
        gal_asks++;
        t_ask = now;
      }
    }
    // Zustandstext
    std::string st;
    {
      Lock l;
      int vt = view_total();
      if (c.rx < 0 && !ext) st = tr("RX-Pin einstellen");
      else if (!data) {
        st = s.bad > 20 && !s.lines ? std::string(tr("Daten unlesbar – Baudrate und Pins prüfen"))
                                    : std::string(tr("Warte auf Daten vom GPS-Modul …")) + " (" + std::to_string(baud) + " Baud)";
      } else if (s.fix && now - s.fix_ms < FIX_MS) {
        st = std::string(tr("Position")) + (s.used >= 0 ? " (" + std::to_string(s.used) + " " + tr("Satelliten") + ")" : "");
      } else if (vt > 0) {
        st = std::string(tr("Sucht Position")) + " – " + std::to_string(vt) + " " + tr("Satelliten sichtbar");
      } else {
        st = tr("Sucht Satelliten – die Antenne braucht freie Sicht zum Himmel");
      }
    }
    set_status(st);
  }
  delete u;
  delete sp;
  {
    Lock l;   // eigener Block: vTaskDelete kehrt nicht zurueck, die Sperre muss vorher frei sein
    s_task = nullptr;
  }
  vTaskDelete(nullptr);
}

void stop_task() {
  {
    Lock l;
    if (!s_task) return;
    s_stop = true;
  }
  for (int i = 0; i < 100; i++) {
    {
      Lock l;
      if (!s_task) break;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void start_task() {
  Lock l;
  if (s_task || !s_cfg.on || s_cfg.src != GPS_SRC_UART || s_cfg.rx < 0) return;
  s = St();
  s_stop = false;
  xTaskCreatePinnedToCore(task, "gps", 4096, nullptr, 2, &s_task, 1);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
std::vector<SatPoint> gp_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_cfg.on) return r;
  uint32_t now = millis();
  bool data = s.data_ms && now - s.data_ms < DATA_MS;
  bool fresh = s.fix && now - s.fix_ms < FIX_MS;
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, float v, bool on, bool ok) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok;
    p.value = v;
    p.on = on;
    p.age_s = s.fix_ms ? (int32_t)((now - s.fix_ms) / 1000) : -1;
    if (!ok) p.status = s.status;
    r.push_back(p);
  };
  add(SP_INPUT, 1, tr("GPS-Position"), SC_ONOFF, "", fresh ? 1 : 0, fresh, data);
  if (data) r.back().status = fresh ? pos_text(s.lat, s.lon) : s.status;
  add(SP_INPUT, 2, tr("Fährt"), SC_BINARY, "", s.moving ? 1 : 0, s.moving, fresh);
  add(SP_INPUT, 3, tr("Wegfahr-Alarm"), SC_ONOFF, "", s_alarm ? 1 : 0, s_alarm, true);
  if (s_alarm) r.back().status = std::string(tr("ausgelöst")) + (isnan(s_dist) ? "" : " – " + num(s_dist, 0) + " m");
  add(SP_SWITCH, 1, tr("Wegfahr-Alarm scharf"), SC_BINARY, "", s_armed ? 1 : 0, s_armed, true);
  r.back().pin_off = s_armed && s_pin.has;   // am Panel nur mit Code aus (Ziffernblock)
  add(SP_ANALOG, 1, tr("Geschwindigkeit"), SC_NONE, "km/h", fresh ? s.kmh : NAN, false, fresh && !isnan(s.kmh));
  add(SP_ANALOG, 2, tr("Höhe"), SC_NONE, "m", fresh ? s.alt : NAN, false, fresh && !isnan(s.alt));
  add(SP_ANALOG, 3, tr("Fahrtrichtung"), SC_NONE, "\xC2\xB0", fresh && s.moving ? s.course : NAN, false,
      fresh && s.moving && !isnan(s.course));
  add(SP_ANALOG, 4, tr("GPS-Satelliten"), SC_NONE, "", s.used >= 0 ? (float)s.used : NAN, false, data && s.used >= 0);
  if (s_armed)
    add(SP_ANALOG, 5, tr("Abstand zum Abstellort"), SC_NONE, "m", s_dist, false, !isnan(s_dist));
  return r;
}
uint32_t gp_version() { return s_ver; }
bool gp_switch(uint8_t idx, bool on, std::string *err) {
  if (idx != 1) return false;
  std::string e = gps_arm(on);
  if (!e.empty() && err) *err = e;
  return e.empty();
}
bool gp_pin(uint8_t idx, const std::string &pin, std::string *err) { return idx == 1 && gps_disarm_pin(pin, err); }
const PtExt GP_EXT = {GPS_SAT_ID, "GPS-Empfänger (Kabel)", gp_points, gp_version, gp_switch, nullptr, nullptr, nullptr, nullptr, gp_pin};

// ---------------------------------------------------------------- Einstellungen
void load() {
  Preferences p;
  if (!p.begin("gps", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.src = p.getUChar("src", GPS_SRC_UART);
  s_cfg.uart = p.getChar("un", 1);
  s_cfg.rx = p.getChar("rx", -1);
  s_cfg.tx = p.getChar("tx", -1);
  s_cfg.baud = p.getULong("bd", 0);
  s_cfg.galileo = p.getBool("gal", false);
  s_cfg.radius = p.getUShort("rad", 50);
  s_cfg.push = p.getBool("push", true);
  s_armed = p.getBool("arm", false);
  s_alat = p.getDouble("alat", NAN);
  s_alon = p.getDouble("alon", NAN);
  s_pin.load(p);
  p.end();
  if (isnan(s_alat) || isnan(s_alon)) s_armed = false;
}
void save() {
  Preferences p;
  if (!p.begin("gps", false)) return;
  p.putBool("on", s_cfg.on);
  p.putUChar("src", s_cfg.src);
  p.putChar("un", s_cfg.uart);
  p.putChar("rx", s_cfg.rx);
  p.putChar("tx", s_cfg.tx);
  p.putULong("bd", s_cfg.baud);
  p.putBool("gal", s_cfg.galileo);
  p.putUShort("rad", s_cfg.radius);
  p.putBool("push", s_cfg.push);
  p.putBool("arm", s_armed);
  p.putDouble("alat", s_alat);
  p.putDouble("alon", s_alon);
  p.end();
}

bool pin_hit(int a, int b) { return a >= 0 && a == b; }

// Quelle Meshtastic: eigene Position des Meshtastic-Geraets uebernehmen (aus gps_loop, jede Sekunde, kein Task)
void mesh_feed(uint32_t now) {
  MeshPos p;
  bool mon = mesh_cfg().on;
  bool have = mon && mesh_own_pos(p);   // vor der eigenen Sperre holen (keine verschachtelten Sperren)
  bool want_time = false;
  uint32_t epoch = 0;
  std::string st;
  {
    Lock l;
    uint32_t age = have ? now - p.ms : 0;
    if (!mon) {
      st = tr("Meshtastic ist ausgeschaltet – unter Netzwerk > Meshtastic einrichten");
    } else if (!have) {
      st = tr("Warte auf eine Position vom Meshtastic-Gerät (hat es GPS und ist die Position eingeschaltet?)");
    } else if (age >= MESH_FIX_MS) {
      st = std::string(tr("Letzte Position vom Meshtastic-Gerät ist zu alt")) + " (" + std::to_string(age / 60000) + " min)";
      s.data_ms = now;
    } else {
      s.data_ms = now;
      fix_update(p.lat, p.lon, p.kmh, p.course, now);   // jede Sekunde: haelt die Position frisch, Faehrt-Logik laeuft weiter
      s.src_ms = p.ms;   // echtes Alter: Empfang des Pakets
      if (p.ms != s_mesh_ms) {
        s_mesh_ms = p.ms;
        s.alt = p.alt;
        s.used = p.sats;
        s_ver++;
        // Uhrzeit nur aus einer frischen Meldung mit plausibler Zeit
        if (p.time > 1700000000u && age < 60000 && (!s.time_ms || now - s.time_ms >= TIME_EVERY_MS)) {
          epoch = p.time + age / 1000;
          s.time_ms = now;
          want_time = true;
        }
      }
      st = std::string(tr("Position vom Meshtastic-Gerät")) + " (" +
           (age < 90000 ? std::to_string(age / 1000) + " s" : std::to_string(age / 60000) + " min") + ")";
    }
    if (!(have && age < MESH_FIX_MS) && s.fix) {
      s.fix = false;
      s_ver++;
    }
  }
  set_status(st);
  if (want_time && net_set_time_gps(epoch)) {
    Lock l;
    s.time_set = true;
  }
}

// Quelle Handy: Standort aus der App frisch halten (aus gps_loop, jede Sekunde)
void phone_feed(uint32_t now) {
  std::string st;
  {
    Lock l;
    uint32_t age = s_ph.have ? now - s_ph.ms : 0;
    bool ok = s_ph.have && age < PHONE_FIX_MS;
    if (!s_ph.have) {
      st = tr("Warte auf den Standort vom Handy (App S.O.C. Live > „GPS erneuern“)");
    } else if (!ok) {
      st = std::string(tr("Standort vom Handy ist zu alt")) + " (" + std::to_string(age / 3600000) + " h)";
    } else {
      s.data_ms = now;
      fix_update(s_ph.lat, s_ph.lon, NAN, NAN, now);   // keine Geschwindigkeit: Faehrt bleibt aus
      s.src_ms = s_ph.ms;   // echtes Alter: Eingang des Standorts
      s.alt = s_ph.alt;
      std::string a = age < 120000    ? std::to_string(age / 1000) + " s"
                      : age < 7200000 ? std::to_string(age / 60000) + " min"
                                      : std::to_string(age / 3600000) + " h";
      st = std::string(tr("Standort vom Handy")) + " (" + a + (isnan(s_ph.acc) ? "" : ", \xC2\xB1 " + num(s_ph.acc, 0) + " m") + ")";
    }
    if (!ok && s.fix) {
      s.fix = false;
      s_ver++;
    }
  }
  set_status(st);
}

void push(const std::string &title, const std::string &text, int prio) {
#if WITH_NOTIFY
  std::string err;
  notify_send(title, text, prio, &err);
#else
  (void)title; (void)text; (void)prio;
#endif
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void gps_begin() {
  {
    Lock l;
    load();
  }
  pt_ext_add(&GP_EXT);
  start_task();
  GpsCfg c = gps_cfg();
  mesh_want_pos(c.on && c.src == GPS_SRC_MESH);
}

GpsCfg gps_cfg() {
  Lock l;
  return s_cfg;
}

int gps_uart_count() { return SOC_UART_HP_NUM; }

bool gps_uses(int uart, int rx, int tx) {
  Lock l;
  if (!s_cfg.on || s_cfg.src != GPS_SRC_UART) return false;
  return uart == s_cfg.uart || pin_hit(s_cfg.rx, rx) || pin_hit(s_cfg.rx, tx) || pin_hit(s_cfg.tx, rx) || pin_hit(s_cfg.tx, tx);
}

std::string gps_set(const GpsCfg &in) {
  GpsCfg c = in;
  c.radius = c.radius < 10 ? 10 : c.radius > 5000 ? 5000 : c.radius;
  bool ok_baud = !c.baud;
  for (uint32_t b : BAUDS) ok_baud |= c.baud == b;
  if (!ok_baud) return tr("Diese Baudrate gibt es hier nicht");
  if (c.src > GPS_SRC_PHONE) c.src = GPS_SRC_UART;
  if (c.on && c.src == GPS_SRC_MESH && !WITH_MESHTASTIC) return tr("Meshtastic ist in dieser Firmware nicht enthalten");
  if (c.on && c.src == GPS_SRC_UART) {
    if (serport_is_ext(c.uart)) {   // SC16IS752: Pins haengen am Baustein
      if (!serport_ext_ok(c.uart)) return tr("Diesen SC16IS752 unter „Sensoren am Kabel“ einrichten");
      if (c.baud > SERPORT_EXT_MAX_BAUD) return tr("Für diese Geschwindigkeit ist der SC16IS752 zu langsam (bis 38400 Baud)");
      c.rx = c.tx = -1;
    } else {
      if (!serport_pin_uart_ok(c.uart, SOC_UART_HP_NUM) || c.rx < 0) return tr("Schnittstelle und RX-Pin einstellen");
      if (serport_is_soft(c.uart) && c.baud > SERPORT_SOFT_MAX_BAUD) return serport_baud_err(c.uart);
      if (!GPIO_IS_VALID_GPIO(c.rx) || (c.tx >= 0 && (!GPIO_IS_VALID_OUTPUT_GPIO(c.tx) || c.tx == c.rx)))
        return tr("Diese Pins gibt es nicht oder sie sind doppelt");
    }
    {
      std::string e = panel_pins_io_conflict({c.rx, c.tx});   // Schalter/Sensoren am Kabel, Pins des Boards
      if (!e.empty()) return e;
    }
    LinCfg lc = lin_cfg();
    if (lin_dev() != LIN_OFF && (lc.uart == c.uart || pin_hit(lc.rx, c.rx) || pin_hit(lc.tx, c.rx) ||
                                 pin_hit(lc.rx, c.tx) || pin_hit(lc.tx, c.tx) || pin_hit(lc.en, c.rx) || pin_hit(lc.en, c.tx)))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon die Heizung am Kabel");
    if (cibus_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)");
    if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart))
      return tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)");
    if (btmod_hci_uart() >= 0 && btmod_hci_uart() == c.uart) return tr("Diese Schnittstelle nutzt schon das BT-Modul");
    if (mesh_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon Meshtastic");
    if (modem_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon das Mobilfunk-Modem");
    if (nbus_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der N-BUS (Büttner / Dometic)");
    if (masscombi_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder dieser Pin nutzt schon der Mass Combi (QRS232)");
#if WITH_ZB_DIRECT
    if (zbd_enabled() && (c.uart == (int)ZBD_UART || c.rx == ZBD_RX || c.rx == ZBD_TX || c.tx == ZBD_RX || c.tx == ZBD_TX))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon das Zigbee-Modul");
#endif
  }
  bool restart;
  {
    Lock l;
    restart = c.on != s_cfg.on || c.src != s_cfg.src || c.uart != s_cfg.uart || c.rx != s_cfg.rx || c.tx != s_cfg.tx ||
              c.baud != s_cfg.baud || c.galileo != s_cfg.galileo;
  }
  if (restart) stop_task();
  {
    Lock l;
    s_cfg = c;
    if (!c.on) {
      s_alarm = false;
      s_dist = NAN;
    }
    if (restart) {
      s = St();
      s_mesh_ms = 0;
      if (c.src != GPS_SRC_PHONE) s_ph = Phone();
    }
    if (c.src == GPS_SRC_PHONE) {   // mit dem Handy-Standort gibt es keinen Wegfahr-Alarm
      s_armed = false;
      s_alarm = false;
    }
    save();
    s_ver++;
  }
  mesh_want_pos(c.on && c.src == GPS_SRC_MESH);
  if (restart) start_task();
  return "";
}

GpsInfo gps_info() {
  GpsInfo i;
  Lock l;
  uint32_t now = millis();
  i.running = s_task != nullptr;
  i.data = s.data_ms && now - s.data_ms < DATA_MS;
  i.fix = s.fix && now - s.fix_ms < FIX_MS;
  i.lat = s.lat;
  i.lon = s.lon;
  i.alt = s.alt;
  i.kmh = s.kmh;
  i.course = s.course;
  i.hdop = s.hdop;
  i.used = s.used;
  i.view = view_total();
  i.systems = systems_text();
  i.module = s.module;
  if (!s.gal_note.empty()) i.module += (i.module.empty() ? "" : " – ") + s.gal_note;
  i.baud = s.baud;
  i.age_s = s.fix_ms ? (int32_t)((now - s.fix_ms) / 1000) : -1;
  i.src_age_s = s.src_ms ? (int32_t)((now - s.src_ms) / 1000) : -1;
  i.moving = s.moving;
  i.armed = s_armed;
  i.alat = s_alat;
  i.alon = s_alon;
  i.dist = s_dist;
  i.alarm = s_alarm;
  i.time_set = s.time_set;
  i.status = s_cfg.on ? s.status : std::string();
  i.lines = s.lines;
  i.bad = s.bad;
  return i;
}

std::string gps_phone(double lat, double lon, float alt, float acc, uint32_t epoch) {
  if (isnan(lat) || isnan(lon) || lat < -90 || lat > 90 || lon < -180 || lon > 180 || (lat == 0 && lon == 0))
    return tr("Ungültiger Standort");
  GpsCfg c = gps_cfg();
  if (!c.on) {   // GPS aus: mit Quelle Handy einschalten (braucht keine Pins)
    c.on = true;
    c.src = GPS_SRC_PHONE;
    std::string e = gps_set(c);
    if (!e.empty()) return e;
  } else if (c.src != GPS_SRC_PHONE) {
    return tr("Am Panel ist ein GPS-Modul bzw. Meshtastic als Quelle eingestellt – der Standort vom Handy wird nicht gebraucht");
  }
  bool want_time = false;
  {
    Lock l;
    s_ph.have = true;
    s_ph.lat = lat;
    s_ph.lon = lon;
    s_ph.alt = alt;
    s_ph.acc = acc;
    s_ph.ms = millis();
    s_ver++;
    if (epoch > 1700000000u && (!s.time_ms || millis() - s.time_ms >= TIME_EVERY_MS)) {
      s.time_ms = millis();
      want_time = true;
    }
  }
  phone_feed(millis());   // sofort uebernehmen (Wetter, Kacheln)
  if (want_time && net_set_time_gps(epoch)) {   // nur, wenn das Panel keine Internetzeit hat
    Lock l;
    s.time_set = true;
  }
  return "";
}

bool gps_pin_set() {
  Lock l;
  return s_pin.has;
}

std::string gps_set_pin(const std::string &pin) {
  Lock l;
  std::string e = s_pin.store("gps", pin);
  if (e.empty()) s_ver++;
  return e;
}

bool gps_disarm_pin(const std::string &pin, std::string *err) {
  {
    Lock l;
    if (!s_pin.check(pin, err)) {
      log_w("Wegfahr-Alarm: falscher Code am Panel");
      return false;
    }
  }
  std::string e = gps_arm(false);
  if (!e.empty() && err) *err = e;
  return e.empty();
}

std::string gps_arm(bool on) {
  Lock l;
  if (on) {
    if (!s_cfg.on) return tr("Der GPS-Empfänger ist ausgeschaltet");
    if (s_cfg.src == GPS_SRC_PHONE) return tr("Mit dem Standort vom Handy gibt es keinen Wegfahr-Alarm (das Handy ist meist nicht im Fahrzeug)");
    if (!s.fix || millis() - s.fix_ms >= FIX_MS) return tr("Noch keine GPS-Position – Wegfahr-Alarm kann nicht scharf geschaltet werden");
    s_armed = true;
    s_alat = s.lat;
    s_alon = s.lon;
  } else {
    s_armed = false;
  }
  s_alarm = false;
  s_dist = NAN;
  s_out_since = s_in_since = 0;
  save();
  s_ver++;
  return "";
}

// Hauptschleife, hoechstens einmal je Sekunde: Abstand zum Abstellort, Alarm, Ton
void gps_loop() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 1000) return;
  last = now;
  {
    bool feed;
    {
      Lock l;
      feed = s_cfg.on && s_cfg.src == GPS_SRC_MESH;
      if (s_cfg.on && s_cfg.src == GPS_SRC_PHONE) phone_feed(now);   // Sperre ist rekursiv
    }
    if (feed) mesh_feed(now);
  }
  std::string toast, ptitle, ptext;
  int pprio = 3;
  bool tone = false;
  {
    Lock l;
    if (!s_cfg.on || !s_armed) {
      if (s_alarm) {
        s_alarm = false;
        s_ver++;
      }
      return;
    }
    if (!s.fix || now - s.fix_ms >= FIX_MS) {
      // ohne Position kein Alarm (unter dem Dach oft kein Empfang) – der Abstand bleibt stehen
      s_out_since = s_in_since = 0;
    } else {
      float d = dist_m(s_alat, s_alon, s.lat, s.lon);
      if (isnan(s_dist) || fabsf(d - s_dist) >= 1.0f) s_ver++;
      s_dist = d;
      if (d > s_cfg.radius) {
        s_in_since = 0;
        if (!s_out_since) s_out_since = now;
        if (!s_alarm && now - s_out_since >= OUT_MS) {
          s_alarm = true;
          s_alarm_ms = now;
          s_tone_ms = 0;
          s_ver++;
          char b[128];
          snprintf(b, sizeof(b), tr("Fahrzeug %.0f m vom Abstellort entfernt (Radius %u m)"), (double)d, (unsigned)s_cfg.radius);
          toast = std::string(tr("Wegfahr-Alarm")) + ": " + b;
          if (s_cfg.push) {
            ptitle = tr("Wegfahr-Alarm");
            ptext = std::string(b) + "\n" + pos_text(s.lat, s.lon) + "\nhttps://www.openstreetmap.org/?mlat=" +
                    num(s.lat, 6, false) + "&mlon=" + num(s.lon, 6, false);
            pprio = 5;
          }
        }
      } else {
        s_out_since = 0;
        if (s_alarm) {
          if (!s_in_since) s_in_since = now;
          if (now - s_in_since >= IN_MS) {
            s_alarm = false;
            s_ver++;
            toast = tr("Wegfahr-Alarm vorbei – Fahrzeug wieder am Abstellort");
            if (s_cfg.push) {
              ptitle = tr("Wegfahr-Alarm vorbei");
              ptext = tr("Fahrzeug wieder am Abstellort");
            }
          }
        }
      }
    }
    if (s_alarm && now - s_alarm_ms < TONE_FOR_MS && (!s_tone_ms || now - s_tone_ms >= 4000)) {
      s_tone_ms = now;
      tone = true;
    }
  }
  if (!toast.empty()) app_toast("%s", toast.c_str());
  if (!ptitle.empty()) push(ptitle, ptext, pprio);
  if (tone) audio_tone(AUDIO_TONE_ALARM);
}

void gps_debug() {
  GpsInfo i = gps_info();
  GpsCfg c = gps_cfg();
  if (c.src == GPS_SRC_MESH)
    log_printf("GPS: %s, Quelle Meshtastic-Geraet\n", c.on ? "an" : "aus");
  else if (c.src == GPS_SRC_PHONE)
    log_printf("GPS: %s, Quelle Handy (App), Alter %ld s\n", c.on ? "an" : "aus", (long)i.age_s);
  else
    log_printf("GPS: %s, UART%d RX %d TX %d, Baud %s (erkannt %lu), Task %d\n", c.on ? "an" : "aus", c.uart, c.rx, c.tx,
               c.baud ? std::to_string(c.baud).c_str() : "auto", (unsigned long)i.baud, i.running);
  log_printf("  %s – Zeilen %lu gueltig, %lu verworfen; Modul: %s; Systeme: %s\n", i.status.c_str(), (unsigned long)i.lines,
             (unsigned long)i.bad, i.module.empty() ? "unbekannt" : i.module.c_str(), i.systems.empty() ? "-" : i.systems.c_str());
  log_printf("  Fix %d, %.6f %.6f, Hoehe %.1f m, %.1f km/h, Sat %d/%d, HDOP %.1f, Alter %ld s, faehrt %d, Uhrzeit vom GPS %d\n",
             i.fix, i.lat, i.lon, (double)i.alt, (double)i.kmh, i.used, i.view, (double)i.hdop, (long)i.age_s, i.moving, i.time_set);
  log_printf("  Wegfahr-Alarm: scharf %d, Abstellort %.6f %.6f, Abstand %.0f m, Radius %u m, ausgeloest %d\n", i.armed, i.alat,
             i.alon, (double)i.dist, (unsigned)c.radius, i.alarm);
}

#endif   // WITH_GPS
