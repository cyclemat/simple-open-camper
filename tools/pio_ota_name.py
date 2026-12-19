# PlatformIO-Pre-Skript: setzt -DSOC_OTA_NAME="<release-dateiname>" je Umgebung, damit das Panel seine eigene
# Online-Update-Datei (release/ota/<name>.bin) kennt. Die Zuordnung Umgebung -> Dateiname steht an EINER Stelle:
# tools/release_local.py (Liste PANELS). Ist die Umgebung dort nicht gelistet (Test-/Sonderbau, Satellit), wird nichts
# gesetzt -> das Online-Update ist dann aus (panel_update.h: WITH_PANEL_UPDATE 0). Das Skript darf den Build NIE
# abbrechen; schlaegt die Zuordnung fehl, baut die Firmware einfach ohne Online-Update.
import os
import sys

Import("env")  # noqa: F821  (von PlatformIO bereitgestellt)

try:
    here = os.path.dirname(os.path.abspath(__file__))
    if here not in sys.path:
        sys.path.insert(0, here)
    from release_local import PANELS  # (env, verzeichnis, release-name)

    name = None
    pioenv = env["PIOENV"]
    for e, _d, rel in PANELS:
        if e == pioenv:
            name = rel
            break
    if name:
        try:
            val = env.StringifyMacro(name)
        except Exception:
            val = '\\"%s\\"' % name
        env.Append(CPPDEFINES=[("SOC_OTA_NAME", val)])
        print("pio_ota_name: SOC_OTA_NAME=%s (%s)" % (name, pioenv))
except Exception as ex:
    print("pio_ota_name: kein SOC_OTA_NAME (%s)" % ex)
