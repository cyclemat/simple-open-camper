# Thetford-Kühlschrank am CI-Bus (N3000/N4000, T2000)

Stand 0.2.28, **Beta – an keinem Kühlschrank getestet, nur lesen**. Umsetzung: `src/thetford.cpp`
(über die Kabel-Schnittstelle `lin_heat`, Gerät 6).

Quelle: nur Protokollwissen aus [skrebber/thetford](https://github.com/skrebber/thetford) (GPL-2.0, Code ursprünglich
aus horchi/linux-homectld). **Kein Code übernommen**, eigene Umsetzung.

## Bus

- CI-Bus = LIN, **19200 Baud**. Die Vorlage war selbst Master (USB-LIN-Adapter).
- Wecken: Kopf mit ID 0x00 ohne Daten, danach 200 ms Pause.
- Abfrage: Kopf ID **0x0C** (PID 0x4C) etwa alle 5 s, der Kühlschrank antwortet mit 8 Byte.
- Prüfsumme in der Quelle nicht angegeben – das Panel nimmt klassische und erweiterte an.

## Status (ID 0x0C)

| Byte | Inhalt |
|---|---|
| 0 | Betriebsart: 01 Auto, 02 aus, 03 Gas, 05 12 V, 07 230 V, 04/06 Störung; +0x08 = Nacht (T2090: 08 = aus) |
| 1 | Kühlstufe 0–4 (= 1–5); T2000: oberes Halbbyte Gefrierfach, unteres Kühlteil |
| 2 | Bit 0x40 = D+ liegt an |
| 3 | Fehler: 0 keiner, 3 Gas, 4 12-V-Heizung, 6 12 V, 7 D+, 8 230-V-Heizung, 9 Steuerung, 10 230 V, 11 keine Energiequelle, 13 Temperaturfühler, 23 unbekannt |
| 4 | Netzspannung in V |
| 5 | Bordspannung × 0,1 V |
| 6–7 | 00 |

Die Bedeutung von Bit 0x08 ist in der Quelle widersprüchlich (README „Nacht“, Code „Auto“).

## Befehle (ID 0x0B) – nicht eingebaut

Laut README immer 8 Byte, Byte 0 wie oben (01 Auto, 02 aus, 03 Gas, 05 12 V, 07 230 V, +08 Nacht). Byte 1–7 sind
nicht beschrieben und vom Autor nie gesendet worden – deshalb schreibt das Panel nicht. Erst mit einem Mitschnitt
des Bordpanels möglich (siehe geplanter Bus-Lauscher).

## Im Panel

Punkte „Thetford“: input1 Kühlschrank (Text: Energie, Nacht, Störung), input2 Störung, input3 D+, analog1 Kühlstufe,
analog2 Gefrierfach-Stufe (nur T2000), analog3 Netzspannung, analog4 Bordspannung.
Fragt ein anderes Gerät 0x0C ab, hört das Panel nur mit (15 s nach der letzten fremden Abfrage fragt es selbst).
