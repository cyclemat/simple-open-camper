// Truma iNet X über CAN – CAN-Transport + Sitzung (siehe truma_inetx_can.h).
// Betriebsart (mode) + Senden-erlaubt (tx_allowed) ergeben, was auf den Bus geht:
//   LISTEN           -> immer nur passiv mithören (0 Byte auf den Bus), egal ob Senden erlaubt ist.
//   CLIENT + Senden  -> vollwertiger Teilnehmer neben der echten iNet-Box: anmelden, vorstellen, Geräte/Parameter
//                       suchen, abonnieren, lesen, schreiben. CLIENT ohne Senden = wie LISTEN.
//   MASTER + Senden  -> das Panel ist selbst Broker + Bedienteil (Gerüst, siehe sess_master_tick). MASTER ohne
//                       Senden = wie LISTEN.
//
// Der CLIENT-Ablauf folgt Schritt für Schritt dem, was das Original-Diagnosewerkzeug am Bus tut (nur Protokollwissen
// aus eigener Auswertung, eigene Umsetzung):
//   * J1939-Adressanspruch (PGN EE00) mit eigener NAME-Kennung, Antwort auf Anfragen (PGN EA00), Verteidigung/Ausweichen.
//   * eigenes Lebenszeichen DM1 (PGN FECA, 8 × 00) jede Sekunde.
//   * IPC-Rahmen immer über J1939-TP **RTS/CTS** an den Broker (CAN-Adresse 68) – nie BAM. Empfang an uns ebenfalls
//     RTS/CTS: wir antworten mit CTS und Ende-Quittung (sonst schickt der Sender seine Daten gar nicht erst).
//   * Anmeldung bei jedem Broker-Lebenszeichen, solange nicht angemeldet: Quelle 0xFFFF, Ziel 0x0000, Kopf 01 00,
//     {"pv":[65535,65535]} -> Broker lehnt ab und nennt seine Version -> übernehmen (Hauptversion ≤ 5) -> erneut.
//     Antwort binnen 500 ms, sonst beim nächsten Lebenszeichen wieder. Broker 3 s stumm -> Anmeldung verloren.
//   * Der Broker fragt uns ab (PARAM_DISC, Quelle 0xFFFF) -> wir stellen uns vor (Thema Identify) + LastMessage.
//     Danach Geräte-Suche, dann Parameter-Suche je Gerät (immer nur eine offen, 4 s), die gefundenen Themen abonnieren.
//   * Schreiben: MSG_BROKER Typ 1 {tn, pn, v} direkt an das Gerät, dem der Parameter gehört.
// Was nur ein echter Mitschnitt klären kann (Bitrate, ob der Broker eine fremde NAME/Adresse annimmt, ob Geräte
// Schreibbefehle annehmen), ist per Einstellung änderbar (Adresse, NAME) oder wird in den Ereignissen angezeigt.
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
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "can.h"
#include "truma_inetx_proto.h"

using namespace inetx_proto;

