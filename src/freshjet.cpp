// Dometic FreshJet per Bluetooth – siehe freshjet.h und docs/protokolle/dometic_ddm.md
//
// GATT: Dienst 537a0400-0995-481f-926c-1604e23fd515, Schreiben …0401 (mit Antwort), Notify …0402.
// Rahmen "DDM2": [Aktion][Thema 4 Byte][Wert]. Thema = [Parameter, 00, 02, 01].
//   Abonnieren 12 pp 00 02 01        Setzen 11 pp 00 02 01 v0 v1 v2 v3 (uint32 LE)
//   Meldung    10 pp 00 02 01 v0 v1 v2 v3 – kommt nach dem Abonnieren und bei jeder Aenderung (auch am Geraet)
// Parameter: 01 an/aus, 02 Luefter (0 niedrig, 1 mittel, 2 hoch, 3 Turbo, 5 Auto), 03 Modus (0 Kuehlen, 1 Heizen,
// 2 Lueften, 3 Auto, 4 Entfeuchten), 04 Soll (m°C), 05 Innenlicht, 06 Luefter %, 0A Innentemperatur (m°C, int32),
// 0E Aussenlicht, 1B Schlafmodus. Das Geraet verlangt eine verschluesselte Verbindung (Kopplung "Just Works",
// nur im Kopplungsmodus: am Bedienteil + und − 3 s halten, Anzeige "BL").
#include "freshjet.h"
#if WITH_FRESHJET
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <deque>
#include "psram_alloc.h"
#include <mutex>
#include <stdarg.h>
#include "heat_ext.h"
#include "truma_heat.h"
#include "i18n/i18n.h"

namespace {

const char *SVC = "537a0400-0995-481f-926c-1604e23fd515";
const char *CH_W = "537a0401-0995-481f-926c-1604e23fd515";
const char *CH_N = "537a0402-0995-481f-926c-1604e23fd515";
const uint8_t P_POWER = 0x01, P_FAN = 0x02, P_MODE = 0x03, P_TARGET = 0x04, P_FAN_PCT = 0x06, P_TEMP = 0x0A,
              P_SLEEP = 0x1B;
const uint8_t SUBS[] = {P_POWER, P_FAN, P_MODE, P_TARGET, P_FAN_PCT, P_TEMP, P_SLEEP};
const uint32_t RESUB_MS = 30000;   // alle 30 s neu abonnieren (liefert alle Werte, falls eine Meldung verloren ging)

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
std::vector<FreshjetCand> s_cands;

// Zustand des Geraets
struct St {
  bool has = false;
  int power = -1, fan = -1, mode = -1, fan_pct = -1, sleep = -1;
  int32_t target_m = INT32_MIN, temp_m = INT32_MIN;
  uint32_t rx_ms = 0;
} s_st;

// Verbindung
NimBLEClient *s_client = nullptr;
NimBLERemoteCharacteristic *s_w = nullptr;
volatile bool s_lost = false;
bool s_up = false;
uint32_t s_next_try = 0;
uint8_t s_fails = 0;
uint8_t s_sub_idx = 0;
uint32_t s_last_tx = 0, s_last_sub = 0;
struct Cmd { uint8_t p; uint32_t v; };
LazyPsDeque<Cmd> s_cmds;

void logf(const char *fmt, ...) {
  char b[160];
  va_list a;
  va_start(a, fmt);
  vsnprintf(b, sizeof(b), fmt, a);
  va_end(a);
  log_i("FreshJet: %s", b);
}
void set_status(const std::string &t) {
  Lock l;
  if (s_status != t) {
    s_status = t;
    s_ver++;
  }
}
void save() {
  Preferences p;
  if (!p.begin("freshjet", false)) return;
  p.putBool("on", s_on);
  p.putString("mac", s_mac.c_str());
  p.putUChar("type", s_mac_type);
  p.end();
}

class CCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient *, int reason) override {
    s_lost = true;
    logf("getrennt (Grund %d)", reason);
  }
};
CCB s_ccb;

