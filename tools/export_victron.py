# Erzeugt das eigenstaendige Repository "simply-open-camper-victron-beta" (Mini-Display nur Victron) aus diesem Repo.
# Quelle bleibt dieses Repo (Umgebung esp32-cyd-victron in satellite/); das Ziel ist ein schlankes PlatformIO-Projekt
# nur mit den Dateien, die diese Firmware braucht.
#
#   python tools/export_victron.py [Zielordner]      (Standard: ../simply-open-camper-victron-beta)
#
# Kopiert die Quellen, schreibt platformio.ini, README, .gitignore und den GitHub-Build. Dateien, die es im Ziel
# nicht mehr gibt, werden NICHT geloescht (bei Bedarf von Hand). Git-Befehle fuehrt das Skript nicht aus.
import os
import shutil
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
DST = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "..", "simply-open-camper-victron-beta"))

FILES = [
    "src/vicdisp/vd_main.cpp", "src/vicdisp/vd_main.h", "src/vicdisp/vd_ble.cpp", "src/vicdisp/vd_page.h",
    "src/sat/sat_display.cpp", "src/sat/sat_display.h", "src/sat/rd_client.h",
    "src/cerbo.cpp", "src/cerbo.h", "src/devsetup.cpp", "src/devsetup.h", "src/gx_find.cpp", "src/gx_find.h", "src/bms.cpp", "src/bms.h",
    "src/truma.cpp", "src/truma.h", "src/mopeka.cpp", "src/mopeka.h", "src/truma_inetx.cpp", "src/truma_inetx.h",
    "src/hymer.cpp", "src/hymer.h", "src/hobby.h", "src/hymer_tls.cpp", "src/hymer_tls.h", "src/settings.h", "src/sat_proto.h", "src/app.h", "src/web_server.h", "src/hymer_cloud.h", "src/truma_heat.h", "src/victron.cpp", "src/victron.h", "src/net.h",
    # Orion per Bluetooth bedienen; votronic.h nur als leere Kopfdatei (truma.cpp bindet sie ein, im Display aus)
    "src/nbus.h", "src/ipixel.h", "src/autoterm_proto.h",   # bms.cpp/truma.cpp binden sie ein (im Display aus)
    "src/victron_ctl.cpp", "src/victron_ctl.h", "src/votronic.h", "src/can.h", "src/rs485.h", "src/bms_wire.h",   # bms.cpp bindet sie ein (CAN-/RS485-Akku, im Display aus)
    "src/shelly_ble.h", "src/shelly_ble.cpp", "src/z2m.h",
    "src/level.cpp", "src/level.h", "src/level_mpu.cpp", "src/level_mpu.h", "src/panelsat.h",   # Wasserwaage (MPU-6050 an CN1, Ruuvi)
    "src/i18n/i18n.cpp", "src/i18n/i18n.h", "src/i18n/en.h", "src/dbglog.cpp", "src/dbglog.h",
    "src/fonts/fonts.h", "src/fonts/icons.h", "src/fonts/font_ui_16.c", "src/fonts/font_ui_20.c",
    "src/fonts/font_ui_26.c", "src/fonts/font_ui_40.c",
    "src/fonts/font_icons_24.c",
    "src/ui/theme.h", "src/user_icons.h", "src/lv_psram_alloc.c",   # user_icons.h: theme.h bindet sie ein (im Display aus)
    # Power Stations (bms_ps.inc) mit EcoFlow-Verschluesselung (micro-ecc), Version, Updater, Satelliten-Kopfdateien
    # truma.cpp/truma_inetx.cpp binden diese ein (im Display aus bzw. nur Kopfdatei mit Ersatzfunktionen)
    "src/truma_inetbox.cpp", "src/truma_inetbox.h", "src/freshjet.h", "src/carawater.h", "src/seelevel.h", "src/blesens.h",
    "src/c6_filter.h", "src/btmod.h", "src/heat_ext.h",
    "src/bms_btbat.h", "src/h2_update.h", "src/zb_direct.h",   # bms.cpp (PowerBoozt) bzw. truma.cpp (H2-Update) binden sie ein (seit 0.2.60)
    "src/app_config.h", "src/psram_alloc.h", "src/pt_ext.h", "src/wsens.h",   # bms.cpp/victron_ctl.cpp/cerbo.cpp/level.cpp/ipixel.h binden sie ein (seit 0.2.57)
    "src/bms_ps.inc", "src/bms_indus.inc", "src/soc_version.h", "src/updater_link.cpp", "src/updater_link.h", "src/panelsat_pair.h",
    "src/sat/sat_config.h", "src/sat/sat_io.h", "src/sat/sat_sens.h",
    "src/third_party/uecc_ef.c", "src/third_party/uecc_ef.h", "src/third_party/ecoflow/ef_keydata.h",
    "src/third_party/micro-ecc/LICENSE.txt", "src/third_party/README.md", "src/third_party/ecoflow/LICENSE-Apache-2.0.txt", "src/third_party/micro-ecc/curve-specific.inc",
    "src/third_party/micro-ecc/platform-specific.inc", "src/third_party/micro-ecc/types.h",
    "src/third_party/micro-ecc/uECC.c.inc", "src/third_party/micro-ecc/uECC.h", "src/third_party/micro-ecc/uECC_vli.h",
    "include/lv_conf.h", "include/lv_psram_alloc.h",
    "assets/splash_cyd.jpg", "assets/banner_small.jpg", "assets/victron_preview.png", "assets/van-left.svg", "assets/van-right.svg",
    "assets/victron/gx-kurzinfo.png", "assets/victron/gx-uebersicht.png", "assets/victron/gx-meldungen.png", "assets/victron/gx-einstellungen.png",   # GX Display Emulation (Waveshare 7"), README
    "tools/embed_splash_cyd.py", "tools/upload_wait.py", "tools/i18n_page.py", "tools/i18n/vicdisp_en.json",
    "LICENSE", "CONTRIBUTING.md",
]

