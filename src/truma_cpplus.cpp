// Truma CP Plus ueber den LIN-Bus – das Geraet antwortet als "iNet Box".
// Protokoll nach den offenen Nachbauten (danielfett/inetbox.py, Fabian-Schmidt/esphome-truma_inetbox), eigene Umsetzung.
//
// LIN: 9600 Baud, das CP Plus ist Master. Jeder Rahmen: Break, 0x55, PID (6 Bit ID + 2 Paritaetsbits).
//   0x18  Abfrage "hast du etwas?" – Antwort 8 Byte, Byte 0 = 0xFF (ja) bzw. 0xFE (nein), erweiterte Pruefsumme
//   0x3C  Diagnoseanfrage des CP Plus (NAD, PCI, Dienst …), klassische Pruefsumme
//   0x3D  Diagnoseantwort – wir senden, wenn wir einen Rahmen in der Warteschlange haben
// Dienste: B0 NAD zuweisen, B2 Kennung lesen, B9 Lebenszeichen, BA Statuspuffer abholen, BB Statuspuffer schreiben.
// Statuspuffer: 00 1F | 00 1E 00 00 22 FF FF FF 54 01 | LEN TYP ZAEHLER PRUEFSUMME | DATEN
// Temperaturen: (°C + 273) * 10, 16 Bit little endian, 0 = aus.
#include "truma_cpplus.h"
#include "truma_combi.h"
#include "i18n/i18n.h"
#include "heat_ext.h"   // Klimaanlage am CP Plus (Aventa/Saphir) als eigene Kachel
#if !PANEL_SATELLITE
#include "pt_ext.h"     // Licht der Aventa als dimmbare Kachel
#endif
#include "lin_sniff.h"  // LIN-Mitschnitt (serieller Befehl "lin")
#if WITH_LIN_SNIFF
#define LIN_QUIET g_lin_quiet
#else
#define LIN_QUIET false
#endif

#if !WITH_TRUMA_CPPLUS
bool cpplus_start(int, int, int, int) { return false; }
void cpplus_stop() {}
uint32_t cpplus_version() { return 0; }
bool cpplus_get(TrumaHeatInfo &) { return false; }
void cpplus_set_heat(bool, float, uint8_t) {}
void cpplus_set_water(TrumaWater) {}
void cpplus_set_vent(uint8_t) {}
void cpplus_set_energy(TrumaEnergy, uint16_t) {}
void cpplus_sync_clock() {}
bool cpplus_timer_get(CpTimer &) { return false; }
void cpplus_timer_set(const CpTimer &) {}
bool cpplus_lin_running() { return false; }
#else

#include <Arduino.h>
#include <atomic>
#include <time.h>
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static uart_port_t LIN_UART = UART_NUM_1;   // in der Weboberflaeche gewaehlt (cpplus_start)
static int8_t s_pin_rx = -1, s_pin_tx = -1, s_pin_en = -1;
static TaskHandle_t s_task = nullptr;
static volatile bool s_stop = false;
static const uint8_t NAD_BROADCAST = 0x7F;
static const uint8_t PREAMBLE[12] = {0x00, 0x1F, 0x00, 0x1E, 0x00, 0x00, 0x22, 0xFF, 0xFF, 0xFF, 0x54, 0x01};
static const uint8_t T_INIT_REQ = 0x0A, T_DEVICE = 0x0B, T_ACK = 0x0D, T_CLOCK_W = 0x14, T_CLOCK = 0x15,
                     T_HEATER_W = 0x32, T_HEATER = 0x33, T_AC_W = 0x34, T_AC = 0x35, T_TIMER_W = 0x3C,
                     T_TIMER = 0x3D, T_ACAUTO_W = 0x36, T_ACAUTO = 0x37;
static const uint8_t MODE_OFF = 0x00, MODE_ECO = 0x01, MODE_HIGH = 0x0A, MODE_BOOST = 0x0B;

// ---------------------------------------------------------------- Zustand
struct HeaterStatus {
  uint16_t room_t = 0, mode = 0, el_a = 0, water_t = 0, el_b = 0;
  uint8_t mix_a = 0, mix_b = 0;
  uint16_t water_cur = 0, room_cur = 0;
  uint8_t op = 0, err_lo = 0, err_hi = 0;
};
struct HeaterCmd {
  uint16_t room_t = 0, mode = 0, el_a = 0, water_t = 0, el_b = 0;
  uint8_t mix_a = 0, mix_b = 0;
};

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static std::atomic<uint32_t> s_ver{1};
static bool s_running = false;           // UART laeuft
static uint8_t s_nad = 0x03;
// vom CP Plus
static HeaterStatus s_st;
static bool s_has_st = false;
static uint32_t s_st_ms = 0;
static uint16_t s_last_room_t = 0;      // letzte eingestellte Raumtemperatur (fuer "Heizung an")
static uint8_t s_clock_mode = 0;
static uint8_t s_dev_count = 0, s_dev_mask = 0, s_heater_type = 0;
static uint8_t s_cp_sw = 0;             // Software-Hauptversion des CP Plus (3 = C3: nimmt keine Uhrzeit an)
static bool s_inited = false;
static uint32_t s_init_ms = 0;
static volatile uint32_t s_init_req_ms = 0;   // letzte abgeholte Anmeldeanfrage
static volatile uint32_t s_alive_ms = 0;
static bool s_was_alive = false;
// Klimaanlage am CP Plus (Aventa, Saphir) – seit 0.2.28, Beta. Protokollwissen aus havanti/esphome-truma (GPL, nur
// nachgelesen; dort an einer Aventa bestaetigt): 0x35 Status (18 Byte), 0x34 Befehl (12 Byte, Byte 3 immer 1).
// Modus 00 aus / 04 Lueften / 05 Kuehlen / 06 Heizen / 07 Auto, Luefter 71 niedrig / 72 mittel / 73 hoch / 74 Nacht /
// 77 Auto (Auto-Modus verlangt Luefter Auto). Das Boiler-Soll muss mitgeschickt werden, sonst schaltet der Boiler aus.
struct AcStatus {
  uint8_t mode = 0, vent = 0x71, mix = 0;
  uint16_t target = 0, light = 0, cur = 0, water_t = 0, el = 0, cur_water = 0;
};
static AcStatus s_ac;
static bool s_has_ac = false, s_ac_pending = false;
static uint32_t s_ac_ms = 0;
static AcStatus s_ac_cmd;
// Licht der Aventa (Byte 6-7 im Klima-Rahmen): Stufe 0 (aus) bis 5, Rohwert = Stufe x 20 (nach havanti/esphome-truma;
// dort an einer Aventa der 1. Generation bestaetigt). Eigene dimmbare Kachel (pt_ext.h, "satio:Aventa/switch1").
static const uint16_t AC_LIGHT_STEP = 20;
static uint8_t s_light_last = 3;        // zuletzt eingeschaltete Stufe (Einschalten ohne Stufe)
// Klimaautomatik des CP Plus (AUTO bei ACC = ON im Servicemenue), seit 0.2.41, Beta. 0x37 Status (18 Byte), 0x36 Befehl
// (12 Byte = Status ohne Byte 4-5, Format einer originalen iNet Box). Soll 18-25 °C, 0 = AUTO aus. Die Heizungsfelder
// (Energie, Elektrostufen, Boiler-Soll) gehen so mit, wie die Heizung sie gerade hat – sonst wuerde der Befehl eine
// Heizungsaenderung zuruecknehmen (nach havanti/esphome-truma, GPL – nur nachgelesen).
struct AcAuto {
  uint8_t mix_a = 0, u1 = 0, mix_b = 0, u3 = 0;
  uint16_t target = 0, el_a = 0, water_t = 0, el_b = 0, cur_room = 0, cur_water = 0;
};
static AcAuto s_aa;
static bool s_has_aa = false, s_aa_pending = false;
static uint32_t s_aa_ms = 0;
static uint16_t s_aa_cmd = 0, s_aa_last = 0;   // Soll fuer den Befehl, zuletzt eingeschaltetes Soll
// Zeitschaltung (0x3D Status 24 Byte, 0x3C Befehl 17 Byte): die ersten 12 Byte wie der Heizungsbefehl, dann an/aus,
// Start Min/Std, Stopp Min/Std (nach havanti/esphome-truma, GPL – nur nachgelesen)
struct TimerFrame {
  uint8_t heat[12] = {};   // Raum-Soll, Modus, Elektro a, Wasser-Soll, Elektro b, Mix a, Mix b
  uint8_t active = 0, start_m = 0, start_h = 0, stop_m = 0, stop_h = 0;
};
static TimerFrame s_tm, s_tm_cmd;
static bool s_has_tm = false, s_tm_pending = false;
// an das CP Plus
static HeaterCmd s_cmd;
static bool s_cmd_pending = false;
static uint32_t s_cmd_sent_ms = 0;      // 0 = keine Bestaetigung offen
static bool s_clock_pending = false;
static uint32_t s_clock_next_ms = 0;
static uint8_t s_counter = 1;
static char s_note[64] = "";            // letzte Meldung (z. B. Ablehnung)

