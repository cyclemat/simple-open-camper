// Dometic-Geraete am CI-BUS – siehe dometic_cibus.h und docs/protokolle/cibus.md
//
// LIN 19200 Baud 8N1, Pruefsumme erweitert (LIN 2.x) – klassisch wird beim Empfang auch angenommen.
// Das Panel fragt als Master jede Sekunde die Zustandsrahmen der eingeschalteten Geraete ab; fuehrt schon ein anderes
// Bedienteil den Bus, hoert es nur mit.
//
// Kuehlschrank RC10 / RCL10.4 (Kompressor) – Zustand 0x0C, Befehl 0x0B:
//   D0 Bit 0–1 Versorgung (0 230 V, 1 24 V, 2 12 V), Bit 3–4 Betriebsart (0 Normal, 2 Silent, 3 Turbo), Bit 5 = 1,
//      Bit 6 Kompressor laeuft   D1 Stufe 1–5   D2 Bit 5 Tuer offen   D6 Bit 0–6 Fehlercode   D7 Bit 7 an
//   Befehl: D0 = 0x20 | Betriebsart<<3 | Versorgung, D1 Stufe, D2 0x80, D3–D6 0, D7 = an<<7 | Uebernahme (0x0C);
//   zweimal mit Uebernahme-Merker, dann ohne.
// Kuehlschrank RM / RML (Absorber) – Zustand 0x0C, Befehl 0x0B:
//   B0 Bit 0–2 gewaehlte Betriebsart (0 aus, 1 Auto, 3 Gas, 5 12 V, 7 230 V), Bit 3–4 gerade genutzte Energie
//      (1 Gas, 2 12 V, 3 230 V) – passt zu den Mitschnitten 0x09 Auto/Gas, 0x0B Gas, 0x15 12 V, 0x19 Auto/230 V, 0x1F
//   B1 Kuehlstufe, Bits gespiegelt: 8 = 1, 4 = 2, C = 3, 2 = 4, A = 5   B2 Bit 0 Tuerrahmenheizung   B3 Fehler
//   (6 12-V-Leitung getrennt, 50 kein Gas)   B4 Temperatur/Tuer (Bit 4 Tuer offen?)   B5 Luefter
//   Befehl: Betriebsart, Stufe, Tuerheizung, Stunde (BCD), Minute (BCD), FF FF FF
// Solarregler – Zustand 0x20: B0–1 Spannung LE x 0,01 V, B2–3 Strom LE x 0,1 A, B4 Bit 0–1 Phase (Bulk/MPPT,
//   Absorption, Float, Desulfatierung), Bit 2 an, Bit 3 reduziert, Bit 4 Sicherung/Fehler, Bit 6 MPPT aktiv
// Ladegeraet – Zustand 0x16 bzw. 0x19: B0 Strom x 0,2 A, B1 Bit 0 Silent, 1 reduziert, 2 Fehler, 3 laedt.
//   Der Steuerrahmen (0x15/0x18, Ladespannung) ist bewusst NICHT eingebaut (umgeht Schutzfunktionen).
// Klimaanlage – Zustand 0x17, je nach Hersteller anders belegt (Befehl 0x08 nur fuer Truma eingebaut):
//   Dometic: B0 Bit 0–2 Modus (0 Auto, 1 Kuehlen, 2 Entfeuchten, 3 Heizen, 4 Lueften), Bit 3 Schlafmodus, Bit 7 an;
//            B1 Bit 1–3 Luefter (0 niedrig, 1 mittel, 2 hoch, 3 Turbo, 4 Auto) – Solltemperatur unklar, nur Rohwert
//   Truma Aventa/Saphir: B0–1 Ist-Temperatur (Bit 0–11 x 0,1 – 273 °C), B2–3 Soll (0 = aus), B4 Luefter (0x71 niedrig,
//            0x72 mittel, 0x73 hoch, 0x74 Nacht), B5 Bit 0–3 Modus (0 aus, 4 Lueften, 5 Kuehlen, 6 Heizen, 7 Auto),
//            Bit 5 Stoerung, B6 Licht %
//   Truma-Befehl 0x08: B0–1 Soll (Bit 0–11 wie oben, Bit 12–15 Regelart 0 normal 16–31 °C, 1 Automatik 18–25 °C),
//            B2 Luefter 0x71–0x74, B3 Modus 0/4/5/6/7, B4–5 0xFF, B6 Licht 0–100 % (0xFF ohne Licht), B7 0xFF
// Wechselrichter – nur Zustand 0x1D lesen:
//   D0 Eingangsspannung (Skalierung unsicher, hier 0,1 V)   D1 Ausgangsstrom A   D2 Last %
//   D3 Bit 0 UVP, 1 OVP, 2 Ueberlast, 3 Fehler   D4 Bit 0 an, 1 Netz OK, 2 LIN-Fehler, 3 Einstellfehler,
//   4 Uebertemperatur, 5 Batterie niedrig, 6 Batterie hoch, 7 Netz-Sync   D5 Bit 6 Bypass, Bit 7 Netz-Sync
//   Der Steuerrahmen 0x1C ist bewusst NICHT eingebaut (umgeht Schutzfunktionen).
// Ohne Master zeigt ein Dometic-Kuehlschrank "W04". Die Innentemperatur steht in keinem bekannten Rahmen.
#include "app_config.h"
#include "dometic_cibus.h"
#if WITH_CIBUS
#include <Arduino.h>
#include <math.h>
#include <mutex>
#include <string.h>
#include <time.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "heat_ext.h"   // Truma-Klimaanlage am CI-BUS als Klima-Kachel
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint8_t ID_CMD = 0x0B, ID_STATUS = 0x0C, ID_AC_CMD = 0x08;
// abgefragte Zustandsrahmen je Geraet und Befehlsrahmen anderer Master (zeigen an, dass schon jemand den Bus fuehrt)
enum Slot : uint8_t { S_FRIDGE, S_INV, S_SOLAR, S_CHG1, S_CHG2, S_AC, S_N };
const uint8_t SLOT_ID[S_N] = {0x0C, 0x1D, 0x20, 0x16, 0x19, 0x17};
const uint8_t CMD_IDS[] = {0x0B, 0x1C, 0x15, 0x18, 0x08};
const uint8_t SYNC = 0x0C;   // RC10: Uebernahme-Merker in D7 (toluen-kodekrets; Morett85 nur 0x08)
const uint32_t POLL_MS = 1000, LISTEN_MS = 3000, LOST_MS = 30000, OTHER_MASTER_MS = 15000;

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
uart_port_t s_uart = UART_NUM_1;
int s_rx = -1, s_tx = -1, s_en = -1;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
bool s_running = false;
uint8_t s_dev = CI_DOMETIC_RC;   // Kuehlschrank: CI_DOMETIC_RC, CI_DOMETIC_RM oder CI_NO_FRIDGE
bool s_ctl = false;
uint8_t s_ext = 0;   // CI_X_*

