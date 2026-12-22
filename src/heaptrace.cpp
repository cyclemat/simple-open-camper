// RAM-Spur, siehe heaptrace.h. Faengt die Speicherfunktionen des ESP-IDF per Linker-Umleitung (--wrap) ab und merkt
// sich - nur wenn fuer diesen Start eingeschaltet - jede Anforderung ab 256 Byte, die im internen RAM landet:
// Groesse, Startschritt, Task, Aufrufkette. Kleinere Anforderungen werden nur je Startschritt gezaehlt.
// Aus (Normalfall): die Umleitungen pruefen nur s_on und rufen das Original auf. Sie liegen im IRAM wie die
// Originale (HEAP_IRAM_ATTR); note/gone/find liegen im Flash und laufen nur bei eingeschalteter Spur.
#include "heaptrace.h"

#include <Arduino.h>

#if CONFIG_IDF_TARGET_ESP32S3 && defined(SOC_RAMSPUR)   // S3-Panels (tools/pio_ota_name.py)
#include <esp_app_desc.h>
#include <esp_attr.h>
#include <esp_cpu_utils.h>
#include <esp_debug_helpers.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <esp_private/cache_utils.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs.h>
#include <stdarg.h>
#include <string.h>

#define HT_COLD __attribute__((noinline, cold))   // nie in die IRAM-Umleitungen einbetten (Stack, IRAM)

namespace {
constexpr size_t MIN_SIZE = 256;
constexpr int MAX_REC = 900;
constexpr int MAX_STEP = 24;
constexpr int NPC = 6;
constexpr uint32_t REC_MS = 60000;   // neue Eintraege nur in den ersten 60 s nach dem Start
const char *NVS_NS = "ramspur";      // eigener Namensraum: nicht in der SD-Sicherung, ab Werk gar nicht vorhanden
const char *NVS_KEY = "on";
struct Rec {
  void *p;
  uint32_t size;
  uint32_t pc[NPC];
  const char *step;
  char task[10];
  bool freed;
};
struct Small {
  const char *step;
  uint32_t n, bytes;
};
struct Tab {   // liegt komplett im PSRAM, nur wenn die Spur fuer diesen Start eingeschaltet ist
  Rec rec[MAX_REC];
  Small small[MAX_STEP];
};
Tab *s_tab = nullptr;
volatile int s_n = 0;
int s_nsmall = 0;
uint32_t s_lost = 0, s_lost_bytes = 0;
const char *s_step = "bis start";
DRAM_ATTR volatile bool s_on = false;   // im DRAM: die IRAM-Umleitungen lesen es auch ohne Flash-Cache
bool s_frozen = false, s_nomem = false;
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
// Wie im Original von heap_caps_malloc_prefer: alle Versuche ausser dem letzten ohne Fehlschlag-Meldung
// (global in heap_caps_base.c, ohne oeffentlichen Header)
void *heap_caps_malloc_base(size_t size, uint32_t caps);
void *heap_caps_calloc_base(size_t n, size_t size, uint32_t caps);
}

