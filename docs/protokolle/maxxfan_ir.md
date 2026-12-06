# MaxxFan Deluxe – Infrarot

Stand 0.2.28, **Beta, an keinem Lüfter getestet.** Protokollwissen aus brown-studios/esphome-maxxfan-protocol (MIT,
Copyright (c) 2025 Jeff Brown) und mcgyver78/dbus-maxxfan (MIT), eigene Umsetzung in `src/sat/sat_ir.cpp`.

## Signal

- Träger 38 kHz, etwa ⅓ Tastverhältnis (50 % geht auch).
- Ein Symbol = 834 µs (gemessen an der Original-Fernbedienung; 800 µs nimmt der Lüfter auch).
- Puls (Träger an) = 0, Pause = 1 – wie eine serielle Schnittstelle: Startbit (Puls), 8 Datenbits LSB zuerst,
  2 Stoppbits (Pause). Kein Vorspann, keine Lücke zwischen den Bytes.
- 16 Byte, danach 8 Symbole Pause. Einmal senden genügt.

## Rahmen

```
5A A5 80 7F 40 BF 20 DF 10 CC  ZUSTAND  TEMPO  SOLL_F  FF 23  PRÜF
```

| Byte | Inhalt |
|---|---|
| 0–9 | fest |
| 10 | Bit 0 an, Bit 1 Sonderbit (Automatik bzw. an mit geschlossenem Deckel), Bit 2 Abluft (0 = Zuluft), Bit 3 Deckel offen, Bit 4 Automatik, Bit 5 zweimal piepen |
| 11 | Tempo 10–100 (%, in Zehnern) |
| 12 | Soll in °F 29–99 (auch im Handbetrieb mitschicken); °C → °F abschneiden: `trunc(C × 1,8) + 32` |
| 13–14 | fest `FF 23` |
| 15 | XOR von Byte 10–14 |

Beispiele: Ein, Abluft, 50 %, Deckel offen (78 °F): `… 0D 32 4E FF 23 AD`; Aus: `… 00 0A 4E FF 23 98`.
