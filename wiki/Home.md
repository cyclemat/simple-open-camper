# Simple Open Camper – Handbuch

Bedienpanel für Wohnmobil und Wohnwagen: Licht, Gas, Heizung und Batterie auf einem Bildschirm – per MQTT, Bluetooth, Zigbee und Kabel.

<h2 align="center"><a href="https://cyclemat.github.io/simple-open-camper/flasher/">⚡ Zum Online-Flasher ⚡</a></h2>
<p align="center">Firmware für Panels, Satelliten und Zubehör per USB direkt aus Chrome oder Edge aufspielen – ohne Download, ohne Installation.</p>
<p align="center">💬 <a href="https://discord.gg/wvPvU5Mc6G">Discord</a> – Hilfe, Austausch, Beta-Tests · 🇬🇧 <a href="EN-Home">English</a></p>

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

## Inhalt

Das Handbuch ist so aufgebaut wie die Weboberfläche des Panels: erst die Einrichtung, dann die Einstellungen in der
Reihenfolge der Reiter, danach die Regeln und das Anschließen der Sensoren.

### Start
- [Funktionen](Funktionen)
- [Panels und Voraussetzungen](Panels-und-Voraussetzungen)
- [Board-Infos – Pinbelegung und Anschlüsse je Board](Board-Infos)
- [Installation und Flashen](Installation)
- [Weboberfläche – Überblick](Weboberflaeche)

### Einstellungen – gegliedert wie das Menü der Weboberfläche
- Netzwerk: [Tailscale](Tailscale) · [Home Assistant](Home-Assistant) · [ntfy](Regeln#nachrichten-aufs-handy-ntfy)
- MQTT: [Shelly, ESPHome, Tasmota und WLED](Shelly-ESPHome-WLED)
- Anzeige: [Startbild](Startbild) · [Symbole](Symbole)
- Geräte: [Satelliten](Satelliten)
- Gas/Heizung: [Gas und Tanks](Gas-und-Tanks) · [Heizung](Heizung)
  - [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN)
  - [Truma Combi direkt (Beta)](Truma-Combi-direkt)
  - [Truma iNet Box (Beta)](Truma-iNet-Box)
  - [Truma-Fehlertexte im Klartext (Beta)](Truma-Fehlertexte)
- Victron · Votronic · Akkus · Power Stations: [Akkus und Victron](Akkus-und-Victron) · [GX Display Emulation](GX-Display-Emulation)
- RS485 / CAN: [RS485, Modbus und CAN](RS485)
- Sensoren: [Sensoren](Sensoren)
- Kühlbox: [Kühlbox](Kuehlbox)
- Fahrzeug: [Hymer und Hobby](Fahrzeug)
- Wasserwaage: [Wasserwaage](Wasserwaage)
- Ton & Musik: [Ton & Musik (P4)](Ton-und-Musik)
- Sicherung · Info: [Weboberfläche](Weboberflaeche#sicherung) · [Fehlersuche](Fehlersuche)

### Regeln
- [Regeln – Automatik im Panel](Regeln)

### Anschließen
- [Kabelanschlüsse (LIN, CI-BUS, Zigbee-Modul)](Kabelanschluesse)
- [Sensoren am Satelliten (mit Bildern)](Satelliten#anschließen-mit-bildern)

### Bedienen und Fernzugriff
- [App „S.O.C. Live“ (Android)](App)
- [Live-Ansicht](Live-Ansicht)
- [Victron Edition (eigene Firmware)](Victron-Display)

### Technik
- [Konfiguration (Module, Sprachen)](Konfiguration)
- [Fehlersuche und Wartung](Fehlersuche)
- [REST-API](REST-API)

### Projekt
- [Quellen und Lizenzen](Quellen-und-Lizenzen)
- [Mitmachen und Unterstützen](Mitmachen)

---
[Code und fertige Firmware](https://github.com/cyclemat/simple-open-camper) · [Änderungen](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) · [English](EN-Home)
