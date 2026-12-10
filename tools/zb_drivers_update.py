#!/usr/bin/env python3
"""Zigbee-Treiberliste (release/zb_drivers.bin) aus der NEUESTEN zigbee-herdsman-converters-Version erzeugen.

Laeuft bei jedem lokalen Release mit (tools/release_local.py), damit das H2-Modul immer die aktuelle Geraeteliste
von Zigbee2MQTT bekommt (Paket MIT-Lizenz). Geht etwas schief, bleibt die bisherige Datei unveraendert.

  python tools/zb_drivers_update.py              # neueste Version holen, falls neuer als zigbee-h2/tools/z2m_version.txt
  python tools/zb_drivers_update.py --pruefen    # nur anzeigen, ob es eine neuere gibt
  python tools/zb_drivers_update.py --version 26.141.0   # genau diese Version
  python tools/zb_drivers_update.py --neu        # auch bei gleicher Version neu erzeugen

Braucht Node.js 22/24: Umgebungsvariable SOC_NODE (Ordner mit node.exe), C:/zp/_tools/node oder node im PATH.
"""
import json
import os
import shutil
import subprocess
import sys
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
H2 = os.path.join(ROOT, 'zigbee-h2')
VER_FILE = os.path.join(H2, 'tools', 'z2m_version.txt')
GEN = os.path.join(H2, 'tools', 'z2m_drivers.js')
REL = os.path.join(ROOT, 'release')
CACHE = os.path.join(ROOT, '.z2m')          # npm-Installationen je Version (in .gitignore)
MAX_SIZE = 0x1F0000                          # Bereich zbdrv in zigbee-h2/partitions_h2.csv
PKG = 'zigbee-herdsman-converters'


def find_node():
    cands = []
    if os.environ.get('SOC_NODE'):
        cands.append(os.environ['SOC_NODE'])
    cands.append('C:/zp/_tools/node')
    for d in cands:
        exe = os.path.join(d, 'node.exe' if os.name == 'nt' else 'node')
        if os.path.isfile(exe):
            npm = os.path.join(d, 'npm.cmd' if os.name == 'nt' else 'npm')
            return exe, npm
    exe = shutil.which('node')
    npm = shutil.which('npm')
    return (exe, npm) if exe and npm else (None, None)


def latest_version():
    with urllib.request.urlopen(f'https://registry.npmjs.org/{PKG}/latest', timeout=30) as r:
        return json.load(r)['version']


def vkey(v):
    return tuple(int(x) if x.isdigit() else 0 for x in v.split('.'))


def run(args, **kw):
    print('  >', ' '.join(os.path.basename(a) if i == 0 else a for i, a in enumerate(args)))
    return subprocess.run(args, **kw).returncode


def main():
    argv = sys.argv[1:]
    cur = open(VER_FILE, encoding='utf-8').read().strip() if os.path.exists(VER_FILE) else '0'
    want = None
    if '--version' in argv:
        want = argv[argv.index('--version') + 1]
    try:
        new = want or latest_version()
    except Exception as e:  # kein Netz: alte Liste bleibt
        print(f'Treiberliste: neueste Version nicht abrufbar ({e}) – bleibt bei {cur}.')
        return 0
    print(f'Treiberliste: eingetragen {cur}, verfuegbar {new}')
    if '--pruefen' in argv:
        return 0
    have = os.path.exists(os.path.join(REL, 'zb_drivers.bin'))
    if have and new == cur and '--neu' not in argv:
        print('Treiberliste: schon aktuell.')
        return 0
    if not want and vkey(new) < vkey(cur):
        print('Treiberliste: eingetragene Version ist neuer – nichts zu tun.')
        return 0

    node, npm = find_node()
    if not node:
        print('Treiberliste: Node.js fehlt (C:/zp/_tools/node oder SOC_NODE) – alte Liste bleibt.')
        return 1

    mod = os.path.join(CACHE, new)
    if not os.path.isdir(os.path.join(mod, 'node_modules', PKG)):
        os.makedirs(mod, exist_ok=True)
        # --ignore-scripts: native Teile (serialport) braucht der Generator nicht; node in den PATH fuer npm
        env = dict(os.environ, PATH=os.path.dirname(node) + os.pathsep + os.environ.get('PATH', ''))
        if run([npm, 'install', '--prefix', mod, '--no-audit', '--no-fund', '--omit=dev', '--ignore-scripts',
                f'{PKG}@{new}'], cwd=mod, shell=(os.name == 'nt'), env=env) != 0:
            print('Treiberliste: npm install fehlgeschlagen – alte Liste bleibt.')
            return 1

    tmp_bin = os.path.join(CACHE, f'zb_drivers-{new}.bin')
    tmp_md = os.path.join(CACHE, f'zb_drivers-{new}.md')
    if run([node, GEN, os.path.join(mod, 'node_modules'), tmp_bin, tmp_md], cwd=H2) != 0 \
            or not os.path.isfile(tmp_bin):
        print('Treiberliste: Erzeugen fehlgeschlagen (neue Paketversion passt evtl. nicht zum Generator) '
              '– alte Liste bleibt.')
        return 1
    size = os.path.getsize(tmp_bin)
    if size > MAX_SIZE:
        print(f'Treiberliste: {size} Bytes > {MAX_SIZE} (Bereich zbdrv) – alte Liste bleibt.')
        return 1

    os.makedirs(REL, exist_ok=True)
    shutil.copyfile(tmp_bin, os.path.join(REL, 'zb_drivers.bin'))
    shutil.copyfile(tmp_md, os.path.join(REL, 'zb_drivers.md'))
    with open(VER_FILE, 'w', encoding='utf-8', newline='\n') as f:
        f.write(new + '\n')
    print(f'Treiberliste: {cur} -> {new}, {size // 1024} KB von {MAX_SIZE // 1024} KB '
          f'({size * 100 // MAX_SIZE} %), release/zb_drivers.bin + .md erneuert.')
    # alte npm-Installationen aufraeumen (nur die aktuelle behalten)
    for d in os.listdir(CACHE):
        p = os.path.join(CACHE, d)
        if os.path.isdir(p) and d != new:
            shutil.rmtree(p, ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