struct Frame {
  bool has = false;
  uint8_t d[8] = {};
  uint32_t ms = 0;
  bool fresh() const { return has && millis() - ms < LOST_MS; }
};
Frame s_f[S_N];
Frame &s_fr = s_f[S_FRIDGE];
uint32_t s_other_ms = 0;     // zuletzt einen fremden Master gesehen
bool s_master = false;       // Panel fragt selbst ab
uint8_t s_fails = 0;         // unbeantwortete Abfragen in Folge

struct Cmd {
  bool pend = false;
  bool on = false;
  uint8_t level = 3;
  uint8_t mode = 0;          // RC10: 0/2/3 (Normal/Silent/Turbo); RM: 1/3/5/7 (Auto/Gas/12 V/230 V)
} s_cmd;
std::string s_note;          // Ergebnis des letzten Befehls (leer = ok)

// Truma Aventa/Saphir: vorgemerkter Befehl 0x08 (Ausgangspunkt ist der zuletzt gemeldete Zustand)
struct AcCmd {
  bool pend = false;
  uint8_t mode = 0;          // 0 aus, 4 Lueften, 5 Kuehlen, 6 Heizen, 7 Auto
  uint8_t fan = 0x71;        // 0x71 niedrig … 0x74 Nacht
  float target = 22;         // °C
  uint8_t light = 0xFF;      // 0–100 %, 0xFF = kein Licht
} s_ac;
uint8_t s_ac_last = 5;       // zuletzt genutzte Betriebsart (Einschalten ohne Angabe)
std::string s_ac_note;

uint8_t pid_of(uint8_t id) {
  id &= 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return id | (p0 << 6) | (p1 << 7);
}
uint8_t sum(uint8_t start, const uint8_t *d, size_t n) {
  unsigned s = start;
  for (size_t i = 0; i < n; i++) {
    s += d[i];
    if (s >= 256) s -= 255;
  }
  return (uint8_t)~s;
}
bool sum_ok(uint8_t id, const uint8_t *d, uint8_t ck) { return ck == sum(pid_of(id), d, 8) || ck == sum(0, d, 8); }

bool fridge() { return s_dev == CI_DOMETIC_RC || s_dev == CI_DOMETIC_RM; }
bool slot_on(int i) {
  switch (i) {
    case S_FRIDGE: return fridge();
    case S_INV: return s_ext & CI_X_INV;
    case S_SOLAR: return s_ext & CI_X_SOLAR;
    case S_CHG1:
    case S_CHG2: return s_ext & CI_X_CHG;
    case S_AC: return s_ext & (CI_X_AC_DOM | CI_X_AC_TRUMA);
    default: return false;
  }
}

// RM: Kuehlstufe mit gespiegelten Bits (laut Liste des Nutzers); 1..5 direkt als Rueckfall
const uint8_t RM_LV[6] = {0, 0x8, 0x4, 0xC, 0x2, 0xA};
int rm_level(uint8_t b) {
  for (int i = 1; i <= 5; i++)
    if (b == RM_LV[i]) return i;
  return b >= 1 && b <= 5 ? b : -1;
}
uint8_t bcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

void take(Frame &f, const uint8_t *d, bool own) {
  Lock l;
  if (!f.has || memcmp(f.d, d, 8)) s_ver++;
  memcpy(f.d, d, 8);
  f.has = true;
  f.ms = millis();
  if (!own) s_other_ms = millis();
}

void send_break() {
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uart_set_baudrate(s_uart, 9600);   // 0x00 mit halber Baudrate = 18 Bit dominant
  const uint8_t z = 0;
  uart_write_bytes(s_uart, (const char *)&z, 1);
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uart_set_baudrate(s_uart, 19200);
  delayMicroseconds(200);
  uart_flush_input(s_uart);
}

// Kopf senden (Break, 0x55, PID) und die Antwort des Geraets einsammeln
bool poll(uint8_t id, uint8_t out[8]) {
  const uint8_t h[2] = {0x55, pid_of(id)};
  uart_flush_input(s_uart);
  send_break();
  uart_write_bytes(s_uart, (const char *)h, 2);
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uint8_t b[32];
  int n = 0;
  int64_t until = esp_timer_get_time() + 30000;
  while (n < (int)sizeof(b) && esp_timer_get_time() < until) {
    int r = uart_read_bytes(s_uart, b + n, sizeof(b) - n, pdMS_TO_TICKS(5));
    if (r > 0) n += r;
    for (int i = 0; i + 11 <= n; i++)
      if (b[i] == 0x55 && b[i + 1] == h[1] && sum_ok(id, b + i + 2, b[i + 10])) {
        memcpy(out, b + i + 2, 8);
        return true;
      }
  }
  return false;
}

// Rahmen mit Daten vom Master senden (Break, 0x55, PID, 8 Byte, erweiterte Pruefsumme)
void send_frame(uint8_t id, const uint8_t d[8]) {
  uint8_t f[11];
  f[0] = 0x55;
  f[1] = pid_of(id);
  memcpy(f + 2, d, 8);
  f[10] = sum(f[1], d, 8);
  send_break();
  uart_write_bytes(s_uart, (const char *)f, sizeof(f));
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(30));
  delayMicroseconds(800);
  uart_flush_input(s_uart);   // eigenes Echo verwerfen
}

// Mithoeren: Zustaende uebernehmen; fremde Befehle zeigen einen anderen Master an
void listen(uint32_t ms) {
  static uint8_t b[64];
  static int n = 0;
  uint32_t t0 = millis();
  while (millis() - t0 < ms && !s_stop) {
    int r = uart_read_bytes(s_uart, b + n, sizeof(b) - n, pdMS_TO_TICKS(20));
    if (r <= 0) continue;
    n += r;
    int i = 0;
    for (; i + 11 <= n; i++) {
      if (b[i] != 0x55) continue;
      const uint8_t p = b[i + 1];
      const uint8_t *d = b + i + 2;
      bool hit = false;
      for (int k = 0; k < S_N && !hit; k++)
        if (p == pid_of(SLOT_ID[k]) && sum_ok(SLOT_ID[k], d, b[i + 10])) {
          take(s_f[k], d, false);
          hit = true;
        }
      for (uint8_t id : CMD_IDS)
        if (!hit && p == pid_of(id) && sum_ok(id, d, b[i + 10])) {
          Lock l;
          s_other_ms = millis();
          hit = true;
        }
      if (!hit) continue;
      i += 10;
    }
    int keep = n - i;
    if (keep > 10) keep = 10;
    memmove(b, b + n - keep, keep);
    n = keep;
  }
}

