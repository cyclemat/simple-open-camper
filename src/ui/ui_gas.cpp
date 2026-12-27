// Gasflaschen und Tanks (Truma LevelControl, Mopeka): Detailansicht, Hilfsfunktionen fuer Kacheln und Einrichtung
#include "../app_config.h"
#include "../cerbo.h"
#include "../bms.h"
#include "ui_internal.h"
#include "../i18n/i18n.h"
#include "theme.h"
#include "../layout.h"
#include "../truma.h"
#include "../mopeka.h"
#include "../panelsat.h"
#include "../z2m.h"
#include <Arduino.h>
#include <math.h>
#include <algorithm>

lv_color_t ui_gas_color(int pct) {
  if (pct >= 40) return C_GREEN;
  if (pct >= 15) return C_AMBER;
  return C_RED;
}

std::string ui_kg_text(float kg) {
  char b[16];
  snprintf(b, sizeof(b), "%.1f\xE2\x80\xAFkg", kg);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}

std::string ui_age_text(int32_t s) {
  char b[32];
  if (s < 0) return "Zeitpunkt unbekannt";
  if (s < 60) return "gerade eben";
  if (s < 3600) snprintf(b, sizeof(b), tr("vor %ld Min."), (long)(s / 60));
  else if (s < 86400) snprintf(b, sizeof(b), tr("vor %ld Std."), (long)(s / 3600));
  else snprintf(b, sizeof(b), tr("vor %ld %s"), (long)(s / 86400), s / 86400 == 1 ? tr("Tag") : tr("Tagen"));
  return b;
}

// ---------------------------------------------------------------- gemeinsame Sicht
static GasView view_of(const TrumaInfo &t) {
  GasView g;
  g.key = t.key;
  g.mac = t.mac;
  g.name = t.name;
  g.source = "Truma LevelControl";
  g.has = t.has_reading;
  g.busy = t.busy;
  g.percent = t.percent;
  g.amount = ui_kg_text(t.kg);
  g.battery = t.battery;
  g.temperature = t.temperature;
  g.quality = t.quality;
  g.age_s = t.age_s;
  g.status = t.status;
  return g;
}

static GasView view_of(const MopekaInfo &m) {
  GasView g;
  g.key = m.key;
  g.mac = m.mac;
  g.name = m.name;
  g.source = mopeka_source_text(m.model_text);
  g.mopeka = true;
  g.water = m.medium != MOP_PROPANE;
  g.has = m.has;
  g.percent = m.percent;
  if (m.capacity > 0) {
    if (!strcmp(m.unit, "kg")) g.amount = ui_kg_text(m.amount);
    else g.amount = std::to_string((int)lroundf(m.amount)) + "\xE2\x80\xAFl";
  }
  g.battery = m.battery;
  g.temperature = m.temperature;
  g.quality = m.quality;
  g.level_mm = m.level_mm;
  g.age_s = m.age_s;
  g.status = m.status;
  return g;
}

bool ui_gas_is_key(const std::string &key) { return truma_is_key(key) || mopeka_is_key(key); }

bool ui_gas_get(const std::string &key, GasView &out) {
  // eigene Sensoren des Panels zuerst, dann Satelliten
  if (truma_is_key(key)) {
    TrumaInfo t;
    if (truma_get(key, t)) {
      out = view_of(t);
      return true;
    }
    if (!panelsat_truma_get(key, t)) return false;
    out = view_of(t);
    out.sat = panelsat_via_text(key);
    return true;
  }
  if (mopeka_is_key(key)) {
    MopekaInfo m;
    if (mopeka_get(key, m)) {
      out = view_of(m);
      return true;
    }
    if (!panelsat_mopeka_get(key, m)) return false;
    out = view_of(m);
    out.sat = panelsat_via_text(key);
    return true;
  }
  return false;
}

std::vector<GasView> ui_gas_list() {
  std::vector<GasView> out;
  for (auto &t : truma_list()) out.push_back(view_of(t));
  for (auto &m : mopeka_list()) out.push_back(view_of(m));
  auto known = [&out](const std::string &k) {
    for (auto &g : out)
      if (g.key == k) return true;
    return false;
  };
  for (auto &t : panelsat_truma_list())
    if (!known(t.key)) {
      out.push_back(view_of(t));
      out.back().sat = panelsat_via_text(t.key);
    }
  for (auto &m : panelsat_mopeka_list())
    if (!known(m.key)) {
      out.push_back(view_of(m));
      out.back().sat = panelsat_via_text(m.key);
    }
  return out;
}

std::string ui_gas_label(const Layout &lay, const GasView &g) {
  auto it = lay.names.find(g.key);
  if (it != lay.names.end() && !it->second.empty()) return it->second;
  return g.name.empty() ? (g.water ? tr("Tank") : tr("Gasflasche")) : g.name;
}

// Reihenfolge: zuerst alles ausser Zigbee (Gas, Victron, Cerbo GX, Heizung, Satelliten) – sonst fuellen viele
// Zigbee-Geraete die Seiten (MAX_PAGES) und die uebrigen kommen gar nicht mehr dran. Zigbee/Shelly/WLED danach.
std::vector<ControlView> ui_arrange_items() {
  std::vector<ControlView> all;
  for (auto &g : ui_gas_list()) {
    ControlView v;
    v.key = g.key;
    v.name = g.name;
    all.push_back(v);
  }
  for (auto &x : victron_list()) {
    ControlView v;
    v.key = x.key;
    v.name = x.name;
    all.push_back(v);
  }
  for (auto &b : bms_list()) {   // Akkus mit BMS (Bluetooth)
    ControlView v;
    v.key = b.key;
    v.name = b.name;
    all.push_back(v);
  }
  for (auto &h : ui_heat_list()) {
    ControlView v;
    v.key = h.key;
    v.name = TXT_HEAT;
    all.push_back(v);
  }
  for (auto &x : panelsat_victron_list()) {
    bool known = false;
    for (auto &a : all) known |= a.key == x.key;
    if (known) continue;
    ControlView v;
    v.key = x.key;
    v.name = x.name;
    all.push_back(v);
  }
  for (auto &p : panelsat_point_list()) {
    ControlView v;
    v.key = p.key;
    v.name = p.name;
    all.push_back(v);
  }
  for (auto &x : cerbo_list()) {   // Victron Cerbo GX (MQTT)
    ControlView v;
    v.key = x.key;
    v.name = x.name;
    all.push_back(v);
  }
  for (auto &z : z2m_all()) all.push_back(std::move(z));
  return all;
}

// ---------------------------------------------------------------- Detailansicht
struct GasDlg {
  std::string key, mac;
  bool mopeka = false;
  lv_obj_t *ov = nullptr, *hdr_bg = nullptr, *hdr_icon = nullptr, *title = nullptr, *pct = nullptr, *bar = nullptr;
  lv_obj_t *rows[6] = {nullptr};
  lv_obj_t *status = nullptr;
};
static GasDlg *s_g = nullptr;

bool ui_gas_is_open() { return s_g != nullptr; }
void ui_gas_close() {
  if (s_g && s_g->ov) lv_obj_del_async(s_g->ov);
}

