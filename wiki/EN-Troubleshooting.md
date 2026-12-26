# Troubleshooting and maintenance

### 🛠 Maintenance and diagnostics

- **🩺 [Diagnostics page](EN-Diagnostics) (easiest):** connect the device via USB, press “Connect” and “Create
  report” in the browser (Chrome/Edge) – attach the file to an issue. Also log, crash detection, all commands as
  buttons, screenshot and bus capture. *(from 0.2.65)*
- **⚡ [Online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) (easiest):** open it in the browser (Chrome or Edge on a PC), connect the device via USB,
  pick the firmware – no download, no installation. Sections **Panels** and **Satellites and accessories**, per device
  **"Firmware only (update)"** (settings stay) or **"Complete (set up anew)"**; P4 and round panel also in
  **Español** and **Français**.
- ⚠️ **All S3 panels from 0.2.27: new flash layout** *(beta)* – Waveshare 7B, 4.3B, 7" 800 × 480, CrowPanel Advance
  7" (S3) and the round CrowPanel 1.46" get 2 × 6 MB program instead of 2 × 4 MB like the P4 and Freenove (the file
  system shrinks from 7.9 to 3.9 MB). Flash **"Firmware only (update)"** once with the online flasher – it writes the
  new layout too. **Settings stay**, and **tile layout, rules and images move over by themselves on the first start**
  (the panel reads the old file system and writes it anew; the first start takes a little longer). To be safe, back up
  first anyway (Settings → Backup to SD). Updates via the app keep working with the old layout as long as the firmware
  fits – otherwise the panel says the online flasher is needed once.
- ⚠️ **P4 from 0.2.65: flash layout 2 × 7 MB** *(Beta)* – the firmware grew beyond 6 MB (Waveshare 4", NMEA 2000
  edition, language versions). Flash **"Firmware only (update)"** once with the online flasher – it writes the new layout
  too. **Settings stay**, and **tile layout, rules and images move over by themselves on the first start** (the file
  system gets smaller for that: 1.9 instead of 3.9 MB). Back up first anyway (Settings → Backup to SD). Updates via the
  app keep working with the old layout as long as the firmware stays below 6 MB – otherwise the panel says the online
  flasher is needed once.
- ⚠️ **P4 from 0.2.7: new flash layout** (2 × 6 MB program instead of 2 × 4 MB, the firmware no longer fitted). Flash
  **"Firmware only (update)"** once with the online flasher – it writes the new layout too, **settings stay** (Wi-Fi,
  devices, passwords). The **file system is empty afterwards**: back up the tile layout, rules, background and logo
  images first (Settings → Backup to SD) and restore them afterwards. An update via the web interface is rejected by a
  P4 with the old layout ("file too large") – then once via USB.
- **Web flasher on your own computer:** double-click **`flasher.bat`** in the project folder (or `python tools/flasher.py`). It starts a small
  web server for this computer only and opens **http://localhost:8765/flasher/** with the sections **Panels** and
  **Satellites and accessories**. Per device: firmware from the **GitHub release** or the **locally built** one, and
  **"Nur Firmware (Update)"** (settings stay) or **"Komplett (neu einrichten)"** (everything erased). Chrome or Edge.
- **Debug log (troubleshooting):** switch on in the web interface (panel: editor → Settings → Info; satellites,
  Victron display, extra displays: card "Fehlersuche"), **off by default**. Records every firmware message with the
  time, plus memory, Wi-Fi and connections (MQTT, Cerbo …) every 60 s and the reason for the last restart (crash,
  watchdog, brownout). With an SD card (P4, Waveshare, CYD with card slot) as files `log-NNNNN.txt` (up to 1 MB each,
  the last 10; panel: `panel/logs`, CYD: `logs`), otherwise the last 8–64 KB in memory. View, download and delete
  right in the browser. When off it uses no memory.
  From 0.2.29 panels also write the memory table of the start steps and all tasks with their stack reserve into the
  log once, a good minute after the start (or after switching the log on) – like the commands `boot` and `tasks`, just
  without a cable. The warning "Interner RAM knapp" (internal RAM low) appears at most once a minute, immediately on
  a new low.
- **Radio module (P4):** the ESP32-C6 radio chip (Wi-Fi/Bluetooth, ESP-Hosted) has its own firmware. If it does not match
  the panel firmware, editor → Settings → Info and the panel's Info page show the versions and the button **Update radio
  module**: the panel downloads the matching file from the internet and writes it itself (about a minute), then restarts.
  Without internet: put the file as `c6.bin` on the SD card and use “From SD file”. No automatic update. The online
  flasher cannot reach the radio chip (it sits behind the P4 on the SDIO bus).
