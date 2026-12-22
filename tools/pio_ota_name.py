# PlatformIO-Pre-Skript: setzt -DSOC_OTA_NAME="<release-dateiname>" je Umgebung, damit das Panel seine eigene
# Online-Update-Datei (release/ota/<name>.bin) kennt. Die Zuordnung Umgebung -> Dateiname steht an EINER Stelle:
# tools/release_local.py (Liste ENVS, Eintraege panel-…). Ist die Umgebung dort nicht gelistet (Test-/Sonderbau, Satellit), wird nichts
# gesetzt -> das Online-Update ist dann aus (panel_update.h: WITH_PANEL_UPDATE 0). Das Skript darf den Build NIE
# abbrechen; schlaegt die Zuordnung fehl, baut die Firmware einfach ohne Online-Update.
import os
import sys

Import("env")  # noqa: F821  (von PlatformIO bereitgestellt)

_release_panel = False   # Umgebung steht als Panel in der Release-Liste (fuer die RAM-Spur unten)

try:
    # PlatformIO fuehrt Pre-Skripte per exec aus – dort gibt es KEIN __file__ (0.2.51: deshalb fehlte das Online-Update
    # in allen Panels). Der Ordner tools/ liegt im Projektordner (Hauptprojekt) oder eine Ebene darueber (p4-sock32 …).
    proj = env.subst("$PROJECT_DIR")
    here = None
    for cand in (os.path.join(proj, "tools"), os.path.join(proj, "..", "tools")):
        if os.path.exists(os.path.join(cand, "release_local.py")):
            here = os.path.abspath(cand)
            break
    if not here:
        raise RuntimeError("tools/release_local.py nicht gefunden")
    if here not in sys.path:
        sys.path.insert(0, here)
    from release_local import ENVS  # (env, verzeichnis, release-name) – alle Firmwares, Panels heissen panel-…

    name = None
    pioenv = env["PIOENV"]
    for e, _d, rel in ENVS:
        if e == pioenv and rel.startswith("panel-"):
            name = rel
            break
    if name:
        try:
            val = env.StringifyMacro(name)
        except Exception:
            val = '\\"%s\\"' % name
        env.Append(CPPDEFINES=[("SOC_OTA_NAME", val)])
        _release_panel = True
        print("pio_ota_name: SOC_OTA_NAME=%s (%s)" % (name, pioenv))
    else:
        print("pio_ota_name: %s steht nicht in der Release-Liste – Online-Update aus" % pioenv)
except Exception as ex:
    print("pio_ota_name: kein SOC_OTA_NAME (%s)" % ex)

# RAM-Spur (Diagnose, src/heaptrace.cpp): seit 0.2.57 in allen ESP32-S3-Panels der Release-Liste eingebaut, aber
# ab Werk AUS (nur "ramspur an" + Neustart zeichnet EINEN Start auf). Die Umleitungen rufen sonst nur das Original auf.
# SOC_RAMSPUR=0 laesst sie weg, SOC_RAMSPUR=1 erzwingt sie auch in anderen S3-Umgebungen (Selbstbau).
try:
    _mcu = env.BoardConfig().get("build.mcu", "")
except Exception:
    _mcu = ""
_rs = os.environ.get("SOC_RAMSPUR", "")
if _mcu == "esp32s3" and _rs != "0" and (_release_panel or _rs == "1"):
    env.Append(LINKFLAGS=["-Wl,--wrap=" + f for f in (
        "heap_caps_malloc", "heap_caps_calloc", "heap_caps_realloc", "heap_caps_aligned_alloc", "heap_caps_aligned_calloc",
        "heap_caps_malloc_default", "heap_caps_realloc_default", "heap_caps_malloc_prefer",
        "heap_caps_calloc_prefer", "heap_caps_free")])
    env.Append(CPPDEFINES=[("SOC_RAMSPUR", 1)])   # ohne den Schalter baut heaptrace.cpp nur leere Funktionen
    print("pio_ota_name: RAM-Spur eingebaut (ab Werk aus, Befehl 'ramspur an')")
