# ⚡ Anker SOLIX

**Einstellungen → [Power Stations](Power-Stations)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Dauerverbindung

## Erkennung

- **C300, C800, C1000, C1000 Gen 2, F2600, F3800** – Name „…SOLIX C1000…“ bzw. Herstellerdaten `0xFFFF` mit Produkttyp.

## Einrichten

- Suchen, antippen. Beim ersten Anmelden kann die Power Station verlangen, dass man **eine Taste am Gerät drückt**.

## Angezeigte Werte

- Ladestand, Leistung rein/raus, Restzeit; **AC- und DC-Ausgang schaltbar**.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Pakete `FF 09 <Länge 2 LE> <Muster 3> <Befehl 2> <Nutzdaten> <XOR-Prüfsumme>`; Befehl Bit 15 Bruchstück, Bit 14 verschlüsselt.
- Anmeldung mit P-256-Schlüsseltausch, danach AES (je nach Firmware CBC oder GCM – wird die eine abgelehnt, nimmt das Panel die andere).

## Quellen

- [flip-dots/SolixBLE](https://github.com/flip-dots/SolixBLE) (MIT)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Power Stations](Power-Stations)
