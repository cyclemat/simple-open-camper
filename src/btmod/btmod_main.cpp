// BT-Modul (Beta): eigene Satelliten-Firmware fuer einen kleinen ESP32 (ESP32-C3 Super Mini), der direkt an zwei GPIOs
// des Panels haengt (Mini RX/TX an Panel TX/RX, ohne Wandler) und die Bluetooth-Arbeit des Funkchips im Panel
// uebernimmt. Kein WLAN, keine Weboberflaeche: Kabel ab Werk an (UART1, RX 20 / TX 21), Baudrate sucht er selbst.
// Andere Pins per USB-Befehl "pins RX TX" (gespeichert), dort auch "debug 0|1|2", "status" und "hilfe".
//
// Er hoert Bluetooth mit und reicht die Werbepakete ueber das Kabel ans Panel weiter (Satelliten-Protokoll, sat_proto.h:
// das Panel fragt ab, das Modul antwortet). Welche Geraete, bestimmt das Panel ("cmd":{"bt":{"m":..,"f":..}}): m 0 = aus,
// 1 = passiv lauschen, 2 = aktiv suchen (Einrichten); f = Adressen (je 6 Byte wie ble_addr_t.val, hex), leer = alle.
// Das Panel wertet die Pakete aus wie vom eigenen Funkchip – Geraete, Schluessel und Kacheln bleiben im Panel.
// Verbindungen (GATT, z. B. Akkus mit BMS) gehen in dieser Stufe noch nicht ueber das Modul.
//
// Diagnose nur auf Befehl ("cmd":{"debug":n}): 0 aus, 1 bis zum Neustart, 2 dauerhaft. Die Zeilen gehen als
// {"sat":..,"log":[..]} zwischen den normalen Antworten mit (und auf die USB-Schnittstelle, falls angesteckt).
// Updates ueber das Kabel mit dem Kabel-Updater (src/updcable/, partitions_cab.csv) wie bei den Satelliten.
#ifdef SOC_BTMOD
#include <Arduino.h>
#include <ArduinoJson.h>
#include <algorithm>
#include <stdarg.h>
#include <HardwareSerial.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <string>
#include <vector>
#include "esp_mac.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_random.h"
#include "esp_system.h"
#include "../soc_version.h"

#ifndef BTMOD_UART
#define BTMOD_UART 1
#endif
#ifndef BTMOD_RX
#define BTMOD_RX 20   // Super Mini: RX-Pin (an TX des Panels)
#endif
#ifndef BTMOD_TX
#define BTMOD_TX 21   // Super Mini: TX-Pin (an RX des Panels)
#endif

// Konstanten wie in sat_proto.h (dort die Beschreibung) – hier ohne die grossen Satelliten-Header
static const size_t BM_LINE_MAX = 1200;                              // SAT_RS485_LINE_MAX
static const uint32_t BAUDS[] = {921600, 460800, 230400, 115200};   // SAT_RS485_BAUDS
static const int NB = sizeof(BAUDS) / sizeof(BAUDS[0]);
static const uint32_t HUNT_MS = 20000;                              // SAT_RS485_HUNT_MS
static const uint32_t WHO_QUIET_MS = 30000;                         // SAT_RS485_WHO_QUIET_MS
static const uint32_t WHO_SLOT_MS = 80;                             // SAT_RS485_WHO_SLOT_MS
#define TAG_PREFIX "SOC-FW-TAG:"                                    // SOC_FW_TAG_PREFIX
__attribute__((used)) const char g_fw_tag[] = TAG_PREFIX "satbt:" CONFIG_IDF_TARGET;
static const char *own_tag() { return g_fw_tag + strlen(TAG_PREFIX); }

static const int SLOTS = 48;        // zwischengespeicherte Geraete (je das neueste Paket)
static const int FILT_MAX = 64;     // Adressen im Filter
static const int LOG_MAX = 24;      // Diagnosezeilen bis zur naechsten Abfrage
static const int ADV_LINES = 6;     // hoechstens so viele Paket-Zeilen je Abfrage

