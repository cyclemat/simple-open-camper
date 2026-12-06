# Engel MT35/MT45 – Bluetooth LE

Stand 0.2.28, **Beta, an keiner Box getestet.** Protokollwissen aus
[IamSierraCharlie/ha-engel-fridge](https://github.com/IamSierraCharlie/ha-engel-fridge) (MIT, dort am MT45F geprüft),
eigene Umsetzung in `src/bms.cpp` (Modell `BMS_ENGEL` = 41).

## Verbindung

- Werbepaket mit Dienst `0x1000` (00001000-0000-1000-8000-00805f9b34fb). Keine Kopplung, kein Anmelden.
- Notify `0x1002`: Statusrahmen, von selbst alle paar Sekunden. Schreiben `0x1001` ohne Bestätigung.

## Rahmen

ASCII-Hex-Text: 50 Zeichen (= 25 Byte) + CR LF, ohne Prüfsumme. Byte 0 = `50`, Byte 24 = `FF`.

| Byte | Inhalt |
|---|---|
| 0 | `50` Kopf |
| 1 | Bit 0 Kompressor läuft, Bit 1 Tür offen, Bit 2 Einheit °C |
| 2–3 | Ist °F |
| 4–5 | Ist °C (im Panel mit Vorzeichen gelesen – in der Vorlage ungeklärt) |
| 6–7 | Spannung ÷ 10 V |
| 8 | 0 = 12 V, 1 = 230 V |
| 9 | Soll °F |
| 11 | Soll °C (int8) |
| 13 | Akkuschutz 0–2 |
| 14–15 | Helligkeit 0–3 |
| 16–23 | unbekannt |
| 24 | `FF` Ende |

## Befehl

Ganzer Rahmen als ASCII-Hex, in Stücken zu 20 Zeichen (50 ms Abstand):

```
501C002300010096 01 <Soll °F> 00 <Soll °C> 00 <Akkuschutz> 00 <Helligkeit> 009BAD1B00ECFFE4FF \r\n
```

Akkuschutz und Helligkeit übernimmt das Panel aus dem letzten Statusrahmen. Ein/Aus gibt es nicht.
