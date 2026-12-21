# GX Display Emulation (große, 800 × 480 und runde Panels)

**Gehört zu [Victron](Victron)**

## 📟 GX Display Emulation *(Beta)*

Auf den Panels mit **1024 × 600** – **Waveshare 7"** und **Elecrow CrowPanel P4 7"** (auch 9" und 10,1" mit derselben
Firmware), voll und in der Victron Edition – und *(Beta, ungetestet)* auf den Panels mit **800 × 480** (CrowPanel P4 5",
Waveshare 4,3" und 7" ohne B, CrowPanel S3 7"; gleiche Aufteilung, etwas kleiner) – kann eine **ganze Seite wie das
Display eines Victron GX** aussehen und funktionieren, angelehnt an Victrons Oberfläche **GUI v2**. Unten sitzt eine Leiste mit fünf Bereichen:

| Bereich | Was du siehst |
|---|---|
| **Kurzinfo** | Ladestand als großer Ring mit Spannung, Strom, Leistung und Restzeit; links Solar und Landstrom (Balken = Anteil am Eingangslimit), rechts AC- und DC-Verbraucher; darunter vier Füllstände |
| **Übersicht** | AC-Eingang, Wechselrichter/Lader, AC-Verbraucher, Solar, Batterie und DC-Verbraucher – laufende Punkte auf den Leitungen zeigen, wohin die Energie fließt. Antippen öffnet das Detailfenster (Eingangslimit, Ein/Aus) |
| **Füllstände** | Tanks mit Füllung von unten in der Farbe des Inhalts, dazu Temperatursensoren – vom GX und von den Sensoren am Panel (Gas, Bluetooth-Tankmodule, Klimasensoren). Im Editor einzeln abwählbar |
| **Meldungen** | Alarme, Warnungen und Infos des GX mit Gerät und Uhrzeit, einzeln oder alle quittieren; eine rote Zahl an der Leiste zeigt offene Meldungen |
| **Einstellungen** | die Einstellungen des GX wie in GUI v2: Allgemein, Konnektivität, VRM, Integrationen, System-Setup – mit Schaltern, Auswahllisten und Zahlenfeldern |

<p align="center">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-kurzinfo.png" alt="GX Display Emulation: Kurzinfo mit Ladestand-Ring, Solar, Netz, AC- und DC-Verbrauchern" width="49%">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-uebersicht.png" alt="GX Display Emulation: Übersicht mit Energiefluss zwischen Netz, Wechselrichter/Lader, Verbrauchern, Solar und Batterie" width="49%">
</p>
<p align="center">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-meldungen.png" alt="GX Display Emulation: Meldungen des GX, Reiter Aktiv und Verlauf" width="49%">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-einstellungen.png" alt="GX Display Emulation: Einstellungen des GX, Seite Anzeige und Erscheinungsbild" width="49%">
</p>

### Was heißt hier „Emulation“?

Das Panel zeigt **kein Bild vom GX**. Der GX schickt keine Bildschirminhalte übers Netz: GUI v2 läuft auf dem GX selbst
(GX Touch bzw. HDMI) und bei der Remote Console als Programm im Browser. Das Panel baut die Ansicht deshalb
**selbst nach**:

- Die Werte kommen **direkt vom Cerbo GX per MQTT** – im lokalen Netz, ohne Cloud, über dieselbe Verbindung wie die
  Victron-Kacheln (siehe [Victron Cerbo GX](Akkus-und-Victron)).
- Gezeichnet wird alles **im Panel-Design**. Aufbau und Bedienung orientieren sich an GUI v2, es ist aber keine Kopie
  des Victron-Bildschirms.
- Das **Einstellungsmenü** wird aus der quelloffenen Victron-Oberfläche GUI v2 erzeugt (`tools/gen_gx_menu.py`): Seiten,
  Texte (Deutsch, Englisch, Spanisch, Französisch) und GX-Pfade stammen von dort. Lizenz „Victron Energy OS license v1“,
  Hinweis in `src/gxmenu/LICENSE-victron.txt` – *This code is based on Victron Energy code*. Kein offizielles Produkt
  von Victron Energy.
- Änderungen gehen **sofort an den GX**. Alles außer den Anzeige-Einstellungen des GX fragt vorher nach.
- Ein Einstellungspunkt erscheint nur, wenn dein GX ihn liefert – was dein System nicht hat, bleibt unsichtbar.
- Das Panel fragt nur die Werte der gerade offenen Einstellungsseite ab (schont Speicher und Netz).

Ohne Cerbo GX funktionieren Kurzinfo, Übersicht und Füllstände trotzdem – mit den Werten der Bluetooth-Geräte
(Instant Readout, Akkus, Gas). Meldungen und Einstellungen brauchen den GX.

**Noch nicht dabei:** Seiten einzelner Geräte (z. B. die MultiPlus-Einstellungen), Knöpfe wie „GX neu starten“ und
Texteingaben.

### Runde Panels *(Beta, ungetestet)*

Auf den runden Panels (1,46" mit Drehknopf, rundes 4") ist die Victron-Übersicht **ein Eintrag in der Kachelfolge**
mit eigenen Kreis-Ansichten. Hoch- und Runterwischen wechselt den Bereich, die Punkte rechts zeigen, wo du bist:

- **Kurzinfo** – der Ladestand-Ring läuft am Displayrand entlang, in der Mitte Ladestand und Leistung, ringsum Solar,
  Netz, AC und DC.
- **Übersicht** als Kompass – die Batterie in der Mitte, Netz, Solar, AC und DC drumherum, laufende Punkte zeigen den
  Energiefluss.
- **Füllstände** – je Tank oder Sensor ein Bildschirm, der ganze Kreis füllt sich von unten.
- **Meldungen** – eine offene Meldung pro Bildschirm, der Rand leuchtet in ihrer Farbe; Knopf drücken (oder
  „Quittieren“ antippen) quittiert. Der LED-Ring des 1,46" pulsiert rot, solange eine GX-Meldung offen ist.
- **Einstellungen als Drehliste** – drehen = blättern, drücken = ändern bzw. Unterseite öffnen, lang drücken =
  zurück. Ohne Drehknopf: oben bzw. unten tippen blättert, die Mitte antippen ändert.

Eingeschaltet wird sie im Browser-Editor mit **„Victron-Übersicht am runden Display“**.

### GX-Seite einrichten

1. Den Cerbo GX mit dem Panel verbinden (am GX MQTT einschalten, am Panel unter **Einstellungen → Victron** die
   Adresse eintragen).
2. Im Browser-Editor eine Seite wählen oder mit **+** eine neue anlegen.
3. Rechts unter **Inhalt der Seite** den Schalter **„Ganze Seite: Victron-Übersicht“** einschalten und speichern.
   Die Kacheln dieser Seite bleiben gespeichert und kommen zurück, wenn du den Schalter wieder ausschaltest.
4. Optional: unter **Füllstände** einzelne Tanks und Sensoren abwählen, und unter **Einstellungen → Anzeige**
   „Nur das Einstellungs-Symbol zeigen“ wählen – dann verschwinden Seitenreiter und Uhr oben, die Seiten wechselst du
   durch Wischen.

### In der Live-Ansicht und der App *(ab 0.2.29, Beta)*

Die Victron-Seite erscheint auch in der **Live-Ansicht** (`http://<panel>/live`) und in der App **S.O.C. Live** mit
echten Werten: **Kurzinfo**, **Übersicht**, **Füllstände** und **Meldungen** (mit Quittieren) wie am Panel. Ein Kasten
antippen zeigt alle Werte des Geräts. Seit 0.2.55 *(Beta)* gibt es dort auch die **GX-Einstellungen**: Bereiche
oben antippen, Schalter, Auswahl und Zahlen ändern; alles außer den Anzeige-Einstellungen des GX fragt vorher nach.
Eine Seite **„Ganze Seite: Heizung“** zeigt in der Live-Ansicht zeigt sie die Heizung mit Werten und Bedienung.

---

← Zurück zu [Victron](Victron)
