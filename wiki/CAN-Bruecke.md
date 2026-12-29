# 🔀 CAN-Brücke: wer sendet was?

Werkzeug zum Erforschen eines unbekannten CAN-Busses: Das Panel sitzt mit **zwei CAN-Anschlüssen** zwischen zwei
Geräten, reicht jede Nachricht zur anderen Seite durch und zeigt, **von welcher Seite** sie kam.
*(Beta, an keiner Hardware getestet – nur P4-Panels, ab 0.2.70)*

[English version](EN-CAN-Bridge)

## Wozu?

CAN-Nachrichten haben keinen Absender. Wer nur mithört (`mitschnitt can`, [Diagnose-Seite](Diagnose)), sieht alle
Nachrichten, aber nie, **welches Gerät** sie geschickt hat. Genau das will man aber wissen, wenn man z. B. ein
Bedienpult ersetzen möchte: Welche Nachrichten kommen vom Pult, welche vom Netzteil?

Die Brücke trennt die Leitung zwischen den beiden Geräten auf und setzt sich dazwischen:

```
Bedienpult ──── Seite A ──┐            ┌── Seite B ──── Netzteil / E-Block
                      Transceiver   Transceiver
                          └── P4-Panel ──┘
```

Alles, was auf Seite A ankommt, sendet das Panel auf Seite B weiter und umgekehrt. Die beiden Geräte merken davon
nichts (außer wenigen Millisekunden Verzögerung), und das Panel weiß bei jeder Nachricht, woher sie kam.

## Das brauchst du

