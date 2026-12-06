# Berger, SkyRC, HY und Gasolina – Bluetooth-Protokolle

Stand 2026-12-06 · **alles Beta, an keinem Gerät getestet.** Quelle: Analyse der Hersteller-Apps (nicht frei
lizenziert) – hier steht nur Protokollwissen, die Umsetzung im Panel ist eigener Code. Was nicht sicher ist, steht
unter „Offen“.

| Gerät | App | Modul im Panel |
|---|---|---|
| Gasolina GSO-GCio4 (Gasflasche, Ultraschall) | Gasolina | `mopeka.cpp` |
| SkyRC PTS01 / Berger Smart Level Gas (Gasflasche, Ultraschall) | Berger Smart Level | `mopeka.cpp` |
| SkyRC RVLevel / RVbalance (Wasserwaage) | Berger Smart Level | `blesens.cpp`, `level.cpp` |
| SkyRC Batteriewächter (BatterySense, BatMonitor, BVM02, BVM48, CarCell) | Berger Smart Level | `blesens.cpp` |
| HY Nivellier-Kreisel (RVLeveler, HY_EasyLevel) | Berger Smart | `blesens.cpp`, `level.cpp` |
| HY Achslast-Waage (Berger Smart Scale, hy_pressure_dev, NB-D) | Berger Smart | `blesens.cpp` |
| Berger LFP (JBD-BMS, Name „11608…“) | Berger LFP | `bms.cpp` (JBD) |
| Berger-Akku mit ASCII-Protokoll | Berger | `bms.cpp` (`BMS_BERGER`) |

## Gasolina

- Nur Werbepaket, keine Verbindung. Herstellerdaten, Firmenkennung **0x0211**.
- In den Daten (ohne die 2 Byte Kennung) `23 45` suchen; ab `45` = D0 folgen 22 Byte, danach eine XOR-Prüfsumme über
  `23` + D0…D21.
- D1–D2 Laufzeit in µs (u16 BE, 0 = kein Echo) · D3 Batterie % · D4 Signal (0 = kein Echo, 1–2 normal) · D5 frei ·
  D6 Tageszähler · D7 Stundenzähler · D8–D21 sieben Tageswerte (u16 BE, ältester zuerst).
- Füllhöhe cm = Laufzeit × 757 / 20000. Die App setzt 100 % = 80 % der Flaschenhöhe.
- Panel: Füllhöhe in mm wie bei Mopeka, Prozent über die gewählte Flasche (Leer/Voll in mm).

## SkyRC PTS01 (Gas)

- Name „PTS01“. Werte im Werbepaket: laut App Scan-Record Byte 7–19 (13 Byte) – das Panel nimmt die 13 Byte direkt
  hinter der Firmenkennung der Herstellerdaten. Auch per Verbindung lesbar (Dienst FFF0, FFF2).
- [0..1] Laufzeit (u16 BE) · [2] Temperatur (Bit 7 = minus, 0–127 °C) · [3] Batterie % · [4..9] Lage X/Y/Z
  (u16, Bit 15 = minus) · [10] Messqualität · [11] Einbauart · [12] verbunden.
- Füllhöhe cm = Laufzeit × 0,937 × c / 1 000 000 × 100, c = Schallgeschwindigkeit im Flüssiggas
  (T = Temperatur, p = Propan-Anteil in %):
  - p > 50: c = 4e-5·T³ − 0,0224·T² − 6,1989·T + 1028,9 − p/100·123,85
  - sonst: c = 3e-5·T³ − 0,0131·T² − 5,9648·T + 1050 − p/100·313,89
- Panel: p = 100 (Propan).

## SkyRC gemeinsam

Dienst `FFF0`: `FFF1` Version (Byte 11–12 = Version/100), `FFF2` Echtzeitwerte (lesen), `FFF3` Befehle,
`FFF4` Notify, `FFF6` Name. Befehle: `0F` + (Datenlänge+3) + Befehl + `00` + Daten + Summe + `FF FF`,
Summe = (1 + Bytes ab Index 2) & 0xFF.

- **Wasserwaage** (`RVLevel`, `RVbalance`): FFF2, 7 Byte: [0] 1 = bergauf · [1..2] Längsneigung u16 BE in 1/100 °
  (die App rundet auf 1/10) · [3] 1 = nach links geneigt · [4..5] Querneigung wie oben · [6] Akku %.
  Befehle: `01` Werkseinstellung, `02` Parameter lesen, `03` Parameter setzen, `04` Passwort, `05` Nullpunkt.
  Panel: liest jede Sekunde.
