#!/usr/bin/env python3
"""Android-App "SOC BT-Check" bauen – ohne Gradle, direkt mit den Android-Build-Tools.
Build the Android app "SOC BT-Check" without Gradle, directly with the Android build tools.

  python tools/bt-check/build_apk.py            # -> tools/soc-bt-check.apk (signiert / signed)
  python tools/bt-check/build_apk.py --install  # zusaetzlich per adb aufs Handy / also install via adb

Werkzeuge in einem Ordner, den die Umgebungsvariable SOC_ANDROID nennt
(tools in a folder named by the environment variable SOC_ANDROID):
  jdk-17*/                 Java 17 (Temurin, ZIP)
  sdk/build-tools/34.0.0   aapt2, d8, zipalign, apksigner  (sdkmanager "build-tools;34.0.0")
  sdk/platforms/android-34 android.jar                     (sdkmanager "platforms;android-34")
  keystore/soc-btcheck.jks eigener Signierschluessel – wird beim ersten Bau angelegt (own signing key, created on
                           first build). SICHERN: ohne ihn laesst sich die App nicht mehr aktualisieren.
"""
import glob
import os
import re
import secrets
import shutil
import subprocess
import sys
import zipfile

APP = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(APP, 'build')
TOOLS = os.environ.get('SOC_ANDROID', '')
if not TOOLS or not os.path.isdir(TOOLS):
    sys.exit('SOC_ANDROID nicht gesetzt: Ordner mit JDK und SDK angeben (siehe oben). '
             '/ SOC_ANDROID not set: folder with JDK and SDK (see above).')
BAT = '.bat' if os.name == 'nt' else ''
SDK = os.path.join(TOOLS, 'sdk')
BT = os.path.join(SDK, 'build-tools', '34.0.0')
JAR = os.path.join(SDK, 'platforms', 'android-34', 'android.jar')
KS_DIR = os.path.join(TOOLS, 'keystore')
KS = os.path.join(KS_DIR, 'soc-btcheck.jks')
KS_PW = os.path.join(KS_DIR, 'soc-btcheck-passwort.txt')
PKG = 'de.simpleopencamper.btcheck'
DEST = os.path.join(os.path.dirname(APP), 'soc-bt-check.apk')


def jdk():
    c = sorted(glob.glob(os.path.join(TOOLS, 'jdk-17*')))
    c = [x for x in c if os.path.isdir(x)]
    if not c:
        sys.exit('Java 17 fehlt unter ' + TOOLS)
    return c[-1]


JAVA_HOME = jdk()
ENV = dict(os.environ, JAVA_HOME=JAVA_HOME, ANDROID_HOME=SDK,
           PATH=os.pathsep.join([os.path.join(JAVA_HOME, 'bin'), os.environ['PATH']]))


def run(*a, cwd=None):
    r = subprocess.run([str(x) for x in a], env=ENV, capture_output=True, text=True, errors='replace', cwd=cwd)
    if r.returncode:
        print(r.stdout, r.stderr)
        sys.exit('Fehler bei: ' + os.path.basename(str(a[0])))
    return r.stdout


def version():
    v = open(os.path.join(APP, 'VERSION'), encoding='utf-8').read().strip()
    n = [int(x) for x in re.findall(r'\d+', v)[:3]] + [0, 0, 0]
    return v, n[0] * 10000 + n[1] * 100 + n[2]


def keystore():
    if os.path.exists(KS):
        return open(KS_PW, encoding='utf-8').read().strip()
    os.makedirs(KS_DIR, exist_ok=True)
    pw = secrets.token_urlsafe(18)
    run(os.path.join(JAVA_HOME, 'bin', 'keytool'), '-genkeypair', '-keystore', KS, '-storepass', pw, '-keypass', pw,
        '-alias', 'soc', '-keyalg', 'RSA', '-keysize', '3072', '-validity', '18250', '-dname', 'CN=Simple Open Camper')
    with open(KS_PW, 'w', encoding='utf-8') as f:
        f.write(pw)
    print('Neuer Signierschluessel:', KS, '– bitte sichern!')
    return pw


def main():
    ver, code = version()
    shutil.rmtree(OUT, ignore_errors=True)
    gen, cls, dex = (os.path.join(OUT, x) for x in ('gen', 'classes', 'dex'))
    for d in (gen, cls, dex):
        os.makedirs(d)
    bc = os.path.join(gen, *PKG.split('.'), 'BuildConfig.java')
    os.makedirs(os.path.dirname(bc), exist_ok=True)
    with open(bc, 'w', encoding='utf-8') as f:
        f.write(f'package {PKG};\npublic final class BuildConfig {{ public static final String VERSION = "{ver}"; }}\n')
    # Ressourcen
    res_zip = os.path.join(OUT, 'res.zip')
    run(os.path.join(BT, 'aapt2'), 'compile', '--dir', os.path.join(APP, 'res'), '-o', res_zip)
    base = os.path.join(OUT, 'base.apk')
    run(os.path.join(BT, 'aapt2'), 'link', '-o', base, '-I', JAR, '--manifest', os.path.join(APP, 'AndroidManifest.xml'),
        '--java', gen, '--min-sdk-version', '24', '--target-sdk-version', '34',
        '--version-code', str(code), '--version-name', ver, res_zip)
    # Java -> class -> dex
    srcs = glob.glob(os.path.join(APP, 'src', '**', '*.java'), recursive=True) + \
        glob.glob(os.path.join(gen, '**', '*.java'), recursive=True)
    run(os.path.join(JAVA_HOME, 'bin', 'javac'), '-encoding', 'UTF-8', '-source', '8', '-target', '8', '-nowarn',
        '-Xlint:-options', '-classpath', JAR, '-d', cls, *srcs)   # -classpath: Lambdas brauchen die JDK-Klassen
    classes = glob.glob(os.path.join(cls, '**', '*.class'), recursive=True)
    run(os.path.join(BT, 'd8' + BAT), '--release', '--min-api', '24', '--lib', JAR, '--output', dex, *classes)
    # zusammenfuegen, ausrichten, signieren
    unsigned = os.path.join(OUT, 'unsigned.apk')
    shutil.copyfile(base, unsigned)
    with zipfile.ZipFile(unsigned, 'a', zipfile.ZIP_DEFLATED) as z:
        for f in sorted(os.listdir(dex)):
            if f.endswith('.dex'):
                z.write(os.path.join(dex, f), f)
    aligned = os.path.join(OUT, 'aligned.apk')
    run(os.path.join(BT, 'zipalign'), '-p', '-f', '4', unsigned, aligned)
    pw = keystore()
    run(os.path.join(BT, 'apksigner' + BAT), 'sign', '--ks', KS, '--ks-pass', 'pass:' + pw, '--ks-key-alias', 'soc',
        '--out', DEST, aligned)
    run(os.path.join(BT, 'apksigner' + BAT), 'verify', DEST)
    for f in glob.glob(DEST + '.idsig'):
        os.remove(f)
    print(f'App {ver} (Code {code}): {DEST} ({os.path.getsize(DEST) // 1024} KB)')
    if '--install' in sys.argv:
        adb = shutil.which('adb') or 'adb'
        print(run(adb, 'install', '-r', DEST))


if __name__ == '__main__':
    main()
