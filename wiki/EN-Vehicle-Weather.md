# 🌦️ Weather

**Settings → Vehicle → Weather** (editor: tab Vehicle) · Status: *beta, untested on a device* · Connection:
internet (Open-Meteo) · since 0.2.44

The panel fetches the weather for its location from the internet and shows it as a **full page "Weather"** – now and
for the next 7 days. The single values are also in the device list under **"Weather"**, for tiles and rules.
Idea from [issue #20](https://github.com/cyclemat/simple-open-camper/issues/20).

The weather data comes from **[Open-Meteo.com](https://open-meteo.com)** – free, no account and no key (for private,
non-commercial use; data under CC BY 4.0).

## What it does

**Full page "Weather"** (select a page → *Full page: weather*):
- at the top **now**: weather symbol, temperature, conditions, place, feels-like temperature, wind with direction,
  gusts, humidity, air pressure, sunrise and sunset
- below the **next 7 days**: high and low, chance of rain, amount of rain
- side by side in landscape, one below the other in the portrait firmware; also in the live view in the browser

**Values in the device list ("Weather")** – as a tile or in rules:

| Value | Tile |
|---|---|
| Temperature (weather) – with the conditions as subline | value |
| Feels like, high today, low today (°C) | value |
| Wind (with direction), wind gusts (km/h) | value |
| Humidity (%), air pressure (hPa) | value |
| Rain today (mm), chance of rain today (%) | value |
| Precipitation now | on/off |

Example rule: *if "Wind gusts" above 50 km/h → message to the phone "Retract the awning!"*.

## Setup

1. **Settings → Vehicle → Weather**: switch on **Get weather**.
2. Set the **location** – one of two ways:
   - **GPS receiver** on a cable ([GPS](EN-Vehicle-GPS)): if it is set up and has a position, the panel automatically
     uses the current location. On the road it fetches new data as soon as the vehicle has moved a few kilometres.
   - **Place by hand**: type a place name into **Search place**, press **Search** and tap the right place. Latitude and
     longitude can also be entered directly. The search runs in the browser (phone/PC needs internet for it); the panel
     only gets the coordinates.
   - With a GPS receiver you can choose under **Location**: *from GPS, otherwise the place below* or *always the place below*.
3. Select a page and switch on **Full page: weather** – or drag single values onto the panel as tiles.

The panel fetches new data every **30 minutes**. **Update now** fetches it immediately.

## Good to know

- **The panel needs internet** (Wi-Fi with internet or a mobile modem). Without internet the last data stays; after
  3 hours it counts as outdated.
- **Privacy:** the location is **rounded to 2 decimal places** (about 1 km) before it is sent. Open-Meteo gets nothing
  else from the panel.
- **Encryption:** the P4 panels (and the round panel) fetch the data encrypted via **HTTPS**. The S3 panels (Waveshare,
  older CrowPanels) fetch it **unencrypted via HTTP** – an encrypted connection would need about 40 KB of the scarce
  internal memory there. Only the rounded location and the weather data are transferred.
- **Memory:** switched off, the weather needs no memory. Switched on, the download only runs for a second or two every
  30 minutes in a short task that ends afterwards.
- Diagnostics: serial command **`wetter`** (status, location, last values).

## Troubleshooting

| Message | Meaning |
|---|---|
| No location – GPS has no position … | GPS has no position (yet) and no place was entered by hand |
| No location entered | search a place or enter latitude/longitude |
| keine Verbindung (…) / no connection | the panel has no internet or Open-Meteo is not reachable – next try after 2 or 10 min |
| No weather data yet | just switched on, the first download comes within a few seconds |