// stimmt der gemeldete Zustand mit dem Befehl ueberein?
bool matches(const uint8_t *d, const Cmd &c) {
  if (s_dev == CI_DOMETIC_RC) {
    bool on = d[7] & 0x80;
    if (on != c.on) return false;
    if (!c.on) return true;
    return d[1] == c.level && ((d[0] >> 3) & 3) == c.mode;
  }
  const uint8_t m = d[0] & 7;
  if (!c.on) return m == 0;
  return m == c.mode && rm_level(d[1]) == c.level;
}

void build(const Cmd &c, const uint8_t *st, uint8_t f[8]) {
  if (s_dev == CI_DOMETIC_RC) {
    const uint8_t f0[8] = {(uint8_t)(0x20 | (c.mode << 3) | (st[0] & 0x03)), c.level, 0x80, 0, 0, 0, 0, (uint8_t)(c.on ? 0x80 : 0)};
    memcpy(f, f0, 8);
    return;
  }
  int hh = 0, mm = 0;   // Uhr des Kuehlschranks aus der Panel-Uhr (sonst 00:00)
  time_t now = time(nullptr);
  if (now > 1700000000) {
    struct tm t;
    localtime_r(&now, &t);
    hh = t.tm_hour;
    mm = t.tm_min;
  }
  const uint8_t f0[8] = {(uint8_t)(c.on ? c.mode : 0), RM_LV[c.level], (uint8_t)(st[2] & 0x01), bcd(hh), bcd(mm), 0xFF, 0xFF, 0xFF};
  memcpy(f, f0, 8);
}

void run_cmd() {
  Cmd c;
  uint8_t st[8];
  {
    Lock l;
    c = s_cmd;
    memcpy(st, s_fr.d, 8);
  }
  uint8_t f[8];
  build(c, st, f);
  bool ok = false;
  for (int attempt = 0; attempt < 3 && !ok && !s_stop; attempt++) {
    if (s_dev == CI_DOMETIC_RC) {
      f[7] = (uint8_t)((c.on ? 0x80 : 0) | SYNC);
      send_frame(ID_CMD, f);
      vTaskDelay(pdMS_TO_TICKS(50));
      send_frame(ID_CMD, f);
      vTaskDelay(pdMS_TO_TICKS(50));
      f[7] = c.on ? 0x80 : 0;
      send_frame(ID_CMD, f);
    } else {
      send_frame(ID_CMD, f);
      vTaskDelay(pdMS_TO_TICKS(50));
      send_frame(ID_CMD, f);
    }
    for (int i = 0; i < 6 && !ok && !s_stop; i++) {   // bis 1,5 s auf die Uebernahme warten
      vTaskDelay(pdMS_TO_TICKS(250));
      uint8_t d[8];
      if (poll(ID_STATUS, d)) {
        take(s_fr, d, true);
        ok = matches(d, c);
      }
    }
  }
  Lock l;
  // Hat jemand waehrenddessen einen neuen Befehl gegeben, bleibt der stehen
  if (s_cmd.pend && s_cmd.on == c.on && s_cmd.level == c.level && s_cmd.mode == c.mode) s_cmd.pend = false;
  s_note = ok ? "" : tr("Kühlschrank hat den Befehl nicht übernommen");
  if (!ok) log_w("Dometic CI-BUS: Befehl nicht übernommen (an %d, Stufe %u, Betriebsart %u)", c.on, c.level, c.mode);
  s_ver++;
}

// ---------------------------------------------------------------- Truma-Klimaanlage steuern (0x08)
float truma_temp(uint16_t raw) { return (raw & 0x0FFF) * 0.1f - 273.0f; }
uint16_t ac_raw(const AcCmd &c) {
  float t = isnan(c.target) ? 22 : c.target;
  const float lo = c.mode == 7 ? 18 : 16, hi = c.mode == 7 ? 25 : 31;
  t = t < lo ? lo : t > hi ? hi : t;
  uint16_t r = (uint16_t)lroundf((t + 273.0f) * 10.0f) & 0x0FFF;
  return c.mode == 7 ? (uint16_t)(r | 0x1000) : r;   // Bit 12: Regelart Automatik
}
bool ac_matches(const uint8_t *d, const AcCmd &c) {
  if ((d[5] & 0x0F) != c.mode) return false;
  if (!c.mode) return true;
  const int soll = (d[2] | (d[3] << 8)) & 0x0FFF, want = ac_raw(c) & 0x0FFF;
  if (soll - want > 5 || want - soll > 5) return false;          // 0,5 °C Spielraum
  if (c.mode != 7 && d[4] != c.fan) return false;
  if (c.light <= 100 && d[6] <= 100 && (d[6] + 10 < c.light || d[6] > c.light + 10)) return false;
  return true;
}
void run_ac() {
  AcCmd c;
  {
    Lock l;
    c = s_ac;
  }
  const uint16_t t = ac_raw(c);
  const uint8_t f[8] = {(uint8_t)(t & 0xFF), (uint8_t)(t >> 8), c.fan, c.mode, 0xFF, 0xFF, c.light, 0xFF};
  bool ok = false;
  for (int attempt = 0; attempt < 3 && !ok && !s_stop; attempt++) {
    send_frame(ID_AC_CMD, f);
    vTaskDelay(pdMS_TO_TICKS(50));
    send_frame(ID_AC_CMD, f);
    for (int i = 0; i < 8 && !ok && !s_stop; i++) {   // bis 2 s auf die Uebernahme warten
      vTaskDelay(pdMS_TO_TICKS(250));
      uint8_t d[8];
      if (poll(SLOT_ID[S_AC], d)) {
        take(s_f[S_AC], d, true);
        ok = ac_matches(d, c);
      }
    }
  }
  Lock l;
  if (s_ac.pend && s_ac.mode == c.mode && s_ac.fan == c.fan && s_ac.target == c.target && s_ac.light == c.light)
    s_ac.pend = false;
  s_ac_note = ok ? "" : tr("Klimaanlage hat den Befehl nicht übernommen");
  if (!ok)
    log_w("Truma CI-BUS: Klima-Befehl nicht übernommen (%02X %02X %02X %02X FF FF %02X FF)", f[0], f[1], f[2], f[3], f[6]);
  s_ver++;
}

