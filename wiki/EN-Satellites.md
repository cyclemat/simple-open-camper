# Satellites

## 🛰️ Satellites

A satellite is a cheap **ESP32** that you place anywhere in the vehicle – at the gas
locker, under the bed next to the fresh water tank, in the utility compartment. It reads Bluetooth devices and its own
sensors and sends the values to the panel. This saves memory and radio time on the panel (Bluetooth and Wi-Fi share
one antenna there) and bridges distances Bluetooth alone cannot cover.

**Supported chips** – one environment per chip in the PlatformIO menu:

| Environment | Chip / board | Analog (ADC1) | I²C (default) | Notes |
|---|---|---|---|---|
| `satellite` | ESP32 (WROOM, esp32dev) | GPIO 32–39 | 21 / 22 | most pins, GPIO 34–39 input only |
| `satellite-c3` | ESP32-C3 (Super Mini, DevKitM-1) – [on Amazon](https://link.amazon/B04vjKxhb) | GPIO 0–4 | 8 / 9 | small, 13 free pins, log over USB |
| `satellite-c3-oled` | ESP32-C3 with 0.42" OLED (ABrobot, 72 × 40) – [on Amazon](https://link.amazon/B00lVYc7g) | GPIO 0–4 | 5 / 6 (shared with the OLED) | shows a sensor value or the spirit level, see below |
| `satellite-s3` | ESP32-S3 (DevKitC-1) | GPIO 1–10 | 8 / 9 | log over the "UART" port |
| `satellite-c6` | ESP32-C6 (DevKitC-1, Super Mini) – [on Amazon](https://link.amazon/B0gJnV7Pv) | GPIO 0–6 | 23 / 22 | log over USB |

All need at least 4 MB flash. The web UI only lists the pins that the chip actually has free.

**ESP32-C3 with OLED** (`satellite-c3-oled`): on start the small display alternately shows a motorhome or a
caravan with "S.O.C.", then **automatically** – with an MPU-6050 tilt sensor a **two-axis spirit level** (bubble in a
circle, pitch and roll), otherwise the connected sensors one after another (e.g. temperature), without a sensor the
satellite's name and address. Can be fixed in the web interface ("OLED" card), as can brightness and rotation. The
MPU-6050 goes on the same pins as the OLED (SDA GPIO 5, SCL GPIO 6). To protect the OLED it briefly turns fully black
and fully white every 20 minutes.

**16-channel relay board** (environment `satellite-relay16`, ESP32-WROOM-32E with 2× 74HC595) –
[relay board on Amazon](https://link.amazon/B0iiq4OLG), [USB-TTL adapter on Amazon](https://link.amazon/B02ciSu8U):

- The board has **no USB port** – to flash it you need a **USB-TTL adapter** with 3.3 V levels: adapter TX to board
  RX, RX to TX, GND to GND. To flash, hold **IO0 to GND while powering on** (or press BOOT), then release.
- It needs its **own 5 V supply** – the adapter is not enough (switching relays would otherwise make the voltage
  drop or the USB connection break). Connect the GND of board and adapter.
- Later updates go through the satellite's web interface, without the adapter (the relay board is the only
  satellite that keeps the small updater for this).

**4-channel MOSFET board** *(Beta, untested)* (diymore „DC 5-60V 4 Way MOS Switch Module“, ESP32-WROOM-32E) –
[on Amazon](https://link.amazon/B0bRpt0Lw):

- Environment `satellite` (regular ESP32). In the satellite's web interface create four outputs:
  **GPIO 16, 17, 26, 27** = channel 1–4 (active high). Status LED on GPIO 23. Pin map taken from the Tasmota template.
- Supply 5–60 V (12 V recommended) or 5 V via USB-C. N-channel MOSFETs up to 60 V switch the **negative side**
  (low side): load to plus, its minus to the output terminal.
- Being MOSFETs, the channels can be **dimmed and combined into colour lights** *(Beta)* – choose the “type” per entry,
  e.g. **4 × single-colour dimmer** (4 white strips), **RGB + dimmer** (colour strip plus a white one) or **RGBW** (one
  strip, white via the white channel); for warm/cold white strips “warm/cold white” (2 channels).
- Flashing: if the board does not show up via USB-C, use the UART header and a USB-TTL adapter as above.

**What a satellite reads and switches**

| Type | Capacity | Notes |
|---|---|---|
| ⛽ Truma LevelControl, 🛢️ Mopeka, ☀️ Victron | via Bluetooth | same modules as in the panel |
| 🔋 Batteries, power stations, Renogy, sensors *(Beta)* | via Bluetooth, up to 6 devices | the same battery module as in the panel: all values, power station outputs switchable. Only ESP32-C3, -C6 and -S3 (not enough internal memory on the classic ESP32) |
| 🔥 Diesel heater, ❄️ cool box *(Beta)* | via Bluetooth | controllable from the panel (on/off, level or set point); part of the battery module, so only ESP32-C3, -C6 and -S3 |
| 🔥 Heater on the LIN bus *(Beta)* | Truma CP Plus, Truma Combi direct, Alde Compact | LIN transceiver on a serial port; on the panel a heater tile with control page |
| 💧 Tank probes | up to 4 tanks, up to 5 probes each | rods of different lengths, each with its own percentage step |
| 🌡️ DS18B20 | up to 8 sensors on one GPIO | 1-Wire, search sensors with a button, offset per sensor |
| 📈 Analog | up to 4 inputs (ADC1, see above) | two points to convert mV into the value |
| 📐 MPU-6050 (GY-521) | tilt, lengthwise and crosswise | zero point via button, smoothing see below |
| 🔌 Switches | up to 8 outputs (relays) | active low selectable, state after boot: off / on / last |
| 🌈 Dimmers and colour lights *(Beta)* | selectable per switch: dimmer (1 channel), warm/cold white (2), RGB (3), RGBW (4) | PWM outputs for MOSFET/LED drivers; on the panel a light window with colour wheel or colour temperature, in Home Assistant as a light with brightness (relays stay switches) |
| 🔘 Inputs | up to 8 contacts or buttons | pull-up and invert selectable |

**Three ways to the panel** – each can be enabled on the satellite:

- **Bluetooth** straight to the panel, no Wi-Fi needed. Encrypted (AES-CTR) with one shared password for all
  satellites. The panel adopts satellites with a matching password automatically.
- **MQTT** via the broker, with **Home Assistant discovery** – so the values also show up in Home Assistant.
  Topics: `panelsat/<id>/sensor/<point>`, switch with `panelsat/<id>/switch/<point>/set` (`ON` / `OFF` / `TOGGLE`).
- **UDP** (port 47811) as broadcast or to a fixed panel IP.

The panel needs `satellites = 1` under `[features]` in `platformio.ini` (default).

**Just like on the panel** *(since 0.2.27, Beta)*: batteries, power stations, heaters and cool boxes on a satellite
show up on the panel like its own devices – same tiles, all values, and they can be controlled from there (outputs,
heater, cool box). Commands take the same way as the values: via RS485 with acknowledgement, via UDP encrypted (each
command works only once) or via MQTT. These devices are set up, renamed and removed in the **satellite's** web
interface; the panel lists them in its settings under “On satellites”. Panel and satellite both need at least 0.2.27.

### Setup

1. Flash the firmware: pick the matching environment in the PlatformIO menu (`satellite`, `satellite-c3` …) and
   click **Upload** – or `pio run -e satellite-c3 -t upload`. Internally the satellite is a separate PlatformIO
   project in the `satellite/` folder with its own package folder; the entries in the panel menu just hand over.
   That way panel and satellite don't keep reinstalling each other's framework.
2. Without Wi-Fi access the satellite opens the Wi-Fi **"SOC-Satellite-…"** (password `panelsat`).
   Connect and open **http://192.168.4.1/**.
3. In the web UI set up Wi-Fi, the way to the panel and the Bluetooth password, then add Bluetooth devices and assign
   the GPIOs. The web UI shows what each pin can do and warns about boot pins, boot button, LED and double use.

### 💧 Tank probes

Several stainless steel rods of different lengths in the tank plus a shared ground rod. When water touches a probe it
conducts to ground; the highest step with contact is shown (e.g. 20 / 40 / 60 / 80 / 100 %).

- **One GPIO per probe** – the simplest way. The ground rod goes to GND or to its own GPIO.
  For modules with a transistor there is "contact = high".
- **Resistor ladder on one analog pin** – all probes on one pin through resistors. In the web UI you enter the
  measured voltage for each step; the satellite picks the closest one.
- **Against corrosion** the probes are only powered briefly while measuring (own interval, default 60 s) and are
  unpowered otherwise. Each probe is read three times, the majority wins.
- If a higher probe is wet and a lower one dry, the satellite reports the value as **implausible** – usually a dirty
  rod or a wiring fault.

### 📐 Calming the tilt reading (MPU-6050)

Something always moves in a camper: people walking around, wind pushing. To keep the value from jumping, the
satellite smooths in several stages – all adjustable in the web UI:

| Stage | Default | Effect |
|---|---|---|
| Low-pass in the sensor | 5 Hz | filters vibration inside the MPU-6050 already |
| Median | last 5 values | single outliers are dropped |
| Time filter | 2 s | moving average (0 = off) |
| Dead band | 0.2° | smaller changes are not reported |
| Only when still | from 3 °/s | while the sensor rotates (gyro), the last value is held until 1 s of rest |

Set the **zero point** with a button while the vehicle is level. Axes can be swapped and inverted if the board is
mounted the other way round.

On the panel this becomes the **[spirit level](EN-Spirit-Level)**: a tile
with centimetres per side/wheel, set up in the editor with its own zero point and an orientation wizard.
