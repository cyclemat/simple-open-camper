// Zusaetzliche Sensoren am Satelliten (siehe sat_sens.h). Schlanke eigene Treiber statt Bibliotheken (Flash).
// Laeuft im loop() des Satelliten (ueber sat_io_loop), kein eigener Task; nur der Durchflusszaehler nutzt einen Interrupt.
#include "sat_sens.h"
#if SAT_SENS
#include <Preferences.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <math.h>
#include <string.h>
#include <algorithm>
#include <atomic>
#include <new>
#include "esp_heap_caps.h"
#if PANEL_SATELLITE
#include "sat_io.h"
#include "sat_oled.h"
#define SENS_WIRE Wire
#else
// Panel: kein OLED/MPU/GPIO-Karte. I2C ueber den Stecker des P4 (board_i2c_*, gesperrt gegen Touch/Uhr) oder ueber
// eigene Pins am zweiten Bus (Wire1), damit der Bus von Touch und Uhr unberuehrt bleibt.
#include "../board.h"
#define SAT_OLED 0
#define SENS_WIRE Wire1
namespace {
bool s_w1 = false;   // true = eigene Pins (Wire1)
int s_w1_sda = -1, s_w1_scl = -1;
}
static bool sat_i2c_begin(int sda, int scl) {
  if (sda >= 0 && scl >= 0) {
    s_w1 = true;
    if (sda == s_w1_sda && scl == s_w1_scl) return true;
    if (s_w1_sda >= 0) Wire1.end();
    s_w1_sda = sda;
    s_w1_scl = scl;
    return Wire1.begin(sda, scl, 100000);
  }
  s_w1 = false;
#if BOARD_P4
  return true;   // ohne eigene Pins: I2C-Stecker des P4
#else
  return false;
#endif
}
static bool sat_io_mpu_pins(int &, int &) { return false; }
// Panel: Belegung und freie Pins des Boards aus panel_pins (Schalter am Kabel, RS485, LIN, Zigbee …)
#include "../panel_pins.h"
static String sat_io_pin_owner(int pin) {
  std::string e = panel_pin_check(pin, "Sensoren", "Sensor", false, false);
  if (e.empty()) return "";
  std::string o = panel_pin_owner(pin, "Sensoren");
  return (o.empty() ? std::string("an diesem Board nicht frei") : o).c_str();
}
#endif

// Einzelne Typen im Build abschalten (satellite/platformio.ini, [sensors]) – abgeschaltete fehlen auch in der Auswahl
#ifndef SENS_BME280
#define SENS_BME280 1
#endif
#ifndef SENS_SHT
#define SENS_SHT 1
#endif
#ifndef SENS_AHT20
#define SENS_AHT20 1
#endif
#ifndef SENS_SCD4X
#define SENS_SCD4X 1
#endif
#ifndef SENS_INA
#define SENS_INA 1
#endif
#ifndef SENS_DHT22
#define SENS_DHT22 1
#endif
#ifndef SENS_HX711
#define SENS_HX711 1
#endif
#ifndef SENS_US
#define SENS_US 1
#endif
#ifndef SENS_FLOW
#define SENS_FLOW 1
#endif
#ifndef SENS_FLOAT
#define SENS_FLOAT 1
#endif
#ifndef SENS_ADS1115
#define SENS_ADS1115 1
#endif
// Luefter (seit 0.2.60, Beta): PC-Luefter 2/3/4-polig, temperaturgesteuert, mit Drehzahl
#ifndef SENS_FAN
#define SENS_FAN 1
#endif
#if SENS_FAN && !PANEL_SATELLITE
#include "../panelsat.h"
#endif
// BME680, BH1750 (GY-302), AGS10 (seit 0.2.36, Beta): ab Werk nur am Panel – im Satelliten ist der Flash knapp
// (bei Bedarf in satellite/platformio.ini [sensors] einschalten)
#if PANEL_SATELLITE
#define SENS_NEW_DEFAULT 0
#else
#define SENS_NEW_DEFAULT 1
#endif
#ifndef SENS_BME680
#define SENS_BME680 SENS_NEW_DEFAULT
#endif
#ifndef SENS_BH1750
#define SENS_BH1750 SENS_NEW_DEFAULT
#endif
#ifndef SENS_AGS10
#define SENS_AGS10 SENS_NEW_DEFAULT
#endif
// Uhrenmodul DS3231/DS1307 (seit 0.2.41, Beta): wie die neuen Sensoren ab Werk nur im Panel-Build
#ifndef SENS_RTC
#define SENS_RTC SENS_NEW_DEFAULT
#endif
#if SENS_RTC
#include <sys/time.h>
#if !PANEL_SATELLITE
#include "../net.h"
#endif
#endif
// MPU-6050 (Wasserwaage): nur am Panel – der Satellit hat ihn schon auf seiner GPIO-Karte (sat_io)
#ifndef SENS_MPU
#if PANEL_SATELLITE
#define SENS_MPU 0
#else
#define SENS_MPU 1
#endif
#endif
// DS18B20, Analogeingang, Tanksonden: am Panel hier als Typen – der Satellit hat sie auf seiner GPIO-Karte (sat_io)
#ifndef SENS_PANEL_IO
#if PANEL_SATELLITE
#define SENS_PANEL_IO 0
#else
#define SENS_PANEL_IO 1
#endif
#endif
#define SENS_PROBES 5   // Tanksonden je Tank (wie SAT_IO_PROBES)
#include "../serport.h"
#define SENS_SC16 WITH_SC16   // Zusatz-UARTs (SC16IS752) am selben I2C-Bus, nur Panel

