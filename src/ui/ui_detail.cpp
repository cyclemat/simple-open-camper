// Detailansicht (langes Druecken auf eine Kachel): Ein/Aus, Helligkeit, Farbtemperatur, Farbe
#include "../app_config.h"
#include "ui_internal.h"
#include "../i18n/i18n.h"
#include "theme.h"
#include "color.h"
#include "../layout.h"
#include "../z2m.h"
#include <Arduino.h>

struct Detail {
  std::string key;
  bool has_color = false;
  int ct_min = 153, ct_max = 500;
  float hue = 30, sat = 80;
  lv_obj_t *overlay = nullptr, *card = nullptr;
  lv_obj_t *hdr_bg = nullptr, *hdr_icon = nullptr, *title = nullptr, *subtitle = nullptr;
  lv_obj_t *power = nullptr, *power_icon = nullptr, *power_lbl = nullptr;
  lv_obj_t *bri = nullptr, *bri_val = nullptr, *ct = nullptr, *ct_val = nullptr;
  lv_obj_t *sat_sl = nullptr, *sat_val = nullptr, *wheel = nullptr, *preview = nullptr;
  uint32_t t_bri = 0, t_ct = 0, t_col = 0, t_touch = 0;
};
static Detail *s_d = nullptr;

bool ui_detail_is_open() { return s_d != nullptr; }

void ui_detail_close() {
  if (s_d && s_d->overlay) lv_obj_del_async(s_d->overlay);
}

static void on_overlay_delete(lv_event_t *e) {
  Detail *d = (Detail *)lv_event_get_user_data(e);
  if (d == s_d) s_d = nullptr;
  delete d;
}

static void on_overlay_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) ui_detail_close();
}

static int ct_to_slider(const Detail *d, int mired) { return d->ct_min + d->ct_max - mired; }
static int slider_to_ct(const Detail *d, int v) { return d->ct_min + d->ct_max - v; }

static void set_val_text(lv_obj_t *l, const char *fmt, int v) {
  char b[24];
  snprintf(b, sizeof(b), fmt, v);
  lv_label_set_text(l, b);
}

static void send_bri(bool force) {
  if (!s_d) return;
  uint32_t now = millis();
  if (!force && now - s_d->t_bri < 300) return;
  s_d->t_bri = now;
  z2m_set_brightness_pct(s_d->key, lv_slider_get_value(s_d->bri));
}

static void send_ct(bool force) {
  if (!s_d) return;
  uint32_t now = millis();
  if (!force && now - s_d->t_ct < 300) return;
  s_d->t_ct = now;
  z2m_set_ct(s_d->key, slider_to_ct(s_d, lv_slider_get_value(s_d->ct)));
}

static void send_color(bool force) {
  if (!s_d) return;
  uint32_t now = millis();
  if (!force && now - s_d->t_col < 300) return;
  s_d->t_col = now;
  z2m_set_color_hs(s_d->key, s_d->hue, s_d->sat);
}

static void update_preview() {
  if (!s_d || !s_d->preview) return;
  lv_obj_set_style_bg_color(s_d->preview, lv_color_hsv_to_rgb((uint16_t)s_d->hue % 360, (uint8_t)s_d->sat, 100), 0);
  if (s_d->sat_sl)
    lv_obj_set_style_bg_grad_color(s_d->sat_sl, lv_color_hsv_to_rgb((uint16_t)s_d->hue % 360, 100, 100), LV_PART_MAIN);
}

static void bri_cb(lv_event_t *e) {
  if (!s_d) return;
  s_d->t_touch = millis();
  set_val_text(s_d->bri_val, "%d\xE2\x80\xAF%%", lv_slider_get_value(s_d->bri));
  send_bri(lv_event_get_code(e) == LV_EVENT_RELEASED);
}

static void ct_cb(lv_event_t *e) {
  if (!s_d) return;
  s_d->t_touch = millis();
  int k = 1000000 / slider_to_ct(s_d, lv_slider_get_value(s_d->ct));
  set_val_text(s_d->ct_val, "%d\xE2\x80\xAFK", k / 50 * 50);
  send_ct(lv_event_get_code(e) == LV_EVENT_RELEASED);
}

static void sat_cb(lv_event_t *e) {
  if (!s_d) return;
  s_d->t_touch = millis();
  s_d->sat = lv_slider_get_value(s_d->sat_sl);
  set_val_text(s_d->sat_val, "%d\xE2\x80\xAF%%", (int)s_d->sat);
  update_preview();
  send_color(lv_event_get_code(e) == LV_EVENT_RELEASED);
}

static void wheel_cb(lv_event_t *e) {
  if (!s_d) return;
  s_d->t_touch = millis();
  lv_color_hsv_t hsv = lv_colorwheel_get_hsv(s_d->wheel);
  s_d->hue = hsv.h;
  update_preview();
  send_color(lv_event_get_code(e) == LV_EVENT_RELEASED);
}

