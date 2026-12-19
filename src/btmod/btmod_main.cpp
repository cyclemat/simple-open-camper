// BT-Modul (Beta, Stufe 2): Funkteil des Panels. Ein kleiner ESP32-C3 (Super Mini) haengt mit zwei Leitungen direkt an
// zwei GPIOs des Panels (Mini RX/TX an Panel TX/RX, ohne Wandler, kein WLAN) und gibt dem Panel seinen Bluetooth-
// Controller: Der NimBLE-Host im Panel (src/btmod_hci.cpp) schickt HCI-Pakete (H4) ueber die Leitung, der Mini reicht
// sie an seinen Controller weiter (VHCI) und dessen Antworten zurueck. Suche und Verbindungen (Akkus, Truma, Hymer …)
// laufen so ueber das Modul, Geraete und Auswertung bleiben im Panel.
//
// Leitung: UART1, ab Werk RX 20 / TX 21, fest 460800 Baud (BTMOD_HCI_BAUD in btmod.h). Andere Pins per USB-Befehl
// "pins RX TX" (gespeichert in NVS "btmod"). USB-Befehle: pins, status, debug 0|1|2, neustart, hilfe.
// Diagnose nur auf Befehl: debug 1 bis zum Neustart, 2 dauerhaft (Zaehler alle 10 s auf USB).
// Firmware kommt per USB (Komplett-Flash inkl. Kabel-Updater in app1) oder – nach einem Komplett-Flash – vom Panel ueber
// dieselbe Leitung (HCI-Befehl 0xFFE1 "in den Updater", danach spielt das Panel die neue Firmware per Kabel auf).
#ifdef SOC_BTMOD
#include <Arduino.h>
#include <HardwareSerial.h>
#include <Preferences.h>
#include "esp_bt.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "../soc_version.h"

#define TAG_PREFIX "SOC-FW-TAG:"
__attribute__((used)) const char g_fw_tag[] = TAG_PREFIX "satbt:" CONFIG_IDF_TARGET;

// Arduino gibt den Bluetooth-Speicher beim Start frei, wenn niemand Bluetooth nutzt – hier nutzt ihn der Controller
extern "C" bool btInUse() { return true; }

static const uint32_t HCI_BAUD = 460800;   // gleich BTMOD_HCI_BAUD (src/btmod.h)
static const int BUF = 600;                // groesstes Paket vom Host: ACL 4 + 255 Byte, Befehl 3 + 255

static HardwareSerial s_ser(1);
static int8_t s_rx = 20, s_tx = 21;
static uint8_t s_dbg = 0;
static bool s_ctrl_ok = false;
static volatile uint32_t s_from_host = 0, s_to_host = 0, s_rx_bytes = 0, s_tx_bytes = 0, s_sync_lost = 0, s_busy = 0;
static uint32_t s_last_host_ms = 0;

// ESP32-C3: 11-17 Flash, 18/19 USB – frei sind 0-10, 20, 21
static bool pin_ok(int g) { return (g >= 0 && g <= 10) || g == 20 || g == 21; }

// ---------------------------------------------------------------- Controller -> Panel
static void ctrl_ready() {}
static int ctrl_recv(uint8_t *data, uint16_t len) {   // H4: erstes Byte ist der Pakettyp
  s_ser.write(data, len);
  s_to_host++;
  s_tx_bytes += len;
  return 0;
}
static esp_vhci_host_callback_t s_vhci = {ctrl_ready, ctrl_recv};

// ---------------------------------------------------------------- Panel -> Controller
static uint8_t s_buf[BUF];
static uint16_t s_have = 0, s_want = 1;
static uint8_t s_st = 0;   // 0 Typ, 1 Kopf, 2 Daten
static uint32_t s_byte_ms = 0;

static void parse_reset() {
  s_st = 0;
  s_have = 0;
  s_want = 1;
}
static void sync_lost() {   // H4 ohne Rahmen: Rest verwerfen, der Host setzt nach einer Zeitueberschreitung zurueck
  s_sync_lost++;
  while (s_ser.available()) s_ser.read();
  parse_reset();
}
// Hersteller-Befehl 0xFFE0 vom Panel: Firmware-Version selbst beantworten (nicht an den Controller)
static void fw_answer() {
  static const char *v = SOC_VERSION;
  const char *tag = g_fw_tag + strlen(TAG_PREFIX);
  uint8_t e[64];
  int l = snprintf((char *)e + 7, sizeof(e) - 7, "%s %s", v, tag);
  if (l < 0) l = 0;
  if (l > (int)sizeof(e) - 8) l = sizeof(e) - 8;
  e[0] = 0x04;               // H4 Ereignis
  e[1] = 0x0E;               // Command Complete
  e[2] = (uint8_t)(4 + l);
  e[3] = 1;                  // Befehlsplaetze
  e[4] = 0xE0;
  e[5] = 0xFF;
  e[6] = 0;                  // Status OK
  s_ser.write(e, 7 + l);
  s_to_host++;
  s_tx_bytes += 7 + l;
  s_last_host_ms = millis() | 1;
}