// Befehl vormerken; mode/fan/light < 0 bzw. target NAN = unveraendert
bool ac_queue(int mode, float target, int fan, int light, std::string *err) {
  Lock l;
  const Frame &fr = s_f[S_AC];
  const char *e = nullptr;
  if (!s_running || !(s_ext & CI_X_AC_TRUMA)) e = "Keine Truma-Klimaanlage am CI-BUS eingerichtet";
  else if (!s_ctl) e = "Schalten ist nicht erlaubt (Gas/Heizung → CI-BUS)";
  else if (!s_master) e = "Ein anderes Bedienteil ist Master – Schalten geht nur ohne";
  else if (!fr.fresh()) e = "Zustand der Klimaanlage noch nicht gelesen";
  if (e) {
    s_ac_note = tr(e);
    if (err) *err = s_ac_note;
    s_ver++;
    return false;
  }
  const uint8_t *v = fr.d;
  if (!s_ac.pend) {
    const uint8_t m = v[5] & 0x0F;
    s_ac.mode = m == 0 || (m >= 4 && m <= 7) ? m : 0;
    s_ac.fan = v[4] >= 0x71 && v[4] <= 0x74 ? v[4] : 0x71;
    const uint16_t soll = v[2] | (v[3] << 8);
    s_ac.target = (soll & 0x0FFF) ? roundf(truma_temp(soll)) : 22;
    s_ac.light = v[6] <= 100 ? v[6] : 0xFF;
  }
  if (mode >= 0) s_ac.mode = (uint8_t)mode;
  if (!isnan(target)) s_ac.target = roundf(target);
  if (fan >= 0) s_ac.fan = (uint8_t)fan;
  if (light >= 0 && s_ac.light != 0xFF) s_ac.light = (uint8_t)(light > 100 ? 100 : light);
  if (s_ac.mode) s_ac_last = s_ac.mode;
  s_ac.pend = true;
  s_ac_note.clear();
  s_ver++;
  return true;
}

