# ArSilicii – TTK-Bus (Elektroblock ↔ Bedienteil)

Stand 0.2.61, **Beta, an keinem Fahrzeug getestet.** Protokollwissen aus
[pkoevesdi/ars2mqtt](https://github.com/pkoevesdi/ars2mqtt) (Mitschnitt an einem CP5L24 im Giottiline W63; **ohne
Lizenz – nur Wissen übernommen**), eigene Umsetzung in `src/rs485.cpp` (Modus `RS485_M_ARS`). Ob andere ArSilicii-Blöcke
(z. B. „S-TTK“) genauso reden, ist nicht geprüft – dafür gibt es den Mitschnitt `ars assistent` / `ars mitschnitt [roh]`
(`src/ars_sniff.cpp`: Rahmen = Schub, der mit einer gültigen LIN-Kennung beginnt, bzw. bekannte Länge; je erstem Byte
nur Änderungen) und im Befehl `rs485` die letzten 32 Rohbytes.

## Leitung

- Ein Draht, Pegel wie LIN (im Bedienteil ein TJA2020). Am Panel: LIN-Modul (TJA1021/TJA1027) an einer seriellen
  Schnittstelle des RS485-Anschlusses.
- 19 200 Baud, niedrigstes Bit zuerst. **Kennungen in 8O1, Daten in 8E1.** Kein LIN-Break, kein Sync-Feld.
- Bus-Stecker 4-polig: ein Paar Versorgung kleiner Lasten, ein Paar Daten (welche Ader: messen, ~12 V in Ruhe).

## Ablauf

- Master = Bedienteil, Slave = Elektroblock.
- Alle ~8,2 ms eine Kennung, immer in dieser Folge: `55 78 49 BA 55 A6 8B 64` (erfüllen die LIN-Paritätsregel:
  Bit 6 = b0⊕b1⊕b2⊕b4, Bit 7 = ¬(b1⊕b3⊕b4⊕b5)).
- Nur nach `78` sendet der Master zwei gleiche Befehlsbytes (8E1).
- Nach `78 c c` und nach `BA` antwortet der Elektroblock mit 5 Byte (8E1); Byte 5 = XOR der Bytes 1–4.
- Die übrigen Kennungen (`49`, `55`, `A6`, `8B`, `64`) bekommen keine Antwort; Bedeutung unbekannt.

## Befehlsbyte (nach `78`, zweimal)

| Bit | Bedeutung |
|---:|---|
| 0 | Wasserpumpe (1 = an) |
| 1 | Licht (1 = an) |
| 2 | Außenlicht (1 = an) |
| 3–6 | bisher immer 0 |
| 7 | Füllstandsabfrage: **0 = aktiv**, 1 = inaktiv |

Die Bits sind **Zustände**, keine Umschaltbefehle. Die Spannungsabfrage am Bedienteil geht nicht über den Bus.

## Antwort auf `78` – Spannungen

| Byte | Bedeutung |
|---:|---|
| 0 | bisher 0 |
| 1 | Aufbaubatterie in 0,1 V |
| 2 | bisher 0 |
| 3 | Starterbatterie in 0,1 V |
| 4 | XOR |

## Antwort auf `BA` – Zustände (1 = aktiv)

| Byte | Bits |
|---:|---|
| 0 | 0 Pumpe, 1 Licht, 2 Außenlicht (Rückmeldung der Relais) |
| 1 | 1–3 Frischwasser S1 niedrig/mittel/voll, 5–7 Grauwasser S2 niedrig/mittel/voll (0 und 4 bisher immer 1) |
| 2 | 1 Sicherung draußen, 5 Landstrom, 6 Frischwasser S1 Überlauf |
| 3 | 1–3 Grauwasser S3 niedrig/mittel/voll (0 bisher immer 1) |
| 4 | XOR |

## Umsetzung im Panel

- Lesen durchgehend in 8E1 – Kennungen (8O1) kommen mit Paritätsfehler, bleiben aber im Puffer (das Paritäts-
  Ereignis ist abgeschaltet). Ein Rahmen gilt, wenn die XOR-Summe stimmt **und** danach wieder eine bekannte Kennung
  folgt. Ein Datenbyte kann zufällig wie eine Kennung aussehen (12,0 V = `78`), deshalb wird der Strom der Reihe nach
  zerlegt und nicht nach einzelnen Bytes gesucht.
- **Mithören** (ab Werk): sendet nie. Licht/Pumpe nur als Anzeige.
- **Bedienteil ersetzen** (Option, nur eingebauter UART wegen der Paritätsumschaltung): Ist der Bus 1,5 s still, wird
  das Panel Master und sendet die Folge selbst (Kennung 8O1, dann `uart_set_parity` auf 8E1 für die Befehlsbytes).
  Erst wenn eine `BA`-Antwort den Zustand der Relais gemeldet hat, gehen Befehle raus – der Wunschzustand startet beim
  gemeldeten Zustand (nie blind ausschalten). Alle 30 s 60 ms Sendepause: kommen dabei fremde Bytes, ist ein Bedienteil
  am Bus und das Panel hört nur noch mit. Füllstand: beim Start und alle 5 min für 5 s Bit 7 = 0.
- Tankstände nur übernehmen, während eine Abfrage läuft (Bit 7 = 0) oder eine Sonde etwas meldet – sonst bleibt der
  letzte Stand stehen. Stufen: niedrig 33 %, mittel 67 %, voll 100 %.
- Punkte von „RS485“: `tank21` Frischwasser, `tank22` Grauwasser, `tank23` Grauwasser 2 (erst, wenn S3 etwas gemeldet
  hat), `analog21`/`analog22` Aufbau-/Starterbatterie, `input21` Landstrom, `input22` Sicherung außen, `input23`
  Frischwasser Überlauf, `switch245` Licht, `switch246` Außenlicht, `switch247` Wasserpumpe.
