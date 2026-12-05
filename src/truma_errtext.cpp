// Klartext zu Truma-Fehlernummern von der SD-Karte – siehe truma_errtext.h. Beta: an keinem Panel getestet.
#include "truma_errtext.h"
#if TRUMA_ERRTEXT_ON
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <mutex>
#include "esp_heap_caps.h"
#include "i18n/i18n.h"
#include "sdcard.h"

namespace {

std::mutex s_mtx;
uint32_t s_next = 0, s_want = 0, s_done = 0;   // Auftragsnummern: zuletzt vergeben, gewuenscht, erledigt
int s_code = 0;
std::string s_fam;
bool s_running = false;
TrumaErrText s_res;
bool s_example_checked = false;

const size_t LINE_BUF = 4096;

std::string path_of(const char *lang) { return std::string(SD_DIR) + "/truma-fehler-" + lang + ".txt"; }

// erste vorhandene Datei: eingestellte Sprache, dann Englisch, dann Deutsch
std::string pick_file() {
  const char *langs[3] = {i18n_lang(), "en", "de"};
  for (const char *l : langs) {
    std::string p = path_of(l);
    if (fs_exists(p)) return p;
  }
  return "";
}

std::string unescape(const char *s, size_t n) {
  std::string o;
  o.reserve(n);
  for (size_t i = 0; i < n; i++) {
    if (s[i] == '\\' && i + 1 < n && s[i + 1] == 'n') {
      o += '\n';
      i++;
    } else if (s[i] != '\r' && s[i] != '\n') {
      o += s[i];
    }
  }
  while (!o.empty() && (o.back() == ' ' || o.back() == '\n')) o.pop_back();
  return o;
}

// Zeile "Schluessel|Art|Bedeutung|Was tun|Service|Hinweise" in die Felder zerlegen
void parse(const std::string &line, TrumaErrText &r) {
  std::string f[6];
  size_t start = 0;
  for (int i = 0; i < 6; i++) {
    size_t bar = i < 5 ? line.find('|', start) : std::string::npos;
    size_t end = bar == std::string::npos ? line.size() : bar;
    if (start <= line.size()) f[i] = unescape(line.c_str() + start, end - start);
    if (bar == std::string::npos) break;
    start = bar + 1;
  }
  r.sev = f[1];
  r.user = f[2];
  r.todo = f[3];
  r.service = f[4];
  r.shints = f[5];
  r.state = r.user.empty() && r.todo.empty() && r.service.empty() && r.shints.empty() ? TET_EMPTY : TET_FOUND;
}

// ---------------------------------------------------------------- Index auf der SD-Karte
// <datei>.idx: Kopf (Kennung, Groesse und Zeitstempel der Textdatei, Anzahl) und nach Schluessel sortierte Saetze
// {Schluessel, Stelle in der Textdatei}. Schluessel = Familie (bis 2 Buchstaben, 12 Bit) << 20 | Fehlernummer.
struct IdxHead {
  char magic[4];
  uint32_t size, mtime, count;
};
struct IdxRec {
  uint32_t key, off;
};
const char IDX_MAGIC[4] = {'T', 'E', 'I', '1'};

// Familie als Zahl, in derselben Reihenfolge wie die Buchstaben (A < CP < D < DA < G …): die Datei von
// tools/truma_fehlertexte.py ist so schon sortiert, der Index entsteht dann ohne Zwischenspeicher
uint32_t fam_bits(const char *f, size_t n) {
  if (!n) return 0;
  return (uint32_t)(f[0] - '@') * 27 + (n > 1 ? (uint32_t)(f[1] - '@') : 0);
}

// Schluessel am Zeilenanfang ("D504|..."), false bei Kommentar oder fremder Zeile
bool line_key(const char *s, uint32_t &key) {
  size_t i = 0;
  while (s[i] >= 'A' && s[i] <= 'Z') i++;
  if (i > 2) return false;
  size_t j = i;
  uint32_t code = 0;
  while (s[j] >= '0' && s[j] <= '9' && code < 0xFFFFF) code = code * 10 + (s[j++] - '0');
  if (j == i || s[j] != '|' || code > 0xFFFFF) return false;
  key = fam_bits(s, i) << 20 | code;
  return true;
}

int cmp_rec(const void *a, const void *b) {
  const IdxRec *x = (const IdxRec *)a, *y = (const IdxRec *)b;
  if (x->key != y->key) return x->key < y->key ? -1 : 1;
  return x->off < y->off ? -1 : x->off > y->off;
}

void *ps_alloc(size_t n) {
  void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : malloc(n);
}

// unsortierte Datei (von Hand bearbeitet): Saetze einmal kurz in den PSRAM, sortieren, zurueckschreiben
bool sort_index(const std::string &tmp, uint32_t n) {
  size_t len = (size_t)n * sizeof(IdxRec);
  IdxRec *recs = (IdxRec *)ps_alloc(len ? len : 1);
  FILE *f = fopen(tmp.c_str(), "r+b");
  bool ok = recs && f && fseek(f, sizeof(IdxHead), SEEK_SET) == 0 && fread(recs, sizeof(IdxRec), n, f) == n;
  if (ok) {
    qsort(recs, n, sizeof(IdxRec), cmp_rec);
    ok = fseek(f, sizeof(IdxHead), SEEK_SET) == 0 && fwrite(recs, sizeof(IdxRec), n, f) == n;
  }
  if (f) fclose(f);
  free(recs);
  return ok;
}

// Index neu anlegen (einmal je Aenderung der Textdatei): Zeile fuer Zeile lesen, Saetze gleich in die Datei schreiben
bool build_index(const std::string &txt, const std::string &idx, const IdxHead &want) {
  std::string tmp = idx + ".tmp";
  FILE *f = fopen(txt.c_str(), "r");
  FILE *o = fopen(tmp.c_str(), "wb");
  char *buf = (char *)ps_alloc(LINE_BUF);
  IdxHead h = want;
  bool ok = f && o && buf && fwrite(&h, sizeof(h), 1, o) == 1;
  bool rest = false, sorted = true;
  uint32_t n = 0, last = 0;
  while (ok) {
    long off = ftell(f);
    if (!fgets(buf, LINE_BUF, f)) break;
    size_t len = strlen(buf);
    bool skip = rest;
    rest = len == LINE_BUF - 1 && buf[len - 1] != '\n';
    IdxRec r;
    if (skip || !line_key(buf, r.key)) continue;
    r.off = (uint32_t)off;
    if (n && r.key < last) sorted = false;
    last = r.key;
    ok = fwrite(&r, sizeof(r), 1, o) == 1;
    n++;
  }
  free(buf);
  if (f) fclose(f);
  h.count = n;
  if (ok) ok = fseek(o, 0, SEEK_SET) == 0 && fwrite(&h, sizeof(h), 1, o) == 1;
  if (o) ok = fclose(o) == 0 && ok;
  if (ok && !sorted) ok = sort_index(tmp, n);
  if (ok) {
    remove(idx.c_str());
    ok = rename(tmp.c_str(), idx.c_str()) == 0;
  }
  if (!ok) remove(tmp.c_str());
  else log_i("Truma-Fehlertexte: Index %s angelegt (%u Eintraege%s)", idx.c_str(), (unsigned)n,
             sorted ? "" : ", sortiert");
  return ok;
}

// Binaersuche im Index: Stelle der Zeile oder -1
long idx_find(FILE *f, uint32_t count, uint32_t key) {
  uint32_t lo = 0, hi = count;
  while (lo < hi) {   // erster Satz mit Schluessel >= key
    uint32_t mid = (lo + hi) / 2;
    IdxRec r;
    if (fseek(f, sizeof(IdxHead) + mid * sizeof(IdxRec), SEEK_SET) || fread(&r, sizeof(r), 1, f) != 1) return -1;
    if (r.key < key) lo = mid + 1;
    else hi = mid;
  }
  IdxRec r;
  if (lo >= count || fseek(f, sizeof(IdxHead) + lo * sizeof(IdxRec), SEEK_SET) || fread(&r, sizeof(r), 1, f) != 1)
    return -1;
  return r.key == key ? (long)r.off : -1;
}

TrumaErrText search(int code, const std::string &fam) {
  TrumaErrText r;
  if (!sd_ok()) {
    r.state = TET_NO_SD;
    return r;
  }
  std::string path = pick_file();
  struct stat st;
  if (path.empty() || stat(path.c_str(), &st) != 0) {
    r.state = TET_NO_FILE;
    return r;
  }
  r.file = path.substr(path.rfind('/') + 1);
  std::string idx = path.substr(0, path.size() - 4) + ".idx";
  IdxHead want;
  memcpy(want.magic, IDX_MAGIC, 4);
  want.size = (uint32_t)st.st_size;
  want.mtime = (uint32_t)st.st_mtime;
  want.count = 0;
  // Index pruefen, bei Bedarf (neue oder geaenderte Textdatei) neu anlegen
  IdxHead h;
  FILE *fi = nullptr;
  for (int pass = 0; pass < 2; pass++) {
    fi = fopen(idx.c_str(), "rb");
    if (fi && fread(&h, sizeof(h), 1, fi) == 1 && !memcmp(h.magic, IDX_MAGIC, 4) && h.size == want.size &&
        h.mtime == want.mtime)
      break;
    if (fi) fclose(fi);
    fi = nullptr;
    if (pass || !build_index(path, idx, want)) break;
  }
  if (!fi) {
    r.state = TET_NO_FILE;
    return r;
  }
  long off = -1;
  if (code > 0 && code <= 0xFFFFF) {
    if (!fam.empty()) off = idx_find(fi, h.count, fam_bits(fam.c_str(), fam.size()) << 20 | (uint32_t)code);
    if (off < 0) off = idx_find(fi, h.count, (uint32_t)code);   // Eintrag ohne Kennbuchstaben
  }
  fclose(fi);
  if (off < 0) {
    r.state = TET_MISSING;
    return r;
  }
  // nur diese eine Zeile lesen
  FILE *f = fopen(path.c_str(), "r");
  char *buf = (char *)ps_alloc(LINE_BUF);
  bool got = f && buf && fseek(f, off, SEEK_SET) == 0 && fgets(buf, LINE_BUF, f);
  if (got) parse(buf, r);
  else r.state = TET_MISSING;
  if (f) fclose(f);
  free(buf);
  return r;
}

void task(void *) {
  for (;;) {
    uint32_t id;
    int code;
    std::string fam;
    {
      std::lock_guard<std::mutex> l(s_mtx);
      if (s_want == s_done) {
        s_running = false;
        break;
      }
      id = s_want;
      code = s_code;
      fam = s_fam;
    }
    TrumaErrText r = search(code, fam);
    std::lock_guard<std::mutex> l(s_mtx);
    s_res = r;
    s_done = id;
  }
  vTaskDelete(nullptr);
}

}  // namespace

