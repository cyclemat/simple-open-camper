// Mastervolt MasterBus am CAN-Bus – siehe masterbus.h und docs/protokolle/mastervolt_masterbus.md.
// BETA, an keinem Mastervolt-Geraet getestet. Lesen; Schalten nur mit dem eigenen Schalter "Geraete schalten".
//
// 250 kbit/s, 29-Bit-Kennungen: Kennung = Klasse << 24 | Geraeteadresse (24 Bit, Bit 23 = "obere Haelfte").
//   04  Geraet meldet sich (8 Byte, von selbst, alle ein bis zwei Sekunden)
//   05  Lebenszeichen des Bus-Masters (0 Byte)
//   07 -> 06  Eigenschaften: [09,n] Text-Nr. (3 = Geraetename), [08,02] Zahl der Monitoring-Gruppen,
//             [30,lo,hi,seq] Text in Stuecken zu 4 Zeichen
//   19 -> 09 / 11 (gibt es nicht)   Gruppen des Reiters Monitoring: [28,g,0] Name, [07,g,0] Zahl der Felder (float),
//             [03,g,0,i] Feld-Nr.
//   18 -> 08 / 10 an Adresse | 800000   Feldeigenschaften: [02,f,0] Art, [28,f,0] Name, [2C,f,0] Einheit,
//             [26,f,0,o] Text der Auswahl o
//   18 -> 08 / 10 an die Adresse   Wert lesen: [f,0] -> [f,0,b0..b3] (float, 7FC00000 = kein Wert)
//   Feldeigenschaften fuers Schalten: [0B,f,0] bedienbar (Byte 4 != 0), [06/07/08,f,0] min/max/Schritt (float),
//             bei Auswahl [07] = Zahl der Auswahlen
//   18 an die Adresse   Wert schreiben: [f,0,b0..b3] (immer 4-Byte-float; an/aus = 1.0/0.0, Auswahl = Index), keine
//             Antwort -> neu lesen. Nach an/aus zusaetzlich "Bestaetigung" an Feld f+1: [f+1,0,ID>>24,ID,ID>>8,ID>>16]
//             mit der eigenen BusID (ID = Klasse << 24 | untere 18 Bit) – ohne sie schalten Relais-Ausgaenge nicht.
//   Nur Monitoring-Reiter, nur Stufe "End User" (keine Anmeldung), nur was das Geraet als bedienbar meldet.
// Antworten tragen keine Kennzeichnung der Anfrage – zugeordnet wird ueber Kennung und die ersten Nutzbytes.
#include "app_config.h"
#include "masterbus.h"
#if WITH_MASTERBUS
#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>
#include <map>
#include <math.h>
#include <mutex>
#include <vector>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t LOST_MS = 30000;       // Geraet meldet sich nicht mehr
const uint32_t MASTER_MS = 5000;      // so lange kein fremdes Lebenszeichen -> das Panel sendet es selbst
const int MAX_DEV = 20, MAX_FIELDS = 48, MAX_GROUPS = 24, MAX_SLOTS = 240;
const uint8_t OWN_CLASS = 0x1C;       // Produktklasse, die kein Mastervolt-Geraet nutzt (Quelle: PROTOCOL.md §3a)

enum : uint8_t { VIZ_FLOAT = 1, VIZ_GRAY = 2, VIZ_LIST = 3, VIZ_CHECK = 5, VIZ_TIME = 7 };

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};

struct Field {
  uint8_t id = 0, viz = 0, slot = 0, miss = 0;
  bool wr = false;           // das Geraet meldet das Feld als bedienbar (und Bereich bzw. Auswahl sind bekannt)
  int16_t opt = -1;          // Auswahl: Index, zu dem text gehoert
  float v = NAN;
  float mn = NAN, mx = NAN, st = NAN;   // Zahl: Bereich und Schritt laut Geraet (nur bei wr)
  uint32_t ms = 0;           // letzter Wert (millis), 0 = noch keiner
  uint32_t next = 0;         // stummes Feld: fruehestens dann wieder fragen
  std::string name, group, unit, text;
  std::string note;          // Ergebnis des letzten Schaltbefehls (leer = in Ordnung)
  uint32_t note_ms = 0;      // Hinweis gilt 60 s
  std::vector<std::string> opts;   // Auswahl: alle Texte (nur bei wr)
};
struct Dev {
  uint32_t addr = 0;
  uint8_t type = 0;
  uint8_t stage = 0;         // 0 neu, 1 eingelesen, 2 Einlesen gescheitert (spaeter nochmal)
  uint8_t tries = 0;         // gescheiterte Einlese-Versuche
  uint32_t seen = 0, retry = 0;
  std::string name;
  std::vector<Field> f;
};

MbusCfg s_cfg;
uint32_t s_ver = 1;
int s_sub = 0;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
SemaphoreHandle_t s_sem = nullptr;
std::vector<Dev> s_dev;
std::vector<uint32_t> s_slots;        // feste Nummer je Wert: (Adresse << 8 | Feld), Nummer = Stelle + 1
bool s_slots_dirty = false;
uint32_t s_own = 0;                   // eigene Adresse fuer das Lebenszeichen
uint32_t s_master_ms = 0;             // letztes fremdes Lebenszeichen
bool s_master_seen = false;
uint32_t s_req = 0, s_tmo = 0, s_txfail = 0;
uint32_t s_busy_addr = 0;             // wird gerade eingelesen (0 = keins)
uint32_t s_hb = 0;                    // letztes eigenes Lebenszeichen
struct WReq {                         // ein Schaltbefehl, den der Task ausfuehrt (nur er spricht mit dem Bus)
  bool pend = false;
  uint32_t addr = 0;
  uint8_t fid = 0;
  float v = 0;
  uint32_t ms = 0;                    // vorgemerkt um (millis) – aelter als WR_MAX_MS wird verworfen
} s_wr;
const uint32_t WR_MAX_MS = 5000;
uint32_t s_writes = 0, s_wfail = 0;

struct Pend {
  bool active = false, got = false, na = false;
  uint32_t ok = 0, nak = 0;
  uint8_t m[4] = {}, mlen = 0;
  int16_t idx3 = -1;
  uint8_t len = 0, d[8] = {};
} s_pend;

