// Garnet SeeLevel per Bluetooth-Werbung – siehe seelevel.h und docs/protokolle/seelevel_ble.md
//
// Herstellerdaten (nach der 2-Byte-Hersteller-ID):
//   0x0131 (709-BT/BTP3): 0–2 Geraetekennung LE, 3 Sensornummer, 4–6 Wert ASCII ("OPN"/"ERR" = kein Wert),
//          7–9 Volumen, 10–12 Gesamt, 13 Alarm '0'..'9'. Sensoren: 0 frisch, 1 schwarz, 2 grau, 3/4 Gas,
//          5/6 Kombuese, 7–10 Temperatur (°F), 11/12 Chemie, 13 Batterie (V × 10).
//   0x0CC0 (BTP7): 0–2 Geraetekennung, 3–10 je Tank 0–100 % (>100 = Fehlercode), 11 Batterie (V × 10).
//          Tanks: 0 frisch, 1 grau, 2 schwarz, 3 frisch 2, 4 grau 2, 5 schwarz 2, 6 grau 3, 7 Gas.
#include "app_config.h"
#include "seelevel.h"
#if WITH_SEELEVEL
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <vector>
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t LOST_MS = 120000;
std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
bool s_on = false;
uint32_t s_coach = 0;
uint32_t s_rx_ms = 0;

struct Val {
  SatPointKind kind;
  uint8_t idx;
  float v = NAN;
  const char *err = nullptr;   // Fehlertext (Deutsch, wird uebersetzt)
  uint32_t ms = 0;
};
std::vector<Val> s_vals;

void put(SatPointKind k, uint8_t idx, float v, const char *err) {
  for (auto &x : s_vals)
    if (x.kind == k && x.idx == idx) {
      if (x.err != err || (isnan(v) != isnan(x.v)) || (!isnan(v) && fabsf(v - x.v) > 0.01f)) s_ver++;
      x.v = v;
      x.err = err;
      x.ms = millis();
      return;
    }
  if (s_vals.size() >= 24) return;
  Val x{k, idx, v, err, millis()};
  s_vals.push_back(x);
  s_ver++;
}

const char *btp7_err(uint8_t c) {
  switch (c) {
    case 101: return "Kurzschluss";
    case 102: return "Sensor antwortet nicht";
    case 108: return "Prüfsumme falsch";
    case 110: return "Tank abgeschaltet";
    case 111: return "Tank startet";
    default: return "Sensorfehler";
  }
}

// Punkt-Nummern: Tanks 1–13 (0x0131: Sensor+1) bzw. 33–40 (BTP7); Temperatur 1–4; Batterie analog1
const char *tank_name(uint8_t idx) {
  switch (idx) {
    case 1: return "Frischwasser";
    case 2: return "Schwarzwasser";
    case 3: return "Grauwasser";
    case 4: return "Gastank";
    case 5: return "Gastank 2";
    case 6: return "Küchenwasser";
    case 7: return "Küchenwasser 2";
    case 12: return "Chemie";
    case 13: return "Chemie 2";
    case 33: return "Frischwasser";
    case 34: return "Grauwasser";
    case 35: return "Schwarzwasser";
    case 36: return "Frischwasser 2";
    case 37: return "Grauwasser 2";
    case 38: return "Schwarzwasser 2";
    case 39: return "Grauwasser 3";
    case 40: return "Gastank";
    default: return "Tank";
  }
}

void parse(uint16_t mid, const uint8_t *d, size_t n) {
  if (mid == 0x0131) {
    if (n < 14) return;
    uint8_t s = d[3];
    char a[4] = {(char)d[4], (char)d[5], (char)d[6], 0};
    const char *err = nullptr;
    float v = NAN;
    if (!strcmp(a, "OPN")) return;   // Sensor nicht angeschlossen
    if (!strcmp(a, "ERR")) err = "Sensorfehler";
    else {
      char *e = nullptr;
      long x = strtol(a, &e, 10);
      if (e == a) return;
      v = (float)x;
    }
    if (s <= 6 || s == 11 || s == 12) put(SP_TANK, s + 1, isnan(v) ? v : (v > 100 ? 100 : v), err);
    else if (s >= 7 && s <= 10) put(SP_TEMP, s - 6, isnan(v) ? v : (v - 32.0f) * 5.0f / 9.0f, err);
    else if (s == 13) put(SP_ANALOG, 1, isnan(v) ? v : v / 10.0f, err);
  } else if (mid == 0x0CC0) {
    if (n < 12) return;
    for (uint8_t t = 0; t < 8; t++) {
      uint8_t c = d[3 + t];
      if (c == 102 || c == 110) continue;   // nicht angeschlossen / abgeschaltet: nicht anzeigen
      if (c <= 100) put(SP_TANK, 33 + t, c, nullptr);
      else put(SP_TANK, 33 + t, NAN, btp7_err(c));
    }
    put(SP_ANALOG, 1, d[11] / 10.0f, nullptr);
  }
}

