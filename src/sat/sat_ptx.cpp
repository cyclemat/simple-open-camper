// Satellit: weitere Wertequellen (pt_ext.h) als Punkte ans Panel – siehe sat_ptx.h
#include "sat_ptx.h"
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "../pt_ext.h"
#include "../cibus.h"
#include "../dometic_cibus.h"
#include "../thetford.h"

#if WITH_CIBUS   // sonst nur Leerfunktionen (Display-Satelliten, Rund-Display, SmartShunt: ohne pt_ext.cpp)
namespace {
// Bereich A (141..158): Thetford bzw. Dometic. Deren Nummern liegen in Zehnergruppen (1..5 Kuehlschrank,
// 11..14 Wechselrichter, 21..23 Solar, 31..34 Lader, 41..42 Klima) und werden lueckenlos zusammengeschoben.
struct Grp {
  uint8_t first, n;
};
const Grp GRPS[] = {{1, 5}, {11, 4}, {21, 3}, {31, 4}, {41, 2}};

int a_slot(uint8_t local) {   // eigene Nummer -> 0..17, -1 = passt nicht
  int s = 0;
  for (const Grp &g : GRPS) {
    if (local >= g.first && local < g.first + g.n) return s + (local - g.first);
    s += g.n;
  }
  return -1;
}
int a_local(int slot) {   // 0..17 -> eigene Nummer, -1 = keine
  for (const Grp &g : GRPS) {
    if (slot < g.n) return g.first + slot;
    slot -= g.n;
  }
  return -1;
}

enum Area : uint8_t { AREA_NONE, AREA_A, AREA_B };
Area area_of(const PtExt *e) {
  if (!strcmp(e->sat, "Truma CI")) return AREA_B;
  if (!strcmp(e->sat, DOMETIC_CI_SAT_ID) || !strcmp(e->sat, THETFORD_SAT_ID)) return AREA_A;
  return AREA_NONE;
}

int to_global(Area a, uint8_t local) {
  if (a == AREA_A) {
    int s = a_slot(local);
    return s < 0 || s + 1 >= SAT_PTX_A_N ? -1 : SAT_PTX_A_BASE + 1 + s;
  }
  if (a == AREA_B) return local >= 1 && local < SAT_PTX_B_N ? SAT_PTX_B_BASE + local : -1;
  return -1;
}
int to_local(Area a, uint8_t idx) {
  if (a == AREA_A && idx > SAT_PTX_A_BASE && idx < SAT_PTX_A_BASE + SAT_PTX_A_N) return a_local(idx - SAT_PTX_A_BASE - 1);
  if (a == AREA_B && idx > SAT_PTX_B_BASE && idx < SAT_PTX_B_BASE + SAT_PTX_B_N) return idx - SAT_PTX_B_BASE;
  return -1;
}

// Quelle und eigener Punkt zu einer Satelliten-Nummer (nur Punkte, die die Quelle gerade meldet)
const PtExt *find(SatPointKind k, uint8_t idx, uint8_t &local, SatPoint *pt = nullptr) {
  for (const PtExt *e : pt_ext_all()) {
    Area a = area_of(e);
    int l = to_local(a, idx);
    if (l < 0 || !e->points) continue;
    for (const SatPoint &p : e->points()) {
      if (p.kind != k || p.idx != l) continue;
      local = (uint8_t)l;
      if (pt) *pt = p;
      return e;
    }
  }
  return nullptr;
}
}  // namespace

void sat_ptx_begin() {
  cibus_begin();   // meldet Thetford/Dometic/Truma CI an (pt_ext_add, heat_ext_add) und startet das Geraet
}

void sat_ptx_points(std::vector<SatPoint> &out, uint32_t nonce) {
  for (const PtExt *e : pt_ext_all()) {
    Area a = area_of(e);
    if (a == AREA_NONE || !e->points) continue;
    for (SatPoint p : e->points()) {
      int g = to_global(a, p.idx);
      if (g < 0) continue;
      uint8_t local = p.idx;
      p.idx = (uint8_t)g;
      p.id = sat_point_id(p.kind, p.idx);
      p.key.clear();
      p.sat.clear();
      if (p.kind == SP_SWITCH) p.nonce = nonce;
      p.cx.clear();
      if ((p.ctl == SPC_NUMBER || p.ctl == SPC_SELECT) && e->ctl) {   // was das Panel einstellen darf
        PointCtl c;
        if (e->ctl(p.kind, local, c) && c.settable) {
          if (c.ctl == SPC_NUMBER) {
            char b[40];
            snprintf(b, sizeof(b), "%g:%g:%g", c.vmin, c.vmax, c.step);
            p.cx = b;
            if (!isnan(c.value)) {   // Wert, der gerade eingestellt wird
              p.value = c.value;
              p.ok = true;
            }
          } else {
            for (size_t i = 0; i < c.opts.size(); i++) p.cx += (i ? "|" : "") + c.opts[i];
            if (!c.text.empty()) p.status = c.text;
          }
        }
      }
      out.push_back(std::move(p));
    }
  }
}

uint32_t sat_ptx_version() { return pt_ext_version(); }

bool sat_ptx_switch(uint8_t idx, uint8_t val) {
  uint8_t local = 0;
  SatPoint p;
  const PtExt *e = find(SP_SWITCH, idx, local, &p);
  if (!e || !e->sw) return false;
  bool on;
  if (val >= SAT_VAL_BRI0) on = val > SAT_VAL_BRI0;   // nicht dimmbar: 0 % = aus, sonst an
  else if (val == 2) {
    if (!p.ok) {
      log_w("%s: Schalter %u nicht geschaltet – Zustand unbekannt", e->sat, local);
      return false;
    }
    on = !p.on;
  } else on = val == 1;
  std::string err;
  if (!e->sw(local, on, &err)) {
    log_w("%s: Schalter %u nicht geschaltet – %s", e->sat, local, err.empty() ? "abgelehnt" : err.c_str());
    return false;
  }
  return true;
}

bool sat_ptx_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  uint8_t local = 0;
  const PtExt *e = find(k, idx, local);
  if (!e || !e->cmd) {
    if (err) *err = "Punkt nicht gefunden oder nicht einstellbar";
    return false;
  }
  return e->cmd(k, local, what, value, err);
}
#else
void sat_ptx_begin() {}
void sat_ptx_points(std::vector<SatPoint> &, uint32_t) {}
uint32_t sat_ptx_version() { return 0; }
bool sat_ptx_switch(uint8_t, uint8_t) { return false; }
bool sat_ptx_cmd(SatPointKind, uint8_t, char, const std::string &, std::string *err) {
  if (err) *err = "CI-BUS ist in dieser Firmware nicht enthalten";
  return false;
}
#endif
