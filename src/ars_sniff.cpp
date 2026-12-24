// ArSilicii-Mitschnitt – siehe ars_sniff.h. BETA, an keinem Bus getestet.
//
// Zerlegen (im Bus-Task, je Byte): Die Schnittstelle liefert die Bytes in Schueben (nach etwa 2 Zeichen Pause). Ein
// neuer Rahmen beginnt, wenn ein Schub mit einer gueltigen LIN-Kennung (Paritaetsbits 6/7) anfaengt, wenn die
// bekannte Laenge eines CP5L24-Rahmens erreicht ist und eine bekannte Kennung folgt (78: 8 Byte, BA: 6, sonst 1), oder
// nach 16 Byte. So bleiben Kennung und Antwort zusammen, auch wenn der Elektroblock anders redet als bekannt.
// Gemeldet wird je erstem Byte nur, was sich aendert (roh: jeder Rahmen). Ausgabe (Hauptschleife) in Stuecken, damit
// Konsole und Debug-Log nichts verlieren.
#include "ars_sniff.h"
#if WITH_ARS_SNIFF
#include <Arduino.h>
#include <stdarg.h>
#include <string.h>
#include <string>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "dbglog.h"
#include "soc_version.h"

volatile bool g_ars_sniff = false;

namespace {
const int EV_N = 256;           // Rahmen, die auf die Ausgabe warten koennen
const int FL = 16;              // hoechstens so viele Bytes je Rahmen
const int MAX_PER_KEY = 12;     // je Schritt und Kennung hoechstens so viele Zeilen
const int MAX_LINES = 300;      // je Schritt insgesamt
const uint8_t SEQ[7] = {0x55, 0x78, 0x49, 0xBA, 0xA6, 0x8B, 0x64};

struct Ev {
  uint32_t ms;
  uint8_t len;
  uint8_t d[FL];
};
struct Rec {
  uint8_t last[256][FL], last_len[256];   // je erstem Byte der letzte Inhalt (0 = nie gesehen)
  uint32_t cnt[256];
  uint32_t lost;
  uint16_t head, tail;
  Ev ev[EV_N];
  // nur Hauptschleife (Ausgabe)
  uint8_t prev[256][FL], prev_len[256], shown[256], changed[256], noisy[256];
  uint16_t skipped[256];
};
Rec *s_r = nullptr;
portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
volatile bool s_raw = false;   // jeden Rahmen zeigen

// ---------------------------------------------------------------- Zerlegen (nur Bus-Task)
uint8_t s_fb[FL];
int s_fn = 0;
int64_t s_fus = 0;   // Zeit des letzten Schubs

bool pid_ok(uint8_t p) {
  uint8_t id = p & 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return p == (uint8_t)(id | (p0 << 6) | (p1 << 7));
}
bool known(uint8_t b) {
  for (uint8_t x : SEQ)
    if (x == b) return true;
  return false;
}
int known_len(uint8_t first) { return first == 0x78 ? 8 : first == 0xBA ? 6 : known(first) ? 1 : 0; }

void finish() {
  if (!s_fn) return;
  uint8_t k = s_fb[0];
  portENTER_CRITICAL(&s_mux);
  Rec *r = s_r;
  if (r) {
    memcpy(r->last[k], s_fb, s_fn);
    r->last_len[k] = (uint8_t)s_fn;
    r->cnt[k]++;
    uint16_t nh = (uint16_t)((r->head + 1) % EV_N);
    if (nh == r->tail) {
      r->lost++;
    } else {
      Ev &e = r->ev[r->head];
      e.ms = millis();
      e.len = (uint8_t)s_fn;
      memcpy(e.d, s_fb, s_fn);
      r->head = nh;
    }
  }
  portEXIT_CRITICAL(&s_mux);
  s_fn = 0;
}
}  // namespace

void ars_sniff_byte(uint8_t b, int64_t us) {
  if (!g_ars_sniff) {
    s_fn = 0;
    return;
  }
  bool new_burst = us - s_fus > 500;   // anderer Schub (alle Bytes eines Schubs haben dieselbe Zeit)
  s_fus = us;
  if (s_fn) {
    int kl = known_len(s_fb[0]);
    if ((new_burst && pid_ok(b)) || (kl && s_fn >= kl && known(b)) || s_fn >= FL) finish();
  }
  s_fb[s_fn++] = b;
}

