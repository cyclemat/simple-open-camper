# ☀️ ECTIVE / Olys / Antarion Solar

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta – an echter Hardware noch nicht getestet* ·
Anbindung: Bluetooth · nur lesen

Die MPPT-Solarladeregler der **ECTIVE DSC-/SC-Serie** (erste Generation, App **„ECTIVE Solar"**) haben Bluetooth.
Dieselbe Technik steckt in den baugleichen Reglern **Olys MPPT5012A/5025A-DUO-BT** und **Antarion MPPT BT 10/20/30 A** –
ein Treiber deckt also alle drei Marken ab.

> **Beta:** Das Protokoll ist aus der ECTIVE-Solar-App herausgearbeitet und der Treiber liest die Live-Werte, aber wir
> konnten es noch **an keinem echten Regler** prüfen. Rückmeldungen (siehe unten) helfen uns sehr.

## Was zeigt das Panel?

- **PV-Spannung und -Leistung** des Solarmoduls
- **Batteriespannung und Ladestrom** in den Akku
- **Lastseite:** Strom, Spannung, Leistung am Lastausgang
- **Geladene Energie** (Wh) und geladene Kapazität (Ah)
- **Zustand:** lädt / Akku voll, dazu Alarme (Regler heiß, Über-/Unterspannung)

## Einrichten

1. Im Panel unter **Akkus (BMS) → Gerät hinzufügen** den Regler auswählen. Der beworbene Name ist oft
   **„Solar regulator"**; taucht er nicht auf, unter **„Nicht erkannte Bluetooth-Geräte"** von Hand als
   **„ECTIVE / Olys / Antarion Solar"** hinzufügen.
2. Die **Original-App schließen** – es geht immer nur **eine** Bluetooth-Verbindung gleichzeitig.
3. Fertig. Die Kachel erscheint unter „Akkus (BMS)" bzw. als Solar-Kachel.

## Wenn Werte fehlen oder falsch sind

Bitte hilf uns beim Prüfen (das Gerät ist noch nicht an echter Hardware getestet):

1. Serieller Befehl **`ective`** (schaltet das Debug-Log ein) oder „Debug-Log" in der Weboberfläche.
2. Das Panel verbindet sich alle ~20 s kurz und schreibt die Roh-Antwort als
   `BMS <MAC>: ECTIVE <- <hex> (Ziffern: …)` ins Log (serieller Befehl `log zeigen` oder SD-Karte).
3. Diese Zeile **zusammen mit den in der ECTIVE-App angezeigten Werten** per GitHub-Issue oder Discord einsenden.

## Hinweise

- **Generation prüfen:** Hat dein Regler einen externen **BT-1-Dongle**, gehört er zur App „ECTIVE Charge" und spricht
  vermutlich ein anderes Protokoll – dieser Weg passt dann nicht.
- Die **SC-Pro-Serie** hat zusätzlich **RS485/Modbus** – für die ist der Kabelweg vermutlich einfacher.
- Nur **eine** Bluetooth-Verbindung gleichzeitig: Original-App schließen.

## Protokollwissen

*Technik für Entwickler und Neugierige – eigene Umsetzung aus der dekompilierten App, kein fremder Code übernommen.*

- **Transport:** serielles BLE-Profil, Dienst `18F0`, Notify `2AF0`, Schreiben `2AF1` (die älteren `FFF0`/`FFE0`-
  Merkmale der App sind ungenutzter Alt-Code).
- **Abruf:** Nach dem Verbinden `OK` (ASCII) an `2AF1` schreiben → der Regler streamt fortlaufend einen Live-Rahmen
  aus zwei Notifications (**20 + 19 Zeichen = 39 ASCII-Dezimalstellen**). `0x01` an `2AF1` fordert nur die Historie an.
- **Live-Rahmen** (jedes Zeichen eine Dezimalziffer):

  | Zeichen | Bedeutung | Faktor |
  |--------:|-----------|--------|
  | 0–2 | Ladestrom | /10 A |
  | 3–5 | Batteriespannung | /10 V |
  | 6–8 | PV-Leistung | W |
  | 9–13 | geladene Kapazität | Ah |
  | 14–19 | geladene Energie | Wh |
  | 20–22 | PV-Spannung | /10 V |
  | 23/24 | Ladezustand (0/0 = lädt, 0/1 = voll) | — |
  | 25–28 | Alarme: Regler heiß, Batterie-Über-, PV-Über-, Batterie-Unterspannung | 0/1 |
  | 29 | Last an | 0/1 |
  | 30–32 | Laststrom | /10 A |
  | 33–35 | Lastspannung | /10 V |
  | 36–38 | Lastleistung | W |

- Historie (bis 13 Tage) wird bewusst nicht abgeholt.
- Alles im Detail: [`docs/protokolle/ective_solar.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ective_solar.md)

## Quellen

- App „ECTIVE Solar" 1.4 (Code `com.xuaya.olyssolar`, jadx-Dekompilat) – eigene Auswertung, nur Protokollwissen.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