static void g_delete_cb(lv_event_t *e) {
  GasDlg *d = (GasDlg *)lv_event_get_user_data(e);
  if (d == s_g) s_g = nullptr;
  delete d;
}
static void g_ov_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) ui_gas_close();
}
static void g_close_cb(lv_event_t *) { ui_gas_close(); }
static void g_measure_cb(lv_event_t *) {
  if (!s_g) return;
  GasView g;
  if (ui_gas_get(s_g->key, g) && !g.sat.empty()) {
#if WITH_SATELLITES
    ui_toast(panelsat_measure(s_g->key) ? "Messung beim Satelliten angefordert."
                                        : "Messen geht nur, wenn der Satellit per MQTT verbunden ist.");
#endif
    return;
  }
  truma_measure(s_g->mac);
  ui_toast("Messung angefordert. Der Sensor meldet sich nur alle paar Minuten – das kann etwas dauern.");
}
static void g_rename_cb(lv_event_t *) {
  if (!s_g) return;
  GasView g;
  if (!ui_gas_get(s_g->key, g)) return;
  std::string mac = g.mac;
  bool mop = g.mopeka;
  if (!g.sat.empty()) {   // Satellit: nur der Name auf dem Panel (am Satelliten in dessen Weboberflaeche)
    std::string key = s_g->key, def = g.name;
    InputOptions o;
    o.title = "Umbenennen";
#if WITH_SATELLITES
    o.hint = "Der Name gilt nur für dieses Panel. Leer lassen für den Namen vom Satelliten.";
#endif
    o.initial = ui_gas_label(layout_get(), g);
    o.max_len = 48;
    o.on_ok = [key, def](const std::string &t, bool) {
      layout_set_name(key, (t.empty() || t == def) ? "" : t);
      ui_toast("Name gespeichert.");
    };
    ui_gas_close();
    ui_input_open(o);
    return;
  }
  InputOptions o;
  o.title = g.water ? "Tank umbenennen" : "Gasflasche umbenennen";
  o.hint = g.water ? "Zum Beispiel „Frischwasser“." : "Zum Beispiel „Flasche links“ oder „Reserve“.";
  o.initial = g.name;
  o.max_len = 32;
  o.on_ok = [mac, mop](const std::string &t, bool) {
    if (t.empty()) return;
    if (mop) mopeka_rename(mac, t);
    else truma_rename(mac, t);
  };
  ui_gas_close();
  ui_input_open(o);
}
static void g_remove_cb(lv_event_t *) {
  if (!s_g) return;
  std::string mac = s_g->mac;
  bool mop = s_g->mopeka;
  ui_gas_close();
  ui_confirm("Sensor entfernen?", "Das Panel wertet diesen Sensor dann nicht mehr aus. Die Kachel bleibt leer, bis du sie im Editor entfernst.",
             "Entfernen", true, [mac, mop] {
               if (mop) mopeka_remove(mac);
               else truma_remove(mac);
             });
}

// Mopeka: eigene Flaschenmasse in drei Schritten abfragen
static void ask_custom_tank(const std::string &mac) {
  MopekaInfo m;
  if (!mopeka_get(MOPEKA_KEY_PREFIX + mac, m)) return;
  bool top = m.medium == MOP_AIR;
  InputOptions o;
  o.title = "Füllhöhe bei leer (mm)";
  o.hint = top ? "Sensor misst von oben: Abstand zur Oberfläche, wenn der Tank leer ist – also etwa die Tankhöhe."
               : "Messwert, wenn die Flasche leer ist. Bei Gasflaschen meist 38 mm.";
  o.initial = std::to_string(m.empty_mm);
  o.numeric = true;
  o.max_len = 4;
  o.on_ok = [mac, m, top](const std::string &e, bool) {
    int empty = atoi(e.c_str());
    InputOptions o2;
    o2.title = "Füllhöhe bei voll (mm)";
    o2.hint = top ? "Abstand zur Oberfläche, wenn der Tank voll ist." : tr("Messwert bei voller Flasche (bei Gas: 80 % Füllung).");
    o2.initial = std::to_string(m.full_mm);
    o2.numeric = true;
    o2.max_len = 4;
    o2.on_ok = [mac, m, empty](const std::string &f, bool) {
      int full = atoi(f.c_str());
      InputOptions o3;
      o3.title = m.medium == MOP_PROPANE ? "Gasmenge bei voll (kg)" : "Inhalt bei voll (Liter)";
      o3.hint = "0 = keine Menge anzeigen, nur Prozent.";
      char b[16];
      snprintf(b, sizeof(b), "%g", m.capacity);
      o3.initial = b;
      o3.numeric = true;
      o3.max_len = 6;
      o3.on_ok = [mac, empty, full](const std::string &c, bool) {
        std::string cs = c;
        for (auto &ch : cs)
          if (ch == ',') ch = '.';
        std::string err = mopeka_set_tank(mac, MOPEKA_TANK_CUSTOM, empty, full, atof(cs.c_str()));
        ui_toast(err.empty() ? "Gespeichert." : err.c_str());
      };
      ui_input_open(o3);
    };
    ui_input_open(o2);
  };
  ui_input_open(o);
}

static void g_tank_cb(lv_event_t *e) {
  if (!s_g) return;
  uint32_t sel = lv_dropdown_get_selected(lv_event_get_target(e));
  std::string mac = s_g->mac;
  if (sel < mopeka_tank_count()) {
    mopeka_set_tank(mac, sel, 0, 0, 0);
  } else {
    ui_gas_close();
    ask_custom_tank(mac);
  }
}

void ui_gas_update() {
  if (!s_g) return;
  GasView g;
  if (!ui_gas_get(s_g->key, g)) {
    ui_gas_close();
    return;
  }
  Layout lay = layout_names_for(g.key);   // nur dieser eine Name, keine Kopie des ganzen Layouts
  ui_label_set(s_g->title, ui_gas_label(lay, g).c_str());
  char b[64];
  lv_color_t col = g.has ? ui_gas_color(g.percent) : C_TEXT3;
  lv_obj_set_style_bg_color(s_g->hdr_bg, g.has ? col : C_FIELD, 0);
  lv_obj_set_style_text_color(s_g->hdr_icon, g.has ? C_INK : C_TEXT2, 0);
  if (g.has) {
    snprintf(b, sizeof(b), "%d\xE2\x80\xAF%%", g.percent);
    lv_label_set_text(s_g->pct, b);
    lv_bar_set_value(s_g->bar, g.percent, LV_ANIM_ON);
    lv_obj_set_style_bg_color(s_g->bar, col, LV_PART_INDICATOR);
    lv_label_set_text(s_g->rows[0], g.amount.empty() ? "–" : g.amount.c_str());
    snprintf(b, sizeof(b), "%d\xE2\x80\xAF%%", g.battery);
    lv_label_set_text(s_g->rows[1], b);
    snprintf(b, sizeof(b), "%d\xE2\x80\xAF°C", g.temperature);
    lv_label_set_text(s_g->rows[2], g.temperature == MOPEKA_NO_VALUE ? "–" : b);
    snprintf(b, sizeof(b), "%d von 3", g.quality);
    lv_label_set_text(s_g->rows[3], g.quality == MOPEKA_NO_VALUE ? "–" : b);
    lv_label_set_text(s_g->rows[4], ui_age_text(g.age_s).c_str());
    snprintf(b, sizeof(b), "%d\xE2\x80\xAFmm", g.level_mm);
    lv_label_set_text(s_g->rows[5], g.level_mm == MOPEKA_NO_VALUE ? "–" : b);
  } else {
    lv_label_set_text(s_g->pct, "–");
    lv_bar_set_value(s_g->bar, 0, LV_ANIM_OFF);
    for (auto r : s_g->rows) lv_label_set_text(r, "–");
  }
  std::string st = g.busy ? g.status : (g.status == "OK" ? (g.mopeka ? "Empfang in Ordnung" : "Letzte Messung erfolgreich") : g.status);
  lv_label_set_text(s_g->status, st.c_str());
}

