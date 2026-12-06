// Wasserwaage als ganze Seite – siehe ui_levelpage.h
#include "ui_levelpage.h"
#if WITH_LEVELPAGE
#include <Arduino.h>
#include <math.h>
#include "ui_internal.h"
#include "theme.h"
#include "../i18n/i18n.h"

// Masse wie die Anzeige im Wasserwaagen-Fenster (ui_victron.cpp lvl_build), hier 1,5-fach (bei 1024 Pixel Breite)
static const float LEV_SC = 1.5f * LCD_H_RES / 1024.0f;
static int LEVP(float v) { return (int)lroundf(v * LEV_SC); }
static const float LEV_BR = 66;   // Ausschlag der Libelle bei 3 Grad (vor dem Vergroessern)

namespace {
struct LevelPageUi {
  lv_obj_t *root = nullptr, *note = nullptr, *deg = nullptr, *bubble = nullptr;
  lv_obj_t *wheel[4] = {}, *wlbl[4] = {};
  uint8_t type = 0;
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

static lv_obj_t *text(lv_obj_t *par, const char *t, float cx, float y, lv_color_t c) {   // waagerecht um cx zentriert
  lv_obj_t *l = ui_label(par, t, F_SMALL, c);
  lv_obj_set_width(l, LEVP(120));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(l, LEVP(cx) - LEVP(60), LEVP(y));
  return l;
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
    lv_label_set_text(s_l.wlbl[k], txt.c_str());
    lv_obj_set_style_text_color(s_l.wlbl[k], act ? on : C_TEXT3, 0);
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
    lv_label_set_text(s_l.wlbl[2], jt.c_str());
    lv_obj_set_style_text_color(s_l.wlbl[2], ja ? sc : C_TEXT3, 0);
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

void ui_levelpage_build(lv_obj_t *parent) {
  ui_levelpage_forget();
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
  // Kopf: was zu tun ist (gross, in der Farbe des Zustands) und die Neigung
  s_l.note = ui_label(root, "", F_TITLE, C_TEXT2);
  lv_obj_set_width(s_l.note, LCD_H_RES - 32);
  lv_obj_set_style_text_align(s_l.note, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(s_l.note, LV_LABEL_LONG_DOT);
  lv_obj_align(s_l.note, LV_ALIGN_TOP_MID, 0, LEVP(10));
  s_l.deg = ui_label(root, "", F_BODY, C_TEXT2);
  lv_obj_set_width(s_l.deg, LCD_H_RES - 32);
  lv_obj_set_style_text_align(s_l.deg, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align_to(s_l.deg, s_l.note, LV_ALIGN_OUT_BOTTOM_MID, 0, LEVP(4));
  // Anzeige: Draufsicht (380 x 210) und Libelle (180), zusammen 380 + 30 + 210 breit, waagerecht mittig
  const int vw = LEVP(380), vh = LEVP(210), gap = LEVP(30), lw = LEVP(210);
  int x0 = (LCD_H_RES - (vw + gap + lw)) / 2;
  int y0 = UI_CONTENT_H - vh - LEVP(28);   // unten Platz fuer die Seitenpunkte
  lv_obj_t *top = box(root, x0, y0, vw, vh, LEVP(16), C_BG);
  lv_obj_set_style_border_width(top, 1, 0);
  lv_obj_set_style_border_color(top, C_LINE, 0);
  if (s_l.type == 0) {   // Wohnwagen: Deichsel mit Stuetzrad links, eine Achse
    s_l.dp[0].x = LEVP(96); s_l.dp[0].y = LEVP(75);
    s_l.dp[1].x = LEVP(40); s_l.dp[1].y = LEVP(105);
    s_l.dp[2].x = LEVP(96); s_l.dp[2].y = LEVP(135);
    lv_obj_t *ln = lv_line_create(top);
    lv_line_set_points(ln, s_l.dp, 3);
    lv_obj_set_style_line_width(ln, LEVP(4), 0);
    lv_obj_set_style_line_color(ln, C_TEXT3, 0);
    lv_obj_set_style_line_rounded(ln, true, 0);
    box(top, LEVP(96), LEVP(45), LEVP(270), LEVP(120), LEVP(18), C_FIELD);
    s_l.wheel[0] = box(top, LEVP(212), LEVP(31), LEVP(50), LEVP(14), LEVP(4), C_TEXT3);
    s_l.wheel[1] = box(top, LEVP(212), LEVP(165), LEVP(50), LEVP(14), LEVP(4), C_TEXT3);
    s_l.wheel[2] = box(top, LEVP(26), LEVP(91), LEVP(28), LEVP(28), LEVP(14), C_FIELD);
    lv_obj_set_style_border_width(s_l.wheel[2], LEVP(3), 0);
    s_l.wlbl[0] = text(top, "", 237, 6, C_TEXT2);
    s_l.wlbl[1] = text(top, "", 237, 182, C_TEXT2);
    s_l.wlbl[2] = text(top, "", 60, 38, C_TEXT2);
    text(top, "Deichsel", 60, 150, C_TEXT3);
  } else {               // Reisemobil: Fahrerhaus links, vier Raeder (vorne rechts, vorne links, hinten rechts, hinten links)
    box(top, LEVP(20), LEVP(45), LEVP(346), LEVP(120), LEVP(20), C_FIELD);
    box(top, LEVP(20), LEVP(45), LEVP(70), LEVP(120), LEVP(20), lv_color_hex(0x2A3138));
    const int X[4] = {62, 62, 274, 274}, Y[4] = {31, 165, 31, 165};
    for (int k = 0; k < 4; k++) {
      s_l.wheel[k] = box(top, LEVP(X[k]), LEVP(Y[k]), LEVP(54), LEVP(14), LEVP(4), C_TEXT3);
      s_l.wlbl[k] = text(top, "", X[k] + 27, Y[k] == 31 ? 6 : 182, C_TEXT2);
    }
  }
  text(top, "Front", s_l.type == 0 ? 140 : 55, 96, C_TEXT3);
  text(top, "rechts", 330, 6, C_TEXT3);
  text(top, "links", 330, 182, C_TEXT3);
  // Libelle: Ring bei 2 Grad, gruener Bereich in der Mitte, die Blase wandert zur hoeheren Seite
  lv_obj_t *lib = box(root, x0 + vw + gap, y0, lw, lw, LV_RADIUS_CIRCLE, C_BG);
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
  lv_obj_t *f = ui_label(lib, s_l.type == 0 ? "Deichsel" : "Front", F_SMALL, C_TEXT3);
  lv_obj_align(f, LV_ALIGN_TOP_MID, 0, LEVP(8));
  lv_obj_t *h = ui_label(lib, "Heck", F_SMALL, C_TEXT3);
  lv_obj_align(h, LV_ALIGN_BOTTOM_MID, 0, -LEVP(8));
  s_l.bubble = box(lib, 0, 0, LEVP(26), LEVP(26), LV_RADIUS_CIRCLE, C_TEXT3);
  lv_obj_set_style_shadow_width(s_l.bubble, LEVP(14), 0);
  lv_obj_set_style_shadow_opa(s_l.bubble, LV_OPA_60, 0);
  lv_obj_center(s_l.bubble);
  bubble_all(root);
  show();
  s_l.timer = lv_timer_create(tick, 250, nullptr);   // Blase folgt fluessig, solange die Seite zu sehen ist
}
#endif
