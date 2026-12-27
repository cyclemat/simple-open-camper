// Heizung als ganze Seite – siehe ui_heatpage.h
#include "ui_heatpage.h"
#if WITH_HEATPAGE
#include <Arduino.h>
#include <math.h>
#include "ui_internal.h"
#include "theme.h"
#include "../i18n/i18n.h"
#include "../layout.h"
#include "../truma_cpplus.h"
#include "../truma_combi.h"
#include "../truma_errtext.h"
#include "../truma_inetbox.h"
#include "../panelsat.h"
#include "../z2m.h"

// Masse sind fuer 1024 x 600 gebaut; hochkant (600 x 1024) gilt die lange Seite, die Felder stehen dann untereinander
#define GS(v) ((v) * (UI_PORTRAIT ? LCD_V_RES : LCD_H_RES) / 1024)

namespace {
struct HeatPageUi {
  lv_obj_t *root = nullptr, *title = nullptr, *src = nullptr, *status = nullptr, *chips = nullptr;
  lv_obj_t *room_v = nullptr, *room_sub = nullptr, *room_ctl = nullptr, *flame = nullptr, *room_side = nullptr;
  lv_obj_t *water_v = nullptr, *water_sub = nullptr, *water_ctl = nullptr, *water_side = nullptr;
  lv_obj_t *en_v = nullptr, *en_sub = nullptr, *en_ctl = nullptr;
  lv_obj_t *ex_box = nullptr;   // EisEx-Knopf (nur mit zugeordnetem Schalter)
  std::string key, ex_key;
  float target = NAN;            // am Panel eingestellt, noch nicht gesendet
  lv_timer_t *timer = nullptr;
  uint32_t sig = 0, chip_sig = 0, ex_sig = 0;
};
HeatPageUi s_p;
}  // namespace

static bool current(TrumaHeatInfo &h) {
  if (!s_p.root || !ui_heat_get(s_p.key, h)) return false;
  if (!h.has) {
    ui_toast("Noch kein Status vom Bedienteil – bitte kurz warten.");
    return false;
  }
  return true;
}

// ---------------------------------------------------------------- Bedienung
static void send_target(lv_timer_t *t) {
  s_p.timer = nullptr;
  lv_timer_del(t);
  TrumaHeatInfo h;
  if (!s_p.root || !ui_heat_get(s_p.key, h)) return;
  if (truma_heat_venting(h)) ui_heat_cmd_vent(s_p.key, (uint8_t)s_p.target);
  else ui_heat_cmd_heat(s_p.key, true, s_p.target, h.heat_mode);
  s_p.target = NAN;
}

static void onoff_cb(lv_event_t *) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  ui_heat_cmd_heat(s_p.key, !h.heat_on, isnan(h.room_target) ? 20 : h.room_target, h.heat_mode);
}

static void step_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  int dir = (int)(intptr_t)lv_event_get_user_data(e);
  if (truma_heat_venting(h)) {   // Lueften: Stufe 1..10 statt Temperatur
    float v = (!isnan(s_p.target) ? s_p.target : h.vent_level) + dir;
    s_p.target = v < 1 ? 1 : v > 10 ? 10 : v;
  } else {
    float base = !isnan(s_p.target) ? s_p.target : isnan(h.room_target) ? 20 : h.room_target;
    s_p.target = truma_heat_next(h, base, dir);
  }
  // erst senden, wenn eine Weile nicht mehr getippt wurde
  if (s_p.timer) lv_timer_reset(s_p.timer);
  else s_p.timer = lv_timer_create(send_target, 1500, nullptr);
  s_p.sig = 0;
  ui_heatpage_update();
}

static void mode_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  if (s_p.timer) {   // angefangene Temperatur/Stufe verwerfen: sie gehoert zum alten Modus
    lv_timer_del(s_p.timer);
    s_p.timer = nullptr;
  }
  s_p.target = NAN;
  ui_heat_cmd_heat(s_p.key, true, isnan(h.room_target) ? 20 : h.room_target, (uint8_t)(intptr_t)lv_event_get_user_data(e));
}