static lv_obj_t *tank_dropdown(lv_obj_t *parent, const MopekaInfo &m) {
  lv_obj_t *row = lv_obj_create(parent);
  ui_plain(row);
  lv_obj_set_size(row, lv_pct(100), 56);
  lv_obj_t *t = ui_label(row, m.medium == MOP_PROPANE ? "Flasche" : "Tank", F_BODY, C_TEXT);
  lv_obj_align(t, LV_ALIGN_LEFT_MID, 4, 0);
  std::string opts;
  for (size_t i = 0; i < mopeka_tank_count(); i++) opts += std::string(tr(mopeka_tank(i).name)) + "\n";
  opts += tr("Eigene Werte …");
  lv_obj_t *dd = lv_dropdown_create(row);
  lv_dropdown_set_options(dd, opts.c_str());
  lv_dropdown_set_selected(dd, m.tank < mopeka_tank_count() ? m.tank : mopeka_tank_count());
  lv_obj_set_width(dd, 280);
  lv_obj_set_style_text_font(dd, F_BODY, 0);
  lv_obj_set_style_bg_color(dd, C_FIELD, 0);
  lv_obj_set_style_border_width(dd, 0, 0);
  lv_obj_set_style_radius(dd, 12, 0);
  lv_obj_set_style_pad_ver(dd, 12, 0);
  lv_obj_set_style_text_font(lv_dropdown_get_list(dd), F_BODY, 0);
  lv_obj_set_style_bg_color(lv_dropdown_get_list(dd), C_CARD, 0);
  lv_obj_align(dd, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_add_event_cb(dd, g_tank_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  return row;
}

void ui_gas_open(const std::string &key) {
  GasView g;
  if (!ui_gas_get(key, g)) {
    ui_toast("Dieser Sensor ist nicht mehr eingerichtet.");
    return;
  }
  if (s_g) lv_obj_del(s_g->ov);
  GasDlg *d = s_g = new GasDlg();
  d->key = key;
  d->mac = g.mac;
  d->mopeka = g.mopeka;

  d->ov = lv_obj_create(lv_layer_top());
  ui_plain(d->ov);
  lv_obj_set_size(d->ov, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->ov, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->ov, LV_OPA_60, 0);
  lv_obj_add_flag(d->ov, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->ov, g_ov_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->ov, g_delete_cb, LV_EVENT_DELETE, d);

  lv_obj_t *card = lv_obj_create(d->ov);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(card, UI_DLG_W(600), LV_SIZE_CONTENT);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 28, 0);
  lv_obj_set_style_pad_row(card, d->mopeka ? 8 : 12, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  lv_obj_t *hdr = lv_obj_create(card);
  ui_plain(hdr);
  lv_obj_set_size(hdr, lv_pct(100), 64);
  d->hdr_bg = lv_obj_create(hdr);
  ui_plain(d->hdr_bg);
  lv_obj_set_size(d->hdr_bg, 64, 64);
  lv_obj_set_style_radius(d->hdr_bg, 20, 0);
  lv_obj_set_style_bg_opa(d->hdr_bg, LV_OPA_COVER, 0);
  d->hdr_icon = ui_icon(d->hdr_bg, g.water ? ICON_BATH : ICON_GAS, F_ICON_M, C_TEXT2);
  lv_obj_center(d->hdr_icon);
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  lv_label_set_long_mode(d->title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(d->title, UI_DLG_W(600) - 56 - 64 - 20 - 130);
  // nur der Name (keine graue Unterzeile: die lief unter den grossen Wert rechts)
  lv_obj_align(d->title, LV_ALIGN_LEFT_MID, 84, 0);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, g_close_cb, nullptr, 56);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_t *pb = ui_icon_button(hdr, ICON_PENCIL, g_rename_cb, nullptr, 56);
  lv_obj_align(pb, LV_ALIGN_RIGHT_MID, -64, 0);

  d->pct = ui_label(card, "", F_BIG, C_TEXT);
  lv_obj_set_style_pad_top(d->pct, 8, 0);
  d->bar = lv_bar_create(card);
  lv_obj_set_size(d->bar, lv_pct(100), 18);
  lv_bar_set_range(d->bar, 0, 100);
  lv_obj_set_style_bg_color(d->bar, C_FIELD, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(d->bar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(d->bar, 9, LV_PART_MAIN);
  lv_obj_set_style_radius(d->bar, 9, LV_PART_INDICATOR);

  lv_obj_t *grp = lv_obj_create(card);
  ui_plain(grp);
  lv_obj_set_size(grp, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(grp, LV_FLEX_FLOW_COLUMN);
  const char *titles[6] = {g.water ? "Inhalt" : "Gasmenge", "Akku des Sensors", "Temperatur am Sensor", "Messqualität",
                           g.mopeka ? "Letzter Empfang" : "Letzte Messung", "Füllhöhe"};
  for (int i = 0; i < 6; i++) {
    d->rows[i] = ui_row(grp, titles[i], "", nullptr, nullptr, false);
    lv_obj_set_width(d->rows[i], 260);
    // Mopeka hat zwei Zeilen mehr (Fuellhoehe, Flasche) – niedrigere Zeilen, damit die Karte auf den Schirm passt
    if (g.mopeka) lv_obj_set_height(lv_obj_get_parent(d->rows[i]), 46);
    if (i == 5 && !g.mopeka) lv_obj_add_flag(lv_obj_get_parent(d->rows[i]), LV_OBJ_FLAG_HIDDEN);
  }
  if (g.mopeka) {
    MopekaInfo m;
    if (mopeka_get(key, m)) tank_dropdown(card, m);
  }
  d->status = ui_label(card, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(d->status, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(d->status, lv_pct(100));

  lv_obj_t *row = lv_obj_create(card);
  ui_plain(row);
  lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_top(row, 8, 0);
  lv_obj_set_style_pad_column(row, 12, 0);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  // Mopeka sendet von selbst laufend – "Jetzt messen" gibt es nur fuer Truma
  if (!g.mopeka) ui_button(row, ICON_REFRESH, "Jetzt messen", true, g_measure_cb, nullptr);
  lv_obj_t *rm = ui_button(row, ICON_CLOSE, "Entfernen", false, g_remove_cb, nullptr);
  for (uint32_t i = 0; i < lv_obj_get_child_cnt(rm); i++) lv_obj_set_style_text_color(lv_obj_get_child(rm, i), C_RED, 0);
  ui_gas_update();
}

// ---------------------------------------------------------------- Gasflaschen-Waage (HX711 am Kabel, Beta)
// Kachel eines HX711-Werts antippen – am Panel ("Sensoren am Kabel") oder an einem Satelliten: Inhalt, Flaschengroesse
// waehlen, "Flasche gewechselt" (neue volle Flasche -> Leergewicht aus dem Gewicht) oder Leergewicht von Hand.
// Satellit: Befehl {"dev":"sens","op":"bottle"} ueber MQTT/UDP/RS485 (nicht ueber Bluetooth), die Werte kommen mit
// seiner naechsten Meldung. Tara/Kalibrieren bleibt in der Weboberflaeche (Panel bzw. Satellit).
#include "../wsens.h"
#include "../bms.h"
#if WITH_WSENS
static const float SCALE_SIZES[] = {5, 8, 11, 33};
static const int SCALE_N = sizeof(SCALE_SIZES) / sizeof(SCALE_SIZES[0]);

struct ScaleDlg {
  std::string key;
  float custom = 0;   // Groesse ausserhalb der Liste (steht dann vor "Andere …")
  float shown_cap = -1;   // Auswahl nur neu fuellen, wenn sich die Groesse aendert (sonst klappt die Liste zu)
  lv_obj_t *ov = nullptr, *hdr_bg = nullptr, *hdr_icon = nullptr, *title = nullptr, *pct = nullptr, *bar = nullptr;
  lv_obj_t *rows[4] = {nullptr};
  lv_obj_t *dd = nullptr, *status = nullptr;
};
static ScaleDlg *s_sc = nullptr;

static int scale_slot(const std::string &key) {
  static const std::string pre = std::string(SATIO_KEY_PREFIX) + WSENS_SAT_ID + "/";
  if (key.compare(0, pre.size(), pre) != 0) return -1;
  SatPointKind k;
  uint8_t idx;
  if (!sat_point_parse(key.substr(pre.size()), k, idx) || k != SP_ANALOG) return -1;
  return sat_sens_slot_of(idx);
}

// Waage am Panel (remote = false) oder an einem Satelliten (Werte aus dessen Meldung)
static bool scale_get(const std::string &key, SensScale &o, bool *remote = nullptr) {
  if (sat_sens_scale(scale_slot(key), o)) {
    if (remote) *remote = false;
    return true;
  }
  SatPoint p;
  if (!panelsat_is_point_key(key) || !panelsat_point_get(key, p) || p.kind != SP_ANALOG || isnan(p.sc_cap) || p.sc_kind == 2)
    return false;
  o = SensScale();
  o.name = p.name.c_str();
  o.cal = p.sc_cal;
  o.cap = p.sc_cap;
  o.tare = isnan(p.sc_tare) ? 0 : p.sc_tare;
  o.ok = p.ok && o.cal && !isnan(p.sc_kg);
  o.total = o.ok ? p.sc_kg : NAN;
  if (o.ok && o.cap > 0) {
    o.net = o.total - o.tare;
    o.pct = (int)lroundf(std::min(100.0f, std::max(0.0f, o.net / o.cap * 100)));
  }
  o.age_s = p.age_s;
  o.status = p.status.c_str();
  if (remote) *remote = true;
  return true;
}

bool ui_scale_is_key(const std::string &key) {
  SensScale s;
  return scale_get(key, s);
}

static void sc_close() {
  if (s_sc && s_sc->ov) lv_obj_del_async(s_sc->ov);
}
static void sc_delete_cb(lv_event_t *e) {
  ScaleDlg *d = (ScaleDlg *)lv_event_get_user_data(e);
  if (d == s_sc) s_sc = nullptr;
  delete d;
}
static void sc_ov_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) sc_close();
}
static void sc_close_cb(lv_event_t *) { sc_close(); }

static float parse_kg(const std::string &t) {
  std::string s = t;
  for (auto &ch : s)
    if (ch == ',') ch = '.';
  return atof(s.c_str());
}
static std::string kg_plain(float kg) {   // "11" bzw. "13,5" (ohne Einheit, fuer Eingabefelder)
  char b[16];
  snprintf(b, sizeof(b), "%g", roundf(kg * 10) / 10);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}

static void sc_apply(const std::string &key, float cap, float tare, bool from_full) {
  int slot = scale_slot(key);
  SensScale s;
  if (sat_sens_scale(slot, s)) {   // Waage am Panel
    std::string err = sat_sens_bottle(slot, cap, tare, from_full).c_str();
    ui_toast(err.empty() ? (from_full ? tr("Flasche übernommen – Leergewicht gemessen.") : tr("Gespeichert.")) : tr(err));
  } else {   // Waage am Satelliten
    if (!(cap > 0 && cap <= 100)) {
      ui_toast(tr("Bitte die Füllmenge der Flasche in kg angeben"));
      return;
    }
    char f[96];
    snprintf(f, sizeof(f), "\"op\":\"bottle\",\"cap\":%.1f,\"tare\":%.1f,\"full\":%s", cap, tare,
             from_full ? "true" : "false");
    std::string err;
    if (panelsat_dev_cmd(key, f, &err)) ui_toast(tr("An den Satelliten geschickt – die neuen Werte kommen mit seiner nächsten Meldung."));
    else ui_toast(err.empty() ? tr("Der Satellit ist gerade nicht erreichbar.") : err.c_str());
  }
  ui_scale_update();
}

// Groessen fuer die Auswahl: feste Liste, eigene Groesse davor, zuletzt "Andere …"
static std::string sc_options(float cap, float &custom, int &sel) {
  std::string o;
  sel = -1;
  custom = 0;
  int n = 0;
  for (int i = 0; i < SCALE_N; i++, n++) {
    if (fabsf(cap - SCALE_SIZES[i]) < 0.05f) sel = n;
    o += kg_plain(SCALE_SIZES[i]) + "\xE2\x80\xAFkg\n";
  }
  if (cap > 0 && sel < 0) {
    custom = cap;
    sel = n++;
    o += kg_plain(cap) + "\xE2\x80\xAFkg\n";
  }
  o += tr("Andere …");
  if (sel < 0) sel = n;   // keine Groesse eingestellt
  return o;
}

static void sc_size_cb(lv_event_t *e) {
  if (!s_sc) return;
  int sel = (int)lv_dropdown_get_selected(lv_event_get_target(e));
  std::string key = s_sc->key;
  float cap = sel < SCALE_N ? SCALE_SIZES[sel] : (sel == SCALE_N && s_sc->custom > 0 ? s_sc->custom : 0);
  if (cap > 0) {
    sc_apply(key, cap, -1, false);
    return;
  }
  SensScale s;
  scale_get(key, s);
  InputOptions o;
  o.title = tr("Füllmenge der Flasche (kg)");
  o.hint = tr("Gasmenge einer vollen Flasche, z. B. 11. Steht auf der Flasche.");
  o.initial = s.cap > 0 ? kg_plain(s.cap) : "";
  o.numeric = true;
  o.max_len = 5;
  o.on_ok = [key](const std::string &t, bool) { sc_apply(key, parse_kg(t), -1, false); };
  sc_close();
  ui_input_open(o);
}

static void sc_swap_cb(lv_event_t *) {
  if (!s_sc) return;
  std::string key = s_sc->key;
  SensScale s;
  if (!scale_get(key, s)) return;
  if (s.cap <= 0) {
    ui_toast(tr("Bitte zuerst die Flaschengröße wählen."));
    return;
  }
  if (!s.cal) {
    ui_toast(tr("Waage noch nicht kalibriert – erst in der Weboberfläche „Tara“ und „Kalibrieren“"));
    return;
  }
  float cap = s.cap;
  char txt[200];
  snprintf(txt, sizeof(txt),
           tr("Steht die neue, volle %s-Flasche auf der Waage? Das Panel misst jetzt das Gewicht und merkt sich daraus "
              "das Leergewicht."),
           (kg_plain(cap) + "\xE2\x80\xAFkg").c_str());
  ui_confirm(tr("Flasche gewechselt"), txt, tr("Übernehmen"), false, [key, cap] { sc_apply(key, cap, 0, true); });
}

static void sc_tare_cb(lv_event_t *) {
  if (!s_sc) return;
  std::string key = s_sc->key;
  SensScale s;
  if (!scale_get(key, s)) return;
  if (s.cap <= 0) {
    ui_toast(tr("Bitte zuerst die Flaschengröße wählen."));
    return;
  }
  float cap = s.cap;
  InputOptions o;
  o.title = tr("Leergewicht der Flasche (kg)");
  o.hint = tr("Steht auf der Flasche (z. B. „TG 14,5 kg“ oder „Leergewicht“). Für eine nicht ganz volle Flasche.");
  o.initial = s.tare > 0 ? kg_plain(s.tare) : "";
  o.numeric = true;
  o.max_len = 5;
  o.on_ok = [key, cap](const std::string &t, bool) {
    float kg = parse_kg(t);
    if (kg <= 0) {
      ui_toast(tr("Bitte das Leergewicht in kg angeben."));
      return;
    }
    sc_apply(key, cap, kg, false);
  };
  sc_close();
  ui_input_open(o);
}

void ui_scale_update() {
  if (!s_sc) return;
  SensScale s;
  bool remote = false;
  if (!scale_get(s_sc->key, s, &remote)) {
    sc_close();
    return;
  }
  Layout lay = layout_names_for(s_sc->key);   // nur dieser eine Name, keine Kopie des ganzen Layouts
  auto nm = lay.names.find(s_sc->key);
  std::string name = nm != lay.names.end() && !nm->second.empty() ? nm->second
                     : s.name.length()                            ? std::string(s.name.c_str())
                                                                  : std::string(tr("Gasflasche"));
  ui_label_set(s_sc->title, name.c_str());
  bool has = s.pct >= 0;
  lv_color_t col = has ? ui_gas_color(s.pct) : C_TEXT3;
  lv_obj_set_style_bg_color(s_sc->hdr_bg, has ? col : C_FIELD, 0);
  lv_obj_set_style_text_color(s_sc->hdr_icon, has ? C_INK : C_TEXT2, 0);
  char b[48];
  if (has) {
    snprintf(b, sizeof(b), "%d\xE2\x80\xAF%%", s.pct);
    lv_label_set_text(s_sc->pct, b);
    lv_bar_set_value(s_sc->bar, s.pct, LV_ANIM_ON);
    lv_obj_set_style_bg_color(s_sc->bar, col, LV_PART_INDICATOR);
  } else {
    lv_label_set_text(s_sc->pct, "–");
    lv_bar_set_value(s_sc->bar, 0, LV_ANIM_OFF);
  }
  lv_label_set_text(s_sc->rows[0], !isnan(s.net) ? ui_kg_text(std::max(0.0f, s.net)).c_str() : "–");
  lv_label_set_text(s_sc->rows[1], !isnan(s.total) ? ui_kg_text(s.total).c_str() : "–");
  lv_label_set_text(s_sc->rows[2], s.cap > 0 ? ui_kg_text(s.tare).c_str() : "–");
  lv_label_set_text(s_sc->rows[3], ui_age_text(s.age_s).c_str());
  if (s.cap != s_sc->shown_cap) {
    s_sc->shown_cap = s.cap;
    int sel;
    std::string opts = sc_options(s.cap, s_sc->custom, sel);
    lv_dropdown_set_options(s_sc->dd, opts.c_str());
    lv_dropdown_set_selected(s_sc->dd, sel);
  }
  std::string st;
  if (!s.cal) st = tr("Waage noch nicht kalibriert: Weboberfläche > Einstellungen > Sensoren, „Tara“ ohne Last, dann ein bekanntes Gewicht auflegen und „Kalibrieren“.");
  else if (s.cap <= 0) st = tr("Flaschengröße wählen, dann mit voller Flasche „Flasche gewechselt“ drücken.");
  else if (!s.ok) st = s.status.c_str();
  else if (s.net < -0.5f) st = tr("Weniger als das Leergewicht – keine Flasche auf der Waage?");
  if (remote && st.empty()) st = std::string(tr("Waage am Satelliten: ")) + panelsat_via_text(s_sc->key);
  lv_label_set_text(s_sc->status, st.c_str());
}

void ui_scale_open(const std::string &key) {
  SensScale s;
  if (!scale_get(key, s)) return;
  if (s_sc) lv_obj_del(s_sc->ov);
  ScaleDlg *d = s_sc = new ScaleDlg();
  d->key = key;

  d->ov = lv_obj_create(lv_layer_top());
  ui_plain(d->ov);
  lv_obj_set_size(d->ov, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->ov, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->ov, LV_OPA_60, 0);
  lv_obj_add_flag(d->ov, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->ov, sc_ov_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->ov, sc_delete_cb, LV_EVENT_DELETE, d);

  int w = LV_HOR_RES < 640 ? LV_HOR_RES - 24 : 600;
  lv_obj_t *card = lv_obj_create(d->ov);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);   // 480 px hohe Panels: Karte scrollt statt abzuschneiden
  lv_obj_set_size(card, w, LV_SIZE_CONTENT);
  lv_obj_set_style_max_height(card, LV_VER_RES - 24, 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 24, 0);
  lv_obj_set_style_pad_row(card, 8, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  lv_obj_t *hdr = lv_obj_create(card);
  ui_plain(hdr);
  lv_obj_set_size(hdr, lv_pct(100), 64);
  d->hdr_bg = lv_obj_create(hdr);
  ui_plain(d->hdr_bg);
  lv_obj_set_size(d->hdr_bg, 64, 64);
  lv_obj_set_style_radius(d->hdr_bg, 20, 0);
  lv_obj_set_style_bg_opa(d->hdr_bg, LV_OPA_COVER, 0);
  d->hdr_icon = ui_icon(d->hdr_bg, ICON_GAS, F_ICON_M, C_TEXT2);
  lv_obj_center(d->hdr_icon);
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  lv_label_set_long_mode(d->title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(d->title, w - 48 - 64 - 20 - 72);
  lv_obj_align(d->title, LV_ALIGN_LEFT_MID, 84, 0);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, sc_close_cb, nullptr, 56);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);

  d->pct = ui_label(card, "", F_BIG, C_TEXT);
  d->bar = lv_bar_create(card);
  lv_obj_set_size(d->bar, lv_pct(100), 18);
  lv_bar_set_range(d->bar, 0, 100);
  lv_obj_set_style_bg_color(d->bar, C_FIELD, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(d->bar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(d->bar, 9, LV_PART_MAIN);
  lv_obj_set_style_radius(d->bar, 9, LV_PART_INDICATOR);

  lv_obj_t *grp = lv_obj_create(card);
  ui_plain(grp);
  lv_obj_set_size(grp, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(grp, LV_FLEX_FLOW_COLUMN);
  const char *titles[4] = {"Gasmenge", "Gewicht auf der Waage", "Leergewicht der Flasche", "Letzte Messung"};
  for (int i = 0; i < 4; i++) {
    d->rows[i] = ui_row(grp, titles[i], "", nullptr, nullptr, false);
    lv_obj_set_width(d->rows[i], 220);
    lv_obj_set_height(lv_obj_get_parent(d->rows[i]), 44);
  }

  lv_obj_t *row = lv_obj_create(card);
  ui_plain(row);
  lv_obj_set_size(row, lv_pct(100), 56);
  lv_obj_t *t = ui_label(row, "Flaschengröße", F_BODY, C_TEXT);
  lv_obj_align(t, LV_ALIGN_LEFT_MID, 4, 0);
  d->dd = lv_dropdown_create(row);
  lv_obj_set_width(d->dd, 200);
  lv_obj_set_style_text_font(d->dd, F_BODY, 0);
  lv_obj_set_style_bg_color(d->dd, C_FIELD, 0);
  lv_obj_set_style_border_width(d->dd, 0, 0);
  lv_obj_set_style_radius(d->dd, 12, 0);
  lv_obj_set_style_pad_ver(d->dd, 12, 0);
  lv_obj_set_style_text_font(lv_dropdown_get_list(d->dd), F_BODY, 0);
  lv_obj_set_style_bg_color(lv_dropdown_get_list(d->dd), C_CARD, 0);
  lv_obj_align(d->dd, LV_ALIGN_RIGHT_MID, 0, 0);

  d->status = ui_label(card, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(d->status, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(d->status, lv_pct(100));

  lv_obj_t *btns = lv_obj_create(card);
  ui_plain(btns);
  lv_obj_set_size(btns, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_top(btns, 8, 0);
  lv_obj_set_style_pad_column(btns, 12, 0);
  lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);
  ui_button(btns, ICON_REFRESH, "Flasche gewechselt", true, sc_swap_cb, nullptr);
  ui_button(btns, ICON_PENCIL, "Leergewicht …", false, sc_tare_cb, nullptr);

  ui_scale_update();
  // erst nach dem Fuellen anmelden: lv_dropdown_set_selected loest kein VALUE_CHANGED aus, sicher ist sicher
  lv_obj_add_event_cb(d->dd, sc_size_cb, LV_EVENT_VALUE_CHANGED, nullptr);
}
// ---------------------------------------------------------------- Wasserzaehler / Wassertank (Durchfluss, Beta)
// Kachel eines Durchflusszaehlers antippen (Tank, Verbrauch oder Durchfluss; am Panel oder an einem Satelliten):
// Tankinhalt, Verbrauch, "Tank voll", "Nachgefuellt …" (Kanister), "Inhalt …", "Tankgroesse …", "Verbrauch auf 0",
// "Impulse je Liter …". Satellit: {"dev":"sens","op":"water"} ueber MQTT/UDP/RS485 (nicht ueber Bluetooth).
struct WaterDlg {
  std::string key;
  bool aq = false;     // AquaMeter (Bluetooth): eigene Knoepfe (Reserve statt Verbrauch auf 0 / Impulse je Liter)
  bool tank = false;   // Aufbau mit Tank (Knoepfe Tank voll …); aendert sich -> Fenster neu aufbauen
  lv_obj_t *ov = nullptr, *title = nullptr, *pct = nullptr, *bar = nullptr, *liters = nullptr, *status = nullptr;
  lv_obj_t *rows[6] = {nullptr};
};
static WaterDlg *s_wt = nullptr;

// Steckplatz eines Punkts der Sensoren am Panel (Tank- oder Wert-Punkt), sonst -1
static int water_slot(const std::string &key) {
  static const std::string pre = std::string(SATIO_KEY_PREFIX) + WSENS_SAT_ID + "/";
  if (key.compare(0, pre.size(), pre) != 0) return -1;
  SatPointKind k;
  uint8_t idx;
  if (!sat_point_parse(key.substr(pre.size()), k, idx)) return -1;
  return k == SP_TANK ? sat_sens_tank_slot_of(idx) : k == SP_ANALOG ? sat_sens_slot_of(idx) : -1;
}

// AquaMeter-Wasserzaehler (Bluetooth, bms.cpp): Werte aus der Statuszeile des Geraets
// Kachel eines AquaMeter-Werts (satio:AquaMeter/analog<n>) -> Geraeteschluessel bms:<mac>, sonst key unveraendert
static std::string aq_key(const std::string &key) {
#if WITH_BMS
  static const std::string pre = std::string(SATIO_KEY_PREFIX) + AQ_SAT_ID + "/";
  SatPointKind k;
  uint8_t idx;
  if (key.compare(0, pre.size(), pre) == 0 && sat_point_parse(key.substr(pre.size()), k, idx) && k == SP_ANALOG) {
    std::string b = bms_aq_point_key(idx);
    if (!b.empty()) return b;
  }
#endif
  return key;
}

static bool aq_get(const std::string &key_in, SensFlow &o) {
#if WITH_BMS
  std::string key = aq_key(key_in);
  if (key.compare(0, strlen(BMS_KEY_PREFIX), BMS_KEY_PREFIX) != 0) return false;
  BmsInfo b;
  if (!bms_get(key, b) || b.model != BMS_AQUAMETER) return false;
  o = SensFlow();
  o.name = b.name.c_str();
  o.ok = b.has;
  o.rate = b.aq_flow;
  o.today = b.aq_today;
  o.yday = b.aq_yest;
  o.size = isfinite(b.tank_cap_l) ? b.tank_cap_l : 0;
  o.liters = b.tank_l;
  o.ppl = NAN;
  o.low = b.aq_low;
  o.age_s = b.age_s;
  return true;
#else
  return false;
#endif
}

static bool water_get(const std::string &key, SensFlow &o, bool *remote = nullptr) {
  if (aq_get(key, o)) {
    if (remote) *remote = false;
    return true;
  }
  if (sat_sens_flow(water_slot(key), o)) {
    if (remote) *remote = false;
    return true;
  }
  SatPoint p;
  if (!panelsat_is_point_key(key) || !panelsat_point_get(key, p) || p.sc_kind != 2 || isnan(p.sc_cap)) return false;
  o = SensFlow();
  o.name = p.name.c_str();
  o.ok = p.ok;
  o.size = p.sc_cap > 0 ? p.sc_cap : 0;
  o.liters = o.size > 0 ? p.sc_kg : NAN;
  o.ppl = isnan(p.sc_tare) ? 450 : p.sc_tare;
  o.total = p.sc_tot;
  o.today = p.sc_day;
  o.yday = p.sc_yday;
  o.rate = p.sc_rate;
  o.age_s = p.age_s;
  if (remote) *remote = true;
  return true;
}

bool ui_water_is_key(const std::string &key) {
  SensFlow f;
  return water_get(key, f);
}

static std::string l_text(float l) {   // "62,5 l"
  char b[24];
  snprintf(b, sizeof(b), "%.1f\xE2\x80\xAFl", l);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}
static std::string num_plain(float v) {   // "100" bzw. "62,5" (fuer Eingabefelder)
  char b[16];
  snprintf(b, sizeof(b), "%g", roundf(v * 10) / 10);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}

static void wt_close() {   // s_wt sofort vergessen: das Loeschen kommt spaeter, Aktualisieren darf es nicht mehr anfassen
  if (s_wt && s_wt->ov) lv_obj_del_async(s_wt->ov);
  s_wt = nullptr;
}
static void wt_delete_cb(lv_event_t *e) {
  WaterDlg *d = (WaterDlg *)lv_event_get_user_data(e);
  if (d == s_wt) s_wt = nullptr;
  delete d;
}
static void wt_ov_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) wt_close();
}
static void wt_close_cb(lv_event_t *) { wt_close(); }

static void wt_apply(const std::string &key, const char *how, float v) {
  int slot = water_slot(key);
  SensFlow f;
  if (aq_get(key, f)) {   // AquaMeter: Befehl geht mit der naechsten (sofortigen) Bluetooth-Verbindung raus
#if WITH_BMS
    bool ok = bms_water_cmd(aq_key(key).substr(strlen(BMS_KEY_PREFIX)), how, v);
    ui_toast(ok ? tr("Wird an den AquaMeter geschickt …") : tr("Das ging nicht"));
#endif
  } else if (sat_sens_flow(slot, f)) {   // Zaehler am Panel
    std::string err = sat_sens_water(slot, how, v).c_str();
    ui_toast(err.empty() ? tr("Gespeichert.") : tr(err));
  } else {   // Zaehler am Satelliten
    char cmd[80];
    snprintf(cmd, sizeof(cmd), "\"op\":\"water\",\"how\":\"%s\",\"l\":%.1f", how, v);
    std::string err;
    if (panelsat_dev_cmd(key, cmd, &err)) ui_toast(tr("An den Satelliten geschickt – die neuen Werte kommen mit seiner nächsten Meldung."));
    else ui_toast(err.empty() ? tr("Der Satellit ist gerade nicht erreichbar.") : err.c_str());
  }
  ui_water_update();
}

static void wt_fill_cb(lv_event_t *) {
  if (!s_wt) return;
  std::string key = s_wt->key;
  ui_confirm(tr("Tank voll"), tr("Ist der Tank jetzt ganz gefüllt? Der Inhalt wird auf die Tankgröße gesetzt."),
             tr("Übernehmen"), false, [key] { wt_apply(key, "fill", 0); });
}
static void wt_reset_cb(lv_event_t *) {
  if (!s_wt) return;
  std::string key = s_wt->key;
  ui_confirm(tr("Verbrauch auf 0"), tr("Den gezählten Verbrauch auf 0 setzen? Der Tankinhalt bleibt, wie er ist."),
             tr("Auf 0 setzen"), true, [key] { wt_apply(key, "reset", 0); });
}
// Zahl eingeben und senden; min/max pruefen (Meldung msg)
static void wt_input(const char *how, const char *title, const char *hint, float initial, float min, float max,
                     const char *msg) {
  if (!s_wt) return;
  std::string key = s_wt->key, h = how, m = msg;
  InputOptions o;
  o.title = tr(title);
  o.hint = tr(hint);
  o.initial = isnan(initial) ? "" : num_plain(initial);
  o.numeric = true;
  o.max_len = 7;
  o.on_ok = [key, h, m, min, max](const std::string &t, bool) {
    float v = parse_kg(t);
    if (t.empty() || !(v >= min && v <= max)) {
      ui_toast(tr(m.c_str()));
      return;
    }
    wt_apply(key, h.c_str(), v);
  };
  wt_close();
  ui_input_open(o);
}
static void wt_add_cb(lv_event_t *) {
  wt_input("add", "Nachgefüllt (l)", "Wie viele Liter sind dazugekommen, z. B. 10 für einen Kanister?", NAN, 0.1f, 10000,
           "Bitte die nachgefüllte Menge in l angeben");
}
static void wt_set_cb(lv_event_t *) {
  SensFlow f;
  if (!s_wt || !water_get(s_wt->key, f)) return;
  wt_input("setl", "Inhalt des Tanks (l)", "Wie viele Liter sind jetzt im Tank?", f.liters, 0, 10000,
           "Bitte den Inhalt in l angeben");
}
static void wt_size_cb(lv_event_t *) {
  SensFlow f;
  if (!s_wt || !water_get(s_wt->key, f)) return;
  if (s_wt->aq) {
    wt_input("size", "Tankgröße (l)", "Fassungsvermögen des Wassertanks.", f.size > 0 ? f.size : NAN, 1, 10000,
             "Tankgröße 1 bis 10000 l");
    return;
  }
  wt_input("size", "Tankgröße (l)", "Fassungsvermögen des Wassertanks. 0 = kein Tank, nur Verbrauch zählen.",
           f.size > 0 ? f.size : NAN, 0, 10000, "Tankgröße 0 bis 10000 l (0 = nur zählen)");
}
static void wt_low_cb(lv_event_t *) {
  SensFlow f;
  if (!s_wt || !water_get(s_wt->key, f)) return;
  wt_input("low", "Reserve (l)", "Unter dieser Menge meldet der AquaMeter „Reserve“ (Kachel rot). 0 = aus.",
           f.low, 0, 10000, "Bitte die Reserve in l angeben");
}
static void wt_ppl_cb(lv_event_t *) {
  SensFlow f;
  if (!s_wt || !water_get(s_wt->key, f)) return;
  wt_input("ppl", "Impulse je Liter",
           "YF-S201: etwa 450. Abgleichen: Verbrauch merken, genau 10 l in einen Messbecher zapfen, dann "
           "neu = alt × gezählte Liter ÷ 10.",
           f.ppl, 1, 100000, "Impulse je Liter: 1 bis 100000");
}

static lv_obj_t *wt_build(WaterDlg *d, bool tank);   // Aufbau weiter unten

void ui_water_update() {
  if (!s_wt) return;
  SensFlow f;
  bool remote = false;
  if (!water_get(s_wt->key, f, &remote)) {
    wt_close();
    return;
  }
  if (!s_wt->aq && (f.size > 0) != s_wt->tank) {   // Tank ein-/ausgeschaltet: Knoepfe passen nicht mehr -> neu aufbauen
    std::string key = s_wt->key;
    lv_obj_del(s_wt->ov);
    ui_water_open(key);
    return;
  }
  Layout lay = layout_names_for(s_wt->key);   // nur dieser eine Name, keine Kopie des ganzen Layouts
  auto nm = lay.names.find(s_wt->key);
  std::string name = nm != lay.names.end() && !nm->second.empty() ? nm->second
                     : f.name.length()                            ? std::string(f.name.c_str())
                     : std::string(tr(s_wt->aq ? "AquaMeter" : s_wt->tank ? "Wassertank" : "Wasserzähler"));
  ui_label_set(s_wt->title, name.c_str());
  char b[64];
  if (s_wt->tank) {
    bool has = !isnan(f.liters);
    int pct = has ? (int)lroundf(std::min(100.0f, std::max(0.0f, f.liters / f.size * 100))) : -1;
    if (has) {
      snprintf(b, sizeof(b), "%d\xE2\x80\xAF%%", pct);
      lv_label_set_text(s_wt->pct, b);
      lv_bar_set_value(s_wt->bar, pct, LV_ANIM_ON);
      lv_obj_set_style_bg_color(s_wt->bar, pct < 15 ? C_RED : C_BLUE, LV_PART_INDICATOR);
      std::string t = l_text(f.liters) + " " + tr("von") + " " + l_text(f.size);
      lv_label_set_text(s_wt->liters, t.c_str());
    } else {
      lv_label_set_text(s_wt->pct, "–");
      lv_bar_set_value(s_wt->bar, 0, LV_ANIM_OFF);
      lv_label_set_text(s_wt->liters, "");
    }
  } else {
    lv_label_set_text(s_wt->pct, !isnan(f.total) ? l_text(f.total).c_str() : "–");
  }
  auto l_or = [](float v) { return isfinite(v) ? l_text(v) : std::string("–"); };
  lv_label_set_text(s_wt->rows[0], l_or(f.today).c_str());
  lv_label_set_text(s_wt->rows[1], l_or(f.yday).c_str());
  if (!s_wt->aq) lv_label_set_text(s_wt->rows[5], l_or(f.total).c_str());
  if (!isnan(f.rate)) {
    snprintf(b, sizeof(b), "%.1f\xE2\x80\xAFl/min", f.rate);
    for (char *q = b; *q; q++)
      if (*q == '.') *q = ',';
  } else {
    snprintf(b, sizeof(b), "–");
  }
  lv_label_set_text(s_wt->rows[2], b);
  if (s_wt->aq) lv_label_set_text(s_wt->rows[3], isfinite(f.low) && f.low > 0 ? l_text(f.low).c_str() : tr("aus"));
  else lv_label_set_text(s_wt->rows[3], num_plain(f.ppl).c_str());
  lv_label_set_text(s_wt->rows[4], s_wt->tank ? l_text(f.size).c_str() : tr("kein Tank"));
  std::string st = s_wt->aq     ? tr("AquaMeter per Bluetooth: Befehle gehen bei der nächsten Verbindung raus (wenige Sekunden). Kalibrieren in der AquaMeter-App.")
                   : s_wt->tank ? tr("Der Durchflusszähler zieht den Verbrauch ab. Nach dem Befüllen „Tank voll“, beim Nachfüllen mit dem Kanister „Nachgefüllt …“.")
                                : tr("Mit „Tankgröße …“ zählt der Zähler auch den Inhalt des Wassertanks herunter.");
  if (remote) st += std::string("\n") + tr("Zähler am Satelliten: ") + panelsat_via_text(s_wt->key);
  lv_label_set_text(s_wt->status, st.c_str());
}

static lv_obj_t *wt_build(WaterDlg *d, bool tank) {
  d->tank = tank;
  d->ov = lv_obj_create(lv_layer_top());
  ui_plain(d->ov);
  lv_obj_set_size(d->ov, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->ov, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->ov, LV_OPA_60, 0);
  lv_obj_add_flag(d->ov, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->ov, wt_ov_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->ov, wt_delete_cb, LV_EVENT_DELETE, d);

  int wd = LV_HOR_RES < 640 ? LV_HOR_RES - 24 : 600;
  lv_obj_t *card = lv_obj_create(d->ov);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);   // 480 px hohe Panels: Karte scrollt statt abzuschneiden
  lv_obj_set_size(card, wd, LV_SIZE_CONTENT);
  lv_obj_set_style_max_height(card, LV_VER_RES - 24, 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 24, 0);
  lv_obj_set_style_pad_row(card, 8, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  lv_obj_t *hdr = lv_obj_create(card);
  ui_plain(hdr);
  lv_obj_set_size(hdr, lv_pct(100), 64);
  lv_obj_t *ib = lv_obj_create(hdr);
  ui_plain(ib);
  lv_obj_set_size(ib, 64, 64);
  lv_obj_set_style_radius(ib, 20, 0);
  lv_obj_set_style_bg_opa(ib, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(ib, C_BLUE, 0);
  // Symbol wie an der Kachel (Issue #30); beim AquaMeter das der Hauptkachel bms:<mac>
  std::string icon_id = ui_tile_icon_id(aq_key(d->key));
  lv_obj_t *ic = ui_icon(ib, icon_id.empty() ? ICON_BATH : icon_any(icon_id.c_str()), F_ICON_M, C_INK);
  lv_obj_center(ic);
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  lv_label_set_long_mode(d->title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(d->title, wd - 48 - 64 - 20 - 72);
  lv_obj_align(d->title, LV_ALIGN_LEFT_MID, 84, 0);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, wt_close_cb, nullptr, 56);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);

  d->pct = ui_label(card, "", F_BIG, C_TEXT);
  if (tank) {
    d->liters = ui_label(card, "", F_BODY, C_TEXT2);
    d->bar = lv_bar_create(card);
    lv_obj_set_size(d->bar, lv_pct(100), 18);
    lv_bar_set_range(d->bar, 0, 100);
    lv_obj_set_style_bg_color(d->bar, C_FIELD, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(d->bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(d->bar, 9, LV_PART_MAIN);
    lv_obj_set_style_radius(d->bar, 9, LV_PART_INDICATOR);
  }

  lv_obj_t *grp = lv_obj_create(card);
  ui_plain(grp);
  lv_obj_set_size(grp, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(grp, LV_FLEX_FLOW_COLUMN);
  // Zeilen: 0 heute, 1 gestern, 2 Durchfluss, 3 Impulse je Liter / Reserve, 4 Tankgroesse, 5 gesamt (nicht AquaMeter)
  const char *titles[6] = {"Verbrauch heute", "Verbrauch gestern", "Durchfluss", "Impulse je Liter", "Tankgröße", "Verbrauch gesamt"};
  if (d->aq) titles[3] = "Reserve";
  static const int ORDER[6] = {0, 1, 5, 2, 3, 4};   // Reihenfolge im Fenster
  for (int k = 0; k < 6; k++) {
    int i = ORDER[k];
    if (i == 5 && d->aq) continue;
    d->rows[i] = ui_row(grp, titles[i], "", nullptr, nullptr, false);
    lv_obj_set_width(d->rows[i], 220);
    lv_obj_set_height(lv_obj_get_parent(d->rows[i]), 44);
  }

  d->status = ui_label(card, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(d->status, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(d->status, lv_pct(100));

  lv_obj_t *btns = lv_obj_create(card);
  ui_plain(btns);
  lv_obj_set_size(btns, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_top(btns, 8, 0);
  lv_obj_set_style_pad_column(btns, 12, 0);
  lv_obj_set_style_pad_row(btns, 12, 0);
  lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW_WRAP);
  if (tank) {
    ui_button(btns, ICON_REFRESH, "Tank voll", true, wt_fill_cb, nullptr);
    ui_button(btns, ICON_PENCIL, "Nachgefüllt …", false, wt_add_cb, nullptr);
    ui_button(btns, ICON_PENCIL, "Inhalt …", false, wt_set_cb, nullptr);
  }
  ui_button(btns, ICON_PENCIL, "Tankgröße …", !tank, wt_size_cb, nullptr);
  if (d->aq) {
    ui_button(btns, ICON_PENCIL, "Reserve …", false, wt_low_cb, nullptr);
  } else {
    ui_button(btns, ICON_REFRESH, "Verbrauch auf 0", false, wt_reset_cb, nullptr);
    ui_button(btns, ICON_PENCIL, "Impulse je Liter …", false, wt_ppl_cb, nullptr);
  }
  return card;
}

void ui_water_open(const std::string &key) {
  SensFlow f;
  if (!water_get(key, f)) return;
  if (s_wt) lv_obj_del(s_wt->ov);
  WaterDlg *d = s_wt = new WaterDlg();
  d->key = key;
  SensFlow tmp;
  d->aq = aq_get(key, tmp);
  wt_build(d, d->aq || f.size > 0);
  ui_water_update();
}
#else
bool ui_scale_is_key(const std::string &) { return false; }
void ui_scale_open(const std::string &) {}
void ui_scale_update() {}
bool ui_water_is_key(const std::string &) { return false; }
void ui_water_open(const std::string &) {}
void ui_water_update() {}
#endif
