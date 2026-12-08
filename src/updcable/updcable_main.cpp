// Kabel-Updater fuer Satelliten mit 4 MB Flash (partitions_cab.csv: app0 = Satelliten-Firmware, app1 = dieser Updater).
// Kein WLAN, kein Bluetooth – nur die serielle Schnittstelle, die der Satellit fuer "RS485-Kabel zum Panel" eingestellt
// hat (NVS "sat": rsu/rsrx/rstx/rsde/rsbd). Spricht das Update-Protokoll aus sat_proto.h ("fw"), nur fuer die eigene
// Kennung ("to"), sucht die Baudrate selbst und schreibt die neue Firmware nach app0. Erst nach gepruefter MD5-Summe und
// gueltigem Abbild wird app0 gestartet – sonst bleibt der Satellit hier und wartet auf das Panel.
//
// Gestartet wird er (1) von der Satelliten-Firmware, wenn das Panel ein Update beginnt, (2) vom Absturz-Schutz der
// Satelliten-Firmware (dreimal hintereinander abgestuerzt) oder (3) wenn app0 keine gueltige Firmware enthaelt.
// Konstanten wie in sat_proto.h (dort die Beschreibung) – hier bewusst ohne die grossen Satelliten-Header.
// Nur im Bau esp32-c3-updcable (SOC_UPDCABLE) – Panel- und Satelliten-Baus sammeln src/ mit ein.
#ifdef SOC_UPDCABLE
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HardwareSerial.h>
#include <Preferences.h>
#include <Update.h>
#include "esp_mac.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "mbedtls/base64.h"
#include "../soc_version.h"

static const size_t UPD_LINE_MAX = 1200;                  // SAT_RS485_LINE_MAX
static const uint32_t BAUDS[] = {921600, 460800, 230400, 115200};   // SAT_RS485_BAUDS
static const int NB = sizeof(BAUDS) / sizeof(BAUDS[0]);
static const uint32_t HUNT_MS = 20000;               // SAT_RS485_HUNT_MS
static const uint32_t DWELL_MS = 12000, DWELL_SLOW_MS = 30000;   // je Rate beim Suchen (115200 laenger: Rueckfall)
static const uint32_t BACK_MS = 5UL * 60 * 1000;     // so lange ohne Update: zurueck zur Firmware (wenn gueltig)
#define TAG_PREFIX "SOC-FW-TAG:"                      // SOC_FW_TAG_PREFIX

// Eigene Kennung des Updaters (das Panel kann damit auch ihn erkennen)
__attribute__((used)) const char g_fw_tag[] = TAG_PREFIX "satupd:" CONFIG_IDF_TARGET;

static HardwareSerial *s_ser = nullptr;
static int8_t s_de = -1;
static String s_id, s_name, s_accept;                 // akzeptierte Firmware-Kennung (von der Satelliten-Firmware gemerkt)
static uint32_t s_baud = 115200, s_valid_ms = 0, s_dwell_ms = 0, s_who_at = 0, s_since = 0, s_polled_ms = 0;
static int s_bi = NB - 1;
static char *s_line = nullptr;
static size_t s_len = 0;
static bool s_skip = false;
// Update
static bool s_run = false, s_any = false;            // s_any: Panel hat schon ein Update begonnen
static size_t s_off = 0;
static uint8_t s_buf[800];

static const esp_partition_t *fw_slot() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
}
static bool fw_valid() {
  esp_app_desc_t d;
  const esp_partition_t *p = fw_slot();
  return p && esp_ota_get_partition_description(p, &d) == ESP_OK;
}
static void back_to_firmware() {
  const esp_partition_t *p = fw_slot();
  if (p && fw_valid() && esp_ota_set_boot_partition(p) == ESP_OK) {
    delay(200);
    ESP.restart();
  }
}

// CRC-16/Modbus und Zeilenrahmen wie sat_proto.cpp: "{JSON}*XXXX\n"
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
static void send_line(const String &json) {
  char t[8];
  snprintf(t, sizeof(t), "*%04X\n", crc16((const uint8_t *)json.c_str(), json.length()));
  if (s_de >= 0) digitalWrite(s_de, HIGH);
  s_ser->write((const uint8_t *)json.c_str(), json.length());
  s_ser->write((const uint8_t *)t, strlen(t));
  s_ser->flush();
  if (s_de >= 0) digitalWrite(s_de, LOW);
}

