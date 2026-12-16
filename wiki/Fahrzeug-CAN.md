# 🚗 Fahrzeug-CAN: Türen, Zündung, Motor

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug, Abschnitt „Fahrzeug-CAN“) · Stand: *Beta, an keinem Fahrzeug
getestet* · Anbindung: CAN-Bus · seit 0.2.47 · nur Panels (nicht Satelliten, nicht Victron Edition)

Das Panel **liest** am CAN-Bus des Basisfahrzeugs mit: Zündung, Motor läuft, Türen, Schiebetüren, Heckklappe,
Motorhaube, Zentralverriegelung, Handbremse, Rückwärtsgang und ein paar Werte (Drehzahl, Geschwindigkeit, Tank,
Kilometerstand, Außen- und Kühlwassertemperatur, Bordspannung). Es **sendet nie** etwas auf den Fahrzeugbus – der
CAN-Baustein läuft dabei im reinen Mithör-Modus (bestätigt auch keine Nachrichten).

Die Werte erscheinen wie die Anschlüsse eines Satelliten **„Fahrzeug“**: als Kacheln, in Regeln und als Melder in der
[Alarmanlage](Alarmanlage) (offene Tür = Melder ausgelöst).

## Was du brauchst

- Ein Panel mit CAN-Anschluss (siehe [CAN-Bus](CAN-Bus)): CAN-Transceiver für 3,3 V, z. B. **SN65HVD230**, an zwei
  freien Pins.
- Eine **SD-Karte** im Panel mit den Fahrzeug-Dateien (siehe unten).
- Den Abgriff am Fahrzeug: CAN-H und CAN-L, dazu Masse. **Keinen Abschlusswiderstand** setzen (der Bus hat seine
  eigenen) – bei Modulen mit fest bestücktem 120-Ω-Widerstand diesen ablöten bzw. die Brücke öffnen.

> **Wichtig:** Der CAN-Anschluss des Panels gehört dann **dem Fahrzeug allein**. Ein [Akku am CAN-Bus](Akku-CAN-Bus)
> oder [RV-C](Fahrzeug-RV-C) gleichzeitig geht nicht – das sind andere Leitungen, und das Panel hat nur einen
> CAN-Anschluss. Satelliten können Fahrzeug-CAN (noch) nicht.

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
| `vw.txt` | VW, Audi, Seat, Skoda, Cupra | MQB, MLB, PQ |
| `ford.txt` | Ford | CGEA 1.2 Body-CAN (125 kbit/s), neuere Plattform HS-CAN |
| `psa.txt` | Peugeot, Citroën, DS, Opel | AEE2010 / EMP2 (u. a. Expert/Jumpy/Proace ab 2016) |
| `mercedes.txt` | Mercedes-Benz | E-Klasse W212 |
| `toyota.txt` | Toyota, Lexus | Antriebs-CAN, iQ |
| `hyundai-kia.txt` | Hyundai, Kia | C-CAN ab ca. 2015, i30 (2014) |
| `bmw.txt`, `mazda.txt`, `volvo.txt`, `mg.txt`, `jeep-chrysler.txt`, `byd.txt`, `tesla.txt` | | je ein bis zwei Typen |

Die Signale stammen aus [opendbc](https://github.com/commaai/opendbc) (MIT-Lizenz, Lizenztext liegt im Ordner) und
sind **ungeprüft**. Für die typischen Wohnmobil-Basisfahrzeuge – **Fiat Ducato, Mercedes Sprinter, Ford Transit,
Renault Master, Iveco Daily** – gibt es dort keine Daten. Dafür ist der Mitschnitt-Assistent da.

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

## Mitschnitt-Assistent (eigenes Fahrzeug)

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
Issue (mit Fahrzeug, Baujahr und Abgriffstelle) – dann kommen sie in die Dateien für alle.

### Seriell (ohne Weboberfläche)

Über die serielle Konsole (USB) geht dasselbe mit dem Befehl `fahrzeug`:

| Befehl | Wirkung |
|---|---|
| `fahrzeug` | Stand, Werte, Assistent |
| `fahrzeug suche` | Bitrate suchen |
| `fahrzeug ruhe [kbit]` | Ruhe aufnehmen (optional mit fester Bitrate) |
| `fahrzeug aktion` / `fahrzeug fertig` | Aktion begonnen / rückgängig gemacht |
| `fahrzeug speichern <punkt> <Nr.>` | Kandidat Nr. als Punkt in `eigene.txt` (z. B. `fahrzeug speichern tuer_fl 0`) |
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
