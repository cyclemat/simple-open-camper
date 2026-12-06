# 💧 CARAWATER water pump (ISP 10 / 15 / 20)

**Settings → Vehicle** (editor: Vehicle tab) · Status: *beta, not tested on any pump* · Connection: Bluetooth ·
since 0.2.28

The **CARAWATER ISP** pressure water pumps with controller have Bluetooth. The panel keeps a connection and shows the
values like the ports of a satellite "CARAWATER" – drag them onto the panel like any other value.

## What works

| Value in the device list ("CARAWATER") | Tile |
|---|---|
| Water pump | switch on/off |
| Pressure level 1, 2, 3 | switches (the one that is on is the active level) |
| Water pressure (bar), flow (l/min), water today (L) | value |
| Pump voltage (V), current (A), temperature (°C) | value |
| Pump running | on/off (motor turning right now) |

Not known in the protocol: dry-run/fault messages.

## Connection

Bluetooth only, no cables, no pairing, no PIN. The pump talks to only **one** device – close the CARAWATER app on the
phone completely. Panel within radio range (the pump often sits under the floor or in a locker; a satellite cannot relay
it yet – the pump connects directly to the panel).

## Setup

1. Editor → **Vehicle** → switch on **CARAWATER ISP per Bluetooth verbinden**.
2. The pump appears as **"ISP_…"** – tap it.
3. Status "Verbunden" – the values are in the device list under **"CARAWATER"**.

## Good to know

- The panel sends a keep-alive with the time every 10 s (like the app); the pump reports about every 2 s.
- Protocol knowledge from [toms2k84/Blackforest-Vanlife-SmartCamper](https://github.com/toms2k84/Blackforest-Vanlife-SmartCamper)
  (MIT, recorded there on an ISP 15), own implementation:
  [docs/protokolle/carawater_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/carawater_ble.md).

---

← Back to [Vehicle](EN-Vehicle)
