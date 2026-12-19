// Wetter als ganze Seite – siehe ui_weatherpage.h
#include "ui_weatherpage.h"
#if WITH_WEATHERPAGE
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <string>
#include <time.h>
#include "ui_internal.h"
#include "theme.h"
#include "../fonts/icons.h"
#include "../i18n/i18n.h"

#define NB "\xE2\x80\xAF"   // schmales Leerzeichen vor Einheiten

static const float WX_SC = (UI_PORTRAIT ? LCD_V_RES : LCD_H_RES) / 1024.0f;
static int WP(float v) { return (int)lroundf(v * WX_SC); }

namespace {
struct WxUi {
  lv_obj_t *root = nullptr, *age = nullptr;
  std::string age_txt;
  uint32_t ver = 0;
  lv_timer_t *timer = nullptr;
};
WxUi s_w;
}  // namespace

static std::string num(float v, int dec) {
  if (isnan(v)) return "–";
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  if (!strcmp(b, "-0")) strcpy(b, "0");
  if (UI_DECIMAL_COMMA)
    for (char *p = b; *p; p++)
      if (*p == '.') *p = ',';
  return b;
}
static std::string deg(float v) { return isnan(v) ? "–" : num(v, 0) + NB "°"; }
static std::string degc(float v) { return isnan(v) ? "–" : num(v, 1) + NB "°C"; }

static const char *WD[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};

static std::string day_name(const WeatherData &d, int i) {
  if (i == 0) return tr("Heute");
  if (i == 1) return tr("Morgen");
  time_t t = d.days[i].t + d.utc_off;
  struct tm tm;
  gmtime_r(&t, &tm);
  return tr(WD[tm.tm_wday]);
}

static std::string clock_of(int32_t unix, int32_t off) {
  if (!unix) return "–";
  time_t t = unix + off;
  struct tm tm;
  gmtime_r(&t, &tm);
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", tm.tm_hour, tm.tm_min);
  return b;
}

static std::string age_text(int32_t s) {
  if (s < 0) return "";
  char b[64];
  if (s < 90) snprintf(b, sizeof(b), "%s", tr("gerade aktualisiert"));
  else if (s < 5400) snprintf(b, sizeof(b), tr("vor %d min"), (int)(s / 60));
  else snprintf(b, sizeof(b), tr("vor %d h"), (int)(s / 3600));
  return std::string(tr("Wetterdaten: Open-Meteo.com")) + "  ·  " + b;
}

static lv_color_t icon_color(const char *id) {
  if (!strcmp(id, "sun")) return C_AMBER;
  if (!strcmp(id, "cloud_sun")) return C_AMBER;
  if (!strcmp(id, "cloud_rain") || !strcmp(id, "cloud_bolt")) return C_BLUE;
  return C_TEXT;
}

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

// Grosses Wettersymbol: Symbolschrift 44 px, doppelt gezoomt (spart die grossen Symbolschriften im Flash)
static lv_obj_t *big_icon(lv_obj_t *par, const char *id) {
  lv_obj_t *box = lv_obj_create(par);
  ui_plain(box);
  int sz = lv_font_get_line_height(F_ICON_L) * 2;
  lv_obj_set_size(box, sz, sz);
  lv_obj_t *ic = ui_icon(box, icon_utf8(id), F_ICON_L, icon_color(id));
  lv_obj_center(ic);
  lv_obj_set_style_transform_pivot_x(ic, lv_font_get_line_height(F_ICON_L) / 2, 0);
  lv_obj_set_style_transform_pivot_y(ic, lv_font_get_line_height(F_ICON_L) / 2, 0);
  lv_obj_set_style_transform_zoom(ic, 512, 0);
  return box;
}

// Kennwert: kleine graue Ueberschrift, darunter der Wert
static void stat(lv_obj_t *par, int x, int y, int w, const char *name, const std::string &val) {
  lv_obj_t *n = ui_label(par, name, F_SMALL, C_TEXT2);
  lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
  lv_obj_set_width(n, w);
  lv_obj_set_pos(n, x, y);
  // Wert: passt er bei F_BODY nicht in die Breite (schmale Kacheln auf kleinen Displays, z. B.
  // "Sonne 08:08 – 16:18"), eine Stufe kleiner zeichnen und auf eine Zeile festnageln – dann bricht
  // die Uhrzeit nie mitten in der Zahl um, sondern wird notfalls mit "…" gekürzt.
  const lv_font_t *vf = F_BODY;
  lv_point_t sz;
  lv_txt_get_size(&sz, val.c_str(), F_BODY, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  if (sz.x > w) vf = F_SMALL;
  lv_obj_t *v = ui_label(par, val.c_str(), vf, C_TEXT);
  lv_label_set_long_mode(v, LV_LABEL_LONG_DOT);
  lv_obj_set_width(v, w);
  lv_obj_set_height(v, lv_font_get_line_height(vf));
  lv_obj_set_pos(v, x, y + lv_font_get_line_height(F_SMALL) + WP(2));
}

static void message(lv_obj_t *root, const char *title, const std::string &text) {
  lv_obj_t *t = ui_label(root, title, F_TITLE, C_TEXT);
  lv_obj_align(t, LV_ALIGN_CENTER, 0, -WP(30));
  lv_obj_t *l = ui_label(root, text.c_str(), F_BODY, C_TEXT2);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, lv_pct(80));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(l, LV_ALIGN_CENTER, 0, WP(30));
}

