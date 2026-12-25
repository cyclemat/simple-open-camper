#include "i18n.h"

#include <stdint.h>
#include <string.h>
#if __has_include("sdkconfig.h")
#include "sdkconfig.h"
#endif

#define I18N_STR2(x) #x
#define I18N_STR(x) I18N_STR2(x)

// ESP32-P4: Tabelle gepackt (tools/i18n_pack.py -> src/generated/i18n_pack_<sprache>.h), beim ersten tr() ins PSRAM
// entpackt (Entpacker tinfl im ROM). Spart ~75 KB Flash – die Sprachvarianten passten ab 0.2.61 nicht mehr in den
// 6-MB-Programmbereich und starteten nicht (schwarzer Bildschirm, Issue #40). Andere Chips: Zeiger-Tabelle wie bisher.
#define I18N_PF3(l) I18N_STR(../generated/i18n_pack_##l.h)
#define I18N_PF2(l) I18N_PF3(l)
#if defined(CONFIG_IDF_TARGET_ESP32P4) && __has_include(I18N_PF2(PANEL_LANG)) && __has_include("miniz.h")
#define I18N_PACKED 1
#else
#define I18N_PACKED 0
#endif

#if I18N_PACKED
#include I18N_PF2(PANEL_LANG)
#include <esp_heap_caps.h>
#include <esp_log.h>
#include "miniz.h"

static const char **s_tx = nullptr;   // PSRAM: Uebersetzung je Eintrag, Reihenfolge wie I18N_PACK_HASH
static bool s_tried = false;
static uint16_t s_alloc_fail = 0;      // PSRAM noch nicht im Heap (fruehe Aufrufe) -> spaeter erneut versuchen

static uint64_t fnv64(const char *s) {
  uint64_t h = 14695981039346656037ull;   // FNV-1a 64 Bit (gleich wie tools/i18n_pack.py)
  while (*s) h = (h ^ (unsigned char)*s++) * 1099511628211ull;
  return h;
}

static void build() {
  s_tried = true;
  if (!I18N_PACK_N) return;
  const uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
  char *buf = (char *)heap_caps_malloc(I18N_PACK_RAW, caps);
  const char **tx = (const char **)heap_caps_malloc(I18N_PACK_N * sizeof(char *), caps);
  tinfl_decompressor *d = (tinfl_decompressor *)heap_caps_malloc(sizeof(tinfl_decompressor), caps);
  if (!buf || !tx || !d) {
    heap_caps_free(buf);
    heap_caps_free(tx);
    heap_caps_free(d);
    if (++s_alloc_fail < 500) s_tried = false;   // naechster tr()-Aufruf versucht es erneut
    else ESP_LOGE("i18n", "kein PSRAM fuer die Uebersetzung - Oberflaeche bleibt deutsch");
    return;
  }
  bool ok = true;
  {
    tinfl_init(d);
    size_t in = sizeof(I18N_PACK_Z), out = I18N_PACK_RAW;
    tinfl_status st = tinfl_decompress(d, I18N_PACK_Z, &in, (mz_uint8 *)buf, (mz_uint8 *)buf, &out,
                                       TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    ok = st == TINFL_STATUS_DONE && out == I18N_PACK_RAW;
  }
  if (ok) {
    const char *p = buf, *end = buf + I18N_PACK_RAW;
    for (size_t i = 0; i < I18N_PACK_N; i++) {
      const char *z = p < end ? (const char *)memchr(p, 0, end - p) : nullptr;
      if (!z) { ok = false; break; }
      tx[i] = p;
      p = z + 1;
    }
  }
  heap_caps_free(d);
  if (!ok) {
    ESP_LOGE("i18n", "Uebersetzung nicht entpackt (PSRAM?) - Oberflaeche bleibt deutsch");
    heap_caps_free(buf);
    heap_caps_free(tx);
    return;
  }
  s_tx = tx;
}

// Uebersetzung oder nullptr
static const char *lookup(const char *de) {
  if (!s_tried) build();
  if (!s_tx) return nullptr;
  const uint64_t h = fnv64(de);
  size_t lo = 0, hi = I18N_PACK_N;
  while (lo < hi) {
    size_t m = (lo + hi) / 2;
    if (I18N_PACK_HASH[m] < h) lo = m + 1; else hi = m;
  }
  return lo < I18N_PACK_N && I18N_PACK_HASH[lo] == h ? s_tx[lo] : nullptr;
}

static bool have_table() {
  if (!s_tried) build();
  return s_tx != nullptr;
}

#else  // ------------------------------------------------------------------ Zeiger-Tabelle (alle anderen Chips)
#include <unordered_map>

struct TrEntry {
  const char *de, *tx;
};

// Tabelle der gewaehlten Sprache; Deutsch braucht keine
static const TrEntry TABLE[] = {
#if __has_include(I18N_STR(PANEL_LANG.h))
#include I18N_STR(PANEL_LANG.h)
#endif
    {nullptr, nullptr}};

namespace {
struct Hash {
  size_t operator()(const char *s) const {
    size_t h = 2166136261u;   // FNV-1a
    while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
    return h;
  }
};
struct Eq {
  bool operator()(const char *a, const char *b) const { return strcmp(a, b) == 0; }
};
}  // namespace

static std::unordered_map<const char *, const char *, Hash, Eq> *s_map = nullptr;

static void build() {
  s_map = new std::unordered_map<const char *, const char *, Hash, Eq>();
  for (const TrEntry *e = TABLE; e->de; e++)
    if (e->tx && e->tx[0]) (*s_map)[e->de] = e->tx;
}

static const char *lookup(const char *de) {
  if (!s_map) build();
  if (s_map->empty()) return nullptr;
  auto it = s_map->find(de);
  return it == s_map->end() ? nullptr : it->second;
}

static bool have_table() {
  if (!s_map) build();
  return !s_map->empty();
}
#endif

const char *tr(const char *de) {
  if (!de || !de[0]) return de;
  const char *t = lookup(de);
  return t ? t : de;
}

const char *i18n_lang() { return I18N_STR(PANEL_LANG); }

std::string tr_parts(const std::string &de) {
  if (!have_table() || de.empty()) return de;
  if (const char *whole = lookup(de.c_str())) return whole;
  // Trenner: Mittelpunkt mit Leerraum ("  ·  " bzw. " · ") und Komma mit Leerzeichen
  std::string out, part;
  size_t i = 0;
  auto flush = [&] {
    // Leerraum am Rand erhalten, nur den Kern nachschlagen
    size_t a = part.find_first_not_of(' '), b = part.find_last_not_of(' ');
    if (a == std::string::npos) { out += part; part.clear(); return; }
    std::string core = part.substr(a, b - a + 1);
    out += part.substr(0, a) + tr(core.c_str()) + part.substr(b + 1);
    part.clear();
  };
  while (i < de.size()) {
    if (de.compare(i, 2, "\xC2\xB7") == 0) { flush(); out += "\xC2\xB7"; i += 2; continue; }
    if (de.compare(i, 2, ", ") == 0) { flush(); out += ", "; i += 2; continue; }
    part += de[i++];
  }
  flush();
  return out;
}

std::string tr_lines(const char *de) {
  std::string out, line;
  for (const char *p = de;; p++) {
    if (*p == '\n' || !*p) {
      out += tr(line.c_str());
      if (!*p) break;
      out += '\n';
      line.clear();
    } else {
      line += *p;
    }
  }
  return out;
}
