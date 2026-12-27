#include "sat_io.h"
#include "../hymer.h"
#include "sat_ir.h"
#include "sat_trumac.h"
#include <Preferences.h>
#include <Wire.h>
#include "sat_oled.h"
#include "sat_sens.h"
#include "sat_shunt.h"
#include "../can.h"
#include "../vehcan.h"
#include "../swiftcan.h"
#include "sat_ptx.h"   // CI-BUS (Kuehlschrank, Klima) als Punkte 141.., 193..
#include <math.h>
#include <algorithm>
#include "driver/gpio.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

// ---------------------------------------------------------------- GPIOs je Chip
// Nur Pins, die am Modul herausgefuehrt und frei sind (ohne Flash/PSRAM/USB). adc = ADC1 (ADC2 geht nicht mit WLAN).
struct PinInfo {
  uint8_t pin;
  bool out, adc, pull;
  const char *note;
};
#define SAT_PIN_MAX 48   // hoechste GPIO-Nummer aller unterstuetzten Chips

// ---------------------------------------------------------------- Relaisplatine mit Schieberegister (74HC595)
// z. B. LCTech/"ESP32 Relay X16": 16 Relais an zwei 74HC595. Die Relais erscheinen als eigene "Pins"
// SR_PIN_BASE + Bit (im Web-IF "Relais 1" ...), damit Schalter sie wie GPIOs belegen.
// Schalter: -DSAT_SR595_BITS=16 -DSAT_SR595_DATA=14 -DSAT_SR595_CLK=13 -DSAT_SR595_LATCH=12 -DSAT_SR595_OE=5
// Gleicher Weg fuer Relais an einem I2C-Expander TCA9554 (Waveshare ESP32-S3-ETH-8DI-8RO): -DSAT_SR595_BITS=8
// -DSAT_TCA9554_ADDR=0x20 -DSAT_TCA9554_SDA=42 -DSAT_TCA9554_SCL=41 – Bit 0 = EXIO1 = Relais 1, eigener Bus Wire1.
#ifndef SAT_TCA9554_ADDR
#define SAT_TCA9554_ADDR 0
#endif
#ifndef SAT_SR595_BITS
#define SAT_SR595_BITS 0
#endif
#define SR_PIN_BASE 64
#define SAT_PIN_LIMIT (SAT_SR595_BITS ? SR_PIN_BASE + SAT_SR595_BITS - 1 : SAT_PIN_MAX)
static bool is_sr(int pin) { return SAT_SR595_BITS && pin >= SR_PIN_BASE && pin < SR_PIN_BASE + SAT_SR595_BITS; }
#if SAT_SR595_BITS
static uint32_t s_sr = 0;   // Zustand aller Ausgaenge des Schieberegisters
#if SAT_TCA9554_ADDR
#include <Wire.h>
static bool tca_write(uint8_t reg, uint8_t val) {
  Wire1.beginTransmission(SAT_TCA9554_ADDR);
  Wire1.write(reg);
  Wire1.write(val);
  return Wire1.endTransmission() == 0;
}
static void sr_push() {
  if (!tca_write(0x01, (uint8_t)s_sr)) log_w("Relais: TCA9554 antwortet nicht (0x%02X)", SAT_TCA9554_ADDR);
}
static void sr_begin() {
  Wire1.begin(SAT_TCA9554_SDA, SAT_TCA9554_SCL, 100000);
  s_sr = 0;
  // Zuerst das Ausgangsregister auf aus, dann erst die Pins zu Ausgaengen machen (kein Relais-Klacken beim Start)
  bool ok = tca_write(0x01, 0x00) && tca_write(0x03, 0x00);
  log_i("Relais: TCA9554 (0x%02X) %s", SAT_TCA9554_ADDR, ok ? "gefunden" : "NICHT gefunden");
}
#else
static void sr_push() {
  digitalWrite(SAT_SR595_LATCH, LOW);
  for (int b = SAT_SR595_BITS - 1; b >= 0; b--) {   // zuerst das hoechste Bit: Bit 0 landet am ersten Register, Q0
    digitalWrite(SAT_SR595_DATA, (s_sr >> b) & 1);
    digitalWrite(SAT_SR595_CLK, HIGH);
    digitalWrite(SAT_SR595_CLK, LOW);
  }
  digitalWrite(SAT_SR595_LATCH, HIGH);
}
static void sr_begin() {
  pinMode(SAT_SR595_OE, OUTPUT);
  digitalWrite(SAT_SR595_OE, HIGH);   // Ausgaenge erst frei, wenn alles auf aus steht (kein Relais-Klacken)
  pinMode(SAT_SR595_DATA, OUTPUT);
  pinMode(SAT_SR595_CLK, OUTPUT);
  pinMode(SAT_SR595_LATCH, OUTPUT);
  digitalWrite(SAT_SR595_CLK, LOW);
  s_sr = 0;
  sr_push();
  digitalWrite(SAT_SR595_OE, LOW);    // OE ist aktiv Low
}
#endif
static const char *const SR_NAMES[] = {"Relais 1", "Relais 2", "Relais 3", "Relais 4", "Relais 5", "Relais 6",
                                       "Relais 7", "Relais 8", "Relais 9", "Relais 10", "Relais 11", "Relais 12",
                                       "Relais 13", "Relais 14", "Relais 15", "Relais 16"};
#endif