// Antworten fuer 0x3D (nur vom LIN-Task benutzt)
static uint8_t s_q[24][8];
static uint8_t s_q_head = 0, s_q_n = 0;
// Zusammensetzen mehrteiliger Anfragen
static uint8_t s_rx[128];
static size_t s_rx_len = 0, s_rx_need = 0;
static uint8_t s_rx_seq = 0;

static uint16_t temp_code(float c) { return (uint16_t)lroundf((c + 273.0f) * 10.0f); }
static float temp_of(uint16_t code) { return code ? code / 10.0f - 273.0f : NAN; }

static uint8_t pid_of(uint8_t id) {
  id &= 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return id | (p0 << 6) | (p1 << 7);
}

static uint8_t lin_sum(unsigned s, const uint8_t *d, size_t n) {
  for (size_t i = 0; i < n; i++) {
    s += d[i];
    if (s >= 256) s -= 255;
  }
  return (uint8_t)~s;
}

static uint16_t u16(const uint8_t *p) { return p[0] | (p[1] << 8); }
static void put16(uint8_t *p, uint16_t v) { p[0] = v & 0xFF; p[1] = v >> 8; }

// ---------------------------------------------------------------- Senden auf dem Bus
static int64_t s_echo_until = 0;
static int s_echo_left = 0;

static void lin_answer(const uint8_t *d8, uint8_t pid, bool enhanced) {
  uint8_t f[9];
  memcpy(f, d8, 8);
  f[8] = lin_sum(enhanced ? pid : 0, d8, 8);
  uart_write_bytes(LIN_UART, (const char *)f, 9);
  // Der Transceiver liefert das Gesendete zurueck – kurz ignorieren (falls er kein Echo hat, verfaellt das)
  s_echo_left = 9;
  s_echo_until = esp_timer_get_time() + 9 * 1250 + 3000;
}

static void q_clear() { s_q_head = s_q_n = 0; }
static void q_push(const uint8_t *f) {
  if (s_q_n >= 24) return;
  memcpy(s_q[(s_q_head + s_q_n) % 24], f, 8);
  s_q_n++;
}

static void diag_single(const uint8_t *payload, size_t n) {
  uint8_t f[8];
  memset(f, 0xFF, 8);
  f[0] = s_nad;
  f[1] = n;
  memcpy(f + 2, payload, n);
  q_push(f);
}

// Antwort beliebiger Laenge (SID + Daten) als Einzel- oder Erst-/Folgerahmen
static void diag_send(const uint8_t *msg, size_t n) {
  q_clear();
  if (n <= 6) {
    diag_single(msg, n);
    return;
  }
  uint8_t f[8];
  f[0] = s_nad;
  f[1] = 0x10 | ((n >> 8) & 0x0F);
  f[2] = n & 0xFF;
  memcpy(f + 3, msg, 5);
  q_push(f);
  size_t pos = 5;
  uint8_t seq = 1;
  while (pos < n) {
    memset(f, 0xFF, 8);
    f[0] = s_nad;
    f[1] = 0x20 | (seq & 0x0F);
    size_t k = n - pos < 6 ? n - pos : 6;
    memcpy(f + 2, msg + pos, k);
    q_push(f);
    pos += k;
    seq++;
  }
}

// Statuspuffer an das CP Plus (Antwort auf BA)
static void send_buffer(uint8_t type, const uint8_t *data, uint8_t len) {
  uint8_t m[1 + 12 + 4 + 32];
  size_t n = 0;
  m[n++] = 0xBA | 0x40;
  memcpy(m + n, PREAMBLE, 12);
  n += 12;
  uint8_t cnt = s_counter++;
  if (!s_counter) s_counter = 1;
  uint8_t hdr[5] = {0x54, 0x01, len, type, cnt};
  uint8_t tmp[5 + 32];
  memcpy(tmp, hdr, 5);
  memcpy(tmp + 5, data, len);
  m[n++] = len;
  m[n++] = type;
  m[n++] = cnt;
  m[n++] = lin_sum(0, tmp, 5 + len);
  memcpy(m + n, data, len);
  n += len;
  // Die Original-Box schickt immer den ganzen 40-Byte-Puffer; kuerzere Rahmen mit Nullen auffuellen (Pruefsumme
  // bleibt). Ein CP Plus C3 nahm jede Uebertragung in dieser Form an (havanti).
  while (n < 41) m[n++] = 0;
  diag_send(m, n);
}

