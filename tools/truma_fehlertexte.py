#!/usr/bin/env python3
"""Truma-Fehlertexte fuer die SD-Karte des Panels erzeugen (eine vollstaendige Datei je Sprache).

Das Panel zeigt zu einer Truma-Fehlernummer (z. B. "Stoerung, Code 504") auf Antippen Bedeutung und Loesung an. Die
Texte stammen NICHT aus dem Projekt, sondern aus den Daten der Truma Diagnostic Suite auf dem eigenen Rechner. Dieses
Werkzeug liest sie ein und schreibt je Sprache eine einfache Textdatei, die man auf die SD-Karte kopiert:

    <SD-Karte>/panel/truma-fehler-<sprache>.txt      z. B. truma-fehler-de.txt

Quellen (eine davon):
  --suite ORDNER   Ordner "ProductInfos" der Truma Diagnostic Suite, z. B.
                   "C:\\Program Files\\Truma\\DiagnosticSuiteTC\\Data\\ProductInfos"
                   (Produktdateien *.cbor, ErrorText_<sprache>.csv, product-mapping.json). Alle 8 Sprachen:
                   de en fr es it nl da sv.
  --db DATEI ...   bereits zusammengefuehrte truma_db_<sprache>.json (Format des Truma-LIN-Tools) oder die freie
                   Sammlung TrumaSD_Files/truma_db.json (eigene Kurzbeschreibungen, Deutsch und Englisch in einer
                   Datei: Felder user_de/user_en, userhints_de/userhints_en).
Ohne Angabe: tools/truma-db/truma_db_*.json, sonst der Standardordner der Diagnostic Suite.

Dateien aus der Diagnostic Suite enthalten Texte von Truma: nur fuer den eigenen Gebrauch, nicht ins Repo, nicht
weitergeben. Ausgabe ab Werk nach tools/truma-db/sd/ (in .gitignore). Die freie Sammlung darf weitergegeben werden –
fertige Dateien daraus liegen in TrumaSD_Files/ (erzeugt mit: --db TrumaSD_Files/truma_db.json --out TrumaSD_Files).

Dateiaufbau (UTF-8, eine Zeile je Fehler, '#' = Kommentar):
    Schluessel|Art|Bedeutung|Was tun|Service|Hinweise fuer den Service
  Schluessel  Fehlernummer, gilt fuer Combi (Gas und Diesel), CombiNeo, iNet X …       z. B. 504
              mit Kennbuchstaben nur fuer eine Geraetefamilie (geht vor):               z. B. D504
              G Combi Gas · D Combi D ab 2018 · DA aeltere Combi D · N CombiNeo · V VarioHeat · A Aventa ·
              W AquaGo · M Mover · X iNet X · CP CP plus · R RVcore · EZ Eezy · Z sonstige
  Art         W = Warnung, E = Stoerung, leer = unbekannt
  Texte       Zeilenumbruch als \\n; mehrere Hinweise stehen als "• …\\n• …" in einem Feld
"""
import argparse
import collections
import datetime
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DB_DIR = os.path.join(ROOT, "tools", "truma-db")
SUITE_DEFAULT = r"C:\Program Files\Truma\DiagnosticSuiteTC\Data\ProductInfos"
LANGS = ["de", "en", "fr", "es", "it", "nl", "da", "sv"]

# Familien, deren Texte ohne Kennbuchstaben gelten (in dieser Reihenfolge): die Heizungen, die das Panel bedient
GENERIC = ["G", "D", "N"]