PLATFORMIO_INI = """\
; Simple Open Camper – Victron Edition
; Eigene, schlanke Firmware fuer das Mini-Display ESP32-2432S028R ("Cheap Yellow Display", 2,8" 320x240):
; Cerbo GX per WLAN (MQTT im LAN) und Victron-Geraete direkt per Bluetooth (Instant Readout), alles als Kacheln.
;
; Bauen und hochladen:   pio run -t upload            (VS Code: PlatformIO -> cyd-victron -> Upload)
; Englisch / English:    pio run -e cyd-victron-en -t upload
; Einrichten:            WLAN "SOC-Victron-XXXXXX", Standardpasswort panelsat (muss beim ersten Mal geaendert werden)
;
; Wird automatisch erzeugt – Aenderungen hier werden beim naechsten Abgleich ueberschrieben.

[platformio]
default_envs = cyd-victron
; eigener Paketordner: Projekte, die das Arduino-Framework per custom_sdkconfig umbauen (z. B. das S.O.C.-Panel),
; teilen sich sonst den Paketordner und loesen gegenseitig eine Neuinstallation aus
packages_dir = .pio/packages

; Akkus mit BMS: welche Typen mitkompiliert werden (1 = an, 0 = aus) – nicht gebrauchte auf 0 spart Flash
[bms]
superb = 1
power_quarry = 1
daly = 1
jbd = 1
jk = 1
litime = 1
renogy = 1
; Renogy-Geraete ausser Akkus: Laderegler, DC-DC-Lader, Wechselrichter, Smart Shunt
renogy_dev = 1
; Power Stations (ungetestet) – im Mini-Display ab Werk aus (Flash)
bluetti = 1
allpowers = 1
anker = 1
ecoflow = 1
ecoworthy = 1
ant = 1
vatrer = 1
; SuperSense (comworks) Tankmodul "SSBT…" – Beta, ungetestet
supersense = 1

[env:cyd-victron]
; Sprache (de | en) – Englisch: Umgebung cyd-victron-en
custom_lang = de
custom_lang_flags = -DVD_PAGE_EN=0
platform = https://github.com/pioarduino/platform-espressif32/releases/download/55.03.312/platform-espressif32.zip
framework = arduino
board = esp32dev
; 1984 KB pro App (ohne SPIFFS) mit Platz fuer Updates ueber die Weboberflaeche
board_build.partitions = partitions_upd.csv
board_upload.flash_size = 4MB
monitor_speed = 115200
monitor_filters = esp32_exception_decoder
upload_speed = 921600
; Startbild: assets/splash_cyd.jpg (320x240, JPEG baseline). Eigenes Bild als splash_cyd.jpg ins Projekt legen.
extra_scripts = pre:tools/embed_splash_cyd.py
    pre:tools/i18n_page.py
    post:tools/upload_wait.py
build_flags =
    -DCORE_DEBUG_LEVEL=2
    ; 10 statt 3 gespeicherte Bluetooth-Kopplungen (Shellys mit neuer Firmware, iNet X …)
    -DMYNEWT_VAL_BLE_STORE_MAX_BONDS=10
    -DPANEL_SATELLITE=1
    -DPANEL_LANG=${this.custom_lang}
    ${this.custom_lang_flags}
    -DWITH_CERBO=1
    -DWITH_HYMER=0
    -DWITH_TRUMA_INETX=0
    -DSAT_DISPLAY=1
    -DSAT_BOARD_CYD=1
    -DSAT_VICTRON_ONLY=1
    -DWITH_VICTRON_CTL=1
    -DWITH_SHELLY_BLE=1          ; Shelly Gen2+ per Bluetooth schalten (Beta), ab Werk aus (Weboberflaeche)
    -DDBGLOG_CYD_SD=1
    -DSAT_BIG_FONT=1
    -DWITH_BMS=1
    -DWITH_TPMS=1                ; Reifendruck per Bluetooth (Beta), ab Werk aus (Weboberflaeche)
    -DWITH_LEVEL=1               ; Wasserwaage (Beta), ab Werk aus: MPU-6050 an CN1 (SDA 27, SCL 22) oder Ruuvi Tag
    -DWITH_LEVEL_MPU=1
    -DBMS_SUPERB_ON=${bms.superb}
    -DBMS_PQ_ON=${bms.power_quarry}
    -DBMS_DALY_ON=${bms.daly}
    -DBMS_JBD_ON=${bms.jbd}
    -DBMS_JK_ON=${bms.jk}
    -DBMS_LITIME_ON=${bms.litime}
    -DBMS_RENOGY_ON=${bms.renogy}
    -DBMS_RENOGY_DEV_ON=${bms.renogy_dev}
    -DBMS_BLUETTI_ON=${bms.bluetti}
    -DBMS_ALLPOWERS_ON=${bms.allpowers}
    -DBMS_ANKER_ON=${bms.anker}
    -DBMS_ECOFLOW_ON=${bms.ecoflow}
    -DBMS_ECOWORTHY_ON=${bms.ecoworthy}
    -DBMS_ANT_ON=${bms.ant}
    -DBMS_VATRER_ON=${bms.vatrer}
    -DBMS_SUPERSENSE_ON=${bms.supersense}
    -DSAT_SPLASH=1
    -DLV_CONF_INCLUDE_SIMPLE
    -DLV_LVGL_H_INCLUDE_SIMPLE
    -Iinclude
lib_deps =
    bblanchon/ArduinoJson@7.4.2
    h2zero/NimBLE-Arduino@2.5.2
    lvgl/lvgl@8.4.0
    lovyan03/LovyanGFX@^1.3.0

; English version: display texts from src/i18n/en.h, web interface generated from tools/i18n/vicdisp_en.json
[env:cyd-victron-en]
extends = env:cyd-victron
custom_lang = en
custom_lang_flags = -DVD_PAGE_EN=1 -DUI_DECIMAL_COMMA=0

; Alternativ-Firmware fuer CYDs mit ST7789-Display statt ILI9341 (Bild ungedreht) – Issue #18
; Alternative firmware for CYDs with an ST7789 display instead of the ILI9341
[env:cyd-victron-st7789]
extends = env:cyd-victron
build_flags = ${env:cyd-victron.build_flags}
    -DSAT_LCD_DEFAULT=3

[env:cyd-victron-en-st7789]
extends = env:cyd-victron-en
build_flags = ${env:cyd-victron-en.build_flags}
    -DSAT_LCD_DEFAULT=3
"""