void poll_one(uint8_t id, Frame &fr) {
  uint8_t d[8];
  if (poll(id, d)) {
    take(fr, d, true);
    Lock l;
    s_fails = 0;
    return;
  }
  bool reset;
  {
    Lock l;
    reset = ++s_fails >= 5;
    if (reset) s_fails = 0;
  }
  if (reset) {   // Leitung haengt? Pins neu setzen (wie Morett85)
    uart_set_pin(s_uart, s_tx, s_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (s_rx >= 0) gpio_pullup_en((gpio_num_t)s_rx);
    uart_flush_input(s_uart);
  }
}

void task(void *) {
  listen(LISTEN_MS);
  uint32_t last = 0;
  while (!s_stop) {
    bool other, pend, ac_pend;
    {
      Lock l;
      other = s_other_ms && millis() - s_other_ms < OTHER_MASTER_MS;
      if (s_master == other) {
        s_master = !other;
        s_ver++;
        log_i("Dometic CI-BUS: %s", other ? "anderer Master am Bus – nur mithören" : "Panel ist Master");
      }
      pend = s_cmd.pend;
      ac_pend = s_ac.pend;
    }
    if (!other) {
      if (pend && s_ctl && fridge()) {
        run_cmd();
        last = millis();
      } else if (ac_pend && s_ctl) {
        run_ac();
        last = millis();
      } else if (millis() - last >= POLL_MS) {
        last = millis();
        bool first = true;
        for (int k = 0; k < S_N && !s_stop; k++) {
          if (!slot_on(k)) continue;
          if (!first) listen(15);   // kurze Pause zwischen den Rahmen
          first = false;
          poll_one(SLOT_ID[k], s_f[k]);
        }
      }
    } else if (pend || ac_pend) {
      Lock l;
      if (pend) s_note = tr("Ein anderes Bedienteil ist Master – Schalten geht nur ohne");
      if (ac_pend) s_ac_note = tr("Ein anderes Bedienteil ist Master – Schalten geht nur ohne");
      s_cmd.pend = s_ac.pend = false;
      s_ver++;
    }
    listen(100);
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
const char *rc_mode_name(uint8_t m) { return m == 2 ? "Silent" : m == 3 ? "Turbo" : m == 0 ? "Normal" : "?"; }
const char *supply_name(uint8_t s) { return s == 0 ? "230 V" : s == 1 ? "24 V" : s == 2 ? "12 V" : "?"; }
const char *rm_mode_name(uint8_t m) {
  switch (m & 7) {
    case 0: return "Aus";
    case 1: return "Auto";
    case 3: return "Gas";
    case 5: return "12 V";
    case 7: return "230 V";
    default: return nullptr;
  }
}
const char *rm_src_name(uint8_t s) { return s == 1 ? "Gas" : s == 2 ? "12 V" : s == 3 ? "230 V" : nullptr; }
std::string rc_err(uint8_t e) {
  char b[48];
  const char *t = e == 4 ? tr("kein CI-Master") : e == 10 ? tr("Tür länger als 2 min offen") : "";
  const char *pre = (e == 3 || e >= 32) ? "E" : "W";
  snprintf(b, sizeof(b), "%s%02u%s%s", pre, e, *t ? " " : "", t);
  return b;
}
std::string rm_err(uint8_t e) {
  if (e == 6) return tr("12-V-Leitung getrennt");
  if (e == 50) return tr("Kein Gas");
  return std::string(tr("Störung")) + " " + std::to_string(e);
}
std::string inv_flags(const uint8_t *d) {
  static const char *const P[4] = {"Unterspannung", "Überspannung", "Überlast", "Fehler"};
  static const char *const S[5] = {"LIN-Fehler", "Einstellfehler", "Übertemperatur", "Batterie niedrig", "Batterie hoch"};
  std::string r;
  auto add = [&](const char *t) {
    if (!r.empty()) r += ", ";
    r += tr(t);
  };
  for (int i = 0; i < 4; i++)
    if (d[3] & (1 << i)) add(P[i]);
  for (int i = 0; i < 5; i++)
    if (d[4] & (1 << (i + 2))) add(S[i]);
  return r;
}

std::vector<SatPoint> dc_points() {
  std::vector<SatPoint> r;
  r.reserve(32);   // add() gibt eine Referenz zurueck – kein Umkopieren
  Lock l;
  if (!s_running) return r;
  const bool ctl = fridge() && s_ctl && s_master;
  auto add = [&](const Frame &fr, SatPointKind k, uint8_t idx, const std::string &name, uint8_t cls, const char *unit, float v,
                 bool on) -> SatPoint & {
    const bool ok = fr.fresh();
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && (k == SP_INPUT || k == SP_SWITCH || !isnan(v));
    p.value = v;
    p.on = on;
    p.age_s = fr.ms ? (int32_t)((millis() - fr.ms) / 1000) : -1;
    if (!ok) p.status = fr.has ? tr(TXT_SAT_OFFLINE) : tr("Keine Antwort am Bus");
    r.push_back(p);
    return r.back();
  };
  const uint8_t *d = s_fr.d;
  const bool ok = s_fr.fresh();
  if (s_dev == CI_DOMETIC_RC) {
    const bool on = ok && (d[7] & 0x80);
    const uint8_t err = d[6] & 0x7F;
    SatPoint &p = add(s_fr, ctl ? SP_SWITCH : SP_INPUT, 1, tr("Kühlschrank"), SC_ONOFF, "", on ? 1 : 0, on);
    if (ctl) p.confirm_off = true;
    if (ok) {
      p.status = std::string(tr("Versorgung:")) + " " + supply_name(d[0] & 3) + " · " + tr(rc_mode_name((d[0] >> 3) & 3));
      if (!s_master) p.status += std::string(" · ") + tr("nur mithören");
      if (!s_note.empty()) p.status += " · " + s_note;
    }
    SatPoint &e = add(s_fr, SP_INPUT, 2, tr("Kühlschrank Störung"), SC_BINARY, "", ok && err ? 1 : 0, ok && err);
    if (ok && err) e.status = rc_err(err);
    const bool comp = ok && (d[0] & 0x40);
    add(s_fr, SP_INPUT, 3, tr("Kompressor läuft"), SC_ONOFF, "", comp ? 1 : 0, comp);
    const bool door = ok && (d[2] & 0x20);
    add(s_fr, SP_INPUT, 4, tr("Kühlschranktür offen"), SC_BINARY, "", door ? 1 : 0, door);
    SatPoint &lv = add(s_fr, SP_ANALOG, 1, tr("Kühlstufe"), SC_NONE, "", ok && d[1] >= 1 && d[1] <= 5 ? (float)d[1] : NAN, false);
    if (ctl) lv.ctl = SPC_NUMBER;
    SatPoint &md = add(s_fr, SP_ANALOG, 2, tr("Betriebsart"), SC_NONE, "", NAN, false);
    md.ctl = ctl ? SPC_SELECT : SPC_TEXT;
    if (ok) {
      md.ok = true;
      md.status = tr(rc_mode_name((d[0] >> 3) & 3));
    }
  } else if (s_dev == CI_DOMETIC_RM) {
    const uint8_t m = d[0] & 7;
    const bool on = ok && m != 0;
    const char *mn = rm_mode_name(m), *src = rm_src_name((d[0] >> 3) & 3);
    SatPoint &p = add(s_fr, ctl ? SP_SWITCH : SP_INPUT, 1, tr("Kühlschrank"), SC_ONOFF, "", on ? 1 : 0, on);
    if (ctl) p.confirm_off = true;
    if (ok) {
      char hx[8];
      snprintf(hx, sizeof(hx), "0x%02X", d[0]);
      p.status = std::string(tr("Energie:")) + " " + (mn ? tr(mn) : hx);
      if (src && m == 1) p.status += std::string(" (") + tr(src) + ")";
      if (!s_master) p.status += std::string(" · ") + tr("nur mithören");
      if (!s_note.empty()) p.status += " · " + s_note;
    }
    SatPoint &e = add(s_fr, SP_INPUT, 2, tr("Kühlschrank Störung"), SC_BINARY, "", ok && d[3] ? 1 : 0, ok && d[3]);
    if (ok && d[3]) e.status = rm_err(d[3]);
    const bool door = ok && (d[4] & 0x10);
    add(s_fr, SP_INPUT, 4, tr("Kühlschranktür offen"), SC_BINARY, "", door ? 1 : 0, door);
    const bool dh = ok && (d[2] & 0x01);
    add(s_fr, SP_INPUT, 5, tr("Türrahmenheizung"), SC_ONOFF, "", dh ? 1 : 0, dh);
    const int lvl = rm_level(d[1]);
    SatPoint &lv = add(s_fr, SP_ANALOG, 1, tr("Kühlstufe"), SC_NONE, "", ok && lvl > 0 ? (float)lvl : NAN, false);
    if (ctl) lv.ctl = SPC_NUMBER;
    if (ok) {
      char raw[16];
      snprintf(raw, sizeof(raw), "0x%02X", d[1]);
      lv.status = std::string(tr("Rohwert")) + " " + raw;
    }
    SatPoint &md = add(s_fr, SP_ANALOG, 2, tr("Energie"), SC_NONE, "", NAN, false);
    md.ctl = ctl ? SPC_SELECT : SPC_TEXT;
    if (ok) {
      md.ok = true;
      md.status = mn ? tr(mn) : "?";
    }
  }
  if (s_ext & CI_X_INV) {
    const Frame &s_iv = s_f[S_INV];
    const uint8_t *v = s_iv.d;
    const bool iok = s_iv.fresh();
    const bool on = iok && (v[4] & 0x01);
    SatPoint &p = add(s_iv, SP_INPUT, 11, tr("Wechselrichter"), SC_ONOFF, "", on ? 1 : 0, on);
    if (iok && !s_master) p.status = tr("nur mithören");
    const bool grid = iok && (v[4] & 0x02);
    add(s_iv, SP_INPUT, 12, tr("Wechselrichter Netz OK"), SC_ONOFF, "", grid ? 1 : 0, grid);
    const std::string fl = iok ? inv_flags(v) : "";
    SatPoint &e = add(s_iv, SP_INPUT, 13, tr("Wechselrichter Störung"), SC_BINARY, "", fl.empty() ? 0 : 1, !fl.empty());
    if (!fl.empty()) e.status = fl;
    const bool byp = iok && (v[5] & 0x40);
    add(s_iv, SP_INPUT, 14, tr("Wechselrichter Bypass"), SC_ONOFF, "", byp ? 1 : 0, byp);
    add(s_iv, SP_ANALOG, 11, tr("Wechselrichter Last"), SC_NONE, "%", iok ? (float)v[2] : NAN, false);
    add(s_iv, SP_ANALOG, 12, tr("Wechselrichter Strom"), SC_CURRENT, "A", iok ? (float)v[1] : NAN, false);
    SatPoint &u = add(s_iv, SP_ANALOG, 13, tr("Wechselrichter Eingangsspannung"), SC_VOLTAGE, "V", iok ? v[0] / 10.0f : NAN, false);
    u.status = tr("Skalierung unsicher");
  }
  if (s_ext & CI_X_SOLAR) {
    const Frame &f = s_f[S_SOLAR];
    const uint8_t *v = f.d;
    const bool ok = f.fresh();
    const float volt = ok ? (v[0] | (v[1] << 8)) * 0.01f : NAN, amp = ok ? (v[2] | (v[3] << 8)) * 0.1f : NAN;
    const bool on = ok && (v[4] & 0x04);
    static const char *const PH[4] = {"Bulk (MPPT)", "Absorption", "Float", "Desulfatierung"};
    SatPoint &p = add(f, SP_INPUT, 21, tr("Solarregler"), SC_ONOFF, "", on ? 1 : 0, on);
    if (ok) p.status = tr(PH[v[4] & 3]);
    const bool red = ok && (v[4] & 0x08), fuse = ok && (v[4] & 0x10);
    add(f, SP_INPUT, 22, tr("Solarregler reduziert"), SC_ONOFF, "", red ? 1 : 0, red);
    add(f, SP_INPUT, 23, tr("Solarregler Sicherung/Fehler"), SC_BINARY, "", fuse ? 1 : 0, fuse);
    add(f, SP_ANALOG, 21, tr("Solar Spannung"), SC_VOLTAGE, "V", volt, false);
    add(f, SP_ANALOG, 22, tr("Solar Strom"), SC_CURRENT, "A", amp, false);
    add(f, SP_ANALOG, 23, tr("Solar Leistung"), SC_POWER, "W", ok ? volt * amp : NAN, false);
  }
  if (s_ext & CI_X_CHG) {
    // 0x16 oder 0x19 – je nach Modell; es zaehlt der zuletzt gemeldete
    const Frame &f = s_f[S_CHG2].fresh() && (!s_f[S_CHG1].fresh() || s_f[S_CHG2].ms > s_f[S_CHG1].ms) ? s_f[S_CHG2] : s_f[S_CHG1];
    const uint8_t *v = f.d;
    const bool ok = f.fresh();
    const bool chg = ok && (v[1] & 0x08), sil = ok && (v[1] & 0x01), red = ok && (v[1] & 0x02), err = ok && (v[1] & 0x04);
    add(f, SP_INPUT, 31, tr("Ladegerät lädt"), SC_ONOFF, "", chg ? 1 : 0, chg);
    add(f, SP_INPUT, 32, tr("Ladegerät Silent"), SC_ONOFF, "", sil ? 1 : 0, sil);
    add(f, SP_INPUT, 33, tr("Ladegerät reduziert"), SC_ONOFF, "", red ? 1 : 0, red);
    add(f, SP_INPUT, 34, tr("Ladegerät Störung"), SC_BINARY, "", err ? 1 : 0, err);
    add(f, SP_ANALOG, 31, tr("Ladestrom"), SC_CURRENT, "A", ok ? v[0] * 0.2f : NAN, false);
  }
  if (s_ext & CI_X_AC_DOM) {
    const Frame &f = s_f[S_AC];
    const uint8_t *v = f.d;
    const bool ok = f.fresh();
    static const char *const MD[5] = {"Auto", "Kühlen", "Entfeuchten", "Heizen", "Lüften"};
    static const char *const FN[5] = {"niedrig", "mittel", "hoch", "Turbo", "Auto"};
    const bool on = ok && (v[0] & 0x80);
    SatPoint &p = add(f, SP_INPUT, 41, tr("Klimaanlage"), SC_ONOFF, "", on ? 1 : 0, on);
    if (ok) {
      const uint8_t m = v[0] & 7, fn = (v[1] >> 1) & 7;
      char raw[24];
      snprintf(raw, sizeof(raw), "0x%02X 0x%02X", v[0], v[1]);
      p.status = std::string(m < 5 ? tr(MD[m]) : "?") + " · " + tr("Lüfter") + " " + (fn < 5 ? tr(FN[fn]) : "?") +
                 ((v[0] & 0x08) ? std::string(" · ") + tr("Schlafmodus") : "") + " · " + tr("Rohwert") + " " + raw;
    }
  }
  return r;
}

// Truma Aventa/Saphir am CI-BUS (Rahmen 0x17) – eigene Gruppe "Truma CI"
bool tc_can() { return s_running && (s_ext & CI_X_AC_TRUMA) && s_ctl && s_master; }
std::vector<SatPoint> tc_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_running || !(s_ext & CI_X_AC_TRUMA)) return r;
  const Frame &f = s_f[S_AC];
  const uint8_t *v = f.d;
  const bool ok = f.fresh();
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, float val, bool on,
                 const std::string &st) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = tr(name);
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && (k == SP_INPUT || !isnan(val));
    p.value = val;
    p.on = on;
    p.age_s = f.ms ? (int32_t)((millis() - f.ms) / 1000) : -1;
    p.status = ok ? st : f.has ? tr(TXT_SAT_OFFLINE) : tr("Keine Antwort am Bus");
    r.push_back(p);
  };
  const uint8_t m = v[5] & 0x0F;
  const char *mn = m == 0 ? "Aus" : m == 4 ? "Lüften" : m == 5 ? "Kühlen" : m == 6 ? "Heizen" : m == 7 ? "Auto" : "?";
  const char *fn = v[4] == 0x71 ? "niedrig" : v[4] == 0x72 ? "mittel" : v[4] == 0x73 ? "hoch" : v[4] == 0x74 ? "Nacht" : "–";
  const uint16_t ist = v[0] | (v[1] << 8), soll = v[2] | (v[3] << 8);
  const bool on = ok && m != 0;
  add(tc_can() ? SP_SWITCH : SP_INPUT, 1, "Klimaanlage", SC_ONOFF, "", on ? 1 : 0, on,
      std::string(tr(mn)) + " · " + tr("Lüfter") + " " + tr(fn) + (s_master ? "" : std::string(" · ") + tr("nur mithören")) +
          (s_ac_note.empty() ? "" : std::string(" · ") + s_ac_note));
  if (tc_can()) r.back().confirm_off = true;
  const bool err = ok && (v[5] & 0x20);
  add(SP_INPUT, 2, "Klimaanlage Störung", SC_BINARY, "", err ? 1 : 0, err, "");
  add(SP_TEMP, 1, "Klimaanlage Raumtemperatur", SC_TEMP, "°C", ok && (ist & 0x0FFF) ? truma_temp(ist) : NAN, false, "");
  add(SP_ANALOG, 1, "Klimaanlage Soll", SC_TEMP, "°C", ok && (soll & 0x0FFF) ? truma_temp(soll) : NAN, false, "");
  if (v[6] <= 100) add(SP_ANALOG, 2, "Klimaanlage Licht", SC_NONE, "%", ok ? (float)v[6] : NAN, false, "");
  return r;
}
uint32_t dc_version() { return s_ver; }

