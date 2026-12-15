// Bootsinstrumente als ganze Seite – siehe ui_boatpage.h
#include "ui_boatpage.h"
#if WITH_BOATPAGE
#include <Arduino.h>
#include <math.h>
#include <string>
#include "ui_internal.h"
#include "theme.h"
#include "../i18n/i18n.h"

// Masse fuer 1024 Breite; hochkant (600 x 1024) gilt die lange Seite: Windrose oben, Karten 2 x 3 darunter
static const float BP_SC = (UI_PORTRAIT ? LCD_V_RES : LCD_H_RES) / 1024.0f;
static int BP(float v) { return (int)lroundf(v * BP_SC); }

namespace {
enum { K_DEPTH, K_SPEED, K_HDG, K_TWIND, K_ENV, K_ANCHOR, K_N };
struct Card {
  lv_obj_t *obj = nullptr, *num = nullptr, *unit = nullptr, *sub = nullptr;
};
struct BoatPageUi {
  lv_obj_t *root = nullptr;
  // Windrose
  int D = 0;
  lv_obj_t *aw = nullptr, *tw = nullptr, *aws = nullptr, *awa = nullptr, *rud = nullptr;
  lv_point_t awp[2], twp[2];
  lv_point_t tick[36][2];
  Card c[K_N];
  // Ankerfenster
  lv_obj_t *ov = nullptr, *ov_state = nullptr, *ov_info = nullptr, *ov_rad = nullptr, *ov_circ = nullptr,
           *ov_boat = nullptr;
  int ov_sig = -1, ov_P = 0;
  std::string sig;
  lv_timer_t *timer = nullptr;
};
BoatPageUi s_b;
}  // namespace

static std::string num(float v, int dec) {
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  if (UI_DECIMAL_COMMA)
    for (char *p = b; *p; p++)
      if (*p == '.') *p = ',';
  return b;
}
static std::string deg3(float v) {   // "005°"
  char b[12];
  snprintf(b, sizeof(b), "%03d°", ((int)lroundf(v) % 360 + 360) % 360);
  return b;
}
static std::string side(float a) {   // Winkel zum Bug: "45° Stb" / "45° Bb"
  int d = (int)lroundf(fabsf(a));
  if (d == 0 || d == 180) return std::to_string(d) + "°";
  return std::to_string(d) + "° " + tr(a > 0 ? "Stb" : "Bb");
}

static void bubble_all(lv_obj_t *o) {   // Wischen zum Seitenwechsel geht auch ueber der Anzeige
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  uint32_t n = lv_obj_get_child_cnt(o);
  for (uint32_t i = 0; i < n; i++) bubble_all(lv_obj_get_child(o, i));
}

