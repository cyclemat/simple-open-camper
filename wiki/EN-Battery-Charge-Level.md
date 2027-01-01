# 🔋 Bluetooth battery (charge level only)

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta – not yet tested on real hardware in the panel* ·
Connection: Bluetooth · read only

Some batteries have a Bluetooth module that speaks **no BMS protocol**. It only reports the **charge level in %**
through the standard Bluetooth "Battery Service" (0x180F). That is also all a generic vendor app shows. This type is
for such batteries: the panel reads the charge level and shows it as a battery tile.

**Example:** **LiFORCE LiFOHD** (Bluetooth module EHOLDER BT502, name "PRINFI…" or "PRBASE…"). The manufacturer is
insolvent and the app is gone. With the [SOC BT-Check](EN-BT-Check) we checked that this battery answers no known
battery protocol, not even the wide search. It only reports the charge level.

## What does the panel show?

- **Charge level in %**, plus firmware and serial number if the module provides them.
- **No** voltage, **no** current, no cells: the module does not provide them.
- Like any battery, the charge level can be used in rules, in Home Assistant and on the Cerbo.

## Setup

1. In the panel, search under **Batteries (BMS) → Add device**.
2. **LiFORCE** is recognised by its name ("PRINFI…"/"PRBASE…") and gets the type automatically.
3. Add **other batteries** with this service by hand under "Unrecognised Bluetooth devices" as
   **"Bluetooth battery, charge level only"**. If the device lacks the service, the panel reports
   "Kein Batteriestand-Dienst (180F/2A19)" (no battery level service).
4. Close the vendor app if there is one: only one Bluetooth connection works at a time.

## Notes

- If the value always reads exactly 100 %, either the battery is full, or the Bluetooth module gets no data from the
  BMS and sends a fixed value. A load tells you which: if the value does not drop after a few minutes under load, it
  is no use as a charge level.
- If your battery does have a protocol (an app shows voltage and current), please send a report made with the
  [SOC BT-Check](EN-BT-Check). Then we build a proper driver.
