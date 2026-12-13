# 🔋 Offgridtec

*Beta – an keinem Akku getestet (seit 0.2.36).*

**Hersteller:** Offgridtec (App „Offgridtec Akku Viewer“). Das BMS stammt von Topband – andere Marken mit derselben
App-Technik („LiFePo4 Smart Pro“) funktionieren vermutlich genauso.

> **Gleiches Protokoll – auch für WATTSTUNDE:** Die **WATTSTUNDE**-App (`com.smartbattery`) nutzt dieselbe
> Topband-Bibliothek (`com.topband.lib_ble`) mit exakt denselben Merkmalen (Dienst `FFE0`, Notify `FFE4`, Umbenennen
> `FFE6`). WATTSTUNDE-Akkus werden darum genauso eingebunden: im Editor unter „Nicht erkannte Bluetooth-Geräte" das
> Gerät mit Dienst `ffe0` auswählen und als **„Offgridtec / Topband / Wattstunde"** hinzufügen. Vermutlich laufen auch
> weitere Topband-Marken (PowerXtreme, KiloVault u. a.) so.

## Einrichten

- Der Akku hat **keinen festen Bluetooth-Namen**; er wird nur am Dienst `FFE0` erkannt, den auch andere Geräte nutzen.
  Darum von Hand zuordnen: **Editor → Bluetooth-Suche** → Suchen, dann unten bei
  „Nicht erkannte Bluetooth-Geräte in der Nähe“ das Gerät mit Dienst `ffe0` auswählen, als Typ
  **„Offgridtec / Topband (ungetestet)“** wählen und **Hinzufügen**.
- Welches Gerät der Akku ist: am besten kurz in der Offgridtec-App nachsehen, welcher Name dort steht, oder mit der
  App „nRF Connect“ suchen (Gerät mit Dienst `FFE0` dicht am Akku = starkes Signal).
- Die Offgridtec-App am Handy vorher schließen – der Akku spricht nur mit einem Gerät.
- Kein Passwort nötig. Das „Login“ in der App ist nur eine Sperre in der App selbst; der Akku prüft nichts.

## Angezeigte Werte

- Ladezustand, Spannung, Strom (laden/entladen), Temperatur, Zyklen, Kapazität, Zellspannungen (bis 16).
- Alarm bei Über-/Untertemperatur, Überstrom, Unter-/Überspannung und Kurzschluss.
- Ob die „Kapazität“ des Akkus die Rest- oder die Nennkapazität ist, ist noch unklar.
- **Nur lesen** – das Panel sendet nichts an den Akku.

## Wenn keine Werte kommen

- [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), den Akku zuordnen, ein paar Minuten warten,
  das Log herunterladen und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Panel schreibt dann mit, was
  der Akku sendet.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Dienst `FFE0`, Notify `FFE4`. Der Akku sendet von selbst Text-Rahmen `m` … `0x03` (121 Zeichen, Hex) mit
  Prüfsumme; das Panel hört nur zu.
- Einzelheiten:
  [docs/protokolle/offgridtec_topband.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/offgridtec_topband.md).

## Quellen

- Protokollwissen aus der Hersteller-App „Offgridtec Akku Viewer“ (nicht frei lizenziert), eigene Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
