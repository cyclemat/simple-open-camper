// NMEA 2000 am CAN-Bus – siehe n2k.h. BETA, an keinem Boot getestet.
//
// Weg der Daten: CAN-Task (can.cpp) -> on_frame() -> Warteschlange -> Task "n2k" -> NMEA2000-Bibliothek (setzt
// mehrteilige Nachrichten zusammen) -> on_msg() -> Werteliste -> pt_ext ("NMEA 2000").
// Die Bibliothek bekommt ihre Rahmen ueber tN2kSoc (statt eines eigenen CAN-Treibers) und laeuft nur mithoerend
// (N2km_ListenOnly): kein Address Claim, keine Antworten, kein Senden.
//
// Punkte (Art/Nummer, bleiben fest, damit Kacheln nach einem Neustart passen):
//   Tank     1 + Art*16 + Instanz            (127505; Art 0 Kraftstoff … 6 Benzin, Instanz 0–15)
//   Temp     1 + Quelle*8 + Instanz          (130312/130316/130311/130310; Quelle 0–15, Instanz 0–7)
//   Eingang  1 + Bank*28 + Schalter-1        (127501, nur Anzeige; Bank 0–7)
//   Analog   1–80  Batterie/DC je Instanz 0–15: +0 Spannung, +1 Strom, +2 Ladestand, +3 Temperatur, +4 Restzeit
//            81–112 Motor je Instanz 0–3: +0 Drehzahl, +1 Kuehlwasser, +2 Oeldruck, +3 Oeltemperatur,
//                   +4 Lichtmaschine, +5 Verbrauch, +6 Betriebsstunden, +7 Last
//            120 Tiefe, 121 Fahrt durchs Wasser, 122 Fahrt ueber Grund, 123 Kurs ueber Grund, 124 Steuerkurs,
//            127 Ruder, 130/131 scheinbarer Wind (Staerke/Winkel), 132/133 wahrer Wind (Staerke/Winkel),
//            134 Windrichtung, 140–147 Luftfeuchte (Quelle innen/aussen, Instanz 0–3),
//            150–185 Druck (Quelle 0–8, Instanz 0–3), 190 Abstand zum Anker
//   Eingang  250 Ankeralarm (an = Alarm)
// Position und Uhrzeit (129025/129029/126992) nur fuer Bootsseite, Ankeralarm und Weitergabe (n2k_nav).
#include "app_config.h"
#include "n2k.h"
#if WITH_N2K
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <string.h>
#include <mutex>
#include <vector>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <NMEA2000.h>
#include <N2kMessages.h>
#include "pt_ext.h"
#include "sat_proto.h"
#include "app.h"
#include "audio.h"
#include "notify.h"
#include "victron.h"
#include "ui/ui_internal.h"   // ui_tile_model / ui_vic_get: Werte der Panel-Geraete zum Senden (nur in der Hauptschleife)
#include "i18n/i18n.h"

