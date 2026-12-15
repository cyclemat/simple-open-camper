# 🌦️ Wetter

**Einstellungen → Fahrzeug → Wetter** (Editor: Reiter Fahrzeug) · Stand: *Beta, am Gerät ungetestet* · Anbindung:
Internet (Open-Meteo) · seit 0.2.44

Das Panel holt das Wetter für den Standort aus dem Internet und zeigt es als **ganze Seite „Wetter“** – jetzt und für
die nächsten 7 Tage. Die Einzelwerte stehen außerdem in der Geräteliste unter **„Wetter“**, für Kacheln und Regeln.
Idee aus [Issue #20](https://github.com/cyclemat/simple-open-camper/issues/20).

Die Wetterdaten kommen von **[Open-Meteo.com](https://open-meteo.com)** – kostenlos, ohne Konto und ohne Schlüssel
(für private, nicht-kommerzielle Nutzung; Daten unter CC BY 4.0).

## Was geht

**Ganze Seite „Wetter“** (Seite wählen → *Ganze Seite: Wetter*):
- oben **jetzt**: Wettersymbol, Temperatur, Wetterlage, Ort, gefühlte Temperatur, Wind mit Richtung, Böen,
  Luftfeuchte, Luftdruck, Sonnenauf- und -untergang
- darunter die **nächsten 7 Tage**: Höchst- und Tiefstwert, Regenwahrscheinlichkeit, Regenmenge
- quer nebeneinander, in der Hochkant-Firmware untereinander; auch in der Live-Ansicht im Browser

**Werte in der Geräteliste („Wetter“)** – als Kachel oder in Regeln:

| Wert | Kachel |
|---|---|
| Temperatur (Wetter) – mit Wetterlage als Unterzeile | Wert |
| Gefühlt, Höchstwert heute, Tiefstwert heute (°C) | Wert |
| Wind (mit Richtung), Windböen (km/h) | Wert |
| Luftfeuchte (%), Luftdruck (hPa) | Wert |
| Regen heute (mm), Regenwahrscheinlichkeit heute (%) | Wert |
| Niederschlag jetzt | an/aus |

Beispiel-Regel: *Wenn „Windböen“ über 50 km/h → Nachricht aufs Handy „Markise einfahren!“*.

## Einrichten

1. **Einstellungen → Fahrzeug → Wetter**: Schalter **Wetter abrufen** einschalten.
2. **Standort** festlegen – eine der beiden Möglichkeiten:
   - **GPS-Empfänger** am Kabel ([GPS](Fahrzeug-GPS)): Ist er eingerichtet und hat eine Position, nimmt das Panel
     automatisch den aktuellen Standort. Unterwegs holt es neue Daten, sobald das Fahrzeug einige Kilometer weiter steht.
   - **Ort von Hand**: Im Feld **Ort suchen** einen Ortsnamen eingeben und **Suchen** drücken, dann den richtigen Ort
     antippen. Breite und Länge lassen sich auch direkt eintragen.
     Die Suche läuft im Browser (Handy/PC braucht dafür Internet), das Panel bekommt nur die Koordinaten.
   - Mit GPS-Empfänger lässt sich unter **Standort** wählen: *vom GPS, sonst der Ort von Hand* oder *immer der Ort von Hand*.
3. Eine Seite wählen und **Ganze Seite: Wetter** einschalten – oder einzelne Werte als Kacheln aufs Panel ziehen.

Das Panel holt alle **30 Minuten** neue Daten. **Jetzt abrufen** holt sie sofort.

## Gut zu wissen

- **Das Panel braucht Internet** (WLAN mit Internet oder Mobilfunk-Modem). Ohne Internet bleiben die letzten Daten
  stehen; nach 3 Stunden gelten sie als veraltet.
- **Datenschutz:** Der Standort wird vor dem Senden auf **2 Nachkommastellen gerundet** (etwa 1 km). Open-Meteo bekommt
  sonst nichts vom Panel.
- **Verschlüsselung:** Die P4-Panels (und das runde Panel) holen die Daten verschlüsselt per **HTTPS**. Die S3-Panels
  (Waveshare, ältere CrowPanel) holen sie **unverschlüsselt per HTTP** – eine verschlüsselte Verbindung bräuchte dort
  rund 40 KB des knappen internen Arbeitsspeichers. Übertragen werden nur der gerundete Standort und die Wetterdaten.
- **Speicher:** Ausgeschaltet braucht das Wetter keinen Arbeitsspeicher. Eingeschaltet läuft der Abruf nur ein, zwei
  Sekunden alle 30 Minuten in einer kurzen Aufgabe, die sich danach beendet.
- Diagnose: serieller Befehl **`wetter`** (Stand, Standort, letzte Werte).

## Fehlersuche

| Meldung | Bedeutung |
|---|---|
| Kein Standort – GPS ohne Position … | GPS hat (noch) keine Position und kein Ort ist von Hand eingetragen |
| Kein Standort eingetragen | Ort suchen oder Breite/Länge eintragen |
| keine Verbindung (…) | Panel hat kein Internet oder Open-Meteo ist nicht erreichbar – nächster Versuch nach 2 bzw. 10 min |
| Noch keine Wetterdaten | Gerade eingeschaltet, der erste Abruf kommt in wenigen Sekunden |
