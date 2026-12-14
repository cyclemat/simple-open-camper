# Waveshare ESP32-S3-Touch-LCD-7 (7" mit 800 × 480, ohne „B“)

Kürzel **WS-S3-7** · Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `waveshare-7-800`, im
[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „Waveshare 7" mit 800 × 480 (ohne B, Beta)“ ·
Bezugsquelle: [bei Amazon](https://link.amazon/B09RoDgOg)

[← Board-Infos](Board-Infos)

> 💡 **Läuft, aber wir empfehlen ein Panel mit ESP32-P4.** Dieses Panel hat einen ESP32-S3: Der interne Speicher ist
> knapp, WLAN und Bluetooth teilen sich einen Funkteil, und nicht alle Module laufen gleichzeitig. Auf dem P4 wird
> hauptsächlich entwickelt und getestet – neue Funktionen kommen dort zuerst und laufen dort am zuverlässigsten.
> Am besten das **[CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4)**, siehe
> [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

Nicht zu verwechseln mit dem **[7B](Board-Waveshare-7B)** (1024 × 600). Innen ist es fast wie das
[4.3B](Board-Waveshare-43B) gebaut (gleiche Bildschirm-Anschlüsse, Touch und IO-Erweiterung CH422G). Die Firmware des
7B läuft darauf **nicht**.

## Steckbrief

| | |
|---|---|
| Chip | ESP32-S3 (Modul ESP32-S3-WROOM-1-N16R8), 2 Kerne, 240 MHz – wie das 7B |
| Speicher | 16 MB Flash, 8 MB PSRAM |
| Display | 7" IPS, **800 × 480**, paralleles RGB, Touch GT911 (5 Punkte) |
| Versorgung | USB-C 5 V; Anschluss für einen 3,7-V-Akku |
| RS485 | GPIO 15/16, Senden/Empfangen schaltet von selbst um |
| CAN | eingebauter Transceiver auf GPIO 20/19 – **dieselben Pins wie USB** |
| Weiteres | SD-Karte, I²C-Anschluss, USB-UART-Buchse |

**Was drin ist:** die Panel-Oberfläche in 800 × 480, alle Module des 7B – Bluetooth-Geräte, Batterien, Victron,
Cerbo GX, Truma, Satelliten … – und die [GX Display Emulation](GX-Display-Emulation).

**Was fehlt bzw. anders ist:** Helligkeit nur an/aus (die IO-Erweiterung kann kein PWM), keine Akku-Anzeige.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display RGB | wie beim [7B](Board-Waveshare-7B): PCLK 7, DE 5, HSYNC 46, VSYNC 3, Daten 0–2, 10, 14, 17, 18, 21, 38–42, 45, 47, 48 | 16 MHz, ca. 40 Hz |
| I²C | SDA **8**, SCL **9** | Touch GT911, IO-Erweiterung CH422G |
| Touch-INT | **4** | |
| microSD (SPI) | MOSI **11**, SCK **12**, MISO **13** | CS über EXIO4 |
| RS485 | RX **16**, TX **15** | vorbelegt, Modul ab Werk aus |
| USB / CAN | **19/20** | ab Werk USB; mit eingeschaltetem CAN: TX **20**, RX **19** (Umschaltung über EXIO5) |
| Konsole UART0 | **43/44** | USB-UART-Buchse |

**IO-Erweiterung CH422G:** EXIO1 Touch-Reset · EXIO2 Licht an/aus · EXIO3 LCD-Reset · EXIO4 SD-CS · EXIO5 USB/CAN
(low = USB, high = CAN).

## Für eigene Geräte

- **RS485** für Satelliten und Modbus-Geräte: vorbelegt auf GPIO 15/16, einschalten in der Weboberfläche unter
  **RS485 / CAN**.
- **CAN** *(Beta)*: Der eingebaute Anschluss liegt auf den USB-Pins. Solange CAN läuft, ist die Buchse **„USB“** (USB des
  ESP32-S3) ohne Funktion. **Flashen und Log gehen weiter über die USB-UART-Buchse** (GPIO 43/44), Updates auch über
  die Weboberfläche. Ab Werk aus; einschalten unter **RS485 / CAN** (mit Rückfrage).
- **LIN** (Truma, Alde): **keine freien Pins voreingestellt** – GPIO 15/16 (beim 7B die UART-Leiste) sind hier RS485.
  Freie Pins in der Weboberfläche unter Gas/Heizung selbst eintragen.

## Rückmeldung

An einem echten Gerät ist noch **nichts getestet** – Rückmeldungen bitte als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte).

Quelle der Werte: Waveshares Beispiele zum ESP32-S3-Touch-LCD-7 (u. a. `07_TWAIreceive` für die USB/CAN-Umschaltung).
