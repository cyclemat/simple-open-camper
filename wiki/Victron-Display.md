# Victron Edition (eigene Firmware)

**Gehört zu [Victron](Victron)** · eigene Firmware für das [CYD](Board-CYD) · seit 0.2.68 Teil dieses Projekts

## 📟 Victron Edition (eigene schlanke Firmware)

Für alle, die nur **Victron, Gas und Akkus** sehen wollen, gibt es die **Simple Open Camper – Victron Edition**:
eine schlanke Firmware für das 2,8"-Display ESP32-2432S028R („Cheap Yellow Display“, CYD-ESP32-2.8, rund 15 €). Sie
läuft **allein, ohne Panel**: Cerbo GX per WLAN, Victron-Geräte, Gas, Akkus und Power Stations per Bluetooth – alles
als Kacheln. **Deutsch oder Englisch.**

- **⚡ [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)** – im Browser (Chrome/Edge am PC/Mac)
  aufspielen: Bereich „Satelliten und Zubehör“ → **Victron-Display CYD 2,8"**, Sprache dort wählen
- Fertige Dateien: [`release/`](https://github.com/cyclemat/simple-open-camper/tree/main/release) –
  `victron-display-cyd.bin` (komplett) und `ota/victron-display-cyd.bin` (Update)
- Selbst bauen: Umgebungen `satellite-cyd-victron` (Deutsch) und `satellite-cyd-victron-en` (Englisch)

> **Alles in einem Projekt (seit 0.2.68):** Die Victron Edition hatte bis 0.2.60 ein eigenes Repository
> („simply-open-camper-victron-beta“) mit eigenem Flasher. Das ist zusammengelegt – Firmware, Flasher, Anleitung und
> Fehlermeldungen laufen jetzt hier, mit derselben Versionsnummer wie die Panels. Displays von dort einfach im
> Online-Flasher mit **„Nur Firmware“** aktualisieren (Einstellungen bleiben) oder die Update-Datei in der
> Weboberfläche hochladen.
>
> **Waveshare 7":** Die frühere eigene Victron-Firmware für das Waveshare 7" gibt es nicht mehr als fertige Datei.
> Dort die normale Panel-Firmware [Waveshare 7" (7B)](Board-Waveshare-7B) nehmen – sie kann alles der Victron Edition
> und mehr.

> ⚠️ **Der Speicher des CYD ist voll.** Das CYD (ESP32 ohne PSRAM) ist mit den jetzigen Funktionen am Limit – mit
> Cerbo GX und einem Bluetooth-Akku bleiben im Betrieb unter 30 KB Arbeitsspeicher frei. **Neue Funktionen kommen
> deshalb nicht mehr aufs CYD**, es bekommt weiter Fehlerbehebungen. Wer mehr will: ein [Panel](Panels-und-Voraussetzungen),
> z. B. das Freenove 2,8" Touch (ESP32-S3 mit 8 MB PSRAM, gleiche Größe, *Beta*).

## ✨ Was es kann

Funktionen mit *(Beta)* sind eingebaut, aber **noch nicht an echter Hardware getestet**.

| | |
|---|---|
| 🔋 **Cerbo GX** (optional) | Batterie, Solar (Summe und jeder Laderegler einzeln), Netz/Landstrom, Ladegerät, Wechselrichter, DC-DC-Lader (Orion XS/Smart), Lichtmaschinenregler, DC-System – per MQTT im WLAN, der GX wird automatisch gefunden. Mehr: [Cerbo GX](Victron-Cerbo-GX) |
| 📶 **Victron Bluetooth** | SmartSolar, SmartShunt/BMV, Orion/DC-DC, Blue Smart/Phoenix Smart Ladegeräte, Phoenix Inverter Smart *(Beta)* – „Instant Readout“, auch ganz ohne Cerbo. Mehr: [Victron per Bluetooth](Victron-Bluetooth) |
| 🔥 **Truma LevelControl** | Füllstand der Gasflaschen (%, kg, Akku des Sensors) per Bluetooth, bis zu 4 Sensoren. Mehr: [Truma LevelControl](Gas-Truma-LevelControl) |
| 🛢️ **Mopeka** | Gasflaschen und Tanks per Bluetooth (Pro Check, Pro Plus, Pro Check Universal/H2O, Pro-200, TD40/TD200, Lippert BottleCheck, Check Standard/XL), bis zu 4 Sensoren. Mehr: [Mopeka](Gas-Mopeka) |
| ⚖️ **Senso4s** | Gasflaschen-Waage Basic/Plus per Bluetooth – Füllstand in % und kg – **von Nutzer getestet**. Mehr: [Senso4s](Gas-Senso4s) |
| 💧 **Simarine STRx** *(STR1 getestet, STR2/STR3 Beta)* | Tanksensoren STR1/STR2/STR3 per Bluetooth-Broadcast – offen oder mit dem Schlüssel aus der Simarine-App. Mehr: [Simarine](Gas-Simarine) |
| 💧 **SuperSense** *(Beta)* | Tankmodul „SSBT…“ (bis 4 Tanksensoren) per Bluetooth |
| 🔋 **Akkus per Bluetooth** | Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES (Beta), JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer: Ladezustand, Spannung, Strom, Temperatur, Zellen – nur lesen. Mehr: [Akkus](Akkus) |
| ☀️ **Renogy per Bluetooth** | Laderegler (Rover/Wanderer/Adventurer mit BT-1/BT-2), DC-DC-Lader, Wechselrichter, Smart Shunt 300 – nur lesen |
| 🔌 **Power Stations** *(ungetestet)* | Bluetti, Allpowers, Anker SOLIX, EcoFlow: Ladezustand, Leistung rein/raus – AC- und DC-Ausgang schaltbar |
| 🎛️ **MultiPlus steuern** | Netzstrom-Begrenzung (− / +) und Schalter (Ein, Aus, Nur Laden, Nur Wechselrichter); eigenständige Ladegeräte: Begrenzung und Ein/Aus |
| 🔌 **Orion bedienen** *(Beta)* | Orion XS / Orion Smart ein- und ausschalten und den Ladestrom (max.) einstellen – per Bluetooth (PIN aus VictronConnect) oder über den Cerbo GX (Ein/Aus) |
| 🔌 **Phoenix Inverter bedienen** *(Beta)* | Phoenix Inverter Smart Ein / Aus / ECO – per Bluetooth (PIN aus VictronConnect) |
| 🔥 **Dieselheizung** *(Beta)* | Vevor/Hcalory (AirHeaterBLE), HeaterCC/AirHeater – an/aus, Stufe/Temperatur, Fehler; bedienbar in der Weboberfläche. Mehr: [Dieselheizung](Heizung-Diesel) |
| 🧊 **Kühlbox** *(Beta)* | Alpicool, IceCube/Plug-in Festivals, Bodega u. a. – Ist/Soll je Zone; bedienbar in der Weboberfläche. Mehr: [Kühlbox](Kuehlbox) |
| 📡 **BTHome** *(Beta)* | Shelly BLU (Tür, Bewegung, Taster, H&T), Xiaomi mit pvvx-Firmware u. v. a. – auch verschlüsselt. Mehr: [BTHome](Sensor-BTHome) |
| 🌡️ **Ruuvi und SwitchBot** *(Beta)* | Ruuvi Tag / Ruuvi Air, SwitchBot Meter / Meter Plus / Outdoor Meter: Temperatur, Luftfeuchte, Batterie. Mehr: [Ruuvi und SwitchBot](Sensor-Ruuvi-SwitchBot) |
| 💡 **Shelly per Bluetooth** *(Beta)* | Shelly Plus/Pro/Gen3/Gen4 schalten ohne WLAN (bis 8 Geräte); Plus Uni mit Spannung, Temperatur, Feuchte und Eingängen – ab Werk aus. Mehr: [Shelly per Bluetooth](Shelly-Bluetooth) |
| 📐 **Wasserwaage** *(Beta)* | wie schief Wohnwagen oder Reisemobil stehen und was zu tun ist – Sensor MPU-6050 am Stecker CN1 oder Ruuvi Tag (siehe unten) |
| 🧩 **Nur echte Werte** | Kacheln entstehen automatisch – nur für Geräte, die wirklich Werte liefern. Keine leeren Kacheln |
| 🚦 **Ampel-LED** | Die RGB-LED auf der Rückseite zeigt Batterie oder Gas: bis 10 % rot, bis 50 % orange, darüber grün |
| 👆 **Bedienung** | 4 oder 2 Kacheln pro Seite, Wischen zum Blättern, lange drücken zum Bedienen, Dimmen nach Wunsch |
| 🌐 **Weboberfläche** | WLAN, Cerbo, Bluetooth-Geräte, Reihenfolge und Namen der Kacheln, Helligkeit, Firmware-Update |
| 🔒 **Sicher eingerichtet** | Einrichtungsseite öffnet sich von selbst, eigenes Zugangspasswort ist Pflicht |

## 🛒 Hardware

Nur ein Board, keine Verkabelung: **ESP32-2432S028R** („Cheap Yellow Display“, CYD) – ESP32 mit 2,8"-Display 320×240
und resistivem Touch, Micro-USB. Strom über USB (5 V) aus dem Bordnetz, z. B. mit einem USB-Einbau-Lader.
Bezugsquelle: [ESP32-2432S028R bei Amazon](https://link.amazon/B00jjmvuF). Pins und Varianten: [CYD](Board-CYD).

## 🔑 Die zwei Passwörter

| | Wofür | Ab Werk | Ändern |
|---|---|---|---|
| **Zugangspasswort** | Anmelden an der Weboberfläche (Einstellungen ändern) | `panelsat` – **muss beim ersten Öffnen geändert werden** | Weboberfläche → „Zugangspasswort ändern“ |
| **WLAN-Passwort** | Verbinden mit dem Einrichtungs-WLAN „SOC-Victron-…“ | `panelsat`, eingeschaltet | Weboberfläche → Einrichtungs-WLAN: eigenes Passwort oder ganz ausschalten (offenes WLAN) |

Die beiden sind **unabhängig**: Wer das Zugangspasswort ändert, ändert das WLAN-Passwort nicht. Auch bei offenem
Einrichtungs-WLAN kann ohne Zugangspasswort niemand etwas einstellen.

## 🚀 Erste Einrichtung

1. **Firmware aufspielen** (siehe unten).
2. Am Handy oder Laptop mit dem WLAN **SOC-Victron-XXXXXX** verbinden – WLAN-Passwort ab Werk **`panelsat`**.
3. Die **Einstellungsseite öffnet sich von selbst** (wie bei einem Gast-WLAN). Falls nicht: im Browser
   **http://4.3.2.1/** öffnen. Meldet das Handy „kein Internet“, trotzdem verbunden bleiben.
4. **Eigenes Zugangspasswort vergeben:** Standardpasswort `panelsat` eingeben, neues Zugangspasswort
   (mindestens 8 Zeichen) zweimal eingeben. Damit meldest du dich künftig an der Weboberfläche an.
5. Optional unter **Einrichtungs-WLAN**: eigenes WLAN-Passwort setzen oder den Passwortschutz ausschalten.
6. **WLAN eintragen:** „Netze suchen“, Netz antippen, Passwort eingeben, Speichern. Das kann das eigene WLAN des
   Cerbo GX sein („venus-…“) oder das WLAN im Fahrzeug/zuhause, in dem der Cerbo hängt.
7. Danach erreichst du die Weboberfläche im WLAN unter **http://soc-victron-xxxxxx.local/** oder über die IP-Adresse:
   am Display von oben nach unten wischen (oder die Kachel „Einrichten“ antippen) – dann stehen Name, WLAN und
   Adresse groß auf dem Bildschirm.

Ohne WLAN-Verbindung öffnet das Display nach 30 Sekunden wieder sein Einrichtungs-WLAN.

### Cerbo GX verbinden (optional)

1. Am Cerbo GX: *Einstellungen → Dienste → MQTT im LAN (Klartext)* einschalten.
2. In der Weboberfläche bei **Cerbo GX**: „Cerbo GX verwenden“ einschalten und speichern.
3. „Automatisch suchen“ findet den GX unter 172.24.24.1 (eigenes WLAN des Cerbo), am Router (Gateway) oder als
   `venus.local` / `einstein.local`. Alternativ die Adresse von Hand eintragen.
4. Alles, was der GX liefert, erscheint automatisch als Kachel.

Ab Werk ist der Cerbo **aus** – wer nur Bluetooth-Geräte hat, braucht ihn nicht.

### Victron-Geräte per Bluetooth

1. In der Weboberfläche bei **Victron per Bluetooth**: „Geräte suchen“ (3 Minuten).
2. Gefundenes Gerät „Hinzufügen“ und den **Schlüssel** eintragen. Den findest du in VictronConnect:
   *Gerät → Einstellungen (Zahnrad) → ⋮ → Produktinfo → Instant Readout → Details anzeigen → Verschlüsselungsschlüssel*.
3. Sobald das erste Paket ankommt, erscheint die Kachel.

Bluetooth startet erst, wenn ein Gerät eingerichtet ist oder gesucht wird.

### Gas: Truma LevelControl, Mopeka, Senso4s

- **Truma LevelControl:** Truma-App schließen (der Sensor spricht immer nur mit einem Gerät). Bei **Truma
  LevelControl** „Sensoren suchen“, am Sensor kurz die Taste drücken (LED blinkt), „Hinzufügen“ und benennen.
  Gemessen wird alle 10 Minuten (einstellbar 2–240) oder per „Jetzt messen“.
- **Mopeka:** Bei **Mopeka** „Sensoren suchen“, am Sensor die Sync-Taste drücken, „Hinzufügen“, dann **Flasche/Tank**
  wählen (Vorgabe oder „Eigene Maße“). Die Sensoren senden von selbst – keine Kopplung, die Mopeka-App bleibt nutzbar.
- **Senso4s** *(von Nutzer getestet)*: wird genauso bei **Mopeka** gesucht. Flasche und Nullabgleich vorher in der
  Senso4s-App einrichten, hier die Flaschengröße wählen (für kg).

### Sensoren, Heizung, Kühlbox *(Beta, ungetestet)*

- **SuperSense-Tankmodul** („SSBT…“), **Ruuvi**, **SwitchBot** und **BTHome** erscheinen bei **Sensoren suchen** –
  hinzufügen, fertig. Verschlüsselte BTHome-Geräte: Schlüssel (32 Zeichen) ins Feld **PIN / Passwort**.
- **Dieselheizung und Kühlbox** werden bei „Heizung/Kühlbox suchen“ (eigene Karte) gefunden. Hersteller-App vorher
  schließen. In der Karte gibt es dann Knöpfe für **Ein/Aus** und **− / +**. Bei einem Heizungsfehler (E…) ist nur
  noch Ausschalten möglich.

### Akkus und Power Stations per Bluetooth

1. **App des Herstellers schließen** – der Akku spricht nur mit einem Gerät.
2. In der Weboberfläche bei **Akkus und Power Stations per Bluetooth**: „Akkus suchen“ (1 Minute).
3. Gefundenen Akku „Hinzufügen“ und benennen, z. B. „Bordbatterie“.
4. Das Display verbindet sich. Super B bleibt verbunden und meldet seine Werte selbst, alle anderen werden alle
   20 Sekunden kurz verbunden und abgefragt. Die Kachel erscheint mit den ersten Werten.

**Zellspannungen:** Kachel **2 s drücken** – Übersicht mit Kapazität, Gesundheit, Zellen min–max mit Differenz (Δ) und
darunter jede Zelle einzeln (wischen zum Blättern). In der Weboberfläche stehen die Zellen in der Akku-Karte.

Das Display liest nur – es schaltet am Akku nichts und ändert keine Einstellungen. Klappt die Verbindung nicht,
steht unter „Protokoll“ in der Akku-Karte, woran es hängt.

**PIN oder Passwort:** Verlangt ein Akku beim Koppeln eine PIN (z. B. Super B) oder ist in seiner App ein Passwort
gesetzt, beim Hinzufügen „Ja“ wählen bzw. später im Feld **PIN / Passwort** eintragen.

**Power Stations** (Bluetti, Allpowers, Anker SOLIX, EcoFlow – ungetestet) richtest du genauso ein. In der Karte
erscheinen dann Knöpfe für den **AC- und DC-Ausgang**. **EcoFlow** braucht einmalig die Benutzer-ID deines Kontos:
in der Karte E-Mail und Passwort eintragen, das Display holt sie über das Internet (Passwort wird nicht gespeichert),
danach läuft alles lokal per Bluetooth.

### Ampel-LED auf der Rückseite

| Füllstand | LED |
|---|---|
| bis 10 % | 🔴 rot |
| 11–50 % | 🟠 orange |
| über 50 % | 🟢 grün |
| kein Messwert | aus |

In der Weboberfläche unter **Ampel-LED** wählst du, was sie zeigt: **Automatisch** (Ladezustand der Batterie, ohne
Batteriemonitor das Gas), **Batterie**, **Gas** (die leerste Flasche) oder **Aus**.

### MultiPlus / Ladegerät bedienen

Kachel **Netz**, **Ladegerät** oder **Wechselrichter** **2 Sekunden gedrückt halten** → Fenster mit

- **Netzstrom-Begrenzung**: − / + in ganzen Ampere (wird kurz nach dem letzten Tippen an den GX geschickt),
- **Schalter**: Ein, Aus, Nur Laden, Nur Wechselrichter (beim eigenständigen Ladegerät: Ein/Aus).

Erscheint nur, wenn der GX den Wert liefert **und** als einstellbar meldet (z. B. nicht, wenn ein Digital Multi
Control die Begrenzung festlegt). Dasselbe gibt es in der Weboberfläche beim Cerbo.

### Orion XS / Orion Smart bedienen *(Beta, ungetestet)*

Kachel des Orion **2 Sekunden gedrückt halten** → Fenster mit **Ladestrom (max.)** (− / + in ganzen Ampere, 1–50 A,
wird dauerhaft im Orion gespeichert – wie in VictronConnect) und **Schalter** Ein / Aus.

**Per Bluetooth:** Das Display verbindet sich dafür kurz mit dem Orion, schaltet und trennt wieder. Dafür braucht es
die **PIN aus VictronConnect** – ab Werk `000000`, bei neueren Geräten steht sie auf dem Aufkleber. Eintragen:
Weboberfläche bei **Victron per Bluetooth** → Knopf **PIN**. Die VictronConnect-App vorher trennen.

> **Schlüssel ≠ PIN:** Der **Schlüssel** (Instant Readout, 32 Zeichen) dient nur zum **Lesen** der Werte. Die **PIN**
> (6 Ziffern, Bluetooth-Kopplung) nur zum **Schalten**. Ab Werk `000000` – die nimmt das Display von selbst.

**Über den Cerbo GX** (Orion per VE.Direct am GX): Ein/Aus, sobald der GX für den DC-DC-Lader einen Schalter meldet.
Die Notfall-Rückladung des Orion XS lässt sich nur in VictronConnect starten.

### 📐 Wasserwaage *(ab 0.2.34, Beta, ungetestet)*

Sensor: ein **MPU-6050** (GY-521) direkt am Stecker **CN1** oder ein **Ruuvi Tag** per Bluetooth.

| CN1 am CYD | MPU-6050 |
|---|---|
| 3,3 V | VCC |
| GND | GND |
| GPIO 27 | SDA |
| GPIO 22 | SCL |

Weboberfläche → **Wasserwaage**: einschalten, Sensor und Fahrzeug wählen, Maße eintragen, auf ebenem Platz den
**Nullpunkt** setzen und mit dem **Assistenten** die Einbaulage bestimmen. **Anzeige drehen** (0°/90°/180°/270°), wenn
das Display quer oder kopfüber eingebaut ist. Am Display die Kachel „Wasserwaage“ antippen = Vollbild mit Draufsicht und
Libelle, antippen schließt. Mehr: [Wasserwaage](Wasserwaage).

## 👆 Bedienung am Display

| Geste | Wirkung |
|---|---|
| Wischen links/rechts | nächste/vorige Seite (Punkte unten zeigen die Seite) |
| Kachel 2 s gedrückt halten | MultiPlus/Ladegerät/Orion bedienen (wo möglich), Akku: Übersicht aller Werte |
| Von oben nach unten wischen | Name, WLAN und Adresse der Weboberfläche groß anzeigen (antippen schließt) |
| Berühren nach dem Dimmen | weckt nur auf |
| Beim Einschalten **2 s** drücken, dann loslassen | **Touch kalibrieren** (vier Pfeilspitzen antippen) |
| Beim Einschalten **10 s** drücken | **Zugangs- und WLAN-Passwort** auf `panelsat` zurücksetzen |

Welche Kacheln in welcher Reihenfolge und unter welchem Namen erscheinen, wie viele pro Seite, Helligkeit und
Dimmzeit stellst du in der Weboberfläche unter **Display** ein. Dort gibt es auch „Touch kalibrieren“.

**Helligkeit automatisch:** Der Lichtsensor vorne neben dem Display schaltet zwischen der normalen Helligkeit und
der „Helligkeit bei Dunkelheit“ um (ab Werk an). Nachts wird auch die Ampel-LED gedimmt. Unter **Display** steht der
aktuelle Messwert (größer = dunkler): Raum abdunkeln, Wert ablesen und etwas darunter als „Dunkel ab Messwert“
eintragen.

## 🆘 Notfall: Einrichtungs-WLAN erzwingen

Auch ohne Touch und ohne Passwort kommst du immer wieder ran – über **schnelles Aus- und Einschalten**
(jeweils kürzer als 10 Sekunden laufen lassen, auch per Reset-Taste):

| | |
|---|---|
| **3×** hintereinander | Einrichtungs-WLAN geht sofort auf und bleibt bis zum nächsten Neustart an (WLAN-Daten bleiben) |
| **5×** hintereinander | WLAN-Verbindung gelöscht, Zugangs- und WLAN-Passwort auf Werkseinstellung (`panelsat`) – Geräte und Kacheln bleiben |

## 🔧 Firmware aufspielen und aktualisieren

**Neu aufspielen:** im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) (Chrome oder Edge am
PC/Mac) – Display per USB anschließen, **Victron-Display CYD 2,8"** und die Sprache wählen, **„Komplett (neu
einrichten)“** klicken. Das löscht die Einstellungen, ist also für neue Displays.

**Aktualisieren** (Einstellungen bleiben) – zwei Wege:

- im Online-Flasher **„Nur Firmware (Update)“**, oder
- in der Weboberfläche des Displays **Firmware → Hochladen** mit der Datei aus
  [`release/ota/`](https://github.com/cyclemat/simple-open-camper/tree/main/release/ota): `victron-display-cyd.bin`
  (Deutsch) bzw. `victron-display-cyd-en.bin` (Englisch).

**CYD mit ST7789-Display** *(Beta)*: Manche CYDs haben statt des ILI9341 einen ST7789. Stimmt das Bild mit der normalen
Firmware nicht (blass, falsche Farben, auf dem Kopf), im Online-Flasher **„Victron-Display CYD 2,8" – ST7789-Display“**
nehmen (Dateien `victron-display-cyd-st7789.bin`, englisch `victron-display-cyd-st7789-en.bin`). Der CYD2USB mit USB-C
braucht sie nicht – den erkennt die normale Firmware selbst. Danke an ulrichhorn76.

**Per esptool:** komplett `esptool.py --chip esp32 write_flash 0x0 victron-display-cyd.bin` (löscht die Einstellungen),
nur die Firmware `esptool.py --chip esp32 write_flash 0x10000 ota/victron-display-cyd.bin`.

**Selbst bauen** mit [PlatformIO](https://platformio.org/) (VS Code), im Ordner des Projekts:

```
pio run -d satellite -e esp32-cyd-victron -t upload       # Deutsch
pio run -d satellite -e esp32-cyd-victron-en -t upload    # Englisch
```

Eigenes Startbild: `assets/splash_cyd.jpg` (320×240, JPEG „baseline“) ersetzen.

## 🩺 Fehlersuche

- **Seite öffnet sich nicht von selbst?** Am Handy das WLAN „SOC-Victron-…“ einmal *vergessen* und neu verbinden,
  dann http://4.3.2.1/ im Browser öffnen. Mobile Daten kurz ausschalten hilft manchen Handys.
- **Touch trifft daneben?** Touch kalibrieren (beim Einschalten 2 s drücken oder in der Weboberfläche).
- **Kachel fehlt?** Es erscheinen nur Geräte mit echten Werten. Victron-Bluetooth: Schlüssel prüfen (Status in der
  Weboberfläche). Cerbo: MQTT im LAN am GX an? „Cerbo GX verwenden“ eingeschaltet? LevelControl: Truma-App zu?
- **Cerbo trennt ab und zu?** Meist schwaches WLAN – näher an den GX oder dessen eigenes WLAN verwenden.
- **Debug-Log:** Weboberfläche → Karte „Fehlersuche“ (ab Werk aus), siehe [Fehlersuche](Fehlersuche). Am CYD ist der
  Arbeitsspeicher knapp – das Log nur einschalten, wenn es gebraucht wird.
- **Diagnose per USB** *(ab 0.2.68, Beta)*: Die Befehle `info`, `tasks`, `boot`, `log`, `wlan` und `hilfe` gehen über
  die serielle Schnittstelle, z. B. mit der [Diagnose-Seite](https://cyclemat.github.io/simple-open-camper/diagnose/).
- **Fehler und Wünsche:** als [Issue im Hauptprojekt](https://github.com/cyclemat/simple-open-camper/issues).

---

← Zurück zu [Victron](Victron)
