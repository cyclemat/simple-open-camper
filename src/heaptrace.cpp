// RAM-Spur, siehe heaptrace.h. Faengt die Speicherfunktionen des ESP-IDF per Linker-Umleitung (--wrap) ab und merkt
// sich jede Anforderung ab 256 Byte, die im internen RAM landet: Groesse, Startschritt, Task, Aufrufkette.
// Die Tabelle liegt im PSRAM; bis der PSRAM laeuft, nimmt eine kleine feste Tabelle (2,6 KB intern) die ersten
// Eintraege auf. Kleinere Anforderungen werden nur je Startschritt gezaehlt (Anzahl und Summe, ohne Freigaben).
#include "heaptrace.h"

#include <Arduino.h>

#if CONFIG_IDF_TARGET_ESP32S3 && defined(SOC_RAMSPUR)   // nur im Diagnose-Selbstbau (tools/pio_ota_name.py)
#include <esp_cpu_utils.h>
#include <esp_debug_helpers.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdarg.h>
#include <string.h>

namespace {
constexpr size_t MIN_SIZE = 256;
constexpr int MAX_REC = 900;
constexpr int EARLY = 56;
constexpr int MAX_STEP = 24;
constexpr int NPC = 6;
struct Rec {
  void *p;
  uint32_t size;
  uint32_t pc[NPC];
  const char *step;
  char task[10];
  bool freed;
};
Rec *s_rec = nullptr;
Rec s_early[EARLY];
int s_n = 0, s_cap = EARLY;
struct Small {
  const char *step;
  uint32_t n, bytes;
};
Small s_small[MAX_STEP];
int s_nsmall = 0;
uint32_t s_lost = 0, s_lost_bytes = 0;
const char *s_step = "bis start";
bool s_seen = false, s_busy = false;
portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
}   // namespace

extern "C" {
void *__real_heap_caps_malloc(size_t size, uint32_t caps);
void *__real_heap_caps_calloc(size_t n, size_t size, uint32_t caps);
void *__real_heap_caps_realloc(void *p, size_t size, uint32_t caps);
void *__real_heap_caps_aligned_alloc(size_t align, size_t size, uint32_t caps);
void *__real_heap_caps_malloc_default(size_t size);
void *__real_heap_caps_realloc_default(void *p, size_t size);
void __real_heap_caps_free(void *p);
}

namespace {
void note(void *p, size_t size) {
  s_seen = true;
  if (!p || !esp_ptr_internal(p) || xPortInIsrContext()) return;
  if (size < MIN_SIZE) {   // nur zaehlen
    portENTER_CRITICAL(&s_mux);
    int i = s_nsmall - 1;
    if (i < 0 || s_small[i].step != s_step) i = s_nsmall < MAX_STEP ? s_nsmall++ : -1;
    if (i >= 0) {
      s_small[i].step = s_step;
      s_small[i].n++;
      s_small[i].bytes += size;
    }
    portEXIT_CRITICAL(&s_mux);
    return;
  }
  if (!s_rec) s_rec = s_early;
  if (s_rec == s_early && s_n >= 4 && !s_busy) {   // fast voll: in den PSRAM umziehen, sobald es ihn gibt
    s_busy = true;
    Rec *big = (Rec *)__real_heap_caps_calloc(MAX_REC, sizeof(Rec), MALLOC_CAP_SPIRAM);
    if (big) {
      portENTER_CRITICAL(&s_mux);
      memcpy(big, s_early, sizeof(Rec) * s_n);
      s_rec = big;
      s_cap = MAX_REC;
      portEXIT_CRITICAL(&s_mux);
    }
    s_busy = false;
  }
  Rec r{};
  r.p = p;
  r.size = size;
  r.step = s_step;
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    const char *tn = pcTaskGetName(nullptr);
    if (tn) strlcpy(r.task, tn, sizeof(r.task));
  }
  esp_backtrace_frame_t f{};
  esp_backtrace_get_start(&f.pc, &f.sp, &f.next_pc);
  int k = 0;
  for (int i = 0; i < NPC + 2 && k < NPC; i++) {
    if (i >= 2) r.pc[k++] = esp_cpu_process_stack_pc(f.pc);   // die ersten beiden Rahmen sind diese Datei
    if (!esp_backtrace_get_next_frame(&f)) break;
  }
  portENTER_CRITICAL(&s_mux);
  if (s_n < s_cap) s_rec[s_n++] = r;
  else {
    s_lost++;
    s_lost_bytes += size;
  }
  portEXIT_CRITICAL(&s_mux);
}

void gone(void *p) {
  if (!p || !s_rec || !esp_ptr_internal(p)) return;
  portENTER_CRITICAL(&s_mux);
  for (int i = s_n - 1; i >= 0; i--)
    if (s_rec[i].p == p && !s_rec[i].freed) {
      s_rec[i].freed = true;
      break;
    }
  portEXIT_CRITICAL(&s_mux);
}
}   // namespace

