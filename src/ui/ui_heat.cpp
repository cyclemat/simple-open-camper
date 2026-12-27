// Truma-Heizung (CP Plus per LIN, iNet X per Bluetooth): Kachel-Texte und Bedienung
#include "../app_config.h"
#include "ui_internal.h"
#if !SOC_VICTRON_EDITION   // Victron-Edition: keine Heizung – leere Fassungen am Ende
#include "../i18n/i18n.h"
#include "theme.h"
#include "../layout.h"
#include "../truma_cpplus.h"
#include "../truma_inetx.h"
#include "../truma_inetbox.h"
#include "../alde.h"
#include "../heat_ext.h"   // weitere Heizungsquellen (Hobby-Box, Webasto, Autoterm …)
#include "../settings.h"
#include "../panelsat.h"   // Heizungen an Satelliten ("trumaheat:sat/…")
#include "../truma_errtext.h"   // Klartext zur Fehlernummer von der SD-Karte
#include "../heat_decoke.h"     // Entkoken (Combi D)
#include <Arduino.h>
#include <Preferences.h>
#include <mutex>
#include <string.h>

// iNet X zaehlt nur, wenn es eingebaut und in den Einstellungen eingeschaltet ist
static bool inetx_on() { return inetx_enabled() && ble_proto_on(BLE_P_INETX); }
static bool inetbox_on() { return inetbox_enabled() && ble_proto_on(BLE_P_INETBOX); }

bool ui_heat_get(const std::string &key, TrumaHeatInfo &out) {
  if (key == TRUMA_HEAT_KEY_CPPLUS && cpplus_enabled()) return cpplus_get(out);
  if (key == TRUMA_HEAT_KEY_INETX && inetx_on()) return inetx_get(out);
  if (key == TRUMA_HEAT_KEY_INETBOX && inetbox_on()) return inetbox_get(out);
  if (key == TRUMA_HEAT_KEY_ALDE && alde_enabled()) return alde_get(out);
  if (const HeatExt *e = heat_ext_find(key)) return e->get && e->get(out);
  return panelsat_heat_get(key, out);
}

std::vector<TrumaHeatInfo> ui_heat_list() {
  std::vector<TrumaHeatInfo> out;
  TrumaHeatInfo h;
  if (cpplus_enabled() && cpplus_get(h)) out.push_back(h);
  if (inetx_on() && inetx_get(h)) out.push_back(h);
  if (inetbox_on() && inetbox_get(h)) out.push_back(h);
  if (alde_enabled() && alde_get(h)) out.push_back(h);
  for (auto &x : heat_ext_list()) out.push_back(x);
  for (auto &x : panelsat_heat_list()) out.push_back(x);   // Heizungen an Satelliten
  return out;
}

uint32_t ui_heat_version() {
  return (((cpplus_version() * 31 + inetx_version()) * 31 + alde_version()) * 31 + inetbox_version()) * 31 +
         panelsat_dev_version() * 7 + heat_ext_version();
}

std::string ui_temp_text(float c) {
  if (isnan(c)) return "–";
  char b[16];
  snprintf(b, sizeof(b), "%.1f\xE2\x80\xAF°C", c);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}

const char *ui_water_text(TrumaWater w) {
  switch (w) {
    case TW_ECO: return tr("Eco");
    case TW_HOT: return tr("Heiß");
    case TW_BOOST: return tr("Boost");
    default: return tr("aus");
  }
}

std::string ui_heat_label(const Layout &lay, const TrumaHeatInfo &h) {
  auto it = lay.names.find(h.key);
  if (it != lay.names.end() && !it->second.empty()) return it->second;
  const char *base = h.aircon ? tr("Klima") : tr("Heizung");
  if (!h.sat.empty()) return std::string(base) + " · " + h.sat;   // an einem Satelliten
  return base;
}

// Sollwert als Text: Temperatur bzw. Stufe (Heizungen mit Drehknopf, z. B. Trumatic C)
std::string ui_heat_target_text(const TrumaHeatInfo &h, float t) {
  if (!h.steps) return ui_temp_text(t);
  if (isnan(t)) return "–";
  char b[32];
  snprintf(b, sizeof(b), tr("Stufe %d"), (int)lroundf(t));
  return b;
}

// Zeile unter dem Namen auf der Kachel
std::string ui_heat_sub(const TrumaHeatInfo &h, bool small) {
  if (!h.connected && !h.has) return h.status;
  std::string s = !h.heat_on ? std::string(h.aircon ? tr("Klima aus") : tr("Heizung aus"))
                 : truma_heat_venting(h) ? ui_vent_text(h.vent_level)
                                         : tr("Ziel ") + ui_heat_target_text(h, h.room_target);
  if (h.aircon && h.heat_on && h.heat_mode < h.mode_count && h.mode_names[h.heat_mode])
    s = std::string(h.mode_names[h.heat_mode]) + " · " + s;
  if (!small && h.has_water)
    s += std::string(tr("  ·  Boiler ")) + (!h.water_hot && h.water == TW_ECO ? tr("an") : ui_water_text(h.water));
  if (!small && h.fan_count && h.fan < h.fan_count && h.fan_names[h.fan]) s += std::string(tr("  ·  Lüfter ")) + h.fan_names[h.fan];
  if (h.error) s = h.status;
  return s;
}

