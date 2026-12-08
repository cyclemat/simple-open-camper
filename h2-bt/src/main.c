// Simple Open Camper – ESP32-H2 als Bluetooth-Funkteil des Panels (Beta)
//
// Reiner BLE-Controller: der NimBLE-Host im Panel (src/btmod_hci.cpp, "BT-Modul" Stufe 2) schickt HCI-Pakete (H4) ueber
// die UART-Leitung, der Controller des H2 antwortet direkt darauf. Pins, Baudrate und UART stehen in sdkconfig.defaults
// (Modul-TX 24, Modul-RX 23, 460800 Baud, ohne Flusskontrolle). Die Firmware selbst startet nur den Controller.
//
// Grundlage: ESP-IDF-Beispiel examples/bluetooth/nimble/hci/main/main.c
// SPDX-FileCopyrightText: 2015-2024 Espressif Systems (Shanghai) CO LTD
// SPDX-License-Identifier: Apache-2.0

#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_bt.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"

#ifndef CONFIG_BT_LE_HCI_INTERFACE_USE_UART
#error "HCI ueber UART muss eingeschaltet sein (sdkconfig.defaults)"
#endif

#define SOC_H2BT_VERSION "1.0.0"
// Kennung in der Firmware-Datei (wie bei den Satelliten): verhindert, dass sie versehentlich woanders aufgespielt wird
__attribute__((used)) const char g_fw_tag[] = "SOC-FW-TAG:h2bt:esp32h2";

static const char *TAG = "h2bt";

// Nach einem Neustart des H2 weiss der Host im Panel nichts davon: ein HCI-Hardware-Error-Event (H4: 04 10 01 00)
// laesst ihn neu aufsetzen (wie beim C3-Modul). Die UART dafuer kurz selbst oeffnen und vor dem Controller freigeben.
static void hello_panel(void) {
  const uart_port_t u = (uart_port_t)CONFIG_BT_LE_HCI_UART_PORT;
  uart_config_t c = {
      .baud_rate = CONFIG_BT_LE_HCI_UART_BAUD,
      .data_bits = UART_DATA_8_BITS,
      .parity = UART_PARITY_DISABLE,
      .stop_bits = UART_STOP_BITS_1,
      .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
      .source_clk = UART_SCLK_DEFAULT,
  };
  if (uart_driver_install(u, 256, 0, 0, NULL, 0) != ESP_OK) return;
  if (uart_param_config(u, &c) == ESP_OK &&
      uart_set_pin(u, CONFIG_BT_LE_HCI_UART_TX_PIN, CONFIG_BT_LE_HCI_UART_RX_PIN, UART_PIN_NO_CHANGE,
                   UART_PIN_NO_CHANGE) == ESP_OK) {
    static const uint8_t hw_err[] = {0x04, 0x10, 0x01, 0x00};
    uart_write_bytes(u, hw_err, sizeof hw_err);
    uart_wait_tx_done(u, pdMS_TO_TICKS(50));
  }
  uart_driver_delete(u);
}

void app_main(void) {
  esp_err_t r = nvs_flash_init();   // NVS braucht der Funkteil fuer die PHY-Kalibrierung
  if (r == ESP_ERR_NVS_NO_FREE_PAGES || r == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    r = nvs_flash_init();
  }
  if (r != ESP_OK) ESP_LOGE(TAG, "NVS: %s", esp_err_to_name(r));

  hello_panel();

  esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  r = esp_bt_controller_init(&cfg);
  if (r == ESP_OK) r = esp_bt_controller_enable(ESP_BT_MODE_BLE);
  if (r != ESP_OK) {
    ESP_LOGE(TAG, "Bluetooth-Controller startet nicht: %s", esp_err_to_name(r));
    return;
  }
  ESP_LOGW(TAG, "SOC H2-BT %s: BLE-Controller laeuft, HCI ueber UART%d (TX %d, RX %d, %d Baud)", SOC_H2BT_VERSION,
           CONFIG_BT_LE_HCI_UART_PORT, CONFIG_BT_LE_HCI_UART_TX_PIN, CONFIG_BT_LE_HCI_UART_RX_PIN,
           CONFIG_BT_LE_HCI_UART_BAUD);
}
