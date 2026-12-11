# 📡 Sensoren

**Einstellungen → Sensoren** am Panel · Reiter **Sensoren** im Editor

## Bedienung

- **Sensoren → Sensoren suchen** (am Panel) bzw. im Editor die **[Bluetooth-Suche](Bluetooth-Suche)**, gefundenen Sensor
  hinzufügen, Kachel aufs Panel ziehen.
- Verschlüsselte Sensoren: Schlüssel ins Feld **PIN / Passwort** eintragen.
- Die meisten Sensoren senden offen – das Panel hört nur mit, die App des Herstellers bleibt nutzbar.

## Unterstützte Geräte

| Gerät | Anbindung | Stand |
|---|---|---|
| [BTHome](Sensor-BTHome) (Shelly BLU, Xiaomi mit pvvx …) | Bluetooth, nur mithören | Beta, ungetestet |
| [Ruuvi und SwitchBot](Sensor-Ruuvi-SwitchBot) | Bluetooth, nur mithören | Beta, ungetestet |
| [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) (Govee, Inkbird, Xiaomi mit Bindkey, BM2, Junctek, LevelMate, Xantrex, SkyRC, Berger/HY) | Bluetooth | Beta, ungetestet |
| [Thetford iNDUS](Sensor-Thetford-iNDUS) | Bluetooth, kurze Verbindung | Beta, ungetestet |
| [Simarine STRx-Tanksensoren](Gas-Simarine) | Bluetooth, nur mithören | STR1 getestet, STR2/STR3 Beta |

## Sensoren am Kabel direkt am Panel *(ab 0.2.35, Beta, ungetestet)*

Dieselben Sensoren wie am Satelliten lassen sich auch direkt ans Panel hängen: **Einstellungen → Sensoren → Sensoren am
Kabel** → „+ Sensor“. Jeder Wert erscheint als eigenes Gerät unter „Sensoren“ (Kacheln, Regeln, Home Assistant). Ab Werk
ist kein Sensor eingerichtet; gemessen wird erst, wenn einer eingetragen ist.

| Typ | Anschluss |
|---|---|
| Klima: BME280/BMP280, SHT3x/4x, AHT20, SCD40/41 (CO₂) | I²C |
| Strom: INA219/INA226 · genaue Spannungen: ADS1115 | I²C |
| **MPU-6050** (Neigung für die [Wasserwaage](Wasserwaage)) | I²C |
| DHT22 · HX711-Wägezelle · Durchfluss (YF-S201) | GPIO |
| **DS18B20**-Temperaturfühler (bis 4 an einem Pin, 4,7 kΩ an 3,3 V) | GPIO (1-Wire) |
| **Analogeingang** (Spannung, über zwei Punkte frei umrechnen, eigene Einheit) | Analog-Pin |
| Tank: Ultraschall, Schwimmer mit Widerstandsgeber, Schwimmerschalter | GPIO / Analog-Pin |
| **Tank: Sonden** – Stangen je GPIO, kontaktlose XKC-Y25 oder Widerstandsleiter an einem Analog-Pin (alle 60 s gemessen) | GPIO / Analog-Pin |
| **Kontakt / Eingang** – Tür, Fenster, Schalter, Taster gegen GND (Anzeige „zu/offen“ oder „an/aus“). Spannungen wie 12 V nur über Optokoppler! | GPIO |

- **CrowPanel P4:** I²C-Sensoren an den I²C-Stecker **J13** (HY2.0: 1 SCL, 2 SDA, 3 3,3 V, 4 GND) – SDA/SCL leer lassen.
  Oder eigene Pins eintragen (zweiter Bus).
- **S3-Panels:** I²C an zwei freien GPIOs. Welche Pins frei sind, steht auf der Wiki-Seite des Boards – belegte Pins von
  Display, Touch, SD-Karte oder Funkchip stören das Panel.
- Nicht im runden 1,46″, im Freenove 2,8″ und in den Victron-Ausgaben (dort kein Platz bzw. keine freien Pins).

## Sensoren per Kabel (über einen Satelliten)

Temperaturfühler, Tanksonden, Kontakte, Analogwerte und der Lagesensor für die Wasserwaage können auch an einem
**[Satelliten](Satelliten)** hängen – einem kleinen ESP32 irgendwo im Fahrzeug, praktisch, wenn der Sensor weit weg vom
Panel sitzt. Wie man sie anschließt: **[Satelliten: Anschließen](Satelliten-Anschliessen)**.

| Sensor | Bild |
|---|---|
| DS18B20-Temperaturfühler | [sat_ds18b20.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ds18b20.svg) |
| Tanksonden | [sat_tanksonden.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_tanksonden.svg) |
| Relais, Taster, Analog | [sat_ein_ausgaenge.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ein_ausgaenge.svg) |
| MPU-6050 (Wasserwaage) | [Wasserwaage](Wasserwaage) |

Die **Wasserwaage** hat eine eigene Seite: **[Wasserwaage](Wasserwaage)**.

---

← Zurück zur [Startseite](Home)