// ---------------------------------------------------------------- Empfang vom CP Plus
static void handle_buffer(const uint8_t *p, size_t n) {
  // p zeigt hinter die Dienstkennung BB
  if (n < 16) return;
  uint8_t len = p[12], type = p[13], chk = p[15];
  if (n < (size_t)16 + len) return;
  const uint8_t *d = p + 16;
  uint8_t tmp[5 + 64];
  if (len > 64) return;
  tmp[0] = p[10]; tmp[1] = p[11]; tmp[2] = len; tmp[3] = type; tmp[4] = p[14];
  memcpy(tmp + 5, d, len);
  if (lin_sum(0, tmp, 5 + len) != chk) {
    log_w("CP Plus: Pruefsumme falsch (Typ 0x%02X)", type);
    return;
  }
  bool changed = false;
  portENTER_CRITICAL(&s_mux);
  if (type == T_HEATER && len >= 20) {
    HeaterStatus st;
    st.room_t = u16(d); st.mode = u16(d + 2); st.el_a = u16(d + 4); st.water_t = u16(d + 6); st.el_b = u16(d + 8);
    st.mix_a = d[10]; st.mix_b = d[11]; st.water_cur = u16(d + 12); st.room_cur = u16(d + 14);
    st.op = d[16]; st.err_lo = d[17]; st.err_hi = d[18];
    // Combi 6 H5.00.00 (seit 0.2.28, nach havanti/esphome-truma): 0,0 °C Raum und Wasser = noch keine Daten; nach dem
    // Aufwachen des Busses kommt einmal 31,1 °C / 50 °C – dann die letzten Werte behalten (hoechstens einmal in Folge)
    static bool wake_skipped = false;
    if (st.room_cur == 0x0AAA && st.water_cur == 0x0AAA) st.room_cur = st.water_cur = 0;
    bool wake = st.room_cur == 0x0BE1 && st.water_cur == 0x0C9E && !wake_skipped;
    if (wake) {
      st.room_cur = s_has_st ? s_st.room_cur : 0;
      st.water_cur = s_has_st ? s_st.water_cur : 0;
    }
    wake_skipped = wake;
    changed = !s_has_st || memcmp(&st, &s_st, sizeof(st)) != 0;
    s_st = st;
    s_has_st = true;
    s_st_ms = millis();
    if (st.room_t) s_last_room_t = st.room_t;
    if (s_cmd_sent_ms && !s_cmd_pending) { s_cmd_sent_ms = 0; s_note[0] = 0; changed = true; }
  } else if (type == T_AC && len >= 18) {
    AcStatus a;
    a.mode = d[0]; a.vent = d[2]; a.mix = d[3]; a.target = u16(d + 4); a.light = u16(d + 6); a.cur = u16(d + 8);
    a.water_t = u16(d + 10); a.el = u16(d + 12); a.cur_water = u16(d + 16);
    changed = !s_has_ac || memcmp(&a, &s_ac, sizeof(a)) != 0;
    s_ac = a;
    s_has_ac = true;
    s_ac_ms = millis();
  } else if (type == T_ACAUTO && len >= 18) {
    AcAuto a;
    a.mix_a = d[0]; a.u1 = d[1]; a.mix_b = d[2]; a.u3 = d[3];
    a.target = u16(d + 6); a.el_a = u16(d + 8); a.water_t = u16(d + 10); a.el_b = u16(d + 12);
    a.cur_room = u16(d + 14); a.cur_water = u16(d + 16);
    changed = !s_has_aa || memcmp(&a, &s_aa, sizeof(a)) != 0;
    s_aa = a;
    s_has_aa = true;
    s_aa_ms = millis();
    if (a.target) s_aa_last = a.target;
  } else if (type == T_TIMER && len >= 24) {
    TimerFrame t;
    memcpy(t.heat, d, 12);
    t.active = d[19]; t.start_m = d[20]; t.start_h = d[21]; t.stop_m = d[22]; t.stop_h = d[23];
    changed = !s_has_tm || memcmp(&t, &s_tm, sizeof(t)) != 0;
    s_tm = t;
    s_has_tm = true;
  } else if (type == T_DEVICE && len >= 12) {
    s_dev_count = d[0];
    if (d[1] < 8) s_dev_mask |= 1 << d[1];
    if (d[1] == 1) s_heater_type = d[7];
    if (d[1] == 0) s_cp_sw = d[7];   // Geraet 0 = das CP Plus selbst (C3.00.00 -> 3)
    int seen = __builtin_popcount(s_dev_mask);
    if (!s_inited && s_dev_count >= 2 && seen >= s_dev_count && (s_dev_mask & 0x02)) {
      s_inited = true;
      s_init_ms = millis();
      s_clock_next_ms = millis() + 30000;   // nach der Anmeldung einmal die Uhr stellen
      changed = true;
    }
  } else if (type == T_CLOCK && len >= 10) {
    s_clock_mode = d[6];
  } else if (type == T_ACK && len >= 1) {
    if (d[0] != 0) {
      s_cmd_pending = false;
      s_cmd_sent_ms = 0;
      snprintf(s_note, sizeof(s_note), tr("CP Plus hat den Befehl abgelehnt (Code %u)"), d[0]);
      changed = true;
    }
  }
  portEXIT_CRITICAL(&s_mux);
  if (changed) s_ver++;
}

