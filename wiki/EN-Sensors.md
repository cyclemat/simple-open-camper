# 📡 Sensors

**Settings → Sensors** on the panel · **Sensors** tab in the editor

## Operation

- **Sensors → Search sensors** (on the panel) or the **[Bluetooth search](EN-Bluetooth-Search)** in the editor, add
  the sensor found, drag the tile onto the panel.
- Encrypted sensors: enter the key in the **PIN / password** field.
- Most sensors broadcast openly – the panel only listens, the maker's app keeps working.

## Supported devices

| Device | Connection | Status |
|---|---|---|
| [BTHome](EN-Sensor-BTHome) (Shelly BLU, Xiaomi with pvvx …) | Bluetooth, listen only | beta, untested |
| [Ruuvi and SwitchBot](EN-Sensor-Ruuvi-SwitchBot) | Bluetooth, listen only | beta, untested |
| [More Bluetooth devices](EN-Sensor-More-Bluetooth) (Govee, Inkbird, Xiaomi with bindkey, BM2, Junctek, LevelMate, Xantrex, SkyRC, Berger/HY) | Bluetooth | beta, untested |
| [Thetford iNDUS](EN-Sensor-Thetford-iNDUS) | Bluetooth, short connection | beta, untested |
| [Simarine STRx tank sensors](EN-Gas-Simarine) | Bluetooth, listen only | STR1 tested, STR2/STR3 beta |

## Wired sensors directly on the panel *(from 0.2.35, beta, untested)*

The same sensors as on a satellite can also be wired straight to the panel: **Settings → Sensors → Wired sensors** →
"+ Sensor" (up to **16 sensors** from 0.2.36; 8 before). Every value appears as its own device under "Sensors" (tiles,
rules, Home Assistant). No sensor is set up by default; nothing is measured until one is added.

