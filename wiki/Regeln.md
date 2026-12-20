# Regeln – Automatik im Panel

Regeln schalten automatisch: **wenn** etwas passiert, **und falls** eine Bedingung stimmt, **dann** führt das Panel
Aktionen aus. Beispiele: Bewegungsmelder schaltet das Licht für 2 Minuten ein, ein Zigbee-Taster dimmt das Licht,
eine Nachricht kommt aufs Handy, wenn der Akku unter 20 % fällt.

- Die Regeln laufen **im Panel** – ohne Browser, ohne Home Assistant, ohne Internet.
- Ausgewertet wird nur, wenn etwas passiert (Meldung eines Geräts, Uhrzeit, Zeitgeber). Es gibt keine Dauerschleife,
  das spart Strom und Rechenzeit.
- Bearbeitet wird mit **Bausteinen** (Blockly) in der Weboberfläche. Das Panel liefert den Baustein-Editor selbst aus,
  dafür braucht der Browser kein Internet.

**Welche Panels?** Alle P4-Panels (CrowPanel P4 7"/9"/10,1" und 5", Waveshare P4 rund), das runde CrowPanel 1,46"
und das Freenove 2,8". Die Panels mit ESP32-S3 und großem RGB-Bildschirm (Waveshare 7B / 4.3B / 7", CrowPanel S3 7")
haben keine Regeln – dort ist kein Platz im Speicher.

---

## Wo finde ich die Regeln?

| Wo | Was |
|---|---|
| Weboberfläche, Knopf **Regeln** oben (am Handy: Leiste unten → Regeln) | Liste aller Regeln: einschalten/ausschalten, **Jetzt ausführen**, Zustand („zuletzt vor 3 min“, „läuft (wartet)“, Fehler). Darunter **Regeln bearbeiten** – öffnet den Baustein-Editor im Vollbild. |
| Am Panel, Einstellungen → **Regeln** | Regeln ein- und ausschalten und zum Testen ausführen. Bearbeiten geht nur in der Weboberfläche. |

![Weboberfläche: Knopf Regeln oben rechts](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/menue_weboberflaeche.svg)

---

## Aufbau einer Regel

Im Editor ziehst du Bausteine aus den Gruppen links auf die Fläche. Jede Regel ist ein großer Block mit drei Fächern:

```
┌ Regel  [Flurlicht]                       aktiv ☑
│ wenn       ← Auslöser (einer oder mehrere)
│ und falls  ← Bedingung (optional)
│ dann       ← Aktionen (der Reihe nach)
└
```

Mehrere Auslöser untereinander bedeuten **oder**: Jeder davon startet die Regel. Die Aktionen laufen von oben nach
unten. Am Ende **Speichern** (oben rechts im Editor) – erst dann übernimmt das Panel die Regeln.

### Auslöser („wenn“)