// ---------------------------------------------------------------- Zustand
static HardwareSerial s_ser(BTMOD_UART);
static String s_id;
static uint32_t s_baud = 115200, s_valid_ms = 0, s_dwell_ms = 0, s_who_at = 0, s_polled_ms = 0, s_info_ms = 0;
static int s_bi = NB - 1;
static char *s_line = nullptr;
static size_t s_len = 0;
static bool s_skip = false;
static uint8_t s_dbg = 0;
static int8_t s_rx = BTMOD_RX, s_tx = BTMOD_TX;   // Pins des Kabels (USB-Befehl "pins", NVS "btmod" rx/tx)
// ESP32-C3: 11-17 Flash, 18/19 USB – frei sind 0-10, 20, 21
static bool pin_ok(int g) { return (g >= 0 && g <= 10) || g == 20 || g == 21; }

struct Slot {
  uint8_t a[6];
  uint8_t atype, etype;
  int8_t rssi;
  uint8_t len;
  uint8_t data[62];
  bool used, dirty;
  uint32_t ms;
};
static Slot s_slot[SLOTS];
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t s_mode = 0, s_mode_run = 255;   // gewuenscht / laufend
static uint8_t s_filt[FILT_MAX * 6];
static int s_nfilt = 0;
static volatile uint32_t s_seen = 0, s_pass = 0, s_sent = 0, s_drop = 0;
static std::vector<std::string> s_log;

// ---------------------------------------------------------------- Diagnose
static void dlog(const char *fmt, ...) {
  if (!s_dbg) return;
  char b[160];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  if (Serial) Serial.printf("[BT-Modul] %s\n", b);
  if ((int)s_log.size() >= LOG_MAX) s_log.erase(s_log.begin());
  s_log.push_back(b);
}

static void set_debug(uint8_t lvl) {
  if (lvl > 2) lvl = 2;
  uint8_t keep = lvl == 2 ? 2 : 0;
  Preferences p;
  if (p.begin("btmod", false)) {
    if (p.getUChar("dbg", 0) != keep) p.putUChar("dbg", keep);
    p.end();
  }
  s_dbg = lvl;
  if (!lvl) s_log.clear();
  dlog("Diagnose %s (%u)", lvl == 2 ? "dauerhaft an" : lvl ? "an bis zum Neustart" : "aus", lvl);
}

// ---------------------------------------------------------------- Kabel
static uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}
static bool line_open(char *l, size_t &n) {
  while (n && (l[n - 1] == '\n' || l[n - 1] == '\r')) n--;
  if (n < 7 || l[n - 5] != '*' || l[0] != '{') return false;
  char hex[5] = {l[n - 4], l[n - 3], l[n - 2], l[n - 1], 0};
  char *e = nullptr;
  unsigned long v = strtoul(hex, &e, 16);
  if (e != hex + 4) return false;
  n -= 5;
  if (crc16((const uint8_t *)l, n) != v) return false;
  l[n] = 0;
  return true;
}
static void send_line(const std::string &json) {
  char t[8];
  snprintf(t, sizeof(t), "*%04X\n", crc16((const uint8_t *)json.data(), json.size()));
  s_ser.write((const uint8_t *)json.data(), json.size());
  s_ser.write((const uint8_t *)t, strlen(t));
  s_ser.flush();
}
static void send_doc(JsonDocument &d) {
  std::string s;
  serializeJson(d, s);
  if (s.size() + 6 <= BM_LINE_MAX) send_line(s);
}

static void set_baud(uint32_t b, bool save) {
  if (b != s_baud) {
    s_baud = b;
    s_ser.updateBaudRate(b);
    s_len = 0;
    s_skip = false;
  }
  if (save) {   // auch fuer den Kabel-Updater (liest "sat"/"rsbd")
    Preferences p;
    if (p.begin("sat", false)) {
      if (p.getULong("rsbd", 0) != b) p.putULong("rsbd", b);
      p.end();
    }
    dlog("Baudrate %lu", (unsigned long)b);
  }
}

static void hex(std::string &o, const uint8_t *p, size_t n) {
  static const char H[] = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) {
    o += H[p[i] >> 4];
    o += H[p[i] & 15];
  }
}
static int unhex(const char *s, uint8_t *out, int max) {
  int n = 0;
  auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
  while (s[0] && s[1] && n < max) {
    int h = v(s[0]), l = v(s[1]);
    if (h < 0 || l < 0) break;
    out[n++] = (uint8_t)(h << 4 | l);
    s += 2;
  }
  return n;
}