// Ausgang schalten bzw. freigeben – GPIO oder Bit im Schieberegister
static void out_mode(int pin) {
  if (!is_sr(pin)) pinMode(pin, OUTPUT);
}
static void out_write(int pin, bool level) {
#if SAT_SR595_BITS
  if (is_sr(pin)) {
    uint32_t m = 1UL << (pin - SR_PIN_BASE);
    s_sr = level ? (s_sr | m) : (s_sr & ~m);
    sr_push();
    return;
  }
#endif
  digitalWrite(pin, level ? HIGH : LOW);
}
static void out_release(int pin) {
  if (is_sr(pin)) out_write(pin, false);
  else pinMode(pin, INPUT);
}
#if defined(CONFIG_IDF_TARGET_ESP32C3)
// ESP32-C3 (Super Mini, DevKitM-1). GPIO 11–17 Flash, 18/19 USB.
static const char *CHIP_NAME = "ESP32-C3";
static const PinInfo PINS[] = {
    {0, true, true, true, nullptr},
    {1, true, true, true, nullptr},
    {2, true, true, true, "Startpin – beim Start nicht auf Masse ziehen"},
    {3, true, true, true, nullptr},
    {4, true, true, true, nullptr},
    {5, true, false, true, nullptr},
    {6, true, false, true, nullptr},
    {7, true, false, true, nullptr},
    {8, true, false, true, "Startpin, beim Super Mini die LED – beim Start nicht auf Masse ziehen"},
    {9, true, false, true, "Boot-Taste – beim Start nicht auf Masse ziehen"},
    {10, true, false, true, nullptr},
    {20, true, false, true, "UART0 RX (Log läuft über USB, daher frei)"},
    {21, true, false, true, "UART0 TX (Log läuft über USB, daher frei)"},
};
#elif SAT_BOARD_WS8RO
// Waveshare ESP32-S3-ETH-8DI-8RO: 8 Relais am TCA9554 (I2C 41/42, als "Relais 1..8"), 8 Eingaenge mit Optokoppler
// (GPIO 4–11), RS485 isoliert (17/18), W5500-Ethernet (12–16), RTC (40–42), SD (45, 47, 48) – nicht frei.
static const char *CHIP_NAME = "ESP32-S3 (Waveshare 8DI-8RO)";
static const PinInfo PINS[] = {
    {4, false, false, true, "DI1 (Optokoppler)"},
    {5, false, false, true, "DI2 (Optokoppler)"},
    {6, false, false, true, "DI3 (Optokoppler)"},
    {7, false, false, true, "DI4 (Optokoppler)"},
    {8, false, false, true, "DI5 (Optokoppler)"},
    {9, false, false, true, "DI6 (Optokoppler)"},
    {10, false, false, true, "DI7 (Optokoppler)"},
    {11, false, false, true, "DI8 (Optokoppler)"},
    {17, true, false, true, "RS485 TX (isoliert, auf der Platine)"},
    {18, true, false, true, "RS485 RX (isoliert, auf der Platine)"},
    {38, true, false, true, "RGB-LED (WS2812) auf der Platine"},
    {46, true, false, true, "Summer auf der Platine – Startpin"},
};
#elif SAT_BOARD_FN28
// Freenove FNK0104B (ESP32-S3, 2,8" Touch): Display (10–13, 45, 46), Touch/Audio-I2C (15–18), Audio (1, 4–8),
// microSD (38–41, 47, 48), RGB-LED (42), Akku-Messung (9) und USB (19, 20) sind fest belegt. Frei: Stecker
// "Expanded IO" (GPIO 2, 3, 14, 21).
static const char *CHIP_NAME = "ESP32-S3 (Freenove 2,8\")";
static const PinInfo PINS[] = {
    {2, true, true, true, "Stecker Expanded IO"},
    {3, true, true, true, "Stecker Expanded IO – Startpin (JTAG-Auswahl)"},
    {14, true, false, true, "Stecker Expanded IO"},
    {21, true, false, true, "Stecker Expanded IO"},
};
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
// ESP32-S3 (DevKitC-1). GPIO 19/20 USB, 26–32 Flash, 33–37 bei Octal-PSRAM (N8R8, N16R8) belegt.
static const char *CHIP_NAME = "ESP32-S3";
static const PinInfo PINS[] = {
    {0, true, false, true, "Boot-Taste – beim Start nicht auf Masse ziehen"},
    {1, true, true, true, nullptr},
    {2, true, true, true, nullptr},
    {3, true, true, true, "Startpin (JTAG-Auswahl)"},
    {4, true, true, true, nullptr},
    {5, true, true, true, nullptr},
    {6, true, true, true, nullptr},
    {7, true, true, true, nullptr},
    {8, true, true, true, nullptr},
    {9, true, true, true, nullptr},
    {10, true, true, true, nullptr},
    {11, true, false, true, nullptr},
    {12, true, false, true, nullptr},
    {13, true, false, true, nullptr},
    {14, true, false, true, nullptr},
    {15, true, false, true, nullptr},
    {16, true, false, true, nullptr},
    {17, true, false, true, nullptr},
    {18, true, false, true, nullptr},
    {21, true, false, true, nullptr},
    {38, true, false, true, "beim DevKitC-1 v1.1 die RGB-LED"},
    {39, true, false, true, "JTAG (MTCK)"},
    {40, true, false, true, "JTAG (MTDO)"},
    {41, true, false, true, "JTAG (MTDI)"},
    {42, true, false, true, "JTAG (MTMS)"},
    {43, true, false, true, "UART0 TX – hier läuft das Log"},
    {44, true, false, true, "UART0 RX – hier läuft das Log"},
    {45, true, false, true, "Startpin – beim Start nicht High ziehen"},
    {46, true, false, true, "Startpin – beim Start nicht High ziehen"},
    {47, true, false, true, nullptr},
    {48, true, false, true, "beim DevKitC-1 v1.0 die RGB-LED"},
};
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
// ESP32-C6 (DevKitC-1, Super Mini). GPIO 10/11 nicht am Modul, 12/13 USB, 24–30 Flash.
static const char *CHIP_NAME = "ESP32-C6";
static const PinInfo PINS[] = {
    {0, true, true, true, nullptr},
    {1, true, true, true, nullptr},
    {2, true, true, true, nullptr},
    {3, true, true, true, nullptr},
    {4, true, true, true, "Startpin"},
    {5, true, true, true, "Startpin"},
    {6, true, true, true, nullptr},
    {7, true, false, true, nullptr},
    {8, true, false, true, "Startpin, beim DevKitC-1 die RGB-LED – beim Start nicht auf Masse ziehen"},
    {9, true, false, true, "Boot-Taste – beim Start nicht auf Masse ziehen"},
    {14, true, false, true, nullptr},
    {15, true, false, true, "Startpin"},
    {16, true, false, true, "UART0 TX (Log läuft über USB, daher frei)"},
    {17, true, false, true, "UART0 RX (Log läuft über USB, daher frei)"},
    {18, true, false, true, nullptr},
    {19, true, false, true, nullptr},
    {20, true, false, true, nullptr},
    {21, true, false, true, nullptr},
    {22, true, false, true, nullptr},
    {23, true, false, true, nullptr},
};
#elif defined(CONFIG_IDF_TARGET_ESP32C5) && defined(SAT_BOARD_C5_WROOM)
// Waveshare ESP32-C5-WIFI6-KIT (ESP32-C5-WROOM-1 mit PSRAM; Leiste wie ESP32-C5-DevKitC-1). Analog an GPIO 1–6,
// 11/12 = Buchse "UART" (Log), 13/14 = Buchse "USB", 15 vom PSRAM belegt, 16–22 Flash, 27 RGB-LED, 28 BOOT.
static const char *CHIP_NAME = "ESP32-C5 (WIFI6-KIT)";
static const PinInfo PINS[] = {
    {0, true, false, true, nullptr},
    {1, true, true, true, nullptr},
    {2, true, true, true, "Startpin"},
    {3, true, true, true, "Startpin"},
    {4, true, true, true, nullptr},
    {5, true, true, true, nullptr},
    {6, true, true, true, "auf der Platine mit der Akkuspannung verbunden (Teiler 1:3)"},
    {7, true, false, true, "Startpin"},
    {8, true, false, true, nullptr},
    {9, true, false, true, nullptr},
    {10, true, false, true, nullptr},
    {13, true, false, true, "Buchse „USB“ (D−) – nur frei, wenn dort nichts steckt"},
    {14, true, false, true, "Buchse „USB“ (D+) – nur frei, wenn dort nichts steckt"},
    {23, true, false, true, nullptr},
    {24, true, false, true, nullptr},
    {25, true, false, true, "Startpin"},
    {26, true, false, true, "Startpin"},
};
#elif defined(CONFIG_IDF_TARGET_ESP32C5)
// ESP32-C5 (Waveshare ESP32-C5-Zero, ESP32-C5-MINI-KIT; Modul ESP32-C5-MINI-1). Analog an GPIO 1–6, 13/14 USB,
// 16–22 Flash. Am Zero liegen 23–25 nur auf Loetflaechen, am MINI-KIT fehlen 13/14 an der Leiste.
static const char *CHIP_NAME = "ESP32-C5";
static const PinInfo PINS[] = {
    {0, true, false, true, nullptr},
    {1, true, true, true, nullptr},
    {2, true, true, true, "Startpin"},
    {3, true, true, true, "Startpin"},
    {4, true, true, true, nullptr},
    {5, true, true, true, nullptr},
    {6, true, true, true, "beim MINI-KIT die Akkuspannung (Teiler 1:3)"},
    {7, true, false, true, "Startpin"},
    {8, true, false, true, nullptr},
    {9, true, false, true, nullptr},
    {10, true, false, true, nullptr},
    {11, true, false, true, "UART0 TX (Log läuft über USB, daher frei)"},
    {12, true, false, true, "UART0 RX (Log läuft über USB, daher frei)"},
    {15, true, false, true, "nur MINI-KIT"},
    {23, true, false, true, "Zero: Lötfläche"},
    {24, true, false, true, "Zero: Lötfläche"},
    {25, true, false, true, "Startpin; Zero: Lötfläche"},
    {26, true, false, true, "Startpin; beim C5-Zero der Antennen-Umschalter – dort nicht belegen"},
};
#elif SAT_BOARD_CYD
// ESP32-2432S028R: Display (2, 12–15, 21), Touch (25, 32, 33, 36, 39), SD (5, 18, 19, 23), RGB-LED (4, 16, 17),
// Lichtsensor (34) und Lautsprecher (26) sind fest belegt.
static const char *CHIP_NAME = "ESP32 (CYD)";
static const PinInfo PINS[] = {
    {22, true, false, true, "Stecker CN1/P3"},
    {27, true, false, true, "Stecker CN1"},
    {35, false, true, false, "Stecker P3 – nur Eingang, kein interner Pull-up"},
};
#else
// ESP32 klassisch (esp32dev, WROOM). GPIO 6–11 Flash.
static const char *CHIP_NAME = "ESP32";
static const PinInfo PINS[] = {
    {0, true, false, true, "Boot-Taste – beim Start nicht auf Masse ziehen"},
    {2, true, false, true, "Startpin, bei manchen Boards die LED"},
    {4, true, false, true, nullptr},
    {5, true, false, true, "Startpin (beim Start kurz High)"},
    {12, true, false, true, "Startpin – beim Start nicht High ziehen"},
    {13, true, false, true, nullptr},
    {14, true, false, true, "beim Start kurz Takt"},
    {15, true, false, true, "Startpin (beim Start kurz High)"},
    {16, true, false, true, "bei WROVER-Modulen belegt (PSRAM)"},
    {17, true, false, true, "bei WROVER-Modulen belegt (PSRAM)"},
    {18, true, false, true, nullptr},
    {19, true, false, true, nullptr},
    {21, true, false, true, "üblich für I²C SDA"},
    {22, true, false, true, "üblich für I²C SCL"},
    {23, true, false, true, nullptr},
    {25, true, false, true, nullptr},
    {26, true, false, true, nullptr},
    {27, true, false, true, nullptr},
    {32, true, true, true, nullptr},
    {33, true, true, true, nullptr},
    {34, false, true, false, "nur Eingang, kein interner Pull-up"},
    {35, false, true, false, "nur Eingang, kein interner Pull-up"},
    {36, false, true, false, "nur Eingang, kein interner Pull-up (VP)"},
    {39, false, true, false, "nur Eingang, kein interner Pull-up (VN)"},
};
#endif
static const PinInfo *pin_info(int pin) {
#if SAT_SR595_BITS
  static PinInfo sr;
  if (is_sr(pin)) {
    sr = {(uint8_t)pin, true, false, false, SR_NAMES[pin - SR_PIN_BASE]};
    return &sr;
  }
#if !SAT_TCA9554_ADDR
  // Steuerleitungen des Schieberegisters sind fest belegt
  if (pin == SAT_SR595_DATA || pin == SAT_SR595_CLK || pin == SAT_SR595_LATCH || pin == SAT_SR595_OE) return nullptr;
#endif
#endif
  for (auto &p : PINS)
    if (p.pin == pin) return &p;
  return nullptr;
}
// "GPIO 32–39" bzw. "GPIO 0, 1, 2, 3, 4" – fuer Fehlermeldungen
static String adc_pins_text() {
  String s;
  for (auto &p : PINS)
    if (p.adc) s += (s.isEmpty() ? "GPIO " : ", ") + String(p.pin);
  return s;
}

// ---------------------------------------------------------------- Einstellungen
struct TankCfg {
  String name;
  // 0 aus, 1 je Sonde ein GPIO, 2 Widerstandsleiter an einem Analog-Pin,
  // 3 kontaktlose Fuellstandssensoren (XKC-Y25-NPN): je Sensor ein GPIO, Signal gegen Masse bei Wasser
  uint8_t mode = 0;
  uint8_t cnt = 3;           // Modus 3: Zahl der Sensoren (1..SAT_IO_PROBES)
  int8_t pins[SAT_IO_PROBES];
  uint8_t pct[SAT_IO_PROBES];
  uint16_t mv[SAT_IO_PROBES];
  int8_t gnd = -1;           // optional: GPIO an der gemeinsamen Stange (nur beim Messen auf Masse)
  bool inv = false;          // Kontakt = High (Module mit Transistor)
  int8_t apin = -1;          // Analog-Pin (Modus 2)
  uint16_t mv_empty = 0;     // Modus 2: Spannung ohne Kontakt
  TankCfg() {
    for (int i = 0; i < SAT_IO_PROBES; i++) {
      pins[i] = -1;
      pct[i] = (uint8_t)min(100, (i + 1) * 20);
      mv[i] = 0;
    }
  }
};
struct DsCfg {
  String addr;   // 16 Hex-Zeichen, leer = frei
  String name;
  float off = 0;
};
struct AnCfg {
  String name, unit;
  int8_t pin = -1;
  uint8_t cls = SC_NONE;
  uint16_t mv0 = 0, mv1 = 3000;
  float v0 = 0, v1 = 100;
  uint8_t dec = 1;
};
struct SwCfg {
  String name;
  int8_t pin = -1;
  bool low = false;     // aktiv Low (viele Relaismodule)
  uint8_t boot = 0;     // nach dem Start: 0 aus, 1 an, 2 wie zuletzt
  bool pwm = false;     // Dimmer: Ausgang per PWM (MOSFET/LED-Treiber), Helligkeit 1..100 %
  // Art: 0 Schalter, 1 Dimmer (pwm), 2 Warm/Kaltweiss, 3 RGB, 4 RGBW (SatLightType). Farblicht: weitere Kanaele
  // pin = kaltweiss bzw. rot, p2 = warmweiss bzw. gruen, p3 = blau, p4 = weiss
  uint8_t lt = 0;
  int8_t p2 = -1, p3 = -1, p4 = -1;
};
static int light_pins(const SwCfg &c) { return c.lt == SAT_LT_CCT ? 2 : c.lt == SAT_LT_RGB ? 3 : c.lt == SAT_LT_RGBW ? 4 : 1; }
static int8_t light_pin(const SwCfg &c, int ch) { return ch == 0 ? c.pin : ch == 1 ? c.p2 : ch == 2 ? c.p3 : c.p4; }
struct InCfg {
  String name;
  int8_t pin = -1;
  bool pull = true;
  bool inv = false;
};
struct MpuCfg {
  bool on = false;
#if SAT_OLED
  int8_t sda = SAT_OLED_SDA, scl = SAT_OLED_SCL;   // gemeinsamer I2C-Bus mit dem OLED (der C3 hat nur einen)
#else
  int8_t sda = SDA, scl = SCL;   // Standard-I2C-Pins des Boards (esp32dev 21/22, C3 und S3 8/9)
#endif
  uint8_t addr = 0x68;
  bool swap = false, inv_x = false, inv_y = false;
  float zx = 0, zy = 0;
  // gegen Wackeln: Zeitfilter, Totband, nur bei Stillstand messen
  float smooth = 2.0f;     // Sekunden (0 = aus)
  float dead = 0.2f;       // Grad: kleinere Aenderungen werden nicht gemeldet
  bool still = true;       // waehrend Bewegung (Gyro) den letzten Wert halten
  float still_dps = 3.0f;  // ab dieser Drehrate (Grad/s) gilt "bewegt sich"
};
struct IoCfg {
  uint16_t interval = 10;      // Sensoren (s)
  uint16_t tank_interval = 60; // Tanksonden (s)
  TankCfg tanks[SAT_IO_TANKS];
  int8_t ow_pin = -1;
  DsCfg ds[SAT_IO_DS];
  AnCfg an[SAT_IO_ANALOG];
  MpuCfg mpu;
  SwCfg sw[SAT_IO_SWITCHES];
  InCfg in[SAT_IO_INPUTS];
};
static IoCfg s_cfg;