// Steuerbefehle an das passende Bedienteil
static void sat_fail(bool ok, const std::string &err) {
  if (!ok) ui_toast(err.empty() ? tr("Der Satellit ist gerade nicht erreichbar.") : err.c_str());
}
static void heat_set(const std::string &key, bool on, float t, uint8_t mode) {
  std::string err;
  if (panelsat_is_heat_key(key)) sat_fail(panelsat_heat_set(key, on, t, mode, &err), err);
  else if (heat_ext_heat(key, on, t, mode)) return;
  else if (key == TRUMA_HEAT_KEY_CPPLUS) cpplus_set_heat(on, t, mode);
  else if (key == TRUMA_HEAT_KEY_ALDE) alde_set_heat(on, t);
  else if (key == TRUMA_HEAT_KEY_INETBOX) inetbox_set_heat(on, t, mode);
  else inetx_set_heat(on, t, mode);
}
static void vent_set(const std::string &key, uint8_t level) {
  std::string err;
  if (panelsat_is_heat_key(key)) sat_fail(panelsat_heat_vent(key, level, &err), err);
  else if (heat_ext_find(key)) heat_ext_vent(key, level);
  else if (key == TRUMA_HEAT_KEY_CPPLUS) cpplus_set_vent(level);
}
static void water_set(const std::string &key, TrumaWater w) {
  std::string err;
  if (panelsat_is_heat_key(key)) sat_fail(panelsat_heat_water(key, w, &err), err);
  else if (heat_ext_find(key)) heat_ext_water(key, w);
  else if (key == TRUMA_HEAT_KEY_CPPLUS) cpplus_set_water(w);
  else if (key == TRUMA_HEAT_KEY_ALDE) alde_set_water(w);
  else if (key == TRUMA_HEAT_KEY_INETBOX) inetbox_set_water(w);
  else inetx_set_water(w);
}
static void fan_set(const std::string &key, uint8_t idx) {
  std::string err;
  if (panelsat_is_heat_key(key)) sat_fail(panelsat_heat_fan(key, idx, &err), err);
  else heat_ext_fan(key, idx);
}
static void energy_set(const std::string &key, TrumaEnergy e, uint16_t p) {
  std::string err;
  if (panelsat_is_heat_key(key)) sat_fail(panelsat_heat_energy(key, e, p, &err), err);
  else if (heat_ext_find(key)) heat_ext_energy(key, e, p);
  else if (key == TRUMA_HEAT_KEY_CPPLUS) cpplus_set_energy(e, p);
  else if (key == TRUMA_HEAT_KEY_ALDE) {
    alde_set_gas(e == TE_GAS || e == TE_MIX);
    alde_set_electric(e == TE_GAS || e == TE_NONE ? 0 : p / 1000);
  } else if (key == TRUMA_HEAT_KEY_INETX) inetx_set_energy(e, p);
}

// Fuer die Vollbildseite (ui_heatpage.cpp)
void ui_heat_cmd_heat(const std::string &key, bool on, float t, uint8_t mode) { heat_set(key, on, t, mode); }
void ui_heat_cmd_water(const std::string &key, TrumaWater w) { water_set(key, w); }
void ui_heat_cmd_vent(const std::string &key, uint8_t level) { vent_set(key, level); }
void ui_heat_cmd_fan(const std::string &key, uint8_t idx) { fan_set(key, idx); }
std::string ui_vent_text(int level) {
  char b[40];
  snprintf(b, sizeof(b), tr("Lüften Stufe %d"), level);
  return b;
}
void ui_heat_cmd_energy(const std::string &key, TrumaEnergy e, uint16_t p) { energy_set(key, e, p); }

// ---------------------------------------------------------------- Detailansicht
struct HeatDlg {
  std::string key;
  lv_obj_t *ov = nullptr, *title = nullptr, *cur = nullptr, *ctrl = nullptr, *status = nullptr;
  lv_obj_t *errbtn = nullptr;   // "Was bedeutet das?" – nur bei einer Truma-Fehlernummer
  float target = NAN;           // am Panel eingestellt, noch nicht gesendet
  lv_timer_t *send_timer = nullptr;
  uint32_t sig = 0;
};
static HeatDlg *s_h = nullptr;

// ---------------------------------------------------------------- Entkoken (Combi D, heat_decoke.h)
static std::mutex s_dk_mtx;
static std::string s_dk_key;       // laeuft gerade (leer = nein)
static uint32_t s_dk_end = 0;      // millis() am Ende
static uint8_t s_dk_req = 0;       // 1 Start, 2 Stopp (aus Weboberflaeche oder Fenster)
static std::string s_dk_req_key;
static std::string s_dk_off_key;   // nach Neustart noch auszuschalten

