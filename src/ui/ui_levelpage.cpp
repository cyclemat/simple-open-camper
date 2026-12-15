// Wasserwaage als ganze Seite – siehe ui_levelpage.h
#include "ui_levelpage.h"
#if WITH_LEVELPAGE
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "ui_internal.h"
#include "theme.h"
#include "../i18n/i18n.h"

// Masse wie die Anzeige im Wasserwaagen-Fenster (ui_victron.cpp lvl_build), hier 1,5-fach (bei 1024 Pixel Breite).
// Um 90/270 Grad gedreht steht die Draufsicht hochkant – dann kleiner (s_sc), damit sie in die Hoehe passt.
// Hochkant (UI_PORTRAIT, 600 breit): Grundmass wie quer bei 1024 – Breite und Hoehe begrenzen dann in ui_levelpage_build.
static const float LEV_SC0 = 1.5f * (UI_PORTRAIT ? LCD_V_RES : LCD_H_RES) / 1024.0f;
static float s_sc = LEV_SC0;
static int LEVP(float v) { return (int)lroundf(v * s_sc); }
static const float LEV_BR = 66;              // Ausschlag der Libelle bei 3 Grad (vor dem Vergroessern)
static const float TV_W = 380, TV_H = 210;   // Draufsicht ungedreht (vor dem Vergroessern)

namespace {
struct LevelPageUi {
  lv_obj_t *root = nullptr, *note = nullptr, *deg = nullptr, *bubble = nullptr, *top = nullptr;
  lv_obj_t *wheel[4] = {}, *wlbl[4] = {};
  float wlx[4] = {}, wly[4] = {};   // Mitte der Rad-Beschriftung (ungedreht)
  int tw = 0, th = 0;               // Groesse der (gedrehten) Draufsicht in Pixeln
  uint8_t type = 0;
  uint8_t rot = 0;   // Libelle und Draufsicht gedreht: 0/1/2/3 = 0/90/180/270 Grad im Uhrzeigersinn
  lv_timer_t *timer = nullptr;
  lv_point_t dp[3];   // Deichsel (lv_line haelt nur den Zeiger)
};
LevelPageUi s_l;
}  // namespace

static lv_color_t state_color(uint8_t st) { return st == 0 ? C_GREEN : st == 1 ? C_AMBER : C_RED; }

static std::string cm_txt(float v) {   // "2,5" bzw. "12"
  char b[16];
  float a = fabsf(v);
  if (a < 9.95f) snprintf(b, sizeof(b), "%.1f", a);
  else snprintf(b, sizeof(b), "%.0f", a);
  if (UI_DECIMAL_COMMA)
    for (char *p = b; *p; p++)
      if (*p == '.') *p = ',';
  return b;
}

static std::string deg_txt(float d) {
  if (isnan(d)) return "–";
  char b[16];
  snprintf(b, sizeof(b), "%.1f", fabsf(d));
  if (UI_DECIMAL_COMMA)
    for (char *p = b; *p; p++)
      if (*p == '.') *p = ',';
  std::string s = fabsf(d) < 0.05f ? "" : (d > 0 ? "+" : "\xE2\x88\x92");
  return s + b + "°";
}

