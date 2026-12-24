# RS485 and Modbus

**Settings → RS485 / CAN** (web interface tab)

### 🔌 RS485 and Modbus (devices by cable) *(beta, untested)*

Satellites and relay boards can be wired to the panel – without Wi-Fi, over an RS485 bus. Built into the **P4**, the
**round panel** and the Waveshare panels, off by default. **Not yet tested on real hardware.**

- **On the panel:** a TTL-RS485 transceiver with **automatic direction control** on a serial port, easiest on the UART
  socket on the back (P4: UART1, GPIO 48 RX / 47 TX, 3.3 V). Round panel: **port 1** is by default the I²C socket
  **J36** (RX 38 on SDA, TX 39 on SCL), **port 2** the UART socket **J34** (RX 44, TX 43 – otherwise used for the Zigbee
  module); both sockets have 5 V levels. Waveshare 4.3B and 7" (800 × 480): the transceiver is already on the board.
  Transceivers with a DE/RE pin additionally need a free GPIO as direction pin.
- **Setup:** editor → **Settings → RS485** – enable the port, choose mode, UART, RX/TX (and optionally the direction
  pin). **Why two ports?** Satellites and Modbus boards speak different languages (own protocol at 115200 baud or Modbus
  RTU at 9600 baud) and cannot share one cable – one mode per port, its own transceiver and cable. Usually one is
  enough. A UART can only do one job (not Hobby, Votronic or the Zigbee module at the same time – the panel says so).
- **Wiring:** twisted pair (A/B) plus ground, as a chain from device to device, 120 ohms at both ends.

| Mode | Devices | Discovery | Baud rate |
|---|---|---|---|
| **Satellites** | your own satellites: relays, dimmers, all sensors | automatic – just connect | 115200 |
| **Modbus RTU** | Waveshare "Modbus RTU Relay" (8/16/32 channels) | connect new boards one at a time, the panel assigns the address | 9600 |
| **Battery (BMS)** | one battery with a JBD, Daly or JK BMS per port | protocol detected automatically, then battery search | 9600 or 115200 |
| **Nordelettronica** *(since 0.2.28)* | power unit NE185/NE355 (listening, switch light/pump) – [page](EN-E-Block-Nordelettronica) | automatic | 38400 |
| **ArSilicii** *(since 0.2.61)* | power unit with TTK bus, e.g. CP5L24 (listening, switching as replacement control panel) – **LIN module instead of an RS485 converter**, [page](EN-E-Block-ArSilicii) | automatic | 19200 |
| **Solar/Inverter** *(since 0.2.28)* | EPEVER Tracer, EPEVER iPower, SRNE/SunGoldPower/PowMr – [page](EN-Solar-Modbus) | choose device and address | 115200 or 9600 |

**"Satellites" mode** – own protocol: JSON lines with checksum, the panel is the master and polls in turn.
- On the satellite, enable **RS485 cable to the panel** in its web interface under "Ways to the panel" and enter the
  port and the GPIOs of its transceiver. All chip variants (ESP32, C3, S3, C6).
- The panel regularly calls "who is new?" on the bus, finds the satellite within about 10 seconds and adds it. Several
  new satellites at once are fine. There are no bus addresses – a satellite is addressed by its ID.
- Sensors, switches and dimmers appear in the device list under the satellite's name, as with Wi-Fi. Tiles stay valid
  when a satellite moves from Wi-Fi to the cable.
- Switching and dimming with acknowledgement, up to three attempts without a reply. Contacts and buttons on the
  satellite are reported at the next poll (about half a second).
- The satellite then needs Wi-Fi only for setup and updates.

**"Modbus RTU" mode** – for now only the relay boards from Waveshare.
- The boards ship with **address 1**. The panel keeps this address free for new connections: connect a new board, it
  gets the next free address (2–8) and appears with its relays under **"RS485"** in the device list.
- **Connect only one new board at a time** – two boards on address 1 disturb each other; the panel reports that.
- Up to 7 boards. Rename and remove on the RS485 page. The panel finds the channel count by probing.

**Dimmer on the satellite** *(beta)*: a switch output can run as "dimmer (PWM)" – for a MOSFET or LED driver, not for
relays. On the panel: tap = on/off, long press = brightness (round panel: steps 25/50/75/100 %).

