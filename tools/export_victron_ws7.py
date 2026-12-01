# Erzeugt den Quellcode der Victron-Edition fuer das Waveshare 7" im Victron-Repo (Unterordner waveshare/).
# Eigenes PlatformIO-Projekt mit eigenem Paketordner (waveshare/.pio/packages): Das Waveshare baut das
# Arduino-Framework per custom_sdkconfig um – mit getrenntem Ordner stoeren sich CYD (Hauptordner) und Waveshare
# nicht, ein Wechsel loest keinen Framework-Neubau aus.
#
#   python tools/export_victron_ws7.py [Zielordner]   (Standard: ../simply-open-camper-victron-beta/waveshare)
#
# Kopiert die von git erfassten Quellen, die die Umgebung waveshare-7b-victron baut, nimmt Alpha-Funktionen heraus
# (Reifendruck, siehe export_victron.py) und schreibt platformio.ini und README. Git-Befehle fuehrt es nicht aus.
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
DST = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else
                      os.path.join(ROOT, "..", "simply-open-camper-victron-beta", "waveshare"))

# wie build_src_filter von waveshare-7b; dazu Alpha (Reifendruck) und Erzeugtes
SRC_SKIP = ("src/sat/", "src/vicdisp/", "src/devsetup.", "src/p4test/", "src/updater/", "src/updater_link.",
            "src/third_party/microlink/", "src/generated/", "src/tpms.")
EXTRA = ["tools/embed_web.py", "tools/upload_wait.py", "tools/build_editor.py", "partitions.csv", "LICENSE",
         "assets/splash.jpg"]
TEXT_EXT = (".cpp", ".h", ".c", ".inc", ".html", ".json", ".py", ".ini", ".csv", ".md")
ALPHA = re.compile(r"tpms|TPMS|Reifen")   # danach darf nichts mehr davon im Ziel stehen


def tracked():
    out = subprocess.check_output(["git", "ls-files"], cwd=ROOT).decode("utf-8")
    return [l.strip() for l in out.splitlines() if l.strip()]


def wanted(rel):
    if rel.startswith("src/"):
        return not rel.startswith(SRC_SKIP)
    return rel.startswith(("include/", "web/")) or rel in EXTRA


def strip_alpha(rel, text):
    # wie export_victron.py strip_alpha (Reifendruck raus)
    if rel.endswith((".cpp", ".h", ".c", ".inc")):
        text = re.sub(r"(?ms)^[ \t]*#if WITH_TPMS\b.*?^[ \t]*#endif[^\n]*\n", "", text)
        text = re.sub(r"(?m)^[ \t]*#include \"(\.\./)?tpms\.h\"[^\n]*\n", "", text)
        text = re.sub(r"\(ble_proto_on\(BLE_P_TPMS\) && tpms_\w+\(\)\)\s*\|\|\s*", "", text)
        text = re.sub(r"\s*\|\|\s*\(ble_proto_on\(BLE_P_TPMS\) && tpms_\w+\(\)\)", "", text)
        text = re.sub(r"\s*\|\|\s*\(WITH_TPMS && p == BLE_P_TPMS\)", "", text)
        # Code-Zeile mit Reifen-Kommentar dahinter: nur den Kommentar entfernen (sonst fehlt z. B. "bool open_needed")
        text = re.sub(r"(?m)^([ \t]*[^/\s\n{][^\n]*?\S)[ \t]*//[^\n]*Reifen[^\n]*$", r"\1", text)
        text = re.sub(r"(?m)^[^\n]*(tpms_begin\(\)|BLE_P_TPMS = |Reifen)[^\n]*\n", "", text)
        text = text.replace("; mit WITH_TPMS auch Reifendruck (tpms.cpp)", "")
        text = text.replace("// SuperSense (Beta): Tankmodul, Reifendruck", "// SuperSense (Beta): Tankmodul")
        text = re.sub(r'(?m)^\{"(Kein Empfang – Sensor schlaeft|Es sind höchstens sechs Reifen)[^\n]*\n', "", text)
        text = re.sub(r'(?m)^\{"[^\n]*// src/tpms\.cpp[^\n]*\n', "", text)   # Woerterbuch: Texte nur aus tpms.cpp
    return text


def section(ini, name):
    m = re.search(r"(?ms)^\[" + re.escape(name) + r"\]\n(.*?)(?=^\[|\Z)", ini)
    if not m:
        raise SystemExit("export_victron_ws7: Abschnitt [%s] fehlt in platformio.ini" % name)
    body = m.group(1).rstrip() + "\n"
    # Kommentarbloecke vor dem naechsten Abschnitt gehoeren zu diesem – abschneiden
    return re.sub(r"(?s)(\n;[^\n]*)+\n?\Z", "\n", body)


