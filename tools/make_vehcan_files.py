#!/usr/bin/env python3
"""Fahrzeug-CAN: Herstellerdateien aus FahrzeugSD_Files/ fest in die Satelliten-Firmware einbetten.

Satelliten haben keine SD-Karte. Darum liegen die Dateien dort als Text in der Firmware
(src/vehcan_emb.h, liegt im Repo). Nach jeder Aenderung in FahrzeugSD_Files/ neu erzeugen:

    python tools/make_vehcan_files.py

Die Panels lesen weiter von der SD-Karte (dort kann jeder eigene Dateien ablegen).
Die aus opendbc erzeugten Dateien stehen unter MIT-Lizenz – der Lizenztext kommt mit in die Firmware.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "FahrzeugSD_Files")
OUT = os.path.join(ROOT, "src", "vehcan_emb.h")   # liegt im Repo (src/generated/ ist ausgeschlossen)


def c_str(text: str) -> str:
    out = []
    for line in text.splitlines(keepends=True):
        b = line.encode("utf-8")
        s = ""
        for ch in b:
            if ch == 0x5C:
                s += "\\\\"
            elif ch == 0x22:
                s += '\\"'
            elif ch == 0x0A:
                s += "\\n"
            elif ch == 0x0D:
                continue
            elif 0x20 <= ch < 0x7F:
                s += chr(ch)
            else:
                s += "\\%03o" % ch   # oktal: kein Ueberlauf in folgende Hex-Ziffern
        out.append('    "' + s + '"')
    return "\n".join(out) if out else '    ""'


def main() -> int:
    files = sorted(f for f in os.listdir(SRC) if f.lower().endswith(".txt") and not f.upper().startswith("LICENSE"))
    lic_path = os.path.join(SRC, "LICENSE-opendbc.txt")
    lic = open(lic_path, encoding="utf-8").read() if os.path.exists(lic_path) else ""
    parts = [
        "// Erzeugt von tools/make_vehcan_files.py aus FahrzeugSD_Files/ – nicht von Hand aendern.",
        "// Fahrzeug-CAN fuer Satelliten (keine SD-Karte): Herstellerdateien fest in der Firmware.",
        "// Dateien aus opendbc (commaai/opendbc, MIT-Lizenz, siehe VEHCAN_LICENSE) und eigene (fiat.txt).",
        "#pragma once",
        "",
        "struct VehCanEmbFile {",
        "  const char *file;",
        "  const char *text;",
        "};",
        "",
    ]
    total = 0
    for i, f in enumerate(files):
        t = open(os.path.join(SRC, f), encoding="utf-8").read()
        total += len(t.encode("utf-8"))
        parts.append("static const char VEHCAN_EMB_%d[] =\n%s;" % (i, c_str(t)))
    parts.append("")
    parts.append("static const VehCanEmbFile VEHCAN_EMB[] = {")
    for i, f in enumerate(files):
        parts.append('    {"%s", VEHCAN_EMB_%d},' % (f, i))
    parts.append("};")
    parts.append("static const int VEHCAN_EMB_N = %d;" % len(files))
    parts.append("")
    parts.append("static const char VEHCAN_LICENSE[] =\n%s;" % c_str(lic))
    parts.append("")
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as o:
        o.write("\n".join(parts))
    print("%s: %d Dateien, %d Byte Text" % (os.path.relpath(OUT, ROOT), len(files), total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
