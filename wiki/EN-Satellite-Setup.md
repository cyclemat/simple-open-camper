# 🛰️ Setting up a satellite

**Settings → Devices → [Satellites](EN-Satellites)** · firmware via the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) or PlatformIO

1. Flash the firmware: pick the matching environment in the PlatformIO menu (`satellite`, `satellite-c3` …) and
   click **Upload** – or `pio run -e satellite-c3 -t upload`. Internally the satellite is a separate PlatformIO
   project in the `satellite/` folder with its own package folder; the entries in the panel menu just hand over.
   That way panel and satellite don't keep reinstalling each other's framework.
2. Connect it to the panel – easiest **with the button** (see below), otherwise via the satellite's own Wi-Fi.
3. In the satellite's web UI assign the Bluetooth devices and the GPIOs. The web UI shows what each pin can do and
   warns about boot pins, boot button, LED and double use.

## 🔘 Connect to the panel with the button (recommended)

This gets a new satellite onto the network without typing Wi-Fi details – similar to Shelly or Hue:

1. On the panel tap **„Neuen Satelliten hinzufügen“** (add new satellite) under **Settings → Devices → Satellites**
   (editor: **Satellites** tab → “search new satellite”). The panel then searches via Bluetooth for 3 minutes.
2. On the satellite **hold the BOOT button for 3 seconds** (ESP32/S3: GPIO 0, C3/C6: GPIO 9, C5: GPIO 28). No button:
   **switch the power off/on 3× in quick succession**. It is then visible for setup via Bluetooth for **3 minutes**.
3. It shows up as **“Satellite-…”** – tap it or **“Set up”**.
4. The panel connects via Bluetooth, agrees on a secret key with the satellite (ECDH P-256) and transfers
   **encrypted** (AES-256):
   - the **Wi-Fi access** – matching the panel's operating mode:

     | Panel mode | The satellite gets |
     |---|---|
     | Camp Wi-Fi (panel is a client) | access to **that** network |
     | Router (panel opens the network) | access to the **panel Wi-Fi** |
     | Combined | the **panel Wi-Fi** (stays the same, even at another campsite) |
     | Wi-Fi off | **no setup** – satellites need Wi-Fi |

   - the panel's **satellite password**, so both match right away,
   - the panel's **MQTT broker** (address, port, user, password) – only if the panel uses one. The satellite then
     also sends via MQTT (to Home Assistant too).
5. The satellite connects, **reports its IP address** back (the panel shows it), restarts and from then on talks to
   the panel via **UDP** (with a broker also via MQTT).

The data only goes over the air after the button press on the device, and only encrypted – so nobody can push a
foreign Wi-Fi onto a satellite from a distance. If the panel's mode or network changes: hold BOOT on the satellite
again and set it up anew. Can be disabled at build time with `-DSAT_PAIR=0` (saves flash).

## Via the satellite's own Wi-Fi

Without Wi-Fi access the satellite opens the Wi-Fi **“SOC-Satellite-…”** (password `panelsat`). Connect – the page
usually opens by itself, otherwise **http://4.3.2.1/**. On first opening set your own access password, then Wi-Fi,
the way to the panel (UDP) and the satellite password (the same as on the panel). The satellite's own Wi-Fi also opens
at any time with 3× quick off/on.

On the panel, **tapping** a satellite in the list also takes it out again (**Remove**); in the editor this is called
**Forget**.

## 🩺 Troubleshooting over USB (from 0.2.66, beta)

The **[diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/)** also works on a satellite:
connect the satellite to the PC by USB, open the page in Chrome or Edge, **Connect**. Log, **report** and the commands
`info`, `tasks`, `boot`, `log`, `can`, `swift`, `fahrzeug`, `hymer`, `inetbox`, `ble`, `cibus`, `wlan`, `webpw`, `neustart`
work as on the panel (`hilfe` lists them), as far as the module is in the satellite. The **bus capture** (CAN, LIN,
RS485, NMEA) works too; for LIN/RS485/NMEA enter the RX pin on the satellite. Older satellites only know `swift` –
there the page reports “No answer”.

---

← Back to [Satellites](EN-Satellites)