void heat_decoke_start(const std::string &key) {
  std::lock_guard<std::mutex> l(s_dk_mtx);
  s_dk_req = 1;
  s_dk_req_key = key;
}
void heat_decoke_stop(const std::string &key) {
  std::lock_guard<std::mutex> l(s_dk_mtx);
  s_dk_req = 2;
  s_dk_req_key = key;
}
int heat_decoke_left(const std::string &key) {
  std::lock_guard<std::mutex> l(s_dk_mtx);
  if (s_dk_req == 1 && s_dk_req_key == key) return HEAT_DECOKE_MIN * 60;
  if (s_dk_req == 2 && s_dk_req_key == key) return 0;
  if (s_dk_key != key || s_dk_key.empty()) return 0;
  int32_t left = (int32_t)(s_dk_end - millis());
  return left > 0 ? (left + 999) / 1000 : 0;
}
static void dk_nvs(const std::string &key) {   // laufendes Entkoken merken bzw. loeschen
  Preferences p;
  if (!p.begin("heat_dk", false)) return;
  if (key.empty()) p.remove("key");
  else p.putString("key", key.c_str());
  p.end();
}
static int dk_high(const TrumaHeatInfo &h) {   // Stufe "Hoch"
  for (int i = 0; i < h.mode_count; i++)
    if (h.mode_names[i] && !strcmp(h.mode_names[i], "Hoch")) return i;
  return 0;
}
static void dk_off(const std::string &key, const char *why) {
  TrumaHeatInfo h;
  float t = ui_heat_get(key, h) && !isnan(h.room_target) ? h.room_target : 20;
  heat_set(key, false, t, h.heat_mode);
  dk_nvs("");
  log_i("Entkoken: %s – Heizung aus", why);
}
void ui_heat_decoke_tick() {
  static uint32_t last = 0;
  static bool boot = true;
  static int last_min = -1;
  uint32_t now = millis();
  if (now - last < 1000) return;
  last = now;
  if (boot) {
    boot = false;
    Preferences p;
    if (p.begin("heat_dk", true)) {
      s_dk_off_key = p.getString("key", "").c_str();
      p.end();
    }
  }
  if (!s_dk_off_key.empty()) {   // Neustart waehrend des Entkokens: ausschalten, sobald erreichbar
    TrumaHeatInfo h;
    if (ui_heat_get(s_dk_off_key, h) && h.connected && h.has) {
      dk_off(s_dk_off_key, "nach Neustart abgebrochen");
      s_dk_off_key.clear();
    }
  }
  uint8_t req;
  std::string rkey;
  {
    std::lock_guard<std::mutex> l(s_dk_mtx);
    req = s_dk_req;
    rkey = s_dk_req_key;
    s_dk_req = 0;
  }
  bool changed = false;
  if (req == 1) {
    TrumaHeatInfo h;
    if (!ui_heat_get(rkey, h) || !h.connected || !truma_heat_can_decoke(h)) {
      ui_toast(tr("Entkoken nicht möglich – Heizung nicht erreichbar."));
    } else {
      if (h.has_el && h.energy_writable && h.energy != TE_GAS) energy_set(rkey, TE_GAS, 0);   // nur Diesel
      heat_set(rkey, true, HEAT_DECOKE_TEMP, dk_high(h));
      std::lock_guard<std::mutex> l(s_dk_mtx);
      s_dk_key = rkey;
      s_dk_end = now + HEAT_DECOKE_MIN * 60000UL;
      dk_nvs(rkey);
      s_dk_off_key.clear();
      log_i("Entkoken gestartet (%d min)", HEAT_DECOKE_MIN);
    }
    changed = true;
  } else if (req == 2) {
    bool run;
    {
      std::lock_guard<std::mutex> l(s_dk_mtx);
      run = !s_dk_key.empty() && s_dk_key == rkey;
      if (run) s_dk_key.clear();
    }
    if (run) dk_off(rkey, "abgebrochen");
    changed = true;
  }
  std::string key;
  uint32_t end;
  {
    std::lock_guard<std::mutex> l(s_dk_mtx);
    key = s_dk_key;
    end = s_dk_end;
  }
  if (!key.empty()) {
    TrumaHeatInfo h;
    bool got = ui_heat_get(key, h);
    if ((int32_t)(now - end) >= 0) {
      {
        std::lock_guard<std::mutex> l(s_dk_mtx);
        s_dk_key.clear();
      }
      dk_off(key, "fertig");
      ui_toast(tr("Entkoken fertig – Heizung aus."));
      changed = true;
    } else if (got && h.has && !h.heat_on && (int32_t)(end - now) < (HEAT_DECOKE_MIN * 60 - 60) * 1000) {
      // von Hand ausgeschaltet (Panel, Bedienteil, Web): Entkoken beenden
      {
        std::lock_guard<std::mutex> l(s_dk_mtx);
        s_dk_key.clear();
      }
      dk_nvs("");
      log_i("Entkoken: Heizung von Hand ausgeschaltet – beendet");
      changed = true;
    } else {
      int m = (int)((end - now) / 60000);
      if (m != last_min) {
        last_min = m;
        changed = true;
      }
    }
  }
  if (changed && s_h) {
    s_h->sig = 0;   // Fenster neu aufbauen (Restzeit)
    ui_heat_update();
  }
}