// ---------------------------------------------------------------- Zustand
struct TankState {
  bool ok = false;
  int pct = 0;
  uint8_t probes = 0, n = 0;
  bool odd = false;
  int mv = -1;
  uint32_t ms = 0;
};
struct DsState {
  bool ok = false;
  float t = NAN;
  uint32_t ms = 0;
};
struct AnState {
  bool ok = false;
  int mv = -1;
  float v = NAN;
  uint32_t ms = 0;
};
static TankState s_tank[SAT_IO_TANKS];
static DsState s_ds[SAT_IO_DS];
static AnState s_an[SAT_IO_ANALOG];
static bool s_mpu_ok = false;
static float s_raw_x = NAN, s_raw_y = NAN, s_tilt_x = NAN, s_tilt_y = NAN;
static float s_med_x[5], s_med_y[5];   // letzte Rohwerte fuer den Median
static uint8_t s_med_n = 0, s_med_i = 0;
static bool s_moving = false;
static uint32_t s_moving_ms = 0;
static float s_gyro = 0;
static uint32_t s_mpu_ms = 0;
static bool s_sw[SAT_IO_SWITCHES];
static uint8_t s_bri[SAT_IO_SWITCHES];   // Dimmer: Helligkeit 1..100 % (0 = noch nie gesetzt -> 100)
// Farblicht: Farbton 0..359, Saettigung 0..100, Farbtemperatur in Mired (gespeichert wie die Helligkeit)
struct LightState {
  uint16_t hue = 30;
  uint8_t sat = 0;
  uint16_t ct = (SAT_CT_MIN + SAT_CT_MAX) / 2;
};
static LightState s_col[SAT_IO_SWITCHES];
static bool s_in[SAT_IO_INPUTS];
static uint8_t s_in_cnt[SAT_IO_INPUTS];
static uint32_t s_nonce = 0, s_sw_ms = 0;
static volatile uint32_t s_ver = 1;
static std::vector<String> s_ds_found;
static String s_mpu_err;

static SemaphoreHandle_t s_mtx = nullptr;
namespace {   // dateilokal: gleichnamige Typen anderer Dateien duerfen sich nicht vermischen
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};
}  // namespace

// ---------------------------------------------------------------- 1-Wire (DS18B20), eigene Umsetzung ohne Bibliothek
static int s_ow = -1;
static portMUX_TYPE s_ow_mux = portMUX_INITIALIZER_UNLOCKED;

static inline void ow_low() { gpio_set_level((gpio_num_t)s_ow, 0); }
static inline void ow_rel() { gpio_set_level((gpio_num_t)s_ow, 1); }
static inline int ow_rd() { return gpio_get_level((gpio_num_t)s_ow); }

static void ow_setup(int pin) {
  s_ow = pin;
  if (pin < 0) return;
  gpio_reset_pin((gpio_num_t)pin);
  gpio_set_direction((gpio_num_t)pin, GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_set_pull_mode((gpio_num_t)pin, GPIO_PULLUP_ONLY);
  gpio_set_level((gpio_num_t)pin, 1);
}

static bool ow_reset() {
  if (s_ow < 0) return false;
  ow_low();
  delayMicroseconds(480);
  portENTER_CRITICAL(&s_ow_mux);
  ow_rel();
  delayMicroseconds(70);
  bool present = !ow_rd();
  portEXIT_CRITICAL(&s_ow_mux);
  delayMicroseconds(410);
  return present;
}

static void ow_wbit(bool b) {
  portENTER_CRITICAL(&s_ow_mux);
  ow_low();
  if (b) {
    delayMicroseconds(6);
    ow_rel();
    delayMicroseconds(64);
  } else {
    delayMicroseconds(60);
    ow_rel();
    delayMicroseconds(10);
  }
  portEXIT_CRITICAL(&s_ow_mux);
}

static bool ow_rbit() {
  portENTER_CRITICAL(&s_ow_mux);
  ow_low();
  delayMicroseconds(3);
  ow_rel();
  delayMicroseconds(10);
  bool r = ow_rd();
  portEXIT_CRITICAL(&s_ow_mux);
  delayMicroseconds(53);
  return r;
}

static void ow_write(uint8_t v) {
  for (int i = 0; i < 8; i++) ow_wbit((v >> i) & 1);
}
static uint8_t ow_read() {
  uint8_t v = 0;
  for (int i = 0; i < 8; i++)
    if (ow_rbit()) v |= 1 << i;
  return v;
}

static uint8_t crc8(const uint8_t *d, int n) {
  uint8_t c = 0;
  while (n--) {
    uint8_t b = *d++;
    for (int i = 0; i < 8; i++) {
      uint8_t mix = (c ^ b) & 1;
      c >>= 1;
      if (mix) c ^= 0x8C;
      b >>= 1;
    }
  }
  return c;
}

static String rom_hex(const uint8_t *r) {
  char b[17];
  for (int i = 0; i < 8; i++) snprintf(b + 2 * i, 3, "%02x", r[i]);
  return b;
}
static bool rom_parse(const String &s, uint8_t *r) {
  if (s.length() != 16) return false;
  for (int i = 0; i < 8; i++) r[i] = (uint8_t)strtoul(s.substring(2 * i, 2 * i + 2).c_str(), nullptr, 16);
  return crc8(r, 7) == r[7];
}

// Alle Fuehler am Bus suchen (Maxim-Suchverfahren)
static std::vector<String> ow_search() {
  std::vector<String> out;
  uint8_t rom[8] = {0};
  int last_disc = 0;
  for (int round = 0; round < 16; round++) {
    if (!ow_reset()) break;
    ow_write(0xF0);
    int last_zero = 0;
    bool fail = false;
    for (int bit = 1; bit <= 64; bit++) {
      bool a = ow_rbit(), b = ow_rbit();
      if (a && b) {
        fail = true;
        break;
      }
      bool dir;
      if (a != b) dir = a;
      else {
        if (bit < last_disc) dir = (rom[(bit - 1) / 8] >> ((bit - 1) % 8)) & 1;
        else dir = bit == last_disc;
        if (!dir) last_zero = bit;
      }
      if (dir) rom[(bit - 1) / 8] |= 1 << ((bit - 1) % 8);
      else rom[(bit - 1) / 8] &= ~(1 << ((bit - 1) % 8));
      ow_wbit(dir);
    }
    if (fail) break;
    if (crc8(rom, 7) == rom[7] && (rom[0] == 0x28 || rom[0] == 0x10 || rom[0] == 0x22)) out.push_back(rom_hex(rom));
    last_disc = last_zero;
    if (!last_disc) break;
  }
  return out;
}

static void ds_convert_all() {
  if (!ow_reset()) return;
  ow_write(0xCC);   // alle
  ow_write(0x44);   // messen
}

static bool ds_read(const uint8_t *rom, float &t) {
  if (!ow_reset()) return false;
  ow_write(0x55);
  for (int i = 0; i < 8; i++) ow_write(rom[i]);
  ow_write(0xBE);
  uint8_t b[9];
  for (int i = 0; i < 9; i++) b[i] = ow_read();
  if (crc8(b, 8) != b[8]) return false;
  int16_t raw = (int16_t)(b[1] << 8 | b[0]);
  t = rom[0] == 0x10 ? raw / 2.0f : raw / 16.0f;
  return t > -56 && t < 126;
}

// ---------------------------------------------------------------- MPU-6050 (GY-521)
static bool s_wire = false;

// Gemeinsamer I2C-Bus (MPU-6050 und OLED): startet ihn auf diesen Pins; laeuft er schon dort, bleibt er an.
static int8_t s_bus_sda = -1, s_bus_scl = -1;
bool sat_i2c_begin(int sda, int scl) {
  if (s_bus_sda == sda && s_bus_scl == scl) return true;
  if (s_bus_sda >= 0) Wire.end();
  s_bus_sda = s_bus_scl = -1;
  if (!Wire.begin(sda, scl, SAT_OLED ? 400000 : 100000)) return false;
  s_bus_sda = sda;
  s_bus_scl = scl;
  return true;
}

bool sat_io_tilt(float &x, float &y) {
  if (!s_mpu_ok || isnan(s_raw_x) || isnan(s_raw_y)) return false;
  x = (s_raw_x - s_cfg.mpu.zx) * (s_cfg.mpu.inv_x ? -1 : 1);   // geglaettet (alle 100 ms), mit Nullpunkt
  y = (s_raw_y - s_cfg.mpu.zy) * (s_cfg.mpu.inv_y ? -1 : 1);
  return true;
}

static bool mpu_write(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(s_cfg.mpu.addr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

static void mpu_setup() {
  s_wire = false;   // der Bus bleibt an: OLED und Zusatzsensoren haengen ggf. mit daran
  s_mpu_ok = false;
  s_raw_x = s_raw_y = s_tilt_x = s_tilt_y = NAN;
  s_med_n = s_med_i = 0;
  s_moving = false;
  if (!s_cfg.mpu.on || s_cfg.mpu.sda < 0 || s_cfg.mpu.scl < 0) return;
  s_wire = sat_i2c_begin(s_cfg.mpu.sda, s_cfg.mpu.scl);
  if (!s_wire) {
    s_mpu_err = "I²C startet nicht";
    return;
  }
  // aufwecken (Takt vom Gyro), Tiefpass 5 Hz gegen Vibration, +-2 g, Gyro +-250 Grad/s
  s_mpu_ok = mpu_write(0x6B, 0x01) && mpu_write(0x1A, 0x06) && mpu_write(0x1C, 0x00) && mpu_write(0x1B, 0x00);
  s_mpu_err = s_mpu_ok ? "" : "MPU-6050 antwortet nicht – Verdrahtung und Adresse prüfen";
}

// Neigung aus der Schwerkraft und Drehrate (Grad/s) aus dem Gyro
static bool mpu_read(float &x, float &y, float &dps) {
  Wire.beginTransmission(s_cfg.mpu.addr);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)s_cfg.mpu.addr, 14) != 14) return false;
  uint8_t b[14];
  for (int i = 0; i < 14; i++) b[i] = Wire.read();
  auto w = [&](int i) { return (int16_t)((b[i] << 8) | b[i + 1]); };
  float fx = w(0), fy = w(2), fz = w(4);
  float gx = w(8) / 131.0f, gy = w(10) / 131.0f, gz = w(12) / 131.0f;
  dps = sqrtf(gx * gx + gy * gy + gz * gz);
  if (fx == 0 && fy == 0 && fz == 0) return false;
  // Neigung aus der Schwerkraft: laengs um die Y-Achse, quer um die X-Achse
  x = atan2f(fx, sqrtf(fy * fy + fz * fz)) * 57.2958f;
  y = atan2f(fy, sqrtf(fx * fx + fz * fz)) * 57.2958f;
  return true;
}

// ---------------------------------------------------------------- Messen
static int adc_mv(int pin) {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(pin);
  return (int)(sum / 16);
}

