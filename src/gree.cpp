// Gree-Klimaanlagen im lokalen WLAN – siehe gree.h und docs/protokolle/gree_wlan.md
//
// Ein eigener Task fragt das Geraet alle 10 s ab und schickt Befehle sofort. Der Socket ist nur waehrend einer Anfrage
// offen. Aendert sich die IP-Adresse (DHCP), findet die Suche das Geraet ueber die MAC wieder.
// Befehle werden nie nachgeholt: ohne Verbindung oder ohne Bestaetigung verfallen sie, damit die Klimaanlage nicht
// irgendwann spaeter von selbst angeht.
#include "gree.h"
#if WITH_GREE
#include <Arduino.h>
#include <Preferences.h>
#include <lwip/inet.h>
#include <lwip/sockets.h>
#include <math.h>
#include <mbedtls/aes.h>
#include <mutex>
#include <unistd.h>
#include "app_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/task.h"
#include "gree_proto.h"
#include "heat_ext.h"
#include "i18n/i18n.h"
#include "net.h"
#include "pt_ext.h"
#include "settings.h"
#include "truma_heat.h"

bool gree_aes_ecb(bool enc, const uint8_t key[16], const uint8_t *in, uint8_t *out, size_t n) {
  mbedtls_aes_context c;
  mbedtls_aes_init(&c);
  bool ok = (enc ? mbedtls_aes_setkey_enc(&c, key, 128) : mbedtls_aes_setkey_dec(&c, key, 128)) == 0;
  for (size_t i = 0; ok && i + 16 <= n; i += 16)
    ok = mbedtls_aes_crypt_ecb(&c, enc ? MBEDTLS_AES_ENCRYPT : MBEDTLS_AES_DECRYPT, in + i, out + i) == 0;
  mbedtls_aes_free(&c);
  return ok;
}

namespace {

const uint32_t POLL_MS = 10000, SCAN_MS = 10000, RETRY_MAX_MS = 60000, CMD_MAX_AGE_MS = 8000;

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
uint32_t s_ver = 1;
bool s_on = false;
std::string s_mac, s_ip;        // gewaehltes Geraet; s_ip kann sich durch die Suche aendern (nicht gespeichert)
uint32_t s_sel = 0;             // zaehlt jede Auswahl: der Task verwirft Antworten des vorigen Geraets
std::string s_status;
std::vector<GreeCand> s_cands;
GreeState s_st;
bool s_up = false;
uint32_t s_rx_ms = 0;
GreeCmd s_want;                 // noch nicht gesendet
uint32_t s_want_ms = 0;
bool s_sending = false;
uint32_t s_note_until = 0;      // Hinweis zum letzten Befehl in der Kachel zeigen
TaskHandle_t s_task = nullptr;

void set_status(const std::string &t) {
  Lock l;
  if (s_status != t) {
    s_status = t;
    s_ver++;
  }
}

void save() {
  bool on;
  std::string mac, ip;
  {
    Lock l;
    on = s_on;
    mac = s_mac;
    ip = s_ip;
  }
  Preferences p;
  if (!p.begin("gree", false)) return;
  p.putBool("on", on);
  p.putString("mac", mac.c_str());
  p.putString("ip", ip.c_str());
  p.end();
}

void wake() {
  TaskHandle_t t;
  {
    Lock l;
    t = s_task;
  }
  if (t) xTaskNotifyGive(t);
}

// ---------------------------------------------------------------- Netzwerk (nur im Task)
int open_sock(bool broadcast) {
  int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (s < 0) return -1;
  int yes = 1;
  if (broadcast) setsockopt(s, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));
  timeval tv = {0, 200000};
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  return s;
}

bool send_udp(int s, const char *ip, const char *d, size_t n) {
  sockaddr_in a = {};
  a.sin_family = AF_INET;
  a.sin_port = htons(GREE_PORT);
  return inet_aton(ip, &a.sin_addr) && sendto(s, d, n, 0, (sockaddr *)&a, sizeof(a)) == (int)n;
}

