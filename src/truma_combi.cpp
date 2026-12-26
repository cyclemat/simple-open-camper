// Truma Combi direkt am LIN-Bus (CP-Plus-Ersatz, das Panel ist Master) – siehe truma_combi.h. BETA.
#include "truma_combi.h"
#include "i18n/i18n.h"

#if !WITH_TRUMA_COMBI
bool combi_start(int, int, int, int, uint8_t) { return false; }
void combi_stop() {}
uint32_t combi_version() { return 0; }
bool combi_get(TrumaHeatInfo &) { return false; }
void combi_set_heat(bool, float, uint8_t) {}
void combi_set_water(TrumaWater) {}
void combi_set_vent(uint8_t) {}
void combi_set_energy(TrumaEnergy, uint16_t) {}
void combi_reset_error() {}
bool combi_extra(CombiExtra &) { return false; }
#else

#include <Arduino.h>
#include <atomic>
#include <math.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Rahmen (LIN-ID)
static const uint8_t F_STATUS = 0x16, F_SIM_TEMP = 0x02, F_ROOM_SP = 0x03, F_WATER_SP = 0x04, F_ENERGY = 0x05,
                     F_POWER = 0x06, F_FAN = 0x07, F_CONTROL = 0x1D, F_DIAG_REQ = 0x3C, F_DIAG_RESP = 0x3D;
static const uint32_t OFF_DELAY_MS = 20000;      // nach "alles aus" noch so lange eingeschaltet lassen
static const uint32_t RESET_QUIET_MS = 10000;    // Fehler-Reset: so lange auf dem Bus schweigen
static const uint32_t RESET_MAX_MS = 120000;
static const uint32_t BOOST_MAX_MS = 40UL * 60 * 1000;
static const uint32_t LISTEN_MS = 1500;          // vor dem ersten Senden lauschen (fremder Master?)
static const uint32_t CYCLE_PAUSE_MS = 100;
// Combi ab 2018 (Gas 0x0340, Diesel 0x0320): ganz andere Rahmen als die aeltere Combi – Befehl 0x20, Rueckmeldung
// 0x21/0x22 (Aufbau nach den Protokolldaten, am Pruefstand mit einer Combi-Gas-Platine von 2018 gegengeprueft).
// Welche Combi dran ist, erkennt das Panel per Produkt-ID (B2, Lieferant 0x4617 + Geraete-ID).
static const uint8_t F18_CMD = 0x20, F18_INFO1 = 0x21, F18_INFO2 = 0x22;
static const uint16_t SUPPLIER = 0x4617;
static const uint16_t FID_GAS_2018 = 0x0340, FID_DIESEL_2018 = 0x0320, FID_DIESEL_OLD = 0x0310, FID_GAS_OLD = 0x0301;
static const uint32_t DETECT_RETRY_MS = 30000;
enum Gen : uint8_t { GEN_UNKNOWN = 0, GEN_OLD = 1, GEN_2018 = 2 };
static uint8_t s_gen = GEN_UNKNOWN;    // erkannte Combi (unbekannt: wie bisher die aeltere Combi ansprechen)
static uint16_t s_fid = 0;             // erkannte Geraete-ID (0 = keine Antwort)
static uint32_t s_detect_ms = 0;

static uart_port_t s_uart = UART_NUM_1;
static int8_t s_pin_rx = -1, s_pin_tx = -1, s_pin_en = -1;
static TaskHandle_t s_task = nullptr;
static volatile bool s_stop = false;
static bool s_running = false;
static uint8_t s_var = COMBI_GAS;
static bool s_el = false;   // Combi E: Elektro-Heizstab vorhanden (sonst nur Gas bzw. Diesel)
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static std::atomic<uint32_t> s_ver{1};

// Wunsch der Oberflaeche (unter s_mux)
struct Want {
  bool heat = false;
  float target = 20;
  uint8_t fan = 1;              // 1 Eco, 2 Hoch
  bool vent = false;            // Lueften: nur Umluft, Raumheizung aus (gilt, solange heat an ist)
  uint8_t vent_level = 5;       // Stufe 1..10
  TrumaWater water = TW_OFF;
  TrumaEnergy energy = TE_GAS;
  uint16_t power = 0;           // W bei Mix/Elektro
  bool reset = false;
};
static Want s_want;

// Stand vom Bus (unter s_mux)
struct State {
  bool has = false;
  uint32_t rx_ms = 0;
  bool antifreeze = false, supply230 = false, window = false, room_demand = false, water_demand = false, error = false;
  float room = NAN, water = NAN, volt = NAN;
  uint8_t req_state = 0, cur_state = 0;
  uint8_t err_class = 0, err_code = 0, err_short = 0;
  uint8_t err_sev = 0;      // Combi ab 2018: 1 Warnung, 2 Stoerung (0 = keine)
  uint16_t err_num = 0;     // Combi ab 2018: Fehlernummer wie im Fehlerspeicher (z. B. 504)
  bool resetting = false;
  int boost_min = 0;
};
static State s_st;
static const char *s_note = "";   // Problem auf dem Bus (Schluessel fuer tr(), "" = keins)

// ---------------------------------------------------------------- LIN als Master
static uint8_t pid_of(uint8_t id) {
  id &= 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return id | (p0 << 6) | (p1 << 7);
}