// ---------------------------------------------------------------- Fehler erklaeren (Klartext von der SD-Karte)
struct ErrDlg {
  lv_obj_t *ov = nullptr, *title = nullptr, *body = nullptr;
  lv_timer_t *poll = nullptr;
  uint32_t id = 0;
  int code = 0;
};
static ErrDlg *s_err = nullptr;

static void err_delete_cb(lv_event_t *e) {
  ErrDlg *d = (ErrDlg *)lv_event_get_user_data(e);
  if (d->poll) lv_timer_del(d->poll);
  if (d == s_err) s_err = nullptr;
  delete d;
}
static void err_close() {
  if (s_err && s_err->ov) lv_obj_del_async(s_err->ov);
}
static void err_ov_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) err_close();
}
static void err_close_cb(lv_event_t *) { err_close(); }

static lv_obj_t *err_text(lv_obj_t *parent, const std::string &txt, const lv_font_t *font, lv_color_t col) {
  lv_obj_t *l = ui_label(parent, "", font, col);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, lv_pct(100));
  ui_label_set(l, txt.c_str());   // Text aus der Datei: nicht durch tr()
  return l;
}

// Ergebnis der Suche abholen und anzeigen
static void err_poll_cb(lv_timer_t *) {
  if (!s_err) return;
  TrumaErrText r;
  if (!truma_errtext_get(s_err->id, r)) return;
  lv_timer_del(s_err->poll);
  s_err->poll = nullptr;
  lv_obj_t *b = s_err->body;
  lv_obj_clean(b);
  char t[200];
  if (r.state == TET_FOUND || r.state == TET_EMPTY) {
    snprintf(t, sizeof(t), r.sev == "W" ? tr("Warnung, Code %d") : tr("Störung, Code %d"), s_err->code);
    ui_label_set(s_err->title, t);
  }
  switch (r.state) {
    case TET_FOUND:
      if (!r.user.empty()) err_text(b, r.user, F_BODY, C_TEXT);
      if (!r.todo.empty()) {
        ui_label(b, "Was tun", F_SMALL, C_AMBER);
        err_text(b, r.todo, F_BODY, C_TEXT);
      }
      if (!r.service.empty() || !r.shints.empty()) {
        ui_label(b, "Für die Werkstatt", F_SMALL, C_TEXT2);
        if (!r.service.empty()) err_text(b, r.service, F_SMALL, C_TEXT2);
        if (!r.shints.empty()) err_text(b, r.shints, F_SMALL, C_TEXT2);
      }
      snprintf(t, sizeof(t), tr("Quelle: %s auf der SD-Karte"), r.file.c_str());
      err_text(b, t, F_SMALL, C_TEXT3);
      break;
    case TET_EMPTY:
      snprintf(t, sizeof(t), tr("Zu dieser Nummer steht in %s auf der SD-Karte noch keine Beschreibung."), r.file.c_str());
      err_text(b, t, F_BODY, C_TEXT2);
      err_text(b, tr("Die vollständige Datei erzeugt tools/truma_fehlertexte.py – siehe Wiki „Truma-Fehlertexte“."),
               F_SMALL, C_TEXT3);
      break;
    case TET_MISSING:
      snprintf(t, sizeof(t), tr("Diese Nummer steht nicht in %s auf der SD-Karte."), r.file.c_str());
      err_text(b, t, F_BODY, C_TEXT2);
      break;
    case TET_NO_SD:
      snprintf(t, sizeof(t), tr("Keine SD-Karte – die Fehlertexte liegen als Datei auf der SD-Karte (panel/truma-fehler-%s.txt)."),
               i18n_lang());
      err_text(b, t, F_BODY, C_TEXT2);
      break;
    default:
      snprintf(t, sizeof(t), tr("Keine Fehlertext-Datei auf der SD-Karte (panel/truma-fehler-%s.txt)."), i18n_lang());
      err_text(b, t, F_BODY, C_TEXT2);
      break;
  }
}