bool alive(const Dev &d) { return d.seen && millis() - d.seen < LOST_MS; }
Dev *find(uint32_t addr) {
  for (auto &d : s_dev)
    if (d.addr == addr) return &d;
  return nullptr;
}
float f32(const uint8_t *p) {
  float v;
  memcpy(&v, p, 4);
  return v;
}
bool differs(float a, float b) {
  if (isnan(a) != isnan(b)) return true;
  if (isnan(a)) return false;
  return fabsf(a - b) > 0.005f * (fabsf(b) > 1 ? fabsf(b) : 1.0f);
}

void set_value(Dev &d, Field &f, float v) {
  if (!f.ms || differs(f.v, v)) s_ver++;
  f.v = v;
  f.ms = millis();
  if (!f.ms) f.ms = 1;
  f.miss = 0;
  (void)d;
}

void on_frame(const CanFrame &fr) {
  if (!fr.ext || fr.rtr) return;
  const uint8_t cls = (fr.id >> 24) & 0x1F;
  const uint32_t addr = fr.id & 0x7FFFFF;
  Lock l;
  if (s_pend.active && !s_pend.got && (fr.id == s_pend.ok || fr.id == s_pend.nak) && fr.len >= s_pend.mlen &&
      memcmp(fr.data, s_pend.m, s_pend.mlen) == 0 && (s_pend.idx3 < 0 || (fr.len > 3 && fr.data[3] == s_pend.idx3))) {
    s_pend.got = true;
    s_pend.na = fr.id != s_pend.ok;
    s_pend.len = fr.len;
    memcpy(s_pend.d, fr.data, 8);
    if (s_sem) xSemaphoreGive(s_sem);
  }
  if (cls == 0x04 && !(fr.id & 0x800000) && fr.len == 8) {   // Geraet meldet sich (immer 8 Byte)
    Dev *d = find(addr);
    if (!d) {
      if ((int)s_dev.size() >= MAX_DEV) {   // voll: ein stummes Geraet verdraengen (nicht das, das gerade eingelesen wird)
        size_t k = 0;
        while (k < s_dev.size() && (alive(s_dev[k]) || s_dev[k].addr == s_busy_addr)) k++;
        if (k >= s_dev.size()) return;
        s_dev.erase(s_dev.begin() + k);
      }
      Dev n;
      n.addr = addr;
      n.type = fr.len ? fr.data[0] : 0;
      s_dev.push_back(n);
      d = &s_dev.back();
      s_ver++;
    }
    if (!alive(*d)) s_ver++;
    d->seen = millis();
    if (!d->seen) d->seen = 1;
  } else if (cls == 0x05) {   // Lebenszeichen eines anderen Masters (eigene Rahmen empfaengt das Panel nicht)
    s_master_ms = millis();
    s_master_seen = true;
  } else if (cls == 0x08 && !(fr.id & 0x800000) && fr.len == 6 && fr.data[1] == 0) {   // Wert (auch fuer andere Master)
    if (Dev *d = find(addr))
      for (auto &f : d->f)
        if (f.id == fr.data[0]) set_value(*d, f, f32(fr.data + 2));
  }
}

// Lebenszeichen des Bus-Masters, hoechstens einmal je Sekunde und nur, wenn kein anderer Master am Bus ist.
// Laeuft auch waehrend des Einlesens mit (aus xfer), sonst bliebe es dabei viele Sekunden aus.
void beat() {
  if (millis() - s_hb < 1000) return;
  s_hb = millis();
  bool other;
  {
    Lock l;
    other = s_master_seen && millis() - s_master_ms < MASTER_MS;
  }
  if (other || !s_own) return;
  CanFrame f;
  f.ext = true;
  f.id = (0x05u << 24) | s_own;
  f.len = 0;
  can_send(f);
}

// Eine Anfrage senden und auf die passende Antwort warten. false = keine Antwort / nicht gesendet.
// na = das Geraet antwortet "gibt es nicht".
bool xfer(uint32_t tx_id, const uint8_t *p, uint8_t n, uint32_t ok, uint32_t nak, uint8_t mlen, int idx3, uint8_t out[8],
          uint8_t *olen, bool *na, int tries = 3, uint32_t to_ms = 150) {
  for (int t = 0; t < tries && !s_stop; t++) {
    beat();
    xSemaphoreTake(s_sem, 0);
    {
      Lock l;
      s_pend = Pend();
      s_pend.ok = ok;
      s_pend.nak = nak;
      s_pend.mlen = mlen;
      memcpy(s_pend.m, p, mlen);
      s_pend.idx3 = (int16_t)idx3;
      s_pend.active = true;
    }
    CanFrame f;
    f.ext = true;
    f.id = tx_id;
    f.len = n;
    memcpy(f.data, p, n);
    s_req++;
    if (!can_send(f)) {
      s_txfail++;
      {
        Lock l;
        s_pend.active = false;
      }
      vTaskDelay(pdMS_TO_TICKS(50));
      return false;
    }
    xSemaphoreTake(s_sem, pdMS_TO_TICKS(to_ms));
    Lock l;
    s_pend.active = false;
    if (s_pend.got) {
      memcpy(out, s_pend.d, 8);
      if (olen) *olen = s_pend.len;
      if (na) *na = s_pend.na;
      return true;
    }
    s_tmo++;
  }
  return false;
}

// Eigenschaft (Klasse 07 -> 06). Die Ablehnung kommt von der oberen Adresshaelfte.
bool prop(uint32_t addr, const uint8_t *p, uint8_t n, uint8_t out[8], uint8_t *olen, int tries = 3) {
  bool na = false;
  if (!xfer((0x07u << 24) | addr, p, n, (0x06u << 24) | addr, (0x06u << 24) | addr | 0x800000, n, -1, out, olen, &na, tries))
    return false;
  return !na;
}