// Pruefsumme: erweitert (mit PID) fuer normale Rahmen, klassisch (ohne) fuer die Diagnose 0x3C/0x3D
static uint8_t lin_sum(uint8_t id, const uint8_t *d, size_t n) {
  unsigned s = id >= 0x3C ? 0 : pid_of(id);
  for (size_t i = 0; i < n; i++) {
    s += d[i];
    if (s >= 256) s -= 255;
  }
  return (uint8_t)~s;
}

// Break: ein 0x00 mit halber Baudrate = 18 Bitzeiten "dominant", danach 2 Bit Pause
static void send_break() {
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uart_set_baudrate(s_uart, 4800);
  const uint8_t z = 0;
  uart_write_bytes(s_uart, (const char *)&z, 1);
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uart_set_baudrate(s_uart, 9600);
  // Break-Delimiter: kurz warten, bis der Bus beruhigt ist, bevor der Sync (0x55) kommt. Dann das Echo des
  // Break-Bytes verwerfen. Ohne das reitet auf langsamen Bussen (z. B. P4) das 0x55 noch auf der abklingenden
  // Break-Flanke -> das erste Byte kommt verfaelscht zurueck und der Master meldet faelschlich "Stoerung".
  delayMicroseconds(200);
  uart_flush_input(s_uart);
}

// Bytefolge in einem Puffer suchen (Echo des Transceivers bzw. Kopf vor der Antwort)
static int find(const uint8_t *b, int n, const uint8_t *pat, int m) {
  for (int i = 0; i + m <= n; i++)
    if (!memcmp(b + i, pat, m)) return i;
  return -1;
}

static int s_echo_bad = 0;   // aufeinanderfolgende falsche Echos (fremder Sender?)

// Master sendet einen Rahmen mit Daten. true = Echo stimmt (niemand hat dazwischengefunkt)
static bool lin_write(uint8_t id, const uint8_t d[8]) {
  uint8_t f[11];
  f[0] = 0x55;
  f[1] = pid_of(id);
  memcpy(f + 2, d, 8);
  f[10] = lin_sum(id, d, 8);
  uart_flush_input(s_uart);
  send_break();
  uart_write_bytes(s_uart, (const char *)f, sizeof(f));
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(30));
  // Echo einsammeln (der Transceiver spiegelt beim Senden) und den eigenen Rahmen darin suchen. Grosszuegiges
  // Fenster, damit auf langsamen Bussen keine Bytes verpasst werden (vorher feste 5 ms -> zu knapp auf dem P4).
  uint8_t e[32];
  int n = 0;
  int64_t until = esp_timer_get_time() + 25000;
  while (n < (int)sizeof(e) && esp_timer_get_time() < until) {
    int r = uart_read_bytes(s_uart, e + n, sizeof(e) - n, pdMS_TO_TICKS(5));
    if (r > 0) n += r;
    if (find(e, n, f, sizeof(f)) >= 0) break;
  }
  bool ok = n > 0 && find(e, n, f, sizeof(f)) >= 0;
  s_echo_bad = ok ? 0 : s_echo_bad + 1;
  return ok;
}

// Master sendet den Kopf, ein Slave antwortet mit 8 Byte + Pruefsumme
static bool lin_read(uint8_t id, uint8_t out[8]) {
  uint8_t h[2] = {0x55, pid_of(id)};
  uart_flush_input(s_uart);
  send_break();
  uart_write_bytes(s_uart, (const char *)h, 2);
  uart_wait_tx_done(s_uart, pdMS_TO_TICKS(20));
  uint8_t b[32];
  int n = 0;
  int64_t until = esp_timer_get_time() + 40000;   // 9 Byte brauchen ~10 ms, LIN erlaubt etwas mehr
  while (n < (int)sizeof(b) && esp_timer_get_time() < until) {
    int r = uart_read_bytes(s_uart, b + n, sizeof(b) - n, pdMS_TO_TICKS(5));
    if (r > 0) n += r;
    int i = find(b, n, h, 2);
    if (i >= 0 && n >= i + 2 + 9) break;
  }
  int i = find(b, n, h, 2);
  if (i < 0 || n < i + 2 + 9) return false;
  const uint8_t *d = b + i + 2;
  if (lin_sum(id, d, 8) != d[8]) return false;
  memcpy(out, d, 8);
  return true;
}

// ---------------------------------------------------------------- Rahmen fuellen
static void put_temp(uint8_t *d, float c) {   // (°C + 273) * 10, -273 = 0 ("keine Vorgabe")
  int v = (int)lroundf((c + 273.0f) * 10.0f);
  if (v < 0) v = 0;
  d[0] = v & 0xFF;
  d[1] = (v >> 8) & 0xFF;
}
static float get_temp(const uint8_t *d) {
  uint16_t v = d[0] | (d[1] << 8);
  if (v == 0 || v == 0xFFFF) return NAN;
  float c = v / 10.0f - 273.0f;
  return c >= -40 && c <= 120 ? c : NAN;
}

// ---------------------------------------------------------------- Ablauf (LIN-Task)
static bool s_on = false;              // Ein/Aus an die Combi
static uint32_t s_off_ms = 0;
static uint32_t s_reset_ms = 0, s_quiet_until = 0;
static bool s_quiet = false;
static uint32_t s_boost_ms = 0;
static bool s_boost_on = false, s_boost_done = false, s_boost_prev_demand = false;
static uint8_t s_diag_turn = 0;
static uint32_t s_last_ok = 0;

