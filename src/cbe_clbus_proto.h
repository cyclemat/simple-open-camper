// CBE CL-BUS (AL-KO ONDA) – transport- und BLE-unabhaengiger Protokollkern.
//
// Eigene Umsetzung nach eigener Protokollanalyse der App "it.cbe.clbus" (CBE CL-BUS / AL-KO ONDA Connectivity,
// React Native / Hermes). Reines Protokollwissen, kein fremder Code. BETA, an keinem Fahrzeug getestet.
//
// Zwei BLE-Transporte, EIN gemeinsames Registermodell (gleiche Adressen, gleiche Bitbelegung):
//   ICL10 : Nordic UART (6e400001/0002/0003), Nutzlast = Modbus RTU (Slave 1, CRC16-Modbus, Low-Byte zuerst)
//   TC    : Service 0x0045, Register in JSON (cmd 2001 lesen / 2002 schreiben), Antwort in zwei Lesezugriffen
//
// Dieser Kern kennt KEIN NimBLE: er baut nur Byte-Rahmen (ICL10) bzw. JSON-Zeilen (TC), zerlegt die Antworten und
// rechnet die Register in Werte um. Die BLE-Anbindung macht cbe_clbus.cpp, der spaetere Geraete-Emulator dieselben
// Funktionen in Gegenrichtung. Die Registertabellen folgen C:\zp\_fremd\CBE-CLBus (privat).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <vector>
#include <math.h>

// ---------------------------------------------------------------- Geraetearten und Register
enum ClBusTransport : uint8_t { CLB_TR_ICL10 = 0, CLB_TR_TC = 1 };

// Registerbloecke (Startadressen). FDT = Frame-Data-Tabelle (Messwerte/Zustaende/Kommandos).
#define CLB_REG_PWD_SET    50      // ICL10: Passwort eingeben (8 Register, ASCII je Ziffer)
#define CLB_REG_PWD_CHG    58      // ICL10: Passwort aendern (16 Register)
#define CLB_REG_APPINFO    768     // AppInfo (80 Register): was das Fahrzeug hat/anzeigt
#define CLB_REG_SCENERY    832     // Namen der Lichtszenen (8 je Lesezugriff)
#define CLB_REG_FDT        1024    // Frame-Data-Tabelle (88 Register)
#define CLB_REG_SYSTEM     32768   // Systemblock (125 Register)

#define CLB_N_APPINFO      80
#define CLB_N_FDT          88
#define CLB_N_SYSTEM       125

// FDT-Register einer Tabelle (1..): 1024 + (id-1)*4 + wort. Jede Tabelle hat 4 Worte.
static inline uint16_t clb_fdt_reg(uint8_t table_id, uint8_t word) { return CLB_REG_FDT + (uint16_t)(table_id - 1) * 4 + word; }

// TC-Kommandonummern (nur die fuers Lesen/Schreiben noetigen)
enum ClBusTcCmd : uint16_t { CLB_TC_READ = 2001, CLB_TC_WRITE = 2002 };
// parser_id in TC-Lesebefehlen
enum ClBusParser : uint16_t { CLB_PARSER_APPINFO = 1000, CLB_PARSER_FDT = 2000 };

// ---------------------------------------------------------------- dekodierter Zustand
// Alle Felder aus den Registertabellen, schon umgerechnet. NAN / -1 / false = kein Wert.
struct ClBusTank {
  bool present = false;
  bool ok = false;
  float pct = NAN;     // Fuellstand %
};

struct ClBusLight {       // ein Dimmkanal aus der Lichtszene (Tabelle 14)
  bool on = false;
  uint8_t bri = 0;       // 0..100 %
};

