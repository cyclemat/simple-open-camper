# Lippert (LCI) OneControl – WLAN-Gateway (TCP)

Stand 0.2.28, **Beta – an keinem Gateway getestet**. Umsetzung: `src/lippert.cpp`.

Quelle (Protokollwissen, Ablauf, Konstanten): [manos/HomeAssistant-Lippert-OneControl-Integration](https://github.com/manos/HomeAssistant-Lippert-OneControl-Integration)
(MIT, Copyright 2026 manos). Eigene Umsetzung in C++.

## Verbindung

- TCP zum Gateway, ab Werk `192.168.1.1:6969` (das Gateway spannt meist ein eigenes WLAN auf).
- Kein Pairing. Zum Mitlesen reicht verbinden und `01 06 80 00` schicken; das Gateway sendet laufend Meldungen.
- Je Schaltbefehl eine neue Verbindung mit Anmeldung (wie in der Vorlage).

## Rahmen

1. Nutzdaten + CRC-8: CRC-8/MAXIM, Polynom 0x8C (gespiegelt), Startwert **0x55**.
2. COBS-Abwandlung: Codebyte = Anzahl folgender Bytes (0–63) + 64 × Anzahl Nullen danach (0–3).
   Entpacken: `count = code & 63`, `zeros = code >> 6`. **Kein** Standard-COBS.
3. Vorn und hinten je `0x00`.

## Meldungen

| Rahmen | Bedeutung |
|---|---|
| `08 02 CC .. .. .. .. .. FF` | Gerät: Busnummer `CC` (wechselt nach Neustart), Funktion `FF` (bleibt) |
| `01 03 CC LL` | Tank `CC`: Füllstand `LL` % |
| `06 03 CC SS` | Relais `CC` (RelayBasicLatchingStatus2): Bit 0 = an |
| `05 03 CC ...` | Generator (Status bzw. Betriebsstunden) – nicht ausgewertet |

## Anmelden und schalten (Lichter, Pumpe, Boiler)

```
01 06 80 00                                   Anmelden
08 00 80 00 1c 88 43 4f af 67 82              Kennung
02 80 40 CC 42 00 04                          Seed anfordern (CC = Busnummer)
← 06 8x .. .. 42 .. .. S0 S1 S2 S3            Seed (Big Endian, Byte 7–10)
06 80 40 CC 43 00 04 K0 K1 K2 K3              Schlüssel = TEA(Seed, 0xB16B00B5), Big Endian
00 80 42 CC 01|00                             ein | aus
```

TEA: 32 Runden, Delta 0x9E3779B9 (Summe startet bei Delta), Schlüssel 0x436F7079 0x72696768 0x74204944 0x53736E63
(„Copyright IDSsnc“); v0 = Seed, v1 = 0xB16B00B5, Ergebnis v0.

## Funktionsnummern

| Nr. | Funktion | im Panel |
|---|---|---|
| 32, 33, 41, 48, 49, 50, 57, 58, 59, 63, 122 | Lichter | Schalter |
| 3 / 4 | Boiler Gas / Elektro | Schalter |
| 5 | Wasserpumpe | Schalter |
| 107 | Tankheizung | Schalter |
| 67 / 68 / 69 | Frisch-/Grau-/Schwarzwasser | Tank % |
| 70, 176 / 71 | Gastank / Generator-Tank | Tank % |
| 95, 105, 88, 109, 89, 90, 96, 97 | Generator, Markise, Stützen, Nivellierung, Dachhaube, Slide-out | **nur Anzeige** |

Bewegende Teile (Markise, Slide-out, Stützen) schaltet das Panel bewusst nicht – ohne Sicht auf das Fahrzeug zu
gefährlich.

## Nicht umgesetzt

- Bluetooth-Variante (Compass-Konsole „LCIRemotec…“, Unity-Gateways): braucht Bonding, Adressanmeldung und
  Sitzungen je Gerät (Quellen: davilaa/ha-lippert-onecontrol-ble, phurth/ha-onecontrol, beide MIT). Später möglich.
- Dimmer, RGB, Klima (HVAC), Generator-Start.