- **Batteriewächter**: FFF2: [0..1] Spannung u16 BE /100 V · [2] Temperatur s8 °C (0x80 = keine) · [3] ≠ 0 = 24-V-System.
  Panel: liest alle 5 s.

## HY (Berger Smart)

- Erkennung: Herstellerdaten Firmenkennung **0x02FC**, Produkt (Byte 2–3, LE): `0x0101` Waage, `0x0102` Kreisel,
  `0x0301` Reifendrucksensor.
- Verbindung: Dienst `FFF0`, Characteristic `FFF3` (Schreiben + Notify). Rahmen `AA 55` Befehl Länge Daten Summe `0D`,
  Summe = alle Bytes davor & 0xFF. Jeder Bericht wird mit demselben Befehl und Daten `00` bestätigt.
- **Kreisel**, Bericht `01`, 14 Byte (s16 BE): [0..1] quer /100 ° · [2..3] längs /100 ° · [4..11] Ausgleich an
  vorne links, vorne rechts, hinten links, hinten rechts /10 cm · [12] Akku (0–4 Balken, 5 lädt, 6 voll) ·
  [13] Temperatur s8.
  Weitere Befehle: `02` Einstellungen 1 (Fahrzeug, Ansicht, Einbau, Winkelart, Auflösung, Toleranzen/Nullpunkte),
  `03` Einstellungen 2 (Ton, Spurweiten, Rad–Stütze), `04` Werkskalibrierung.
- **Waage**, Bericht `01`, 7–10 Byte: [0] Akku 0–4 · [1] Fahrzeugart · [2] gewähltes Rad · [3..4] Gewicht kg u16 BE ·
  [5] Übergewicht · [6] zu schnell · [7] Summe aktiv · [8] Laden · [9] Gewicht blinkt.
  Befehle: `02` Rad wählen, `03` Fahrzeugart, `04` Summenseite.

## Berger LFP

- JBD-BMS mit dem üblichen Protokoll (`DD A5 03 00 FF FD 77` …), siehe JBD.
- Variante mit Dienst `FFF0`: **Schreiben `FFF1`, Notify `FFF2`** (andersherum als die bekannte FFF0-Variante) – nur
  bei Namen „11608…“ bzw. „ber11608…“.

## Berger-Akku (ASCII)

- Dienst `FFF0` mit `FFF6` (Schreiben und Notify), sonst `6E40FFF0-B5A3-F393-E0A9-E50E24DCCA9E`
  (Schreiben `6E40FFF2`, Notify `6E40FFF1`).
- Abfrage `:015150000EFE~` (ASCII), Antwort `:0154…~`. Ab Zeichen 25 (Hex-Text):
  16 × Zellspannung (je 4 Zeichen, mV) · Zustand 4 (`F000` Ruhe, `F001` Laden, `F002` Entladen, sonst Alarm) ·
  4 frei · 4 × Temperatur (je 2, Wert − 40 °C) · 4 frei · Strom 8 (mA, Bit 31 = negativ) · 8 frei ·
  Spannung 4 (mV) · 6 frei · Zyklen 4 · SoC 2 · Nennkapazität 8 (mAh).
- Die App filtert nicht nach Namen – im Panel von Hand zuordnen („Andere Bluetooth-Geräte in der Nähe“).

## Offen (mit Mitschnitt prüfen)

- PTS01: Lage der 13 Byte im Werbepaket und Firmenkennung; Einheit der Laufzeit.
- Vorzeichen der Neigung (SkyRC, HY) – der Einrichtungs-Assistent der Wasserwaage gleicht das aus.
- HY-Kreisel: ob er ohne Anfrage berichtet; Reihenfolge der Toleranz-/Nullpunkt-Werte in Einstellungen 1.
- HY-Reifendrucksensor: Umrechnung der Rohwerte (Byte 16–22) – eingebaut werden nur die Rohzahlen; mit
  Debug-Log landen die Werbepakete im Log.
- Berger LFP: Einheiten der Werte im Werbepaket (Spannung, Strom).
- Berger ASCII: Prüfsumme (passt nicht zur einfachen Byte-Summe; das Panel prüft sie nicht).
