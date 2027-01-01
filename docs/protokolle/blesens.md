# Weitere Bluetooth-Geräte (`src/blesens.cpp`)

Stand 0.2.28, **alles Beta – an keinem Gerät getestet**. Eigene Umsetzung; Protokollwissen aus den genannten
Projekten (Lizenzen in Klammern). Werte als Satellit „BT-Geräte“ (`satio:BT-Geräte/<punkt>`), je Gerät Platz s
(0–7): temp(s+1), analog(1+8s …).

## Govee (Werbepakete) – Bluetooth-Devices/govee-ble (Apache-2.0, Parser MIT aus Ernst79/bleparser)

Nutzdaten = Herstellerdaten nach der 2-Byte-ID.

| Modell | Merkmal | Aufbau |
|---|---|---|
| H5072, H5075 | ID 0xEC88, 6 Byte | Byte 1–3 gepackt: v = 24 Bit, Bit 23 = minus; °C = int(v/1000)/10, % = (v mod 1000)/10; Byte 4 Batterie (Bit 7 = Fehler) |
| H5074 | ID 0xEC88, 7 Byte | Byte 1–2 int16 LE °C/100, 3–4 uint16 % /100, 5 Batterie |
| H5051/H5052/H5071 | ID 0xEC88, 9 Byte | wie H5074 |
| H5179 | ID 0x8801, 9 Byte | ab Byte 4 wie H5074 |
| H5101/H5102/H5177 … | Name „GVH5…“, 6/8 Byte | gepackt ab Byte 2 |

H5074/H5179 senden die Werte nur in der Scan-Antwort → aktiver Scan, sobald ein Govee eingerichtet ist.

## Inkbird (Werbepakete) – Bluetooth-Devices/inkbird-ble (MIT)

Name `sps` (IBS-TH), `tps` (IBS-TH2), `ith-11-b`/`ith-13-b`/`ith-21-b`, `ibs-p02b`. Puffer = komplette
Herstellerdaten (die „ID“ ist schon der Wert):
- 9 Byte: 0–1 int16 LE °C/100, 2–3 uint16 % /100 (0/FFFF = kein Fühler), 7 Batterie %.
- 18 Byte: 6–7 int16 LE °C/10, 8–9 uint16 % /10, 10 Batterie %.

## Xiaomi MiBeacon (Dienstdaten 0xFE95) – Bluetooth-Devices/xiaomi-ble (Apache-2.0, Parser MIT)

Rahmensteuerung LE: Bit 3 verschlüsselt, 4 MAC dabei, 5 Fähigkeiten, 6 Objekte, 7 Mesh (verworfen), 12–15 Version.
Byte 2–3 Gerätetyp, 4 Paketzähler, ab 5: MAC (6, umgedreht), Fähigkeit (1, +1 bei Bit 5), dann Objekte.
Verschlüsselt (v4/v5): AES-CCM, Bindkey 16 Byte, Nonce = MAC umgedreht (6) + Byte 2–4 (3) + Byte n-7…n-5 (3),
AAD = 0x11, Tag 4 Byte (letzte 4), Daten = ab Objekt-Anfang bis n-7. v2/v3 (alte Verschlüsselung) nicht unterstützt.
Objekte (Typ LE16, Länge, Wert): 1004 °C int16/10, 1006 % uint16/10, 100A Batterie %, 100D °C+%, 4C01/4801 °C float,
4C02/4802 % uint8, 4C03/4803 Batterie %. Geräte mit pvvx/ATC-Firmware laufen schon über BTHome.

## BM2 Batteriewächter (Werbepaket) – andystewart999/bmx-ble, Siftah/ha-bm2-battery-monitor (MIT)

Herstellerdaten mit 14 Byte Nutzdaten: ID (LE) + Nutzdaten = 16 Byte → AES-128-CBC entschlüsseln, IV 0,
Schlüssel `6c 65 61 67 65 6e 64 ff fe 31 38 38 32 34 36 36`. Spannung = Byte 6–7 BE / 100, Ladestand = Byte 8.
Plausibel nur 6–20 V und 0–100 %. Erkennung bei der Suche am Namen („Battery Monitor“/„BM2“).
**BM6** nutzt einen anderen Schlüssel und eine Abfrage – nicht abgedeckt.

