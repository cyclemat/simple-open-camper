# PlatformIO-Pre-Script (nur Umgebungen mit custom_gsl3680 = 1, z. B. Guition JC8012P4A1):
# holt die Firmware-Tabelle des Touch-Chips GSL3680 aus Guitions offiziellem Paket
# guition/esp_lcd_touch_gsl3680 0.1.0 (Espressif Component Registry) und schreibt sie als
# src/generated/gsl3680_fw.h. Die Tabelle steht NICHT im Repository: laut NOTICE des Pakets liegt fuer sie keine
# Lizenz vor (die MIT-Lizenz des Pakets gilt nur fuer den Treiber-Code). Ohne die Datei baut die Firmware trotzdem,
# der Touch bleibt dann aus.
import hashlib, io, os, re, urllib.request, zipfile

URL = ("https://components-file.espressif.com/components/guition/esp_lcd_touch_gsl3680/0.1.0/"
       "guition__esp_lcd_touch_gsl3680-v0.1.0.zip")
SHA256 = "faaad012bdc95e0c0979775225948b4f9efe2c44986726f64e0db94d0c0e7cdf"
MEMBER = "private_include/gsl3680_firmware.h"

try:
    Import("env")  # noqa: F821  (nur innerhalb von PlatformIO vorhanden)
    if env.IsIntegrationDump():  # noqa: F821
        Return()  # noqa: F821
    if str(env.GetProjectOption("custom_gsl3680", "0")).strip() != "1":  # noqa: F821
        Return()  # noqa: F821
    root = os.path.dirname(env.subst("$PROJECT_SRC_DIR"))  # noqa: F821
except NameError:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

dst = os.path.join(root, "src", "generated", "gsl3680_fw.h")
if not os.path.exists(dst):
    try:
        data = urllib.request.urlopen(URL, timeout=60).read()
        if hashlib.sha256(data).hexdigest() != SHA256:
            raise RuntimeError("Pruefsumme passt nicht")
        text = zipfile.ZipFile(io.BytesIO(data)).read(MEMBER).decode("utf-8", "replace")
        pairs = re.findall(r"\{\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\}", text)
        if len(pairs) < 1000:
            raise RuntimeError("Tabelle unvollstaendig (%d Eintraege)" % len(pairs))
        ofs = ",".join("0x%02X" % (int(o, 16) & 0xFF) for o, _ in pairs)
        val = ",".join("0x%08X" % int(v, 16) for _, v in pairs)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, "w", encoding="utf-8", newline="\n") as f:
            f.write("// Erzeugt von tools/fetch_gsl3680.py aus %s – nicht ins Repository!\n" % URL)
            f.write("// Firmware-Tabelle des GSL3680 (Guition JC8012P4A1), ohne Lizenz (siehe NOTICE im Paket).\n")
            f.write("#pragma once\n#include <stdint.h>\n#define GSL3680_FW_N %d\n" % len(pairs))
            f.write("static const uint8_t GSL3680_FW_OFS[GSL3680_FW_N] = {%s};\n" % ofs)
            f.write("static const uint32_t GSL3680_FW_VAL[GSL3680_FW_N] = {%s};\n" % val)
        print("GSL3680-Tabelle: %d Eintraege -> %s" % (len(pairs), dst))
    except Exception as e:  # ohne Tabelle weiterbauen (Touch aus)
        print("GSL3680-Tabelle nicht geladen (%s) – Touch des JC8012P4A1 bleibt aus" % e)