static void set_note(const char *n) {
  if (strcmp(s_note, n)) {
    s_note = n;
    s_ver++;
  }
}

// Sendet gerade ein anderer Master (CP Plus sendet mehrere Koepfe je Sekunde)? Nur echte LIN-Koepfe zaehlen:
// Sync 0x55 + Kennung mit gueltiger Paritaet, mindestens zweimal. Einzelne Bytes (Stoerungen, offener RX-Eingang,
// Weckimpulse der Combi ohne Master) halten das Panel nicht mehr vom Senden ab. Gesehenes steht im seriellen Log.
static bool bus_busy(uint32_t ms) {
  uart_flush_input(s_uart);
  uint8_t b[64];
  int n = uart_read_bytes(s_uart, b, sizeof(b), pdMS_TO_TICKS(ms));
  if (n <= 0) return false;
  int heads = 0;
  for (int i = 0; i + 1 < n; i++)
    if (b[i] == 0x55 && pid_of(b[i + 1]) == b[i + 1]) heads++;
  static uint32_t s_log_ms = 0;
  if (!s_log_ms || millis() - s_log_ms > 30000) {
    s_log_ms = millis();
    char hex[3 * 16 + 1] = "";
    for (int i = 0; i < n && i < 16; i++) snprintf(hex + 3 * i, 4, "%02X ", b[i]);
    log_w("Combi: beim Lauschen %d Byte empfangen, %d LIN-Koepfe – %s: %s", n, heads,
          heads >= 2 ? "fremder Master" : "nur Stoerungen, sende trotzdem", hex);
  }
  return heads >= 2;
}

// ---------------------------------------------------------------- Erkennung (Produkt-ID, nur lesend)
// Die Combi ab 2018 beantwortet keine Platzhalter-Anfrage, nur Lieferant + ihre eigene Geraete-ID (wie das CP Plus
// fragt). Nach einer Ruhepause bleibt die erste Anfrage oft unbeantwortet -> mehrere Runden.
static uint16_t product_id() {
  static const uint16_t fids[] = {FID_GAS_2018, FID_DIESEL_2018, FID_DIESEL_OLD, FID_GAS_OLD};
  for (int runde = 0; runde < 3 && !s_stop; runde++) {
    for (uint16_t fid : fids) {
      uint8_t q[8] = {0x7F, 0x06, 0xB2, 0x00, (uint8_t)(SUPPLIER & 0xFF), (uint8_t)(SUPPLIER >> 8), (uint8_t)(fid & 0xFF),
                      (uint8_t)(fid >> 8)};
      lin_write(F_DIAG_REQ, q);
      vTaskDelay(pdMS_TO_TICKS(10));
      uint8_t r[8];
      // Antwort: NAD, 06, F2, Lieferant (2), Geraete-ID (2), Variante
      if (lin_read(F_DIAG_RESP, r) && r[2] == 0xF2 && (r[3] | (r[4] << 8)) == SUPPLIER) return r[5] | (r[6] << 8);
      vTaskDelay(pdMS_TO_TICKS(30));
    }
  }
  return 0;
}

static void detect() {
  s_detect_ms = millis();
  uint16_t fid = product_id();
  uint8_t gen = fid == FID_GAS_2018 || fid == FID_DIESEL_2018 ? GEN_2018 : fid ? GEN_OLD : GEN_UNKNOWN;
  if (fid == FID_DIESEL_2018 || fid == FID_DIESEL_OLD) s_var = COMBI_DIESEL;
  else if (fid) s_var = COMBI_GAS;
  if (fid != s_fid || gen != s_gen) {
    s_fid = fid;
    s_gen = gen;
    s_ver++;
    if (fid) log_w("Combi erkannt: Geraete-ID 0x%04X (%s)", fid, gen == GEN_2018 ? "ab 2018" : "aeltere Combi");
    else log_w("Combi: keine Antwort auf die Produkt-ID – spreche sie wie die aeltere Combi an");
  }
}

// ---------------------------------------------------------------- Combi ab 2018
static uint8_t s_cnt18 = 0;          // Befehlszaehler (4 Bit), wird bei jeder Aenderung weitergezaehlt
static uint64_t s_cmd18 = 0;         // letzter Befehl ohne Zaehler (0 = noch keiner)

static float temp12(uint32_t raw) {  // 12 Bit, 0,1 K, -273 °C
  if (raw == 0 || raw >= 0xFFE) return NAN;
  float c = raw / 10.0f - 273.0f;
  return c >= -40 && c <= 120 ? c : NAN;
}
static uint64_t le64(const uint8_t *d) {
  uint64_t v = 0;
  for (int i = 7; i >= 0; i--) v = (v << 8) | d[i];
  return v;
}

