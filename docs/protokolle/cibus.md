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
| `0x3C` / `0x3D` | `0x3C` / `0x7D` | Diagnose | LIN-Standard (Knotenadresse, Konfiguration), klassische Prüfsumme |
| `0x08` | `0x08` | Master → Klima | Dometic- bzw. Truma-Klimaanlage Befehl |
| `0x17` | `0x97` | Klima → Master | Klimaanlage Zustand (Dometic bzw. Truma Aventa/Saphir) |
| `0x1C` | `0x9C` | Master → Wechselrichter | Dometic-Wechselrichter Befehl (**bewusst weggelassen**) |
| `0x1D` | `0xDD` | Wechselrichter → Master | Dometic-Wechselrichter Zustand |
| `0x15` / `0x18` | `0x55` / `0xD8` | Master → Ladegerät | Dometic-Ladegerät Befehl (**bewusst weggelassen**) |
| `0x16` / `0x19` | `0xD6` / `0x99` | Ladegerät → Master | Dometic-Ladegerät Zustand |
| `0x20` | `0x20` | Solarregler → Master | Dometic-Solarregler Zustand |

Weitere Kennungen (Heizung, Wasser, Licht der Aufbauhersteller) sind nicht öffentlich bekannt. Die Diagnose-Seite
(Bus-Mitschnitt → CI-BUS) listet alle gesehenen Kennungen mit Paritäts- und Prüfsummen-Prüfung.

## Geräte erkennen (LIN-Diagnose)

Der Master fragt mit `0x3C` (klassische Prüfsumme) **Read By Identifier** (SID `0xB2`, Kennung `0x00` = Produktdaten):
`7F 06 B2 00 FF 7F FF FF` (7F = alle Knoten, Lieferant/Funktion als Platzhalter `7FFF`/`FFFF`). Danach liest er
`0x3D`: `NAD 06 F2 <Lieferant LE> <Funktion LE> <Variante>`. Weitere Kennungen: `0x01` Seriennummer, `0x20`
Firmware, `0x23` aktueller Fehler (Truma). Nicht jedes Gerät antwortet. Simple Open Camper fragt nur auf Knopfdruck
(„Gerät am Bus erkennen“ bzw. Befehl `cibus suchen`) und nur, wenn kein anderer Master am Bus ist.

| Lieferant | Hersteller |
|---|---|
| `0x1234` | Dometic |
| `0x1987` | Votronic |
| `0x41DE` | Alde |
| `0x4617` | Truma |
| `0x55BE` | Büttner |
| `0x7468` | Thetford |

Die Lieferanten-Liste stammt aus einer gesammelten Beschreibung und ist nicht an Geräten bestätigt.

| Gerät | NAD | Funktion | Variante | Rahmen |
|---|---|---|---|---|
| Dometic Absorber-Kühlschrank | `0x0B` | `0x0000` | – | `0x0B` / `0x0C` |
| Dometic Kompressor-Kühlschrank | `0x02` | `0x0C01` | – | `0x0B` / `0x0C` |
| Dometic Wechselrichter | – | – | – | `0x1C` / `0x1D` |
| Dometic Klimaanlage | – | – | – | `0x08` / `0x17` |
| Dometic Dachlüfter | `0x20` | `0x0010` | – | – |
| Dometic FreshJet | `0x18` | `0x0004` | 6 / 7 (Inverter) | – |
| Dometic Solarregler | `0x01` | `0x0000` | 1–6 | Info `0x20` |
| Dometic Ladegerät | – | – | – | `0x15`/`0x18` Befehl, `0x16`/`0x19` Info |
| Truma Aventa Comfort / Eco / Compact / Compact Plus | `0x02` | `0x0C00` / `0C04` / `0C06` / `0C07` | 0 ohne, 1 mit Licht | `0x08` / `0x17` |
| Truma Saphir Compact / Compact RC | `0x02` | `0x0C01` / `0x0C05` | 0 | `0x08` / `0x17` |
| Alde Compact 3020 / 3030 / 3030 Plus | `0x10` | `0x0001` / `0002` / `0003` | – | `0x1A` / `0x1B` |

Eine zweite Quelle nennt `0x0C05` „Saphir Comfort RC“ und `0x0C07` „Aventa Comfort Plus“ – die Namen sind unsicher.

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

