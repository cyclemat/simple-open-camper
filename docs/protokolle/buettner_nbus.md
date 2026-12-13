# Büttner / Dometic „N-BUS“ (TEMPRA-Akku u. a.) – Bluetooth und Kabel

Kurzbeschreibung des **Lese**-Protokolls, mit dem Simple Open Camper Werte von Büttner-/Dometic-Energietechnik
(Akku TEMPRA, Solar-Laderegler „Sun Control“, Ladebooster MT-LB, Netzlader, Wechselrichter) ausliest – entweder
**über Bluetooth** (Gateway mit Telit Terminal I/O) oder **direkt am N-BUS-Kabel** (LIN 19200, passiv mithören).
Beide Wege liefern dieselben Messwerte (gleiche Datentyp-Codes); der Kabel-Weg braucht **kein Token**. Eigene Umsetzung aus der Auswertung der Hersteller-App und dem Abgleich mit den offenen Projekten
patman15/aiobmsble (`dometic_bms`, Apache-2.0), MartinusTech (ESP32/NimBLE, Apache-2.0) und
Wannesgarrevoet/nbus-esp32 (N-BUS per Kabel, MIT) – **kein fremder Code übernommen**.

> **Nur Lesen.** Simple Open Camper sendet ausschließlich die Lesebefehle unten. Alles, was Geräte schaltet,
> Ladeprofile oder Grenzwerte ändert oder die Firmware betrifft, ist **bewusst weggelassen** (umgeht Schutzfunktionen).

## Transport – Telit Terminal I/O (Dienst FEFB)

Der Bluetooth-Zugang nutzt das kreditbasierte Profil **Telit Terminal I/O**. Basis-UUID der Merkmale
`0000xxxx-0000-1000-8000-008025000000`:

| Kurzform | Richtung | Nutzung |
|---|---|---|
| `0001` | Client → Gerät | Befehle schreiben (ohne Antwort) |
| `0002` | Gerät → Client | Daten empfangen (Notify) |
| `0003` | Client → Gerät | Sende-Kredite an das Gerät (Write mit Antwort) |
| `0004` | Gerät → Client | Kredite vom Gerät (Indicate) |
| `0009` | Client → Gerät | UART-MTU bestätigen |
| `000A` | Gerät → Client | UART-MTU des Geräts (Indicate) |

Ablauf nach dem Verbinden: Indicate auf `000A`/`0004` und Notify auf `0002` einschalten, die vom Gerät gemeldete
MTU unverändert auf `0009` zurückschreiben, `0xFF` Kredite auf `0003` geben; fällt der eigene Kreditvorrat auf ≤ 32,
wieder auf 255 auffüllen. Erkennung: beworbener Dienst **FEFB** bzw. Hersteller-ID **0x0845 (2117)** mit Datenbeginn
`14 85`.

## Befehle (nur lesen)

Befehle sind ASCII **ohne Zeilenende**. Für das Auslesen genügen:

| Befehl | Wirkung |
|---|---|
| `APP+AEN=<Token>` | Anmeldung mit dem 15-Zeichen-Token der Original-App. Antwort `MST+AEN` ok, `MST+ANE` abgelehnt, `MST+WAI` warten |
| `APP+NET` | Liste der Busteilnehmer (`MST+NET=`-Sätze); dient auch als Keepalive (alle ~8 s) |
| `APP+RDN=1` | Live-Datenstrom der Messwerte ein |

Das **Token** erzeugt die Original-App zufällig und speichert es im Gerät. Für den eigenen Zugang das Token einmal aus
der App mitschneiden (Android-HCI-Snoop, Filter `APP+AEN=`) und im Feld „PIN“ des Geräts eintragen.

## Messwerte – 8-Byte-Rahmen

Das Gateway streamt die Werte **aller** Busteilnehmer als 8-Byte-Rahmen:
`# (0x23)` · Familie · Unteradresse · Datentyp · 4 Wertbytes. 16-Bit-Werte sind Big Endian; `0000`/`FFFF` = kein Wert.
Ströme stehen als Vorzeichen + Betrag (Bit 15 = negativ, Betrag in den unteren 15 Bit → `−(Rohwert & 0x7FFF)`).