static void cycle_2018(const Want &w, uint32_t now) {
  // 1. Befehl 0x20 – im Aus-Zustand Byte fuer Byte wie das CP Plus (AA AA AA FA 00 01 E0 0F)
  bool vent = w.heat && w.vent;
  uint32_t room = 0xAAA, water = 0xAAA;                       // 0xAAA = aus
  if (!w.reset && w.heat && !vent) room = (uint32_t)lroundf((w.target + 273.0f) * 10.0f);
  if (!w.reset) {
    if (w.water == TW_ECO) water = 0xC3A;                       // 40 °C
    else if (w.water == TW_HOT) water = 0xCD0;                  // 55 °C
    else if (w.water == TW_BOOST) water = 0xD02;                // Boost 60 °C (macht die Combi selbst)
  }
  uint32_t fuel = 0xFA, el = 0, prio = 1;                       // Brennstoff „auto max“, Vorrang Brennstoff
  if (s_el && w.energy == TE_MIX) { prio = 3; el = w.power >= 1800 ? 0x12 : 0x09; }        // beides, Vorrang Strom
  else if (s_el && w.energy == TE_ELECTRIC) { prio = 2; el = w.power >= 1800 ? 0x12 : 0x09; fuel = 0; }
  uint32_t fan = 0;                                             // 1..10 Umluft, 0x0B Eco, 0x0D Hoch
  if (!w.reset && vent) fan = w.vent_level < 1 ? 1 : w.vent_level > 10 ? 10 : w.vent_level;
  else if (!w.reset && w.heat) fan = w.fan == 2 ? 0x0D : 0x0B;
  uint64_t v = room | ((uint64_t)water << 12) | ((uint64_t)fuel << 24) | ((uint64_t)el << 32) |
               ((uint64_t)prio << 40) | ((uint64_t)fan << 44) | (0x7FULL << 53);   // Pumpe 0, kein Raum-Boost
  if (v != s_cmd18) {
    if (s_cmd18) s_cnt18 = (s_cnt18 + 1) & 0x0F;
    s_cmd18 = v;
  }
  v |= (uint64_t)s_cnt18 << 60;
  uint8_t f[8];
  for (int i = 0; i < 8; i++) f[i] = (v >> (8 * i)) & 0xFF;
  lin_write(F18_CMD, f);
  s_on = !w.reset && (w.heat || w.water != TW_OFF);

  // 2. Rueckmeldung 0x21 (Temperaturen) und 0x22 (Spannung, Zustaende)
  uint8_t a[8], b[8];
  bool ok1 = lin_read(F18_INFO1, a);
  bool ok2 = lin_read(F18_INFO2, b);
  if (ok1 || ok2) {
    s_last_ok = now;
    portENTER_CRITICAL(&s_mux);
    State n = s_st;
    n.has = true;
    n.rx_ms = now;
    if (ok1) {
      uint64_t x = le64(a);
      n.room = temp12(x & 0xFFF);
      n.water = temp12((x >> 12) & 0xFFF);
      // Byte 3/4: Brenner- bzw. Heizstab-Leistung in 100 W (fest je Geraet, z. B. 3C 00 = Combi 6, 3C 12 = Combi 6 E)
      static bool s_cap_logged = false;
      if (!s_cap_logged && a[3] >= 10 && a[3] <= 100 && a[4] <= 40) {
        s_cap_logged = true;
        log_w("Combi meldet Brenner %u W, Heizstab %u W%s", a[3] * 100u, a[4] * 100u,
              (a[4] != 0) != s_el ? (a[4] ? " – Heizstab vorhanden, aber nicht als Combi E eingestellt"
                                          : " – kein Heizstab gemeldet, aber als Combi E eingestellt")
                                  : "");
      }
    }
    if (ok2) {
      uint64_t x = le64(b);
      uint32_t vr = x & 0xFFF;
      n.volt = vr ? vr / 10.0f : NAN;
      if (!(n.volt > 5 && n.volt < 40)) n.volt = NAN;
      n.antifreeze = (x >> 12) & 1;
      n.supply230 = (x >> 13) & 1;
      n.window = (x >> 14) & 1;
      n.room_demand = (x >> 15) & 1;
      n.water_demand = (x >> 16) & 1;
      n.error = (x >> 24) & 1;
      if (!n.error) n.err_sev = 0, n.err_num = 0;
    }
    bool changed = !s_st.has || s_st.antifreeze != n.antifreeze || s_st.supply230 != n.supply230 ||
                   s_st.window != n.window || s_st.room_demand != n.room_demand || s_st.water_demand != n.water_demand ||
                   s_st.error != n.error || !(s_st.room == n.room || (isnan(s_st.room) && isnan(n.room))) ||
                   !(s_st.water == n.water || (isnan(s_st.water) && isnan(n.water)));
    s_st = n;
    portEXIT_CRITICAL(&s_mux);
    if (changed) s_ver++;
    set_note("");
  } else if (now - s_last_ok > 5000) {
    set_note("Keine Antwort von der Combi (LIN)");
  }

  // 3. Diagnose abwechselnd wie das CP Plus: Ein/Aus-Zustand (B8) und Fehlerinfo (B2 Kennung 0x23)
  bool err_turn = s_diag_turn++ & 1;
  uint8_t q[8];
  if (err_turn) {
    uint8_t e[8] = {0x7F, 0x06, 0xB2, 0x23, (uint8_t)(SUPPLIER & 0xFF), (uint8_t)(SUPPLIER >> 8), (uint8_t)(s_fid & 0xFF),
                    (uint8_t)(s_fid >> 8)};
    memcpy(q, e, 8);
  } else {
    uint8_t e[8] = {0x01, 0x06, 0xB8, (uint8_t)(s_fid & 0xFF), (uint8_t)(s_fid >> 8), (uint8_t)(s_on ? 1 : 0), 0x00, 0xFF};
    memcpy(q, e, 8);
  }
  lin_write(F_DIAG_REQ, q);
  vTaskDelay(pdMS_TO_TICKS(10));
  uint8_t r[8];
  if (lin_read(F_DIAG_RESP, r) && r[2] == (uint8_t)(q[2] + 0x40)) {
    portENTER_CRITICAL(&s_mux);
    bool ch;
    if (err_turn) {
      // Antwort: F2, Schwere (1 Warnung, 2 Stoerung), Gruppe, Abschnitt -> Nummer Gruppe*100 + Abschnitt (z. B. 504)
      uint8_t sev = r[3] <= 2 ? r[3] : 0;
      uint16_t num = sev ? r[4] * 100 + r[5] : 0;
      ch = s_st.err_sev != sev || s_st.err_num != num;
      s_st.err_sev = sev;
      s_st.err_num = num;
    } else {
      ch = s_st.req_state != r[3] || s_st.cur_state != r[4];
      s_st.req_state = r[3];
      s_st.cur_state = r[4];
    }
    portEXIT_CRITICAL(&s_mux);
    if (ch) s_ver++;
    if (!err_turn && w.reset && r[4] == 1) {   // Reset: Combi meldet „bereit“ -> 10 s Ruhe auf dem Bus
      s_quiet = true;
      s_quiet_until = millis() + RESET_QUIET_MS;
    }
  }
}

