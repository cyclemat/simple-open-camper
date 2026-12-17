// Lauftext-Kacheln am Panel (siehe ui_ticker.h)
#include "ui_ticker.h"
#if WITH_TICKER_UI
#include <string>
#include <vector>
#include "theme.h"
#include "../user_icons.h"

namespace {
struct TkUi {
  std::string key, ticon;   // ticon = Symbol der Kachel (Editor „Symbol“), hat Vorrang vor dem des Lauftexts
  lv_obj_t *box = nullptr, *lab = nullptr, *ico = nullptr;
  int w = 0, h = 0;
  uint32_t sig = 0;
};
std::vector<TkUi> s_tk;
uint32_t s_ver = 0;

// Laufgeschwindigkeit in Pixel je Sekunde (Stufe 1..5), bei grosser Schrift etwas schneller (gleiche Lesezeit)
const uint16_t SPEED[5] = {25, 45, 70, 105, 150};

uint32_t hash(const std::string &s, uint32_t h) {
  for (unsigned char c : s) h = (h ^ c) * 16777619u;
  return h;
}

// groesste gewaehlte Schrift, die in die Kachel passt (feste/blinkende Texte: mehrzeilig, darum etwas Luft)
const lv_font_t *font_for(uint8_t size, int h) {
  const lv_font_t *f[4] = {F_SMALL, F_BODY, F_TITLE, F_BIG};
  int i = size > 3 ? 3 : size;
  while (i > 0 && lv_font_get_line_height(f[i]) > h - 10) i--;
  return f[i];
}

void paint(TkUi &u, bool force) {
  Ticker t;
  bool ok = ticker_get(u.key, t);
  const std::string txt = ok ? t.shown() : std::string("–");
  if (!u.ticon.empty()) t.icon = u.ticon;
  uint32_t sig = hash(txt, 2166136261u);
  sig = hash(t.icon, sig) ^ (t.color * 31u) ^ (t.bg * 131u) ^ (t.speed << 1) ^ (t.size << 5) ^ (t.mode << 9) ^ (ok ? 0 : 0x5A5A);
  if (!force && sig == u.sig) return;
  u.sig = sig;

  lv_color_t fg = lv_color_hex(ok ? t.color : 0x8D97A2);
  lv_obj_set_style_bg_color(u.box, t.bg ? lv_color_hex(t.bg) : C_TILE, 0);
  lv_obj_set_style_border_color(u.box, t.bg ? lv_color_hex(t.bg) : C_TILE_LINE, 0);

  // Symbol links (optional)
  int x0 = 14;
  if (ok && !t.icon.empty()) {
    const lv_font_t *ifont = u.h < 96 ? F_ICON_S : F_ICON_M;
    if (!u.ico) u.ico = ui_icon(u.box, "", ifont, fg);
    lv_obj_set_style_text_font(u.ico, ifont, 0);
    lv_label_set_text(u.ico, icon_any(t.icon.c_str()));
    lv_obj_set_style_text_color(u.ico, fg, 0);
    lv_obj_align(u.ico, LV_ALIGN_LEFT_MID, 12, 0);
    lv_obj_clear_flag(u.ico, LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(u.ico);
    x0 = 12 + lv_obj_get_width(u.ico) + 10;
  } else if (u.ico) {
    lv_obj_add_flag(u.ico, LV_OBJ_FLAG_HIDDEN);
  }

  // Text
  lv_anim_del(u.lab, nullptr);   // altes Blinken beenden
  lv_obj_set_style_opa(u.lab, LV_OPA_COVER, 0);
  const lv_font_t *font = font_for(ok ? t.size : 1, u.h);
  lv_obj_set_style_text_font(u.lab, font, 0);
  lv_obj_set_style_text_color(u.lab, fg, 0);
  int aw = u.w - x0 - 14;
  if (aw < 20) aw = 20;
  lv_obj_set_width(u.lab, aw);
  if (!ok || t.mode == 0) {   // laeuft nach links (passt der Text, steht er still)
    lv_label_set_long_mode(u.lab, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(u.lab, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_height(u.lab, lv_font_get_line_height(font));
    int sp = SPEED[(ok ? t.speed : 3) - 1];
    sp = sp * lv_font_get_line_height(font) / 26;   // gleiche „Zeichen je Sekunde“ bei jeder Schriftgroesse
    lv_obj_set_style_anim_speed(u.lab, (uint32_t)(sp < 10 ? 10 : sp), 0);
  } else {   // steht mittig, darf umbrechen; zu lang = unten abgeschnitten
    lv_label_set_long_mode(u.lab, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(u.lab, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_height(u.lab, LV_SIZE_CONTENT);
    lv_obj_set_style_max_height(u.lab, u.h - 12, 0);
  }
  lv_label_set_text(u.lab, txt.c_str());
  lv_obj_align(u.lab, LV_ALIGN_LEFT_MID, x0, 0);
  if (ok && t.mode == 2) {   // blinken: Deckkraft auf und ab
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, u.lab);
    lv_anim_set_exec_cb(&a, [](void *o, int32_t v) { lv_obj_set_style_opa((lv_obj_t *)o, (lv_opa_t)v, 0); });
    lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_20);
    lv_anim_set_time(&a, 550);
    lv_anim_set_playback_time(&a, 550);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
  }
}
}  // namespace

bool ui_ticker_tile(lv_obj_t *parent, const Tile &t) {
  if (!ticker_is_key(t.key)) return false;
  TkUi u;
  u.key = t.key;
  u.ticon = t.icon;
  u.w = t.w;
  u.h = t.h;
  lv_obj_t *o = lv_obj_create(parent);
  ui_plain(o);
  u.box = o;
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);   // Wischen blaettert weiter
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_pos(o, t.x, t.y);
  lv_obj_set_size(o, t.w, t.h);
  lv_obj_set_style_radius(o, 18, 0);
  lv_obj_set_style_clip_corner(o, true, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 1, 0);
  u.lab = lv_label_create(o);
  lv_label_set_text(u.lab, "");
  s_tk.push_back(u);
  paint(s_tk.back(), true);
  s_ver = ticker_version();
  return true;
}

void ui_ticker_update(bool force) {
  if (s_tk.empty()) return;
  uint32_t v = ticker_version();
  if (!force && v == s_ver) return;
  s_ver = v;
  for (auto &u : s_tk) paint(u, force);
}

void ui_ticker_forget() { s_tk.clear(); }
#endif
