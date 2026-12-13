// LIN-Mitschnitt – siehe lin_sniff.h. BETA, an keinem Bus getestet.
//
// Zerlegen (im LIN-Task, je Byte): Break (0x00) – 0x55 – PID – Daten – Pruefsumme. Die Laenge der Antwort steht nicht
// im Rahmen; ein Rahmen endet, wenn nach einer Pause > 3 ms ein Byte kommt, nach 9 Byte, oder wenn ein 0x00/0x55
// folgt und die Bytes davor eine gueltige Pruefsumme haben. Pruefsumme erweitert (LIN 2, mit PID) oder klassisch.
// Gemeldet wird nur, was sich aendert (je ID der letzte Inhalt), Diagnose-Rahmen 0x3C/0x3D immer.
// Ausgabe (Hauptschleife) in Stuecken, damit Konsole und Debug-Log nichts verlieren.
#include "lin_sniff.h"
#if WITH_LIN_SNIFF
#include <Arduino.h>
#include <stdarg.h>
#include <string.h>
#include <string>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "dbglog.h"
#include "truma_cpplus.h"
#include "soc_version.h"

volatile bool g_lin_sniff = false;
volatile bool g_lin_quiet = false;

namespace {
const int EV_N = 512;            // Rahmen, die auf die Ausgabe warten koennen
const uint8_t NAD_INET = 0x03;   // unsere "iNet Box"
const int MAX_PER_ID = 12;       // je Schritt und ID hoechstens so viele Zeilen
const int MAX_LINES = 300;       // je Schritt insgesamt

struct Ev {
  uint32_t ms;
  uint8_t id, len, fl;   // fl: 1 = Pruefsumme passt nicht, 2 = klassische Pruefsumme
  uint8_t d[9];
};
struct Rec {
  uint8_t last[64][8];
  uint8_t last_len[64];   // 0 = noch nie mit Antwort gesehen
  uint32_t cnt[64];       // Rahmen mit Antwort
  uint32_t nores[64];     // nur abgefragt (Kopf ohne Antwort)
  uint32_t lost;
  uint16_t head, tail;
  Ev ev[EV_N];
  // nur Hauptschleife (Ausgabe): Stand je ID wie zuletzt ausgegeben, Zeilen je Schritt
  uint8_t prev[64][8], prev_len[64], shown[64];
  uint16_t skipped[64];
};
Rec *s_r = nullptr;
portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
volatile bool s_all = false;   // auch iNet-Box-Gespraech zeigen

// ---------------------------------------------------------------- Zerlegen (nur LIN-Task)
enum { P_IDLE, P_SYNC, P_PID, P_DATA } s_ps = P_IDLE;
uint8_t s_pid = 0, s_buf[9];
int s_n = 0;
int64_t s_last_us = 0;

bool pid_ok(uint8_t p) {
  uint8_t id = p & 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return p == (uint8_t)(id | (p0 << 6) | (p1 << 7));
}

uint8_t lin_sum(unsigned s, const uint8_t *d, int n) {
  for (int i = 0; i < n; i++) {
    s += d[i];
    if (s >= 256) s -= 255;
  }
  return (uint8_t)~s;
}

// Pruefsumme fuer len Datenbytes (s_buf[len] = Pruefsumme): 0 falsch, 1 erweitert, 2 klassisch
int chk_kind(int len) {
  if (len < 1 || len > 8 || len >= s_n) return 0;
  if (lin_sum(s_pid, s_buf, len) == s_buf[len]) return 1;
  if (lin_sum(0, s_buf, len) == s_buf[len]) return 2;
  return 0;
}

void finish() {
  uint8_t id = s_pid & 0x3F;
  Ev e = {};
  e.ms = millis();
  e.id = id;
  if (s_n == 0) {   // Kopf ohne Antwort: nur zaehlen
    portENTER_CRITICAL(&s_mux);
    if (s_r) s_r->nores[id]++;
    portEXIT_CRITICAL(&s_mux);
    return;
  }
  int len = 0, k = 0;
  for (int l = s_n - 1; l >= 1 && !k; l--) {   // laengste gueltige Laenge
    k = chk_kind(l);
    if (k) len = l;
  }
  if (!k) {   // nichts passt: alles roh zeigen
    len = s_n > 8 ? 8 : s_n;
    e.fl = 1;
  } else if (k == 2 && id != 0x3C && id != 0x3D) {
    e.fl = 2;
  }
  e.len = (uint8_t)len;
  memcpy(e.d, s_buf, len);
  bool diag = id == 0x3C || id == 0x3D;
  bool known = (id == 0x18) || (diag && e.d[0] == NAD_INET);   // iNet-Box-Gespraech (kennen wir)
  portENTER_CRITICAL(&s_mux);
  Rec *r = s_r;
  if (r) {
    r->cnt[id]++;
    bool changed = r->last_len[id] != len || memcmp(r->last[id], e.d, len) != 0;
    memcpy(r->last[id], e.d, len);
    r->last_len[id] = (uint8_t)len;
    if ((diag || changed) && (!known || s_all)) {
      uint16_t nh = (uint16_t)((r->head + 1) % EV_N);
      if (nh == r->tail) r->lost++;
      else {
        r->ev[r->head] = e;
        r->head = nh;
      }
    }
  }
  portEXIT_CRITICAL(&s_mux);
}
}  // namespace

