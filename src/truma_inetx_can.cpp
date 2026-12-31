// Truma iNet X über CAN – CAN-Transport + Sitzung (siehe truma_inetx_can.h).
// Stufen: aus | an+Senden aus (nur passiv mithören, 0 Byte auf den Bus) | an+Senden erlaubt (anmelden, abonnieren,
// lesen, schreiben). Reines Lesen von Geräte-Werten geht nur als vollwertiger Client (anmelden+abonnieren = senden),
// deshalb kommt es mit "Senden erlaubt". Proto-Bausteine: truma_inetx_proto.h. Phase 2a: Sitzung + Diagnose-Tabelle
// der gefundenen Parameter + Test-Schreiben. RVcore/Heizung/Batterie als Verteiler-Punkte: Phase 2b.
#include "truma_inetx_can.h"

#if !WITH_TRUMA_INETX_CAN || !WITH_CAN

void inetx_can_begin() {}
InetxCanConfig inetx_can_config() { return {}; }
void inetx_can_set_config(const InetxCanConfig &) {}
InetxCanStatus inetx_can_status() { return {}; }
bool inetx_can_write(const std::string &, const std::string &, int32_t, bool, uint16_t, std::string *) { return false; }

#else

#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "can.h"
#include "truma_inetx_proto.h"

using namespace inetx_proto;

// ---- J1939 / iNet-X-Konstanten ----
static const uint32_t PGN_PROPA1 = 0x00EF00;   // Träger aller IPC-Telegramme
static const uint32_t PGN_TPCM   = 0x00EC00;   // Transport: Verbindungsverwaltung (RTS/CTS/BAM)
static const uint32_t PGN_TPDT   = 0x00EB00;   // Transport: Datenpakete
static const uint32_t PGN_DM1    = 0x00FECA;   // Diagnose (Broker-Lebenszeichen, SA 68)
static const uint8_t  BROKER_SA  = 68;         // J1939-Adresse des Message-Brokers
static const uint8_t  OUR_SA     = 0x90;       // unsere J1939-Adresse (ohne Address-Claim; Beta)
static const size_t   IPC_MAX    = 1800;       // J1939-Transport bis 1785 Byte

// Themen, die wir abonnieren (Heizung/Klima/Batterie + RVcore-Schalter)
static const char *SUB_TOPICS[] = {
    "AirHeating", "WaterHeating", "EnergySrc", "RoomClimate", "AirCooling", "AirDehumid", "AirCirculation",
    "VBat", "L1Bat", "L2Bat", "BatteryMngmt", "Temperature", "System", "ErrorReset",
    "Lighting", "Switches", "AmbientLight",
};

// Autoerkennung: diese Bitraten der Reihe nach probieren
static const uint32_t TRY_BR[] = {250000, 500000, 125000};

// ---- Zustand ----
static SemaphoreHandle_t s_mtx = nullptr;
struct Lk {
  Lk() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lk() { xSemaphoreGiveRecursive(s_mtx); }
};

static InetxCanConfig s_cfg;
static int s_sub = 0;                 // Abo-Handle beim CAN-Treiber (0 = nicht abonniert)
static TaskHandle_t s_task = nullptr;
static volatile bool s_run = false;

static volatile uint32_t s_bitrate = 0;        // erkannte/aktive Bitrate (0 = noch keine Rahmen)
static volatile bool s_broker_seen = false;
static uint32_t s_last_rx_ms = 0;              // nur unter s_mtx
static uint32_t s_ipc_frames = 0;              // nur unter s_mtx

static uint16_t s_my_addr = 0;                 // vom Broker zugewiesen (unter s_mtx)
static bool s_registered = false;
static std::vector<uint16_t> s_devlist;        // Geräteliste vom Broker (unter s_mtx)
static bool s_devlist_ok = false;
static std::vector<uint16_t> s_devices;        // alle gesehenen Quelladressen
static std::vector<InetxCanParam> s_params;    // gefundene Parameter (gekappt)

