// CBE CL-BUS (AL-KO ONDA) – Protokollkern, siehe cbe_clbus_proto.h.
// Eigene Umsetzung nach eigener Protokollanalyse; kein fremder Code. Registertabellen: C:\zp\_fremd\CBE-CLBus (privat).
#include "cbe_clbus_proto.h"
#include <ArduinoJson.h>

// ---------------------------------------------------------------- Helfer
bool clb_temp15(uint16_t w, float &out_c) {
  if (!(w & 0x8000)) { out_c = NAN; return false; }        // Bit 15 = gueltig
  uint16_t raw = w & 0x7FFF;                                // 15 Bit
  int16_t s = (raw & 0x4000) ? (int16_t)(raw - 0x8000) : (int16_t)raw;   // 15-Bit-Zweierkomplement
  out_c = s / 10.0f;
  return true;
}

void clb_tank_from_word(uint16_t w, bool round5, ClBusTank &t) {
  if (w & 0xC000) { t.present = false; t.ok = false; t.pct = NAN; return; }   // Bit 14/15 = nicht vorhanden
  t.present = true;
  int pct = clb_lo(w);
  if (pct > 100) pct = 100;
  if (round5) pct = ((pct + 2) / 5) * 5;
  t.ok = true;
  t.pct = (float)pct;
}

// ---------------------------------------------------------------- CRC16/Modbus
uint16_t clb_crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) {
    c ^= *d++;
    for (int i = 0; i < 8; i++) c = (c & 1) ? (uint16_t)((c >> 1) ^ 0xA001) : (uint16_t)(c >> 1);
  }
  return c;
}

static inline size_t mb_finish(uint8_t *o, size_t n) {   // CRC anhaengen, Low-Byte zuerst
  uint16_t c = clb_crc16(o, n);
  o[n] = (uint8_t)(c & 0xFF);
  o[n + 1] = (uint8_t)(c >> 8);
  return n + 2;
}

// ---------------------------------------------------------------- ICL10 / Modbus RTU
size_t clb_mb_read(uint8_t *o, uint16_t addr, uint16_t num) {
  o[0] = 1; o[1] = 0x03;
  o[2] = (uint8_t)(addr >> 8); o[3] = (uint8_t)addr;
  o[4] = (uint8_t)(num >> 8);  o[5] = (uint8_t)num;
  return mb_finish(o, 6);
}

size_t clb_mb_write1(uint8_t *o, uint16_t addr, uint16_t val) {
  o[0] = 1; o[1] = 0x06;
  o[2] = (uint8_t)(addr >> 8); o[3] = (uint8_t)addr;
  o[4] = (uint8_t)(val >> 8);  o[5] = (uint8_t)val;
  return mb_finish(o, 6);
}

size_t clb_mb_writeN(uint8_t *o, uint16_t addr, const uint16_t *vals, uint16_t n) {
  o[0] = 1; o[1] = 0x10;
  o[2] = (uint8_t)(addr >> 8); o[3] = (uint8_t)addr;
  o[4] = (uint8_t)(n >> 8);    o[5] = (uint8_t)n;
  o[6] = (uint8_t)(n * 2);
  for (uint16_t i = 0; i < n; i++) { o[7 + i * 2] = (uint8_t)(vals[i] >> 8); o[8 + i * 2] = (uint8_t)vals[i]; }
  return mb_finish(o, 7 + (size_t)n * 2);
}

bool clb_mb_complete(const uint8_t *d, size_t n) {
  if (n < 2) return false;
  uint8_t fc = d[1];
  if (fc & 0x80) return n >= 5;                 // Fehlerantwort
  if (fc == 0x03 || fc == 0x04) {
    if (n < 3) return false;
    return n >= (size_t)(3 + d[2] + 2);
  }
  if (fc == 0x06 || fc == 0x10) return n >= 8;
  return false;
}