// ---------------------------------------------------------------- Bluetooth
class ScanCB : public NimBLEScanCallbacks {
 public:
  void onResult(const NimBLEAdvertisedDevice *dev) override {
    s_seen++;
    const ble_addr_t *ba = dev->getAddress().getBase();
    portENTER_CRITICAL(&s_mux);
    uint8_t mode = s_mode_run;
    bool ok = mode == 2 || !s_nfilt;
    for (int i = 0; !ok && i < s_nfilt; i++) ok = !memcmp(s_filt + i * 6, ba->val, 6);
    portEXIT_CRITICAL(&s_mux);
    if (!ok || !mode || mode > 2) return;
    s_pass++;
    const std::vector<uint8_t> &pl = dev->getPayload();
    uint32_t now = millis();
    portENTER_CRITICAL(&s_mux);
    int k = -1, fr = -1, old = -1;
    for (int i = 0; i < SLOTS; i++) {
      Slot &x = s_slot[i];
      if (x.used && !memcmp(x.a, ba->val, 6)) {
        k = i;
        break;
      }
      if (!x.used) {
        if (fr < 0) fr = i;
      } else if (old < 0 || (int32_t)(x.ms - s_slot[old].ms) < 0) {
        old = i;
      }
    }
    if (k < 0) {
      k = fr >= 0 ? fr : old;
      if (fr < 0 && s_slot[k].dirty) s_drop++;   // aeltestes noch nicht gesendetes Paket faellt raus
    }
    Slot &s = s_slot[k];
    memcpy(s.a, ba->val, 6);
    s.atype = ba->type;
    s.etype = dev->getAdvType();
    s.rssi = (int8_t)dev->getRSSI();
    s.len = (uint8_t)std::min<size_t>(pl.size(), sizeof(s.data));
    memcpy(s.data, pl.data(), s.len);
    s.used = s.dirty = true;
    s.ms = now;
    portEXIT_CRITICAL(&s_mux);
  }
  void onScanEnd(const NimBLEScanResults &, int reason) override { s_mode_run = 255; }   // neu starten
};
static ScanCB s_cb;

static void scan_apply() {
  if (s_mode == s_mode_run) return;
  NimBLEScan *sc = NimBLEDevice::getScan();
  if (sc->isScanning()) sc->stop();
  if (s_mode) {
    sc->setActiveScan(s_mode == 2);
    sc->setInterval(100);
    sc->setWindow(100);   // kein WLAN: Funk ganz fuer Bluetooth
    sc->setDuplicateFilter(false);
    sc->setMaxResults(0);   // nichts im Modul sammeln, nur weiterreichen
    sc->start(0, false, true);
  }
  s_mode_run = s_mode;
  dlog("Suche %s, Filter %d Adressen", s_mode == 2 ? "aktiv" : s_mode ? "passiv" : "aus", s_nfilt);
}

// ---------------------------------------------------------------- Firmware-Update (wie sat_send.cpp)
static const esp_partition_t *cable_updater() {
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
  esp_app_desc_t d;
  if (!p || p->size > 0x80000 || esp_ota_get_partition_description(p, &d) != ESP_OK) return nullptr;
  return p;
}
static void fw_reply(bool ok, const char *err, bool reboot) {
  JsonDocument d;
  d["sat"] = s_id;
  JsonObject f = d["fw"].to<JsonObject>();
  f["ok"] = ok;
  f["off"] = 0;
  if (reboot) f["reboot"] = 1;
  if (err) f["err"] = err;
  send_doc(d);
}
static bool fw_handle(JsonObjectConst f) {   // true = in den Updater starten
  const char *op = f["op"] | "";
  if (!strcmp(op, "abort")) {
    fw_reply(true, nullptr, false);
    return false;
  }
  if (strcmp(op, "begin")) {
    fw_reply(false, "kein Update begonnen", false);
    return false;
  }
  if (strcmp(f["tag"] | "", own_tag())) {
    fw_reply(false, "Firmware passt nicht zu diesem Gerät (BT-Modul)", false);
    return false;
  }
  const esp_partition_t *u = cable_updater();
  if (!u || esp_ota_set_boot_partition(u) != ESP_OK) {
    fw_reply(false, "kein Kabel-Updater – einmal per USB komplett flashen", false);
    return false;
  }
  dlog("Firmware-Update: starte den Kabel-Updater");
  fw_reply(true, nullptr, true);
  return true;
}

