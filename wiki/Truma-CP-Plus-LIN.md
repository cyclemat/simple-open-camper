# Truma CP Plus am LIN-Bus (Anleitung)

**Einstellungen → Gas/Heizung → [Heizung](Heizung)**

### 🔥 Truma CP Plus am LIN-Bus

*(Beta – an einem echten CP Plus getestet: Anmeldung und Bedienung funktionieren, Befehle brauchen einen Moment.
Rückmeldungen gern in [Issue #5](https://github.com/cyclemat/simple-open-camper/issues/5))*

> **Nur eine „iNet Box“ am LIN-Bus:** Hängt zusätzlich eine echte iNet Box am selben Bus, antworten beide auf dieselben
> Anfragen und stören sich (das Panel zeigt dann zwischendurch „Warte auf Anmeldung …“). Eine echte Box lieber per
> [Bluetooth](Truma-iNet-Box) ans Panel holen.

Das Panel hängt per Kabel am LIN-Bus der Truma-Heizung und meldet sich am **CP Plus als „iNet Box“** an. Danach zeigt
es Raum- und Wassertemperatur, Betriebszustand und Störungen und schaltet Heizung, Warmwasser und Energieart
(Gas/Mix/Elektro) – ohne Truma-App und ohne Cloud. Das CP Plus bleibt Master und weiter voll bedienbar.

> **Grundlage und Dank:** Das Truma-LIN-Protokoll haben andere entschlüsselt – ohne diese Projekte gäbe es das hier
> nicht. Original: **[danielfett/inetbox.py](https://github.com/danielfett/inetbox.py)** (Raspberry Pi/Python) und
> **[Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox)** (ESP32/ESPHome),
> beide aufbauend auf **[muccc/WomoLIN](https://github.com/muccc/WomoLIN)**. Simple Open Camper nutzt nur das
> Protokollwissen daraus, der Code ist eine eigene Umsetzung (die Originale stehen unter GPL-3.0). Wer nur Home Assistant
> will, ist mit dem ESPHome-Projekt bestens bedient.

> ⚠️ **Wichtig:** Die LIN-Heizung wird **nur in der Weboberfläche** eingeschaltet und eingestellt (Browser am Handy
> oder PC → Adresse des Panels), **nicht am Display**. Die Einstellungen am Display zeigen nur den Status der Heizung.

**Was man braucht**
- Panel-Firmware ab **0.2.23** – CP Plus ist in **allen** Panel-Firmwares enthalten (ab Werk aus), kein eigener Build
  nötig. Update über die Weboberfläche oder den [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/),
  die Einstellungen bleiben.
- Einen **LIN-Transceiver**, z. B. ein fertiges TJA1020/TJA1021-Modul ([bei Amazon](https://link.amazon/B0iOdFabL); MCP2025 geht sinngemäß). Den LIN-Bus **nie direkt**
  an den ESP32 – dort liegen 12 V.
- Ein RJ12-Kabel (6P6C) oder einen RJ12-Verteiler für den Truma-Bus.

![Anschlussplan CP Plus am LIN-Bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_cpplus.svg)

**1. Transceiver anschließen**

| Transceiver | Anschluss |
|---|---|
| VBAT / VS | **+12 V** Bordnetz (mit Sicherung) |
| GND | Fahrzeugmasse **und** GND des Panels |
| LIN | LIN-Leitung zum Combi (Schritt 2) |
| RXD | **RX-Pin** des Panels (offener Ausgang: Pull-up 4,7 kΩ nach 3,3 V, auf fertigen Modulen meist schon drauf) |
| TXD | **TX-Pin** des Panels |
| SLP / NSLP (MCP2025: CS) | **3,3 V** – sonst schläft der Transceiver. Oder an einen GPIO und diesen als **Freigabe-Pin** eintragen |
| Brücke „Master“ / 1 kΩ | **offen lassen** – beim CP Plus ist das CP Plus der Master (grünes TJA1021-Modul: **INH frei lassen**) |

Welche Pins am Panel:

| Panel | Anschluss | RX | TX | Vorbelegt |
|---|---|---|---|---|
| CrowPanel P4 7" / 9" / 10,1" | **UART1-Buchse**: Pin 1 RX, Pin 2 TX, Pin 3 3,3 V (passt für SLP), Pin 4 GND | GPIO 48 | GPIO 47 | ja (UART2) |
| CrowPanel P4 5" | UART-Buchse (DIP-Schalter auf „UART“) | GPIO 48 | GPIO 47 | ja (UART2) |
| Waveshare 7B | UART-Stiftleiste (Schalter auf „UART“) | GPIO 15 | GPIO 16 | ja (UART2) |
| Rundes Panel 1,46" | I²C-Buchse J36 (SDA/SCL) – Pegel vorher messen | GPIO 38 | GPIO 39 | ja (UART1) |
| andere Panels | freie GPIOs (siehe [Board-Infos](Board-Infos)) | frei wählbar | frei wählbar | nein |

**2. LIN-Leitung zur Heizung**
- RJ12-Buchse am **Combi**: **Pin 3 = LIN**, **Pin 5 = Masse**. Oder mit einem RJ12-Verteiler zwischen Combi und CP Plus
  einschleifen – das CP Plus bleibt angeschlossen.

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

**3. In der Weboberfläche einschalten** (nicht am Display – dort gibt es diese Einstellung nicht)
- Weboberfläche des Panels im Browser öffnen (die IP-Adresse steht am Display unter Einstellungen → Info) → **Einstellungen (Zahnrad) → Gas/Heizung** → ganz unten **„Heizung am LIN-Bus“**.
- **Heizung: Truma CP Plus** wählen.
- **Schnittstelle** (UART1, UART2 …), **RX-Pin**, **TX-Pin** und ggf. **Freigabe-Pin (SLP/EN)** prüfen bzw. eintragen
  (-1 = nicht benutzt). Jede Änderung wirkt **sofort**, ohne Neustart und ohne neue Firmware.
- **Heizung am CP Plus** *(ab 0.2.29)*: welche Combi verbaut ist – Combi, Combi E, Combi D oder Combi D E. Ohne
  Elektro-Heizstab blendet die Bedienung Mix und Elektro aus, bei Diesel heißt der Knopf „Diesel“ statt „Gas“.
  Ab Werk „Nicht angegeben“ = alle Energiearten wie bisher.

**4. Am CP Plus anmelden**
- Am CP Plus einmal **PR SET → Init** ausführen (Menü mit dem Drehknopf). Das CP Plus sucht dann neue Geräte und meldet
  das Panel als iNet Box an. Das dauert bis zu einer Minute.

**5. Kontrolle – was die Anzeige bedeutet** (gleiche Seite; die Zeile unter „CP Plus“)

| Anzeige | Bedeutung | Was tun |
|---|---|---|
| grün „Schnittstelle läuft“ (unter der Auswahl) | Schnittstelle und Pins sind eingerichtet | – |
| rot: „… nutzt schon RS485“, „… Hobby“, „… Votronic“, „… Zigbee-Modul“ | Schnittstelle oder Pins sind schon belegt | andere Schnittstelle/Pins wählen |
| rot: „Diese Pins gibt es nicht oder sie sind doppelt“ | ungültige Pins | Pins prüfen |
| „Keine Verbindung zum CP Plus (LIN)“ | am RX-Pin kommt nichts an | **RX und TX tauschen** (in der Weboberfläche), 12 V und Masse am Transceiver, SLP auf 3,3 V, RJ12 Pin 3/5 prüfen |
| „Warte auf Anmeldung – am CP Plus „PR SET“ > Init ausführen“ | der Bus läuft, das CP Plus kennt das Panel noch nicht | am CP Plus **PR SET → Init** |
| „Warte auf Status …“ | angemeldet, der erste Status kommt gleich | kurz warten |
| „OK“ | verbunden | fertig |
| „Störung, Code …“ | die Heizung meldet eine Störung | **„Was bedeutet das?“** tippen ([Truma-Fehler im Klartext](Truma-Fehlertexte)) oder Code in der Truma-Anleitung nachsehen |

**6. Bedienen**
- Im Editor erscheint die Heizung als Gerät **„Truma CP Plus“** – aufs Panel ziehen. Antippen öffnet Raumtemperatur
  (5–30 °C), Modus (Eco/Hoch/Boost), Warmwasser (Aus/Eco 40 °C/Heiß 60 °C/Boost) und Energieart (Gas, Mix, Elektro
  900/1800 W).
- **Klimaanlage (Aventa, Saphir) am CP Plus** *(seit 0.2.28, Beta, an keiner Klimaanlage getestet)*: Meldet das CP
  Plus eine Klimaanlage, erscheint im Editor zusätzlich das Gerät **„Klima“** (Truma Klima (CP Plus)) mit eigener
  Kachel (Schneeflocke). Antippen: Klima ein/aus, Modus **Lüften / Kühlen / Heizen / Auto**, Solltemperatur
  16–31 °C (ganze Grad), Lüfter **Niedrig / Mittel / Hoch / Nacht / Auto** (im Auto-Modus immer Auto). Der Boiler
  bleibt dabei, wie er ist. Kein zusätzliches Kabel – dieselbe LIN-Leitung. Die Klimaanlage muss am CP Plus
  angemeldet sein (PR SET → Init).
  - *Ab 0.2.41:* Eine Lüfterstufe bei ausgeschalteter Klimaanlage schaltet **Lüften** ein; „Auto“ beim Lüfter schaltet
    den Auto-Modus ein (wie in der Truma-App).
  - **Aventa-Licht** *(ab 0.2.41, Beta)*: dimmbare Kachel „Aventa-Licht“ (Stufe 1–5 = 20–100 %), auch in Regeln.
  - **Klimaautomatik des CP Plus** *(ab 0.2.41, Beta)*: Ist im Servicemenü des CP Plus **ACC = ON**, regelt das CP Plus
    Heizung und Klimaanlage selbst („AUTO“). Meldet das CP Plus sie, erscheint die zusätzliche Kachel **„Truma
    Klimaautomatik (CP Plus)“**: ein/aus und Soll **18–25 °C**.
  - Heizung und Klimaanlage laufen beide über das CP Plus – das Panel arbeitet dabei **als iNet Box**. Deshalb:
    **keine echte iNet Box gleichzeitig** am LIN-Bus (beide würden antworten). Bei **Combi direkt** (Panel ersetzt das
    CP Plus) gibt es keine Klimaanlage.
  - **Aventa ohne CP Plus?** Dafür fehlt noch die Sprache zwischen CP Plus und Aventa. Wer eine Aventa am CP Plus hat,
    kann mit dem [LIN-Mitschnitt-Assistenten](Truma-LIN-Mitschnitt) helfen, sie zu entschlüsseln *(ab 0.2.41)*.
- **Zeitschaltung** *(seit 0.2.28, Beta)*: In der Weboberfläche unter **Gas/Heizung → CP Plus** die Zeitschaltung
  des CP Plus ein- und ausschalten: Start, Stopp, Raumtemperatur (oder aus), Stufe Eco/Hoch/Boost und Boiler. Das CP Plus
  heizt dann jeden Tag in diesem Zeitraum. Dafür muss seine Uhr stimmen.
- **CP Plus C3** *(seit 0.2.28, Beta)*: Die Anmeldung klappt jetzt auch, wenn das Bedienteil schläft. Das C3 braucht
  dafür bis zu 20 Sekunden. Die Uhrzeit stellt das Panel am C3 nicht, weil das C3 sie nicht annimmt.
- **Combi 6 (H5.00.00):** Den einmaligen Fehlwert 31,1 °C / 50 °C nach dem Aufwachen des Busses blendet das Panel aus;
  0,0 °C bei Raum und Wasser gilt als „noch keine Daten“.
- Die **Uhrzeit** stellt das Panel 30 Sekunden nach der Anmeldung und danach einmal am Tag am CP Plus nach (Knopf
  „Uhr ans CP Plus“ in den Einstellungen).
- Ausschalten: **Heizung: Aus** – das Panel gibt die Pins sofort wieder frei.

**Gut zu wissen**
- Es läuft immer nur **eine** Heizung am LIN-Bus (CP Plus **oder** Alde). Für Alde siehe [Alde](Heizung-Alde).
- Alle Quellen und Lizenzen: [Protokoll & verwandte Projekte](Quellen-und-Lizenzen).
- Fehlersuche: im Panel-Log stehen „CP Plus: LIN auf UARTx (RX …, TX …)“ und ggf. Prüfsummenfehler.

---

← Zurück zu [Heizung](Heizung)
