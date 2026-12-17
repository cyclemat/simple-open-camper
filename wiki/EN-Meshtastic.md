# Meshtastic – messages over the LoRa mesh

**Settings → [Network](EN-Network)** · *from 0.2.36, beta, not tested with any device*

A [Meshtastic](https://meshtastic.org) device on the panel (e.g. Heltec V3, LilyGO T-Beam, RAK WisBlock, Station G2)
sends messages from the **rules** into the LoRa mesh – to your handheld or phone with the Meshtastic app, or to everyone
on a channel. **No internet and no cellular needed**, range up to several kilometres depending on the terrain.
Panels only, not satellites/Victron Edition.

## Wiring

**By cable (UART):** TX of the Meshtastic device to the panel's RX pin, RX to the TX pin, connect GND. On the
Meshtastic device (app → Settings → Modules → **Serial**): serial on, mode **PROTO**, same baud rate (e.g. 115200),
choose the device's RX/TX pins. The SC16IS752 UARTs 10–19 also work (up to 38400 baud).

**Via Wi-Fi (TCP):** Meshtastic device with Wi-Fi (e.g. Heltec V3) on the same network, enter its address, port 4403.

## Setup

1. Editor → **Settings → Network → Meshtastic (LoRa radio, beta)**: switch on, choose the connection, **Save**.
2. "Status" shows **Connected**, your device and the **devices in the mesh** (from the device's node list).
3. **Default target:** name or `!id` of a device (pick list), empty = everyone on the chosen channel.
4. Send a **test message**.

## In rules

Action **Meshtastic message to** … **text** …: "to" = name or `!id`, empty = default target, `*` = everyone on the
channel. Placeholders as in all messages – see [Rules → values in text](EN-Rules#actions-then), e.g.
`Theft alarm! {GPS-Karte}`.

**Saving airtime:** the same message to the same target at most once per minute, at most 30 messages per hour, 3 s
apart. Messages to a specific device are acknowledged (ACK), broadcasts are not.

Diagnostics: serial command `mesh` (status, node list), `mesh <text>` sends a test message.
## Positions *(from 0.2.48, beta, untested)*

Meshtastic devices with GPS (e.g. LilyGO T-Beam, T-Echo, RAK with GPS module, phone with the Meshtastic app) send their
position into the mesh. The panel reads it – from the node list when connecting and from every position report.

**1. Your own device as the panel's GPS:** if the Meshtastic device on the panel has GPS, you don't need an extra GPS
module. Editor → **Vehicle → GPS receiver** → **Source: "Meshtastic device (its built-in GPS)"**. Position, time,
"Driving", drive-away alarm, weather location and `{GPS}` placeholders then work as with a [GPS module](EN-Vehicle-GPS).
The panel asks the device for its position every 30 s – the request stays inside the device and uses **no airtime**.

**2. Track other devices:** under **Track nodes** enter up to 8 devices (name or `!id`). For each one the device list
shows two values under **"Meshtastic"**:
- **Device name** – position (with age of the report), "on" while the position is younger than 30 min.
- **Distance name** – distance in m with direction ("1.2 km NE · 3 min ago").

Reference is the panel's GPS position, without GPS the one of your own Meshtastic device. Examples: second vehicle in
a convoy, handheld while hiking, tracker on a bike or a dog – rule "**distance greater than 500 m** → message".

**Good to know:**
- How often a device sends its position is set **on the Meshtastic device** (app → Settings → Position, by default
  every 15 min or "smart position" while moving). Short intervals cost airtime in the mesh.
- Devices without GPS can have a **fixed position** – the panel shows it the same way.
- Some devices only send a coarse position (channel setting "position precision").
- The panel calculates speed and direction from two reports if the device doesn't send them.

Technical details (German): [docs/protokolle/meshtastic.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/meshtastic.md).

---

← Back to [Network](EN-Network)
