# 💧 Garnet SeeLevel II (709-BT, BTP3, BTP7)

**Settings → Vehicle** (editor: Vehicle tab) · Status: *beta, not tested on any device* · Link: Bluetooth, listen
only · since 0.2.28

The **Garnet SeeLevel II** tank monitor with Bluetooth module (709-BT, 709-BTP3, 709-BTP7) broadcasts its values
openly via Bluetooth. The panel listens – no connection, no pairing, the SeeLevel app keeps working.

## What works

| Value in the device list ("SeeLevel") | Tile |
|---|---|
| Fresh, grey, black water (also 2nd/3rd tank), LP, galley water, chemical | tank in % |
| Temperature 1–4 (709-BT/BTP3 only) | temperature |
| Battery | voltage |

Sensor errors (short circuit, checksum …) show as a note on the tile; tanks that are not connected are hidden.

## Connection

Bluetooth only, no wires. The panel must be within radio range of the SeeLevel module.

## Setup

1. Editor → **Vehicle** → turn on **Listen to SeeLevel tank monitor**.
2. The panel takes the first SeeLevel it finds; its ID is shown under "Device". With several vehicles nearby
   (campground) use **Choose another device** to search again.
3. Drag values from the device list under **"SeeLevel"** onto the panel.

## Good to know

- Protocol knowledge from [TechBlueprints/victron-seelevel-python](https://github.com/TechBlueprints/victron-seelevel-python)
  (Apache-2.0), own implementation:
  [docs/protokolle/seelevel_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/seelevel_ble.md).

---

← Back to [Gas and tanks](EN-Gas-and-Tanks)