// Bytes ausserhalb von ASCII: gueltiges UTF-8 bleibt, alles andere wird als Latin-1 gelesen ("°C" kommt je nach
// Geraet so oder so). Steuerzeichen fallen weg.
std::string clean(const std::string &in) {
  std::string o;
  for (size_t i = 0; i < in.size(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c < 0x20) continue;
    if (c < 0x80) {
      o += (char)c;
      continue;
    }
    int n = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : 0;
    bool ok = n > 0;
    for (int k = 1; ok && k <= n; k++)
      if (i + k >= in.size() || ((uint8_t)in[i + k] & 0xC0) != 0x80) ok = false;
    if (ok) {
      o.append(in, i, n + 1);
      i += n;
    } else {
      o += (char)(0xC0 | (c >> 6));
      o += (char)(0x80 | (c & 0x3F));
    }
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  return o;
}

bool get_string(uint32_t addr, uint16_t sid, std::string &out) {
  std::string s;
  for (uint8_t seq = 0; seq < 16 && !s_stop; seq++) {
    uint8_t rq[4] = {0x30, (uint8_t)(sid & 0xFF), (uint8_t)(sid >> 8), seq}, d[8], n = 0;
    if (!prop(addr, rq, 4, d, &n)) return false;   // auch mittendrin: ein abgeschnittener Text ist kein Erfolg
    bool end = n < 8;
    for (int i = 4; i < n; i++) {
      if (!d[i]) {
        end = true;
        break;
      }
      s += (char)d[i];
    }
    if (end) break;
  }
  out = clean(s);
  return true;
}

uint8_t slot_of(uint32_t addr, uint8_t fid) {
  const uint32_t key = (addr << 8) | fid;
  for (size_t i = 0; i < s_slots.size(); i++)
    if (s_slots[i] == key) return (uint8_t)(i + 1);
  if ((int)s_slots.size() >= MAX_SLOTS) return 0;
  s_slots.push_back(key);
  s_slots_dirty = true;
  return (uint8_t)s_slots.size();
}
void save_slots() {
  std::vector<uint32_t> c;
  {
    Lock l;
    if (!s_slots_dirty) return;
    c = s_slots;
    s_slots_dirty = false;
  }
  Preferences p;
  if (p.begin("mbus", false)) {
    if (c.empty()) p.remove("slots");
    else p.putBytes("slots", c.data(), c.size() * 4);
    p.end();
  }
}

// Monitoring-Reiter eines Geraets einlesen (mehrere hundert Anfragen, je nach Geraet einige Sekunden).
bool discover(uint32_t addr, bool accept_gaps) {
  const uint32_t G_RQ = (0x19u << 24) | addr, G_OK = (0x09u << 24) | addr, G_NA = (0x11u << 24) | addr;
  const uint32_t hi = addr | 0x800000;
  const uint32_t P_RQ = (0x18u << 24) | hi, P_OK = (0x08u << 24) | hi, P_NA = (0x10u << 24) | hi;
  uint8_t d[8], n = 0;
  bool na = false;
  bool gaps = false;   // eine Antwort blieb aus (nicht: "gibt es nicht") -> spaeter nochmal einlesen
  std::map<uint16_t, std::string> strs;   // Texte wiederholen sich (Einheiten) – je Geraet nur einmal holen
  auto text = [&](uint16_t sid, std::string &out) {
    auto it = strs.find(sid);
    if (it != strs.end()) {
      out = it->second;
      return true;
    }
    if (!get_string(addr, sid, out)) {
      gaps = true;
      return false;
    }
    if (strs.size() < 96) strs[sid] = out;
    return true;
  };

  std::string dname;
  {
    uint8_t rq[2] = {0x09, 0x03};
    if (prop(addr, rq, 2, d, &n) && n >= 4) text((uint16_t)(d[2] | (d[3] << 8)), dname);
  }
  int groups = 0;
  {
    uint8_t rq[2] = {0x08, 0x02};
    if (!prop(addr, rq, 2, d, &n) || n < 4) return false;
    groups = d[2] | (d[3] << 8);
  }
  if (groups > MAX_GROUPS) groups = MAX_GROUPS;
  std::vector<Field> fields;
  for (int g = 0; g < groups && !s_stop && (int)fields.size() < MAX_FIELDS; g++) {
    uint8_t rq[4] = {0x07, (uint8_t)g, 0, 0};
    if (!xfer(G_RQ, rq, 3, G_OK, G_NA, 2, -1, d, &n, &na)) {
      gaps = true;
      continue;
    }
    if (na || n < 8) continue;
    float cf = f32(d + 4);
    if (isnan(cf) || cf < 1 || cf > 256) continue;   // manche Geraete melden unsinnige Zahlen (Quelle: PROTOCOL.md §5)
    int cnt = (int)cf;
    std::string gname;
    rq[0] = 0x28;
    if (xfer(G_RQ, rq, 3, G_OK, G_NA, 2, -1, d, &n, &na) && !na && n >= 6) text((uint16_t)(d[4] | (d[5] << 8)), gname);
    for (int i = 0; i < cnt && !s_stop && (int)fields.size() < MAX_FIELDS; i++) {
      uint8_t rf[4] = {0x03, (uint8_t)g, 0, (uint8_t)i};
      if (!xfer(G_RQ, rf, 4, G_OK, G_NA, 2, i, d, &n, &na)) {
        gaps = true;
        continue;
      }
      if (na || n < 6) continue;
      uint16_t fid = d[4] | (d[5] << 8);
      if (fid > 254) continue;
      bool dup = false;
      for (auto &x : fields) dup |= x.id == fid;
      if (dup) continue;
      Field f;
      f.id = (uint8_t)fid;
      f.group = gname;
      fields.push_back(f);
    }
  }
  // Zugriffsstufe nur LESEN (2-Byte-Form [08 19], Antwort [08 19 Stufe 00]); bedienbar nur auf Stufe 0 "End User".
  // Die 4- und 8-Byte-Form (Abmelden/Anmelden) sendet das Panel nie.
  bool user_level = false;
  {
    uint8_t rq[2] = {0x08, 0x19};
    if (!xfer((0x07u << 24) | addr, rq, 2, (0x06u << 24) | addr, (0x06u << 24) | addr | 0x800000, 2, -1, d, &n, &na))
      gaps = true;
    else user_level = !na && n >= 3 && d[2] == 0;
  }
  std::vector<Field> keep;
  for (auto &f : fields) {
    if (s_stop) return false;
    uint8_t rq[3] = {0x02, f.id, 0};
    if (!xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na)) {
      gaps = true;
      continue;
    }
    if (na || n < 5) continue;
    f.viz = d[4];
    if (f.viz != VIZ_FLOAT && f.viz != VIZ_GRAY && f.viz != VIZ_LIST && f.viz != VIZ_CHECK && f.viz != VIZ_TIME) continue;
    rq[0] = 0x28;
    if (xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na) && !na && n >= 6) {
      uint16_t sid = d[4] | (d[5] << 8);
      if (sid) text(sid, f.name);
    }
    if (f.name.empty()) {
      char b[16];
      snprintf(b, sizeof(b), "%u", (unsigned)f.id);
      f.name = b;
    }
    if (f.viz == VIZ_FLOAT || f.viz == VIZ_GRAY) {   // Einheit fehlt oft ganz – nur ein Versuch
      rq[0] = 0x2C;
      if (xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na, 1) && !na && n >= 6) {
        uint16_t sid = d[4] | (d[5] << 8);
        if (sid) text(sid, f.unit);
      }
    }
    // Bedienbar? (nur Lesen der Eigenschaft – geschrieben wird erst mit "Geraete schalten"). Zahl braucht Bereich und
    // Schritt, Auswahl alle Texte – fehlt etwas, bleibt das Feld nur zum Lesen.
    // Nur auf Stufe "End User" (user_level) – hoeher angemeldet gaebe 0x0B mehr frei. Bleibt eine Antwort aus, wird
    // neu eingelesen (gaps), damit ein Feld nicht wegen einer verlorenen Antwort still nur lesbar bleibt.
    if (user_level && (f.viz == VIZ_FLOAT || f.viz == VIZ_LIST || f.viz == VIZ_CHECK)) {
      rq[0] = 0x0B;
      if (!xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na, 2)) gaps = true;
      else f.wr = !na && n >= 5 && d[4] != 0;
      auto fprop = [&](uint8_t op, float &out) {
        rq[0] = op;
        if (!xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na, 2)) {
          gaps = true;
          return false;
        }
        if (na || n < 8) return false;
        out = f32(d + 4);
        return !isnan(out) && !isinf(out);
      };
      if (f.wr && f.viz == VIZ_FLOAT)
        f.wr = fprop(0x06, f.mn) && fprop(0x07, f.mx) && fprop(0x08, f.st) && f.mn < f.mx && f.st >= 0 && f.mx - f.mn < 1e6f;
      if (f.wr && f.viz == VIZ_LIST) {
        float cnt = NAN;
        f.wr = fprop(0x07, cnt) && cnt >= 1 && cnt <= 16;
        for (int o = 0; f.wr && o < (int)cnt && !s_stop; o++) {
          uint8_t ro[4] = {0x26, f.id, 0, (uint8_t)o};
          std::string t;
          if (xfer(P_RQ, ro, 4, P_OK, P_NA, 2, o, d, &n, &na, 2) && !na && n >= 6) {
            uint16_t sid = d[4] | (d[5] << 8);
            if (sid && !get_string(addr, sid, t)) t.clear();   // fehlt ein Text: nur dieses Feld bleibt nur lesbar
          }
          if (t.empty()) f.wr = false;   // ohne Text keine sichere Auswahl
          for (auto &x : f.opts) f.wr &= x != t;   // doppelte Texte: Auswahl waere nicht eindeutig
          f.opts.push_back(t);
        }
        if (!f.wr) f.opts.clear();
      }
    }
    keep.push_back(f);
  }
  if (gaps && !accept_gaps) return false;   // unvollstaendig: nichts uebernehmen, der Task versucht es nochmal
  Lock l;
  Dev *dv = find(addr);
  if (!dv) return false;
  for (auto &f : keep) f.slot = slot_of(addr, f.id);
  if (dname.empty()) {
    char b[24];
    snprintf(b, sizeof(b), "MasterBus %06lX", (unsigned long)addr);
    dname = b;
  }
  dv->name = dname;
  dv->f = std::move(keep);
  dv->stage = 1;
  s_ver++;
  return true;
}