static void cycle() {
  uint32_t now = millis();
  Want w;
  portENTER_CRITICAL(&s_mux);
  w = s_want;
  bool water_demand = s_st.water_demand;
  float water_t = s_st.water;
  portEXIT_CRITICAL(&s_mux);

  // Fehler-Reset: ausschalten, sobald die Combi "bereit" meldet 10 s schweigen
  if (w.reset && !s_reset_ms) s_reset_ms = now;
  if (s_quiet) {
    if ((int32_t)(now - s_quiet_until) < 0) return;
    s_quiet = false;
    s_reset_ms = 0;
    portENTER_CRITICAL(&s_mux);
    s_want.reset = false;
    s_st.resetting = false;
    portEXIT_CRITICAL(&s_mux);
    s_ver++;
    w.reset = false;
  }
  if (s_reset_ms && now - s_reset_ms > RESET_MAX_MS) {   // Combi meldete nie "bereit": aufgeben
    s_reset_ms = 0;
    portENTER_CRITICAL(&s_mux);
    s_want.reset = false;
    s_st.resetting = false;
    portEXIT_CRITICAL(&s_mux);
    w.reset = false;
    s_ver++;
  }

  // Noch nicht erkannt und keine Antwort: alle 30 s erneut nach der Produkt-ID fragen
  if (s_gen == GEN_UNKNOWN && now - s_last_ok > 5000 && now - s_detect_ms > DETECT_RETRY_MS) detect();
  if (s_gen == GEN_2018) {
    cycle_2018(w, now);
    return;
  }

  // 1. Status lesen (aeltere Combi)
  uint8_t d[8];
  if (lin_read(F_STATUS, d)) {
    s_last_ok = now;
    State n;
    n.has = true;
    n.rx_ms = now;
    n.antifreeze = d[1] & 0x01;
    n.supply230 = d[1] & 0x02;
    n.window = d[1] & 0x04;
    n.room_demand = d[1] & 0x08;
    n.water_demand = d[1] & 0x10;
    n.error = d[1] & 0x80;
    n.room = get_temp(d + 2);
    n.water = get_temp(d + 4);
    uint16_t v = d[6] | (d[7] << 8);
    n.volt = v == 0 || v == 0xFFFF ? NAN : v / 100.0f - 327.67f;
    if (!(n.volt > 5 && n.volt < 40)) n.volt = NAN;
    portENTER_CRITICAL(&s_mux);
    bool changed = !s_st.has || s_st.antifreeze != n.antifreeze || s_st.supply230 != n.supply230 ||
                   s_st.window != n.window || s_st.room_demand != n.room_demand || s_st.water_demand != n.water_demand ||
                   s_st.error != n.error || !(s_st.room == n.room || (isnan(s_st.room) && isnan(n.room))) ||
                   !(s_st.water == n.water || (isnan(s_st.water) && isnan(n.water)));
    n.req_state = s_st.req_state;
    n.cur_state = s_st.cur_state;
    n.err_class = s_st.err_class;
    n.err_code = s_st.err_code;
    n.err_short = s_st.err_short;
    n.resetting = s_st.resetting;
    n.boost_min = s_st.boost_min;
    s_st = n;
    portEXIT_CRITICAL(&s_mux);
    water_demand = n.water_demand;
    water_t = n.water;
    if (changed) s_ver++;
    set_note("");
  } else if (now - s_last_ok > 5000) {
    set_note("Keine Antwort von der Combi (LIN)");
  }

  // 2. Sollwerte bestimmen
  bool vent = w.heat && w.vent;
  float room_sp = w.heat && !vent ? w.target : 0;
  // 1 Eco, 2 Hoch; ohne Heizung: 0 = Wasser heizen, 0x10 + Stufe = Umluft (Stufe 0 = "aus", 1..10 = Lueften wie
  // "Vent" am CP Plus)
  uint8_t fan;
  if (vent) fan = 0x10 + (w.vent_level < 1 ? 1 : w.vent_level > 10 ? 10 : w.vent_level);
  else if (w.heat) fan = w.fan == 2 ? 2 : 1;
  else fan = w.water == TW_OFF ? 0x10 : 0x00;
  float water_sp = w.water == TW_ECO ? 40 : (w.water == TW_HOT || w.water == TW_BOOST) ? 60 : 0;
  // Boiler-Boost: bis 40 min bzw. bis das Wasser warm ist; solange das Wasser unter 50 °C ist, ruht die Raumheizung
  int boost_min = 0;
  if (w.water == TW_BOOST) {
    if (!s_boost_on) {
      s_boost_on = true;
      s_boost_done = false;
      s_boost_ms = now;
      s_boost_prev_demand = water_demand;
    }
    bool active = !s_boost_done;
    if (active && (now - s_boost_ms >= BOOST_MAX_MS || (!water_demand && s_boost_prev_demand))) {
      s_boost_done = true;   // fertig: weiter mit "Heiss"
      active = false;
      portENTER_CRITICAL(&s_mux);
      if (s_want.water == TW_BOOST) s_want.water = TW_HOT;
      portEXIT_CRITICAL(&s_mux);
      s_ver++;
    }
    s_boost_prev_demand = water_demand;
    if (active) {
      boost_min = 40 - (int)((now - s_boost_ms) / 60000);
      if (!(water_t >= 50)) {
        room_sp = 0;
        fan = 0;
      }
    }
  } else {
    s_boost_on = s_boost_done = false;
  }
  portENTER_CRITICAL(&s_mux);
  bool bm = s_st.boost_min != boost_min;
  s_st.boost_min = boost_min;
  s_st.resetting = w.reset;
  portEXIT_CRITICAL(&s_mux);
  if (bm) s_ver++;

  // Ein/Aus: an, sobald etwas laeuft; danach noch 20 s an (sonst springt beim Abschalten der Boiler an)
  if (w.reset) {
    s_on = false;
  } else if (w.heat || w.water != TW_OFF) {
    s_on = true;
    s_off_ms = now;
  } else if (s_on && now - s_off_ms > OFF_DELAY_MS) {
    s_on = false;
  }

  // 3. Sollwerte schreiben (nicht belegte Bytes 0xFF)
  uint8_t f[8];
  memset(f, 0xFF, 8);
  put_temp(f, -273);                     // keine simulierte Raumtemperatur: die Combi misst selbst
  lin_write(F_SIM_TEMP, f);
  memset(f, 0xFF, 8);
  put_temp(f, room_sp);
  lin_write(F_ROOM_SP, f);
  memset(f, 0xFF, 8);
  put_temp(f, water_sp);
  lin_write(F_WATER_SP, f);
  // Energie: Vorrang 1 Brennstoff, 2 beides mit Vorrang Strom, 3 beides mit Vorrang Brennstoff; Grenze in W
  uint8_t prio = 1;
  uint16_t limit = 0;
  if (w.energy == TE_MIX) { prio = 3; limit = w.power >= 1800 ? 1800 : 900; }
  else if (w.energy == TE_ELECTRIC) { prio = 2; limit = w.power >= 1800 ? 1800 : 900; }
  memset(f, 0xFF, 8);
  f[0] = prio;
  lin_write(F_ENERGY, f);
  memset(f, 0xFF, 8);
  f[0] = limit & 0xFF;
  f[1] = limit >> 8;
  lin_write(F_POWER, f);
  memset(f, 0xFF, 8);
  f[0] = fan | 0xE0;
  f[1] = 0xFE;
  lin_write(F_FAN, f);
  if (s_var == COMBI_GAS) {
    // Bedienelemente der Gas-Combi: Sommer 60 / Gas, wie bei der Vorlage fest
    memset(f, 0xFF, 8);
    f[0] = 0x20;
    f[1] = 0x00;
    f[2] = 0x00;
    lin_write(F_CONTROL, f);
  }

  // 4. Diagnose: Ein/Aus (Diesel abwechselnd mit der Fehlerabfrage)
  bool err_turn = s_var == COMBI_DIESEL && (s_diag_turn++ & 1);
  uint8_t q[8];
  memset(q, 0xFF, 8);
  q[0] = 0x01;   // NAD der Combi
  if (err_turn) {
    q[1] = 0x06;
    q[2] = 0xB2;   // Kennung lesen: Fehlerinfo
    q[3] = 0x23;
    q[4] = 0x17;
    q[5] = 0x46;
    q[6] = 0x10;
    q[7] = 0x03;
  } else {
    q[1] = 0x04;
    q[2] = 0xB8;   // Ein/Aus
    q[3] = 0x10;
    q[4] = 0x03;
    q[5] = s_on ? 0x01 : 0x00;
  }
  lin_write(F_DIAG_REQ, q);
  vTaskDelay(pdMS_TO_TICKS(10));
  uint8_t r[8];
  if (lin_read(F_DIAG_RESP, r) && r[2] == (uint8_t)(q[2] + 0x40)) {
    portENTER_CRITICAL(&s_mux);
    bool ch;
    if (err_turn) {
      ch = s_st.err_class != r[4] || s_st.err_code != r[5];
      s_st.err_class = r[4];
      s_st.err_code = r[5];
      s_st.err_short = r[6];
    } else {
      ch = s_st.req_state != r[3] || s_st.cur_state != r[4];
      s_st.req_state = r[3];
      s_st.cur_state = r[4];
    }
    portEXIT_CRITICAL(&s_mux);
    if (ch) s_ver++;
    // Reset: Combi ist aus ("bereit") -> 10 s Ruhe auf dem Bus, das setzt die Stoerung zurueck
    if (!err_turn && w.reset && r[4] == 1) {
      s_quiet = true;
      s_quiet_until = millis() + RESET_QUIET_MS;
    }
  }
}