// Boiler ein/aus (quadratischer Knopf neben der Temperatur): an = Eco
static void water_power_cb(lv_event_t *) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  ui_heat_cmd_water(s_p.key, h.water == TW_OFF ? TW_ECO : TW_OFF);
}

static void water_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  ui_heat_cmd_water(s_p.key, (TrumaWater)(intptr_t)lv_event_get_user_data(e));
}

// Energie: 0 Gas, 1 Mix 900, 2 Mix 1800, 3 Elektro 900, 4 Elektro 1800
// Klima: Luefterstufe (zweites Feld statt Boiler)
static void fan_cb(lv_event_t *e) {
  ui_heat_cmd_fan(s_p.key, (uint8_t)(intptr_t)lv_event_get_user_data(e));
}

static void energy_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  static const TrumaEnergy E[5] = {TE_GAS, TE_MIX, TE_MIX, TE_ELECTRIC, TE_ELECTRIC};
  static const uint16_t P[5] = {0, 900, 1800, 900, 1800};
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  ui_heat_cmd_energy(s_p.key, E[i], P[i]);
}

// Combi direkt: Stoerung zuruecksetzen – gefaehrlich genug fuer langes Druecken
static void reset_cb(lv_event_t *e) {
  if (lv_event_get_code(e) == LV_EVENT_SHORT_CLICKED) {
    ui_toast("Zum Zurücksetzen lange drücken.");
    return;
  }
  if (cpplus_is_combi()) {
    combi_reset_error();
    ui_toast("Störung wird zurückgesetzt – die Combi ist dafür kurz aus.");
  }
}

// Klartext zur Truma-Fehlernummer (SD-Karte)
static void err_cb(lv_event_t *) {
  TrumaHeatInfo h;
  if (ui_heat_get(s_p.key, h)) ui_heat_err_popup(h);
}

// EisEx (Reglerheizung Truma DuoControl/MonoControl CS): zugeordneter Schalter bzw. Relais.
// Rueckgabe: 0 = Geraet fehlt, 1 = nicht erreichbar, 2 = ok; on = Schaltzustand
static int ex_state(bool &on) {
  on = false;
  if (s_p.ex_key.empty()) return 0;
  if (panelsat_is_point_key(s_p.ex_key)) {
    SatPoint p;
    if (!panelsat_point_get(s_p.ex_key, p) || p.kind != SP_SWITCH) return 0;
    on = p.on;
    return p.ok ? 2 : 1;
  }
  ControlView v;
  if (!z2m_get(s_p.ex_key, v)) return 0;
  on = v.on;
  return v.online ? 2 : 1;
}

static void ex_update();
static void bubble_all(lv_obj_t *o);

static void ex_cb(lv_event_t *) {
  bool on;
  int st = ex_state(on);
  if (st == 0) {
    ui_toast("EisEx: Der zugeordnete Schalter fehlt – im Webeditor bei der Heizungsseite neu wählen.");
    return;
  }
  std::string err;
  if (!ui_tile_switch(s_p.ex_key, !on, &err)) {
    ui_toast(err.empty() ? "EisEx: Schalten hat nicht geklappt." : err.c_str());
    return;
  }
  ui_toast(on ? "EisEx wird ausgeschaltet …" : "EisEx wird eingeschaltet …");
  s_p.ex_sig = 0;   // Knopf beim naechsten Durchlauf neu (Zustand kommt mit der Rueckmeldung)
}

