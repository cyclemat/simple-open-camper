# „BT-Battery“ – PowerBoozt und Wattstunde Nova (Kurzfassung)

Grundlage: [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (`pwrboozt_bms`, `ws_nova_bms`, Apache-2.0), nur
Protokollwissen. Eigene Umsetzung in `src/bms_btbat.h` und `src/bms.cpp` (`BMS_BTBAT`, Schalter `BMS_BTBAT_ON`), Probe am PC:
`tools/test_btbat.cpp`. **PowerBoozt an einem 200-Ah-Akku getestet, Nova Beta (nur mit aufgezeichnetem Rahmen).** Nur lesen.

## Erkennung

- Name beginnt mit `BT-Battery` (oft mit Leerzeichen aufgefüllt) und Dienst `FFF0`.
- Nova meldet sich auch mit anderem Namen (z. B. `Power-1`) – dann von Hand zuordnen.

## Verbindung

- Dienst `FFF0`, Antworten per Notify auf `FFF1`. Keine Kopplung.
- Anfragen an `FFF1` bei MAC `10:23:81` und `60:6E:41` (Nova; auch der getestete PowerBoozt mit 200 Ah hat `10:23:81`),
  sonst an `FFF2`. Bleibt die Antwort aus, probiert das Panel die andere.

## Rahmen

```
Anfrage:  :015150000EFE~
Antwort:  :<Hex-Text>~      davor evtl. "AT\r\n" des Funkmoduls, dazwischen evtl. Nullbytes
```

Der Hex-Text ergibt Bytes; alle sind mit Byte 3 XOR-verknüpft (PowerBoozt: 0, also Klartext). Die Prüfsumme stimmt bei Nova
nicht und wird nicht geprüft, dafür die Werte auf Plausibilität.

| Byte | Länge | Wert |
|---|---|---|
| 0 | 2 | `01 54` |
| 3 | 1 | Schlüssel |
| 12 | 16 × 2 | Zellspannungen in mV (0 = nicht vorhanden) |
| 44 | 2 | Zustand: `F000` Ruhe, `F001` laden, `F002` entladen; Bits 2–11 Schutzabschaltungen |
| 48 | 4 × 1 | Temperaturen, −40 °C (0 = kein Fühler) |
| 54 | 4 | Strom in mA, Bit 31 = entladen |
| 62 | 2 | Spannung in mV |
| 67 | 2 | Zyklen |
| 69 | 1 | Ladezustand in % |
| 70 | 4 | Nennkapazität in mAh |