namespace {
enum SensType : uint8_t {
  ST_NONE = 0, ST_BME280 = 1, ST_BMP280 = 2, ST_SHT3X = 3, ST_SHT4X = 4, ST_AHT20 = 5, ST_SCD4X = 6, ST_INA219 = 7,
  ST_INA226 = 8, ST_DHT22 = 9, ST_HX711 = 10, ST_US = 11, ST_FLOW = 12, ST_OHM = 13, ST_FSW = 14, ST_ADS1115 = 15, ST_MPU6050 = 16, ST_DS18B20 = 17, ST_ANALOG = 18, ST_PROBE = 19, ST_INPUT = 20,
  ST_BME680 = 21, ST_BH1750 = 22, ST_AGS10 = 23, ST_RTC = 24, ST_FAN = 25, ST_COUNT = 26
};
struct TypeInfo {
  uint8_t id;
  const char *name;
  bool on;              // im Build enthalten
  bool i2c;
  uint8_t addr;         // Standardadresse
};
const TypeInfo TYPES[] = {
    {ST_BME280, "BME280 (Temperatur, Feuchte, Druck)", SENS_BME280, true, 0x76},
    {ST_BMP280, "BMP280 (Temperatur, Druck)", SENS_BME280, true, 0x76},
    {ST_SHT3X, "SHT3x (Temperatur, Feuchte)", SENS_SHT, true, 0x44},
    {ST_SHT4X, "SHT4x (Temperatur, Feuchte)", SENS_SHT, true, 0x44},
    {ST_AHT20, "AHT20/AHT25/AHT30 (Temperatur, Feuchte)", SENS_AHT20, true, 0x38},
    {ST_SCD4X, "SCD40/41 (CO₂, Temperatur, Feuchte)", SENS_SCD4X, true, 0x62},
    {ST_INA219, "INA219 (Spannung, Strom, Leistung)", SENS_INA, true, 0x40},
    {ST_INA226, "INA226 (Spannung, Strom, Leistung)", SENS_INA, true, 0x40},
    {ST_DHT22, "DHT22 (Temperatur, Feuchte)", SENS_DHT22, false, 0},
    {ST_HX711, "HX711 Wägezelle (Gewicht, z. B. Gasflasche)", SENS_HX711, false, 0},
    {ST_US, "Tank: Ultraschall (JSN-SR04T, HC-SR04)", SENS_US, false, 0},
    {ST_FLOW, "Durchfluss (YF-S201, Impulse)", SENS_FLOW, false, 0},
    {ST_OHM, "Tank: Schwimmer mit Widerstandsgeber (Ohm)", SENS_FLOAT, false, 0},
    {ST_FSW, "Tank: Schwimmerschalter voll/leer", SENS_FLOAT, false, 0},
    {ST_ADS1115, "ADS1115 (4 genaue Analogeingänge, Spannung)", SENS_ADS1115, true, 0x48},
    {ST_MPU6050, "MPU-6050 (Neigung für die Wasserwaage)", SENS_MPU, true, 0x68},
    {ST_DS18B20, "DS18B20 (Temperatur, 1-Wire, bis 4 Fühler)", SENS_PANEL_IO, false, 0},
    {ST_ANALOG, "Analogeingang (Spannung, frei umrechnen)", SENS_PANEL_IO, false, 0},
    {ST_PROBE, "Tank: Sonden (Stangen, XKC-Y25 oder Widerstandsleiter)", SENS_PANEL_IO, false, 0},
    {ST_INPUT, "Kontakt / Eingang (Tür, Schalter, Taster)", SENS_PANEL_IO, false, 0},
    {ST_BME680, "BME680 (Temperatur, Feuchte, Druck, Gas)", SENS_BME680, true, 0x77},
    {ST_BH1750, "BH1750 / GY-302 (Helligkeit)", SENS_BH1750, true, 0x23},
    {ST_AGS10, "AGS10 (Luftqualität TVOC)", SENS_AGS10, true, 0x1A},
    {ST_RTC, "Uhrenmodul DS3231 / DS1307 (Uhrzeit ohne Internet)", SENS_RTC, true, 0x68},
    {ST_FAN, "Lüfter (PC-Lüfter 2-/3-/4-polig, temperaturgesteuert)", SENS_FAN, false, 0},
};
const TypeInfo *type_info(uint8_t t) {
  for (auto &x : TYPES)
    if (x.id == t) return &x;
  return nullptr;
}
bool type_ok(uint8_t t) {
  const TypeInfo *ti = type_info(t);
  return ti && ti->on;
}
bool is_tank(uint8_t t) { return t == ST_US || t == ST_OHM || t == ST_FSW || t == ST_PROBE; }

struct Cfg {
  uint8_t type = ST_NONE;
  String name;
  int8_t p1 = -1, p2 = -1;   // DHT: Daten; HX711: DT/SCK; Ultraschall: Trig/Echo; Durchfluss: Impuls; Ohm: Analog;
                             // Schwimmerschalter: Voll/Leer; DS18B20: Daten; Analogeingang: Pin;
                             // Tanksonden: Masse-Stange (Modus 1) bzw. Analog-Pin (Modus 2)
  uint8_t addr = 0;          // I2C (0 = Standard des Typs)
  float a = 0, b = 0, c = 0, d = 0;   // je Typ, siehe defaults()
  bool inv = false;
  // nur Analogeingang: Einheit; mode = Nachkommastellen. Tanksonden: mode 1 = Stangen je GPIO, 2 = Widerstandsleiter
  // an einem Analog-Pin, 3 = kontaktlose Sensoren (XKC-Y25-NPN) je GPIO; je Sonde GPIO, Prozentstufe, Spannung (Modus 2)
  String unit;
  uint8_t mode = 1;
  int8_t pins[SENS_PROBES];
  uint8_t pct[SENS_PROBES];
  uint16_t mv[SENS_PROBES];
  // nur Luefter: p1 = PWM-Ausgang, p2 = Tacho (-1 = keiner); mode 1 = 4-polig, 2 = 3-polig, 3 = 2-polig;
  // a = ein ab °C, b = volle Leistung ab °C, c = Mindestleistung %, d = Anlaufzeit s; src = Punkt der Temperatur
  // (Satellit: Punkt-ID wie "temp1", Panel: Schluessel wie "satio:Kueche/temp1"); hz = PWM-Frequenz (4-polig 25 kHz)
  String src;
  uint16_t hz = 25000;
  Cfg() {
    for (int k = 0; k < SENS_PROBES; k++) {
      pins[k] = -1;
      pct[k] = (uint8_t)((k + 1) * 20);
      mv[k] = 0;
    }
  }
};
struct Sc16Cfg {
  uint8_t addr = 0;            // 0 = kein Baustein an dieser Stelle (Stelle n = UART 10+2n / 11+2n)
  float mhz = 14.7456f;        // Quarz
};
struct All {
  int8_t sda = -1, scl = -1;   // I2C (ohne OLED einstellbar; -1 = Standard des Boards)
  Cfg s[SAT_SENS_MAX];
  Sc16Cfg sc[SC16_MAX];
};
// s_all (Einstellungen) liegt in Data, siehe unten
// Abbild der SC16IS752-Einstellung zum Lesen ohne Sperre (andere Tasks: GPS, Votronic, RS485)
volatile uint8_t s_sc_addr[SC16_MAX];
volatile uint32_t s_sc_hz[SC16_MAX];
volatile bool s_bus_ok = false;   // I2C-Bus der Sensoren laeuft

// Vorgaben je Typ (beim Anlegen): a/b/c/d
void defaults(Cfg &c) {
  c.a = c.b = c.c = c.d = 0;
  switch (c.type) {
    case ST_INA219:
    case ST_INA226: c.a = 100; break;                 // Shunt in Milliohm (Module: R100 = 0,1 Ohm)
    case ST_HX711: c.a = 21000; c.d = 11; break;      // Zaehlwerte je kg (grob, kalibrieren!), Inhalt voll (kg)
    case ST_US: c.a = 25; c.b = 100; break;           // Abstand bei voll / leer (cm)
    case ST_FLOW: c.a = 450; break;                   // Impulse je Liter (YF-S201); b = Tankgroesse in l (0 = nur zaehlen)
    case ST_OHM: c.a = 330; c.b = 240; c.c = 33; break;   // Vorwiderstand, Ohm bei leer, Ohm bei voll (EU-Geber)
    case ST_ADS1115: c.a = c.b = c.c = c.d = 1; break;     // Faktor je Kanal A0–A3 (Spannungsteiler), 0 = Kanal aus
    case ST_DS18B20: c.b = 1; break;                       // a = Korrektur (°C), b = Zahl der Fuehler (1..4)
    case ST_ANALOG: c.c = 3000; c.d = 100; c.mode = 1; break;   // Punkt 1: a mV = b, Punkt 2: c mV = d; 1 Nachkommastelle
    case ST_PROBE: c.mode = 1; break;                      // a = Spannung ohne Kontakt (Modus 2)
    case ST_INPUT: c.a = 1; c.mode = 1; break;             // a = Pull-up an; mode 1 = zu/offen, 2 = an/aus
    case ST_RTC: c.mode = 1; break;                        // mode 1 = DS3231, 2 = DS1307
    case ST_FAN: c.mode = 1; c.a = 30; c.b = 39; c.c = 20; c.hz = 25000; break;   // 4-polig, 30..39 °C (Absorber), mind. 20 %
    default: break;
  }
}

struct State {
  float v[4] = {NAN, NAN, NAN, NAN};
  bool ok = false;
  String status;
  uint32_t ms = 0;
  bool init = false;
  float raw = NAN;       // Rohwert fuer "uebernehmen" (cm, Ohm, Zaehlwert)
  // BME280-Kalibrierung
  uint16_t T1 = 0, P1 = 0;
  int16_t T2 = 0, T3 = 0, P2 = 0, P3 = 0, P4 = 0, P5 = 0, P6 = 0, P7 = 0, P8 = 0, P9 = 0, H2 = 0, H4 = 0, H5 = 0;
  uint8_t H1 = 0, H3 = 0;
  int8_t H6 = 0;
#if SENS_PANEL_IO
  uint8_t rom[4][8] = {};   // DS18B20: gefundene Fuehler (nach Adresse sortiert)
  uint8_t nrom = 0;
  uint32_t t_ms = 0;        // DS18B20: Messung gestartet; Tanksonden: letzte Messung
  uint8_t in_cnt = 0;       // Kontakt: gleiche abweichende Lesungen (Entprellen)
#endif
#if SENS_FAN
  // Luefter: v[0] Drehzahl, v[1] Leistung (Soll), v[2] Temperatur der Quelle
  bool fan_pwm = false, fan_run = false, fan_win = false, fan_fault = false;
  uint8_t fan_pct = 0, fan_out = 0;              // Soll-Leistung, ausgegebene Leistung (Anlauf/Messfenster 100 %)
  uint8_t fan_bits = 10;                         // tatsaechliche PWM-Aufloesung (je nach Chip/LEDC-Takt 10..8 Bit)
  uint32_t fan_kick = 0, fan_stall = 0, fan_meas = 0;   // Anlauf bis, Stillstand seit, letzte Drehzahlmessung
#endif
};
// Einstellungen, Messzustand und Durchfluss-Zaehler in einem Block (Panel: ~4,5 KB). Am Panel wird er erst beim
// ersten Zugriff angelegt – im PSRAM, wenn vorhanden, sonst im internen RAM. Der Satellit (kein PSRAM, Flash knapp)
// behaelt ihn fest im RAM. Was der Interrupt anfasst (s_pulses), bleibt ausserhalb: kein PSRAM im Interrupt.
struct Data {
  All all;
  State st[SAT_SENS_MAX];
#if SENS_FLOW
  double liters[SAT_SENS_MAX] = {};          // gesamt (in NVS gesichert)
  uint32_t flow_last[SAT_SENS_MAX] = {}, flow_ms[SAT_SENS_MAX] = {};
  double saved[SAT_SENS_MAX] = {};
  // Wassertank (Tankgroesse c.b > 0): Inhalt in l, zaehlt mit dem Durchfluss herunter (in NVS gesichert, < 0 = unbekannt)
  double tank[SAT_SENS_MAX] = {}, tsaved[SAT_SENS_MAX] = {};
  // Verbrauch heute/gestern (l, in NVS gesichert); dkey = Tag von today (Tage seit 1970, Ortszeit; 0 = Uhr unbekannt)
  double today[SAT_SENS_MAX] = {}, yday[SAT_SENS_MAX] = {}, dsaved[SAT_SENS_MAX] = {};
  int32_t dkey[SAT_SENS_MAX] = {}, ksaved[SAT_SENS_MAX] = {};
  uint32_t rate_p[SAT_SENS_MAX] = {};   // Impulse am Anfang des Durchfluss-Fensters (Fensterbeginn = flow_ms)
#endif
#if SENS_FAN
  uint8_t fan_man[SAT_SENS_MAX] = {}, fan_hp[SAT_SENS_MAX] = {};   // Luefter von Hand (1) mit Leistung % (NVS fm/fp)
#endif
};
#if PANEL_SATELLITE
Data s_data;
inline Data &dat() { return s_data; }
#else
std::atomic<Data *> s_data{nullptr};
// Anlegen beim ersten Zugriff (auch vor sat_sens_begin, z. B. aus der Weboberflaeche); treffen sich zwei Tasks,
// gewinnt einer und der andere gibt seinen Block wieder frei
Data &dat_new() {
  void *m = heap_caps_malloc_prefer(sizeof(Data), 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
  if (!m) abort();   // wie operator new: ohne diesen Block geht nichts
  Data *n = new (m) Data();
  Data *d = nullptr;
  if (s_data.compare_exchange_strong(d, n, std::memory_order_acq_rel)) return *n;
  n->~Data();
  heap_caps_free(m);
  return *d;
}
inline Data &dat() {
  Data *d = s_data.load(std::memory_order_acquire);
  return d ? *d : dat_new();
}
#endif
// die bisherigen Namen bleiben (nur der Speicherort ist anders)
#define s_all (dat().all)
#define s_st (dat().st)
#if SENS_FLOW
#define s_liters (dat().liters)
#define s_flow_last (dat().flow_last)
#define s_flow_ms (dat().flow_ms)
#define s_saved (dat().saved)
#define s_tank (dat().tank)
#define s_tsaved (dat().tsaved)
#define s_today (dat().today)
#define s_yday (dat().yday)
#define s_dsaved (dat().dsaved)
#define s_dkey (dat().dkey)
#define s_ksaved (dat().ksaved)
#define s_rate_p (dat().rate_p)
#endif
uint32_t s_ver = 1, s_meas_ms = 0, s_fast_ms = 0;
bool s_fans = false;   // mindestens ein Luefter eingerichtet (setup_all)
SemaphoreHandle_t s_mtx = nullptr;
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};

// ---------------------------------------------------------------- I2C
int8_t bus_sda() {
#if !PANEL_SATELLITE
  return s_all.sda;   // Panel: -1 = I2C-Stecker des P4
#elif SAT_OLED
  return SAT_OLED_SDA;
#else
  return s_all.sda >= 0 ? s_all.sda : SDA;
#endif
}
int8_t bus_scl() {
#if !PANEL_SATELLITE
  return s_all.scl;
#elif SAT_OLED
  return SAT_OLED_SCL;
#else
  return s_all.scl >= 0 ? s_all.scl : SCL;
#endif
}
// Panel mit P4 ohne eigene Pins: ueber den I2C-Stecker des Boards (gesperrt gegen Touch und Uhr)
#if !PANEL_SATELLITE && BOARD_P4
#define SENS_BOARD_BUS (!s_w1)
#else
#define SENS_BOARD_BUS false
#endif
bool any_sc16(const All &a) {
#if SENS_SC16
  for (auto &x : a.sc)
    if (x.addr) return true;
#endif
  (void)a;
  return false;
}
bool any_i2c(const All &a) {
  for (auto &c : a.s)
    if (c.type && type_info(c.type) && type_info(c.type)->i2c) return true;
  return any_sc16(a);
}
uint8_t addr_of(const Cfg &c) { return c.addr ? c.addr : (type_info(c.type) ? type_info(c.type)->addr : 0); }
bool i2c_w(uint8_t a, const uint8_t *d, size_t n) {
#if !PANEL_SATELLITE && BOARD_P4
  if (SENS_BOARD_BUS) return board_i2c_write(a, d, n);
#endif
  SENS_WIRE.beginTransmission(a);
  SENS_WIRE.write(d, n);
  return SENS_WIRE.endTransmission() == 0;
}
bool i2c_cmd16(uint8_t a, uint16_t cmd) {
  uint8_t b[2] = {(uint8_t)(cmd >> 8), (uint8_t)cmd};
  return i2c_w(a, b, 2);
}
bool i2c_r(uint8_t a, uint8_t *d, size_t n) {
#if !PANEL_SATELLITE && BOARD_P4
  if (SENS_BOARD_BUS) return board_i2c_read(a, -1, d, n);
#endif
  if (SENS_WIRE.requestFrom((int)a, (int)n) != (int)n) return false;
  for (size_t i = 0; i < n; i++) d[i] = SENS_WIRE.read();
  return true;
}
bool reg_r(uint8_t a, uint8_t reg, uint8_t *d, size_t n) {
#if !PANEL_SATELLITE && BOARD_P4
  if (SENS_BOARD_BUS) return board_i2c_read(a, reg, d, n);
#endif
  SENS_WIRE.beginTransmission(a);
  SENS_WIRE.write(reg);
  if (SENS_WIRE.endTransmission(false) != 0) return false;
  return i2c_r(a, d, n);
}
bool reg_w8(uint8_t a, uint8_t reg, uint8_t v) {
  uint8_t b[2] = {reg, v};
  return i2c_w(a, b, 2);
}
bool reg_w16(uint8_t a, uint8_t reg, uint16_t v) {
  uint8_t b[3] = {reg, (uint8_t)(v >> 8), (uint8_t)v};
  return i2c_w(a, b, 3);
}
// Sensirion-Pruefsumme (CRC-8, Polynom 0x31, Start 0xFF)
uint8_t crc8(const uint8_t *d) {
  uint8_t c = 0xFF;
  for (int i = 0; i < 2; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = c & 0x80 ? (c << 1) ^ 0x31 : c << 1;
  }
  return c;
}
float temp_hum_ok(State &s, float t, float h, float off) {   // Werte setzen, liefert t
  s.v[0] = t + off;
  s.v[1] = h;
  s.ok = true;
  return t;
}

// ---------------------------------------------------------------- Treiber
#if SENS_BH1750
// BH1750 (GY-302): einschalten, Dauermessung hohe Aufloesung (1 lx, 120 ms), Wert / 1,2 = lx
bool bh_init(const Cfg &c, State &) {
  uint8_t on = 0x01, cont = 0x10;
  return i2c_w(addr_of(c), &on, 1) && i2c_w(addr_of(c), &cont, 1);
}
bool bh_read(const Cfg &c, State &s) {
  uint8_t b[2];
  if (!i2c_r(addr_of(c), b, 2)) return false;
  s.v[0] = ((b[0] << 8) | b[1]) / 1.2f;
  s.ok = true;
  return true;
}
#endif

#if SENS_RTC
// Uhrenmodul DS3231 (z. B. ZS-042, mit Temperaturfuehler) bzw. DS1307 (Tiny RTC), Adresse 0x68 (seit 0.2.41, Beta).
// Das Modul haelt UTC. Beim Einrichten und bei jeder Messung: Zeit uebernehmen, solange das Geraet noch keine gueltige
// Uhrzeit hat (Internet und eingebauter Uhrenchip kommen beim Start vorher und haben damit Vorrang). Stellt das Geraet
// seine Uhr (Internet, Browser, von Hand, GPS, Panel -> Satellit), setzt sat_sens_rtc_store() eine Marke, und die
// naechste Messung schreibt die Zeit ins Modul (I2C nur aus dem Sensor-Task).
volatile bool s_rtc_store = false;
bool rtc_time_ok() { return time(nullptr) > 1700000000; }
uint8_t rtc_bcd(int v) { return (uint8_t)((v / 10) << 4 | (v % 10)); }
int rtc_unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
long rtc_days(int y, int m, int d) {   // Tage seit 1970-01-01
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;
  long doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
// 1 = Zeit gelesen, 0 = Uhr steht (Batterie leer/nie gestellt) oder unplausibel, -1 = antwortet nicht
int rtc_get(const Cfg &c, time_t &utc) {
  uint8_t a = addr_of(c), r[7];
  if (!reg_r(a, 0x00, r, 7)) return -1;
  if (c.mode == 2) {
    if (r[0] & 0x80) return 0;   // DS1307: Uhr angehalten (CH)
  } else {
    uint8_t st;
    if (!reg_r(a, 0x0F, &st, 1)) return -1;
    if (st & 0x80) return 0;     // DS3231: Oszillator stand still (OSF)
  }
  int hr = (r[2] & 0x40) ? rtc_unbcd(r[2] & 0x1F) % 12 + ((r[2] & 0x20) ? 12 : 0) : rtc_unbcd(r[2] & 0x3F);
  int y = 2000 + rtc_unbcd(r[6]), mo = rtc_unbcd(r[5] & 0x1F), d = rtc_unbcd(r[4] & 0x3F);
  int mi = rtc_unbcd(r[1] & 0x7F), se = rtc_unbcd(r[0] & 0x7F);
  if (mo < 1 || mo > 12 || d < 1 || d > 31 || hr > 23 || mi > 59 || se > 59) return 0;
  utc = (time_t)(rtc_days(y, mo, d) * 86400L + hr * 3600L + mi * 60L + se);
  return utc > 1700000000 ? 1 : 0;
}
bool rtc_put(const Cfg &c, time_t utc) {
  struct tm tm;
  gmtime_r(&utc, &tm);
  uint8_t a = addr_of(c);
  // Sekunden Bit 7 = 0 (DS1307 laeuft), Stunden Bit 6 = 0 (24 h)
  uint8_t w[8] = {0x00, rtc_bcd(tm.tm_sec), rtc_bcd(tm.tm_min), rtc_bcd(tm.tm_hour), (uint8_t)(tm.tm_wday + 1),
                  rtc_bcd(tm.tm_mday), rtc_bcd(tm.tm_mon + 1), rtc_bcd(tm.tm_year % 100)};
  if (!i2c_w(a, w, sizeof(w))) return false;
  if (c.mode != 2) {   // DS3231: Oszillator auch an der Batterie (EOSC = 0), Merker OSF loeschen
    uint8_t v;
    if (reg_r(a, 0x0E, &v, 1)) {
      uint8_t x[2] = {0x0E, (uint8_t)(v & 0x7F)};
      i2c_w(a, x, 2);
    }
    if (reg_r(a, 0x0F, &v, 1)) {
      uint8_t x[2] = {0x0F, (uint8_t)(v & 0x7F)};
      i2c_w(a, x, 2);
    }
  }
  return true;
}
void rtc_apply(time_t t) {
#if PANEL_SATELLITE
  struct timeval tv = {t, 0};
  settimeofday(&tv, nullptr);
  log_i("Uhrzeit aus dem Uhrenmodul übernommen");
#else
  net_set_time_module(t);
#endif
}
bool rtc_read(const Cfg &c, State &s) {
  if (s_rtc_store && rtc_time_ok()) {
    s_rtc_store = false;
    if (rtc_put(c, time(nullptr))) log_i("Uhrenmodul gestellt");
  }
  time_t t = 0;
  int r = rtc_get(c, t);
  if (r < 0) {
    s.status = "";
    return false;
  }
  if (r == 0) {
    if (rtc_time_ok() && rtc_put(c, time(nullptr))) {   // Uhr stand: mit der bekannten Zeit stellen
      log_i("Uhrenmodul stand still – neu gestellt");
      s.status = "Uhr neu gestellt";
    } else {
      s.status = "Uhr steht (Batterie leer oder nie gestellt) – wird gestellt, sobald die Uhrzeit bekannt ist";
    }
  } else {
    if (!rtc_time_ok()) rtc_apply(t);
    char b[40];
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(b, sizeof(b), "Uhr läuft (%H:%M:%S)", &tm);
    s.status = b;
  }
  s.v[0] = NAN;
  uint8_t tb[2];
  if (c.mode != 2 && reg_r(addr_of(c), 0x11, tb, 2)) s.v[0] = (int8_t)tb[0] + (tb[1] >> 6) * 0.25f;   // DS3231
  s.ok = true;
  return true;
}
#endif

#if SENS_AGS10
// AGS10: Register 0x00 = Status, TVOC (24 Bit, ppb), CRC-8 (0x31, Start 0xFF). Braucht I2C bis 15 kHz.
bool ags_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), reg = 0x00, b[5];
  if (!i2c_w(a, &reg, 1)) {
    s.status = "antwortet nicht – braucht langsamen I²C: eigene Pins für SDA/SCL eintragen";
    return false;
  }
  delay(30);
  if (!i2c_r(a, b, 5)) return false;
  uint8_t crc = 0xFF;
  for (int i = 0; i < 4; i++) {
    crc ^= b[i];
    for (int k = 0; k < 8; k++) crc = crc & 0x80 ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
  }
  if (crc != b[4]) {
    s.status = "Prüfsumme falsch – I²C zu schnell?";
    return false;
  }
  if (b[0] & 0x01) {
    s.status = "heizt vor (ca. 2 min)";
    return false;
  }
  s.v[0] = (float)((uint32_t)b[1] << 16 | b[2] << 8 | b[3]);
  s.ok = true;
  return true;
}
#endif