struct ClBusData {
  // Tabelle 1 – Batterie Hauptwerte
  float batt_temp = NAN;       // °C (Aufbaubatterie)
  float batt_current = NAN;    // A (negativ = Entladung)
  float batt_volt = NAN;       // V (Aufbau)
  float starter_volt = NAN;    // V (Starter)
  // Tabelle 2/3/5 – Kapazitaet, SoC/SoH
  float batt_soc = NAN;        // %
  float batt_soh = NAN;        // %
  int   batt_remain_min = -1;  // Restlaufzeit in Minuten
  float batt_used_ah = NAN;    // entnommene Kapazitaet
  float batt_nom_ah = NAN;     // Nennkapazitaet
  float batt_pct = NAN;        // Aufbaubatterie % (Tabelle 5)
  float starter_pct = NAN;     // Starterbatterie %
  uint8_t batt_type = 0;       // Bitmaske: 1 A, 2 B, 4 C, 8 Li
  bool  batt_calibrated = false;
  // Tabelle 4 – Zyklen
  int batt_full_charges = -1, batt_discharges = -1, batt_aborted = -1;
  // Tabelle 6/7 – Tanks (Index: fresh, waste, aux1, aux2, fuel, gas1, gas2)
  ClBusTank tank_fresh, tank_waste, tank_aux1, tank_aux2, tank_fuel, tank_gas1, tank_gas2;
  // Tabelle 9 – digitale Eingaenge (Rohworte, Bits siehe Doc)
  uint16_t in_w0 = 0, in_w1 = 0, in_w2 = 0, in_w3 = 0;
  // Tabelle 10 – Kommandos (zuletzt gelesene Sollworte; Basis fuers Read-Modify-Write)
  uint16_t cmd_w0 = 0, cmd_w1 = 0, cmd_w2 = 0;
  bool cmd_ok = false;         // Tabelle 10 gelesen (Sollworte gueltig)
  // Tabelle 11 – digitale Ausgaenge (tatsaechlicher Zustand)
  uint16_t out_w0 = 0, out_w1 = 0, out_w2 = 0, out_w3 = 0;
  bool out_ok = false;
  // Tabelle 14 – Lichtszene (Dimmkanaele)
  ClBusLight light_wall1, light_wall2, light_ceil1, light_ceil2, light_night1, light_night2, light_amb1, light_amb2;
  bool light_ok = false;
  // Tabelle 15 – Solarregler
  uint16_t solar_phase = 0; float solar_current = NAN, solar_volt = NAN; bool solar_ok = false;
  // Tabelle 16 – Ladegeraet
  uint16_t charger_phase = 0; float charger_current = NAN, charger_volt = NAN; bool charger_ok = false;
  // Tabelle 17 – Lichtmaschine
  float alt_current = NAN, alt_volt = NAN; bool alt_ok = false;
  // Tabelle 18 – Alarme (Rohworte)
  uint16_t alarm_w0 = 0, alarm_w1 = 0, alarm_w2 = 0; bool alarm_ok = false;
  // Tabelle 20 – Temperaturen (Bit 15 = gueltig)
  float temp_set = NAN, temp_out = NAN, temp_in = NAN;
  // Tabelle 21 – Uhr
  int clk_year = -1, clk_month = -1, clk_day = -1, clk_hour = -1, clk_min = -1;
};

// ---------------------------------------------------------------- Umrechnungshelfer (aus dem Doc)
static inline uint8_t clb_lo(uint16_t w) { return (uint8_t)(w & 0xFF); }
static inline uint8_t clb_hi(uint16_t w) { return (uint8_t)(w >> 8); }
// int16 aus uint16
static inline int16_t clb_s16(uint16_t w) { return (int16_t)w; }
// Temperatur Tabelle 20: Bit 15 gueltig, Bits 0..14 = 15-Bit-Zweierkomplement / 10 -> °C
bool clb_temp15(uint16_t w, float &out_c);
// Tank aus einem Wort (lo = %, Bit 14/15 = nicht vorhanden); round5 = auf 5 % runden (Tabelle 6)
void clb_tank_from_word(uint16_t w, bool round5, ClBusTank &t);

// ---------------------------------------------------------------- CRC (ICL10, Modbus)
uint16_t clb_crc16(const uint8_t *d, size_t n);   // CRC16/Modbus, Init 0xFFFF, Poly 0xA001

