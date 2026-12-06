// CARAWATER ISP per Bluetooth – siehe carawater.h und docs/protokolle/carawater_ble.md
//
// GATT: Dienst FF00, Schreiben FF02 (ohne Antwort), Notify FF01. Keine Kopplung, kein PIN; nur eine Verbindung
// gleichzeitig (CARAWATER-App schliessen).
//   Abfrage/Lebenszeichen  55 MM HH WT SUM            (Minute, Stunde, Wochentag Mo=1..So=7; SUM = Summe Byte 0–3)
//   Schalten               AA 39 MODE 00 00 00 MM HH WT 00 … (60 Byte), Byte 59 = Summe Byte 0–58
//   MODE: Bit 0 Pumpe an, Bit 5–6 Druckstufe 1–3 (20 aus/Stufe 1, 21 an/1, 41 an/2, 61 an/3); Bit 4 Motor laeuft
//   Status (Notify, in Stuecken): AA 45 …, 150 Byte, etwa alle 2 s – 2 MODE, 6 Spannung ÷10, 8 Strom ÷10,
//   10–11 Druck LE ÷100 bar, 14 Durchfluss ÷10 l/min, 16–17 Liter heute LE, 18 Temperatur °C.
#include "app_config.h"
#include "carawater.h"
#if WITH_CARAWATER
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <time.h>
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint16_t SVC = 0xFF00, CH_W = 0xFF02, CH_N = 0xFF01;
const uint32_t POLL_MS = 10000, LOST_MS = 15000;

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
bool s_on = false;
std::string s_mac;
uint8_t s_mac_type = 0;
std::string s_status;
std::vector<CarawaterCand> s_cands;

struct St {
  bool has = false;
  uint8_t mode = 0;
  float volt = NAN, amp = NAN, bar = NAN, flow = NAN, temp = NAN;
  int litres = -1;
  uint32_t rx_ms = 0;
} s_st;
std::string s_buf;   // Statusrahmen zusammensetzen

NimBLEClient *s_client = nullptr;
NimBLERemoteCharacteristic *s_w = nullptr;
volatile bool s_lost = false;
bool s_up = false;
uint32_t s_next_try = 0, s_last_poll = 0;
uint8_t s_fails = 0;
int s_want_mode = -1;   // auszufuehrender Schaltbefehl (MODE-Byte), -1 = keiner

void set_status(const std::string &t) {
  Lock l;
  if (s_status != t) {
    s_status = t;
    s_ver++;
  }
}
void save() {
  Preferences p;
  if (!p.begin("carawater", false)) return;
  p.putBool("on", s_on);
  p.putString("mac", s_mac.c_str());
  p.putUChar("type", s_mac_type);
  p.end();
}

class CCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient *, int reason) override {
    s_lost = true;
    log_i("CARAWATER: getrennt (Grund %d)", reason);
  }
};
CCB s_ccb;

void parse(const std::string &f) {
  const uint8_t *d = (const uint8_t *)f.data();
  St &s = s_st;
  s.mode = d[2];
  s.volt = d[6] / 10.0f;
  s.amp = d[8] / 10.0f;
  s.bar = (d[10] | (d[11] << 8)) / 100.0f;
  s.flow = d[14] / 10.0f;
  s.litres = d[16] | (d[17] << 8);
  s.temp = (float)d[18];
  s.has = true;
  s.rx_ms = millis();
  s_ver++;
}

void on_notify(NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) {
  Lock l;
  if (n >= 2 && d[0] == 0xAA && d[1] == 0x45) s_buf.clear();
  else if (s_buf.empty()) return;   // Quittung "55" oder Bruchstueck ohne Anfang
  if (s_buf.size() + n > 200) {
    s_buf.clear();
    return;
  }
  s_buf.append((const char *)d, n);
  if (s_buf.size() >= 19 && (s_buf.size() >= 150 || n < 20)) {   // genug fuer alle ausgewerteten Werte
    parse(s_buf);
    s_buf.clear();
  }
}

void drop(uint32_t retry_ms) {
  NimBLEClient *c;
  {
    Lock l;
    c = s_client;
    s_client = nullptr;
    s_w = nullptr;
    if (s_up) s_ver++;
    s_up = false;
    s_next_try = millis() + retry_ms;
  }
  if (c) {
    if (c->isConnected()) c->disconnect();
    NimBLEDevice::deleteClient(c);
  }
}

void now_mhw(uint8_t &mm, uint8_t &hh, uint8_t &wt) {
  time_t t = time(nullptr);
  struct tm tm;
  localtime_r(&t, &tm);
  bool ok = tm.tm_year > 120;
  mm = ok ? tm.tm_min : 0;
  hh = ok ? tm.tm_hour : 0;
  wt = ok ? (tm.tm_wday == 0 ? 7 : tm.tm_wday) : 1;
}

