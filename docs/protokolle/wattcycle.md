# WattCycle – Bluetooth-Protokoll „WATT“ (Kurzfassung)

Grundlage: Auswertung der Hersteller-App „WattCycle“ 26.1.0 (`com.gz.wattcycle`) und ein ESPHome-Projekt, das an einem
WattCycle 12 V 100 Ah lief (frabnet/esphome-wattcycle-ble, ohne Lizenz – nur Protokollwissen). Eigene Umsetzung in
`src/bms.cpp` (`BMS_WATTCYCLE`, Schalter `BMS_WATTCYCLE_ON`). **Beta, an keinem Akku getestet.** Nur lesen.

## Erkennung

- Die App zeigt nur Geräte, deren Name mit `WT`, `XDZN`, `DH`, `60` oder `JDY` beginnt. WattCycle-Akkus heißen meist `WT…`.
- Herstellerdaten (AD-Typ 0xFF), 14 Byte: `MAC(6) · Kennung BE (57 54 = WattCycle, 20 00 = JBD) · Version · Verschlüsselung ·
  Geräteart · SoC % · Spannung roh · Strom roh`. Die Kennung steht hier **nicht** vorn – ein normaler Parser liest die ersten
  zwei MAC-Bytes als Hersteller-ID.
- Variante: Kennung 0x5754 vorn (`54 57`), danach ein Hinweis-Byte: 1 WATT, 2 JBD, 3 JK, 4 PACE.
- Nach dem Verbinden: Dienst `FFF0` mit `FFF2`/`FFF1` = WATT, `FF00` = JBD-BMS (läuft im Panel als „JBD“).
- Panel: WATT bei Kennung 57 54 bzw. Hinweis 1, bei Namen `XDZN…` und bei `WT…` ohne Dienst `FF00` (`WT-…` ist die
  Alpicool-Kühlbox). Sonst von Hand als „WattCycle“ zuordnen.

## Verbindung

- Dienst `FFF0`: Notify `FFF1` (Antworten, oft mehrere Pakete), Schreiben `FFF2` (Anfragen, ohne Bestätigung).
- Freischalten: ASCII `HiLink` (`48 69 4C 69 6E 6B`) an `FFFA` (die App sucht `FFFA` in allen Diensten). Keine Kopplung.

## Rahmen

```
Lesen:    HEAD FLAG 01 03 REG_H REG_L 00 00 [INFO] CRC CRC 0D
Antwort:  HEAD VER  01 FUNC REG_H REG_L LEN_H LEN_L DATEN[LEN] CRC CRC 0D     (Länge LEN + 11, FUNC 0x86 = Fehler)
```

- HEAD `7E` (die App probiert zuerst 7E, dann 1E an Register 30). Das ESPHome-Projekt schickt `1E`.
- CRC-16/Modbus (0xA001, Start 0xFFFF) über alles vor der Prüfsumme. Die App hängt sie **High-Byte zuerst** an, das
  ESPHome-Projekt Low-Byte zuerst. Das Panel probiert alle vier Kombinationen und nimmt Antworten in beiden Reihenfolgen.
- Beispiel: Register 140 = `7E 00 01 03 00 8C 00 00 99 42 0D`.
- Neues Framing: wenn die Antwort auf Register 30 einen Verbindungsmodus enthält und VER ≥ 1 ist → FLAG `01`, nach LEN ein
  INFO-Block (`00 05 01 00 20 00 20` bei 140/141, sonst `00 00`).

## Register 140 – Werte (Big-Endian)

`N` · N × Zelle mV · `M` · MOS-, Platinen- und M−2 Zelltemperaturen (`(roh − 2730) / 10` °C) · Strom · Spannung /100 V ·
Rest /10 Ah · Voll /10 Ah · Zyklen · Nenn /10 Ah · SoC % · optional SoH % …

Strom: Bit 15 = negativ (entladen), Bit 14 = Wert in 0,1 A (sonst ganze A), Bit 13..0 = Betrag. `C0 7D` = −12,5 A.

## Register 141 – Status

`N` · N Zellzustände · `M` · M Temperaturzustände · Ladestrom-, Spannungs-, Entladestrom-Zustand · Modus (0 Ruhe, 1 laden,
2 entladen) · Status 1 (Schutz: Zelle/Pack Über-/Unterspannung, Lade-/Entlade-Überstrom, Hardware, Ladespannung) · Status 2
(Schutz Temperatur) · Status 3 (Bit 1 Lade-MOS an, Bit 2 Entlade-MOS an) · frei · Status 5 (Fehler: MOS, Fühler, Zelle) ·
2 frei · Warnung 1 · Warnung 2 · Balancing-Bits. Zustandscodes: 00 normal, 01/02 Warnung unten/oben, F0/F1 Schutz.

Das Panel meldet Status 1, 2 und 5 als Alarm (Warnungen nicht).

## Register 146 – Produkt

Je 20 Zeichen ASCII: Firmware, Hersteller, Seriennummer (die 112-Byte-Variante hat dahinter Hardware-Version, Produkt-ID).

## Nicht eingebaut

Schreiben (Funktion 0x06): Register 130/131 Lade-/Entlade-MOS, 132 Neustart, 133 Werkseinstellungen, Schutzparameter 2–89,
501–708, Passwort 121. Das Panel schreibt nichts.
