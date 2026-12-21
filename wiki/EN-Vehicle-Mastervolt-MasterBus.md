# ⚡ Mastervolt MasterBus

**Settings → RS485 / CAN → CAN bus** · Status: *beta, not tested on any Mastervolt device* · Connection: CAN bus
(250 kbit/s) · since 0.2.55

Mastervolt links chargers, combis, battery monitors, lithium batteries and the DC distribution via the **MasterBus**.
The panel joins the bus as one more node and shows the devices' readings in the device list under **“MasterBus”**.

## What works

The panel needs no list of device types: every MasterBus device announces itself and supplies the names and units of
its values. The panel shows what the device has on its **Monitoring** tab – for example voltage, current, state of
charge, charge stage, temperature, power.

| Kind | Devices seen on the MasterBus (according to the source, not tested by us) |
|---|---|
| Combis | CombiMaster, Mass Combi Ultra, MCU |
| Chargers | ChargeMaster Plus, Mass Charger MB, Mac Plus |
| Regulators | Alpha Pro III, SCM60 |
| Battery | MLI Ultra, MasterShunt, battery monitor |
| Distribution | DC Distribution, Digital Input Switch |
| Mains | AC Power Analyser, isolation transformer |

Each value becomes a tile: numbers as a value, states as on/off, selections (e.g. the charge stage) as text.

**Read only by default.** Switching only works with its own switch “Switch devices” (see below). The panel never
changes device settings (charge voltages, limits, protective functions) – that is deliberately not built in.

**Not included:** pure CZone / NMEA 2000 devices. Older Mass Combi units without MasterBus: see
[Mastervolt Mass Combi (serial)](EN-Vehicle-Mastervolt-Mass-Combi).

## Wiring

You need a **CAN transceiver** on the panel (boards with a built-in CAN port already have one) and a network cable
with an RJ45 plug for a free MasterBus socket.

| RJ45 pin | Signal | To the panel |
|---|---|---|
| 3 | CAN-L | CAN-L of the transceiver |
| 6 | CAN-H | CAN-H of the transceiver |
| 5 | Ground | Ground |
| 4 | +12 V (bus supply) | do **not** connect |

> ⚠️ **Measure before connecting.** The plug carries 12 V. The pinout comes from a third-party project and has not
> been measured by us. There must be about 12 V between pin 4 and pin 5; CAN-H and CAN-L both sit at roughly 2.5 V
> when idle. If that does not match, do not connect.

- The MasterBus needs a terminator (120 Ω) at **both ends**. Preferably put the panel in the middle and leave out the
  terminating resistor on the transceiver; if the panel is at the end of the chain, the terminator belongs there.
- A **galvanically isolated** transceiver is recommended: the bus carries 12 V, and ground loops between the vehicle
  supply and the panel can cause interference or damage.

## Setup

1. Switch on **Settings → RS485 / CAN → CAN bus** and enter the transceiver's pins.
2. Switch on **“Read MasterBus devices”**. The bit rate is set to 250 kbit/s; RV-C, NMEA 2000 and Swift / Sterling are
   switched off (only one protocol per CAN bus).
3. After a few seconds the **“Status”** line shows how many devices are announcing themselves.
4. Switch on **“Query devices (panel transmits)”**. Only then does the panel read the values: MasterBus devices send
   readings only on request.
5. Reading a device in takes from a few seconds up to about a minute (names arrive four characters at a time).
   After that the values are in the device list under “MasterBus”.

## Switching *(beta, since 0.2.55)*

With **“Switch devices (panel transmits)”** (appears when “Query devices” is on; off by default, asks before switching
on) the panel operates what a device itself reports as **operable** – exactly what an EasyView may switch without an
installer login, for example:

- inverter and charger on/off (CombiMaster, Mass Combi Ultra),
- the shore current limit,
- channels of a DC distribution.

These values become **switches**, **numbers** (with the range the device states) or **selections** in the device list
and can be used on tiles and in rules. Switching off asks first on the panel.

- The panel writes the value, follows an on/off with the confirmation carrying its own ID (EasyView and MasterAdjust do
  the same) and reads back afterwards. If the device reports something else, the tile shows
  “Device reports a different value”.
- Before that the panel checks that the device is at the level without login (if e.g. MasterAdjust has logged it in as
  installer, the panel does not switch) and that the slot for the confirmation is free – when in doubt it sends nothing.
- A command that cannot be sent within 5 seconds expires (“too late, please try again”) – it is never sent later.
- **Never:** installer login, the “Configuration” tab (charge voltages, limits), alarm and history values.
- Operable on/off values always appear as switches. If “Switch devices” is off, the panel refuses with a note.
- `masterbus neu` (serial) turns “Switch devices” off, because values may get different numbers afterwards – check
  tiles and rules, then switch it on again.

## What the panel transmits on the bus

- Requests to the devices (names, fields, values) – the same ones a Mastervolt control panel sends.
- If there is **no** control panel (EasyView, SmartRemote …) on the bus: the bus master's heartbeat once a second, so
  that the devices answer. If a control panel is present, the panel does not do this.
- With “Switch devices”: the requested value and the confirmation – only on a button press or by a rule.
- Nothing else. No settings.

## If something does not work

| Display | Meaning |
|---|---|
| “No device heard yet” | check the wiring (CAN-H/CAN-L swapped?), termination, bit rate 250 kbit/s |
| Devices are heard but there are no values | “Query devices (panel transmits)” is still off |
| Values missing for one device | type `masterbus` on the serial console – shows what was read per device |
| Tiles show wrong values after replacing a device | type `masterbus neu` – reassigns the value numbers |

Feedback from real installations is very welcome: the output of `masterbus` (serial monitor or debug log) helps most.

Protocol: [docs/protokolle/mastervolt_masterbus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/mastervolt_masterbus.md).
The protocol knowledge comes from the project [keesverruijt/masterbus](https://github.com/keesverruijt/masterbus)
(Apache-2.0).
