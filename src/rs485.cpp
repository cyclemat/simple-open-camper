// RS485 am Panel – siehe rs485.h. Beta: an echter Hardware noch nicht getestet.
#include "app_config.h"
#include "panel_pins.h"
#include "rs485.h"

#if WITH_RS485
#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>
#include <map>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "ars_sniff.h"   // ArSilicii-Mitschnitt (Befehl "ars")
#include "hobby.h"
#include "votronic.h"
#include "panelsat.h"
#include "btmod.h"            // externes BT-Modul: Werbepakete an die Bluetooth-Auswertung
#include "settings.h"         // BT-Modul: Pins und an/aus (Settings.btm_*)
#include "zb_direct.h"
#include "lin_heat.h"
#include "cibus.h"
#include "gps.h"
#include "meshtastic.h"
#include "modem.h"
#include "nbus.h"
#include "masscombi.h"
#include "bms.h"
#include "bms_wire.h"
#include "i18n/i18n.h"
#include "serport.h"
#include "mbedtls/base64.h"   // Firmware-Update eines Satelliten: Bloecke als Base64 in der Textzeile
#include "mbedtls/md5.h"      // Pruefsumme des ganzen Abbilds (der Satellit vergleicht nach dem Schreiben)

namespace {

const uint32_t SAT_POLL_MS = 500;        // jeder erreichbare Satellit etwa so oft
const uint32_t SAT_RETRY_MS = 10000;     // nicht erreichbare so oft
const uint32_t SAT_FIRST_MS = 250;       // Wartezeit auf das erste Zeichen einer Antwort
const uint32_t SAT_GAP_MS = 120;         // Pause zwischen zwei Zeilen einer Antwort
const uint32_t SAT_REPLY_MAX_MS = 3000;  // laengste Antwort
const uint32_t MB_TIMEOUT_MS = 200;
const uint32_t MB_POLL_MS = 2000;
const uint32_t MB_RETRY_MS = 10000;
const uint8_t MB_NEW_ADDR = 1;           // Neuanschluss-Adresse (Werkseinstellung der Platinen)
const uint8_t MB_FIRST_ADDR = 2;

SemaphoreHandle_t s_mtx = nullptr;
struct Lock {   // ohne Sperre (kein Speicher beim Start, Issue #16) nicht abstuerzen – RS485 bleibt dann ohnehin aus
  Lock() { if (s_mtx) xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { if (s_mtx) xSemaphoreGiveRecursive(s_mtx); }
};

Rs485Cfg s_cfg[RS485_NB];
TaskHandle_t s_task[RS485_NB] = {};
volatile bool s_stop[RS485_NB] = {};
std::string s_status[RS485_NB];
uint32_t s_ver = 1;
volatile uint32_t s_search_until = 0;
uint32_t s_rx_ok[RS485_NB] = {}, s_rx_bad[RS485_NB] = {}, s_timeouts[RS485_NB] = {};

// Satelliten
struct SatNode {
  uint32_t ok_ms = 0, next_ms = 0;
  uint8_t fails = 0;
  bool online = false;
  bool all = true;       // beim naechsten Aufruf alles anfordern (neu / war weg)
  int8_t bus = -1;       // Anschluss, an dem er sich gemeldet hat (-1 = noch keiner; z. B. BT-Modul direkt an
                         // Anschluss 2 und RS485-Satelliten an Anschluss 1 – jeder Anschluss fragt nur seine ab)
};
// Gehoert der Satellit zu diesem Anschluss? (unbekannt: alle fragen, bis er sich meldet)
inline bool on_bus(const SatNode &n, int bus) { return n.bus < 0 || n.bus == bus; }
std::map<std::string, SatNode> s_sats;
struct SatCmd {
  std::string sat, json;
  uint8_t tries = 0;
};
std::vector<SatCmd> s_cmds;

// Firmware-Update eines Satelliten (Protokoll siehe sat_proto.h, "fw"): Auftrag wartet hier auf den Bus-Task
const size_t FW_CHUNK = 768;              // je Zeile (Base64 1024 Zeichen, passt in SAT_RS485_LINE_MAX)
const uint32_t FW_REPLY_MS = 3000;        // Quittung je Block (der Satellit loescht dabei Flash-Sektoren)
const uint32_t FW_END_MS = 20000;         // Pruefen des ganzen Abbilds im Satelliten
struct FwJob {
  std::string sat, tag;   // tag: Firmware-Kennung aus dem Abbild (SOC_FW_TAG_PREFIX ...), der Satellit vergleicht
  uint8_t *img = nullptr;
  size_t size = 0;
  char md5[33] = {};
};
FwJob s_fw;
Rs485FwState s_fw_st;

// Baudrate des Satelliten-Busses (sat_proto.h): testen, bei Fehlern zurueckfallen
const uint32_t SAT_BAUDS[] = SAT_RS485_BAUDS;   // hoch -> niedrig, letzte = SAT_RS485_BAUD
const int SAT_NB = sizeof(SAT_BAUDS) / sizeof(SAT_BAUDS[0]);
const uint32_t BTEST_MS = 30000;          // je getesteter Rate so lange normal abfragen
const uint32_t PROBE_MS = 3600000;        // Rueckfall-Rundruf auf 115200: stuendlich …
const uint32_t PROBE_LOST_MS = 120000;    // … bzw. alle 2 min, solange ein bekannter Satellit fehlt
const uint32_t PROBE_NEW_MS = 30000;      // … bzw. alle 30 s, solange sich an diesem Anschluss noch keiner gemeldet hat
const uint32_t ERRWIN_MS = 300000;        // Fehlerquote ueber 5 min: mehr als 5 % -> eine Stufe langsamer
volatile bool s_btest_req[RS485_NB] = {};
std::string s_btest_msg[RS485_NB];

// Modbus
struct MbDev {
  uint8_t ch = 0;        // 0 = Platz frei
  std::string name, fw;
  bool online = false;
  uint8_t fails = 0;
  uint32_t bits = 0, next_ms = 0;
};
MbDev s_mb[RS485_MB_DEVS];
struct MbCmd {
  uint8_t slot, ch;
  bool on;
};
std::vector<MbCmd> s_mbcmds;

void logf(const char *fmt, ...) {
  char b[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  log_printf("[rs485] %s\n", b);
}

bool searching() { return s_search_until && (int32_t)(s_search_until - millis()) > 0; }

void set_status(int bus, const std::string &t) {
  Lock l;
  if (s_status[bus] != t) {
    s_status[bus] = t;
    s_ver++;
  }
}

// ---------------------------------------------------------------- Einstellungen
// Interner Anschluss fuer das externe Bluetooth-Modul (btmod.h): hinter den beiden RS485-Anschluessen, nie in der
// RS485-Seite; Satelliten-Protokoll direkt per UART (kein Wandler, kein Richtungs-Pin), Einstellung in Settings.btm_*.
const int BTMOD_BUS = RS485_BTMOD_BUS;

void key(char *out, const char *base, int n) { snprintf(out, 8, "%s%d", base, n); }

void load_cfg() {
  // Board-Vorbelegung (Waveshare 4.3B: Anschluss 1 an GPIO 43/44; rundes CrowPanel: J36 und J34, sonst -1).
  // Anschluss 2 nimmt ab Werk UART2 und Modbus, damit sich die beiden nicht im Weg stehen. Das Modul bleibt ab Werk aus.
  s_cfg[0].rx = RS485_DEF_RX;
  s_cfg[0].tx = RS485_DEF_TX;
  s_cfg[1].rx = RS485_DEF2_RX;
  s_cfg[1].tx = RS485_DEF2_TX;
  s_cfg[1].uart = 2;
  s_cfg[1].mode = RS485_M_MODBUS;
  Preferences p;
  if (!p.begin("rs485", true)) return;
  char k[8];
  for (int b = 0; b < RS485_NB; b++) {
    Rs485Cfg &c = s_cfg[b];
    key(k, "on", b); c.on = p.getBool(k, false);
    key(k, "md", b); c.mode = p.getUChar(k, b == 0 ? RS485_M_SAT : RS485_M_MODBUS);
    key(k, "un", b); c.uart = p.getChar(k, b == 0 ? 1 : 2);
    key(k, "rx", b); c.rx = p.getChar(k, b == 0 ? RS485_DEF_RX : RS485_DEF2_RX);
    key(k, "tx", b); c.tx = p.getChar(k, b == 0 ? RS485_DEF_TX : RS485_DEF2_TX);
    key(k, "de", b); c.de = p.getChar(k, -1);
    key(k, "bd", b); c.baud = p.getULong(k, 0);
    key(k, "op", b); c.opt = p.getUChar(k, 0);
  }
  std::string all = p.getString("sats", "").c_str();
  size_t a = 0;
  while (a < all.size()) {
    size_t e = all.find(',', a);
    if (e == std::string::npos) e = all.size();
    if (e > a) s_sats[all.substr(a, e - a)] = SatNode();
    a = e + 1;
  }
  for (int i = 0; i < RS485_MB_DEVS; i++) {
    key(k, "c", i); s_mb[i].ch = std::min<uint8_t>(RS485_MB_CH, p.getUChar(k, 0));
    key(k, "n", i); s_mb[i].name = p.getString(k, "").c_str();
    key(k, "f", i); s_mb[i].fw = p.getString(k, "").c_str();
  }
  p.end();
}

void save_cfg(int b) {
  Preferences p;
  if (!p.begin("rs485", false)) return;
  char k[8];
  const Rs485Cfg &c = s_cfg[b];
  key(k, "on", b); p.putBool(k, c.on);
  key(k, "md", b); p.putUChar(k, c.mode);
  key(k, "un", b); p.putChar(k, c.uart);
  key(k, "rx", b); p.putChar(k, c.rx);
  key(k, "tx", b); p.putChar(k, c.tx);
  key(k, "de", b); p.putChar(k, c.de);
  key(k, "bd", b); p.putULong(k, c.baud);
  key(k, "op", b); p.putUChar(k, c.opt);
  p.end();
}

void save_sats() {
  std::string all;
  {
    Lock l;
    for (auto &e : s_sats) all += (all.empty() ? "" : ",") + e.first;
  }
  Preferences p;
  if (!p.begin("rs485", false)) return;
  p.putString("sats", all.c_str());
  p.end();
}

void save_mb(int i) {
  Preferences p;
  if (!p.begin("rs485", false)) return;
  char k[8];
  key(k, "c", i); p.putUChar(k, s_mb[i].ch);
  key(k, "n", i); p.putString(k, s_mb[i].name.c_str());
  key(k, "f", i); p.putString(k, s_mb[i].fw.c_str());
  p.end();
}

// ---------------------------------------------------------------- Schnittstelle
// Ersatz, falls die Schnittstelle nicht aufgeht (SC16IS752 zu langsam/nicht eingerichtet): bleibt stumm
class NullPort : public SerPort {
 public:
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  size_t write(const uint8_t *, size_t n) override { return n; }
  void setBaud(uint32_t) override {}
};
SerPort *open_port(const Rs485Cfg &c, uint32_t baud) {
  std::string err;
  SerPort *p = serport_open(c.uart, c.rx, c.tx, baud, 1024, &err, "RS485");   // Erfolg/Fehler stehen damit im Log
  if (p) return p;
  return new NullPort();
}
struct Port {
  SerPort *sp;
  SerPort &ser;   // eingebauter UART oder SC16IS752 (serport.h)
  int8_t de;
  Port(const Rs485Cfg &c, uint32_t baud) : sp(open_port(c, baud)), ser(*sp), de(c.de) {
    if (de >= 0) {
      pinMode(de, OUTPUT);
      digitalWrite(de, LOW);
    }
  }
  ~Port() {
    delete sp;
    if (de >= 0) pinMode(de, INPUT);
  }
  void drain() {
    while (ser.available()) ser.read();
  }
  void send(const uint8_t *d, size_t n) {
    drain();
    if (de >= 0) digitalWrite(de, HIGH);
    ser.write(d, n);
    ser.flush();   // wartet, bis alles gesendet ist – erst dann die Leitung freigeben
    if (de >= 0) digitalWrite(de, LOW);
  }
};

// ================================================================ Modus "Satelliten"
#if WITH_SATELLITES
void sat_send_json(Port &p, const JsonDocument &d) {
  std::string j;
  serializeJson(d, j);
  std::string l = sat_line_seal(j);
  p.send((const uint8_t *)l.data(), l.size());
}

// Eine gueltige Zeile eines Satelliten: uebernehmen, unbekannte Satelliten aufnehmen. Liefert die Kennung.
std::string sat_take(JsonDocument &d, int bus) {
  std::string sat = d["sat"] | "";
  if (sat.empty() || sat.rfind("Display-", 0) == 0) return "";
  bool added = false;
  {
    Lock l;
    auto it = s_sats.find(sat);
    if (it == s_sats.end()) {
      s_sats[sat] = SatNode();
      added = true;
      s_ver++;
    }
    SatNode &n = s_sats[sat];
    if (n.bus != bus) {
      if (n.bus >= 0) logf("%s: jetzt an Anschluss %d", sat.c_str(), bus + 1);
      n.bus = (int8_t)bus;
      s_ver++;
    }
  }
  if (added) {
    logf("neuer Satellit: %s", sat.c_str());
    save_sats();
  }
  if (btmod_rx(sat, d.as<JsonObjectConst>())) return sat;   // Pakete/Diagnose des BT-Moduls
  if (!(d["end"] | 0)) panelsat_rs485_feed(d.as<JsonObjectConst>());
  return sat;
}

// Zeilen lesen bis "end" von want (oder Zeitablauf). want leer = nur zuhoeren (Rundruf), window_ms lang.
// Liefert true, wenn die Antwort vollstaendig kam.
bool sat_listen(int bus, Port &p, char *line, const std::string &want, uint32_t window_ms) {
  uint32_t start = millis(), last = start;
  size_t len = 0;
  bool skip = false, any = false;
  for (;;) {
    uint32_t now = millis();
    if (want.empty()) {
      if (now - start > window_ms) return false;
    } else {
      if (now - start > SAT_REPLY_MAX_MS) return false;
      if (now - last > (any ? SAT_GAP_MS : window_ms)) return false;
    }
    if (!p.ser.available()) {
      vTaskDelay(pdMS_TO_TICKS(1));
      continue;
    }
    int ch = p.ser.read();
    if (ch < 0) continue;
    last = millis();
    any = true;
    if (ch != '\n') {
      if (len < SAT_RS485_LINE_MAX) line[len++] = (char)ch;
      else skip = true;
      continue;
    }
    size_t n = len;
    bool bad = skip;
    len = 0;
    skip = false;
    if (bad || !n) continue;
    if (!sat_line_open(line, n)) {
      s_rx_bad[bus]++;
      continue;
    }
    JsonDocument d;
    if (deserializeJson(d, line, n)) continue;
    if (d["sat"].isNull()) continue;   // eigenes Echo (Wandler ohne Echo-Unterdrueckung)
    s_rx_ok[bus]++;
    std::string sat = sat_take(d, bus);
    if (!want.empty() && sat == want && (d["end"] | 0)) return true;
  }
}

void sat_mark(const std::string &sat, bool ok, int bus) {
  Lock l;
  auto it = s_sats.find(sat);
  if (it == s_sats.end()) return;
  SatNode &n = it->second;
  if (!ok && !on_bus(n, bus)) return;   // haengt am anderen Anschluss
  uint32_t now = millis();
  bool was = n.online;
  if (ok) {
    n.ok_ms = now ? now : 1;
    n.fails = 0;
    n.online = true;
    n.all = false;
    n.next_ms = now + SAT_POLL_MS;
  } else {
    if (n.fails < 255) n.fails++;
    if (n.fails >= 3) {
      n.online = false;
      n.all = true;
    }
    n.next_ms = now + (n.online ? SAT_POLL_MS : SAT_RETRY_MS);
  }
  if (was != n.online) {
    s_ver++;
    logf("%s: %s", sat.c_str(), n.online ? "verbunden" : "antwortet nicht mehr");
  }
}

// ---------------------------------------------------------------- Firmware-Update eines Satelliten
void fw_set(uint8_t state, const std::string &msg, uint32_t done) {
  Lock l;
  s_fw_st.state = state;
  s_fw_st.msg = msg;
  s_fw_st.done = done;
  s_ver++;
}

// Zeile senden und auf {"sat":<sat>,"fw":{..}} warten (andere Zeilen werden verworfen – waehrend des Updates fragt
// das Panel niemanden sonst ab)
bool fw_txn(Port &p, char *line, const std::string &sat, const JsonDocument &req, JsonDocument &resp, uint32_t wait_ms) {
  sat_send_json(p, req);
  uint32_t start = millis();
  size_t len = 0;
  bool skip = false;
  while (millis() - start < wait_ms) {
    if (!p.ser.available()) {
      vTaskDelay(pdMS_TO_TICKS(1));
      continue;
    }
    int ch = p.ser.read();
    if (ch < 0) continue;
    if (ch != '\n') {
      if (len < SAT_RS485_LINE_MAX) line[len++] = (char)ch;
      else skip = true;
      continue;
    }
    size_t n = len;
    bool bad = skip;
    len = 0;
    skip = false;
    if (bad || !n || !sat_line_open(line, n)) continue;
    resp.clear();
    if (deserializeJson(resp, line, n)) continue;
    std::string from = resp["sat"] | "";
    if (from == sat && resp["fw"].is<JsonObjectConst>()) return true;
  }
  return false;
}

void fw_run(int bus, Port &p, char *line, const FwJob &j) {
  logf("Firmware fuer %s: %u Byte", j.sat.c_str(), (unsigned)j.size);
  JsonDocument q, r;
  size_t off = 0;
  auto fail = [&](const std::string &m) {
    logf("Firmware fuer %s: %s (bei %u Byte)", j.sat.c_str(), m.c_str(), (unsigned)off);
    JsonDocument a;
    a["to"] = j.sat;
    a["fw"]["op"] = "abort";
    sat_send_json(p, a);
    fw_set(3, m, off);
  };
  fw_set(1, tr("Starte …"), 0);
  q["to"] = j.sat;
  q["fw"]["op"] = "begin";
  q["fw"]["size"] = (uint32_t)j.size;
  q["fw"]["md5"] = j.md5;
  q["fw"]["tag"] = j.tag;
  // Die Satelliten-Firmware prueft die Kennung, antwortet mit "reboot" und startet in den Kabel-Updater; dann "begin"
  // wiederholen, bis der Updater antwortet (er hoert mit der Baudrate, die der Satellit zuletzt hatte)
  bool got = false;
  uint32_t t0 = millis();
  for (;;) {
    got = fw_txn(p, line, j.sat, q, r, FW_REPLY_MS);
    if (got && (r["fw"]["ok"] | false) && (r["fw"]["reboot"] | 0)) {
      fw_set(1, tr("Satellit startet in den Updater …"), 0);
      got = false;
      t0 = millis();
      vTaskDelay(pdMS_TO_TICKS(1500));
      continue;
    }
    if (got || s_stop[bus] || millis() - t0 > 45000) break;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
  if (!got) return fail(tr("Satellit antwortet nicht (Firmware zu alt für Updates per Kabel?)"));
  if (!(r["fw"]["ok"] | false)) return fail(r["fw"]["err"] | "abgelehnt");
  char *b64 = (char *)malloc(1100);
  if (!b64) return fail("kein Speicher");
  uint8_t tries = 0;
  uint32_t shown = 0;
  while (off < j.size) {
    if (s_stop[bus]) {
      free(b64);
      return fail(tr("abgebrochen (Anschluss ausgeschaltet)"));
    }
    size_t n = std::min(FW_CHUNK, j.size - off), olen = 0;
    mbedtls_base64_encode((unsigned char *)b64, 1100, &olen, j.img + off, n);
    b64[olen] = 0;
    q.clear();
    q["to"] = j.sat;
    JsonObject f = q["fw"].to<JsonObject>();
    f["op"] = "data";
    f["off"] = (uint32_t)off;
    f["d"] = (const char *)b64;
    bool got = fw_txn(p, line, j.sat, q, r, FW_REPLY_MS);
    if (!got) {   // Zeile oder Quittung verloren: gleichen Block noch einmal (der Satellit erkennt Wiederholungen)
      if (++tries >= 6) {
        free(b64);
        return fail(tr("Verbindung abgerissen"));
      }
      continue;
    }
    if (!(r["fw"]["ok"] | false)) {
      free(b64);
      return fail(r["fw"]["err"] | "abgelehnt");
    }
    tries = 0;
    size_t at = r["fw"]["off"] | (uint32_t)0;   // so weit hat der Satellit geschrieben (Wiederaufsetzen nach Verlust)
    off = std::min(at, j.size);
    if (off - shown >= j.size / 50 || off == j.size) {
      shown = off;
      fw_set(1, "", off);
    }
  }
  free(b64);
  fw_set(1, tr("Prüfe die Firmware im Satelliten …"), off);
  q.clear();
  q["to"] = j.sat;
  q["fw"]["op"] = "end";
  if (!fw_txn(p, line, j.sat, q, r, FW_END_MS)) return fail(tr("keine Antwort nach dem Prüfen"));
  if (!(r["fw"]["ok"] | false)) return fail(r["fw"]["err"] | "Prüfung fehlgeschlagen");
  logf("Firmware fuer %s: fertig, Satellit startet neu", j.sat.c_str());
  fw_set(2, tr("Fertig – der Satellit startet neu."), j.size);
  {
    Lock l;
    auto it = s_sats.find(j.sat);
    if (it != s_sats.end()) {
      it->second.all = true;   // nach dem Neustart alles neu abholen
      it->second.next_ms = millis() + 3000;
    }
  }
}

// ---------------------------------------------------------------- Baudrate (Satelliten-Bus)
// Alle auf eine neue Rate umstellen: mit der alten Rate dreimal ansagen, dann selbst wechseln. Wer die Ansage verpasst,
// sucht die Rate selbst (Satellit: SAT_RS485_HUNT_MS). save: als Einstellung des Anschlusses merken.
void sat_set_baud(int bus, Port &p, uint32_t &cur, uint32_t nb, bool save) {
  if (nb != cur) {
    JsonDocument d;
    d["baud"] = nb;
    for (int i = 0; i < 3; i++) {
      sat_send_json(p, d);
      vTaskDelay(pdMS_TO_TICKS(15));
    }
    p.ser.setBaud(nb);
    cur = nb;
    logf("Bus %d: %lu Baud", bus + 1, (unsigned long)nb);
  }
  if (save) {
    {
      Lock l;
      s_cfg[bus].baud = nb;
      s_ver++;
    }
    save_cfg(bus);
  }
}

int baud_idx(uint32_t b) {
  for (int i = 0; i < SAT_NB; i++)
    if (SAT_BAUDS[i] == b) return i;
  return SAT_NB - 1;
}

void btest_msg(int bus, const std::string &m) {
  Lock l;
  s_btest_msg[bus] = m;
  s_ver++;
}

void sat_counts(int bus, size_t &known, size_t &online) {
  Lock l;
  known = online = 0;
  for (auto &e : s_sats) {
    if (e.second.bus != bus) continue;
    known++;
    if (e.second.online) online++;
  }
}

void sat_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
  }
  uint32_t baud = c.baud ? c.baud : SAT_RS485_BAUD;
  Port *p = new Port(c, baud);
  char *line = (char *)heap_caps_malloc(SAT_RS485_LINE_MAX + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!line) line = (char *)malloc(SAT_RS485_LINE_MAX + 1);
  logf("Bus %d Satelliten: UART%d RX %d TX %d DE %d, %lu Baud", bus + 1, c.uart, c.rx, c.tx, c.de, (unsigned long)baud);
  uint32_t start = millis(), who_ms = 0;
  {
    Lock l;
    for (auto &e : s_sats)
      if (on_bus(e.second, bus)) e.second = SatNode();   // die am anderen Anschluss bleiben, wie sie sind
  }
  // Baudraten-Test (Editor-Knopf) und Rueckfall
  struct {
    bool on = false;
    int idx = 0;
    uint32_t prev = 0, until = 0, ok0 = 0, bad0 = 0, to0 = 0;
    size_t online0 = 0;
  } bt;
  uint32_t probe_ms = millis(), win_ms = millis(), win_ok = s_rx_ok[bus], win_bad = s_rx_bad[bus], win_to = s_timeouts[bus];
  auto bt_step = [&]() {
    size_t known;
    sat_counts(bus, known, bt.online0);
    sat_set_baud(bus, *p, baud, SAT_BAUDS[bt.idx], false);
    bt.until = millis() + BTEST_MS;
    bt.ok0 = s_rx_ok[bus];
    bt.bad0 = s_rx_bad[bus];
    bt.to0 = s_timeouts[bus];
    char b[80];
    snprintf(b, sizeof(b), tr("Teste %lu Baud …"), (unsigned long)baud);
    btest_msg(bus, b);
  };
  while (!s_stop[bus] && line) {
    uint32_t now = millis();
    // Baudraten-Test starten: von der hoechsten Rate abwaerts, jede Stufe BTEST_MS lang normal abfragen
    if (s_btest_req[bus]) {
      s_btest_req[bus] = false;
      size_t known, online;
      sat_counts(bus, known, online);
      if (bt.on) {
      } else if (!online) {
        btest_msg(bus, tr("Kein Satellit verbunden – nichts zu testen."));
      } else if (SAT_BAUDS[0] <= baud) {
        btest_msg(bus, tr("Läuft schon mit der höchsten Rate."));
      } else {
        bt.on = true;
        bt.prev = baud;
        bt.idx = 0;
        bt_step();
      }
    }
    if (bt.on && (int32_t)(now - bt.until) >= 0) {
      size_t known, online;
      sat_counts(bus, known, online);
      uint32_t ok = s_rx_ok[bus] - bt.ok0, err = (s_rx_bad[bus] - bt.bad0) + (s_timeouts[bus] - bt.to0);
      char b[96];
      if (online >= bt.online0 && ok >= 20 && err * 50 <= ok) {   // alle noch da, hoechstens 2 % Fehler
        bt.on = false;
        sat_set_baud(bus, *p, baud, baud, true);
        snprintf(b, sizeof(b), tr("Erfolgreich: läuft jetzt mit %lu Baud."), (unsigned long)baud);
        btest_msg(bus, b);
      } else if (bt.idx + 1 < SAT_NB && SAT_BAUDS[bt.idx + 1] > bt.prev) {
        logf("Bus %d: %lu Baud fehlerhaft (%u ok, %u Fehler, %u/%u verbunden)", bus + 1, (unsigned long)baud, (unsigned)ok,
             (unsigned)err, (unsigned)online, (unsigned)bt.online0);
        bt.idx++;
        bt_step();
      } else {
        bt.on = false;
        sat_set_baud(bus, *p, baud, bt.prev, false);
        snprintf(b, sizeof(b), tr("Höhere Raten liefen nicht sauber – bleibt bei %lu Baud."), (unsigned long)baud);
        btest_msg(bus, b);
      }
      win_ms = now;
      win_ok = s_rx_ok[bus];
      win_bad = s_rx_bad[bus];
      win_to = s_timeouts[bus];
      continue;
    }
    if (!bt.on && baud != SAT_RS485_BAUD) {
      // Fehlerquote: ueber 5 % in 5 min -> eine Stufe langsamer (dauerhaft)
      if (now - win_ms >= ERRWIN_MS) {
        uint32_t ok = s_rx_ok[bus] - win_ok, err = (s_rx_bad[bus] - win_bad) + (s_timeouts[bus] - win_to);
        if (ok + err >= 100 && err * 20 > ok + err) {
          logf("Bus %d: %u Fehler bei %lu Baud – eine Stufe langsamer", bus + 1, (unsigned)err, (unsigned long)baud);
          sat_set_baud(bus, *p, baud, SAT_BAUDS[std::min(baud_idx(baud) + 1, SAT_NB - 1)], true);
        }
        win_ms = now;
        win_ok = s_rx_ok[bus];
        win_bad = s_rx_bad[bus];
        win_to = s_timeouts[bus];
      }
      // Rueckfall-Rundruf: kurz auf 115200 fragen, ob dort jemand haengt (kommt mit der schnellen Rate nicht klar);
      // stuendlich, solange ein bekannter Satellit fehlt alle 2 min, solange sich noch keiner gemeldet hat alle 30 s
      // (z. B. neues BT-Modul, dessen Leitung die hohe Rate nicht schafft)
      size_t known, online;
      sat_counts(bus, known, online);
      if (now - probe_ms >= (!known ? PROBE_NEW_MS : online < known ? PROBE_LOST_MS : PROBE_MS)) {
        probe_ms = now;
        uint32_t ok0 = s_rx_ok[bus];
        p->ser.setBaud(SAT_RS485_BAUD);
        JsonDocument w;
        w["who"] = 1;
        for (int i = 0; i < 3 && s_rx_ok[bus] == ok0; i++) {
          sat_send_json(*p, w);
          sat_listen(bus, *p, line, "", SAT_RS485_WHO_SLOT_MS + 60);
        }
        p->ser.setBaud(baud);
        if (s_rx_ok[bus] != ok0 && !known) {   // erster Kontakt ueberhaupt: gleich dort bleiben (Baudraten-Test spaeter)
          logf("Bus %d: Antwort nur auf %d Baud – bleibe dort", bus + 1, SAT_RS485_BAUD);
          sat_set_baud(bus, *p, baud, SAT_RS485_BAUD, true);
        } else if (s_rx_ok[bus] != ok0) {
          logf("Bus %d: ein Satellit hoert nur %d Baud – stelle eine Stufe langsamer", bus + 1, SAT_RS485_BAUD);
          sat_set_baud(bus, *p, baud, SAT_BAUDS[std::min(baud_idx(baud) + 1, SAT_NB - 1)], true);
        }
        continue;
      }
    }
    // 0. Firmware-Update eines Satelliten (blockiert die anderen Abfragen fuer die Dauer der Uebertragung)
    FwJob job;
    {
      Lock l;
      auto it = s_fw.img ? s_sats.find(s_fw.sat) : s_sats.end();
      if (it != s_sats.end() && on_bus(it->second, bus)) {
        job = s_fw;
        s_fw = FwJob();
      }
    }
    if (job.img) {
      fw_run(bus, *p, line, job);
      heap_caps_free(job.img);
      continue;
    }
    // 1. Befehle (Schalten/Dimmen) haben Vorrang; ohne Quittung bis zu dreimal
    SatCmd cmd;
    bool have = false;
    {
      Lock l;
      for (auto &q : s_cmds) {
        auto it = s_sats.find(q.sat);
        if (it != s_sats.end() && on_bus(it->second, bus)) {
          cmd = q;
          have = true;
          break;
        }
      }
    }
    if (have) {
      JsonDocument d;
      d["to"] = cmd.sat;
      d["cmd"] = serialized(cmd.json);
      sat_send_json(*p, d);
      bool ok = sat_listen(bus, *p, line, cmd.sat, SAT_FIRST_MS);
      sat_mark(cmd.sat, ok, bus);
      Lock l;
      for (auto q = s_cmds.begin(); q != s_cmds.end(); ++q)
        if (q->sat == cmd.sat && q->json == cmd.json) {
          if (ok || ++q->tries >= 3) s_cmds.erase(q);
          break;
        }
      if (!ok) s_timeouts[bus]++;
      continue;
    }
    // 2. Rundruf: neue Satelliten (die ersten 60 s und bei offener Suche jede Sekunde, sonst alle 10 s)
    uint32_t who_every = (now - start < 60000 || searching()) ? 1000 : 10000;
    if (!who_ms || now - who_ms >= who_every) {
      who_ms = now ? now : 1;
      JsonDocument d;
      d["who"] = 1;
      sat_send_json(*p, d);
      sat_listen(bus, *p, line, "", SAT_RS485_WHO_SLOT_MS + 60);
      continue;
    }
    // 3. den Satelliten abfragen, der am laengsten faellig ist
    std::string due;
    bool all = false;
    size_t count = 0, online = 0;
    {
      Lock l;
      int32_t best = -1;
      for (auto &e : s_sats) {
        if (!on_bus(e.second, bus)) continue;
        if (e.second.bus == bus) {
          count++;
          if (e.second.online) online++;
        }
        int32_t over = (int32_t)(now - e.second.next_ms);
        if (over >= 0 && over > best) {
          best = over;
          due = e.first;
          all = e.second.all;
        }
      }
    }
    if (!count) set_status(bus, tr("Suche Satelliten …"));
    else {
      char b[64];
      snprintf(b, sizeof(b), tr("%d von %d Satelliten verbunden"), (int)online, (int)count);
      set_status(bus, b);
    }
    if (due.empty()) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    JsonDocument d;
    d["to"] = due;
    d["poll"] = 1;
    if (all) d["all"] = 1;
    sat_send_json(*p, d);
    bool ok = sat_listen(bus, *p, line, due, SAT_FIRST_MS);
    if (!ok) s_timeouts[bus]++;
    sat_mark(due, ok, bus);
  }
  free(line);
  delete p;
  {
    Lock l;
    for (auto &e : s_sats)
      if (e.second.bus == bus) e.second.online = false;
    s_cmds.erase(std::remove_if(s_cmds.begin(), s_cmds.end(),
                                [&](const SatCmd &q) {
                                  auto it = s_sats.find(q.sat);
                                  return it == s_sats.end() || it->second.bus == bus;
                                }),
                 s_cmds.end());
    s_ver++;
  }
  set_status(bus, "");
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}
#endif   // WITH_SATELLITES

// ================================================================ Modus "Modbus RTU" (Waveshare-Relaisplatinen)
void put_crc(uint8_t *d, size_t n) {
  uint16_t c = sat_crc16_modbus(d, n);
  d[n] = c & 0xFF;
  d[n + 1] = c >> 8;
}

bool s_mb_echo = false;   // der Wandler gibt das Gesendete zurueck (bei Lesebefehlen gelernt)

// Anfrage senden, Antwort lesen. Liefert die Laenge der Antwort in out (ab Adresse, ohne Echo),
// 0 = keine Antwort, -1 = Ausnahme-Antwort (Geraet lehnt ab), -2 = Daten, aber ungueltig (Kollision/Stoerung)
int mb_txn(int bus, Port &p, const uint8_t *body, size_t n, uint8_t *out, size_t cap) {
  uint8_t req[16];
  if (n + 2 > sizeof(req)) return 0;
  memcpy(req, body, n);
  put_crc(req, n);
  n += 2;
  bool same_reply = req[1] == 0x05 || req[1] == 0x06;   // Antwort = Anfrage: nicht vom Echo zu unterscheiden
  p.send(req, n);
  uint8_t buf[96];
  size_t len = 0;
  uint32_t start = millis();
  while (millis() - start < MB_TIMEOUT_MS) {
    while (p.ser.available() && len < sizeof(buf)) buf[len++] = (uint8_t)p.ser.read();
    size_t off = 0;
    bool echo = len >= n && !memcmp(buf, req, n);
    if (echo && (!same_reply || s_mb_echo)) off = n;
    if (same_reply && s_mb_echo && len < 2 * n) {   // erst das Echo da: weiter auf die Antwort warten
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }
    if (len >= off + 5) {
      const uint8_t *r = buf + off;
      size_t want = (r[1] & 0x80) ? 5 : (r[1] == 0x01 || r[1] == 0x02 || r[1] == 0x03 || r[1] == 0x04) ? (size_t)r[2] + 5 : 8;
      if (len >= off + want) {
        bool ok = sat_crc16_modbus(r, want - 2) == (uint16_t)(r[want - 2] | r[want - 1] << 8) &&
                  (req[0] == 0 || r[0] == req[0]) && (r[1] & 0x7F) == req[1];
        if (!ok) {
          s_rx_bad[bus]++;
          return -2;
        }
        if (!same_reply) s_mb_echo = echo;
        s_rx_ok[bus]++;
        if (r[1] & 0x80) return -1;
        if (want > cap) return 0;
        memcpy(out, r, want);
        return (int)want;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  size_t own = (len >= n && !memcmp(buf, req, n)) ? n : 0;   // nur das eigene Echo, keine Antwort
  if (own && !same_reply) s_mb_echo = true;
  if (len > own && !(same_reply && !s_mb_echo && own)) {
    s_rx_bad[bus]++;
    return -2;
  }
  s_timeouts[bus]++;
  return 0;
}

// Softwareversion (Register 0x8000): >0 = Version * 100, 0 = keine Antwort, <0 = gestoert
int mb_version(int bus, Port &p, uint8_t addr) {
  uint8_t q[] = {addr, 0x03, 0x80, 0x00, 0x00, 0x01}, r[16];
  int n = mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  if (n == -2) return -2;
  if (n < 7 || r[2] != 2) return n == -1 ? -1 : 0;
  int v = r[3] << 8 | r[4];
  return v ? v : 1;
}

// Relaiszustaende lesen (Funktion 01): true = Antwort gueltig
bool mb_read(int bus, Port &p, uint8_t addr, uint8_t qty, uint32_t &bits) {
  uint8_t q[] = {addr, 0x01, 0x00, 0x00, 0x00, qty}, r[16];
  int n = mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  if (n < 6 || r[2] < (qty + 7) / 8) return false;
  bits = 0;
  for (int i = 0; i < r[2] && i < 4; i++) bits |= (uint32_t)r[3 + i] << (8 * i);
  if (qty < 32) bits &= (1UL << qty) - 1;
  return true;
}

int mb_free_slot() {
  for (int i = 0; i < RS485_MB_DEVS; i++)
    if (!s_mb[i].ch) return i;
  return -1;
}

std::string mb_fw_text(int v) {
  char b[16];
  snprintf(b, sizeof(b), "V%d.%02d", v / 100, v % 100);
  return b;
}

// Kanalzahl durch Probieren: die groesste Zahl, die die Platine ohne Fehlermeldung liest
uint8_t mb_probe_channels(int bus, Port &p, uint8_t addr) {
  static const uint8_t TRY[] = {32, 16, 8, 4, 2, 1};
  for (uint8_t q : TRY) {
    uint32_t bits;
    if (mb_read(bus, p, addr, q, bits)) return q;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  return 0;
}

void mb_adopt(int slot, uint8_t ch, int ver) {
  bool fresh;
  {
    Lock l;
    MbDev &d = s_mb[slot];
    fresh = !d.ch;
    d.ch = ch;
    if (d.name.empty()) {
      char b[40];
      snprintf(b, sizeof(b), tr("Relaisplatine %d"), slot + 1);
      d.name = b;
    }
    d.fw = ver > 1 ? mb_fw_text(ver) : "";
    d.online = true;
    d.fails = 0;
    d.next_ms = millis();
    s_ver++;
  }
  save_mb(slot);
  if (fresh) logf("neue Relaisplatine: Adresse %d, %d Kanaele", slot + MB_FIRST_ADDR, ch);
}

// Neuanschluss: antwortet etwas auf Adresse 1, bekommt es die naechste freie Adresse
void mb_probe_new(int bus, Port &p, uint8_t &collisions) {
  int ver = mb_version(bus, p, MB_NEW_ADDR);
  if (ver == -2) {
    if (++collisions >= 3) set_status(bus, tr("Gestörte Antwort auf Adresse 1 – bitte nur EIN neues Gerät anstecken"));
    return;
  }
  collisions = 0;
  if (ver <= 0) return;
  uint8_t ch = mb_probe_channels(bus, p, MB_NEW_ADDR);
  if (!ch) return;
  int slot;
  {
    Lock l;
    slot = mb_free_slot();
  }
  if (slot < 0) {
    set_status(bus, tr("Neues Gerät gefunden, aber alle Plätze sind belegt"));
    return;
  }
  uint8_t addr = slot + MB_FIRST_ADDR;
  uint8_t q[] = {MB_NEW_ADDR, 0x06, 0x40, 0x00, 0x00, addr}, r[16];
  mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  for (int i = 0; i < 4; i++) {   // pruefen, ob die Platine unter der neuen Adresse antwortet
    vTaskDelay(pdMS_TO_TICKS(100));
    int v2 = mb_version(bus, p, addr);
    if (v2 > 0) {
      mb_adopt(slot, ch, v2);
      return;
    }
  }
  set_status(bus, tr("Neues Gerät gefunden, die Adresse ließ sich aber nicht umstellen"));
}

void mb_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
  }
  uint32_t baud = c.baud ? c.baud : 9600;
  Port *p = new Port(c, baud);
  logf("Bus %d Modbus: UART%d RX %d TX %d DE %d, %lu Baud", bus + 1, c.uart, c.rx, c.tx, c.de, (unsigned long)baud);
  uint32_t probe_ms = 0, scan_ms = 0;
  uint8_t collisions = 0, scan_slot = 0;
  s_mb_echo = false;
  while (!s_stop[bus]) {
    uint32_t now = millis();
    // 1. Schaltbefehle: schreiben, dann die Zustaende zur Kontrolle zuruecklesen
    MbCmd cmd;
    bool have = false;
    {
      Lock l;
      if (!s_mbcmds.empty()) {
        cmd = s_mbcmds.front();
        s_mbcmds.erase(s_mbcmds.begin());
        have = true;
      }
    }
    if (have) {
      uint8_t addr = cmd.slot + MB_FIRST_ADDR, qty;
      {
        Lock l;
        qty = s_mb[cmd.slot].ch;
      }
      uint8_t q[] = {addr, 0x05, 0x00, cmd.ch, (uint8_t)(cmd.on ? 0xFF : 0x00), 0x00}, r[16];
      for (int t = 0; t < 3; t++) {
        mb_txn(bus, *p, q, sizeof(q), r, sizeof(r));
        uint32_t bits;
        if (qty && mb_read(bus, *p, addr, qty, bits)) {
          Lock l;
          s_mb[cmd.slot].bits = bits;
          s_mb[cmd.slot].online = true;
          s_mb[cmd.slot].fails = 0;
          s_mb[cmd.slot].next_ms = millis() + MB_POLL_MS;
          s_ver++;
          if (((bits >> cmd.ch) & 1) == (cmd.on ? 1u : 0u)) break;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
      }
      continue;
    }
    // 2. Neuanschluss auf Adresse 1 (bei offener Suche oefter)
    if (!probe_ms || now - probe_ms >= (searching() ? 700u : 3000u)) {
      probe_ms = now ? now : 1;
      mb_probe_new(bus, *p, collisions);
      continue;
    }
    // 3. bei offener Suche: Platinen wiederfinden, die schon eine Adresse haben, dem Panel aber fehlen
    if (searching() && now - scan_ms >= 400) {
      scan_ms = now;
      int slot = scan_slot;
      scan_slot = (scan_slot + 1) % RS485_MB_DEVS;
      bool known;
      {
        Lock l;
        known = s_mb[slot].ch != 0;
      }
      if (!known) {
        int ver = mb_version(bus, *p, slot + MB_FIRST_ADDR);
        if (ver > 0) {
          uint8_t ch = mb_probe_channels(bus, *p, slot + MB_FIRST_ADDR);
          if (ch) mb_adopt(slot, ch, ver);
        }
        continue;
      }
    }
    // 4. bekannte Platinen reihum lesen
    int due = -1;
    size_t count = 0, online = 0;
    uint8_t qty = 0;
    {
      Lock l;
      for (int i = 0; i < RS485_MB_DEVS; i++) {
        if (!s_mb[i].ch) continue;
        count++;
        if (s_mb[i].online) online++;
        if (due < 0 && (int32_t)(now - s_mb[i].next_ms) >= 0) {
          due = i;
          qty = s_mb[i].ch;
        }
      }
    }
    if (collisions < 3) {
      if (!count) set_status(bus, tr("Warte auf eine neue Relaisplatine (Adresse 1) …"));
      else {
        char b[64];
        snprintf(b, sizeof(b), tr("%d von %d Geräten verbunden"), (int)online, (int)count);
        set_status(bus, b);
      }
    }
    if (due < 0) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    uint32_t bits = 0;
    bool ok = mb_read(bus, *p, due + MB_FIRST_ADDR, qty, bits);
    Lock l;
    MbDev &d = s_mb[due];
    bool was = d.online;
    uint32_t old = d.bits;
    if (ok) {
      d.bits = bits;
      d.online = true;
      d.fails = 0;
    } else if (d.fails < 255 && ++d.fails >= 3) {
      d.online = false;
    }
    d.next_ms = millis() + (d.online ? MB_POLL_MS : MB_RETRY_MS);
    if (was != d.online || old != d.bits) s_ver++;
  }
  delete p;
  {
    Lock l;
    for (auto &d : s_mb) d.online = false;
    s_mbcmds.clear();
    s_ver++;
  }
  set_status(bus, "");
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}

// ================================================================ Modus "Akku (BMS)" (JBD, Daly, JK – ein Akku je Anschluss)
#if WITH_BMS && BMS_RS485_ON
const uint32_t BW_POLL_MS = 5000;      // Abfrage
const uint32_t BW_SEARCH_MS = 5000;    // Pause zwischen zwei Suchrunden (alle Protokolle)
const uint32_t BW_FIRST_MS = 500;      // Wartezeit auf das erste Zeichen
const uint32_t BW_GAP_MS = 40;         // Pause = Antwort zu Ende
const size_t BW_BUF = 640;

void bw_wait(int bus, uint32_t ms) {
  for (uint32_t t = 0; t < ms && !s_stop[bus]; t += 50) vTaskDelay(pdMS_TO_TICKS(50));
}

// Anfrage senden, Antwort sammeln, bis eine Pause kommt. Das Echo eines Wandlers bleibt drin (die Auswertung sucht
// den Antwortrahmen), es zaehlt aber nicht als Antwort.
size_t bw_txn(int bus, Port &p, const uint8_t *req, size_t n, uint8_t *buf) {
  p.send(req, n);
  size_t len = 0;
  uint32_t start = millis(), last = 0;
  for (;;) {
    while (p.ser.available() && len < BW_BUF) {
      buf[len++] = (uint8_t)p.ser.read();
      last = millis();
    }
    uint32_t now = millis();
    bool echo_only = len <= n && !memcmp(buf, req, len);
    if (len >= BW_BUF) break;
    if (echo_only ? now - start > BW_FIRST_MS : now - last > BW_GAP_MS) break;
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  if (len <= n && !memcmp(buf, req, len)) s_timeouts[bus]++;
  return len;
}

// Eine Abfrage im Protokoll proto. full = auch Seltenes (Zellen, Nennkapazitaet …). true = Grundwerte gueltig
bool bw_poll(int bus, Port &p, uint8_t proto, uint8_t *buf, BmsWireVals &v, bool full) {
  uint8_t req[24];
  size_t n, len;
  bool ok = false;
  switch (proto) {
    case BW_JBD:
      n = bw_jbd_req(0x03, req);
      len = bw_txn(bus, p, req, n, buf);
      ok = bw_jbd_basic(buf, len, v);
      if (ok && full) {
        vTaskDelay(pdMS_TO_TICKS(50));
        n = bw_jbd_req(0x04, req);
        len = bw_txn(bus, p, req, n, buf);
        bw_jbd_cells(buf, len, v);
      }
      break;
    case BW_DALY: {
      uint8_t d[11][8];
      auto ask = [&](uint8_t cmd, int frames) -> int {
        vTaskDelay(pdMS_TO_TICKS(20));   // der Daly braucht eine kurze Pause zwischen zwei Anfragen
        size_t m = bw_daly_req(cmd, req);
        size_t l = bw_txn(bus, p, req, m, buf);
        return bw_daly_frames(buf, l, cmd, d, frames);
      };
      if (ask(0x90, 1) != 1 || !bw_daly_soc(d[0], v)) break;
      ok = true;
      if (ask(0x93, 1) == 1) bw_daly_fet(d[0], v);
      if (ask(0x92, 1) == 1) bw_daly_temp(d[0], v);
      if (ask(0x98, 1) == 1) bw_daly_alarms(d[0], v);
      if (full) {
        if (ask(0x50, 1) == 1) bw_daly_rated(d[0], v);
        int cells = ask(0x94, 1) == 1 ? bw_daly_status(d[0], v) : 0;
        if (cells) {
          int want = (cells + 2) / 3, got = ask(0x95, want);
          bw_daly_cells(d, got, cells, v);
        }
      }
      break;
    }
    case BW_JK:
      n = bw_jk_req(req);
      len = bw_txn(bus, p, req, n, buf);
      ok = bw_jk_parse(buf, len, v);
      break;
  }
  if (ok) s_rx_ok[bus]++;
  else s_rx_bad[bus]++;
  return ok;
}

void bw_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
  }
  uint32_t baud = c.baud ? c.baud : 9600;
  Port *p = new Port(c, baud);
  uint8_t *buf = (uint8_t *)heap_caps_malloc(BW_BUF, MALLOC_CAP_8BIT);
  logf("Bus %d Akku: UART%d RX %d TX %d DE %d, %s", bus + 1, c.uart, c.rx, c.tx, c.de,
       c.baud ? "feste Baudrate" : "Baudrate je Protokoll");
  uint8_t proto = BW_NONE;
  uint8_t fails = 0;
  uint32_t polls = 0;
  char st[96];
  while (buf && !s_stop[bus]) {
    if (proto == BW_NONE) {
      set_status(bus, tr("Suche Akku (JBD, Daly, JK) …"));
      for (uint8_t q = 1; q <= BW_PROTOS && !s_stop[bus] && proto == BW_NONE; q++) {
        uint32_t bd = c.baud ? c.baud : bms_wire_baud(q);
        if (bd != baud) {
          baud = bd;
          p->ser.setBaud(baud);
          vTaskDelay(pdMS_TO_TICKS(20));
        }
        BmsWireVals v;
        if (bw_poll(bus, *p, q, buf, v, true)) {
          proto = q;
          fails = 0;
          polls = 1;
          logf("Bus %d: %s-Akku gefunden (%lu Baud), %.2f V, %d %%", bus + 1, bms_wire_name(q), (unsigned long)baud, v.volt,
               v.soc);
          bms_wire_feed(bus, q, v);
        }
      }
      if (proto == BW_NONE) {
        set_status(bus, tr("Kein Akku gefunden (JBD, Daly, JK probiert) – Kabel, A/B vertauscht, Baudrate?"));
        bw_wait(bus, BW_SEARCH_MS);
        continue;
      }
    } else {
      BmsWireVals v;
      if (bw_poll(bus, *p, proto, buf, v, ++polls % 3 == 0)) {
        fails = 0;
        bms_wire_feed(bus, proto, v);
      } else if (++fails >= 4) {
        logf("Bus %d: %s-Akku antwortet nicht mehr", bus + 1, bms_wire_name(proto));
        proto = BW_NONE;
        continue;
      }
    }
    snprintf(st, sizeof(st), fails ? tr("%s-Akku: Antwort fehlt (%d×)") : tr("%s-Akku verbunden"), bms_wire_name(proto),
             (int)fails);
    set_status(bus, st);
    bw_wait(bus, BW_POLL_MS);
  }
  if (!buf) set_status(bus, tr("Zu wenig Speicher"));
  heap_caps_free(buf);
  delete p;
  if (buf) set_status(bus, "");
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}
#endif   // WITH_BMS && BMS_RS485_ON

// ================================================================ Modus "Nordelettronica" (NE185/NE187, Beta)
// Protokollwissen aus Ehuntabi/nordelettronica-ne185-rs485 (CC0), class142/ne-rs485 und Smando87/ne274 (ohne Lizenz,
// nur Wissen) – eigene Umsetzung. Abfrage (Master): FF b1 00 00 SUM (Summe der 4 Bytes). Antwort 15 Byte:
// r0 Frischwasser (unteres Halbbyte), r1 = 02 (NE355: 10), r2 Bit 0 Grauwasser voll, r7/r8 Batterie (Wert - 30) / 10 V,
// r10 Bit 0 Licht innen, Bit 1 Licht aussen, Bit 2 Pumpe, r11 31 = Landstrom, r14 Summe r0..r13.
// Umschaltbefehle (an zwei Abfragen hintereinander): FF 01 00 C0 C0 innen, FF 02 00 C0 C1 aussen, FF 04 00 C0 C3 Pumpe.
struct NeState {
  bool has = false;
  uint32_t rx_ms = 0;
  int8_t fresh = -1;          // %, -1 = unbekannt
  bool grey = false;
  float v_house = NAN, v_start = NAN;
  uint8_t flags = 0;          // Bit 0 innen, 1 aussen, 2 Pumpe
  bool mains = false;
  bool master = false;        // Panel fragt selbst ab
  uint8_t want = 0;           // ausstehender Umschaltbefehl (Bit wie flags)
} s_ne;
const uint32_t NE_SILENT_MS = 3000, NE_POLL_MS = 100, NE_LOST_MS = 5000;

void ne_cmd(uint8_t *f, uint8_t b1, uint8_t b3) {
  f[0] = 0xFF;
  f[1] = b1;
  f[2] = 0x00;
  f[3] = b3;
  f[4] = (uint8_t)(f[0] + f[1] + f[2] + f[3]);
}

// gueltige 15-Byte-Antwort ab r? (unter Lock auswerten)
bool ne_resp(const uint8_t *r, uint8_t opt) {
  if (r[1] != 0x02 && r[1] != 0x10) return false;
  unsigned s = 0;
  for (int i = 0; i < 14; i++) s += r[i];
  if ((s & 0xFF) != r[14]) return false;
  Lock l;
  uint8_t w = r[0] & 0x0F;
  if (opt & RS485_NE_3RODS) s_ne.fresh = w == 0 ? 0 : w == 1 ? 33 : w == 3 ? 67 : w == 7 ? 100 : -1;
  else s_ne.fresh = w == 0 ? 0 : w == 1 ? 25 : w == 3 ? 50 : w == 7 ? 75 : w == 0xF ? 100 : -1;
  s_ne.grey = r[2] & 1;
  auto volt = [](uint8_t v) { float x = (v - 30) / 10.0f; return x >= 8 && x <= 16 ? x : NAN; };
  bool sw = opt & RS485_NE_SWAP;
  s_ne.v_house = volt(sw ? r[8] : r[7]);
  s_ne.v_start = volt(sw ? r[7] : r[8]);
  uint8_t fl = r[10] & 0x07;
  s_ne.want &= ~(s_ne.flags ^ fl) | 0xF8;   // hat sich der Zustand geaendert, ist der Befehl erledigt
  s_ne.flags = fl;
  s_ne.mains = r[11] == 0x31;
  s_ne.has = true;
  s_ne.rx_ms = millis();
  s_ver++;
  return true;
}

void ne_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
    s_ne = NeState();
  }
  Port *p = new Port(c, c.baud ? c.baud : 38400);
  logf("Bus %d Nordelettronica: UART%d RX %d TX %d DE %d%s", bus + 1, c.uart, c.rx, c.tx, c.de,
       (c.opt & RS485_NE_TX) ? ", Senden erlaubt" : ", nur mithoeren");
  uint8_t buf[64];
  size_t n = 0;
  uint32_t last_b = 0, other_ms = 0, next_poll = 0, sent_ms = 0;
  uint8_t poll_cnt = 0, cmd_left = 0, cmd_bit = 0;
  bool tx = c.opt & RS485_NE_TX;
  auto send_poll = [&](bool after_resp) {
    uint8_t f[5];
    uint8_t want;
    {
      Lock l;
      want = s_ne.want;
    }
    if (!cmd_left && want) {   // naechster Umschaltbefehl: an zwei Abfragen hintereinander
      cmd_bit = want & 1 ? 1 : want & 2 ? 2 : 4;
      cmd_left = 2;
    }
    if (cmd_left) {
      ne_cmd(f, cmd_bit, 0xC0);
      if (--cmd_left == 0) {
        Lock l;
        s_ne.want &= ~cmd_bit;   // nicht wiederholen (Umschalten!), Rueckmeldung zeigt das Ergebnis
      }
    } else if (after_resp) {
      return;   // Bedienteil ist Master: nur Befehle einfuegen
    } else {
      ne_cmd(f, (++poll_cnt & 15) == 0 ? 0x40 : 0x00, 0x00);
    }
    p->send(f, 5);
    sent_ms = millis();
  };
  while (!s_stop[bus]) {
    bool got = false;
    while (p->ser.available()) {
      uint8_t b = (uint8_t)p->ser.read();
      if (n < sizeof(buf)) buf[n++] = b;
      last_b = millis();
      got = true;
    }
    uint32_t now = millis();
    if (!got && n && now - last_b >= 4) {   // Pause: Block auswerten
      bool resp = false;
      for (size_t i = 0; i + 15 <= n; i++)
        if (ne_resp(buf + i, c.opt)) {
          resp = true;
          s_rx_ok[bus]++;
          break;
        }
      // Abfrage eines anderen Masters (Bedienteil)? Eigene (Echo) zaehlt nicht
      if (now - sent_ms > 20)
        for (size_t i = 0; i + 5 <= n; i++)
          if (buf[i] == 0xFF && buf[i + 2] == 0x00 && (uint8_t)(buf[i] + buf[i + 1] + buf[i + 2] + buf[i + 3]) == buf[i + 4]) {
            other_ms = now;
            break;
          }
      if (!resp && n >= 15) s_rx_bad[bus]++;
      n = 0;
      // Bedienteil ist Master: Befehl direkt nach der Antwort einfuegen
      if (resp && tx && now - other_ms < NE_SILENT_MS) {
        vTaskDelay(pdMS_TO_TICKS(2));
        send_poll(true);
      }
    }
    bool master = tx && (now - other_ms >= NE_SILENT_MS);
    {
      Lock l;
      if (s_ne.master != master) {
        s_ne.master = master;
        s_ver++;
      }
    }
    if (master && n == 0 && (int32_t)(now - next_poll) >= 0) {
      next_poll = now + NE_POLL_MS;
      send_poll(false);
    }
    // Stand
    static uint32_t st_ms = 0;
    if (now - st_ms > 1000) {
      st_ms = now;
      bool on;
      {
        Lock l;
        on = s_ne.has && now - s_ne.rx_ms < NE_LOST_MS;
      }
      set_status(bus, !on ? tr("Nordelettronica: keine Daten – A/B tauschen, Bedienteil eingeschaltet?")
                      : master ? tr("Nordelettronica verbunden (Panel fragt selbst ab)")
                               : tr("Nordelettronica verbunden (hört mit)"));
    }
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  delete p;
  set_status(bus, "");
  {
    Lock l;
    s_ne = NeState();
    s_ver++;
  }
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}

bool ne_running() {
  for (int b = 0; b < RS485_NB; b++)
    if (s_task[b] && s_cfg[b].on && s_cfg[b].mode == RS485_M_NE) return true;
  return false;
}
bool ne_tx_allowed() {
  for (int b = 0; b < RS485_NB; b++)
    if (s_task[b] && s_cfg[b].on && s_cfg[b].mode == RS485_M_NE) return s_cfg[b].opt & RS485_NE_TX;
  return false;
}

// ================================================================ Modus "ArSilicii" (TTK-Bus, Beta)
// Protokollwissen aus pkoevesdi/ars2mqtt (ohne Lizenz, nur Wissen) – eigene Umsetzung. Eindraht-Bus mit LIN-Pegel,
// 19200 Baud. Bedienteil = Master: alle ~8,2 ms eine Kennung (8O1) in der Folge 55 78 49 BA 55 A6 8B 64. Nach 78 zwei
// gleiche Befehlsbytes (8E1): Bit 0 Pumpe, 1 Licht, 2 Aussenlicht, 7 Fuellstand abfragen (0 = aktiv). Der Elektroblock
// antwortet nach 78 und BA mit 5 Byte (8E1), Byte 5 = XOR der ersten vier. 78: r1 Aufbau-, r3 Starterbatterie (0,1 V).
// BA: r0 Bit 0–2 Relais (wie im Befehl), r1 Bit 1–3 Frischwasser S1 niedrig/mittel/voll, Bit 5–7 Grauwasser S2,
// r2 Bit 1 Sicherung draussen, Bit 5 Landstrom, Bit 6 S1 Ueberlauf, r3 Bit 1–3 Grauwasser S3.
// Gelesen wird durchgehend in 8E1 (Kennungen kommen mit Paritaetsfehler, bleiben aber im Puffer); erkannt wird ein Rahmen
// an Pruefsumme und daran, dass danach wieder eine bekannte Kennung folgt.
struct ArsState {
  bool has = false;           // gueltige Antwort gesehen
  uint32_t rx_ms = 0;
  float v_house = NAN, v_start = NAN;
  int8_t lvl[3] = {-1, -1, -1};   // S1 Frischwasser, S2/S3 Grauwasser in %, -1 = noch nie abgefragt
  bool s3 = false;            // Grauwasser S3 hat schon etwas gemeldet (sonst nicht anzeigen)
  uint8_t relays = 0;         // Rueckmeldung: Bit 0 Pumpe, 1 Licht, 2 Aussenlicht
  bool relays_ok = false;
  bool mains = false, fuse = false, overflow = false;
  uint8_t cmd = 0x80;         // zuletzt gesehenes Befehlsbyte (eigenes oder vom Bedienteil)
  bool master = false;        // Panel ersetzt das Bedienteil
  bool other = false;         // als Master in der Horchpause fremde Bytes gesehen (Bedienteil doch am Bus)
  int16_t want = -1;          // Master: gewuenschte Relais (-1 = erst aus der Rueckmeldung uebernehmen)
  uint8_t st[5] = {}, vt[5] = {};   // letzte Antworten roh (serieller Befehl "rs485")
  uint8_t ring[32] = {};      // letzte Bytes am Bus
  uint8_t ring_pos = 0;
  uint32_t frames = 0, junk = 0;
} s_ars;
const uint32_t ARS_LOST_MS = 3000, ARS_SILENT_MS = 1500, ARS_SLOT_US = 8200;
const uint32_t ARS_QUERY_MS = 5000, ARS_QUERY_EVERY_MS = 300000, ARS_CHECK_EVERY_MS = 30000;
const uint8_t ARS_SEQ[8] = {0x55, 0x78, 0x49, 0xBA, 0x55, 0xA6, 0x8B, 0x64};

bool ars_pid(uint8_t b) {
  for (uint8_t x : ARS_SEQ)
    if (x == b) return true;
  return false;
}
int8_t ars_lvl(uint8_t bits) { return bits & 4 ? 100 : bits & 2 ? 67 : bits & 1 ? 33 : 0; }   // niedrig/mittel/voll

void ars_take_v(uint8_t cmd, const uint8_t *r) {   // Antwort auf 78 (unter Lock)
  float h = r[1] ? r[1] / 10.0f : NAN, s = r[3] ? r[3] / 10.0f : NAN;
  bool ch = !s_ars.has || s_ars.cmd != cmd || !(h == s_ars.v_house || (isnan(h) && isnan(s_ars.v_house))) ||
            !(s == s_ars.v_start || (isnan(s) && isnan(s_ars.v_start)));
  s_ars.cmd = cmd;
  s_ars.v_house = h;
  s_ars.v_start = s;
  memcpy(s_ars.vt, r, 5);
  s_ars.has = true;
  s_ars.rx_ms = millis();
  s_ars.frames++;
  if (ch) s_ver++;
}

void ars_take_st(const uint8_t *r) {   // Antwort auf BA (unter Lock)
  ArsState o = s_ars;
  s_ars.relays = r[0] & 7;
  s_ars.relays_ok = true;
  // Tanksonden: nur waehrend einer Fuellstandsabfrage (Befehl Bit 7 = 0) oder wenn eine Sonde etwas meldet – sonst
  // bleibt der letzte Stand stehen (die Sonden sind ausserhalb der Abfrage vermutlich stromlos)
  uint8_t s1 = (r[1] >> 1) & 7, s2 = (r[1] >> 5) & 7, s3 = (r[3] >> 1) & 7;
  if (!(s_ars.cmd & 0x80) || s1 || s2 || s3) {
    s_ars.lvl[0] = ars_lvl(s1);
    s_ars.lvl[1] = ars_lvl(s2);
    s_ars.lvl[2] = ars_lvl(s3);
  }
  if (s3) s_ars.s3 = true;
  s_ars.fuse = r[2] & 0x02;
  s_ars.mains = r[2] & 0x20;
  s_ars.overflow = r[2] & 0x40;
  memcpy(s_ars.st, r, 5);
  s_ars.has = true;
  s_ars.rx_ms = millis();
  s_ars.frames++;
  // Wunschzustand folgt der Rueckmeldung, solange das Panel nicht Master ist bzw. ihn noch nicht kennt (nie blind schalten)
  if (!s_ars.master || s_ars.want < 0) s_ars.want = s_ars.relays;
  if (!o.has || !o.relays_ok || o.relays != s_ars.relays || memcmp(o.lvl, s_ars.lvl, 3) || o.s3 != s_ars.s3 ||
      o.fuse != s_ars.fuse || o.mains != s_ars.mains || o.overflow != s_ars.overflow)
    s_ver++;
}

// Bytestrom zerlegen; liefert, wie viele Bytes verbraucht sind (der Rest wartet auf mehr)
size_t ars_parse(const uint8_t *b, size_t n, int bus) {
  size_t i = 0;
  while (i < n) {
    uint8_t c = b[i];
    if (c == 0x78) {   // 78 c c, dann 5 Byte Antwort
      if (i + 3 >= n) break;
      if (b[i + 1] == b[i + 2]) {
        const uint8_t *r = b + i + 3;
        if (i + 8 < n && (r[0] ^ r[1] ^ r[2] ^ r[3] ^ r[4]) == 0 && ars_pid(b[i + 8])) {
          Lock l;
          ars_take_v(b[i + 1], r);
          s_rx_ok[bus]++;
          i += 8;
          continue;
        }
        if (ars_pid(r[0])) {   // Elektroblock schweigt: gleich die naechste Kennung (r0 ist sonst 00)
          Lock l;
          s_ars.cmd = b[i + 1];
          i += 3;
          continue;
        }
        if (i + 8 >= n) break;   // Antwort noch unterwegs
      }
    } else if (c == 0xBA) {   // BA, dann 5 Byte Antwort
      if (i + 1 >= n) break;
      const uint8_t *r = b + i + 1;
      if (i + 6 < n && (r[0] ^ r[1] ^ r[2] ^ r[3] ^ r[4]) == 0 && ars_pid(b[i + 6])) {
        Lock l;
        ars_take_st(r);
        s_rx_ok[bus]++;
        i += 6;
        continue;
      }
      if (ars_pid(r[0])) {   // ohne Antwort (r0 = Relais 0–7, nie eine Kennung)
        i++;
        continue;
      }
      if (i + 6 >= n) break;
    } else if (ars_pid(c)) {   // Kennung ohne Antwort
      i++;
      continue;
    }
    {
      Lock l;
      s_ars.junk++;
    }
    i++;
  }
  return i;
}

void ars_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
    s_ars = ArsState();
  }
  Port *p = new Port(c, c.baud ? c.baud : 19200);
  bool par = p->ser.setParity('E');
  const bool want_tx = c.opt & RS485_ARS_TX;
  const bool tx_ok = want_tx && par && c.tx >= 0;
  logf("Bus %d ArSilicii: UART%d RX %d TX %d%s", bus + 1, c.uart, c.rx, c.tx,
       tx_ok ? ", ersetzt das Bedienteil" : want_tx ? ", Senden nicht moeglich (Schnittstelle/TX)" : ", nur mithoeren");
  uint8_t buf[96];
  size_t n = 0;
  uint32_t last_b = millis(), start_ms = millis(), check_ms = millis(), pause_until = 0, q_until = 0, q_next = 0;
  uint32_t mine_ms = 0;   // zuletzt selbst gesendet (Echo des LIN-Moduls)
  bool master = false, pausing = false;
  uint8_t slot = 0;
  int64_t next_us = esp_timer_get_time();
  auto send = [&](uint8_t pid, int cmd) {
    if (p->de >= 0) digitalWrite(p->de, HIGH);
    p->ser.setParity('O');
    p->ser.write(&pid, 1);
    p->ser.flush();
    p->ser.setParity('E');
    if (cmd >= 0) {
      uint8_t f[2] = {(uint8_t)cmd, (uint8_t)cmd};
      p->ser.write(f, 2);
      p->ser.flush();
    }
    if (p->de >= 0) digitalWrite(p->de, LOW);
    mine_ms = millis();
  };
  while (!s_stop[bus]) {
    if (p->ser.available()) {
      size_t n0 = n;
      const int64_t rx_us = esp_timer_get_time();   // ein Schub = eine Zeit (Mitschnitt)
      while (p->ser.available()) {
        if (n >= sizeof(buf)) {   // voll ohne Rahmen: Haelfte verwerfen
          memmove(buf, buf + sizeof(buf) / 2, sizeof(buf) / 2);
          n = sizeof(buf) / 2;
          n0 = 0;
        }
        buf[n++] = (uint8_t)p->ser.read();
#if WITH_ARS_SNIFF
        if (g_ars_sniff) ars_sniff_byte(buf[n - 1], rx_us);
#endif
      }
      last_b = millis();
      Lock l;
      for (size_t k = n0; k < n; k++) s_ars.ring[s_ars.ring_pos++ & 31] = buf[k];
      // Bytes waehrend der eigenen Sendepause: ein anderer Master (Bedienteil) ist am Bus
      if (pausing && last_b - mine_ms > 12) s_ars.other = true;
    }
    size_t used = ars_parse(buf, n, bus);
    if (used) {
      memmove(buf, buf + used, n - used);
      n -= used;
    }
    uint32_t now = millis();
    if (n && now - last_b > 50) {   // Rest ohne Fortsetzung verwerfen
      s_rx_bad[bus]++;
      n = 0;
    }
    bool other;
    int16_t want;
    {
      Lock l;
      other = s_ars.other;
      want = s_ars.want;
    }
    // Master werden: erlaubt, Bus seit 1,5 s still und kein anderer Master gesehen
    if (tx_ok && !master && !other && now - last_b >= ARS_SILENT_MS && now - start_ms >= ARS_SILENT_MS) {
      master = true;
      {
        Lock l;
        s_ars.want = -1;   // erst die frische Rueckmeldung abwarten, dann Befehle senden
      }
      next_us = esp_timer_get_time();
      check_ms = now;
      logf("Bus %d ArSilicii: Bus still – Panel ersetzt das Bedienteil", bus + 1);
    }
    if (master && other) {
      master = false;
      logf("Bus %d ArSilicii: anderer Master am Bus – Panel hoert nur noch mit", bus + 1);
    }
    if (tx_ok && !master && other && now - last_b >= ARS_SILENT_MS * 2) {   // Bedienteil wieder weg
      Lock l;
      s_ars.other = false;
    }
    {
      Lock l;
      if (s_ars.master != master) {
        s_ars.master = master;
        s_ver++;
      }
    }
    if (master) {
      // alle 30 s kurz schweigen und horchen, ob doch ein Bedienteil sendet
      if (!pausing && now - check_ms >= ARS_CHECK_EVERY_MS) {
        pausing = true;
        pause_until = now + 60;
      }
      if (pausing && (int32_t)(now - pause_until) >= 0) {
        pausing = false;
        check_ms = now;
        next_us = esp_timer_get_time();
      }
      int64_t us = esp_timer_get_time();
      if (!pausing && us >= next_us) {
        next_us += ARS_SLOT_US;
        if (us - next_us > 50000) next_us = us + ARS_SLOT_US;   // weit hinten: neu anfangen
        uint8_t pid = ARS_SEQ[slot];
        slot = (slot + 1) & 7;
        if (pid == 0x78) {
          if (want < 0) {
            pid = 0;   // Zustand der Relais noch unbekannt: noch keinen Befehl senden
          } else {
            if (!q_next || (int32_t)(now - q_next) >= 0) {   // Fuellstand abfragen: beim Start, dann alle 5 min
              q_until = now + ARS_QUERY_MS;
              q_next = now + ARS_QUERY_EVERY_MS;
            }
            uint8_t cmd = (uint8_t)(want & 7) | ((int32_t)(now - q_until) < 0 ? 0x00 : 0x80);
            send(pid, cmd);
          }
        } else {
          send(pid, -1);
        }
      }
    }
    // Stand
    static uint32_t st_ms = 0;
    if (now - st_ms > 1000) {
      st_ms = now;
      bool on;
      {
        Lock l;
        on = s_ars.has && now - s_ars.rx_ms < ARS_LOST_MS;
      }
      if (want_tx && !tx_ok)
        set_status(bus, c.tx < 0 ? tr("ArSilicii: TX-Pin fehlt – Panel hört nur mit")
                                 : tr("ArSilicii: „Bedienteil ersetzen“ geht nur an einer eingebauten Schnittstelle – Panel hört nur mit"));
      else if (!on)
        set_status(bus, master ? tr("ArSilicii: Elektroblock antwortet nicht – Datenader, Masse und Master-Widerstand am LIN-Modul prüfen")
                               : tr("ArSilicii: keine Daten – Datenader und LIN-Modul prüfen, Bedienteil eingeschaltet?"));
      else if (master)
        set_status(bus, tr("ArSilicii verbunden (Panel ersetzt das Bedienteil)"));
      else if (other || tx_ok)   // Senden erlaubt, aber nicht Master: der Bus ist nicht still
        set_status(bus, tr("ArSilicii: Bedienteil ist noch angeschlossen – Panel hört nur mit"));
      else
        set_status(bus, tr("ArSilicii verbunden (hört mit)"));
    }
    vTaskDelay(pdMS_TO_TICKS(1));
  }
  delete p;
  set_status(bus, "");
  {
    Lock l;
    s_ars = ArsState();
    s_ver++;
  }
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}

bool ars_running() {
  for (int b = 0; b < RS485_NB; b++)
    if (s_task[b] && s_cfg[b].on && s_cfg[b].mode == RS485_M_ARS) return true;
  return false;
}

// ================================================================ Modus "Solar/Wechselrichter" (Modbus RTU, Beta)
// EPEVER Tracer: Eingangsregister (04) 0x3100 PV V, 0x3101 PV A, 0x3102/03 PV W (L/H), 0x3104 Batterie V, 0x3105 Lade-A,
//   0x3106/07 Lade-W, 0x310C Last V, 0x310D Last A, 0x310E/0F Last W, 0x3110 Batterie °C, 0x3111 Regler °C (je /100),
//   0x311A Ladestand %, 0x3201 Status (Bit 2–3 Ladephase), 0x330C/0D Ertrag heute kWh/100. Spule 0x0002 Last ein/aus.
//   (oeffentliche EPEVER-Protokollbeschreibung)
// EPEVER iPower: 0x3108 Batterie V, 0x3109 A, 0x310A/0B W, 0x310C AC V, 0x310D AC A, 0x310E/0F AC W, 0x3111 °C, 0x3112
//   Kuehlkoerper °C (je /100), 0x3202 Status (Bit 0 laeuft, Bit 1 Fehler). Spule 0x11 Fernbedienung, 0x0F Ausgang.
//   (Protokollwissen fl4p/epever-ipower, MIT)
// SRNE: Halteregister (03) 0x0100 Ladestand %, 0x0101 Batterie V/10, 0x0102 Batterie A/10 (mit Vorzeichen), 0x0107 PV V/10,
//   0x0108 PV A/10, 0x0109 PV W; 0x0210 Zustand, 0x0213 Netz V/10, 0x0216 Ausgang V/10, 0x0218 Hz/100, 0x021B Last W,
//   0x021F Last %. (SRNE-Modbus-Beschreibung, ungeprueft)
struct SolState {
  bool has = false;
  uint8_t type = 0;
  float pv_v = NAN, pv_a = NAN, pv_w = NAN, bat_v = NAN, bat_a = NAN, chg_w = NAN, load_v = NAN, load_a = NAN,
        load_w = NAN, bat_t = NAN, dev_t = NAN, sink_t = NAN, soc = NAN, today = NAN, ac_v = NAN, ac_a = NAN, ac_w = NAN,
        hz = NAN, grid_v = NAN, load_pct = NAN;
  int st = -1;        // Tracer: Ladephase 0–3; iPower: Statusbits; SRNE: Zustand
  bool out = false;   // Last-Ausgang bzw. Wechselrichter an
  uint32_t rx_ms = 0;
};
SolState s_sol;
int8_t s_sol_want = -1;   // Schaltbefehl
const uint32_t SOL_LOST_MS = 30000;

bool sol_running() {
  for (int b = 0; b < RS485_NB; b++)
    if (s_task[b] && s_cfg[b].on && s_cfg[b].mode == RS485_M_SOLAR) return true;
  return false;
}
uint8_t sol_opt() {
  for (int b = 0; b < RS485_NB; b++)
    if (s_task[b] && s_cfg[b].on && s_cfg[b].mode == RS485_M_SOLAR) return s_cfg[b].opt;
  return 0;
}

// Register lesen (fc 3/4): Werte in w[], true = ok
bool sol_read(int bus, Port &p, uint8_t addr, uint8_t fc, uint16_t reg, uint8_t qty, uint16_t *w) {
  uint8_t q[] = {addr, fc, (uint8_t)(reg >> 8), (uint8_t)reg, 0, qty}, r[96];
  int n = mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  if (n < 5 || r[2] != qty * 2 || n < 5 + qty * 2) return false;
  for (int i = 0; i < qty; i++) w[i] = (r[3 + 2 * i] << 8) | r[4 + 2 * i];
  return true;
}
bool sol_coil(int bus, Port &p, uint8_t addr, uint16_t coil, bool on) {
  uint8_t q[] = {addr, 0x05, (uint8_t)(coil >> 8), (uint8_t)coil, (uint8_t)(on ? 0xFF : 0x00), 0}, r[16];
  return mb_txn(bus, p, q, sizeof(q), r, sizeof(r)) >= 8;
}

void sol_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
    s_sol = SolState();
    s_sol_want = -1;
  }
  uint8_t type = c.opt & 3, addr = c.opt >> 3;
  if (!addr) addr = 1;
  Port *p = new Port(c, c.baud ? c.baud : type == RS485_SOL_SRNE ? 9600 : 115200);
  logf("Bus %d Solar (%u) Adresse %u: UART%d RX %d TX %d", bus + 1, (unsigned)type, (unsigned)addr, c.uart, c.rx, c.tx);
  uint32_t next = 0;
  while (!s_stop[bus]) {
    int8_t want;
    {
      Lock l;
      want = s_sol_want;
      s_sol_want = -1;
    }
    if (want >= 0 && (c.opt & RS485_SOL_TX)) {
      bool ok = type == RS485_SOL_TRACER ? sol_coil(bus, *p, addr, 0x0002, want)
                : type == RS485_SOL_IPOWER ? (sol_coil(bus, *p, addr, 0x0011, true) && sol_coil(bus, *p, addr, 0x000F, want))
                                           : false;
      logf("Bus %d Solar: Ausgang %s %s", bus + 1, want ? "ein" : "aus", ok ? "ok" : "abgelehnt");
      next = 0;
    }
    if ((int32_t)(millis() - next) < 0) {
      vTaskDelay(pdMS_TO_TICKS(50));
      continue;
    }
    next = millis() + 2000;
    SolState s;
    {
      Lock l;
      s = s_sol;
    }
    s.type = type;
    uint16_t w[20];
    bool ok = false;
    auto u32 = [&](int i) { return (float)((uint32_t)w[i] | ((uint32_t)w[i + 1] << 16)); };
    if (type == RS485_SOL_TRACER) {
      if (sol_read(bus, *p, addr, 4, 0x3100, 18, w)) {
        ok = true;
        s.pv_v = w[0] / 100.0f;
        s.pv_a = w[1] / 100.0f;
        s.pv_w = u32(2) / 100.0f;
        s.bat_v = w[4] / 100.0f;
        s.bat_a = w[5] / 100.0f;
        s.chg_w = u32(6) / 100.0f;
        s.load_v = w[12] / 100.0f;
        s.load_a = w[13] / 100.0f;
        s.load_w = u32(14) / 100.0f;
        s.bat_t = (int16_t)w[16] / 100.0f;
        s.dev_t = (int16_t)w[17] / 100.0f;
      }
      if (ok && sol_read(bus, *p, addr, 4, 0x311A, 1, w)) s.soc = w[0];
      if (ok && sol_read(bus, *p, addr, 4, 0x3201, 1, w)) s.st = (w[0] >> 2) & 3;
      if (ok && sol_read(bus, *p, addr, 4, 0x330C, 2, w)) s.today = u32(0) / 100.0f;
      if (ok) {
        uint8_t q[] = {addr, 0x01, 0x00, 0x02, 0x00, 0x01}, r[16];   // Spule 2: Last an?
        if (mb_txn(bus, *p, q, sizeof(q), r, sizeof(r)) >= 6) s.out = r[3] & 1;
      }
    } else if (type == RS485_SOL_IPOWER) {
      if (sol_read(bus, *p, addr, 4, 0x3108, 11, w)) {
        ok = true;
        s.bat_v = w[0] / 100.0f;
        s.bat_a = w[1] / 100.0f;
        s.chg_w = u32(2) / 100.0f;
        s.ac_v = w[4] / 100.0f;
        s.ac_a = w[5] / 100.0f;
        s.ac_w = u32(6) / 100.0f;
        s.dev_t = (int16_t)w[9] / 100.0f;
        s.sink_t = (int16_t)w[10] / 100.0f;
      }
      if (ok && sol_read(bus, *p, addr, 4, 0x3202, 1, w)) {
        s.st = w[0];
        s.out = w[0] & 1;
      }
    } else {
      if (sol_read(bus, *p, addr, 3, 0x0100, 10, w)) {
        ok = true;
        s.soc = w[0];
        s.bat_v = w[1] / 10.0f;
        s.bat_a = (int16_t)w[2] / 10.0f;
        s.pv_v = w[7] / 10.0f;
        s.pv_a = w[8] / 10.0f;
        s.pv_w = w[9];
      }
      if (ok && sol_read(bus, *p, addr, 3, 0x0210, 16, w)) {
        s.st = w[0];
        s.grid_v = w[3] / 10.0f;
        s.ac_v = w[6] / 10.0f;
        s.hz = w[8] / 100.0f;
        s.load_w = w[11];
        s.load_pct = w[15];
        s.out = s.st == 5;
      }
    }
    {
      Lock l;
      if (ok) {
        s.has = true;
        s.rx_ms = millis();
        s_sol = s;
        s_ver++;
      }
    }
    set_status(bus, ok ? tr("Gerät antwortet") : tr("Keine Antwort – Adresse, Baudrate und A/B prüfen"));
  }
  delete p;
  set_status(bus, "");
  {
    Lock l;
    s_sol = SolState();
    s_ver++;
  }
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- starten / stoppen
void bus_stop(int bus) {
  if (!s_task[bus]) return;
  s_stop[bus] = true;
  for (int i = 0; i < 250 && s_task[bus]; i++) vTaskDelay(pdMS_TO_TICKS(20));
}

