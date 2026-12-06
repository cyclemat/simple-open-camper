# ☀️ Solar-Laderegler und Wechselrichter am RS485 (EPEVER, SRNE)

**Einstellungen → RS485 / CAN → Anschluss → Modus „Solar/Wechselrichter“** · Stand: *Beta, an keinem Gerät
getestet* · Anbindung: RS485 (Modbus RTU) · seit 0.2.28

## Was geht

| Gerät | Werte | Schalten |
|---|---|---|
| **EPEVER Tracer** (AN, BN, Triron …) MPPT-Laderegler | PV V/A/W, Batterie V/A, Ladeleistung, Ladestand, Last V/A/W, Ertrag heute, Batterie- und Reglertemperatur, Ladephase | Last-Ausgang (wenn erlaubt) |
| **EPEVER iPower** Wechselrichter | Batterie V/A/W, Ausgang V/A/W, Temperaturen, läuft/Störung | Wechselrichter ein/aus (wenn erlaubt) |
| **SRNE / SunGoldPower / PowMr** Wechselrichter-Lader | Ladestand, Batterie V/A, PV V/A/W, Netz- und Ausgangsspannung, Frequenz, Last W und %, Betriebszustand | – |

Die Werte stehen in der Geräteliste unter **„RS485“**.

## Anschluss

Ein RS485-Wandler (z. B. mit MAX485/MAX3485, automatische Richtungsumschaltung) an eine serielle Schnittstelle des
Panels, A und B an das Gerät:

```
EPEVER RJ45 (Draufsicht, Rastnase unten)     RS485-Wandler        Panel
Pin 1/2  +5 V bzw. +12 V  – NICHT anschließen
Pin 3/4  B (RS485−)  ─────────────────────── B                    
Pin 5/6  A (RS485+)  ─────────────────────── A          TX ─────── TX-Pin
Pin 7/8  Masse       ─────────────────────── GND        RX ─────── RX-Pin
                                                         GND ────── GND
```

Die Belegung kann je Modell abweichen – im Handbuch nachsehen. Kommt nichts an, A und B tauschen. SRNE: RS485-Buchse
laut Handbuch des Geräts.

## Einrichten

1. Editor → **RS485 / CAN** → einen Anschluss einschalten, Modus **Solar/Wechselrichter**.
2. **Gerät** wählen, **Modbus-Adresse** wie im Gerät eingestellt (meist 1). Baudrate „Vorgabe“ (EPEVER 115200,
   SRNE 9600) oder passend einstellen.
3. Stand „Gerät antwortet“ – Werte in der Geräteliste unter **„RS485“**.
4. Optional **Last-Ausgang** bzw. **Wechselrichter schalten erlauben**.

## Gut zu wissen

- Register und Quellen: [docs/protokolle/solar_modbus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/solar_modbus.md).
- EPEVER iPower nimmt Schaltbefehle nur im Fernbedien-Modus an – das Panel schaltet ihn vor dem Befehl ein.
- SRNE-Register stammen aus der Herstellerbeschreibung und sind ungeprüft.

---

← Zurück zu [RS485](RS485)
