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
Technical details (German): [docs/protokolle/meshtastic.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/meshtastic.md).

---

← Back to [Network](EN-Network)
