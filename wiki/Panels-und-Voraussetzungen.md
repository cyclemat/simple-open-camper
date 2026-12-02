# Panels und Voraussetzungen

## 📋 Voraussetzungen

- Ein Panel – Vergleich siehe [Welches Panel?](Panels-und-Voraussetzungen):
  **Elecrow CrowPanel Advanced 7" (ESP32-P4)** (EC-P4-7-V1.2), **Waveshare ESP32-S3-Touch-LCD-7B** (WS-S3-7B) oder als
  kleines rundes Panel das **Elecrow CrowPanel 1,46" Rotary** (EC-S3-1.46); *(Beta)* auch CrowPanel Advanced 5", 9" und 10,1"
  sowie das runde 4"-Panel **Waveshare ESP32-P4-WIFI6-Touch-LCD-4C** (WS-P4-4C) und das kleine **Freenove 2,8" Touch**
  (FN-S3-2.8)
- Nur wenn Zigbee gebraucht wird, eins von beiden:
  - **Zigbee2MQTT** mit MQTT-Broker (z. B. SMHUB Nano) – als Broker reicht bei P4 und rundem Panel der **eingebaute
    Broker** des Panels
  - *(Beta, P4 und rundes Panel)* **Zigbee direkt** über das ESP32-H2-Funkmodul, ganz ohne Zigbee2MQTT und Broker
- VS Code mit **PlatformIO** (pioarduino, Arduino-ESP32 3.x / ESP-IDF 5.x)
- Optional: microSD-Karte (FAT32/exFAT) für Hintergründe und Sicherungen
- Für CP Plus oder Alde: ein **LIN-Transceiver** (TJA1020/TJA1021/MCP2025) und ein RJ12-Kabel


<a id="welches-panel"></a>

## 🖥️ Welches Panel? – das richtige finden

> ⭐ **Unsere Empfehlung: ein Panel mit ESP32-P4** – am besten das **CrowPanel Advanced 7"** (EC-P4-7-V1.2). Nur der P4
> hat genug Reserve, um alle Module gleichzeitig zu nutzen, dazu einen eigenen Funkchip für WLAN und Bluetooth, einen
> Steckplatz für das Zigbee-Funkmodul, Ton und viele freie Anschlüsse. Die anderen Panels laufen auch – mit den
> Einschränkungen in der Tabelle.

| Panel | Bild | Chip | Stand | Vorteile | Nachteile |
|---|---|---|---|---|---|
| ⭐ **CrowPanel Advanced 7"** (EC-P4-7-V1.2) | 7", 1024 × 600 | P4 | getestet | viel Reserve, alle Module gleichzeitig, eigener Funkchip, Zigbee-Modul im Steckplatz, Ton, Tailscale, Regeln, viele freie GPIOs | teurer; Akku nur über eigenen Spannungsteiler messbar |
| **CrowPanel Advanced 9" / 10,1"** (EC-P4-9/10.1-V1.2) | 9" bzw. 10,1", 1024 × 600 | P4 | *Beta* | wie das 7", größeres Bild – gleiche Firmware | noch nicht an echter Hardware getestet |
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0) | 5", 800 × 480 | P4 | *Beta* | P4-Reserve im kleinen Gehäuse, Akkumessung eingebaut, Zigbee-Steckplatz | weniger Kacheln je Seite (3 × 3), noch nicht getestet |
| **Rundes 4"** (WS-P4-4C) | rund, 720 × 720 | P4 | *Beta* | eine große runde Kachel, P4-Reserve | kein Zigbee-Steckplatz, Ton noch nicht, kein Einstellungsmenü am Display, noch nicht getestet |
| **Waveshare 7B** (WS-S3-7B) | 7", 1024 × 600 | S3 | getestet | günstig, Akkuanschluss mit Messung, SD-Karte, Uhrenchip | **interner RAM knapp** – nicht alle Module gleichzeitig; Bildstörungen bei viel Bewegung möglich; nur eine freie UART |
| **Waveshare 4.3B** (WS-S3-4.3B) | 4,3", 800 × 480 | S3 | *Beta* | läuft direkt an 7–36 V, RS485, CAN, 2 Ein- und 2 Ausgänge | RAM knapp, Licht nur an/aus, keine freien Pins für LIN, noch nicht getestet |
| **Waveshare 7" 800 × 480** (WS-S3-7, ohne B) | 7", 800 × 480 | S3 | *Beta* | günstig, RS485 | RAM knapp, Licht nur an/aus, kein CAN, keine Akku-Anzeige, noch nicht getestet |
| **CrowPanel Advance 7" 800 × 480** (EC-S3-7) | 7", 800 × 480 | S3 | *Beta* | IPS-Bild, Funkmodul-Steckplatz | RAM knapp; SD-Karte, Ton und Steckplatz teilen sich Pins; LIN-Pins selbst wählen; noch nicht getestet. **Nicht verwechseln** mit den P4-Modellen |
| **Rundes 1,46"** (EC-S3-1.46) | rund, 360 × 360 | S3 | getestet | klein, Drehknopf und LED-Ring – als Zusatzdisplay oder Mini-Panel | eine Kachel je Bildschirm, keine SD-Karte, Einrichten nur im Browser |
| **Freenove 2,8" Touch** (FN-S3-2.8) | 2,8", 320 × 240 | S3 | *Beta* | sehr günstig und klein, 4 Kacheln je Bildschirm, kapazitiver Touch, SD-Karte, Akkuanschluss mit Messung, alle Funktionen des runden Panels | kleines Bild, Einrichten nur im Browser, Ton nicht genutzt, noch nicht getestet |

