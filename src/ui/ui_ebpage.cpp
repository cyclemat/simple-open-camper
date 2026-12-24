// E-Block als ganze Seite – siehe ui_ebpage.h
#include "ui_ebpage.h"
#if WITH_EBPAGE
#include <Arduino.h>
#include <math.h>
#include <string>
#include <vector>
#include <algorithm>
#include "ui_internal.h"
#include "theme.h"
#include "../i18n/i18n.h"
#include "../panelsat.h"

// Masse fuer 1024 Breite; hochkant (600 x 1024) gilt die lange Seite, Schalter und Karten dann je zwei nebeneinander
static const float EB_SC = (UI_PORTRAIT ? LCD_V_RES : LCD_H_RES) / 1024.0f;
static int EBP(float v) { return (int)lroundf(v * EB_SC); }

namespace {
struct Card {
  std::string key;
  lv_obj_t *obj = nullptr, *fill = nullptr, *val = nullptr, *sub = nullptr;
  int h = 0;
};
struct EbPageUi {
  lv_obj_t *root = nullptr, *title = nullptr;
  std::vector<Card> cards;
  std::string ids, sig;     // Aufbau (Punkte/Namen) und zuletzt gezeigte Werte
  lv_timer_t *timer = nullptr;
};
EbPageUi s_e;
}  // namespace

// Punkte aller E-Blocks mit Schluessel (wie in der Geraeteliste); title = beteiligte Bloecke
static std::vector<SatPoint> eb_points(std::string *title) {
  std::vector<SatPoint> r;
  std::string t;
#if WITH_CBE
  for (auto p : cbe_point_list()) {
    p.key = std::string(SATIO_KEY_PREFIX) + CBE_SAT_ID + "/" + p.id;
    r.push_back(p);
  }
  if (!r.empty()) t = "CBE DS-300";
#endif
  size_t n = r.size();
  for (auto p : rs485_ne_points()) {
    p.key = std::string(SATIO_KEY_PREFIX) + RS485_SAT_ID + "/" + p.id;
    r.push_back(p);
  }
  if (r.size() > n) t += std::string(t.empty() ? "" : "  ·  ") + "Nordelettronica";
  n = r.size();
  for (auto p : rs485_ars_points()) {
    p.key = std::string(SATIO_KEY_PREFIX) + RS485_SAT_ID + "/" + p.id;
    r.push_back(p);
  }
  if (r.size() > n) t += std::string(t.empty() ? "" : "  ·  ") + "ArSilicii";
  n = r.size();
  for (auto p : swiftcan_page_points()) {
    p.key = std::string(SATIO_KEY_PREFIX) + SWIFT_SAT_ID + "/" + p.id;
    r.push_back(p);
  }
  // Swift/Sterling an einem Satelliten (Punkte ab SWIFT_SAT_IDX_BASE) – nur echte Satelliten, keine Module/MQTT
  {
    std::vector<std::string> nodes;
    for (auto &x : panelsat_nodes()) nodes.push_back(x.id);
    for (auto &p : panelsat_point_list())
      if (swiftcan_sat_page_point(p) && std::find(nodes.begin(), nodes.end(), p.sat) != nodes.end()) r.push_back(p);
  }
  if (r.size() > n) t += std::string(t.empty() ? "" : "  ·  ") + "Swift / Sterling";
  // Schalter zuerst (grosse Reihe oben), sonst Reihenfolge der Bloecke
  std::stable_sort(r.begin(), r.end(), [](const SatPoint &a, const SatPoint &b) { return (a.kind == SP_SWITCH) > (b.kind == SP_SWITCH); });
  if (title) *title = t.empty() ? std::string("E-Block") : t;
  return r;
}

static std::string num(float v, int dec) {
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  if (UI_DECIMAL_COMMA)
    for (char *p = b; *p; p++)
      if (*p == '.') *p = ',';
  return b;
}

static std::string ids_of(const std::vector<SatPoint> &ps) {
  std::string s;
  for (auto &p : ps) s += p.key + "|" + p.name + ";";
  return s;
}

static std::string sig_of(const std::vector<SatPoint> &ps) {
  std::string s;
  char b[48];
  for (auto &p : ps) {
    snprintf(b, sizeof(b), "%d%d%.2f%u%u;", p.ok, p.on, isnan(p.value) ? -999.0f : p.value, p.probes, p.odd);
    s += b + p.status;
  }
  return s;
}

static void bubble_all(lv_obj_t *o) {   // Wischen zum Seitenwechsel geht auch ueber der Anzeige
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  uint32_t n = lv_obj_get_child_cnt(o);
  for (uint32_t i = 0; i < n; i++) bubble_all(lv_obj_get_child(o, i));
}

