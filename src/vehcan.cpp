// Fahrzeug-CAN – siehe vehcan.h. Beta: an keinem Fahrzeug getestet. Nur mitlesen, nie senden.
#include "vehcan.h"
#if WITH_VEHCAN
#include <Arduino.h>
#include <Preferences.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <mutex>
#include <new>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i18n/i18n.h"
#include "sat_proto.h"
#if VEHCAN_NO_SD
#include "vehcan_emb.h"   // Herstellerdateien fest in der Firmware (Satellit)
#else
#include "pt_ext.h"
#include "sdcard.h"
#endif

namespace {

// ---------------------------------------------------------------- Punkte
enum : uint8_t { PF_DOOR = 1, PF_ONOFF = 2, PF_VALUE = 4, PF_QUIET_OFF = 8 };
struct PtDef {
  const char *key, *name;
  uint8_t kind, idx, cls, flags;
  const char *unit;
};
// Reihenfolge = Reihenfolge in der Geraeteliste. idx nie aendern (Schluessel satio:Fahrzeug/input<idx> in Kacheln).
const PtDef PTS[] = {
    {"zuendung", "Zündung", SP_INPUT, 1, SC_ONOFF, PF_ONOFF | PF_QUIET_OFF, ""},
    {"motor", "Motor läuft", SP_INPUT, 2, SC_ONOFF, PF_ONOFF | PF_QUIET_OFF, ""},
    {"tuer_fl", "Fahrertür", SP_INPUT, 3, SC_BINARY, PF_DOOR, ""},
    {"tuer_fr", "Beifahrertür", SP_INPUT, 4, SC_BINARY, PF_DOOR, ""},
    {"tuer_hl", "Tür hinten links", SP_INPUT, 5, SC_BINARY, PF_DOOR, ""},
    {"tuer_hr", "Tür hinten rechts", SP_INPUT, 6, SC_BINARY, PF_DOOR, ""},
    {"schiebe_l", "Schiebetür links", SP_INPUT, 7, SC_BINARY, PF_DOOR, ""},
    {"schiebe_r", "Schiebetür rechts", SP_INPUT, 8, SC_BINARY, PF_DOOR, ""},
    {"heck", "Heckklappe / Hecktüren", SP_INPUT, 9, SC_BINARY, PF_DOOR, ""},
    {"haube", "Motorhaube", SP_INPUT, 10, SC_BINARY, PF_DOOR, ""},
    {"verriegelt", "Zentralverriegelung zu", SP_INPUT, 11, SC_ONOFF, PF_ONOFF, ""},
    {"handbremse", "Handbremse", SP_INPUT, 12, SC_ONOFF, PF_ONOFF, ""},
    {"rueckwaerts", "Rückwärtsgang", SP_INPUT, 13, SC_ONOFF, PF_ONOFF | PF_QUIET_OFF, ""},
    {"drehzahl", "Drehzahl", SP_ANALOG, 1, SC_NONE, PF_VALUE | PF_QUIET_OFF, "1/min"},
    {"tempo", "Geschwindigkeit", SP_ANALOG, 2, SC_NONE, PF_VALUE | PF_QUIET_OFF, "km/h"},
    {"tank", "Tank", SP_ANALOG, 3, SC_LEVEL, PF_VALUE, "%"},
    {"tank_l", "Tankinhalt", SP_ANALOG, 4, SC_VOLUME, PF_VALUE, "l"},
    {"km", "Kilometerstand", SP_ANALOG, 5, SC_NONE, PF_VALUE, "km"},
    {"aussen", "Außentemperatur", SP_TEMP, 1, SC_TEMP, PF_VALUE, "\xC2\xB0" "C"},
    {"kuehlwasser", "Kühlwasser", SP_TEMP, 2, SC_TEMP, PF_VALUE, "\xC2\xB0" "C"},
    {"spannung", "Bordspannung", SP_ANALOG, 6, SC_VOLTAGE, PF_VALUE, "V"},
};
const int N_PTS = sizeof(PTS) / sizeof(PTS[0]);
const int PT_MOTOR = 1, PT_RPM = 13;

int pt_of(const char *k, size_t n) {
  for (int i = 0; i < N_PTS; i++)
    if (strlen(PTS[i].key) == n && !strncmp(PTS[i].key, k, n)) return i;
  return -1;
}

// ---------------------------------------------------------------- Signale des gewaehlten Typs
struct Sig {
  uint32_t id = 0;
  bool ext = false, mot = false, sgn = false;
  uint8_t pt = 0, len = 1;
  uint16_t start = 0;
  char op = '=';              // '=', '!', '>', '<' (Ein/Aus) oder 'v' (Wert)
  int64_t cmp = 0;
  uint64_t inval = 0;         // Wert: Rohwert ab hier ungueltig (0 = nie)
  float fac = 1, off = 0;
  // Zustand (im CAN-Task geschrieben)
  bool seen = false, on = false;
  float val = 0;
  uint32_t ms = 0;
};

portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;   // Signale/Zaehler: CAN-Task <-> Rest
// Signaltabelle (~2,2 KB): erst beim ersten Laden eines Typs angelegt, im PSRAM, wenn vorhanden (sonst intern).
// Nur der CAN-Task (kein Interrupt) und der Lade-Task fassen sie an; ohne Tabelle bleibt s_nsig 0.
Sig *s_sig = nullptr;
int s_nsig = 0;
volatile uint32_t s_ver = 1, s_frames = 0, s_hits = 0;

std::mutex s_mtx;                 // Einstellung, Info, Auftraege
VehCanCfg s_cfg;
std::string s_state = "aus", s_tname, s_hint;
uint32_t s_br = 0;                // Bitrate des Typs
bool s_job_load = false, s_job_probe = false, s_task_run = false;

// ---------------------------------------------------------------- Assistent (Tabelle nur waehrend er laeuft, PSRAM)
struct LEnt {
  uint32_t key;               // id | ext << 31; 0xFFFFFFFF = frei
  uint8_t len;
  uint8_t in_rest;            // in der Ruhe gesehen
  uint8_t base[8], prev[8], noisy[8], act[8];
  uint32_t n;
};
#if VEHCAN_NO_SD
const int LSIZE = 256;            // Satellit (oft ohne PSRAM): ~11 KB im internen RAM, nur waehrend des Assistenten
#else
const int LSIZE = 512;
#endif
LEnt *volatile s_lt = nullptr;
volatile int s_lphase = 0;        // wie VehCanLearn.phase
volatile int s_lids = 0;
volatile uint32_t s_lframes = 0;
uint32_t s_lbr = 0, s_lt0 = 0;
std::string s_lmsg;
std::vector<VehCanCand> s_cand;

uint32_t hkey(uint32_t k) { return (k * 2654435761u) >> 23; }   // 9 Bit -> 0..511 (lt_get rechnet & (LSIZE - 1))

LEnt *lt_get(uint32_t key, bool add) {
  LEnt *t = s_lt;
  if (!t) return nullptr;
  uint32_t h = hkey(key);
  for (int i = 0; i < LSIZE; i++) {
    LEnt &e = t[(h + i) & (LSIZE - 1)];
    if (e.key == key) return &e;
    if (e.key == 0xFFFFFFFFu) {
      if (!add || s_lids >= LSIZE - 8) return nullptr;
      memset(&e, 0, sizeof(e));
      e.key = key;
      s_lids = s_lids + 1;
      return &e;
    }
  }
  return nullptr;
}

void learn_frame(const CanFrame &f) {
  int ph = s_lphase;
  if (ph < 1 || ph > 3 || f.rtr) return;
  LEnt *e = lt_get(f.id | (f.ext ? 0x80000000u : 0), true);
  s_lframes = s_lframes + 1;
  if (!e) return;
  if (f.len > e->len) e->len = f.len;
  if (ph == 1) {
    if (e->n) {
      for (int i = 0; i < 8; i++) e->noisy[i] |= e->prev[i] ^ f.data[i];
    }
    memcpy(e->base, f.data, 8);
    e->in_rest = 1;
  }
  memcpy(e->prev, f.data, 8);
  e->n++;
}

// ---------------------------------------------------------------- Bits lesen (wie DBC)
bool raw_bits(const uint8_t *d, uint8_t dlen, uint16_t start, uint8_t len, bool mot, uint64_t &v) {
  v = 0;
  if (!len || len > 64) return false;
  uint16_t b = start;
  for (uint8_t i = 0; i < len; i++) {
    uint16_t bit = mot ? b : (uint16_t)(start + i);
    if ((bit >> 3) >= dlen) return false;
    uint64_t x = (d[bit >> 3] >> (bit & 7)) & 1;
    if (mot) {
      v = (v << 1) | x;
      b = (b & 7) == 0 ? b + 15 : b - 1;   // Motorola: naechstes Bit = eins tiefer, am Byteende ins naechste Byte (Bit 7)
    } else {
      v |= x << i;
    }
  }
  return true;
}

void tap(const CanFrame &f) {
  if (s_lphase >= 1 && s_lphase <= 3) learn_frame(f);
  portENTER_CRITICAL(&s_mux);
  s_frames = s_frames + 1;
  bool hit = false, chg = false;
  for (int i = 0; i < s_nsig; i++) {
    Sig &s = s_sig[i];
    if (s.id != f.id || s.ext != f.ext) continue;
    uint64_t raw;
    if (!raw_bits(f.data, f.len, s.start, s.len, s.mot, raw)) continue;
    hit = true;
    int64_t sv = (int64_t)raw;
    if (s.sgn && s.len < 64 && (raw >> (s.len - 1)) & 1) sv = (int64_t)(raw | (~0ULL << s.len));
    if (s.op == 'v') {
      if (s.inval && raw >= s.inval) continue;
      float v = (float)sv * s.fac + s.off;
      if (!s.seen || fabsf(v - s.val) > fabsf(s.fac) * 0.5f) chg = true;
      s.val = v;
    } else {
      bool on = s.op == '=' ? sv == s.cmp : s.op == '!' ? sv != s.cmp : s.op == '>' ? sv > s.cmp : sv < s.cmp;
      if (!s.seen || on != s.on) chg = true;
      s.on = on;
    }
    s.seen = true;
    s.ms = f.ms ? f.ms : 1;
  }
  if (hit) s_hits = s_hits + 1;
  if (chg) s_ver = s_ver + 1;
  portEXIT_CRITICAL(&s_mux);
}

// ---------------------------------------------------------------- Zeilen zerlegen
int split(char *s, char **f, int max) {   // '|' -> 0, Zeilenende abschneiden
  int n = 0;
  size_t l = strlen(s);
  while (l && (s[l - 1] == '\n' || s[l - 1] == '\r')) s[--l] = 0;
  f[n++] = s;
  for (char *p = s; *p && n < max; p++)
    if (*p == '|') {
      *p = 0;
      f[n++] = p + 1;
    }
  return n;
}

std::string trim(const char *s) {
  while (*s == ' ' || *s == '\t') s++;
  std::string r(s);
  while (!r.empty() && (r.back() == ' ' || r.back() == '\t')) r.pop_back();
  return r;
}

// S-Zeile -> Sig; false bei Fehler (Zeile wird uebersprungen)
bool parse_sig(char **f, int n, Sig &s) {
  if (n < 7) return false;
  std::string pk = trim(f[1]);
  int pt = pt_of(pk.c_str(), pk.size());
  if (pt < 0) return false;
  std::string id = trim(f[2]);
  if (id.rfind("0x", 0) == 0 || id.rfind("0X", 0) == 0) id = id.substr(2);
  if (id.empty() || id.size() > 8) return false;
  char *end;
  unsigned long v = strtoul(id.c_str(), &end, 16);
  if (*end) return false;
  s = Sig();
  s.pt = (uint8_t)pt;
  s.id = (uint32_t)v & 0x1FFFFFFF;
  s.ext = id.size() == 8 || s.id > 0x7FF;
  s.start = (uint16_t)atoi(f[3]);
  int len = atoi(f[4]);
  if (len < 1 || len > 64 || s.start > 63) return false;
  s.len = (uint8_t)len;
  std::string art = trim(f[5]);
  s.mot = art.find('m') != std::string::npos;
  s.sgn = art.find('s') != std::string::npos;
  if (PTS[pt].flags & PF_VALUE) {
    s.op = 'v';
    s.fac = strtof(f[6], nullptr);
    if (s.fac == 0) s.fac = 1;
    s.off = n > 7 ? strtof(f[7], nullptr) : 0;
    s.inval = n > 8 ? strtoull(f[8], nullptr, 10) : 0;
  } else {
    std::string c = trim(f[6]);
    if (c.size() < 2 || !strchr("=!<>", c[0])) return false;
    s.op = c[0];
    s.cmp = strtoll(c.c_str() + 1, nullptr, 0);
  }
  return true;
}

const size_t LINE_BUF = 1024;

void *ps_alloc(size_t n) {
  void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : malloc(n);
}

// Signaltabelle anlegen (nur im Lade-Task, ausserhalb der Sperren); false = kein Speicher
bool sig_alloc() {
  if (s_sig) return true;
  Sig *t = (Sig *)ps_alloc(sizeof(Sig) * VEHCAN_MAX_SIG);
  if (!t) return false;
  for (int i = 0; i < VEHCAN_MAX_SIG; i++) new (&t[i]) Sig();
  portENTER_CRITICAL(&s_mux);
  s_sig = t;
  portEXIT_CRITICAL(&s_mux);
  return true;
}

struct Loaded {
  std::string err, name, hint;
  uint32_t br = 0;
  std::vector<Sig> sigs;
};

// T-Zeile (schon zerlegt) -> Name, Bitrate, Hinweis
void type_head(char **fl, int n, const std::string &type, Loaded &L) {
  L.name = n > 2 ? trim(fl[2]) : type;
  L.br = n > 3 ? (uint32_t)(strtof(fl[3], nullptr) * 1000.0f + 0.5f) : 500000;
  L.hint = n > 4 ? trim(fl[4]) : "";
}

void load_tail(Loaded &L, bool found, const std::string &type) {
  if (!found) L.err = std::string(tr("Typ nicht in der Datei:")) + " " + type;
  else if (!can_bitrate_ok(L.br)) L.err = std::string(tr("Bitrate nicht unterstützt:")) + " " + std::to_string(L.br / 1000) + " kbit/s";
}

#if VEHCAN_NO_SD
// ---------------------------------------------------------------- Satellit: Dateien in der Firmware, eigene.txt im NVS
std::string own_get() {
  Preferences p;
  if (!p.begin("vehcan", true)) return "";
  std::string s = p.isKey("own") ? p.getString("own", "").c_str() : "";
  p.end();
  return s;
}

std::string own_put(const std::string &txt) {   // "" = ok
  if (txt.size() > 3800) return tr("Zu viele eigene Signale – Speicher des Satelliten voll");
  Preferences p;
  if (!p.begin("vehcan", false)) return tr("Speichern fehlgeschlagen");
  bool ok = p.putString("own", txt.c_str()) == txt.size();
  p.end();
  return ok ? "" : tr("Speichern fehlgeschlagen");
}

bool file_text(const std::string &file, std::string &out) {
  out.clear();
  if (file == VEHCAN_OWN_FILE) {
    out = own_get();
    return !out.empty();
  }
  for (int i = 0; i < VEHCAN_EMB_N; i++)
    if (file == VEHCAN_EMB[i].file) {
      out = VEHCAN_EMB[i].text;
      return true;
    }
  return false;
}

// jede Zeile als veraenderbarer Puffer an fn; fn gibt false = aufhoeren
template <class F>
void each_line(const std::string &txt, F fn) {
  std::vector<char> b;
  size_t p = 0;
  while (p < txt.size()) {
    size_t e = txt.find('\n', p);
    size_t n = (e == std::string::npos ? txt.size() : e) - p;
    b.assign(txt.begin() + p, txt.begin() + p + n);
    b.push_back(0);
    if (!fn(b.data())) break;
    if (e == std::string::npos) break;
    p = e + 1;
  }
}

Loaded load_type(const std::string &file, const std::string &type) {
  Loaded L;
  if (file.empty() || type.empty()) {
    L.err = tr("Kein Fahrzeug gewählt");
    return L;
  }
  std::string txt;
  if (!file_text(file, txt)) {
    L.err = std::string(tr("Datei fehlt:")) + " " + file;
    return L;
  }
  bool in = false, found = false;
  each_line(txt, [&](char *buf) {
    if (buf[0] == 'T' && buf[1] == '|') {
      if (in) return false;   // naechster Typ: fertig
      char *fl[8];
      int n = split(buf, fl, 8);
      if (n < 2 || trim(fl[1]) != type) return true;
      in = found = true;
      type_head(fl, n, type, L);
      return true;
    }
    if (!in || buf[0] != 'S' || buf[1] != '|') return true;
    char *fs[10];
    int m = split(buf, fs, 10);
    Sig s;
    if (parse_sig(fs, m, s) && L.sigs.size() < VEHCAN_MAX_SIG) L.sigs.push_back(s);
    return true;
  });
  load_tail(L, found, type);
  return L;
}

#else
// ---------------------------------------------------------------- Index (wie truma_errtext.cpp)
struct IdxHead {
  char magic[4];
  uint32_t size, mtime, count;
};
struct IdxRec {
  uint32_t key, off;
};
const char IDX_MAGIC[4] = {'V', 'C', 'I', '1'};

uint32_t fnv(const char *s, size_t n) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; i++) h = (h ^ (uint8_t)s[i]) * 16777619u;
  return h;
}

