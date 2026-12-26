// E-Block CBE DS-300 direkt am P4-Panel (I2C). BETA, an keinem Fahrzeug mit SOC getestet.
// Anschlussbelegung von Stecker 17 und Schaltung nach danderik88/cbe-ds300-esphome-panel (MIT):
//   PCF8574 (0x20) -> 2-Kanal-Relaismodul (Low-aktiv), Relais 1 COM->Pin 3 (GND) NC->Pin 14 (C.GEN, 12-V-Verbraucher),
//   Relais 2 COM->Pin 3 NC->Pin 6 (C.POMPA, Wasserpumpe). Ruhe = NC zu = an (Panel aus/defekt -> Camper bleibt an).
//   Optional Relais 3 (Kuehlschrank, Pinbelegung nach WomoNET): COM->Pin 15 (+12 V B2, abgesichert) NO->Pin 4
//   (+12 V schaltet das Kuehlschrank-Relais im DS-300). Immer NO: Panel aus/defekt -> Kuehlschrank aus.
//   ADS1115 (0x48, optional zweiter 0x49) -> NTC-Fuehler (3V3 -> 10 kOhm -> A -> NTC -> GND), Tanksonden
//   (3V3 -> 100 kOhm -> A -> Sonde; Pin 11 AGND -> ADS-GND), Spannungen (Teiler).
// Ab Werk aus. Werte und Schalter wie die Anschluesse eines Satelliten "CBE" (pt_ext.h).
#pragma once
#include <stdint.h>
#include <string>

#ifndef WITH_CBE
#if defined(BOARD_P4) && BOARD_P4 && !PANEL_SATELLITE && !SOC_VICTRON_EDITION
#define WITH_CBE 1
#else
#define WITH_CBE 0
#endif
#endif

#define CBE_SAT_ID "CBE"
#define CBE_CH 8   // Messeingaenge: 4 je ADS1115, bis zu zwei Bausteine

enum CbeChMode : uint8_t {
  CBE_CH_OFF = 0,
  CBE_CH_NTC = 1,     // Temperaturfuehler
  CBE_CH_FRESH = 2,   // Sonde Frischwasser (Stand in lvl %)
  CBE_CH_GREY = 3,    // Sonde Grauwasser
  CBE_CH_VOLT = 4,    // Spannung (Messwert x fac)
  CBE_CH_INPUT = 5,   // Ein/Aus-Eingang (z. B. D+, Landstrom): an, wenn Spannung > thr
};

struct CbeChannel {
  uint8_t mode = CBE_CH_OFF;
  std::string name;
  uint8_t lvl = 100;        // Sonde: Fuellstand in %, wenn nass
  float beta = 3950;        // NTC
  float r25 = 9200;         // NTC bei 25 °C (Ohm)
  float rser = 10000;       // Vorwiderstand (Ohm)
  float fac = 1;            // Spannung: Teilerfaktor
  float off = 0;            // Korrektur (°C bzw. V)
};

struct CbeCfg {
  bool on = false;
  uint8_t pcf = 0x20;       // 0 = keine Relais
  uint8_t ads1 = 0x48;      // 0 = keiner
  uint8_t ads2 = 0;         // zweiter ADS1115 (0x49..0x4B), 0 = keiner
  uint8_t bit_main = 0;     // PCF8574-Ausgang fuer 12-V-Verbraucher (0..7, 255 = keiner)
  uint8_t bit_pump = 1;     // PCF8574-Ausgang fuer Wasserpumpe
  uint8_t bit_fridge = 255; // PCF8574-Ausgang fuer Kuehlschrank (Pin 4, immer NO), 255 = keiner
  bool nc = true;           // Relais an NC (Ruhe = an); false = an NO (angezogen = an)
  bool confirm = true;      // 12 V nur nach Rueckfrage ausschalten
  float wet = 1.6f;         // Sonde nass unter dieser Spannung (V)
  float vref = 3.3f;        // Versorgung der Teiler (V)
  CbeChannel ch[CBE_CH];
};

struct CbeState {
  bool pcf_ok = false, ads1_ok = false, ads2_ok = false;
  bool main_on = true, pump_on = true;
  bool fridge_on = false;   // bleibt ueber einen Neustart erhalten (NVS)
  float v[CBE_CH];          // Rohspannung am Eingang (NAN = nicht gemessen)
  float val[CBE_CH];        // umgerechnet (°C, V, 1/0)
};

#if WITH_CBE
#include <vector>
#include "sat_proto.h"
std::vector<SatPoint> cbe_point_list();   // dieselben Punkte wie in der Geraeteliste (Vollbildseite)
uint32_t cbe_ver();                      // aendert sich mit jedem neuen Wert
void cbe_begin();
void cbe_loop();                         // aus loop(): misst reihum, blockiert nicht
CbeCfg cbe_cfg();
void cbe_set_cfg(const CbeCfg &c);
CbeState cbe_state();
enum CbeOut : uint8_t { CBE_OUT_MAIN = 0, CBE_OUT_PUMP = 1, CBE_OUT_FRIDGE = 2 };
bool cbe_set(uint8_t out, bool on, std::string *err);   // out: CbeOut
std::string cbe_scan();                  // gefundene I2C-Adressen, z. B. "0x20 0x48 0x5D"
#else
static inline void cbe_begin() {}
static inline void cbe_loop() {}
#endif