static void handle_ba() {
  uint8_t data[24];
  portENTER_CRITICAL(&s_mux);
  bool inited = s_inited, cmd = s_cmd_pending, clk = s_clock_pending;
  HeaterCmd c = s_cmd;
  bool ac = false, tm = false, aa = false;
  AcStatus a = s_ac_cmd;
  AcAuto au = s_aa;
  au.target = s_aa_cmd;
  if (s_cmd_pending || s_cmd_sent_ms) {   // Heizungsfelder wie die Heizung sie bekommt
    au.mix_a = s_cmd.mix_a; au.mix_b = s_cmd.mix_b; au.el_a = s_cmd.el_a; au.water_t = s_cmd.water_t; au.el_b = s_cmd.el_b;
  } else if (s_has_st) {
    au.mix_a = s_st.mix_a; au.mix_b = s_st.mix_b; au.el_a = s_st.el_a; au.water_t = s_st.water_t; au.el_b = s_st.el_b;
  }
  TimerFrame tf = s_tm_cmd;
  uint16_t water_t = s_has_st ? (s_cmd_pending ? s_cmd.water_t : s_st.water_t) : s_ac.water_t;
  if (inited && cmd) {
    s_cmd_pending = false;
    s_cmd_sent_ms = millis();
  } else if (inited && s_tm_pending) {
    s_tm_pending = false;
    tm = true;
  } else if (inited && s_ac_pending) {
    s_ac_pending = false;
    ac = true;
  } else if (inited && s_aa_pending) {
    s_aa_pending = false;
    aa = true;
  } else if (inited && clk) {
    s_clock_pending = false;
  }
  portEXIT_CRITICAL(&s_mux);
  if (tm) {   // Zeitschaltung: 17 Byte
    memcpy(data, tf.heat, 12);
    data[12] = tf.active; data[13] = tf.start_m; data[14] = tf.start_h; data[15] = tf.stop_m; data[16] = tf.stop_h;
    send_buffer(T_TIMER_W, data, 17);
    s_ver++;
    return;
  }
  if (aa) {   // Klimaautomatik: 12 Byte
    memset(data, 0, 12);
    data[0] = au.mix_a; data[1] = au.u1; data[2] = au.mix_b; data[3] = au.u3;
    put16(data + 4, au.target);
    put16(data + 6, au.el_a);
    put16(data + 8, au.water_t);
    put16(data + 10, au.el_b);
    send_buffer(T_ACAUTO_W, data, 12);
    s_ver++;
    return;
  }
  if (ac) {   // Klimaanlage: 12 Byte, Boiler-Soll mitschicken
    uint8_t v = a.vent;
    if (v < 0x71 || (v > 0x74 && v != 0x77)) v = a.mode == 0x07 ? 0x77 : 0x71;   // unbekannt (0xFF bei aus) ersetzen
    memset(data, 0, 12);
    data[0] = a.mode;
    data[2] = v;
    data[3] = 0x01;   // muss 1 sein, sonst lehnt das CP Plus ab
    put16(data + 4, a.target);
    put16(data + 6, a.light);
    put16(data + 10, water_t);
    send_buffer(T_AC_W, data, 12);
    s_ver++;
    return;
  }
  if (!inited) {
    send_buffer(T_INIT_REQ, data, 0);
    s_init_req_ms = millis() | 1;   // abgeholt: erst nach 20 s ohne Geraeteliste erneut fragen
  } else if (cmd) {
    put16(data, c.room_t); put16(data + 2, c.mode); put16(data + 4, c.el_a);
    put16(data + 6, c.water_t); put16(data + 8, c.el_b);
    data[10] = c.mix_a; data[11] = c.mix_b;
    send_buffer(T_HEATER_W, data, 12);
    s_ver++;
  } else if (clk) {
    time_t now = time(nullptr);
    struct tm tm;
    localtime_r(&now, &tm);
    uint8_t d[10] = {(uint8_t)tm.tm_hour, (uint8_t)tm.tm_min, (uint8_t)tm.tm_sec, 1, 1, 0, s_clock_mode, 0, 0, 0};
    send_buffer(T_CLOCK_W, d, 10);
    log_i("CP Plus: Uhr gestellt auf %02d:%02d", tm.tm_hour, tm.tm_min);
  }
}

static void handle_request(const uint8_t *m, size_t n, uint8_t nad) {
  if (!n) return;
  static const uint8_t IDENT[4] = {0x17, 0x46, 0x00, 0x1F};   // Truma, iNet Box
  uint8_t sid = m[0];
  if (sid == 0xB0 && n >= 6 && !memcmp(m + 1, IDENT, 4)) {
    uint8_t r[1] = {0xF0};
    diag_send(r, 1);      // Antwort noch mit der alten Adresse
    s_nad = m[5];
  } else if (sid == 0xB2 && n >= 6 && !memcmp(m + 2, IDENT, 4)) {
    uint8_t id = m[1];
    if (id == 0x00) { uint8_t r[6] = {0xF2, 0x17, 0x46, 0x00, 0x1F, 0x01}; diag_send(r, 6); }
    // 0x20 Software-Stand (im CP Plus als T2.02.00 gelistet), 0x22 von C4-Bedienteilen gefragt – Antworten wie die
    // Original-Box (WomoLIN-Mitschnitte, an einem C3 geprueft laut havanti/esphome-truma)
    else if (id == 0x20) { uint8_t r[4] = {0xF2, 0x02, 0x02, 0x00}; diag_send(r, 4); }
    else if (id == 0x22) { uint8_t r[4] = {0xF2, 0x03, 0x07, 0x00}; diag_send(r, 4); }
    else { uint8_t r[3] = {0x7F, 0xB2, 0x12}; diag_send(r, 3); }
  } else if (sid == 0xB9 && nad == s_nad) {
    uint8_t r[2] = {0xF9, 0x00};
    diag_send(r, 2);
  } else if (sid == 0xBA && nad == s_nad) {
    handle_ba();
  } else if (sid == 0xBB && nad == s_nad) {
    handle_buffer(m + 1, n - 1);
    uint8_t r[1] = {0xFB};
    diag_send(r, 1);
  }
}

static void handle_diag(const uint8_t *f) {
  uint8_t nad = f[0], pci = f[1];
  if (nad != s_nad && nad != NAD_BROADCAST) {
    s_rx_need = 0;     // Anfrage an ein anderes Geraet (z. B. die Heizung)
    return;
  }
  uint8_t kind = pci >> 4;
  if (kind == 0) {
    size_t len = pci & 0x0F;
    if (len > 6) return;
    handle_request(f + 2, len, nad);
  } else if (kind == 1) {
    s_rx_need = ((pci & 0x0F) << 8) | f[2];
    if (s_rx_need > sizeof(s_rx)) { s_rx_need = 0; return; }
    memcpy(s_rx, f + 3, 5);
    s_rx_len = 5;
    s_rx_seq = 1;
  } else if (kind == 2 && s_rx_need) {
    if ((pci & 0x0F) != (s_rx_seq & 0x0F)) { s_rx_need = 0; return; }
    s_rx_seq++;
    size_t k = s_rx_need - s_rx_len < 6 ? s_rx_need - s_rx_len : 6;
    memcpy(s_rx + s_rx_len, f + 2, k);
    s_rx_len += k;
    if (s_rx_len >= s_rx_need) {
      size_t n = s_rx_need;
      s_rx_need = 0;
      handle_request(s_rx, n, nad);
    }
  }
}

