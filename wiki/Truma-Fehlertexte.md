# Truma-Fehlertexte im Klartext (Beta)

**Einstellungen → Gas/Heizung → [Heizung](Heizung)**

### ⚠️ Was bedeutet „Störung, Code 504“?

*(Beta – an keinem Panel getestet. Rückmeldungen gern als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues))*

Meldet die Truma-Heizung eine Störung oder Warnung mit Nummer, zeigt das Panel im Heizungsfenster und auf der
Heizungsseite den Knopf **„Was bedeutet das?“**. Er öffnet ein Fenster mit:

- **Bedeutung** des Fehlers,
- **Was tun** – was man selbst prüfen kann,
- **Für die Werkstatt** – Service-Code (z. B. „E504H“) und Hinweise für die Reparatur.

Das geht mit **Truma CP Plus am LIN-Bus**, **Truma Combi direkt** und dem **iNet X**, auch wenn die Heizung an einem
[Satelliten](Satelliten) hängt. Die iNet Box und Alde melden keine Fehlernummer.

**Die Texte liegen auf der SD-Karte, nicht in der Firmware.** Sie stammen von Truma und dürfen deshalb nicht mit dem
Projekt verteilt werden. Ohne Datei zeigt das Panel wie bisher nur „Störung, Code …“.

#### Fertige Datei zum Herunterladen

Für den schnellen Start gibt es eine **freie Sammlung** mit den wichtigsten Fehlercodes (Combi Gas bis und ab 2018,
ältere Combi D, VarioHeat, AquaGo, Klimaanlage – rund 70 Codes mit Bedeutung und Abhilfe). Die Texte sind eigene
Kurzbeschreibungen nach den öffentlichen Bedienungsanleitungen von Truma, ohne Gewähr – sie dürfen weitergegeben werden:

- **[truma-fehler-de.txt](https://github.com/cyclemat/simple-open-camper/raw/main/TrumaSD_Files/truma-fehler-de.txt)** (Deutsch) · **[truma-fehler-en.txt](https://github.com/cyclemat/simple-open-camper/raw/main/TrumaSD_Files/truma-fehler-en.txt)** (Englisch)
- Herunterladen (Rechtsklick → „Ziel speichern unter“) und auf der SD-Karte in den Ordner `panel/` kopieren. Hat das
  Panel dort schon die Beispieldatei angelegt, einfach überschreiben.
- Die Sammlung selbst (für andere Werkzeuge): [TrumaSD_Files](https://github.com/cyclemat/simple-open-camper/tree/main/TrumaSD_Files).

Ausführlicher (Service-Codes, Hinweise für die Werkstatt, rund 1200 Fehler) wird es mit der eigenen Datei aus der
Truma Diagnostic Suite (unten).

#### Die Datei auf der SD-Karte

- Ort: `panel/truma-fehler-de.txt` auf der SD-Karte (für Englisch `truma-fehler-en.txt` usw.). Gibt es die Datei in
  der eingestellten Sprache nicht, nimmt das Panel die englische, sonst die deutsche.
- **Liegt keine Datei auf der Karte**, legt das Panel beim ersten Öffnen der Heizung eine kleine **Beispieldatei** mit
  zwei Fehlernummern ohne Texte an. Eine vorhandene Datei wird nie überschrieben.
- Eine Zeile je Fehler:

  ```
  Schlüssel|Art|Bedeutung|Was tun|Service|Hinweise für den Service
  504|E|<Bedeutung>|<Was tun>|<Service-Code>|<Hinweise für die Werkstatt>
  D504|E|…
  ```

  - **Schlüssel:** die Fehlernummer (gilt für alle Combi). Mit Kennbuchstaben gilt die Zeile nur für eine
    Gerätefamilie und geht vor: `G` Combi Gas, `D` Combi D ab 2018, `DA` ältere Combi D.
  - **Art:** `W` Warnung, `E` Störung.
  - Zeilenumbruch im Text als `\n`, Zeilen mit `#` sind Kommentare. Man kann die Datei mit jedem Texteditor
    bearbeiten (UTF-8).

#### Vollständige Datei erzeugen

Das Werkzeug [`tools/truma_fehlertexte.py`](https://github.com/cyclemat/simple-open-camper/raw/main/tools/truma_fehlertexte.py) (im Projekt, einzeln herunterladbar, Python 3, keine Zusatzpakete) erzeugt die vollständige Datei aus
den Daten der **Truma Diagnostic Suite** auf dem eigenen Rechner. Diese Daten liegen nach der Installation unter
`C:\Program Files\Truma\DiagnosticSuiteTC\Data\ProductInfos` und enthalten 8 Sprachen (de, en, fr, es, it, nl, da, sv):

```
python tools/truma_fehlertexte.py --suite "C:\Program Files\Truma\DiagnosticSuiteTC\Data\ProductInfos"
python tools/truma_fehlertexte.py --suite "…\ProductInfos" --lang de,en      # nur bestimmte Sprachen
```

Die Dateien landen in `tools/truma-db/sd/` (rund 0,5 MB je Sprache, etwa 1200 Fehler). Diesen Ordner schließt
`.gitignore` aus. Die passende Datei auf die SD-Karte in den Ordner `panel/` kopieren. Die Texte sind © Truma: nur
für den eigenen Gebrauch, nicht weitergeben oder veröffentlichen.

#### Speicher

Das Panel hält die Texte nicht im Arbeitsspeicher. Beim ersten Nachschlagen nach einer Änderung der Datei legt es daneben
einen kleinen **Index** an (`truma-fehler-de.idx`, etwa 10 KB: Fehlernummer → Stelle in der Datei). Danach sucht es per
Binärsuche mit rund 11 kurzen Lesezugriffen und liest nur die eine Zeile. Gesucht wird im Hintergrund, die Bedienung
bleibt flüssig. Ändert man die Textdatei, legt das Panel den Index von selbst neu an.

---

← Zurück zu [Heizung](Heizung)
