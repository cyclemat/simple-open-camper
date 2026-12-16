# Symbole für Kacheln (eingebaute und eigene)

**Einstellungen → [Anzeige](Anzeige)**

### 🎨 Symbole für Kacheln

Jede Kachel bekommt im Editor ein Symbol (Eigenschaften → Symbol): **Auto** wählt nach Gerätetyp, darunter die
eingebauten Gruppen **Wohnen** (Lampen, Steckdose, Ventilator, Heizung, Räume …) und **Boot und Technik** (Anker, Boot,
Segelboot, Motor, Kraftstoff, Wellen für die Bilgepumpe, Wasser, Dusche, WC, Rohr, Kompass, Leuchtturm, Rettungsring,
Sirene, Funk, Wind, Markise, Leiter, Fisch, Taschenlampe, Solar, Kühlen). Die Symbole stammen aus dem Phosphor-Satz (MIT).

**Kachel-Art „Nur Symbol“** *(Beta)*: im Editor bei der Kachel unter **Darstellung** einschalten – geht für jede Kachel
(Lampen, Schalter, Gasflaschen, Akkus, Victron, Heizung, Sensoren, Satelliten …). Rahmen und Text fallen weg, das Symbol
füllt die Kachel und wächst mit, wenn du sie größer oder kleiner ziehst (ab 40 × 40 Pixel). Die Farbe zeigt den Zustand
wie bei der normalen Kachel (Licht in seiner Farbe, aus grau, Füllstände in ihrer Ampelfarbe), Antippen und langes
Drücken wirken wie bei der normalen Kachel – zum Beispiel für Lampen auf einem Grundriss als Seitenhintergrund.

**Kachel-Art „Nur Wert“** *(Beta)*: ebenfalls unter **Darstellung**. Die Kachel zeigt nur den großen Wert der normalen
Kachel – etwa „62 %“, „13,30 V“ oder „21,5 °C“ – ohne Rahmen, Symbol und Namen; die Schrift wächst mit der Kachel.
Knappe Werte (unter 15 %) werden rot, eingeschaltete Lichter zeigen ihre Farbe. Praktisch für Temperaturen oder
Füllstände direkt auf dem Grundriss. Beide Arten gibt es nicht auf dem runden Panel.

**Eigene Symbole** (Gruppe „Eigene“, bis zu 96 je Panel):
- **Hochladen im Editor:** in der Symbolauswahl auf **+** oder unter Einstellungen → Anzeige → Eigene Symbole
  „PNG hochladen“. Der Browser bringt das Bild auf 96 × 96 Pixel und schickt es ins Panel (Flash). Name = Dateiname
  ohne Endung (klein, a–z, 0–9, - und _).
- **Symbolkatalog von Home Assistant:** Knopf **HA** in der Symbolauswahl öffnet die Suche in den Material Design
  Icons (englische Namen wie hinter `mdi:` in Home Assistant, z. B. `sofa`, `garage`, `robot-vacuum`). Das gewählte
  Symbol wird als eigenes Symbol `mdi-<name>` aufs Panel geladen; dafür braucht der Browser Internet (jsDelivr).
- **SD-Karte** (P4 und Waveshare): PNG-Dateien in den Ordner `icons` legen, Dateiname = Name des Symbols. Nach dem
  Einstecken unter Einstellungen → Anzeige „SD-Karte neu einlesen“ oder das Panel neu starten.
- **Bildvorgabe:** durchsichtiger Hintergrund, Zeichnung in einer Farbe (weiß oder schwarz), quadratisch, 96 bis
  512 Pixel, höchstens 300 KB. Ohne Durchsichtigkeit gilt „dunkel = Symbol“ (schwarze Zeichnung auf weißem Grund). Das
  Panel zeigt das Symbol in der jeweiligen Kachelfarbe, genau wie die eingebauten.
- **Speicher:** je Symbol etwa 3,5 KB PSRAM, kein interner RAM. Zusatzdisplays und die App zeigen für eigene Symbole
  das automatische Symbol der Kachel.
- **Entfernen:** Einstellungen → Anzeige → Eigene Symbole (nur Flash; Dateien auf der SD-Karte am PC löschen).

---

← Zurück zu [Anzeige](Anzeige)