// Schnittstelle frei? (andere laufende Anschluesse, Hobby, Votronic, LIN-Heizung, Zigbee)
bool uart_free(int bus, int u, int rx, int tx) {
  for (int o = 0; o < RS485_NB; o++)
    if (o != bus && s_cfg[o].on && s_task[o] && s_cfg[o].uart == u) return false;
  // Hobby/Votronic am Kabel belegen die Schnittstelle nur, wenn ein Pin eingetragen ist (eingeschaltet, aber nie
  // eingerichtet = blockierte sonst z. B. dem BT-Modul die letzte freie Schnittstelle)
  {
    HobbyCfg h = hobby_cfg();
    VotronicCfg v = votronic_cfg();
    if (h.uart_on && h.uart == u && (h.rx >= 0 || h.tx >= 0)) return false;
    if (v.uart_on && v.uart == u && v.rx >= 0) return false;
  }
  if (lin_uses(u, rx, tx) || cibus_uses(u, rx, tx)) return false;
  // GPS, Meshtastic, Modem und N-BUS halten ihre Schnittstelle selbst – sonst nimmt das BT-Modul dieselbe
  if (gps_uses(u, rx, tx) || mesh_uses(u, rx, tx) || modem_uses(u, rx, tx) || nbus_uses(u, rx, tx) || masscombi_uses(u, rx, tx))
    return false;
#if WITH_ZB_DIRECT
  if (zbd_enabled() && u == (int)ZBD_UART) return false;
#endif
  return true;
}

