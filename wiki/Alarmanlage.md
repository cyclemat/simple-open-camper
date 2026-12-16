# 🚨 Alarmanlage

**Einstellungen → Alarmanlage** (Editor: Reiter Alarmanlage) · Stand: *Beta, an keinem Fahrzeug getestet* · seit 0.2.46 ·
Panels mit Regeln (P4-Panels, rundes 1,46"-Panel) – nicht Satelliten, nicht Victron Edition · ab Werk aus

Eine einfach einzurichtende Alarmanlage für Wohnmobil, Kastenwagen und Wohnwagen. Sie benutzt die Geräte, die das Panel
schon kennt – es gibt keine eigene Hardware. Melder sind z. B. Fenster- und Türkontakte, Bewegungsmelder,
Erschütterungssensoren, Gasmelder und der GPS-Wegfahr-Alarm. Ausgänge sind Sirenen (außen und innen) und Licht.

> ⚠️ **Beta.** Die Alarmanlage ist eingebaut, aber noch an keinem Fahrzeug getestet. Sie ersetzt keine geprüfte
> Alarmanlage und keinen geprüften Gas- oder CO-Melder. Gasmelder bitte immer mit eigenem Alarm (eigene Sirene) einbauen –
> das Panel ist dann eine zusätzliche Meldung.

## Was geht als Melder?

Alles, was in der Geräteliste als **Eingang** erscheint:

| Melder | Weg zum Panel |
|---|---|
| Fenster-/Türkontakt, Reedkontakt | [Kontakt am Kabel](Sensoren) oder am [Satelliten](Satelliten-Anschliessen), Zigbee-Kontakt ([Zigbee-Modul](Zigbee) oder Zigbee2MQTT) |
| Bewegungsmelder (PIR, Radar) | Zigbee, Kontakt am Kabel (Ausgang des Melders), MQTT/ESPHome |
| Erschütterung / Vibration | Zigbee-Vibrationssensor (z. B. Aqara), Kontakt am Kabel |
| Gas, Rauch, Kohlenmonoxid | Zigbee-Melder (Gas/Rauch/CO), Melder mit Schaltausgang an einem Kontakt |
| Wegfahr-Alarm | der [GPS-Empfänger](Fahrzeug-GPS) des Panels (Punkt „Wegfahr-Alarm“) |
| Fahrzeugtüren | über [Fahrzeug-CAN](Fahrzeug-CAN) (Punkte von „Fahrzeug“: Fahrertür, Schiebetür, Heckklappe … – Art „Tür“; seit 0.2.47, Beta) |

Beim Hinzufügen schlägt der Editor die Art nach dem Namen vor (Tür, Fenster, Bewegung, Erschütterung, Gas, GPS). Sie lässt
sich jederzeit ändern.

## Einrichten

1. **Einstellungen → Alarmanlage → Alarmanlage einschalten.**
2. **Melder hinzufügen:** aus der Liste wählen, **Melder hinzufügen**. Je Melder einstellen:
   - **Art** – Tür ist ab Werk *verzögert*, Gas ist immer aktiv.
   - **Abwesend / Nacht** – in welchem Modus der Melder gilt. Ab Werk gelten Bewegung und Erschütterung nur bei
     *Abwesend* (nachts ist man ja drin), Fenster, Tür und GPS in beiden Modi.
   - **Verzögert** – startet die Betreten-Zeit statt sofort auszulösen (Eingangstür).
   - **Löst aus bei** – *automatisch*: Kontakte bei „offen“, alles andere bei „an“. Falls ein Melder umgekehrt meldet,
     hier „an“ oder „aus“ wählen.
3. **Ausgänge:** je bis zu 6 Geräte für **Sirene außen**, **Sirene innen** und **Licht** (Relais am Kabel, Satelliten-
   Schalter, Zigbee-Steckdosen und -Lampen, Shelly …). Mit **Testen (3 s)** prüfen.
4. **Zeiten:** Verlassen (ab Werk 30 s), Betreten (30 s), Alarmdauer (180 s).
5. **Code** (4–8 Ziffern) einrichten – ohne Code kann jeder die Anlage am Panel ausschalten.
6. Für Nachrichten aufs Handy: [Benachrichtigungen (ntfy)](Regeln#nachrichten-aufs-handy-ntfy) einrichten.

## Bedienung

Am Panel erscheinen unter **„Alarmanlage“** in der Geräteliste:

| Kachel | Bedeutung |
|---|---|
| **Alarm Abwesend** | Schalter: scharf, wenn niemand im Fahrzeug ist |
| **Alarm Nacht** | Schalter: scharf, während man drin schläft (nur Außenhaut: Fenster, Tür, GPS) |
| **Alarm** | Zustand als Text: *Aus*, *Scharf in 25 s*, *Scharf (Abwesend)*, *Betreten – ausschalten in 20 s*, *ALARM: Dachluke* |
| **Gasalarm** | nur mit Gasmeldern: leuchtet bei Gasalarm, Antippen schaltet ihn **leise** (ohne Code) |

- **Scharf schalten:** Kachel antippen. Ist noch ein Fenster offen, sagt das Panel welches und schaltet nicht scharf.
  Danach läuft die **Verlassen-Zeit** (Piepen am Panel), erst dann ist die Anlage scharf.
- **Ausschalten:** Kachel antippen → **Ziffernblock**, Code eingeben. Nach 5 falschen Codes ist er gesperrt
  (1, 2, 4, 8, 15 Minuten).
- **Betreten:** Öffnet man die (verzögerte) Tür, läuft die **Betreten-Zeit** – das Panel piept und zeigt den
  Ziffernblock von selbst. Ohne Code bis zum Ende → Alarm.
- **Alarm:** Sirene außen und innen und Licht gehen an, das Panel zeigt den Melder, spielt einen Alarmton und schickt eine
  Nachricht aufs Handy (mit Kartenlink, wenn ein GPS-Empfänger dran ist). Nach der **Alarmdauer** gehen Sirenen und Licht
  aus, die Anlage bleibt scharf und zeigt den Alarm weiter an (*Alarmspeicher*), bis man sie ausschaltet. Höchstens 3
  Sirenen-Alarme je Scharfschaltung, danach nur noch Nachrichten.
- **Gasmelder** gelten **immer**, auch wenn die Anlage aus ist: Sirene innen, Alarmton, Nachricht aufs Handy. Das Licht
  schaltet die Anlage beim Gasalarm bewusst **nicht** (Schaltfunken). Der Gasalarm endet 60 s, nachdem kein Gasmelder
  mehr meldet.
- Im **Webinterface**, in der **App** und in **Regeln** geht Scharf/Aus ohne Code (das Webinterface hat sein eigenes
  Passwort).
- Nach einem **Stromausfall** bleibt die Anlage scharf. In den ersten 30 s nach dem Start lernt sie nur die Zustände der
  Melder (die Werte kommen erst nach und nach), ausgelöst wird erst danach.

### Ganze Seite „Alarmanlage“ *(Beta)*

Statt einzelner Kacheln kann eine Seite die ganze Alarmanlage zeigen: im Web-Editor die Seite antippen →
**Inhalt der Seite → Ganze Seite: Alarmanlage**, dann **Speichern**.

| Scharf schalten (Verlassen-Zeit) | Alarm |
|---|---|
| ![Alarm-Seite: Scharf in 25 s](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/alarm_seite_scharf.png) | ![Alarm-Seite: ALARM Dachluke](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/alarm_seite_alarm.png) |

*Vorschau aus dem Web-Editor mit Beispieldaten – am Panel sieht die Seite genauso aus.*

- **Großer Zustand:** *Aus*, *Scharf in 25 s* (Bernstein), *Scharf* (Blau, mit Modus), *Ausschalten in 20 s* beim
  Betreten oder **ALARM** in Rot mit dem auslösenden Melder. Darunter Gasalarm, Alarmspeicher und Hinweise (z. B. wenn
  der Wegfahr-Alarm nicht scharf werden konnte).
- **Große Knöpfe:** **Abwesend** und **Nacht** schalten scharf (solange die Anlage aus ist), **Ausschalten** öffnet den
  Ziffernblock (ohne eingerichteten Code eine Rückfrage). Bei einem Gasalarm kommt **Leise** dazu.
- **Melder:** alle Melder mit Zustand (*offen/zu*, *Bewegung/Ruhe*, *Gas!/OK*, *kein Signal*) und wann sie gelten
  (Abwesend, Nacht, verzögert). Offene bzw. auslösende Melder stehen oben – so sieht man vor dem Scharfschalten, welches
  Fenster noch offen ist.
- Quer: Zustand und Knöpfe links, Melder rechts; hochkant untereinander. Die Live-Ansicht im Editor zeigt die Seite
  mit den echten Werten. Nicht auf dem runden Panel.

## Wegfahr-Alarm (GPS)

Den Punkt **„Wegfahr-Alarm“** des [GPS-Empfängers](Fahrzeug-GPS) als Melder hinzufügen (Art *Wegfahr-Alarm (GPS)*).
Beim Scharfschalten der Alarmanlage wird der Wegfahr-Alarm mit scharf geschaltet, beim Ausschalten mit aus. Bewegt sich
das Fahrzeug weiter als der eingestellte Radius, löst die Alarmanlage aus. Hat das GPS noch keine Position, schaltet die
Anlage trotzdem scharf und zeigt den Hinweis im Zustand.

## Welche Gasmelder?

Für den ESP32 gibt es einfache Gassensoren (MQ-2/MQ-5/MQ-6 für Flüssiggas, MQ-7 bzw. ZE07-CO für Kohlenmonoxid), die sind
aber nicht geprüft und driften. Besser: ein **geprüfter Melder** (EN 50194 für Gas, EN 50291 für CO) mit eigener Sirene und
**Schaltausgang** (an einen Kontakt am Kabel bzw. Satelliten) oder ein **Zigbee-Gas-/CO-Melder** (z. B. Heiman).

## Beispiel: Kastenwagen einrichten

So könnte eine typische Einrichtung aussehen (Namen frei wählbar):

| Melder | Art | Abwesend | Nacht | Verzögert |
|---|---|---|---|---|
| Schiebetür (Zigbee-Kontakt) | Tür | ✔ | ✔ | ✔ |
| Fahrertür, Beifahrertür (Zigbee-Kontakt) | Tür | ✔ | ✔ | – |
| Dachluke, Fenster hinten (Zigbee-Kontakt) | Fenster | ✔ | ✔ | – |
| Bewegungsmelder Wohnraum | Bewegung | ✔ | – | – |
| Erschütterung am Fahrradträger | Erschütterung | ✔ | – | – |
| Gasmelder am Boden | Gas | immer | immer | – |
| Wegfahr-Alarm (GPS) | Wegfahr-Alarm | ✔ | ✔ | – |

Ausgänge: **Sirene außen** = Relais am Kabel mit 12-V-Sirene im Motorraum, **Sirene innen** = Zigbee-Sirene,
**Licht** = Außenleuchte und Innenlicht. Code einrichten, ntfy für Nachrichten aufs Handy, fertig.

**Ablauf:** Beim Gehen **Abwesend** antippen → 30 s Zeit zum Aussteigen über die Schiebetür. Zurück: Schiebetür auf →
Ziffernblock erscheint, 30 s für den Code. Nachts **Nacht** – der Bewegungsmelder im Wohnraum bleibt aus, Türen und
Fenster lösen sofort aus.

## Passende Hardware

Alles, was das Panel ohnehin einbinden kann, geht – hier ein paar bewährte Arten:

| Zweck | Beispiele | Hinweis |
|---|---|---|
| Tür-/Fensterkontakt | Zigbee-Kontakte (Aqara, Sonoff SNZB-04, IKEA PARASOLL), Reedkontakt am Kabel | Zigbee: klein, Batterie hält Jahre |
| Bewegung | Zigbee-Bewegungsmelder (Aqara, Sonoff SNZB-03), PIR mit Schaltausgang am Kabel | im Fahrzeug nicht auf Fenster richten (Sonne) |
| Erschütterung | Aqara-Vibrationssensor, Erschütterungsmelder mit Kontakt | für Fahrradträger, Heckbox, Klappen |
| Sirene außen | 12-V-Sirene (z. B. Piezo, 110–120 dB) an einem Relais | siehe „Sirene anschließen“ |
| Sirene innen | Zigbee-Sirene (z. B. Heiman), kleiner 12-V-Summer am Relais | |
| Gas / CO | geprüfter Melder mit Schaltausgang, Zigbee-Gasmelder | siehe „Welche Gasmelder?“ |
| Wegfahr-Alarm | GPS-Empfänger NEO-6M/7M/M8N | siehe [GPS-Empfänger](Fahrzeug-GPS) |

## Sirene anschließen

Eine 12-V-Sirene schaltet man über ein **Relais** – am [Panel per Kabel](Sensoren) („Schalter am Kabel“), an einem
[Satelliten](Satelliten-Anschliessen) mit Relais oder über eine schaltbare Zigbee-/Shelly-Steckdose bzw. ein
Zigbee-Relais.

- **+12 V** über eine **eigene Sicherung** (z. B. 3–5 A, je nach Sirene) an den Relais-Kontakt **COM**, **NO**
  (Schließer) an **+** der Sirene, **−** der Sirene an Masse.
- Nie die Sirene direkt an einen ESP32-Pin hängen – nur über Relais oder MOSFET-Modul.
- Die Sirene außen möglichst geschützt verbauen (Motorraum, Radkasten mit Abdeckung) und die Leitung nicht offen führen –
  eine Sabotage-Überwachung gibt es noch nicht.
- Mit **Testen (3 s)** in den Einstellungen prüfen. Achtung: laut – vorher Bescheid sagen 😉

## Fehlersuche

| Problem | Lösung |
|---|---|
| **Scharf schalten geht nicht** | Das Panel nennt den Melder, der noch offen oder aktiv ist (z. B. Dachluke). Schließen oder den Melder für diesen Modus abwählen. Die ganze Seite zeigt offene Melder oben. |
| Melder steht immer auf **offen/aktiv** | Unter **Löst aus bei** von *automatisch* auf *an* bzw. *aus* umstellen – manche Kontakte melden umgekehrt. |
| Melder zeigt **kein Signal** | Gerät nicht erreichbar (Batterie, Funk, Satellit aus). Solange es so bleibt, löst es nicht aus. |
| **Wegfahr-Alarm** zeigt *Wegbewegt*, obwohl der Wagen steht | Der Wegfahr-Alarm vergleicht mit der Position beim Scharfschalten. Einmal aus- und wieder scharf schalten; bei schlechtem Empfang (Halle, Tiefgarage) den Radius größer stellen. |
| **Sirene geht nicht** | **Testen (3 s)** drücken. Schaltet das Relais, aber die Sirene bleibt stumm: Sicherung und Verkabelung prüfen. |
| **Code vergessen** | Im Webinterface unter **Einstellungen → Alarmanlage** den Code entfernen oder neu vergeben (das Webinterface hat ein eigenes Passwort). |
| Ziffernblock **gesperrt** | Nach 5 falschen Codes 1, 2, 4, 8 bzw. 15 Minuten warten – oder im Webinterface ausschalten. |
| Alles prüfen | Serieller Befehl `alarm` zeigt Zustand, Melder und Ausgänge. |

## Grenzen (Beta)

- Zusatzdisplays und Satelliten-Fernbedienungen können die Alarm-Schalter bisher **ohne Code** schalten.
- Ein Melder, der nicht erreichbar ist (Akku leer, Funk weg), löst nicht aus – im Editor steht dann *nicht erreichbar*.
- Keine Sabotage-Überwachung der Sirenen-Leitung.
- Serieller Befehl `alarm` zeigt Zustand, Melder und Ausgänge.
