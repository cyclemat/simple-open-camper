// Truma Trumatic C am Satelliten – siehe sat_trumac.h. BETA, an keiner Heizung getestet.
//
// Bedienteil-Stecker X2 laut Truma "Trumatic C Bedienteil – Schnittstellenbeschreibung" (34000-10100, Baureihe 2):
//   1 Masse   2 gelbe Lampe (Heizung zieht nach Masse)   3 rote Lampe (Heizung legt Spannung an)
//   4 "Ein" (vom Schalter, Sommer und Winter)   5 Sollwert-Knoten   6 NTC 10k nach Masse
//   7 "Winter" (vom Schalter, nur Winter)   8 Boiler 40/60 °C   9 + 10 Versorgung von der Heizung (gebrueckt)
// Original-Schalter S1 (2x E-A-E): S1A verbindet X2-9/10 mit X2-4 (Sommer + Winter), S1B mit X2-7 (nur Winter).
//   -> Relais K1 "Ein" = X2-9/10 an X2-4, Relais K2 "Winter" = X2-9/10 an X2-7.
// Sollwert: X2-7 -> R6 (Drehknopf 4k7, Skala 5–30 °C) -> R7 4k99 -> X2-5 -> R8 14k -> X2-1. Wir ersetzen R6 durch
//   fuenf Widerstaende in Reihe (ab Werk 150/300/620/1200/2400 Ohm), jeder von einem PhotoMOS ueberbrueckbar. Der Nutzer
//   misst am alten Bedienteil X2-7/X2-5 bei den Skalenstrichen 5, 10, 15, 20, 25, 30 °C; die Firmware rechnet dazwischen
//   linear und waehlt die Kombination, deren Summe dem Ziel (Messwert minus R7 4990 Ohm) am naechsten kommt.
// Boiler: X2-4 -> R4 22k6 -> R5 10k5 -> X2-8; PhotoMOS ueber R5 geschlossen = 40 °C, offen = 60 °C.
// Lampen ueber Optokoppler (Ausgang zieht den GPIO nach Masse, interner Pull-up):
//   gruen = Spannung an X2-4 (X2-4 -> 2k7 -> PC817 -> X2-1), gelb = X2-4 -> 2k7 -> PC817 -> X2-2 (10k parallel zur
//   LED wie R10), rot = X2-3 -> 2k7 -> PC817 -> X2-1. Rot dauerhaft = Stoerung, blinkt (~1/s) = Unterspannung.
// Ruhezustand (Start, Fehler, Modul aus): alle Ausgaenge aus = beide Relais offen = Heizung aus.
#include "sat_trumac.h"
#if WITH_SAT_TRUMAC
#include <Preferences.h>
#include <climits>
#include <math.h>
#include <mutex>
#include "driver/gpio.h"
#include "sat_config.h"
#include "sat_io.h"
#include "sat_ir.h"
#include "sat_sens.h"
#include "../lin_heat.h"
#include "../cibus.h"
#include "../heat_ext.h"