static lv_obj_t *box(lv_obj_t *par, int x, int y, int w, int h, int r, lv_color_t c) {
  lv_obj_t *o = lv_obj_create(par);
  ui_plain(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, r, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, c, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static void polar(lv_point_t &p, int c, float r, float deg) {   // 0 Grad = oben (Bug), im Uhrzeigersinn
  float a = deg * (float)M_PI / 180.0f;
  p.x = (lv_coord_t)lroundf(c + r * sinf(a));
  p.y = (lv_coord_t)lroundf(c - r * cosf(a));
}

static lv_obj_t *line(lv_obj_t *par, lv_point_t *pts, int w, lv_color_t col) {
  lv_obj_t *l = lv_line_create(par);
  lv_line_set_points(l, pts, 2);
  lv_obj_set_style_line_width(l, w, 0);
  lv_obj_set_style_line_color(l, col, 0);
  lv_obj_set_style_line_rounded(l, true, 0);
  lv_obj_clear_flag(l, LV_OBJ_FLAG_CLICKABLE);
  return l;
}

static void sector(lv_obj_t *par, int D, int a0, int a1, lv_color_t col) {   // Bogen am Rand (LVGL: 0 = rechts)
  lv_obj_t *a = lv_arc_create(par);
  ui_plain(a);
  lv_obj_set_size(a, D - BP(8), D - BP(8));
  lv_obj_center(a);
  lv_arc_set_rotation(a, 0);
  lv_arc_set_bg_angles(a, a0, a1);
  lv_obj_set_style_arc_width(a, BP(10), LV_PART_MAIN);
  lv_obj_set_style_arc_color(a, col, LV_PART_MAIN);
  lv_obj_set_style_arc_opa(a, LV_OPA_80, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(a, false, LV_PART_MAIN);
  lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
}

static void build_rose(lv_obj_t *root, int x, int y, int D) {
  s_b.D = D;
  lv_obj_t *r = box(root, x, y, D, D, LV_RADIUS_CIRCLE, C_CARD);
  lv_obj_set_style_border_width(r, 2, 0);
  lv_obj_set_style_border_color(r, C_TILE_LINE, 0);
  const int c = D / 2;
  sector(r, D, 290, 330, C_GREEN);   // Steuerbord 20..60 Grad
  sector(r, D, 210, 250, C_RED);     // Backbord 20..60 Grad
  for (int i = 0; i < 36; i++) {
    bool big = i % 3 == 0;
    polar(s_b.tick[i][0], c, c - BP(6), i * 10.0f);
    polar(s_b.tick[i][1], c, c - BP(big ? 26 : 14), i * 10.0f);
    line(r, s_b.tick[i], big ? 3 : 2, big ? C_TEXT2 : C_TEXT3);
  }
  for (int i = 0; i < 12; i++) {   // 0, 30 … 180 … 30
    int deg = i * 30, shown = deg > 180 ? 360 - deg : deg;
    lv_point_t p;
    polar(p, c, c - BP(48), (float)deg);
    lv_obj_t *l = ui_label(r, std::to_string(shown).c_str(), F_SMALL, C_TEXT3);
    lv_obj_update_layout(l);
    lv_obj_set_pos(l, p.x - lv_obj_get_width(l) / 2, p.y - lv_obj_get_height(l) / 2);
  }
  // Bootsumriss in der Mitte (angedeutet)
  lv_obj_t *hull = box(r, 0, 0, BP(56), BP(130), BP(28), C_FIELD);
  lv_obj_center(hull);
  lv_obj_set_style_bg_opa(hull, LV_OPA_50, 0);
  s_b.tw = line(r, s_b.twp, BP(7), C_BLUE);
  s_b.aw = line(r, s_b.awp, BP(11), C_AMBER);
  lv_obj_add_flag(s_b.tw, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(s_b.aw, LV_OBJ_FLAG_HIDDEN);
  s_b.aws = ui_label(r, "–", &font_r2_52, C_TEXT);
  lv_obj_align(s_b.aws, LV_ALIGN_CENTER, 0, -BP(26));
  lv_obj_t *u = ui_label(r, tr("kn scheinbarer Wind"), F_SMALL, C_TEXT2);
  lv_obj_align(u, LV_ALIGN_CENTER, 0, BP(14));
  s_b.awa = ui_label(r, "", F_BODY, C_AMBER);
  lv_obj_align(s_b.awa, LV_ALIGN_CENTER, 0, BP(42));
  s_b.rud = ui_label(r, "", F_SMALL, C_TEXT2);
  lv_obj_align(s_b.rud, LV_ALIGN_BOTTOM_MID, 0, -BP(64));
}

static void open_anchor(lv_event_t *);

static void build_card(lv_obj_t *root, int k, int x, int y, int w, int h, const char *name) {
  Card &cd = s_b.c[k];
  cd.obj = box(root, x, y, w, h, 18, C_TILE);
  lv_obj_set_style_border_width(cd.obj, 1, 0);
  lv_obj_set_style_border_color(cd.obj, C_TILE_LINE, 0);
  lv_obj_t *n = ui_label(cd.obj, name, F_SMALL, C_TEXT2);
  lv_obj_set_pos(n, BP(16), BP(12));
  cd.num = ui_label(cd.obj, "–", &font_r2_52, C_TEXT);
  lv_obj_align(cd.num, LV_ALIGN_LEFT_MID, BP(16), BP(2));
  cd.unit = ui_label(cd.obj, "", F_BODY, C_TEXT2);
  cd.sub = ui_label(cd.obj, "", F_SMALL, C_TEXT3);
  lv_label_set_long_mode(cd.sub, LV_LABEL_LONG_DOT);
  lv_obj_set_width(cd.sub, w - BP(32));
  lv_obj_align(cd.sub, LV_ALIGN_BOTTOM_LEFT, BP(16), -BP(12));
  if (k == K_ANCHOR) {
    lv_obj_add_flag(cd.obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(cd.obj, open_anchor, LV_EVENT_SHORT_CLICKED, nullptr);
  }
}

static void set_card(int k, const std::string &n, const char *unit, const std::string &sub, lv_color_t col = C_TEXT) {
  Card &cd = s_b.c[k];
  (lv_label_set_text)(cd.num, n.c_str());
  lv_obj_set_style_text_color(cd.num, col, 0);
  (lv_label_set_text)(cd.unit, unit);
  lv_obj_align_to(cd.unit, cd.num, LV_ALIGN_OUT_RIGHT_BOTTOM, BP(6), -BP(8));
  (lv_label_set_text)(cd.sub, sub.c_str());
}

// ---- Ankerfenster ----
static void ov_close(lv_event_t *) {   // aus dem Ereignis eines Kindes heraus: erst danach loeschen
  if (s_b.ov) lv_obj_del_async(s_b.ov);
  s_b.ov = s_b.ov_state = s_b.ov_info = s_b.ov_rad = s_b.ov_circ = s_b.ov_boat = nullptr;
  s_b.ov_sig = -1;
}
static void ov_set(lv_event_t *) {
  std::string err;
  if (!n2k_anchor_set(&err)) ui_toast(err.c_str());
  else ui_toast(tr("Anker gesetzt – Ankeralarm ist an."));
}
static void ov_clear(lv_event_t *) {
  ui_confirm(tr("Anker lichten?"), tr("Der Ankeralarm wird ausgeschaltet."), tr("Anker lichten"), true, []() { n2k_anchor_clear(); });
}
static void ov_quiet(lv_event_t *) { n2k_anchor_quiet(); }
static void ov_rad(lv_event_t *e) {
  int d = (int)(intptr_t)lv_event_get_user_data(e);
  N2kNav n = n2k_nav();
  if (d == 0) {   // Radius = jetziger Abstand + 10 m
    if (isnan(n.anc_dist)) return;
    n2k_anchor_radius((int)lroundf(n.anc_dist) + 10);
  } else {
    n2k_anchor_radius(n.anc_r + d);
  }
}

static void ov_build(const N2kNav &n) {
  lv_obj_t *ov = s_b.ov;
  lv_obj_clean(ov);
#if UI_PORTRAIT   // hochkant: Karte oben ueber die Breite, Zustand und Knoepfe darunter
  const int pad = BP(16), P = LCD_H_RES - 2 * pad;
#else
  const int pad = BP(16), P = UI_CONTENT_H - BP(28) - BP(16);
#endif
  s_b.ov_P = P;
  lv_obj_t *pl = box(ov, pad, BP(8), P, P, 18, C_CARD);
  lv_obj_set_style_border_width(pl, 1, 0);
  lv_obj_set_style_border_color(pl, C_TILE_LINE, 0);
  lv_obj_t *nl = ui_label(pl, "N", F_BODY, C_TEXT3);
  lv_obj_align(nl, LV_ALIGN_TOP_MID, 0, BP(8));
  int rr = (int)(P * 0.36f);
  s_b.ov_circ = box(pl, 0, 0, 2 * rr, 2 * rr, LV_RADIUS_CIRCLE, C_CARD);
  lv_obj_set_style_bg_opa(s_b.ov_circ, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(s_b.ov_circ, 3, 0);
  lv_obj_set_style_border_color(s_b.ov_circ, C_GREEN, 0);
  lv_obj_center(s_b.ov_circ);
  lv_obj_t *ad = box(pl, 0, 0, BP(18), BP(18), LV_RADIUS_CIRCLE, C_AMBER);
  lv_obj_center(ad);
  lv_obj_t *al = ui_label(pl, tr("Anker"), F_SMALL, C_AMBER);
  lv_obj_align(al, LV_ALIGN_CENTER, 0, BP(22));
  s_b.ov_boat = box(pl, 0, 0, BP(24), BP(24), LV_RADIUS_CIRCLE, C_BLUE);
  lv_obj_set_style_border_width(s_b.ov_boat, 3, 0);
  lv_obj_set_style_border_color(s_b.ov_boat, C_TEXT, 0);
  lv_obj_add_flag(s_b.ov_boat, LV_OBJ_FLAG_HIDDEN);
  if (!n.anc) lv_obj_add_flag(s_b.ov_circ, LV_OBJ_FLAG_HIDDEN);
  // rechts: Zustand, Werte, Knoepfe
  lv_obj_t *col = lv_obj_create(ov);
  ui_plain(col);
#if UI_PORTRAIT
  lv_obj_set_pos(col, pad, BP(8) + P + BP(16));
  lv_obj_set_size(col, LCD_H_RES - 2 * pad, UI_CONTENT_H - (BP(8) + P + BP(16)) - BP(28));
#else
  lv_obj_set_pos(col, pad + P + BP(24), BP(8));
  lv_obj_set_size(col, LCD_H_RES - (pad + P + BP(24)) - pad, P);
#endif
  lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(col, BP(12), 0);
  s_b.ov_state = ui_label(col, "", F_TITLE, C_TEXT);
  s_b.ov_info = ui_label(col, "", F_BODY, C_TEXT2);
  lv_label_set_long_mode(s_b.ov_info, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(s_b.ov_info, lv_pct(100));
  if (!n.anc) {
    ui_button(col, nullptr, tr("Anker hier setzen"), true, ov_set, nullptr);
  } else {
    if (n.anc_alarm && !n.anc_quiet) ui_button(col, nullptr, tr("Alarmton aus"), true, ov_quiet, nullptr);
    lv_obj_t *row = lv_obj_create(col);
    ui_plain(row);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, BP(10), 0);
    ui_button(row, nullptr, "\xE2\x88\x92 5 m", false, ov_rad, (void *)(intptr_t)-5);
    s_b.ov_rad = ui_label(row, "", F_BODY, C_TEXT);
    ui_button(row, nullptr, "+ 5 m", false, ov_rad, (void *)(intptr_t)5);
    ui_button(col, nullptr, tr("Radius = Abstand + 10 m"), false, ov_rad, (void *)(intptr_t)0);
    ui_button(col, nullptr, tr("Anker lichten"), false, ov_clear, nullptr);
  }
  ui_button(col, nullptr, tr("Schließen"), false, ov_close, nullptr);
}

static void ov_update(const N2kNav &n) {
  int sg = (n.anc ? 1 : 0) | (n.anc_alarm << 1) | (n.anc_quiet ? 8 : 0);
  if (sg != s_b.ov_sig) {
    s_b.ov_sig = sg;
    ov_build(n);
  }
  bool fix = !isnan(n.lat);
  std::string st, info;
  lv_color_t sc = C_TEXT;
  if (!n.anc) {
    st = tr("Anker nicht gesetzt");
    sc = C_TEXT2;
    info = fix ? tr("Am Ankerplatz „Anker hier setzen“ tippen – das Panel nimmt die jetzige GPS-Position.")
               : tr("Keine GPS-Position vom NMEA 2000.");
  } else {
    if (n.anc_alarm == 1) { st = tr("ANKERALARM – Boot treibt ab!"); sc = C_RED; }
    else if (n.anc_alarm == 2) { st = tr("ANKERALARM – keine GPS-Position"); sc = C_RED; }
    else if (!fix) { st = tr("Keine GPS-Position"); sc = C_AMBER; }
    else { st = tr("Im Ankerkreis"); sc = C_GREEN; }
    if (!isnan(n.anc_dist)) {
      info = std::string(tr("Abstand zum Anker")) + ": " + num(n.anc_dist, 0) + " m";
      if (!isnan(n.anc_brg)) info += std::string("\n") + tr("Richtung zum Anker") + ": " + deg3(n.anc_brg);
    }
    if (n.anc_quiet) info += std::string("\n") + tr("Alarmton aus – der Alarm besteht weiter.");
  }
  (lv_label_set_text)(s_b.ov_state, st.c_str());
  lv_obj_set_style_text_color(s_b.ov_state, sc, 0);
  (lv_label_set_text)(s_b.ov_info, info.c_str());
  if (s_b.ov_rad) (lv_label_set_text)(s_b.ov_rad, (std::string(tr("Radius")) + " " + std::to_string(n.anc_r) + " m").c_str());
  if (s_b.ov_circ) lv_obj_set_style_border_color(s_b.ov_circ, n.anc_alarm ? C_RED : C_GREEN, 0);
  // Boot relativ zum Anker (Norden oben); ausserhalb der Anzeige am Rand
  if (n.anc && !isnan(n.anc_dist) && !isnan(n.anc_brg) && s_b.ov_boat) {
    const int P = s_b.ov_P;
    float rr = P * 0.36f, px = n.anc_dist * rr / (float)n.anc_r, lim = P / 2.0f - BP(16);
    if (px > lim) px = lim;
    float b = (n.anc_brg + 180.0f) * (float)M_PI / 180.0f;   // Anker -> Boot
    int x = (int)lroundf(P / 2.0f + px * sinf(b)), y = (int)lroundf(P / 2.0f - px * cosf(b));
    lv_obj_set_pos(s_b.ov_boat, x - BP(12), y - BP(12));
    lv_obj_clear_flag(s_b.ov_boat, LV_OBJ_FLAG_HIDDEN);
  } else if (s_b.ov_boat) {
    lv_obj_add_flag(s_b.ov_boat, LV_OBJ_FLAG_HIDDEN);
  }
}

static void open_anchor(lv_event_t *) {
  if (!s_b.root || s_b.ov) return;
  s_b.ov = box(s_b.root, 0, 0, LCD_H_RES, UI_CONTENT_H, 0, C_BG);
  lv_obj_add_flag(s_b.ov, LV_OBJ_FLAG_CLICKABLE);   // nichts darunter antippen
  s_b.ov_sig = -1;
  ov_update(n2k_nav());
}

// ---- Auffrischen ----
static void show() {
  if (!s_b.root || !s_b.aw) return;
  N2kNav n = n2k_nav();
  char sg[200];
  snprintf(sg, sizeof(sg), "%.1f%.1f%.1f%.0f%.0f%.0f%.1f%.0f%.1f%.0f%.0f%.1f%.0f%d%d%d%.0f%d%d", n.depth, n.stw, n.sog, n.cog,
           n.hdg, n.rudder, n.aws, n.awa, n.tws, n.twa, n.twd, n.wtemp, n.baro, n.anc, n.anc_alarm, n.anc_r, n.anc_dist,
           n.anc_quiet, !isnan(n.lat));
  if (s_b.ov) ov_update(n);
  if (s_b.sig == sg) return;
  s_b.sig = sg;
  const int c = s_b.D / 2;
  // Windrose
  if (!isnan(n.awa)) {
    polar(s_b.awp[0], c, c - BP(12), n.awa);
    polar(s_b.awp[1], c, c * 0.52f, n.awa);
    lv_line_set_points(s_b.aw, s_b.awp, 2);
    lv_obj_clear_flag(s_b.aw, LV_OBJ_FLAG_HIDDEN);
  } else lv_obj_add_flag(s_b.aw, LV_OBJ_FLAG_HIDDEN);
  if (!isnan(n.twa)) {
    polar(s_b.twp[0], c, c - BP(12), n.twa);
    polar(s_b.twp[1], c, c * 0.70f, n.twa);
    lv_line_set_points(s_b.tw, s_b.twp, 2);
    lv_obj_clear_flag(s_b.tw, LV_OBJ_FLAG_HIDDEN);
  } else lv_obj_add_flag(s_b.tw, LV_OBJ_FLAG_HIDDEN);
  (lv_label_set_text)(s_b.aws, isnan(n.aws) ? "–" : num(n.aws, 1).c_str());
  lv_obj_align(s_b.aws, LV_ALIGN_CENTER, 0, -BP(26));
  (lv_label_set_text)(s_b.awa, isnan(n.awa) ? "" : side(n.awa).c_str());
  lv_obj_align(s_b.awa, LV_ALIGN_CENTER, 0, BP(42));
  (lv_label_set_text)(s_b.rud, isnan(n.rudder) ? "" : (std::string(tr("Ruder")) + " " + side(n.rudder)).c_str());
  lv_obj_align(s_b.rud, LV_ALIGN_BOTTOM_MID, 0, -BP(64));
  // Karten
  set_card(K_DEPTH, isnan(n.depth) ? "–" : num(n.depth, n.depth < 100 ? 1 : 0), "m", "");
  {
    bool w = !isnan(n.stw);
    float v = w ? n.stw : n.sog;
    std::string sub = w && !isnan(n.sog) ? std::string(tr("über Grund")) + " " + num(n.sog, 1) + " kn"
                                         : (!w && !isnan(n.sog) ? std::string(tr("über Grund")) : std::string());
    set_card(K_SPEED, isnan(v) ? "–" : num(v, 1), "kn", sub);
  }
  {
    bool h = !isnan(n.hdg);
    float v = h ? n.hdg : n.cog;
    std::string sub = h && !isnan(n.cog) ? std::string(tr("Kurs über Grund")) + " " + deg3(n.cog)
                                         : (!h && !isnan(n.cog) ? std::string(tr("Kurs über Grund")) : std::string());
    set_card(K_HDG, isnan(v) ? "–" : deg3(v), "", sub);
  }
  {
    std::string sub;
    if (!isnan(n.twd)) sub = std::string(tr("Richtung")) + " " + deg3(n.twd);
    if (!isnan(n.twa)) sub += (sub.empty() ? "" : " · ") + side(n.twa);
    set_card(K_TWIND, isnan(n.tws) ? "–" : num(n.tws, 1), "kn", sub);
  }
  {
    std::string sub = isnan(n.baro) ? std::string() : std::string(tr("Luftdruck")) + " " + num(n.baro, 0) + " hPa";
    set_card(K_ENV, isnan(n.wtemp) ? "–" : num(n.wtemp, 1), "°C", sub);
  }
  {
    std::string v = "–", sub;
    const char *u = "";
    lv_color_t col = C_TEXT2;
    if (!n.anc) {
      v = tr("aus");
      sub = tr("Antippen zum Setzen");
    } else {
      if (!isnan(n.anc_dist)) { v = num(n.anc_dist, 0); u = "m"; }
      sub = std::string(tr("Radius")) + " " + std::to_string(n.anc_r) + " m";
      col = n.anc_alarm ? C_RED : C_GREEN;
      if (n.anc_alarm == 2) sub = tr("keine GPS-Position");
    }
    set_card(K_ANCHOR, v, u, sub, col);
    lv_obj_set_style_border_color(s_b.c[K_ANCHOR].obj, n.anc_alarm ? C_RED : C_TILE_LINE, 0);
    lv_obj_set_style_border_width(s_b.c[K_ANCHOR].obj, n.anc_alarm ? 3 : 1, 0);
  }
}

static void tick(lv_timer_t *) { show(); }

void ui_boatpage_forget() {
  if (s_b.timer) lv_timer_del(s_b.timer);
  s_b = BoatPageUi();
}

void ui_boatpage_build(lv_obj_t *parent) {
  ui_boatpage_forget();
  lv_obj_t *root = lv_obj_create(parent);
  ui_plain(root);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  s_b.root = root;
  if (!n2k_cfg().on) {
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *l = ui_label(root, tr("NMEA 2000 ist aus – bitte in der Weboberfläche einschalten (Einstellungen, RS485/CAN, CAN-Bus)."),
                           F_BODY, C_TEXT2);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, lv_pct(80));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    s_b.root = nullptr;   // nichts aufzufrischen
    bubble_all(root);
    return;
  }
#if UI_PORTRAIT
  // hochkant: Windrose oben mittig (so gross, dass darunter drei Kartenreihen von mind. 130 px passen), Karten 2 x 3
  const int pad = BP(16), y0 = BP(8), gap = BP(12), avail = UI_CONTENT_H - BP(28) - y0;
  int D = avail - BP(20) - 3 * BP(130) - 2 * gap;
  if (D > LCD_H_RES - 2 * pad) D = LCD_H_RES - 2 * pad;
  build_rose(root, (LCD_H_RES - D) / 2, y0, D);
  const int x0 = pad, cy0 = y0 + D + BP(20);
  const int cw = (LCD_H_RES - 2 * pad - gap) / 2, ch = (UI_CONTENT_H - BP(28) - cy0 - 2 * gap) / 3;
#else
  const int pad = BP(16), y0 = BP(8), D = UI_CONTENT_H - BP(28) - BP(16);
  build_rose(root, pad, y0, D);
  const int x0 = pad + D + BP(20), gap = BP(12), cy0 = y0;
  const int cw = (LCD_H_RES - pad - x0 - gap) / 2, ch = (D - 2 * gap) / 3;
#endif
  const char *names[K_N] = {tr("Wassertiefe"), tr("Fahrt durchs Wasser"), tr("Steuerkurs"), tr("Wind wahr"),
                            tr("Wassertemperatur"), tr("Ankeralarm")};
  for (int k = 0; k < K_N; k++) build_card(root, k, x0 + (k % 2) * (cw + gap), cy0 + (k / 2) * (ch + gap), cw, ch, names[k]);
  bubble_all(root);
  show();
  s_b.timer = lv_timer_create(tick, 500, nullptr);
}
#endif