static void ex_update() {
  if (!s_p.ex_box) return;
  bool on;
  int st = ex_state(on);
  uint32_t sig = 1 + (uint32_t)st * 2 + (on ? 1 : 0);
  if (sig == s_p.ex_sig) return;
  s_p.ex_sig = sig;
  lv_obj_clean(s_p.ex_box);
  const char *txt = st == 0 ? "EisEx: Schalter fehlt" : on ? "EisEx an" : "EisEx aus";
  lv_obj_t *b = ui_button(s_p.ex_box, ICON_SNOWFLAKE, txt, st != 0 && on, ex_cb, nullptr);
  int h = GS(50) < 48 ? 48 : GS(50);   // grosse Tippflaeche auch auf kleinen Bildschirmen
  lv_obj_set_height(b, h);
  lv_obj_set_style_pad_hor(b, GS(16), 0);
  lv_obj_set_style_opa(b, st == 2 ? LV_OPA_COVER : LV_OPA_50, 0);   // nicht erreichbar: halbe Deckkraft
  bubble_all(s_p.ex_box);
}

// ---------------------------------------------------------------- Aufbau
// Wischen links/rechts muss bis zur Seite durchkommen (Seitenwechsel in ui_main.cpp): alle Flaechen und Knoepfe
// reichen Gesten an ihr Elternobjekt weiter – wie in ui_gxov.cpp
static void bubble_all(lv_obj_t *o) {
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  uint32_t n = lv_obj_get_child_cnt(o);
  for (uint32_t i = 0; i < n; i++) bubble_all(lv_obj_get_child(o, i));
}

static lv_obj_t *small_btn(lv_obj_t *parent, const char *icon, const char *text, bool on, lv_event_cb_t cb, void *ud) {
  lv_obj_t *b = ui_button(parent, icon, text, on, cb, ud);
  lv_obj_set_height(b, GS(50));
  lv_obj_set_style_pad_hor(b, GS(16), 0);
  return b;
}

// Quadratischer Ein/Aus-Knopf neben dem grossen Wert
static lv_obj_t *power_btn(lv_obj_t *parent, bool on, lv_event_cb_t cb) {
  int s = GS(64) < 56 ? 56 : GS(64);   // grosse Tippflaeche auch auf kleinen Bildschirmen
  lv_obj_t *b = ui_button(parent, ICON_POWER, nullptr, on, cb, nullptr);
  lv_obj_set_size(b, s, s);
  lv_obj_set_style_pad_hor(b, 0, 0);
  return b;
}

