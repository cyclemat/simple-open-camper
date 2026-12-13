# ECTIVE / Olys / Antarion Solar — BLE (öffentliche Kurzfassung)

MPPT-Solarladeregler der **ECTIVE DSC-/SC-Serie** (App „ECTIVE Solar" 1.4, interner Code `com.xuaya.olyssolar`).
Dieselbe App-Familie des Entwicklers `xuaya` steuert **Olys** (MPPT5012A/5025A-DUO-BT) und **Antarion** (MPPT BT
10/20/30 A) – ein Treiber deckt alle drei ab.

**Stand:** Nur-Lesen, Live-Werte werden ausgewertet. **Beta, an keinem Gerät getestet.** Arbeitsnotizen privat unter
`C:\zp\_fremd\apk neu\Ective-Solar\` (jadx-Dekompilat der App, nur Protokollwissen, eigene Umsetzung).

## Transport

- Serielles BLE-Profil: Dienst **`18F0`**, Notify **`2AF0`**, Schreiben **`2AF1`** (aus der App dekompiliert –
  `MainActivity.displayGattServices()`; die älteren `FFF0`/`FFE0`-Merkmale der App sind ungenutzter Alt-Code).
  Kein Namensfilter in der App; beworbener Name laut Olys-Anleitung oft **„Solar regulator"** → sonst von Hand
  hinzufügen.
- Abruf: Nach dem Verbinden schreibt die App **`OK`** (ASCII) an `2AF1`. Der Regler streamt daraufhin fortlaufend
  einen **Live-Rahmen aus zwei Notifications (20 + 19 Zeichen)**, die zu **39 ASCII-Dezimalstellen** zusammengesetzt
  werden (`mStrRev20`/`mStrRev19`). `0x01` an `2AF1` fordert nur die Historie an.

## Live-Rahmen (39 Dezimalziffern, zeichenweise)

| Zeichen | Bedeutung | Faktor |
|--------:|-----------|--------|
| 0–2 | Ladestrom | /10 A |
| 3–5 | Batteriespannung | /10 V |
| 6–8 | PV-Leistung | W |
| 9–13 | geladene Kapazität | Ah |
| 14–19 | geladene Energie | Wh |
| 20–22 | PV-Spannung | /10 V |
| 23/24 | Ladezustand | 0/0 = lädt, 0/1 = voll, sonst lädt nicht |
| 25 | Regler-Übertemperatur | 0/1 |
| 26 | Batterie-Überspannung | 0/1 |
| 27 | PV-Überspannung | 0/1 |
| 28 | Batterie-Unterspannung | 0/1 |
| 29 | Last an | 0/1 |
| 30–32 | Laststrom | /10 A |
| 33–35 | Lastspannung | /10 V |
| 36–38 | Lastleistung | W |

Historie (bis 13 Tage, Ertrag/Verbrauch Wh, Vmax/Vmin, Pmax, Sonnenauf-/-untergang) wird bewusst nicht abgeholt.

## Umsetzung

- Treiber in `bms.cpp`: Branch `BMS_ECTIVE`, Geräteart `BMS_DEV_SOLAR`. `ective_connect` abonniert `2AF0`, merkt
  `2AF1`; der Poll-Zweig schreibt `OK`, sammelt bis 3 s und wertet den 39-Ziffern-Rahmen aus.
- Diagnose: serieller Befehl **`ective`** schaltet das Debug-Log an und schreibt die Roh-Antwort als
  `ECTIVE <- <hex> (Ziffern: …)` – zum Einsenden, falls die Kachel falsche Werte zeigt.

## Quellen

- App „ECTIVE Solar" 1.4 / `com.xuaya.olyssolar` (jadx-Dekompilat) – eigene Auswertung, nur Protokollwissen.