static void lin_task(void *) {
  bool listening = true;
  while (!s_stop) {
    if (listening) {
      // Vor dem Senden lauschen: sendet schon jemand (CP Plus), bleibt das Panel stumm
      if (bus_busy(LISTEN_MS)) {
        set_note("Am LIN-Bus sendet schon ein Bedienteil (CP Plus?) – bitte abstecken");
        vTaskDelay(pdMS_TO_TICKS(3000));
        continue;
      }
      listening = false;
      s_echo_bad = 0;
      set_note("");
      if (s_gen == GEN_UNKNOWN) detect();   // welche Combi? (nur lesend)
      s_last_ok = millis();
    }
    cycle();
    if (s_echo_bad >= 6) {   // eigene Rahmen kommen verfaelscht zurueck: anderer Sender oder Leitung gestoert
      set_note("Störung auf dem LIN-Bus – ist noch ein CP Plus angeschlossen?");
      listening = true;
      continue;
    }
    vTaskDelay(pdMS_TO_TICKS(CYCLE_PAUSE_MS));
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- oeffentliche API
bool combi_start(int uart, int rx, int tx, int en, uint8_t variant) {
  combi_stop();
  s_uart = (uart_port_t)uart;
  s_var = (variant & COMBI_DIESEL) ? COMBI_DIESEL : COMBI_GAS;
  s_el = (variant & COMBI_E) != 0;
  if (en >= 0) {
    gpio_reset_pin((gpio_num_t)en);
    gpio_set_direction((gpio_num_t)en, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)en, 1);
  }
  uart_config_t cfg = {};
  cfg.baud_rate = 9600;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install(s_uart, 256, 0, 0, nullptr, 0) != ESP_OK) {
    log_e("Combi: UART %d liess sich nicht einrichten", uart);
    return false;
  }
  if (uart_param_config(s_uart, &cfg) != ESP_OK ||
      uart_set_pin(s_uart, tx, rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    log_e("Combi: UART %d liess sich nicht einrichten", uart);
    uart_driver_delete(s_uart);
    return false;
  }
  // Offener RX-Eingang (nichts angeschlossen) fing Stoerungen ein -> "sendet schon ein Bedienteil". Pull-up: ruhig
  // "high" wie ein unbelegter LIN-Bus
  if (rx >= 0) gpio_pullup_en((gpio_num_t)rx);
  uart_set_rx_full_threshold(s_uart, 1);
  uart_set_rx_timeout(s_uart, 1);
  s_pin_rx = rx;
  s_pin_tx = tx;
  s_pin_en = en;
  // Nach dem Start ist alles aus – eingeschaltet wird nur auf Befehl
  portENTER_CRITICAL(&s_mux);
  s_want = Want();
  s_st = State();
  portEXIT_CRITICAL(&s_mux);
  s_on = false;
  s_off_ms = s_reset_ms = 0;
  s_quiet = false;
  s_boost_on = s_boost_done = false;
  s_gen = GEN_UNKNOWN;
  s_fid = 0;
  s_detect_ms = 0;
  s_cmd18 = 0;
  s_cnt18 = 0;
  s_note = "";
  s_stop = false;
  s_running = true;
  xTaskCreatePinnedToCore(lin_task, "combi", 4096, nullptr, 18, &s_task, 0);
  s_ver++;
  log_i("Combi (%s%s): LIN-Master auf UART%d (RX %d, TX %d)", s_var == COMBI_DIESEL ? "Diesel" : "Gas",
        s_el ? " + Elektro" : "", uart, rx, tx);
  return true;
}

void combi_stop() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 200 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  uart_driver_delete(s_uart);
  for (int p : {(int)s_pin_rx, (int)s_pin_tx, (int)s_pin_en})
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
  s_pin_rx = s_pin_tx = s_pin_en = -1;
  s_running = false;
  s_ver++;
}

