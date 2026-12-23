// Simple Open Camper – ESP32-H2 als Bluetooth-Funkteil des Panels (Beta)
//
// Reiner BLE-Controller: der NimBLE-Host im Panel (src/btmod_hci.cpp, "BT-Modul" Stufe 2) schickt HCI-Pakete (H4) ueber
// die UART-Leitung zum Panel (Modul-TX 24, Modul-RX 23, 460800 Baud, ohne Flusskontrolle).
//
// Seit H2 1.1.0 liegt dieses Programm zusammen mit der Zigbee-Firmware in EINER Datei (zigbee-h2/partitions_h2.csv:
// Zigbee = ota_0, dieses Programm = ota_1). Das Panel schaltet um:
//   Zigbee -> Bluetooth: JSON {"c":"mode","m":"bt"} an die Zigbee-Firmware
//   Bluetooth -> Zigbee: HCI-Herstellerbefehl 0xFFF0 mit den 4 Bytes "SOCZ" (H4: 01 F0 FF 04 53 4F 43 5A)
// Darum reicht dieses Programm die Pakete selbst durch (VHCI) statt die UART dem Controller zu ueberlassen: nur so sieht
// es den Umschaltbefehl. Startet es nach dem Umschalten nicht sauber (kein gueltiges HCI-Paket vom Panel bis zum
// naechsten Neustart), holt der Bootloader beim naechsten Start wieder die Zigbee-Firmware (Rollback).
//
// Grundlage: ESP-IDF-Beispiele examples/bluetooth/nimble/hci und bluetooth/hci/controller_vhci_ble_adv
// SPDX-FileCopyrightText: 2015-2024 Espressif Systems (Shanghai) CO LTD
// SPDX-License-Identifier: Apache-2.0

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_bt.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifndef CONFIG_BT_LE_HCI_INTERFACE_USE_RAM
#error "HCI muss ueber VHCI laufen (sdkconfig.defaults: CONFIG_BT_LE_HCI_INTERFACE_USE_RAM)"
#endif

// Kennung in der Firmware-Datei (wie bei den Satelliten): verhindert, dass sie versehentlich woanders aufgespielt wird
__attribute__((used)) const char g_fw_tag[] = "SOC-FW-TAG:h2bt:esp32h2";

#define HCI_UART UART_NUM_1
#define HCI_TX 24        // Modul-TX -> Panel (P4 GPIO 28 bzw. 32)
#define HCI_RX 23        // Modul-RX <- Panel
#define HCI_BAUD 460800  // gleich BTMOD_HCI_BAUD (src/btmod.h im Panel)

#define H4_CMD 0x01
#define H4_ACL 0x02
#define H4_EVT 0x04
#define OP_SOC_ZIGBEE 0xFFF0   // OGF 0x3F (Hersteller), OCF 0x3F0
#define OP_SOC_VERSION 0xFFE0  // Firmware-Version abfragen (wie beim C3-BT-Modul, src/btmod/btmod_main.cpp)

#define ZBD_BAUD 115200   // Zigbee-Leitung (Panel src/zb_direct.cpp); das H2-Update laeuft darueber, nicht ueber HCI

static const char *TAG = "h2bt";
static bool s_valid = false;   // erstes gueltiges HCI-Paket vom Panel gesehen -> Programm als gut markiert

static void to_panel(const uint8_t *p, size_t n) { uart_write_bytes(HCI_UART, p, n); }

// Controller -> Panel (Ereignisse, ACL): Paket inkl. H4-Typbyte
static int ctrl_rx(uint8_t *data, uint16_t len) {
  to_panel(data, len);
  return 0;
}
static void ctrl_ready(void) {}
static const esp_vhci_host_callback_t s_cb = {ctrl_ready, ctrl_rx};

static void to_zigbee(void) {
  const esp_partition_t *zb = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL);
  if (!zb || zb == esp_ota_get_running_partition()) {
    ESP_LOGE(TAG, "Kein Zigbee-Programm gefunden");
    return;
  }
  ESP_LOGW(TAG, "Wechsel zur Zigbee-Firmware");
  if (esp_ota_set_boot_partition(zb) == ESP_OK) {
    vTaskDelay(pdMS_TO_TICKS(50));
    esp_restart();
  }
}