void lin_sniff_byte(uint8_t b, int64_t us) {
  int64_t gap = us - s_last_us;
  s_last_us = us;
  if (s_ps == P_DATA) {
    bool end = s_n >= 9 || (s_n > 0 && gap > 3000) || (s_n == 0 && gap > 6000) ||
               ((b == 0x00 || b == 0x55) && gap > 900 && s_n >= 2 && chk_kind(s_n - 1));
    if (end) {
      finish();
      s_ps = P_IDLE;
    }
  }
  switch (s_ps) {
    case P_IDLE:
      if (b == 0x00) s_ps = P_SYNC;
      else if (b == 0x55 && gap > 900) s_ps = P_PID;   // Break nicht im Empfang gelandet
      break;
    case P_SYNC:
      s_ps = b == 0x55 ? P_PID : (b == 0x00 ? P_SYNC : P_IDLE);
      break;
    case P_PID:
      if (pid_ok(b)) {
        s_pid = b;
        s_n = 0;
        s_ps = P_DATA;
      } else {
        s_ps = b == 0x00 ? P_SYNC : P_IDLE;
      }
      break;
    case P_DATA:
      s_buf[s_n++] = b;
      break;
  }
}

// ---------------------------------------------------------------- Ausgabe und Assistent (Hauptschleife)
namespace {
struct Step {
  const char *de, *en;
  uint8_t tail_s;   // nach "1" noch so lange mitschneiden; 0 = Ruhe-Messung (15 s)
};
// Einstellungen am CP Plus laut Truma-Anleitung (Klimaanlage: OFF/VENT/COOL/HOT/AUTO, Luefter LOW/MID/HIGH/NIGHT/AUTO)
const Step STEPS[] = {
    {"Am CP Plus die Klimaanlage AUSSCHALTEN (OFF). Heizung so lassen, wie sie ist. Danach 15 s nichts anfassen.",
     "Switch the air conditioner OFF on the CP Plus. Leave the heater as it is. Then don't touch anything for 15 s.", 0},
    {"Klimaanlage EINSCHALTEN, Betriebsart LUEFTEN (VENT).", "Switch the air conditioner ON, mode VENT.", 5},
    {"Luefter auf LOW (niedrig).", "Fan to LOW.", 5},
    {"Luefter auf MID (mittel).", "Fan to MID.", 5},
    {"Luefter auf HIGH (hoch).", "Fan to HIGH.", 5},
    {"Luefter auf NIGHT (Nacht) – gibt es das nicht: 2.", "Fan to NIGHT – if not available: 2.", 5},
    {"Betriebsart KUEHLEN (COOL).", "Mode COOL.", 5},
    {"Solltemperatur auf 20 °C.", "Target temperature to 20 °C.", 5},
    {"Solltemperatur auf 21 °C (ein Schritt hoeher).", "Target temperature to 21 °C (one step up).", 5},
    {"Solltemperatur auf 26 °C.", "Target temperature to 26 °C.", 5},
    {"Luefter auf AUTO.", "Fan to AUTO.", 5},
    {"Mit der FERNBEDIENUNG der Aventa (nicht am CP Plus!) die Solltemperatur um 1 °C aendern – ohne Fernbedienung: 2.",
     "With the Aventa's REMOTE CONTROL (not the CP Plus!) change the target by 1 °C – no remote: 2.", 8},
    {"Betriebsart HEIZEN (HOT).", "Mode HOT.", 5},
    {"Betriebsart AUTO.", "Mode AUTO.", 5},
    {"Licht der Aventa EIN (falls sie Licht hat, sonst 2).", "Aventa light ON (if it has one, otherwise 2).", 5},
    {"Licht eine Stufe HELLER.", "Light one step BRIGHTER.", 5},
    {"Licht AUS.", "Light OFF.", 5},
    {"Klimaanlage AUSSCHALTEN (OFF).", "Switch the air conditioner OFF.", 5},
    {"Nur mit Klimaautomatik (Servicemenue des CP Plus: ACC = ON): AUTO (Heizen + Kuehlen) mit 22 °C einschalten. "
     "Sonst 2.",
     "Only with automatic climate control (CP Plus service menu: ACC = ON): switch on AUTO (heating + cooling) at "
     "22 °C. Otherwise 2.",
     5},
    {"Klimaautomatik wieder AUS (sonst 2).", "Automatic climate control OFF again (otherwise 2).", 5},
    {"Nur wenn das Panel dabei an bleibt (eigene Stromversorgung): CP Plus kurz STROMLOS machen und wieder einschalten, "
     "warten bis es normal anzeigt. Sonst 2.",
     "Only if the panel stays on (own power supply): briefly POWER OFF the CP Plus and on again, wait until it shows "
     "normally. Otherwise 2.",
     15},
};
const int N_STEPS = sizeof(STEPS) / sizeof(STEPS[0]);

enum { A_OFF, A_WAIT, A_TAIL, A_QUIET, A_FREE } s_as = A_OFF;
int s_step = 0;
uint32_t s_until = 0, s_t0 = 0, s_lost0 = 0;
std::string s_out;      // wartet auf die Ausgabe
size_t s_out_pos = 0;
uint32_t s_out_ms = 0;
std::string s_txt;      // Ergebnis des laufenden Schritts
uint64_t s_changed = 0, s_noisy = 0;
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

void ev_line(std::string &o, const Ev &e, bool capped) {
  if (!s_r) return;
  uint8_t id = e.id;
  bool diag = id == 0x3C || id == 0x3D;
  if (!diag) {
    s_changed |= 1ull << id;
    if (capped && s_r->shown[id] >= MAX_PER_ID) {
      s_r->skipped[id]++;
      memcpy(s_r->prev[id], e.d, 8);
      s_r->prev_len[id] = e.len;
      return;
    }
  }
  if (capped && s_lines >= MAX_LINES) {
    s_lines_cut++;
    if (!diag) {
      memcpy(s_r->prev[id], e.d, 8);
      s_r->prev_len[id] = e.len;
    }
    return;
  }
  if (!diag && s_r->shown[id] == 0 && s_r->prev_len[id]) {
    outf(o, "            ID %02X %s  (vorher / before)\n", id, hex(s_r->prev[id], s_r->prev_len[id], nullptr, 0).c_str());
    s_lines++;
  }
  const char *note = diag ? "  (Diagnose)" : (s_noisy >> id) & 1 ? "  (auch in Ruhe / also idle)" : "";
  outf(o, "%s ID %02X %s%s%s%s\n", tstr((int32_t)(e.ms - s_t0) > 0 ? e.ms - s_t0 : 0).c_str(), id,
       hex(e.d, e.len, diag ? nullptr : s_r->prev[id], s_r->prev_len[id]).c_str(), note,
       e.fl & 1 ? "  (Pruefsumme? / checksum?)" : "", e.fl & 2 ? "  (klassisch / classic)" : "");
  s_lines++;
  if (!diag) {
    s_r->shown[id]++;
    memcpy(s_r->prev[id], e.d, 8);
    s_r->prev_len[id] = e.len;
  }
}

void drain(std::string &o, bool capped) {   // wartende Rahmen holen und als Zeilen anhaengen
  Ev buf[16];
  for (;;) {
    int n = 0;
    portENTER_CRITICAL(&s_mux);
    if (s_r)
      while (n < 16 && s_r->tail != s_r->head) {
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
  }
  s_changed = 0;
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

void table(std::string &o) {   // Stand aller Rahmen-IDs
  Rec *r = s_r;
  if (!r) return;
  struct T {
    uint8_t last[64][8], len[64];
    uint32_t cnt[64], nores[64];
  };
  T *t = (T *)heap_caps_malloc(sizeof(T), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!t) t = (T *)heap_caps_malloc(sizeof(T), MALLOC_CAP_8BIT);
  if (!t) return;
  portENTER_CRITICAL(&s_mux);
  memcpy(t->last, r->last, sizeof(t->last));
  memcpy(t->len, r->last_len, sizeof(t->len));
  memcpy(t->cnt, r->cnt, sizeof(t->cnt));
  memcpy(t->nores, r->nores, sizeof(t->nores));
  portEXIT_CRITICAL(&s_mux);
  auto &last = t->last;
  auto &len = t->len;
  auto &cnt = t->cnt;
  auto &nores = t->nores;
  int shown = 0;
  for (int id = 0; id < 64; id++) {
    if (!cnt[id] && !nores[id]) continue;
    shown++;
    outf(o, "  ID %02X  %5u x mit Antwort / answered, %5u x ohne / unanswered  %s%s\n", id, (unsigned)cnt[id],
         (unsigned)nores[id], len[id] ? hex(last[id], len[id], nullptr, 0).c_str() : "",
         (s_noisy >> id) & 1 ? "  (aendert sich in Ruhe / changes when idle)" : "");
  }
  if (!shown) o += "  (noch nichts empfangen / nothing received yet – LIN-Kabel und Pins pruefen)\n";
  heap_caps_free(t);
}

void step_end() {
  drain(s_txt, true);
  const Step &st = STEPS[s_step];
  if (st.tail_s == 0) {   // Ruhe-Messung: was sich ohne Bedienung aendert, gilt spaeter als "auch in Ruhe"
    for (int id = 0; id < 64; id++)
      if (id != 0x3C && id != 0x3D && ((s_changed >> id) & 1)) s_noisy |= 1ull << id;
    outf(s_out, "\n=== Ergebnis / Result %d/%d: Ruhe / idle (15 s) ===\n", s_step + 1, N_STEPS);
    table(s_out);
    if (!s_txt.empty()) s_out += "Aenderungen in Ruhe / changes while idle:\n" + s_txt;
  } else {
    outf(s_out, "\n=== Ergebnis / Result %d/%d: ", s_step + 1, N_STEPS);
    s_out += std::string(st.de) + " ===\n";
    s_out += s_txt.empty() ? std::string("  keine Aenderung am Bus / no change on the bus\n") : s_txt;
    std::string ids;
    for (int id = 0; id < 64; id++)
      if ((s_changed >> id) & 1) {
        char b[24];
        snprintf(b, sizeof(b), "%s%02X", ids.empty() ? "" : ", ", id);
        ids += b;
        if (s_r && s_r->skipped[id]) {
          snprintf(b, sizeof(b), " (+%u)", (unsigned)s_r->skipped[id]);
          ids += b;
        }
      }
    if (!ids.empty()) outf(s_out, "  Geaenderte IDs / changed IDs: %s\n", ids.c_str());
  }
  if (s_lines_cut) outf(s_out, "  %d Zeilen ausgelassen / lines omitted\n", s_lines_cut);
  uint32_t lost = lost_now() - s_lost0;
  if (lost) outf(s_out, "  %u Rahmen verloren / frames lost – Schritt kuerzer halten\n", (unsigned)lost);
  s_txt.clear();
  s_txt.shrink_to_fit();
}

void stop(const char *why) {
  g_lin_sniff = false;
  g_lin_quiet = false;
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
  if (!cpplus_lin_running()) {
    log_printf("LIN-Mitschnitt geht nur, wenn in der Weboberflaeche Heizung -> LIN \"Truma CP Plus\" eingestellt ist "
               "und die Schnittstelle laeuft. / Only with \"Truma CP Plus\" set up on the LIN bus.\n");
    return false;
  }
  if (s_as != A_OFF) stop(nullptr);
  Rec *r = (Rec *)heap_caps_calloc(1, sizeof(Rec), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!r) r = (Rec *)heap_caps_calloc(1, sizeof(Rec), MALLOC_CAP_8BIT);
  if (!r) {
    log_printf("LIN-Mitschnitt: zu wenig Speicher\n");
    return false;
  }
  s_all = strstr(a, "alles") || strstr(a, "all");
  bool quiet = strstr(a, "still") || strstr(a, "quiet");
  s_noisy = 0;
  portENTER_CRITICAL(&s_mux);
  s_r = r;
  portEXIT_CRITICAL(&s_mux);
  g_lin_quiet = quiet;
  g_lin_sniff = true;
  outf(s_out, "\n##### LIN-Mitschnitt%s / LIN capture – Simple Open Camper %s #####\n",
       assistant ? "-Assistent" : "", SOC_VERSION);
  outf(s_out, "Panel %s / panel %s. Bitte ALLES ab dieser Zeile kopieren und einsenden (Wiki: Truma-LIN-Mitschnitt).\n",
       quiet ? "antwortet NICHT (still)" : "antwortet als iNet Box", quiet ? "silent" : "answers as iNet Box");
  if (assistant) {
    step_begin(0);
    s_as = A_WAIT;
  } else {
    step_reset();
    s_as = A_FREE;
    s_out += "Jede Aenderung erscheint sofort, Ende mit \"lin stop\". / Every change shows up live, end with \"lin stop\".\n";
  }
  return true;
}

void next_step() {
  if (s_step + 1 >= N_STEPS) {
    s_out += "\n##### Fertig / Done – danke! Bitte alles ab \"##### LIN-Mitschnitt\" kopieren und einsenden. #####\n";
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

void lin_sniff_cmd(const char *a) {
  while (*a == ' ') a++;
  if (!strncmp(a, "assist", 6)) {
    start(true, a);
  } else if (!strncmp(a, "mit", 3) || !strncmp(a, "cap", 3)) {
    start(false, a);
  } else if (!strcmp(a, "stop") || !strcmp(a, "aus")) {
    if (s_as == A_OFF) log_printf("LIN-Mitschnitt laeuft nicht\n");
    else stop("##### LIN-Mitschnitt beendet / stopped #####");
  } else if (!*a) {
    log_printf("LIN-Mitschnitt: %s%s. CP Plus am LIN: %s\n",
               s_as == A_OFF ? "aus" : s_as == A_FREE ? "laeuft (frei)" : "Assistent laeuft",
               g_lin_quiet ? ", Panel still" : "", cpplus_lin_running() ? "ja" : "nein");
    if (s_r) {
      std::string o;
      table(o);
      s_out += o;
    }
    log_printf("Befehle: lin assistent [still] [alles], lin mitschnitt [still] [alles], lin stop – siehe Wiki "
               "Truma-LIN-Mitschnitt\n");
  } else {
    log_printf("Unbekannt: \"lin %s\" – lin assistent, lin mitschnitt, lin stop\n", a);
  }
}

bool lin_sniff_line(const char *l) {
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
        if (s_r) {
          memset(s_r->cnt, 0, sizeof(s_r->cnt));
          memset(s_r->nores, 0, sizeof(s_r->nores));
        }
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
      stop("##### LIN-Mitschnitt abgebrochen / aborted #####");
      break;
  }
  return true;
}

void lin_sniff_poll() {
  flush_some();
  if (s_as == A_OFF) return;
  if (s_as == A_FREE) {
    if (s_out.size() - s_out_pos < 4096) drain(s_out, false);   // Ausgabe hinkt nicht beliebig hinterher
    return;
  }
  drain(s_txt, true);   // laufend einsammeln, damit der Ring nicht volllaeuft
  if ((s_as == A_TAIL || s_as == A_QUIET) && (int32_t)(millis() - s_until) >= 0) {
    step_end();
    next_step();
  }
}
#endif
