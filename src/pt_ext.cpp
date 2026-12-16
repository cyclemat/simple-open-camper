// Weitere Wertequellen – siehe pt_ext.h
#include "pt_ext.h"
#include <stdlib.h>

static std::vector<const PtExt *> &reg() {
  static std::vector<const PtExt *> v;
  return v;
}

void pt_ext_add(const PtExt *e) {
  if (!e || !e->sat) return;
  for (auto *x : reg())
    if (x == e) return;
  reg().push_back(e);
}

const std::vector<const PtExt *> &pt_ext_all() { return reg(); }

bool pt_ext_pin(const std::string &key, const std::string &pin, std::string *err) {
  static const char PRE[] = "satio:";
  if (key.compare(0, sizeof(PRE) - 1, PRE) != 0) return false;
  size_t sl = key.find('/', sizeof(PRE) - 1);
  if (sl == std::string::npos) return false;
  std::string sat = key.substr(sizeof(PRE) - 1, sl - (sizeof(PRE) - 1)), id = key.substr(sl + 1);
  if (id.compare(0, 6, "switch") != 0) return false;
  int idx = atoi(id.c_str() + 6);
  for (auto *e : reg())
    if (sat == e->sat && e->pin && idx > 0 && idx < 256) return e->pin((uint8_t)idx, pin, err);
  if (err) *err = "Kein Code-Schalter";
  return false;
}

uint32_t pt_ext_version() {
  uint32_t v = (uint32_t)reg().size();
  for (auto *e : reg()) v = v * 31 + (e->version ? e->version() : 0);
  return v;
}