namespace {
std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

enum { P_ON, P_WIN, P_BOIL, P_L0, P_L1, P_L2, P_L3, P_L4, P_GRN, P_YEL, P_RED, P_N };
const int LADDER = 5;
const char *const PIN_NAMES[P_N] = {"Relais K1 Ein",  "Relais K2 Winter", "PhotoMOS Boiler 40 °C",
                                    "PhotoMOS R11",   "PhotoMOS R12",     "PhotoMOS R13",
                                    "PhotoMOS R14",   "PhotoMOS R15",     "Spannung X2-4",
                                    "Lampe gelb",     "Lampe rot"};
const bool PIN_OUT[P_N] = {true, true, true, true, true, true, true, true, false, false, false};
const bool PIN_NEED[P_N] = {true, true, false, false, false, false, false, false, false, false, false};
#if CONFIG_IDF_TARGET_ESP32C3
// Vorschlag fuer den ESP32-C3 Super Mini: GPIO 8, 9 (Boot/LED) und 18, 19 (USB) bleiben frei (GPIO 0 ist beim C3 frei). GPIO 2 ist ein
// Strapping-Pin und GPIO 21 (TX) sendet beim Booten – dort nur Eingaenge, deren Optokoppler beim Start sicher aus
// sind (X2-4 spannungslos, weil K1 offen ist): gruen und gelb. Rot an GPIO 20 (RX).
const int8_t C3_PINS[P_N] = {3, 4, 5, 6, 7, 10, 1, 0, 2, 21, 20};
#endif
const uint16_t R7_OHM = 4990;
const uint16_t RV_DEF[LADDER] = {150, 300, 620, 1200, 2400};
// Skalenstriche des Drehknopfs und Messwerte X2-7 gegen X2-5 dort (R6 + R7). Ab Werk nur eine Schaetzung: linear,
// 30 °C = R6 ganz heraus (kleinerer Widerstand = hoehere Spannung an X2-5). Richtung NICHT belegt – messen!
const int MARKS = 6;
const uint8_t MARK_C[MARKS] = {5, 10, 15, 20, 25, 30};
const uint16_t M_DEF[MARKS] = {9690, 8750, 7810, 6870, 5930, 4990};
const uint8_t T_MIN = 5, T_MAX = 30;
const uint32_t RED_WINDOW_MS = 3000, LAMP_HOLD_MS = 500, NO_VOLT_MS = 5000, HINT_MS = 20000, SWITCH_MS = 50;

struct Cfg {
  bool on = false;
  int8_t pin[P_N];
  bool rel_low = false;    // Relaismodul schaltet bei Low (Jumper auf L)
  bool restore = false;    // nach einem Neustart den letzten Zustand wieder einschalten
  bool m_own = false;      // Messwerte selbst eingetragen
  uint16_t rv[LADDER];     // Widerstaende der Kette in Ohm
  uint16_t m[MARKS];       // Messwert X2-7/X2-5 je Skalenstrich in Ohm
  Cfg() {
    for (auto &p : pin) p = -1;
    memcpy(rv, RV_DEF, sizeof(rv));
    memcpy(m, M_DEF, sizeof(m));
  }
};
struct State {
  bool heat = false;    // Winter (Raumheizung + Boiler)
  bool water = false;   // Boiler gewuenscht (ohne Heizung = Sommer)
  bool hot = false;     // 60 °C statt 40 °C
  uint8_t temp = 20;    // Soll °C (5..30)
};

Cfg s_cfg;
State s_st;
bool s_run = false;
String s_err;
volatile int8_t s_used[P_N] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};   // belegte Pins, ohne Sperre lesbar
bool s_self = false;    // waehrend der eigenen Pruefung: eigene Pins nicht als belegt melden
bool s_out_on = false, s_out_win = false;
uint8_t s_mask = 0;     // ueberbrueckte Widerstaende der Kette (Bit i = PhotoMOS i geschlossen)
volatile uint32_t s_ver = 1;
// Kontrolllampen
uint32_t s_tick = 0, s_grn_ms = 0, s_yel_ms = 0, s_win_ms = 0, s_on_ms = 0;
bool s_grn = false, s_yel = false, s_red = false, s_blink = false, s_red_last = false;
uint8_t s_red_edges = 0;
const char *s_hint = nullptr;
uint32_t s_hint_ms = 0;

// ---------------------------------------------------------------- Einstellungen
void load() {
  Preferences p;
  if (!p.begin("sattrumac", true)) return;
  s_cfg.on = p.getBool("on", false);
  if (p.getBytesLength("pin3") == sizeof(s_cfg.pin)) p.getBytes("pin3", s_cfg.pin, sizeof(s_cfg.pin));
  s_cfg.rel_low = p.getBool("rl", false);
  s_cfg.restore = p.getBool("rs", false);
  s_cfg.m_own = p.getBool("mo", false);
  if (p.getBytesLength("rv5") == sizeof(s_cfg.rv)) p.getBytes("rv5", s_cfg.rv, sizeof(s_cfg.rv));
  if (p.getBytesLength("mc") == sizeof(s_cfg.m)) p.getBytes("mc", s_cfg.m, sizeof(s_cfg.m));
  uint8_t st[4];
  if (p.getBytesLength("st") == sizeof(st)) {
    p.getBytes("st", st, sizeof(st));
    s_st.heat = st[0];
    s_st.water = st[1];
    s_st.hot = st[2];
    s_st.temp = st[3] >= T_MIN && st[3] <= T_MAX ? st[3] : 20;
  }
  p.end();
}
void save_cfg() {
  Preferences p;
  if (!p.begin("sattrumac", false)) return;
  p.putBool("on", s_cfg.on);
  p.putBytes("pin3", s_cfg.pin, sizeof(s_cfg.pin));
  p.putBool("rl", s_cfg.rel_low);
  p.putBool("rs", s_cfg.restore);
  p.putBool("mo", s_cfg.m_own);
  p.putBytes("rv5", s_cfg.rv, sizeof(s_cfg.rv));
  p.putBytes("mc", s_cfg.m, sizeof(s_cfg.m));
  p.end();
}
void save_state() {   // nur bei Befehlen (Panel, Weboberflaeche) – kein Dauerschreiben
  uint8_t st[4] = {s_st.heat, s_st.water, s_st.hot, s_st.temp};
  Preferences p;
  if (!p.begin("sattrumac", false)) return;
  uint8_t old[4] = {0, 0, 0, 0};
  if (p.getBytesLength("st") != sizeof(old) || p.getBytes("st", old, sizeof(old)) != sizeof(old) || memcmp(old, st, sizeof(st)))
    p.putBytes("st", st, sizeof(st));
  p.end();
}