// ---- Transport-Zusammenbau Empfang (nur PROPA1) ----
struct TpSlot {
  bool active = false;
  uint8_t sa = 0;
  uint16_t size = 0;
  uint16_t got = 0;
  uint8_t *buf = nullptr;   // PSRAM, IPC_MAX
};
static const int TP_SLOTS = 4;
static TpSlot s_tp[TP_SLOTS];

static void tp_free_all() {
  for (int i = 0; i < TP_SLOTS; i++) {
    if (s_tp[i].buf) { heap_caps_free(s_tp[i].buf); s_tp[i].buf = nullptr; }
    s_tp[i].active = false;
  }
}
static TpSlot *tp_slot(uint8_t sa, bool open) {
  for (int i = 0; i < TP_SLOTS; i++)
    if (s_tp[i].active && s_tp[i].sa == sa) return &s_tp[i];
  if (!open) return nullptr;
  for (int i = 0; i < TP_SLOTS; i++)
    if (!s_tp[i].active) { s_tp[i].sa = sa; return &s_tp[i]; }
  return &s_tp[0];
}

// ---- Parameter-Tabelle (Diagnose) ----
static void note_param(uint16_t src, const std::string &tn, const std::string &pn, double v, bool is_switch) {
  Lk l;
  for (auto &p : s_params)
    if (p.src == src && p.tn == tn && p.pn == pn) { p.value = v; p.is_switch = is_switch; return; }
  if (s_params.size() < 64) s_params.push_back({src, tn, pn, v, is_switch});
}

// Ein Wert {tn,pn,v,...}; v als Zahl, Bool oder Schalter-Objekt {v:bool,c:bool}
static void parse_value_map_g(CR &r, uint16_t src, const std::string &tn_outer) {
  int64_t n;
  if (!cr_open(r, 5, n)) return;
  std::string tn = tn_outer, pn;
  const uint8_t *vpos = nullptr;
  for (int64_t i = 0; cr_more(r, n, i); i++) {
    std::string k;
    cr_str(r, k);
    if (k == "tn") cr_str(r, tn);
    else if (k == "pn") cr_str(r, pn);
    else if (k == "v") { vpos = r.p; cr_skip(r); }
    else cr_skip(r);
  }
  if (!vpos || tn.empty() || pn.empty()) return;
  CR v{vpos, r.e};
  double d;
  if (cr_num(v, d)) { note_param(src, tn, pn, d, false); return; }
  // kein Zahlenwert: Schalter-Objekt {v:bool,c:bool}? inneren "v" suchen
  CR v2{vpos, r.e};
  int64_t m;
  if (cr_open(v2, 5, m)) {
    for (int64_t i = 0; cr_more(v2, m, i); i++) {
      std::string k;
      cr_str(v2, k);
      double dd;
      if (k == "v" && cr_num(v2, dd)) { note_param(src, tn, pn, dd, true); return; }
      cr_skip(v2);
    }
  }
}

// Discovery-Antwort: {"topics":[{"tn":..,"parameters":[{pn,v,..},..]},..]}
static void parse_discovery_g(CR &r, uint16_t src) {
  int64_t n;
  if (!cr_open(r, 5, n)) return;
  for (int64_t i = 0; cr_more(r, n, i); i++) {
    std::string k;
    cr_str(r, k);
    if (k != "topics") { cr_skip(r); continue; }
    int64_t nt;
    if (!cr_open(r, 4, nt)) continue;
    for (int64_t t = 0; cr_more(r, nt, t); t++) {
      int64_t m;
      if (!cr_open(r, 5, m)) continue;
      std::string tn;
      const uint8_t *ppos = nullptr;
      for (int64_t j = 0; cr_more(r, m, j); j++) {
        std::string k2;
        cr_str(r, k2);
        if (k2 == "tn") cr_str(r, tn);
        else if (k2 == "parameters") { ppos = r.p; cr_skip(r); }
        else cr_skip(r);
      }
      if (!ppos || tn.empty()) continue;
      CR pr{ppos, r.e};
      int64_t np;
      if (!cr_open(pr, 4, np)) continue;
      for (int64_t p = 0; cr_more(pr, np, p); p++) parse_value_map_g(pr, src, tn);
    }
  }
}