void bus_apply(int bus) {
  bus_stop(bus);
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
  }
  if (!c.on) {
    set_status(bus, "");
    return;
  }
  if (bus == BTMOD_BUS) {   // BT-Modul: freie Schnittstelle selbst waehlen (von oben, die unteren nehmen die anderen)
    c.uart = 0;
    for (int u = rs485_uart_count() - 1; u >= 1 && !c.uart; u--)
      if (uart_free(bus, u, c.rx, c.tx)) c.uart = (int8_t)u;
    if (!c.uart) {
      set_status(bus, tr("Keine freie serielle Schnittstelle für das BT-Modul"));
      return;
    }
    Lock l;
    s_cfg[bus].uart = c.uart;
  }
  if (serport_is_ext(c.uart)) {   // SC16IS752 (UART 10..19): Pins haengen am Baustein
    if (!serport_ext_ok(c.uart)) {
      set_status(bus, tr("Diesen SC16IS752 unter „Sensoren am Kabel“ einrichten"));
      return;
    }
    if (bus == BTMOD_BUS || c.mode == RS485_M_SAT || c.baud > SERPORT_EXT_MAX_BAUD) {
      set_status(bus, tr("Für diese Geschwindigkeit ist der SC16IS752 zu langsam (bis 38400 Baud)"));
      return;
    }
  } else if (serport_is_soft(c.uart) && (bus == BTMOD_BUS || c.mode == RS485_M_SAT || c.baud > SERPORT_SOFT_MAX_BAUD)) {
    set_status(bus, serport_baud_err(c.uart));   // Software-UART: nur langsame Busse (Modbus 9600 usw.)
    return;
  } else if (c.rx < 0 || c.tx < 0 || !serport_pin_uart_ok(c.uart, rs485_uart_count())) {
    set_status(bus, tr(bus == BTMOD_BUS ? "RX- und TX-Pin für das BT-Modul einstellen" : "Schnittstelle, RX- und TX-Pin einstellen"));
    return;
  }
  for (int o = 0; o < RS485_NB; o++) {
    if (o == bus || !s_cfg[o].on || !s_task[o]) continue;
    // Gleicher Modus zweimal nur bei Akkus (je Anschluss einer); das BT-Modul hat seinen eigenen Anschluss
    if (bus < RS485_BUSES && o < RS485_BUSES && s_cfg[o].mode == c.mode && c.mode != RS485_M_BMS) {
      set_status(bus, tr("Dieser Modus läuft schon am anderen Anschluss"));
      return;
    }
    if (s_cfg[o].uart == c.uart) {
      set_status(bus, tr(o == BTMOD_BUS ? "Diese Schnittstelle nutzt schon das BT-Modul" : "Diese Schnittstelle nutzt schon der andere Anschluss"));
      return;
    }
    if (!serport_is_ext(c.uart) && !serport_is_ext(s_cfg[o].uart) &&
        (s_cfg[o].rx == c.rx || s_cfg[o].tx == c.tx || s_cfg[o].rx == c.tx || s_cfg[o].tx == c.rx)) {
      set_status(bus, tr("Diese Pins nutzt schon ein anderer Anschluss"));
      return;
    }
  }
  if (btmod_hci_uart() == c.uart) {   // Funkteil des BT-Moduls (btmod_hci.cpp)
    set_status(bus, tr("Diese Schnittstelle nutzt schon das BT-Modul"));
    return;
  }
  if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart)) {
    set_status(bus, tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)"));
    return;
  }
  if (serport_is_ext(c.uart)) c.rx = c.tx = -1;   // Pins des Panels bleiben frei
  if (lin_uses(c.uart, c.rx, c.tx) || (c.de >= 0 && lin_uses(-1, c.de, c.de))) {
    set_status(bus, tr("Diese Schnittstelle oder diese Pins nutzt schon die Heizung (LIN)"));
    return;
  }
  if (cibus_uses(c.uart, c.rx, c.tx) || (c.de >= 0 && cibus_uses(-1, c.de, c.de))) {
    set_status(bus, tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)"));
    return;
  }
  {
    std::string e = panel_pins_io_conflict({c.rx, c.tx, c.de});   // Schalter/Sensoren am Kabel, Pins des Boards
    if (!e.empty()) {
      set_status(bus, e);
      return;
    }
  }