static RTC_NOINIT_ATTR uint32_t s_crash_magic, s_crash_n;
static void crash_check() {
  esp_reset_reason_t r = esp_reset_reason();
  bool crash = r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT;
  if (s_crash_magic != 0x50C0FA11 || !crash) s_crash_n = 0;
  s_crash_magic = 0x50C0FA11;
  if (crash) s_crash_n++;
  if (s_crash_n >= 3) {
    s_crash_n = 0;
    const esp_partition_t *u = cable_updater();
    if (u && esp_ota_set_boot_partition(u) == ESP_OK) {
      delay(100);
      esp_restart();
    }
  }
}

// ---------------------------------------------------------------- Antworten
static void send_info() {
  JsonDocument d;
  d["sat"] = s_id;
  d["name"] = "BT-Modul";
  d["type"] = "info";
  d["btmod"] = 1;
  JsonObject i = d["d"].to<JsonObject>();
  i["name"] = "BT-Modul";
  i["fw"] = SOC_VERSION;
  i["chip"] = CONFIG_IDF_TARGET;
  i["uptime"] = millis() / 1000;
  i["heap"] = ESP.getFreeHeap();
  i["btmod"] = 1;
  i["scan"] = s_mode_run == 255 ? 0 : s_mode_run;
  i["filt"] = s_nfilt;
  i["baud"] = s_baud;
  i["seen"] = s_seen;
  i["sent"] = s_sent;
  send_doc(d);
}

static void reply(bool all) {
  uint32_t now = millis();
  if (all || !s_info_ms || now - s_info_ms > 60000) {
    s_info_ms = now ? now : 1;
    send_info();
  }
  // Pakete: je Zeile so viele, wie passen; je Geraet nur das neueste
  for (int line = 0; line < ADV_LINES; line++) {
    JsonDocument d;
    d["sat"] = s_id;
    d["btmod"] = 1;
    JsonArray a = d["adv"].to<JsonArray>();
    size_t est = 40;
    int n = 0;
    for (int i = 0; i < SLOTS && est < 900; i++) {
      Slot s;
      portENTER_CRITICAL(&s_mux);
      bool take = s_slot[i].used && s_slot[i].dirty;
      if (take) {
        s = s_slot[i];
        s_slot[i].dirty = false;
      }
      portEXIT_CRITICAL(&s_mux);
      if (!take) continue;
      std::string m, p;
      hex(m, s.a, 6);
      hex(p, s.data, s.len);
      JsonArray e = a.add<JsonArray>();
      e.add(m);
      e.add(s.atype);
      e.add(s.etype);
      e.add(s.rssi);
      e.add(p);
      est += 40 + p.size();
      n++;
    }
    if (!n) break;
    send_doc(d);
    s_sent += n;
  }
  if (s_dbg && !s_log.empty()) {
    JsonDocument d;
    d["sat"] = s_id;
    d["btmod"] = 1;
    JsonArray l = d["log"].to<JsonArray>();
    size_t est = 40;
    while (!s_log.empty() && est + s_log.front().size() < 1000) {
      est += s_log.front().size() + 4;
      l.add(s_log.front());
      s_log.erase(s_log.begin());
    }
    send_doc(d);
  }
  JsonDocument e;
  e["sat"] = s_id;
  e["btmod"] = 1;
  e["end"] = 1;
  send_doc(e);
}

static void handle_cmd(JsonObjectConst c) {
  if (c["debug"].is<int>()) set_debug((uint8_t)(int)c["debug"]);
  JsonObjectConst b = c["bt"];
  if (!b.isNull()) {
    uint8_t m = (uint8_t)constrain((int)(b["m"] | 0), 0, 2);
    uint8_t f[FILT_MAX * 6];
    int n = unhex(b["f"] | "", f, sizeof(f)) / 6;
    portENTER_CRITICAL(&s_mux);
    bool changed = m != s_mode || n != s_nfilt || memcmp(f, s_filt, n * 6);
    memcpy(s_filt, f, n * 6);
    s_nfilt = n;
    s_mode = m;
    portEXIT_CRITICAL(&s_mux);
    if (changed) {
      dlog("Auftrag vom Panel: Suche %u, %d Adressen", m, n);
      s_mode_run = 254;   // Suche mit neuem Filter neu starten
    }
  }
}

