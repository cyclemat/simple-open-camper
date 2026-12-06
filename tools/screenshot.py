#!/usr/bin/env python3
"""Screenshot eines Panels ueber USB (serielle Schnittstelle) holen und als PNG speichern.
Screenshot of a panel over USB (serial port), saved as PNG.

Aufruf / usage:
    python tools/screenshot.py                 # Port suchen und auswaehlen / find and choose the port
    python tools/screenshot.py COM12           # bestimmter Port / given port
    python tools/screenshot.py COM12 bild.png  # bestimmte Datei / given file

Braucht pyserial (pip install pyserial; steckt auch in PlatformIO:
~/.platformio/penv/Scripts/python.exe tools/screenshot.py).

Gespeichert wird im Bilder-Ordner des Benutzers (Windows: Bilder/Pictures, auch wenn er verschoben ist; macOS:
~/Pictures; Linux: XDG-Bilderordner). Gibt es den nicht, fragt das Programm, wohin.

Das Panel antwortet auf den Befehl "screenshot" mit
    SOCSHOT <breite> <hoehe> RLE565\\n  Laeufe [Anzahl 1..255][Pixel RGB565 little endian]  \\nSOCEND\\n
(ab 0.2.30, alle Panels mit Bildspeicher) oder – Display-Testfirmware und aeltere Versionen – mit
    SOCSHOT <breite> <hoehe> RGB565\\n  <breite*hoehe*2 Bytes, little endian>  \\nSOCEND\\n
Das ist der Bildspeicher (was die Oberflaeche gezeichnet hat). Fehler auf dem Weg zum Display sind darauf nicht zu
sehen – sauberer Screenshot + Fehler auf dem Display = Uebertragungsproblem.
"""
import locale
import os
import struct
import subprocess
import sys
import time
import zlib

DE = (locale.getlocale()[0] or os.environ.get('LANG', '') or 'de').lower().startswith(('de', 'german'))


def t(de, en):
    return de if DE else en


try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit(t('pyserial fehlt: "pip install pyserial" ausführen (oder das Python von PlatformIO nehmen).',
               'pyserial is missing: run "pip install pyserial" (or use the Python that comes with PlatformIO).'))

# USB-Kennungen, hinter denen meist ein ESP32 steckt: Espressif (eingebautes USB), WCH CH34x, Silabs CP210x, FTDI
ESP_VIDS = {0x303A: 'Espressif', 0x1A86: 'CH34x', 0x10C4: 'CP210x', 0x0403: 'FTDI'}


# ---------------------------------------------------------------- Port waehlen
def choose_port():
    ports = sorted(list_ports.comports(), key=lambda p: (p.vid not in ESP_VIDS, p.device))
    if not ports:
        sys.exit(t('Keine serielle Schnittstelle gefunden. Ist das Panel per USB angeschlossen?',
                   'No serial port found. Is the panel connected via USB?'))
    if len(ports) == 1:
        print('Port: %s - %s' % (ports[0].device, ports[0].description or ''))
        return ports[0].device
    print(t('Gefundene Schnittstellen:', 'Serial ports found:'))
    for i, p in enumerate(ports, 1):
        tag = ('  [%s]' % ESP_VIDS[p.vid]) if p.vid in ESP_VIDS else ''
        print('  %d) %-14s %s%s' % (i, p.device, p.description or '', tag))
    while True:
        a = input(t('Nummer wählen [1]: ', 'Choose number [1]: ')).strip()
        if not a:
            return ports[0].device
        if a.isdigit() and 1 <= int(a) <= len(ports):
            return ports[int(a) - 1].device
        if any(a == p.device for p in ports):
            return a


# ---------------------------------------------------------------- Bilder-Ordner
def windows_pictures():
    try:
        import ctypes
        from ctypes import wintypes

        class GUID(ctypes.Structure):
            _fields_ = [('d1', wintypes.DWORD), ('d2', wintypes.WORD), ('d3', wintypes.WORD), ('d4', ctypes.c_ubyte * 8)]

        # FOLDERID_Pictures {33E28130-4E1E-4676-835A-98395C3BC3BB} – stimmt auch, wenn der Ordner verschoben ist (OneDrive)
        fid = GUID(0x33E28130, 0x4E1E, 0x4676, (ctypes.c_ubyte * 8)(0x83, 0x5A, 0x98, 0x39, 0x5C, 0x3B, 0xC3, 0xBB))
        p = ctypes.c_wchar_p()
        if ctypes.windll.shell32.SHGetKnownFolderPath(ctypes.byref(fid), 0, None, ctypes.byref(p)) == 0:
            path = p.value
            ctypes.windll.ole32.CoTaskMemFree(p)
            return path
    except Exception:
        pass
    return os.path.join(os.environ.get('USERPROFILE', os.path.expanduser('~')), 'Pictures')


def linux_pictures():
    home = os.path.expanduser('~')
    try:
        r = subprocess.run(['xdg-user-dir', 'PICTURES'], capture_output=True, text=True, timeout=3)
        p = r.stdout.strip()
        if r.returncode == 0 and p and os.path.normpath(p) != os.path.normpath(home):
            return p
    except Exception:
        pass
    cfg = os.path.join(os.environ.get('XDG_CONFIG_HOME', os.path.join(home, '.config')), 'user-dirs.dirs')
    try:
        for line in open(cfg, encoding='utf-8'):
            if line.startswith('XDG_PICTURES_DIR='):
                p = line.split('=', 1)[1].strip().strip('"').replace('$HOME', home)
                if os.path.normpath(p) != os.path.normpath(home):
                    return p
    except OSError:
        pass
    for name in ('Bilder', 'Pictures'):
        if os.path.isdir(os.path.join(home, name)):
            return os.path.join(home, name)
    return os.path.join(home, 'Pictures')


