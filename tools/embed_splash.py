# PlatformIO-Pre-Script fuer Firmwares ohne Web-Editor (rundes Zusatzdisplay crowpanel-146-remote): bettet nur das
# Startbild ein -> src/generated/splash_jpg.h (gleiche Datei und Bildwahl wie tools/embed_web.py fuer die Panels:
# eigene splash_round.jpg im Projektordner hat Vorrang, sonst assets/splash_round.jpg).
import os

try:
    Import("env")  # noqa: F821  (nur innerhalb von PlatformIO vorhanden)
    # VS Code/IntelliSense fuehrt die Pre-Scripts des gerade offenen Projekts auch ohne Build aus. Dann nichts
    # schreiben: src/generated/ teilen sich alle Projekte – sonst landet z. B. das runde Startbild mitten in einem
    # laufenden P4-Build (2026-12-02).
    if env.IsIntegrationDump():  # noqa: F821
        Return()  # noqa: F821
    root = os.path.dirname(env.subst("$PROJECT_SRC_DIR"))  # noqa: F821
except NameError:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

splash = ""
for _c in (os.path.join(root, "splash_round.jpg"), os.path.join(root, "assets", "splash_round.jpg")):
    if os.path.exists(_c):
        splash = _c
        break
sdst = os.path.join(root, "src", "generated", "splash_jpg.h")
head = ("// Automatisch erzeugt von tools/embed_web.py bzw. tools/embed_splash.py - nicht bearbeiten.\n"
        "#pragma once\n#include <stdint.h>\n#include <stddef.h>\n\n")
jpg = b""
if splash:
    with open(splash, "rb") as f:
        jpg = f.read()
    if jpg[:2] != b"\xff\xd8":
        print("WARNUNG: %s ist kein JPEG – Startbild weggelassen" % splash)
        jpg = b""
    elif b"\xff\xc2" in jpg:
        print("WARNUNG: %s ist 'progressive' gespeichert – bitte als 'baseline' speichern." % splash)
if jpg:
    rows = [", ".join("0x%02x" % b for b in jpg[i:i + 20]) for i in range(0, len(jpg), 20)]
    sout = (head + "#define SPLASH_JPG_LEN %d\n" % len(jpg) +
            "static const uint8_t SPLASH_JPG[] = {\n    " + ",\n    ".join(rows) + "\n};\n")
    print("Startbild eingebettet: %s, %d Bytes" % (os.path.relpath(splash, root), len(jpg)))
else:
    sout = head + "#define SPLASH_JPG_LEN 0\n"
os.makedirs(os.path.dirname(sdst), exist_ok=True)
sold = open(sdst, encoding="utf-8", errors="replace").read() if os.path.exists(sdst) else ""
if sold != sout:
    with open(sdst, "w", encoding="utf-8") as f:
        f.write(sout)
