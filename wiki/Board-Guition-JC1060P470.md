# Guition JC1060P470 (7", ESP32-P4)

Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `guition-jc1060` (Englisch: `guition-jc1060-en`),
im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „Guition JC1060P470 7" (Beta)“

[← Board-Infos](Board-Infos)

## Steckbrief

| | |
|---|---|
| Chip | ESP32-P4 mit Funkchip ESP32-C6 (WLAN 6, BLE 5) |
| Speicher | 16 MB Flash, PSRAM |
| Display | 7" IPS, **1024 × 600**, MIPI-DSI 2 Lanes (Treiber JD9165) |
| Touch | GT911 |
| Weiteres | SD-Karte, Ton-Codec ES8311 (noch nicht genutzt) |

Oberfläche wie beim CrowPanel Advanced 7" (gleiche Bildgröße), mit Einstellungen am Display und im Browser.

## Board-Versionen

Den JC1060P470 gibt es in mehreren Ausführungen. Die Firmware ist ab Werk auf die **V2** eingestellt (seit 2026,
„V2“ hinter der Materialnummer auf der Rückseite). Bei einer **V1** bleibt das Bild weiß mit Rauschen oder der Touch
trifft nicht – dann in der Weboberfläche unter **Einstellungen → Info → Board** umstellen (das WLAN läuft dabei
weiter, das Panel startet neu):

| Auswahl | Board |
|---|---|
| Guition JC1060P470 7" (V2) | neue Ausführung mit anderem Panel (ab Werk) |
| Guition JC1060P470 7" (V1, schwarze Platine) | JC1060P470C_I_W_Y |
| Guition JC1060P470 7" (V1, gelbe Platine) | JC1060P470C_I_W – Touch in X und Y gespiegelt |

Hat dein Board einen ESP32-P4 der **Chip-Revision v3.x** (zeigt `esptool` beim Verbinden), startet diese Firmware
nicht – bitte als Issue melden, dann kommt eine eigene Fassung dafür.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display | MIPI-DSI, LCD-Reset **0** | LDO3 2,5 V (MIPI) |
| Hintergrundlicht | **23** (PWM 1 kHz) | |
| Touch GT911 | I²C SDA **7**, SCL **8**, INT **21**, Reset **22** | |
| Funkchip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, Reset **54** | SDIO-Takt gedrosselt: V1 20 MHz, V2 10 MHz |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | angenommen (Standard-Pins des P4), ungeprüft |
| BOOT-Taste | **35** | |

## Für eigene Geräte

- **Zigbee-Funkmodul:** kein Steckplatz.
- **Ton:** der ES8311-Codec ist noch nicht angesteuert.
- **Akkumessung:** nicht vorhanden.
- RS485, LIN, CAN: Pins in der Weboberfläche selbst eintragen (keine Vorbelegung).

## Rückmeldung

Bitte alles (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte) als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) melden – am besten mit Foto der Rückseite
(Versionsangabe).

Quelle der Display-Werte: ESPHome `mipi_dsi/models/guition.py` (MIT-Lizenz).
