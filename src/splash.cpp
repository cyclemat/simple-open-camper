// Startbild – siehe splash.h
#include "splash.h"
#include "generated/splash_jpg.h"

#if SPLASH_JPG_LEN == 0
bool splash_show() { return false; }
void splash_step(int) {}
void splash_tick() {}
bool splash_active() { return false; }
void splash_skip() {}
bool splash_available() { return false; }
std::string splash_custom_path() { return ""; }
#else
#include <Arduino.h>
#include <lvgl.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "app_config.h"
#include "ui/theme.h"
#include "soc_version.h"
#if PANEL_SATELLITE   // rundes Zusatzdisplay (crowpanel-146-remote): WLAN und Hauptpanel statt MQTT
#include <WiFi.h>
#include "sat/rd_client.h"
#include "sat/sat_config.h"
#else
#include "net.h"
#include "settings.h"
#include "z2m.h"
#endif
#if !PANEL_SATELLITE
#include "sdcard.h"   // eigenes Startbild von der SD-Karte bzw. aus dem Flash
#endif
#if BOARD_P4
#include "driver/jpeg_decode.h"   // ESP32-P4: JPEG-Decoder in Hardware (kein Decoder im ROM)
#else
#include "esp32s3/rom/tjpgd.h"   // JPEG-Decoder im ROM des ESP32-S3: kostet keinen Flash
#endif

static const uint32_t MAX_MS = 40000;   // spaetestens dann weg, egal was haengt
static uint16_t *s_px = nullptr;

#if BOARD_P4
// Hardware-Decoder: Eingang und Ausgang in DMA-faehigem Speicher (PSRAM), Breite/Hoehe auf 16 aufgerundet.
// Kein Verkleinern – groesser als der Bildschirm wird abgelehnt.
static bool decode(const uint8_t *jpg, size_t len, int &w, int &h) {
  jpeg_decode_picture_info_t info;
  if (jpeg_decoder_get_info(jpg, len, &info) != ESP_OK) return false;
  int sw = lv_disp_get_hor_res(nullptr), sh = lv_disp_get_ver_res(nullptr);
  if ((int)info.width > sw || (int)info.height > sh) return false;
  w = (info.width + 15) & ~15;
  h = (info.height + 15) & ~15;
  jpeg_decode_engine_cfg_t ec = {};
  ec.timeout_ms = 200;
  jpeg_decoder_handle_t dec = nullptr;
  if (jpeg_new_decoder_engine(&ec, &dec) != ESP_OK) return false;
  jpeg_decode_memory_alloc_cfg_t in_cfg = {JPEG_DEC_ALLOC_INPUT_BUFFER}, out_cfg = {JPEG_DEC_ALLOC_OUTPUT_BUFFER};
  size_t in_sz = 0, out_sz = 0;
  uint8_t *in = (uint8_t *)jpeg_alloc_decoder_mem(len, &in_cfg, &in_sz);
  s_px = (uint16_t *)jpeg_alloc_decoder_mem((size_t)w * h * 2, &out_cfg, &out_sz);
  bool ok = false;
  if (in && s_px) {
    memcpy(in, jpg, len);
    jpeg_decode_cfg_t dc = {};
    dc.output_format = JPEG_DECODE_OUT_FORMAT_RGB565;
    dc.rgb_order = JPEG_DEC_RGB_ELEMENT_ORDER_BGR;   // Little Endian wie LVGL
    dc.conv_std = JPEG_YUV_RGB_CONV_STD_BT601;
    uint32_t n = 0;
    ok = jpeg_decoder_process(dec, &dc, in, len, (uint8_t *)s_px, out_sz, &n) == ESP_OK;
  }
  if (in) heap_caps_free(in);
  jpeg_del_decoder_engine(dec);
  if (!ok && s_px) {
    heap_caps_free(s_px);
    s_px = nullptr;
  }
  return ok;
}
#else

#if !BOARD_P4
struct Ctx {
  const uint8_t *src = nullptr;
  size_t len = 0;
  size_t pos = 0;
  uint16_t *dst = nullptr;
  int w = 0, h = 0;
};

static UINT in_fn(JDEC *jd, BYTE *buf, UINT n) {
  Ctx *c = (Ctx *)jd->device;
  if (n > c->len - c->pos) n = c->len - c->pos;
  if (buf) memcpy(buf, c->src + c->pos, n);
  c->pos += n;
  return n;
}