#if SENS_BME680
// BME680: Formeln (Gleitkomma) aus dem Bosch-Datenblatt, eigene Umsetzung. Einzelmessung (forced) mit Heizplatte
// 320 °C / 150 ms. Kein IAQ-Index (der braucht die geschlossene Bosch-Bibliothek BSEC) – nur der Gaswiderstand.
struct B68 {
  float t1, t2, t3, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, h1, h2, h3, h4, h5, h6, h7, g1, g2, g3;
  int heat_range, heat_val, sw_err;
  uint8_t res_heat;
};
B68 *s_b68[SAT_SENS_MAX];   // Kalibrierung, erst beim Einrichten angelegt
bool b68_init(int i, const Cfg &c, State &s) {
  uint8_t a = addr_of(c), id = 0;
  if (!reg_r(a, 0xD0, &id, 1)) return false;
  if (id != 0x61) {
    s.status = "unbekannter Chip " + String(id, HEX) + (id == 0x60 ? " (BME280 – Typ BME280 wählen)" : "");
    return false;
  }
  reg_w8(a, 0xE0, 0xB6);   // Reset
  delay(10);
  uint8_t c1[25], c2[16], x[5];
  if (!reg_r(a, 0x89, c1, 25) || !reg_r(a, 0xE1, c2, 16) || !reg_r(a, 0x00, x, 5)) return false;
  auto R = [&](int reg) -> uint8_t { return reg >= 0xE1 ? c2[reg - 0xE1] : c1[reg - 0x89]; };
  auto U16 = [&](int lsb) -> float { return (float)(uint16_t)(R(lsb) | R(lsb + 1) << 8); };
  auto S16 = [&](int lsb) -> float { return (float)(int16_t)(R(lsb) | R(lsb + 1) << 8); };
  auto S8 = [&](int reg) -> float { return (float)(int8_t)R(reg); };
  if (!s_b68[i]) s_b68[i] = new B68();
  B68 &k = *s_b68[i];
  k.t1 = U16(0xE9); k.t2 = S16(0x8A); k.t3 = S8(0x8C);
  k.p1 = U16(0x8E); k.p2 = S16(0x90); k.p3 = S8(0x92); k.p4 = S16(0x94); k.p5 = S16(0x96);
  k.p6 = S8(0x99); k.p7 = S8(0x98); k.p8 = S16(0x9C); k.p9 = S16(0x9E); k.p10 = (float)R(0xA0);
  k.h1 = (float)((R(0xE3) << 4) | (R(0xE2) & 0x0F));
  k.h2 = (float)((R(0xE1) << 4) | (R(0xE2) >> 4));
  k.h3 = S8(0xE4); k.h4 = S8(0xE5); k.h5 = S8(0xE6); k.h6 = (float)R(0xE7); k.h7 = S8(0xE8);
  k.g1 = S8(0xED); k.g2 = S16(0xEB); k.g3 = S8(0xEE);
  k.heat_val = (int8_t)x[0];
  k.heat_range = (x[2] & 0x30) >> 4;
  k.sw_err = ((int8_t)(x[4] & 0xF0)) >> 4;
  // Heizwiderstand fuer 320 °C bei 25 °C Umgebung
  float v1 = k.g1 / 16.0f + 49.0f, v2 = (k.g2 / 32768.0f) * 0.0005f + 0.00235f, v3 = k.g3 / 1024.0f;
  float v5 = v1 * (1.0f + v2 * 320.0f) + v3 * 25.0f;
  int rh = (int)(3.4f * ((v5 * (4.0f / (4.0f + k.heat_range)) * (1.0f / (1.0f + k.heat_val * 0.002f))) - 25));
  k.res_heat = (uint8_t)constrain(rh, 0, 255);
  return true;
}
bool b68_read(int i, const Cfg &c, State &s) {
  if (!s_b68[i]) return false;
  const B68 &k = *s_b68[i];
  uint8_t a = addr_of(c);
  // Feuchte x1, Heizplatte, Wartezeit 150 ms (0x65), Gasmessung an, dann Temperatur x2 / Druck x4 / Einzelmessung
  if (!reg_w8(a, 0x72, 0x01) || !reg_w8(a, 0x5A, k.res_heat) || !reg_w8(a, 0x64, 0x65) || !reg_w8(a, 0x71, 0x10) ||
      !reg_w8(a, 0x74, (2 << 5) | (3 << 2) | 1))
    return false;
  uint8_t d[15];
  uint32_t t0 = millis();
  do {
    delay(30);
    if (!reg_r(a, 0x1D, d, 15)) return false;
  } while (!(d[0] & 0x80) && millis() - t0 < 600);
  if (!(d[0] & 0x80)) return false;
  double tadc = (double)((uint32_t)d[5] << 12 | d[6] << 4 | d[7] >> 4);
  double padc = (double)((uint32_t)d[2] << 12 | d[3] << 4 | d[4] >> 4);
  double hadc = (double)(d[8] << 8 | d[9]);
  int gadc = d[13] << 2 | d[14] >> 6, gr = d[14] & 0x0F;
  bool gok = (d[14] & 0x30) == 0x30;   // gueltig + Heizplatte stabil
  double v1 = (tadc / 16384.0 - k.t1 / 1024.0) * k.t2;
  double v2 = (tadc / 131072.0 - k.t1 / 8192.0) * (tadc / 131072.0 - k.t1 / 8192.0) * (k.t3 * 16.0);
  double tf = v1 + v2, t = tf / 5120.0;
  v1 = tf / 2.0 - 64000.0;
  v2 = v1 * v1 * (k.p6 / 131072.0) + v1 * k.p5 * 2.0;
  v2 = v2 / 4.0 + k.p4 * 65536.0;
  v1 = ((k.p3 * v1 * v1) / 16384.0 + k.p2 * v1) / 524288.0;
  v1 = (1.0 + v1 / 32768.0) * k.p1;
  double p = NAN;
  if (v1 != 0) {
    p = (1048576.0 - padc - v2 / 4096.0) * 6250.0 / v1;
    double w1 = k.p9 * p * p / 2147483648.0, w2 = p * (k.p8 / 32768.0), q = p / 256.0;
    p += (w1 + w2 + q * q * q * (k.p10 / 131072.0) + k.p7 * 128.0) / 16.0;
  }
  double hv1 = hadc - (k.h1 * 16.0 + (k.h3 / 2.0) * t);
  double hv2 = hv1 * ((k.h2 / 262144.0) * (1.0 + (k.h4 / 16384.0) * t + (k.h5 / 1048576.0) * t * t));
  double h = hv2 + (k.h6 / 16384.0 + (k.h7 / 2097152.0) * t) * hv2 * hv2;
  static const float K1[16] = {0, 0, 0, 0, 0, -1, 0, -0.8f, 0, 0, -0.2f, -0.5f, 0, -1, 0, 0};
  static const float K2[16] = {0, 0, 0, 0, 0.1f, 0.7f, 0, -0.8f, -0.1f, 0, 0, 0, 0, 0, 0, 0};
  double g = NAN;
  if (gok) {
    double gv1 = 1340.0 + 5.0 * k.sw_err, gv2 = gv1 * (1.0 + K1[gr] / 100.0), gv3 = 1.0 + K2[gr] / 100.0;
    g = 1.0 / (gv3 * 0.000000125 * (double)(1u << gr) * ((gadc - 512.0) / gv2 + 1.0));
  }
  temp_hum_ok(s, (float)t, constrain((float)h, 0.0f, 100.0f), c.a);
  s.v[2] = isnan(p) ? NAN : (float)(p / 100.0);
  s.v[3] = isnan(g) ? NAN : (float)(g / 1000.0);   // kOhm
  return true;
}
#endif

#if SENS_BME280
bool bme_init(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), id = 0, b[26];
  if (!reg_r(a, 0xD0, &id, 1)) return false;
  if (id != 0x60 && id != 0x58) {
    s.status = "unbekannter Chip " + String(id, HEX);
    return false;
  }
  if (!reg_r(a, 0x88, b, 26)) return false;
  auto u16 = [&](int i) { return (uint16_t)(b[i] | b[i + 1] << 8); };
  s.T1 = u16(0); s.T2 = (int16_t)u16(2); s.T3 = (int16_t)u16(4);
  s.P1 = u16(6); s.P2 = (int16_t)u16(8); s.P3 = (int16_t)u16(10); s.P4 = (int16_t)u16(12); s.P5 = (int16_t)u16(14);
  s.P6 = (int16_t)u16(16); s.P7 = (int16_t)u16(18); s.P8 = (int16_t)u16(20); s.P9 = (int16_t)u16(22);
  s.H1 = b[25];
  if (id == 0x60) {
    uint8_t h[7];
    if (!reg_r(a, 0xE1, h, 7)) return false;
    s.H2 = (int16_t)(h[0] | h[1] << 8);
    s.H3 = h[2];
    s.H4 = (int16_t)((int8_t)h[3] * 16 | (h[4] & 0x0F));
    s.H5 = (int16_t)((int8_t)h[5] * 16 | (h[4] >> 4));
    s.H6 = (int8_t)h[6];
  }
  reg_w8(a, 0xF5, 0x00);   // kein Filter
  return true;
}
// Einzelmessung (Forced Mode): wenig Eigenerwaermung
bool bme_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), b[8];
  if (c.type == ST_BME280) reg_w8(a, 0xF2, 0x01);   // Feuchte x1
  reg_w8(a, 0xF4, 0x25);                            // Temp x1, Druck x1, Forced
  delay(12);
  if (!reg_r(a, 0xF7, b, 8)) return false;
  int32_t adc_P = (int32_t)b[0] << 12 | b[1] << 4 | b[2] >> 4, adc_T = (int32_t)b[3] << 12 | b[4] << 4 | b[5] >> 4;
  int32_t adc_H = b[6] << 8 | b[7];
  int32_t v1 = ((((adc_T >> 3) - ((int32_t)s.T1 << 1))) * s.T2) >> 11;
  int32_t v2 = (((((adc_T >> 4) - (int32_t)s.T1) * ((adc_T >> 4) - (int32_t)s.T1)) >> 12) * s.T3) >> 14;
  int32_t t_fine = v1 + v2;
  float t = ((t_fine * 5 + 128) >> 8) / 100.0f;
  int64_t p1 = (int64_t)t_fine - 128000, p2 = p1 * p1 * s.P6;
  p2 += (p1 * s.P5) << 17;
  p2 += (int64_t)s.P4 << 35;
  p1 = ((p1 * p1 * s.P3) >> 8) + ((p1 * s.P2) << 12);
  p1 = ((((int64_t)1) << 47) + p1) * s.P1 >> 33;
  float hpa = NAN;
  if (p1) {
    int64_t p = 1048576 - adc_P;
    p = (((p << 31) - p2) * 3125) / p1;
    int64_t q1 = ((int64_t)s.P9 * (p >> 13) * (p >> 13)) >> 25, q2 = ((int64_t)s.P8 * p) >> 19;
    p = ((p + q1 + q2) >> 8) + ((int64_t)s.P7 << 4);
    hpa = p / 25600.0f;
  }
  float h = NAN;
  if (c.type == ST_BME280) {
    int32_t v = t_fine - 76800;
    v = (((((adc_H << 14) - ((int32_t)s.H4 << 20) - ((int32_t)s.H5 * v)) + 16384) >> 15) *
         (((((((v * (int32_t)s.H6) >> 10) * (((v * (int32_t)s.H3) >> 11) + 32768)) >> 10) + 2097152) * (int32_t)s.H2 + 8192) >> 14));
    v = v - (((((v >> 15) * (v >> 15)) >> 7) * (int32_t)s.H1) >> 4);
    v = v < 0 ? 0 : v > 419430400 ? 419430400 : v;
    h = (v >> 12) / 1024.0f;
  }
  s.v[0] = t + c.a;
  s.v[1] = h;
  s.v[2] = hpa;
  s.ok = true;
  return true;
}
#endif

#if SENS_SHT
bool sht_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), b[6];
  if (c.type == ST_SHT3X) {
    if (!i2c_cmd16(a, 0x2400)) return false;   // hohe Wiederholgenauigkeit, ohne Clock-Stretching
    delay(16);
  } else {
    uint8_t cmd = 0xFD;                        // SHT4x: hohe Genauigkeit
    if (!i2c_w(a, &cmd, 1)) return false;
    delay(10);
  }
  if (!i2c_r(a, b, 6) || crc8(b) != b[2] || crc8(b + 3) != b[5]) return false;
  float t = -45 + 175.0f * (b[0] << 8 | b[1]) / 65535.0f;
  float h = c.type == ST_SHT3X ? 100.0f * (b[3] << 8 | b[4]) / 65535.0f : -6 + 125.0f * (b[3] << 8 | b[4]) / 65535.0f;
  temp_hum_ok(s, t, constrain(h, 0.0f, 100.0f), c.a);
  return true;
}
#endif

#if SENS_AHT20
bool aht_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), st = 0, b[7];
  if (!i2c_r(a, &st, 1)) return false;
  if (!(st & 0x08)) {   // nicht kalibriert: initialisieren
    uint8_t init[3] = {0xBE, 0x08, 0x00};
    i2c_w(a, init, 3);
    delay(10);
  }
  uint8_t trig[3] = {0xAC, 0x33, 0x00};
  if (!i2c_w(a, trig, 3)) return false;
  delay(80);
  if (!i2c_r(a, b, 7) || (b[0] & 0x80)) return false;   // noch beschaeftigt
  uint32_t hr = (uint32_t)b[1] << 12 | b[2] << 4 | b[3] >> 4, tr = (uint32_t)(b[3] & 0x0F) << 16 | b[4] << 8 | b[5];
  temp_hum_ok(s, tr / 1048576.0f * 200 - 50, hr / 1048576.0f * 100, c.a);
  return true;
}
#endif

#if SENS_SCD4X
bool scd_init(const Cfg &c, State &) {
  uint8_t a = addr_of(c);
  i2c_cmd16(a, 0x3F86);   // laufende Messung stoppen (falls von vorher)
  delay(500);
  return i2c_cmd16(a, 0x21B1);   // Messung alle 5 s
}
bool scd_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), r[3], b[9];
  if (!i2c_cmd16(a, 0xE4B8)) return false;   // Daten bereit?
  delay(1);
  if (!i2c_r(a, r, 3) || crc8(r) != r[2]) return false;
  if (!((r[0] << 8 | r[1]) & 0x07FF)) return s.ok;   // noch kein neuer Wert: alten behalten
  if (!i2c_cmd16(a, 0xEC05)) return false;
  delay(1);
  if (!i2c_r(a, b, 9) || crc8(b) != b[2] || crc8(b + 3) != b[5] || crc8(b + 6) != b[8]) return false;
  s.v[0] = b[0] << 8 | b[1];
  s.v[1] = -45 + 175.0f * (b[3] << 8 | b[4]) / 65536.0f + c.a;
  s.v[2] = 100.0f * (b[6] << 8 | b[7]) / 65536.0f;
  s.ok = true;
  return true;
}
#endif

#if SENS_INA
bool ina_init(const Cfg &c, State &) {
  uint8_t a = addr_of(c);
  // INA219: 32 V, +-320 mV, 12 Bit, dauernd; INA226: 16-fach gemittelt, 1,1 ms, dauernd
  return reg_w16(a, 0x00, c.type == ST_INA219 ? 0x399F : 0x4527);
}
bool ina_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), b[2];
  if (!reg_r(a, 0x01, b, 2)) return false;
  int16_t sh = (int16_t)(b[0] << 8 | b[1]);
  if (!reg_r(a, 0x02, b, 2)) return false;
  uint16_t bus = b[0] << 8 | b[1];
  float v = c.type == ST_INA219 ? (bus >> 3) * 0.004f : bus * 0.00125f;
  float vsh = c.type == ST_INA219 ? sh * 10e-6f : sh * 2.5e-6f;
  float ohm = (c.a > 0 ? c.a : 100) / 1000.0f;
  float amp = vsh / ohm * (c.inv ? -1 : 1);
  s.v[0] = v;
  s.v[1] = amp;
  s.v[2] = v * amp;
  s.ok = true;
  return true;
}
#endif

#if SENS_ADS1115
// ADS1115: 16 Bit, Einzelmessung je Kanal gegen Masse (A0–A3), Messbereich +-4,096 V (Eingaenge aber nie ueber VDD),
// 128 Messungen/s. Wert = Spannung am Eingang x Faktor (Spannungsteiler (R1+R2)/R2). Mittel aus 4 Messungen.
const float *ads_fac(const Cfg &c, int ch) { return ch == 0 ? &c.a : ch == 1 ? &c.b : ch == 2 ? &c.c : &c.d; }
bool ads_conv(uint8_t a, int ch, float &v) {
  // OS=1 (starten), MUX=100+ch (AINx gegen GND), PGA=001 (+-4,096 V), MODE=1 (einzeln), DR=100 (128/s), Comparator aus
  uint16_t cfg = 0x8000 | (uint16_t)(4 + ch) << 12 | 0x0200 | 0x0100 | 0x0080 | 0x0003;
  if (!reg_w16(a, 0x01, cfg)) return false;
  uint8_t b[2];
  uint32_t t0 = millis();
  do {   // warten, bis die Wandlung fertig ist (Bit 15 des Config-Registers = 1)
    delay(2);
    if (!reg_r(a, 0x01, b, 2)) return false;
  } while (!(b[0] & 0x80) && millis() - t0 < 50);
  if (!reg_r(a, 0x00, b, 2)) return false;
  v = (int16_t)(b[0] << 8 | b[1]) * (4.096f / 32768.0f);
  return true;
}
bool ads_read(const Cfg &c, State &s) {
  uint8_t a = addr_of(c);
  bool any = false;
  for (int ch = 0; ch < 4; ch++) {
    float f = *ads_fac(c, ch);
    s.v[ch] = NAN;
    if (f == 0) continue;
    float sum = 0, v;
    int n = 0;
    for (int k = 0; k < 4; k++)
      if (ads_conv(a, ch, v)) sum += v, n++;
    if (!n) return false;
    s.v[ch] = sum / n * f;
    any = true;
  }
  s.ok = any;
  return true;
}
#endif

#if SENS_MPU
// MPU-6050 (auch MPU-6500/9250-Nachbauten): aufwecken, Tiefpass ~10 Hz, Messbereich +-2 g. Gemessen wird alle 0,2 s
// (sat_sens_loop), Wert = geglaettete Beschleunigung x/y/z in g -> Wasserwaage (sat_sens_accel), keine Punkte.
bool mpu_init(const Cfg &c, State &s) {
  uint8_t a = addr_of(c), who = 0;
  if (!reg_r(a, 0x75, &who, 1)) return false;   // WHO_AM_I: 0x68, Nachbauten 0x70/0x71/0x73 – nur Antwort zaehlt
  s.v[0] = s.v[1] = s.v[2] = NAN;
  return reg_w8(a, 0x6B, 0x00) && reg_w8(a, 0x1A, 0x05) && reg_w8(a, 0x1C, 0x00);
}
bool mpu_read(const Cfg &c, State &s) {
  uint8_t b[6];
  if (!reg_r(addr_of(c), 0x3B, b, 6)) return false;
  for (int k = 0; k < 3; k++) {
    float g = (int16_t)((b[2 * k] << 8) | b[2 * k + 1]) / 16384.0f;
    s.v[k] = isnan(s.v[k]) ? g : s.v[k] + 0.2f * (g - s.v[k]);   // glaetten: Tueren, Schritte im Fahrzeug
  }
  s.ok = true;
  return true;
}
#endif