#if WITH_ZB_DIRECT
  // Zigbee-Modul (rundes Panel: UART2 an der Buchse J34) – nie gleichzeitig dieselbe Schnittstelle oder dieselben Pins
  if (zbd_enabled() && (c.uart == (int)ZBD_UART || c.rx == ZBD_RX || c.rx == ZBD_TX || c.tx == ZBD_RX || c.tx == ZBD_TX)) {
    set_status(bus, tr("Diese Schnittstelle oder diese Pins nutzt schon das Zigbee-Modul"));
    return;
  }
#endif
  s_stop[bus] = false;
  s_rx_ok[bus] = s_rx_bad[bus] = s_timeouts[bus] = 0;
  if (c.mode == RS485_M_BMS) {
#if WITH_BMS && BMS_RS485_ON
    xTaskCreatePinnedToCore(bw_task, "rs485bms", 4096, (void *)(intptr_t)bus, 2, &s_task[bus], 1);
#else
    set_status(bus, tr("Akkus am RS485-Kabel sind in dieser Firmware nicht enthalten"));
#endif
  } else if (c.mode == RS485_M_MODBUS) {
    xTaskCreatePinnedToCore(mb_task, "rs485mb", 4096, (void *)(intptr_t)bus, 2, &s_task[bus], 1);
  } else if (c.mode == RS485_M_NE) {
    xTaskCreatePinnedToCore(ne_task, "rs485ne", 3072, (void *)(intptr_t)bus, 3, &s_task[bus], 1);
  } else if (c.mode == RS485_M_ARS) {
    xTaskCreatePinnedToCore(ars_task, "rs485ars", 3072, (void *)(intptr_t)bus, 3, &s_task[bus], 1);
  } else if (c.mode == RS485_M_SOLAR) {
    xTaskCreatePinnedToCore(sol_task, "rs485sol", 3072, (void *)(intptr_t)bus, 2, &s_task[bus], 1);
  } else {
#if WITH_SATELLITES
    xTaskCreatePinnedToCore(sat_task, "rs485sat", 6144, (void *)(intptr_t)bus, 2, &s_task[bus], 1);
#else
    set_status(bus, tr("Satelliten sind in dieser Firmware nicht enthalten"));
#endif
  }
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void rs485_begin() {
  s_mtx = xSemaphoreCreateRecursiveMutex();
  if (!s_mtx) {   // interner RAM erschoepft: RS485 auslassen statt beim ersten Lock abzustuerzen
    log_e("RS485: kein Speicher fuer die Sperre – RS485 bleibt aus");
    return;
  }
  load_cfg();
  {   // BT-Modul: aus den Einstellungen (Baudrate bleibt aus load_cfg – das Modul hat sie zuletzt bestaetigt)
    Settings st = settings_copy();
    Rs485Cfg &c = s_cfg[BTMOD_BUS];
    // Stufe 2 (P4): die Leitung gehoert dem Funkteil (btmod_hci.cpp) – kein Satelliten-Anschluss
    c.on = st.btm_on && WITH_SATELLITES && !WITH_BTMOD_HCI;
    c.mode = RS485_M_SAT;
    c.rx = st.btm_rx;
    c.tx = st.btm_tx;
    c.de = -1;
    c.opt = 0;
    if (!c.baud) c.baud = 921600;   // direkt Pin an Pin: schnell; das Modul sucht die Rate selbst
  }
  for (int b = 0; b < RS485_NB; b++) bus_apply(b);
}

