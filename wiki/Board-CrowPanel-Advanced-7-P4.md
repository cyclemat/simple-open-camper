# Elecrow CrowPanel Advanced 7" (ESP32-P4) – auch 9" und 10,1"

⭐ **Empfohlenes Panel.** Kürzel **EC-P4-7-V1.2** · Stand: **getestet** (9" und 10,1": *Beta*, gleiche Firmware) ·
Firmware `crowpanel-p4` (Ordner `p4/`), im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
„CrowPanel Advanced 7"“ · Bezugsquelle: [7"](https://link.amazon/B04j2pDnV) · [9"](https://link.amazon/B08MuMOni) ·
[10,1"](https://link.amazon/B01JFBGPf) (Amazon)

[← Board-Infos](Board-Infos) · 🖨️ [Frontplatte zum Drucken](3D-Druck)

## Steckbrief

| | |
|---|---|
| Chip | ESP32-P4, 2 Kerne RISC-V, 400 MHz; interner RAM 768 KB (im Betrieb ~270 KB frei) |
| Speicher | 32 MB PSRAM, 16 MB Flash |
| Funk | eigener Funkchip **ESP32-C6** (WLAN 6, BLE 5) per SDIO |
| Display | 7" IPS, 1024 × 600, MIPI-DSI 2 Lanes (Treiber EK79007), Grafikbeschleuniger |
| Touch | GT911 (I²C 0x5D) |
| Weiteres | microSD, Lautsprecher (I²S, 2 Kanäle), Mikrofon, Kamera-Anschluss, Akkuanschluss mit Lader, Modul-Steckplatz |
| Akku | Lader TP4059; die Spannung misst nur der Hilfscontroller STC8, nicht der P4 → eigener Spannungsteiler (2 × 100 kΩ an **GPIO 49**) |

**9" und 10,1"** (EC-P4-9/10.1-V1.2): laut Elecrows Unterlagen dieselbe Beschaltung wie das 7" V1.2 – gleicher
Display-Treiber, gleiche Pins und Bildtakte. Die 7"-Firmware sollte unverändert laufen, der Online-Flasher bietet für
beide einen eigenen Eintrag mit genau dieser Firmware an. Nicht selbst geprüft.

**Platinen-Revisionen:** V1.0 → V1.1: Datenleitungen D0–D3 zum Funkchip umgekehrt; V1.2: Funkmodul-Steckplatz von
GPIO 53/54 auf 27/28 verlegt. Die Firmware kennt V1.0, V1.1 und V1.2.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display | MIPI-DSI, LCD-Reset **41** | LDO3 2,5 V (MIPI), LDO4 3,3 V |
| Hintergrundlicht | **31** (PWM) | 29 = Versorgung, von der Firmware nicht angefasst |
| Touch GT911 | I²C SDA **45**, SCL **46**, INT **42**, Reset **40** | I²C1, auch an Buchse J13 und Steckplatz |
| Funkchip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **17/16/15/14** (V1.0: 14/15/16/17), Reset **32** | |
| microSD (SDMMC, 1 Bit) | CMD **44**, CLK **43**, D0 **39** | |
| Ton (I²S) | **21/22/23**, Verstärker-Enable **30** | siehe [Ton & Musik](Ton-und-Musik) |
| Mikrofon | 20 | nicht genutzt |
| Kamera | I²C2 12/13, Reset 11 | nicht genutzt |
| Konsole UART0 | **37/38** (CH340K an USB-C „UART“) | Flashen und Log |
| Zigbee-Funkmodul (H2) | Steckplatz: UART **27 TX / 28 RX** | [Zigbee direkt](Zigbee) – oder als Bluetooth-Funkteil *(Beta)*: dieselbe Firmware, das Panel schaltet das Modul um, siehe [Zigbee](Zigbee#h2-modul-als-bluetooth-funkteil-statt-zigbee-beta) |
| LIN (Truma/Alde) – Vorbelegung | UART1-Buchse **48 RX / 47 TX** | Weboberfläche → Gas/Heizung |
| Akkumessung | **49** | nur mit eigenem Spannungsteiler |

**Fest belegt** (nicht verwenden): 0/1 Uhrenquarz · 6–10, 27/28 Modul-Steckplatz · 11–13 Kamera · 14–19 SDIO zum
Funkchip · 20 Mikrofon · 21–24, 26 I²S · 29 Licht-Versorgung · 30 Verstärker · 31 Licht (PWM) · 32 C6-Reset ·
33/34 UART3-Buchse · 35 BOOT-Taste · 36 Download-Strapping · 37/38 UART0 · 39/43/44 SD-Karte · 40/42 Touch ·
41 LCD-Reset · 45/46 I²C1 · 47/48 UART1-Buchse.

## Anschlüsse

Ausgelesen aus dem Eagle-Schaltplan **V1.2** von Elecrow
([Schaltplan als PDF](https://github.com/Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/blob/master/Eagle_SCH%26PCB/1.2/ESP32-P4%20Display%207.0%20inch%20V1.2.pdf) ·
[Ordner mit Eagle-Dateien](https://github.com/Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/tree/master/Eagle_SCH%26PCB/1.2)).
Andere Platinen-Revisionen vor dem Löten mit der Beschriftung auf der Platine vergleichen. Alle Signale **3,3 V** – außer
wo es anders steht. Die 5-V-Pins sind nur zur Versorgung, **nie an einen GPIO**.

**GPIO-Steckleiste J7 (2 × 12 Pins, oben)** – elf GPIOs **direkt am P4**, ohne Reihenwiderstände oder Pull-ups:

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 3V3 | 2 | 5 V |
| 3 | 3V3 | 4 | 5 V |
| 5 | 3V3 | 6 | 5 V |
| 7 | GND | 8 | GND |
| 9 | **GPIO 2** | 10 | GND |
| 11 | **GPIO 3** | 12 | **GPIO 54** (ADC) |
| 13 | **GPIO 4** | 14 | **GPIO 53** (ADC) |
| 15 | **GPIO 5** | 16 | **GPIO 52** (ADC) |
| 17 | **GPIO 25** | 18 | **GPIO 51** (ADC) |
| 19 | **GPIO 49** (ADC) | 20 | **GPIO 50** (ADC) |
| 21 | GND | 22 | GND |
| 23 | GND | 24 | GND |

Pin-Nummern wie im Schaltplan (ungerade Reihe / gerade Reihe); maßgeblich ist die Beschriftung auf der Platine.

- **GPIO 49–54:** ADC2 Kanal 0–5 (analog bis ~3,1 V). GPIO 49 ist der vorgesehene Pin für den Akku-Spannungsteiler,
  die anderen fünf sind frei.
- **GPIO 2–5:** Low-Power-Pins (Aufwachen aus dem Tiefschlaf, Touch-Pads), nur digital. **GPIO 25:** digital.
- Jeder dieser Pins kann über die GPIO-Matrix jede Schnittstelle bekommen: UART, I²C, SPI, CAN (TWAI), PWM, 1-Wire.
  Freie Hardware-UARTs: **1, 2 und 4** (0 = USB-Konsole, 3 = Zigbee-Funkmodul). Belastung: wenige mA je Pin, Relais
  und LEDs immer über Treiber.

**Weitere Buchsen**

| Buchse | Pins | GPIO / Hinweis |
|---|---|---|
| **UART1** (HY2.0-4P, J2) | 1 RX, 2 TX, 3 3V3, 4 GND | **GPIO 48 (RX) / 47 (TX)**, direkt am P4, 3,3 V – frei, z. B. für Hobby, Votronic, einen RS485-Wandler oder einen LIN-Transceiver |
| **I2C** (HY2.0-4P, J13) | 1 SCL, 2 SDA, 3 3V3, 4 GND | I²C1 **GPIO 46 (SCL) / 45 (SDA)** über Pegelwandler (BSS138), 3,3 V; derselbe Bus wie Touch (0x5D) und Modul-Steckplatz – weitere Geräte mit freier Adresse möglich, z. B. Relais und Messwandler für den [E-Block CBE DS-300](E-Block-CBE-DS300) |
| **UART3-IN** (XH2.54-4P, J10) | 1 TX, 2 RX, 3 5 V ein, 4 GND | **GPIO 34 (TX) / 33 (RX)** über MOSFET-Pegelwandler mit **5-V-Pegel**; zugleich 5-V-Versorgung des Panels. GPIO 34 ist ein Strapping-Pin – ein Gerät, das die Leitung beim Start auf Low zieht, kann den Start stören |
| **Modul-Steckplatz** (2 × 7 Pins, J9/J11) | SPI, UART, I²C, 3V3 (eigener Regler), 5 V | SPI2 **GPIO 8/7/6** (SCK/MISO/MOSI), **GPIO 9/10**, UART2 **GPIO 27 (TX) / 28 (RX)**, I²C1. Mit gestecktem H2-Modul (Zigbee oder Bluetooth-Funkteil) belegt – ohne Modul sind GPIO 6–10, 27 und 28 über die Buchsenleisten frei |
| Lautsprecher (2 × PH2.0, J4/J6) | links / rechts | I²S **GPIO 22/21/23**, Verstärker-Enable **GPIO 30** |
| Akku (PH2.0, J3) | +, – | Lader TP4059; Spannung nur über eigenen Teiler an GPIO 49 messbar |
| microSD (J5) | – | SDMMC **1 Bit**: CLK 43, CMD 44, D0 39 (D1/D2 sind nicht am P4) |
| USB-C „UART“ (J1) / „USB“ (J16) | – | CH340K → **GPIO 37/38** (UART0: Konsole, Flashen) / USB des P4 (von der Firmware nicht genutzt) |
| Kamera (FPC 24-polig) | – | MIPI-CSI, I²C2 **GPIO 12/13**, Reset **GPIO 11** – nicht genutzt |
| STC8 (1 × 4, J8) | TX, RX, 3V3, GND | Programmierleiste des Hilfscontrollers STC8H1K08 (Akku, Laden) – **kein GPIO-Port** |

## Für eigene Geräte

- **LIN** für CP Plus/Alde: Weboberfläche → Gas/Heizung, ab Werk UART1-Buchse 48/47.
- **Hobby CI-BUS** und **Votronic Display-Link:** Einstellungen → Fahrzeug bzw. Votronic, UART und Pins wählen.
- **RS485:** Wandler an die UART1-Buchse oder an freie Pins der Steckleiste J7, Pins in der Weboberfläche eintragen.
- **CAN** *(Beta)*: über einen externen Transceiver (z. B. SN65HVD230, 3,3 V) an freien Pins – Pins in der Weboberfläche unter **RS485 / CAN** eintragen, ab Werk aus.
- Eigene Sensoren (I²C-Sensoren, MPU-6050, DS18B20, Tanksonden, Analogeingänge, Kontakte …) *(ab 0.2.35, Beta)*:
  direkt am Panel unter Einstellungen → Sensoren → **Sensoren am Kabel** – I²C am Stecker J13 (SDA/SCL leer lassen)
  oder an zwei freien Pins der Steckleiste J7 (z. B. SDA = GPIO 2, SCL = GPIO 3), Analogwerte an GPIO 50–54.
  Oder an einem **[Satelliten](Satelliten)**, wenn der Sensor weit vom Panel weg sitzt.

## Besonderheiten

- **Senkrechter Einbau (Hochformat)** *(Beta, ab 0.2.41)*: Für ein hochkant montiertes Panel gibt es eine eigene
  Firmware „CrowPanel P4 7"/9"/10,1" Hochkant“ im Online-Flasher (Oberfläche 600 × 1024). Details:
  [Anzeige → Hochformat](Anzeige#-hochformat-hochkant--nur-crowpanel-p4-beta-ab-0241).
- ⚠️ **Funkchip C6 dringend aktualisieren** (gleich nach dem ersten Flashen): Editor → Einstellungen → Info, Knopf „Funkmodul aktualisieren“,
  oder serieller Befehl `c6update`.
- Frühe P4-Chips (Revision v1.x) rechnen Bluetooth-Kopplungen mit dem Hardware-ECC falsch – die Firmware rechnet diese
  Schlüssel deshalb automatisch in Software.
- Vergleich mit dem Waveshare 7B: [Panels und Voraussetzungen](Panels-und-Voraussetzungen#im-detail-crowpanel-advanced-7-p4-gegen-waveshare-7b).
