# ⛵ NMEA 2000 – Boots-Edition

**Einstellungen → RS485 / CAN → CAN-Bus** · Stand: *Beta, an keinem Boot getestet* · Anbindung: CAN-Bus
(250 kbit/s) · seit 0.2.34 (Boots-Edition)

Die **Boots-Edition** ist eine eigene Firmware für das **CrowPanel Advanced 7″, 9″ und 10,1″ (ESP32-P4)**. Sie kann
alles wie das normale P4-Panel und dazu NMEA 2000 – das Bus-System auf Booten (Kartenplotter, Echolot, Windgeber,
Motoren, Tanks, Batteriewächter).

> Nur in der Firmware **„CrowPanel P4 7″/9″/10,1″ NMEA2K Boots-Edition“** im
> [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) – in Deutsch, Englisch, Spanisch und
> Französisch. Updates immer mit dieser Firmware machen, sonst ist NMEA 2000 wieder weg. Nicht in den runden und den
> S3-Panels. Das Panel ist **nicht NMEA-2000-zertifiziert**.

## Was geht

| Bereich | Was das Panel macht |
|---|---|
| **Werte mitlesen** | Tanks, Batterien (Spannung, Strom, Ladestand, Restzeit), Motoren (Drehzahl, Kühlwasser, Öldruck und -temperatur, Lichtmaschine, Verbrauch, Stunden, Last), Tiefe, Fahrt durchs Wasser und über Grund, Kurs, Steuerkurs, Ruderlage, Wind (scheinbar und wahr), Temperaturen, Luftfeuchte, Luftdruck, Schalterbänke (nur Anzeige), Position und Uhrzeit |
| **Seite „Bootsinstrumente“** | Windrose mit scheinbarem (gelb) und wahrem Wind (blau), Bug oben, Steuerbord grün, Backbord rot; dazu Karten für Tiefe, Fahrt, Kurs, wahren Wind, Wassertemperatur/Luftdruck und Anker |
| **Ankeralarm** | Kreis um den gesetzten Anker; Alarmton, Hinweis und Handy-Nachricht, wenn das Boot abtreibt oder die Position fehlt |
| **Werte senden** *(ab Werk aus)* | Panel-Werte (z. B. Bluetooth-Tanks, SmartShunt) gehen als NMEA-2000-Nachricht an den Kartenplotter |
| **Weitergabe ins WLAN** *(ab Werk aus)* | NMEA 0183 (TCP/UDP Port 10110) für OpenCPN, Navionics, Aqua Map …; Signal-K-Datenstrom (Port 3000) für WilhelmSK, KIP … |

Alle Werte erscheinen in der Geräteliste unter **„NMEA 2000“** – als Kacheln, in Regeln und in Home Assistant.

## Anschluss

NMEA 2000 ist ein CAN-Bus mit 250 kbit/s. Das P4-Panel braucht dazu einen **CAN-Transceiver** (z. B.
**SN65HVD230**, 3,3 V) an zwei freien Pins:

```
NMEA-2000-Backbone        Transceiver SN65HVD230         CrowPanel P4
NET-H (weiß)  ─────────── CANH                 3V3 ───── 3,3 V
NET-L (blau)  ─────────── CANL                 GND ───── GND
NET-C (schwarz) ───────── GND                  CTX ───── TX-Pin (z. B. GPIO 2)
                                               CRX ───── RX-Pin (z. B. GPIO 3)
```

- Am besten über ein **T-Stück mit Drop-Kabel** (Micro-C) an den Backbone. **NET-S (+12 V) nicht** an den
  Transceiver legen – das Panel bekommt seinen Strom wie bisher.
- Der Backbone ist an beiden Enden mit 120 Ω abgeschlossen: **keinen** zusätzlichen Abschlusswiderstand im Panel.
  Viele SN65HVD230-Platinen haben einen 120-Ω-Widerstand aufgelötet – den entfernen.
