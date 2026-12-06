# 📡 Sensoren

**Einstellungen → Sensoren** am Panel · Reiter **Sensoren** im Editor

## Bedienung

- **Sensoren → Sensoren suchen**, gefundenen Sensor hinzufügen, Kachel aufs Panel ziehen.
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

## Sensoren per Kabel (über einen Satelliten)

Temperaturfühler, Tanksonden, Kontakte, Analogwerte und der Lagesensor für die Wasserwaage hängen nicht am Panel,
sondern an einem **[Satelliten](Satelliten)** – einem kleinen ESP32 irgendwo im Fahrzeug. Wie man sie anschließt:
**[Satelliten: Anschließen](Satelliten-Anschliessen)**.

| Sensor | Bild |
|---|---|
| DS18B20-Temperaturfühler | [sat_ds18b20.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ds18b20.svg) |
| Tanksonden | [sat_tanksonden.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_tanksonden.svg) |
| Relais, Taster, Analog | [sat_ein_ausgaenge.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ein_ausgaenge.svg) |
| MPU-6050 (Wasserwaage) | [Wasserwaage](Wasserwaage) |

Die **Wasserwaage** hat eine eigene Seite: **[Wasserwaage](Wasserwaage)**.

---

← Zurück zur [Startseite](Home)
