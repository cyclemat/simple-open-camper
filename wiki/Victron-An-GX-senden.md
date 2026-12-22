# 📤 An Victron GX senden *(Beta)*

**Einstellungen → [Victron](Victron) → Karte „An Victron GX senden“** (im Editor Reiter **Victron**) ·
Panel-Firmware ab 0.2.56 · auf dem GX der Treiber **SimpleOpenCamperGX** („soc-gx“)

> **Beta – noch nicht alles getestet** (bisher nur mit Simulator am Cerbo, noch nicht mit echtem Panel). Der Treiber
> läuft am Cerbo GX mit einem simulierten Panel; zusammen mit einem echten Panel ist noch nichts geprüft.

> **Welche Venus-OS-Version?** Schalter, Heizungen und Melder (Eingänge) gehen zurzeit **nur mit Venus OS
> v3.90-beta21 oder neuer** – dafür am GX unter *Einstellungen → Firmware → Online-Updates* den Update-Kanal
> **„Beta“** wählen. Tanks, Temperaturen, Akkus (getestet mit v3.72) und GPS gehen auch mit der **normalen Version**.

Der umgekehrte Weg zu [Victron Cerbo GX](Victron-Cerbo-GX): Dort holt das Panel Werte vom GX, hier schickt es eigene
Werte an den GX. Ausgewählte Tanks, Gasflaschen, Temperaturen, Akkus, Schalter, Heizungen, Melder und die GPS-Position
des Panels erscheinen dann im GX-Display, in der Remote Console und (Tanks, Temperaturen, Akkus, GPS) in VRM.

## Was am GX erscheint

| Am Panel | Am GX | Venus OS |
|---|---|---|
| Tanks und Füllstände (Frischwasser, Abwasser, Diesel …) | Tank mit Füllstand, mit Fassungsvermögen auch Restmenge | normale Version (getestet mit v3.72) |
| Gasflaschen (Mopeka, Truma LevelControl …) | Tank „LPG“ | normale Version (getestet mit v3.72) |
| Temperaturfühler, auf Wunsch mit Luftfeuchte | Temperaturfühler (Innenraum, Kühlschrank, außen …) | normale Version (getestet mit v3.72) |
| Akkus (Bluetooth-BMS usw.) | Akku mit Ladestand, Spannung, Strom – **nur** wenn am GX der Batteriemonitor fest gewählt ist | normale Version (getestet mit v3.72) |
| GPS-Position des Panels (GPS-Modul, Meshtastic oder Handy) | GPS mit Position, Geschwindigkeit, Kurs, Höhe, Satelliten – auch in VRM | normale Version |
| Lichter und Schalter (Zigbee, Shelly, WLED, virtuelle Schalter, Satelliten …) | Schalterkarten (an/aus, dimmbar) | **nur v3.90-beta21 oder neuer** |
| Heizung (Truma, Alde, iNet X, Dieselheizung per Bluetooth …) | eigene Karte: Solltemperatur mit Ist-Wert, je nach Gerät Modus, Lüfter, Boiler, Energie | **nur v3.90-beta21 oder neuer** |
| Tür-/Fensterkontakte, Wasser-, Rauch-, Bewegungsmelder | Eingänge (nur Anzeige), auf Wunsch mit „Akku schwach“ | **nur v3.90-beta21 oder neuer** (v3.72: fehlen) |

**Akkus nur Anzeige:** Das Panel schickt nie Ladegrenzen oder Steuerwerte, ein Panel-Akku wird nie BMS für DVCC.
Der Treiber legt Akkus nur an, wenn unter *Einstellungen → Systemeinstellungen → Batteriemonitor* ein Gerät fest
gewählt ist (nicht „Automatisch“) – so wird ein Panel-Akku nie zum Batteriemonitor des GX.

Werte, die selbst vom GX oder von Victron stammen, stehen nicht zur Auswahl, und das Panel liest seine eigenen Geräte
nicht vom GX zurück – kein Daten-Kreislauf.

## 1. Treiber auf dem GX installieren

