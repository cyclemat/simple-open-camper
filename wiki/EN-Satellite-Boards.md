# 🛰️ Satellites: chips and boards

**Settings → Devices → [Satellites](EN-Satellites)**

## Supported chips

One environment per chip in the PlatformIO menu:

| Environment | Chip / board | Analog (ADC1) | I²C (default) | Notes |
|---|---|---|---|---|
| `satellite` | ESP32 (WROOM, esp32dev) | GPIO 32–39 | 21 / 22 | most pins, GPIO 34–39 input only |
| `satellite-c3` | ESP32-C3 (Super Mini, DevKitM-1) – [on Amazon](https://link.amazon/B04vjKxhb) | GPIO 0–4 | 8 / 9 | small, 13 free pins, log over USB |
| `satellite-c3-oled` | ESP32-C3 with 0.42" OLED (ABrobot, 72 × 40) – [on Amazon](https://link.amazon/B00lVYc7g) | GPIO 0–4 | 5 / 6 (shared with the OLED) | shows a sensor value or the spirit level, see below |
| `satellite-s3` | ESP32-S3 (DevKitC-1) | GPIO 1–10 | 8 / 9 | log over the "UART" port |
| `satellite-c6` | ESP32-C6 (DevKitC-1, Super Mini) – [on Amazon](https://link.amazon/B0gJnV7Pv) | GPIO 0–6 | 23 / 22 | log over USB |

All need at least 4 MB flash. The web UI only lists the pins that the chip actually has free.

## ESP32-C3 with OLED

Environment `satellite-c3-oled`. On start the small display alternately shows a motorhome or a
caravan with "S.O.C.", then **automatically** – with an MPU-6050 tilt sensor a **two-axis spirit level** (bubble in a
circle, pitch and roll), otherwise the connected sensors one after another (e.g. temperature), without a sensor the
satellite's name and address. Can be fixed in the web interface ("OLED" card), as can brightness and rotation. The
MPU-6050 goes on the same pins as the OLED (SDA GPIO 5, SCL GPIO 6). To protect the OLED it briefly turns fully black
and fully white every 20 minutes.

## 16-channel relay board

Environment `satellite-relay16`, ESP32-WROOM-32E with 2× 74HC595 –
[relay board on Amazon](https://link.amazon/B0iiq4OLG), [USB-TTL adapter on Amazon](https://link.amazon/B02ciSu8U):

- The board has **no USB port** – to flash it you need a **USB-TTL adapter** with 3.3 V levels: adapter TX to board
  RX, RX to TX, GND to GND. To flash, hold **IO0 to GND while powering on** (or press BOOT), then release.
- It needs its **own 5 V supply** – the adapter is not enough (switching relays would otherwise make the voltage
  drop or the USB connection break). Connect the GND of board and adapter.
- Later updates go through the satellite's web interface, without the adapter (the relay board is the only
  satellite that keeps the small updater for this).
- **Slim firmware (since 0.2.28):** only relays, inputs, temperature sensors (DS18B20) and tank probes on the GPIOs
  plus the "more sensors". No Bluetooth sensors (Truma, Mopeka, Victron), no Hymer, no batteries, no heater on the
  LIN bus and no IR – use a second satellite for those. Data goes to the panel via Wi-Fi (MQTT/UDP) or RS485;
  Bluetooth is only used for setup by button.

## Waveshare 8-relay board (ESP32-S3-ETH-8DI-8RO) *(from 0.2.65, beta, untested)*

Online flasher **“Waveshare 8-Relais”**, environment `satellite-relay8` – [on Amazon](https://link.amazon/B01SHrA2S):

- **ESP32-S3** (16 MB flash, 8 MB PSRAM) with **8 relays** (1 changeover each, up to 10 A at 250 V AC or 30 V DC),
  **8 optocoupler inputs** (DI1–DI8), **isolated RS485**, real-time clock, buzzer and RGB LED in a DIN-rail case.
  Power **7–36 V** on the screw terminal (fits the 12 V on-board supply directly) or 5 V via USB-C.
- **Flash via USB-C** in the online flasher – no USB-TTL adapter needed. Updates also via USB-C (“Nur Firmware” keeps
  the settings).
- On first start the satellite creates **“Relais 1” to “Relais 8”** as switches and **“Eingang 1” to “Eingang 8”**
  (GPIO 4–11) as inputs. The relays sit on an I²C chip (TCA9554); in the web interface they appear like pins.
  Whether an input shows “on” with voltage applied is not verified yet – otherwise tick **“Invert”** for that input.
- **RS485** (GPIO 17 TX / 18 RX) is on the board – use it to connect the satellite to the panel by cable (the
  satellites' RS485 link). The 120 Ω termination is set by jumper.
- Not used: **Ethernet** (W5500) – data goes to the panel via Wi-Fi (MQTT/UDP) or RS485. Clock and SD slot stay
  unused as well.
- All features of a normal S3 satellite are included (Bluetooth sensors, batteries, more sensors …).
- ⚠️ Have **230 V on the relays connected by a qualified electrician** only.

## 4-channel MOSFET board *(Beta, untested)*

diymore „DC 5-60V 4 Way MOS Switch Module“, ESP32-WROOM-32E –
[on Amazon](https://link.amazon/B0bRpt0Lw):

- Environment `satellite` (regular ESP32). In the satellite's web interface create four outputs:
  **GPIO 16, 17, 26, 27** = channel 1–4 (active high). Status LED on GPIO 23. Pin map taken from the Tasmota template.
- Supply 5–60 V (12 V recommended) or 5 V via USB-C. N-channel MOSFETs up to 60 V switch the **negative side**
  (low side): load to plus, its minus to the output terminal.
- Being MOSFETs, the channels can be **dimmed and combined into colour lights** *(Beta)* – choose the “type” per entry,
  e.g. **4 × single-colour dimmer** (4 white strips), **RGB + dimmer** (colour strip plus a white one) or **RGBW** (one
  strip, white via the white channel); for warm/cold white strips “warm/cold white” (2 channels).
- Flashing: if the board does not show up via USB-C, use the UART header and a USB-TTL adapter as above.

---

← Back to [Satellites](EN-Satellites)
