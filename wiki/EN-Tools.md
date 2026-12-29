# Tools

Small helpers around the panel. The programs are in the project's `tools/` folder and need Python 3.

## 📸 Screenshot

Shows exactly what the panel is displaying right now – handy for bug reports on GitHub or for guides. Works from
firmware **0.2.30** on all panels with a frame buffer (Waveshare, CrowPanel S3 and P4). Not on the round CrowPanel 1.46"
and the Freenove 2.8" – they have an SPI display without a frame buffer.

### In the browser (no cable)

Web interface → **Settings → Info** → at the bottom **"Download screenshot"**. The browser saves a BMP file like any
other download (usually in "Downloads").

### Over USB: `tools/screenshot.py`

For panels without Wi-Fi or when the web interface doesn't work.

1. Connect the panel to the PC with the USB cable you use for flashing.
2. Install pyserial once: `pip install pyserial` (or use PlatformIO's Python:
   `~/.platformio/penv/Scripts/python.exe` on Windows, `~/.platformio/penv/bin/python` on macOS/Linux).
3. Run: `python tools/screenshot.py`
4. The program finds the serial ports and lists them with a number (typical ESP32 ones are marked, e.g. `[Espressif]`
   or `[CH34x]`). Type the number and press Enter – or just Enter for the first one.

The image is saved as **PNG in the user's Pictures folder**, named `soc-screenshot-YYYYMMDD-HHMMSS.png`:

| System | Folder |
|---|---|
| Windows | the user's "Pictures" (also if it was moved, e.g. to OneDrive) |
| macOS | `~/Pictures` |
| Linux | the user's pictures folder (`xdg-user-dir PICTURES`, otherwise `~/Pictures` or `~/Bilder`) |

If the folder doesn't exist, the program asks where to save.

More calls:

```
python tools/screenshot.py COM12              # given port, no selection
python tools/screenshot.py COM12 image.png    # given file
```

**Notes**
- The port must not be open elsewhere at the same time (e.g. the VS Code serial monitor) – close it first.
- The panel does not restart when the port is opened (the program keeps DTR/RTS off).
- Over the built-in USB (Waveshare 7B, P4) it takes one or two seconds. Panels with a USB-serial converter (115200 baud)
  need 10 to 60 seconds depending on the image – the program shows the progress.
- If it says "Data garbled", a log message got in between: just run it again.
- The screenshot shows the frame buffer. If the screenshot is clean but the display is garbled, the problem is the
  transfer to the display (timing) – see `lcd` in [Troubleshooting](EN-Troubleshooting).

## ⚡ Flasher

- **[Online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)** – flash the firmware in the browser
  (Chrome or Edge).
- **Local flasher** without internet: `python tools/flasher.py` (or double-click `flasher.bat` in the project folder)
  runs the same flasher on your own computer.

## 🔎 SOC BT-Check (Android app)

Reads a Bluetooth device, recognises known battery types and creates a report for sharing – separate page:
[SOC BT-Check](EN-BT-Check). *(Beta)*

## 🖥 Serial console

Commands like `debug`, `log an` or `screenshot` via a terminal at 115200 baud – all commands in
[Troubleshooting](EN-Troubleshooting).
