# 📤 Send to Victron GX *(beta)*

**Settings → [Victron](EN-Victron) → card “Send to Victron GX”** (in the editor: **Victron** tab) ·
panel firmware 0.2.56 or newer · on the GX the **SimpleOpenCamperGX** driver (“soc-gx”)

> **Beta – not everything is tested yet** (so far only with the simulator on a Cerbo, not yet with a real panel). The
> driver runs on a Cerbo GX with a simulated panel; nothing has been checked together with a real panel yet.

> **Which Venus OS version?** Switches, heaters and sensors (inputs) currently **only work with Venus OS v3.90-beta21
> or newer** – on the GX select the update channel **“Beta”** under *Settings → Firmware → Online updates*. Tanks,
> temperatures, batteries (tested with v3.72) and GPS also work with the **normal version**.

The opposite direction of [Victron Cerbo GX](EN-Victron-Cerbo-GX): there the panel reads values from the GX, here it
sends its own values to the GX. Selected tanks, gas bottles, temperatures, batteries, switches, heaters, sensors and the
panel's GPS position then appear on the GX display, in the Remote Console and (tanks, temperatures, batteries, GPS) in
VRM.

## What appears on the GX

| On the panel | On the GX | Venus OS |
|---|---|---|
| Tanks and levels (fresh water, grey water, diesel …) | Tank with level, with capacity also the remaining amount | normal version (tested with v3.72) |
| Gas bottles (Mopeka, Truma LevelControl …) | Tank “LPG” | normal version (tested with v3.72) |
| Temperature sensors, optionally with humidity | Temperature sensor (interior, fridge, outdoor …) | normal version (tested with v3.72) |
| Batteries (Bluetooth BMS etc.) | Battery with state of charge, voltage, current – **only** if a battery monitor is selected explicitly on the GX | normal version (tested with v3.72) |
| GPS position of the panel (GPS module, Meshtastic or phone) | GPS with position, speed, course, altitude, satellites – also in VRM | normal version |
| Lights and switches (Zigbee, Shelly, WLED, virtual switches, satellites …) | Switch cards (on/off, dimmable) | **only v3.90-beta21 or newer** |
| Heater (Truma, Alde, iNet X, diesel heater via Bluetooth …) | Own card: set temperature with actual value, depending on the device mode, fan, boiler, energy | **only v3.90-beta21 or newer** |
| Door/window contacts, water, smoke, motion sensors | Inputs (display only), optionally with “battery low” | **only v3.90-beta21 or newer** (v3.72: missing) |

**Batteries are display only:** the panel never sends charge limits or control values, a panel battery never becomes
the BMS for DVCC. The driver only creates batteries if a device is selected explicitly under
*Settings → System setup → Battery monitor* (not “Automatic”) – so a panel battery never becomes the GX battery monitor.

Values that come from the GX or from Victron themselves cannot be selected, and the panel does not read its own
devices back from the GX – no data loop.

## 1. Install the driver on the GX

