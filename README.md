<p align="center">
  <img src="assets/banner.png" alt="Simple Open Camper (S.O.C.) – Touch-Panel für den Camper" width="100%">
</p>

<p align="center">
  <a href="https://cyclemat.github.io/simple-open-camper/flasher/"><img src="https://img.shields.io/badge/%E2%9A%A1_Online--Flasher-F3A43B?style=for-the-badge&logoColor=1E1206&labelColor=F3A43B" alt="⚡ Online-Flasher" height="48"></a>
  &nbsp;
  <a href="https://cyclemat.github.io/simple-open-camper/simulator/"><img src="https://img.shields.io/badge/%F0%9F%96%A5%EF%B8%8F_Live--Demo-5BD38A?style=for-the-badge&labelColor=5BD38A" alt="🖥️ Live-Demo" height="48"></a>
  &nbsp;
  <a href="https://cyclemat.github.io/simple-open-camper/diagnose/"><img src="https://img.shields.io/badge/%F0%9F%A9%BA_Diagnose-DD7B1F?style=for-the-badge&labelColor=DD7B1F" alt="🩺 Diagnose" height="48"></a>
  &nbsp;
  <a href="https://github.com/cyclemat/simple-open-camper/wiki"><img src="https://img.shields.io/badge/%F0%9F%93%96_Handbuch_%28Wiki%29-3C8DFF?style=for-the-badge" alt="📖 Handbuch (Wiki)" height="48"></a>
</p>
<p align="center">Firmware per USB direkt aus Chrome oder Edge aufspielen – ohne Download, ohne Installation.<br>
<a href="https://cyclemat.github.io/simple-open-camper/simulator/">Live-Demo</a>: das Panel im Browser ausprobieren – mit Beispieldaten auf allen Seiten.<br>
<a href="https://cyclemat.github.io/simple-open-camper/diagnose/">Diagnose</a>: Log, Befehle, Bericht fürs Issue und Bildschirmfoto per USB – ebenfalls direkt im Browser.</p>

<h1 align="center"><img src="assets/van-right.svg" height="36" alt=""> Simple Open Camper <img src="assets/van-left.svg" height="36" alt=""></h1>
<h3 align="center">S.O.C. – Touch-Panel für den Camper: Heizung, Strom und Victron, Gas und Wasser, Kühlbox und Licht – lokal, ohne Cloud, ohne Home Assistant</h3>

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