static void set_baud(uint32_t b) {
  if (b == s_baud) return;
  s_baud = b;
  s_ser->updateBaudRate(b);
  s_len = 0;
  s_skip = false;
}

static void send_info() {
  JsonDocument d;
  d["sat"] = s_id;
  d["type"] = "info";
  JsonObject i = d["d"].to<JsonObject>();
  i["name"] = s_name;
  i["fw"] = "Updater " SOC_VERSION;
  i["upd"] = 1;                       // Satellit steht im Updater (wartet auf Firmware)
  i["valid"] = fw_valid();
  String s;
  serializeJson(d, s);
  send_line(s);
}

static String reply(bool ok, const char *err) {
  JsonDocument d;
  d["sat"] = s_id;
  JsonObject f = d["fw"].to<JsonObject>();
  f["ok"] = ok;
  f["off"] = (uint32_t)s_off;
  f["upd"] = 1;
  if (err) f["err"] = err;
  String s;
  serializeJson(d, s);
  return s;
}

static String fw_handle(JsonObjectConst f, bool &restart) {
  const char *op = f["op"] | "";
  if (!strcmp(op, "begin")) {
    if (s_run) Update.abort();
    s_run = false;
    s_off = 0;
    s_any = true;
    const char *tag = f["tag"] | "";
    // Kennung: die von der Satelliten-Firmware gemerkte; ohne (erster Start) jede Satelliten-Firmware fuer diesen Chip
    bool ok_tag = s_accept.length() ? s_accept == tag
                                    : (String(tag) == "sat:" CONFIG_IDF_TARGET || String(tag) == "satdisp:" CONFIG_IDF_TARGET ||
                                       String(tag) == "satbt:" CONFIG_IDF_TARGET);
    if (!ok_tag) return reply(false, "Firmware passt nicht zu diesem Satelliten (Kennung)");
    size_t size = f["size"] | (uint32_t)0;
    const esp_partition_t *p = fw_slot();
    if (!p || !size || size > p->size || !Update.begin(size)) return reply(false, "Firmware zu groß für den Firmware-Bereich");
    const char *md5 = f["md5"] | "";
    if (strlen(md5) == 32) Update.setMD5(md5);
    s_run = true;
    return reply(true, nullptr);
  }
  if (!strcmp(op, "data")) {
    if (!s_run) return reply(false, "kein Update begonnen");
    size_t off = f["off"] | (uint32_t)0;
    if (off != s_off) return reply(true, nullptr);   // Wiederholung: Panel macht bei s_off weiter
    const char *b = f["d"] | "";
    size_t n = 0;
    if (mbedtls_base64_decode(s_buf, sizeof(s_buf), &n, (const unsigned char *)b, strlen(b)) || !n) {
      Update.abort();
      s_run = false;
      return reply(false, "Datenfehler");
    }
    if (off == 0 && (n < 16 || s_buf[0] != 0xE9 || (s_buf[12] | s_buf[13] << 8) != CONFIG_IDF_FIRMWARE_CHIP_ID)) {
      Update.abort();
      s_run = false;
      return reply(false, "Firmware passt nicht zu diesem Chip");
    }
    if (Update.write(s_buf, n) != n) {
      Update.abort();
      s_run = false;
      return reply(false, "Schreiben fehlgeschlagen");
    }
    s_off += n;
    return reply(true, nullptr);
  }
  if (!strcmp(op, "end")) {
    if (!s_run) return reply(false, "kein Update begonnen");
    s_run = false;
    bool ok = Update.end(true);   // MD5 + Abbild pruefen, erst dann wird app0 Startbereich
    if (!ok) {
      String r = reply(false, Update.errorString());
      Update.abort();
      return r;
    }
    restart = true;
    return reply(true, nullptr);
  }
  if (!strcmp(op, "abort")) {
    if (s_run) Update.abort();
    s_run = false;
    return reply(true, nullptr);
  }
  return reply(false, "unbekannter Befehl");
}

