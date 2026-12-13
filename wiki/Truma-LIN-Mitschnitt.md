# Truma LIN-Mitschnitt (Aventa entschlüsseln)

*(ab 0.2.41, Beta – an keinem Bus getestet. Wir suchen Tester mit **Truma Aventa + CP Plus**!)*

### 🔍 Worum geht es?

Am CP Plus spricht das Panel heute schon mit der Aventa, aber nur **über das CP Plus**: Das Panel meldet sich als
„iNet Box“ an und gibt dem CP Plus Befehle. Was das CP Plus danach **zur Aventa** sagt, weiß bisher niemand.

```
            ┌── iNet Box / Panel   (Sprache iNet ↔ CP Plus: bekannt)
CP Plus ────┼── Combi              (Sprache CP Plus ↔ Combi: bekannt)
 (Chef)     └── Aventa             (Sprache CP Plus ↔ Aventa: UNBEKANNT)
```

Alle Truma-Geräte hängen am selben Kabel (TIN-Bus = LIN). Das Panel hört dort **jedes** Gespräch mit, auch das
zwischen CP Plus und Aventa. Der **Mitschnitt-Assistent** führt Schritt für Schritt durch die Einstellungen der
Aventa am CP Plus. Nach jedem Schritt sieht man, welche Bytes sich auf dem Bus geändert haben. So entschlüsseln wir
die Sprache der Aventa, ohne Hersteller-Unterlagen. Auf genau diese Weise wurde auch die Combi-Sprache gefunden, auf
der [Combi direkt](Truma-Combi-direkt) beruht.

### 🎯 Was es bringt

- **Aventa ohne CP Plus:** Kennen wir die Sprache, kann das Panel in [Combi direkt](Truma-Combi-direkt) auch die
  Aventa steuern, also **ganz ohne CP Plus**: Heizung und Klimaanlage in einem Modus.
- **Ein Modus für alles:** Langfristig wird aus „CP Plus (iNet Box)“ und „Combi direkt“ ein gemeinsamer Modus, der
  selbst erkennt, was am Bus hängt.
- **Mehr Funktionen:** Mit der Sprache sehen wir auch, was die Aventa zurückmeldet (z. B. Zustände und Fehler), und
  können es auf dem Panel anzeigen.
- **Auch für andere Geräte:** Der Mitschnitt funktioniert mit allem am Truma-Bus (z. B. Saphir, Combi D, Zubehör).

### 🧰 Was man braucht

- Panel mit **Truma CP Plus am LIN-Bus**, eingerichtet wie unter [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN)
  beschrieben (Firmware ab 0.2.41). Die Kachel der Heizung muss Werte zeigen, dann läuft die Verbindung.
- Eine **Aventa am CP Plus**, angemeldet (PR SET → Init), sodass sie sich am CP Plus bedienen lässt.
- **USB-Kabel** vom Panel zum Laptop und ein Terminal mit **115200 Baud** (Serial Monitor von PlatformIO oder der
  Arduino IDE, PuTTY …), siehe [Fehlersuche → Serielle Konsole](Fehlersuche).
- Gut 15 Minuten Zeit, das Panel muss dabei an bleiben.

> **Ungefährlich:** Der Mitschnitt **hört nur zu**. Das Panel sendet nichts Neues auf den Bus. Es antwortet höchstens
> wie gewohnt als iNet Box (mit `still` nicht einmal das).

### ▶️ So geht's

1. Panel per USB an den Laptop, Terminal mit 115200 Baud öffnen (das Panel kann dabei neu starten, das ist normal).
2. Am besten zuerst `log an` eintippen und Enter drücken. Dann landet alles zusätzlich im
   [Debug-Log](Fehlersuche) und geht nicht verloren, falls das Terminal etwas verschluckt.
3. `lin assistent` eintippen, Enter.
4. Das Panel zeigt den ersten Schritt, z. B.:
   ```
   --- Schritt / Step 7/21 ---
     Betriebsart KUEHLEN (COOL).
     Mode COOL.
     -> 1 + Enter = erledigt/done, 2 = ueberspringen/skip, 3 = nochmal/repeat, 0 = Ende/quit
   ```
5. Am **CP Plus** genau das einstellen, dann im Terminal **`1` + Enter**. Das Panel schneidet noch ein paar Sekunden
   mit und zeigt dann das Ergebnis des Schritts:
   ```
   === Ergebnis / Result 7/21: Betriebsart KUEHLEN (COOL). ===
               ID 20  01  00  22  0B  00  00  FF  FF   (vorher / before)
   + 12,48 s ID 20  01 [05] 22  0B  00  00  FF  FF
     Geaenderte IDs / changed IDs: 20
   ```
   Geänderte Bytes stehen in `[ ]`. *(Beispielwerte, nicht echt.)*
6. **Immer nur das eine einstellen, das der Schritt verlangt.** Gibt es eine Einstellung bei dir nicht:
   **`2` + Enter** (überspringen). Etwas falsch gemacht: **`3` + Enter** (Schritt nochmal). Abbrechen: **`0` + Enter**.