static uint32_t s_rx_bytes = 0, s_rx_lines = 0, s_rx_bad = 0;   // Kabel-Diagnose (USB "status")
static void handle(char *l, size_t n) {
  if (!line_open(l, n)) {
    s_rx_bad++;
    return;
  }
  JsonDocument d;
  if (deserializeJson(d, l, n)) {
    s_rx_bad++;
    return;
  }
  s_rx_lines++;
  uint32_t now = millis();
  if (!d["sat"].isNull()) {   // Zeile eines anderen Satelliten: Bus belegt
    s_who_at = 0;
    return;
  }
  s_valid_ms = now;
  if (!d["baud"].isNull() && d["to"].isNull()) {   // Panel stellt die Rate fuer alle um
    uint32_t b = d["baud"] | (uint32_t)0;
    for (int i = 0; i < NB; i++)
      if (BAUDS[i] == b) {
        s_bi = i;
        set_baud(b, false);
      }
    return;
  }
  if (d["who"] | 0) {
    if (s_polled_ms && now - s_polled_ms < WHO_QUIET_MS) return;
    s_who_at = now + 2 + esp_random() % WHO_SLOT_MS;
    if (!s_who_at) s_who_at = 1;
    return;
  }
  if (s_id != (const char *)(d["to"] | "")) return;   // nur die eigene Kennung
  s_who_at = 0;
  s_polled_ms = now ? now : 1;
  // Rate stimmt (gueltige Zeile an uns): merken, auch fuer den Kabel-Updater
  static uint32_t saved = 0;
  if (saved != s_baud) {
    saved = s_baud;
    set_baud(s_baud, true);
  }
  delay(1);
  if (d["fw"].is<JsonObjectConst>()) {
    if (fw_handle(d["fw"].as<JsonObjectConst>())) {
      delay(300);
      ESP.restart();
    }
    return;
  }
  if (d["cmd"].is<JsonObjectConst>()) handle_cmd(d["cmd"].as<JsonObjectConst>());
  if (d["poll"] | 0 || d["cmd"].is<JsonObjectConst>()) reply(d["all"] | 0);
}