// Eine Anfrage, bis zu "tries" Sendungen; true, sobald eine Antwort vom Typ "want" kommt
bool ask(const std::string &ip, const std::string &msg, const std::string &key, const char *want, JsonDocument &in,
         int tries) {
  if (msg.empty()) return false;
  in_addr from_ip;
  if (!inet_aton(ip.c_str(), &from_ip)) return false;
  int s = open_sock(false);
  if (s < 0) return false;
  std::string buf(1500, 0);
  bool ok = false;
  for (int i = 0; i < tries && !ok; i++) {
    send_udp(s, ip.c_str(), msg.data(), msg.size());
    for (uint32_t t0 = millis(); !ok && millis() - t0 < 1500;) {
      sockaddr_in f = {};
      socklen_t fl = sizeof(f);
      int n = recvfrom(s, &buf[0], buf.size(), 0, (sockaddr *)&f, &fl);
      if (n <= 0) {
        delay(5);   // Socketfehler (WLAN weg) meldet sich sofort: nicht im Kreis rennen
        continue;
      }
      if (f.sin_addr.s_addr != from_ip.s_addr) continue;
      ok = gree_unwrap(buf.data(), (size_t)n, key, in) && !strcmp(in["t"] | "", want);
    }
  }
  close(s);
  return ok;
}

std::vector<GreeCand> scan() {
  std::vector<GreeCand> v;
  int s = open_sock(true);
  if (s < 0) return v;
  std::string buf(1500, 0);
  for (int i = 0; i < 2; i++) {
    send_udp(s, "255.255.255.255", GREE_SCAN, sizeof(GREE_SCAN) - 1);
    for (uint32_t t0 = millis(); millis() - t0 < 1200;) {
      sockaddr_in f = {};
      socklen_t fl = sizeof(f);
      int n = recvfrom(s, &buf[0], buf.size(), 0, (sockaddr *)&f, &fl);
      JsonDocument in;
      if (n <= 0) {
        delay(5);
        continue;
      }
      if (!gree_unwrap(buf.data(), (size_t)n, "", in) || strcmp(in["t"] | "", "dev")) continue;
      GreeCand c;
      c.mac = in["mac"] | (in["cid"] | "");
      c.name = in["name"] | "";
      char ip[16];
      inet_ntoa_r(f.sin_addr, ip, sizeof(ip));
      c.ip = ip;
      bool known = c.mac.empty() || v.size() >= 8;
      for (auto &x : v) known |= x.mac == c.mac;
      if (!known) v.push_back(c);
    }
  }
  close(s);
  return v;
}