// Freie Schnittstelle fuer den Funkteil des BT-Moduls (btmod_hci.cpp), von oben gesucht; -1 = keine
int rs485_free_uart(int8_t rx, int8_t tx) {
  for (int u = rs485_uart_count() - 1; u >= 1; u--)
    if (uart_free(-1, u, rx, tx)) return u;
  return -1;
}

void rs485_btmod_set(bool on, int8_t rx, int8_t tx) {
  if (!s_mtx || WITH_BTMOD_HCI) return;   // Stufe 2: Einstellung wirkt beim naechsten Start (btmod_hci.cpp)
  {
    Lock l;
    Rs485Cfg &c = s_cfg[BTMOD_BUS];
    if (c.on == on && c.rx == rx && c.tx == tx && (s_task[BTMOD_BUS] || !on)) return;
    c.on = on && WITH_SATELLITES;
    c.mode = RS485_M_SAT;
    c.rx = rx;
    c.tx = tx;
    c.de = -1;
    if (!c.baud) c.baud = 921600;
    s_ver++;
  }
  save_cfg(BTMOD_BUS);
  bus_apply(BTMOD_BUS);
}

Rs485Cfg rs485_cfg(int bus) {
  if (!s_mtx || bus < 0 || bus >= RS485_NB) return Rs485Cfg();
  Lock l;
  return s_cfg[bus];
}