// ---------------------------------------------------------------- Widerstandskette
// Widerstand der Kette fuer eine Maske (Bit gesetzt = ueberbrueckt); fehlt der GPIO, bleibt der Widerstand drin
uint32_t ladder_r(const Cfg &c, uint8_t mask) {
  uint32_t r = 0;
  for (int i = 0; i < LADDER; i++)
    if (!(mask & (1 << i)) || c.pin[P_L0 + i] < 0) r += c.rv[i];
  return r;
}
// Messwert (X2-7/X2-5) fuer eine Temperatur: linear zwischen den Skalenstrichen
long meas_for(const Cfg &c, int t) {
  if (t <= MARK_C[0]) return c.m[0];
  for (int i = 1; i < MARKS; i++)
    if (t <= MARK_C[i])
      return c.m[i - 1] + ((long)c.m[i] - c.m[i - 1]) * (t - MARK_C[i - 1]) / (MARK_C[i] - MARK_C[i - 1]);
  return c.m[MARKS - 1];
}
uint8_t ladder_mask(const Cfg &c, int t) {
  long want = meas_for(c, t) - R7_OHM;
  if (want < 0) want = 0;
  uint8_t best = 0;
  long dbest = LONG_MAX;
  for (uint8_t m = 0; m < (1 << LADDER); m++) {
    long d = labs((long)ladder_r(c, m) - want);
    if (d < dbest) {
      dbest = d;
      best = m;
    }
  }
  return best;
}

// ---------------------------------------------------------------- Ausgaenge
// Pegel fuer "geschlossen/an" bzw. offen
int level(int i, bool closed) {
  if ((i == P_ON || i == P_WIN) && s_cfg.rel_low) return closed ? 0 : 1;
  return closed ? 1 : 0;
}
void out(int i, bool closed) {
  int p = s_cfg.pin[i];
  if (p >= 0) gpio_set_level((gpio_num_t)p, level(i, closed));
}

void apply() {
  if (!s_run) return;
  // Sollwert und Boiler zuerst, damit die Heizung beim Einschalten gleich die richtigen Werte sieht
  uint8_t mask = ladder_mask(s_cfg, s_st.temp);
  for (int i = 0; i < LADDER; i++) out(P_L0 + i, mask & (1 << i));
  s_mask = mask;
  out(P_BOIL, !s_st.hot);
  // Sommer = nur K1, Winter = K1 + K2 (wie S1A/S1B des Originalschalters), Aus = beide offen
  bool on = s_st.heat || s_st.water, win = s_st.heat;
  if (on && !s_out_on) s_on_ms = millis();
  if (!win && s_out_win) {   // Winter verlassen: erst K2 oeffnen
    out(P_WIN, false);
    s_out_win = false;
    if (on) delay(SWITCH_MS);
  }
  if (on != s_out_on) {
    out(P_ON, on);
    s_out_on = on;
  }
  if (win && !s_out_win) {
    if (s_out_on) delay(SWITCH_MS);
    out(P_WIN, true);
    s_out_win = true;
  }
}

void hw_stop() {
  if (s_run) {
    out(P_WIN, false);
    out(P_ON, false);
    for (int i = P_BOIL; i <= P_L4; i++) out(i, false);
  }
  for (int i = 0; i < P_N; i++) {
    if (s_run && s_cfg.pin[i] >= 0) gpio_reset_pin((gpio_num_t)s_cfg.pin[i]);
    s_used[i] = -1;
  }
  s_run = false;
  s_out_on = s_out_win = false;
  s_mask = 0;
  s_grn = s_yel = s_red = s_blink = false;
}