## Dometic RM / RML 10.4T (Absorber)

Zustand `0x0C`:

| Byte | Bedeutung |
|---|---|
| B0 | Bits 0–2 **gewählte** Betriebsart (0 aus, 1 Auto, 3 Gas, 5 12 V, 7 230 V), Bits 3–4 **aktive** Quelle (1 Gas, 2 12 V, 3 230 V) – passt zu den Mitschnitten 9/11/21/25/31 (`0x09` Auto+Gas, `0x0B` Gas, `0x15` 12 V, `0x19` Auto+230 V, `0x1F` 230 V) |
| B1 | Kühlstufe mit gespiegelten Bits: `0x8` = 1, `0x4` = 2, `0xC` = 3, `0x2` = 4, `0xA` = 5 (1–5 direkt wird als Rückfall auch angenommen) |
| B2 | Bit 0 Türrahmenheizung |
| B3 | Fehler: 0 keiner, 6 = 12-V-Leitung getrennt, 50 = kein Gas |
| B4 | Bit 4 (`0x10`) Tür offen, Bit 3 (`0x08`) Strom/Neustart? |
| B5 | unbekannt |

Beispiel: `19 04 02 00 06 15 00 00`.

Befehl `0x0B` (8 Byte vom Master): `[Betriebsart, Stufen-Code, Türrahmenheizung, Stunde BCD, Minute BCD, FF, FF, FF]`
(Betriebsart wie B0 Bits 0–2, 0 = aus; Stufen-Code wie B1). Simple Open Camper sendet ihn zweimal und prüft danach den
Zustand (bis zu drei Versuche), nur mit „Schalten erlauben“ und nur, wenn kein anderer Master am Bus ist.

## Weitere Dometic-Geräte – nur lesen

**Wechselrichter, Zustand `0x1D`:** D0 Eingangsspannung (Skalierung unsicher, ×0,1 V angenommen), D1 Strom in A,
D2 Last in %, D3 Bits 0–3 Unterspannung / Überspannung / Überlast / Fehler, D4 Bit 0 an, Bit 1 Netz OK, Bits 2–6
LIN-Fehler / Einstellfehler / Übertemperatur / Batterie niedrig / Batterie hoch, D5 Bit 6 Bypass.
Befehl `0x1C`: **bewusst weggelassen (umgeht Schutzfunktionen).**

**Solarregler, Zustand `0x20`:** Spannung = LE16(B0, B1) × 0,01 V, Strom = LE16(B2, B3) × 0,1 A, B4 Bits 0–1 Phase
(Bulk/MPPT, Absorption, Float, Desulfatierung), Bit 2 an, Bit 3 reduziert, Bit 4 Sicherung/Fehler, Bit 6 MPPT.

**Ladegerät, Zustand `0x16` bzw. `0x19`:** B0 × 0,2 A Ladestrom, B1 Bit 0 Silent, Bit 1 reduziert, Bit 2 Störung,
Bit 3 lädt. Befehl `0x15`/`0x18`: **bewusst weggelassen (umgeht Schutzfunktionen).**

**Klimaanlage, Zustand `0x17`:** B0 Bits 0–2 Betriebsart (Kühlen/Entfeuchten/Heizen/Lüften/Auto), Bit 3 Schlafmodus,
Bit 7 an; B1 Bits 1–3 Lüfter (niedrig/mittel/hoch/Nacht). Die Temperatur-Bytes sind in der Quelle widersprüchlich
(das Beispiel `0x16` passt weder zu „mittel“ noch zu 22 °C) – Simple Open Camper zeigt sie nur als Rohwert und
steuert die Dometic-Klimaanlage deshalb nicht. **Mitschnitte gesucht** (Anleitung im Wiki „Kühlbox“): `0x08` und
`0x17` beim Ändern von Betriebsart, Lüfter, Solltemperatur (1-°C-Schritte), Schlafmodus und Licht.

## Truma Aventa / Saphir am CI-BUS (`0x08` / `0x17`)

Temperaturen als 12 Bit in 0,1 K (°C = Wert × 0,1 − 273), Bits 12–15 = Regelart (0 normal, 1 Automatik mit
größerer Schaltschwelle).