void rs485_set_cfg(int bus, const Rs485Cfg &c) {
  if (!s_mtx || bus < 0 || bus >= RS485_NB) return;
  {
    Lock l;
    const Rs485Cfg &o = s_cfg[bus];
    if (o.on == c.on && o.mode == c.mode && o.uart == c.uart && o.rx == c.rx && o.tx == c.tx && o.de == c.de && o.baud == c.baud &&
        o.opt == c.opt)
      return;
    s_cfg[bus] = c;
    if (s_cfg[bus].mode > RS485_M_MAX) s_cfg[bus].mode = RS485_M_SAT;
    s_ver++;
  }
  save_cfg(bus);
  bus_apply(bus);
}

std::string rs485_status(int bus) {
  if (!s_mtx || bus < 0 || bus >= RS485_NB) return "";
  Lock l;
  if (!s_cfg[bus].on) return tr("Aus");
  return s_status[bus];
}

int rs485_uart_count() { return SOC_UART_HP_NUM; }

uint32_t rs485_version() {
  if (!s_mtx) return 0;
  Lock l;
  return s_ver;
}

bool rs485_bus_running(int bus) { return s_mtx && bus >= 0 && bus < RS485_NB && s_task[bus]; }

bool rs485_active() {
  if (!s_mtx) return false;
  for (int b = 0; b < RS485_NB; b++)
    if (s_task[b]) return true;
  return false;
}