// Pins pruefen: vorhanden, gueltig, nicht doppelt; mit others auch gegen die anderen Module des Satelliten
String check(const Cfg &c, bool others) {
  for (int i = 0; i < P_N; i++) {
    int p = c.pin[i];
    if (p < 0) {
      if (PIN_NEED[i]) return String("Bitte den GPIO für „") + PIN_NAMES[i] + "“ eintragen";
      continue;
    }
    if (PIN_OUT[i] ? !GPIO_IS_VALID_OUTPUT_GPIO(p) : !GPIO_IS_VALID_GPIO(p))
      return "GPIO " + String(p) + (PIN_OUT[i] ? " gibt es nicht als Ausgang" : " gibt es nicht") + " (" + PIN_NAMES[i] + ")";
    for (int k = 0; k < i; k++)
      if (c.pin[k] == p) return "GPIO " + String(p) + " ist doppelt eingetragen: " + PIN_NAMES[k] + " und " + PIN_NAMES[i];
  }
  if (!others) return "";
  String err;
  s_self = true;
  for (int i = 0; i < P_N && err.isEmpty(); i++) {
    int p = c.pin[i];
    if (p < 0) continue;
    String o = sat_io_pin_owner(p);
    if (o.isEmpty() && sat_ir_uses(p)) o = "IR-Sender";
#if WITH_LIN
    if (o.isEmpty() && lin_uses(-1, p, -1)) o = "Heizung per Kabel (LIN / UART)";
    if (o.isEmpty() && cibus_uses(-1, p, -1)) o = "CI-BUS";
#endif
    if (o.isEmpty() && (g_sat.modes & SAT_M_RS485) && (p == g_sat.rs_rx || p == g_sat.rs_tx || p == g_sat.rs_de)) o = "RS485";
    if (!o.isEmpty()) err = "GPIO " + String(p) + " ist schon belegt: " + o + " (" + PIN_NAMES[i] + ")";
  }
  s_self = false;
  if (!err.isEmpty()) return err;
  sat_sens_for_pins([&](int p, const String &what, bool, bool) {
    for (int i = 0; i < P_N && err.isEmpty(); i++)
      if (p >= 0 && c.pin[i] == p) err = "GPIO " + String(p) + " ist schon belegt: " + what + " (" + PIN_NAMES[i] + ")";
  });
  return err;
}

void hw_start() {
  s_err = "";
  if (!s_cfg.on) return;
  String e = check(s_cfg, false);
  if (!e.isEmpty()) {
    s_err = e;
    return;
  }
  // Ausgaenge: erst den Ruhepegel setzen, dann auf Ausgang schalten – kein kurzes Anziehen der Relais beim Start
  for (int i = 0; i < P_N; i++) {
    int p = s_cfg.pin[i];
    if (p < 0) continue;
    gpio_reset_pin((gpio_num_t)p);
    if (PIN_OUT[i]) {
      int idle = level(i, false);
      gpio_set_level((gpio_num_t)p, idle);
      gpio_set_direction((gpio_num_t)p, GPIO_MODE_OUTPUT);
      gpio_set_level((gpio_num_t)p, idle);
    } else {
      gpio_set_direction((gpio_num_t)p, GPIO_MODE_INPUT);
      gpio_set_pull_mode((gpio_num_t)p, GPIO_PULLUP_ONLY);
    }
    s_used[i] = (int8_t)p;
  }
  s_run = true;
  s_out_on = s_out_win = false;
  s_win_ms = millis();
  apply();
}

void hint(const char *h) {
  s_hint = h;
  s_hint_ms = millis();
}

// Zustand als Text (Kachel, Weboberflaeche); err = Stoerung/Unterspannung/keine Spannung
std::string status_text(bool *err) {
  bool on = s_st.heat || s_st.water;
  bool no_volt = on && s_cfg.pin[P_GRN] >= 0 && !s_grn && millis() - s_on_ms > NO_VOLT_MS;
  *err = s_red || s_blink || no_volt;
  if (s_red) return "Störung (rote Lampe) – zum Zurücksetzen aus- und wieder einschalten";
  if (s_blink) return "Unterspannung (rote Lampe blinkt)";
  if (no_volt) return "Keine Spannung an X2-4 – kommt an X2-9/10 nichts von der Heizung?";
  if (s_hint && millis() - s_hint_ms < HINT_MS) return s_hint;
  if (s_yel) return "Boiler heizt auf";
  if (!on) return "Aus";
  return s_st.heat ? "Winterbetrieb" : "Sommerbetrieb (nur Boiler)";
}

