# 🔋 Enerdrive ePRO / TBS Dashboard

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Omnicharge Solar = läuft (als Renogy); ePRO & Co. Beta, nur
Mitschnitt* · Anbindung: Bluetooth · nur lesen

Die App **„ePRO Battery Monitor"** von **Enerdrive** ist baugleich mit **„Dashboard Mobile"** von **TBS Electronics**.
Sie bedient zwei ganz verschiedene Gerätefamilien – und die gehen bei uns zwei verschiedene Wege:

## Weg A – Omnicharge Solar: läuft schon (als „Renogy Laderegler")

Die **TBS Omnicharge Solar**-Laderegler (OCS100-20/30/50, OCS150-60, OCS250-70) sind innen **SRNE-MPPT-Regler** und
sprechen über Bluetooth **genau das Modbus-Protokoll wie Renogy** (Rover/Wanderer). Das kann unsere Firmware bereits.

**So bindest du einen Omnicharge Solar ein:**

1. Unter **Akkus (BMS) → Gerät hinzufügen** bzw. **„Nicht erkannte Bluetooth-Geräte"** den Regler von Hand als
   **„Renogy Laderegler"** auswählen (er hat keinen `BT-TH-…`-Namen, darum wird er nicht automatisch erkannt).
2. Fertig – die Kachel zeigt SoC, Batteriespannung, Ladestrom, PV-Spannung/-Leistung und die Ladephase.

Siehe auch [Renogy-Geräte](Akku-Renogy).

## Weg B – ePRO Plus, Expert Modular, Omnicharge2/DC: nur Mitschnitt

Die Batteriemonitore **ePRO Plus** und **Expert Modular** sowie die Lader **Omnicharge2** und **Omnicharge DC** laufen
über den **QuickLink-to-Bluetooth-Dongle** (TBS-eigener Dienst `65333333-…`, „DataDump"-Pakete).

> **Wichtig:** Wir kennen die Werte (Spannung, Strom, SoC/SoH, Temperatur, Restlaufzeit, Ladephase, Alarme, Historie),
> aber **noch nicht, wie das Paket aufgebaut ist** – dafür gibt es kein öffentliches Projekt. Darum macht das Panel
> vorerst **nur einen Mitschnitt** und zeigt noch keine Messwerte. Mit einem Mitschnitt von einem echten Gerät bauen wir
> den Treiber fertig. **Dafür brauchen wir dich** 👇

### Was macht das Panel schon?

- Gerät unter „Nicht erkannte Bluetooth-Geräte" von Hand als **„Enerdrive / TBS Dashboard"** hinzufügen
  (es gibt keinen festen Namensfilter).
- Verbindet sich alle ~20 s kurz, abonniert alle Melde-Kanäle im Dienst `65333333-…` und schreibt **alles Empfangene
  als Hex-Zeilen ins Debug-Log**.
- **Keine erfundenen Werte:** Solange das Format nicht bestätigt ist, zeigt die Kachel nur den Mitschnitt-Status.

### So hilfst du beim Nachbau (Mitschnitt)

1. **Gerät eintragen:** Im Panel unter **Akkus (BMS) → Gerät hinzufügen** von Hand als „Enerdrive / TBS Dashboard".
   Die Original-App dabei **schließen** – es geht immer nur **eine** Bluetooth-Verbindung gleichzeitig.
2. **Mitschnitt einschalten:** In der seriellen Konsole den Befehl **`tbs`** eingeben (schaltet das Debug-Log ein und
   erklärt die Schritte). Alternativ „Debug-Log" in der Weboberfläche.
3. **Zusätzlich am Handy mitschneiden:** In den **Android-Entwickleroptionen** das **„Bluetooth-HCI-Snoop-Log"**
   einschalten, mit der ePRO-App verbinden, Status/Historie/Einstellungen öffnen und dabei die **angezeigten Werte
   notieren** (Fotos helfen).
4. **Log holen:** Die Panel-Zeilen sehen so aus: `BMS <MAC>: TBS <- 94C3…`. Das HCI-Snoop-Log öffnest du am PC in
   Wireshark (Filter `btatt`): Writes = Anfragen, Notifications = Antworten.
5. **An den Entwickler schicken** (GitHub-Issue oder Discord): die Hex-Zeilen/den Mitschnitt **und** die notierten Werte.

## Hinweise

- Nur **eine** Bluetooth-Verbindung gleichzeitig: Original-App schließen, sonst kommt kein Mitschnitt zustande.
- Expert Modular kann vom Installateur mit einer **PIN gesperrt** werden; ob Lesen trotz Sperre geht, ist offen.

## Protokoll

*Technik für Entwickler und Neugierige – eigene Umsetzung, kein fremder Code übernommen.*

- Weg A: BT-1-Schema (`FFD0`/`FFD1` schreiben, `FFF0`/`FFF1` Notify), Modbus RTU, SRNE/Rover-Registerkarte.
  Testrahmen `FF 03 01 00 00 22 D1 F1`.
- Weg B: Dienst `65333333-A115-11E2-9E9A-0800200CA100`, Merkmale `…CA101`/`…CA102`, „DataDump" (J1939-Begriffe
  PGN/SPN/NAME, Byte-Stuffing). Paketformat offen → per Mitschnitt bestimmen.
- Alles im Detail: [`docs/protokolle/enerdrive_tbs.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/enerdrive_tbs.md)

## Quellen

- App „ePRO Battery Monitor" 2.2.2 (`com.enerdrive.dashboardmobile`) – eigene Auswertung.
- [cruscio/renogy-bt](https://github.com/cruscio/renogy-bt) (Weg A, Modbus/UUIDs)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