// Zahl der Sonden-Plaetze, die der Modus nutzt (Stangen und Widerstandsleiter 5, Sensoren nach Einstellung)
static int tank_slots(const TankCfg &t) { return t.mode == 3 ? constrain((int)t.cnt, 1, SAT_IO_PROBES) : SAT_IO_RODS; }
static bool tank_gpio(const TankCfg &t) { return t.mode == 1 || t.mode == 3; }

static bool tank_used(const TankCfg &t) {
  if (tank_gpio(t))
    for (int i = 0; i < tank_slots(t); i++)
      if (t.pins[i] >= 0) return true;
  return t.mode == 2 && t.apin >= 0;
}

static void tank_measure(int i) {
  const TankCfg &c = s_cfg.tanks[i];
  TankState st;
  st.ms = millis();
  const int slots = tank_slots(c);
  if (tank_gpio(c)) {
    // Sonden nur jetzt bestromen: Masse-Stange auf Low, Sonden mit Pull-up (bzw. Pull-down bei "Kontakt = High").
    // XKC-Y25-NPN (Modus 3): offener Kollektor, zieht bei Wasser gegen Masse – der interne Pull-up reicht.
    if (c.mode == 1 && c.gnd >= 0) {
      pinMode(c.gnd, OUTPUT);
      digitalWrite(c.gnd, LOW);
    }
    // Modus 3: immer Pull-up (offener Kollektor kann nur gegen Masse ziehen); inv = Sensor meldet "trocken" mit Low
    const bool pd = c.mode == 1 && c.inv;
    const int wet = c.inv ? HIGH : LOW;
    for (int p = 0; p < slots; p++)
      if (c.pins[p] >= 0) pinMode(c.pins[p], pd ? INPUT_PULLDOWN : INPUT_PULLUP);
    delay(5);
    uint8_t votes[SAT_IO_PROBES] = {0};
    for (int r = 0; r < 3; r++) {
      for (int p = 0; p < slots; p++)
        if (c.pins[p] >= 0 && digitalRead(c.pins[p]) == wet) votes[p]++;
      delay(2);
    }
    for (int p = 0; p < slots; p++)
      if (c.pins[p] >= 0) pinMode(c.pins[p], INPUT);   // stromlos bis zur naechsten Messung
    if (c.mode == 1 && c.gnd >= 0) pinMode(c.gnd, INPUT);
    for (int p = 0; p < slots; p++) {
      if (c.pins[p] < 0) continue;
      st.n++;
      if (votes[p] >= 2) st.probes |= 1 << p;
    }
    st.ok = st.n > 0;
  } else if (c.mode == 2 && c.apin >= 0) {
    st.mv = adc_mv(c.apin);
    // naechstliegende Stufe der Widerstandsleiter
    int best = -1, best_d = abs(st.mv - (int)c.mv_empty);
    for (int p = 0; p < slots; p++) {
      if (!c.pct[p] || !c.mv[p]) continue;
      st.n++;
      int d = abs(st.mv - (int)c.mv[p]);
      if (d < best_d) {
        best_d = d;
        best = p;
      }
    }
    // Kontakt an der getroffenen Stufe und allen niedrigeren
    if (best >= 0)
      for (int p = 0; p < slots; p++)
        if (c.pct[p] && c.mv[p] && c.pct[p] <= c.pct[best]) st.probes |= 1 << p;
    st.ok = st.n > 0;
  }
  // hoechste Stufe mit Kontakt; unplausibel, wenn eine hoehere Sonde nass und eine niedrigere trocken ist
  for (int p = 0; p < slots; p++)
    if (st.probes & (1 << p)) st.pct = max(st.pct, (int)c.pct[p]);
  for (int a = 0; a < slots; a++)
    for (int b = 0; b < slots; b++) {
      bool used_b = tank_gpio(c) ? c.pins[b] >= 0 : (c.pct[b] && c.mv[b]);
      if ((st.probes & (1 << a)) && used_b && !(st.probes & (1 << b)) && c.pct[b] < c.pct[a]) st.odd = true;
    }
  Lock l;
  bool changed = st.ok != s_tank[i].ok || st.pct != s_tank[i].pct || st.probes != s_tank[i].probes || st.odd != s_tank[i].odd;
  s_tank[i] = st;
  if (changed) s_ver++;
}

static void sensors_measure_analog() {
  for (int i = 0; i < SAT_IO_ANALOG; i++) {
    const AnCfg &c = s_cfg.an[i];
    if (c.pin < 0) continue;
    int mv = adc_mv(c.pin);
    float v = c.mv1 != c.mv0 ? c.v0 + (mv - (int)c.mv0) * (c.v1 - c.v0) / ((int)c.mv1 - (int)c.mv0) : NAN;
    Lock l;
    AnState &s = s_an[i];
    float old = s.v;
    if (!isnan(v) && !isnan(s.v)) v = s.v * 0.5f + v * 0.5f;   // etwas glaetten
    s.ok = !isnan(v);
    s.mv = mv;
    s.v = v;
    s.ms = millis();
    float step = powf(10, -(int)c.dec);
    if (isnan(old) != isnan(v) || fabsf(roundf(old / step) - roundf(v / step)) >= 1) s_ver++;
  }
}

// Ausgang eines Schalters setzen. Dimmer (PWM, nicht am Schieberegister): Helligkeit quadratisch auf die Pulsbreite
// umgerechnet (das Auge sieht kleine Stufen unten staerker), 8 Bit bei 1 kHz (analogWrite = LEDC).
// Farblicht: Anteile je Kanal 0..1 (der hellste Kanal = 1), dann mit der Helligkeit skaliert.
//   Warm/Kaltweiss: Mischung nach Farbtemperatur.  RGB: Farbe aus Farbton/Saettigung.
//   RGBW: der gemeinsame Weissanteil der Farbe kommt aus dem Weisskanal (Saettigung 0 = nur Weiss).
static void light_mix(const SwCfg &c, const LightState &s, float ch[4]) {
  ch[0] = ch[1] = ch[2] = ch[3] = 0;
  if (c.lt == SAT_LT_CCT) {
    float t = constrain(((float)s.ct - SAT_CT_MIN) / (SAT_CT_MAX - SAT_CT_MIN), 0.0f, 1.0f);   // 0 kalt, 1 warm
    float m = fmaxf(t, 1 - t);
    ch[0] = (1 - t) / m;
    ch[1] = t / m;
    return;
  }
  float h = (s.hue % 360) / 60.0f, sv = s.sat / 100.0f;
  float f = h - floorf(h), p = 1 - sv, q = 1 - sv * f, u = 1 - sv * (1 - f);
  float r, g, b;
  switch ((int)h) {
    case 0: r = 1; g = u; b = p; break;
    case 1: r = q; g = 1; b = p; break;
    case 2: r = p; g = 1; b = u; break;
    case 3: r = p; g = q; b = 1; break;
    case 4: r = u; g = p; b = 1; break;
    default: r = 1; g = p; b = q; break;
  }
  if (c.lt == SAT_LT_RGBW) {
    float w = fminf(r, fminf(g, b));
    r -= w; g -= w; b -= w;
    float m = fmaxf(w, fmaxf(r, fmaxf(g, b)));
    if (m > 0) { r /= m; g /= m; b /= m; w /= m; }
    ch[3] = w;
  }
  ch[0] = r; ch[1] = g; ch[2] = b;
}

static void sw_out(int i) {
  const SwCfg &c = s_cfg.sw[i];
  if (c.pin < 0) return;
  if (c.lt >= SAT_LT_CCT) {
    int b = s_bri[i] ? s_bri[i] : 100;
    float lvl = s_sw[i] ? b * b / 10000.0f : 0;   // quadratisch wie beim Dimmer
    float ch[4];
    light_mix(c, s_col[i], ch);
    for (int k = 0; k < light_pins(c); k++) {
      int8_t pin = light_pin(c, k);
      if (pin < 0 || is_sr(pin)) continue;
      float x = ch[k] * lvl;
      int duty = x > 0 ? max(1, (int)lroundf(x * 255)) : 0;
      analogWrite(pin, c.low ? 255 - duty : duty);
    }
    return;
  }
  if (c.pwm && !is_sr(c.pin)) {
    int b = s_bri[i] ? s_bri[i] : 100;
    int duty = s_sw[i] ? max(1, b * b * 255 / 10000) : 0;
    analogWrite(c.pin, c.low ? 255 - duty : duty);
    return;
  }
  out_write(c.pin, s_sw[i] != c.low);
}

// ---------------------------------------------------------------- Pins anwenden
static void apply_pins() {
  for (int i = 0; i < SAT_IO_SWITCHES; i++) {
    const SwCfg &c = s_cfg.sw[i];
    if (c.pin < 0) continue;
    for (int k = 0; k < light_pins(c); k++)
      if (light_pin(c, k) >= 0) out_mode(light_pin(c, k));
    sw_out(i);
  }
  for (int i = 0; i < SAT_IO_INPUTS; i++) {
    const InCfg &c = s_cfg.in[i];
    if (c.pin < 0) continue;
    const PinInfo *pi = pin_info(c.pin);
    pinMode(c.pin, c.pull && pi && pi->pull ? INPUT_PULLUP : INPUT);
    s_in[i] = (digitalRead(c.pin) == LOW) != c.inv;   // Kontakt gegen Masse = an
    s_in_cnt[i] = 0;
  }
  for (int i = 0; i < SAT_IO_TANKS; i++) {
    const TankCfg &c = s_cfg.tanks[i];
    if (tank_gpio(c))
      for (int p = 0; p < tank_slots(c); p++)
        if (c.pins[p] >= 0) pinMode(c.pins[p], INPUT);
    if (c.gnd >= 0) pinMode(c.gnd, INPUT);
    s_tank[i] = TankState();
  }
  ow_setup(s_cfg.ow_pin);
  for (auto &d : s_ds) d = DsState();
  for (auto &a : s_an) a = AnState();
  mpu_setup();
  s_ver++;
}

static void save_switch_states() {
  uint32_t bits = 0;
  for (int i = 0; i < SAT_IO_SWITCHES; i++)
    if (s_sw[i]) bits |= 1UL << i;
  Preferences p;
  p.begin("satio", false);
  if (SAT_IO_SWITCHES <= 8) {
    if (p.getUChar("sw", 0) != bits) p.putUChar("sw", (uint8_t)bits);
  } else if (p.getULong("swl", 0) != bits) {
    p.putULong("swl", bits);
  }
  uint8_t old[SAT_IO_SWITCHES] = {};
  p.getBytes("bri", old, sizeof(old));
  if (memcmp(old, s_bri, sizeof(old))) p.putBytes("bri", s_bri, sizeof(s_bri));
  bool any_light = false;
  for (auto &c : s_cfg.sw) any_light |= c.pin >= 0 && c.lt >= SAT_LT_CCT;
  if (any_light) {
    LightState oc[SAT_IO_SWITCHES];
    if (p.getBytes("col", oc, sizeof(oc)) != sizeof(oc) || memcmp(oc, s_col, sizeof(oc))) p.putBytes("col", s_col, sizeof(s_col));
  }
  p.end();
}

