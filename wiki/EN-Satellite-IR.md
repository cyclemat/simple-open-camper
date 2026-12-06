# 📡 IR satellite (infrared remote control)

**Satellite web interface → IR-Sender** · Status: *beta, not tested on any device* · since 0.2.28

Some devices in the caravan only have an **infrared remote** – roof fans (MaxxFan), air conditioners (Truma Saphir)
and others. A satellite with **several IR LEDs** pointing in all directions replaces the remote for the whole caravan.
The devices appear on the panel as an **"air con"** tile and are controlled there (on/off, mode, target, fan).

> IR is one-way: the device reports nothing back. The tile shows what was sent last. Changes made with the original
> remote are not visible on the panel.

## Devices

| Device | What works | Page |
|---|---|---|
| **MaxxFan Deluxe** (MaxxAir) | on/off, exhaust / intake / circulate (lid closed) / auto with target temperature, speed 10–100 % | below |
| **Truma Saphir** (without CP Plus) | learn the buttons of the original remote, switches on the panel | below |
| **any other IR device** | up to 6 learned buttons | below |

## Parts and wiring

- A satellite with **ESP32-C3, -S3 or -C6** – [satellite boards](EN-Satellite-Boards). The classic ESP32 (WROOM,
  esp32dev) does not have enough fast memory (IRAM) for it; the "IR-Sender" card is missing there.
- **IR LEDs 940 nm** (e.g. TSAL6200, SFH 4544 or similar, 5 mm, 100 mA): 2–6 pieces, spread over the housing pointing
  in different directions (ceiling, windows, roof fan). With a bright ceiling one LED is often enough because the ceiling
  spreads the light.
- A **logic-level N-channel MOSFET** (e.g. IRLZ44N, AO3400, IRLML6344) or NPN transistor (BC337 with 1 kΩ at the base)
  – the GPIO alone only supplies a few mA.
- One series resistor per LED string.

```
 +5 V ──[R]──|>|──|>|──┐            string: 2 IR LEDs in series, R = 22 Ω (5 V, approx. 100 mA peak)
 +5 V ──[R]──|>|──|>|──┤            more strings in parallel
                       │ drain
 GPIO ──[100 Ω]──── gate  MOSFET (AO3400 / IRLZ44N)
        [100 kΩ] gate → GND (keeps it off during boot)
                       │ source
 GND ──────────────────┘
```

- The LEDs only flash briefly (38 kHz, about ⅓ on) – peak current up to 100 mA per string is fine, the average is small.
  5 V from the satellite supply, not from the 3.3 V regulator.
- Check with a phone: the camera shows IR light as a violet glow when switching on the panel.

## Setup

1. Satellite web interface → **IR-Sender** → enter the GPIO of the LED driver, tick the devices (e.g. **MaxxFan
   Deluxe**) → **Speichern**. "Bereit" appears.
2. In the panel editor drag the satellite's **"air con"** tile (e.g. "MaxxFan Deluxe (IR)") onto the panel.

## MaxxFan Deluxe

- **Modes:** **Abluft** (exhaust, lid open), **Zuluft** (intake, lid open), **Umluft** (lid closed, ceiling fan),
  **Auto** (thermostat: the fan regulates to the **target temperature**).
- **Fan:** 10, 30, 50, 70, 90, 100 % – choosing a speed switches from auto to exhaust (like the remote).
- Every command contains the complete state (on/off, direction, lid, speed, target) – a missed command is corrected by
  the next one.
- Protocol knowledge from [brown-studios/esphome-maxxfan-protocol](https://github.com/brown-studios/esphome-maxxfan-protocol)
  (MIT, Jeff Brown) and [mcgyver78/dbus-maxxfan](https://github.com/mcgyver78/dbus-maxxfan) (MIT), own implementation:
  [docs/protokolle/maxxfan_ir.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/maxxfan_ir.md).

## Learning buttons (e.g. Truma Saphir)

The IR code of the Truma Saphir has not been decoded. So the satellite learns the buttons of the **original remote**
and later sends them back exactly the same way. This works with almost any IR remote (38 kHz).

**Also needed:** an **IR receiver** TSOP38238, TSOP4838 or VS1838B (3 pins, 3.3 V) on a second GPIO. It is only needed
for learning and can be removed afterwards.

```
 TSOP38238 / VS1838B (front view, dome facing you)
   OUT ─────────── GPIO (e.g. 27)
   GND ─────────── GND
   VS  ──[100 Ω]── 3.3 V   (+ 4.7 µF from VS to GND against noise)
```

VS1838B modules on a small board often have a different pin order printed (S / − / +) – wire by the print.

1. Satellite web interface → **IR-Sender** → enter **IR-Empfänger (GPIO)** → **Speichern**.
2. Enter a **name** for a button (e.g. "Saphir cool 22 °C"), press **An anlernen**, point the remote at the receiver
   from about 10 cm and press the button **once**. "Angelernt: … Flanken" appears.
3. Optionally **Aus anlernen** (e.g. the remote's off button): then it is a **switch** with state on the panel (on = on
   code, off = off code). Without an off code it is a **push button** that sends the code every time it is switched on.
4. **Testen** sends the on code through the IR LEDs. The buttons appear on the panel as switches of the satellite
   ("switch90" … "switch95") and can be dragged onto the panel, used in rules and in Home Assistant like any switch.

**Good to know**
- Air conditioner remotes send the **complete** state (mode, temperature, fan) with every button press. A learned button
  therefore sets exactly the state the remote showed while learning – for the Saphir e.g. "cool 22 °C auto" as one
  button, "heat 20 °C" as a second and "off" as the off code.
- Up to **6 buttons**, together up to 6000 bytes (an air-con code needs about 300–600 bytes). Stored in the satellite,
  kept across updates.
- "Nichts empfangen" (nothing received): check wiring and GPIO, get closer, no fluorescent lamp/sun directly on the
  receiver. "Nur Störungen empfangen" (only noise): try again, press the button briefly.
- The receiver only listens while learning (at most 20 s); otherwise the GPIO is idle.

---

← Back to [Satellites](EN-Satellites)