Voraussetzungen: Am GX ist **MQTT** eingeschaltet (*Einstellungen → Dienste → MQTT*, unverschlüsselt) und
[SetupHelper](https://github.com/kwindrem/SetupHelper) von kwindrem ist installiert (bringt den PackageManager mit).

**Mit dem PackageManager (empfohlen):**

1. Am GX: **Einstellungen → PackageManager → Inactive packages → new**
2. Eintragen: Package name `SimpleOpenCamperGX`, GitHub user `cyclemat`, GitHub branch or tag `main`
3. **Proceed**, dann unter **Active packages** das Paket wählen und **Install** drücken.

Der Dienst startet sofort und nach jedem Neustart von selbst. Nach einem Venus-OS-Update installiert der PackageManager
ihn wieder.

**Per SSH** (SetupHelper muss trotzdem installiert sein):

```sh
cd /data
wget -O sogx.tgz https://github.com/cyclemat/SimpleOpenCamperGX/archive/refs/heads/main.tar.gz
tar -xzf sogx.tgz && rm sogx.tgz
rm -rf SimpleOpenCamperGX && mv SimpleOpenCamperGX-main SimpleOpenCamperGX
/data/SimpleOpenCamperGX/setup install
```

Entfernen: `/data/SimpleOpenCamperGX/setup uninstall` oder im PackageManager **Uninstall**.
Schalter, Heizungen, Melder und GPS brauchen den Treiber **ab v0.5**.

## 2. Panel einrichten

1. Den GX wie unter [Victron Cerbo GX](Victron-Cerbo-GX) beschrieben eintragen – das Panel nutzt dieselbe Verbindung.
2. In der Karte **An Victron GX senden** den Schalter **Werte an den GX senden (Beta)** einschalten (ab Werk aus).
3. Die Gruppen **Tanks und Gas**, **Temperaturen**, **Akkus**, **Schalter und Lichter**, **Heizungen**,
   **Melder und Kontakte** und **GPS-Position** aufklappen und die gewünschten Einträge anhaken.
4. Je Eintrag anpassen:
   - **Name am GX** (höchstens 40 Zeichen),
   - Tanks: **Inhalt** (Frischwasser, Abwasser, Gas …) und **Liter** (Gas: kg),
   - Temperaturen: **Art** und auf Wunsch **Luftfeuchte dazu**,
   - Akkus: **Kapazität (Ah)**,
   - Schalter, Heizungen, Melder: **Karte am GX** – Einträge mit gleichem Kartennamen landen am GX auf einer Karte;
     leer = gemeinsame Karte des Panels (Heizung: eigene Karte mit ihrem Namen),
   - Melder: **Zustand** (zu/offen, Aus/An, Ruhe/Bewegung, OK/Alarm, Nein/Ja) und **Akku schwach** (der Punkt, der
     eine schwache Batterie des Melders meldet – meist schon vorgeschlagen),
   - Schalter und Heizungen: **Am GX nur anzeigen**.
5. **Speichern.** Name, Inhalt, Art und Karte lassen sich jederzeit ändern – die Gerätenummer am GX bleibt gleich.

**Höchstens 32 Plätze je Panel.** Tanks, Temperaturen, Akkus, Schalter, Melder und GPS belegen je einen Platz, eine Heizung
einen je Bedienelement (Temperatur, Modus, Lüfter, Boiler, Energie – bis zu 6, z. B. Truma Combi mit CP Plus). Der Editor
zählt mit; eine Heizung, die noch keinen Zustand gemeldet hat, zählt erst mit, wenn sie sich meldet. Passt nicht alles,
steht im Status „Zu viele Einträge – einige fehlen am GX“.

Fällt das Panel aus, zeigt der GX die Geräte nach 90 Sekunden als „nicht verbunden“. Schaltet man das Senden aus,
meldet sich das Panel am GX ab und die Geräte verschwinden.

## GPS-Position *(Beta)*

Hat das Panel ein [GPS](Fahrzeug-GPS) (GPS-Modul am Kabel, GPS im Meshtastic-Gerät oder Standort vom Handy), lässt sich
in der Gruppe **GPS-Position** die Position an den GX schicken – höchstens **eine je Panel**, nur Anzeige. Die
Firmware ohne GPS (Satelliten, Victron-Edition) zeigt die Gruppe nicht.

- **Am GX** erscheint ein eigenes GPS-Gerät (Geräteliste, Remote Console) mit Breite/Länge, Geschwindigkeit, Kurs,
  Höhe und Zahl der Satelliten. Das Panel sendet die Position, **solange sie am Panel gilt** – GPS-Modul: höchstens
  10 s alt; Meshtastic: bis 15 min, Handy: bis 24 h nach der letzten Meldung; sonst meldet es „kein Fix“.
  Geschwindigkeit und Kurs gehen nur mit einer höchstens 90 s alten Position mit. Kommt vom Panel nichts mehr, setzt
  der Treiber selbst „kein Fix“.
- **In VRM**: Ist der GX mit VRM verbunden, geht die Position auch dorthin – Karte der Anlage, Verlauf (Fahrtstrecke)
  und **Geofence**-Alarm.
- **Eine GPS-Maus am GX hat Vorrang:** Der GX nimmt das GPS mit der kleinsten Gerätenummer, das gerade eine Position
  hat. Das Panel meldet sich mit Nummer 60 – eine am GX angesteckte GPS-Maus gewinnt also, solange sie eine Position
  hat; das Panel springt nur ein, wenn sie keine hat.
- **Datenschutz:** In VRM sieht jeder, der Zugriff auf diese Anlage hat, den Standort und den Verlauf. Wer das nicht
  will, wählt GPS hier nicht aus (oder lässt den GX nicht an VRM melden).
- **Kein Kreislauf:** Das Panel nimmt nur sein eigenes GPS. Positionen vom GX oder vom NMEA 2000 gehen nie zurück an
  den GX.
- Im Stand ändert sich die Position nur im Rauschen der letzten Stelle; das Panel schickt sie dann höchstens alle 5 s.

## Node-RED auf dem GX *(ungetestet)*

Venus OS Large bringt Node-RED mit den Victron-Bausteinen (node-red-contrib-victron) mit. Die Geräte des Panels sind am
GX normale D-Bus-Geräte – damit lassen sie sich in Abläufen nutzen. **Noch nicht ausprobiert**, nur so gedacht:

- **Tanks, Temperaturen, Akkus, GPS:** in den normalen Bausteinen **tank**, **temperature**, **battery** und **gps** –
  die Panel-Geräte stehen dort in der Auswahl wie Victron-Geräte (Name wie „Name am GX“).
- **Schalter und Heizung:** im Baustein **switch**. Schalten geht nur, wenn am Panel **Bedienung vom GX erlauben**
  an ist – sonst lehnt das Panel ab (wie am GX-Display).
- **Melder (Eingänge):** über den Baustein **custom** (Pfad `/GenericInput/<id>/Value`) oder direkt per MQTT am Topic
  `soc/<panel>/st` (das schickt das Panel, `<panel>` = letzte 6 Stellen der MAC).

**Ohne Panel testen:** Im GX-Repo liegt ein Simulator (`tools/sim_panel.py`), der wie ein Panel Katalog und Werte an
den GX schickt – siehe README dort: [SimpleOpenCamperGX](https://github.com/cyclemat/SimpleOpenCamperGX).

## 3. Bedienung vom GX (optional)

Ab Werk zeigt der GX Schalter und Heizungen **nur an**. Wer sie am GX-Display oder in der Remote Console schalten will,
schaltet in der Karte **Bedienung vom GX erlauben** ein (mit Rückfrage).

- Das Panel prüft **jeden Befehl selbst**: höchstens 3 Sekunden alt, nur Einträge aus der Auswahl, nur Schalter und
  Heizungen, Sperren werden bei jedem Befehl neu geprüft. Ausgeführt wird er wie ein Antippen am Panel – die
  Schutzfunktionen der Geräte bleiben aktiv.
- **Am GX gesperrt** (nur Anzeige) bleiben:
  - Schalter, die am Panel eine **Rückfrage** oder einen **Code** brauchen,
  - Alarmanlage und Wegfahr-Alarm, Lader/Wechselrichter (Mastervolt), Starlink-Antenne, Schlösser,
  - alle Einträge mit **Am GX nur anzeigen**.
- **Heizung:** Sollwert, Modus, Lüfter, Boiler und Energie lassen sich am GX stellen. Ein neuer Sollwert schaltet eine
  ausgeschaltete Heizung **nicht** ein (anders als am Panel). Entkoken, Fehler zurücksetzen, Zeitschaltung, Uhr und
  Einstellungen gibt es nur am Panel.
- **Nicht am GX:** Farbe und Farbtemperatur von Lichtern, Rollos, Klimaanlagen, Auswahl-, Zahl- und Knopf-Punkte,
  MultiPlus/Quattro, Power Stations und Kühlboxen.
- **Auch in VRM zeigen** (erscheint, sobald die Bedienung an ist, ebenfalls mit Rückfrage): Dann erscheinen Schalter
  und Heizung auch im VRM-Portal und in der VRM-App – und lassen sich aus dem Internet schalten. Ab Werk nur im eigenen
  Netz.
- Unter dem Schalter zählt die Karte ausgeführte und abgelehnte Befehle und zeigt den letzten.
- „Bedienung vom GX erlauben“ und „Auch in VRM zeigen“ stehen bewusst **nicht in der Sicherung**: Ein Wiederherstellen
  schaltet sie nie ein (sind sie am Panel an, bleiben sie an).

## Sicherheit

- **Ab Werk ist alles aus:** Senden, Bedienung vom GX und VRM sind drei eigene Schalter.
- **MQTT am GX hat kein Passwort:** Jedes Gerät im Netz des GX kann Befehle an das Panel schicken, sobald die
  Bedienung erlaubt ist. Deshalb nur in einem vertrauenswürdigen Netz einschalten und ausgeschaltet lassen, wenn sie
  nicht gebraucht wird. Gespeicherte (retained) und zu alte Befehle verwirft das Panel.
- **Nie das falsche Gerät:** Jeder Befehl nennt den Katalog, zu dem die Karte am GX gehört. Wurde die Auswahl
  inzwischen geändert, lehnt das Panel ihn ab („Katalog wurde geändert“). Ist ein Gerät am Panel nicht erreichbar,
  sperrt der GX seine Karte, bis wieder ein Zustand kommt.
- Für Victron-Geräte schickt das Panel nie Steuerwerte, Ladegrenzen oder DVCC-Werte.

## Diagnose

- Serieller Befehl `gxout`: Status, Topics, Befehle vom GX (ausgeführt/abgelehnt mit Grund), belegte Plätze.
- `gxout set {"id":"s1","s":1}` spielt zum Test einen Befehl wie vom GX ein – mit denselben Prüfungen (die Bedienung
  muss erlaubt sein).
- Am GX: Protokoll des Treibers unter `/var/log/SimpleOpenCamperGX`.

## Grenzen

- *Beta*: bisher nur mit dem Simulator am Cerbo getestet, noch nicht mit einem echten Panel. Melder-Zustände, eigene
  Zustandstexte und „Akku schwach“ am GX sind unter Venus OS v3.90 (Beta) noch nicht geprüft; wie der GX und VRM die
  GPS-Position des Panels zeigen, ebenfalls noch nicht.
- Schalter, Heizungen und Melder gehen zurzeit nur mit Venus OS v3.90-beta21 oder neuer (Update-Kanal „Beta“).
- GPS mit Quelle **Handy** oder **Meshtastic**: Das Panel gibt den zuletzt geschickten Standort weiter, solange er am
  Panel gilt (Handy bis 24 h, Meshtastic bis 15 min) – der GX und VRM sehen ihn so lange als aktuelle Position (ohne
  Geschwindigkeit und Kurs, sobald er älter als 90 s ist).
- Wird nach dem Speichern von Schaltern, Heizungen, Meldern oder GPS eine ältere Panel-Firmware geflasht, verwirft diese
  die ganze Auswahl – dann neu auswählen.
- Die erste Meldung einer Heizung nach dem Start baut den Katalog einmal neu auf; die Karten am GX können dabei kurz
  flackern.

---

← Zurück zu [Victron](Victron)
