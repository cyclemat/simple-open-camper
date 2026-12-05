# Elecrow CrowPanel Advanced 5" (ESP32-P4)

Kürzel **EC-P4-5-V1.0** · Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `crowpanel-p4-5`
(Ordner `p4-sock32/`, Datei `panel-crowpanel-p4-5.bin`), im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
„CrowPanel Advanced 5" (Beta)“ · Bezugsquelle: [bei Amazon](https://link.amazon/B0dm5UhlV)

[← Board-Infos](Board-Infos)

> Nicht verwechseln mit dem **CrowPanel Advance 7" mit 800 × 480** – das hat einen ESP32-S3 und eine eigene Firmware:
> [CrowPanel Advance 7" (S3)](Board-CrowPanel-Advance-7-S3).

## Steckbrief

| | |
|---|---|
| Chip | ESP32-P4, 2 Kerne RISC-V, 400 MHz; interner RAM 768 KB |
| Speicher | 32 MB PSRAM, 16 MB Flash |
| Funk | eigener Funkchip **ESP32-C6** (WLAN 6, BLE 5) per SDIO |
| Display | 5" IPS, **800 × 480**, **paralleles RGB (16 Bit)** statt MIPI-DSI |
| Touch | GT911 |
| Licht und Verstärker | über den Hilfs-Controller **STC8** (I²C 0x2F): Register 0x20 = Licht 0–100 %, 0x1A = Verstärker |
| Akku | Anschluss J3 (3,7 V); das 5" misst ihn selbst über den STC8 – die Spannung steht oben in der Leiste |

**Was drin ist:** die Panel-Oberfläche für 800 × 480 (3 × 3 Kacheln je Seite statt 5 × 4), alle Module des 7". Der
Editor stellt sich auf die Größe des Panels ein.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display RGB | PCLK **3**, DE **2**, HSYNC **40**, VSYNC **41**, Daten **4–19** | B0–B4 = 8, 7, 6, 5, 4 · G0–G5 = 14, 13, 12, 11, 10, 9 · R0–R4 = 19, 18, 17, 16, 15 |
| Touch GT911 | I²C SDA **45**, SCL **46**, INT **42**, Reset **36** | derselbe Bus wie der STC8 |
| Funkchip ESP32-C6 (SDIO) | CLK **53**, CMD **54**, D0–D3 **52/51/50/49**, Reset **20** | deshalb keine Akkumessung an GPIO 49 |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | |
| Ton (I²S) | **21–23** | Verstärker über den STC8 |
| Konsole UART0 | **37/38** | Flashen und Log |
| Zigbee-Funkmodul (H2) | Steckplatz wie beim 7", aber **31 TX / 32 RX** | |
| LIN (Truma/Alde) – Vorbelegung | UART-Buchse **48 RX / 47 TX** | DIP-Schalter auf UART stellen |

## Für eigene Geräte

- **UART-Buchse:** GPIO 48 (RX) / 47 (TX) wie beim 7" – für LIN, RS485-Wandler, Hobby oder Votronic. Den
  DIP-Schalter auf UART stellen.
- Weitere Pins der Steckleisten sind **noch nicht geprüft**.
- **CAN** *(Beta)*: über einen externen Transceiver (z. B. SN65HVD230, 3,3 V) an freien Pins – Pins in der Weboberfläche unter **RS485 / CAN** eintragen, ab Werk aus.

## Rückmeldung

Wer eins hat: bitte ausprobieren und als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) melden
(Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte, Ton).

Quelle der Werte: Elecrows Repository zum 5" (Schaltplan V1.0, Beispiele Lesson07) – nur die Werte übernommen.
