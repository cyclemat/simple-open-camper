# ❄️ Air conditioning

**Settings → Gas/Heating** in the web interface · tile "Klima" from the device list

Air conditioners get the same tile as the heater, only with a snowflake: **on/off**, **mode**, **target** and **fan
level**; tapping opens the control window, in the editor the device is listed as **"Klima"**.

| Air conditioner | Connection | Page |
|---|---|---|
| Truma Aventa / Saphir (1st and 2nd generation) | via the CP Plus on the LIN bus | [Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN) |
| Truma Saphir without CP Plus (remote only) | IR satellite, learn the remote's buttons | [IR satellite](EN-Satellite-IR#learning-buttons-eg-truma-saphir) |
| Truma Aventa comfort/eco 2nd generation | Bluetooth (iNet X or its own interface) | [Truma iNet X](EN-Truma-iNet-X) |
| Dometic FreshJet (FJX, FJZ, 1700 …) | Bluetooth | below |
| MaxxFan Deluxe (roof fan) | infrared via an [IR satellite](EN-Satellite-IR) | [IR satellite](EN-Satellite-IR) |

---

### ❄️ Dometic FreshJet via Bluetooth *(beta, not tested on a unit)*

Dometic roof air conditioners with Bluetooth (name in the Bluetooth list **"SHE_…"**) – FreshJet FJX4/FJX7, FJZ7, 1700
and others working with the "Dometic" app. Protocol knowledge from prebsit/dometic-fjx7-ha, sjoram/esphome-dometic-ble
and icodeforyou/ha-dometic-ddm (all MIT), own implementation.

**Connection:** Bluetooth only, no wires. The panel has to be within radio range of the air conditioner (roof unit:
don't put the panel behind metal).

**Setup**
1. Web interface → **Gas/Heating** → switch on **"FreshJet per Bluetooth verbinden"**.
2. Disconnect the Dometic app on the phone (the unit talks to one device only).
3. On the unit's control panel hold **+ and − for 3 seconds** until **"BL"** shows (pairing mode).
4. Tap the device found, **"SHE_…"** – the panel pairs and stays connected.
5. In the editor drag the device **"Klima"** (Dometic) onto the panel.

**Control:** on/off · mode **cool / heat / ventilate / auto** · target **16–31 °C** · fan **low / medium / high /
turbo / auto**. Inside temperature and "running" (fan turning) are shown. "Dry" and sleep mode can only be chosen on
the unit.

**Good to know**
- The panel re-reads all values every 30 seconds; changes on the unit or by remote control arrive immediately.
- If pairing fails ("pairing refused"): start pairing mode on the unit again – the panel retries by itself.
- **"Anderes Gerät wählen"** (choose another device) removes the pairing.

---

← Back to the [start page](EN-Home)
