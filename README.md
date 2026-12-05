<p align="center">
  <img src="assets/banner.png" alt="Simple Open Camper (S.O.C.) – Touch-Panel für den Camper" width="100%">
</p>

<h1 align="center"><img src="assets/van-right.svg" height="36" alt=""> Simple Open Camper <img src="assets/van-left.svg" height="36" alt=""></h1>
<h3 align="center">S.O.C. – Touch-Panel für den Camper: Zigbee2MQTT, Gas, Wasser, Heizung und Bordtechnik – lokal, ohne Cloud, ohne Home Assistant</h3>

<p align="center">
  <img src="https://img.shields.io/badge/Hardware-ESP32--P4%20%7C%20ESP32--S3-0089D0" alt="Hardware">
  <img src="https://img.shields.io/badge/Display-1024%C3%97600%20Touch-blue" alt="Display">
  <img src="https://img.shields.io/badge/Framework-Arduino%20%2F%20ESP--IDF%205-orange" alt="Framework">
  <img src="https://img.shields.io/badge/Verbindung-MQTT%20%7C%20Bluetooth%20LE%20%7C%20LIN-blueviolet" alt="Verbindung">
  <img src="https://img.shields.io/badge/Satelliten-ESP32-0075A9" alt="Satelliten">
  <img src="https://img.shields.io/badge/Cloud-keine-brightgreen" alt="Ohne Cloud">
  <img src="https://img.shields.io/badge/Lizenz-PolyForm%20Noncommercial-blue" alt="Lizenz PolyForm Noncommercial">
  <img src="https://img.shields.io/badge/Status-Beta%20%2F%20Testing-yellow" alt="Status">
</p>

<p align="center">
  <strong>🇩🇪 Deutsch</strong> · <a href="README_EN.md">🇬🇧 English</a>
</p>

<p align="center">
  <a href="https://discord.gg/wvPvU5Mc6G"><img src="https://img.shields.io/badge/Discord-beitreten-5865F2?logo=discord&logoColor=white" alt="Discord beitreten"></a>
</p>

> **Licht, Gas, Heizung und Batterie auf einem Bildschirm – direkt per MQTT, Bluetooth und LIN-Bus.**

---

## 🚧 Beta – Tester und Ideen willkommen!