// ---------------------------------------------------------------- Ausgabe und Assistent (Hauptschleife)
namespace {
struct Step {
  const char *de, *en;
  uint8_t tail_s;   // nach "1" noch so lange mitschneiden; 0 = Ruhe-Messung (15 s)
};
const Step STEPS[] = {
    {"Am Bedienteil nichts schalten (alles so lassen, wie es ist). Danach 15 s nichts anfassen.",
     "Don't switch anything on the control panel (leave everything as it is). Then don't touch anything for 15 s.", 0},
    {"Am Bedienteil das LICHT EINschalten.", "Switch the LIGHT ON at the control panel.", 5},
    {"LICHT wieder AUSschalten.", "Switch the LIGHT OFF again.", 5},
    {"AUSSENLICHT EINschalten (gibt es das nicht: 2).", "Switch the OUTSIDE LIGHT ON (if not available: 2).", 5},
    {"AUSSENLICHT wieder AUSschalten (sonst 2).", "Switch the OUTSIDE LIGHT OFF again (otherwise 2).", 5},
    {"WASSERPUMPE EINschalten.", "Switch the WATER PUMP ON.", 5},
    {"WASSERPUMPE wieder AUSschalten.", "Switch the WATER PUMP OFF again.", 5},
    {"Taste FUELLSTAND (Tanks) druecken und warten, bis die Anzeige wieder ausgeht.",
     "Press the LEVEL (tanks) button and wait until the display goes off again.", 12},
    {"Taste BATTERIE (Spannung) druecken.", "Press the BATTERY (voltage) button.", 8},
    {"LANDSTROM (230 V) einstecken bzw. einschalten (sonst 2).", "Plug in / switch on SHORE POWER (230 V) (otherwise 2).", 8},
    {"LANDSTROM wieder ausstecken bzw. ausschalten (sonst 2).", "Unplug / switch off SHORE POWER again (otherwise 2).", 8},
    {"ZUENDUNG einschalten bzw. Motor starten (sonst 2).", "Switch the IGNITION on / start the engine (otherwise 2).", 10},
    {"Zuendung bzw. Motor wieder AUS (sonst 2).", "Ignition / engine OFF again (otherwise 2).", 8},
    {"Bedienteil AUSschalten (Hauptschalter), 5 s warten, wieder EINschalten (ohne Hauptschalter: 2).",
     "Switch the control panel OFF (main switch), wait 5 s, switch it ON again (no main switch: 2).", 15},
};
const int N_STEPS = sizeof(STEPS) / sizeof(STEPS[0]);

enum { A_OFF, A_WAIT, A_TAIL, A_QUIET, A_FREE } s_as = A_OFF;
int s_step = 0;
uint32_t s_until = 0, s_t0 = 0, s_lost0 = 0;
std::string s_out;      // wartet auf die Ausgabe
size_t s_out_pos = 0;
uint32_t s_out_ms = 0;
std::string s_txt;      // Ergebnis des laufenden Schritts
int s_lines = 0, s_lines_cut = 0;

void outf(std::string &o, const char *fmt, ...) {
  char b[256];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  o += b;
}

// Bytes als Hex; geaenderte (gegen prev) in [ ]
std::string hex(const uint8_t *d, int n, const uint8_t *prev, int prev_n) {
  std::string s;
  char b[8];
  for (int i = 0; i < n; i++) {
    bool ch = prev && (i >= prev_n || prev[i] != d[i]);
    snprintf(b, sizeof(b), ch ? "[%02X]" : " %02X ", d[i]);
    s += b;
  }
  return s;
}

std::string tstr(uint32_t ms) {   // "+12,34 s"
  char b[16];
  snprintf(b, sizeof(b), "+%3u,%02u s", (unsigned)(ms / 1000), (unsigned)(ms % 1000 / 10));
  return b;
}

// Pruefsumme wie beim CP5L24 (XOR der Bytes nach der Kennung bzw. nach 78 c c = 0)?
const char *note_xor(const Ev &e) {
  int from = e.d[0] == 0x78 ? 3 : 1;
  if (e.len - from < 2) return "";
  uint8_t x = 0;
  for (int i = from; i < e.len; i++) x ^= e.d[i];
  return x == 0 ? "" : "  (XOR?)";
}

void ev_line(std::string &o, const Ev &e, bool capped) {
  if (!s_r || !e.len) return;
  uint8_t k = e.d[0];
  bool same = s_r->prev_len[k] == e.len && !memcmp(s_r->prev[k], e.d, e.len);
  if (same && !s_raw) return;   // nur Aenderungen
  if (!same) s_r->changed[k] = 1;
  if (capped && s_r->shown[k] >= MAX_PER_KEY) {
    s_r->skipped[k]++;
  } else if (capped && s_lines >= MAX_LINES) {
    s_lines_cut++;
  } else {
    if (!s_raw && s_r->shown[k] == 0 && s_r->prev_len[k]) {
      outf(o, "            %s  (vorher / before)\n", hex(s_r->prev[k], s_r->prev_len[k], nullptr, 0).c_str());
      s_lines++;
    }
    outf(o, "%s %s%s%s\n", tstr((int32_t)(e.ms - s_t0) > 0 ? e.ms - s_t0 : 0).c_str(),
         hex(e.d, e.len, s_raw ? nullptr : s_r->prev[k], s_r->prev_len[k]).c_str(), note_xor(e),
         s_r->noisy[k] ? "  (auch in Ruhe / also idle)" : "");
    s_lines++;
    s_r->shown[k]++;
  }
  memcpy(s_r->prev[k], e.d, e.len);
  s_r->prev_len[k] = e.len;
}

void drain(std::string &o, bool capped) {   // wartende Rahmen holen und als Zeilen anhaengen
  Ev buf[8];
  for (;;) {
    int n = 0;
    portENTER_CRITICAL(&s_mux);
    if (s_r)
      while (n < 8 && s_r->tail != s_r->head) {
        buf[n++] = s_r->ev[s_r->tail];
        s_r->tail = (uint16_t)((s_r->tail + 1) % EV_N);
      }
    portEXIT_CRITICAL(&s_mux);
    if (!n) return;
    for (int i = 0; i < n; i++) ev_line(o, buf[i], capped);
  }
}

uint32_t lost_now() {
  portENTER_CRITICAL(&s_mux);
  uint32_t l = s_r ? s_r->lost : 0;
  portEXIT_CRITICAL(&s_mux);
  return l;
}

void step_reset() {
  s_txt.clear();
  if (s_r) {
    memset(s_r->shown, 0, sizeof(s_r->shown));
    memset(s_r->skipped, 0, sizeof(s_r->skipped));
    memset(s_r->changed, 0, sizeof(s_r->changed));
  }
  s_lines = s_lines_cut = 0;
  s_t0 = millis();
  s_lost0 = lost_now();
}

void step_begin(int k) {
  s_step = k;
  drain(s_txt, true);   // Uebriges vom vorigen Schritt verwerfen (prev bleibt aktuell)
  step_reset();
  const Step &st = STEPS[k];   // Texte sind laenger als der Puffer von outf
  outf(s_out, "\n--- Schritt / Step %d/%d ---\n", k + 1, N_STEPS);
  s_out += std::string("  ") + st.de + "\n  " + st.en +
           "\n  -> 1 + Enter = erledigt/done, 2 = ueberspringen/skip, 3 = nochmal/repeat, 0 = Ende/quit\n";
}

void table(std::string &o) {   // Stand aller Rahmen (nach erstem Byte)
  if (!s_r) return;
  struct T {
    uint8_t last[256][FL], len[256];
    uint32_t cnt[256];
  };
  T *t = (T *)heap_caps_malloc(sizeof(T), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!t) t = (T *)heap_caps_malloc(sizeof(T), MALLOC_CAP_8BIT);
  if (!t) return;
  portENTER_CRITICAL(&s_mux);
  if (s_r) {
    memcpy(t->last, s_r->last, sizeof(t->last));
    memcpy(t->len, s_r->last_len, sizeof(t->len));
    memcpy(t->cnt, s_r->cnt, sizeof(t->cnt));
  } else {
    memset(t->len, 0, sizeof(t->len));
  }
  portEXIT_CRITICAL(&s_mux);
  int shown = 0;
  for (int k = 0; k < 256; k++) {
    if (!t->len[k]) continue;
    shown++;
    outf(o, "  %02X  %6u x  %s%s\n", k, (unsigned)t->cnt[k], hex(t->last[k], t->len[k], nullptr, 0).c_str(),
         s_r->noisy[k] ? "  (aendert sich in Ruhe / changes when idle)" : "");
  }
  if (!shown) o += "  (noch nichts empfangen / nothing received yet – Datenader, Masse, LIN-Modul und Baudrate pruefen)\n";
  heap_caps_free(t);
}

void step_end() {
  drain(s_txt, true);
  const Step &st = STEPS[s_step];
  if (st.tail_s == 0) {   // Ruhe-Messung: was sich ohne Bedienung aendert, gilt spaeter als "auch in Ruhe"
    if (s_r)
      for (int k = 0; k < 256; k++)
        if (s_r->changed[k]) s_r->noisy[k] = 1;
    outf(s_out, "\n=== Ergebnis / Result %d/%d: Ruhe / idle (15 s) ===\n", s_step + 1, N_STEPS);
    table(s_out);
    if (!s_txt.empty()) s_out += "Aenderungen in Ruhe / changes while idle:\n" + s_txt;
  } else {
    outf(s_out, "\n=== Ergebnis / Result %d/%d: ", s_step + 1, N_STEPS);
    s_out += std::string(st.de) + " ===\n";
    s_out += s_txt.empty() ? std::string("  keine Aenderung am Bus / no change on the bus\n") : s_txt;
    std::string ks;
    if (s_r)
      for (int k = 0; k < 256; k++)
        if (s_r->changed[k]) {
          char b[24];
          snprintf(b, sizeof(b), "%s%02X", ks.empty() ? "" : ", ", k);
          ks += b;
          if (s_r->skipped[k]) {
            snprintf(b, sizeof(b), " (+%u)", (unsigned)s_r->skipped[k]);
            ks += b;
          }
        }
    if (!ks.empty()) outf(s_out, "  Geaenderte Rahmen / changed frames: %s\n", ks.c_str());
  }
  if (s_lines_cut) outf(s_out, "  %d Zeilen ausgelassen / lines omitted\n", s_lines_cut);
  uint32_t lost = lost_now() - s_lost0;
  if (lost) outf(s_out, "  %u Rahmen verloren / frames lost\n", (unsigned)lost);
  s_txt.clear();
  s_txt.shrink_to_fit();
}

void stop(const char *why) {
  g_ars_sniff = false;
  s_as = A_OFF;
  portENTER_CRITICAL(&s_mux);
  Rec *r = s_r;
  s_r = nullptr;
  portEXIT_CRITICAL(&s_mux);
  if (r) heap_caps_free(r);
  s_txt.clear();
  s_txt.shrink_to_fit();
  if (why) outf(s_out, "%s\n", why);
}

bool start(bool assistant, const char *a) {
  if (!rs485_ars_running()) {
    log_printf("ArSilicii-Mitschnitt geht nur, wenn in der Weboberflaeche ein RS485-Anschluss im Modus \"ArSilicii\" "
               "eingeschaltet ist. / Only with an RS485 port in mode \"ArSilicii\".\n");
    return false;
  }
  if (s_as != A_OFF) stop(nullptr);
  Rec *r = (Rec *)heap_caps_calloc(1, sizeof(Rec), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!r) r = (Rec *)heap_caps_calloc(1, sizeof(Rec), MALLOC_CAP_8BIT);
  if (!r) {
    log_printf("ArSilicii-Mitschnitt: zu wenig Speicher\n");
    return false;
  }
  s_raw = !assistant && (strstr(a, "roh") || strstr(a, "raw"));
  portENTER_CRITICAL(&s_mux);
  s_r = r;
  portEXIT_CRITICAL(&s_mux);
  g_ars_sniff = true;
  outf(s_out, "\n##### ArSilicii-Mitschnitt%s / ArSilicii capture – Simple Open Camper %s #####\n",
       assistant ? "-Assistent" : s_raw ? " (roh)" : "", SOC_VERSION);
  outf(s_out, "Panel %s. Bitte ALLES ab dieser Zeile kopieren und einsenden (Wiki: E-Block ArSilicii).\n",
       rs485_ars_master() ? "ersetzt das Bedienteil (eigene Rahmen sind mit dabei) / replaces the control panel"
                          : "hoert nur mit / listens only");
  if (assistant) {
    step_begin(0);
    s_as = A_WAIT;
  } else {
    step_reset();
    s_as = A_FREE;
    s_out += s_raw ? "Jeder Rahmen erscheint (sehr viel!), Ende mit \"ars stop\". / Every frame (a lot!), end with \"ars stop\".\n"
                   : "Jede Aenderung erscheint sofort, Ende mit \"ars stop\". / Every change shows up live, end with \"ars stop\".\n";
  }
  return true;
}

void next_step() {
  if (s_step + 1 >= N_STEPS) {
    s_out += "\n##### Fertig / Done – danke! Bitte alles ab \"##### ArSilicii-Mitschnitt\" kopieren und einsenden. #####\n";
    stop(nullptr);
    return;
  }
  step_begin(s_step + 1);
  s_as = A_WAIT;
}

void flush_some() {
  if (s_out_pos >= s_out.size()) {
    if (!s_out.empty()) {
      s_out.clear();
      s_out.shrink_to_fit();
      s_out_pos = 0;
    }
    return;
  }
  // Debug-Log an: langsamer, sein Zwischenpuffer (1-2 KB) wird nur alle 250 ms geleert
  if (millis() - s_out_ms < (dbglog_on() ? 80u : 15u)) return;
  s_out_ms = millis();
  size_t k = s_out.size() - s_out_pos;
  if (k > 240) k = 240;
  log_printf("%.*s", (int)k, s_out.c_str() + s_out_pos);
  s_out_pos += k;
}
}  // namespace

