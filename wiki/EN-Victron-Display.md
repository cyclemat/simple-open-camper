# Victron Edition (own firmware)

**Part of [Victron](EN-Victron)** · own firmware

## 📟 Victron Edition (lean stand-alone firmware)

For everyone who only wants to see **Victron, gas and batteries**, there is the **Simple Open Camper – Victron Edition**,
a lean firmware for the 2.8" display
ESP32-2432S028R (“Cheap Yellow Display”, CYD-ESP32-2.8, about €15): Cerbo GX via WiFi, Victron devices, Truma LevelControl, Mopeka,
batteries with Bluetooth BMS and power stations, plus SuperSense, Simarine STRx, Ruuvi and SwitchBot as beta – as tiles, without a big
panel. **English or German.** The same firmware also exists for the Waveshare 7" with settings on the screen.
MultiPlus and Orion XS/Smart can be controlled there too (Orion: on/off and charging current, beta).

- **⚡ [Web flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/)** – install from the browser
  (Chrome/Edge), choose the language there
- Code, manual and ready-made files: [simply-open-camper-victron-beta](https://github.com/cyclemat/simply-open-camper-victron-beta)
- In this project: environments `satellite-cyd-victron` (German) and `satellite-cyd-victron-en` (English)

---

### 📐 Spirit level on the CYD *(from 0.2.35, beta, untested)*

The only new feature the CYD still gets. Sensor: an **MPU-6050** (GY-521) directly on connector **CN1** or a
**Ruuvi Tag** via Bluetooth.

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

---

← Back to [Victron](EN-Victron)