// ---------------------------------------------------------------- ICL10: Modbus-RTU-Rahmen
// Bauen (Slave 1). Liefert die Laenge; o muss >= 8 + 2*num (bei Write Multiple) bzw. 8 fassen.
size_t clb_mb_read(uint8_t *o, uint16_t addr, uint16_t num);                       // FC 03
size_t clb_mb_write1(uint8_t *o, uint16_t addr, uint16_t val);                     // FC 06
size_t clb_mb_writeN(uint8_t *o, uint16_t addr, const uint16_t *vals, uint16_t n); // FC 16 (0x10)
// Antwort vollstaendig? (ueber die gesammelten Notification-Bytes) – true, wenn der Rahmen ganz da ist.
bool clb_mb_complete(const uint8_t *d, size_t n);
// Leseantwort (FC 03) auspacken: pruefen (Slave 1, FC, ByteCount, CRC), Register nach out (Big-Endian). Liefert Anzahl.
int clb_mb_parse_read(const uint8_t *d, size_t n, uint16_t *out, int max_out);

// ---------------------------------------------------------------- TC: JSON-Rahmen (Service 0x0045)
// Lese-/Schreibkommando fuer 0xFE01 bauen. msg_id: Zufallszahl 1000..65534 (vom Aufrufer), kommt in der Antwort zurueck.
// data/num: bei WRITE die Registerwerte, bei READ data=nullptr. parser: 0 = weglassen.
std::string clb_tc_cmd(uint16_t cmd, uint16_t addr, uint16_t num, const uint16_t *data, uint16_t parser, uint32_t msg_id);
// Antwort (0xFF01 + ggf. 0xFF02 aneinandergehaengt) pruefen und Register auslesen.
// Prueft result (!= -1), addr/num == Anfrage, bei Lesezugriffen parser == Anfrage, msg_id == Anfrage.
// Liefert Anzahl Register in out, -1 = Fehler/unpassend. want_parser: 0 = nicht pruefen.
int clb_tc_parse(const char *json, size_t len, uint16_t want_addr, uint16_t want_num, uint16_t want_parser,
                 uint32_t want_msg_id, uint16_t *out, int max_out);

// ---------------------------------------------------------------- Systemblock (§8, Register 32768..)
// Jeder Geraeteblock hat einen gemeinsamen Kopf: +0 Bit15 anzeigen, +1 vendorId, +2 functionId, +3 variantId,
// +5 Bit15 online. Die Ident-Trippel sind CI-BUS-Produktkennungen (Supplier/Function/Variant).
struct ClBusDevHead {
  bool present = false;     // Block ueberhaupt gelesen
  bool show = false;        // +0 Bit 15
  bool online = false;      // +5 Bit 15
  uint16_t vendor = 0, func = 0, variant = 0;
};

enum ClBusIcl12Variant : uint8_t { CLB_ICL12_BASIC = 0, CLB_ICL12_ADVANCE = 1, CLB_ICL12_PRO = 2 };

struct ClBusSystem {
  ClBusDevHead sys;
  uint8_t icl12 = CLB_ICL12_BASIC;    // aus sys.variant (3 = pro, 2 = advance, sonst basic)
  // GPS (32784)
  ClBusDevHead gps;
  int gps_year = -1, gps_month = -1, gps_day = -1, gps_hour = -1, gps_min = -1, gps_sec = -1;
  // Neigung (32800)
  ClBusDevHead tilt;
  int16_t tilt_x = 0, tilt_y = 0, tilt_z = 0;
  // Warmwasser / Kombiheizung (32816) – Truma Combi / Alde
  ClBusDevHead combi;
  bool combi_on = false; float combi_set_c = NAN; uint8_t combi_energy = 0;
  bool combi_gas = false, combi_busy = false, combi_error = false;
  uint16_t combi_ctrl = 0, combi_temp_raw = 0;    // 32822 / 32824 (Basis fuers Schreiben)
  // Luftheizung (32832) – Truma-Sicht und Webasto-Sicht auf dieselben Register
  ClBusDevHead air;
  bool air_on = false, air_auto = false; float air_set_c = NAN;      // Truma-Sicht (32840)
  bool wb_heat = false; uint8_t wb_fan = 0, wb_mode = 0, wb_status = 0; float wb_set_c = NAN, wb_inner_c = NAN;
  uint16_t air_w6 = 0, air_w7 = 0, air_w8 = 0, air_alarm = 0;        // 32838/39/40, 32841 (Basis fuers Schreiben)
  // Klimaanlage (32848)
  ClBusDevHead ac;
  bool ac_on = false, ac_auto = false, ac_busy = false, ac_error = false;
  uint8_t ac_workmode = 0; uint16_t ac_fan = 0; float ac_set_c = NAN;
  uint16_t ac_ctrl = 0, ac_fan_raw = 0, ac_temp_raw = 0;            // 32854/55/56
  // Kuehlschrank (32864)
  ClBusDevHead fridge;
  bool fridge_on = false, fridge_night = false, fridge_turbo = false, fridge_door = false;
  uint8_t fridge_mode = 0, fridge_level = 0, fridge_energy = 0, fridge_error = 0;
  uint16_t fridge_ctrl = 0;                                          // 32870
  // SuperB-Batterie (32880)
  ClBusDevHead superb;
  float sb_current = NAN, sb_volt = NAN, sb_temp = NAN, sb_soc = NAN, sb_soh = NAN, sb_avail_ah = NAN, sb_used_ah = NAN, sb_nom_ah = NAN;
};