static void handle(char *l, size_t n) {
  if (!line_open(l, n)) return;
  JsonDocument d;
  if (deserializeJson(d, l, n)) return;
  uint32_t now = millis();
  if (!d["sat"].isNull()) {   // Zeile eines anderen Satelliten: Bus belegt
    s_who_at = 0;
    return;
  }
  s_valid_ms = now;           // gueltige Zeile vom Panel: Rate stimmt
  if (!d["baud"].isNull() && d["to"].isNull()) {
    uint32_t b = d["baud"] | (uint32_t)0;
    for (int i = 0; i < NB; i++)
      if (BAUDS[i] == b) {
        s_bi = i;
        set_baud(b);
      }
    return;
  }
  if (d["who"] | 0) {   // Rundruf: nur antworten, wenn das Panel uns 30 s nicht aufgerufen hat (wie die Firmware)
    if (s_polled_ms && now - s_polled_ms < 30000) return;
    s_who_at = now + 2 + esp_random() % 80;
    if (!s_who_at) s_who_at = 1;
    return;
  }
  if (s_id != (const char *)(d["to"] | "")) return;   // nur die eigene Kennung – andere Satelliten flashen nicht mit
  s_who_at = 0;
  s_polled_ms = now ? now : 1;
  delay(2);
  if (d["fw"].is<JsonObjectConst>()) {
    bool restart = false;
    send_line(fw_handle(d["fw"].as<JsonObjectConst>(), restart));
    if (restart) {
      delay(300);
      ESP.restart();
    }
    return;
  }
  if (d["poll"] | 0 || d["cmd"].is<JsonObjectConst>()) {   // Abfrage: nur "ich bin im Updater" + Ende
    send_info();
    JsonDocument e;
    e["sat"] = s_id;
    e["end"] = 1;
    String s;
    serializeJson(e, s);
    send_line(s);
  }
}

static String default_id() {
  uint8_t m[6];
  esp_read_mac(m, ESP_MAC_BT);
  char b[32];
  snprintf(b, sizeof(b), "Satellite-%02X%02X%02X%02X%02X%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
  return b;
}

void setup() {
  Preferences p;
  p.begin("sat", true);
  s_id = p.getString("id", "");
  s_name = p.getString("name", "Satellit");
  uint8_t modes = p.getUChar("modes", 0);
  int8_t uart = p.getChar("rsu", 1), rx = p.getChar("rsrx", -1), tx = p.getChar("rstx", -1);
  s_de = p.getChar("rsde", -1);
  uint32_t baud = p.getULong("rsbd", 115200);
  p.end();
  if (s_id.isEmpty()) s_id = default_id();
  p.begin("satupd", true);
  s_accept = p.getString("tag", "");   // Kennung der zuletzt laufenden Satelliten-Firmware
  p.end();
  // Ohne Kabel-Einstellung kann hier niemand ein Update schicken: zurueck zur Firmware (falls gueltig), sonst warten
  if (!(modes & 0x08) || rx < 0 || tx < 0 || uart < 0 || uart >= SOC_UART_HP_NUM) {
    back_to_firmware();
    for (;;) delay(1000);   // keine gueltige Firmware und kein Kabel: nur noch per USB
  }
  s_line = (char *)malloc(UPD_LINE_MAX + 1);
  s_ser = new HardwareSerial(uart);
  s_ser->setRxBufferSize(2048);
  s_baud = baud;
  for (int i = 0; i < NB; i++)
    if (BAUDS[i] == baud) s_bi = i;
  s_ser->begin(s_baud, SERIAL_8N1, rx, tx);
  if (s_de >= 0) {
    pinMode(s_de, OUTPUT);
    digitalWrite(s_de, LOW);
  }
  s_valid_ms = s_dwell_ms = s_since = millis();
}

void loop() {
  uint32_t now = millis();
  // Baudrate suchen: 20 s nichts Gueltiges gehoert -> naechste Rate (115200 laenger, das ist der Rueckfall des Panels)
  if (now - s_valid_ms > HUNT_MS && now - s_dwell_ms > (BAUDS[s_bi] == 115200 ? DWELL_SLOW_MS : DWELL_MS)) {
    s_bi = (s_bi + 1) % NB;
    set_baud(BAUDS[s_bi]);
    s_dwell_ms = now;
  }
  // Kein Update angefangen und die Firmware ist gueltig: nach 5 min zurueck (z. B. Panel aus)
  if (!s_any && now - s_since > BACK_MS) back_to_firmware();
  if (s_who_at && (int32_t)(now - s_who_at) >= 0) {
    s_who_at = 0;
    send_info();
  }
  while (s_ser->available()) {
    int ch = s_ser->read();
    if (ch < 0) break;
    if (ch != '\n') {
      if (s_len < UPD_LINE_MAX) s_line[s_len++] = (char)ch;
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
#endif   // SOC_UPDCABLE