namespace {

const uint32_t LOST_MS = 30000;
const size_t MAX_VALS = 160;
const size_t MAX_SEEN = 48;
const double KN = 1.943844;   // m/s -> Knoten

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

N2kCfg s_cfg;
uint32_t s_ver = 1;
int s_sub = 0;
QueueHandle_t s_q = nullptr;          // einmal angelegt, bleibt (Handler kann nach dem Abmelden noch einmal laufen)
TaskHandle_t volatile s_task = nullptr;
volatile bool s_run = false;
uint32_t s_lost = 0;

struct Val {
  SatPointKind kind;
  uint8_t idx;
  uint8_t cls;
  const char *unit;
  std::string name;
  float v = NAN;
  uint32_t ms = 0;
};
std::vector<Val> s_vals;
std::vector<N2kSeen> s_seen;

// Position und Uhrzeit (doppelt genau, nicht in der Werteliste)
const uint32_t NAV_MS = 10000;        // Navigationswerte gelten 10 s
double s_lat = NAN, s_lon = NAN;
uint32_t s_pos_ms = 0;
uint16_t s_days = 0;
double s_secs = NAN;
uint32_t s_time_ms = 0;

// Ankeralarm (Anker und Radius im NVS, ueberstehen einen Neustart)
struct Anchor {
  bool on = false;
  double lat = NAN, lon = NAN;
} s_anc;
float s_anc_dist = NAN, s_anc_brg = NAN;
uint8_t s_alarm = 0;                  // 0 ruhig, 1 ausserhalb, 2 keine Position
bool s_quiet = false;
uint32_t s_out_since = 0, s_in_since = 0, s_lost_since = 0, s_tone_ms = 0;
const uint32_t ANC_OUT_MS = 10000;    // so lange ausserhalb, bevor es Alarm gibt (GPS-Spruenge)
const uint32_t ANC_IN_MS = 20000;     // so lange wieder innerhalb, bevor der Alarm endet
const uint32_t ANC_LOST_MS = 30000;   // so lange ohne Position, bevor es Alarm gibt
const uint8_t IDX_ANC_DIST = 190;     // Analog "Abstand zum Anker"
const uint8_t IDX_ANC_ALARM = 250;    // Eingang "Ankeralarm"

// Senden (Panel als Geraet am Bus). Die Werte sammelt die Hauptschleife (ui_tile_model), gesendet wird im Task "n2k".
bool s_node = false;                  // Modus, mit dem die Bibliothek angelegt wurde (gilt bis zum Neustart)
uint8_t s_sa = 34;                    // eigene Adresse (gespeichert, falls am Bus eine andere vergeben wurde)
struct OutVal {
  uint8_t what = 0, type = 0, inst = 0;
  float a = NAN, b = NAN, c = NAN;    // Tank: a Fuellstand %; Batterie: a V, b A, c Ladestand %; Temperatur: a °C; Feuchte: a %
};
std::vector<OutVal> s_outv;
bool s_out_new = false;
uint32_t s_sent = 0, s_failed = 0;
uint8_t s_sid = 0;
const unsigned long TX_PGNS[] = {127505, 127508, 127506, 130312, 130316, 130313, 0};

// ---- Anbindung der Bibliothek an can.h ----
class tN2kSoc : public tNMEA2000 {
 protected:
  bool CANOpen() override { return true; }   // CAN startet can.cpp
  bool CANSendFrame(unsigned long id, unsigned char len, const unsigned char *buf, bool) override {
    CanFrame f;   // nur mithoeren: die Bibliothek ruft das nicht auf (N2km_ListenOnly)
    f.id = id;
    f.ext = true;
    f.len = len > 8 ? 8 : len;
    memcpy(f.data, buf, f.len);
    return can_send(f);
  }
  bool CANGetFrame(unsigned long &id, unsigned char &len, unsigned char *buf) override {
    CanFrame f;
    if (!s_q || xQueueReceive(s_q, &f, 0) != pdTRUE) return false;
    id = f.id;
    len = f.len;
    memcpy(buf, f.data, f.len);
    return true;
  }
};
tN2kSoc *s_n2k = nullptr;

void on_frame(const CanFrame &f) {   // im CAN-Task: nur weiterreichen
  if (!s_run || !f.ext || f.rtr || !s_q) return;
  if (xQueueSend(s_q, &f, 0) != pdTRUE) s_lost++;
}

// ---- Werteliste ----
void put(SatPointKind k, uint8_t idx, uint8_t cls, const char *unit, double v, const char *fmt, int a = -1, int b = -1) {
  if (N2kIsNA(v) || isnan(v)) return;
  Lock l;
  Val *x = nullptr;
  for (auto &e : s_vals)
    if (e.kind == k && e.idx == idx) { x = &e; break; }
  if (!x) {
    if (s_vals.size() >= MAX_VALS) return;
    Val n;
    n.kind = k;
    n.idx = idx;
    n.cls = cls;
    n.unit = unit;
    char buf[64];
    if (a >= 0 && b >= 0) snprintf(buf, sizeof(buf), fmt, a, b);
    else if (a >= 0) snprintf(buf, sizeof(buf), fmt, a);
    else snprintf(buf, sizeof(buf), "%s", fmt);
    n.name = buf;
    s_vals.push_back(n);
    x = &s_vals.back();
    s_ver++;
  }
  float f = (float)v;
  if (isnan(x->v) || fabsf(x->v - f) > 0.0005f) s_ver++;
  x->v = f;
  x->ms = millis();
}
inline double c_of_k(double k) { return N2kIsNA(k) ? N2kDoubleNA : k - 273.15; }
inline double deg(double r) { return N2kIsNA(r) ? N2kDoubleNA : r * 180.0 / M_PI; }
inline double deg360(double r) {
  if (N2kIsNA(r)) return N2kDoubleNA;
  double d = fmod(r * 180.0 / M_PI, 360.0);
  return d < 0 ? d + 360.0 : d;
}
inline double deg180(double r) {   // Windwinkel: + Steuerbord, − Backbord
  double d = deg360(r);
  return N2kIsNA(d) ? d : (d > 180.0 ? d - 360.0 : d);
}
inline double kn(double ms) { return N2kIsNA(ms) ? N2kDoubleNA : ms * KN; }

const char *tank_fmt(int type) {
  switch (type) {
    case N2kft_Fuel: return tr("Kraftstoff %d");
    case N2kft_Water: return tr("Frischwasser %d");
    case N2kft_GrayWater: return tr("Grauwasser %d");
    case N2kft_LiveWell: return tr("Köderbecken %d");
    case N2kft_Oil: return tr("Öl %d");
    case N2kft_BlackWater: return tr("Schwarzwasser %d");
    case N2kft_FuelGasoline: return tr("Benzin %d");
    default: return tr("Tank %d");
  }
}
const char *temp_fmt(int src) {
  switch (src) {
    case N2kts_SeaTemperature: return tr("Wassertemperatur %d");
    case N2kts_OutsideTemperature: return tr("Außentemperatur %d");
    case N2kts_InsideTemperature: return tr("Innentemperatur %d");
    case N2kts_EngineRoomTemperature: return tr("Maschinenraum %d");
    case N2kts_MainCabinTemperature: return tr("Kabine %d");
    case N2kts_LiveWellTemperature: return tr("Köderbecken %d");
    case N2kts_BaitWellTemperature: return tr("Köderbehälter %d");
    case N2kts_RefridgerationTemperature: return tr("Kühlschrank %d");
    case N2kts_HeatingSystemTemperature: return tr("Heizung %d");
    case N2kts_DewPointTemperature: return tr("Taupunkt %d");
    case N2kts_ApparentWindChillTemperature: return tr("Windchill scheinbar %d");
    case N2kts_TheoreticalWindChillTemperature: return tr("Windchill wahr %d");
    case N2kts_HeatIndexTemperature: return tr("Hitzeindex %d");
    case N2kts_FreezerTemperature: return tr("Gefrierfach %d");
    case N2kts_ExhaustGasTemperature: return tr("Abgas %d");
    case N2kts_ShaftSealTemperature: return tr("Wellendichtung %d");
    default: return tr("Temperatur %d");
  }
}
const char *press_fmt(int src) {
  switch (src) {
    case N2kps_Atmospheric: return tr("Luftdruck %d");
    case N2kps_Water: return tr("Wasserdruck %d");
    case N2kps_Steam: return tr("Dampfdruck %d");
    case N2kps_CompressedAir: return tr("Druckluft %d");
    case N2kps_Hydraulic: return tr("Hydraulikdruck %d");
    case N2kps_Filter: return tr("Filterdruck %d");
    case N2kps_AltimeterSetting: return tr("Höhenmesser-Einstellung %d");
    case N2kps_Oil: return tr("Öldruck %d");
    case N2kps_Fuel: return tr("Kraftstoffdruck %d");
    default: return tr("Druck %d");
  }
}

void temp(int src, int inst, double kelvin) {
  if (src < 0 || src > 15 || inst < 0 || inst > 7) return;
  put(SP_TEMP, (uint8_t)(1 + src * 8 + inst), SC_TEMP, "°C", c_of_k(kelvin), temp_fmt(src), inst + 1);
}
void humid(int src, int inst, double pct) {
  if (src < 0 || src > 1 || inst < 0 || inst > 3) return;
  put(SP_ANALOG, (uint8_t)(140 + src * 4 + inst), SC_HUMIDITY, "%", pct,
      src ? tr("Luftfeuchte außen %d") : tr("Luftfeuchte innen %d"), inst + 1);
}
void press(int src, int inst, double pa) {
  if (src < 0 || src > 8 || inst < 0 || inst > 3 || N2kIsNA(pa)) return;
  bool atm = src == N2kps_Atmospheric;
  put(SP_ANALOG, (uint8_t)(150 + src * 4 + inst), SC_PRESSURE, atm ? "hPa" : "bar", atm ? pa / 100.0 : pa / 100000.0,
      press_fmt(src), inst + 1);
}

// Nachricht auswerten; true = vom Panel genutzt
bool decode(const tN2kMsg &m) {
  unsigned char sid, inst;
  switch (m.PGN) {
    case 127505: {   // Tank
      tN2kFluidType t;
      double lvl, cap;
      if (!ParseN2kPGN127505(m, inst, t, lvl, cap) || (int)t > 6 || inst > 15) return false;
      if (!N2kIsNA(lvl)) lvl = lvl < 0 ? 0 : (lvl > 100 ? 100 : lvl);
      put(SP_TANK, (uint8_t)(1 + (int)t * 16 + inst), SC_LEVEL, "%", lvl, tank_fmt((int)t), inst + 1);
      return true;
    }
    case 127508: {   // Batterie: Spannung, Strom, Temperatur
      double v, a, t;
      if (!ParseN2kPGN127508(m, inst, v, a, t, sid) || inst > 15) return false;
      uint8_t b = 1 + inst * 5;
      put(SP_ANALOG, b, SC_VOLTAGE, "V", v, tr("Batterie %d Spannung"), inst + 1);
      put(SP_ANALOG, b + 1, SC_CURRENT, "A", a, tr("Batterie %d Strom"), inst + 1);
      put(SP_ANALOG, b + 3, SC_TEMP, "°C", c_of_k(t), tr("Batterie %d Temperatur"), inst + 1);
      return true;
    }
    case 127506: {   // DC ausfuehrlich: Ladestand, Restzeit
      tN2kDCType dt;
      unsigned char soc, soh;
      double rem, rip, cap;
      if (!ParseN2kPGN127506(m, sid, inst, dt, soc, soh, rem, rip, cap) || inst > 15) return false;
      uint8_t b = 1 + inst * 5;
      if (!N2kIsNA(soc) && soc <= 100) put(SP_ANALOG, b + 2, SC_LEVEL, "%", soc, tr("Batterie %d Ladestand"), inst + 1);
      if (!N2kIsNA(rem)) put(SP_ANALOG, b + 4, SC_NONE, "h", rem / 3600.0, tr("Batterie %d Restzeit"), inst + 1);
      return true;
    }
    case 127488: {   // Motor schnell: Drehzahl
      double rpm, boost;
      int8_t trim;
      if (!ParseN2kPGN127488(m, inst, rpm, boost, trim) || inst > 3) return false;
      put(SP_ANALOG, (uint8_t)(81 + inst * 8), SC_NONE, "1/min", rpm, tr("Motor %d Drehzahl"), inst + 1);
      return true;
    }
    case 127489: {   // Motor dynamisch
      double op, ot, ct, alt, fr, hrs, cp, fp;
      int8_t load, torque;
      if (!ParseN2kPGN127489(m, inst, op, ot, ct, alt, fr, hrs, cp, fp, load, torque) || inst > 3) return false;
      uint8_t b = 81 + inst * 8;
      put(SP_ANALOG, b + 1, SC_TEMP, "°C", c_of_k(ct), tr("Motor %d Kühlwasser"), inst + 1);
      if (!N2kIsNA(op)) put(SP_ANALOG, b + 2, SC_PRESSURE, "bar", op / 100000.0, tr("Motor %d Öldruck"), inst + 1);
      put(SP_ANALOG, b + 3, SC_TEMP, "°C", c_of_k(ot), tr("Motor %d Öltemperatur"), inst + 1);
      put(SP_ANALOG, b + 4, SC_VOLTAGE, "V", alt, tr("Motor %d Lichtmaschine"), inst + 1);
      put(SP_ANALOG, b + 5, SC_FLOW, "l/h", fr, tr("Motor %d Verbrauch"), inst + 1);
      if (!N2kIsNA(hrs)) put(SP_ANALOG, b + 6, SC_NONE, "h", hrs / 3600.0, tr("Motor %d Betriebsstunden"), inst + 1);
      if (!N2kIsNA(load)) put(SP_ANALOG, b + 7, SC_NONE, "%", load, tr("Motor %d Last"), inst + 1);
      return true;
    }
    case 128267: {   // Wassertiefe (unter Geber + Versatz)
      double d, off, range;
      if (!ParseN2kPGN128267(m, sid, d, off, range) || N2kIsNA(d)) return false;
      put(SP_ANALOG, 120, SC_NONE, "m", d + (N2kIsNA(off) ? 0 : off), tr("Wassertiefe"));
      return true;
    }
    case 128259: {   // Fahrt durchs Wasser
      double w, g;
      tN2kSpeedWaterReferenceType r;
      if (!ParseN2kPGN128259(m, sid, w, g, r)) return false;
      put(SP_ANALOG, 121, SC_NONE, "kn", kn(w), tr("Fahrt durchs Wasser"));
      return true;
    }
    case 129026: {   // Kurs und Fahrt ueber Grund
      tN2kHeadingReference ref;
      double cog, sog;
      if (!ParseN2kPGN129026(m, sid, ref, cog, sog)) return false;
      put(SP_ANALOG, 122, SC_NONE, "kn", kn(sog), tr("Fahrt über Grund"));
      put(SP_ANALOG, 123, SC_NONE, "°", deg360(cog), tr("Kurs über Grund"));
      return true;
    }
    case 127250: {   // Steuerkurs
      double h, dev, var;
      tN2kHeadingReference ref;
      if (!ParseN2kPGN127250(m, sid, h, dev, var, ref)) return false;
      put(SP_ANALOG, 124, SC_NONE, "°", deg360(h), tr("Steuerkurs"));
      return true;
    }
    case 127245: {   // Ruder
      double pos, order;
      tN2kRudderDirectionOrder dir;
      if (!ParseN2kPGN127245(m, pos, inst, dir, order) || inst != 0) return false;
      put(SP_ANALOG, 127, SC_NONE, "°", deg(pos), tr("Ruderlage"));
      return true;
    }
    case 130306: {   // Wind
      double s, a;
      tN2kWindReference r;
      if (!ParseN2kPGN130306(m, sid, s, a, r)) return false;
      if (r == N2kWind_Apparent) {
        put(SP_ANALOG, 130, SC_NONE, "kn", kn(s), tr("Wind scheinbar"));
        put(SP_ANALOG, 131, SC_NONE, "°", deg180(a), tr("Windwinkel scheinbar"));
      } else if (r == N2kWind_True_boat || r == N2kWind_True_water) {
        put(SP_ANALOG, 132, SC_NONE, "kn", kn(s), tr("Wind wahr"));
        put(SP_ANALOG, 133, SC_NONE, "°", deg180(a), tr("Windwinkel wahr"));
      } else if (r == N2kWind_True_North || r == N2kWind_Magnetic) {
        put(SP_ANALOG, 132, SC_NONE, "kn", kn(s), tr("Wind wahr"));
        put(SP_ANALOG, 134, SC_NONE, "°", deg360(a), tr("Windrichtung"));
      } else return false;
      return true;
    }
    case 130312:     // Temperatur (alt)
    case 130316: {   // Temperatur (erweitert)
      tN2kTempSource src;
      double act, set;
      bool ok = m.PGN == 130312 ? ParseN2kPGN130312(m, sid, inst, src, act, set) : ParseN2kPGN130316(m, sid, inst, src, act, set);
      if (!ok) return false;
      temp((int)src, inst, act);
      return true;
    }
    case 130310: {   // Umwelt (alt): Wasser, Aussenluft, Luftdruck
      double wt, at, p;
      if (!ParseN2kPGN130310(m, sid, wt, at, p)) return false;
      temp(N2kts_SeaTemperature, 0, wt);
      temp(N2kts_OutsideTemperature, 0, at);
      press(N2kps_Atmospheric, 0, p);
      return true;
    }
    case 130311: {   // Umwelt: Temperatur, Feuchte, Luftdruck
      tN2kTempSource ts;
      tN2kHumiditySource hs;
      double t, h, p;
      if (!ParseN2kPGN130311(m, sid, ts, t, hs, h, p)) return false;
      temp((int)ts, 0, t);
      if (hs != N2khs_Undef) humid((int)hs, 0, h);
      press(N2kps_Atmospheric, 0, p);
      return true;
    }
    case 130313: {   // Luftfeuchte
      tN2kHumiditySource hs;
      double h;
      if (!ParseN2kPGN130313(m, sid, inst, hs, h)) return false;
      humid((int)hs, inst, h);
      return true;
    }
    case 130314: {   // Druck
      tN2kPressureSource ps;
      double p;
      if (!ParseN2kPGN130314(m, sid, inst, ps, p)) return false;
      press((int)ps, inst, p);
      return true;
    }
    case 129025: {   // Position (schnell)
      double la, lo;
      if (!ParseN2kPGN129025(m, la, lo) || N2kIsNA(la) || N2kIsNA(lo) || fabs(la) > 90 || fabs(lo) > 180) return false;
      Lock l;
      s_lat = la;
      s_lon = lo;
      s_pos_ms = millis();
      return true;
    }
    case 129029: {   // GNSS: Position, Datum und Uhrzeit
      uint16_t days, rsid;
      double secs, la, lo, alt, hdop, pdop, geo, age;
      tN2kGNSStype gt, rt;
      tN2kGNSSmethod gm;
      unsigned char nsat, nref;
      if (!ParseN2kPGN129029(m, sid, days, secs, la, lo, alt, gt, gm, nsat, hdop, pdop, geo, nref, rt, rsid, age)) return false;
      Lock l;
      if (!N2kIsNA(secs) && days > 0 && days != 0xFFFF) {
        s_days = days;
        s_secs = secs;
        s_time_ms = millis();
      }
      if (gm == N2kGNSSm_noGNSS || N2kIsNA(la) || N2kIsNA(lo) || fabs(la) > 90 || fabs(lo) > 180) return true;
      s_lat = la;
      s_lon = lo;
      s_pos_ms = millis();
      return true;
    }
    case 126992: {   // Datum und Uhrzeit
      uint16_t days;
      double secs;
      tN2kTimeSource ts;
      if (!ParseN2kPGN126992(m, sid, days, secs, ts) || N2kIsNA(secs) || days == 0 || days == 0xFFFF) return false;
      Lock l;
      s_days = days;
      s_secs = secs;
      s_time_ms = millis();
      return true;
    }
    case 127501: {   // Schalterbank: Zustand (nur Anzeige)
      tN2kBinaryStatus st;
      if (!ParseN2kPGN127501(m, inst, st) || inst > 7) return false;
      for (uint8_t i = 1; i <= 28; i++) {
        tN2kOnOff o = N2kGetStatusOnBinaryStatus(st, i);
        if (o != N2kOnOff_On && o != N2kOnOff_Off) continue;
        put(SP_INPUT, (uint8_t)(1 + inst * 28 + (i - 1)), SC_ONOFF, "", o == N2kOnOff_On ? 1 : 0,
            tr("Bank %d Schalter %d"), inst + 1, i);
      }
      return true;
    }
    default: return false;
  }
}

void on_msg(const tN2kMsg &m) {   // im Task "n2k"
  bool used = decode(m);
  Lock l;
  for (auto &s : s_seen)
    if (s.pgn == m.PGN && s.src == m.Source) { s.n++; s.used = used; return; }
  if (s_seen.size() < MAX_SEEN) {
    N2kSeen s;
    s.pgn = m.PGN;
    s.src = m.Source;
    s.n = 1;
    s.used = used;
    s_seen.push_back(s);
  }
}

inline double na(float v) { return isnan(v) ? N2kDoubleNA : (double)v; }

void send_out() {   // im Task "n2k"
  std::vector<OutVal> v;
  {
    Lock l;
    if (!s_out_new) return;
    s_out_new = false;
    v = s_outv;
  }
  unsigned char sid = s_sid++;
  auto go = [](const tN2kMsg &m) {
    if (s_n2k->SendMsg(m)) s_sent++;
    else s_failed++;
  };
  for (auto &o : v) {
    tN2kMsg m;
    if (o.what == 0 && !isnan(o.a)) {
      SetN2kPGN127505(m, o.inst, (tN2kFluidType)o.type, o.a, N2kDoubleNA);
      go(m);
    } else if (o.what == 1) {
      if (!isnan(o.a)) {
        SetN2kPGN127508(m, o.inst, o.a, na(o.b), N2kDoubleNA, sid);
        go(m);
      }
      if (!isnan(o.c)) {
        tN2kMsg m2;
        SetN2kPGN127506(m2, sid, o.inst, N2kDCt_Battery, (unsigned char)lroundf(o.c), N2kUInt8NA, N2kDoubleNA);
        go(m2);
      }
    } else if (o.what == 2 && !isnan(o.a)) {
      SetN2kPGN130312(m, sid, o.inst, (tN2kTempSource)o.type, CToKelvin(o.a));
      go(m);
      tN2kMsg m2;
      SetN2kPGN130316(m2, sid, o.inst, (tN2kTempSource)o.type, CToKelvin(o.a));
      go(m2);
    } else if (o.what == 3 && !isnan(o.a)) {
      SetN2kPGN130313(m, sid, o.inst, (tN2kHumiditySource)o.type, o.a);
      go(m);
    }
  }
}

void n2k_task(void *) {
  CanFrame f;
  while (s_run) {
    // als Geraet am Bus oefter durchlaufen (Address Claim, Anfragen beantworten, Senden)
    bool got = xQueuePeek(s_q, &f, pdMS_TO_TICKS(s_node ? 50 : 250)) == pdTRUE;
    if (got || s_node) s_n2k->ParseMessages();
    if (s_node) {
      send_out();
      if (s_n2k->ReadResetAddressChanged()) {   // andere Adresse bekommen: fuer den naechsten Start merken
        s_sa = s_n2k->GetN2kSource();
        Preferences p;
        if (p.begin("n2k", false)) {
          p.putUChar("sa", s_sa);
          p.end();
        }
      }
    }
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

std::vector<SatPoint> n2k_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_cfg.on) return r;
  uint32_t now = millis();
  for (auto &x : s_vals) {
    bool ok = x.ms && now - x.ms < LOST_MS;
    SatPoint p;
    p.kind = x.kind;
    p.idx = x.idx;
    p.id = sat_point_id(x.kind, x.idx);
    p.name = x.name;
    p.cls = x.cls;
    p.unit = x.unit;
    p.value = x.v;
    p.ok = ok && !isnan(x.v);
    p.on = x.kind == SP_INPUT && x.v > 0.5f;
    p.age_s = x.ms ? (int32_t)((now - x.ms) / 1000) : -1;
    if (!ok) p.status = tr(TXT_SAT_OFFLINE);
    r.push_back(p);
  }
  return r;
}
uint32_t n2k_version() { return s_ver; }
const PtExt N2K_EXT = {N2K_SAT_ID, "NMEA 2000 (CAN)", n2k_points, n2k_version, nullptr, nullptr};

// Sendeliste im NVS: je Zeile "Art Typ Instanz Schluessel" (Schluessel zuletzt, darf Leerzeichen enthalten)
std::vector<N2kOut> out_parse(const char *s) {
  std::vector<N2kOut> r;
  std::string t = s ? s : "";
  size_t pos = 0;
  while (pos < t.size() && r.size() < N2K_OUT_MAX) {
    size_t e = t.find('\n', pos);
    std::string ln = t.substr(pos, e == std::string::npos ? std::string::npos : e - pos);
    pos = e == std::string::npos ? t.size() : e + 1;
    int w, ty, in, n = 0;
    if (sscanf(ln.c_str(), "%d %d %d %n", &w, &ty, &in, &n) < 3 || n <= 0) continue;
    N2kOut o;
    o.what = (uint8_t)w;
    o.type = (uint8_t)ty;
    o.inst = (uint8_t)in;
    o.key = ln.substr(n);
    if (!o.key.empty() && o.what <= 3) r.push_back(o);
  }
  return r;
}
std::string out_text(const std::vector<N2kOut> &v) {
  std::string r;
  char b[24];
  for (auto &o : v) {
    snprintf(b, sizeof(b), "%u %u %u ", o.what, o.type, o.inst);
    r += b + o.key + "\n";
  }
  return r;
}

void apply() {
  if (s_cfg.on && !s_run) {
    if (!s_q) s_q = xQueueCreate(64, sizeof(CanFrame));
    if (!s_q) return;
    if (!s_n2k) {
      s_n2k = new tN2kSoc();
      s_node = s_cfg.tx;
      if (s_node) {   // als Geraet anmelden (Address Claim); Kennung aus der MAC-Adresse
        static char serial[16];
        uint32_t uid = (uint32_t)(ESP.getEfuseMac() >> 24) & 0x1FFFFF;
        snprintf(serial, sizeof(serial), "%06lX", (unsigned long)uid);
        s_n2k->SetN2kCANSendFrameBufSize(48);
        s_n2k->SetProductInformation(serial, 2350, "Simple Open Camper Panel", FW_VERSION, "CrowPanel P4");
        s_n2k->SetDeviceInformation(uid, 130, 120, 2046);   // Anzeige (Display); 2046 = Hersteller nicht eingetragen
        s_n2k->SetMode(tNMEA2000::N2km_ListenAndNode, s_sa);
        s_n2k->ExtendTransmitMessages(TX_PGNS);
      } else {
        s_n2k->SetMode(tNMEA2000::N2km_ListenOnly);
      }
      s_n2k->EnableForward(false);
      s_n2k->SetMsgHandler(on_msg);
      s_n2k->Open();
    }
    if (s_task) return;   // alter Task beendet sich noch nicht (sollte nicht vorkommen)
    xQueueReset(s_q);
    s_run = true;
    TaskHandle_t th = nullptr;
    if (xTaskCreate(n2k_task, "n2k", 4096, nullptr, 3, &th) != pdPASS) {
      s_run = false;
      return;
    }
    s_task = th;
    if (!s_sub) s_sub = can_subscribe(0, 0, on_frame, "NMEA 2000");
  } else if (!s_cfg.on && s_run) {
    if (s_sub) {
      can_unsubscribe(s_sub);
      s_sub = 0;
    }
    s_run = false;   // Task beendet sich innerhalb von 250 ms selbst – abwarten, damit nie zwei laufen
    for (int i = 0; i < 60 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
    Lock l;
    s_vals.clear();
    s_vals.shrink_to_fit();
    s_seen.clear();
    s_seen.shrink_to_fit();
    s_lat = s_lon = NAN;
    s_pos_ms = s_time_ms = 0;
    s_ver++;
  }
}

// ---- Navigation und Ankeralarm ----
float val_of(SatPointKind k, uint8_t idx, uint32_t now) {   // frischer Wert (NAV_MS) oder NAN; s_mtx gesperrt
  for (auto &x : s_vals)
    if (x.kind == k && x.idx == idx) return x.ms && now - x.ms < NAV_MS ? x.v : NAN;
  return NAN;
}
bool pos_ok(uint32_t now) { return s_pos_ms && now - s_pos_ms < NAV_MS && !isnan(s_lat); }

// Abstand (m) und Peilung (Grad) von Punkt 1 zu Punkt 2 – flache Naeherung, genau genug fuer einige Kilometer
void dist_brg(double la1, double lo1, double la2, double lo2, float &d, float &b) {
  const double R = 6371000.0, rad = M_PI / 180.0;
  double dx = (lo2 - lo1) * rad * cos((la1 + la2) / 2 * rad) * R, dy = (la2 - la1) * rad * R;
  d = (float)sqrt(dx * dx + dy * dy);
  double br = atan2(dx, dy) / rad;
  b = (float)(br < 0 ? br + 360 : br);
}

void anc_save() {
  Preferences p;
  if (!p.begin("n2k", false)) return;
  p.putBool("anc", s_anc.on);
  p.putDouble("alat", s_anc.lat);
  p.putDouble("alon", s_anc.lon);
  p.putInt("arad", s_cfg.anc_r);
  p.end();
}

void push(const char *title, const std::string &text, int prio) {
#if WITH_NOTIFY
  std::string err;
  notify_send(title, text, prio, &err);
#else
  (void)title; (void)text; (void)prio;
#endif
}

void alarm_raise(uint8_t kind) {   // s_mtx gesperrt
  if (s_alarm == kind) return;
  s_alarm = kind;
  s_quiet = false;
  s_tone_ms = 0;
  s_ver++;
  char b[96];
  if (kind == 1) snprintf(b, sizeof(b), tr("Boot %.0f m vom Anker (Radius %d m)"), s_anc_dist, s_cfg.anc_r);
  else snprintf(b, sizeof(b), "%s", tr("Keine GPS-Position mehr vom NMEA 2000"));
  app_toast("%s: %s", tr("Ankeralarm"), b);
  push(tr("Ankeralarm"), b, 5);
}
void alarm_end(bool note) {   // s_mtx gesperrt
  if (!s_alarm) return;
  s_alarm = 0;
  s_quiet = false;
  s_ver++;
  if (note) {
    app_toast("%s", tr("Ankeralarm vorbei – Boot wieder im Ankerkreis"));
    push(tr("Ankeralarm vorbei"), tr("Boot wieder im Ankerkreis"), 3);
  }
}

void anchor_tick() {
  bool tone = false;
  {
    Lock l;
    uint32_t now = millis();
    if (!s_cfg.on || !s_anc.on) {
      s_anc_dist = s_anc_brg = NAN;
      s_out_since = s_in_since = s_lost_since = 0;
      alarm_end(false);
    } else if (!pos_ok(now)) {
      s_anc_dist = s_anc_brg = NAN;
      s_out_since = s_in_since = 0;
      if (!s_lost_since) s_lost_since = now;
      if (now - s_lost_since >= ANC_LOST_MS && s_alarm != 1) alarm_raise(2);
    } else {
      s_lost_since = 0;
      float d, b, back;
      dist_brg(s_anc.lat, s_anc.lon, s_lat, s_lon, d, b);   // Anker -> Boot
      back = b >= 180 ? b - 180 : b + 180;                  // Boot -> Anker
      if (isnan(s_anc_dist) || fabsf(d - s_anc_dist) >= 0.5f) s_ver++;
      s_anc_dist = d;
      s_anc_brg = back;
      if (d > s_cfg.anc_r) {
        s_in_since = 0;
        if (!s_out_since) s_out_since = now;
        if (now - s_out_since >= ANC_OUT_MS) alarm_raise(1);
      } else {
        s_out_since = 0;
        if (s_alarm == 2) alarm_end(false);   // Position wieder da, im Kreis
        else if (s_alarm == 1) {
          if (!s_in_since) s_in_since = now;
          if (now - s_in_since >= ANC_IN_MS) alarm_end(true);
        }
      }
    }
    if (s_alarm && !s_quiet && (!s_tone_ms || now - s_tone_ms >= 4000)) {
      s_tone_ms = now;
      tone = true;
    }
  }
  if (tone) audio_tone(AUDIO_TONE_ALARM);
  if (s_cfg.on) {   // Punkte fuer Regeln und Home Assistant
    put(SP_INPUT, IDX_ANC_ALARM, SC_ONOFF, "", s_alarm ? 1 : 0, tr("Ankeralarm"));
    if (!isnan(s_anc_dist)) put(SP_ANALOG, IDX_ANC_DIST, SC_NONE, "m", s_anc_dist, tr("Abstand zum Anker"));
  }
}

// Wert einer Kachel als Zahl mit Einheit ("13,2 V", "−3,5 °C"); false = nicht erreichbar oder keine Zahl
bool tile_num(const std::string &key, float &v, std::string &unit, int &fill) {
  TileModel m;
  if (!ui_tile_model(key, m) || m.dim) return false;
  fill = m.fill;
  std::string t = m.value;
  size_t p;
  while ((p = t.find("\xE2\x88\x92")) != std::string::npos) t.replace(p, 3, "-");   // Minuszeichen
  for (auto &c : t)
    if (c == ',') c = '.';
  char *e;
  double x = strtod(t.c_str(), &e);
  if (e == t.c_str()) return fill >= 0 ? (v = (float)fill, unit = "%", true) : false;
  v = (float)x;
  unit = e;
  while (!unit.empty() && (unit[0] == ' ' || (uint8_t)unit[0] >= 0x80)) {   // Leerzeichen und schmale Leerzeichen
    if (unit.compare(0, 2, "\xC2\xB0") == 0) break;                         // ° bleibt
    unit.erase(0, 1);
  }
  return true;
}

// Hauptschleife: Werte der Panel-Geraete fuer das Senden einsammeln (ui_tile_model gehoert in diesen Task)
void collect() {
  std::vector<N2kOut> outs;
  {
    Lock l;
    if (!s_node || !s_cfg.tx || !s_cfg.on) return;
    outs = s_cfg.out;
  }
  std::vector<OutVal> r;
  const std::string own = std::string("satio:") + N2K_SAT_ID + "/";
  for (auto &o : outs) {
    if (o.key.empty() || o.key.rfind(own, 0) == 0) continue;   // nie Werte vom NMEA 2000 zuruecksenden
    OutVal x;
    x.what = o.what;
    x.type = o.type;
    x.inst = o.inst;
    float v;
    std::string u;
    int fill = -1;
    if (o.what == 1) {   // Batterie: Bluetooth-/GX-Geraet mit Einzelwerten, sonst der angezeigte Wert nach Einheit
      VictronInfo vi;
      if (ui_vic_get(o.key, vi) && vi.has && (vi.age_s < 0 || vi.age_s < 120)) {
        if (!isnan(vi.bat_v) && vi.bat_v > 0.5f) x.a = vi.bat_v;
        if (!isnan(vi.bat_i)) x.b = vi.bat_i;
        if ((vi.kind == VIC_SHUNT || vi.bms) && !isnan(vi.soc) && vi.soc >= 0 && vi.soc <= 100) x.c = vi.soc;
      } else if (tile_num(o.key, v, u, fill)) {
        if (u == "V") x.a = v;
        else if (u == "A") x.b = v;
        else if (u == "%") x.c = v;
      }
      if (isnan(x.a) && isnan(x.c)) continue;
    } else {
      if (!tile_num(o.key, v, u, fill)) continue;
      x.a = o.what == 0 && fill >= 0 ? (float)fill : v;
      if (o.what == 0 || o.what == 3) x.a = x.a < 0 ? 0 : (x.a > 100 ? 100 : x.a);
    }
    r.push_back(x);
  }
  Lock l;
  s_outv = r;
  s_out_new = true;
}

}   // namespace

void n2k_loop() {
  static uint32_t last = 0, last_tx = 0;
  uint32_t now = millis();
  if (now - last < 1000) return;
  last = now;
  anchor_tick();
  if (now - last_tx >= 2500) {   // Tanks/Batterien: alle 2,5 s (wie ueblich bei 127505/127508)
    last_tx = now;
    collect();
  }
  bool net;
  {
    Lock l;
    net = s_cfg.on && (s_cfg.n0183 || s_cfg.sk);
  }
  if (net) n2k_net_tick(n2k_nav());
}

N2kTxState n2k_tx_state() {
  N2kTxState t;
  Lock l;
  t.node = s_node && s_n2k;
  t.restart = s_n2k && s_cfg.tx != s_node;
  t.sa = s_n2k && s_node ? s_n2k->GetN2kSource() : s_sa;
  t.sent = s_sent;
  t.failed = s_failed;
  return t;
}
std::vector<SatPoint> n2k_point_list() { return n2k_points(); }

N2kNav n2k_nav() {
  N2kNav n;
  Lock l;
  uint32_t now = millis();
  n.anc = s_anc.on;
  n.anc_lat = s_anc.lat;
  n.anc_lon = s_anc.lon;
  n.anc_r = s_cfg.anc_r;
  n.anc_dist = s_anc_dist;
  n.anc_brg = s_anc_brg;
  n.anc_alarm = s_alarm;
  n.anc_quiet = s_quiet;
  if (!s_cfg.on) return n;
  n.depth = val_of(SP_ANALOG, 120, now);
  n.stw = val_of(SP_ANALOG, 121, now);
  n.sog = val_of(SP_ANALOG, 122, now);
  n.cog = val_of(SP_ANALOG, 123, now);
  n.hdg = val_of(SP_ANALOG, 124, now);
  n.rudder = val_of(SP_ANALOG, 127, now);
  n.aws = val_of(SP_ANALOG, 130, now);
  n.awa = val_of(SP_ANALOG, 131, now);
  n.tws = val_of(SP_ANALOG, 132, now);
  n.twa = val_of(SP_ANALOG, 133, now);
  n.twd = val_of(SP_ANALOG, 134, now);
  n.wtemp = val_of(SP_TEMP, 1, now);     // Wassertemperatur, Instanz 0
  n.baro = val_of(SP_ANALOG, 150, now);  // Luftdruck, Instanz 0
  // wahrer Wind: fehlt der Winkel zum Bug, aus Richtung und Steuerkurs; fehlt die Richtung, aus Winkel und Steuerkurs
  if (isnan(n.twa) && !isnan(n.twd) && !isnan(n.hdg)) {
    float a = fmodf(n.twd - n.hdg + 540.0f, 360.0f) - 180.0f;
    n.twa = a;
  }
  if (isnan(n.twd) && !isnan(n.twa) && !isnan(n.hdg)) n.twd = fmodf(n.hdg + n.twa + 720.0f, 360.0f);
  if (pos_ok(now)) {
    n.lat = s_lat;
    n.lon = s_lon;
  }
  if (s_time_ms && now - s_time_ms < 60000 && !isnan(s_secs)) {   // fortgeschrieben seit der letzten Meldung
    double s = s_secs + (now - s_time_ms) / 1000.0;
    n.days = s_days;
    while (s >= 86400) { s -= 86400; n.days++; }
    n.secs = s;
  }
  return n;
}

bool n2k_anchor_set(std::string *err) {
  {
    Lock l;
    if (!s_cfg.on || !pos_ok(millis())) {
      if (err) *err = tr("Keine GPS-Position vom NMEA 2000 – Anker kann nicht gesetzt werden.");
      return false;
    }
    s_anc.on = true;
    s_anc.lat = s_lat;
    s_anc.lon = s_lon;
    s_anc_dist = 0;
    s_anc_brg = NAN;
    s_out_since = s_in_since = s_lost_since = 0;
    alarm_end(false);
    s_ver++;
  }
  anc_save();
  return true;
}
void n2k_anchor_clear() {
  {
    Lock l;
    s_anc.on = false;
    s_anc_dist = s_anc_brg = NAN;
    alarm_end(false);
    s_ver++;
  }
  anc_save();
}
void n2k_anchor_quiet() {
  Lock l;
  if (s_alarm) s_quiet = true;
  s_ver++;
}
void n2k_anchor_radius(int m) {
  {
    Lock l;
    s_cfg.anc_r = m < 10 ? 10 : (m > 500 ? 500 : m);
    s_ver++;
  }
  anc_save();
}

void n2k_begin() {
  Preferences p;
  if (p.begin("n2k", true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.anc_r = p.getInt("arad", 30);
    s_anc.on = p.getBool("anc", false);
    s_anc.lat = p.getDouble("alat", NAN);
    s_anc.lon = p.getDouble("alon", NAN);
    if (isnan(s_anc.lat) || isnan(s_anc.lon)) s_anc.on = false;
    s_cfg.tx = p.getBool("tx", false);
    s_cfg.n0183 = p.getBool("n0183", false);
    s_cfg.sk = p.getBool("sk", false);
    s_sa = p.getUChar("sa", 34);
    s_cfg.out = out_parse(p.getString("out", "").c_str());
    p.end();
  }
  pt_ext_add(&N2K_EXT);
  apply();
  n2k_net_apply(s_cfg);
}
N2kCfg n2k_cfg() { Lock l; return s_cfg; }
void n2k_set_cfg(const N2kCfg &c) {
  {
    Lock l;
    s_cfg = c;
    if (s_cfg.anc_r < 10) s_cfg.anc_r = 10;
    if (s_cfg.anc_r > 500) s_cfg.anc_r = 500;
    s_ver++;
  }
  Preferences p;
  if (p.begin("n2k", false)) {
    p.putBool("on", c.on);
    p.putInt("arad", s_cfg.anc_r);
    p.putBool("tx", s_cfg.tx);
    p.putBool("n0183", s_cfg.n0183);
    p.putBool("sk", s_cfg.sk);
    p.putString("out", out_text(s_cfg.out).c_str());
    p.end();
  }
  apply();
  n2k_net_apply(n2k_cfg());
}
int n2k_count() { Lock l; return (int)s_vals.size(); }
std::vector<N2kSeen> n2k_seen() { Lock l; return s_seen; }

#endif