int clb_mb_parse_read(const uint8_t *d, size_t n, uint16_t *out, int max_out) {
  if (n < 5 || d[0] != 1 || d[1] != 0x03) return -1;
  int bc = d[2];
  if ((int)n < 3 + bc + 2) return -1;
  uint16_t crc = clb_crc16(d, 3 + bc);
  if ((uint8_t)(crc & 0xFF) != d[3 + bc] || (uint8_t)(crc >> 8) != d[3 + bc + 1]) return -1;
  int cnt = bc / 2;
  if (cnt > max_out) cnt = max_out;
  for (int i = 0; i < cnt; i++) out[i] = (uint16_t)((d[3 + i * 2] << 8) | d[3 + i * 2 + 1]);   // Big-Endian
  return cnt;
}

// ---------------------------------------------------------------- TC / JSON
std::string clb_tc_cmd(uint16_t cmd, uint16_t addr, uint16_t num, const uint16_t *data, uint16_t parser, uint32_t msg_id) {
  JsonDocument doc;
  doc["cmd"] = cmd;
  doc["addr"] = addr;
  doc["num"] = num;
  if (data) {
    JsonArray a = doc["data"].to<JsonArray>();
    for (uint16_t i = 0; i < num; i++) a.add(data[i]);
  } else {
    doc["data"] = nullptr;
  }
  if (parser) doc["parser_id"] = parser;
  doc["msg_id"] = msg_id;
  std::string out;
  serializeJson(doc, out);
  return out;
}

int clb_tc_parse(const char *json, size_t len, uint16_t want_addr, uint16_t want_num, uint16_t want_parser,
                 uint32_t want_msg_id, uint16_t *out, int max_out) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len)) return -1;
  if (doc["result"].is<int>() && doc["result"].as<int>() == -1) return -1;   // "empty response"
  if (doc["msg_id"].is<uint32_t>() && doc["msg_id"].as<uint32_t>() != want_msg_id) return -1;
  if (doc["addr"].is<uint16_t>() && doc["addr"].as<uint16_t>() != want_addr) return -1;
  if (doc["num"].is<uint16_t>() && doc["num"].as<uint16_t>() != want_num) return -1;
  if (want_parser && doc["parser_id"].is<uint16_t>() && doc["parser_id"].as<uint16_t>() != want_parser) return -1;
  JsonArrayConst a = doc["data"].as<JsonArrayConst>();
  if (a.isNull()) return -1;
  int cnt = 0;
  for (JsonVariantConst v : a) {
    if (cnt >= max_out) break;
    out[cnt++] = (uint16_t)(v.as<long>() & 0xFFFF);
  }
  return cnt;
}

