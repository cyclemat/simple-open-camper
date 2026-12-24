# ♨️ Alde

**Einstellungen → Gas/Heizung → [Heizung](Heizung)** · Stand: *Beta* · Anbindung: Kabel am LIN-Bus

- LIN-Leitung an die **gelbe RJ12-Buchse** (Pin 4, Masse Pin 2). In der Weboberfläche unter **Gas/Heizung → Heizung
  am LIN-Bus** „Alde Compact“ wählen, Modell, Schnittstelle und Pins eintragen *(Beta)*.
  Das Panel ist hier LIN-Master (1-kΩ-Widerstand nötig) – siehe [Verkabelung](#verkabelung).
- Das Panel fragt den Kessel alle 500 ms ab und sendet nur bei Änderungen – Einstellungen am Alde-Bedienteil
  bleiben gültig.
- Compact 3020 HE: nach bisherigem Stand lässt sich nur lesen, nicht steuern – nicht unterstützt.
- **Alde hinter einem Truma iNet X** oder in einem **Hobby** mit HobbyConnect-Box/LSG *(seit 0.2.28, Beta)*: ohne
  Kabel zur Alde – siehe [Truma iNet X](Truma-iNet-X) bzw. [Hobby](Fahrzeug-Hobby).

## Verkabelung

![Anschlussplan Alde am LIN-Bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_alde.svg)

![RJ12-Belegung Alde, gelbe Buchse](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/rj12_alde.svg)

**Grundregeln**

- Die Pins des ESP32 vertragen nur **3,3 V**. Den Bus nie direkt anschließen: LIN (12 V) nur über einen
  **LIN-Transceiver**, CI-BUS (RS232, ±12 V) nur über einen **RS232-TTL-Wandler**.
- **Masse (GND)** von Panel, Wandler und Fahrzeug verbinden.
- **RX** des Panels an den **Ausgang** des Wandlers, **TX** des Panels an dessen **Eingang**. Kommt nichts an:
  RX und TX tauschen.
- Jedes Gerät braucht eine **eigene serielle Schnittstelle** (UART). UART0 ist für Log/USB reserviert.

| Gerät | Bus und Stecker | Wandler | Baud | Master | Einstellen |
|---|---|---|---|---|---|
| Alde 3020/3030 | LIN, **gelbe** RJ12-Buchse: **Pin 4 = LIN, Pin 2 = Masse** | LIN-Transceiver + Master-Widerstand | 19200 | **Panel** | Weboberfläche: **Gas/Heizung** |

**LIN-Transceiver** (TJA1020/TJA1021, fertiges Modul [bei Amazon](https://link.amazon/B0iOdFabL); MCP2025 sinngemäß):

| Transceiver | Anschluss |
|---|---|
| VBAT / VS | +12 V Bordnetz (über eine Sicherung) |
| GND | Fahrzeugmasse **und** GND des Panels |
| LIN | LIN-Leitung (Pin siehe Tabelle oben) |
| RXD | RX-Pin des Panels – offener Ausgang: Pull-up 4,7 kΩ nach 3,3 V (auf fertigen Modulen meist schon drauf) |
| TXD | TX-Pin des Panels |
| SLP / NSLP (MCP2025: CS) | an 3,3 V – oder an einen GPIO und diesen in der Weboberfläche als **Freigabe-Pin (SLP/EN)** eintragen (das Panel setzt ihn auf High) |

- **Alde:** Das Panel ist LIN-Master. Dafür gehört ein **1-kΩ-Widerstand mit Diode** (z. B. 1N4148, Anode an +12 V)
  von +12 V an die LIN-Leitung – viele Module haben dafür eine Brücke „Master“.
- Alde 3030 (optional): Der interne rote Bus (Glykol-/Warmwassertemperatur) lässt sich mit einem zweiten Transceiver
  nur mithören (Weboberfläche: **Roter Bus: Schnittstelle / RX-Pin**).

Freie Pins und Buchsen je Panel: [Kabelanschlüsse → Pins je Panel](Kabelanschluesse).

---

← Zurück zu [Heizung](Heizung)
