# 🛰️ Sensoren und Schalter am Satelliten anschließen

**Einstellungen → Geräte → [Satelliten](Satelliten)**

Alle Sensoren und Schalter kommen an die GPIOs des Satelliten. Welche Pins dein Chip frei hat, zeigt das Web-IF des
Satelliten; es warnt bei Startpins, Boot-Taste, LED und doppelter Belegung. **Die GPIOs vertragen nur 3,3 V** –
12 V nie direkt an einen Pin.

**Temperaturfühler DS18B20** – bis 8 Fühler parallel an einem GPIO. Zwischen 3,3 V und der Datenleitung gehört ein
**4,7-kΩ-Widerstand** (einmal, nicht je Fühler). Im Web-IF GPIO wählen, **Fühler suchen**, je Fühler Name und
Korrektur eintragen.

![DS18B20 am Satelliten](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ds18b20.svg)

**Tanksonden** – je Sonde ein GPIO, die Masse-Stange an GND (oder an einen eigenen GPIO). Kein Widerstand nötig, die
Pull-ups sind im Chip. Details: [Tanksonden](Satelliten-Tanksonden).

![Tanksonden am Satelliten](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_tanksonden.svg)

**Füllstandssensoren XKC-Y25-NPN** *(Beta)* – kontaktlos außen am Tank: braun an +5…24 V, blau an GND, gelb an
einen GPIO (interner Pull-up). Nie mehr als 3,3 V am GPIO – vorher nachmessen. Details: [Tanksonden](Satelliten-Tanksonden#kontaktlose-füllstandssensoren-xkc-y25-npn-beta).

**Relais, Taster, Analog** – Relais-Modul an einen GPIO (Versorgung des Moduls meist 5 V), Kontakt oder Taster
zwischen GPIO und GND (Pull-up intern), Spannungen über einen Spannungsteiler an einen Analog-Pin (ADC1, siehe
[Chips und Platinen](Satelliten-Platinen)). Im Web-IF trägst du für Analog zwei Punkte ein (mV → Wert), z. B. 0 mV = 0 V und 2600 mV = 15 V.

![Relais, Taster und Analog am Satelliten](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ein_ausgaenge.svg)

**Lagesensor MPU-6050 (Wasserwaage)** – an I²C (SDA/SCL), Bild und Einrichtung auf der Seite
**[Wasserwaage](Wasserwaage)**.

![MPU-6050 am Satelliten](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_wasserwaage.svg)

---

← Zurück zu [Satelliten](Satelliten)