extern "C" {
void *__wrap_heap_caps_malloc(size_t size, uint32_t caps) {
  void *p = __real_heap_caps_malloc(size, caps);
  note(p, size);
  return p;
}
void *__wrap_heap_caps_calloc(size_t n, size_t size, uint32_t caps) {
  void *p = __real_heap_caps_calloc(n, size, caps);
  note(p, n * size);
  return p;
}
void *__wrap_heap_caps_realloc(void *o, size_t size, uint32_t caps) {
  gone(o);
  void *p = __real_heap_caps_realloc(o, size, caps);
  note(p, size);
  return p;
}
void *__wrap_heap_caps_aligned_alloc(size_t align, size_t size, uint32_t caps) {
  void *p = __real_heap_caps_aligned_alloc(align, size, caps);
  note(p, size);
  return p;
}
void *__wrap_heap_caps_aligned_calloc(size_t align, size_t n, size_t size, uint32_t caps) {
  void *p = __real_heap_caps_aligned_alloc(align, n * size, caps);
  if (p) memset(p, 0, n * size);
  note(p, n * size);
  return p;
}
void *__wrap_heap_caps_malloc_default(size_t size) {
  void *p = __real_heap_caps_malloc_default(size);
  note(p, size);
  return p;
}
void *__wrap_heap_caps_realloc_default(void *o, size_t size) {
  gone(o);
  void *p = __real_heap_caps_realloc_default(o, size);
  note(p, size);
  return p;
}
// Wie das Original: die gewuenschten Speicherarten der Reihe nach versuchen
void *__wrap_heap_caps_malloc_prefer(size_t size, size_t num, ...) {
  va_list ap;
  va_start(ap, num);
  void *p = nullptr;
  while (num-- && !p) p = __real_heap_caps_malloc(size, va_arg(ap, uint32_t));
  va_end(ap);
  note(p, size);
  return p;
}
void *__wrap_heap_caps_calloc_prefer(size_t n, size_t size, size_t num, ...) {
  va_list ap;
  va_start(ap, num);
  void *p = nullptr;
  while (num-- && !p) p = __real_heap_caps_calloc(n, size, va_arg(ap, uint32_t));
  va_end(ap);
  note(p, n * size);
  return p;
}
void __wrap_heap_caps_free(void *p) {
  gone(p);
  __real_heap_caps_free(p);
}
}

// name = der Schritt, der gerade fertig ist -> alles Folgende gehoert zum naechsten ("nach <name>")
void heaptrace_step(const char *name) { s_step = name; }
bool heaptrace_active() { return s_seen; }

void heaptrace_print(bool all, void (*out)(const char *fmt, ...)) {
  if (!s_seen) {
    out("RAM-Spur ist in dieser Firmware nicht eingebaut (Selbstbau mit SOC_RAMSPUR=1).\n");
    return;
  }
  if (!s_rec) {
    out("RAM-Spur: noch nichts erfasst.\n");
    return;
  }
  int n = s_n;
  uint16_t *idx = (uint16_t *)__real_heap_caps_malloc(n * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
  if (!idx) return;
  int m = 0;
  uint32_t sum = 0;
  for (int i = 0; i < n; i++)
    if (all || !s_rec[i].freed) {
      idx[m++] = i;
      if (!s_rec[i].freed) sum += s_rec[i].size;
    }
  for (int i = 1; i < m; i++)   // nach Groesse, groesste zuerst
    for (int j = i; j > 0 && s_rec[idx[j]].size > s_rec[idx[j - 1]].size; j--) {
      uint16_t t = idx[j];
      idx[j] = idx[j - 1];
      idx[j - 1] = t;
    }
  out("RAM-Spur: %d Anforderungen ab %u Byte im internen RAM erfasst, noch belegt %u KB%s\n", n, (unsigned)MIN_SIZE,
      (unsigned)(sum / 1024), all ? " (Liste mit freigegebenen)" : "");
  if (s_lost) out("  Tabelle voll: %u weitere (%u KB) nicht erfasst\n", (unsigned)s_lost, (unsigned)(s_lost_bytes / 1024));
  for (int i = 0; i < m; i++) {
    const Rec &r = s_rec[idx[i]];
    out("SPUR %7u %c nach:%-12s %-9s", (unsigned)r.size, r.freed ? 'f' : ' ', r.step ? r.step : "",
        r.task[0] ? r.task : "-");
    for (int k = 0; k < NPC && r.pc[k]; k++) out(" %08x", (unsigned)r.pc[k]);
    out("\n");
    if ((i & 15) == 15) delay(15);   // serielle Ausgabe nicht ueberfahren
  }
  for (int i = 0; i < s_nsmall; i++)
    out("KLEIN nach:%-12s %5u Anforderungen unter %u Byte, zusammen %u KB (Freigaben nicht abgezogen)\n",
        s_small[i].step, (unsigned)s_small[i].n, (unsigned)MIN_SIZE, (unsigned)(s_small[i].bytes / 1024));
  __real_heap_caps_free(idx);
}

#else
void heaptrace_step(const char *) {}
bool heaptrace_active() { return false; }
void heaptrace_print(bool, void (*out)(const char *fmt, ...)) { out("RAM-Spur ist in dieser Firmware nicht eingebaut (nur ESP32-S3, Selbstbau mit SOC_RAMSPUR=1).\n"); }
#endif
