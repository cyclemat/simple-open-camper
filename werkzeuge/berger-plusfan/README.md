# Berger Plus Fan – Funk-Werkzeuge / radio tools

Werkzeuge, um die 2,4-GHz-Funkfernbedienung des Dachlüfters **Berger Plus Fan**
(FCC 2BNB6-PLUSFAN-RC) mitzulesen und testweise nachzusenden. Ziel: den Lüfter
später aus Simple Open Camper steuern. **Noch nicht fertig** – Mithelfer willkommen.

Tools to sniff and test-replay the 2.4 GHz radio remote of the **Berger Plus Fan**
roof vent. Goal: control the fan from Simple Open Camper later. **Not finished yet** –
contributors welcome.

## Was bekannt ist / what is known
Siehe [PROTOKOLL.md](PROTOKOLL.md): Datenrate, Kanäle, Sync-Wort, Tastencodes und
der noch offene Zähler/Rollcode. See PROTOKOLL.md for data rate, channels, sync word,
button codes and the still-open counter/rolling code.

## Hardware
Ein **nice!nano (nRF52840)** am USB. Die Firmware (`src/main.cpp`, PlatformIO) hört
mit und sendet **nur auf Befehl** (`txgo`, max. 10 s). A nice!nano over USB; the
firmware listens and transmits **only on command**.

### Panel-Anschluss (UART) · *(Beta, an Draht noch ungetestet)*
Zweite serielle Schnittstelle, damit der Stick später am Panel sitzen kann und dort
dieselben Befehle bekommt: **TX = P0.06, RX = P0.08, GND**, 115200 8N1, 3,3 V.
Verdrahtung: nano TX → Panel RX, nano RX ← Panel TX, GND gemeinsam.
Second UART so the stick can sit at the panel later: TX = P0.06, RX = P0.08, GND,
115200 8N1, 3.3 V. Antworten auf UART-Befehle kommen über die UART zurück, der
schnelle Sniff-Strom nicht. *(Noch nicht an echter Verdrahtung getestet.)*

## Bauen / build
```
pio run
pio run -t upload --upload-port <COM des Bootloaders>
```
Oder fertige `kit/firmware.uf2` per UF2-Bootloader aufspielen (RST 2× gegen GND,
dann Datei aufs Laufwerk „NICENANO“ ziehen). Or flash the ready `kit/firmware.uf2`
via the UF2 bootloader.

## Mithelfen / contribute
Wer einen **kompletten Berger Plus Fan** hat, kann mit dem fertigen Satz in `kit/`
die eigene Fernbedienung aufnehmen und einen Sende-Test machen – ganz ohne
Installation (Windows). Die Aufnahmen bitte beisteuern. If you own a complete fan,
use the ready kit in `kit/` to capture your own remote and run a replay test – no
install needed (Windows). Please contribute your captures.

## Dateien / files
- `src/main.cpp` – Sniffer-/Sender-Firmware
- `kit/` – fertiger Windows-Satz (Firmware, START.bat, assistent.ps1, Anleitung)
- `tasten/*.log` – Rohmitschnitte der 8 Tasten unserer Fernbedienung
- `PROTOKOLL.md` – Auswertung des Protokolls
- `sn.py` – Befehle an den Sniffer schicken / send commands
- `align.py`, `cksum.py`, `ana_scan.py`, `probe*.py` – Auswertungshilfen / analysis helpers

## Hinweis / note
Senden ist absichtlich zurückhaltend gebaut (nur auf Befehl, kurz). Es sind dieselben
Funkbefehle wie von der Original-Fernbedienung. Transmitting is intentionally
restrained (command-only, short). Same radio commands as the original remote.
