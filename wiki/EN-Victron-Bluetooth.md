# ☀️ Victron via Bluetooth (Instant Readout)

**Settings → [Victron](EN-Victron)** · Connection: Bluetooth, listen only (Orion: short connection for switching)

- Enable **Instant Readout** in VictronConnect (**Settings → Product info → Instant Readout**).
- Paste each device's key from **Show details** into the editor or type it on the panel.
- Read-only – Instant Readout cannot switch anything. Exception *(beta)*: **Orion XS / Orion Smart** can be **switched
  on and off** and their **charging current (max.)** set in the tile window – the panel briefly connects via Bluetooth
  for this (PIN from VictronConnect, default 000000, "PIN" button). On/off also works via the Cerbo GX.
- **Key and PIN are two different things:**
  - **Key** (Instant Readout, 32 characters): only for **reading** values from the broadcast packets, no connection.
    Needed for every Victron device (except SolarSense 750, see below).
  - **PIN** (6 digits, Bluetooth pairing): only for **switching** the Orion, because Victron accepts commands only over
    a real connection. Default `000000` – the panel uses it automatically. Only enter it if you set your own PIN in
    VictronConnect (**Product info → Bluetooth → PIN**). Disconnect VictronConnect meanwhile; the Orion talks to one
    device only.

## SolarSense 750 *(beta, not tested on any device)*

The **Victron SolarSense 750** is a small sensor for the solar panel: it does not charge anything but measures the
**irradiance** (W/m²) and the **solar cell temperature**, and from these estimates the **installation power** and
**today's yield**.

- It transmits **unencrypted** – no **key** is asked for when adding it. Instant Readout must be enabled in
  VictronConnect.
- The tile shows the estimated power in large digits, below it irradiance, cell temperature and today's yield.
- In the **energy flow overview** it is **not** added to the solar power of the charge controllers (it does not charge)
  – otherwise the power would be counted twice.
- Data layout from [victron-ble](https://github.com/keshavdv/victron-ble) (Unlicense) and a real capture from the
  Home Assistant community. If you own a SolarSense, feedback is welcome in the
  [issues](https://github.com/cyclemat/simple-open-camper/issues).

---

← Back to [Victron](EN-Victron)
