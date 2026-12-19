# Installation and flashing

> ⚡ **Easiest way:** the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) – Chrome or Edge on a PC, connect via USB, pick the firmware. Details under [Troubleshooting and maintenance](EN-Troubleshooting).

## 📦 Installation

1. Install VS Code and PlatformIO, open this folder (path without spaces, e.g. `C:\zp\simply-open-camper`).
2. Connect the board to the USB-C port labelled **"UART"** – that is also where the logs come out.
3. Choose the environment: `waveshare-7b`, `crowpanel-p4` or `crowpanel-146` (in the PlatformIO menu), then
   **PlatformIO: Upload**. On the Waveshare the **first build takes 10–20 minutes** because the Arduino framework is
   rebuilt with custom settings (XIP from PSRAM against flicker, NAT for combined mode).
4. Before uploading, the terminal waits for **Enter** – time to plug in.
5. The panel then guides you through the setup.
6. When you first open the editor (`http://<panel>/`), set your own **access password** (factory default
   `panelsat`). Forgotten? Reset it on the panel under **Settings → Network** (round panel: serial command `webpw`).

> 💡 **CrowPanel P4 only:** on the P4, Wi-Fi and Bluetooth run on a separate radio chip (ESP32-C6) with its **own
> firmware**. Flashing above only touches the panel – it does not change the radio chip. For the best Wi-Fi/Bluetooth
> stability (and the switchable Bluetooth), once press **“Load our radio chip firmware”** under **Settings → Info →
> Radio module**, or in the editor under **Info** – the panel fetches the matching radio-chip firmware from the
> internet and writes it itself, then restarts. Only needed if Wi-Fi/Bluetooth act up; the online flasher cannot reach
> the radio chip. More: [Web interface](EN-Web-Interface).