Familien u. a.: `81` Solar-Laderegler, `83`/`84` DC-DC-Lader, `85` Lithium-Akku **TEMPRA**, `86` Netzlader,
`87` Wechselrichter, `8A` Hub. Zugeordnet wird über Familie + Unteradresse.

Ausgewertet (Familie `85`, TEMPRA):

| Typ | Inhalt | Umrechnung |
|---|---|---|
| `02` | Spannung / Strom | V = W1W2 / 100 (nur > 5 V), A = W3W4 / 100 mit Vorzeichen |
| `07` | Nennkapazität | Ah = W3W4 |
| `0B` | Ladezustand | % = W1 |
| `0C` | Temperatur | °C = (W1W2 − 500) / 10 |
| `0E` | Gesundheit | % = W1 |
| `36` | Restenergie | Wh = W1W2 |
| `56` / `57` | Zellen 1–4 | V = jeweils / 1000 |
| `60` | Status | W1 Bits 7–6: 1 ein, 2 Standby; W2 Bit 1 Ladebooster aktiv, Bit 0 Heizung ein |
| `F0`/`F1`/`F2` | Alarm-/Fehlerbits | 32-Bit-Felder |

Die Rahmen von DC-DC (`83`/`84`), Netzlader (`86`) und Wechselrichter (`87`) sowie das Verhalten eines Laderegler-
Hubs (SC330/SC480) sind noch nicht an echten Geräten aufgenommen.

## Weg 2: direkt am N-BUS-Kabel (LIN 19200, passiv)

Der **N-BUS** ist ein LIN-Bus mit 19200 Baud (8N1). Statt das Bluetooth-Gateway zu nutzen, kann das Panel über einen
**LIN-Transceiver** direkt am Buskabel mithören. Es sendet dabei **nie** (TX bleibt frei, kein Master-Pull-up, kein
Token) – es verhält sich wie ein zweites, stilles Anzeigegerät.

**Transceiver:** TJA1027 (bevorzugt; `VIO` an 3,3 V ⇒ pegelrichtiges RXD) oder TJA1021. `RXD` des Transceivers an den
eingestellten RX-Pin des Panels, `GND` gemeinsam, Versorgung 12 V vom Bus, `EN`/`STB` auf aktiv. Jumper/Mode = Slave.

**N-BUS-Stecker (RJ12):** Pin 3 = LIN-Datenader, Pin 2 = GND, Pin 1/5 = +12 V (herstellertypisch – vor dem Anklemmen
mit dem Messgerät prüfen).

**Rahmen:** Die Geräte antworten auf zyklische Master-Diagnose-Anfragen. Ein Antwortrahmen hat die LIN-PID `0x7D`
und die Nutzlast `NAD, PCI=0x06, SID=0xF4, reg, d0..d3` + LIN-Classic-Prüfsumme (Summe der 8 Datenbytes mit
Übertrags-Umlauf, invertiert). `NAD` ist das Gerät (`0x85` TEMPRA-Akku, `0x81` Solar), `reg` die Messgröße, `d0..d3`
die vier Wertbytes – **dieselben Datentyp-Codes wie beim Bluetooth-Weg** (Tabelle oben). Rahmen werden an der
Idle-Lücke (> 1500 µs ohne Zeichen) voneinander getrennt; Break-Erkennung ist nicht nötig.

In dieser Firmware wird (v1) nur **ein** TEMPRA-Akku (NAD `0x85`) ausgewertet. Mehrere Akkus am selben Bus (beide
NAD `0x85`, Unterscheidung über die Zyklusstruktur, die `0x81` begrenzt) sind noch offen.

Protokollwissen für den Kabel-Weg aus Wannesgarrevoet/nbus-esp32 (MIT) und der privaten App-Auswertung – eigene
Umsetzung.

## Bewusst nicht eingebaut (sicherheitsrelevant)

Schreibbefehle zum Abschalten des Netzes/Trennen des Akkus, zum Ändern von Ladeprofil, Kapazität, Batterietyp oder
eigenen Spannungs-/Stromgrenzen sowie alle Firmware-Befehle sind **nicht** Teil der Firmware. Sie umgehen bzw.
verändern Schutzfunktionen des Geräts und gehören – wenn überhaupt – hinter einen eigenen Build-Schalter, ab Werk aus.
