// RV-C am CAN-Bus – siehe rvc.h und docs/protokolle/rvc.md
//
// 29-Bit-Kennung: Prioritaet (3) | DGN (17) | Quelladresse (8). Alle Werte Little Endian, 0xFF.. = ungueltig.
//   1FFFD DC_SOURCE_STATUS_1   0 Instanz, 2–3 Spannung ×0,05 V, 4–7 Strom ×0,001 A − 2 000 000 A
//   1FFFC DC_SOURCE_STATUS_2   0 Instanz, 2–3 Temperatur ×0,03125 °C − 273, 4 Ladestand ×0,5 %
//   1FFB7 TANK_STATUS          0 Instanz (0 frisch, 1 schwarz, 2 grau, 3 Gas, 16–19 zweite), 1 Stand, 2 Aufloesung
//   1FF9C THERMOSTAT_AMBIENT_STATUS 0 Instanz, 1–2 Temperatur ×0,03125 °C − 273
//   1FEDA DC_DIMMER_STATUS_3   0 Instanz, 1 Gruppe, 2 Helligkeit ×0,5 %
//   1FEDB DC_DIMMER_COMMAND_2  0 Instanz, 1 Gruppe FF, 2 Soll ×0,5 %, 3 Befehl (0 = Helligkeit setzen), 4 Dauer FF,
//                              5 Verriegelung 00, 6–7 FF   (gesendet mit Prioritaet 6)
#include "app_config.h"
#include "rvc.h"
#if WITH_RVC
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <vector>
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t LOST_MS = 30000;
enum : uint8_t { K_BATT = 1, K_TANK, K_TEMP, K_LIGHT };

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
RvcCfg s_cfg;
uint32_t s_ver = 1;
int s_sub = 0;

struct Val {
  uint8_t kind, inst;
  float v = NAN, a = NAN, soc = NAN, t = NAN;   // Batterie; Tank/Licht in v (%), Temperatur in t
  uint32_t ms = 0;
};
std::vector<Val> s_vals;

Val &val(uint8_t kind, uint8_t inst) {
  for (auto &x : s_vals)
    if (x.kind == kind && x.inst == inst) return x;
  s_vals.push_back(Val{kind, inst});
  s_ver++;
  return s_vals.back();
}

inline uint16_t u16(const uint8_t *d) { return d[0] | (d[1] << 8); }
inline uint32_t u32(const uint8_t *d) { return d[0] | (d[1] << 8) | (d[2] << 16) | ((uint32_t)d[3] << 24); }
inline float temp16(const uint8_t *d) {
  uint16_t r = u16(d);
  return r >= 0xFF00 ? NAN : r * 0.03125f - 273.0f;
}

void on_frame(const CanFrame &f) {
  if (!f.ext || f.rtr || f.len < 3) return;
  uint32_t dgn = (f.id >> 8) & 0x1FFFF;
  const uint8_t *d = f.data;
  Lock l;
  if (s_vals.size() > 48 && dgn != 0) {   // Schutz: zu viele Instanzen
    bool known = false;
    for (auto &x : s_vals)
      if (x.inst == d[0]) known = true;
    if (!known) return;
  }
  auto touch = [&](Val &x, float &dst, float v) {
    if (isnan(v) ? !isnan(dst) : (isnan(dst) || fabsf(dst - v) > 0.001f)) s_ver++;
    dst = v;
    x.ms = millis();
  };
  switch (dgn) {
    case 0x1FFFD: {   // DC_SOURCE_STATUS_1
      if (f.len < 8) return;
      Val &x = val(K_BATT, d[0]);
      uint16_t v = u16(d + 2);
      uint32_t a = u32(d + 4);
      touch(x, x.v, v >= 0xFF00 ? NAN : v * 0.05f);
      touch(x, x.a, a >= 0xFF000000u ? NAN : (float)((double)a * 0.001 - 2000000.0));
      break;
    }
    case 0x1FFFC: {   // DC_SOURCE_STATUS_2
      if (f.len < 5) return;
      Val &x = val(K_BATT, d[0]);
      touch(x, x.t, temp16(d + 2));
      touch(x, x.soc, d[4] > 200 ? NAN : d[4] * 0.5f);
      break;
    }
    case 0x1FFB7: {   // TANK_STATUS
      if (d[2] == 0 || d[2] == 0xFF || d[1] == 0xFF) return;
      Val &x = val(K_TANK, d[0]);
      float p = d[1] * 100.0f / d[2];
      touch(x, x.v, p > 100 ? 100 : p);
      break;
    }
    case 0x1FF9C: {   // THERMOSTAT_AMBIENT_STATUS
      Val &x = val(K_TEMP, d[0]);
      touch(x, x.t, temp16(d + 1));
      break;
    }
    case 0x1FEDA: {   // DC_DIMMER_STATUS_3
      if (d[2] > 200) return;
      Val &x = val(K_LIGHT, d[0]);
      touch(x, x.v, d[2] * 0.5f);
      break;
    }
    default: break;
  }
}

const char *tank_name(uint8_t i) {
  switch (i) {
    case 0: return "Frischwasser";
    case 1: return "Schwarzwasser";
    case 2: return "Grauwasser";
    case 3: return "Gastank";
    case 16: return "Frischwasser 2";
    case 17: return "Schwarzwasser 2";
    case 18: return "Grauwasser 2";
    case 19: return "Gastank 2";
    default: return nullptr;
  }
}