void rs485_search(uint32_t ms) {
  uint32_t until = millis() + ms;
  s_search_until = until ? until : 1;
}

void rs485_print_debug() {
  if (!s_mtx) return;
  Lock l;
  for (int b = 0; b < RS485_NB; b++) {
    const Rs485Cfg &c = s_cfg[b];
    log_printf("RS485 Bus %d: %s, Modus %s, UART%d RX %d TX %d DE %d, Baud %lu, Task %s\n", b + 1, c.on ? "an" : "aus",
               c.mode == RS485_M_MODBUS ? "Modbus" : c.mode == RS485_M_BMS ? "Akku" : c.mode == RS485_M_NE ? "Nordelettronica" : c.mode == RS485_M_ARS ? "ArSilicii" : c.mode == RS485_M_SOLAR ? "Solar" : "Satelliten", c.uart, c.rx, c.tx, c.de, (unsigned long)c.baud,
               s_task[b] ? "laeuft" : "-");
    log_printf("  Status: %s | gueltig %lu, ungueltig %lu, ohne Antwort %lu\n", s_status[b].c_str(), (unsigned long)s_rx_ok[b],
               (unsigned long)s_rx_bad[b], (unsigned long)s_timeouts[b]);
  }
  if (ars_running()) {   // ArSilicii: Rohdaten fuer Mitschnitte (z. B. andere TTK-Varianten)
    const ArsState &a = s_ars;
    log_printf("  ArSilicii: %s%s, Rahmen %lu, fremde Bytes %lu, Befehl %02X, Wunsch %d\n", a.master ? "Master" : "hoert mit",
               a.other ? " (Bedienteil am Bus)" : "", (unsigned long)a.frames, (unsigned long)a.junk, a.cmd, (int)a.want);
    log_printf("  78-Antwort %02X %02X %02X %02X %02X | BA-Antwort %02X %02X %02X %02X %02X\n", a.vt[0], a.vt[1], a.vt[2], a.vt[3],
               a.vt[4], a.st[0], a.st[1], a.st[2], a.st[3], a.st[4]);
    char hx[32 * 3 + 1];
    for (int k = 0; k < 32; k++) snprintf(hx + k * 3, 4, "%02X ", a.ring[(a.ring_pos + k) & 31]);
    log_printf("  letzte Bytes: %s\n", hx);
  }
  uint32_t now = millis();
  for (auto &e : s_sats)
    log_printf("  Satellit %s: Anschluss %d, %s, zuletzt vor %ld s, Aussetzer %u\n", e.first.c_str(), e.second.bus + 1,
               e.second.online ? "verbunden" : "weg", e.second.ok_ms ? (long)((now - e.second.ok_ms) / 1000) : -1L,
               e.second.fails);
  for (int i = 0; i < RS485_MB_DEVS; i++)
    if (s_mb[i].ch)
      log_printf("  Modbus Adresse %d: %s (%s), %d Kanaele, %s, Relais %08lx\n", i + MB_FIRST_ADDR, s_mb[i].name.c_str(),
                 s_mb[i].fw.c_str(), s_mb[i].ch, s_mb[i].online ? "verbunden" : "weg", (unsigned long)s_mb[i].bits);
  log_printf("  Wandler-Echo: %s\n", s_mb_echo ? "ja" : "nein");
}

// ---------------------------------------------------------------- Satelliten
std::vector<Rs485Sat> rs485_sats() {
  std::vector<Rs485Sat> r;
  if (!s_mtx) return r;
  Lock l;
  uint32_t now = millis();
  for (auto &e : s_sats) {
    Rs485Sat s;
    s.id = e.first;
    s.online = e.second.online;
    s.bus = e.second.bus;
    s.age_s = e.second.ok_ms ? (int32_t)((now - e.second.ok_ms) / 1000) : -1;
    r.push_back(s);
  }
  return r;
}

bool rs485_sat_online(const std::string &sat) {
  if (!s_mtx) return false;
  Lock l;
  auto it = s_sats.find(sat);
  return it != s_sats.end() && it->second.online;
}

bool rs485_sat_cmd(const std::string &sat, const std::string &cmd_json) {
  if (!s_mtx) return false;
  Lock l;
  auto it = s_sats.find(sat);
  if (it == s_sats.end() || !it->second.online) return false;
  // derselbe Schalter nochmal (z. B. Schieberegler): den wartenden Befehl ersetzen statt anzuhaengen. Nur Schalter –
  // Geraete-Befehle ({"dev":..}) verschiedener Art (z. B. AC und DC einer Power Station) duerfen sich nicht ersetzen.
  bool sw = cmd_json.rfind("{\"switch\"", 0) == 0;
  for (size_t i = 1; sw && i < s_cmds.size(); i++)
    if (s_cmds[i].sat == sat && s_cmds[i].json.compare(0, 24, cmd_json, 0, 24) == 0) {
      s_cmds[i].json = cmd_json;
      s_cmds[i].tries = 0;
      return true;
    }
  if (s_cmds.size() >= 16) return false;
  SatCmd c;
  c.sat = sat;
  c.json = cmd_json;
  s_cmds.push_back(c);
  return true;
}

void rs485_sat_forget(const std::string &sat) {
  if (!s_mtx) return;
  {
    Lock l;
    if (!s_sats.erase(sat)) return;
    s_ver++;
  }
  save_sats();
}

bool rs485_sat_fw_start(const std::string &sat, uint8_t *img, size_t size, std::string &err) {
  auto drop = [&](const char *m) {
    err = tr(m);
    heap_caps_free(img);
    return false;
  };
  if (!img) return drop("kein Speicher");
#if !WITH_SATELLITES
  return drop("Satelliten sind in dieser Firmware nicht enthalten.");
#else
  // ESP-Abbild: erstes Byte 0xE9; ob der Chip passt, prueft der Satellit selbst beim ersten Block
  if (!s_mtx || size < 1024 || img[0] != 0xE9) return drop("Keine Firmware-Datei (.bin für ESP32)");
  // Firmware-Kennung im Abbild suchen ("SOC-FW-TAG:sat:esp32c3") – ohne sie ist es keine Satelliten-Firmware
  std::string tag;
  {
    const size_t pl = strlen(SOC_FW_TAG_PREFIX);
    const uint8_t *h = (const uint8_t *)memmem(img, size, SOC_FW_TAG_PREFIX, pl);
    if (h) {
      const char *t = (const char *)h + pl;
      size_t max = std::min<size_t>(40, size - (t - (const char *)img));
      tag.assign(t, strnlen(t, max));
    }
  }
  if (tag.rfind("satupd:", 0) == 0) return drop("Das ist der Kabel-Updater, nicht die Satelliten-Firmware");
  if (tag.rfind("sat:", 0) != 0 && tag.rfind("satdisp:", 0) != 0 && tag.rfind("satbt:", 0) != 0)
    return drop("Keine Satelliten-Firmware (Kennung fehlt – Firmware ab 0.2.32 nötig)");
  {
    Lock l;
    if (s_fw.img || s_fw_st.state == 1) return drop("Es läuft schon ein Update");
    if (!s_sats.count(sat)) return drop("Satellit unbekannt");
    bool bus = false;
    for (int b = 0; b < RS485_NB; b++) bus |= s_task[b] && s_cfg[b].on && s_cfg[b].mode == RS485_M_SAT;
    if (!bus) return drop("Kein Anschluss im Modus „Satelliten“ eingeschaltet");
  }
  uint8_t d[16];
  mbedtls_md5(img, size, d);
  FwJob j;
  j.sat = sat;
  j.tag = tag;
  j.img = img;
  j.size = size;
  for (int i = 0; i < 16; i++) snprintf(j.md5 + i * 2, 3, "%02x", d[i]);
  Lock l;
  s_fw = j;
  s_fw_st = Rs485FwState();
  s_fw_st.state = 1;
  s_fw_st.sat = sat;
  s_fw_st.msg = tr("Warte auf den Anschluss …");
  s_fw_st.size = size;
  s_ver++;
  return true;
#endif
}

Rs485FwState rs485_sat_fw_state() {
  if (!s_mtx) return Rs485FwState();
  Lock l;
  return s_fw_st;
}

void rs485_baud_test(int bus) {
  if (bus < 0 || bus >= RS485_NB) return;
  s_btest_req[bus] = true;
}

std::string rs485_baud_test_msg(int bus) {
  if (!s_mtx || bus < 0 || bus >= RS485_NB) return "";
  Lock l;
  return s_btest_msg[bus];
}

// ---------------------------------------------------------------- Modbus
std::vector<Rs485Dev> rs485_devices() {
  std::vector<Rs485Dev> r;
  if (!s_mtx) return r;
  Lock l;
  for (int i = 0; i < RS485_MB_DEVS; i++) {
    if (!s_mb[i].ch) continue;
    Rs485Dev d;
    d.slot = i;
    d.addr = i + MB_FIRST_ADDR;
    d.channels = s_mb[i].ch;
    d.name = s_mb[i].name;
    d.fw = s_mb[i].fw;
    d.online = s_mb[i].online;
    d.bits = s_mb[i].bits;
    r.push_back(d);
  }
  return r;
}

