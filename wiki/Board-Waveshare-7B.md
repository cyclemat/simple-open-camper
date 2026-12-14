# Waveshare ESP32-S3-Touch-LCD-7B

Kürzel **WS-S3-7B** · Stand: **getestet** · Firmware `waveshare-7b`, im
[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „Waveshare 7" (7B)“ · Bezugsquelle:
[bei Amazon](https://www.amazon.de/dp/B0FDQXKFJ5)

[← Board-Infos](Board-Infos)

> 💡 **Läuft, aber wir empfehlen ein Panel mit ESP32-P4.** Dieses Panel hat einen ESP32-S3: Der interne Speicher ist
> knapp, WLAN und Bluetooth teilen sich einen Funkteil, und nicht alle Module laufen gleichzeitig. Auf dem P4 wird
> hauptsächlich entwickelt und getestet – neue Funktionen kommen dort zuerst und laufen dort am zuverlässigsten.
> Am besten das **[CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4)**, siehe
> [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

## Steckbrief

| | |
|---|---|
| Chip | ESP32-S3, 2 Kerne Xtensa LX7, 240 MHz; interner RAM 512 KB (im Betrieb ~45 KB frei) |
| Speicher | 8 MB PSRAM (Octal, 80 MHz), 16 MB Flash |
| Funk | im Chip selbst (WLAN 4, BLE 5) |
| Display | 7", 1024 × 600, paralleles RGB (Bildwiederholrate 25 Hz) |
| Touch | GT911 |
| IO-Erweiterung | CH32V003 (I²C 0x24): Touch-Reset, Licht (PWM), LCD-Reset, SD-CS, USB/CAN-Umschaltung, Akkumessung |
| Weiteres | microSD, Uhrenchip, Akkuanschluss mit Spannungsmessung, CAN-Transceiver, RS485-Wandler |

> ⚠️ **Nicht alles einbauen:** Der interne RAM ist knapp. Nur die Module einbauen und einschalten, die du brauchst –
> Einzelheiten unter [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display RGB | PCLK **7**, DE **5**, HSYNC **46**, VSYNC **3** | |
| Display-Daten | B0–B4 **14, 38, 18, 17, 10** · G0–G5 **39, 0, 45, 48, 47, 21** · R0–R4 **1, 2, 42, 41, 40** | |
| I²C | SDA **8**, SCL **9** | Touch GT911, IO-Erweiterung CH32V003 (0x24) |
| Touch-INT | **4** | Reset über EXIO1 |
| microSD (SPI) | MOSI **11**, SCK **12**, MISO **13** | CS über EXIO4 |
| USB / CAN | **19/20** | ab Werk USB; mit eingeschaltetem CAN: TX **20**, RX **19** (Umschaltung über EXIO5) |
| UART-Leiste | **15/16** | Schalter „UART“: frei (LIN-Vorbelegung 15 RX / 16 TX); Schalter „RS485“: RS485-Wandler |
| Konsole UART0 | **43/44** | Flashen und Log (USB-C „UART“) |
| Flash/PSRAM | 26–37 | nicht verwenden |

**IO-Erweiterung CH32V003:** EXIO1 Touch-Reset · EXIO2 Licht an/aus · EXIO3 LCD-Reset · EXIO4 SD-CS · EXIO5 USB/CAN
(low = USB, high = CAN) · EXIO6 LCD-Versorgung · PWM-Register für die Helligkeit · ADC für die Akkuspannung (Teiler 3:1).

## Für eigene Geräte

- **UART-Stiftleiste GPIO 15/16** – reicht für **ein** Gerät: Schalter auf „UART“ für LIN (Truma/Alde), Hobby oder
  Votronic, Schalter auf „RS485“ für den eingebauten RS485-Wandler.
- **GPIO 6** ist frei; ob er herausgeführt ist, ist nicht geprüft.
- **CAN** *(Beta)*: eingebauter Transceiver auf GPIO 20 (TX) / 19 (RX). Diese Pins gehören zur Buchse **„USB“** (USB des
  ESP32-S3) – solange CAN läuft, ist diese Buchse ohne Funktion. **Flashen und Log gehen weiter über die Buchse
  „UART“** (USB-Seriell-Wandler an GPIO 43/44), Updates auch über die Weboberfläche. Ab Werk aus; einschalten in der
  Weboberfläche unter **RS485 / CAN** (mit Rückfrage).

## Quellen

Pins nach Waveshares Beispielen und Wiki zum ESP32-S3-Touch-LCD-7B (u. a. Beispiel `04_CAN` für die USB/CAN-Umschaltung).
