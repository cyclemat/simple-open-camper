# Sensoren (BTHome, Ruuvi, SwitchBot, Thetford)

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

### 🚽 Thetford iNDUS *(Beta, ungetestet)*

- Sanitärsystem mit Grau-/Schwarzwassertank. Das Panel liest per Bluetooth die **Füllstände** (auch Frischwasser mit
  Wandler-Modul), **Meldungen im Klartext** (Tank voll, Kartusche leer, Frost …), Kartuschen, Versorgungsspannung und
  die Tage bis zum Entleeren. Nur lesen – nichts schalten.
- Das Panel verbindet sich jede Minute kurz; die Thetford-App kann dazwischen verbinden.
- Einrichten: an der iNDUS **beide Spültasten 5 s halten** (blaue LED blinkt), dann im Editor unter
  **Einstellungen → Sensoren → Sensoren suchen**.

---

## Sensoren per Kabel (über einen Satelliten)

Temperaturfühler, Tanksonden, Kontakte, Analogwerte und der Lagesensor für die Wasserwaage hängen nicht am Panel,
sondern an einem **[Satelliten](Satelliten)** – einem kleinen ESP32 irgendwo im Fahrzeug. Wie man sie anschließt:
**[Satelliten: Anschließen](Satelliten#anschließen-mit-bildern)**.

| Sensor | Bild |
|---|---|
| DS18B20-Temperaturfühler | [sat_ds18b20.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ds18b20.svg) |
| Tanksonden | [sat_tanksonden.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_tanksonden.svg) |
| Relais, Taster, Analog | [sat_ein_ausgaenge.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ein_ausgaenge.svg) |
| MPU-6050 (Wasserwaage) | [Wasserwaage](Wasserwaage) |

Die **Wasserwaage** hat eine eigene Seite: **[Wasserwaage](Wasserwaage)**.