# ------------------------------------------------------------------ CBOR (nur Lesen, ohne Zusatzpaket)
class Cbor:
    def __init__(self, b):
        self.b, self.i = b, 0

    def _arg(self, ai):
        if ai < 24:
            return ai
        n = {24: 1, 25: 2, 26: 4, 27: 8}.get(ai)
        if n is None:
            return None   # unbestimmte Laenge
        v = int.from_bytes(self.b[self.i:self.i + n], "big")
        self.i += n
        return v

    def read(self):
        ib = self.b[self.i]
        self.i += 1
        mt, ai = ib >> 5, ib & 0x1F
        if mt == 7:
            if ai == 20: return False
            if ai == 21: return True
            if ai in (22, 23): return None
            if ai == 25:
                v = struct.unpack(">e", self.b[self.i:self.i + 2])[0]; self.i += 2; return v
            if ai == 26:
                v = struct.unpack(">f", self.b[self.i:self.i + 4])[0]; self.i += 4; return v
            if ai == 27:
                v = struct.unpack(">d", self.b[self.i:self.i + 8])[0]; self.i += 8; return v
            if ai == 31: return StopIteration
            return self._arg(ai)
        n = self._arg(ai)
        if mt == 0: return n
        if mt == 1: return -1 - n
        if mt in (2, 3):
            if n is None:   # Stuecke bis zum Ende-Zeichen
                parts = []
                while True:
                    p = self.read()
                    if p is StopIteration: break
                    parts.append(p)
                return (b"" if mt == 2 else "").join(parts)
            raw = self.b[self.i:self.i + n]
            self.i += n
            return raw if mt == 2 else raw.decode("utf-8", "replace")
        if mt == 4:
            out = []
            while n is None or len(out) < n:
                v = self.read()
                if v is StopIteration: break
                out.append(v)
            return out
        if mt == 5:
            out, k = {}, 0
            while n is None or k < n:
                key = self.read()
                if key is StopIteration: break
                out[key] = self.read()
                k += 1
            return out
        if mt == 6:
            return self.read()   # Tag: nur den Inhalt
        raise ValueError("CBOR: unbekannter Typ")


# ------------------------------------------------------------------ Familien
def family(name, fids):
    fids = {f.upper().replace("0X", "0x") for f in fids}
    nm = name.lower()
    diesel = re.search(r"\bd\b", nm) is not None
    if "0x0310" in fids: return "DA"
    if "0x0320" in fids: return "D"
    if "0x0350" in fids: return "D" if diesel else "G"
    if fids & {"0x0301", "0x0340"}: return "G"
    if "0x0620" in fids or "varioheat" in nm: return "V"
    if any(f.startswith("0x0C") for f in fids) or "aventa" in nm or "saphir" in nm: return "A"
    if "0x0903" in fids or "aquago" in nm: return "W"
    if any(f.startswith("0x12") for f in fids) or "mover" in nm or "go2" in nm: return "M"
    if "0x2000" in fids or "cp plus" in nm: return "CP"
    if "combineo" in nm: return "N"
    if "inet x" in nm: return "X"
    if "rvcore" in nm: return "R"
    if "eezy" in nm or "0x612" in fids: return "EZ"
    if nm.startswith("combi") or nm.startswith("truma combi"): return "D" if diesel else "G"
    return "Z"


# Zeichen, die die Schrift des Panels nicht kennt (nur Latin-1 und wenige Sonderzeichen)
REPLACE = {"Ω": "Ohm", "Ω": "Ohm", "≥": ">=", "≤": "<=", "→": "->", "­": ""}


def clean(t):
    t = t or ""
    for k, v in REPLACE.items():
        t = t.replace(k, v)
    t = t.replace("\r\n", "\n").replace("\r", "\n").replace("\n", "\\n").replace("|", "/")
    return t.strip()


def hints(lst):
    lst = [clean(x) for x in (lst or []) if clean(x)]
    return "\\n".join("• " + x for x in lst)


def sev_text(s):
    return {1: "W", 2: "E"}.get(s, "")