int cmp_rec(const void *a, const void *b) {
  const IdxRec *x = (const IdxRec *)a, *y = (const IdxRec *)b;
  if (x->key != y->key) return x->key < y->key ? -1 : 1;
  return x->off < y->off ? -1 : x->off > y->off;
}

// Index neu anlegen: nur T-Zeilen; Saetze im PSRAM sammeln (Hash-Schluessel sind nie vorsortiert), sortieren, schreiben
bool build_index(const std::string &txt, const std::string &idx, IdxHead h) {
  FILE *f = fopen(txt.c_str(), "r");
  char *buf = (char *)ps_alloc(LINE_BUF);
  size_t cap = 64, n = 0;
  IdxRec *recs = (IdxRec *)ps_alloc(cap * sizeof(IdxRec));
  bool ok = f && buf && recs, rest = false;
  while (ok) {
    long off = ftell(f);
    if (!fgets(buf, LINE_BUF, f)) break;
    size_t len = strlen(buf);
    bool skip = rest;
    rest = len == LINE_BUF - 1 && buf[len - 1] != '\n';
    if (skip || buf[0] != 'T' || buf[1] != '|') continue;
    const char *k = buf + 2;
    size_t kl = strcspn(k, "|\r\n");
    std::string key = trim(std::string(k, kl).c_str());
    if (key.empty()) continue;
    if (n == cap) {
      IdxRec *nr = (IdxRec *)ps_alloc(cap * 2 * sizeof(IdxRec));
      if (!nr) {
        ok = false;
        break;
      }
      memcpy(nr, recs, n * sizeof(IdxRec));
      free(recs);
      recs = nr;
      cap *= 2;
    }
    recs[n].key = fnv(key.c_str(), key.size());
    recs[n].off = (uint32_t)off;
    n++;
  }
  free(buf);
  if (f) fclose(f);
  if (ok) {
    qsort(recs, n, sizeof(IdxRec), cmp_rec);
    h.count = (uint32_t)n;
    std::string tmp = idx + ".tmp";
    FILE *o = fopen(tmp.c_str(), "wb");
    ok = o && fwrite(&h, sizeof(h), 1, o) == 1 && (n == 0 || fwrite(recs, sizeof(IdxRec), n, o) == n);
    if (o) ok = fclose(o) == 0 && ok;
    if (ok) {
      remove(idx.c_str());
      ok = rename(tmp.c_str(), idx.c_str()) == 0;
    }
    if (!ok) remove(tmp.c_str());
    else log_i("Fahrzeug-CAN: Index %s angelegt (%u Typen)", idx.c_str(), (unsigned)n);
  }
  free(recs);
  return ok;
}