void on_notify(NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) {
  if (n < 9 || d[0] != 0x10) return;
  uint32_t v = (uint32_t)d[5] | ((uint32_t)d[6] << 8) | ((uint32_t)d[7] << 16) | ((uint32_t)d[8] << 24);
  Lock l;
  St &s = s_st;
  switch (d[1]) {
    case P_POWER: s.power = v ? 1 : 0; break;
    case P_FAN: s.fan = (int)v; break;
    case P_MODE: s.mode = (int)v; break;
    case P_TARGET: s.target_m = (int32_t)v; break;
    case P_FAN_PCT: s.fan_pct = (int)v; break;
    case P_TEMP: s.temp_m = (int32_t)v; break;
    case P_SLEEP: s.sleep = v ? 1 : 0; break;
    default: return;
  }
  s.has = true;
  s.rx_ms = millis();
  s_ver++;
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

bool write_frame(uint8_t act, uint8_t p, const uint32_t *v) {
  uint8_t f[9] = {act, p, 0x00, 0x02, 0x01, 0, 0, 0, 0};
  size_t n = 5;
  if (v) {
    for (int i = 0; i < 4; i++) f[5 + i] = (uint8_t)(*v >> (8 * i));
    n = 9;
  }
  NimBLERemoteCharacteristic *w;
  {
    Lock l;
    w = s_w;
  }
  return w && w->writeValue(f, n, true);
}

void queue(uint8_t p, uint32_t v) {
  Lock l;
  if (!s_on || s_mac.empty()) return;
  for (auto &c : s_cmds)   // gleicher Parameter noch nicht gesendet: nur den neuen Wert senden
    if (c.p == p) {
      c.v = v;
      return;
    }
  if (s_cmds.size() < 12) s_cmds.push_back({p, v});
  s_ver++;
}

// ---------------------------------------------------------------- Klima-Kachel
const char *MODES[4] = {"Kühlen", "Heizen", "Lüften", "Auto"};    // Modus-Code = Index; 4 Entfeuchten nur Anzeige
const char *FANS[5] = {"Niedrig", "Mittel", "Hoch", "Turbo", "Auto"};
const uint8_t FAN_CODE[5] = {0, 1, 2, 3, 5};

bool fj_get(TrumaHeatInfo &o) {
  o = TrumaHeatInfo();
  o.key = FRESHJET_KEY;
  o.source = "Dometic FreshJet";
  o.aircon = true;
  o.has_water = false;
  o.energy_style = HES_NONE;
  o.energy_writable = false;
  for (int i = 0; i < 4; i++) o.mode_names[i] = MODES[i];
  o.mode_count = 4;
  for (int i = 0; i < 5; i++) o.fan_names[i] = FANS[i];
  o.fan_count = 5;
  Lock l;
  if (!s_on || s_mac.empty()) return false;
  const St &s = s_st;
  o.connected = s_up;
  o.has = s.has;
  o.heat_on = s.power == 1;
  o.heat_mode = s.mode >= 0 && s.mode < 4 ? (uint8_t)s.mode : s.mode == 4 ? 255 : 0;
  if (s.target_m != INT32_MIN) o.room_target = s.target_m / 1000.0f;
  if (s.temp_m != INT32_MIN) o.room_actual = s.temp_m / 1000.0f;
  for (int i = 0; i < 5; i++)
    if (s.fan == FAN_CODE[i]) o.fan = (uint8_t)i;
  o.running = s.power == 1 && s.fan_pct > 0;
  o.busy = !s_cmds.empty();
  o.age_s = s.rx_ms ? (int32_t)((millis() - s.rx_ms) / 1000) : -1;
  if (s_up && s.has) {
    o.status = "OK";
    if (s.mode == 4 && s.power == 1) o.status = "Entfeuchten (am Gerät gewählt)";
  } else {
    o.status = s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
  }
  return true;
}
void fj_set_heat(bool on, float t, uint8_t mode) {
  if (!on) {
    queue(P_POWER, 0);
    return;
  }
  t = t < 16 ? 16 : t > 31 ? 31 : t;
  queue(P_POWER, 1);
  if (mode < 4) queue(P_MODE, mode);   // 255 (Entfeuchten) unveraendert lassen
  queue(P_TARGET, (uint32_t)lroundf(t) * 1000);
}
void fj_set_fan(uint8_t idx) {
  if (idx < 5) queue(P_FAN, FAN_CODE[idx]);
}
uint32_t fj_version() { return s_ver; }
const HeatExt FJ_EXT = {FRESHJET_KEY, "Dometic", "Bluetooth", fj_get, fj_version, fj_set_heat, nullptr, nullptr,
                        nullptr, fj_set_fan};

bool is_freshjet(const NimBLEAdvertisedDevice *dev) {
  if (dev->haveName() && dev->getName().rfind("SHE_", 0) == 0) return true;
  if (dev->haveManufacturerData()) {
    std::string md = dev->getManufacturerData();
    if (md.size() >= 2 && ((uint8_t)md[0] | ((uint8_t)md[1] << 8)) == 0x0845) return true;   // Dometic (DDM2)
  }
  return dev->haveServiceUUID() && dev->isAdvertisingService(NimBLEUUID(SVC));
}

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void freshjet_begin() {
  Preferences p;
  if (p.begin("freshjet", true)) {
    s_on = p.getBool("on", false);
    s_mac = p.getString("mac", "").c_str();
    s_mac_type = p.getUChar("type", 0);
    p.end();
  }
  heat_ext_add(&FJ_EXT);
  if (s_on) log_i("FreshJet: ein, %s", s_mac.empty() ? "kein Geraet gewaehlt" : s_mac.c_str());
}
bool freshjet_on() { Lock l; return s_on; }
std::string freshjet_mac() { Lock l; return s_mac; }
std::string freshjet_status() {
  Lock l;
  if (!s_on) return "";
  if (s_mac.empty()) return tr("Suche FreshJet … am Bedienteil + und − 3 s halten (Anzeige „BL“), dann unten wählen");
  if (s_up && s_st.has) return tr("Verbunden");
  return s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
}
std::vector<FreshjetCand> freshjet_candidates() { Lock l; return s_cands; }
void freshjet_set_on(bool on) {
  {
    Lock l;
    if (s_on == on) return;
    s_on = on;
    s_cands.clear();
    s_ver++;
  }
  save();
}
void freshjet_pick(const std::string &mac, uint8_t type) {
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
void freshjet_forget() {
  drop(0);
  {
    Lock l;
    extern bool truma_ble_ready();   // NimBLE nur anfassen, wenn Bluetooth laeuft ("Bluetooth am Panel aus")
    if (!s_mac.empty() && truma_ble_ready()) NimBLEDevice::deleteBond(NimBLEAddress(s_mac, s_mac_type));
    s_mac.clear();
    s_st = St();
    s_cmds.clear();
    s_cands.clear();
    s_ver++;
  }
  save();
}

bool freshjet_ble_needed() { Lock l; return s_on || s_client; }

bool freshjet_on_adv(const NimBLEAdvertisedDevice *dev) {
  if (!is_freshjet(dev)) return false;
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
      FreshjetCand c;
      c.mac = mac;
      c.name = dev->haveName() ? dev->getName() : "";
      c.type = dev->getAddress().getType();
      c.rssi = dev->getRSSI();
      s_cands.push_back(c);
      s_ver++;
    }
  }
  return true;
}

