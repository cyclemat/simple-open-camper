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
| Gree and rebranded units, e.g. Berger Arktar Roof (Wi-Fi, "Gree+" app) | Wi-Fi, local without cloud | below |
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

### ❄️ Gree via Wi-Fi *(beta: tested with a Berger Arktar Roof 3600)*

Gree air conditioners with a Wi-Fi module (**"Gree+"** app). The panel talks to the unit directly over Wi-Fi, without
cloud or account. Protocol knowledge from cmroche/greeclimate and tomikaa87/gree-remote, own implementation.

**Which units?** Many air conditioners are made by Gree but sold under other brands. Tested with the
[Berger Arktar Roof 3600](https://www.fritz-berger.de/artikel/berger-arktar-roof-dachklimaanlage-mit-heizung-2.650-3.600-w-480408) (roof air conditioner with heating), which identifies itself as "gree" on the Wi-Fi. If a unit can be operated with
the "Gree+" app, chances are good – other models have not been tried yet.

**Connection:** no wires. Air conditioner and panel have to be on the **same Wi-Fi** (2.4 GHz, e.g. the router in the
vehicle). A guest network or client isolation in the router prevents the connection.

**Setup**
1. Bring the air conditioner onto the Wi-Fi once with the "Gree+" app.
2. Web interface → **Gas/Heating** → switch on **"Gree-Klimaanlage im WLAN verbinden"**.
3. Tap the device found.
4. In the editor drag the device **"Klima"** (Gree) onto the panel.

**Control:** on/off · mode **cool / heat / ventilate / dehumidify / auto** · target **16–30 °C** · fan **auto / low /
medium / high / turbo**. The room temperature comes from the sensor in the unit.

**Sleep mode, light and LED light** are separate switches in the device list (marked "Gree (WLAN)"). Only what the air
conditioner reports is shown.

**Sleep mode:** according to Gree manuals of other models it raises the target by 1 °C after 1 hour and by 2 °C after 2
hours when cooling, and lowers it accordingly when heating. Some units refuse it in "ventilate" and "auto"; the switch
then jumps back. For a quieter unit choose fan "low".

**Good to know**
- The panel polls every 10 seconds; changes made by remote control can take that long to appear.
- If the unit can't be reached, a command expires ("command was not confirmed") – it won't switch later by itself.
- If the router gives the unit a new address, the panel finds it again by itself.
- There are reports that updates of the Wi-Fi module via the app close local access. If everything works, better skip
  the update.

---

← Back to the [start page](EN-Home)
