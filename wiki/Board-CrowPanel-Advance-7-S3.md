# Elecrow CrowPanel Advance 7" mit 800 × 480 (ESP32-S3)

Kürzel **EC-S3-7-V1.5** · Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `crowpanel-s3-7`, im
[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „CrowPanel Advance 7" mit ESP32-S3 (Beta)“ ·
Bezugsquelle: [bei Amazon](https://link.amazon/B06Ek5hg3)

[← Board-Infos](Board-Infos)

> 💡 **Läuft, aber wir empfehlen ein Panel mit ESP32-P4.** Dieses Panel hat einen ESP32-S3: Der interne Speicher ist
> knapp, WLAN und Bluetooth teilen sich einen Funkteil, und nicht alle Module laufen gleichzeitig. Auf dem P4 wird
> hauptsächlich entwickelt und getestet – neue Funktionen kommen dort zuerst und laufen dort am zuverlässigsten.
> Am besten das **[CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4)**, siehe
> [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

> ⚠️ **Vorsicht Verwechslung:** Elecrow verkauft unter fast gleichem Namen ein 7"-Panel mit 800 × 480 (Modell
> DIS02170A, „CrowPanel Advance 7.0 HMI ESP32 AI Display“). Es sieht aus wie ein großes 5", hat aber **keinen
> ESP32-P4, sondern einen ESP32-S3**. Die P4-Firmware (auch die des 5") läuft darauf **nicht**. Alle 7"-Panels mit
> **P4** haben 1024 × 600 – siehe [CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4).

## Steckbrief

| | **CrowPanel Advance 7" 800 × 480** (EC-S3-7) | zum Vergleich: CrowPanel Advanced 5" (P4) |
|---|---|---|
| Chip | ESP32-S3-WROOM-1-N16R8, 2 Kerne Xtensa LX7, 240 MHz | ESP32-P4, 2 Kerne RISC-V, 400 MHz |
| Interner RAM | 512 KB – so knapp wie beim Waveshare | 768 KB |
| PSRAM / Flash | 8 MB / 16 MB | 32 MB / 16 MB |
| WLAN / Bluetooth | im S3 selbst (WLAN 4, BLE 5) | eigener Funkchip ESP32-C6 (WLAN 6) |
| Display | 7" IPS, 800 × 480, paralleles RGB, Treiber SC7277 | 5", 800 × 480, paralleles RGB |
| Touch | GT911 (I²C 0x5D, GPIO 15/16) | GT911 |
| Licht, Verstärker | Hilfs-Controller STC8H1K28 (I²C 0x30) – ab Platine V1.2, bei V1.0 noch PCA9557 | Hilfs-Controller STC8 (I²C) |
| Ton | I²S-Lautsprecher und I²S-Mikrofon | I²S, Verstärker über STC8 |
| SD-Karte | SPI über GPIO 4/5/6 – **teilt sich Pins** mit Ton und Funkmodul | eigene Pins |
| Funkmodul-Steckplatz (H2, C6, LoRa, nRF24) | ja, aber per **Funktionsschalter S0/S1** wahlweise Funkmodul **oder** Mikrofon/Lautsprecher **oder** SD-Karte | ja, eigene Pins (GPIO 31/32) |
| Akku | PH2.0 mit Ladeschaltung; Spannungsmessung laut Elecrow nicht beschrieben | Anschluss J3, Messung über STC8 |
| UART-Buchsen | UART0 GPIO 44/43, UART1 GPIO 19/20 | GPIO 48/47 |
| Platinen | V1.0 – V1.5 (im Handel V1.4/V1.5; V1.4 = andere Taste, V1.5 = nur Aufdruck bzw. Touch-Stecker) | V1.0 |

**Die Firmware** ist die des Waveshare 7B (gleicher Chip, gleicher Speicher) mit der Oberfläche für 800 × 480 – alle
Module, Bluetooth-Geräte, Batterien, Victron, Cerbo GX und die [GX Display Emulation](GX-Display-Emulation). Display,
Touch und Licht sind nach Elecrows Beispielen eingebunden (Platine V1.0 mit PCA9557, V1.2 und V1.3–V1.5 mit STC8 – die
Firmware erkennt das selbst). Helligkeit: V1.3–V1.5 stufenlos, V1.0 nur an/aus, bei V1.2 nur „an“ bekannt.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display RGB | PCLK **39**, DE **42**, HSYNC **40**, VSYNC **41** | 16 MHz, ca. 40 Hz |
| Display-Daten | B0–B4 **21, 47, 48, 45, 38** · G0–G5 **9, 10, 11, 12, 13, 14** · R0–R4 **7, 17, 18, 3, 46** | |
| I²C | SDA **15**, SCL **16** | Touch GT911 (0x5D), STC8 (0x30) bzw. PCA9557 (0x18) |
| Touch-INT | **1** | |
| microSD (SPI) | MOSI **6**, SCK **5**, MISO **4** | nur wenn der Funktionsschalter S0/S1 auf „SD“ steht |
| Konsole UART0 | **43/44** | |
| UART1-Buchse | 19/20 | = USB-Pins des S3, in der Firmware noch nicht genutzt |

## Für eigene Geräte

- **LIN** (Truma, Alde) und **RS485:** keine freien GPIOs voreingestellt (GPIO 15/16 sind hier der I²C-Bus). Freie
  Pins in der Weboberfläche selbst eintragen – auf diesem Board ist kaum etwas frei.
- **CAN:** kein eingebauter Anschluss.
- **Zigbee-Funkmodul** im Steckplatz und **Ton** werden (noch) nicht genutzt.

## Rückmeldung

An einem echten Gerät ist noch **nichts getestet** – Rückmeldungen bitte als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte).

Daten aus Elecrows [Wiki](https://www.elecrow.com/wiki/ESP32_Display-7.0_inch%28Advance_Series%29wiki.html) und
[GitHub](https://github.com/Elecrow-RD/CrowPanel-Advance-7-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480); die Pins
für Lautsprecher und SD-Karte widersprechen sich dort zum Teil – vor dem Löten den Schaltplan prüfen.
