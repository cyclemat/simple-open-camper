# 🛰️ GPS-Empfänger

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug) · Stand: *Beta, an keinem Modul getestet* · Anbindung:
Kabel (UART) · seit 0.2.36 · nur Panels (nicht Satelliten, nicht Victron Edition)

Ein kleines GPS-Modul am Panel liefert Uhrzeit, Standort und Geschwindigkeit – und passt als **Wegfahr-Alarm** auf das
Fahrzeug auf. Die Werte erscheinen wie die Anschlüsse eines Satelliten **„GPS“**.

> Ab 0.2.46 lässt sich der Wegfahr-Alarm auch als Melder in die [Alarmanlage](Alarmanlage) aufnehmen – dann schaltet die Alarmanlage ihn mit scharf und löst mit Sirenen und Licht aus.

## Passende Module

| Modul | Satellitensysteme | Bemerkung |
|---|---|---|
| u-blox **NEO-6M** (z. B. „GY-GPS6MV2“) | nur GPS | günstig, reicht für alles hier |
| u-blox **NEO-7M** | GPS oder GLONASS | |
| u-blox **NEO-M8N** | GPS + GLONASS (+ Galileo, BeiDou) | schnellster Fix, Galileo per Schalter |
| ATGM336H und andere NMEA-Module | GPS + BeiDou | Modultyp wird nicht erkannt |

Steht auf einem „NEO-6M“ auch GLONASS, ist es oft ein Nachbau mit anderem Chip – das Panel nimmt jede NMEA-Ausgabe.