#### 📜 The protocol in "Satellites" mode

To listen in or put your own device on the bus you only need a USB-RS485 stick and a terminal program: everything is
readable text.

**Basic rules**
- 115200 baud, 8 data bits, no parity, 1 stop bit. Half duplex: only one device transmits at a time.
- **The panel is the only master.** A satellite transmits only when it has been called – the one exception is the
  reply to the discovery call.
- Every message is **one line**: `{JSON}*XXXX` and a line end (`\n`). At most 1200 characters (up to 0.2.26: 700).
- `XXXX` is the **CRC-16/Modbus** checksum (initial value `FFFF`, polynomial `A001`) over the characters of the JSON,
  as four upper-case hex digits. Lines with a wrong checksum are dropped silently.
- There are no bus addresses. A satellite is addressed by its **ID** (factory default `Satellite-<MAC>`).
- Lines **with** the field `"sat"` come from a satellite, lines **without** it from the panel. That way a transceiver
  that echoes what was sent does no harm either.
- No encryption: whoever is on the cable can listen and switch.

**Messages from the panel**

| Purpose | Line (shown without checksum) |
|---|---|
| Discovery call to all | `{"who":1}` |
| Fetch values | `{"to":"Satellite-A1B2C3D4E5F6","poll":1}` |
| Request all values | `{"to":"Satellite-A1B2C3D4E5F6","poll":1,"all":1}` |
| Switch | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1","on":true}}` |
| Toggle | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1"}}` |
| Dim (0 = off) | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1","bri":40}}` |
| Measure gas cylinder again | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"measure":"<MAC of the LevelControl>"}}` |
| Battery/power station output *(Beta)* | `{"to":"…","cmd":{"dev":"bms","id":"<MAC>","op":"out","ac":true,"on":false}}` |
| Diesel heater / cool box *(Beta)* | `{"to":"…","cmd":{"dev":"bms","id":"<MAC>","op":"heater","w":0,"v":1}}` (w: 0 = on/off, 1 = level, 2 = set point °C) or `"op":"fridge"` |
| Heater on the LIN bus *(Beta)* | `{"to":"…","cmd":{"dev":"heat","id":"<kind>","op":"heat","on":true,"t":21,"m":"<level>"}}`, also `"op":"water"` (`v`), `"vent"` (`v`), `"energy"` (`e`, `p`) |

**Replies from the satellite** – one line per device or connection, always ending with `end`:

```
{"sat":"Satellite-A1B2C3D4E5F6","type":"info","d":{"name":"Satellit Heck","fw":"0.2.10","chip":"ESP32-C3","uptime":812,"heap":141200}}
{"sat":"Satellite-A1B2C3D4E5F6","name":"Satellit Heck","type":"sensor","mac":"temp1","d":{"name":"Innen","kind":"temp","unit":"°C","ok":true,"value":21.4,"age":0}}
{"sat":"Satellite-A1B2C3D4E5F6","name":"Satellit Heck","type":"switch","mac":"switch1","d":{"name":"Deckenlicht","kind":"switch","ok":true,"on":true,"bri":40,"age":0}}
{"sat":"Satellite-A1B2C3D4E5F6","end":1}
```

| Field | Meaning |
|---|---|
| `sat` | ID of the satellite |
| `name` | display name of the satellite |
| `type` | `info`, `sensor`, `switch`, plus `truma`, `mopeka`, `victron`, `bms` (batteries, power stations, diesel heater, cool box, Bluetooth sensors) for Bluetooth devices the satellite collects, and `heat` for a heater on the LIN bus (`mac` = kind, e.g. `cpplus`) |
| `mac` | connection on the satellite (`tank1`, `temp2`, `analog1`, `tilt1`, `input1`, `switch1` …) or the MAC of the Bluetooth device |
| `d` | the values – the same fields as with MQTT and UDP |
| `d.kind` | `tank`, `temp`, `analog`, `tilt`, `input`, `switch` |
| `d.ok` | value present |
| `d.value` / `d.on` | reading or state (switch, input) |
| `d.bri` | dimmers only: brightness 1–100 % |
| `d.age` | age of the value in seconds when sent |

On `poll` the satellite sends **only what has changed**; every value at the latest every 30 seconds, the `info` line
every 60 seconds. If nothing changed, the reply consists of the `end` line only. With `"all":1` everything is sent –
the panel requests that on the first call and after a failure. A command (`cmd`) is answered the same way: the new
switch state is part of the reply and thereby the acknowledgement.

**Automatic discovery**
1. The panel sends `{"who":1}` – every second during the first 60 seconds after start and while the RS485 page is open
   in the editor, otherwise every 10 seconds.
2. Only satellites that have **not been called for 30 seconds** reply (new or lost ones).
3. Each one first waits a **random time of up to about 80 ms** and then sends its `info` line. If it sees someone
   else's line while waiting, it stays quiet until the next discovery call.
4. If two transmit at once anyway, the checksum is wrong and the panel drops the line – at the next discovery call
   both pick a new random delay.
5. The panel remembers the ID permanently and polls the satellite from then on.

**Timing and failures**

| What | Value |
|---|---|
| poll interval per satellite | about 0.5 s |
| panel waits for the first character | 250 ms |
| longest gap between two lines of a reply | 120 ms |
| longest reply | 3 s |
| "not reachable" after | 3 polls without a complete reply |
| unreachable satellites | one attempt every 10 s |
| command without acknowledgement | up to 3 attempts, commands take priority over polls |

**Your own device on the bus:** it is enough to answer `who`, `poll` and `cmd` with your own ID, to ignore lines with
`"sat"` and to finish every reply with `{"sat":"<ID>","end":1}`. The ID must not start with `Display-`.

#### 🧪 Firmware over the cable and automatic baud rate *(theory only – never tested!)*

> ⚠️ **Warning: everything in this section is only a theoretical updater so far.** The code is written, but it has not
> run on a single real device yet – neither on the panel nor on a satellite. **We still have to test it.** If you try it: please only with a satellite you can
> reflash over USB if needed, and report results on Discord or as an issue.

This is how it is meant to work:

- **Update to one satellite only:** under Settings → RS485 every satellite gets a "Firmware" button. Every line of the
  transfer carries the ID of that one satellite (`"to"`) – the others on the cable do not flash along.
- **Checks:** the panel only accepts satellite firmware (tag `SOC-FW-TAG:sat:<chip>` in the image). The satellite checks
  chip, firmware kind and MD5 checksum again. Only then does the new firmware start.
- **Small cable updater:** satellites with 4 MB flash get a new layout (firmware 3648 KB + updater 384 KB). The updater
  only speaks over the cable (no Wi-Fi, no Bluetooth) and uses the satellite's cable settings. If the update fails, the
  satellite stays in the updater and waits for another attempt. If the firmware crashes three times in a row shortly
  after starting, the updater starts as well. Everything else (Wi-Fi, Bluetooth) still needs USB.
- **Once over USB first:** the new layout has to be flashed completely over USB once (erases the settings). For now it
  only exists for the ESP32-C3.
- **Automatic baud rate:** satellites find the rate by themselves (921600, 460800, 230400, 115200). The "Test baud
  rate" button tries the higher rates for 30 seconds each and keeps the fastest one that runs cleanly. Every hour the
  panel checks at 115200 whether a satellite has fallen back, and then switches everyone one step slower; the same
  with more than 5 % errors. Above 115200 only with a converter that can do it (many with automatic direction control
  only manage 115200).

#### 📶 External Bluetooth module (radio over a cable) *(beta)*

A small ESP32 becomes the Bluetooth radio of the panel. The panel sends all Bluetooth commands (HCI) over a plain RX/TX
line to the module, the module does the radio work and sends the answers back. Scanning **and** connections
(batteries, Truma, Hymer, Victron, sensors) run through it, all devices stay set up in the panel. The panel's own radio
stays off: on the P4 the C6 radio chip has all its airtime for Wi-Fi, on the S3 the built-in Bluetooth part does not
start at all and frees its memory.

- **Module:** ESP32-C3 Super Mini with the "BT module" firmware – online flasher → Satellites and accessories →
  "Bluetooth module ESP32-C3 Super Mini". On the P4 the ESP32-H2 module in the Zigbee slot works too: the firmware
  "Radio module ESP32-H2" (1.1.0 or newer) contains Zigbee **and** Bluetooth, the panel switches the module itself after
  the restart (then without Zigbee; paired Zigbee devices stay stored in the module). Back: BT module off, restart.
- **Wiring:** panel RX pin to module TX, panel TX pin to module RX, plus GND and 3.3 V. No converter, fixed 460800
  baud. Which GPIOs are free depends on the panel (CrowPanel 7" P4: IO53/IO54 of the expansion header).
- **Pins on the module:** RX 20 / TX 21 by default. Others via the module's USB console: `pins RX TX` (e.g.
  `pins 4 3`), plus `status` and `debug 0/1/2`.
- **Switching on:** editor → Settings → RS485 → "External Bluetooth module": enter the panel pins (on the P4 with an H2
  the "H2 slot" button), switch on, restart the panel. The status shows "Connected – UART…" and the packets. Switch off
  + restart = the panel uses its own radio again.
- **Pairing:** the module has a different Bluetooth address than the panel. Batteries with a stored pairing re-pair by
  themselves after switching; other paired devices (e.g. Hymer, iNet X) may need to be paired once more.
- **Status:** tested on the CrowPanel 7" P4 with the C3 (scanning, battery with PIN pairing, switching). S3 panels, the
  round panel and the H2 module are not tested yet – please report on Discord or as an issue.

#### 📜 What the panel sends in "Modbus RTU" mode

Standard Modbus RTU, 9600 baud 8N1, CRC-16/Modbus checksum (low byte first). Commands and registers follow Waveshare's
public documentation; `AA` is the board's address.

| Purpose | Request (hex, without checksum) | When |
|---|---|---|
| Read software version | `AA 03 80 00 00 01` | search on address 1 (every 3 s), check after changing the address |
| Find the channel count | `AA 01 00 00 00 NN` with NN = 32, 16, 8, 4, 2, 1 | once per new board – the largest count without an error reply wins |
| Set address | `01 06 40 00 00 AA` | new board from address 1 to the next free one (2–8) |
| Read relay states | `AA 01 00 00 00 NN` | every 2 s per board, unreachable ones every 10 s |
| Switch a relay | `AA 05 00 KK FF 00` (on) / `AA 05 00 KK 00 00` (off), KK = channel from 0 | on demand, then the states are read back as a check (up to 3 attempts) |

A board's relays appear as `satio:RS485/switch<n>` with n = (address − 2) × 32 + channel + 1.

Diagnostics: serial command `rs485` (valid and corrupted replies, devices found). API `/api/rs485`.
Remove from the build: `-DWITH_RS485=0`. Satellite protocol: header of [`src/sat_proto.h`](https://github.com/cyclemat/simple-open-camper/blob/main/src/sat_proto.h).

#### 🔋 "Battery (BMS)" mode *(beta, not tested on any battery)*

- One battery per port, on its RS485 or UART socket: **JBD** (Xiaoxiang, many batteries with the "Smart BMS" app),
  **Daly** (Daly's RS485 adapter) or **JK BMS** (RS485/GPS port, protocol "4E 57"). Both ports may run in battery mode
  at the same time – that gives you two batteries.
- The panel tries the protocols by itself (JBD and Daly at 9600 baud, JK at 115200 baud) and then polls every 5 s.
  "Status" shows which battery was found. Leave the baud rate at "Default" unless the battery has been changed.
- Then **Batteries → Search**: the battery shows up as "JBD an RS485 1" (or Daly/JK) – add it like a Bluetooth
  battery. Shown are charge level, voltage, current, power, temperature, cycles, capacity, remaining time, cell
  voltages, charge/discharge enable and alarms.
- Read-only. If nothing comes: swap A and B; no other device (e.g. an inverter) may poll the same socket of the battery.
- Protocol details: [`docs/protokolle/rs485_akku.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/rs485_akku.md).

### 🔌 CAN bus

Own page: **[CAN bus](EN-CAN-Bus)**.

---

← Back to the [start page](EN-Home)