// ---------------------------------------------------------------- FDT dekodieren
void clb_decode_fdt(const uint16_t *reg, int n, ClBusData &d) {
  // Wort einer Tabelle holen (id 1.., wort 0..3); ausserhalb = 0 und "nicht gelesen".
  auto have = [&](uint8_t id) -> bool { return (id - 1) * 4 + 3 < n; };
  auto R = [&](uint8_t id, uint8_t w) -> uint16_t { int i = (id - 1) * 4 + w; return (i >= 0 && i < n) ? reg[i] : 0; };

  // Tabelle 1 – Batterie Hauptwerte
  if (have(1)) {
    d.batt_temp = clb_s16(R(1, 0)) / 10.0f;
    d.batt_current = clb_s16(R(1, 1)) / 10.0f;
    d.batt_volt = R(1, 2) / 100.0f;
    d.starter_volt = R(1, 3) / 100.0f;
  }
  // Tabelle 2 – Restlaufzeit, entnommene Kapazitaet
  if (have(2)) {
    d.batt_remain_min = clb_lo(R(2, 0)) * 60 + clb_hi(R(2, 0));
    d.batt_used_ah = (float)R(2, 1);
  }
  // Tabelle 3 – Status (Kalibrierung, Typ, SoH/SoC)
  if (have(3)) {
    d.batt_calibrated = clb_lo(R(3, 0)) != 0;
    d.batt_type = clb_lo(R(3, 2));
    d.batt_soh = clb_hi(R(3, 2));
    d.batt_soc = clb_lo(R(3, 3));
  }
  // Tabelle 4 – Zyklen
  if (have(4)) {
    d.batt_aborted = R(4, 1);
    d.batt_full_charges = clb_lo(R(4, 2));
    d.batt_discharges = clb_hi(R(4, 2));
  }
  // Tabelle 5 – Prozentwerte
  if (have(5)) {
    d.batt_nom_ah = clb_lo(R(5, 0));
    d.batt_pct = clb_hi(R(5, 0));
    d.starter_pct = clb_lo(R(5, 1));
  }
  // Tabelle 6 – Wassertanks (auf 5 % gerundet)
  if (have(6)) {
    clb_tank_from_word(R(6, 0), true, d.tank_aux2);
    clb_tank_from_word(R(6, 1), true, d.tank_aux1);
    clb_tank_from_word(R(6, 2), true, d.tank_waste);
    clb_tank_from_word(R(6, 3), true, d.tank_fresh);
  }
  // Tabelle 7 – Kraftstoff / Gas
  if (have(7)) {
    clb_tank_from_word(R(7, 0), false, d.tank_fuel);
    clb_tank_from_word(R(7, 1), false, d.tank_gas2);
    clb_tank_from_word(R(7, 2), false, d.tank_gas1);
  }
  // Tabelle 9 – digitale Eingaenge (roh)
  if (have(9)) { d.in_w0 = R(9, 0); d.in_w1 = R(9, 1); d.in_w2 = R(9, 2); d.in_w3 = R(9, 3); }
  // Tabelle 10 – Kommandos (Sollworte, Basis fuers Schreiben)
  if (have(10)) { d.cmd_w0 = R(10, 0); d.cmd_w1 = R(10, 1); d.cmd_w2 = R(10, 2); d.cmd_ok = true; }
  // Tabelle 11 – digitale Ausgaenge (Ist)
  if (have(11)) { d.out_w0 = R(11, 0); d.out_w1 = R(11, 1); d.out_w2 = R(11, 2); d.out_w3 = R(11, 3); d.out_ok = true; }
  // Tabelle 14 – Lichtszene: je Wort hi = Kanal 1, lo = Kanal 2; je Byte Bit 7 = an, Bits 0..6 = Helligkeit.
  if (have(14)) {
    auto lt = [](uint8_t b, ClBusLight &o) { o.on = (b & 0x80) != 0; o.bri = (uint8_t)lroundf((b & 0x7F) * 100.0f / 127.0f); };
    lt(clb_hi(R(14, 0)), d.light_wall1);  lt(clb_lo(R(14, 0)), d.light_wall2);
    lt(clb_hi(R(14, 1)), d.light_ceil1);  lt(clb_lo(R(14, 1)), d.light_ceil2);
    lt(clb_hi(R(14, 2)), d.light_night1); lt(clb_lo(R(14, 2)), d.light_night2);
    lt(clb_hi(R(14, 3)), d.light_amb1);   lt(clb_lo(R(14, 3)), d.light_amb2);
    d.light_ok = true;
  }
  // Tabelle 15 – Solarregler
  if (have(15)) { d.solar_phase = R(15, 0); d.solar_current = R(15, 1) / 100.0f; d.solar_volt = R(15, 2) / 100.0f; d.solar_ok = true; }
  // Tabelle 16 – Ladegeraet
  if (have(16)) { d.charger_phase = R(16, 0); d.charger_current = R(16, 1) / 100.0f; d.charger_volt = R(16, 2) / 100.0f; d.charger_ok = true; }
  // Tabelle 17 – Lichtmaschine
  if (have(17)) { d.alt_current = clb_s16(R(17, 0)) / 10.0f; d.alt_volt = R(17, 1) / 100.0f; d.alt_ok = true; }
  // Tabelle 18 – Alarme (roh)
  if (have(18)) { d.alarm_w0 = R(18, 0); d.alarm_w1 = R(18, 1); d.alarm_w2 = R(18, 2); d.alarm_ok = true; }
  // Tabelle 20 – Temperaturen (Bit 15 = gueltig)
  if (have(20)) { clb_temp15(R(20, 0), d.temp_set); clb_temp15(R(20, 1), d.temp_out); clb_temp15(R(20, 2), d.temp_in); }
  // Tabelle 21 – Uhr
  if (have(21)) {
    d.clk_year = clb_lo(R(21, 0)); d.clk_month = clb_hi(R(21, 0));
    d.clk_day = clb_lo(R(21, 1));  d.clk_min = clb_hi(R(21, 1));
    d.clk_hour = clb_lo(R(21, 2));
  }
}