// Fenster mit Bedeutung und Loesung zur Truma-Fehlernummer der Heizung
void ui_heat_err_popup(const TrumaHeatInfo &h) {
  if (!h.err_code) return;
  if (s_err) lv_obj_del(s_err->ov);
  ErrDlg *d = s_err = new ErrDlg();
  d->code = h.err_code;
  d->ov = lv_obj_create(lv_layer_top());
  ui_plain(d->ov);
  lv_obj_set_size(d->ov, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->ov, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->ov, LV_OPA_60, 0);
  lv_obj_add_flag(d->ov, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->ov, err_ov_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->ov, err_delete_cb, LV_EVENT_DELETE, d);

  lv_obj_t *card = lv_obj_create(d->ov);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(card, LV_OBJ_FLAG_SCROLLABLE);   // lange Hinweise: scrollen
  lv_obj_set_size(card, LV_MIN(760, LV_HOR_RES - 40), LV_SIZE_CONTENT);
  lv_obj_set_style_max_height(card, LV_VER_RES - 40, 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 24, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 26, 0);
  lv_obj_set_style_pad_row(card, 12, 0);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_center(card);

  lv_obj_t *hdr = lv_obj_create(card);
  ui_plain(hdr);
  lv_obj_set_size(hdr, lv_pct(100), 56);
  lv_obj_t *ic = ui_icon(hdr, ICON_WARNING, F_ICON_S, h.error ? C_RED : C_AMBER);
  lv_obj_align(ic, LV_ALIGN_LEFT_MID, 0, 0);
  char t[64];
  snprintf(t, sizeof(t), h.error ? tr("Störung, Code %d") : tr("Warnung, Code %d"), h.err_code);
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  ui_label_set(d->title, t);
  lv_obj_align(d->title, LV_ALIGN_LEFT_MID, 48, 0);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, err_close_cb, nullptr, 52);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);

  d->body = lv_obj_create(card);
  ui_plain(d->body);
  lv_obj_set_size(d->body, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(d->body, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(d->body, 10, 0);
  ui_label(d->body, "Suche auf der SD-Karte …", F_BODY, C_TEXT2);

  d->id = truma_errtext_find(h.err_code, h.err_fam.c_str());
  if (d->id) d->poll = lv_timer_create(err_poll_cb, 150, nullptr);
  else lv_label_set_text(lv_obj_get_child(d->body, 0), "Suche konnte nicht gestartet werden.");
}


bool ui_heat_is_open() { return s_h != nullptr; }
void ui_heat_close() {
  if (s_h && s_h->ov) lv_obj_del_async(s_h->ov);
}

static void h_delete_cb(lv_event_t *e) {
  HeatDlg *d = (HeatDlg *)lv_event_get_user_data(e);
  if (d->send_timer) lv_timer_del(d->send_timer);
  if (d->key == TRUMA_HEAT_KEY_INETBOX && inetbox_on()) inetbox_demand(false);   // Bei Bedarf: gleich wieder frei
  if (d == s_h) s_h = nullptr;
  delete d;
}
static void h_ov_click(lv_event_t *e) {
  if (lv_event_get_target(e) == lv_event_get_current_target(e)) ui_heat_close();
}
static void h_close_cb(lv_event_t *) { ui_heat_close(); }
static void h_err_cb(lv_event_t *) {
  TrumaHeatInfo h;
  if (s_h && ui_heat_get(s_h->key, h)) ui_heat_err_popup(h);
}

static bool current(TrumaHeatInfo &h) {
  if (!s_h || !ui_heat_get(s_h->key, h)) return false;
  if (!h.has) {
    ui_toast("Noch kein Status vom Bedienteil – bitte kurz warten.");
    return false;
  }
  return true;
}

static void send_target(lv_timer_t *t) {
  if (!s_h) return;
  s_h->send_timer = nullptr;
  TrumaHeatInfo h;
  if (!ui_heat_get(s_h->key, h)) return;
  if (truma_heat_venting(h)) vent_set(s_h->key, (uint8_t)s_h->target);
  else heat_set(s_h->key, true, s_h->target, h.heat_mode);
  s_h->target = NAN;
  lv_timer_del(t);
}

static void h_onoff_cb(lv_event_t *) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  float t = isnan(h.room_target) ? 20 : h.room_target;
  heat_set(s_h->key, !h.heat_on, t, h.heat_mode);
}

static void h_step_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  int dir = (int)(intptr_t)lv_event_get_user_data(e);
  if (truma_heat_venting(h)) {   // Lueften: Stufe 1..10 statt Temperatur
    float v = (!isnan(s_h->target) ? s_h->target : h.vent_level) + dir;
    s_h->target = v < 1 ? 1 : v > 10 ? 10 : v;
  } else {
    float base = !isnan(s_h->target) ? s_h->target : isnan(h.room_target) ? 20 : h.room_target;
    s_h->target = truma_heat_next(h, base, dir);
  }
  // Erst senden, wenn eine Weile nicht mehr getippt wurde – sonst gehen viele Befehle raus
  if (s_h->send_timer) lv_timer_reset(s_h->send_timer);
  else s_h->send_timer = lv_timer_create(send_target, 1500, nullptr);
  s_h->sig = 0;
  ui_heat_update();
}

static void h_mode_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  if (s_h->send_timer) {   // angefangene Temperatur/Stufe verwerfen: sie gehoert zum alten Modus
    lv_timer_del(s_h->send_timer);
    s_h->send_timer = nullptr;
  }
  s_h->target = NAN;
  float t = isnan(h.room_target) ? 20 : h.room_target;
  heat_set(s_h->key, true, t, (uint8_t)(intptr_t)lv_event_get_user_data(e));
}

static void h_water_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  water_set(s_h->key, (TrumaWater)(intptr_t)lv_event_get_user_data(e));
}