Das Panel läuft im Alltag mit Zigbee2MQTT (getestet mit **131 Geräten / 73 Kacheln**). Einige Module sind nach
offenen Protokollbeschreibungen gebaut, aber **noch nicht an echter Hardware getestet**:
Mopeka mit echtem Sensor, Truma CP Plus, Truma iNet X, Alde, WLED und Cerbo GX, die meisten Akku-Typen und
Power Stations sowie die neuen Sensoren **SuperSense**, **Simarine STRx**, **Ruuvi**, **SwitchBot**, Akkus von
**CS-BATTERIES**, die neue **[Wasserwaage](#-wasserwaage-wohnwagen-und-reisemobil-mit-mpu-6050-getestet)** für
Wohnwagen und Reisemobil und **[Ton & Musik](#-ton--musik-nur-p4-beta)** *(Beta)* am P4.

Wer eines davon hat und testen mag: Rückmeldungen, Logs und Ideen sind sehr willkommen!

💬 **Neu: [Discord-Server](https://discord.gg/wvPvU5Mc6G)** – Hilfe auf Deutsch in `#hilfe`, Austausch, Einbau-Fotos und
Beta-Tests. Bestätigte Fehler bitte weiterhin als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues).

---

## 🚀 Über das Projekt

Ein Wand-Panel mit 7-Zoll-Touch (1024 × 600), das Lampen und Schalter aus **Zigbee2MQTT direkt per MQTT** steuert –
ohne Home Assistant dazwischen. Dazu liest es Gasflaschen, Tanks, Victron-Geräte und die Heizung im Wohnmobil.
Das Layout baust du im Browser-Editor, den das Panel selbst ausliefert.

> 💡 **So fing es an:** Im Wohnwagen nutze ich selbst Home Assistant – aber für Licht und ein paar Werte braucht
> das System auf Dauer zu viel Strom. Gesucht habe ich etwas Sparsameres. So entstand das Panel als
> **Lichtsteuerung für den SMHUB Nano**: ein Bildschirm an der Wand, der die Zigbee-Lampen direkt schaltet.
>
> Auf die Idee, mehr daraus zu machen, hat mich meine
> [Truma-LevelControl-Integration für Home Assistant](https://github.com/cyclemat/HAOS-Truma-Levelcontrol-Integration)
> gebracht: Wenn das Panel den Gasstand selbst per Bluetooth lesen kann, braucht es dafür kein Home Assistant.
> Danach kamen Tanks, Victron, die Truma-Heizung, Alde und Satelliten dazu – Stück für Stück ist daraus das
> Bordpanel für den ganzen Camper gewachsen. Daher auch der neue Name: aus dem „Zigbee-Panel“ wurde
> **Simple Open Camper**.

- 🏠 Alles läuft **lokal** auf dem Panel – keine Cloud, kein Konto
- 📶 Eigenes WLAN möglich (Router-Modus) – kein Heimnetz nötig, ideal fürs Wohnmobil
- 🧩 Jedes Zusatzmodul lässt sich in `platformio.ini` aus- oder einbauen

---

## ✨ Funktionen

**Bedienung**
- 💡 **Kacheln** zeigen die echte Lichtfarbe (Farbe, Weißton, Helligkeitsbalken). Tippen schaltet, langes Drücken
  öffnet Helligkeit, Farbtemperatur, Sättigung und Farbrad – jeweils nur, wenn das Gerät es kann.
- 🗂️ **Mehrere Seiten** (Wischen oder Reiter), jede auf Wunsch mit eigenem Hintergrundbild (z. B. Grundriss).
- ✏️ **Web-Editor** unter `http://<panel>/`: Geräte per Drag & Drop anordnen, Größen, Symbole (Wohnen sowie Boot und Technik), Seiten,
  Hintergründe, Namen, Einstellungen, Firmware-Update übers WLAN. Ohne Panel-Verbindung startet er mit Demo-Daten.
- 🔒 **Zugangspasswort** für Editor und Weboberfläche – beim ersten Öffnen wird ein eigenes festgelegt.
- ⌨️ **Einstellungen am Panel** mit deutscher Bildschirmtastatur (QWERTZ, ä ö ü ß).
- 🌍 **Oberfläche auf Deutsch, Englisch, Spanisch oder Französisch** – weitere Sprachen leicht ergänzbar.
- 🌙 **Ruhezustand**: Abdunkeln, Schwarz (schont das LCD), dunkle Uhr oder hüpfendes Logo (eigenes PNG möglich).
- 💾 **Sicherung auf der SD-Karte**: Layout, Namen, alle Einstellungen, Sensoren, Logo und Hintergründe.
- 🕐 **Uhr von Hand stellen** für den Betrieb ohne Internet; sonst per Internet oder Browser.
- 🔋 **Akkuanzeige** in der Leiste (Ladestand, geschätzt: Akkubetrieb / lädt / USB voll).

**Geräte**
- 🐝 **Zigbee2MQTT** – Lampen und Schalter, auch große Netze
- 🔌 **Shelly** (Gen1 und Gen2+) über denselben Broker
- 🧩 **ESPHome, Tasmota & Co.** *(Beta)* – Geräte mit MQTT-Discovery erscheinen von selbst, wie Satelliten (Sensoren, Schalter, Lampen)
- 🌈 **WLED** über denselben Broker – Ein/Aus, Helligkeit, Farbe
- ⛽ **Truma LevelControl** per Bluetooth – bis zu vier Gasflaschen
- 🛢️ **Mopeka** per Bluetooth – bis zu vier Gas- und Tanksensoren
- ⚖️ **Senso4s** *(Beta)* – Gasflaschen-Waage Basic/Plus per Bluetooth, Füllstand in % und kg
- ☀️ **Victron** per Bluetooth („Instant Readout“) – Solarregler, Batteriemonitor, Ladebooster
- ⚡ **Votronic** *(Beta)* – Batteriecomputer/Smart Shunt, Solarregler, Ladegeräte und Ladebooster per Bluetooth (S-BC) oder Kabel (Display-Link)
- 🔌 **RS485 und Modbus** *(Beta)* – Geräte per Kabel statt Funk: eigene Satelliten (Relais, Dimmer, Sensoren) werden von selbst gefunden, dazu Modbus-Relaisplatinen von Waveshare (P4 und rundes Panel)
- 🔋 **Victron Cerbo GX** (Venus OS) per MQTT – Solar, Netz/Landstrom, Ladegerät, Batterie (SOC) und DC-System
- 🔥 **Truma-Heizung** (Combi/VarioHeat) – über **CP Plus** (LIN-Bus), **iNet X** (Bluetooth) oder die klassische
  **iNet Box** (Bluetooth, *Beta*)
- ♨️ **Alde-Warmwasserheizung** (Compact 3020, 3030, 3030 Plus) über den LIN-Bus
- 🔋 **Akkus mit Bluetooth-BMS** – Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES *(Beta)*,
  JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer: Ladezustand, Spannung, Strom, Temperatur, Zellen –
  nur lesen; Kopplungs-PIN bzw. Passwort aus der Hersteller-App möglich
- ⚡ **Power Stations** per Bluetooth – Bluetti, Allpowers, Anker SOLIX, EcoFlow, BrightEMS (Fossibot, AFERIY, Sydpower): Ladestand, Leistung, AC-/DC-Ausgang schalten
- 💧 **SuperSense-Tankmodul** *(Beta)* – bis zu vier Tanksensoren per Bluetooth
- 💧 **Simarine STRx** *(STR1 getestet, STR2/STR3 Beta)* – Tanksensoren STR1/STR2/STR3 per Bluetooth-Broadcast, offen oder verschlüsselt
- 📐 **Wasserwaage** *(mit MPU-6050 getestet, Ruuvi Beta)* – Wohnwagen (Seite und Stützrad in cm) oder Reisemobil (Keilhöhe je Rad), Sensor: Satellit
  mit MPU-6050 oder Ruuvi Tag; Nullpunkt und Einbaulage nur im Editor, mit Assistent
- 🔊 **Ton & Musik** *(Beta, nur P4)* – Warn- und Hinweistöne und Ansagen per Regel über den Lautsprecher-Anschluss;
  MP3-Musik von der SD-Karte gibt es als **Gimmick** obendrauf
- 🌡️ **Klima-Sensoren** *(Beta)* – **Ruuvi** Tag/Air und **SwitchBot** Meter/Meter Plus/Outdoor Meter: Temperatur,
  Luftfeuchte, Luftdruck, beim Ruuvi Air auch CO₂ und Feinstaub; das Panel hört nur mit, keine Kopplung
- 🔥 **Dieselheizung** *(Beta)* – Vevor/Hcalory, HeaterCC/AirHeater: anzeigen und bedienen (ein/aus, Stufe, Temperatur)
- 🧊 **Kühlbox** *(Beta)* – Alpicool, IceCube/Plug-in Festivals, Bodega u. a.: anzeigen und bedienen (ein/aus, Soll je Zone)
- 📡 **BTHome** *(Beta)* – Shelly BLU (Tür, Bewegung, Taster, H&T), Xiaomi mit pvvx-Firmware u. v. a., auch verschlüsselt
- 🐝 **Zigbee direkt** *(Beta, P4 und rundes Panel)* – mit dem ESP32-H2-Funkmodul ganz ohne Zigbee2MQTT: Geräte anlernen,
  Lampen, Steckdosen (mit Leistung und Verbrauch), Schalter und Sensoren als Kacheln
- 📲 **App „S.O.C. Live“** *(Beta, Android)* – das Panel aufs Handy, Tailscale eingebaut: Kacheln wie am Panel, antippen schaltet bzw. zeigt alle Werte
- 📱 **Live-Ansicht** – das Panel im Browser bzw. am Handy bedienen (`/live`), mit Passwort
- 🔐 **Tailscale** *(Beta, P4 und rundes Panel)* – Editor und Weboberfläche von unterwegs, ohne offenen Port und ohne
  Cloud: Panel per Link-Anmeldung ins eigene Tailnet
- 🧩 **Regeln** *(Beta, P4 und rundes Panel)* – Automationen mit grafischen Bausteinen (Blockly) im Editor, z. B. Bewegungslicht,
  Licht per Taster, Dimmen per Taster

**Drei Betriebsarten**

| Modus | Beschreibung |
|---|---|
| Netzwerk | Panel und Hub im Camp-WLAN |
| Router | Panel öffnet ein eigenes WLAN mit DHCP; der SMHUB Nano bucht sich ein, das Panel findet den Broker automatisch |
| Kombi | Eigenes WLAN für den Hub **und** Camp-WLAN, mit Internet-Weiterleitung (NAT) |

---

## 📋 Voraussetzungen

- Ein Panel – Vergleich siehe [Welches Panel?](#welches-panel):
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

---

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
jedes Panel frei hat, steht unter [Pinbelegung aller Panels](#-pinbelegung-aller-panels).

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
  Module, Bluetooth-Geräte, Batterien, Victron, Cerbo GX und die [GX Display Emulation](#-gx-display-emulation-beta).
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
  [GX Display Emulation](#-gx-display-emulation-beta).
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
[GX Display Emulation](#-gx-display-emulation-beta). **RS485** ist auf GPIO 15/16 vorbelegt (Modul ab Werk aus).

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
| Lautsprecher (2 × PH2.0, J4/J6) | links / rechts | I²S **GPIO 22/21/23**, Verstärker-Enable **GPIO 30** – siehe [Ton & Musik](#-ton--musik-nur-p4-beta) |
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
| **CrowPanel Advanced 7"** (EC-P4-7-V1.2, P4) | Buchse UART1: **GPIO 48 (RX) / 47 (TX)**; Steckleiste J7: **GPIO 2–5, 25, 50–54** (49 = Akkumessung); freie UARTs 1, 2, 4 – Einzelheiten [oben](#-anschlüsse-und-freie-gpios-am-crowpanel-p4) | Steckplatz J9/J11, UART3 **GPIO 27 (TX) / 28 (RX)** | Display MIPI-DSI, LCD-Reset 41, Licht 31 · Touch I²C 45/46, INT 42, Reset 40 · Funkchip C6 SDIO 14–19, Reset 32 · SD 39/43/44 · Ton I²S 21–23, Verstärker 30 · UART0 37/38 |
| **CrowPanel Advanced 9" / 10,1"** (EC-P4-9/10.1-V1.2, P4) | wie beim 7" (laut Elecrow gleiche Platine – nicht selbst geprüft) | wie beim 7" | wie beim 7" |
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0, P4) | Buchse UART: **GPIO 48 (RX) / 47 (TX)** (DIP-Schalter auf UART); weitere Pins der Steckleisten noch nicht geprüft | Steckplatz, **GPIO 31 (TX) / 32 (RX)** | Display RGB 2–19, 40, 41 · Touch I²C 45/46 (auch Hilfs-Controller STC8 für Licht/Verstärker), INT 42, Reset 36 · Funkchip C6 SDIO **49–54**, Reset 20 (deshalb keine Akkumessung an 49 – der STC8 misst) · SD 39/43/44 · Ton I²S 21–23 · UART0 37/38 |
| **Rundes 4"** (WS-P4-4C, P4) | Buchsen noch nicht aus dem Schaltplan geprüft | kein Steckplatz – noch nicht vorgesehen | Display MIPI-DSI, LCD-Reset 27, Licht 26 · Touch I²C 7/8 · Funkchip C6 SDIO 14–19, Reset 54 · SD 39/43/44 · UART0 37/38 · Ton (ES8311) noch nicht genutzt |
| **Waveshare 7B** (WS-S3-7B, S3) | UART-Stiftleiste **GPIO 15/16** (Schalter auf „UART“ – auf „RS485“ liegt dort der RS485-Wandler); reicht für **ein** Gerät. GPIO 6 ist frei, ob herausgeführt, ist nicht geprüft | – | Display RGB 0–3, 5, 7, 10, 14, 17, 18, 21, 38–42, 45–48 · I²C 8/9 (Touch, IO-Erweiterung 0x24), Touch-INT 4 · SD 11/12/13 (CS über IO-Erweiterung) · USB 19/20 (CAN liegt auch dort, nicht genutzt) · UART0 43/44 · 26–37 Flash/PSRAM |
| **Waveshare 4.3B** (WS-S3-4.3B, S3) | Schraubklemme: **RS485** (GPIO 43/44, vorbelegt), **CAN** (GPIO 15/16), **2 Eingänge, 2 Ausgänge** (über die IO-Erweiterung). Keine freien GPIOs für LIN | – | Display RGB wie 7B · I²C 8/9 (Touch, IO-Erweiterung CH422G), Touch-INT 4 · SD 11/12/13 · USB 19/20 (Log nur über USB) |
| **Waveshare 7" 800 × 480** (WS-S3-7, S3) | **RS485** GPIO 15/16 (vorbelegt). Keine freien GPIOs für LIN | – | Display RGB wie 7B · I²C 8/9 (Touch, CH422G), Touch-INT 4 · SD 11/12/13 · USB 19/20 (CAN liegt dort, deshalb aus) · UART0 43/44 (USB-UART-Buchse) |
| **CrowPanel Advance 7" 800 × 480** (EC-S3-7, S3) | laut Elecrow UART1-Buchse GPIO 19/20 (= USB-Pins des S3) – in der Firmware noch nicht genutzt; für LIN keine freien GPIOs | Steckplatz vorhanden, noch nicht genutzt (Funktionsschalter S0/S1) | Display RGB 3, 7, 9–14, 17, 18, 21, 38–42, 45–48 · I²C 15/16 (Touch 0x5D, STC8 0x30), Touch-INT 1 · SD 4/5/6 (nur bei Schalter „SD“) · UART0 43/44 |
| **Rundes 1,46"** (EC-S3-1.46, S3) | UART-Buchse hinten: **1 = RX (GPIO 44), 2 = TX (GPIO 43)**, 3 = 5 V, 4 = GND – **5-V-Pegel**; entweder Zigbee-Modul **oder** ein anderes Gerät | an der UART-Buchse (Regler und Pegelwandler nötig, siehe [Kabelanschlüsse](#-kabelanschlüsse-lin-bus-und-ci-bus)) | Display SPI 3, 9, 10, 11, Reset 14, Licht 46 · Versorgung 1/2 · Touch I²C 6/7, INT 5, Reset 13 · Drehknopf 41/42/45 · LED-Ring 48 (Daten), 17 (Versorgung) · Betriebs-LED 40 · USB 19/20 · keine SD-Karte |
| **Freenove 2,8" Touch** (FN-S3-2.8, S3) | Stecker „Expanded IO“: **GPIO 2, 3, 14, 21** (3,3 V; 14/21 nimmt das Zigbee-Modul, GPIO 3 ist Startpin) | Stecker „Expanded IO“: **GPIO 21 (TX) / 14 (RX)** | Display SPI 10–13, DC 46, Licht 45 · Touch I²C 15/16, INT 17, Reset 18 (Bus auch Codec ES8311) · SD (SDMMC) 38–41, 47, 48 · Akkumessung 9 · RGB-LED 42 · USB 19/20 |

- **Startpins** (beim Einschalten nicht nach Masse ziehen): ESP32-S3 GPIO 0, 3, 45, 46; ESP32-P4 GPIO 34–38.
- **LIN (CP Plus, Alde)**, Hobby CI-BUS, Votronic und RS485: Schnittstelle und Pins wählt man in der Weboberfläche;
  das Panel prüft, ob sie schon ein anderes Modul nutzt.

---

## 📦 Installation

1. VS Code und PlatformIO installieren, diesen Ordner öffnen (Pfad ohne Leerzeichen, z. B. `C:\zp\simply-open-camper`).
2. Board über die USB-C-Buchse **„UART“** anschließen – dort kommen auch die Logs an.
3. Umgebung wählen: `waveshare-7b`, `crowpanel-p4` oder `crowpanel-146` (im PlatformIO-Menü), dann
   **PlatformIO: Upload**. Beim Waveshare dauert der **erste Build 10–20 Minuten**, weil das Arduino-Framework mit
   eigenen Einstellungen neu gebaut wird (XIP aus PSRAM gegen Bildflackern, NAT für den Kombi-Modus).
4. Vor dem Hochladen fragt das Terminal nach **Enter** – Zeit zum Anstecken.
5. Danach führt das Panel durch die Einrichtung.
6. Beim ersten Öffnen des Editors (`http://<panel>/`) ein eigenes **Zugangspasswort** festlegen (ab Werk
   `panelsat`). Vergessen? Am Panel unter **Einstellungen → Netzwerk** zurücksetzen (rundes Panel: seriell `webpw`).

### 📁 Fertige Firmware ohne neu zu bauen

**⚡ [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) (am einfachsten):** im Browser öffnen (Chrome oder Edge am PC), Gerät per USB anschließen,
Firmware wählen – ohne Download und ohne Installation. Bereiche **Panels** und **Satelliten und Zubehör**, je Gerät
**„Nur Firmware (Update)“** (Einstellungen bleiben) oder **„Komplett (neu einrichten)“**; P4 und rundes Panel
zusätzlich auf **Español** und **Français**.

> ⚠️ **P4 ab 0.2.7: neue Speicheraufteilung** (2 × 6 MB Programm statt 2 × 4 MB, die Firmware passte nicht mehr).
> Einmal mit dem Online-Flasher **„Nur Firmware (Update)“** aufspielen – das schreibt die neue Aufteilung mit,
> die **Einstellungen bleiben** (WLAN, Geräte, Passwörter). Das **Dateisystem ist danach leer**: Kachel-Anordnung,
> Regeln, Hintergrund- und Logo-Bilder vorher sichern (Einstellungen → Sicherung auf SD) und danach zurückspielen.
> Ein Update über die Weboberfläche lehnt ein P4 mit alter Aufteilung mit „Datei zu groß“ ab – dann einmal per USB.

**Web-Flasher auf dem eigenen Rechner:** Doppelklick auf **`flasher.bat`** im Projektordner (bzw. `python tools/flasher.py`).
Das startet einen kleinen Webserver nur für diesen Rechner und öffnet **http://localhost:8765/flasher/** – mit den
Bereichen **Panels** und **Satelliten und Zubehör**. Je Gerät wählbar: Firmware aus dem **GitHub-Release** oder die
hier **lokal gebaute** (neuester Stand), und **„Nur Firmware (Update)“** (Einstellungen bleiben) oder **„Komplett (neu
einrichten)“** (alles gelöscht). Gerät per USB anschließen, Knopf drücken, Anschluss wählen – Chrome oder Edge am PC.

Jeder Build legt seine Dateien zusätzlich in **`release/lokal/`** ab (nicht im Git) – je Umgebung immer nur die
neueste:

| Datei | Wofür |
|---|---|
| `<umgebung>.bin` | Komplettdatei (Bootloader, Partitionen, App) – mit esptool ab Adresse `0x0` schreiben. **Löscht die Einstellungen** (nur für neue Geräte) |
| `<umgebung>-update.bin` | nur die App – für Updates über die Weboberfläche des Geräts, oder per USB an Adresse `0x10000` (Einstellungen bleiben) |
| `esp32-updater@0x2F0000.bin` | kleiner Updater der 4-MB-Geräte, an die angegebene Adresse |
| `stand.txt` | Version und Zeitpunkt je Umgebung |

Beispiele: neues Gerät `esptool --port COM11 write-flash 0x0 release/lokal/esp32-relay16.bin`,
eingerichtetes Gerät (Einstellungen behalten) `esptool --port COM11 write-flash 0x10000 release/lokal/esp32-relay16-update.bin`

### 🛠 Wartung und Diagnose

- **Debug-Log (Fehlersuche):** in der Weboberfläche einschalten (Panel: Editor → Einstellungen → Info; Satelliten,
  Victron-Display, Zusatzdisplays: Karte „Fehlersuche“), **ab Werk aus**. Schreibt alle Meldungen der Firmware mit
  Uhrzeit mit, dazu alle 60 s Speicher, WLAN und Verbindungen (MQTT, Cerbo …) und beim Start den Grund des letzten
  Neustarts (Absturz, Watchdog, Spannungseinbruch). Mit SD-Karte (P4, Waveshare, CYD mit Kartenslot) als Dateien
  `log-NNNNN.txt` (je bis 1 MB, die letzten 10; Panel: `panel/logs`, CYD: `logs`), sonst die letzten 8–64 KB im
  Arbeitsspeicher. Ansehen, herunterladen und löschen direkt im Browser. Ausgeschaltet belegt er keinen Speicher.
- **Funkmodul (P4):** Der Funkchip ESP32-C6 (WLAN/Bluetooth, ESP-Hosted) hat eine eigene Firmware. Passt sie nicht zur
  Panel-Firmware, zeigen Editor → Einstellungen → Info und das Panel unter Info den Stand und den Knopf **Funkmodul
  aktualisieren**: Das Panel lädt die passende Datei aus dem Internet und schreibt sie selbst (etwa eine Minute), danach
  Neustart. Ohne Internet: Datei als `c6.bin` auf die SD-Karte, Knopf „Aus SD-Datei“. Keine Automatik. Der Online-Flasher
  kann den Funkchip nicht erreichen (er hängt hinter dem P4 am SDIO-Bus).
- `tools/embed_web.py` packt bei jedem Build den Editor gzip-komprimiert in die Firmware.
- `tools/upload_wait.py` wartet vor dem Hochladen auf Enter (`PANEL_UPLOAD_NOWAIT=1` schaltet es ab).
- `pio run -e check-all` baut zur Probe eine Variante mit **allen** Modulen (nicht zum Hochladen gedacht).
- **32 statt 16 Netzwerk-Sockets (P4 und rundes Panel)**: Die veröffentlichten Firmware-Dateien kommen seit 0.2.8 aus den
  Umgebungen `crowpanel-p4-sock32` und `crowpanel-146-sock32` (eigene Projektordner `p4-sock32/` und
  `crowpanel146-sock32/`). Webserver, eingebauter MQTT-Broker, Tailscale, Home Assistant und UDP teilen sich den
  Socket-Vorrat; mit 16 hing der Webserver bei vielen Diensten gleichzeitig. Die Socket-Zahl steckt in den fertig
  übersetzten Framework-Bibliotheken, darum übersetzt der **erste Build** sie neu (**1–2 Stunden**, eigener Paketordner,
  die normalen Umgebungen bleiben unberührt). Beim P4 werden dabei die Versionen der Funkchip-Bausteine festgehalten
  (`tools/pin_components.py`, sonst kein WLAN). Außerdem liegen dort der Bluetooth-Host-Speicher und (P4) die
  Netzwerkpuffer im PSRAM, der Bluetooth-Host-Task hat mehr Stapel, das runde Panel erlaubt 5 statt 3 gleichzeitige
  Bluetooth-Verbindungen. Die Umgebungen `crowpanel-p4` und `crowpanel-146` (16 Sockets, 3–4 Minuten Build) bleiben als
  Rückfall. Am P4 getestet, am runden Panel noch nicht *(Beta)* – macht es Probleme, gehen wir auf 16 zurück.
- **Bluetooth und WLAN teilen sich die Antenne.** Der Dauerscan (Victron, Mopeka, Ruuvi …) lauscht deshalb nur 12–15 %
  der Zeit; neue Werte kommen etwa alle 5–10 s, die Kachel zeigt das Alter. Läuft keine Suche, hört das Panel nur noch
  auf die eingerichteten Geräte (Whitelist im Controller, bis 12 Geräte) – fremde Geräte auf dem Platz belasten es dann
  nicht mehr. Nach dem Start und alle 10 Minuten (falls ein Gerät fehlt) lauscht es eine Minute offen. Während der
  Editor oder die App benutzt wird, scannt der P4 sparsam weiter (5 %), die S3-Panels pausieren den Scan. *(Beta)*
- Nur nötig, wenn du Schriften, Icons oder den Editor änderst:

```sh
python3 tools/gen_icons.py     # Icons: lädt Phosphor-SVGs, rendert mit Chrome headless (oder node tools/gen_icons.js mit react-icons + sharp)
python3 tools/gen_fonts.py     # LVGL-Schriften aus Inter + Icons
python3 tools/build_editor.py  # web/editor.src.html -> web/editor.html
python3 tools/eagle_pins.py <schaltplan.sch>  # Pinbelegung aus einem Eagle-Schaltplan (z. B. neue CrowPanel-Revision)
```


#### 🐞 Fehler finden und melden

**1. Debug-Log einschalten** (siehe oben), den Fehler nachstellen und das Log im Browser herunterladen. Es zeigt auch,
warum das Panel zuletzt neu gestartet ist.

**2. Serielle Konsole:** Panel mit dem USB-Kabel, über das auch geflasht wird, an den PC anschließen und ein Terminal mit
**115200 Baud** öffnen – z. B. den Serial Monitor von PlatformIO oder der Arduino IDE, PuTTY oder ein anderes
Terminalprogramm. Befehl eintippen, Enter drücken. Beim Öffnen des Ports kann das Panel neu starten, das ist normal.
Die Konsole zeigt alle Meldungen der Firmware live mit – auch dann, wenn das Display schwarz bleibt.

**Display oder Weboberfläche gehen nicht?** Dann das Debug-Log über die Konsole schalten: `log an` (bleibt auch nach
einem Neustart an), `log zeigen` gibt die letzten 8 KB aus, `log aus` schaltet es wieder ab. Mit SD-Karte liegen die
Dateien danach in `panel/logs` und lassen sich am PC lesen.

| Befehl | Was er zeigt bzw. tut |
|---|---|
| `help` | alle Befehle, die diese Firmware kennt |
| `debug` (auch `info`, `status`) | Firmware-Version, Laufzeit, **Grund des letzten Neustarts** (Absturz, Watchdog, Unterspannung), Speicher, WLAN mit Signalstärke und IP, MQTT, Verbindungen |
| `boot` | Speicherverbrauch beim Start, Schritt für Schritt |
| `tasks` | laufende Aufgaben mit ihrer Stapelreserve |
| `sockets` | belegte Netzwerkverbindungen |
| `ble` | zählt 20 Sekunden lang die Bluetooth-Geräte in der Nähe |
| `log`, `log an`, `log aus`, `log zeigen` | Debug-Log: Stand, ein-/ausschalten, die letzten 8 KB ausgeben |
| `rs485`, `can`, `can mit`, `can stop`, `dio`, `do 0 ein` | RS485, CAN und Ein-/Ausgänge (nur Boards und Firmwares mit diesen Modulen) |
| `votronic`, `hobby`, `hymer`, `vctl`, `rules` | Stand des jeweiligen Moduls |
| `touch` | rundes CrowPanel: 20 s lang Touch-Rohwerte |
| `lcd`, `lcd takt 14`, `lcd puffer 20`, `lcd sync pclk 0`, `lcd speichern`, `lcd zurück` | ESP32-S3-Panels (Waveshare, CrowPanel S3): Display-Timing ansehen und ohne neue Firmware ändern – der Pixeltakt wirkt sofort, Puffer und Flanken nach `lcd speichern` und Neustart; `lcd zurück` stellt die Vorgaben wieder her |
| `c6update`, `c6datei` | P4: Funkchip aus dem Internet bzw. von der SD-Karte aktualisieren |
| `zb …` | P4 mit Zigbee-Modul: Zigbee-Diagnose (`zb`, `zb list`, `zb diag` …) |
| `webpw` | Passwort der Weboberfläche auf `panelsat` zurücksetzen |
| `reboot` (`neustart`) | Neustart |

Satelliten, Victron-Display und Zusatzdisplays haben dafür in ihrer Weboberfläche die Karte „Fehlersuche“.

**3. Typische Fehlerbilder**

- **Display flackert oder zeigt Bildfehler** (vor allem Waveshare mit ESP32-S3):
  - Nur bei **niedriger Helligkeit**? Dann ist es das Hintergrundlicht – Helligkeit etwas höher stellen.
  - Nur auf Seiten mit **Hintergrundbild** oder vielen Kacheln? Der ESP32-S3 liest das Bild ständig aus dem PSRAM;
    viel gleichzeitige Arbeit (WLAN, Bluetooth, Bild) kann ihn kurz ausbremsen. Testweise ohne Hintergrundbild.
  - **Streifen, verschobenes Bild oder Neustarts** zusammen mit Flackern: oft die Stromversorgung – Netzteil mit
    5 V und mindestens 2 A, kurzes, gutes USB-Kabel. `debug` zeigt nach einem Neustart „Unterspannung“.
  - Bitte melden mit: Gerät und Platinenrevision, Firmware-Version, **Video** (Handy, gern in Zeitlupe), Helligkeit,
    betroffene Seite (mit/ohne Hintergrundbild) und der Ausgabe von `debug`.
  - **Selbst probieren** (ESP32-S3-Panels): `lcd` zeigt das Timing. `lcd takt 14` senkt den Pixeltakt sofort (Vorgabe
    16 MHz bzw. 7B 22,9 MHz) – wird es besser, mit `lcd speichern` behalten. Danach `lcd puffer 20` (mehr Puffer) und
    die Flanken (`lcd sync pclk 0`) ausprobieren, jeweils `lcd speichern` und `reboot`. Stimmt das Bild nicht mehr:
    `lcd zurück`. Bitte den Wert, der hilft, mit der Ausgabe von `lcd` melden.
- **Panel startet neu:** `debug` zeigt den Grund (Absturz, Watchdog, Unterspannung). Debug-Log einschalten und das Log
  mit dem Neustart mitschicken.
- **Gerät erscheint nicht oder Werte bleiben aus:** `ble` (ist das Gerät in Reichweite?), `debug` (WLAN-Signal in dBm,
  MQTT verbunden?).
- **Weboberfläche nicht erreichbar oder Passwort vergessen:** `debug` zeigt die IP-Adresse, `webpw` setzt das Passwort
  zurück.

**4. Fehler melden:** als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues). Bitte dabei:

- Gerät (Kürzel aus der Tabelle oben, z. B. `WS-S3-7B`) und Platinenrevision
- Firmware-Version (Editor → Einstellungen → Info oder `debug`)
- was passiert, was du erwartet hast und wie man es nachstellen kann
- bei Anzeigefehlern ein Foto oder Video
- das Debug-Log bzw. die Ausgabe von `debug` und `boot`

Vor dem Hochladen WLAN-Namen, IP-Adressen außerhalb des Heimnetzes und Zugangsdaten unkenntlich machen.

---

## ⚙ Konfiguration

### Module ein- und ausschalten (`platformio.ini`)

| Abschnitt | Schalter | Bedeutung |
|---|---|---|
| `[features]` | `wled = 1` | WLED über MQTT |
| | `cerbo = 1` | Victron Cerbo GX über MQTT |
| | `lang = de` | Sprache der Panel-Oberfläche: `de`, `en`, `es`, `fr` |
| | `hymer = 1` | Hymer Connect über Bluetooth (an/aus dann in den Einstellungen; Satellit: `[sat] hymer`) |
| `[truma]` | `cpplus = 1` | Truma CP Plus über LIN einbauen (ab Werk aus, einschalten in der Weboberfläche) |
| | `lin_uart`, `lin_rx`, `lin_tx`, `lin_en` | Vorbelegung des LIN-Anschlusses in der Weboberfläche (Standard UART2) |
| | `inetx = 1` | Truma iNet X über Bluetooth (an/aus dann in den Einstellungen) |
| | `inetbox = 1` | klassische Truma iNet Box über Bluetooth *(Beta)* (ab Werk aus, an/aus in den Einstellungen) |
| `[alde]` | `enabled = 1` | Alde über LIN einbauen (ab Werk aus; das Panel ist LIN-Master) |
| | `model`, `baud`, `checksum`, `red_uart`, `red_rx` | nur Vorbelegung – Modell, Baudrate, Prüfsumme und roter Bus werden in der Weboberfläche gewählt |

Truma LevelControl, Mopeka und Victron sind immer eingebaut und werden am Panel unter
**Einstellungen → Gas/Heizung** bzw. **Victron** ein- und ausgeschaltet. Was aus ist, wird nicht gesucht und
belastet Funk und WLAN nicht.

### 🌍 Sprachen & Wörterbücher

| Bereich | Sprachen | Auswahl | Wörterbuch | Werkzeug |
|---|---|---|---|---|
| **Panel** (Bildschirm) | Deutsch, Englisch, Spanisch, Französisch | `lang` unter `[features]` in `platformio.ini` | `src/i18n/<kürzel>.h` | `tools/i18n_update.py` |
| **Browser-Editor** | Deutsch, Englisch | automatisch wie das Panel, oder `http://<panel>/?lang=en` | `web/i18n/<kürzel>.json` | `tools/i18n_editor.py` |

Die Texte im Quellcode sind deutsch – sie sind gleichzeitig der **Schlüssel** im Wörterbuch. Fehlt eine
Übersetzung, erscheint einfach der deutsche Text; es geht nichts kaputt. Gerätenamen werden nie übersetzt.

#### 📖 Wörterbuch des Panels (`src/i18n/<kürzel>.h`)

Eine Zeile pro Text: links deutsch (nicht ändern), rechts die Übersetzung, dahinter als Hilfe die Fundstelle.

```c
{"Einstellungen", "Settings"},                       // src/ui/ui_settings.cpp:1424
{"vor %ld Min.", "%ld min ago"},                     // src/ui/ui_gas.cpp:29
{"Kein Echo – Sensor richtig angebracht?", ""},      // leer = bleibt deutsch
```

**Neue Sprache** (z. B. Italienisch):

1. `python tools/i18n_update.py it` – legt `src/i18n/it.h` mit allen Texten an (rechts leer).
2. Die rechte Seite übersetzen.
3. In `platformio.ini` `lang = it` setzen und bauen.

#### 📖 Wörterbuch des Editors (`web/i18n/<kürzel>.json`)

Ein JSON-Objekt: deutscher Text → Übersetzung. `{}` steht für einen veränderlichen Teil (Zahl, Name …) und wird
in der Übersetzung in derselben Reihenfolge eingesetzt.

```json
{
 "Einstellungen": "Settings",
 "vor {} Min.": "{} min ago",
 "„{}“ heißt danach überall „{}“ – auch in Home Assistant.": "“{}” will then be called “{}” everywhere – including Home Assistant."
}
```

**Neue Sprache** (z. B. Französisch):

1. `python tools/i18n_editor.py fr` – legt `web/i18n/fr.json` mit allen Texten an (Übersetzungen leer).
2. Die Werte übersetzen.
3. `python tools/i18n_editor.py` erneut ausführen – baut die Wörterbücher in `web/editor.src.html` und
   `web/editor.html` ein. Danach bauen und hochladen.

#### ✍️ Regeln für Übersetzer

- **Links bzw. den Schlüssel nie ändern** – daran wird der Text im Code erkannt.
- **Platzhalter beibehalten:** im Panel `%s`, `%d`, `%u`, `%ld`, `%.1f`; im Editor `{}`. Anzahl und Reihenfolge
  müssen passen.
- **Leerzeichen am Anfang/Ende beibehalten** (z. B. `"  ·  Boiler "`) – solche Stücke werden mit anderen Texten
  zusammengesetzt.
- Die Schriften des Panels enthalten den Latin-1-Bereich (á é í ó ú ñ ç à è ê ü ß …), aber z. B. kein „œ“
  und keine nicht-lateinischen Schriften.
- **Neue Texte im Code:** `python tools/i18n_update.py` bzw. `python tools/i18n_editor.py` tragen sie in alle
  Wörterbücher ein; mit `--report` sehen sie nur nach, was noch fehlt.

Pull Requests mit neuen oder verbesserten Übersetzungen sind sehr willkommen!

### SMHUB Nano

- **Netzwerk-Modus:** Am Nano unter **Einstellungen → MQTT** „Allow External“ einschalten. Am Panel die IP des
  Nano eintragen (Port 1883, Basis-Topic `zigbee2mqtt`).
- **Router-Modus:** Am Panel **Netzwerk → Router** wählen (Panel startet neu). Am Nano unter WLAN das Panel-WLAN
  wählen (2,4 GHz) – Name und Passwort stehen am Panel. Der Editor ist dann unter `http://192.168.4.1/` erreichbar.
- **Funkkanäle:** WLAN und Zigbee teilen sich 2,4 GHz. Zigbee2MQTT nutzt standardmäßig Kanal 11 → Panel-WLAN
  auf 13 lassen. Im Kombi-Modus folgt das Panel-WLAN dem Kanal des Camp-WLANs.

---

## 📡 Geräte einrichten

### ⛽ Truma LevelControl

- Der Sensor sendet nur alle paar Minuten und erlaubt **eine Verbindung gleichzeitig**. Ist die Truma-App,
  Home Assistant oder der Victron GX gerade verbunden, versucht es das Panel beim nächsten Durchgang erneut.
- Die Suche läuft bis zu drei Minuten; Abfrageintervall 5 bis 60 Minuten (Standard 10).
- Die letzte Messung bleibt über Neustarts erhalten.

### 🛢️ Mopeka

- Unterstützt: Pro Check, Pro Plus, Pro Check Universal, Pro Check H2O, Lippert BottleCheck, Pro-200, TD40/TD200
  und die älteren Standard-Sensoren. Das Panel hört nur mit – die Mopeka-App bleibt nutzbar.
- Beim Suchen kurz die **Sync-Taste** am Sensor drücken – er wird dann als „Taste gedrückt“ markiert.
- Flaschentyp in der Detailansicht wählen: 6/11/14 kg (Europa), 20/30/40 lb (USA) oder eigene Werte (mm, kg/l).

### ⚖️ Senso4s *(Beta, ungetestet)*

- Die Gasflaschen-Waage **Senso4s Basic / Plus** steht unter der Flasche und sendet den Füllstand in % offen per
  Bluetooth (alle 15 Minuten neu). Keine Kopplung, kein Passwort, die Senso4s-App bleibt nutzbar.
- Flasche (Leergewicht, Inhalt) und Nullabgleich einmal in der **Senso4s-App** einrichten.
- Einrichten wie ein Mopeka-Sensor: Bluetooth-Protokoll **Mopeka** einschalten, **Mopeka → Suchen** – die Waage
  erscheint als „Senso4s Basic“ bzw. „Senso4s Plus“. Flaschengröße wählen, dann rechnet das Panel die kg aus.
- Hinweise der Waage stehen im Status: Nullabgleich nötig, Einstellfehler, Batterien leer, beim Plus Warnungen zu
  Temperatur, Neigung oder Bewegung.

### 🔋 Akkus und Power Stations

- Am Panel **Einstellungen → Akkus (BMS)** bzw. **Power Stations** → „Suchen“, im Editor Reiter **Akkus**.
- **App des Herstellers vorher schließen** – die meisten Akkus sprechen nur mit einem Gerät.
- Verlangt der Akku eine **Kopplungs-PIN** (z. B. Super B) oder hat er in seiner App ein **Passwort** (z. B.
  CS-BATTERIES), dieses im Feld „PIN / Passwort“ eintragen. Das Panel zeigt an, wenn der Akku danach fragt.
- **CS-BATTERIES** *(Beta, ungetestet)*: JBD-BMS mit Anmeldung – die Anmeldung der App erledigt das Panel selbst,
  nur ein eigenes Passwort muss eingetragen werden.
- **Zellspannungen:** Bei vielen Akkus sieht man jede einzelne Zelle – JBD/Xiaoxiang, CS-BATTERIES, JK-BMS, Daly/Bulltron,
  ANT, Eco-Worthy, Renogy, Vatrer und Power Quarry/Shentec. **Akku-Kachel lange drücken**: Fenster mit allen Werten,
  die der Akku liefert (Spannung, Strom, Leistung, Restzeit, Temperatur, Zyklen, Gesundheit, Kapazität, Alarme) und
  allen Zellen als Kästchen – die höchste orange, die niedrigste blau umrandet, dazu die Differenz (Δ).
- PIN/Passwort und Entfernen gibt es nur in den Einstellungen, nicht im Fenster der Kachel.
- Nur lesen – am Akku wird nichts geschaltet oder eingestellt. Power Stations: AC-/DC-Ausgang schaltbar.
- **BrightEMS** *(Beta, ungetestet)*: alle Power Stations, die mit der App **BrightEMS** laufen – Fossibot F2400/F3600
  (Pro), AFERIY P210/P310, Sydpower N052/N066, ABOK. Erkannt am Namen („FOSSIBOT…“, „SYDPOWER…“, „AFERIY…“,
  „POWER-…“) bzw. am Bluetooth-Dienst A002; wird sie nicht erkannt, im Editor (Reiter Akkus → Suchen) unter „Andere
  Bluetooth-Geräte in der Nähe“ von Hand **BrightEMS** wählen. Ladestand, Leistung rein/raus, Restzeit, AC- und DC-Ausgang schalten.

### 💧 Simarine STRx-Tanksensoren *(STR1 getestet, STR2/STR3 Beta)*

Die Simarine-Tanksensoren **STR1** (analog), **STR2** (NMEA 2000) und **STR3** (RV-C) können ihren Füllstand per
Bluetooth senden („Broadcast“). Das Panel hört nur mit – keine Kopplung, **kein App-Key nötig**.
Der **STR1** ist am echten Sensor erfolgreich getestet; STR2 und STR3 sind noch ungetestet.

1. In der App **Simarine Connect** den Tank einrichten (Höhe, Inhalt, Tankart, Kalibrierung).
2. Je Sensor **Device Management → Broadcast Settings → Broadcast Mode** einschalten – **ab Werk ist er aus**.
3. Modus wählen:
   - **Open** – Füllstand, Inhalt und Tankart für jeden lesbar. Nichts weiter einzutragen; am einfachsten zum Ausprobieren.
   - **Low / Medium / High Security** – Füllstand verschlüsselt. Jeder Sensor hat **seinen eigenen Schlüssel**: in der
     App **Show Encryption Key** antippen und die **32 Zeichen** beim Hinzufügen bzw. später im Feld **PIN / Passwort**
     eintragen. Der Schlüssel ist nicht die 4-stellige Geräte-PIN der App. Bei Medium/High sendet der Sensor Inhalt und
     Tankart nicht mit – dann zeigt das Panel nur Prozent.
4. **Simarine-App schließen bzw. vom Sensor trennen** – solange ein Handy verbunden ist, sendet der Sensor nicht.
5. Am Panel **Sensoren → Sensoren suchen** (Editor: Reiter Sensoren). Der Sensor erscheint als „Simarine STRx“. Hinzufügen –
   Kachel mit Füllstand, im Detail Inhalt in Litern, Tankart und ob der Funk offen oder verschlüsselt ist.

Fehlt der Wert, steht der Grund im Status: Broadcast aus, Schlüssel fehlt, Schlüssel passt nicht. Wird der Schlüssel in
der Simarine-App neu erzeugt, den neuen eintragen. Nicht als einzige Messung für sicherheitskritische Füllstände nutzen.

### 🔥 Dieselheizung *(Beta, ungetestet)*

- China-Dieselheizungen mit Bluetooth: **Vevor/Hcalory** mit der App „AirHeaterBLE“ (auch verschlüsselte Variante) und
  **HeaterCC/AirHeater**. Namen wie BYD-…, Heater…, „Air Heater“, HC-…, BAC-…, CRONUS…, Hcalory…, boygu… werden erkannt.
- **Booyood** (z. B. **Nordkapp**, App „Booyood“): alle drei Protokollversionen – auch die neue **V2.1** („FE AA“,
  verschlüsselt mit der MAC der Heizung, Anmeldung mit der PIN) wird automatisch erkannt. Protokoll:
  [docs/protokolle/booyood_ble.md](docs/protokolle/booyood_ble.md).
- Einrichten unter **Gas/Heizung → Heizung suchen** (Editor: Reiter Gas/Heizung), erscheint als „Dieselheizung“. App vorher schließen.
- Kachel: an/aus, Stufe bzw. Solltemperatur, Innenraumtemperatur; Fehler (E1…E10) rot.
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Stufe ±**, **Solltemperatur ±**. Auf dem Victron-Display in
  der Weboberfläche (Akku-Karte).
- Sicherheit: nur Ein/Aus, Stufe und Temperatur – keine Pumpen- oder Einstellwerte. Meldet die Heizung einen Fehler,
  ist nur noch Ausschalten möglich. Abstand zwischen Befehlen mind. 0,7 s.
- Passkey der App ist ab Werk 1234; wer ihn geändert hat, trägt ihn im Feld **PIN / Passwort** ein.
- Noch nicht: Hcalory MVP1/MVP2 und Sunster (andere Protokolle).

### 🧊 Kühlbox *(Beta, ungetestet)*

- Kompressor-Kühlboxen mit den Apps **Alpicool / Car Fridge Freezer** und **IceCube / Plug-in Festivals**, auch
  Bodega, Brass Monkey u. a. (Namen WT-…, A1-…, AK1/2/3-…), ein- und zweizonig.
- Einrichten unter dem eigenen Menüpunkt **Kühlbox → Kühlbox suchen** (am Panel und im Editor), erscheint als „Kühlbox“. Beim ersten Verbinden ggf. die
  **Settings-Taste an der Box** drücken. App vorher schließen – solange sie verbunden ist, ist die Box für andere stumm.
- Kachel: Innentemperatur groß, Soll darunter (zweite Zone daneben).
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Soll ±** je Zone. Einstellungen werden immer aus dem zuletzt
  gelesenen Stand geschrieben, nichts geraten; Reset wird nie gesendet.

### 📡 BTHome *(Beta, ungetestet)*

- Offener Standard für viele günstige Funk-Sensoren: **Shelly BLU** (Tür/Fenster, Bewegung, Taster, H&T),
  **Xiaomi-Thermometer mit pvvx-Firmware** und viele andere. Das Panel hört nur mit, keine Kopplung.
- Einrichten unter **Sensoren → Sensoren suchen** (Editor: Reiter Sensoren), das Gerät erscheint als „BTHome“.
- Kachel: Temperatur und Feuchte, bzw. bei Tür-/Bewegungsmeldern der Zustand („Tür offen“, „Bewegung“,
  „Nässe!“ …). Taster-Ereignisse („Taster: kurz/doppelt/lang“) stehen im Zustand.
- **Verschlüsselt** (z. B. Shelly BLU mit Schlüssel): den Schlüssel (32 Zeichen, aus der Shelly-App) ins Feld
  **PIN / Passwort** eintragen.

### 🌡️ Ruuvi und SwitchBot *(Beta, ungetestet)*

- **Ruuvi Tag / Ruuvi Air** und **SwitchBot Meter, Meter Plus, Outdoor Meter** senden ihre Werte offen per Bluetooth.
  Keine Kopplung, kein Passwort, die Hersteller-App darf offen bleiben, ein SwitchBot-Hub ist nicht nötig.
- Einrichten unter **Sensoren → Sensoren suchen** (Editor: Reiter Sensoren) – der Sensor erscheint als „Ruuvi“ bzw. „SwitchBot Meter“.
- Kachel: Temperatur groß, Luftfeuchte darunter (Ruuvi Air: CO₂). Im Detail Luftdruck, Feinstaub und Batterie.

### 📐 Wasserwaage (Wohnwagen und Reisemobil) *(mit MPU-6050 getestet)*

Zeigt auf dem Panel, wie schief das Fahrzeug steht und **was zu tun ist**:

- **Wohnwagen:** welche Seite wie viele Zentimeter anheben (Spurweite) und das **Stützrad** wie viele Zentimeter
  hoch- oder runterkurbeln (Abstand Achse–Stützrad).
- **Reisemobil:** die **Keilhöhe je Rad** in Zentimetern (Radstand, Spurweite). Ist die nötige Höhe größer als die
  höchste Stufe der Auffahrkeile, wird es rot („Keile zu klein“). Ein Rad bleibt immer bei 0 – das ist der höchste Punkt.
- Kachel: größte Neigung in Grad, darunter der nächste Schritt („Vorne rechts 6,5 cm auffahren“). Grün = gerade
  (ab Werk bis 0,3°), Bernstein = fast gerade (bis 1,5°), Rot = schief bzw. Keile zu klein. Kachel antippen =
  Draufsicht mit Zentimetern an den Rädern und Libelle.

**Sensor:** ein **Satellit mit MPU-6050** (siehe [Satelliten](#️-satelliten); erfolgreich getestet) oder ein
**Ruuvi Tag** *(Beta, ungetestet)* (unter Sensoren hinzufügen; die Wasserwaage nutzt dessen Beschleunigungssensor,
Datenformat 5).

**Wo** der Sensor sitzt, ist egal – das Fahrzeug ist starr, die Neigung ist überall gleich. Die Zentimeter rechnet das
Panel nur aus dem Winkel und den Fahrzeugmaßen. Wichtig ist nur, **wie herum** er eingebaut ist.

**Einrichten – nur im Editor** (Einstellungen → **Wasserwaage**), absichtlich nicht am Panel, damit niemand den
Nullpunkt aus Versehen verstellt:

1. Einschalten, **Sensor** und **Fahrzeug** (Wohnwagen/Reisemobil) wählen, **Maße** eintragen (Spurweite; Wohnwagen:
   Achse bis Stützrad; Reisemobil: Radstand und höchste Keilstufe).
2. Fahrzeug auf einem ebenen Platz gerade hinstellen (mit einer echten Wasserwaage prüfen) und **Nullpunkt setzen**.
   Danach muss der Sensor nicht genau gerade eingebaut sein – auch schräg oder (Ruuvi) senkrecht an der Wand geht.
3. **Einbaulage:** angeben, wohin die Kante/der Pfeil des Sensors zeigt (vorne, rechts, hinten, links) und ob links/
   rechts vertauscht ist – **oder den Assistenten nehmen**: „Assistent starten“, dann die Front anheben (Reisemobil:
   mit beiden Vorderrädern auf die Keile fahren; Wohnwagen: Stützrad hochkurbeln) und „Weiter“. Optional danach die
   rechte Seite anheben und „Weiter“ – damit prüft er auch links/rechts. Der Assistent stellt die Einbaulage selbst
   ein, auch wenn der Sensor schräg zur Fahrtrichtung sitzt.

Vorzeichen in der Weboberfläche: längs + = Front tiefer, quer + = rechte Seite höher. API: `/api/level`.

### 🔊 Ton & Musik (nur P4) *(Beta)*

Der P4 hat einen Lautsprecher-Anschluss (I2S-Verstärker). Das Panel spielt darüber **MP3-Dateien von seiner SD-Karte**
– ganz ohne Internet und ohne Handy.

> ℹ️ **Kern der Funktion sind Warn- und Hinweistöne** (z. B. eine Ansage, wenn die Gasflasche fast leer ist). Die
> **Musikwiedergabe ist nur ein Gimmick**: Sie ist ein Teil der Warnton-Abspielfunktion und nutzt denselben
> Abspieler – kein vollwertiger Musikplayer.

- **Musik:** MP3s in den Ordner **`music`** der SD-Karte legen. Kachel „Musik“ (Geräteliste → Musik): **kurz tippen =
  Abspielen/Pause**, **lang drücken** = Player-Fenster mit Titel, Bedienung und Lautstärke. Die Titel laufen der Reihe
  nach (alphabetisch), am Ende wieder von vorn.
- **Hinweistöne und Ansagen:** eingebaute Töne **Gong, Piepton, Alarm** oder eigene MP3s im Ordner **`sounds`**
  (z. B. „Gas fast leer.mp3“). Läuft gerade Musik, wird sie dafür kurz angehalten und läuft danach weiter.
- **In den Regeln:** Aktionen **„Ton abspielen“** (Ton oder Ansage) und **„Musik“** (abspielen, Pause, stoppen,
  nächster/voriger Titel, Lautstärke). Damit gehen z. B. ein **Wecker** (Auslöser „täglich um 7:00“ → Musik abspielen),
  eine **Gas-Warnung** (Kachel Gas unter 15 % → Ansage) oder eine **Klingel** (Zigbee-Taster → Gong).
- **Einstellungen nur im Editor** (Einstellungen → **Ton & Musik**): ein/aus (ab Werk aus), Lautstärke für Musik und
  für Hinweistöne getrennt, Titelliste zum Antippen, Töne zum Probehören.
- Sparsam: Der MP3-Decoder ist [minimp3](https://github.com/lieff/minimp3) (gemeinfrei, rund 30 KB). Der Audio-Teil
  liegt im PSRAM (Puffer und Arbeitsspeicher des Decoders), braucht vom knappen internen Speicher nur wenige KB und
  gibt seine Puffer 20 s nach dem Abspielen wieder frei. Der Verstärker ist aus, solange nichts spielt (kein Rauschen).
- Anschluss: Lautsprecher (z. B. 4–8 Ω, 2–3 W) an die Lautsprecher-Buchse des CrowPanel. Pins laut Elecrow-Beispielen:
  BCLK GPIO 22, LRCK GPIO 21, Daten GPIO 23, Verstärker an GPIO 30 (Low = an) – am P4 V1.2 mit Lautsprecher geprüft.

### ☀️ Victron

- In VictronConnect **Instant Readout** aktivieren (**Einstellungen → Produktinfo → Instant Readout**).
- Pro Gerät den Schlüssel aus **Details anzeigen** im Editor einfügen oder am Panel eintippen.
- Nur Anzeige – Schalten geht über Instant Readout nicht. Ausnahme *(Beta)*: **Orion XS / Orion Smart** lassen sich im
  Kachelfenster **ein- und ausschalten** und der **Ladestrom (max.)** einstellen – das Panel verbindet sich dafür kurz
  per Bluetooth (PIN aus VictronConnect, ab Werk 000000, Knopf „PIN“). Über den Cerbo GX geht Ein/Aus ebenso.
- **Schlüssel und PIN sind zwei verschiedene Dinge:**
  - **Schlüssel** (Instant Readout, 32 Zeichen): nur zum **Lesen** der Werte aus den Funkpaketen, ohne Verbindung.
    Für jedes Victron-Gerät nötig.
  - **PIN** (6 Ziffern, Bluetooth-Kopplung): nur zum **Schalten** des Orion, weil Victron Befehle nur über eine echte
    Verbindung annimmt. Ab Werk `000000` – die nimmt das Panel von selbst. Nur eintragen, wenn in VictronConnect eine
    eigene PIN vergeben wurde (**Produktinfo → Bluetooth → PIN**). VictronConnect dabei trennen, der Orion spricht nur
    mit einem Gerät.

### 🔋 Victron Cerbo GX

- Am GX **Einstellungen → Dienste → MQTT** einschalten (unverschlüsselt, Port 1883).
- Am Panel unter **Einstellungen → Victron** oder im Editor die IP-Adresse des GX eintragen. Die Portal-ID
  erkennt das Panel selbst; ein Passwort ist nur nötig, wenn am GX eins für das lokale Netz gesetzt ist.
- Das Panel verbindet sich direkt mit dem GX (eigene MQTT-Verbindung, unabhängig vom Zigbee2MQTT-Broker),
  abonniert nur die benötigten Werte und hält den GX per Keepalive am Senden.
- Fünf Kacheln: **Solar** (PV-Leistung, Ladephase, Ertrag heute), **Netz** (Leistung, Spannung, Strombegrenzung),
  **Ladegerät** (Multi/Quattro oder Netzladegerät: Zustand, Schalter, Leistung), **Batterie** (SOC, Spannung,
  Leistung, Restlaufzeit) und **DC-System** (Verbraucher-Leistung).
- **MultiPlus/Quattro und Ladegeräte bedienen:** im Detailfenster (Kachel lange drücken) Netzstrom-Begrenzung und
  Schalter (Ein, Aus, Nur Laden, Nur Wechselrichter) – nur wenn der GX das erlaubt.
- **DC-DC-Lader am GX** (Orion XS, Orion Smart) und **Lichtmaschinenregler** (z. B. Wakespeed): je Gerät eine eigene
  Kachel mit Zustand, Eingang und Ausgang (Name vom GX). Per Bluetooth ohne GX gehen Orion XS/Smart sowieso.
- **Ein- und Ausgänge des GX** – nur was dort eingerichtet ist: **Relais** (schaltbar, wenn am GX die Funktion
  „Manuell“ gewählt ist), **Tanks** (Füllstand, Inhalt in Litern), **Temperatursensoren** (auch Luftfeuchte, z. B.
  Ruuvi) und **Digitaleingänge** (Tür, Bilge, Alarm, Generator). Sie erscheinen im Editor wie die Anschlüsse eines
  Satelliten namens **„GX“** und lassen sich aufs Panel ziehen.

### 🔥 Truma-Heizung

- **CP Plus** per Kabel am LIN-Bus *(Beta)*: Anleitung Schritt für Schritt unter [Truma CP Plus am LIN-Bus](#-truma-cp-plus-am-lin-bus).
- **iNet X:** In den Einstellungen das Protokoll einschalten, **„iNet X koppeln“** tippen und dann am Bedienteil
  **„Gerät hinzufügen“** öffnen (3 Minuten Zeit). Das iNet X merkt sich höchstens vier Geräte.
- **Klassische iNet Box** (mit CP Plus) per Bluetooth *(Beta)*: Anleitung unter [Truma iNet Box per Bluetooth](#-truma-inet-box-per-bluetooth-beta).

### 🔥 Truma iNet Box per Bluetooth *(Beta)*

*(Beta – Kopplung, Werte und Bedienen der Heizung an echten iNet Boxen geprüft.
Rückmeldungen gern als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues))*

Hast du schon eine **klassische Truma iNet Box** (das Kästchen am LIN-Bus neben dem CP Plus), spricht das Panel per
**Bluetooth** mit ihr – ohne Kabel zur Heizung. Es zeigt Raum- und Wassertemperatur, die Spannung an der Box sowie Warnungen
und Störungen und schaltet Heizung (Solltemperatur 5–30 °C in ganzen Grad, Gebläse Eco/High) und Warmwasser (Aus, 40 °C,
60 °C, Boost). Die Energieart (Gas/Strom) und ob der Brenner gerade läuft, liefert die Box nicht.

> **Grundlage und Dank:** Protokollwissen aus
> **[Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge)** (MIT), eigene
> Umsetzung.

**So funktioniert es:** Hier ist es umgekehrt als beim iNet X – das Panel gibt sich wie die **Truma-App** aus, und die
**Box verbindet sich zum Panel**. Die Box hält **nur eine Verbindung**: Ist ein Handy mit der Truma-App verbunden, kommt
das Panel nicht dran (und umgekehrt).

**1. Einschalten**
- Am Panel unter **Einstellungen → Gas/Heizung** oder im Editor unter **Einstellungen → Gas/Heizung**:
  **„Truma iNet Box (Heizung, Beta)“** einschalten (ab Werk aus).

**2. Koppeln**
- **Bluetooth an Handys ausschalten**, die mit der Box gekoppelt sind.
- **„iNet Box koppeln“** tippen, dann innerhalb von **3 Minuten** die **Bluetooth-Taste an der iNet Box** drücken.
- Die Box verbindet sich, das Panel prüft, dass es wirklich eine Truma-Box ist, und merkt sich die Kopplung.
  **„Kopplung lösen“** vergisst sie wieder (nur diese Box – andere Bluetooth-Geräte bleiben gekoppelt).

**3. Nur bei Bedarf verbinden** *(optional, ab Werk aus)*
- Solange das Panel verbunden ist, ist die Box für die Truma-App belegt. Mit dem Schalter **„Nur bei Bedarf verbinden“**
  (Editor → Gas/Heizung → iNet Box) verbindet sich das Panel nur noch
  - alle **5, 10, 15, 30 oder 60 Minuten** kurz, um die Werte zu holen,
  - solange die **Heizungsseite am Panel offen** ist (höchstens 10 Minuten am Stück, danach noch 1 Minute),
  - und zum **Schalten** (danach noch 1 Minute).
- Dazwischen ist die Box frei für die App. Die Kachel zeigt bis zur übernächsten Abfrage die letzten Werte.

**4. Was die Anzeige bedeutet**

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| „Nicht gekoppelt“ | noch keine Box gekoppelt | Schritt 2 |
| „Kopplung läuft – Bluetooth-Taste an der iNet Box drücken“ | das Panel wartet auf die Box | Taste an der Box drücken |
| „Warte auf iNet Box …“ | gekoppelt, die Box ist gerade nicht verbunden | Handy-Bluetooth aus? Box in Reichweite? |
| „Box verbunden – keine Heizung erkannt“ | die Box ist da, an ihrem LIN-Bus hängt aber (noch) keine Heizung | Heizung/CP Plus an der Box prüfen – das Panel sucht jede Minute neu |
| „Kopplung abgelehnt / fehlgeschlagen – Bluetooth-Taste an der iNet Box drücken“ | die Box hat die Kopplung nicht angenommen | neu koppeln |
| „Keine Truma iNet Box (keine Truma-Dienste)“ | ein anderes Gerät hat sich verbunden | – das Panel weist es ab |
| „Bei Bedarf – getrennt bis zur nächsten Abfrage“ | Modus „Nur bei Bedarf“, gerade nicht verbunden | – |
| „Bei Bedarf – Box nicht erreicht“ | die Box kam 60 s nicht (z. B. Handy verbunden) | später neuer Versuch |
| „Verbunden“ | alles in Ordnung | – |

**Gut zu wissen**
- Die Box braucht eine **Heizung mit CP Plus** an ihrem LIN-Bus – ohne Heizung bietet sie keine Heizungswerte an.
- **Lüften („Vent“, Stufe 1–10) wird nicht unterstützt – das liegt an der iNet Box, nicht am Panel.** Die Box bekommt
  das Lüften vom CP Plus gar nicht gemeldet (sie zeigt dann nur „Heizung aus“) und nimmt es auch nicht als Befehl an –
  am 3.12.2026 an einer echten Box mit allen Stufen 1–10 geprüft. Lüften also weiter direkt am CP Plus einstellen.
  Über das Panel geht Lüften nur mit **[Truma Combi direkt](#-truma-combi-direkt--ohne-cp-plus-beta-ungetestet)**.
- Statt Box per Bluetooth geht auch **[Truma CP Plus am LIN-Bus](#-truma-cp-plus-am-lin-bus)** (Panel per Kabel als
  „iNet Box“) oder ohne CP Plus **[Truma Combi direkt](#-truma-combi-direkt--ohne-cp-plus-beta-ungetestet)**.

### 🔥 Truma CP Plus am LIN-Bus

*(Beta – an einem echten CP Plus getestet: Anmeldung und Bedienung funktionieren, Befehle brauchen einen Moment.
Rückmeldungen gern in [Issue #5](https://github.com/cyclemat/simple-open-camper/issues/5))*

> **Nur eine „iNet Box“ am LIN-Bus:** Hängt zusätzlich eine echte iNet Box am selben Bus, antworten beide auf dieselben
> Anfragen und stören sich (das Panel zeigt dann zwischendurch „Warte auf Anmeldung …“). Eine echte Box lieber per
> [Bluetooth](#-truma-inet-box-per-bluetooth-beta) ans Panel holen.

Das Panel hängt per Kabel am LIN-Bus der Truma-Heizung und meldet sich am **CP Plus als „iNet Box“** an. Danach zeigt
es Raum- und Wassertemperatur, Betriebszustand und Störungen und schaltet Heizung, Warmwasser und Energieart
(Gas/Mix/Elektro) – ohne Truma-App und ohne Cloud. Das CP Plus bleibt Master und weiter voll bedienbar.

> **Grundlage und Dank:** Das Truma-LIN-Protokoll haben andere entschlüsselt – ohne diese Projekte gäbe es das hier
> nicht. Original: **[danielfett/inetbox.py](https://github.com/danielfett/inetbox.py)** (Raspberry Pi/Python) und
> **[Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox)** (ESP32/ESPHome),
> beide aufbauend auf **[muccc/WomoLIN](https://github.com/muccc/WomoLIN)**. Simple Open Camper nutzt nur das
> Protokollwissen daraus, der Code ist eine eigene Umsetzung (die Originale stehen unter GPL-3.0). Wer nur Home Assistant
> will, ist mit dem ESPHome-Projekt bestens bedient.

> ⚠️ **Wichtig:** Die LIN-Heizung wird **nur in der Weboberfläche** eingeschaltet und eingestellt (Browser am Handy
> oder PC → Adresse des Panels), **nicht am Display**. Die Einstellungen am Display zeigen nur den Status der Heizung.

**Was man braucht**
- Panel-Firmware ab **0.2.23** – CP Plus ist in **allen** Panel-Firmwares enthalten (ab Werk aus), kein eigener Build
  nötig. Update über die Weboberfläche oder den [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/),
  die Einstellungen bleiben.
- Einen **LIN-Transceiver**, z. B. ein fertiges TJA1020/TJA1021-Modul (MCP2025 geht sinngemäß). Den LIN-Bus **nie direkt**
  an den ESP32 – dort liegen 12 V.
- Ein RJ12-Kabel (6P6C) oder einen RJ12-Verteiler für den Truma-Bus.

![Anschlussplan CP Plus am LIN-Bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_cpplus.svg)

**1. Transceiver anschließen**

| Transceiver | Anschluss |
|---|---|
| VBAT / VS | **+12 V** Bordnetz (mit Sicherung) |
| GND | Fahrzeugmasse **und** GND des Panels |
| LIN | LIN-Leitung zum Combi (Schritt 2) |
| RXD | **RX-Pin** des Panels (offener Ausgang: Pull-up 4,7 kΩ nach 3,3 V, auf fertigen Modulen meist schon drauf) |
| TXD | **TX-Pin** des Panels |
| SLP / NSLP (MCP2025: CS) | **3,3 V** – sonst schläft der Transceiver. Oder an einen GPIO und diesen als **Freigabe-Pin** eintragen |
| Brücke „Master“ / 1 kΩ | **offen lassen** – beim CP Plus ist das CP Plus der Master (grünes TJA1021-Modul: **INH frei lassen**) |

Welche Pins am Panel:

| Panel | Anschluss | RX | TX | Vorbelegt |
|---|---|---|---|---|
| CrowPanel P4 7" / 9" / 10,1" | **UART1-Buchse**: Pin 1 RX, Pin 2 TX, Pin 3 3,3 V (passt für SLP), Pin 4 GND | GPIO 48 | GPIO 47 | ja (UART2) |
| CrowPanel P4 5" | UART-Buchse (DIP-Schalter auf „UART“) | GPIO 48 | GPIO 47 | ja (UART2) |
| Waveshare 7B | UART-Stiftleiste (Schalter auf „UART“) | GPIO 15 | GPIO 16 | ja (UART2) |
| Rundes Panel 1,46" | I²C-Buchse J36 (SDA/SCL) – Pegel vorher messen | GPIO 38 | GPIO 39 | ja (UART1) |
| andere Panels | freie GPIOs (siehe [Pinbelegung aller Panels](#-pinbelegung-aller-panels)) | frei wählbar | frei wählbar | nein |

**2. LIN-Leitung zur Heizung**
- RJ12-Buchse am **Combi**: **Pin 3 = LIN**, **Pin 5 = Masse**. Oder mit einem RJ12-Verteiler zwischen Combi und CP Plus
  einschleifen – das CP Plus bleibt angeschlossen.

**3. In der Weboberfläche einschalten** (nicht am Display – dort gibt es diese Einstellung nicht)
- Weboberfläche des Panels im Browser öffnen (die IP-Adresse steht am Display unter Einstellungen → Info) → **Einstellungen (Zahnrad) → Gas/Heizung** → ganz unten **„Heizung am LIN-Bus“**.
- **Heizung: Truma CP Plus** wählen.
- **Schnittstelle** (UART1, UART2 …), **RX-Pin**, **TX-Pin** und ggf. **Freigabe-Pin (SLP/EN)** prüfen bzw. eintragen
  (-1 = nicht benutzt). Jede Änderung wirkt **sofort**, ohne Neustart und ohne neue Firmware.

**4. Am CP Plus anmelden**
- Am CP Plus einmal **PR SET → Init** ausführen (Menü mit dem Drehknopf). Das CP Plus sucht dann neue Geräte und meldet
  das Panel als iNet Box an. Das dauert bis zu einer Minute.

**5. Kontrolle – was die Anzeige bedeutet** (gleiche Seite; die Zeile unter „CP Plus“)

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| grün „Schnittstelle läuft“ (unter der Auswahl) | Schnittstelle und Pins sind eingerichtet | – |
| rot: „… nutzt schon RS485“, „… Hobby“, „… Votronic“, „… Zigbee-Modul“ | Schnittstelle oder Pins sind schon belegt | andere Schnittstelle/Pins wählen |
| rot: „Diese Pins gibt es nicht oder sie sind doppelt“ | ungültige Pins | Pins prüfen |
| „Keine Verbindung zum CP Plus (LIN)“ | am RX-Pin kommt nichts an | **RX und TX tauschen** (in der Weboberfläche), 12 V und Masse am Transceiver, SLP auf 3,3 V, RJ12 Pin 3/5 prüfen |
| „Warte auf Anmeldung – am CP Plus „PR SET“ > Init ausführen“ | der Bus läuft, das CP Plus kennt das Panel noch nicht | am CP Plus **PR SET → Init** |
| „Warte auf Status …“ | angemeldet, der erste Status kommt gleich | kurz warten |
| „OK“ | verbunden | fertig |
| „Störung, Code …“ | die Heizung meldet eine Störung | Code in der Truma-Anleitung nachsehen |

**6. Bedienen**
- Im Editor erscheint die Heizung als Gerät **„Truma CP Plus“** – aufs Panel ziehen. Antippen öffnet Raumtemperatur
  (5–30 °C), Modus (Eco/Hoch/Boost), Warmwasser (Aus/Eco 40 °C/Heiß 60 °C/Boost) und Energieart (Gas, Mix, Elektro
  900/1800 W).
- Die **Uhrzeit** stellt das Panel 30 Sekunden nach der Anmeldung und danach einmal am Tag am CP Plus nach (Knopf
  „Uhr ans CP Plus“ in den Einstellungen).
- Ausschalten: **Heizung: Aus** – das Panel gibt die Pins sofort wieder frei.

**Gut zu wissen**
- Es läuft immer nur **eine** Heizung am LIN-Bus (CP Plus **oder** Alde). Für Alde siehe [Alde](#️-alde).
- Alle Quellen und Lizenzen: [Protokoll & verwandte Projekte](#-protokoll--verwandte-projekte).
- Fehlersuche: im Panel-Log stehen „CP Plus: LIN auf UARTx (RX …, TX …)“ und ggf. Prüfsummenfehler.

### 🔥 Truma Combi direkt – ohne CP Plus *(Beta, ungetestet)*

*(Beta, an einer echten Combi noch ungetestet – Rückmeldungen sehr willkommen, gern als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues))*

Hier **ersetzt das Panel das CP Plus**: Es ist selbst der „Master“ auf dem LIN-Bus und steuert die Combi direkt –
Raumheizung, Warmwasser, Gebläse (Eco/Hoch) und Energieart, dazu Raum- und Wassertemperatur, Spannung, Brennerstatus und
Störungen. Gedacht für Fahrzeuge **ohne CP Plus** oder wenn das Panel das einzige Bedienteil sein soll. Zwei Varianten:
**Combi Gas** und **Combi D (Diesel)**. Wer das CP Plus behalten will, nimmt stattdessen
[Truma CP Plus am LIN-Bus](#-truma-cp-plus-am-lin-bus) (dort meldet sich das Panel als iNet Box an).

> **Grundlage und Dank:** Den Master-Betrieb hat **[olivluca/TruMinus](https://github.com/olivluca/TruMinus)**
> ausgearbeitet (an einer Combi D erprobt; die Gas-Variante ist auch dort ungetestet). Simple Open Camper nutzt nur das
> Protokollwissen daraus, der Code ist eine eigene Umsetzung (das Original steht unter GPL-3.0).

> ⚠️ **Wichtig:** Auf einem LIN-Bus darf es nur **einen** Master geben. **Das CP Plus muss abgesteckt sein.** Hört das
> Panel vor dem Senden ein anderes Bedienteil auf dem Bus, bleibt es stumm und meldet das. Eingestellt wird – wie beim
> CP Plus – **nur in der Weboberfläche**, nicht am Display.

**Was man braucht**
- Panel-Firmware ab **0.2.24** (in allen Panel-Firmwares mit LIN, ab Werk aus).
- Einen **LIN-Transceiver** (TJA1020/TJA1021-Modul, MCP2025 sinngemäß) – den LIN-Bus **nie direkt** an den ESP32.
- Ein RJ12-Kabel (6P6C) zur Combi.

![Anschlussplan Truma Combi direkt](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_combi_direkt.svg)

**1. Transceiver als Master anschließen**

| Transceiver | Anschluss |
|---|---|
| VBAT / VS | **+12 V** Bordnetz (mit Sicherung) |
| GND | Fahrzeugmasse **und** GND des Panels |
| LIN | LIN-Leitung zur Combi (Schritt 2) |
| RXD | **RX-Pin** des Panels (Pull-up 4,7 kΩ nach 3,3 V, auf fertigen Modulen meist schon drauf) |
| TXD | **TX-Pin** des Panels |
| SLP / NSLP (MCP2025: CS) | **3,3 V** oder einen GPIO als **Freigabe-Pin** |
| Brücke „Master“ / 1 kΩ | **schließen bzw. einsetzen** – hier ist das Panel der Master (siehe unten: grünes TJA1021-Modul) |

**Grünes TJA1021-Modul** (Klemmen links **GND · LIN · INH · 12V**, rechts **GND · RX · SLP · TX**): Es hat keinen
Master-Jumper – für den Master-Betrieb einfach die Klemmen **INH und LIN mit einem Draht verbinden**. Auf der Platine sitzen
dafür schon ein 1-kΩ-Widerstand („01B“) und eine Diode. Prüfen ohne Strom: Widerstand zwischen INH und LIN messen (beide
Richtungen) – einige hundert Ω bis ca. 1 kΩ in einer Richtung = Abschluss vorhanden. Ist beides „offen“, **1 kΩ + Diode
(z. B. 1N4148, Ring Richtung LIN) von 12V nach LIN** nachrüsten. Für den CP-Plus-Betrieb **INH frei lassen**.

Die Pins sind dieselben wie beim CP Plus (Tabelle unter [Truma CP Plus am LIN-Bus](#-truma-cp-plus-am-lin-bus)),
z. B. CrowPanel P4: UART1-Buchse, RX GPIO 48, TX GPIO 47.

**2. LIN-Leitung zur Combi**
- RJ12-Buchse an der **Combi**: **Pin 3 = LIN**, **Pin 5 = Masse**. Das **CP Plus abstecken** (bzw. gar nicht erst anschließen).

**3. In der Weboberfläche einschalten**
- Weboberfläche → **Einstellungen (Zahnrad) → Gas/Heizung** → **„Heizung am LIN-Bus“**.
- **Heizung: Truma Combi direkt (ohne CP Plus, Beta)** wählen, darunter **Combi Gas** oder **Combi D (Diesel)**.
- **Schnittstelle**, **RX-Pin**, **TX-Pin** und ggf. **Freigabe-Pin** prüfen. Wirkt sofort, ohne Neustart.
- Nach dem Einschalten (und nach jedem Neustart des Panels) ist die Heizung **aus** – eingeschaltet wird nur auf Befehl.

**4. Kontrolle – was die Anzeige bedeutet** (Zeile unter „Combi direkt“)

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| „Warte auf die Combi …“ | das Panel sendet, die Combi hat noch nicht geantwortet | kurz warten |
| „Keine Antwort von der Combi (LIN)“ | es kommt nichts zurück | **RX und TX tauschen**, 12 V und Masse am Transceiver, Master-Brücke, RJ12 Pin 3/5 prüfen |
| „Am LIN-Bus sendet schon ein Bedienteil (CP Plus?) – bitte abstecken“ | ein anderer Master ist am Bus | CP Plus abstecken – das Panel sendet erst, wenn der Bus frei ist |
| „Störung auf dem LIN-Bus – ist noch ein CP Plus angeschlossen?“ | die eigenen Rahmen kommen verfälscht zurück | CP Plus ab? Leitung prüfen |
| „OK“ | verbunden | fertig |
| „Störung – in der Weboberfläche zurücksetzen“ / „Störung, Code …“ | die Combi meldet eine Störung | Ursache beheben, dann **„Störung zurücksetzen“** |

**5. Bedienen**
- Gleiche Heizungskachel wie beim CP Plus (Gerät „Truma CP Plus“ im Editor) – Antippen öffnet:
  - **Heizung** an/aus, Raumtemperatur 5–30 °C, **Eco/Hoch**
  - **Lüften** *(Beta, ungetestet)*: nur Umluft, Raumheizung aus, **Stufe 1–10** mit den Pfeilen (wie „Vent“ am CP Plus)
  - **Boiler**: Aus, Eco 40 °C, Heiß 60 °C, **Boost** (bis 40 min bzw. bis das Wasser warm ist; die Raumheizung ruht,
    bis das Wasser 50 °C hat, danach weiter mit „Heiß“)
  - **Energie**: Gas, Mix 900/1800 W, Elektro 900/1800 W (Elektro nur bei der Combi E)
- **„Störung zurücksetzen“** (Weboberfläche bzw. Heizungsseite, lang drücken): Combi aus, 10 s Ruhe auf dem Bus – das setzt
  die Störung zurück, danach läuft sie wie eingestellt weiter.
- Tipp: Im Editor eine Seite auf **„Ganze Seite: Heizung“** stellen – dort stehen zusätzlich Brennerstatus, Frostschutz,
  230 V und der Zustand der Combi.

**Gut zu wissen**
- Nach dem Ausschalten sendet das Panel noch 20 s weiter (sonst würde die Combi beim Abschalten den Boiler anwerfen).
- Fehlt das Panel (Strom weg, Neustart), bekommt die Combi keine Befehle mehr – wie bei einem abgesteckten CP Plus.
- Es läuft immer nur **eine** Heizung am LIN-Bus (CP Plus, Combi direkt **oder** Alde).

### ♨️ Alde

- LIN-Leitung an die **gelbe RJ12-Buchse** (Pin 4, Masse Pin 2). In der Weboberfläche unter **Gas/Heizung → Heizung
  am LIN-Bus** „Alde Compact“ wählen, Modell, Schnittstelle und Pins eintragen *(Beta)*.
  Das Panel ist hier LIN-Master (1-kΩ-Widerstand nötig) – siehe [Kabelanschlüsse](#-kabelanschlüsse-lin-bus-und-ci-bus).
- Das Panel fragt den Kessel alle 500 ms ab und sendet nur bei Änderungen – Einstellungen am Alde-Bedienteil
  bleiben gültig.
- Compact 3020 HE: nach bisherigem Stand lässt sich nur lesen, nicht steuern – nicht unterstützt.

### 🚐 Hymer Connect

- Für Fahrzeuge der Erwin Hymer Group mit **HYMER Connect** (Hymer, Bürstner, Dethleffs, Eriba, LMC, Carado …):
  Licht, Hauptschalter, Wasserpumpe, Batterie, Lithium-BMS, Frisch-/Abwasser, Solar, Landstrom, Außentemperatur –
  direkt per Bluetooth von der SCU, **ohne Cloud**.
- Am Panel unter **Einstellungen → Fahrzeug** „Hymer Connect“ einschalten, **Hymer koppeln** tippen und dann am
  Bedienteil im Fahrzeug **CONNECTION** drücken (3 Minuten Zeit). Am Satelliten geht das genauso in der Weboberfläche.
- Die Werte erscheinen im Editor wie die Anschlüsse eines Satelliten namens **„Hymer“** und lassen sich aufs Panel
  ziehen; Lichter und Schalter sind per Tippen schaltbar.
- Nur Bluetooth – ein Kabelanschluss an die SCU ist nicht vorgesehen.
- Noch **nicht an einer echten SCU getestet** – Rückmeldungen sehr willkommen.

### ⚡ Votronic (S-BC per Bluetooth oder Display-Link per Kabel) *(Beta, ungetestet)*

- **Batteriecomputer und Smart Shunt** (Ladezustand, Spannung, Strom, Rest- und Nennkapazität, Starterbatterie),
  **Solarregler SR/MPP** (PV-Leistung, -Spannung, -Strom, Ladephase, Temperatur), **Ladegeräte VBCS/VAC** und
  **Ladebooster VCC** (Spannungen, Ladestrom, Auslastung, Ladephase) – nur Anzeige.
- **Zwei Wege**, einzeln schaltbar und **ab Werk aus** – unter **Einstellungen → Votronic** (Panel und Editor):
  - **Bluetooth Connector S-BC:** einschalten, den gefundenen S-BC antippen (oder die Adresse von Hand eintragen). Erstes
    Koppeln: am S-BC die **Taste kurz drücken**, das Panel koppelt mit der PIN (ab Werk **173928**) – leuchten beide LEDs,
    hat es geklappt. Liefert Batteriecomputer und Solarregler. Die Votronic-App vorher trennen.
  - **Display-Link per Kabel:** die Display-Buchse (RJ11, 6-polig) eines Geräts an eine freie serielle Schnittstelle:
    **Pin 1 TXD → RX-Pin**, **Pin 6 GND → GND**, Pin 3 frei lassen, Pin 2 (VBAT+) nicht zur Versorgung nutzen.
    1000 Baud, nur Empfang. Pegel vorher messen – über 3,3 V einen Spannungsteiler davor.
- Kacheln wie bei Victron: **Votronic Batterie** (Batteriewächter), **Votronic Solar**, **Votronic Ladegerät**,
  **Votronic Ladebooster** – am Panel legt **„Kacheln anlegen“** alles auf einmal an. Serieller Befehl `votronic`.
- Protokoll: [`docs/protokolle/votronic.md`](docs/protokolle/votronic.md).

### 🏕️ Hobby (HobbyConnect-Box oder CI-BUS) *(Beta, ungetestet)*

- Für Wohnwagen und Reisemobile von **Hobby**: Lichter (schaltbar), Bordbatterie (Spannung, Strom, Ladezustand,
  Restzeit, Temperatur), Frischwasser, Innen-/Außentemperatur, Landstrom, Heizung, Warmwasser, Kühlschrank, Klimaanlage,
  Hauptschalter – direkt am Panel, ohne App und ohne Cloud.
- **Zwei Wege**, einzeln schaltbar und **ab Werk aus** – unter **Einstellungen → Fahrzeug**:
  - **HobbyConnect-Box per Bluetooth:** einschalten, die gefundene Box antippen. Die Hobby-App auf dem Handy vorher
    trennen (die Box spricht nur mit einem Gerät).
  - **CI-BUS am LSG per Kabel** (ersetzt die Box): RS232-TTL-Wandler (z. B. MAX3232, **3,3 V**) an eine freie serielle
    Schnittstelle, Schnittstelle (UART1, UART2 …) sowie RX-/TX-Pin am Panel wählen. 115200 Baud; die Nummern der Werte
    holt das Panel selbst vom LSG. Kabelsatz „Bluetooth-Modul“ von Hobby plus Stecker für die serielle Seite.
    Waveshare 7": UART-Stiftleiste (GPIO 15/16). **Niemals RS232 (±12 V) direkt an den ESP32!**
    Verdrahtung: [Kabelanschlüsse](#-kabelanschlüsse-lin-bus-und-ci-bus).
- Die Werte erscheinen im Editor wie die Anschlüsse eines Satelliten **„Hobby“**; die Bordbatterie zusätzlich als
  **Batteriewächter-Kachel**. Am Panel legt **„Kacheln anlegen“** alles auf einmal an. Der **Hauptschalter** geht nur
  über das Kabel – Vorsicht, wenn das Panel selbst hinter dem Hauptschalter hängt.
- `LIGHT_DUSCHE`/`LIGHT_WASCH` sind je nach Fahrzeug vertauscht – Kachel einfach umbenennen. Serieller Befehl `hobby`
  zeigt alle empfangenen Werte (auch unbekannte) – bitte bei anderen Modellen mitschicken.
- Protokoll: [`docs/protokolle/hobby_ble_cibus.md`](docs/protokolle/hobby_ble_cibus.md).

### 🔌 RS485 und Modbus (Geräte per Kabel) *(Beta, ungetestet)*

Satelliten und Relaisplatinen lassen sich per Kabel ans Panel hängen – ohne WLAN, über einen RS485-Bus. Eingebaut im
**P4**, im **runden Panel** und in den Waveshare-Panels, ab Werk aus. **Noch nicht an echter Hardware getestet.**

- **Am Panel:** ein TTL-RS485-Wandler mit **automatischer Richtungsumschaltung** an einer seriellen Schnittstelle, am
  einfachsten an der UART-Buchse hinten (P4: UART1, GPIO 48 RX / 47 TX, 3,3 V). Rundes Panel: **Anschluss 1** ist ab
  Werk die I²C-Buchse **J36** (RX 38 an SDA, TX 39 an SCL), **Anschluss 2** die UART-Buchse **J34** (RX 44, TX 43 – dort
  steckt sonst das Zigbee-Modul); beide Buchsen haben 5-V-Pegel. Waveshare 4.3B und 7" (800 × 480): Wandler ist schon
  auf der Platine. Wandler mit DE/RE-Pin brauchen zusätzlich einen freien GPIO als Richtungs-Pin.
- **Einrichten:** Editor → **Einstellungen → RS485** – Anschluss einschalten, Modus, Schnittstelle, RX/TX (und wahlweise
  Richtungs-Pin) wählen. **Warum zwei Anschlüsse?** Satelliten und Modbus-Platinen sprechen verschiedene Sprachen
  (eigenes Protokoll mit 115200 Baud bzw. Modbus RTU mit 9600 Baud) und können nicht am selben Kabel hängen – je
  Anschluss ein Modus, eigener Wandler, eigenes Kabel. Meist reicht einer. Eine Schnittstelle kann nur eine Aufgabe
  haben (nicht gleichzeitig Hobby, Votronic oder Zigbee-Modul – das Panel meldet das).
- **Verkabelung:** verdrilltes Adernpaar (A/B) plus Masse, als Kette von Gerät zu Gerät, an beiden Enden 120 Ohm.

| Modus | Geräte | Erkennung | Baudrate |
|---|---|---|---|
| **Satelliten** | eigene Satelliten: Relais, Dimmer, alle Sensoren | von selbst – anstecken genügt | 115200 |
| **Modbus RTU** | Waveshare „Modbus RTU Relay“ (8/16/32 Kanäle) | neue Platine einzeln anstecken, das Panel vergibt die Adresse | 9600 |

**Modus „Satelliten“** – eigenes Protokoll: JSON-Zeilen mit Prüfsumme, das Panel ist Master und fragt reihum ab.
- Am Satelliten in der Weboberfläche unter „Wege zum Panel“ **RS485-Kabel zum Panel** einschalten, Schnittstelle und
  die GPIOs seines Wandlers eintragen. Alle Chip-Varianten (ESP32, C3, S3, C6).
- Das Panel ruft regelmäßig „Wer ist neu?“ in den Bus, findet den Satelliten innerhalb von etwa 10 Sekunden und nimmt
  ihn auf. Mehrere neue Satelliten gleichzeitig sind erlaubt. Busadressen gibt es nicht – angesprochen wird die Kennung.
- Sensoren, Schalter und Dimmer erscheinen in der Geräteliste unter dem Namen des Satelliten, wie bei WLAN. Kacheln
  bleiben gültig, wenn ein Satellit von WLAN aufs Kabel umzieht.
- Schalten und Dimmen mit Quittung, ohne Antwort bis zu drei Versuche. Kontakte und Taster am Satelliten meldet das
  Panel erst bei der nächsten Abfrage (etwa eine halbe Sekunde).
- WLAN braucht der Satellit dann nur noch zum Einrichten und für Updates.

**Modus „Modbus RTU“** – vorerst nur die Relaisplatinen von Waveshare.
- Die Platinen kommen mit **Adresse 1**. Das Panel hält diese Adresse für Neuanschlüsse frei: neue Platine anstecken,
  sie bekommt die nächste freie Adresse (2–8) und erscheint mit ihren Relais unter **„RS485“** in der Geräteliste.
- **Immer nur eine neue Platine auf einmal anstecken** – zwei mit Adresse 1 stören sich; das Panel meldet das.
- Bis zu 7 Platinen. Name ändern und Entfernen auf der Seite RS485. Die Kanalzahl ermittelt das Panel durch Probieren.

**Dimmer am Satelliten** *(Beta)*: Ein Schalter-Ausgang kann als „Dimmer (PWM)“ laufen – für MOSFET oder LED-Treiber,
nicht für Relais. Am Panel: antippen = an/aus, lang drücken = Helligkeit (rundes Panel: Stufen 25/50/75/100 %).

#### 📜 Das Protokoll im Modus „Satelliten“

Wer mitlesen oder ein eigenes Gerät an den Bus hängen will, braucht nur einen USB-RS485-Stick und ein Terminalprogramm:
Alles ist lesbarer Text.

**Grundregeln**
- 115200 Baud, 8 Datenbits, keine Parität, 1 Stoppbit. Halbduplex: Es sendet immer nur ein Gerät.
- **Das Panel ist der einzige Master.** Ein Satellit sendet nur, wenn er aufgerufen wurde – einzige Ausnahme ist die
  Antwort auf den Suchruf.
- Jede Nachricht ist **eine Zeile**: `{JSON}*XXXX` und ein Zeilenende (`\n`). Höchstens 700 Zeichen.
- `XXXX` ist die Prüfsumme **CRC-16/Modbus** (Startwert `FFFF`, Polynom `A001`) über die Zeichen des JSON, als vier
  Hex-Ziffern in Großbuchstaben. Zeilen mit falscher Prüfsumme werden stillschweigend verworfen.
- Es gibt keine Busadressen. Ein Satellit wird über seine **Kennung** angesprochen (ab Werk `Satellite-<MAC>`).
- Zeilen **mit** dem Feld `"sat"` stammen von einem Satelliten, Zeilen **ohne** vom Panel. So stört auch ein Wandler
  nicht, der das Gesendete als Echo zurückgibt.
- Keine Verschlüsselung: Wer am Kabel hängt, kann mitlesen und schalten.

**Nachrichten des Panels**

| Zweck | Zeile (ohne Prüfsumme gezeigt) |
|---|---|
| Suchruf an alle | `{"who":1}` |
| Werte abholen | `{"to":"Satellite-A1B2C3D4E5F6","poll":1}` |
| Alle Werte anfordern | `{"to":"Satellite-A1B2C3D4E5F6","poll":1,"all":1}` |
| Schalten | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1","on":true}}` |
| Umschalten | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1"}}` |
| Dimmen (0 = aus) | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1","bri":40}}` |
| Gasflasche neu messen | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"measure":"<MAC des LevelControl>"}}` |

**Antworten des Satelliten** – je Gerät oder Anschluss eine Zeile, am Ende immer `end`:

```
{"sat":"Satellite-A1B2C3D4E5F6","type":"info","d":{"name":"Satellit Heck","fw":"0.2.10","chip":"ESP32-C3","uptime":812,"heap":141200}}
{"sat":"Satellite-A1B2C3D4E5F6","name":"Satellit Heck","type":"sensor","mac":"temp1","d":{"name":"Innen","kind":"temp","unit":"°C","ok":true,"value":21.4,"age":0}}
{"sat":"Satellite-A1B2C3D4E5F6","name":"Satellit Heck","type":"switch","mac":"switch1","d":{"name":"Deckenlicht","kind":"switch","ok":true,"on":true,"bri":40,"age":0}}
{"sat":"Satellite-A1B2C3D4E5F6","end":1}
```

| Feld | Bedeutung |
|---|---|
| `sat` | Kennung des Satelliten |
| `name` | Anzeigename des Satelliten |
| `type` | `info`, `sensor`, `switch`, außerdem `truma`, `mopeka`, `victron` für Bluetooth-Geräte, die der Satellit einsammelt |
| `mac` | Anschluss am Satelliten (`tank1`, `temp2`, `analog1`, `tilt1`, `input1`, `switch1` …) bzw. die MAC des Bluetooth-Geräts |
| `d` | die Werte – dieselben Felder wie bei MQTT und UDP |
| `d.kind` | `tank`, `temp`, `analog`, `tilt`, `input`, `switch` |
| `d.ok` | Wert vorhanden |
| `d.value` / `d.on` | Messwert bzw. Zustand (Schalter, Eingang) |
| `d.bri` | nur bei Dimmern: Helligkeit 1–100 % |
| `d.age` | Alter des Werts in Sekunden beim Senden |

Der Satellit schickt bei `poll` **nur, was sich geändert hat**; jeden Wert spätestens alle 30 Sekunden, die `info`-Zeile
alle 60 Sekunden. Hat sich nichts geändert, besteht die Antwort nur aus der `end`-Zeile. Mit `"all":1` kommt alles –
das Panel fordert es beim ersten Aufruf und nach einem Ausfall an. Auf einen Befehl (`cmd`) antwortet der Satellit
genauso: Der neue Schalterzustand steht in der Antwort und ist damit die Quittung.

**Automatische Erkennung**
1. Das Panel sendet `{"who":1}` – in den ersten 60 Sekunden nach dem Start und solange die Seite RS485 im Editor offen
   ist jede Sekunde, sonst alle 10 Sekunden.
2. Es antworten nur Satelliten, die **30 Sekunden lang nicht aufgerufen** wurden (also neue oder verlorene).
3. Jeder wartet vorher eine **zufällige Zeit bis etwa 80 ms** und schickt dann seine `info`-Zeile. Sieht er in der
   Wartezeit eine fremde Zeile, schweigt er bis zum nächsten Suchruf.
4. Senden doch zwei gleichzeitig, ist die Prüfsumme falsch und das Panel verwirft die Zeile – beim nächsten Suchruf
   würfeln beide neu.
5. Das Panel merkt sich die Kennung dauerhaft und fragt den Satelliten ab sofort ab.

**Zeiten und Ausfälle**

| Was | Wert |
|---|---|
| Abstand der Abfragen je Satellit | etwa 0,5 s |
| Wartezeit des Panels auf das erste Zeichen | 250 ms |
| größte Pause zwischen zwei Zeilen einer Antwort | 120 ms |
| längste Antwort | 3 s |
| „nicht erreichbar“ nach | 3 Abfragen ohne vollständige Antwort |
| nicht erreichbare Satelliten | ein Versuch alle 10 s |
| Befehl ohne Quittung | bis zu 3 Versuche, Befehle haben Vorrang vor Abfragen |

**Eigenes Gerät am Bus:** Es genügt, auf `who`, `poll` und `cmd` mit der eigenen Kennung zu antworten, Zeilen mit
`"sat"` zu ignorieren und jede Antwort mit `{"sat":"<Kennung>","end":1}` abzuschließen. Die Kennung darf nicht mit
`Display-` beginnen.

#### 📜 Was das Panel im Modus „Modbus RTU“ sendet

Standard-Modbus-RTU, 9600 Baud 8N1, Prüfsumme CRC-16/Modbus (niederwertiges Byte zuerst). Befehle und Register nach der
öffentlichen Anleitung von Waveshare; `AA` ist die Adresse der Platine.

| Zweck | Anfrage (hex, ohne Prüfsumme) | Wann |
|---|---|---|
| Softwareversion lesen | `AA 03 80 00 00 01` | Suche auf Adresse 1 (alle 3 s), Kontrolle nach dem Umstellen |
| Kanalzahl ermitteln | `AA 01 00 00 00 NN` mit NN = 32, 16, 8, 4, 2, 1 | einmal je neuer Platine – die größte Zahl ohne Fehlermeldung gilt |
| Adresse setzen | `01 06 40 00 00 AA` | neue Platine von Adresse 1 auf die nächste freie (2–8) |
| Relaiszustände lesen | `AA 01 00 00 00 NN` | alle 2 s je Platine, nicht erreichbare alle 10 s |
| Relais schalten | `AA 05 00 KK FF 00` (an) / `AA 05 00 KK 00 00` (aus), KK = Kanal ab 0 | bei Bedarf, danach Zustände zur Kontrolle zurücklesen (bis zu 3 Versuche) |

Die Relais einer Platine erscheinen als `satio:RS485/switch<n>` mit n = (Adresse − 2) × 32 + Kanal + 1.

Diagnose: serieller Befehl `rs485` (gültige und gestörte Antworten, gefundene Geräte). Schnittstelle `/api/rs485`.
Ausbauen: `-DWITH_RS485=0`. Protokoll der Satelliten: Kopf von [`src/sat_proto.h`](src/sat_proto.h).

### 🔌 Kabelanschlüsse (LIN-Bus und CI-BUS)

Truma CP Plus, Alde und der Hobby-CI-BUS hängen per Kabel am Panel. **Hymer Connect braucht kein Kabel** – das
läuft nur per Bluetooth zur SCU (siehe oben).

**Grundregeln**

- Die Pins des ESP32 vertragen nur **3,3 V**. Den Bus nie direkt anschließen: LIN (12 V) nur über einen
  **LIN-Transceiver**, CI-BUS (RS232, ±12 V) nur über einen **RS232-TTL-Wandler**.
- **Masse (GND)** von Panel, Wandler und Fahrzeug verbinden.
- **RX** des Panels an den **Ausgang** des Wandlers, **TX** des Panels an dessen **Eingang**. Kommt nichts an:
  RX und TX tauschen.
- Jedes Gerät braucht eine **eigene serielle Schnittstelle** (UART). UART0 ist für Log/USB reserviert.

| Gerät | Bus und Stecker | Wandler | Baud | Master | Einstellen |
|---|---|---|---|---|---|
| Truma CP Plus | LIN, RJ12: **Pin 3 = LIN, Pin 5 = Masse** (am Combi oder per Verteiler) | LIN-Transceiver | 9600 | CP Plus | Weboberfläche: **Gas/Heizung** |
| Alde 3020/3030 | LIN, **gelbe** RJ12-Buchse: **Pin 4 = LIN, Pin 2 = Masse** | LIN-Transceiver + Master-Widerstand | 19200 | **Panel** | Weboberfläche: **Gas/Heizung** |
| Hobby (CI-BUS) | RS232 am LSG, Kabelsatz „Bluetooth-Modul“ von Hobby | RS232-TTL-Wandler (MAX3232) | 115200 | LSG | am Panel: **Einstellungen → Fahrzeug** |
| Hymer Connect | – (Bluetooth) | – | – | – | Einstellungen → Fahrzeug |
| Votronic (Display-Link) | RJ11 6-polig: **Pin 1 = TXD, Pin 6 = Masse** (Pin 3 frei) | Spannungsteiler, falls über 3,3 V | 1000 | Votronic-Gerät | am Panel: **Einstellungen → Votronic** |

**LIN-Transceiver** (TJA1020/TJA1021, fertiges Modul; MCP2025 sinngemäß):

| Transceiver | Anschluss |
|---|---|
| VBAT / VS | +12 V Bordnetz (über eine Sicherung) |
| GND | Fahrzeugmasse **und** GND des Panels |
| LIN | LIN-Leitung (Pin siehe Tabelle oben) |
| RXD | RX-Pin des Panels – offener Ausgang: Pull-up 4,7 kΩ nach 3,3 V (auf fertigen Modulen meist schon drauf) |
| TXD | TX-Pin des Panels |
| SLP / NSLP (MCP2025: CS) | an 3,3 V – oder an einen GPIO und diesen in der Weboberfläche als **Freigabe-Pin (SLP/EN)** eintragen (das Panel setzt ihn auf High) |

- **Alde:** Das Panel ist LIN-Master. Dafür gehört ein **1-kΩ-Widerstand mit Diode** (z. B. 1N4148, Anode an +12 V)
  von +12 V an die LIN-Leitung – viele Module haben dafür eine Brücke „Master“.
- **CP Plus:** Das CP Plus ist Master, das Panel antwortet nur – **kein** 1-kΩ-Widerstand, Brücke „Master“ offen.
- Alde 3030 (optional): Der interne rote Bus (Glykol-/Warmwassertemperatur) lässt sich mit einem zweiten Transceiver
  nur mithören (Weboberfläche: **Roter Bus: Schnittstelle / RX-Pin**).

**RS232-TTL-Wandler für den Hobby-CI-BUS** (z. B. MAX3232-Modul):

| Wandler (TTL-Seite) | Panel |
|---|---|
| VCC | **3,3 V** (nicht 5 V – sonst liegen 5 V am ESP32) |
| GND | GND |
| TXD (Ausgang) | RX-Pin |
| RXD (Eingang) | TX-Pin |

Die RS232-Seite (D-Sub 9) kommt an den Kabelsatz „Bluetooth-Modul“ von Hobby (TX, RX, Masse des LSG). Die Belegung
des Kabelsatzes steht im Projekt [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity).
Kommt nichts an, RX und TX auf der RS232-Seite tauschen (Nullmodem). Schnittstelle und Pins werden am Panel gewählt
(kein Neubau nötig); der Status zeigt, ob das LSG antwortet.

**Pins je Panel**

| Panel | Anschluss | Hinweis |
|---|---|---|
| Waveshare 7B | UART-Stiftleiste, **GPIO 15/16** (Umschalter auf „UART“, nicht RS485) | Freie Pins sind knapp – die Stiftleiste reicht für **ein** Gerät (CP Plus, Alde **oder** Hobby). Doku und Wiki widersprechen sich bei der Richtung: kommt nichts an, RX/TX tauschen. |
| CrowPanel P4 | freie GPIOs der Steckleisten – Liste unter [Anschlüsse und freie GPIOs](#-anschlüsse-und-freie-gpios-am-crowpanel-p4) (z. B. Buchse UART1: GPIO 48/47, oder J7) | Pins in `p4/platformio.ini` bzw. (Hobby) am Panel eintragen. **UART3 / GPIO 27/28** belegt das Zigbee-Funkmodul (H2) – nicht verwenden, wenn es gesteckt ist. |
| Rundes Panel 1,46" | UART-Buchse hinten (1,25 mm, 4-polig): **1 = RX (GPIO 44), 2 = TX (GPIO 43), 3 = 5 V, 4 = GND** | Dort hängt das **Zigbee-Funkmodul (H2)**, siehe unten. Die Buchse hat **5-V-Pegel** (Pegelwandler auf der Platine). |

**Zigbee-Funkmodul (ESP32-H2) am runden Panel** *(Beta, ungetestet)*: Das Modul ist für den 3,3-V-Steckplatz des P4
gebaut, die Buchse hinten am runden Panel liefert aber 5 V und 5-V-Pegel. Dazwischen gehören:

| Von der Buchse | Über | Zum H2-Modul |
|---|---|---|
| Pin 3 (5 V) | 3,3-V-Regler (z. B. AMS1117-3.3, HT7333) | 3V3 |
| Pin 4 (GND) | – | GND |
| Pin 2 (TX des Panels) | Pegelwandler 5 V → 3,3 V (z. B. BSS138-Modul) | RX des Moduls |
| Pin 1 (RX des Panels) | Pegelwandler 3,3 V → 5 V | TX des Moduls |

Danach im Browser-Editor **Einstellungen → Zigbee → „Zigbee-Modul verwenden“** einschalten (ab Werk aus) und Geräte
anlernen; dort lassen sie sich auch umbenennen, einstellen und entfernen. Neue Geräte bekommen von selbst eine Kachel.
Die Belegung stammt aus Elecrows Schaltplan – vor dem Löten nachmessen. **Nie 5 V oder 5-V-Pegel direkt an das H2!**

### 📱 Live-Ansicht (Panel im Browser bedienen)

- **`http://<panel>/live`** (bzw. Knopf **„Live“** oben im Editor) zeigt das Panel mit seinen Seiten und Kacheln im
  Browser – **Antippen schaltet**, **lange drücken** öffnet Helligkeit bzw. Ein/Aus. Werte frischen sich alle 1,5 s auf.
- Geschützt durch das **Zugangspasswort** (wie der Editor). Am Handy „Zum Startbildschirm hinzufügen“ – dann startet
  sie wie eine App; quer gehalten wird das Panel größer. Mit **Tailscale** auch von unterwegs
  (`http://<name-im-tailnet>/live`).
- Kostet am Panel nur Rechenzeit, solange jemand zuschaut; geschaltet wird über dieselben Wege wie am Bildschirm.

### 📲 App „S.O.C. Live“ (Android) *(Beta)*

Das Panel aufs Handy – zu Hause, auf dem Campingplatz und unterwegs über Mobilfunk. Die App zeigt die Kacheln **genau
so, wie das Panel sie berechnet** (Werte, Farben, Pegel), quer über den ganzen Bildschirm.

<p><img src="assets/app/live.png" width="49%" alt="S.O.C. Live – Kacheln wie am Panel"> <img src="assets/app/detail.png" width="49%" alt="S.O.C. Live – alle Werte eines Akkus"></p>

- **Antippen** schaltet Licht und Steckdosen; bei Messwerten (Akku, Victron, Gas, Heizung, Sensoren) öffnet sich ein
  Fenster mit **allen Werten** – beim Akku z. B. Ladezustand, Spannung, Strom, Leistung, Temperatur und Zellen.
- **Lange drücken** auf ein dimmbares Licht: Helligkeit.
- **Tailscale ist eingebaut** – die Tailscale-App wird nicht gebraucht, kein offener Port am Router.
- Das Zugangspasswort des Panels gibst du einmal ein, die App merkt es sich (nur auf dem Handy).

**Installieren und einrichten**

1. [`release/soc-live.apk`](release/soc-live.apk) aufs Handy laden und öffnen (Android 7 oder neuer, 64 Bit;
   „Installation aus unbekannten Quellen“ einmal erlauben).
2. Hinweise lesen und bestätigen.
3. **„Mit Tailscale anmelden“** – der Browser öffnet die Tailscale-Anmeldung, das Handy erscheint als **soc-live** in
   deinem Tailnet. Noch kein Konto? **„Tailscale-Konto erstellen“** (für private Nutzung kostenlos).
4. Die App **sucht das Panel im Tailnet** und verbindet sich; bei mehreren Panels tippst du es an.
   Voraussetzung: am Panel ist Tailscale an, mit demselben Konto (siehe [Tailscale](#-tailscale--fernzugriff-von-unterwegs-p4-und-rundes-panel-beta)).
5. Beim ersten Mal fragt das Panel nach seinem Zugangspasswort – fertig.

**Ohne Tailscale** (nur im WLAN des Panels bzw. im selben Netz): beim ersten Start „Ohne Tailscale – nur im WLAN“ und
die Adresse eintragen (Panel-WLAN: `192.168.4.1`, sonst die IP aus Einstellungen → Netzwerk).

**Einstellungen:** Zurück-Taste **lange** drücken – Adresse, Tailscale an/aus, Panel neu suchen, Auth-Key (statt
Browser-Anmeldung), Bildschirm anlassen, Vollbild, gespeichertes Passwort löschen, von Tailscale abmelden.
Tailscale läuft nur, solange die App genutzt wird (nach 2 min im Hintergrund aus).

### 🔐 Tailscale – Fernzugriff von unterwegs (P4 und rundes Panel) *(Beta)*

- Bringt das Panel per [microlink](https://github.com/CamM2325/microlink) (Tailscale-kompatibler Client, MIT) in dein
  **Tailnet**. Editor und Weboberfläche sind dann von überall erreichbar – unter der 100.x-Adresse oder dem Namen
  (z. B. `http://simply-open-camper/`, mit MagicDNS), auf allen Geräten mit Tailscale (Handy, Laptop …). Das
  Zugangspasswort gilt weiter. Kein offener Port am Router, keine Cloud dazwischen.
- **Einrichten (ab Werk aus):**
  1. Im Browser-Editor **Einstellungen → Netzwerk** ganz nach unten zu **„Tailscale (Beta)“**.
  2. **„Panel ins Tailnet bringen“** einschalten. Ohne Auth-Key erscheint nach ein paar Sekunden der Knopf
     **„Bei Tailscale anmelden“** – Link öffnen, mit dem Tailscale-Konto anmelden, das Gerät bestätigen. Alternativ
     einen **Auth-Key** aus dem Tailscale-Admin eintragen (Settings → Keys, am besten einmalig und kurz gültig).
  3. Fertig: Stand und Adresse stehen im Editor und am Panel unter **Einstellungen → Netzwerk**.
- Der Auth-Key und die Schlüssel des Panels bleiben **nur im Panel** (nicht in der Firmware, nicht im Repo).
  **„Abmelden“** löscht sie – danach das alte Gerät im Tailscale-Admin entfernen. Gerätename im Tailnet: Feld
  „Gerätename im Tailnet“ (sonst der Netzwerkname des Panels).
- **Getestet (P4):** im Heim-WLAN direkt verbunden (Editor in 0,3 s), über Handy-Hotspot/Mobilfunk über das
  Tailscale-Relais in Frankfurt (Ping 150–200 ms, Editor in 4–5 s, auch mehrere Abrufe gleichzeitig). Rundes Panel:
  gebaut, noch ungetestet.
- Kostet etwa 105 KB Flash und gut 40 KB internen RAM – nur, wenn eingeschaltet. Nicht beim Waveshare (zu wenig
  interner RAM) und nicht bei den kleinen Displays/Satelliten (kein PSRAM). Headscale kann microlink, im Panel aber
  noch nicht einstellbar.
- Tipp: Andere Geräte im Camper (Satelliten, GX, Zusatzdisplays) erreichst du von unterwegs am einfachsten über einen
  Router mit Tailscale als „Subnet Router“ (z. B. GL.iNet).

### 🖼️ Startbild

Beim Start zeigt das Panel ein Startbild mit einem **Ladebalken** darüber *(Beta)*: Statuszeile, Prozent und – auf
den großen Panels – die Schritte WLAN, MQTT, Geräte und Oberfläche. Der Fortschritt ist echt (ein Schritt ist erst
fertig, wenn WLAN bzw. MQTT wirklich verbunden sind, jeweils mit Zeitgrenze); danach verschwindet das Bild von selbst
und der Speicher wird wieder frei. Antippen überspringt. Standard ist `assets/splash.jpg` (rund: `splash_round.jpg`
bzw. `splash_720.jpg`, 800 × 480: `splash_800.jpg`); eine eigene **`splash.jpg`** im Projektordner hat beim Bauen Vorrang. Das Bild als JPEG „baseline“ speichern (nicht „progressive“), am besten 1024×600 –
größere Bilder werden um 1/2, 1/4 oder 1/8 verkleinert.

### 🎨 Symbole für Kacheln

Jede Kachel bekommt im Editor ein Symbol (Eigenschaften → Symbol): **Auto** wählt nach Gerätetyp, darunter die
eingebauten Gruppen **Wohnen** (Lampen, Steckdose, Ventilator, Heizung, Räume …) und **Boot und Technik** (Anker, Boot,
Segelboot, Motor, Kraftstoff, Wellen für die Bilgepumpe, Wasser, Dusche, WC, Rohr, Kompass, Leuchtturm, Rettungsring,
Sirene, Funk, Wind, Markise, Leiter, Fisch, Taschenlampe, Solar, Kühlen). Die Symbole stammen aus dem Phosphor-Satz (MIT).

**Kachel-Art „Nur Symbol“** *(Beta)*: im Editor bei der Kachel unter **Darstellung** einschalten (Lampen und Schalter).
Rahmen und Text fallen weg, das Symbol füllt die Kachel und wächst mit, wenn du sie größer oder kleiner ziehst
(ab 40 × 40 Pixel). Die Farbe zeigt den Zustand (Licht in seiner Farbe, Schalter blau, aus grau), Antippen und langes
Drücken wirken wie bei der normalen Kachel – zum Beispiel für Lampen auf einem Grundriss als Seitenhintergrund.
Nicht auf dem runden Panel.

**Eigene Symbole** (Gruppe „Eigene“, bis zu 96 je Panel):
- **Hochladen im Editor:** in der Symbolauswahl auf **+** oder unter Einstellungen → Anzeige → Eigene Symbole
  „PNG hochladen“. Der Browser bringt das Bild auf 96 × 96 Pixel und schickt es ins Panel (Flash). Name = Dateiname
  ohne Endung (klein, a–z, 0–9, - und _).
- **Symbolkatalog von Home Assistant:** Knopf **HA** in der Symbolauswahl öffnet die Suche in den Material Design
  Icons (englische Namen wie hinter `mdi:` in Home Assistant, z. B. `sofa`, `garage`, `robot-vacuum`). Das gewählte
  Symbol wird als eigenes Symbol `mdi-<name>` aufs Panel geladen; dafür braucht der Browser Internet (jsDelivr).
- **SD-Karte** (P4 und Waveshare): PNG-Dateien in den Ordner `icons` legen, Dateiname = Name des Symbols. Nach dem
  Einstecken unter Einstellungen → Anzeige „SD-Karte neu einlesen“ oder das Panel neu starten.
- **Bildvorgabe:** durchsichtiger Hintergrund, Zeichnung in einer Farbe (weiß oder schwarz), quadratisch, 96 bis
  512 Pixel, höchstens 300 KB. Ohne Durchsichtigkeit gilt „dunkel = Symbol“ (schwarze Zeichnung auf weißem Grund). Das
  Panel zeigt das Symbol in der jeweiligen Kachelfarbe, genau wie die eingebauten.
- **Speicher:** je Symbol etwa 3,5 KB PSRAM, kein interner RAM. Zusatzdisplays und die App zeigen für eigene Symbole
  das automatische Symbol der Kachel.
- **Entfernen:** Einstellungen → Anzeige → Eigene Symbole (nur Flash; Dateien auf der SD-Karte am PC löschen).

### 🔌 Shelly per Bluetooth *(Beta, ungetestet)*

- Für **Shelly Gen2, Gen3 und Gen4** (Plus, Pro, Mini …) – ohne WLAN-Anbindung und ohne MQTT-Broker. P4, rundes Panel
  (EC-S3-1.46) und Waveshare 7B. Gen1 hat kein Bluetooth: dafür weiter Shelly über MQTT.
- Bluetooth am Shelly einschalten (Shelly-App → Einstellungen → Bluetooth).
- Panel: **Einstellungen → Shelly (BT)** einschalten, „Shellys suchen“, gefundenen Shelly hinzufügen (Name, Passwort nur
  wenn am Shelly gesetzt). Im Editor dieselbe Seite unter Einstellungen.
- Das Panel verbindet sich kurz: Stand alle 30 s, Schalten sofort (1–2 s). Schalter, Licht/Dimmer, Leistung und Energie
  erscheinen als Kacheln wie die MQTT-Shellys und gehen auch in Regeln und auf Zusatzdisplays.

### 🧩 ESPHome, Tasmota & Co. (MQTT-Discovery)

Geräte, die sich am Broker per **Home-Assistant-Discovery** anmelden, zeigt das Panel automatisch an – ohne Home
Assistant. Jedes Gerät erscheint in der Geräteliste **wie ein Satellit** (eigene Gruppe mit seinem Namen); daraus
Kacheln aufs Panel ziehen. Unterstützt: **Sensoren** (Wert + Einheit), **Binärsensoren** (Tür, Bewegung, Wasser …),
**Schalter** und **Lampen** (ein/aus). Die Werte gehen auch in Regeln, die App, die Live-Ansicht und auf
Zusatzdisplays.

1. Panel: **Einstellungen → MQTT → „Geräte aus MQTT-Discovery anzeigen“** (ab Werk aus; Präfix `homeassistant`,
   im Editor änderbar).
2. Gerät mit demselben Broker verbinden wie das Panel – im Camper am einfachsten mit dem **eingebauten Broker** des
   Panels. Beispiel für ESPHome:

   ```yaml
   mqtt:
     broker: 192.168.4.1        # IP des Panels (Panel-WLAN) bzw. seine Adresse im Netz
     username: !secret mqtt_user   # nur, wenn am Panel-Broker ein Benutzer gesetzt ist
     password: !secret mqtt_pass
   ```

   Tasmota: unter *Konfiguration → MQTT* den Broker eintragen und `SetOption19 1` (Home-Assistant-Discovery) setzen.
3. Nach wenigen Sekunden steht unter dem Schalter „Gefunden: … Werte von … Geräten“.

Eigene Satelliten und Zigbee2MQTT-Geräte werden übergangen (die kennt das Panel schon direkt); das Panel meldet aus
Discovery-Geräten nichts weiter – kein Kreislauf. Wert-Vorlagen werden in der einfachen Form verstanden
(`{{ value }}`, `{{ value_json.ENERGY.Power }}`); Regler wie Zahlen, Auswahlen oder Klima kommen später.

### 🌈 WLED

- In WLED **Config → Sync Interfaces → MQTT** aktivieren, denselben Broker eintragen, Device Topic
  `wled/<name>` lassen. Das Panel findet die Geräte von selbst.
- Farbtemperatur und Effekte gehen über MQTT nicht – die stellst du weiter in der WLED-App ein.

---

## 🛰️ Satelliten

Ein Satellit ist ein günstiger **ESP32**, den du irgendwo im Fahrzeug verbaust – am
Gaskasten, unter dem Bett beim Frischwassertank, im Technikfach. Er liest Bluetooth-Geräte und eigene Sensoren und
schickt die Werte ans Panel. Das spart im Panel Arbeitsspeicher und Funkzeit (Bluetooth und WLAN teilen sich dort
eine Antenne) und überbrückt Strecken, die Bluetooth allein nicht schafft.

**Unterstützte Chips** – je Chip eine eigene Umgebung im PlatformIO-Menü:

| Umgebung | Chip / Board | Analog (ADC1) | I²C (Standard) | Hinweise |
|---|---|---|---|---|
| `satellite` | ESP32 (WROOM, esp32dev) | GPIO 32–39 | 21 / 22 | die meisten Pins, GPIO 34–39 nur Eingang |
| `satellite-c3` | ESP32-C3 (Super Mini, DevKitM-1) – [bei Amazon](https://link.amazon/B04vjKxhb) | GPIO 0–4 | 8 / 9 | klein, 13 freie Pins, Log über USB |
| `satellite-c3-oled` | ESP32-C3 mit 0,42"-OLED (ABrobot, 72 × 40) – [bei Amazon](https://link.amazon/B00lVYc7g) | GPIO 0–4 | 5 / 6 (mit dem OLED) | zeigt einen Sensorwert bzw. die Wasserwaage, siehe unten |
| `satellite-s3` | ESP32-S3 (DevKitC-1) | GPIO 1–10 | 8 / 9 | Log über die Buchse „UART“ |
| `satellite-c6` | ESP32-C6 (DevKitC-1, Super Mini) – [bei Amazon](https://link.amazon/B0gJnV7Pv) | GPIO 0–6 | 23 / 22 | Log über USB |

Alle brauchen mindestens 4 MB Flash. Das Web-IF zeigt nur die Pins, die der jeweilige Chip frei hat.

**ESP32-C3 mit OLED** (`satellite-c3-oled`): Das kleine Display zeigt beim Start abwechselnd einen Camper oder einen
Wohnwagen mit „S.O.C.“, danach **automatisch** – mit Lagesensor MPU-6050 eine **Wasserwaage in zwei Richtungen**
(Blase im Kreis, Neigung längs und quer), sonst die angeschlossenen Sensoren nacheinander (z. B. Temperatur), ohne
Sensor Name und Adresse des Satelliten. Fest einstellbar in der Weboberfläche (Karte „OLED“), ebenso Helligkeit und
Drehen. Der MPU-6050 kommt an dieselben Pins wie das OLED (SDA GPIO 5, SCL GPIO 6). Zum Schonen wird das OLED alle
20 Minuten kurz ganz schwarz und ganz weiß.

**16-fach-Relaisplatine** (Umgebung `satellite-relay16`, ESP32-WROOM-32E mit 2× 74HC595) –
[Relaisplatine bei Amazon](https://link.amazon/B0iiq4OLG), [USB-TTL-Wandler bei Amazon](https://link.amazon/B02ciSu8U):

- Die Platine hat **keinen USB-Anschluss** – zum Flashen brauchst du einen **USB-TTL-Wandler** mit 3,3-V-Pegel:
  TX des Wandlers an RX der Platine, RX an TX, GND an GND. Zum Flashen **IO0 beim Einschalten auf GND** halten
  (bzw. BOOT drücken), danach loslassen.
- Sie braucht eine **eigene 5-V-Versorgung** – der Wandler reicht dafür nicht (beim Schalten der Relais bricht
  sonst die Spannung ein bzw. die USB-Verbindung ab). GND von Platine und Wandler verbinden.
- Spätere Updates gehen über die Weboberfläche des Satelliten, ohne Wandler.

**4-Kanal-MOSFET-Platine** *(Beta, ungetestet)* (diymore „DC 5-60V 4 Way MOS Switch Module“, ESP32-WROOM-32E) –
[bei Amazon](https://link.amazon/B0bRpt0Lw):

- Umgebung `satellite` (normaler ESP32). In der Weboberfläche des Satelliten vier Ausgänge anlegen:
  **GPIO 16, 17, 26, 27** = Kanal 1–4 (aktiv High). Status-LED an GPIO 23. Belegung aus der Tasmota-Vorlage.
- Versorgung 5–60 V (empfohlen 12 V) oder 5 V über USB-C. N-Kanal-MOSFETs bis 60 V schalten den **Minuspol**
  (Low-Side): Verbraucher an Plus, sein Minus an die Ausgangsklemme.
- Weil es MOSFETs sind, lassen sich die Kanäle **dimmen und zu Farblichtern zusammenfassen** *(Beta)* – je Eintrag die
  „Art“ wählen, z. B. **4 × Dimmer einfarbig** (4 weiße Streifen), **RGB + Dimmer** (Farbstreifen und ein weißer) oder
  **RGBW** (ein Streifen, Weiß über den Weißkanal); für Warm-/Kaltweiß-Streifen „Warm-/Kaltweiß“ (2 Kanäle).
- Flashen: Meldet sich das Board nicht über USB-C, wie oben über die UART-Leiste mit USB-TTL-Wandler.

**Was ein Satellit liest und schaltet**

| Art | Umfang | Hinweise |
|---|---|---|
| ⛽ Truma LevelControl, 🛢️ Mopeka, ☀️ Victron | per Bluetooth | dieselben Module wie im Panel |
| 💧 Tanksonden | bis 4 Tanks, je bis 5 Sonden | Stangen verschiedener Länge, jede mit eigener Prozentstufe |
| 🌡️ DS18B20 | bis 8 Fühler an einem GPIO | 1-Wire, Fühler per Knopf suchen, Korrektur je Fühler |
| 📈 Analog | bis 4 Eingänge (ADC1, siehe oben) | zwei Punkte zum Umrechnen von mV in den Wert |
| 📐 MPU-6050 (GY-521) | Neigung längs und quer | Nullpunkt per Knopf, Beruhigung siehe unten |
| 🔌 Schalter | bis 8 Ausgänge (Relais), 16 mit der Relaisplatine (`satellite-relay16`, 2× 74HC595) | aktiv Low wählbar, Zustand nach dem Start: aus / an / wie zuletzt |
| 🌈 Dimmer und Farblicht *(Beta)* | je Schalter wählbar: Dimmer (1 Kanal), Warm-/Kaltweiß (2), RGB (3), RGBW (4) | PWM-Ausgänge für MOSFET/LED-Treiber; am Panel Lampenfenster mit Farbrad bzw. Farbtemperatur, in Home Assistant als Licht mit Helligkeit (Relais bleiben Schalter) |
| 🔘 Eingänge | bis 8 Kontakte oder Taster | Pull-up und Umkehren wählbar |

**Zwei Wege zum Panel** – am Satelliten einzeln einschaltbar (ab Werk ist beides aus):

- **UDP** im WLAN direkt ans Panel (Port 47811, Rundruf oder feste Panel-IP) – **ohne Server**. Werte und
  Schaltbefehle sind mit dem gemeinsamen **Satelliten-Passwort** verschlüsselt (AES-CTR). Die Einrichtung per Knopf
  (unten) schaltet UDP automatisch ein.
- **MQTT** über einen Broker, mit **Home-Assistant-Discovery** – die Werte erscheinen dann auch in Home Assistant.
  Topics: `panelsat/<id>/sensor/<punkt>`, schalten mit `panelsat/<id>/switch/<punkt>/set` (`ON` / `OFF` / `TOGGLE`).

Bluetooth dient nur noch zum **Einrichten** – als Datenweg war es zu langsam. Auch die ausgewerteten
Bluetooth-Geräte (Truma, Mopeka, Victron) sind ab Werk aus: am Satelliten nur einschalten, was er lesen soll.

Im Panel muss dafür `satellites = 1` unter `[features]` in der `platformio.ini` stehen (Standard).

### Einrichten

1. Firmware aufspielen: im PlatformIO-Menü die passende Umgebung wählen (`satellite`, `satellite-c3` …) und
   **Upload** klicken – oder `pio run -e satellite-c3 -t upload`. Der Satellit ist intern ein eigenes
   PlatformIO-Projekt im Ordner `satellite/` mit eigenem Paketordner; die Einträge im Panel-Menü reichen nur
   weiter. So installieren sich Panel und Satellit nicht gegenseitig das Framework neu.
2. Mit dem Panel verbinden – am einfachsten **per Knopf** (siehe unten), sonst über das eigene WLAN des Satelliten.
3. Im Web-IF des Satelliten die Bluetooth-Geräte und die GPIOs belegen. Das Web-IF zeigt zu jedem Pin, was er kann,
   warnt bei Startpins, Boot-Taste und LED und bei doppelter Belegung.

#### 🔘 Per Knopf mit dem Panel verbinden (empfohlen)

So kommt ein neuer Satellit ohne Tippen von WLAN-Daten ins Netz – ähnlich wie bei Shelly oder Hue:

1. Am Panel unter **Einstellungen → Geräte → Satelliten** auf **„Neuen Satelliten hinzufügen“** tippen (im Editor:
   Reiter **Satelliten → „Neuen Satelliten suchen“**). Das Panel sucht dann 3 Minuten lang per Bluetooth.
2. Am Satelliten die **BOOT-Taste 3 Sekunden halten** (ESP32/S3: GPIO 0, C3/C6: GPIO 9). Hat er keine Taste:
   **3× schnell hintereinander Strom aus/an**. Er ist dann **3 Minuten** lang per Bluetooth zum Einrichten sichtbar.
3. Er erscheint als **„Satellite-…“** – antippen bzw. **„Einrichten“**.
4. Das Panel verbindet sich per Bluetooth, handelt mit dem Satelliten einen geheimen Schlüssel aus (ECDH P-256) und
   überträgt **verschlüsselt** (AES-256):
   - den **WLAN-Zugang** – passend zur Betriebsart des Panels:

     | Panel-Betriebsart | Der Satellit bekommt |
     |---|---|
     | Camp-WLAN (Panel ist Teilnehmer) | Zugang zu **diesem** Netz |
     | Router (Panel spannt das Netz auf) | Zugang zum **Panel-WLAN** |
     | Kombi | das **Panel-WLAN** (bleibt gleich, auch auf einem anderen Campingplatz) |
     | WLAN aus | **keine Einrichtung** – Satelliten brauchen ein WLAN |

   - das **Satelliten-Passwort** des Panels, damit beide sofort zusammenpassen,
   - den **MQTT-Broker** des Panels (Adresse, Port, Benutzer, Passwort) – nur wenn das Panel einen nutzt. Der
     Satellit sendet dann zusätzlich per MQTT (auch an Home Assistant).
5. Der Satellit verbindet sich, **meldet seine IP-Adresse** zurück (das Panel zeigt sie an), startet neu und spricht
   das Panel ab dann per **UDP** an (mit Broker zusätzlich per MQTT).

Die Daten gehen nur nach dem Tastendruck am Gerät und nur verschlüsselt über die Luft – aus der Ferne lässt sich
einem Satelliten so kein fremdes WLAN unterschieben. Ändert sich am Panel die Betriebsart oder das Netz: am
Satelliten einfach erneut BOOT halten und neu einrichten. Abschaltbar beim Bauen mit `-DSAT_PAIR=0` (spart Flash).

#### Über das eigene WLAN des Satelliten

Ohne WLAN-Zugang öffnet der Satellit das WLAN **„SOC-Satellite-…“** (Passwort `panelsat`). Verbinden – die Seite
öffnet sich meist von selbst, sonst **http://4.3.2.1/**. Beim ersten Öffnen ein eigenes Zugangspasswort vergeben, dann
WLAN, Weg zum Panel (UDP) und das Satelliten-Passwort einstellen (dasselbe wie am Panel). Das eigene WLAN des
Satelliten öffnet sich auch jederzeit mit 3× schnell aus/an.

Am Panel nimmt **Antippen** eines Satelliten in der Liste ihn auch wieder heraus (**Entfernen**), im Editor heißt das
**Vergessen**.

### 💧 Tanksonden

Mehrere Edelstahl-Stangen verschiedener Länge im Tank plus eine gemeinsame Masse-Stange. Steht Wasser an einer Sonde,
leitet es zur Masse; angezeigt wird die höchste Stufe mit Kontakt (z. B. 20 / 40 / 60 / 80 / 100 %).

- **Je Sonde ein GPIO** – am einfachsten. Die Masse-Stange kommt an GND oder an einen eigenen GPIO.
  Für Module mit Transistor gibt es „Kontakt = High“.
- **Widerstandsleiter an einem Analog-Pin** – alle Sonden über Widerstände an einem Pin. Im Web-IF trägst du je Stufe
  die gemessene Spannung ein, der Satellit wählt die nächstliegende.
- **Gegen Korrosion** bekommen die Sonden nur beim Messen kurz Strom (eigenes Intervall, Standard 60 s) und sind
  sonst stromlos. Jede Sonde wird dreimal gelesen, es zählt die Mehrheit.
- Ist eine höhere Sonde nass und eine niedrigere trocken, meldet der Satellit den Wert als **unplausibel** – meist
  eine verschmutzte Stange oder ein Kabelfehler.

### 📐 Neigung beruhigen (MPU-6050)

Im Camper wackelt immer etwas: Jemand läuft herum, der Wind drückt. Damit der Wert nicht springt, glättet der
Satellit in mehreren Stufen – alles im Web-IF einstellbar:

| Stufe | Standard | Wirkung |
|---|---|---|
| Tiefpass im Sensor | 5 Hz | filtert Vibrationen schon im MPU-6050 |
| Median | letzte 5 Werte | einzelne Ausreißer fallen weg |
| Zeitfilter | 2 s | gleitender Mittelwert (0 = aus) |
| Totband | 0,2° | kleinere Änderungen werden nicht gemeldet |
| Nur bei Stillstand | ab 3 °/s | dreht sich der Sensor (Gyro), bleibt der letzte Wert stehen, bis 1 s Ruhe ist |

Den **Nullpunkt** setzt du per Knopf, wenn das Fahrzeug gerade steht. Achsen tauschen und umkehren geht ebenfalls,
falls die Platine anders herum eingebaut ist.

Auf dem Panel wird daraus die **[Wasserwaage](#-wasserwaage-wohnwagen-und-reisemobil-mit-mpu-6050-getestet)**:
Kachel mit Zentimetern je Seite/Rad, Einrichten im Editor mit eigenem Nullpunkt und Assistent für die Einbaulage.

---

## 🏠 Home Assistant

Das Panel braucht kein Home Assistant – arbeitet aber gut mit ihm zusammen. Wer HA nutzt, kann das Panel auch als
**Bedienteil für Home Assistant** einsetzen.

| Richtung | Was | Stand |
|---|---|---|
| **Satelliten → HA** | Alle Satelliten melden sich per MQTT-Discovery selbst an: Tanksonden, Temperaturen, Relais (schaltbar), Eingänge, Wasserwaage, Zusatzsensoren und ihre Bluetooth-Sensoren | ✅ funktioniert |
| **Zigbee2MQTT → HA** | wie gewohnt über Zigbee2MQTT selbst | ✅ funktioniert |
| **Panel → HA** | Über die Integration [simple-open-camper-HA-Integration](https://github.com/cyclemat/simple-open-camper-HA-Integration): ausgewählte Panel-Werte (Lampen, Schalter, Akkus, Victron, Gas, Satelliten-Tanks und -Temperaturen …) als Sensoren, Schalter und Lampen in HA | *(Beta)* – P4, rundes Panel, Waveshare |
| **HA → Panel** | Über dieselbe Integration: ausgewählte HA-Entitäten (Lampen, Schalter, Sensoren …) erscheinen auf dem Panel wie ein Satellit „Home Assistant“ – als Kacheln, in Regeln, App und Live-Ansicht | *(Beta)* – P4, rundes Panel, Waveshare |

### 🔌 Integration „Simple Open Camper“ für Home Assistant *(Beta)*

Home Assistant verbindet sich selbst mit dem Panel – **eine** WebSocket-Verbindung, lokal oder über Tailscale, ohne
MQTT-Broker. In der Integration wählst du, **welche Panel-Werte HA bekommt** und **welche HA-Entitäten das Panel zeigt**;
jede Seite bekommt nur das Ausgewählte.

1. **Panel:** Browser-Editor → **Einstellungen → Netzwerk → Home Assistant** → „Home Assistant darf sich verbinden“
   einschalten und den **Zugangscode** kopieren. (Ab Firmware 0.2.7 auf P4, rundem Panel und Waveshare.)
2. **HA – installieren:** HACS → ⋮ → **Benutzerdefinierte Repositories** →
   `https://github.com/cyclemat/simple-open-camper-HA-Integration`, Typ **Integration** → herunterladen → HA neu starten.
   (Ohne HACS: den Ordner `custom_components/simple_open_camper` nach `config/custom_components/` kopieren.)
3. **HA – einrichten:** Einstellungen → Geräte & Dienste → **Integration hinzufügen → Simple Open Camper** → Adresse des
   Panels (IP im Netz, Tailscale-IP oder Name im Tailnet) und den Zugangscode eintragen.
4. **HA – auswählen:** bei der Integration **Konfigurieren** →
   Schritt 1 „Vom Panel übernehmen“: Panel-Werte anhaken (erscheinen in HA, gruppiert wie am Panel) →
   Schritt 2 „Dem Panel bereitstellen“: HA-Entitäten wählen (erscheinen am Panel in der Geräteliste, eine Gruppe je Bereich).

Liegt das Panel nicht im selben Netz wie HA (z. B. im Camper unterwegs), beide ins Tailnet bringen: am Panel
[Tailscale](#-tailscale--fernzugriff-von-unterwegs-p4-und-rundes-panel-beta), in HA das Tailscale-Add-on – dann als
Adresse die 100.x-Adresse des Panels eintragen.

### 🔁 Kein Daten-Kreislauf

Damit kein Wert im Kreis läuft (Panel → HA → Panel → HA …), gelten feste Regeln:

- Das Panel meldet an HA **nur, was direkt am Panel hängt** (Bluetooth, H2-Funkmodul, Heizungsbus, Regeln).
- Was das Panel **schon per MQTT bekommt**, meldet es **nicht** weiter: Zigbee2MQTT-Geräte, Cerbo GX, Satelliten und
  Zusatzdisplays (die melden sich selbst bzw. haben eigene HA-Integrationen).
- Werte, die das Panel **aus Home Assistant** holt, gehen **nie** zurück an HA.
- Topics unter `homeassistant/` liest das Panel nie als Eingang.
- In der HA-Auswahl im Editor sind Geräte ausgeblendet, die vom Panel selbst oder von seinen Satelliten stammen –
  die gibt es auf dem Panel ja schon direkt.

---

## 📟 GX Display Emulation *(Beta)*

Auf den Panels mit **1024 × 600** – **Waveshare 7"** und **Elecrow CrowPanel P4 7"** (auch 9" und 10,1" mit derselben
Firmware), voll und in der Victron Edition – und *(Beta, ungetestet)* auf den Panels mit **800 × 480** (CrowPanel P4 5",
Waveshare 4,3" und 7" ohne B, CrowPanel S3 7"; gleiche Aufteilung, etwas kleiner) – kann eine **ganze Seite wie das
Display eines Victron GX** aussehen und funktionieren, angelehnt an Victrons Oberfläche **GUI v2**. Unten sitzt eine Leiste mit fünf Bereichen:

| Bereich | Was du siehst |
|---|---|
| **Kurzinfo** | Ladestand als großer Ring mit Spannung, Strom, Leistung und Restzeit; links Solar und Landstrom (Balken = Anteil am Eingangslimit), rechts AC- und DC-Verbraucher; darunter vier Füllstände |
| **Übersicht** | AC-Eingang, Wechselrichter/Lader, AC-Verbraucher, Solar, Batterie und DC-Verbraucher – laufende Punkte auf den Leitungen zeigen, wohin die Energie fließt. Antippen öffnet das Detailfenster (Eingangslimit, Ein/Aus) |
| **Füllstände** | Tanks mit Füllung von unten in der Farbe des Inhalts, dazu Temperatursensoren – vom GX und von den Sensoren am Panel (Gas, Bluetooth-Tankmodule, Klimasensoren). Im Editor einzeln abwählbar |
| **Meldungen** | Alarme, Warnungen und Infos des GX mit Gerät und Uhrzeit, einzeln oder alle quittieren; eine rote Zahl an der Leiste zeigt offene Meldungen |
| **Einstellungen** | die Einstellungen des GX wie in GUI v2: Allgemein, Konnektivität, VRM, Integrationen, System-Setup – mit Schaltern, Auswahllisten und Zahlenfeldern |

<p align="center">
  <img src="assets/victron/gx-kurzinfo.png" alt="GX Display Emulation: Kurzinfo mit Ladestand-Ring, Solar, Netz, AC- und DC-Verbrauchern" width="49%">
  <img src="assets/victron/gx-uebersicht.png" alt="GX Display Emulation: Übersicht mit Energiefluss zwischen Netz, Wechselrichter/Lader, Verbrauchern, Solar und Batterie" width="49%">
</p>
<p align="center">
  <img src="assets/victron/gx-meldungen.png" alt="GX Display Emulation: Meldungen des GX, Reiter Aktiv und Verlauf" width="49%">
  <img src="assets/victron/gx-einstellungen.png" alt="GX Display Emulation: Einstellungen des GX, Seite Anzeige und Erscheinungsbild" width="49%">
</p>

### Was heißt hier „Emulation“?

Das Panel zeigt **kein Bild vom GX**. Der GX schickt keine Bildschirminhalte übers Netz: GUI v2 läuft auf dem GX selbst
(GX Touch bzw. HDMI) und bei der Remote Console als Programm im Browser. Das Panel baut die Ansicht deshalb
**selbst nach**:

- Die Werte kommen **direkt vom Cerbo GX per MQTT** – im lokalen Netz, ohne Cloud, über dieselbe Verbindung wie die
  Victron-Kacheln (siehe [Victron Cerbo GX](#-victron-cerbo-gx)).
- Gezeichnet wird alles **im Panel-Design**. Aufbau und Bedienung orientieren sich an GUI v2, es ist aber keine Kopie
  des Victron-Bildschirms.
- Das **Einstellungsmenü** wird aus der quelloffenen Victron-Oberfläche GUI v2 erzeugt (`tools/gen_gx_menu.py`): Seiten,
  Texte (Deutsch, Englisch, Spanisch, Französisch) und GX-Pfade stammen von dort. Lizenz „Victron Energy OS license v1“,
  Hinweis in `src/gxmenu/LICENSE-victron.txt` – *This code is based on Victron Energy code*. Kein offizielles Produkt
  von Victron Energy.
- Änderungen gehen **sofort an den GX**. Alles außer den Anzeige-Einstellungen des GX fragt vorher nach.
- Ein Einstellungspunkt erscheint nur, wenn dein GX ihn liefert – was dein System nicht hat, bleibt unsichtbar.
- Das Panel fragt nur die Werte der gerade offenen Einstellungsseite ab (schont Speicher und Netz).

Ohne Cerbo GX funktionieren Kurzinfo, Übersicht und Füllstände trotzdem – mit den Werten der Bluetooth-Geräte
(Instant Readout, Akkus, Gas). Meldungen und Einstellungen brauchen den GX.

**Noch nicht dabei:** Seiten einzelner Geräte (z. B. die MultiPlus-Einstellungen), Knöpfe wie „GX neu starten“ und
Texteingaben.

### Runde Panels *(Beta, ungetestet)*

Auf den runden Panels (1,46" mit Drehknopf, rundes 4") ist die Victron-Übersicht **ein Eintrag in der Kachelfolge**
mit eigenen Kreis-Ansichten. Hoch- und Runterwischen wechselt den Bereich, die Punkte rechts zeigen, wo du bist:

- **Kurzinfo** – der Ladestand-Ring läuft am Displayrand entlang, in der Mitte Ladestand und Leistung, ringsum Solar,
  Netz, AC und DC.
- **Übersicht** als Kompass – die Batterie in der Mitte, Netz, Solar, AC und DC drumherum, laufende Punkte zeigen den
  Energiefluss.
- **Füllstände** – je Tank oder Sensor ein Bildschirm, der ganze Kreis füllt sich von unten.
- **Meldungen** – eine offene Meldung pro Bildschirm, der Rand leuchtet in ihrer Farbe; Knopf drücken (oder
  „Quittieren“ antippen) quittiert. Der LED-Ring des 1,46" pulsiert rot, solange eine GX-Meldung offen ist.
- **Einstellungen als Drehliste** – drehen = blättern, drücken = ändern bzw. Unterseite öffnen, lang drücken =
  zurück. Ohne Drehknopf: oben bzw. unten tippen blättert, die Mitte antippen ändert.

Eingeschaltet wird sie im Browser-Editor mit **„Victron-Übersicht am runden Display“**.

### GX-Seite einrichten

1. Den Cerbo GX mit dem Panel verbinden (am GX MQTT einschalten, am Panel unter **Einstellungen → Victron** die
   Adresse eintragen).
2. Im Browser-Editor eine Seite wählen oder mit **+** eine neue anlegen.
3. Rechts unter **Inhalt der Seite** den Schalter **„Ganze Seite: Victron-Übersicht“** einschalten und speichern.
   Die Kacheln dieser Seite bleiben gespeichert und kommen zurück, wenn du den Schalter wieder ausschaltest.
4. Optional: unter **Füllstände** einzelne Tanks und Sensoren abwählen, und unter **Einstellungen → Anzeige**
   „Nur das Einstellungs-Symbol zeigen“ wählen – dann verschwinden Seitenreiter und Uhr oben, die Seiten wechselst du
   durch Wischen.

---

## 📟 Victron Edition (eigene schlanke Firmware)

Für alle, die nur **Victron, Gas und Akkus** sehen wollen, gibt es die **Simple Open Camper – Victron Edition**,
eine schlanke Firmware für das 2,8"-Display
ESP32-2432S028R („Cheap Yellow Display“, CYD-ESP32-2.8, rund 15 €): Cerbo GX per WLAN, Victron-Geräte, Truma LevelControl, Mopeka,
Akkus mit Bluetooth-BMS und Power Stations, dazu als Beta SuperSense, Simarine STRx, Ruuvi und SwitchBot – als Kacheln, ohne großes
Panel. **Deutsch oder Englisch.** Dieselbe Firmware gibt es auch für das Waveshare 7" mit Einstellungen am Bildschirm.
MultiPlus und Orion XS/Smart lassen sich dort auch bedienen (Orion: Ein/Aus und Ladestrom, Beta).

- **⚡ [Web-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/)** – im Browser (Chrome/Edge) aufspielen,
  Sprache dort wählen
- Code, Anleitung und fertige Dateien: [simply-open-camper-victron-beta](https://github.com/cyclemat/simply-open-camper-victron-beta)
- Hier im Projekt: Umgebungen `satellite-cyd-victron` (Deutsch) und `satellite-cyd-victron-en` (Englisch)

## ⚠ Bekannte Einschränkungen

| Problem | Stellschraube |
|---|---|
| Bild flackert/driftet | `LCD_PCLK_HZ` in `src/app_config.h` auf 21 oder 18 MHz senken |
| Touch gespiegelt/gedreht | `TOUCH_SWAP_XY`, `TOUCH_INVERT_X/Y` in `src/app_config.h` |
| Bounce-Buffer-Artefakte | `LCD_BOUNCE_BUFFER_PX` auf 0 setzen |
| Kein MQTT im Router-Modus | Am Nano „Allow External“ an? Läuft der Broker? Status steht unter **Info** |
| SD-Karte wird nicht erkannt | FAT32/exFAT formatieren, Panel neu starten; notfalls `SD_FREQ_KHZ` senken |
| Panel startet bei großen Zigbee-Netzen neu | Log über „UART“ ansehen; „Interner RAM knapp“ zeigt, wo es eng wird |
| Kein Log am PC | Kabel an die Buchse **„UART“**, nicht an „USB“ |
| Umlaute fehlen | `python3 tools/gen_fonts.py` erneut ausführen |
| `IncompatiblePlatform … 6.2.0-post.1` | Im PlatformIO-Python `pioarduino==6.2.0` installieren (pioarduino-Issue #563) |
| `whitespace character in project paths` | Projekt in einen Pfad ohne Leerzeichen legen |

- Die Platine meldet nicht, ob USB-Strom anliegt – die Anzeige „USB / Akku“ ist eine Schätzung aus dem
  Spannungsverlauf. Einen Uhrenchip hat die 7B nicht; ohne Internet geht die Zeit bei Stromausfall verloren.
- Die UART-Stiftleiste der 7B teilt sich die Schnittstelle mit RS485 (Umschalter auf der Platine).

---

## 🔌 REST-API

Vom Editor genutzt, auch für eigene Skripte:

| Endpunkt | Zweck |
|---|---|
| `GET /api/info`, `GET /api/devices` | Zustand des Panels, Geräteliste |
| `GET\|POST /api/layout` | Layout (`?force=1` bei Konflikt) |
| `GET\|POST /api/bg?page=<id>&fmt=jpg` | Hintergrund (JPEG 1024 × 600, `&delete=1`) |
| `GET\|POST /api/backup` | `{"create":true}`, `{"restore":"<name>"}`, `{"delete":"<name>"}` |
| `GET\|POST /api/settings` | Einstellungen, inkl. `{"ble":{"truma","mopeka","victron","inetx"}}` |
| `POST /api/wifi`, `/api/time`, `/api/refresh`, `/api/reboot`, `/api/saver` | WLAN, Uhrzeit, Neu laden, Neustart, Ruhezustand |
| `POST /api/ota` | Firmware-Update (firmware.bin) |
| `GET\|POST /api/saver_logo?fmt=bin\|png` | Eigenes Logo (`&delete=1`) |
| `GET\|POST /api/truma` | `{"scan":true}`, `{"measure":"<mac>"}`, `{"add":{mac,type,name}}`, `{"remove"}`, `{"rename"}`, `{"interval"}` |
| `GET\|POST /api/mopeka` | `{"scan":true}`, `{"add":{mac,name,tank}}`, `{"remove"}`, `{"rename"}`, `{"tank":{mac,tank,empty,full,capacity}}` |
| `GET\|POST /api/victron` | `{"scan":true}`, `{"add":{mac,key,name}}`, `{"key":{mac,key}}`, `{"remove"}`, `{"rename"}` |
| `GET\|POST /api/heat` | `{"src":"cpplus"\|"inetx"\|"alde", "heat":{on,target,mode}, "water", "energy":{e,power}, "clock", "pair", "forget"}`; Einstellungen der LIN-Heizung: `{"lin":{dev,uart,rx,tx,en,model,baud,cks,red_uart,red_rx}}` |

---

## 🧩 Protokoll & verwandte Projekte

Für die Geräte-Protokolle dienten diese offenen Projekte als Vorlage. Übernommen wurde jeweils die
**Beschreibung des Protokolls** (Byte-Aufbau, Konstanten, Abläufe) – der Code hier ist eine eigene Umsetzung in C++.
Ausnahmen stehen in `src/third_party/` (fremder Code bzw. Daten, unverändert mit Lizenzhinweis) und sind unten
gekennzeichnet. Vielen Dank an die Autorinnen und Autoren!

| Modul (Datei) | Vorlage | Lizenz der Vorlage | Genutzt für |
|---|---|---|---|
| Truma LevelControl (`src/truma.cpp`) | [cyclemat/HAOS-Truma-Levelcontrol-Integration](https://github.com/cyclemat/HAOS-Truma-Levelcontrol-Integration) | GPL-3.0 | Passwort/RC4-Schlüssel, Mess-Ablauf |
| Mopeka (`src/mopeka.cpp`) | [esphome/esphome](https://github.com/esphome/esphome) – `mopeka_pro_check`, `mopeka_std_check` | GPL-3.0 (C++) / MIT (Python) | Paketaufbau Pro/Standard, Temperaturkorrektur, Echo-Auswertung, Flaschenmaße |
| | [Bluetooth-Devices/mopeka-iot-ble](https://github.com/Bluetooth-Devices/mopeka-iot-ble) | MIT | Modellliste, Medien-Koeffizienten (Luft, Wasser) |
| Truma CP Plus (`src/truma_cpplus.cpp`) | [danielfett/inetbox.py](https://github.com/danielfett/inetbox.py) | GPL-3.0 | LIN-Rahmen, Diagnosedienste, Statuspuffer, Kodierung |
| | [Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) | GPL-3.0 | Anmeldung, Puffer-Layouts, Timing auf dem ESP32 |
| | [muccc/WomoLIN](https://github.com/muccc/WomoLIN) | siehe Projekt | frühe Entschlüsselung des Truma-LIN-Protokolls (über die beiden obigen) |
| Truma Combi direkt (`src/truma_combi.cpp`) | [olivluca/TruMinus](https://github.com/olivluca/TruMinus) | GPL-3.0 | LIN-Master-Ablauf, Rahmen 0x02–0x07/0x16/0x1D, Ein/Aus und Fehler per Diagnose, Fehler-Reset, Boiler-Boost |
| Truma iNet Box (`src/truma_inetbox.cpp`) | [Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge) | MIT | GATT-Dienste und -Merkmale, Werte-Kodierung, Rollentausch (Panel wirbt, Box verbindet sich), Kopplung |
| Truma iNet X (`src/truma_inetx.cpp`) | [rpodgorny/hass-truma-inetx](https://github.com/rpodgorny/hass-truma-inetx) | GPL-3.0; die enthaltenen Protokolldateien stammen aus [daaaaan/truma-inetx-ble](https://github.com/daaaaan/truma-inetx-ble) **ohne Lizenzangabe** | GATT-Merkmale, Übertragungsablauf, Rahmen, Themen/Parameter |
| Alde (`src/alde.cpp`) | [daviddootson/alde_3030_plus](https://github.com/daviddootson/alde_3030_plus) | MIT | Bus-Aufbau, Steuer- und Infoblock, roter Bus (Glykol/Warmwasser) |
| | [holdestmade/esphome-alde-3020](https://github.com/holdestmade/esphome-alde-3020) | MIT | 3020-Besonderheiten, Prüfsummen-Erkennung, Zeitverhalten |
| | [darenshaw/truma-inet-x-to-alde-3020](https://github.com/darenshaw/truma-inet-x-to-alde-3020), [inetbox.py Issue #28](https://github.com/danielfett/inetbox.py/issues/28) | GPL-3.0 / – | Hinweise zu Modellen und Grenzen (3020 HE) |
| Hymer Connect (`src/hymer.cpp`, `src/hymer_tls.cpp`) | [Facetti/hymer-connect-ha-ble](https://github.com/Facetti/hymer-connect-ha-ble), [BetaHydri/hymer-connect-ha](https://github.com/BetaHydri/hymer-connect-ha) | MIT | GATT-Dienste, TLS-Profil, PIA-Rahmen, Sensor-Karten; die sieben Abo-Nachrichten sind wörtlich übernommen |
| Tailscale (`src/tailscale.cpp`, `src/third_party/microlink/`) | [CamM2325/microlink](https://github.com/CamM2325/microlink) (enthält wireguard-lwip, BSD-3-Clause) | MIT | Tailscale-kompatibler Client, unverändert übernommen (nur Einstellungen statt Kconfig) |
| Hobby (`src/hobby.cpp`) | [AndreasKirsten79/hobby-caravan-pi](https://github.com/AndreasKirsten79/hobby-caravan-pi) (mit [paveltresnak/hobby-caravan-esphome-ble](https://github.com/paveltresnak/hobby-caravan-esphome-ble)) | keine Angabe | nur Protokollwissen: BLE-Dienst, Anmeldung, Teilstücke, Befehle |
| | [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity) | MIT | CI-BUS seriell: Anmeldung, Befehle, Variablentabelle |
| Votronic (`src/votronic.cpp`) | [syssi/esphome-votronic](https://github.com/syssi/esphome-votronic) | Apache-2.0 | Protokollwissen: S-BC-Dienste, Kopplungs-PIN, Rahmen des Display-Links; eigener Code |
| WLED (`src/wled.cpp`) | [WLED – MQTT-Schnittstelle](https://kno.wled.ge/interfaces/mqtt/) | EUPL-1.2 (WLED) | Topics und Befehle |
| Cerbo GX (`src/cerbo.cpp`) | [victronenergy/dbus-flashmq](https://github.com/victronenergy/dbus-flashmq), [dbus-API im Victron-Wiki](https://github.com/victronenergy/venus/wiki/dbus) | siehe Projekt | Topics, Keepalive, Pfade der Werte |
| Victron Smart Lithium, Smart BatteryProtect (`src/victron.cpp`) | [keshavdv/victron-ble](https://github.com/keshavdv/victron-ble) | Unlicense | Aufbau der Datensätze 0x05 und 0x09 |
| Akkus mit BMS (`src/bms.cpp`) | [patman15/aiobmsble](https://github.com/patman15/aiobmsble) | Apache-2.0 | Erkennung, Rahmen und Werte für Daly/Bulltron, JBD, JK, LiTime/Redodo, Eco-Worthy, ANT, Vatrer, Super B Epsilon V2 |
| | [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) | AGPL-3.0 | Protokolle JBD, JK-BMS (JK02), LiTime |
| | Unterlagen vom Hersteller bzw. eigene Analyse der Apps | – | Super B (ältere Akkus), Power Quarry/Shentec, CS-BATTERIES (Anmeldung), SuperSense |
| Ruuvi (`src/bms.cpp`) | [ruuvi/ruuvi-sensor-protocols](https://github.com/ruuvi/ruuvi-sensor-protocols) | siehe Projekt | Datenformate 3, 5 und 6 (Werbepakete) |
| Simarine STRx (`src/bms.cpp`) | [Simarine/strx-ble-broadcast-protocol](https://github.com/Simarine/strx-ble-broadcast-protocol) | siehe Projekt | Werbepakete, Metadaten, AES-CCM-Verschlüsselung |
| Dieselheizung (`src/bms.cpp`) | [Spettacolo83/diesel-heater-ble](https://github.com/Spettacolo83/diesel-heater-ble), [homeassistant-diesel-heater](https://github.com/Spettacolo83/homeassistant-diesel-heater), [mSoftMS/AirHeater-BLE](https://github.com/mSoftMS/AirHeater-BLE) | MIT | Rahmen AA55/AA66/ABBA, XOR-Schlüssel, Befehle, Erkennung |
| Kühlbox (`src/bms.cpp`) | [klightspeed/BrassMonkeyFridgeMonitor](https://github.com/klightspeed/BrassMonkeyFridgeMonitor), [deeteeppg/bodega-bluetooth-le-hass](https://github.com/deeteeppg/bodega-bluetooth-le-hass) | MIT | Rahmen, Status, Befehle |
| | Analyse der App IceCube / Plug-in Festivals (Unterlage des Nutzers) | – | Set-Aufbau nach Modell, Bind |
| BTHome (`src/bms.cpp`) | [bthome.io](https://bthome.io), [Bluetooth-Devices/bthome-ble](https://github.com/Bluetooth-Devices/bthome-ble) | MIT | Objekttabelle, Verschlüsselung |
| Senso4s (`src/mopeka.cpp`) | [ksanislo/senso4s_ble](https://github.com/ksanislo/senso4s_ble) | Apache-2.0 | Werbepakete, Fehler- und Warncodes |
| SwitchBot (`src/bms.cpp`) | [OpenWonderLabs/SwitchBotAPI-BLE](https://github.com/OpenWonderLabs/SwitchBotAPI-BLE) | siehe Projekt | Werbepakete der Thermo-Hygrometer |
| Renogy (`src/bms.cpp`) | [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) | GPL-3.0 | Modbus-Register Laderegler, DC-DC-Lader, Akku, Wechselrichter |
| | [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) | Apache-2.0 | Geräteerkennung, Smart Shunt 300, Akku Pro |
| Power Stations (`src/bms_ps.inc`) | [Patrick762/bluetti-bt-lib](https://github.com/Patrick762/bluetti-bt-lib), [warhammerkid/bluetti_mqtt](https://github.com/warhammerkid/bluetti_mqtt) | MIT | Bluetti: Modbus-Register, Verschlüsselung neuerer Modelle |
| | [madninjaskillz/allpowers-ble](https://github.com/madninjaskillz/allpowers-ble) | MIT | Allpowers |
| | [Ylianst/ESP-FBot](https://github.com/Ylianst/ESP-FBot) | Apache-2.0 | BrightEMS (Fossibot, AFERIY, Sydpower): Dienst, Anfrage, Register – eigene Umsetzung |
| | [flip-dots/SolixBLE](https://github.com/flip-dots/SolixBLE) | MIT | Anker SOLIX: Anmeldung, Pakete, Feldzuordnung je Modell |
| | [rabits/ha-ef-ble](https://github.com/rabits/ha-ef-ble) | Apache-2.0 | EcoFlow: Anmeldung, Verschlüsselung, Datenstrukturen; **Schlüsseltabelle übernommen** (`src/third_party/ecoflow/ef_keydata.h`) |
| Rundes Panel (`src/board_crowpanel146.cpp`) | [Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display](https://github.com/Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display) | keine Lizenzangabe | Pinbelegung, Startbefehle des Displays |
| Waveshare 4" rund (`src/board_p4_hw.cpp`, `src/board_p4_boards.cpp`) | [waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC](https://github.com/waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC), BSP `waveshare/esp32_p4_wifi6_touch_lcd_xc` | Apache-2.0 | Pinbelegung, Bildtakte; **Startbefehle des Displays (JD9365) übernommen** |

Für die Projektlizenz siehe [Lizenz](#lizenz). Die Lizenzen der Vorlagen betreffen deren Code, nicht die
eigene Umsetzung hier. Beim iNet X ist die Herkunft
der ursprünglichen Protokoll-Analyse ohne Lizenz. Das ist keine Rechtsberatung.

### 📚 Verwendete Bibliotheken, Schriften und Symbole

| Name | Quelle | Lizenz | Wofür |
|---|---|---|---|
| LVGL 8.4 | [lvgl/lvgl](https://github.com/lvgl/lvgl) | MIT | Oberfläche aller Panels und Displays |
| ArduinoJson 7 | [bblanchon/ArduinoJson](https://github.com/bblanchon/ArduinoJson) | MIT | JSON (MQTT, Web-API, Einstellungen) |
| NimBLE-Arduino | [h2zero/NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | Apache-2.0 | Bluetooth (Waveshare, rundes Panel, Satelliten, Victron-Display) |
| esp-nimble-cpp | [h2zero/esp-nimble-cpp](https://github.com/h2zero/esp-nimble-cpp) | Apache-2.0 | Bluetooth am P4 (über den Funkchip C6) |
| LovyanGFX | [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX) | FreeBSD (BSD-2-Clause) | Display-Treiber rundes Panel und CYD |
| minimp3 | [lieff/minimp3](https://github.com/lieff/minimp3) | CC0 (gemeinfrei) | **eingebunden** in `src/third_party/minimp3/`: MP3-Wiedergabe am P4 |
| micro-ecc | [kmackay/micro-ecc](https://github.com/kmackay/micro-ecc) | BSD-2-Clause | **eingebunden** in `src/third_party/`: EcoFlow-Schlüsseltausch, Bluetooth-Kopplung am P4 |
| Arduino-ESP32 | [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32) | LGPL-2.1 | Framework |
| ESP-IDF | [espressif/esp-idf](https://github.com/espressif/esp-idf) | Apache-2.0 | Framework, u. a. MQTT, HTTP-Server, NimBLE-Stack |
| ESP-Hosted | [espressif/esp-hosted-mcu](https://github.com/espressif/esp-hosted-mcu) | siehe Projekt | WLAN/Bluetooth über den C6 (P4) |
| pioarduino | [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) | Apache-2.0 | PlatformIO-Plattform |
| Inter | [rsms/inter](https://github.com/rsms/inter) | SIL OFL 1.1 | Schrift (in `src/fonts/` umgewandelt) |
| Phosphor Icons | [phosphor-icons/core](https://github.com/phosphor-icons/core) | MIT | Symbole (`tools/gen_icons.py` bzw. `tools/gen_icons.js`) |
| Material Design Icons | [Pictogrammers](https://pictogrammers.com/library/mdi/) | Apache-2.0 | Symbolkatalog im Editor (Knopf „HA“, nur auf Wunsch aus dem Internet geladen) |

---

## 📝 Änderungen

Was sich von Version zu Version geändert hat: **[CHANGELOG.md](CHANGELOG.md)**

## 🛠 Feedback & Beiträge

- Fehler und Ideen bitte als Issue melden – gern mit Log von der Buchse „UART“
- Pull Requests sind willkommen
- Mopeka, CP Plus, iNet X, Alde, WLED, Cerbo GX, Akkus, Power Stations, SuperSense, Simarine, Ruuvi oder SwitchBot getestet?
  Bitte Bescheid geben – auch wenn es nicht klappt!

---

## ❤ Support & Spenden

Das Projekt entsteht in der Freizeit. Wenn es dir hilft, freue ich mich über einen Kaffee:

**[☕ PayPal – CycleMat unterstützen](https://paypal.me/cyclemat)**

**Hardware hilft genauso:** Neue Panels, Sensoren und Victron-Geräte kann ich nur einbauen und testen, wenn ich sie hier habe. Wer das Projekt so unterstützen möchte: **[🎁 Meine Wunschliste bei Amazon](https://www.amazon.de/hz/wishlist/ls/V9DTDQH5OGB7)**

Kein Druck, keine Werbung, keine Bezahlschranke – einfach Open Source mit Leidenschaft ❤

---

<a id="lizenz"></a>

## 📜 Lizenz

**[PolyForm Noncommercial 1.0.0](LICENSE)** – Copyright © 2026 cyclemat.

- ✅ **Erlaubt:** privat nutzen, ändern, weitergeben – auch für Vereine, Forschung und Bildung, jeweils ohne
  kommerziellen Zweck.
- ❌ **Nicht erlaubt ohne gesonderte Lizenz:** die Firmware oder Geräte mit dieser Firmware verkaufen, gewerblich
  einbauen oder als Dienstleistung anbieten. **Kommerzielle Lizenzen vergibt nur der Urheber** – bei Interesse bitte
  ein Issue eröffnen.
- Teile in `src/third_party/` stehen unter eigenen, freizügigen Lizenzen (siehe [dort](src/third_party/README.md)).
- Beiträge: siehe [CONTRIBUTING.md](CONTRIBUTING.md).
- Versionen, die früher unter GPL-3.0 weitergegeben wurden, bleiben für deren Empfänger GPL-3.0.

---

## 📄 Markenhinweis

**Privates, von der Community getragenes Hobbyprojekt.**

- Nicht verbunden mit Truma, Alde, Mopeka, Victron Energy, WLED, Shelly, Waveshare, Zigbee2MQTT, Ruuvi, SwitchBot,
  CS-BATTERIES, SuperSense (comworks), Simarine oder den genannten Akku- und Power-Station-Herstellern.
- „Truma“, „LevelControl“, „iNet“, „Alde“, „Mopeka“, „Victron“, „WLED“, „Shelly“, „Ruuvi“, „SwitchBot“, „CS-BATTERIES“,
  „SuperSense“ und „Simarine“ sind Marken bzw. Namen ihrer
  Inhaber und werden nur zur Beschreibung der Kompatibilität genannt.
- Das Projekt stellt ausschließlich die Verbindung zu deinen eigenen Geräten her.
- Nutzung auf eigene Gefahr – insbesondere beim Eingriff in Heizungs- und Gasanlagen.

---

<p align="center"><strong>CycleMat · Dein Licht. Deine Heizung. Dein Panel.</strong></p>
