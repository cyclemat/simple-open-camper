# Victron Edition (own firmware)

**Part of [Victron](EN-Victron)** · own firmware for the [CYD](EN-Board-CYD) · part of this project since 0.2.68

## 📟 Victron Edition (lean stand-alone firmware)

For everyone who only wants to see **Victron, gas and batteries**, there is the **Simple Open Camper – Victron Edition**:
a lean firmware for the 2.8" display ESP32-2432S028R ("Cheap Yellow Display", CYD-ESP32-2.8, about €15). It runs
**on its own, without a panel**: Cerbo GX via WiFi, Victron devices, gas, batteries and power stations via Bluetooth –
all as tiles. **German or English.**

- **⚡ [Online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)** – install from the browser
  (Chrome/Edge on a PC/Mac): section "Satelliten und Zubehör" → **Victron-Display CYD 2,8"**, pick the language there
- Ready-made files: [`release/`](https://github.com/cyclemat/simple-open-camper/tree/main/release) –
  `victron-display-cyd-en.bin` (complete) and `ota/victron-display-cyd-en.bin` (update)
- Build it yourself: environments `satellite-cyd-victron` (German) and `satellite-cyd-victron-en` (English)

> **Everything in one project (since 0.2.68):** up to 0.2.60 the Victron Edition had its own repository
> ("simply-open-camper-victron-beta") with its own flasher. That has been merged – firmware, flasher, manual and
> issues now live here, with the same version number as the panels. Simply update displays from there in the online
> flasher with **"Nur Firmware" (firmware only)** – settings are kept – or upload the update file in the web interface.
>
> **Waveshare 7":** the former separate Victron firmware for the Waveshare 7" is no longer offered as a ready-made
> file. Use the normal panel firmware [Waveshare 7" (7B)](EN-Board-Waveshare-7B) there – it does everything the
> Victron Edition does and more.

> ⚠️ **The CYD is out of memory.** With its current features the CYD (ESP32 without PSRAM) is at its limit – with a
> Cerbo GX and one Bluetooth battery less than 30 KB of RAM stay free. It will therefore **not get new features**,
> only bug fixes. For more, use a [panel](EN-Panels-and-Requirements), e.g. the Freenove 2.8" Touch (ESP32-S3 with
> 8 MB PSRAM, same size, *beta*).

## ✨ What it can do

Features marked *(beta)* are built in but **not yet tested on real hardware**.

| | |
|---|---|
| 🔋 **Cerbo GX** (optional) | battery, solar (total and each charger), grid/shore power, charger, inverter, DC-DC charger (Orion XS/Smart), alternator regulator, DC system – via MQTT in the WiFi, the GX is found automatically. More: [Cerbo GX](EN-Victron-Cerbo-GX) |
| 📶 **Victron Bluetooth** | SmartSolar, SmartShunt/BMV, Orion/DC-DC, Blue Smart/Phoenix Smart chargers, Phoenix Inverter Smart *(beta)* – "Instant Readout", also without any Cerbo. More: [Victron via Bluetooth](EN-Victron-Bluetooth) |
| 🔥 **Truma LevelControl** | gas bottle level (%, kg, sensor battery) via Bluetooth, up to 4 sensors. More: [Truma LevelControl](EN-Gas-Truma-LevelControl) |
| 🛢️ **Mopeka** | gas bottles and tanks via Bluetooth (Pro Check, Pro Plus, Pro Check Universal/H2O, Pro-200, TD40/TD200, Lippert BottleCheck, Check Standard/XL), up to 4 sensors. More: [Mopeka](EN-Gas-Mopeka) |
| ⚖️ **Senso4s** | gas bottle scale Basic/Plus via Bluetooth – level in % and kg – **tested by a user**. More: [Senso4s](EN-Gas-Senso4s) |
| 💧 **Simarine STRx** *(STR1 tested, STR2/STR3 beta)* | tank sensors STR1/STR2/STR3 via Bluetooth broadcast – open or with the key from the Simarine app. More: [Simarine](EN-Gas-Simarine) |
| 💧 **SuperSense** *(beta)* | tank module "SSBT…" (up to 4 tank sensors) via Bluetooth |
| 🔋 **Batteries via Bluetooth** | Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES (beta), JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer: state of charge, voltage, current, temperature, cells – read only. More: [Batteries](EN-Batteries) |
| ☀️ **Renogy via Bluetooth** | charge controllers (Rover/Wanderer/Adventurer with BT-1/BT-2), DC-DC chargers, inverters, Smart Shunt 300 – read only |
| 🔌 **Power stations** *(untested)* | Bluetti, Allpowers, Anker SOLIX, EcoFlow: state of charge, power in/out – AC and DC output switchable |
| 🎛️ **Control the MultiPlus** | input current limit (− / +) and switch (On, Off, Charger only, Inverter only); stand-alone chargers: limit and on/off |
| 🔌 **Control the Orion** *(beta)* | switch Orion XS / Orion Smart on and off and set the charge current (max.) – via Bluetooth (PIN from VictronConnect) or via the Cerbo GX (on/off) |
| 🔌 **Control the Phoenix Inverter** *(beta)* | Phoenix Inverter Smart On / Off / ECO – via Bluetooth (PIN from VictronConnect) |
| 🔥 **Diesel heater** *(beta)* | Vevor/Hcalory (AirHeaterBLE), HeaterCC/AirHeater – on/off, level/temperature, errors; operated in the web interface. More: [Diesel heater](EN-Heater-Diesel) |
| 🧊 **Fridge** *(beta)* | Alpicool, IceCube/Plug-in Festivals, Bodega and others – actual/target per zone; operated in the web interface. More: [Fridge](EN-Fridge) |
| 📡 **BTHome** *(beta)* | Shelly BLU (door, motion, button, H&T), Xiaomi with pvvx firmware and many more – also encrypted. More: [BTHome](EN-Sensor-BTHome) |
| 🌡️ **Ruuvi and SwitchBot** *(beta)* | Ruuvi Tag / Ruuvi Air, SwitchBot Meter / Meter Plus / Outdoor Meter: temperature, humidity, battery. More: [Ruuvi and SwitchBot](EN-Sensor-Ruuvi-SwitchBot) |
| 💡 **Shelly via Bluetooth** *(beta)* | switch Shelly Plus/Pro/Gen3/Gen4 without WiFi (up to 8 devices); Plus Uni with voltage, temperature, humidity and inputs – off by default. More: [Shelly via Bluetooth](EN-Shelly-Bluetooth) |
| 📐 **Spirit level** *(beta)* | how far off level the caravan or motorhome is and what to do – sensor MPU-6050 on connector CN1 or a Ruuvi Tag (see below) |
| 🧩 **Real values only** | tiles appear automatically – only for devices that really deliver values. No empty tiles |
| 🚦 **Traffic-light LED** | the RGB LED on the back shows battery or gas: up to 10 % red, up to 50 % orange, above that green |
| 👆 **Operation** | 4 or 2 tiles per page, swipe to browse, long press to operate, dimming as you like |
| 🌐 **Web interface** | WiFi, Cerbo, Bluetooth devices, order and names of the tiles, brightness, firmware update |
| 🔒 **Set up securely** | the setup page opens by itself, an own access password is mandatory |

## 🛒 Hardware

One board, no wiring: **ESP32-2432S028R** ("Cheap Yellow Display", CYD) – ESP32 with a 2.8" display 320×240 and
resistive touch, micro USB. Power via USB (5 V) from the vehicle supply, e.g. with a built-in USB charger.
Source: [ESP32-2432S028R at Amazon](https://link.amazon/B00jjmvuF). Pins and variants: [CYD](EN-Board-CYD).

## 🔑 The two passwords

| | What for | Default | Change |
|---|---|---|---|
| **Access password** | logging in to the web interface (changing settings) | `panelsat` – **must be changed on first use** | web interface → "Change access password" |
| **WiFi password** | connecting to the setup WiFi "SOC-Victron-…" | `panelsat`, enabled | web interface → setup WiFi: own password or switch it off (open WiFi) |

The two are **independent**: changing the access password does not change the WiFi password. Even with an open setup
WiFi nobody can change anything without the access password.

## 🚀 First setup

1. **Install the firmware** (see below).
2. Connect your phone or laptop to the WiFi **SOC-Victron-XXXXXX** – default WiFi password **`panelsat`**.
3. The **settings page opens by itself** (like a guest WiFi). If not: open **http://4.3.2.1/** in the browser. If the
   phone reports "no internet", stay connected anyway.
4. **Set your own access password:** enter the default password `panelsat`, then your new access password (at least
   8 characters) twice. You will log in to the web interface with it from now on.
5. Optional under **Setup WiFi**: set your own WiFi password or switch the password protection off.
6. **Enter your WiFi:** "Search networks", tap the network, enter the password, save. This can be the Cerbo GX's own
   WiFi ("venus-…") or the WiFi in the vehicle/at home that the Cerbo is in.
7. After that you reach the web interface in the WiFi at **http://soc-victron-xxxxxx.local/** or via the IP address:
   swipe down from the top of the display (or tap the "Set up" tile) – name, WiFi and address are then shown large.

Without a WiFi connection the display opens its setup WiFi again after 30 seconds.

### Connect the Cerbo GX (optional)

1. On the Cerbo GX: switch on *Settings → Services → MQTT on LAN (plaintext)*.
2. In the web interface under **Cerbo GX**: switch on "Use Cerbo GX" and save.
3. "Search automatically" finds the GX at 172.24.24.1 (the Cerbo's own WiFi), at the router (gateway) or as
   `venus.local` / `einstein.local`. Or enter the address by hand.
4. Everything the GX delivers appears as a tile automatically.

The Cerbo is **off** by default – if you only have Bluetooth devices you do not need it.

### Victron devices via Bluetooth

1. In the web interface under **Victron via Bluetooth**: "Search devices" (3 minutes).
2. "Add" the device found and enter the **key**. You find it in VictronConnect:
   *device → settings (cog) → ⋮ → Product info → Instant Readout → Show details → Encryption key*.
3. The tile appears as soon as the first packet arrives.

Bluetooth only starts once a device is set up or a search is running.

### Gas: Truma LevelControl, Mopeka, Senso4s

- **Truma LevelControl:** close the Truma app (the sensor only talks to one device at a time). Under **Truma
  LevelControl** "Search sensors", briefly press the button on the sensor (LED flashes), "Add" and name it. It measures
  every 10 minutes (adjustable 2–240) or on "Measure now".
- **Mopeka:** under **Mopeka** "Search sensors", press the sync button on the sensor, "Add", then choose the
  **bottle/tank** (preset or "Own dimensions"). The sensors broadcast by themselves – no pairing, the Mopeka app stays
  usable.
- **Senso4s** *(tested by a user)*: searched for under **Mopeka** as well. Set up bottle and zero calibration in the
  Senso4s app first, choose the bottle size here (for kg).

### Sensors, heater, fridge *(beta, untested)*

- **SuperSense tank module** ("SSBT…"), **Ruuvi**, **SwitchBot** and **BTHome** show up under **Search sensors** –
  add, done. Encrypted BTHome devices: key (32 characters) into the **PIN / password** field.
- **Diesel heater and fridge** are found under "Search heater/fridge" (own card). Close the manufacturer's app first.
  The card then has buttons for **On/Off** and **− / +**. With a heater error (E…) only switching off is possible.

### Batteries and power stations via Bluetooth

1. **Close the manufacturer's app** – the battery only talks to one device.
2. In the web interface under **Batteries and power stations via Bluetooth**: "Search batteries" (1 minute).
3. "Add" the battery found and name it, e.g. "House battery".
4. The display connects. Super B stays connected and reports its values itself, all others are connected briefly
   every 20 seconds and queried. The tile appears with the first values.

**Cell voltages:** **press the tile for 2 s** – overview with capacity, health, cells min–max with difference (Δ) and
each cell below (swipe to browse). In the web interface the cells are in the battery card.

The display only reads – it switches nothing on the battery and changes no settings. If the connection fails, the
"Log" in the battery card tells you why.

**PIN or password:** if a battery asks for a PIN when pairing (e.g. Super B) or a password is set in its app, choose
"Yes" when adding or enter it later in the **PIN / password** field.

**Power stations** (Bluetti, Allpowers, Anker SOLIX, EcoFlow – untested) are set up the same way. The card then has
buttons for the **AC and DC output**. **EcoFlow** needs your account's user ID once: enter e-mail and password in the
card, the display fetches it over the internet (the password is not stored), after that everything runs locally via
Bluetooth.

### Traffic-light LED on the back

| Level | LED |
|---|---|
| up to 10 % | 🔴 red |
| 11–50 % | 🟠 orange |
| above 50 % | 🟢 green |
| no reading | off |

In the web interface under **Traffic-light LED** you choose what it shows: **Automatic** (battery state of charge,
without a battery monitor the gas), **Battery**, **Gas** (the emptiest bottle) or **Off**.

### Control the MultiPlus / charger

**Hold** the **Grid**, **Charger** or **Inverter** tile **for 2 seconds** → window with

- **input current limit**: − / + in whole amps (sent to the GX shortly after the last tap),
- **switch**: On, Off, Charger only, Inverter only (stand-alone charger: On/Off).

Only appears if the GX delivers the value **and** reports it as adjustable (e.g. not if a Digital Multi Control sets
the limit). The same is available in the web interface under Cerbo.

### Control the Orion XS / Orion Smart *(beta, untested)*

**Hold** the Orion tile **for 2 seconds** → window with **charge current (max.)** (− / + in whole amps, 1–50 A, stored
permanently in the Orion – as in VictronConnect) and the **switch** On / Off.

**Via Bluetooth:** the display briefly connects to the Orion, switches and disconnects again. This needs the **PIN
from VictronConnect** – `000000` by default, on newer devices it is on the sticker. Enter it in the web interface
under **Victron via Bluetooth** → button **PIN**. Disconnect the VictronConnect app first.

> **Key ≠ PIN:** the **key** (Instant Readout, 32 characters) is only for **reading** the values. The **PIN**
> (6 digits, Bluetooth pairing) is only for **switching**. Default `000000` – the display uses that by itself.

**Via the Cerbo GX** (Orion on the GX via VE.Direct): On/Off as soon as the GX reports a switch for the DC-DC charger.
The emergency recharge of the Orion XS can only be started in VictronConnect.

### 📐 Spirit level *(from 0.2.34, beta, untested)*

Sensor: an **MPU-6050** (GY-521) directly on connector **CN1** or a **Ruuvi Tag** via Bluetooth.

| CN1 on the CYD | MPU-6050 |
|---|---|
| 3.3 V | VCC |
| GND | GND |
| GPIO 27 | SDA |
| GPIO 22 | SCL |

Web interface → **Spirit level**: switch on, pick sensor and vehicle, enter the dimensions, set the **zero point** on
level ground and let the **assistant** find the mounting position. **Rotate view** (0°/90°/180°/270°) if the display is
mounted sideways or upside down. On the display, tap the "Spirit level" tile for the full-screen view with top view and
bubble level; tap again to close. More: [Spirit level](EN-Spirit-Level).

## 👆 Operating the display

| Gesture | Effect |
|---|---|
| Swipe left/right | next/previous page (dots at the bottom show the page) |
| Hold a tile for 2 s | control MultiPlus/charger/Orion (where possible), battery: overview of all values |
| Swipe down from the top | show name, WiFi and address of the web interface large (tap to close) |
| Touch after dimming | only wakes it up |
| Press for **2 s** while switching on, then release | **calibrate touch** (tap four arrow heads) |
| Press for **10 s** while switching on | reset **access and WiFi password** to `panelsat` |

Which tiles appear in which order and under which name, how many per page, brightness and dimming time are set in the
web interface under **Display**. "Calibrate touch" is there too.

**Automatic brightness:** the light sensor next to the display switches between normal brightness and "brightness in
the dark" (on by default). At night the traffic-light LED is dimmed too. Under **Display** you see the current reading
(larger = darker): darken the room, read the value and enter a little less as "Dark from reading".

## 🆘 Emergency: force the setup WiFi

You always get back in, even without touch and without the password – by **switching off and on quickly** (let it
run for less than 10 seconds each time, the reset button works too):

| | |
|---|---|
| **3×** in a row | setup WiFi opens immediately and stays on until the next restart (WiFi data is kept) |
| **5×** in a row | WiFi connection erased, access and WiFi password back to default (`panelsat`) – devices and tiles stay |

## 🔧 Installing and updating the firmware

**New installation:** in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) (Chrome or Edge
on a PC/Mac) – connect the display via USB, choose **Victron-Display CYD 2,8"** and the language, click **"Komplett
(neu einrichten)"** (complete). This erases the settings, so it is for new displays.

**Updating** (settings are kept) – two ways:

- in the online flasher **"Nur Firmware (Update)"** (firmware only), or
- in the display's web interface **Firmware → Upload** with the file from
  [`release/ota/`](https://github.com/cyclemat/simple-open-camper/tree/main/release/ota): `victron-display-cyd-en.bin`
  (English) or `victron-display-cyd.bin` (German).

**CYD with an ST7789 display** *(beta)*: some CYDs have an ST7789 instead of the ILI9341. If the picture is wrong with
the normal firmware (pale, wrong colours, upside down), take **"Victron-Display CYD 2,8" – ST7789-Display"** in the
online flasher (files `victron-display-cyd-st7789-en.bin`, German `victron-display-cyd-st7789.bin`). The CYD2USB with
USB-C does not need it – the normal firmware detects it by itself. Thanks to ulrichhorn76.

**With esptool:** complete `esptool.py --chip esp32 write_flash 0x0 victron-display-cyd-en.bin` (erases the settings),
firmware only `esptool.py --chip esp32 write_flash 0x10000 ota/victron-display-cyd-en.bin`.

**Build it yourself** with [PlatformIO](https://platformio.org/) (VS Code), in the project folder:

```
pio run -d satellite -e esp32-cyd-victron-en -t upload    # English
pio run -d satellite -e esp32-cyd-victron -t upload       # German
```

Own splash image: replace `assets/splash_cyd.jpg` (320×240, JPEG "baseline").

## 🩺 Troubleshooting

- **The page does not open by itself?** *Forget* the WiFi "SOC-Victron-…" on the phone once and reconnect, then open
  http://4.3.2.1/ in the browser. Switching mobile data off briefly helps some phones.
- **Touch is off target?** Calibrate the touch (press for 2 s while switching on, or in the web interface).
- **A tile is missing?** Only devices with real values appear. Victron Bluetooth: check the key (status in the web
  interface). Cerbo: MQTT on LAN enabled on the GX? "Use Cerbo GX" switched on? LevelControl: Truma app closed?
- **The Cerbo disconnects now and then?** Usually weak WiFi – move closer to the GX or use its own WiFi.
- **Debug log:** web interface → card "Troubleshooting" (off by default), see [Troubleshooting](EN-Troubleshooting).
  RAM is tight on the CYD – only switch the log on when you need it.
- **Diagnostics via USB** *(from 0.2.68, beta)*: the commands `info`, `tasks`, `boot`, `log`, `wlan` and `hilfe` work
  over the serial port, e.g. with the [diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/).
- **Bugs and wishes:** as an [issue in the main project](https://github.com/cyclemat/simple-open-camper/issues).

---

← Back to [Victron](EN-Victron)
