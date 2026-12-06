# ⚡ EcoFlow

**Einstellungen → [Power Stations](Power-Stations)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Dauerverbindung mit Anmeldung

## Erkennung

- **Delta 2, River 2, River 3, Delta 3** – Herstellerdaten `0xB5B5` mit Seriennummer.

## Einrichten

- Voraussetzung: die **EcoFlow-Benutzer-ID** (das Konto, an das die Power Station in der EcoFlow-App gebunden ist) – im Editor per Anmeldung abrufbar. Das Passwort wird dabei nicht gespeichert.

## Angezeigte Werte

- Ladestand, Leistung rein/raus, Restzeit; **AC- und 12-V-Ausgang schaltbar**.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Rahmen `5A 5A <Typ> 01 <Länge LE> <Daten> <CRC16>`; Schlüsseltausch secp160r1, Sitzungsschlüssel aus MD5, AES-128-CBC.
- Anmeldung mit MD5(Benutzer-ID + Seriennummer). Werte: Delta 2/River 2 feste Strukturen, River 3/Delta 3 Protobuf.

## Quellen

- [rabits/ha-ef-ble](https://github.com/rabits/ha-ef-ble) (Apache-2.0, Schlüsseltabelle übernommen / key table included)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Power Stations](Power-Stations)