| Baustein | Löst aus, wenn … | Beispiel |
|---|---|---|
| **Taster** … **Taste** 1–6 **kurz / doppelt / lang** | ein Zigbee-Taster gedrückt wird | Tuya TS0044, Taste 1 kurz |
| **Zigbee** … **meldet** … **gleich** … | ein Zigbee-Gerät einen neuen Wert meldet; „gleich“ leer = jeder Wert | Bewegungsmelder `occupancy` = `true`, Türkontakt `contact` = `false` |
| **MQTT-Topic** … **meldet** … **gleich** … | auf einem [eigenen MQTT-Topic](MQTT#eigene-mqtt-topics) eine Nachricht ankommt – auch bei gleichem Wert; „gleich“ leer = jede Nachricht *(Beta)* | Taster an einem ESP, `action` = `single` |
| **Gerät** … **ändert sich** | eine Kachel ein-/ausgeschaltet wird oder einen neuen Wert hat (nur Geräte mit Kachel) | Bordbatterie, Gasflasche, Licht |
| **täglich um** hh:mm | die Uhrzeit erreicht ist | 07:30 Licht an |
| **alle** n Sekunden/Minuten | ein Zeitgeber abläuft | alle 5 Minuten prüfen |
| **nach dem Start des Panels** | das Panel neu gestartet ist | Grundzustand herstellen |

### Bedingungen („und falls“)

| Baustein | Bedeutung |
|---|---|
| **Vergleich** (=, ≠, <, >, ≤, ≥) | zwei Werte vergleichen, z. B. *Füllstand von Bordbatterie* < 20 |
| **und / oder** | zwei Bedingungen verknüpfen |
| **nicht** | Bedingung umkehren |
| **Uhrzeit zwischen** … **und** … | nur in diesem Zeitraum, auch über Mitternacht (20:00–06:00) |

### Werte (für Vergleiche)

| Baustein | Liefert |
|---|---|
| **Wert** … **von** (Zigbee) | einen Messwert eines Zigbee-Geräts, z. B. `temperature`, `illuminance` |
| **Gerät** … (Kachel) | von einer Kachel: **an/aus**, **Füllstand** (%), **Wert** (z. B. Temperatur) |
| **an / aus**, Zahl, Text, wahr/falsch | feste Werte zum Vergleichen |

### Aktionen („dann“)

| Baustein | Macht |
|---|---|
| **Zigbee** … an / aus / umschalten | Zigbee-Gerät schalten |
| **Zigbee** … **setze** … **auf** … | beliebigen Wert setzen, z. B. `brightness` auf 120 |
| **Gerät** … an / aus / umschalten | eine Kachel schalten – genau wie Antippen am Panel (Licht, Relais, Shelly …) |
| **Helligkeit von** … **auf** … % | Licht dimmen |
| **Gerät** … **dunkler um** … % – **unter** … % wieder bei 100 % anfangen | je Auslösung eine Stufe dunkler, dann wieder hell (Dimmen mit einem Taster) |
| **warte** n Sekunden/Minuten | Pause. Kommt währenddessen der Auslöser erneut, **beginnt die Regel von vorn** – ideal für Bewegungslicht (Zeit verlängert sich) |
| **Regel** … ein / aus / umschalten | eine andere Regel aktivieren oder stilllegen |
| **Meldung auf dem Panel** | Hinweis auf dem Bildschirm |
| **Nachricht aufs Handy** (Titel, Text, Wichtigkeit) | Push-Nachricht über ntfy – siehe unten |
| **MQTT senden an** … **Inhalt** … (merken) | schreibt auf ein Topic des MQTT-Brokers, `{Name einer Kachel}` wird ersetzt – siehe [Eigene MQTT-Topics](MQTT#eigene-mqtt-topics) *(Beta)* |
| **Meshtastic-Nachricht an** … (Text) | Nachricht übers LoRa-Mesh, ohne Internet – siehe [Meshtastic](Meshtastic) *(Beta)* |
| **Ton abspielen** (Gong / Piep / Alarm oder Ansage) | nur P4 mit Lautsprecher, siehe [Ton & Musik](Ton-und-Musik) |
| **Musik** abspielen / Pause / weiter / Lautstärke | nur P4 mit Lautsprecher |

**Werte im Text:** In „Meldung auf dem Panel“, „Nachricht aufs Handy“ und „Meshtastic-Nachricht“ wird
`{Name einer Kachel}` durch ihren aktuellen Wert ersetzt, z. B. `Akku {Bordbatterie}` → „Akku 18 %“. Seit 0.2.36 außerdem:

| Platzhalter | wird zu |
|---|---|
| `{GPS}` | Position `52.52000,13.40500` (GPS-Empfänger am Kabel), ohne Empfang „kein GPS-Empfang“ |
| `{GPS-Karte}` | Kartenlink (OpenStreetMap) zur Position |
| `{GPS-Tempo}`, `{GPS-Höhe}` | Geschwindigkeit in km/h, Höhe in m |
| `{Uhrzeit}`, `{Datum}` | z. B. „14:05“, „11.12.2026“ |
| `{Schlüssel}` | Wert eines Geräts, das **nicht** als Kachel auf dem Panel liegt – mit seinem internen Schlüssel (für Fortgeschrittene: Feld `key` in `http://<panel>/api/devices`) |

Beispiel: Wegfahr-Alarm → Nachricht aufs Handy „Camper bewegt sich! {GPS-Karte}“.

**Virtuelle Schalter** *(Beta, seit 0.2.33)*: Schalter ohne Gerät, z. B. „Nachtmodus“ oder „Urlaub“ – angelegt im
Editor unten in der Geräteliste ([Weboberfläche](Weboberflaeche)). In den Bausteinen „Gerät … ändert sich“,
„Gerät …“ (Bedingung) und „Gerät … an / aus / umschalten“ stehen sie wie jedes andere Gerät zur Auswahl – auch ohne
Kachel. So kann eine Regel z. B. nachts das Bewegungslicht dunkler schalten, solange „Nachtmodus“ an ist.

---

## Vorlagen

In der Gruppe **Vorlagen** liegen fertige Regeln. Sie nehmen sich passende Geräte von deinem Panel (ersten
Bewegungsmelder, ersten Taster, erstes Licht). Vorlage auf die Fläche ziehen, Geräte prüfen, Speichern.

| Vorlage | Was sie tut |
|---|---|
| **Bewegungslicht** | Bewegungsmelder meldet Bewegung → Licht an, 2 min warten, Licht aus. Jede neue Bewegung verlängert. |
| **Bewegungslicht per Taster an/aus** | Taste 1 doppelt → Regel „Bewegungslicht“ ein-/ausschalten (z. B. nachts aus). Zusammen mit der ersten nehmen. |
| **Licht per Taster** | Taste 1 kurz → Licht umschalten |
| **Dimmen per Taster** | Taste 2 kurz → je Druck 20 % dunkler, unter 10 % wieder 100 % |
| **Akku fast leer** | Bordbatterie ändert sich **und falls** Füllstand < 20 → Nachricht aufs Handy „Akku nur noch {Bordbatterie}“ (nur Panels mit ntfy) |

---

## Beispiele

**1. Licht im Vorzelt bei Dunkelheit per Bewegungsmelder**

```
Regel „Vorzelt“
  wenn       Zigbee [Bewegungsmelder Vorzelt] meldet [occupancy] gleich [true]
  und falls  Uhrzeit zwischen 19:00 und 06:00
  dann       Gerät [Vorzeltlicht] an
             warte 3 Minuten
             Gerät [Vorzeltlicht] aus
```

**2. Gasflasche fast leer – Gong und Nachricht**

```
Regel „Gas knapp“
  wenn       Gerät [Gasflasche links] ändert sich
  und falls  Gerät [Gasflasche links] Füllstand < 15
  dann       Ton abspielen [Gong]
             Nachricht aufs Handy  Titel „Camper“  Text „Gas nur noch {Gasflasche links}“  wichtig
```

Die Wiederholsperre in den ntfy-Einstellungen verhindert, dass bei jedem neuen Messwert eine Nachricht kommt.

**3. Morgens Licht an**

```
Regel „Guten Morgen“
  wenn   täglich um 07:00
  dann   Helligkeit von [Licht Wohnraum] auf 40 %
```

---

## Nachrichten aufs Handy (ntfy)

Für die Aktion **Nachricht aufs Handy** braucht das Panel Internet und die kostenlose App **ntfy** (Android und iPhone,
ohne Konto).

1. Am Handy ntfy installieren, **„+“** antippen.
2. In der Weboberfläche **Einstellungen → Netzwerk → Nachrichten aufs Handy (ntfy)**: einschalten. Das Panel schlägt
   einen langen, zufälligen **Kanal** vor (wer den Namen kennt, kann mitlesen). Diesen Kanal in der App abonnieren.
3. **Testnachricht senden** – sie muss am Handy ankommen.
4. In den Regeln die Aktion **Nachricht aufs Handy** nehmen (oder die Vorlage „Akku fast leer“).

Weitere Einstellungen: eigener **Server** (Standard ntfy.sh) und **Zugangsschlüssel** für geschützte Kanäle,
**Wiederholsperre** in Minuten (dieselbe Nachricht nicht ständig), **Nachtruhe** von–bis (Nachrichten kommen still,
„dringend“ weiter mit Ton). Wichtigkeit: leise, normal, wichtig, dringend.
Die verschlüsselte Verbindung zum Server besteht nur während des Sendens.

---

## Tipps und Fehlersuche

- **Regel tut nichts?** In der Liste den Zustand ansehen („noch nicht ausgelöst“ = Auslöser kam nie an). Mit
  **Jetzt ausführen** laufen die Aktionen sofort – ohne Auslöser und ohne Bedingung. So prüfst du die Aktionen allein.
- **Gerät fehlt in der Auswahl?** Auslöser „Gerät ändert sich“ und Aktion „Gerät …“ kennen nur Geräte mit einer
  **Kachel** auf dem Panel. Zigbee-Bausteine kennen alle Zigbee-Geräte. Ein Gerät, das es nicht mehr gibt, erscheint
  als „(fehlt)“.
- **Zigbee-Werte** (`occupancy`, `action`, `contact` …) heißen so, wie Zigbee2MQTT bzw. das Zigbee-Modul sie meldet.
- **Schleifen vermeiden:** Eine Regel, die auf „Gerät X ändert sich“ hört und Gerät X selbst schaltet, löst sich
  immer wieder aus.
- Serieller Befehl `rules` zeigt alle Regeln, ihren Stand und die letzten Ereignisse (siehe [Fehlersuche](Fehlersuche)).
- Die Regeln liegen im Panel (`/rules.json`). **Achtung:** Die SD-[Sicherung](Weboberflaeche#sicherung) enthält sie
  derzeit noch nicht – vor einem Komplett-Flash die Regeln notieren bzw. Bildschirmfotos machen.
