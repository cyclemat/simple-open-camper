// Victron-Uebersicht als ganze Seite (Seiten-Art "gx" im Layout; Webeditor: Seite -> "Victron-Übersicht").
// Aufbau wie Victron GUI v2, eigene Umsetzung im Simple-Open-Camper-Design (kein Victron-Code). Untere Leiste:
//   Kurzinfo     Ring mit Ladestand, Erzeuger links, Verbraucher rechts, Fuellstaende kurz
//   Uebersicht   AC-Eingang · Wechselrichter/Lader · AC-Verbraucher / Solar · Batterie · DC-Verbraucher mit Energiefluss
//   Fuellstaende Tanks (Fuellung von unten in der Farbe des Inhalts) und Temperatursensoren – GX und Sensoren am Panel,
//                einzelne im Webeditor abwaehlbar (Page::hide)
//   Meldungen, Einstellungen: folgen (Platzhalter)
// Werte vom Cerbo GX (cerbo.cpp), ohne GX aus den Bluetooth-Geraeten (Instant Readout, Akkus/Sensoren aus bms.cpp) und
// den Gas-Sensoren. Antippen eines Kastens oeffnet sein Detailfenster (dort Limit und Schalter wie bei den Kacheln).
// Speicher: nur die LVGL-Objekte der gerade gezeigten Unterseite; kein Puffer, kein eigener Task.
#include "ui_gxov.h"
#if WITH_GXOV
#include "ui_internal.h"
#include "theme.h"
#include "../victron.h"
#include "../cerbo.h"
#include "../bms.h"
#include "../gxmenu/gx_menu_data.h"   // Einstellungsmenue, erzeugt von tools/gen_gx_menu.py aus Victron GUI v2
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <algorithm>
#include <functional>
#include <new>
#include <ArduinoJson.h>
#include "esp_heap_caps.h"

// ---------------------------------------------------------------- Fuellstaende sammeln (auch fuer den Webserver)
static bool vic_fresh(const VictronInfo &v) { return v.has && v.age_s <= 120; }   // age_s -1 = unbekannt

static uint32_t fluid_color(int f, uint8_t &icon, bool &waste) {
  icon = 0;
  waste = false;
  switch (f) {
    case 1: case 11: return 0x3C8DFF;                          // Frisch-/Rohwasser
    case 2: icon = 3; waste = true; return 0x9AA4AF;           // Grauwasser
    case 5: icon = 3; waste = true; return 0x8C7A62;           // Schwarzwasser
    case 0: case 6: case 7: icon = 2; return 0xD4B44A;         // Kraftstoff, Benzin, Diesel
    case 8: case 9: icon = 1; return 0xF3A43B;                 // Fluessiggas, LNG
    case 3: return 0x5BD38A;                                   // Livewell
    case 4: case 10: icon = 2; return 0x8C7A62;                // Oel, Hydraulikoel
    default: return 0x3C8DFF;
  }
}

std::vector<GxLevel> gxov_levels() {
  std::vector<GxLevel> r;
#if WITH_CERBO
  for (auto &t : cerbo_tanks()) {
    GxLevel l;
    l.key = "gx:tank" + std::to_string(t.inst);
    l.name = t.name;
    l.src = "Cerbo GX";
    l.pct = t.level;
    l.color = fluid_color(t.fluid, l.icon, l.waste);
    if (!isnan(t.remaining_l) && !isnan(t.capacity_l) && t.capacity_l > 0)
      l.amount = ui_num(t.remaining_l, 0, "l") + " " + tr("von") + " " + ui_num(t.capacity_l, 0, "l");
    r.push_back(l);
  }
#endif
  for (auto &g : ui_gas_list()) {   // Truma LevelControl, Mopeka (auch ueber Satelliten)
    if (!g.has) continue;
    GxLevel l;
    l.key = g.key;
    l.name = !g.name.empty() ? g.name : tr(g.water ? "Tank" : "Gasflasche");
    l.src = g.source;
    l.pct = g.percent;
    l.amount = g.amount;
    l.color = g.water ? 0x3C8DFF : 0xF3A43B;
    l.icon = g.water ? 0 : 1;
    r.push_back(l);
  }
  std::vector<VictronInfo> all = victron_list();
#if WITH_BMS
  for (auto &b : bms_list()) {
    VictronInfo v;
    if (victron_from_bms(b, v)) all.push_back(v);
  }
#endif
  std::vector<GxLevel> temps;
  for (auto &v : all) {
    if (!vic_fresh(v)) continue;
    if (v.kind == VIC_TANK) {   // Tankmodul mit bis zu 4 Kanaelen
      int n = 0;
      for (int c = 0; c < 4; c++) n += v.tank_pct[c] >= 0;
      for (int c = 0; c < 4; c++) {
        if (v.tank_pct[c] < 0) continue;
        GxLevel l;
        l.key = v.key + "#" + std::to_string(c + 1);
        l.name = v.tank_names == 1 ? std::string(tr(vic_tank_name(1, c))) : n > 1 ? v.name + " " + std::to_string(c + 1) : v.name;
        l.src = tr("Bluetooth");
        l.pct = v.tank_pct[c];
        // AquaMeter: Inhalt in Litern ("63,4 von 100 l") steht als Notiz am Geraet – nur uebernehmen, wenn es
        // wirklich eine Mengenangabe ist (beginnt mit einer Ziffer), nicht bei Statustexten anderer Tankmodule
        if (n == 1 && v.tank_names != 1 && !v.note.empty() && v.note[0] >= '0' && v.note[0] <= '9') l.amount = v.note;
        r.push_back(l);
      }
    } else if (v.kind == VIC_CLIMATE && !isnan(v.aux)) {
      GxLevel l;
      l.key = v.key;
      l.name = v.name;
      l.src = tr("Bluetooth");
      l.tank = false;
      l.icon = 4;
      l.temp = v.aux;
      l.hum = v.hum;
      temps.push_back(l);
    }
  }
#if WITH_CERBO
  for (auto &t : cerbo_temps()) {
    GxLevel l;
    l.key = "gx:temp" + std::to_string(t.inst);
    l.name = t.name;
    l.src = "Cerbo GX";
    l.tank = false;
    l.icon = 4;
    l.temp = t.t;
    l.hum = t.hum;
    r.push_back(l);
  }
#endif
  r.insert(r.end(), temps.begin(), temps.end());
  return r;
}

std::string gxov_level_value(const GxLevel &l) {
  return l.tank ? ui_num(l.pct, 0, "%") : ui_num(l.temp, 1, "°C");
}