uint32_t combi_version() { return s_ver; }

bool combi_get(TrumaHeatInfo &o) {
  o = TrumaHeatInfo();
  o.key = TRUMA_HEAT_KEY_CPPLUS;   // gleiche Kachel wie das CP Plus
  if (s_gen == GEN_2018)
    o.source = s_var == COMBI_DIESEL ? (s_el ? "Truma Combi D E ab 2018 (direkt)" : "Truma Combi D ab 2018 (direkt)")
                                     : (s_el ? "Truma Combi E ab 2018 (direkt)" : "Truma Combi ab 2018 (direkt)");
  else
    o.source = s_var == COMBI_DIESEL ? (s_el ? "Truma Combi D E (direkt)" : "Truma Combi D (direkt)")
                                     : (s_el ? "Truma Combi E (direkt)" : "Truma Combi (direkt)");
  o.mode_names[0] = "Eco";
  o.mode_names[1] = "Hoch";
  o.mode_names[2] = "Lüften";
  o.mode_count = 3;
  o.vent_mode = 2;
  o.water_boost = true;
  o.energy_writable = true;
  o.energy_style = HES_TRUMA;
  o.has_el = s_el;
  o.diesel = s_var == COMBI_DIESEL;
  uint32_t now = millis();
  portENTER_CRITICAL(&s_mux);
  Want w = s_want;
  State st = s_st;
  const char *note = s_note;
  portEXIT_CRITICAL(&s_mux);
  o.connected = s_running && st.has && now - st.rx_ms < 10000;
  o.has = st.has;
  o.heat_on = w.heat;
  o.room_target = w.target;
  o.room_actual = st.room;
  o.heat_mode = w.vent ? 2 : w.fan == 2 ? 1 : 0;
  o.vent_level = w.vent_level;
  o.running = st.room_demand || st.water_demand;
  o.water = w.water;
  o.water_actual = st.water;
  o.energy = w.energy;
  o.el_power = w.energy == TE_GAS ? 0 : w.power;
  o.battery_v = st.volt;
  if (s_gen == GEN_2018) o.error = st.err_sev == 2 && st.err_num ? st.err_num : (st.error ? 1 : 0);
  else o.error = st.err_class >= 10 ? st.err_class * 1000 + st.err_code : (st.error ? 1 : 0);
  // Klartext von der SD-Karte (truma_errtext): Nummer wie im Truma-Fehlerspeicher, auch bei Warnungen
  if (s_gen == GEN_2018 && st.err_sev && st.err_num) {
    o.err_code = st.err_num;
    o.err_fam = s_var == COMBI_DIESEL ? "D" : "G";
  } else if (s_gen != GEN_2018 && st.err_class >= 10 && st.err_code) {
    o.err_code = st.err_code;   // aeltere Combi D: Diagnosecode (Beta – Zuordnung nicht am Geraet geprueft)
    o.err_fam = "DA";
  }
  o.age_s = st.has ? (int32_t)((now - st.rx_ms) / 1000) : -1;
  char b[64];
  if (!s_running) o.status = "LIN-Pins nicht eingestellt";
  else if (note[0]) o.status = note;
  else if (!st.has) o.status = "Warte auf die Combi …";
  else if (st.resetting) o.status = "Störung wird zurückgesetzt …";
  else if (s_gen == GEN_2018 && st.err_num && st.err_sev) {
    snprintf(b, sizeof(b), st.err_sev == 2 ? tr("Störung, Code %d") : tr("Warnung, Code %d"), st.err_num);
    o.status = b;
  } else if (st.err_class >= 10 && st.err_code) {
    snprintf(b, sizeof(b), tr("Störung, Code %d"), st.err_code);
    o.status = b;
  } else if (st.error) o.status = "Störung – in der Weboberfläche zurücksetzen";
  else o.status = "OK";
  return true;
}