// Hersteller-Befehl 0xFFE0 vom Panel selbst beantworten (der Controller kennt ihn nicht und lehnt ab – dann zeigte das
// Panel "aelter als 0.2.43"). Antwort wie beim C3-Modul: Command Complete, Status 0, Text "<Version> h2bt:esp32h2".
static void fw_answer(void) {
  uint8_t e[64];
  const char *tag = g_fw_tag + strlen("SOC-FW-TAG:");
  int l = snprintf((char *)e + 7, sizeof(e) - 7, "%s %s", esp_app_get_description()->version, tag);
  if (l < 0) l = 0;
  if (l > (int)sizeof(e) - 8) l = sizeof(e) - 8;
  e[0] = H4_EVT;
  e[1] = 0x0E;   // Command Complete
  e[2] = (uint8_t)(4 + l);
  e[3] = 1;      // Befehlsplaetze
  e[4] = OP_SOC_VERSION & 0xFF;
  e[5] = OP_SOC_VERSION >> 8;
  e[6] = 0x00;   // Status ok
  to_panel(e, 7 + l);
}

// Panel -> Controller: H4 zerlegen. Kaputte Bytes (z. B. JSON-Zeilen des Panels mit 115200 Baud, solange es noch
// Zigbee erwartet) werden einzeln verworfen, bis wieder ein gueltiger Paketanfang kommt.
static void rx_task(void *arg) {
  static uint8_t buf[4 + 1024];
  size_t have = 0, want = 1;
  int st = 0;   // 0 Typ, 1 Kopf, 2 Daten
  for (;;) {
    int n = uart_read_bytes(HCI_UART, &buf[have], want, pdMS_TO_TICKS(100));
    if (n <= 0) {
      if (have) {   // Paket haengt mittendrin -> verwerfen
        st = 0;
        have = 0;
        want = 1;
      }
      continue;
    }
    have += n;
    want -= n;
    if (want) continue;
    if (st == 0) {
      if (buf[0] == H4_CMD) want = 3;
      else if (buf[0] == H4_ACL) want = 4;
      else {
        have = 0;
        want = 1;
        continue;
      }
      st = 1;
      continue;
    }
    if (st == 1) {
      want = buf[0] == H4_CMD ? buf[3] : (size_t)(buf[3] | (buf[4] << 8));
      if (have + want > sizeof buf) {
        st = 0;
        have = 0;
        want = 1;
        continue;
      }
      st = 2;
      if (want) continue;
    }
    // komplettes Paket
    if (buf[0] == H4_CMD && (buf[1] | (buf[2] << 8)) == OP_SOC_ZIGBEE && buf[3] == 4 && !memcmp(&buf[4], "SOCZ", 4)) {
      static const uint8_t done[] = {H4_EVT, 0x0E, 0x04, 0x01, OP_SOC_ZIGBEE & 0xFF, OP_SOC_ZIGBEE >> 8, 0x00};
      to_panel(done, sizeof done);
      uart_wait_tx_done(HCI_UART, pdMS_TO_TICKS(50));
      to_zigbee();
    } else if (buf[0] == H4_CMD && (buf[1] | (buf[2] << 8)) == OP_SOC_VERSION) {
      fw_answer();
    } else if (!s_valid && !(buf[0] == H4_CMD && buf[1] == 0x03 && buf[2] == 0x0C)) {
      // vor dem ersten HCI-Reset des Hosts nichts durchreichen (Datenmuell sieht zufaellig wie ein Paket aus)
    } else if (buf[0] == H4_ACL && have - 5 > 251) {
      // groesser als ein BLE-ACL-Paket sein kann -> Muell (der Controller wuerde daran haengen bleiben)
    } else {
      if (!s_valid) {
        s_valid = true;
        esp_ota_mark_app_valid_cancel_rollback();   // Panel spricht Bluetooth mit uns -> kein Rueckfall mehr
      }
      esp_vhci_host_send_packet(buf, have);
    }
    st = 0;
    have = 0;
    want = 1;
  }
}

