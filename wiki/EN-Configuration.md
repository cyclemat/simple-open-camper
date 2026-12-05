# Configuration (modules, languages)

## ⚙ Configuration

### Enabling and disabling modules (`platformio.ini`)

| Section | Switch | Meaning |
|---|---|---|
| `[features]` | `wled = 1` | WLED over MQTT |
| | `cerbo = 1` | Victron Cerbo GX over MQTT |
| | `lang = de` | Language of the panel UI: `de`, `en`, `es`, `fr` |
| | `hymer = 1` | Hymer Connect over Bluetooth (switch on/off in the settings; satellite: `[sat] hymer`) |
| `[truma]` | `cpplus = 1` | build in Truma CP Plus over LIN (off by default, switched on in the web interface) |
| | `lin_uart`, `lin_rx`, `lin_tx`, `lin_en` | preset of the LIN connection in the web interface (default UART2) |
| | `inetx = 1` | Truma iNet X over Bluetooth (switch on/off in the settings) |
| | `inetbox = 1` | classic Truma iNet Box over Bluetooth *(beta)* (off by default, switch on/off in the settings) |
| `[alde]` | `enabled = 1` | build in Alde over LIN (off by default; the panel is LIN master); model, baud rate, checksum and red bus are chosen in the web interface, the values below are only presets |
| | `model` | `3020`, `3030` or `3031` (= 3030 Plus) |
| | `baud`, `checksum` | 19200 / auto; possibly 9600 on the 3020 |
| | `red_uart`, `red_rx` | 3030 only: internal bus, read-only (−1 = off) |

Truma LevelControl, Mopeka and Victron are always built in and switched on or off on the panel under
**Einstellungen → Gas/Heizung** or **Victron**. Disabled protocols are not scanned and don't load radio and Wi-Fi.

### 🌍 Languages & dictionaries

| Part | Languages | Selection | Dictionary | Tool |
|---|---|---|---|---|
| **Panel** (screen) | German, English, Spanish, French | `lang` under `[features]` in `platformio.ini` | `src/i18n/<code>.h` | `tools/i18n_update.py` |
| **Browser editor** | German, English | automatically like the panel, or `http://<panel>/?lang=en` | `web/i18n/<code>.json` | `tools/i18n_editor.py` |

The texts in the source code are German – they are also the **key** in the dictionary. If a translation is
missing, the German text is shown; nothing breaks. Device names are never translated.

#### 📖 Panel dictionary (`src/i18n/<code>.h`)

One line per text: German on the left (do not change), translation on the right, followed by the source location.

```c
{"Einstellungen", "Settings"},                       // src/ui/ui_settings.cpp:1424
{"vor %ld Min.", "%ld min ago"},                     // src/ui/ui_gas.cpp:29
{"Kein Echo – Sensor richtig angebracht?", ""},      // empty = stays German
```

**New language** (e.g. Italian):

1. `python tools/i18n_update.py it` – creates `src/i18n/it.h` with all texts (right side empty).
2. Translate the right side.
3. Set `lang = it` in `platformio.ini` and build.

#### 📖 Editor dictionary (`web/i18n/<code>.json`)

A JSON object: German text → translation. `{}` stands for a variable part (number, name …) and is inserted into
the translation in the same order.

```json
{
 "Einstellungen": "Settings",
 "vor {} Min.": "{} min ago",
 "„{}“ heißt danach überall „{}“ – auch in Home Assistant.": "“{}” will then be called “{}” everywhere – including Home Assistant."
}
```

**New language** (e.g. French):

1. `python tools/i18n_editor.py fr` – creates `web/i18n/fr.json` with all texts (translations empty).
2. Translate the values.
3. Run `python tools/i18n_editor.py` again – it injects the dictionaries into `web/editor.src.html` and
   `web/editor.html`. Then build and upload.

#### ✍️ Rules for translators

- **Never change the left side / the key** – that is how the text is found in the code.
- **Keep placeholders:** on the panel `%s`, `%d`, `%u`, `%ld`, `%.1f`; in the editor `{}`. Count and order must match.
- **Keep leading/trailing spaces** (e.g. `"  ·  Boiler "`) – such pieces are combined with other texts.
- The panel fonts cover the Latin-1 range (á é í ó ú ñ ç à è ê ü ß …), but e.g. not "œ" and no non-Latin scripts.
- **New texts in the code:** `python tools/i18n_update.py` or `python tools/i18n_editor.py` add them to every
  dictionary; with `--report` they only show what is missing.

Pull requests with new or improved translations are very welcome!

### SMHUB Nano

- **Network mode:** On the Nano, enable "Allow External" under **Settings → MQTT**. Enter the Nano's IP on the
  panel (port 1883, base topic `zigbee2mqtt`).
- **Router mode:** On the panel choose **Netzwerk → Router** (the panel restarts). On the Nano select the panel
  Wi-Fi (2.4 GHz) – name and password are shown on the panel. The editor is then at `http://192.168.4.1/`.
- **Radio channels:** Wi-Fi and Zigbee share 2.4 GHz. Zigbee2MQTT uses channel 11 by default → keep the panel
  Wi-Fi on 13. In combined mode the panel Wi-Fi follows the channel of your home Wi-Fi.
