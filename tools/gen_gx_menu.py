#!/usr/bin/env python3
"""Erzeugt das GX-Einstellungsmenue fuer die Victron-Uebersicht (Waveshare, ui/ui_gxov.cpp) aus Victron GUI v2.

    python tools/gen_gx_menu.py <pfad-zu-gui-v2> [--report]

Liest pages/SettingsPage.qml und alle von dort erreichbaren Seiten unter pages/settings/, nimmt je Punkt Text,
GX-Pfad (MQTT, z. B. settings/0/Settings/SystemSetup/HasDcSystem), Eingabeart, Optionen bzw. Zahlenbereich und die
deutschen Texte aus i18n/venus-gui-v2_de.ts. Es wird KEIN QML-Code uebernommen, nur diese Daten. Ergebnis:
src/gxmenu/gx_menu_data.h (+ Lizenzhinweis src/gxmenu/LICENSE-victron.txt).

Lizenz der Quelle: "Victron Energy OS license v1" (MIT-artig; Hinweis "This code is based on Victron Energy code";
nur fuer Anlagen mit Victron-Geraet). Vom Nutzer angenommen (2026-11-30). Das Modul gibt es nur in der Victron Edition.

Was (noch) nicht mitkommt und gezaehlt wird: Seiten einzelner Geraete (bindPrefix), Knoepfe mit Aktionen
(ListButton), Punkte ohne festen GX-Pfad, Optionen mit nicht aufloesbarem Wert. Sichtbarkeits-Bedingungen der QML
(preferredVisible) werden nicht ausgewertet – das Panel zeigt einen Punkt nur, wenn der GX den Wert liefert.
"""
import json
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, 'src', 'gxmenu')

TYPES = {
    'SettingsListHeader': 'HEAD', 'ListNavigation': 'NAV', 'ListSwitch': 'SWITCH', 'ListSwitchForced': 'SWITCH',
    'ListRadioButtonGroup': 'RADIO', 'ListSpinBox': 'SPIN', 'ListQuantityField': 'SPIN', 'ListText': 'INFO',
    'ListTextField': 'TEXT', 'ListButton': 'BUTTON',
}
# Texte, die Victron (noch) nicht ins Deutsche uebersetzt hat: englischer Ausgangstext -> eigener deutscher Text
DE_FIX = {
    '1 min': '1 min', '10 min': '10 min', '30 min': '30 min',
    'Add IP address manually': 'IP-Adresse von Hand hinzufügen',
    'Add Modbus TCP/UDP device': 'Modbus-TCP/UDP-Gerät hinzufügen',
    'Advanced': 'Erweitert', 'Auto': 'Automatisch', 'Automatic': 'Automatisch', 'BMS control': 'BMS-Steuerung',
    'Boat page': 'Bootsseite', 'Demo mode': 'Demo-Modus', 'Disabled': 'Aus', 'Documentation': 'Dokumentation',
    'Error': 'Fehler', 'Firmware': 'Firmware', 'Firmware %1 (%2)': 'Firmware %1 (%2)', 'General': 'Allgemein',
    'Integrations': 'Integrationen', 'Inverters': 'Wechselrichter', 'Last contact': 'Letzter Kontakt',
    'Local': 'Lokal', 'Manual': 'Manuell', 'Modbus TCP server': 'Modbus-TCP-Server', 'Name': 'Name',
    'Never': 'Nie', 'Node-RED': 'Node-RED', 'Normal': 'Normal', 'Off': 'Aus', 'Preferences': 'Präferenzen',
    'Re-enable custom startup scripts': 'Eigene Startskripte wieder einschalten', 'Settings': 'Einstellungen',
    'Signal K': 'Signal K', 'Start page': 'Startseite', 'Support status': 'Support-Status',
    'Temperature': 'Temperatur', 'VRM': 'VRM',
}

SERVICES = {
    'Services.settings.serviceUid': 'settings/0',
    'Services.system.serviceUid': 'system/0',
    'Services.platform.serviceUid': 'platform/0',
}


# ---------------------------------------------------------------- QML lesen (nur Daten)
def strip_comments_keep_tr(text):
    """Entfernt /* */-Kommentare; //-Kommentare bleiben (dort steht //% "englischer Text")."""
    return re.sub(r'/\*.*?\*/', '', text, flags=re.S)


