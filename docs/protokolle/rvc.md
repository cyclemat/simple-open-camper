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
| 1FFF7 | WATERHEATER_STATUS | 0 Instanz, 1 Betriebsart (0 aus, 1 Brenner, 2 Elektro, 3 beides, 4 Auto), 2–3 Soll, 4–5 Wassertemperatur (× 0,03125 °C − 273), 6 Bits 0–1 Thermostat, 2–3 Brenner, 4–5 Heizstab, 6–7 Übertemperatur-Abschaltung, 7 Bits 0–1 Zündfehler, 2–3 Netz fehlt, 4–5 12 V fehlt, 6–7 12 V schwach (2-Bit-Felder: 00 nein, 01 ja, 11 unbekannt) |
| 1FFE2 | THERMOSTAT_STATUS_1 | 0 Instanz (Zone), 1 Bits 0–3 Betriebsart (0 aus, 1 kühlen, 2 heizen, 3 auto, 4 lüften, 5 Zusatzheizung), 4–5 Lüfter (0 auto, 1 dauernd), 6–7 Zeitplan, 2 Lüfter × 0,5 %, 3–4 Heiz-Soll, 5–6 Kühl-Soll |
| 1FFE4 | FURNACE_STATUS | 0 Instanz, 1 Bits 0–1 Betriebsart (0 auto, 1 manuell), 2–7 Wärmequelle (3F = unbekannt), 2 Gebläse × 0,5 % |
| 1FE97 | CIRCULATION_PUMP_STATUS | 0 Instanz, 1 Bits 0–3 (0 aus, 1 an, 5 Test), 2 Bits 0–1 Überstrom, 2–3 Unterstrom, 4–5 Temperatur |
| 1FECA | DM_RV | 0 Bits 0–1 Betrieb, 2–3 Modus, 4–5 gelbe Lampe (Warnung), 6–7 rote Lampe (Störung), 1 DSA (Geräteart, z. B. 101 Warmwasser), 2–5 Fehlercode (FF = keiner) – angezeigt roh |

Heizung/Warmwasser/Pumpe/Diagnose seit 0.2.67 (Beta): Belegung nach dem WomoNET-Wiki „Timberline 1.0“ (Hydronik-
Heizung, Quelladresse 0x65); dort ebenfalls genannt, aber ohne Belegung: THERMOSTAT_STATUS_2 (1FEFA), herstellereigene
Diagnose 1EF65. An keinem Gerät geprüft. Punkte: Warmwasser analog 101.. / Eingang 1.., Thermostat analog 121..,
Heizung analog 161.., Umwälzpumpe Eingang 41.., Diagnose Eingang = DSA.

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

Klimaanlage/Thermostat-Befehle, Wechselrichter/Ladegerät, Generator, Markise/Slide-out. Befehle an Warmwasser
(WATERHEATER_COMMAND 1FFF6), Thermostat (THERMOSTAT_COMMAND_1 1FEF9), Heizung (FURNACE_COMMAND 1FFE3) und Umwälzpumpe
(CIRCULATION_PUMP_COMMAND 1FE96) – nur der Name ist bekannt, die Belegung nicht gesichert; das Panel sendet sie nicht.
