# 🔋 intAct Battery-Guard

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *Beta – not yet tested on real hardware* ·
Connection: Bluetooth · read only

The **intAct Battery-Guard GL10** is a small **battery monitor** for 6, 12 or 24 V batteries. It clips onto the
terminals and continuously sends the **battery voltage** over Bluetooth. No password, no pairing.

> **Beta:** Protocol worked out from the "Battery-Guard" app; not yet verified on a real device.

## What the panel shows

- **Battery voltage**
- **Battery type** (6/12/24 V, detected automatically from the voltage)
- **State of charge** (roughly estimated from the resting voltage – meant for lead-acid; for LiFePO4 only a rough
  hint, because the voltage curve is very flat there)

## Setup

1. Clip the Battery-Guard onto the battery (plus/minus, reverse-polarity protected).
2. On the panel under **Batteries (BMS) → Add device** it shows up as **"BLE-VoltageCheck"** → select it. If it does
   not appear, add it by hand from "Unrecognised Bluetooth devices" as **"intAct Battery-Guard"**.
3. **Close the original app** – only one Bluetooth connection at a time.

## Notes

- **New generation:** The newer Battery-Guard with **Bluetooth 5.3** (app **"intAct Battery Check"**, barcode
  pairing) probably uses a different protocol and does not fit here yet.
- Up to four monitors can be mixed (one tile each).

## Protocol knowledge

*Technical details for developers and the curious – own implementation from the app protocol, no third-party code
reused.*

- **Detection:** advertising with SIG service `1814` (Running Speed and Cadence) **and** the exact name
  `BLE-VoltageCheck`. The service alone also catches real step/running sensors, hence the name check.
- **Data:** service `1814`, characteristic `2A53` (notify). Nothing is ever written – the sender reports on its own.
- **Format:** byte 0 = flags (ignored), bytes 1–2 = voltage in **mV, little endian**:
  `voltage = (byte2 << 8 | byte1) / 1000`. Example `00 F0 2E` → `0x2EF0` = 12016 mV = **12.016 V**.
- More detail: [`docs/protokolle/intact_battery_guard.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/intact_battery_guard.md)

## Sources

- App "Battery-Guard" 2.0.4 (`com.habakom.intAct`) – own analysis, protocol knowledge only.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