def match_brace(text, i, open_c='{', close_c='}'):
    """Index der zu text[i] (= open_c) passenden Klammer; Zeichenketten und //-Kommentare werden uebersprungen."""
    depth, n = 0, len(text)
    while i < n:
        c = text[i]
        if c in '"\'':
            q = c
            i += 1
            while i < n and text[i] != q:
                i += 2 if text[i] == '\\' else 1
        elif c == '/' and i + 1 < n and text[i + 1] == '/':
            while i < n and text[i] != '\n':
                i += 1
        elif c == open_c:
            depth += 1
        elif c == close_c:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def top_level(body):
    """Text eines Blocks ohne verschachtelte Unterbloecke (nur die eigenen Eigenschaften)."""
    out, i, n = [], 0, len(body)
    while i < n:
        m = re.compile(r'[A-Z][A-Za-z0-9_.]*\s*\{').search(body, i)
        if not m:
            out.append(body[i:])
            break
        out.append(body[i:m.start()])
        j = match_brace(body, m.end() - 1)
        if j < 0:
            break
        i = j + 1
    return ''.join(out)


def blocks(text):
    """Alle Listen-Bausteine in Dokumentreihenfolge: (Typ, Text des Blocks)."""
    res = []
    for m in re.finditer(r'\b(' + '|'.join(TYPES) + r')\s*\{', text):
        j = match_brace(text, m.end() - 1)
        if j > 0:
            res.append((m.group(1), text[m.end():j]))
    return res


def prop(body, name):
    m = re.search(r'(?m)^\s*' + re.escape(name) + r'\s*:\s*(.+?)\s*$', body)
    return m.group(1) if m else None


def read_ts(path):
    """Uebersetzungsdatei von GUI v2: {id: (englischer Ausgangstext, Uebersetzung oder None)}"""
    out = {}
    if not os.path.isfile(path):
        return out
    for msg in ET.parse(path).getroot().iter('message'):
        mid = msg.get('id')
        t = msg.find('translation')
        s = msg.find('source')
        if not mid:
            continue
        tt = t.text if t is not None and t.text and t.get('type') not in ('unfinished', 'obsolete') else None
        out[mid] = (s.text if s is not None else None, tt)
    return out


class Tr:
    def __init__(self, gui):
        self.de, self.en = {}, {}
        self.ts = {code: read_ts(os.path.join(gui, 'i18n', 'venus-gui-v2_%s.ts' % code)) for code in ('es', 'fr')}
        self.used = {}   # deutscher Text -> id (fuer das Panel-Woerterbuch)
        for mid, (src, tt) in read_ts(os.path.join(gui, 'i18n', 'venus-gui-v2_de.ts')).items():
            if tt:
                self.de[mid] = tt
            if src:
                self.en[mid] = src
        self.common = {}
        cw = open(os.path.join(gui, 'components', 'CommonWords.qml'), encoding='utf-8').read()
        for m in re.finditer(r'property string (\w+):\s*qsTrId\("([^"]+)"\)', cw):
            self.common[m.group(1)] = m.group(2)
        self.missing = 0
        self.missing_list = set()

    def text(self, expr):
        """Anzeigetext aus qsTrId("id"), CommonWords.x oder "Literal"; None = nicht aufloesbar."""
        if not expr:
            return None
        m = re.match(r'qsTrId\("([^"]+)"\)', expr)
        if not m:
            m2 = re.match(r'CommonWords\.(\w+)\s*$', expr)
            if m2 and m2.group(1) in self.common:
                return self.text('qsTrId("%s")' % self.common[m2.group(1)])
            m3 = re.match(r'"([^"]*)"\s*$', expr)
            return m3.group(1) if m3 else None
        mid = m.group(1)
        if mid in self.de:
            self.used.setdefault(self.de[mid], mid)
            return self.de[mid]
        en = self.en.get(mid)
        if en in DE_FIX:   # von Victron nicht uebersetzt: eigener deutscher Text, englisch = Victron-Original
            self.used.setdefault(DE_FIX[en], mid)
            return DE_FIX[en]
        self.missing += 1
        if en:
            self.missing_list.add(en)
        return en

    def translation(self, de_text, code):
        """Uebersetzung eines deutschen Menuetexts fuer das Panel-Woerterbuch (en = englischer Ausgangstext)."""
        mid = self.used.get(de_text)
        if not mid:
            return None
        if code == 'en':
            return self.en.get(mid)
        return self.ts.get(code, {}).get(mid, (None, None))[1]


# ---------------------------------------------------------------- Panel-Woerterbuch (src/i18n/<code>.h)
ENTRY = re.compile(r'^\s*\{\s*"((?:[^"\\]|\\.)*)"\s*,\s*"((?:[^"\\]|\\.)*)"\s*\},?')


def c_esc(s):
    return s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', ' ')


