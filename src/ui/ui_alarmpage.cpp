// Alarmanlage als ganze Seite – siehe ui_alarmpage.h
#include "ui_alarmpage.h"
#if WITH_ALARMPAGE
#include <Arduino.h>
#include <math.h>
#include <string>
#include <vector>
#include "ui_internal.h"
#include "theme.h"
#include "../fonts/icons.h"
#include "../i18n/i18n.h"

static const float AL_SC = (UI_PORTRAIT ? LCD_V_RES : LCD_H_RES) / 1024.0f;
static int AP(float v) { return (int)lroundf(v * AL_SC); }

namespace {
struct AlUi {
  lv_obj_t *root = nullptr, *left = nullptr, *list = nullptr, *count = nullptr;
  uint32_t sig_st = 0, sig_list = 0;
  bool built_msg = false;
  lv_timer_t *timer = nullptr;
};
AlUi s_a;

// Lage der Teile (quer: Zustand + Knoepfe links, Melder rechts; hochkant untereinander)
struct Geo {
  int sx, sy, sw, sh;   // Zustandskarte
  int bx, by, bw, bh;   // Knopfleiste
  int lx, ly, lw, lh;   // Melderkarte
};
Geo geo() {
  Geo g;
  const int pad = AP(20), gap = AP(14), top = AP(12), bottom = UI_CONTENT_H - AP(28);   // unten Platz fuer die Seitenpunkte
  const int W = LCD_H_RES - 2 * pad, H = bottom - top;
  g.bh = AP(92);
  if (UI_PORTRAIT) {
    g.sx = g.bx = g.lx = pad;
    g.sw = g.bw = g.lw = W;
    g.sy = top;
    g.sh = H * 34 / 100;
    g.by = g.sy + g.sh + gap;
    g.ly = g.by + g.bh + gap;
    g.lh = bottom - g.ly;
  } else {
    g.sx = g.bx = pad;
    g.sw = g.bw = (W - gap) * 58 / 100;
    g.sy = top;
    g.sh = H - g.bh - gap;
    g.by = g.sy + g.sh + gap;
    g.lx = pad + g.sw + gap;
    g.lw = W - g.sw - gap;
    g.ly = top;
    g.lh = H;
  }
  return g;
}
}  // namespace

static void bubble_all(lv_obj_t *o) {   // Wischen zum Seitenwechsel geht auch ueber der Anzeige
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  uint32_t n = lv_obj_get_child_cnt(o);
  for (uint32_t i = 0; i < n; i++) bubble_all(lv_obj_get_child(o, i));
}