7. Am Ende steht `##### Fertig / Done`. Jetzt **die ganze Ausgabe ab `##### LIN-Mitschnitt`** kopieren und einsenden
   (siehe unten).

**Die Schritte** (Bezeichnungen wie am CP Plus):

| Nr. | Am CP Plus einstellen |
|---|---|
| 1 | Klimaanlage **AUS**, danach 15 s nichts anfassen (Ruhe-Messung: was ändert sich von allein?) |
| 2 | Klimaanlage **EIN**, Betriebsart **VENT** (Lüften) |
| 3–6 | Lüfter **LOW**, **MID**, **HIGH**, **NIGHT** |
| 7 | Betriebsart **COOL** (Kühlen) |
| 8–10 | Solltemperatur **20 °C**, **21 °C**, **26 °C** |
| 11 | Lüfter **AUTO** |
| 12 | Mit der **Infrarot-Fernbedienung** der Aventa die Solltemperatur ändern (zeigt, was die Aventa von sich aus meldet) |
| 13–14 | Betriebsart **HOT** (Heizen), **AUTO** |
| 15–17 | Licht **EIN**, eine Stufe **heller**, **AUS** (nur Aventa mit Licht) |
| 18 | Klimaanlage **AUS** |
| 19–20 | **Klimaautomatik** (Servicemenü ACC = ON) **AUTO 22 °C** ein, wieder aus |
| 21 | **CP Plus kurz stromlos** und wieder an (zeigt die Anmeldung der Aventa). Nur, wenn das Panel dabei an bleibt! |

**Weitere Befehle**

| Befehl | Was er tut |
|---|---|
| `lin` | Stand: welche Rahmen-IDs auf dem Bus sind, wie oft, mit letztem Inhalt |
| `lin assistent` | der geführte Mitschnitt (oben) |
| `lin mitschnitt` | freier Mitschnitt: jede Änderung sofort, bis `lin stop` (für eigene Versuche) |
| `lin stop` | beenden, Speicher wieder freigeben |
| Zusatz `still` | z. B. `lin assistent still`: Das Panel antwortet dabei **nicht** als iNet Box. Nur nötig, wenn eine **echte iNet Box** am Bus hängt (sonst stören sich beide). |
| Zusatz `alles` | zeigt auch das schon bekannte Gespräch CP Plus ↔ iNet Box (wird sonst ausgeblendet) |

### 📮 Mitschnitt einsenden

1. Die **ganze Ausgabe** ab `##### LIN-Mitschnitt` bis `##### Fertig` aus dem Terminal kopieren und als Textdatei
   speichern, z. B. `aventa-mitschnitt.txt`.
   *Debug-Log an?* Dann steht alles auch im Log: Weboberfläche (Editor) → Einstellungen → Info → Debug-Log herunterladen,
   bzw. mit SD-Karte die Datei aus `panel/logs`.
2. Dazu schreiben:
   - **Aventa-Modell** (comfort/eco, 1. oder 2. Generation, Typenschild) und, wenn bekannt, ihre Softwareversion,
   - **CP-Plus-Version** (Servicemenü) und die **Heizung** (z. B. Combi 4 E),
   - Firmware-Version des Panels (steht im Kopf des Mitschnitts),
   - welche Schritte du übersprungen hast und ob etwas anders war als beschrieben.
3. Einsenden als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) mit dem Titel
   **„LIN-Mitschnitt Aventa“** (Datei anhängen) oder im [Discord](https://discord.gg/wvPvU5Mc6G) im Kanal
   **#entwicklung**.

> **Datenschutz:** Der Mitschnitt enthält nur Bytes vom Truma-Bus und die Firmware-Version, keine WLAN-Daten,
> Passwörter oder Standortdaten. Im Debug-Log können zusätzlich andere Meldungen des Panels stehen; vor dem
> Einsenden kurz durchsehen.

### 🗺️ Der Plan

1. **Mitschnitte sammeln** *(jetzt)*: möglichst von verschiedenen Aventas (comfort/eco, 1./2. Generation) und
   CP-Plus-Versionen.
2. **Auswerten:** Welche Rahmen-IDs gehören zur Aventa, welche Bytes sind Modus, Lüfter, Soll, Licht, Zustand? Wie
   meldet das CP Plus die Aventa an? Das Ergebnis kommt als Protokollbeschreibung ins Projekt (`docs/protokolle/`).
3. **Nachbauen in [Combi direkt](Truma-Combi-direkt)** *(Beta)*: Das Panel spricht selbst mit der Aventa. Erst an
   einem Testaufbau, dann vorsichtig im Fahrzeug, mit Tester.
4. **Ein gemeinsamer Truma-Modus:** Das Panel erkennt selbst, ob ein CP Plus am Bus ist (dann iNet Box) oder nicht
   (dann ist es selbst der Chef), mit allen Funktionen für Heizung und Klimaanlage.

Fragen oder Ergebnisse gern im [Discord](https://discord.gg/wvPvU5Mc6G). Danke an alle, die mitmachen! 🙏
