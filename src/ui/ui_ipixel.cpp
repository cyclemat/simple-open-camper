// Fenster zur iPixel-LED-Anzeige (Kachel "satio:iPixel/switch<n>" antippen; Beta, an keiner Anzeige getestet):
// Lauftext eintippen (Farbe, Bewegung, Tempo) und senden, Animation/Bild von der SD-Karte (Ordner panel/ipixel) senden,
// Helligkeit, an/aus, Uhr. Anzeigen einer Gruppe (z. B. Augen links + rechts) bekommen alles gemeinsam und starten
// gleichzeitig – dafuer sorgt ipixel.cpp.
#include "../app_config.h"
#include "../ipixel.h"
#include "ui_internal.h"
#include "theme.h"
#include "../i18n/i18n.h"
#include "../sdcard.h"
#include <Arduino.h>

#if WITH_IPIXEL && !UI_ROUND   // runde Panels: Kachel schaltet nur an/aus
namespace {

struct Col {
  uint32_t rgb;
  uint8_t mode;   // Farbmodus der Anzeige (0 einfarbig, 2 bunt – unbestaetigt)
};
const Col COLS[] = {{0xF3A43B, 0}, {0xFFFFFF, 0}, {0xFF3020, 0}, {0x30FF60, 0}, {0x3070FF, 0},
                    {0xFFE000, 0}, {0x00E0FF, 0}, {0xFF30C0, 0}, {0xFFFFFF, 2}};
const int N_COLS = sizeof(COLS) / sizeof(COLS[0]);
struct Eff {
  uint8_t v;
  const char *name;
};
const Eff EFFS[] = {{1, "Läuft nach links"}, {2, "Läuft nach rechts"}, {0, "Steht"}, {5, "Blinkt"},
                    {6, "Atmet"},            {7, "Schneeflocken"},     {8, "Laser"}};
const int N_EFFS = sizeof(EFFS) / sizeof(EFFS[0]);

// zuletzt gewaehlt (bleibt beim naechsten Oeffnen)
std::string s_text = "Hallo!";
int s_col = 0, s_eff = 0, s_speed = 60;

struct IpxDlg {
  std::string mac;
  lv_obj_t *ov = nullptr, *title = nullptr, *sub = nullptr, *status = nullptr, *text_val = nullptr, *speed_sl = nullptr,
           *bri_sl = nullptr, *pwr = nullptr;
  std::vector<lv_obj_t *> chips, effs;
  std::vector<std::string> files;
  lv_timer_t *tm = nullptr;
  uint32_t seen = 0;
};
IpxDlg *s_d = nullptr;

void dlg_close() {
  if (s_d && s_d->ov) lv_obj_del_async(s_d->ov);
  s_d = nullptr;
}
void delete_cb(lv_event_t *e) {
  IpxDlg *d = (IpxDlg *)lv_event_get_user_data(e);
  if (d->tm) lv_timer_del(d->tm);
  if (d == s_d) s_d = nullptr;
  delete d;
}
void ov_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) dlg_close();
}
void close_cb(lv_event_t *) { dlg_close(); }

void toast_err(const std::string &err, const char *ok) { ui_toast(err.empty() ? tr(ok) : err.c_str()); }

void mark_chips() {
  if (!s_d) return;
  for (int i = 0; i < (int)s_d->chips.size(); i++) {
    lv_obj_set_style_border_width(s_d->chips[i], i == s_col ? 4 : 1, 0);
    lv_obj_set_style_border_color(s_d->chips[i], i == s_col ? C_TEXT : C_LINE, 0);
  }
  for (int i = 0; i < (int)s_d->effs.size(); i++) {
    bool on = i == s_eff;
    lv_obj_set_style_bg_color(s_d->effs[i], on ? C_BLUE : C_FIELD, 0);
  }
}
void chip_cb(lv_event_t *e) {
  s_col = (int)(intptr_t)lv_event_get_user_data(e);
  mark_chips();
}
void eff_cb(lv_event_t *e) {
  s_eff = (int)(intptr_t)lv_event_get_user_data(e);
  mark_chips();
}
void speed_cb(lv_event_t *e) { s_speed = lv_slider_get_value(lv_event_get_target(e)); }