void truma_errtext_example() {
  if (s_example_checked || !sd_ok()) return;
  s_example_checked = true;
  if (!pick_file().empty()) return;   // es liegt schon eine Datei auf der Karte: die gilt
  fs_mkdirs(SD_DIR);
  static const char TXT[] =
      "# Schluessel|Art|Bedeutung|Was tun|Service|Hinweise fuer den Service\n"
      "255|W||||\n"
      "504|E||||\n";
  if (fs_write(path_of(i18n_lang()), TXT, sizeof(TXT) - 1))
    log_i("Truma-Fehlertexte: Beispieldatei %s angelegt", path_of(i18n_lang()).c_str());
}

uint32_t truma_errtext_find(int code, const char *fam) {
  std::lock_guard<std::mutex> l(s_mtx);
  uint32_t id = ++s_next;
  if (!id) id = ++s_next;   // 0 heisst "Fehler"
  s_want = id;
  s_code = code;
  s_fam = fam ? fam : "";
  if (!s_running) {
    s_running = true;
    if (xTaskCreate(task, "trumaerr", 6144, nullptr, 1, nullptr) != pdPASS) {
      s_running = false;
      s_want = s_done;
      return 0;
    }
  }
  return id;
}

bool truma_errtext_get(uint32_t id, TrumaErrText &out) {
  std::lock_guard<std::mutex> l(s_mtx);
  if (!id || s_done != id) return false;
  out = s_res;
  return true;
}

#endif