// ---------------------------------------------------------------- Einstellungen <-> JSON
static void cfg_to_json(JsonObject o) {
  o["interval"] = s_cfg.interval;
  o["tank_interval"] = s_cfg.tank_interval;
  JsonArray ta = o["tanks"].to<JsonArray>();
  for (auto &t : s_cfg.tanks) {
    JsonObject x = ta.add<JsonObject>();
    x["name"] = t.name;
    x["mode"] = t.mode;
    x["cnt"] = t.cnt;
    JsonArray pins = x["pins"].to<JsonArray>(), pct = x["pct"].to<JsonArray>(), mv = x["mv"].to<JsonArray>();
    for (int i = 0; i < SAT_IO_PROBES; i++) {
      pins.add(t.pins[i]);
      pct.add(t.pct[i]);
      mv.add(t.mv[i]);
    }
    x["gnd"] = t.gnd;
    x["inv"] = t.inv;
    x["apin"] = t.apin;
    x["mv_empty"] = t.mv_empty;
  }
  o["ow_pin"] = s_cfg.ow_pin;
  JsonArray da = o["ds"].to<JsonArray>();
  for (auto &d : s_cfg.ds) {
    JsonObject x = da.add<JsonObject>();
    x["addr"] = d.addr;
    x["name"] = d.name;
    x["off"] = d.off;
  }
  JsonArray aa = o["analog"].to<JsonArray>();
  for (auto &a : s_cfg.an) {
    JsonObject x = aa.add<JsonObject>();
    x["name"] = a.name;
    x["pin"] = a.pin;
    x["class"] = sat_class_name(a.cls);
    x["unit"] = a.unit;
    x["mv0"] = a.mv0;
    x["v0"] = a.v0;
    x["mv1"] = a.mv1;
    x["v1"] = a.v1;
    x["dec"] = a.dec;
  }
  JsonObject m = o["mpu"].to<JsonObject>();
  m["on"] = s_cfg.mpu.on;
  m["sda"] = s_cfg.mpu.sda;
  m["scl"] = s_cfg.mpu.scl;
  m["addr"] = s_cfg.mpu.addr;
  m["swap"] = s_cfg.mpu.swap;
  m["inv_x"] = s_cfg.mpu.inv_x;
  m["inv_y"] = s_cfg.mpu.inv_y;
  m["zx"] = s_cfg.mpu.zx;
  m["zy"] = s_cfg.mpu.zy;
  m["smooth"] = s_cfg.mpu.smooth;
  m["dead"] = s_cfg.mpu.dead;
  m["still"] = s_cfg.mpu.still;
  m["still_dps"] = s_cfg.mpu.still_dps;
  JsonArray sa = o["switches"].to<JsonArray>();
  for (auto &s : s_cfg.sw) {
    JsonObject x = sa.add<JsonObject>();
    x["name"] = s.name;
    x["pin"] = s.pin;
    x["low"] = s.low;
    x["boot"] = s.boot;
    if (s.pwm) x["pwm"] = true;
    x["lt"] = s.lt;
    x["p2"] = s.p2;
    x["p3"] = s.p3;
    x["p4"] = s.p4;
  }
  JsonArray ia = o["inputs"].to<JsonArray>();
  for (auto &s : s_cfg.in) {
    JsonObject x = ia.add<JsonObject>();
    x["name"] = s.name;
    x["pin"] = s.pin;
    x["pull"] = s.pull;
    x["inv"] = s.inv;
  }
}

static int8_t pin_of(JsonVariantConst v) {
  int p = v | -1;
  return p < 0 || p > SAT_PIN_LIMIT ? -1 : (int8_t)p;
}

static void cfg_from_json(JsonObjectConst o, IoCfg &c) {
  c.interval = constrain((int)(o["interval"] | 10), 2, 3600);
  c.tank_interval = constrain((int)(o["tank_interval"] | 60), 2, 65535);
  JsonArrayConst ta = o["tanks"];
  for (int i = 0; i < SAT_IO_TANKS && i < (int)ta.size(); i++) {
    JsonObjectConst x = ta[i];
    TankCfg &t = c.tanks[i];
    t.name = String((const char *)(x["name"] | "")).substring(0, 32);
    t.mode = constrain((int)(x["mode"] | 0), 0, 3);
    t.cnt = constrain((int)(x["cnt"] | 3), 1, SAT_IO_PROBES);
    for (int p = 0; p < SAT_IO_PROBES; p++) {
      t.pins[p] = pin_of(x["pins"][p]);
      t.pct[p] = constrain((int)(x["pct"][p] | 0), 0, 100);
      t.mv[p] = constrain((int)(x["mv"][p] | 0), 0, 3300);
    }
    t.gnd = pin_of(x["gnd"]);
    t.inv = x["inv"] | false;
    t.apin = pin_of(x["apin"]);
    t.mv_empty = constrain((int)(x["mv_empty"] | 0), 0, 3300);
  }
  c.ow_pin = pin_of(o["ow_pin"]);
  JsonArrayConst da = o["ds"];
  for (int i = 0; i < SAT_IO_DS && i < (int)da.size(); i++) {
    c.ds[i].addr = (const char *)(da[i]["addr"] | "");
    c.ds[i].addr.toLowerCase();
    c.ds[i].name = String((const char *)(da[i]["name"] | "")).substring(0, 32);
    c.ds[i].off = constrain(da[i]["off"] | 0.0f, -10.0f, 10.0f);
  }
  JsonArrayConst aa = o["analog"];
  for (int i = 0; i < SAT_IO_ANALOG && i < (int)aa.size(); i++) {
    JsonObjectConst x = aa[i];
    AnCfg &a = c.an[i];
    a.name = String((const char *)(x["name"] | "")).substring(0, 32);
    a.pin = pin_of(x["pin"]);
    a.cls = sat_class_of(x["class"] | "");
    a.unit = String((const char *)(x["unit"] | "")).substring(0, 8);
    a.mv0 = constrain((int)(x["mv0"] | 0), 0, 3300);
    a.mv1 = constrain((int)(x["mv1"] | 3000), 0, 3300);
    a.v0 = x["v0"] | 0.0f;
    a.v1 = x["v1"] | 100.0f;
    a.dec = constrain((int)(x["dec"] | 1), 0, 3);
  }
  JsonObjectConst m = o["mpu"];
  c.mpu.on = m["on"] | false;
  c.mpu.sda = pin_of(m["sda"]);
  c.mpu.scl = pin_of(m["scl"]);
  c.mpu.addr = (m["addr"] | 0x68) == 0x69 ? 0x69 : 0x68;
  c.mpu.swap = m["swap"] | false;
  c.mpu.inv_x = m["inv_x"] | false;
  c.mpu.inv_y = m["inv_y"] | false;
  c.mpu.zx = m["zx"] | 0.0f;
  c.mpu.zy = m["zy"] | 0.0f;
  c.mpu.smooth = constrain(m["smooth"] | 2.0f, 0.0f, 60.0f);
  c.mpu.dead = constrain(m["dead"] | 0.2f, 0.0f, 5.0f);
  c.mpu.still = m["still"] | true;
  c.mpu.still_dps = constrain(m["still_dps"] | 3.0f, 0.5f, 50.0f);
  JsonArrayConst sa = o["switches"];
  for (int i = 0; i < SAT_IO_SWITCHES && i < (int)sa.size(); i++) {
    c.sw[i].name = String((const char *)(sa[i]["name"] | "")).substring(0, 32);
    c.sw[i].pin = pin_of(sa[i]["pin"]);
    c.sw[i].low = sa[i]["low"] | false;
    c.sw[i].boot = constrain((int)(sa[i]["boot"] | 0), 0, 2);
    c.sw[i].pwm = sa[i]["pwm"] | false;
    // Art (aeltere Einstellungen kennen nur "pwm")
    c.sw[i].lt = (uint8_t)constrain((int)(sa[i]["lt"] | (c.sw[i].pwm ? 1 : 0)), 0, (int)SAT_LT_RGBW);
    c.sw[i].pwm = c.sw[i].lt >= SAT_LT_DIM;
    c.sw[i].p2 = c.sw[i].lt >= SAT_LT_CCT ? pin_of(sa[i]["p2"]) : -1;
    c.sw[i].p3 = c.sw[i].lt >= SAT_LT_RGB ? pin_of(sa[i]["p3"]) : -1;
    c.sw[i].p4 = c.sw[i].lt >= SAT_LT_RGBW ? pin_of(sa[i]["p4"]) : -1;
  }
  JsonArrayConst ia = o["inputs"];
  for (int i = 0; i < SAT_IO_INPUTS && i < (int)ia.size(); i++) {
    c.in[i].name = String((const char *)(ia[i]["name"] | "")).substring(0, 32);
    c.in[i].pin = pin_of(ia[i]["pin"]);
    c.in[i].pull = ia[i]["pull"] | true;
    c.in[i].inv = ia[i]["inv"] | false;
  }
}

