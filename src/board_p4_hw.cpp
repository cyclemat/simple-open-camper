// Hardware-Schicht fuer ESP32-P4-Panels (board.h) – Display MIPI-DSI, Touch GT911, Hintergrundlicht (LEDC),
// WLAN/Bluetooth ueber den ESP32-C6 (esp-hosted, SDIO). Pins und Timings aus der Board-Tabelle (board_p4.h).
// Am ELECROW CrowPanel Advanced 7" V1.2 erprobt mit der Testfirmware src/p4test/ (2026-11-13).
// Das Waveshare-Panel (ESP32-S3) nutzt board.cpp.
#include "board.h"
#include "board_p4.h"

#if BOARD_P4
#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <algorithm>
#include "app_config.h"
#include "esp_chip_info.h"
#include "esp_heap_caps.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_ldo_regulator.h"
#include "esp_hosted_transport_config.h"
#if defined(P4_GSL3680) && P4_GSL3680 && __has_include("generated/gsl3680_fw.h")
#include "generated/gsl3680_fw.h"   // tools/fetch_gsl3680.py – nicht im Repository
#define HAVE_GSL3680_FW 1
#else
#define HAVE_GSL3680_FW 0
#endif
#include "hal/axi_icm_ll.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const P4BoardDef *B = nullptr;
static esp_lcd_panel_handle_t s_panel = nullptr;
static void *fb_raw();   // Bildspeicher in Panel-Lage (board_framebuffer: nur ungedreht)
static lv_disp_draw_buf_t s_draw_buf;
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;
static SemaphoreHandle_t s_i2c_mtx = nullptr;

static uint8_t s_gt_addr = 0;
static uint16_t s_gt_xmax = LCD_H_RES, s_gt_ymax = LCD_V_RES;
static char s_touch_info[48] = "kein Touch erkannt";

static uint8_t s_user_bl = 80;
static bool s_dimmed = false;
static bool s_swallow = false;
static bool s_bl_init = false;

static uint8_t s_tn = 0;
static int16_t s_tx[2], s_ty[2];
static BoardTouchHook s_hook = nullptr;
void board_set_touch_hook(BoardTouchHook h) { s_hook = h; }

namespace {
struct I2CLock {
  I2CLock() { xSemaphoreTakeRecursive(s_i2c_mtx, portMAX_DELAY); }
  ~I2CLock() { xSemaphoreGiveRecursive(s_i2c_mtx); }
};
}  // namespace

