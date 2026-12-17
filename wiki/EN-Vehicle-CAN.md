# 🚗 Vehicle CAN: doors, ignition, engine

**Settings → Vehicle** (editor: tab Vehicle, section “Vehicle CAN”) · Status: *beta, not tested on any vehicle* ·
Connection: CAN bus · since 0.2.47 · panels, since 0.2.48 satellites too ([see below](#on-a-satellite-since-0248)) · not Victron Edition

The panel **listens** to the CAN bus of the base vehicle: ignition, engine running, doors, sliding doors, tailgate,
bonnet, central locking, handbrake, reverse gear and a few values (engine speed, speed, fuel, odometer, outside and
coolant temperature, vehicle voltage). It **never sends** anything on the vehicle bus – the CAN controller runs in pure
listen-only mode (it does not even acknowledge messages).

The values appear like the ports of a satellite called **“Fahrzeug”**: as tiles, in rules and as sensors in the
[alarm system](EN-Alarm-System) (open door = sensor triggered).

## What you need

- A panel with a CAN port (see [CAN bus](EN-CAN-Bus)): a 3.3 V CAN transceiver, e.g. **SN65HVD230**, on two free pins.
  For the Ducato body CAN a TJA1055 is better (see below).
- An **SD card** in the panel with the vehicle files (see below).
- The tap on the vehicle: CAN-H and CAN-L plus ground. **No termination resistor** (the bus has its own) – on modules
  with a fitted 120 Ω resistor, remove it or open the jumper.

> **Important:** the panel's CAN port then belongs **to the vehicle alone**. A [battery on the CAN bus](EN-Battery-CAN-Bus)
> or [RV-C](EN-Vehicle-RV-C) at the same time is not possible – those are different wires and the panel has only one
> CAN port. Alternative: vehicle CAN on a [satellite](#on-a-satellite-since-0248) – then the panel's CAN port stays
> free.

### Where to tap?

| Location | Advantage | Drawback |
|---|---|---|
| OBD socket (pin 6 CAN-H, pin 14 CAN-L, pin 5 ground) | easy to reach | on many newer vehicles a **gateway** blocks it – nothing or only diagnostics arrives there |
| behind the gateway (comfort/body CAN, e.g. at the gateway, the steering lock or the camera) | door signals run there | remove trim, find the wires |

Each type's hint line (shown below the type selection) tells which bus the signals come from.

## Files on the SD card

Which CAN message means what is stored in text files – **one per manufacturer**, containing its types/platforms.
They are in the repo folder
[FahrzeugSD_Files](https://github.com/cyclemat/simple-open-camper/tree/main/FahrzeugSD_Files).

1. Copy all `.txt` files from the folder to the SD card into **`/panel/fahrzeug/`**. The panel creates the folder at
   start-up (with a short `LIESMICH.txt`) when a card is inserted.
2. The panel only reads the block of the selected type and creates an index (`.idx`) next to each file for it – like
   the Truma error texts. The rest of the file costs no RAM. If a file changes, the index is rebuilt.

| File | Manufacturer | Types |
|---|---|---|
| `fiat.txt` | Fiat Ducato, Citroën Jumper, Peugeot Boxer | X290 (2014 – approx. 2021), X250 (2006 – 2014) – see below |
| `vw.txt` | VW, Audi, Seat, Skoda, Cupra | MQB, MLB, PQ |
| `ford.txt` | Ford | CGEA 1.2 body CAN (125 kbit/s), newer platform HS-CAN |
| `psa.txt` | Peugeot, Citroën, DS, Opel | AEE2010 / EMP2 (incl. Expert/Jumpy/Proace from 2016) |
| `mercedes.txt` | Mercedes-Benz | E-Class W212 |
| `toyota.txt` | Toyota, Lexus | powertrain CAN, iQ |
| `hyundai-kia.txt` | Hyundai, Kia | C-CAN from approx. 2015, i30 (2014) |
| `bmw.txt`, `mazda.txt`, `volvo.txt`, `mg.txt`, `jeep-chrysler.txt`, `byd.txt`, `tesla.txt` | | one or two types each |

The signals come from [opendbc](https://github.com/commaai/opendbc) (MIT licence, licence text in the folder) and are
**unverified**. For the typical motorhome base vehicles there is no data there – except the Ducato (`fiat.txt`, see
below). For **Mercedes Sprinter, Ford Transit, Renault Master, Iveco Daily** use the capture assistant.

### Fiat Ducato, Citroën Jumper, Peugeot Boxer

The three are identical and share the same Fiat electronics (not the PSA platform in `psa.txt`). `fiat.txt` was
transferred by hand from two projects that only listened on their own vehicle and checked every signal:
[rene-o/x290-body-can](https://github.com/rene-o/x290-body-can) (Jumper 2018, MIT, signal map CC BY 4.0) and
[danderik88/fiat-ducato-x250-wican](https://github.com/danderik88/fiat-ducato-x250-wican) (Ducato 2009, MIT). It has
not yet been tried with Simple Open Camper itself.

| | X290 (2014 – approx. 2021) | X250 (2006 – 2014) |
|---|---|---|
| Bus | body CAN, 50 kbit/s, 29-bit IDs | body CAN, 50 kbit/s, 11-bit IDs |
| Ignition | ✓ | – (not known) |
| Doors | driver, passenger, sliding door, rear doors separately | only a collective "a door is open" (shown as driver door) |
| Handbrake, reverse gear | ✓ (reverse only with rear parking sensors) | ✓ |
| Engine speed, speed, odometer, coolant | ✓ | ✓ |
| Fuel | % | litres |
| Outside temperature, starter battery | ✓ | starter battery |
| Bonnet, central locking | – (not on this bus according to the source) | – |

What you need to know:

- **Tap:** OBD socket. On the 2009 X250 and the source's 2018 Jumper the body CAN is on **pins 6/14**, on many
  Euro 5 / X290 vehicles on **pins 1/9** (6/14 is then the 500 kbit/s powertrain CAN). If in doubt, measure: about
  60 Ω between the pins = powertrain CAN; high resistance = body CAN. Or just try both and watch "matching". Other
  places: radio connector (blue CAN-H, white CAN-L).
- **Transceiver:** the body CAN is a "fault-tolerant" low-speed CAN (ISO 11898-3). A **SN65HVD230** listened fine in
  the source as long as both wires are intact. A **TJA1055** is more robust. Be sure to remove the **120 Ω
  termination** on the module.
- **Sleep:** the X290 wakes with a door or the key fob and sleeps about 55 s after ignition off. On the source's X250
  the bus was completely silent without the key – doors of a parked vehicle are probably not readable there (matters
  for the alarm system).
- **From approx. 2021 ("Ducato 8"):** security gateway at the OBD and different IDs – no data for that yet.

The file format is described in the
[folder's README](https://github.com/cyclemat/simple-open-camper/tree/main/FahrzeugSD_Files#english).

## Setup

1. Under **Settings → RS485 / CAN** enter the CAN pins (the bit rate there does not matter, vehicle CAN uses the
   type's).
2. **Settings → Vehicle → Vehicle CAN**: switch on (also switches the CAN bus on), choose **manufacturer** and **type**,
   **Save**.
3. Ignition on. After a few seconds “Status” should read “receiving”, “Messages” counts up and “matching” shows how
   many belong to the type. The values are listed below.

**Bus asleep:** if no message arrives for three seconds, the vehicle is asleep. Ignition, engine and reverse gear then
count as off, doors keep their last state (shown as “Bus asleep – last state”).

## On a satellite (since 0.2.48)

Satellites (ESP32, ESP32-C3, C3 with OLED, C6, S3 – not the CYDs and not the 16-relay board) can do vehicle CAN too –
handy when the satellite sits close to the OBD socket or tap and the panel far back in the living area. The satellite
**only listens**, just like the panel, and **passes the values on to the panel**: they appear in the device list under
the satellite as its own points (`input201`… for ignition, doors …, `analog201`… for engine speed, speed …,
`temp201`/`temp202` for outside and coolant temperature) – for tiles, rules and the [alarm system](EN-Alarm-System),
via MQTT, UDP, RS485 or Bluetooth like all satellite values.

- **Wiring:** a 3.3 V CAN transceiver (e.g. SN65HVD230) on two free GPIOs: **CRX → RX pin**, **CTX → TX pin**, 3V3 and
  GND from the satellite, CAN-H/CAN-L to the tap (no termination resistor, see above).
- **No SD card needed:** the manufacturer files from `FahrzeugSD_Files/` are built into the satellite firmware. Own
  signals from the capture assistant are stored in the satellite's settings memory (manufacturer “Eigene Fahrzeuge”,
  vehicle “Eigenes Fahrzeug”).
- **Setup:** satellite web interface → card **“Fahrzeug-CAN”**: enter RX/TX, switch on, choose manufacturer and
  vehicle, **Speichern** (save). Status and values are shown below.
- **Capture assistant:** in the same card, steps as described below (quiet → action → undo → apply). Saved pins are
  enough, it does not need to be switched on. It uses ~11 KB of RAM on the satellite, only while it runs.
- **Via Bluetooth** only state and value reach the panel; units of engine speed, speed and odometer are missing
  there – via Wi-Fi (MQTT/UDP) or RS485 everything arrives.

## Capture assistant (own vehicle)

> **Detailed guide with tips for each signal:** [Capturing vehicle CAN](EN-Vehicle-CAN-Capture)

For vehicles without a file – or when the file does not fit – the assistant finds on/off signals by itself:

1. Choose **Looking for**, e.g. “Driver door”. Bit rate: “as type or found” or fixed; unknown → **Find bit rate**
   (tries 500, 250, 125, 100, 50 and 1000 kbit/s).
2. **Start: record idle** – do nothing on the vehicle for a few seconds. Bits that change by themselves (counters,
   checksums) are ignored.
3. **Action** – open the door, then **Done**.
4. Close the door again, then **Done**.
5. The panel shows the bits that changed exactly with the action and went back afterwards (ID · byte · bit · value).
   **Apply** writes them to `/panel/fahrzeug/eigene.txt`, type “Eigenes Fahrzeug”. If there are several candidates,
   one often belongs to the interior light – if in doubt, compare with another door.
6. Then choose manufacturer “Eigene Fahrzeuge” and type “Eigenes Fahrzeug”.

The assistant cannot find values (engine speed, speed, fuel …) – those have to be entered in the file by hand.
The capture memory (~23 KB in PSRAM) is only used while the assistant runs.

**Share results:** if you found signals for your vehicle, please send the lines from `eigene.txt` as an
[issue "Vehicle signals"](https://github.com/cyclemat/simple-open-camper/issues/new?template=fahrzeug-signale.md) (with
vehicle, model year and tap location) – they will be added to the files for everyone.

### Serial (without web interface)

The same works on the serial console (USB) with the command `fahrzeug`:

| Command | Effect |
|---|---|
| `fahrzeug` | status, values, assistant |
| `fahrzeug suche` | find bit rate |
| `fahrzeug ruhe [kbit]` | record idle (optionally with a fixed bit rate) |
| `fahrzeug aktion` / `fahrzeug fertig` | action started / undone |
| `fahrzeug speichern <point> <no.>` | save candidate no. as point in `eigene.txt` (no. from 1, e.g. `fahrzeug speichern tuer_fl 1`) |
| `fahrzeug stopp` | stop the assistant |

## Troubleshooting

| Display | Cause / fix |
|---|---|
| “CAN bus is off” | enter the CAN pins under RS485 / CAN |
| “No SD card” / “File missing on the SD card” | insert card, copy files to `/panel/fahrzeug/` |
| “No messages received yet” | ignition on? CAN-H/CAN-L swapped? let it find the bit rate |
| messages yes, “matching” 0 | different bus (gateway) or different type – use the assistant |
| door shows the wrong way round | invert the condition in the file (`=1` ↔ `=0`) |

---

← Back to [Vehicle](EN-Vehicle) · [Home](EN-Home)