static void power_cb(lv_event_t *) {
  if (!s_d) return;
  s_d->t_touch = 0;
  z2m_toggle(s_d->key);
}

static void close_cb(lv_event_t *) { ui_detail_close(); }

static void rename_cb(lv_event_t *) {
  if (!s_d) return;
  std::string key = s_d->key;
  ui_detail_close();
  ui_rename_device(key);
}

static lv_obj_t *section(lv_obj_t *parent, const char *icon, const char *title, lv_obj_t **val_out) {
  lv_obj_t *box = lv_obj_create(parent);
  ui_plain(box);
  lv_obj_set_size(box, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_row(box, 14, 0);
  lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
  lv_obj_t *row = lv_obj_create(box);
  ui_plain(row);
  lv_obj_set_size(row, lv_pct(100), 30);
  lv_obj_t *ic = ui_icon(row, icon, F_ICON_S, C_TEXT2);
  lv_obj_align(ic, LV_ALIGN_LEFT_MID, 0, 0);
  lv_obj_t *t = ui_label(row, title, F_BODY, C_TEXT);
  lv_obj_align(t, LV_ALIGN_LEFT_MID, 34, 0);
  *val_out = ui_label(row, "", F_BODY, C_TEXT2);
  lv_obj_align(*val_out, LV_ALIGN_RIGHT_MID, 0, 0);
  return box;
}

static lv_obj_t *make_slider(lv_obj_t *box, int min, int max, lv_event_cb_t cb, lv_color_t col) {
  lv_obj_t *s = lv_slider_create(box);
  lv_obj_set_width(s, lv_pct(100));
  ui_style_slider(s, col);
  lv_obj_set_height(s, 18);
  lv_slider_set_range(s, min, max);
  lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_add_event_cb(s, cb, LV_EVENT_RELEASED, nullptr);
  return s;
}

void ui_detail_update() {
  if (!s_d) return;
  ControlView v;
  if (!z2m_get(s_d->key, v)) {
    ui_detail_close();
    return;
  }
  Layout lay = layout_names_for(v.key);   // nur dieser eine Name, keine Kopie des ganzen Layouts
  lv_label_set_text(s_d->title, layout_label(lay, v).c_str());
  bool on = v.known && v.on;
  lv_color_t c = light_display_color(v);
  lv_obj_set_style_bg_color(s_d->hdr_bg, on ? c : C_FIELD, 0);
  lv_obj_set_style_text_color(s_d->hdr_icon, on ? (lv_color_brightness(c) > 150 ? C_INK : lv_color_white()) : C_TEXT2, 0);
  lv_obj_set_style_bg_color(s_d->power, on ? C_AMBER : C_FIELD, 0);
  lv_obj_set_style_text_color(s_d->power_icon, on ? C_INK : C_TEXT, 0);
  lv_obj_set_style_text_color(s_d->power_lbl, on ? C_INK : C_TEXT, 0);
  lv_label_set_text(s_d->power_lbl, !v.online ? "Nicht erreichbar" : (v.pending ? "…" : (on ? "An" : "Aus")));

  bool busy = millis() - s_d->t_touch < 1500;
  if (busy) return;
  if (s_d->bri && v.bri >= 0 && !lv_obj_has_state(s_d->bri, LV_STATE_PRESSED)) {
    int p = LV_MAX(1, v.bri_pct());
    lv_slider_set_value(s_d->bri, p, LV_ANIM_OFF);
    set_val_text(s_d->bri_val, "%d\xE2\x80\xAF%%", p);
  }
  if (s_d->ct && v.ct > 0 && !lv_obj_has_state(s_d->ct, LV_STATE_PRESSED)) {
    lv_slider_set_value(s_d->ct, ct_to_slider(s_d, constrain(v.ct, s_d->ct_min, s_d->ct_max)), LV_ANIM_OFF);
    set_val_text(s_d->ct_val, "%d\xE2\x80\xAFK", 1000000 / v.ct / 50 * 50);
  }
  float h, s;
  if (s_d->wheel && light_hs(v, h, s)) {
    s_d->hue = h;
    s_d->sat = s;
    lv_color_hsv_t hsv;
    hsv.h = (uint16_t)h % 360;
    hsv.s = 100;
    hsv.v = 100;
    lv_colorwheel_set_hsv(s_d->wheel, hsv);
    lv_slider_set_value(s_d->sat_sl, (int)s, LV_ANIM_OFF);
    set_val_text(s_d->sat_val, "%d\xE2\x80\xAF%%", (int)s);
    update_preview();
  }
}

void ui_detail_open(const std::string &key) {
  ControlView v;
  if (!z2m_get(key, v)) {
    ui_toast(ui_dev_gone_text(key));
    return;
  }
  if (s_d) lv_obj_del(s_d->overlay);
  Detail *d = new Detail();
  s_d = d;
  d->key = key;
  d->has_color = v.kind == CTL_LIGHT && v.color != COLOR_NONE;
  d->ct_min = v.ct_min;
  d->ct_max = v.ct_max > v.ct_min ? v.ct_max : v.ct_min + 1;

  d->overlay = lv_obj_create(lv_layer_top());
  ui_plain(d->overlay);
  lv_obj_set_size(d->overlay, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->overlay, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->overlay, LV_OPA_60, 0);
  lv_obj_add_flag(d->overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->overlay, on_overlay_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->overlay, on_overlay_delete, LV_EVENT_DELETE, d);

  lv_obj_t *card = d->card = lv_obj_create(d->overlay);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  const int card_w = LV_MIN(d->has_color ? 840 : 600, LV_HOR_RES - 40);   // 800x480: schmaler
  lv_obj_set_size(card, card_w, LV_SIZE_CONTENT);
  lv_obj_set_style_max_height(card, LV_VER_RES - 20, 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 28, 0);
  lv_obj_set_style_pad_row(card, 22, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  // Kopf
  lv_obj_t *hdr = lv_obj_create(card);
  ui_plain(hdr);
  lv_obj_set_size(hdr, lv_pct(100), 64);
  d->hdr_bg = lv_obj_create(hdr);
  ui_plain(d->hdr_bg);
  lv_obj_set_size(d->hdr_bg, 64, 64);
  lv_obj_set_style_radius(d->hdr_bg, 20, 0);
  lv_obj_set_style_bg_opa(d->hdr_bg, LV_OPA_COVER, 0);
  Layout lay = layout_get();
  std::string icon_id;
  for (auto &p : lay.pages)
    for (auto &t : p.tiles)
      if (t.key == key && !t.icon.empty()) icon_id = t.icon;
  if (icon_id.empty()) icon_id = v.kind == CTL_SWITCH ? "plug" : "bulb";
  d->hdr_icon = ui_icon(d->hdr_bg, icon_any(icon_id.c_str()), F_ICON_M, C_TEXT2);
  lv_obj_center(d->hdr_icon);
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  lv_label_set_long_mode(d->title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(d->title, card_w - 56 - 64 - 20 - 130);
  lv_obj_align(d->title, LV_ALIGN_TOP_LEFT, 84, 2);
  std::string sub = v.vendor.empty() ? v.model : v.vendor + " " + v.model;
  if (!v.ep.empty()) sub += tr("  ·  Kanal ") + v.ep;
  d->subtitle = ui_label(hdr, sub.c_str(), F_SMALL, C_TEXT2);
  lv_obj_align(d->subtitle, LV_ALIGN_TOP_LEFT, 84, 38);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, close_cb, nullptr, 56);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_t *pb = ui_icon_button(hdr, ICON_PENCIL, rename_cb, nullptr, 56);
  lv_obj_align(pb, LV_ALIGN_RIGHT_MID, -64, 0);

  // Inhalt: links Regler, rechts Farbrad
  lv_obj_t *body = lv_obj_create(card);
  ui_plain(body);
  lv_obj_set_size(body, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(body, 36, 0);
  lv_obj_t *left = lv_obj_create(body);
  ui_plain(left);
  lv_obj_set_height(left, LV_SIZE_CONTENT);
  lv_obj_set_flex_grow(left, 1);
  lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(left, 26, 0);

  d->power = lv_obj_create(left);
  ui_plain(d->power);
  lv_obj_add_flag(d->power, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(d->power, 220, 64);
  lv_obj_set_style_radius(d->power, 32, 0);
  lv_obj_set_style_bg_opa(d->power, LV_OPA_COVER, 0);
  lv_obj_set_style_outline_width(d->power, 3, LV_STATE_PRESSED);
  lv_obj_set_style_outline_color(d->power, lv_color_white(), LV_STATE_PRESSED);
  lv_obj_set_style_outline_opa(d->power, LV_OPA_40, LV_STATE_PRESSED);
  lv_obj_set_style_pad_hor(d->power, 22, 0);
  lv_obj_set_style_pad_column(d->power, 12, 0);
  lv_obj_set_flex_flow(d->power, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(d->power, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  d->power_icon = ui_icon(d->power, ICON_POWER, F_ICON_S, C_TEXT);
  d->power_lbl = ui_label(d->power, "", F_BODY, C_TEXT);
  lv_obj_add_event_cb(d->power, power_cb, LV_EVENT_CLICKED, nullptr);

  if (v.has_bri) {
    lv_obj_t *box = section(left, ICON_SUN, "Helligkeit", &d->bri_val);
    d->bri = make_slider(box, 1, 100, bri_cb, C_AMBER);
    lv_slider_set_value(d->bri, LV_MAX(1, v.bri_pct()), LV_ANIM_OFF);
  }
  if (v.has_ct) {
    lv_obj_t *box = section(left, ICON_THERMO, "Farbtemperatur", &d->ct_val);
    d->ct = make_slider(box, d->ct_min, d->ct_max, ct_cb, C_TEXT);
    lv_obj_set_style_bg_opa(d->ct, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(d->ct, mired_color(d->ct_max), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_color(d->ct, mired_color(d->ct_min), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(d->ct, LV_GRAD_DIR_HOR, LV_PART_MAIN);
    lv_slider_set_value(d->ct, ct_to_slider(d, v.ct > 0 ? constrain(v.ct, d->ct_min, d->ct_max) : (d->ct_min + d->ct_max) / 2),
                        LV_ANIM_OFF);
  }
  if (d->has_color) {
    lv_obj_t *box = section(left, ICON_PALETTE, "Sättigung", &d->sat_val);
    d->sat_sl = make_slider(box, 0, 100, sat_cb, C_TEXT);
    lv_obj_set_style_bg_opa(d->sat_sl, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(d->sat_sl, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_grad_dir(d->sat_sl, LV_GRAD_DIR_HOR, LV_PART_MAIN);

    lv_obj_t *right = lv_obj_create(body);
    ui_plain(right);
    lv_obj_set_size(right, 270, 270);
    d->wheel = lv_colorwheel_create(right, true);
    lv_obj_set_size(d->wheel, 270, 270);
    lv_obj_center(d->wheel);
    lv_colorwheel_set_mode(d->wheel, LV_COLORWHEEL_MODE_HUE);
    lv_colorwheel_set_mode_fixed(d->wheel, true);
    lv_obj_set_style_arc_width(d->wheel, 34, LV_PART_MAIN);
    lv_obj_set_style_pad_all(d->wheel, 8, LV_PART_KNOB);
    lv_obj_set_style_border_width(d->wheel, 3, LV_PART_KNOB);
    lv_obj_set_style_border_color(d->wheel, lv_color_white(), LV_PART_KNOB);
    lv_obj_set_ext_click_area(d->wheel, 10);
    lv_obj_add_event_cb(d->wheel, wheel_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_add_event_cb(d->wheel, wheel_cb, LV_EVENT_RELEASED, nullptr);
    d->preview = lv_obj_create(right);
    ui_plain(d->preview);
    lv_obj_set_size(d->preview, 150, 150);
    lv_obj_set_style_radius(d->preview, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(d->preview, LV_OPA_COVER, 0);
    lv_obj_center(d->preview);
    lv_color_hsv_t hsv;
    hsv.h = 30; hsv.s = 100; hsv.v = 100;
    lv_colorwheel_set_hsv(d->wheel, hsv);
    lv_slider_set_value(d->sat_sl, (int)d->sat, LV_ANIM_OFF);
    update_preview();
  }
  if (!v.has_bri && !v.has_ct && !d->has_color) {
    lv_obj_t *hint = ui_label(left, v.kind == CTL_SWITCH ? "Schaltbares Gerät ohne weitere Einstellungen."
                                                          : "Diese Lampe lässt sich nur ein- und ausschalten.",
                              F_SMALL, C_TEXT2);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, lv_pct(100));
  }
  d->t_touch = 0;
  ui_detail_update();
}

// ---------------------------------------------------------------- Dimmer am Satelliten (Schalter mit Helligkeit)
// Kleines Fenster: Ein/Aus und Helligkeit. Gesendet wird beim Ziehen hoechstens alle 300 ms und beim Loslassen.
#include "../panelsat.h"

struct DimWin {
  std::string key;
  lv_obj_t *overlay = nullptr, *slider = nullptr, *val = nullptr, *power_lbl = nullptr, *power = nullptr;
  uint32_t t_send = 0;
  bool on = false;
};
static DimWin *s_dim = nullptr;

static void dim_delete_cb(lv_event_t *e) {
  DimWin *d = (DimWin *)lv_event_get_user_data(e);
  if (d == s_dim) s_dim = nullptr;
  delete d;
}

static void dim_overlay_cb(lv_event_t *e) {
  if (s_dim && lv_event_get_target(e) == lv_event_get_current_target(e)) lv_obj_del_async(s_dim->overlay);
}

static void dim_show(bool on, int pct) {
  if (!s_dim) return;
  s_dim->on = on;
  lv_obj_set_style_bg_color(s_dim->power, on ? C_AMBER : C_FIELD, 0);
  lv_obj_set_style_text_color(s_dim->power_lbl, on ? C_INK : C_TEXT, 0);
  lv_label_set_text(s_dim->power_lbl, on ? "An" : "Aus");
  set_val_text(s_dim->val, "%d\xE2\x80\xAF%%", pct);
}

static void dim_slider_cb(lv_event_t *e) {
  if (!s_dim) return;
  int v = lv_slider_get_value(s_dim->slider);
  bool released = lv_event_get_code(e) == LV_EVENT_RELEASED;
  uint32_t now = millis();
  dim_show(true, v);
  if (!released && now - s_dim->t_send < 300) return;
  s_dim->t_send = now;
  std::string err;
  if (!panelsat_dim(s_dim->key, v, &err) && released) ui_toast(err.c_str());
}

static void dim_power_cb(lv_event_t *) {
  if (!s_dim) return;
  std::string err;
  bool on = !s_dim->on;
  if (!panelsat_switch(s_dim->key, on, &err)) {
    ui_toast(err.c_str());
    return;
  }
  dim_show(on, lv_slider_get_value(s_dim->slider));
}

void ui_dim_open(const std::string &key, const std::string &title) {
  SatPoint p;
  if (!panelsat_point_get(key, p) || p.kind != SP_SWITCH || p.bri < 0) return;
  if (s_dim) lv_obj_del(s_dim->overlay);
  DimWin *d = new DimWin();
  s_dim = d;
  d->key = key;
  d->overlay = lv_obj_create(lv_layer_top());
  ui_plain(d->overlay);
  lv_obj_set_size(d->overlay, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->overlay, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->overlay, LV_OPA_60, 0);
  lv_obj_add_flag(d->overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->overlay, dim_overlay_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->overlay, dim_delete_cb, LV_EVENT_DELETE, d);

  lv_obj_t *card = lv_obj_create(d->overlay);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(card, LV_MIN(560, LV_HOR_RES - 40), LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 28, 0);
  lv_obj_set_style_pad_row(card, 22, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  lv_obj_t *t = ui_label(card, "", F_TITLE, C_TEXT);
  ui_label_set(t, title.empty() ? p.name.c_str() : title.c_str());   // Geraetename: nicht uebersetzen
  lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);
  lv_obj_set_width(t, lv_pct(100));

  d->power = lv_obj_create(card);
  ui_plain(d->power);
  lv_obj_add_flag(d->power, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(d->power, lv_pct(100), 64);
  lv_obj_set_style_radius(d->power, 18, 0);
  lv_obj_set_style_bg_opa(d->power, LV_OPA_COVER, 0);
  lv_obj_add_event_cb(d->power, dim_power_cb, LV_EVENT_CLICKED, nullptr);
  d->power_lbl = ui_label(d->power, "", F_BODY, C_TEXT);
  lv_obj_center(d->power_lbl);

  lv_obj_t *box = section(card, ICON_SUN, "Helligkeit", &d->val);
  d->slider = make_slider(box, 1, 100, dim_slider_cb, C_AMBER);
  lv_slider_set_value(d->slider, LV_MAX(1, (int)p.bri), LV_ANIM_OFF);
  dim_show(p.on, LV_MAX(1, (int)p.bri));
}

// ---------------------------------------------------------------- Fremde Geraete (MQTT): Rollo, Klima, Luefter, Zahl, Auswahl
// Ein Fenster fuer alles, was ueber MQTT-Discovery, Tasmota oder Zigbee2MQTT kommt und mehr als an/aus kann.
// Zustand jede Sekunde neu; Schieber senden beim Loslassen, Knoepfe sofort.
#include "../mqtt_disco.h"

struct CtlWin {
  std::string key;
  PointCtl c;
  lv_obj_t *overlay = nullptr, *card = nullptr, *state = nullptr, *val = nullptr, *slider = nullptr;
  lv_obj_t *power = nullptr, *power_lbl = nullptr, *tgt = nullptr;
  std::vector<lv_obj_t *> chips;
  std::vector<std::string> chip_val;
  lv_timer_t *tm = nullptr;
  float num = NAN;          // Zahl bzw. Sollwert (zuletzt eingestellt)
  uint32_t t_touch = 0;     // zuletzt bedient: Anzeige kurz nicht ueberschreiben
};
static CtlWin *s_cw = nullptr;

static int cw_dec(float step) { return step >= 0.999f ? 0 : step >= 0.099f ? 1 : 2; }
static std::string cw_numtxt(float v) {   // Befehlswert mit Punkt
  char b[24];
  snprintf(b, sizeof(b), "%.3f", v);
  std::string s = b;
  while (!s.empty() && s.back() == '0') s.pop_back();
  if (!s.empty() && s.back() == '.') s.pop_back();
  return s;
}

static void cw_send(char what, const std::string &v) {
  if (!s_cw) return;
  s_cw->t_touch = millis();
  std::string err;
  if (!panelsat_point_set(s_cw->key, what, v, &err)) ui_toast(err.empty() ? tr("Nicht möglich.") : err.c_str());
}

static void cw_refresh(bool force);

static void cw_delete_cb(lv_event_t *e) {
  CtlWin *w = (CtlWin *)lv_event_get_user_data(e);
  if (w->tm) lv_timer_del(w->tm);
  if (w == s_cw) s_cw = nullptr;
  delete w;
}
static void cw_overlay_cb(lv_event_t *e) {
  if (s_cw && lv_event_get_target(e) == lv_event_get_current_target(e)) lv_obj_del_async(s_cw->overlay);
}
static void cw_timer_cb(lv_timer_t *) { cw_refresh(false); }

static lv_obj_t *cw_row(lv_obj_t *parent) {
  lv_obj_t *r = lv_obj_create(parent);
  ui_plain(r);
  lv_obj_set_size(r, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_style_pad_column(r, 10, 0);
  lv_obj_set_style_pad_row(r, 10, 0);
  return r;
}

// Knopf mit Text (translate = deutscher Text des Panels, sonst Text vom Geraet unveraendert)
static lv_obj_t *cw_btn(lv_obj_t *parent, const std::string &txt, bool translate, lv_event_cb_t cb, intptr_t ud, bool grow) {
  lv_obj_t *b = lv_obj_create(parent);
  ui_plain(b);
  lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_height(b, 56);
  lv_obj_set_width(b, grow ? 0 : LV_SIZE_CONTENT);
  if (grow) lv_obj_set_flex_grow(b, 1);
  lv_obj_set_style_pad_hor(b, 20, 0);
  lv_obj_set_style_radius(b, 28, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, C_FIELD, 0);
  lv_obj_set_flex_flow(b, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(b, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *l = ui_label(b, "", F_BODY, C_TEXT);
  if (translate) lv_label_set_text(l, txt.c_str());
  else ui_label_set(l, txt.c_str());
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void *)ud);
  return b;
}
static void cw_btn_sel(lv_obj_t *b, bool sel) {
  lv_obj_set_style_bg_color(b, sel ? C_AMBER : C_FIELD, 0);
  lv_obj_t *l = lv_obj_get_child(b, 0);
  if (l) lv_obj_set_style_text_color(l, sel ? C_INK : C_TEXT, 0);
}

static void cw_cover_cb(lv_event_t *e) { cw_send((char)(intptr_t)lv_event_get_user_data(e), ""); }

static void cw_chip_cb(lv_event_t *e) {
  if (!s_cw) return;
  size_t i = (size_t)(intptr_t)lv_event_get_user_data(e);
  if (i >= s_cw->chip_val.size()) return;
  const std::string v = s_cw->chip_val[i];
  cw_send(s_cw->c.ctl == SPC_SELECT ? 'v' : 'm', v);
  s_cw->c.text = v;
  for (size_t j = 0; j < s_cw->chips.size(); j++) cw_btn_sel(s_cw->chips[j], j == i);
}

static void cw_power_cb(lv_event_t *) {
  if (!s_cw) return;
  std::string err;
  bool on = !s_cw->c.on;
  s_cw->t_touch = millis();
  if (!panelsat_switch(s_cw->key, on, &err)) {
    ui_toast(err.c_str());
    return;
  }
  s_cw->c.on = on;
  cw_refresh(true);
}

// Schieber: Rollo-Position, Luefter-Prozent, Zahl (in Schritten)
static float cw_slider_value(int v) {
  const PointCtl &c = s_cw->c;
  return c.ctl == SPC_NUMBER ? c.vmin + v * c.step : (float)v;
}
static void cw_show_slider_val(float v) {
  if (!s_cw || !s_cw->val) return;
  const PointCtl &c = s_cw->c;
  std::string t = c.ctl == SPC_NUMBER ? ui_num(v, cw_dec(c.step), c.unit.c_str()) : std::to_string((int)v) + "\xE2\x80\xAF%";
  ui_label_set(s_cw->val, t.c_str());
}
static void cw_slider_cb(lv_event_t *e) {
  if (!s_cw) return;
  float v = cw_slider_value(lv_slider_get_value(s_cw->slider));
  s_cw->t_touch = millis();
  cw_show_slider_val(v);
  if (lv_event_get_code(e) != LV_EVENT_RELEASED) return;
  if (s_cw->c.ctl == SPC_NUMBER) {
    s_cw->num = v;
    cw_send('v', cw_numtxt(v));
  } else {
    cw_send('p', std::to_string((int)v));
  }
}

// − / +: Zahl bzw. Sollwert um einen Schritt
static void cw_step_cb(lv_event_t *e) {
  if (!s_cw) return;
  int dir = (int)(intptr_t)lv_event_get_user_data(e);
  PointCtl &c = s_cw->c;
  float cur = !isnan(s_cw->num) ? s_cw->num : c.ctl == SPC_CLIMATE ? c.target : c.value;
  if (isnan(cur)) cur = c.ctl == SPC_CLIMATE ? 20 : c.vmin;
  float st = c.step > 0 ? c.step : 1;
  float v = std::max(c.vmin, std::min(c.vmax, roundf((cur + dir * st) / st) * st));
  s_cw->num = v;
  s_cw->t_touch = millis();
  if (c.ctl == SPC_CLIMATE) {
    if (s_cw->tgt) ui_label_set(s_cw->tgt, ui_num(v, cw_dec(st), c.unit.c_str()).c_str());
    cw_send('t', cw_numtxt(v));
  } else {
    if (s_cw->slider) lv_slider_set_value(s_cw->slider, (int)lroundf((v - c.vmin) / st), LV_ANIM_OFF);
    cw_show_slider_val(v);
    cw_send('v', cw_numtxt(v));
  }
}

// Zeile − Wert +
static lv_obj_t *cw_stepper(lv_obj_t *parent, lv_obj_t **val_out) {
  lv_obj_t *r = lv_obj_create(parent);
  ui_plain(r);
  lv_obj_set_size(r, lv_pct(100), 64);
  lv_obj_t *m = cw_btn(r, "\xE2\x88\x92", false, cw_step_cb, -1, false);
  lv_obj_set_width(m, 88);
  lv_obj_align(m, LV_ALIGN_LEFT_MID, 0, 0);
  lv_obj_t *p = cw_btn(r, "+", false, cw_step_cb, 1, false);
  lv_obj_set_width(p, 88);
  lv_obj_align(p, LV_ALIGN_RIGHT_MID, 0, 0);
  *val_out = ui_label(r, "", F_TITLE, C_TEXT);
  lv_obj_center(*val_out);
  return r;
}

static std::string cw_state_text(const PointCtl &c) {
  switch (c.ctl) {
    case SPC_COVER:
      if (c.moving > 0) return tr("öffnet …");
      if (c.moving < 0) return tr("schließt …");
      if (c.pos >= 0) return std::string(tr("Position")) + " " + std::to_string(c.pos) + "\xE2\x80\xAF%";
      return c.on ? tr("Offen") : tr("Zu");
    case SPC_CLIMATE: {
      std::string s;
      if (!isnan(c.value)) s = std::string(tr("Ist")) + " " + ui_num(c.value, c.unit == "%" ? 0 : 1, c.unit.c_str());
      if (!c.action.empty()) s += (s.empty() ? "" : " · ") + mqd_mode_text(c.action);
      else if (!c.has_mode) s += (s.empty() ? "" : " · ") + std::string(c.on ? tr("An") : tr("Aus"));
      return s;
    }
    case SPC_FAN:
      return std::string(c.on ? tr("An") : tr("Aus")) + (c.text.empty() ? "" : " · " + mqd_mode_text(c.text));
    case SPC_SELECT:
      return mqd_mode_text(c.text);
    default:
      return std::string();
  }
}

static void cw_refresh(bool force) {
  if (!s_cw) return;
  PointCtl c;
  if (!panelsat_point_ctl(s_cw->key, c)) return;
  bool busy = millis() - s_cw->t_touch < 2500;   // gerade bedient: Rueckmeldung abwarten
  if (busy && !force) {
    c.on = s_cw->c.on;
    c.text = s_cw->c.text;
  }
  s_cw->c.value = c.value;
  s_cw->c.target = c.target;
  s_cw->c.pos = c.pos;
  s_cw->c.moving = c.moving;
  s_cw->c.action = c.action;
  s_cw->c.on = c.on;
  s_cw->c.text = c.text;
  if (s_cw->state) ui_label_set(s_cw->state, cw_state_text(c).c_str());
  if (s_cw->power) {
    lv_obj_set_style_bg_color(s_cw->power, c.on ? C_AMBER : C_FIELD, 0);
    lv_obj_set_style_text_color(s_cw->power_lbl, c.on ? C_INK : C_TEXT, 0);
    lv_label_set_text(s_cw->power_lbl, c.on ? "An" : "Aus");
  }
  if (!busy) {
    s_cw->num = NAN;
    if (s_cw->tgt && c.ctl == SPC_CLIMATE)
      ui_label_set(s_cw->tgt, isnan(c.target) ? "–" : ui_num(c.target, cw_dec(c.step), c.unit.c_str()).c_str());
    if (s_cw->slider && !lv_obj_has_state(s_cw->slider, LV_STATE_PRESSED)) {
      float v = c.ctl == SPC_NUMBER ? c.value : (float)c.pos;
      if (!isnan(v) && v >= (c.ctl == SPC_NUMBER ? c.vmin : 0)) {
        int sv = c.ctl == SPC_NUMBER ? (int)lroundf((v - c.vmin) / (c.step > 0 ? c.step : 1)) : (int)v;
        lv_slider_set_value(s_cw->slider, sv, LV_ANIM_OFF);
        cw_show_slider_val(v);
      }
    }
    for (size_t j = 0; j < s_cw->chips.size(); j++) cw_btn_sel(s_cw->chips[j], s_cw->chip_val[j] == c.text);
  }
}

void ui_ctl_open(const std::string &key, const std::string &title) {
  SatPoint p;
  PointCtl c;
  if (!panelsat_point_get(key, p) || !panelsat_point_ctl(key, c)) return;
  if (s_cw) lv_obj_del(s_cw->overlay);
  CtlWin *w = new CtlWin();
  s_cw = w;
  w->key = key;
  w->c = c;
  w->overlay = lv_obj_create(lv_layer_top());
  ui_plain(w->overlay);
  lv_obj_set_size(w->overlay, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(w->overlay, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(w->overlay, LV_OPA_60, 0);
  lv_obj_add_flag(w->overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(w->overlay, cw_overlay_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(w->overlay, cw_delete_cb, LV_EVENT_DELETE, w);

  lv_obj_t *card = lv_obj_create(w->overlay);
  w->card = card;
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(card, LV_MIN(600, LV_HOR_RES - 40), LV_SIZE_CONTENT);
  lv_obj_set_style_max_height(card, LV_VER_RES - 40, 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 28, 0);
  lv_obj_set_style_pad_row(card, 20, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  lv_obj_t *t = ui_label(card, "", F_TITLE, C_TEXT);
  ui_label_set(t, title.empty() ? p.name.c_str() : title.c_str());   // Geraetename: nicht uebersetzen
  lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);
  lv_obj_set_width(t, lv_pct(100));
  w->state = ui_label(card, "", F_BODY, C_TEXT2);

  auto power_btn = [&]() {
    w->power = lv_obj_create(card);
    ui_plain(w->power);
    lv_obj_add_flag(w->power, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(w->power, lv_pct(100), 64);
    lv_obj_set_style_radius(w->power, 18, 0);
    lv_obj_set_style_bg_opa(w->power, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(w->power, cw_power_cb, LV_EVENT_CLICKED, nullptr);
    w->power_lbl = ui_label(w->power, "", F_BODY, C_TEXT);
    lv_obj_center(w->power_lbl);
  };
  auto chips = [&](const char *icon, const char *head, bool translate) {
    lv_obj_t *dummy;
    section(card, icon, head, &dummy);
    lv_obj_t *r = cw_row(card);
    for (size_t i = 0; i < c.opts.size(); i++) {
      std::string lbl = translate ? mqd_mode_text(c.opts[i]) : c.opts[i];
      w->chips.push_back(cw_btn(r, lbl, false, cw_chip_cb, (intptr_t)i, false));
      w->chip_val.push_back(c.opts[i]);
    }
  };

  switch (c.ctl) {
    case SPC_COVER: {
      lv_obj_t *r = cw_row(card);
      lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
      cw_btn(r, "Auf", true, cw_cover_cb, 'o', true);
      if (c.has_stop) cw_btn(r, "Stopp", true, cw_cover_cb, 's', true);
      cw_btn(r, "Zu", true, cw_cover_cb, 'c', true);
      if (c.has_pos) {
        lv_obj_t *box = section(card, ICON_UMBRELLA, "Position", &w->val);
        w->slider = make_slider(box, 0, 100, cw_slider_cb, C_AMBER);
      }
      break;
    }
    case SPC_CLIMATE:
      if (c.has_power) power_btn();
      if (c.has_target) {
        lv_obj_t *dummy;
        section(card, c.unit == "%" ? ICON_DROP : ICON_THERMO, "Sollwert", &dummy);
        cw_stepper(card, &w->tgt);
      }
      if (c.has_mode) chips(ICON_LIST, "Betriebsart", true);
      break;
    case SPC_FAN:
      if (c.has_power) power_btn();
      if (c.has_pos) {
        lv_obj_t *box = section(card, ICON_FAN, "Stufe", &w->val);
        w->slider = make_slider(box, 1, 100, cw_slider_cb, C_AMBER);
      }
      if (c.has_mode) chips(ICON_LIST, "Betriebsart", true);
      break;
    case SPC_NUMBER: {
      float st = c.step > 0 ? c.step : 1;
      int n = (int)lroundf((c.vmax - c.vmin) / st);
      lv_obj_t *box = section(card, ICON_INFO, "Wert", &w->val);
      if (n > 0 && n <= 2000) w->slider = make_slider(box, 0, n, cw_slider_cb, C_AMBER);
      lv_obj_t *dummy;
      cw_stepper(card, &dummy);
      lv_obj_add_flag(dummy, LV_OBJ_FLAG_HIDDEN);   // Wert steht oben
      break;
    }
    case SPC_SELECT:
      chips(ICON_LIST, "Auswahl", false);
      break;
    default:
      break;
  }
  cw_refresh(true);
  if (c.ctl == SPC_NUMBER && w->val && !isnan(c.value)) cw_show_slider_val(c.value);
  w->tm = lv_timer_create(cw_timer_cb, 1000, nullptr);
}