Das **CYD** (ESP32-2432S028R, 2,8") ist kein Panel, sondern Victron-Display, Satellit oder Zusatzdisplay. Welche Pins
jedes Panel frei hat, steht unter [Pinbelegung aller Panels](Panels-und-Voraussetzungen).

**Gerätekürzel** – im Text und in den Dateien kurz so genannt: Hersteller – Chip – Zoll – Platinen-Revision
(die Revision nur, wo sie für die Firmware zählt).

| Kürzel | Gerät |
|---|---|
| **EC-P4-7-V1.2** | Elecrow CrowPanel Advanced 7" HMI (ESP32-P4), Platine V1.2 – spätere Revisionen entsprechend V1.3 usw. |
| **EC-P4-5-V1.0** | Elecrow CrowPanel Advanced 5" HMI (ESP32-P4), 800 × 480 – eigene Firmware *(Beta)* |
| **EC-P4-9-V1.2** / **EC-P4-10.1-V1.2** | Elecrow CrowPanel Advanced 9" bzw. 10,1" HMI (ESP32-P4), 1024 × 600 – Firmware des 7" *(Beta)* |
| **EC-S3-7-V1.5** | Elecrow CrowPanel Advance 7" HMI (**ESP32-S3**), 800 × 480 – anderer Chip als der P4, eigene Firmware *(Beta)* (siehe unten) |
| **WS-S3-7B** | Waveshare ESP32-S3-Touch-LCD-7B |
| **WS-S3-4.3B** | Waveshare ESP32-S3-Touch-LCD-4.3B (4,3", 800 × 480, ESP32-S3) – eigene Firmware *(Beta)* |
| **WS-S3-7** | Waveshare ESP32-S3-Touch-LCD-7 (7" **ohne B**, 800 × 480, ESP32-S3) – eigene Firmware *(Beta)* |
| **EC-S3-1.46** | Elecrow CrowPanel 1,46" Rotary (rund, ESP32-S3) |
| **WS-P4-4C** | Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (rund 4", 720 × 720, ESP32-P4) – Oberfläche wie das runde Panel *(Beta)* |
| **FN-S3-2.8** | Freenove FNK0104B „ESP32-S3 2.8inch Display“ mit Touch (320 × 240, ESP32-S3) – volles Panel *(Beta)* |
| **CYD-ESP32-2.8** | „Cheap Yellow Display“ ESP32-2432S028R (2,8", ESP32) – Victron-Display, Satellit, Zusatzdisplay |

#### Im Detail: CrowPanel Advanced 7" (P4) gegen Waveshare 7B

Beide haben 7 Zoll und 1024 × 600 Bildpunkte und laufen mit derselben Oberfläche und demselben Editor.
Der Unterschied liegt im Chip – und damit darin, wie viel gleichzeitig laufen kann.

| | **Elecrow CrowPanel Advanced 7" (ESP32-P4)** (EC-P4-7-V1.2) | **Waveshare ESP32-S3-Touch-LCD-7B** (WS-S3-7B) |
|---|---|---|
| Chip | ESP32-P4, 2 Kerne RISC-V, 400 MHz | ESP32-S3, 2 Kerne Xtensa LX7, 240 MHz |
| Interner RAM | 768 KB – im Betrieb **~270 KB frei** | 512 KB – im Betrieb **~45 KB frei** (mit WLAN, Zigbee, Cerbo und Bluetooth) |
| PSRAM | **32 MB** | 8 MB (Octal, 80 MHz) |
| Flash | 16 MB | 16 MB |
| WLAN / Bluetooth | eigener Funkchip **ESP32-C6** (WLAN 6, BLE 5) – entlastet den Hauptchip | im Chip selbst – WLAN und Bluetooth teilen sich RAM und Antenne mit allem anderen |
| Display | IPS, MIPI-DSI, Grafikbeschleuniger (DMA2D, Hardware-JPEG) | paralleles RGB, das Bild wird ständig aus dem PSRAM gelesen |
| Akku | kein Messpunkt am P4 – nur über eigenen Spannungsteiler (2 × 100 kΩ an GPIO 49) | Akkuanschluss mit Spannungsmessung |
| Firmware-Größe | ~66 % des App-Bereichs (6 MB seit 0.2.7) | ~75 % des App-Bereichs |
| Bauen | ~1–2 min (fertige Framework-Bibliotheken) | erster Build 10–20 min (Framework wird neu gebaut) |
| Umgebung | `crowpanel-p4` (Ordner `p4/`) | `waveshare-7b` |
| Bezugsquelle | [bei Amazon](https://link.amazon/B04j2pDnV) | [bei Amazon](https://www.amazon.de/dp/B0FDQXKFJ5) |

**P4 – Vorteile:** viel Reserve, alle Module gleichzeitig möglich; eingebauter MQTT-Broker (P4 und rundes Panel); Funk auf eigenem
Chip; ruhiges Bild ohne PSRAM-Engpass beim Bildaufbau; geplant: Zigbee direkt über das ESP32-H2-Funkmodul.
**P4 – Nachteile:** teurer; Akku nicht ab Werk messbar; der Funkchip C6 braucht ggf. ein Firmware-Update
(Editor → Einstellungen → Info, Knopf „Funkmodul aktualisieren“, oder serieller Befehl `c6update`); frühe Chips (Revision v1.x) rechnen Bluetooth-Kopplungen mit dem Hardware-ECC falsch –
die Firmware rechnet diese Schlüssel deshalb automatisch in Software.

**Waveshare – Vorteile:** günstig und verbreitet; alles auf einem Chip; Akkuanschluss mit Messung, SD-Karte, Uhrenchip.
**Waveshare – Nachteile:** **interner RAM sehr knapp**; das Bild wird aus demselben PSRAM gelesen, in dem das Panel
zeichnet – bei vollen Seiten und viel Bewegung sind Streifen/Bildfehler möglich (Bildwiederholrate deshalb 25 Hz);
WLAN und Bluetooth teilen sich Speicher und Antenne.

> ⚠️ **Waveshare: nicht alles einbauen!** Der ESP32-S3 ist mit Oberfläche, WLAN, Zigbee2MQTT, Cerbo GX und Bluetooth
> **fast voll** (Stand 0.2.0: ~45 KB interner RAM frei). Bau nur die Module ein, die du wirklich brauchst
> (`[features]`, `[truma]`, `[alde]` in `platformio.ini`) – `check-all` ist nur zum Probebauen, nicht zum Hochladen.
> Schalte am Panel außerdem Bluetooth-Protokolle ab, die du nicht nutzt (z. B. iNet X ohne Kopplung): Abgeschaltete
> Module belegen keinen RAM. Wer viele Module gleichzeitig nutzen möchte, nimmt den **P4**.

#### Weitere CrowPanel Advanced (ESP32-P4): 5", 9" und 10,1" *(Beta, noch nicht getestet)*

| Panel | Bildpunkte | Firmware | Bezugsquelle |
|---|---|---|---|
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0) | 800 × 480 | **eigene Variante** `panel-crowpanel-p4-5.bin` (Umgebung `crowpanel-p4-5`), im Online-Flasher „CrowPanel Advanced 5" (Beta)“ | [bei Amazon](https://link.amazon/B0dm5UhlV) |
| **CrowPanel Advanced 9"** (EC-P4-9-V1.2) | 1024 × 600 | die des **7"** (`panel-crowpanel-p4.bin`) – sollte laufen | [bei Amazon](https://link.amazon/B08MuMOni) |
| **CrowPanel Advanced 10,1"** (EC-P4-10.1-V1.2) | 1024 × 600 | die des **7"** (`panel-crowpanel-p4.bin`) – sollte laufen | [bei Amazon](https://link.amazon/B01JFBGPf) |

- **9" und 10,1":** laut Elecrows Unterlagen (Platine V1.2) dieselbe Beschaltung wie das 7"-Modell – gleicher
  Display-Treiber (EK79007, MIPI-DSI), gleiche Pins für Touch, Licht, SD-Karte und Funkchip, gleiche Bildtakte. Die
  **7"-Firmware sollte deshalb unverändert laufen**; der Online-Flasher bietet für beide einen eigenen Eintrag mit
  genau dieser Firmware an.
- **5":** andere Technik – das Display hängt **parallel (RGB, 16 Bit)** statt über MIPI-DSI am Chip, Hintergrundlicht
  und Lautsprecher-Verstärker schaltet ein kleiner Hilfs-Controller (STC8, I2C), der Funkchip ESP32-C6 hängt an anderen
  Pins. Deshalb eine **eigene Firmware** mit 800 × 480; der Editor stellt sich auf die Größe des Panels ein. Kacheln
  sind kleiner verteilt (3 × 3 statt 5 × 4 je Seite). Das **Zigbee-Funkmodul (ESP32-H2)** passt in denselben
  Steckplatz wie beim 7" (die Firmware spricht es dort über GPIO 31/32 statt 27/28 an). **Akku** (3,7 V, Anschluss J3): Das 5" misst ihn
  selbst über den STC8 – die Spannung steht wie beim Waveshare oben in der Leiste. UART-Buchse für RS485 o. Ä.: GPIO 48 (RX) / 47 (TX) wie beim 7" – den DIP-Schalter auf UART stellen.
- Wer eins hat: bitte ausprobieren und als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) melden
  (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte, Ton).

#### Vorsicht Verwechslung: CrowPanel Advance 7" mit 800 × 480 (ESP32-S3) – eigene Firmware *(Beta, ungetestet)*

Elecrow verkauft unter fast gleichem Namen auch ein **7"-Panel mit 800 × 480** (Modell DIS02170A, „CrowPanel Advance
7.0 HMI ESP32 AI Display“). Es sieht aus wie ein großes 5", hat aber **keinen ESP32-P4, sondern einen ESP32-S3**. Die
P4-Firmware (auch die des 5") läuft darauf **nicht** – es bekommt deshalb eine **eigene Firmware**
(`crowpanel-s3-7`, im Online-Flasher „CrowPanel Advance 7" mit ESP32-S3“). Alle 7"-Panels mit **P4** haben 1024 × 600.

| | **CrowPanel Advanced 5"** (EC-P4-5-V1.0) | **CrowPanel Advance 7" 800 × 480** (EC-S3-7-V1.5) |
|---|---|---|
| Chip | ESP32-P4, 2 Kerne RISC-V, 400 MHz | ESP32-S3-WROOM-1-N16R8, 2 Kerne Xtensa LX7, 240 MHz |
| Interner RAM | 768 KB | 512 KB – so knapp wie beim Waveshare |
| PSRAM / Flash | 32 MB / 16 MB | 8 MB / 16 MB |
| WLAN / Bluetooth | eigener Funkchip ESP32-C6 (WLAN 6) | im S3 selbst (WLAN 4, BLE 5) |
| Display | 5", 800 × 480, paralleles RGB | 7" IPS, 800 × 480, paralleles RGB, Treiber SC7277 |
| Touch | GT911 | GT911 (I2C 0x5D, GPIO 15/16) |
| Licht, Verstärker | Hilfs-Controller STC8 (I2C) | Hilfs-Controller STC8H1K28 (I2C 0x30) – ab Platine V1.2, bei V1.0 noch PCA9557 |
| Ton | I2S, Verstärker über STC8 | I2S-Lautsprecher und I2S-Mikrofon |
| SD-Karte | eigene Pins | SPI über GPIO 4/5/6 – **teilt sich Pins** mit Ton und Funkmodul |
| Funkmodul-Steckplatz (H2, C6, LoRa, nRF24) | ja, eigene Pins (GPIO 31/32) | ja, aber per **Funktionsschalter S0/S1** wahlweise Funkmodul **oder** Mikrofon/Lautsprecher **oder** SD-Karte |
| Akku | Anschluss J3, Messung über STC8 | PH2.0 mit Ladeschaltung; Spannungsmessung laut Elecrow nicht beschrieben |
| UART-Buchsen | GPIO 48/47 | UART0 GPIO 44/43, UART1 GPIO 19/20 |
| Platinen | V1.0 | V1.0 – V1.5 (im Handel V1.4/V1.5; V1.4 = andere Taste, V1.5 = nur Aufdruck bzw. Touch-Stecker) |
| Firmware hier | eigene Variante *(Beta)* | eigene Variante `crowpanel-s3-7` *(Beta, ungetestet)* |
| Bezugsquelle | [bei Amazon](https://link.amazon/B0dm5UhlV) | [bei Amazon](https://link.amazon/B06Ek5hg3) |

- **Gemeinsam** haben beide nur die Bildgröße 800 × 480, den Touch-Chip GT911 und das Hilfs-Controller-Prinzip für
  Licht und Verstärker. Chip, Speicher, Funk und alle Pins sind verschieden.
- **Die Firmware** ist die des Waveshare 7B (gleicher Chip, gleicher Speicher) mit der Oberfläche für 800 × 480 – alle
  Module, Bluetooth-Geräte, Batterien, Victron, Cerbo GX und die [GX Display Emulation](GX-Display-Emulation).
  Display, Touch und Licht sind nach Elecrows Beispielen eingebunden (Platine V1.0 mit PCA9557, V1.2 und V1.3–V1.5 mit
  STC8 – die Firmware erkennt das selbst).
- **Einschränkungen:** SD-Karte nur, wenn der Funktionsschalter S0/S1 auf „SD“ steht; das Zigbee-Funkmodul im Steckplatz
  und Ton werden (noch) nicht genutzt; keine LIN-Pins voreingestellt (GPIO 15/16 sind hier der I²C-Bus – freie Pins in
  der Weboberfläche unter Gas/Heizung selbst eintragen); keine Akku-Anzeige. Helligkeit: V1.3–V1.5 stufenlos, V1.0 nur an/aus, bei V1.2 nur
  „an“ bekannt.
- An einem echten Gerät ist noch **nichts getestet** – Rückmeldungen bitte als
  [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte).
- Daten aus Elecrows [Wiki](https://www.elecrow.com/wiki/ESP32_Display-7.0_inch%28Advance_Series%29wiki.html) und
  [GitHub](https://github.com/Elecrow-RD/CrowPanel-Advance-7-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480); die
  Pins für Lautsprecher und SD-Karte widersprechen sich dort zum Teil – vor dem Löten den Schaltplan prüfen.

**Rundes Panel – Elecrow CrowPanel 1,46" Rotary** (EC-S3-1.46; ESP32-S3R8, 8 MB PSRAM, 16 MB Flash, rund 360 × 360,
Drehknopf, LED-Ring; Umgebung `crowpanel-146`, Ordner `crowpanel146/`): kleines Panel bzw. Zusatzdisplay für eine
Kachel je Bildschirm. Ohne Einstellungsmenü – eingerichtet wird im Browser (eigenes WLAN mit Captive Portal).
Bezugsquelle: [bei Amazon](https://link.amazon/B02xEzSrj).

#### Rundes 4"-Panel – Waveshare ESP32-P4-WIFI6-Touch-LCD-4C *(Beta, noch nicht getestet)*

WS-P4-4C: ESP32-P4 mit Funkchip ESP32-C6 (WLAN 6, BLE 5), 32 MB PSRAM, 32 MB Flash, rundes 4"-IPS-Display
**720 × 720** (MIPI-DSI, Treiber JD9365), Touch GT911, SD-Karte. Bezugsquelle: [bei Amazon](https://link.amazon/B0jhvEjNU).

- **Oberfläche wie beim runden 1,46"-Panel**, nur doppelt so groß: eine große runde Kachel je Bildschirm, **links/rechts
  wischen** = nächstes Gerät, **hoch/runter wischen** = Werte des Geräts einzeln und groß, antippen = schalten. Kein
  Einstellungsmenü am Display – eingerichtet wird im Browser (eigenes WLAN mit Captive Portal unter 4.3.2.1). Kein
  Drehknopf, kein LED-Ring.
- **Zwei Firmware-Dateien wegen der Chip-Revision:** Waveshares Beispiele sind auf den ESP32-P4 der **Revision v3.x**
  eingestellt, es gibt aber auch Boards mit älterem Chip – für v3.x `panel-waveshare-p4-4c.bin` (Umgebung `waveshare-p4-4c`,
  eigener Ordner `p4-rund4/` mit eigenem Framework). Für Boards mit dem **älteren Chip v1.x** gibt es
  `panel-waveshare-p4-4c-r1.bin` (Umgebung `waveshare-p4-4c-r1` in `p4-sock32/`). Welche Revision drin ist, zeigt
  `esptool` beim Verbinden („Chip is ESP32-P4 (revision v3.1)“); startet die eine Datei nicht, die andere nehmen.
- **Noch nicht drin:** Ton (das Board hat einen ES8311-Codec, der eigens angesteuert werden muss) und das
  Zigbee-Funkmodul (kein Steckplatz; denkbar über die UART-Buchse).
- Die Funkchip-Pins (SDIO) sind die Standardbelegung von Espressif für den P4 (Waveshares Beispiele setzen keine
  eigenen). Meldet das Panel „Funkchip antwortet nicht“, bitte als
  [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) melden – ebenso alles andere (Bild, Touch,
  Licht, WLAN, Bluetooth, SD-Karte).

#### Kleines Panel – Freenove 2,8" Touch (FNK0104B) *(Beta, ungetestet)*

FN-S3-2.8: ESP32-S3R8 (8 MB PSRAM, 16 MB Flash), 2,8"-Display **320 × 240** (ILI9341 per SPI), kapazitiver Touch
(FT6336U, keine Kalibrierung), microSD, Akkuanschluss mit Ladechip und Spannungsmessung, RGB-LED, USB-C. Umgebung
`freenove28-panel` (Ordner `crowpanel146-sock32/`), im Online-Flasher „Freenove 2,8" Touch (Beta)“.
Bezugsquelle: [bei Amazon](https://link.amazon/B06VUf9V0).

- **Volles Panel** mit allen Funktionen des runden Panels (Bluetooth-Geräte, Victron, Cerbo, Heizung am LIN-Bus,
  Zigbee-Modul, Regeln, Broker, Tailscale, Home Assistant). Die Oberfläche zeigt **4 Kacheln je Bildschirm** (2 × 2):
  **links/rechts wischen** = nächste vier Kacheln, **antippen** = Bedienseite (Heizung, Kühlbox, Power Station,
  MultiPlus) bzw. die Werte des Geräts einzeln und groß (hoch/runter blättern). Danach kommt die Info-Seite.
- Kein Einstellungsmenü am Display – eingerichtet wird im Browser (eigenes WLAN mit Captive Portal unter 4.3.2.1).
- Frei für eigene Geräte ist der Stecker **„Expanded IO“** (GPIO 2, 3, 14, 21, 3,3-V-Pegel). Das **Zigbee-Funkmodul**
  kommt an **GPIO 21 (TX) / 14 (RX)**; GPIO 2 und 3 bleiben z. B. für den LIN-Bus.
- **Noch nicht genutzt:** Lautsprecher (Codec ES8311); die RGB-LED bleibt aus.
- Gleiches Gerät gibt es auch als **Zusatzdisplay** und **Satellit mit Display** (Umgebungen `freenove28-remote` und
  `freenove28` im Ordner `satellite/`, Oberfläche wie beim CYD).

#### Kleines Waveshare 4,3" – ESP32-S3-Touch-LCD-4.3B *(Beta, ungetestet)*

Das kleine Waveshare ist für den Camper interessant, weil es **direkt an 7–36 V** läuft und schon **RS485, CAN und je
zwei galvanisch getrennte Ein- und Ausgänge** an der Schraubklemme hat. Es hat eine **eigene Firmware**
(`waveshare-43b`, im Online-Flasher „Waveshare 4,3" (4.3B, Beta)“) – an einem echten Gerät ist aber noch nichts getestet.

👉 **Bezugsquelle:** [bei Amazon](https://link.amazon/B07nuFtvu)

| | Waveshare ESP32-S3-Touch-LCD-4.3B (WS-S3-4.3B) |
|---|---|
| Chip | ESP32-S3 (Modul ESP32-S3-WROOM-1-N16R8), 2 Kerne, 240 MHz – wie das 7B |
| Speicher | 16 MB Flash, 8 MB PSRAM |
| Display | 4,3" IPS, **800 × 480**, paralleles RGB, Touch GT911 (5 Punkte) |
| Versorgung | **7–36 V DC** oder USB-C 5 V; Anschluss für einen 3,7-V-Akku |
| RS485 | an der Schraubklemme, Senden/Empfangen schaltet von selbst um, 120-Ω-Abschluss per Schalter |
| CAN | an der Schraubklemme (Transceiver TJA1051), 120-Ω-Abschluss per Schalter |
| Ein-/Ausgänge | **2 Eingänge** (5–36 V, Optokoppler, Trockenkontakt oder NPN/PNP) und **2 Ausgänge** (Open Drain, bis 450 mA, 5–36 V) |
| Weiteres | SD-Karte, Uhrenchip PCF85063 mit Batteriefach, I²C-Klemme |

**Was drin ist:**

- Die gewohnte Panel-Oberfläche, eingepasst auf 800 × 480 (wie beim CrowPanel 5"), mit allen Modulen des 7B und der
  [GX Display Emulation](GX-Display-Emulation).
- **RS485** für Satelliten und Modbus-Geräte, auf GPIO 43/44 vorbelegt (Modul ab Werk aus). Log-Ausgaben deshalb über USB.
- **CAN** als allgemeine Grundlage, ab Werk aus und zunächst nur zum Mithören; wofür er genutzt wird (Victron VE.Can,
  Akkus mit CAN-BMS …), kommt später.
- Die **zwei Eingänge und zwei Ausgänge** als Kacheln *(Beta, ungetestet)*: in der Geräteliste unter **„Klemme“** –
  Eingänge DI0/DI1 als Zustand (z. B. Tür, Zündung oder Landstrom-Kontakt), Ausgänge DO0/DO1 als Schalter. Seriell:
  `dio`, `do 0 ein`.

**Noch offen:** Helligkeit nur an/aus, keine LIN-Pins voreingestellt (GPIO 15/16 sind
CAN – freie Pins in der Weboberfläche unter Gas/Heizung selbst eintragen).

Gut zu wissen: Das 4.3B ist intern anders belegt als das 7B. Auf GPIO 15/16 liegt hier CAN, nicht die UART-Leiste,
und die Erweiterungs-Pins für Eingänge und SD-Karte sind anders verteilt. Die Firmware des 7B läuft deshalb **nicht**
auf dem 4.3B – bitte nicht aufspielen.

#### Waveshare 7" mit 800 × 480 – ESP32-S3-Touch-LCD-7 *(Beta, ungetestet)*

Nicht zu verwechseln mit dem **7B** (1024 × 600): Waveshare verkauft das 7" auch **ohne „B“ mit 800 × 480**. Innen ist
es fast wie das 4.3B gebaut (gleiche Bildschirm-Anschlüsse, Touch und IO-Erweiterung CH422G). Es bekommt deshalb eine
**eigene Firmware** (`waveshare-7-800`, im Online-Flasher „Waveshare 7" mit 800 × 480 (ohne B, Beta)“) mit der Oberfläche für 800 × 480 – die des 7B läuft darauf **nicht**.

👉 **Bezugsquelle:** [bei Amazon](https://link.amazon/B09RoDgOg)

| | Waveshare ESP32-S3-Touch-LCD-7 (WS-S3-7) |
|---|---|
| Chip | ESP32-S3 (Modul ESP32-S3-WROOM-1-N16R8), 2 Kerne, 240 MHz – wie das 7B |
| Speicher | 16 MB Flash, 8 MB PSRAM |
| Display | 7" IPS, **800 × 480**, paralleles RGB, Touch GT911 (5 Punkte) |
| Versorgung | USB-C 5 V; Anschluss für einen 3,7-V-Akku |
| RS485 | GPIO 15/16, Senden/Empfangen schaltet von selbst um |
| CAN | GPIO 19/20 – **dieselben Pins wie USB**, deshalb in der Firmware **nicht genutzt** |
| Weiteres | SD-Karte, I²C-Anschluss, USB-UART-Buchse |

**Was drin ist:** die gewohnte Panel-Oberfläche in 800 × 480 (wie beim 4.3B und CrowPanel 5"), alle Module des 7B –
Bluetooth-Geräte, Batterien, Victron, Cerbo GX, Truma, Satelliten … – und die
[GX Display Emulation](GX-Display-Emulation). **RS485** ist auf GPIO 15/16 vorbelegt (Modul ab Werk aus).

**Was fehlt bzw. anders ist:**

- **Kein CAN:** er liegt auf den USB-Pins; eingeschaltet wäre USB (Flashen, Log) weg.
- **Keine LIN-Pins voreingestellt** (Truma, Alde): GPIO 15/16 – beim 7B die UART-Leiste – sind hier RS485. Freie Pins
  in der Weboberfläche unter Gas/Heizung selbst eintragen.
- **Helligkeit nur an/aus** (die IO-Erweiterung kann kein PWM), **keine Akku-Anzeige**.
- An einem echten Gerät ist noch **nichts getestet** – Rückmeldungen bitte als
  [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte).

### 🔌 Anschlüsse und freie GPIOs am CrowPanel P4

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

- **GPIO 49–54:** ADC2 Kanal 0–5 (analog bis ~3,1 V). GPIO 49 ist der vorgesehene Pin für den Akku-Spannungsteiler
  (siehe Tabelle oben), die anderen fünf sind frei.
- **GPIO 2–5:** Low-Power-Pins (Aufwachen aus dem Tiefschlaf, Touch-Pads), nur digital. **GPIO 25:** digital.
- Jeder dieser Pins kann über die GPIO-Matrix jede Schnittstelle bekommen: UART, I²C, SPI, CAN (TWAI), PWM, 1-Wire.
  Freie Hardware-UARTs: **1, 2 und 4** (0 = USB-Konsole, 3 = Zigbee-Funkmodul). Belastung: wenige mA je Pin, Relais
  und LEDs immer über Treiber.

**In der Firmware nutzbar:** LIN für CP Plus/Alde (Weboberfläche → Gas/Heizung, ab Werk UART1-Buchse 48/47),
Hobby CI-BUS und Votronic Display-Link (Einstellungen → Fahrzeug bzw. Votronic: UART und Pins wählen), Akkumessung
(GPIO 49). Eigene Sensoren (DS18B20, Tanksonden …) hängen weiterhin an **Satelliten** – direkt am Panel gibt es dafür
noch keine Einstellung.

**Weitere Buchsen**

| Buchse | Pins | GPIO / Hinweis |
|---|---|---|
| **UART1** (HY2.0-4P, J2) | 1 RX, 2 TX, 3 3V3, 4 GND | **GPIO 48 (RX) / 47 (TX)**, direkt am P4, 3,3 V – frei, z. B. für Hobby, Votronic, einen RS485-Wandler oder einen LIN-Transceiver |
| **I2C** (HY2.0-4P, J13) | 1 SCL, 2 SDA, 3 3V3, 4 GND | I²C1 **GPIO 46 (SCL) / 45 (SDA)** über Pegelwandler (BSS138), 3,3 V; derselbe Bus wie Touch (0x5D) und Modul-Steckplatz – weitere Geräte mit freier Adresse möglich, die Firmware liest dort aber noch nichts aus |
| **UART3-IN** (XH2.54-4P, J10) | 1 TX, 2 RX, 3 5 V ein, 4 GND | **GPIO 34 (TX) / 33 (RX)** über MOSFET-Pegelwandler mit **5-V-Pegel**; zugleich 5-V-Versorgung des Panels. GPIO 34 ist ein Strapping-Pin – ein Gerät, das die Leitung beim Start auf Low zieht, kann den Start stören |
| **Modul-Steckplatz** (2 × 7 Pins, J9/J11) | SPI, UART, I²C, 3V3 (eigener Regler), 5 V | SPI2 **GPIO 8/7/6** (SCK/MISO/MOSI), **GPIO 9/10**, UART2 **GPIO 27 (TX) / 28 (RX)**, I²C1. Mit gestecktem Zigbee-Modul (H2) belegt – ohne Modul sind GPIO 6–10, 27 und 28 über die Buchsenleisten frei |
| Lautsprecher (2 × PH2.0, J4/J6) | links / rechts | I²S **GPIO 22/21/23**, Verstärker-Enable **GPIO 30** – siehe [Ton & Musik](Ton-und-Musik) |
| Akku (PH2.0, J3) | +, – | Lader TP4059; die Spannung misst nur der Hilfscontroller STC8, nicht der P4 → Spannungsteiler an GPIO 49 |
| microSD (J5) | – | SDMMC **1 Bit**: CLK 43, CMD 44, D0 39 (D1/D2 sind nicht am P4) |
| USB-C „UART“ (J1) / „USB“ (J16) | – | CH340K → **GPIO 37/38** (UART0: Konsole, Flashen) / USB des P4 (von der Firmware nicht genutzt) |
| Kamera (FPC 24-polig) | – | MIPI-CSI, I²C2 **GPIO 12/13**, Reset **GPIO 11** – nicht genutzt |
| STC8 (1 × 4, J8) | TX, RX, 3V3, GND | Programmierleiste des Hilfscontrollers STC8H1K08 (Akku, Laden) – **kein GPIO-Port** |

**Fest belegt** (nicht verwenden): 0/1 Uhrenquarz · 6–10, 27/28 Modul-Steckplatz · 11–13 Kamera · 14–19 SDIO zum
Funkchip C6 · 20 Mikrofon · 21–24, 26 I²S · 29 Hintergrundlicht-Versorgung · 30 Verstärker · 31 Hintergrundlicht (PWM) ·
32 C6-Reset · 33/34 UART3-Buchse · 35 BOOT-Taste · 36 Download-Strapping · 37/38 UART0 · 39/43/44 SD-Karte ·
40/42 Touch · 41 LCD-Reset · 45/46 I²C1 · 47/48 UART1-Buchse.

### 📌 Pinbelegung aller Panels

Welche Pins die Firmware auf jedem Panel selbst braucht und was für eigene Geräte (LIN für CP Plus/Alde, Hobby CI-BUS,
Votronic, RS485) und das Zigbee-Funkmodul (H2) übrig bleibt. Quelle sind die Pin-Tabellen der Firmware
(`src/board_p4_boards.cpp`, `src/app_config.h`, `src/board_crowpanel146.cpp`), die wiederum aus den Schaltplänen und
Beispielen der Hersteller stammen. Alle GPIOs haben **3,3-V-Pegel**, wo nichts anderes steht – nie 5 V oder 12 V direkt
anlegen; LIN braucht immer einen Transceiver (TJA1020/TJA1021/MCP2025). Was nur „laut Hersteller“ gilt, vor dem Löten
am eigenen Board nachmessen.

| Panel | Frei für eigene Geräte | Zigbee-Funkmodul (H2) | Von der Firmware belegt |
|---|---|---|---|
| **CrowPanel Advanced 7"** (EC-P4-7-V1.2, P4) | Buchse UART1: **GPIO 48 (RX) / 47 (TX)**; Steckleiste J7: **GPIO 2–5, 25, 50–54** (49 = Akkumessung); freie UARTs 1, 2, 4 – Einzelheiten [oben](Panels-und-Voraussetzungen) | Steckplatz J9/J11, UART3 **GPIO 27 (TX) / 28 (RX)** | Display MIPI-DSI, LCD-Reset 41, Licht 31 · Touch I²C 45/46, INT 42, Reset 40 · Funkchip C6 SDIO 14–19, Reset 32 · SD 39/43/44 · Ton I²S 21–23, Verstärker 30 · UART0 37/38 |
| **CrowPanel Advanced 9" / 10,1"** (EC-P4-9/10.1-V1.2, P4) | wie beim 7" (laut Elecrow gleiche Platine – nicht selbst geprüft) | wie beim 7" | wie beim 7" |
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0, P4) | Buchse UART: **GPIO 48 (RX) / 47 (TX)** (DIP-Schalter auf UART); weitere Pins der Steckleisten noch nicht geprüft | Steckplatz, **GPIO 31 (TX) / 32 (RX)** | Display RGB 2–19, 40, 41 · Touch I²C 45/46 (auch Hilfs-Controller STC8 für Licht/Verstärker), INT 42, Reset 36 · Funkchip C6 SDIO **49–54**, Reset 20 (deshalb keine Akkumessung an 49 – der STC8 misst) · SD 39/43/44 · Ton I²S 21–23 · UART0 37/38 |
| **Rundes 4"** (WS-P4-4C, P4) | Buchsen noch nicht aus dem Schaltplan geprüft | kein Steckplatz – noch nicht vorgesehen | Display MIPI-DSI, LCD-Reset 27, Licht 26 · Touch I²C 7/8 · Funkchip C6 SDIO 14–19, Reset 54 · SD 39/43/44 · UART0 37/38 · Ton (ES8311) noch nicht genutzt |
| **Waveshare 7B** (WS-S3-7B, S3) | UART-Stiftleiste **GPIO 15/16** (Schalter auf „UART“ – auf „RS485“ liegt dort der RS485-Wandler); reicht für **ein** Gerät. GPIO 6 ist frei, ob herausgeführt, ist nicht geprüft | – | Display RGB 0–3, 5, 7, 10, 14, 17, 18, 21, 38–42, 45–48 · I²C 8/9 (Touch, IO-Erweiterung 0x24), Touch-INT 4 · SD 11/12/13 (CS über IO-Erweiterung) · USB 19/20 (CAN liegt auch dort, nicht genutzt) · UART0 43/44 · 26–37 Flash/PSRAM |
| **Waveshare 4.3B** (WS-S3-4.3B, S3) | Schraubklemme: **RS485** (GPIO 43/44, vorbelegt), **CAN** (GPIO 15/16), **2 Eingänge, 2 Ausgänge** (über die IO-Erweiterung). Keine freien GPIOs für LIN | – | Display RGB wie 7B · I²C 8/9 (Touch, IO-Erweiterung CH422G), Touch-INT 4 · SD 11/12/13 · USB 19/20 (Log nur über USB) |
| **Waveshare 7" 800 × 480** (WS-S3-7, S3) | **RS485** GPIO 15/16 (vorbelegt). Keine freien GPIOs für LIN | – | Display RGB wie 7B · I²C 8/9 (Touch, CH422G), Touch-INT 4 · SD 11/12/13 · USB 19/20 (CAN liegt dort, deshalb aus) · UART0 43/44 (USB-UART-Buchse) |
| **CrowPanel Advance 7" 800 × 480** (EC-S3-7, S3) | laut Elecrow UART1-Buchse GPIO 19/20 (= USB-Pins des S3) – in der Firmware noch nicht genutzt; für LIN keine freien GPIOs | Steckplatz vorhanden, noch nicht genutzt (Funktionsschalter S0/S1) | Display RGB 3, 7, 9–14, 17, 18, 21, 38–42, 45–48 · I²C 15/16 (Touch 0x5D, STC8 0x30), Touch-INT 1 · SD 4/5/6 (nur bei Schalter „SD“) · UART0 43/44 |
| **Rundes 1,46"** (EC-S3-1.46, S3) | UART-Buchse hinten: **1 = RX (GPIO 44), 2 = TX (GPIO 43)**, 3 = 5 V, 4 = GND – **5-V-Pegel**; entweder Zigbee-Modul **oder** ein anderes Gerät | an der UART-Buchse (Regler und Pegelwandler nötig, siehe [Kabelanschlüsse](Kabelanschluesse)) | Display SPI 3, 9, 10, 11, Reset 14, Licht 46 · Versorgung 1/2 · Touch I²C 6/7, INT 5, Reset 13 · Drehknopf 41/42/45 · LED-Ring 48 (Daten), 17 (Versorgung) · Betriebs-LED 40 · USB 19/20 · keine SD-Karte |
| **Freenove 2,8" Touch** (FN-S3-2.8, S3) | Stecker „Expanded IO“: **GPIO 2, 3, 14, 21** (3,3 V; 14/21 nimmt das Zigbee-Modul, GPIO 3 ist Startpin) | Stecker „Expanded IO“: **GPIO 21 (TX) / 14 (RX)** | Display SPI 10–13, DC 46, Licht 45 · Touch I²C 15/16, INT 17, Reset 18 (Bus auch Codec ES8311) · SD (SDMMC) 38–41, 47, 48 · Akkumessung 9 · RGB-LED 42 · USB 19/20 |

- **Startpins** (beim Einschalten nicht nach Masse ziehen): ESP32-S3 GPIO 0, 3, 45, 46; ESP32-P4 GPIO 34–38.
- **LIN (CP Plus, Alde)**, Hobby CI-BUS, Votronic und RS485: Schnittstelle und Pins wählt man in der Weboberfläche;
  das Panel prüft, ob sie schon ein anderes Modul nutzt.

---
*Diese Seite wird aus der [README](https://github.com/cyclemat/simple-open-camper) erzeugt (`tools/make_wiki.py`) – Änderungen bitte dort.*
