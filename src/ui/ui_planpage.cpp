// Grundriss als Seite – siehe ui_planpage.h
// Geometrie wie im Webeditor (planGeo in web/editor.src.html): beide muessen gleich rechnen, sonst liegen die Kacheln
// im Editor in einem anderen Bereich als am Panel.
#include "ui_planpage.h"
#if WITH_PLANPAGE
#include <Arduino.h>
#include <math.h>
#include <string>
#include <vector>
#include "ui_internal.h"
#include "theme.h"

namespace {
struct ZoneUi {
  lv_obj_t *obj = nullptr;
  lv_area_t a;          // Bildschirm-Rechteck (fuer die Licht-Zuordnung)
  uint32_t sig = 1;     // zuletzt gezeichneter Zustand (0 = aus, sonst Farbe | 1<<24)
};
struct TileRef {
  std::string key;
  int16_t cx, cy;       // Mittelpunkt der Kachel
};
struct PlanUi {
  lv_obj_t *root = nullptr;
  std::vector<ZoneUi> zones;
  std::vector<TileRef> tiles;
  uint32_t last_ms = 0;
};
PlanUi s_p;

// Fahrzeug-Koordinaten (u laengs 0..1000 ab vorn, v quer 0..1000) -> Bildschirm
struct Geo {
  bool pt;              // hochkant: vorn ist oben, sonst vorn links
  float s;              // Pixel je cm
  float lpx, bpx;       // Aufbau in Pixeln (Laenge, Breite)
  float u0, v0;         // Bildschirmlage von u = 0 (Laengsachse) und v = 0 (Querachse)
};

const float DRAWBAR = 0.14f;   // Wohnwagen: Deichsel vor dem Aufbau (Anteil der Laenge)
const float WHEEL_OUT = 0.06f; // Raeder ragen seitlich heraus (Anteil der Breite)

Geo geo(const PagePlan &pl) {
  Geo g;
  const float W = LCD_H_RES, H = UI_CONTENT_H;
  g.pt = H > W;
  const float LA = g.pt ? H : W, SA = g.pt ? W : H;
  const float m = roundf(SA * 0.06f);
  const bool cv = pl.v == "cv";
  const float ext = cv ? 1.0f + DRAWBAR : 1.0f;
  g.s = fminf((LA - 2 * m) / (pl.l * ext), (SA - 2 * m) / (pl.b * (1.0f + 2 * WHEEL_OUT)));
  g.lpx = pl.l * g.s;
  g.bpx = pl.b * g.s;
  g.u0 = (LA - g.lpx * ext) / 2 + (cv ? g.lpx * DRAWBAR : 0);
  g.v0 = (SA - g.bpx) / 2;
  return g;
}

// Rechteck in Fahrzeug-Koordinaten -> Bildschirm (hochkant um 90 Grad im Uhrzeigersinn gedreht)
lv_area_t to_screen(const Geo &g, float u, float v, float w, float h) {
  float a1 = g.u0 + u * g.lpx / 1000, a2 = g.u0 + (u + w) * g.lpx / 1000;   // Laengsachse
  float b1 = g.v0 + v * g.bpx / 1000, b2 = g.v0 + (v + h) * g.bpx / 1000;   // Querachse
  lv_area_t r;
  if (!g.pt) {
    r.x1 = lroundf(a1); r.x2 = lroundf(a2) - 1;
    r.y1 = lroundf(b1); r.y2 = lroundf(b2) - 1;
  } else {   // vorn oben; v = 0 (oben im Querformat) wandert nach rechts
    const float SA = LCD_H_RES;
    r.y1 = lroundf(a1); r.y2 = lroundf(a2) - 1;
    r.x1 = lroundf(SA - b2); r.x2 = lroundf(SA - b1) - 1;
  }
  return r;
}

lv_point_t to_point(const Geo &g, float u, float v) {
  float a = g.u0 + u * g.lpx / 1000, b = g.v0 + v * g.bpx / 1000;
  lv_point_t p;
  if (!g.pt) { p.x = lroundf(a); p.y = lroundf(b); }
  else { p.x = lroundf(LCD_H_RES - b); p.y = lroundf(a); }
  return p;
}

lv_obj_t *rect(lv_obj_t *parent, const lv_area_t &a) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, a.x1, a.y1);
  lv_obj_set_size(o, a.x2 - a.x1 + 1, a.y2 - a.y1 + 1);
  lv_obj_clear_flag(o, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
  lv_obj_add_flag(o, LV_OBJ_FLAG_GESTURE_BUBBLE);
  return o;
}

