# 🚐 RV-C (Wohnmobil-CAN)

**Einstellungen → RS485 / CAN → CAN-Bus** · Stand: *Beta, an keinem Fahrzeug getestet* · Anbindung: CAN-Bus
(250 kbit/s) · seit 0.2.28

**RV-C** ist der offene CAN-Standard für Wohnmobile (vor allem in Nordamerika, z. B. Spyder, Firefly, viele
Ladegeräte und Batteriewächter). Das Panel liest am CAN-Bus mit und zeigt die Werte wie die Anschlüsse eines
Satelliten „RV-C“ in der Geräteliste.

## Was geht

| Wert in der Geräteliste („RV-C“) | Kachel |
|---|---|
| Batterie N Spannung, Strom, Ladestand, Temperatur | Wert |
| Frisch-, Grau-, Schwarzwasser, Gastank (auch zweite Tanks) | Tank in % |
| Raumtemperatur N (Thermostate) | Temperatur |
| Licht N (Dimmer) | Schalter mit Helligkeit – schalten/dimmen nur, wenn erlaubt |

Die Lichter heißen „Licht 1, 2, …“ (Instanznummer) – in der Kachel umbenennen.

## Anschluss

RV-C ist ein normaler CAN-Bus. Am Panel einen CAN-Anschluss (eingebaut, z. B. Waveshare 4.3B) oder einen
CAN-Transceiver (z. B. **SN65HVD230**, 3,3 V) verwenden:

```
RV-C-Bus             Transceiver SN65HVD230         Panel (ESP32)
CAN_H  ───────────── CANH                 3V3 ───── 3,3 V
CAN_L  ───────────── CANL                 GND ───── GND
GND    ───────────── GND                  CTX ───── TX-Pin (Einstellungen)
                                          CRX ───── RX-Pin (Einstellungen)
```

- Meist gibt es einen freien RV-C-Stecker (oft 4-polig: +12 V, GND, CAN_H, CAN_L) – **+12 V nicht anschließen**.
- Der Bus ist bereits abgeschlossen: **keinen** zusätzlichen 120-Ω-Widerstand setzen.

## Einrichten

1. Editor → **RS485 / CAN** → **CAN einschalten**, Bitrate **250 kbit/s**, Pins eintragen.
2. **RV-C-Werte mitlesen** einschalten. „Erkannte Werte“ zählt hoch.
3. Optional **Lichter über RV-C schalten und dimmen** – das Panel sendet dann auf dem Bus (Rückfrage). Eigene
   Adresse ab Werk 249 (0xF9); bei Konflikt eine andere freie Adresse wählen.
4. Werte in der Geräteliste unter **„RV-C“** aufs Panel ziehen.

## Gut zu wissen

- Ab Werk hört das Panel nur mit und kann den Bus nicht stören.
- Eigene Umsetzung nach der öffentlichen RV-C-Spezifikation:
  [docs/protokolle/rvc.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/rvc.md).

---

← Zurück zu [CAN-Bus](CAN-Bus) · [Fahrzeug](Fahrzeug)
