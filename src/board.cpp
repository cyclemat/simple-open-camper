// Hardware-Schicht der ESP32-S3-Panels mit RGB-Display: Waveshare 7B, 4.3B und 7" (800x480), CrowPanel Advance 7" S3.
// ESP32-P4-Panels: board_p4_hw.cpp.
#include "board.h"
#if !BOARD_P4 && !BOARD_CROWPANEL146 && !BOARD_FN28   // P4: board_p4_hw.cpp, CrowPanel 1.46: board_crowpanel146.cpp, Freenove: board_fn28.cpp
#include "app_config.h"

#include <Arduino.h>
#include <Wire.h>
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_idf_version.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"

static const char *TAG = "board";

static esp_lcd_panel_handle_t s_panel = nullptr;
static lv_disp_draw_buf_t s_draw_buf;
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;
static SemaphoreHandle_t s_i2c_mtx = nullptr;

static uint8_t s_exio_out = 0;
static bool s_exio_ok = false;
static uint8_t s_gt_addr = 0;
static uint16_t s_gt_xmax = LCD_H_RES, s_gt_ymax = LCD_V_RES;
static char s_touch_info[48] = "kein Touch erkannt";

static uint8_t s_user_bl = 80;
static bool s_dimmed = false;
static bool s_swallow = false;

// Bis zu zwei Finger (GT911 kann fuenf); fuer LVGL zaehlt nur der erste
static uint8_t s_tn = 0;
static int16_t s_tx[2], s_ty[2];
static BoardTouchHook s_hook = nullptr;
void board_set_touch_hook(BoardTouchHook h) { s_hook = h; }

// ---------------------------------------------------------------- I2C-Helfer
struct I2CLock {
  I2CLock() { xSemaphoreTakeRecursive(s_i2c_mtx, portMAX_DELAY); }
  ~I2CLock() { xSemaphoreGiveRecursive(s_i2c_mtx); }
};