// ---------------------------------------------------------------- Task
// Stapel im PSRAM: hier nie ins Flash schreiben (save() laeuft nur im Webserver)
void task(void *) {
  std::string key;
  uint32_t sel = 0, wait = 0, retry = 5000;
  int enc = 1, misses = 0;
  bool have_sel = false;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(wait));
    bool on;
    std::string mac, ip;
    {
      Lock l;
      on = s_on;
      mac = s_mac;
      ip = s_ip;
      if (!have_sel || sel != s_sel) {   // anderes Geraet gewaehlt
        have_sel = true;
        sel = s_sel;
        key.clear();
        misses = 0;
        retry = 5000;
      }
    }
    if (!on) {
      key.clear();
      wait = 3600000;   // bis zum Einschalten schlafen
      continue;
    }
    if (!net_connected()) {
      {
        Lock l;
        if (s_up) s_ver++;
        s_up = false;
        s_want = GreeCmd();
      }
      key.clear();
      set_status(tr("Kein WLAN"));
      wait = 3000;
      continue;
    }
    if (mac.empty()) {   // Geraet waehlen: suchen, bis eines angetippt ist
      std::vector<GreeCand> c = scan();
      Lock l;
      if (s_mac.empty()) {
        s_cands = c;
        s_ver++;
        wait = SCAN_MS;
      } else {
        wait = 0;
      }
      continue;
    }
    if (key.empty()) {   // verbinden: Schluessel holen, abwechselnd mit beiden Verschluesselungen
      if (ip.empty() || misses >= 2) {
        misses = 0;
        for (auto &c : scan())
          if (c.mac == mac) {
            Lock l;
            if (sel == s_sel) s_ip = ip = c.ip;
          }
      }
      JsonDocument in;
      for (int i = 0; i < 2 && key.empty() && !ip.empty(); i++) {
        if (ask(ip, gree_wrap(gree_bind_req(mac), mac, enc, ""), "", "bindok", in, 2)) {
          key = in["key"] | "";
          if (key.size() != 16) key.clear();
        }
        if (key.empty()) enc = 3 - enc;
      }
      if (key.empty()) {
        misses++;
        set_status(tr("nicht erreichbar – Klimaanlage im selben WLAN?"));
        wait = retry;
        retry = retry * 2 > RETRY_MAX_MS ? RETRY_MAX_MS : retry * 2;
        continue;
      }
      misses = 0;
    }
    GreeCmd c;
    {
      Lock l;
      if (sel != s_sel) {
        wait = 0;
        continue;
      }
      if (millis() - s_want_ms < CMD_MAX_AGE_MS) c = s_want;
      else if (!s_want.empty()) s_note_until = millis() + 15000;   // zu alt: verfaellt
      s_want = GreeCmd();
      s_sending = !c.empty();
    }
    if (!c.empty()) {
      JsonDocument in;
      bool ok = ask(ip, gree_wrap(gree_cmd_req(mac, c), mac, enc, key), key, "res", in, 2);
      Lock l;
      s_sending = false;
      if (sel == s_sel) {
        if (ok) ok = gree_apply(in, s_st);
        s_note_until = ok ? 0 : millis() + 15000;
        if (!ok) log_w("Gree: Befehl nicht bestaetigt");
        s_ver++;
      }
    }
    JsonDocument in;
    bool ok = ask(ip, gree_wrap(gree_status_req(mac), mac, enc, key), key, "dat", in, 2);
    Lock l;
    if (sel != s_sel) {
      wait = 0;
      continue;
    }
    if (ok && gree_apply(in, s_st)) {
      if (!s_up) log_w("Gree: verbunden (%s, Verschluesselung %d)", ip.c_str(), enc);
      s_up = true;
      s_rx_ms = millis();
      s_ver++;
      misses = 0;
      retry = 5000;
      set_status("");
      wait = POLL_MS;
    } else if (++misses >= 3) {   // weg: neu verbinden, dabei ggf. neue IP-Adresse suchen
      if (s_up) log_w("Gree: keine Antwort mehr");
      s_up = false;
      if (!s_want.empty()) {   // verfaellt, nicht nachholen
        s_want = GreeCmd();
        s_note_until = millis() + 15000;
      }
      s_ver++;
      key.clear();
      set_status(tr("nicht erreichbar – Klimaanlage im selben WLAN?"));
      wait = retry;
    } else {
      wait = 1000;
    }
    if (!s_want.empty()) wait = 0;   // waehrend der Abfrage kam ein neuer Befehl
  }
}