// ---------------------------------------------------------------- Systemblock dekodieren
void clb_decode_system(const uint16_t *reg, int n, ClBusSystem &s) {
  auto at = [&](int off) -> uint16_t { return (off >= 0 && off < n) ? reg[off] : 0; };
  auto head = [&](int base, ClBusDevHead &h) {
    if (base + 5 >= n) { h.present = false; return; }
    h.present = true;
    h.show = (at(base + 0) & 0x8000) != 0;
    h.vendor = at(base + 1); h.func = at(base + 2); h.variant = at(base + 3);
    h.online = (at(base + 5) & 0x8000) != 0;
  };
  // 32768 System
  head(0, s.sys);
  s.icl12 = s.sys.variant == 3 ? CLB_ICL12_PRO : s.sys.variant == 2 ? CLB_ICL12_ADVANCE : CLB_ICL12_BASIC;
  // 32784 GPS (Offset 16)
  head(16, s.gps);
  if (s.gps.present) {
    s.gps_year = at(22); s.gps_month = clb_lo(at(23)); s.gps_day = clb_hi(at(23));
    s.gps_hour = clb_lo(at(24)); s.gps_min = clb_hi(at(24)); s.gps_sec = at(25);
  }
  // 32800 Neigung (Offset 32)
  head(32, s.tilt);
  if (s.tilt.present) { s.tilt_x = clb_s16(at(38)); s.tilt_y = clb_s16(at(39)); s.tilt_z = clb_s16(at(40)); }
  // 32816 Warmwasser / Kombiheizung (Offset 48): Steuerwort 32822 (Offset 54), Temperatur 32824 (Offset 56)
  head(48, s.combi);
  if (s.combi.present) {
    s.combi_ctrl = at(54); s.combi_temp_raw = at(56);
    s.combi_on = (s.combi_temp_raw & 0x8000) != 0;
    s.combi_set_c = (s.combi_temp_raw & 0x7FFF) / 10.0f;
    s.combi_energy = (uint8_t)(s.combi_ctrl & 0x0F);
    s.combi_gas = (s.combi_ctrl & (1u << 10)) != 0;
    s.combi_busy = (s.combi_ctrl & (1u << 14)) != 0;
    s.combi_error = (s.combi_ctrl & (1u << 15)) != 0;
  }
  // 32832 Luftheizung (Offset 64): 32838/39/40/41 = Offsets 70/71/72/73
  head(64, s.air);
  if (s.air.present) {
    s.air_w6 = at(70); s.air_w7 = at(71); s.air_w8 = at(72); s.air_alarm = at(73);
    // Truma-Sicht (32840)
    s.air_on = (s.air_w8 & 0x8000) != 0;
    s.air_auto = (s.air_w8 & 0x4000) != 0;
    s.air_set_c = (s.air_w8 & 0x0FFF) / 10.0f;
    // Webasto-Sicht auf dieselben Register
    s.wb_heat = (s.air_w7 & (1u << 6)) != 0;
    s.wb_fan = (uint8_t)(s.air_w7 & 0x07);
    s.wb_mode = (uint8_t)((s.air_w7 >> 3) & 0x03);
    s.wb_status = (uint8_t)((s.air_w7 >> 7) & 0x0F);
    s.wb_set_c = (float)clb_hi(s.air_w6) - 50.0f;
    s.wb_inner_c = (float)clb_lo(s.air_w8) - 50.0f;
  }
  // 32848 Klimaanlage (Offset 80): 32854/55/56 = Offsets 86/87/88
  head(80, s.ac);
  if (s.ac.present) {
    s.ac_ctrl = at(86); s.ac_fan_raw = at(87); s.ac_temp_raw = at(88);
    s.ac_on = (s.ac_ctrl & 0x8000) != 0;
    s.ac_auto = (s.ac_ctrl & 0x4000) != 0;
    s.ac_workmode = (uint8_t)(s.ac_ctrl & 0x1F);
    s.ac_fan = s.ac_fan_raw;
    s.ac_set_c = (s.ac_temp_raw & 0x0FFF) / 10.0f;
    s.ac_busy = (s.ac_temp_raw & (1u << 14)) != 0;
    s.ac_error = (s.ac_temp_raw & (1u << 15)) != 0;
  }
  // 32864 Kuehlschrank (Offset 96, 8 Register): 32870/71 = Offsets 102/103
  head(96, s.fridge);
  if (s.fridge.present) {
    s.fridge_ctrl = at(102);
    uint16_t w7 = at(103);
    s.fridge_on = (s.fridge_ctrl & 0x8000) != 0;
    s.fridge_night = (s.fridge_ctrl & 0x4000) != 0;
    s.fridge_turbo = (s.fridge_ctrl & 0x2000) != 0;
    s.fridge_mode = (uint8_t)((s.fridge_ctrl >> 4) & 0x03);
    s.fridge_level = (uint8_t)(s.fridge_ctrl & 0x07);
    s.fridge_door = (w7 & 0x8000) != 0;
    s.fridge_energy = (uint8_t)((w7 >> 8) & 0x03);
    s.fridge_error = (uint8_t)(w7 & 0x07);
  }
  // 32880 SuperB-Batterie (Offset 112, 13 Register): +6..+12 = Offsets 118..124
  head(112, s.superb);
  if (s.superb.present) {
    s.sb_current = clb_s16(at(118)) / 10.0f;
    s.sb_volt = at(119) / 10.0f;
    s.sb_temp = clb_s16(at(120)) / 10.0f;
    s.sb_soc = clb_hi(at(121)); s.sb_soh = clb_lo(at(121));
    s.sb_avail_ah = at(122) / 10.0f; s.sb_used_ah = at(123) / 10.0f; s.sb_nom_ah = at(124) / 10.0f;
  }
}

