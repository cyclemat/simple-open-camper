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

#include <string.h>
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_bt.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifndef CONFIG_BT_LE_HCI_INTERFACE_USE_RAM
#error "HCI muss ueber VHCI laufen (sdkconfig.defaults: CONFIG_BT_LE_HCI_INTERFACE_USE_RAM)"
#endif

#define SOC_H2BT_VERSION "1.1.0"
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
  ESP_LOGW(TAG, "SOC H2-BT %s: BLE-Controller laeuft, HCI ueber UART%d (TX %d, RX %d, %d Baud)", SOC_H2BT_VERSION,
           HCI_UART, HCI_TX, HCI_RX, HCI_BAUD);
}