void start_task() {
  Lock l;
  if (s_task || net_mode() == NET_OFF) return;
  bool ok = false;
#if CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM
  ok = xTaskCreatePinnedToCoreWithCaps(task, "gree", 6144, nullptr, 2, &s_task, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS;
#endif
  if (!ok && xTaskCreatePinnedToCore(task, "gree", 6144, nullptr, 2, &s_task, 0) != pdPASS) {
    s_task = nullptr;
    log_w("Gree: Task nicht gestartet (Speicher)");
  }
}

bool want(const GreeCmd &c) {
  {
    Lock l;
    if (!s_on || s_mac.empty()) return false;
    if (!s_up) {   // nicht aufheben: sonst schaltet das Geraet, sobald es wieder da ist
      s_note_until = millis() + 15000;
      s_ver++;
      return false;
    }
    if (c.pow >= 0) s_want.pow = c.pow;
    if (c.mod >= 0) s_want.mod = c.mod;
    if (c.tem >= 0) s_want.tem = c.tem;
    if (c.fan >= 0) s_want.fan = c.fan;
    if (c.slp >= 0) s_want.slp = c.slp;
    if (c.lig >= 0) s_want.lig = c.lig;
    if (c.led >= 0) s_want.led = c.led;
    s_want_ms = millis();
    s_ver++;
  }
  wake();
  return true;
}

// ---------------------------------------------------------------- Klima-Kachel
const int MODE_N = 5, FAN_N = 5;
const char *MODES[MODE_N] = {"Kühlen", "Heizen", "Lüften", "Entfeuchten", "Auto"};
const uint8_t MODE_CODE[MODE_N] = {1, 4, 3, 2, 0};
const char *FANS[FAN_N] = {"Auto", "Niedrig", "Mittel", "Hoch", "Turbo"};
const uint8_t FAN_CODE[FAN_N] = {0, 1, 3, 5, GREE_TURBO};

uint8_t fan_index(const GreeState &s) {   // Zwischenstufen 2 und 4 (Geraete mit fuenf Stufen) zaehlen zur naechsthoeheren
  if (s.tur == 1) return 4;
  return s.fan <= 0 ? 0 : s.fan == 1 ? 1 : s.fan <= 3 ? 2 : 3;
}

bool gr_get(TrumaHeatInfo &o) {
  o = TrumaHeatInfo();
  o.key = GREE_KEY;
  o.source = "Gree";
  o.aircon = true;
  o.has_water = false;
  o.energy_style = HES_NONE;
  o.energy_writable = false;
  for (int i = 0; i < MODE_N; i++) o.mode_names[i] = MODES[i];
  o.mode_count = MODE_N;
  for (int i = 0; i < FAN_N; i++) o.fan_names[i] = FANS[i];
  o.fan_count = FAN_N;
  Lock l;
  if (!s_on || s_mac.empty()) return false;
  const GreeState &s = s_st;
  o.connected = s_up;
  o.has = s.has;
  o.heat_on = s.pow == 1;
  o.heat_mode = 255;
  for (int i = 0; i < MODE_N; i++)
    if (s.mod == MODE_CODE[i]) o.heat_mode = (uint8_t)i;
  if (s.tem >= 0) o.room_target = s.tem;
  float t;
  if (gree_room(s, t)) o.room_actual = t;
  o.fan = fan_index(s);
  o.running = s_up && s.pow == 1;
  o.busy = s_sending || !s_want.empty();
  o.age_s = s_rx_ms ? (int32_t)((millis() - s_rx_ms) / 1000) : -1;
  if (s_note_until && (int32_t)(millis() - s_note_until) < 0) o.status = tr("Befehl wurde nicht bestätigt");
  else if (s_up && s.has) o.status = "OK";
  else o.status = s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
  return true;
}
void gr_set_heat(bool on, float t, uint8_t mode) {
  GreeCmd c;
  c.pow = on ? 1 : 0;
  if (on) {
    if (mode < MODE_N) c.mod = MODE_CODE[mode];
  }
  int tem = isnan(t) ? -1 : (int)lroundf(t < 16 ? 16 : t > 30 ? 30 : t);
  {
    Lock l;
    if (on || tem != s_st.tem) c.tem = tem;   // auch ausgeschaltet laesst sich die Solltemperatur vorwaehlen
  }
  want(c);
}
void gr_set_fan(uint8_t idx) {
  if (idx >= FAN_N) return;
  GreeCmd c;
  c.fan = FAN_CODE[idx];
  want(c);
}
uint32_t gr_version() { return s_ver; }
const HeatExt GR_EXT = {GREE_KEY, "Gree", "WLAN", gr_get, gr_version, gr_set_heat, nullptr, nullptr, nullptr, gr_set_fan};

// ---------------------------------------------------------------- Schlafmodus und Licht als Schalter (pt_ext.h)
std::vector<SatPoint> gr_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_on || s_mac.empty()) return r;
  const char *names[3] = {tr("Schlafmodus"), tr("Licht"), tr("LED-Licht")};
  const int val[3] = {s_st.slp, s_st.lig, s_st.led};
  for (uint8_t i = 0; i < 3; i++) {
    if (s_st.has && val[i] < 0) continue;   // kennt das Geraet nicht
    SatPoint p;
    p.kind = SP_SWITCH;
    p.idx = i + 1;
    p.id = sat_point_id(SP_SWITCH, p.idx);
    p.name = names[i];
    p.cls = SC_BINARY;
    p.ok = s_up && s_st.has;
    p.on = val[i] == 1;
    p.value = p.on ? 1 : 0;
    p.age_s = s_rx_ms ? (int32_t)((millis() - s_rx_ms) / 1000) : -1;
    if (!p.ok) p.status = tr(TXT_SAT_OFFLINE);
    r.push_back(p);
  }
  return r;
}
bool gr_switch(uint8_t idx, bool on, std::string *err) {
  GreeCmd c;
  if (idx == 1) c.slp = on;
  else if (idx == 2) c.lig = on;
  else if (idx == 3) c.led = on;
  else return false;
  if (want(c)) return true;
  if (err) *err = tr("Die Klimaanlage ist gerade nicht verbunden.");
  return false;
}
const PtExt GR_PT = {"Gree", "Gree (WLAN)", gr_points, gr_version, gr_switch};