bool combi_extra(CombiExtra &x) {
  x = CombiExtra();
  if (!s_running) return false;
  portENTER_CRITICAL(&s_mux);
  State st = s_st;
  portEXIT_CRITICAL(&s_mux);
  x.valid = st.has;
  x.variant = s_var;
  x.antifreeze = st.antifreeze;
  x.supply230 = st.supply230;
  x.window = st.window;
  x.room_demand = st.room_demand;
  x.water_demand = st.water_demand;
  x.error = st.error;
  x.req_state = st.req_state;
  x.cur_state = st.cur_state;
  x.err_class = st.err_class;
  x.err_code = st.err_code;
  x.err_short = st.err_short;
  x.resetting = st.resetting;
  x.boost_min = st.boost_min;
  return true;
}

void combi_set_heat(bool on, float target_c, uint8_t mode) {
  float t = target_c < 5 ? 5 : target_c > 30 ? 30 : target_c;
  portENTER_CRITICAL(&s_mux);
  s_want.heat = on;
  if (mode == 2) {
    s_want.vent = true;   // Lueften mit der zuletzt gewaehlten Stufe, target_c ist hier keine Temperatur
  } else {
    if (!isnan(t)) s_want.target = t;
    s_want.vent = false;
    s_want.fan = mode >= 1 ? 2 : 1;
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

void combi_set_vent(uint8_t level) {
  portENTER_CRITICAL(&s_mux);
  if (level == 0) {
    s_want.heat = false;
  } else {
    s_want.vent_level = level > 10 ? 10 : level;
    s_want.vent = true;
    s_want.heat = true;
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

void combi_set_water(TrumaWater w) {
  portENTER_CRITICAL(&s_mux);
  s_want.water = w;
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

void combi_set_energy(TrumaEnergy e, uint16_t p) {
  portENTER_CRITICAL(&s_mux);
  s_want.energy = s_el && (e == TE_MIX || e == TE_ELECTRIC) ? e : TE_GAS;   // ohne Heizstab immer Gas/Diesel
  s_want.power = s_want.energy == TE_GAS ? 0 : (p >= 1800 ? 1800 : 900);
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

void combi_reset_error() {
  portENTER_CRITICAL(&s_mux);
  s_want.reset = true;
  s_st.resetting = true;
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

#endif