namespace {
// Nur aufzeichnen, wenn eingeschaltet und nicht im Interrupt. Der Flash-Cache wird beim Flash-Schreiben auf den
// S3-Panels nicht abgeschaltet (Programm/Daten im PSRAM); spi_flash_cache_enabled ist nur eine zusaetzliche Bremse.
inline bool IRAM_ATTR want() { return s_on && !xPortInIsrContext() && spi_flash_cache_enabled(); }

HT_COLD void note(void *p, size_t size) {
  if (!p || s_frozen || !esp_ptr_internal(p)) return;
  if (size < MIN_SIZE) {   // nur zaehlen
    portENTER_CRITICAL(&s_mux);
    int i = s_nsmall - 1;
    if (i < 0 || s_tab->small[i].step != s_step) i = s_nsmall < MAX_STEP ? s_nsmall++ : -1;
    if (i >= 0) {
      s_tab->small[i].step = s_step;
      s_tab->small[i].n++;
      s_tab->small[i].bytes += size;
    }
    portEXIT_CRITICAL(&s_mux);
    return;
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
    if (i >= 2) r.pc[k++] = esp_cpu_process_stack_pc(f.pc);   // die ersten beiden Rahmen: note und die Umleitung
    if (!esp_backtrace_get_next_frame(&f)) break;
  }
  portENTER_CRITICAL(&s_mux);
  if (s_n < MAX_REC) {
    s_tab->rec[s_n] = r;
    s_n = s_n + 1;   // erst nach dem Eintrag sichtbar
  } else {
    s_lost++;
    s_lost_bytes += size;
  }
  portEXIT_CRITICAL(&s_mux);
}

// Letzter noch belegter Eintrag zu p (ohne Sperre suchen: Eintraege werden nur angehaengt, p nie geaendert)
HT_COLD int find(void *p) {
  if (!p || !esp_ptr_internal(p)) return -1;
  for (int i = s_n - 1; i >= 0; i--)
    if (s_tab->rec[i].p == p && !s_tab->rec[i].freed) return i;
  return -1;
}

// Eintrag i (zu p) als frei markieren - unter der Sperre noch einmal pruefen
HT_COLD void mark_freed(int i, void *p) {
  if (i < 0) return;
  portENTER_CRITICAL(&s_mux);
  if (s_tab->rec[i].p == p && !s_tab->rec[i].freed) s_tab->rec[i].freed = true;
  portEXIT_CRITICAL(&s_mux);
}

HT_COLD void gone(void *p) {
  // kleine Bloecke werden nicht erfasst -> gar nicht erst suchen (Abfrage ohne Sperre, Block ist noch belegt)
  if (!p || !esp_ptr_internal(p) || heap_caps_get_allocated_size(p) < MIN_SIZE) return;
  mark_freed(find(p), p);
}

HT_COLD void moved(int i, void *o, void *p, size_t size) {   // nach realloc: o -> p
  if (p && p == o) {   // an Ort und Stelle: nur die Groesse nachtragen
    if (i >= 0) {
      portENTER_CRITICAL(&s_mux);
      if (s_tab->rec[i].p == o && !s_tab->rec[i].freed) s_tab->rec[i].size = size;
      portEXIT_CRITICAL(&s_mux);
    } else {
      note(p, size);
    }
    return;
  }
  if (p || size == 0) {   // misslungen (p == nullptr, size > 0): der alte Block bleibt belegt
    mark_freed(i, o);
    note(p, size);
  }
}
}   // namespace