- Freie Pins am 7″ z. B. an der Steckleiste J7 (GPIO 2, 3, 4, 5, 25, 50–54) – siehe
  [Board CrowPanel Advanced 7″](Board-CrowPanel-Advanced-7-P4).

## Einrichten

1. Firmware **Boots-Edition** aus dem Online-Flasher aufspielen (vom normalen P4-Panel: „Nur Firmware“, Einstellungen
   bleiben).
2. Weboberfläche → **Einstellungen → RS485 / CAN** → **CAN einschalten**, TX- und RX-Pin eintragen.
3. **NMEA-2000-Werte mitlesen** einschalten – die Bitrate wird dabei auf 250 kbit/s gestellt. (RV-C geht dabei aus:
   je CAN-Bus geht nur ein Protokoll.)
4. Darunter zeigt **„Am Bus gesehen“**, welche Nachrichten (PGN / Quelle / Anzahl) ankommen; ✓ = vom Panel
   ausgewertet. Bleibt die Liste leer: Pins, Verkabelung und Stromversorgung des Busses prüfen.
5. Werte aus der Geräteliste **„NMEA 2000“** aufs Panel ziehen – oder eine Seite auf **„Ganze Seite:
   Bootsinstrumente“** stellen (Webeditor → Seite anklicken → Inhalt der Seite).

## Seite „Bootsinstrumente“

- **Windrose** links: gelber Zeiger = scheinbarer Wind, blauer Zeiger = wahrer Wind; in der Mitte die
  Windgeschwindigkeit (kn) und der Winkel („45° Stb“ = Steuerbord, „Bb“ = Backbord), unten die Ruderlage.
- **Karten** rechts: Wassertiefe, Fahrt (durchs Wasser, sonst über Grund), Steuerkurs (sonst Kurs über Grund),
  wahrer Wind mit Richtung, Wassertemperatur mit Luftdruck, Anker.
- Fehlt ein Wert länger als 10 s, zeigt die Karte „–“. Wahrer Wind wird aus Richtung und Steuerkurs ergänzt, wenn
  am Bus nur eines von beiden kommt.

## Ankeralarm

1. Am Ankerplatz auf der Seite „Bootsinstrumente“ die **Anker-Karte** antippen → **„Anker hier setzen“**. Das Panel
   nimmt die jetzige GPS-Position (vom Plotter oder GPS am NMEA 2000).
2. Radius mit **− 5 m / + 5 m** einstellen oder **„Radius = Abstand + 10 m“**, nachdem die Kette gesteckt ist
   (10–500 m, ab Werk 30 m).
3. Das Ankerfenster zeigt den Kreis, den Anker (Mitte) und das Boot (blau, Norden oben), dazu Abstand und Richtung
   zum Anker.