// ---------------------------------------------------------------- AppInfo dekodieren
void clb_decode_appinfo(const uint16_t *reg, int n, ClBusAppInfo &a) {
  if (n < 11) { a.ok = false; return; }
  auto at = [&](int off) -> uint16_t { return (off >= 0 && off < n) ? reg[off] : 0; };
  a.ok = true;
  for (int i = 0; i < 3; i++) a.dev_id[i] = (char)(at(i) & 0xFF);
  a.dev_id[3] = 0;
  a.show_temp_in = (at(3) & 1) != 0;
  a.show_temp_out = (at(3) & 2) != 0;
  a.b1_volt = (at(4) & 1) != 0; a.b1_pct = (at(4) & 2) != 0;
  a.b2_volt = (at(5) & 1) != 0; a.b2_current = (at(5) & 2) != 0; a.b2_pct = (at(5) & 8) != 0; a.b2_soc = (at(5) & 16) != 0;
  a.tank_fresh = (at(6) & 1) != 0; a.cmd_water_fill = (at(6) & 2) != 0;
  a.tank_waste = (at(7) & 1) != 0;
  a.aux1_icon = (uint8_t)at(8); a.aux2_icon = (uint8_t)at(9);
  a.has_charger = (at(10) & 1) != 0; a.has_solar = (at(10) & 2) != 0;
  a.has_remote_onoff = (at(10) & 4) != 0; a.has_scenery = (at(10) & 8) != 0;
  static const int base[9] = {16, 21, 26, 32, 37, 42, 48, 53, 58};
  for (int i = 0; i < 9; i++) {
    int b = base[i];
    if (b + 4 >= n) break;
    ClBusFreeCmd &c = a.cmd[i];
    c.icon = at(b + 0);
    c.write_bit = (uint8_t)at(b + 1); c.write_frame = (uint8_t)at(b + 2);
    c.read_bit = (uint8_t)at(b + 3); c.read_frame = (uint8_t)at(b + 4);
    c.present = c.write_frame != 0 || c.read_frame != 0;
  }
}

// ---------------------------------------------------------------- Kommandos kodieren
bool clb_free_cmd_write(const ClBusFreeCmd &c, uint16_t &addr, uint16_t &val) {
  if (!c.present || c.write_frame == 0) return false;
  addr = clb_fdt_reg(c.write_frame, c.write_bit / 16);
  val = (uint16_t)(1u << (c.write_bit % 16));
  return true;
}

bool clb_free_cmd_read(const ClBusFreeCmd &c, uint16_t &addr, uint8_t &bit) {
  if (!c.present || c.read_frame == 0) return false;
  addr = clb_fdt_reg(c.read_frame, c.read_bit / 16);
  bit = c.read_bit % 16;
  return true;
}
