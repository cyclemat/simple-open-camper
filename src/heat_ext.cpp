// Weitere Heizungsquellen – siehe heat_ext.h
#include "heat_ext.h"

static std::vector<const HeatExt *> &reg() {
  static std::vector<const HeatExt *> v;
  return v;
}

void heat_ext_add(const HeatExt *e) {
  if (!e || !e->key || heat_ext_find(e->key)) return;
  reg().push_back(e);
}

const std::vector<const HeatExt *> &heat_ext_all() { return reg(); }

const HeatExt *heat_ext_find(const std::string &key) {
  for (auto *e : reg())
    if (key == e->key) return e;
  return nullptr;
}

std::vector<TrumaHeatInfo> heat_ext_list() {
  std::vector<TrumaHeatInfo> out;
  for (auto *e : reg()) {
    TrumaHeatInfo h;
    if (e->get && e->get(h)) {
      if (h.key.empty()) h.key = e->key;
      out.push_back(h);
    }
  }
  return out;
}

uint32_t heat_ext_version() {
  uint32_t v = (uint32_t)reg().size();
  for (auto *e : reg()) v = v * 31 + (e->version ? e->version() : 0);
  return v;
}

bool heat_ext_heat(const std::string &key, bool on, float target_c, uint8_t mode) {
  const HeatExt *e = heat_ext_find(key);
  if (!e || !e->set_heat) return false;
  e->set_heat(on, target_c, mode);
  return true;
}

bool heat_ext_water(const std::string &key, TrumaWater w) {
  const HeatExt *e = heat_ext_find(key);
  if (!e || !e->set_water) return false;
  e->set_water(w);
  return true;
}

bool heat_ext_energy(const std::string &key, TrumaEnergy en, uint16_t p_w) {
  const HeatExt *e = heat_ext_find(key);
  if (!e || !e->set_energy) return false;
  e->set_energy(en, p_w);
  return true;
}

bool heat_ext_vent(const std::string &key, uint8_t level) {
  const HeatExt *e = heat_ext_find(key);
  if (!e || !e->set_vent) return false;
  e->set_vent(level);
  return true;
}

bool heat_ext_fan(const std::string &key, uint8_t idx) {
  const HeatExt *e = heat_ext_find(key);
  if (!e || !e->set_fan) return false;
  e->set_fan(idx);
  return true;
}