# Waveshare 7" der Victron Edition: eigener Stand (export_victron_ws7.py), nicht die gemeinsame Versionsnummer
WS7_VERSION = "0.2.11"

GITIGNORE = """\
.pio/
.vscode/
src/generated/
*.log
__pycache__/
# lokale Kopien der zuletzt gebauten Firmware (tools/upload_wait.py)
release/lokal/
# Waveshare 7" (eigenes Projekt in waveshare/): beim Bauen erzeugt
waveshare/src/generated/
waveshare/release/lokal/
waveshare/sdkconfig.*
# vom ESP-Komponentenmanager beim Bauen geladen (wie im Hauptprojekt)
waveshare/.dummy/
waveshare/managed_components/
waveshare/dependencies.lock
"""

WORKFLOW = """\
name: Firmware bauen

# Baut die vier CYD-Firmwares (Deutsch/Englisch, je ILI9341/ST7789) parallel, fuegt jede mit dem Updater zur
# Komplettdatei zusammen und legt sie in release/ bzw. release/ota/ ab (Commit). Der Web-Flasher nimmt sie von dort.
# Startet nur per Hand (Actions -> Firmware bauen -> Run workflow, oder: gh workflow run build.yml).
# Versionsnummer, Manifeste und README kommen weiter aus dem Export (tools/export_victron.py im Hauptprojekt).
on:
  workflow_dispatch:
    inputs:
      vorher:
        description: 'Bisherige CYD-Dateien nach release/vorher/ schieben (bei neuer Version: ja)'
        type: boolean
        default: true
      ablegen:
        description: 'Fertige Dateien nach release/ committen (nein = nur zum Herunterladen)'
        type: boolean
        default: true

permissions:
  contents: write

concurrency:
  group: firmware
  cancel-in-progress: false

jobs:
  build:
    runs-on: ubuntu-latest
    strategy:
      fail-fast: true
      matrix:
        env: [cyd-victron, cyd-victron-en, cyd-victron-st7789, cyd-victron-en-st7789]
    steps:
      - uses: actions/checkout@v5
      - uses: actions/setup-python@v6
        with:
          python-version: '3.12'
      # Die pioarduino-Plattform installiert sonst "pioarduino>=6.2.0" = 6.2.0.post1, das als Vorabversion gilt und
      # den Bau abbricht ("IncompatiblePlatform"). Deshalb die Umgebung selbst anlegen, feste Version 6.2.0 wie lokal.
      - name: PlatformIO installieren
        run: |
          python -m venv ~/.platformio/penv
          ~/.platformio/penv/bin/pip install "platformio==6.2.0" "pioarduino==6.2.0"
          echo "$HOME/.platformio/penv/bin" >> "$GITHUB_PATH"
      - name: Cache
        uses: actions/cache@v5
        with:
          # penv nicht cachen (kaeme sonst mit 6.2.0.post1 zurueck); Pakete liegen in .pio/packages (packages_dir)
          path: |
            ~/.platformio/platforms
            ~/.platformio/.cache
            .pio
          key: cyd-${{ matrix.env }}-${{ hashFiles('platformio.ini') }}-${{ github.sha }}
          restore-keys: |
            cyd-${{ matrix.env }}-${{ hashFiles('platformio.ini') }}-
            cyd-${{ matrix.env }}-
      - name: Bauen
        run: pio run -e ${{ matrix.env }}
      - uses: actions/upload-artifact@v6
        with:
          name: fw-${{ matrix.env }}
          path: |
            .pio/build/${{ matrix.env }}/firmware.bin
            .pio/build/${{ matrix.env }}/firmware.factory.bin
          retention-days: 3

  ablegen:
    needs: build
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v5
      - uses: actions/setup-python@v6
        with:
          python-version: '3.12'
      - name: esptool installieren
        run: pip install "esptool>=5"
      - uses: actions/download-artifact@v7
        with:
          pattern: fw-*
          path: dl
      - name: Zusammenfuegen
        run: |
          set -e
          ver=$(grep -o '"[0-9][0-9.]*"' src/soc_version.h | head -1 | tr -d '"')
          echo "Version $ver"
          echo "VER=$ver" >> "$GITHUB_ENV"
          if [ "${{ inputs.vorher }}" = "true" ]; then
            mkdir -p release/vorher/ota
            for n in victron-display-cyd victron-display-cyd-en; do
              cp release/$n.bin release/vorher/$n.bin
              cp release/ota/$n.bin release/vorher/ota/$n.bin
            done
          fi
          for p in "cyd-victron victron-display-cyd" "cyd-victron-en victron-display-cyd-en" \\
                   "cyd-victron-st7789 victron-display-cyd-st7789" "cyd-victron-en-st7789 victron-display-cyd-en-st7789"; do
            set -- $p
            grep -aq "$ver" dl/fw-$1/firmware.bin || { echo "::error::$1 enthaelt Version $ver nicht"; exit 1; }
            cp dl/fw-$1/firmware.bin release/ota/$2.bin
            python -m esptool --chip esp32 merge-bin -o release/$2.bin \\
              0x0 dl/fw-$1/firmware.factory.bin 0x2F0000 release/ota/updater-esp32.bin
            echo "| $2 | $(stat -c %s release/$2.bin) | $(stat -c %s release/ota/$2.bin) |" >> sizes.txt
          done
          {
            echo "### Firmware $ver"
            echo "| Datei | Komplett (Bytes) | Update (Bytes) |"
            echo "|---|---|---|"
            cat sizes.txt
          } >> "$GITHUB_STEP_SUMMARY"
      - uses: actions/upload-artifact@v6
        with:
          name: victron-display-firmware-${{ env.VER }}
          path: |
            release/victron-display-cyd*.bin
            release/ota/victron-display-cyd*.bin
      - name: Committen
        if: inputs.ablegen
        run: |
          git config user.name "github-actions[bot]"
          git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
          git add release
          if git diff --cached --quiet; then echo "Nichts geaendert"; exit 0; fi
          git commit -m "Firmware $VER (CYD) von GitHub gebaut"
          git pull --rebase
          git push
"""