// ---------------------------------------------------------------- Typ laden (im Hilfs-Task)
Loaded load_type(const std::string &file, const std::string &type) {
  Loaded L;
  if (!sd_ok()) {
    L.err = tr("Keine SD-Karte");
    return L;
  }
  if (file.empty() || type.empty()) {
    L.err = tr("Kein Fahrzeug gewählt");
    return L;
  }
  std::string path = std::string(VEHCAN_DIR) + "/" + file;
  struct stat st;
  if (stat(path.c_str(), &st) != 0) {
    L.err = std::string(tr("Datei fehlt auf der SD-Karte:")) + " " + file;
    return L;
  }
  std::string idx = path.substr(0, path.size() - 4) + ".idx";
  IdxHead want;
  memcpy(want.magic, IDX_MAGIC, 4);
  want.size = (uint32_t)st.st_size;
  want.mtime = (uint32_t)st.st_mtime;
  want.count = 0;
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
    L.err = tr("Index lässt sich nicht anlegen");
    return L;
  }
  // Binaersuche: erster Satz mit dem Schluessel, dann alle gleichen (Hash-Kollision) gegen den Text pruefen
  uint32_t key = fnv(type.c_str(), type.size()), lo = 0, hi = h.count;
  while (lo < hi) {
    uint32_t mid = (lo + hi) / 2;
    IdxRec r;
    if (fseek(fi, sizeof(IdxHead) + mid * sizeof(IdxRec), SEEK_SET) || fread(&r, sizeof(r), 1, fi) != 1) break;
    if (r.key < key) lo = mid + 1;
    else hi = mid;
  }
  std::vector<uint32_t> offs;
  for (uint32_t i = lo; i < h.count && offs.size() < 4; i++) {
    IdxRec r;
    if (fseek(fi, sizeof(IdxHead) + i * sizeof(IdxRec), SEEK_SET) || fread(&r, sizeof(r), 1, fi) != 1 || r.key != key)
      break;
    offs.push_back(r.off);
  }
  fclose(fi);
  FILE *f = fopen(path.c_str(), "r");
  char *buf = (char *)ps_alloc(LINE_BUF);
  bool found = false;
  for (uint32_t off : offs) {
    if (!f || !buf || fseek(f, off, SEEK_SET) || !fgets(buf, LINE_BUF, f)) break;
    char *fl[8];
    int n = split(buf, fl, 8);
    if (n < 2 || trim(fl[1]) != type) continue;
    found = true;
    type_head(fl, n, type, L);
    // S-Zeilen bis zur naechsten T-Zeile
    while (fgets(buf, LINE_BUF, f)) {
      if (buf[0] == 'T' && buf[1] == '|') break;
      if (buf[0] != 'S' || buf[1] != '|') continue;
      char *fs[10];
      int m = split(buf, fs, 10);
      Sig s;
      if (parse_sig(fs, m, s) && L.sigs.size() < VEHCAN_MAX_SIG) L.sigs.push_back(s);
    }
    break;
  }
  free(buf);
  if (f) fclose(f);
  load_tail(L, found, type);
  return L;
}
#endif   // VEHCAN_NO_SD

