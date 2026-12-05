// Hardware-Schicht (board.h) fuer das Freenove FNK0104B "ESP32-S3 2.8inch Display" mit Touch – BETA, ungetestet.
// ESP32-S3R8 (8 MB PSRAM, Octal), 16 MB Flash. Display ILI9341 240x320 (quer betrieben: 320x240) an SPI2: SCK 12,
// MOSI 11, MISO 13, CS 10, DC 46, Reset am EN; Hintergrundlicht GPIO 45 (High = an, PWM). Touch FT6336U an I2C
// (SDA 16, SCL 15, INT 17, RST 18, Adresse 0x38; derselbe Bus wie der Audio-Codec ES8311 an 0x18). Akku ueber Teiler
// 1:2 an GPIO 9. RGB-LED WS2812 an GPIO 42. microSD per SDMMC: sdcard.cpp.
// Pinbelegung aus den Freenove-Unterlagen (Schaltplan, Beispiele; Code dort CC BY-NC-SA) – eigene Umsetzung mit
// LovyanGFX wie board_crowpanel146.cpp. LVGL zeichnet in zwei kleine interne Puffer, LovyanGFX schiebt sie per DMA.
#include "board.h"
#include "app_config.h"

#if BOARD_FN28
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "esp_heap_caps.h"

#ifndef FN28_ROTATION
#define FN28_ROTATION 1   // quer (wie das CYD); 3 = um 180 Grad gedreht
#endif
#ifndef FN28_LCD_INVERT
#define FN28_LCD_INVERT 1   // Freenove-Einstellung TFT_INVERSION_ON
#endif
#ifndef FN28_TOUCH_ROT
#define FN28_TOUCH_ROT 2    // Touch um 180 Grad gegenueber dem Bild gedreht (am Geraet: links oben traf rechts unten, Victron-Beta #15)
#endif

static const int PIN_BL = 45, PIN_BAT = 9, PIN_RGB = 42;

namespace {
class Fn28 : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Touch_FT5x06 touch_;   // FT6336U spricht dasselbe Protokoll; Licht steuern wir selbst (LEDC)

 public:
  Fn28() {
    {
      auto c = bus_.config();
      c.spi_host = SPI2_HOST;
      c.spi_mode = 0;
      c.freq_write = 40000000;
      c.freq_read = 16000000;
      c.spi_3wire = false;
      c.use_lock = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 12;
      c.pin_mosi = 11;
      c.pin_miso = 13;
      c.pin_dc = 46;
      bus_.config(c);
      panel_.setBus(&bus_);
    }
    {
      auto c = panel_.config();
      c.pin_cs = 10;
      c.pin_rst = -1;
      c.pin_busy = -1;
      c.panel_width = 240;
      c.panel_height = 320;
      c.offset_rotation = 0;
      c.readable = true;
      c.invert = FN28_LCD_INVERT;
      c.rgb_order = false;
      c.dlen_16bit = false;
      c.bus_shared = false;
      panel_.config(c);
    }
    {
      auto c = touch_.config();
      c.i2c_port = 0;
      c.pin_sda = 16;
      c.pin_scl = 15;
      c.pin_int = 17;
      c.pin_rst = 18;
      c.i2c_addr = 0x38;
      c.freq = 400000;
      c.x_min = 0;
      c.x_max = 239;
      c.y_min = 0;
      c.y_max = 319;
      c.bus_shared = false;
      c.offset_rotation = FN28_TOUCH_ROT;
      touch_.config(c);
      panel_.setTouch(&touch_);
    }
    setPanel(&panel_);
  }
};
}  // namespace

static Fn28 s_lcd;
static lv_disp_draw_buf_t s_draw_buf;
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;
static bool s_touch_ok = false;
static char s_touch_info[40] = "kein Touch erkannt";

static uint8_t s_user_bl = 80;
static bool s_dimmed = false, s_swallow = false;
static BoardTouchHook s_hook = nullptr;
void board_set_touch_hook(BoardTouchHook h) { s_hook = h; }

// ---------------------------------------------------------------- Hintergrundlicht
static bool s_bl_init = false;
static void backlight_apply(uint8_t pct) {
  if (!s_bl_init) {
    s_bl_init = ledcAttach(PIN_BL, 5000, 8);
    if (!s_bl_init) log_e("Hintergrundlicht (GPIO %d) laesst sich nicht einrichten", PIN_BL);
  }
  ledcWrite(PIN_BL, (uint32_t)pct * 255 / 100);
}

