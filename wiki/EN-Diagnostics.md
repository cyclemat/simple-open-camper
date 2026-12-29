# 🩺 Diagnostics page

**[➜ Open the diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/)** – runs right in the
browser (Google Chrome or Microsoft Edge on a PC or Mac), no download, no installation. Nothing is uploaded:
everything stays on your computer. The page is available in German, English, Spanish and French. *(Beta, from 0.2.65)*

## How it works (when something isn't working)

1. Connect the panel or satellite to the computer with the **USB cable** (the same cable you flash with).
2. Press **“Connect”** and choose the device in the window (usually “USB-SERIAL CH340”, “CP210x” or
   “USB JTAG/serial debug unit”).
3. Press **“Create report”**, then **“Save as file”** – and send the file with a short description (what did you do,
   what happened?) on [GitHub](https://github.com/cyclemat/simple-open-camper/issues) or
   [Discord](https://discord.gg/wvPvU5Mc6G).

The report contains state, memory, start steps, tasks and the last log lines. **MAC addresses, Wi-Fi names, IP
addresses and host names are masked** – please read it anyway before you publish it.

> If “Connect” doesn't work: is the port open in another program (e.g. the VS Code monitor, a second tab with the
> flasher or diagnostics)? Close it first. Safari and Firefox cannot do USB in the browser.

## What else the page can do

You only need this if we ask you to:

- **Log** – all messages of the device live, errors red, warnings orange, restarts blue. Filter, “errors only”, save
  as a text file.
- **Crash detected** – if the device crashes (watchdog, Guru Meditation …), a red box shows the lines around the
  crash. Then “Create report”.
- **Commands** – all diagnostic commands as buttons, grouped by topic (general, network, Bluetooth, cables & buses,
  vehicle/heating/energy, display, updates). The button says what it does; updates and resets ask first. Some commands
  only exist with the matching module – otherwise the device answers “Unbekannter Befehl” (unknown command).
- **Screenshot** – fetches the image the panel is showing and saves it as PNG (takes 5–80 s).
- **Bus capture** – see below.

## Bus capture (CAN, NMEA 2000, LIN, RS485, NMEA 0183) *(Beta)*

Finds out which message on a bus belongs to which button or signal – the basis for adding a new device. **The panel
only listens and sends nothing on the bus.**

1. Choose and set up the bus:
   - **CAN / NMEA 2000:** CAN must be switched on in the web interface under **Settings → CAN** with its pins entered.
     Choose the bit rate (NMEA 2000: fixed 250 kbit/s).
   - **LIN, RS485, NMEA 0183:** just enter the **RX pin** of the transceiver (e.g. LIN module, RS485 converter) and the
     baud rate. The pin of a module that is running works too. The panel needs a free serial port for this – if all are
     in use, switch one module off for a moment.
2. Enter the **number of signals/buttons** and give them names (e.g. “interior light”, “pump”).
3. **“Start capture”** – first 10 s of **quiet**: don't touch anything. This way the page learns what changes on its
   own (counters, readings).
4. Then for each signal: **switch on, wait 2 s, switch off – 2 to 3 times**, then “Next”.
5. At the end the page shows per signal the **identifier, byte and bit** (NMEA 0183: the field) that changed only
   with it. **“Save result”** and **“Save raw data”** and send both to us.

At the start the log shows which port is being listened on (e.g. “UART3 RX 21 8N1” or “CAN TX 20 RX 19”). By hand it
also works over the serial console: `mitschnitt can [kbit]`, `mitschnitt lin <rx> [baud]`,
`mitschnitt rs485 <rx> [baud] [8e1]`, `mitschnitt nmea <rx> [baud]`, `mitschnitt stop`.

## Read a Bluetooth device *(Beta, from 0.2.70)*

For **any Bluetooth device the panel does not know yet** – batteries, heaters, charge controllers, sensors, gas
gauges … The page connects directly to the device, reads services, values and notified data and turns them into a
report we can use to add the device. This replaces the nRF Connect screenshots.

**[➜ Open the “Read Bluetooth device” tab](https://cyclemat.github.io/simple-open-camper/diagnose/#bt)** – works with
**Chrome on Android** and with Chrome or Edge on PC/Mac (not iPhone/iPad, not Firefox).

1. Close the device's manufacturer app completely and stand close to the device.
2. Press **“Choose device and read”** and tap the device in the window.
3. Wait about 20 seconds, then press **“Share”** and send the report via WhatsApp, Discord or GitHub.

- **Switch “send the read requests of known batteries”** – enable for batteries only. The page then also sends the
  read requests of LiTime, JBD, JK and Daly and records whether an answer arrives. These only query data.
- **Browser limits:** it only shows services from a fixed list of common services (more can be entered in the field
  below it), no Bluetooth address and usually no raw advertising data.
- **Android app “SOC BT-Check”** – sees everything (address, advertising data and unknown services too) and creates
  the same report: install [`tools/soc-bt-check.apk`](https://github.com/cyclemat/simple-open-camper/tree/beta/tools)
  by hand. Source code: `tools/bt-check/`. *(Beta, tested on one phone)*
  From app version 0.2.0 the switch “Detect battery and show values” recognises the battery types the panel knows
  and shows the values live. *(Beta, only checked on the PC with test data)* Guide:
  [SOC BT-Check](EN-BT-Check).

See also: [Troubleshooting and maintenance](EN-Troubleshooting) · [Tools](EN-Tools)
