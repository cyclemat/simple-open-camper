# Sound & music (P4)

**Settings → Sound & music** (P4 only)

### 🔊 Sound & music (P4 only) *(beta)*

The P4 has a speaker connector (I2S amplifier). The panel plays **MP3 files from its SD card** through it – no internet,
no phone needed.

> ℹ️ **The core of this feature is warning and alert tones** (e.g. an announcement when the gas bottle is almost
> empty). **Music playback is just a gimmick**: it is part of the warning-tone playback function and uses the same
> player – not a full music player.

- **Music:** put MP3s into the **`music`** folder of the SD card. "Music" tile (device list → Musik): **short tap =
  play/pause**, **long press** = player window with title, controls and volume. Tracks play in alphabetical order and
  start over at the end.
- **Alert tones and announcements:** built-in **gong, beep, alarm** or your own MP3s in the **`sounds`** folder (e.g.
  "gas low.mp3"). If music is playing it pauses briefly and then continues.
- **In rules:** actions **"Play sound"** (tone or announcement) and **"Music"** (play, pause, stop, next/previous,
  volume) – e.g. an **alarm clock** (trigger "daily at 7:00" → play music), a **gas warning** (gas tile below 15 % →
  announcement) or a **doorbell** (Zigbee button → gong).
- **Settings in the editor only** (Settings → **Ton & Musik**): on/off (off by default), separate volume for music and
  alerts, track list, test tones.
- Lean: the MP3 decoder is [minimp3](https://github.com/lieff/minimp3) (public domain, about 30 KB). The audio part
  lives in PSRAM (buffers and the decoder's working memory), needs only a few KB of the scarce internal RAM and frees
  its buffers 20 s after playback. The amplifier is off while silent (no hiss).
- Wiring: speaker (e.g. 4–8 Ω, 2–3 W) on the CrowPanel's speaker connector. Pins per Elecrow's examples: BCLK GPIO 22,
  LRCK GPIO 21, data GPIO 23, amplifier enable GPIO 30 (low = on) – checked on a P4 V1.2 with a speaker.

---

← Back to the [start page](EN-Home)
