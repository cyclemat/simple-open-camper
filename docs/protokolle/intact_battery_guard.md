# intAct Battery-Guard GL10 — BLE (öffentliche Kurzfassung)

12-/6-/24-V-Batteriewächter **intAct Battery-Guard GL10** (App „Battery-Guard", `com.habakom.intAct`). Ein reiner
**Spannungssender** ohne Passwort, ohne Befehle.

**Stand:** Nur-Lesen, **Beta, an keinem Gerät getestet.** Arbeitsnotizen privat unter
`C:\zp\_fremd\apk neu\Intact-Battery-Guard\`.

## Transport

- **Erkennung:** Advertising mit SIG-Dienst **`0x1814`** (Running Speed and Cadence) **und** Name
  **`BLE-VoltageCheck`** (der Dienst allein fängt auch echte Lauf-/Schrittsensoren – darum zusätzlich der Name).
- **Daten:** Dienst `0x1814`, Merkmal **`0x2A53`** (Notify). Es wird nie etwas geschrieben; der Sender meldet von
  selbst.
- **Format:** Byte 0 = Flags (ignoriert), Byte 1–2 = Spannung in **mV, Little Endian**.
  `Spannung = (Byte2 << 8 | Byte1) / 1000`.

## Auswertung

- Batterietyp aus der Höhe: `< 9 V` → 6 V, `9–18 V` → 12 V, `≥ 18 V` → 24 V.
- Ladezustand grob aus der Ruhespannung (Blei) – nur Schätzung; für LiFePO4 taugt die Spannungskurve kaum.
- Zustandstext (auf 12-V-Ebene normiert): `< 12,03 V` tiefentladen, `< 12,09 V` entladen, `< 12,51 V` teilgeladen,
  sonst geladen.

## Umsetzung

- Treiber in `bms.cpp`: `BMS_INTACT`, Geräteart Akku. `intact_connect` abonniert `2A53`; der Poll-Zweig wartet bis 3 s
  auf einen Wert und rechnet Spannung + Zustand aus.
- **Neue Generation** (Battery-Guard mit Bluetooth 5.3, App „intAct Battery Check", Barcode-Scan) nutzt
  wahrscheinlich ein anderes Protokoll – dafür wäre die APK dieser App nötig.

## Quellen

- App „Battery-Guard" 2.0.4 (`com.habakom.intAct`, Cordova – lesbares JavaScript) – eigene Auswertung.
