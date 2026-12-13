# 💧 AquaMeter-Wasserzähler

**Einstellungen → [Sensoren](Sensoren)** · Stand: *Beta, ungetestet* · Anbindung: Bluetooth, kurz verbinden · ab 0.2.40

Der **AquaMeter** ist ein Durchflusszähler mit Bluetooth, der den Inhalt des Frischwassertanks mitrechnet (Liter,
Prozent, Verbrauch heute und gestern). Das Panel liest ihn direkt aus – keine Kopplung, kein Passwort.

1. Den AquaMeter wie gewohnt in seiner App einrichten und **kalibrieren** (Kalibrierung und Firmware-Update bleiben in
   der App).
2. **App schließen** – der AquaMeter nimmt nur **eine Verbindung gleichzeitig** an.
3. Am Panel **Sensoren → Sensoren suchen** (Editor: Reiter Sensoren). Er erscheint als „AquaMeter“. Wird er nicht
   erkannt, unter „Nicht erkannte Bluetooth-Geräte in der Nähe“ ([Bluetooth-Suche](Bluetooth-Suche)) von Hand als **AquaMeter** zuordnen.
4. Hinzufügen – Kachel mit Füllstand in Prozent, darunter „63,4 von 100 l“. Ist die eingestellte Reserve erreicht,
   wird die Unterzeile rot.

## Am Display bedienen

Kachel antippen – das Fenster zeigt Inhalt, Verbrauch heute und gestern, Durchfluss und Reserve. Knöpfe:

| Knopf | Wirkung |
|---|---|
| **Tank voll** | Inhalt = Tankgröße (nach dem Auffüllen) |
| **Nachgefüllt …** | Liter dazurechnen |
| **Inhalt …** | Inhalt in Litern eintragen |
| **Tankgröße …** | Größe des Tanks (1–10000 l) |
| **Reserve …** | Ab dieser Literzahl gilt der Tank als knapp |

Die Befehle gehen beim nächsten kurzen Verbinden an den AquaMeter (meist nach wenigen Sekunden).

**Eigene Kacheln** *(ab 0.2.41, Beta)*: Durchfluss, Verbrauch heute und Verbrauch gestern gibt es zusätzlich als
einzelne Werte – in der Geräteliste unter **„AquaMeter“** (wie bei einem Satelliten), z. B. für eine Kachel
„Wasser heute“ oder für Regeln. Antippen öffnet dasselbe Fenster.

## Gut zu wissen

- Das Panel verbindet sich alle 20 s kurz, stellt dabei die Uhr des AquaMeters und trennt wieder. **Läuft gerade
  Wasser** (Durchfluss über 0), fragt es alle 5 s nach, damit der Durchfluss fast live ist. In dieser Zeit kann sich die
  Handy-App nicht verbinden – einfach kurz warten.
- Wer keinen AquaMeter hat: Ein einfacher Durchflusszähler (YF-S201) am Panel oder Satelliten kann dasselbe, siehe
  [Sensoren → Wassertank über den Durchflusszähler](Sensoren).
- Protokoll: [docs/protokolle/aquameter.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/aquameter.md)

---

← Zurück zu [Gas und Tanks](Gas-und-Tanks)