def update_dicts(tr, texts):
    """Traegt fuer jeden deutschen Menuetext die Uebersetzung ein: fehlt der Eintrag -> neu (vor dem Abschnitt
    'nicht mehr im Quelltext gefunden'), ist er leer -> fuellen. Vorhandene Uebersetzungen bleiben unangetastet."""
    res = {}
    for code in ('en', 'es', 'fr'):
        path = os.path.join(ROOT, 'src', 'i18n', code + '.h')
        if not os.path.isfile(path):
            continue
        lines = open(path, encoding='utf-8').read().split('\n')
        have = {}
        for i, line in enumerate(lines):
            m = ENTRY.match(line)
            if m:
                have[m.group(1)] = (i, m.group(2))
        added = filled = 0
        new_lines = []
        for de in texts:
            t = tr.translation(de, code)
            if not t:
                continue
            k, v = c_esc(de), c_esc(t)
            if k in have:
                i, old = have[k]
                if not old:
                    lines[i] = ENTRY.sub('{"%s", "%s"},' % (k, v), lines[i], count=1)
                    filled += 1
            else:
                new_lines.append('{"%s", "%s"},  // src/gxmenu/gx_menu_data.h (GUI v2)' % (k, v))
                have[k] = (-1, v)
                added += 1
        if new_lines:
            at = next((i for i, l in enumerate(lines) if l.startswith('// --- nicht mehr im Quelltext')), None)
            if at is None:
                at = next(i for i, l in enumerate(lines) if l.startswith('// clang-format on'))
            lines[at:at] = new_lines
        if added or filled:
            open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines))
        res[code] = {'neu': added, 'gefuellt': filled}
    return res


def enum_values(gui):
    """VenusOS.<Name> bzw. Theme.<Name> -> Zahl aus src/enums.h und src/theme.h (fortlaufend bzw. mit '= N')."""
    vals = {}
    txt = ''.join(open(os.path.join(gui, 'src', f), encoding='utf-8').read() for f in ('enums.h', 'theme.h')
                  if os.path.isfile(os.path.join(gui, 'src', f)))
    for em in re.finditer(r'enum\s+\w+\s*\{(.*?)\};', txt, flags=re.S):
        cur = -1
        for line in em.group(1).split(','):
            line = re.sub(r'//.*', '', line).strip()
            if not line:
                continue
            m = re.match(r'(\w+)\s*(?:=\s*(-?(?:0x[0-9a-fA-F]+|\d+)))?', line)
            if not m:
                continue
            cur = int(m.group(2), 0) if m.group(2) else cur + 1
            vals[m.group(1)] = cur
    return vals


def resolve_path(expr):
    """dataItem.uid-Ausdruck -> MQTT-Pfad ohne N/<portal>/ (z. B. settings/0/Settings/Gui/DisplayOff)."""
    if not expr:
        return None
    expr = expr.strip()
    for k, v in SERVICES.items():
        m = re.match(re.escape(k) + r'\s*\+\s*"(/[^"]+)"\s*$', expr)
        if m:
            return v + m.group(1)
    m = re.match(r'BackendConnection\.serviceUidForType\("(\w+)"\)\s*\+\s*"(/[^"]+)"\s*$', expr)
    if m:
        return '%s/0%s' % (m.group(1), m.group(2))
    return None


def parse_options(body, tr, enums, stats):
    m = re.search(r'optionModel\s*:\s*\[', body)
    if not m:
        return None
    j = match_brace(body, m.end() - 1, '[', ']')
    seg = body[m.end():j]
    opts = []
    for om in re.finditer(r'\{\s*display\s*:\s*([^,}]+?)\s*,\s*value\s*:\s*([^,}]+?)\s*[,}]', seg):
        label = tr.text(om.group(1).strip())
        v = om.group(2).strip()
        val = None
        if re.match(r'-?\d+$', v):
            val = int(v)
        elif v.startswith('VenusOS.') and v[8:] in enums:
            val = enums[v[8:]]
        elif v.startswith('Theme.') and v[6:] in enums:
            val = enums[v[6:]]
        if label is None or val is None:
            stats['opt_unresolved'] += 1
            continue
        opts.append((label, val))
    return opts


def num(expr, default):
    try:
        return float(expr)
    except (TypeError, ValueError):
        return default