void apply_tap() {
  bool want = s_cfg.on || s_lphase;
  can_set_tap(want ? tap : nullptr);
}

// Bitrate suchen: der Reihe nach nur mithoeren und zaehlen, ob fehlerfreie Nachrichten kommen
uint32_t probe() {
  static const uint32_t BRS[] = {500000, 250000, 125000, 100000, 50000, 1000000};
  can_set_tap(tap);
  for (uint32_t br : BRS) {
    {
      std::lock_guard<std::mutex> l(s_mtx);
      s_lmsg = std::string(tr("Prüfe")) + " " + std::to_string(br / 1000) + " kbit/s …";
    }
    can_force_listen(br);
    uint32_t f0 = s_frames, e0 = can_status().bus_errors;
    vTaskDelay(pdMS_TO_TICKS(1500));
    uint32_t got = s_frames - f0, err = can_status().bus_errors - e0;
    log_i("Fahrzeug-CAN: %u kbit/s -> %u Nachrichten, %u Busfehler", (unsigned)(br / 1000), (unsigned)got, (unsigned)err);
    if (got >= 5 && err <= got / 4) return br;
  }
  return 0;
}

void worker(void *) {
  for (;;) {
    bool ld, pr;
    VehCanCfg c;
    {
      std::lock_guard<std::mutex> l(s_mtx);
      ld = s_job_load;
      pr = s_job_probe;
      s_job_load = s_job_probe = false;
      c = s_cfg;
      if (!ld && !pr) {
        s_task_run = false;
        break;
      }
    }
    if (pr) {
      uint32_t br = probe();
      std::lock_guard<std::mutex> l(s_mtx);
      s_lphase = 0;
      if (br) {
        s_lbr = br;
        s_lmsg = std::string(tr("Gefunden:")) + " " + std::to_string(br / 1000) + " kbit/s";
        can_force_listen(br);
      } else {
        s_lmsg = tr("Keine Bitrate passt – Bus schläft (Zündung an?) oder Verkabelung/CAN-H/CAN-L prüfen.");
        can_force_listen(s_cfg.on ? (s_br ? s_br : 500000) : 0);
      }
      apply_tap();
    }
    if (ld) {
      Loaded L = c.on ? load_type(c.file, c.type) : Loaded();
      if (!L.sigs.empty() && !sig_alloc()) {   // Tabelle erst hier, wenn es Signale gibt
        L.sigs.clear();
        if (L.err.empty()) L.err = tr("Kein Speicher für die Signale");
      }
      std::lock_guard<std::mutex> l(s_mtx);
      if (!s_cfg.on) continue;
      portENTER_CRITICAL(&s_mux);
      s_nsig = 0;
      for (auto &s : L.sigs) s_sig[s_nsig++] = s;
      s_frames = s_hits = 0;
      s_ver = s_ver + 1;
      portEXIT_CRITICAL(&s_mux);
      s_tname = L.name;
      s_hint = L.hint;
      s_br = L.err.empty() ? L.br : 0;
      if (!L.err.empty()) s_state = L.err;
      else if (L.sigs.empty()) s_state = tr("Typ hat keine Signale");
      else s_state = "ok";
      if (!s_lphase) can_force_listen(s_br ? s_br : 500000);   // an = nie senden, auch ohne gueltigen Typ
      apply_tap();
      log_i("Fahrzeug-CAN: %s / %s -> %s (%d Signale, %u kbit/s)", c.file.c_str(), c.type.c_str(), s_state.c_str(),
            (int)L.sigs.size(), (unsigned)(s_br / 1000));
    }
  }
  vTaskDelete(nullptr);
}

