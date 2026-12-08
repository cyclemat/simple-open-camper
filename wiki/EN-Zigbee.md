# 🐝 Zigbee direct (ESP32-H2 radio module)

**Settings → Zigbee** in the browser editor · Status: *beta, untested* · P4 and round panel only

Zigbee devices directly on the panel – **without Zigbee2MQTT and without a broker** – via the Elecrow **ESP32-H2** radio module. P4 and round panel only.

- **CrowPanel P4:** the module sits in the slot and uses **UART3 / GPIO 27/28** – don't use those pins for anything else ([Board info: CrowPanel Advanced 7"](EN-Board-CrowPanel-Advanced-7-P4)).
- **Round panel 1.46":** connected to the UART socket on the back, see below.

## Radio channel *(beta)*

By default the module picks a channel itself when it creates the network. Under **Settings → Zigbee → Radio channel**
you can fix it: **Automatic** or channel **11–26**. Next to 2.4 GHz Wi-Fi, **15, 20 and 25** are usually the quietest
(between Wi-Fi channels 1, 6 and 11). The panel asks before switching. The whole network moves along: mains-powered
devices right away, battery devices when they next wake up – a few devices may have to be paired again. Choosing the
channel needs Zigbee firmware 1.0.0 or later.

## H2 module as Bluetooth radio instead of Zigbee *(beta)*

On the P4 the H2 module in the slot can take over the **panel's Bluetooth** instead of Zigbee – the Wi-Fi then has the
C6 radio chip to itself. The module needs its own firmware (online flasher → Satelliten und Zubehör →
"Bluetooth-Funkmodul ESP32-H2", via the module's USB-C socket). **Zigbee and Bluetooth module work only one at a
time** – back to Zigbee with the Zigbee firmware. Setup: [RS485 → External Bluetooth module](EN-RS485).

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
