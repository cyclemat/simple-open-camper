# 🔌 CAN-Bus

**Einstellungen → [RS485 / CAN](RS485)** (Reiter der Weboberfläche) · Stand: *Beta, ungetestet*

Im selben Reiter der Weboberfläche (**RS485 / CAN**) steht der Abschnitt **CAN-Bus** – auf allen Panels
(ESP32-S3 und ESP32-P4):

- **Schalter** (ab Werk aus), **Bitrate** (125k, 250k, 500k, 1M), **TX-/RX-Pin**, Stand und Empfangszähler.
- **Nur mithören** ist ab Werk an: Das Panel sendet und bestätigt nichts und kann so keinen bestehenden Bus stören.
- **Panel antwortet wie ein Wechselrichter** *(Beta, ab Werk aus, Einschalten mit Rückfrage)*: für einen Akku, der
  allein mit dem Panel am Bus hängt. Das Panel bestätigt dann die Nachrichten des Akkus und sendet jede Sekunde das
  Lebenszeichen eines Wechselrichters (Kennung 0x305, Pylontech-Protokoll); viele Akkus senden erst damit. **Nicht**
  einschalten, wenn ein Wechselrichter, Cerbo GX oder anderes Gerät mit dem Akku spricht. Die Bitrate muss stimmen
  (meist 500 kbit/s), sonst stört das Panel den Bus.
- **Pins:** vorbelegt, wo das Board einen eingebauten Anschluss hat – Waveshare 4.3B TX 15 / RX 16 (Schraubklemme),
  Waveshare 7" und 7B TX 20 / RX 19. Andere Boards: Pins eines eigenen CAN-Transceivers eintragen (z. B. SN65HVD230,
  3,3 V; CANH/CANL an den Bus, 120-Ω-Abschluss an beiden Enden des Busses). Freie Pins je Board: [Board-Infos](Board-Infos).
- **Waveshare 7"/7B:** Der eingebaute CAN liegt auf den USB-Pins. Solange CAN läuft, ist die Buchse **„USB“** (USB
  des ESP32-S3) ohne Funktion – deshalb fragt die Weboberfläche vor dem Einschalten nach. Flashen und Log gehen weiter
  über die Buchse **„UART“**, Updates auch über die Weboberfläche.
- Wofür: [Akku am CAN-Bus](Akku-CAN-Bus) (Pylontech/SMA/Victron-Protokoll), [RV-C](Fahrzeug-RV-C) (Wohnmobil-CAN), [NMEA 2000](NMEA2000-Boote) (Boote, nur Boots-Edition).

## CAN-Brücke: wer sendet was? *(Beta, ungetestet – nur P4, ab 0.2.70)*

**➜ Schritt-für-Schritt-Anleitung: [CAN-Brücke](CAN-Bruecke)**

CAN-Nachrichten haben keinen Absender. Beim einfachen Mithören (`mitschnitt can`) sieht man deshalb nie, **welches
Gerät** eine Nachricht geschickt hat. Die CAN-Brücke löst das: Das Panel sitzt mit **zwei CAN-Anschlüssen** zwischen
zwei Geräten (z. B. Bedienpult und Netzteil/E-Block), reicht jede Nachricht zur anderen Seite durch und merkt sich, von
welcher Seite sie kam.

**Das braucht es:** ein P4-Panel (der Chip hat drei CAN-Bausteine), **zwei Transceiver-Module** (z. B. SN65HVD230), vier
freie Pins. Die Leitung zwischen den beiden Geräten wird aufgetrennt: Seite A an den einen Transceiver, Seite B an den
anderen. Jede Seite ist dann ein eigener kurzer Bus und braucht ihren **eigenen Abschluss** (120 Ω am Modul).

> **Achtung:** Solange die Brücke nicht läuft (Panel aus, neu gestartet oder `canbruecke stop`), sind die beiden Seiten
> **getrennt** – das Bedienpult erreicht sein Gerät dann nicht. Die Brücke startet nie von selbst und wird nicht
> gespeichert. Nur an Bussen einsetzen, bei denen das unkritisch ist (Wohnraum-Bus, nicht Fahrzeug-Antrieb).

**Befehle** (serielle Konsole bzw. Diagnose-Seite):

| Befehl | Wirkung |
|---|---|
| `canbruecke start <TX A> <RX A> <TX B> <RX B> [kbit]` | Brücke starten (ohne Angabe 125 kbit/s) |
| `canbruecke` | Liste: Kennung, von welcher Seite (A/B, P = vom Panel selbst), Anzahl, Abstand, letzter Inhalt |
| `canbruecke log neu` / `alle` / `aus` | laufende Ausgabe: nur neue bzw. geänderte Inhalte / alles / nichts |
| `canbruecke stop` | Brücke beenden (Seiten sind danach getrennt) |