void text_cb(lv_event_t *) {
  InputOptions o;
  o.title = tr("Lauftext");
  o.hint = tr("Was soll auf der LED-Anzeige stehen?");
  o.initial = s_text;
  o.max_len = 200;
  o.on_ok = [](const std::string &t, bool) {
    s_text = t;
    if (s_d && s_d->text_val) (lv_label_set_text)(s_d->text_val, s_text.c_str());
  };
  ui_input_open(o);
}
void send_text_cb(lv_event_t *) {
  if (!s_d) return;
  if (s_text.empty()) {
    ui_toast(tr("Bitte erst einen Text eingeben."));
    return;
  }
  IpxText t;
  t.text = s_text;
  t.color = COLS[s_col].rgb;
  t.rainbow = COLS[s_col].mode;
  t.effect = EFFS[s_eff].v;
  t.speed = (uint8_t)s_speed;
  toast_err(ipixel_send_text(s_d->mac, t, true), "Wird gesendet …");
}
void file_cb(lv_event_t *e) {
  if (!s_d) return;
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (i < 0 || i >= (int)s_d->files.size()) return;
  toast_err(ipixel_send_file(s_d->mac, s_d->files[i], true), "Wird gesendet …");
}
void bri_cb(lv_event_t *e) {
  if (!s_d) return;
  toast_err(ipixel_brightness(s_d->mac, lv_slider_get_value(lv_event_get_target(e)), true), "Helligkeit wird gesendet …");
}
void pwr_cb(lv_event_t *) {
  if (!s_d) return;
  IpxDev d;
  if (!ipixel_get(s_d->mac, d)) return;
  std::string err = ipixel_power(s_d->mac, !d.on, true);
  if (!err.empty()) ui_toast(err.c_str());
}
void clock_cb(lv_event_t *) {
  if (!s_d) return;
  toast_err(ipixel_clock(s_d->mac, 1, true), "Uhr wird gesendet …");
}

