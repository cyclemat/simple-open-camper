# 📐 Calming the tilt reading (MPU-6050)

**Settings → Devices → [Satellites](EN-Satellites)**

Something always moves in a camper: people walking around, wind pushing. To keep the value from jumping, the
satellite smooths in several stages – all adjustable in the web UI:

| Stage | Default | Effect |
|---|---|---|
| Low-pass in the sensor | 5 Hz | filters vibration inside the MPU-6050 already |
| Median | last 5 values | single outliers are dropped |
| Time filter | 2 s | moving average (0 = off) |
| Dead band | 0.2° | smaller changes are not reported |
| Only when still | from 3 °/s | while the sensor rotates (gyro), the last value is held until 1 s of rest |

Set the **zero point** with a button while the vehicle is level. Axes can be swapped and inverted if the board is
mounted the other way round.

On the panel this becomes the **[spirit level](EN-Spirit-Level)**: a tile
with centimetres per side/wheel, set up in the editor with its own zero point and an orientation wizard.

---

← Back to [Satellites](EN-Satellites)