// ---------------------------------------------------------------- LIN-Task
static const uint32_t INIT_RETRY_MS = 20000;

// Antwort auf 0x18: "ich habe etwas" (0xFF) bzw. nichts (0xFE). Vor der Anmeldung meldet das Panel so lange "ja", bis
// das CP Plus die Anmeldeanfrage abgeholt hat (BA), und fragt erst nach 20 s ohne Geraeteliste erneut – auf jede Abfrage
// neu angefragt, beginnt das CP Plus die Anmeldung staendig von vorn, zeigt "APP" und schickt die Geraeteliste nie
// (Issue #5). Ein CP Plus C3 mit schlafendem Bedienteil uebersieht ein einzelnes "ja" und braucht fuer Geraeteliste und
// Status etwa 13 s (seit 0.2.28, nach havanti/esphome-truma).
static bool want_ba() {
  if (s_inited) return s_cmd_pending || s_clock_pending || s_ac_pending || s_tm_pending || s_aa_pending;
  return !s_init_req_ms || millis() - s_init_req_ms >= INIT_RETRY_MS;
}

static void periodic() {
  uint32_t now = millis();
  bool alive = s_alive_ms && now - s_alive_ms < 10000;
  if (alive != s_was_alive) {
    s_was_alive = alive;
    if (!alive) {
      portENTER_CRITICAL(&s_mux);
      s_inited = false;      // nach einer Unterbrechung meldet sich das CP Plus neu an
      s_dev_mask = 0;
      portEXIT_CRITICAL(&s_mux);
      s_init_req_ms = 0;
    }
    s_ver++;
  }
  if (s_inited && s_clock_next_ms && (int32_t)(now - s_clock_next_ms) >= 0) {
    s_clock_next_ms = now + 24UL * 3600 * 1000;   // einmal am Tag nachstellen
    if (time(nullptr) > 1700000000 && s_cp_sw != 3) s_clock_pending = true;   // C3 nimmt die Uhr nie an
  }
  // Ohne neuen Status nach 30 s gilt der Befehl als verloren
  if (s_cmd_sent_ms && now - s_cmd_sent_ms > 30000) {
    s_cmd_sent_ms = 0;
    snprintf(s_note, sizeof(s_note), "Keine Rückmeldung vom CP Plus");
    s_ver++;
  }
}

