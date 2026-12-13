# 🔋 CTEK Battery Sense

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any device* · Connection: Bluetooth,
connection with unlock · read only

The **CTEK Battery Sense** is a small 12 V battery monitor that sits on the battery terminals and measures **voltage**
and **temperature**. Simple Open Camper connects briefly over Bluetooth, reads the values and disconnects again (so the
device can keep its own logging going).

## Detection

- The device advertises as **`CTEK`** with its own service UUID and is found automatically in the
  **[Bluetooth search](EN-Bluetooth-Search)**.
- Not there? It is listed under "Unrecognised Bluetooth devices nearby" – add it by hand as "CTEK Battery Sense".
- Only the **40-149** model (CTEK1088 platform) is covered. Other CTEK products speak a different protocol and do not
  work.

## Entering the sticker code (important)

To read the device it needs an **unlock** using the **code from the device's sticker** (or barcode) – the "sender ID".
Without it the CTEK returns no values.

1. Read the code off the sticker (11 or 16 characters, e.g. `40149A00W0000000`).
2. Enter it in the device's **"PIN"** field (panel or web interface).

The panel then pairs with the CTEK on first use (Just Works) and reads the values.

## Values shown

- **Voltage** and **temperature** (measured).
- **State of charge** – only a rough **estimate from the voltage** (the CTEK app computes it from the recorded
  history; while charging/discharging the estimate drifts).
- Drag the tile onto the panel; a **long press** opens the window with the values. Same on the panel and on a
  [satellite](EN-Satellites).

## Notes

- **One connection at a time:** the original app and the panel cannot be connected at the same time.
- While someone is connected the CTEK does not log its history – so the panel only connects briefly (about every 20 s),
  reads and disconnects.
- The **history** (ring buffer) is not fetched yet (v1) – only the current live values.

## Protocol

*Technical details for developers and the curious – our own implementation, no third-party code taken over.*

- Unlock: `MD5(fixed 16-byte salt + sticker code)` written to the unlock characteristic, then BLE encryption.
- Voltage: 2 bytes little endian / 2048 = V. Temperature: 1 byte signed / 2 = °C.
- Full details: [`docs/protokolle/ctek_battery_sense.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ctek_battery_sense.md)

## Sources

- [dtech77pl/esphome-ctek-battery-sense](https://github.com/dtech77pl/esphome-ctek-battery-sense) (MIT, protocol knowledge only)
- [Danw33/py-ctek-battery-sense](https://github.com/Danw33/py-ctek-battery-sense) (Apache-2.0, protocol knowledge only)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