// Drehung der Draufsicht (Masse vor dem Vergroessern): Rechteck im ungedrehten 380 x 210 -> gedreht
struct Rc {
  float x, y, w, h;
};
static Rc rot_rect(float x, float y, float w, float h) {
  switch (s_l.rot) {
    case 1: return {TV_H - y - h, x, h, w};   // 90 Grad im Uhrzeigersinn: links -> oben
    case 2: return {TV_W - x - w, TV_H - y - h, w, h};
    case 3: return {y, TV_W - x - w, h, w};
    default: return {x, y, w, h};
  }
}
static void rot_pt(float &x, float &y) {
  Rc r = rot_rect(x, y, 0, 0);
  x = r.x;
  y = r.y;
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
static lv_obj_t *tbox(float x, float y, float w, float h, int r, lv_color_t c) {   // Flaeche in der Draufsicht
  Rc q = rot_rect(x, y, w, h);
  return box(s_l.top, LEVP(q.x), LEVP(q.y), LEVP(q.w), LEVP(q.h), r, c);
}

// Beschriftung in der Draufsicht: bleibt aufrecht, Mitte am (gedrehten) Punkt, bleibt innerhalb der Flaeche
static void tplace(lv_obj_t *l, float cx, float cy) {
  rot_pt(cx, cy);
  lv_obj_update_layout(l);
  int w = lv_obj_get_width(l), h = lv_obj_get_height(l);
  int x = LEVP(cx) - w / 2, y = LEVP(cy) - h / 2;
  x = x > s_l.tw - w - 2 ? s_l.tw - w - 2 : x;
  x = x < 2 ? 2 : x;
  y = y > s_l.th - h ? s_l.th - h : y;
  y = y < 0 ? 0 : y;
  lv_obj_set_pos(l, x, y);
}
static lv_obj_t *text(const char *t, float cx, float cy, lv_color_t c) {
  lv_obj_t *l = ui_label(s_l.top, t, F_SMALL, c);
  tplace(l, cx, cy);
  return l;
}
static void set_wlbl(int k, const std::string &txt, lv_color_t c) {   // Text nur bei Aenderung neu setzen und mitten
  lv_obj_set_style_text_color(s_l.wlbl[k], c, 0);
  if (strcmp(lv_label_get_text(s_l.wlbl[k]), txt.c_str()) == 0) return;
  lv_label_set_text(s_l.wlbl[k], txt.c_str());
  tplace(s_l.wlbl[k], s_l.wlx[k], s_l.wly[k]);
}

static void bubble_all(lv_obj_t *o) {   // Wischen zum Seitenwechsel geht auch ueber der Anzeige
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  uint32_t n = lv_obj_get_child_cnt(o);
  for (uint32_t i = 0; i < n; i++) bubble_all(lv_obj_get_child(o, i));
}

static void show() {
  if (!s_l.root || !s_l.bubble) return;
  VictronInfo v;
  bool ok = level_get(LEVEL_KEY, v);
  bool has = ok && v.has;
  lv_color_t sc = has ? state_color(v.lv_state) : C_TEXT3;
  lv_label_set_text(s_l.note, has ? v.note.c_str() : ok && !v.status.empty() ? v.status.c_str() : tr("Noch kein Wert vom Sensor."));
  lv_obj_set_style_text_color(s_l.note, has ? sc : C_TEXT2, 0);
  std::string dg = has ? std::string(tr("längs ")) + deg_txt(v.lv_pitch) + "   ·   " + tr("quer ") + deg_txt(v.lv_roll) : std::string();
  lv_label_set_text(s_l.deg, dg.c_str());
  auto wheel = [&](int k, float cm, lv_color_t on, const std::string &txt) {
    if (!s_l.wheel[k]) return;
    bool act = has && !isnan(cm) && fabsf(cm) >= 0.5f;
    lv_obj_set_style_bg_color(s_l.wheel[k], act ? on : C_TEXT3, 0);
    set_wlbl(k, txt, act ? on : C_TEXT3);
  };
  if (s_l.type == 0) {   // Wohnwagen
    float sd = has ? v.lv_side : NAN;
    bool r = !isnan(sd) && sd >= 0.5f, l = !isnan(sd) && sd <= -0.5f;
    wheel(0, r ? sd : NAN, sc, r ? "+" + cm_txt(sd) + " cm" : std::string(""));
    wheel(1, l ? -sd : NAN, sc, l ? "+" + cm_txt(-sd) + " cm" : std::string(""));
    float j = has ? v.lv_jack : NAN;
    bool ja = !isnan(j) && fabsf(j) >= 0.5f;
    std::string jt = ja ? std::string(j > 0 ? "+" : "\xE2\x88\x92") + cm_txt(j) + " cm" : std::string(tr("Stützrad"));
    lv_obj_set_style_border_color(s_l.wheel[2], ja ? sc : C_TEXT3, 0);
    set_wlbl(2, jt, ja ? sc : C_TEXT3);
  } else {               // Reisemobil: Keilhoehe je Rad
    for (int k = 0; k < 4; k++) {
      float cm = has ? v.lv_wheel[k] : NAN;
      lv_color_t c = !isnan(cm) && cm > v.lv_ramp ? C_RED : C_AMBER;
      wheel(k, cm, c, has && !isnan(cm) && cm >= 0.5f ? "+" + cm_txt(cm) + " cm" : std::string(has ? "0" : ""));
    }
  }
  int bx = 0, by = 0;
  if (has) {
    bx = (int)lroundf(fmaxf(-1.0f, fminf(1.0f, v.lv_roll / 3.0f)) * LEVP(LEV_BR));
    by = (int)lroundf(fmaxf(-1.0f, fminf(1.0f, v.lv_pitch / 3.0f)) * LEVP(LEV_BR));
    // Libelle liegt wie die Draufsicht (ungedreht Front links = 270 Grad gegen "Front oben"), dazu die Drehung
    for (uint8_t i = 0; i < ((s_l.rot + 3) & 3); i++) {   // je 90 Grad im Uhrzeigersinn: (x, y) -> (-y, x)
      int t = bx;
      bx = -by;
      by = t;
    }
  }
  lv_obj_align(s_l.bubble, LV_ALIGN_CENTER, bx, by);
  lv_obj_set_style_bg_color(s_l.bubble, sc, 0);
  lv_obj_set_style_shadow_color(s_l.bubble, sc, 0);
}

static void tick(lv_timer_t *) { show(); }

void ui_levelpage_forget() {
  if (s_l.timer) lv_timer_del(s_l.timer);
  s_l = LevelPageUi();
}

void ui_levelpage_build(lv_obj_t *parent, uint8_t rot) {
  ui_levelpage_forget();
  s_l.rot = rot & 3;
  lv_obj_t *root = lv_obj_create(parent);
  ui_plain(root);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  s_l.root = root;
  LevelCfg cfg = level_cfg();
  if (!cfg.on || cfg.src.empty()) {
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(root, 24, 0);
    lv_obj_t *l = ui_label(root, "Wasserwaage nicht eingerichtet – bitte in der Weboberfläche einrichten (Einstellungen, Wasserwaage).",
                           F_BODY, C_TEXT2);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, lv_pct(80));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    s_l.root = nullptr;   // nichts aufzufrischen
    bubble_all(root);
    return;
  }
  s_l.type = cfg.type;
  const bool tall = s_l.rot & 1;
  const int pad_top = (int)lroundf(10 * LEV_SC0), pad_gap = (int)lroundf(4 * LEV_SC0), pad_bot = (int)lroundf(28 * LEV_SC0);
  const int head = pad_top + lv_font_get_line_height(F_TITLE) + pad_gap + lv_font_get_line_height(F_BODY) + (int)lroundf(10 * LEV_SC0);
  s_sc = LEV_SC0;
#if UI_PORTRAIT
  // Hochkant-Bildschirm: Draufsicht quer (0/180 Grad) -> Draufsicht und Libelle untereinander; Draufsicht selbst
  // hochkant (90/270 Grad) -> nebeneinander wie quer. Masse so, dass beides in Breite und Hoehe passt.
  const bool stack = !tall;
  {
    const float side = 40, avail_h = (float)(UI_CONTENT_H - head - pad_bot);
    float fw = stack ? (LCD_H_RES - side) / TV_W : (LCD_H_RES - side) / (TV_H + 30 + 210);
    float fh = stack ? avail_h / (TV_H + 30 + 210) : avail_h / TV_W;
    if (fw < s_sc) s_sc = fw;
    if (fh < s_sc) s_sc = fh;
  }
#else
  const bool stack = false;
  // Hochkant (90/270 Grad): so klein, dass die 380 hohe Draufsicht zwischen Kopf und unteren Rand passt
  if (tall) {
    float fit = (float)(UI_CONTENT_H - head - pad_bot) / TV_W;
    if (fit < s_sc) s_sc = fit;
  }
#endif
  // Kopf: was zu tun ist (gross, in der Farbe des Zustands) und die Neigung
  s_l.note = ui_label(root, "", F_TITLE, C_TEXT2);
  lv_obj_set_width(s_l.note, LCD_H_RES - 32);
  lv_obj_set_style_text_align(s_l.note, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_l.note, LV_LABEL_LONG_DOT);
  lv_obj_align(s_l.note, LV_ALIGN_TOP_MID, 0, pad_top);
  s_l.deg = ui_label(root, "", F_BODY, C_TEXT2);
  lv_obj_set_width(s_l.deg, LCD_H_RES - 32);
  lv_obj_set_style_text_align(s_l.deg, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align_to(s_l.deg, s_l.note, LV_ALIGN_OUT_BOTTOM_MID, 0, pad_gap);
  // Anzeige: Draufsicht (380 x 210, hochkant 210 x 380) und Libelle (210), dazwischen 30, waagerecht mittig
  // (stack: untereinander, zwischen Kopf und unterem Rand mittig)
  const int vw = LEVP(tall ? TV_H : TV_W), vh = LEVP(tall ? TV_W : TV_H), gap = LEVP(30), lw = LEVP(210);
  int x0, y0, lx, ly;
  if (stack) {
    y0 = head + (UI_CONTENT_H - head - pad_bot - (vh + gap + lw)) / 2;
    x0 = (LCD_H_RES - vw) / 2;
    lx = (LCD_H_RES - lw) / 2;
    ly = y0 + vh + gap;
  } else {
    x0 = (LCD_H_RES - (vw + gap + lw)) / 2;
    y0 = UI_CONTENT_H - vh - pad_bot;   // unten Platz fuer die Seitenpunkte
    lx = x0 + vw + gap;
    ly = y0 + (vh - lw) / 2;
  }
  lv_obj_t *top = box(root, x0, y0, vw, vh, LEVP(16), C_BG);
  s_l.top = top;
  s_l.tw = vw;
  s_l.th = vh;
  lv_obj_set_style_border_width(top, 1, 0);
  lv_obj_set_style_border_color(top, C_LINE, 0);
  if (s_l.type == 0) {   // Wohnwagen: Deichsel mit Stuetzrad links, eine Achse
    const float P[3][2] = {{96, 75}, {40, 105}, {96, 135}};
    for (int i = 0; i < 3; i++) {
      float x = P[i][0], y = P[i][1];
      rot_pt(x, y);
      s_l.dp[i].x = (lv_coord_t)LEVP(x);
      s_l.dp[i].y = (lv_coord_t)LEVP(y);
    }
    lv_obj_t *ln = lv_line_create(top);
    lv_line_set_points(ln, s_l.dp, 3);
    lv_obj_set_style_line_width(ln, LEVP(4), 0);
    lv_obj_set_style_line_color(ln, C_TEXT3, 0);
    lv_obj_set_style_line_rounded(ln, true, 0);
    tbox(96, 45, 270, 120, LEVP(18), C_FIELD);
    s_l.wheel[0] = tbox(212, 31, 50, 14, LEVP(4), C_TEXT3);
    s_l.wheel[1] = tbox(212, 165, 50, 14, LEVP(4), C_TEXT3);
    s_l.wheel[2] = tbox(26, 91, 28, 28, LEVP(14), C_FIELD);
    lv_obj_set_style_border_width(s_l.wheel[2], LEVP(3), 0);
    // Rad-Werte neben den Raedern; hochkant ist neben den Raedern kein Platz, dann innen auf dem Wagen
    const float LX[3] = {237, 237, 60}, LY[3] = {13, 189, 45}, LYT[3] = {80, 130, 45};
    for (int k = 0; k < 3; k++) {
      s_l.wlx[k] = LX[k];
      s_l.wly[k] = tall ? LYT[k] : LY[k];
      s_l.wlbl[k] = text("", s_l.wlx[k], s_l.wly[k], C_TEXT2);
    }
    text("Deichsel", 60, 157, C_TEXT3);
  } else {               // Reisemobil: Fahrerhaus links, vier Raeder (vorne rechts, vorne links, hinten rechts, hinten links)
    tbox(20, 45, 346, 120, LEVP(20), C_FIELD);
    tbox(20, 45, 70, 120, LEVP(20), lv_color_hex(0x2A3138));
    const float X[4] = {62, 62, 274, 274}, Y[4] = {31, 165, 31, 165};
    for (int k = 0; k < 4; k++) {
      s_l.wheel[k] = tbox(X[k], Y[k], 54, 14, LEVP(4), C_TEXT3);
      bool right = Y[k] == 31;
      s_l.wlx[k] = X[k] + 27;
      s_l.wly[k] = tall ? (right ? 80 : 130) : (right ? 13 : 189);
      s_l.wlbl[k] = text("", s_l.wlx[k], s_l.wly[k], C_TEXT2);
    }
  }
  text("Front", s_l.type == 0 ? 140 : 55, 103, C_TEXT3);
  text("rechts", 330, 13, C_TEXT3);
  text("links", 330, 189, C_TEXT3);
  // Libelle: Ring bei 2 Grad, gruener Bereich in der Mitte, die Blase wandert zur hoeheren Seite
  lv_obj_t *lib = box(root, lx, ly, lw, lw, LV_RADIUS_CIRCLE, C_BG);
  lv_obj_set_style_border_width(lib, 2, 0);
  lv_obj_set_style_border_color(lib, lv_color_hex(0x2E3740), 0);
  lv_obj_t *r1 = box(lib, 0, 0, LEVP(LEV_BR * 4 / 3), LEVP(LEV_BR * 4 / 3), LV_RADIUS_CIRCLE, C_BG);
  lv_obj_set_style_border_width(r1, 1, 0);
  lv_obj_set_style_border_color(r1, C_LINE, 0);
  lv_obj_center(r1);
  lv_obj_t *hl = box(lib, 0, 0, LEVP(180), 1, 0, C_LINE);
  lv_obj_center(hl);
  lv_obj_t *vl = box(lib, 0, 0, 1, LEVP(180), 0, C_LINE);
  lv_obj_center(vl);
  lv_obj_t *gz = box(lib, 0, 0, LEVP(32), LEVP(32), LV_RADIUS_CIRCLE, C_BG);
  lv_obj_set_style_bg_opa(gz, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(gz, 2, 0);
  lv_obj_set_style_border_color(gz, C_GREEN, 0);
  lv_obj_center(gz);
  // Beschriftung Front/Heck an der Seite, wo die Front in der Draufsicht liegt (ungedreht links), nach innen gerueckt;
  // links/rechts etwas ueber der Mittellinie
  static const lv_align_t AL[4] = {LV_ALIGN_TOP_MID, LV_ALIGN_RIGHT_MID, LV_ALIGN_BOTTOM_MID, LV_ALIGN_LEFT_MID};
  static const int8_t DX[4] = {0, -1, 0, 1}, DY[4] = {1, -2, -1, -2};
  uint8_t fs = (s_l.rot + 3) & 3;
  lv_obj_t *f = ui_label(lib, s_l.type == 0 ? "Deichsel" : "Front", F_SMALL, C_TEXT3);
  lv_obj_align(f, AL[fs], DX[fs] * LEVP(10), DY[fs] * LEVP(8));
  uint8_t hs = (fs + 2) & 3;
  lv_obj_t *h = ui_label(lib, "Heck", F_SMALL, C_TEXT3);
  lv_obj_align(h, AL[hs], DX[hs] * LEVP(10), DY[hs] * LEVP(8));
  s_l.bubble = box(lib, 0, 0, LEVP(26), LEVP(26), LV_RADIUS_CIRCLE, C_TEXT3);
  lv_obj_set_style_shadow_width(s_l.bubble, LEVP(14), 0);
  lv_obj_set_style_shadow_opa(s_l.bubble, LV_OPA_60, 0);
  lv_obj_center(s_l.bubble);
  bubble_all(root);
  show();
  s_l.timer = lv_timer_create(tick, 250, nullptr);   // Blase folgt fluessig, solange die Seite zu sehen ist
}
#endif