std::vector<SatPoint> rv_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_cfg.on) return r;
  for (auto &x : s_vals) {
    bool ok = x.ms && millis() - x.ms < LOST_MS;
    auto add = [&](SatPointKind k, uint8_t idx, const std::string &name, uint8_t cls, const char *unit, float v, bool on) {
      SatPoint p;
      p.kind = k;
      p.idx = idx;
      p.id = sat_point_id(k, idx);
      p.name = name;
      p.cls = cls;
      p.unit = unit;
      p.ok = ok && (k == SP_SWITCH || !isnan(v));
      p.value = v;
      p.on = on;
      p.age_s = x.ms ? (int32_t)((millis() - x.ms) / 1000) : -1;
      if (!ok) p.status = tr(TXT_SAT_OFFLINE);
      r.push_back(p);
    };
    char n[48];
    switch (x.kind) {
      case K_BATT: {
        if (x.inst > 15) break;
        uint8_t b = 1 + x.inst * 4;   // analog 1–64: je Batterie 4 Werte
        snprintf(n, sizeof(n), tr("Batterie %u Spannung"), (unsigned)x.inst);
        add(SP_ANALOG, b, n, SC_VOLTAGE, "V", x.v, false);
        snprintf(n, sizeof(n), tr("Batterie %u Strom"), (unsigned)x.inst);
        add(SP_ANALOG, b + 1, n, SC_CURRENT, "A", x.a, false);
        if (!isnan(x.soc)) {
          snprintf(n, sizeof(n), tr("Batterie %u Ladestand"), (unsigned)x.inst);
          add(SP_ANALOG, b + 2, n, SC_LEVEL, "%", x.soc, false);
        }
        if (!isnan(x.t)) {
          snprintf(n, sizeof(n), tr("Batterie %u Temperatur"), (unsigned)x.inst);
          add(SP_ANALOG, b + 3, n, SC_TEMP, "°C", x.t, false);
        }
        break;
      }
      case K_TANK: {
        if (x.inst == 0xFF) break;
        const char *tn = tank_name(x.inst);
        if (tn) snprintf(n, sizeof(n), "%s", tr(tn));
        else snprintf(n, sizeof(n), tr("Tank %u"), (unsigned)x.inst);
        add(SP_TANK, x.inst + 1, n, SC_LEVEL, "%", x.v, false);
        break;
      }
      case K_TEMP:
        if (x.inst == 0xFF) break;
        snprintf(n, sizeof(n), tr("Raumtemperatur %u"), (unsigned)x.inst);
        add(SP_TEMP, x.inst + 1, n, SC_TEMP, "°C", x.t, false);
        break;
      case K_LIGHT: {
        if (x.inst == 0 || x.inst == 0xFF) break;
        snprintf(n, sizeof(n), tr("Licht %u"), (unsigned)x.inst);
        bool on = !isnan(x.v) && x.v > 0;
        add(SP_SWITCH, x.inst, n, SC_BINARY, "", on ? 1 : 0, on);
        r.back().bri = isnan(x.v) || x.v < 1 ? (int8_t)100 : (int8_t)lroundf(x.v);   // dimmbar
        break;
      }
    }
  }
  return r;
}
uint32_t rv_version() { return s_ver; }
bool rv_send(uint8_t idx, uint8_t lvl2, std::string *err) {   // lvl2 = Helligkeit in 0,5 %
  RvcCfg c;
  {
    Lock l;
    c = s_cfg;
  }
  if (!c.tx) {
    if (err) *err = tr("Schalten über RV-C ist nicht erlaubt (Einstellungen > CAN-Bus).");
    return false;
  }
  CanFrame f;
  f.ext = true;
  f.id = (6u << 26) | (0x1FEDBu << 8) | c.sa;
  f.len = 8;
  uint8_t d[8] = {idx, 0xFF, lvl2, 0x00, 0xFF, 0x00, 0xFF, 0xFF};
  memcpy(f.data, d, 8);
  if (!can_send(f)) {
    if (err) *err = tr("CAN sendet nicht (aus oder nur mithören).");
    return false;
  }
  return true;
}
bool rv_switch(uint8_t idx, bool on, std::string *err) { return rv_send(idx, on ? 200 : 0, err); }
bool rv_dim(uint8_t idx, int pct, std::string *err) {
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return rv_send(idx, (uint8_t)(pct * 2), err);
}
const PtExt RV_EXT = {RVC_SAT_ID, "RV-C (CAN)", rv_points, rv_version, rv_switch, rv_dim};

void apply() {
  if (s_cfg.on && !s_sub) s_sub = can_subscribe(0, 0, on_frame, "RV-C");
  else if (!s_cfg.on && s_sub) {
    can_unsubscribe(s_sub);
    s_sub = 0;
    Lock l;
    s_vals.clear();
    s_vals.shrink_to_fit();
  }
}

}   // namespace

void rvc_begin() {
  Preferences p;
  if (p.begin("rvc", true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.tx = p.getBool("tx", false);
    s_cfg.sa = p.getUChar("sa", 0xF9);
    p.end();
  }
  pt_ext_add(&RV_EXT);
  apply();
}
RvcCfg rvc_cfg() { Lock l; return s_cfg; }
void rvc_set_cfg(const RvcCfg &c) {
  {
    Lock l;
    s_cfg = c;
    s_ver++;
  }
  Preferences p;
  if (p.begin("rvc", false)) {
    p.putBool("on", c.on);
    p.putBool("tx", c.tx);
    p.putUChar("sa", c.sa);
    p.end();
  }
  apply();
}
int rvc_count() { Lock l; return (int)s_vals.size(); }

#endif