void rs485_dev_rename(uint8_t slot, const std::string &name) {
  if (!s_mtx || slot >= RS485_MB_DEVS) return;
  {
    Lock l;
    if (!s_mb[slot].ch || name.empty()) return;
    s_mb[slot].name = name.substr(0, 32);
    s_ver++;
  }
  save_mb(slot);
}

void rs485_dev_forget(uint8_t slot) {
  if (!s_mtx || slot >= RS485_MB_DEVS) return;
  {
    Lock l;
    s_mb[slot] = MbDev();
    s_ver++;
  }
  save_mb(slot);
}

static void ne_points(std::vector<SatPoint> &r) {   // Nordelettronica (Aufrufer haelt Lock)
  if (ne_running()) {
    bool ok = s_ne.has && millis() - s_ne.rx_ms < NE_LOST_MS;
    auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, bool valid, float v, bool on) {
      SatPoint p;
      p.kind = k;
      p.idx = idx;
      p.id = sat_point_id(k, idx);
      p.name = name;
      p.cls = cls;
      p.unit = unit;
      p.ok = ok && valid;
      p.value = v;
      p.on = on;
      p.age_s = ok ? 0 : -1;
      if (!ok) p.status = tr(TXT_SAT_OFFLINE);
      r.push_back(p);
    };
    add(SP_TANK, 1, tr("Frischwasser"), SC_LEVEL, "%", s_ne.fresh >= 0, s_ne.fresh, false);
    add(SP_TANK, 2, tr("Grauwasser"), SC_LEVEL, "%", true, s_ne.grey ? 100 : 0, false);
    add(SP_ANALOG, 1, tr("Aufbaubatterie"), SC_VOLTAGE, "V", !isnan(s_ne.v_house), s_ne.v_house, false);
    add(SP_ANALOG, 2, tr("Starterbatterie"), SC_VOLTAGE, "V", !isnan(s_ne.v_start), s_ne.v_start, false);
    add(SP_INPUT, 1, tr("Landstrom"), SC_ONOFF, "", true, s_ne.mains ? 1 : 0, s_ne.mains);
    const char *sw[3] = {tr("Licht innen"), tr("Licht außen"), tr("Wasserpumpe")};
    for (int i = 0; i < 3; i++) {
      bool on = (s_ne.flags >> i) & 1;
      add(SP_SWITCH, RS485_NE_SW + i, sw[i], SC_BINARY, "", true, on ? 1 : 0, on);
    }
  }
}

std::vector<SatPoint> rs485_ne_points() {
  std::vector<SatPoint> r;
  if (!s_mtx) return r;
  Lock l;
  ne_points(r);
  return r;
}

static void ars_points(std::vector<SatPoint> &r) {   // ArSilicii (Aufrufer haelt Lock)
  if (!ars_running()) return;
  bool ok = s_ars.has && millis() - s_ars.rx_ms < ARS_LOST_MS;
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, bool valid, float v, bool on) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && valid;
    p.value = v;
    p.on = on;
    p.age_s = ok ? 0 : -1;
    if (!ok) p.status = tr(TXT_SAT_OFFLINE);
    else if (!valid && k == SP_TANK) p.status = tr("Füllstand am Bedienteil abfragen");
    r.push_back(p);
  };
  add(SP_TANK, 21, tr("Frischwasser"), SC_LEVEL, "%", s_ars.lvl[0] >= 0, s_ars.lvl[0], false);
  add(SP_TANK, 22, tr("Grauwasser"), SC_LEVEL, "%", s_ars.lvl[1] >= 0, s_ars.lvl[1], false);
  if (s_ars.s3) add(SP_TANK, 23, tr("Grauwasser 2"), SC_LEVEL, "%", s_ars.lvl[2] >= 0, s_ars.lvl[2], false);
  add(SP_ANALOG, 21, tr("Aufbaubatterie"), SC_VOLTAGE, "V", !isnan(s_ars.v_house), s_ars.v_house, false);
  add(SP_ANALOG, 22, tr("Starterbatterie"), SC_VOLTAGE, "V", !isnan(s_ars.v_start), s_ars.v_start, false);
  add(SP_INPUT, 21, tr("Landstrom"), SC_ONOFF, "", s_ars.relays_ok, s_ars.mains ? 1 : 0, s_ars.mains);
  add(SP_INPUT, 22, tr("Sicherung außen"), SC_ONOFF, "", s_ars.relays_ok, s_ars.fuse ? 1 : 0, s_ars.fuse);
  add(SP_INPUT, 23, tr("Frischwasser Überlauf"), SC_ONOFF, "", s_ars.relays_ok, s_ars.overflow ? 1 : 0, s_ars.overflow);
  // Schalter 245 Licht (Bit 1), 246 Aussenlicht (Bit 2), 247 Wasserpumpe (Bit 0)
  const char *sw[3] = {tr("Licht"), tr("Außenlicht"), tr("Wasserpumpe")};
  for (int i = 0; i < 3; i++) {
    bool on = (s_ars.relays >> ((i + 1) % 3)) & 1;
    add(SP_SWITCH, RS485_ARS_SW + i, sw[i], SC_BINARY, "", s_ars.relays_ok, on ? 1 : 0, on);
  }
}

bool rs485_ars_running() {
  if (!s_mtx) return false;
  Lock l;
  return ars_running();
}

bool rs485_ars_master() {
  if (!s_mtx) return false;
  Lock l;
  return ars_running() && s_ars.master;
}

std::vector<SatPoint> rs485_ars_points() {
  std::vector<SatPoint> r;
  if (!s_mtx) return r;
  Lock l;
  ars_points(r);
  return r;
}

std::vector<SatPoint> rs485_points() {
  std::vector<SatPoint> r;
  if (!s_mtx) return r;
  Lock l;
  ne_points(r);
  ars_points(r);
  if (sol_running()) {   // Solar/Wechselrichter
    const SolState &s = s_sol;
    bool ok = s.has && millis() - s.rx_ms < SOL_LOST_MS;
    uint8_t opt = sol_opt(), type = opt & 3;
    auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, float v, bool on) {
      if (ok && k != SP_SWITCH && k != SP_INPUT && isnan(v)) return;
      SatPoint p;
      p.kind = k;
      p.idx = idx;
      p.id = sat_point_id(k, idx);
      p.name = name;
      p.cls = cls;
      p.unit = unit;
      p.ok = ok && (k == SP_SWITCH || k == SP_INPUT || !isnan(v));
      p.value = v;
      p.on = on;
      p.age_s = ok ? 0 : -1;
      if (!ok) p.status = tr(TXT_SAT_OFFLINE);
      r.push_back(p);
    };
    add(SP_ANALOG, 101, tr("PV Spannung"), SC_VOLTAGE, "V", s.pv_v, false);
    add(SP_ANALOG, 102, tr("PV Strom"), SC_CURRENT, "A", s.pv_a, false);
    add(SP_ANALOG, 103, tr("PV Leistung"), SC_POWER, "W", s.pv_w, false);
    add(SP_ANALOG, 104, tr("Batterie Spannung"), SC_VOLTAGE, "V", s.bat_v, false);
    add(SP_ANALOG, 105, tr("Batterie Strom"), SC_CURRENT, "A", s.bat_a, false);
    add(SP_ANALOG, 106, tr(type == RS485_SOL_IPOWER ? "Batterie Leistung" : "Ladeleistung"), SC_POWER, "W", s.chg_w, false);
    add(SP_ANALOG, 107, tr("Ladestand"), SC_LEVEL, "%", s.soc, false);
    add(SP_ANALOG, 108, tr("Last Spannung"), SC_VOLTAGE, "V", s.load_v, false);
    add(SP_ANALOG, 109, tr("Last Strom"), SC_CURRENT, "A", s.load_a, false);
    add(SP_ANALOG, 110, tr("Last Leistung"), SC_POWER, "W", s.load_w, false);
    add(SP_ANALOG, 111, tr("Ertrag heute"), SC_NONE, "kWh", s.today, false);
    add(SP_ANALOG, 112, tr("Ausgang Spannung"), SC_VOLTAGE, "V", s.ac_v, false);
    add(SP_ANALOG, 113, tr("Ausgang Strom"), SC_CURRENT, "A", s.ac_a, false);
    add(SP_ANALOG, 114, tr("Ausgang Leistung"), SC_POWER, "W", s.ac_w, false);
    add(SP_ANALOG, 115, tr("Netzspannung"), SC_VOLTAGE, "V", s.grid_v, false);
    add(SP_ANALOG, 116, tr("Frequenz"), SC_NONE, "Hz", s.hz, false);
    add(SP_ANALOG, 117, tr("Auslastung"), SC_LEVEL, "%", s.load_pct, false);
    add(SP_TEMP, 101, tr("Batterie Temperatur"), SC_TEMP, "°C", s.bat_t, false);
    add(SP_TEMP, 102, tr("Gerät Temperatur"), SC_TEMP, "°C", s.dev_t, false);
    add(SP_TEMP, 103, tr("Kühlkörper Temperatur"), SC_TEMP, "°C", s.sink_t, false);
    // Zustand als Text
    std::string st;
    if (type == RS485_SOL_TRACER && s.st >= 0) {
      static const char *ph[4] = {"lädt nicht", "Erhaltungsladung", "Hauptladung", "Ausgleichsladung"};
      st = tr(ph[s.st & 3]);
    } else if (type == RS485_SOL_IPOWER && s.st >= 0) {
      st = (s.st & 2) ? tr("Störung") : (s.st & 1) ? tr("läuft") : tr("aus");
    } else if (type == RS485_SOL_SRNE && s.st >= 0) {
      static const char *ms[11] = {"Startverzögerung", "Wartet", "Startet", "Sanftanlauf", "Netzbetrieb", "Wechselrichterbetrieb",
                                   "Wechsel auf Netz", "Wechsel auf Wechselrichter", "Batterie wird aktiviert", "Aus (Benutzer)", "Störung"};
      st = s.st <= 10 ? tr(ms[s.st]) : std::to_string(s.st);
    }
    bool run = type == RS485_SOL_TRACER ? s.st > 0 : s.out;
    add(SP_INPUT, 101, tr(type == RS485_SOL_TRACER ? "Laderegler lädt" : "Wechselrichter läuft"), SC_ONOFF, "", run ? 1 : 0, run);
    if (ok && !st.empty()) r.back().status = st;
    if (type != RS485_SOL_SRNE && (opt & RS485_SOL_TX))
      add(SP_SWITCH, RS485_SOL_SW, tr(type == RS485_SOL_TRACER ? "Last-Ausgang" : "Wechselrichter"), SC_BINARY, "", s.out ? 1 : 0, s.out);
  }
  for (int i = 0; i < RS485_MB_DEVS; i++) {
    const MbDev &d = s_mb[i];
    for (int c = 0; c < d.ch; c++) {
      SatPoint p;
      p.kind = SP_SWITCH;
      p.idx = (uint8_t)(i * RS485_MB_CH + c + 1);
      p.id = sat_point_id(SP_SWITCH, p.idx);
      p.name = d.name + " " + std::to_string(c + 1);
      p.cls = SC_BINARY;
      p.ok = d.online;
      p.on = (d.bits >> c) & 1;
      p.value = p.on ? 1 : 0;
      p.age_s = 0;
      if (!d.online) p.status = tr(TXT_SAT_OFFLINE);
      r.push_back(p);
    }
  }
  return r;
}

std::string rs485_point_device(uint8_t idx) {
  if (!s_mtx || idx < 1) return "";
  int slot = (idx - 1) / RS485_MB_CH;
  if (slot >= RS485_MB_DEVS) return "";
  Lock l;
  return s_mb[slot].name;
}

bool rs485_switch(uint8_t idx, bool on, std::string *err) {
  if (s_mtx && idx == RS485_SOL_SW && sol_running()) {   // Solar: Last-Ausgang bzw. Wechselrichter
    if (!(sol_opt() & RS485_SOL_TX) || (sol_opt() & 3) == RS485_SOL_SRNE) {
      if (err) *err = tr("Schalten ist nicht erlaubt.");
      return false;
    }
    Lock l;
    s_sol_want = on ? 1 : 0;
    return true;
  }
  if (s_mtx && idx >= RS485_ARS_SW && idx < RS485_ARS_SW + 3) {   // ArSilicii: Zustand im Befehlsbyte (nur als Master)
    Lock l;
    uint8_t bit = 1 << ((idx - RS485_ARS_SW + 1) % 3);
    if (!ars_running() || !s_ars.has) {
      if (err) *err = tr("ArSilicii: keine Verbindung.");
      return false;
    }
    if (!s_ars.master || s_ars.want < 0) {
      if (err) *err = tr("ArSilicii: Schalten nur mit „Bedienteil ersetzen“ (RS485-Einstellungen, Bedienteil abgesteckt).");
      return false;
    }
    s_ars.want = on ? (s_ars.want | bit) : (s_ars.want & ~bit);
    s_ars.relays = on ? (s_ars.relays | bit) : (s_ars.relays & ~bit);   // sofort anzeigen, die Rueckmeldung bestaetigt
    s_ver++;
    return true;
  }
  if (s_mtx && idx >= RS485_NE_SW && idx < RS485_NE_SW + 3) {   // Nordelettronica: Umschaltbefehl, wenn noetig
    Lock l;
    uint8_t bit = 1 << (idx - RS485_NE_SW);
    if (!ne_running() || !s_ne.has) {
      if (err) *err = tr("Nordelettronica: keine Verbindung.");
      return false;
    }
    if (!ne_tx_allowed()) {
      if (err) *err = tr("Schalten ist in den RS485-Einstellungen nicht erlaubt (nur mithören).");
      return false;
    }
    if (((s_ne.flags & bit) != 0) != on) s_ne.want |= bit;
    else s_ne.want &= ~bit;
    return true;
  }
  int slot = idx ? (idx - 1) / RS485_MB_CH : RS485_MB_DEVS, ch = idx ? (idx - 1) % RS485_MB_CH : 0;
  if (!s_mtx || slot >= RS485_MB_DEVS) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  Lock l;
  MbDev &d = s_mb[slot];
  if (ch >= d.ch) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (!d.online || s_mbcmds.size() >= 32) {
    if (err) *err = tr("Die Relaisplatine ist gerade nicht erreichbar.");
    return false;
  }
  MbCmd c = {(uint8_t)slot, (uint8_t)ch, on};
  s_mbcmds.push_back(c);
  d.bits = on ? (d.bits | (1UL << ch)) : (d.bits & ~(1UL << ch));   // sofort anzeigen, die Platine bestaetigt
  d.next_ms = millis() + MB_POLL_MS;
  s_ver++;
  return true;
}

#endif   // WITH_RS485