extern "C" {
void *IRAM_ATTR __wrap_heap_caps_malloc(size_t size, uint32_t caps) {
  void *p = __real_heap_caps_malloc(size, caps);
  if (want()) note(p, size);
  return p;
}
void *IRAM_ATTR __wrap_heap_caps_calloc(size_t n, size_t size, uint32_t caps) {
  void *p = __real_heap_caps_calloc(n, size, caps);
  if (want()) note(p, n * size);
  return p;
}
void *IRAM_ATTR __wrap_heap_caps_realloc(void *o, size_t size, uint32_t caps) {
  int i = want() ? find(o) : -1;
  void *p = __real_heap_caps_realloc(o, size, caps);
  if (want()) moved(i, o, p, size);
  return p;
}
void *IRAM_ATTR __wrap_heap_caps_aligned_alloc(size_t align, size_t size, uint32_t caps) {
  void *p = __real_heap_caps_aligned_alloc(align, size, caps);
  if (want()) note(p, size);
  return p;
}
// Wie das Original (heap_caps.c): Ueberlauf von n * size -> NULL, sonst ausrichten und nullen
void *IRAM_ATTR __wrap_heap_caps_aligned_calloc(size_t align, size_t n, size_t size, uint32_t caps) {
  size_t bytes;
  if (__builtin_mul_overflow(n, size, &bytes)) return nullptr;
  void *p = __real_heap_caps_aligned_alloc(align, bytes, caps);
  if (p) memset(p, 0, bytes);
  if (want()) note(p, bytes);
  return p;
}
void *IRAM_ATTR __wrap_heap_caps_malloc_default(size_t size) {
  void *p = __real_heap_caps_malloc_default(size);
  if (want()) note(p, size);
  return p;
}
void *IRAM_ATTR __wrap_heap_caps_realloc_default(void *o, size_t size) {
  int i = want() ? find(o) : -1;
  void *p = __real_heap_caps_realloc_default(o, size);
  if (want()) moved(i, o, p, size);
  return p;
}
// Wie das Original: die gewuenschten Speicherarten der Reihe nach versuchen, bei size 0 nur einmal; die
// Fehlschlag-Meldung (heap_caps_alloc_failed) kommt hoechstens einmal, mit dem letzten Versuch
void *IRAM_ATTR __wrap_heap_caps_malloc_prefer(size_t size, size_t num, ...) {
  va_list ap;
  va_start(ap, num);
  void *p = nullptr;
  while (num--) {
    uint32_t caps = va_arg(ap, uint32_t);
    p = num && size ? heap_caps_malloc_base(size, caps) : __real_heap_caps_malloc(size, caps);
    if (p || size == 0) break;
  }
  va_end(ap);
  if (want()) note(p, size);
  return p;
}
void *IRAM_ATTR __wrap_heap_caps_calloc_prefer(size_t n, size_t size, size_t num, ...) {
  va_list ap;
  va_start(ap, num);
  void *p = nullptr;
  while (num--) {
    uint32_t caps = va_arg(ap, uint32_t);
    p = num && size ? heap_caps_calloc_base(n, size, caps) : __real_heap_caps_calloc(n, size, caps);
    if (p || size == 0) break;
  }
  va_end(ap);
  if (want()) note(p, n * size);
  return p;
}
void IRAM_ATTR __wrap_heap_caps_free(void *p) {
  if (want()) gone(p);
  __real_heap_caps_free(p);
}
}

void heaptrace_begin() {
  nvs_handle_t h;
  uint8_t v = 0;
  if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return;   // Normalfall: Namensraum gibt es gar nicht
  bool armed = nvs_get_u8(h, NVS_KEY, &v) == ESP_OK && v;
  nvs_close(h);
  if (!armed) return;
  heaptrace_arm(false);   // nur EIN Start (stuerzt er ab, gibt es keine Startschleife)
  s_tab = (Tab *)__real_heap_caps_calloc(1, sizeof(Tab), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!s_tab) {
    s_nomem = true;
    log_w("RAM-Spur: kein PSRAM fuer die Tabelle - nicht aufgezeichnet");
    return;
  }
  __atomic_store_n(&s_on, true, __ATOMIC_RELEASE);   // s_tab ist vorher fertig
  log_w("RAM-Spur: dieser Start wird aufgezeichnet (ab setup(), Befehl ramspur)");
}

// name = der Schritt, der gerade fertig ist -> alles Folgende gehoert zum naechsten ("nach <name>")
void heaptrace_step(const char *name) {
  s_step = name;
  if (s_on && millis() >= REC_MS) s_frozen = true;   // danach nur noch Freigaben verfolgen
}

int heaptrace_arm(bool on) {
  nvs_handle_t h;
  if (!on) {   // nichts vorgemerkt -> nichts anlegen
    uint8_t v = 0;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return 1;
    bool armed = nvs_get_u8(h, NVS_KEY, &v) == ESP_OK;
    nvs_close(h);
    if (!armed) return 1;
  }
  if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return -1;
  esp_err_t e = on ? nvs_set_u8(h, NVS_KEY, 1) : nvs_erase_key(h, NVS_KEY);
  if (e == ESP_OK || e == ESP_ERR_NVS_NOT_FOUND) e = nvs_commit(h);
  nvs_close(h);
  return e == ESP_OK ? 1 : -1;
}