static UINT out_fn(JDEC *jd, void *bmp, JRECT *r) {
  Ctx *c = (Ctx *)jd->device;
  const uint8_t *p = (const uint8_t *)bmp;   // RGB888
  for (int y = r->top; y <= r->bottom; y++)
    for (int x = r->left; x <= r->right; x++, p += 3)
      if (x < c->w && y < c->h) c->dst[y * c->w + x] = ((p[0] & 0xF8) << 8) | ((p[1] & 0xFC) << 3) | (p[2] >> 3);
  return 1;
}
#endif

static bool decode(const uint8_t *jpg, size_t len, int &w, int &h) {
  void *work = heap_caps_malloc(4096, MALLOC_CAP_8BIT);
  if (!work) return false;
  JDEC jd;
  Ctx c;
  c.src = jpg;
  c.len = len;
  bool ok = false;
  if (jd_prepare(&jd, in_fn, work, 4096, &c) == JDR_OK) {
    int sw = lv_disp_get_hor_res(nullptr), sh = lv_disp_get_ver_res(nullptr);
    uint8_t scale = 0;
    while (scale < 3 && ((int)(jd.width >> scale) > sw || (int)(jd.height >> scale) > sh)) scale++;
    c.w = (jd.width + (1 << scale) - 1) >> scale;
    c.h = (jd.height + (1 << scale) - 1) >> scale;
    s_px = (uint16_t *)heap_caps_calloc((size_t)c.w * c.h, 2, MALLOC_CAP_SPIRAM);
    if (s_px) {
      c.dst = s_px;
      ok = jd_decomp(&jd, out_fn, scale) == JDR_OK;
      if (!ok) {
        heap_caps_free(s_px);
        s_px = nullptr;
      }
    }
  }
  heap_caps_free(work);
  w = c.w;
  h = c.h;
  return ok;
}
#endif

static lv_img_dsc_t s_dsc;
static lv_obj_t *s_box = nullptr;

// ---------------------------------------------------------------- Ladebalken (wie ui_boot.cpp im HA Display)
namespace {
#if PANEL_SATELLITE
const char *ST_TXT[4] = {"WLAN verbinden …", "Hauptpanel suchen …", "Kacheln laden …", "Oberfläche starten …"};
const char *ST_LBL[4] = {"WLAN", "Panel", "Kacheln", "Oberfläche"};
#else
const char *ST_TXT[4] = {"WLAN verbinden …", "MQTT verbinden …", "Geräte laden …", "Oberfläche starten …"};
const char *ST_LBL[4] = {"WLAN", "MQTT", "Geräte", "Oberfläche"};
#endif
const int PHASE_END[4] = {20, 50, 85, 100};
const uint32_t BAR_COL = 0xF3A43B;   // Akzent Bernstein
#if UI_2X
const lv_point_t CHECK[] = {{4, 14}, {10, 20}, {24, 8}};
#else
const lv_point_t CHECK[] = {{2, 7}, {5, 10}, {12, 4}};
#endif
struct Prog {
  lv_obj_t *status = nullptr, *pct = nullptr, *fill = nullptr;
  lv_obj_t *dot[4] = {}, *chk[4] = {}, *lbl[4] = {};
  bool steps = false;
  int bar_w = 0;
  float shown = 0;
  int phase = 0;   // 0 WLAN, 1 MQTT, 2 Geraete, 3 Oberflaeche, 4 fertig
  uint32_t start_ms = 0, phase_ms = 0, done_ms = 0, last_ms = 0;
  bool in_setup = true, closing = false;
};
Prog *s_p = nullptr;
}  // namespace

static void close_now();
static void build_progress();

static void hide_cb(lv_timer_t *t) {
  lv_timer_del(t);
  close_now();
}

static void close_now() {
  delete s_p;
  s_p = nullptr;
  if (s_box) lv_obj_del(s_box);
  s_box = nullptr;
  lv_img_cache_invalidate_src(&s_dsc);
  heap_caps_free(s_px);   // Bild komplett aus dem Speicher
  s_px = nullptr;
  memset(&s_dsc, 0, sizeof(s_dsc));
  log_i("Startbild entfernt");
}

bool splash_available() { return true; }

std::string splash_custom_path() {
#if PANEL_SATELLITE
  return "";
#else
  if (sd_ok() && fs_exists(SPLASH_SD_PATH)) return SPLASH_SD_PATH;
  if (fs_exists(SPLASH_LFS_PATH)) return SPLASH_LFS_PATH;
  return "";
#endif
}

