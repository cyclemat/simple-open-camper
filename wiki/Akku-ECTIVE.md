# ☀️ ECTIVE / Olys / Antarion Solar (Mitschnitt)

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta – Byte-Format noch nicht bekannt, nur Mitschnitt* ·
Anbindung: Bluetooth · nur lesen

Die MPPT-Solarladeregler der **ECTIVE DSC-/SC-Serie** (erste Generation, App **„ECTIVE Solar"**) haben Bluetooth.
Dieselbe Technik steckt in den baugleichen Reglern **Olys MPPT5012A/5025A-DUO-BT** und **Antarion MPPT BT 10/20/30 A** –
ein Treiber deckt also alle drei Marken ab.

> **Wichtig:** Wir kennen die Werte (PV-Spannung/-Leistung, Batteriespannung, Ladestrom, Lastseite, Historie), aber
> **noch nicht, an welcher Stelle im Bluetooth-Paket sie stehen** – dafür gibt es kein öffentliches Projekt. Darum macht
> Simple Open Camper vorerst **nur einen Mitschnitt** und zeigt noch keine Messwerte. Mit einem Mitschnitt von einem
> echten Regler bauen wir den Treiber fertig. **Dafür brauchen wir dich** 👇

## Was macht das Panel schon?

- Erkennt den Regler (beworbener Name meist **„Solar regulator"**), sonst unter „Nicht erkannte Bluetooth-Geräte"
  von Hand als **„ECTIVE / Olys / Antarion Solar"** hinzufügen.
- Verbindet sich alle ~20 s kurz, abonniert alle Melde-Kanäle (Service `FFF0`/`FFE0`), sendet die beiden
  Kandidaten-Kommandos `014B`/`024B` und schreibt **alles Empfangene als Hex-Zeilen ins Debug-Log**.
- **Keine erfundenen Werte:** Solange das Format nicht bestätigt ist, zeigt die Kachel nur den Mitschnitt-Status.

## So hilfst du beim Nachbau (Mitschnitt)

Du brauchst nur den Regler, das Panel und kurz die **ECTIVE-Solar-App** auf dem Handy.

1. **Regler eintragen:** Im Panel unter **Akkus (BMS) → Gerät hinzufügen** den Regler auswählen (oder von Hand als
   „ECTIVE / Olys / Antarion Solar"). Die Original-App dabei **schließen** – es geht immer nur **eine**
   Bluetooth-Verbindung gleichzeitig.
2. **Mitschnitt einschalten:** In der seriellen Konsole den Befehl **`ective`** eingeben. Das schaltet das Debug-Log
   ein und erklärt die Schritte. (Alternativ „Debug-Log" in der Weboberfläche einschalten.)
3. **Laufen lassen** und dabei die **in der ECTIVE-App angezeigten Werte notieren** (z. B. Batterie 13,2 V, PV 18,6 V,
   Ladestrom 2,4 A). Am besten zwei, drei Mal mit **unterschiedlichen** Werten (Sonne/Schatten, morgens/abends).
4. **Log holen:** Die Zeilen sehen so aus:
   `BMS <MAC>: ECTIVE 014B/ascii <- 3031...` – sie stehen im Debug-Log (serieller Befehl `log zeigen` oder auf der
   SD-Karte).
5. **An den Entwickler schicken** (GitHub-Issue oder Discord): die Hex-Zeilen **und** die dazu notierten App-Werte.

Daraus bestimmt das PC-Werkzeug `ective_decode.py` die Byte-Positionen automatisch, und wir ergänzen den Treiber –
dann zeigt die Kachel echte Werte, für ECTIVE, Olys **und** Antarion.

## Hinweise

- **Generation prüfen:** Hat dein Regler einen externen **BT-1-Dongle**, gehört er zur App „ECTIVE Charge" und spricht
  vermutlich ein anderes Protokoll – dieser Weg passt dann nicht.
- Die **SC-Pro-Serie** hat zusätzlich **RS485/Modbus** – für die ist der Kabelweg vermutlich einfacher (siehe
  [Solar/Wechselrichter (Modbus)](Solar-Modbus)).
- Nur **eine** Bluetooth-Verbindung gleichzeitig: Original-App schließen, sonst kommt kein Mitschnitt zustande.

## Protokoll

*Technik für Entwickler und Neugierige – eigene Umsetzung, kein fremder Code übernommen.*

- TI-CC254x-Modul: Service `FFF0` („Simple Profile") bzw. `FFE0`, Notify z. B. `FFE1`/`FFF6`, CCCD `2902`.
- Antwort wird in der App aus **zwei Notifications (19 + 20 Byte)** zusammengesetzt, Werte als **Hex-Text mit
  Prüfsumme**. Byte-Positionen offen → per Mitschnitt bestimmen.
- Alles im Detail: [`docs/protokolle/ective_solar.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ective_solar.md)

## Quellen

- App „ECTIVE Solar" 1.4 (Code `com.xuaya.olyssolar`), Herstellerunterlagen – eigene Auswertung.
- [Mitschnitt-Anleitung (Olen/solar-monitor)](https://github.com/Olen/solar-monitor/blob/master/REVERSE-ENGNEER.md)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