void ars_sniff_cmd(const char *a) {
  while (*a == ' ') a++;
  if (!strncmp(a, "assist", 6)) {
    start(true, a);
  } else if (!strncmp(a, "mit", 3) || !strncmp(a, "cap", 3)) {
    start(false, a);
  } else if (!strcmp(a, "stop") || !strcmp(a, "aus")) {
    if (s_as == A_OFF) log_printf("ArSilicii-Mitschnitt laeuft nicht\n");
    else stop("##### ArSilicii-Mitschnitt beendet / stopped #####");
  } else if (!*a) {
    log_printf("ArSilicii-Mitschnitt: %s. Modus ArSilicii: %s%s\n",
               s_as == A_OFF ? "aus" : s_as == A_FREE ? "laeuft (frei)" : "Assistent laeuft",
               rs485_ars_running() ? "laeuft" : "aus", rs485_ars_master() ? " (Panel ist Master)" : "");
    if (s_r) {
      std::string o;
      table(o);
      s_out += o;
    }
    log_printf("Befehle: ars assistent, ars mitschnitt [roh], ars stop – Stand der Werte: rs485 – siehe Wiki "
               "E-Block ArSilicii\n");
  } else {
    log_printf("Unbekannt: \"ars %s\" – ars assistent, ars mitschnitt [roh], ars stop\n", a);
  }
}