// Ein fertiges IPC-Telegramm auswerten (Layout wie truma_inetx.cpp handle_frame).
static void handle_ipc(const uint8_t *f, size_t n) {
  if (n < 18) return;
  uint16_t src = f[2] | (f[3] << 8);
  uint8_t ctrl = f[6], sub = f[16];
  {
    Lk l;
    s_ipc_frames++;
    s_last_rx_ms = millis();
    if (src && src != 0xFFFF) {
      bool known = false;
      for (uint16_t d : s_devices) if (d == src) { known = true; break; }
      if (!known && s_devices.size() < 32) s_devices.push_back(src);
    }
  }
  CR r{f + 18, f + n};
  if (ctrl == C_REG && sub == S_REG_RESP) {
    int64_t m;
    if (!cr_open(r, 5, m)) return;
    for (int64_t i = 0; cr_more(r, m, i); i++) {
      std::string k;
      cr_str(r, k);
      double d;
      if (k == "addr" && cr_num(r, d)) { Lk l; s_my_addr = (uint16_t)d; s_registered = true; }
      else if (k != "addr") cr_skip(r);
    }
  } else if (ctrl == C_DISC && sub != 0x01) {
    int64_t m;
    if (!cr_open(r, 5, m)) return;
    for (int64_t i = 0; cr_more(r, m, i); i++) {
      std::string k;
      cr_str(r, k);
      int64_t na;
      if (k != "Devices" || !cr_open(r, 4, na)) { if (k != "Devices") cr_skip(r); continue; }
      for (int64_t j = 0; cr_more(r, na, j); j++) {
        double d;
        if (cr_num(r, d) && d > 0 && d < 0x1000) { Lk l; if (s_devlist.size() < 32) s_devlist.push_back((uint16_t)d); }
      }
    }
    Lk l; s_devlist_ok = true;
  } else if (ctrl == C_MBP && sub == S_INFO) {
    parse_value_map_g(r, src, "");
  } else if (ctrl == C_MBP && sub == S_PDISC_RESP) {
    parse_discovery_g(r, src);
  }
}

// ---- J1939 ----
static uint32_t j1939_build(uint32_t pgn, uint8_t prio, uint8_t sa, uint8_t da) {
  uint8_t pf = (pgn >> 8) & 0xFF, dp = (pgn >> 16) & 1;
  if (pf < 240) return ((uint32_t)prio << 26) | ((uint32_t)dp << 24) | ((uint32_t)pf << 16) | ((uint32_t)da << 8) | sa;
  return ((uint32_t)prio << 26) | ((uint32_t)dp << 24) | ((uint32_t)pf << 16) | (((uint32_t)pgn & 0xFF) << 8) | sa;
}
static void j1939_parse(uint32_t id, uint8_t &prio, uint32_t &pgn, uint8_t &sa, uint8_t &da) {
  prio = (id >> 26) & 7;
  sa = id & 0xFF;
  uint8_t ps = (id >> 8) & 0xFF;
  uint8_t pf = (id >> 16) & 0xFF;
  uint8_t dp = (id >> 24) & 1;
  if (pf < 240) { pgn = ((uint32_t)dp << 16) | ((uint32_t)pf << 8); da = ps; }
  else { pgn = ((uint32_t)dp << 16) | ((uint32_t)pf << 8) | ps; da = 0xFF; }
}