// Energie: 0 Gas, 1 Mix 900, 2 Mix 1800, 3 Elektro 900, 4 Elektro 1800
static void h_energy_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  static const TrumaEnergy E[5] = {TE_GAS, TE_MIX, TE_MIX, TE_ELECTRIC, TE_ELECTRIC};
  static const uint16_t P[5] = {0, 900, 1800, 900, 1800};
  energy_set(s_h->key, E[i], P[i]);
}

// Klima: Luefterstufe
static void h_fan_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  fan_set(s_h->key, (uint8_t)(intptr_t)lv_event_get_user_data(e));
}

// Alde-artig (Alde am Panel/Satelliten, Alde hinter iNet X, Heizung am Hobby-CI-BUS): Gas und Elektro unabhaengig.
// Ueber energy_set, damit der Befehl an die richtige Quelle geht (frueher immer an die Alde am Panel).
static void h_alde_gas_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  bool gas = lv_event_get_user_data(e) != nullptr;
  uint16_t p = h.el_power;
  energy_set(s_h->key, gas ? (p ? TE_MIX : TE_GAS) : (p ? TE_ELECTRIC : TE_NONE), p);
}
static void h_alde_el_cb(lv_event_t *e) {
  TrumaHeatInfo h;
  if (!current(h)) return;
  uint16_t p = (uint16_t)((intptr_t)lv_event_get_user_data(e) * 1000);
  bool gas = h.energy == TE_GAS || h.energy == TE_MIX;
  energy_set(s_h->key, p ? (gas ? TE_MIX : TE_ELECTRIC) : (gas ? TE_GAS : TE_NONE), p);
}

static void h_dk_cb(lv_event_t *e) {
  if (!s_h) return;
  std::string key = s_h->key;
  if (!lv_event_get_user_data(e)) {
    heat_decoke_stop(key);
    return;
  }
  ui_confirm(tr("Entkoken starten?"),
             tr("Die Heizung läuft 45 Minuten mit Diesel auf Stufe „Hoch“ bei 30 °C und schaltet sich danach aus. "
                "Fenster oder Dachluke öffnen, wenn es zu warm wird."),
             tr("Starten"), false, [key]() { heat_decoke_start(key); });
}

static lv_obj_t *ctl_row(lv_obj_t *parent, const char *title) {
  lv_obj_t *r = lv_obj_create(parent);
  ui_plain(r);
  lv_obj_set_size(r, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 10, 0);
  lv_obj_set_style_pad_row(r, 8, 0);
  lv_obj_t *t = ui_label(r, title, F_BODY, C_TEXT2);
  lv_obj_set_width(t, 120);
  return r;
}

