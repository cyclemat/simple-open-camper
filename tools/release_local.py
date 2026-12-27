#!/usr/bin/env python3
"""Fertige Firmware LOKAL nach release/ legen – wie der Schritt "Firmware nach release/ legen" in
.github/workflows/build.yml (fuer Zeiten ohne GitHub-Actions-Minuten).

  python tools/release_local.py            # aus den Build-Ordnern (.pio/build/<env>) aller Teilprojekte
  python tools/release_local.py --dry      # nur anzeigen, nichts kopieren
  python tools/release_local.py --ohne-vorher   # release/vorher/ loeschen statt die alten Dateien dorthin zu legen
  python tools/release_local.py --nur waveshare-43b,waveshare-7-800   # nur diese Umgebungen (andere bleiben wie sie sind)

Vorher alle Umgebungen bauen und den Code committen: die Dateien bekommen "Version (Commit)" des aktuellen HEAD.
Pro Board: release/<name>.bin = Komplettdatei (USB, Adresse 0x0, loescht Einstellungen), release/ota/<name>.bin = App
(Update ueber die Weboberflaeche bzw. USB an 0x10000). Geaenderte Dateien wandern vorher nach release/vorher/.
Victron-Display und Zusatzdisplay bekommen den Updater (0x2F0000) mit in die Komplettdatei, das Zigbee-Modul die
Treiberliste (0x1F0000, release/zb_drivers.bin – vorher holt tools/zb_drivers_update.py die neueste
zigbee-herdsman-converters-Version; --ohne-treiber laesst die Liste wie sie ist).
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from datetime import datetime, timezone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REL = os.path.join(ROOT, 'release')
DRY = '--dry' in sys.argv
NO_PREV = '--ohne-vorher' in sys.argv
ONLY = set()
for _i, _a in enumerate(sys.argv):
    if _a == '--nur' and _i + 1 < len(sys.argv):
        ONLY = {x.strip() for x in sys.argv[_i + 1].split(',') if x.strip()}

# Umgebung -> (Teilprojekt, Dateiname in release/) – Namen wie in build.yml
ENVS = [
    ('waveshare-7b', '.', 'panel-waveshare-7b'),
    ('waveshare-7b-en', '.', 'panel-waveshare-7b-en'),
    ('waveshare-7b-es', '.', 'panel-waveshare-7b-es'),
    ('waveshare-7b-fr', '.', 'panel-waveshare-7b-fr'),
    # Waveshare 800x480 (Beta): ESP32-S3-Touch-LCD-4.3B und ESP32-S3-Touch-LCD-7 (ohne B)
    ('waveshare-43b', '.', 'panel-waveshare-43b'),
    # Sprachfassungen aller Panels (seit 0.2.35): <datei>-en/-es/-fr
    ('waveshare-43b-en', '.', 'panel-waveshare-43b-en'),
    ('waveshare-43b-es', '.', 'panel-waveshare-43b-es'),
    ('waveshare-43b-fr', '.', 'panel-waveshare-43b-fr'),
    ('waveshare-7-800', '.', 'panel-waveshare-7-800'),
    ('waveshare-7-800-en', '.', 'panel-waveshare-7-800-en'),
    ('waveshare-7-800-es', '.', 'panel-waveshare-7-800-es'),
    ('waveshare-7-800-fr', '.', 'panel-waveshare-7-800-fr'),
    # Elecrow CrowPanel Advance 7" mit ESP32-S3 (800x480, Beta)
    ('crowpanel-s3-7', '.', 'panel-crowpanel-s3-7'),
    ('crowpanel-s3-7-en', '.', 'panel-crowpanel-s3-7-en'),
    ('crowpanel-s3-7-es', '.', 'panel-crowpanel-s3-7-es'),
    ('crowpanel-s3-7-fr', '.', 'panel-crowpanel-s3-7-fr'),
    # P4 und rundes Panel seit 0.2.8 aus den 32-Socket-Projekten (p4-sock32/, crowpanel146-sock32/); die Umgebungen
    # crowpanel-p4 / crowpanel-146 (16 Sockets) bleiben als Rueckfall baubar, werden aber nicht veroeffentlicht
    ('crowpanel-p4-sock32', 'p4-sock32', 'panel-crowpanel-p4'),
    ('crowpanel-p4-sock32-es', 'p4-sock32', 'panel-crowpanel-p4-es'),
    ('crowpanel-p4-sock32-fr', 'p4-sock32', 'panel-crowpanel-p4-fr'),
    ('crowpanel-p4-sock32-en', 'p4-sock32', 'panel-crowpanel-p4-en'),
    # eigene Firmware mit NMEA 2000 (Boote, Beta) – nur im Release-Bau
    ('crowpanel-p4-n2k', 'p4-sock32', 'panel-crowpanel-p4-n2k'),
    ('crowpanel-p4-n2k-en', 'p4-sock32', 'panel-crowpanel-p4-n2k-en'),
    ('crowpanel-p4-n2k-es', 'p4-sock32', 'panel-crowpanel-p4-n2k-es'),
    ('crowpanel-p4-n2k-fr', 'p4-sock32', 'panel-crowpanel-p4-n2k-fr'),
    # CrowPanel Advanced 5" (Beta): eigene Firmware (800x480, RGB); 9"/10,1" nehmen die 7"-Dateien
    ('crowpanel-p4-5', 'p4-sock32', 'panel-crowpanel-p4-5'),
    ('crowpanel-p4-5-es', 'p4-sock32', 'panel-crowpanel-p4-5-es'),
    ('crowpanel-p4-5-fr', 'p4-sock32', 'panel-crowpanel-p4-5-fr'),
    ('crowpanel-p4-5-en', 'p4-sock32', 'panel-crowpanel-p4-5-en'),
    # CrowPanel 7"/9"/10,1" HOCHKANT (Beta, 600x1024, rot=90): eigene Firmware, gleiches Framework wie das 7"
    ('crowpanel-p4-hoch', 'p4-sock32', 'panel-crowpanel-p4-hoch'),
    ('crowpanel-p4-hoch-es', 'p4-sock32', 'panel-crowpanel-p4-hoch-es'),
    ('crowpanel-p4-hoch-fr', 'p4-sock32', 'panel-crowpanel-p4-hoch-fr'),
    ('crowpanel-p4-hoch-en', 'p4-sock32', 'panel-crowpanel-p4-hoch-en'),
    # Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (Beta, rund 720x720): Chip-Revision 3 aus p4-rund4/ (eigenes Framework),
    # aeltere Chips (v1.x) aus p4-sock32/
    ('waveshare-p4-4c', 'p4-rund4', 'panel-waveshare-p4-4c'),
    ('waveshare-p4-4c-es', 'p4-rund4', 'panel-waveshare-p4-4c-es'),
    ('waveshare-p4-4c-fr', 'p4-rund4', 'panel-waveshare-p4-4c-fr'),
    ('waveshare-p4-4c-en', 'p4-rund4', 'panel-waveshare-p4-4c-en'),
    ('waveshare-p4-4c-r1', 'p4-sock32', 'panel-waveshare-p4-4c-r1'),
    ('waveshare-p4-4c-r1-en', 'p4-sock32', 'panel-waveshare-p4-4c-r1-en'),
    ('waveshare-p4-4c-r1-es', 'p4-sock32', 'panel-waveshare-p4-4c-r1-es'),
    ('waveshare-p4-4c-r1-fr', 'p4-sock32', 'panel-waveshare-p4-4c-r1-fr'),
    # Waveshare ESP32-P4-WIFI6 ohne Display (Beta): Chip-Revision 3 aus p4-rund4/, aeltere Chips (v1.x) aus p4-sock32/
    ('waveshare-p4-wifi6', 'p4-rund4', 'panel-waveshare-p4-wifi6'),
    ('waveshare-p4-wifi6-en', 'p4-rund4', 'panel-waveshare-p4-wifi6-en'),
    ('waveshare-p4-wifi6-r1', 'p4-sock32', 'panel-waveshare-p4-wifi6-r1'),
    ('waveshare-p4-wifi6-r1-en', 'p4-sock32', 'panel-waveshare-p4-wifi6-r1-en'),
    # Guition JC1060P470 7" und JC8012P4A1 10,1" (Beta)
    ('guition-jc1060', 'p4-sock32', 'panel-guition-jc1060'),
    ('guition-jc1060-en', 'p4-sock32', 'panel-guition-jc1060-en'),
    ('guition-jc1060-es', 'p4-sock32', 'panel-guition-jc1060-es'),
    ('guition-jc1060-fr', 'p4-sock32', 'panel-guition-jc1060-fr'),
    ('guition-jc8012', 'p4-sock32', 'panel-guition-jc8012'),
    ('guition-jc8012-en', 'p4-sock32', 'panel-guition-jc8012-en'),
    ('guition-jc8012-es', 'p4-sock32', 'panel-guition-jc8012-es'),
    ('guition-jc8012-fr', 'p4-sock32', 'panel-guition-jc8012-fr'),
    # Guition JC8012P4A1 V3 (Chip-Revision 3, eigenes Framework in p4-rund4/)
    ('guition-jc8012-r3', 'p4-rund4', 'panel-guition-jc8012-r3'),
    ('guition-jc8012-r3-en', 'p4-rund4', 'panel-guition-jc8012-r3-en'),
    ('guition-jc8012-r3-es', 'p4-rund4', 'panel-guition-jc8012-r3-es'),
    ('guition-jc8012-r3-fr', 'p4-rund4', 'panel-guition-jc8012-r3-fr'),
    ('crowpanel-146-sock32', 'crowpanel146-sock32', 'panel-crowpanel-146'),
    ('crowpanel-146-sock32-es', 'crowpanel146-sock32', 'panel-crowpanel-146-es'),
    ('crowpanel-146-sock32-fr', 'crowpanel146-sock32', 'panel-crowpanel-146-fr'),
    ('crowpanel-146-sock32-en', 'crowpanel146-sock32', 'panel-crowpanel-146-en'),
    # Freenove 2,8" Touch (FNK0104B, Beta) als volles Panel – gleiches Framework wie das runde Panel
    ('freenove28-panel', 'crowpanel146-sock32', 'panel-freenove-28'),
    ('freenove28-panel-en', 'crowpanel146-sock32', 'panel-freenove-28-en'),
    ('freenove28-panel-es', 'crowpanel146-sock32', 'panel-freenove-28-es'),
    ('freenove28-panel-fr', 'crowpanel146-sock32', 'panel-freenove-28-fr'),
    ('crowpanel-146-remote', 'crowpanel146', 'zusatzdisplay-146'),
    # Victron-Display (CYD, eigenstaendig): seit 0.2.68 hier im Hauptprojekt statt im frueheren Beta-Repo
    ('esp32-cyd-victron', 'satellite', 'victron-display-cyd'),
    ('esp32-cyd-victron-en', 'satellite', 'victron-display-cyd-en'),
    ('esp32-cyd-victron-st7789', 'satellite', 'victron-display-cyd-st7789'),
    ('esp32-cyd-victron-en-st7789', 'satellite', 'victron-display-cyd-st7789-en'),
    ('esp32', 'satellite', 'satellit-esp32'),
    ('esp32-c3', 'satellite', 'satellit-esp32-c3'),
    ('esp32-c3-oled', 'satellite', 'satellit-esp32-c3-oled'),
    ('esp32-s3', 'satellite', 'satellit-esp32-s3'),
    ('esp32-c6', 'satellite', 'satellit-esp32-c6'),
    ('esp32-c5', 'satellite', 'satellit-esp32-c5'),
    ('esp32-c5-wroom', 'satellite', 'satellit-esp32-c5-wifi6kit'),
    ('esp32-relay16', 'satellite', 'satellit-relay16'),
    ('esp32-s3-relay8', 'satellite', 'satellit-relay8-ws'),
    ('esp32-cyd', 'satellite', 'satellit-cyd'),
    ('esp32-cyd-remote', 'satellite', 'zusatzdisplay-cyd'),
    # Alternativ-Firmware fuer CYDs mit ST7789-Display (Bild ungedreht)
    ('esp32-cyd-st7789', 'satellite', 'satellit-cyd-st7789'),
    ('esp32-cyd-remote-st7789', 'satellite', 'zusatzdisplay-cyd-st7789'),
    # Bluetooth-Modul ESP32-C3 Super Mini (Funkteil eines Panels per RX/TX-Leitung) – Komplettdatei = firmware.factory.bin
    ('esp32-c3-btmod', 'satellite', 'bt-modul-c3'),
    ('shunt-c3', 'shunt', 'satellit-shunt-c3'),
    # Funkmodul ESP32-H2: EINE Komplettdatei mit Zigbee (0x10000) UND Bluetooth-Programm (h2-bt, 0x130000) – das
    # Panel schaltet um (seit H2 1.1.0 / 0.2.35). h2-bt wird mitgebaut, aber nicht mehr einzeln veroeffentlicht.
    ('zigbee-h2', 'h2', 'zigbee-modul-h2'),
]
H2BT_APP = os.path.join(ROOT, 'h2-bt', '.pio', 'build', 'h2-bt', 'firmware.bin')
OBSOLETE = ('bt-modul-h2.bin', 'ota/bt-modul-h2.bin',   # bis 0.2.34 eigene Bluetooth-Firmware fuer den H2
            'ota/ws43b-en-partitionen.bin')   # 4.3B Englisch nimmt seit 0.2.35 s3-partitionen.bin
WITH_UPDATER = {'esp32-cyd-remote', 'esp32-cyd-remote-st7789', 'esp32-relay16',   # Relais-Platine: kein USB -> Updates per WLAN (Updater)
                'esp32-cyd-victron', 'esp32-cyd-victron-en', 'esp32-cyd-victron-st7789', 'esp32-cyd-victron-en-st7789'}
# Seit 0.2.26: C3/C6-Satelliten und SmartShunt mit partitions_upd.csv – Komplettdatei mit dem Updater ihres Chips
# Umgebung -> (Chip fuer esptool, Updater-Umgebung im Ordner satellite, Adresse des Updaters)
# C6 mit eigener Aufteilung partitions_upd_c6.csv (Updater 1088 KB bei 0x2E0000)
# Seit 0.2.27: Satelliten (ESP32, C3, C3-OLED, C6, S3, Relais, CYD) mit partitions_max.csv – ein Programmbereich,
# KEIN Updater mehr (Updates per USB). Nur der SmartShunt behaelt partitions_upd.csv mit Updater.
WITH_UPDATER_CHIP = {'shunt-c3': ('esp32c3', 'esp32-c3-updater', '0x2F0000')}
P4_BOOT, P4_PART = 'p4-bootloader.bin', 'p4-partitionen.bin'   # in release/ota/
ESPTOOL = os.path.join(ROOT, 'satellite', '.pio', 'packages', 'tool-esptoolpy', 'esptool.py')
# esptool braucht seine Module (rich_click …) – die hat das Python von PlatformIO
_PIO_PY = os.path.join(os.path.expanduser('~'), '.platformio', 'penv', 'Scripts', 'python.exe')
PY = _PIO_PY if os.path.exists(_PIO_PY) else sys.executable


def run(*a):
    return subprocess.run(a, cwd=ROOT, check=True, capture_output=True, text=True).stdout.strip()


def merge(chip, out, parts):
    # lokal das esptool von PlatformIO; auf GitHub (Linux) das per pip installierte Modul
    tool = [PY, ESPTOOL] if os.path.exists(ESPTOOL) else [sys.executable, '-m', 'esptool']
    args = tool + ['--chip', chip, 'merge-bin', '-o', out]
    for off, f in parts:
        args += [off, f]
    subprocess.run(args, check=True, capture_output=True)


def same(a, b):
    if not os.path.exists(a) or not os.path.exists(b) or os.path.getsize(a) != os.path.getsize(b):
        return False
    with open(a, 'rb') as x, open(b, 'rb') as y:
        return x.read() == y.read()


def read_versions(p):
    d = {}
    if os.path.exists(p):
        for ln in open(p, encoding='utf-8'):
            k, _, v = ln.strip().partition(' ')
            if k:
                d[k] = v
    return d


def main():
    ver = re.search(r'SOC_VERSION\s+"([^"]+)"', open(os.path.join(ROOT, 'src', 'soc_version.h'), encoding='utf-8').read()).group(1)
    sha = run('git', 'rev-parse', '--short=7', 'HEAD')
    # Das Funkmodul ESP32-H2 hat ZWEI Programme mit EIGENEN Versionsreihen (nicht die SOC-Version):
    #   Zigbee-Programm  = Untermodul zigbee-h2-coordinator, Version ZB_H2_FW (zigbee-h2/include/zb_link.h)
    #   Bluetooth-Programm (h2-bt/) = eigene Version in h2-bt/version.txt (ESP-IDF legt sie auch in den App-Kopf)
    # Sonst erkennt das Online-Update am Panel keine passende Version (es vergleicht die vom Modul gemeldete
    # Version mit der Zeile in versionen.txt).
    def _h2ver(rel, pat):
        p = os.path.join(ROOT, *rel)
        if not os.path.exists(p):
            return None
        t = open(p, encoding='utf-8').read()
        if pat:
            m = re.search(pat, t)
            return m.group(1) if m else None
        return t.strip() or None
    zb_fw = _h2ver(('zigbee-h2', 'include', 'zb_link.h'), r'ZB_H2_FW\s+"([^"]+)"')
    bt_fw = _h2ver(('h2-bt', 'version.txt'), None)
    # Datei-Schluessel in versionen.txt -> eigene Version statt SOC-Version
    H2_VER = {}
    if zb_fw:
        H2_VER['zigbee-modul-h2.bin'] = zb_fw
        H2_VER['ota/zigbee-modul-h2.bin'] = zb_fw
    if bt_fw:
        H2_VER['ota/h2-bt-programm.bin'] = bt_fw
    if run('git', 'status', '--porcelain', '--', 'src', 'web', 'platformio.ini', 'p4', 'p4-sock32', 'p4-rund4', 'crowpanel146', 'crowpanel146-sock32', 'satellite', 'shunt', 'h2', 'h2-bt', 'zigbee-h2'):
        print('WARNUNG: Quelltext hat nicht committete Aenderungen – Version/Commit passt dann nicht genau.')
    print(f'Version {ver} ({sha})')
    tmp = tempfile.mkdtemp()
    new = os.path.join(tmp, 'new')
    os.makedirs(os.path.join(new, 'ota'))
    upd = os.path.join(ROOT, 'satellite', '.pio', 'build', 'esp32-updater', 'firmware.bin')
    if not os.path.exists(upd):
        upd = os.path.join(ROOT, 'release', 'lokal', 'esp32-updater@0x2F0000.bin')
    upd = upd if os.path.exists(upd) else None
    # Zigbee-Treiberliste: bei jedem Release die neueste zigbee-herdsman-converters-Version holen (Wunsch 2026-12-10)
    if not DRY and '--ohne-treiber' not in sys.argv and (not ONLY or 'zigbee-h2' in ONLY):
        subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'zb_drivers_update.py')], cwd=ROOT)
    zbd = os.path.join(REL, 'zb_drivers.bin')
    zbd = zbd if os.path.exists(zbd) else None
    missing = []
    for env, proj, name in ENVS:
        if ONLY and env not in ONLY:
            continue
        d = os.path.join(ROOT, proj, '.pio', 'build', env)
        app, fac = os.path.join(d, 'firmware.bin'), os.path.join(d, 'firmware.factory.bin')
        if not os.path.exists(app) or not os.path.exists(fac):
            missing.append(env)
            continue
        shutil.copyfile(app, os.path.join(new, 'ota', name + '.bin'))
        out = os.path.join(new, name + '.bin')
        cu = WITH_UPDATER_CHIP.get(env)
        cu_bin = cu and os.path.join(ROOT, 'satellite', '.pio', 'build', cu[1], 'firmware.bin')
        if env in WITH_UPDATER and upd:
            merge('esp32', out, [('0x0', fac), ('0x2F0000', upd)])
        elif cu and os.path.exists(cu_bin):
            merge(cu[0], out, [('0x0', fac), (cu[2], cu_bin)])
        elif cu:
            print('FEHLER: Updater %s fehlt – %s nicht veroeffentlicht' % (cu[1], env))
            os.remove(os.path.join(new, 'ota', name + '.bin'))
            missing.append(env)
            continue
        elif env == 'zigbee-h2':
            if not zbd or not os.path.exists(H2BT_APP):
                print('FEHLER: zb_drivers.bin oder h2-bt (pio run -d h2-bt) fehlt – Funkmodul H2 nicht veroeffentlicht')
                os.remove(os.path.join(new, 'ota', name + '.bin'))
                missing.append(env)
                continue
            if os.path.getsize(H2BT_APP) > 0xC0000:   # Bereich bt (ota_1) in zigbee-h2/partitions_h2.csv
                print('FEHLER: h2-bt ist groesser als 768 KB – Funkmodul H2 nicht veroeffentlicht')
                os.remove(os.path.join(new, 'ota', name + '.bin'))
                missing.append(env)
                continue
            merge('esp32h2', out, [('0x0', fac), ('0x130000', H2BT_APP), ('0x1F0000', zbd)])
            # Umstieg ohne Netzverlust (USB): Partitionen 0x8000, Zigbee 0x10000, Bluetooth 0x130000
            shutil.copyfile(H2BT_APP, os.path.join(new, 'ota', 'h2-bt-programm.bin'))
            shutil.copyfile(os.path.join(d, 'partitions.bin'), os.path.join(new, 'ota', 'h2-partitionen.bin'))
        else:
            shutil.copyfile(fac, out)
    if upd:
        shutil.copyfile(upd, os.path.join(new, 'ota', 'updater-esp32.bin'))
    # Updater C3/C6 und Partitionstabelle partitions_upd.csv (Online-Flasher "Nur Firmware": Umstieg von min_spiffs,
    # nvs bleibt an 0x9000 -> Einstellungen bleiben)
    for uenv, uname in (('esp32-c3-updater', 'updater-esp32-c3.bin'), ('esp32-c6-updater', 'updater-esp32-c6.bin')):
        f = os.path.join(ROOT, 'satellite', '.pio', 'build', uenv, 'firmware.bin')
        if os.path.exists(f) and (not ONLY or any(WITH_UPDATER_CHIP.get(e, ('', '', ''))[1] == uenv for e in ONLY)):
            shutil.copyfile(f, os.path.join(new, 'ota', uname))
    # Shunt: partitions_upd.csv (aus dem Shunt-Projekt). Satelliten: partitions_max.csv – die Tabelle ist fuer alle
    # Chips gleich (nvs + ein Programmbereich), eine Datei fuer "Nur Firmware"
    f = os.path.join(ROOT, 'shunt', '.pio', 'build', 'shunt-c3', 'partitions.bin')
    if os.path.exists(f) and (not ONLY or 'shunt-c3' in ONLY or 'esp32-relay16' in ONLY):
        shutil.copyfile(f, os.path.join(new, 'ota', 'sat-upd-partitionen.bin'))
    sat_users = ('esp32', 'esp32-c3', 'esp32-c3-oled', 'esp32-c6', 'esp32-c5', 'esp32-s3', 'esp32-s3-relay8', 'esp32-cyd',
                 'esp32-cyd-st7789')
    f = os.path.join(ROOT, 'satellite', '.pio', 'build', 'esp32', 'partitions.bin')
    if os.path.exists(f) and (not ONLY or any(e in sat_users for e in ONLY)):
        shutil.copyfile(f, os.path.join(new, 'ota', 'sat-partitionen.bin'))
    # P4 (eigene Aufteilung seit 0.2.7): Bootloader + Partitionstabelle fuer den Umstieg ohne Einstellungsverlust
    # (Online-Flasher "Nur Firmware": 0x2000 Bootloader, 0x8000 Partitionen, 0xe000 boot_app0, 0x10000 App)
    d = os.path.join(ROOT, 'p4-sock32', '.pio', 'build', 'crowpanel-p4-sock32')
    for src, dst in (() if ONLY and 'crowpanel-p4-sock32' not in ONLY else (('bootloader.bin', P4_BOOT), ('partitions.bin', P4_PART))):
        if os.path.exists(os.path.join(d, src)):
            shutil.copyfile(os.path.join(d, src), os.path.join(new, 'ota', dst))
    # Freenove 2,8" (2 x 6 MB wie P4): Partitionstabelle fuer "Nur Firmware" (Online-Flasher schreibt sie an 0x8000)
    d = os.path.join(ROOT, 'crowpanel146-sock32', '.pio', 'build', 'freenove28-panel', 'partitions.bin')
    if os.path.exists(d) and (not ONLY or 'freenove28-panel' in ONLY):
        shutil.copyfile(d, os.path.join(new, 'ota', 'fn28-partitionen.bin'))
    # Alle S3-Panels seit 0.2.27 mit 2 x 6 MB (partitions_p4.csv, gleiche Tabelle): eine Datei fuer "Nur Firmware"
    d = os.path.join(ROOT, '.pio', 'build', 'waveshare-7b', 'partitions.bin')
    if os.path.exists(d) and (not ONLY or 'waveshare-7b' in ONLY):
        shutil.copyfile(d, os.path.join(new, 'ota', 's3-partitionen.bin'))
    if missing:
        print('Nicht gebaut (bleiben wie sie sind):', ', '.join(missing))

    if NO_PREV and not DRY:
        shutil.rmtree(os.path.join(REL, 'vorher'), ignore_errors=True)
    cur = read_versions(os.path.join(REL, 'versionen.txt'))
    prev = read_versions(os.path.join(REL, 'vorher', 'versionen.txt'))
    changed = []
    for sub in ('', 'ota'):
        for f in sorted(os.listdir(os.path.join(new, sub))):
            if not f.endswith('.bin'):
                continue
            k = (sub + '/' if sub else '') + f
            src, dst = os.path.join(new, sub, f), os.path.join(REL, sub, f)
            if same(src, dst):
                continue
            changed.append(k)
            if DRY:
                continue
            if os.path.exists(dst) and NO_PREV:
                os.remove(dst)
            elif os.path.exists(dst):
                os.makedirs(os.path.join(REL, 'vorher', sub), exist_ok=True)
                shutil.move(dst, os.path.join(REL, 'vorher', sub, f))
                prev[k] = cur.get(k, 'unbekannt')
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copyfile(src, dst)
            cur[k] = f'{H2_VER.get(k, ver)} ({sha})'
    print(f'{len(changed)} Datei(en) neu:', ', '.join(changed) or '–')
    if DRY:
        return
    if not ONLY:
        for k in OBSOLETE:
            if os.path.exists(os.path.join(REL, k)):
                os.remove(os.path.join(REL, k))
                cur.pop(k, None)
                print('entfernt (veraltet):', k)
    with open(os.path.join(REL, 'versionen.txt'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.writelines(f'{k} {cur[k]}\n' for k in sorted(cur))
    if not NO_PREV and prev:   # nichts ersetzt -> kein vorher/ (Ordner fehlt dann evtl.)
        os.makedirs(os.path.join(REL, 'vorher'), exist_ok=True)
        with open(os.path.join(REL, 'vorher', 'versionen.txt'), 'w', encoding='utf-8', newline='\n') as fh:
            fh.writelines(f'{k} {prev[k]}\n' for k in sorted(prev))

    def kb(p):
        return f'{os.path.getsize(p) // 1024} KB' if os.path.exists(p) else '–'
    L = [f'# Fertige Firmware – Version {ver}', '',
         f'Gebaut aus Commit {sha} ({datetime.now(timezone.utc):%Y-%m-%d %H:%M} UTC).',
         *(['Die jeweils vorige Fassung liegt in [`vorher/`](vorher/).', ''] if os.path.isdir(os.path.join(REL, 'vorher')) else ['']),
         '**Per USB (komplett, Adresse 0x0):** die Datei des Boards in diesem Ordner, z. B.',
         '`esptool.py write_flash 0x0 panel-waveshare-7b.bin` – fuer neue Geraete. **Achtung: loescht die Einstellungen**',
         '(WLAN, Geraete, Kacheln), weil die Datei auch den Einstellungsbereich enthaelt.', '',
         '**Per USB, Einstellungen behalten:** die gleichnamige Datei aus `ota/` an Adresse 0x10000, z. B.',
         '`esptool.py write_flash 0x10000 ota/panel-waveshare-7b.bin`.', '',
         '**Ueber die Weboberflaeche (Update):** die gleichnamige Datei in `ota/`.', '',
         '| Board | Version | Komplett (USB) | Update (Weboberflaeche) | vorige Fassung |', '|---|---|---|---|---|']
    for f in sorted(os.listdir(os.path.join(REL, 'ota'))):
        if not f.endswith('.bin') or f in (P4_BOOT, P4_PART):
            continue
        b = f[:-4]
        full = f'[{b}.bin]({b}.bin) ({kb(os.path.join(REL, b + ".bin"))})' if os.path.exists(os.path.join(REL, b + '.bin')) else '–'
        pv = (f'{prev.get("ota/" + f, "?")}: [komplett](vorher/{b}.bin), [Update](vorher/ota/{b}.bin)'
              if os.path.exists(os.path.join(REL, 'vorher', 'ota', f)) else '–')
        L.append(f'| {b} | {cur.get("ota/" + f, "?")} | {full} | [ota/{f}](ota/{f}) ({kb(os.path.join(REL, "ota", f))}) | {pv} |')
    if os.path.exists(os.path.join(REL, 'ota', P4_BOOT)):
        L += ['', '**P4 – Speicheraufteilung 2 x 7 MB seit 0.2.65** (vorher 2 x 6 MB): Umstieg ohne Einstellungsverlust per USB',
              f'`esptool.py --chip esp32p4 write_flash 0x2000 ota/{P4_BOOT} 0x8000 ota/{P4_PART} 0x10000 ota/panel-crowpanel-p4.bin`',
              '(bzw. Online-Flasher "Nur Firmware (Update)"). Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start um.']
    if zbd:
        L += ['', '**Funkmodul ESP32-H2 (Zigbee + Bluetooth, umschaltbar am Panel):** `zigbee-modul-h2.bin` = alles (0x0).',
              f'[zb_drivers.bin](zb_drivers.bin) ({kb(zbd)}) = Geraetetreiber allein, per USB nach `0x1F0000`.',
              'Umstieg von einer aelteren H2-Firmware ohne Netzverlust (USB): `esptool --chip esp32h2 write-flash 0x8000',
              'ota/h2-partitionen.bin 0x10000 ota/zigbee-modul-h2.bin 0x130000 ota/h2-bt-programm.bin` (Netz und Geraete bleiben).']
    # Android-App: eigenes Repository (seit 0.2.31), nicht mehr in release/
    L += ['', '**Android-App „S.O.C. Live“:** eigenes Repository [soc-live-android](https://github.com/cyclemat/soc-live-android) – Download unter',
          '[Releases](https://github.com/cyclemat/soc-live-android/releases) (Android 7 oder neuer, 64 Bit; Installation aus unbekannten Quellen erlauben).']
    with open(os.path.join(REL, 'README.md'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\n'.join(L) + '\n')
    shutil.rmtree(tmp, ignore_errors=True)
    print('release/ aktualisiert.')
    # Online-Flasher (GitHub Pages) auf die neuen Dateien zeigen lassen
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'make_flasher.py')], cwd=ROOT)


if __name__ == '__main__':
    main()