- `tools/embed_web.py` packs the editor gzip-compressed into the firmware on every build.
- `tools/upload_wait.py` waits for Enter before uploading (`PANEL_UPLOAD_NOWAIT=1` disables it).
- `pio run -e check-all` builds a test variant with **all** modules (not meant for uploading).
- **32 instead of 16 network sockets (P4 and round panel)**: since 0.2.8 the published firmware files come from the
  environments `crowpanel-p4-sock32` and `crowpanel-146-sock32` (own project folders `p4-sock32/` and
  `crowpanel146-sock32/`). The web server, built-in MQTT broker, Tailscale, Home Assistant and UDP share the socket pool;
  with 16 the web server hung when many services ran at once. The socket count is baked into the precompiled framework
  libraries, so the **first build** recompiles them (**1–2 hours**, own package folder, the normal environments stay
  untouched). On the P4 the versions of the radio-chip components are pinned (`tools/pin_components.py`, otherwise no
  Wi-Fi). These environments also keep the Bluetooth host memory and (P4) the network buffers in PSRAM, give the
  Bluetooth host task a larger stack, and the round panel allows 5 instead of 3 simultaneous Bluetooth connections. The
  environments `crowpanel-p4` and `crowpanel-146` (16 sockets, 3–4 minute build) remain as a fallback. Tested on the P4,
  not yet on the round panel *(beta)* – if it causes problems, we go back to 16.
- **Bluetooth and Wi-Fi share the antenna.** The continuous scan (Victron, Mopeka, Ruuvi …) therefore listens only
  12–15 % of the time; new values arrive roughly every 5–10 s, the tile shows their age. When no search is running, the
  panel listens only to the configured devices (controller whitelist, up to 12 devices) – other devices on the campsite
  no longer load it. After start-up and every 10 minutes (if a device is missing) it listens openly for one minute. While
  the editor or the app is in use, the P4 keeps scanning sparingly (5 %), the S3 panels pause the scan. *(Beta)*
- Only needed if you change fonts, icons or the editor:

```sh
python3 tools/gen_icons.py     # icons: downloads Phosphor SVGs, renders with headless Chrome (or node tools/gen_icons.js with react-icons + sharp)
python3 tools/gen_fonts.py     # LVGL fonts from Inter + icons
python3 tools/build_editor.py  # web/editor.src.html -> web/editor.html
python3 tools/eagle_pins.py <schematic.sch>  # pin assignment from an Eagle schematic (e.g. a new CrowPanel revision)
```


#### 🐞 Finding and reporting problems

**1. Switch on the debug log** (see above), reproduce the problem and download the log in the browser. It also shows
why the panel restarted last time.

**Panel info tiles** *(from 0.2.63, beta)*: while the debug log is on, the panel offers its own values under the device
**"Panel-Info"** for tiles and rules: **uptime** (h), **free memory (internal)**, **largest free block (internal)**,
**lowest free since start (internal)**, **PSRAM free** (KB), **Wi-Fi signal** (dBm) and **last restart unexpected** (on
after a crash, watchdog or brownout; the reason is shown in the sub line). That shows the stability right on the
display. With the debug log off the tiles have no values (faded). The module costs no extra memory – it only reads the
values when a tile shows them.

**2. Serial console:** connect the panel to the PC with the USB cable you use for flashing and open a terminal at
**115200 baud** – e.g. the serial monitor of PlatformIO or the Arduino IDE, PuTTY or any other terminal program. Type a
command and press Enter. Opening the port may restart the panel; that is normal. The console shows all firmware
messages live – even if the display stays black.

**Display or web interface not working?** Then switch the debug log via the console: `log an` (stays on after a
restart), `log zeigen` prints the last 8 KB, `log aus` switches it off again. With an SD card the files end up in
`panel/logs` and can be read on a PC.