// Jeder GPIO nur einmal, passende Faehigkeiten
static String validate(const IoCfg &c) {
  String used[SAT_PIN_LIMIT + 1];
  String err;
  auto use = [&](int pin, const String &what, bool out, bool adc) {
    if (pin < 0 || !err.isEmpty()) return;
    const PinInfo *pi = pin_info(pin);
    if (!pi) {
      err = "GPIO " + String(pin) + " (" + what + ") ist am " + CHIP_NAME + " nicht nutzbar";
      return;
    }
    if (out && !pi->out) {
      err = "GPIO " + String(pin) + " kann nur Eingang sein – nicht für " + what;
      return;
    }
    if (adc && !pi->adc) {
      err = what + ": GPIO " + String(pin) + " hat keinen nutzbaren Analogeingang (nur " + adc_pins_text() + ")";
      return;
    }
    if (!used[pin].isEmpty()) {
      err = "GPIO " + String(pin) + " ist doppelt belegt: " + used[pin] + " und " + what;
      return;
    }
    used[pin] = what;
  };
  for (int i = 0; i < SAT_IO_TANKS; i++) {
    const TankCfg &t = c.tanks[i];
    String n = "Tank " + String(i + 1);
    if (t.mode == 1) {
      for (int p = 0; p < SAT_IO_RODS; p++) use(t.pins[p], n + " Sonde " + String(p + 1), false, false);
      use(t.gnd, n + " Masse", true, false);
    } else if (t.mode == 3) {
      for (int p = 0; p < tank_slots(t); p++) use(t.pins[p], n + " Sensor " + String(p + 1), false, false);
    } else if (t.mode == 2) {
      use(t.apin, n + " Analog", false, true);
    }
  }
  use(c.ow_pin, "DS18B20-Bus", true, false);
  for (int i = 0; i < SAT_IO_ANALOG; i++) use(c.an[i].pin, "Analog " + String(i + 1), false, true);
#if SAT_OLED
  // OLED fest an SAT_OLED_SDA/SCL; der MPU-6050 teilt sich diesen Bus (der Chip hat nur einen I2C)
  use(SAT_OLED_SDA, "OLED (I²C SDA)", true, false);
  use(SAT_OLED_SCL, "OLED (I²C SCL)", true, false);
  if (c.mpu.on && (c.mpu.sda != SAT_OLED_SDA || c.mpu.scl != SAT_OLED_SCL) && err.isEmpty())
    err = "MPU-6050 bitte an denselben I²C wie das OLED anschließen: SDA GPIO " + String(SAT_OLED_SDA) + ", SCL GPIO " +
          String(SAT_OLED_SCL);
#else
  if (c.mpu.on) {
    use(c.mpu.sda, "MPU-6050 SDA", true, false);
    use(c.mpu.scl, "MPU-6050 SCL", true, false);
  }
#endif
  // Zusatzsensoren (Karte "Weitere Sensoren"); deren I2C-Pins duerfen die des MPU-6050 sein (gemeinsamer Bus)
  sat_sens_for_pins([&](int pin, const String &what, bool out, bool adc) {
    if (c.mpu.on && (pin == c.mpu.sda || pin == c.mpu.scl) && what.indexOf("I²C") >= 0) return;
    use(pin, what, out, adc);
  });
  // SmartShunt: I2C darf derselbe Bus wie MPU-6050/Zusatzsensoren sein
  sat_shunt_for_pins([&](int pin, const String &what, bool out, bool adc) {
    if (c.mpu.on && (pin == c.mpu.sda || pin == c.mpu.scl)) return;
    use(pin, what, out, adc);
  });
  static const char *const CH_NAMES[5][4] = {{}, {}, {"kaltweiß", "warmweiß"}, {"rot", "grün", "blau"}, {"rot", "grün", "blau", "weiß"}};
  int pwm_n = 0;
  for (int i = 0; i < SAT_IO_SWITCHES; i++) {
    const SwCfg &s = c.sw[i];
    if (s.lt < SAT_LT_CCT) {
      use(s.pin, "Schalter " + String(i + 1), true, false);
      if (s.pin >= 0 && s.pwm && !is_sr(s.pin)) pwm_n++;
      continue;
    }
    if (s.pin < 0) continue;
    for (int k = 0; k < light_pins(s); k++) {
      int8_t pin = light_pin(s, k);
      String what = "Licht " + String(i + 1) + " " + CH_NAMES[s.lt][k];
      if (pin < 0 && err.isEmpty()) err = what + ": bitte einen GPIO wählen";
      if (pin >= 0 && is_sr(pin) && err.isEmpty()) err = what + ": Farblichter brauchen echte GPIOs (PWM), keine Relais";
      use(pin, what, true, false);
      pwm_n++;
    }
  }
#ifdef SOC_LEDC_SUPPORT_HS_MODE
  const int pwm_max = SOC_LEDC_CHANNEL_NUM * 2;
#else
  const int pwm_max = SOC_LEDC_CHANNEL_NUM;
#endif
  if (err.isEmpty() && pwm_n > pwm_max)
    err = "Zu viele Dimmer-/Lichtkanäle: " + String(pwm_n) + ", der " + CHIP_NAME + " hat nur " + String(pwm_max) + " PWM-Kanäle";
  for (int i = 0; i < SAT_IO_INPUTS; i++) use(c.in[i].pin, "Eingang " + String(i + 1), false, false);
  return err;
}

static void cfg_save() {
  JsonDocument d;
  cfg_to_json(d.to<JsonObject>());
  String s;
  serializeJson(d, s);
  // Als Blob: NVS-Texte duerfen hoechstens 4000 Byte lang sein, voll belegt (16 Relais, lange Namen) ist die
  // Belegung groesser. Der alte Text-Schluessel "cfg" wird nur noch gelesen (Umstieg) und danach entfernt.
  Preferences p;
  p.begin("satio", false);
  if (p.putBytes("cfgb", s.c_str(), s.length()) == s.length()) {
    if (p.isKey("cfg")) p.remove("cfg");
  } else {
    log_e("Belegung (%u Byte) liess sich nicht speichern", (unsigned)s.length());
  }
  p.end();
}

// ---------------------------------------------------------------- oeffentlich
void sat_io_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  s_nonce = esp_random();
  Preferences p;
  p.begin("satio", true);
  String s;
  if (size_t n = p.isKey("cfgb") ? p.getBytesLength("cfgb") : 0) {
    char *buf = (char *)malloc(n + 1);
    if (buf) {
      p.getBytes("cfgb", buf, n);
      buf[n] = 0;
      s = buf;
      free(buf);
    }
  } else {
    s = p.getString("cfg", "");   // gespeichert von aelteren Versionen
  }
  uint32_t bits = SAT_IO_SWITCHES <= 8 ? p.getUChar("sw", 0) : p.getULong("swl", 0);
  p.getBytes("bri", s_bri, sizeof(s_bri));
  {
    LightState col[SAT_IO_SWITCHES];
    if (p.getBytes("col", col, sizeof(col)) == sizeof(col)) memcpy(s_col, col, sizeof(col));
  }
  p.end();
  for (auto &b : s_bri)
    if (b < 1 || b > 100) b = 100;
  for (auto &c : s_col) {
    c.hue %= 360;
    if (c.sat > 100) c.sat = 100;
    if (c.ct < SAT_CT_MIN || c.ct > SAT_CT_MAX) c.ct = (SAT_CT_MIN + SAT_CT_MAX) / 2;
  }
#if SAT_SR595_BITS
  sr_begin();
  if (s.isEmpty()) {
    // Erster Start auf der Relaisplatine: alle Relais als Schalter anlegen
    for (int i = 0; i < SAT_IO_SWITCHES && i < SAT_SR595_BITS; i++) {
      s_cfg.sw[i].pin = SR_PIN_BASE + i;
      s_cfg.sw[i].name = SR_NAMES[i];
    }
#if SAT_BOARD_WS8RO
    // ... und die 8 Eingaenge DI1..DI8 (GPIO 4–11). Ob ein anliegendes Signal "an" oder "aus" liest, ist an echter
    // Hardware noch nicht geprueft – sonst in der Weboberflaeche "Umkehren" setzen.
    for (int i = 0; i < SAT_IO_INPUTS && i < 8; i++) {
      s_cfg.in[i].pin = 4 + i;
      s_cfg.in[i].name = String("Eingang ") + String(i + 1);
    }
#endif
  }
#endif
  if (!s.isEmpty()) {
    JsonDocument d;
    if (!deserializeJson(d, s)) {
      IoCfg c;
      cfg_from_json(d.as<JsonObjectConst>(), c);
      if (validate(c).isEmpty()) s_cfg = c;
    }
  }
  for (int i = 0; i < SAT_IO_SWITCHES; i++) {
    uint8_t b = s_cfg.sw[i].boot;
    s_sw[i] = b == 1 || (b == 2 && (bits & (1UL << i)));
  }
  apply_pins();
  sat_sens_begin();   // Zusatzsensoren (nach den Anschluessen: Pin-Pruefung)
}

uint32_t sat_io_version() {
  uint32_t v = s_ver + hymer_version() * 101 + sat_sens_version() * 7 + sat_shunt_version() * 13 + sat_ir_version() * 17;
#if WITH_VEHCAN
  v += vehcan_sat_version() * 19;   // Fahrzeug-CAN: neue Werte sofort ans Panel
#endif
#if WITH_SWIFTCAN
  v += swiftcan_sat_version() * 23;   // Swift/Sterling-CAN: neue Werte sofort ans Panel
#endif
  v += sat_ptx_version() * 29;   // CI-BUS (Kuehlschrank, Klima): neue Werte sofort ans Panel
  return v;
}

bool sat_io_mpu_pins(int &sda, int &scl) {
  if (!s_cfg.mpu.on) return false;
  sda = s_cfg.mpu.sda;
  scl = s_cfg.mpu.scl;
  return true;
}

String sat_io_pin_owner(int pin) {
  if (pin < 0) return "";
#if WITH_VEHCAN || WITH_SWIFTCAN
  {
    CanConfig c = can_config();   // CAN-Transceiver (Fahrzeug-CAN bzw. Swift/Sterling teilen sich ihn)
    if (c.on && (pin == c.tx || pin == c.rx)) return "CAN-Bus";
  }
#endif
  {
    String tc = sat_trumac_owner(pin);   // Truma Trumatic C
    if (!tc.isEmpty()) return tc;
  }
#if SAT_OLED
  if (pin == SAT_OLED_SDA || pin == SAT_OLED_SCL) return "OLED (I²C)";
#endif
  for (int i = 0; i < SAT_IO_TANKS; i++) {
    const TankCfg &t = s_cfg.tanks[i];
    if (tank_gpio(t)) {
      for (int p = 0; p < tank_slots(t); p++)
        if (t.pins[p] == pin) return "Tank " + String(i + 1);
      if (t.mode == 1 && t.gnd == pin) return "Tank " + String(i + 1) + " Masse";
    } else if (t.mode == 2 && t.apin == pin) {
      return "Tank " + String(i + 1);
    }
  }
  if (s_cfg.ow_pin == pin) return "DS18B20-Bus";
  for (int i = 0; i < SAT_IO_ANALOG; i++)
    if (s_cfg.an[i].pin == pin) return "Analog " + String(i + 1);
  if (s_cfg.mpu.on && (s_cfg.mpu.sda == pin || s_cfg.mpu.scl == pin)) return "MPU-6050";
  for (int i = 0; i < SAT_IO_SWITCHES; i++) {
    const SwCfg &s = s_cfg.sw[i];
    if (s.pin < 0) continue;
    for (int k = 0; k < light_pins(s); k++)
      if (light_pin(s, k) == pin) return (s.lt >= SAT_LT_CCT ? "Licht " : "Schalter ") + String(i + 1);
  }
  for (int i = 0; i < SAT_IO_INPUTS; i++)
    if (s_cfg.in[i].pin == pin) return "Eingang " + String(i + 1);
  return "";
}
uint32_t sat_io_last_switch_ms() { return s_sw_ms; }

uint32_t sat_io_nonce() {
  Lock l;
  return s_nonce;
}

bool sat_io_take_nonce(uint32_t nonce) {
  Lock l;
  if (nonce != s_nonce) return false;
  s_nonce = esp_random();
  s_sw_ms = millis();   // schnelle Rueckmeldung: neue Nonce und Werte gleich senden
  s_ver++;
  return true;
}

bool sat_io_has_switches() {
  if (hymer_has_switches() || sat_ir_has_keys()) return true;
  for (auto &s : s_cfg.sw)
    if (s.pin >= 0) return true;
  return false;
}

bool sat_io_switch(uint8_t idx, uint8_t val) {
  if (sat_ir_is_idx(idx)) {   // angelernte IR-Taste (sat_ir.h)
    if (!sat_ir_key(idx, val)) return false;
    Lock l;
    s_nonce = esp_random();
    s_sw_ms = millis();
    s_ver++;
    return true;
  }
  if (sat_sens_is_sw_idx(idx)) {   // Luefter der Zusatzsensoren (Leistung / Automatik)
    if (!sat_sens_switch(idx, val)) return false;
    Lock l;
    s_nonce = esp_random();
    s_sw_ms = millis();
    s_ver++;
    return true;
  }
#if WITH_SWIFTCAN
  if (swiftcan_sat_is_idx(idx)) {   // Licht am Swift/Sterling-CAN (nur wenn "Lichter schalten erlauben" gesetzt ist)
    if (!swiftcan_sat_switch(idx - SWIFT_SAT_IDX_BASE, val)) return false;
    Lock l;
    s_nonce = esp_random();
    s_sw_ms = millis();
    s_ver++;
    return true;
  }
#endif
  if (sat_ptx_is_idx(idx)) {   // Kuehlschrank/Klima am CI-BUS (nur mit "Schalten erlauben"), vor Hymer (ab 100)
    if (!sat_ptx_switch(idx, val)) return false;
    Lock l;
    s_nonce = esp_random();
    s_sw_ms = millis();
    s_ver++;
    return true;
  }
  if (hymer_is_idx(idx)) {   // Licht/Schalter im Hymer (per Bluetooth an der SCU)
    if (!hymer_switch(idx, val)) return false;
    Lock l;
    s_nonce = esp_random();
    s_sw_ms = millis();
    s_ver++;
    return true;
  }
  if (idx < 1 || idx > SAT_IO_SWITCHES) return false;
  int i = idx - 1;
  {
    Lock l;
    const SwCfg &c = s_cfg.sw[i];
    if (c.pin < 0) return false;
    bool on = val == 2 ? !s_sw[i] : val == 1;
    if (val >= SAT_VAL_BRI0) {   // Helligkeit 0..100 %: 0 = aus; ohne PWM nur an/aus
      int b = min(100, (int)val - SAT_VAL_BRI0);
      on = b > 0;
      if (on && c.pwm) s_bri[i] = (uint8_t)b;
    }
    s_sw[i] = on;
    sw_out(i);
    s_nonce = esp_random();   // jede Schaltung macht alte Befehlspakete wertlos
    s_sw_ms = millis();
    s_ver++;
    log_i("Schalter %d (%s): %s", idx, c.name.c_str(), on ? "an" : "aus");
  }
  return true;
}

