# ⚡ Renogy

**Einstellungen → [Power Stations](Power-Stations)** · Stand: *Renogy 500 getestet (2026-12-08), PEX Beta* · seit 0.2.33 · Anbindung: Bluetooth, Verbindung

## Erkennung

- **Renogy 500 („Phoenix“)** am BT-1/BT-2-Modul „BT-TH-…“: erkannt am Modellnamen „RPS…“ (z. B. RPS5080AA-PCS-G1).
  Schon als Laderegler eingerichtete Geräte stellen sich beim nächsten Abruf selbst um.
- **Renogy PEX** mit eigenem Bluetooth: „RNGRPS…“ *(Beta, an keinem Gerät getestet)*.

## Einrichten

- **Renogy-App vorher schließen**, im Editor Reiter **Bluetooth-Suche** → „Suchen“, Gerät antippen – keine PIN.

## Angezeigte Werte

- Ladestand, Eingang und Ausgang gesamt, AC-, Solar- und USB-C-Eingang, AC-, 12-V- und USB-Ausgang, Restzeit,
  Temperatur.
- **AC, 12 V (DC) und USB schaltbar** – am Panel (Kachel lange drücken), in der Weboberfläche und vom Satelliten.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Modbus über `FFD1`/`FFF1` wie die anderen Renogy-Geräte, Adresse `0xFF`.
- Phoenix: `0x0100` ×33, Ladestand aus Rest-/Vollkapazität (`0x0102`/`0x0101`). PEX: `0x0104` ×33, Ladestand `0x0122`.
- Ausgänge im Wort `0xE006`, je ein Halbbyte für USB, 12 V, Wireless, AC (2 = an, 1 = aus); geschaltet wird wie in
  der App: Wort lesen, Halbbyte ändern, zurückschreiben.
- Feldbelegung aus der Renogy-App (eigene Umsetzung).

## Quellen

- [Renogy (Akkus, Laderegler)](Akku-Renogy)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Power Stations](Power-Stations)
