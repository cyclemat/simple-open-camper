// Externes BT-Modul als Funkteil des Panels (Beta, Stufe 2) – Beschreibung in btmod.h.
//
// Der Bluetooth-Stack des Panels (NimBLE-Host) gibt jedes Funkkommando ueber vier Funktionen an den Funkteil weiter
// (ble_transport_ll_init/deinit, ble_transport_to_ll_cmd_impl/acl_impl – beim P4 in esp-hosted fuer den C6, beim S3 an
// den eingebauten Controller). Der Linker leitet sie hierher um (-Wl,--wrap=..., platformio.ini). Ist das BT-Modul
// eingeschaltet (Einstellung btm_on, wirkt nach Neustart), gehen die Pakete als HCI (H4) ueber eine normale
// UART-Leitung an das Modul, sonst unveraendert an den eigenen Funkteil. Damit laufen Suche UND Verbindungen (Akkus,
// Truma, Hymer, …) ueber das Modul, ohne dass eine Geraete-Auswertung etwas davon merkt.
// Panels mit eingebautem Controller (S3, BTMOD_HCI_CTRL): der Controller wird dann gar nicht gestartet und sein
// Speicher freigegeben (esp_bt_controller_* und esp_nimble_hci_* ebenfalls umgeleitet).
//
// Empfangsteil nach dem Beispiel bleprph_host_only_uart/mcu_host/main/uart_driver.c aus espressif/esp-hosted-mcu
// (SPDX-License-Identifier: Unlicense OR CC0-1.0), angepasst: Schnittstelle/Pins zur Laufzeit, Zaehler, kein assert.
#include "btmod.h"
#if WITH_BTMOD_HCI
#include <Arduino.h>
#include <ArduinoJson.h>
#include <atomic>
#include <string>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/ble_hs_mbuf.h"
#include "mbedtls/base64.h"
#include "mbedtls/md5.h"
#include "nimble/hci_common.h"
#include "nimble/transport.h"
#include "i18n/i18n.h"
#include "rs485.h"
#include "sat_proto.h"   // sat_line_seal/sat_line_open (gleicher Zeilenrahmen wie der Kabel-Updater)
#include "settings.h"
#include "zb_direct.h"   // ZBD_RX/ZBD_TX: Pins des H2-Steckplatzes
#if defined(BTMOD_HCI_CTRL)
#include "esp_bt.h"
#endif

extern "C" {
void __real_ble_transport_ll_init(void);
void __real_ble_transport_ll_deinit(void);
int __real_ble_transport_to_ll_cmd_impl(void *buf);
int __real_ble_transport_to_ll_acl_impl(struct os_mbuf *om);
}

