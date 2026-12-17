# 🎙️ Capturing vehicle CAN: finding your own signals

Guide to the **capture assistant** of [vehicle CAN](EN-Vehicle-CAN) · Status: *beta, not tested on any vehicle* ·
since 0.2.47

No file for your vehicle, or the file does not fit? Then the panel finds on/off signals by itself: you briefly record
the **idle** state, perform an **action** (e.g. open the driver door), **undo** it (close the door) – and the panel shows
the bits that changed exactly with it. One click saves them on the SD card. The panel **only listens** and never sends
anything on the vehicle bus.

**What the assistant finds:** ignition, engine running, all doors and flaps, central locking, handbrake, reverse gear –
anything that is **on or off**.
**What it does not find:** values like engine speed, speed, fuel or temperature (see below).

## 1. Preparation

**Hardware** (as for [vehicle CAN](EN-Vehicle-CAN#what-you-need)):

- CAN transceiver on two free panel pins; enter the pins under **Settings → RS485 / CAN** and switch the CAN bus on.
  Vehicle CAN itself does not need to be on for the assistant.
- **No 120 Ω termination** on the transceiver module (remove it or open the jumper).
- Connect panel ground to vehicle ground (OBD pin 4 or 5).
- SD card in the panel – the result is stored there (`/panel/fahrzeug/eigene.txt`).

**Find the right bus.** Doors, ignition and lights usually run on the **body/comfort CAN**, not on the powertrain CAN.
Typical places at the OBD socket:

| OBD pins | What is often there |
|---|---|
| 6 (H) / 14 (L) | powertrain CAN 500 kbit/s; on older vehicles (e.g. Ducato X250) also the body CAN |
| 3 (H) / 11 (L) | Ford MS-CAN 125 kbit/s (body) |
| 1 / 9 | Fiat/Stellantis body CAN 50 kbit/s (many Ducato from Euro 5) |
| 12 / 13 | further CAN buses on some makes |

Measuring with a multimeter (ignition off): about **60 Ω** between H and L = high-speed bus (usually powertrain);
**high resistance** = often a low-speed body bus (a TJA1055 is more robust there than a SN65HVD230). If nothing arrives at
the OBD socket while parked, a **gateway** probably blocks it – tap behind the gateway (radio connector, instrument
cluster, steering column, the gateway itself).

> **Safety:** do everything while parked, handbrake on. Do not operate the panel while driving. Do not cut wires – tap
> connectors or an OBD plug are enough. Keep the starter battery in mind with the ignition on for a long time.

## 2. Find the bit rate

Web interface → **Settings → Vehicle → Vehicle CAN**, section **Capture assistant**:

1. Ignition on (then the bus is surely awake).
2. **Find bit rate**. The panel tries 500, 250, 125, 100, 50 and 1000 kbit/s in turn (~1.5 s each) and takes the first
   one with clean messages. "No bit rate fits": bus asleep, CAN-H/CAN-L swapped, ground missing or wrong place.
3. The bit rate found is then used under **Bit rate** ("as type or found"). If you know it, you can also select it.

## 3. Record a signal

Example driver door:

1. **Looking for:** choose "Driver door".
2. All doors closed, ignition on. **Start: record idle** and **do nothing for at least 10 s** (touch nothing, no
   lights). During this time the panel learns which bits change by themselves (counters, checksums, sensors) – they are
   ignored later. Longer is better, 20–30 s do no harm.
3. Press **Action**, **open the driver door**, wait a few seconds and – **with the door still open** – press **Done**.
   At this moment the panel stores the "action" state.
4. **Close the door again**, wait a few seconds, press **Done** again.
5. The panel shows the **candidates**: bits that changed with the action and went back afterwards, e.g.
   `0x3DB · Byte 3 · Bit 2 · = 1`.
6. **Apply as "Driver door"** on the right candidate – done. The panel writes the line to
   `/panel/fahrzeug/eigene.txt` (type "Eigenes Fahrzeug", manufacturer "Eigene Fahrzeuge").
7. Above under vehicle CAN choose manufacturer **"Eigene Fahrzeuge"** and type **"Eigenes Fahrzeug"**, save – and open
   and close the door again: "Driver door open/closed" must follow in the value list.

Then the next signal the same way (passenger door, sliding door …). Each new "Apply" adds to `eigene.txt`; a point that
already exists there is replaced.

### The action must create the state the point means

What is stored is "value during the action = **on**". So always record this way round:

| Point | Idle | Action | Undo | Tip |
|---|---|---|---|---|
| doors, sliding door, tailgate, bonnet | all closed, ignition on | open | close | cross-check against the other doors (see below) |
| ignition | bus awake (door open/close or key fob), ignition **off** | ignition on | ignition off | be quick – many buses fall asleep ~1 min after ignition off |
| engine running | ignition on, engine off | start engine | stop engine | alternatively "engine running" follows from engine speed (> 300) |
| handbrake | ignition on, handbrake **released** (secure the vehicle: gear/chock) | apply | release | |
| reverse gear | ignition on, engine off, clutch pressed | select reverse | neutral | automatic: only as the vehicle manual allows |
| central locking locked | unlocked | lock with the key fob | unlock | locking often puts the bus to sleep – then it does not work |

### Several candidates?

Often other bits change with the door too: **interior light**, door warning in the cluster, "some door open". How to
find the right one:

- **Cross-check:** do the same recording with **another door**. A bit that appears for both is a collective signal
  ("a door is open") or the interior light – the one you want only appears for the driver door.
- **Switch off the interior light** (switch on the roof light) and record again – the light bit disappears.
- On **"Very many candidates"** or **"No bit found"**: record a longer idle, do the action more calmly (no lights or
  indicators at the same time), or the signal is on another bus.
- Candidates in **the same message** (same ID) as doors already found are usually the right ones.

### Limits of the assistant

- It only evaluates messages that were **already sent during idle**. If a message only appears with the action (e.g.
  the parking sensors with reverse gear), it cannot find it.
- It keeps up to 512 different IDs and shows at most 24 candidates.
- The capture memory (~23 KB) is only used while the assistant runs; **Cancel** frees it.

## 4. Values (engine speed, speed, fuel …)

Values change all the time – the assistant cannot tell them from counters. Options:

- Look in **open projects** for your vehicle (opendbc, GitHub search "<vehicle> CAN bus ID") and write the line into the
  file by hand. Format: see the
  [folder's README](https://github.com/cyclemat/simple-open-camper/tree/main/FahrzeugSD_Files#english). Mind the
  licence: bit positions are knowledge, nothing else is copied.
- Capture with a **USB-CAN adapter on a PC** (e.g. CANable with SavvyCAN) and look for the value that changes with
  engine speed/speed.

Example value line (engine speed = byte 6 × 32):

```
S|drehzahl|04214001|48|8|i|32|0
```

## 5. Check and adjust the result

`eigene.txt` is a plain text file (put the SD card into a PC):

```
# Mit dem Mitschnitt-Assistenten angelegt (Simple Open Camper). Von Hand aenderbar.
H|Eigene Fahrzeuge
T|eigene|Eigenes Fahrzeug|500|Mit dem Mitschnitt-Assistenten angelegt
S|tuer_fl|3DB|26|1|i|=1
S|tuer_fr|3DB|27|1|i|=1
```

- Door shows the wrong way round → change `=1` to `=0`.
- Vehicle name → change the third column of the T line.
- Several vehicles → copy the file (e.g. `my-ducato.txt`), adjust the `H|` line and the type key.
- The panel rebuilds the index (`.idx`) by itself after every change.

## 6. Share your results

If you found signals, you help everyone with the same vehicle: please send them as an
[issue "Vehicle signals"](https://github.com/cyclemat/simple-open-camper/issues/new?template=fahrzeug-signale.md) – with
**vehicle, model year, engine/gearbox**, **tap location** (e.g. OBD pin 6/14), **bit rate** and the **S lines** from
`eigene.txt`, plus a short note how you checked them. They will be added to the manufacturer files.

## Serial (without web interface)

On the serial console (USB) with the command `fahrzeug`:

```
fahrzeug suche             find bit rate, then "fahrzeug" shows the result
fahrzeug ruhe [kbit]       record idle (e.g. "fahrzeug ruhe 50"), do nothing for at least 10 s
fahrzeug aktion            now perform the action (open the door) ...
fahrzeug fertig            ... and confirm with the door still open; then close it and again:
fahrzeug fertig            -> list of candidates, numbered from 1
fahrzeug speichern tuer_fl 1   save candidate no. 1 as driver door in eigene.txt
fahrzeug stopp             stop the assistant
```

Points: `zuendung` (ignition), `motor` (engine running), `tuer_fl`, `tuer_fr`, `tuer_hl`, `tuer_hr` (doors),
`schiebe_l`, `schiebe_r` (sliding doors), `heck` (tailgate), `haube` (bonnet), `verriegelt` (locked), `handbremse`
(handbrake), `rueckwaerts` (reverse).

---

← Back to [vehicle CAN](EN-Vehicle-CAN) · [Home](EN-Home)
