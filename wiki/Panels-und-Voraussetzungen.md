# Panels und Voraussetzungen

## 📋 Voraussetzungen

- Ein Panel – Vergleich siehe [Welches Panel?](#-welches-panel--das-richtige-finden):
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
- Für CP Plus oder Alde: ein **LIN-Transceiver** (TJA1020/TJA1021/MCP2025, z. B. [bei Amazon](https://link.amazon/B0iOdFabL)) und ein RJ12-Kabel


<a id="welches-panel"></a>

## 🖥️ Welches Panel? – das richtige finden

> ⭐ **Unsere Empfehlung: ein Panel mit ESP32-P4** – am besten das **CrowPanel Advanced 7"** (EC-P4-7-V1.2). Nur der P4
> hat genug Reserve, um alle Module gleichzeitig zu nutzen, dazu einen eigenen Funkchip für WLAN und Bluetooth, einen
> Steckplatz für das Zigbee-Funkmodul, Ton und viele freie Anschlüsse. Die anderen Panels laufen auch – mit den
> Einschränkungen in der Tabelle.

| Panel | Bild | Chip | Stand | Vorteile | Nachteile |
|---|---|---|---|---|---|
| ⭐ **[CrowPanel Advanced 7"](Board-CrowPanel-Advanced-7-P4)** (EC-P4-7-V1.2) | 7", 1024 × 600 | P4 | getestet | viel Reserve, alle Module gleichzeitig, eigener Funkchip, Zigbee-Modul im Steckplatz, Ton, Tailscale, Regeln, viele freie GPIOs | teurer; Akku nur über eigenen Spannungsteiler messbar |
| **[CrowPanel Advanced 9" / 10,1"](Board-CrowPanel-Advanced-7-P4)** (EC-P4-9/10.1-V1.2) | 9" bzw. 10,1", 1024 × 600 | P4 | *Beta* | wie das 7", größeres Bild – gleiche Firmware | noch nicht an echter Hardware getestet |
| **[CrowPanel Advanced 5"](Board-CrowPanel-Advanced-5-P4)** (EC-P4-5-V1.0) | 5", 800 × 480 | P4 | *Beta* | P4-Reserve im kleinen Gehäuse, Akkumessung eingebaut, Zigbee-Steckplatz | weniger Kacheln je Seite (3 × 3), noch nicht getestet |
| **[Rundes 4"](Board-Waveshare-P4-4C)** (WS-P4-4C) | rund, 720 × 720 | P4 | *Beta* | eine große runde Kachel, P4-Reserve | kein Zigbee-Steckplatz, Ton noch nicht, kein Einstellungsmenü am Display, noch nicht getestet |
| **[P4 ohne Display](Board-Waveshare-P4-WIFI6)** (WS-P4-WIFI6) | – | P4 | *Beta* | klein und günstig, P4-Reserve, 25 freie GPIOs für Schalter/Relais und Sensoren, Zigbee-Modul an der Leiste | kein Bildschirm (Bedienung über Weboberfläche, App, Zusatzdisplays), WLAN nicht abschaltbar, noch nicht getestet |
| **[Waveshare 7B](Board-Waveshare-7B)** (WS-S3-7B) | 7", 1024 × 600 | S3 | getestet | günstig, Akkuanschluss mit Messung, SD-Karte, Uhrenchip | **interner RAM knapp** – nicht alle Module gleichzeitig; Bildstörungen bei viel Bewegung möglich; nur eine freie UART |
| **[Waveshare 4.3B](Board-Waveshare-43B)** (WS-S3-4.3B) | 4,3", 800 × 480 | S3 | *Beta* | läuft direkt an 7–36 V, RS485, CAN, 2 Ein- und 2 Ausgänge | RAM knapp, Licht nur an/aus, keine freien Pins für LIN, noch nicht getestet |
| **[Waveshare 7" 800 × 480](Board-Waveshare-7-800)** (WS-S3-7, ohne B) | 7", 800 × 480 | S3 | *Beta* | günstig, RS485 | RAM knapp, Licht nur an/aus, CAN nur statt USB, keine Akku-Anzeige, noch nicht getestet |
| **[CrowPanel Advance 7" 800 × 480](Board-CrowPanel-Advance-7-S3)** (EC-S3-7) | 7", 800 × 480 | S3 | *Beta* | IPS-Bild, Funkmodul-Steckplatz | RAM knapp; SD-Karte, Ton und Steckplatz teilen sich Pins; LIN-Pins selbst wählen; noch nicht getestet. **Nicht verwechseln** mit den P4-Modellen |
| **[Rundes 1,46"](Board-CrowPanel-146)** (EC-S3-1.46) | rund, 360 × 360 | S3 | getestet | klein, Drehknopf und LED-Ring – als Zusatzdisplay oder Mini-Panel | eine Kachel je Bildschirm, keine SD-Karte, Einrichten nur im Browser |
| **[Freenove 2,8" Touch](Board-Freenove-28)** (FN-S3-2.8) | 2,8", 320 × 240 | S3 | *Beta* | sehr günstig und klein, 4 Kacheln je Bildschirm, kapazitiver Touch, SD-Karte, Akkuanschluss mit Messung, alle Funktionen des runden Panels | kleines Bild, Einrichten nur im Browser, Ton nicht genutzt, noch nicht getestet |

Das **[CYD](Board-CYD)** (ESP32-2432S028R, 2,8") ist kein Panel, sondern Victron-Display, Satellit oder Zusatzdisplay.
Pinbelegung, Buchsen und freie Pins jedes Boards: **[Board-Infos](Board-Infos)**.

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
| **WS-P4-WIFI6** | Waveshare ESP32-P4-WIFI6 (Pico-Format, ohne Display, ESP32-P4) – Panel ohne Bildschirm *(Beta)* |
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
| Firmware-Größe | ~85 % des App-Bereichs (7 MB seit 0.2.65) | ~75 % des App-Bereichs |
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

### ESP32-S3-Panels: was dahintersteckt und wie es weitergeht

Die S3-Panels (Waveshare 7B, 4.3B, 7" 800 × 480, CrowPanel Advance 7") werden **weiter unterstützt** – aber nur mit
Tricks und mit Abstrichen bei den Funktionen. Der Chip ist für diese Firmware eigentlich zu klein.

**Warum der Speicher so knapp ist.** Der ESP32-S3 hat zwei Arten von Arbeitsspeicher:

- **Interner RAM (rund 270 KB nutzbar):** Hier müssen WLAN, Bluetooth, die Bildübertragung zum Display und der
  Webserver liegen – das lässt sich nicht verlagern. Gemessen am 7B mit 0.2.55 im Router-Modus, ohne eingerichtete
  Geräte: WLAN 54 KB, Display 45 KB, Webserver 13 KB; danach sind noch gut 40 KB frei, beim Start kurzzeitig nur 7 KB.
- **PSRAM (8 MB):** Viel Platz, aber langsamer und für Funk und Bildübertragung nicht nutzbar. Hier liegen
  Bildspeicher, Oberfläche und alles, was sich verlagern lässt.

**Der wichtigste Trick: Die Firmware läuft aus dem PSRAM.** Beim Start wird das Programm aus dem Flash in den PSRAM
kopiert und von dort ausgeführt. Der Grund ist das Display: Der S3 schiebt das Bild laufend selbst zum Bildschirm.
Immer wenn in den Flash geschrieben wird (Layout speichern, Einstellungen, Update), ist der Flash kurz gesperrt – läge
das Programm dort, stünde in dem Moment auch die Bildausgabe und das Bild würde flackern. Aus dem PSRAM läuft sie
weiter. Das kostet rund 4,7 MB PSRAM; deshalb meldet das Panel nur etwa 3,3 MB PSRAM „gesamt“. Internen RAM kostet es
nicht.

**Weitere Tricks:** Bildwiederholrate 25 Hz, Bluetooth-Speicher im PSRAM, Puffer nur bei Bedarf, Module ab Werk aus.

**Abstriche, mit denen du rechnen musst:**

- Nicht alle Module gleichzeitig – je mehr eingeschaltet ist, desto eher fehlt Speicher (Weboberfläche nicht
  erreichbar, WLAN startet nicht, Neustarts).
- WLAN und Bluetooth teilen sich Speicher und Antenne; mit vielen Bluetooth-Geräten wird es eng.
- Kein eingebauter MQTT-Broker, kein Tailscale, keine Regeln, kein Ton (siehe Tabelle oben).
- Neue Funktionen kommen zuerst und teilweise **nur** auf den P4; auf dem S3 bleiben sie weg, wenn der Speicher nicht
  reicht.
- Das **4.3B** hat derzeit ein ungelöstes Speicherproblem: Das WLAN startet dort nicht zuverlässig
  ([Issue #16](https://github.com/cyclemat/simple-open-camper/issues/16)).

Wer neu kauft, nimmt einen **P4**. Wer ein S3-Panel hat, kann es weiter nutzen – am besten mit wenigen Modulen.

## 📌 Einzelheiten je Board

Steckbrief, Pinbelegung, Buchsen, freie Pins für LIN, RS485, CAN und das Zigbee-Funkmodul sowie Besonderheiten stehen
je Board auf einer eigenen Seite: **[Board-Infos](Board-Infos)**.
