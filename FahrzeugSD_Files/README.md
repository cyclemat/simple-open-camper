# Fahrzeug-CAN – Dateien für die SD-Karte / Vehicle CAN – files for the SD card

**Deutsch** · [English](#english)

Das Panel liest Zündung, Motor, Türen, Heckklappe, Handbremse, Rückwärtsgang und ein paar Werte (Drehzahl,
Geschwindigkeit, Tank, Kilometerstand, Außentemperatur) **mit** – vom CAN-Bus des Basisfahrzeugs. Es **sendet nie**
etwas auf den Fahrzeugbus. Welche CAN-Nachricht was bedeutet, steht in diesen Dateien – je Hersteller eine.

> **Beta – an keinem Fahrzeug getestet.** Die Signale stammen aus [opendbc](https://github.com/commaai/opendbc)
> (MIT-Lizenz, siehe `LICENSE-opendbc.txt`) und beschreiben meist den Antriebs- bzw. Kamera-CAN. Am OBD-Stecker
> sperrt bei vielen Fahrzeugen ein Gateway – dann kommt dort nichts an. Für die typischen Wohnmobil-Basisfahrzeuge
> gibt es in opendbc **keine** Daten. **Ausnahme: `fiat.txt`** (Fiat Ducato, Citroën Jumper, Peugeot Boxer X250/X290) –
> von Hand aus zwei am Fahrzeug gemessenen Projekten übertragen:
> [rene-o/x290-body-can](https://github.com/rene-o/x290-body-can) (MIT, Signalkarte CC BY 4.0) und
> [danderik88/fiat-ducato-x250-wican](https://github.com/danderik88/fiat-ducato-x250-wican) (MIT). Für Sprinter,
> Transit, Master und Daily ist der **Mitschnitt-Assistent** da. Ergebnisse gern als Issue einsenden, dann kommen sie
> hier hinein.

### So geht's

1. Alle `.txt`-Dateien dieses Ordners auf die SD-Karte des Panels nach **`/panel/fahrzeug/`** kopieren
   (den Ordner legt das Panel beim Start an, wenn eine Karte steckt).
2. Weboberfläche → **Einstellungen → Fahrzeug → Fahrzeug-CAN**: einschalten, Hersteller und Typ wählen.
3. Die Werte stehen in der Geräteliste unter **„Fahrzeug“** (Kacheln, Regeln, Alarmanlage).

Das Panel legt neben jeder Datei eine `.idx`-Datei an (Index, wird bei Änderungen neu erzeugt) und lädt nur den Block
des gewählten Typs – der Rest der Datei kostet keinen Arbeitsspeicher.

### Dateiformat

UTF-8, Felder mit `|` getrennt, `#` = Kommentar.

```
H|<Herstellername für die Auswahl>
T|<typ-schlüssel>|<Anzeigename>|<Bitrate kbit/s>|<Hinweis zum Abgriff>
S|<punkt>|<Kennung hex>|<Startbit>|<Länge>|<Art>|<Bedingung>                 (Ein/Aus-Punkte)
S|<punkt>|<Kennung hex>|<Startbit>|<Länge>|<Art>|<Faktor>|<Offset>[|<ungültig ab>]   (Werte)
```

- S-Zeilen gehören zur T-Zeile darüber. Kennung mit 8 Stellen oder größer als `7FF` = 29-Bit-Kennung.
- Startbit/Länge wie in einer DBC-Datei. Art `i` = Intel (little endian, DBC `@1`), `m` = Motorola (big endian,
  DBC `@0`), Zusatz `s` = mit Vorzeichen.
- Bedingung `=1`, `!0`, `>3`, `<2`: erfüllt heißt **offen** (Türen, Klappen) bzw. **an** (Zündung, Motor, …).
- Wert = Rohwert × Faktor + Offset. „ungültig ab“: Rohwerte ab dieser Zahl werden verworfen (Fehler-/Init-Codes).
- Bitraten: 50, 100, 125, 250, 500, 1000 kbit/s.

| Punkt | Bedeutung | | Punkt | Bedeutung |
|---|---|---|---|---|
| `zuendung` | Zündung an | | `drehzahl` | Drehzahl (1/min) |
| `motor` | Motor läuft (ohne Signal: Drehzahl > 300) | | `tempo` | Geschwindigkeit (km/h) |
| `tuer_fl` / `tuer_fr` | Fahrer-/Beifahrertür offen | | `tank` | Tank (%) |
| `tuer_hl` / `tuer_hr` | hintere Türen offen | | `tank_l` | Tankinhalt (l) |
| `schiebe_l` / `schiebe_r` | Schiebetür links/rechts offen | | `km` | Kilometerstand |
| `heck` | Heckklappe / Hecktüren offen | | `aussen` | Außentemperatur (°C) |
| `haube` | Motorhaube offen | | `kuehlwasser` | Kühlwasser (°C) |
| `verriegelt` | Zentralverriegelung zu | | `spannung` | Bordspannung (V) |
| `handbremse` | Handbremse angezogen | | | |
| `rueckwaerts` | Rückwärtsgang | | | |

### Eigene Fahrzeuge: `eigene.txt`

Der **Mitschnitt-Assistent** (Weboberfläche bei Fahrzeug-CAN, oder seriell `fahrzeug`) findet Ein/Aus-Signale selbst:
Ruhe aufnehmen → Aktion (z. B. Fahrertür öffnen) → rückgängig machen → das Panel zeigt die Bits, die genau dabei
umgesprungen sind. „Übernehmen“ schreibt eine S-Zeile in `/panel/fahrzeug/eigene.txt` (Typ „Eigenes Fahrzeug“).
Werte wie Drehzahl oder Tempo findet der Assistent nicht – die müssen von Hand eingetragen werden.

### Neu erzeugen

`python tools/opendbc_export.py` holt die DBC-Dateien von GitHub und schreibt die Dateien hier neu. Welche Signale
welchem Punkt entsprechen, steht in der Tabelle `TYPES` im Skript.

**Satelliten** haben keine SD-Karte: Dort stecken diese Dateien fest in der Firmware (`src/vehcan_emb.h`). Nach jeder
Änderung in diesem Ordner `python tools/make_vehcan_files.py` laufen lassen und `src/vehcan_emb.h` mit committen.

---

## English

The panel **listens** to the CAN bus of the base vehicle for ignition, engine, doors, tailgate, handbrake, reverse gear
and a few values (RPM, speed, fuel, odometer, outside temperature). It **never sends** anything on the vehicle bus.
These files (one per manufacturer) tell it which CAN message means what.

> **Beta – not tested on any vehicle.** Signals come from [opendbc](https://github.com/commaai/opendbc) (MIT licence,
> see `LICENSE-opendbc.txt`) and mostly describe the powertrain/camera CAN. On many vehicles a gateway blocks them at
> the OBD port. For typical motorhome base vehicles opendbc has **no** data. **Exception: `fiat.txt`** (Fiat Ducato,
> Citroën Jumper, Peugeot Boxer X250/X290), transferred by hand from two projects measured on real vehicles:
> [rene-o/x290-body-can](https://github.com/rene-o/x290-body-can) (MIT, signal map CC BY 4.0) and
> [danderik88/fiat-ducato-x250-wican](https://github.com/danderik88/fiat-ducato-x250-wican) (MIT). For Sprinter,
> Transit, Master and Daily use the **capture assistant** and please send results as an issue.

**How to:** copy all `.txt` files to **`/panel/fahrzeug/`** on the panel's SD card, then web interface →
**Settings → Vehicle → Vehicle CAN**: switch on, pick manufacturer and type. Values appear in the device list under
**“Fahrzeug”** (tiles, rules, alarm system). The panel creates an `.idx` file next to each file and loads only the
block of the selected type.

**Format** – see the German section above (`H`/`T`/`S` lines, DBC start bit/length, `i` = Intel/`@1`, `m` =
Motorola/`@0`, `s` = signed; condition true means *open* for doors/lids and *on* for ignition, engine …; value = raw ×
factor + offset). Point names are listed in the table above.

**Own vehicles:** the capture assistant (web interface, or serial command `fahrzeug`) records a quiet phase, then an
action (e.g. open the driver door) and its undo, and lists the bits that changed exactly with it. “Apply” writes an S
line to `/panel/fahrzeug/eigene.txt`. It finds on/off signals only, not values like RPM.

**Regenerate:** `python tools/opendbc_export.py`. **Satellites** have no SD card – these files are built into their
firmware (`src/vehcan_emb.h`): after any change here run `python tools/make_vehcan_files.py` and commit that file too.
