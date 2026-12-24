# 🏕️ Hobby (HobbyConnect-Box oder CI-BUS)

**Einstellungen → [Fahrzeug](Fahrzeug)** · Stand: *Beta, ungetestet* · Anbindung: Bluetooth oder Kabel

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
    Verdrahtung: [unten](#verkabelung-ci-bus).
- Die Werte erscheinen im Editor wie die Anschlüsse eines Satelliten **„Hobby“**; die Bordbatterie zusätzlich als
  **Batteriewächter-Kachel**. Am Panel legt **„Kacheln anlegen“** alles auf einmal an. Der **Hauptschalter** geht nur
  über das Kabel – Vorsicht, wenn das Panel selbst hinter dem Hauptschalter hängt.
- **Heizung, Boiler und Kühlschrank bedienen** *(seit 0.2.28, Beta)*:
  - **Heizungskachel** wie bei Truma/Alde: Heizung ein/aus, Solltemperatur, Boiler Eco (40 °C) / Heiß (60 °C) / Boost
    (70 °C) für die **Truma**. Hat das Fahrzeug statt der Truma eine Heizung am CI-BUS (z. B. **Alde**), steuert die
    Kachel Heizung, Soll, Boiler an/Boost, Gas an/aus und Elektro 1–3 kW. Die Kachel erscheint von selbst, sobald die
    Box bzw. das LSG die Heizung meldet; im Editor unter den Geräten („Heizung“, Hersteller Hobby).
  - **Kühlschrank:** Der Regler der Kachel **„Kühlschrank“** stellt die Stufe 1–5 ein (20 % je Stufe). Dazu vier
    Schalter **„Kühlschrank Auto / Gas / 12 V / 230 V“** für die Energiequelle (Ausschalten = zurück auf Auto) und
    **„Kühlschrank Nachtmodus“**.
  - **Dimmer** (ältere Box-Firmware mit `LIGHT_DIM0…4`): stufenlos über den Regler.
  - Die Befehle für Truma und Kühlschrank sind bei einem anderen Projekt an echter Hardware geprüft; die Heizung am
    CI-BUS (Alde) ist dort ungeprüft.
- `LIGHT_DUSCHE`/`LIGHT_WASCH` sind je nach Fahrzeug vertauscht – Kachel einfach umbenennen. Serieller Befehl `hobby`
  zeigt alle empfangenen Werte (auch unbekannte) – bitte bei anderen Modellen mitschicken.
- Protokoll: [`docs/protokolle/hobby_ble_cibus.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/hobby_ble_cibus.md).

## Verkabelung (CI-BUS)

![Anschlussplan Hobby CI-BUS](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/hobby_cibus.svg)

![D-Sub-9-Belegung am RS232-Wandler](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/hobby_db9.svg)

**D-Sub 9 am Wandler (Standard-RS232):** Wandler mit Stecker (male): TX vom LSG an Pin 2, RX an Pin 3, Masse an
Pin 5. Wandler mit Buchse (female): TX vom LSG an Pin 3, RX an Pin 2, Masse an Pin 5. Kommt nichts an: Pin 2 und 3 tauschen.

**Grundregeln**

- Die Pins des ESP32 vertragen nur **3,3 V**. Den Bus nie direkt anschließen: LIN (12 V) nur über einen
  **LIN-Transceiver** ([bei Amazon](https://link.amazon/B0iOdFabL)), CI-BUS (RS232, ±12 V) nur über einen **RS232-TTL-Wandler**.
- **Masse (GND)** von Panel, Wandler und Fahrzeug verbinden.
- **RX** des Panels an den **Ausgang** des Wandlers, **TX** des Panels an dessen **Eingang**. Kommt nichts an:
  RX und TX tauschen.
- Jedes Gerät braucht eine **eigene serielle Schnittstelle** (UART). UART0 ist für Log/USB reserviert.

| Gerät | Bus und Stecker | Wandler | Baud | Master | Einstellen |
|---|---|---|---|---|---|
| Hobby (CI-BUS) | RS232 am LSG, Kabelsatz „Bluetooth-Modul“ von Hobby | RS232-TTL-Wandler (MAX3232) | 115200 | LSG | am Panel: **Einstellungen → Fahrzeug** |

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

Freie Pins und Buchsen je Panel: [Kabelanschlüsse → Pins je Panel](Kabelanschluesse).

---

← Zurück zu [Fahrzeug](Fahrzeug)
