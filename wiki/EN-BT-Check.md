# 🔎 SOC BT-Check (Android app)

A small Android app that reads a Bluetooth device – for example a battery the panel does not know yet – and passes
everything on as a text report. It also recognises the battery types the panel already knows and shows their
values. *(Beta, from app version 0.2.1)*

**[➜ Download the app (soc-bt-check.apk)](https://github.com/cyclemat/simple-open-camper/blob/beta/tools/soc-bt-check.apk)**
– tap "Download raw file" on that page. Android 7 or newer. The app is in German and English and follows the
language of your phone.

## What is the app good for?

- **The panel does not recognise your battery.** The app tells you which type it is – the panel uses the same name,
  so you can assign it there by hand.
- **Your battery is completely new to us.** The app reads everything we need to support it. You send us the report
  via Discord, GitHub or WhatsApp. This replaces the nRF Connect screenshots.
- **You just want a quick look at the values** without the manufacturer's app.

The app only reads. It switches nothing and changes nothing on the device.

## Installing

1. Download the file to your phone using the link above.
2. Tap the file. Android asks whether your browser may install apps – allow it once ("Allow from this source").
3. On the first scan the app asks for the Bluetooth permission ("Nearby devices") – allow it.

A newer version is installed the same way, simply over the old one. The version number is shown at the top of the
app.

## Reading a device and sending the report

1. **Close the manufacturer's app completely.** Most devices accept only one connection.
2. Tap **"Scan for devices"** and stand close to the device – it will be at the top of the list.
3. Tap the device. The app connects, reads all details and listens for 15 seconds.
4. Tap **"Share"** and send the report.

The report contains the name, Bluetooth address, signal strength, the raw advertising data, all services with their
values and everything the device sent. You can delete the address from the text before sending.

## Detecting a battery and showing its values

Turn on the switch **"Detect battery and show values"** before tapping the battery. Please use it for batteries
only, not for heaters or other devices.

1. The app tries, one after the other, the read requests of the battery types that can match your battery.
2. If one answers, the battery page appears: state of charge, voltage, current, power, cell voltages, temperatures,
   cycles, charge and discharge switches and protection messages. The values are read again every two seconds.
3. The top line says **"Detected as …"** – that is the type you select in the panel (see [Batteries](EN-Batteries)).
4. **"Report"** disconnects and shows the text report including the detected values.

### Types the app knows

| Type | Status |
|---|---|
| JBD | decoding checked with real data from a Supervolt battery |
| JK, Daly/Bulltron, LiTime, ANT, Berger, BT-Battery (PowerBoozt, Wattstunde Nova) | checked with test data only |
| Super-B, Power Quarry, Renogy (battery, Pro, Smart Shunt), Eco-Worthy, Vatrer, Enerdrive/TBS | checked with test data only |
| Offgridtec/Topband/Wattstunde, SmartBat, WattCycle, ECTIVE, intAct, Liontron | checked with test data only |
| CTEK Battery Sense, Büttner | checked with test data only; need the device code |

"Checked with test data only" means: the decoding is the same as in the panel, but in the app it has not yet run
against a real battery of that type. If you own one, we are happy about your report – even if everything is right.

**Field "Device code":** only needed for CTEK Battery Sense, Büttner and JBD batteries with a password. Otherwise
leave it empty.

## Wide search for unknown batteries

If no known type answers, the app asks **"Start wide search?"**. It then sends the read requests of all types
(about 30) to every writable characteristic of the device and records every answer in the report. This takes about
two minutes; keep the phone close to the battery meanwhile.

- These remain read requests only. For JBD and Super-B the sign-in is part of it.
- The app never writes to firmware-update services.
- If it finds something in the answers that looks like cell voltages or a pack voltage, the report lists it as a
  **guess**.

Please send the report afterwards – with an answer we can usually tell which protocol the battery speaks.

## If something does not work

| What happens | What helps |
|---|---|
| The device is not in the list | Close the manufacturer's app, switch the phone's Bluetooth off and on, move closer |
| "no connection after 20 s" | Another phone, the panel or the manufacturer's app is still connected – disconnect there |
| The battery page does not appear | The battery is unknown to us: start the wide search and send the report |
| The values stop and fade | The connection is gone – "Back" and tap the device again |

## Without installing: in the browser

The same read-out is available on the [diagnostics page](EN-Diagnostics) in the tab "Read a Bluetooth device" for
Chrome on Android. The browser sees less than the app though (no address, usually no raw advertising data, only
services from a fixed list) and does not show battery values.

## For tinkerers

The source code is in the project under `tools/bt-check/`. Each protocol is its own Java class in the folder
`proto/` and can be checked on a PC without a phone. Build without Gradle: `python tools/bt-check/build_apk.py`.

See also: [Batteries](EN-Batteries) · [Diagnostics page](EN-Diagnostics) · [Tools](EN-Tools)
