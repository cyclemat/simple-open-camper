// Gree-Klimaanlagen (Dach- und Wandgeraete mit WLAN, App "Gree+") im lokalen Netz als Klima-Kachel, ohne Cloud. BETA
// Protokoll und Quellen: docs/protokolle/gree_wlan.md, Rahmen in gree_proto.h (am PC testbar)
// Ab Werk aus; laeuft erst, wenn in der Weboberflaeche (Gas/Heizung) eingeschaltet und ein Geraet gewaehlt ist.
#pragma once
#include <string>
#include <vector>

#ifndef WITH_GREE
#if PANEL_SATELLITE
#define WITH_GREE 0
#else
#define WITH_GREE 1
#endif
#endif

#define GREE_KEY "trumaheat:gree"   // Klima-Kachel (heat_ext.h)

struct GreeCand {
  std::string mac, ip, name;
};

#if WITH_GREE
void gree_begin();                      // Einstellungen laden, Kachel anmelden
bool gree_on();
std::string gree_mac();
std::string gree_ip();
std::string gree_status();
std::vector<GreeCand> gree_candidates();
void gree_set_on(bool on);
bool gree_pick(const std::string &mac, const std::string &ip);   // false = Angaben ungueltig
void gree_forget();
#else
static inline void gree_begin() {}
static inline bool gree_on() { return false; }
static inline std::string gree_mac() { return ""; }
static inline std::string gree_ip() { return ""; }
static inline std::string gree_status() { return ""; }
static inline std::vector<GreeCand> gree_candidates() { return {}; }
static inline void gree_set_on(bool) {}
static inline bool gree_pick(const std::string &, const std::string &) { return false; }
static inline void gree_forget() {}
#endif
