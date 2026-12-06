# Truma iNet Box (beta)

**Settings → Gas/Heating → [Heating](EN-Heating)**

### 🔥 Truma iNet Box over Bluetooth *(beta)*

*(Beta – pairing, values and controlling the heater checked on real iNet Boxes. Feedback
welcome as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues))*

If you already have a **classic Truma iNet Box** (the little box on the LIN bus next to the CP Plus), the panel talks to it
over **Bluetooth** – no cable to the heater. It shows room and water temperature, the voltage at the box as well as warnings
and faults, and switches heating (target 5–30 °C in whole degrees, fan eco/high) and hot water (off, 40 °C, 60 °C, boost).
The box does not report the energy type (gas/electric) or whether the burner is running.

> **Basis and thanks:** protocol knowledge from
> **[Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge)** (MIT), own
> implementation.

**How it works:** it is the other way round than with the iNet X – the panel presents itself like the **Truma app** and
the **box connects to the panel**. The box keeps **only one connection**: if a phone with the Truma app is connected, the
panel cannot get in (and vice versa).

**1. Switch on**
- On the panel under **Settings → Gas/Heating** or in the editor under **Settings → Gas/Heating**: switch on
  **"Truma iNet Box (heater, beta)"** (off by default).

**2. Pair**
- **Switch off Bluetooth on phones** paired with the box.
- Tap **"Pair iNet Box"**, then press the **Bluetooth button on the iNet Box** within **3 minutes**.
- The box connects, the panel checks that it really is a Truma box and remembers the pairing. **"Unpair"** forgets it
  again (only this box – other Bluetooth devices stay paired).

**3. Connect only when needed** *(optional, off by default)*
- While the panel is connected, the box is busy for the Truma app. With the switch **"Connect only when needed"**
  (editor → Gas/Heating → iNet Box) the panel only connects
  - every **5, 10, 15, 30 or 60 minutes** briefly to fetch the values,
  - while the **heater page on the panel is open** (at most 10 minutes in a row, then 1 more minute),
  - and to **switch** (then 1 more minute).
- In between the box is free for the app. The tile keeps showing the last values until the poll after next.

**4. What the status means**

| Status | Meaning | What to do |
|---|---|---|
| "Not paired" | no box paired yet | step 2 |
| "Pairing – press the Bluetooth button on the iNet Box" | the panel waits for the box | press the button on the box |
| "Waiting for iNet Box …" | paired, the box is not connected right now | phone Bluetooth off? box in range? |
| "Box connected – no heater detected" | the box is there, but no heater is on its LIN bus (yet) | check heater/CP Plus at the box – the panel searches again every minute |
| "Pairing rejected / failed – press the Bluetooth button on the iNet Box" | the box did not accept the pairing | pair again |
| "Not a Truma iNet Box (no Truma services)" | another device connected | – the panel rejects it |
| "On demand – disconnected until the next poll" | mode "only when needed", not connected right now | – |
| "On demand – box not reached" | the box did not come within 60 s (e.g. phone connected) | retried later |
| "Connected" | all fine | – |

**Good to know**
- The box needs a **heater with CP Plus** on its LIN bus – without a heater it offers no heater values.
- **Ventilation ("Vent", levels 1–10) is not supported – this is a limitation of the iNet Box, not of the panel.** The
  CP Plus does not report ventilation to the box at all (it only shows "heating off"), and the box does not accept it as
  a command either – checked on 3 Dec 2026 on a real box with all levels 1–10. Keep setting ventilation directly on the
  CP Plus. Through the panel, ventilation only works with
  **[Truma Combi direct](EN-Truma-Combi-Direct)**.
- Instead of the box over Bluetooth you can also use **[Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN)**
  (panel wired as "iNet Box") or without CP Plus **[Truma Combi direct](EN-Truma-Combi-Direct)**.

---

← Back to [Heating](EN-Heating)