def pictures_dir():
    if sys.platform.startswith('win'):
        d = windows_pictures()
    elif sys.platform == 'darwin':
        d = os.path.join(os.path.expanduser('~'), 'Pictures')
    else:
        d = linux_pictures()
    if d and os.path.isdir(d):
        return d
    print(t('Bilder-Ordner nicht gefunden (%s).' % d, 'Pictures folder not found (%s).' % d))
    a = input(t('Wohin speichern? [aktueller Ordner]: ', 'Where to save? [current folder]: ')).strip().strip('"')
    d = os.path.abspath(os.path.expanduser(a or '.'))
    os.makedirs(d, exist_ok=True)
    return d


# ---------------------------------------------------------------- Empfangen
def receive(port):
    s = serial.Serial()
    s.port = port
    s.baudrate = 115200
    s.timeout = 5
    s.dtr = False   # kein Neustart beim Oeffnen / no reset when opening
    s.rts = False
    try:
        s.open()
    except serial.SerialException as e:
        sys.exit(t('%s lässt sich nicht öffnen (%s). Ist der Port in einem anderen Programm offen, z. B. im Monitor '
                   'von VS Code?' % (port, e),
                   'Cannot open %s (%s). Is the port open in another program, e.g. the VS Code monitor?' % (port, e)))
    s.reset_input_buffer()
    s.write(b'screenshot\n')
    s.flush()

    head = b''   # Kopfzeile suchen (davor koennen Log-Zeilen kommen)
    t0 = time.time()
    while b'SOCSHOT ' not in head:
        b = s.read(1)
        if not b and time.time() - t0 > 10:
            sys.exit(t('Keine Antwort vom Panel. Firmware ab 0.2.30? Richtiger Port?',
                       'No answer from the panel. Firmware 0.2.30 or newer? Right port?'))
        head = (head + b)[-64:]
    line = s.read_until(b'\n')[:-1].decode(errors='replace').split()
    w, h, fmt = int(line[0]), int(line[1]), line[2]
    total = w * h
    print(t('Empfange %d x %d ...' % (w, h), 'Receiving %d x %d ...' % (w, h)))
    px = bytearray()   # RGB565 little endian, 2 Byte je Pixel
    got = 0
    tail = b''         # was nach dem letzten Pixel schon mitkam (Ende-Kennung)
    t0 = time.time()
    if fmt == 'RGB565':
        n = total * 2
        while len(px) < n:
            c = s.read(min(65536, n - len(px)))
            if not c:
                sys.exit(t('Abgebrochen nach %d von %d Bytes' % (len(px), n), 'Aborted after %d of %d bytes' % (len(px), n)))
            px += c
        got = n
    elif fmt == 'RLE565':
        rest = b''
        done = 0
        while done < total:
            c = s.read(4096)
            if not c:
                sys.exit(t('Abgebrochen nach %d von %d Pixeln' % (done, total), 'Aborted after %d of %d pixels' % (done, total)))
            got += len(c)
            buf = rest + c
            k = len(buf) - len(buf) % 3
            rest = buf[k:]
            for i in range(0, k, 3):
                if done == total:
                    rest = buf[i:]
                    break
                run = buf[i]
                if run == 0 or done + run > total:
                    sys.exit(t('Daten gestört (vermutlich kam eine Log-Zeile dazwischen) - bitte noch einmal versuchen.',
                               'Data garbled (probably a log line got in between) - please try again.'))
                px += buf[i + 1:i + 3] * run
                done += run
            print('\r  %3d %%' % (done * 100 // total), end='', flush=True)
        print()
        tail = rest
    else:
        sys.exit(t('Unbekanntes Format: ', 'Unknown format: ') + fmt)
    end = tail[:8]
    if len(end) < 8:
        end += s.read(8 - len(end))
    s.close()
    if end != b'\nSOCEND\n':
        print(t('Hinweis: Ende-Kennung fehlt - das Bild kann gestört sein.', 'Note: end marker missing - the image may be garbled.'))
    dt = time.time() - t0
    print(t('Fertig in %.1f s (%d KB übertragen)' % (dt, got // 1024), 'Done in %.1f s (%d KB transferred)' % (dt, got // 1024)))
    return w, h, px


# ---------------------------------------------------------------- PNG schreiben (nur Standardbibliothek)
def write_png(path, w, h, px):
    tbl = []   # RGB565 -> 3 Byte RGB
    for v in range(65536):
        r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
        tbl.append(bytes(((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))))
    vals = struct.unpack('<%dH' % (w * h), bytes(px))
    raw = bytearray()
    for y in range(h):
        raw.append(0)   # Filter: keiner
        raw += b''.join(tbl[p] for p in vals[y * w:(y + 1) * w])

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data) & 0xFFFFFFFF)

    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n')
        f.write(chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b'IDAT', zlib.compress(bytes(raw), 6)))
        f.write(chunk(b'IEND', b''))


def main():
    args = [a for a in sys.argv[1:] if a]
    port = args[0] if args else choose_port()
    if len(args) > 1:
        out = os.path.abspath(args[1])
        if not out.lower().endswith('.png'):
            out += '.png'
    else:
        out = os.path.join(pictures_dir(), time.strftime('soc-screenshot-%Y%m%d-%H%M%S.png'))
    w, h, px = receive(port)
    write_png(out, w, h, px)
    print(t('Gespeichert: ', 'Saved: ') + out)


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        print()
        sys.exit(t('Abgebrochen.', 'Cancelled.'))