// ---------------------------------------------------------------- AppInfo (§7, Register 768..847)
// Beschreibt, was das Fahrzeug hat und anzeigt, und bis zu 9 frei belegbare Kommandos (je 5 Register).
struct ClBusFreeCmd {
  bool present = false;
  uint16_t icon = 0;
  uint8_t write_bit = 0, write_frame = 0, read_bit = 0, read_frame = 0;
};
struct ClBusAppInfo {
  bool ok = false;
  char dev_id[4] = {0, 0, 0, 0};    // 3 Zeichen
  bool show_temp_in = false, show_temp_out = false;
  bool b1_volt = false, b1_pct = false;                 // Starterbatterie
  bool b2_volt = false, b2_current = false, b2_pct = false, b2_soc = false;   // Aufbaubatterie (Auswahl)
  bool tank_fresh = false, cmd_water_fill = false, tank_waste = false;
  uint8_t aux1_icon = 0, aux2_icon = 0;                 // 0 = nicht vorhanden
  bool has_charger = false, has_solar = false, has_remote_onoff = false, has_scenery = false;
  ClBusFreeCmd cmd[9];
};

// ---------------------------------------------------------------- Dekodieren
// Die 88 FDT-Register (reg[0] = Register 1024) in den Zustand umrechnen.
void clb_decode_fdt(const uint16_t *reg, int n, ClBusData &d);
// Die 125 Systemregister (reg[0] = Register 32768) umrechnen.
void clb_decode_system(const uint16_t *reg, int n, ClBusSystem &s);
// Die 80 AppInfo-Register (reg[0] = Register 768) umrechnen.
void clb_decode_appinfo(const uint16_t *reg, int n, ClBusAppInfo &a);

// ---------------------------------------------------------------- Kommandos kodieren (§9)
// Ein Bit in einem Wort setzen/loeschen (fuer Read-Modify-Write von Tabelle 10 bzw. Systemblock).
static inline uint16_t clb_bit(uint16_t word, uint8_t bit, bool on) { return on ? (uint16_t)(word | (1u << bit)) : (uint16_t)(word & ~(1u << bit)); }
// Ein Wort in Tabelle 10 (Kommandos). word_idx 0..2 -> Register 1060..1062. Liefert Register und schreibt *val.
static inline uint16_t clb_cmd_reg(uint8_t word_idx) { return clb_fdt_reg(10, word_idx); }
// Freies Kommando aus AppInfo: Schreibadresse und -wert (Impuls: nur das eine Bit).
// Liefert false, wenn das Kommando nicht belegt ist.
bool clb_free_cmd_write(const ClBusFreeCmd &c, uint16_t &addr, uint16_t &val);
// Zustand eines freien Kommandos: Register und Bit im FDT (readFrame/readBit). false = kein Lesebit.
bool clb_free_cmd_read(const ClBusFreeCmd &c, uint16_t &addr, uint8_t &bit);
// Panel ein/aus (Impuls auf Register 1057): ein = 0x0008, aus = 0x0010.
#define CLB_REG_PANEL 1057
static inline uint16_t clb_panel_val(bool on) { return on ? 0x0008 : 0x0010; }
