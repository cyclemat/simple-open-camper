# Truma Combi direkt ohne CP Plus (Anleitung, Beta)

**Einstellungen → Gas/Heizung → [Heizung](Heizung)**

### 🔥 Truma Combi direkt – ohne CP Plus *(Beta, ungetestet)*

*(Beta, an einer echten Combi noch ungetestet – Rückmeldungen sehr willkommen, gern als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues))*

Hier **ersetzt das Panel das CP Plus**: Es ist selbst der „Master“ auf dem LIN-Bus und steuert die Combi direkt –
Raumheizung, Warmwasser, Gebläse (Eco/Hoch) und Energieart, dazu Raum- und Wassertemperatur, Spannung, Brennerstatus und
Störungen. Gedacht für Fahrzeuge **ohne CP Plus** oder wenn das Panel das einzige Bedienteil sein soll. Zwei Varianten:
**Combi Gas** und **Combi D (Diesel)**. Wer das CP Plus behalten will, nimmt stattdessen
[Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN) (dort meldet sich das Panel als iNet Box an).

**Combi ab 2018** (Gas und Diesel, neuere Steuerplatine) *(Beta, ab Firmware 0.2.26)*: Diese Combis verstehen ganz
andere Befehle als die älteren. Das Panel fragt beim Start, welche Combi dran ist, und stellt sich selbst darauf ein –
in der Weboberfläche ändert sich nichts, unter „Combi direkt“ steht dann „Truma Combi ab 2018 (direkt)“. Geprüft ist
bisher nur an einer einzelnen Combi-Gas-Steuerplatine (2018): Erkennung, Raum-/Wassertemperatur, Spannung, Zustände und
Fehlernummer (z. B. „Störung, Code 504“). Ob die Combi die Befehle (Heizen, Boiler, Lüften) annimmt, ist **noch nicht
an einer kompletten Heizung getestet**; der Boiler-Boost läuft bei diesen Combis in der Heizung selbst. Wie sich eine
verriegelte Störung zurücksetzen lässt, ist bei der Combi ab 2018 ebenfalls noch offen.

