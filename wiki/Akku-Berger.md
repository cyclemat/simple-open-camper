# 🔋 Berger

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · seit 0.2.31 · Anbindung: Bluetooth, Verbindung

**Hersteller:** Fritz Berger (Akkus mit JBD-BMS bzw. eigenem ASCII-Protokoll)

Berger-Akkus gibt es mit zwei verschiedenen Apps – und damit zwei Protokollen:

| App | Was drinsteckt | Im Panel |
|---|---|---|
| **Berger LFP** | JBD-BMS, Name „11608…“ bzw. „BER11608…“ | wird als **JBD** erkannt – einfach suchen und antippen |
| **Berger** | eigenes Text-Protokoll („:…~“) | **von Hand** als „Berger (ASCII)“ zuordnen |

## Einrichten

- **Berger LFP:** Akkus → Suchen, Akku antippen. Siehe auch [JBD / Xiaoxiang](Akku-JBD).
- **Berger (ASCII):** Der Akku hat keinen festen Bluetooth-Namen. Akkus → Suchen, dann unten
  **„Andere Bluetooth-Geräte in der Nähe“** öffnen, den Akku (meist das stärkste Signal, Dienst `FFF0` oder `6E40FFF0`)
  auswählen, als Typ **„Berger (ASCII, App „Berger“, ungetestet)“** wählen und **Hinzufügen**.
- Die Berger-App am Handy vorher schließen – der Akku spricht nur mit einem Gerät.

## Angezeigte Werte (Berger ASCII)

- Ladezustand, Spannung, Strom (laden/entladen), Temperatur (Mittel der Fühler), Zyklen, Nennkapazität,
  Zellspannungen (bis 16), Alarm, wenn der Akku keinen der Zustände Ruhe/Laden/Entladen meldet.

## Wenn keine Werte kommen

- **Keine oder unsinnige Werte?** Es kann so schon funktionieren – oder es braucht ein Debug-Log:
  [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), den Akku zuordnen, ein paar Minuten
  warten, das Log herunterladen und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Panel schreibt dann die
  Antwort des Akkus mit, damit lässt sich die Umrechnung prüfen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Dienst `FFF0` mit `FFF6` (Schreiben und Notify), sonst `6E40FFF0-…` (Schreiben `6E40FFF2`, Notify `6E40FFF1`).
- Abfrage `:015150000EFE~`, Antwort `:0154…~` als Hex-Text. Einzelheiten:
  [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md).
- Berger LFP: JBD-Protokoll; Variante mit Dienst `FFF0`, Schreiben `FFF1`, Notify `FFF2`.

## Quellen

- Protokollwissen aus den Hersteller-Apps „Berger“ und „Berger LFP“ (nicht frei lizenziert), eigene Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