# ---------------------------------------------------------------- Seiten durchlaufen
def page_file(gui, src):
    m = re.search(r'(pages/settings/[\w/]+\.qml)', src or '')
    return os.path.join(gui, m.group(1)) if m else None


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    gui = os.path.abspath(sys.argv[1])
    report = '--report' in sys.argv
    tr = Tr(gui)
    enums = enum_values(gui)
    stats = {k: 0 for k in ('pages', 'items', 'skip_bind', 'skip_nopath', 'skip_button', 'skip_text', 'opt_unresolved',
                            'nav_dead')}
    pages = []          # [(titel, [items])]
    index = {}          # Datei -> Seitennummer

    def add_page(path, title):
        if path in index:
            return index[path]
        idx = len(pages)
        index[path] = idx
        pages.append([title, []])
        text = strip_comments_keep_tr(open(path, encoding='utf-8').read())
        items = []
        for typ, body in blocks(text):
            kind = TYPES[typ]
            own = top_level(body)
            label = tr.text(prop(own, 'text'))
            if kind == 'HEAD':
                if label:
                    items.append({'type': 'HEAD', 'label': label})
                continue
            if kind == 'NAV':
                tgt = page_file(gui, body)
                if not label or not tgt or not os.path.isfile(tgt):
                    stats['nav_dead'] += 1
                    continue
                items.append({'type': 'NAV', 'label': label, 'target': tgt})
                continue
            if kind == 'BUTTON':
                stats['skip_button'] += 1
                continue
            uid = prop(own, 'dataItem.uid')
            if uid and 'bindPrefix' in uid:
                stats['skip_bind'] += 1
                continue
            path_ = resolve_path(uid)
            if not path_ or not label:
                stats['skip_nopath'] += 1
                continue
            it = {'type': kind, 'label': label, 'path': path_}
            if kind == 'RADIO':
                opts = parse_options(own, tr, enums, stats)
                if not opts:
                    stats['skip_nopath'] += 1
                    continue
                it['opts'] = opts
            if kind == 'SPIN':
                it['min'] = num(prop(own, 'from'), 0)
                it['max'] = num(prop(own, 'to'), 100000)
                it['step'] = num(prop(own, 'stepSize'), 1)
                it['dec'] = int(num(prop(own, 'decimals'), 0))
                s = prop(own, 'suffix') or ''
                m = re.match(r'"([^"]*)"', s)
                it['unit'] = m.group(1) if m else ''
            if kind == 'TEXT':
                stats['skip_text'] += 1   # Texteingabe: erst in einer spaeteren Stufe
                continue
            items.append(it)
        pages[idx][1] = items
        # Unterseiten erst nach der eigenen Seite (Reihenfolge stabil)
        for it in items:
            if it['type'] == 'NAV':
                it['page'] = add_page(it['target'], it['label'])
        return idx

    # Startseite: Hauptliste aus SettingsPage.qml
    root_txt = strip_comments_keep_tr(open(os.path.join(gui, 'pages', 'SettingsPage.qml'), encoding='utf-8').read())
    pages.append(['Einstellungen', []])
    index['<root>'] = 0
    root_items = []
    for m in re.finditer(r'MainListNavigation\s*\{', root_txt):
        j = match_brace(root_txt, m.end() - 1)
        body = root_txt[m.end():j]
        label = tr.text(prop(body, 'text'))
        tgt = page_file(gui, prop(body, 'pageSource'))
        if label and tgt and os.path.isfile(tgt) and 'devicelist' not in tgt and '/debug/' not in tgt:
            root_items.append({'type': 'NAV', 'label': label, 'target': tgt})
    pages[0][1] = root_items
    for it in root_items:
        it['page'] = add_page(it['target'], it['label'])

    # leere Seiten und Verweise darauf entfernen (mehrfach, bis nichts mehr wegfaellt)
    changed = True
    while changed:
        changed = False
        for p in pages:
            keep = []
            for it in p[1]:
                if it['type'] == 'NAV' and not any(x['type'] != 'HEAD' for x in pages[it['page']][1]):
                    changed = True
                    continue
                keep.append(it)
            p[1] = keep
    stats['pages'] = sum(1 for p in pages if p[1])
    stats['items'] = sum(len(p[1]) for p in pages)
    stats['tr_missing'] = tr.missing
    kinds = {}
    for p in pages:
        for it in p[1]:
            kinds[it['type']] = kinds.get(it['type'], 0) + 1
    stats['kinds'] = kinds

    try:
        rev = subprocess.check_output(['git', 'rev-parse', '--short', 'HEAD'], cwd=gui).decode().strip()
    except Exception:
        rev = '?'
    write_header(pages, rev)
    lic = os.path.join(gui, 'LICENSE.txt')
    if os.path.isfile(lic):
        os.makedirs(OUT_DIR, exist_ok=True)
        open(os.path.join(OUT_DIR, 'LICENSE-victron.txt'), 'w', encoding='utf-8').write(
            'Die Menuetabelle gx_menu_data.h ist aus victronenergy/gui-v2 (%s) erzeugt.\n'
            'This code is based on Victron Energy code.\n\n' % rev + open(lic, encoding='utf-8').read())
    # Panel-Woerterbuch: alle Menue-, Seiten- und Optionstexte
    texts = []
    for title, its in pages:
        if its:
            texts.append(title)
        for it in its:
            texts.append(it['label'])
            texts.extend(o[0] for o in it.get('opts', []))
    seen = set()
    texts = [t for t in texts if not (t in seen or seen.add(t))]
    if not report:
        stats['woerterbuch'] = update_dicts(tr, texts)
    print(json.dumps(stats, ensure_ascii=False))
    if tr.missing_list:
        print('Ohne deutsche Uebersetzung (DE_FIX ergaenzen): ' + json.dumps(sorted(tr.missing_list), ensure_ascii=False))
    if report:
        for i, (title, items) in enumerate(pages):
            if not items:
                continue
            print('\n[%d] %s' % (i, title))
            for it in items:
                extra = it.get('path', '') or ('-> [%d]' % it['page'] if it['type'] == 'NAV' else '')
                print('   %-6s %s  %s' % (it['type'], it['label'], extra))


