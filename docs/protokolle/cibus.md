# CI-BUS (CIVD) – gesammeltes Protokollwissen

Stand 2026-12-26. Grundlage für `src/cibus.cpp`, `src/dometic_cibus.cpp` und `src/thetford.cpp`. **Nichts davon ist an
einem echten Gerät mit Simple Open Camper geprüft** – alles Beta.

## Was der CI-BUS ist

- Branchenstandard des **CIVD** (Caravaning Industrie Verband) von 2011 für die Vernetzung von Bordgeräten in
  Wohnwagen/Wohnmobilen. Die Spezifikation ist **nicht öffentlich**; alles hier stammt aus Mitschnitten anderer Projekte.
- **Physik:** LIN (ISO 17987) – Eindraht, 12 V, Masse gemeinsam. **19200 Baud, 8N1.**
- **Rahmen:** Break (≥ 13 Bit dominant) · Sync `0x55` · PID (6-Bit-Kennung + 2 Paritätsbits) · 0–8 Datenbytes ·
  Prüfsumme. Die bekannten Geräte nutzen die **erweiterte Prüfsumme (LIN 2.x)**: Summe mit Übertrag über PID + Daten,
  dann invertiert. Klassisch (ohne PID) wird beim Empfang trotzdem angenommen.
- **Ein Master**, alle anderen Slaves. Master ist das zentrale Bedienteil (z. B. Truma CP Plus CI / iNet X, Hobby,
  Toptron, Swift/Sargent). Der Master sendet jeden Kopf; Daten kommen vom Master (Befehle) oder vom Slave (Zustand).
- Ein Dometic-Kühlschrank ohne Master zeigt **„W04“**.
- Panel als Master braucht am LIN-Transceiver den Master-Widerstand (Jumper bzw. 1 kΩ LIN–VBAT). Hört schon ein
  Bordpanel, bleibt der Jumper offen und das Panel liest nur mit.
- Break per UART: `0x00` mit 9600 Baud senden (= 18 Bit dominant), dann zurück auf 19200 für `0x55` + PID.

## Bekannte Kennungen

| ID | PID | Richtung | Bedeutung |
|---|---|---|---|
| `0x00` | `0x80` | Master, ohne Daten | Wecken (Thetford; wird einmal vor dem ersten Abfragen gesendet) |
| `0x0B` | `0x8B` | Master → Kühlschrank | Befehl an Dometic RC10 |
| `0x0C` | `0x4C` | Kühlschrank → Master | Zustand (Dometic RC10, Dometic RM/RML, Thetford – je eigene Belegung) |
| `0x1A` | `0x1A` | Master → Alde | Alde Compact 3020/3030 Befehl (gelbe RJ12-Buchse „CI-Bus“, siehe `src/alde.cpp`) |
| `0x1B` | `0x5B` | Alde → Master | Alde Zustand |
| `0x3C` / `0x3D` | `0x3C` / `0x7D` | Diagnose | LIN-Standard (Knotenadresse, Konfiguration) |

Weitere Kennungen (Heizung, Wasser, Licht der Aufbauhersteller) sind nicht öffentlich bekannt. Die Diagnose-Seite
(Bus-Mitschnitt → CI-BUS) listet alle gesehenen Kennungen mit Paritäts- und Prüfsummen-Prüfung.

## Dometic RC10 / RCL10.4 (Kompressor)

Zustand `0x0C` (8 Byte vom Kühlschrank):

| Byte | Bits | Bedeutung |
|---|---|---|
| D0 | 0–1 | Versorgung: 0 = 230 V AC, 1 = 24 V DC, 2 = 12 V DC |
| D0 | 3–4 | Betriebsart: 0 = Normal (Performance), 2 = Silent, 3 = Turbo |
| D0 | 5 | immer 1 |
| D0 | 6 | Kompressor läuft |
| D1 | – | Kühlstufe 1–5 |
| D2 | 5 | Tür offen (Bit 1 umstritten: Kondensator-Lüfter?) |
| D3 | 2 / 3 | Lüfter 1 / 2 vorhanden |
| D6 | 0–6 | Fehlercode (Bit 7 immer 1) |
| D7 | 7 | eingeschaltet |
| D7 | 2–4 | Übernahme-/Änderungsmerker |