// ---------------------------------------------------------------- H2-Firmware-Update (Zigbee-Bereich schreiben)
// Das Panel kann den laufenden (Zigbee-)Bereich nicht selbst schreiben. Darum setzt die Zigbee-Firmware einen Merker
// (NVS "h2upd"/"pend") und bootet in dieses Programm. Hier empfangen wir das Zigbee-Abbild ueber die Leitung (jetzt
// 115200 Baud + JSON, nicht HCI) und schreiben den Zigbee-Bereich (ota_0), dann zurueck. Protokoll: src/zb_direct.cpp.
static uint32_t ms_now(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static bool upd_pending(void) {
  nvs_handle_t h;
  uint8_t pend = 0;
  if (nvs_open("h2upd", NVS_READONLY, &h) == ESP_OK) {
    nvs_get_u8(h, "pend", &pend);
    nvs_close(h);
  }
  return pend != 0;
}
static void upd_clear(void) {
  nvs_handle_t h;
  if (nvs_open("h2upd", NVS_READWRITE, &h) == ESP_OK) {
    nvs_erase_key(h, "pend");
    nvs_commit(h);
    nvs_close(h);
  }
}

static void link_send(const char *s) { uart_write_bytes(HCI_UART, s, strlen(s)); }

// Eine JSON-Zeile (bis '\n') lesen. Rueckgabe: Laenge, oder -1 bei Zeitueberschreitung ohne vollstaendige Zeile.
static int link_read_line(char *buf, size_t max, uint32_t timeout_ms) {
  size_t n = 0;
  uint32_t t0 = ms_now();
  for (;;) {
    uint8_t ch;
    int k = uart_read_bytes(HCI_UART, &ch, 1, pdMS_TO_TICKS(50));
    if (k == 1) {
      if (ch == '\n' || ch == '\r') {
        if (n) {
          buf[n] = 0;
          return (int)n;
        }
      } else if (n < max - 1) {
        buf[n++] = ch;
      }
    } else if (ms_now() - t0 > timeout_ms) {
      buf[n] = 0;
      return -1;
    }
  }
}

// Genau `size` Bytes von der Leitung in den OTA-Bereich schreiben. NULL = ok, sonst Fehlertext.
static const char *fw_recv(esp_ota_handle_t h, size_t size) {
  static uint8_t buf[1024];
  size_t got = 0;
  uint32_t last = ms_now();
  while (got < size) {
    size_t want = size - got > sizeof buf ? sizeof buf : size - got;
    int n = uart_read_bytes(HCI_UART, buf, want, pdMS_TO_TICKS(300));
    if (n <= 0) {
      if (ms_now() - last > 20000) return "Zeitueberschreitung beim Empfang";
      continue;
    }
    if (esp_ota_write(h, buf, (size_t)n) != ESP_OK) return "Schreiben fehlgeschlagen";
    got += (size_t)n;
    last = ms_now();
  }
  return NULL;
}

// Wird nur aufgerufen, wenn der Update-Merker gesetzt ist. Kehrt nie zurueck (startet immer neu).
static void run_update_receiver(void) {
  uart_set_baudrate(HCI_UART, ZBD_BAUD);   // Leitung auf die Zigbee-Baudrate, JSON statt HCI
  uart_flush_input(HCI_UART);
  esp_ota_mark_app_valid_cancel_rollback();   // wir laufen bewusst hier -> kein Rueckfall
  const esp_partition_t *zb = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL);
  ESP_LOGW(TAG, "H2-Update: warte auf das Zigbee-Abbild (115200 Baud)");
  uint32_t start = ms_now(), last_wait = 0;
  static char line[256];
  for (;;) {
    uint32_t t = ms_now();
    if (t - start > 150000) {   // ~2,5 min nichts empfangen -> Abbruch; Zigbee-Bereich ist unberuehrt -> zurueck dorthin
      upd_clear();
      if (zb) esp_ota_set_boot_partition(zb);
      vTaskDelay(pdMS_TO_TICKS(50));
      esp_restart();
    }
    if (t - last_wait > 1000) {   // dem Panel melden, dass wir bereit sind
      last_wait = t;
      link_send("{\"t\":\"fwwait\"}\n");
    }
    int len = link_read_line(line, sizeof line, 300);
    if (len <= 0 || !strstr(line, "fwupd")) continue;
    char *sp = strstr(line, "\"size\":");
    size_t size = sp ? (size_t)strtoul(sp + 7, NULL, 10) : 0;
    if (!zb || size < 100 * 1024 || size > zb->size) {
      link_send("{\"t\":\"fwerr\",\"e\":\"ungueltige Groesse\"}\n");
      continue;   // noch nichts geschrieben -> weiter warten
    }
    esp_ota_handle_t h;
    if (esp_ota_begin(zb, size, &h) != ESP_OK) {   // ab hier ist der Zigbee-Bereich angefasst
      link_send("{\"t\":\"fwerr\",\"e\":\"OTA-Start fehlgeschlagen\"}\n");
      upd_clear();                                 // Boot bleibt bei uns (ota_1) -> Bluetooth startet, Nutzer per USB neu
      vTaskDelay(pdMS_TO_TICKS(50));
      esp_restart();
    }
    link_send("{\"t\":\"fwrdy\"}\n");
    const char *err = fw_recv(h, size);
    if (err) {
      esp_ota_abort(h);
      char m[96];
      snprintf(m, sizeof m, "{\"t\":\"fwerr\",\"e\":\"%s\"}\n", err);
      link_send(m);
      upd_clear();
      vTaskDelay(pdMS_TO_TICKS(50));
      esp_restart();
    }
    if (esp_ota_end(h) != ESP_OK) {
      link_send("{\"t\":\"fwerr\",\"e\":\"Abbild ungueltig\"}\n");
      upd_clear();
      vTaskDelay(pdMS_TO_TICKS(50));
      esp_restart();
    }
    link_send("{\"t\":\"fwok\"}\n");
    uart_wait_tx_done(HCI_UART, pdMS_TO_TICKS(200));
    esp_ota_set_boot_partition(zb);   // -> neues Zigbee-Programm
    upd_clear();
    vTaskDelay(pdMS_TO_TICKS(100));
    esp_restart();
  }
}