bool splash_show() {
  struct {
    int w = 0, h = 0;
  } c;
  bool ok = false;
#if !PANEL_SATELLITE
  // Eigenes Startbild: kurz ins PSRAM lesen, entpacken, gleich wieder freigeben
  std::string own = splash_custom_path();
  if (!own.empty()) {
    size_t len = 0;
    uint8_t *jpg = fs_read_all(own, BG_JPG_MAX, len);
    if (jpg) {
      ok = decode(jpg, len, c.w, c.h);
      heap_caps_free(jpg);
    }
    if (ok)
      log_i("Startbild: eigenes Bild %s", own.c_str());
    else
      log_w("Startbild: %s nicht lesbar – nehme das eingebaute", own.c_str());
  }
#endif
  if (!ok) ok = decode(SPLASH_JPG, SPLASH_JPG_LEN, c.w, c.h);
  if (!ok) {
    log_w("Startbild: splash.jpg nicht lesbar (nur JPEG 'baseline')");
    return false;
  }
  memset(&s_dsc, 0, sizeof(s_dsc));
  s_dsc.header.cf = LV_IMG_CF_TRUE_COLOR;
  s_dsc.header.w = c.w;
  s_dsc.header.h = c.h;
  s_dsc.data_size = (uint32_t)c.w * c.h * 2;
  s_dsc.data = (const uint8_t *)s_px;
  // Schwarzer Grund ueber allem, Bild mittig; faengt Beruehrungen ab, solange es zu sehen ist
  s_box = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_box);
  lv_obj_set_size(s_box, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(s_box, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(s_box, LV_OPA_COVER, 0);
  lv_obj_add_flag(s_box, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *img = lv_img_create(s_box);
  lv_img_set_src(img, &s_dsc);
#if UI_GRID > 1
  // Kleines Display (Freenove 320x240): der ROM-Decoder verkleinert nur in 2er-Potenzen (1024 -> 256 px breit),
  // das Bild auf Bildschirmbreite aufziehen
  {
    int sw = lv_disp_get_hor_res(nullptr), sh = lv_disp_get_ver_res(nullptr);
    int z = LV_MIN(sw * 256 / c.w, sh * 256 / c.h);
    if (z > 256) {
      lv_img_set_size_mode(img, LV_IMG_SIZE_MODE_REAL);
      lv_img_set_zoom(img, z);
    }
  }
#endif
  lv_obj_center(img);
  build_progress();
  log_i("Startbild %dx%d", c.w, c.h);
  return true;
}

// Text in kleiner Schrift (ohne ui_label: das gibt es im Zusatzdisplay nicht); lv_label_set_text uebersetzt
static lv_obj_t *small_label(lv_obj_t *parent, const char *txt, lv_color_t col) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, F_SMALL, 0);
  lv_obj_set_style_text_color(l, col, 0);
  lv_label_set_text(l, txt);
  return l;
}

static lv_obj_t *plain(lv_obj_t *parent, int w, int h) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(o, w, h);
  return o;
}