void kick() {   // unter s_mtx aufrufen
  if (s_task_run) return;
  s_task_run = true;
  if (xTaskCreate(worker, "vehcan", 6144, nullptr, 1, nullptr) != pdPASS) {
    s_task_run = false;
    s_job_load = s_job_probe = false;
    s_state = tr("Kein Speicher für den Lade-Task");
  }
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
struct PtState {
  bool have = false, seen = false, on = false;
  float val = 0;
  uint32_t ms = 0;
};

void snapshot(PtState *ps) {
  portENTER_CRITICAL(&s_mux);
  for (int i = 0; i < s_nsig; i++) {
    const Sig &s = s_sig[i];
    PtState &p = ps[s.pt];
    p.have = true;
    if (!s.seen) continue;
    if (!p.seen || s.ms > p.ms) {   // mehrere Zeilen je Punkt: die juengste gilt bei Werten
      if (s.op == 'v') p.val = s.val;
      p.ms = s.ms;
    }
    if (s.op != 'v') p.on = p.seen ? (p.on || s.on) : s.on;   // mehrere Zeilen je Ein/Aus-Punkt: oder-verknuepft
    p.seen = true;
  }
  portEXIT_CRITICAL(&s_mux);
  // Motor aus der Drehzahl, wenn der Typ kein eigenes Signal hat
  if (!ps[PT_MOTOR].have && ps[PT_RPM].have) {
    ps[PT_MOTOR].have = true;
    ps[PT_MOTOR].seen = ps[PT_RPM].seen;
    ps[PT_MOTOR].on = ps[PT_RPM].val > 300;
    ps[PT_MOTOR].ms = ps[PT_RPM].ms;
  }
}

bool bus_quiet(uint32_t now) {
  uint32_t t = can_last_rx_ms();
  return !t || now - t > 3000;
}

std::vector<SatPoint> vc_points() {
  std::vector<SatPoint> r;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    if (!s_cfg.on) return r;
  }
  PtState ps[N_PTS];
  snapshot(ps);
  uint32_t now = millis();
  bool quiet = bus_quiet(now);
  for (int i = 0; i < N_PTS; i++) {
    const PtDef &d = PTS[i];
    const PtState &p = ps[i];
    if (!p.have) continue;
    SatPoint s;
    s.kind = (SatPointKind)d.kind;
    s.idx = d.idx;
    s.id = sat_point_id(s.kind, d.idx);
    s.name = tr(d.name);
    s.cls = d.cls;
    s.unit = d.unit;
    s.age_s = p.ms ? (int32_t)((now - p.ms) / 1000) : -1;
    if (d.flags & PF_VALUE) {
      s.ok = p.seen && !(quiet && (d.flags & PF_QUIET_OFF)) && now - p.ms < 60000;
      s.value = s.ok ? p.val : NAN;
      if (!s.ok) s.status = quiet ? tr("Bus ruht") : tr("noch nicht empfangen");
    } else {
      bool on = p.on;
      if (quiet && (d.flags & PF_QUIET_OFF)) on = false;   // Bus schlaeft = Zuendung aus
      s.ok = p.seen || (quiet && (d.flags & PF_QUIET_OFF) && can_last_rx_ms());
      if (d.flags & PF_DOOR) on = !on;                     // Kontakt: an = zu
      s.on = on;
      s.value = on ? 1 : 0;
      if (!s.ok) s.status = tr("noch nicht empfangen");
      else if (quiet) s.status = tr("Bus ruht – letzter Stand");
    }
    r.push_back(s);
  }
  return r;
}

uint32_t vc_version() {
  bool q = bus_quiet(millis());
  return s_ver ^ (q ? 0x80000000u : 0);
}

#if !VEHCAN_NO_SD
const PtExt VC_EXT = {VEHCAN_SAT_ID, "Fahrzeug-CAN", vc_points, vc_version, nullptr};
#endif