bool write(const uint8_t *f, size_t n) {
  NimBLERemoteCharacteristic *w;
  {
    Lock l;
    w = s_w;
  }
  if (!w) return false;
  for (size_t o = 0; o < n; o += 20) {
    size_t k = n - o < 20 ? n - o : 20;
    if (!w->writeValue(f + o, k, false)) return false;
    delay(20);
  }
  return true;
}

bool send_poll() {
  uint8_t f[5] = {0x55, 0, 0, 0, 0};
  now_mhw(f[1], f[2], f[3]);
  f[4] = (uint8_t)(f[0] + f[1] + f[2] + f[3]);
  return write(f, 5);
}

bool send_mode(uint8_t mode) {
  uint8_t f[60] = {0};
  f[0] = 0xAA;
  f[1] = 0x39;
  f[2] = mode;
  now_mhw(f[6], f[7], f[8]);
  uint8_t s = 0;
  for (int i = 0; i < 59; i++) s += f[i];
  f[59] = s;
  return write(f, 60);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
std::vector<SatPoint> cw_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_on || s_mac.empty()) return r;
  const St &s = s_st;
  bool ok = s_up && s.has && millis() - s.rx_ms < LOST_MS;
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
    p.age_s = s.rx_ms ? (int32_t)((millis() - s.rx_ms) / 1000) : -1;
    if (!ok) p.status = tr(TXT_SAT_OFFLINE);
    r.push_back(p);
  };
  uint8_t lvl = (s.mode >> 5) & 3;
  bool on = s.mode & 0x01;
  add(SP_SWITCH, 1, tr("Wasserpumpe"), SC_BINARY, "", on ? 1 : 0, on);
  for (uint8_t k = 1; k <= 3; k++) {
    char n[32];
    snprintf(n, sizeof(n), tr("Druckstufe %u"), (unsigned)k);
    add(SP_SWITCH, 1 + k, n, SC_BINARY, "", lvl == k ? 1 : 0, lvl == k);
  }
  add(SP_ANALOG, 1, tr("Wasserdruck"), SC_PRESSURE, "bar", s.bar, false);
  add(SP_ANALOG, 2, tr("Durchfluss"), SC_FLOW, "l/min", s.flow, false);
  add(SP_ANALOG, 3, tr("Wasser heute"), SC_VOLUME, "L", s.litres >= 0 ? (float)s.litres : NAN, false);
  add(SP_ANALOG, 4, tr("Pumpe Spannung"), SC_VOLTAGE, "V", s.volt, false);
  add(SP_ANALOG, 5, tr("Pumpe Strom"), SC_CURRENT, "A", s.amp, false);
  add(SP_TEMP, 1, tr("Pumpe Temperatur"), SC_TEMP, "°C", s.temp, false);
  bool run = s.mode & 0x10;
  add(SP_INPUT, 1, tr("Pumpe läuft"), SC_ONOFF, "", run ? 1 : 0, run);
  return r;
}
uint32_t cw_version() { return s_ver; }
bool cw_switch(uint8_t idx, bool on, std::string *err) {
  Lock l;
  if (!s_up || !s_st.has) {
    if (err) *err = tr("CARAWATER ist gerade nicht verbunden.");
    return false;
  }
  uint8_t cur = s_st.mode;
  uint8_t lvl = cur & 0x60 ? cur & 0x60 : 0x20;
  if (idx == 1) s_want_mode = lvl | (on ? 0x01 : 0x00);
  else if (idx >= 2 && idx <= 4) {
    if (!on) return true;   // Stufe abwaehlen geht nicht – eine andere waehlen
    s_want_mode = ((idx - 1) << 5) | (cur & 0x01);
  } else {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  s_ver++;
  return true;
}
const PtExt CW_EXT = {CARAWATER_SAT_ID, "CARAWATER (Bluetooth)", cw_points, cw_version, cw_switch};

bool is_isp(const NimBLEAdvertisedDevice *dev) { return dev->haveName() && dev->getName().rfind("ISP_", 0) == 0; }

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void carawater_begin() {
  Preferences p;
  if (p.begin("carawater", true)) {
    s_on = p.getBool("on", false);
    s_mac = p.getString("mac", "").c_str();
    s_mac_type = p.getUChar("type", 0);
    p.end();
  }
  pt_ext_add(&CW_EXT);
  if (s_on) log_i("CARAWATER: ein, %s", s_mac.empty() ? "keine Pumpe gewaehlt" : s_mac.c_str());
}
bool carawater_on() { Lock l; return s_on; }
std::string carawater_mac() { Lock l; return s_mac; }
std::string carawater_status() {
  Lock l;
  if (!s_on) return "";
  if (s_mac.empty()) return tr("Suche Pumpe (Name „ISP_…“) – CARAWATER-App schließen, dann unten wählen");
  if (s_up && s_st.has) return tr("Verbunden");
  return s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
}
std::vector<CarawaterCand> carawater_candidates() { Lock l; return s_cands; }
void carawater_set_on(bool on) {
  {
    Lock l;
    if (s_on == on) return;
    s_on = on;
    s_cands.clear();
    s_ver++;
  }
  save();
}
void carawater_pick(const std::string &mac, uint8_t type) {
  {
    Lock l;
    s_mac = mac;
    for (auto &c : s_mac) c = (char)tolower((unsigned char)c);
    s_mac_type = type;
    s_fails = 0;
    s_next_try = 0;
    s_st = St();
    s_ver++;
  }
  save();
}
void carawater_forget() {
  drop(0);
  {
    Lock l;
    s_mac.clear();
    s_st = St();
    s_want_mode = -1;
    s_cands.clear();
    s_ver++;
  }
  save();
}

bool carawater_ble_needed() { Lock l; return s_on || s_client; }

bool carawater_on_adv(const NimBLEAdvertisedDevice *dev) {
  if (!is_isp(dev)) return false;
  std::string mac = dev->getAddress().toString();
  for (auto &c : mac) c = (char)tolower((unsigned char)c);
  Lock l;
  if (!s_on) return false;
  if (mac == s_mac) s_mac_type = dev->getAddress().getType();
  if (s_mac.empty()) {
    for (auto &c : s_cands)
      if (c.mac == mac) {
        c.rssi = dev->getRSSI();
        return true;
      }
    if (s_cands.size() < 8) {
      CarawaterCand c;
      c.mac = mac;
      c.name = dev->getName();
      c.type = dev->getAddress().getType();
      c.rssi = dev->getRSSI();
      s_cands.push_back(c);
      s_ver++;
    }
  }
  return true;
}

void carawater_scan_wanted(bool &, bool &active) {
  Lock l;
  if (s_on && s_mac.empty()) active = true;   // Name kommt in der Scan-Antwort
}

bool carawater_want_connect() {
  Lock l;
  return s_on && !s_mac.empty() && !s_client && (int32_t)(millis() - s_next_try) >= 0;
}

void carawater_connect_now() {
  std::string mac;
  uint8_t type;
  {
    Lock l;
    mac = s_mac;
    type = s_mac_type;
    s_lost = false;
  }
  set_status(tr("Verbinde …"));
  NimBLEClient *c = NimBLEDevice::createClient();
  c->setClientCallbacks(&s_ccb, false);
  c->setConnectTimeout(8000);
  {
    Lock l;
    s_client = c;
  }
  const char *why = nullptr;
  NimBLERemoteCharacteristic *w = nullptr, *nt = nullptr;
  if (!c->connect(NimBLEAddress(mac, type), true)) why = "nicht erreichbar – in Reichweite? CARAWATER-App geschlossen?";
  else {
    NimBLERemoteService *svc = c->getService(NimBLEUUID(SVC));
    w = svc ? svc->getCharacteristic(NimBLEUUID(CH_W)) : nullptr;
    nt = svc ? svc->getCharacteristic(NimBLEUUID(CH_N)) : nullptr;
    if (!w || !nt) why = "Dienst FF00 fehlt – keine CARAWATER-Pumpe?";
    else if (!nt->subscribe(true, on_notify, true)) why = "Meldungen nicht abonnierbar";
  }
  if (why) {
    uint8_t f;
    {
      Lock l;
      f = s_fails < 8 ? ++s_fails : s_fails;
    }
    log_i("CARAWATER %s: %s", mac.c_str(), why);
    drop(f * 15000UL);
    set_status(tr(why));
    return;
  }
  {
    Lock l;
    s_w = w;
    s_up = true;
    s_fails = 0;
    s_buf.clear();
    s_last_poll = millis() - POLL_MS + 1500;   // erste Abfrage nach 1,5 s
    s_status.clear();
    s_ver++;
  }
  log_i("CARAWATER %s verbunden", mac.c_str());
}

void carawater_ble_loop() {
  bool lost, stop;
  {
    Lock l;
    if (!s_client) return;
    lost = s_lost;
    stop = !s_on || s_mac.empty();
  }
  if (lost || stop) {
    drop(stop ? 0 : 3000);
    if (lost && !stop) set_status(tr("Verbindung getrennt"));
    return;
  }
  int mode = -1;
  bool poll = false;
  {
    Lock l;
    if (!s_up) return;
    if (s_want_mode >= 0) {
      mode = s_want_mode;
      s_want_mode = -1;
    } else if (millis() - s_last_poll >= POLL_MS) {
      poll = true;
      s_last_poll = millis();
    }
  }
  bool ok = true;
  if (mode >= 0) {
    ok = send_mode((uint8_t)mode);
    if (ok) log_i("CARAWATER: Modus %02X", mode);
  } else if (poll) {
    ok = send_poll();
  }
  if (!ok) {
    drop(3000);
    set_status(tr("Befehl wurde nicht angenommen"));
  }
}
#endif
