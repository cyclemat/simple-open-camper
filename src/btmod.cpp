// Externes BT-Modul am Panel (Beta) – Beschreibung in btmod.h
#include <algorithm>
#include <atomic>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "btmod.h"
#if WITH_BTMOD_PANEL
#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
// Der Konstruktor aus einem Scan-Ereignis ist privat (nur NimBLEScan darf ihn nutzen). Die Pakete des Moduls sollen
// genau wie Pakete vom eigenen Funkchip ausgewertet werden – deshalb nur in dieser Datei geoeffnet.
#define private public
#include "NimBLEAdvertisedDevice.h"
#undef private
#include "rs485.h"

namespace {
QueueHandle_t s_q = nullptr;
SemaphoreHandle_t s_mtx = nullptr;
std::string s_sat;                 // Kennung des Moduls
std::atomic<uint32_t> s_seen_ms{0};
std::atomic<uint32_t> s_in{0}, s_lost{0};
uint32_t s_want_hash = 0, s_sent_hash = 1, s_sent_ms = 0;
uint8_t s_want_mode = 0;
size_t s_want_n = 0;
std::string s_info;                // letzte Info-Zeile (Diagnose)
const uint32_t REFRESH_MS = 60000;

struct Lk {
  Lk() { xSemaphoreTake(s_mtx, portMAX_DELAY); }
  ~Lk() { xSemaphoreGive(s_mtx); }
};

void bm_init() {
  if (s_mtx) return;
  s_mtx = xSemaphoreCreateMutex();
  s_q = xQueueCreate(64, sizeof(BtAdv));
}

int unhex(const char *s, uint8_t *out, int max) {
  auto v = [](char c) {
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
  };
  int n = 0;
  while (s[0] && s[1] && n < max) {
    int h = v(s[0]), l = v(s[1]);
    if (h < 0 || l < 0) break;
    out[n++] = (uint8_t)(h << 4 | l);
    s += 2;
  }
  return n;
}

uint32_t fnv(const uint8_t *p, size_t n, uint32_t h = 2166136261u) {
  for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
  return h;
}
}   // namespace

bool btmod_rx(const std::string &sat, JsonObjectConst d) {
  if (!(d["btmod"] | 0)) return false;
  bm_init();
  s_seen_ms = millis() | 1;
  {
    Lk l;
    if (s_sat != sat) {
      log_i("BT-Modul am Kabel: %s", sat.c_str());
      s_sat = sat;
      s_sent_hash = s_want_hash + 1;   // Auftrag sofort neu schicken
    }
    if (d["type"] == "info") serializeJson(d["d"], s_info);
  }
  if (d["adv"].is<JsonArrayConst>()) {
    for (JsonArrayConst e : d["adv"].as<JsonArrayConst>()) {
      BtAdv a = {};
      if (unhex(e[0] | "", a.a, 6) != 6) continue;
      a.atype = e[1] | 0;
      a.etype = e[2] | 0;
      a.rssi = (int8_t)(int)(e[3] | -127);
      a.len = (uint8_t)unhex(e[4] | "", a.data, sizeof(a.data));
      s_in++;
      if (xQueueSend(s_q, &a, 0) != pdTRUE) s_lost++;
    }
    return true;
  }
  if (d["log"].is<JsonArrayConst>()) {
    for (JsonVariantConst x : d["log"].as<JsonArrayConst>()) log_i("BT-Modul: %s", x.as<const char *>());
    return true;
  }
  // Info: nur hier (das Modul ist kein Satellit mit Geraeten); nur "Ende" geht den normalen Weg (Abfrage fertig)
  return !(d["end"] | 0);
}

std::string btmod_id() {
  if (!s_mtx) return "";
  Lk l;
  return s_sat;
}

std::string btmod_info() {
  if (!s_mtx) return "";
  Lk l;
  return s_info;
}

uint32_t btmod_packets() { return s_in.load(); }

bool btmod_online() {
  uint32_t t = s_seen_ms;
  return t && millis() - t < 15000;
}

bool btmod_pop(BtAdv &a) { return s_q && xQueueReceive(s_q, &a, 0) == pdTRUE; }

NimBLEAdvertisedDevice *btmod_make_dev(const BtAdv &a) {
  ble_gap_event ev;
  memset(&ev, 0, sizeof(ev));
#if MYNEWT_VAL(BLE_EXT_ADV)
  ev.type = BLE_GAP_EVENT_EXT_DISC;
  ev.ext_disc.props = BLE_HCI_ADV_LEGACY_MASK;
  ev.ext_disc.legacy_event_type = a.etype;
  ev.ext_disc.addr.type = a.atype;
  memcpy(ev.ext_disc.addr.val, a.a, 6);
  ev.ext_disc.rssi = a.rssi;
  ev.ext_disc.length_data = a.len;
  ev.ext_disc.data = a.data;
#else
  ev.type = BLE_GAP_EVENT_DISC;
  ev.disc.event_type = a.etype;
  ev.disc.addr.type = a.atype;
  memcpy(ev.disc.addr.val, a.a, 6);
  ev.disc.rssi = a.rssi;
  ev.disc.length_data = a.len;
  ev.disc.data = a.data;
#endif
  return new NimBLEAdvertisedDevice(&ev, a.etype);
}

void btmod_want(uint8_t mode, const uint8_t *macs, size_t n) {
  bm_init();
  uint32_t h = fnv(macs ? macs : (const uint8_t *)"", macs ? n * 6 : 0, 2166136261u ^ mode);
  std::string sat;
  {
    Lk l;
    s_want_hash = h;
    s_want_mode = mode;
    s_want_n = macs ? n : 0;
    if (s_sat.empty() || (h == s_sent_hash && millis() - s_sent_ms < REFRESH_MS)) return;
    sat = s_sat;
  }
  std::string j = "{\"bt\":{\"m\":" + std::to_string(mode) + ",\"f\":\"";
  static const char H[] = "0123456789abcdef";
  for (size_t i = 0; macs && i < n * 6; i++) {
    j += H[macs[i] >> 4];
    j += H[macs[i] & 15];
  }
  j += "\"}}";
  if (rs485_sat_cmd(sat, j)) {
    Lk l;
    s_sent_hash = h;
    s_sent_ms = millis();
  }
}

void btmod_debug(int lvl) {
  bm_init();
  std::string sat;
  {
    Lk l;
    sat = s_sat;
  }
  if (sat.empty()) {
    log_printf("BT-Modul: keins gefunden\n");
    return;
  }
  bool ok = rs485_sat_cmd(sat, "{\"debug\":" + std::to_string(lvl < 0 ? 0 : lvl > 2 ? 2 : lvl) + "}");
  log_printf("BT-Modul %s: Diagnose %d %s\n", sat.c_str(), lvl, ok ? "geschickt" : "nicht geschickt (nicht verbunden?)");
}

std::string btmod_status() {
  bm_init();
  Lk l;
  if (s_sat.empty()) return "BT-Modul: keins gefunden";
  char b[200];
  snprintf(b, sizeof(b), "BT-Modul %s: %s, Auftrag Suche %u mit %u Adressen, Pakete %u (verworfen %u), Info ",
           s_sat.c_str(), btmod_online() ? "verbunden" : "nicht verbunden", (unsigned)s_want_mode, (unsigned)s_want_n,
           (unsigned)s_in.load(), (unsigned)s_lost.load());
  return std::string(b) + s_info;
}
#endif   // WITH_BTMOD_PANEL
