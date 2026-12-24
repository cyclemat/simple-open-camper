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

### 🧊 Thetford fridge on the CI bus *(beta, since 0.2.28, untested, read only)*

- **Thetford** absorption fridges (N3000/N4000, T2000) with a CI bus port, as in many European caravans.
- **Display:** fridge on/off with energy source (auto, gas, 12 V, 230 V, night), fault in plain text, cooling level
  1–5 (T2000 also freezer), D+ (engine running), mains and supply voltage – in the device list under **"Thetford"**.
  **Control is not possible yet** (the commands are not reliably known).
- **Connection:** the CI bus is a LIN bus (19200 baud). As for the wired heater, connect a LIN transceiver
  (e.g. TJA1020/TJA1021, [on Amazon](https://link.amazon/B0iOdFabL)) to a serial port of the panel:

  ```
  CI bus (fridge)           LIN transceiver            Panel (ESP32)
  LIN  ──────────────────── LIN              TXD ───── TX pin
  Ground ────────────────── GND              RXD ───── RX pin
  +12 V ─────────────────── VBAT             GND ───── GND
                                             SLP ───── enable pin or fixed 3.3 V
  ```

  If an on-board panel (e.g. Hobby LSG, Truma) already polls the fridge, the panel only listens. If the fridge is
  alone, the panel polls itself – then set the master jumper or 1 kΩ resistor on the transceiver.
- **Setup:** Settings → **Gas/Heating** → **Wired heater** → device **"Thetford fridge on the CI bus"**, choose port
  and pins. This uses the wired port (no wired heater at the same time).
- Protocol knowledge only from skrebber/thetford (GPL), own implementation:
  [docs/protokolle/thetford_cibus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/thetford_cibus.md).

---

← Back to the [start page](EN-Home)