| Type | Connection |
|---|---|
| Climate: BME280/BMP280, SHT3x/4x (also SHT31-D), AHT20/AHT25/AHT30, SCD40/41 (CO₂) | I²C |
| **BME680** (temperature, humidity, pressure, gas resistance – no Bosch IAQ index) · **AGS10** (air quality TVOC, needs its own I²C pins, bus then 10 kHz) · **BH1750 / GY-302** (illuminance in lx) *(from 0.2.36)* | I²C |
| Current: INA219/INA226 · precise voltages: ADS1115 | I²C |
| **MPU-6050** (tilt for the [spirit level](EN-Spirit-Level)) | I²C |
| **Clock module DS3231 / DS1307** – keeps the time without internet and without power *(from 0.2.41)*, see [below](#clock-module-ds3231--ds1307-from-0241-beta-untested) | I²C |
| DHT22 · HX711 load cell · flow (YF-S201) | GPIO |
| **DS18B20** temperature probes (up to 4 on one pin, 4.7 kΩ to 3.3 V) | GPIO (1-Wire) |
| **Analog input** (voltage, free two-point conversion, own unit) | analog pin |
| Tank: ultrasonic, float with resistive sender, float switches | GPIO / analog pin |
| **Tank: probes** – rods per GPIO, contactless XKC-Y25 or resistor ladder on one analog pin (measured every 60 s) | GPIO / analog pin |
| **Contact / input** – door, window, switch, push button to GND (shown as "closed/open" or "on/off"), also the **TTP223** touch button (pull-up off, "Invert" on). Voltages such as 12 V only through an optocoupler! | GPIO |

- **CrowPanel P4:** I²C sensors go to the I²C connector **J13** (HY2.0: 1 SCL, 2 SDA, 3 3.3 V, 4 GND) – leave SDA/SCL
  empty. Or enter your own pins (second bus).
- **S3 panels:** I²C on two free GPIOs. The board's wiki page lists the free pins – pins used by display, touch, SD card
  or radio chip disturb the panel.
- Not in the round 1.46″, the Freenove 2.8″ and the Victron editions (no room or no free pins).

### Clock module DS3231 / DS1307 *(from 0.2.41, beta, untested)*

Without internet the panel loses the time after a power cut – unless the board has a built-in clock chip (CrowPanel P4,
Waveshare 7B). For all others there is the cheap **clock module with coin cell**:

1. Module to **VCC (3.3 V), GND, SDA, SCL** – the same I²C pins as the other sensors (CrowPanel P4: connector J13).
2. Switch it on: **on the display** under Settings → Display → Time → **"Clock module DS3231 / DS1307 (I²C)"** or
   **in the web interface** under Sensors → "+ Sensor" → type **Clock module**. Choose the **chip** there too:
   **DS3231** (e.g. ZS-042, accurate, also measures temperature) or **DS1307** (Tiny RTC, less accurate).
   Without suitable I²C pins the panel says so (S3 panels: enter the pins in the web interface).
3. Done: whenever the clock is set (internet, browser, manually, GPS), the panel writes the time to the module. After a
   restart without internet it takes the time from it – the time line then shows "(Clock module)".

- Address **0x68**. An **MPU-6050** has the same address – move it to **0x69** (AD0 to 3.3 V).
- A **built-in clock chip takes priority**; the module is set as well.
- If the module's clock had stopped (coin cell flat or never set), the panel sets it as soon as it knows the time.
- **ZS-042:** charges the coin cell through a diode and a 200 Ω resistor. With a normal **CR2032** (not rechargeable)
  remove the diode or resistor, or use an LIR2032.
- Works the same on a satellite (type in its web interface if enabled in the build – by default only in the panel);
  satellites get the time from the panel anyway.

### Water tank from the flow meter *(from 0.2.40, beta, untested)*

The flow meter (YF-S201) can also **count down the contents of a water tank** – handy if the tank has no level sender.
Put the meter in the line **after** the tank (towards the pump).

1. Settings → Sensors → Flow: enter the **tank size** in litres and save (0 = count only, as before).
2. A **tank tile** appears (sensor name or "Water tank") with percent and "62.0 of 100 l".
3. After filling up press **"Tank full"**, when topping up with a jerrycan **"Topped up …"** (enter litres), to correct
   it **"Contents …"**. The buttons are in the web interface and on the display.

**Usage today and live flow** *(from 0.2.41, beta)*: the meter counts every pulse continuously; the values are worked out
every second – so the flow (l/min) is almost live (average over 2 s). New is **"Consumption today"** as its own tile (it
starts at 0 at midnight; the previous day shows in the window as "Consumption yesterday"). The day change needs the
time – the panel gets it from the internet (or the built-in clock chip of some boards), satellites get it from the panel
from 0.2.41; both are saved every minute and survive a restart.

**On the display:** tap the tank, consumption or flow tile. The window shows tank contents, consumption today,
yesterday and in total, flow and pulses per litre. There you can also **enter the tank size** (0 = no tank), **reset the consumption to 0** and calibrate
the **pulses per litre** (draw exactly 10 l into a measuring jug: new = old × counted litres ÷ 10).

Works on the panel and on satellites (there in the satellite's web interface; on the panel display via MQTT/UDP/RS485,
not via Bluetooth). The contents are saved every minute. Accuracy depends on the meter: calibrate "pulses per litre"
with a measuring jug.

### Fan (PC fan, temperature-controlled) *(from 0.2.60, beta, untested)*

Typical in a caravan: in summer, heat builds up behind the **absorption fridge** and it hardly cools any more. One or
two **PC fans (12 V)** in the vent grille help – the fan type controls them by a temperature, measures the speed and
shows everything on the main panel.

**Defaults: on from 30 °C, full from 39 °C** – why so early is explained below under “Absorption fridge”.

**Where:** on a **satellite** (web interface → More sensors → “+ Sensor” → type “Fan”) or directly on the **panel**
(Settings → Sensors → Wired sensors). The fan is controlled **where it is connected** – even if the panel is off or
Wi‑Fi is down (satellites have no rules, so the control is built into the sensor).

**Settings:**

| Field | Meaning |
|---|---|
| Type | 4-pin (PWM wire), 3-pin or 2-pin (both via MOSFET) |
| Control (PWM) on GPIO | 4-pin: blue wire; 3-/2-pin: MOSFET gate |
| Tach on GPIO | speed (4- and 3-pin, empty = none) |
| Control by temperature | satellite: one of its own temperature sensors (DS18B20, BME280 …); panel: any temperature in the panel |
| On from / Full power from | default 30 °C / 39 °C – the power rises evenly in between; off below “On from” − 2 K |
| Minimum power | lowest power while running (4-pin 20 %, 3-/2-pin 40 %) |
| Start-up time | full power for this many seconds first so the fan starts reliably (3-/2-pin 2 s) |
| PWM frequency | 3-/2-pin: 25 kHz (quiet) or 100 Hz (for simple MOSFET stages) – 4-pin always 25 kHz |
| Invert output | if a transistor/optocoupler inverts the signal |

**Wiring 4-pin:** yellow 12 V, black GND, **blue (PWM)** directly to the control GPIO, **green (tach)** to the tach
GPIO with **10 kΩ to 3.3 V**. Connect the GND of the fan supply and the ESP32. The fan stays on 12 V; many 4-pin fans
keep turning slowly at 0 % (by design).

![4-pin fan on a satellite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_4pol.svg)

**Wiring 3-/2-pin:** **logic-level MOSFET** (e.g. IRLZ44N, AO3400 – switches reliably at 3.3 V) in the fan’s
**negative lead**: source to GND, drain to black, gate via **100 Ω** to the control GPIO and **10 kΩ** to GND.
**Flyback diode** (e.g. 1N5819) across the fan (cathode to +12 V). 3-pin: tach (yellow/green) via **1 kΩ** to the tach
GPIO, **10 kΩ to 3.3 V**. Because the MOSFET chops the fan’s supply, the speed is measured every 10 s in a short window
at full power (0.3 s) – barely audible.

![3-pin fan via MOSFET](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_3pol.svg)

![2-pin fan via MOSFET](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_2pol.svg)

**On the panel** each fan shows up as:
- **Fan** – switch with power (dimmable). Setting the power or switching off = **manual** (stays like that, also after
  a restart).
- **Fan Automatic** – switch on again = the fan follows the temperature again.
- **Speed** (rpm, with tach), **Power** (%) and **Temperature** as values.
- **Fan Fault** (with tach): on if the fan does not turn for 10 s at power > 0. It then tries to start again every 30 s.

If the temperature is missing for more than 1 min (sensor disconnected, satellite unreachable), the fan runs at
**full power** – better loud than a warm fridge. The type can be left out of the build with the switch `fan`
(`satellite/platformio.ini`, section `[sensors]`) or `SENS_FAN`; no fan is set up out of the box.

#### Absorption fridge: why the fan helps

![Fans at an absorption fridge](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_kuehlschrank.svg)

##### How it works

- A heater (gas flame or heating element) drives a mixture of **ammonia, water and hydrogen** through the pipes at the
  back. There is no compressor and there are no moving parts, which is why it runs silently.
- The heat from the inside **and** the heater's own heat have to be given off to the air at the top rear, at the
  **condenser** (cooling fins) and the **absorber**.
- So it only cools as well as the air behind it carries the heat away. **The warmer the air at the fins, the worse it
  cools** – above a certain temperature hardly at all.

##### Why it struggles in summer

- Fridges are built for a **climate class**: **N** up to about **32 °C**, **ST** up to about **38 °C**, **T** up to
  about **43 °C** ambient. Many caravan fridges are N or ST.
- Behind the fridge it is much warmer than in the living area: heater heat, sun on the wall, poor air flow. If the air
  there is at 40–50 °C, it can no longer hold the inside temperature – the contents warm up although it is "running".
- **Sun on the fridge side** makes this much worse. If possible, park so that the vent grilles are in the shade.

##### Ventilation: the chimney effect

- From the factory there is a **lower grille** (cool air in) and an **upper grille** (warm air out) or a roof flue.
  The warm air rises behind the fridge by itself – this is the **chimney effect**.
- The air path must be free: do not stuff anything behind the fridge, no insulation in the shaft, do not block the gap
  between appliance and wall. Close gaps beside or above the appliance through which air bypasses the condenser with
  sheet metal or insulation strips – the air should flow **through the fins**.
- **Fans** help when the chimney effect is not enough. Best in the **upper** grille or directly above the condenser,
  **blowing outwards**: that way they support the chimney effect instead of working against it. One or two 12 V PC
  fans (80–120 mm) are usually enough.
- **Switch on early:** not only at 50 °C, but from about **30 °C** behind the appliance, full power at about
  **39 °C**. That way it never gets hot in the first place. This is exactly what the fan does here by default.
- Place the **sensor** in the air flow behind the fridge, above the condenser – not directly on the fins and not near
  the burner flue (there it measures the exhaust heat, not the air).

##### More practical tips

- **Stand level:** an absorption fridge needs an almost level position (depending on the model about ±3°, newer ones
  up to ±6°). If it stands at an angle for a long time, it cools badly or not at all. The
  **[spirit level](EN-Spirit-Level)** helps with levelling.
- **Pre-cool:** switch it on at 230 V the day before the trip and only then fill it with **already cold** food. An
  absorption fridge needs hours to cool down warm contents.
- **Do not overfill:** the air inside has to reach the inner cooling fins.
- **12 V only while driving:** 12 V mode has no thermostat and draws a lot of current (often 8–15 A). When parked,
  switch to gas or 230 V.
- **Winter:** below about 8–10 °C outside, fit the **winter covers** on the grilles, otherwise the condenser gets too
  cold and the freezer compartment thaws. In summer always remove the covers.
- Check the **door seal** (clamp a sheet of paper – it should be hard to pull out) and defrost regularly: ice on the
  inner fins insulates.
- **Gas mode:** burner and flue soot up over time and the flame gets weaker – servicing belongs in professional hands.

These notes are general practical knowledge. The manual of the fridge or vehicle manufacturer always takes precedence
(vent cross-sections, permitted tilt, winter cover).

### Additional serial ports: SC16IS752 *(from 0.2.36, beta, untested)*

Not enough UARTs? An **SC16IS752** on the same I²C bus adds two more – up to **5 chips = 10 UARTs** (UART 10–19).
Set it up under **Wired sensors** → "+ SC16IS752": enter address and crystal, save. Afterwards **GPS**, **Votronic
(cable)** and **RS485** additionally offer UART 10–19 under "Interface". The built-in UARTs stay usable as before.

| Chip | Channel A | Channel B |
|---|---|---|
| 1 | UART 10 | UART 11 |
| 2 | UART 12 | UART 13 |
| 3 | UART 14 | UART 15 |
| 4 | UART 16 | UART 17 |
| 5 | UART 18 | UART 19 |

- **Wiring:** VCC to 3.3 V, GND, SDA, SCL like the sensors. The device goes to TXA/RXA or TXB/RXB of the chip.
- **Address** via A0/A1 (16 options, 0x48–0x57): both to VDD = 0x48, both to GND = 0x4d – table in
  [docs/protokolle/sc16is752.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/sc16is752.md)
  (German). Not the same address as a sensor (the ADS1115 also defaults to 0x48).
- **Crystal:** most boards have 14.7456 MHz (printed on the crystal), some 1.8432 MHz.
- **Up to 38400 baud.** The chip is polled over I²C and buffers only 64 bytes – not enough for fast data streams
  (Hobby CI-BUS, RS485 satellites at 115200 baud); those stay on built-in UARTs.
- RS485 converter with a direction pin: DE to a GPIO of the panel.

### Software UARTs (UART 20–23) *(from 0.2.48, beta, untested)*

No extra chip needed: the panel can create up to **4 more serial ports in software** – using the chip's **RMT
peripheral** (meant for infrared and LED strips), which measures or generates the length of each signal level. Only on
panels with **ESP32-P4** or **ESP32-S3**.

- **Selection:** **GPS**, **Votronic (cable)**, **RS485**, **Meshtastic** and **Büttner on the N-BUS** additionally
  offer **UART 20–23 (software UART 1–4)** under "Interface". Set the pins in the **RX/TX fields of the device**, just
  like for the built-in UARTs – any free GPIO works. Receive only (TX = -1) uses just one channel.
- **Up to 19200 baud.** Meant for slow devices: GPS (9600), Votronic (1000), Modbus/RS485 batteries (9600), N-BUS
  (19200). Meshtastic only if its serial output is set to 9600/19200 on the device. **Not** for Hobby CI-BUS, RS485 satellites or the BT module – keep those on built-in
  UARTs or the SC16IS752.
- **Costs nothing while unused:** the channel and buffers are only created when a device opens the software UART.
- **Limits:** 8 data bits, no parity, 1 stop bit (8N1). While the panel writes to flash (saving settings, update),
  single bytes can get lost – devices that keep repeating their data (GPS, Votronic) won't notice.
- **Check:** the serial command `softuart` shows pins, baud, received/sent bytes and framing errors for each software
  UART. Many framing errors = wrong baud rate or swapped wires.

| | built-in UARTs | SC16IS752 (UART 10–19) | software UART (UART 20–23) |
|---|---|---|---|
| Count | P4: 4, S3: 2 free | up to 10 | up to 4 |
| Pins | any | on the chip | any |
| Speed | up to 115200 and more | up to 38400 | up to 19200 |
| Hardware | – | board on I²C | – |

### CC1101 radio module *(from 0.2.36, beta, untested – groundwork only)*

A CC1101 radio module (e.g. **EBYTE E07-M1101D**, 433 MHz) can already be connected and set up:
editor → Settings → **Sensors** → “CC1101 radio module”. So far the panel detects the module, sets the frequency and
keeps it receiving (ASK/OOK). As a sign of life it shows the **signal strength** and the **edges on GDO0** – pressing
a radio remote nearby raises both. **Decoding devices (radio sockets, weather sensors …) and transmitting come
later** on this basis.

| Module | Panel |
|---|---|
| VCC | **3.3 V** (not 5 V!) |
| GND | GND |
| SCK, MISO (SO), MOSI (SI), CSN | free GPIOs (own SPI bus) |
| GDO0 | free GPIO (receive data) |
| GDO2 | leave open (for later) |

- Frequency 315 / 433.92 / 868.3 / 915 MHz – the E07-M1101D is tuned for **433 MHz** only (antenna).
- Off by default; diagnostics via the serial command `cc1101`. Details (German):
  [docs/protokolle/cc1101.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/cc1101.md).

### Büttner / Dometic via N-BUS cable *(from 0.2.41, beta, untested)*

Values from Büttner / Dometic energy systems (the **TEMPRA** battery) can be read directly from the N-BUS cable
**without Bluetooth and without a token** – via a small **LIN transceiver** (TJA1027/TJA1021, TJA1021 module e.g. [on Amazon](https://link.amazon/B0iOdFabL)). Turn it on in the
editor → **Sensors** → “Büttner / Dometic via N-BUS cable” (interface + RX pin). The battery then appears in the
Bluetooth search under “Batteries on the cable”. Wiring and details:
**[Büttner / Dometic (TEMPRA)](EN-Battery-Buettner)**.

## Wired switches directly on the panel *(from 0.2.38, beta, untested)*

Everything the GPIO card of a satellite switches now also works directly on the panel: **Settings → Sensors → Wired
switches** → “+ Switch” (up to **16 switches**). Each switch appears as a device under **“Switch”** – as a tile, in
rules, in Home Assistant and on additional displays.

| Kind | Connection |
|---|---|
| **Switch / relay** (on/off), also “active low” for the common relay modules | one GPIO or one relay of the 74HC595 board |
| **Dimmer** (PWM, quadratic brightness as on the satellite) | one GPIO |
| **Warm/cold white** · **RGB** · **RGBW** | 2 / 3 / 4 GPIOs (PWM) |
| **Relay board with 74HC595** (8, 16, 24 or 32 relays) | DATA, CLK, LATCH and optionally OE |

- The **pin selection** only offers pins that are free on the board, with a note (e.g. “left header”) – ⚠ = high at
  start or strapping pin. Pins already used by another module (sensors, Zigbee, RS485, CAN, LIN, GPS …) are locked; the
  panel never assigns a pin twice.
- **After start-up** per switch: off (default), on or as before. Until the firmware runs (about 1–2 s) most pins are
  floating – add a pull-down for relays (or a pull-up for active low). Details using the example of the
  [Waveshare ESP32-P4-WIFI6](EN-Board-Waveshare-P4-WIFI6#what-happens-at-power-on-undefined-states).
- Dimmers and colour lights need real GPIOs; in total at most as many PWM channels as the card shows (P4: 7, without
  display 8).
- No switch is set up by default – no pin is touched. In all panels except the Victron editions. Panels with a display
  have only few free pins – see the board's page.

## Wired sensors (via a satellite)

Temperature sensors, tank probes, contacts, analog values and the tilt sensor for the spirit level can also be connected
to a **[satellite](EN-Satellites)** – a small ESP32 somewhere in the vehicle, handy when the sensor sits far from the
panel. How to connect them:
**[Satellites: wiring](EN-Satellite-Wiring)**. The **spirit level** has its own page: **[Spirit level](EN-Spirit-Level)**.

---

← Back to the [start page](EN-Home)