void app_main(void) {
  esp_err_t r = nvs_flash_init();   // NVS (gemeinsam mit der Zigbee-Firmware) braucht der Funkteil fuer die PHY-Kalibrierung
  if (r != ESP_OK) ESP_LOGE(TAG, "NVS: %s", esp_err_to_name(r));   // nie loeschen – gehoert auch der Zigbee-Firmware

  uart_config_t c = {
      .baud_rate = HCI_BAUD,
      .data_bits = UART_DATA_8_BITS,
      .parity = UART_PARITY_DISABLE,
      .stop_bits = UART_STOP_BITS_1,
      .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
      .source_clk = UART_SCLK_DEFAULT,
  };
  if (uart_driver_install(HCI_UART, 4096, 8192, 0, NULL, 0) != ESP_OK || uart_param_config(HCI_UART, &c) != ESP_OK ||
      uart_set_pin(HCI_UART, HCI_TX, HCI_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    ESP_LOGE(TAG, "UART laesst sich nicht einrichten");
    return;
  }

  if (upd_pending()) {   // das Panel will den Zigbee-Bereich aktualisieren -> hier empfangen, kein Bluetooth starten
    run_update_receiver();   // kehrt nie zurueck (startet immer neu)
    return;
  }

  esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  r = esp_bt_controller_init(&cfg);
  if (r == ESP_OK) r = esp_bt_controller_enable(ESP_BT_MODE_BLE);
  if (r == ESP_OK) r = esp_vhci_host_register_callback(&s_cb);
  if (r != ESP_OK) {
    ESP_LOGE(TAG, "Bluetooth-Controller startet nicht: %s", esp_err_to_name(r));
    return;
  }
  xTaskCreate(rx_task, "hci_rx", 4096, NULL, 20, NULL);

  // Nach einem Neustart des H2 weiss der Host im Panel nichts davon: ein HCI-Hardware-Error-Event laesst ihn neu
  // aufsetzen (wie beim C3-Modul)
  static const uint8_t hw_err[] = {H4_EVT, 0x10, 0x01, 0x00};
  to_panel(hw_err, sizeof hw_err);
  ESP_LOGW(TAG, "SOC H2-BT %s: BLE-Controller laeuft, HCI ueber UART%d (TX %d, RX %d, %d Baud)",
           esp_app_get_description()->version,
           HCI_UART, HCI_TX, HCI_RX, HCI_BAUD);
}
