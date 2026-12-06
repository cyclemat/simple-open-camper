# Webasto W-Bus

Stand 0.2.28, **Beta, an keiner Heizung getestet.** Protokollwissen aus libwbus (SourceForge, BSD laut Projektseite;
Befehle sicher nur für Thermo Top V) und Moki38/webasto-wbus (MIT), eigene Umsetzung in `src/wbus.cpp`.

## Leitung

- Eindraht-Bus (K-Line), 12 V, 2400 Baud **8E1**. LIN-Transceiver ohne Master-Widerstand.
- Eindraht: jedes gesendete Byte kommt als Echo zurück (wird geprüft und verworfen).
- Aufwecken: TX 50 ms „low“, dann 50 ms „high“ (beim Start und nach drei Fehlversuchen).

## Rahmen

```
<Kopf> <Länge> <Befehl> <Daten …> <Prüfsumme>
```

- Kopf = Absender << 4 | Empfänger: Bedienteil `F`, Heizung `4` → Anfrage `F4`, Antwort `4F`.
- Länge = Anzahl der Bytes danach (Befehl + Daten + Prüfsumme).
- Prüfsumme = XOR aller Bytes davor.
- Antwort: Befehl | 0x80.

## Befehle

| Befehl | Anfrage | Bedeutung |
|---|---|---|
| `10` | `F4 02 10 E6` | Aus |
| `21` | `F4 03 21 <min> XOR` | Standheizen für `<min>` Minuten |
| `22` | `F4 03 22 <min> XOR` | Lüften für `<min>` Minuten |
| `44` | `F4 04 44 <Modus> 00 XOR` | Wachhalten (Modus = 21 bzw. 22), alle 10 s |
| `50` | `F4 03 50 <Index> XOR` | Werte lesen |
| `56` | `F4 03 56 01 XOR` | Fehlerspeicher lesen: Anzahl, dann je Code + Zähler |

## Werte (`50`, Antwort `4F <len> D0 <Index> …`)

- **Index 05 (Sensoren):** Temperatur (Wert − 50 °C), Spannung (2 Byte mV, BE), Flammwächter (1 Byte), Heizleistung
  (2 Byte W), Glühstift-Widerstand (2 Byte mΩ).
- **Index 03 (Status 1):** Bit 0 Brennluftgebläse, 1 Glühstift, 2 Dosierpumpe, 3 Umwälzpumpe, 4 Fahrzeuggebläse,
  5 Düsenstockheizung, 6 Flammwächter.
- **Index 07 (Betriebszustand):** `04` aus, `05`/`06` Brennen Teil-/Volllast, `00`/`02`/`03` Nachlauf, `01`/`0E`
  Abschalten, `07` Förderung, `08`/`13`/`18` Gebläse-Anlauf, `14` Glühstift, `15`/`28`/`29` verriegelt, `1A` Abkühlen,
  `1C` Lüften, `21`/`24`/`26` Start.

## Umsetzung im Panel

- Alle 2 s reihum Index 05, 03, 07; alle 15 s Fehlerspeicher; während des Betriebs alle 10 s `44`.
- Kachel über `heat_ext.h` (`trumaheat:wbus`): Modi Heizen / Lüften, kein Soll. Rot nur bei Zustand „verriegelt“ (der
  Fehlerspeicher enthält auch alte Einträge und wird nur als Text gezeigt).