static void set_phase_look() {
  Prog *p = s_p;
  for (int i = 0; p->steps && i < 4; i++) {
    bool done = i < p->phase, active = i == p->phase;
    if (done) {
      lv_obj_add_flag(p->dot[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(p->chk[i], LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_clear_flag(p->dot[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(p->chk[i], LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_style_bg_color(p->dot[i], lv_color_hex(active ? BAR_COL : 0x3A444E), 0);
      lv_obj_set_style_shadow_width(p->dot[i], active ? 8 : 0, 0);
    }
    lv_obj_set_style_text_color(p->lbl[i], done || active ? C_TEXT : C_TEXT2, 0);
  }
  lv_label_set_text(p->status, p->phase >= 4 ? "Bereit" : ST_TXT[p->phase]);
}

static void paint() {
  Prog *p = s_p;
  int v = (int)(p->shown + 0.5f);
  char t[12];
  snprintf(t, sizeof(t), "%d\xE2\x80\xAF%%", v);
  (lv_label_set_text)(p->pct, t);
  lv_obj_set_width(p->fill, LV_MAX(0, p->bar_w * v / 100));
  lv_color_t c = v >= 100 ? C_GREEN : lv_color_hex(BAR_COL);
  lv_obj_set_style_bg_color(p->fill, c, 0);
  lv_obj_set_style_shadow_color(p->fill, c, 0);
}

static void on_click(lv_event_t *) {   // Antippen: ueberspringen (erst wenn setup() durch ist)
  if (s_p && !s_p->in_setup && !s_p->closing) {
    s_p->closing = true;
    lv_timer_create(hide_cb, 1, nullptr);
  }
}

// Unten ueber dem Bild: halbtransparentes Feld mit Statuszeile, Prozent, Balken und (ab 800 px Breite) den Schritten
static void build_progress() {
  Prog *p = s_p = new Prog();
  const int K = UI_2X ? 2 : 1;
  int sw = lv_disp_get_hor_res(nullptr), sh = lv_disp_get_ver_res(nullptr);
  p->steps = !UI_ROUND && sw >= 800;
  // Rund: schmal (Kreis); kleines Rechteck (UI_GRID, 320 px): breiter, sonst stoesst "WLAN verbinden …" an die Prozent
  int w = UI_GRID > 1 ? sw * 82 / 100 : UI_ROUND ? sw * 56 / 100 : LV_MIN(560, sw * 56 / 100);
  int pad = 14 * K;
  p->bar_w = w - 2 * pad;
  int h = pad * 2 + 22 * K + 8 * K + 8 * K + (p->steps ? 14 * K + 22 * K : 0);
  lv_obj_t *card = plain(s_box, w, h);
  lv_obj_set_style_bg_color(card, lv_color_hex(0x07090B), 0);
  lv_obj_set_style_bg_opa(card, 200, 0);
  lv_obj_set_style_radius(card, 14 * K, 0);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(0x272E36), 0);
  lv_obj_align(card, LV_ALIGN_BOTTOM_MID, 0, UI_ROUND ? -sh * 9 / 100 : -16 * K);
  // Firmware-Version klein ueber dem Feld (rechtsbuendig, rund mittig)
  lv_obj_t *ver = small_label(s_box, "v" SOC_VERSION, C_TEXT2);
  lv_obj_align_to(ver, card, UI_ROUND ? LV_ALIGN_OUT_TOP_MID : LV_ALIGN_OUT_TOP_RIGHT, UI_ROUND ? 0 : -4 * K, -6 * K);
  lv_obj_t *in = plain(card, p->bar_w, h - 2 * pad);
  lv_obj_align(in, LV_ALIGN_TOP_LEFT, pad, pad);
  p->status = small_label(in, ST_TXT[0], C_TEXT2);
  lv_obj_align(p->status, LV_ALIGN_TOP_LEFT, 0, 0);
  p->pct = small_label(in, "", C_TEXT);
  lv_obj_align(p->pct, LV_ALIGN_TOP_RIGHT, 0, 0);
  int by = 22 * K + 8 * K;
  lv_obj_t *track = plain(in, p->bar_w, 8 * K);
  lv_obj_align(track, LV_ALIGN_TOP_LEFT, 0, by);
  lv_obj_set_style_radius(track, 4 * K, 0);
  lv_obj_set_style_bg_color(track, lv_color_hex(0x1C2228), 0);
  lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
  p->fill = plain(in, 0, 8 * K);
  lv_obj_align(p->fill, LV_ALIGN_TOP_LEFT, 0, by);
  lv_obj_set_style_radius(p->fill, 4 * K, 0);
  lv_obj_set_style_bg_opa(p->fill, LV_OPA_COVER, 0);
  lv_obj_set_style_shadow_width(p->fill, 14 * K, 0);
  lv_obj_set_style_shadow_opa(p->fill, LV_OPA_70, 0);
  if (p->steps) {
    lv_obj_t *row = plain(in, p->bar_w, 22 * K);
    lv_obj_align(row, LV_ALIGN_TOP_LEFT, 0, by + 8 * K + 14 * K);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    for (int i = 0; i < 4; i++) {
      lv_obj_t *it = plain(row, LV_SIZE_CONTENT, 22 * K);
      lv_obj_set_flex_flow(it, LV_FLEX_FLOW_ROW);
      lv_obj_set_flex_align(it, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
      lv_obj_set_style_pad_column(it, 8 * K, 0);
      lv_obj_t *mark = plain(it, 14 * K, 14 * K);
      p->dot[i] = plain(mark, 8 * K, 8 * K);
      lv_obj_set_style_radius(p->dot[i], LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_bg_opa(p->dot[i], LV_OPA_COVER, 0);
      lv_obj_set_style_shadow_color(p->dot[i], lv_color_hex(BAR_COL), 0);
      lv_obj_center(p->dot[i]);
      p->chk[i] = lv_line_create(mark);
      lv_line_set_points(p->chk[i], CHECK, 3);
      lv_obj_set_style_line_width(p->chk[i], 2 * K, 0);
      lv_obj_set_style_line_color(p->chk[i], C_GREEN, 0);
      lv_obj_set_style_line_rounded(p->chk[i], true, 0);
      p->lbl[i] = small_label(it, ST_LBL[i], C_TEXT2);
    }
  }
  lv_obj_add_event_cb(s_box, on_click, LV_EVENT_CLICKED, nullptr);
  p->start_ms = p->phase_ms = p->last_ms = millis();
  set_phase_look();
  paint();
}

bool splash_active() { return s_p != nullptr; }

void splash_skip() {
  if (s_p && !s_p->closing) {
    s_p->closing = true;
    lv_timer_create(hide_cb, 1, nullptr);
  }
}

void splash_step(int pct) {
  if (!s_p) return;
  s_p->shown = LV_CLAMP(0, pct, 18);
  paint();
  lv_timer_handler();
}

void splash_tick() {
  Prog *p = s_p;
  if (!p || p->closing) return;
  uint32_t now = millis();
  if (p->in_setup) {   // erster Aufruf aus loop(): ab jetzt zaehlt der echte Stand
    p->in_setup = false;
    p->phase_ms = now;
  }
  if (now - p->last_ms < 30) return;
  p->last_ms = now;
  uint32_t age = now - p->phase_ms;
  bool next = false;
  switch (p->phase) {
#if PANEL_SATELLITE
    case 0:   // WLAN: verbunden, nicht eingerichtet (Einrichtungs-WLAN) oder nach 12 s weiter
      next = WiFi.status() == WL_CONNECTED || g_sat.wifi_ssid.isEmpty() || age > 12000;
      break;
    case 1:   // Hauptpanel meldet sich, ohne WLAN oder nach 10 s weiter
      next = rd_panel_seen() || WiFi.status() != WL_CONNECTED || age > 10000;
      break;
    case 2:   // Kacheln vom Hauptpanel da (oder kein Panel) – spaetestens nach 3 s
      next = age > 300 && (rd_count() > 0 || !rd_panel_seen() || age > 3000);
      break;
#else
    case 0:   // WLAN: verbunden, nicht eingerichtet (dann laeuft das Einrichtungs-WLAN) oder nach 12 s weiter
      next = net_connected() || g_settings.wifi_ssid.isEmpty() || age > 12000;
      break;
    case 1:   // MQTT: verbunden, nicht eingerichtet, ohne WLAN oder nach 8 s weiter
      next = z2m_connected() || !settings_mqtt_configured() || !net_connected() || age > 8000;
      break;
    case 2:   // Geraete: Zigbee2MQTT meldet sich (oder kein MQTT) – spaetestens nach 3 s
      next = age > 500 && (!z2m_connected() || z2m_bridge_online() || age > 3000);
      break;
#endif
    case 3:
      next = p->shown >= 99.5f;
      break;
    default:
      break;
  }
  if (p->phase < 4) {
    // Ziel: Ende des Abschnitts, wenn er erledigt ist; sonst langsam darauf zu kriechen (nie ganz erreichen)
    int end = PHASE_END[p->phase], start = p->phase ? PHASE_END[p->phase - 1] : 0;
    float creep = start + (end - start - 1) * (1.0f - 1.0f / (1.0f + age / 2500.0f));
    float goal = next || p->phase == 3 ? end : creep;
    float step = p->phase == 3 ? 1.6f : 2.5f;
    if (p->shown < goal) p->shown = LV_MIN(goal, p->shown + step);
    if (next && p->shown >= end - 0.01f) {
      p->phase++;
      p->phase_ms = now;
      if (p->phase == 4) p->done_ms = now;
      set_phase_look();
    }
    paint();
  }
  if ((p->phase >= 4 && now - p->done_ms > 500) || now - p->start_ms > MAX_MS) {
    p->closing = true;
    lv_timer_create(hide_cb, 1, nullptr);   // fertig: "Bereit" kurz zeigen, dann die Oberflaeche freigeben
  }
}
#endif