- ein **P4-Panel** (z. B. CrowPanel Advanced 7") mit Firmware ab 0.2.70 – nur der ESP32-P4 hat genug CAN-Bausteine
- **zwei CAN-Transceiver-Module** für 3,3 V, z. B. SN65HVD230 (dieselben wie für den normalen [CAN-Bus](CAN-Bus))
- **vier freie GPIOs** am Panel (je Seite TX und RX) – welche frei sind, steht auf der Board-Seite deines Panels, z. B.
  [CrowPanel Advanced 7" P4](Board-CrowPanel-Advanced-7-P4) (Steckleiste J7)
- einen PC mit USB-Kabel zum Panel und Chrome/Edge für die [Diagnose-Seite](Diagnose) (oder ein anderes serielles Terminal)
- die **Bitrate** des Busses (bei Swift/Sterling mit Sargent 125 kbit/s; sonst vorher mit `mitschnitt can` ausprobieren)

## Anschließen

![CAN-Brücke: Panel mit zwei Transceivern zwischen zwei Geräten (Schaltbild)](https://raw.githubusercontent.com/cyclemat/simple-open-camper/beta/docs/bilder/can_bruecke_anschluss.svg)

> **Vorher lesen:** Solange die Brücke nicht läuft (Panel aus, neu gestartet, `canbruecke stop`), sind die beiden
> Seiten **getrennt** – das Bedienpult erreicht sein Gerät dann nicht. Nur an Bussen einsetzen, bei denen das
> unkritisch ist (Wohnraum-Bus). **Nicht** am Antriebs-/Fahrzeug-CAN eines fahrenden Fahrzeugs.

1. Anlage stromlos machen, dann die CAN-Leitung zwischen den beiden Geräten auftrennen (am einfachsten an einem Stecker
   mit einem Zwischenstück). **Plus und Masse bleiben durchverbunden** – aufgetrennt werden nur CAN-H und CAN-L.
2. **Seite A** (z. B. Bedienpult): CAN-H und CAN-L an Transceiver 1.
3. **Seite B** (z. B. Netzteil): CAN-H und CAN-L an Transceiver 2.
4. Beide Transceiver ans Panel:

| Transceiver | Panel |
|---|---|
| 3V3 | 3,3 V |
| GND | GND – **und** mit der Masse des Busses verbinden |
| Transceiver 1: CTX / CRX | TX A / RX A (zwei freie GPIOs) |
| Transceiver 2: CTX / CRX | TX B / RX B (zwei weitere freie GPIOs) |

5. **Abschluss:** Jede Seite ist jetzt ein eigener kurzer Bus und braucht 120 Ω zwischen CAN-H und CAN-L am
   Transceiver. Die meisten Module haben den Widerstand schon bestückt – dann so lassen. (Am normalen Bus wird er oft
   ausgelötet; für die Brücke wird er gebraucht.)

Beispiel CrowPanel Advanced 7" P4, Steckleiste J7: Seite A an GPIO 2 (TX) und 3 (RX), Seite B an GPIO 4 (TX) und
5 (RX) – sofern diese Pins bei dir noch nicht belegt sind. Das Panel prüft das beim Start und meldet belegte Pins.

## Starten und auswerten

Panel per USB an den PC, [Diagnose-Seite](Diagnose) öffnen, verbinden und die Befehle in die Befehlszeile tippen.

**1. Brücke starten** – Reihenfolge der Pins: TX A, RX A, TX B, RX B, dahinter die Bitrate in kbit/s (ohne Angabe 125):

```
canbruecke start 2 3 4 5 125
```

Das Panel meldet „CAN-Brücke (Beta): läuft …“. Jetzt die Anlage einschalten – das Bedienpult muss arbeiten wie immer.

**2. Ein paar Sekunden warten, dann die Liste abrufen:**

```
canbruecke
```

Beispiel (erfundene Werte):

```
CAN-Brücke (Beta): läuft seit 42 s – A TX 2 RX 3, B TX 4 RX 5, 125 kbit/s
  Seite A: empfangen 12, weitergereicht 12, zu dieser Seite nicht sendbar 0, Busfehler 0, Bus aus 0×
  Seite B: empfangen 510, weitergereicht 510, zu dieser Seite nicht sendbar 0, Busfehler 0, Bus aus 0×
  Kennung  von  Anzahl  Abstand  Inhalt zuletzt (* = hat sich geändert)
  123      A        12  3400 ms  04 C1 00 00 00 00 00 00 *
  456      B       102  410 ms   00 00 01 00 00 00 01 01 *
```

So liest du die Liste:

| Spalte | Bedeutung |
|---|---|
| Kennung | CAN-Kennung (hexadezimal) |
| von | **A** oder **B** = von dieser Seite gekommen; **P** = vom Panel selbst gesendet |
| Anzahl | wie oft seit dem Start |
| Abstand | mittlerer Abstand – regelmäßige Statusmeldungen haben einen festen Wert, Tastendrücke nicht |
| Inhalt zuletzt | die letzten Datenbytes; `*` = der Inhalt hat sich seit dem Start geändert |

**3. Gezielt Tasten drücken** und dabei mitlesen:

```
canbruecke log neu
```

Jetzt erscheint für jeden neuen oder geänderten Inhalt eine Zeile, z. B. `CANB 57.210 A>B 123 [8] 06 C1 00 …`
(`A>B` = kam von Seite A und ging zu B). Eine Taste drücken, Zeile notieren, nächste Taste. `canbruecke log alle`
zeigt jede Nachricht (höchstens 40 Zeilen je Sekunde), `canbruecke log aus` schaltet die Ausgabe ab.

**4. Beenden:**

```
canbruecke stop
```

Die Liste bleibt bis zum nächsten Start abrufbar. Danach die Leitung wieder direkt verbinden.

Den Bericht der Diagnose-Seite (Knopf „Bericht“) kannst du uns im Discord oder in einem Issue schicken.

## Virtueller Bus: Module arbeiten über die Brücke

Solange die Brücke läuft, hängen die CAN-Module des Panels (z. B. [Swift / Sterling](Fahrzeug-Swift-Sterling)) an der
Brücke statt am normalen CAN-Anschluss:

- Sie **sehen die Nachrichten beider Seiten** – Werte und Kacheln funktionieren also weiter.
- Was sie **senden**, geht an **beide Seiten** und steht in der Liste mit „P“. Das geht nur, wenn unter
  **RS485 / CAN** das Senden erlaubt ist („nur mithören“ aus) – wie am normalen Anschluss.
- Der normale CAN-Anschluss ruht solange und läuft nach `canbruecke stop` wieder wie eingestellt.

## Wenn etwas nicht geht

| Anzeige | Ursache / Abhilfe |
|---|---|
| „Pin … belegt“ beim Start | Pin wird von einem anderen Modul genutzt – andere freie GPIOs nehmen |
| empfangen 0 auf beiden Seiten | falsche Bitrate, CAN-H/CAN-L vertauscht, Masse fehlt oder TX/RX am Transceiver vertauscht |
| „zu dieser Seite nicht sendbar“ zählt hoch | auf dieser Seite antwortet niemand: Gerät aus, Leitung offen oder Abschluss fehlt |
| „Busfehler“ / „Bus aus“ zählt hoch | Abschluss (120 Ω je Seite) prüfen, Bitrate prüfen, Leitungen kurz halten |
| Bedienpult zeigt nach dem Start nichts | Anlage erst **nach** `canbruecke start` einschalten; läuft die Brücke nicht, sind die Seiten getrennt |
| „Liste voll“ | mehr als 160 verschiedene Kennungen – für sehr volle Busse ist die Brücke nicht gedacht |

## Für Bastler

- In jeder P4-Firmware enthalten; im Ruhezustand kein Arbeitsspeicher. Ausbauen beim Selbstbauen: `-DWITH_CAN_BRIDGE=0`.
- Startet nie von selbst und wird nicht gespeichert – nach einem Neustart ist die Brücke aus.
- Nur klassisches CAN (bis 8 Byte), Bitraten 50/100/125/250/500/1000 kbit/s.
- Einzelne Kennungen sperren oder verändern kann die Brücke bewusst nicht.
- Quellcode: `src/can_bridge.cpp`.
