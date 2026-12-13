# CTEK Battery Sense — BLE-Leseprotokoll

Kurzbeschreibung des **Lese**-Protokolls, mit dem Simple Open Camper den 12-V-Batteriewächter **CTEK Battery Sense**
(Modell 40-149, Plattform CTEK1088) über Bluetooth ausliest: Spannung, Temperatur und einen grob aus der Spannung
geschätzten Ladezustand. Eigene Umsetzung – **kein fremder Code übernommen**; Protokollwissen und der feste
Freischalt-Salt stammen aus den unten genannten offenen Projekten (MIT bzw. Apache-2.0), die an echter Hardware
verifiziert sind.

> **Nur Lesen.** Das Gerät kann ohnehin nichts schalten – es misst nur. Simple Open Camper verbindet kurz, liest und
> trennt wieder (damit das Gerät seine eigene Historie weiter mitschreiben kann).

## Erkennung

- Beworbener Dienst **`812CA8ED-A177-4D74-AEFA-70098C5416AF`** (zuverlässig), Name **`CTEK`**.
- Andere CTEK-Produkte bewerben andere Dienste und werden bewusst nicht gefangen.

## Verbindungsablauf

1. Verbinden.
2. **Freischalten:** 16 rohe Bytes `MD5(Salt + Code)` auf `A1D67C01-FE3F-01BF-7D49-7DBDC43B02A6` schreiben (mit
   Bestätigung). `Salt` ist ein fester 16-Byte-Herstellerwert, `Code` der 16-stellige Aufkleber-Code (ASCII,
   Großbuchstaben, ohne Leerzeichen). Eine 11-stellige Sender-ID bekommt das Produkt-Präfix `40149` vorangestellt.
   - Salt (aus den offenen Projekten): `e1 da 71 95 ec ed 40 e4 bc 16 55 9e 9d e7 3b a4`.
3. **Koppeln** (BLE-Verschlüsselung, Just Works). Ohne Verschlüsselung liefern die Lese-Merkmale nur Fehler. Wichtig:
   erst freischalten, dann koppeln (umgekehrt bricht die Verbindung ab).
4. **Lesen:**
   - Spannung: Read auf `631994F8-FD2E-48BF-AF8F-E86320E17D94`, 2 Byte **Little Endian**, `V = Rohwert / 2048`.
   - Temperatur: Read auf `B5634099-97C4-4F37-ADF3-771246E77754`, 1 Byte **signed**, `°C = Rohwert / 2`.

Der Aufkleber-Code wird beim Gerät ins Feld **„PIN"** eingetragen (wie bei anderen Akkus mit Zugangscode).

## Ladezustand

Der Ladezustand wird **nicht gemessen, sondern gerechnet**. Die Original-App nutzt dafür eine Zustandsmaschine über die
aufgezeichnete Historie. Simple Open Camper schätzt ihn (v1) **grob aus der aktuellen Spannung** nach der linearen
OCV-Kurve der App (`11,55 V ≈ 0 %`, `12,83 V ≈ 100 %`) – nur ein Richtwert, beim Laden/Entladen ungenau.

## Nicht genutzt (optional / offen)

- **Historie:** Das Gerät schreibt selbst mit (Ringpuffer) und gibt sie über einen Lesecursor
  (`FC3119DA-…`, u16 LE) und Bereichsanfragen (`418D1817-…`, Rahmen `03` + Start u16 LE + Anzahl u16 LE) als
  3-Byte-Datensätze (2 Byte Spannung + 1 Byte Temperatur) auf `A337B4EB-…` (Notify) aus. In Simple Open Camper noch
  nicht umgesetzt (nur Live-Werte).
- **Logging-Intervall** (`E5A7E9A0-…`, 1 Byte Minuten) – Schreiben löscht die Historie, daher bewusst nicht angefasst.
- **Cloud-Upload** der App ist für das lokale Auslesen nicht nötig.

## Quellen

- [dtech77pl/esphome-ctek-battery-sense](https://github.com/dtech77pl/esphome-ctek-battery-sense) (MIT; Salt, UUIDs,
  Rahmenformat – protocol knowledge only)
- [Danw33/py-ctek-battery-sense](https://github.com/Danw33/py-ctek-battery-sense) (Apache-2.0; Freischaltung, Parsen,
  SoC – protocol knowledge only)
- [bbartje/CTEK-BLE](https://github.com/bbartje/CTEK-BLE) (MIT, archiviert; Ursprung der Freischalt-Methode)
- App: CTEK Battery Sense 2.4.6 (`com.ctek.sba`)