static void build_now(lv_obj_t *c, const WeatherData &d, int w, int h) {
  const int px = WP(22);
  const char *id = weather_code_icon(d.code, d.day);
  lv_obj_t *ic = big_icon(c, id);
  int isz = lv_obj_get_style_width(ic, 0);
  int top = UI_PORTRAIT ? WP(18) : (h - isz) / 2 - WP(10);
  if (top < WP(8)) top = WP(8);
  lv_obj_set_pos(ic, px, top);
  int tx = px + isz + WP(18);
  lv_obj_t *t = ui_label(c, degc(d.temp).c_str(), F_BIG, C_TEXT);
  lv_obj_set_pos(t, tx, top + WP(4));
  int y = top + WP(4) + lv_font_get_line_height(F_BIG);
  lv_obj_t *desc = ui_label(c, tr(weather_code_text(d.code)), F_BODY, C_TEXT);
  lv_label_set_long_mode(desc, LV_LABEL_LONG_DOT);
  int left_w = UI_PORTRAIT ? w - tx - px : w * 46 / 100 - tx;
  lv_obj_set_width(desc, left_w);
  lv_obj_set_pos(desc, tx, y);
  y += lv_font_get_line_height(F_BODY) + WP(2);
  std::string where = d.gps ? std::string(tr("GPS-Standort")) : d.place;
  if (where.empty()) where = num((float)d.lat, 2) + ", " + num((float)d.lon, 2);
  lv_obj_t *pl = ui_label(c, where.c_str(), F_SMALL, C_TEXT2);
  lv_label_set_long_mode(pl, LV_LABEL_LONG_DOT);
  lv_obj_set_width(pl, left_w);
  lv_obj_set_pos(pl, tx, y);

  // Kennwerte: quer rechts 3 x 2, hochkant darunter 2 x 3
  std::string wind = num(d.wind, 0) + NB "km/h";
  std::string dir = d.wdir == d.wdir ? std::string(tr(weather_wind_dir(d.wdir))) : std::string();
  if (!dir.empty()) wind += " " + dir;
  const WeatherDay *td = d.ndays ? &d.days[0] : nullptr;
  std::string sun = td ? clock_of(td->rise, d.utc_off) + " – " + clock_of(td->set, d.utc_off) : std::string("–");
  struct S { const char *n; std::string v; } st[6] = {
      {tr("Gefühlt"), degc(d.feel)},
      {tr("Wind"), wind},
      {tr("Böen"), num(d.gust, 0) + NB "km/h"},
      {tr("Luftfeuchte"), num(d.hum, 0) + NB "%"},
      {tr("Luftdruck"), num(d.press, 0) + NB "hPa"},
      {tr("Sonne"), sun},
  };
  int cols = UI_PORTRAIT ? 2 : 3;
  int gx = UI_PORTRAIT ? px : w * 48 / 100;
  int gw = w - gx - px;
  int rowh = lv_font_get_line_height(F_SMALL) + lv_font_get_line_height(F_BODY) + WP(14);
  int gy = UI_PORTRAIT ? top + isz + WP(14) : (h - 2 * rowh) / 2 - WP(6);
  int cw = gw / cols;
  for (int i = 0; i < 6; i++) stat(c, gx + (i % cols) * cw, gy + (i / cols) * rowh, cw - WP(10), st[i].n, st[i].v);

  s_w.age_txt = age_text(d.age_s);
  s_w.age = ui_label(c, s_w.age_txt.c_str(), F_SMALL, C_TEXT3);
  lv_obj_align(s_w.age, LV_ALIGN_BOTTOM_RIGHT, -px, -WP(8));
}

// Ein Tag als Karte (quer, nebeneinander)
static void day_card(lv_obj_t *root, const WeatherData &d, int i, int x, int y, int w, int h) {
  const WeatherDay &dy = d.days[i];
  lv_obj_t *c = card(root, x, y, w, h);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_ver(c, WP(8), 0);
  if (i == 0) lv_obj_set_style_border_color(c, C_AMBER, 0);
  ui_label(c, day_name(d, i).c_str(), F_BODY, i == 0 ? C_AMBER : C_TEXT);
  const char *id = weather_code_icon(dy.code, true);
  ui_icon(c, icon_utf8(id), F_ICON_L, icon_color(id));
  ui_label(c, deg(dy.tmax).c_str(), F_TITLE, C_TEXT);
  ui_label(c, deg(dy.tmin).c_str(), F_BODY, C_TEXT2);
  std::string r = dy.prob >= 0 ? std::to_string(dy.prob) + NB "%" : std::string("–");
  ui_label(c, r.c_str(), F_SMALL, dy.prob >= 50 ? C_BLUE : C_TEXT2);
  ui_label(c, (num(dy.rain, 1) + NB "mm").c_str(), F_SMALL, C_TEXT3);
}