💬 **Fragen, Hilfe, Austausch: [Discord-Server](https://discord.gg/wvPvU5Mc6G)** – auf Deutsch in `#hilfe`.

---

## 🚀 Worum geht es?

Ein Bordpanel mit Touch-Bildschirm für Wohnmobil und Wohnwagen – alles Wichtige an einer Stelle: Es **steuert die
Heizung** (Truma, Alde, Dieselheizung), zeigt **Akkus, Victron- und GX-Geräte** – auf Wunsch als ganze Seite wie ein
Victron-GX-Display –, liest **Gas und Tanks**, regelt **Kühlboxen** und schaltet **Licht und Verbraucher** – ohne Home
Assistant dazwischen. Das Layout baust du im Browser-Editor, den das Panel selbst ausliefert.

- 🏠 Alles läuft **lokal** auf dem Panel – keine Cloud, kein Konto
- 📶 Eigenes WLAN möglich (Router-Modus) – kein Heimnetz nötig
- 🌍 Oberfläche auf Deutsch, Englisch, Spanisch und Französisch

## ✨ Was es kann – kurz

- 🔥 **Heizung steuern:** Truma Combi/VarioHeat (CP Plus am LIN-Bus, Combi direkt, iNet X, iNet Box), Alde,
  Dieselheizungen – Ein/Aus, Solltemperatur, Stufe, Boiler und Energieart; Truma-Störungen im Klartext
- 🔋 **Strom, Victron und GX:** Victron per Bluetooth, Cerbo GX und andere GX-Geräte, GX-Display-Ansicht, Votronic,
  Akkus mit Bluetooth-BMS, am CAN-Bus oder RS485-Kabel, Power Stations mit schaltbaren Ausgängen
- 🧊 **Kühlboxen:** Kompressor-Kühlboxen (Alpicool, IceCube u. a.) – Temperatur, Ein/Aus und Solltemperatur
- ⛽ **Gas und Tanks:** Truma LevelControl, Mopeka, Senso4s, SuperSense, Simarine STRx, Tanksonden und kontaktlose Füllstandssensoren am Satelliten
- 💡 **Licht und Schalter:** Zigbee direkt (ESP32-H2-Modul), Zigbee2MQTT, Shelly, ESPHome/Tasmota, WLED, Relais und
  Dimmer an Satelliten
- 🌡️ **Sensoren und mehr:** BTHome, Ruuvi, SwitchBot, Wasserwaage für Wohnwagen und Reisemobil
- 🛰️ **Satelliten:** kleine ESP32 für Relais, Dimmer, Sensoren und Tanksonden – per WLAN oder RS485
- 📲 **Fernzugriff:** App „S.O.C. Live“, Live-Ansicht im Browser, Tailscale, Home Assistant
- 🧩 **Regeln:** Automationen mit grafischen Bausteinen im Editor

Alle Funktionen im Einzelnen: **[Funktionen im Wiki](https://github.com/cyclemat/simple-open-camper/wiki/Funktionen)**.

## 🖥️ Welches Panel?

⭐ **Empfehlung: CrowPanel Advanced 7" mit ESP32-P4** – nur der P4 hat genug Reserve für alle Module gleichzeitig.

| Panel | Chip | Bild | Stand |
|---|---|---|---|
| ⭐ [Elecrow CrowPanel Advanced 7" (auch 9" / 10,1")](https://github.com/cyclemat/simple-open-camper/wiki/Board-CrowPanel-Advanced-7-P4) | ESP32-P4 | 1024 × 600 | getestet (9"/10,1" Beta) |
| ⛵ [CrowPanel P4 7"/9"/10,1" NMEA2K Boots-Edition](https://github.com/cyclemat/simple-open-camper/wiki/NMEA2000-Boote) – eigene Firmware für Boote (NMEA 2000, Bootsinstrumente, Ankeralarm) | ESP32-P4 | 1024 × 600 | *Beta* |
| [Elecrow CrowPanel Advanced 5"](https://github.com/cyclemat/simple-open-camper/wiki/Board-CrowPanel-Advanced-5-P4) | ESP32-P4 | 800 × 480 | *Beta* |
| [Waveshare P4 rund 4"](https://github.com/cyclemat/simple-open-camper/wiki/Board-Waveshare-P4-4C) | ESP32-P4 | 720 × 720 | *Beta* |
| [Waveshare ESP32-P4-WIFI6 ohne Display](https://github.com/cyclemat/simple-open-camper/wiki/Board-Waveshare-P4-WIFI6) – Bedienung über Weboberfläche, App und Zusatzdisplays, 25 freie GPIOs | ESP32-P4 | – | *Beta* |
| [Guition JC1060P470 7"](https://github.com/cyclemat/simple-open-camper/wiki/Board-Guition-JC1060P470) | ESP32-P4 | 1024 × 600 | *Beta* |
| [Guition JC8012P4A1 10,1"](https://github.com/cyclemat/simple-open-camper/wiki/Board-Guition-JC8012P4A1) | ESP32-P4 | 1280 × 800 | *Beta* |
| [Waveshare 7B](https://github.com/cyclemat/simple-open-camper/wiki/Board-Waveshare-7B) | ESP32-S3 | 1024 × 600 | getestet |
| [Waveshare 4.3B](https://github.com/cyclemat/simple-open-camper/wiki/Board-Waveshare-43B) | ESP32-S3 | 800 × 480 | *Beta* |
| [Waveshare 7" ohne B](https://github.com/cyclemat/simple-open-camper/wiki/Board-Waveshare-7-800) | ESP32-S3 | 800 × 480 | *Beta* |
| [Elecrow CrowPanel Advance 7" (S3)](https://github.com/cyclemat/simple-open-camper/wiki/Board-CrowPanel-Advance-7-S3) | ESP32-S3 | 800 × 480 | *Beta* |
| [Elecrow CrowPanel 1,46" rund](https://github.com/cyclemat/simple-open-camper/wiki/Board-CrowPanel-146) | ESP32-S3 | 360 × 360 | getestet |
| [Freenove 2,8" Touch](https://github.com/cyclemat/simple-open-camper/wiki/Board-Freenove-28) | ESP32-S3 | 320 × 240 | *Beta* |

*Beta* = eingebaut, aber noch nicht an echter Hardware getestet. Vergleich mit Vor- und Nachteilen:
[Panels und Voraussetzungen](https://github.com/cyclemat/simple-open-camper/wiki/Panels-und-Voraussetzungen) ·
Pinbelegung je Board: [Board-Infos](https://github.com/cyclemat/simple-open-camper/wiki/Board-Infos).

## 📦 Loslegen

1. **[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)** in Chrome oder Edge am PC öffnen, das
   Panel per USB anschließen, Gerät wählen und **„Komplett (neu einrichten)“** aufspielen.
2. Das Panel führt durch die Einrichtung (WLAN). Panels ohne Einstellungsmenü öffnen ein eigenes WLAN mit
   Einrichtungsseite unter **4.3.2.1**.
3. Im Browser `http://<panel>/` öffnen und ein eigenes **Zugangspasswort** festlegen (ab Werk `panelsat`).
4. Geräte und Kacheln im Editor anlegen – alles Weitere steht im **[Handbuch](https://github.com/cyclemat/simple-open-camper/wiki)**.

Updates später über die Weboberfläche oder mit **„Nur Firmware (Update)“** im Online-Flasher – die Einstellungen
bleiben. Selbst bauen mit PlatformIO: [Installation](https://github.com/cyclemat/simple-open-camper/wiki/Installation) ·
[Konfiguration](https://github.com/cyclemat/simple-open-camper/wiki/Konfiguration).

Läuft etwas nicht? Die **[Diagnose-Seite](https://cyclemat.github.io/simple-open-camper/diagnose/)** (Chrome/Edge, USB)
zeigt das Log, erkennt Abstürze und erstellt einen Bericht, den du ans Issue hängen kannst – private Angaben werden
dabei unkenntlich gemacht.

## 🚧 Beta – Tester willkommen

Vieles ist nach offenen Protokollbeschreibungen gebaut, aber **noch nicht an echter Hardware getestet** – im Wiki
mit *(Beta)* gekennzeichnet. Rückmeldungen, Logs und Ideen sind sehr willkommen:

- 💬 **[Discord](https://discord.gg/wvPvU5Mc6G)** – Hilfe auf Deutsch in `#hilfe`, Austausch, Einbau-Fotos, Beta-Tests
- 🐞 Bestätigte Fehler als **[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues)** – Hilfe zum Log:
  [Fehlersuche](https://github.com/cyclemat/simple-open-camper/wiki/Fehlersuche)
- 📝 Änderungen von Version zu Version: **[CHANGELOG.md](CHANGELOG.md)**
- Pull Requests sind willkommen – siehe [CONTRIBUTING.md](CONTRIBUTING.md)

---

## ❤ Support & Spenden

Das Projekt entsteht in der Freizeit. Wenn es dir hilft, freue ich mich über einen Kaffee:

**[☕ PayPal – CycleMat unterstützen](https://paypal.me/cyclemat)**

**Hardware hilft genauso:** Neue Panels, Sensoren und Victron-Geräte kann ich nur einbauen und testen, wenn ich sie hier habe. Wer das Projekt so unterstützen möchte: **[🎁 Meine Wunschliste bei Amazon](https://www.amazon.de/hz/wishlist/ls/V9DTDQH5OGB7)**

**Alte Hardware gesucht:** Ausgemusterte oder defekte Bedienteile, E-Blocks, Heizungen, Sensoren oder Batteriewächter helfen, Geräte am Leben zu halten, die der Hersteller nicht mehr unterstützt: **[🔧 Alte Hardware – Legacy-Support](https://github.com/cyclemat/simple-open-camper/wiki/Alte-Hardware)**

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