// Befehl vormerken (der Task sendet ihn). Ausgangspunkt ist der zuletzt gemeldete bzw. noch offene Zustand.
bool queue(int on, int level, int mode, std::string *err) {
  Lock l;
  const char *e = nullptr;
  if (!s_running || !fridge()) e = "Dieser Kühlschrank lässt sich nicht schalten";
  else if (!s_ctl) e = "Schalten ist für den Kühlschrank nicht erlaubt (Gas/Heizung → CI-BUS)";
  else if (!s_master) e = "Ein anderes Bedienteil ist Master – Schalten geht nur ohne";
  else if (!s_fr.fresh()) e = "Zustand des Kühlschranks noch nicht gelesen";
  if (e) {
    if (err) *err = tr(e);
    return false;
  }
  const uint8_t *d = s_fr.d;
  if (!s_cmd.pend) {
    if (s_dev == CI_DOMETIC_RC) {
      s_cmd.on = d[7] & 0x80;
      s_cmd.level = d[1] >= 1 && d[1] <= 5 ? d[1] : 3;
      s_cmd.mode = (d[0] >> 3) & 3;
      if (s_cmd.mode == 1) s_cmd.mode = 0;
    } else {
      const uint8_t m = d[0] & 7;
      s_cmd.on = m != 0;
      s_cmd.mode = rm_mode_name(m) && m ? m : 1;   // aus bzw. unbekannt: beim Einschalten Auto
      const int lv = rm_level(d[1]);
      s_cmd.level = lv > 0 ? lv : 3;
    }
  }
  if (on >= 0) s_cmd.on = on;
  if (level >= 1) s_cmd.level = (uint8_t)level;
  if (mode >= 0) {
    s_cmd.mode = (uint8_t)mode;
    if (s_dev == CI_DOMETIC_RM) s_cmd.on = true;   // Energie waehlen schaltet ein
  }
  s_cmd.pend = true;
  s_note.clear();
  s_ver++;
  return true;
}
bool dc_sw(uint8_t idx, bool on, std::string *err) {
  if (idx != 1) return false;
  return queue(on ? 1 : 0, -1, -1, err);
}
const char *const RC_MODES[3] = {"Normal", "Silent", "Turbo"};
const uint8_t RC_VAL[3] = {0, 2, 3};
const char *const RM_MODES[4] = {"Auto", "Gas", "12 V", "230 V"};
const uint8_t RM_VAL[4] = {1, 3, 5, 7};
bool dc_ctl(SatPointKind k, uint8_t idx, PointCtl &out) {
  if (k != SP_ANALOG || (idx != 1 && idx != 2)) return false;
  Lock l;
  if (!s_running || !fridge() || !s_ctl || !s_master) return false;
  const uint8_t *d = s_fr.d;
  out.settable = s_fr.fresh();
  if (idx == 1) {
    out.ctl = SPC_NUMBER;
    int lv = s_dev == CI_DOMETIC_RC ? d[1] : rm_level(d[1]);
    out.value = s_fr.fresh() ? (float)(s_cmd.pend ? s_cmd.level : lv) : NAN;
    out.vmin = 1;
    out.vmax = 5;
    out.step = 1;
  } else if (s_dev == CI_DOMETIC_RC) {
    out.ctl = SPC_SELECT;
    for (const char *m : RC_MODES) out.opts.push_back(tr(m));
    out.text = tr(rc_mode_name(s_cmd.pend ? s_cmd.mode : (d[0] >> 3) & 3));
  } else {
    out.ctl = SPC_SELECT;
    for (const char *m : RM_MODES) out.opts.push_back(tr(m));
    const char *mn = rm_mode_name(s_cmd.pend ? s_cmd.mode : d[0] & 7);
    out.text = mn ? tr(mn) : "";
  }
  return true;
}
bool dc_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  if (k != SP_ANALOG || what != 'v') return false;
  if (idx == 1) {
    char *end = nullptr;
    float v = strtof(value.c_str(), &end);
    if (end == value.c_str() || isnan(v) || v < 0.5f || v > 5.5f) {
      if (err) *err = tr("Kühlstufe 1 bis 5");
      return false;
    }
    return queue(-1, (int)lroundf(v), -1, err);
  }
  if (idx == 2) {
    if (s_dev == CI_DOMETIC_RC) {
      for (int i = 0; i < 3; i++)
        if (value == RC_MODES[i] || value == tr(RC_MODES[i])) return queue(-1, -1, RC_VAL[i], err);
    } else {
      for (int i = 0; i < 4; i++)
        if (value == RM_MODES[i] || value == tr(RM_MODES[i])) return queue(-1, -1, RM_VAL[i], err);
    }
    if (err) *err = tr("Wert außerhalb des Bereichs");
    return false;
  }
  return false;
}
const PtExt DC_EXT = {DOMETIC_CI_SAT_ID, "Dometic (CI-BUS)", dc_points, dc_version, dc_sw, nullptr, dc_ctl, dc_cmd};
bool tc_sw(uint8_t idx, bool on, std::string *err) {
  if (idx != 1) return false;
  uint8_t last;
  {
    Lock l;
    last = s_ac_last;
  }
  return ac_queue(on ? last : 0, NAN, -1, -1, err);
}
bool tc_ctl(SatPointKind k, uint8_t idx, PointCtl &out) {
  if (k != SP_ANALOG || idx != 2) return false;
  Lock l;
  const Frame &f = s_f[S_AC];
  if (!tc_can() || f.d[6] > 100) return false;
  out.ctl = SPC_NUMBER;
  out.settable = f.fresh();
  out.value = f.fresh() ? (float)(s_ac.pend && s_ac.light <= 100 ? s_ac.light : f.d[6]) : NAN;
  out.vmin = 0;
  out.vmax = 100;
  out.step = 10;
  out.unit = "%";
  return true;
}
bool tc_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  if (k != SP_ANALOG || idx != 2 || what != 'v') return false;
  char *end = nullptr;
  float v = strtof(value.c_str(), &end);
  if (end == value.c_str() || isnan(v) || v < 0 || v > 100) {
    if (err) *err = tr("Wert außerhalb des Bereichs");
    return false;
  }
  return ac_queue(-1, NAN, -1, (int)lroundf(v), err);
}
const PtExt TC_EXT = {"Truma CI", "Truma Aventa/Saphir (CI-BUS)", tc_points, dc_version, tc_sw, nullptr, tc_ctl, tc_cmd};

