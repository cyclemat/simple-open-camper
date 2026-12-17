# 🚗 Fahrzeug-CAN: Türen, Zündung, Motor

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug, Abschnitt „Fahrzeug-CAN“) · Stand: *Beta, an keinem Fahrzeug
getestet* · Anbindung: CAN-Bus · seit 0.2.47 · Panels, seit 0.2.48 auch Satelliten ([siehe unten](#am-satelliten-seit-0248)) · nicht Victron Edition

Das Panel **liest** am CAN-Bus des Basisfahrzeugs mit: Zündung, Motor läuft, Türen, Schiebetüren, Heckklappe,
Motorhaube, Zentralverriegelung, Handbremse, Rückwärtsgang und ein paar Werte (Drehzahl, Geschwindigkeit, Tank,
Kilometerstand, Außen- und Kühlwassertemperatur, Bordspannung). Es **sendet nie** etwas auf den Fahrzeugbus – der
CAN-Baustein läuft dabei im reinen Mithör-Modus (bestätigt auch keine Nachrichten).

Die Werte erscheinen wie die Anschlüsse eines Satelliten **„Fahrzeug“**: als Kacheln, in Regeln und als Melder in der
[Alarmanlage](Alarmanlage) (offene Tür = Melder ausgelöst).

## Was du brauchst

- Ein Panel mit CAN-Anschluss (siehe [CAN-Bus](CAN-Bus)): CAN-Transceiver für 3,3 V, z. B. **SN65HVD230**, an zwei
  freien Pins. Für den Karosserie-CAN des Ducato besser ein TJA1055 (siehe unten).
- Eine **SD-Karte** im Panel mit den Fahrzeug-Dateien (siehe unten).
- Den Abgriff am Fahrzeug: CAN-H und CAN-L, dazu Masse. **Keinen Abschlusswiderstand** setzen (der Bus hat seine
  eigenen) – bei Modulen mit fest bestücktem 120-Ω-Widerstand diesen ablöten bzw. die Brücke öffnen.

> **Wichtig:** Der CAN-Anschluss des Panels gehört dann **dem Fahrzeug allein**. Ein [Akku am CAN-Bus](Akku-CAN-Bus)
> oder [RV-C](Fahrzeug-RV-C) gleichzeitig geht nicht – das sind andere Leitungen, und das Panel hat nur einen
> CAN-Anschluss. Alternative: das Fahrzeug-CAN an einem [Satelliten](#am-satelliten-seit-0248) – dann bleibt der
> CAN-Anschluss des Panels frei.

### Wo abgreifen?

| Stelle | Vorteil | Nachteil |
|---|---|---|
| OBD-Buchse (Pin 6 CAN-H, Pin 14 CAN-L, Pin 5 Masse) | leicht erreichbar | bei vielen neueren Fahrzeugen sperrt ein **Gateway** – dort kommt im Stand nichts oder nur Diagnose an |
| hinter dem Gateway (Komfort-/Karosserie-CAN, z. B. am Gateway selbst, am Lenkradschloss oder an der Kamera) | dort laufen die Türsignale | Verkleidung abbauen, Kabel suchen |

Die Hinweiszeile jedes Typs (in der Auswahl unter dem Typ) sagt, aus welchem Bus die Signale stammen.

## Dateien auf der SD-Karte

Welche CAN-Nachricht was bedeutet, steht in Textdateien – **eine je Hersteller**, darin die Typen bzw. Plattformen.
Sie liegen im Repo im Ordner
[FahrzeugSD_Files](https://github.com/cyclemat/simple-open-camper/tree/main/FahrzeugSD_Files).

1. Alle `.txt`-Dateien aus dem Ordner auf die SD-Karte nach **`/panel/fahrzeug/`** kopieren. Den Ordner legt das Panel
   beim Start selbst an (mit einer kurzen `LIESMICH.txt`), wenn eine Karte steckt.
2. Das Panel liest nur den Block des gewählten Typs und legt dafür neben jeder Datei einen Index (`.idx`) an – wie bei
   den Truma-Fehlertexten. Der Rest der Datei kostet keinen Arbeitsspeicher. Ändert sich eine Datei, wird der Index
   neu erzeugt.

| Datei | Hersteller | Typen |
|---|---|---|
| `fiat.txt` | Fiat Ducato, Citroën Jumper, Peugeot Boxer | X290 (2014 – ca. 2021), X250 (2006 – 2014) – siehe unten |
| `vw.txt` | VW, Audi, Seat, Skoda, Cupra | MQB, MLB, PQ |
| `ford.txt` | Ford | CGEA 1.2 Body-CAN (125 kbit/s), neuere Plattform HS-CAN |
| `psa.txt` | Peugeot, Citroën, DS, Opel | AEE2010 / EMP2 (u. a. Expert/Jumpy/Proace ab 2016) |
| `mercedes.txt` | Mercedes-Benz | E-Klasse W212 |
| `toyota.txt` | Toyota, Lexus | Antriebs-CAN, iQ |
| `hyundai-kia.txt` | Hyundai, Kia | C-CAN ab ca. 2015, i30 (2014) |
| `bmw.txt`, `mazda.txt`, `volvo.txt`, `mg.txt`, `jeep-chrysler.txt`, `byd.txt`, `tesla.txt` | | je ein bis zwei Typen |

Die Signale stammen aus [opendbc](https://github.com/commaai/opendbc) (MIT-Lizenz, Lizenztext liegt im Ordner) und
sind **ungeprüft**. Für die typischen Wohnmobil-Basisfahrzeuge gibt es dort keine Daten – außer für den Ducato
(`fiat.txt`, siehe unten). Für **Mercedes Sprinter, Ford Transit, Renault Master, Iveco Daily** ist der
Mitschnitt-Assistent da.

### Fiat Ducato, Citroën Jumper, Peugeot Boxer

Die drei sind baugleich und haben dieselbe Fiat-Elektronik (nicht die PSA-Plattform aus `psa.txt`). `fiat.txt` ist von
Hand aus zwei Projekten übertragen, die am eigenen Fahrzeug nur mitgehört und jedes Signal geprüft haben:
[rene-o/x290-body-can](https://github.com/rene-o/x290-body-can) (Jumper 2018, MIT, Signalkarte CC BY 4.0) und
[danderik88/fiat-ducato-x250-wican](https://github.com/danderik88/fiat-ducato-x250-wican) (Ducato 2009, MIT). Mit
Simple Open Camper selbst ist es noch an keinem Fahrzeug ausprobiert.

| | X290 (2014 – ca. 2021) | X250 (2006 – 2014) |
|---|---|---|
| Bus | Karosserie-CAN, 50 kbit/s, 29-Bit-Kennungen | Karosserie-CAN, 50 kbit/s, 11-Bit-Kennungen |
| Zündung | ✓ | – (nicht bekannt) |
| Türen | Fahrer, Beifahrer, Schiebetür, Hecktüren einzeln | nur Sammelmeldung „eine Tür offen“ (als Fahrertür) |
| Handbremse, Rückwärtsgang | ✓ (Rückwärtsgang nur mit Einparkhilfe hinten) | ✓ |
| Drehzahl, Tempo, Kilometerstand, Kühlwasser | ✓ | ✓ |
| Tank | % | Liter |
| Außentemperatur, Starterbatterie | ✓ | Starterbatterie |
| Motorhaube, Zentralverriegelung | – (laut Quelle nicht auf diesem Bus) | – |

Was du wissen musst:

- **Abgriff:** OBD-Stecker. Beim X250 (2009) und beim Jumper 2018 der Quelle liegt der Karosserie-CAN an **Pin 6/14**,
  bei vielen Euro-5-/X290-Fahrzeugen an **Pin 1/9** (6/14 ist dann der Antriebs-CAN mit 500 kbit/s). Im Zweifel
  messen: etwa 60 Ω zwischen den Pins = Antriebs-CAN; hochohmig = Karosserie-CAN. Oder einfach beide probieren und
  auf „davon passend“ achten. Weitere Stellen: Radiostecker (blau CAN-H, weiß CAN-L).
- **Transceiver:** Der Karosserie-CAN ist ein „fehlertoleranter“ Low-Speed-CAN (ISO 11898-3). Ein **SN65HVD230** hat
  in der Quelle mitgelesen, solange beide Leitungen intakt sind. Robuster ist ein **TJA1055**. Den
  **120-Ω-Abschlusswiderstand** auf dem Modul unbedingt entfernen.
- **Schlafen:** Der X290 wacht mit Tür oder Funkschlüssel auf und schläft etwa 55 s nach Zündung aus wieder ein. Beim
  X250 der Quelle war der Bus ohne Schlüssel ganz still – Türen im geparkten Fahrzeug sind dort vermutlich nicht
  lesbar (für die Alarmanlage wichtig).
- **Ab ca. 2021 („Ducato 8“):** Security-Gateway am OBD und andere Kennungen – dafür gibt es noch keine Daten.

Das Dateiformat steht in der
[README des Ordners](https://github.com/cyclemat/simple-open-camper/tree/main/FahrzeugSD_Files#dateiformat).

## Einrichten

1. Unter **Einstellungen → RS485 / CAN** die CAN-Pins eintragen (die Bitrate dort spielt keine Rolle, Fahrzeug-CAN
   nimmt die des Typs).
2. **Einstellungen → Fahrzeug → Fahrzeug-CAN**: Schalter an (schaltet den CAN-Bus mit ein), **Hersteller** und **Typ**
   wählen, **Speichern**.
3. Zündung an. Unter „Stand“ sollte nach ein paar Sekunden „empfängt“ stehen, „Nachrichten“ zählt hoch und „davon
   passend“ zeigt, wie viele zum Typ gehören. Darunter stehen die Werte.

**Bus ruht:** Kommt drei Sekunden lang keine Nachricht, schläft das Fahrzeug. Zündung, Motor und Rückwärtsgang gelten
dann als aus, Türen behalten ihren letzten Stand (Anzeige „Bus ruht – letzter Stand“).

## Am Satelliten (seit 0.2.48)

Satelliten (ESP32, ESP32-C3, C3 mit OLED, C6, S3 – nicht die CYDs und nicht die 16-Relais-Platine) können das
Fahrzeug-CAN auch – praktisch, wenn der Satellit nah an der OBD-Buchse oder am Abgriff sitzt und das Panel weit hinten
im Aufbau. Der Satellit **liest nur mit** wie das Panel und **gibt die Werte ans Panel weiter**: Sie erscheinen in der
Geräteliste unter dem Satelliten als eigene Punkte (`input201`… für Zündung, Türen …, `analog201`… für Drehzahl,
Tempo …, `temp201`/`temp202` für Außen- und Kühlwassertemperatur) – für Kacheln, Regeln und die
[Alarmanlage](Alarmanlage), über MQTT, UDP, RS485 oder Bluetooth wie alle Satelliten-Werte.

- **Verdrahtung:** CAN-Transceiver für 3,3 V (z. B. SN65HVD230) an zwei freie GPIOs: **CRX → RX-Pin**,
  **CTX → TX-Pin**, 3V3 und GND vom Satelliten, CAN-H/CAN-L an den Abgriff (kein Abschlusswiderstand, siehe oben).
- **Keine SD-Karte nötig:** Die Hersteller-Dateien aus `FahrzeugSD_Files/` stecken fest in der Satelliten-Firmware.
  Eigene Signale aus dem Mitschnitt-Assistenten speichert der Satellit in seinem Einstellungsspeicher (Hersteller
  „Eigene Fahrzeuge“, Fahrzeug „Eigenes Fahrzeug“).
- **Einrichten:** Weboberfläche des Satelliten → Karte **„Fahrzeug-CAN“**: RX/TX eintragen, einschalten, Hersteller
  und Fahrzeug wählen, **Speichern**. Darunter stehen Zustand und Werte.
- **Mitschnitt-Assistent:** in derselben Karte, Ablauf wie unten beschrieben (Ruhe → Aktion → rückgängig →
  Übernehmen). Dafür reichen eingetragene Pins, einschalten muss man nicht. Der Satellit belegt dabei ~11 KB
  Arbeitsspeicher, nur solange der Assistent läuft.
- **Über Bluetooth** kommen nur Zustand und Wert ans Panel; Einheiten von Drehzahl, Tempo und Kilometerstand fehlen
  dort – über WLAN (MQTT/UDP) oder RS485 kommt alles.

## Mitschnitt-Assistent (eigenes Fahrzeug)

> **Ausführliche Anleitung mit Tipps je Signal:** [Fahrzeug-CAN mitschneiden](Fahrzeug-CAN-Mitschnitt)

Für Fahrzeuge ohne Datei – oder wenn die Datei nicht passt – findet der Assistent Ein/Aus-Signale selbst:

1. **Gesucht wird** wählen, z. B. „Fahrertür“. Bitrate: „wie Typ bzw. gefunden“ oder fest; unbekannt → **Bitrate
   suchen** (probiert 500, 250, 125, 100, 50 und 1000 kbit/s).
2. **Start: Ruhe aufnehmen** – ein paar Sekunden nichts am Fahrzeug tun. Bits, die sich dabei von selbst ändern
   (Zähler, Prüfsummen), werden ignoriert.
3. **Aktion** – die Tür öffnen, dann **Erledigt**.
4. Die Tür wieder schließen, dann **Erledigt**.
5. Das Panel zeigt die Bits, die genau mit der Aktion umgesprungen und danach zurückgegangen sind
   (Kennung · Byte · Bit · Wert). **Übernehmen** schreibt sie in `/panel/fahrzeug/eigene.txt`, Typ
   „Eigenes Fahrzeug“. Gibt es mehrere Kandidaten, gehört einer oft zur Innenbeleuchtung – im Zweifel mit einer
   anderen Tür gegenvergleichen.
6. Danach Hersteller „Eigene Fahrzeuge“ und Typ „Eigenes Fahrzeug“ wählen.

Werte (Drehzahl, Tempo, Tank …) findet der Assistent nicht – die müssen von Hand in die Datei.
Der Speicher für den Mitschnitt (~23 KB im PSRAM) wird nur während des Assistenten belegt.

**Ergebnisse teilen:** Wer für sein Fahrzeug Signale gefunden hat, schickt die Zeilen aus `eigene.txt` gern als
[Issue „Fahrzeug-Signale“](https://github.com/cyclemat/simple-open-camper/issues/new?template=fahrzeug-signale.md) (mit Fahrzeug, Baujahr und Abgriffstelle) – dann kommen sie in die Dateien für alle.

### Seriell (ohne Weboberfläche)

Über die serielle Konsole (USB) geht dasselbe mit dem Befehl `fahrzeug`:

| Befehl | Wirkung |
|---|---|
| `fahrzeug` | Stand, Werte, Assistent |
| `fahrzeug suche` | Bitrate suchen |
| `fahrzeug ruhe [kbit]` | Ruhe aufnehmen (optional mit fester Bitrate) |
| `fahrzeug aktion` / `fahrzeug fertig` | Aktion begonnen / rückgängig gemacht |
| `fahrzeug speichern <punkt> <Nr.>` | Kandidat Nr. als Punkt in `eigene.txt` (Nr. ab 1, z. B. `fahrzeug speichern tuer_fl 1`) |
| `fahrzeug stopp` | Assistent beenden |

## Fehlersuche

| Anzeige | Ursache / Abhilfe |
|---|---|
| „CAN-Bus ist aus“ | CAN-Pins unter RS485 / CAN eintragen |
| „Keine SD-Karte“ / „Datei fehlt auf der SD-Karte“ | Karte stecken, Dateien nach `/panel/fahrzeug/` kopieren |
| „Noch keine Nachrichten empfangen“ | Zündung an? CAN-H/CAN-L vertauscht? Bitrate suchen lassen |
| Nachrichten ja, „davon passend“ 0 | anderer Bus (Gateway) oder anderer Typ – Assistent nutzen |
| Tür zeigt falsch herum | Bedingung in der Datei umdrehen (`=1` ↔ `=0`) |

---

← Zurück zu [Fahrzeug](Fahrzeug) · [Startseite](Home)
