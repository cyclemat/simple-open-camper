# Rules – automation in the panel

Rules switch things automatically: **when** something happens, **and if** a condition is true, **then** the panel
runs actions. Examples: a motion sensor switches the light on for 2 minutes, a Zigbee button dims the light, a
notification arrives on your phone when the battery drops below 20 %.

- The rules run **in the panel** – no browser, no Home Assistant, no internet needed.
- They are only evaluated when something happens (a device report, a time of day, a timer). There is no endless loop,
  which saves power and processing time.
- You edit them with **blocks** (Blockly) in the web interface. The panel serves the block editor itself, so the
  browser needs no internet.

**Which panels?** All P4 panels (CrowPanel P4 7"/9"/10.1" and 5", Waveshare P4 round), the round CrowPanel 1.46" and
the Freenove 2.8". The panels with ESP32-S3 and a large RGB screen (Waveshare 7B / 4.3B / 7", CrowPanel S3 7") have
no rules – there is no room left in their memory.

---

## Where are the rules?

| Where | What |
|---|---|
| Web interface, button **Rules** at the top (on a phone: bottom bar → Rules) | list of all rules: switch on/off, **run now**, status ("last 3 min ago", "running (waiting)", errors). Below it **edit rules** – opens the block editor full screen. |
| On the panel, Settings → **Rules** | switch rules on and off and run them for testing. Editing only works in the web interface. |

![Web interface: Rules button at the top right](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/menue_weboberflaeche.svg)

---

## How a rule is built

In the editor you drag blocks from the groups on the left onto the canvas. Each rule is one large block with three
slots:

```
┌ Rule  [Hall light]                       active ☑
│ when       ← trigger (one or more)
│ and if     ← condition (optional)
│ then       ← actions (in order)
└
```

Several triggers below each other mean **or**: each of them starts the rule. The actions run from top to bottom. At
the end press **Save** (top right in the editor) – only then does the panel take over the rules.

### Triggers ("when")

