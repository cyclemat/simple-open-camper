# 🔎 SOC BT-Check (Android-App)

Kleine Android-App, die ein Bluetooth-Gerät ausliest – zum Beispiel einen Akku, den das Panel noch nicht kennt – und
alles als Textbericht weitergibt. Sie erkennt außerdem die Akku-Typen, die das Panel schon kennt, und zeigt deren
Werte an. *(Beta, ab App-Version 0.2.1)*

**[➜ App herunterladen (soc-bt-check.apk)](https://github.com/cyclemat/simple-open-camper/blob/beta/tools/soc-bt-check.apk)**
– auf der Seite „Download raw file“ tippen. Ab Android 7.

## Wofür ist die App gut?

- **Dein Akku wird vom Panel nicht erkannt.** Die App sagt dir, welcher Typ es ist – so heißt er dann auch im Panel,
  und du kannst ihn dort von Hand zuordnen.
- **Dein Akku ist uns ganz neu.** Die App liest alles aus, was wir für die Einbindung brauchen. Den Bericht schickst
  du uns per Discord, GitHub oder WhatsApp. Das ersetzt die Bildschirmfotos aus nRF Connect.
- **Du willst nur schnell die Werte sehen**, ohne die App des Herstellers.

Die App liest nur. Sie schaltet nichts und verstellt nichts am Gerät.

## Installieren

1. Die Datei über den Link oben aufs Handy laden.
2. Datei antippen. Android fragt, ob dein Browser Apps installieren darf – einmal erlauben
   („Aus dieser Quelle zulassen“).
3. Beim ersten Suchen fragt die App nach der Bluetooth-Erlaubnis („Geräte in der Nähe“) – zulassen.

Eine neuere Version installierst du genauso, einfach über die alte. Die Versionsnummer steht oben in der App.

## Ein Gerät auslesen und den Bericht schicken

1. **Die App des Herstellers ganz schließen.** Die meisten Geräte lassen nur eine Verbindung zu.
2. **„Geräte suchen“** tippen und dicht an das Gerät stellen – es steht dann oben in der Liste.
3. Das Gerät antippen. Die App verbindet sich, liest alle Angaben und hört 15 Sekunden mit.
4. **„Teilen“** tippen und den Bericht schicken.

Im Bericht stehen Name, Bluetooth-Adresse, Signalstärke, die rohen Werbedaten, alle Dienste mit ihren Werten und
alles, was das Gerät gesendet hat. Die Adresse kannst du vor dem Schicken aus dem Text löschen.

## Akku erkennen und Werte anzeigen

Den Schalter **„Akku erkennen und Werte anzeigen“** vor dem Antippen des Akkus einschalten. Bitte nur bei Akkus,
nicht bei Heizungen oder anderen Geräten.

1. Die App probiert der Reihe nach die Leseanfragen der Akku-Typen durch, die zu deinem Akku passen können.
2. Antwortet einer, erscheint die Akku-Seite: Ladezustand, Spannung, Strom, Leistung, Zellspannungen, Temperaturen,
   Zyklen, Lade- und Entlade-Schalter und Schutzmeldungen. Die Werte werden alle zwei Sekunden neu gelesen.
3. Oben steht **„Erkannt als …“** – das ist der Typ, den du im Panel einstellst (siehe [Akkus](Akkus)).
4. **„Bericht“** trennt die Verbindung und zeigt den Textbericht mit den erkannten Werten.

### Diese Typen kennt die App

| Typ | Stand |
|---|---|
| JBD | Auswertung mit echten Daten eines Supervolt-Akkus geprüft |
| JK, Daly/Bulltron, LiTime, ANT, Berger, BT-Battery (PowerBoozt, Wattstunde Nova) | nur mit Testdaten geprüft |
| Super-B, Power Quarry, Renogy (Akku, Pro, Smart Shunt), Eco-Worthy, Vatrer, Enerdrive/TBS | nur mit Testdaten geprüft |
| Offgridtec/Topband/Wattstunde, SmartBat, WattCycle, ECTIVE, intAct, Liontron | nur mit Testdaten geprüft |
| CTEK Battery Sense, Büttner | nur mit Testdaten geprüft; brauchen den Geräte-Code |

„Nur mit Testdaten geprüft“ heißt: Die Auswertung ist dieselbe wie im Panel, lief in der App aber noch an keinem
echten Akku dieses Typs. Wenn du so einen Akku hast, freuen wir uns über deinen Bericht – auch wenn alles stimmt.

**Feld „Geräte-Code“:** nur nötig bei CTEK Battery Sense, Büttner und JBD-Akkus mit Passwort. Sonst leer lassen.

## Breite Suche bei unbekannten Akkus

Antwortet kein bekannter Typ, fragt die App **„Breite Suche starten?“**. Sie schickt dann die Leseanfragen aller
Typen (rund 30) an jeden Schreib-Eintrag des Geräts und hält jede Antwort im Bericht fest. Das dauert etwa zwei
Minuten; das Handy solange dicht am Akku lassen.

- Es bleiben reine Leseanfragen. Bei JBD und Super-B gehört die Anmeldung dazu.
- In Dienste für Firmware-Updates schreibt die App nie.
- Findet sie in den Antworten etwas, das wie Zellspannungen oder eine Gesamtspannung aussieht, steht das als
  **Vermutung** im Bericht.

Den Bericht danach bitte schicken – mit einer Antwort können wir meist sagen, welches Protokoll der Akku spricht.

## Wenn etwas nicht klappt

| Was passiert | Was hilft |
|---|---|
| Das Gerät steht nicht in der Liste | Hersteller-App schließen, Bluetooth am Handy aus- und einschalten, näher herangehen |
| „keine Verbindung nach 20 s“ | Ein anderes Handy, das Panel oder die Hersteller-App ist noch verbunden – dort trennen |
| Die Akku-Seite kommt nicht | Der Akku ist uns unbekannt: breite Suche starten und den Bericht schicken |
| Die Werte bleiben stehen und werden blass | Die Verbindung ist weg – „Zurück“ und noch einmal antippen |

## Ohne Installation: im Browser

Dasselbe Auslesen gibt es auf der [Diagnose-Seite](Diagnose) im Reiter
„Bluetooth-Gerät auslesen“ für Chrome auf Android. Der Browser sieht aber weniger als die App (keine Adresse, meist
keine rohen Werbedaten, nur Dienste aus einer festen Liste) und zeigt keine Akku-Werte an.

## Für Bastler

Der Quellcode liegt im Projekt unter `tools/bt-check/`. Jedes Protokoll ist eine eigene Java-Klasse im Ordner
`proto/` und lässt sich am PC ohne Handy prüfen. Bauen ohne Gradle: `python tools/bt-check/build_apk.py`.

Siehe auch: [Akkus](Akkus) · [Diagnose-Seite](Diagnose) · [Werkzeuge](Werkzeuge)
