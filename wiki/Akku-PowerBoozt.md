# 🔋 PowerBoozt / Wattstunde Nova

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *PowerBoozt an einem 200-Ah-Akku getestet (Dezember 2026), Wattstunde
Nova Beta, an keinem Akku getestet* · Anbindung: Bluetooth, Verbindung

**Für:** LiFePO4-Akkus, die sich per Bluetooth als **„BT-Battery“** melden.

> Andere **Wattstunde**-Akkus (App „WATTSTUNDE“, ohne „BT-Battery“) laufen über einen anderen Typ – siehe
> [Wattstunde](Akku-Wattstunde).

## Einrichten

- **Akkus suchen** (Editor → Bluetooth-Suche bzw. am Panel Einstellungen → Akkus (BMS) → Suchen). Das Panel erkennt den
  Akku am Namen „BT-Battery“ und am Dienst `FFF0`. Dann antippen bzw. **Hinzufügen**.
- Die App des Herstellers am Handy vorher schließen – der Akku spricht nur mit einem Gerät.
- Kein Passwort und keine Kopplung nötig.
- Manche Nova-Akkus haben einen anderen Namen und stehen nur unter „Andere Bluetooth-Geräte in der Nähe“: dort als
  **„PowerBoozt / Wattstunde Nova“** auswählen und hinzufügen.

## Angezeigte Werte

- Ladezustand, Spannung, Strom (laden/entladen), Temperatur (Mittel der Fühler), Zyklen, Nennkapazität.
- Alle Zellspannungen und Alarme (Schutzabschaltungen).
- **Nur lesen** – am Akku wird nichts geschaltet oder eingestellt.

## Wenn keine Werte kommen

- „getrennt (Grund 520)“ im Protokoll heißt, dass die Funkverbindung abgerissen ist. Bei schwachem Signal (etwa ab
  −75 dBm) das Panel näher an den Akku bringen.
- [Debug-Log einschalten](Fehlersuche): Bei eingeschaltetem Log steht jede Antwort des Akkus als Hex-Text darin.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Dienst `FFF0`, Notify `FFF1`, Anfrage `:015150000EFE~` an `FFF1` oder `FFF2`, Antwort `:0154…~` als Hex-Text.
- Einzelheiten:
  [docs/protokolle/bt_battery.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/bt_battery.md).

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0) – Protokollwissen, eigene Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
