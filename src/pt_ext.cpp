// Weitere Wertequellen – siehe pt_ext.h
#include "pt_ext.h"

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

uint32_t pt_ext_version() {
  uint32_t v = (uint32_t)reg().size();
  for (auto *e : reg()) v = v * 31 + (e->version ? e->version() : 0);
  return v;
}
