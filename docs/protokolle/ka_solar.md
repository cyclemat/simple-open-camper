# KA Solar (KickAss MPPT) – Bluetooth-Protokoll

MPPT-Solarladeregler von KickAss Products (Australien) mit der App „KA Solar“ (intern `com.ruijing.mppt`).
Umgesetzt in `src/bms.cpp` als `BMS_KASOLAR` (Typ 57, Schalter `BMS_KASOLAR_ON`). **Beta, an keinem Regler getestet.**

Quelle: Auswertung der Hersteller-App (nicht frei lizenziert) – nur Protokollwissen, eigene Umsetzung.

## Erkennen

- Die App prüft weder Namen noch Hersteller-ID noch Dienst. Der Bluetooth-Name ist frei änderbar (`AT+NAME=` an FFE2).
- Dienst `FFE0` mit Merkmal `FFE1` nutzen auch JK, ANT, eine JBD-Variante und Dieselheizungen.
- Darum ordnet man den Regler **von Hand** zu (Bluetooth-Suche → „Nicht erkannte Bluetooth-Geräte“ → Typ
  „KA Solar / KickAss MPPT“). Danach gilt die MAC-Adresse. Das Panel liest beim ersten Verbinden den Modellnamen aus dem
  Gerät (Register `0x000C`).

## GATT

| UUID | Rolle |
|---|---|
| `FFE0` | Dienst (BLE-UART-Brücke) |
| `FFE1` | Schreiben (Anfrage) und Notify (Antwort) |
| `FFE2` | Umbenennen per `AT+NAME=…` (vom Panel nicht benutzt) |

Kein Pairing, keine Anmeldung, keine Verschlüsselung. Antworten können über mehrere Notifications verteilt sein.

## Rahmen

Modbus-RTU, Adresse `0x01`, Register Big-Endian, CRC16-Modbus (Low-Byte zuerst). Immer nur eine Anfrage gleichzeitig.

```
lesen      01 03 <Reg Hi Lo> <Anzahl Hi Lo> <CRC>
Antwort    01 03 <Bytes> <Daten …> <CRC>
schreiben  01 06 <Reg Hi Lo> <Wert Hi Lo> <CRC>
```

## Register

### Geräteinfo – `0x000A`, 11 Register

| Register | Inhalt |
|---|---|
| `0x000B` | High-Byte max., Low-Byte min. Systemspannung (V) |
| `0x000C…0x0013` | Modellname, 16 ASCII-Zeichen |
| `0x0014` | Firmware-Version ÷ 100 |

### Live-Daten – `0x0101`, 19 Register

| Register | Inhalt | Einheit |
|---|---|---|
| `0x0101` | Ladezustand | % |
| `0x0102` | Batteriespannung | 0,1 V |
| `0x0103` | Ladestrom | 0,01 A |
| `0x0104` | Ladeleistung | W |
| `0x0105` | High-Byte Regler-, Low-Byte Batterietemperatur | °C, Vorzeichen-Betrag (> 128 = −(x − 128)), 255 = kein Fühler |
| `0x0106…0x0108` | Last: Spannung / Strom / Leistung | 0,1 V / 0,01 A / W |
| `0x0109` | PV-Spannung | 0,1 V |
| `0x010A` | vermutlich PV-Strom (App liest es nicht) | 0,01 A? |
| `0x010B` | vermutlich PV-Leistung (App liest es nicht) | W? |
| `0x010C` | unbekannt | – |
| `0x010D` | High-Byte Last an (≠ 0), Low-Byte Ladephase | siehe unten |
| `0x010E` | Fehlerbits | siehe unten |
| `0x010F` | Betriebstage | Tage |
| `0x0110/0x0111` | Entladung gesamt, 32 Bit, High-Word zuerst | Wh |
| `0x0112/0x0113` | Ertrag gesamt, 32 Bit, High-Word zuerst | Wh |

**Ladephase:** 0 aus, 1 Start, 2 MPPT, 3 Ausgleich, 4 Boost, 5 Float, 6 Strombegrenzung.
Das Panel bildet das auf die Victron-Nummerierung ab: 0 → aus, 1/2/6 → Bulk, 3 → Ausgleich, 4 → Absorption, 5 → Float.

**Fehlerbits:** 0 Batterie tiefentladen, 1 Batterie Überspannung, 2 Batterie Unterspannung (Warnung), 3 Last Kurzschluss,
4 Last überlastet, 5 Regler zu heiß, 6 Umgebung zu heiß, 7 PV überlastet, 8 PV Kurzschluss, 9 PV Überspannung,
12 PV verpolt, 13 Batterie verpolt.

PV-Leistung: Das Panel nimmt `0x010B`, wenn der Wert zwischen 1 und 4999 liegt, sonst die Ladeleistung `0x0104`. Mit
eingeschaltetem Debug-Log schreibt es den ganzen Block mit, dazu `0x010A…0x010C` einzeln – daran lässt sich die
Vermutung am echten Gerät prüfen.

### Tageswerte – `0x0400 + n`, 5 Register (n = Tage zurück, 0 = heute)

| Index | Inhalt |
|---|---|
| 0 | Ertrag des Tages, Wh |
| 1 | Entladung des Tages, Wh |
| 2 | höchste Ladeleistung, W |
| 3 / 4 | höchste / niedrigste Batteriespannung, 0,1 V |

### Lastausgang – `0x0120`

Schreiben mit Funktion `06`: `0x0001` = Last an, `0x0000` = aus (so schaltet auch die App). Den Zustand meldet das
High-Byte von `0x010D`.

Einstellungen, Werksreset, Historie löschen und erzwungene Ausgleichsladung sind bewusst weggelassen.

## Ablauf im Panel

Wie die anderen Bluetooth-Geräte: kurz verbinden (alle 20 s), beim ersten Mal Modell lesen, gewünschten Lastzustand
schreiben, Live-Daten und Tageswerte lesen, trennen.
