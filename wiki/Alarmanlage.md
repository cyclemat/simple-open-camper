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

## Grenzen (Beta)

- Zusatzdisplays und Satelliten-Fernbedienungen können die Alarm-Schalter bisher **ohne Code** schalten.
- Ein Melder, der nicht erreichbar ist (Akku leer, Funk weg), löst nicht aus – im Editor steht dann *nicht erreichbar*.
- Keine Sabotage-Überwachung der Sirenen-Leitung.
- Serieller Befehl `alarm` zeigt Zustand, Melder und Ausgänge.