void paint_zone(ZoneUi &z, bool lit, uint32_t col) {
  uint32_t sig = lit ? (col | 0x1000000u) : 0;
  if (sig == z.sig) return;
  z.sig = sig;
  lv_obj_t *o = z.obj;
  if (lit) {
    lv_color_t c = lv_color_hex(col);
    lv_obj_set_style_bg_color(o, c, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_30, 0);
    lv_obj_set_style_border_color(o, c, 0);
    lv_obj_set_style_border_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(o, 2, 0);
    lv_obj_set_style_outline_color(o, c, 0);
    lv_obj_set_style_outline_opa(o, LV_OPA_30, 0);
    lv_obj_set_style_outline_width(o, 4, 0);
  } else {
    lv_obj_set_style_bg_color(o, C_BLUE, 0);
    lv_obj_set_style_bg_opa(o, (lv_opa_t)15, 0);
    lv_obj_set_style_border_color(o, C_BLUE, 0);
    lv_obj_set_style_border_opa(o, LV_OPA_50, 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_outline_width(o, 0, 0);
  }
}
}  // namespace

void ui_planpage_forget() {
  s_p.root = nullptr;
  s_p.zones.clear();
  s_p.tiles.clear();
}

void ui_planpage_build(lv_obj_t *parent, const Page &pg) {
  ui_planpage_forget();
  const PagePlan &pl = pg.plan;
  Geo g = geo(pl);
  const bool cv = pl.v == "cv";

  lv_obj_t *root = lv_obj_create(parent);   // Ebene fuer alles, die Kacheln kommen danach (liegen darueber)
  lv_obj_remove_style_all(root);
  lv_obj_set_pos(root, 0, 0);
  lv_obj_set_size(root, LCD_H_RES, UI_CONTENT_H);
  lv_obj_clear_flag(root, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
  lv_obj_add_flag(root, LV_OBJ_FLAG_GESTURE_BUBBLE);
  s_p.root = root;

  // Raeder (zuerst, der Aufbau deckt die innere Haelfte ab)
  const float wl = fminf(70.0f / pl.l * 1000, 160);   // Raddurchmesser ~70 cm
  std::vector<float> axles;
  if (cv) axles = {520};
  else axles = {150, pl.v == "van" ? 720.0f : 680.0f};
  for (float ax : axles)
    for (int side = 0; side < 2; side++) {
      const float out = WHEEL_OUT * 1000, th = out + 40;   // ragt "out" heraus, 40 liegen unter dem Aufbau
      lv_obj_t *w = rect(root, to_screen(g, ax - wl / 2, side ? 1000 - 40 : -out, wl, th));
      lv_obj_set_style_bg_color(w, lv_color_hex(0x05070A), 0);
      lv_obj_set_style_bg_opa(w, LV_OPA_COVER, 0);
      lv_obj_set_style_border_color(w, C_TILE_LINE, 0);
      lv_obj_set_style_border_width(w, 2, 0);
      lv_obj_set_style_radius(w, 6, 0);
    }

  // Deichsel (Wohnwagen): A-Rahmen zur Kupplung
  if (cv) {
    static lv_point_t pts[1][3];   // je Aufruf neu belegt; LVGL merkt sich nur den Zeiger (eine Plan-Seite zur Zeit)
    pts[0][0] = to_point(g, 0, 280);
    pts[0][1] = to_point(g, -DRAWBAR * 1000 * 0.92f, 500);
    pts[0][2] = to_point(g, 0, 720);
    lv_obj_t *ln = lv_line_create(root);
    lv_line_set_points(ln, pts[0], 3);
    lv_obj_set_style_line_color(ln, C_AMBER, 0);
    lv_obj_set_style_line_width(ln, 3, 0);
    lv_obj_set_style_line_rounded(ln, true, 0);
    lv_obj_clear_flag(ln, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(ln, LV_OBJ_FLAG_GESTURE_BUBBLE);
    int d = (int)fmaxf(10, g.bpx * 0.08f);
    lv_obj_t *k = lv_obj_create(root);   // Kupplungskopf
    lv_obj_remove_style_all(k);
    lv_obj_set_size(k, d, d);
    lv_obj_set_pos(k, pts[0][1].x - d / 2, pts[0][1].y - d / 2);
    lv_obj_set_style_radius(k, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(k, C_AMBER, 0);
    lv_obj_set_style_bg_opa(k, LV_OPA_COVER, 0);
    lv_obj_clear_flag(k, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_add_flag(k, LV_OBJ_FLAG_GESTURE_BUBBLE);
  }

  // Aufbau: dunkler Boden, Bernstein-Rand mit schwachem Leuchten (Outline statt Schatten – schneller)
  lv_obj_t *body = rect(root, to_screen(g, 0, 0, 1000, 1000));
  lv_obj_set_style_bg_color(body, lv_color_hex(0x12171C), 0);
  lv_obj_set_style_bg_opa(body, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(body, C_AMBER, 0);
  lv_obj_set_style_border_width(body, 2, 0);
  lv_obj_set_style_outline_color(body, C_AMBER, 0);
  lv_obj_set_style_outline_opa(body, LV_OPA_20, 0);
  lv_obj_set_style_outline_width(body, 6, 0);
  lv_obj_set_style_outline_pad(body, 1, 0);
  const int body_r = (int)(g.bpx * (cv ? 0.06f : 0.14f));
  lv_obj_set_style_radius(body, body_r, 0);
  if (!cv) {   // Frontscheibe als blaue Linie hinter der Motorhaube
    lv_area_t ws = to_screen(g, pl.v == "van" ? 60 : 50, 80, 12, 840);
    lv_obj_t *w = rect(root, ws);
    lv_obj_set_style_bg_color(w, C_BLUE, 0);
    lv_obj_set_style_bg_opa(w, LV_OPA_60, 0);
    lv_obj_set_style_radius(w, 3, 0);
  }

  // Bereiche
  for (auto &z : pl.z) {
    ZoneUi zu;
    zu.a = to_screen(g, z.x, z.y, z.w, z.h);
    lv_area_t in = zu.a;   // etwas Luft zum Nachbarn
    in.x1 += 3; in.y1 += 3; in.x2 -= 3; in.y2 -= 3;
    if (in.x2 <= in.x1 + 4 || in.y2 <= in.y1 + 4) continue;
    zu.obj = rect(root, in);
    // Bereich in einer Ecke des Aufbaus: Rundung mitgehen, sonst ragt er ueber die runde Ecke
    bool corner = (z.x == 0 || z.x + z.w >= 1000) && (z.y == 0 || z.y + z.h >= 1000);
    lv_obj_set_style_radius(zu.obj, corner ? LV_MAX(8, body_r - 3) : 8, 0);
    if (!z.n.empty()) {
      lv_obj_t *lb = lv_label_create(zu.obj);
      lv_label_set_text(lb, z.n.c_str());
      lv_obj_set_style_text_font(lb, F_SMALL, 0);
      lv_obj_set_style_text_color(lb, C_TEXT2, 0);
      lv_label_set_long_mode(lb, LV_LABEL_LONG_DOT);
      int lx = corner ? 6 + body_r * 3 / 10 : 6;   // in der runden Ecke etwas einruecken
      lv_obj_set_width(lb, LV_MAX(10, in.x2 - in.x1 - lx - 6));
      lv_obj_set_pos(lb, lx, 4);
      lv_obj_clear_flag(lb, LV_OBJ_FLAG_CLICKABLE);
    }
    paint_zone(zu, false, 0);
    s_p.zones.push_back(zu);
  }

  for (auto &t : pg.tiles) s_p.tiles.push_back({t.key, (int16_t)(t.x + t.w / 2), (int16_t)(t.y + t.h / 2)});
}

void ui_planpage_update(bool force) {
  if (!s_p.root || s_p.zones.empty()) return;
  uint32_t now = millis();
  if (!force && now - s_p.last_ms < 400) return;
  s_p.last_ms = now;
  // Zustand je Kachel einmal holen (eine Kachel kann nur in einem Bereich liegen – der erste gewinnt)
  std::vector<uint32_t> r(s_p.zones.size(), 0), gg(r), b(r), n(r);
  for (auto &t : s_p.tiles) {
    size_t zi = 0;
    for (; zi < s_p.zones.size(); zi++) {
      const lv_area_t &a = s_p.zones[zi].a;
      if (t.cx >= a.x1 && t.cx <= a.x2 && t.cy >= a.y1 && t.cy <= a.y2) break;
    }
    if (zi == s_p.zones.size()) continue;
    TileModel m;
    if (!ui_tile_model(t.key, m) || !m.lit || m.dim) continue;
    uint32_t c = m.lit_color ? m.lit_color : 0xFFC56Bu;   // Schalter ohne Farbe: warmes Licht
    r[zi] += (c >> 16) & 0xFF; gg[zi] += (c >> 8) & 0xFF; b[zi] += c & 0xFF; n[zi]++;
  }
  for (size_t i = 0; i < s_p.zones.size(); i++) {
    if (!n[i]) { paint_zone(s_p.zones[i], false, 0); continue; }
    uint32_t c = ((r[i] / n[i]) << 16) | ((gg[i] / n[i]) << 8) | (b[i] / n[i]);
    paint_zone(s_p.zones[i], true, c);
  }
}
#endif
