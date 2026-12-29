# Simple Open Camper – Handbuch

<p align="center"><img src="https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/assets/banner.png" alt="Simple Open Camper (S.O.C.) – Touch-Panel für den Camper" width="100%"></p>

<p align="center"><b>🇩🇪 Deutsch</b> &nbsp;·&nbsp; <a href="EN-Home">🇬🇧 English manual</a></p>

Bedienpanel für Wohnmobil und Wohnwagen: Licht, Gas, Heizung und Batterie auf einem Bildschirm – per MQTT, Bluetooth, Zigbee und Kabel.

<h2 align="center"><a href="https://cyclemat.github.io/simple-open-camper/flasher/">⚡ Zum Online-Flasher ⚡</a></h2>
<p align="center">Firmware für Panels, Satelliten und Zubehör per USB direkt aus Chrome oder Edge aufspielen – ohne Download, ohne Installation.</p>
<p align="center">🖥️ <a href="https://cyclemat.github.io/simple-open-camper/simulator/">Simulator</a> – das Panel im Browser ausprobieren (Victron, Heizung, Wasserwaage, Wetter, Grundriss, E-Block, Alarmanlage mit Beispieldaten)</p>
<p align="center">💬 <a href="https://discord.gg/wvPvU5Mc6G">Discord</a> – Hilfe, Austausch, Beta-Tests</p>

Ein Bordpanel mit Touch-Bildschirm für Wohnmobil und Wohnwagen – alles Wichtige an einer Stelle: Es **steuert die
Heizung** (Truma, Alde, Dieselheizung), zeigt **Akkus, Victron- und GX-Geräte** – auf Wunsch als ganze Seite wie ein
Victron-GX-Display –, liest **Gas und Tanks**, regelt **Kühlboxen** und schaltet **Licht und Verbraucher** – ohne Home
Assistant dazwischen. Das Layout baust du im Browser-Editor, den das Panel selbst ausliefert.
Alle Funktionen im Einzelnen: [Funktionen](Funktionen) · alle Geräte mit Hersteller und Anbindung:
[Unterstützte Geräte](Unterstuetzte-Geraete).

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

## Inhalt

Das Handbuch ist so aufgebaut wie die Weboberfläche des Panels: erst die Einrichtung, dann die Einstellungen in der
Reihenfolge der Reiter, danach die Regeln und das Anschließen der Sensoren.

### Start
- [Funktionen](Funktionen)
- [Unterstützte Geräte und Hersteller](Unterstuetzte-Geraete)
- [Panels und Voraussetzungen](Panels-und-Voraussetzungen)
- [Board-Infos – Pinbelegung und Anschlüsse je Board](Board-Infos)
- [Installation und Flashen](Installation)
- [Weboberfläche – Überblick](Weboberflaeche)

### Einstellungen – gegliedert wie das Menü des Panels

Jeder Menüpunkt hat eine Seite mit der Bedienung und der Liste der unterstützten Geräte; darunter je Gerät eine eigene Seite.