bool sat_io_switch_nonce(uint8_t idx, uint8_t val, uint32_t nonce) {
  {
    Lock l;
    if (nonce != s_nonce) return false;
  }
  return sat_io_switch(idx, val);
}

bool sat_io_light(uint8_t idx, int hue, int sat, int ct) {
  if (idx < 1 || idx > SAT_IO_SWITCHES) return false;
  int i = idx - 1;
  Lock l;
  const SwCfg &c = s_cfg.sw[i];
  if (c.pin < 0 || c.lt < SAT_LT_CCT) return false;
  LightState &s = s_col[i];
  if (c.lt == SAT_LT_CCT) {
    if (ct <= 0) return false;
    s.ct = (uint16_t)constrain(ct, SAT_CT_MIN, SAT_CT_MAX);
  } else {
    if (hue < 0 && sat < 0) return false;
    if (hue >= 0) s.hue = (uint16_t)(hue % 360);
    if (sat >= 0) s.sat = (uint8_t)min(100, sat);
  }
  s_sw[i] = true;   // Farbe waehlen schaltet ein
  sw_out(i);
  s_nonce = esp_random();
  s_sw_ms = millis();
  s_ver++;
  log_i("Licht %d (%s): Farbe %d/%d, %d Mired", idx, c.name.c_str(), s.hue, s.sat, s.ct);
  return true;
}

bool sat_io_light_nonce(uint8_t idx, int hue, int sat, int ct, uint32_t nonce) {
  {
    Lock l;
    if (nonce != s_nonce) return false;
  }
  return sat_io_light(idx, hue, sat, ct);
}

static String default_name(SatPointKind k, int idx) {
  switch (k) {
    case SP_TANK: return "Tank " + String(idx);
    case SP_TEMP: return "Temperatur " + String(idx);
    case SP_ANALOG: return "Analog " + String(idx);
    case SP_TILT: return idx == 1 ? "Neigung längs" : "Neigung quer";
    case SP_INPUT: return "Eingang " + String(idx);
    case SP_SWITCH: return "Schalter " + String(idx);
    default: return "";
  }
}

static int32_t age_of(uint32_t ms) { return ms ? (int32_t)((millis() - ms) / 1000) : -1; }

std::vector<SatPoint> sat_io_points() {
  std::vector<SatPoint> r;
  Lock l;
  auto add = [&](SatPointKind k, int idx, const String &name) -> SatPoint & {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = (name.isEmpty() ? default_name(k, idx) : name).c_str();
    r.push_back(p);
    return r.back();
  };
  for (int i = 0; i < SAT_IO_TANKS; i++) {
    const TankCfg &c = s_cfg.tanks[i];
    if (!tank_used(c)) continue;
    SatPoint &p = add(SP_TANK, i + 1, c.name);
    p.cls = SC_LEVEL;
    p.unit = "%";
    p.ok = s_tank[i].ok;
    p.value = s_tank[i].ok ? s_tank[i].pct : NAN;
    p.probes = s_tank[i].probes;
    p.probes_n = s_tank[i].n;
    p.odd = s_tank[i].odd;
    p.age_s = age_of(s_tank[i].ms);
    p.status = !s_tank[i].ms ? "misst …" : s_tank[i].odd ? "Sonden unplausibel" : "";
  }
  for (int i = 0; i < SAT_IO_DS; i++) {
    const DsCfg &c = s_cfg.ds[i];
    if (c.addr.isEmpty() || s_cfg.ow_pin < 0) continue;
    SatPoint &p = add(SP_TEMP, i + 1, c.name);
    p.cls = SC_TEMP;
    p.unit = sat_class_unit(SC_TEMP);
    p.ok = s_ds[i].ok;
    p.value = s_ds[i].ok ? s_ds[i].t + c.off : NAN;
    p.age_s = age_of(s_ds[i].ms);
    p.status = s_ds[i].ok ? "" : s_ds[i].ms ? "Fühler antwortet nicht" : "misst …";
  }
  for (int i = 0; i < SAT_IO_ANALOG; i++) {
    const AnCfg &c = s_cfg.an[i];
    if (c.pin < 0) continue;
    SatPoint &p = add(SP_ANALOG, i + 1, c.name);
    p.cls = c.cls;
    p.unit = (c.unit.isEmpty() ? String(sat_class_unit(c.cls)) : c.unit).c_str();
    p.ok = s_an[i].ok;
    float step = powf(10, -(int)c.dec);
    p.value = s_an[i].ok ? roundf(s_an[i].v / step) * step : NAN;
    p.age_s = age_of(s_an[i].ms);
  }
  if (s_cfg.mpu.on) {
    for (int a = 0; a < 2; a++) {
      SatPoint &p = add(SP_TILT, a + 1, "");
      p.cls = SC_TILT;
      p.unit = sat_class_unit(SC_TILT);
      float v = a == 0 ? s_tilt_x : s_tilt_y;
      p.ok = s_mpu_ok && !isnan(v);
      p.value = p.ok ? roundf(v * 10) / 10 : NAN;
      p.age_s = age_of(s_mpu_ms);
      if (!s_mpu_ok) p.status = s_mpu_err.c_str();
    }
  }
  for (int i = 0; i < SAT_IO_INPUTS; i++) {
    const InCfg &c = s_cfg.in[i];
    if (c.pin < 0) continue;
    SatPoint &p = add(SP_INPUT, i + 1, c.name);
    p.cls = SC_BINARY;
    p.ok = true;
    p.on = s_in[i];
    p.value = s_in[i] ? 1 : 0;
    p.age_s = 0;
  }
  for (int i = 0; i < SAT_IO_SWITCHES; i++) {
    const SwCfg &c = s_cfg.sw[i];
    if (c.pin < 0) continue;
    SatPoint &p = add(SP_SWITCH, i + 1, c.name);
    p.cls = SC_BINARY;
    p.ok = true;
    p.on = s_sw[i];
    p.value = s_sw[i] ? 1 : 0;
    p.nonce = s_nonce;
    if (c.pwm && !is_sr(c.pin)) p.bri = (int8_t)s_bri[i];
    if (c.lt >= SAT_LT_CCT) {
      p.lt = c.lt;
      if (c.lt == SAT_LT_CCT) p.ct = (int16_t)s_col[i].ct;
      else {
        p.hue = (int16_t)s_col[i].hue;
        p.hsat = (int8_t)s_col[i].sat;
      }
    }
    p.age_s = 0;
  }
  // Hymer Connect (Bluetooth zur SCU): Werte und Lichter als eigene Punkte ab Nummer HYMER_IDX_BASE
  for (auto &p : hymer_points()) {
    if (p.kind == SP_SWITCH) p.nonce = s_nonce;
    r.push_back(p);
  }
  sat_ir_points(r, s_nonce);   // angelernte IR-Tasten ab Nummer SAT_IR_IDX_BASE
  size_t n0 = r.size();
  sat_sens_points(r);   // Zusatzsensoren (Karte "Weitere Sensoren")
  for (size_t k = n0; k < r.size(); k++)   // Luefter-Schalter: Befehle brauchen die aktuelle Nonce
    if (r[k].kind == SP_SWITCH) r[k].nonce = s_nonce;
  sat_shunt_points(r);  // SmartShunt (Karte "SmartShunt")
#if WITH_VEHCAN
  vehcan_sat_points(r);   // Fahrzeug-CAN (Karte "Fahrzeug-CAN"): Punkte ab Nummer VEHCAN_SAT_IDX_BASE
#endif
#if WITH_SWIFTCAN
  swiftcan_sat_points(r, s_nonce);   // Swift/Sterling-CAN (Karte "Swift/Sterling"): Werte/Lichter ab SWIFT_SAT_IDX_BASE
#endif
  sat_ptx_points(r, s_nonce);   // CI-BUS (Karte "Kühlschrank am CI-BUS"): Punkte 141..158 und 193..199
  return r;
}

// ---------------------------------------------------------------- Ablauf
static uint32_t s_tank_ms = 0, s_sens_ms = 0, s_ds_conv_ms = 0, s_in_ms = 0, s_mpu_poll_ms = 0, s_sw_save_ms = 0;
static bool s_tank_now = false;
static bool s_sw_dirty = false;