lv_obj_t *section(lv_obj_t *card, const char *title) {
  lv_obj_t *l = ui_label(card, title, F_SMALL, C_TEXT2);
  lv_obj_set_style_pad_top(l, 10, 0);
  return l;
}
lv_obj_t *wrap_row(lv_obj_t *card, int gap = 10) {
  lv_obj_t *r = lv_obj_create(card);
  ui_plain(r);
  lv_obj_set_size(r, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_column(r, gap, 0);
  lv_obj_set_style_pad_row(r, gap, 0);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
  return r;
}

void refresh(lv_timer_t *) {
  if (!s_d) return;
  if (s_d->seen == ipixel_version()) return;
  s_d->seen = ipixel_version();
  IpxDev d;
  if (!ipixel_get(s_d->mac, d)) {
    dlg_close();
    return;
  }
  (lv_label_set_text)(s_d->title, d.name.c_str());
  std::string sub;
  if (d.w) sub = std::to_string(d.w) + " × " + std::to_string(d.h) + " Pixel";
  if (d.grp) {
    std::string names;
    for (auto &x : ipixel_list())
      if (x.grp == d.grp) names += (names.empty() ? "" : " + ") + x.name;
    char b[48];
    snprintf(b, sizeof(b), tr("Gruppe %u"), (unsigned)d.grp);
    sub += (sub.empty() ? "" : " · ") + std::string(b) + ": " + names + " – " + tr("startet gleichzeitig");
  }
  (lv_label_set_text)(s_d->sub, sub.c_str());
  int pct = 0;
  std::string what, st;
  if (ipixel_busy(&pct, &what)) {
    char b[24];
    snprintf(b, sizeof(b), " … %d\xE2\x80\xAF%%", pct);
    st = std::string(tr("Sende")) + " " + what + b;
  } else {
    st = d.status.empty() ? ipixel_last_result() : d.status + (d.last.empty() ? "" : " – " + d.last);
    if (st.empty()) st = tr("Die Anzeige wird nur zum Senden kurz verbunden. iPixel-App am Handy vorher schließen.");
  }
  (lv_label_set_text)(s_d->status, st.c_str());
  lv_label_set_text(lv_obj_get_child(s_d->pwr, 1), d.on ? "Ausschalten" : "Einschalten");
  if (!lv_slider_is_dragged(s_d->bri_sl)) lv_slider_set_value(s_d->bri_sl, d.bri, LV_ANIM_OFF);
}

void build(IpxDlg *d) {
  d->ov = lv_obj_create(lv_layer_top());
  ui_plain(d->ov);
  lv_obj_set_size(d->ov, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->ov, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->ov, LV_OPA_60, 0);
  lv_obj_add_flag(d->ov, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->ov, ov_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->ov, delete_cb, LV_EVENT_DELETE, d);

  int wd = LV_HOR_RES < 800 ? LV_HOR_RES - 24 : 760;
  lv_obj_t *card = lv_obj_create(d->ov);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);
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
  lv_obj_set_style_bg_color(ib, C_AMBER, 0);
  lv_obj_center(ui_icon(ib, ICON_BROADCAST, F_ICON_M, C_INK));
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  lv_label_set_long_mode(d->title, LV_LABEL_LONG_DOT);
  lv_obj_set_width(d->title, wd - 48 - 64 - 20 - 72);
  lv_obj_align(d->title, LV_ALIGN_LEFT_MID, 84, 0);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, close_cb, nullptr, 56);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);
  d->sub = ui_label(card, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(d->sub, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(d->sub, lv_pct(100));

  // ---- Lauftext
  section(card, "Lauftext");
  d->text_val = ui_row(card, "Text", "", text_cb, nullptr, true);
  lv_obj_set_width(d->text_val, wd - 48 - 140);
  lv_label_set_long_mode(d->text_val, LV_LABEL_LONG_DOT);
  (lv_label_set_text)(d->text_val, s_text.c_str());
  lv_obj_t *chips = wrap_row(card, 12);
  for (int i = 0; i < N_COLS; i++) {
    lv_obj_t *c = lv_obj_create(chips);
    ui_plain(c);
    lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(c, 48, 48);
    lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    if (COLS[i].mode) {   // bunt: Verlauf
      lv_obj_set_style_bg_color(c, lv_color_hex(0xFF3020), 0);
      lv_obj_set_style_bg_grad_color(c, lv_color_hex(0x3070FF), 0);
      lv_obj_set_style_bg_grad_dir(c, LV_GRAD_DIR_HOR, 0);
    } else {
      lv_obj_set_style_bg_color(c, lv_color_hex(COLS[i].rgb), 0);
    }
    lv_obj_add_event_cb(c, chip_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    d->chips.push_back(c);
  }
  lv_obj_t *effs = wrap_row(card, 10);
  for (int i = 0; i < N_EFFS; i++) {
    lv_obj_t *b = ui_button(effs, nullptr, EFFS[i].name, false, eff_cb, (void *)(intptr_t)i);
    lv_obj_set_height(b, 48);
    lv_obj_set_style_radius(b, 24, 0);
    d->effs.push_back(b);
  }
  lv_obj_t *sp = wrap_row(card, 16);
  lv_obj_set_flex_align(sp, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  ui_label(sp, "Tempo", F_BODY, C_TEXT);
  d->speed_sl = lv_slider_create(sp);
  ui_style_slider(d->speed_sl, C_AMBER);
  lv_slider_set_range(d->speed_sl, 1, 100);
  lv_slider_set_value(d->speed_sl, s_speed, LV_ANIM_OFF);
  lv_obj_set_flex_grow(d->speed_sl, 1);
  lv_obj_add_event_cb(d->speed_sl, speed_cb, LV_EVENT_VALUE_CHANGED, nullptr);
  lv_obj_t *sb = wrap_row(card);
  ui_button(sb, ICON_BROADCAST, "Text senden", true, send_text_cb, nullptr);

  // ---- Animationen und Bilder von der SD-Karte
  section(card, "Animationen und Bilder (SD-Karte)");
  d->files = ipixel_files();
  if (d->files.empty()) {
    lv_obj_t *h = ui_label(card,
                           sd_ok() ? "Noch keine Dateien. GIF-, PNG- oder JPG-Dateien in der Panelgröße in den Ordner "
                                     "„panel/ipixel“ der SD-Karte legen (oder in der Weboberfläche hochladen). Für "
                                     "Paare: „augen_links.gif“ und „augen_rechts.gif“."
                                   : "Keine SD-Karte eingesteckt.",
                           F_SMALL, C_TEXT3);
    lv_label_set_long_mode(h, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(h, lv_pct(100));
  } else {
    lv_obj_t *fl = wrap_row(card, 10);
    for (size_t i = 0; i < d->files.size(); i++) {
      lv_obj_t *b = ui_button(fl, nullptr, nullptr, false, file_cb, (void *)(intptr_t)i);
      lv_obj_set_height(b, 48);
      lv_obj_t *l = ui_label(b, "", F_BODY, C_TEXT);
      (lv_label_set_text)(l, d->files[i].c_str());
    }
  }

  // ---- Anzeige
  section(card, "Anzeige");
  lv_obj_t *br = wrap_row(card, 16);
  lv_obj_set_flex_align(br, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  ui_icon(br, ICON_SUN, F_ICON_S, C_TEXT2);
  d->bri_sl = lv_slider_create(br);
  ui_style_slider(d->bri_sl, C_AMBER);
  lv_slider_set_range(d->bri_sl, 1, 100);
  lv_obj_set_flex_grow(d->bri_sl, 1);
  lv_obj_add_event_cb(d->bri_sl, bri_cb, LV_EVENT_RELEASED, nullptr);
  lv_obj_t *btns = wrap_row(card, 12);
  d->pwr = ui_button(btns, ICON_POWER, "Ausschalten", false, pwr_cb, nullptr);
  ui_button(btns, ICON_CLOCK, "Uhr zeigen", false, clock_cb, nullptr);

  d->status = ui_label(card, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(d->status, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(d->status, lv_pct(100));
  lv_obj_set_style_pad_top(d->status, 8, 0);

  mark_chips();
  d->tm = lv_timer_create(refresh, 400, nullptr);
}

}   // namespace

bool ui_ipixel_is_key(const std::string &key) { return ipixel_is_key(key); }

void ui_ipixel_open(const std::string &key) {
  std::string mac = ipixel_target_of_key(key);
  if (mac.empty()) return;
  if (s_d) lv_obj_del(s_d->ov);
  IpxDlg *d = s_d = new IpxDlg();
  d->mac = mac;
  build(d);
  refresh(nullptr);
}
#else
bool ui_ipixel_is_key(const std::string &) { return false; }
void ui_ipixel_open(const std::string &) {}
#endif
