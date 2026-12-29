#!/usr/bin/env python3
"""Erzeugt die Anschluss- und Uebersichtsbilder fuers Wiki (docs/bilder/*.svg), Stil wie die LIN-Bilder.

  python tools/make_wiki_bilder.py

Bilder: sat_wasserwaage.svg (MPU-6050), sat_ds18b20.svg (Temperaturfuehler), sat_tanksonden.svg,
sat_ein_ausgaenge.svg (Relais, Taster, Analog), menue_weboberflaeche.svg (Aufbau der Weboberflaeche),
eblock_nordelettronica.svg (E-Block Nordelettronica am RS485), sat_luefter_4pol/3pol/2pol.svg und
sat_luefter_kuehlschrank.svg (Luefter), canfd_mcp2518fd.svg (CAN FD am ESP32),
cibus_lin_anschluss.svg (CI-BUS und LIN-Heizung gleichzeitig),
cbe_ds300_anschluss.svg (CBE DS-300 an Stecker 17 / J9, eigene Zeichnung),
can_bruecke_anschluss.svg (CAN-Bruecke: P4 mit zwei Transceivern zwischen zwei Geraeten).
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'docs', 'bilder')

BG, CARD, LINE, TX, TX2, TX3 = '#0F1215', '#181D22', '#272E36', '#E9EDF1', '#8D97A2', '#5E6873'
AMBER, BLUE, RED, GREEN, PCB = '#F3A43B', '#3C8DFF', '#FF6A5C', '#5BD38A', '#1F3A2E'
V33, GND, SDA, SCL = RED, '#B8C0C8', BLUE, AMBER


class Svg:
    def __init__(self, w, h, title):
        self.o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" '
                  'font-family="Inter, Segoe UI, Arial, sans-serif">',
                  f'<rect width="{w}" height="{h}" rx="18" fill="{BG}"/>']
        self.t(24, 38, title, 19, TX, 700)

    def t(self, x, y, s, size=13.5, fill=TX, weight=None, anchor='start'):
        w = f' font-weight="{weight}"' if weight else ''
        s = s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')
        self.o.append(f'<text x="{x}" y="{y}" fill="{fill}" font-size="{size}"{w} text-anchor="{anchor}">{s}</text>')

    def r(self, x, y, w, h, fill=CARD, stroke=LINE, rx=14, sw=2, dash=None):
        d = f' stroke-dasharray="{dash}"' if dash else ''
        self.o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" '
                      f'stroke-width="{sw}"{d}/>')

    def path(self, d, stroke, sw=3.5, dash=None):
        da = f' stroke-dasharray="{dash}"' if dash else ''
        self.o.append(f'<path d="{d}" fill="none" stroke="{stroke}" stroke-width="{sw}" stroke-linecap="round" '
                      f'stroke-linejoin="round"{da}/>')

    def dot(self, x, y, c, r=5):
        self.o.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>')

    def pin(self, x, y, label, c, side='r', size=13):
        """Anschlusspunkt einer Platine; side = Seite, auf der das Kabel abgeht."""
        self.o.append(f'<rect x="{x - 7}" y="{y - 7}" width="14" height="14" rx="3" fill="#C9A43A" stroke="#7A6420"/>')
        if side == 'r':
            self.t(x - 14, y + 5, label, size, c, 700, 'end')
        else:
            self.t(x + 14, y + 5, label, size, c, 700)

    def board(self, x, y, w, h, name, sub=None, fill=PCB):
        self.r(x, y, w, h, fill=fill, stroke='#3E6B57', rx=10)
        self.t(x + w / 2, y + 26, name, 14, TX, 700, 'middle')
        if sub:
            self.t(x + w / 2, y + 44, sub, 11.5, TX2, anchor='middle')

    def save(self, name):
        self.o.append('</svg>')
        p = os.path.join(OUT, name)
        with open(p, 'w', encoding='utf-8', newline='\n') as f:
            f.write('\n'.join(self.o) + '\n')
        print('geschrieben:', p)


def legend(s, x, y, items):
    for i, (c, txt) in enumerate(items):
        s.path(f'M{x} {y + i * 22} h26', c, 4)
        s.t(x + 36, y + i * 22 + 5, txt, 12.5, TX)


# ------------------------------------------------------------------------------------------------- Wasserwaage
def wasserwaage():
    s = Svg(1000, 600, 'Wasserwaage: MPU-6050 am Satelliten · spirit level: MPU-6050 on a satellite')
    # ESP32-C3 Super Mini
    s.board(70, 80, 230, 250, 'ESP32-C3 Super Mini', 'Satellit · satellite-c3')
    ep = {'3V3': 150, 'GND': 190, 'GPIO 8': 230, 'GPIO 9': 270}
    for k, y in ep.items():
        s.pin(285, y, k, TX, 'r')
    s.r(150, 300, 70, 22, fill='#2A3038', stroke='#46505B', rx=5)
    s.t(185, 316, 'USB-C', 11, TX2, anchor='middle')
    # GY-521
    s.board(620, 80, 230, 330, 'MPU-6050 (GY-521)', 'Lagesensor · tilt sensor')
    gp = {'VCC': 150, 'GND': 190, 'SCL': 230, 'SDA': 270, 'XDA': 310, 'XCL': 340, 'AD0': 370, 'INT': 400}
    for k, y in gp.items():
        if y > 395:
            continue
        s.pin(635, y, k, TX if k in ('VCC', 'GND', 'SCL', 'SDA', 'AD0') else TX3, 'l')
    s.t(705, 398, 'XDA, XCL, INT: frei lassen', 11.5, TX3)
    # Kabel
    s.path('M292 150 H460 V150 H628', V33)
    s.path('M292 190 H440 V190 H628', GND)
    s.path('M292 230 H420 V270 H628', SDA)   # GPIO 8 -> SDA
    s.path('M292 270 H400 V230 H628', SCL)   # GPIO 9 -> SCL
    s.path('M628 370 H560 V190', GND, 2.5, '6 5')
    s.dot(560, 190, GND)
    s.t(300, 384, 'AD0 offen oder an GND = Adresse 0x68', 12, TX2)
    s.t(300, 402, 'AD0 an 3,3 V = 0x69 (im Web-IF wählen)', 12, TX2)
    legend(s, 360, 92, [(V33, '3,3 V'), (GND, 'GND / Masse')])
    s.t(305, 222, 'SDA', 12, SDA, 700)
    s.t(305, 292, 'SCL', 12, SCL, 700)
    # Tabelle I2C je Chip
    s.r(24, 440, 470, 140)
    s.t(44, 466, 'I²C-Pins je Satellit (Standard) · default I²C pins', 14, TX, 700)
    rows = [('ESP32 (WROOM)', '21', '22'), ('ESP32-C3', '8', '9'), ('ESP32-C3 mit OLED', '5', '6'),
            ('ESP32-S3', '8', '9'), ('ESP32-C6', '23', '22')]
    s.t(250, 486, 'SDA', 12, SDA, 700)
    s.t(320, 486, 'SCL', 12, SCL, 700)
    for i, (n, a, b) in enumerate(rows):
        y = 504 + i * 16
        s.t(44, y, n, 12, TX)
        s.t(250, y, a, 12, TX)
        s.t(320, y, b, 12, TX)
    s.r(510, 440, 466, 140)
    s.t(530, 466, 'Einbau und Einrichten · mounting', 14, TX, 700)
    s.t(530, 490, 'Wo der Sensor sitzt, ist egal – nur fest und starr.', 12.5, TX)
    s.t(530, 510, 'Im Satelliten: MPU-6050 einschalten, Pins wählen.', 12.5, TX)
    s.t(530, 530, 'Im Panel-Editor: Einstellungen → Wasserwaage,', 12.5, TX)
    s.t(530, 548, 'Nullpunkt setzen, Einbaulage per Assistent.', 12.5, TX)
    s.t(530, 568, 'any position works – zero point + wizard in the editor', 11.5, TX2)
    s.save('sat_wasserwaage.svg')


# ------------------------------------------------------------------------------------------------- DS18B20
def ds18b20():
    s = Svg(1000, 520, 'Temperaturfühler DS18B20 (1-Wire) · temperature probes')
    s.board(60, 80, 220, 220, 'Satellit', 'ESP32 / C3 / S3 / C6')
    for k, y in {'3V3': 150, 'GND': 200, 'GPIO x': 250}.items():
        s.pin(265, y, k, TX, 'r')
    # Bus-Leitungen
    s.path('M272 150 H900', V33)
    s.path('M272 200 H900', GND)
    s.path('M272 250 H900', GREEN)
    # Widerstand zwischen 3V3 und Daten
    s.path('M360 150 V178', V33, 2.5)
    s.r(348, 178, 24, 44, fill='#3A2F22', stroke=AMBER, rx=4, sw=2)
    s.path('M360 222 V250', GREEN, 2.5)
    s.dot(360, 150, V33)
    s.dot(360, 250, GREEN)
    s.t(384, 180, '4,7 kΩ', 13, AMBER, 700)
    s.t(384, 230, 'zwischen 3,3 V und Daten', 11.5, TX2)
    # drei Fuehler
    for i, x in enumerate((520, 680, 840)):
        for y, c in ((150, V33), (200, GND), (250, GREEN)):
            s.dot(x - 30 + (y - 150) * 0.3, y, c)
        s.path(f'M{x - 30} 150 V300', V33, 2.5)
        s.path(f'M{x - 15} 200 V300', GND, 2.5)
        s.path(f'M{x} 250 V300', GREEN, 2.5)
        s.r(x - 44, 300, 60, 70, fill='#2A3038', stroke='#46505B', rx=8)
        s.t(x - 14, 340, f'#{i + 1}', 14, TX, 700, 'middle')
        s.r(x - 26, 370, 24, 50, fill='#8D97A2', stroke='#5E6873', rx=10, sw=1)
    s.t(620, 450, 'bis zu 8 Fühler an einem GPIO · up to 8 probes on one pin', 12.5, TX)
    legend(s, 40, 340, [(V33, '3,3 V (rot)'), (GND, 'GND (schwarz)'), (GREEN, 'Daten DQ (gelb)')])
    s.r(24, 420, 560, 80)
    s.t(44, 446, 'Im Web-IF des Satelliten: GPIO wählen, „Fühler suchen“,', 12.5, TX)
    s.t(44, 466, 'je Fühler Name und Korrektur. Ohne 4,7 kΩ findet er keinen Fühler.', 12.5, TX)
    s.t(44, 486, 'pick the GPIO, press search; the 4.7 kΩ pull-up is required', 11.5, TX2)
    s.save('sat_ds18b20.svg')


# ------------------------------------------------------------------------------------------------- Tanksonden
def tanksonden():
    s = Svg(1000, 610, 'Tanksonden am Satelliten · tank probes')
    # Tank
    tx, ty, tw, th = 520, 140, 420, 330
    s.r(tx, ty, tw, th, fill='#141A20', stroke='#46505B', rx=18)
    s.o.append(f'<rect x="{tx + 3}" y="{ty + th - 150}" width="{tw - 6}" height="147" rx="15" fill="{BLUE}" '
               'fill-opacity="0.25"/>')
    s.t(tx + tw - 16, ty + th - 14, 'Wasser · water', 12, BLUE, anchor='end')
    stufen = [100, 80, 60, 40, 20]
    xs = [tx + 70 + i * 62 for i in range(6)]
    # Masse-Stange (ganz unten)
    s.r(xs[0] - 5, ty - 30, 10, th + 18, fill='#8D97A2', stroke='#5E6873', rx=3, sw=1)
    s.t(xs[0], ty + th + 30, 'Masse', 12, GND, 700, 'middle')
    for i, p in enumerate(stufen):
        x = xs[i + 1]
        bottom = ty + th - (th - 20) * p / 100
        s.r(x - 5, ty - 30, 10, bottom - ty + 30, fill='#C9D1D9', stroke='#8D97A2', rx=3, sw=1)
        s.t(x, bottom + 20, f'{p} %', 12, TX, 700, 'middle')
    # Satellit
    s.board(40, 140, 230, 300, 'Satellit', 'je Sonde ein GPIO')
    names = ['GND', 'GPIO a (100 %)', 'GPIO b (80 %)', 'GPIO c (60 %)', 'GPIO d (40 %)', 'GPIO e (20 %)']
    for i, n in enumerate(names):
        y = 200 + i * 40
        s.pin(255, y, n, GND if i == 0 else TX, 'r', 12.5)
        x = xs[i]
        s.path(f'M262 {y} H{360 + i * 12} V{78 + i * 6} H{x} V{ty - 30}', GND if i == 0 else AMBER, 2.5)
    s.r(24, 490, 470, 100)
    s.t(44, 516, 'So misst er · how it works', 14, TX, 700)
    s.t(44, 538, 'Steht Wasser an einer Sonde, leitet es zur Masse-Stange.', 12.5, TX)
    s.t(44, 556, 'Angezeigt wird die höchste nasse Stufe. Pull-ups intern.', 12.5, TX)
    s.t(44, 576, 'Strom nur beim Messen (alle 60 s) – gegen Korrosion.', 12.5, TX)
    s.r(510, 490, 466, 100)
    s.t(530, 516, 'Varianten · options', 14, TX, 700)
    s.t(530, 538, 'Masse-Stange an GND oder an einen eigenen GPIO.', 12.5, TX)
    s.t(530, 556, 'Module mit Transistor: „Kontakt = High“ wählen.', 12.5, TX)
    s.t(530, 576, 'Oder alle Sonden über Widerstände an einen Analog-Pin.', 12.5, TX)
    s.save('sat_tanksonden.svg')


# ------------------------------------------------------------------------------------------------- Ein-/Ausgaenge
def ein_ausgaenge():
    s = Svg(1000, 560, 'Relais, Taster und Analog am Satelliten · relays, inputs and analog')
    # Relais
    s.r(24, 60, 310, 380)
    s.t(44, 88, 'Schalter (Relais)', 15, TX, 700)
    s.t(44, 108, 'switch output', 12, TX2)
    s.board(44, 130, 110, 150, 'Satellit')
    for k, y, c in (('GPIO', 190, AMBER), ('GND', 230, GND)):
        s.pin(140, y, k, TX, 'r', 12)
    s.board(214, 130, 100, 190, 'Relais', '5 V-Modul', fill='#1D2A3F')
    for k, y in (('IN', 190), ('GND', 230), ('VCC', 270)):
        s.pin(228, y, k, TX, 'l', 12)
    s.path('M147 190 H221', AMBER)
    s.path('M147 230 H221', GND)
    s.path('M221 270 H190 V330', V33)
    s.t(190, 350, '5 V', 13, V33, 700, 'middle')
    s.t(44, 384, 'bis 8 Ausgänge (16 mit Relaisplatine)', 12, TX)
    s.t(44, 402, 'aktiv Low wählbar, Zustand nach Start:', 12, TX)
    s.t(44, 420, 'aus / an / wie zuletzt', 12, TX)
    # Taster
    s.r(346, 60, 310, 380)
    s.t(366, 88, 'Eingang (Kontakt/Taster)', 15, TX, 700)
    s.t(366, 108, 'input', 12, TX2)
    s.board(366, 130, 110, 150, 'Satellit')
    for k, y, c in (('GPIO', 190, GREEN), ('GND', 250, GND)):
        s.pin(462, y, k, TX, 'r', 12)
    s.path('M469 190 H560 V205', GREEN)
    s.path('M469 250 H560 V235', GND)
    s.path('M560 205 L585 228', TX, 3)
    s.dot(560, 205, GREEN, 4)
    s.dot(560, 235, GND, 4)
    s.t(596, 226, 'Kontakt', 12, TX)
    s.t(366, 384, 'bis 8 Eingänge, Pull-up intern,', 12, TX)
    s.t(366, 402, 'Umkehren wählbar (Öffner/Schließer).', 12, TX)
    s.t(366, 420, 'Kein Widerstand nötig.', 12, TX)
    # Analog
    s.r(668, 60, 308, 380)
    s.t(688, 88, 'Analog (z. B. Spannung)', 15, TX, 700)
    s.t(688, 108, 'analog input', 12, TX2)
    s.board(688, 130, 110, 150, 'Satellit')
    for k, y in (('ADC', 190), ('GND', 250)):
        s.pin(784, y, k, TX, 'r', 12)
    s.path('M791 190 H880', BLUE)
    s.path('M791 250 H880', GND)
    s.r(868, 120, 24, 50, fill='#3A2F22', stroke=AMBER, rx=4, sw=2)
    s.r(868, 210, 24, 50, fill='#3A2F22', stroke=AMBER, rx=4, sw=2)
    s.path('M880 170 V210', BLUE, 2.5)
    s.dot(880, 190, BLUE)
    s.path('M880 120 V100', RED, 2.5)
    s.t(900, 106, '+12 V', 12, RED, 700)
    s.t(900, 150, 'R1', 12, AMBER, 700)
    s.t(900, 240, 'R2', 12, AMBER, 700)
    s.t(688, 330, 'Spannungsteiler', 12, TX, 700)
    s.t(688, 350, 'z. B. R1 47 kΩ, R2 10 kΩ: 15 V → 2,6 V', 12, TX2)
    s.t(688, 384, 'Am Pin höchstens 3,3 V!', 12, RED, 700)
    s.t(688, 402, 'Im Web-IF zwei Punkte eintragen', 12, TX)
    s.t(688, 420, '(mV → Wert), bis 4 Eingänge (ADC1).', 12, TX)
    s.r(24, 456, 952, 84, stroke=RED, dash='7 5')
    s.t(44, 482, 'Vorsicht · caution', 14, RED, 700)
    s.t(44, 504, 'GPIOs vertragen nur 3,3 V. 12 V nie direkt an einen Pin – Relais-Modul, Optokoppler oder Spannungsteiler nehmen.', 12.5, TX)
    s.t(44, 524, 'Das Web-IF des Satelliten zeigt je Pin, was er kann, und warnt bei Startpins und doppelter Belegung.', 12.5, TX)
    s.save('sat_ein_ausgaenge.svg')


# ------------------------------------------------------------------------------------------------- Menue
def menue():
    s = Svg(1000, 640, 'Weboberfläche des Panels – Aufbau · web interface layout')
    # Kopfleiste
    s.r(24, 60, 952, 52, fill='#1D2127', stroke=LINE, rx=12)
    s.t(48, 92, 'Simple Open Camper', 14, TX, 700)
    s.t(220, 92, '● verbunden', 12, GREEN)
    knoepfe = [('Rückgängig', '#262D35', TX), ('Einstellungen', '#262D35', TX), ('Regeln', '#262D35', TX),
               ('Speichern', AMBER, '#1E1206')]
    x = 976 - 16
    for name, f, c in reversed(knoepfe):
        w = 26 + len(name) * 7.6
        x -= w
        s.r(x, 72, w, 30, fill=f, stroke=f, rx=15)
        s.t(x + w / 2, 92, name, 12.5, c, 700, 'middle')
        x -= 10
    # Spalten
    s.r(24, 124, 220, 300)
    s.t(44, 150, '① Geräte', 14, TX, 700)
    for i, n in enumerate(['Licht Wohnraum', 'Gasflasche links', 'Bordbatterie', 'Heizung', 'Frischwasser', '…']):
        s.r(40, 166 + i * 38, 188, 30, fill='#20262D', stroke=LINE, rx=8, sw=1)
        s.t(54, 186 + i * 38, n, 12, TX2 if n == '…' else TX)
    s.r(256, 124, 488, 300)
    s.t(276, 150, '② Panel (Vorschau)', 14, TX, 700)
    s.r(276, 166, 448, 220, fill='#0B0D10', stroke='#46505B', rx=10)
    kach = [(290, 200, 100, 70, AMBER), (400, 200, 100, 70, '#181D22'), (510, 200, 200, 70, '#181D22'),
            (290, 280, 100, 92, '#181D22'), (400, 280, 100, 92, BLUE), (510, 280, 200, 92, '#181D22')]
    for kx, ky, kw, kh, kf in kach:
        s.r(kx, ky, kw, kh, fill=kf, stroke='#272E36', rx=10, sw=1)
    s.r(276, 166, 448, 24, fill='#11151A', stroke='#11151A', rx=8, sw=0)
    s.t(290, 183, 'Seite 1   Seite 2   +', 11.5, TX2)
    s.t(500, 408, 'Raster · Größe ziehen · langes Drücken = Regler', 11.5, TX2, anchor='middle')
    s.r(756, 124, 220, 300)
    s.t(776, 150, '③ Eigenschaften', 14, TX, 700)
    for i, n in enumerate(['Name', 'Symbol', 'Größe', 'Farbe / Anzeige', 'Verschieben', 'Entfernen']):
        s.t(776, 184 + i * 34, n, 12.5, RED if n == 'Entfernen' else TX)
        s.path(f'M776 {192 + i * 34} H956', LINE, 1)
    # Einstellungen
    s.r(24, 436, 952, 184)
    s.t(44, 462, '④ Einstellungen – Reiter wie im Menü des Panels (je nach Panel und Firmware)', 14, TX, 700)
    reiter = ['Netzwerk', 'MQTT', 'Anzeige', 'Geräte', 'Gas/Heizung', 'Victron', 'Votronic', 'RS485', 'Akkus (BMS)',
              'Power Stations', 'Sensoren', 'Kühlbox', 'Fahrzeug', 'Wasserwaage', 'Ton & Musik', 'Shelly (BT)',
              'Zigbee', 'Sicherung', 'Info']
    x, y = 44, 478
    for n in reiter:
        w = 22 + len(n) * 7.4
        if x + w > 956:
            x, y = 44, y + 40
        s.r(x, y, w, 30, fill='#20262D', stroke=LINE, rx=15, sw=1)
        s.t(x + w / 2, y + 20, n, 12.5, TX, 600, 'middle')
        x += w + 10
    s.t(44, 606, 'Am Handy: Leiste unten mit Geräte · Panel · Einstellungen · Regeln.', 12, TX2)
    s.save('menue_weboberflaeche.svg')


# ------------------------------------------------------------------------------------------------- Nordelettronica
def nordelettronica():
    s = Svg(1000, 650, 'E-Block Nordelettronica NE185 / NE355 am RS485 · wiring')
    YEL, BROWN, WHITE = '#E8D44D', '#A0643C', '#E9EDF1'
    # Panel
    s.board(40, 90, 220, 230, 'Panel', 'UART · P4: Buchse UART1')
    for k, y in (('TX (P4: 47)', 160), ('RX (P4: 48)', 200), ('3V3', 240), ('GND', 280)):
        s.pin(245, y, k, TX, 'r', 12.5)
    # Wandler
    s.board(370, 90, 210, 230, 'TTL-RS485-Wandler', 'automatische Richtung · auto direction', fill='#1D2A3F')
    for k, y in (('DI / TXD', 160), ('RO / RXD', 200), ('VCC', 240), ('GND', 280)):
        s.pin(385, y, k, TX, 'l', 12.5)
    for k, y, c in (('A', 180, YEL), ('B', 220, GREEN), ('GND', 260, GND)):
        s.pin(565, y, k, c, 'r', 13)
    s.path('M252 160 H378', AMBER)
    s.path('M252 200 H378', BLUE)
    s.path('M252 240 H378', V33)
    s.path('M252 280 H378', GND)
    # Abzweig an der 4-poligen Leitung Elektroblock <-> Bedienteil
    s.r(730, 120, 130, 250, fill='#2A3038', stroke='#46505B', rx=10)
    s.t(795, 146, 'Abzweig · tap', 14, TX, 700, 'middle')
    s.t(795, 164, '4-polige Leitung', 11.5, TX2, anchor='middle')
    rows = (('3 gelb · A', 180, YEL), ('2 grün · B', 220, GREEN), ('4 weiß · GND', 260, WHITE),
            ('1 braun · +12 V', 320, BROWN))
    for k, y, c in rows:
        s.pin(745, y, k, c, 'l', 12)
    s.path('M572 180 H738', YEL)
    s.path('M572 220 H738', GREEN)
    s.path('M572 260 H738', GND)
    # +12 V: nicht anschliessen
    s.path('M700 310 L720 330 M720 310 L700 330', RED, 3.5)
    s.t(690, 318, 'nicht anschließen!', 12, RED, 700, 'end')
    s.t(690, 334, 'do not connect', 11, RED, anchor='end')
    # Leitung weiter zu Elektroblock und Bedienteil
    s.r(895, 70, 90, 90, fill='#2A3038', stroke='#46505B', rx=10)
    s.t(940, 104, 'NE185', 14, TX, 700, 'middle')
    s.t(940, 122, 'NE355', 12, TX2, anchor='middle')
    s.t(940, 142, 'Elektroblock', 11, TX2, anchor='middle')
    s.r(895, 330, 90, 90, fill='#2A3038', stroke='#46505B', rx=10)
    s.t(940, 364, 'NE187', 14, TX, 700, 'middle')
    s.t(940, 382, 'NE334 / 274', 11.5, TX2, anchor='middle')
    s.t(940, 402, 'Bedienteil', 11, TX2, anchor='middle')
    s.path('M860 200 H878 V115 H895', '#5E6873', 9)
    s.path('M860 290 H878 V375 H895', '#5E6873', 9)
    # Vorspannung ohne Bedienteil
    s.r(300, 350, 360, 118, stroke=AMBER, dash='7 5')
    s.t(318, 376, 'Nur ohne Bedienteil NE187 · panel removed', 13.5, AMBER, 700)
    s.t(318, 400, 'A über 680 Ω an +5 V, B über 680 Ω an GND', 12.5, TX)
    s.t(318, 420, '(sitzt sonst im Bedienteil – bias resistors)', 11.5, TX2)
    s.t(318, 444, 'Im Editor „Schalten erlauben“ einschalten –', 12.5, TX)
    s.t(318, 460, 'dann fragt das Panel den Block selbst ab.', 12.5, TX)
    legend(s, 44, 350, [(V33, '3,3 V'), (GND, 'GND / Masse'), (AMBER, 'TX → Wandler'), (BLUE, 'RX ← Wandler'),
                        (YEL, 'A (gelb)'), (GREEN, 'B (grün)')])
    # Hinweise
    s.r(24, 492, 470, 140)
    s.t(44, 518, 'Prüfen · check', 14, TX, 700)
    s.t(44, 542, 'Vorher messen: Pin 1 ↔ 4 ≈ 12 V (Bedienteil an).', 12.5, TX)
    s.t(44, 562, 'Keine Daten? A und B tauschen.', 12.5, TX)
    s.t(44, 582, 'Keinen 120-Ω-Widerstand einsetzen (ist schon drin).', 12.5, TX)
    s.t(44, 606, 'Aderfarben können abweichen – nach Pin gehen.', 11.5, TX2)
    s.r(510, 492, 466, 140)
    s.t(530, 518, 'Einrichten · setup', 14, TX, 700)
    s.t(530, 542, 'Editor → Einstellungen → RS485 / CAN:', 12.5, TX)
    s.t(530, 562, 'Modus „Nordelettronica“, 38400 Baud, RX/TX-Pins.', 12.5, TX)
    s.t(530, 582, 'Werte in der Geräteliste unter „RS485“ und auf', 12.5, TX)
    s.t(530, 602, 'der ganzen Seite „E-Block“.', 12.5, TX)
    s.t(530, 622, 'Wandler mit DE/RE: zusätzlich ein Richtungs-Pin.', 11.5, TX2)
    s.save('eblock_nordelettronica.svg')


# ------------------------------------------------------------------------------------------------- Luefter
V12, TACH, PWMC = '#E8C547', GREEN, BLUE


def res_v(s, x, y1, y2, label=None, lx=None):
    """Widerstand senkrecht zwischen y1 und y2 (Leitung bis an die Enden)."""
    m = (y1 + y2) / 2
    s.r(x - 11, m - 20, 22, 40, fill='#3A2F22', stroke=AMBER, rx=4, sw=2)
    if label:
        s.t(lx if lx is not None else x + 18, m + 5, label, 12.5, AMBER, 700)


def res_h(s, x1, x2, y, label=None):
    m = (x1 + x2) / 2
    s.r(m - 22, y - 10, 44, 20, fill='#3A2F22', stroke=AMBER, rx=4, sw=2)
    if label:
        s.t(m, y - 16, label, 12.5, AMBER, 700, 'middle')


def fan_icon(s, cx, cy, r=52):
    s.o.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="#20262D" stroke="#46505B" stroke-width="2"/>')
    for a in range(0, 360, 72):
        s.o.append(f'<ellipse cx="{cx}" cy="{cy - r * 0.48}" rx="{r * 0.2}" ry="{r * 0.42}" fill="#46505B" '
                   f'transform="rotate({a + 18} {cx} {cy})"/>')
    s.o.append(f'<circle cx="{cx}" cy="{cy}" r="{r * 0.2}" fill="#2A3038" stroke="#5E6873" stroke-width="1.5"/>')


def mosfet(s, x, y):
    """MOSFET-Kasten 80 x 100 ab (x, y): D oben Mitte, S unten Mitte, G links Mitte."""
    s.r(x, y, 80, 100, fill='#1D2A3F', stroke=BLUE, rx=8)
    s.t(x + 40, y + 42, 'MOSFET', 12.5, TX, 700, 'middle')
    s.t(x + 40, y + 59, 'Logic-Level', 11, TX2, anchor='middle')
    s.t(x + 40, y + 75, 'IRLZ44N', 11, TX2, anchor='middle')
    s.t(x + 48, y + 16, 'D', 11, TX2, 700)
    s.t(x + 48, y + 94, 'S', 11, TX2, 700)
    s.t(x - 8, y + 42, 'G', 11, TX2, 700, 'end')


def diode_up(s, x, y_top, y_bot):
    """Freilaufdiode senkrecht, Kathode (Strich) oben."""
    m = (y_top + y_bot) / 2
    s.path(f'M{x} {y_top} V{m - 9}', V12, 2.5)
    s.path(f'M{x} {m + 9} V{y_bot}', GND, 2.5)
    s.o.append(f'<polygon points="{x - 9},{m + 9} {x + 9},{m + 9} {x},{m - 7}" fill="{TX}"/>')
    s.path(f'M{x - 10} {m - 9} H{x + 10}', TX, 3)


def arrow(s, x1, y1, x2, y2, c=TX2, sw=3):
    import math
    s.path(f'M{x1} {y1} L{x2} {y2}', c, sw)
    a = math.atan2(y2 - y1, x2 - x1)
    p = [(x2, y2), (x2 - 14 * math.cos(a - 0.45), y2 - 14 * math.sin(a - 0.45)),
         (x2 - 14 * math.cos(a + 0.45), y2 - 14 * math.sin(a + 0.45))]
    s.o.append('<polygon points="' + ' '.join(f'{px:.1f},{py:.1f}' for px, py in p) + f'" fill="{c}"/>')


def luefter_4pin():
    s = Svg(1000, 640, 'Lüfter 4-polig (PWM) am Satelliten · 4-pin PWM fan')
    s.board(60, 70, 220, 290, 'Satellit / Panel', 'ESP32 / C3 / S3 / C6 / P4')
    for k, y in (('3V3', 140), ('GPIO Tacho', 190), ('GPIO PWM', 240), ('GND', 290)):
        s.pin(265, y, k, TX, 'r', 12.5)
    s.r(690, 70, 280, 290, fill='#1D2127', stroke='#46505B', rx=12)
    s.t(830, 96, 'PC-Lüfter 4-polig', 14, TX, 700, 'middle')
    s.t(830, 114, '12 V · Stecker / connector', 11.5, TX2, anchor='middle')
    for k, y in (('Tacho (grün)', 190), ('PWM (blau)', 240), ('GND (schwarz)', 290), ('+12 V (gelb)', 330)):
        s.pin(705, y, k, TX, 'l', 12)
    fan_icon(s, 905, 230, 46)
    s.board(60, 400, 220, 100, '12-V-Bordnetz', 'über Sicherung · fused', fill='#2A2418')
    for k, y in (('GND', 465), ('+12 V', 490)):
        s.pin(265, y, k, TX, 'r', 12.5)
    # Tacho mit 10 kOhm an 3,3 V
    s.path('M272 140 H420 V150', V33)
    res_v(s, 420, 150, 190, '10 kΩ')
    s.path('M420 175 V190', TACH, 2.5)
    s.path('M272 190 H698', TACH)
    s.dot(420, 190, TACH)
    s.path('M272 240 H698', PWMC)
    s.path('M272 290 H698', GND)
    s.path('M272 465 H600 V290', GND)
    s.dot(600, 290, GND)
    s.path('M272 490 H640 V330 H698', V12)
    s.t(560, 230, 'direkt · direct', 12, PWMC, 700, 'middle')
    legend(s, 700, 400, [(V33, '3,3 V vom Satelliten'), (V12, '+12 V für den Lüfter'), (GND, 'GND – gemeinsame Masse'),
                         (TACH, 'Tacho (Drehzahl)'), (PWMC, 'PWM (Leistung)')])
    s.r(24, 530, 952, 96)
    s.t(44, 556, 'Blau (PWM) direkt an den GPIO, Grün (Tacho) an einen GPIO mit 10 kΩ nach 3,3 V. Masse von 12-V-Netz und', 12.5, TX)
    s.t(44, 576, 'Satellit verbinden. Web-IF: „+ Sensor“ → Lüfter, Typ 4-polig, beide GPIOs eintragen. Viele 4-polige Lüfter', 12.5, TX)
    s.t(44, 596, 'drehen bei 0 % langsam weiter – das ist so gewollt.', 12.5, TX)
    s.t(44, 616, 'blue = PWM straight to a GPIO, green = tach with 10 kΩ to 3.3 V, common ground. Never 12 V on a GPIO.', 11.5, TX2)
    s.save('sat_luefter_4pol.svg')


def luefter_mosfet(pins3):
    n = 3 if pins3 else 2
    s = Svg(1000, 760, f'Lüfter {n}-polig mit MOSFET · {n}-pin fan via MOSFET')
    s.board(60, 70, 220, 400, 'Satellit / Panel', 'ESP32 / C3 / S3 / C6 / P4')
    pins = [('GPIO PWM', 350), ('GND', 430)]
    if pins3:
        pins = [('3V3', 150), ('GPIO Tacho', 250)] + pins
    for k, y in pins:
        s.pin(265, y, k, TX, 'r', 12.5)
    s.r(690, 70, 280, 230, fill='#1D2127', stroke='#46505B', rx=12)
    s.t(830, 96, f'PC-Lüfter {n}-polig', 14, TX, 700, 'middle')
    s.t(830, 114, '12 V · Stecker / connector', 11.5, TX2, anchor='middle')
    fpins = [('+12 V (rot)', 150), ('GND (schwarz)', 200)] + ([('Tacho (gelb)', 250)] if pins3 else [])
    for k, y in fpins:
        s.pin(705, y, k, TX, 'l', 12)
    fan_icon(s, 905, 200, 46)
    s.board(690, 470, 280, 100, '12-V-Bordnetz', 'über Sicherung · fused', fill='#2A2418')
    for k, y in (('+12 V', 520), ('GND', 550)):
        s.pin(705, y, k, TX, 'l', 12.5)
    mosfet(s, 540, 300)
    # +12 V zum Luefter, Diode ueber dem Luefter
    s.path('M698 520 H640 V150 H698', V12)
    s.dot(665, 150, V12)
    s.dot(665, 200, GND)
    # Luefter-Minus -> Drain (Sprung ueber +12 V)
    s.path('M698 200 H648 A8 8 0 0 0 632 200 H580 V300', GND)
    diode_up(s, 665, 150, 200)
    s.t(678, 182, 'D', 11, TX, 700)
    # Source -> Masse-Schiene
    s.path('M580 400 V610', GND)
    s.dot(580, 610, GND)
    s.path('M272 430 H300 V610 H660 V550 H698', GND)
    # Gate: 100 Ohm vom GPIO, 10 kOhm nach GND
    s.path('M272 350 H403', PWMC)
    res_h(s, 403, 447, 350, '100 Ω')
    s.path('M447 350 H540', PWMC)
    s.dot(500, 350, PWMC)
    s.path('M500 350 V430', PWMC, 2.5)
    res_v(s, 500, 430, 490, '10 kΩ', 516)
    s.path('M500 490 V610', GND, 2.5)
    s.dot(500, 610, GND)
    if pins3:
        # Tacho: 10 kOhm nach 3,3 V am GPIO, 1 kOhm in Reihe; Spruenge ueber Drain und +12 V
        s.path('M272 150 H380 V180', V33)
        res_v(s, 380, 180, 230, '10 kΩ', 336)
        s.path('M380 215 V250', TACH, 2.5)
        s.dot(380, 250, TACH)
        s.path('M272 250 H433', TACH)
        res_h(s, 433, 477, 250, '1 kΩ')
        s.path('M477 250 H572 A8 8 0 0 1 588 250 H632 A8 8 0 0 1 648 250 H698', TACH)
    items = [(V12, '+12 V'), (GND, 'GND / Lüfter-Minus'), (PWMC, 'Steuerung (Gate)')]
    if pins3:
        items = [(V33, '3,3 V')] + items + [(TACH, 'Tacho')]
    legend(s, 760, 330, items)
    s.r(24, 640, 952, 106)
    s.t(44, 666, 'MOSFET in die Minus-Leitung des Lüfters: Source an GND, Drain an Schwarz, Gate über 100 Ω an den GPIO und 10 kΩ', 12.5, TX)
    s.t(44, 686, 'nach GND. Freilaufdiode (z. B. 1N5819) über den Lüfter, Strich an +12 V.' +
        (' Tacho über 1 kΩ an einen GPIO mit 10 kΩ nach 3,3 V.' if pins3 else ''), 12.5, TX)
    s.t(44, 706, f'Web-IF: „+ Sensor“ → Lüfter, Typ {n}-polig, PWM 25 kHz (leise) oder 100 Hz (einfache Stufen).' +
        (' Drehzahl alle 10 s kurz bei voller Leistung.' if pins3 else ' Ohne Tacho keine Drehzahl/Störung.'), 12.5, TX)
    s.t(44, 728, 'logic-level MOSFET (IRLZ44N, AO3400 …) in the fan’s negative lead, 100 Ω gate resistor, 10 kΩ pull-down, flyback diode across the fan.', 11.5, TX2)
    s.save(f'sat_luefter_{n}pol.svg')


def luefter_kuehlschrank():
    s = Svg(1000, 640, 'Lüfter am Absorber-Kühlschrank · fans at an absorption fridge')
    # Kuehlschrank (Seitenansicht)
    s.r(60, 80, 300, 440, fill='#1D2127', stroke='#46505B', rx=12)
    s.t(210, 290, 'Kühlschrank', 15, TX, 700, 'middle')
    s.t(210, 310, 'fridge (side view)', 11.5, TX2, anchor='middle')
    # Aggregat hinten
    s.r(400, 110, 120, 140, fill='#2A2418', stroke=AMBER, rx=8)
    for i in range(7):
        s.path(f'M410 {124 + i * 18} H510', AMBER, 1.5)
    s.t(460, 274, 'Kondensator /', 12, AMBER, 700, 'middle')
    s.t(460, 290, 'Absorber', 12, AMBER, 700, 'middle')
    s.r(410, 420, 100, 80, fill='#3A1F1C', stroke=RED, rx=8)
    s.t(460, 456, 'Brenner /', 12, RED, 700, 'middle')
    s.t(460, 472, 'Heizstab', 12, RED, 700, 'middle')
    s.path('M460 420 V250', TX3, 3, '6 5')
    # Aussenwand mit Gittern
    s.r(640, 60, 26, 480, fill='#2A3038', stroke='#46505B', rx=4)
    s.r(634, 100, 38, 130, fill=BG, stroke=TX2, rx=4, dash='4 4')
    s.r(634, 410, 38, 110, fill=BG, stroke=TX2, rx=4, dash='4 4')
    s.t(700, 120, 'Gitter oben', 12, TX, 700)
    s.t(700, 136, 'upper vent', 11, TX2)
    s.t(700, 440, 'Gitter unten', 12, TX, 700)
    s.t(700, 456, 'lower vent', 11, TX2)
    # Luefter im oberen Gitter
    for cy in (135, 195):
        s.r(570, cy - 26, 52, 52, fill='#20262D', stroke=BLUE, rx=8)
        fan_icon(s, 596, cy, 20)
    s.t(578, 248, '2 × 12-V-Lüfter', 12, BLUE, 700, 'middle')
    # Luftweg
    arrow(s, 760, 480, 680, 480, TX2)
    arrow(s, 590, 500, 560, 300, TX2)
    arrow(s, 545, 170, 560, 170, TX2)
    arrow(s, 680, 165, 752, 165, '#FF8A70')
    s.t(770, 485, 'kühle Luft rein · cool air in', 12, TX2)
    s.t(770, 170, 'warme Luft raus · hot air out', 12, '#FF8A70')
    # Fuehler
    s.o.append(f'<circle cx="525" cy="118" r="7" fill="{GREEN}"/>')
    s.path('M525 118 C 560 60, 800 60, 820 300', GREEN, 2, '5 4')
    s.t(430, 82, 'Fühler an den oberen Lamellen', 12, GREEN, 700, 'middle')
    s.t(430, 98, 'sensor at the top fins', 11, TX2, anchor='middle')
    # Satellit
    s.board(760, 300, 200, 100, 'Satellit', 'DS18B20 + Lüfter', fill=PCB)
    s.path('M760 350 H700 C 660 350, 640 260, 622 200', BLUE, 2, '5 4')
    s.r(24, 552, 952, 76)
    s.t(44, 578, 'Lüfter oben ins Lüftungsgitter, sie blasen die warme Luft nach außen. Fühler an die oberen Lamellen hinter dem', 12.5, TX)
    s.t(44, 598, 'Kühlschrank. Ab Werk: an ab 30 °C, voll ab 39 °C. Fällt der Fühler aus, laufen die Lüfter voll.', 12.5, TX)
    s.t(44, 618, 'fans in the upper vent blowing out, probe at the top fins; on from 30 °C, full from 39 °C, full speed if the probe fails.', 11.5, TX2)
    s.save('sat_luefter_kuehlschrank.svg')


# ------------------------------------------------------------------------------------------------- CAN FD
def canfd():
    s = Svg(1000, 700, 'CAN FD: MCP2518FD-Modul am ESP32 · CAN FD module wiring')
    SCK, MOSI, MISO, CS, INT = AMBER, BLUE, '#4FD1C5', '#B57BFF', '#E8C547'
    CANH, CANL = '#E8D44D', GREEN
    # ESP32 (Panel)
    s.board(50, 70, 230, 360, 'Panel', 'ESP32-S3 / ESP32-P4')
    rows = (('3V3', 140, V33), ('GND', 180, GND), ('GPIO → SCK', 230, SCK), ('GPIO → MOSI', 270, MOSI),
            ('GPIO ← MISO', 310, MISO), ('GPIO → CS', 350, CS), ('GPIO ← INT', 390, INT))
    for k, y, c in rows:
        s.pin(265, y, k, c, 'r', 12.5)
    # MCP2518FD-Modul
    s.board(430, 70, 270, 360, 'MCP2518FD-Modul', 'CAN-FD-Controller + Transceiver', fill='#1D2A3F')
    for k, y, c in (('3V3 / VIO', 140, V33), ('GND', 180, GND), ('SCK', 230, SCK), ('SDI', 270, MOSI),
                    ('SDO', 310, MISO), ('CS / nCS', 350, CS), ('INT / nINT', 390, INT)):
        s.pin(445, y, k, c, 'l', 12.5)
    for k, y, c in (('CANH', 230, CANH), ('CANL', 270, CANL), ('GND', 310, GND)):
        s.pin(685, y, k, c, 'r', 13)
    s.t(636, 336, 'Quarz 40 MHz', 11.5, TX2, anchor='middle')
    s.r(590, 345, 92, 66, fill='#2A3038', stroke='#46505B', rx=8)
    s.t(636, 368, '120 Ω', 13, TX, 700, 'middle')
    s.t(636, 386, 'nur am', 11, TX2, anchor='middle')
    s.t(636, 401, 'Busende', 11, TX2, anchor='middle')
    # Leitungen ESP32 -> Modul
    for _, y, c in rows:
        dash = '9 6' if c == INT else None
        s.path(f'M272 {y} H438', c, 3.5, dash)
    s.t(355, 410, 'INT optional', 11.5, INT, 700, 'middle')
    # Bus
    s.r(820, 150, 160, 200, fill='#2A3038', stroke='#46505B', rx=12)
    s.t(900, 182, 'CAN-FD-Bus', 14, TX, 700, 'middle')
    s.t(900, 200, 'z. B. Fahrzeug', 11.5, TX2, anchor='middle')
    for k, y, c in (('CANH', 230, CANH), ('CANL', 270, CANL), ('GND', 310, GND)):
        s.pin(835, y, k, c, 'l', 12.5)
    s.path('M692 230 C735 230 735 270 760 250 C785 230 785 230 828 230', CANH)
    s.path('M692 270 C735 270 735 230 760 250 C785 270 785 270 828 270', CANL)
    s.path('M692 310 H828', GND, 3.5, '9 6')
    s.t(760, 296, 'verdrillt', 11, TX2, anchor='middle')
    s.t(760, 334, 'GND optional', 11, TX2, anchor='middle')
    legend(s, 54, 460, [(V33, '3,3 V'), (GND, 'GND / Masse'), (SCK, 'SCK (Takt)'), (MOSI, 'MOSI → SDI'),
                        (MISO, 'MISO ← SDO'), (CS, 'CS (Auswahl)'), (INT, 'INT (Meldung, optional)')])
    s.r(300, 450, 676, 230)
    s.t(320, 476, 'Wichtig · important', 14, TX, 700)
    s.t(320, 500, 'Logik nur mit 3,3 V: keine 5 V an einen GPIO. Hat das Modul VCC (5 V, Transceiver) und VIO', 12.5, TX)
    s.t(320, 520, '(Logik), dann 5 V an VCC und 3,3 V an VIO – nach Beschriftung des Moduls gehen.', 12.5, TX)
    s.t(320, 544, 'Transceiver muss CAN FD können (MCP2562FD, ATA6563, TJA1462 …), nicht SN65HVD230/TJA1050.', 12.5, TX)
    s.t(320, 568, 'Alle GPIOs frei wählbar (Board-Infos). SPI3 – nicht zusammen mit dem CC1101.', 12.5, TX)
    s.t(320, 592, 'Nur Firmware mit Schalter WITH_CANFD (P4: crowpanel-p4-canfd). Web-IF: RS485 / CAN → CAN FD:', 12.5, TX)
    s.t(320, 612, 'Pins, Quarz und beide Bitraten eintragen. Ab Werk nur mithören – sendet und stört nichts.', 12.5, TX)
    s.t(320, 640, '3.3 V logic only; VCC 5 V + VIO 3.3 V if the module has both. CAN FD transceiver required.', 11.5, TX2)
    s.t(320, 658, 'Any free GPIOs. Own SPI bus (not with CC1101). Self-built firmware with WITH_CANFD only.', 11.5, TX2)
    s.save('canfd_mcp2518fd.svg')


# ------------------------------------------------------------------------------------------------- CI-BUS + LIN
def cibus():
    s = Svg(1100, 790, 'CI-BUS + Truma-LIN gleichzeitig: zwei LIN-Module am Panel · two LIN modules at once')
    TXC, RXC, SLP, LIN, V12 = AMBER, BLUE, '#B57BFF', '#E8D44D', '#FF8A3D'
    # Panel
    s.board(50, 70, 230, 410, 'Panel')
    s.t(165, 470, 'ESP32-S3 / ESP32-P4', 11.5, TX2, anchor='middle')
    s.t(165, 118, 'UART A · Heizung', 12, AMBER, 700, 'middle')
    s.t(165, 298, 'UART B · CI-BUS', 12, AMBER, 700, 'middle')
    rows = (('TX-Pin →', 140, TXC), ('RX-Pin ←', 180, RXC), ('GPIO → SLP', 220, SLP), ('GND', 260, GND),
            ('TX-Pin →', 320, TXC), ('RX-Pin ←', 360, RXC), ('GPIO → SLP', 400, SLP), ('GND', 440, GND))
    for k, y, c in rows:
        s.pin(265, y, k, c, 'r', 12.5)
    # zwei LIN-Module
    for y0, name, sub in ((100, 'LIN-Modul 1', 'TJA1021 · Heizung / heater'), (290, 'LIN-Modul 2', 'TJA1021 · CI-BUS')):
        s.board(430, y0 + 10, 230, 180, name, sub)
    for y in (140, 180, 220, 260, 320, 360, 400, 440):
        k = {140: 'TXD', 180: 'RXD', 220: 'SLP / EN', 260: 'GND', 320: 'TXD', 360: 'RXD', 400: 'SLP / EN', 440: 'GND'}[y]
        c = {'TXD': TXC, 'RXD': RXC, 'SLP / EN': SLP, 'GND': GND}[k]
        s.pin(445, y, k, c, 'l', 12.5)
    for k, y, c in (('LIN', 170, LIN), ('VBAT', 210, V12), ('GND', 250, GND),
                    ('LIN', 350, LIN), ('VBAT', 390, V12), ('GND', 430, GND)):
        s.pin(645, y, k, c, 'r', 13)
    # Leitungen Panel -> Module
    for _, y, c in rows:
        s.path(f'M272 {y} H438', c, 3.5, '9 6' if c == SLP else None)
    s.t(355, 242, 'optional', 11, SLP, 700, 'middle')
    s.t(355, 422, 'optional', 11, SLP, 700, 'middle')
    # 12-V-Schiene
    s.r(690, 74, 120, 40, fill='#2A3038', stroke='#46505B', rx=10)
    s.t(750, 92, '+12 V', 13, V12, 700, 'middle')
    s.t(750, 107, 'Bordnetz, Sicherung', 10.5, TX2, anchor='middle')
    s.path('M750 114 V390', V12)
    s.path('M652 210 H750', V12)
    s.path('M652 390 H750', V12)
    s.dot(750, 210, V12)
    s.dot(750, 390, V12)
    # Geraete
    s.r(840, 120, 230, 150, fill='#2A3038', stroke='#46505B', rx=12)
    s.t(955, 148, 'Truma Combi / CP Plus', 14, TX, 700, 'middle')
    s.t(955, 166, '(oder Alde) · LIN', 11.5, TX2, anchor='middle')
    s.t(955, 252, 'RJ12: LIN Pin 3, Masse Pin 5', 11, TX2, anchor='middle')
    s.r(840, 300, 230, 160, fill='#2A3038', stroke='#46505B', rx=12)
    s.t(955, 328, 'Kühlschrank · fridge', 14, TX, 700, 'middle')
    s.t(955, 346, 'Dometic RC10 / RML, Thetford', 11.5, TX2, anchor='middle')
    s.t(955, 444, 'CI-BUS-Leitung + Masse', 11, TX2, anchor='middle')
    for k, y, c in (('LIN', 190, LIN), ('Masse', 225, GND), ('CI-BUS', 380, LIN), ('Masse', 415, GND)):
        s.pin(855, y, k, c, 'l', 12.5)
    s.path('M652 170 H770 V190 H848', LIN)
    s.path('M652 250 H770 V225 H848', GND)
    s.path('M652 350 H790 V380 H848', LIN)
    s.path('M652 430 H790 V415 H848', GND)
    legend(s, 54, 520, [(TXC, 'TX → TXD'), (RXC, 'RX ← RXD'), (SLP, 'SLP / EN (optional)'), (GND, 'GND / Masse'),
                        (LIN, 'LIN / CI-BUS'), (V12, '+12 V (VBAT)')])
    s.r(300, 500, 776, 270)
    s.t(320, 526, 'Wichtig · important', 14, TX, 700)
    lines = (
        'Zwei getrennte Busse, zwei LIN-Module: Heizung (Truma/Alde) und CI-BUS laufen gleichzeitig.',
        'Jedes Modul an eine eigene Schnittstelle (UART) mit eigenen Pins – Weboberfläche Gas/Heizung:',
        '„Heizung per Kabel“ und „Kühlschrank am CI-BUS“. Logik 3,3 V; VBAT 12 V vom Bordnetz.',
        'Master-Jumper bzw. 1 kΩ (LIN–VBAT) nur, wenn das Panel den Bus führt (CP Plus abgesteckt bzw.',
        'kein Bordpanel am CI-BUS). Führt ein Bordpanel den Bus, Jumper offen lassen – nur mithören.',
        'SLP/EN fest an 3,3 V, wenn kein Pin frei ist. Nur einen Kühlschrank am CI-BUS anschließen.',
    )
    for i, l in enumerate(lines):
        s.t(320, 552 + i * 22, l, 12.5, TX)
    s.t(320, 700, 'Two separate buses, two LIN modules, two UARTs – heater and CI-BUS run at the same time.', 11.5, TX2)
    s.t(320, 718, 'Master jumper / 1 kΩ only if the panel runs the bus; otherwise leave it open (listen only).', 11.5, TX2)
    s.t(320, 736, '3.3 V logic, VBAT from the 12 V supply. SLP/EN to 3.3 V if no GPIO is free.', 11.5, TX2)
    s.save('cibus_lin_anschluss.svg')


def cbe_ds300():
    s = Svg(1100, 930, 'CBE DS-300: Relais + ADS1115 an Stecker 17 (J9) · wiring to connector 17 (J9)')
    V12, GREY, PROBE, AG, SW = '#FF8A3D', '#B57BFF', '#7FB8FF', GREEN, '#E8D44D'
    # Panel
    s.board(30, 80, 190, 200, 'Panel')
    s.t(125, 262, 'ESP32-P4 · J13 (I²C)', 11.5, TX2, anchor='middle')
    bus = (('SCL', 120, SCL), ('SDA', 150, SDA), ('3V3', 180, V33), ('GND', 210, GND))
    for k, y, c in bus:
        s.pin(213, y, k, c, 'r', 12.5)
    # PCF8574
    s.board(290, 80, 90, 290, 'PCF8574')
    s.t(335, 355, '0x20', 11.5, TX2, anchor='middle')
    for k, y, c in bus:
        s.pin(297, y, k if k != '3V3' else 'VCC', c, 'l', 11.5)
    outs = (('P0', 145), ('P1', 230), ('P2', 315))
    for k, y in outs:
        s.pin(373, y, k, TX, 'r', 12)
    # Relaismodul
    s.board(410, 70, 250, 330, '4-Kanal-Relaismodul', 'Low-aktiv · 4-channel, low active', fill='#22303A')
    for i, (k, y) in enumerate(outs):
        s.pin(417, y, 'IN' + str(i + 1), TX, 'l', 12)
        s.path(f'M380 {y} H410', TX, 3)
        b = 110 + i * 85
        s.t(540, b + 62, ('K1 · 12-V-Verbraucher', 'K2 · Pumpe / pump', 'K3 · Kühlschrank / fridge')[i], 11.5,
            (SW, SW, V12)[i], 700, 'middle')
        for j, kk in enumerate(('NO', 'COM', 'NC')):
            s.pin(653, b + 10 + j * 25, kk, TX2, 'r', 11.5)
    s.t(535, 388, 'VCC 3,3 V · JD-VCC 5 V (Brücke ab / jumper off)', 10.5, TX2, anchor='middle')
    # ADS1115
    s.board(410, 470, 250, 250, 'ADS1115', '0x48 (ADDR → GND)')
    ads = (('SCL', 530, SCL), ('SDA', 560, SDA), ('VDD', 590, V33), ('GND', 620, GND))
    for k, y, c in ads:
        s.pin(417, y, k, c, 'l', 11.5)
    for k, y, c in (('A0 · NTC innen', 530, TX2), ('A1 · NTC außen', 560, TX2), ('A2 · Grau voll', 590, GREY),
                    ('A3 · frei / free', 620, TX3), ('GND', 680, AG)):
        s.pin(653, y, k, c, 'r', 11.5)
    s.t(535, 652, 'NTC: 3V3 → 10 kΩ → A → Fühler → GND', 10.5, TX2, anchor='middle')
    # I2C-Leitungen
    for n, (k, y, c) in enumerate(bus):
        x = 238 + n * 12
        s.path(f'M220 {y} H290', c, 3)
        s.path(f'M{x} {y} V{ads[n][1]} H410', c, 3)
        s.dot(x, y, c, 4)
    # Stecker 17 / J9
    s.r(860, 60, 215, 600, fill='#2A3038', stroke='#46505B', rx=12)
    s.t(967, 84, 'Stecker 17 / J9', 14, TX, 700, 'middle')
    s.t(967, 101, 'TE AMPMODU MOD II · 2 × 8', 10.5, TX2, anchor='middle')
    py = lambda n: 100 + n * 33
    pins = {1: ('?', TX3), 2: ('Frisch ⅓', PROBE), 3: ('Masse / GND', GND), 4: ('Kühlschrank +12 V', V12),
            5: ('D+ (12 V)', TX2), 6: ('Pumpe / pump', SW), 7: ('Frisch voll', PROBE), 8: ('Frisch ⅔', PROBE),
            9: ('Grau voll / grey', GREY), 10: ('230 V (Signal)', TX2), 11: ('AGND Sonden', AG),
            12: ('+12 V B1', V12), 13: ('Grau ⅓ (?)', GREY), 14: ('12-V-Verbraucher', SW),
            15: ('+12 V B2', V12), 16: ('?', TX3)}
    for n, (k, c) in pins.items():
        s.pin(870, py(n), f'{n} · {k}', c, 'l', 12)
    # Relais -> Stecker
    s.path(f'M653 145 H700 V{py(3)} H862', GND)
    s.path(f'M653 230 H700 V{py(3)}', GND)
    s.dot(700, py(3), GND)
    s.path(f'M653 170 H720 V{py(14)} H862', SW)
    s.path(f'M653 255 H740 V{py(6)} H862', SW)
    s.path(f'M653 290 H760 V{py(4)} H862', V12)
    s.path(f'M653 315 H780 V{py(15)} H862', V12)
    s.r(764, 410, 32, 46, fill='#3A2A20', stroke=V12, rx=6)
    s.t(780, 438, 'F', 13, V12, 700, 'middle')
    s.t(800, 436, '2 A', 11, V12, 700)
    # Messwandler -> Stecker
    s.path(f'M653 590 H800 V{py(9)} H862', GREY)
    s.path(f'M653 680 H820 V{py(11)} H862', AG)
    s.t(664, 608, '100 kΩ → 3V3', 10.5, GREY, 700)
    legend(s, 34, 330, [(SCL, 'SCL'), (SDA, 'SDA'), (V33, '3,3 V'), (GND, 'Masse / GND'), (SW, 'gegen Masse geschaltet'),
                        (V12, '+12 V (Kühlschrank)'), (GREY, 'Tanksonde / probe'), (AG, 'AGND (Sondenmasse)')])
    s.r(30, 740, 1045, 175)
    s.t(50, 766, 'Wichtig · important', 14, TX, 700)
    lines = (
        'K1 + K2 an NC, COM an Pin 3: in Ruhe (Panel aus/defekt) bleiben 12-V-Verbraucher und Pumpe an.',
        'K3 (Kühlschrank) an NO: COM über Sicherung an Pin 15 (+12 V), NO an Pin 4 – Panel aus = Kühlschrank aus.',
        'Tanksonden: 3V3 → 100 kΩ → ADS-Eingang → Sonde; Pin 11 (AGND) mit eigenem Draht an ADS-GND, nicht an Pin 3.',
        '12-V-Signale (Pin 5, 10, 12) nur über Teiler (z. B. 100 kΩ / 22 kΩ) an weitere Eingänge. Pins 1, 4, 5, 10, 12, 13, 16',
        'nach WomoNET bzw. danderik88, ungeprüft – Lage am Stecker vorher nachmessen.',
    )
    for i, l in enumerate(lines):
        s.t(50, 790 + i * 20, l, 12.5, TX)
    s.t(50, 896, 'K1/K2 on NC (fail-safe on), K3 fridge on NO from fused +12 V (pin 15) to pin 4. AGND (pin 11) separate wire to ADS GND.', 11.5, TX2)
    s.save('cbe_ds300_anschluss.svg')


def can_bruecke():
    s = Svg(1100, 730, 'CAN-Brücke: Panel zwischen zwei Geräten · CAN bridge wiring')
    P12, V3, CANH, CANL, TXC, RXC = RED, '#FF9D94', '#E8D44D', GREEN, AMBER, BLUE
    # die beiden Geraete
    s.board(40, 80, 170, 220, 'Seite A', 'z. B. Bedienpult', fill='#2A3038')
    s.board(890, 80, 170, 220, 'Seite B', 'z. B. Netzteil / E-Block', fill='#2A3038')
    for k, y, c in (('+12 V', 160, P12), ('Masse', 195, GND), ('CAN-H', 240, CANH), ('CAN-L', 275, CANL)):
        s.pin(195, y, k, c, 'r', 12.5)
        s.pin(905, y, k, c, 'l', 12.5)
    # Versorgung laeuft durch
    s.t(550, 138, '+12 V und Masse bleiben durchverbunden (gebrückt) · power and ground stay connected', 12.5, TX, 700, 'middle')
    s.path('M202 160 H898', P12)
    s.path('M202 195 H898', GND)
    # CAN ist aufgetrennt
    s.t(370, 262, 'CAN-H und CAN-L hier aufgetrennt', 12, TX2, anchor='middle')
    s.t(730, 262, 'CAN lines cut here', 12, TX2, anchor='middle')
    for y in (240, 275):
        s.path(f'M240 {y} H500', TX3, 2, '4 7')
        s.path(f'M600 {y} H860', TX3, 2, '4 7')
    for x in (500, 600):
        s.path(f'M{x - 6} 232 L{x + 6} 283', RED, 2.5)
    # Transceiver und Panel
    s.board(240, 330, 150, 170, 'Transceiver A', 'z. B. SN65HVD230', fill='#1D2A3F')
    s.board(710, 330, 150, 170, 'Transceiver B', 'z. B. SN65HVD230', fill='#1D2A3F')
    s.board(450, 330, 200, 170, 'P4-Panel', 'ESP32-P4')
    for k, y, c in (('CANH', 420, CANH), ('CANL', 455, CANL)):
        s.pin(255, y, k, c, 'l', 12)
        s.pin(845, y, k, c, 'r', 12)
    logic = (('3V3', '3V3', 400, V3), ('GND', 'GND', 425, GND), ('CTX', 'TX', 450, TXC), ('CRX', 'RX', 475, RXC))
    for kt, kp, y, c in logic:
        s.pin(375, y, kt, c, 'r', 12)
        s.pin(725, y, kt, c, 'l', 12)
        s.pin(465, y, kp + (' A' if kp in ('TX', 'RX') else ''), c, 'l', 12)
        s.pin(635, y, kp + (' B' if kp in ('TX', 'RX') else ''), c, 'r', 12)
        s.path(f'M382 {y} H458', c)
        s.path(f'M642 {y} H718', c)
    s.path('M202 240 H230 V420 H248', CANH)
    s.path('M202 275 H218 V455 H248', CANL)
    s.path('M898 240 H870 V420 H852', CANH)
    s.path('M898 275 H882 V455 H852', CANL)
    for x in (315, 785):
        s.t(x, 520, '120 Ω bestückt lassen', 11.5, TX2, anchor='middle')
        s.t(x, 535, 'keep the 120 Ω fitted', 10.5, TX3, anchor='middle')
    # Masse des Busses an die Panel-Masse
    s.dot(550, 195, GND)
    s.path('M550 195 V330', GND, 3.5, '9 6')
    s.t(560, 312, 'Masse verbinden', 11.5, GND, 700)
    s.r(40, 550, 1020, 164)
    legend(s, 60, 574, [(P12, '+12 V (läuft durch)'), (GND, 'Masse / GND'), (CANH, 'CAN-H'), (CANL, 'CAN-L'),
                        (V3, '3,3 V'), (TXC, 'TX (Panel → CTX)'), (RXC, 'RX (Panel ← CRX)')])
    s.t(310, 578, 'Wichtig · important', 14, TX, 700)
    s.t(310, 602, 'Nur CAN-H und CAN-L auftrennen. Plus und Masse laufen durch – die Brücke versorgt kein Gerät.', 12.5, TX)
    s.t(310, 622, 'Masse des Busses mit der Panel-Masse verbinden. Keine 12 V an einen GPIO oder an 3V3.', 12.5, TX)
    s.t(310, 642, 'Jede Seite braucht 120 Ω am Transceiver. Vier freie GPIOs, Start: canbruecke start <TX A> <RX A> <TX B> <RX B>', 12.5, TX)
    s.t(310, 662, 'Läuft die Brücke nicht, sind Seite A und B getrennt (Bedienpult ohne Verbindung).', 12.5, AMBER)
    s.t(310, 686, 'Cut CAN-H/CAN-L only; power and ground run through. Join bus ground and panel GND. 120 Ω per side.', 11.5, TX2)
    s.t(310, 702, 'No 12 V on any GPIO. While the bridge is not running, side A and B are disconnected.', 11.5, TX2)
    s.save('can_bruecke_anschluss.svg')


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    wasserwaage()
    ds18b20()
    tanksonden()
    ein_ausgaenge()
    menue()
    nordelettronica()
    luefter_4pin()
    luefter_mosfet(True)
    luefter_mosfet(False)
    luefter_kuehlschrank()
    canfd()
    cibus()
    cbe_ds300()
    can_bruecke()