# README: tools/victron_readme.md (mit Banner assets/banner_small.jpg)


# Teile des Hauptprojekts, die im Victron-Display nichts zu suchen haben (Zusatzsensoren der Satelliten).
# Jede Ersetzung MUSS passen – sonst bricht der Export ab, damit nichts unbemerkt durchrutscht.
STRIP = {
    "src/sat_proto.h": [
        ("  SC_POWER = 10, SC_CO2 = 11, SC_WEIGHT = 12, SC_FLOW = 13, SC_VOLUME = 14,   // Zusatzsensoren (sat_sens.cpp)\n"
         "  SC_COUNT = 15\n",
         "  SC_COUNT = 10\n"),
    ],
    "src/sat/sat_io.h": [
        ("// gemeinsamer I2C-Bus (MPU-6050, OLED, Zusatzsensoren)", "// gemeinsamer I2C-Bus (MPU-6050, OLED)"),
        ("bool sat_io_mpu_pins(int &sda, int &scl);  // MPU-6050 eingeschaltet? Dann seine I2C-Pins\n", ""),
        ("String sat_io_pin_owner(int pin);          // wer belegt diesen GPIO in der GPIO-Karte (\"\" = frei)\n", ""),
    ],
}


# Reifendruck (src/tpms.*) in der Victron Edition: seit 2026-12-02 als Beta dabei (Wunsch des Nutzers: "wenn Platz ist,
# drin lassen"), -DWITH_TPMS=1. Auf False setzen = wieder als Alpha herausfiltern (Bloecke "#if WITH_TPMS … #endif",
# Einbindung, Bedingungen, Weboberflaeche, Woerterbuecher).
TPMS_IN_EDITION = os.environ.get("VB_TPMS", "1") == "1"   # VB_TPMS=0: ohne Reifendruck exportieren
import re as _re
ALPHA_WORDS = _re.compile(r"tpms|TPMS|Reifen|Rad drehen|vorne links|vorne rechts|hinten links|hinten rechts")