bool ars_sniff_line(const char *l) {
  if (s_as == A_OFF || s_as == A_FREE || !l[0] || l[1] || l[0] < '0' || l[0] > '3') return false;
  if (s_as != A_WAIT) {
    s_out += "  bitte warten ... / please wait ...\n";
    return true;
  }
  const Step &st = STEPS[s_step];
  switch (l[0]) {
    case '1':
      if (st.tail_s == 0) {   // Ruhe-Messung: erst ab jetzt zaehlen
        drain(s_txt, true);
        step_reset();
        portENTER_CRITICAL(&s_mux);
        if (s_r) memset(s_r->cnt, 0, sizeof(s_r->cnt));
        portEXIT_CRITICAL(&s_mux);
        s_until = millis() + 15000;
        s_as = A_QUIET;
        s_out += "  Ruhe-Messung 15 s – bitte nichts anfassen / idle measurement 15 s – please don't touch anything\n";
      } else {
        s_until = millis() + st.tail_s * 1000u;
        s_as = A_TAIL;
        outf(s_out, "  noch %u s mitschneiden ... / recording %u s more ...\n", st.tail_s, st.tail_s);
      }
      break;
    case '2':
      outf(s_out, "  Schritt %d uebersprungen / skipped\n", s_step + 1);
      next_step();
      break;
    case '3':
      step_begin(s_step);
      break;
    default:
      stop("##### ArSilicii-Mitschnitt abgebrochen / aborted #####");
      break;
  }
  return true;
}

void ars_sniff_poll() {
  flush_some();
  if (s_as == A_OFF) return;
  if (!rs485_ars_running()) {   // Modus ausgeschaltet
    stop("##### ArSilicii-Mitschnitt beendet (Modus aus) / stopped (mode off) #####");
    return;
  }
  if (s_as == A_FREE) {
    if (s_out.size() - s_out_pos < 4096) {   // Ausgabe hinkt nicht beliebig hinterher
      drain(s_out, false);
    } else {   // sonst verwerfen, damit der Ring nicht volllaeuft
      drain(s_txt, true);
      s_txt.clear();
    }
    return;
  }
  drain(s_txt, true);   // laufend einsammeln, damit der Ring nicht volllaeuft
  if ((s_as == A_TAIL || s_as == A_QUIET) && (int32_t)(millis() - s_until) >= 0) {
    step_end();
    next_step();
  }
}
#endif