Requirements: **MQTT** is enabled on the GX (*Settings → Services → MQTT*, plain) and kwindrem's
[SetupHelper](https://github.com/kwindrem/SetupHelper) is installed (it brings the PackageManager).

**With the PackageManager (recommended):**

1. On the GX: **Settings → PackageManager → Inactive packages → new**
2. Enter: package name `SimpleOpenCamperGX`, GitHub user `cyclemat`, GitHub branch or tag `main`
3. **Proceed**, then select the package under **Active packages** and press **Install**.

The service starts right away and after every reboot. After a Venus OS update the PackageManager reinstalls it.

**Via SSH** (SetupHelper still has to be installed):

```sh
cd /data
wget -O sogx.tgz https://github.com/cyclemat/SimpleOpenCamperGX/archive/refs/heads/main.tar.gz
tar -xzf sogx.tgz && rm sogx.tgz
rm -rf SimpleOpenCamperGX && mv SimpleOpenCamperGX-main SimpleOpenCamperGX
/data/SimpleOpenCamperGX/setup install
```

Remove: `/data/SimpleOpenCamperGX/setup uninstall` or **Uninstall** in the PackageManager.
Switches, heaters, sensors and GPS need driver **v0.5 or newer**.

## 2. Set up the panel

1. Enter the GX as described under [Victron Cerbo GX](EN-Victron-Cerbo-GX) – the panel uses the same connection.
2. In the card **Send to Victron GX** switch on **Send values to the GX (beta)** (off by default).
3. Expand the groups **Tanks and gas**, **Temperatures**, **Batteries**, **Switches and lights**, **Heaters**,
   **Sensors and contacts** and **GPS position** and tick the entries you want.
4. Adjust each entry:
   - **Name on the GX** (at most 40 characters),
   - tanks: **content** (fresh water, grey water, gas …) and **litres** (gas: kg),
   - temperatures: **type** and optionally **add humidity**,
   - batteries: **capacity (Ah)**,
   - switches, heaters, sensors: **card on the GX** – entries with the same card name end up on one card on the GX;
     empty = shared card of the panel (heater: own card with its name),
   - sensors: **state** (closed/open, off/on, idle/motion, OK/alarm, no/yes) and **battery low (sensor)** (the point
     that reports a weak sensor battery – usually suggested already),
   - switches and heaters: **only show on the GX**.
5. **Save.** Name, content, type and card can be changed at any time – the device number on the GX stays the same.

**At most 32 slots per panel.** Tanks, temperatures, batteries, switches, sensors and GPS take one slot each, a heater one
per control element (temperature, mode, fan, boiler, energy – up to 6, e.g. Truma Combi with CP Plus). The editor counts along;
a heater that has not reported its state yet is only counted once it does. If not everything fits, the status says
“Too many entries – some are missing on the GX”.

If the panel goes away, the GX shows its devices as “not connected” after 90 seconds. Switching sending off makes the
panel unregister from the GX and the devices disappear.

## GPS position *(beta)*

If the panel has [GPS](EN-Vehicle-GPS) (GPS module on a cable, GPS in the Meshtastic device or location from the
phone), the group **GPS position** sends the position to the GX – at most **one per panel**, display only. Firmware
without GPS (satellites, Victron edition) does not show the group.

- **On the GX** a GPS device of its own appears (device list, Remote Console) with latitude/longitude, speed, course,
  altitude and number of satellites. The panel sends the position **as long as it is valid on the panel** – GPS
  module: at most 10 s old; Meshtastic: up to 15 min, phone: up to 24 h after the last report; otherwise it reports
  “no fix”. Speed and course are only included with a position at most 90 s old. If nothing arrives from the panel any
  more, the driver sets “no fix” itself.
- **In VRM**: if the GX is connected to VRM, the position goes there too – map of the installation, history (track)
  and **geofence** alarm.
- **A GPS mouse on the GX takes priority:** the GX uses the GPS with the lowest device number that currently has a
  position. The panel registers with number 60 – a GPS mouse plugged into the GX wins as long as it has a position; the
  panel only steps in when it has none.
- **Privacy:** in VRM everybody with access to this installation sees the location and the track. If you do not want
  that, do not select GPS here (or do not let the GX report to VRM).
- **No loop:** the panel only uses its own GPS. Positions from the GX or from NMEA 2000 never go back to the GX.
- When standing still, the position only changes in the noise of the last digit; the panel then sends it at most every
  5 s.

## Node-RED on the GX *(untested)*

Venus OS Large comes with Node-RED and the Victron nodes (node-red-contrib-victron). On the GX the panel's devices are
normal D-Bus devices – so they can be used in flows. **Not tried yet**, just the idea:

- **Tanks, temperatures, batteries, GPS:** in the normal nodes **tank**, **temperature**, **battery** and **gps** – the
  panel devices are offered there like Victron devices (named like “Name on the GX”).
- **Switches and heater:** in the **switch** node. Switching only works if **Allow control from the GX** is on at the
  panel – otherwise the panel rejects it (like on the GX display).
- **Sensors (inputs):** via the **custom** node (path `/GenericInput/<id>/Value`) or directly via MQTT on the topic
  `soc/<panel>/st` (sent by the panel, `<panel>` = last 6 digits of the MAC).

**Testing without a panel:** the GX repository contains a simulator (`tools/sim_panel.py`) that sends a catalogue and
values to the GX like a panel – see the README there: [SimpleOpenCamperGX](https://github.com/cyclemat/SimpleOpenCamperGX).

## 3. Control from the GX (optional)

By default the GX **only shows** switches and heaters. To switch them on the GX display or in the Remote Console, turn
on **Allow control from the GX** in the card (with a confirmation).

- The panel **checks every command itself**: at most 3 seconds old, only entries from the selection, only switches and
  heaters, locks are checked again for every command. It is carried out like a tap on the panel – the protective
  functions of the devices stay active.
- **Locked on the GX** (display only) stay:
  - switches that need a **confirmation** or a **code** on the panel,
  - alarm system and drive-away alarm, charger/inverter (Mastervolt), Starlink antenna, locks,
  - all entries with **Only show on the GX**.
- **Heater:** set temperature, mode, fan, boiler and energy can be set on the GX. A new set temperature does **not**
  switch on a heater that is off (unlike on the panel). Decoking, fault reset, timer, clock and settings are only
  available on the panel.
- **Not on the GX:** colour and colour temperature of lights, blinds, air conditioners, selection, number and button
  points, MultiPlus/Quattro, power stations and cool boxes.
- **Also show in VRM** (appears once control is on, also with a confirmation): switches and heater then also appear in
  the VRM portal and the VRM app – and can be switched from the internet. By default only in your own network.
- Below the switch, the card counts carried-out and rejected commands and shows the last one.
- “Allow control from the GX” and “Also show in VRM” are deliberately **not part of the backup**: a restore never
  switches them on (if they are on at the panel, they stay on).

## Safety

- **Everything is off by default:** sending, control from the GX and VRM are three separate switches.
- **MQTT on the GX has no password:** once control is allowed, any device in the GX network can send commands to the
  panel. So only switch it on in a trusted network and leave it off when not needed. The panel discards retained and
  outdated commands.
- **Never the wrong device:** every command names the catalogue its card on the GX belongs to. If the selection has
  changed meanwhile, the panel rejects it (“catalogue changed”). If a device is not reachable from the panel, the GX
  locks its card until a state arrives again.
- The panel never sends control values, charge limits or DVCC values for Victron devices.

## Diagnostics

- Serial command `gxout`: status, topics, commands from the GX (carried out/rejected with reason), slots in use.
- `gxout set {"id":"s1","s":1}` injects a command as if it came from the GX – with the same checks (control has to be
  allowed).
- On the GX: driver log in `/var/log/SimpleOpenCamperGX`.

## Limits

- *Beta*: so far only tested with the simulator on a Cerbo, not yet with a real panel. Sensor states, custom state texts
  and “battery low” on the GX have not been checked under Venus OS v3.90 (beta) yet; neither has how the GX and VRM show
  the panel's GPS position.
- Switches, heaters and sensors currently only work with Venus OS v3.90-beta21 or newer (update channel “Beta”).
- GPS with source **phone** or **Meshtastic**: the panel passes on the location last sent as long as it is valid on the
  panel (phone up to 24 h, Meshtastic up to 15 min) – the GX and VRM see it as the current position for that long
  (without speed and course once it is older than 90 s).
- If an older panel firmware is flashed after switches, heaters, sensors or GPS were saved, it discards the whole
  selection – select again then.
- The first report of a heater after a start rebuilds the catalogue once; the cards on the GX may flicker briefly.

---

← Back to [Victron](EN-Victron)
