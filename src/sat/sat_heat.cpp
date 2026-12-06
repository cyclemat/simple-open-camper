// Heizungen am Satelliten – siehe sat_heat.h. Gleiche Weiche wie am Panel (ui/ui_heat.cpp), ohne Oberflaeche.
#include "sat_heat.h"
#include "sat_config.h"
#include "sat_io.h"
#include "../settings.h"
#include "../lin_heat.h"
#include "../heat_ext.h"   // weitere Heizungsquellen (Webasto, Autoterm …)
#if WITH_TRUMA_CPPLUS
#include "../truma_cpplus.h"
#endif
#if WITH_TRUMA_INETX
#include "../truma_inetx.h"
#endif
#if WITH_TRUMA_INETBOX
#include "../truma_inetbox.h"
#endif
#if WITH_ALDE
#include "../alde.h"
#endif

std::vector<TrumaHeatInfo> sat_heat_list() {
  std::vector<TrumaHeatInfo> out;
  TrumaHeatInfo h;
#if WITH_TRUMA_CPPLUS
  if (cpplus_enabled() && cpplus_get(h)) out.push_back(h);
#endif
#if WITH_TRUMA_INETX
  if (inetx_enabled() && ble_proto_on(BLE_P_INETX) && inetx_get(h)) out.push_back(h);
#endif
#if WITH_TRUMA_INETBOX
  if (inetbox_enabled() && ble_proto_on(BLE_P_INETBOX) && inetbox_get(h)) out.push_back(h);
#endif
#if WITH_ALDE
  if (alde_enabled() && alde_get(h)) out.push_back(h);
#endif
  for (auto &x : heat_ext_list()) out.push_back(x);
  (void)h;
  return out;
}

uint32_t sat_heat_version() {
  uint32_t v = heat_ext_version();
#if WITH_TRUMA_CPPLUS
  v = v * 31 + cpplus_version();
#endif
#if WITH_TRUMA_INETX
  v = v * 31 + inetx_version();
#endif
#if WITH_TRUMA_INETBOX
  v = v * 31 + inetbox_version();
#endif
#if WITH_ALDE
  v = v * 31 + alde_version();
#endif
  return v;
}

bool sat_heat_cmd(JsonObjectConst d) {
  std::string key = std::string(TRUMA_HEAT_PREFIX) + (d["id"] | "");
  std::string op = d["op"] | "";
  bool known = false;
  for (auto &h : sat_heat_list()) known |= h.key == key;
  if (!known) return false;
  if (heat_ext_find(key)) {   // weitere Quellen (heat_ext.h)
    if (op == "heat") return heat_ext_heat(key, d["on"] | false, d["t"] | 20.0f, d["m"] | 0);
    if (op == "water") return heat_ext_water(key, (TrumaWater)(d["v"] | 0));
    if (op == "vent") return heat_ext_vent(key, d["v"] | 0);
    if (op == "energy") return heat_ext_energy(key, (TrumaEnergy)(d["e"] | 1), d["p"] | 0);
    if (op == "fan") return heat_ext_fan(key, d["v"] | 0);
    return false;
  }
  if (op == "heat") {
    bool on = d["on"] | false;
    float t = d["t"] | 20.0f;
    uint8_t m = d["m"] | 0;
#if WITH_TRUMA_CPPLUS
    if (key == TRUMA_HEAT_KEY_CPPLUS) return cpplus_set_heat(on, t, m), true;
#endif
#if WITH_ALDE
    if (key == TRUMA_HEAT_KEY_ALDE) return alde_set_heat(on, t), true;
#endif
#if WITH_TRUMA_INETBOX
    if (key == TRUMA_HEAT_KEY_INETBOX) return inetbox_set_heat(on, t, m), true;
#endif
#if WITH_TRUMA_INETX
    if (key == TRUMA_HEAT_KEY_INETX) return inetx_set_heat(on, t, m), true;
#endif
    (void)on, (void)t, (void)m;
    return false;
  }
  if (op == "water") {
    TrumaWater w = (TrumaWater)(d["v"] | 0);
#if WITH_TRUMA_CPPLUS
    if (key == TRUMA_HEAT_KEY_CPPLUS) return cpplus_set_water(w), true;
#endif
#if WITH_ALDE
    if (key == TRUMA_HEAT_KEY_ALDE) return alde_set_water(w), true;
#endif
#if WITH_TRUMA_INETBOX
    if (key == TRUMA_HEAT_KEY_INETBOX) return inetbox_set_water(w), true;
#endif
#if WITH_TRUMA_INETX
    if (key == TRUMA_HEAT_KEY_INETX) return inetx_set_water(w), true;
#endif
    (void)w;
    return false;
  }
  if (op == "vent") {
#if WITH_TRUMA_CPPLUS
    if (key == TRUMA_HEAT_KEY_CPPLUS) return cpplus_set_vent(d["v"] | 0), true;
#endif
    return false;
  }
  if (op == "energy") {
    TrumaEnergy e = (TrumaEnergy)(d["e"] | 1);
    uint16_t p = d["p"] | 0;
#if WITH_TRUMA_CPPLUS
    if (key == TRUMA_HEAT_KEY_CPPLUS) return cpplus_set_energy(e, p), true;
#endif
#if WITH_ALDE
    if (key == TRUMA_HEAT_KEY_ALDE) {
      alde_set_gas(e == TE_GAS || e == TE_MIX);
      alde_set_electric(e == TE_GAS || e == TE_NONE ? 0 : p / 1000);
      return true;
    }
#endif
#if WITH_TRUMA_INETX
    if (key == TRUMA_HEAT_KEY_INETX) return inetx_set_energy(e, p), true;
#endif
    (void)e, (void)p;
    return false;
  }
  return false;
}

#if WITH_LIN
// Fuer lin_heat.cpp: belegt der Satellit diese Schnittstelle bzw. diese Pins schon? Leer = frei
std::string sat_lin_busy(int uart, int rx, int tx) {
  auto hit = [](int a, int b) { return a >= 0 && a == b; };
  if ((g_sat.modes & SAT_M_RS485) &&
      (g_sat.rs_uart == uart || hit(g_sat.rs_rx, rx) || hit(g_sat.rs_rx, tx) || hit(g_sat.rs_tx, rx) || hit(g_sat.rs_tx, tx) ||
       hit(g_sat.rs_de, rx) || hit(g_sat.rs_de, tx)))
    return "Diese Schnittstelle oder diese Pins nutzt schon RS485 (Kabel zum Panel)";
  for (int p : {rx, tx}) {
    if (p < 0) continue;
    String o = sat_io_pin_owner(p);
    if (!o.isEmpty()) return std::string("GPIO ") + std::to_string(p) + " ist schon belegt: " + o.c_str();
  }
  return "";
}
#endif