static lv_obj_t *card(lv_obj_t *par, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(par);
  ui_plain(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, 18, 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(o, C_TILE, 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_border_color(o, C_TILE_LINE, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

static const char *det_icon(uint8_t t) {
  switch (t) {
    case 0: return ICON_DOOR;
    case 1: return icon_utf8("house");
    case 2: return icon_utf8("eye");
    case 3: return icon_utf8("waves");
    case 4: return ICON_GAS;
    case 5: return icon_utf8("compass");
    default: return icon_utf8("info");
  }
}
static const char *det_state(const AlarmDetView &d) {
  if (!d.ok) return tr("kein Signal");
  switch (d.t) {
    case 0:
    case 1: return d.act ? tr("offen") : tr("zu");
    case 2: return d.act ? tr("Bewegung") : tr("Ruhe");
    case 3: return d.act ? tr("Erschütterung") : tr("Ruhe");
    case 4: return d.act ? tr("Gas!") : tr("OK");
    case 5: return d.act ? tr("Wegbewegt") : tr("OK");
    default: return d.act ? tr("aktiv") : tr("Ruhe");
  }
}
static std::string det_modes(const AlarmDetView &d) {
  if (d.t == 4) return tr("immer aktiv");
  std::string s;
  if (d.away) s = tr("Abwesend");
  if (d.night) s += (s.empty() ? "" : " + ") + std::string(tr("Nacht"));
  if (s.empty()) s = tr("nie");
  if (d.delayed) s += std::string(" · ") + tr("verzögert");
  return s;
}

// ---------------------------------------------------------------- Knoepfe
static void on_btn(lv_event_t *e) {
  int what = (int)(intptr_t)lv_event_get_user_data(e);
  std::string err;
  if (what == 1 || what == 2) {
    err = alarm_set_mode((uint8_t)what);
  } else if (what == 3) {   // ausschalten: mit Code ueber den Ziffernblock, sonst Rueckfrage
    AlarmView v = alarm_view();
    if (v.has_pin)
      ui_pin_open(tr("Alarmanlage"), tr("Code eingeben, um auszuschalten."), [](const std::string &pin) {
        std::string e2;
        if (!alarm_disarm_pin(pin, &e2)) ui_toast(e2.c_str());
      });
    else
      ui_confirm(tr("Alarmanlage"), tr("Alarmanlage ausschalten?"), tr("Ausschalten"), true, []() { alarm_set_mode(0); });
  } else if (what == 4) {
    alarm_mute_gas();
  }
  if (!err.empty()) ui_toast(err.c_str());
}

// Grosser Knopf: Symbol ueber dem Text; act = gewaehlter Modus (Bernstein), off = nicht bedienbar (blass)
static void big_btn(lv_obj_t *par, int x, int y, int w, int h, const char *icon, const char *text, int what, bool act,
                    bool off, lv_color_t fg) {
  lv_obj_t *b = lv_obj_create(par);
  ui_plain(b);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_radius(b, 16, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, act ? C_AMBER : C_FIELD, 0);
  lv_obj_set_style_bg_color(b, act ? C_AMBER_D : C_LINE, LV_STATE_PRESSED);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, act ? C_AMBER : C_TILE_LINE, 0);
  lv_obj_set_flex_flow(b, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_row(b, AP(4), 0);
  lv_color_t c = act ? C_INK : fg;
  ui_icon(b, icon, F_ICON_M, c);
  lv_obj_t *l = ui_label(b, text, F_BODY, c);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
  lv_obj_set_style_max_width(l, w - AP(12), 0);
  if (off) {
    lv_obj_set_style_opa(b, LV_OPA_40, 0);
  } else {
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(b, on_btn, LV_EVENT_CLICKED, (void *)(intptr_t)what);
  }
}

// ---------------------------------------------------------------- Zustand + Knoepfe
static void build_state(const AlarmView &v) {
  lv_obj_t *root = s_a.left;
  lv_obj_clean(root);
  Geo g = geo();
  // Farbe und Texte je Phase
  lv_color_t col = C_TEXT2;
  const char *ic = ICON_SIREN;
  std::string title, sub;
  const char *mn = v.mode == 2 ? tr("Nacht") : tr("Abwesend");
  switch (v.phase) {
    case 0:
      title = tr("Aus");
      sub = tr("Nicht scharf");
      break;
    case 1:
      col = C_AMBER;
      ic = ICON_LOCK;
      title = std::string(tr("Scharf in ")) + std::to_string(v.left) + "\xE2\x80\xAF" "s";
      sub = mn;
      break;
    case 2:
      col = C_BLUE;
      ic = ICON_LOCK;
      title = tr("Scharf");
      sub = mn;
      break;
    case 3:
      col = C_AMBER;
      ic = ICON_WARNING;
      title = std::string(tr("Ausschalten in ")) + std::to_string(v.left) + "\xE2\x80\xAF" "s";
      sub = tr("Code eingeben, um auszuschalten.");
      break;
    default:
      col = C_RED;
      ic = ICON_SIREN;
      title = tr("ALARM");
      sub = v.cause;
      break;
  }
  lv_obj_t *c = card(root, g.sx, g.sy, g.sw, g.sh);
  if (v.phase != 0) {
    lv_obj_set_style_border_color(c, col, 0);
    lv_obj_set_style_border_width(c, 2, 0);
  }
  if (v.phase == 4 || (v.gas && !v.gas_mute)) {   // Alarm: Karte rot hinterlegt
    lv_obj_set_style_bg_color(c, C_RED, 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_20, 0);
    lv_obj_set_style_border_color(c, C_RED, 0);
    lv_obj_set_style_border_width(c, 2, 0);
  }
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(c, AP(14), 0);
  lv_obj_set_style_pad_row(c, AP(6), 0);
  // Grosses Symbol: 44er-Symbolschrift, doppelt gezoomt (wie die Wetterseite)
  lv_obj_t *box = lv_obj_create(c);
  ui_plain(box);
  int isz = lv_font_get_line_height(F_ICON_L);
  lv_obj_set_size(box, isz * 2, isz * 2);
  lv_obj_t *icl = ui_icon(box, ic, F_ICON_L, col);
  lv_obj_center(icl);
  lv_obj_set_style_transform_pivot_x(icl, isz / 2, 0);
  lv_obj_set_style_transform_pivot_y(icl, isz / 2, 0);
  lv_obj_set_style_transform_zoom(icl, 512, 0);
  lv_obj_t *t = ui_label(c, title.c_str(), F_BIG, v.phase == 0 ? C_TEXT : col);
  lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);
  lv_obj_set_style_max_width(t, g.sw - AP(28), 0);
  auto line = [&](const std::string &s, lv_color_t cc) {
    if (s.empty()) return;
    lv_obj_t *l = ui_label(c, s.c_str(), F_BODY, cc);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_max_width(l, g.sw - AP(28), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  };
  line(sub, v.phase == 4 ? C_TEXT : C_TEXT2);
  if (v.gas)
    line(std::string(tr("GASALARM: ")) + v.gas_cause + (v.gas_mute ? std::string(" (") + tr("leise") + ")" : ""), C_RED);
  if (v.mem && v.phase == 2)
    line(std::string(tr("Alarm")) + (v.mem_time.empty() ? "" : " " + v.mem_time) + ": " + v.cause, C_RED);
  if (!v.warn.empty() && v.phase != 0) line(v.warn, C_AMBER);

  // Knoepfe: Abwesend, Nacht, Ausschalten (+ Leise bei Gasalarm)
  bool gasbtn = v.gas && !v.gas_mute;
  int n = gasbtn ? 4 : 3, gap = AP(12);
  int w = (g.bw - (n - 1) * gap) / n;
  bool armed = v.mode != 0;
  big_btn(root, g.bx, g.by, w, g.bh, ICON_LOCK, tr("Abwesend"), 1, v.mode == 1, armed, C_TEXT);
  big_btn(root, g.bx + (w + gap), g.by, w, g.bh, ICON_MOON, tr("Nacht"), 2, v.mode == 2, armed, C_TEXT);
  big_btn(root, g.bx + 2 * (w + gap), g.by, w, g.bh, ICON_POWER, tr("Ausschalten"), 3, false, !armed, armed ? C_RED : C_TEXT);
  if (gasbtn) big_btn(root, g.bx + 3 * (w + gap), g.by, w, g.bh, ICON_SIREN, tr("Leise"), 4, false, false, C_RED);
  bubble_all(root);
}

// ---------------------------------------------------------------- Melder
static void build_list(const AlarmView &v) {
  lv_obj_t *list = s_a.list;
  lv_coord_t sy = lv_obj_get_scroll_y(list);
  lv_obj_clean(list);
  char b[48];
  snprintf(b, sizeof(b), "%s (%u)", tr("Melder"), (unsigned)v.det.size());
  lv_label_set_text(s_a.count, b);
  // offene/aktive zuerst, dann ohne Signal, dann der Rest (sonst Reihenfolge der Einstellungen)
  std::vector<size_t> order;
  for (int pass = 0; pass < 3; pass++)
    for (size_t i = 0; i < v.det.size(); i++) {
      const AlarmDetView &d = v.det[i];
      int grp = d.ok && d.act ? 0 : !d.ok ? 1 : 2;
      if (grp == pass) order.push_back(i);
    }
  const int rw = geo().lw - AP(24) - AP(8);   // Platz fuer die Bildlaufleiste
  for (size_t i : order) {
    const AlarmDetView &d = v.det[i];
    lv_color_t col = !d.ok ? C_TEXT3 : d.act ? C_RED : C_TEXT;
    lv_obj_t *r = lv_obj_create(list);
    ui_plain(r);
    lv_obj_set_size(r, rw, AP(62));
    lv_obj_set_style_radius(r, 12, 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(r, d.ok && d.act ? C_RED : C_CARD, 0);
    if (d.ok && d.act) lv_obj_set_style_bg_opa(r, LV_OPA_20, 0);
    lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *ic = ui_icon(r, det_icon(d.t), F_ICON_S, col);
    lv_obj_align(ic, LV_ALIGN_LEFT_MID, AP(12), 0);
    int tx = AP(12) + lv_font_get_line_height(F_ICON_S) + AP(12);
    lv_obj_t *st = ui_label(r, det_state(d), F_BODY, col);
    lv_obj_align(st, LV_ALIGN_RIGHT_MID, -AP(12), 0);
    lv_obj_update_layout(st);
    int nw = rw - tx - lv_obj_get_width(st) - AP(24);
    lv_obj_t *nm = ui_label(r, d.name.c_str(), F_BODY, d.ok ? C_TEXT : C_TEXT3);
    lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
    lv_obj_set_width(nm, LV_MAX(40, nw));
    lv_obj_align(nm, LV_ALIGN_TOP_LEFT, tx, AP(6));
    lv_obj_t *md = ui_label(r, det_modes(d).c_str(), F_SMALL, C_TEXT2);
    lv_label_set_long_mode(md, LV_LABEL_LONG_DOT);
    lv_obj_set_width(md, LV_MAX(40, nw));
    lv_obj_align(md, LV_ALIGN_BOTTOM_LEFT, tx, -AP(6));
  }
  bubble_all(list);
  lv_obj_update_layout(list);
  lv_obj_scroll_to_y(list, sy, LV_ANIM_OFF);
}

// ---------------------------------------------------------------- Aufbau und Aktualisieren
static void message(const char *text) {
  lv_obj_clean(s_a.root);
  s_a.left = s_a.list = s_a.count = nullptr;
  lv_obj_t *t = ui_label(s_a.root, tr("Alarmanlage"), F_TITLE, C_TEXT);
  lv_obj_align(t, LV_ALIGN_CENTER, 0, -AP(30));
  lv_obj_t *l = ui_label(s_a.root, text, F_BODY, C_TEXT2);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, lv_pct(80));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, AP(30));
  bubble_all(s_a.root);
  s_a.built_msg = true;
}

static void build_frame() {
  lv_obj_clean(s_a.root);
  s_a.built_msg = false;
  s_a.sig_st = s_a.sig_list = 0;
  Geo g = geo();
  s_a.left = lv_obj_create(s_a.root);   // Zustand + Knoepfe (eigene Ebene, wird bei jeder Aenderung neu gebaut)
  ui_plain(s_a.left);
  lv_obj_set_size(s_a.left, LCD_H_RES, UI_CONTENT_H);
  lv_obj_clear_flag(s_a.left, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *lc = card(s_a.root, g.lx, g.ly, g.lw, g.lh);
  s_a.count = ui_label(lc, "", F_BODY, C_TEXT);
  lv_obj_set_pos(s_a.count, AP(16), AP(12));
  int hh = AP(12) + lv_font_get_line_height(F_BODY) + AP(10);
  s_a.list = lv_obj_create(lc);
  ui_plain(s_a.list);
  lv_obj_set_pos(s_a.list, AP(12), hh);
  lv_obj_set_size(s_a.list, g.lw - AP(24), g.lh - hh - AP(12));
  lv_obj_set_flex_flow(s_a.list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(s_a.list, AP(8), 0);
  lv_obj_add_flag(s_a.list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(s_a.list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(s_a.list, LV_SCROLLBAR_MODE_AUTO);
  bubble_all(lc);
}

static uint32_t mix(uint32_t h, uint32_t x) { return h * 31 + x; }
static uint32_t mix_s(uint32_t h, const std::string &s) {
  for (char c : s) h = h * 31 + (uint8_t)c;
  return h * 31 + 7;
}

static void refresh(bool force) {
  if (!s_a.root) return;
  AlarmView v = alarm_view();
  if (!v.on || v.det.empty()) {
    if (force || !s_a.built_msg)
      message(!v.on ? tr("Die Alarmanlage ist aus – in der Weboberfläche einrichten: Einstellungen > Alarmanlage.")
                    : tr("Noch keine Melder – in der Weboberfläche unter Einstellungen > Alarmanlage hinzufügen."));
    return;
  }
  if (force || s_a.built_msg || !s_a.left) build_frame();
  uint32_t h = 1;
  h = mix(h, v.mode);
  h = mix(h, v.phase);
  h = mix(h, v.left);
  h = mix(h, v.mem);
  h = mix(h, v.gas * 2 + v.gas_mute);
  h = mix_s(h, v.cause);
  h = mix_s(h, v.warn);
  h = mix_s(h, v.gas_cause);
  h = mix_s(h, v.mem_time);
  if (h != s_a.sig_st) {
    s_a.sig_st = h;
    build_state(v);
  }
  uint32_t l = 1;
  for (auto &d : v.det) {
    l = mix_s(l, d.name);
    l = mix(l, d.t * 64 + d.ok * 32 + d.act * 16 + d.away * 8 + d.night * 4 + d.delayed * 2);
  }
  if (l != s_a.sig_list) {
    s_a.sig_list = l;
    build_list(v);
  }
}

static void tick(lv_timer_t *) { refresh(false); }

void ui_alarmpage_forget() {
  if (s_a.timer) lv_timer_del(s_a.timer);
  s_a = AlUi();
}

void ui_alarmpage_build(lv_obj_t *parent) {
  ui_alarmpage_forget();
  lv_obj_t *root = lv_obj_create(parent);
  ui_plain(root);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  s_a.root = root;
  refresh(true);
  s_a.timer = lv_timer_create(tick, 500, nullptr);
}
#endif