// ---------------------------------------------------------------- USB-Befehle (Einrichten am Rechner)
static void usb_status() {
  uint32_t now = millis();
  Serial.printf("BT-Modul %s, %s, Firmware %s\n", SOC_VERSION, s_id.c_str(), own_tag());
  Serial.printf("Kabel: UART%d, RX %d (an TX des Panels), TX %d (an RX des Panels), %lu Baud\n", BTMOD_UART, s_rx, s_tx,
                (unsigned long)s_baud);
  Serial.printf("Empfangen: %lu Bytes, %lu gueltige Zeilen, %lu kaputte (0 Bytes = nichts verbunden; viele kaputte = Baudrate/Leitung)\n",
                (unsigned long)s_rx_bytes, (unsigned long)s_rx_lines, (unsigned long)s_rx_bad);
  if (s_polled_ms) Serial.printf("Panel: zuletzt gefragt vor %lu s\n", (unsigned long)((now - s_polled_ms) / 1000));
  else Serial.printf("Panel: hat noch nicht gefragt (Verdrahtung, Pins, BT-Modul im Panel eingeschaltet?)\n");
  Serial.printf("Suche: %s, Filter %d Adressen\n", s_mode_run == 2 ? "aktiv" : s_mode_run == 1 ? "passiv" : "aus", s_nfilt);
  Serial.printf("Pakete: gehoert %u, durchgelassen %u, gesendet %u, verdraengt %u\n", (unsigned)s_seen, (unsigned)s_pass,
                (unsigned)s_sent, (unsigned)s_drop);
  Serial.printf("Diagnose %u, Heap %u, Laufzeit %lu s\n", s_dbg, (unsigned)ESP.getFreeHeap(), (unsigned long)(now / 1000));
}
static void usb_help() {
  Serial.println("Befehle / commands:");
  Serial.println("  pins RX TX   Pins zum Panel setzen und speichern (ab Werk 20 21), z. B. pins 20 21");
  Serial.println("  debug 0|1|2  Diagnose aus / bis Neustart / dauerhaft (auch hier auf USB)");
  Serial.println("  status       Stand anzeigen");
  Serial.println("  test         15 s Bluetooth suchen und zaehlen (ohne Panel)");
  Serial.println("  neustart     Modul neu starten (restart)");
}
// USB "test": Bluetooth ohne Panel pruefen (aktive Suche, danach zurueck zum Auftrag des Panels)
static uint32_t s_test_until = 0, s_test_seen0 = 0;
static uint8_t s_test_prev = 0;
static void usb_test_start() {
  if (!s_test_until) s_test_prev = s_mode;
  s_test_seen0 = s_seen;
  s_mode = 2;
  s_test_until = (millis() + 15000) | 1;
  Serial.println("Suche 15 s ...");
}
static void usb_test_tick(uint32_t now) {
  if (!s_test_until || (int32_t)(now - s_test_until) < 0) return;
  s_test_until = 0;
  int n = 0, best = -1;
  int8_t rssi = -127;
  portENTER_CRITICAL(&s_mux);
  for (int i = 0; i < SLOTS; i++)
    if (s_slot[i].used && now - s_slot[i].ms < 16000) {
      n++;
      if (s_slot[i].rssi > rssi) {
        rssi = s_slot[i].rssi;
        best = i;
      }
    }
  uint8_t a[6] = {};
  if (best >= 0) memcpy(a, s_slot[best].a, 6);
  portEXIT_CRITICAL(&s_mux);
  Serial.printf("Test: %u Pakete, %d Geraete", (unsigned)(s_seen - s_test_seen0), n);
  if (best >= 0)
    Serial.printf(", staerkstes %02X:%02X:%02X:%02X:%02X:%02X %d dBm", a[5], a[4], a[3], a[2], a[1], a[0], rssi);
  Serial.println();
  s_mode = s_test_prev;
}
static void set_pins(int rx, int tx) {
  if (!pin_ok(rx) || !pin_ok(tx) || rx == tx) {
    Serial.println("Ungueltige Pins. Erlaubt: 0-10, 20, 21 (nicht 18/19 = USB), RX und TX verschieden.");
    return;
  }
  Preferences p;
  if (p.begin("btmod", false)) {
    p.putChar("rx", (int8_t)rx);
    p.putChar("tx", (int8_t)tx);
    p.end();
  }
  if (p.begin("sat", false)) {   // auch fuer den Kabel-Updater
    p.putChar("rsrx", (int8_t)rx);
    p.putChar("rstx", (int8_t)tx);
    p.end();
  }
  s_rx = rx;
  s_tx = tx;
  s_ser.end();
  s_ser.setRxBufferSize(2048);
  s_ser.begin(s_baud, SERIAL_8N1, s_rx, s_tx);
  s_len = 0;
  s_skip = false;
  Serial.printf("Gespeichert: RX %d, TX %d\n", rx, tx);
  if (rx == 2 || rx == 8 || rx == 9 || tx == 2 || tx == 8 || tx == 9)
    Serial.println("Hinweis: 2, 8 und 9 sind Start-Pins (8 = LED, 9 = BOOT-Taste) – besser andere nehmen.");
}
static void usb_line(char *l) {
  while (*l == ' ') l++;
  int a = -1, b = -1;
  if (!strncmp(l, "pins", 4)) {
    if (sscanf(l + 4, "%d %d", &a, &b) == 2) set_pins(a, b);
    else Serial.printf("Pins: RX %d, TX %d – aendern mit: pins RX TX\n", s_rx, s_tx);
  } else if (!strncmp(l, "debug", 5)) {
    if (sscanf(l + 5, "%d", &a) == 1 && a >= 0 && a <= 2) {
      set_debug((uint8_t)a);
      Serial.printf("Diagnose %d (0 aus, 1 bis Neustart, 2 dauerhaft)\n", a);
    }
    else Serial.printf("Diagnose %u – aendern mit: debug 0|1|2\n", s_dbg);
  } else if (!strcmp(l, "status")) {
    usb_status();
  } else if (!strcmp(l, "test")) {
    usb_test_start();
  } else if (!strcmp(l, "neustart") || !strcmp(l, "restart")) {
    Serial.println("Neustart ...");
    delay(200);
    ESP.restart();
  } else if (*l) {
    usb_help();
  }
}
static void usb_poll() {
  static char buf[48];
  static uint8_t n = 0;
  while (Serial.available()) {
    int ch = Serial.read();
    if (ch < 0) break;
    if (ch == 13 || ch == 10) {   // CR oder LF beendet den Befehl
      buf[n] = 0;
      if (n) usb_line(buf);
      n = 0;
    } else if (n < sizeof(buf) - 1) {
      buf[n++] = (char)ch;
    }
  }
}