// Ein Tag als Zeile (hochkant, untereinander)
static void day_row(lv_obj_t *root, const WeatherData &d, int i, int x, int y, int w, int h) {
  const WeatherDay &dy = d.days[i];
  lv_obj_t *c = card(root, x, y, w, h);
  if (i == 0) lv_obj_set_style_border_color(c, C_AMBER, 0);
  const int px = WP(18);
  lv_obj_t *n = ui_label(c, day_name(d, i).c_str(), F_BODY, i == 0 ? C_AMBER : C_TEXT);
  lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
  lv_obj_set_width(n, w * 22 / 100);
  lv_obj_align(n, LV_ALIGN_LEFT_MID, px, 0);
  const char *id = weather_code_icon(dy.code, true);
  lv_obj_t *ic = ui_icon(c, icon_utf8(id), F_ICON_M, icon_color(id));
  lv_obj_align(ic, LV_ALIGN_LEFT_MID, px + w * 22 / 100, 0);
  lv_obj_t *mx = ui_label(c, deg(dy.tmax).c_str(), F_TITLE, C_TEXT);
  lv_obj_align(mx, LV_ALIGN_LEFT_MID, px + w * 36 / 100, 0);
  lv_obj_t *mn = ui_label(c, deg(dy.tmin).c_str(), F_BODY, C_TEXT2);
  lv_obj_align(mn, LV_ALIGN_LEFT_MID, px + w * 52 / 100, 0);
  std::string r = (dy.prob >= 0 ? std::to_string(dy.prob) + NB "%" : std::string("–")) + "  " + num(dy.rain, 1) + NB "mm";
  lv_obj_t *rl = ui_label(c, r.c_str(), F_SMALL, dy.prob >= 50 ? C_BLUE : C_TEXT2);
  lv_obj_align(rl, LV_ALIGN_RIGHT_MID, -px, 0);
}

static void build_content() {
  lv_obj_t *root = s_w.root;
  lv_obj_clean(root);
  s_w.age = nullptr;
  WeatherData d = weather_get();
  s_w.ver = weather_version();
  if (!d.on) {
    message(root, tr("Wetter"), tr("Wetter ist aus – in der Weboberfläche einschalten: Einstellungen, Fahrzeug, Wetter."));
    bubble_all(root);
    return;
  }
  if (d.age_s < 0 || isnan(d.temp)) {
    message(root, tr("Wetter"), d.status.empty() ? std::string(tr("Noch keine Wetterdaten")) : std::string(tr(d.status)));
    bubble_all(root);
    return;
  }
  const int pad = WP(20), gap = WP(12), W = LCD_H_RES - 2 * pad;
  const int top = WP(12), bottom = UI_CONTENT_H - WP(28);   // unten Platz fuer die Seitenpunkte
  int nh = UI_PORTRAIT ? (bottom - top) * 36 / 100 : (bottom - top) * 42 / 100;
  lv_obj_t *now = card(root, pad, top, W, nh);
  build_now(now, d, W, nh);
  int y = top + nh + gap, n = d.ndays;
  if (n > 0) {
    if (UI_PORTRAIT) {
      int rh = (bottom - y - (n - 1) * gap / 2) / n;
      for (int i = 0; i < n; i++) day_row(root, d, i, pad, y + i * (rh + gap / 2), W, rh);
    } else {
      int cw = (W - (n - 1) * gap) / n;
      for (int i = 0; i < n; i++) day_card(root, d, i, pad + i * (cw + gap), y, cw, bottom - y);
    }
  }
  bubble_all(root);
}

static void tick(lv_timer_t *) {
  if (!s_w.root) return;
  if (weather_version() != s_w.ver) {
    build_content();
    return;
  }
  if (s_w.age) {   // nur "vor x min" nachfuehren
    std::string a = age_text(weather_get().age_s);
    if (a != s_w.age_txt) {
      s_w.age_txt = a;
      lv_label_set_text(s_w.age, a.c_str());
    }
  }
}

void ui_weatherpage_forget() {
  if (s_w.timer) lv_timer_del(s_w.timer);
  s_w = WxUi();
}

void ui_weatherpage_build(lv_obj_t *parent) {
  ui_weatherpage_forget();
  lv_obj_t *root = lv_obj_create(parent);
  ui_plain(root);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  s_w.root = root;
  build_content();
  s_w.timer = lv_timer_create(tick, 5000, nullptr);
}
#endif
