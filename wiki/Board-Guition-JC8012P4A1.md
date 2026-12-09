# Guition JC8012P4A1 (10,1", ESP32-P4)

Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `guition-jc8012` (Englisch: `guition-jc8012-en`),
im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „Guition JC8012P4A1 10,1" (Beta)“

[← Board-Infos](Board-Infos)

## Steckbrief

| | |
|---|---|
| Chip | ESP32-P4 mit Funkchip ESP32-C6 (WLAN 6, BLE 5) |
| Speicher | 16 MB Flash, PSRAM |
| Display | 10,1" IPS, 800 × 1280 **hochkant eingebaut** – die Oberfläche läuft **quer mit 1280 × 800** (die Firmware dreht das Bild), MIPI-DSI 2 Lanes (Treiber JD9365) |
| Touch | GSL3680 |
| Weiteres | SD-Karte, Ton-Codec ES8311 (noch nicht genutzt) |

## Board-Versionen

Ab Werk ist die Firmware auf die **V2** eingestellt. Bei einer **V1** in der Weboberfläche unter
**Einstellungen → Info → Board** umstellen (das WLAN läuft dabei weiter, das Panel startet neu).

Die **V3** hat einen ESP32-P4 der neueren **Chip-Revision v3.x** und braucht eine eigene Firmware:
**`guition-jc8012-r3`** (im Online-Flasher „Guition JC8012P4A1 10,1" V3“) *(Beta, ungetestet)*. Auf einer V3 startet
`guition-jc8012` nicht – und umgekehrt. Für die Anzeige nimmt sie dieselben Werte wie die V2 (noch nicht geprüft).

**Steht das Bild auf dem Kopf?** Die Drehrichtung ist noch nicht an einem Gerät geprüft – bitte melden.

## Touch-Chip GSL3680

Der GSL3680 braucht bei jedem Start eine Firmware-Tabelle des Herstellers. Für diese Tabelle gibt es keine Lizenz,
deshalb liegt sie **nicht im Quellcode**: Beim Bauen lädt `tools/fetch_gsl3680.py` sie aus Guitions Paket
`guition/esp_lcd_touch_gsl3680` (Espressif Component Registry). Fehlt sie, baut die Firmware trotzdem, der Touch
bleibt dann aus (Einstellungen → Info zeigt „GSL3680: Tabelle fehlt im Build“).

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display | MIPI-DSI, LCD-Reset **27** | LDO3 2,5 V (MIPI) |
| Hintergrundlicht | **23** (PWM 1 kHz) | |
| Touch GSL3680 | I²C SDA **7**, SCL **8** (Adresse 0x40), INT **21**, Reset **22** | |
| Funkchip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, Reset **54** | |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | angenommen (Standard-Pins des P4), ungeprüft |

## Noch nicht drin

- Victron-Übersicht als ganze Seite (gibt es bisher nur für 1024 × 600 und 800 × 480)
- Bildschirmfoto (bei gedrehtem Bild aus)
- Ton (ES8311), Zigbee-Steckplatz, Akkumessung

## Rückmeldung

Bitte alles (Bild, Drehrichtung, Touch, Licht, WLAN, Bluetooth, SD-Karte) als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) melden – am besten mit Foto der Rückseite
(Versionsangabe).

Quelle der Display-Werte: ESPHome `mipi_dsi/models/guition.py` (MIT-Lizenz); Ablauf des Touch-Treibers nach
`guition/esp_lcd_touch_gsl3680` (MIT, eigene Umsetzung).
