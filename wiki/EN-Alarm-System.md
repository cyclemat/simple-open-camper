# 🚨 Alarm system

**Settings → Alarm system** (editor: tab Alarm system) · Status: *beta, not tested in any vehicle* · since 0.2.46 ·
panels with rules (P4 panels, round 1.46" panel) – not satellites, not Victron Edition · off by default

A simple-to-set-up alarm system for motorhomes, vans and caravans. It uses the devices the panel already knows – there is
no extra hardware. Sensors are e.g. window and door contacts, motion detectors, vibration sensors, gas detectors and the
GPS drive-away alarm. Outputs are sirens (outdoor and indoor) and lights.

> ⚠️ **Beta.** The alarm system is built in but not yet tested in any vehicle. It does not replace a certified alarm
> system or a certified gas or CO detector. Always install gas detectors with their own alarm (own siren) – the panel is
> an additional notification.

## What works as a sensor?

Everything that appears as an **input** in the device list:

| Sensor | Way to the panel |
|---|---|
| Window/door contact, reed contact | [wired contact](EN-Sensors) or on a satellite, Zigbee contact ([Zigbee module](EN-Zigbee) or Zigbee2MQTT) |
| Motion detector (PIR, radar) | Zigbee, wired contact (detector output), MQTT/ESPHome |
| Vibration | Zigbee vibration sensor (e.g. Aqara), wired contact |
| Gas, smoke, carbon monoxide | Zigbee detector (gas/smoke/CO), detector with switching output on a contact |
| Drive-away alarm | the panel's [GPS receiver](EN-Vehicle-GPS) (point “Drive-away alarm”) |
| Vehicle doors | via [vehicle CAN](EN-Vehicle-CAN) (points of “Fahrzeug”: driver door, sliding door, tailgate … – type “door”; since 0.2.47, beta) |

When adding, the editor suggests the type from the name (door, window, motion, vibration, gas, GPS). You can change it
at any time.

## Setup

1. **Settings → Alarm system → Enable alarm system.**
2. **Add sensors:** pick from the list, **Add sensor**. Per sensor:
   - **Type** – door is *delayed* by default, gas is always active.
   - **Away / Night** – in which mode the sensor counts. By default motion and vibration only count in *Away* (at night
     you are inside), windows, door and GPS in both modes.
   - **Delayed** – starts the entry time instead of triggering at once (entrance door).
   - **Triggers on** – *automatic*: contacts on “open”, everything else on “on”. If a sensor reports the other way
     round, choose “on” or “off” here.
3. **Outputs:** up to 6 devices each for **outdoor siren**, **indoor siren** and **lights** (wired relays, satellite
   switches, Zigbee plugs and lamps, Shelly …). Check them with **Test (3 s)**.
4. **Times:** exit (default 30 s), entry (30 s), alarm duration (180 s).
5. Set a **code** (4–8 digits) – without a code anyone can disarm the system on the panel.
6. For messages to your phone: set up [notifications (ntfy)](EN-Rules#phone-notifications-ntfy).

## Operation

On the panel, these appear under **“Alarm system”** in the device list:

| Tile | Meaning |
|---|---|
| **Alarm away** | switch: armed while nobody is in the vehicle |
| **Alarm night** | switch: armed while you sleep inside (shell only: windows, door, GPS) |
| **Alarm** | state as text: *Off*, *Armed in 25 s*, *Armed (Away)*, *Entry – disarm within 20 s*, *ALARM: roof hatch* |
| **Gas alarm** | only with gas detectors: lit during a gas alarm, tapping it **silences** it (no code) |

- **Arm:** tap the tile. If a window is still open, the panel says which one and does not arm. Then the **exit time**
  runs (panel beeps), after that the system is armed.
- **Disarm:** tap the tile → **keypad**, enter the code. After 5 wrong codes it is locked (1, 2, 4, 8, 15 minutes).
- **Entry:** opening the (delayed) door starts the **entry time** – the panel beeps and shows the keypad by itself. No
  code until the end → alarm.
- **Alarm:** outdoor and indoor sirens and lights switch on, the panel shows the sensor, plays an alarm tone and sends a
  message to your phone (with a map link if a GPS receiver is connected). After the **alarm duration** sirens and lights
  switch off, the system stays armed and keeps showing the alarm (*alarm memory*) until you disarm it. At most 3 siren
  alarms per arming, after that only messages.
- **Gas detectors** always count, even when the system is off: indoor siren, alarm tone, phone message. The system
  deliberately does **not** switch lights during a gas alarm (switching sparks). The gas alarm ends 60 s after no gas
  detector reports any more.
- In the **web interface**, the **app** and **rules** arming/disarming works without a code (the web interface has its
  own password).
- After a **power failure** the system stays armed. In the first 30 s after start it only learns the sensor states
  (values arrive one by one), it triggers only after that.

### Full page “Alarm system” *(beta)*

Instead of single tiles, a page can show the whole alarm system: in the web editor tap the page →
**Page content → Full page: alarm system**, then **Save**.

| Arming (exit time) | Alarm |
|---|---|
| ![Alarm page: armed in 25 s](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/alarm_seite_scharf.png) | ![Alarm page: ALARM roof hatch](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/alarm_seite_alarm.png) |

*Preview from the web editor with sample data (German UI) – the panel shows the page the same way.*

- **Large state:** *Off*, *Armed in 25 s* (amber), *Armed* (blue, with mode), *Disarm within 20 s* on entry or
  **ALARM** in red with the triggering sensor. Below: gas alarm, alarm memory and notes (e.g. if the drive-away alarm
  could not be armed).
- **Large buttons:** **Away** and **Night** arm the system (while it is off), **Disarm** opens the keypad (without a code
  set up, a confirmation). During a gas alarm **Silence** is added.
- **Sensors:** all sensors with their state (*open/closed*, *motion/idle*, *gas!/OK*, *no signal*) and when they count
  (away, night, delayed). Open or triggering sensors are listed first – so before arming you see which window is still
  open.
- Landscape: state and buttons on the left, sensors on the right; portrait stacked. The editor's live view shows the
  page with the real values. Not on the round panel.

## Drive-away alarm (GPS)

Add the point **“Drive-away alarm”** of the [GPS receiver](EN-Vehicle-GPS) as a sensor (type *Drive-away alarm (GPS)*).
Arming the alarm system arms the drive-away alarm too, disarming switches it off. If the vehicle moves further than the
set radius, the alarm system triggers. If the GPS has no position yet, the system arms anyway and shows a note in the
state.

## Which gas detectors?

There are simple gas sensors for the ESP32 (MQ-2/MQ-5/MQ-6 for LPG, MQ-7 or ZE07-CO for carbon monoxide), but they are
not certified and drift. Better: a **certified detector** (EN 50194 for gas, EN 50291 for CO) with its own siren and a
**switching output** (to a wired or satellite contact) or a **Zigbee gas/CO detector** (e.g. Heiman).

## Example: setting up a camper van

A typical setup could look like this (names are up to you):

| Sensor | Type | Away | Night | Delayed |
|---|---|---|---|---|
| Sliding door (Zigbee contact) | Door | ✔ | ✔ | ✔ |
| Driver / passenger door (Zigbee contact) | Door | ✔ | ✔ | – |
| Roof hatch, rear window (Zigbee contact) | Window | ✔ | ✔ | – |
| Motion sensor living area | Motion | ✔ | – | – |
| Vibration on the bike rack | Vibration | ✔ | – | – |
| Gas detector near the floor | Gas | always | always | – |
| Drive-away alarm (GPS) | Drive-away | ✔ | ✔ | – |

Outputs: **outdoor siren** = wired relay with a 12 V siren in the engine bay, **indoor siren** = Zigbee siren,
**light** = awning light and interior light. Set a code and ntfy for phone messages – done.

**In use:** when leaving tap **Away** → 30 s to get out through the sliding door. Coming back: open the sliding door →
the keypad appears, 30 s for the code. At night **Night** – the motion sensor stays off, doors and windows trigger
immediately.

## Suitable hardware

Anything the panel can already integrate works – some proven types:

| Purpose | Examples | Note |
|---|---|---|
| Door/window contact | Zigbee contacts (Aqara, Sonoff SNZB-04, IKEA PARASOLL), wired reed contact | Zigbee: small, battery lasts years |
| Motion | Zigbee motion sensors (Aqara, Sonoff SNZB-03), PIR with switch output on a wire | in a vehicle don't point it at windows (sun) |
| Vibration | Aqara vibration sensor, shock sensor with contact | bike rack, rear box, flaps |
| Outdoor siren | 12 V siren (e.g. piezo, 110–120 dB) on a relay | see "Connecting a siren" |
| Indoor siren | Zigbee siren (e.g. Heiman), small 12 V buzzer on a relay | |
| Gas / CO | certified detector with switch output, Zigbee gas detector | see "Which gas detectors?" |
| Drive-away alarm | GPS receiver NEO-6M/7M/M8N | see [GPS receiver](EN-Vehicle-GPS) |

## Connecting a siren

A 12 V siren is switched via a **relay** – on the [panel by wire](EN-Sensors) ("switches on a wire"), on a
[satellite](EN-Satellite-Wiring) with relays or via a switchable Zigbee/Shelly plug or Zigbee relay.

- **+12 V** through its **own fuse** (e.g. 3–5 A, depending on the siren) to the relay contact **COM**, **NO**
  (normally open) to **+** of the siren, **−** of the siren to ground.
- Never connect the siren directly to an ESP32 pin – only via a relay or MOSFET module.
- Mount the outdoor siren protected (engine bay, covered wheel arch) and don't run the cable openly – there is no
  tamper monitoring yet.
- Check with **Test (3 s)** in the settings. Careful: loud – warn the neighbours 😉

## Troubleshooting

| Problem | Solution |
|---|---|
| **Cannot arm** | The panel names the sensor that is still open or active (e.g. roof hatch). Close it or deselect the sensor for this mode. The full page lists open sensors at the top. |
| Sensor always **open/active** | Change **Triggers on** from *automatic* to *on* or *off* – some contacts report the other way round. |
| Sensor shows **no signal** | Device not reachable (battery, radio, satellite off). As long as that lasts it cannot trigger. |
| **Drive-away alarm** shows *moved away* although parked | The drive-away alarm compares with the position at arming. Disarm and arm again; with poor reception (hall, underground car park) set a larger radius. |
| **Siren silent** | Press **Test (3 s)**. If the relay clicks but the siren stays silent: check fuse and wiring. |
| **Code forgotten** | In the web interface under **Settings → Alarm system** remove the code or set a new one (the web interface has its own password). |
| Keypad **locked** | After 5 wrong codes wait 1, 2, 4, 8 or 15 minutes – or disarm in the web interface. |
| Check everything | Serial command `alarm` shows state, sensors and outputs. |

## Limits (beta)

- Extra displays and satellite remotes can switch the alarm switches **without a code** for now.
- A sensor that is not reachable (battery empty, radio lost) does not trigger – the editor then shows *not reachable*.
- No tamper monitoring of the siren wiring.
- Serial command `alarm` shows state, sensors and outputs.
