# Kühlbox und Kühlschrank

**Einstellungen → Kühlbox** am Panel und im Editor · Suchen und Hinzufügen im Editor unter
**Einstellungen → [Bluetooth-Suche](Bluetooth-Suche)**, am Panel unter Einstellungen → Kühlbox → Kühlbox suchen

> **Absorber-Kühlschrank kühlt im Sommer schlecht?** Ursachen, Belüftung, Lüfter und Praxistipps:
> **[Sensoren → Lüfter → Absorber-Kühlschrank](Sensoren#absorber-kühlschrank-warum-der-lüfter-hilft)**.

### 🧊 Kühlbox *(Beta, ungetestet)*

- Kompressor-Kühlboxen mit den Apps **Alpicool / Car Fridge Freezer** und **IceCube / Plug-in Festivals**, auch
  Bodega, Brass Monkey u. a. (Namen WT-…, A1-…, AK1/2/3-…), ein- und zweizonig.
- Einrichten in der [Bluetooth-Suche](Bluetooth-Suche) (Editor) bzw. am Panel unter **Kühlbox → Kühlbox suchen**, erscheint als „Kühlbox“. Beim ersten Verbinden ggf. die
  **Settings-Taste an der Box** drücken. App vorher schließen – solange sie verbunden ist, ist die Box für andere stumm.
- Kachel: Innentemperatur groß, Soll darunter (zweite Zone daneben).
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Soll ±** je Zone. Einstellungen werden immer aus dem zuletzt
  gelesenen Stand geschrieben, nichts geraten; Reset wird nie gesendet.

### 🧊 Truma Cooler C44 / C69 *(Beta, ungetestet)*

- Kompressor-Kühlboxen von Truma mit Bluetooth: **C44** (eine Zone) und **C69** (zwei Zonen).
- **Anschluss:** nur Bluetooth, keine Kabel. Box an 12 V bzw. Netzteil wie gewohnt; das Panel muss in Funkreichweite
  sein (im Fahrzeug meist kein Problem, durch Blech wird es knapp).
- **Einrichten:** Editor → Einstellungen → **[Bluetooth-Suche](Bluetooth-Suche)** → „Bluetooth-Geräte suchen“. Der
  Bluetooth-Name der Box ist nicht sicher bekannt: erscheint sie nicht unter „Kühlbox“, unter **Nicht erkannte
  Bluetooth-Geräte in der Nähe** das Gerät mit dem stärksten
  Signal (Dienste `FFF0`) wählen, **Truma Cooler C44** bzw. **C69** einstellen und **Hinzufügen**. Truma-App vorher
  schließen.
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Soll ±** (−22 … +10 °C) je Zone. Ein neues Soll schickt das
  Panel erst, wenn die Box an ist (sonst öffnet die Box ihre Temperatureingabe und ignoriert das Einschalten).
  Beim C44 schaltet das Panel nach dem Einschalten den Turbo aus.
- Abfrage alle 10 s, dazwischen ist die Box frei.

### 🧊 Dometic CFX3 / CFX5 *(Beta, ungetestet)*

- Kompressor-Kühlboxen von Dometic mit Bluetooth: **CFX3** (Name „CFX3…“) und **CFX5**, ein- und zweizonig.
- **Anschluss:** nur Bluetooth. Die Box verlangt eine Kopplung und spricht nur mit einem Gerät – Dometic-App trennen.
- **Einrichten:** an der Box im Menü die **Bluetooth-Kopplung starten** (Symbol blinkt etwa 1 Minute), dann
  in der **[Bluetooth-Suche](Bluetooth-Suche)** (am Panel: Kühlbox → Kühlbox suchen) **Hinzufügen**. Wird die Box nicht
  erkannt: in der Bluetooth-Suche unter **Nicht erkannte Bluetooth-Geräte** von Hand **„Dometic CFX3 / CFX5“** zuordnen. Nach einer Trennung ist eine CFX3 etwa eine Minute
  unsichtbar.
- **Bedienen:** Kachel lange drücken → **Ein/Aus** (ganze Box), **Soll ±** je Fach. Die Box bleibt verbunden, Änderungen
  an der Box kommen sofort.

### 🧊 Engel MT35 / MT45 *(Beta, seit 0.2.28, ungetestet)*

- Kompressor-Kühlboxen von **Engel** mit Bluetooth (geprüft von der Vorlage nur am MT45F, weitere Modelle mit
  gleichem Protokoll sollten gehen). Erkennung am Bluetooth-Dienst 0x1000 bzw. „ENGEL“ im Namen.
- **Anschluss:** nur Bluetooth, keine Kopplung, kein PIN. Engel-App vorher trennen.
- **Einrichten:** **[Bluetooth-Suche](Bluetooth-Suche)** → **Hinzufügen** (am Panel: Kühlbox → Kühlbox suchen; sonst in
  der Bluetooth-Suche unter **Nicht erkannte Bluetooth-Geräte** von Hand **„Engel MT35 / MT45“** zuordnen).
- **Anzeige:** Ist- und Soll-Temperatur, Kompressor läuft (Kachel „an“), Bordspannung. **Bedienen:** Soll −20 … +10 °C.
  **Ein/Aus geht per Bluetooth nicht** (die Box kennt keinen solchen Befehl).
- Das Panel verbindet sich alle paar Sekunden kurz, wartet auf den nächsten Statusrahmen der Box und trennt wieder.
  Protokoll: [docs/protokolle/engel_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/engel_ble.md).

### 🧊 Iceco *(Beta, seit 0.2.55, ungetestet)*

- Kompressor-Kühlboxen von **Iceco** mit Bluetooth (ein- und zweizonig). Erkennung am Werbenamen
  „SimpleBLEPeripheral“ mit Bluetooth-Dienst FFF0. Protokollwissen aus
  [HA-Iceco-Integration](https://github.com/jeremyroe/HA-Iceco-Integration) (MIT).
- **Anschluss:** nur Bluetooth, keine Kopplung, kein PIN. **Iceco-App vorher trennen** – die Box nimmt nur eine
  Verbindung an.
- **Einrichten:** **[Bluetooth-Suche](Bluetooth-Suche)** → **Hinzufügen** (am Panel: Kühlbox → Kühlbox suchen; sonst in
  der Bluetooth-Suche unter **Nicht erkannte Bluetooth-Geräte** von Hand **„Iceco“** zuordnen).
- **Anzeige:** Ist- und Soll-Temperatur je Zone, an/aus, ECO, Bordspannung. **Bedienen:** Ein/Aus und Soll −22 … +10 °C.
- **Wichtig:** Schon der Verbindungsaufbau schaltet eine ausgeschaltete Box wieder ein. Das Panel bleibt deshalb dauerhaft
  verbunden; wer die Box ganz aus haben will, entfernt sie im Panel oder schaltet das Panel-Bluetooth ab.
- ECO/MAX könnte vertauscht angezeigt werden (die Vorlage widerspricht sich da) – bitte melden.
  Protokoll: [docs/protokolle/iceco_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/iceco_ble.md).

### 🧊 Kühlschrank am CI-BUS – Dometic und Thetford *(Beta, seit 0.2.66, ungetestet)*

Der **CI-BUS** (CIVD-Standard) ist ein LIN-Bus (12 V, 19200 Baud), über den in vielen Wohnwagen und Wohnmobilen das
Bordpanel den Kühlschrank bedient. Das Panel hat dafür einen **eigenen Anschluss** – **neben** der Heizung per Kabel
(Truma CP Plus / Combi, Alde). **Beides läuft gleichzeitig**: jedes über eine eigene Schnittstelle (UART) mit eigenen
Pins und einem eigenen LIN-Modul.

| Kühlschrank | Anzeige | Bedienen |
|---|---|---|
| **Dometic RC10 / RCL10.4** (Kompressor) | an/aus, Versorgung (230 V / 24 V / 12 V), Betriebsart, Kühlstufe 1–5, Kompressor läuft, Tür offen, Störung mit Code (W04, W10 …) | an/aus, Kühlstufe 1–5, Normal/Silent/Turbo – nur mit **„Schalten erlauben“** |
| **Dometic RM / RML 10.4T** (Absorber) | an/aus, Energie (Auto/Gas/12 V/230 V, bei Auto die gerade genutzte Quelle), Kühlstufe, Tür offen, Türrahmenheizung, Störung (12-V-Leitung getrennt, kein Gas …) | an/aus, Energie, Kühlstufe 1–5 – nur mit **„Schalten erlauben“** (Belegung aus einer ungeprüften Liste) |
| **Thetford N3000 / N4000 / T2000** (Absorber) | an/aus mit Energiequelle (Auto, Gas, 12 V, 230 V, Nacht), Kühlstufe (T2000 auch Gefrierfach), D+, Netz- und Bordspannung, Störung | nein |

Die Werte erscheinen in der Geräteliste unter **„Dometic“** bzw. **„Thetford“** und lassen sich auf Kacheln legen.
Die **Innentemperatur** meldet keiner dieser Kühlschränke über den CI-BUS (dafür einen Temperaturfühler nehmen).

**Weitere Geräte am CI-BUS:** Am selben Anschluss liest das Panel auf Wunsch auch mit – einzeln
einschalten unter „Weitere Geräte am CI-BUS“, auch ganz ohne Kühlschrank (Gerät „Kein Kühlschrank (nur weitere Geräte)“):

| Gerät | Anzeige (Geräteliste) |
|---|---|
| **Dometic-Wechselrichter** | an/aus, Netz OK, Bypass, Last %, Strom, Eingangsspannung (Skalierung unsicher), Störung mit Grund (Unter-/Überspannung, Überlast, Übertemperatur …) |
| **Dometic-Solarregler** | an/aus, Spannung, Strom, Leistung, Phase (Bulk/MPPT, Absorption, Float, Desulfatierung), reduziert, Sicherung/Fehler |
| **Dometic-Ladegerät** | lädt, Silent, reduziert, Störung, Ladestrom |
| **Dometic-Klimaanlage** | an/aus mit Betriebsart, Lüfter und Schlafmodus (Temperatur nur als Rohwert – die Unterlagen widersprechen sich). **Mitschnitte gesucht**, siehe unten |
| **Truma Aventa / Saphir** (Klima am CI-BUS) | unter **„Truma CI“** und als Klima-Kachel **„Truma Klima (CI-BUS)“**: an/aus, Betriebsart (Lüften/Kühlen/Heizen/Auto), Lüfter, Raumtemperatur, Soll, Licht %, Störung – **bedienbar** mit „Schalten erlauben“ |

Einstellungen und Schutzgrenzen von Wechselrichter und Ladegerät schickt das Panel **bewusst nicht** (umgeht
Schutzfunktionen). Die Dometic-Klimaanlage bleibt nur Anzeige (Unterlagen widersprüchlich). **Thetford läuft nur
allein** am CI-BUS.

> **🎙️ Mitschnitte gesucht – Dometic-Klimaanlage am CI-BUS:** Bei der Dometic-Klimaanlage passen die bekannten
> Unterlagen nicht zusammen (Solltemperatur und Lüfter), deshalb lässt sie sich noch nicht bedienen. Wer eine hat und
> ein LIN-Modul anschließen kann: **[Diagnose-Seite](https://cyclemat.github.io/simple-open-camper/diagnose/)** →
> Bus-Mitschnitt → **CI-BUS** (bis 0.2.65: **LIN** mit **19200 Baud**), RX-Pin des LIN-Moduls angeben, Aufnahme
> starten und dann am Original-Bedienteil bzw. der Fernbedienung **nacheinander** ändern: an/aus, jede Betriebsart,
> jede Lüfterstufe, Solltemperatur in 1-°C-Schritten (z. B. 18 → 22 → 26 °C), Schlafmodus, Licht. Dabei aufschreiben,
> was wann geändert wurde (Uhrzeit oder Reihenfolge), und den Bericht im Discord oder als GitHub-Issue schicken.
> Mithören geht auch, während das Panel den CI-BUS selbst abfragt; ein anderes Bedienteil darf dabei den Bus führen.

**Gerät am Bus erkennen:** Der Knopf unter „Kühlschrank am CI-BUS“ (bzw. serieller Befehl `cibus suchen`) fragt per
LIN-Diagnose, wer am Bus hängt, und zeigt Hersteller, Funktion und Variante – z. B. „Dometic · Kompressor-Kühlschrank
(RC10/RCL10.4)“ oder „Truma · Aventa Comfort“. Das geht nur, wenn kein anderes Bedienteil den Bus führt; nicht jedes Gerät
antwortet darauf.

**Was man braucht:** ein **LIN-Modul** (z. B. das grüne TJA1021-Breakout, [bei Amazon](https://link.amazon/B0iOdFabL)) – dasselbe wie für die
Heizung. Wer Heizung **und** Kühlschrank anschließt, braucht **zwei Module**.

![CI-BUS und Truma-LIN gleichzeitig: zwei LIN-Module am Panel](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/cibus_lin_anschluss.svg)

```
CI-BUS (Kühlschrank)      LIN-Modul 2 (TJA1021)        Panel (ESP32)
CI-BUS ────────────────── LIN              TXD ─────── TX-Pin (UART B)
Masse ─────────────────── GND              RXD ─────── RX-Pin (UART B)
+12 V (Bordnetz) ──────── VBAT             GND ─────── GND
                                           SLP/EN ──── Freigabe-Pin oder fest 3,3 V

Truma / Alde (LIN)        LIN-Modul 1      TXD/RXD ─── TX-/RX-Pin (UART A, Heizung per Kabel)
```

- **Wer führt den Bus?** Gibt es schon ein Bordpanel als Master (Truma CP Plus CI, Hobby, Toptron …), **hört das Panel
  nur mit** (Anzeige ja, Schalten nein) – den Master-Jumper am Modul **offen lassen**. Ist kein anderes Bedienteil da,
  fragt das Panel den Kühlschrank selbst jede Sekunde ab – dann am Modul den **Master-Jumper** bzw. **1 kΩ** zwischen LIN
  und VBAT setzen. Ohne Master zeigt ein Dometic-Kühlschrank **„W04“**.
- Am Dometic-Kühlschrank im Menü die **CI-BUS-Bedienung einschalten** (sonst antwortet er nicht).
- **Nur einen Kühlschrank** am CI-BUS anschließen (Dometic und Thetford melden sich auf derselben Kennung).
- **Einrichten:** Einstellungen → **Gas/Heizung** → **„Kühlschrank am CI-BUS“**: Gerät, Schnittstelle, RX-/TX-Pin und
  Freigabe-Pin (-1 = fest an). Die Schnittstelle muss eine **andere** sein als bei „Heizung per Kabel“ – das Panel
  prüft das. War Thetford früher unter „Heizung per Kabel“ eingerichtet, übernimmt das Panel die Einstellung beim
  ersten Start mit 0.2.66 automatisch; die Heizungs-Schnittstelle ist danach wieder frei.
- **Schalten erlauben** (Dometic RC10, RM/RML und Truma-Klimaanlage): Schalter unter „Kühlschrank am CI-BUS“, mit
  Rückfrage – eine Freigabe für alle schaltbaren Geräte am CI-BUS. Geht nur, wenn
  das Panel selbst Master ist. Das Panel sendet den Befehl wie das Original-Bedienteil (RC10: zweimal mit
  Übernahme-Merker, dann ohne; RM: zweimal, die Uhr des Kühlschranks wird dabei mit der Panel-Uhr gestellt) und prüft am
  gemeldeten Zustand, ob der Kühlschrank ihn übernommen hat – sonst bis zu dreimal, danach Hinweis
  „Kühlschrank hat den Befehl nicht übernommen“. Beim RM schaltet die Wahl einer Energie den Kühlschrank ein.
  Die Truma-Klimaanlage bekommt Betriebsart, Soll, Lüfter und Licht ebenso zweimal und wird am Zustand geprüft.
- **Am Satelliten** *(ab 0.2.66, Beta)*: Derselbe Anschluss geht auch an einem
  [Satelliten](Satelliten) (alle mit „Heizung per Kabel“, nicht die Display-Satelliten). Einrichten in der
  Weboberfläche des Satelliten unter **„Kühlschrank am CI-BUS“** (gleiche Felder wie oben). Am Panel erscheinen die
  Werte unter dem Satelliten, die Truma-Klimaanlage zusätzlich als Klima-Kachel; Schalten, Kühlstufe und Betriebsart
  gehen vom Panel aus. „Schalten erlauben“ wird am Satelliten gesetzt. Am **ESP32-C3/C6** gibt es nur eine freie
  serielle Schnittstelle (UART1) – Heizung per Kabel und CI-BUS gehen dort nur einzeln; ESP32 und ESP32-S3 schaffen
  beides. Panel und Satellit zeigen den Satelliten-Kühlschrank auf den Nummern 141–158 (Truma CI 193–199).
- **Fehlersuche:** serieller Befehl `cibus` (Einstellung, Stand, letzter Rohzustand; am Satelliten genauso, dazu
  `cibus suchen`) und auf der
  **[Diagnose-Seite](https://cyclemat.github.io/simple-open-camper/diagnose/)** → Bus-Mitschnitt → **CI-BUS** (RX-Pin des
  LIN-Moduls angeben): zeigt jede Kennung mit Prüfsumme und Bedeutung, auch LIN-Diagnose-Anfragen und -Antworten.
  Über so einen Mitschnitt – vor allem von einem Dometic RM/RML beim Umschalten am Kühlschrank oder von einem
  Wechselrichter/Solarregler mit Vergleichswerten – freuen wir uns.
- Protokollwissen: Dometic RC10 aus Morett85/esphome-dometic-cibus und toluen-kodekrets/esphome-dometic-rc10 (beide
  MIT), Absorber und Thetford nur als Wissen aus GPL-Projekten, weitere Dometic-Geräte und Truma-Klima aus gesammelten
  Protokollbeschreibungen (ungeprüft), eigene Umsetzung:
  [docs/protokolle/cibus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/cibus.md).

---

← Zurück zur [Startseite](Home)