#if SENS_PANEL_IO
// ---- DS18B20 am 1-Wire-Bus (eigene Umsetzung wie in sat_io.cpp, ohne Bibliothek). Nicht blockierend: jede Messung
// liest das Ergebnis der vorigen Wandlung (750 ms) und startet die naechste – kein Warten mit gesperrtem Bus.
int s_owp = -1;
portMUX_TYPE s_ow_mux = portMUX_INITIALIZER_UNLOCKED;
inline void ow_low() { gpio_set_level((gpio_num_t)s_owp, 0); }
inline void ow_rel() { gpio_set_level((gpio_num_t)s_owp, 1); }
inline int ow_rd() { return gpio_get_level((gpio_num_t)s_owp); }
void ow_setup(int pin) {
  s_owp = pin;
  if (pin < 0) return;
  gpio_reset_pin((gpio_num_t)pin);
  gpio_set_direction((gpio_num_t)pin, GPIO_MODE_INPUT_OUTPUT_OD);
  gpio_set_pull_mode((gpio_num_t)pin, GPIO_PULLUP_ONLY);
  gpio_set_level((gpio_num_t)pin, 1);
}
bool ow_reset() {
  if (s_owp < 0) return false;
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
void ow_wbit(bool b) {
  portENTER_CRITICAL(&s_ow_mux);
  ow_low();
  delayMicroseconds(b ? 6 : 60);
  ow_rel();
  delayMicroseconds(b ? 64 : 10);
  portEXIT_CRITICAL(&s_ow_mux);
}
bool ow_rbit() {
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
void ow_write(uint8_t v) {
  for (int i = 0; i < 8; i++) ow_wbit((v >> i) & 1);
}
uint8_t ow_read() {
  uint8_t v = 0;
  for (int i = 0; i < 8; i++)
    if (ow_rbit()) v |= 1 << i;
  return v;
}
uint8_t ow_crc(const uint8_t *d, int n) {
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
// Fuehler suchen (Maxim-Suchverfahren), nach Adresse sortiert – feste Reihenfolge "Temperatur 1..4"
bool ds_init(const Cfg &c, State &s) {
  ow_setup(c.p1);
  s.nrom = 0;
  s.t_ms = 0;
  uint8_t rom[8] = {0}, found[8][8];
  int n = 0, last_disc = 0;
  for (int round = 0; round < 8; round++) {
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
    if (ow_crc(rom, 7) == rom[7] && (rom[0] == 0x28 || rom[0] == 0x10 || rom[0] == 0x22)) memcpy(found[n++], rom, 8);
    last_disc = last_zero;
    if (!last_disc) break;
  }
  if (!n) {
    s.status = "kein Fühler gefunden (4,7 kΩ von Daten an 3,3 V?)";
    return false;
  }
  for (int i = 0; i < n; i++)   // sortieren (wenige Eintraege)
    for (int j = i + 1; j < n; j++)
      if (memcmp(found[j], found[i], 8) < 0) {
        uint8_t t[8];
        memcpy(t, found[i], 8);
        memcpy(found[i], found[j], 8);
        memcpy(found[j], t, 8);
      }
  s.nrom = (uint8_t)std::min(n, 4);
  for (int i = 0; i < s.nrom; i++) memcpy(s.rom[i], found[i], 8);
  return true;
}
bool ds_one(const uint8_t *rom, float &t) {
  if (!ow_reset()) return false;
  ow_write(0x55);
  for (int i = 0; i < 8; i++) ow_write(rom[i]);
  ow_write(0xBE);
  uint8_t b[9];
  for (int i = 0; i < 9; i++) b[i] = ow_read();
  if (ow_crc(b, 8) != b[8]) return false;
  int16_t raw = (int16_t)(b[1] << 8 | b[0]);
  t = rom[0] == 0x10 ? raw / 2.0f : raw / 16.0f;
  return t > -56 && t < 126 && !(raw == 0x0550 && rom[0] != 0x10);   // 85 °C = Einschaltwert, noch nicht gemessen
}
bool ds_read(const Cfg &c, State &s) {
  s_owp = c.p1;
  int want = constrain((int)c.b, 1, 4);
  bool any = false;
  if (s.t_ms && millis() - s.t_ms >= 800) {
    for (int j = 0; j < 4; j++) {
      float t;
      if (j < want && j < s.nrom && ds_one(s.rom[j], t)) {
        s.v[j] = t + c.a;
        any = true;
      } else s.v[j] = NAN;
    }
    if (!any) {
      s.init = false;   // beim naechsten Mal neu suchen
      return false;
    }
    s.ok = true;
  }
  if (!ow_reset()) return any;
  ow_write(0xCC);   // alle
  ow_write(0x44);   // messen
  s.t_ms = millis() ? millis() : 1;
  return true;
}

// ---- Analogeingang: Mittel aus 16 Messungen, zwei Punkte (a mV = b, c mV = d), leicht geglaettet
bool ana_read(const Cfg &c, State &s) {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(c.p1);
  s.raw = sum / 16.0f;
  if (c.c == c.a) {
    s.status = "Punkt 1 und 2 brauchen verschiedene mV";
    return false;
  }
  float v = c.b + (s.raw - c.a) * (c.d - c.b) / (c.c - c.a);
  s.v[0] = isnan(s.v[0]) ? v : s.v[0] * 0.5f + v * 0.5f;
  s.ok = true;
  return true;
}

// ---- Tanksonden wie am Satelliten: hoechste Stufe mit Wasserkontakt. Nur alle 60 s und nur kurz bestromt (gegen
// Korrosion); dazwischen bleibt der letzte Wert stehen.
bool probe_read(const Cfg &c, State &s, bool force) {
  if (!force && s.t_ms && millis() - s.t_ms < 60000) return s.ok;
  s.t_ms = millis() ? millis() : 1;
  uint8_t probes = 0, n = 0;
  if (c.mode == 1 || c.mode == 3) {
    if (c.mode == 1 && c.p1 >= 0) {
      pinMode(c.p1, OUTPUT);
      digitalWrite(c.p1, LOW);
    }
    const bool pd = c.mode == 1 && c.inv;
    const int wet = c.inv ? HIGH : LOW;
    for (int p = 0; p < SENS_PROBES; p++)
      if (c.pins[p] >= 0) pinMode(c.pins[p], pd ? INPUT_PULLDOWN : INPUT_PULLUP);
    delay(5);
    uint8_t votes[SENS_PROBES] = {0};
    for (int r = 0; r < 3; r++) {
      for (int p = 0; p < SENS_PROBES; p++)
        if (c.pins[p] >= 0 && digitalRead(c.pins[p]) == wet) votes[p]++;
      delay(2);
    }
    for (int p = 0; p < SENS_PROBES; p++)
      if (c.pins[p] >= 0) pinMode(c.pins[p], INPUT);   // stromlos bis zur naechsten Messung
    if (c.mode == 1 && c.p1 >= 0) pinMode(c.p1, INPUT);
    for (int p = 0; p < SENS_PROBES; p++) {
      if (c.pins[p] < 0) continue;
      n++;
      if (votes[p] >= 2) probes |= 1 << p;
    }
  } else if (c.mode == 2 && c.p1 >= 0) {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(c.p1);
    int mv = sum / 16;
    s.raw = mv;
    int best = -1, best_d = abs(mv - (int)c.a);
    for (int p = 0; p < SENS_PROBES; p++) {
      if (!c.pct[p] || !c.mv[p]) continue;
      n++;
      int d = abs(mv - (int)c.mv[p]);
      if (d < best_d) {
        best_d = d;
        best = p;
      }
    }
    if (best >= 0)
      for (int p = 0; p < SENS_PROBES; p++)
        if (c.pct[p] && c.mv[p] && c.pct[p] <= c.pct[best]) probes |= 1 << p;
  }
  if (!n) {
    s.status = c.mode == 2 ? "noch keine Stufe eingelernt" : "keine Sonde eingetragen";
    s.ok = false;
    return false;
  }
  int pct = 0;
  bool odd = false;
  for (int p = 0; p < SENS_PROBES; p++)
    if (probes & (1 << p)) pct = std::max(pct, (int)c.pct[p]);
  for (int a = 0; a < SENS_PROBES; a++)
    for (int b = 0; b < SENS_PROBES; b++) {
      bool used_b = c.mode == 2 ? (c.pct[b] && c.mv[b]) : c.pins[b] >= 0;
      if ((probes & (1 << a)) && used_b && !(probes & (1 << b)) && c.pct[b] < c.pct[a]) odd = true;
    }
  s.v[0] = pct;
  s.ok = true;
  s.status = odd ? "unplausibel: eine höhere Sonde ist nass, eine niedrigere trocken" : "";
  if (c.mode == 2) s.status += (s.status.isEmpty() ? "" : " · ") + String((int)s.raw) + " mV";
  return true;
}
#endif

#if SENS_DHT22
// DHT22: Start (Leitung 1-2 ms Low), dann 40 Bit; Laenge des High-Pulses = Bitwert. Zeitkritisch (~5 ms gesperrt).
bool dht_read(const Cfg &c, State &s) {
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  int pin = c.p1;
  uint8_t d[5] = {0};
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delay(2);
  bool ok = true;
  auto wait = [&](int level, uint32_t max_us) -> int32_t {
    uint32_t t0 = micros();
    while (digitalRead(pin) == level)
      if (micros() - t0 > max_us) return -1;
    return micros() - t0;
  };
  portENTER_CRITICAL(&mux);
  pinMode(pin, INPUT_PULLUP);
  if (wait(HIGH, 100) < 0 || wait(LOW, 100) < 0 || wait(HIGH, 100) < 0) ok = false;
  for (int i = 0; ok && i < 40; i++) {
    if (wait(LOW, 80) < 0) {
      ok = false;
      break;
    }
    int32_t hi = wait(HIGH, 100);
    if (hi < 0) {
      ok = false;
      break;
    }
    if (hi > 40) d[i / 8] |= 0x80 >> (i % 8);
  }
  portEXIT_CRITICAL(&mux);
  if (!ok || ((d[0] + d[1] + d[2] + d[3]) & 0xFF) != d[4]) return false;
  float h = (d[0] << 8 | d[1]) / 10.0f, t = ((d[2] & 0x7F) << 8 | d[3]) / 10.0f;
  if (d[2] & 0x80) t = -t;
  temp_hum_ok(s, t, h, c.a);
  return true;
}
#endif

#if SENS_HX711
// HX711 Kanal A, Verstaerkung 128: 24 Bit, danach ein Takt. SCK darf nicht laenger als 60 us High sein.
bool hx_raw(const Cfg &c, int32_t &out) {
  static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  const int dt = c.p1, sck = c.p2;   // Kopie: im gesperrten Takt kein Zugriff auf die Einstellung (ggf. PSRAM)
  uint32_t t0 = millis();
  while (digitalRead(dt) == HIGH)
    if (millis() - t0 > 200) return false;   // nicht bereit
  uint32_t v = 0;
  portENTER_CRITICAL(&mux);
  for (int i = 0; i < 25; i++) {
    digitalWrite(sck, HIGH);
    delayMicroseconds(1);
    if (i < 24) v = v << 1 | (digitalRead(dt) ? 1 : 0);
    digitalWrite(sck, LOW);
    delayMicroseconds(1);
  }
  portEXIT_CRITICAL(&mux);
  out = (int32_t)(v << 8) >> 8;   // 24 Bit mit Vorzeichen
  return true;
}
bool hx_read(const Cfg &c, State &s) {
  int32_t r[5];
  int n = 0;
  for (int i = 0; i < 5; i++)
    if (hx_raw(c, r[n])) n++;
  if (!n) return false;
  std::sort(r, r + n);
  s.raw = r[n / 2];
  float kg = c.a ? (s.raw - c.b) / c.a : NAN;
  if (c.d > 0) {   // Gasflasche o. ae.: Inhalt = Gewicht - Leergewicht
    float net = kg - c.c;
    s.v[0] = net;
    s.v[1] = constrain(net / c.d * 100, 0.0f, 100.0f);
  } else {
    s.v[0] = kg;
    s.v[1] = NAN;
  }
  s.ok = !isnan(kg);
  return true;
}
#endif

#if SENS_US
// Ultraschall: Trig 20 us High, Echo-Pulsdauer / 58 = cm. Median aus 3 Messungen.
bool us_read(const Cfg &c, State &s) {
  float m[3];
  int n = 0;
  for (int i = 0; i < 3; i++) {
    digitalWrite(c.p1, LOW);
    delayMicroseconds(4);
    digitalWrite(c.p1, HIGH);
    delayMicroseconds(20);
    digitalWrite(c.p1, LOW);
    unsigned long us = pulseIn(c.p2, HIGH, 30000);
    if (us) m[n++] = us / 58.0f;
    delay(60);
  }
  if (!n) {
    s.status = "kein Echo";
    return false;
  }
  std::sort(m, m + n);
  s.raw = m[n / 2];
  float span = c.b - c.a;
  s.v[0] = span ? constrain((c.b - s.raw) / span * 100, 0.0f, 100.0f) : NAN;
  s.status = String(s.raw, 0) + " cm";
  s.ok = !isnan(s.v[0]);
  return true;
}
#endif

#if SENS_FLOAT
// Widerstandsgeber: 3,3 V – Vorwiderstand – Pin – Geber – GND. R = Rv * U / (3,3 V - U)
bool ohm_read(const Cfg &c, State &s) {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(c.p1);
  mv /= 8;
  if (mv >= 3290) {
    s.status = "offen (Geber nicht angeschlossen?)";
    return false;
  }
  s.raw = (c.a > 0 ? c.a : 330) * mv / (3300.0f - mv);
  float span = c.c - c.b;
  s.v[0] = span ? constrain((s.raw - c.b) / span * 100, 0.0f, 100.0f) : NAN;
  s.status = String(s.raw, 0) + " Ω";
  s.ok = !isnan(s.v[0]);
  return true;
}
// Schwimmerschalter: Voll-Schalter meldet "oben erreicht", Leer-Schalter "unten unterschritten" (Kontakt = Low;
// inv dreht das um). Ergebnis 100 / 50 / 0 %.
bool fsw_read(const Cfg &c, State &s) {
  bool full = c.p1 >= 0 && (digitalRead(c.p1) == (c.inv ? HIGH : LOW));
  bool empty = c.p2 >= 0 && (digitalRead(c.p2) == (c.inv ? HIGH : LOW));
  if (full && empty) {
    s.status = "Schalter widersprechen sich";
    s.v[0] = NAN;
    s.ok = false;
    return true;
  }
  s.v[0] = full ? 100 : empty ? 0 : 50;
  s.status = full ? "voll" : empty ? "leer" : "dazwischen";
  s.ok = true;
  return true;
}
#endif

#if SENS_FLOW
volatile uint32_t s_pulses[SAT_SENS_MAX];   // vom Interrupt gezaehlt: bleibt im internen RAM
// s_liters, s_tank, s_today … liegen in Data (siehe oben)
uint32_t s_save_ms = 0;
void IRAM_ATTR flow_isr(void *arg) { s_pulses[(uintptr_t)arg]++; }
// Heutiger Tag als fortlaufende Zahl (Ortszeit), 0 = Uhrzeit noch nicht gestellt
int32_t flow_day() {
  time_t t = time(nullptr);
  if (t < 1700000000) return 0;
  struct tm tm;
  localtime_r(&t, &tm);
  int y = tm.tm_year + 1900, m = tm.tm_mon + 1, d = tm.tm_mday;   // Tage seit 1970 (H. Hinnant, days_from_civil)
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
// Tageswechsel: heute -> gestern (lag mehr als ein Tag dazwischen, war gestern nichts)
void flow_day_roll(int i) {
  int32_t k = flow_day();
  if (!k || k == s_dkey[i]) return;
  if (s_dkey[i]) {
    s_yday[i] = k == s_dkey[i] + 1 ? s_today[i] : 0;
    s_today[i] = 0;
  }
  s_dkey[i] = k;   // Uhr gerade erst gestellt: bisher Gezaehltes gehoert zu heute
}
float tank_l(int i, const Cfg &c) { return c.b > 0 ? (s_tank[i] < 0 ? c.b : std::min<double>(s_tank[i], c.b)) : NAN; }
void tank_values(int i, const Cfg &c, State &s) {
  if (c.b <= 0) return;
  if (s_tank[i] < 0 || s_tank[i] > c.b) s_tank[i] = c.b;   // unbekannt (gerade eingeschaltet) -> voll annehmen
  s.v[3] = s_tank[i] / c.b * 100;
}
// Laeuft jede Sekunde (sat_sens_loop) und bei jeder Messung; Durchfluss ueber ein Fenster von ca. 2 s
bool flow_read(int i, const Cfg &c, State &s) {
  uint32_t now = millis(), p = s_pulses[i], dp = p - s_flow_last[i];
  float ppl = c.a > 0 ? c.a : 450;
  double l = dp / ppl;
  s_flow_last[i] = p;
  s_liters[i] += l;
  flow_day_roll(i);
  s_today[i] += l;
  if (!s_flow_ms[i]) {
    s_flow_ms[i] = now ? now : 1;
    s_rate_p[i] = p;
    if (isnan(s.v[0])) s.v[0] = 0;
  } else if (now - s_flow_ms[i] >= 1900) {
    s.v[0] = (p - s_rate_p[i]) / ppl / ((now - s_flow_ms[i]) / 60000.0f);   // l/min
    s_flow_ms[i] = now ? now : 1;
    s_rate_p[i] = p;
  }
  s.v[1] = s_liters[i];
  s.v[2] = s_today[i];
  if (c.b > 0 && s_tank[i] >= 0) s_tank[i] = std::max(0.0, s_tank[i] - l);
  tank_values(i, c, s);
  s.ok = true;
  return true;
}
void flow_save(bool force) {
  if (!force && millis() - s_save_ms < 60000) return;
  s_save_ms = millis();
  Preferences p;
  bool open = false;
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    if (s_all.s[i].type != ST_FLOW) continue;
    if (fabs(s_liters[i] - s_saved[i]) < 0.05 && fabs(s_tank[i] - s_tsaved[i]) < 0.05 &&
        fabs(s_today[i] - s_dsaved[i]) < 0.05 && s_dkey[i] == s_ksaved[i])
      continue;
    if (!open) open = p.begin("satsens", false);
    if (!open) return;
    p.putDouble(("fl" + String(i)).c_str(), s_liters[i]);
    s_saved[i] = s_liters[i];
    if (s_tank[i] != s_tsaved[i]) p.putDouble(("ft" + String(i)).c_str(), s_tank[i]);
    s_tsaved[i] = s_tank[i];
    if (s_today[i] != s_dsaved[i] || s_dkey[i] != s_ksaved[i]) {
      p.putDouble(("fd" + String(i)).c_str(), s_today[i]);
      p.putDouble(("fy" + String(i)).c_str(), s_yday[i]);
      p.putInt(("fk" + String(i)).c_str(), s_dkey[i]);
    }
    s_dsaved[i] = s_today[i];
    s_ksaved[i] = s_dkey[i];
  }
  if (open) p.end();
}
#endif

#if SENS_FAN
// ---------------------------------------------------------------- Luefter (PC-Luefter, temperaturgesteuert)
// mode 1 = 4-polig (PWM an der Steuerader, Luefter dauernd an 12 V), 2 = 3-polig, 3 = 2-polig (beide ueber einen
// MOSFET in der Minusleitung). Tacho (2 Impulse je Umdrehung) gegen Masse, Pull-up auf 3,3 V.
// 3-polig: die Tacho-Ader taugt nur, solange der MOSFET durchschaltet – gemessen wird darum alle 10 s in einem kurzen
// Fenster (0,3 s volle Leistung). So gibt es keinen Interrupt-Sturm durch das Zerhacken.
volatile uint32_t s_tn[SAT_SENS_MAX], s_tfirst[SAT_SENS_MAX], s_tlast[SAT_SENS_MAX];   // vom Interrupt: interner RAM
portMUX_TYPE s_tmux = portMUX_INITIALIZER_UNLOCKED;
uint32_t s_fan_boot = 0;
void IRAM_ATTR tach_isr(void *arg) {
  uintptr_t i = (uintptr_t)arg;
  uint32_t t = micros();
  portENTER_CRITICAL_ISR(&s_tmux);
  if (!s_tn[i] || t - s_tlast[i] >= 1000) {   // schneller als 1 ms = Stoerung (30000 U/min)
    if (!s_tn[i]) s_tfirst[i] = t;
    s_tlast[i] = t;
    s_tn[i]++;
  }
  portEXIT_CRITICAL_ISR(&s_tmux);
}
// Zaehler lesen und neu beginnen: Drehzahl aus dem Abstand der ersten und letzten Flanke (0 = zu wenig Flanken)
float tach_take(int i) {
  portENTER_CRITICAL(&s_tmux);
  uint32_t n = s_tn[i], dt = s_tlast[i] - s_tfirst[i];
  s_tn[i] = 0;
  portEXIT_CRITICAL(&s_tmux);
  if (n < 2 || !dt) return 0;
  return (float)(n - 1) * 30000000.0f / (float)dt;
}
bool fan_tacho(const Cfg &c) { return c.p2 >= 0 && c.mode != 3; }
void fan_write(const Cfg &c, State &s, uint8_t pct) {
  if (!s.fan_pwm) return;
  uint32_t max = (1u << s.fan_bits) - 1;
  uint32_t duty = (uint32_t)pct * max / 100;
  ledcWrite(c.p1, c.inv ? max - duty : duty);
  s.fan_out = pct;
}
void fan_setup(int i, const Cfg &c, State &s) {
  uint32_t hz = c.mode == 1 ? 25000 : constrain((int)c.hz, 20, 40000);
  // Aufloesung absteigend versuchen: 10 Bit bei 25 kHz klappt je nach Chip/LEDC-Takt nicht immer (z. B. ESP32-C3),
  // dann braucht es weniger Bits. So kommt auf allen Boards ein PWM-Signal heraus.
  s.fan_pwm = false;
  for (uint8_t bits = 10; bits >= 8; bits--) {
    if (c.p1 >= 0 && ledcAttach(c.p1, hz, bits)) {
      s.fan_bits = bits;
      s.fan_pwm = true;
      break;
    }
  }
  if (!s.fan_pwm) {
    s.status = "PWM startet nicht (GPIO " + String(c.p1) + ")";
    log_w("Lüfter %d: PWM startet nicht (GPIO %d, %u Hz)", i + 1, c.p1, (unsigned)hz);
    return;
  }
  log_i("Lüfter %d: PWM GPIO %d, %u Hz, %u Bit", i + 1, c.p1, (unsigned)hz, (unsigned)s.fan_bits);
  fan_write(c, s, 0);
  if (fan_tacho(c)) {
    pinMode(c.p2, INPUT_PULLUP);
    portENTER_CRITICAL(&s_tmux);
    s_tn[i] = 0;
    portEXIT_CRITICAL(&s_tmux);
    attachInterruptArg(c.p2, tach_isr, (void *)(uintptr_t)i, FALLING);
    if (c.mode == 2) gpio_intr_disable((gpio_num_t)c.p2);   // 3-polig: nur im Messfenster
  }
  s.fan_meas = millis();
  s.v[0] = fan_tacho(c) ? 0 : NAN;
  s.v[1] = 0;
  s.ok = true;
  s.ms = millis();
}
void fan_detach(const Cfg &c) {
  if (c.p2 >= 0 && c.mode != 3) detachInterrupt(c.p2);
  if (c.p1 >= 0) {
    ledcDetach(c.p1);
    pinMode(c.p1, OUTPUT);
    digitalWrite(c.p1, c.inv ? HIGH : LOW);   // aus
  }
}
// Leistung je nach Zustand ausgeben (Anlauf und 3-polig-Messfenster = 100 %)
void fan_apply(const Cfg &c, State &s, uint32_t now) {
  uint8_t out = s.fan_pct;
  if (out && s.fan_kick && (int32_t)(now - s.fan_kick) < 0) out = 100;
  else s.fan_kick = 0;
  if (s.fan_win) out = 100;
  if (out != s.fan_out) fan_write(c, s, out);
}
// Drehzahl: 4-polig (oder 3-polig auf 100 %) laufend alle 2 s, 3-polig sonst im Messfenster. Bei jedem Durchlauf.
void fan_tick(int i, uint32_t now) {
  const Cfg &c = s_all.s[i];
  State &s = s_st[i];
  if (!s.fan_pwm || !fan_tacho(c)) return;
  float old = s.v[0];
  bool cont = c.mode == 1 || (s.fan_out == 100 && !s.fan_win);
  if (s.fan_win) {
    if (now - s.fan_meas < 300) return;
    gpio_intr_disable((gpio_num_t)c.p2);
    s.v[0] = tach_take(i);
    s.fan_win = false;
    s.fan_meas = now;
    fan_apply(c, s, now);
  } else if (cont) {
    if (now - s.fan_meas < 2000) return;
    gpio_intr_enable((gpio_num_t)c.p2);
    s.v[0] = tach_take(i);
    s.fan_meas = now;
  } else if (gpio_intr_disable((gpio_num_t)c.p2), !s.fan_out) {   // 3-polig gedrosselt/aus: Tacho nur im Fenster
    s.v[0] = 0;
    s.fan_meas = now;
  } else if (now - s.fan_meas >= 10000) {   // 3-polig gedrosselt: Messfenster oeffnen
    portENTER_CRITICAL(&s_tmux);
    s_tn[i] = 0;
    portEXIT_CRITICAL(&s_tmux);
    s.fan_win = true;
    s.fan_meas = now;
    fan_apply(c, s, now);
    gpio_intr_enable((gpio_num_t)c.p2);
    return;
  } else {
    return;
  }
  if (!(fabsf(old - s.v[0]) < 30)) s_ver++;
}
// Regelung, jede Sekunde. t = Temperatur der Quelle (NAN = fehlt)
void fan_ctl(int i, uint32_t now, float t) {
  const Cfg &c = s_all.s[i];
  State &s = s_st[i];
  if (!s.fan_pwm) return;
  uint8_t old_pct = s.fan_pct;
  bool old_fault = s.fan_fault;
  float old_t = s.v[2];
  s.v[2] = t;
  uint8_t want = 0;
  const char *st = "";
  bool man = dat().fan_man[i];
  if (man) {
    want = dat().fan_hp[i];
    st = want ? "von Hand" : "ausgeschaltet";
  } else if (isnan(t)) {
    if (now - s_fan_boot < 60000) {
      st = "wartet auf die Temperatur";
    } else {
      want = 100;
      st = "Temperatur fehlt – läuft voll";
    }
  } else {
    if (t >= c.a) s.fan_run = true;
    else if (t < c.a - 2) s.fan_run = false;   // 2 K Hysterese
    float lo = constrain(c.c, 1.0f, 100.0f);
    if (!s.fan_run) want = 0;
    else if (c.b <= c.a || t >= c.b) want = 100;
    else want = (uint8_t)constrain(lo + (100 - lo) * (t - c.a) / (c.b - c.a), lo, 100.0f);
    st = want ? "Automatik" : "Automatik – aus";
  }
  if (want && !old_pct && c.d > 0) s.fan_kick = (now + (uint32_t)(c.d * 1000)) | 1;   // Anlauf
  if (!want) s.fan_kick = 0;
  s.fan_pct = want;
  // Stoerung: mit Tacho, Leistung > 0, kein Anlauf, 10 s lang 0 U/min -> erneut anlaufen (alle 30 s)
  bool kick = s.fan_kick && (int32_t)(now - s.fan_kick) < 0;
  if (fan_tacho(c) && want && !kick && !s.fan_win && s.v[0] == 0) {
    if (!s.fan_stall) s.fan_stall = now | 1;
    else if (now - s.fan_stall >= 10000) {
      s.fan_fault = true;
      if (now - s.fan_stall >= 40000) {
        s.fan_stall = now | 1;
        s.fan_kick = (now + (uint32_t)(std::max(c.d, 2.0f) * 1000)) | 1;
      }
    }
  } else if (!kick && !s.fan_win) {
    s.fan_stall = 0;
    if (s.v[0] > 0 || !want || !fan_tacho(c)) s.fan_fault = false;
  }
  s.v[1] = want;
  s.status = s.fan_fault ? "Lüfter dreht nicht" : st;
  s.ok = true;
  s.ms = now;
  fan_apply(c, s, now);
  if (old_pct != want || old_fault != s.fan_fault || !(roundf(old_t * 10) == roundf(t * 10))) s_ver++;
}
void fan_store(int i) {
  Preferences p;
  if (!p.begin("satsens", false)) return;
  p.putUChar(("fm" + String(i)).c_str(), dat().fan_man[i]);
  p.putUChar(("fp" + String(i)).c_str(), dat().fan_hp[i]);
  p.end();
}
// Temperaturen der Quellen holen – ausserhalb der eigenen Sperre (die Punktlisten sperren selbst)
void fan_temps(const String *src, float *out) {
  for (int i = 0; i < SAT_SENS_MAX; i++) out[i] = NAN;
#if PANEL_SATELLITE
  std::vector<SatPoint> pts = sat_io_points();
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    if (src[i].isEmpty()) continue;
    for (auto &p : pts)
      if (p.id == src[i].c_str()) {
        if (p.ok && !isnan(p.value)) out[i] = p.value;
        break;
      }
  }
#else
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    if (src[i].isEmpty()) continue;
    SatPoint p;
    if (panelsat_point_get(src[i].c_str(), p) && p.ok && !isnan(p.value) && (p.age_s < 0 || p.age_s < 900))
      out[i] = p.value;
  }
#endif
}
#endif

// ---------------------------------------------------------------- Einrichten und Messen
void detach_all() {
#if SENS_FLOW
  for (int i = 0; i < SAT_SENS_MAX; i++)
    if (s_all.s[i].type == ST_FLOW && s_all.s[i].p1 >= 0) detachInterrupt(s_all.s[i].p1);
#endif
#if SENS_FAN
  for (int i = 0; i < SAT_SENS_MAX; i++)
    if (s_all.s[i].type == ST_FAN && s_st[i].fan_pwm) fan_detach(s_all.s[i]);
#endif
}
void setup_all() {
  bool i2c = any_i2c(s_all);
  s_bus_ok = false;
  if (i2c && !sat_i2c_begin(bus_sda(), bus_scl())) log_w("Sensoren: I2C startet nicht");
  else s_bus_ok = i2c;
#if !PANEL_SATELLITE
  // AGS10 vertraegt nur bis 15 kHz: an eigenen Pins dann den ganzen Bus langsam
  bool slow = false;
  for (auto &c : s_all.s) slow |= c.type == ST_AGS10;
  if (i2c && s_w1) Wire1.setClock(slow ? 10000 : 100000);
#endif
  for (int k = 0; k < SC16_MAX; k++) {
    s_sc_addr[k] = SENS_SC16 ? s_all.sc[k].addr : 0;
    s_sc_hz[k] = (uint32_t)(s_all.sc[k].mhz * 1000000.0f + 0.5f);
  }
  s_fans = false;
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    Cfg &c = s_all.s[i];
    State &s = s_st[i];
    s = State();
    if (!c.type || !type_ok(c.type)) continue;
    switch (c.type) {
      case ST_HX711:
        pinMode(c.p1, INPUT);
        pinMode(c.p2, OUTPUT);
        digitalWrite(c.p2, LOW);
        break;
      case ST_US:
        pinMode(c.p1, OUTPUT);
        digitalWrite(c.p1, LOW);
        pinMode(c.p2, INPUT);
        break;
      case ST_FLOW:
#if SENS_FLOW
        pinMode(c.p1, INPUT_PULLUP);
        s_flow_last[i] = s_rate_p[i] = s_pulses[i];
        s_flow_ms[i] = millis() ? millis() : 1;
        attachInterruptArg(c.p1, flow_isr, (void *)(uintptr_t)i, FALLING);
#endif
        break;
      case ST_OHM: analogSetPinAttenuation(c.p1, ADC_11db); break;
#if SENS_PANEL_IO
      case ST_ANALOG:
        if (c.p1 >= 0) analogSetPinAttenuation(c.p1, ADC_11db);
        break;
      case ST_PROBE:   // alles stromlos bis zur ersten Messung
        if (c.mode == 2 && c.p1 >= 0) analogSetPinAttenuation(c.p1, ADC_11db);
        else if (c.p1 >= 0) pinMode(c.p1, INPUT);
        for (int k = 0; k < SENS_PROBES; k++)
          if (c.mode != 2 && c.pins[k] >= 0) pinMode(c.pins[k], INPUT);
        break;
      case ST_INPUT:   // Kontakt gegen Masse = an (inv dreht um)
        if (c.p1 < 0) break;
        pinMode(c.p1, c.a ? INPUT_PULLUP : INPUT);
        s.v[0] = ((digitalRead(c.p1) == LOW) != c.inv) ? 1 : 0;
        s.ok = true;
        s.ms = millis();
        break;
#endif
      case ST_FSW:
        if (c.p1 >= 0) pinMode(c.p1, INPUT_PULLUP);
        if (c.p2 >= 0) pinMode(c.p2, INPUT_PULLUP);
        break;
#if SENS_FAN
      case ST_FAN:
        fan_setup(i, c, s);
        s_fans = true;
        break;
#endif
      default: break;
    }
  }
}