#if EXIO_CH422G
// CH422G (Waveshare 4.3B): jedes Register ist eine eigene I2C-Adresse und nimmt genau ein Datenbyte
#if BOARD_DIO
static uint8_t s_oc_out = 0;   // Ausgaenge DO0/DO1 (OC0/OC1)
#endif
static bool ch422_write(uint8_t reg_addr, uint8_t val) {
  I2CLock l;
  Wire.beginTransmission(reg_addr);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static void exio_pin(uint8_t pin, bool level) {
  if (level) s_exio_out |= (1 << pin);
  else s_exio_out &= ~(1 << pin);
  ch422_write(CH422_IO_OUT, s_exio_out);
}
#elif BOARD_EC7S3
// CrowPanel Advance 7" S3: Licht und Touch-Reset ueber den STC8 (V1.2+, Befehls-Bytes) oder den PCA9557 (V1.0)
static uint8_t s_ec7_io = 0;     // 0 = nicht gefunden, 1 = PCA9557, 2 = STC8
static bool s_ec7_v12 = false;   // STC8 mit den Befehlen der Platine V1.2 (Touch erst damit gefunden)
static bool ec7_write(uint8_t addr, const uint8_t *d, size_t n) {
  I2CLock l;
  Wire.beginTransmission(addr);
  Wire.write(d, n);
  return Wire.endTransmission() == 0;
}
static bool stc8_cmd(uint8_t c) { return ec7_write(EC7_STC8_ADDR, &c, 1); }

static void exio_pin(uint8_t pin, bool level) {
  if (pin > 7) return;   // Display-Reset / SD-CS gibt es hier nicht
  if (level) s_exio_out |= (1 << pin);
  else s_exio_out &= ~(1 << pin);
  if (s_ec7_io == 1) {
    uint8_t d[2] = {0x01, s_exio_out};   // Register 1 = Ausgaenge
    ec7_write(EC7_PCA_ADDR, d, 2);
  } else if (s_ec7_io == 2) {
    if (pin == EXIO_TP_RST && level) stc8_cmd(s_ec7_v12 ? EC7_V12_TOUCH : EC7_STC8_TOUCH);
    else if (pin == EXIO_DISP && !level && !s_ec7_v12) stc8_cmd(EC7_STC8_BL_OFF);
  }
}
#else
static bool exio_write(uint8_t reg, uint8_t val) {
  I2CLock l;
  Wire.beginTransmission(EXIO_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

// Der CH32V003 (Waveshare 7B) bestaetigt Schaltbefehle beim Start manchmal, setzt die Ausgaenge aber nicht (Panel
// bleibt schwarz, obwohl die Firmware zeichnet). Darum die tatsaechlichen Pegel zuruecklesen und bei Abweichung
// nachschreiben; zusaetzlich prueft ein Waechter alle 5 s (board_init).
static const uint8_t EXIO_CHK = (1 << EXIO_LCD_VDD) | (1 << EXIO_LCD_RST) | (1 << EXIO_DISP);
static uint16_t s_exio_fix = 0;     // wie oft nachgeschrieben werden musste
static int s_exio_last_bad = -1;    // zuletzt gelesener falscher Eingangswert
static uint8_t s_bl_reg = 0xFF;     // zuletzt geschriebener PWM-Wert (0xFF = noch keiner)

static int exio_read_in() {
  I2CLock l;
  Wire.beginTransmission(EXIO_ADDR);
  Wire.write(EXIO_REG_IN);
  if (Wire.endTransmission() != 0 || Wire.requestFrom(EXIO_ADDR, 1) != 1) return -1;
  return Wire.read();
}

static void exio_restore() {
  exio_write(EXIO_REG_DIR, 0xFF);
  if (s_bl_reg != 0xFF) exio_write(EXIO_REG_PWM, s_bl_reg);
  exio_write(EXIO_REG_OUT, s_exio_out);
}

// true = Panel-Versorgung, Reset und Licht stehen wie gewollt (oder nicht lesbar)
static bool exio_verify(const char *wo) {
  for (int i = 0; i < 5; i++) {
    delay(3);
    int in = exio_read_in();
    if (in < 0 || !((in ^ s_exio_out) & EXIO_CHK)) {
      if (i) log_w("CH32V003 (%s): nach %d x Nachschreiben ok (0x%02X)", wo, i, in);
      return true;
    }
    s_exio_last_bad = in;
    s_exio_fix++;
    if (s_exio_fix <= 20) log_w("CH32V003 (%s): Ausgaenge 0x%02X gewollt, gelesen 0x%02X - schreibe nach", wo, s_exio_out, in);
    exio_restore();
    delay(10 * (i + 1));
  }
  return false;
}

static void exio_pin(uint8_t pin, bool level) {
  if (level) s_exio_out |= (1 << pin);
  else s_exio_out &= ~(1 << pin);
  exio_write(EXIO_REG_OUT, s_exio_out);
  if ((1 << pin) & EXIO_CHK) exio_verify("schalten");
}
#endif

static bool gt_read(uint16_t reg, uint8_t *buf, size_t len) {
  I2CLock l;
  Wire.beginTransmission(s_gt_addr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission() != 0) return false;
  size_t got = Wire.requestFrom((int)s_gt_addr, (int)len);
  if (got != len) return false;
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

// ---------------------------------------------------------------- IO-Erweiterung
static void exio_init() {
#if EXIO_CH422G
  // IO0..7 als Ausgaenge, OC-Pins Gegentakt; Resets/SD-CS high, Licht aus, DI-Pins high (Ruhezustand)
  s_exio_ok = ch422_write(CH422_MODE, 0x01);
  s_exio_out = (1 << EXIO_TP_RST) | (1 << EXIO_LCD_RST) | (1 << EXIO_SD_CS);
#if BOARD_WS43B
  s_exio_out |= (1 << EXIO_DI0) | (1 << EXIO_DI1);   // DI-Pins high (Ruhezustand)
#endif
  // 7" (800x480): EXIO5 = USB_SEL bleibt low -> GPIO 19/20 sind USB (nicht CAN)
  ch422_write(CH422_IO_OUT, s_exio_out);
  ch422_write(CH422_OC, 0);   // DO0/DO1 aus
  log_i("CH422G %s", s_exio_ok ? "gefunden" : "NICHT gefunden");
#elif BOARD_EC7S3
  // Der Hilfs-Controller startet evtl. nach dem ESP32 – bis zu 1 s auf ihn warten
  for (int i = 0; i < 20 && !s_ec7_io; i++) {
    if (i2c_probe(EC7_STC8_ADDR)) s_ec7_io = 2;
    else if (i2c_probe(EC7_PCA_ADDR)) s_ec7_io = 1;
    else delay(50);
  }
  if (s_ec7_io == 1) {
    s_exio_out = (1 << EXIO_TP_RST);   // Licht aus, Touch nicht im Reset
    uint8_t out[2] = {0x01, s_exio_out}, cfg[2] = {0x03, 0xE1};   // IO1..IO4 Ausgang (0), Rest Eingang
    ec7_write(EC7_PCA_ADDR, out, 2);
    ec7_write(EC7_PCA_ADDR, cfg, 2);
  }
  s_exio_ok = s_ec7_io != 0;
  log_i("Hilfs-Controller: %s", s_ec7_io == 2 ? "STC8 (0x30)" : s_ec7_io == 1 ? "PCA9557 (0x18, Platine V1.0)" : "NICHT gefunden");
#else
  // Alle Pins als Ausgang (ohne diesen Schritt reagiert der CH32V003 nicht). Der Hilfs-Chip startet beim Einschalten
  // evtl. nach dem ESP32 – bis zu 1 s auf ihn warten.
  for (int i = 0; i < 20 && !(s_exio_ok = exio_write(EXIO_REG_DIR, 0xFF)); i++) delay(50);
  // Panel-Versorgung einmal bewusst aus und wieder an: nach dem Einschalten blieb das Panel ab und zu schwarz, obwohl
  // die Firmware lief und zeichnete (ein Neustart nur des ESP32 half dann nicht, Strom weg schon)
  s_exio_out = (1 << EXIO_TP_RST) | (1 << EXIO_SD_CS);   // Panel aus, Reset aktiv, Licht aus, USB_SEL low = USB
  exio_write(EXIO_REG_OUT, s_exio_out);
  delay(60);
  s_exio_out |= (1 << EXIO_LCD_VDD) | (1 << EXIO_LCD_RST);
  exio_write(EXIO_REG_OUT, s_exio_out);
  delay(30);
  bool ok = s_exio_ok && exio_verify("Start");
  log_i("CH32V003 %s%s", s_exio_ok ? "gefunden" : "NICHT gefunden", s_exio_ok && !ok ? " - Ausgaenge stehen falsch" : "");
#endif
}

#if !EXIO_CH422G && !BOARD_EC7S3
// Serieller Befehl "exio" (Waveshare 7B): Zustand des CH32V003 und Panel/Licht von Hand neu schalten – zum Eingrenzen,
// wenn das Panel schwarz bleibt, die Firmware aber laeuft
static void backlight_apply(uint8_t pct);
void board_exio_debug(const char *arg) {
  if (arg && !strcmp(arg, "neu")) {   // Panel-Versorgung aus/an, Reset, Licht neu
    bool ok = exio_write(EXIO_REG_DIR, 0xFF);
    s_exio_out &= ~((1 << EXIO_LCD_VDD) | (1 << EXIO_LCD_RST) | (1 << EXIO_DISP));
    ok &= exio_write(EXIO_REG_OUT, s_exio_out);
    delay(100);
    s_exio_out |= (1 << EXIO_LCD_VDD);
    ok &= exio_write(EXIO_REG_OUT, s_exio_out);
    delay(30);
    s_exio_out |= (1 << EXIO_LCD_RST);
    ok &= exio_write(EXIO_REG_OUT, s_exio_out);
    delay(50);
    backlight_apply(s_user_bl);
    log_printf("exio neu: Panel aus/an + Reset + Licht %u %% (%s)\n", s_user_bl, ok ? "ok" : "FEHLER beim Schreiben");
  } else if (arg && !strcmp(arg, "licht")) {   // nur Hintergrundlicht neu
    bool ok = exio_write(EXIO_REG_DIR, 0xFF);
    s_exio_out &= ~(1 << EXIO_DISP);
    backlight_apply(s_user_bl);
    log_printf("exio licht: Licht %u %% neu gesetzt (%s)\n", s_user_bl, ok ? "ok" : "FEHLER beim Schreiben");
  } else if (arg && !strcmp(arg, "reset")) {   // nur Panel-Reset
    exio_pin(EXIO_LCD_RST, false);
    delay(20);
    exio_pin(EXIO_LCD_RST, true);
    log_printf("exio reset: Panel-Reset ausgeloest\n");
  } else if (arg && *arg) {
    log_printf("exio [neu|licht|reset]\n");
    return;
  }
  int in = exio_read_in();
  log_printf("CH32V003: %u x nachgeschrieben (zuletzt falsch gelesen: %s0x%02X)\n", s_exio_fix,
             s_exio_last_bad < 0 ? "nie " : "", s_exio_last_bad < 0 ? 0 : s_exio_last_bad);
  log_printf("CH32V003: %s, Ausgaenge 0x%02X (Panel-Versorgung %s, Panel-Reset %s, Licht %s, Touch-Reset %s), "
             "PWM %d (klein = hell), Eingaenge %s0x%02X, Akku %.2f V\n",
             s_exio_ok ? "gefunden" : "NICHT gefunden", s_exio_out, (s_exio_out & (1 << EXIO_LCD_VDD)) ? "an" : "AUS",
             (s_exio_out & (1 << EXIO_LCD_RST)) ? "frei" : "AKTIV", (s_exio_out & (1 << EXIO_DISP)) ? "an" : "AUS",
             (s_exio_out & (1 << EXIO_TP_RST)) ? "frei" : "AKTIV", s_bl_reg == 0xFF ? -1 : (int)s_bl_reg,
             in < 0 ? "nicht lesbar " : "", in < 0 ? 0 : in, board_battery_voltage());
}
#endif

static void backlight_apply(uint8_t pct) {
  if (!s_exio_ok) return;
#if BOARD_EC7S3
  if (s_ec7_io == 2 && !s_ec7_v12) {   // V1.3-V1.5: 0 = hell .. 245 = aus
    stc8_cmd((uint8_t)(EC7_STC8_BL_OFF - (uint16_t)pct * EC7_STC8_BL_OFF / 100));
  } else if (s_ec7_io == 2) {          // V1.2: nur "an" bekannt
    if (pct) stc8_cmd(EC7_V12_BL_ON);
  } else {                             // V1.0: an/aus
    exio_pin(EXIO_DISP, pct > 0);
  }
#else
  if (pct == 0) {
    exio_pin(EXIO_DISP, false);
    return;
  }
#if EXIO_CH422G   // 4.3B/7" 800x480: Hintergrundlicht nur an/aus, Helligkeit nicht einstellbar
  if (!(s_exio_out & (1 << EXIO_DISP))) exio_pin(EXIO_DISP, true);
  return;
#endif
#if !EXIO_CH422G
  // Register ist invertiert: kleiner Wert = hell
  int reg = (int)((100 - pct) * 255 / 100);
  if (reg < BL_PWM_MIN) reg = BL_PWM_MIN;
  if (reg > BL_PWM_MAX) reg = BL_PWM_MAX;
  exio_write(EXIO_REG_PWM, (uint8_t)reg);
  s_bl_reg = (uint8_t)reg;
  if (!(s_exio_out & (1 << EXIO_DISP))) exio_pin(EXIO_DISP, true);
#endif
#endif  // BOARD_EC7S3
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

#if CAN_USB_SHARED && defined(EXIO_USB_SEL)
void board_can_select(bool can) {
  if (!s_exio_ok) return;
  exio_pin(EXIO_USB_SEL, can);
  log_w("GPIO 19/20: %s", can ? "CAN (Buchse USB jetzt aus, UART geht weiter)" : "USB");
}
#endif

#if BOARD_DIO
// ---------------------------------------------------------------- Ein-/Ausgaenge (Waveshare 4.3B, Beta)
// Eingaenge: die Richtung der CH422G gilt fuer IO0..7 gemeinsam – zum Lesen kurz alle auf "Eingang", dann sofort
// zurueck auf Ausgang und die gemerkten Pegel wieder setzen. Nur auf Anfrage aufrufen (kein Dauer-Abfragen).
int board_dio_count() { return BOARD_DIO; }

int board_di_read(int i) {
  if (!s_exio_ok || i < 0 || i >= BOARD_DIO) return -1;
  uint8_t v = 0xFF;
  bool ok;
  {
    I2CLock l;
    ok = ch422_write(CH422_MODE, 0x00);
    if (ok) ok = Wire.requestFrom((int)CH422_IO_IN, 1) == 1;
    if (ok) v = Wire.read();
    ch422_write(CH422_MODE, 0x01);
    ch422_write(CH422_IO_OUT, s_exio_out);
  }
  if (!ok) return -1;
  int bit = i == 0 ? EXIO_DI0 : EXIO_DI1;
  return (v & (1 << bit)) ? 0 : 1;   // 0 im Register = Eingang angesteuert
}

void board_do_set(int i, bool on) {
  if (!s_exio_ok || i < 0 || i >= BOARD_DIO) return;
  if (on) s_oc_out |= (1 << i);
  else s_oc_out &= ~(1 << i);
  ch422_write(CH422_OC, s_oc_out);
}

bool board_do_get(int i) { return i >= 0 && i < BOARD_DIO && (s_oc_out & (1 << i)); }
#endif

float board_battery_voltage() {
#if EXIO_CH422G || BOARD_EC7S3
  return -1;   // 4.3B: keine Akku-Messung ueber die IO-Erweiterung
#else
  if (!s_exio_ok) return -1;
  I2CLock l;
  Wire.beginTransmission(EXIO_ADDR);
  Wire.write(EXIO_REG_ADC);
  if (Wire.endTransmission() != 0) return -1;
  if (Wire.requestFrom(EXIO_ADDR, 2) != 2) return -1;
  uint16_t lo = Wire.read(), hi = Wire.read();
  uint16_t adc = (hi << 8) | lo;
  return adc * 3.0f * 3.3f / 1023.0f;
#endif
}

// ---------------------------------------------------------------- Uhrenchip PCF85063
// Register ab 0x04: Sekunden (Bit 7 = Oszillator war gestoppt), Minuten, Stunden, Tag, Wochentag, Monat, Jahr – BCD
static const uint8_t RTC_ADDR = 0x51;
static bool s_rtc_ok = false;

static uint8_t bcd(uint8_t v) { return (v / 10) << 4 | (v % 10); }
static uint8_t unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

static void rtc_probe() {
  I2CLock l;
  // Einmal beim Start: alle I2C-Teilnehmer ins Log (zeigt, was auf der Platine bestueckt ist)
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
  if (r[0] & 0x80) return false;   // Oszillator war aus – Zeit ungueltig
  struct tm tm = {};
  tm.tm_sec = unbcd(r[0] & 0x7F);
  tm.tm_min = unbcd(r[1] & 0x7F);
  tm.tm_hour = unbcd(r[2] & 0x3F);
  tm.tm_mday = unbcd(r[3] & 0x3F);
  tm.tm_mon = unbcd(r[5] & 0x1F) - 1;
  tm.tm_year = unbcd(r[6]) + 100;
  // mktime rechnet in Ortszeit – der Chip haelt UTC, also ohne Zeitzone umrechnen
  time_t t = 0;
  int days_before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  int y = tm.tm_year + 1900;
  if (tm.tm_mon < 0 || tm.tm_mon > 11 || tm.tm_mday < 1) return false;
  long days = (y - 1970) * 365L + ((y - 1969) / 4) - ((y - 1901) / 100) + ((y - 1601) / 400) + days_before[tm.tm_mon] +
              tm.tm_mday - 1;
  if (tm.tm_mon > 1 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) days++;
  t = days * 86400L + tm.tm_hour * 3600L + tm.tm_min * 60L + tm.tm_sec;
  utc = t;
  return t > 1700000000;
}

void board_rtc_write(time_t utc) {
  if (!s_rtc_ok) return;
  struct tm tm;
  gmtime_r(&utc, &tm);
  I2CLock l;
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  Wire.write(bcd(tm.tm_sec));        // Bit 7 = 0: Oszillator laeuft
  Wire.write(bcd(tm.tm_min));
  Wire.write(bcd(tm.tm_hour));
  Wire.write(bcd(tm.tm_mday));
  Wire.write(tm.tm_wday);
  Wire.write(bcd(tm.tm_mon + 1));
  Wire.write(bcd(tm.tm_year % 100));
  Wire.endTransmission();
}

// ---------------------------------------------------------------- Touch GT911
// Reset-Sequenz: INT waehrend des Resets low -> Adresse 0x5D
static void touch_reset() {
  pinMode(PIN_TOUCH_INT, OUTPUT);
  digitalWrite(PIN_TOUCH_INT, LOW);
  exio_pin(EXIO_TP_RST, false);
  delay(20);
  exio_pin(EXIO_TP_RST, true);
#if BOARD_EC7S3
  delay(120);   // CrowPanel: Elecrow haelt INT nach dem Befehl 120 ms low
#else
  delay(10);
#endif
  pinMode(PIN_TOUCH_INT, INPUT);
  delay(60);
}

static void touch_init() {
  touch_reset();
  if (i2c_probe(GT911_ADDR_A)) s_gt_addr = GT911_ADDR_A;
  else if (i2c_probe(GT911_ADDR_B)) s_gt_addr = GT911_ADDR_B;
#if BOARD_EC7S3
  if (!s_gt_addr && s_ec7_io == 2) {   // keine Antwort: STC8 mit den Befehlen der Platine V1.2 versuchen
    s_ec7_v12 = true;
    touch_reset();
    if (i2c_probe(GT911_ADDR_A)) s_gt_addr = GT911_ADDR_A;
    else if (i2c_probe(GT911_ADDR_B)) s_gt_addr = GT911_ADDR_B;
    if (!s_gt_addr) s_ec7_v12 = false;
    else log_i("CrowPanel: Platine V1.2 (Touch-Befehl 0x19)");
  }
#endif
  if (!s_gt_addr) {
    log_e("GT911 nicht gefunden");
    return;
  }
  uint8_t id[4] = {0};
  uint8_t res[4] = {0};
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

void board_sd_select(bool on) {
  if (s_exio_ok) exio_pin(EXIO_SD_CS, !on);
}

bool board_touch_ok() { return s_gt_addr != 0; }
const char *board_touch_info() { return s_touch_info; }

static bool touch_read(int16_t *x, int16_t *y) {
  if (!s_gt_addr) return false;
  uint8_t st = 0;
  if (!gt_read(0x814E, &st, 1)) return false;
  static bool last_pressed = false;
  static int16_t lx = 0, ly = 0;
  if (!(st & 0x80)) {  // keine neuen Daten -> letzten Zustand halten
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
        const uint8_t *q = p + i * 8;   // je Punkt: ID, X (2), Y (2), Groesse (2), reserviert
        int32_t rx = q[1] | (q[2] << 8);
        int32_t ry = q[3] | (q[4] << 8);
#if TOUCH_SWAP_XY
        int32_t t = rx; rx = ry; ry = t;
#endif
        rx = rx * LCD_H_RES / (TOUCH_SWAP_XY ? s_gt_ymax : s_gt_xmax);
        ry = ry * LCD_V_RES / (TOUCH_SWAP_XY ? s_gt_xmax : s_gt_ymax);
#if TOUCH_INVERT_X
        rx = LCD_H_RES - 1 - rx;
#endif
#if TOUCH_INVERT_Y
        ry = LCD_V_RES - 1 - ry;
#endif
        s_tx[i] = constrain(rx, 0, LCD_H_RES - 1);
        s_ty[i] = constrain(ry, 0, LCD_V_RES - 1);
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

static void indev_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
  int16_t x, y;
  bool pressed = touch_read(&x, &y);
  // Bildschirmschoner (Spiel) wertet die Finger selbst aus: dann weder aufwecken noch an LVGL geben
  if (s_hook && s_hook(pressed ? s_tn : 0, s_tx, s_ty)) {
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }
  if (pressed && s_dimmed) {
    // Erste Beruehrung weckt nur auf und loest nichts aus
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

// ---------------------------------------------------------------- Display-Timing (serieller Befehl "lcd")
// Bei Flackern lassen sich Pixeltakt, Puffer und Sync-Flanken ohne neue Firmware ausprobieren. Gespeicherte Werte
// (NVS "lcd") ersetzen beim Start die Vorgaben aus app_config.h; "lcd zurueck" loescht sie wieder.
struct LcdCfg {
  uint8_t ver;
  uint8_t bounce;                      // Puffer-Zeilen (Bounce-Buffer im internen RAM), 0 = aus
  uint8_t pclk_neg, hs_low, vs_low;    // Flanken/Ruhepegel
  uint32_t pclk;                       // Hz
};
static const LcdCfg LCD_DEF = {1, LCD_BOUNCE_LINES, LCD_PCLK_ACTIVE_NEG, LCD_HSYNC_IDLE_LOW, LCD_VSYNC_IDLE_LOW,
                               (uint32_t)(LCD_PCLK_HZ)};
static LcdCfg s_lcd = LCD_DEF;        // laeuft gerade
static LcdCfg s_lcd_next = LCD_DEF;   // fuer "lcd speichern" (Puffer und Flanken wirken erst nach dem Neustart)
static bool s_lcd_saved = false;
static const uint32_t LCD_PCLK_MIN = 8000000, LCD_PCLK_MAX = 30000000;

static bool lcd_bounce_ok(int n) { return n == 0 || (n >= 4 && n <= 20 && LCD_V_RES % n == 0); }

static void lcd_load() {
  nvs_handle_t h;
  if (nvs_open("lcd", NVS_READONLY, &h) != ESP_OK) return;   // nichts gespeichert
  LcdCfg c;
  size_t n = sizeof(c);
  if (nvs_get_blob(h, "cfg", &c, &n) == ESP_OK && n == sizeof(c) && c.ver == 1 && c.pclk >= LCD_PCLK_MIN &&
      c.pclk <= LCD_PCLK_MAX && lcd_bounce_ok(c.bounce)) {
    c.pclk_neg = c.pclk_neg ? 1 : 0;
    c.hs_low = c.hs_low ? 1 : 0;
    c.vs_low = c.vs_low ? 1 : 0;
    s_lcd = s_lcd_next = c;
    s_lcd_saved = true;
  }
  nvs_close(h);
}

static float lcd_fps(uint32_t hz) {
  return (float)hz / ((float)(LCD_H_RES + LCD_HSYNC_PULSE + LCD_HSYNC_BACK + LCD_HSYNC_FRONT) *
                      (LCD_V_RES + LCD_VSYNC_PULSE + LCD_VSYNC_BACK + LCD_VSYNC_FRONT));
}

static void lcd_show() {
  log_printf("Display: Pixeltakt %.2f MHz (%.1f Bilder/s, Vorgabe %.2f MHz), Puffer %u Zeilen, Flanken pclk %u hsync %u "
             "vsync %u\n", s_lcd.pclk / 1e6, lcd_fps(s_lcd.pclk), LCD_DEF.pclk / 1e6, s_lcd.bounce, s_lcd.pclk_neg,
             s_lcd.hs_low, s_lcd.vs_low);
  if (s_lcd_next.bounce != s_lcd.bounce || s_lcd_next.pclk_neg != s_lcd.pclk_neg || s_lcd_next.hs_low != s_lcd.hs_low ||
      s_lcd_next.vs_low != s_lcd.vs_low)
    log_printf("  vorgemerkt (nach \"lcd speichern\" und Neustart): Puffer %u Zeilen, Flanken pclk %u hsync %u vsync %u\n",
               s_lcd_next.bounce, s_lcd_next.pclk_neg, s_lcd_next.hs_low, s_lcd_next.vs_low);
  log_printf("  gespeichert: %s\n", s_lcd_saved ? "ja (eigene Werte)" : "nein (Vorgaben der Firmware)");
}

void board_lcd_cmd(const char *a) {
  while (*a == ' ') a++;
  if (!*a) {
    lcd_show();
    log_printf("  lcd takt 14      Pixeltakt in MHz (%.0f-%.0f), wirkt sofort bis zum Neustart\n", LCD_PCLK_MIN / 1e6,
               LCD_PCLK_MAX / 1e6);
    log_printf("  lcd puffer 20    Puffer-Zeilen (0 = aus, sonst 4-20 und Teiler von %d), nach Neustart\n", LCD_V_RES);
    log_printf("  lcd sync pclk 0  Flanke/Ruhepegel umschalten (pclk, hsync, vsync; 0/1), nach Neustart\n");
    log_printf("  lcd speichern    Werte behalten  |  lcd zurueck  Vorgaben der Firmware, Neustart\n");
    return;
  }
  if (!strncmp(a, "takt", 4)) {
    float mhz = atof(a + 4);
    uint32_t hz = (uint32_t)(mhz * 1000000.0f + 0.5f);
    if (hz < LCD_PCLK_MIN || hz > LCD_PCLK_MAX) {
      log_printf("Pixeltakt %.0f-%.0f MHz, z. B. \"lcd takt 14\" oder \"lcd takt 12.5\"\n", LCD_PCLK_MIN / 1e6, LCD_PCLK_MAX / 1e6);
      return;
    }
    esp_err_t e = s_panel ? esp_lcd_rgb_panel_set_pclk(s_panel, hz) : ESP_ERR_INVALID_STATE;
    if (e != ESP_OK) {
      log_printf("Pixeltakt nicht geaendert: %s\n", esp_err_to_name(e));
      return;
    }
    s_lcd.pclk = s_lcd_next.pclk = hz;
    log_printf("Pixeltakt jetzt %.2f MHz (%.1f Bilder/s) - gilt bis zum Neustart, \"lcd speichern\" behaelt ihn\n",
               hz / 1e6, lcd_fps(hz));
  } else if (!strncmp(a, "puffer", 6)) {
    int n = atoi(a + 6);
    if (!lcd_bounce_ok(n)) {
      log_printf("Puffer: 0 (aus) oder 4-20 Zeilen, %d muss durch die Zahl teilbar sein (z. B. 8, 10, 12, 15, 20)\n", LCD_V_RES);
      return;
    }
    s_lcd_next.bounce = (uint8_t)n;
    log_printf("Puffer %d Zeilen vorgemerkt (je Zeile %d KB internes RAM, zweimal) - \"lcd speichern\", dann Neustart\n", n,
               LCD_H_RES * 2 / 1024);
  } else if (!strncmp(a, "sync", 4)) {
    const char *p = a + 4;
    while (*p == ' ') p++;
    uint8_t *f = !strncmp(p, "pclk", 4) ? &s_lcd_next.pclk_neg : !strncmp(p, "hsync", 5) ? &s_lcd_next.hs_low
               : !strncmp(p, "vsync", 5) ? &s_lcd_next.vs_low : nullptr;
    const char *v = strchr(p, ' ');
    if (!f || !v || (atoi(v) != 0 && atoi(v) != 1)) {
      log_printf("z. B. \"lcd sync pclk 0\", \"lcd sync hsync 1\", \"lcd sync vsync 1\"\n");
      return;
    }
    *f = (uint8_t)atoi(v);
    log_printf("vorgemerkt - \"lcd speichern\", dann Neustart (reboot)\n");
  } else if (!strcmp(a, "speichern") || !strcmp(a, "save")) {
    nvs_handle_t h;
    esp_err_t e = nvs_open("lcd", NVS_READWRITE, &h);
    if (e == ESP_OK) {
      e = nvs_set_blob(h, "cfg", &s_lcd_next, sizeof(s_lcd_next));
      if (e == ESP_OK) e = nvs_commit(h);
      nvs_close(h);
    }
    if (e != ESP_OK) {
      log_printf("Speichern fehlgeschlagen: %s\n", esp_err_to_name(e));
      return;
    }
    s_lcd_saved = true;
    log_printf("Gespeichert. Pixeltakt %.2f MHz, Puffer %u, Flanken %u/%u/%u - Puffer und Flanken wirken nach dem Neustart "
               "(reboot). Falls das Bild danach nicht stimmt: \"lcd zurueck\"\n", s_lcd_next.pclk / 1e6, s_lcd_next.bounce,
               s_lcd_next.pclk_neg, s_lcd_next.hs_low, s_lcd_next.vs_low);
  } else if (!strcmp(a, "zurueck") || !strcmp(a, "zur\xc3\xbc" "ck") || !strcmp(a, "reset")) {
    nvs_handle_t h;
    if (nvs_open("lcd", NVS_READWRITE, &h) == ESP_OK) {
      nvs_erase_all(h);
      nvs_commit(h);
      nvs_close(h);
    }
    log_printf("Display-Timing: Vorgaben der Firmware - Neustart ...\n");
    delay(300);
    ESP.restart();
  } else {
    log_printf("Unbekannt - \"lcd\" zeigt die Moeglichkeiten\n");
  }
}

// ---------------------------------------------------------------- RGB-Panel
static bool lcd_init() {
  lcd_load();
  esp_lcd_rgb_panel_config_t cfg;
  memset(&cfg, 0, sizeof(cfg));
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = s_lcd.pclk;
  cfg.timings.h_res = LCD_H_RES;
  cfg.timings.v_res = LCD_V_RES;
  cfg.timings.hsync_pulse_width = LCD_HSYNC_PULSE;
  cfg.timings.hsync_back_porch = LCD_HSYNC_BACK;
  cfg.timings.hsync_front_porch = LCD_HSYNC_FRONT;
  cfg.timings.vsync_pulse_width = LCD_VSYNC_PULSE;
  cfg.timings.vsync_back_porch = LCD_VSYNC_BACK;
  cfg.timings.vsync_front_porch = LCD_VSYNC_FRONT;
  cfg.timings.flags.pclk_active_neg = s_lcd.pclk_neg;
  cfg.timings.flags.hsync_idle_low = s_lcd.hs_low;
  cfg.timings.flags.vsync_idle_low = s_lcd.vs_low;
  cfg.data_width = 16;
  cfg.num_fbs = 1;
  cfg.bounce_buffer_size_px = (size_t)LCD_H_RES * s_lcd.bounce;
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 3, 0)
  cfg.dma_burst_size = 64;
#else
  cfg.psram_trans_align = 64;
#endif
  cfg.hsync_gpio_num = PIN_LCD_HSYNC;
  cfg.vsync_gpio_num = PIN_LCD_VSYNC;
  cfg.de_gpio_num = PIN_LCD_DE;
  cfg.pclk_gpio_num = PIN_LCD_PCLK;
  cfg.disp_gpio_num = -1;
  const int pins[16] = LCD_DATA_PINS;
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = pins[i];
  cfg.flags.fb_in_psram = 1;

  esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &s_panel);
  if (err != ESP_OK) {
    log_e("esp_lcd_new_rgb_panel: %s", esp_err_to_name(err));
    return false;
  }
  esp_lcd_panel_reset(s_panel);
  esp_lcd_panel_init(s_panel);
  // Framebuffer schwarz fuellen, bevor das Backlight angeht
  void *fb = nullptr;
  if (esp_lcd_rgb_panel_get_frame_buffer(s_panel, 1, &fb) == ESP_OK && fb) memset(fb, 0, BG_BYTES);
  return true;
}

void *board_framebuffer() {
  void *fb = nullptr;
  if (s_panel) esp_lcd_rgb_panel_get_frame_buffer(s_panel, 1, &fb);
  return fb;
}

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px) {
  esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
  lv_disp_flush_ready(drv);
}

bool board_init() {
  s_i2c_mtx = xSemaphoreCreateRecursiveMutex();
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_FREQ_HZ);
  exio_init();
  rtc_probe();
  // LCD-Reset und Versorgung
  exio_pin(EXIO_LCD_RST, false);
  delay(10);
  exio_pin(EXIO_LCD_RST, true);
  delay(20);

  if (!lcd_init()) return false;
  touch_init();

  lv_init();
  size_t px = (size_t)LCD_H_RES * LVGL_BUF_LINES;
  size_t bytes = px * sizeof(lv_color_t);
  lv_color_t *buf = nullptr;
  if (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > bytes + 96 * 1024)
    buf = (lv_color_t *)heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!buf) {
    buf = (lv_color_t *)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    log_w("LVGL-Puffer im PSRAM");
  }
  if (!buf) return false;
  lv_disp_draw_buf_init(&s_draw_buf, buf, nullptr, px);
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
#if !EXIO_CH422G && !BOARD_EC7S3
  // Waechter (7B): stehen Panel-Versorgung, Reset und Licht wirklich so wie gewollt? Sonst wiederherstellen.
  if (s_exio_ok) lv_timer_create([](lv_timer_t *) { exio_verify("Waechter"); }, 5000, nullptr);
#endif
  ESP_LOGI(TAG, "Display bereit");
  return true;
}
#endif  // !BOARD_P4