// Hersteller-Befehl 0xFFE1 vom Panel: in den Kabel-Updater (app1) wechseln, damit das Panel neue Modul-Firmware ueber
// dieselbe Leitung aufspielen kann (wir haben am Modul nur RX/TX, keinen BOOT/EN-Pin fuer den ROM-Lader). Der Updater
// (src/updcable/) liest seine Leitung aus NVS "sat" – die setzen wir hier auf unsere HCI-Pins (reiner UART, kein DE)
// und merken die akzeptierte Kennung, dann Neustart nach app1. Kommt binnen 5 min keine Firmware, kehrt der Updater von
// selbst zur alten Modul-Firmware zurueck (back_to_firmware). Ab Werk ist app1 beim Komplett-Flash dabei.
static void enter_updater() {
  uint8_t e[7] = {0x04, 0x0E, 0x04, 1, 0xE1, 0xFF, 0x00};   // Command Complete, Status OK -> Panel weiss: angenommen
  s_ser.write(e, sizeof(e));
  s_ser.flush();
  Preferences p;
  if (p.begin("sat", false)) {                 // Updater-Leitung = unsere HCI-Pins, Vollduplex
    p.putUChar("modes", p.getUChar("modes", 0) | 0x08);   // Bit 0x08: Kabel-/RS485-Weg aktiv (Updater prueft das)
    p.putChar("rsu", 1);                        // UART1 (wie im Betrieb)
    p.putChar("rsrx", s_rx);
    p.putChar("rstx", s_tx);
    p.putChar("rsde", -1);                      // kein Umschaltpin -> reiner UART
    p.putULong("rsbd", 460800);                 // eine der Update-Baudraten (Updater sucht sonst selbst)
    p.end();
  }
  if (p.begin("satupd", false)) {               // nur Firmware mit unserer BT-Modul-Kennung annehmen
    const char *tag = g_fw_tag + strlen(TAG_PREFIX);
    if (p.getString("tag", "") != tag) p.putString("tag", tag);
    p.end();
  }
  const esp_partition_t *u = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
  esp_app_desc_t d;
  if (u && u->size <= 0x80000 && esp_ota_get_partition_description(u, &d) == ESP_OK &&
      esp_ota_set_boot_partition(u) == ESP_OK) {
    delay(300);
    ESP.restart();
  }
  // Kein gueltiger Updater in app1 (nicht komplett geflasht): weiterlaufen, das Panel meldet eine Zeitueberschreitung.
}

static void to_ctrl() {
  if (s_have >= 4 && s_buf[0] == 0x01 && s_buf[1] == 0xE0 && s_buf[2] == 0xFF) {
    fw_answer();
    return;
  }
  if (s_have >= 4 && s_buf[0] == 0x01 && s_buf[1] == 0xE1 && s_buf[2] == 0xFF) {
    enter_updater();
    return;
  }
  uint32_t t = millis();
  while (!esp_vhci_host_check_send_available()) {
    if (millis() - t > 500) {
      s_busy++;
      return;
    }
    delay(1);
  }
  esp_vhci_host_send_packet(s_buf, s_have);
  s_from_host++;
  s_last_host_ms = millis() | 1;
}
static void host_byte(uint8_t b) {
  s_buf[s_have++] = b;
  if (--s_want) return;
  if (s_st == 0) {
    if (b == 0x01) s_want = 3;        // Befehl: Opcode 2, Laenge 1
    else if (b == 0x02) s_want = 4;   // ACL: Handle 2, Laenge 2
    else {
      sync_lost();
      return;
    }
    s_st = 1;
    return;
  }
  if (s_st == 1) {
    uint16_t n = s_buf[0] == 0x01 ? s_buf[3] : (uint16_t)(s_buf[3] | (s_buf[4] << 8));
    if (n + s_have > BUF) {
      sync_lost();
      return;
    }
    s_st = 2;
    s_want = n;
    if (n) return;
  }
  to_ctrl();
  parse_reset();
}

// ---------------------------------------------------------------- Einstellungen
static void set_debug(uint8_t lvl) {
  if (lvl > 2) lvl = 2;
  Preferences p;
  if (p.begin("btmod", false)) {
    uint8_t keep = lvl == 2 ? 2 : 0;
    if (p.getUChar("dbg", 0) != keep) p.putUChar("dbg", keep);
    p.end();
  }
  s_dbg = lvl;
}

static void ser_begin() {
  s_ser.setRxBufferSize(2048);
  s_ser.setTxBufferSize(4096);
  s_ser.begin(HCI_BAUD, SERIAL_8N1, s_rx, s_tx);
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
  s_rx = rx;
  s_tx = tx;
  s_ser.end();
  ser_begin();
  parse_reset();
  Serial.printf("Gespeichert: RX %d, TX %d\n", rx, tx);
  if (rx == 2 || rx == 8 || rx == 9 || tx == 2 || tx == 8 || tx == 9)
    Serial.println("Hinweis: 2, 8 und 9 sind Start-Pins (8 = LED, 9 = BOOT-Taste) - besser andere nehmen.");
}