static void lin_task(void *) {
  enum { S_BREAK, S_SYNC, S_PID, S_DATA } st = S_BREAK;
  uint8_t id = 0, pid = 0, buf[9];
  int n = 0;
  int64_t last = 0, last_periodic = 0;
  while (!s_stop) {
    uint8_t b;
    int r = uart_read_bytes(LIN_UART, &b, 1, pdMS_TO_TICKS(20));
    int64_t now = esp_timer_get_time();
    if (now - last_periodic > 1000000) {
      last_periodic = now;
      periodic();
    }
    if (r <= 0) {
      st = S_BREAK;
      continue;
    }
#if WITH_LIN_SNIFF
    if (g_lin_sniff) lin_sniff_byte(b, now);   // alles, was auf dem Bus liegt (auch unsere eigenen Antworten)
#endif
    if (s_echo_left > 0) {
      if (now < s_echo_until) {
        s_echo_left--;
        last = now;
        continue;
      }
      s_echo_left = 0;
    }
    if (st != S_BREAK && now - last > 6000) st = S_BREAK;   // Luecke im Rahmen
    last = now;
    switch (st) {
      case S_BREAK:
        if (b == 0x00) st = S_SYNC;
        else if (b == 0x55) st = S_PID;
        break;
      case S_SYNC:
        st = b == 0x55 ? S_PID : (b == 0x00 ? S_SYNC : S_BREAK);
        break;
      case S_PID:
        if (pid_of(b) != b) { st = S_BREAK; break; }
        pid = b;
        id = b & 0x3F;
        if (id == 0x18 && !LIN_QUIET) {   // LIN_QUIET: Mitschnitt "still", Panel antwortet nicht
          s_alive_ms = millis();
          uint8_t d[8];
          memset(d, 0xFF, 8);
          d[0] = want_ba() ? 0xFF : 0xFE;
          lin_answer(d, pid, true);
          st = S_BREAK;
        } else if (id == 0x3D && s_q_n && !LIN_QUIET) {
          lin_answer(s_q[s_q_head], pid, false);
          s_q_head = (s_q_head + 1) % 24;
          s_q_n--;
          st = S_BREAK;
        } else {
          n = 0;
          st = S_DATA;
        }
        break;
      case S_DATA:
        buf[n++] = b;
        if (n == 9) {
          st = S_BREAK;
          if (id == 0x3C && lin_sum(0, buf, 8) == buf[8]) {
            s_alive_ms = millis();
            handle_diag(buf);
          }
        }
        break;
    }
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Klimaanlage am CP Plus (heat_ext.h)
static const char *const AC_MODES[4] = {"Lüften", "Kühlen", "Heizen", "Auto"};
static const uint8_t AC_MODE_CODE[4] = {0x04, 0x05, 0x06, 0x07};
static const char *const AC_FANS[5] = {"Niedrig", "Mittel", "Hoch", "Nacht", "Auto"};
static const uint8_t AC_FAN_CODE[5] = {0x71, 0x72, 0x73, 0x74, 0x77};

static bool ac_get(TrumaHeatInfo &o) {
  if (!s_running || cpplus_is_combi()) return false;
  portENTER_CRITICAL(&s_mux);
  AcStatus a = s_ac_pending ? s_ac_cmd : s_ac;
  bool has = s_has_ac, dev = (s_dev_mask & 0x04) != 0, pending = s_ac_pending;
  uint32_t ms = s_ac_ms;
  portEXIT_CRITICAL(&s_mux);
  if (!has && !dev) return false;   // keine Klimaanlage am CP Plus angemeldet
  o = TrumaHeatInfo();
  o.key = CPPLUS_AC_KEY;
  o.source = "Truma Klima (CP Plus)";
  o.aircon = true;
  o.has_water = false;
  o.energy_style = HES_NONE;
  o.energy_writable = false;
  o.mode_count = 4;
  for (int i = 0; i < 4; i++) o.mode_names[i] = AC_MODES[i];
  o.fan_count = 5;
  for (int i = 0; i < 5; i++) o.fan_names[i] = AC_FANS[i];
  o.has = has;
  o.connected = has && millis() - ms < 60000;
  o.heat_on = a.mode != 0;
  for (int i = 0; i < 4; i++)
    if (a.mode == AC_MODE_CODE[i]) o.heat_mode = i;
  for (int i = 0; i < 5; i++)
    if (a.vent == AC_FAN_CODE[i]) o.fan = i;
  o.room_target = temp_of(a.target);
  o.room_actual = temp_of(a.cur);
  o.running = o.heat_on;
  o.busy = pending;
  o.age_s = has ? (int32_t)((millis() - ms) / 1000) : -1;
  o.status = has ? std::string("OK") : std::string(tr("Warte auf Status der Klimaanlage …"));
  return true;
}

static uint32_t ac_version() { return s_ver; }

static bool ac_prepare(AcStatus &a) {
  if (!s_has_ac) return false;
  a = s_ac_pending ? s_ac_cmd : s_ac;
  return true;
}

static void ac_set_heat(bool on, float t, uint8_t mode) {
  portENTER_CRITICAL(&s_mux);
  AcStatus a;
  if (ac_prepare(a)) {
    if (!on) {
      a.mode = 0;
      a.vent = 0x71;
    } else {
      a.mode = AC_MODE_CODE[mode < 4 ? mode : 1];
      if (a.mode == 0x07) a.vent = 0x77;                      // Auto braucht Luefter Auto
      else if (a.vent == 0x77 || a.vent < 0x71) a.vent = 0x71;
      float c = isnan(t) ? 22 : t < 16 ? 16 : t > 31 ? 31 : roundf(t);   // ganze Grad
      a.target = temp_code(c);
    }
    s_ac_cmd = a;
    s_ac_pending = true;
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

static void ac_set_fan(uint8_t idx) {
  portENTER_CRITICAL(&s_mux);
  AcStatus a;
  if (idx < 5 && ac_prepare(a)) {
    a.vent = AC_FAN_CODE[idx];
    // wie die Truma-App (nach havanti/esphome-truma): Luefter Auto = Auto-Modus; bei ausgeschalteter Anlage schaltet
    // eine Luefterstufe "Lueften" ein; im Auto-Modus wechselt eine feste Stufe auf "Kuehlen"
    if (a.vent == 0x77) a.mode = 0x07;
    else if (a.mode == 0) a.mode = 0x04;
    else if (a.mode == 0x07) a.mode = 0x05;
    if (!a.target) a.target = temp_code(22);
    s_ac_cmd = a;
    s_ac_pending = true;
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

// ---- Klimaautomatik des CP Plus als eigene Klima-Kachel (nur, wenn das CP Plus sie meldet)
static const char *const AA_MODES[1] = {"Auto"};
static bool aa_get(TrumaHeatInfo &o) {
  if (!s_running || cpplus_is_combi()) return false;
  portENTER_CRITICAL(&s_mux);
  bool has = s_has_aa, pending = s_aa_pending;
  AcAuto a = s_aa;
  uint16_t t = pending ? s_aa_cmd : a.target, last = s_aa_last;
  uint32_t ms = s_aa_ms;
  portEXIT_CRITICAL(&s_mux);
  if (!has) return false;
  o = TrumaHeatInfo();
  o.key = CPPLUS_ACC_KEY;
  o.source = "Truma Klimaautomatik (CP Plus)";
  o.aircon = true;
  o.has_water = false;
  o.energy_style = HES_NONE;
  o.energy_writable = false;
  o.mode_count = 1;
  o.mode_names[0] = AA_MODES[0];
  o.has = true;
  o.connected = millis() - ms < 60000;
  o.heat_on = t != 0;
  o.room_target = temp_of(t ? t : (last ? last : temp_code(22)));
  o.room_actual = temp_of(a.cur_room);
  o.running = o.heat_on;
  o.busy = pending;
  o.age_s = (int32_t)((millis() - ms) / 1000);
  o.status = "OK";
  return true;
}
static void aa_set_heat(bool on, float t, uint8_t) {
  float c = isnan(t) ? 22 : t < 18 ? 18 : t > 25 ? 25 : roundf(t);   // ganze Grad, sonst schaltet das CP Plus AUTO aus
  portENTER_CRITICAL(&s_mux);
  if (s_has_aa) {
    s_aa_cmd = on ? temp_code(c) : 0;
    s_aa_pending = true;
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}
static const HeatExt AA_EXT = {CPPLUS_ACC_KEY, "Truma", "LIN", aa_get, ac_version, aa_set_heat, nullptr, nullptr, nullptr,
                               nullptr};

#if !PANEL_SATELLITE   // Satelliten haben kein pt_ext (Punkte laufen dort ueber sat_proto)
// ---- Licht der Aventa als dimmbare Kachel: Stufe 1..5 = 20..100 %
static std::vector<SatPoint> light_points() {
  std::vector<SatPoint> r;
  if (!s_running || cpplus_is_combi()) return r;
  portENTER_CRITICAL(&s_mux);
  bool has = s_has_ac;
  AcStatus a = s_ac_pending ? s_ac_cmd : s_ac;
  uint32_t ms = s_ac_ms;
  uint8_t last = s_light_last;
  portEXIT_CRITICAL(&s_mux);
  if (!has) return r;
  int lvl = (a.light + AC_LIGHT_STEP / 2) / AC_LIGHT_STEP;
  if (lvl > 5) lvl = 5;
  SatPoint p;
  p.kind = SP_SWITCH;
  p.idx = 1;
  p.id = "switch1";
  p.name = "Aventa-Licht";
  p.cls = SC_BINARY;
  p.ok = millis() - ms < 60000;
  p.on = lvl > 0;
  p.value = lvl;
  p.bri = (int8_t)((lvl ? lvl : last) * 20);
  p.age_s = (int32_t)((millis() - ms) / 1000);
  r.push_back(p);
  return r;
}
static bool light_set(uint8_t lvl, std::string *err) {
  bool ok = false;
  portENTER_CRITICAL(&s_mux);
  AcStatus a;
  if (ac_prepare(a)) {
    if (lvl > 5) lvl = 5;
    if (lvl) s_light_last = lvl;
    a.light = lvl * AC_LIGHT_STEP;
    uint8_t v = a.vent;   // Befehl braucht eine gueltige Luefterstufe (aus: 0xFF)
    if (v < 0x71 || (v > 0x74 && v != 0x77)) a.vent = a.mode == 0x07 ? 0x77 : 0x71;
    if (!a.target) a.target = temp_code(22);
    s_ac_cmd = a;
    s_ac_pending = true;
    ok = true;
  }
  portEXIT_CRITICAL(&s_mux);
  if (!ok && err) *err = tr("Klimaanlage meldet sich nicht.");
  s_ver++;
  return ok;
}
static bool light_sw(uint8_t idx, bool on, std::string *err) {
  if (idx != 1) return false;
  return light_set(on ? s_light_last : 0, err);
}
static bool light_dim(uint8_t idx, int pct, std::string *err) {
  if (idx != 1) return false;
  int lvl = (pct + 10) / 20;
  return light_set((uint8_t)(lvl < 1 ? 1 : lvl > 5 ? 5 : lvl), err);
}
static const PtExt LIGHT_EXT = {"Aventa", "Truma Aventa (CP Plus)", light_points, ac_version, light_sw, light_dim};
#endif

static const HeatExt AC_EXT = {CPPLUS_AC_KEY, "Truma", "LIN", ac_get, ac_version, ac_set_heat, nullptr, nullptr, nullptr,
                               ac_set_fan};

// ---------------------------------------------------------------- oeffentliche API
bool cpplus_start(int uart, int rx, int tx, int en) {
  cpplus_stop();
  heat_ext_add(&AC_EXT);   // Klimaanlage erscheint nur, wenn das CP Plus eine meldet
  heat_ext_add(&AA_EXT);   // Klimaautomatik nur, wenn das CP Plus ihren Status schickt
#if !PANEL_SATELLITE
  pt_ext_add(&LIGHT_EXT);  // Aventa-Licht nur mit Klimaanlage
#endif
  LIN_UART = (uart_port_t)uart;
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
  if (uart_driver_install(LIN_UART, 512, 0, 0, nullptr, 0) != ESP_OK) {
    log_e("CP Plus: UART %d liess sich nicht einrichten", uart);
    return false;
  }
  if (uart_param_config(LIN_UART, &cfg) != ESP_OK ||
      uart_set_pin(LIN_UART, tx, rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    log_e("CP Plus: UART %d liess sich nicht einrichten", uart);
    uart_driver_delete(LIN_UART);
    return false;
  }
  if (rx >= 0) gpio_pullup_en((gpio_num_t)rx);   // offener Eingang: keine Stoerbytes (wie Combi direkt)
  s_pin_rx = rx;
  s_pin_tx = tx;
  s_pin_en = en;
  // Jedes Byte sofort weiterreichen – die Antwort muss kurz nach dem PID auf dem Bus liegen
  uart_set_rx_full_threshold(LIN_UART, 1);
  uart_set_rx_timeout(LIN_UART, 1);
  s_stop = false;
  s_running = true;
  xTaskCreatePinnedToCore(lin_task, "lin", 4096, nullptr, 18, &s_task, 0);
  s_ver++;
  log_i("CP Plus: LIN auf UART%d (RX %d, TX %d)", uart, rx, tx);
  return true;
}

void cpplus_stop() {
  if (!s_running) return;
  s_stop = true;
  for (int i = 0; i < 100 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  uart_driver_delete(LIN_UART);
  for (int p : {(int)s_pin_rx, (int)s_pin_tx, (int)s_pin_en})
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
  s_pin_rx = s_pin_tx = s_pin_en = -1;
  portENTER_CRITICAL(&s_mux);
  s_running = false;
  s_alive_ms = 0;
  s_was_alive = false;
  s_inited = false;
  s_dev_mask = 0;
  s_has_st = false;
  s_cmd_pending = false;
  s_cmd_sent_ms = 0;
  s_note[0] = 0;
  s_has_ac = false;
  s_ac_pending = false;
  s_has_tm = false;
  s_tm_pending = false;
  s_has_aa = false;
  s_aa_pending = false;
  portEXIT_CRITICAL(&s_mux);
  s_q_head = s_q_n = 0;
  s_rx_need = 0;
  s_ver++;
  log_i("CP Plus: LIN gestoppt");
}

uint32_t cpplus_version() { return s_ver + combi_version(); }

bool cpplus_lin_running() { return s_running && !cpplus_is_combi(); }

bool cpplus_get(TrumaHeatInfo &o) {
  if (cpplus_is_combi()) return combi_get(o);   // CP-Plus-Ersatz: Panel steuert die Combi direkt
  o = TrumaHeatInfo();
  o.key = TRUMA_HEAT_KEY_CPPLUS;
  o.source = "Truma CP Plus";
  o.mode_names[0] = "Eco";
  o.mode_names[1] = "Hoch";
  o.mode_names[2] = "Boost";
  o.mode_count = 3;
  o.water_boost = true;
  o.energy_writable = true;
  // Welche Combi am CP Plus haengt (Einstellung; ab Werk nicht angegeben = alle Energiearten zeigen, Issue #5)
  uint8_t cpv = lin_cfg().cpv;
  if (cpv) {
    o.has_el = cpv == 2 || cpv == 4;
    o.diesel = cpv >= 3;
  } else if (s_heater_type == 0x06) {
    // Nicht angegeben, aber der CP Plus meldet in der Geraeteliste eine Combi 6 D (Typ 0x06 laut havanti/esphome-truma,
    // GPL – nur nachgelesen): als Diesel behandeln (z. B. fuer das Entkoken). Gas-Heizungen melden 0x02/0x03.
    o.diesel = true;
  }
  uint32_t now = millis();
  portENTER_CRITICAL(&s_mux);
  HeaterStatus st = s_st;
  bool has = s_has_st, inited = s_inited, pending = s_cmd_pending || s_cmd_sent_ms;
  uint32_t st_ms = s_st_ms;
  uint16_t last_room = s_last_room_t;
  std::string note = s_note;
  portEXIT_CRITICAL(&s_mux);
  o.connected = s_alive_ms && now - s_alive_ms < 10000;
  o.has = has;
  if (has) {
    o.heat_on = st.room_t != 0 && st.mode != MODE_OFF;
    o.room_target = temp_of(st.room_t ? st.room_t : last_room);
    o.room_actual = temp_of(st.room_cur);
    o.heat_mode = st.mode == MODE_HIGH ? 1 : st.mode == MODE_BOOST ? 2 : 0;
    o.running = st.op >= 4;
    float wt = temp_of(st.water_t);
    o.water = isnan(wt) ? TW_OFF : wt < 50 ? TW_ECO : wt < 70 ? TW_HOT : TW_BOOST;
    o.water_actual = temp_of(st.water_cur);
    o.energy = st.mix_a <= 3 ? (TrumaEnergy)st.mix_a : TE_GAS;
    o.el_power = st.el_a;
    o.error = st.err_hi * 100 + st.err_lo;
    o.err_code = o.error;   // Klartext von der SD-Karte: Familie unbekannt, es gilt der Eintrag ohne Kennbuchstaben
    o.age_s = (now - st_ms) / 1000;
  }
  o.busy = pending;
  char b[64];
  if (!s_running) {
    o.status = lin_status();
    if (o.status.empty()) o.status = "LIN-Pins nicht eingestellt";
  }
  else if (!o.connected) o.status = "Keine Verbindung zum CP Plus (LIN)";
  else if (!inited) o.status = "Warte auf Anmeldung – am CP Plus „PR SET“ > Init ausführen";
  else if (!has) o.status = "Warte auf Status …";
  else if (!note.empty()) o.status = note;
  else if (pending) o.status = "Befehl wird übertragen …";
  else if (o.error) { snprintf(b, sizeof(b), tr("Störung, Code %d"), o.error); o.status = b; }
  else o.status = "OK";
  return true;
}

// Befehl auf Grundlage des letzten Status (oder eines noch nicht abgeholten Befehls) vorbereiten
static bool prepare(HeaterCmd &c) {
  if (!s_has_st) return false;
  if (!s_cmd_pending) {
    c.room_t = s_st.room_t; c.mode = s_st.mode; c.el_a = s_st.el_a; c.water_t = s_st.water_t; c.el_b = s_st.el_b;
    c.mix_a = s_st.mix_a; c.mix_b = s_st.mix_b;
  } else {
    c = s_cmd;
  }
  return true;
}

static void commit(const HeaterCmd &c) {
  s_cmd = c;
  s_cmd_pending = true;
  s_note[0] = 0;
}

void cpplus_set_heat(bool on, float target_c, uint8_t mode) {
  if (cpplus_is_combi()) return combi_set_heat(on, target_c, mode);
  portENTER_CRITICAL(&s_mux);
  HeaterCmd c;
  if (prepare(c)) {
    if (!on) {
      c.room_t = 0;
      c.mode = MODE_OFF;
    } else {
      float t = target_c < 5 ? 5 : target_c > 30 ? 30 : target_c;
      c.room_t = temp_code(t);
      c.mode = mode == 1 ? MODE_HIGH : mode == 2 ? MODE_BOOST : MODE_ECO;
      if (c.mix_a == TE_NONE) c.mix_a = c.mix_b = TE_GAS;
    }
    commit(c);
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

// Das CP Plus selbst kennt Lueften ueber den LIN-Bus der iNet Box nicht – nur die Combi direkt
void cpplus_set_vent(uint8_t level) {
  if (cpplus_is_combi()) combi_set_vent(level);
}

void cpplus_set_water(TrumaWater w) {
  if (cpplus_is_combi()) return combi_set_water(w);
  portENTER_CRITICAL(&s_mux);
  HeaterCmd c;
  if (prepare(c)) {
    c.water_t = w == TW_ECO ? temp_code(40) : w == TW_HOT ? temp_code(60) : w == TW_BOOST ? temp_code(200) : 0;
    if (w != TW_OFF && c.mix_a == TE_NONE) c.mix_a = c.mix_b = TE_GAS;
    commit(c);
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

void cpplus_set_energy(TrumaEnergy e, uint16_t p) {
  if (cpplus_is_combi()) return combi_set_energy(e, p);
  portENTER_CRITICAL(&s_mux);
  HeaterCmd c;
  if (prepare(c)) {
    if (e == TE_GAS || e == TE_NONE) {
      c.mix_a = c.mix_b = TE_GAS;
      c.el_a = c.el_b = 0;
    } else {
      c.mix_a = c.mix_b = e;
      c.el_a = c.el_b = p >= 1800 ? 1800 : 900;
    }
    commit(c);
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

// ---------------------------------------------------------------- Zeitschaltung
bool cpplus_timer_get(CpTimer &o) {
  o = CpTimer();
  if (cpplus_is_combi()) return false;
  portENTER_CRITICAL(&s_mux);
  TimerFrame t = s_tm_pending ? s_tm_cmd : s_tm;
  bool has = s_has_tm, busy = s_tm_pending;
  portEXIT_CRITICAL(&s_mux);
  if (!has) return false;
  o.known = true;
  o.busy = busy;
  o.active = t.active != 0;
  o.start_min = t.start_h * 60 + t.start_m;
  o.stop_min = t.stop_h * 60 + t.stop_m;
  uint16_t rt = u16(t.heat), md = u16(t.heat + 2), wt = u16(t.heat + 6);
  o.room_c = rt ? temp_of(rt) : NAN;
  o.mode = md == MODE_HIGH ? 1 : md == MODE_BOOST ? 2 : 0;
  float w = temp_of(wt);
  o.water = !wt ? TW_OFF : w < 50 ? TW_ECO : w < 100 ? TW_HOT : TW_BOOST;
  return true;
}

void cpplus_timer_set(const CpTimer &n) {
  if (cpplus_is_combi()) return;
  portENTER_CRITICAL(&s_mux);
  if (s_has_tm) {
    TimerFrame t = s_tm_pending ? s_tm_cmd : s_tm;
    t.active = n.active ? 1 : 0;
    if (n.active) {
      uint16_t s = n.start_min % 1440, e = n.stop_min % 1440;
      t.start_h = s / 60; t.start_m = s % 60; t.stop_h = e / 60; t.stop_m = e % 60;
      bool room = !isnan(n.room_c);
      put16(t.heat, room ? temp_code(n.room_c < 5 ? 5 : n.room_c > 30 ? 30 : n.room_c) : 0);
      put16(t.heat + 2, !room ? MODE_OFF : n.mode == 1 ? MODE_HIGH : n.mode == 2 ? MODE_BOOST : MODE_ECO);
      put16(t.heat + 6, n.water == TW_ECO ? temp_code(40) : n.water == TW_HOT ? temp_code(60) : n.water == TW_BOOST ? temp_code(200) : 0);
      if (t.heat[10] == TE_NONE) t.heat[10] = t.heat[11] = TE_GAS;   // Energie wie bisher, sonst Gas
    }
    s_tm_cmd = t;
    s_tm_pending = true;
  }
  portEXIT_CRITICAL(&s_mux);
  s_ver++;
}

void cpplus_sync_clock() {
  if (cpplus_is_combi()) return;   // die Combi hat keine Uhr
  if (s_cp_sw == 3) return;         // CP Plus C3 nimmt die Uhrzeit nie an (havanti)
  if (time(nullptr) > 1700000000) s_clock_pending = true;
  s_ver++;
}

#endif