**Virtueller Bus:** Solange die Brücke läuft, hängen die Module am CAN-Bus (z. B. Swift/Sterling) an der Brücke statt am
normalen CAN-Anschluss. Sie sehen die Nachrichten beider Seiten, und was sie senden, geht an beide Seiten – aber nur,
wenn unter RS485 / CAN das Senden erlaubt ist („nur mithören“ aus). Der normale CAN-Anschluss ruht solange.

Die Brücke ist in der P4-Firmware enthalten, kostet im Ruhezustand keinen Arbeitsspeicher und lässt sich beim
Selbstbauen mit `-DWITH_CAN_BRIDGE=0` ausbauen.

## CAN FD selbst einbauen *(Beta, ungetestet – in keiner fertigen Firmware)*

Der CAN-Anschluss des ESP32 (TWAI) kann nur **klassisches CAN 2.0**: höchstens 8 Byte je Nachricht und höchstens
1 Mbit/s. **CAN FD** überträgt bis zu **64 Byte** je Nachricht und schickt den Datenteil schneller (z. B. Kopf mit
500 kbit/s, Daten mit 2 Mbit/s). Das kommt vor allem in neueren Fahrzeugen vor; Wohnwagen-Technik (Swift/Sterling,
RV-C, NMEA 2000, CAN-Akkus, MasterBus) läuft auf klassischem CAN und braucht kein CAN FD.

Ein klassischer CAN-Anschluss hält eine CAN-FD-Nachricht für einen Fehler: Im normalen Betrieb schickt er
Fehlerrahmen und **stört den FD-Bus**, nur beim Mithören bleibt er still. Treiber, die selbst senden (RV-C, NMEA 2000,
Akku-Antwort), gehören deshalb **nie** an einen CAN-FD-Bus.

Für CAN FD gibt es ein eigenes Modul für einen Zusatzbaustein **Microchip MCP2518FD** am SPI-Bus. Es ist **nur zum
Selbstbauen** gedacht und in keiner Firmware des Online-Flashers oder Releases enthalten.

**Was man braucht**
- Ein **MCP2518FD-Modul** mit **CAN-FD-tauglichem Transceiver** (z. B. MCP2562FD, ATA6563, TJA1462). Die üblichen
  Transceiver SN65HVD230 oder TJA1050 sind nur bis 1 Mbit/s gedacht. Am besten mit **Quarz 40 MHz** (20 MHz und 4 MHz
  gehen auch, 20 MHz aber nicht für 8 Mbit/s).
- **5 freie GPIOs:** SCK, MOSI (an SDI), MISO (an SDO), CS und INT, dazu 3,3 V und GND; CANH/CANL an den Bus. INT kann
  fehlen, dann fragt das Panel alle 2 ms ab und verliert bei vollem Bus eher Nachrichten. Freie Pins je Board:
  [Board-Infos](Board-Infos).
- Das Modul nutzt einen eigenen SPI-Bus (SPI3) – **zusammen mit dem CC1101 geht es nicht**.

![MCP2518FD-Modul am ESP32 (Schaltbild)](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/canfd_mcp2518fd.svg)

**Firmware bauen** (VS Code mit PlatformIO)
1. Beim CrowPanel Advanced 7"/9"/10,1" (P4): im Ordner `p4-sock32` die Umgebung **`crowpanel-p4-canfd`** wählen
   und hochladen. Die Einstellungen bleiben erhalten.
2. Andere Panels: in der `platformio.ini` bei der eigenen Umgebung unter `build_flags` die Zeile `-DWITH_CANFD=1`
   ergänzen.
3. **Senden** ist zusätzlich abgeschaltet. Wer es wirklich braucht, setzt beim P4 `custom_canfd_tx = 1` bzw. sonst
   `-DWITH_CANFD_TX=1`. Auch dann ist Senden ab Werk aus und muss in der Weboberfläche einzeln erlaubt werden (mit
   Rückfrage). Ein Teilnehmer mit falscher Bitrate stört den ganzen Bus – am Fahrzeug nur, wenn man weiß, was am
   Bus hängt.

**Einrichten:** Weboberfläche → **RS485 / CAN** → Abschnitt **CAN FD (MCP2518FD)**: Pins, Quarz, Bitrate (Kopf) und
Bitrate (Datenteil) eintragen, dann einschalten. Ab Werk hört das Panel nur mit: es sendet nichts, bestätigt nichts und
schickt keine Fehlerrahmen. Klassische CAN-Nachrichten kommen auch an.

**Ansehen:** serieller Befehl `canfd` (Stand, Zähler) und auf der [Diagnose-Seite](Diagnose) → **Bus-Mitschnitt** →
**CAN FD** (Befehl `mitschnitt canfd`), mit allen 64 Byte je Nachricht. Bisher gibt es noch keine Treiber, die
CAN-FD-Nachrichten auswerten – das Modul ist die Grundlage dafür.

---

← Zurück zu [RS485 und Modbus](RS485)