| Command | What it shows or does |
|---|---|
| `help` | all commands this firmware knows |
| `debug` (also `info`, `status`) | firmware version, uptime, **reason of the last restart** (crash, watchdog, undervoltage), memory, WiFi with signal strength and IP, MQTT, connections |
| `boot` | memory use during start-up, step by step |
| `tasks` | running tasks with their stack reserve |
| `ramspur an`, then `reboot`, after about 1 min `ramspur` | ESP32-S3 panels only *(beta)*: records **one** start-up and lists who uses how much internal memory (size, start step, caller) – helps us when memory runs low. Off by default and switches itself off again after that one start; `ramspur aus` cancels it |
| `sockets` | network connections in use |
| `ble` | counts the Bluetooth devices nearby for 20 seconds |
| `log`, `log an`, `log aus`, `log zeigen` | debug log: state, on/off, print the last 8 KB |
| `rs485`, `can`, `can mit`, `can stop`, `dio`, `do 0 ein` | RS485, CAN and inputs/outputs (only boards and firmwares with these modules) |
| `votronic`, `hobby`, `hymer`, `vctl`, `rules` | state of the respective module |
| `touch` | round CrowPanel: raw touch values for 20 s |
| `lcd`, `lcd takt 14`, `lcd puffer 20`, `lcd sync pclk 0`, `lcd speichern`, `lcd zurück` | ESP32-S3 panels (Waveshare, CrowPanel S3): show the display timing and change it without new firmware – the pixel clock applies at once, buffer and edges after `lcd speichern` and a restart; `lcd zurück` restores the defaults |
| `c6update`, `c6datei` | P4: update the radio chip from the internet or from the SD card |
| `screenshot` | send a screenshot – fetch it with `tools/screenshot.py`, see [Tools](EN-Tools) (from 0.2.30) |
| `lin`, `lin assistent`, `lin mitschnitt`, `lin stop` | Truma CP Plus on the LIN bus: bus capture, see [LIN capture](EN-Truma-LIN-Capture) (from 0.2.41) |
| `zb …` | P4 with Zigbee module: Zigbee diagnostics (`zb`, `zb list`, `zb diag` …) |
| `webpw` | reset the web interface password to `panelsat` |
| `reboot` (`neustart`) | restart |

Satellites, the Victron display and additional displays have the card "Fehlersuche" (troubleshooting) in their web
interface for this.

**3. Typical problems**

- **Display flickers or shows glitches** (mainly Waveshare with ESP32-S3):
  - Only at **low brightness**? Then it is the backlight – set the brightness a little higher.
  - Only on pages with a **background image** or many tiles? The ESP32-S3 reads the picture from PSRAM all the time;
    a lot of simultaneous work (WiFi, Bluetooth, picture) can slow it down briefly. Try without a background image.
  - **Stripes, shifted picture or restarts** together with flicker: often the power supply – use 5 V with at least
    2 A and a short, good USB cable. After a restart `debug` shows "Unterspannung" (undervoltage).
  - Please report with: device and board revision, firmware version, a **video** (phone, slow motion welcome),
    brightness, the affected page (with/without background image) and the output of `debug`.
  - **Try it yourself** (ESP32-S3 panels): `lcd` shows the timing. `lcd takt 14` lowers the pixel clock immediately
    (default 16 MHz, 7B 22.9 MHz) – if it gets better, keep it with `lcd speichern` (save). Then try `lcd puffer 20`
    (more buffer) and the edges (`lcd sync pclk 0`), each followed by `lcd speichern` and `reboot`. If the picture is
    wrong afterwards: `lcd zurück` (reset). Please report the value that helps together with the output of `lcd`.
- **Panel restarts:** `debug` shows the reason (crash, watchdog, undervoltage). Switch on the debug log and send the log
  that covers the restart.
- **A device does not appear or values stay empty:** `ble` (is the device in range?), `debug` (WiFi signal in dBm, MQTT
  connected?).
- **Web interface not reachable or password forgotten:** `debug` shows the IP address, `webpw` resets the password.

**4. Reporting:** as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues). Please include:

- device (code from the table above, e.g. `WS-S3-7B`) and board revision
- firmware version (editor → settings → info, or `debug`)
- what happens, what you expected and how to reproduce it
- a photo or video for display problems
- the debug log or the output of `debug` and `boot`

Before uploading, blank out WiFi names, IP addresses outside your home network and credentials.



## ⚠ Known limitations

| Problem | What to adjust |
|---|---|
| Picture flickers/drifts | Lower `LCD_PCLK_HZ` in `src/app_config.h` to 21 or 18 MHz |
| Touch mirrored/rotated | `TOUCH_SWAP_XY`, `TOUCH_INVERT_X/Y` in `src/app_config.h` |
| Bounce buffer artefacts | Set `LCD_BOUNCE_BUFFER_PX` to 0 |
| No MQTT in router mode | "Allow External" enabled on the Nano? Broker running? Status is shown under **Info** |
| SD card not detected | Format FAT32/exFAT, restart the panel; if needed lower `SD_FREQ_KHZ` |
| Panel restarts with large Zigbee networks | Check the log on "UART"; "Interner RAM knapp" shows where memory gets tight |
| No log on the PC | Use the **"UART"** port, not "USB" |
| Missing umlauts | Run `python3 tools/gen_fonts.py` again |
| `IncompatiblePlatform … 6.2.0-post.1` | Install `pioarduino==6.2.0` in PlatformIO's Python (pioarduino issue #563) |
| `whitespace character in project paths` | Move the project to a path without spaces |

- The board doesn't report whether USB power is present – "USB / battery" is estimated from the voltage trend.
  The 7B has no RTC chip; without internet the time is lost on power failure.
- The 7B's UART header shares its interface with RS485 (switch on the board).