Fehlercodes: 1 W01, 2 W02, 3 E03, 4 W04 (kein CI-Master), 10 W10 (Tür > 2 min offen), 11, 14, 17/18 (Abtauheizung),
19, 26, 32–35 (E-Fehler). Die Innentemperatur steht in keinem bekannten Rahmen.

Beispiele: `22 05 00 01 00 00 80 80` (230 V, Normal, Stufe 5, an), `62 05 02 01 00 00 80 80` (Kompressor läuft);
vollständig mit Kopf und Prüfsumme: `55 4C 62 02 02 05 00 00 80 90 37`.

Befehl `0x0B` (8 Byte vom Master):

| Byte | Wert |
|---|---|
| D0 | `0x20 | Betriebsart << 3 | Versorgung` (Versorgung aus dem letzten Zustand übernehmen) |
| D1 | Kühlstufe 1–5 |
| D2 | `0x80` |
| D3–D6 | `0x00` |
| D7 | `an << 7 | Übernahme-Merker` |

Ablauf (toluen-kodekrets): Rahmen **mit** Übernahme-Merker `0x0C` senden, ~50 ms warten, noch einmal mit Merker, dann
**ohne** Merker. Danach am Zustand prüfen (an/aus, Stufe, Betriebsart), sonst bis zu dreimal wiederholen.
Morett85 nutzt als Merker nur `0x08` und schickt bei eingeschalteter Steuerung jede Sekunde einen Spiegel des Zustands
(„Herzschlag“); Simple Open Camper sendet Befehle nur bei einer Änderung und fragt sonst jede Sekunde den Zustand ab.
Beispiel Ausschalten: `55 8B 22 01 80 00 00 00 00 0C C4`.

Am Kühlschrank muss im Menü die CI-BUS-Bedienung eingeschaltet sein.
Hängt die Leitung (5 Abfragen ohne Antwort), setzt der Treiber die UART-Pins neu (wie Morett85).

## Dometic RM / RML 10.4T (Absorber) – nur lesen

Zustand `0x0C`:

| Byte | Bedeutung |
|---|---|
| B0 | Energie: 9 Auto Gas, 11 Gas, 21 12 V, 25 Auto 230 V, 31 230 V (andere Quelle: Bits 0–2 = 1 Auto / 3 Gas / 5 12 V / 7 230 V) |
| B1 | Kühlstufe 1–5 |
| B2, B5 | unbekannt |
| B3 | Fehler: 0 keiner, 6 = 12-V-Leitung getrennt, 50 = kein Gas |
| B4 | Bit 4 (`0x10`) Tür offen, Bit 3 (`0x08`) Strom/Neustart? |

Beispiel: `19 04 02 00 06 15 00 00`. Befehle sind **nicht bekannt**; eine Abfrage per Knotenadresse (`0xB2`) bekam
keine Antwort. Ein Mitschnitt mit einem Original-Bedienteil beim Umschalten fehlt noch.

## Thetford N3000 / N4000 / T2000 – nur lesen

Siehe [thetford_cibus.md](thetford_cibus.md) (Zustand `0x0C`, Wecken mit `0x00`, Abfrage alle 5 s).

## Andere Geräte, die „CI-Bus“ heißen

- **Alde Compact 3020/3030:** gelbe RJ12-Buchse „CI-Bus“, Kennungen `0x1A`/`0x1B` – läuft in Simple Open Camper als
  Heizung per Kabel (`src/alde.cpp`), nicht am CI-BUS-Anschluss.
- **Hobby (LSG):** RS232 mit ASCII-Befehlen (`$<id>:<wert>`, `!tgl:` …) – kein LIN, siehe `src/hobby.cpp`.
- **Unbekannt:** Votronic CI-BUS-Geräte, LEAB LPS II (CAN-LIN-Gateway), Thitronik, Wentronic.

## Quellen und Lizenzen

- Morett85/esphome-dometic-cibus – MIT (RC10: Belegung, Befehl, Herzschlag, Neu-Setzen der Pins)
- toluen-kodekrets/esphome-dometic-rc10 – MIT (RC10: Tür-Bit, Übernahme-Ablauf, Beispielrahmen)
- YpsilonTM, rajiva – GPL (Dometic RM/RML) – **nur Wissen**, eigene Umsetzung, kein Code übernommen
- skrebber/thetford (horchi/linux-homectld) – GPL – **nur Wissen**
- Eigener Code in Simple Open Camper (PolyForm NC 1.0.0).