static void build_controls(const TrumaHeatInfo &h) {
  lv_obj_t *c = s_h->ctrl;
  lv_obj_clean(c);
  // Heizung: an/aus, Solltemperatur
  lv_obj_t *r = ctl_row(c, h.aircon ? "Klima" : "Heizung");
  ui_button(r, ICON_POWER, h.heat_on ? "An" : "Aus", h.heat_on, h_onoff_cb, nullptr);
  ui_icon_button(r, ICON_LEFT, h_step_cb, (void *)(intptr_t)-1, 52);
  float t = !isnan(s_h->target) ? s_h->target : truma_heat_venting(h) ? h.vent_level : h.room_target;
  std::string tt = truma_heat_venting(h) ? ui_vent_text((int)t) : ui_heat_target_text(h, t);
  lv_obj_t *tl = ui_label(r, tt.c_str(), F_TITLE, isnan(s_h->target) ? C_TEXT : C_AMBER);
  lv_obj_set_width(tl, 120);
  lv_obj_set_style_text_align(tl, LV_TEXT_ALIGN_CENTER, 0);
  ui_icon_button(r, ICON_RIGHT, h_step_cb, (void *)(intptr_t)1, 52);
  // Modus
  if (h.mode_count > 1) {
    r = ctl_row(c, "Modus");
    for (int i = 0; i < h.mode_count; i++)
      ui_button(r, nullptr, h.mode_names[i], h.heat_on && h.heat_mode == i, h_mode_cb, (void *)(intptr_t)i);
  }
  // Luefter (Klima)
  if (h.fan_count > 0) {
    r = ctl_row(c, "Lüfter");
    for (int i = 0; i < h.fan_count; i++)
      ui_button(r, nullptr, h.fan_names[i] ? h.fan_names[i] : "", h.fan == i, h_fan_cb, (void *)(intptr_t)i);
  }
  // Boiler
  if (h.has_water) {
    r = ctl_row(c, "Boiler");
    for (int w = TW_OFF; w <= TW_BOOST; w++) {
      if (w == TW_BOOST && !h.water_boost) continue;
      if (w == TW_HOT && !h.water_hot) continue;
      const char *n = w == TW_OFF ? "Aus" : w == TW_ECO ? (h.water_hot ? "Eco 40°" : "An") : w == TW_HOT ? "Heiß 60°" : "Boost";
      ui_button(r, nullptr, n, h.water == w, h_water_cb, (void *)(intptr_t)w);
    }
  }
  // Entkoken (Combi D)
  if (truma_heat_can_decoke(h)) {
    r = ctl_row(c, "Entkoken");
    int left = heat_decoke_left(h.key);
    if (left > 0) {
      char b[48];
      snprintf(b, sizeof(b), tr("Läuft – noch %d min"), (left + 59) / 60);
      ui_label(r, b, F_BODY, C_AMBER);
      ui_button(r, nullptr, "Abbrechen", false, h_dk_cb, nullptr);
    } else {
      ui_button(r, nullptr, "45 min starten", false, h_dk_cb, (void *)1);
    }
  }
  // Energie
  if (h.energy_style == HES_ALDE) {
    bool gas = h.energy == TE_GAS || h.energy == TE_MIX;
    r = ctl_row(c, "Gas");
    ui_button(r, nullptr, "An", gas, h_alde_gas_cb, (void *)1);
    ui_button(r, nullptr, "Aus", !gas, h_alde_gas_cb, nullptr);
    r = ctl_row(c, "Elektro");
    static const char *N[4] = {"Aus", "1 kW", "2 kW", "3 kW"};
    for (int i = 0; i < 4; i++) ui_button(r, nullptr, N[i], h.el_power / 1000 == i, h_alde_el_cb, (void *)(intptr_t)i);
    return;
  }
  if (h.energy_style == HES_NONE) return;   // iNet Box: Energieart nicht bekannt
  if (h.energy_style == HES_TRUMA && !h.has_el) return;   // Combi ohne E: nur Gas bzw. Diesel, nichts zu waehlen
  r = ctl_row(c, "Energie");
  int sel = h.energy == TE_GAS || h.el_power == 0 ? 0 : (h.energy == TE_MIX ? 1 : 3) + (h.el_power >= 1800 ? 1 : 0);
  if (h.energy_writable) {
    const char *N[5] = {h.diesel ? "Diesel" : "Gas", "Mix 900 W", "Mix 1800 W", "Elektro 900 W", "Elektro 1800 W"};
    for (int i = 0; i < 5; i++) ui_button(r, nullptr, N[i], sel == i, h_energy_cb, (void *)(intptr_t)i);
  } else {
    // iNet X: Gas oder Elektro folgt der Heizung, waehlbar ist nur die Elektrostufe
    int lvl = h.el_power >= 1800 ? 2 : h.el_power ? 1 : 0;
    static const char *N[3] = {"Elektro aus", "900 W", "1800 W"};
    static const int MAP[3] = {0, 1, 2};
    for (int i = 0; i < 3; i++) ui_button(r, nullptr, N[i], lvl == i, h_energy_cb, (void *)(intptr_t)MAP[i]);
  }
}

