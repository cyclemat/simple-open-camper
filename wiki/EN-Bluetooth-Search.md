# 🔍 Bluetooth search

**Web interface → Settings → Bluetooth search** (since 0.2.33). One search for all Bluetooth devices: batteries,
battery monitors, charge controllers, power stations, sensors, fridges, heaters and Victron. You set devices up here;
afterwards each device appears in its own tab (Batteries & energy, Power stations, Sensors, Fridge, Gas/Heating,
Victron).

## How to get there

1. Open the panel's address in the browser (shown on the panel under Settings → Info; in the panel Wi-Fi
   `http://4.3.2.1/`) and log in.
2. Click **Settings** at the top.
3. In the sidebar on the left choose **Bluetooth search** (magnifier icon, below "Gas/Heating").

On a phone the sidebar is a bar at the top – swipe sideways to "Bluetooth search".

The page only exists if the firmware contains the Bluetooth devices (true for all panels; the Victron Edition has its
own web interface).

## Search and add

1. Turn on **"Read Bluetooth devices"**. Without this switch the panel does not search for or connect to
   batteries, power stations, sensors, fridges or diesel heaters. Victron devices show up as long as Victron is not
   switched off in the Victron tab.
2. **Close the manufacturer's app on the phone.** Most devices only talk to one device at a time – while the phone is
   connected, the panel often can't find them.
3. Tap **"Search Bluetooth devices"**. The search takes about a minute (Victron up to three minutes); the list fills
   up gradually.
4. Results are grouped by kind: **Batteries, Battery monitors, Charging** (charge controllers, DC-DC chargers,
   inverters), **Power stations, Sensors, Fridge, Diesel heater, Victron**. Each line shows name, type, Bluetooth
   address and signal (strong / medium / weak).
5. **Add** – done. Name, PIN and removal are then in the device's own tab. "already set up" means the device is
   already there.

**Victron** also needs the key from the VictronConnect app – see [Victron via Bluetooth](EN-Victron-Bluetooth).

## Not recognised? Assign by hand

At the very bottom there is **"Unrecognised Bluetooth devices nearby"** (expand it). These are devices the panel hears
but could not match to a type. To assign one:

1. Find the right device:
   - **Name** – often the same name is shown in the manufacturer's app.
   - **Signal** – bring the device close to the panel (or the other way round): "strong" is usually the right one.
   - **Services** and **Manufacturer** – the IDs from the radio (e.g. `ffe0`, `fff0`, `ff00`); the device pages in
     this wiki say which service a device uses.
   - If in doubt, switch the device off and on briefly and see which entry disappears and comes back.
2. Choose the **type** on the right. The app often tells you which BMS is inside a battery: "Xiaoxiang" = JBD,
   "JK BMS" = JK, "Smart BMS" = Daly. Many batteries of other brands contain a JBD, Daly or JK BMS.
3. **Add.** If no values arrive, remove the device again and try the next type – the log (see below) shows whether the
   device answers.

Some devices can only be assigned by hand, e.g. [KA Solar](EN-Battery-KA-Solar), [Berger (ASCII)](EN-Battery-Berger)
and Truma Cooler – they have no fixed name. [Offgridtec](EN-Battery-Offgridtec) and [Wattstunde](EN-Battery-Wattstunde)
(Topband BMS) are usually detected from their advertising data from 0.2.63 *(beta)*; otherwise assign them by hand too.

### Fingerprint – help improve detection

From 0.2.63 *(beta)* the list also shows the first bytes of the manufacturer data after **Manufacturer**. When you
assign a device by hand, the panel writes a line **"Fingerabdruck: …"** (fingerprint) to the log (type, name,
services, manufacturer ID, data, service data, start of the MAC address). If the device works with the chosen type,
please send us that line as a comment in [issue #39](https://github.com/cyclemat/simple-open-camper/issues/39) – so the panel can
detect the device by itself in one of the next versions. The line only contains the start of the MAC address
(manufacturer part), not the whole address.

Assigning by hand is **only possible in the web interface**, not on the panel.

## On the panel itself

On the screen there is a search per section: **Settings → Batteries (BMS) → Search** (likewise power stations,
sensors, fridge, Victron). Only recognised devices appear there.

## Log for troubleshooting

**"Log (for troubleshooting)"** shows the latest messages: connected, what was sent and received, errors. Helps with
"does the device answer at all?". For more, turn on the [debug log](EN-Troubleshooting).

## Frequently asked questions

- **Device doesn't show up:** switched on? Manufacturer's app closed (also in the background)? Closer? Some devices
  only advertise for a short time after switching on.
- **Found, but no values:** PIN needed? (enter it in the device's tab) – wrong type chosen by hand? – check the log.
- **How many devices?** Up to 12 batteries, power stations, sensors, fridges and diesel heaters together per panel
  (Victron and gas sensors count separately). The panel connects to most of them only briefly (every 20 s) and takes
  turns.

---

See also: [Batteries (BMS)](EN-Batteries) · [Power stations](EN-Power-Stations) · [Sensors](EN-Sensors) ·
[Fridge](EN-Fridge) · [Victron](EN-Victron)
