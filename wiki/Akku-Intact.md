# 🔋 intAct Battery-Guard

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta – an echter Hardware noch nicht getestet* ·
Anbindung: Bluetooth · nur lesen

Der **intAct Battery-Guard GL10** ist ein kleiner **Batteriewächter** für 6-, 12- oder 24-V-Batterien. Er steckt
direkt an den Polen und sendet per Bluetooth laufend die **Batteriespannung**. Kein Passwort, keine Kopplung.

> **Beta:** Protokoll aus der „Battery-Guard"-App herausgearbeitet; an einem echten Gerät noch nicht geprüft.

## Was zeigt das Panel?

- **Batteriespannung**
- **Batterietyp** (6/12/24 V, automatisch aus der Spannung)
- **Ladezustand** (grob geschätzt aus der Ruhespannung – für Bleibatterien gedacht; bei LiFePO4 nur ein grober
  Anhalt, weil die Spannungskurve dort sehr flach ist)

## Einrichten

1. Den Battery-Guard an die Batterie stecken (Plus/Minus, verpolungssicher).
2. Im Panel unter **Akkus (BMS) → Gerät hinzufügen** erscheint er als **„BLE-VoltageCheck"** → auswählen. Taucht er
   nicht auf, unter „Nicht erkannte Bluetooth-Geräte" von Hand als **„intAct Battery-Guard"** hinzufügen.
3. Die **Original-App schließen** – es geht immer nur eine Bluetooth-Verbindung gleichzeitig.

## Hinweise

- **Neue Generation:** Der neuere Battery-Guard mit **Bluetooth 5.3** (App **„intAct Battery Check"**, Anlernen per
  Barcode) nutzt vermutlich ein anderes Protokoll und passt hier noch nicht.
- Bis zu vier Wächter lassen sich mischen (je eigene Kachel).

## Protokollwissen

*Technik für Entwickler und Neugierige – eigene Umsetzung aus dem App-Protokoll, kein fremder Code übernommen.*

- **Erkennung:** Advertising mit SIG-Dienst `1814` (Running Speed and Cadence) **und** exaktem Namen
  `BLE-VoltageCheck`. Der Dienst allein fängt auch echte Schritt-/Laufsensoren, darum zusätzlich der Name.
- **Daten:** Dienst `1814`, Merkmal `2A53` (Notify). Es wird nie etwas geschrieben – der Sender meldet von selbst.
- **Format:** Byte 0 = Flags (ignoriert), Byte 1–2 = Spannung in **mV, Little Endian**:
  `Spannung = (Byte2 << 8 | Byte1) / 1000`. Beispiel `00 F0 2E` → `0x2EF0` = 12016 mV = **12,016 V**.
- Mehr Details: [`docs/protokolle/intact_battery_guard.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/intact_battery_guard.md)

## Quellen

- App „Battery-Guard" 2.0.4 (`com.habakom.intAct`) – eigene Auswertung, nur Protokollwissen.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
