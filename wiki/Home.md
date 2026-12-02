# Simple Open Camper – Handbuch

Bedienpanel für Wohnmobil und Wohnwagen: Licht, Gas, Heizung und Batterie auf einem Bildschirm – per MQTT, Bluetooth, Zigbee und Kabel.

<h2 align="center"><a href="https://cyclemat.github.io/simple-open-camper/flasher/">⚡ Zum Online-Flasher ⚡</a></h2>
<p align="center">Firmware für Panels, Satelliten und Zubehör per USB direkt aus Chrome oder Edge aufspielen – ohne Download, ohne Installation.</p>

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

### Start
- [Funktionen](Funktionen)
- [Panels und Voraussetzungen](Panels-und-Voraussetzungen)
- [Installation und Flashen](Installation)
- [Konfiguration (Module, Sprachen)](Konfiguration)

### Geräte
- [Gas und Tanks](Gas-und-Tanks)
- [Akkus, Power Stations, Victron und Votronic](Akkus-und-Victron)
- [Sensoren (BTHome, Ruuvi, SwitchBot) und Wasserwaage](Sensoren)
- [Heizung (Truma, Alde, Dieselheizung)](Heizung)
- [Truma CP Plus am LIN-Bus (Anleitung)](Truma-CP-Plus-LIN)
- [Truma Combi direkt ohne CP Plus (Anleitung, Beta)](Truma-Combi-direkt)
- [Truma iNet Box per Bluetooth (Anleitung, Beta)](Truma-iNet-Box)
- [Kühlbox und Kühlschrank](Kuehlbox)
- [Fahrzeug: Hymer und Hobby](Fahrzeug)
- [Shelly, ESPHome, Tasmota und WLED](Shelly-ESPHome-WLED)

### Satelliten und Displays
- [Satelliten](Satelliten)
- [RS485 und Modbus (Geräte per Kabel)](RS485)
- [Victron Edition (eigene Firmware)](Victron-Display)
- [GX Display Emulation (große, 800 × 480 und runde Panels)](GX-Display-Emulation)

### Bedienen und Fernzugriff
- [App „S.O.C. Live“ (Android)](App)
- [Live-Ansicht](Live-Ansicht)
- [Ton & Musik (P4)](Ton-und-Musik)
- [Tailscale – Fernzugriff](Tailscale)
- [Home Assistant](Home-Assistant)

### Technik
- [Kabelanschlüsse (LIN, CI-BUS, Zigbee-Modul)](Kabelanschluesse)
- [Startbild](Startbild)
- [Symbole für Kacheln (eingebaute und eigene)](Symbole)
- [Fehlersuche und Wartung](Fehlersuche)
- [REST-API](REST-API)

### Projekt
- [Quellen und Lizenzen](Quellen-und-Lizenzen)
- [Mitmachen und Unterstützen](Mitmachen)

---
[Code und fertige Firmware](https://github.com/cyclemat/simple-open-camper) · [Änderungen](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) · [English README](https://github.com/cyclemat/simple-open-camper/blob/main/README_EN.md)
