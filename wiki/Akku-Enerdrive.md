# 🔋 Enerdrive ePRO / TBS Dashboard

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Omnicharge Solar = läuft (als Renogy); ePRO & Co. Beta, an keinem
Gerät getestet* · Anbindung: Bluetooth · nur lesen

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

## Weg B – ePRO Plus, Expert Modular, Omnicharge2/DC (QuickLink)

Die Batteriemonitore **ePRO Plus** und **Expert Modular** sowie die Lader **Omnicharge2** und **Omnicharge DC** laufen
über den **QuickLink-to-Bluetooth-Dongle** (TBS-eigener Dienst `65333333-…`). Das Panel liest sie jetzt direkt aus.

> **Stand:** eingebaut, aber **an keinem echten Gerät getestet** (Beta). Das Protokoll ist bekannt; wenn die Kachel
> keine oder falsche Werte zeigt, hilft uns ein kurzer Mitschnitt (unten) beim Feinschliff. 👇

### Einrichten

1. Gerät unter **Akkus (BMS) → Gerät hinzufügen** bzw. „Nicht erkannte Bluetooth-Geräte" von Hand als
   **„Enerdrive / TBS Dashboard"** auswählen (es gibt keinen festen Namensfilter).
2. Das Panel verbindet alle ~20 s kurz, fragt das Gerät ab und zeigt Spannung, Strom, SoC, SoH, Temperatur und
   Restlaufzeit; Gerätefehler erscheinen als Hinweis.
3. Die Original-App dabei **schließen** – es geht immer nur **eine** Bluetooth-Verbindung gleichzeitig.

Nur **Lesen**: Reset, Installateur-Sperre und das Schreiben von Einstellungen baut das Panel bewusst **nicht** ein.

### Wenn Werte fehlen oder falsch sind (Mitschnitt)

1. Serieller Befehl **`tbs`** (schaltet das Debug-Log ein). Das Panel schreibt die Roh-Antwort als
   `BMS <MAC>: TBS N Rahmen <- …` ins Log (serieller Befehl `log zeigen` oder SD-Karte).
2. Zusätzlich am Handy: **Android-Entwickleroptionen → „Bluetooth-HCI-Snoop-Log"** einschalten, mit der ePRO-App
   verbinden, Status/Historie/Einstellungen öffnen und die angezeigten Werte notieren (Fotos helfen).
3. Beides an den Entwickler schicken (GitHub-Issue oder Discord).

## Hinweise

- Nur **eine** Bluetooth-Verbindung gleichzeitig: Original-App schließen.
- Expert Modular kann vom Installateur mit einer **PIN gesperrt** werden; ob Lesen trotz Sperre geht, ist offen.
- Welches der beiden Dongle-Merkmale (`…CA101`/`…CA102`) schreibt bzw. meldet, ist noch nicht sicher – das Panel
  probiert es automatisch.

## Protokoll

*Technik für Entwickler und Neugierige – eigene Umsetzung, kein fremder Code übernommen.*

- Weg A: BT-1-Schema (`FFD0`/`FFD1` schreiben, `FFF0`/`FFF1` Notify), Modbus RTU, SRNE/Rover-Registerkarte.
  Testrahmen `FF 03 01 00 00 22 D1 F1`.
- Weg B: Dienst `65333333-A115-11E2-9E9A-0800200CA100`, Merkmale `…CA101`/`…CA102`, QuickLink (J1939-artige Rahmen
  `AA…99`, Escape `A9`, PGN/SPN/NAME). NAME-Request + „alles senden", dann Live-PGNs 127000 ff. auswerten – eigene
  Umsetzung aus dem Protokollwissen (dekompilierte App, Header privat; kein fremder Code übernommen).
- Alles im Detail: [`docs/protokolle/enerdrive_tbs.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/enerdrive_tbs.md)

## Quellen

- App „ePRO Battery Monitor" 2.2.2 (`com.enerdrive.dashboardmobile`) – eigene Auswertung.
- [cruscio/renogy-bt](https://github.com/cruscio/renogy-bt) (Weg A, Modbus/UUIDs)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
