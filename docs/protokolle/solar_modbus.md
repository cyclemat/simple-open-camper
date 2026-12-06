# Solar-Laderegler und Wechselrichter per RS485/Modbus (EPEVER, SRNE)

Stand 0.2.28, **Beta – an keinem Gerät getestet**. Umsetzung: `src/rs485.cpp` (Modus 4 „Solar/Wechselrichter“).
`Rs485Cfg.opt`: Bit 0–1 Gerät (0 Tracer, 1 iPower, 2 SRNE), Bit 2 Schalten erlaubt, Bit 3–7 Modbus-Adresse (0 = 1).
Abfrage alle 2 s. Werte als `rs485:` Punkte analog101–117, temp101–103, input101, switch244.

## EPEVER Tracer (MPPT) – öffentliche EPEVER-Protokollbeschreibung

115200 Baud 8N1, Funktion 04 (Eingangsregister), Werte /100, 32 Bit = unteres Wort zuerst.

| Register | Wert |
|---|---|
| 0x3100 / 0x3101 / 0x3102–03 | PV V / A / W |
| 0x3104 / 0x3105 / 0x3106–07 | Batterie V / Lade-A / Lade-W |
| 0x310C / 0x310D / 0x310E–0F | Last V / A / W |
| 0x3110 / 0x3111 | Batterie °C / Regler °C (mit Vorzeichen) |
| 0x311A | Ladestand % |
| 0x3201 | Status, Bit 2–3 Ladephase: 0 keine, 1 Erhaltung, 2 Haupt, 3 Ausgleich |
| 0x330C–0D | Ertrag heute kWh /100 |
| Spule 0x0002 | Last ein/aus (Funktion 01 lesen, 05 schreiben) |

## EPEVER iPower (Wechselrichter) – Protokollwissen fl4p/epever-ipower (MIT)

115200 Baud, Funktion 04, Werte /100.

| Register | Wert |
|---|---|
| 0x3108 / 0x3109 / 0x310A–0B | Batterie V / A / W |
| 0x310C / 0x310D / 0x310E–0F | AC-Ausgang V / A / W |
| 0x3111 / 0x3112 | Gerät °C / Kühlkörper °C |
| 0x3202 | Status: Bit 0 läuft, Bit 1 Störung, Bit 12–13 Last, 14–15 Eingang |
| Spule 0x11 / 0x0F | Fernbedienung an / Ausgang ein-aus |

Adresse im Quellprojekt 3 (am Gerät einstellbar).

## SRNE / SunGoldPower / PowMr (Wechselrichter-Lader)

9600 Baud, Funktion 03 (Halteregister). Register laut SRNE-Modbus-Beschreibung, **nicht gegengeprüft**:

| Register | Wert |
|---|---|
| 0x0100 | Ladestand % |
| 0x0101 / 0x0102 | Batterie V /10, A /10 (mit Vorzeichen) |
| 0x0107 / 0x0108 / 0x0109 | PV V /10, A /10, W |
| 0x0210 | Zustand: 0 Startverzögerung, 1 Wartet, 2 Startet, 3 Sanftanlauf, 4 Netz, 5 Wechselrichter, 6/7 Umschalten, 8 Batterie aktivieren, 9 Aus, 10 Störung |
| 0x0213 | Netzspannung /10 |
| 0x0216 / 0x0218 | Ausgang V /10, Hz /100 |
| 0x021B / 0x021F | Last W, Last % |

Kein Schalten. Hinweis: gongloo/SunGoldPowerLFP-ESPHome (Apache-2.0) beschreibt für eine andere SunGoldPower-Reihe ein
ASCII-Protokoll („Q1\r“, 2400 Baud, wie USV) – das ist hier nicht eingebaut.
