# RV-C (Recreational Vehicle CAN)

Stand 0.2.28, **Beta – an keinem Fahrzeug getestet**. Umsetzung: `src/rvc.cpp` (über `src/can.cpp`).

Quelle: die öffentliche RV-C-Spezifikation der RVIA (rv-c.com). Eigene Umsetzung, kein fremder Code.

## Bus

- CAN 2.0B, 29-Bit-Kennungen, **250 kbit/s**.
- Kennung: Priorität (Bit 26–28) | DGN (Bit 8–24, 17 Bit) | Quelladresse (Bit 0–7). `DGN = (id >> 8) & 0x1FFFF`.
- Daten Little Endian; 0xFF / 0xFFFF = „nicht verfügbar“.

## Ausgewertet

| DGN | Name | Bytes |
|---|---|---|
| 1FFFD | DC_SOURCE_STATUS_1 | 0 Instanz, 2–3 Spannung × 0,05 V, 4–7 Strom × 0,001 A − 2 000 000 A |
| 1FFFC | DC_SOURCE_STATUS_2 | 0 Instanz, 2–3 Temperatur × 0,03125 °C − 273, 4 Ladestand × 0,5 % |
| 1FFB7 | TANK_STATUS | 0 Instanz (0 frisch, 1 schwarz, 2 grau, 3 Gas, 16–19 zweite Tanks), 1 relativer Stand, 2 Auflösung → % = Stand / Auflösung |
| 1FF9C | THERMOSTAT_AMBIENT_STATUS | 0 Instanz, 1–2 Temperatur × 0,03125 °C − 273 |
| 1FEDA | DC_DIMMER_STATUS_3 | 0 Instanz, 1 Gruppe, 2 Helligkeit × 0,5 % (0–200) |

## Gesendet (nur wenn „Lichter schalten“ an ist)

`DC_DIMMER_COMMAND_2` (DGN 1FEDB), Priorität 6, Kennung `0x19FEDB<SA>`:

| Byte | Inhalt |
|---|---|
| 0 | Instanz |
| 1 | Gruppe `FF` |
| 2 | Soll-Helligkeit × 0,5 % (0 = aus, 200 = 100 %) |
| 3 | Befehl `00` = Helligkeit setzen |
| 4 | Dauer `FF` |
| 5 | Verriegelung `00` |
| 6–7 | `FF FF` |

Eigene Quelladresse ab Werk `0xF9` (einstellbar 1–253). Keine Adressbeanspruchung (Address Claim) – bei Konflikt
eine freie Adresse wählen.

## Nicht umgesetzt

Klimaanlage/Thermostat-Befehle, Wechselrichter/Ladegerät, Generator, Markise/Slide-out, Wasserheizung, Pumpen.
