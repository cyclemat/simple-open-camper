# Truma iNet Box per Bluetooth (Anleitung, Beta)

### 🔥 Truma iNet Box per Bluetooth *(Beta)*

*(Beta – Kopplung und Verbindung an einer echten iNet Box geprüft, das Bedienen der Heizung über die Box noch nicht.
Rückmeldungen gern als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues))*

Hast du schon eine **klassische Truma iNet Box** (das Kästchen am LIN-Bus neben dem CP Plus), spricht das Panel per
**Bluetooth** mit ihr – ohne Kabel zur Heizung. Es zeigt Raum- und Wassertemperatur, die Spannung an der Box sowie Warnungen
und Störungen und schaltet Heizung (Solltemperatur 5–30 °C in ganzen Grad, Gebläse Eco/High) und Warmwasser (Aus, 40 °C,
60 °C, Boost). Die Energieart (Gas/Strom) und ob der Brenner gerade läuft, liefert die Box nicht.

> **Grundlage und Dank:** Protokollwissen aus
> **[Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge)** (MIT), eigene
> Umsetzung.

**So funktioniert es:** Hier ist es umgekehrt als beim iNet X – das Panel gibt sich wie die **Truma-App** aus, und die
**Box verbindet sich zum Panel**. Die Box hält **nur eine Verbindung**: Ist ein Handy mit der Truma-App verbunden, kommt
das Panel nicht dran (und umgekehrt).

**1. Einschalten**
- Am Panel unter **Einstellungen → Gas/Heizung** oder im Editor unter **Einstellungen → Gas/Heizung**:
  **„Truma iNet Box (Heizung, Beta)“** einschalten (ab Werk aus).

**2. Koppeln**
- **Bluetooth an Handys ausschalten**, die mit der Box gekoppelt sind.
- **„iNet Box koppeln“** tippen, dann innerhalb von **3 Minuten** die **Bluetooth-Taste an der iNet Box** drücken.
- Die Box verbindet sich, das Panel prüft, dass es wirklich eine Truma-Box ist, und merkt sich die Kopplung.
  **„Kopplung lösen“** vergisst sie wieder (nur diese Box – andere Bluetooth-Geräte bleiben gekoppelt).

**3. Nur bei Bedarf verbinden** *(optional, ab Werk aus)*
- Solange das Panel verbunden ist, ist die Box für die Truma-App belegt. Mit dem Schalter **„Nur bei Bedarf verbinden“**
  (Editor → Gas/Heizung → iNet Box) verbindet sich das Panel nur noch
  - alle **5, 10, 15, 30 oder 60 Minuten** kurz, um die Werte zu holen,
  - solange die **Heizungsseite am Panel offen** ist (höchstens 10 Minuten am Stück, danach noch 1 Minute),
  - und zum **Schalten** (danach noch 1 Minute).
- Dazwischen ist die Box frei für die App. Die Kachel zeigt bis zur übernächsten Abfrage die letzten Werte.

**4. Was die Anzeige bedeutet**

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| „Nicht gekoppelt“ | noch keine Box gekoppelt | Schritt 2 |
| „Kopplung läuft – Bluetooth-Taste an der iNet Box drücken“ | das Panel wartet auf die Box | Taste an der Box drücken |
| „Warte auf iNet Box …“ | gekoppelt, die Box ist gerade nicht verbunden | Handy-Bluetooth aus? Box in Reichweite? |
| „Box verbunden – keine Heizung erkannt“ | die Box ist da, an ihrem LIN-Bus hängt aber (noch) keine Heizung | Heizung/CP Plus an der Box prüfen – das Panel sucht jede Minute neu |
| „Kopplung abgelehnt / fehlgeschlagen – Bluetooth-Taste an der iNet Box drücken“ | die Box hat die Kopplung nicht angenommen | neu koppeln |
| „Keine Truma iNet Box (keine Truma-Dienste)“ | ein anderes Gerät hat sich verbunden | – das Panel weist es ab |
| „Bei Bedarf – getrennt bis zur nächsten Abfrage“ | Modus „Nur bei Bedarf“, gerade nicht verbunden | – |
| „Bei Bedarf – Box nicht erreicht“ | die Box kam 60 s nicht (z. B. Handy verbunden) | später neuer Versuch |
| „Verbunden“ | alles in Ordnung | – |

**Gut zu wissen**
- Die Box braucht eine **Heizung mit CP Plus** an ihrem LIN-Bus – ohne Heizung bietet sie keine Heizungswerte an.
- **Lüften („Vent“, Stufe 1–10) wird nicht unterstützt – das liegt an der iNet Box, nicht am Panel.** Die Box bekommt
  das Lüften vom CP Plus gar nicht gemeldet (sie zeigt dann nur „Heizung aus“) und nimmt es auch nicht als Befehl an –
  am 3.12.2026 an einer echten Box mit allen Stufen 1–10 geprüft. Lüften also weiter direkt am CP Plus einstellen.
  Über das Panel geht Lüften nur mit **[Truma Combi direkt](Truma-Combi-direkt)**.
- Statt Box per Bluetooth geht auch **[Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN)** (Panel per Kabel als
  „iNet Box“) oder ohne CP Plus **[Truma Combi direkt](Truma-Combi-direkt)**.

---
*Diese Seite wird aus der [README](https://github.com/cyclemat/simple-open-camper) erzeugt (`tools/make_wiki.py`) – Änderungen bitte dort.*