// ---- Klima-Kachel (heat_ext.h) wie die Aventa am CP Plus
const char *const TC_MODES[4] = {"Lüften", "Kühlen", "Heizen", "Auto"};
const uint8_t TC_MODE_CODE[4] = {4, 5, 6, 7};
const char *const TC_FANS[4] = {"Niedrig", "Mittel", "Hoch", "Nacht"};
bool tc_get(TrumaHeatInfo &o) {
  Lock l;
  if (!s_running || !(s_ext & CI_X_AC_TRUMA)) return false;
  const Frame &f = s_f[S_AC];
  const uint8_t *v = f.d;
  o = TrumaHeatInfo();
  o.key = CIBUS_AC_KEY;
  o.source = "Truma Klima (CI-BUS)";
  o.aircon = true;
  o.has_water = false;
  o.energy_style = HES_NONE;
  o.energy_writable = false;
  o.mode_count = 4;
  for (int i = 0; i < 4; i++) o.mode_names[i] = TC_MODES[i];
  o.fan_count = 4;
  for (int i = 0; i < 4; i++) o.fan_names[i] = TC_FANS[i];
  o.has = f.has;
  o.connected = f.fresh();
  const uint8_t m = s_ac.pend ? s_ac.mode : (uint8_t)(v[5] & 0x0F), fan = s_ac.pend ? s_ac.fan : v[4];
  o.heat_on = f.has && m != 0;
  for (int i = 0; i < 4; i++)
    if (m == TC_MODE_CODE[i]) o.heat_mode = i;
  if (fan >= 0x71 && fan <= 0x74) o.fan = fan - 0x71;
  const uint16_t ist = v[0] | (v[1] << 8), soll = v[2] | (v[3] << 8);
  o.room_target = s_ac.pend ? s_ac.target : (soll & 0x0FFF) ? truma_temp(soll) : NAN;
  o.room_actual = f.has && (ist & 0x0FFF) ? truma_temp(ist) : NAN;
  o.running = o.heat_on;
  o.busy = s_ac.pend;
  o.error = f.has && (v[5] & 0x20) ? 1 : 0;
  o.age_s = f.ms ? (int32_t)((millis() - f.ms) / 1000) : -1;
  o.status = !f.has ? tr("Keine Antwort am Bus")
             : !s_ac_note.empty() ? s_ac_note
             : !s_master ? tr("Ein anderes Bedienteil ist Master – Schalten geht nur ohne")
             : !s_ctl ? tr("Schalten ist nicht erlaubt (Gas/Heizung → CI-BUS)")
                      : std::string("OK");
  return true;
}
void tc_set_heat(bool on, float t, uint8_t mode) {
  ac_queue(on ? TC_MODE_CODE[mode < 4 ? mode : 1] : 0, on ? t : NAN, -1, -1, nullptr);
}
void tc_set_fan(uint8_t idx) {
  if (idx > 3) return;
  int mode = -1;
  {
    Lock l;
    const uint8_t m = s_ac.pend ? s_ac.mode : (uint8_t)(s_f[S_AC].d[5] & 0x0F);
    if (m == 0) mode = 4;   // wie die Truma-Bedienung: Luefterstufe bei ausgeschalteter Anlage = Lueften
  }
  ac_queue(mode, NAN, 0x71 + idx, -1, nullptr);
}
const HeatExt TC_HEAT = {CIBUS_AC_KEY, "Truma", "CI-BUS", tc_get, dc_version, tc_set_heat, nullptr, nullptr, nullptr, tc_set_fan};

}   // namespace