void heaptrace_print(bool all, void (*out)(const char *fmt, ...)) {
  if (!s_on) {
    nvs_handle_t h;
    uint8_t v = 0;
    bool armed = false;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
      armed = nvs_get_u8(h, NVS_KEY, &v) == ESP_OK && v;
      nvs_close(h);
    }
    if (s_nomem) out("RAM-Spur: beim letzten Start war kein PSRAM fuer die Tabelle frei - nicht aufgezeichnet.\n");
    if (armed)
      out("RAM-Spur: fuer den naechsten Start vorgemerkt - jetzt 'reboot', nach etwa 1 min 'ramspur' eingeben.\n");
    else
      out("RAM-Spur ist aus. Einschalten fuer einen Start: 'ramspur an', dann 'reboot', nach etwa 1 min 'ramspur'.\n");
    return;
  }
  portENTER_CRITICAL(&s_mux);
  int n = s_n;
  portEXIT_CRITICAL(&s_mux);
  uint16_t *idx = (uint16_t *)__real_heap_caps_malloc(n * sizeof(uint16_t) + 2, MALLOC_CAP_SPIRAM);
  if (!idx) return;
  int m = 0;
  uint32_t sum = 0;
  for (int i = 0; i < n; i++)
    if (all || !s_tab->rec[i].freed) {
      idx[m++] = i;
      if (!s_tab->rec[i].freed) sum += s_tab->rec[i].size;
    }
  for (int i = 1; i < m; i++)   // nach Groesse, groesste zuerst
    for (int j = i; j > 0 && s_tab->rec[idx[j]].size > s_tab->rec[idx[j - 1]].size; j--) {
      uint16_t t = idx[j];
      idx[j] = idx[j - 1];
      idx[j - 1] = t;
    }
  char elf[12] = "";
  esp_app_get_elf_sha256(elf, sizeof(elf));
  out("RAM-Spur %s (ELF %s): %d Anforderungen ab %u Byte im internen RAM erfasst (ab setup(), neue nur die ersten "
      "%u s), noch belegt %u KB%s\n",
      esp_app_get_description()->version, elf, n, (unsigned)MIN_SIZE, (unsigned)(REC_MS / 1000),
      (unsigned)(sum / 1024), all ? " (Liste mit freigegebenen)" : "");
  if (s_lost) out("  Tabelle voll: %u weitere (%u KB) nicht erfasst\n", (unsigned)s_lost, (unsigned)(s_lost_bytes / 1024));
  for (int i = 0; i < m; i++) {
    const Rec &r = s_tab->rec[idx[i]];
    out("SPUR %7u %c nach:%-12s %-9s", (unsigned)r.size, r.freed ? 'f' : ' ', r.step ? r.step : "",
        r.task[0] ? r.task : "-");
    for (int k = 0; k < NPC && r.pc[k]; k++) out(" %08x", (unsigned)r.pc[k]);
    out("\n");
    if ((i & 15) == 15) delay(15);   // serielle Ausgabe nicht ueberfahren
  }
  for (int i = 0; i < s_nsmall; i++)
    out("KLEIN nach:%-12s %5u Anforderungen unter %u Byte, zusammen %u KB (Freigaben nicht abgezogen)\n",
        s_tab->small[i].step, (unsigned)s_tab->small[i].n, (unsigned)MIN_SIZE, (unsigned)(s_tab->small[i].bytes / 1024));
  __real_heap_caps_free(idx);
}

#else
void heaptrace_begin() {}
void heaptrace_step(const char *) {}
int heaptrace_arm(bool) { return 0; }
void heaptrace_print(bool, void (*out)(const char *fmt, ...)) {
  out("RAM-Spur ist in dieser Firmware nicht eingebaut (nur Release-Firmwares der ESP32-S3-Panels).\n");
}
#endif