bool measure(int i) {
  Cfg &c = s_all.s[i];
  State &s = s_st[i];
  if (!c.type || !type_ok(c.type)) return false;
  bool ok = false;
  // I2C-Sensoren beim ersten Mal (und nach Fehlern) einrichten
  if (!s.init) {
    s.init = true;
    switch (c.type) {
#if SENS_BME280
      case ST_BME280:
      case ST_BMP280: s.init = bme_init(c, s); break;
#endif
#if SENS_SCD4X
      case ST_SCD4X: s.init = scd_init(c, s); break;
#endif
#if SENS_INA
      case ST_INA219:
      case ST_INA226: s.init = ina_init(c, s); break;
#endif
#if SENS_MPU
      case ST_MPU6050: s.init = mpu_init(c, s); break;
#endif
#if SENS_BME680
      case ST_BME680: s.init = b68_init(i, c, s); break;
#endif
#if SENS_BH1750
      case ST_BH1750: s.init = bh_init(c, s); break;
#endif
#if SENS_PANEL_IO
      case ST_DS18B20: s.init = ds_init(c, s); break;
#endif
      default: break;
    }
    if (!s.init) {
      if (s.status.isEmpty()) s.status = "antwortet nicht (Adresse 0x" + String(addr_of(c), HEX) + ")";
      s.ok = false;
      return true;
    }
  }
  switch (c.type) {
#if SENS_BME280
    case ST_BME280:
    case ST_BMP280: ok = bme_read(c, s); break;
#endif
#if SENS_SHT
    case ST_SHT3X:
    case ST_SHT4X: ok = sht_read(c, s); break;
#endif
#if SENS_AHT20
    case ST_AHT20: ok = aht_read(c, s); break;
#endif
#if SENS_SCD4X
    case ST_SCD4X: ok = scd_read(c, s); break;
#endif
#if SENS_INA
    case ST_INA219:
    case ST_INA226: ok = ina_read(c, s); break;
#endif
#if SENS_DHT22
    case ST_DHT22: ok = dht_read(c, s); break;
#endif
#if SENS_HX711
    case ST_HX711: ok = hx_read(c, s); break;
#endif
#if SENS_US
    case ST_US: ok = us_read(c, s); break;
#endif
#if SENS_FLOAT
    case ST_OHM: ok = ohm_read(c, s); break;
    case ST_FSW: ok = fsw_read(c, s); break;
#endif
#if SENS_FLOW
    case ST_FLOW: ok = flow_read(i, c, s); break;
#endif
#if SENS_ADS1115
    case ST_ADS1115: ok = ads_read(c, s); break;
#endif
#if SENS_MPU
    case ST_MPU6050: ok = mpu_read(c, s); break;
#endif
#if SENS_BME680
    case ST_BME680: ok = b68_read(i, c, s); break;
#endif
#if SENS_BH1750
    case ST_BH1750: ok = bh_read(c, s); break;
#endif
#if SENS_AGS10
    case ST_AGS10: ok = ags_read(c, s); break;
#endif
#if SENS_RTC
    case ST_RTC: ok = rtc_read(c, s); break;
#endif
#if SENS_PANEL_IO
    case ST_DS18B20: ok = ds_read(c, s); break;
    case ST_ANALOG: ok = ana_read(c, s); break;
    case ST_PROBE: ok = probe_read(c, s, false); break;
    case ST_INPUT: ok = c.p1 >= 0; break;   // Zustand kommt aus der schnellen Abfrage (sat_sens_loop)
#endif
#if SENS_FAN
    case ST_FAN: ok = s.fan_pwm; break;     // Werte kommen aus der Regelung (sat_sens_loop, jede Sekunde)
#endif
    default: break;
  }
  if (ok) {
    s.ms = millis();
    if (!is_tank(c.type) && c.type != ST_RTC && c.type != ST_FAN) s.status = "";
  } else {
    s.ok = false;
    if (s.status.isEmpty() || s.status.endsWith("cm") || s.status.endsWith("Ω"))
      s.status = type_info(c.type)->i2c ? "antwortet nicht (Adresse 0x" + String(addr_of(c), HEX) + ")" : "keine Antwort";
    if (type_info(c.type)->i2c) s.init = false;   // beim naechsten Mal neu einrichten
  }
  return true;
}