void board_set_backlight(uint8_t pct) {
  if (pct > 100) pct = 100;
  if (pct < 3) pct = 3;
  s_user_bl = pct;
  if (!s_dimmed) backlight_apply(pct);
}
uint8_t board_backlight() { return s_user_bl; }
void board_dim(uint8_t pct) {
  s_dimmed = true;
  backlight_apply(pct);
}
void board_wake() {
  if (!s_dimmed) return;
  s_dimmed = false;
  backlight_apply(s_user_bl);
  lv_disp_trig_activity(nullptr);
}
bool board_is_dimmed() { return s_dimmed; }

// Akku (Stecker JP1) ueber Teiler 1:2 an GPIO 9. Ohne Akku liegt dort nur die Ladeschaltung bzw. nichts an.
float board_battery_voltage() {
  uint32_t mv = analogReadMilliVolts(PIN_BAT) * 2;
  return mv < 2500 || mv > 4500 ? -1.0f : mv / 1000.0f;
}
bool board_rtc_present() { return false; }
bool board_rtc_read(time_t &) { return false; }
void board_rtc_write(time_t) {}
bool board_touch_ok() { return s_touch_ok; }
void board_sd_select(bool) {}                  // SD am SDMMC, kein Chip-Select
const char *board_touch_info() { return s_touch_info; }
void *board_framebuffer() { return nullptr; }  // kein Bildspeicher (SPI-Display)
int board_knob_take() { return 0; }            // kein Drehknopf
int board_knob_button() { return 0; }
void board_ring_show(const uint32_t *, int) {}
void board_lcd_cmd(const char *) {}

// ---------------------------------------------------------------- LVGL
static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px) {
  uint32_t w = a->x2 - a->x1 + 1, h = a->y2 - a->y1 + 1;
  s_lcd.startWrite();
  s_lcd.setAddrWindow(a->x1, a->y1, w, h);
  s_lcd.writePixels((lgfx::rgb565_t *)px, w * h);
  s_lcd.endWrite();
  lv_disp_flush_ready(drv);
}

static void indev_read_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
  lgfx::touch_point_t tp;
  bool pressed = s_lcd.getTouch(&tp) > 0;
  int16_t x = tp.x, y = tp.y;
  if (s_hook && s_hook(pressed ? 1 : 0, &x, &y)) {
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }
  if (pressed && s_dimmed) {   // erste Beruehrung weckt nur auf
    board_wake();
    s_swallow = true;
  }
  if (s_swallow) {
    if (!pressed) s_swallow = false;
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }
  if (pressed) {
    s_touch_ok = true;
    data->point.x = constrain(x, 0, LCD_H_RES - 1);
    data->point.y = constrain(y, 0, LCD_V_RES - 1);
  }
  data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

bool board_init() {
  rgbLedWrite(PIN_RGB, 0, 0, 0);   // RGB-LED aus
  analogSetPinAttenuation(PIN_BAT, ADC_11db);
  if (!s_lcd.init()) {
    log_e("Display ILI9341 nicht gefunden");
    return false;
  }
  s_lcd.setRotation(FN28_ROTATION);
  s_lcd.fillScreen(TFT_BLACK);
  backlight_apply(s_user_bl);
  s_touch_ok = s_lcd.touch() != nullptr;
  snprintf(s_touch_info, sizeof(s_touch_info), "%s", s_touch_ok ? "FT6336U (I2C 0x38)" : "kein Touch erkannt");
  log_w("Freenove 2,8\": Display an, Licht %u %%, Touch %s", s_user_bl, s_touch_info);

  lv_init();
  size_t px = (size_t)LCD_H_RES * LVGL_BUF_LINES;
  lv_color_t *b1 = (lv_color_t *)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  lv_color_t *b2 = (lv_color_t *)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  if (!b1) return false;
  lv_disp_draw_buf_init(&s_draw_buf, b1, b2, px);
  lv_disp_drv_init(&s_disp_drv);
  s_disp_drv.hor_res = LCD_H_RES;
  s_disp_drv.ver_res = LCD_V_RES;
  s_disp_drv.flush_cb = flush_cb;
  s_disp_drv.draw_buf = &s_draw_buf;
  lv_disp_drv_register(&s_disp_drv);

  lv_indev_drv_init(&s_indev_drv);
  s_indev_drv.type = LV_INDEV_TYPE_POINTER;
  s_indev_drv.read_cb = indev_read_cb;
  s_indev_drv.long_press_time = 600;
  s_indev_drv.gesture_limit = 40;
  s_indev_drv.gesture_min_velocity = 3;
  lv_indev_drv_register(&s_indev_drv);
  log_i("Freenove 2,8\": Display %dx%d bereit", LCD_H_RES, LCD_V_RES);
  return true;
}
#endif