namespace {

enum { V_BRIEF, V_OVERVIEW, V_LEVELS, V_NOTES, V_SETTINGS, V_N };
enum { B_GRID, B_MULTI, B_ACLOAD, B_SOLAR, B_BATT, B_DC, B_DCSRC, B_N };   // B_DCSRC: DC-Lader (Orion, Lichtmaschine, DC-Generator)
enum { L_GRID, L_ACLOAD, L_BATT, L_SOLAR, L_DC, L_DCSRC, L_N };
const int ROWS = 3;          // Zeilen fuer einzelne Solarregler / DC-DC-Lader
const int DOT = 8, TRACK = 3;
// Masse sind fuer 1024 x 600 gebaut. Kleinere eckige Panels (800 x 480: Waveshare 4.3B, CrowPanel Advanced 5")
// rechnen sie gleichmaessig herunter – Breite und Hoehe schrumpfen dort fast gleich (0,78) – und nehmen fuer grosse
// Werte eine Schriftstufe kleiner. Bei 1024 x 600 aendert GS nichts.
#if UI_PORTRAIT   // Hochkant (600 x 1024): Masse wie im Querformat (Kaesten sind fast gleich breit), eigene Anordnung
#define GS(v) (v)
const bool SMALL = false;
#else
#define GS(v) ((v) * LCD_H_RES / 1024)
const bool SMALL = LCD_H_RES < 1024;
#endif
// Nur der P4-Build mit 800 x 480 (CrowPanel Advanced 5"): die 800x480-Feinanpassungen (PR #31/#34) gelten
// AUSSCHLIESSLICH hier. Die S3-800-Panels (Waveshare 4.3B / 7", CrowPanel Advance 7" S3) bleiben unveraendert –
// dort zuerst das interne RAM-Problem loesen. SMALL (= alle 800x480) bleibt fuer das bestehende Verhalten.
#if defined(BOARD_P4) && BOARD_P4
const bool P4S = SMALL;
#else
const bool P4S = false;
#endif
#define F_VALUE (SMALL ? F_TITLE : F_BIG)
const int NAV_H = GS(64);
const int VH = UI_CONTENT_H - NAV_H;   // Hoehe einer Unterseite (480 bei 1024 x 600)

// Uebersicht: drei Spalten, zwei Reihen, Leitungen in den Luecken
const int M = GS(16), GAP = GS(76), TOP_H = GS(150), ROW_GAP = GS(44);
const int BW = (LCD_H_RES - 2 * M - 2 * GAP) / 3;
const int BY = M + TOP_H + ROW_GAP;
const int BH = VH - BY - M;
inline int col_x(int c) { return M + c * (BW + GAP); }

struct Box {
  lv_obj_t *obj = nullptr, *title = nullptr, *value = nullptr, *sub1 = nullptr, *sub2 = nullptr;
  lv_obj_t *pill = nullptr, *pill_lbl = nullptr, *fill = nullptr;
  lv_obj_t *stat[3] = {}, *cap[3] = {};
  lv_obj_t *row_n[ROWS] = {}, *row_v[ROWS] = {};
  std::string row_key[ROWS];   // Detailfenster der einzelnen Zeile (Solarregler, Orion)
  std::string key;   // Detailfenster beim Antippen ("" = keins)
  int w = 0, h = 0;  // Groesse des Kastens
};
struct Line {
  lv_obj_t *track = nullptr;
  lv_obj_t *dot[3] = {};
  int ndot = 0, len = 0, dir = 2;   // dir: 0 steht, 1 vorwaerts (rechts/unten), -1 rueckwaerts; 2 = noch nie gesetzt
  bool vertical = false;
  bool inv = false;   // Fluss andersherum zeichnen (Hochkant: Leitung zeigt nach oben)
  lv_color_t color;
};
// Kurzinfo: Karte mit Wert und Balken
struct Card {
  lv_obj_t *obj = nullptr, *title = nullptr, *side = nullptr, *value = nullptr, *bar = nullptr, *sub = nullptr;
  std::string key;
};
struct Chip {
  lv_obj_t *obj = nullptr, *name = nullptr, *value = nullptr, *bar = nullptr, *sub = nullptr;
};
// Fuellstaende: Kachel je Tank/Sensor
struct LvTile {
  lv_obj_t *fill = nullptr, *value = nullptr, *amount = nullptr;
  std::string key;   // zum Antippen: oeffnet das Fenster des Geraets
};

// Werte fuer alle Unterseiten
struct Data {
  VictronInfo v[B_N];
  bool ok[B_N] = {};
  std::vector<VictronInfo> mppt, dcdc;
};

// Grosse feste Datensaetze (Data, Kaesten) nicht ins .bss, sondern einmalig beim ersten Gebrauch anlegen: PSRAM,
// wenn vorhanden, sonst interner RAM (ein Aufruf wie in psram_alloc.h). Bleibt bis zum Neustart – wird nie freigegeben.
template <class T> T *ps_new(size_t n = 1) {
  void *p = heap_caps_malloc_prefer(n * sizeof(T), 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
  if (!p) std::__throw_bad_alloc();   // wie operator new
  T *t = static_cast<T *>(p);
  for (size_t i = 0; i < n; i++) new (t + i) T();   // genullt und konstruiert wie ein statisches Objekt
  return t;
}

// Leistung einer Zeile: Solarregler PV-Leistung, DC-DC-Lader (Orion) Ausgangsleistung
float row_w(const VictronInfo &v) {
  if (v.kind == VIC_SOLAR) return v.pv_w;
  if (!isnan(v.power_w) && v.power_w != 0) return v.power_w;
  return !isnan(v.bat_v) && !isnan(v.bat_i) ? v.bat_v * v.bat_i : NAN;
}

int s_view = V_OVERVIEW;   // bleibt ueber Seitenwechsel erhalten (nur RAM)
std::vector<std::string> s_hide;
lv_obj_t *s_root = nullptr, *s_area = nullptr, *s_hint = nullptr;
lv_obj_t *s_nav[V_N] = {}, *s_nav_mark[V_N] = {};
Box *s_box = nullptr;   // B_N Kaesten, erst beim ersten Gebrauch angelegt (boxes(), nur UI-Task)
Box *boxes() {
  if (!s_box) s_box = ps_new<Box>(B_N);
  return s_box;
}
Line s_line[L_N];
lv_obj_t *s_ring = nullptr, *s_r_title = nullptr, *s_r_soc = nullptr, *s_r_state = nullptr, *s_r_line = nullptr,
         *s_r_remain = nullptr;
Card s_card[4];
Chip s_chip[4];
std::vector<LvTile> s_lv;
std::string s_lv_sig;
uint32_t s_last = 0;
float s_peak[4] = {100, 100, 300, 100};   // Kurzinfo-Balken: hoechster Wert seit dem Start (Solar, Netz, AC, DC)

bool fresh(const VictronInfo &v) { return vic_fresh(v); }

void set_txt(lv_obj_t *l, const std::string &s) {
  if (!l) return;
  const char *c = lv_label_get_text(l);
  if (c && s == c) return;
  ui_label_set(l, s.c_str());   // ohne tr(): Zahlen und Geraetenamen
}

std::string signed_num(float v, int dec, const char *unit) {
  std::string s = ui_num(v, dec, unit);
  if (!isnan(v) && v * powf(10, dec) >= 0.5f) s = "+" + s;
  return s;
}

std::string va_text(float v, float a) {
  std::string s;
  if (!isnan(v) && v > 0) s = ui_num(v, v >= 100 ? 0 : 2, "V");
  if (!isnan(a)) s += (s.empty() ? "" : " · ") + ui_num(fabsf(a), 1, "A");
  return s;
}

std::string remaining_text(int min) {
  if (min <= 0) return "";   // GX meldet 0 bzw. nichts, solange die Restzeit unbekannt ist
  char b[48];
  if (min >= 14400) return tr("Restzeit über 10 Tage");
  if (min >= 1440) snprintf(b, sizeof(b), "%s %d d %d h", tr("Restzeit"), min / 1440, min / 60 % 24);
  else snprintf(b, sizeof(b), "%s %d h %02d min", tr("Restzeit"), min / 60, min % 60);
  return b;
}

const char *mode_text(const VictronInfo &v) {
  if (v.mode < 0) return nullptr;
  if (v.mode_set == 2) return v.mode == 5 ? "ECO" : v.mode == 4 ? "Aus" : v.mode == 2 ? "Ein" : "–";
  if (v.mode_set == 1) return v.mode == 4 ? "Aus" : "Ein";
  switch (v.mode) {
    case 1: return "Nur Laden";
    case 2: return "Nur Wechselrichter";
    case 3: return "Ein";
    case 4: return "Aus";
    default: return "–";
  }
}

const char *source_text(int s) {
  switch (s) {
    case 1: return "Netz";
    case 2: return "Generator";
    case 3: return "Landstrom";
    default: return "AC-Eingang";
  }
}

float bat_power(const VictronInfo &v) {
  return !isnan(v.power_w) ? v.power_w : (!isnan(v.bat_v) && !isnan(v.bat_i) ? v.bat_v * v.bat_i : NAN);
}

int sign_of(float v, float dead) { return isnan(v) ? 0 : v > dead ? 1 : v < -dead ? -1 : 0; }

bool grid_connected(const Data &d) {
  const VictronInfo &v = d.v[B_GRID];
  return d.ok[B_GRID] && (v.ac_connected == 1 || (v.ac_connected < 0 && !isnan(v.ac_w) && fabsf(v.ac_w) > 10));
}

void collect(Data &d) {
  std::vector<VictronInfo> all;
#if WITH_CERBO
  if (cerbo_configured()) {
    auto c = cerbo_list();
    all.insert(all.end(), c.begin(), c.end());
  }
#endif
  {
    auto b = victron_list();
    all.insert(all.end(), b.begin(), b.end());
  }
#if WITH_BMS
  for (auto &x : bms_list()) {
    VictronInfo v;
    if (victron_from_bms(x, v)) all.push_back(v);
  }
#endif
  auto take = [&](int box, const VictronInfo &v) {
    if (!d.ok[box] && fresh(v)) {
      d.v[box] = v;
      d.ok[box] = true;
    }
  };
  // 1. Cerbo GX (Systemwerte wie in GUI v2)
  for (auto &v : all) {
    if (v.key == "cerbo:grid") take(B_GRID, v);
    else if (v.key == "cerbo:charger") take(B_MULTI, v);
    else if (v.key == "cerbo:inverter") take(B_ACLOAD, v);
    else if (v.key == "cerbo:solar") take(B_SOLAR, v);
    else if (v.key == "cerbo:battery") take(B_BATT, v);
    else if (v.key == "cerbo:dc") take(B_DC, v);
  }
  // 2. einzelne Geraete: am GX (mppt<n>, dcdc<n>) bzw. per Bluetooth; fehlende Kaesten damit fuellen
  std::vector<VictronInfo> gx_sol, ble_sol, gx_dcdc, ble_dcdc;
  for (auto &v : all) {
    if (!fresh(v)) continue;
    bool gx = cerbo_is_key(v.key);
    // SolarSense 750 misst nur (geschaetzte Leistung) – nicht zu den Solarreglern zaehlen
    if (v.kind == VIC_SOLAR && v.key != "cerbo:solar" && !victron_is_solarsense(v)) (gx ? gx_sol : ble_sol).push_back(v);
    if (v.kind == VIC_DCDC) (gx ? gx_dcdc : ble_dcdc).push_back(v);
    if (gx) continue;
    if ((v.kind == VIC_SHUNT && !victron_is_sense(v)) || v.kind == VIC_LITHIUM) take(B_BATT, v);
    if (v.kind == VIC_INVERTER) {
      take(B_MULTI, v);
      take(B_ACLOAD, v);
    }
    if (v.kind == VIC_CHARGER) take(B_MULTI, v);
  }
  bool gx_solar = d.ok[B_SOLAR];
  d.mppt = gx_solar ? gx_sol : ble_sol;
  d.dcdc = !gx_dcdc.empty() ? gx_dcdc : ble_dcdc;
  if (!gx_solar && !ble_sol.empty()) {   // ohne GX: Summe der Solarregler
    VictronInfo s = ble_sol[0];
    if (ble_sol.size() > 1) {
      s.key.clear();
      s.pv_w = 0;
      s.yield_kwh = 0;
      for (auto &x : ble_sol) {
        if (!isnan(x.pv_w)) s.pv_w += x.pv_w;
        if (!isnan(x.yield_kwh)) s.yield_kwh += x.yield_kwh;
      }
    }
    d.v[B_SOLAR] = s;
    d.ok[B_SOLAR] = true;
  }
}

// Quelle ("Cerbo GX", "Bluetooth") nur zeigen, wenn es verschiedene gibt – sonst steht ueberall dasselbe.
// Nur im P4-800x480-Build (P4S); sonst bleibt die Quellenzeile unveraendert.
void hide_same_src(std::vector<GxLevel> &v) {
  if (!P4S) return;
  for (auto &l : v)
    if (l.src != v.front().src) return;
  for (auto &l : v) l.src.clear();
}

std::vector<GxLevel> visible_levels() {
  std::vector<GxLevel> r;
  for (auto &l : gxov_levels())
    if (std::find(s_hide.begin(), s_hide.end(), l.key) == s_hide.end()) r.push_back(l);
  hide_same_src(r);
  return r;
}

const char *level_icon(const GxLevel &l) {
  switch (l.icon) {
    case 1: return ICON_GAS;
    case 2: return ICON_FUEL;
    case 3: return ICON_TOILET;
    case 4: return ICON_THERMO;
    default: return ICON_DROP;
  }
}

// ---------------------------------------------------------------- Bausteine
lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, lv_color_t c, int x, int y, int w) {
  lv_obj_t *l = ui_label(p, "", f, c);
  lv_obj_set_pos(l, x, y);
  if (w > 0) {
    lv_obj_set_width(l, w);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  }
  return l;
}

// Wie mk_label, aber mit fester Hoehe. LONG_DOT kuerzt erst, wenn die Hoehe begrenzt ist – ohne feste Hoehe bricht ein
// zu langer Text um und liegt ueber der Zeile darunter. Nur im P4-800x480-Build (P4S), sonst exakt wie mk_label.
lv_obj_t *mk_line(lv_obj_t *p, const lv_font_t *f, lv_color_t c, int x, int y, int w, int lines = 1) {
  lv_obj_t *l = mk_label(p, f, c, x, y, w);
  if (!P4S) return l;
  lv_obj_set_style_text_line_space(l, 0, 0);
  lv_obj_set_height(l, lines * lv_font_get_line_height(f));
  return l;
}

int text_w(const std::string &s, const lv_font_t *f) {
  lv_point_t z;
  lv_txt_get_size(&z, s.c_str(), f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return z.x;
}

// Name in eine Zeile: zeichenweise mit "…" kuerzen. LONG_DOT bricht zuerst am Leerzeichen um, von
// "NIVI TempKuehlschrank" und "NIVI TempInnen" bliebe sonst beide Male nur "NIVI...". Nur im P4-800x480-Build.
std::string fit_line(std::string s, const lv_font_t *f, int w) {
  if (!P4S || text_w(s, f) <= w) return s;
  while (!s.empty()) {
    while (!s.empty() && ((uint8_t)s.back() & 0xC0) == 0x80) s.pop_back();   // UTF-8: ganzes Zeichen entfernen
    if (!s.empty()) s.pop_back();
    if (text_w(s + "…", f) <= w) break;
  }
  return s + "…";
}

// "65 % Luftfeuchte"; passt das nicht in w, nur "65 %" (sonst stuende dort "65 % Luftfeu…"). Nur im P4-800x480-Build.
std::string hum_text(float hum, int w) {
  std::string v = ui_num(hum, 0, "%"), l = v + " " + tr("Luftfeuchte");
  return !P4S || text_w(l, F_SMALL) <= w ? l : v;
}

lv_obj_t *mk_panel(lv_obj_t *p, int x, int y, int w, int h, int radius) {
  lv_obj_t *o = lv_obj_create(p);
  ui_plain(o);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, C_TILE, 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_border_color(o, C_TILE_LINE, 0);
  lv_obj_set_style_clip_corner(o, true, 0);
  return o;
}

void make_clickable(lv_obj_t *o, lv_event_cb_t cb, void *ud) {
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_outline_color(o, lv_color_white(), 0);
  lv_obj_set_style_outline_pad(o, 2, 0);
  lv_obj_set_style_outline_width(o, 3, LV_STATE_PRESSED);
  lv_obj_set_style_outline_opa(o, LV_OPA_40, LV_STATE_PRESSED);
  lv_obj_add_event_cb(o, cb, LV_EVENT_SHORT_CLICKED, ud);
}

// Balken: Spur mit farbiger Fuellung (Kind) – Breite per bar_set
lv_obj_t *mk_bar(lv_obj_t *p, int x, int y, int w, int h, lv_color_t c) {
  lv_obj_t *t = lv_obj_create(p);
  ui_plain(t);
  lv_obj_clear_flag(t, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(t, x, y);
  lv_obj_set_size(t, w, h);
  lv_obj_set_style_radius(t, h / 2, 0);
  lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(t, C_LINE, 0);
  lv_obj_set_style_clip_corner(t, true, 0);
  lv_obj_t *f = lv_obj_create(t);
  ui_plain(f);
  lv_obj_clear_flag(f, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(f, 0, h);
  lv_obj_set_style_bg_opa(f, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(f, c, 0);
  return t;
}

void bar_set(lv_obj_t *bar, float frac, lv_color_t c) {
  if (!bar) return;
  lv_obj_t *f = lv_obj_get_child(bar, 0);
  if (!f) return;
  if (isnan(frac) || frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  lv_obj_set_width(f, (int)(lv_obj_get_width(bar) * frac));
  lv_obj_set_style_bg_color(f, c, 0);
}

void dim(lv_obj_t *o, bool d) {
  if (o) lv_obj_set_style_opa(o, d ? LV_OPA_50 : LV_OPA_COVER, 0);
}

// ---------------------------------------------------------------- Uebersicht: Leitungen
void dot_exec(void *var, int32_t v) {
  lv_obj_t *o = (lv_obj_t *)var;
  intptr_t ud = (intptr_t)lv_obj_get_user_data(o);
  Line &l = s_line[ud >> 4];
  int i = ud & 15, span = l.len - DOT;
  if (span <= 0 || l.ndot <= 0) return;
  int p = (int)((v + i * 1000 / l.ndot) % 1000) * span / 1000;
  if (l.dir < 0) p = span - p;
  if (l.vertical) lv_obj_set_y(o, p);
  else lv_obj_set_x(o, p);
}

void line_make(int idx, int x, int y, int len, bool vertical, int ndot, lv_color_t color) {
  Line &l = s_line[idx];
  l = Line();
  l.len = len;
  l.vertical = vertical;
  l.ndot = ndot;
  l.color = color;
  l.track = lv_obj_create(s_area);
  ui_plain(l.track);
  lv_obj_clear_flag(l.track, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(l.track, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
  lv_obj_set_pos(l.track, x, y);
  lv_obj_set_size(l.track, vertical ? TRACK : len, vertical ? len : TRACK);
  lv_obj_set_style_radius(l.track, 2, 0);
  lv_obj_set_style_bg_opa(l.track, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(l.track, C_LINE, 0);
  for (int i = 0; i < ndot; i++) {
    lv_obj_t *d = lv_obj_create(l.track);
    ui_plain(d);
    lv_obj_clear_flag(d, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(d, DOT, DOT);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(d, color, 0);
    lv_obj_set_pos(d, vertical ? -(DOT - TRACK) / 2 : 0, vertical ? 0 : -(DOT - TRACK) / 2);
    lv_obj_set_user_data(d, (void *)(intptr_t)((idx << 4) | i));
    lv_obj_add_flag(d, LV_OBJ_FLAG_HIDDEN);
    l.dot[i] = d;
  }
}

void line_flow(int idx, int dir) {
  Line &l = s_line[idx];
  if (l.inv) dir = -dir;
  if (!l.track || dir == l.dir) return;
  l.dir = dir;
  lv_obj_set_style_bg_color(l.track, dir ? lv_color_mix(l.color, C_BG, LV_OPA_40) : C_LINE, 0);
  for (int i = 0; i < l.ndot; i++) {
    lv_anim_del(l.dot[i], dot_exec);
    if (!dir) {
      lv_obj_add_flag(l.dot[i], LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_clear_flag(l.dot[i], LV_OBJ_FLAG_HIDDEN);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, l.dot[i]);
    lv_anim_set_exec_cb(&a, dot_exec);
    lv_anim_set_values(&a, 0, 999);
    lv_anim_set_time(&a, l.vertical ? 1400 : 1800);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
  }
}

// Fuellstand-Kachel angetippt: Fenster des Geraets oeffnen (wie die normale Kachel). Nutzdaten = Index in s_lv.
// Tanks und Fuehler des Cerbo GX ("gx:…") haben kein eigenes Fenster.
void level_open_cb(lv_event_t *e) {
  size_t i = (size_t)(intptr_t)lv_event_get_user_data(e);
  if (i >= s_lv.size()) return;
  std::string key = s_lv[i].key;
  key = key.substr(0, key.find('#'));   // Tankmodul: "<schluessel>#<kanal>"
  if (key.empty() || key.rfind("gx:", 0) == 0) return;
  if (ui_scale_is_key(key)) ui_scale_open(key);
  else if (ui_water_is_key(key)) ui_water_open(key);   // AquaMeter, Tank am Durchflusszaehler
  else if (ui_gas_is_key(key)) ui_gas_open(key);
  else if (victron_is_key(key)) ui_vic_open(key);
}

// ---------------------------------------------------------------- Uebersicht: Kaesten
void open_key_cb(lv_event_t *e) {
  const std::string *k = (const std::string *)lv_event_get_user_data(e);
  if (k && !k->empty()) ui_vic_open(*k);
}

Box &box_make_at(int i, int x, int y, int w, int h, const char *icon, lv_color_t icol, const char *title) {
  Box &b = boxes()[i];
  b = Box();
  b.w = w;
  b.h = h;
  b.obj = mk_panel(s_area, x, y, w, h, 18);
  make_clickable(b.obj, open_key_cb, &b.key);
  if (i == B_BATT) {   // Fuellstand als Flaeche von unten (hinter allem anderen)
    b.fill = lv_obj_create(b.obj);
    ui_plain(b.fill);
    lv_obj_clear_flag(b.fill, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(b.fill, w, 0);
    lv_obj_align(b.fill, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_opa(b.fill, LV_OPA_20, 0);
    lv_obj_set_style_bg_color(b.fill, C_GREEN, 0);
  }
  lv_obj_t *ic = ui_icon(b.obj, icon, F_ICON_S, icol);
  lv_obj_set_pos(ic, GS(14), GS(12));
  b.title = mk_line(b.obj, F_SMALL, C_TEXT2, GS(48), GS(16), w - GS(62));
  lv_label_set_text(b.title, title);
  const lv_font_t *fv = i == B_MULTI ? (SMALL ? F_BODY : F_TITLE) : F_VALUE;
  b.value = mk_line(b.obj, fv, C_TEXT, GS(14), i == B_MULTI ? GS(44) : GS(38), w - GS(28));
  b.sub1 = mk_line(b.obj, i == B_BATT ? F_BODY : F_SMALL, C_TEXT2, GS(14), i == B_BATT ? GS(90) : GS(86), w - GS(28));
  b.sub2 = mk_line(b.obj, F_SMALL, C_TEXT2, GS(14), h - GS(32),
                    (i == B_GRID || i == B_MULTI) ? w - GS(150) : w - GS(28));
  return b;
}

Box &box_make(int i, int col, bool bottom, const char *icon, lv_color_t icol, const char *title, int y = -1, int hh = -1) {
  return box_make_at(i, col_x(col), y >= 0 ? y : bottom ? BY : M, BW, hh > 0 ? hh : bottom ? BH : TOP_H, icon, icol, title);
}

void pill_make(Box &b) {
  b.pill = lv_obj_create(b.obj);
  ui_plain(b.pill);
  lv_obj_clear_flag(b.pill, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(b.pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_radius(b.pill, 20, 0);
  lv_obj_set_style_bg_opa(b.pill, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b.pill, C_FIELD, 0);
  lv_obj_set_style_pad_hor(b.pill, 16, 0);
  lv_obj_set_style_pad_ver(b.pill, 8, 0);
  b.pill_lbl = ui_label(b.pill, "", SMALL ? F_SMALL : F_BODY, C_TEXT);
  if (SMALL) lv_obj_set_style_pad_ver(b.pill, 6, 0);
  lv_obj_align(b.pill, LV_ALIGN_BOTTOM_RIGHT, -GS(12), -GS(10));
  lv_obj_add_flag(b.pill, LV_OBJ_FLAG_HIDDEN);
}

void rows_make(Box &b) {
  for (int r = 0; r < ROWS; r++) {
    int y = GS(128) + r * GS(28);
    b.row_n[r] = mk_label(b.obj, F_SMALL, C_TEXT2, GS(14), y, b.w - GS(130));
    b.row_v[r] = ui_label(b.obj, "", F_SMALL, C_TEXT);
    lv_obj_align(b.row_v[r], LV_ALIGN_TOP_RIGHT, -GS(14), y);
    for (lv_obj_t *o : {b.row_n[r], b.row_v[r]}) {   // Zeile antippen = Fenster dieses Geraets
      lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_ext_click_area(o, GS(8));
      lv_obj_add_event_cb(o, open_key_cb, LV_EVENT_SHORT_CLICKED, &b.row_key[r]);
    }
  }
}

void rows_set(Box &b, const std::vector<VictronInfo> &list, bool solar) {
  for (int r = 0; r < ROWS && b.row_n[0]; r++) {
    bool on = r < (int)list.size();
    if (on) {
      const VictronInfo &v = list[r];
      float w = row_w(v);
      b.row_key[r] = v.key;
      set_txt(b.row_n[r], v.name);
      set_txt(b.row_v[r], ui_num(w, 0, "W"));
      lv_obj_align(b.row_v[r], LV_ALIGN_TOP_RIGHT, -GS(14), GS(128) + r * GS(28));
      lv_obj_clear_flag(b.row_n[r], LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(b.row_v[r], LV_OBJ_FLAG_HIDDEN);
    } else {
      b.row_key[r].clear();
      lv_obj_add_flag(b.row_n[r], LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(b.row_v[r], LV_OBJ_FLAG_HIDDEN);
    }
  }
  // Kasten ohne eigenes Geraet (z. B. DC-Verbraucher ohne GX, nur ein Orion): Antippen oeffnet das erste Geraet
  if (b.key.empty() && !list.empty()) b.key = list[0].key;
}

void pill_set(Box &b, const char *txt, bool accent) {
  if (!b.pill) return;
  if (!txt) {
    lv_obj_add_flag(b.pill, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_clear_flag(b.pill, LV_OBJ_FLAG_HIDDEN);
  set_txt(b.pill_lbl, tr(txt));
  lv_obj_set_style_bg_color(b.pill, accent ? C_AMBER : C_FIELD, 0);
  lv_obj_set_style_text_color(b.pill_lbl, accent ? C_INK : C_TEXT, 0);
}

// Links unten wie bei Victron: Solar, DC-Lader (Orion, Lichtmaschine, DC-Generator) oder beide uebereinander.
// Merkt sich bis zum Neustart, was schon einmal da war (sonst springt die Aufteilung bei kurzem Empfangsausfall).
bool s_seen_sol = false, s_seen_dc = false;
int s_ov_mode = -1;   // 0 nur Solar, 1 beide (je halbe Hoehe), 2 nur DC-Lader
int ov_mode() { return !s_seen_dc ? 0 : s_seen_sol ? 1 : 2; }

void build_overview() {
  s_ov_mode = ov_mode();
#if UI_PORTRAIT
  // Hochkant: AC-Eingang | AC-Verbraucher, darunter Wechselrichter/Lader und Batterie ueber die ganze Breite, unten
  // Solar | (DC-Lader) | DC-Verbraucher. Leitungen senkrecht; die von unten bzw. zu den AC-Verbrauchern zeigen nach oben.
  const int PM = 16, PG = 36, FW = LCD_H_RES - 2 * PM, HW = (FW - 40) / 2;
  const int Y1 = PM, Y2 = Y1 + TOP_H + PG, Y3 = Y2 + TOP_H + PG, BATH = 214, Y4 = Y3 + BATH + PG, H4 = VH - PM - Y4;
  const int xr = PM + HW + 40;
  line_make(L_GRID, PM + HW / 2 - TRACK / 2, Y1 + TOP_H, PG, true, 2, C_BLUE);
  line_make(L_ACLOAD, xr + HW / 2 - TRACK / 2, Y1 + TOP_H, PG, true, 2, C_BLUE);
  s_line[L_ACLOAD].inv = true;
  line_make(L_BATT, LCD_H_RES / 2 - TRACK / 2, Y2 + TOP_H, PG, true, 2, C_GREEN);
  int n = s_ov_mode == 1 ? 3 : 2, bw = (FW - (n - 1) * 16) / n;
  int ids[3] = {s_ov_mode == 2 ? B_DCSRC : B_SOLAR, s_ov_mode == 1 ? B_DCSRC : B_DC, B_DC};
  for (int i = 0; i < n; i++) {
    int id = ids[i], x = PM + i * (bw + 16), li = id == B_SOLAR ? L_SOLAR : id == B_DCSRC ? L_DCSRC : L_DC;
    line_make(li, x + bw / 2 - TRACK / 2, Y3 + BATH, PG, true, 2, id == B_SOLAR ? C_AMBER : C_GREEN);
    s_line[li].inv = id != B_DC;   // Solar/DC-Lader laden die Batterie darueber
    rows_make(id == B_SOLAR   ? box_make_at(id, x, Y4, bw, H4, ICON_SUN, C_AMBER, "Solar")
              : id == B_DCSRC ? box_make_at(id, x, Y4, bw, H4, ICON_LIGHTNING, C_GREEN, "DC-Lader")
                              : box_make_at(id, x, Y4, bw, H4, ICON_LIGHTNING, C_GREEN, "DC-Verbraucher"));
  }
  pill_make(box_make_at(B_GRID, PM, Y1, HW, TOP_H, ICON_PLUG, C_BLUE, "AC-Eingang"));
  box_make_at(B_ACLOAD, xr, Y1, HW, TOP_H, ICON_BULB, C_BLUE, "AC-Verbraucher");
  pill_make(box_make_at(B_MULTI, PM, Y2, FW, TOP_H, ICON_POWER, C_BLUE, "Wechselrichter/Lader"));
  Box &bat = box_make_at(B_BATT, PM, Y3, FW, BATH, ICON_BATTERY, C_GREEN, "Batterie");
  const int HINT_Y = Y2 + TOP_H + PG / 2 - 10;
#else
  int ty = M + TOP_H / 2 - TRACK / 2, by = BY + BH / 2 - TRACK / 2;
  const int SG = GS(16), HH = (BH - SG) / 2;   // halbe Kaesten
  line_make(L_GRID, col_x(0) + BW, ty, GAP, false, 3, C_BLUE);
  line_make(L_ACLOAD, col_x(1) + BW, ty, GAP, false, 3, C_BLUE);
  if (s_ov_mode == 1) {
    line_make(L_SOLAR, col_x(0) + BW, BY + HH / 2 - TRACK / 2, GAP, false, 3, C_AMBER);
    line_make(L_DCSRC, col_x(0) + BW, BY + HH + SG + HH / 2 - TRACK / 2, GAP, false, 3, C_GREEN);
  } else {
    line_make(s_ov_mode == 2 ? L_DCSRC : L_SOLAR, col_x(0) + BW, by, GAP, false, 3, s_ov_mode == 2 ? C_GREEN : C_AMBER);
  }
  line_make(L_DC, col_x(1) + BW, by, GAP, false, 3, C_GREEN);
  line_make(L_BATT, LCD_H_RES / 2 - TRACK / 2, M + TOP_H, ROW_GAP, true, 2, C_GREEN);

  pill_make(box_make(B_GRID, 0, false, ICON_PLUG, C_BLUE, "AC-Eingang"));
  pill_make(box_make(B_MULTI, 1, false, ICON_POWER, C_BLUE, "Wechselrichter/Lader"));
  box_make(B_ACLOAD, 2, false, ICON_BULB, C_BLUE, "AC-Verbraucher");
  if (s_ov_mode == 0) rows_make(box_make(B_SOLAR, 0, true, ICON_SUN, C_AMBER, "Solar"));
  else if (s_ov_mode == 2) rows_make(box_make(B_DCSRC, 0, true, ICON_LIGHTNING, C_GREEN, "DC-Lader"));
  else {
    box_make(B_SOLAR, 0, true, ICON_SUN, C_AMBER, "Solar", BY, HH);
    box_make(B_DCSRC, 0, true, ICON_LIGHTNING, C_GREEN, "DC-Lader", BY + HH + SG, HH);
  }
  rows_make(box_make(B_DC, 2, true, ICON_LIGHTNING, C_GREEN, "DC-Verbraucher"));
  Box &bat = box_make(B_BATT, 1, true, ICON_BATTERY, C_GREEN, "Batterie");
  const int HINT_Y = M + TOP_H + ROW_GAP / 2 - 10;
#endif
  static const char *caps[3] = {"Spannung", "Strom", "Leistung"};
  int cw = (bat.w - GS(28)) / 3;
  for (int k = 0; k < 3; k++) {
    bat.stat[k] = mk_line(bat.obj, SMALL ? F_SMALL : F_BODY, C_TEXT, GS(14) + k * cw, bat.h - (P4S ? GS(62) : GS(90)), cw - 4);
    if (P4S) {   // links, mittig, rechts: so passen auch "−145,3 A" und "−1902 W"
      static const lv_text_align_t AL[3] = {LV_TEXT_ALIGN_LEFT, LV_TEXT_ALIGN_CENTER, LV_TEXT_ALIGN_RIGHT};
      const int sw = 76, in = bat.w - GS(28);
      lv_obj_set_width(bat.stat[k], sw);
      lv_obj_set_x(bat.stat[k], GS(14) + k * (in - sw) / 2 - (k == 1 ? 5 : 0));
      lv_obj_set_style_text_align(bat.stat[k], AL[k], 0);
    }
    if (P4S) continue;   // drei Spalten zu 65 px: "Spannung" passt nicht, V/A/W stehen schon am Wert
    bat.cap[k] = mk_line(bat.obj, F_SMALL, C_TEXT2, GS(14) + k * cw, bat.h - GS(62), cw - 4);
    lv_label_set_text(bat.cap[k], caps[k]);
  }

  // Hinweis, solange gar nichts da ist (deckt die senkrechte Leitung ab)
  s_hint = ui_label(s_area, "Noch keine Victron-Werte. Cerbo GX oder Bluetooth-Geräte in den Einstellungen einrichten.",
                    F_SMALL, C_TEXT2);
  lv_obj_set_style_bg_opa(s_hint, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_hint, C_BG, 0);
  lv_obj_set_style_pad_hor(s_hint, 12, 0);
#if UI_PORTRAIT
  lv_obj_set_width(s_hint, LCD_H_RES - 48);
  lv_label_set_long_mode(s_hint, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, 0);
#endif
  lv_obj_align(s_hint, LV_ALIGN_TOP_MID, 0, HINT_Y);
  lv_obj_add_flag(s_hint, LV_OBJ_FLAG_HIDDEN);
}

void build_view();
void update_overview(const Data &d) {
  if (d.ok[B_SOLAR]) s_seen_sol = true;
  if (!d.dcdc.empty()) s_seen_dc = true;
  if (ov_mode() != s_ov_mode) build_view();   // Orion/Solar neu dazugekommen: links unten neu aufteilen
  bool any = false;
  for (bool o : d.ok) any |= o;
  if (any) lv_obj_add_flag(s_hint, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_clear_flag(s_hint, LV_OBJ_FLAG_HIDDEN);

  {  // AC-Eingang
    Box &b = boxes()[B_GRID];
    const VictronInfo &v = d.v[B_GRID];
    bool con = grid_connected(d);
    b.key = d.ok[B_GRID] ? v.key : "";
    set_txt(b.title, tr(source_text(con ? v.ac_source : -1)));
    set_txt(b.value, !d.ok[B_GRID] ? "–" : con ? ui_num(v.ac_w, 0, "W") : tr("Getrennt"));
    set_txt(b.sub1, con ? va_text(v.ac_v, v.ac_i) : "");
    bool lim = d.ok[B_GRID] && !isnan(v.ac_limit) && v.ac_limit > 0;
    set_txt(b.sub2, lim ? tr("Eingangslimit") : "");
    std::string lt = lim ? ui_num(v.ac_limit, 1, "A") : "";
    pill_set(b, lim ? lt.c_str() : nullptr, false);
    dim(b.obj, !con);
    line_flow(L_GRID, con ? sign_of(v.ac_w, 10) : 0);
  }
  {  // Wechselrichter/Lader
    Box &b = boxes()[B_MULTI];
    const VictronInfo &v = d.v[B_MULTI];
    bool ok = d.ok[B_MULTI];
    b.key = ok ? v.key : "";
    if (ok && !cerbo_is_key(v.key)) set_txt(b.title, v.name);
    else set_txt(b.title, tr("Wechselrichter/Lader"));
    set_txt(b.value, ok ? tr(victron_state_text(v.state)) : "–");
    float dc = NAN;   // + = in die Batterie
    if (ok) dc = v.kind == VIC_INVERTER ? (isnan(v.ac_w) ? NAN : -v.ac_w) : bat_power(v);
    set_txt(b.sub1, ok && !isnan(dc) ? std::string(tr("DC")) + " " + signed_num(dc, 0, "W") : "");
    const char *mt = ok ? mode_text(v) : nullptr;
    set_txt(b.sub2, mt && strlen(mt) <= 4 ? tr("Modus") : "");   // lange Schalterstellung braucht den Platz
    pill_set(b, mt, mt && strcmp(mt, "Aus") != 0);
    dim(b.obj, !ok);
    line_flow(L_BATT, ok ? sign_of(dc, 10) : 0);
  }
  {  // AC-Verbraucher
    Box &b = boxes()[B_ACLOAD];
    const VictronInfo &v = d.v[B_ACLOAD];
    bool ok = d.ok[B_ACLOAD];
    b.key = ok ? v.key : "";
    set_txt(b.value, ok ? ui_num(v.ac_w, 0, "W") : "–");
    set_txt(b.sub1, ok ? va_text(v.ac_v, v.ac_i) : "");
    dim(b.obj, !ok);
    line_flow(L_ACLOAD, ok && !isnan(v.ac_w) && v.ac_w > 10 ? 1 : 0);
  }
  {  // Solar
    Box &b = boxes()[B_SOLAR];
    const VictronInfo &v = d.v[B_SOLAR];
    bool ok = d.ok[B_SOLAR];
    b.key = ok ? v.key : "";
    set_txt(b.value, ok ? ui_num(v.pv_w, 0, "W") : "–");
    std::string today = ok && !isnan(v.yield_kwh) ? std::string(tr("Heute")) + " " + ui_num(v.yield_kwh, 2, "kWh") : "";
    std::string state = ok && v.state >= 0 ? tr(victron_state_text(v.state)) : "";
    if (b.row_n[0]) {   // ganzer Kasten
      set_txt(b.sub1, state);
      set_txt(b.sub2, today);
    } else {            // halber Kasten: eine Zeile
      set_txt(b.sub1, state.empty() ? today : today.empty() ? state : state + "  ·  " + today);
    }
    rows_set(b, d.mppt, true);
    if (b.obj) dim(b.obj, !ok);
    line_flow(L_SOLAR, ok && !isnan(v.pv_w) && v.pv_w > 5 ? 1 : 0);
  }
  {  // DC-Lader (Orion, Lichtmaschine, DC-Generator): laden die Batterie
    Box &b = boxes()[B_DCSRC];
    bool any = !d.dcdc.empty();
    float w = NAN;
    for (auto &x : d.dcdc) {
      float xw = row_w(x);
      if (!isnan(xw)) w = (isnan(w) ? 0 : w) + xw;
    }
    b.key = any ? d.dcdc[0].key : "";
    set_txt(b.title, d.dcdc.size() == 1 ? d.dcdc[0].name : std::string(tr("DC-Lader")));
    set_txt(b.value, any ? ui_num(w, 0, "W") : "–");
    std::string st = any && d.dcdc[0].state >= 0 ? tr(victron_state_text(d.dcdc[0].state)) : "";
    if (d.dcdc.size() > 1 && !b.row_n[0]) st += (st.empty() ? "" : "  ·  ") + std::to_string(d.dcdc.size()) + " " + tr("Geräte");
    set_txt(b.sub1, st);
    rows_set(b, d.dcdc, false);
    if (b.obj) dim(b.obj, !any);
    line_flow(L_DCSRC, any && !isnan(w) && w > 5 ? 1 : 0);
  }
  {  // Batterie
    Box &b = boxes()[B_BATT];
    const VictronInfo &v = d.v[B_BATT];
    bool ok = d.ok[B_BATT];
    b.key = ok ? v.key : "";
    if (ok && !cerbo_is_key(v.key)) set_txt(b.title, v.name);
    else set_txt(b.title, tr("Batterie"));
    bool has_soc = ok && !isnan(v.soc) && v.soc >= 0;
    bool low = has_soc && v.soc < 15;
    set_txt(b.value, !ok ? "–" : has_soc ? ui_num(v.soc, 0, "%") : ui_num(v.bat_v, 2, "V"));
    lv_obj_set_style_text_color(b.value, low ? C_RED : C_TEXT, 0);
    lv_obj_set_height(b.fill, has_soc ? (int)(b.h * fminf(v.soc, 100) / 100) : 0);
    lv_obj_align(b.fill, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_color(b.fill, low ? C_RED : C_GREEN, 0);
    float p = ok ? bat_power(v) : NAN;
    int s = sign_of(p, 5);
    set_txt(b.sub1, !ok ? "" : s > 0 ? tr("Laden") : s < 0 ? tr("Entladen") : tr("Ruhe"));
    lv_obj_set_style_text_color(b.sub1, s > 0 ? C_GREEN : s < 0 ? C_AMBER : C_TEXT2, 0);
    set_txt(b.stat[0], ok ? ui_num(v.bat_v, 2, "V") : "–");
    set_txt(b.stat[1], ok ? signed_num(v.bat_i, 1, "A") : "–");
    set_txt(b.stat[2], ok ? signed_num(p, 0, "W") : "–");
    set_txt(b.sub2, ok && s < 0 ? remaining_text(v.remaining_min) : "");
    dim(b.obj, !ok);
  }
  {  // DC-Verbraucher
    Box &b = boxes()[B_DC];
    const VictronInfo &v = d.v[B_DC];
    bool ok = d.ok[B_DC];
    b.key = ok ? v.key : "";
    set_txt(b.value, ok ? ui_num(v.power_w, 0, "W") : "–");
    set_txt(b.sub1, ok ? va_text(v.bat_v, v.bat_i) : "");
    rows_set(b, {}, false);
    dim(b.obj, !ok);
    line_flow(L_DC, ok ? sign_of(v.power_w, 5) : 0);
  }
}

// ---------------------------------------------------------------- Kurzinfo
const int CHIP_VY = 28, CHIP_VW = 58;   // Fuellstand-Chip, nur P4-800x480: Zeile und Platz des Werts
const int RING = GS(300), CARD_W = GS(280), CARD_H = GS(140);

Card &card_make(int i, int x, int y, const char *title, lv_color_t c) {
  Card &k = s_card[i];
  k = Card();
  k.obj = mk_panel(s_area, x, y, CARD_W, CARD_H, 18);
  make_clickable(k.obj, open_key_cb, &k.key);
  k.title = mk_line(k.obj, F_SMALL, C_TEXT2, GS(16), GS(14), GS(140));
  lv_label_set_text(k.title, title);
  k.side = ui_label(k.obj, "", F_SMALL, C_TEXT2);
  lv_obj_align(k.side, LV_ALIGN_TOP_RIGHT, -GS(16), GS(14));
  k.value = mk_line(k.obj, F_VALUE, C_TEXT, GS(16), GS(38), CARD_W - GS(32));
  k.bar = mk_bar(k.obj, GS(16), GS(92), CARD_W - GS(32), GS(8), c);
  k.sub = mk_line(k.obj, F_SMALL, P4S ? C_TEXT2 : C_TEXT3, GS(16), GS(108), CARD_W - GS(32));
  return k;
}

void card_side(Card &k, const std::string &s) {
  set_txt(k.side, s);
  lv_obj_align(k.side, LV_ALIGN_TOP_RIGHT, -GS(16), GS(14));
  // Titel bekommt den Platz, den die Angabe rechts uebrig laesst (nur P4-800x480)
  if (P4S) lv_obj_set_width(k.title, CARD_W - GS(32) - (s.empty() ? 0 : text_w(s, F_SMALL) + GS(8)));
}

void build_brief() {
  int rx = (LCD_H_RES - RING) / 2;
  s_ring = lv_arc_create(s_area);
  lv_obj_set_size(s_ring, RING, RING);
  lv_obj_set_pos(s_ring, rx, GS(8));
  lv_obj_remove_style(s_ring, nullptr, LV_PART_KNOB);
  lv_obj_clear_flag(s_ring, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(s_ring, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_arc_set_rotation(s_ring, 270);
  lv_arc_set_bg_angles(s_ring, 0, 360);
  lv_arc_set_range(s_ring, 0, 100);
  lv_arc_set_value(s_ring, 0);
  lv_obj_set_style_arc_width(s_ring, GS(22), LV_PART_MAIN);
  lv_obj_set_style_arc_color(s_ring, C_LINE, LV_PART_MAIN);
  lv_obj_set_style_arc_width(s_ring, GS(22), LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(s_ring, C_GREEN, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(s_ring, true, LV_PART_INDICATOR);
  int cx = rx + RING / 2, cy = GS(8) + RING / 2;
  auto centered = [&](const lv_font_t *f, lv_color_t c, int dy) {
    lv_obj_t *l = ui_label(s_area, "", f, c);
    lv_obj_set_width(l, RING - GS(80));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    if (P4S) lv_obj_set_height(l, lv_font_get_line_height(f));
    lv_obj_set_pos(l, cx - (RING - GS(80)) / 2, cy + dy);
    return l;
  };
  // Im kleineren Ring (800 x 480) eine Stufe kleiner, sonst stossen Ladestand und Zustand aneinander
  s_r_title = centered(F_SMALL, C_TEXT2, P4S ? -62 : (SMALL ? -52 : -66));
  lv_label_set_text(s_r_title, "Batterie");
  s_r_soc = centered(F_VALUE, C_TEXT, P4S ? -42 : (SMALL ? -32 : -42));
  s_r_state = centered(SMALL ? F_SMALL : F_BODY, C_GREEN, P4S ? -8 : (SMALL ? 4 : 10));
  s_r_line = centered(F_SMALL, C_TEXT2, P4S ? 16 : (SMALL ? 28 : 40));
  if (P4S) {   // zwei Zeilen: Spannung, darunter Strom und Leistung
    lv_obj_set_style_text_line_space(s_r_line, 0, 0);
    lv_obj_set_height(s_r_line, 2 * lv_font_get_line_height(F_SMALL));
  }
  s_r_remain = ui_label(s_area, "", F_SMALL, C_TEXT2);
  lv_obj_set_width(s_r_remain, RING + GS(40));
  lv_obj_set_style_text_align(s_r_remain, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(s_r_remain, rx - GS(20), GS(8) + RING + GS(8));

#if UI_PORTRAIT   // Hochkant: Ring oben, darunter die vier Karten 2 x 2, darunter die Chips 2 x 2
  const int CX0 = (LCD_H_RES - 2 * CARD_W - 16) / 2, CY0 = 8 + RING + 44;
  card_make(0, CX0, CY0, "Solar", C_AMBER);
  card_make(1, CX0, CY0 + CARD_H + 16, "AC-Eingang", C_BLUE);
  card_make(2, CX0 + CARD_W + 16, CY0, "AC-Verbraucher", C_BLUE);
  card_make(3, CX0 + CARD_W + 16, CY0 + CARD_H + 16, "DC-Verbraucher", C_GREEN);
  int cy0 = CY0 + 2 * CARD_H + 32, cw = CARD_W;
  auto chip_x = [&](int i) { return CX0 + (i & 1) * (cw + 16); };
  auto chip_y = [&](int i) { return cy0 + (i >> 1) * (70 + 16); };
#else
  card_make(0, GS(24), GS(16), "Solar", C_AMBER);
  card_make(1, GS(24), GS(16) + CARD_H + GS(16), "AC-Eingang", C_BLUE);
  card_make(2, LCD_H_RES - GS(24) - CARD_W, GS(16), "AC-Verbraucher", C_BLUE);
  card_make(3, LCD_H_RES - GS(24) - CARD_W, GS(16) + CARD_H + GS(16), "DC-Verbraucher", C_GREEN);

  int cy0 = GS(8) + RING + GS(44), cw = (LCD_H_RES - GS(48) - 3 * GS(16)) / 4;
  auto chip_x = [&](int i) { return GS(24) + i * (cw + GS(16)); };
  auto chip_y = [&](int) { return cy0; };
#endif
  for (int i = 0; i < 4; i++) {
    Chip &c = s_chip[i];
    c = Chip();
    c.obj = mk_panel(s_area, chip_x(i), chip_y(i), cw, GS(70), 14);
    // eine Zeile: langer Name wird gekuerzt, bricht nicht in die Unterzeile. Im P4-800x480-Build gehoert die obere
    // Zeile allein dem Namen (sonst bleibt von "NIVI TempInnen" nur "NIVI..."), der Wert steht rechts in der unteren.
    c.name = mk_line(c.obj, F_SMALL, C_TEXT2, GS(14), P4S ? 6 : GS(10), P4S ? cw - GS(28) : cw - GS(100));
    if (!P4S) lv_obj_set_height(c.name, lv_font_get_line_height(F_SMALL));
    c.value = ui_label(c.obj, "", F_SMALL, C_TEXT);
    lv_obj_align(c.value, LV_ALIGN_TOP_RIGHT, -GS(14), P4S ? CHIP_VY : GS(10));
    c.bar = mk_bar(c.obj, GS(14), P4S ? 36 : GS(44), cw - GS(28) - (P4S ? CHIP_VW : 0), P4S ? 6 : GS(6), C_BLUE);
    c.sub = mk_line(c.obj, F_SMALL, P4S ? C_TEXT2 : C_TEXT3, GS(14), P4S ? CHIP_VY : GS(40), cw - GS(28) - (P4S ? CHIP_VW : 0));
    lv_obj_add_flag(c.obj, LV_OBJ_FLAG_HIDDEN);
  }
}

float peak(int i, float v) {
  if (!isnan(v) && v > s_peak[i]) s_peak[i] = v;
  return s_peak[i];
}

void update_brief(const Data &d) {
  {  // Ring
    const VictronInfo &v = d.v[B_BATT];
    bool ok = d.ok[B_BATT];
    bool has_soc = ok && !isnan(v.soc) && v.soc >= 0;
    bool low = has_soc && v.soc < 15;
    lv_arc_set_value(s_ring, has_soc ? (int)lroundf(fminf(v.soc, 100)) : 0);
    lv_obj_set_style_arc_color(s_ring, low ? C_RED : C_GREEN, LV_PART_INDICATOR);
    set_txt(s_r_soc, !ok ? "–" : has_soc ? ui_num(v.soc, 0, "%") : ui_num(v.bat_v, 2, "V"));
    lv_obj_set_style_text_color(s_r_soc, low ? C_RED : C_TEXT, 0);
    float p = ok ? bat_power(v) : NAN;
    int s = sign_of(p, 5);
    set_txt(s_r_state, !ok ? "" : s > 0 ? tr("Laden") : s < 0 ? tr("Entladen") : tr("Ruhe"));
    lv_obj_set_style_text_color(s_r_state, s > 0 ? C_GREEN : s < 0 ? C_AMBER : C_TEXT2, 0);
    set_txt(s_r_line, ok ? ui_num(v.bat_v, 2, "V") + (P4S ? "\n" : " · ") + signed_num(v.bat_i, 1, "A") + " · " + signed_num(p, 0, "W")
                         : "");
    set_txt(s_r_remain, ok && s < 0 ? remaining_text(v.remaining_min) : "");
  }
  {  // Solar
    Card &k = s_card[0];
    const VictronInfo &v = d.v[B_SOLAR];
    bool ok = d.ok[B_SOLAR];
    k.key = ok ? v.key : "";
    set_txt(k.value, ok ? ui_num(v.pv_w, 0, "W") : "–");
    card_side(k, ok && !isnan(v.yield_kwh) ? std::string(tr("Heute")) + " " + ui_num(v.yield_kwh, 2, "kWh") : "");
    float pk = peak(0, ok ? v.pv_w : NAN);
    bar_set(k.bar, ok ? v.pv_w / pk : 0, C_AMBER);
    set_txt(k.sub, ok ? std::string(tr("Höchstwert")) + " " + ui_num(pk, 0, "W") : "");
    dim(k.obj, !ok);
  }
  {  // AC-Eingang
    Card &k = s_card[1];
    const VictronInfo &v = d.v[B_GRID];
    bool con = grid_connected(d);
    k.key = d.ok[B_GRID] ? v.key : "";
    set_txt(k.title, tr(source_text(con ? v.ac_source : -1)));
    set_txt(k.value, !d.ok[B_GRID] ? "–" : con ? ui_num(v.ac_w, 0, "W") : tr("Getrennt"));
    bool lim = d.ok[B_GRID] && !isnan(v.ac_limit) && v.ac_limit > 0;
    card_side(k, lim ? std::string(tr("Limit")) + " " + ui_num(v.ac_limit, 1, "A") : "");
    // Balken: Anteil am Eingangslimit (wie viel vom Landstrom gerade genutzt wird)
    float frac = NAN;
    if (con && lim && !isnan(v.ac_i)) frac = fabsf(v.ac_i) / v.ac_limit;   // Strom kann beim Einspeisen negativ sein
    else if (con) frac = fabsf(v.ac_w) / peak(1, fabsf(v.ac_w));
    bar_set(k.bar, con ? frac : 0, C_BLUE);
    set_txt(k.sub, con && lim && !isnan(v.ac_i) ? ui_num(fabsf(v.ac_i), 1, "A") + " " + tr("vom Limit") : "");
    dim(k.obj, !con);
  }
  {  // AC-Verbraucher
    Card &k = s_card[2];
    const VictronInfo &v = d.v[B_ACLOAD];
    bool ok = d.ok[B_ACLOAD];
    k.key = ok ? v.key : "";
    set_txt(k.value, ok ? ui_num(v.ac_w, 0, "W") : "–");
    card_side(k, ok ? va_text(v.ac_v, NAN) : "");
    float pk = peak(2, ok ? v.ac_w : NAN);
    bar_set(k.bar, ok ? v.ac_w / pk : 0, C_BLUE);
    set_txt(k.sub, ok ? std::string(tr("Höchstwert")) + " " + ui_num(pk, 0, "W") : "");
    dim(k.obj, !ok);
  }
  {  // DC-Verbraucher
    Card &k = s_card[3];
    const VictronInfo &v = d.v[B_DC];
    bool ok = d.ok[B_DC];
    k.key = ok ? v.key : "";
    set_txt(k.value, ok ? ui_num(v.power_w, 0, "W") : "–");
    card_side(k, ok && !isnan(v.bat_i) ? ui_num(fabsf(v.bat_i), 1, "A") : "");
    float pk = peak(3, ok ? v.power_w : NAN);
    bar_set(k.bar, ok ? v.power_w / pk : 0, C_GREEN);
    set_txt(k.sub, ok ? std::string(tr("Höchstwert")) + " " + ui_num(pk, 0, "W") : "");
    dim(k.obj, !ok);
  }
  // Fuellstaende kurz: die ersten vier sichtbaren
  std::vector<GxLevel> lv = visible_levels();
  for (int i = 0; i < 4; i++) {
    Chip &c = s_chip[i];
    if (i >= (int)lv.size()) {
      lv_obj_add_flag(c.obj, LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    const GxLevel &l = lv[i];
    lv_obj_clear_flag(c.obj, LV_OBJ_FLAG_HIDDEN);
    set_txt(c.name, fit_line(l.name, F_SMALL, lv_obj_get_style_width(c.name, 0)));
    set_txt(c.value, gxov_level_value(l));
    lv_obj_align(c.value, LV_ALIGN_TOP_RIGHT, P4S ? -GS(14) : -14, P4S ? CHIP_VY : 10);
    bool low = l.tank && !l.waste && !isnan(l.pct) && l.pct < 15;
    lv_obj_set_style_text_color(c.value, low ? C_RED : C_TEXT, 0);
    if (l.tank) {
      lv_obj_clear_flag(c.bar, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(c.sub, LV_OBJ_FLAG_HIDDEN);
      bar_set(c.bar, l.pct / 100, low ? C_RED : lv_color_hex(l.color));
    } else {
      lv_obj_add_flag(c.bar, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(c.sub, LV_OBJ_FLAG_HIDDEN);
      set_txt(c.sub, !isnan(l.hum) ? hum_text(l.hum, lv_obj_get_style_width(c.sub, 0)) : l.src);
    }
  }
}

// ---------------------------------------------------------------- Fuellstaende
std::string level_sig(const std::vector<GxLevel> &lv) {
  std::string s;
  for (auto &l : lv) s += l.key + (!P4S || l.src.empty() ? "|" : "+|");   // "+": mit Quellenzeile (andere Anordnung)
  return s;
}

void build_levels() {
  s_lv.clear();
  std::vector<GxLevel> lv = visible_levels();
  s_lv_sig = level_sig(lv);
  std::vector<const GxLevel *> tanks, temps;
  for (auto &l : lv) (l.tank ? tanks : temps).push_back(&l);
  if (tanks.size() > 6) tanks.resize(6);
  if (temps.size() > 5) temps.resize(5);
  if (tanks.empty() && temps.empty()) {
    lv_obj_t *l = ui_label(s_area, "Keine Tanks oder Temperatursensoren. Sie kommen vom Cerbo GX oder von Sensoren am "
                                   "Panel (Gas, Bluetooth). Im Webeditor lassen sich einzelne ausblenden.",
                           F_BODY, C_TEXT2);
    lv_obj_set_width(l, GS(640));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, 0);
    return;
  }
  const int G = GS(16);
#if UI_PORTRAIT
  const int PER = 3;   // Hochkant: hoechstens drei nebeneinander, dann naechste Reihe
#else
  const int PER = 6;
#endif
  auto row = [&](const std::vector<const GxLevel *> &items, int y, int h, bool tank) {
    int n = items.size();
    if (!n) return;
    int nc = std::min(n, PER);
    int w = std::min(GS(240), (LCD_H_RES - 3 * G - (nc - 1) * G) / nc);
    int x0 = (LCD_H_RES - (nc * w + (nc - 1) * G)) / 2;
    for (int i = 0; i < n; i++) {
      const GxLevel &l = *items[i];
      lv_obj_t *o = mk_panel(s_area, x0 + (i % PER) * (w + G), y + (i / PER) * (h + G), w, h, 18);
      LvTile t;
      if (tank) {
        t.fill = lv_obj_create(o);
        ui_plain(t.fill);
        lv_obj_clear_flag(t.fill, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_size(t.fill, w, 0);
        lv_obj_align(t.fill, LV_ALIGN_BOTTOM_LEFT, 0, 0);
        lv_obj_set_style_bg_opa(t.fill, LV_OPA_20, 0);
        lv_obj_set_style_bg_color(t.fill, lv_color_hex(l.color), 0);
        lv_obj_set_style_border_side(t.fill, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_width(t.fill, 3, 0);
        lv_obj_set_style_border_color(t.fill, lv_color_hex(l.color), 0);
        // Im P4-800x480-Build liefe die Pegellinie je nach Fuellstand durch Namen oder Menge: nur die Flaeche zeigen
        if (P4S) lv_obj_set_style_border_width(t.fill, 0, 0);
      }
      lv_obj_t *ic = ui_icon(o, level_icon(l), F_ICON_S, tank ? lv_color_hex(l.color) : C_BLUE);
      lv_obj_set_pos(ic, GS(14), GS(12));
      // Langer Name wird gekuerzt, bricht nicht in den Wert. Schmale Sensor-Kachel (P4 800x480, bis zu fuenf
      // nebeneinander): Name ueber die ganze Breite in bis zu zwei Zeilen, Symbol rechts neben dem Wert.
      bool two = P4S && !tank && h >= 120;
      int vy = two ? 54 : GS(42);
      lv_obj_t *nm = two ? mk_line(o, F_SMALL, C_TEXT2, GS(14), 10, w - GS(28), 2)
                         : mk_line(o, F_SMALL, C_TEXT2, GS(48), GS(16), w - GS(62));
      if (!P4S) lv_obj_set_height(nm, lv_font_get_line_height(F_SMALL));
      set_txt(nm, two ? l.name : fit_line(l.name, F_SMALL, w - GS(62)));
      if (two) lv_obj_align(ic, LV_ALIGN_TOP_RIGHT, -GS(10), vy + 4);
      t.value = mk_line(o, F_VALUE, C_TEXT, GS(14), vy, w - GS(28));
      const lv_font_t *fa = tank && !SMALL ? F_BODY : F_SMALL;
      t.amount = mk_line(o, fa, tank ? C_TEXT : C_TEXT2, GS(14), h - (tank ? GS(58) : GS(34)), w - GS(28));
      lv_obj_t *src = mk_line(o, F_SMALL, C_TEXT2, GS(14), h - GS(30), w - GS(28));
      set_txt(src, tank ? l.src : "");
      if (P4S && tank && l.src.empty()) lv_obj_set_y(t.amount, h - GS(34));   // ohne Quellenzeile: Menge nach unten
      t.key = l.key;
      if (!l.key.empty() && l.key.rfind("gx:", 0) != 0) make_clickable(o, level_open_cb, (void *)(intptr_t)s_lv.size());
      s_lv.push_back(t);
    }
  };
#if UI_PORTRAIT
  {  // Hochkant: Reihen zu je drei, Tanks gross, Temperaturen darunter
    int tr_ = ((int)tanks.size() + PER - 1) / PER, er = ((int)temps.size() + PER - 1) / PER;
    int eh = er ? 150 : 0;
    int th = tr_ ? std::min(280, (VH - G - er * (eh + G) - tr_ * G) / tr_) : 0;
    row(tanks, G, th, true);
    row(temps, G + tr_ * (th + G), eh, false);
  }
#else
  int th = temps.empty() ? VH - 2 * G : GS(256);
  row(tanks, G, th, true);
  row(temps, tanks.empty() ? G : G + th + G, tanks.empty() ? GS(160) : VH - th - 3 * G, false);
#endif
}

void update_levels() {
  std::vector<GxLevel> lv = visible_levels();
  if (level_sig(lv) != s_lv_sig) {   // Sensor dazu/weg: Unterseite neu aufbauen
    lv_obj_clean(s_area);
    build_levels();
    lv = visible_levels();
  }
  std::vector<const GxLevel *> order;   // gleiche Reihenfolge wie build_levels
  std::vector<const GxLevel *> tanks, temps;
  for (auto &l : lv) (l.tank ? tanks : temps).push_back(&l);
  if (tanks.size() > 6) tanks.resize(6);
  if (temps.size() > 5) temps.resize(5);
  order = tanks;
  order.insert(order.end(), temps.begin(), temps.end());
  for (size_t i = 0; i < order.size() && i < s_lv.size(); i++) {
    const GxLevel &l = *order[i];
    LvTile &t = s_lv[i];
    set_txt(t.value, gxov_level_value(l));
    if (l.tank) {
      bool low = !l.waste && !isnan(l.pct) && l.pct < 15;
      lv_obj_set_style_text_color(t.value, low ? C_RED : C_TEXT, 0);
      lv_obj_t *box = lv_obj_get_parent(t.fill);
      int h = lv_obj_get_height(box);
      lv_obj_set_height(t.fill, isnan(l.pct) ? 0 : (int)(h * fminf(fmaxf(l.pct, 0), 100) / 100));
      lv_obj_align(t.fill, LV_ALIGN_BOTTOM_LEFT, 0, 0);
      set_txt(t.amount, l.amount);
    } else {
      set_txt(t.amount, !isnan(l.hum) ? hum_text(l.hum, lv_obj_get_style_width(t.amount, 0)) : l.src);
    }
  }
}

// ---------------------------------------------------------------- Meldungen (GX: platform/0/Notifications)
int s_note_filter = 0;   // 0 aktiv/nicht quittiert, 1 Verlauf (alle)
lv_obj_t *s_n_tab[2] = {}, *s_n_tab_lbl[2] = {}, *s_n_ackall = nullptr, *s_n_list = nullptr, *s_badge = nullptr,
         *s_badge_lbl = nullptr;
std::string s_n_sig;

lv_obj_t *pill_btn(lv_obj_t *p, const char *txt, lv_event_cb_t cb, void *ud, lv_obj_t **lbl_out) {
  lv_obj_t *b = lv_obj_create(p);
  ui_plain(b);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_size(b, LV_SIZE_CONTENT, 44);
  lv_obj_set_style_radius(b, 22, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, C_FIELD, 0);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, C_TILE_LINE, 0);
  lv_obj_set_style_pad_hor(b, 20, 0);
  lv_obj_set_style_bg_color(b, C_TILE_LINE, LV_STATE_PRESSED);
  lv_obj_add_event_cb(b, cb, LV_EVENT_SHORT_CLICKED, ud);
  lv_obj_t *l = ui_label(b, txt, F_BODY, C_TEXT);
  lv_obj_align(l, LV_ALIGN_LEFT_MID, 0, 0);
  if (lbl_out) *lbl_out = l;
  return b;
}

std::string note_time(uint32_t t) {
  if (!t) return "";
  time_t now = time(nullptr), tt = (time_t)t;
  struct tm a, b;
  localtime_r(&tt, &a);
  localtime_r(&now, &b);
  char buf[32];
  if (now > 1600000000 && a.tm_year == b.tm_year && a.tm_yday == b.tm_yday)
    snprintf(buf, sizeof(buf), "%s %02d:%02d", tr("heute"), a.tm_hour, a.tm_min);
  else if (now > 1600000000 && a.tm_year == b.tm_year && a.tm_yday + 1 == b.tm_yday)
    snprintf(buf, sizeof(buf), "%s %02d:%02d", tr("gestern"), a.tm_hour, a.tm_min);
  else snprintf(buf, sizeof(buf), "%02d.%02d. %02d:%02d", a.tm_mday, a.tm_mon + 1, a.tm_hour, a.tm_min);
  return buf;
}

void note_ack_cb(lv_event_t *e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  if (!cerbo_note_ack(idx)) ui_toast(tr("Quittieren nicht möglich – GX nicht verbunden?"));
}
void note_ack_all_cb(lv_event_t *) {
  if (!cerbo_note_ack_all()) ui_toast(tr("Quittieren nicht möglich – GX nicht verbunden?"));
}
void note_tab_cb(lv_event_t *e) {
  s_note_filter = (int)(intptr_t)lv_event_get_user_data(e);
  s_n_sig.clear();   // Liste neu
  s_last = 0;
  ui_gxov_update();
}

void build_notes() {
  s_n_tab[0] = pill_btn(s_area, "Aktiv", note_tab_cb, (void *)(intptr_t)0, &s_n_tab_lbl[0]);
  lv_obj_set_pos(s_n_tab[0], GS(24), GS(12));
  s_n_tab[1] = pill_btn(s_area, "Verlauf", note_tab_cb, (void *)(intptr_t)1, &s_n_tab_lbl[1]);
  lv_obj_align_to(s_n_tab[1], s_n_tab[0], LV_ALIGN_OUT_RIGHT_MID, 8, 0);
  s_n_ackall = pill_btn(s_area, "Alle quittieren", note_ack_all_cb, nullptr, nullptr);
  lv_obj_align(s_n_ackall, LV_ALIGN_TOP_RIGHT, -GS(24), GS(12));
  s_n_list = lv_obj_create(s_area);
  ui_plain(s_n_list);
  lv_obj_add_flag(s_n_list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(s_n_list, LV_DIR_VER);
  lv_obj_add_flag(s_n_list, LV_OBJ_FLAG_GESTURE_BUBBLE);
  int top = GS(12) + 44 + GS(14);   // unter den Reitern (Knoepfe bleiben 44 px hoch: gut zu treffen)
  lv_obj_set_pos(s_n_list, GS(24), top);
  lv_obj_set_size(s_n_list, LCD_H_RES - GS(48), VH - top - GS(8));
  lv_obj_set_flex_flow(s_n_list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(s_n_list, 10, 0);
  s_n_sig.clear();
}

void update_notes() {
  std::vector<CerboNote> all = cerbo_notes();
  int open = 0;
  for (auto &n : all) open += !n.acked || n.active;
  // Reiter und "Alle quittieren"
  for (int i = 0; i < 2; i++) {
    bool act = i == s_note_filter;
    lv_obj_set_style_bg_color(s_n_tab[i], act ? C_AMBER : C_FIELD, 0);
    lv_obj_set_style_border_width(s_n_tab[i], act ? 0 : 1, 0);
    lv_obj_set_style_text_color(s_n_tab_lbl[i], act ? C_INK : C_TEXT, 0);
  }
  char t0[32];
  snprintf(t0, sizeof(t0), "%s (%d)", tr("Aktiv"), open);
  set_txt(s_n_tab_lbl[0], t0);
  lv_obj_align_to(s_n_tab[1], s_n_tab[0], LV_ALIGN_OUT_RIGHT_MID, 8, 0);
  if (cerbo_notes_unacked() > 0) lv_obj_clear_flag(s_n_ackall, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(s_n_ackall, LV_OBJ_FLAG_HIDDEN);

  std::vector<CerboNote> list;
  for (auto &n : all)
    if (s_note_filter == 1 || !n.acked || n.active) list.push_back(n);
  std::string sig = std::to_string(s_note_filter) + "|";
  for (auto &n : list)
    sig += std::to_string(n.idx) + "," + std::to_string(n.acked) + std::to_string(n.active) + "," +
           std::to_string(n.time) + "," + n.desc + "|";
  if (sig == s_n_sig) return;
  s_n_sig = sig;
  lv_obj_clean(s_n_list);
  if (list.empty()) {
    lv_obj_t *l = ui_label(s_n_list, s_note_filter ? (cerbo_configured() ? "Keine Meldungen." : "Kein Cerbo GX eingerichtet.")
                                                   : "Keine aktiven Meldungen.",
                           F_BODY, C_TEXT2);
    lv_obj_set_style_pad_top(l, GS(40), 0);
    lv_obj_set_width(l, LCD_H_RES - GS(48));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    return;
  }
  const int W = LCD_H_RES - GS(48);
  const int TX = GS(76), TW = W - GS(76) - GS(170);   // Text links neben dem Symbol, rechts Platz fuer "Quittieren"
  for (auto &n : list) {
    lv_color_t col = n.type == 1 ? C_RED : n.type == 0 ? C_AMBER : C_BLUE;
    const char *lvl = n.type == 1 ? "Alarm" : n.type == 0 ? "Warnung" : "Info";
    lv_obj_t *row = mk_panel(s_n_list, 0, 0, W, SMALL ? 62 : 76, 16);
    lv_obj_set_style_opa(row, (n.acked && !n.active) ? LV_OPA_50 : LV_OPA_COVER, 0);
    lv_obj_t *dot = lv_obj_create(row);
    ui_plain(dot);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(dot, GS(44), GS(44));
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_20, 0);
    lv_obj_set_style_bg_color(dot, col, 0);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, GS(16), 0);
    lv_obj_t *ic = ui_icon(dot, n.type == 2 ? ICON_INFO : ICON_WARNING, F_ICON_S, col);
    lv_obj_center(ic);
    lv_obj_t *d = mk_label(row, SMALL ? F_SMALL : F_BODY, C_TEXT, TX, SMALL ? 10 : 12, TW);
    set_txt(d, n.desc + (n.value.empty() ? "" : " · " + n.value));
    std::string sub = std::string(tr(lvl));
    if (!n.device.empty()) sub += " · " + n.device;
    std::string tm = note_time(n.time);
    if (!tm.empty()) sub += " · " + tm;
    if (n.active) sub += std::string(" · ") + tr("besteht noch");
    lv_obj_t *s = mk_label(row, F_SMALL, C_TEXT2, TX, SMALL ? 33 : 42, TW);
    set_txt(s, sub);
    if (!n.acked) {
      lv_obj_t *b = pill_btn(row, "Quittieren", note_ack_cb, (void *)(intptr_t)n.idx, nullptr);
      lv_obj_align(b, LV_ALIGN_RIGHT_MID, -GS(16), 0);
    }
  }
}

void badge_update() {
  if (!s_badge) return;
  int n = cerbo_notes_unacked();
  if (n <= 0) {
    lv_obj_add_flag(s_badge, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_clear_flag(s_badge, LV_OBJ_FLAG_HIDDEN);
  set_txt(s_badge_lbl, n > 9 ? "9+" : std::to_string(n));
}

// ---------------------------------------------------------------- Einstellungen (Menue aus GUI v2, gx_menu_data.h)
// Links die Hauptbereiche, rechts die offene Seite. Abonniert werden nur die Pfade der offenen Seite (cerbo_watch);
// ein Punkt erscheint nur, wenn der GX ihn liefert. Schreiben ausserhalb der Anzeige-Einstellungen fragt nach.
struct SetRow {
  int item = -1;
  lv_obj_t *val = nullptr, *sw = nullptr;
};
std::vector<int> s_set_stack;   // Seitenfolge: [0] = Hauptliste (Seite 0), danach Bereich und Unterseiten
lv_obj_t *s_set_left = nullptr, *s_set_title = nullptr, *s_set_back = nullptr, *s_set_list = nullptr, *s_dlg = nullptr;
std::vector<lv_obj_t *> s_set_lbtn;   // Knoepfe links (je Hauptbereich)
std::vector<SetRow> s_set_rows;
std::string s_set_sig;
float s_dlg_val = 0;
int s_dlg_item = -1;

int set_page() { return s_set_stack.empty() ? 0 : s_set_stack.back(); }

bool set_risky(const char *path) {   // Anzeige-Einstellungen des GX duerfen ohne Rueckfrage
  return strncmp(path, "settings/0/Settings/Gui/", 24) != 0 && strncmp(path, "settings/0/Settings/Gui2/", 25) != 0;
}

std::string num_txt(float v, int dec, const char *unit) {
  std::string s = ui_num(v, dec, unit ? unit : "");
  if ((!unit || !*unit) && s.size() >= 3 && s.compare(s.size() - 3, 3, "\xE2\x80\xAF") == 0) s.resize(s.size() - 3);
  return s;
}

bool item_val(const GxmItem &it, CerboVal &v) { return it.path[0] && cerbo_path_get(it.path, v) && v.has; }

std::string item_text(const GxmItem &it, const CerboVal &v) {
  if (it.type == GXM_RADIO) {
    for (int k = 0; k < it.opt_n; k++) {
      const GxmOpt &o = GXM_OPTS[it.opt + k];
      if (!v.is_str && !isnan(v.num) && lroundf(v.num) == o.value) return tr(o.label);
    }
    return v.is_str ? v.str : num_txt(v.num, 0, "");
  }
  if (v.is_str) return v.str;
  return num_txt(v.num, it.type == GXM_SPIN ? it.dec : (fabsf(v.num - roundf(v.num)) < 1e-4f ? 0 : 2),
                 it.type == GXM_SPIN ? it.unit : "");
}

// Live-Ansicht (Browser/App) hat ihre eigene offene Seite: deren Pfade werden zusaetzlich zur Panel-Seite abonniert.
// Fragt die Live-Ansicht 10 s nicht mehr danach, fallen sie wieder heraus (web_watch_sync).
bool s_set_active = false;         // Einstellungen am Panel offen
volatile int s_web_page = -1;      // gewuenschte Seite der Live-Ansicht (setzt der Webserver-Task)
volatile uint32_t s_web_ms = 0;
int s_web_watch = -1;              // Seite, deren Pfade gerade mit abonniert sind (nur UI-Task)

void watch_apply() {
  std::vector<std::string> p;
  auto add = [&p](int page) {
    const GxmPage &pg = GXM_PAGES[page];
    for (int i = 0; i < pg.count; i++) {
      const char *path = GXM_ITEMS[pg.first + i].path;
      if (path[0] && std::find(p.begin(), p.end(), path) == p.end()) p.push_back(path);
    }
  };
  if (s_set_active) add(set_page());
  if (s_web_watch >= 0) add(s_web_watch);
  cerbo_watch(p);
}

void set_watch() {
  s_set_active = true;
  watch_apply();
}

void web_watch_sync() {
  int want = s_web_page;
  if (want < 0 || want >= GXM_PAGE_COUNT || millis() - s_web_ms >= 10000) want = -1;
  if (want == s_web_watch) return;
  s_web_watch = want;
  watch_apply();
}

std::vector<int> set_visible() {   // Ueberschrift nur, wenn darunter etwas sichtbar ist
  std::vector<int> r;
  const GxmPage &pg = GXM_PAGES[set_page()];
  int head = -1;
  for (int i = 0; i < pg.count; i++) {
    int idx = pg.first + i;
    const GxmItem &it = GXM_ITEMS[idx];
    if (it.type == GXM_HEAD) {
      head = idx;
      continue;
    }
    CerboVal v;
    if (it.type != GXM_NAV && !item_val(it, v)) continue;
    if (head >= 0) r.push_back(head);
    head = -1;
    r.push_back(idx);
  }
  return r;
}

void dlg_close() {
  if (s_dlg) lv_obj_del(s_dlg);
  s_dlg = nullptr;
  s_dlg_item = -1;
}

void set_write(int idx, float value) {
  const GxmItem &it = GXM_ITEMS[idx];
  std::string path = it.path;
  auto send = [path, value]() {
    if (!cerbo_path_set(path, value)) ui_toast(tr("Nicht gesendet – GX nicht verbunden?"));
  };
  if (!set_risky(it.path)) {
    send();
    return;
  }
  CerboVal v;
  v.has = true;
  v.num = value;
  std::string txt = std::string(tr(it.label)) + ": " + (it.type == GXM_SWITCH ? tr(value ? "Ein" : "Aus") : item_text(it, v)) +
                    "\n" + tr("Die Einstellung wird sofort an den GX gesendet.");
  ui_confirm(tr("Einstellung ändern?"), txt.c_str(), tr("Ändern"), false, send);
}

lv_obj_t *dlg_open(const char *title, int w, int h) {
  dlg_close();
  s_dlg = lv_obj_create(lv_layer_top());
  ui_plain(s_dlg);
  lv_obj_set_size(s_dlg, LCD_H_RES, LCD_V_RES);
  lv_obj_set_style_bg_opa(s_dlg, LV_OPA_60, 0);
  lv_obj_set_style_bg_color(s_dlg, lv_color_black(), 0);
  lv_obj_add_flag(s_dlg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s_dlg, [](lv_event_t *e) {
    if (lv_event_get_target(e) == s_dlg) dlg_close();   // daneben tippen = abbrechen
  }, LV_EVENT_SHORT_CLICKED, nullptr);
  lv_obj_t *card = lv_obj_create(s_dlg);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(card, w, h);
  lv_obj_center(card);
  lv_obj_set_style_radius(card, 18, 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_TILE_LINE, 0);
  lv_obj_t *t = mk_label(card, F_TITLE, C_TEXT, 20, 16, w - 40);
  set_txt(t, tr(title));
  return card;
}

void opt_cb(lv_event_t *e) {
  int k = (int)(intptr_t)lv_event_get_user_data(e);
  int idx = s_dlg_item;
  dlg_close();
  if (idx >= 0) set_write(idx, (float)GXM_OPTS[GXM_ITEMS[idx].opt + k].value);
}

void open_radio(int idx) {
  const GxmItem &it = GXM_ITEMS[idx];
  int n = it.opt_n, h = std::min(76 + n * 52 + 16, LCD_V_RES - 60);
  lv_obj_t *card = dlg_open(it.label, 520, h);
  s_dlg_item = idx;
  CerboVal v;
  item_val(it, v);
  lv_obj_t *list = lv_obj_create(card);
  ui_plain(list);
  lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  lv_obj_set_pos(list, 12, 64);
  lv_obj_set_size(list, 520 - 24, h - 76);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  for (int k = 0; k < n; k++) {
    const GxmOpt &o = GXM_OPTS[it.opt + k];
    bool cur = v.has && !v.is_str && lroundf(v.num) == o.value;
    lv_obj_t *r = lv_obj_create(list);
    ui_plain(r);
    lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(r, 520 - 24, 52);
    lv_obj_set_style_radius(r, 12, 0);
    lv_obj_set_style_bg_opa(r, cur ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_color(r, C_FIELD, 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(r, C_TILE_LINE, LV_STATE_PRESSED);
    lv_obj_add_event_cb(r, opt_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)k);
    lv_obj_t *l = mk_label(r, F_BODY, cur ? C_AMBER : C_TEXT, 16, 14, 520 - 80);
    set_txt(l, tr(o.label));
    if (cur) {
      lv_obj_t *c = ui_icon(r, ICON_CHECK, F_ICON_S, C_AMBER);
      lv_obj_align(c, LV_ALIGN_RIGHT_MID, -14, 0);
    }
  }
}

lv_obj_t *s_dlg_vlbl = nullptr;
void spin_paint() {
  if (s_dlg_item < 0 || !s_dlg_vlbl) return;
  const GxmItem &it = GXM_ITEMS[s_dlg_item];
  set_txt(s_dlg_vlbl, num_txt(s_dlg_val, it.dec, it.unit));
}
void spin_step_cb(lv_event_t *e) {
  if (s_dlg_item < 0) return;
  const GxmItem &it = GXM_ITEMS[s_dlg_item];
  int dir = (int)(intptr_t)lv_event_get_user_data(e);
  float step = it.step > 0 ? it.step : 1;
  if (lv_event_get_code(e) == LV_EVENT_LONG_PRESSED_REPEAT) step *= 10;   // gedrueckt halten = schneller
  float nv = s_dlg_val + dir * step;
  if (it.max > it.min) nv = fminf(fmaxf(nv, it.min), it.max);
  float q = powf(10, it.dec);
  s_dlg_val = roundf(nv * q) / q;
  spin_paint();
}
void spin_ok_cb(lv_event_t *) {
  int idx = s_dlg_item;
  float val = s_dlg_val;
  s_dlg_vlbl = nullptr;
  dlg_close();
  if (idx >= 0) set_write(idx, val);
}
void dlg_cancel_cb(lv_event_t *) {
  s_dlg_vlbl = nullptr;
  dlg_close();
}

void open_spin(int idx) {
  const GxmItem &it = GXM_ITEMS[idx];
  CerboVal v;
  if (!item_val(it, v) || v.is_str) return;
  lv_obj_t *card = dlg_open(it.label, 520, 250);
  s_dlg_item = idx;
  s_dlg_val = v.num;
  auto btn = [&](const char *txt, int x, int dir) {
    lv_obj_t *b = pill_btn(card, txt, spin_step_cb, (void *)(intptr_t)dir, nullptr);
    lv_obj_set_size(b, 72, 56);
    lv_obj_set_style_radius(b, 28, 0);
    lv_obj_set_pos(b, x, 76);
    lv_obj_add_event_cb(b, spin_step_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *)(intptr_t)dir);
    lv_obj_t *l = lv_obj_get_child(b, 0);
    lv_obj_set_style_text_font(l, F_TITLE, 0);
    lv_obj_center(l);
  };
  btn("\xE2\x88\x92", 20, -1);   // Minuszeichen
  btn("+", 520 - 20 - 72, 1);
  s_dlg_vlbl = ui_label(card, "", F_BIG, C_TEXT);
  lv_obj_set_width(s_dlg_vlbl, 520 - 2 * 104);
  lv_obj_set_style_text_align(s_dlg_vlbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(s_dlg_vlbl, 104, 82);
  spin_paint();
  lv_obj_t *c = pill_btn(card, "Abbrechen", dlg_cancel_cb, nullptr, nullptr);
  lv_obj_align(c, LV_ALIGN_BOTTOM_LEFT, 20, -18);
  lv_obj_t *ok = pill_btn(card, "Übernehmen", spin_ok_cb, nullptr, nullptr);
  lv_obj_set_style_bg_color(ok, C_AMBER, 0);
  lv_obj_set_style_border_width(ok, 0, 0);
  lv_obj_set_style_text_color(lv_obj_get_child(ok, 0), C_INK, 0);
  lv_obj_align(ok, LV_ALIGN_BOTTOM_RIGHT, -20, -18);
}

void set_rebuild();

void set_row_cb(lv_event_t *e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  const GxmItem &it = GXM_ITEMS[idx];
  CerboVal v;
  switch (it.type) {
    case GXM_NAV:
      if (it.page >= 0 && s_set_stack.size() < 12) {
        s_set_stack.push_back(it.page);
        set_watch();
        set_rebuild();
      }
      break;
    case GXM_SWITCH:
      if (item_val(it, v) && !v.is_str) set_write(idx, v.num != 0 ? 0 : 1);
      break;
    case GXM_RADIO: open_radio(idx); break;
    case GXM_SPIN: open_spin(idx); break;
    default: break;
  }
}

void set_left_cb(lv_event_t *e) {
  int page = (int)(intptr_t)lv_event_get_user_data(e);
  s_set_stack = {0, page};
  set_watch();
  set_rebuild();
}

void set_back_cb(lv_event_t *) {
  if (s_set_stack.size() > 2) {
    s_set_stack.pop_back();
    set_watch();
    set_rebuild();
  }
}

void set_rebuild() {
  if (!s_set_list) return;
  // links: aktiven Bereich hervorheben
  int sect = s_set_stack.size() > 1 ? s_set_stack[1] : -1;
  const GxmPage &root = GXM_PAGES[0];
  for (int i = 0; i < (int)s_set_lbtn.size() && i < root.count; i++) {
    bool act = GXM_ITEMS[root.first + i].page == sect;
    lv_obj_set_style_bg_opa(s_set_lbtn[i], act ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(s_set_lbtn[i], act ? C_AMBER : C_TEXT, 0);
  }
  // Titel: Bereich / … / Seite ("›" fehlt in der Panel-Schrift)
  std::string title;
  for (size_t i = 1; i < s_set_stack.size(); i++) title += std::string(i > 1 ? "  /  " : "") + tr(GXM_PAGES[s_set_stack[i]].title);
  set_txt(s_set_title, title);
  if (s_set_stack.size() > 2) lv_obj_clear_flag(s_set_back, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(s_set_back, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_x(s_set_title, s_set_stack.size() > 2 ? 64 : 8);
  // Liste
  lv_obj_clean(s_set_list);
  s_set_rows.clear();
  std::vector<int> vis = set_visible();
  s_set_sig.clear();
  for (int i : vis) s_set_sig += std::to_string(i) + ",";
  const int W = lv_obj_get_width(s_set_list);
  if (vis.empty()) {
    lv_obj_t *l = ui_label(s_set_list, cerbo_connected() ? "Der GX liefert für diese Seite (noch) keine Werte."
                                                         : "Keine Verbindung zum Cerbo GX.", F_BODY, C_TEXT2);
    lv_obj_set_width(l, W);
    lv_obj_set_style_pad_top(l, 30, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    return;
  }
  for (int idx : vis) {
    const GxmItem &it = GXM_ITEMS[idx];
    if (it.type == GXM_HEAD) {
      lv_obj_t *h = ui_label(s_set_list, "", F_SMALL, C_TEXT2);
      set_txt(h, tr(it.label));
      lv_obj_set_width(h, W);
      lv_obj_set_style_pad_top(h, 14, 0);
      lv_obj_set_style_pad_bottom(h, 4, 0);
      lv_obj_set_style_pad_left(h, 6, 0);
      continue;
    }
    lv_obj_t *r = lv_obj_create(s_set_list);
    ui_plain(r);
    lv_obj_set_size(r, W, SMALL ? 48 : 58);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(r, C_CARD, 0);
    lv_obj_set_style_border_side(r, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(r, 1, 0);
    lv_obj_set_style_border_color(r, C_LINE, 0);
    lv_obj_add_flag(r, LV_OBJ_FLAG_GESTURE_BUBBLE);
    if (it.type != GXM_INFO) {
      lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_style_bg_color(r, C_FIELD, LV_STATE_PRESSED);
      lv_obj_add_event_cb(r, set_row_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)idx);
    }
    int lw = it.type == GXM_NAV ? W - 70 : (W * 3) / 5;
    lv_obj_t *l = mk_label(r, SMALL ? F_SMALL : F_BODY, C_TEXT, 16, 0, lw);
    set_txt(l, tr(it.label));
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 16, 0);
    SetRow sr;
    sr.item = idx;
    if (it.type == GXM_NAV || it.type == GXM_RADIO || it.type == GXM_SPIN) {
      lv_obj_t *c = ui_icon(r, ICON_RIGHT, F_ICON_S, C_TEXT3);
      lv_obj_align(c, LV_ALIGN_RIGHT_MID, -12, 0);
    }
    if (it.type == GXM_SWITCH) {
      sr.sw = lv_switch_create(r);
      lv_obj_clear_flag(sr.sw, LV_OBJ_FLAG_CLICKABLE);   // Zeile schaltet (mit Rueckfrage)
      lv_obj_set_size(sr.sw, 56, 30);
      lv_obj_set_style_bg_color(sr.sw, C_FIELD, LV_PART_MAIN);
      lv_obj_set_style_bg_color(sr.sw, C_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
      lv_obj_set_style_bg_color(sr.sw, C_TEXT, LV_PART_KNOB);
      lv_obj_align(sr.sw, LV_ALIGN_RIGHT_MID, -16, 0);
    } else if (it.type != GXM_NAV) {
      sr.val = ui_label(r, "", F_BODY, C_TEXT2);
      lv_obj_set_style_max_width(sr.val, W - lw - 70, 0);
      lv_label_set_long_mode(sr.val, LV_LABEL_LONG_DOT);
      lv_obj_align(sr.val, LV_ALIGN_RIGHT_MID, it.type == GXM_INFO ? -16 : -44, 0);
    }
    s_set_rows.push_back(sr);
  }
  s_set_sig += "|";
}

void build_settings() {
  if (!cerbo_configured()) {
    lv_obj_t *l = ui_label(s_area, "Kein Cerbo GX eingerichtet. Die Einstellungen des GX gibt es nur mit Verbindung "
                                   "zum GX – einrichten in den Panel-Einstellungen unter Victron, Cerbo GX.", F_BODY, C_TEXT2);
    lv_obj_set_width(l, GS(640));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_center(l);
    return;
  }
  const GxmPage &root = GXM_PAGES[0];
  if (s_set_stack.size() < 2 && root.count > 0) s_set_stack = {0, GXM_ITEMS[root.first].page};
  // links: Hauptbereiche
  const int LW = GS(260);
  const int BTN_H = SMALL ? 42 : 50;            // Knoepfe links (bei 800 x 480 etwas niedriger, gut zu treffen)
  const int HEAD_H = SMALL ? 48 : 52;           // Kopfzeile mit Zurueck-Knopf (48 px)
  const int LIST_Y = 6 + HEAD_H + 4;
  s_set_left = lv_obj_create(s_area);
  ui_plain(s_set_left);
  lv_obj_clear_flag(s_set_left, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(s_set_left, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(s_set_left, 0, 0);
  lv_obj_set_size(s_set_left, LW, VH);
  lv_obj_set_style_bg_opa(s_set_left, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_set_left, C_BAR, 0);
  lv_obj_set_style_border_side(s_set_left, LV_BORDER_SIDE_RIGHT, 0);
  lv_obj_set_style_border_width(s_set_left, 1, 0);
  lv_obj_set_style_border_color(s_set_left, C_LINE, 0);
  lv_obj_set_style_pad_all(s_set_left, 10, 0);
  lv_obj_set_flex_flow(s_set_left, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(s_set_left, 4, 0);
  s_set_lbtn.clear();
  for (int i = 0; i < root.count; i++) {
    const GxmItem &it = GXM_ITEMS[root.first + i];
    lv_obj_t *b = lv_obj_create(s_set_left);
    ui_plain(b);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_size(b, LW - 20, BTN_H);
    lv_obj_set_style_radius(b, 12, 0);
    lv_obj_set_style_bg_color(b, C_FIELD, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(b, C_TEXT, 0);
    lv_obj_add_event_cb(b, set_left_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)it.page);
    lv_obj_t *l = mk_label(b, SMALL ? F_SMALL : F_BODY, C_TEXT, 14, 0, LW - 40);
    lv_obj_remove_local_style_prop(l, LV_STYLE_TEXT_COLOR, 0);   // Farbe vom Knopf (aktiv = Bernstein)
    set_txt(l, tr(it.label));
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0);
    s_set_lbtn.push_back(b);
  }
  // rechts: Kopf mit Zurueck und Titel, darunter die Liste
  lv_obj_t *head = lv_obj_create(s_area);
  ui_plain(head);
  lv_obj_set_pos(head, LW + GS(16), 6);
  lv_obj_set_size(head, LCD_H_RES - LW - GS(32), HEAD_H);
  lv_obj_add_flag(head, LV_OBJ_FLAG_GESTURE_BUBBLE);
  s_set_back = ui_icon_button(head, ICON_LEFT, set_back_cb, nullptr, 48);
  lv_obj_align(s_set_back, LV_ALIGN_LEFT_MID, 0, 0);
  s_set_title = mk_label(head, SMALL ? F_BODY : F_TITLE, C_TEXT, 8, SMALL ? 12 : 10, LCD_H_RES - LW - GS(32) - 70);
  s_set_list = lv_obj_create(s_area);
  ui_plain(s_set_list);
  lv_obj_add_flag(s_set_list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(s_set_list, LV_DIR_VER);
  lv_obj_add_flag(s_set_list, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(s_set_list, LW + GS(16), LIST_Y);
  lv_obj_set_size(s_set_list, LCD_H_RES - LW - GS(32), VH - LIST_Y - 8);
  lv_obj_set_flex_flow(s_set_list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_radius(s_set_list, 14, 0);
  lv_obj_set_style_clip_corner(s_set_list, true, 0);
  set_watch();
  set_rebuild();
}

void update_settings() {
  if (!s_set_list) return;
  std::string sig;
  for (int i : set_visible()) sig += std::to_string(i) + ",";
  sig += "|";
  if (sig != s_set_sig) {   // Werte dazugekommen/weggefallen: Liste neu
    lv_coord_t sy = lv_obj_get_scroll_y(s_set_list);
    set_rebuild();
    lv_obj_scroll_to_y(s_set_list, sy, LV_ANIM_OFF);
    return;
  }
  for (auto &r : s_set_rows) {
    const GxmItem &it = GXM_ITEMS[r.item];
    CerboVal v;
    if (!item_val(it, v)) continue;
    if (r.sw) {
      bool on = !v.is_str && v.num != 0;
      if (on != lv_obj_has_state(r.sw, LV_STATE_CHECKED)) {
        if (on) lv_obj_add_state(r.sw, LV_STATE_CHECKED);
        else lv_obj_clear_state(r.sw, LV_STATE_CHECKED);
      }
    }
    if (r.val) {
      set_txt(r.val, item_text(it, v));
      lv_obj_align(r.val, LV_ALIGN_RIGHT_MID, it.type == GXM_INFO ? -16 : -44, 0);
    }
  }
}

// ---------------------------------------------------------------- Platzhalter
void build_soon(const char *icon, const char *text) {
  lv_obj_t *ic = ui_icon(s_area, icon, F_ICON_L, C_TEXT3);
  lv_obj_align(ic, LV_ALIGN_CENTER, 0, -40);
  lv_obj_t *l = ui_label(s_area, text, F_BODY, C_TEXT2);
  lv_obj_set_width(l, GS(640));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, 20);
}

// ---------------------------------------------------------------- Unterseiten und Leiste
#if UI_ROUND
void r_reset();   // runde Ansichten (unten)
#endif
void view_reset() {
#if UI_ROUND
  r_reset();
#endif
  s_hint = nullptr;
  if (s_box)   // noch nie angelegt = nichts zurueckzusetzen
    for (int i = 0; i < B_N; i++) s_box[i] = Box();
  for (auto &l : s_line) l = Line();
  for (auto &c : s_card) c = Card();
  for (auto &c : s_chip) c = Chip();
  s_ring = s_r_title = s_r_soc = s_r_state = s_r_line = s_r_remain = nullptr;
  s_lv.clear();
  s_lv_sig.clear();
  s_n_tab[0] = s_n_tab[1] = s_n_tab_lbl[0] = s_n_tab_lbl[1] = s_n_ackall = s_n_list = nullptr;
  s_n_sig.clear();
  // Einstellungen: Dialog zu, GX-Pfade abmelden (Seite baut sie bei Bedarf neu auf)
  s_dlg_vlbl = nullptr;
  dlg_close();
  s_set_left = s_set_title = s_set_back = s_set_list = nullptr;
  s_set_lbtn.clear();
  s_set_rows.clear();
  s_set_sig.clear();
  s_set_active = false;
  watch_apply();   // Pfade der Live-Ansicht bleiben
}

void nav_paint() {
  for (int i = 0; i < V_N; i++) {
    if (!s_nav[i]) continue;
    bool act = i == s_view;
    lv_obj_set_style_text_color(s_nav[i], act ? C_AMBER : C_TEXT2, 0);
    if (act) lv_obj_clear_flag(s_nav_mark[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_nav_mark[i], LV_OBJ_FLAG_HIDDEN);
  }
}

void build_view() {
  lv_obj_clean(s_area);
  view_reset();
  switch (s_view) {
    case V_BRIEF: build_brief(); break;
    case V_OVERVIEW: build_overview(); break;
    case V_LEVELS: build_levels(); break;
    case V_NOTES: build_notes(); break;
    default: build_settings(); break;
  }
  nav_paint();
}

void nav_cb(lv_event_t *e) {
  int v = (int)(intptr_t)lv_event_get_user_data(e);
  if (v == s_view || !s_area) return;
  s_view = v;
  build_view();
  s_last = 0;
  ui_gxov_update();
}

void build_nav() {
  static const char *ICONS[V_N] = {ICON_INFO, ICON_GRID, ICON_DROP, ICON_WARNING, ICON_GEAR};
  static const char *TEXT[V_N] = {"Kurzinfo", "Übersicht", "Füllstände", "Meldungen", "Einstellungen"};
  lv_obj_t *bar = lv_obj_create(s_root);
  ui_plain(bar);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(bar, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(bar, 0, VH);
  lv_obj_set_size(bar, LCD_H_RES, NAV_H);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(bar, C_BAR, 0);
  lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_TOP, 0);
  lv_obj_set_style_border_width(bar, 1, 0);
  lv_obj_set_style_border_color(bar, C_LINE, 0);
  int w = LCD_H_RES / V_N;
  for (int i = 0; i < V_N; i++) {
    lv_obj_t *b = lv_obj_create(bar);
    ui_plain(b);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(b, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_pos(b, i * w, 0);
    lv_obj_set_size(b, w, NAV_H);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(b, C_CARD, LV_STATE_PRESSED);
    lv_obj_add_event_cb(b, nav_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);
    lv_obj_t *ic = ui_icon(b, ICONS[i], F_ICON_S, C_TEXT2);
    lv_obj_remove_local_style_prop(ic, LV_STYLE_TEXT_COLOR, 0);   // Symbol und Text erben die Farbe des Knopfes
    lv_obj_align(ic, LV_ALIGN_CENTER, 0, SMALL ? -11 : -10);   // niedrigere Leiste bei 800 x 480: enger zusammen
    lv_obj_t *l = ui_label(b, TEXT[i], F_SMALL, C_TEXT2);
    lv_obj_remove_local_style_prop(l, LV_STYLE_TEXT_COLOR, 0);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, SMALL ? 12 : 16);
    s_nav_mark[i] = lv_obj_create(b);
    ui_plain(s_nav_mark[i]);
    lv_obj_clear_flag(s_nav_mark[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(s_nav_mark[i], w, 2);
    lv_obj_set_pos(s_nav_mark[i], 0, 0);
    lv_obj_set_style_bg_opa(s_nav_mark[i], LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_nav_mark[i], C_AMBER, 0);
    s_nav[i] = b;
  }
  // Zahl der nicht quittierten Meldungen an "Meldungen"
  s_badge = lv_obj_create(s_nav[V_NOTES]);
  ui_plain(s_badge);
  lv_obj_clear_flag(s_badge, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(s_badge, LV_SIZE_CONTENT, 20);
  lv_obj_set_style_min_width(s_badge, 20, 0);
  lv_obj_set_style_radius(s_badge, 10, 0);
  lv_obj_set_style_bg_opa(s_badge, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(s_badge, C_RED, 0);
  lv_obj_set_style_pad_hor(s_badge, 5, 0);
  s_badge_lbl = ui_label(s_badge, "", F_SMALL, C_INK);
  lv_obj_center(s_badge_lbl);
  lv_obj_align(s_badge, LV_ALIGN_CENTER, 18, SMALL ? -16 : -20);
  lv_obj_add_flag(s_badge, LV_OBJ_FLAG_HIDDEN);
}

// ================================================================ Runde Panels
// Kreis-Ansichten (Masse fuer 360 px, UI_RS rechnet fuer 720 px hoch). Ein Eintrag in der Kachelfolge des runden
// Panels; hoch/runter wechselt den Bereich: Kurzinfo, Uebersicht (Kompass), je Tank/Sensor ein Bildschirm, Meldungen,
// Einstellungen (Drehliste). Drehknopf: in den Einstellungen blaettern/aendern, bei Meldungen Druecken = quittieren.
#if UI_ROUND
enum RKind { RK_BRIEF, RK_OVERVIEW, RK_LEVEL, RK_NOTES, RK_SETTINGS };
struct RPage {
  RKind kind;
  std::string key;   // RK_LEVEL: Schluessel des Tanks/Sensors
};
int s_rkind = -1;
std::string s_rkey;   // RK_LEVEL
// Kurzinfo / Uebersicht
lv_obj_t *r_arc = nullptr, *r_soc = nullptr, *r_state = nullptr, *r_line = nullptr, *r_sol = nullptr, *r_grid = nullptr,
         *r_ac = nullptr, *r_dc = nullptr, *r_bfill = nullptr, *r_bpow = nullptr, *r_gnode = nullptr;
// Tank/Sensor
lv_obj_t *r_fill = nullptr, *r_val = nullptr, *r_amount = nullptr;
// Meldungen
int s_rn = 0;   // gezeigte Meldung
lv_obj_t *r_ring = nullptr;
std::string s_rn_sig;
// Einstellungen
int r_sel = 0, r_mode = 0, r_item = -1;   // r_mode: 0 Liste, 1 Auswahl (Optionen), 2 Zahl
float r_val_edit = 0;
lv_obj_t *r_title = nullptr, *r_rows[4] = {}, *r_pill = nullptr, *r_plbl = nullptr, *r_pval = nullptr,
         *r_psw = nullptr, *r_pos = nullptr, *r_conf = nullptr;
std::function<void()> r_conf_ok;

lv_obj_t *r_lbl(lv_obj_t *p, const lv_font_t *f, lv_color_t c, int dx, int y, int w) {
  lv_obj_t *l = ui_label(p, "", f, c);
  lv_obj_set_width(l, UI_RS(w));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_align(l, LV_ALIGN_TOP_MID, UI_RS(dx), UI_RS(y));
  return l;
}
lv_obj_t *r_icon(lv_obj_t *p, const char *ic, const lv_font_t *f, lv_color_t c, int dx, int y) {
  lv_obj_t *i = ui_icon(p, ic, f, c);
  lv_obj_align(i, LV_ALIGN_TOP_MID, UI_RS(dx), UI_RS(y));
  return i;
}
lv_obj_t *r_circle(lv_obj_t *p, int cx, int cy, int d, lv_color_t bg, lv_color_t border, int bw) {
  lv_obj_t *o = lv_obj_create(p);
  ui_plain(o);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_size(o, UI_RS(d), UI_RS(d));
  lv_obj_set_pos(o, UI_RS(cx - d / 2), UI_RS(cy - d / 2));
  lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, bg, 0);
  lv_obj_set_style_border_width(o, bw, 0);
  lv_obj_set_style_border_color(o, border, 0);
  lv_obj_set_style_clip_corner(o, true, 0);
  return o;
}

std::vector<RPage> r_pages() {
  std::vector<RPage> r = {{RK_BRIEF, ""}, {RK_OVERVIEW, ""}};
  int n = 0;
  for (auto &l : visible_levels())
    if (n++ < 8) r.push_back({RK_LEVEL, l.key});
  if (cerbo_configured()) {
    r.push_back({RK_NOTES, ""});
    r.push_back({RK_SETTINGS, ""});
  }
  return r;
}

// ---- Kurzinfo: Ladestand-Ring am Rand, ringsum Solar/Netz/AC/DC
void rb_brief() {
  r_arc = lv_arc_create(s_area);
  lv_obj_set_size(r_arc, UI_RS(348), UI_RS(348));
  lv_obj_center(r_arc);
  lv_obj_remove_style(r_arc, nullptr, LV_PART_KNOB);
  lv_obj_clear_flag(r_arc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(r_arc, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_arc_set_rotation(r_arc, 270);
  lv_arc_set_bg_angles(r_arc, 0, 360);
  lv_arc_set_range(r_arc, 0, 100);
  lv_obj_set_style_arc_width(r_arc, UI_RS(14), LV_PART_MAIN);
  lv_obj_set_style_arc_color(r_arc, C_LINE, LV_PART_MAIN);
  lv_obj_set_style_arc_width(r_arc, UI_RS(14), LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(r_arc, true, LV_PART_INDICATOR);
  r_icon(s_area, ICON_SUN, F_ICON_S, C_AMBER, 0, 38);
  r_sol = r_lbl(s_area, F_BODY, C_TEXT, 0, 64, 130);
  r_icon(s_area, ICON_PLUG, F_ICON_S, C_BLUE, -114, 146);
  r_grid = r_lbl(s_area, F_BODY, C_TEXT, -114, 172, 84);
  lv_obj_t *ac = r_lbl(s_area, F_SMALL, C_BLUE, 114, 150, 84);
  lv_label_set_text(ac, "AC");
  r_ac = r_lbl(s_area, F_BODY, C_TEXT, 114, 172, 84);
  lv_obj_t *b = r_lbl(s_area, F_SMALL, C_TEXT2, 0, 100, 150);
  lv_label_set_text(b, "Batterie");
  r_soc = r_lbl(s_area, F_BIG, C_TEXT, 0, 122, 170);
  r_state = r_lbl(s_area, F_BODY, C_GREEN, 0, 172, 160);
  r_line = r_lbl(s_area, F_SMALL, C_TEXT2, 0, 200, 180);
  lv_obj_t *dc = r_lbl(s_area, F_SMALL, C_GREEN, 0, 246, 80);
  lv_label_set_text(dc, "DC");
  r_dc = r_lbl(s_area, F_BODY, C_TEXT, 0, 266, 130);
}

void ru_brief(const Data &d) {
  const VictronInfo &v = d.v[B_BATT];
  bool ok = d.ok[B_BATT];
  bool has_soc = ok && !isnan(v.soc) && v.soc >= 0;
  bool low = has_soc && v.soc < 15;
  lv_arc_set_value(r_arc, has_soc ? (int)lroundf(fminf(v.soc, 100)) : 0);
  lv_obj_set_style_arc_color(r_arc, low ? C_RED : C_GREEN, LV_PART_INDICATOR);
  set_txt(r_soc, !ok ? "–" : has_soc ? ui_num(v.soc, 0, "%") : ui_num(v.bat_v, 2, "V"));
  lv_obj_set_style_text_color(r_soc, low ? C_RED : C_TEXT, 0);
  float p = ok ? bat_power(v) : NAN;
  int s = sign_of(p, 5);
  set_txt(r_state, !ok ? "" : s > 0 ? tr("Laden") : s < 0 ? tr("Entladen") : tr("Ruhe"));
  lv_obj_set_style_text_color(r_state, s > 0 ? C_GREEN : s < 0 ? C_AMBER : C_TEXT2, 0);
  set_txt(r_line, ok ? ui_num(v.bat_v, 2, "V") + " · " + signed_num(p, 0, "W") : "");
  set_txt(r_sol, d.ok[B_SOLAR] ? ui_num(d.v[B_SOLAR].pv_w, 0, "W") : "–");
  bool con = grid_connected(d);
  set_txt(r_grid, !d.ok[B_GRID] ? "–" : con ? ui_num(d.v[B_GRID].ac_w, 0, "W") : tr("aus"));
  set_txt(r_ac, d.ok[B_ACLOAD] ? ui_num(d.v[B_ACLOAD].ac_w, 0, "W") : "–");
  set_txt(r_dc, d.ok[B_DC] ? ui_num(d.v[B_DC].power_w, 0, "W") : "–");
}

// ---- Uebersicht als Kompass: Batterie in der Mitte, Netz oben, Solar links, AC rechts, DC unten
lv_obj_t *r_node(int cx, int cy, const char *icon, const char *txt, lv_color_t c, lv_obj_t **val) {
  lv_obj_t *n = r_circle(s_area, cx, cy, 72, C_FIELD, C_TILE_LINE, 1);
  if (icon) {
    lv_obj_t *i = ui_icon(n, icon, F_ICON_S, c);
    lv_obj_align(i, LV_ALIGN_CENTER, 0, UI_RS(-11));
  } else {
    lv_obj_t *l = ui_label(n, txt, F_SMALL, c);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, UI_RS(-11));
  }
  *val = ui_label(n, "", F_SMALL, C_TEXT);
  lv_obj_align(*val, LV_ALIGN_CENTER, 0, UI_RS(12));
  return n;
}

void rb_overview() {
  int t = TRACK / 2;
  line_make(L_GRID, UI_RS(180) - t, UI_RS(100), UI_RS(22), true, 2, C_BLUE);
  line_make(L_SOLAR, UI_RS(100), UI_RS(180) - t, UI_RS(22), false, 2, C_AMBER);
  line_make(L_ACLOAD, UI_RS(238), UI_RS(180) - t, UI_RS(22), false, 2, C_BLUE);
  line_make(L_DC, UI_RS(180) - t, UI_RS(238), UI_RS(22), true, 2, C_GREEN);
  r_gnode = r_node(180, 64, ICON_PLUG, nullptr, C_BLUE, &r_grid);
  r_node(64, 180, ICON_SUN, nullptr, C_AMBER, &r_sol);
  r_node(296, 180, nullptr, "AC", C_BLUE, &r_ac);
  r_node(180, 296, nullptr, "DC", C_GREEN, &r_dc);
  lv_obj_t *bat = r_circle(s_area, 180, 180, 116, C_FIELD, C_GREEN, UI_RS(2));
  r_bfill = lv_obj_create(bat);
  ui_plain(r_bfill);
  lv_obj_clear_flag(r_bfill, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(r_bfill, UI_RS(116), 0);
  lv_obj_align(r_bfill, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_bg_opa(r_bfill, LV_OPA_20, 0);
  lv_obj_set_style_bg_color(r_bfill, C_GREEN, 0);
  r_soc = ui_label(bat, "", F_TITLE, C_TEXT);
  lv_obj_align(r_soc, LV_ALIGN_CENTER, 0, UI_RS(-9));
  r_bpow = ui_label(bat, "", F_SMALL, C_GREEN);
  lv_obj_align(r_bpow, LV_ALIGN_CENTER, 0, UI_RS(18));
}

void ru_overview(const Data &d) {
  const VictronInfo &v = d.v[B_BATT];
  bool ok = d.ok[B_BATT];
  bool has_soc = ok && !isnan(v.soc) && v.soc >= 0;
  bool low = has_soc && v.soc < 15;
  set_txt(r_soc, !ok ? "–" : has_soc ? ui_num(v.soc, 0, "%") : ui_num(v.bat_v, 1, "V"));
  lv_obj_align(r_soc, LV_ALIGN_CENTER, 0, UI_RS(-9));
  lv_obj_set_style_text_color(r_soc, low ? C_RED : C_TEXT, 0);
  lv_obj_set_height(r_bfill, has_soc ? (int)(UI_RS(116) * fminf(v.soc, 100) / 100) : 0);
  lv_obj_align(r_bfill, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_bg_color(r_bfill, low ? C_RED : C_GREEN, 0);
  float p = ok ? bat_power(v) : NAN;
  set_txt(r_bpow, ok ? signed_num(p, 0, "W") : "");
  lv_obj_align(r_bpow, LV_ALIGN_CENTER, 0, UI_RS(18));
  bool con = grid_connected(d);
  const VictronInfo &g = d.v[B_GRID];
  set_txt(r_grid, !d.ok[B_GRID] ? "–" : con ? ui_num(g.ac_w, 0, "W") : tr("aus"));
  lv_obj_set_style_opa(r_gnode, con ? LV_OPA_COVER : LV_OPA_50, 0);
  set_txt(r_sol, d.ok[B_SOLAR] ? ui_num(d.v[B_SOLAR].pv_w, 0, "W") : "–");
  set_txt(r_ac, d.ok[B_ACLOAD] ? ui_num(d.v[B_ACLOAD].ac_w, 0, "W") : "–");
  set_txt(r_dc, d.ok[B_DC] ? ui_num(d.v[B_DC].power_w, 0, "W") : "–");
  for (lv_obj_t *l : {r_grid, r_sol, r_ac, r_dc}) lv_obj_align(l, LV_ALIGN_CENTER, 0, UI_RS(12));
  line_flow(L_GRID, con ? sign_of(g.ac_w, 10) : 0);
  line_flow(L_SOLAR, d.ok[B_SOLAR] && d.v[B_SOLAR].pv_w > 5 ? 1 : 0);
  line_flow(L_ACLOAD, d.ok[B_ACLOAD] && d.v[B_ACLOAD].ac_w > 10 ? 1 : 0);
  line_flow(L_DC, d.ok[B_DC] ? sign_of(d.v[B_DC].power_w, 5) : 0);
}

// ---- ein Tank bzw. Sensor: ganzer Kreis fuellt sich von unten
void rb_level() {
  GxLevel l;
  for (auto &x : visible_levels())
    if (x.key == s_rkey) l = x;
  if (l.tank) {
    r_fill = lv_obj_create(s_area);
    ui_plain(r_fill);
    lv_obj_clear_flag(r_fill, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(r_fill, LCD_H_RES, 0);
    lv_obj_align(r_fill, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_opa(r_fill, LV_OPA_20, 0);
    lv_obj_set_style_bg_color(r_fill, lv_color_hex(l.color), 0);
    lv_obj_set_style_border_side(r_fill, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(r_fill, UI_RS(3), 0);
    lv_obj_set_style_border_color(r_fill, lv_color_hex(l.color), 0);
  }
  r_icon(s_area, level_icon(l), F_ICON_M, l.tank ? lv_color_hex(l.color) : C_BLUE, 0, 72);
  lv_obj_t *n = r_lbl(s_area, F_BODY, C_TEXT2, 0, 112, 240);
  set_txt(n, l.name);
  r_val = r_lbl(s_area, F_BIG, C_TEXT, 0, 140, 240);
  r_amount = r_lbl(s_area, F_BODY, C_TEXT, 0, 194, 240);
  lv_obj_t *s = r_lbl(s_area, F_SMALL, C_TEXT2, 0, 224, 220);
  set_txt(s, l.src);
}

void ru_level() {
  for (auto &l : visible_levels()) {
    if (l.key != s_rkey) continue;
    set_txt(r_val, gxov_level_value(l));
    bool low = l.tank && !l.waste && !isnan(l.pct) && l.pct < 15;
    lv_obj_set_style_text_color(r_val, low ? C_RED : C_TEXT, 0);
    set_txt(r_amount, l.tank ? l.amount : (!isnan(l.hum) ? ui_num(l.hum, 0, "%") + " " + tr("Luftfeuchte") : ""));
    if (r_fill) {
      lv_obj_set_height(r_fill, isnan(l.pct) ? 0 : (int)(LCD_V_RES * fminf(fmaxf(l.pct, 0), 100) / 100));
      lv_obj_align(r_fill, LV_ALIGN_BOTTOM_MID, 0, 0);
    }
    return;
  }
}

// ---- Meldungen: eine offene Meldung pro Bildschirm, Rand in ihrer Farbe
std::vector<CerboNote> r_open_notes() {
  std::vector<CerboNote> r;
  for (auto &n : cerbo_notes())
    if (!n.acked || n.active) r.push_back(n);
  return r;
}

void rn_ack_cb(lv_event_t *e) {
  int idx = (int)(intptr_t)lv_event_get_user_data(e);
  if (!cerbo_note_ack(idx)) ui_toast(tr("Quittieren nicht möglich – GX nicht verbunden?"));
}
void rn_next_cb(lv_event_t *) {
  s_rn++;
  s_rn_sig.clear();
  s_last = 0;
  ui_gxov_update();
}

void ru_notes() {
  std::vector<CerboNote> list = r_open_notes();
  if (list.empty()) s_rn = 0;
  else s_rn = (s_rn % (int)list.size() + (int)list.size()) % (int)list.size();
  std::string sig = std::to_string(s_rn) + "|";
  for (auto &n : list) sig += std::to_string(n.idx) + std::to_string(n.acked) + std::to_string(n.active) + n.desc + "|";
  if (sig == s_rn_sig) return;
  s_rn_sig = sig;
  lv_obj_clean(s_area);
  if (list.empty()) {
    r_icon(s_area, ICON_CHECK, F_ICON_M, C_GREEN, 0, 110);
    lv_obj_t *l = r_lbl(s_area, F_BODY, C_TEXT2, 0, 160, 240);
    lv_label_set_text(l, "Keine offenen Meldungen.");
    return;
  }
  const CerboNote &n = list[s_rn];
  lv_color_t col = n.type == 1 ? C_RED : n.type == 0 ? C_AMBER : C_BLUE;
  lv_obj_t *ring = lv_obj_create(s_area);   // Rand in der Farbe der Meldung
  ui_plain(ring);
  lv_obj_clear_flag(ring, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(ring, UI_RS(346), UI_RS(346));
  lv_obj_center(ring);
  lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(ring, UI_RS(6), 0);
  lv_obj_set_style_border_color(ring, col, 0);
  // Antippen der Flaeche: naechste Meldung
  lv_obj_t *bg = lv_obj_create(s_area);
  ui_plain(bg);
  lv_obj_set_size(bg, LCD_H_RES, LCD_V_RES);
  lv_obj_add_flag(bg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(bg, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_add_event_cb(bg, rn_next_cb, LV_EVENT_SHORT_CLICKED, nullptr);
  if (list.size() > 1) {
    char b[24];
    snprintf(b, sizeof(b), "%d %s %d", s_rn + 1, tr("von"), (int)list.size());
    set_txt(r_lbl(s_area, F_SMALL, C_TEXT2, 0, 30, 120), b);
  }
  lv_obj_t *dot = r_circle(s_area, 180, 92, 60, col, col, 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_20, 0);
  lv_obj_t *ic = ui_icon(dot, n.type == 2 ? ICON_INFO : ICON_WARNING, F_ICON_M, col);
  lv_obj_center(ic);
  lv_obj_t *lv = r_lbl(s_area, F_SMALL, col, 0, 128, 200);
  lv_label_set_text(lv, n.type == 1 ? "Alarm" : n.type == 0 ? "Warnung" : "Info");
  lv_obj_t *d = r_lbl(s_area, F_BODY, C_TEXT, 0, 152, 250);
  lv_label_set_long_mode(d, LV_LABEL_LONG_WRAP);
  lv_obj_set_height(d, 2 * lv_font_get_line_height(F_BODY));
  set_txt(d, n.desc + (n.value.empty() ? "" : " · " + n.value));
  std::string sub = n.device;
  std::string tm = note_time(n.time);
  if (!tm.empty()) sub += (sub.empty() ? "" : " · ") + tm;
  set_txt(r_lbl(s_area, F_SMALL, C_TEXT2, 0, 208, 230), sub);
  if (!n.acked) {
    lv_obj_t *btn = pill_btn(s_area, "Quittieren", rn_ack_cb, (void *)(intptr_t)n.idx, nullptr);
    lv_obj_set_style_bg_color(btn, C_AMBER, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(btn, 0), C_INK, 0);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, UI_RS(244));
#if UI_KNOB
    lv_obj_t *h = r_lbl(s_area, F_SMALL, C_TEXT3, 0, 300, 220);
    lv_label_set_text(h, "Knopf drücken = quittieren");
#endif
  } else {
    lv_obj_t *h = r_lbl(s_area, F_SMALL, C_TEXT2, 0, 252, 220);
    lv_label_set_text(h, "besteht noch");
  }
}

// ---- Einstellungen als Drehliste
void r_conf_close() {
  if (r_conf) lv_obj_del(r_conf);
  r_conf = nullptr;
  r_conf_ok = nullptr;
}
void r_conf_yes_cb(lv_event_t *) {
  auto f = r_conf_ok;
  r_conf_close();
  if (f) f();
}
void r_conf_no_cb(lv_event_t *) { r_conf_close(); }

void r_confirm(const std::string &text, std::function<void()> ok) {
  r_conf_close();
  r_conf_ok = ok;
  r_conf = lv_obj_create(s_area);
  ui_plain(r_conf);
  lv_obj_set_size(r_conf, LCD_H_RES, LCD_V_RES);
  lv_obj_add_flag(r_conf, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(r_conf, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(r_conf, C_TILE, 0);
  lv_obj_t *t = r_lbl(r_conf, F_BODY, C_TEXT, 0, 78, 250);
  lv_label_set_text(t, "Einstellung ändern?");
  lv_obj_t *x = r_lbl(r_conf, F_SMALL, C_TEXT2, 0, 112, 250);
  lv_label_set_long_mode(x, LV_LABEL_LONG_WRAP);
  set_txt(x, text);
  lv_obj_t *no = pill_btn(r_conf, "Abbrechen", r_conf_no_cb, nullptr, nullptr);
  lv_obj_align(no, LV_ALIGN_TOP_MID, UI_RS(-70), UI_RS(232));
  lv_obj_t *yes = pill_btn(r_conf, "Ändern", r_conf_yes_cb, nullptr, nullptr);
  lv_obj_set_style_bg_color(yes, C_AMBER, 0);
  lv_obj_set_style_border_width(yes, 0, 0);
  lv_obj_set_style_text_color(lv_obj_get_child(yes, 0), C_INK, 0);
  lv_obj_align(yes, LV_ALIGN_TOP_MID, UI_RS(70), UI_RS(232));
#if UI_KNOB
  lv_obj_t *h = r_lbl(r_conf, F_SMALL, C_TEXT3, 0, 290, 230);
  lv_label_set_text(h, "Drücken = ändern, Drehen = abbrechen");
#endif
}

void r_write(int idx, float value) {
  const GxmItem &it = GXM_ITEMS[idx];
  std::string path = it.path;
  auto send = [path, value]() {
    if (!cerbo_path_set(path, value)) ui_toast(tr("Nicht gesendet – GX nicht verbunden?"));
  };
  if (!set_risky(it.path)) {
    send();
    return;
  }
  CerboVal v;
  v.has = true;
  v.num = value;
  std::string txt = std::string(tr(it.label)) + ": " +
                    (it.type == GXM_SWITCH ? std::string(tr(value ? "Ein" : "Aus")) : item_text(it, v));
  r_confirm(txt, send);
}

std::vector<int> r_list() {   // Eintraege der offenen Seite (-1 = Zurueck), Ueberschriften weg
  std::vector<int> r;
  if (s_set_stack.size() > 1) r.push_back(-1);
  for (int i : set_visible())
    if (GXM_ITEMS[i].type != GXM_HEAD) r.push_back(i);
  return r;
}

std::string r_entry_text(int k, const std::vector<int> &list) {
  if (r_mode == 1) {
    const GxmItem &it = GXM_ITEMS[r_item];
    return k >= 0 && k < it.opt_n ? tr(GXM_OPTS[it.opt + k].label) : "";
  }
  if (k < 0 || k >= (int)list.size()) return "";
  return list[k] < 0 ? tr("Zurück") : tr(GXM_ITEMS[list[k]].label);
}

void r_paint() {
  if (!r_pill) return;
  std::vector<int> list = r_list();
  int n = r_mode == 1 ? GXM_ITEMS[r_item].opt_n : r_mode == 2 ? 1 : (int)list.size();
  if (n <= 0) n = 1;
  r_sel = std::max(0, std::min(r_sel, n - 1));
  if (r_mode == 0) set_txt(r_title, tr(GXM_PAGES[set_page()].title));
  else set_txt(r_title, tr(GXM_ITEMS[r_item].label));
  static const int off[4] = {-2, -1, 1, 2};
  for (int i = 0; i < 4; i++) set_txt(r_rows[i], r_mode == 2 ? "" : r_entry_text(r_sel + off[i], list));
  lv_obj_add_flag(r_psw, LV_OBJ_FLAG_HIDDEN);
  set_txt(r_pval, "");
  if (r_mode == 2) {   // Zahl einstellen
    const GxmItem &it = GXM_ITEMS[r_item];
    set_txt(r_plbl, num_txt(r_val_edit, it.dec, it.unit));
    set_txt(r_rows[1], "+");
    set_txt(r_rows[2], "\xE2\x88\x92");
  } else if (r_mode == 1) {
    const GxmItem &it = GXM_ITEMS[r_item];
    set_txt(r_plbl, r_entry_text(r_sel, list));
    CerboVal v;
    bool cur = item_val(it, v) && !v.is_str && lroundf(v.num) == GXM_OPTS[it.opt + r_sel].value;
    set_txt(r_pval, cur ? "\xE2\x80\xA2" : "");   // Punkt = aktuelle Einstellung
  } else if (list.empty()) {
    set_txt(r_plbl, tr("Der GX liefert für diese Seite (noch) keine Werte."));
  } else {
    int idx = list[r_sel];
    set_txt(r_plbl, r_entry_text(r_sel, list));
    if (idx >= 0) {
      const GxmItem &it = GXM_ITEMS[idx];
      CerboVal v;
      bool has = item_val(it, v);
      if (it.type == GXM_SWITCH && has) {
        lv_obj_clear_flag(r_psw, LV_OBJ_FLAG_HIDDEN);
        if (!v.is_str && v.num != 0) lv_obj_add_state(r_psw, LV_STATE_CHECKED);
        else lv_obj_clear_state(r_psw, LV_STATE_CHECKED);
      } else if (it.type == GXM_NAV) {
        set_txt(r_pval, "\xE2\x80\xA6");   // …
      } else if (has) {
        set_txt(r_pval, item_text(it, v));
      }
    }
  }
  lv_arc_set_range(r_pos, 0, std::max(1, n - 1));
  lv_arc_set_value(r_pos, r_sel);
}

void r_activate() {
  if (r_mode == 2) {
    int idx = r_item;
    r_mode = 0;
    r_write(idx, r_val_edit);
    r_paint();
    return;
  }
  if (r_mode == 1) {
    int idx = r_item;
    float val = (float)GXM_OPTS[GXM_ITEMS[idx].opt + r_sel].value;
    r_mode = 0;
    r_sel = 0;
    std::vector<int> list = r_list();
    for (size_t k = 0; k < list.size(); k++)
      if (list[k] == idx) r_sel = (int)k;
    r_write(idx, val);
    r_paint();
    return;
  }
  std::vector<int> list = r_list();
  if (list.empty()) return;
  int idx = list[r_sel];
  if (idx < 0) {   // Zurueck
    if (s_set_stack.size() > 1) s_set_stack.pop_back();
    r_sel = 0;
    set_watch();
    r_paint();
    return;
  }
  const GxmItem &it = GXM_ITEMS[idx];
  CerboVal v;
  switch (it.type) {
    case GXM_NAV:
      if (it.page >= 0 && s_set_stack.size() < 12) {
        s_set_stack.push_back(it.page);
        r_sel = 1;   // erster echter Punkt (0 = Zurueck)
        set_watch();
      }
      break;
    case GXM_SWITCH:
      if (item_val(it, v) && !v.is_str) r_write(idx, v.num != 0 ? 0 : 1);
      break;
    case GXM_RADIO:
      r_mode = 1;
      r_item = idx;
      r_sel = 0;
      if (item_val(it, v) && !v.is_str)
        for (int k = 0; k < it.opt_n; k++)
          if (lroundf(v.num) == GXM_OPTS[it.opt + k].value) r_sel = k;
      break;
    case GXM_SPIN:
      if (item_val(it, v) && !v.is_str) {
        r_mode = 2;
        r_item = idx;
        r_val_edit = v.num;
      }
      break;
    default: break;
  }
  r_paint();
}

void r_step(int n) {
  if (r_mode == 2) {
    const GxmItem &it = GXM_ITEMS[r_item];
    float step = it.step > 0 ? it.step : 1;
    float nv = r_val_edit + n * step;
    if (it.max > it.min) nv = fminf(fmaxf(nv, it.min), it.max);
    float q = powf(10, it.dec);
    r_val_edit = roundf(nv * q) / q;
  } else {
    r_sel += n;
  }
  r_paint();
}

void r_up_cb(lv_event_t *) { r_step(r_mode == 2 ? 1 : -1); }     // obere Haelfte: voriger Punkt bzw. Zahl +
void r_down_cb(lv_event_t *) { r_step(r_mode == 2 ? -1 : 1); }   // untere Haelfte: naechster Punkt bzw. Zahl −
void r_pill_cb(lv_event_t *) { r_activate(); }

void rb_settings() {
  if (s_set_stack.empty()) s_set_stack = {0};
  r_mode = 0;
  // Antippen oben/unten = blaettern (Runde ohne Drehknopf), Mitte = aendern
  for (int half = 0; half < 2; half++) {
    lv_obj_t *z = lv_obj_create(s_area);
    ui_plain(z);
    lv_obj_add_flag(z, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(z, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_size(z, LCD_H_RES, LCD_V_RES / 2);
    lv_obj_set_pos(z, 0, half ? LCD_V_RES / 2 : 0);
    lv_obj_add_event_cb(z, half ? r_down_cb : r_up_cb, LV_EVENT_SHORT_CLICKED, nullptr);
  }
  r_pos = lv_arc_create(s_area);   // Position in der Liste: Bogen links
  lv_obj_set_size(r_pos, UI_RS(330), UI_RS(330));
  lv_obj_center(r_pos);
  lv_obj_remove_style(r_pos, nullptr, LV_PART_KNOB);
  lv_obj_clear_flag(r_pos, LV_OBJ_FLAG_CLICKABLE);
  lv_arc_set_bg_angles(r_pos, 145, 215);
  lv_obj_set_style_arc_width(r_pos, UI_RS(4), LV_PART_MAIN);
  lv_obj_set_style_arc_color(r_pos, C_LINE, LV_PART_MAIN);
  lv_obj_set_style_arc_width(r_pos, UI_RS(4), LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(r_pos, C_AMBER, LV_PART_INDICATOR);
  r_title = r_lbl(s_area, F_SMALL, C_TEXT2, 0, 34, 220);
  r_rows[0] = r_lbl(s_area, F_SMALL, C_TEXT3, 0, 72, 220);
  r_rows[1] = r_lbl(s_area, F_BODY, C_TEXT2, 0, 104, 244);
  r_rows[2] = r_lbl(s_area, F_BODY, C_TEXT2, 0, 232, 244);
  r_rows[3] = r_lbl(s_area, F_SMALL, C_TEXT3, 0, 268, 220);
  r_pill = lv_obj_create(s_area);
  ui_plain(r_pill);
  lv_obj_add_flag(r_pill, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(r_pill, UI_RS(288), UI_RS(70));
  lv_obj_align(r_pill, LV_ALIGN_TOP_MID, 0, UI_RS(146));
  lv_obj_set_style_radius(r_pill, UI_RS(35), 0);
  lv_obj_set_style_bg_opa(r_pill, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(r_pill, C_FIELD, 0);
  lv_obj_set_style_bg_color(r_pill, C_TILE_LINE, LV_STATE_PRESSED);
  lv_obj_set_style_border_width(r_pill, 1, 0);
  lv_obj_set_style_border_color(r_pill, C_TILE_LINE, 0);
  lv_obj_add_event_cb(r_pill, r_pill_cb, LV_EVENT_SHORT_CLICKED, nullptr);
  r_plbl = ui_label(r_pill, "", F_BODY, C_TEXT);
  lv_obj_set_width(r_plbl, UI_RS(170));
  lv_label_set_long_mode(r_plbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_max_height(r_plbl, 2 * lv_font_get_line_height(F_BODY), 0);
  lv_obj_align(r_plbl, LV_ALIGN_LEFT_MID, UI_RS(22), 0);
  r_pval = ui_label(r_pill, "", F_SMALL, C_TEXT2);
  lv_obj_set_style_max_width(r_pval, UI_RS(84), 0);
  lv_label_set_long_mode(r_pval, LV_LABEL_LONG_DOT);
  lv_obj_align(r_pval, LV_ALIGN_RIGHT_MID, UI_RS(-18), 0);
  r_psw = lv_switch_create(r_pill);
  lv_obj_clear_flag(r_psw, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(r_psw, UI_RS(52), UI_RS(30));
  lv_obj_set_style_bg_color(r_psw, C_TILE_LINE, LV_PART_MAIN);
  lv_obj_set_style_bg_color(r_psw, C_AMBER, LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(r_psw, C_TEXT, LV_PART_KNOB);
  lv_obj_align(r_psw, LV_ALIGN_RIGHT_MID, UI_RS(-16), 0);
  lv_obj_t *h = r_lbl(s_area, F_SMALL, C_TEXT3, 0, 304, 230);
  lv_label_set_text(h, UI_KNOB ? "Drehen = blättern · Drücken = ändern" : "Oben/unten tippen = blättern");
  set_watch();
  r_paint();
}

// Zeiger vergessen (Eltern-Objekt ist schon geleert)
void r_reset() {
  s_rkind = -1;
  r_arc = r_soc = r_state = r_line = r_sol = r_grid = r_ac = r_dc = r_bfill = r_bpow = r_gnode = nullptr;
  r_fill = r_val = r_amount = r_ring = nullptr;
  s_rn_sig.clear();
  r_title = r_pill = r_plbl = r_pval = r_psw = r_pos = r_conf = nullptr;
  for (auto &r : r_rows) r = nullptr;
  r_conf_ok = nullptr;
  r_mode = 0;
}

void r_update() {
  switch (s_rkind) {
    case RK_BRIEF:
    case RK_OVERVIEW: {
      static Data &d = *ps_new<Data>();   // sechs VictronInfo – nicht auf den Stack, PSRAM wenn vorhanden
      d = Data();
      collect(d);
      if (s_rkind == RK_BRIEF) ru_brief(d);
      else ru_overview(d);
      break;
    }
    case RK_LEVEL: ru_level(); break;
    case RK_NOTES: ru_notes(); break;
    case RK_SETTINGS:
      if (!r_conf) r_paint();
      break;
    default: break;
  }
}
#endif   // UI_ROUND

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void ui_gxov_forget() {
  s_root = s_area = nullptr;
  for (auto &n : s_nav) n = nullptr;
  for (auto &n : s_nav_mark) n = nullptr;
  s_badge = s_badge_lbl = nullptr;
  view_reset();
}

void ui_gxov_build(lv_obj_t *parent, const std::vector<std::string> &hide) {
  ui_gxov_forget();
  s_hide = hide;
  s_root = lv_obj_create(parent);
  ui_plain(s_root);
  lv_obj_clear_flag(s_root, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(s_root, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(s_root, 0, 0);
  lv_obj_set_size(s_root, LCD_H_RES, UI_CONTENT_H);
  s_area = lv_obj_create(s_root);
  ui_plain(s_area);
  lv_obj_clear_flag(s_area, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(s_area, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(s_area, 0, 0);
  lv_obj_set_size(s_area, LCD_H_RES, VH);
  build_nav();
  build_view();
  s_last = 0;
  ui_gxov_update();
}

void ui_gxov_update() {
  if (!s_area) return;
  uint32_t now = millis();
  if (s_last && now - s_last < 250) return;   // Bluetooth meldet oft – reicht 4x pro Sekunde (Sekundentakt holt nach)
  s_last = now;
#if UI_ROUND
  r_update();
  return;
#endif
  badge_update();
  if (s_view == V_SETTINGS) {
    update_settings();
    return;
  }
  if (s_view == V_NOTES) {
    update_notes();
    return;
  }
  if (s_view == V_LEVELS) {
    update_levels();
    return;
  }
  if (s_view != V_BRIEF && s_view != V_OVERVIEW) return;
  static Data &d = *ps_new<Data>();   // sechs VictronInfo – nicht auf den Stack der Hauptschleife, PSRAM wenn vorhanden
  d = Data();
  collect(d);
  if (s_view == V_OVERVIEW) update_overview(d);
  else update_brief(d);
}

// Live-Ansicht (Browser/App): dieselben Texte wie update_overview/update_brief/update_levels/update_notes, als JSON.
// Nur im UI-Task aufrufen (ui_live). Bei Aenderungen an den Texten oben beide Stellen anpassen.
// GX-Einstellungen fuer die Live-Ansicht: eine Menueseite als JSON (wie set_visible: nur, was der GX liefert)
static void set_json(JsonObject o, int page) {
  const GxmPage &pg = GXM_PAGES[page];
  o["p"] = page;
  o["t"] = tr(pg.title);
  o["gx"] = cerbo_configured();
  JsonArray root = o["root"].to<JsonArray>();
  const GxmPage &r0 = GXM_PAGES[0];
  for (int i = 0; i < r0.count; i++) {
    const GxmItem &it = GXM_ITEMS[r0.first + i];
    if (it.type != GXM_NAV || it.page < 0) continue;
    JsonArray a = root.add<JsonArray>();
    a.add(it.page);
    a.add(tr(it.label));
  }
  JsonArray rows = o["rows"].to<JsonArray>();
  int head = -1;
  for (int i = 0; i < pg.count; i++) {
    int idx = pg.first + i;
    const GxmItem &it = GXM_ITEMS[idx];
    if (it.type == GXM_HEAD) {
      head = idx;
      continue;
    }
    CerboVal v;
    if (it.type != GXM_NAV && !item_val(it, v)) continue;
    if (head >= 0) {
      JsonObject h = rows.add<JsonObject>();
      h["k"] = (int)GXM_HEAD;
      h["l"] = tr(GXM_ITEMS[head].label);
      head = -1;
    }
    JsonObject r = rows.add<JsonObject>();
    r["i"] = idx;
    r["k"] = (int)it.type;
    r["l"] = tr(it.label);
    if (it.type == GXM_NAV) {
      r["pg"] = it.page;
      continue;
    }
    r["v"] = item_text(it, v);
    if (it.type == GXM_INFO || v.is_str || isnan(v.num)) {
      if (it.type != GXM_INFO) r["k"] = (int)GXM_INFO;   // Text statt Zahl: nur anzeigen
      continue;
    }
    r["n"] = v.num;
    if (set_risky(it.path)) r["r"] = 1;
    if (it.type == GXM_RADIO) {
      JsonArray oa = r["o"].to<JsonArray>();
      for (int k = 0; k < it.opt_n; k++) {
        JsonArray x = oa.add<JsonArray>();
        x.add(GXM_OPTS[it.opt + k].value);
        x.add(tr(GXM_OPTS[it.opt + k].label));
      }
    } else if (it.type == GXM_SPIN) {
      r["st"] = it.step;
      r["dc"] = it.dec;
      if (it.max > it.min) {
        r["mn"] = it.min;
        r["mx"] = it.max;
      }
      if (it.unit && *it.unit) r["u"] = it.unit;
    }
  }
}

void ui_gxov_live_page(int page) {   // Webserver-Task: Live-Ansicht zeigt diese Menueseite (-1 = keine)
  s_web_page = page;
  s_web_ms = millis();
}

void ui_gxov_live_sync() { web_watch_sync(); }   // UI-Task

// Webserver-Task: Wert aus der Live-Ansicht schreiben. Nur Menuepunkte, die der GX gerade liefert (offene Seite),
// nur gueltige Werte. 0 = gesendet, 1 = abgelehnt, 2 = nicht gesendet (GX nicht verbunden)
int ui_gxov_live_set(int idx, float value) {
  if (idx < 0 || idx >= (int)(sizeof(GXM_ITEMS) / sizeof(GXM_ITEMS[0])) || isnan(value) || isinf(value)) return 1;
  const GxmItem &it = GXM_ITEMS[idx];
  CerboVal v;
  if (!item_val(it, v) || v.is_str) return 1;
  if (it.type == GXM_SWITCH) {
    value = value != 0 ? 1 : 0;
  } else if (it.type == GXM_RADIO) {
    bool ok = false;
    for (int k = 0; k < it.opt_n; k++)
      if (lroundf(value) == GXM_OPTS[it.opt + k].value) ok = true;
    if (!ok) return 1;
    value = (float)lroundf(value);
  } else if (it.type == GXM_SPIN) {
    if (it.max > it.min) value = fminf(fmaxf(value, it.min), it.max);
    float q = powf(10, it.dec);
    value = roundf(value * q) / q;
  } else {
    return 1;
  }
  return cerbo_path_set(it.path, value) ? 0 : 2;
}

std::string ui_gxov_live_json() {
  static Data &d = *ps_new<Data>();   // PSRAM wenn vorhanden
  d = Data();
  collect(d);
  JsonDocument doc;
  web_watch_sync();
  if (s_web_watch >= 0) set_json(doc["set"].to<JsonObject>(), s_web_watch);
  auto box = [&](int i, const char *title, const std::string &value, const std::string &s1, const std::string &s2,
                 bool dimmed) {
    JsonObject o = doc["ov"].add<JsonObject>();
    o["k"] = d.ok[i] ? d.v[i].key : "";
    o["t"] = title;
    o["v"] = value;
    if (!s1.empty()) o["s1"] = s1;
    if (!s2.empty()) o["s2"] = s2;
    o["d"] = dimmed;
    return o;
  };
  auto rows = [&](JsonObject o, const std::vector<VictronInfo> &list, bool solar) {
    for (int r = 0; r < ROWS && r < (int)list.size(); r++) {
      const VictronInfo &v = list[r];
      float w = row_w(v);
      JsonArray a = o["rows"].add<JsonArray>();
      a.add(v.name);
      a.add(ui_num(w, 0, "W"));
      a.add(v.key);   // Zeile antippen = Fenster dieses Geraets
    }
    if (!list.empty() && (o["k"].isNull() || !strlen(o["k"] | ""))) o["k"] = list[0].key;
  };
  JsonArray fl = doc["fl"].to<JsonArray>();   // Fluss je Leitung (L_GRID, L_ACLOAD, L_BATT, L_SOLAR, L_DC): -1/0/1
  int flow[L_N] = {};
  bool con = grid_connected(d);
  {  // AC-Eingang
    const VictronInfo &v = d.v[B_GRID];
    bool lim = d.ok[B_GRID] && !isnan(v.ac_limit) && v.ac_limit > 0;
    JsonObject o = box(B_GRID, tr(source_text(con ? v.ac_source : -1)),
                       !d.ok[B_GRID] ? "–" : con ? ui_num(v.ac_w, 0, "W") : tr("Getrennt"),
                       con ? va_text(v.ac_v, v.ac_i) : "", lim ? tr("Eingangslimit") : "", !con);
    if (lim) o["p"] = ui_num(v.ac_limit, 1, "A");
    flow[L_GRID] = con ? sign_of(v.ac_w, 10) : 0;
  }
  {  // Wechselrichter/Lader
    const VictronInfo &v = d.v[B_MULTI];
    bool ok = d.ok[B_MULTI];
    float dc = NAN;
    if (ok) dc = v.kind == VIC_INVERTER ? (isnan(v.ac_w) ? NAN : -v.ac_w) : bat_power(v);
    const char *mt = ok ? mode_text(v) : nullptr;
    std::string title = ok && !cerbo_is_key(v.key) ? v.name : std::string(tr("Wechselrichter/Lader"));
    JsonObject o = box(B_MULTI, title.c_str(), ok ? tr(victron_state_text(v.state)) : "–",
                       ok && !isnan(dc) ? std::string(tr("DC")) + " " + signed_num(dc, 0, "W") : "",
                       mt && strlen(mt) <= 4 ? tr("Modus") : "", !ok);
    if (mt) {
      o["p"] = tr(mt);
      o["pa"] = strcmp(mt, "Aus") != 0;
    }
    flow[L_BATT] = ok ? sign_of(dc, 10) : 0;
  }
  {  // AC-Verbraucher
    const VictronInfo &v = d.v[B_ACLOAD];
    bool ok = d.ok[B_ACLOAD];
    box(B_ACLOAD, tr("AC-Verbraucher"), ok ? ui_num(v.ac_w, 0, "W") : "–", ok ? va_text(v.ac_v, v.ac_i) : "", "", !ok);
    flow[L_ACLOAD] = ok && !isnan(v.ac_w) && v.ac_w > 10 ? 1 : 0;
  }
  {  // Solar
    const VictronInfo &v = d.v[B_SOLAR];
    bool ok = d.ok[B_SOLAR];
    JsonObject o = box(B_SOLAR, tr("Solar"), ok ? ui_num(v.pv_w, 0, "W") : "–",
                       ok && v.state >= 0 ? tr(victron_state_text(v.state)) : "",
                       ok && !isnan(v.yield_kwh) ? std::string(tr("Heute")) + " " + ui_num(v.yield_kwh, 2, "kWh") : "", !ok);
    rows(o, d.mppt, true);
    flow[L_SOLAR] = ok && !isnan(v.pv_w) && v.pv_w > 5 ? 1 : 0;
  }
  float bp = NAN;
  int bs = 0;
  {  // Batterie
    const VictronInfo &v = d.v[B_BATT];
    bool ok = d.ok[B_BATT];
    bool has_soc = ok && !isnan(v.soc) && v.soc >= 0;
    bp = ok ? bat_power(v) : NAN;
    bs = sign_of(bp, 5);
    std::string title = ok && !cerbo_is_key(v.key) ? v.name : std::string(tr("Batterie"));
    JsonObject o = box(B_BATT, title.c_str(), !ok ? "–" : has_soc ? ui_num(v.soc, 0, "%") : ui_num(v.bat_v, 2, "V"),
                       !ok ? "" : bs > 0 ? tr("Laden") : bs < 0 ? tr("Entladen") : tr("Ruhe"),
                       ok && bs < 0 ? remaining_text(v.remaining_min) : "", !ok);
    if (has_soc) o["f"] = (int)lroundf(fminf(v.soc, 100));
    o["lo"] = has_soc && v.soc < 15;
    o["sc"] = bs > 0 ? "g" : bs < 0 ? "a" : "";
    JsonArray st = o["st"].to<JsonArray>();
    st.add(ok ? ui_num(v.bat_v, 2, "V") : "–");
    st.add(ok ? signed_num(v.bat_i, 1, "A") : "–");
    st.add(ok ? signed_num(bp, 0, "W") : "–");
  }
  {  // DC-Verbraucher
    const VictronInfo &v = d.v[B_DC];
    bool ok = d.ok[B_DC];
    JsonObject o = box(B_DC, tr("DC-Verbraucher"), ok ? ui_num(v.power_w, 0, "W") : "–",
                       ok ? va_text(v.bat_v, v.bat_i) : "", "", !ok);
    flow[L_DC] = ok ? sign_of(v.power_w, 5) : 0;
  }
  {  // DC-Lader (Orion, Lichtmaschine, DC-Generator) – Aufteilung links unten wie am Panel ("om")
    if (d.ok[B_SOLAR]) s_seen_sol = true;
    if (!d.dcdc.empty()) s_seen_dc = true;
    doc["om"] = ov_mode();
    bool any = !d.dcdc.empty();
    float w = NAN;
    for (auto &x : d.dcdc) {
      float xw = row_w(x);
      if (!isnan(xw)) w = (isnan(w) ? 0 : w) + xw;
    }
    std::string title = d.dcdc.size() == 1 ? d.dcdc[0].name : std::string(tr("DC-Lader"));
    std::string st = any && d.dcdc[0].state >= 0 ? tr(victron_state_text(d.dcdc[0].state)) : "";
    JsonObject o = box(B_DCSRC, title.c_str(), any ? ui_num(w, 0, "W") : "–", st, "", !any);
    rows(o, d.dcdc, false);
    flow[L_DCSRC] = any && !isnan(w) && w > 5 ? 1 : 0;
  }
  for (int i = 0; i < L_N; i++) fl.add(flow[i]);
  bool any = false;
  for (bool o : d.ok) any |= o;
  doc["any"] = any;
  {  // Kurzinfo: Ring und vier Karten (Hoechstwerte wie am Panel)
    const VictronInfo &v = d.v[B_BATT];
    bool ok = d.ok[B_BATT];
    bool has_soc = ok && !isnan(v.soc) && v.soc >= 0;
    JsonObject r = doc["br"]["ring"].to<JsonObject>();
    if (has_soc) r["f"] = (int)lroundf(fminf(v.soc, 100));
    r["lo"] = has_soc && v.soc < 15;
    r["v"] = !ok ? "–" : has_soc ? ui_num(v.soc, 0, "%") : ui_num(v.bat_v, 2, "V");
    r["st"] = !ok ? "" : bs > 0 ? tr("Laden") : bs < 0 ? tr("Entladen") : tr("Ruhe");
    r["sc"] = bs > 0 ? "g" : bs < 0 ? "a" : "";
    r["ln"] = ok ? ui_num(v.bat_v, 2, "V") + " · " + signed_num(v.bat_i, 1, "A") + " · " + signed_num(bp, 0, "W") : "";
    r["rem"] = ok && bs < 0 ? remaining_text(v.remaining_min) : "";
    JsonArray cards = doc["br"]["cards"].to<JsonArray>();
    auto card = [&](const char *title, const std::string &value, const std::string &side, float bar,
                    const std::string &sub, bool dimmed, const std::string &key) {
      JsonObject c = cards.add<JsonObject>();
      c["t"] = title;
      c["v"] = value;
      c["side"] = side;
      c["bar"] = isnan(bar) ? 0.0f : fmaxf(0, fminf(1, bar));
      c["sub"] = sub;
      c["d"] = dimmed;
      c["k"] = key;
    };
    {
      const VictronInfo &s = d.v[B_SOLAR];
      bool o = d.ok[B_SOLAR];
      float pk = peak(0, o ? s.pv_w : NAN);
      card(tr("Solar"), o ? ui_num(s.pv_w, 0, "W") : "–",
           o && !isnan(s.yield_kwh) ? std::string(tr("Heute")) + " " + ui_num(s.yield_kwh, 2, "kWh") : "",
           o ? s.pv_w / pk : 0, o ? std::string(tr("Höchstwert")) + " " + ui_num(pk, 0, "W") : "", !o, o ? s.key : "");
    }
    {
      const VictronInfo &g = d.v[B_GRID];
      bool lim = d.ok[B_GRID] && !isnan(g.ac_limit) && g.ac_limit > 0;
      float frac = NAN;
      if (con && lim && !isnan(g.ac_i)) frac = fabsf(g.ac_i) / g.ac_limit;
      else if (con) frac = fabsf(g.ac_w) / peak(1, fabsf(g.ac_w));
      card(tr(source_text(con ? g.ac_source : -1)), !d.ok[B_GRID] ? "–" : con ? ui_num(g.ac_w, 0, "W") : tr("Getrennt"),
           lim ? std::string(tr("Limit")) + " " + ui_num(g.ac_limit, 1, "A") : "", con ? frac : 0,
           con && lim && !isnan(g.ac_i) ? ui_num(fabsf(g.ac_i), 1, "A") + " " + tr("vom Limit") : "", !con,
           d.ok[B_GRID] ? g.key : "");
    }
    {
      const VictronInfo &a = d.v[B_ACLOAD];
      bool o = d.ok[B_ACLOAD];
      float pk = peak(2, o ? a.ac_w : NAN);
      card(tr("AC-Verbraucher"), o ? ui_num(a.ac_w, 0, "W") : "–", o ? va_text(a.ac_v, NAN) : "", o ? a.ac_w / pk : 0,
           o ? std::string(tr("Höchstwert")) + " " + ui_num(pk, 0, "W") : "", !o, o ? a.key : "");
    }
    {
      const VictronInfo &c = d.v[B_DC];
      bool o = d.ok[B_DC];
      float pk = peak(3, o ? c.power_w : NAN);
      card(tr("DC-Verbraucher"), o ? ui_num(c.power_w, 0, "W") : "–",
           o && !isnan(c.bat_i) ? ui_num(fabsf(c.bat_i), 1, "A") : "", o ? c.power_w / pk : 0,
           o ? std::string(tr("Höchstwert")) + " " + ui_num(pk, 0, "W") : "", !o, o ? c.key : "");
    }
  }
  // Fuellstaende: alle; die Live-Ansicht blendet die auf der Seite abgewaehlten (pg.hide) selbst aus
  JsonArray lv = doc["lv"].to<JsonArray>();
  std::vector<GxLevel> all = gxov_levels();
  hide_same_src(all);   // no-op ausser im P4-800x480-Build
  for (auto &l : all) {
    JsonObject o = lv.add<JsonObject>();
    o["k"] = l.key;
    o["n"] = l.name;
    o["v"] = gxov_level_value(l);
    o["tank"] = l.tank;
    if (l.tank && !isnan(l.pct)) o["f"] = (int)lroundf(fmaxf(0, fminf(100, l.pct)));
    o["lo"] = l.tank && !l.waste && !isnan(l.pct) && l.pct < 15;
    o["c"] = l.color;
    o["ic"] = l.icon;
    o["sub"] = l.tank ? l.amount : (!isnan(l.hum) ? ui_num(l.hum, 0, "%") + " " + tr("Luftfeuchte") : l.src);
  }
  // Meldungen vom GX (neueste zuerst)
  doc["gxok"] = (bool)cerbo_configured();
  doc["nun"] = cerbo_notes_unacked();
  JsonArray nt = doc["nt"].to<JsonArray>();
  for (auto &n : cerbo_notes()) {
    JsonObject o = nt.add<JsonObject>();
    o["i"] = n.idx;
    o["ty"] = n.type;
    o["a"] = n.active;
    o["q"] = n.acked;
    o["d"] = n.desc + (n.value.empty() ? "" : " · " + n.value);
    std::string sub = tr(n.type == 1 ? "Alarm" : n.type == 0 ? "Warnung" : "Info");
    if (!n.device.empty()) sub += " · " + n.device;
    std::string tm = note_time(n.time);
    if (!tm.empty()) sub += " · " + tm;
    if (n.active) sub += std::string(" · ") + tr("besteht noch");
    o["s"] = sub;
  }
  std::string out;
  serializeJson(doc, out);
  return out;
}

#if UI_ROUND
int ui_gxov_round_pages(const std::vector<std::string> &hide) {
  s_hide = hide;
  return (int)r_pages().size();
}

void ui_gxov_round_build(lv_obj_t *parent, const std::vector<std::string> &hide, int page) {
  ui_gxov_forget();
  s_hide = hide;
  std::vector<RPage> pages = r_pages();
  if (page < 0 || page >= (int)pages.size()) page = 0;
  s_root = s_area = lv_obj_create(parent);
  ui_plain(s_area);
  lv_obj_clear_flag(s_area, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(s_area, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_pos(s_area, 0, 0);
  lv_obj_set_size(s_area, LCD_H_RES, LCD_V_RES);
  s_rkind = pages[page].kind;
  s_rkey = pages[page].key;
  switch (s_rkind) {
    case RK_BRIEF: rb_brief(); break;
    case RK_OVERVIEW: rb_overview(); break;
    case RK_LEVEL: rb_level(); break;
    case RK_SETTINGS: rb_settings(); break;
    default: break;   // Meldungen baut ru_notes beim ersten Aktualisieren
  }
  s_last = 0;
  ui_gxov_update();
}

// Drehknopf (steps: Rasten, button: 1 kurz, 2 lang). true = verbraucht, sonst wechselt ui_main das Geraet.
bool ui_gxov_round_knob(int steps, int button) {
  if (!s_area) return false;
  if (s_rkind == RK_SETTINGS) {
    if (r_conf) {   // Rueckfrage: Druecken = aendern, Drehen = abbrechen
      if (button == 1) r_conf_yes_cb(nullptr);
      else r_conf_close();
      return true;
    }
    if (button == 2) {   // lang: Auswahl/Zahl verlassen bzw. eine Seite zurueck
      if (r_mode) r_mode = 0;
      else if (s_set_stack.size() > 1) {
        s_set_stack.pop_back();
        r_sel = 0;
        set_watch();
      }
      r_paint();
      return true;
    }
    if (steps) r_step(steps);
    if (button == 1) r_activate();
    return true;
  }
  if (s_rkind == RK_NOTES && button == 1) {   // Druecken: quittieren bzw. naechste Meldung
    std::vector<CerboNote> list = r_open_notes();
    if (list.empty()) return false;
    const CerboNote &n = list[s_rn % (int)list.size()];
    if (!n.acked) {
      if (!cerbo_note_ack(n.idx)) ui_toast(tr("Quittieren nicht möglich – GX nicht verbunden?"));
    } else {
      s_rn++;
      s_rn_sig.clear();
    }
    s_last = 0;
    ui_gxov_update();
    return true;
  }
  return false;
}
#endif   // UI_ROUND

#endif   // WITH_GXOV
