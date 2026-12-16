#!/usr/bin/env python3
# Erzeugt simulator/index.html (GitHub Pages: https://cyclemat.github.io/simple-open-camper/simulator/) aus dem
# Web-Editor (web/editor.html) und tools/simulator.js: der Editor im Demo-Modus mit Beispieldaten auf allen Seiten
# (Victron, Heizung, Wasserwaage, Wetter, Grundriss, E-Block, Alarmanlage), die sich bewegen. Nichts wird gespeichert.
# Aufruf: python tools/make_simulator.py   (nach Aenderungen am Editor neu erzeugen)
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = open(os.path.join(ROOT, 'web', 'editor.html'), encoding='utf-8').read()
sim = open(os.path.join(ROOT, 'tools', 'simulator.js'), encoding='utf-8').read()
ver = re.search(r'#define SOC_VERSION "([^"]+)"', open(os.path.join(ROOT, 'src', 'soc_version.h'), encoding='utf-8').read()).group(1)


def rep(s, a, b):
    n = s.count(a)
    if n != 1:
        raise SystemExit(f'Stelle {n}x statt 1x gefunden: {a[:70]!r}')
    return s.replace(a, b)


# Nach loadDemo() die Simulator-Daten einsetzen
src = rep(src, '  if (S.demo) loadDemo();\n', '  if (S.demo) { loadDemo(); SIM_setup(); }\n')
# Heizung bedienen
src = rep(src, "const heatPost = data => S.demo ? Promise.resolve(toast(T('Demo: kein Bedienteil verbunden.')))",
          "const heatPost = data => S.demo ? Promise.resolve(SIM_heat(data))")
# Umschalten Live <-> Editor ohne Panel-Adressen ('/', '/live' gibt es auf GitHub Pages nicht)
src = rep(src, "lb.href = LIVE ? '/' : '/live';", "lb.href = (LIVE ? '?editor' : '?live') + (LANG !== 'de' ? '&lang=' + LANG : '');")
# Statuszeile
src = rep(src, '<span class="demo-banner">Demo</span><span>Kein Panel erreichbar – Änderungen werden nicht gespeichert.</span>',
          '<span class="demo-banner">Simulator</span><span>Beispieldaten – nichts wird gespeichert.</span>')
src = rep(src, '<title>', '<meta name="robots" content="noindex">\n<title>')
css = '''<style>
#simbar{position:fixed;left:50%;bottom:10px;transform:translateX(-50%);z-index:9999;display:flex;gap:14px;align-items:center;
  padding:8px 16px;border-radius:999px;background:rgba(11,13,16,.92);border:1px solid #2B3138;color:#9AA4AF;font:13px/1.3 Inter,system-ui,sans-serif;
  box-shadow:0 6px 24px rgba(0,0,0,.45);white-space:nowrap;max-width:calc(100vw - 20px);overflow-x:auto}
#simbar b{color:#F3A43B;font-weight:600}#simbar a{color:#3C8DFF;text-decoration:none}#simbar a:hover{text-decoration:underline}
#simbar.top{bottom:auto;top:6px;padding:5px 14px;font-size:12px}
#simbar:not(.top){left:auto;right:12px;transform:none}
@media (max-width:700px){#simbar span{display:none}}
</style>
'''
src = rep(src, '</head>', css + '</head>')
first = src.index('<script>')
src = src[:first] + '<script>\nconst SIM_VERSION = ' + repr(ver + ' (Simulator)').replace("'", '"') + ';\n' + sim + '\n</script>\n' + src[first:]

out = os.path.join(ROOT, 'simulator', 'index.html')
os.makedirs(os.path.dirname(out), exist_ok=True)
open(out, 'w', encoding='utf-8', newline='\n').write(src)
print(out, len(src) // 1024, 'KB')