// Werte eines Steckplatzes: Bezeichnung, Klasse, Einheit (bis zu 4)
struct Val {
  const char *suffix;
  uint8_t cls;
  const char *unit;
  uint8_t dec;
};
int values_of(const Cfg &c, Val *v) {
  switch (c.type) {
    case ST_BME280: v[0] = {"Temperatur", SC_TEMP, "°C", 1}; v[1] = {"Feuchte", SC_HUMIDITY, "%", 0}; v[2] = {"Luftdruck", SC_PRESSURE, "hPa", 0}; return 3;
    case ST_BMP280: v[0] = {"Temperatur", SC_TEMP, "°C", 1}; v[1] = {nullptr, 0, "", 0}; v[2] = {"Luftdruck", SC_PRESSURE, "hPa", 0}; return 3;
    case ST_SHT3X:
    case ST_SHT4X:
    case ST_AHT20:
    case ST_DHT22: v[0] = {"Temperatur", SC_TEMP, "°C", 1}; v[1] = {"Feuchte", SC_HUMIDITY, "%", 0}; return 2;
    case ST_SCD4X: v[0] = {"CO2", SC_CO2, "ppm", 0}; v[1] = {"Temperatur", SC_TEMP, "°C", 1}; v[2] = {"Feuchte", SC_HUMIDITY, "%", 0}; return 3;
    case ST_INA219:
    case ST_INA226: v[0] = {"Spannung", SC_VOLTAGE, "V", 2}; v[1] = {"Strom", SC_CURRENT, "A", 2}; v[2] = {"Leistung", SC_POWER, "W", 0}; return 3;
    case ST_HX711:
      v[0] = {c.d > 0 ? "Inhalt" : "Gewicht", SC_WEIGHT, "kg", 1};
      v[1] = c.d > 0 ? Val{"Füllstand", SC_LEVEL, "%", 0} : Val{nullptr, 0, "", 0};
      return 2;
    case ST_FLOW:
      v[0] = {"Durchfluss", SC_FLOW, "l/min", 1}; v[1] = {"Verbrauch", SC_VOLUME, "l", 1};
      v[2] = {"Verbrauch heute", SC_VOLUME, "l", 1};
      return 3;
    case ST_BME680:
      v[0] = {"Temperatur", SC_TEMP, "°C", 1}; v[1] = {"Feuchte", SC_HUMIDITY, "%", 0}; v[2] = {"Luftdruck", SC_PRESSURE, "hPa", 0};
      v[3] = {"Gaswiderstand", SC_NONE, "kΩ", 0};
      return 4;
    case ST_BH1750: v[0] = {"Helligkeit", SC_NONE, "lx", 0}; return 1;
    case ST_FAN:   // Temperatur ohne Klasse: soll nicht selbst als Temperaturquelle zur Auswahl stehen
      v[0] = c.p2 >= 0 && c.mode != 3 ? Val{"Drehzahl", SC_NONE, "U/min", 0} : Val{nullptr, 0, "", 0};
      v[1] = {"Leistung", SC_NONE, "%", 0};
      v[2] = {"Temperatur", SC_NONE, "°C", 1};
      return 3;
    case ST_AGS10: v[0] = {"TVOC", SC_NONE, "ppb", 0}; return 1;
    case ST_RTC: v[0] = c.mode == 2 ? Val{nullptr, 0, "", 0} : Val{"Temperatur", SC_TEMP, "°C", 2}; return 1;   // DS3231
    case ST_ADS1115: {
      static const char *const CH[4] = {"A0", "A1", "A2", "A3"};
      for (int ch = 0; ch < 4; ch++)
        v[ch] = (ch == 0 ? c.a : ch == 1 ? c.b : ch == 2 ? c.c : c.d) != 0 ? Val{CH[ch], SC_VOLTAGE, "V", 3} : Val{nullptr, 0, "", 0};
      return 4;
    }
    case ST_DS18B20: {
      static const char *const T[4] = {"Temperatur 1", "Temperatur 2", "Temperatur 3", "Temperatur 4"};
      int n = constrain((int)c.b, 1, 4);
      for (int j = 0; j < 4; j++) v[j] = j < n ? Val{n == 1 ? "Temperatur" : T[j], SC_TEMP, "°C", 1} : Val{nullptr, 0, "", 0};
      return 4;
    }
    case ST_ANALOG: {   // Klasse nach Einheit, Name ohne Zusatz (der Name des Steckplatzes sagt, was gemessen wird)
      const String &u = c.unit;
      uint8_t cls = u == "V" || u == "mV" ? SC_VOLTAGE : u == "A" ? SC_CURRENT : u == "°C" ? SC_TEMP : u == "%" ? SC_LEVEL
                  : u == "bar" || u == "hPa" || u == "mbar" ? SC_PRESSURE : u == "W" ? SC_POWER : u == "kg" ? SC_WEIGHT
                  : u == "l" ? SC_VOLUME : SC_NONE;
      v[0] = {"", cls, c.unit.c_str(), (uint8_t)std::min<int>(c.mode, 3)};
      return 1;
    }
    default: return 0;
  }
}

void cfg_to_json(JsonObject o, const All &a) {
  o["sda"] = a.sda;
  o["scl"] = a.scl;
#if SENS_SC16
  JsonArray sc = o["sc16"].to<JsonArray>();
  for (auto &x : a.sc) {
    JsonObject y = sc.add<JsonObject>();
    y["addr"] = x.addr;
    y["mhz"] = x.mhz;
  }
#endif
  JsonArray l = o["list"].to<JsonArray>();
  for (auto &c : a.s) {
    JsonObject x = l.add<JsonObject>();
    x["type"] = c.type;
    if (!c.type) continue;
    x["name"] = c.name;
    x["p1"] = c.p1;
    x["p2"] = c.p2;
    x["addr"] = c.addr;
    x["a"] = c.a;
    x["b"] = c.b;
    x["c"] = c.c;
    x["d"] = c.d;
    x["inv"] = c.inv;
    if (c.type == ST_ANALOG) {
      x["unit"] = c.unit;
      x["mode"] = c.mode;
    }
    if (c.type == ST_INPUT || c.type == ST_RTC) x["mode"] = c.mode;
    if (c.type == ST_FAN) {
      x["mode"] = c.mode;
      x["src"] = c.src;
      x["hz"] = c.hz;
    }
    if (c.type == ST_PROBE) {
      x["mode"] = c.mode;
      JsonArray pi = x["pins"].to<JsonArray>(), pc = x["pct"].to<JsonArray>(), pm = x["mv"].to<JsonArray>();
      for (int k = 0; k < SENS_PROBES; k++) {
        pi.add(c.pins[k]);
        pc.add(c.pct[k]);
        pm.add(c.mv[k]);
      }
    }
  }
}
void cfg_from_json(JsonObjectConst o, All &a) {
  a.sda = o["sda"] | -1;
  a.scl = o["scl"] | -1;
#if SENS_SC16
  JsonArrayConst sc = o["sc16"];
  for (int k = 0; k < SC16_MAX; k++) {
    a.sc[k] = Sc16Cfg();
    if (k >= (int)sc.size()) continue;
    a.sc[k].addr = sc[k]["addr"] | 0;
    a.sc[k].mhz = sc[k]["mhz"] | 14.7456f;
  }
#endif
  JsonArrayConst l = o["list"];
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    Cfg &c = a.s[i];
    c = Cfg();
    if (i >= (int)l.size()) continue;
    JsonObjectConst x = l[i];
    c.type = x["type"] | 0;
    if (!c.type) continue;
    c.name = (const char *)(x["name"] | "");
    c.name = c.name.substring(0, 32);
    c.p1 = x["p1"] | -1;
    c.p2 = x["p2"] | -1;
    c.addr = x["addr"] | 0;
    if (x["a"].isNull()) defaults(c);   // neu angelegt: Vorgaben des Typs
    else {
      c.a = x["a"] | 0.0f;
      c.b = x["b"] | 0.0f;
      c.c = x["c"] | 0.0f;
      c.d = x["d"] | 0.0f;
    }
    c.inv = x["inv"] | false;
    if (!x["mode"].isNull()) c.mode = x["mode"] | 1;
    c.unit = (const char *)(x["unit"] | "");
    c.unit = c.unit.substring(0, 8);
    c.src = (const char *)(x["src"] | "");
    c.src = c.src.substring(0, 64);
    c.hz = (uint16_t)constrain(x["hz"] | 25000, 20, 40000);
    if (c.type == ST_FAN && c.mode == 1) c.hz = 25000;
    if (c.type == ST_FAN && c.mode == 3) c.p2 = -1;   // 2-polig: keine Tacho-Ader
    JsonArrayConst pi = x["pins"], pc = x["pct"], pm = x["mv"];
    for (int k = 0; k < SENS_PROBES; k++) {
      if (k < (int)pi.size()) c.pins[k] = pi[k] | -1;
      if (k < (int)pc.size()) c.pct[k] = (uint8_t)constrain(pc[k] | 0, 0, 100);
      if (k < (int)pm.size()) c.mv[k] = (uint16_t)constrain(pm[k] | 0, 0, 3300);
    }
  }
}
void cfg_save() {
  JsonDocument d;
  cfg_to_json(d.to<JsonObject>(), s_all);
  String s;
  serializeJson(d, s);
  Preferences p;
  if (!p.begin("satsens", false)) return;
  p.putString("cfg", s);
  p.end();
}

String validate(const All &a) {
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    const Cfg &c = a.s[i];
    if (!c.type) continue;
    String n = "Sensor " + String(i + 1);
    if (!type_ok(c.type)) return n + ": dieser Typ ist in dieser Firmware nicht enthalten";
    if (c.type == ST_FLOW && (c.b < 0 || c.b > 10000)) return n + ": Tankgröße 0 bis 10000 l (0 = nur zählen)";
    if (c.type == ST_RTC) {
      for (int j = 0; j < SAT_SENS_MAX; j++) {
        const Cfg &o = a.s[j];
        if (j == i || !o.type) continue;
        if (o.type == ST_RTC) return n + ": nur ein Uhrenmodul möglich";
        if (type_info(o.type) && type_info(o.type)->i2c && addr_of(o) == addr_of(c))
          return n + ": Adresse 0x" + String(addr_of(c), HEX) + " hat schon Sensor " + String(j + 1) +
                 " (MPU-6050: AD0 an 3,3 V = 0x69)";
      }
    }
    switch (c.type) {
      case ST_DHT22:
      case ST_FLOW:
      case ST_OHM:
        if (c.p1 < 0) return n + ": bitte den GPIO wählen";
        break;
      case ST_HX711:
      case ST_US:
        if (c.p1 < 0 || c.p2 < 0) return n + ": bitte beide GPIOs wählen";
        break;
      case ST_FSW:
        if (c.p1 < 0 && c.p2 < 0) return n + ": bitte mindestens einen Schalter (voll oder leer) wählen";
        break;
      case ST_ADS1115:
        if (c.a == 0 && c.b == 0 && c.c == 0 && c.d == 0) return n + ": alle Kanäle sind aus – mindestens einen Faktor eintragen";
        break;
      case ST_DS18B20:
      case ST_ANALOG:
      case ST_INPUT:
        if (c.p1 < 0) return n + ": bitte den GPIO wählen";
        if (c.type == ST_ANALOG && c.a == c.c) return n + ": Punkt 1 und Punkt 2 brauchen verschiedene mV";
        break;
      case ST_FAN:
        if (c.mode < 1 || c.mode > 3) return n + ": Art des Lüfters wählen (4-, 3- oder 2-polig)";
        if (c.p1 < 0) return n + ": bitte den GPIO für die Steuerung (PWM) wählen";
        if (c.src.isEmpty()) return n + ": bitte die Temperatur wählen, nach der der Lüfter regelt";
        if (!(c.a > -40 && c.a < 120) || !(c.b > -40 && c.b < 150)) return n + ": Temperaturen -40 bis 120 °C";
        if (c.b < c.a) return n + ": „volle Leistung ab“ muss über „ein ab“ liegen";
        if (c.c < 0 || c.c > 100) return n + ": Mindestleistung 0 bis 100 %";
        if (c.d < 0 || c.d > 30) return n + ": Anlaufzeit 0 bis 30 s";
        break;
      case ST_PROBE: {
        if (c.mode < 1 || c.mode > 3) return n + ": Art der Sonden wählen";
        if (c.mode == 2 && c.p1 < 0) return n + ": bitte den Analog-Pin wählen";
        bool any = false;
        for (int k = 0; k < SENS_PROBES; k++) any |= c.pins[k] >= 0;
        if (c.mode != 2 && !any) return n + ": bitte mindestens eine Sonde mit GPIO eintragen";
        break;
      }
      default: break;
    }
  }
#if SENS_SC16
  for (int k = 0; k < SC16_MAX; k++) {
    const Sc16Cfg &x = a.sc[k];
    if (!x.addr) continue;
    String n = "SC16IS752 " + String(k + 1);
    if (x.addr < 0x48 || x.addr > 0x57) return n + ": Adresse 0x48 bis 0x57";
    if (!(x.mhz >= 1.0f && x.mhz <= 24.0f)) return n + ": Quarz 1 bis 24 MHz";
    for (int j = 0; j < k; j++)
      if (a.sc[j].addr == x.addr) return n + ": Adresse 0x" + String(x.addr, HEX) + " hat schon SC16IS752 " + String(j + 1);
    for (int i = 0; i < SAT_SENS_MAX; i++) {
      const Cfg &c = a.s[i];
      if (c.type && type_info(c.type) && type_info(c.type)->i2c && addr_of(c) == x.addr)
        return n + ": Adresse 0x" + String(x.addr, HEX) + " hat schon Sensor " + String(i + 1);
    }
  }
#endif
#if !PANEL_SATELLITE
  if (any_i2c(a) && (a.sda < 0) != (a.scl < 0)) return "I²C: bitte SDA und SCL eintragen (oder beide leer lassen)";
#if !BOARD_P4
  if (any_i2c(a) && a.sda < 0) return "I²C-Sensoren: bitte die Pins für SDA und SCL eintragen";