// ---------------------------------------------------------------- Einstellungen
void load_cfg() {
  Preferences p;
  if (!p.begin("vehcan", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.file = p.getString("f", "").c_str();
  s_cfg.type = p.getString("t", "").c_str();
  p.end();
}

void save_cfg() {
  Preferences p;
  if (!p.begin("vehcan", false)) return;
  p.putBool("on", s_cfg.on);
  p.putString("f", s_cfg.file.c_str());
  p.putString("t", s_cfg.type.c_str());
  p.end();
}

bool safe_name(const std::string &f) {
  if (f.size() < 5 || f.size() > 48 || strcasecmp(f.c_str() + f.size() - 4, ".txt")) return false;
  for (char c : f)
    if (c == '/' || c == '\\' || c == ':' || (uint8_t)c < 32) return false;
  return f[0] != '.';
}

void learn_free() {   // unter s_mtx
  LEnt *t = s_lt;
  s_lt = nullptr;
  s_lphase = 0;
  vTaskDelay(pdMS_TO_TICKS(5));   // ein laufender Aufruf im CAN-Task ist dann sicher vorbei
  free(t);
}

#if !VEHCAN_NO_SD
const char *LIESMICH =
    "# Simple Open Camper - Fahrzeug-CAN\n"
    "# Je Hersteller eine Datei <hersteller>.txt (Vorlagen im Repo-Ordner FahrzeugSD_Files).\n"
    "# eigene.txt schreibt der Mitschnitt-Assistent. Die .idx-Dateien legt das Panel selbst an.\n";
#endif

// Text fuer "CAN laeuft nicht" (Panel: eigene Einstellung, Satellit: Pins in der Fahrzeug-Karte)
const char *can_off_text() {
#if VEHCAN_NO_SD
  return tr("CAN-Pins fehlen – RX/TX in der Karte Fahrzeug-CAN eintragen und speichern.");
#else
  return tr("CAN-Bus ist aus – erst unter Einstellungen > RS485 / CAN die Pins eintragen und einschalten.");
#endif
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void vehcan_begin() {
  {
    std::lock_guard<std::mutex> l(s_mtx);
    load_cfg();
  }
#if !VEHCAN_NO_SD
  pt_ext_add(&VC_EXT);
  if (sd_ok() && !fs_exists(VEHCAN_DIR)) {
    fs_mkdirs(VEHCAN_DIR);
    fs_write(std::string(VEHCAN_DIR) + "/LIESMICH.txt", LIESMICH, strlen(LIESMICH));
  }
#endif
  std::lock_guard<std::mutex> l(s_mtx);
  if (!s_cfg.on) return;
  can_force_listen(500000);   // sofort nur mithoeren – die Bitrate des Typs kommt mit dem Laden
  s_state = tr("lädt …");
  s_job_load = true;
  kick();
}

VehCanCfg vehcan_cfg() {
  std::lock_guard<std::mutex> l(s_mtx);
  return s_cfg;
}

std::string vehcan_set_cfg(const VehCanCfg &c) {
  if (!c.file.empty() && !safe_name(c.file)) return tr("Ungültiger Dateiname");
  std::lock_guard<std::mutex> l(s_mtx);
  bool was = s_cfg.on;
  s_cfg = c;
  save_cfg();
  if (c.on) {
    if (!was && !s_lphase) can_force_listen(500000);
    s_state = tr("lädt …");
    s_job_load = true;
    kick();
  } else {
    portENTER_CRITICAL(&s_mux);
    s_nsig = 0;
    s_ver = s_ver + 1;
    portEXIT_CRITICAL(&s_mux);
    s_state = "aus";
    s_br = 0;
    if (!s_lphase) can_force_listen(0);
    apply_tap();
  }
  return "";
}

VehCanInfo vehcan_info() {
  VehCanInfo i;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    i.state = s_cfg.on ? s_state : std::string(tr("aus"));
    i.type_name = s_tname;
    i.hint = s_hint;
    i.bitrate = s_br;
  }
  portENTER_CRITICAL(&s_mux);
  i.sigs = s_nsig;
  i.frames = s_frames;
  i.hits = s_hits;
  portEXIT_CRITICAL(&s_mux);
  i.quiet = bus_quiet(millis());
  if (i.state == "ok") i.state = i.quiet ? tr("Bus ruht (Fahrzeug schläft oder Zündung aus)") : tr("empfängt");
#if VEHCAN_NO_SD
  if (!can_config().on) i.state = tr("CAN-Pins fehlen – RX/TX eintragen");
  else if (!can_status().running) i.state = std::string("CAN: ") + can_status().state;
#else
  if (!can_config().on) i.state = tr("CAN-Bus ist aus – Einstellungen > RS485 / CAN");
#endif
  return i;
}

std::vector<VehCanVal> vehcan_values() {
  std::vector<VehCanVal> r;
  PtState ps[N_PTS];
  snapshot(ps);
  uint32_t now = millis();
  for (int i = 0; i < N_PTS; i++) {
    if (!ps[i].have) continue;
    VehCanVal v;
    v.key = PTS[i].key;
    v.name = tr(PTS[i].name);
    v.unit = PTS[i].unit;
    v.bin = !(PTS[i].flags & PF_VALUE);
    v.door = PTS[i].flags & PF_DOOR;
    v.seen = ps[i].seen;
    v.on = ps[i].on;
    v.value = ps[i].val;
    v.age_s = ps[i].ms ? (int32_t)((now - ps[i].ms) / 1000) : -1;
    r.push_back(v);
  }
  return r;
}

std::vector<VehCanFile> vehcan_files() {
  std::vector<VehCanFile> r;
#if VEHCAN_NO_SD
  for (int i = 0; i <= VEHCAN_EMB_N; i++) {   // letzter Durchlauf: eigene.txt aus dem NVS
    VehCanFile f;
    std::string txt;
    if (i < VEHCAN_EMB_N) {
      f.file = VEHCAN_EMB[i].file;
      txt = VEHCAN_EMB[i].text;
    } else {
      f.file = VEHCAN_OWN_FILE;
      txt = own_get();
      if (txt.empty()) break;
    }
    f.name = f.file.substr(0, f.file.size() - 4);
    f.size = (long)txt.size();
    each_line(txt, [&](char *buf) {
      if (buf[0] == 'T' && buf[1] == '|') return false;   // H-Zeile steht vor den Typen
      if (buf[0] != 'H' || buf[1] != '|') return true;
      char *fl[3];
      int k = split(buf, fl, 3);
      if (k > 1 && *fl[1]) f.name = trim(fl[1]);
      return false;
    });
    r.push_back(f);
  }
  return r;
#else
  if (!sd_ok()) return r;
  char *buf = (char *)ps_alloc(LINE_BUF);
  if (!buf) return r;
  for (auto &n : fs_list(VEHCAN_DIR, false)) {
    if (!safe_name(n) || !strcasecmp(n.c_str(), "LIESMICH.txt") || !strcasecmp(n.c_str(), "README.txt")) continue;
    VehCanFile f;
    f.file = n;
    f.name = n.substr(0, n.size() - 4);
    std::string p = std::string(VEHCAN_DIR) + "/" + n;
    f.size = fs_size(p);
    FILE *fp = fopen(p.c_str(), "r");
    bool ours = false;   // nur Dateien mit H- oder T-Zeile oben (nicht LICENSE, LIESMICH …)
    for (int i = 0; fp && i < 12 && fgets(buf, LINE_BUF, fp); i++) {   // H-Zeile steht oben
      if (buf[0] == 'T' && buf[1] == '|') ours = true;
      if (buf[0] != 'H' || buf[1] != '|') continue;
      ours = true;
      char *fl[3];
      int k = split(buf, fl, 3);
      if (k > 1 && *fl[1]) f.name = trim(fl[1]);
      break;
    }
    if (fp) fclose(fp);
    if (ours) r.push_back(f);
  }
  free(buf);
  return r;
#endif
}

std::vector<VehCanType> vehcan_types(const std::string &file, std::string *err) {
  std::vector<VehCanType> r;
#if VEHCAN_NO_SD
  std::string txt;
  if (!file_text(file, txt)) {
    if (err) *err = tr("Datei fehlt");
    return r;
  }
  each_line(txt, [&](char *buf) {
    if (buf[0] != 'T' || buf[1] != '|') return true;
    char *fl[6];
    int n = split(buf, fl, 6);
    VehCanType t;
    t.key = trim(fl[1]);
    if (t.key.empty()) return true;
    t.name = n > 2 ? trim(fl[2]) : t.key;
    t.bitrate = n > 3 ? (uint32_t)(strtof(fl[3], nullptr) * 1000.0f + 0.5f) : 0;
    t.hint = n > 4 ? trim(fl[4]) : "";
    r.push_back(t);
    return r.size() < 200;
  });
  return r;
#else
  if (!sd_ok()) {
    if (err) *err = tr("Keine SD-Karte");
    return r;
  }
  if (!safe_name(file)) {
    if (err) *err = tr("Ungültiger Dateiname");
    return r;
  }
  FILE *f = fopen((std::string(VEHCAN_DIR) + "/" + file).c_str(), "r");
  char *buf = (char *)ps_alloc(LINE_BUF);
  if (!f || !buf) {
    if (err) *err = tr("Datei lässt sich nicht öffnen");
  } else {
    while (fgets(buf, LINE_BUF, f) && r.size() < 200) {
      if (buf[0] != 'T' || buf[1] != '|') continue;
      char *fl[6];
      int n = split(buf, fl, 6);
      VehCanType t;
      t.key = trim(fl[1]);
      if (t.key.empty()) continue;
      t.name = n > 2 ? trim(fl[2]) : t.key;
      t.bitrate = n > 3 ? (uint32_t)(strtof(fl[3], nullptr) * 1000.0f + 0.5f) : 0;
      t.hint = n > 4 ? trim(fl[4]) : "";
      r.push_back(t);
    }
  }
  free(buf);
  if (f) fclose(f);
  return r;
#endif
}

bool vehcan_point_known(const std::string &key) { return pt_of(key.c_str(), key.size()) >= 0; }

std::string vehcan_learn(const std::string &what, uint32_t bitrate) {
  if (!can_config().on) return can_off_text();
  std::lock_guard<std::mutex> l(s_mtx);
  uint32_t now = millis();
  if (what == "stopp") {
    learn_free();
    s_cand.clear();
    s_lmsg.clear();
    can_force_listen(s_cfg.on ? (s_br ? s_br : 500000) : 0);
    apply_tap();
    return "";
  }
  if (what == "suche") {
    if (s_lphase == 5) return "";
    learn_free();
    s_cand.clear();
    s_lphase = 5;
    s_lmsg = tr("Suche Bitrate …");
    s_job_probe = true;
    kick();
    return "";
  }
  if (what == "ruhe") {
    if (s_lphase == 5) return tr("Bitrate wird noch gesucht");
    LEnt *t = s_lt;
    if (!t) t = (LEnt *)ps_alloc(LSIZE * sizeof(LEnt));   // PSRAM, sonst intern (Satellit)
    if (!t) return tr("Kein Speicher für den Mitschnitt");
    s_lphase = 0;
    vTaskDelay(pdMS_TO_TICKS(5));
    memset(t, 0xFF, LSIZE * sizeof(LEnt));
    for (int i = 0; i < LSIZE; i++) t[i].n = 0;
    s_lids = 0;
    s_lframes = 0;
    s_cand.clear();
    uint32_t br = bitrate ? bitrate : s_lbr ? s_lbr : s_br ? s_br : 500000;
    if (!can_bitrate_ok(br)) br = 500000;
    s_lbr = br;
    can_force_listen(br);
    s_lt = t;
    s_lt0 = now;
    s_lphase = 1;
    s_lmsg.clear();
    apply_tap();
    return "";
  }
  if (what == "aktion") {
    if (s_lphase != 1) return tr("Erst die Ruhe aufnehmen");
    if (now - s_lt0 < 5000) return tr("Bitte mindestens 5 s Ruhe aufnehmen");
    if (s_lframes < 20) return tr("Noch keine Nachrichten empfangen – Bitrate oder Verkabelung prüfen (Zündung an?)");
    s_lphase = 2;
    s_lt0 = now;
    return "";
  }
  if (what == "zurueck") {   // Aktion ist erledigt: Stand merken, jetzt rueckgaengig machen
    if (s_lphase == 2) {
      s_lphase = 0;
      vTaskDelay(pdMS_TO_TICKS(5));
      LEnt *t = s_lt;
      for (int i = 0; t && i < LSIZE; i++)
        if (t[i].key != 0xFFFFFFFFu) memcpy(t[i].act, t[i].prev, 8);
      s_lphase = 3;
      s_lt0 = now;
      return "";
    }
    if (s_lphase == 3) {   // rueckgaengig ist erledigt: auswerten
      s_lphase = 0;
      vTaskDelay(pdMS_TO_TICKS(5));
      LEnt *t = s_lt;
      s_cand.clear();
      int many = 0;
      for (int i = 0; t && i < LSIZE; i++) {
        const LEnt &e = t[i];
        if (e.key == 0xFFFFFFFFu || !e.in_rest) continue;
        for (int b = 0; b < e.len && b < 8; b++) {
          uint8_t m = (uint8_t)((e.act[b] ^ e.base[b]) & ~(e.prev[b] ^ e.base[b]) & ~e.noisy[b]);
          for (int k = 0; m && k < 8; k++)
            if (m & (1 << k)) {
              if (s_cand.size() >= 24) {
                many++;
                continue;
              }
              VehCanCand c;
              c.id = e.key & 0x1FFFFFFF;
              c.ext = e.key >> 31;
              c.byte = (uint8_t)b;
              c.bit = (uint8_t)k;
              c.act = (e.act[b] >> k) & 1;
              s_cand.push_back(c);
            }
        }
      }
      s_lphase = 4;
      s_lmsg = s_cand.empty() ? tr("Kein Bit gefunden, das genau mit der Aktion umsprang. Nochmal mit längerer Ruhe versuchen – oder das Signal liegt auf einem anderen Bus.")
                              : many ? tr("Sehr viele Kandidaten – nur die ersten 24 gezeigt. Nochmal mit längerer Ruhe versuchen.") : "";
      return "";
    }
    return tr("Erst die Aktion durchführen");
  }
  return tr("Unbekannter Schritt");
}

VehCanLearn vehcan_learn_state() {
  VehCanLearn r;
  std::lock_guard<std::mutex> l(s_mtx);
  r.phase = s_lphase;
  r.bitrate = s_lbr ? s_lbr : can_forced();
  r.ids = s_lids;
  r.frames = s_lframes;
  r.secs = s_lphase ? (millis() - s_lt0) / 1000 : 0;
  r.msg = s_lmsg;
  r.cand = s_cand;
  LEnt *t = s_lt;
  if (t && s_lphase >= 2)
    for (int i = 0; i < LSIZE; i++)
      if (t[i].key != 0xFFFFFFFFu)
        for (int b = 0; b < 8; b++) r.noisy += __builtin_popcount(t[i].noisy[b]);
  return r;
}

std::string vehcan_learn_save(const std::string &point, size_t idx) {
  int pt = pt_of(point.c_str(), point.size());
  if (pt < 0) return tr("Unbekannter Punkt");
  if (PTS[pt].flags & PF_VALUE) return tr("Werte (Drehzahl, Tempo …) kann der Assistent nicht finden – nur Ein/Aus-Punkte");
#if !VEHCAN_NO_SD
  if (!sd_ok()) return tr("Keine SD-Karte");
#endif
  VehCanCand c;
  uint32_t br;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    if (idx >= s_cand.size()) return tr("Kandidat fehlt");
    c = s_cand[idx];
    br = s_lbr ? s_lbr : 500000;
  }
  char sline[96];
  snprintf(sline, sizeof(sline), c.ext ? "S|%s|%08lX|%u|1|i|=%u" : "S|%s|%03lX|%u|1|i|=%u", PTS[pt].key, (unsigned long)c.id,
           (unsigned)(c.byte * 8 + c.bit), c.act ? 1u : 0u);
#if VEHCAN_NO_SD
  std::string txt = own_get();
#else
  std::string path = std::string(VEHCAN_DIR) + "/" + VEHCAN_OWN_FILE;
  size_t len = 0;
  uint8_t *data = fs_exists(path) ? fs_read_all(path, 65536, len) : nullptr;
  std::string txt = data ? std::string((const char *)data, len) : std::string();
  if (data) heap_caps_free(data);
#endif
  if (txt.empty()) txt = "# Mit dem Mitschnitt-Assistenten angelegt (Simple Open Camper). Von Hand aenderbar.\nH|Eigene Fahrzeuge\n";
  // Zeilen durchgehen: Block "eigene" finden, alte Zeile fuer den Punkt entfernen, neue ans Blockende
  std::vector<std::string> lines;
  size_t p = 0;
  while (p < txt.size()) {
    size_t e = txt.find('\n', p);
    std::string ln = txt.substr(p, e == std::string::npos ? std::string::npos : e - p);
    if (!ln.empty() && ln.back() == '\r') ln.pop_back();
    lines.push_back(ln);
    if (e == std::string::npos) break;
    p = e + 1;
  }
  while (!lines.empty() && lines.back().empty()) lines.pop_back();
  std::string thead = std::string("T|") + VEHCAN_OWN_TYPE + "|";
  std::string tline = thead + tr("Eigenes Fahrzeug") + "|" + std::to_string(br / 1000) +
                      "|" + tr("Mit dem Mitschnitt-Assistenten angelegt");
  int tpos = -1;
  for (size_t i = 0; i < lines.size(); i++)
    if (lines[i].rfind(thead, 0) == 0) tpos = (int)i;
  if (tpos < 0) {
    lines.push_back(tline);
    tpos = (int)lines.size() - 1;
  } else {   // Bitrate in der Typzeile nachziehen
    char *fl[8];
    std::string cp = lines[tpos];
    std::vector<char> b(cp.begin(), cp.end());
    b.push_back(0);
    int n = split(b.data(), fl, 8);
    std::string nl = thead + (n > 2 ? fl[2] : tr("Eigenes Fahrzeug")) + "|" + std::to_string(br / 1000) + "|" + (n > 4 ? fl[4] : "");
    lines[tpos] = nl;
  }
  size_t end = tpos + 1;
  std::string sp = std::string("S|") + PTS[pt].key + "|";
  while (end < lines.size() && lines[end].rfind("T|", 0) != 0) {
    if (lines[end].rfind(sp, 0) == 0) lines.erase(lines.begin() + end);
    else end++;
  }
  lines.insert(lines.begin() + end, sline);
  std::string out;
  for (auto &l : lines) out += l + "\n";
#if VEHCAN_NO_SD
  {
    std::string e = own_put(out);
    if (!e.empty()) return e;
  }
  log_i("Fahrzeug-CAN: %s -> NVS (eigene.txt)", sline);
#else
  fs_mkdirs(VEHCAN_DIR);
  if (!fs_write(path, out.data(), out.size())) return tr("Speichern auf der SD-Karte fehlgeschlagen");
  remove((std::string(VEHCAN_DIR) + "/eigene.idx").c_str());
  log_i("Fahrzeug-CAN: %s -> %s", sline, path.c_str());
#endif
  std::lock_guard<std::mutex> l(s_mtx);
  if (s_cfg.on && s_cfg.file == VEHCAN_OWN_FILE && s_cfg.type == VEHCAN_OWN_TYPE) {
    s_job_load = true;
    kick();
  }
  return "";
}

// ---------------------------------------------------------------- serieller Befehl "fahrzeug"
void vehcan_debug(const char *arg) {
  while (*arg == ' ') arg++;
  if (*arg) {
    std::string a(arg), w = a.substr(0, a.find(' '));
    if (w == "speichern") {   // fahrzeug speichern <punkt> <nr>
      char pk[24] = {0};
      unsigned nr = 0;
      if (sscanf(arg + 9, "%23s %u", pk, &nr) != 2 || !nr) {
        log_printf("Aufruf: fahrzeug speichern <punkt> <Nr. des Kandidaten>\n");
        return;
      }
      std::string e = vehcan_learn_save(pk, nr - 1);
      log_printf("%s\n", e.empty() ? "Gespeichert in /panel/fahrzeug/eigene.txt (Typ \"eigene\")." : e.c_str());
      return;
    }
    uint32_t br = 0;
    if (w == "ruhe") br = (uint32_t)atoi(arg + 4) * 1000;
    std::string e = vehcan_learn(w == "fertig" ? "zurueck" : w, br);
    if (!e.empty()) {
      log_printf("%s\n", e.c_str());
      return;
    }
    if (w == "ruhe") log_printf("Ruhe wird aufgenommen: nichts am Fahrzeug tun (mind. 10 s), dann \"fahrzeug aktion\".\n");
    if (w == "aktion") log_printf("Jetzt die Aktion ausfuehren (z. B. Fahrertuer oeffnen), dann \"fahrzeug fertig\".\n");
    if (w == "suche") log_printf("Suche Bitrate (bis ~10 s) - danach \"fahrzeug\".\n");
    VehCanLearn s = vehcan_learn_state();
    if (w == "fertig" && s.phase == 3) log_printf("Jetzt rueckgaengig machen (Tuer wieder zu), dann nochmal \"fahrzeug fertig\".\n");
    if (s.phase == 4) {
      if (!s.msg.empty()) log_printf("%s\n", s.msg.c_str());
      for (size_t i = 0; i < s.cand.size(); i++) {
        const auto &c = s.cand[i];
        log_printf("  %2u) Kennung %s%lX  Byte %u Bit %u  (aktiv = %u)  -> Startbit %u\n", (unsigned)(i + 1), c.ext ? "x" : "0x",
                   (unsigned long)c.id, c.byte, c.bit, c.act, c.byte * 8 + c.bit);
      }
      if (!s.cand.empty()) log_printf("Uebernehmen: fahrzeug speichern <punkt> <Nr.>  (Punkte: zuendung, motor, tuer_fl, tuer_fr, tuer_hl, tuer_hr, schiebe_l, schiebe_r, heck, haube, verriegelt, handbremse, rueckwaerts)\n");
    }
    return;
  }
  VehCanCfg c = vehcan_cfg();
  VehCanInfo i = vehcan_info();
  log_printf("Fahrzeug-CAN: %s | Datei %s, Typ %s (%s) | %d Signale, %u kbit/s | Nachrichten %lu, davon passend %lu\n",
             c.on ? "an" : "aus", c.file.c_str(), c.type.c_str(), i.type_name.c_str(), i.sigs, (unsigned)(i.bitrate / 1000),
             (unsigned long)i.frames, (unsigned long)i.hits);
  log_printf("  Zustand: %s | CAN erzwungen nur mithoeren: %s\n", i.state.c_str(),
             can_forced() ? (std::to_string(can_forced() / 1000) + " kbit/s").c_str() : "nein");
  for (auto &v : vehcan_values()) {
    if (v.bin) log_printf("  %-12s %s\n", v.key.c_str(), !v.seen ? "-" : v.door ? (v.on ? "offen" : "zu") : (v.on ? "an" : "aus"));
    else log_printf("  %-12s %s %s\n", v.key.c_str(), v.seen ? String(v.value, 1).c_str() : "-", v.unit.c_str());
  }
  VehCanLearn s = vehcan_learn_state();
  if (s.phase) log_printf("  Assistent: Schritt %d, %u kbit/s, %d Kennungen, %lu Nachrichten, %s\n", s.phase,
                          (unsigned)(s.bitrate / 1000), s.ids, (unsigned long)s.frames, s.msg.c_str());
  log_printf("Assistent: fahrzeug suche | fahrzeug ruhe [kbit] | fahrzeug aktion | fahrzeug fertig | fahrzeug speichern <punkt> <Nr.> | fahrzeug stopp\n");
}

#if VEHCAN_NO_SD
// ---------------------------------------------------------------- Satellit: Punkte ans Panel weitergeben
void vehcan_sat_points(std::vector<SatPoint> &out) {
  for (auto &p : vc_points()) {
    p.idx = (uint8_t)(p.idx + VEHCAN_SAT_IDX_BASE);
    p.id = sat_point_id(p.kind, p.idx);
    out.push_back(p);
  }
}
uint32_t vehcan_sat_version() { return vc_version(); }
const char *vehcan_license() { return VEHCAN_LICENSE; }
#endif

#else   // ---------------------------------------------------------------- ausgebaut

void vehcan_begin() {}
VehCanCfg vehcan_cfg() { return VehCanCfg(); }
std::string vehcan_set_cfg(const VehCanCfg &) { return "nicht verfügbar"; }
VehCanInfo vehcan_info() { return VehCanInfo(); }
std::vector<VehCanVal> vehcan_values() { return {}; }
std::vector<VehCanFile> vehcan_files() { return {}; }
std::vector<VehCanType> vehcan_types(const std::string &, std::string *) { return {}; }
std::string vehcan_learn(const std::string &, uint32_t) { return "nicht verfügbar"; }
VehCanLearn vehcan_learn_state() { return VehCanLearn(); }
std::string vehcan_learn_save(const std::string &, size_t) { return "nicht verfügbar"; }
bool vehcan_point_known(const std::string &) { return false; }
void vehcan_debug(const char *) {}
#if VEHCAN_NO_SD
void vehcan_sat_points(std::vector<SatPoint> &) {}
uint32_t vehcan_sat_version() { return 0; }
const char *vehcan_license() { return ""; }
#endif

#endif