// Zeile in den Bedienelementen eines Felds (bricht um, wenn der Platz nicht reicht)
static lv_obj_t *ctl_line(lv_obj_t *ctl, bool center) {
  lv_obj_t *r = lv_obj_create(ctl);
  ui_plain(r);
  lv_obj_set_size(r, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_flex_align(r, center ? LV_FLEX_ALIGN_CENTER : LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, GS(8), 0);
  lv_obj_set_style_pad_row(r, GS(8), 0);
  return r;
}

static lv_obj_t *card(lv_obj_t *row, const char *icon, const char *title, lv_color_t col, lv_obj_t **val,
                      lv_obj_t **sub, lv_obj_t **ctl, lv_obj_t **ic_out = nullptr, lv_obj_t **side = nullptr) {
  lv_obj_t *c = lv_obj_create(row);
  ui_plain(c);
#if UI_PORTRAIT
  lv_obj_set_size(c, lv_pct(100), LV_SIZE_CONTENT);   // untereinander, so hoch wie der Inhalt
#else
  lv_obj_set_flex_grow(c, 1);
  lv_obj_set_height(c, lv_pct(100));
#endif
  lv_obj_set_style_bg_color(c, C_TILE, 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(c, C_TILE_LINE, 0);
  lv_obj_set_style_border_width(c, 1, 0);
  lv_obj_set_style_radius(c, 18, 0);
  lv_obj_set_style_pad_all(c, GS(18), 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(c, GS(6), 0);
  lv_obj_t *head = lv_obj_create(c);
  ui_plain(head);
  lv_obj_set_size(head, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(head, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(head, GS(10), 0);
  lv_obj_t *ic = ui_icon(head, icon, F_ICON_S, col);
  if (ic_out) *ic_out = ic;
  ui_label(head, title, F_BODY, C_TEXT2);
  // grosser Wert, rechts daneben Platz fuer den Ein/Aus-Knopf
  lv_obj_t *vr = lv_obj_create(c);
  ui_plain(vr);
  lv_obj_set_size(vr, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(vr, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(vr, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(vr, GS(10), 0);
  *val = ui_label(vr, "–", F_BIG, C_TEXT);
  lv_obj_set_flex_grow(*val, 1);
  if (side) {
    *side = lv_obj_create(vr);
    ui_plain(*side);
    lv_obj_set_size(*side, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  }
  *sub = ui_label(c, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(*sub, LV_LABEL_LONG_DOT);
  lv_obj_set_width(*sub, lv_pct(100));
  lv_obj_t *sp = lv_obj_create(c);   // Abstand: Bedienelemente unten im Feld
  ui_plain(sp);
  lv_obj_set_width(sp, 1);
  lv_obj_set_flex_grow(sp, 1);
  *ctl = lv_obj_create(c);
  ui_plain(*ctl);
  lv_obj_set_size(*ctl, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(*ctl, LV_FLEX_FLOW_COLUMN);   // Zeilen: Temperatur einstellen, darunter die Stufen
  lv_obj_set_style_pad_row(*ctl, GS(8), 0);
  return c;
}

void ui_heatpage_forget() {
  if (s_p.timer) lv_timer_del(s_p.timer);
  if (s_p.key == TRUMA_HEAT_KEY_INETBOX && inetbox_enabled()) inetbox_demand(false);   // Bei Bedarf: Box freigeben
  s_p = HeatPageUi();
}

// CP Plus bzw. Combi direkt zuerst, dann iNet X, iNet Box, Alde (ui_heat_list); eine Klimaanlage nur, wenn es
// keine Heizung gibt
static size_t pick(const std::vector<TrumaHeatInfo> &list) {
  for (size_t i = 0; i < list.size(); i++)
    if (!list[i].aircon) return i;
  return 0;
}

std::string ui_heatpage_key() {
  std::vector<TrumaHeatInfo> list = ui_heat_list();
  return list.empty() ? std::string() : list[pick(list)].key;
}

void ui_heatpage_build(lv_obj_t *parent, const std::string &eisex) {
  ui_heatpage_forget();
  s_p.ex_key = eisex;
  std::vector<TrumaHeatInfo> list = ui_heat_list();
  if (!list.empty()) truma_errtext_example();   // SD-Karte ohne Fehlertext-Datei: kleine Beispieldatei anlegen
  lv_obj_t *root = lv_obj_create(parent);
  ui_plain(root);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  lv_obj_set_style_pad_all(root, GS(16), 0);
  lv_obj_set_style_pad_bottom(root, GS(28), 0);   // Platz fuer die Seitenpunkte
  lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(root, GS(12), 0);
  s_p.root = root;
  if (list.empty()) {
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_icon(root, ICON_HEATER, F_ICON_L, C_TEXT3);
    lv_obj_t *l = ui_label(root, "Keine Heizung eingeschaltet – in der Weboberfläche unter Gas/Heizung einrichten.",
                           F_BODY, C_TEXT2);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    if (!s_p.ex_key.empty()) {   // EisEx geht auch ohne eingerichtete Heizung
      s_p.ex_box = lv_obj_create(root);
      ui_plain(s_p.ex_box);
      lv_obj_set_size(s_p.ex_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
      ex_update();
    }
    bubble_all(root);
    return;
  }
  size_t sel = pick(list);
  s_p.key = list[sel].key;
  bool ac = list[sel].aircon;
  if (s_p.key == TRUMA_HEAT_KEY_INETBOX) inetbox_demand(true);
  // Kopf: Name, Quelle, Zustand
  lv_obj_t *head = lv_obj_create(root);
  ui_plain(head);
  lv_obj_set_size(head, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(head, UI_PORTRAIT ? LV_FLEX_FLOW_ROW_WRAP : LV_FLEX_FLOW_ROW);   // hochkant: Zustand/EisEx ggf. darunter
  lv_obj_set_flex_align(head, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(head, GS(12), 0);
  lv_obj_set_style_pad_row(head, GS(6), 0);
  ui_icon(head, ac ? ICON_SNOWFLAKE : ICON_HEATER, F_ICON_M, ac ? C_BLUE : C_AMBER);
  s_p.title = ui_label(head, ac ? "Klima" : "Heizung", F_TITLE, C_TEXT);
  s_p.src = ui_label(head, "", F_SMALL, C_TEXT3);
  lv_obj_set_flex_grow(s_p.src, 1);
  s_p.status = ui_label(head, "", F_BODY, C_TEXT2);
  lv_label_set_long_mode(s_p.status, LV_LABEL_LONG_DOT);   // ganzer Text steht bei einer Stoerung im Chip darunter
  lv_obj_set_style_max_width(s_p.status, lv_pct(UI_PORTRAIT ? 100 : s_p.ex_key.empty() ? 45 : 32), 0);
  if (!s_p.ex_key.empty()) {   // EisEx-Knopf ganz rechts im Kopf
    s_p.ex_box = lv_obj_create(head);
    ui_plain(s_p.ex_box);
    lv_obj_set_size(s_p.ex_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_left(s_p.ex_box, GS(8), 0);
  }
  // drei Felder
  lv_obj_t *row = lv_obj_create(root);
  ui_plain(row);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_flex_grow(row, 1);
#if UI_PORTRAIT   // hochkant: Felder untereinander; reicht die Hoehe nicht, laesst sich der Bereich senkrecht schieben
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(row, GS(14), 0);
  lv_obj_add_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(row, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(row, LV_SCROLLBAR_MODE_OFF);
#else
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(row, GS(14), 0);
#endif
  card(row, ac ? ICON_SNOWFLAKE : ICON_FLAME, "Raum", ac ? C_BLUE : C_AMBER, &s_p.room_v, &s_p.room_sub, &s_p.room_ctl,
       &s_p.flame, &s_p.room_side);
  // Klimaanlage: zweites Feld = Luefter statt Boiler
  card(row, ac ? ICON_FAN : ICON_DROP, ac ? "Lüfter" : "Boiler", C_BLUE, &s_p.water_v, &s_p.water_sub, &s_p.water_ctl,
       nullptr, &s_p.water_side);
  card(row, ICON_LIGHTNING, "Energie", C_GREEN, &s_p.en_v, &s_p.en_sub, &s_p.en_ctl);
  // Zustand und Meldungen
  s_p.chips = lv_obj_create(root);
  ui_plain(s_p.chips);
  lv_obj_set_size(s_p.chips, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(s_p.chips, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_flex_align(s_p.chips, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(s_p.chips, GS(8), 0);
  lv_obj_set_style_pad_row(s_p.chips, GS(6), 0);
  ui_heatpage_update();
  bubble_all(root);
}

// Kleines Merkmal unten (Pille): Symbol + Text in einer Farbe
static void chip(const char *icon, const char *text, lv_color_t col) {
  lv_obj_t *c = lv_obj_create(s_p.chips);
  ui_plain(c);
  // lange Meldungen (z. B. ganzer Satz der iNet Box) brechen um statt ueber den Rand zu laufen
  lv_obj_set_size(c, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_min_height(c, GS(40), 0);
  lv_obj_set_style_max_width(c, lv_pct(100), 0);
  lv_obj_set_style_pad_ver(c, GS(6), 0);
  lv_obj_set_style_bg_color(c, C_FIELD, 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_pad_hor(c, GS(14), 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(c, GS(8), 0);
  if (icon) ui_icon(c, icon, F_ICON_S, col);
  lv_obj_t *l = ui_label(c, text, F_SMALL, col);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_max_width(l, LCD_H_RES - GS(160), 0);   // Bildschirm minus Rand, Symbol und Polster
}

static const char *state_text(uint8_t s) {
  switch (s) {
    case 1: return "Combi bereit";
    case 2: return "Combi an";
    case 3: return "Combi fährt herunter";
    case 4: return "Combi fährt hoch";
    default: return "Combi: kein Zustand";
  }
}

static void build_controls(const TrumaHeatInfo &h) {
  // Raum: Ein/Aus neben der Temperatur, darunter Solltemperatur, darunter die Stufen
  lv_obj_clean(s_p.room_side);
  power_btn(s_p.room_side, h.heat_on, onoff_cb);
  lv_obj_t *c = s_p.room_ctl;
  lv_obj_clean(c);
  lv_obj_t *r = ctl_line(c, true);
  ui_icon_button(r, ICON_LEFT, step_cb, (void *)(intptr_t)-1, GS(50));
  float t = !isnan(s_p.target) ? s_p.target : truma_heat_venting(h) ? h.vent_level : h.room_target;
  std::string tt = truma_heat_venting(h) ? ui_vent_text((int)t) : ui_heat_target_text(h, t);
  lv_obj_t *tl = ui_label(r, tt.c_str(), F_TITLE, isnan(s_p.target) ? C_TEXT : C_AMBER);
  lv_obj_set_style_min_width(tl, GS(110), 0);
  lv_obj_set_style_text_align(tl, LV_TEXT_ALIGN_CENTER, 0);
  ui_icon_button(r, ICON_RIGHT, step_cb, (void *)(intptr_t)1, GS(50));
  if (h.mode_count > 1) {
    r = ctl_line(c, false);
    for (int i = 0; i < h.mode_count; i++)
      small_btn(r, nullptr, h.mode_names[i], h.heat_on && h.heat_mode == i, mode_cb, (void *)(intptr_t)i);
  }
  // Boiler: Ein/Aus neben der Temperatur, darunter die Stufen (Klima: Luefterstufen)
  lv_obj_clean(s_p.water_side);
  c = s_p.water_ctl;
  lv_obj_clean(c);
  r = ctl_line(c, false);
  if (h.aircon || !h.has_water) {
    for (int i = 0; i < h.fan_count; i++)
      small_btn(r, nullptr, h.fan_names[i] ? h.fan_names[i] : "", h.fan == i, fan_cb, (void *)(intptr_t)i);
    if (!h.fan_count) ui_label(r, "Keine Lüfterwahl", F_SMALL, C_TEXT3);
  }
  if (!h.aircon && h.has_water) power_btn(s_p.water_side, h.water != TW_OFF, water_power_cb);
  for (int w = TW_ECO; w <= TW_BOOST && !h.aircon && h.has_water; w++) {
    if ((w == TW_BOOST && !h.water_boost) || (w == TW_HOT && !h.water_hot)) continue;
    const char *n = w == TW_ECO ? (h.water_hot ? "Eco 40°" : "An") : w == TW_HOT ? "Heiß 60°" : "Boost";
    small_btn(r, nullptr, n, h.water == w, water_cb, (void *)(intptr_t)w);
  }
  // Energie
  lv_obj_clean(s_p.en_ctl);
  c = ctl_line(s_p.en_ctl, false);
  if (h.energy_style == HES_TRUMA && !h.has_el) {   // Combi ohne E: nichts zu waehlen
    ui_label(c, h.diesel ? "Diesel" : "Gas", F_SMALL, C_TEXT3);
  } else if (h.energy_style == HES_TRUMA && h.energy_writable) {
    int sel = h.energy == TE_GAS || h.el_power == 0 ? 0 : (h.energy == TE_MIX ? 1 : 3) + (h.el_power >= 1800 ? 1 : 0);
    const char *N[5] = {h.diesel ? "Diesel" : "Gas", "Mix 900", "Mix 1800", "Elektro 900", "Elektro 1800"};
    for (int i = 0; i < 5; i++) small_btn(c, nullptr, N[i], sel == i, energy_cb, (void *)(intptr_t)i);
  } else if (h.energy_style == HES_INETX) {
    int lvl = h.el_power >= 1800 ? 2 : h.el_power ? 1 : 0;
    static const char *N[3] = {"Elektro aus", "900 W", "1800 W"};
    for (int i = 0; i < 3; i++) small_btn(c, nullptr, N[i], lvl == i, energy_cb, (void *)(intptr_t)i);
  } else {
    ui_label(c, h.energy_style == HES_ALDE ? "Gas und Elektro: im Heizungsfenster" : "Energieart nicht wählbar",
             F_SMALL, C_TEXT3);
  }
}

static const char *energy_text(const TrumaHeatInfo &h) {
  if (h.energy_style == HES_NONE) return "Energie unbekannt";
  if (h.energy == TE_GAS || h.el_power == 0) return h.diesel ? "Diesel" : "Gas";
  if (h.energy == TE_MIX) return h.el_power >= 1800 ? "Mix 1800 W" : "Mix 900 W";
  return h.el_power >= 1800 ? "Elektro 1800 W" : "Elektro 900 W";
}

void ui_heatpage_update() {
  if (!s_p.root) return;
  ex_update();
  if (s_p.key.empty()) return;
  TrumaHeatInfo h;
  if (!ui_heat_get(s_p.key, h)) {
    lv_label_set_text(s_p.status, "Nicht eingeschaltet");
    return;
  }
  Layout lay = layout_names_for(h.key);   // nur dieser eine Name, keine Kopie des ganzen Layouts
  ui_label_set(s_p.title, ui_heat_label(lay, h).c_str());
  ui_label_set(s_p.src, h.source.c_str());
  std::string st = h.status == "OK" ? (h.running ? (h.aircon ? "Läuft" : "Heizt gerade") : "Bereit") : h.status;
  if (h.busy && h.status == "OK") st = "Befehl wird übertragen …";
  lv_label_set_text(s_p.status, st.c_str());
  lv_obj_set_style_text_color(s_p.status, h.error ? C_RED : h.status == "OK" ? C_GREEN : C_TEXT2, 0);
  // nicht erreichbar: halbe Deckkraft (wie die Kacheln)
  lv_obj_set_style_opa(s_p.root, h.connected ? LV_OPA_COVER : LV_OPA_50, 0);
  // Werte
  CombiExtra cx;
  bool combi = h.key == TRUMA_HEAT_KEY_CPPLUS && cpplus_is_combi() && combi_extra(cx) && cx.valid;
  lv_label_set_text(s_p.room_v, ui_temp_text(h.room_actual).c_str());
  std::string rs = h.heat_on ? tr("Ziel ") + ui_heat_target_text(h, h.room_target)
                             : std::string(h.aircon ? tr("Klima aus") : tr("Heizung aus"));
  if (h.heat_on && h.mode_count > 1 && h.heat_mode < h.mode_count) rs += std::string("  ·  ") + tr(h.mode_names[h.heat_mode]);
  if (truma_heat_venting(h)) rs = ui_vent_text(h.vent_level);
  ui_label_set(s_p.room_sub, rs.c_str());
  bool burning = combi ? cx.room_demand : h.running;
  lv_obj_set_style_text_color(s_p.flame, burning ? C_AMBER : C_TEXT3, 0);
  lv_label_set_text(s_p.water_v, ui_temp_text(h.water_actual).c_str());
  std::string ws = std::string(tr("Boiler ")) + (!h.water_hot && h.water == TW_ECO ? tr("an") : ui_water_text(h.water));
  if (h.aircon || !h.has_water) {   // Klima: Luefterstufe statt Boiler
    lv_label_set_text(s_p.water_v, h.fan_count && h.fan < h.fan_count && h.fan_names[h.fan] ? h.fan_names[h.fan] : "–");
    ws = tr("Lüfterstufe");
  }
  if (combi && cx.boost_min > 0) {
    char b[48];
    snprintf(b, sizeof(b), tr("  ·  Boost noch %d min"), cx.boost_min);
    ws += b;
  }
  ui_label_set(s_p.water_sub, ws.c_str());
  if (!isnan(h.battery_v)) lv_label_set_text(s_p.en_v, ui_num(h.battery_v, 1, "V").c_str());
  else lv_label_set_text(s_p.en_v, energy_text(h));
  std::string es = isnan(h.battery_v) ? std::string() : std::string(tr(energy_text(h)));
  if (combi) es += std::string(es.empty() ? "" : "  ·  ") + tr(cx.supply230 ? "230 V vorhanden" : "kein 230 V");
  ui_label_set(s_p.en_sub, es.c_str());
  // Bedienelemente nur neu bauen, wenn sich etwas Sichtbares geaendert hat
  uint32_t sig = 17;
  auto mix = [&sig](int x) { sig = sig * 31 + (uint32_t)x; };
  mix(h.heat_on); mix(h.heat_mode); mix(h.water); mix(h.energy); mix(h.el_power); mix(h.has); mix(h.energy_style); mix(h.has_el);
  mix(h.vent_level); mix(h.fan); mix(h.fan_count); mix(h.aircon); mix(h.has_water);
  mix(isnan(h.room_target) ? -1 : (int)(h.room_target * 10)); mix(isnan(s_p.target) ? -1 : (int)(s_p.target * 10));
  if (sig != s_p.sig) {
    s_p.sig = sig;
    build_controls(h);
    bubble_all(s_p.room_side);
    bubble_all(s_p.water_side);
    bubble_all(s_p.room_ctl);
    bubble_all(s_p.water_ctl);
    bubble_all(s_p.en_ctl);
  }
  // Merkmale unten
  uint32_t cs = 7;
  auto cmix = [&cs](int x) { cs = cs * 31 + (uint32_t)x; };
  cmix(combi); cmix(h.running); cmix(h.error); cmix(h.connected); cmix(h.age_s >= 0 ? h.age_s / 60 : -1);
  cmix(h.err_code);
  if (combi) {
    cmix(cx.room_demand); cmix(cx.water_demand); cmix(cx.antifreeze); cmix(cx.supply230); cmix(cx.cur_state);
    cmix(cx.error); cmix(cx.err_code); cmix(cx.resetting);
  }
  if (cs == s_p.chip_sig) return;
  s_p.chip_sig = cs;
  lv_obj_clean(s_p.chips);
  if (combi) {
    chip(ICON_FLAME, cx.room_demand ? "Raumheizung läuft" : "Raumheizung ruht", cx.room_demand ? C_AMBER : C_TEXT3);
    chip(ICON_DROP, cx.water_demand ? "Boiler heizt" : "Boiler ruht", cx.water_demand ? C_BLUE : C_TEXT3);
    chip(ICON_SNOWFLAKE, cx.antifreeze ? "Frostschutz OK" : "Frostschutz prüfen", cx.antifreeze ? C_TEXT2 : C_RED);
    chip(ICON_PLUG, cx.supply230 ? "230 V vorhanden" : "kein 230 V", C_TEXT2);
    chip(ICON_INFO, state_text(cx.cur_state), C_TEXT2);
  } else {
    chip(ICON_FLAME, h.running ? "Heizt gerade" : "Brenner aus", h.running ? C_AMBER : C_TEXT3);
    if (h.age_s >= 0) chip(ICON_CLOCK, ui_age_text(h.age_s).c_str(), C_TEXT3);
  }
  if (h.err_code && !h.error) chip(ICON_WARNING, h.status.c_str(), C_AMBER);   // Warnung mit Nummer
  if (h.err_code) small_btn(s_p.chips, ICON_INFO, "Was bedeutet das?", false, err_cb, nullptr);
  if (h.error) {
    chip(ICON_WARNING, h.status.c_str(), C_RED);
    if (combi && !cx.resetting) {
      lv_obj_t *b = small_btn(s_p.chips, ICON_REFRESH, "Störung zurücksetzen", false, nullptr, nullptr);
      lv_obj_add_event_cb(b, reset_cb, LV_EVENT_SHORT_CLICKED, nullptr);   // kurz: Hinweis
      lv_obj_add_event_cb(b, reset_cb, LV_EVENT_LONG_PRESSED, nullptr);    // lang: zuruecksetzen
    }
  }
  bubble_all(s_p.chips);
}

#endif