// Ein IPC-Telegramm als J1939-BAM (Rundruf) senden. Läuft im Sitzungs-Task (vTaskDelay erlaubt).
// Einfachster, verbindungsloser Weg; wenn der echte Broker RTS/CTS verlangt, kommt das später dazu.
static bool tp_send_bam(const std::vector<uint8_t> &ipc) {
  if (ipc.empty() || ipc.size() > IPC_MAX) return false;
  uint16_t size = (uint16_t)ipc.size();
  uint8_t npkt = (uint8_t)((size + 6) / 7);
  CanFrame cm;
  cm.ext = true; cm.len = 8; cm.id = j1939_build(PGN_TPCM, 7, OUR_SA, 0xFF);
  uint8_t cmd[8] = {32, (uint8_t)(size & 0xFF), (uint8_t)(size >> 8), npkt, 0xFF,
                    (uint8_t)(PGN_PROPA1 & 0xFF), (uint8_t)((PGN_PROPA1 >> 8) & 0xFF), (uint8_t)((PGN_PROPA1 >> 16) & 0xFF)};
  memcpy(cm.data, cmd, 8);
  if (!can_send(cm)) return false;
  for (uint8_t seq = 1; seq <= npkt; seq++) {
    vTaskDelay(pdMS_TO_TICKS(55));   // BAM: >= 50 ms Abstand (Norm)
    CanFrame dt;
    dt.ext = true; dt.len = 8; dt.id = j1939_build(PGN_TPDT, 7, OUR_SA, 0xFF);
    dt.data[0] = seq;
    for (int i = 0; i < 7; i++) {
      size_t off = (size_t)(seq - 1) * 7 + i;
      dt.data[1 + i] = off < size ? ipc[off] : 0xFF;
    }
    if (!can_send(dt)) return false;
  }
  return true;
}

// ---- Empfang (im CAN-Task; kurz halten) ----
static void on_frame(const CanFrame &f) {
  if (!f.ext || f.rtr) return;
  uint8_t prio, sa, da;
  uint32_t pgn;
  j1939_parse(f.id, prio, pgn, sa, da);
  if (pgn == PGN_DM1 && sa == BROKER_SA) { s_broker_seen = true; return; }

  if (pgn == PGN_TPCM && f.len >= 8) {
    uint8_t ctrl = f.data[0];
    uint32_t tpgn = f.data[5] | (f.data[6] << 8) | (f.data[7] << 16);
    if ((ctrl == 16 || ctrl == 32) && tpgn == PGN_PROPA1) {
      uint16_t size = f.data[1] | (f.data[2] << 8);
      if (size == 0 || size > IPC_MAX) return;
      TpSlot *s = tp_slot(sa, true);
      if (!s->buf) { s->buf = (uint8_t *)heap_caps_malloc(IPC_MAX, MALLOC_CAP_SPIRAM); if (!s->buf) s->buf = (uint8_t *)heap_caps_malloc(IPC_MAX, MALLOC_CAP_8BIT); }
      if (!s->buf) return;
      s->active = true; s->sa = sa; s->size = size; s->got = 0;
    } else if (ctrl == 255) {
      TpSlot *s = tp_slot(sa, false);
      if (s) s->active = false;
    }
    return;
  }
  if (pgn == PGN_TPDT && f.len >= 1) {
    TpSlot *s = tp_slot(sa, false);
    if (!s || !s->active || !s->buf) return;
    uint8_t seq = f.data[0];
    if (seq == 0) return;
    size_t off = (size_t)(seq - 1) * 7;
    for (int i = 1; i < f.len && off < s->size && off < IPC_MAX; i++, off++) s->buf[off] = f.data[i];
    uint16_t end = (uint16_t)(seq * 7);
    if (end > s->size) end = s->size;
    if (end > s->got) s->got = end;
    if (s->got >= s->size) { s->active = false; handle_ipc(s->buf, s->size); }
    return;
  }
}

// ---- CAN-Bus anwerfen; listen_only abhängig von "Senden erlaubt" ----
static bool ensure_can(bool want_tx) {
  CanStatus st = can_status();
  if (!st.available) return false;
  CanConfig cc = can_config();
  int8_t tx = cc.tx >= 0 ? cc.tx : st.def_tx;
  int8_t rx = cc.rx >= 0 ? cc.rx : st.def_rx;
  if (tx < 0 || rx < 0) return false;
  bool want_listen = !want_tx;
  if (!st.running || cc.listen_only != want_listen) {
    cc.on = true;
    cc.listen_only = want_listen;
    if (cc.tx < 0) cc.tx = tx;
    if (cc.rx < 0) cc.rx = rx;
    can_set_config(cc);
  }
  return true;
}