void freshjet_scan_wanted(bool &, bool &active) {
  Lock l;
  if (s_on && s_mac.empty()) active = true;   // Geraet suchen (Name kommt in der Scan-Antwort)
}

bool freshjet_want_connect() {
  Lock l;
  return s_on && !s_mac.empty() && !s_client && (int32_t)(millis() - s_next_try) >= 0;
}

void freshjet_connect_now() {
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
  bool ok = c->connect(NimBLEAddress(mac, type), true);
  NimBLERemoteCharacteristic *w = nullptr, *nt = nullptr;
  const char *why = nullptr;
  if (!ok) why = "nicht erreichbar – in Reichweite? Dometic-App getrennt?";
  else if (!c->getConnInfo().isEncrypted() && !c->secureConnection())
    why = "Kopplung abgelehnt – am Bedienteil + und − 3 s halten (Anzeige „BL“)";
  else {
    NimBLERemoteService *svc = c->getService(NimBLEUUID(SVC));
    w = svc ? svc->getCharacteristic(NimBLEUUID(CH_W)) : nullptr;
    nt = svc ? svc->getCharacteristic(NimBLEUUID(CH_N)) : nullptr;
    if (!w || !nt) why = "Dienst fehlt – kein FreshJet?";
    else if (!nt->subscribe(true, on_notify, true)) why = "Meldungen nicht abonnierbar";
  }
  if (why) {
    uint8_t f;
    {
      Lock l;
      f = s_fails < 8 ? ++s_fails : s_fails;
    }
    logf("%s: %s", mac.c_str(), why);
    drop(f * 15000UL);
    set_status(tr(why));
    return;
  }
  Lock l;
  s_w = w;
  s_up = true;
  s_fails = 0;
  s_sub_idx = 0;
  s_last_sub = millis();
  s_status.clear();
  s_ver++;
  logf("%s verbunden", mac.c_str());
}

void freshjet_ble_loop() {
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
  uint32_t now = millis();
  uint8_t sub = 0;
  bool have_cmd = false;
  Cmd cmd{};
  {
    Lock l;
    if (!s_up || now - s_last_tx < 200) return;
    if (s_sub_idx >= sizeof(SUBS) && now - s_last_sub > RESUB_MS) s_sub_idx = 0;   // regelmaessig alles neu holen
    if (s_sub_idx < sizeof(SUBS)) {
      sub = SUBS[s_sub_idx++];
      if (s_sub_idx >= sizeof(SUBS)) s_last_sub = now;
    } else if (!s_cmds.empty()) {
      cmd = s_cmds.front();
      s_cmds.pop_front();
      have_cmd = true;
    }
    s_last_tx = now;
  }
  bool ok = true;
  if (sub) ok = write_frame(0x12, sub, nullptr);
  else if (have_cmd) {
    ok = write_frame(0x11, cmd.p, &cmd.v);
    if (ok) logf("setze %02X = %u", cmd.p, (unsigned)cmd.v);
  }
  if (!ok) {
    logf("Schreiben fehlgeschlagen");
    drop(3000);
    set_status(tr("Befehl wurde nicht bestätigt"));
  } else {
    Lock l;
    s_ver++;
  }
}
#endif