def strip_alpha(rel, text):
    if TPMS_IN_EDITION:
        return text
    if rel.endswith((".cpp", ".h", ".c", ".inc")):
        text = _re.sub(r"(?ms)^[ \t]*#if WITH_TPMS\b.*?^[ \t]*#endif[^\n]*\n", "", text)
        text = _re.sub(r"(?m)^[ \t]*#include \"(\.\./)?tpms\.h\"[^\n]*\n", "", text)
        text = _re.sub(r"\(ble_proto_on\(BLE_P_TPMS\) && tpms_\w+\(\)\)\s*\|\|\s*", "", text)
        text = _re.sub(r"\s*\|\|\s*\(ble_proto_on\(BLE_P_TPMS\) && tpms_\w+\(\)\)", "", text)
        text = _re.sub(r"\s*\|\|\s*\(WITH_TPMS && p == BLE_P_TPMS\)", "", text)
        text = _re.sub(r"(?m)^[^\n]*(tpms_begin\(\)|BLE_P_TPMS = |Reifen)[^\n]*\n", "", text)
        text = text.replace("; mit WITH_TPMS auch Reifendruck (tpms.cpp)", "")
        text = text.replace("// SuperSense (Beta): Tankmodul, Reifendruck", "// SuperSense (Beta): Tankmodul")
        text = _re.sub(r'(?m)^\{"(vorne links|vorne rechts|hinten links|hinten rechts|Kein Empfang – Sensor schlaeft)[^\n]*\n', "", text)
    if rel == "src/vicdisp/vd_page.h":
        text = _re.sub(r'(?s)<div class="card" id="tpCard".*?<div id="tpFound"></div></div>\n\n', "", text)
        text = _re.sub(r"(?s) const P=S\.tpms;.*?\n(?= const B=S\.bms)", "", text)
        text = text.replace(",#mpList,#tpList')", ",#mpList')")
        text = _re.sub(r"(?m)^[^\n]*/api/tpms[^\n]*\n", "", text)
    if rel == "tools/i18n/vicdisp_en.json":
        import json as _json
        pairs = [x for x in _json.loads(text) if not ALPHA_WORDS.search(x[0]) and "{id:" not in x[0] and "Rad:" not in x[0]
                 and "'Batterie '+num(x.mv" not in x[0]]
        text = "[\n" + ",\n".join(_json.dumps(x, ensure_ascii=False) for x in pairs) + "\n]\n"
    return text