- **Netzwerk**
  - [Bedienung: WLAN und Zugang](Netzwerk)
  - [Tailscale – Fernzugriff](Tailscale)
  - [Home Assistant](Home-Assistant)
  - [Nachrichten aufs Handy (ntfy)](Regeln#nachrichten-aufs-handy-ntfy)
  - [Mobilfunk-Modem (LTE)](Mobilfunk-Modem)
  - [Meshtastic (LoRa)](Meshtastic)
- **MQTT**
  - [Bedienung: Broker](MQTT)
  - [ESPHome, Tasmota & Co.](ESPHome-Tasmota)
  - [WLED](WLED)
- **Anzeige**
  - [Bedienung](Anzeige)
  - [Startbild](Startbild)
  - [Symbole](Symbole)
- **Geräte**
  - Satelliten:
    - [Bedienung und Überblick](Satelliten)
    - [Chips und Platinen](Satelliten-Platinen)
    - [Einrichten](Satelliten-Einrichten)
    - [Anschließen (mit Bildern)](Satelliten-Anschliessen)
    - [Tanksonden](Satelliten-Tanksonden)
    - [IR-Satellit](Satelliten-IR)
    - [Neigung beruhigen (MPU-6050)](Satelliten-Neigung)
  - Zusatzdisplays:
    - [CYD 2,8"](Board-CYD)
    - [Rundes Panel 1,46"](Board-CrowPanel-146)
- **Gas/Heizung**
  - Gas und Tanks:
    - [Bedienung und Geräteliste](Gas-und-Tanks)
    - [Truma LevelControl](Gas-Truma-LevelControl)
    - [Mopeka](Gas-Mopeka)
    - [Senso4s](Gas-Senso4s)
    - [Gasolina](Gas-Gasolina)
    - [SkyRC PTS01 (Berger Gas)](Gas-SkyRC-PTS01)
    - [Simarine STRx](Gas-Simarine)
    - [Garnet SeeLevel](Gas-SeeLevel)
    - [AquaMeter (Wasser)](Gas-AquaMeter)
  - Heizung:
    - [Bedienung und Geräteliste](Heizung)
    - [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN)
    - [Truma Combi direkt](Truma-Combi-direkt)
    - [Truma LIN-Mitschnitt (Aventa)](Truma-LIN-Mitschnitt)
    - [Truma iNet Box](Truma-iNet-Box)
    - [Truma iNet X](Truma-iNet-X)
    - [Truma-Fehlertexte](Truma-Fehlertexte)
    - [Alde](Heizung-Alde)
    - [Dieselheizung](Heizung-Diesel)
    - [Autoterm / Planar](Heizung-Autoterm)
    - [Webasto (W-Bus)](Heizung-Webasto)
    - [Truma Trumatic C (Bedienteil-Ersatz)](Heizung-Trumatic-C)
  - [Klimaanlage](Klimaanlage) (Truma Aventa, Dometic FreshJet, Gree, MaxxFan)
- **[Bluetooth-Suche](Bluetooth-Suche)**
- **Victron**
  - [Bedienung und Geräteliste](Victron)
  - [Victron per Bluetooth](Victron-Bluetooth)
  - [Cerbo GX](Victron-Cerbo-GX)
  - [An Victron GX senden](Victron-An-GX-senden)
  - [GX Display Emulation](GX-Display-Emulation)
  - [Victron Edition (eigene Firmware)](Victron-Display)
- **[Votronic](Votronic)**
- **RS485 / CAN**
  - [RS485 und Modbus](RS485)
  - [Solar/Wechselrichter (EPEVER, SRNE)](Solar-Modbus)
  - [CAN-Bus](CAN-Bus)
    - [CAN-Brücke (wer sendet was?)](CAN-Bruecke)
    - [RV-C](Fahrzeug-RV-C)
    - [Swift / Sterling](Fahrzeug-Swift-Sterling)
    - [Mastervolt MasterBus](Fahrzeug-Mastervolt-MasterBus)
    - [Mastervolt Mass Combi (seriell)](Fahrzeug-Mastervolt-Mass-Combi)
    - [NMEA 2000 (Boots-Edition)](NMEA2000-Boote)
- **Akkus (BMS)**
  - [Bedienung und Geräteliste](Akkus)
  - Per Bluetooth:
    - [ANT](Akku-ANT)
    - [CS-BATTERIES](Akku-CS-BATTERIES)
    - [Daly / Bulltron](Akku-Daly-Bulltron)
    - [Eco-Worthy](Akku-Eco-Worthy)
    - [Berger](Akku-Berger)
    - [JBD / Xiaoxiang](Akku-JBD)
    - [JK-BMS](Akku-JK)
    - [LiTime / Redodo / PowerQueen](Akku-LiTime)
    - [Liontron](Akku-Liontron)
    - [Offgridtec](Akku-Offgridtec)
    - [Power Quarry / Shentec](Akku-Power-Quarry)
    - [PowerBoozt / Wattstunde Nova](Akku-PowerBoozt)
    - [Renogy](Akku-Renogy)
    - [SmartBat](Akku-SmartBat)
    - [Super B](Akku-Super-B)
    - [Vatrer](Akku-Vatrer)
    - [WattCycle](Akku-WattCycle)
    - [Wattstunde](Akku-Wattstunde)
  - Per Kabel:
    - [Akku am CAN-Bus](Akku-CAN-Bus)
    - [Akku am RS485-Kabel](Akku-RS485)
- **Power Stations**
  - [Bedienung und Geräteliste](Power-Stations)
  - [Allpowers](PS-Allpowers)
  - [Anker SOLIX](PS-Anker-SOLIX)
  - [Bluetti](PS-Bluetti)
  - [BrightEMS (Fossibot, AFERIY …)](PS-BrightEMS)
  - [EcoFlow](PS-EcoFlow)
  - [Renogy](PS-Renogy)
- **Sensoren**
  - [Bedienung und Geräteliste](Sensoren)
  - [BTHome](Sensor-BTHome)
  - [Ruuvi und SwitchBot](Sensor-Ruuvi-SwitchBot)
  - [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth)
  - [Thetford iNDUS](Sensor-Thetford-iNDUS)
  - [Simarine-Tanksensoren](Gas-Simarine)
  - [AquaMeter-Wasserzähler](Gas-AquaMeter)
- **[Kühlbox](Kuehlbox)**
- **Fahrzeug**
  - [Bedienung und Geräteliste](Fahrzeug)
  - [Hymer Connect](Fahrzeug-Hymer)
  - [Hobby](Fahrzeug-Hobby)
  - [CARAWATER-Wasserpumpe](Wasserpumpe-CARAWATER)
  - [Lippert OneControl](Fahrzeug-Lippert-OneControl)
  - [RV-C (Wohnmobil-CAN)](Fahrzeug-RV-C)
  - [Swift / Sterling (Sargent-CAN)](Fahrzeug-Swift-Sterling)
  - [Mastervolt MasterBus](Fahrzeug-Mastervolt-MasterBus)
  - [Mastervolt Mass Combi (seriell)](Fahrzeug-Mastervolt-Mass-Combi)
  - [Starlink](Fahrzeug-Starlink)
  - [GPS-Empfänger](Fahrzeug-GPS)
  - [Fahrzeug-CAN (Türen, Motor)](Fahrzeug-CAN)
  - [Fahrzeug-CAN mitschneiden](Fahrzeug-CAN-Mitschnitt)
  - [Wetter](Fahrzeug-Wetter)
- **E-Blocks**
  - [Überblick](E-Blocks)
  - [CBE DS-300 (I²C, P4)](E-Block-CBE-DS300)
  - [Nordelettronica (RS485)](E-Block-Nordelettronica)
- **[Shelly (BT)](Shelly-Bluetooth)**
- **[LED-Anzeigen (iPixel)](LED-Anzeige-iPixel)**
- **[Zigbee (Funkmodul)](Zigbee)**
- **[Wasserwaage](Wasserwaage)**
- **[Ton & Musik (P4)](Ton-und-Musik)**
- **[Alarmanlage](Alarmanlage)**
- **[Regeln](Regeln)**
- **[Sicherung](Weboberflaeche#sicherung)**
- **[Info](Weboberflaeche#info)**

### Anschließen
- [Kabelanschlüsse (LIN, CI-BUS, Zigbee-Modul)](Kabelanschluesse)
- [Sensoren am Satelliten (mit Bildern)](Satelliten-Anschliessen)
- [3D-Druck: Frontplatten für den Einbau](3D-Druck)

### Bedienen und Fernzugriff
- [App „S.O.C. Live“ (Android)](App)
- [Live-Ansicht](Live-Ansicht)
- [App für iPhone und iPad](iPhone)

### Technik
- [Konfiguration (Module, Sprachen)](Konfiguration)
- [Fehlersuche und Wartung](Fehlersuche)
- [REST-API](REST-API)

### Projekt
- [Quellen und Lizenzen](Quellen-und-Lizenzen)
- [Geräte ohne Unterstützung (und warum)](Nicht-unterstuetzte-Geraete)
- [Mitmachen und Unterstützen](Mitmachen)
- [Alte Hardware gesucht (Legacy-Support)](Alte-Hardware)

---
[Code und fertige Firmware](https://github.com/cyclemat/simple-open-camper) · [Änderungen](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) · [English](EN-Home)
