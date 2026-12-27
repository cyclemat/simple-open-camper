# 🛰️ Satelliten

**Einstellungen → Geräte → Satelliten** am Panel · Reiter **Satelliten** im Editor

Ein Satellit ist ein günstiger **ESP32**, den du irgendwo im Fahrzeug verbaust – am
Gaskasten, unter dem Bett beim Frischwassertank, im Technikfach. Er liest Bluetooth-Geräte und eigene Sensoren und
schickt die Werte ans Panel. Das spart im Panel Arbeitsspeicher und Funkzeit (Bluetooth und WLAN teilen sich dort
eine Antenne) und überbrückt Strecken, die Bluetooth allein nicht schafft.

## Themen

| Seite | Inhalt |
|---|---|
| [Chips und Platinen](Satelliten-Platinen) | unterstützte ESP32, ESP32-C3 mit OLED, 16-fach-Relaisplatine, Waveshare 8-Relais-Platine, 4-Kanal-MOSFET-Platine |
| [Einrichten](Satelliten-Einrichten) | Firmware aufspielen, per Knopf mit dem Panel verbinden, eigenes WLAN des Satelliten |
| [Anschließen (mit Bildern)](Satelliten-Anschliessen) | DS18B20, Tanksonden, Relais, Taster, Analog, MPU-6050 |
| [Tanksonden](Satelliten-Tanksonden) | Edelstahl-Stangen, Widerstandsleiter, Schutz gegen Korrosion, kontaktlose Sensoren XKC-Y25 |
| [IR-Satellit](Satelliten-IR) | IR-LEDs als Fernbedienung für MaxxFan, Truma Saphir u. a. *(Beta, seit 0.2.28)* |
| [Neigung beruhigen](Satelliten-Neigung) | Filterstufen für den MPU-6050 |
| [Wasserwaage](Wasserwaage) | was das Panel aus der Neigung macht |

## Was ein Satellit liest und schaltet

| Art | Umfang | Hinweise |
|---|---|---|
| ⛽ Truma LevelControl, 🛢️ Mopeka, ☀️ Victron | per Bluetooth | dieselben Module wie im Panel |
| 🔋 Akkus, Power Stations, Renogy, Sensoren *(Beta)* | per Bluetooth, bis 6 Geräte | dasselbe Akku-Modul wie im Panel: alle Werte, Power-Station-Ausgänge schaltbar. Nur ESP32-C3, -C5, -C6 und -S3 (beim klassischen ESP32 reicht der interne Speicher nicht) |
| 🔥 Dieselheizung, ❄️ Kühlbox *(Beta)* | per Bluetooth | am Panel bedienbar (Ein/Aus, Stufe bzw. Soll); gehört zum Akku-Modul, also nur ESP32-C3, -C5, -C6 und -S3 |
| 🔥 Heizung am LIN-Bus *(Beta)* | Truma CP Plus, Truma Combi direkt, Alde Compact | LIN-Transceiver ([bei Amazon](https://link.amazon/B0iOdFabL)) an einer seriellen Schnittstelle; am Panel Heizungskachel mit Bedienseite |
| 🧊 [Kühlschrank am CI-BUS](Kuehlbox) *(Beta, seit 0.2.66)* | Dometic RC10/RM/RML, Thetford, weitere Dometic-Geräte, Truma Aventa/Saphir | zweiter LIN-Transceiver; am Panel Werte unter dem Satelliten, Truma-Klima als Klima-Kachel (nicht an Display-Satelliten) |
| 🔥 [Truma Trumatic C](Heizung-Trumatic-C) *(Beta, seit 0.2.37)* | analoges Bedienteil ersetzen: Winter/Sommer/Aus, Raumtemperatur 5–30 °C, Boiler 40/60 °C, Lampen | Relais, PhotoMOS und Optokoppler am Bedienteil-Stecker X2; am Panel Heizungskachel |
| 💧 [Tanksonden](Satelliten-Tanksonden) | bis 4 Tanks, je bis 5 Sonden oder 8 Füllstandssensoren | Stangen verschiedener Länge oder kontaktlose Sensoren (XKC-Y25, Beta), jede mit eigener Prozentstufe |
| 🌡️ DS18B20 | bis 8 Fühler an einem GPIO | 1-Wire, Fühler per Knopf suchen, Korrektur je Fühler |
| 📈 Analog | bis 4 Eingänge (ADC1, siehe [Chips](Satelliten-Platinen)) | zwei Punkte zum Umrechnen von mV in den Wert |
| 📐 MPU-6050 (GY-521) – [Wasserwaage](Wasserwaage) | Neigung längs und quer | Nullpunkt per Knopf, [Beruhigung](Satelliten-Neigung) |
| 🔌 Schalter | bis 8 Ausgänge (Relais), 16 mit der Relaisplatine (`satellite-relay16`, 2× 74HC595), 8 mit der Waveshare 8-Relais-Platine (`satellite-relay8`) | aktiv Low wählbar, Zustand nach dem Start: aus / an / wie zuletzt |
| 🌈 Dimmer und Farblicht *(Beta)* | je Schalter wählbar: Dimmer (1 Kanal), Warm-/Kaltweiß (2), RGB (3), RGBW (4) | PWM-Ausgänge für MOSFET/LED-Treiber; am Panel Lampenfenster mit Farbrad bzw. Farbtemperatur, in Home Assistant als Licht mit Helligkeit (Relais bleiben Schalter) |
| 🔘 Eingänge | bis 8 Kontakte oder Taster | Pull-up und Umkehren wählbar |

## Zwei Wege zum Panel

Am Satelliten einzeln einschaltbar (ab Werk ist beides aus):

- **UDP** im WLAN direkt ans Panel (Port 47811, Rundruf oder feste Panel-IP) – **ohne Server**. Werte und
  Schaltbefehle sind mit dem gemeinsamen **Satelliten-Passwort** verschlüsselt (AES-CTR). Die Einrichtung
  [per Knopf](Satelliten-Einrichten) schaltet UDP automatisch ein.
- **MQTT** über einen Broker, mit **Home-Assistant-Discovery** – die Werte erscheinen dann auch in Home Assistant.
  Topics: `panelsat/<id>/sensor/<punkt>`, schalten mit `panelsat/<id>/switch/<punkt>/set` (`ON` / `OFF` / `TOGGLE`).

Bluetooth dient nur noch zum **Einrichten** – als Datenweg war es zu langsam. Auch die ausgewerteten
Bluetooth-Geräte (Truma, Mopeka, Victron, Akkus …) sind ab Werk aus: am Satelliten nur einschalten, was er lesen soll.

## Wie am Panel *(seit 0.2.27, Beta)*

Akkus, Power Stations, Heizungen und Kühlboxen am Satelliten erscheinen am
Panel wie eigene Geräte – gleiche Kacheln, alle Werte, und sie lassen sich dort bedienen (Ausgänge, Heizung,
Kühlbox). Die Befehle gehen über denselben Weg wie die Werte: per RS485 mit Quittung, per UDP verschlüsselt (jeder
Befehl wirkt nur einmal) bzw. per MQTT. Eingerichtet, umbenannt und entfernt werden diese Geräte in der
Weboberfläche des **Satelliten**; das Panel zeigt sie in seinen Einstellungen unter „An Satelliten“. Panel und
Satellit brauchen dafür beide mindestens 0.2.27.

Im Panel muss dafür `satellites = 1` unter `[features]` in der `platformio.ini` stehen (Standard).

---

← Zurück zur [Startseite](Home)
