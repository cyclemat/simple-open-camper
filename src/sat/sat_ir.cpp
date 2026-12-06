// IR-Satellit – siehe sat_ir.h. BETA, an keinem Geraet getestet.
//
// MaxxFan Deluxe: Protokollwissen aus brown-studios/esphome-maxxfan-protocol (MIT, Copyright (c) 2025 Jeff Brown) und
// mcgyver78/dbus-maxxfan (MIT), eigene Umsetzung. 38 kHz, ein Symbol = 834 µs (Original-Fernbedienung; 800 µs geht
// auch), Puls (Traeger an) = 0, Pause = 1. Je Byte: Startbit (Puls), 8 Datenbits LSB zuerst, 2 Stoppbits (Pause);
// 16 Byte ohne Vorspann, danach 8 Symbole Pause. Jeder Rahmen enthaelt den ganzen Zustand:
//   5A A5 80 7F 40 BF 20 DF 10 CC  ZUSTAND  TEMPO(10..100 %)  SOLL(°F 29..99)  FF 23  XOR(Byte 10..14)
//   ZUSTAND: Bit 0 an, Bit 1 Sonderbit (Automatik oder an mit geschlossenem Deckel), Bit 2 Abluft (sonst Zuluft),
//            Bit 3 Deckel offen, Bit 4 Automatik (Thermostat), Bit 5 zweimal piepen
//
// Truma Saphir: der IR-Code ist nirgends entschluesselt (tedesco1968 hat nur Rohaufnahmen). Deshalb allgemein
// "Anlernen": ein IR-Empfaenger (38 kHz, Ausgang im Ruhezustand high) an einem GPIO, jede Flanke per Interrupt mit
// micros() aufgenommen; eine Aufnahme endet nach 150 ms Ruhe. Gesendet wird die Folge mit 38 kHz Traeger.
#include "sat_ir.h"
#if WITH_SAT_IR
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <vector>
#include "driver/gpio.h"
#include "sat_io.h"
#include "../heat_ext.h"