**Alarm** gibt es, wenn das Boot **länger als 10 s außerhalb** des Kreises ist (kurze GPS-Sprünge lösen nichts aus)
oder **länger als 30 s keine Position** kommt:
- Alarmton am Panel alle 4 s (Lautsprecher nötig) – **„Alarmton aus“** stellt nur den Ton ab, der Alarm bleibt.
- Hinweis auf dem Panel und – wenn [Nachrichten aufs Handy](Regeln#nachrichten-aufs-handy-ntfy) eingerichtet sind –
  eine dringende Nachricht.
- Ist das Boot 20 s wieder im Kreis, endet der Alarm (mit Nachricht).

Der Anker bleibt auch nach einem Neustart gesetzt. **„Anker lichten“** (mit Rückfrage) schaltet den Alarm aus.
Dasselbe geht in der Weboberfläche unter RS485 / CAN. Für eigene Regeln gibt es die Punkte **„Ankeralarm“**
(an/aus) und **„Abstand zum Anker“** (m) – z. B. Licht an oder eine Sirene über einen Satelliten.

> Der Ankeralarm ist eine Hilfe, kein Ersatz für die Ankerwache. Ohne Strom, ohne GPS oder ohne Lautsprecher gibt
> es keinen Ton.

## Panel-Werte ins NMEA 2000 senden

Damit zeigt der Kartenplotter auch Werte, die nur das Panel kennt – z. B. Frischwasser vom Bluetooth-Tanksensor oder
die Batterie vom Victron SmartShunt.

1. Unter **„Panel-Werte ins NMEA 2000 senden“** den Schalter **Senden einschalten** (Rückfrage). Das Panel meldet
   sich dann als Anzeigegerät am Bus an (Address Claim, ab Werk Adresse 34 – bei Konflikt sucht es sich selbst eine
   freie und merkt sie sich). **Wirkt nach einem Neustart** – der Knopf „Jetzt neu starten“ erscheint.
2. **Wert hinzufügen**: Gerät im Panel wählen, „Senden als“ Tank (mit Flüssigkeit), Batterie, Temperatur (mit
   Quelle) oder Luftfeuchte, dazu die **Instanz**. → **Sendeliste speichern** (bis 12 Einträge).
3. Gesendet wird alle 2,5 s: Tank 127505, Batterie 127508 + 127506 (Ladestand), Temperatur 130312 + 130316,
   Luftfeuchte 130313.

- **Batterie**: Bluetooth- und GX-Geräte (SmartShunt, BMS …) liefern Spannung, Strom und Ladestand; bei anderen
  Geräten wird der angezeigte Wert nach seiner Einheit (V, A oder %) genommen.
- **Instanz** so wählen, dass sie am Bus noch frei ist (z. B. hat der Plotter schon Tank 0 Kraftstoff vom Geber).
- Werte, die vom NMEA 2000 selbst kommen, werden **nie** zurückgesendet.
- Anzeige darunter: Adresse am Bus, gesendete und nicht gesendete Nachrichten.

## Weitergabe ins WLAN (Navigations-Apps)

**NMEA 0183** (Schalter „NMEA 0183 über TCP und UDP“): In der App eine Verbindung **TCP**, Adresse = IP des Panels,
**Port 10110** anlegen (oder UDP Port 10110). Gesendet werden einmal je Sekunde: RMC/GGA (Position), VTG, HDG, DBT/DPT
(Tiefe), VHW (Fahrt), MWV (scheinbarer und wahrer Wind), MWD, MTW (Wassertemperatur), RSA (Ruder), XDR (Luftdruck) –
nur was am Bus vorhanden ist. Bis zu 4 Apps gleichzeitig. Passt für OpenCPN, Navionics Boating, Aqua Map, iNavX und
als Eingang für einen Signal-K-Server.

**Signal K** (Schalter „Signal K“): Server-Adresse = IP des Panels, **Port 3000**. Das Panel liefert einen
Datenstrom (WebSocket `ws://<Panel>:3000/signalk/v1/stream`) mit Navigation, Wind, Tiefe, Tanks und Batterien –
z. B. für WilhelmSK oder KIP. Es ist **kein vollständiger Signal-K-Server** (keine Abos, kein REST, nur Lesen).

Beides läuft nur, solange es eingeschaltet ist, und gibt Speicher und Verbindungen beim Ausschalten wieder frei.

## Gut zu wissen

- Ab Werk hört das Panel nur mit und kann den Bus nicht stören; gesendet wird nur mit dem Schalter „Senden“.
- Mehrteilige Nachrichten (Fast-Packet) und das Auslesen übernimmt die NMEA2000-Bibliothek von Timo Lappalainen
  (MIT-Lizenz) – siehe [Quellen und Lizenzen](Quellen-und-Lizenzen).
- Schalterbänke (127501) werden nur angezeigt, noch nicht geschaltet.
- Fehlende Werte oder falsche Namen? Die Liste „Am Bus gesehen“ abfotografieren und im
  [Discord](https://discord.gg/wvPvU5Mc6G) oder als Issue melden.

---

← Zurück zu [CAN-Bus](CAN-Bus) · [Unterstützte Geräte](Unterstuetzte-Geraete)