std::vector<SatPoint> sl_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_on) return r;
  for (auto &x : s_vals) {
    SatPoint p;
    p.kind = x.kind;
    p.idx = x.idx;
    p.id = sat_point_id(x.kind, x.idx);
    char n[40];
    if (x.kind == SP_TANK) {
      p.name = tr(tank_name(x.idx));
      p.cls = SC_LEVEL;
      p.unit = "%";
    } else if (x.kind == SP_TEMP) {
      snprintf(n, sizeof(n), tr("Temperatur %u"), (unsigned)x.idx);
      p.name = n;
      p.cls = SC_TEMP;
      p.unit = "°C";
    } else {
      p.name = tr("Batterie");
      p.cls = SC_VOLTAGE;
      p.unit = "V";
    }
    bool ok = millis() - x.ms < LOST_MS;
    p.value = x.v;
    p.ok = ok && !isnan(x.v) && !x.err;
    p.age_s = (int32_t)((millis() - x.ms) / 1000);
    if (!ok) p.status = tr(TXT_SAT_OFFLINE);
    else if (x.err) p.status = tr(x.err);
    r.push_back(p);
  }
  return r;
}
uint32_t sl_version() { return s_ver; }
const PtExt SL_EXT = {SEELEVEL_SAT_ID, "SeeLevel (Bluetooth)", sl_points, sl_version, nullptr};

void save() {
  Preferences p;
  if (!p.begin("seelevel", false)) return;
  p.putBool("on", s_on);
  p.putUInt("coach", s_coach);
  p.end();
}

}   // namespace

void seelevel_begin() {
  Preferences p;
  if (p.begin("seelevel", true)) {
    s_on = p.getBool("on", false);
    s_coach = p.getUInt("coach", 0);
    p.end();
  }
  pt_ext_add(&SL_EXT);
}
bool seelevel_on() { Lock l; return s_on; }
uint32_t seelevel_coach() { Lock l; return s_coach; }
std::string seelevel_status() {
  Lock l;
  if (!s_on) return "";
  if (!s_coach || !s_rx_ms) return tr("Suche SeeLevel …");
  if (millis() - s_rx_ms > LOST_MS) return tr("Kein Empfang");
  return tr("Empfängt");
}
void seelevel_set_on(bool on) {
  {
    Lock l;
    if (s_on == on) return;
    s_on = on;
    if (!on) s_vals.clear();
    s_ver++;
  }
  save();
}
void seelevel_forget() {
  {
    Lock l;
    s_coach = 0;
    s_rx_ms = 0;
    s_vals.clear();
    s_ver++;
  }
  save();
}
bool seelevel_ble_needed() { Lock l; return s_on; }

bool seelevel_on_adv(const NimBLEAdvertisedDevice *dev) {
  if (!dev->haveManufacturerData()) return false;
  std::string md = dev->getManufacturerData();
  if (md.size() < 2 + 12) return false;
  uint16_t mid = (uint8_t)md[0] | ((uint8_t)md[1] << 8);
  if (mid != 0x0131 && mid != 0x0CC0) return false;
  const uint8_t *d = (const uint8_t *)md.data() + 2;
  size_t n = md.size() - 2;
  if (mid == 0x0131) {   // Cypress-ID nutzen auch andere Geraete: Aufbau pruefen (ASCII-Wert, Alarm-Ziffer)
    if (n < 14 || d[3] > 13 || d[13] < '0' || d[13] > '9') return false;
    for (int i = 4; i < 7; i++)
      if (d[i] < 0x20 || d[i] > 0x7E) return false;
  }
  uint32_t coach = d[0] | (d[1] << 8) | ((uint32_t)d[2] << 16);
  bool adopt = false;
  {
    Lock l;
    if (!s_on) return false;
    if (!s_coach) {
      s_coach = coach;   // erstes gefundenes Geraet uebernehmen
      adopt = true;
    }
    if (coach != s_coach) return true;
    s_rx_ms = millis();
    parse(mid, d, n);
  }
  if (adopt) save();
  return true;
}

#endif
