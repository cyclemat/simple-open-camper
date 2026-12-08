// C6-Vorfilter (nur P4, Beta) – siehe c6_filter.h
#include "c6_filter.h"
#if WITH_C6_FILTER
#include <Arduino.h>
#include <string.h>
#include <stdio.h>
#include <atomic>
#include "host/ble_hs.h"   // ble_hs_synced

// ble_hs_hci_send_vs_cmd steckt in den fertigen P4-Bibliotheken nicht (BLE_HCI_VS aus). Darum die exportierte interne
// Funktion des NimBLE-Hosts (ble_hs_hci_priv.h, in libbt.a vorhanden): sendet und wartet auf Command Complete.
// Achtung NimBLE: Erfolg mit falscher Antwortlaenge oder keine Antwort -> Host-Reset. Deshalb nur Befehle senden, deren
// Antwortlaenge die erkannte Protokollversion garantiert. Die Original-Firmware beantwortet unbekannte Vendor-Befehle
// mit Status 0x01 ("Unknown HCI Command") -> rc != 0 ohne Reset.
extern "C" int ble_hs_hci_cmd_tx(uint16_t opcode, const void *cmd, uint8_t cmd_len, void *rsp, uint8_t rsp_len);

static const uint16_t OCF_MODE = 0xE0, OCF_CLEAR = 0xE1, OCF_ADD = 0xE2, OCF_HEAP = 0xE4, OCF_PING = 0xE5;
static const size_t PER_CMD = 40;                    // 40 * 6 = 240 Byte je Befehl (HCI-Parameter hoechstens 255)
static const uint32_t REFRESH_MS = 10 * 60 * 1000;   // Liste zur Sicherheit neu setzen (falls der C6 neu gestartet ist)
static const uint32_t RETRY_MS = 60 * 1000;          // nach einem Fehler so lange nicht erneut versuchen

static std::atomic<int8_t> s_state{-1};    // -1 noch nicht gefragt, 0 Original-Firmware, 1 Filter-Firmware
static std::atomic<uint8_t> s_ver{0};
static std::atomic<bool> s_on{false};      // C6 filtert
static std::atomic<uint16_t> s_n{0};       // Adressen in der Liste
static std::atomic<bool> s_user_off{false};
static std::atomic<uint32_t> s_errors{0};
static uint32_t s_hash = 0, s_sent_ms = 0, s_err_ms = 0;   // nur im Bluetooth-Task

static uint32_t fnv(const uint8_t *p, size_t n) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
  return h | 1;   // 0 = "keine Liste"
}

static int vs(uint16_t ocf, const void *buf, uint8_t len, void *rsp = nullptr, uint8_t rsp_len = 0) {
  return ble_hs_hci_cmd_tx((uint16_t)((0x3F << 10) | ocf), buf, len, rsp, rsp_len);   // OGF 0x3F = Vendor
}

void c6f_probe() {
  if (s_state.load() >= 0 || !ble_hs_synced()) return;
  uint8_t r[4] = {0};
  int rc = vs(OCF_PING, nullptr, 0, r, sizeof(r));
  if (rc == 0 && r[0] == 'S' && r[1] == 'O' && r[2] == 'C') {
    s_ver = r[3];
    uint8_t m = 0;
    vs(OCF_MODE, &m, 1);   // definierter Anfang: alles durch
    s_state = 1;
    log_i("Funkchip: SOC-Filter-Firmware erkannt (Version %u) – Bluetooth-Vorfilter im C6 verfuegbar", (unsigned)r[3]);
  } else {
    // Original-Firmware antwortet mit "unbekannter Befehl" -> wie bisher, ohne Vorfilter
    s_state = 0;
    log_i("Funkchip: Original-Firmware (kein Bluetooth-Vorfilter, Antwort %d)", rc);
  }
}

bool c6f_present() { return s_state.load() == 1; }
bool c6f_active() { return s_on.load(); }
size_t c6f_count() { return s_n.load(); }
void c6f_set_user_off(bool off) { s_user_off = off; }
bool c6f_user_off() { return s_user_off.load(); }