namespace {
const uint8_t H4_CMD = 0x01, H4_ACL = 0x02, H4_EVT = 0x04;
const int EVT_HDR = 2;
const int H4_BUF = 1026;
const int ACL_MAX = H4_BUF - 1 - BLE_HCI_DATA_HDR_SZ;
// Mit eingebautem Controller (S3) haelt der Host vor jedem Befehl ein Byte fuer den H4-Typ frei (ble_hs_hci_cmd.c)
#if defined(CONFIG_BT_CONTROLLER_ENABLED) && CONFIG_BT_CONTROLLER_ENABLED && \
    !(defined(SOC_ESP_NIMBLE_CONTROLLER) && SOC_ESP_NIMBLE_CONTROLLER)
const int CMD_OFS = 1;
#else
const int CMD_OFS = 0;
#endif

bool s_on = false;        // Modul ist der Funkteil (seit dem Start)
bool s_failed = false;    // Start nicht moeglich (Pins/Schnittstelle) – Grund in s_err
std::string s_err;
int s_uart = -1;
int8_t s_rx = -1, s_tx = -1;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;
std::atomic<uint32_t> s_rx_bytes{0}, s_rx_pk{0}, s_tx_pk{0}, s_sync_lost{0}, s_drop{0}, s_last_ms{0};
uint32_t s_open_ms = 0, s_kick_ms = 0, s_kicks = 0;

// Firmware des Moduls: eigener Hersteller-Befehl 0xFFE0 (OGF 0x3F), den das Modul ab 0.2.43 selbst beantwortet
// (Command Complete, Status 0, danach der Text). Aeltere Module reichen ihn an ihren Controller weiter, der ihn mit
// einem Fehler ablehnt. Beides wird hier abgefangen und nie an den Host gegeben (der hat den Befehl nicht geschickt).
const uint8_t FW_OP_LO = 0xE0, FW_OP_HI = 0xFF;
const uint8_t FW_UPD_LO = 0xE1;   // 0xFFE1 = "in den Kabel-Updater wechseln" (Firmware-Update des Moduls)
char s_fw[40] = "";
volatile uint8_t s_fw_st = 0;   // 0 unbekannt, 1 Version da, 2 altes Modul (kennt die Abfrage nicht)
uint32_t s_fw_ask = 0;
uint8_t s_fw_tries = 0;

// Waehrend eines Modul-Firmware-Updates: HCI pausiert (rx_task gestoppt, Host-Befehle verworfen), die Leitung gehoert
// dem "fw"-Protokoll (btmod_hci_fw_update). Danach wird der Funkteil neu abgeglichen.
volatile bool s_updating = false;

void fw_ask() {
  if (s_fw_st || s_fw_tries >= 5 || !ble_hs_synced()) return;
  uint32_t now = millis();
  if (s_fw_ask && now - s_fw_ask < 10000) return;
  s_fw_ask = now | 1;
  s_fw_tries++;
  static const uint8_t q[] = {0x01, FW_OP_LO, FW_OP_HI, 0x00};
  uart_write_bytes((uart_port_t)s_uart, q, sizeof q);
}

bool fw_reply(const uint8_t *d, uint32_t n) {   // d = H4-Ereignis
  if (d[1] == 0x0E && n >= 7 && d[4] == FW_OP_LO && d[5] == FW_OP_HI) {   // Command Complete
    if (d[6] == 0) {
      uint32_t l = n - 7 < sizeof(s_fw) - 1 ? n - 7 : sizeof(s_fw) - 1;
      memcpy(s_fw, d + 7, l);
      s_fw[l] = 0;
      s_fw_st = 1;
      log_i("BT-Modul: Firmware %s", s_fw);
    } else {
      s_fw_st = 2;
    }
    return true;
  }
  if (d[1] == 0x0F && n >= 7 && d[5] == FW_OP_LO && d[6] == FW_OP_HI) {   // Command Status (abgelehnt)
    s_fw_st = 2;
    return true;
  }
  return false;
}

// Funkmodul H2 mit beiden Programmen (ab 1.1.0): laeuft es noch als Zigbee-Modul, antwortet es nicht auf HCI. Dann
// mit dessen Baudrate (115200) den JSON-Befehl zum Umschalten schicken – das Modul startet als Bluetooth-Funkteil neu
// und meldet sich mit einem Hardware-Error-Event, der Host gleicht neu ab. Nur auf den Pins des H2-Steckplatzes.
void kick_h2() {
  if (s_rx != ZBD_RX || s_tx != ZBD_TX || ble_hs_synced()) return;
  uint32_t now = millis();
  if (!s_open_ms || now - s_open_ms < 6000 || (s_kick_ms && now - s_kick_ms < 20000)) return;
  if (s_last_ms && now - s_last_ms < 20000) return;   // Modul spricht HCI (nur der Host gleicht gerade neu ab)
  s_kick_ms = now;
  s_kicks++;
  static const char cmd[] = "\n{\"c\":\"mode\",\"m\":\"bt\"}\n";
  uart_wait_tx_done((uart_port_t)s_uart, pdMS_TO_TICKS(100));
  uart_set_baudrate((uart_port_t)s_uart, 115200);   // ZB_LINK_BAUD der Zigbee-Firmware
  uart_write_bytes((uart_port_t)s_uart, cmd, sizeof cmd - 1);
  uart_wait_tx_done((uart_port_t)s_uart, pdMS_TO_TICKS(100));
  uart_set_baudrate((uart_port_t)s_uart, BTMOD_HCI_BAUD);
  uart_flush_input((uart_port_t)s_uart);
  log_i("BT-Modul: H2 antwortet nicht – Umschaltbefehl an die Zigbee-Firmware gesendet");
}

void to_host(uint8_t *data, uint32_t len) {
  s_rx_pk++;
  s_last_ms = millis() | 1;
  if (data[0] == H4_EVT) {
    int totlen = EVT_HDR + data[2];
    if (totlen > MYNEWT_VAL(BLE_TRANSPORT_EVT_SIZE)) {   // zu gross fuer die Puffer des Hosts (wie beim C6)
      s_drop++;
      return;
    }
    bool adv = data[1] == BLE_HCI_EVCODE_LE_META &&
               (data[3] == BLE_HCI_LE_SUBEV_ADV_RPT || data[3] == BLE_HCI_LE_SUBEV_EXT_ADV_RPT);
    uint8_t *ev = (uint8_t *)ble_transport_alloc_evt(adv ? 1 : 0);   // Werbepakete nur aus dem Verwerfbar-Pool
    if (!ev) {
      s_drop++;
      return;
    }
    memcpy(ev, &data[1], totlen);
    ble_transport_to_hs_evt(ev);
  } else {
    struct os_mbuf *m = ble_transport_alloc_acl_from_ll();
    if (!m) {
      s_drop++;
      return;
    }
    if (os_mbuf_append(m, &data[1], len - 1) != 0) {
      os_mbuf_free_chain(m);
      s_drop++;
      return;
    }
    ble_transport_to_hs_acl(m);
  }
}

// H4 hat keinen Rahmen: nach einem kaputten Typ/einer kaputten Laenge ist nichts im Puffer mehr verlaesslich ->
// verwerfen, der Host setzt den Funkteil zurueck (vor dem ersten Abgleich wiederholt NimBLE das Reset selbst)
void sync_lost() {
  uart_flush_input((uart_port_t)s_uart);
  s_sync_lost++;
  if (ble_hs_synced()) ble_hs_sched_reset(BLE_HS_ECONTROLLER);
}

void rx_task(void *) {
  static uint8_t buf[H4_BUF];
  uint32_t want = 1, have = 0;
  uint8_t st = 0;   // 0 Typ, 1 Kopf, 2 Daten
  while (!s_stop) {
    fw_ask();
    int n = uart_read_bytes((uart_port_t)s_uart, &buf[have], want, pdMS_TO_TICKS(100));
    if (n <= 0) {
      kick_h2();
      if (have) {   // der Mini sendet ein Paket am Stueck – haengt es, fehlen Bytes
        sync_lost();
        st = 0;
        want = 1;
        have = 0;
      }
      continue;
    }
    s_rx_bytes += n;
    have += n;
    want -= n;
    if (want) continue;
    if (st == 0) {
      if (buf[0] == H4_ACL) want = BLE_HCI_DATA_HDR_SZ;
      else if (buf[0] == H4_EVT) want = EVT_HDR;
      else {
        sync_lost();
        want = 1;
        have = 0;
        continue;
      }
      st = 1;
      continue;
    }
    if (st == 1) {
      if (buf[0] == H4_ACL) {
        want = buf[3] | (buf[4] << 8);
        if ((int)want > ACL_MAX || want > MYNEWT_VAL(BLE_TRANSPORT_ACL_SIZE)) {
          sync_lost();
          st = 0;
          want = 1;
          have = 0;
          continue;
        }
      } else {
        want = buf[2];
      }
      st = 2;
      if (want) continue;
    }
    if (!(buf[0] == H4_EVT && fw_reply(buf, have))) to_host(buf, have);
    st = 0;
    want = 1;
    have = 0;
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void send(const uint8_t *p, size_t n) {
  while (n) {
    int w = uart_write_bytes((uart_port_t)s_uart, p, n);
    if (w <= 0) return;
    n -= w;
    p += w;
  }
  s_tx_pk++;
}

void hci_open() {
  uart_flush_input((uart_port_t)s_uart);   // Abgleich: der Host hat noch kein Reset geschickt, nichts davor zaehlt
  s_stop = false;
  s_open_ms = millis() | 1;
  s_fw_st = 0;
  s_fw_ask = 0;
  s_fw_tries = 0;
  if (!s_task) xTaskCreatePinnedToCore(rx_task, "btmodhci", 4096, nullptr, 19, &s_task, 0);
}

void hci_close() {
  s_stop = true;
  for (int i = 0; i < 5 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(100));
}

// ---------------------------------------------------------------- Firmware-Update des Moduls ("fw"-Protokoll)
// Eine Zeile (bis '\n') von der UART lesen; Rueckgabe = Laenge ohne '\n', -1 bei Zeitueberschreitung.
int upd_read_line(char *buf, int max, uint32_t timeout_ms) {
  uint32_t start = millis();
  int len = 0;
  bool skip = false;
  while (millis() - start < timeout_ms) {
    uint8_t c;
    if (uart_read_bytes((uart_port_t)s_uart, &c, 1, pdMS_TO_TICKS(20)) <= 0) continue;
    if (c == '\n') {
      if (skip || len == 0) {
        len = 0;
        skip = false;
        continue;
      }
      return len;
    }
    if (len < max - 1) buf[len++] = (char)c;
    else skip = true;
  }
  return -1;
}
void upd_send_line(const JsonDocument &d) {
  std::string j;
  serializeJson(d, j);
  std::string s = sat_line_seal(j);
  uart_write_bytes((uart_port_t)s_uart, s.data(), s.size());
  uart_wait_tx_done((uart_port_t)s_uart, pdMS_TO_TICKS(300));
}
// Zeile senden und auf {"sat":<to>,"fw":{...}} warten (andere Zeilen verwerfen).
bool upd_txn(const std::string &to, const JsonDocument &req, JsonDocument &resp, uint32_t wait_ms, char *line, int lmax) {
  upd_send_line(req);
  uint32_t start = millis();
  while (millis() - start < wait_ms) {
    int n = upd_read_line(line, lmax, wait_ms - (millis() - start));
    if (n <= 0) continue;
    size_t ln = n;
    if (!sat_line_open(line, ln)) continue;
    resp.clear();
    if (deserializeJson(resp, line, ln)) continue;
    std::string from = resp["sat"] | "";
    if (from == to && resp["fw"].is<JsonObjectConst>()) return true;
  }
  return false;
}
// Kennung des Updaters ermitteln (Rundruf {"who":1} -> der Updater meldet sich mit "type":"info").
std::string upd_discover(char *line, int lmax) {
  for (int t = 0; t < 8; t++) {
    uart_flush_input((uart_port_t)s_uart);
    JsonDocument q;
    q["who"] = 1;
    upd_send_line(q);
    uint32_t start = millis();
    while (millis() - start < 1500) {
      int n = upd_read_line(line, lmax, 1500 - (millis() - start));
      if (n <= 0) continue;
      size_t ln = n;
      if (!sat_line_open(line, ln)) continue;
      JsonDocument d;
      if (deserializeJson(d, line, ln)) continue;
      std::string sat = d["sat"] | "";
      if (!sat.empty() && (d["type"] == "info" || (d["d"]["upd"] | 0))) return sat;
    }
  }
  return "";
}
// Das "fw"-Protokoll fahren (begin/data/end) – der Updater schreibt app0 und startet neu.
std::string upd_run(const uint8_t *img, size_t size, void (*progress)(size_t, size_t)) {
  const int LMAX = SAT_RS485_LINE_MAX + 1;
  char *line = (char *)malloc(LMAX);
  if (!line) return tr("kein Speicher");
  std::string id = upd_discover(line, LMAX);
  if (id.empty()) {
    free(line);
    return tr("Modul meldet sich nicht im Updater");
  }
  char md5[33];
  uint8_t h[16];
  mbedtls_md5(img, size, h);
  for (int i = 0; i < 16; i++) snprintf(md5 + i * 2, 3, "%02x", h[i]);
  JsonDocument q, r;
  q["to"] = id;
  {
    JsonObject f = q["fw"].to<JsonObject>();
    f["op"] = "begin";
    f["size"] = (uint32_t)size;
    f["md5"] = md5;
    f["tag"] = "satbt:esp32c3";   // Modul ist ein ESP32-C3 Super Mini
  }
  if (!upd_txn(id, q, r, 5000, line, LMAX)) {
    free(line);
    return tr("Updater antwortet nicht");
  }
  if (!(r["fw"]["ok"] | false)) {
    std::string e = r["fw"]["err"] | "abgelehnt";
    free(line);
    return e;
  }
  char *b64 = (char *)malloc(1024);
  if (!b64) {
    free(line);
    return tr("kein Speicher");
  }
  size_t off = 0, shown = 0;
  const size_t CHUNK = 512;
  uint8_t tries = 0;
  while (off < size) {
    size_t n = size - off < CHUNK ? size - off : CHUNK, olen = 0;
    mbedtls_base64_encode((unsigned char *)b64, 1024, &olen, img + off, n);
    b64[olen] = 0;
    q.clear();
    q["to"] = id;
    {
      JsonObject f = q["fw"].to<JsonObject>();
      f["op"] = "data";
      f["off"] = (uint32_t)off;
      f["d"] = (const char *)b64;
    }
    if (!upd_txn(id, q, r, 3000, line, LMAX)) {
      if (++tries >= 8) {
        free(b64);
        free(line);
        return tr("Verbindung zum Modul abgerissen");
      }
      continue;
    }
    if (!(r["fw"]["ok"] | false)) {
      std::string e = r["fw"]["err"] | "abgelehnt";
      free(b64);
      free(line);
      return e;
    }
    tries = 0;
    size_t at = r["fw"]["off"] | (uint32_t)0;
    off = at < size ? at : size;
    if (progress && (off - shown >= size / 50 || off == size)) {
      shown = off;
      progress(off, size);
    }
  }
  free(b64);
  q.clear();
  q["to"] = id;
  q["fw"]["op"] = "end";
  bool ok = upd_txn(id, q, r, 20000, line, LMAX) && (r["fw"]["ok"] | false);
  std::string e;
  if (!ok) {
    const char *err = r["fw"]["err"] | "";
    e = *err ? err : tr("Prüfung fehlgeschlagen");
  }
  free(line);
  return e;
}
}   // namespace

extern "C" void __wrap_ble_transport_ll_init(void) {
  if (s_updating) return;   // waehrend des Updates gehoert die Leitung dem "fw"-Protokoll, nicht dem Host
  if (s_on) hci_open();
  else __real_ble_transport_ll_init();
}

extern "C" void __wrap_ble_transport_ll_deinit(void) {
  if (s_updating) return;
  if (s_on) hci_close();
  else __real_ble_transport_ll_deinit();
}

extern "C" int __wrap_ble_transport_to_ll_cmd_impl(void *buf) {
  if (!s_on) return __real_ble_transport_to_ll_cmd_impl(buf);
  if (s_updating) {   // Host-Befehle waehrend des Updates verwerfen (wuerden die Leitung stoeren)
#if MYNEWT_VAL(MP_RUNTIME_ALLOC)
    ble_transport_free(BLE_HCI_CMD, buf);
#else
    ble_transport_free(buf);
#endif
    return 0;
  }
  uint8_t data[260];
  int len = 3 + ((uint8_t *)buf)[CMD_OFS + 2];
  data[0] = H4_CMD;
  memcpy(data + 1, (uint8_t *)buf + CMD_OFS, len);
  send(data, len + 1);
#if MYNEWT_VAL(MP_RUNTIME_ALLOC)
  ble_transport_free(BLE_HCI_CMD, buf);
#else
  ble_transport_free(buf);
#endif
  return 0;
}

extern "C" int __wrap_ble_transport_to_ll_acl_impl(struct os_mbuf *om) {
  if (!s_on) return __real_ble_transport_to_ll_acl_impl(om);
  if (s_updating) {
    os_mbuf_free_chain(om);
    return 0;
  }
  uint8_t data[1 + BLE_HCI_DATA_HDR_SZ + 300];
  int len = OS_MBUF_PKTLEN(om);
  if (len + 1 > (int)sizeof(data)) {
    os_mbuf_free_chain(om);
    s_drop++;
    return BLE_HS_EMSGSIZE;
  }
  data[0] = H4_ACL;
  int rc = ble_hs_mbuf_to_flat(om, data + 1, len, nullptr);
  os_mbuf_free_chain(om);
  if (rc) return rc;
  send(data, len + 1);
  return 0;
}

bool btmod_hci_on() { return s_on; }

bool btmod_hci_begin(int8_t rx, int8_t tx) {
  if (s_on) return true;
  if (s_failed) return false;
  s_failed = true;
  if (rx < 0 || tx < 0 || rx == tx) {
    s_err = tr("RX- und TX-Pin für das BT-Modul einstellen");
    return false;
  }
  int u = rs485_free_uart(rx, tx);
  if (u < 1) {
    s_err = tr("Keine freie serielle Schnittstelle für das BT-Modul");
    return false;
  }
  uart_config_t c = {};
  c.baud_rate = BTMOD_HCI_BAUD;
  c.data_bits = UART_DATA_8_BITS;
  c.parity = UART_PARITY_DISABLE;
  c.stop_bits = UART_STOP_BITS_1;
  c.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  c.source_clk = UART_SCLK_DEFAULT;
  // Schon belegt: nicht anfassen – ein uart_driver_delete risse dem anderen Modul den Treiber weg (Absturz)
  if (uart_is_driver_installed((uart_port_t)u)) {
    s_err = tr("Keine freie serielle Schnittstelle für das BT-Modul");
    return false;
  }
  if (uart_driver_install((uart_port_t)u, 4096, 2048, 0, nullptr, 0) != ESP_OK ||
      uart_param_config((uart_port_t)u, &c) != ESP_OK || uart_set_pin((uart_port_t)u, tx, rx, -1, -1) != ESP_OK) {
    uart_driver_delete((uart_port_t)u);
    s_err = tr("Serielle Schnittstelle für das BT-Modul lässt sich nicht öffnen");
    return false;
  }
  gpio_set_pull_mode((gpio_num_t)rx, GPIO_PULLUP_ONLY);   // offene Leitung soll nicht rauschen
#if defined(BTMOD_HCI_CTRL)
  // Eingebauter Controller bleibt aus (Umschalten wirkt ohnehin erst nach einem Neustart): Speicher freigeben
  esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
#endif
  s_uart = u;
  s_rx = rx;
  s_tx = tx;
  s_failed = false;
  s_on = true;
  log_i("BT-Modul: Funkteil ueber UART%d (RX %d, TX %d, %d Baud)", u, rx, tx, BTMOD_HCI_BAUD);
  return true;
}

bool btmod_hci_claims(int a, int b) {
  Settings st = settings_copy();
  return st.btm_on && (st.btm_rx == a || st.btm_rx == b || st.btm_tx == a || st.btm_tx == b);
}

int btmod_hci_uart() { return s_on ? s_uart : -1; }
bool btmod_hci_alive() { return s_on && s_last_ms && millis() - s_last_ms < 60000 && ble_hs_synced(); }
uint32_t btmod_hci_packets() { return s_rx_pk; }
// Funkteil ist das H2-Funkmodul (Bluetooth-Programm) auf dem Steckplatz von Zigbee direkt – nicht ein C3-Modul.
// Ein C3 meldet "... satbt:esp32c3"; das H2 meldet "... h2bt:esp32h2" bzw. (vor 0.2.60) gar nichts.
bool btmod_hci_is_h2() {
  if (!s_on || s_rx != ZBD_RX || s_tx != ZBD_TX) return false;
  return !(s_fw_st == 1 && strstr(s_fw, "esp32c3"));
}

std::string btmod_hci_fw() {
  if (s_fw_st == 1) return s_fw;
  if (s_fw_st == 2) return btmod_hci_is_h2() ? tr("Funkmodul H2, älter als 0.2.60") : tr("älter als 0.2.43");
  return "";
}

std::string btmod_hci_status() {
  if (s_failed) return s_err;
  if (!s_on) return btm_boot() ? tr("Wartet auf den Start von Bluetooth") : tr("Aus");
  char b[200];
  if (!s_rx_bytes) {
    snprintf(b, sizeof(b), tr("Keine Antwort vom Modul (UART%d, RX %d, TX %d) – Verdrahtung, Pins am Modul („pins“) und Firmware prüfen"),
             s_uart, s_rx, s_tx);
  } else {
    snprintf(b, sizeof(b), tr("%s – UART%d, %lu Pakete empfangen, %lu gesendet, %lu verworfen, %lu Neuabgleiche"),
             ble_hs_synced() ? tr("Verbunden") : tr("Verbinde …"), s_uart, (unsigned long)s_rx_pk.load(),
             (unsigned long)s_tx_pk.load(), (unsigned long)s_drop.load(), (unsigned long)s_sync_lost.load());
    std::string fw = btmod_hci_fw();
    if (!fw.empty()) return std::string(b) + " – " + tr("Firmware des Moduls") + " " + fw;
  }
  return b;
}

std::string btmod_hci_fw_update(const uint8_t *img, size_t size, void (*progress)(size_t, size_t)) {
  if (!s_on || s_uart < 0) return tr("BT-Modul ist nicht der Funkteil (eingeschaltet?)");
  if (btmod_hci_is_h2()) return tr("Das H2-Funkmodul wird über den Funkmodul-Updater aktualisiert");
  if (!img || size < 1024) return tr("Kein gültiges Abbild");
  s_updating = true;   // HCI anhalten: rx_task beenden, Host-Befehle verwerfen – die Leitung gehoert dem Update
  hci_close();
  uart_flush_input((uart_port_t)s_uart);
  // In den Kabel-Updater wechseln (Hersteller-Befehl 0xFFE1); das Modul startet in app1 (updcable) neu
  const uint8_t go[] = {H4_CMD, FW_UPD_LO, FW_OP_HI, 0x00};
  uart_write_bytes((uart_port_t)s_uart, go, sizeof go);
  uart_wait_tx_done((uart_port_t)s_uart, pdMS_TO_TICKS(200));
  vTaskDelay(pdMS_TO_TICKS(2500));   // Modul bootet in den Updater
  uart_flush_input((uart_port_t)s_uart);
  std::string err = upd_run(img, size, progress);
  s_updating = false;   // HCI wieder aufnehmen – nach Erfolg startet das Modul als Funkteil neu und gleicht ab
  hci_open();
  if (ble_hs_synced()) ble_hs_sched_reset(BLE_HS_ECONTROLLER);
  return err;
}
#if defined(BTMOD_HCI_CTRL)
// Eingebauter Controller (S3): mit Modul nicht starten – NimBLEDevice::init ruft diese Funktionen selbst auf
extern "C" {
esp_err_t __real_esp_bt_controller_init(esp_bt_controller_config_t *cfg);
esp_err_t __real_esp_bt_controller_enable(esp_bt_mode_t mode);
esp_err_t __real_esp_bt_controller_disable(void);
esp_err_t __real_esp_bt_controller_deinit(void);
esp_err_t __real_esp_nimble_hci_init(void);
esp_err_t __real_esp_nimble_hci_deinit(void);
esp_err_t __real_esp_ble_tx_power_set(esp_ble_power_type_t t, esp_power_level_t l);
esp_power_level_t __real_esp_ble_tx_power_get(esp_ble_power_type_t t);
esp_err_t __wrap_esp_bt_controller_init(esp_bt_controller_config_t *cfg) {
  return s_on ? ESP_OK : __real_esp_bt_controller_init(cfg);
}
esp_err_t __wrap_esp_bt_controller_enable(esp_bt_mode_t mode) {
  return s_on ? ESP_OK : __real_esp_bt_controller_enable(mode);
}
esp_err_t __wrap_esp_bt_controller_disable(void) { return s_on ? ESP_OK : __real_esp_bt_controller_disable(); }
esp_err_t __wrap_esp_bt_controller_deinit(void) { return s_on ? ESP_OK : __real_esp_bt_controller_deinit(); }
esp_err_t __wrap_esp_nimble_hci_init(void) { return s_on ? ESP_OK : __real_esp_nimble_hci_init(); }
esp_err_t __wrap_esp_nimble_hci_deinit(void) { return s_on ? ESP_OK : __real_esp_nimble_hci_deinit(); }
esp_err_t __wrap_esp_ble_tx_power_set(esp_ble_power_type_t t, esp_power_level_t l) {
  return s_on ? ESP_OK : __real_esp_ble_tx_power_set(t, l);
}
esp_power_level_t __wrap_esp_ble_tx_power_get(esp_ble_power_type_t t) {
  return s_on ? ESP_PWR_LVL_P9 : __real_esp_ble_tx_power_get(t);
}
}
#endif
#elif defined(BTMOD_HCI_WRAP)
// Linker-Umleitung aktiv, aber ohne BT-Modul gebaut: alles unveraendert an den eigenen Funkteil
struct os_mbuf;
extern "C" {
void __real_ble_transport_ll_init(void);
void __real_ble_transport_ll_deinit(void);
int __real_ble_transport_to_ll_cmd_impl(void *buf);
int __real_ble_transport_to_ll_acl_impl(struct os_mbuf *om);
void __wrap_ble_transport_ll_init(void) { __real_ble_transport_ll_init(); }
void __wrap_ble_transport_ll_deinit(void) { __real_ble_transport_ll_deinit(); }
int __wrap_ble_transport_to_ll_cmd_impl(void *buf) { return __real_ble_transport_to_ll_cmd_impl(buf); }
int __wrap_ble_transport_to_ll_acl_impl(struct os_mbuf *om) { return __real_ble_transport_to_ll_acl_impl(om); }
}
#if defined(BTMOD_HCI_CTRL)
#include "esp_bt.h"
extern "C" {
esp_err_t __real_esp_bt_controller_init(esp_bt_controller_config_t *cfg);
esp_err_t __real_esp_bt_controller_enable(esp_bt_mode_t mode);
esp_err_t __real_esp_bt_controller_disable(void);
esp_err_t __real_esp_bt_controller_deinit(void);
esp_err_t __real_esp_nimble_hci_init(void);
esp_err_t __real_esp_nimble_hci_deinit(void);
esp_err_t __real_esp_ble_tx_power_set(esp_ble_power_type_t t, esp_power_level_t l);
esp_power_level_t __real_esp_ble_tx_power_get(esp_ble_power_type_t t);
esp_err_t __wrap_esp_bt_controller_init(esp_bt_controller_config_t *cfg) { return __real_esp_bt_controller_init(cfg); }
esp_err_t __wrap_esp_bt_controller_enable(esp_bt_mode_t mode) { return __real_esp_bt_controller_enable(mode); }
esp_err_t __wrap_esp_bt_controller_disable(void) { return __real_esp_bt_controller_disable(); }
esp_err_t __wrap_esp_bt_controller_deinit(void) { return __real_esp_bt_controller_deinit(); }
esp_err_t __wrap_esp_nimble_hci_init(void) { return __real_esp_nimble_hci_init(); }
esp_err_t __wrap_esp_nimble_hci_deinit(void) { return __real_esp_nimble_hci_deinit(); }
esp_err_t __wrap_esp_ble_tx_power_set(esp_ble_power_type_t t, esp_power_level_t l) { return __real_esp_ble_tx_power_set(t, l); }
esp_power_level_t __wrap_esp_ble_tx_power_get(esp_ble_power_type_t t) { return __real_esp_ble_tx_power_get(t); }
}
#endif
#endif