void reset_state() {   // Lock haelt der Aufrufer
  s_sel++;
  s_st = GreeState();
  s_up = false;
  s_rx_ms = 0;
  s_want = GreeCmd();
  s_sending = false;
  s_note_until = 0;
  s_status.clear();
  s_cands.clear();
  s_ver++;
}

}   // namespace

// ---------------------------------------------------------------- oeffentlich
void gree_begin() {
  Preferences p;
  if (p.begin("gree", true)) {
    s_on = p.getBool("on", false);
    s_mac = p.getString("mac", "").c_str();
    s_ip = p.getString("ip", "").c_str();
    p.end();
  }
  heat_ext_add(&GR_EXT);
  pt_ext_add(&GR_PT);
  if (s_on) start_task();
}
bool gree_on() { Lock l; return s_on; }
std::string gree_mac() { Lock l; return s_mac; }
std::string gree_ip() { Lock l; return s_ip; }
std::string gree_status() {
  Lock l;
  if (!s_on) return "";
  if (s_mac.empty()) return s_status.empty() ? std::string(tr("Suche Klimaanlagen im WLAN …")) : s_status;
  if (s_up && s_st.has) return tr("Verbunden");
  return s_status.empty() ? std::string(tr("Verbinde …")) : s_status;
}
std::vector<GreeCand> gree_candidates() { Lock l; return s_cands; }
void gree_set_on(bool on) {
  {
    Lock l;
    if (s_on == on) return;
    s_on = on;
    reset_state();
  }
  save();
  if (on) start_task();
  wake();
}
bool gree_pick(const std::string &mac, const std::string &ip) {
  in_addr a;
  if (mac.size() < 8 || mac.size() > 32 || mac.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos ||
      !inet_aton(ip.c_str(), &a))
    return false;
  {
    Lock l;
    s_mac = mac;
    s_ip = ip;
    reset_state();
  }
  save();
  wake();
  return true;
}
void gree_forget() {
  {
    Lock l;
    s_mac.clear();
    s_ip.clear();
    reset_state();
  }
  save();
  wake();
}
#endif