void sat_io_loop() {
  uint32_t now = millis();
  // Eingaenge: alle 20 ms, entprellt (3 gleiche Lesungen)
  if (now - s_in_ms >= 20) {
    s_in_ms = now;
    for (int i = 0; i < SAT_IO_INPUTS; i++) {
      const InCfg &c = s_cfg.in[i];
      if (c.pin < 0) continue;
      bool v = (digitalRead(c.pin) == LOW) != c.inv;
      if (v == s_in[i]) {
        s_in_cnt[i] = 0;
        continue;
      }
      if (++s_in_cnt[i] >= 3) {
        Lock l;
        s_in[i] = v;
        s_in_cnt[i] = 0;
        s_ver++;
      }
    }
  }
  // Tanks: eigenes Intervall
  if (s_tank_now || !s_tank_ms || now - s_tank_ms >= s_cfg.tank_interval * 1000UL) {
    s_tank_now = false;
    s_tank_ms = now ? now : 1;
    for (int i = 0; i < SAT_IO_TANKS; i++)
      if (tank_used(s_cfg.tanks[i])) tank_measure(i);
  }
  // MPU antwortet nicht (mehr): jede Minute neu einrichten statt den Bus alle 100 ms mit Fehlern zu fluten
  static uint32_t s_mpu_retry_ms = 0;
  static uint8_t s_mpu_fail = 0;
  if (!s_mpu_ok && s_cfg.mpu.on && s_cfg.mpu.sda >= 0 && s_cfg.mpu.scl >= 0 && now - s_mpu_retry_ms >= 60000) {
    s_mpu_retry_ms = now;
    mpu_setup();
    s_mpu_fail = 0;
  }
  // MPU: alle 100 ms lesen. Gegen Wackeln: Median aus 5 Werten (Ausreisser weg), dann Zeitfilter;
  // bewegt sich das Fahrzeug (Gyro), bleibt der letzte ruhige Wert stehen (plus 1 s Nachlauf)
  if (s_mpu_ok && now - s_mpu_poll_ms >= 100) {
    float dt = s_mpu_poll_ms ? (now - s_mpu_poll_ms) / 1000.0f : 0.1f;
    s_mpu_poll_ms = now;
    float x, y, dps;
    bool rd = mpu_read(x, y, dps);
    if (!rd && ++s_mpu_fail >= 30) {   // 3 s ohne Antwort
      s_mpu_ok = false;
      s_mpu_retry_ms = now;
      s_mpu_err = "MPU-6050 antwortet nicht mehr – Verdrahtung und I²C-Pins prüfen";
      log_w("MPU-6050 antwortet nicht mehr - neuer Versuch in 60 s");
    }
    if (rd) {
      s_mpu_fail = 0;
      if (s_cfg.mpu.swap) std::swap(x, y);
      s_gyro = dps;
      if (s_cfg.mpu.still && dps > s_cfg.mpu.still_dps) s_moving_ms = now;
      s_moving = s_cfg.mpu.still && s_moving_ms && now - s_moving_ms < 1000;
      if (!s_moving || isnan(s_raw_x)) {
        s_med_x[s_med_i] = x;
        s_med_y[s_med_i] = y;
        s_med_i = (s_med_i + 1) % 5;
        if (s_med_n < 5) s_med_n++;
        float mx[5], my[5];
        memcpy(mx, s_med_x, sizeof(mx));
        memcpy(my, s_med_y, sizeof(my));
        std::sort(mx, mx + s_med_n);
        std::sort(my, my + s_med_n);
        x = mx[s_med_n / 2];
        y = my[s_med_n / 2];
        float a = s_cfg.mpu.smooth > 0 ? dt / (s_cfg.mpu.smooth + dt) : 1.0f;
        s_raw_x = isnan(s_raw_x) ? x : s_raw_x + (x - s_raw_x) * a;
        s_raw_y = isnan(s_raw_y) ? y : s_raw_y + (y - s_raw_y) * a;
      }
    }
  }
  // Sensoren: DS18B20 (messen, 800 ms spaeter lesen), Analog, Neigung
  if (!s_sens_ms || now - s_sens_ms >= s_cfg.interval * 1000UL) {
    s_sens_ms = now ? now : 1;
    if (s_cfg.ow_pin >= 0) {
      ds_convert_all();
      s_ds_conv_ms = now ? now : 1;
    }
    sensors_measure_analog();
    if (s_mpu_ok && !isnan(s_raw_x)) {
      float x = (s_raw_x - s_cfg.mpu.zx) * (s_cfg.mpu.inv_x ? -1 : 1);
      float y = (s_raw_y - s_cfg.mpu.zy) * (s_cfg.mpu.inv_y ? -1 : 1);
      Lock l;
      // Totband: erst ab der eingestellten Aenderung einen neuen Wert melden
      float dead = fmaxf(0.05f, s_cfg.mpu.dead);
      bool changed = false;
      if (isnan(s_tilt_x) || fabsf(x - s_tilt_x) >= dead) {
        s_tilt_x = x;
        changed = true;
      }
      if (isnan(s_tilt_y) || fabsf(y - s_tilt_y) >= dead) {
        s_tilt_y = y;
        changed = true;
      }
      s_mpu_ms = now;
      if (changed) s_ver++;
    }
  }
  if (s_ds_conv_ms && now - s_ds_conv_ms >= 800) {
    s_ds_conv_ms = 0;
    for (int i = 0; i < SAT_IO_DS; i++) {
      uint8_t rom[8];
      if (s_cfg.ds[i].addr.isEmpty() || !rom_parse(s_cfg.ds[i].addr, rom)) continue;
      float t;
      bool ok = ds_read(rom, t);
      Lock l;
      DsState &s = s_ds[i];
      bool changed = ok != s.ok || (ok && fabsf(roundf(t * 10) - roundf(s.t * 10)) >= 1);
      s.ok = ok;
      if (ok) s.t = t;
      s.ms = now;
      if (changed) s_ver++;
    }
  }
  // Schaltzustaende fuer "wie zuletzt" sichern (nicht im Bluetooth-Rueckruf, und nicht bei jedem Klick)
  static uint32_t seen_sw = 0;
  if (s_sw_ms != seen_sw) {
    seen_sw = s_sw_ms;
    s_sw_dirty = true;
    s_sw_save_ms = now;
  }
  if (s_sw_dirty && now - s_sw_save_ms > 3000) {
    s_sw_dirty = false;
    save_switch_states();
  }
}

// ---------------------------------------------------------------- Weboberflaeche
void sat_io_config_json(JsonObject o) {
  Lock l;
  cfg_to_json(o);
}

String sat_io_set_config(JsonObjectConst o) {
  IoCfg c;
  cfg_from_json(o, c);
  String err = validate(c);
  if (!err.isEmpty()) return err;
  {
    Lock l;
    // geaenderte Schalter-Pins: alten Ausgang freigeben
    for (int i = 0; i < SAT_IO_SWITCHES; i++) {
      const SwCfg &o = s_cfg.sw[i];
      if (o.pin < 0) continue;
      for (int k = 0; k < light_pins(o); k++) {
        int8_t pin = light_pin(o, k);
        bool still = false;   // in der neuen Belegung derselbe Ausgang?
        const SwCfg &n = c.sw[i];
        if (n.pin >= 0)
          for (int m = 0; m < light_pins(n); m++) still |= light_pin(n, m) == pin;
        if (pin >= 0 && !still) out_release(pin);
      }
    }
    s_cfg = c;
    apply_pins();
  }
  cfg_save();
  s_tank_ms = 0;
  s_sens_ms = 0;
  return "";
}

void sat_io_state_json(JsonObject o) {
  Lock l;
  JsonArray ta = o["tanks"].to<JsonArray>();
  for (int i = 0; i < SAT_IO_TANKS; i++) {
    JsonObject x = ta.add<JsonObject>();
    x["ok"] = s_tank[i].ok;
    x["pct"] = s_tank[i].pct;
    x["probes"] = s_tank[i].probes;
    x["odd"] = s_tank[i].odd;
    x["mv"] = s_tank[i].mv;
    x["age"] = age_of(s_tank[i].ms);
  }
  JsonArray da = o["ds"].to<JsonArray>();
  for (int i = 0; i < SAT_IO_DS; i++) {
    JsonObject x = da.add<JsonObject>();
    x["ok"] = s_ds[i].ok;
    if (s_ds[i].ok) x["t"] = roundf((s_ds[i].t + s_cfg.ds[i].off) * 10) / 10;
  }
  JsonArray fa = o["ds_found"].to<JsonArray>();
  for (auto &f : s_ds_found) fa.add(f);
  JsonArray aa = o["analog"].to<JsonArray>();
  for (int i = 0; i < SAT_IO_ANALOG; i++) {
    JsonObject x = aa.add<JsonObject>();
    x["mv"] = s_an[i].mv;
    if (s_an[i].ok) x["v"] = s_an[i].v;
  }
  JsonObject m = o["mpu"].to<JsonObject>();
  m["ok"] = s_mpu_ok;
  m["error"] = s_mpu_err;
  m["moving"] = s_moving;
  m["dps"] = roundf(s_gyro * 10) / 10;
  if (!isnan(s_tilt_x)) {
    m["x"] = roundf(s_tilt_x * 10) / 10;
    m["y"] = roundf(s_tilt_y * 10) / 10;
  }
  JsonArray sa = o["switches"].to<JsonArray>();
  for (int i = 0; i < SAT_IO_SWITCHES; i++) sa.add(s_sw[i]);
  JsonArray ba = o["bri"].to<JsonArray>();
  for (int i = 0; i < SAT_IO_SWITCHES; i++) ba.add(s_bri[i]);
  JsonArray ca = o["col"].to<JsonArray>();   // Farblicht: [Farbton, Saettigung, Mired]
  for (int i = 0; i < SAT_IO_SWITCHES; i++) {
    JsonArray x = ca.add<JsonArray>();
    x.add(s_col[i].hue);
    x.add(s_col[i].sat);
    x.add(s_col[i].ct);
  }
  JsonArray ia = o["inputs"].to<JsonArray>();
  for (int i = 0; i < SAT_IO_INPUTS; i++) ia.add(s_in[i]);
}

String sat_io_action(JsonObjectConst o) {
  if (o["tanks_now"] | false) s_tank_now = true;
  if (o["switch"].is<int>() && (o["hs"].is<JsonArrayConst>() || o["ct"].is<int>())) {   // Farblicht testen
    JsonArrayConst hs = o["hs"];
    if (!sat_io_light(o["switch"].as<int>(), hs.isNull() ? -1 : (int)(hs[0] | 0), hs.isNull() ? -1 : (int)(hs[1] | 0),
                      o["ct"] | -1))
      return "Licht nicht eingerichtet";
  } else if (o["switch"].is<int>()) {
    uint8_t val = o["bri"].is<int>() ? SAT_VAL_BRI0 + constrain(o["bri"].as<int>(), 0, 100)
                                     : o["on"].is<bool>() ? (o["on"].as<bool>() ? 1 : 0) : 2;
    if (!sat_io_switch(o["switch"].as<int>(), val))
      return "Schalter nicht eingerichtet";
  }
  if (o["tilt_zero"] | false) {
    if (!s_mpu_ok || isnan(s_raw_x)) return "Keine Werte vom MPU-6050";
    {
      Lock l;
      s_cfg.mpu.zx = s_raw_x;
      s_cfg.mpu.zy = s_raw_y;
      s_tilt_x = s_tilt_y = NAN;
    }
    cfg_save();
    s_sens_ms = 0;
  }
  if (o["ds_search"] | false) {
    if (s_cfg.ow_pin < 0) return "Erst den GPIO für den DS18B20-Bus wählen und speichern";
    std::vector<String> found = ow_search();
    int added = 0;
    {
      Lock l;
      s_ds_found = found;
      // neue Fuehler in freie Plaetze uebernehmen
      for (auto &f : found) {
        bool known = false;
        for (auto &d : s_cfg.ds) known |= d.addr == f;
        if (known) continue;
        for (auto &d : s_cfg.ds)
          if (d.addr.isEmpty()) {
            d.addr = f;
            d.name = "";
            added++;
            break;
          }
      }
    }
    if (added) cfg_save();
    s_sens_ms = 0;
    if (found.empty()) return "Kein Fühler gefunden – Verdrahtung und 4,7-kΩ-Widerstand prüfen";
  }
  return "";
}

const char *sat_io_chip() { return CHIP_NAME; }

void sat_io_pins_json(JsonArray a) {
#if SAT_SR595_BITS
  for (int i = 0; i < SAT_SR595_BITS; i++) {
    JsonObject o = a.add<JsonObject>();
    o["pin"] = SR_PIN_BASE + i;
    o["out"] = true;
    o["adc"] = false;
    o["pull"] = false;
    o["label"] = SR_NAMES[i];
  }
#endif
  for (auto &p : PINS) {
#if SAT_SR595_BITS
    if (!pin_info(p.pin)) continue;   // Steuerleitungen der Relaisplatine
#endif
    JsonObject o = a.add<JsonObject>();
    o["pin"] = p.pin;
    o["out"] = p.out;
    o["adc"] = p.adc;
    o["pull"] = p.pull;
    if (p.note) o["note"] = p.note;
  }
}