// ---------------------------------------------------------------- Heizungskachel (heat_ext.h)
bool tc_get(TrumaHeatInfo &o) {
  Lock l;
  if (!s_run) return false;
  o = TrumaHeatInfo();
  o.key = TRUMAC_KEY;
  o.source = "Truma Trumatic C";
  o.connected = true;
  o.has = true;
  o.heat_on = s_st.heat;
  o.room_target = s_st.temp;
  bool on = s_st.heat || s_st.water;
  o.water = on ? (s_st.hot ? TW_HOT : TW_ECO) : TW_OFF;
  o.water_boost = false;
  o.water_hot = true;
  o.energy_style = HES_NONE;
  o.energy_writable = false;
  o.has_el = false;
  o.running = on && (s_cfg.pin[P_GRN] < 0 || s_grn);
  o.age_s = 0;
  bool err;
  o.status = status_text(&err);
  o.error = err ? 1 : 0;
  return true;
}
uint32_t tc_version() { return s_ver; }
void tc_set_heat(bool on, float t, uint8_t) {
  Lock l;
  // Skala des Drehknopfs: 5..30 °C in ganzen Grad
  if (!isnan(t)) s_st.temp = (uint8_t)constrain((int)lroundf(t), (int)T_MIN, (int)T_MAX);
  s_st.heat = on;
  apply();
  save_state();
  s_ver++;
}
void tc_set_water(TrumaWater w) {
  Lock l;
  if (w == TW_OFF) {
    s_st.water = false;
    if (s_st.heat) hint("Im Winterbetrieb heizt der Boiler immer mit – er geht aus, wenn die Heizung ausgeht");
  } else {
    s_st.water = true;
    s_st.hot = w >= TW_HOT;
  }
  apply();
  save_state();
  s_ver++;
}

const HeatExt TC_EXT = {TRUMAC_KEY, "Truma", "Kabel", tc_get, tc_version, tc_set_heat, tc_set_water, nullptr, nullptr, nullptr};
}  // namespace

void sat_trumac_begin() {
  {
    Lock l;
    load();
    if (!s_cfg.restore) {   // ab Werk: nach einem Neustart bleibt die Heizung aus
      s_st.heat = false;
      s_st.water = false;
    }
    hw_start();
  }
  heat_ext_add(&TC_EXT);   // liefert nur Daten, wenn das Modul eingeschaltet und bereit ist
}

void sat_trumac_loop() {
  uint32_t now = millis();
  if (now - s_tick < 10) return;
  s_tick = now;
  Lock l;
  if (!s_run) return;
  auto lit = [](int i) { return s_cfg.pin[i] >= 0 && gpio_get_level((gpio_num_t)s_cfg.pin[i]) == 0; };
  bool changed = false;
  if (lit(P_GRN)) s_grn_ms = now ? now : 1;
  if (lit(P_YEL)) s_yel_ms = now ? now : 1;
  bool g = s_grn_ms && now - s_grn_ms < LAMP_HOLD_MS, y = s_yel_ms && now - s_yel_ms < LAMP_HOLD_MS;
  if (g != s_grn || y != s_yel) {
    s_grn = g;
    s_yel = y;
    changed = true;
  }
  bool r = lit(P_RED);
  if (r != s_red_last) {
    s_red_last = r;
    if (s_red_edges < 255) s_red_edges++;
  }
  if (now - s_win_ms >= RED_WINDOW_MS) {
    s_win_ms = now;
    bool bl = s_red_edges >= 3, st = !bl && r;
    s_red_edges = 0;
    if (bl != s_blink || st != s_red) {
      s_blink = bl;
      s_red = st;
      changed = true;
    }
  }
  if (changed) s_ver++;
}