std::string time_text(float t) {
  if (isnan(t) || isinf(t) || t < 0) return "";
  uint32_t s = (uint32_t)t;
  char b[24];
  if (s >= 86400) snprintf(b, sizeof(b), "%lu d %02lu:%02lu", (unsigned long)(s / 86400), (unsigned long)(s % 86400 / 3600),
                           (unsigned long)(s % 3600 / 60));
  else snprintf(b, sizeof(b), "%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s % 3600 / 60));
  return b;
}

// Einen Wert abfragen; bei Auswahlfeldern den Text der Auswahl nachholen.
void poll_field(uint32_t addr, uint8_t fid) {
  uint8_t rq[2] = {fid, 0}, d[8], n = 0;
  bool na = false;
  bool ok = xfer((0x18u << 24) | addr, rq, 2, (0x08u << 24) | addr, (0x10u << 24) | addr, 2, -1, d, &n, &na, 1, 300);
  uint8_t viz = 0;
  int want = -1;
  {
    Lock l;
    Dev *dv = find(addr);
    if (!dv) return;
    for (auto &f : dv->f) {
      if (f.id != fid) continue;
      if (ok && !na && n >= 6) set_value(*dv, f, f32(d + 2));
      else if (++f.miss > 5) {   // antwortet nicht: nur noch selten fragen
        f.miss = 6;
        f.next = millis() + 30000;
      }
      viz = f.viz;
      if (viz == VIZ_LIST && f.ms && !isnan(f.v) && (int)lroundf(f.v) != f.opt) want = (int)lroundf(f.v);
      if (viz == VIZ_TIME && f.ms) f.text = time_text(f.v);
    }
  }
  if (want < 0 || want > 255) return;
  const uint32_t hi = addr | 0x800000;
  uint8_t ro[4] = {0x26, fid, 0, (uint8_t)want};
  std::string label;
  if (xfer((0x18u << 24) | hi, ro, 4, (0x08u << 24) | hi, (0x10u << 24) | hi, 2, want, d, &n, &na, 2) && !na && n >= 6) {
    uint16_t sid = d[4] | (d[5] << 8);
    if (sid) get_string(addr, sid, label);
  }
  if (label.empty()) {
    char b[12];
    snprintf(b, sizeof(b), "%d", want);
    label = b;
  }
  Lock l;
  if (Dev *dv = find(addr))
    for (auto &f : dv->f)
      if (f.id == fid) {
        f.opt = (int16_t)want;
        f.text = label;
        s_ver++;
      }
}

bool send6(uint32_t id, const uint8_t *p) {
  CanFrame f;
  f.ext = true;
  f.id = id;
  f.len = 6;
  memcpy(f.data, p, 6);
  s_req++;
  if (can_send(f)) return true;
  s_txfail++;
  return false;
}

void note(uint32_t addr, uint8_t fid, const char *txt) {
  Lock l;
  if (Dev *dv = find(addr))
    for (auto &f : dv->f)
      if (f.id == fid) {
        if (f.note != (txt ? txt : "")) s_ver++;
        f.note = txt ? txt : "";
        f.note_ms = millis();
      }
}

// Den vorgemerkten Schaltbefehl ausfuehren (nur aus dem Task). Alles wird hier noch einmal geprueft.
void do_write() {
  WReq w;
  uint8_t viz = 0;
  bool named_next = false;
  {
    Lock l;
    w = s_wr;
    s_wr.pend = false;
    if (!w.pend) return;
    Dev *dv = find(w.addr);
    Field *fp = nullptr;
    if (dv && dv->stage == 1 && alive(*dv))
      for (auto &f : dv->f)
        if (f.id == w.fid) fp = &f;
    if (!s_cfg.on || !s_cfg.tx || !s_cfg.ctl || !fp || !fp->wr) return;
    viz = fp->viz;
    for (auto &f : dv->f)   // Platz der Bestaetigung (Feld + 1) ist ein bekanntes, benanntes Feld -> nicht schalten
      if (f.id == w.fid + 1 && !f.name.empty() && f.name != std::to_string(f.id)) named_next = true;
    if (find(s_own) && alive(*find(s_own))) named_next = true;   // eigene Adresse ist am Bus vergeben: nie schalten
  }
  auto refuse = [&](const char *why, const char *txt) {
    s_wfail++;
    log_w("MasterBus: Schaltbefehl %06lX Feld %u nicht gesendet: %s", (unsigned long)w.addr, (unsigned)w.fid, why);
    note(w.addr, w.fid, tr(txt));
  };
  if (millis() - w.ms > WR_MAX_MS) return refuse("zu alt", "Nicht gesendet – zu spät, bitte nochmal");
  uint8_t d[8], n = 0;
  bool na = false;
  // Zugriffsstufe direkt vor dem Senden lesen (nur die 2-Byte-Leseform): nur Stufe 0 "End User"
  {
    uint8_t rq[2] = {0x08, 0x19};
    if (!xfer((0x07u << 24) | w.addr, rq, 2, (0x06u << 24) | w.addr, (0x06u << 24) | w.addr | 0x800000, 2, -1, d, &n, &na))
      return refuse("Zugriffsstufe ohne Antwort", "Nicht gesendet – Gerät antwortet nicht");
    if (na || n < 3 || d[2] != 0)
      return refuse("Geraet nicht auf Stufe End User", "Nicht gesendet – Gerät ist höher angemeldet (z. B. MasterAdjust)");
  }
  const bool sw = viz == VIZ_CHECK;
  if (sw) {   // Platz der Bestaetigung (Feld + 1): im Zweifel nicht schalten
    if (w.fid == 0xFF) named_next = true;
    const uint32_t hi = w.addr | 0x800000;
    const uint32_t P_RQ = (0x18u << 24) | hi, P_OK = (0x08u << 24) | hi, P_NA = (0x10u << 24) | hi;
    uint8_t rq[3] = {0x02, (uint8_t)(w.fid + 1), 0};
    if (!named_next) {
      if (!xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na, 3)) named_next = true;   // keine Antwort: unklar
      else if (!na) {   // Feld + 1 gibt es: nur ein Feld ohne Namen darf die Bestaetigung bekommen
        rq[0] = 0x28;
        if (!xfer(P_RQ, rq, 3, P_OK, P_NA, 2, -1, d, &n, &na, 3)) named_next = true;
        else if (!na) {
          if (n < 6) named_next = true;
          else if (uint16_t sid = d[4] | (d[5] << 8)) {
            std::string t;
            if (!get_string(w.addr, sid, t) || !t.empty()) named_next = true;
          }
        }
      }
    }
    if (named_next) return refuse("Feld + 1 belegt oder unklar", "Nicht gesendet – das Gerät lässt sich so nicht schalten");
  }
  {   // waehrend der Pruefungen ausgeschaltet? Dann nichts senden.
    Lock l;
    if (!s_cfg.on || !s_cfg.tx || !s_cfg.ctl) return;
  }
  uint8_t p[6] = {w.fid, 0};
  const float v = sw ? (w.v != 0 ? 1.0f : 0.0f) : w.v;
  memcpy(p + 2, &v, 4);
  uint32_t ms0 = 0;
  {
    Lock l;
    if (Dev *dv = find(w.addr))
      for (auto &f : dv->f)
        if (f.id == w.fid) ms0 = f.ms;
  }
  bool ok = send6((0x18u << 24) | w.addr, p);
  if (ok && sw) {
    const uint32_t bus_id = (((s_own >> 18) & 0x1F) << 24) | (s_own & 0x3FFFF);
    uint8_t c[6] = {(uint8_t)(w.fid + 1), 0, (uint8_t)(bus_id >> 24), (uint8_t)bus_id, (uint8_t)(bus_id >> 8),
                    (uint8_t)(bus_id >> 16)};
    vTaskDelay(pdMS_TO_TICKS(20));
    ok = send6((0x18u << 24) | w.addr, c);
  }
  s_writes++;
  if (!ok) return refuse("CAN-Senden gescheitert", "Nicht gesendet – CAN-Bus prüfen");
  // Keine Antwort auf das Schreiben: neu lesen, bis zu fuenfmal (Relais melden anfangs oft noch den alten Wert)
  bool got = false, same = false;
  for (int k = 0; k < 5 && !same && !s_stop; k++) {
    vTaskDelay(pdMS_TO_TICKS(k ? 200 : 300));
    poll_field(w.addr, w.fid);
    Lock l;
    if (Dev *dv = find(w.addr))
      for (auto &f : dv->f)
        if (f.id == w.fid && f.ms != ms0) {
          got = true;
          same = sw ? (!isnan(f.v) && (f.v != 0) == (v != 0)) : !differs(f.v, v);
        }
  }
  if (!same) s_wfail++;
  note(w.addr, w.fid, same ? nullptr : got ? tr("Gerät meldet einen anderen Wert zurück") : tr("Keine Rückmeldung vom Gerät"));
}