static void sw_cb(lv_event_t *e) {
  size_t i = (size_t)(intptr_t)lv_event_get_user_data(e);
  if (i >= s_e.cards.size()) return;
  std::string key = s_e.cards[i].key;
  SatPoint p;
  if (!panelsat_point_get(key, p)) return;
  auto go = [key, p]() {
    std::string err;
    if (!panelsat_switch(key, !p.on, &err)) ui_toast(err.c_str());
  };
  if (p.on && p.confirm_off) {   // 12-V-Verbraucher (CBE): nur nach Rueckfrage aus
    std::string txt = p.name + tr(" ausschalten? Alles an dieser Leitung geht aus.");
    ui_confirm(p.name.c_str(), txt.c_str(), tr("Ausschalten"), true, go);
    return;
  }
  go();
}

static lv_obj_t *card(lv_obj_t *par, int w, int h) {
  lv_obj_t *o = lv_obj_create(par);
  ui_plain(o);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, 18, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, C_TILE, 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_border_color(o, C_TILE_LINE, 0);
  lv_obj_set_style_clip_corner(o, true, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static void update(const std::vector<SatPoint> &ps) {
  for (size_t i = 0; i < ps.size() && i < s_e.cards.size(); i++) {
    const SatPoint &p = ps[i];
    Card &c = s_e.cards[i];
    lv_obj_set_style_opa(c.obj, p.ok ? LV_OPA_COVER : LV_OPA_50, 0);
    if (p.kind == SP_SWITCH) {
      bool on = p.ok && p.on;
      lv_obj_set_style_bg_color(c.obj, on ? C_AMBER : C_TILE, 0);
      lv_obj_set_style_border_color(c.obj, on ? C_AMBER : C_TILE_LINE, 0);
      lv_label_set_text(c.val, on ? tr("An") : tr("Aus"));
      lv_obj_set_style_text_color(c.val, on ? C_INK : C_TEXT, 0);
      lv_obj_set_style_text_color(c.sub, on ? C_INK : C_TEXT2, 0);
      continue;
    }
    std::string v = "–", sub;
    if (p.ok) {
      if (p.kind == SP_TANK) {
        v = num(p.value, 0) + " %";
        for (int k = 0; k < p.probes_n; k++) sub += (p.probes >> k) & 1 ? "\xE2\x80\xA2 " : "\xE2\x80\x93 ";
        if (p.odd) sub += tr("Sonden widersprüchlich");
      } else if (p.kind == SP_TEMP) {
        v = num(p.value, 1) + " °C";
      } else if (p.kind == SP_ANALOG) {
        const std::string u = p.unit.empty() ? std::string("V") : p.unit;   // CBE/Nordelettronica: Spannungen
        v = num(p.value, u == "V" ? 2 : u == "%" ? 0 : 1) + " " + u;
      } else {
        v = p.on ? tr("An") : tr("Aus");
      }
    } else if (!p.status.empty()) {
      sub = p.status;
    }
    lv_label_set_text(c.val, v.c_str());
    lv_label_set_text(c.sub, sub.c_str());
    if (c.fill) {
      int lvl = p.ok ? (int)p.value : 0;
      lv_obj_set_height(c.fill, c.h * std::max(0, std::min(100, lvl)) / 100);
      bool warn = p.idx == 2 ? lvl >= 100 : lvl < 15;   // Grauwasser voll bzw. Frischwasser fast leer
      lv_obj_set_style_text_color(c.val, p.ok && warn ? C_RED : C_TEXT, 0);
    }
  }
}

static void build_content() {
  lv_obj_t *root = s_e.root;
  lv_obj_clean(root);
  s_e.cards.clear();
  std::string title;
  std::vector<SatPoint> ps = eb_points(&title);
  s_e.ids = ids_of(ps);
  s_e.sig = sig_of(ps);
  const int pad = EBP(20), gap = EBP(14), W = LCD_H_RES - 2 * pad;
  s_e.title = ui_label(root, title.c_str(), F_TITLE, C_TEXT);
  lv_obj_set_pos(s_e.title, pad, EBP(12));
  if (ps.empty()) {
    lv_obj_t *l = ui_label(root, tr("Kein E-Block eingerichtet – Einstellungen, E-Block (CBE) bzw. RS485 (Nordelettronica)."), F_BODY, C_TEXT2);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, lv_pct(80));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(l, LV_ALIGN_CENTER, 0, 0);
    bubble_all(root);
    return;
  }
  int y = EBP(12) + lv_font_get_line_height(F_TITLE) + EBP(10);
  int nsw = 0;
  for (auto &p : ps) nsw += p.kind == SP_SWITCH;
  int rest = (int)ps.size() - nsw;
  const int cols = UI_PORTRAIT ? 2 : 4;
  int bottom = UI_CONTENT_H - EBP(28);   // unten Platz fuer die Seitenpunkte
  int rows = rest ? (rest + cols - 1) / cols : 0;
  // Schalter: quer alle in einer Reihe, hochkant je zwei nebeneinander (mehrere Reihen)
  const int swcols = UI_PORTRAIT ? std::min(nsw, 2) : nsw;
  const int swrows = swcols ? (nsw + swcols - 1) / swcols : 0;
  int sarea = nsw ? (rest ? (bottom - y) * (UI_PORTRAIT ? 45 : 40) / 100 : bottom - y) : 0;
  int sh = swrows ? (sarea - (swrows - 1) * gap) / swrows : 0;
  if (UI_PORTRAIT && sh > EBP(200)) {   // wenige Schalter: nicht unnoetig hoch, Rest den Karten
    sh = EBP(200);
    sarea = swrows * sh + (swrows - 1) * gap;
  }
  int ch = rows ? (bottom - y - (nsw ? sarea + gap : 0) - (rows - 1) * gap) / rows : 0;
  if (ch > EBP(170)) ch = EBP(170);
  if (rows && ch < EBP(84)) {   // viele Werte (Swift/Sterling): Karten lesbar halten, Seite rollt senkrecht
    ch = EBP(84);
    lv_obj_add_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(root, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(root, LV_SCROLLBAR_MODE_AUTO);
  } else {
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
  }
  int si = 0, cx = pad, cy = y + (nsw ? sarea + gap : 0), col = 0;
  int sw = swcols ? (W - (swcols - 1) * gap) / swcols : 0, cw = (W - (cols - 1) * gap) / cols;
  for (auto &p : ps) {
    Card c;
    c.key = p.key;
    if (p.kind == SP_SWITCH) {
      c.obj = card(root, sw, sh);
      lv_obj_set_pos(c.obj, pad + (si % swcols) * (sw + gap), y + (si / swcols) * (sh + gap));
      si++;
      lv_obj_add_flag(c.obj, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_add_event_cb(c.obj, sw_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)s_e.cards.size());
      c.sub = ui_label(c.obj, p.name.c_str(), F_BODY, C_TEXT2);
      lv_label_set_long_mode(c.sub, LV_LABEL_LONG_DOT);
      lv_obj_set_width(c.sub, sw - EBP(44));
      lv_obj_align(c.sub, LV_ALIGN_TOP_LEFT, EBP(22), EBP(18));
      c.val = ui_label(c.obj, "", F_BIG, C_TEXT);
      lv_obj_align(c.val, LV_ALIGN_BOTTOM_LEFT, EBP(22), -EBP(16));
    } else {
      c.obj = card(root, cw, ch);
      c.h = ch;
      lv_obj_set_pos(c.obj, cx, cy);
      if (p.kind == SP_TANK) {   // Fuellstand als Flaeche von unten (wie die Tank-Kacheln)
        c.fill = lv_obj_create(c.obj);
        ui_plain(c.fill);
        lv_obj_clear_flag(c.fill, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_width(c.fill, lv_pct(100));
        lv_obj_set_height(c.fill, 0);
        lv_obj_align(c.fill, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_bg_opa(c.fill, LV_OPA_40, 0);
        lv_obj_set_style_bg_color(c.fill, p.idx == 1 ? C_BLUE : lv_color_hex(0x8A7B66), 0);
      }
      lv_obj_t *n = ui_label(c.obj, p.name.c_str(), F_SMALL, C_TEXT2);
      lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
      lv_obj_set_width(n, cw - EBP(28));
      lv_obj_align(n, LV_ALIGN_TOP_LEFT, EBP(14), EBP(12));
      c.val = ui_label(c.obj, "", F_TITLE, C_TEXT);
      lv_obj_align(c.val, LV_ALIGN_LEFT_MID, EBP(14), EBP(4));
      c.sub = ui_label(c.obj, "", F_SMALL, C_TEXT3);
      lv_label_set_long_mode(c.sub, LV_LABEL_LONG_DOT);
      lv_obj_set_width(c.sub, cw - EBP(28));
      lv_obj_align(c.sub, LV_ALIGN_BOTTOM_LEFT, EBP(14), -EBP(10));
      if (++col == cols) {
        col = 0;
        cx = pad;
        cy += ch + gap;
      } else {
        cx += cw + gap;
      }
    }
    s_e.cards.push_back(c);
  }
  bubble_all(root);
  update(ps);
}

static void tick(lv_timer_t *) {
  if (!s_e.root) return;
  std::vector<SatPoint> ps = eb_points(nullptr);
  if (ids_of(ps) != s_e.ids) {   // Block ein-/ausgeschaltet, Eingaenge geaendert
    build_content();
    return;
  }
  std::string sg = sig_of(ps);
  if (sg == s_e.sig) return;
  s_e.sig = sg;
  update(ps);
}

void ui_ebpage_forget() {
  if (s_e.timer) lv_timer_del(s_e.timer);
  s_e = EbPageUi();
}

void ui_ebpage_build(lv_obj_t *parent) {
  ui_ebpage_forget();
  lv_obj_t *root = lv_obj_create(parent);
  ui_plain(root);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  s_e.root = root;
  build_content();
  s_e.timer = lv_timer_create(tick, 1000, nullptr);
}
#endif