def write_ini():
    ini = open(os.path.join(ROOT, "platformio.ini"), encoding="utf-8").read().replace("\r\n", "\n")
    board = section(ini, "env:waveshare-7b")
    ed = section(ini, "env:waveshare-7b-victron").replace("extends = env:waveshare-7b", "extends = ws7_board")
    out = """\
; Simple Open Camper – Victron Edition fuer das Waveshare ESP32-S3-Touch-LCD-7B (7", 1024x600)
; Eigenes PlatformIO-Projekt mit eigenem Paketordner: Der erste Build laedt Werkzeuge und baut das Arduino-Framework
; (custom_sdkconfig) einmalig neu – das dauert. Danach baut er schnell, auch im Wechsel mit dem CYD im Hauptordner.
;
; Bauen:        pio run -d waveshare                (aus dem Hauptordner)   bzw.  pio run   (in diesem Ordner)
; Hochladen:    pio run -d waveshare -t upload
;
; Wird automatisch erzeugt (tools/export_victron_ws7.py im Hauptprojekt) – Aenderungen hier werden beim naechsten
; Abgleich ueberschrieben.

[platformio]
default_envs = waveshare-7b-victron
packages_dir = .pio/packages

[features]
""" + section(ini, "features") + "\n[truma]\n" + section(ini, "truma") + "\n[alde]\n" + section(ini, "alde") + \
        "\n[base]\n" + section(ini, "base") + "\n; Hardware und Framework (wie waveshare-7b im Hauptprojekt)\n[ws7_board]\n" + \
        board + "\n[env:waveshare-7b-victron]\n" + ed
    with open(os.path.join(DST, "platformio.ini"), "w", encoding="utf-8", newline="\n") as f:
        f.write(out)


README = """\
# Waveshare 7" – Quellcode / source code

**Deutsch** – Quellcode der Simple Open Camper Victron Edition für das Waveshare ESP32-S3-Touch-LCD-7B. Eigenes
PlatformIO-Projekt mit eigenem Paketordner (`.pio/packages`): Der **erste Build** lädt die Werkzeuge und baut das
Arduino-Framework einmalig neu (custom_sdkconfig) – das dauert. Danach geht es schnell, und ein Build des CYD im
Hauptordner stört das Waveshare nicht (und umgekehrt).

```
pio run -d waveshare               # bauen (aus dem Hauptordner)
pio run -d waveshare -t upload     # bauen und per USB aufspielen
```

In VS Code: diesen Ordner `waveshare/` als eigenen Ordner öffnen (PlatformIO erkennt ihn dann als Projekt).
Fertige Firmware ohne Bauen: [Web-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/).

**English** – Source code of the Simple Open Camper Victron Edition for the Waveshare ESP32-S3-Touch-LCD-7B. A separate
PlatformIO project with its own package folder (`.pio/packages`): the **first build** downloads the tools and rebuilds
the Arduino framework once (custom_sdkconfig), which takes a while. After that builds are fast, and building the CYD in
the main folder does not disturb the Waveshare build (and vice versa). Build: `pio run -d waveshare`, upload:
`pio run -d waveshare -t upload`. In VS Code open the folder `waveshare/` on its own.

Dieser Ordner wird aus dem Hauptprojekt [Simple Open Camper](https://github.com/cyclemat/simply-open-camper) erzeugt
(`tools/export_victron_ws7.py`). / Generated from the main project.
"""


def main():
    files = [r for r in tracked() if wanted(r)]
    missing = [r for r in EXTRA if r not in files and not os.path.exists(os.path.join(ROOT, r))]
    if missing:
        raise SystemExit("export_victron_ws7: fehlt: %s" % ", ".join(missing))
    for r in EXTRA:
        if r not in files:
            files.append(r)
    os.makedirs(DST, exist_ok=True)
    for d in ("src", "include", "web", "tools", "assets"):   # alter Stand weg (Build-Ordner .pio bleibt)
        shutil.rmtree(os.path.join(DST, d), ignore_errors=True)
    for rel in files:
        src = os.path.join(ROOT, rel)
        dst = os.path.join(DST, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if rel.endswith(TEXT_EXT):
            with open(src, encoding="utf-8", newline="") as f:
                text = f.read()
            crlf = "\r\n" in text
            text = strip_alpha(rel, text.replace("\r\n", "\n"))
            with open(dst, "w", encoding="utf-8", newline="\r\n" if crlf else "\n") as f:
                f.write(text)
        else:
            shutil.copyfile(src, dst)
    write_ini()
    with open(os.path.join(DST, "README.md"), "w", encoding="utf-8", newline="\n") as f:
        f.write(README)
    hits = []
    for base, _, names in os.walk(DST):
        if os.sep + ".pio" in base:
            continue
        for n in names:
            p = os.path.join(base, n)
            if not n.endswith(TEXT_EXT):
                continue
            for i, line in enumerate(open(p, encoding="utf-8", errors="replace"), 1):
                if ALPHA.search(line):
                    hits.append("%s:%d: %s" % (os.path.relpath(p, DST), i, line.strip()[:120]))
    if hits:
        print("\n".join(hits))
        raise SystemExit("export_victron_ws7: %d Alpha-Treffer im Ziel" % len(hits))
    print("export_victron_ws7: %d Dateien nach %s, keine Alpha-Treffer" % (len(files), DST))


main()