namespace {
std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
int8_t s_pin = -1;
uint8_t s_dev = 0;
bool s_ready = false;
uint32_t s_sent = 0;      // gesendete Rahmen (Anzeige)
String s_err;
volatile uint32_t s_ver = 1;

void load() {
  Preferences p;
  if (p.begin("satir", true)) {
    s_pin = p.getChar("pin", -1);
    s_dev = p.getUChar("dev", 0);
    p.end();
  }
}
void save() {
  Preferences p;
  if (!p.begin("satir", false)) return;
  p.putChar("pin", s_pin);
  p.putUChar("dev", s_dev);
  p.end();
}

void hw_stop() {
  if (s_ready && s_pin >= 0) {
    rmtDeinit(s_pin);
    gpio_reset_pin((gpio_num_t)s_pin);
  }
  s_ready = false;
}

void hw_start() {
  hw_stop();
  s_err = "";
  if (s_pin < 0) return;
  if (!GPIO_IS_VALID_OUTPUT_GPIO(s_pin)) {
    s_err = "Diesen GPIO gibt es nicht als Ausgang";
    return;
  }
  String o = sat_io_pin_owner(s_pin);
  if (!o.isEmpty()) {
    s_err = "GPIO ist schon belegt: " + o;
    return;
  }
  if (!rmtInit(s_pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) {
    s_err = "IR-Sender (RMT) liess sich nicht einrichten";
    return;
  }
  s_ready = true;
  log_i("IR: Sender an GPIO %d", s_pin);
}

// ---------------------------------------------------------------- MaxxFan Deluxe
const char *MF_MODES[4] = {"Abluft", "Zuluft", "Umluft", "Auto"};   // Umluft = Deckel zu (Deckenluefter)
const char *MF_FANS[6] = {"10 %", "30 %", "50 %", "70 %", "90 %", "100 %"};
const uint8_t MF_SPEED[6] = {10, 30, 50, 70, 90, 100};
struct Mf {
  bool on = false;
  uint8_t mode = 0, fan = 2;
  float target = 21;
  bool sent = false;
} s_mf;

bool mf_send() {
  Mf m;
  {
    Lock l;
    m = s_mf;
  }
  uint8_t st = 0;
  if (m.on) {
    st |= 0x01;
    if (m.mode == 0 || m.mode == 3) st |= 0x04;   // Abluft (Automatik: Abluft)
    if (m.mode != 2) st |= 0x08;                  // Deckel offen
    if (m.mode == 3) st |= 0x10;
    if (m.mode == 2 || m.mode == 3) st |= 0x02;   // Sonderbit
  }
  int f = (int)(m.target * 1.8f) + 32;   // wie die Fernbedienung: abschneiden, nicht runden
  f = constrain(f, 29, 99);
  uint8_t b[16] = {0x5A, 0xA5, 0x80, 0x7F, 0x40, 0xBF, 0x20, 0xDF, 0x10, 0xCC, st, MF_SPEED[m.fan < 6 ? m.fan : 2],
                   (uint8_t)f, 0xFF, 0x23, 0};
  b[15] = b[10] ^ b[11] ^ b[12] ^ b[13] ^ b[14];
  // Symbole -> Puls/Pause-Laengen (gleiche Pegel zusammengefasst)
  const uint16_t T = 834;
  std::vector<uint16_t> us;
  bool cur = true;   // erstes Symbol ist das Startbit (Puls)
  uint32_t run = 0;
  auto sym = [&](bool pulse) {
    if (pulse != cur) {
      us.push_back((uint16_t)run);
      run = 0;
      cur = pulse;
    }
    run += T;
  };
  for (int i = 0; i < 16; i++) {
    sym(true);
    for (int k = 0; k < 8; k++) sym(!((b[i] >> k) & 1));   // 0 = Puls
    sym(false);
    sym(false);
  }
  for (int k = 0; k < 8; k++) sym(false);
  us.push_back((uint16_t)run);
  bool ok = sat_ir_send_raw(us.data(), us.size(), 38000, 0.33f);
  Lock l;
  if (ok) s_mf.sent = true;
  s_ver++;
  return ok;
}

bool mf_get(TrumaHeatInfo &o) {
  Lock l;
  if (!(s_dev & SAT_IR_MAXXFAN) || !s_ready) return false;
  o = TrumaHeatInfo();
  o.key = "trumaheat:maxxfan";
  o.source = "MaxxFan Deluxe (IR)";
  o.aircon = true;
  o.has_water = false;
  o.has_el = false;
  o.energy_writable = false;
  o.energy_style = HES_NONE;
  for (int i = 0; i < 4; i++) o.mode_names[i] = MF_MODES[i];
  o.mode_count = 4;
  for (int i = 0; i < 6; i++) o.fan_names[i] = MF_FANS[i];
  o.fan_count = 6;
  o.connected = true;
  o.has = true;
  o.heat_on = s_mf.on;
  o.heat_mode = s_mf.mode;
  o.fan = s_mf.fan;
  o.room_target = s_mf.target;
  o.running = s_mf.on;
  o.status = s_mf.sent ? "Gesendet (IR, ohne Rückmeldung)" : "Noch nichts gesendet";
  return true;
}
uint32_t mf_version() { return s_ver; }
void mf_set_heat(bool on, float t, uint8_t mode) {
  {
    Lock l;
    s_mf.on = on;
    if (mode < 4) s_mf.mode = mode;
    if (!isnan(t)) s_mf.target = constrain(t, -2.0f, 37.0f);
  }
  mf_send();
}
void mf_set_fan(uint8_t idx) {
  {
    Lock l;
    if (idx >= 6) return;
    s_mf.fan = idx;
    if (s_mf.mode == 3) s_mf.mode = 0;   // Tempo waehlen = von Hand (wie an der Fernbedienung)
  }
  mf_send();
}
// ---------------------------------------------------------------- Anlernen (IR-Empfaenger) und angelernte Tasten
// Gepackt: je Dauer ein Byte in 10 µs (bis 2540 µs), sonst 0xFF + 2 Byte (LE, 10 µs) – ein Klima-Code ~300–600 Byte.
struct Key {
  String name;
  std::vector<uint8_t> on, off;
  bool state = false;   // nur mit Aus-Code: zuletzt gesendet
} s_key[SAT_IR_KEYS];
int8_t s_rx = -1;
const size_t REC_MAX = 700;          // Flanken je Aufnahme
const size_t STORE_MAX = 6000;       // alle Codes zusammen (NVS hat 20 KB)
const uint32_t LEARN_TIMEOUT_MS = 20000, FRAME_GAP_US = 150000;
uint16_t *s_rec = nullptr;           // nur waehrend des Anlernens
volatile size_t s_rec_n = 0;
volatile uint32_t s_rec_last = 0;    // micros() der letzten Flanke, 0 = noch keine
int8_t s_learn = -1;                 // Taste, die gerade angelernt wird
bool s_learn_off = false;
uint32_t s_learn_ms = 0;
String s_lmsg;

void IRAM_ATTR rx_isr() {
  uint32_t t = micros();
  if (!s_rec) return;
  if (!s_rec_last) {   // erste Flanke = Beginn des ersten Pulses
    s_rec_last = t ? t : 1;
    return;
  }
  size_t n = s_rec_n;
  if (n >= REC_MAX) return;
  uint32_t d = t - s_rec_last;
  s_rec_last = t;
  s_rec[n] = d > 65535 ? 65535 : (uint16_t)d;
  s_rec_n = n + 1;
}

std::vector<uint8_t> pack(const uint16_t *us, size_t n) {
  std::vector<uint8_t> r;
  r.reserve(n + 8);
  for (size_t i = 0; i < n; i++) {
    uint32_t u = (us[i] + 5) / 10;
    if (u < 255) {
      r.push_back((uint8_t)u);
    } else {
      r.push_back(0xFF);
      r.push_back(u & 0xFF);
      r.push_back(u >> 8);
    }
  }
  return r;
}
std::vector<uint16_t> unpack(const std::vector<uint8_t> &p) {
  std::vector<uint16_t> r;
  for (size_t i = 0; i < p.size(); i++) {
    uint32_t u = p[i];
    if (u == 0xFF && i + 2 < p.size()) {
      u = p[i + 1] | (p[i + 2] << 8);
      i += 2;
    }
    r.push_back((uint16_t)min<uint32_t>(u * 10, 65535));
  }
  return r;
}

size_t store_used() {
  size_t n = 0;
  for (auto &k : s_key) n += k.on.size() + k.off.size();
  return n;
}

void keys_load() {
  Preferences p;
  if (!p.begin("satirk", true)) return;
  s_rx = p.getChar("rx", -1);
  for (int i = 0; i < SAT_IR_KEYS; i++) {
    Key &k = s_key[i];
    k.name = p.getString(("n" + String(i)).c_str(), "");
    for (int w = 0; w < 2; w++) {
      String nm = (w ? "b" : "a") + String(i);
      std::vector<uint8_t> &v = w ? k.off : k.on;
      size_t len = p.isKey(nm.c_str()) ? p.getBytesLength(nm.c_str()) : 0;
      v.assign(len, 0);
      if (len) p.getBytes(nm.c_str(), v.data(), len);
    }
  }
  p.end();
}
void key_save(int i) {
  Preferences p;
  if (!p.begin("satirk", false)) return;
  const Key &k = s_key[i];
  p.putString(("n" + String(i)).c_str(), k.name);
  for (int w = 0; w < 2; w++) {
    String nm = (w ? "b" : "a") + String(i);
    const std::vector<uint8_t> &v = w ? k.off : k.on;
    if (v.empty())
      p.remove(nm.c_str());
    else
      p.putBytes(nm.c_str(), v.data(), v.size());
  }
  p.end();
}
void rx_save() {
  Preferences p;
  if (!p.begin("satirk", false)) return;
  p.putChar("rx", s_rx);
  p.end();
}

void learn_stop() {
  if (s_rx >= 0 && s_rec) detachInterrupt(s_rx);
  uint16_t *b = s_rec;
  s_rec = nullptr;
  free(b);
  s_learn = -1;
}

String learn_start(int slot, bool off) {
  if (slot < 0 || slot >= SAT_IR_KEYS) return "Diese Taste gibt es nicht";
  if (s_rx < 0) return "Erst den GPIO des IR-Empfängers eintragen";
  if (off && s_key[slot].on.empty()) return "Erst den An-Code anlernen";
  learn_stop();
  s_rec = (uint16_t *)malloc(REC_MAX * sizeof(uint16_t));
  if (!s_rec) return "Zu wenig Speicher";
  s_rec_n = 0;
  s_rec_last = 0;
  s_learn = slot;
  s_learn_off = off;
  s_learn_ms = millis();
  s_lmsg = "Fernbedienung auf den Empfänger richten und die Taste drücken …";
  pinMode(s_rx, INPUT_PULLUP);
  attachInterrupt(s_rx, rx_isr, CHANGE);
  s_ver++;
  return "";
}

bool key_send(int i, bool off) {
  std::vector<uint8_t> p;
  {
    Lock l;
    p = off ? s_key[i].off : s_key[i].on;
  }
  if (p.empty()) return false;
  std::vector<uint16_t> us = unpack(p);
  return sat_ir_send_raw(us.data(), us.size(), 38000, 0.33f);
}

const HeatExt MF_EXT = {"trumaheat:maxxfan", "MaxxAir", "IR", mf_get, mf_version, mf_set_heat, nullptr, nullptr,
                        nullptr, mf_set_fan};
}  // namespace

bool sat_ir_send_raw(const uint16_t *us, size_t n, uint32_t carrier_hz, float duty) {
  Lock l;
  if (!s_ready || !n) return false;
  if (!rmtSetCarrier(s_pin, true, false, carrier_hz, duty)) return false;
  std::vector<rmt_data_t> d((n + 1) / 2);
  for (size_t i = 0; i < n; i += 2) {
    rmt_data_t &x = d[i / 2];
    x.level0 = 1;
    x.duration0 = us[i] > 32767 ? 32767 : us[i];
    x.level1 = 0;
    x.duration1 = i + 1 < n ? (us[i + 1] > 32767 ? 32767 : us[i + 1]) : 100;
  }
  bool ok = rmtWrite(s_pin, d.data(), d.size(), 1000);
  if (ok) s_sent++;
  return ok;
}

void sat_ir_begin() {
  {
    Lock l;
    load();
    keys_load();
    hw_start();
  }
  heat_ext_add(&MF_EXT);   // liefert nur Daten, wenn MaxxFan gewaehlt und der Sender bereit ist
}

void sat_ir_json(JsonObject o) {
  Lock l;
  o["pin"] = s_pin;
  o["dev"] = s_dev;
  o["ready"] = s_ready;
  o["sent"] = s_sent;
  o["err"] = s_err;
  o["rx"] = s_rx;
  o["learn"] = s_learn;
  o["loff"] = s_learn_off;
  o["lmsg"] = s_lmsg;
  o["used"] = store_used();
  o["cap"] = STORE_MAX;
  JsonArray a = o["keys"].to<JsonArray>();
  for (auto &k : s_key) {
    JsonObject x = a.add<JsonObject>();
    x["n"] = k.name;
    x["on"] = k.on.size();
    x["off"] = k.off.size();
  }
}

String sat_ir_set(JsonObjectConst d) {
  Lock l;
  // Angelernte Tasten: {"key":i,"name":".."} | {"learn":i,"off":b} | {"cancel":1} | {"test":i,"off":b} | {"del":i,"off":b}
  if (d["key"].is<int>()) {
    int i = d["key"].as<int>();
    if (i < 0 || i >= SAT_IR_KEYS) return "Diese Taste gibt es nicht";
    s_key[i].name = String(d["name"] | "").substring(0, 24);
    key_save(i);
    s_ver++;
    return "";
  }
  if (d["learn"].is<int>()) return learn_start(d["learn"].as<int>(), d["off"] | false);
  if (d["cancel"].is<int>()) {
    learn_stop();
    s_lmsg = "Abgebrochen";
    s_ver++;
    return "";
  }
  if (d["test"].is<int>()) {
    int i = d["test"].as<int>();
    if (i < 0 || i >= SAT_IR_KEYS) return "Diese Taste gibt es nicht";
    if (!s_ready) return "Erst den GPIO der IR-LED eintragen";
    return key_send(i, d["off"] | false) ? "" : "Senden fehlgeschlagen (kein Code?)";
  }
  if (d["del"].is<int>()) {
    int i = d["del"].as<int>();
    if (i < 0 || i >= SAT_IR_KEYS) return "Diese Taste gibt es nicht";
    if (d["off"] | false) {
      s_key[i].off.clear();
    } else {
      s_key[i].on.clear();
      s_key[i].off.clear();
    }
    s_key[i].state = false;
    key_save(i);
    s_ver++;
    return "";
  }
  if (d["rx"].is<int>()) {
    int8_t rx = (int8_t)constrain(d["rx"].as<int>(), -1, 48);
    if (rx != s_rx) {
      if (rx >= 0 && !GPIO_IS_VALID_GPIO(rx)) return "Diesen GPIO gibt es nicht";
      if (rx >= 0 && rx == s_pin) return "Empfänger und IR-LED brauchen getrennte GPIOs";
      if (rx >= 0 && !sat_io_pin_owner(rx).isEmpty()) return "GPIO ist schon belegt: " + sat_io_pin_owner(rx);
      learn_stop();
      s_rx = rx;
      rx_save();
    }
  }
  int8_t pin = d["pin"].is<int>() ? (int8_t)constrain(d["pin"].as<int>(), -1, 48) : s_pin;
  uint8_t dev = d["dev"].is<int>() ? (uint8_t)(d["dev"].as<int>() & (SAT_IR_MAXXFAN | SAT_IR_SAPHIR)) : s_dev;
  bool pin_changed = pin != s_pin;
  if (pin_changed && pin >= 0 && pin == s_rx) return "Empfänger und IR-LED brauchen getrennte GPIOs";
  s_dev = dev;
  if (pin_changed) {
    hw_stop();
    s_pin = pin;
    hw_start();
  }
  save();
  s_ver++;
  return s_err;
}

bool sat_ir_uses(int pin) {
  Lock l;
  return pin >= 0 && (pin == s_pin || pin == s_rx);
}

void sat_ir_loop() {
  Lock l;
  if (s_learn < 0) return;
  uint32_t last = s_rec_last;
  uint32_t now = micros();
  size_t n = s_rec_n;
  if (last && n && (int32_t)(now - last) > (int32_t)FRAME_GAP_US) {
    int i = s_learn;
    bool off = s_learn_off;
    std::vector<uint8_t> p;
    if (n >= 8) p = pack(s_rec, n);
    learn_stop();
    if (p.empty()) {
      s_lmsg = "Nur Störungen empfangen – bitte noch einmal";
    } else {
      std::vector<uint8_t> &dst = off ? s_key[i].off : s_key[i].on;
      if (store_used() - dst.size() + p.size() > STORE_MAX) {
        s_lmsg = "Speicher voll – erst eine andere Taste entfernen";
      } else {
        dst = p;
        if (s_key[i].name.isEmpty()) s_key[i].name = String("IR-Taste ") + String(i + 1);
        key_save(i);
        s_lmsg = String("Angelernt: ") + n + " Flanken" + (n >= REC_MAX ? " (abgeschnitten, Code sehr lang)" : "");
      }
    }
    s_ver++;
  } else if (millis() - s_learn_ms > LEARN_TIMEOUT_MS) {
    learn_stop();
    s_lmsg = "Nichts empfangen – Verdrahtung des Empfängers prüfen";
    s_ver++;
  }
}

bool sat_ir_has_keys() {
  Lock l;
  for (auto &k : s_key)
    if (!k.on.empty()) return true;
  return false;
}

void sat_ir_points(std::vector<SatPoint> &r, uint32_t nonce) {
  Lock l;
  if (!s_ready) return;
  for (int i = 0; i < SAT_IR_KEYS; i++) {
    const Key &k = s_key[i];
    if (k.on.empty()) continue;
    SatPoint p;
    p.kind = SP_SWITCH;
    p.idx = SAT_IR_IDX_BASE + i;
    p.id = sat_point_id(SP_SWITCH, p.idx);
    p.name = (k.name.isEmpty() ? String("IR-Taste ") + String(i + 1) : k.name).c_str();
    p.ok = true;
    p.on = !k.off.empty() && k.state;
    p.nonce = nonce;
    p.age_s = 0;
    p.status = k.off.empty() ? "Taster (IR)" : "IR, ohne Rückmeldung";
    r.push_back(p);
  }
}

bool sat_ir_key(uint8_t idx, uint8_t val) {
  if (!sat_ir_is_idx(idx)) return false;
  int i = idx - SAT_IR_IDX_BASE;
  bool off;
  {
    Lock l;
    const Key &k = s_key[i];
    if (k.on.empty() || !s_ready) return false;
    if (k.off.empty()) {
      if (val == 0) return true;   // Taster: "aus" heisst nichts tun
      off = false;
    } else {
      bool on = val == 2 ? !k.state : val != 0;
      off = !on;
    }
  }
  bool ok = key_send(i, off);
  Lock l;
  if (ok && !s_key[i].off.empty()) s_key[i].state = !off;
  s_ver++;
  return ok;
}

uint32_t sat_ir_version() { return s_ver; }
#endif