namespace {

// ---- J1939 / iNet-X-Konstanten ----
const uint32_t PGN_PROPA1 = 0x00EF00;   // Träger aller IPC-Telegramme
const uint32_t PGN_TPCM   = 0x00EC00;   // Transport: Verbindungsverwaltung (RTS/CTS/BAM)
const uint32_t PGN_TPDT   = 0x00EB00;   // Transport: Datenpakete
const uint32_t PGN_DM1    = 0x00FECA;   // Lebenszeichen (DM1, 8 × 00)
const uint32_t PGN_CLAIM  = 0x00EE00;   // Adressanspruch
const uint32_t PGN_REQ    = 0x00EA00;   // Anfrage (z. B. nach Adressanspruch)
const uint8_t  BROKER_SA  = 68;         // J1939-Adresse des Message-Brokers (iNet-X-Panel)
const size_t   IPC_MAX    = 1800;       // J1939-Transport bis 1785 Byte
const uint8_t  TP_RTS = 0x10, TP_CTS = 0x11, TP_EOMA = 0x13, TP_BAM = 0x20, TP_ABORT = 0xFF;
const uint8_t  PRIO_IPC = 7, PRIO_TP = 7, PRIO_DM1 = 6, PRIO_CLAIM = 6;
const uint16_t PV_MAX = 0xFFFF;          // erste Anmeldung mit Maximalversion (Broker nennt dann seine)
const uint32_t HB_MS = 1000, BROKER_LOST_MS = 3000, REG_WAIT_MS = 500, PDISC_WAIT_MS = 4000;
const uint32_t T_CTS_MS = 1250, T_HOLD_MS = 1050;   // J1939-21 T3 / T4

// Autoerkennung: diese Bitraten der Reihe nach probieren (Original-Tool kennt nur 500/1000 -> 500 zuerst)
const uint32_t TRY_BR[] = {500000, 250000, 1000000, 125000};

// ---- Zustand ----
SemaphoreHandle_t s_mtx = nullptr;
struct Lk {
  Lk() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lk() { xSemaphoreGiveRecursive(s_mtx); }
};

InetxCanConfig s_cfg;
int s_sub = 0;                 // Abo-Handle beim CAN-Treiber (0 = nicht abonniert)
TaskHandle_t s_task = nullptr;
volatile bool s_run = false;

volatile uint32_t s_bitrate = 0;        // erkannte/aktive Bitrate (0 = noch keine Rahmen)
volatile bool s_broker_seen = false;
volatile uint32_t s_broker_last = 0;    // millis des letzten Broker-Lebenszeichens
volatile uint32_t s_broker_hb_seq = 0;  // zählt Broker-Lebenszeichen (Auslöser der Anmeldung)
uint32_t s_last_rx_ms = 0;              // nur unter s_mtx
uint32_t s_ipc_frames = 0;              // nur unter s_mtx

// J1939-Adresse
volatile uint8_t s_sa = 234;
uint64_t s_name = 0;
volatile bool s_sa_ok = false;          // Anspruch ohne Einspruch
volatile bool s_reclaim = false;        // Anspruch neu senden (Aufgabe des Tasks)
std::vector<uint8_t> s_claimed;         // fremde beanspruchte Adressen (unter s_mtx)

// Lebenszeichen anderer Teilnehmer (für "Broker fehlt")
struct Peer { uint8_t sa; uint32_t last; uint16_t run; };
std::vector<Peer> s_peers;              // unter s_mtx

// Anmeldung / Sitzung (unter s_mtx)
uint16_t s_my_addr = 0xFFFF;            // IPC-UniqueId, 0xFFFF = nicht angemeldet
bool s_registered = false;
uint16_t s_pv_maj = PV_MAX, s_pv_min = PV_MAX;
bool s_incompatible = false;
int s_reg_evt = 0;                      // 0 nichts, 1 Erfolg, 2 Ablehnung mit Version
uint16_t s_reg_pv_maj = 0, s_reg_pv_min = 0, s_reg_addr = 0;
bool s_pdisc_req = false;               // Broker will, dass wir uns vorstellen
uint8_t s_pdisc_cc = 0;
std::vector<uint16_t> s_devlist;        // Geräteliste vom Broker
bool s_devlist_new = false;
uint16_t s_pdisc_target = 0;            // Gerät, dessen Parameter-Suche läuft
bool s_pdisc_last = false;              // LastMessage vom Ziel gekommen
std::vector<std::string> s_topics_seen; // schon abonnierte/angefragte Themen
std::vector<std::string> s_topics_new;  // noch zu abonnieren
std::vector<uint16_t> s_devices;        // alle gesehenen Quell-UniqueIds
std::vector<InetxCanParam> s_params;    // gefundene Parameter (gekappt)
std::vector<std::string> s_events;      // letzte Ereignisse (gekappt)

void ev(const char *fmt, ...) {
  char b[120];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  Lk l;
  if (s_events.size() >= 12) s_events.erase(s_events.begin());
  s_events.push_back(b);
}

// ---- J1939 ----
uint32_t j1939_build(uint32_t pgn, uint8_t prio, uint8_t sa, uint8_t da) {
  uint8_t pf = (pgn >> 8) & 0xFF, dp = (pgn >> 16) & 1;
  if (pf < 240) return ((uint32_t)prio << 26) | ((uint32_t)dp << 24) | ((uint32_t)pf << 16) | ((uint32_t)da << 8) | sa;
  return ((uint32_t)prio << 26) | ((uint32_t)dp << 24) | ((uint32_t)pf << 16) | (((uint32_t)pgn & 0xFF) << 8) | sa;
}
void j1939_parse(uint32_t id, uint8_t &prio, uint32_t &pgn, uint8_t &sa, uint8_t &da) {
  prio = (id >> 26) & 7;
  sa = id & 0xFF;
  uint8_t ps = (id >> 8) & 0xFF;
  uint8_t pf = (id >> 16) & 0xFF;
  uint8_t dp = (id >> 24) & 1;
  if (pf < 240) { pgn = ((uint32_t)dp << 16) | ((uint32_t)pf << 8); da = ps; }
  else { pgn = ((uint32_t)dp << 16) | ((uint32_t)pf << 8) | ps; da = 0xFF; }
}

// Einen Einzelrahmen senden (kurz wiederholen, wenn die Sende-Warteschlange voll ist).
bool send8(uint32_t pgn, uint8_t prio, uint8_t da, const uint8_t *d, uint8_t len = 8) {
  CanFrame f;
  f.ext = true;
  f.len = len;
  f.id = j1939_build(pgn, prio, s_sa, da);
  memcpy(f.data, d, len);
  for (int i = 0; i < 3; i++) {
    if (can_send(f)) return true;
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  return false;
}
void tpcm(uint8_t da, uint8_t ctrl, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4) {
  uint8_t d[8] = {ctrl, b1, b2, b3, b4,
                  (uint8_t)(PGN_PROPA1 & 0xFF), (uint8_t)((PGN_PROPA1 >> 8) & 0xFF), (uint8_t)((PGN_PROPA1 >> 16) & 0xFF)};
  send8(PGN_TPCM, PRIO_TP, da, d);
}

// ---- Adressanspruch ----
uint64_t default_name() {
  // frei adressierbar (Bit 63), Industriegruppe 0, Funktion/Hersteller 0, Kennung = untere 21 Bit der MAC
  uint64_t mac = ESP.getEfuseMac();
  return (1ULL << 63) | (mac & 0x1FFFFFULL);
}
void send_claim() {
  uint8_t d[8];
  for (int i = 0; i < 8; i++) d[i] = (uint8_t)(s_name >> (8 * i));   // NAME niederwertig zuerst
  send8(PGN_CLAIM, PRIO_CLAIM, 0xFF, d);
}
bool sa_taken(uint8_t a) {
  if (a == BROKER_SA) return true;
  for (uint8_t c : s_claimed) if (c == a) return true;
  return false;
}
// Wir haben den Anspruch verloren: nächste freie Adresse aus dem frei belegbaren Bereich 128..247 nehmen.
void pick_next_sa() {
  Lk l;
  uint8_t a = s_sa;
  for (int i = 0; i < 120; i++) {
    a = (a >= 247 || a < 128) ? 128 : a + 1;
    if (!sa_taken(a)) { s_sa = a; s_reclaim = true; return; }
  }
  s_sa = 254;   // "kann keine Adresse beanspruchen"
  s_sa_ok = false;
}

// ---- Parameter-Tabelle (Diagnose) ----
void note_param(uint16_t src, const std::string &tn, const std::string &pn, double v, bool is_switch) {
  Lk l;
  for (auto &p : s_params)
    if (p.src == src && p.tn == tn && p.pn == pn) { p.value = v; p.is_switch = is_switch; return; }
  if (s_params.size() < 64) s_params.push_back({src, tn, pn, v, is_switch});
}
void note_topic(const std::string &tn) {
  Lk l;
  for (auto &t : s_topics_seen) if (t == tn) return;
  for (auto &t : s_topics_new) if (t == tn) return;
  if (s_topics_seen.size() + s_topics_new.size() < 48) s_topics_new.push_back(tn);
}

// Ein Wert {tn,pn,v,...}; v als Zahl, Bool oder Schalter-Objekt {v:bool,c:bool}
void parse_value_map_g(CR &r, uint16_t src, const std::string &tn_outer) {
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

// Such-Antwort: {"avail":..,"topics":[{"tn":..,"parameters":[{pn,v,..},..]},..]} oder {"LastMessage":1}
// Liefert true, wenn LastMessage gesetzt war.
bool parse_discovery_g(CR &r, uint16_t src) {
  int64_t n;
  bool last = false;
  if (!cr_open(r, 5, n)) return false;
  for (int64_t i = 0; cr_more(r, n, i); i++) {
    std::string k;
    cr_str(r, k);
    if (k == "LastMessage") { double d; if (cr_num(r, d) && d != 0) last = true; continue; }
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
      if (tn.empty()) continue;
      note_topic(tn);
      if (!ppos) continue;
      CR pr{ppos, r.e};
      int64_t np;
      if (!cr_open(pr, 4, np)) continue;
      for (int64_t p = 0; cr_more(pr, np, p); p++) parse_value_map_g(pr, src, tn);
    }
  }
  return last;
}

// Anmelde-Antwort: {"pv":[maj,min], "addr":id, "sim":0/1} bzw. {"pv":[..], "err":"…"}
void parse_reg_resp(CR &r) {
  int64_t m;
  if (!cr_open(r, 5, m)) return;
  double addr = -1;
  uint16_t maj = 0, mn = 0;
  bool have_pv = false, err = false;
  std::string errtxt;
  for (int64_t i = 0; cr_more(r, m, i); i++) {
    std::string k;
    cr_str(r, k);
    double d;
    if (k == "addr" && cr_num(r, d)) addr = d;
    else if (k == "pv") {
      int64_t na;
      if (!cr_open(r, 4, na)) continue;
      double a = 0, b = 0;
      for (int64_t j = 0; cr_more(r, na, j); j++) {
        double x;
        if (!cr_num(r, x)) { cr_skip(r); continue; }
        if (j == 0) a = x; else if (j == 1) b = x;
      }
      maj = (uint16_t)a; mn = (uint16_t)b; have_pv = true;
    } else if (k == "err") { err = true; if (!cr_str(r, errtxt)) cr_skip(r); }
    else cr_skip(r);
  }
  Lk l;
  if (addr >= 0 && !err) { s_reg_evt = 1; s_reg_addr = (uint16_t)addr; s_reg_pv_maj = maj; s_reg_pv_min = mn; }
  else if (have_pv) { s_reg_evt = 2; s_reg_pv_maj = maj; s_reg_pv_min = mn; }
  if (err) ev("Anmeldung abgelehnt: %s (Broker-Version %u.%u)", errtxt.c_str(), maj, mn);
}

// Ein fertiges IPC-Telegramm auswerten. Läuft im CAN-Task: nur auswerten und Merker setzen, NICHT senden
// (Senden mit RTS/CTS wartet auf Antworten, die genau dieser Task zustellt).
// can_da = CAN-Zieladresse der Übertragung (unsere Adresse, 255 = Rundruf, sonst an jemand anderen, nur mitgehört).
void handle_ipc(const uint8_t *f, size_t n, uint8_t can_sa, uint8_t can_da) {
  if (n < 18) return;
  uint16_t dst = f[0] | (f[1] << 8);
  uint16_t src = f[2] | (f[3] << 8);
  uint8_t ctrl = f[6], sub = f[16], corr = f[17];
  uint16_t my, pend;
  {
    Lk l;
    s_ipc_frames++;
    s_last_rx_ms = millis();
    my = s_my_addr;
    // Anmeldung angenommen, aber vom Sitzungs-Task noch nicht übernommen: der Broker schickt seine Abfrage
    // "stell dich vor" unmittelbar hinter der Anmelde-Antwort (wenige ms) – die gilt dann schon der neuen Adresse.
    pend = s_reg_evt == 1 ? s_reg_addr : 0xFFFF;
    if (src && src != 0xFFFF) {
      bool known = false;
      for (uint16_t d : s_devices) if (d == src) { known = true; break; }
      if (!known && s_devices.size() < 32) s_devices.push_back(src);
    }
  }
  bool to_me = (my != 0xFFFF && dst == my) || dst == 0xFFFF;
  CR r{f + 18, f + n};
  if (ctrl == C_REG && sub == S_REG_RESP) {
    // nur Antworten vom Broker, die an unsere CAN-Adresse (oder an alle) gingen – nicht die an andere Teilnehmer
    if (can_sa == BROKER_SA && (can_da == s_sa || can_da == 0xFF)) parse_reg_resp(r);
  } else if (ctrl == C_REG && sub == 0x03) {   // Abmelde-Info {"dereg":[ids]}
    int64_t m;
    if (!cr_open(r, 5, m)) return;
    for (int64_t i = 0; cr_more(r, m, i); i++) {
      std::string k;
      cr_str(r, k);
      int64_t na;
      if (k != "dereg" || !cr_open(r, 4, na)) { if (k != "dereg") cr_skip(r); continue; }
      for (int64_t j = 0; cr_more(r, na, j); j++) {
        double d;
        if (cr_num(r, d) && my != 0xFFFF && (uint16_t)d == my) {
          Lk l; s_registered = false; s_my_addr = 0xFFFF;
          ev("vom Broker abgemeldet");
        }
      }
    }
  } else if (ctrl == C_DISC && sub == 0x02) {   // Geräteliste
    if (!to_me) return;
    std::vector<uint16_t> list;
    int64_t m;
    if (!cr_open(r, 5, m)) return;
    for (int64_t i = 0; cr_more(r, m, i); i++) {
      std::string k;
      cr_str(r, k);
      int64_t na;
      if (k != "Devices" || !cr_open(r, 4, na)) { if (k != "Devices") cr_skip(r); continue; }
      for (int64_t j = 0; cr_more(r, na, j); j++) {
        double d;
        if (cr_num(r, d) && d > 0 && d < 0xFFFF && list.size() < 32) list.push_back((uint16_t)d);
      }
    }
    Lk l;
    s_devlist = list;
    s_devlist_new = true;
  } else if (ctrl == C_MBP && sub == S_INFO) {
    parse_value_map_g(r, src, "");
  } else if (ctrl == C_MBP && sub == S_PDISC) {   // der Broker möchte, dass wir uns vorstellen
    if ((my != 0xFFFF && dst == my) || (pend != 0xFFFF && dst == pend)) { Lk l; s_pdisc_req = true; s_pdisc_cc = corr; }
  } else if (ctrl == C_MBP && sub == S_PDISC_RESP) {
    bool last = parse_discovery_g(r, src);
    if (last) { Lk l; if (src == s_pdisc_target) s_pdisc_last = true; }
  } else if (ctrl == C_MBP && sub == 0x82) {      // Abo-Bestätigung, ggf. mit "err"
    int64_t m;
    if (!cr_open(r, 5, m)) return;
    for (int64_t i = 0; cr_more(r, m, i); i++) {
      std::string k, t;
      cr_str(r, k);
      if (k == "err" && cr_str(r, t)) ev("Abonnieren abgelehnt: %s", t.c_str());
      else cr_skip(r);
    }
  }
}

// ---- Transport-Zusammenbau Empfang (nur PROPA1) ----
struct TpSlot {
  bool active = false;
  uint8_t sa = 0, da = 0;
  uint16_t size = 0;
  uint16_t got = 0;        // höchstes empfangenes Datenende
  uint8_t npkt = 0;
  uint8_t maxper = 0xFF;   // höchstens so viele Pakete je CTS (aus dem RTS)
  uint8_t granted = 0;     // bis zu diesem Paket freigegeben (nur bei RTS an uns)
  bool to_us = false;      // RTS an unsere Adresse -> wir führen CTS/Quittung
  uint32_t t = 0;
  uint8_t *buf = nullptr;  // PSRAM, IPC_MAX
};
const int TP_SLOTS = 4;
TpSlot s_tp[TP_SLOTS];

void tp_free_all() {
  for (int i = 0; i < TP_SLOTS; i++) {
    if (s_tp[i].buf) { heap_caps_free(s_tp[i].buf); s_tp[i].buf = nullptr; }
    s_tp[i].active = false;
  }
}
TpSlot *tp_slot(uint8_t sa, uint8_t da, bool open) {
  for (int i = 0; i < TP_SLOTS; i++)
    if (s_tp[i].active && s_tp[i].sa == sa && s_tp[i].da == da) return &s_tp[i];
  if (!open) return nullptr;
  for (int i = 0; i < TP_SLOTS; i++)
    if (!s_tp[i].active) return &s_tp[i];
  // alle belegt: den ältesten nehmen
  int o = 0;
  for (int i = 1; i < TP_SLOTS; i++) if ((int32_t)(s_tp[i].t - s_tp[o].t) < 0) o = i;
  return &s_tp[o];
}
bool can_tx_now() { return s_cfg.mode != INETX_CAN_LISTEN && s_cfg.tx_allowed; }

// Freigabe der nächsten Pakete (CTS) an den Sender
void grant(TpSlot *s, uint8_t from) {
  uint8_t remain = (uint8_t)(s->npkt - from + 1);
  uint8_t k = remain;
  if (s->maxper != 0xFF && s->maxper && k > s->maxper) k = s->maxper;
  s->granted = (uint8_t)(from + k - 1);
  tpcm(s->sa, TP_CTS, k, from, 0xFF, 0xFF);
}

// ---- Ausgehende RTS/CTS-Sitzung (nur eine gleichzeitig) ----
SemaphoreHandle_t s_txm = nullptr;      // nur ein Sender gleichzeitig
SemaphoreHandle_t s_txe = nullptr;      // Ereignis: CTS / Quittung / Abbruch eingetroffen
struct TxSess {
  volatile bool active = false;
  volatile uint8_t da = 0;
  volatile bool cts = false, eoma = false, abort = false;
  volatile uint8_t cts_num = 0, cts_next = 0;
} s_txs;

// ---- Empfang (im CAN-Task; kurz halten) ----
void on_frame(const CanFrame &f) {
  if (!f.ext || f.rtr) return;
  uint8_t prio, sa, da;
  uint32_t pgn;
  j1939_parse(f.id, prio, pgn, sa, da);
  uint8_t me = s_sa;

  if (pgn == PGN_DM1) {
    uint32_t now = millis();
    if (sa == BROKER_SA) { s_broker_seen = true; s_broker_last = now; s_broker_hb_seq++; }
    Lk l;
    for (auto &p : s_peers)
      if (p.sa == sa) { p.run = (now - p.last < BROKER_LOST_MS) ? p.run + 1 : 1; p.last = now; return; }
    if (s_peers.size() < 16) s_peers.push_back({sa, now, 1});
    return;
  }
  if (pgn == PGN_CLAIM && f.len >= 8) {      // fremder Adressanspruch
    uint64_t nm = 0;
    for (int i = 7; i >= 0; i--) nm = (nm << 8) | f.data[i];
    {
      Lk l;
      bool known = false;
      for (uint8_t c : s_claimed) if (c == sa) { known = true; break; }
      if (!known && s_claimed.size() < 32) s_claimed.push_back(sa);
    }
    if (sa == me && nm != s_name && can_tx_now()) {
      if (nm < s_name) { ev("Adresse %u von anderem Gerät beansprucht – weiche aus", me); pick_next_sa(); }
      else send_claim();   // unsere NAME hat Vorrang: verteidigen
    }
    return;
  }
  if (pgn == PGN_REQ && f.len >= 3 && (da == me || da == 0xFF)) {
    uint32_t rq = f.data[0] | (f.data[1] << 8) | (f.data[2] << 16);
    if (rq == PGN_CLAIM && can_tx_now()) send_claim();
    return;
  }

  if (pgn == PGN_TPCM && f.len >= 8) {
    uint8_t ctrl = f.data[0];
    uint32_t tpgn = f.data[5] | (f.data[6] << 8) | (f.data[7] << 16);
    if (tpgn != PGN_PROPA1) return;
    // Antworten auf UNSERE Sendung
    if (da == me && s_txs.active && sa == s_txs.da && (ctrl == TP_CTS || ctrl == TP_EOMA || ctrl == TP_ABORT)) {
      if (ctrl == TP_CTS) { s_txs.cts_num = f.data[1]; s_txs.cts_next = f.data[2]; s_txs.cts = true; }
      else if (ctrl == TP_EOMA) s_txs.eoma = true;
      else s_txs.abort = true;
      if (s_txe) xSemaphoreGive(s_txe);
      if (ctrl != TP_ABORT) return;
    }
    if (ctrl == TP_RTS || ctrl == TP_BAM) {
      uint16_t size = f.data[1] | (f.data[2] << 8);
      if (size == 0 || size > IPC_MAX) return;
      uint8_t dda = ctrl == TP_BAM ? 0xFF : da;
      TpSlot *s = tp_slot(sa, dda, true);
      if (!s->buf) { s->buf = (uint8_t *)heap_caps_malloc(IPC_MAX, MALLOC_CAP_SPIRAM); if (!s->buf) s->buf = (uint8_t *)heap_caps_malloc(IPC_MAX, MALLOC_CAP_8BIT); }
      if (!s->buf) { if (ctrl == TP_RTS && da == me && can_tx_now()) tpcm(sa, TP_ABORT, 2, 0xFF, 0xFF, 0xFF); return; }
      s->active = true; s->sa = sa; s->da = dda; s->size = size; s->got = 0; s->t = millis();
      s->npkt = f.data[3]; s->maxper = f.data[4]; s->granted = 0;
      s->to_us = ctrl == TP_RTS && da == me && can_tx_now();
      if (s->to_us) grant(s, 1);
    } else if (ctrl == TP_ABORT) {
      TpSlot *s = tp_slot(sa, da, false);
      if (s) s->active = false;
    }
    return;
  }
  if (pgn == PGN_TPDT && f.len >= 1) {
    TpSlot *s = tp_slot(sa, da, false);
    if (!s || !s->active || !s->buf) return;
    uint8_t seq = f.data[0];
    if (seq == 0) return;
    size_t off = (size_t)(seq - 1) * 7;
    for (int i = 1; i < f.len && off < s->size && off < IPC_MAX; i++, off++) s->buf[off] = f.data[i];
    uint16_t end = (uint16_t)(seq * 7);
    if (end > s->size) end = s->size;
    if (end > s->got) s->got = end;
    s->t = millis();
    if (s->got >= s->size) {
      s->active = false;
      if (s->to_us) tpcm(sa, TP_EOMA, (uint8_t)(s->size & 0xFF), (uint8_t)(s->size >> 8), s->npkt, 0xFF);
      handle_ipc(s->buf, s->size, sa, s->da);
    } else if (s->to_us && seq == s->granted && seq < s->npkt) {
      grant(s, (uint8_t)(seq + 1));   // Sender wollte nur maxper Pakete je Freigabe
    }
    return;
  }
}

// Ein IPC-Telegramm per RTS/CTS an da senden. Läuft im Sitzungs-Task oder im Aufrufer von inetx_can_write
// (nie im CAN-Task). Wartet auf CTS/Quittung; false bei Zeitüberschreitung, Abbruch oder wenn Senden nicht geht.
bool tp_send(uint8_t da, const std::vector<uint8_t> &ipc) {
  if (ipc.empty() || ipc.size() > IPC_MAX || !can_tx_now()) return false;
  if (xSemaphoreTake(s_txm, pdMS_TO_TICKS(8000)) != pdTRUE) return false;
  uint16_t size = (uint16_t)ipc.size();
  uint8_t npkt = (uint8_t)((size + 6) / 7);
  while (xSemaphoreTake(s_txe, 0) == pdTRUE) {}
  s_txs.cts = false;
  s_txs.eoma = false;
  s_txs.abort = false;
  s_txs.da = da;
  s_txs.active = true;
  tpcm(da, TP_RTS, (uint8_t)(size & 0xFF), (uint8_t)(size >> 8), npkt, 0xFF);
  bool ok = false;
  uint32_t wait = T_CTS_MS;
  for (;;) {
    if (xSemaphoreTake(s_txe, pdMS_TO_TICKS(wait)) != pdTRUE) {
      tpcm(da, TP_ABORT, 3, 0xFF, 0xFF, 0xFF);   // Zeitüberschreitung
      break;
    }
    if (s_txs.abort) break;
    if (s_txs.eoma) { ok = true; break; }
    if (s_txs.cts) {
      s_txs.cts = false;
      uint8_t num = s_txs.cts_num, next = s_txs.cts_next;
      if (num == 0) { wait = T_HOLD_MS; continue; }   // Empfänger bittet um Pause
      for (uint8_t k = 0; k < num; k++) {
        uint16_t seq = (uint16_t)next + k;
        if (seq == 0 || seq > npkt) break;
        uint8_t d[8];
        d[0] = (uint8_t)seq;
        for (int i = 0; i < 7; i++) {
          size_t off = (size_t)(seq - 1) * 7 + i;
          d[1 + i] = off < size ? ipc[off] : 0xFF;
        }
        send8(PGN_TPDT, PRIO_TP, da, d);
      }
      wait = T_CTS_MS;
    }
  }
  s_txs.active = false;
  xSemaphoreGive(s_txm);
  return ok;
}

void send_hb() {
  uint8_t d[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  send8(PGN_DM1, PRIO_DM1, 0xFF, d);
}

// IPC-Rahmen mit Segmentnummer (Nachrichten-Index der Parameter-Suche, Offset 8–9)
std::vector<uint8_t> frame_idx(uint16_t dest, uint8_t ctrl, uint8_t sub, uint8_t corr, const std::vector<uint8_t> &cbor,
                               uint16_t src, uint16_t idx) {
  std::vector<uint8_t> f = frame(dest, ctrl, sub, corr, cbor, src);
  f[8] = idx & 0xFF;
  f[9] = idx >> 8;
  return f;
}

// ---- CAN-Bus anwerfen; listen_only abhängig davon, ob gesendet werden darf ----
bool ensure_can(bool want_tx) {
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

// ---- CLIENT-Sitzung ----
struct Client {
  bool claimed = false;          // Adressanspruch gesendet
  uint32_t claim_t = 0;
  uint32_t hb_t = 0;             // letztes eigenes Lebenszeichen
  uint32_t reg_seq = 0;          // Broker-Lebenszeichen, bei dem zuletzt angemeldet wurde
  bool reg_wait = false;
  uint32_t reg_t = 0;
  uint32_t reg_ok_t = 0;         // wann angemeldet
  bool intro_done = false;       // uns beim Broker vorgestellt
  bool disc_sent = false;        // Geräte-Suche geschickt
  uint32_t disc_t = 0;
  bool devlist_seen = false;     // Geräteliste vom Broker erhalten
  bool seeded = false;           // übliche Adressen zusätzlich vorgemerkt
  std::vector<uint16_t> queue;   // Geräte für die Parameter-Suche
  std::vector<uint16_t> asked;   // schon gefragt
  uint32_t pdisc_t = 0;
};

void client_reset(Client &c, bool full) {
  c.reg_wait = false;
  c.intro_done = false;
  c.disc_sent = false;
  c.devlist_seen = false;
  c.seeded = false;
  c.queue.clear();
  c.asked.clear();
  Lk l;
  s_registered = false;
  s_my_addr = 0xFFFF;
  s_pdisc_req = false;
  s_pdisc_target = 0;
  s_pdisc_last = false;
  s_topics_seen.clear();
  s_topics_new.clear();
  s_devlist.clear();
  s_devlist_new = false;
  if (full) { s_pv_maj = PV_MAX; s_pv_min = PV_MAX; s_incompatible = false; c.claimed = false; }
}

// Vorstellen: Thema Identify mit unserem Namen, danach LastMessage (Ziel 0xFFFF, Index 0 und 1)
void send_intro(uint16_t my, uint8_t cc) {
  std::vector<uint8_t> c;
  cw_head(c, 5, 2);
  cw_str(c, "avail"); cw_int(c, 1);
  cw_str(c, "topics");
  cw_head(c, 4, 1);
  cw_head(c, 5, 2);
  cw_str(c, "tn"); cw_str(c, "Identify");
  cw_str(c, "parameters");
  cw_head(c, 4, 1);
  cw_head(c, 5, 6);
  cw_str(c, "tn"); cw_str(c, "Identify");
  cw_str(c, "pn"); cw_str(c, "Name");
  cw_str(c, "type"); cw_int(c, 4);
  cw_str(c, "perm"); cw_int(c, 0);
  cw_str(c, "avail"); cw_int(c, 1);
  cw_str(c, "v"); cw_str(c, "Simple Open Camper");
  tp_send(BROKER_SA, frame_idx(ADDR_BROADCAST, C_MBP, S_PDISC_RESP, cc, c, my, 0));
  std::vector<uint8_t> e;
  cw_head(e, 5, 1);
  cw_str(e, "LastMessage"); cw_int(e, 1);
  tp_send(BROKER_SA, frame_idx(ADDR_BROADCAST, C_MBP, S_PDISC_RESP, cc, e, my, 1));
}

void client_tick(Client &c) {
  uint32_t now = millis();

  // 1. Adressanspruch (einmal, und nach Ausweichen erneut)
  if (!c.claimed || s_reclaim) {
    s_reclaim = false;
    s_sa_ok = false;
    send_claim();
    c.claimed = true;
    c.claim_t = now;
    ev("beanspruche Adresse %u", (unsigned)s_sa);
    return;
  }
  if (!s_sa_ok) {
    if (now - c.claim_t < 250) return;   // Einspruchsfrist
    if (s_sa == 254) return;             // keine Adresse frei
    s_sa_ok = true;
  }

  // 2. eigenes Lebenszeichen jede Sekunde
  if (now - c.hb_t >= HB_MS) { c.hb_t = now; send_hb(); }

  bool reg, incomp;
  uint16_t my;
  { Lk l; reg = s_registered; my = s_my_addr; incomp = s_incompatible; }

  // 3. Broker verloren?
  if (reg && now - s_broker_last > BROKER_LOST_MS) {
    ev("Broker seit 3 s stumm – Anmeldung verloren");
    client_reset(c, true);
    return;
  }

  // 4. Anmeldung: bei jedem neuen Broker-Lebenszeichen, solange nicht angemeldet
  if (!reg) {
    if (incomp) return;
    if (c.reg_wait) {
      int evt;
      uint16_t a, pm, pn;
      {
        // in EINEM Schritt übernehmen, damit eine gleich danach eintreffende Abfrage an die neue Adresse nicht in
        // eine Lücke fällt (weder "angemeldet" noch "Anmeldung wartet")
        Lk l;
        evt = s_reg_evt; s_reg_evt = 0; a = s_reg_addr; pm = s_reg_pv_maj; pn = s_reg_pv_min;
        if (evt == 1) {
          s_registered = true;
          s_my_addr = a;
          if (s_pv_maj == PV_MAX) { s_pv_maj = pm; s_pv_min = pn; }
        }
      }
      if (evt == 1) {
        c.reg_wait = false;
        c.reg_ok_t = now;
        ev("angemeldet als 0x%04X (Version %u.%u)", a, pm, pn);
        return;
      }
      if (evt == 2) {
        c.reg_wait = false;
        if (pm <= 5) {
          Lk l;
          s_pv_maj = pm; s_pv_min = pn;
          ev("Broker spricht Version %u.%u – melde damit an", pm, pn);
        } else {
          Lk l;
          s_incompatible = true;
          ev("Broker-Version %u.%u ist zu neu (kennen bis 5.1)", pm, pn);
        }
        return;
      }
      if (now - c.reg_t > REG_WAIT_MS) c.reg_wait = false;   // keine Antwort: beim nächsten Lebenszeichen wieder
      return;
    }
    if (!s_broker_seen || s_broker_hb_seq == c.reg_seq) return;
    c.reg_seq = s_broker_hb_seq;
    uint16_t pm, pn;
    { Lk l; pm = s_pv_maj; pn = s_pv_min; s_reg_evt = 0; }
    std::vector<uint8_t> cb;
    cw_head(cb, 5, 1);
    cw_str(cb, "pv");
    cw_head(cb, 4, 2); cw_int(cb, pm); cw_int(cb, pn);
    send_hb();
    c.hb_t = now;
    if (tp_send(BROKER_SA, frame(ADDR_BROKER, C_REG, 0x01, 0x00, cb, 0xFFFF))) {
      c.reg_wait = true;
      c.reg_t = millis();
    } else {
      ev("Anmeldung: Broker nimmt die Nachricht nicht an (kein CTS)");
    }
    return;
  }

  // 5. angemeldet: vorstellen, wenn der Broker fragt
  bool pdq;
  uint8_t pcc;
  { Lk l; pdq = s_pdisc_req; pcc = s_pdisc_cc; s_pdisc_req = false; }
  if (pdq) {
    send_intro(my, pcc);
    c.intro_done = true;
    ev("beim Broker vorgestellt");
  }

  // 6. Geräte-Suche (nach dem Vorstellen; fragt der Broker nicht binnen 3 s, trotzdem)
  if (!c.disc_sent && (c.intro_done || now - c.reg_ok_t > 3000)) {
    tp_send(BROKER_SA, frame(ADDR_BROKER, C_DISC, 0x01, 0x00, {}, my));
    c.disc_sent = true;
    c.disc_t = now;
  }

  // 7. neue Geräteliste -> Geräte für die Parameter-Suche vormerken. Anders als das Diagnosewerkzeug (fragt nur
  // CAN-Geräte 0x08nn) fragen wir ALLE: Heizung (TIN 0x02nn), Elektroblock/Klima (CI-BUS 0x04nn), Gasflaschen
  // (Bluetooth 0x06nn) sitzen hinter dem Panel. Ausgelassen: Broker, Rundruf, CAN-Adapter 0x0800, EOL-PC 0x0844, wir.
  auto want = [&](uint16_t a) {
    if (a == 0x0000 || a == 0xFFFF || a == 0x0800 || a == 0x0844 || a == my) return;
    for (uint16_t q : c.asked) if (q == a) return;
    for (uint16_t q : c.queue) if (q == a) return;
    if (c.queue.size() + c.asked.size() < 64) c.queue.push_back(a);
  };
  {
    Lk l;
    if (s_devlist_new) {
      s_devlist_new = false;
      c.devlist_seen = true;
      for (uint16_t a : s_devlist) want(a);
    }
  }
  // Danach die üblichen Adressen gezielt fragen, auch wenn sie nicht in der Liste standen: viele Geräte melden sich
  // nur bei einer Änderung und bleiben nach einem Neustart sonst stumm. Eine Adresse ohne Gerät kostet nur eine
  // Nachricht und die Wartezeit. Nummern wechseln beim Neukoppeln -> Bereich durchgehen statt feste Liste.
  if (!c.seeded && c.disc_sent && (c.devlist_seen || now - c.disc_t > 5000)) {
    c.seeded = true;
    want(0x0101);
    want(0x0201);
    for (uint16_t i = 1; i <= 8; i++) want(0x0400 | i);
    for (uint16_t i = 1; i <= 8; i++) want(0x0600 | i);
  }

  // 8. Parameter-Suche, immer nur ein Gerät
  uint16_t tgt;
  bool last;
  { Lk l; tgt = s_pdisc_target; last = s_pdisc_last; }
  if (tgt && (last || now - c.pdisc_t > PDISC_WAIT_MS)) {
    Lk l;
    s_pdisc_target = 0;
    tgt = 0;
  }
  if (!tgt && !c.queue.empty()) {
    uint16_t a = c.queue.front();
    c.queue.erase(c.queue.begin());
    c.asked.push_back(a);
    { Lk l; s_pdisc_target = a; s_pdisc_last = false; }
    c.pdisc_t = now;
    tp_send(BROKER_SA, frame(a, C_MBP, S_PDISC, 0x00, {}, my));
  }

  // 9. gefundene Themen abonnieren (höchstens 10 je Nachricht)
  std::vector<std::string> nt;
  {
    Lk l;
    size_t k = s_topics_new.size() < 10 ? s_topics_new.size() : 10;
    nt.assign(s_topics_new.begin(), s_topics_new.begin() + k);
    s_topics_new.erase(s_topics_new.begin(), s_topics_new.begin() + k);
    for (auto &t : nt) s_topics_seen.push_back(t);
  }
  if (!nt.empty()) {
    std::vector<uint8_t> cb;
    cw_head(cb, 5, 1);
    cw_str(cb, "tn");
    cw_head(cb, 4, nt.size());
    for (auto &t : nt) cw_str(cb, t.c_str());
    tp_send(BROKER_SA, frame(ADDR_BROKER, C_MBP, S_SUBSCRIBE, 0x00, cb, my));
  }
}

// ---- Master-Betrieb (Gerüst, Phase 2b) ----
// Ziel: das Panel ist selbst Message-Broker + Bedienteil (CAN-Adresse 68) und bildet bei Bedarf Geräte nach, damit
// keine iNet-Box / kein iNet-X-Display nötig ist. Den Ablauf der Broker-Seite kennen wir aus dem Broker-Nachbau des
// Original-Tools (Lebenszeichen, Anmelde-Antworten mit Adressen 0x08nn, Geräteliste, Parameter-Suche, Weiterleiten an
// Abonnenten). Solange nicht per Mitschnitt bestätigt ist, dass die Geräte ohne iNet-Box am Bus hängen und wie sie
// sich anmelden, senden wir hier KEINE Broker-Rahmen (eine falsche Nachbildung stört einen echten Bus). Der Knoten ist
// aber als Teilnehmer aktiv (bestätigt Rahmen), sodass ein Mitschnitt die Gegenstellen sieht.
void sess_master_tick(bool &warned) {
  if (!warned) {
    warned = true;
    ev("Master-Betrieb ist noch Gerüst: hört und bestätigt, bildet den Broker aber noch nicht nach");
  }
}

// ---- Task ----
void task(void *) {
  int try_i = 0;
  uint32_t try_since = 0;
  bool locked = false;
  bool master_warned = false;
  Client cl;
  bool was_tx = false;
  while (s_run) {
    uint8_t mode = s_cfg.mode;
    bool want_tx = can_tx_now();
    if (!ensure_can(want_tx)) {
      { Lk l; s_bitrate = 0; }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    bool frames = can_last_rx_ms() != 0;

    if (s_cfg.auto_bitrate && !locked && !frames) {
      uint32_t now = millis();
      if (try_since == 0 || now - try_since > 2000) {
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
        ev("Bitrate erkannt: %lu kbit/s", (unsigned long)(fb / 1000));
      }
      locked = true;
      { Lk l; s_bitrate = can_config().bitrate; }
      continue;
    }

    if (!want_tx) {           // LISTEN, oder CLIENT/MASTER ohne "Senden erlaubt": nur passiv mithören
      if (was_tx) { client_reset(cl, true); was_tx = false; }
      master_warned = false;
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    was_tx = true;

    if (mode == INETX_CAN_MASTER) {   // Panel als Broker + Bedienteil (Gerüst)
      sess_master_tick(master_warned);
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }

    client_tick(cl);
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void apply() {
  if (!s_txm) s_txm = xSemaphoreCreateMutex();
  if (!s_txe) s_txe = xSemaphoreCreateBinary();
  s_sa = s_cfg.sa ? s_cfg.sa : 234;
  s_name = s_cfg.name ? s_cfg.name : default_name();
  s_reclaim = true;
  if (s_cfg.on) {
    if (!s_sub) s_sub = can_subscribe(0, 0, on_frame, "Truma iNet X (CAN)");
    if (!s_run) {
      s_run = true;
      xTaskCreatePinnedToCore(task, "inetxcan", 6144, nullptr, 1, &s_task, 0);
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
    s_topics_seen.clear(); s_topics_seen.shrink_to_fit();
    s_topics_new.clear(); s_topics_new.shrink_to_fit();
    s_peers.clear(); s_peers.shrink_to_fit();
    s_claimed.clear(); s_claimed.shrink_to_fit();
    s_events.clear(); s_events.shrink_to_fit();
    s_bitrate = 0; s_broker_seen = false; s_registered = false; s_my_addr = 0xFFFF;
    s_pv_maj = PV_MAX; s_pv_min = PV_MAX; s_incompatible = false; s_sa_ok = false;
  }
}

}  // namespace

void inetx_can_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  Preferences p;
  if (p.begin(INETX_CAN_NVS, true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.mode = p.getUChar("mode", INETX_CAN_LISTEN);
    if (s_cfg.mode > INETX_CAN_MASTER) s_cfg.mode = INETX_CAN_LISTEN;
    s_cfg.tx_allowed = p.getBool("tx", false);
    s_cfg.auto_bitrate = p.getBool("auto", true);
    s_cfg.sa = p.getUChar("sa", 234);
    s_cfg.name = p.getULong64("name", 0);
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
    p.putUChar("mode", c.mode);
    p.putBool("tx", c.tx_allowed);
    p.putBool("auto", c.auto_bitrate);
    p.putUChar("sa", c.sa);
    p.putULong64("name", c.name);
    p.end();
  }
  apply();
}

InetxCanStatus inetx_can_status() {
  InetxCanStatus s;
  s.available = true;
  CanStatus cs = can_status();
  s.can_running = cs.running;
  uint32_t now = millis();
  {
    Lk l;
    s.on = s_cfg.on;
    s.mode = s_cfg.mode;
    s.tx_allowed = s_cfg.tx_allowed;
    s.registered = s_registered;
    s.my_addr = s_registered ? s_my_addr : 0;
    s.sa = s_sa;
    s.sa_ok = s_sa_ok;
    s.pv_maj = s_pv_maj;
    s.pv_min = s_pv_min;
    s.incompatible = s_incompatible;
    s.bitrate = s_bitrate;
    s.broker_seen = s_broker_seen;
    s.broker_alive = s_broker_seen && now - s_broker_last < BROKER_LOST_MS;
    s.last_rx_ms = s_last_rx_ms;
    s.ipc_frames = s_ipc_frames;
    s.devices = s_devices;
    s.params = s_params;
    s.events = s_events;
    bool other_runs = false;
    for (auto &p : s_peers) {
      s.hb_peers.push_back(p.sa);
      if (p.sa != BROKER_SA && p.run > 8 && now - p.last < BROKER_LOST_MS) other_runs = true;
    }
    s.broker_missing = other_runs && !s.broker_alive;
  }
  char buf[64];
  bool want_tx = (s.mode != INETX_CAN_LISTEN) && s.tx_allowed;
  if (!s.on) s.state = "aus";
  else if (!s.can_running) s.state = "CAN-Bus aus – Pins unter Einstellungen > CAN-Bus setzen";
  else if (!s.ipc_frames && !s.broker_seen && s_cfg.auto_bitrate) s.state = "Bitrate suchen – mithören";
  else if (!want_tx) s.state = s.mode == INETX_CAN_LISTEN ? "mithören (passiv)" : "mithören (Senden aus)";
  else if (s.mode == INETX_CAN_MASTER) s.state = "Master (Gerüst – bildet den Broker noch nicht nach)";
  else if (s.incompatible) s.state = "Teilnehmer – Broker-Version zu neu";
  else if (s.registered) { snprintf(buf, sizeof(buf), "Teilnehmer, angemeldet 0x%04X", s.my_addr); s.state = buf; }
  else if (!s.broker_alive) s.state = s.broker_missing ? "Teilnehmer – kein Broker am Bus (ohne iNet-Box: Master nötig)"
                                                         : "Teilnehmer – warte auf Broker-Lebenszeichen";
  else s.state = "Teilnehmer – melde an …";
  return s;
}

bool inetx_can_write(const std::string &tn, const std::string &pn, int32_t val, bool val_is_bool,
                     uint16_t dest, std::string *err) {
  bool on, tx, reg;
  uint8_t mode;
  uint16_t my;
  { Lk l; on = s_cfg.on; mode = s_cfg.mode; tx = s_cfg.tx_allowed; reg = s_registered; my = s_my_addr; }
  if (!on) { if (err) *err = "iNet X (CAN) ist aus"; return false; }
  if (mode == INETX_CAN_LISTEN) { if (err) *err = "Betriebsart 'mithören' – auf 'Teilnehmer' stellen"; return false; }
  if (mode == INETX_CAN_MASTER) { if (err) *err = "Master-Betrieb: Schreiben folgt in Phase 2b"; return false; }
  if (!tx) { if (err) *err = "Senden nicht erlaubt (Einstellungen)"; return false; }
  if (!reg) { if (err) *err = "noch nicht am Broker angemeldet"; return false; }
  if (!dest) {   // Besitzer des Parameters aus der Parameter-Suche
    Lk l;
    for (auto &p : s_params)
      if (p.tn == tn && p.pn == pn) { dest = p.src; break; }
  }
  if (!dest || dest == 0xFFFF) {
    if (err) *err = "Gerät zu diesem Parameter unbekannt (erst Parameter-Suche abwarten oder Ziel angeben)";
    return false;
  }
  // wie das Original: {tn, pn, v} – ohne id/type
  std::vector<uint8_t> c;
  cw_head(c, 5, 3);
  cw_str(c, "tn"); cw_str(c, tn.c_str());
  cw_str(c, "pn"); cw_str(c, pn.c_str());
  cw_str(c, "v");
  if (val_is_bool) cw_bool(c, val != 0);
  else cw_int(c, val);
  if (!tp_send(BROKER_SA, frame(dest, C_MBP, S_WRITE, 0x00, c, my))) {
    if (err) *err = "Broker hat die Nachricht nicht angenommen (kein CTS/keine Quittung)";
    return false;
  }
  ev("geschrieben %s.%s = %ld an 0x%04X", tn.c_str(), pn.c_str(), (long)val, dest);
  return true;
}

#endif
