// Lippert OneControl (WLAN-Gateway, TCP) – siehe lippert.h und docs/protokolle/lippert_onecontrol.md
//
// Rahmen: Nutzdaten + CRC-8 (Polynom 0x8C gespiegelt, Start 0x55), dann COBS-Abwandlung (Codebyte = Anzahl Bytes
// 0..63 + 64 × folgende Nullen 0..3), eingerahmt von 0x00 vorn und hinten.
// Meldungen des Gateways (nach dem Verbinden einfach mitlesen):
//   08 02 CC .. .. .. .. .. FF   Geraet: Busnummer CC (wechselt!), Funktion FF (bleibt gleich)
//   01 03 CC LL                  Tank CC: Fuellstand LL %
//   06 03 CC SS                  Relais CC: Bit 0 = an
// Schalten (je Befehl eigene Verbindung): 01 06 80 00 | 08 00 80 00 <7 Byte Kennung> | 02 80 40 CC 42 00 04 →
//   Antwort 06 8x .. .. 42 .. .. <Seed 4 Byte> | 06 80 40 CC 43 00 04 <TEA(Seed, B16B00B5) 4 Byte> | 00 80 42 CC 01/00
// Lizenzhinweis: Ablauf und Konstanten nach manos/HomeAssistant-Lippert-OneControl-Integration (MIT).
#include "app_config.h"
#include "lippert.h"
#if WITH_LIPPERT
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <vector>
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t READ_EVERY_MS = 10000, READ_MS = 3000, LOST_MS = 60000;

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
bool s_on = false;
std::string s_host = "192.168.1.1";
uint16_t s_port = 6969;
std::string s_status;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;

struct Dev {
  uint8_t ctr = 0;    // Busnummer (fluechtig)
  uint8_t func = 0;   // Funktion (bleibt), 0 = noch unbekannt
  int8_t relay = -1;  // 0/1, -1 = kein Relais
  int16_t tank = -1;  // %, -1 = kein Tank
  uint32_t ms = 0;
};
std::vector<Dev> s_dev;
struct Cmd {
  uint8_t func;
  bool on;
};
std::vector<Cmd> s_cmds;

// Funktionsnummer → Name; sw = darf geschaltet werden (Lichter, Pumpe, Boiler, Tankheizung)
struct FName {
  uint8_t f;
  const char *de;
  bool sw;
};
const FName NAMES[] = {
    {32, "Küche Deckenlicht", true}, {33, "Küche Wandlicht", true}, {41, "Wohnraum Deckenlicht", true},
    {48, "Eingangslicht", true},     {49, "Markisenlicht", true},   {50, "Außenlicht", true},
    {57, "Schlafraum Licht", true},  {58, "Wohnraum Licht", true},  {59, "Küche Licht", true},
    {63, "Bett Deckenlicht", true},  {122, "Umfeldlicht", true},    {3, "Boiler Gas", true},
    {4, "Boiler Elektro", true},     {5, "Wasserpumpe", true},      {107, "Tankheizung", true},
    {67, "Frischwasser", false},     {68, "Grauwasser", false},     {69, "Schwarzwasser", false},
    {70, "Gastank", false},          {176, "Gastank", false},       {71, "Generator-Tank", false},
    {95, "Generator", false},        {105, "Markise", false},       {88, "Stützen", false},
    {109, "Nivellierung", false},    {89, "Stütze vorn", false},    {90, "Stütze hinten", false},
    {96, "Dachhaube", false},        {97, "Slide-out", false},
};
const FName *fname(uint8_t f) {
  for (auto &n : NAMES)
    if (n.f == f) return &n;
  return nullptr;
}

void set_status(const std::string &t) {
  Lock l;
  if (s_status != t) {
    s_status = t;
    s_ver++;
  }
}

// ---------------------------------------------------------------- Rahmen
uint8_t crc8(const uint8_t *d, size_t n) {
  uint8_t c = 0x55;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0x8C : c >> 1;
  }
  return c;
}