#endif
  if (any_i2c(a) && a.sda >= 0 && a.sda == a.scl) return "I²C: SDA und SCL müssen verschiedene Pins sein";
#endif
  int ms = -1, mc = -1;
  if (any_i2c(a) && sat_io_mpu_pins(ms, mc)) {
#if !SAT_OLED
    int sda = a.sda >= 0 ? a.sda : SDA, scl = a.scl >= 0 ? a.scl : SCL;
    if (ms != sda || mc != scl)
      return "I²C-Sensoren und MPU-6050 bitte an dieselben Pins (der Satellit hat einen I²C-Bus): MPU an SDA " + String(ms) +
             ", SCL " + String(mc);
#endif
  }
  // Pins gegen die Anschluesse (GPIO-Karte) und untereinander pruefen
  String err, used[64];
  auto use = [&](int pin, const String &what, bool, bool) {
    if (pin < 0 || !err.isEmpty() || pin >= 64) return;
    String o = sat_io_pin_owner(pin);
    if (!o.isEmpty()) err = "GPIO " + String(pin) + " ist schon belegt: " + o + " und " + what;
    else if (!used[pin].isEmpty()) err = "GPIO " + String(pin) + " ist doppelt belegt: " + used[pin] + " und " + what;
    else used[pin] = what;
  };
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    const Cfg &c = a.s[i];
    String n = c.name.length() ? c.name : "Sensor " + String(i + 1);
    if (!c.type || (type_info(c.type) && type_info(c.type)->i2c)) continue;
    use(c.p1, n, true, c.type == ST_OHM || c.type == ST_ANALOG || (c.type == ST_PROBE && c.mode == 2));
    use(c.p2, n, true, false);
    if (c.type == ST_PROBE && c.mode != 2)
      for (int k = 0; k < SENS_PROBES; k++) use(c.pins[k], n + " Sonde " + String(k + 1), true, false);
  }
#if !SAT_OLED
  if (any_i2c(a) && !sat_io_mpu_pins(ms, mc)) {   // eigene I2C-Pins (ohne MPU-6050)
#if PANEL_SATELLITE
    use(a.sda >= 0 ? a.sda : SDA, "Sensoren I²C SDA", true, false);
    use(a.scl >= 0 ? a.scl : SCL, "Sensoren I²C SCL", true, false);
#else
    // Panel: ohne eigene Pins der I2C-Bus des Boards (kein GPIO zu pruefen)
    if (a.sda >= 0) use(a.sda, "Sensoren I²C SDA", true, false);
    if (a.scl >= 0) use(a.scl, "Sensoren I²C SCL", true, false);
#endif
  }
#endif
  return err;
}
}  // namespace

// ---------------------------------------------------------------- oeffentlich
bool sat_sens_sc16(int chip, uint8_t *addr, uint32_t *hz) {
  if (chip < 0 || chip >= SC16_MAX || !s_sc_addr[chip]) return false;
  if (addr) *addr = s_sc_addr[chip];
  if (hz) *hz = s_sc_hz[chip];
  return true;
}
bool sat_sens_i2c_write(uint8_t addr, const uint8_t *d, size_t n) { return s_bus_ok && i2c_w(addr, d, n); }
bool sat_sens_i2c_read(uint8_t addr, uint8_t reg, uint8_t *d, size_t n) { return s_bus_ok && reg_r(addr, reg, d, n); }

void sat_sens_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
#if SENS_FAN
  s_fan_boot = millis();
#endif
  Preferences p;
  if (p.begin("satsens", true)) {
    String s = p.getString("cfg", "");
#if SENS_FLOW
    // nur vorhandene Schluessel lesen: getDouble() meldet sonst je fehlendem Wert eine Fehlerzeile
    // (16 Steckplaetze x 4 = bis 7 KB Log beim Start, Debug-Log verlor dadurch Zeichen)
    auto gd = [&p](const char *pre, int i, double def) {
      String k = pre + String(i);
      return p.isKey(k.c_str()) ? p.getDouble(k.c_str(), def) : def;
    };
    for (int i = 0; i < SAT_SENS_MAX; i++) {
      s_liters[i] = s_saved[i] = gd("fl", i, 0);
      s_tank[i] = s_tsaved[i] = gd("ft", i, -1);
      s_today[i] = s_dsaved[i] = gd("fd", i, 0);
      s_yday[i] = gd("fy", i, 0);
      String k = "fk" + String(i);
      s_dkey[i] = s_ksaved[i] = p.isKey(k.c_str()) ? p.getInt(k.c_str(), 0) : 0;
    }
#endif
#if SENS_FAN
    for (int i = 0; i < SAT_SENS_MAX; i++) {
      String m = "fm" + String(i), q = "fp" + String(i);
      if (p.isKey(m.c_str())) dat().fan_man[i] = p.getUChar(m.c_str(), 0);
      if (p.isKey(q.c_str())) dat().fan_hp[i] = p.getUChar(q.c_str(), 0);
    }
#endif
    p.end();
    JsonDocument d;
    if (!s.isEmpty() && !deserializeJson(d, s)) cfg_from_json(d.as<JsonObjectConst>(), s_all);
  }
  setup_all();
}

void sat_sens_loop() {
  uint32_t now = millis();
  bool any = false;
  for (auto &c : s_all.s) any |= c.type != ST_NONE;
  if (!any) return;
  // alle 10 s messen (Schwimmerschalter jede Sekunde)
  if (now - s_fast_ms >= 1000) {
    s_fast_ms = now;
#if SENS_FAN
    // Temperaturquellen der Luefter ausserhalb der Sperre lesen (die Punktlisten sperren selbst)
    String fsrc[SAT_SENS_MAX];
    float ftemp[SAT_SENS_MAX];
    bool fans = s_fans;
    if (fans) {
      {
        Lock l;
        for (int i = 0; i < SAT_SENS_MAX; i++)
          if (s_all.s[i].type == ST_FAN) fsrc[i] = s_all.s[i].src;
      }
      fan_temps(fsrc, ftemp);
    }
#endif
    Lock l;
#if SENS_FAN
    if (fans)
      for (int i = 0; i < SAT_SENS_MAX; i++)
        if (s_all.s[i].type == ST_FAN && fsrc[i] == s_all.s[i].src) fan_ctl(i, now, ftemp[i]);
#endif
    for (int i = 0; i < SAT_SENS_MAX; i++)
      if (s_all.s[i].type == ST_FSW) {
        float old = s_st[i].v[0];
        measure(i);
        if (!(old == s_st[i].v[0])) s_ver++;
      }
#if SENS_FLOW
    // Durchflusszaehler: Impulse zaehlt der Interrupt laufend; hier jede Sekunde auswerten (Durchfluss live)
    for (int i = 0; i < SAT_SENS_MAX; i++)
      if (s_all.s[i].type == ST_FLOW) {
        const State &s = s_st[i];
        float r = s.v[0], t = s.v[1];
        measure(i);
        if (!(roundf(r * 10) == roundf(s.v[0] * 10)) || !(roundf(t * 10) == roundf(s.v[1] * 10))) s_ver++;
      }
#endif
  }
#if SENS_PANEL_IO
  // Kontakte: bei jedem Durchlauf (20 ms), entprellt – 3 gleiche abweichende Lesungen wie am Satelliten
  {
    Lock l;
    for (int i = 0; i < SAT_SENS_MAX; i++) {
      const Cfg &c = s_all.s[i];
      if (c.type != ST_INPUT || c.p1 < 0) continue;
      State &s = s_st[i];
      bool v = (digitalRead(c.p1) == LOW) != c.inv;
      if (v == (s.v[0] > 0.5f)) {
        s.in_cnt = 0;
      } else if (++s.in_cnt >= 3) {
        s.v[0] = v ? 1 : 0;
        s.in_cnt = 0;
        s.ms = now;
        s_ver++;
      }
    }
  }
#endif
#if SENS_FAN
  if (s_fans) {   // Drehzahl / Messfenster (3-polig) / Ende des Anlaufs
    Lock l;
    for (int i = 0; i < SAT_SENS_MAX; i++)
      if (s_all.s[i].type == ST_FAN) {
        fan_tick(i, now);
        fan_apply(s_all.s[i], s_st[i], now);
      }
  }
#endif
#if SENS_MPU
  // MPU-6050 fuer die Wasserwaage alle 0,2 s (nur wenn eingerichtet; Suchen/Neuversuch im 10-s-Takt unten)
  static uint32_t s_mpu_ms = 0;
  if (now - s_mpu_ms >= 190) {
    s_mpu_ms = now;
    Lock l;
    for (int i = 0; i < SAT_SENS_MAX; i++)
      if (s_all.s[i].type == ST_MPU6050 && s_st[i].init) measure(i);
  }
#endif
  if (s_meas_ms && now - s_meas_ms < 10000) return;
  s_meas_ms = now ? now : 1;
  Lock l;
  for (int i = 0; i < SAT_SENS_MAX; i++)
    if (s_all.s[i].type && s_all.s[i].type != ST_FSW) measure(i);
  s_ver++;
#if SENS_FLOW
  flow_save(false);
#endif
}

uint32_t sat_sens_version() { return s_ver; }
// ---------------------------------------------------------------- Uhrenmodul (DS3231/DS1307)
void sat_sens_rtc_store() {
#if SENS_RTC
  s_rtc_store = true;
#endif
}
int sat_sens_rtc_info(String *status) {
#if SENS_RTC
  // Aus der Oberflaeche: nicht auf eine laufende Messung warten – dann den letzten Stand zeigen
  static int s_c = -1;
  static String s_s;
  if (s_mtx && xSemaphoreTakeRecursive(s_mtx, 0) == pdTRUE) {
    s_c = -1;
    s_s = "";
    for (int i = 0; i < SAT_SENS_MAX; i++)
      if (s_all.s[i].type == ST_RTC) {
        s_s = s_st[i].status;
        s_c = s_st[i].ok ? 1 : 0;
        break;
      }
    xSemaphoreGiveRecursive(s_mtx);
  }
  if (status) *status = s_s;
  return s_c;
#else
  (void)status;
  return -1;
#endif
}
String sat_sens_rtc_enable(bool on) {
#if SENS_RTC
  if (!s_mtx) return "Sensoren sind nicht gestartet";
  All a;
  {
    Lock l;
    a = s_all;
  }
  int have = -1, fr = -1;
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    if (a.s[i].type == ST_RTC && have < 0) have = i;
    if (a.s[i].type == ST_NONE && fr < 0) fr = i;
  }
  if (on == (have >= 0)) return "";
  if (on) {
    if (fr < 0) return "Alle Steckplätze der Sensoren sind belegt";
    Cfg c;
    c.type = ST_RTC;
    defaults(c);
    c.name = "Uhrenmodul";
    a.s[fr] = c;
  } else {
    a.s[have] = Cfg();
  }
  String err = validate(a);
  if (!err.isEmpty()) return err;
  Lock l;
#if SENS_FLOW
  flow_save(true);
#endif
  detach_all();
  s_all = a;
  cfg_save();
  setup_all();
  s_meas_ms = 0;
  s_ver++;
  return "";
#else
  (void)on;
  return "Das Uhrenmodul ist in dieser Firmware nicht enthalten";
#endif
}

bool sat_sens_accel(float *g, int32_t *age_s) {
#if SENS_MPU
  if (!s_mtx) return false;
  Lock l;
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    const State &s = s_st[i];
    if (s_all.s[i].type != ST_MPU6050 || !s.ok || isnan(s.v[0]) || !s.ms || millis() - s.ms > 3000) continue;
    for (int k = 0; k < 3; k++) g[k] = s.v[k];
    if (age_s) *age_s = (millis() - s.ms) / 1000;
    return true;
  }
#else
  (void)g;
  (void)age_s;
#endif
  return false;
}

bool sat_sens_has_accel() {
#if SENS_MPU
  for (auto &c : s_all.s)
    if (c.type == ST_MPU6050) return true;
#endif
  return false;
}
bool sat_sens_any() {
  for (auto &c : s_all.s)
    if (c.type) return true;
  return false;
}

uint32_t sat_sens_tick_ms() {
#if SENS_PANEL_IO
  for (auto &c : s_all.s)
    if (c.type == ST_INPUT) return 20;   // Kontakte entprellt abfragen (auch kurze Tastendruecke)
#endif
  return 200;
}

#if SENS_FLOW
// Zusatzdaten eines Durchflusszaehlers fuer das Fenster am Panel (auch fuer Satelliten-Punkte)
static void flow_extra(SatPoint &p, const Cfg &c, const State &s, int i) {
  p.sc_kind = 2;
  p.sc_cap = c.b > 0 ? c.b : 0;
  p.sc_kg = s.ok ? tank_l(i, c) : NAN;
  p.sc_tare = c.a > 0 ? c.a : 450;
  p.sc_tot = s_liters[i];
  p.sc_day = s_today[i];
  p.sc_yday = s_yday[i];
  p.sc_rate = s.ok ? s.v[0] : NAN;
}
#endif

void sat_sens_points(std::vector<SatPoint> &out) {
  Lock l;
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    const Cfg &c = s_all.s[i];
    const State &s = s_st[i];
    if (!c.type || !type_ok(c.type)) continue;
    String tn = type_info(c.type)->name;
    String base = c.name.length() ? c.name : is_tank(c.type) ? "Tank " + String(SENS_TANK_BASE + 1 + i) : tn.substring(0, tn.indexOf(' '));
    int32_t age = s.ms ? (int32_t)((millis() - s.ms) / 1000) : -1;
    if (is_tank(c.type)) {
      SatPoint p;
      p.kind = SP_TANK;
      p.idx = SENS_TANK_BASE + 1 + i;
      p.id = sat_point_id(p.kind, p.idx);
      p.name = base.c_str();
      p.cls = SC_LEVEL;
      p.unit = "%";
      p.ok = s.ok && !isnan(s.v[0]);
      p.value = p.ok ? roundf(s.v[0]) : NAN;
      p.status = s.status.c_str();
      p.age_s = age;
      out.push_back(p);
      continue;
    }
    if (c.type == ST_INPUT) {   // Kontakt: wie die Eingaenge eines Satelliten
      SatPoint p;
      p.kind = SP_INPUT;
      p.idx = SENS_IDX_BASE + 1 + i * 4;
      p.id = sat_point_id(p.kind, p.idx);
      p.name = base.c_str();
      p.cls = c.mode == 2 ? SC_ONOFF : SC_BINARY;
      p.ok = s.ok;
      p.on = s.v[0] > 0.5f;
      p.value = p.on ? 1 : 0;
      p.age_s = 0;
      out.push_back(p);
      continue;
    }
#if SENS_FAN
    if (c.type == ST_FAN) {   // Luefter: Schalter (dimmbar = Leistung), Schalter Automatik, Stoerung (mit Tacho)
      SatPoint p;
      p.kind = SP_SWITCH;
      p.idx = SENS_FAN_SW_BASE + 1 + i;
      p.id = sat_point_id(p.kind, p.idx);
      p.name = base.c_str();
      p.cls = SC_ONOFF;
      p.ok = s.fan_pwm;
      p.on = s.fan_pct > 0;
      p.bri = (int8_t)std::max<int>(1, s.fan_pct ? s.fan_pct : dat().fan_hp[i] ? dat().fan_hp[i] : 100);
      p.status = s.status.c_str();
      p.age_s = 0;
      out.push_back(p);
      SatPoint q;
      q.kind = SP_SWITCH;
      q.idx = SENS_FAN_AUTO_BASE + 1 + i;
      q.id = sat_point_id(q.kind, q.idx);
      q.name = (base + " Automatik").c_str();
      q.cls = SC_ONOFF;
      q.ok = s.fan_pwm;
      q.on = !dat().fan_man[i];
      q.age_s = 0;
      out.push_back(q);
      if (c.p2 >= 0 && c.mode != 3) {
        SatPoint r;
        r.kind = SP_INPUT;
        r.idx = SENS_IDX_BASE + 1 + i * 4 + 3;
        r.id = sat_point_id(r.kind, r.idx);
        r.name = (base + " Störung").c_str();
        r.cls = SC_ONOFF;
        r.ok = s.fan_pwm;
        r.on = s.fan_fault;
        r.value = r.on ? 1 : 0;
        r.age_s = 0;
        out.push_back(r);
      }
    }
#endif
#if SENS_FLOW
    if (c.type == ST_FLOW && c.b > 0) {   // Wassertank aus dem Durchfluss: Tank mit %, Liter in der Unterzeile
      SatPoint p;
      p.kind = SP_TANK;
      p.idx = SENS_TANK_BASE + 1 + i;
      p.id = sat_point_id(p.kind, p.idx);
      p.name = (c.name.length() ? c.name : String("Wassertank")).c_str();
      p.cls = SC_LEVEL;
      p.unit = "%";
      p.ok = s.ok && !isnan(s.v[3]);
      p.value = p.ok ? roundf(s.v[3]) : NAN;
      if (p.ok) {
        char b[48];
        snprintf(b, sizeof(b), "%.1f von %.0f l", tank_l(i, c), c.b);
        for (char *q = b; *q; q++)
          if (*q == '.') *q = ',';
        p.status = b;
      } else {
        p.status = s.status.c_str();
      }
      p.age_s = age;
      flow_extra(p, c, s, i);
      out.push_back(p);
    }
#endif
    Val v[4];
    int n = values_of(c, v);
    for (int j = 0; j < n; j++) {
      if (!v[j].suffix) continue;
      SatPoint p;
      p.kind = SP_ANALOG;
      p.idx = SENS_IDX_BASE + 1 + i * 4 + j;
      p.id = sat_point_id(p.kind, p.idx);
      p.name = (*v[j].suffix ? base + " " + v[j].suffix : base).c_str();
      p.cls = v[j].cls;
      p.unit = v[j].unit;
      p.ok = s.ok && !isnan(s.v[j]);
      float st = powf(10, -(int)v[j].dec);
      p.value = p.ok ? roundf(s.v[j] / st) * st : NAN;
      if (!p.ok) p.status = s.status.c_str();
      p.age_s = age;
#if SENS_FLOW
      if (c.type == ST_FLOW) flow_extra(p, c, s, i);   // Fenster am Panel: auch ueber Durchfluss/Verbrauch
#endif
      if (c.type == ST_HX711) {   // Gasflaschen-Waage: fuer das Fenster am Panel ("Flasche gewechselt")
        p.sc_kind = 1;
        p.sc_cap = c.d;
        p.sc_tare = c.c;
        p.sc_cal = c.a != 0;
        p.sc_kg = s.ok && c.a && !isnan(s.raw) ? (s.raw - c.b) / c.a : NAN;
      }
      out.push_back(p);
    }
  }
}