void task(void *) {
  while (!s_stop) {
    const uint32_t cycle = millis();
    bool tx;
    {
      Lock l;
      tx = s_cfg.tx;
    }
    CanStatus cs = can_status();
    CanConfig cc = can_config();
    if (!tx || !cs.running || cc.bitrate != 250000 || cc.listen_only || can_forced()) {   // dann nichts senden
      {
        Lock l;
        s_wr.pend = false;   // ein vorgemerkter Befehl wird nicht spaeter nachgeholt
      }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    beat();
    do_write();
    // 1) neue Geraete einlesen
    uint32_t todo = 0;
    {
      Lock l;
      for (auto &d : s_dev)
        if (alive(d) && (d.stage == 0 || (d.stage == 2 && (int32_t)(millis() - d.retry) > 0))) {
          todo = d.addr;
          break;
        }
      s_busy_addr = todo;
    }
    if (todo) {
      bool last = false;   // dritter Versuch: auch ein lueckenhaftes Ergebnis nehmen
      {
        Lock l;
        Dev *d = find(todo);
        last = d && d->tries >= 2;
      }
      bool ok = discover(todo, last);
      {
        Lock l;
        s_busy_addr = 0;
        if (Dev *d = find(todo))
          if (!ok) {
            d->stage = 2;
            d->retry = millis() + 30000;
            if (d->tries < 255) d->tries++;
          }
      }
      save_slots();
      continue;
    }
    // 2) Werte reihum abfragen
    std::vector<std::pair<uint32_t, uint8_t>> q;
    {
      Lock l;
      for (auto &d : s_dev) {
        if (d.stage != 1 || !alive(d)) continue;
        for (auto &f : d.f)
          if (f.slot && (f.miss <= 5 || (int32_t)(millis() - f.next) > 0)) q.push_back({d.addr, f.id});
      }
    }
    for (auto &x : q) {
      if (s_stop) break;
      beat();
      do_write();   // ein Schaltbefehl wartet nicht auf die ganze Runde
      poll_field(x.first, x.second);
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    while (!s_stop && millis() - cycle < 2000) {
      beat();
      do_write();
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
  {
    Lock l;
    s_task = nullptr;
  }
  vTaskDelete(nullptr);
}

uint8_t class_of_unit(const std::string &u) {
  if (u == "V") return SC_VOLTAGE;
  if (u == "A") return SC_CURRENT;
  if (u == "W" || u == "kW") return SC_POWER;
  if (u == "\xC2\xB0" "C") return SC_TEMP;
  return SC_NONE;
}

std::vector<SatPoint> mb_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_cfg.on) return r;
  size_t cnt = 0;
  for (auto &d : s_dev)
    if (d.stage == 1) cnt += d.f.size();
  r.reserve(cnt);
  for (auto &d : s_dev) {
    if (d.stage != 1) continue;
    std::string dn = d.name;
    for (auto &o : s_dev)   // zwei gleiche Geraete: Adresse anhaengen, damit die Namen eindeutig bleiben
      if (&o != &d && o.stage == 1 && o.name == d.name) {
        char b[8];
        snprintf(b, sizeof(b), " %04lX", (unsigned long)(d.addr & 0xFFFF));
        dn += b;
        break;
      }
    const bool live = alive(d);
    for (auto &f : d.f) {
      if (!f.slot) continue;
      SatPoint p;
      const bool ctl = s_cfg.ctl && s_cfg.tx && f.wr;   // "Geraete schalten" an und das Geraet meldet es als bedienbar
      // Die Art haengt nur am Geraet (wr), nicht am Schalter "Geraete schalten" – sonst wechselte die Kennung
      // input<n>/switch<n> und Kacheln/Regeln verloren den Punkt. Ohne "Geraete schalten" lehnt mb_sw ab.
      p.kind = f.viz == VIZ_CHECK ? (f.wr ? SP_SWITCH : SP_INPUT) : SP_ANALOG;
      p.idx = f.slot;
      p.id = sat_point_id(p.kind, p.idx);
      bool dup = false;   // gleicher Feldname in mehreren Gruppen: Gruppe davor
      for (auto &o : d.f) dup |= &o != &f && o.name == f.name;
      p.name = dn + " " + (dup && !f.group.empty() ? f.group + " " : "") + f.name;
      p.unit = f.unit;
      p.cls = f.viz == VIZ_CHECK ? SC_ONOFF : class_of_unit(f.unit);
      if (ctl && f.viz == VIZ_CHECK) p.confirm_off = true;
      if (ctl && f.viz == VIZ_FLOAT) p.ctl = SPC_NUMBER;
      const bool fresh = live && f.ms && millis() - f.ms < LOST_MS;
      p.age_s = f.ms ? (int32_t)((millis() - f.ms) / 1000) : -1;
      if (!fresh) {
        p.status = tr("Kein Empfang");
      } else if (f.viz == VIZ_CHECK) {
        p.on = !isnan(f.v) && f.v != 0;
        p.value = p.on ? 1 : 0;
        p.ok = !isnan(f.v);   // "kein Wert" ist nicht "aus"
        if (!p.ok) p.status = tr("Kein Wert");
      } else if (f.viz == VIZ_LIST || f.viz == VIZ_TIME) {
        p.ctl = ctl && f.viz == VIZ_LIST ? SPC_SELECT : SPC_TEXT;
        p.status = f.text;
        p.ok = !f.text.empty();
      } else {
        p.value = f.v;
        p.ok = !isnan(f.v);
        if (!p.ok) p.status = tr("Kein Wert");
      }
      if (ctl && !f.note.empty() && millis() - f.note_ms < 60000)
        p.status = p.ctl == SPC_SELECT && !p.status.empty() ? p.status + " – " + f.note : f.note;
      r.push_back(std::move(p));
    }
  }
  return r;
}
uint32_t mb_version() { return s_ver; }

// Feld zur Nummer eines Punkts (unter Lock). nullptr = gibt es nicht.
Field *field_of_slot(uint8_t idx, Dev **dev) {
  for (auto &d : s_dev)
    if (d.stage == 1)
      for (auto &f : d.f)
        if (f.slot == idx) {
          if (dev) *dev = &d;
          return &f;
        }
  return nullptr;
}

bool queue_write(uint8_t idx, uint8_t viz, float v, std::string *err) {
  Lock l;
  Dev *d = nullptr;
  Field *f = field_of_slot(idx, &d);
  const char *e = nullptr;
  if (!s_cfg.on || !s_cfg.tx || !s_cfg.ctl) e = "Schalten ist für MasterBus nicht erlaubt (Einstellungen > CAN-Bus)";
  else if (!f || f->viz != viz || !f->wr) e = "Dieser Wert lässt sich nicht bedienen";
  else if (!s_task || !alive(*d)) e = "Gerät nicht erreichbar";
  else if (s_wr.pend) e = "Der vorige Befehl läuft noch";
  else if (s_busy_addr) e = "Ein Gerät wird gerade eingelesen – bitte gleich nochmal";
  else if (viz == VIZ_CHECK && (!f->ms || isnan(f->v))) e = "Zustand noch nicht gelesen";
  if (!e) {
    CanStatus cs = can_status();
    CanConfig cc = can_config();
    if (!cs.running || cc.bitrate != 250000 || cc.listen_only || can_forced()) e = "Nicht gesendet – CAN-Bus prüfen";
  }
  if (e) {
    if (err) *err = tr(e);
    return false;
  }
  s_wr.pend = true;
  s_wr.addr = d->addr;
  s_wr.fid = f->id;
  s_wr.v = v;
  s_wr.ms = millis();
  f->note.clear();
  s_ver++;
  return true;
}
bool mb_sw(uint8_t idx, bool on, std::string *err) { return queue_write(idx, VIZ_CHECK, on ? 1 : 0, err); }
bool mb_ctl(SatPointKind k, uint8_t idx, PointCtl &out) {
  if (k != SP_ANALOG) return false;
  Lock l;
  Field *f = field_of_slot(idx, nullptr);
  if (!f || !f->wr || !s_cfg.ctl || !s_cfg.tx || (f->viz != VIZ_FLOAT && f->viz != VIZ_LIST)) return false;
  out.settable = f->ms != 0 && !isnan(f->v);
  if (f->viz == VIZ_FLOAT) {
    out.ctl = SPC_NUMBER;
    out.value = f->v;
    out.vmin = f->mn;
    out.vmax = f->mx;
    out.step = f->st > 0 ? f->st : (f->mx - f->mn) / 100;
    out.unit = f->unit;
  } else {
    out.ctl = SPC_SELECT;
    out.text = f->text;
    out.opts = f->opts;
  }
  return true;
}
bool mb_cmd(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) {
  if (k != SP_ANALOG || what != 'v') return false;
  uint8_t viz;
  float v = NAN;
  {
    Lock l;
    Field *f = field_of_slot(idx, nullptr);
    if (!f || !f->wr) {
      if (err) *err = tr("Dieser Wert lässt sich nicht bedienen");
      return false;
    }
    viz = f->viz;
    if (viz == VIZ_LIST) {
      for (size_t i = 0; i < f->opts.size(); i++)
        if (f->opts[i] == value) v = (float)i;
    } else if (viz == VIZ_FLOAT) {
      char *end = nullptr;
      float x = strtof(value.c_str(), &end);
      const float tol = f->st > 0 ? f->st : 1e-4f;   // Schieber-Raster der Oberflaeche darf einen Schritt drueber liegen
      if (end != value.c_str() && !isnan(x) && !isinf(x) && x >= f->mn - tol && x <= f->mx + tol) {
        if (f->st > 0) x = f->mn + roundf((x - f->mn) / f->st) * f->st;
        v = x < f->mn ? f->mn : x > f->mx ? f->mx : x;
      }
    }
    if (isnan(v)) {
      if (err) *err = tr("Wert außerhalb des Bereichs");
      return false;
    }
  }
  return queue_write(idx, viz, v, err);
}
const PtExt MB_EXT = {MBUS_SAT_ID, "Mastervolt MasterBus (CAN)", mb_points, mb_version, mb_sw, nullptr, mb_ctl, mb_cmd};

void apply() {
  bool on, tx;
  {
    Lock l;
    on = s_cfg.on;
    tx = s_cfg.on && s_cfg.tx;
  }
  if (on) {
    if (!s_sem) s_sem = xSemaphoreCreateBinary();
    if (!s_sub) s_sub = can_subscribe(0, 0, on_frame, "MasterBus");   // alles; on_frame nimmt nur 29-Bit-Rahmen
  }
  if (tx && s_sem) {   // der Task laeuft nur, solange das Panel abfragen soll – Mitzaehlen der Geraete braucht ihn nicht
    if (!s_task) {
      s_stop = false;
      if (xTaskCreate(task, "masterbus", 5120, nullptr, 3, &s_task) != pdPASS) s_task = nullptr;
    }
  } else {
    s_stop = true;
    for (int i = 0; i < 40 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(50));
  }
  if (!on) {
    if (s_sub) {
      can_unsubscribe(s_sub);
      s_sub = 0;
    }
    Lock l;
    s_dev.clear();
    s_dev.shrink_to_fit();
    s_master_seen = false;
    s_ver++;
  }
}

}   // namespace

void masterbus_begin() {
  Preferences p;
  if (p.begin("mbus", false)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.tx = p.getBool("tx", false);
    s_cfg.ctl = s_cfg.tx && p.getBool("ctl", false);
    size_t n = p.getBytesLength("slots");
    if (n >= 4 && n <= MAX_SLOTS * 4) {
      s_slots.resize(n / 4);
      p.getBytes("slots", s_slots.data(), n);
    }
    uint32_t low = p.getULong("own", 0) & 0x3FFFF;
    if (!low) {
      low = (esp_random() & 0x3FFFF) | 1;
      p.putULong("own", low);
    }
    s_own = ((uint32_t)OWN_CLASS << 18) | low;
    p.end();
  }
  if (!s_own) s_own = ((uint32_t)OWN_CLASS << 18) | (esp_random() & 0x3FFFF) | 1;   // Einstellungsspeicher nicht lesbar
  pt_ext_add(&MB_EXT);
  apply();
}
MbusCfg masterbus_cfg() {
  Lock l;
  return s_cfg;
}
void masterbus_set_cfg(const MbusCfg &c) {
  {
    Lock l;
    s_cfg = c;
    if (!s_cfg.on) s_cfg.tx = false;
    if (!s_cfg.tx) s_cfg.ctl = false;
    if (!s_cfg.ctl) s_wr.pend = false;
    s_ver++;
  }
  Preferences p;
  if (p.begin("mbus", false)) {
    p.putBool("on", c.on);
    p.putBool("tx", c.on && c.tx);
    p.putBool("ctl", c.on && c.tx && c.ctl);
    p.end();
  }
  apply();
}
int masterbus_devices() {
  Lock l;
  int n = 0;
  for (auto &d : s_dev) n += alive(d);
  return n;
}
int masterbus_fields() {
  Lock l;
  int n = 0;
  for (auto &d : s_dev)
    if (d.stage == 1)
      for (auto &f : d.f) n += f.slot != 0;
  return n;
}
std::string masterbus_status() {
  MbusCfg c = masterbus_cfg();
  if (!c.on) return "";
  CanStatus cs = can_status();
  if (!cs.running) return tr("CAN-Bus läuft nicht");
  if (can_config().bitrate != 250000) return tr("MasterBus braucht 250 kbit/s");
  if (c.tx && (can_config().listen_only || can_forced())) return tr("CAN-Bus steht auf „nur mithören“ – das Panel kann nicht abfragen");
  int nd = masterbus_devices();
  if (!nd)
    return c.tx ? tr("Noch kein Gerät gehört")
                : tr("Noch kein Gerät gehört – ohne Mastervolt-Bedienpanel am Bus „Geräte abfragen“ einschalten");
  char b[96];
  if (!c.tx) {
    snprintf(b, sizeof(b), tr("%d Geräte gehört – zum Lesen der Werte „Geräte abfragen“ einschalten"), nd);
    return b;
  }
  uint32_t busy;
  {
    Lock l;
    busy = s_busy_addr;
  }
  if (busy) snprintf(b, sizeof(b), tr("%d Geräte, liest gerade ein Gerät ein …"), nd);
  else snprintf(b, sizeof(b), tr("%d Geräte, %d Werte"), nd, masterbus_fields());
  return b;
}
void masterbus_debug(const char *arg) {
  if (arg && !strcmp(arg, "neu")) {   // Zuordnung Wert -> Nummer loeschen (Kacheln zeigen danach evtl. andere Werte)
    {
      Lock l;
      s_slots.clear();
      s_slots_dirty = true;
      s_cfg.ctl = false;   // Nummern zeigen danach evtl. auf andere Felder: Schalten neu freigeben lassen
      s_wr.pend = false;
      for (auto &d : s_dev) {
        d.stage = 0;
        d.f.clear();
      }
      s_ver++;
    }
    save_slots();
    {
      Preferences p;
      if (p.begin("mbus", false)) {
        p.putBool("ctl", false);
        p.end();
      }
    }
    log_printf("MasterBus: Zuordnung geloescht, Geraete werden neu eingelesen. \"Geraete schalten\" ist jetzt AUS –\n"
               "  Kacheln und Regeln pruefen, dann in der Weboberflaeche wieder einschalten.\n");
    return;
  }
  Lock l;
  log_printf("MasterBus: %s, abfragen %s, schalten %s, eigene Adresse %06lX, anderer Master %s\n", s_cfg.on ? "an" : "aus",
             s_cfg.tx ? "ja" : "nein", s_cfg.ctl ? "ja" : "nein", (unsigned long)s_own,
             s_master_seen && millis() - s_master_ms < MASTER_MS ? "ja" : "nein (Panel sendet das Lebenszeichen)");
  log_printf("  Anfragen %lu, ohne Antwort %lu, nicht gesendet %lu, Nummern vergeben %u von %d\n", (unsigned long)s_req,
             (unsigned long)s_tmo, (unsigned long)s_txfail, (unsigned)s_slots.size(), MAX_SLOTS);
  log_printf("  Schaltbefehle %lu, davon nicht bestaetigt/abgelehnt %lu\n", (unsigned long)s_writes, (unsigned long)s_wfail);
  if (s_task) log_printf("  Task laeuft, Stack-Reserve %u Byte\n", (unsigned)uxTaskGetStackHighWaterMark(s_task));
  for (auto &d : s_dev) {
    log_printf("  %06lX Typ %02X \"%s\": %s, %s, %u Werte\n", (unsigned long)d.addr, d.type, d.name.c_str(),
               alive(d) ? "meldet sich" : "stumm",
               d.stage == 1 ? "eingelesen" : d.stage == 2 ? "Einlesen gescheitert" : "noch nicht eingelesen",
               (unsigned)d.f.size());
    for (auto &f : d.f) {
      log_printf("    Feld %3u Art %u Nr. %3u [%s] %s = %.3f %s %s%s\n", f.id, f.viz, f.slot, f.group.c_str(),
                 f.name.c_str(), f.v, f.unit.c_str(), f.text.c_str(), f.ms ? "" : " (noch kein Wert)");
      if (f.wr)
        log_printf("      bedienbar%s%s\n", f.viz == VIZ_FLOAT ? (" " + std::to_string(f.mn) + " .. " + std::to_string(f.mx) +
                                                              " Schritt " + std::to_string(f.st)).c_str()
                                                         : f.viz == VIZ_LIST ? (" " + std::to_string(f.opts.size()) + " Auswahlen").c_str() : "",
                   f.note.empty() ? "" : (" – " + f.note).c_str());
    }
  }
}

#endif
