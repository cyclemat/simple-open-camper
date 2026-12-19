# Neue Version fuer ein Release: letzte Zahl in src/soc_version.h um 1 erhoehen (0.0.1.beta -> 0.0.2.beta).
# Aufruf: python tools/release_version.py      (gibt die neue Version aus)
import os
import re
import sys

p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "soc_version.h")
s = open(p, encoding="utf-8").read()
m = re.search(r'#define SOC_VERSION "([^"]+)"', s)
if not m:
    sys.exit("SOC_VERSION nicht gefunden")
old = m.group(1)
# letzte Zahlengruppe erhoehen, Zusatz (z. B. ".beta") bleibt
m2 = re.match(r"^(.*?)(\d+)(\D*)$", old)
if not m2:
    sys.exit("Version %s hat keine Zahl am Ende" % old)
new = "%s%d%s" % (m2.group(1), int(m2.group(2)) + 1, m2.group(3))
open(p, "w", encoding="utf-8", newline="\n").write(s.replace('"%s"' % old, '"%s"' % new, 1))
print(new)

# Funkmodul ESP32-H2: seit 0.2.51 ist das Zigbee-Programm im Haupt-Repo (frueher Untermodul
# zigbee-h2-coordinator). Beide H2-Programme tragen jetzt dieselbe Nummer wie die Haupt-Firmware:
#   Zigbee-Programm      = zigbee-h2/include/zb_link.h  (#define ZB_H2_FW "...")
#   Bluetooth-Programm   = h2-bt/version.txt            (ESP-IDF stempelt sie in den App-Kopf)
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
zbp = os.path.join(ROOT, "zigbee-h2", "include", "zb_link.h")
if os.path.exists(zbp):
    zs = open(zbp, encoding="utf-8").read()
    zs2 = re.sub(r'(#define ZB_H2_FW ")[^"]+(")', lambda mm: mm.group(1) + new + mm.group(2), zs, count=1)
    if zs2 != zs:
        open(zbp, "w", encoding="utf-8", newline="\n").write(zs2)
btp = os.path.join(ROOT, "h2-bt", "version.txt")
if os.path.exists(btp):
    open(btp, "w", encoding="utf-8", newline="\n").write(new + "\n")

# Simulator (GitHub Pages) mit dem aktuellen Editor und der neuen Versionsnummer neu erzeugen
import subprocess
subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "make_simulator.py")], check=False)