def c_str(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', ' ') + '"'


def write_header(pages, rev):
    # Seitennummern neu vergeben (leere Seiten fallen weg)
    live = [i for i, p in enumerate(pages) if p[1] or i == 0]
    remap = {old: new for new, old in enumerate(live)}
    opts, items, out_pages = [], [], []
    for old in live:
        title, its = pages[old]
        first = len(items)
        for it in its:
            o_first, o_n = len(opts), 0
            for label, val in it.get('opts', []):
                opts.append('  {%s, %d},' % (c_str(label), val))
                o_n += 1
            items.append('  {GXM_%s, %d, %d, %d, %d, %s, %s, %g, %g, %g, %s},' % (
                it['type'], it.get('dec', 0), o_n, o_first if o_n else 0, remap.get(it.get('page', -1), -1),
                c_str(it['label']), c_str(it.get('path', '')), it.get('min', 0), it.get('max', 0), it.get('step', 0),
                c_str(it.get('unit', ''))))
        out_pages.append('  {%s, %d, %d},' % (c_str(title), first, len(its)))
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(os.path.join(OUT_DIR, 'gx_menu_data.h'), 'w', encoding='utf-8') as f:
        f.write('// Automatisch erzeugt von tools/gen_gx_menu.py aus victronenergy/gui-v2 (%s) – nicht bearbeiten.\n' % rev)
        f.write('// This code is based on Victron Energy code. Lizenz: Victron Energy OS license v1 (LICENSE-victron.txt).\n')
        f.write('// Nur Daten (Texte, GX-Pfade, Optionen), kein QML-Code. Nur fuer Anlagen mit Victron-Geraet.\n')
        f.write('#pragma once\n#include <stdint.h>\n\n')
        f.write('enum GxmType : uint8_t { GXM_HEAD, GXM_NAV, GXM_SWITCH, GXM_RADIO, GXM_SPIN, GXM_INFO };\n')
        f.write('struct GxmOpt { const char *label; int32_t value; };\n')
        f.write('struct GxmItem {\n  GxmType type;\n  uint8_t dec;        // Nachkommastellen (Zahl)\n'
                '  uint8_t opt_n;      // Auswahl: Anzahl Optionen ab GXM_OPTS[opt]\n  uint16_t opt;\n'
                '  int16_t page;       // Unterseite (GXM_NAV), sonst -1\n  const char *label;\n'
                '  const char *path;   // MQTT ohne N/<Portal-ID>/, z. B. settings/0/Settings/Gui/DisplayOff\n'
                '  float min, max, step;\n  const char *unit;\n};\n')
        f.write('struct GxmPage { const char *title; uint16_t first, count; };\n\n')
        f.write('static const GxmOpt GXM_OPTS[] = {\n%s\n  {nullptr, 0}};\n\n' % '\n'.join(opts))
        f.write('static const GxmItem GXM_ITEMS[] = {\n%s\n};\n\n' % '\n'.join(items))
        f.write('static const GxmPage GXM_PAGES[] = {\n%s\n};\n' % '\n'.join(out_pages))
        f.write('static const int GXM_PAGE_COUNT = %d;\n' % len(out_pages))


if __name__ == '__main__':
    main()
