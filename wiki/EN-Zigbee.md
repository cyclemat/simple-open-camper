# 🐝 Zigbee direct (ESP32-H2 radio module)

**Settings → Zigbee** in the browser editor · Status: *beta, untested* · P4 and round panel only

Zigbee devices directly on the panel – **without Zigbee2MQTT and without a broker** – via the Elecrow **ESP32-H2** radio module. P4 and round panel only.

- **CrowPanel P4:** the module sits in the slot and uses **UART3 / GPIO 27/28** – don't use those pins for anything else ([Board info: CrowPanel Advanced 7"](EN-Board-CrowPanel-Advanced-7-P4)).
- **Round panel 1.46":** connected to the UART socket on the back, see below.

> 🔀 **New since 0.2.35: the module can be switched** *(beta)* – on the P4 the H2 module does either **Zigbee** or the
> **panel's Bluetooth**. One firmware for both ("Funkmodul ESP32-H2 (Zigbee + Bluetooth)"), the panel switches the
> module itself, no reflashing when changing. See
> [H2 module as Bluetooth radio](#h2-module-as-bluetooth-radio-instead-of-zigbee-beta).

## What shows up on the panel *(beta)*

The module identifies devices using the Zigbee2MQTT device database (about 4700 devices, over 800 of them Tuya). On the panel:

| Device | On the panel |
|---|---|
| Lights, plugs, switches | tile to switch, dim, colour; power/energy also as separate values |
| Sensors (temperature, humidity, pressure, illuminance, CO₂ …) | each value as its own tile |
| Door/window contact | tile “closed/open” |
| Motion, water, smoke, gas | tile “on/off” |
| Cover / awning | tile, tap: open / stop / close and position |
| Radiator thermostat | tile with current temperature, tap: setpoint −/+ and mode; temperature also as its own tile |
| Lock | tile, unlocking only after confirmation |
| Fan | tile, tap toggles, long press: speed |
| Buttons, remotes | last action as a value (for rules) |
| Adjustable values (numbers, selections) | control window with slider or list |

All values are listed under **“Zigbee”** in the device list and can be used in rules and for Home Assistant.
New sensors, covers and thermostats get a tile for their main value automatically when paired.
Tuya devices (most covers and radiator thermostats) work with any module firmware; standard Zigbee covers,
thermostats, locks and fans need **Zigbee module firmware 1.1.0 or later** (online flasher →
“Funkmodul ESP32-H2 (Zigbee + Bluetooth)”, via the module's USB-C socket).

> **After flashing via USB:** restart the module once (press its RST button or cut power briefly) before using it in
> the panel again – otherwise it stays silent (“Zigbee program: unknown”).
> From module firmware 0.2.51 the P4 can also update it without USB: Settings → Info → **Radio module (ESP32-H2)**
> → “Update radio module” (network and paired devices are kept).

**Aqara/Xiaomi** *(beta, not tested with an Aqara device)*: from module firmware 1.1.0 the manufacturer data of
Aqara devices is read as well (battery, temperature/humidity/pressure, door contact, water leak, plug power) plus the
clicks of Aqara buttons (single/double/triple/hold). Older Aqara devices sometimes drop off the network when routed
through third-party routers – pair them close to the module.

## Radio channel *(beta)*

By default the module picks a channel itself when it creates the network. Under **Settings → Zigbee → Radio channel**
you can fix it: **Automatic** or channel **11–26**. Next to 2.4 GHz Wi-Fi, **15, 20 and 25** are usually the quietest
(between Wi-Fi channels 1, 6 and 11). The panel asks before switching. The whole network moves along: mains-powered
devices right away, battery devices when they next wake up – a few devices may have to be paired again. Choosing the
channel needs Zigbee firmware 1.0.0 or later.

## Transmit power *(beta, since 0.2.34)*

**Settings → Zigbee → Transmit power** shows the module's current transmit power. You can choose **Automatic** or a
fixed value from **20 to −24 dBm**. Higher = more range, but more interference for Wi-Fi and Bluetooth nearby. In the
EU at most 20 dBm EIRP is allowed – with the supplied 3 dBi antenna set **17 dBm at most** (higher values are marked
"above the EU limit" in the list). Setting it needs module firmware 1.0.1 or later.

## H2 module as Bluetooth radio instead of Zigbee *(beta)*

On the P4 the H2 module in the slot can take over the **panel's Bluetooth** instead of Zigbee – the Wi-Fi then has the
C6 radio chip to itself. The firmware "Funkmodul ESP32-H2 (Zigbee + Bluetooth)" 1.1.0 or newer contains both – flash
it once, after that **the panel switches the module itself**: enable the BT module on the H2 slot and restart =
Bluetooth, disable it and restart = Zigbee again. Both at the same time is not possible; paired Zigbee devices stay
stored in the module. Setup: [RS485 → External Bluetooth module](EN-RS485).

- **Switch to Bluetooth:** editor → Settings → RS485 → "External Bluetooth module" → button **"H2 slot"** (fills in
  the pins), switch on, restart the panel.
- **Back to Zigbee:** switch it off there and restart.
- Flash the new firmware once (online flasher, the module's USB-C socket) – it has a new memory layout with two program
  slots. If the Bluetooth program does not start cleanly, Zigbee comes back by itself after the next restart.
- While the module does Bluetooth there is no Zigbee direct on the panel.

## Wiring on the round panel

**Zigbee radio module (ESP32-H2) on the round panel** *(beta, untested)*: the module is made for the P4's 3.3 V slot,
but the socket on the back of the round panel supplies 5 V and 5 V logic. In between you need:

| From the socket | Via | To the H2 module |
|---|---|---|
| Pin 3 (5 V) | 3.3 V regulator (e.g. AMS1117-3.3, HT7333) | 3V3 |
| Pin 4 (GND) | – | GND |
| Pin 2 (panel TX) | level shifter 5 V → 3.3 V (e.g. BSS138 module) | module RX |
| Pin 1 (panel RX) | level shifter 3.3 V → 5 V | module TX |

Then switch on **Settings → Zigbee → "Use Zigbee module"** in the browser editor (off by default) and pair devices;
they can also be renamed, configured and removed there. New devices get a tile automatically. The pinout comes from
Elecrow's schematic – measure before soldering. **Never connect 5 V or 5 V logic directly to the H2!**

Zigbee via a hub with Zigbee2MQTT: [MQTT](EN-MQTT).

---

← Back to the [start page](EN-Home)