Zustand `0x17`: B0–B1 Raum ist, B2–B3 Soll (`0x0000` = aus), B4 Lüfter (`0x70` ohne Bedeutung, `0x71` niedrig,
`0x72` mittel, `0x73` hoch, `0x74` Nacht, `0x00` aus), B5 Bits 0–3 Betriebsart (0 aus, 4 Lüften, 5 Kühlen, 6 Heizen,
7 Auto), Bit 4 Handbetrieb, Bit 5 Störung, Bits 6–7 immer 1, B6 Licht 0–100 %, B7 `0xFF`.
Beispiel `6C 0B 00 00 00 C0 00 FF` = 19,4 °C, aus.

Befehl `0x08`: B0–B1 Soll + Regelart (Normal 16–31 °C, Automatik 18–25 °C), B2 Lüfter `0x71`–`0x74`, B3 Betriebsart
(0/4/5/6/7 wie oben), B4–B5 `0xFF`, B6 Licht 0–100 % (`0xFF` bei Variante 0 ohne Licht), B7 `0xFF`.
Die Beispielwerte der Quelle passen teils nicht zur Formel (z. B. `E0 05` für 22,4 °C; richtig wäre `8A 0B`) –
Simple Open Camper rechnet nach der Formel.

Simple Open Camper zeigt die Werte unter „Truma CI“ und als Klima-Kachel „Truma Klima (CI-BUS)“. Mit „Schalten
erlauben“ (und nur, wenn das Panel Master ist) sendet es `0x08` zweimal und prüft danach den Zustand (bis zu drei
Versuche): Betriebsart, Soll (bei Auto mit Regelart 1, 18–25 °C), Lüfter, Licht (nur wenn das Gerät Licht meldet).
Der Befehl wird nicht dauernd wiederholt – ob die Anlage das braucht, ist noch nicht geprüft.

## Thetford N3000 / N4000 / T2000 – nur lesen

Siehe [thetford_cibus.md](thetford_cibus.md) (Zustand `0x0C`, Wecken mit `0x00`, Abfrage alle 5 s).

## Andere Geräte, die „CI-Bus“ heißen

- **Alde Compact 3020/3030:** gelbe RJ12-Buchse „CI-Bus“, Kennungen `0x1A`/`0x1B` – läuft in Simple Open Camper als
  Heizung per Kabel (`src/alde.cpp`), nicht am CI-BUS-Anschluss. Die gesammelte Beschreibung (NAD `0x10`, Funktion 1–3,
  Temperaturen × 0,5 − 42 °C, Soll × 0,5 + 5 °C, Gas/Elektro 0–3 kW, Warmwasser 0 aus / 1 normal / 2 Boost / 3 Auto)
  deckt sich mit `alde.cpp`; neu ist nur Warmwasser 3 = Auto (wird nicht gesendet).
- **Truma-Heizung (TIN-Bus, 9600 Baud):** eigener Truma-LIN, nicht der CI-BUS – siehe `src/truma_combi.cpp`
  (alte Combi `0x03`–`0x07`/`0x16`, Combi ab 2018 `0x20`–`0x22` + `0xB8` Ein/Aus, Fehler über `0xB2` Kennung `0x23`).
- **Hobby (LSG):** RS232 mit ASCII-Befehlen (`$<id>:<wert>`, `!tgl:` …) – kein LIN, siehe `src/hobby.cpp`.
- **Unbekannt:** Votronic CI-BUS-Geräte, LEAB LPS II (CAN-LIN-Gateway), Thitronik, Wentronic.

## Quellen und Lizenzen

- Morett85/esphome-dometic-cibus – MIT (RC10: Belegung, Befehl, Herzschlag, Neu-Setzen der Pins)
- toluen-kodekrets/esphome-dometic-rc10 – MIT (RC10: Tür-Bit, Übernahme-Ablauf, Beispielrahmen)
- YpsilonTM, rajiva – GPL (Dometic RM/RML) – **nur Wissen**, eigene Umsetzung, kein Code übernommen
- skrebber/thetford (horchi/linux-homectld) – GPL – **nur Wissen**
- Vom Nutzer gesammelte Protokollbeschreibungen (LIN-Diagnose, Dometic-Geräte, Truma-Klima, Alde) – nur Wissen.
- Eigener Code in Simple Open Camper (PolyForm NC 1.0.0).
