# Fridge

**Settings → Fridge** on the panel and in the editor · search and add in the editor under
**Settings → [Bluetooth search](EN-Bluetooth-Search)**, on the panel under Settings → Cool box → Search cool box

> **Absorption fridge not cooling well in summer?** Causes, ventilation, fans and practical tips:
> **[Sensors → Fan → Absorption fridge](EN-Sensors#absorption-fridge-why-the-fan-helps)**.

### 🧊 Fridge *(beta, untested)*

- Compressor fridges with the **Alpicool / Car Fridge Freezer** and **IceCube / Plug-in Festivals** apps, also Bodega,
  Brass Monkey and others (names WT-…, A1-…, AK1/2/3-…), single and dual zone.
- Set up in the [Bluetooth search](EN-Bluetooth-Search) (editor) or on the panel under **Cool box → Search cool box**, shows up as "Kühlbox". On the first connection you may have to
  press the **settings button on the fridge**. Close the app first – while it is connected the fridge talks to nobody else.
- Tile: inside temperature large, target below (second zone next to it).
- **Control:** long-press the tile → **on/off**, **target ±** per zone. Settings are always written from the last read
  state, nothing is guessed; reset is never sent.

### 🧊 Truma Cooler C44 / C69 *(beta, untested)*

- Truma compressor cool boxes with Bluetooth: **C44** (one zone) and **C69** (two zones).
- **Connection:** Bluetooth only, no wires. Power the box from 12 V or its power supply as usual; the panel has to be
  within radio range (usually fine inside the vehicle, metal walls make it tight).
- **Setup:** editor → Settings → **[Bluetooth search](EN-Bluetooth-Search)** → "Search Bluetooth devices". The box's
  Bluetooth name is not known for sure: if it does not show up under "Cool box", pick the device with the strongest
  signal (services `FFF0`) under **Unrecognised Bluetooth devices nearby**, choose **Truma Cooler C44** or **C69** and press **Add**. Close the Truma app first.
- **Control:** long-press the tile → **on/off**, **target ±** (−22 … +10 °C) per zone. The panel sends a new target
  only while the box is on (otherwise the box opens its temperature input and ignores the switch-on).
  On the C44 the panel switches turbo off after switching on.
- Polled every 10 s, the box is free in between.

### 🧊 Dometic CFX3 / CFX5 *(beta, untested)*

- Dometic compressor cool boxes with Bluetooth: **CFX3** (name "CFX3…") and **CFX5**, single and dual zone.
- **Connection:** Bluetooth only. The box needs pairing and talks to one device only – disconnect the Dometic app.
- **Setup:** on the box, **start Bluetooth pairing** in the menu (the icon blinks for about a minute), then **Add** it in the
  **[Bluetooth search](EN-Bluetooth-Search)** (on the panel: Cool box → Search cool box). If the box is not recognised,
  assign **"Dometic CFX3 / CFX5"** by hand in the Bluetooth search under **Unrecognised Bluetooth devices**. After a disconnect a CFX3 stays invisible for about a minute.
- **Control:** long-press the tile → **on/off** (whole box), **target ±** per compartment. The box stays connected,
  changes made on the box arrive immediately.

### 🧊 Engel MT35 / MT45 *(beta, since 0.2.28, untested)*

- **Engel** compressor cool boxes with Bluetooth (the reference project only tested an MT45F; other models with the same
  protocol should work). Detected by Bluetooth service 0x1000 or "ENGEL" in the name.
- **Connection:** Bluetooth only, no pairing, no PIN. Disconnect the Engel app first.
- **Setup:** **[Bluetooth search](EN-Bluetooth-Search)** → **Add** (on the panel: Cool box → Search cool box; otherwise
  assign **"Engel MT35 / MT45"** by hand in the Bluetooth search under **Unrecognised Bluetooth devices**).
- **Display:** actual and target temperature, compressor running (tile "on"), supply voltage. **Control:** target
  −20 … +10 °C. **On/off is not possible via Bluetooth** (the box has no such command).
- The panel connects briefly every few seconds, waits for the box's next status frame and disconnects again.
  Protocol: [docs/protokolle/engel_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/engel_ble.md).

### 🧊 Iceco *(beta, since 0.2.55, untested)*

- **Iceco** compressor cool boxes with Bluetooth (single and dual zone). Detected by the advertised name
  "SimpleBLEPeripheral" with Bluetooth service FFF0. Protocol knowledge from
  [HA-Iceco-Integration](https://github.com/jeremyroe/HA-Iceco-Integration) (MIT).
- **Connection:** Bluetooth only, no pairing, no PIN. **Disconnect the Iceco app first** – the box accepts only one
  connection.
- **Setup:** **[Bluetooth search](EN-Bluetooth-Search)** → **Add** (on the panel: Cool box → Search cool box; otherwise
  assign **"Iceco"** by hand in the Bluetooth search under **Unrecognised Bluetooth devices**).
- **Display:** actual and target temperature per zone, on/off, ECO, supply voltage. **Control:** on/off and target
  −22 … +10 °C.
- **Important:** merely connecting switches a box that is off back on. The panel therefore stays connected; to keep the
  box off, remove it on the panel or turn off the panel's Bluetooth.
- ECO/MAX might be shown the wrong way round (the reference project contradicts itself) – please report.
  Protocol: [docs/protokolle/iceco_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/iceco_ble.md).

### 🧊 Fridge on the CI-BUS – Dometic and Thetford *(beta, since 0.2.66, untested)*

The **CI-BUS** (CIVD standard) is a LIN bus (12 V, 19200 baud) used in many caravans and motorhomes by the onboard panel
to control the fridge. The panel has a **separate port** for it – **next to** the wired heater (Truma CP Plus / Combi,
Alde). **Both run at the same time**: each on its own serial interface (UART) with its own pins and its own LIN module.

| Fridge | Display | Control |
|---|---|---|
| **Dometic RC10 / RCL10.4** (compressor) | on/off, supply (230 V / 24 V / 12 V), mode, cooling level 1–5, compressor running, door open, fault with code (W04, W10 …) | on/off, cooling level 1–5, normal/silent/turbo – only with **"Allow switching"** |
| **Dometic RM / RML 10.4T** (absorption) | on/off, energy (auto/gas/12 V/230 V, with auto the source in use), cooling level, door open, door frame heater, fault (12 V line disconnected, no gas …) | on/off, energy, cooling level 1–5 – only with **"Allow switching"** (layout from an unverified list) |
| **Thetford N3000 / N4000 / T2000** (absorption) | on/off with energy source (auto, gas, 12 V, 230 V, night), cooling level (T2000 also freezer), D+, mains and supply voltage, fault | no |

The values appear in the device list under **"Dometic"** or **"Thetford"** and can be placed on tiles. None of these
fridges reports the **inside temperature** on the CI-BUS (use a temperature sensor for that).

**Other devices on the CI-BUS:** on the same port the panel can also listen to more devices – switch each
on under "Other devices on the CI-BUS", even without a fridge (device "No fridge (other devices only)"):

| Device | Display (device list) |
|---|---|
| **Dometic inverter** | on/off, mains OK, bypass, load %, current, input voltage (scaling uncertain), fault with reason (under-/overvoltage, overload, overtemperature …) |
| **Dometic solar controller** | on/off, voltage, current, power, phase (bulk/MPPT, absorption, float, desulfation), reduced, fuse/fault |
| **Dometic charger** | charging, silent, reduced, fault, charge current |
| **Dometic air conditioner** | on/off with mode, fan and sleep mode (temperature only as raw value – the sources contradict each other). **Captures wanted**, see below |
| **Truma Aventa / Saphir** (AC on the CI-BUS) | under **"Truma CI"** and as the climate tile **"Truma Klima (CI-BUS)"**: on/off, mode (ventilate/cool/heat/auto), fan, room temperature, target, light %, fault – **controllable** with "Allow switching" |

The panel **deliberately does not send** settings and protection limits to the inverter and charger (that would bypass
protective functions). The Dometic air conditioner stays display only (contradicting sources). **Thetford only runs on
its own** on the CI-BUS.

> **🎙️ Captures wanted – Dometic air conditioner on the CI-BUS:** for the Dometic air conditioner the known sources do
> not fit together (target temperature and fan), so it cannot be controlled yet. If you have one and can connect a LIN
> module: **[diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/)** → bus capture → **CI-BUS**
> (up to 0.2.65: **LIN** at **19200 baud**), enter the RX pin of the LIN module, start the capture and then change
> **one after another** on the original control panel or remote: on/off, every mode, every fan level, target
> temperature in 1 °C steps (e.g. 18 → 22 → 26 °C), sleep mode, light. Write down what you changed when (time or
> order) and send the report on Discord or as a GitHub issue. Listening also works while the panel polls the CI-BUS
> itself; another control panel may run the bus meanwhile.

**Detect device on the bus:** the button under "Fridge on the CI-BUS" (or the serial command `cibus scan`) asks via LIN
diagnostics who is on the bus and shows supplier, function and variant – e.g. "Dometic · Compressor fridge
(RC10/RCL10.4)" or "Truma · Aventa Comfort". This only works when no other control panel runs the bus; not every
device answers.

**What you need:** a **LIN module** (e.g. the green TJA1021 breakout, [on Amazon](https://link.amazon/B0iOdFabL)) – the same as for the heater.
Connecting heater **and** fridge needs **two modules**.

![CI-BUS and Truma LIN at the same time: two LIN modules on the panel](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/cibus_lin_anschluss.svg)

```
CI-BUS (fridge)           LIN module 2 (TJA1021)       Panel (ESP32)
CI-BUS ────────────────── LIN              TXD ─────── TX pin (UART B)
Ground ────────────────── GND              RXD ─────── RX pin (UART B)
+12 V (supply) ────────── VBAT             GND ─────── GND
                                           SLP/EN ──── enable pin or fixed 3.3 V

Truma / Alde (LIN)        LIN module 1     TXD/RXD ─── TX/RX pin (UART A, wired heater)
```

- **Who runs the bus?** If an onboard panel is already master (Truma CP Plus CI, Hobby, Toptron …), the panel **only
  listens** (display yes, switching no) – leave the master jumper on the module **open**. If there is no other control
  panel, the panel polls the fridge every second itself – then set the **master jumper** or **1 kΩ** between LIN and
  VBAT on the module. Without a master a Dometic fridge shows **"W04"**.
- On the Dometic fridge, **enable CI-BUS control** in its menu (otherwise it does not answer).
- Connect **only one fridge** to the CI-BUS (Dometic and Thetford use the same identifier).
- **Setup:** Settings → **Gas/Heating** → **"Fridge on the CI-BUS"**: device, interface, RX/TX pin and enable pin
  (-1 = always on). The interface must be a **different** one than for "Wired heater" – the panel checks this. If
  Thetford used to be set up under "Wired heater", the panel takes over the setting automatically on the first start
  with 0.2.66; the heater interface is free again afterwards.
- **Allow switching** (Dometic RC10, RM/RML and Truma air conditioner): switch under "Fridge on the CI-BUS", with a
  confirmation – one permission for all switchable devices on the CI-BUS. Only works
  when the panel itself is master. The panel sends the command like the original control panel (RC10: twice with the
  apply flag, then without; RM: twice, setting the fridge clock to the panel clock) and checks the reported state to
  see whether the fridge took it – otherwise up to three times, then the note "The fridge did not accept the command".
  On the RM, choosing an energy source switches the fridge on. The Truma air conditioner gets mode, target, fan and
  light the same way (twice, then checked against its state).
- **On a satellite** *(from 0.2.66, beta)*: the same connection also works on a
  [satellite](EN-Satellites) (all with "Wired heater", not the display satellites). Set it up in the satellite's web
  interface under **"Kühlschrank am CI-BUS"** (same fields as above). On the panel the values appear under the
  satellite, the Truma air conditioner also as a climate tile; switching, cooling level and mode work from the panel.
  "Allow switching" is set on the satellite. The **ESP32-C3/C6** have only one free serial interface (UART1) – wired
  heater and CI-BUS only one at a time there; ESP32 and ESP32-S3 can do both. Panel and satellite show the satellite's
  fridge on numbers 141–158 (Truma CI 193–199).
- **Troubleshooting:** serial command `cibus` (setting, state, last raw status; on a satellite too, plus
  `cibus suchen`) and on the
  **[diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/)** → bus capture → **CI-BUS** (enter the
  RX pin of the LIN module): shows every identifier with checksum and meaning, including LIN diagnostic requests and
  responses. Such a capture – especially from a Dometic RM/RML while switching on the fridge, or from an
  inverter/solar controller with reference values – would help us a lot.
- Protocol knowledge: Dometic RC10 from Morett85/esphome-dometic-cibus and toluen-kodekrets/esphome-dometic-rc10 (both
  MIT), absorption fridges and Thetford only as knowledge from GPL projects, other Dometic devices and Truma AC from
  collected protocol descriptions (unverified), own implementation:
  [docs/protokolle/cibus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/cibus.md).

---

← Back to the [start page](EN-Home)