void send(WiFiClient &c, const uint8_t *p, size_t n) {
  uint8_t data[24], out[32];
  if (n + 1 > sizeof(data)) return;
  memcpy(data, p, n);
  data[n] = crc8(p, n);
  n++;
  size_t o = 0, i = 0;
  out[o++] = 0;
  while (i < n) {
    size_t code = o++;
    uint8_t cnt = 0, zeros = 0;
    while (i < n && data[i] != 0 && cnt < 63) {
      out[o++] = data[i++];
      cnt++;
    }
    while (i < n && data[i] == 0 && zeros < 3) {
      i++;
      zeros++;
    }
    out[code] = cnt + zeros * 64;
  }
  out[o++] = 0;
  c.write(out, o);
}

struct Rx {
  uint8_t buf[96];
  size_t n = 0;
  bool over = false;
};

// Ein fertiger Rahmen (ohne CRC). Liefert den Seed, wenn es die Seed-Antwort ist.
bool on_frame(const uint8_t *f, size_t n, uint32_t *seed) {
  if (seed && n >= 11 && f[0] == 0x06 && (f[1] & 0x80) && f[4] == 0x42) {
    *seed = ((uint32_t)f[7] << 24) | ((uint32_t)f[8] << 16) | ((uint32_t)f[9] << 8) | f[10];
    return true;
  }
  Lock l;
  auto dev = [&](uint8_t ctr) -> Dev & {
    for (auto &d : s_dev)
      if (d.ctr == ctr) return d;
    s_dev.push_back(Dev());
    s_dev.back().ctr = ctr;
    return s_dev.back();
  };
  if (s_dev.size() > 64) return false;   // Schutz gegen Unsinn
  if (n >= 9 && f[0] == 0x08 && f[1] == 0x02 && f[8]) {
    uint8_t ctr = f[2], func = f[8];
    for (size_t i = 0; i < s_dev.size();)   // Busnummer hat gewechselt: alten Eintrag weg
      if (s_dev[i].func == func && s_dev[i].ctr != ctr) s_dev.erase(s_dev.begin() + i);
      else i++;
    Dev &d = dev(ctr);
    if (d.func != func) {
      d.func = func;
      d.relay = -1;
      d.tank = -1;
      s_ver++;
    }
  } else if (n >= 4 && f[0] == 0x01 && f[1] == 0x03) {
    Dev &d = dev(f[2]);
    int16_t v = f[3] > 100 ? 100 : f[3];
    if (d.tank != v) s_ver++;
    d.tank = v;
    d.ms = millis();
  } else if (n >= 4 && f[0] == 0x06 && f[1] == 0x03) {
    Dev &d = dev(f[2]);
    int8_t v = f[3] & 0x01;
    if (d.relay != v) s_ver++;
    d.relay = v;
    d.ms = millis();
  }
  return false;
}

// Liest bis zu ms Millisekunden; mit seed: bricht ab, sobald der Seed da ist
bool pump(WiFiClient &c, Rx &rx, uint32_t ms, uint32_t *seed = nullptr) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms && !s_stop) {
    int a = c.available();
    if (a <= 0) {
      if (!c.connected()) return false;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    while (a-- > 0) {
      int b = c.read();
      if (b < 0) break;
      if (b != 0) {
        if (rx.n < sizeof(rx.buf)) rx.buf[rx.n++] = (uint8_t)b;
        else rx.over = true;
        continue;
      }
      if (rx.n && !rx.over) {   // Rahmenende: entpacken, CRC pruefen
        uint8_t out[96];
        size_t o = 0, i = 0;
        while (i < rx.n) {
          uint8_t code = rx.buf[i++];
          for (uint8_t k = 0; k < (code & 63) && i < rx.n && o < sizeof(out); k++) out[o++] = rx.buf[i++];
          for (uint8_t k = 0; k < (code >> 6) && o < sizeof(out); k++) out[o++] = 0;
        }
        if (o >= 2 && crc8(out, o - 1) == out[o - 1] && on_frame(out, o - 1, seed)) {
          rx.n = 0;
          return true;
        }
      }
      rx.n = 0;
      rx.over = false;
    }
  }
  return seed == nullptr;
}