void sat_trumac_json(JsonObject o) {
  Lock l;
  o["on"] = s_cfg.on;
  JsonArray pa = o["pin"].to<JsonArray>();
  for (int8_t p : s_cfg.pin) pa.add(p);
  o["rl"] = s_cfg.rel_low;
  o["rs"] = s_cfg.restore;
  o["mo"] = s_cfg.m_own;
  JsonArray va = o["rv"].to<JsonArray>();
  for (uint16_t r : s_cfg.rv) va.add(r);
  JsonArray ma = o["m"].to<JsonArray>();
  for (uint16_t r : s_cfg.m) ma.add(r);
  o["r7"] = R7_OHM;
  JsonArray ka = o["mk"].to<JsonArray>();
  for (uint8_t t : MARK_C) ka.add(t);
  // erreichbarer Messwert je Skalenstrich mit der aktuellen Kette (Kontrolle in der Weboberflaeche)
  JsonArray ga = o["got"].to<JsonArray>();
  for (uint8_t t : MARK_C) ga.add(ladder_r(s_cfg, ladder_mask(s_cfg, t)) + R7_OHM);
#if CONFIG_IDF_TARGET_ESP32C3
  JsonArray da = o["def"].to<JsonArray>();
  for (int8_t p : C3_PINS) da.add(p);
#endif
  o["run"] = s_run;
  o["err"] = s_err;
  if (!s_run) return;
  JsonObject st = o["st"].to<JsonObject>();
  st["heat"] = s_st.heat;
  st["water"] = s_st.water;
  st["hot"] = s_st.hot;
  st["temp"] = s_st.temp;
  st["k1"] = s_out_on;
  st["k2"] = s_out_win;
  st["mask"] = s_mask;
  st["grn"] = s_grn;
  st["yel"] = s_yel;
  st["red"] = s_red;
  st["blink"] = s_blink;
  bool err;
  st["status"] = status_text(&err);
}

String sat_trumac_set(JsonObjectConst d) {
  // Ausprobieren von der Weboberflaeche: {"op":"off"|"summer"|"winter"|"eco"|"hot"|"temp","v":°C}
  if (d["op"].is<const char *>()) {
    String op = d["op"].as<const char *>();
    Lock l;
    if (!s_run) return "Erst einschalten und speichern";
    if (op == "off") {
      s_st.heat = false;
      s_st.water = false;
    } else if (op == "summer") {
      s_st.heat = false;
      s_st.water = true;
    } else if (op == "winter") {
      s_st.heat = true;
    } else if (op == "eco" || op == "hot") {
      s_st.hot = op == "hot";
    } else if (op == "temp") {
      int v = d["v"] | 0;
      if (v < T_MIN || v > T_MAX) return "Temperatur 5 bis 30 °C";
      s_st.temp = v;
    } else {
      return "Unbekannter Befehl";
    }
    apply();
    save_state();
    s_ver++;
    return "";
  }
  Cfg n;
  {
    Lock l;
    n = s_cfg;
  }
  if (d["on"].is<bool>()) n.on = d["on"].as<bool>();
  if (d["pin"].is<JsonArrayConst>()) {
    JsonArrayConst a = d["pin"].as<JsonArrayConst>();
    for (int i = 0; i < P_N; i++) n.pin[i] = i < (int)a.size() && a[i].is<int>() ? (int8_t)constrain(a[i].as<int>(), -1, 48) : -1;
  }
  if (d["rl"].is<bool>()) n.rel_low = d["rl"].as<bool>();
  if (d["rs"].is<bool>()) n.restore = d["rs"].as<bool>();
  if (d["rv"].is<JsonArrayConst>()) {
    JsonArrayConst a = d["rv"].as<JsonArrayConst>();
    if (a.size() != LADDER) return "Bitte alle 5 Widerstände der Kette eintragen";
    for (int i = 0; i < LADDER; i++) {
      int v = a[i] | -1;
      if (v < 0 || v > 20000) return "R1" + String(i + 1) + ": Widerstand in Ohm (0 bis 20000)";
      n.rv[i] = (uint16_t)v;
    }
  }
  if (d["m"].is<JsonArrayConst>()) {
    JsonArrayConst a = d["m"].as<JsonArrayConst>();
    if (a.size() != MARKS) return "Bitte für alle 6 Skalenstriche einen Messwert eintragen";
    bool chg = false;
    for (int i = 0; i < MARKS; i++) {
      int v = a[i] | -1;
      if (v < 0 || v > 65000) return String(MARK_C[i]) + " °C: Messwert in Ohm (0 bis 65000)";
      if (n.m[i] != (uint16_t)v) chg = true;
      n.m[i] = (uint16_t)v;
    }
    if (chg) n.m_own = true;
  }
  if (n.on) {
    String e = check(n, true);
    if (!e.isEmpty()) return e;
  }
  Lock l;
  hw_stop();
  s_cfg = n;
  save_cfg();
  hw_start();
  s_ver++;
  return s_err;
}

String sat_trumac_owner(int pin) {
  if (pin < 0 || s_self) return "";
  for (int i = 0; i < P_N; i++)
    if (s_used[i] == pin) return String("Trumatic C (") + PIN_NAMES[i] + ")";
  return "";
}
#endif