static bool gt_read(uint16_t reg, uint8_t *buf, size_t len) {
  I2CLock l;
  Wire.beginTransmission(s_gt_addr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(s_gt_addr, (uint8_t)len) != len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

static bool gt_write8(uint16_t reg, uint8_t val) {
  I2CLock l;
  Wire.beginTransmission(s_gt_addr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool i2c_probe(uint8_t addr) {
  I2CLock l;
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// Zusatzbausteine am freien I2C-Stecker (cbe.cpp: PCF8574, ADS1115)
bool board_i2c_probe(uint8_t addr) {
  if (!s_i2c_mtx) return false;
  return i2c_probe(addr);
}

bool board_i2c_write(uint8_t addr, const uint8_t *d, size_t n) {
  if (!s_i2c_mtx) return false;
  I2CLock l;
  Wire.beginTransmission(addr);
  Wire.write(d, n);
  return Wire.endTransmission() == 0;
}

bool board_i2c_read(uint8_t addr, int reg, uint8_t *buf, size_t n) {
  if (!s_i2c_mtx) return false;
  I2CLock l;
  if (reg >= 0) {
    Wire.beginTransmission(addr);
    Wire.write((uint8_t)reg);
    if (Wire.endTransmission(false) != 0) return false;
  }
  if (Wire.requestFrom(addr, (uint8_t)n) != n) return false;
  for (size_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// ---------------------------------------------------------------- Hilfs-Controller STC8H1K (CrowPanel Advanced 5")
// I2C 0x2F, je Register ein Byte: 0x18+n = Ausgang n (2 = Verstaerker, Low = an), 0x20 = Licht-PWM 0..100 %.
static const uint8_t STC8_ADDR = 0x2F, STC8_REG_AMP = 0x18 + 2, STC8_REG_BL = 0x20;

static bool stc8_write(uint8_t reg, uint8_t val) {
  if (!s_i2c_mtx) return false;
  I2CLock l;
  Wire.beginTransmission(STC8_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool stc8_read(uint8_t reg, uint8_t &val) {
  if (!s_i2c_mtx) return false;
  I2CLock l;
  Wire.beginTransmission(STC8_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;   // Repeated Start wie Elecrows i2c_master_write_read_device
  if (Wire.requestFrom(STC8_ADDR, (uint8_t)1) != 1) return false;
  val = Wire.read();
  return true;
}

// Akku am STC8: Register 0x00.. = Battery_info_t (u32 ADC-mV, u32 Akku-mV, u8 %, u8 Ladezustand, u8 LED), je Byte
// einzeln lesen (Elecrow: ein Block-Lesen scheitert mit der aktuellen STC8-Firmware). Akku-mV = Bytes 4..7, LSB zuerst.
static float stc8_battery() {
  uint32_t mv = 0;
  for (int i = 0; i < 4; i++) {
    uint8_t b;
    if (!stc8_read(4 + i, b)) return -1;
    mv |= (uint32_t)b << (8 * i);
  }
  return mv / 1000.0f;
}

bool p4_amp(bool on) {
  if (!p4_board().stc8) return false;
  if (!stc8_write(STC8_REG_AMP, on ? 0 : 1)) log_w("STC8: Verstärker nicht geschaltet");
  return true;
}

// ---------------------------------------------------------------- Hintergrundlicht (LEDC, 10 Bit)
static void backlight_apply(uint8_t pct) {
  if (B->stc8) {   // Licht ueber den STC8 (MT9201-Treiber), nicht ueber einen GPIO
    stc8_write(STC8_REG_BL, pct);
    return;
  }
  if (B->bl_pwm < 0) return;
  if (!s_bl_init) {
    ledcAttach(B->bl_pwm, B->bl_hz ? B->bl_hz : 30000, 10);
    s_bl_init = true;
  }
  uint32_t duty = (uint32_t)pct * 1023 / 100;
  ledcWrite(B->bl_pwm, B->bl_invert ? 1023 - duty : duty);   // Waveshare 4C: Low = hell
}

void board_set_backlight(uint8_t pct) {
  if (pct > 100) pct = 100;
  if (pct < 3) pct = 3;  // nie versehentlich ganz dunkel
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

// Akkuspannung: Das Elecrow-Board misst den Akku nur am STC8H1K08 (Firmware unveroeffentlicht, Anfrage bei Elecrow
// offen). Selbst nachruesten: Spannungsteiler 2 x 100 kOhm vom Akku-Plus an GPIO 49 (J7, ADC2 Kanal 0), Mitte an den
// Pin, unten an GND. Ohne Teiler liest der offene Pin Unsinn -> nur stabile, plausible Werte gelten (3x hintereinander).
#ifndef P4_VBAT_GPIO
#define P4_VBAT_GPIO 49     // -1 = keine Akkumessung
#endif
#ifndef P4_VBAT_DIV
#define P4_VBAT_DIV 2.0f    // Teilerverhaeltnis (2 x 100 kOhm)
#endif
float board_battery_voltage() {
  if (p4_board().stc8) {   // 5": der STC8 misst den Akku (Spannungsteiler an seinem ADC), Akku an J3
    static uint8_t good = 0;
    float v = stc8_battery();
    bool ok = v > 2.8f && v < 4.5f;   // ohne Akku oder unplausibel = nicht anzeigen
    good = ok ? (good < 3 ? good + 1 : 3) : 0;
    return good >= 3 ? v : -1;
  }
#if P4_VBAT_GPIO >= 0
  if (p4_board().no_vbat) return -1;   // GPIO 49 ist auf diesem Board anders belegt (5": SDIO zum Funkchip)
  static bool init = false;
  static uint8_t good = 0;
  if (!init) {
    init = true;
    // erst einmal lesen (richtet den Pin als ADC ein), dann daempfen – andersrum meldet Arduino "Pin is not configured
    // as analog channel" und die Einstellung greift nicht
    (void)analogReadMilliVolts(P4_VBAT_GPIO);
    analogSetPinAttenuation(P4_VBAT_GPIO, ADC_11db);   // bis ~3,1 V am Pin (4,2 V Akku -> 2,1 V)
  }
  uint32_t mn = UINT32_MAX, mx = 0, sum = 0;
  for (int i = 0; i < 8; i++) {
    uint32_t mv = analogReadMilliVolts(P4_VBAT_GPIO);
    sum += mv;
    mn = std::min(mn, mv);
    mx = std::max(mx, mv);
  }
  float v = sum / 8 / 1000.0f * P4_VBAT_DIV;
  bool ok = mx - mn < 120 && v > 2.8f && v < 4.5f;   // unruhig oder unplausibel = nicht angeschlossen
  good = ok ? (good < 3 ? good + 1 : 3) : 0;
  return good >= 3 ? v : -1;
#else
  return -1;
#endif
}

// ---------------------------------------------------------------- Uhrenchip PCF85063 (falls bestueckt)
static const uint8_t RTC_ADDR = 0x51;
static bool s_rtc_ok = false;

static uint8_t bcd(uint8_t v) { return (v / 10) << 4 | (v % 10); }
static uint8_t unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

static void rtc_probe() {
  I2CLock l;
  char found[96] = "";
  for (uint8_t a = 0x08; a < 0x78; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0 && strlen(found) < sizeof(found) - 6) snprintf(found + strlen(found), 6, " 0x%02X", a);
  }
  log_i("I2C-Geräte:%s", found[0] ? found : " keine");
  Wire.beginTransmission(RTC_ADDR);
  s_rtc_ok = Wire.endTransmission() == 0;
  log_i("Uhrenchip (0x51): %s", s_rtc_ok ? "gefunden" : "nicht bestückt");
}

bool board_rtc_present() { return s_rtc_ok; }

bool board_rtc_read(time_t &utc) {
  if (!s_rtc_ok) return false;
  uint8_t r[7];
  {
    I2CLock l;
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(0x04);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(RTC_ADDR, (uint8_t)7) != 7) return false;
    for (auto &b : r) b = Wire.read();
  }
  if (r[0] & 0x80) return false;
  int mon = unbcd(r[5] & 0x1F) - 1, mday = unbcd(r[3] & 0x3F), y = unbcd(r[6]) + 2000;
  if (mon < 0 || mon > 11 || mday < 1) return false;
  static const int DB[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  long days = (y - 1970) * 365L + ((y - 1969) / 4) - ((y - 1901) / 100) + ((y - 1601) / 400) + DB[mon] + mday - 1;
  if (mon > 1 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) days++;
  utc = days * 86400L + unbcd(r[2] & 0x3F) * 3600L + unbcd(r[1] & 0x7F) * 60L + unbcd(r[0] & 0x7F);
  return utc > 1700000000;
}

void board_rtc_write(time_t utc) {
  if (!s_rtc_ok) return;
  struct tm tm;
  gmtime_r(&utc, &tm);
  I2CLock l;
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  Wire.write(bcd(tm.tm_sec));
  Wire.write(bcd(tm.tm_min));
  Wire.write(bcd(tm.tm_hour));
  Wire.write(bcd(tm.tm_mday));
  Wire.write(tm.tm_wday);
  Wire.write(bcd(tm.tm_mon + 1));
  Wire.write(bcd(tm.tm_year % 100));
  Wire.endTransmission();
}

// ---------------------------------------------------------------- Touch GT911
static bool gsl_init();
static bool gsl_touch_read(int16_t *x, int16_t *y);
static constexpr uint8_t GSL_ADDR_FWD = 0x40;
static void touch_init() {
  if (B->touch == P4_TOUCH_GSL3680) {
    if (gsl_init()) s_gt_addr = GSL_ADDR_FWD;
    log_i("Touch: %s", s_touch_info);
    return;
  }
  if (B->touch_rst >= 0 && B->touch_int >= 0) {   // Reset mit INT = Low -> Adresse 0x5D
    pinMode(B->touch_int, OUTPUT);
    pinMode(B->touch_rst, OUTPUT);
    digitalWrite(B->touch_int, LOW);
    digitalWrite(B->touch_rst, LOW);
    delay(20);
    digitalWrite(B->touch_rst, HIGH);
    delay(10);
    pinMode(B->touch_int, INPUT);
    delay(60);
  }
  if (i2c_probe(0x5D)) s_gt_addr = 0x5D;
  else if (i2c_probe(0x14)) s_gt_addr = 0x14;
  if (!s_gt_addr) {
    log_e("GT911 nicht gefunden");
    return;
  }
  uint8_t id[4] = {0}, res[4] = {0};
  // Vorgabe = Panel-Aufloesung (wichtig fuer gedrehte Panels, falls die GT911-Konfig nicht gelesen werden kann)
  s_gt_xmax = B->h_res;
  s_gt_ymax = B->v_res;
  gt_read(0x8140, id, 4);
  if (gt_read(0x8048, res, 4)) {
    uint16_t xm = res[0] | (res[1] << 8), ym = res[2] | (res[3] << 8);
    if (xm > 100 && ym > 100) {
      s_gt_xmax = xm;
      s_gt_ymax = ym;
    }
  }
  snprintf(s_touch_info, sizeof(s_touch_info), "GT%c%c%c%c @0x%02X, %ux%u", id[0] ? id[0] : '?', id[1], id[2],
           id[3] ? id[3] : ' ', s_gt_addr, s_gt_xmax, s_gt_ymax);
  log_i("Touch: %s", s_touch_info);
}

// ---------------------------------------------------------------- Touch GSL3680 (Guition JC8012P4A1)
// Ablauf nach dem Treiber guition/esp_lcd_touch_gsl3680 0.1.0 (MIT, Copyright (c) 2026 esp_lcd_touch_gsl3680
// contributors – Lizenztext siehe JC1060P470 in board_p4_boards.cpp, gleicher MIT-Wortlaut), eigene Umsetzung mit Wire:
// Reset, Register 0x88/0xE4/0xE0/0xBC, Firmware-Tabelle in Seiten (Register 0xF0 = Seite, sonst 4 Byte je Adresse),
// Start, Pruefung 0xB0 = 5A 5A 5A 5A. Daten: Register 0x80, Byte 0 = Anzahl, je Punkt 4 Byte ab Byte 4
// (Y 12 Bit, X 12 Bit; obere 4 Bit von Y gesetzt = Taste, kein Punkt). Rohbereich und Faktoren der Guition-Firmware:
// X 26*64 (Faktor 4113/4096), Y 14*64 (4119/4096, Versatz 2) -> Panel 800 breit, 1280 hoch.
static constexpr uint8_t GSL_ADDR = 0x40;
static bool gsl_w(uint8_t reg, const uint8_t *d, size_t n) {
  I2CLock l;
  Wire.beginTransmission(GSL_ADDR);
  Wire.write(reg);
  Wire.write(d, n);
  return Wire.endTransmission() == 0;
}
static bool gsl_w8(uint8_t reg, uint8_t v) { return gsl_w(reg, &v, 1); }
static bool gsl_r(uint8_t reg, uint8_t *buf, size_t len) {
  I2CLock l;
  Wire.beginTransmission(GSL_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(GSL_ADDR, (uint8_t)len) != len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}
[[maybe_unused]] static bool gsl_regs_reset() {
  static const uint8_t z[4] = {0, 0, 0, 0};
  bool ok = gsl_w8(0xE0, 0x88);
  delay(10);
  ok &= gsl_w8(0xE4, 0x04);
  delay(10);
  ok &= gsl_w(0xBC, z, 4);
  delay(10);
  return ok;
}
static bool gsl_init() {
#if HAVE_GSL3680_FW
  if (B->touch_rst >= 0) {
    pinMode(B->touch_rst, OUTPUT);
    digitalWrite(B->touch_rst, LOW);
    delay(20);
    digitalWrite(B->touch_rst, HIGH);
    delay(20);
  }
  if (B->touch_int >= 0) pinMode(B->touch_int, INPUT);
  if (!i2c_probe(GSL_ADDR)) {
    snprintf(s_touch_info, sizeof(s_touch_info), "GSL3680 nicht gefunden");
    return false;
  }
  bool ok = gsl_w8(0x88, 0x01);
  delay(5);
  ok &= gsl_w8(0xE4, 0x04);
  delay(5);
  ok &= gsl_w8(0xE0, 0x00);
  delay(20);
  ok &= gsl_regs_reset();
  for (size_t i = 0; ok && i < GSL3680_FW_N; i++) {
    uint32_t v = GSL3680_FW_VAL[i];
    uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
    ok = gsl_w(GSL3680_FW_OFS[i], b, GSL3680_FW_OFS[i] == 0xF0 ? 1 : 4);
  }
  ok = ok && gsl_w8(0xE0, 0x00);
  delay(10);
  ok = ok && gsl_regs_reset() && gsl_w8(0xE0, 0x00);
  delay(40);
  uint8_t st[4] = {0};
  ok = ok && gsl_r(0xB0, st, 4) && st[0] == 0x5A && st[1] == 0x5A && st[2] == 0x5A && st[3] == 0x5A;
  snprintf(s_touch_info, sizeof(s_touch_info), ok ? "GSL3680 @0x40" : "GSL3680: Firmware laedt nicht");
  return ok;
#else
  snprintf(s_touch_info, sizeof(s_touch_info), "GSL3680: Tabelle fehlt im Build");
  return false;
#endif
}
static uint16_t gsl_scale(int32_t raw, uint32_t gain, uint32_t range, uint16_t extent) {
  if (raw < 0) raw = 0;
  uint32_t p = (((uint32_t)raw * gain + 2048) / 4096) * extent / range;
  return p >= extent ? extent - 1 : p;
}
// Panel-Koordinate (B->h_res x B->v_res, hochkant) -> Oberflaeche (LCD_H_RES x LCD_V_RES), passend zu flush_cb
static void rot_point(int32_t px, int32_t py, int16_t *x, int16_t *y) {
  if (B->rot == 90) {
    *x = py;
    *y = B->h_res - 1 - px;
  } else if (B->rot == 270) {
    *x = B->v_res - 1 - py;
    *y = px;
  } else {
    *x = px;
    *y = py;
  }
}
static bool gsl_touch_read(int16_t *x, int16_t *y) {
  static bool last = false;
  static int16_t lx = 0, ly = 0;
  uint8_t p[12];   // Anzahl + bis zu 2 Punkte
  s_tn = 0;
  bool pressed = false;
  if (gsl_r(0x80, p, sizeof(p)) && p[0] > 0 && p[0] <= 10) {
    uint8_t k = p[0] > 2 ? 2 : p[0];
    for (uint8_t i = 0; i < k; i++) {
      const uint8_t *q = p + 4 + 4 * i;
      if (q[1] & 0xF0) continue;
      int32_t ry = q[0] | ((q[1] & 0x0F) << 8), rx = q[2] | ((q[3] & 0x0F) << 8);
      int32_t px = gsl_scale(ry - 2, 4119, 14 * 64, B->h_res), py = gsl_scale(rx, 4113, 26 * 64, B->v_res);
      if (B->touch_swap) {
        int32_t t = px * B->v_res / B->h_res;
        px = py * B->h_res / B->v_res;
        py = t;
      }
      if (B->touch_mx) px = B->h_res - 1 - px;
      if (B->touch_my) py = B->v_res - 1 - py;
      rot_point(px, py, &s_tx[s_tn], &s_ty[s_tn]);
      s_tn++;
    }
    if (s_tn) {
      lx = s_tx[0];
      ly = s_ty[0];
      pressed = true;
    }
  }
  last = pressed;
  *x = lx;
  *y = ly;
  return last;
}

void board_sd_select(bool) {}   // SD-Karte haengt am P4 direkt am SDMMC (kein Chip-Select)
bool board_touch_ok() { return s_gt_addr != 0; }
const char *board_touch_info() { return s_touch_info; }

static bool touch_read(int16_t *x, int16_t *y) {
  if (!s_gt_addr) return false;
  if (B->touch == P4_TOUCH_GSL3680) return gsl_touch_read(x, y);
  uint8_t st = 0;
  if (!gt_read(0x814E, &st, 1)) return false;
  static bool last_pressed = false;
  static int16_t lx = 0, ly = 0;
  if (!(st & 0x80)) {
    if (last_pressed) {
      *x = lx;
      *y = ly;
    }
    return last_pressed;
  }
  uint8_t n = st & 0x0F;
  bool pressed = false;
  s_tn = 0;
  if (n > 0 && n <= 5) {
    uint8_t k = n > 2 ? 2 : n;
    uint8_t p[16];
    if (gt_read(0x814F, p, k * 8)) {
      for (uint8_t i = 0; i < k; i++) {
        const uint8_t *q = p + i * 8;
        // Rohwerte liegen in Panel-Ausrichtung (0..s_gt_xmax/ymax) -> erst auf Panel-Pixel, dann (bei rot=90/270)
        // mit rot_point auf die Oberflaeche abbilden. Bei rot=0 ist B->h_res==LCD_H_RES und rot_point die Identitaet,
        // also unveraendert gegenueber vorher.
        int32_t px = (int32_t)(q[1] | (q[2] << 8)) * B->h_res / s_gt_xmax;
        int32_t py = (int32_t)(q[3] | (q[4] << 8)) * B->v_res / s_gt_ymax;
        px = constrain(px, 0, B->h_res - 1);
        py = constrain(py, 0, B->v_res - 1);
        if (B->touch_mx) px = B->h_res - 1 - px;   // z. B. Guition JC1060P470 V1, gelbe Platine
        if (B->touch_my) py = B->v_res - 1 - py;
        rot_point(px, py, &s_tx[i], &s_ty[i]);
      }
      s_tn = k;
      lx = s_tx[0];
      ly = s_ty[0];
      pressed = true;
    }
  }
  gt_write8(0x814E, 0);
  last_pressed = pressed;
  *x = lx;
  *y = ly;
  return pressed;
}

static void indev_read_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
  int16_t x, y;
  bool pressed = touch_read(&x, &y);
  if (s_hook && s_hook(pressed ? s_tn : 0, s_tx, s_ty)) {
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
  data->point.x = x;
  data->point.y = y;
  data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// ---------------------------------------------------------------- Display MIPI-DSI
static bool ldo_on(int chan, int mv) {
  if (chan < 0) return true;
  static esp_ldo_channel_handle_t h[2] = {nullptr, nullptr};
  static int n = 0;
  if (n >= 2) return false;
  esp_ldo_channel_config_t c = {};
  c.chan_id = chan;
  c.voltage_mv = mv;
  esp_err_t e = esp_ldo_acquire_channel(&c, &h[n++]);
  if (e != ESP_OK) log_e("LDO%d %d mV: %s", chan, mv, esp_err_to_name(e));
  return e == ESP_OK;
}

static void dcs(esp_lcd_panel_io_handle_t io, uint8_t cmd, uint8_t v) { esp_lcd_panel_io_tx_param(io, cmd, &v, 1); }

// JD9365, rundes 4"-Display 720x720 (Waveshare ESP32-P4-WIFI6-Touch-LCD-4C): Herstellersequenz aus der Waveshare-BSP
// waveshare/esp32_p4_wifi6_touch_lcd_xc 3.0.1, lcd_init_cmds[] Zweig "#else" (720x720 4 inch).
// Copyright Waveshare / Espressif, Apache License 2.0 (http://www.apache.org/licenses/LICENSE-2.0) – nur als Tabelle
// {Befehl, Wert} umgeschrieben (alle Befehle haben genau ein Byte), Pausen wie im Original nach 0x11/0x29.
static const uint8_t JD9365_4C_INIT[][2] = {
    {0xE0, 0x00}, {0xE1, 0x93}, {0xE2, 0x65}, {0xE3, 0xF8}, {0x80, 0x01},
    {0xE0, 0x01}, {0x00, 0x00}, {0x01, 0x41}, {0x03, 0x10}, {0x04, 0x44}, {0x17, 0x00}, {0x18, 0xD0}, {0x19, 0x00},
    {0x1A, 0x00}, {0x1B, 0xD0}, {0x1C, 0x00}, {0x24, 0xFE}, {0x35, 0x26}, {0x37, 0x09}, {0x38, 0x04}, {0x39, 0x08},
    {0x3A, 0x0A}, {0x3C, 0x78}, {0x3D, 0xFF}, {0x3E, 0xFF}, {0x3F, 0xFF}, {0x40, 0x04}, {0x41, 0x64}, {0x42, 0xC7},
    {0x43, 0x18}, {0x44, 0x0B}, {0x45, 0x14}, {0x55, 0x02}, {0x57, 0x49}, {0x59, 0x0A}, {0x5A, 0x1B}, {0x5B, 0x19},
    {0x5D, 0x7F}, {0x5E, 0x56}, {0x5F, 0x43}, {0x60, 0x37}, {0x61, 0x33}, {0x62, 0x25}, {0x63, 0x2A}, {0x64, 0x16},
    {0x65, 0x30}, {0x66, 0x2F}, {0x67, 0x32}, {0x68, 0x53}, {0x69, 0x43}, {0x6A, 0x4C}, {0x6B, 0x40}, {0x6C, 0x3D},
    {0x6D, 0x31}, {0x6E, 0x20}, {0x6F, 0x0F}, {0x70, 0x7F}, {0x71, 0x56}, {0x72, 0x43}, {0x73, 0x37}, {0x74, 0x33},
    {0x75, 0x25}, {0x76, 0x2A}, {0x77, 0x16}, {0x78, 0x30}, {0x79, 0x2F}, {0x7A, 0x32}, {0x7B, 0x53}, {0x7C, 0x43},
    {0x7D, 0x4C}, {0x7E, 0x40}, {0x7F, 0x3D}, {0x80, 0x31}, {0x81, 0x20}, {0x82, 0x0F},
    {0xE0, 0x02}, {0x00, 0x5F}, {0x01, 0x5F}, {0x02, 0x5E}, {0x03, 0x5E}, {0x04, 0x50}, {0x05, 0x48}, {0x06, 0x48},
    {0x07, 0x4A}, {0x08, 0x4A}, {0x09, 0x44}, {0x0A, 0x44}, {0x0B, 0x46}, {0x0C, 0x46}, {0x0D, 0x5F}, {0x0E, 0x5F},
    {0x0F, 0x57}, {0x10, 0x57}, {0x11, 0x77}, {0x12, 0x77}, {0x13, 0x40}, {0x14, 0x42}, {0x15, 0x5F}, {0x16, 0x5F},
    {0x17, 0x5F}, {0x18, 0x5E}, {0x19, 0x5E}, {0x1A, 0x50}, {0x1B, 0x49}, {0x1C, 0x49}, {0x1D, 0x4B}, {0x1E, 0x4B},
    {0x1F, 0x45}, {0x20, 0x45}, {0x21, 0x47}, {0x22, 0x47}, {0x23, 0x5F}, {0x24, 0x5F}, {0x25, 0x57}, {0x26, 0x57},
    {0x27, 0x77}, {0x28, 0x77}, {0x29, 0x41}, {0x2A, 0x43}, {0x2B, 0x5F}, {0x2C, 0x1E}, {0x2D, 0x1E}, {0x2E, 0x1F},
    {0x2F, 0x1F}, {0x30, 0x10}, {0x31, 0x07}, {0x32, 0x07}, {0x33, 0x05}, {0x34, 0x05}, {0x35, 0x0B}, {0x36, 0x0B},
    {0x37, 0x09}, {0x38, 0x09}, {0x39, 0x1F}, {0x3A, 0x1F}, {0x3B, 0x17}, {0x3C, 0x17}, {0x3D, 0x17}, {0x3E, 0x17},
    {0x3F, 0x03}, {0x40, 0x01}, {0x41, 0x1F}, {0x42, 0x1E}, {0x43, 0x1E}, {0x44, 0x1F}, {0x45, 0x1F}, {0x46, 0x10},
    {0x47, 0x06}, {0x48, 0x06}, {0x49, 0x04}, {0x4A, 0x04}, {0x4B, 0x0A}, {0x4C, 0x0A}, {0x4D, 0x08}, {0x4E, 0x08},
    {0x4F, 0x1F}, {0x50, 0x1F}, {0x51, 0x17}, {0x52, 0x17}, {0x53, 0x17}, {0x54, 0x17}, {0x55, 0x02}, {0x56, 0x00},
    {0x57, 0x1F},
    {0xE0, 0x02}, {0x58, 0x40}, {0x59, 0x00}, {0x5A, 0x00}, {0x5B, 0x30}, {0x5C, 0x01}, {0x5D, 0x30}, {0x5E, 0x01},
    {0x5F, 0x02}, {0x60, 0x30}, {0x61, 0x03}, {0x62, 0x04}, {0x63, 0x04}, {0x64, 0xA6}, {0x65, 0x43}, {0x66, 0x30},
    {0x67, 0x73}, {0x68, 0x05}, {0x69, 0x04}, {0x6A, 0x7F}, {0x6B, 0x08}, {0x6C, 0x00}, {0x6D, 0x04}, {0x6E, 0x04},
    {0x6F, 0x88}, {0x75, 0xD9}, {0x76, 0x00}, {0x77, 0x33}, {0x78, 0x43},
    {0xE0, 0x00},
};

static void dcs_seq(esp_lcd_panel_io_handle_t io, const uint8_t *s, size_t len);

static void jd9365_init(esp_lcd_panel_io_handle_t io) {
  // wie esp_lcd_jd9365 (Espressif): Seite 0, Ausrichtung, Farbformat RGB565 – dann die Herstellersequenz
  // (aus dem Board-Eintrag, sonst die des Waveshare 4C)
  dcs(io, 0xE0, 0x00);
  dcs(io, 0x36, 0x00);
  dcs(io, 0x3A, 0x55);
  if (B->init) {
    dcs_seq(io, B->init, B->init_len);
    dcs(io, 0xE0, 0x00);
    dcs(io, 0x3A, 0x55);
  } else {
    for (const auto &c : JD9365_4C_INIT) dcs(io, c[0], c[1]);
  }
  dcs(io, 0x11, 0x00);   // Sleep Out
  delay(120);
  dcs(io, 0x29, 0x00);   // Display On
  delay(20);
  dcs(io, 0x35, 0x00);   // Tearing Effect an
}

// Herstellersequenz aus der Board-Tabelle: {Befehl, Anzahl n, n Datenbytes} hintereinander
static void dcs_seq(esp_lcd_panel_io_handle_t io, const uint8_t *s, size_t len) {
  for (size_t i = 0; i + 1 < len;) {
    uint8_t n = s[i + 1];
    if (i + 2 + n > len) break;
    esp_lcd_panel_io_tx_param(io, s[i], n ? s + i + 2 : nullptr, n);
    i += 2 + n;
  }
}

// JD9165 (Guition JC1060P470): Herstellersequenz endet auf Seite 0 – dann Farbformat RGB565, Sleep Out, Display On
static void jd9165_init(esp_lcd_panel_io_handle_t io) {
  if (B->init) dcs_seq(io, B->init, B->init_len);
  dcs(io, 0x30, 0x00);   // Seite 0
  dcs(io, 0x3A, 0x55);   // RGB565
  esp_lcd_panel_io_tx_param(io, 0x11, nullptr, 0);   // Sleep Out
  delay(120);
  esp_lcd_panel_io_tx_param(io, 0x29, nullptr, 0);   // Display On
  delay(20);
}

// SDIO-Takt zum C6 je Board: Das Arduino-Geruest (esp32-hal-hosted.c) uebergibt die Vorgabe aus dem Framework
// (40 MHz); manche Boards (Guition JC1060P470) laufen nur langsamer stabil. Umgeleitet per -Wl,--wrap.
extern "C" esp_hosted_transport_err_t __real_esp_hosted_sdio_set_config(struct esp_hosted_sdio_config *c);
extern "C" esp_hosted_transport_err_t __wrap_esp_hosted_sdio_set_config(struct esp_hosted_sdio_config *c) {
  const P4BoardDef &b = p4_board();
  if (c && b.c6_sdio_khz) {
    c->clock_freq_khz = b.c6_sdio_khz;
    log_i("C6: SDIO %u kHz", (unsigned)b.c6_sdio_khz);
  }
  return __real_esp_hosted_sdio_set_config(c);
}

// DMA2D hat den Ausschnitt in den Bildspeicher kopiert -> LVGL darf den Zeichenpuffer wieder benutzen
static bool IRAM_ATTR on_trans_done(esp_lcd_panel_handle_t, esp_lcd_dpi_panel_event_data_t *, void *) {
  lv_disp_flush_ready(&s_disp_drv);
  return false;
}

// ---------------------------------------------------------------- Display paralleles RGB (CrowPanel Advanced 5")
static bool IRAM_ATTR on_rgb_trans_done(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
  lv_disp_flush_ready(&s_disp_drv);
  return false;
}

static bool lcd_init_rgb() {
  const P4RgbDef &r = *B->rgb;
  esp_lcd_rgb_panel_config_t cfg;
  memset(&cfg, 0, sizeof(cfg));
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = (uint32_t)(B->dpi_mhz * 1000000.0f);
  cfg.timings.h_res = B->h_res;
  cfg.timings.v_res = B->v_res;
  cfg.timings.hsync_pulse_width = B->hpw;
  cfg.timings.hsync_back_porch = B->hbp;
  cfg.timings.hsync_front_porch = B->hfp;
  cfg.timings.vsync_pulse_width = B->vpw;
  cfg.timings.vsync_back_porch = B->vbp;
  cfg.timings.vsync_front_porch = B->vfp;
  cfg.timings.flags.pclk_active_neg = r.pclk_neg;
  cfg.timings.flags.pclk_idle_high = r.pclk_idle_high;
  cfg.data_width = 16;
  cfg.num_fbs = 1;              // ein Bildspeicher im PSRAM (800x480x2 = 750 KB), LVGL zeichnet Ausschnitte hinein
  cfg.bounce_buffer_size_px = 0;
  cfg.dma_burst_size = 64;
  cfg.hsync_gpio_num = r.hsync;
  cfg.vsync_gpio_num = r.vsync;
  cfg.de_gpio_num = r.de;
  cfg.pclk_gpio_num = r.pclk;
  cfg.disp_gpio_num = -1;
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = r.data[i];
  cfg.flags.fb_in_psram = 1;
  esp_err_t e = esp_lcd_new_rgb_panel(&cfg, &s_panel);
  if (e != ESP_OK) {
    log_e("RGB-Panel: %s", esp_err_to_name(e));
    s_panel = nullptr;
    return false;
  }
  esp_lcd_panel_reset(s_panel);
  esp_lcd_panel_init(s_panel);
  void *fb = fb_raw();
  if (fb) memset(fb, 0, (size_t)B->h_res * B->v_res * 2);   // schwarz, bevor das Licht angeht
  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_color_trans_done = on_rgb_trans_done;   // Zeichenpuffer kopiert -> LVGL darf ihn wieder benutzen
  esp_lcd_rgb_panel_register_event_callbacks(s_panel, &cbs, nullptr);
  log_i("Display %dx%d RGB, %.1f MHz", B->h_res, B->v_res, B->dpi_mhz);
  return true;
}

static bool lcd_init() {
  if (B->lcd == P4_LCD_RGB) return B->rgb && lcd_init_rgb();
  ldo_on(B->ldo_mipi_chan, B->ldo_mipi_mv);
  ldo_on(B->ldo_aux_chan, B->ldo_aux_mv);

  esp_chip_info_t ci;
  esp_chip_info(&ci);
  esp_lcd_dsi_bus_config_t bc = {};
  bc.bus_id = 0;
  bc.num_data_lanes = B->dsi_lanes;
  // Chip-Revision < 3: PHY-Takt nur aus PLL_F20M; XTAL (Standard ab IDF 5.5) bricht mit assert ab
  bc.phy_clk_src = ci.revision < 300 ? MIPI_DSI_PHY_PLLREF_CLK_SRC_DEFAULT_LEGACY : MIPI_DSI_PHY_PLLREF_CLK_SRC_DEFAULT;
  bc.lane_bit_rate_mbps = B->dsi_mbps;
  esp_lcd_dsi_bus_handle_t bus = nullptr;
  esp_err_t e = esp_lcd_new_dsi_bus(&bc, &bus);
  if (e != ESP_OK) {
    log_e("DSI-Bus: %s", esp_err_to_name(e));
    return false;
  }
  esp_lcd_dbi_io_config_t ic = {};
  ic.lcd_cmd_bits = 8;
  ic.lcd_param_bits = 8;
  esp_lcd_panel_io_handle_t io = nullptr;
  if (esp_lcd_new_panel_io_dbi(bus, &ic, &io) != ESP_OK) return false;

  if (B->lcd_rst >= 0) {
    pinMode(B->lcd_rst, OUTPUT);
    digitalWrite(B->lcd_rst, LOW);
    delay(10);
    digitalWrite(B->lcd_rst, HIGH);
    delay(B->lcd == P4_LCD_JD9365 || B->lcd == P4_LCD_JD9165 ? 120 : 20);   // JD9365/JD9165: 120 ms nach dem Reset
  }

  esp_lcd_dpi_panel_config_t pc = {};
  pc.dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT;
  pc.dpi_clock_freq_mhz = B->dpi_mhz;
  pc.in_color_format = LCD_COLOR_FMT_RGB565;
  pc.num_fbs = 1;
  pc.video_timing.h_size = B->h_res;
  pc.video_timing.v_size = B->v_res;
  pc.video_timing.hsync_pulse_width = B->hpw;
  pc.video_timing.hsync_back_porch = B->hbp;
  pc.video_timing.hsync_front_porch = B->hfp;
  pc.video_timing.vsync_pulse_width = B->vpw;
  pc.video_timing.vsync_back_porch = B->vbp;
  pc.video_timing.vsync_front_porch = B->vfp;
  pc.flags.use_dma2d = 1;   // Zeichenpuffer per DMA2D in den Bildspeicher kopieren (CPU frei)
  e = esp_lcd_new_panel_dpi(bus, &pc, &s_panel);
  if (e != ESP_OK) {
    log_e("DPI-Panel: %s", esp_err_to_name(e));
    return false;
  }
  // Speicherbus: Der DSI-Bildnachschub (DW-GDMA, liest den Bildspeicher aus dem PSRAM) bekommt den hoechsten
  // Lese-Vorrang. Ab Werk sind alle gleich (0) – teilen sich CPU/Cache, DMA2D und WLAN-/BT-Puffer (PSRAM) den Bus,
  // kommt der Nachschub zu spaet: "lcd.dsi: can't fetch data from external memory fast enough, underrun happens",
  // Bild blau, danach Neustart per LP-Watchdog (CrowPanel 7", 2026-12-03). Espressif empfiehlt dafuer die AXI-ICM-QoS.
  axi_icm_ll_set_dw_gdma_qos_arbiter_prio(0, 0, 15);
  axi_icm_ll_set_dw_gdma_qos_arbiter_prio(1, 0, 15);
  if (B->lcd == P4_LCD_EK79007) {   // wie esp_lcd_ek79007 von Espressif: Lanes, Gamma, Sleep Out
    dcs(io, 0xB2, B->dsi_lanes == 4 ? 0x00 : 0x10);
    static const uint8_t GAMMA[7] = {0x8B, 0x78, 0x84, 0x88, 0xA8, 0xE3, 0x88};
    for (int i = 0; i < 7; i++) dcs(io, 0x80 + i, GAMMA[i]);
    esp_lcd_panel_io_tx_param(io, 0x11, nullptr, 0);
    delay(120);
  } else if (B->lcd == P4_LCD_JD9365) {
    jd9365_init(io);
  } else if (B->lcd == P4_LCD_JD9165) {
    jd9165_init(io);
  }
  if (esp_lcd_panel_init(s_panel) != ESP_OK) return false;
  void *fb = fb_raw();
  if (fb) memset(fb, 0, (size_t)B->h_res * B->v_res * 2);   // schwarz, bevor das Licht angeht
  esp_lcd_dpi_panel_event_callbacks_t cbs = {};
  cbs.on_color_trans_done = on_trans_done;
  esp_lcd_dpi_panel_register_event_callbacks(s_panel, &cbs, nullptr);
  log_i("Display %dx%d MIPI-DSI %d Lanes, %.1f MHz", B->h_res, B->v_res, B->dsi_lanes, B->dpi_mhz);
  return true;
}

void *board_framebuffer() { return B && B->rot ? nullptr : fb_raw(); }
#if UI_PORTRAIT
void *board_framebuffer_rot(int *pw, int *ph, int *rot) {
  if (!B) return nullptr;
  *pw = B->h_res;
  *ph = B->v_res;
  *rot = B->rot;
  return fb_raw();
}
#endif

static void *fb_raw() {
  void *fb = nullptr;
  if (!s_panel) return nullptr;
  if (B->lcd == P4_LCD_RGB) esp_lcd_rgb_panel_get_frame_buffer(s_panel, 1, &fb);
  else esp_lcd_dpi_panel_get_frame_buffer(s_panel, 1, &fb);
  return fb;
}

// Gedrehte Panels (B->rot): Ausschnitt in s_rot drehen, dann wie sonst per DMA2D in den Bildspeicher. s_rot ist bis
// zum on_trans_done belegt – LVGL ruft flush_cb erst wieder, wenn der vorige Ausschnitt fertig gemeldet ist.
static uint16_t *s_rot = nullptr;
static void flush_rot(const lv_area_t *a, const uint16_t *src) {
  int w = a->x2 - a->x1 + 1, h = a->y2 - a->y1 + 1, px0, py0;
  uint16_t *d = s_rot;
  if (B->rot == 90) {   // Panel-x = Breite-1-y, Panel-y = x
    px0 = B->h_res - 1 - a->y2;
    py0 = a->x1;
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) d[i * h + (h - 1 - j)] = src[j * w + i];
  } else {   // 270: Panel-x = y, Panel-y = Hoehe-1-x
    px0 = a->y1;
    py0 = B->v_res - 1 - a->x2;
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) d[(w - 1 - i) * h + j] = src[j * w + i];
  }
  if (esp_lcd_panel_draw_bitmap(s_panel, px0, py0, px0 + h, py0 + w, d) != ESP_OK) lv_disp_flush_ready(&s_disp_drv);
}

static void flush_cb(lv_disp_drv_t *, const lv_area_t *a, lv_color_t *px) {
  // asynchron: on_trans_done meldet LVGL, wann der Puffer frei ist
  if (s_rot) {
    flush_rot(a, (const uint16_t *)px);
    return;
  }
  if (esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px) != ESP_OK)
    lv_disp_flush_ready(&s_disp_drv);
}

// Board ohne Display (Waveshare ESP32-P4-WIFI6): LVGL bekommt ein Schein-Display, damit Oberflaeche, Kachel-Modell
// und Zusatzdisplays unveraendert laufen. Nichts wird angezeigt: flush meldet sofort fertig, gezeichnet wird nur
// einmal je Sekunde in einen kleinen Puffer im PSRAM. Kein Touch, kein Licht; nur die SD-Versorgung (LDO4).
static void flush_none(lv_disp_drv_t *drv, const lv_area_t *, lv_color_t *) { lv_disp_flush_ready(drv); }
static bool headless_init() {
  ldo_on(B->ldo_aux_chan, B->ldo_aux_mv);
  lv_init();
  size_t px = (size_t)LCD_H_RES * 16;
  lv_color_t *b1 = (lv_color_t *)heap_caps_malloc(px * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
  if (!b1) return false;
  lv_disp_draw_buf_init(&s_draw_buf, b1, nullptr, px);
  lv_disp_drv_init(&s_disp_drv);
  s_disp_drv.hor_res = LCD_H_RES;
  s_disp_drv.ver_res = LCD_V_RES;
  s_disp_drv.flush_cb = flush_none;
  s_disp_drv.draw_buf = &s_draw_buf;
  lv_disp_t *d = lv_disp_drv_register(&s_disp_drv);
  if (d && d->refr_timer) lv_timer_set_period(d->refr_timer, 1000);
  log_i("Ohne Display: Bedienung über Weboberfläche, App und Zusatzdisplays");
  return true;
}

bool board_init() {
  B = &p4_board();
  log_i("Board: %s", B->name);
  s_i2c_mtx = xSemaphoreCreateRecursiveMutex();
  // WLAN/Bluetooth laufen ueber den C6: SDIO-Pins vor dem ersten WiFi-Aufruf festlegen
  WiFi.setPins(B->c6_clk, B->c6_cmd, B->c6_d0, B->c6_d1, B->c6_d2, B->c6_d3, B->c6_rst);
  Wire.begin(B->i2c_sda, B->i2c_scl, 400000);
  if (B->stc8) {   // Licht und Verstaerker aus, bis das erste Bild steht (Elecrow: erst Licht 0, dann Panel)
    stc8_write(STC8_REG_BL, 0);
    stc8_write(STC8_REG_AMP, 1);
  }
  rtc_probe();
  if (B->lcd == P4_LCD_NONE) return headless_init();
  if (!lcd_init()) return false;
  touch_init();

  lv_init();
  // zwei Zeichenpuffer intern (DMA2D kopiert den einen, waehrend LVGL in den anderen zeichnet)
  size_t px = (size_t)LCD_H_RES * LVGL_BUF_LINES;
  size_t bytes = px * sizeof(lv_color_t);
  lv_color_t *b1 = (lv_color_t *)heap_caps_aligned_alloc(64, bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  lv_color_t *b2 = (lv_color_t *)heap_caps_aligned_alloc(64, bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
  if (!b1) return false;
  if (B->rot) {   // Drehpuffer (gleiche Groesse wie ein Zeichenpuffer)
    s_rot = (uint16_t *)heap_caps_aligned_alloc(64, bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    if (!s_rot) return false;
  }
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
  s_indev_drv.long_press_time = 450;
  s_indev_drv.gesture_limit = 60;
  s_indev_drv.gesture_min_velocity = 4;
  lv_indev_drv_register(&s_indev_drv);
  log_i("Display bereit");
  return true;
}
#endif