// ---------------------------------------------------------------- USB-Befehle
static void usb_status() {
  uint32_t now = millis();
  Serial.printf("BT-Modul %s (Funkteil, HCI), Firmware %s\n", SOC_VERSION, g_fw_tag + strlen(TAG_PREFIX));
  Serial.printf("Leitung: UART1, RX %d (an TX des Panels), TX %d (an RX des Panels), %lu Baud\n", s_rx, s_tx,
                (unsigned long)HCI_BAUD);
  Serial.printf("Bluetooth-Controller: %s\n", s_ctrl_ok ? "laeuft" : "FEHLER beim Start");
  Serial.printf("Vom Panel: %lu Bytes, %lu Pakete, %lu Neuabgleiche, %lu nicht angenommen\n", (unsigned long)s_rx_bytes,
                (unsigned long)s_from_host, (unsigned long)s_sync_lost, (unsigned long)s_busy);
  Serial.printf("Zum Panel: %lu Bytes, %lu Pakete\n", (unsigned long)s_tx_bytes, (unsigned long)s_to_host);
  if (s_last_host_ms) Serial.printf("Panel: zuletzt vor %lu s\n", (unsigned long)((now - s_last_host_ms) / 1000));
  else Serial.println("Panel: noch nichts gehoert (Verdrahtung, Pins, BT-Modul im Panel eingeschaltet + Neustart?)");
  Serial.printf("Diagnose %u, Heap %u, Laufzeit %lu s\n", s_dbg, (unsigned)ESP.getFreeHeap(), (unsigned long)(now / 1000));
}
static void usb_help() {
  Serial.println("Befehle / commands:");
  Serial.println("  pins RX TX   Pins zum Panel setzen und speichern (ab Werk 20 21), z. B. pins 20 21");
  Serial.println("  status       Stand anzeigen");
  Serial.println("  debug 0|1|2  Zaehler alle 10 s: aus / bis Neustart / dauerhaft");
  Serial.println("  neustart     Modul neu starten (restart)");
}
static void usb_line(char *l) {
  while (*l == ' ') l++;
  int a = -1, b = -1;
  if (!strncmp(l, "pins", 4)) {
    if (sscanf(l + 4, "%d %d", &a, &b) == 2) set_pins(a, b);
    else Serial.printf("Pins: RX %d, TX %d - aendern mit: pins RX TX\n", s_rx, s_tx);
  } else if (!strncmp(l, "debug", 5)) {
    if (sscanf(l + 5, "%d", &a) == 1 && a >= 0 && a <= 2) set_debug((uint8_t)a);
    Serial.printf("Diagnose %u (0 aus, 1 bis Neustart, 2 dauerhaft)\n", s_dbg);
  } else if (!strcmp(l, "status")) {
    usb_status();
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
  Serial.begin(115200);   // USB (Befehle, Diagnose)
  Preferences p;
  if (p.begin("btmod", true)) {
    s_dbg = p.getUChar("dbg", 0) == 2 ? 2 : 0;
    int8_t rx = p.getChar("rx", 20), tx = p.getChar("tx", 21);
    if (pin_ok(rx) && pin_ok(tx) && rx != tx) {
      s_rx = rx;
      s_tx = tx;
    }
    p.end();
  }
  ser_begin();
  esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  s_ctrl_ok = esp_bt_controller_init(&cfg) == ESP_OK && esp_bt_controller_enable(ESP_BT_MODE_BLE) == ESP_OK &&
              esp_vhci_host_register_callback(&s_vhci) == ESP_OK;
  // Lief das Panel schon (Modul neu gestartet): "Hardware-Fehler" melden, damit der Host den Funkteil neu einrichtet
  static const uint8_t hw_err[] = {0x04, 0x10, 0x01, 0x00};
  if (s_ctrl_ok) s_ser.write(hw_err, sizeof(hw_err));
}

void loop() {
  uint32_t now = millis();
  usb_poll();
  while (s_ser.available()) {
    int ch = s_ser.read();
    if (ch < 0) break;
    s_rx_bytes++;
    s_byte_ms = now;
    host_byte((uint8_t)ch);
  }
  if (s_have && now - s_byte_ms > 50) sync_lost();   // Paket haengt mittendrin: Bytes fehlen
  static uint32_t dbg_ms = 0;
  if (s_dbg && now - dbg_ms > 10000) {
    dbg_ms = now;
    Serial.printf("[BT-Modul] vom Panel %lu Pakete, zum Panel %lu, Neuabgleiche %lu, nicht angenommen %lu, Heap %u\n",
                  (unsigned long)s_from_host, (unsigned long)s_to_host, (unsigned long)s_sync_lost,
                  (unsigned long)s_busy, (unsigned)ESP.getFreeHeap());
  }
  delay(1);
}
#endif   // SOC_BTMOD
