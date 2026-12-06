# ⚡ Votronic

**Settings → Votronic** on the panel and in the editor · Status: *beta, untested* · Connection: S-BC via Bluetooth or Display Link via cable

- **Battery computer and Smart Shunt** (state of charge, voltage, current, remaining and nominal capacity, starter
  battery), **solar chargers SR/MPP** (PV power, voltage, current, charging phase, temperature), **chargers VBCS/VAC**
  and **DC-DC chargers VCC** (voltages, charging current, load, charging phase) – read-only.
- **Two ways**, each switchable and **off by default** – under **Einstellungen → Votronic** (panel and editor):
  - **Bluetooth Connector S-BC:** switch on, tap the S-BC that was found (or enter its address by hand). First pairing:
    **briefly press the button** on the S-BC; the panel pairs with the PIN (default **173928**) – both LEDs lit means it
    worked. Delivers battery computer and solar charger. Disconnect the Votronic app first.
  - **Display Link via cable:** a device's display socket (RJ11, 6-pin) to a free serial port: **pin 1 TXD → RX pin**,
    **pin 6 GND → GND**, leave pin 3 open, don't use pin 2 (VBAT+) as supply. 1000 baud, receive only. Measure the level
    first – above 3.3 V put a voltage divider in front.
- Tiles like Victron: **Votronic battery** (battery monitor), **Votronic solar**, **Votronic charger**, **Votronic DC-DC
  charger** – on the panel **"Kacheln anlegen"** creates them all at once. Serial command `votronic`.
- Protocol: [`docs/protokolle/votronic.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/votronic.md) (German).

## Wiring (Display Link)

![Wiring Votronic Display Link](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/votronic_displaylink.svg)

Socket pinout (top view): 1 TXD (to the panel RX), 2 VBAT+ (not as supply!), 3 leave open, 4 GND, 5 RXD, 6 GND.
At most 50 mA per pin. Free pins per panel: [Wired connections](EN-Wired-Connections).

---

← Back to the [start page](EN-Home)