// ---- Sitzungs-Schritte (nur mit "Senden erlaubt") ----
static bool sess_register() {
  std::vector<uint8_t> c;
  cw_head(c, 5, 1);
  cw_str(c, "pv");
  cw_head(c, 4, 2); cw_int(c, 5); cw_int(c, 1);
  { Lk l; s_my_addr = 0; s_registered = false; }
  if (!tp_send_bam(frame(ADDR_BROADCAST, C_REG, S_WRITE, 0x42, c, ADDR_APP))) return false;
  uint32_t until = millis() + 8000;
  while ((int32_t)(until - millis()) > 0) {
    { Lk l; if (s_registered) return true; }
    vTaskDelay(pdMS_TO_TICKS(100));
    if (!s_run) return false;
  }
  Lk l;
  return s_registered;
}

static void sess_subscribe(uint16_t myaddr) {
  const size_t NT = sizeof(SUB_TOPICS) / sizeof(SUB_TOPICS[0]);
  for (size_t i0 = 0; i0 < NT; i0 += 10) {
    size_t k = NT - i0 < 10 ? NT - i0 : 10;
    std::vector<uint8_t> c;
    cw_head(c, 5, 1);
    cw_str(c, "tn");
    cw_head(c, 4, k);
    for (size_t j = 0; j < k; j++) cw_str(c, SUB_TOPICS[i0 + j]);
    tp_send_bam(frame(ADDR_BROKER, C_MBP, S_SUBSCRIBE, 0, c, myaddr));
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

static void sess_discover(uint16_t myaddr) {
  { Lk l; s_devlist.clear(); s_devlist_ok = false; }
  tp_send_bam(frame(ADDR_BROKER, C_DISC, 0x01, 0x00, {}, myaddr));
  uint32_t until = millis() + 6000;
  while ((int32_t)(until - millis()) > 0) {
    { Lk l; if (s_devlist_ok) break; }
    vTaskDelay(pdMS_TO_TICKS(100));
    if (!s_run) return;
  }
  std::vector<uint16_t> list;
  { Lk l; for (uint16_t a : s_devlist) if (a != myaddr && a != ADDR_BROKER && (a >> 8) != 0x05) list.push_back(a); }
  for (uint16_t a : list) {
    if (!s_run) return;
    tp_send_bam(frame(a, C_MBP, S_PDISC, 0, {}, myaddr));
    vTaskDelay(pdMS_TO_TICKS(1300));
  }
}

// ---- Task ----
static void task(void *) {
  int try_i = 0;
  uint32_t try_since = 0;
  bool locked = false;
  bool session_done = false;
  while (s_run) {
    bool want_tx = s_cfg.tx_allowed;
    if (!ensure_can(want_tx)) {
      { Lk l; s_bitrate = 0; }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    bool frames = can_last_rx_ms() != 0;

    if (s_cfg.auto_bitrate && !locked && !frames) {
      uint32_t now = millis();
      if (try_since == 0 || now - try_since > 1600) {
        uint32_t br = TRY_BR[try_i % (sizeof(TRY_BR) / sizeof(TRY_BR[0]))];
        can_force_listen(br);
        try_i++;
        try_since = now;
        Lk l; s_bitrate = br;
      }
      vTaskDelay(pdMS_TO_TICKS(300));
      continue;
    }
    if (!locked && frames) {
      uint32_t fb = can_forced();
      if (fb) {
        CanConfig cc = can_config();
        if (cc.bitrate != fb) { cc.bitrate = fb; can_set_config(cc); }
        can_force_listen(0);   // zurück zur Einstellung (listen_only richtet ensure_can ein)
      }
      locked = true;
      { Lk l; s_bitrate = can_config().bitrate; }
      continue;
    }

    if (!want_tx) {           // nur passiv mithören
      session_done = false;
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }

    if (!session_done) {      // einmal anmelden → abonnieren → Geräteliste → discover
      if (sess_register()) {
        uint16_t my;
        { Lk l; my = s_my_addr; }
        sess_subscribe(my);
        vTaskDelay(pdMS_TO_TICKS(2500));
        sess_discover(my);
        session_done = true;
      } else {
        vTaskDelay(pdMS_TO_TICKS(3000));   // nicht angemeldet: später erneut
        continue;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

static void apply() {
  if (s_cfg.on) {
    if (!s_sub) s_sub = can_subscribe(0, 0, on_frame, "Truma iNet X (CAN)");
    if (!s_run) {
      s_run = true;
      xTaskCreatePinnedToCore(task, "inetxcan", 5120, nullptr, 1, &s_task, 0);
    }
  } else {
    s_run = false;
    if (s_sub) { can_unsubscribe(s_sub); s_sub = 0; }
    if (can_forced()) can_force_listen(0);
    Lk l;
    tp_free_all();
    s_devices.clear(); s_devices.shrink_to_fit();
    s_params.clear(); s_params.shrink_to_fit();
    s_devlist.clear(); s_devlist.shrink_to_fit();
    s_bitrate = 0; s_broker_seen = false; s_registered = false; s_my_addr = 0;
  }
}

void inetx_can_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  Preferences p;
  if (p.begin(INETX_CAN_NVS, true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.tx_allowed = p.getBool("tx", false);
    s_cfg.auto_bitrate = p.getBool("auto", true);
    p.end();
  }
  apply();
}

InetxCanConfig inetx_can_config() {
  Lk l;
  return s_cfg;
}

void inetx_can_set_config(const InetxCanConfig &c) {
  { Lk l; s_cfg = c; }
  Preferences p;
  if (p.begin(INETX_CAN_NVS, false)) {
    p.putBool("on", c.on);
    p.putBool("tx", c.tx_allowed);
    p.putBool("auto", c.auto_bitrate);
    p.end();
  }
  apply();
}

InetxCanStatus inetx_can_status() {
  InetxCanStatus s;
  s.available = true;
  CanStatus cs = can_status();
  s.can_running = cs.running;
  {
    Lk l;
    s.on = s_cfg.on;
    s.tx_allowed = s_cfg.tx_allowed;
    s.registered = s_registered;
    s.my_addr = s_my_addr;
    s.bitrate = s_bitrate;
    s.broker_seen = s_broker_seen;
    s.last_rx_ms = s_last_rx_ms;
    s.ipc_frames = s_ipc_frames;
    s.devices = s_devices;
    s.params = s_params;
  }
  char buf[48];
  if (!s_cfg.on) s.state = "aus";
  else if (!s.can_running) s.state = "CAN-Bus aus – Pins unter Einstellungen > CAN-Bus setzen";
  else if (!s.ipc_frames && s_cfg.auto_bitrate) s.state = "Bitrate suchen – mithören";
  else if (!s_cfg.tx_allowed) s.state = "mithören (passiv)";
  else if (s.registered) { snprintf(buf, sizeof(buf), "angemeldet 0x%04X", s.my_addr); s.state = buf; }
  else s.state = "melde an …";
  return s;
}

bool inetx_can_write(const std::string &tn, const std::string &pn, int32_t val, bool val_is_bool,
                     uint16_t dest, std::string *err) {
  bool on, tx, reg;
  uint16_t my;
  { Lk l; on = s_cfg.on; tx = s_cfg.tx_allowed; reg = s_registered; my = s_my_addr; }
  if (!on) { if (err) *err = "iNet X (CAN) ist aus"; return false; }
  if (!tx) { if (err) *err = "Senden nicht erlaubt (Einstellungen)"; return false; }
  if (!reg) { if (err) *err = "noch nicht am Broker angemeldet"; return false; }
  std::vector<uint8_t> c = cbor_write(tn.c_str(), pn.c_str(), val_is_bool ? WV_BOOL : WV_INT, val, nullptr, val != 0);
  if (!tp_send_bam(frame(dest ? dest : ADDR_BROKER, C_MBP, S_WRITE, 0, c, my))) {
    if (err) *err = "CAN sendet nicht (aus oder nur mithören)";
    return false;
  }
  return true;
}

#endif
