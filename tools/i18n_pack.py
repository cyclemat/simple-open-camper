# Packt die Uebersetzungstabelle src/i18n/<sprache>.h fuer den ESP32-P4 (Aufruf aus tools/embed_web.py):
# src/generated/i18n_pack_<sprache>.h mit
#   I18N_PACK_HASH[] – 64-Bit-FNV-1a des deutschen Textes je Eintrag, aufsteigend sortiert
#   I18N_PACK_Z[]    – die Uebersetzungen in derselben Reihenfolge, je mit \0 abgeschlossen, zlib-gepackt
# Die Firmware entpackt das beim ersten tr() ins PSRAM (src/i18n/i18n.cpp, Entpacker tinfl im ROM des Chips).
# Spart gegenueber der Zeiger-Tabelle rund 75 KB Flash – die Sprachvarianten der P4-Firmware waren ab 0.2.61 groesser
# als der 6-MB-Programmbereich (Issue #40). Deutsch bekommt eine leere Tabelle (dann wird derselbe Code mitgebaut).
#
# Von Hand: python tools/i18n_pack.py <sprache>   (schreibt die Datei und zeigt die Groessen)
import os
import re
import sys
import zlib

_ENT = re.compile(rb'\{"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)"\}')
_ESC = {b"n": 10, b"t": 9, b"r": 13, b"0": 0, b"\\": 92, b'"': 34, b"'": 39, b"?": 63, b"a": 7, b"b": 8,
        b"f": 12, b"v": 11, b"e": 27}


def _unescape(s):
    """C-Zeichenkette (Inhalt zwischen den Anfuehrungszeichen, UTF-8-Bytes) -> Bytes wie beim Compiler."""
    out = bytearray()
    i = 0
    while i < len(s):
        c = s[i:i + 1]
        if c != b"\\":
            out += c
            i += 1
            continue
        n = s[i + 1:i + 2]
        if n == b"x":                       # \xHH… – der Compiler liest alle folgenden Hex-Ziffern
            j = i + 2
            while j < len(s) and s[j:j + 1] in b"0123456789abcdefABCDEF":
                j += 1
            v = int(s[i + 2:j], 16)
            if v > 0xFF:
                raise ValueError("Hex-Escape zu gross: %r" % s[i:j])
            out.append(v)
            i = j
        elif n in b"01234567" and n:        # Oktal, bis 3 Ziffern
            j = i + 1
            while j < len(s) and j < i + 4 and s[j:j + 1] in b"01234567":
                j += 1
            out.append(int(s[i + 1:j], 8) & 0xFF)
            i = j
        elif n in _ESC:
            out.append(_ESC[n])
            i += 2
        else:
            raise ValueError("unbekanntes Escape: %r" % s[i:i + 2])
    return bytes(out)


def fnv64(b):
    h = 14695981039346656037
    for x in b:
        h = ((h ^ x) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


def build(root, lang):
    """Inhalt der Kopfdatei und eine kurze Statistik."""
    entries = {}
    src = os.path.join(root, "src", "i18n", lang + ".h")
    if lang != "de" and os.path.exists(src):
        with open(src, "rb") as f:
            data = f.read()
        for m in _ENT.finditer(data):
            de, tx = _unescape(m.group(1)), _unescape(m.group(2))
            if de and tx:
                entries[de] = tx            # wie bisher: bei doppeltem Schluessel gilt der letzte
    hashes = {}
    for de, tx in entries.items():
        h = fnv64(de)
        if h in hashes and hashes[h][0] != de:
            raise ValueError("i18n_pack: gleiche Pruefsumme fuer %r und %r" % (de, hashes[h][0]))
        if b"\0" in tx:
            raise ValueError("i18n_pack: \\0 in der Uebersetzung von %r" % de)
        hashes[h] = (de, tx)
    order = sorted(hashes)
    raw = b"".join(hashes[h][1] + b"\0" for h in order)
    z = zlib.compress(raw, 9) if order else b""
    head = ("// Automatisch erzeugt von tools/i18n_pack.py aus src/i18n/%s.h - nicht bearbeiten.\n"
            "#pragma once\n#include <stdint.h>\n#include <stddef.h>\n\n"
            "#define I18N_PACK_N %d\n#define I18N_PACK_RAW %d\n" % (lang, len(order), len(raw)))
    if order:
        hrows = [", ".join("0x%016xull" % h for h in order[i:i + 4]) for i in range(0, len(order), 4)]
        zrows = [", ".join("0x%02x" % b for b in z[i:i + 24]) for i in range(0, len(z), 24)]
        body = ("static const uint64_t I18N_PACK_HASH[] = {\n    " + ",\n    ".join(hrows) + "\n};\n"
                "static const uint8_t I18N_PACK_Z[] = {\n    " + ",\n    ".join(zrows) + "\n};\n")
    else:
        body = "static const uint64_t I18N_PACK_HASH[1] = {0};\nstatic const uint8_t I18N_PACK_Z[1] = {0};\n"
    return head + body, (len(order), len(raw), len(z))


def write(root, lang):
    out, (n, raw, z) = build(root, lang)
    dst = os.path.join(root, "src", "generated", "i18n_pack_%s.h" % lang)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    old = open(dst, encoding="utf-8", errors="replace").read() if os.path.exists(dst) else ""
    if old != out:
        with open(dst, "w", encoding="utf-8", newline="\n") as f:
            f.write(out)
    print("Uebersetzung %s gepackt: %d Texte, %d Bytes -> %d Bytes (+ %d Bytes Pruefsummen)" % (lang, n, raw, z, 8 * n))
    return dst


if __name__ == "__main__":
    write(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), sys.argv[1] if len(sys.argv) > 1 else "es")
