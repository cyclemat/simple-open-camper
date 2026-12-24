# 🔌 ArSilicii (TTK-Bus, z. B. CP5L24 / AL-BK20, Bedienteil CP5-TTK)

**Einstellungen → RS485** (Editor: Reiter RS485 / CAN, Modus „ArSilicii“) · Stand: *Beta, an keinem Fahrzeug getestet* ·
Anbindung: Eindraht-Bus (LIN-Pegel, 19 200 Baud) über ein LIN-Modul · seit 0.2.61

Elektroblöcke von **ArSilicii** stecken in vielen italienischen Reisemobilen (z. B. Rimor, Giottiline). Elektroblock
(„Masterbox“ im E-Fach) und Bedienteil an der Wand reden über den **TTK-Bus** – so nennt ArSilicii den Bus zu seinen
Bedienteilen (auch „S-TTK“). Das Panel hört dort mit und zeigt die Werte an – oder ersetzt das Bedienteil ganz. Wer so
einen Block hat und mittesten möchte: bitte im [Discord](https://discord.gg/wvPvU5Mc6G) melden.

> Ob alle ArSilicii-Blöcke (auch „S-TTK“) genau so reden, ist **nicht geprüft**. Die Angaben unten stammen von einem
> CP5L24 (Giottiline W63).

## Was geht

| Wert | in der Geräteliste unter „RS485“ |
|---|---|
| Aufbau- und Starterbatterie | Spannung (0,1 V genau) |
| Frischwasser S1 | Tank, Stufen 0/33/67/100 % (niedrig/mittel/voll) |
| Grauwasser S2 (und S3 als „Grauwasser 2“, sobald es etwas meldet) | Tank, Stufen wie oben |
| Landstrom, Sicherung außen, Frischwasser Überlauf | an/aus |
| Licht, Außenlicht, Wasserpumpe | Schalter (Zustand; schalten nur mit „Bedienteil ersetzen“) |

Alle Werte gibt es als einzelne Kacheln und zusammen auf der **ganzen Seite „E-Block“** (Editor → Seite →
*Ganze Seite: E-Block*), siehe [E-Blocks](E-Blocks).

**Füllstände** meldet der Elektroblock nur während einer Füllstandsabfrage (Taste am Bedienteil). Beim Mithören zeigt
das Panel also den Stand der letzten Abfrage; vorher steht dort „Füllstand am Bedienteil abfragen“. Ersetzt das Panel
das Bedienteil, fragt es beim Start und dann alle 5 Minuten selbst ab.

## Anschluss

Gebraucht wird ein **LIN-Transceiver** – dasselbe grüne **TJA1021-Modul** wie bei Truma ([bei Amazon](https://link.amazon/B0iOdFabL)) (oder ein TJA1027 mit
`VIO` an 3,3 V). Im Original-Bedienteil steckt ebenfalls ein LIN-Baustein (TJA2020).

- **LIN** an die Datenader des TTK-Steckers, **GND** an Masse, **VBAT** an 12 V; RX/TX an den Satelliten bzw. das
  Panel wie bei Truma.
- Die Bus-Stecker sind 4-polig: ein Aderpaar versorgt kleine Lasten, das andere führt die Daten. **Welche Ader die
  Daten trägt, vorher messen:** sie liegt in Ruhe bei etwa 12 V und flackert im Betrieb.
- **Nur mithören** (Bedienteil bleibt dran, ist der Master): TX frei lassen, am Modul **keinen Master-Widerstand**
  (1 kΩ) aktivieren.
- **Bedienteil ersetzen** (Panel schaltet selbst): Bedienteil abstecken, am Modul den **Master-Widerstand**
  (1 kΩ mit Diode nach 12 V) aktivieren – sonst stören sich zwei Master.

**Grünes TJA1021-Modul** (Klemmen links **GND · LIN · INH · 12V**, rechts **GND · RX · SLP · TX**):

| Klemme | Anschluss |
|---|---|
| LIN | Datenader des TTK-Steckers |
| 12V / GND (links) | 12 V und Masse des Fahrzeugs |
| RX / TX | RX- bzw. TX-Pin der Schnittstelle am Panel (kommen keine Daten: in der Weboberfläche tauschen) |
| GND (rechts) | Masse des Panels |
| SLP | **3,3 V** – sonst schläft das Modul |
| INH | **Mithören: frei lassen.** Bedienteil ersetzen: **INH mit LIN verbinden** – das schaltet den 1-kΩ-Master-Widerstand zu |

Mehr zum Modul (Widerstand prüfen, Diode nachrüsten): [Truma Combi direkt](Truma-Combi-direkt).

## Einrichten

1. Editor → **RS485** → Anschluss einschalten, Modus **„ArSilicii (TTK-Bus, LIN-Modul, Beta)“**, Schnittstelle und die
   Pins RX/TX des LIN-Moduls. Richtungs-Pin (DE) bleibt **-1**.
2. Baudrate auf **Vorgabe (19200)** lassen.
3. Die Zeile „Stand“ zeigt „ArSilicii verbunden (hört mit)“. Danach die Werte aus der Geräteliste („RS485“) aufs Panel
   ziehen.
4. Kommen keine Daten: Datenader und Masse prüfen. Der serielle Befehl `rs485` zeigt die letzten Bytes am Bus.

### Bedienteil ersetzen

- Option **„Bedienteil ersetzen (Panel ist Master – Bedienteil abstecken)“** einschalten, Bedienteil **abstecken** und
  am LIN-Modul den **Master-Widerstand** aktivieren.
- Geht nur an einer **eingebauten Schnittstelle** (UART1 …) – das Panel muss mitten im Rahmen die Parität umschalten.
- Das Panel übernimmt erst, wenn der Bus 1,5 s still ist, und schaltet anfangs nichts um: Es übernimmt den Zustand,
  den der Elektroblock meldet. Alle 30 s horcht es kurz – sendet doch ein Bedienteil, hört das Panel nur noch mit.
- Erst dann lassen sich **Licht, Außenlicht und Wasserpumpe** am Panel schalten (Kacheln, E-Block-Seite, Regeln, Home
  Assistant).

## Mitschnitt (anderer Block, z. B. „S-TTK“, oder Werte stimmen nicht)

Redet dein Block anders als der bekannte CP5L24, hilft ein Mitschnitt. Das Panel hört dabei nur zu.

1. Den RS485-Anschluss wie oben im Modus „ArSilicii“ einrichten (Stand darf auch „keine Daten“ zeigen).
2. Das Panel per USB an den Rechner, serielle Konsole mit 115200 Baud öffnen (z. B. der Serial Monitor in VS Code
   oder PuTTY). Ist das [Debug-Log](Fehlersuche) an, steht die Ausgabe zusätzlich dort (Einstellungen → Info →
   Debug-Log herunterladen).
3. **`ars assistent`** + Enter eingeben. Der Assistent führt Schritt für Schritt durch: Ruhe, Licht an/aus,
   Außenlicht an/aus, Pumpe an/aus, Füllstand-Taste, Batterie-Taste, Landstrom, Zündung, Bedienteil aus/ein. Jeden
   Schritt am Bedienteil ausführen und mit **1 + Enter** bestätigen (2 = überspringen, 3 = nochmal, 0 = Ende).
4. Am Ende steht `##### Fertig / Done`. Die **ganze Ausgabe ab `##### ArSilicii-Mitschnitt`** kopieren und im
   [Discord](https://discord.gg/wvPvU5Mc6G) oder als Issue einsenden – dazu Typ von Bedienteil und Elektroblock
   (Typenschild, gern ein Foto).

Weitere Befehle: `ars` (Stand: welche Rahmen auf dem Bus sind), `ars mitschnitt` (jede Änderung sofort, bis
`ars stop`), `ars mitschnitt roh` (jeder Rahmen – sehr viel). Kommt gar nichts Lesbares, kann die Baudrate anders sein:
in den RS485-Einstellungen 9600 oder 38400 probieren.

## Protokoll (Kurzfassung)

- **Physik:** ein Draht, Pegel wie LIN – aber **kein** LIN-Rahmen (kein Break, kein Sync-Feld).
- **Rollen:** das **Bedienteil ist der Master**, der **Elektroblock der Slave**.
- **Übertragung:** 19 200 Baud, niedrigstes Bit zuerst.
- Der Master beginnt etwa **alle 8,2 ms** einen Rahmen mit einer Kennung (PID), immer in dieser Reihenfolge:
  `55 78 49 BA 55 A6 8B 64`. Die Kennungen werden mit **ungerader Parität (8O1)** gesendet und tragen die
  LIN-Paritätsbits (Bit 6 und Bit 7).
- Nur nach **`0x78`** sendet der Master noch **zwei gleiche Befehlsbytes** (**gerade Parität, 8E1**).
- Nach **`0x78`** (mit Befehlsbytes) und nach **`0xBA`** antwortet der Elektroblock mit **5 Bytes** (8E1). Byte 5 ist
  die XOR-Summe der Bytes 1–4 (XOR über alle 5 Bytes = `0x00`).

**Befehlsbyte** (nach `0x78`, zweimal gesendet):

| Bit | Bedeutung |
|---:|---|
| 0 | Wasserpumpe (1 = an) |
| 1 | Licht (1 = an) |
| 2 | Außenlicht (1 = an) |
| 7 | Füllstandsabfrage (**0** = aktiv) |

**Antwort auf `0x78` – Spannungen:** Byte 2 = Aufbaubatterie, Byte 4 = Starterbatterie, jeweils in 0,1 V
(Bytes 1 und 3 bisher immer 0).

**Antwort auf `0xBA` – Zustände** (1 = aktiv; Bytes gezählt ab 1):

| Byte | Bits |
|---:|---|
| 1 | Bit 0 Pumpe, Bit 1 Licht, Bit 2 Außenlicht |
| 2 | Bit 1–3 Frischwasser S1 niedrig/mittel/voll, Bit 5–7 Grauwasser S2 niedrig/mittel/voll |
| 3 | Bit 1 Sicherung draußen, Bit 5 Landstrom, Bit 6 Frischwasser S1 Überlauf |
| 4 | Bit 1–3 Grauwasser S3 niedrig/mittel/voll |

Die Bedeutung der übrigen Kennungen (`49`, `55`, `A6`, `8B`, `64`) ist noch unbekannt. Ausführlich:
[docs/protokolle/arsilicii_ttk.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/arsilicii_ttk.md).

## Quellen

- Protokollwissen aus [pkoevesdi/ars2mqtt](https://github.com/pkoevesdi/ars2mqtt) (Mitschnitt an einem CP5L24,
  dort auch eine MQTT-Brücke) – **ohne Lizenz, daher nur Wissen übernommen**, eigene Umsetzung. Danke!
- ArSilicii-Handbücher: [DCC-530](https://www.manualslib.com/manual/2437560/Arsilicii-Dcc-530.html?page=11)
  (TTK-Bus mit ArSilicii-Bedienteilen), [AL-BK20](https://www.manualslib.de/manual/685837/Arsilicii-Al-Bk20.html).

---

← [E-Blocks](E-Blocks) · [Startseite](Home) · 🇬🇧 [English](EN-E-Block-ArSilicii)