uint32_t tea(uint32_t v0, uint32_t v1) {
  const uint32_t K1 = 0x436F7079, K2 = 0x72696768, K3 = 0x74204944, K4 = 0x53736E63, DELTA = 0x9E3779B9;
  uint32_t sum = DELTA;
  for (int i = 0; i < 32; i++) {
    v0 += ((v1 << 4) + K1) ^ (v1 + sum) ^ ((v1 >> 5) + K2);
    v1 += ((v0 << 4) + K3) ^ (v0 + sum) ^ ((v0 >> 5) + K4);
    sum += DELTA;
  }
  return v0;
}

bool open(WiFiClient &c) {
  std::string host;
  uint16_t port;
  {
    Lock l;
    host = s_host;
    port = s_port;
  }
  if (WiFi.status() != WL_CONNECTED) {
    set_status(tr("Kein WLAN – Panel mit dem WLAN des OneControl-Gateways verbinden"));
    return false;
  }
  if (!c.connect(host.c_str(), port, 5000)) {
    set_status(std::string(tr("Gateway nicht erreichbar:")) + " " + host + ":" + std::to_string(port));
    return false;
  }
  c.setNoDelay(true);
  return true;
}

// Ein Schaltbefehl: eigene Verbindung, anmelden, Seed/Schluessel, schalten, danach kurz mitlesen
bool control(uint8_t ctr, bool on) {
  WiFiClient c;
  if (!open(c)) return false;
  Rx rx;
  const uint8_t reg[] = {0x01, 0x06, 0x80, 0x00};
  const uint8_t ident[] = {0x08, 0x00, 0x80, 0x00, 0x1c, 0x88, 0x43, 0x4f, 0xaf, 0x67, 0x82};
  send(c, reg, sizeof(reg));
  pump(c, rx, 100);
  send(c, ident, sizeof(ident));
  pump(c, rx, 200);
  const uint8_t sreq[] = {0x02, 0x80, 0x40, ctr, 0x42, 0x00, 0x04};
  send(c, sreq, sizeof(sreq));
  uint32_t seed = 0;
  if (!pump(c, rx, 3000, &seed)) {
    c.stop();
    set_status(tr("Gateway hat die Anmeldung nicht beantwortet"));
    return false;
  }
  uint32_t k = tea(seed, 0xB16B00B5);
  const uint8_t key[] = {0x06, 0x80, 0x40, ctr, 0x43, 0x00, 0x04, (uint8_t)(k >> 24), (uint8_t)(k >> 16), (uint8_t)(k >> 8), (uint8_t)k};
  send(c, key, sizeof(key));
  pump(c, rx, 200);
  const uint8_t cmd[] = {0x00, 0x80, 0x42, ctr, (uint8_t)(on ? 1 : 0)};
  send(c, cmd, sizeof(cmd));
  pump(c, rx, 1500);
  c.stop();
  return true;
}

void task(void *) {
  uint32_t last = 0;
  bool first = true;
  while (!s_stop) {
    Cmd cmd = {0, false};
    bool have = false;
    {
      Lock l;
      if (!s_cmds.empty()) {
        cmd = s_cmds.front();
        s_cmds.erase(s_cmds.begin());
        have = true;
      }
    }
    if (have) {
      int ctr = -1;
      {
        Lock l;
        for (auto &d : s_dev)
          if (d.func == cmd.func) ctr = d.ctr;
      }
      if (ctr >= 0) control((uint8_t)ctr, cmd.on);
      continue;
    }
    if (first || millis() - last >= READ_EVERY_MS) {
      first = false;
      last = millis();
      WiFiClient c;
      if (open(c)) {
        Rx rx;
        const uint8_t reg[] = {0x01, 0x06, 0x80, 0x00};
        send(c, reg, sizeof(reg));
        pump(c, rx, READ_MS);
        c.stop();
        Lock l;
        bool any = false;
        for (auto &d : s_dev)
          if (d.func && millis() - d.ms < LOST_MS) any = true;
        set_status(any ? tr("Verbunden") : tr("Gateway erreichbar, aber noch keine Geräte gemeldet"));
      }
    }
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500));
  }
  Lock l;
  s_task = nullptr;
  s_ver++;
  vTaskDelete(nullptr);
}