## Junctek KG-F / KH-F (Verbindung) – luizbonecao/ha-junctek-ble (MIT)

Name „BTG…“ (Modul BTG166). Dienst FFE0, Notify FFE1, nichts schreiben. Rahmen `BB … EE`, Felder als BCD-Ziffern,
abgeschlossen von einem Kennbyte (oberes Halbbyte ≥ A):
C0 Spannung /100 V, C1 Strom /100 A (ohne Vorzeichen), D1 Richtung (1 = laden), D2 Rest /1000 Ah, D6 Restzeit min,
D8 Leistung /100 W, D9 Temperatur − 100 °C. Ladestand kennt der Shunt nicht (nur Restkapazität).
KH-F im Quellprojekt ungetestet; KM-F hat kein Bluetooth (WLAN).

## LevelMate Pro (Verbindung, nur lesen) – timsys512/home-assistant-levelmate (MIT)

Nivellier-Sensor (LogicBlue), kein Gas-Füllstand. Dienst AA10, Notify AA13 seitlich, AA14 vorn/hinten (int16 LE
× 0,25 Zoll → cm), AA20 Temperatur (float LE °C). Einstellungen (Länge/Breite/Einbaulage, Schreib-Passwort aus Name
und Uhrzeit) schreibt das Panel nicht.

## Xantrex Freedom X / XC (Verbindung) – sators/ha-xantrex-freedom-x, jameskorzekwa/ha-xantrex-freedom (MIT)

Name „ID“ + Seriennummer, Dienst 0x1910 (die Kennungen 2A01…2A0E nur innerhalb dieses Dienstes auflösen). Keine
Kopplung. Alle 3 s lesen:
- 2A03 (20 Byte, uint16 LE): 0 AC-Eingang V/10, 2 Hz/10, 4 AC-Ausgang V/10, 6 Hz/10, 8 VA, 10 Last W, 12 Last %,
  14 Bus V, 16 Batterie V/100, 18 Ladestrom A.
- 2A04: 0 Ladestand % (vorläufig), 4 AC-Eingang A/10, 8 Entladestrom, 12 Ladephase (0 aus, 1 CC, 2 CV, 3 Erhaltung,
  4 Ausgleich, 5 Pause), 15 Warnungen uint32, 19 Betriebsart (P/S/L/B/F/H).
- 2A0E Einstellungen: Byte 15 Wechselrichter an. **Schalten:** Block lesen, Byte 15 = 1/0, ganzen Block zurückschreiben
  (laut jameskorzekwa an einem Freedom X 2000 geprüft).

## WitMotion WT901BLECL / BWT901BLECL5.0 / WT9011DCL (Verbindung, nur lesen) – WitMotion-Protokollbeschreibung

- Erkennung am Namen: beginnt mit `WT901BLE` (`WT901BLE67` = WT9011DCL, `WT901BLE68` = WT901BLECL/BWT901BLECL5.0).
- Dienst `FFE5`, Benachrichtigung auf `FFE4`. Der Sensor sendet von selbst (ab Werk 10 Hz), das Panel schreibt nichts.
- Paket 20 Byte `55 61`, danach int16 Little Endian: Beschleunigung x/y/z (/32768·16 g), Drehrate x/y/z
  (/32768·2000 °/s), Winkel Roll/Pitch/Yaw (/32768·180 °). Keine Prüfsumme; Pakete können geteilt oder gebündelt
  ankommen → puffern und an `55 61` ausrichten. `55 71` = Antwort auf Registerabfragen (wird übersprungen).
- Die Wasserwaage nutzt die Beschleunigung (wie beim Ruuvi, jede Einbaulage), die Punkte zeigen Roll/Pitch in Grad.
  Werte außerhalb 0,5–1,5 g (Stoß) werden verworfen, die Beschleunigung wird leicht geglättet.
- Nicht benutzt: Registerabfragen (`FF AA 27 …` auf `FFE9`, z. B. Akku 0x64) und Einstellbefehle.

## Verbindungen

Junctek und LevelMate brauchen eine Dauerverbindung; das Panel hält davon höchstens eine (die erste in der Liste).