> **Grundlage und Dank:** Den Master-Betrieb hat **[olivluca/TruMinus](https://github.com/olivluca/TruMinus)**
> ausgearbeitet (an einer Combi D erprobt; die Gas-Variante ist auch dort ungetestet). Simple Open Camper nutzt nur das
> Protokollwissen daraus, der Code ist eine eigene Umsetzung (das Original steht unter GPL-3.0).

> ⚠️ **Wichtig:** Auf einem LIN-Bus darf es nur **einen** Master geben. **Das CP Plus muss abgesteckt sein.** Hört das
> Panel vor dem Senden ein anderes Bedienteil auf dem Bus, bleibt es stumm und meldet das. Eingestellt wird – wie beim
> CP Plus – **nur in der Weboberfläche**, nicht am Display.

**Was man braucht**
- Panel-Firmware ab **0.2.24** (in allen Panel-Firmwares mit LIN, ab Werk aus).
- Einen **LIN-Transceiver** (TJA1020/TJA1021-Modul, [bei Amazon](https://link.amazon/B0iOdFabL); MCP2025 sinngemäß) – den LIN-Bus **nie direkt** an den ESP32.
- Ein RJ12-Kabel (6P6C) zur Combi.

![Anschlussplan Truma Combi direkt](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_combi_direkt.svg)

**1. Transceiver als Master anschließen**

| Transceiver | Anschluss |
|---|---|
| VBAT / VS | **+12 V** Bordnetz (mit Sicherung) |
| GND | Fahrzeugmasse **und** GND des Panels |
| LIN | LIN-Leitung zur Combi (Schritt 2) |
| RXD | **RX-Pin** des Panels (Pull-up 4,7 kΩ nach 3,3 V, auf fertigen Modulen meist schon drauf) |
| TXD | **TX-Pin** des Panels |
| SLP / NSLP (MCP2025: CS) | **3,3 V** oder einen GPIO als **Freigabe-Pin** |
| Brücke „Master“ / 1 kΩ | **schließen bzw. einsetzen** – hier ist das Panel der Master (siehe unten: grünes TJA1021-Modul) |

**Grünes TJA1021-Modul** (Klemmen links **GND · LIN · INH · 12V**, rechts **GND · RX · SLP · TX**): Es hat keinen
Master-Jumper – für den Master-Betrieb einfach die Klemmen **INH und LIN mit einem Draht verbinden**. Auf der Platine sitzen
dafür schon ein 1-kΩ-Widerstand („01B“) und eine Diode. Prüfen ohne Strom: Widerstand zwischen INH und LIN messen (beide
Richtungen) – einige hundert Ω bis ca. 1 kΩ in einer Richtung = Abschluss vorhanden. Ist beides „offen“, **1 kΩ + Diode
(z. B. 1N4148, Ring Richtung LIN) von 12V nach LIN** nachrüsten. Für den CP-Plus-Betrieb **INH frei lassen**.

Die Pins sind dieselben wie beim CP Plus (Tabelle unter [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN)),
z. B. CrowPanel P4: UART1-Buchse, RX GPIO 48, TX GPIO 47.

**2. LIN-Leitung zur Combi**
- RJ12-Buchse an der **Combi**: **Pin 3 = LIN**, **Pin 5 = Masse**. Das **CP Plus abstecken** (bzw. gar nicht erst anschließen).

**RJ12-Belegung am Truma-Bus**

![RJ12-Belegung](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/rj12_truma.svg)

| Pin | Belegung | Anschluss |
|---|---|---|
| 1, 2, 4, 6 | – | nicht anschließen |
| **3** | **LIN** | an **LIN** am Transceiver |
| **5** | **Masse (GND)** | an **GND** am Transceiver |

- **Zählweise:** Stecker mit den **Kontakten zu dir**, **Rastnase weg von dir**, **Kabel nach unten** – dann ist **Pin 1
  links**. In der Buchse spiegelbildlich.
- **Keine 12 V an der Buchse** – der Transceiver bekommt seine 12 V aus dem Bordnetz (mit Sicherung).
- ⚠️ **Gedrehte Kabel:** Viele RJ12-Telefonkabel sind gedreht (Pin *n* → Pin *7 − n*). Am anderen Ende liegt LIN dann
  auf **Pin 4** und Masse auf **Pin 2**. Ein gerades (1:1) Kabel nehmen oder am Gerät messen.
- **Vor dem Anschließen messen:** Pin 5 ↔ Karosserie = Durchgang; Pin 3 ↔ Pin 5 = etwa Bordspannung in Ruhe, schwankt
  bei Datenverkehr.

**3. In der Weboberfläche einschalten**
- Weboberfläche → **Einstellungen (Zahnrad) → Gas/Heizung** → **„Heizung am LIN-Bus“**.
- **Heizung: Truma Combi direkt (ohne CP Plus, Beta)** wählen, darunter **Combi Gas** oder **Combi D (Diesel)**.
- **Schnittstelle**, **RX-Pin**, **TX-Pin** und ggf. **Freigabe-Pin** prüfen. Wirkt sofort, ohne Neustart.
- Nach dem Einschalten (und nach jedem Neustart des Panels) ist die Heizung **aus** – eingeschaltet wird nur auf Befehl.

**4. Kontrolle – was die Anzeige bedeutet** (Zeile unter „Combi direkt“)

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| „Warte auf die Combi …“ | das Panel sendet, die Combi hat noch nicht geantwortet | kurz warten |
| „Keine Antwort von der Combi (LIN)“ | es kommt nichts zurück | **RX und TX tauschen**, 12 V und Masse am Transceiver, Master-Brücke, RJ12 Pin 3/5 prüfen |
| „Am LIN-Bus sendet schon ein Bedienteil (CP Plus?) – bitte abstecken“ | ein anderer Master ist am Bus | CP Plus abstecken – das Panel sendet erst, wenn der Bus frei ist |
| „Störung auf dem LIN-Bus – ist noch ein CP Plus angeschlossen?“ | die eigenen Rahmen kommen verfälscht zurück | CP Plus ab? Leitung prüfen |
| „OK“ | verbunden | fertig |
| „Störung – in der Weboberfläche zurücksetzen“ / „Störung, Code …“ | die Combi meldet eine Störung | Ursache beheben ([Truma-Fehler im Klartext](Truma-Fehlertexte)), dann **„Störung zurücksetzen“** |
| „Warnung, Code …“ (Combi ab 2018) | die Combi meldet eine Warnung, sie läuft weiter | Ursache prüfen (z. B. Spannung, Fenster) |

**5. Bedienen**
- Gleiche Heizungskachel wie beim CP Plus (Gerät „Truma CP Plus“ im Editor) – Antippen öffnet:
  - **Heizung** an/aus, Raumtemperatur 5–30 °C, **Eco/Hoch**
  - **Lüften** *(Beta, ungetestet)*: nur Umluft, Raumheizung aus, **Stufe 1–10** mit den Pfeilen (wie „Vent“ am CP Plus)
  - **Boiler**: Aus, Eco 40 °C, Heiß 60 °C, **Boost** (bis 40 min bzw. bis das Wasser warm ist; die Raumheizung ruht,
    bis das Wasser 50 °C hat, danach weiter mit „Heiß“)
  - **Energie**: Gas, Mix 900/1800 W, Elektro 900/1800 W (Elektro nur bei der Combi E)
- **„Störung zurücksetzen“** (Weboberfläche bzw. Heizungsseite, lang drücken): Combi aus, 10 s Ruhe auf dem Bus – das setzt
  die Störung zurück, danach läuft sie wie eingestellt weiter.
- Tipp: Im Editor eine Seite auf **„Ganze Seite: Heizung“** stellen – dort stehen zusätzlich Brennerstatus, Frostschutz,
  230 V und der Zustand der Combi.

- **Entkoken (nur Combi D)** *(Beta, ungetestet)*: Im Heizungsfenster (Kachel antippen) bzw. in der Weboberfläche
  **„Entkoken (45 min)“** – nach Bestätigung läuft die Combi D **45 Minuten mit Diesel auf Stufe „Hoch“ bei 30 °C** und
  schaltet sich danach aus. Gegen Ablagerungen im Brenner nach viel Betrieb mit kleiner Leistung. Abbrechen jederzeit
  („Abbrechen“ bzw. Heizung aus). Startet das Panel währenddessen neu, schaltet es die Heizung danach aus. Bei der
  Combi D E wird vorher auf reinen Dieselbetrieb umgestellt. Fenster oder Dachluke öffnen, wenn es zu warm wird.

**Gut zu wissen**
- Nach dem Ausschalten sendet das Panel noch 20 s weiter (sonst würde die Combi beim Abschalten den Boiler anwerfen).
- Fehlt das Panel (Strom weg, Neustart), bekommt die Combi keine Befehle mehr – wie bei einem abgesteckten CP Plus.
- Es läuft immer nur **eine** Heizung am LIN-Bus (CP Plus, Combi direkt **oder** Alde).

---

← Zurück zu [Heizung](Heizung)