void dometic_ci_register() {
  pt_ext_add(&DC_EXT);
  pt_ext_add(&TC_EXT);
  heat_ext_add(&TC_HEAT);   // Klima-Kachel erscheint nur, wenn die Truma-Klimaanlage eingeschaltet ist
}

bool dometic_ci_start(const CiCfg &c) {
  dometic_ci_stop();
  s_uart = (uart_port_t)c.uart;
  if (c.en >= 0) {
    gpio_reset_pin((gpio_num_t)c.en);
    gpio_set_direction((gpio_num_t)c.en, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)c.en, 1);
  }
  uart_config_t cfg = {};
  cfg.baud_rate = 19200;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install(s_uart, 256, 0, 0, nullptr, 0) != ESP_OK) return false;
  if (uart_param_config(s_uart, &cfg) != ESP_OK || uart_set_pin(s_uart, c.tx, c.rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    uart_driver_delete(s_uart);
    return false;
  }
  if (c.rx >= 0) gpio_pullup_en((gpio_num_t)c.rx);
  uart_set_rx_full_threshold(s_uart, 1);
  uart_set_rx_timeout(s_uart, 1);
  s_rx = c.rx;
  s_tx = c.tx;
  s_en = c.en;
  {
    Lock l;
    for (Frame &f : s_f) f = Frame();
    s_other_ms = 0;
    s_master = false;
    s_fails = 0;
    s_cmd = Cmd();
    s_note.clear();
    s_ac = AcCmd();
    s_ac_note.clear();
    s_dev = c.dev;
    s_ctl = c.ctl && (fridge() || (c.ext & CI_X_AC_TRUMA));
    s_ext = c.ext;
    s_running = true;
    s_ver++;
  }
  s_stop = false;
  xTaskCreate(task, "dometic_ci", 3072, nullptr, 5, &s_task);
  log_i("Dometic CI-BUS: %s, weitere 0x%02X auf UART%d (RX %d, TX %d)%s",
        c.dev == CI_DOMETIC_RC ? "RC10" : c.dev == CI_DOMETIC_RM ? "RM/RML" : "kein Kühlschrank", c.ext,
        c.uart, c.rx, c.tx, s_ctl ? ", Schalten erlaubt" : "");
  return true;
}

void dometic_ci_stop() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 100 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  uart_driver_delete(s_uart);
  for (int p : {s_rx, s_tx, s_en})
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
  s_rx = s_tx = s_en = -1;
  Lock l;
  s_running = false;
  s_ver++;
}

std::string dometic_ci_info() {
  Lock l;
  if (!s_running) return "";
  std::string r;
  char b[96];
  auto line = [&](const char *what, uint8_t id, const Frame &f) {
    if (!f.has) return;
    const uint8_t *d = f.d;
    snprintf(b, sizeof(b), "%s 0x%02X: %02X %02X %02X %02X %02X %02X %02X %02X (%lu s)", what, id, d[0], d[1], d[2], d[3], d[4],
             d[5], d[6], d[7], (unsigned long)((millis() - f.ms) / 1000));
    if (!r.empty()) r += " · ";
    r += b;
  };
  static const char *const NM[S_N] = {"Kühlschrank", "Wechselrichter", "Solar", "Lader", "Lader", "Klima"};
  for (int k = 0; k < S_N; k++)
    if (slot_on(k)) line(tr(NM[k]), SLOT_ID[k], s_f[k]);
  if (r.empty()) return s_master ? tr("Panel ist Master – noch keine Antwort") : tr("Höre mit …");
  return r + " · " + (s_master ? "Master" : tr("nur mithören"));
}

#endif