bool c6f_sync(bool on, const uint8_t *macs, size_t n) {
  if (s_state.load() != 1) return false;
  if (s_user_off.load() || !macs || n == 0 || n > C6F_MAX) on = false;
  if (!on) n = 0;
  uint32_t h = on ? fnv(macs, n * 6) : 0;
  uint32_t now = millis();
  bool refresh = s_on.load() && now - s_sent_ms > REFRESH_MS;
  if (on == s_on.load() && h == s_hash && !refresh) return false;
  if (s_err_ms && now - s_err_ms < RETRY_MS && on) return false;   // nach Fehler kurz Ruhe
  uint8_t m = 0;
  int rc = vs(OCF_MODE, &m, 1);   // erst alles durch: waehrend die Liste neu entsteht, geht nichts verloren
  if (rc == 0 && on) {
    rc = vs(OCF_CLEAR, nullptr, 0);
    for (size_t i = 0; rc == 0 && i < n; i += PER_CMD) {
      size_t k = n - i < PER_CMD ? n - i : PER_CMD;
      rc = vs(OCF_ADD, macs + i * 6, (uint8_t)(k * 6));
    }
    if (rc == 0) {
      m = 1;
      rc = vs(OCF_MODE, &m, 1);
    }
    if (rc != 0) {
      m = 0;
      vs(OCF_MODE, &m, 1);   // Fehler: lieber alles durchlassen
    }
  }
  s_sent_ms = now;
  if (rc != 0) {
    s_errors++;
    s_err_ms = now | 1;
    s_on = false;
    s_n = 0;
    s_hash = 0;
    log_w("C6-Vorfilter: Befehl fehlgeschlagen (%d) – lasse alles durch", rc);
    return true;
  }
  s_err_ms = 0;
  if (on && (!s_on.load() || s_n.load() != n)) log_i("C6-Vorfilter: filtert nach %u Geraeten", (unsigned)n);
  else if (!on && s_on.load()) log_i("C6-Vorfilter: alles durch (Suche, Kopplung oder Whitelist im Controller)");
  s_on = on;
  s_n = (uint16_t)n;
  s_hash = h;
  return true;
}

bool c6f_heap(uint32_t &free_b, uint32_t &largest) {
  // Erst ab Protokollversion 2 kommt der Speicher in der Antwort (8 Byte); Version 1 meldete ihn anders -> falsche
  // Laenge haette einen Host-Reset ausgeloest
  if (s_state.load() != 1 || s_ver.load() < 2) return false;
  uint8_t r[8];
  if (vs(OCF_HEAP, nullptr, 0, r, sizeof(r)) != 0) return false;
  memcpy(&free_b, r, 4);
  memcpy(&largest, r + 4, 4);
  return true;
}

std::string c6f_status() {
  int st = s_state.load();
  if (st < 0) return "C6-Vorfilter: noch nicht geprueft (Bluetooth nicht gestartet)";
  if (st == 0) return "C6-Vorfilter: Original-Firmware im Funkchip, kein Vorfilter";
  char b[160];
  if (s_on.load())
    snprintf(b, sizeof(b), "C6-Vorfilter: Filter-Firmware v%u, filtert nach %u Geraeten%s", (unsigned)s_ver.load(),
             (unsigned)s_n.load(), s_errors.load() ? " (es gab Fehler)" : "");
  else
    snprintf(b, sizeof(b), "C6-Vorfilter: Filter-Firmware v%u, laesst alles durch%s%s", (unsigned)s_ver.load(),
             s_user_off.load() ? " (per Befehl aus)" : "", s_errors.load() ? " (es gab Fehler)" : "");
  return b;
}

void c6f_info_json(std::string &out) {
  int st = s_state.load();
  char b[96];
  snprintf(b, sizeof(b), "{\"fw\":\"%s\",\"ver\":%u,\"on\":%s,\"n\":%u}", st < 0 ? "" : st == 0 ? "orig" : "soc",
           (unsigned)s_ver.load(), s_on.load() ? "true" : "false", (unsigned)s_n.load());
  out += b;
}
#endif