**Bezugsquelle:** [GPS-Modul bei Amazon](https://link.amazon/B0j4vNdo6) · [GPS-Antenne bei Amazon](https://link.amazon/B02YhHAwh)

## Was geht

| Wert in der Geräteliste („GPS“) | Kachel |
|---|---|
| GPS-Position (an = Empfang, Unterzeile = Standort) | an/aus |
| Fährt (ab 10 km/h, aus nach 60 s Stillstand) | an/aus |
| Geschwindigkeit (km/h, unter 10 km/h immer 0 – gegen das Zittern im Stand), Höhe (m), Fahrtrichtung (°), GPS-Satelliten | Wert |
| Wegfahr-Alarm (ausgelöst), Abstand zum Abstellort (m) | an/aus, Wert |
| Wegfahr-Alarm scharf | Schalter |

Dazu: **Uhrzeit** für das Panel, wenn es keine aus dem Internet bekommt (z. B. unterwegs ohne WLAN).

## Anschluss

```
GPS-Modul        Panel
VCC  ─────────── 5 V   (3,3 V geht auch)
GND  ─────────── GND
TX   ─────────── RX-Pin (frei wählbar)
RX   ─────────── TX-Pin (optional)
```

- **5 V empfohlen** – die Module haben einen eigenen Regler, brauchen ca. 45 mA. TX/RX arbeiten mit 3,3 V und dürfen
  direkt an den ESP32.
- **TX-Pin ist optional:** Ohne ihn liest das Panel nur mit. Mit ihm erkennt es den Modultyp (NEO-6/7/M8) und kann beim
  NEO-M8 Galileo einschalten.
- Antenne mit freier Sicht zum Himmel (unter Kunststoff geht, unter Blech nicht). Der erste Fix kann draußen einige
  Minuten dauern.
- CrowPanel P4: die UART1-Buchse (RX 48 / TX 47) bietet sich an – sie ist aber auch die Vorbelegung für den
  [LIN-Bus](Truma-CP-Plus-LIN). Beides gleichzeitig geht nicht, das Panel meldet doppelt belegte Pins.

## Einrichten

1. Editor → **Einstellungen → Fahrzeug** → **GPS-Empfänger** einschalten.
2. Schnittstelle (UART), **RX-Pin** und ggf. **TX-Pin** eintragen, Baudrate auf **Automatisch** lassen → **Speichern**.
3. Nach einigen Sekunden zeigt der Zustand das Modul, die Satelliten und – sobald der Fix da ist – den Standort mit
   Link zur Karte.
4. Werte in der Geräteliste unter **„GPS“** aufs Panel ziehen.

**Ohne GPS-Modul: Position vom Meshtastic-Gerät** *(ab 0.2.48, Beta)* – hat dein [Meshtastic](Meshtastic)-Gerät am
Panel ein GPS, stelle hier **Quelle: „Meshtastic-Gerät (GPS im Gerät)“** ein. Kein Kabel, keine Pins; alles oben und
unten (Uhrzeit, Fährt, Wegfahr-Alarm) läuft genauso. Das Gerät meldet seltener als ein Modul – für den Wegfahr-Alarm
am Meshtastic-Gerät ein kurzes Positions-Intervall einstellen. Eine Position gilt hier 15 min lang.

**Ohne GPS-Modul: Standort vom Handy** *(ab 0.2.50, Beta)* – die [App S.O.C. Live](App) (Android und iPhone, ab 0.2.50) kann den
Standort des Handys ans Panel schicken. In der App die Einrichtung öffnen (Android: **Zurück-Taste lange drücken**,
iPhone: **mit zwei Fingern eine Sekunde drücken**) → **„GPS erneuern“**; mit
**„Beim Öffnen der App automatisch schicken“** passiert das bei jedem Öffnen (höchstens alle 5 min). Ist GPS am Panel
noch aus, schaltet es sich dabei mit **Quelle „Handy (App S.O.C. Live)“** selbst ein. Der Standort gilt 24 Stunden –
für Wetter-Standort, Uhrzeit (wenn kein Internet) und Platzhalter wie `{GPS}` in Regeln. **„Fährt“ und den
Wegfahr-Alarm gibt es damit nicht** – das Handy ist ja meist nicht im Fahrzeug. Die App schickt den Standort nur,
solange sie offen ist, nie im Hintergrund.

## Wegfahr-Alarm

1. Radius einstellen (10–5000 m, ab Werk 50 m).
2. **Scharf schalten** – im Editor, per Kachel „Wegfahr-Alarm scharf“ oder per [Regel](Regeln). Das Panel merkt sich
   den aktuellen Standort (dafür braucht es Empfang).
3. Ist das Fahrzeug **länger als 10 s weiter als der Radius** weg: Meldung am Panel, Alarmton (höchstens 2 min) und –
   wenn [Nachrichten aufs Handy](Regeln#nachrichten-aufs-handy-ntfy) eingerichtet sind – eine **Nachricht aufs Handy** mit Kartenlink.
4. Zurück im Radius für 30 s → Alarm endet. Ohne Empfang gibt es keinen Alarm (keine Fehlalarme in der Garage).

Der Alarm braucht Strom am Panel und hilft nur, solange das Handy die Nachricht empfangen kann (Internet am Panel).

### Code zum Ausschalten (ab 0.2.46, Beta)

Unter **Einstellungen → Fahrzeug → GPS** lässt sich ein **Code mit 4–8 Ziffern** einrichten. Dann schaltet die Kachel
„Wegfahr-Alarm scharf“ am Panel nur noch nach Eingabe des Codes über einen **Ziffernblock** aus. Nach 5 falschen
Codes ist die Eingabe gesperrt (1 min, dann 2, 4, 8 bis 15 min). Das Panel speichert nur eine Prüfsumme, nicht den
Code. Im Webinterface, in der App und in Regeln geht das Ausschalten ohne Code (dort schützt das Panel-Passwort).
Code vergessen? Im Webinterface einen neuen speichern oder den Code entfernen.

### Regel-Vorlagen (ab 0.2.46)

Im Regel-Editor unter **Vorlagen**: „Wegfahr-Alarm Licht“ (ein Licht oder Relais 5 min an, sobald der Alarm auslöst)
und „abends scharf“ (22:00) / „morgens aus“ (07:00). Die Kacheln „Wegfahr-Alarm“ und „Wegfahr-Alarm scharf“ müssen
dafür auf einer Seite liegen.

## Gut zu wissen

- Baudrate „Automatisch“ probiert 9600, 38400, 115200, 57600 und 4800 Baud.
- Galileo beim NEO-M8 wird nur im Arbeitsspeicher des Moduls eingeschaltet und nach jedem Neustart neu gesetzt.
- Diagnose: serieller Befehl `gps`.
- Protokoll: [docs/protokolle/gps_nmea_ubx.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/gps_nmea_ubx.md)

---

← Zurück zu [Fahrzeug](Fahrzeug)
