# Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (rund 4")

Kürzel **WS-P4-4C** · Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `waveshare-p4-4c`
(Chip-Revision v3.x) bzw. `waveshare-p4-4c-r1` (ältere Chips v1.x), im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „Waveshare 4" rund (ESP32-P4, Beta)“ bzw. „… älterer Chip v1.x (Beta)“ · Bezugsquelle: [bei Amazon](https://link.amazon/B0jhvEjNU)

[← Board-Infos](Board-Infos)

## Steckbrief

| | |
|---|---|
| Chip | ESP32-P4 mit Funkchip ESP32-C6 (WLAN 6, BLE 5) |
| Speicher | 32 MB PSRAM, 32 MB Flash |
| Display | rund 4" IPS, **720 × 720**, MIPI-DSI 2 Lanes (Treiber JD9365) |
| Touch | GT911 (ohne INT/Reset-Leitung) |
| Weiteres | SD-Karte, Ton-Codec ES8311 (noch nicht genutzt) |

**Oberfläche wie beim runden 1,46"-Panel**, nur doppelt so groß: eine große runde Kachel je Bildschirm,
**links/rechts wischen** = nächstes Gerät, **hoch/runter wischen** = Werte des Geräts einzeln und groß, antippen =
schalten. Kein Einstellungsmenü am Display – eingerichtet wird im Browser (eigenes WLAN mit Captive Portal unter
4.3.2.1). Kein Drehknopf, kein LED-Ring.

**Zwei Firmware-Dateien wegen der Chip-Revision:** Waveshares Beispiele sind auf den ESP32-P4 der **Revision v3.x**
eingestellt, es gibt aber auch Boards mit älterem Chip – für v3.x `panel-waveshare-p4-4c.bin` (Umgebung
`waveshare-p4-4c`, eigener Ordner `p4-rund4/` mit eigenem Framework), für den **älteren Chip v1.x**
`panel-waveshare-p4-4c-r1.bin` (Umgebung `waveshare-p4-4c-r1` in `p4-sock32/`). Welche Revision drin ist, zeigt
`esptool` beim Verbinden („Chip is ESP32-P4 (revision v3.1)“); startet die eine Datei nicht, die andere nehmen.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display | MIPI-DSI, LCD-Reset **27** | LDO3 2,5 V (MIPI) |
| Hintergrundlicht | **26** (PWM 5 kHz, invertiert) | |
| Touch GT911 | I²C SDA **7**, SCL **8** | |
| Funkchip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, Reset **54** | Standardbelegung von Espressif (Waveshares Beispiele setzen keine eigenen) |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | Versorgung über LDO4 |
| Konsole UART0 | **37/38** | |

## Für eigene Geräte

- Die Buchsen sind **noch nicht aus dem Schaltplan geprüft** – LIN, RS485 usw. haben keine Vorbelegung, Pins in der
  Weboberfläche selbst eintragen.
- **Zigbee-Funkmodul:** kein Steckplatz; denkbar über die UART-Buchse, noch nicht vorgesehen.
- **Ton:** der ES8311-Codec muss eigens angesteuert werden – noch nicht drin.
- **CAN** *(Beta)*: über einen externen Transceiver (z. B. SN65HVD230, 3,3 V) an freien Pins – Pins in der Weboberfläche unter **RS485 / CAN** eintragen, ab Werk aus.

## Rückmeldung

Meldet das Panel „Funkchip antwortet nicht“, bitte als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) melden – ebenso alles andere (Bild, Touch,
Licht, WLAN, Bluetooth, SD-Karte).

Quelle der Werte: Waveshare-BSP `esp32_p4_wifi6_touch_lcd_xc` (Apache-2.0).