// Luefter schalten: switch41.. = Leistung (0/1/2 umschalten, >= SAT_VAL_BRI0 = %; schaltet auf "von Hand"),
// switch61.. = Automatik an/aus. Der Handbetrieb bleibt gespeichert, bis die Automatik wieder an ist.
static int fan_slot_of(uint8_t idx, bool *autosw) {
  int i = -1;
  bool au = false;
  if (idx > SENS_FAN_SW_BASE && idx <= SENS_FAN_SW_BASE + SAT_SENS_MAX) i = idx - SENS_FAN_SW_BASE - 1;
  else if (idx > SENS_FAN_AUTO_BASE && idx <= SENS_FAN_AUTO_BASE + SAT_SENS_MAX) {
    i = idx - SENS_FAN_AUTO_BASE - 1;
    au = true;
  }
  if (autosw) *autosw = au;
  return i;
}
bool sat_sens_is_sw_idx(uint8_t idx) {
#if SENS_FAN
  int i = fan_slot_of(idx, nullptr);
  return i >= 0 && s_all.s[i].type == ST_FAN;
#else
  return false;
#endif
}
bool sat_sens_switch(uint8_t idx, uint8_t val) {
#if SENS_FAN
  bool au = false;
  int i = fan_slot_of(idx, &au);
  if (i < 0) return false;
  Lock l;
  if (s_all.s[i].type != ST_FAN || !s_st[i].fan_pwm) return false;
  State &s = s_st[i];
  uint8_t &man = dat().fan_man[i], &hp = dat().fan_hp[i];
  if (au) {
    bool on = val == 2 ? man != 0 : val != 0 && val != SAT_VAL_BRI0;
    if (on) man = 0;
    else {
      man = 1;
      hp = s.fan_pct;   // laeuft so weiter, wie die Automatik gerade stand
    }
  } else {
    int pct = val >= SAT_VAL_BRI0 ? std::min(100, val - SAT_VAL_BRI0) : val == 2 ? (s.fan_pct ? 0 : 100) : val ? 100 : 0;
    man = 1;
    hp = (uint8_t)pct;
  }
  fan_store(i);
  fan_ctl(i, millis(), s.v[2]);
  s_ver++;
  log_i("Lüfter %d: %s, %d %%", i + 1, man ? "von Hand" : "Automatik", s.fan_pct);
  return true;
#else
  (void)idx;
  (void)val;
  return false;
#endif
}
bool sat_sens_has_fan() { return s_fans; }

void sat_sens_json(JsonObject o) {
#if SENS_FAN
  // Temperaturen zur Auswahl fuer die Luefter (vor der eigenen Sperre: die Punktlisten sperren selbst)
  {
    JsonArray tl = o["temps"].to<JsonArray>();
#if PANEL_SATELLITE
    for (auto &p : sat_io_points())
      if (p.kind == SP_TEMP || p.cls == SC_TEMP) {
        JsonObject y = tl.add<JsonObject>();
        y["id"] = p.id;
        y["name"] = p.name;
      }
#else
    for (auto &p : panelsat_point_list())
      if (p.kind == SP_TEMP || p.cls == SC_TEMP) {
        JsonObject y = tl.add<JsonObject>();
        y["id"] = p.key;
        y["name"] = p.sat.empty() ? p.name : p.sat + " · " + p.name;
      }
#endif
  }
#endif
  Lock l;
  cfg_to_json(o, s_all);
  o["oled"] = (bool)SAT_OLED;
#if SENS_SC16
  o["sc16_max"] = SC16_MAX;
  JsonArray scl = o["sc16_live"].to<JsonArray>();
  for (int k = 0; k < SC16_MAX; k++) scl.add(sc16_status(k));
#endif
  o["bus_sda"] = bus_sda();
  o["bus_scl"] = bus_scl();
  JsonArray t = o["types"].to<JsonArray>();
  for (auto &x : TYPES) {
    if (!x.on) continue;
    JsonObject y = t.add<JsonObject>();
    y["id"] = x.id;
    y["name"] = x.name;
    y["i2c"] = x.i2c;
    y["addr"] = x.addr;
  }
  JsonArray live = o["live"].to<JsonArray>();
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    JsonObject y = live.add<JsonObject>();
    const State &s = s_st[i];
    y["ok"] = s.ok;
    if (!s.status.isEmpty()) y["status"] = s.status;
    if (!isnan(s.raw)) y["raw"] = s.raw;
    JsonArray v = y["v"].to<JsonArray>();
    for (float x : s.v) {
      if (isnan(x)) v.add(nullptr);
      else v.add(roundf(x * 100) / 100);
    }
  }
}

String sat_sens_set(JsonObjectConst o) {
  All a;
  cfg_from_json(o, a);
  String err = validate(a);
  if (!err.isEmpty()) return err;
  Lock l;
#if SENS_FLOW
  flow_save(true);
#endif
  detach_all();
#if SENS_FAN
  for (int i = 0; i < SAT_SENS_MAX; i++)   // Steckplatz ist kein Luefter mehr: Handbetrieb vergessen
    if (a.s[i].type != ST_FAN && (dat().fan_man[i] || dat().fan_hp[i])) {
      dat().fan_man[i] = dat().fan_hp[i] = 0;
      fan_store(i);
    }
#endif
  s_all = a;
  cfg_save();
  setup_all();
  s_meas_ms = 0;   // gleich messen
  s_ver++;
  return "";
}

// {"slot":n,"act":"tare"|"cal"|"full"|"empty"|"reset"|"vcal","kg":x,"ch":0..3,"v":Volt}
String sat_sens_action(JsonObjectConst o) {
  int i = o["slot"] | -1;
  String act = o["act"] | "";
  if (i < 0 || i >= SAT_SENS_MAX || !s_all.s[i].type) return "Sensor unbekannt";
  Lock l;
  Cfg &c = s_all.s[i];
  State &s = s_st[i];
#if SENS_PANEL_IO
  if (c.type == ST_PROBE) s.t_ms = 0;   // Tanksonden: jetzt frisch messen (sonst nur alle 60 s)
#endif
  measure(i);
  if (act == "lad") {   // Tanksonden an der Widerstandsleiter: Spannung jetzt = Stufe ch (0..4)
    int ch = o["ch"] | -1;
    if (c.type != ST_PROBE || c.mode != 2 || ch < 0 || ch >= SENS_PROBES) return "Stufe unbekannt";
    if (isnan(s.raw)) return "Noch kein Messwert – Anschluss prüfen";
    c.mv[ch] = (uint16_t)std::max(1.0f, s.raw);
  } else if ((act == "pt1" || act == "pt2") && c.type == ST_ANALOG) {   // Analogeingang: Spannung jetzt = Punkt 1/2
    if (isnan(s.raw)) return "Noch kein Messwert – Anschluss prüfen";
    float m = roundf(s.raw);
    if (m == (act == "pt1" ? c.c : c.a)) return "Punkt 1 und Punkt 2 brauchen verschiedene Spannungen";
    (act == "pt1" ? c.a : c.c) = m;
  } else if (act == "vcal") {   // ADS1115: Faktor eines Kanals aus der tatsaechlich gemessenen Spannung (Multimeter)
    int ch = o["ch"] | -1;
    float want = o["v"] | 0.0f;
    if (c.type != ST_ADS1115 || ch < 0 || ch > 3) return "Kanal unbekannt";
    float &f = ch == 0 ? c.a : ch == 1 ? c.b : ch == 2 ? c.c : c.d;
    if (f == 0) return "Kanal ist aus (Faktor 0) – erst einen Faktor eintragen und speichern";
    if (isnan(s.v[ch])) return "Noch kein Messwert – Anschluss prüfen";
    float raw = s.v[ch] / f;   // Spannung direkt am Eingang
    if (fabsf(raw) < 0.01f) return "Am Eingang liegen fast 0 V – Abgleich so nicht möglich";
    if (want <= 0) return "Bitte die gemessene Spannung in V angeben";
    f = want / raw;
  } else if (act == "reset") {
#if SENS_FLOW
    s_liters[i] = 0;
    flow_save(true);
#endif
  } else if (act == "fill" || act == "add" || act == "setl") {   // Wassertank: voll, nachgefuellt (+l), Inhalt (l)
    String e = sat_sens_water(i, act.c_str(), o["l"] | 0.0f);
    if (!e.isEmpty()) return e;
    return "";
  } else if (isnan(s.raw)) {
    return "Noch kein Messwert – Anschluss prüfen";
  } else if (act == "tare") {
    c.b = s.raw;   // HX711: leer = 0 kg
  } else if (act == "cal") {
    float kg = o["kg"] | 0.0f;
    if (kg <= 0) return "Bitte das bekannte Gewicht in kg angeben";
    if (s.raw == c.b) return "Erst „Tara“ ohne Last, dann das Gewicht auflegen";
    c.a = (s.raw - c.b) / kg;
  } else if (act == "full") {
    (c.type == ST_US ? c.a : c.c) = s.raw;   // Ultraschall: Abstand bei voll; Widerstandsgeber: Ohm bei voll
  } else if (act == "empty") {
    (c.type == ST_PROBE ? c.a : c.b) = s.raw;   // Abstand bzw. Ohm bei leer; Tanksonden: Spannung ohne Kontakt
  } else {
    return "Unbekannte Aktion";
  }
  cfg_save();
  measure(i);
  s_ver++;
  return "";
}

bool sat_sens_scale(int i, SensScale &o) {
  if (i < 0 || i >= SAT_SENS_MAX) return false;
  Lock l;
  const Cfg &c = s_all.s[i];
  if (c.type != ST_HX711) return false;
  const State &s = s_st[i];
  o.name = c.name;
  o.cal = c.a != 0;
  o.cap = c.d;
  o.tare = c.c;
  o.ok = s.ok && o.cal && !isnan(s.raw);
  o.total = o.ok ? (s.raw - c.b) / c.a : NAN;
  o.net = o.ok && c.d > 0 ? s.v[0] : NAN;
  o.pct = o.ok && c.d > 0 && !isnan(s.v[1]) ? (int)lroundf(s.v[1]) : -1;
  o.age_s = s.ms ? (int32_t)((millis() - s.ms) / 1000) : -1;
  o.status = s.status;
  return true;
}

String sat_sens_bottle(int i, float cap, float tare, bool from_full) {
  if (i < 0 || i >= SAT_SENS_MAX) return "Sensor unbekannt";
  if (!(cap > 0 && cap <= 100)) return "Bitte die Füllmenge der Flasche in kg angeben";
  Lock l;
  Cfg &c = s_all.s[i];
  if (c.type != ST_HX711) return "Sensor unbekannt";
  if (from_full) {
    if (!c.a) return "Waage noch nicht kalibriert – erst in der Weboberfläche „Tara“ und „Kalibrieren“";
    measure(i);   // frisch messen: die neue Flasche steht gerade erst drauf
    const State &s = s_st[i];
    if (!s.ok || isnan(s.raw)) return "Noch kein Messwert – Anschluss prüfen";
    float t = (s.raw - c.b) / c.a - cap;
    if (t < 0.5f) return "Zu wenig Gewicht für eine volle Flasche dieser Größe – steht sie auf der Waage?";
    tare = t;
  } else if (tare < 0) {
    tare = c.c;
  } else if (tare > 100) {
    return "Leergewicht zu groß";
  }
  c.d = cap;
  c.c = roundf(tare * 10) / 10;
  cfg_save();
  measure(i);
  s_ver++;
  return "";
}

bool sat_sens_flow(int i, SensFlow &o) {
#if SENS_FLOW
  if (i < 0 || i >= SAT_SENS_MAX) return false;
  Lock l;
  const Cfg &c = s_all.s[i];
  if (c.type != ST_FLOW) return false;
  const State &s = s_st[i];
  o = SensFlow();
  o.name = c.name;
  o.ok = s.ok;
  o.rate = s.ok ? s.v[0] : NAN;
  o.total = s_liters[i];
  o.size = c.b > 0 ? c.b : 0;
  o.liters = tank_l(i, c);
  o.today = s_today[i];
  o.yday = s_yday[i];
  o.ppl = c.a > 0 ? c.a : 450;
  o.age_s = s.ms ? (int32_t)((millis() - s.ms) / 1000) : -1;
  return true;
#else
  return false;
#endif
}

String sat_sens_water(int i, const char *how, float v) {
#if SENS_FLOW
  if (i < 0 || i >= SAT_SENS_MAX) return "Sensor unbekannt";
  Lock lk;
  Cfg &c = s_all.s[i];
  if (c.type != ST_FLOW) return "Sensor unbekannt";
  if (!strcmp(how, "reset")) {   // Verbrauch auf 0
    s_liters[i] = 0;
  } else if (!strcmp(how, "size")) {   // Tankgroesse (0 = kein Tank)
    if (!(v >= 0 && v <= 10000)) return "Tankgröße 0 bis 10000 l (0 = nur zählen)";
    bool was = c.b > 0;
    c.b = roundf(v * 10) / 10;
    if (c.b > 0 && (!was || s_tank[i] < 0)) s_tank[i] = c.b;   // Tank neu: voll annehmen
    cfg_save();
  } else if (!strcmp(how, "ppl")) {   // Impulse je Liter
    if (!(v >= 1 && v <= 100000)) return "Impulse je Liter: 1 bis 100000";
    c.a = v;
    cfg_save();
  } else {
    if (c.b <= 0) return "Für diesen Zähler ist keine Tankgröße eingestellt";
    double cur = s_tank[i] < 0 ? c.b : s_tank[i];
    if (!strcmp(how, "fill")) cur = c.b;
    else if (!strcmp(how, "add")) {
      if (!(v > 0 && v <= 10000)) return "Bitte die nachgefüllte Menge in l angeben";
      cur += v;
    } else if (!strcmp(how, "setl")) {
      if (!(v >= 0 && v <= 10000)) return "Bitte den Inhalt in l angeben";
      cur = v;
    } else {
      return "Unbekannte Aktion";
    }
    s_tank[i] = std::min<double>(std::max(0.0, cur), c.b);
  }
  State &s = s_st[i];
  s.v[1] = s_liters[i];
  s.v[3] = NAN;
  tank_values(i, c, s);
  flow_save(true);
  s_ver++;
  return "";
#else
  return "Diese Firmware hat keinen Durchflusszähler";
#endif
}

void sat_sens_for_pins(const std::function<void(int, const String &, bool, bool)> &f) {
  bool i2c = false;
  for (int i = 0; i < SAT_SENS_MAX; i++) {
    const Cfg &c = s_all.s[i];
    if (!c.type || !type_info(c.type)) continue;
    if (type_info(c.type)->i2c) {
      i2c = true;
      continue;
    }
    String n = c.name.length() ? c.name : "Sensor " + String(i + 1);
    f(c.p1, n, true, c.type == ST_OHM);
    f(c.p2, n, true, false);
#if SENS_PANEL_IO
    if (c.type == ST_PROBE && c.mode != 2)
      for (int k = 0; k < SENS_PROBES; k++) f(c.pins[k], n + " Sonde " + String(k + 1), true, false);
#endif
  }
#if !SAT_OLED
  int ms, mc;
  if (i2c && !sat_io_mpu_pins(ms, mc)) {   // I2C-Pins, sofern nicht schon der MPU-6050 sie belegt
    f(bus_sda(), "Sensoren I²C SDA", true, false);
    f(bus_scl(), "Sensoren I²C SCL", true, false);
  }
#else
  (void)i2c;
#endif
}
#endif