void ui_heat_update() {
  if (!s_h) return;
  TrumaHeatInfo h;
  if (!ui_heat_get(s_h->key, h)) {
    ui_heat_close();
    return;
  }
  Layout lay = layout_names_for(h.key);   // nur dieser eine Name, keine Kopie des ganzen Layouts
  ui_label_set(s_h->title, ui_heat_label(lay, h).c_str());
  std::string cur = tr("Innen ") + ui_temp_text(h.room_actual);
  if (!isnan(h.outdoor)) cur += tr("   ·   Außen ") + ui_temp_text(h.outdoor);
  if (!isnan(h.water_actual)) cur += tr("   ·   Wasser ") + ui_temp_text(h.water_actual);
  if (!isnan(h.fluid)) cur += tr("   ·   Glykol ") + ui_temp_text(h.fluid);
  if (!isnan(h.battery_v)) {
    char b[24];
    snprintf(b, sizeof(b), tr("   ·   %.1f V"), h.battery_v);
    for (char *p = b; *p; p++)
      if (*p == '.') *p = ',';
    cur += b;
  }
  lv_label_set_text(s_h->cur, cur.c_str());
  std::string st = h.status == "OK" ? (h.running ? (h.aircon ? "Läuft" : "Heizt gerade") : "Bereit") : h.status;
  if (h.busy && h.status == "OK") st = "Befehl wird übertragen …";
  lv_label_set_text(s_h->status, st.c_str());
  if (h.err_code) lv_obj_clear_flag(s_h->errbtn, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(s_h->errbtn, LV_OBJ_FLAG_HIDDEN);
  // Bedienelemente nur neu bauen, wenn sich etwas Sichtbares geaendert hat
  uint32_t sig = 17;
  auto mix = [&sig](int x) { sig = sig * 31 + (uint32_t)x; };
  mix(h.heat_on); mix(h.heat_mode); mix(h.water); mix(h.energy); mix(h.el_power); mix(h.has); mix(h.energy_style); mix(h.has_el);
  mix(h.vent_level); mix(h.fan); mix(h.fan_count); mix(h.has_water); mix(h.mode_count);
  mix(isnan(h.room_target) ? -1 : (int)(h.room_target * 10)); mix(isnan(s_h->target) ? -1 : (int)(s_h->target * 10));
  if (sig != s_h->sig) {
    s_h->sig = sig;
    build_controls(h);
  }
}

void ui_heat_open(const std::string &key) {
  TrumaHeatInfo h;
  if (!ui_heat_get(key, h)) {
    ui_toast("Diese Heizung ist nicht eingeschaltet (Weboberfläche: Gas/Heizung).");
    return;
  }
  if (s_h) lv_obj_del(s_h->ov);
  if (key == TRUMA_HEAT_KEY_INETBOX) inetbox_demand(true);   // Bei Bedarf: verbinden, solange die Seite offen ist
  HeatDlg *d = s_h = new HeatDlg();
  d->key = key;
  d->ov = lv_obj_create(lv_layer_top());
  ui_plain(d->ov);
  lv_obj_set_size(d->ov, LV_HOR_RES, LV_VER_RES);
  lv_obj_set_style_bg_color(d->ov, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(d->ov, LV_OPA_60, 0);
  lv_obj_add_flag(d->ov, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(d->ov, h_ov_click, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(d->ov, h_delete_cb, LV_EVENT_DELETE, d);

  lv_obj_t *card = lv_obj_create(d->ov);
  ui_plain(card);
  lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(card, LV_MIN(860, LV_HOR_RES - 40), LV_SIZE_CONTENT);
  lv_obj_set_style_max_height(card, LV_VER_RES - 20, 0);   // kleiner Bildschirm: scrollen statt abschneiden
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(card, C_CARD, 0);
  lv_obj_set_style_radius(card, 26, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, C_LINE, 0);
  lv_obj_set_style_pad_all(card, 26, 0);
  lv_obj_set_style_pad_row(card, 14, 0);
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
  lv_obj_set_style_bg_color(ib, h.running ? C_AMBER : C_FIELD, 0);
  lv_obj_t *ic = ui_icon(ib, h.aircon ? ICON_SNOWFLAKE : ICON_FLAME, F_ICON_M, h.running ? C_INK : C_TEXT2);
  lv_obj_center(ic);
  d->title = ui_label(hdr, "", F_TITLE, C_TEXT);
  lv_obj_align(d->title, LV_ALIGN_TOP_LEFT, 84, 2);
  lv_obj_t *s = ui_label(hdr, h.source.c_str(), F_SMALL, C_TEXT2);
  lv_obj_align(s, LV_ALIGN_TOP_LEFT, 84, 38);
  lv_obj_t *xb = ui_icon_button(hdr, ICON_CLOSE, h_close_cb, nullptr, 56);
  lv_obj_align(xb, LV_ALIGN_RIGHT_MID, 0, 0);

  d->cur = ui_label(card, "", F_BODY, C_TEXT);
  d->ctrl = lv_obj_create(card);
  ui_plain(d->ctrl);
  lv_obj_set_size(d->ctrl, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(d->ctrl, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(d->ctrl, 12, 0);
  d->status = ui_label(card, "", F_SMALL, C_TEXT2);
  lv_label_set_long_mode(d->status, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(d->status, lv_pct(100));
  d->errbtn = ui_button(card, ICON_INFO, "Was bedeutet das?", false, h_err_cb, nullptr);
  lv_obj_add_flag(d->errbtn, LV_OBJ_FLAG_HIDDEN);
  truma_errtext_example();   // SD-Karte ohne Fehlertext-Datei: kleine Beispieldatei anlegen
  ui_heat_update();
}

#else   // ---------------------------------------------------------------- Victron-Edition
bool ui_heat_get(const std::string &, TrumaHeatInfo &) { return false; }
std::vector<TrumaHeatInfo> ui_heat_list() { return {}; }
uint32_t ui_heat_version() { return 0; }
std::string ui_temp_text(float c) {
  char b[24];
  snprintf(b, sizeof(b), "%.1f °C", c);
  for (char *p = b; *p; p++)
    if (*p == '.') *p = ',';
  return b;
}
const char *ui_water_text(TrumaWater) { return ""; }
std::string ui_heat_label(const Layout &, const TrumaHeatInfo &) { return ""; }
std::string ui_heat_sub(const TrumaHeatInfo &, bool) { return ""; }
bool ui_heat_is_open() { return false; }
void ui_heat_close() {}
void ui_heat_update() {}
void ui_heat_open(const std::string &) {}
void ui_heat_err_popup(const TrumaHeatInfo &) {}
void ui_heat_cmd_heat(const std::string &, bool, float, uint8_t) {}
void ui_heat_cmd_water(const std::string &, TrumaWater) {}
void ui_heat_cmd_energy(const std::string &, TrumaEnergy, uint16_t) {}
void ui_heat_cmd_fan(const std::string &, uint8_t) {}
void ui_heat_decoke_tick() {}
void heat_decoke_start(const std::string &) {}
void heat_decoke_stop(const std::string &) {}
int heat_decoke_left(const std::string &) { return 0; }
#endif