# ------------------------------------------------------------------ Quellen
def load_suite(folder, lang):
    """Liefert [(produktname, familie, [eintraege])]; eintrag = (code, art, bedeutung, was tun, service, s-hinweise)"""
    csv = os.path.join(folder, f"ErrorText_{lang}.csv")
    if not os.path.exists(csv):
        raise SystemExit(f"{csv} fehlt")
    texts = {}
    with open(csv, encoding="utf-8-sig") as f:
        for line in f:
            line = line.rstrip("\r\n")
            if "|" in line:
                k, v = line.split("|", 1)
                texts[k.strip()] = v
    fid_of = collections.defaultdict(set)
    pm = os.path.join(folder, "product-mapping.json")
    if os.path.exists(pm):
        with open(pm, encoding="utf-8-sig") as f:
            for s in json.load(f).get("trumaSystems", []):
                for sn in s.get("serialNumbers", []):
                    for d in sn.get("devices", []):
                        if d.get("fid"): fid_of[s["name"]].add(d["fid"])

    def t(x):
        return texts.get(str(x), "") if x is not None else ""

    out = []
    for path in sorted(glob.glob(os.path.join(folder, "*.cbor"))):
        try:
            with open(path, "rb") as f:
                d = Cbor(f.read()).read()
        except Exception as e:   # beschaedigte oder fremde Datei: auslassen
            print(f"  uebersprungen: {os.path.basename(path)} ({e})")
            continue
        ts = d.get("trumaSystem") if isinstance(d, dict) else None
        if not isinstance(ts, dict) or not ts.get("notifications"):
            continue
        name = ts.get("name") or os.path.splitext(os.path.basename(path))[0]
        rows = []
        for n in ts["notifications"]:
            if not isinstance(n, dict) or not isinstance(n.get("code"), int):
                continue
            rows.append((n["code"], sev_text(n.get("severity")), clean(t(n.get("user"))),
                         hints([t(x) for x in n.get("userhints") or []]), clean(t(n.get("service"))),
                         hints([t(x) for x in n.get("servicehints") or []])))
        out.append((name, family(name, fid_of.get(name, ())), rows))
    return out


UNSURE = {"de": " (Zuordnung nicht sicher)", "en": " (assignment not certain)"}


def load_db(path):
    """Liefert [(sprache, kopfzeile, produkte)]. Eine Sprache je Datei (truma_db_<sprache>.json) oder – bei der freien
    Sammlung mit Feldern user_<sprache> – alle darin enthaltenen Sprachen."""
    with open(path, encoding="utf-8") as f:
        d = json.load(f)
    fid_of = collections.defaultdict(set)
    for fid, lst in (d.get("fid_map") or {}).items():
        for x in lst:
            fid_of[x.get("model", "")].add(fid)
    langs = sorted({k[5:] for p in d.get("products", []) for e in p.get("errors", []) for k in e
                    if re.fullmatch(r"user_[a-z]{2}", k)})
    info = d.get("info") or {}
    jobs = []
    for lang in langs or [d.get("lang") or ""]:
        sfx = "_" + lang if langs else ""
        out = []
        for p in d.get("products", []):
            rows = []
            for e in p.get("errors", []):
                if not isinstance(e.get("code"), int):
                    continue
                user = clean(e.get("user" + sfx))
                if user and e.get("unsicher"):
                    user += UNSURE.get(lang, UNSURE["en"])
                rows.append((e["code"], sev_text(e.get("severity")), user, hints(e.get("userhints" + sfx)),
                             clean(e.get("service" + sfx)), hints(e.get("servicehints" + sfx))))
            out.append((p["name"], family(p["name"], fid_of.get(p["name"], ())), rows))
        note = info.get("hinweis_" + lang) or info.get("hinweis_en") or ""
        jobs.append((lang, clean(note).replace("\\n", " "), out))
    return jobs


