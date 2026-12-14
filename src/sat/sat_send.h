// Satellit: Werte verschicken – MQTT (mit Home-Assistant-Discovery), UDP und Bluetooth-Werbepakete
#pragma once
#include <Arduino.h>

void sat_send_begin();            // nach WLAN-Start; Einstellungen aus g_sat
void sat_send_loop();             // aus loop(), etwa jede Sekunde arbeiten
void sat_fw_boot_check();         // ganz am Anfang von setup(): Absturz-Schutz (Kabel-Updater), Kennung merken
void sat_fw_boot_loop();          // aus loop(): Start nach 60 s als gelungen werten
void sat_send_reconfigure();      // nach geaenderten Einstellungen: Verbindungen neu aufbauen

bool sat_mqtt_connected();
String sat_mqtt_status();
uint32_t sat_udp_sent();          // gesendete UDP-Pakete (fuer die Statusanzeige)
uint32_t sat_adv_count();         // Geraete in der Bluetooth-Rotation
String sat_ble_name_now();        // "Satellite-<MAC>"
uint32_t sat_send_panel_hb_ms();   // letztes Lebenszeichen des Panels per UDP (millis, 0 = nie)
bool sat_send_udp_on();            // UDP-Empfang laeuft
void sat_send_adv_suspend(bool on);   // Einrichtungsmodus: normale Werbepakete pausieren
uint32_t sat_cmd_count();         // angenommene Schaltbefehle (UDP/Bluetooth)
String sat_rs485_status();        // Kabel (RS485): "" = aus, sonst Statustext
bool sat_rs485_connected();       // das Panel hat in den letzten 30 s abgefragt
int sat_rs485_uart_count();       // Zahl der Hardware-UARTs des Chips