| Block | Fires when … | Example |
|---|---|---|
| **Button** … **key** 1–6 **short / double / long** | a Zigbee button is pressed | Tuya TS0044, key 1 short |
| **Zigbee** … **reports** … **equal** … | a Zigbee device reports a new value; "equal" empty = any value | motion sensor `occupancy` = `true`, door contact `contact` = `false` |
| **MQTT topic** … **reports** … **equals** … | a message arrives on a [custom MQTT topic](EN-MQTT#custom-mqtt-topics) – even with an unchanged value; "equals" empty = every message *(beta)* | push button on an ESP, `action` = `single` |
| **Device** … **changes** | a tile is switched on/off or has a new value (only devices with a tile) | house battery, gas bottle, light |
| **daily at** hh:mm | the time of day is reached | 07:30 light on |
| **every** n seconds/minutes | a timer runs out | check every 5 minutes |
| **after the panel starts** | the panel has restarted | set a defined starting state |

### Conditions ("and if")

| Block | Meaning |
|---|---|
| **Compare** (=, ≠, <, >, ≤, ≥) | compare two values, e.g. *level of house battery* < 20 |
| **and / or** | combine two conditions |
| **not** | invert a condition |
| **time between** … **and** … | only in this period, also across midnight (20:00–06:00) |

### Values (for comparisons)

| Block | Returns |
|---|---|
| **Value** … **of** (Zigbee) | a reading of a Zigbee device, e.g. `temperature`, `illuminance` |
| **Device** … (tile) | from a tile: **on/off**, **level** (%), **value** (e.g. temperature) |
| **on / off**, number, text, true/false | fixed values to compare with |

### Actions ("then")

| Block | Does |
|---|---|
| **Zigbee** … on / off / toggle | switch a Zigbee device |
| **Zigbee** … **set** … **to** … | set any value, e.g. `brightness` to 120 |
| **Device** … on / off / toggle | switch a tile – exactly like tapping it on the panel (light, relay, Shelly …) |
| **Brightness of** … **to** … % | dim a light |
| **Device** … **dimmer by** … % – **below** … % start again at 100 % | one step darker per trigger, then bright again (dimming with one button) |
| **wait** n seconds/minutes | pause. If the trigger comes again meanwhile, **the rule starts over** – ideal for motion lights (the time is extended) |
| **Rule** … on / off / toggle | enable or disable another rule |
| **Message on the panel** | notice on the screen |
| **Notify phone** (title, text, priority) | push notification via ntfy – see below |
| **MQTT send to** … **content** … (keep) | writes to a topic of the MQTT broker, `{name of a tile}` is replaced – see [Custom MQTT topics](EN-MQTT#custom-mqtt-topics) *(beta)* |
| **Meshtastic message to** … (text) | message over the LoRa mesh, no internet – see [Meshtastic](EN-Meshtastic) *(beta)* |
| **Play sound** (gong / beep / alarm or announcement) | P4 with speaker only, see [Sound & music](EN-Sound-and-Music) |
| **Music** play / pause / resume / volume | P4 with speaker only |

**Values in text:** in "message on the panel", "notify phone" and "Meshtastic message", `{name of a tile}` is replaced
by its current value, e.g. `Battery {House battery}` → "Battery 18 %". Since 0.2.36 also (names stay German):

| Placeholder | becomes |
|---|---|
| `{GPS}` | position `52.52000,13.40500` (wired GPS receiver), without reception "no GPS reception" |
| `{GPS-Karte}` | map link (OpenStreetMap) to the position |
| `{GPS-Tempo}`, `{GPS-Höhe}` | speed in km/h, altitude in m |
| `{Uhrzeit}`, `{Datum}` | time and date, e.g. "14:05", "11.12.2026" |
| `{key}` | value of a device that is **not** a tile on the panel – by its internal key (advanced: field `key` in `http://<panel>/api/devices`) |

Example: theft alarm → notify phone "Camper is moving! {GPS-Karte}".

**Virtual switches** *(beta, since 0.2.33)*: switches without a device, e.g. "Night mode" or "Holiday" – created in the
editor at the bottom of the device list ([web interface](EN-Web-Interface)). In the blocks "Device … changes",
"Device …" (condition) and "Device … on / off / toggle" they can be picked like any other device – even without a
tile. That way a rule can, for example, dim the motion light at night while "Night mode" is on.

---

## Templates

The group **Templates** holds ready-made rules. They pick matching devices from your panel (first motion sensor,
first button, first light). Drag a template onto the canvas, check the devices, save.

| Template | What it does |
|---|---|
| **Motion light** | motion sensor reports motion → light on, wait 2 min, light off. Every new motion extends the time. |
| **Motion light on/off by button** | key 1 double → switch the rule "Motion light" on/off (e.g. off at night). Use together with the first one. |
| **Light by button** | key 1 short → toggle the light |
| **Dimming by button** | key 2 short → 20 % darker per press, below 10 % back to 100 % |
| **Battery low** | house battery changes **and if** level < 20 → phone notification "Battery only {House battery}" (panels with ntfy only) |

---

## Examples

**1. Awning light in the dark via motion sensor**

```
Rule "Awning"
  when       Zigbee [Motion sensor awning] reports [occupancy] equal [true]
  and if     time between 19:00 and 06:00
  then       Device [Awning light] on
             wait 3 minutes
             Device [Awning light] off
```

**2. Gas bottle almost empty – gong and notification**

```
Rule "Gas low"
  when       Device [Gas bottle left] changes
  and if     Device [Gas bottle left] level < 15
  then       Play sound [Gong]
             Notify phone  title "Camper"  text "Gas only {Gas bottle left}"  important
```

The repeat lock in the ntfy settings prevents a notification for every new reading.

**3. Light on in the morning**

```
Rule "Good morning"
  when   daily at 07:00
  then   Brightness of [Living room light] to 40 %
```

---

## Phone notifications (ntfy)

For the action **Notify phone** the panel needs internet and the free app **ntfy** (Android and iPhone, no account).

1. Install ntfy on the phone, tap **"+"**.
2. In the web interface **Settings → Network → Phone notifications (ntfy)**: switch it on. The panel suggests a long,
   random **channel** (anyone who knows the name can read along). Subscribe to this channel in the app.
3. **Send test message** – it has to arrive on the phone.
4. In the rules use the action **Notify phone** (or the template "Battery low").

More settings: your own **server** (default ntfy.sh) and an **access token** for protected channels, **repeat lock**
in minutes (the same notification not all the time), **quiet hours** from–to (notifications arrive silently, "urgent"
still with sound). Priority: silent, normal, important, urgent.
The encrypted connection to the server only exists while sending.

---

## Tips and troubleshooting

- **Rule does nothing?** Look at the status in the list ("not triggered yet" = the trigger never arrived). **Run now**
  runs the actions immediately – without trigger and without condition. That way you test the actions on their own.
- **Device missing from the selection?** The trigger "Device changes" and the action "Device …" only know devices with
  a **tile** on the panel. Zigbee blocks know all Zigbee devices. A device that no longer exists is shown as "(missing)".
- **Zigbee values** (`occupancy`, `action`, `contact` …) are named the way Zigbee2MQTT or the Zigbee module reports them.
- **Avoid loops:** a rule that listens to "Device X changes" and switches device X itself triggers itself over and over.
- The serial command `rules` shows all rules, their status and the last events (see [Troubleshooting](EN-Troubleshooting)).
- The rules are stored in the panel (`/rules.json`). **Note:** the SD [backup](EN-Web-Interface#backup) does not
  include them yet – before a full flash, write the rules down or take screenshots.