// ---------------------------------------------------------------- Start
void setup() {
  crash_check();
  Serial.begin(115200);   // USB (nur Diagnose)
  uint8_t m[6];
  esp_read_mac(m, ESP_MAC_BT);
  char b[32];
  snprintf(b, sizeof(b), "Satellite-%02X%02X%02X%02X%02X%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  s_id = b;
  Preferences p;
  uint32_t baud = 115200;
  if (p.begin("btmod", true)) {
    s_dbg = p.getUChar("dbg", 0) == 2 ? 2 : 0;
    int8_t rx = p.getChar("rx", BTMOD_RX), tx = p.getChar("tx", BTMOD_TX);
    if (pin_ok(rx) && pin_ok(tx) && rx != tx) {
      s_rx = rx;
      s_tx = tx;
    }
    p.end();
  }
  // Kabel-Einstellung fuer den Kabel-Updater (liest NVS "sat" wie bei den Satelliten) – nur bei Aenderung schreiben
  if (p.begin("sat", false)) {
    baud = p.getULong("rsbd", 115200);
    if (p.getString("id", "") != s_id) p.putString("id", s_id);
    if (p.getString("name", "") != "BT-Modul") p.putString("name", "BT-Modul");
    if (p.getUChar("modes", 0) != 0x08) p.putUChar("modes", 0x08);
    if (p.getChar("rsu", -2) != BTMOD_UART) p.putChar("rsu", BTMOD_UART);
    if (p.getChar("rsrx", -2) != s_rx) p.putChar("rsrx", s_rx);
    if (p.getChar("rstx", -2) != s_tx) p.putChar("rstx", s_tx);
    if (p.getChar("rsde", -2) != -1) p.putChar("rsde", -1);
    p.end();
  }
  if (p.begin("satupd", false)) {
    if (p.getString("tag", "") != own_tag()) p.putString("tag", own_tag());
    p.end();
  }
  s_line = (char *)malloc(BM_LINE_MAX + 1);
  s_ser.setRxBufferSize(2048);
  s_baud = baud;
  for (int i = 0; i < NB; i++)
    if (BAUDS[i] == baud) s_bi = i;
  s_ser.begin(s_baud, SERIAL_8N1, s_rx, s_tx);
  NimBLEDevice::init("");
  NimBLEScan *sc = NimBLEDevice::getScan();
  sc->setScanCallbacks(&s_cb, true);   // Duplikate: jede Aussendung zaehlt
  s_valid_ms = s_dwell_ms = millis();
  dlog("Start %s, %s, RX %d / TX %d, %lu Baud", SOC_VERSION, s_id.c_str(), s_rx, s_tx, (unsigned long)s_baud);
}

void loop() {
  uint32_t now = millis();
  static bool boot_ok = false;
  if (!boot_ok && now > 60000) {
    boot_ok = true;
    s_crash_n = 0;
  }
  // Baudrate suchen: 20 s nichts Gueltiges gehoert -> naechste Rate (115200 laenger, das ist der Rueckfall des Panels)
  if (now - s_valid_ms > HUNT_MS && now - s_dwell_ms > (BAUDS[s_bi] == 115200 ? 30000u : 12000u)) {
    s_bi = (s_bi + 1) % NB;
    set_baud(BAUDS[s_bi], false);
    s_dwell_ms = now;
  }
  // Panel lange still (Kabel ab, Panel aus): Suche anhalten, bis es wieder fragt
  if (s_mode && s_polled_ms && now - s_polled_ms > 120000) {
    s_mode = 0;
    dlog("Panel antwortet nicht – Suche angehalten");
  }
  usb_test_tick(now);
  if (s_mode_run != s_mode) scan_apply();
  if (s_who_at && (int32_t)(now - s_who_at) >= 0) {
    s_who_at = 0;
    send_info();
  }
  static uint32_t stat_ms = 0;
  if (s_dbg && now - stat_ms > 30000) {
    stat_ms = now;
    dlog("gehoert %u, durchgelassen %u, gesendet %u, verdraengt %u, Heap %u", (unsigned)s_seen, (unsigned)s_pass,
         (unsigned)s_sent, (unsigned)s_drop, (unsigned)ESP.getFreeHeap());
  }
  usb_poll();
  while (s_ser.available()) {
    int ch = s_ser.read();
    if (ch < 0) break;
    s_rx_bytes++;
    if (ch != '\n') {
      if (s_len < BM_LINE_MAX) s_line[s_len++] = (char)ch;
      else s_skip = true;
      continue;
    }
    size_t n = s_len;
    bool bad = s_skip;
    s_len = 0;
    s_skip = false;
    if (!bad && n) handle(s_line, n);
  }
  delay(1);
}
#endif   // SOC_BTMOD