void start() {
  Lock l;
  if (s_task || !s_on) return;
  s_stop = false;
  xTaskCreate(task, "lippert", 4096, nullptr, 1, &s_task);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
std::vector<SatPoint> lp_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_on) return r;
  for (auto &d : s_dev) {
    if (!d.func || (d.relay < 0 && d.tank < 0)) continue;
    const FName *fn = fname(d.func);
    bool ok = d.ms && millis() - d.ms < LOST_MS;
    SatPoint p;
    char n[40];
    if (d.tank >= 0) {
      p.kind = SP_TANK;
      p.cls = SC_LEVEL;
      p.unit = "%";
      p.value = d.tank;
      snprintf(n, sizeof(n), tr("Tank %u"), (unsigned)d.func);
    } else {
      bool sw = fn && fn->sw;
      p.kind = sw ? SP_SWITCH : SP_INPUT;
      p.cls = sw ? SC_BINARY : SC_ONOFF;
      p.on = d.relay == 1;
      p.value = p.on ? 1 : 0;
      snprintf(n, sizeof(n), tr("Relais %u"), (unsigned)d.func);
    }
    p.idx = d.func;
    p.id = sat_point_id(p.kind, p.idx);
    p.name = fn ? tr(fn->de) : n;
    p.ok = ok;
    p.age_s = d.ms ? (int32_t)((millis() - d.ms) / 1000) : -1;
    if (!ok) p.status = tr(TXT_SAT_OFFLINE);
    r.push_back(p);
  }
  return r;
}
uint32_t lp_version() { return s_ver; }
bool lp_switch(uint8_t idx, bool on, std::string *err) {
  Lock l;
  const FName *fn = fname(idx);
  bool found = false;
  for (auto &d : s_dev)
    if (d.func == idx && d.relay >= 0) found = true;
  if (!found || !fn || !fn->sw) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (!s_task) {
    if (err) *err = tr("OneControl ist gerade nicht verbunden.");
    return false;
  }
  if (s_cmds.size() < 8) s_cmds.push_back({idx, on});
  xTaskNotifyGive(s_task);
  return true;
}
const PtExt LP_EXT = {LIPPERT_SAT_ID, "OneControl (WLAN)", lp_points, lp_version, lp_switch};

void save() {
  Preferences p;
  if (!p.begin("lippert", false)) return;
  p.putBool("on", s_on);
  p.putString("host", s_host.c_str());
  p.putUShort("port", s_port);
  p.end();
}

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void lippert_begin() {
  Preferences p;
  if (p.begin("lippert", true)) {
    s_on = p.getBool("on", false);
    s_host = p.getString("host", "192.168.1.1").c_str();
    s_port = p.getUShort("port", 6969);
    p.end();
  }
  pt_ext_add(&LP_EXT);
  if (s_on) {
    log_i("OneControl: ein, %s:%u", s_host.c_str(), (unsigned)s_port);
    start();
  }
}
bool lippert_on() { Lock l; return s_on; }
std::string lippert_host() { Lock l; return s_host; }
uint16_t lippert_port() { Lock l; return s_port; }
std::string lippert_status() {
  Lock l;
  if (!s_on) return "";
  return s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
}
int lippert_count() {
  Lock l;
  int n = 0;
  for (auto &d : s_dev)
    if (d.func && (d.relay >= 0 || d.tank >= 0)) n++;
  return n;
}
void lippert_set(bool on, const std::string &host, uint16_t port) {
  {
    Lock l;
    bool changed = s_host != host || s_port != port;
    if (!host.empty() && host.size() < 64) s_host = host;
    if (port) s_port = port;
    if (changed) {
      s_dev.clear();
      s_status.clear();
    }
    s_on = on;
    s_ver++;
    if (!on) {
      s_stop = true;
      s_cmds.clear();
      if (s_task) xTaskNotifyGive(s_task);
    }
  }
  save();
  if (on) {
    // laeuft die alte Aufgabe noch aus, kurz warten
    for (int i = 0; i < 60; i++) {
      {
        Lock l;
        if (!s_task || !s_stop) break;
      }
      vTaskDelay(pdMS_TO_TICKS(50));
    }
    start();
  }
}

#endif