# ------------------------------------------------------------------ Zusammenfassen und schreiben
def build(products):
    # je Familie und Nummer: haeufigster Eintrag (bei Gleichstand der ausfuehrlichere)
    votes = collections.defaultdict(collections.Counter)
    for _, fam, rows in products:
        seen = set()
        for r in rows:
            if (r[0], r) in seen: continue
            seen.add((r[0], r))
            votes[(fam, r[0])][r[1:]] += 1
    best = {k: max(c.items(), key=lambda kv: (kv[1], len("".join(kv[0]))))[0] for k, c in votes.items()}
    lines = {}
    generic = {}
    for fam in GENERIC:
        for (f, code), v in best.items():
            if f == fam and code not in generic:
                generic[code] = v
    for code, v in generic.items():
        lines[str(code)] = v
    for (fam, code), v in best.items():
        if fam in GENERIC and generic.get(code) == v:
            continue   # steht schon ohne Kennbuchstaben da
        lines[f"{fam}{code}"] = v
    def sort_key(k):
        m = re.match(r"([A-Z]*)(\d+)$", k)
        return (m.group(1), int(m.group(2)))
    return [(k, lines[k]) for k in sorted(lines, key=sort_key)]


def write(path, lang, source, lines, note=None):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    today = datetime.date.today().isoformat()
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(f"# SOC Truma-Fehlertexte ({lang}) – erzeugt {today} mit tools/truma_fehlertexte.py aus {source}\n")
        if note:   # freie Sammlung: deren eigener Hinweis statt des Truma-Vermerks
            f.write("# " + note + "\n")
        else:
            f.write("# Texte (c) Truma – nur fuer den eigenen Gebrauch, nicht weitergeben oder veroeffentlichen.\n")
        f.write("# Schluessel|Art|Bedeutung|Was tun|Service|Hinweise fuer den Service   "
                "(504 = alle Combi, D504 = nur Combi D, ...)\n")
        for k, v in lines:
            f.write(k + "|" + "|".join(v) + "\n")
    print(f"  {path}: {len(lines)} Fehler, {os.path.getsize(path) // 1024} KB")


def main():
    ap = argparse.ArgumentParser(description="Truma-Fehlertexte fuer die SD-Karte des Panels erzeugen")
    ap.add_argument("--suite", help="Ordner ProductInfos der Truma Diagnostic Suite")
    ap.add_argument("--db", nargs="*", help="truma_db_<sprache>.json (eine oder mehrere)")
    ap.add_argument("--lang", default="all", help="Sprachen fuer --suite: de,en,… oder all (Vorgabe)")
    ap.add_argument("--out", default=os.path.join(DB_DIR, "sd"), help="Zielordner (Vorgabe tools/truma-db/sd)")
    a = ap.parse_args()

    jobs = []   # (sprache, quelle, produkte, hinweis)
    if a.db is None and not a.suite:
        dbs = sorted(glob.glob(os.path.join(DB_DIR, "truma_db_*.json")))
        if dbs:
            a.db = dbs
        elif os.path.isdir(SUITE_DEFAULT):
            a.suite = SUITE_DEFAULT
        else:
            ap.error("keine Quelle gefunden – --suite ORDNER oder --db DATEI angeben")
    if a.suite:
        langs = LANGS if a.lang == "all" else [x.strip() for x in a.lang.split(",") if x.strip()]
        for lang in langs:
            if not os.path.exists(os.path.join(a.suite, f"ErrorText_{lang}.csv")):
                print(f"  {lang}: keine ErrorText_{lang}.csv – ausgelassen")
                continue
            jobs.append((lang, "Truma Diagnostic Suite", load_suite(a.suite, lang), None))
    for path in a.db or []:
        for lang, note, prods in load_db(path):
            if not lang:
                m = re.search(r"_([a-z]{2})\.json$", path)
                lang = m.group(1) if m else "de"
            jobs.append((lang, os.path.basename(path), prods, note or None))
    if not jobs:
        raise SystemExit("nichts erzeugt")
    for lang, source, prods, note in jobs:
        print(f"{lang}: {len(prods)} Produkte aus {source}")
        write(os.path.join(a.out, f"truma-fehler-{lang}.txt"), lang, source, build(prods), note)
    print("Auf die SD-Karte des Panels in den Ordner panel/ kopieren (z. B. panel/truma-fehler-de.txt).")


if __name__ == "__main__":
    main()