def strip(rel, path):
    rules = STRIP.get(rel, [])
    if not rules and not rel.endswith((".cpp", ".h", ".c", ".inc", ".json")):
        return   # Bilder usw. unveraendert
    with open(path, encoding="utf-8", newline="") as f:
        text = f.read()
    crlf = "\r\n" in text
    text = text.replace("\r\n", "\n")
    text = strip_alpha(rel, text)
    for old, new in rules:
        if old not in text:
            raise SystemExit("export_victron: Filter passt nicht mehr in %s:\n  %r" % (rel, old))
        text = text.replace(old, new)
    with open(path, "w", encoding="utf-8", newline="\r\n" if crlf else "\n") as f:
        f.write(text)


def write(rel, text):
    p = os.path.join(DST, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


# frueher exportiert, jetzt nicht mehr (Alpha) – im Ziel-Repo entfernen
REMOVED = [] if TPMS_IN_EDITION else ["src/tpms.h", "src/tpms.cpp"]
if TPMS_IN_EDITION:
    FILES += ["src/tpms.h", "src/tpms.cpp"]


def main():
    os.makedirs(DST, exist_ok=True)
    for rel in REMOVED:
        if os.path.exists(os.path.join(DST, rel)):
            os.remove(os.path.join(DST, rel))
    for rel in FILES:
        src = os.path.join(ROOT, rel)
        dst = os.path.join(DST, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(src, dst)
        strip(rel, dst)
    filter_dict("src/i18n/en.h")
    ini = PLATFORMIO_INI if TPMS_IN_EDITION else "".join(
        l for l in PLATFORMIO_INI.splitlines(True) if "-DWITH_TPMS=1" not in l)
    write("platformio.ini", ini)
    write(".gitignore", GITIGNORE)
    write(".github/workflows/build.yml", WORKFLOW)
    shutil.copyfile(os.path.join(ROOT, "tools", "victron_readme.md"), os.path.join(DST, "README.md"))
    shutil.copyfile(os.path.join(ROOT, "tools", "victron_changelog.md"), os.path.join(DST, "CHANGELOG.md"))
    shutil.copyfile(os.path.join(ROOT, "satellite", "partitions_upd.csv"), os.path.join(DST, "partitions_upd.csv"))
    write_flasher()
    print("Exportiert nach %s (%d Dateien)" % (DST, len(FILES) + 9))


def filter_dict(rel):
    """Woerterbuch nur mit Texten, die der exportierte Code wirklich benutzt (das volle en.h enthaelt alle Texte des
    Hauptprojekts – Satelliten, Hymer, Zigbee …), ohne die Quellverweise "// src/datei.cpp:123"."""
    import re
    srcs = []
    for r in FILES:
        if r.endswith((".cpp", ".h", ".inc", ".c")) and r != rel:
            t = open(os.path.join(DST, r), encoding="utf-8", errors="replace").read()
            srcs.append(re.sub(r'"\s*\n\s*"', "", re.sub(r'"[ \t]+"', "", t)))   # "a " "b" -> "a b"
    code = "\n".join(srcs)
    p = os.path.join(DST, rel)
    out, kept, dropped = [], 0, 0
    entry = re.compile(r'^\{"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)"\},?')
    for line in open(p, encoding="utf-8").read().split("\n"):
        m = entry.match(line)
        if not m:
            out.append(line)
            continue
        used = '"%s"' % m.group(1) in code or ('"%s' % m.group(1) in code and len(m.group(1)) > 12)
        if used and m.group(2):   # leere Uebersetzung bewirkt nichts -> weglassen
            out.append(m.group(0))
            kept += 1
        else:
            dropped += 1
    write(rel, "\n".join(out))
    print("Woerterbuch %s: %d Eintraege behalten, %d entfernt" % (rel, kept, dropped))


def write_flasher():
    """Web-Flasher fuer GitHub Pages (ESP Web Tools): index.html + manifest.json + Hintergrundbild."""
    import json
    import re
    with open(os.path.join(ROOT, "src", "soc_version.h"), encoding="utf-8") as f:
        m = re.search(r'SOC_VERSION\s+"([^"]+)"', f.read())
    ver = m.group(1) if m else "?"
    shutil.copyfile(os.path.join(ROOT, "tools", "victron_flasher.html"), os.path.join(DST, "index.html"))
    os.makedirs(os.path.join(DST, "assets"), exist_ok=True)
    shutil.copyfile(os.path.join(ROOT, "assets", "splash.jpg"), os.path.join(DST, "assets", "flasher_bg.jpg"))
    # je Sprache ein Manifest; die Seite schaltet zwischen beiden um (Knopf Deutsch | English)
    for fname, title, binf in (("manifest.json", "Simple Open Camper – Victron Edition (CYD 2,8\")", "victron-display-cyd.bin"),
                               ("manifest-en.json", "Simple Open Camper – Victron Edition (CYD 2.8\", English)",
                                "victron-display-cyd-en.bin"),
                               ("manifest-st7789.json", "Simple Open Camper – Victron Edition (CYD 2,8\" mit ST7789)",
                                "victron-display-cyd-st7789.bin"),
                               ("manifest-en-st7789.json", "Simple Open Camper – Victron Edition (CYD 2.8\" with ST7789, English)",
                                "victron-display-cyd-en-st7789.bin"),
                               ("manifest-ws7.json", "Simple Open Camper – Victron Edition 7\" (Waveshare ESP32-S3)", "victron-display-ws7.bin")):
        manifest = {
            "name": title,
            "version": WS7_VERSION if "ws7" in binf else ver,   # Waveshare 7" wird getrennt gepflegt
            "new_install_prompt_erase": True,
            "builds": [{"chipFamily": "ESP32-S3" if "ws7" in binf else "ESP32",
                        "parts": [{"path": "release/" + binf, "offset": 0}]}],
        }
        write(fname, json.dumps(manifest, indent=2, ensure_ascii=False) + "\n")
    write(".nojekyll", "")


if __name__ == "__main__":
    main()
