# 🔌 CBE DS-300 (Bedienteil PC-100 / PC-200 / PC220 ersetzen)

**Einstellungen → E-Block** (Editor: Reiter E-Block) · Stand: *Beta, mit SOC an keinem Fahrzeug getestet* ·
Anbindung: I²C (Relaismodul + Messwandler) · nur **ESP32-P4-Panels** · seit 0.2.32

Viele italienische Reisemobile (Elnagh, Laika, Rimor, McLouis …) haben einen Verteiler **CBE DS-300** mit einem
kleinen Bedienteil (PC-100, PC-200, PC220). Das Bedienteil ist **nur eine Fernbedienung**: Es legt über den
16-poligen **Stecker 17** zwei Steuerleitungen auf Masse und misst die Tanksonden. Das Panel übernimmt genau das –
mit einem Relaismodul (PCF8574) und einem Messwandler (ADS1115) am I²C-Stecker.

> **Die ganze Vorarbeit stammt von [danderik88/cbe-ds300-esphome-panel](https://github.com/danderik88/cbe-ds300-esphome-panel)**
> (MIT-Lizenz): Belegung von Stecker 17, Schaltplan, Lochraster-Aufbau, 3D-Druck-Stecker, Fehlerquellen. Dort stehen
> alle technischen Anleitungen mit Bildern – **bitte vor dem Bauen dort lesen.** SOC nutzt dieselbe Schaltung, die
> Firmware ist eine eigene Umsetzung.

## Was geht

| Wert in der Geräteliste („CBE“) | Kachel | Hinweis |
|---|---|---|
| **12-V-Verbraucher** (Pin 14, C.GEN) | Schalter | Ausschalten nur nach Rückfrage (abschaltbar) |
| **Wasserpumpe** (Pin 6, C.POMPA) | Schalter | |
| **Frischwasser**, **Grauwasser** | Tank (Stufen aus den Sonden) | je Sonde ein Messeingang |
| Temperaturfühler (CBE-NTC innen/außen) | Temperatur | B-Wert, R25, Vorwiderstand einstellbar |
| Spannungen (z. B. Starterbatterie über Teiler) | Spannung | Teilerfaktor einstellbar |
| Ein/Aus-Eingänge (D+, Landstrom) | an/aus | über 6 V (nach Teiler) = an |

Dazu die **ganze Seite „E-Block“**: oben die beiden Schalter groß, darunter Tanks, Temperaturen und Spannungen
(Editor → Seite → *Ganze Seite: E-Block*; geht auch in der [Live-Ansicht](Live-Ansicht)).

## Was du brauchst

| Teil | Hinweis |
|---|---|
| ESP32-P4-Panel mit I²C-Stecker | z. B. [CrowPanel Advanced 7"/9"/10,1"](Board-CrowPanel-Advanced-7-P4): Buchse **J13** (HY2.0-4P: 1 SCL, 2 SDA, 3 3V3, 4 GND) |
| PCF8574-Modul | Adresse 0x20 (A0–A2 an GND) |
| 2-Kanal-Relaismodul, 5-V-Spulen, Optokoppler, **Low-aktiv**, mit `GND · VCC · JD-VCC` | Brücke VCC–JD-VCC **entfernen** |
| ADS1115-Modul | Adresse 0x48 (ADDR **mit Draht** an GND) |
| Widerstände | 10 kΩ 1 % je NTC-Fühler, 100 kΩ je Tanksonde |
| Stecker für Stecker 17 | 3D-Druck-Vorlage im Repo von danderik88 |

## Anschluss (Kurzfassung)

Ausführlich, mit Schaltplan und Bildern: **[README von danderik88](https://github.com/danderik88/cbe-ds300-esphome-panel#3-wire-the-interface)**.

| Stecker 17 | Signal | an |
|---|---|---|
| 15 | +12 V (B2) | Sicherung 2 A → Spannungswandler → Panel |
| 3 | Masse | Spannungswandler, COM beider Relais |
| 14 | C.GEN – 12-V-Verbraucher (an Masse = an) | **NC** von Relais 1 |
| 6 | C.POMPA – Wasserpumpe (an Masse = an) | **NC** von Relais 2 |
| 9 | Grauwasser voll (REC 3/3) | 3V3 → 100 kΩ → ADS A2 → Pin 9 |
| 11 | AGND – Sondenmasse (**nicht** Masse!) | **eigener Draht** zu ADS-GND |
| 13 / 2 / 8 / 7 | Grau ⅓ / Frisch ⅓, ⅔, voll | optional, wie Pin 9 an weitere Eingänge |
| 5 | D+ (Lichtmaschine läuft, 12 V) | optional: Teiler → ADS-Eingang, Art „Ein/Aus-Eingang“ |
| 10 | 230 V vorhanden (Signal) | optional: Teiler → ADS-Eingang, Art „Ein/Aus-Eingang“ |
| 12 | +12 V (B1, Starterbatterie) | optional: Teiler → ADS-Eingang, Art „Spannung“ |
| 4 | Kühlschrank-Relais – schaltet mit **+12 V** (nicht gegen Masse) | noch nicht unterstützt |
| 1 / 16 | unbekannt | frei lassen |

Pin 4, 5, 10, 12 und 1/16 nach dem [WomoNET-Wiki](https://wiki.womonet.io/protocols/cbe_ds_series/) (Reverse
Engineering, ungeprüft). Dort heißt der Stecker auf der Platine **J9**: TE **AMPMODU MOD II**, 16-polig, 2 × 8,
Raster 2,54 mm – statt des 3D-Drucks passt ein MOD-II-Buchsengehäuse 2 × 8. Die 12-V-Signale (D+, 230 V, B1) nie direkt
an den ADS1115 legen, immer über einen Teiler (z. B. 100 kΩ / 22 kΩ, Teilerfaktor ≈ 5,5).

- **I²C** vom Panel (J13) zu PCF8574, ADS1115 und Eingangsseite des Relaismoduls (VCC = **3,3 V**).
- **PCF8574 P0 → IN1** (12-V-Verbraucher), **P1 → IN2** (Pumpe). 5 V für die Relaisspulen an **JD-VCC**.
- **NTC-Fühler:** 3V3 → 10 kΩ → ADS A0 (bzw. A1) → Fühler → GND.
- **Ausfallsicher:** In Ruhe (Panel aus, startet neu, defekt) sind die NC-Kontakte zu → Verbraucher und Pumpe
  bleiben **an**. Das Panel zieht ein Relais nur an, um etwas **aus**zuschalten.
- Vor dem Einstecken: Relaismodul versorgt, Panel aus → zwischen COM und NC von Relais 1 muss Durchgang sein.

## Einrichten

1. Editor → **Einstellungen → E-Block** → *E-Block über Relais und Messwandler anbinden* einschalten.
2. **I²C-Bus durchsuchen**: 0x20 (PCF8574) und 0x48 (ADS1115) müssen erscheinen (dazu die Adressen des Panels,
   z. B. 0x5D Touch).
3. Relais: Adresse, Ausgänge (Vorgabe P0 = 12-V-Verbraucher, P1 = Pumpe), *Relais an den NC-Kontakten* (Vorgabe).
4. Messwandler: je Eingang die Art wählen. Vorgabe wie bei danderik88: **A0** Temperatur innen, **A1** Temperatur
   außen, **A2** Sonde Grauwasser (voll). Unter jedem Eingang steht live die gemessene Spannung.
5. **Speichern.** Die Werte erscheinen in der Geräteliste unter **„CBE“**.

| Einstellung | Vorgabe | Bedeutung |
|---|---|---|
| Sonde nass unter | 1,6 V | trocken ≈ 3,3 V, nass deutlich darunter |
| Versorgung der Teiler | 3,30 V | Spannung oben an den Vorwiderständen |
| NTC B-Wert / R25 / Vorwiderstand | 3950 / 9200 Ω / 10 kΩ | Werte der CBE-Fühler laut danderik88 |
| Füllstand, wenn nass | 100 % | je Sonde: z. B. 33, 67, 100 für Frischwasser ⅓, ⅔, voll |
| Teilerfaktor | 1 | z. B. 5,7 bei 47 kΩ / 10 kΩ für 12-V-Spannungen |

Ein zweiter ADS1115 (0x49) gibt vier weitere Eingänge (B0–B3), z. B. für alle Frischwasser-Sonden, D+ und
Landstrom.

## Gut zu wissen

- **Nach einem Neustart des Panels** sind 12-V-Verbraucher und Pumpe wieder **an** (wie mit dem CBE-Bedienteil).
- **Keine Unterspannungs-Abschaltung mehr:** Das alte Bedienteil schaltete unter etwa 10 V ab, der DS-300 selbst
  nicht. Die Batterie im Blick behalten (z. B. mit einer [Regel](Regeln), die die 12-V-Verbraucher abschaltet).
- **Kein Widerstand** zwischen Pin 14/6 und Masse – sonst schaltet der DS-300 nicht.
- Hängt der Router oder Home Assistant an den 12-V-Verbrauchern, gehen sie beim Ausschalten mit aus.
- Relais klickt nicht? IN von Hand an GND legen: klickt es dann, ist meist ein Dupont-Kabel defekt.

## Quellen und Lizenz

Belegung, Schaltung und Hinweise: [danderik88/cbe-ds300-esphome-panel](https://github.com/danderik88/cbe-ds300-esphome-panel),
MIT-Lizenz, Copyright (c) danderik88. Weitere Pins und Steckertyp: [WomoNET-Wiki „CBE DS Powerblock Series“](https://wiki.womonet.io/protocols/cbe_ds_series/)
(nur als Wissen). CBE ist eine Marke ihres Inhabers; SOC ist nicht mit CBE verbunden.

---

← [E-Blocks](E-Blocks) · [Startseite](Home) · 🇬🇧 [English](EN-E-Block-CBE-DS300)
