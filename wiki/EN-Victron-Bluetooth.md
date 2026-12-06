# ☀️ Victron via Bluetooth (Instant Readout)

**Settings → [Victron](EN-Victron)** · Connection: Bluetooth, listen only (Orion: short connection for switching)

- Enable **Instant Readout** in VictronConnect (**Settings → Product info → Instant Readout**).
- Paste each device's key from **Show details** into the editor or type it on the panel.
- Read-only – Instant Readout cannot switch anything. Exception *(beta)*: **Orion XS / Orion Smart** can be **switched
  on and off** and their **charging current (max.)** set in the tile window – the panel briefly connects via Bluetooth
  for this (PIN from VictronConnect, default 000000, "PIN" button). On/off also works via the Cerbo GX.
- **Key and PIN are two different things:**
  - **Key** (Instant Readout, 32 characters): only for **reading** values from the broadcast packets, no connection.
    Needed for every Victron device.
  - **PIN** (6 digits, Bluetooth pairing): only for **switching** the Orion, because Victron accepts commands only over
    a real connection. Default `000000` – the panel uses it automatically. Only enter it if you set your own PIN in
    VictronConnect (**Product info → Bluetooth → PIN**). Disconnect VictronConnect meanwhile; the Orion talks to one
    device only.

---

← Back to [Victron](EN-Victron)
