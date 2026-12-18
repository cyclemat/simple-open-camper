# 🌀 Berger Plus Fan (Dachlüfter) – in Arbeit

Der Dachlüfter **Berger Plus Fan** wird über eine **2,4-GHz-Funkfernbedienung**
(FCC 2BNB6-PLUSFAN-RC) bedient. Wir untersuchen das Funkprotokoll, damit sich der
Lüfter später aus Simple Open Camper steuern lässt. **Noch nicht fertig** – wer
einen Lüfter hat, kann mithelfen.

> Status: Reverse Engineering läuft. Mitlesen funktioniert, Nachsenden wird gerade
> getestet. Chip/Modul: [bei Amazon](https://link.amazon/B0dsEN4Sl).

## Was bisher bekannt ist
- 2,4 GHz **GFSK, 2 Mbit/s**, Nordic-kompatibel.
- Sprung über **14 Kanäle** (2409–2470 MHz), je 64 ms.
- Jedes Paket beginnt nach dem Sync-Wort `18 02 27 B9`.
- **Tastencode** steht in einem festen Byte (Power, In/Out, Automatik, Plus, Minus,
  Licht, Klappe auf, Klappe zu – alle bekannt).
- Jede Fernbedienung hat eine eigene **Kennung** (4 Byte).
- Offen: ob die Pakete einen **wechselnden Code (Rollcode)** enthalten, den der Lüfter
  prüft. Das entscheidet, ob einfaches Nachsenden reicht.

Alle Details, Rohmitschnitte und Werkzeuge:
[werkzeuge/berger-plusfan](https://github.com/cyclemat/simple-open-camper/tree/beta/werkzeuge/berger-plusfan)
(siehe `PROTOKOLL.md`).

## Mithelfen
Mit einem **nice!nano (nRF52840)** und dem fertigen Windows-Satz (ohne Installation)
kannst du deine eigene Fernbedienung aufnehmen und einen Sende-Test an deinem Lüfter
machen. Die Aufnahmen bitte beisteuern – siehe [Mitmachen](Mitmachen). Der Satz liegt
im Ordner oben unter `kit/`.

## Anschluss ans Panel (geplant) · *(Beta, noch nicht an echter Verdrahtung getestet)*
Das Panel hat selbst keinen passenden 2,4-GHz-Funk. Der nice!nano bleibt deshalb als
kleiner Funk-Zusatz am Panel und bekommt über eine serielle Leitung (UART) dieselben
Befehle. Belegung:

| nice!nano | → | Panel |
|---|---|---|
| **P0.06 (TX)** | → | RX |
| **P0.08 (RX)** | ← | TX |
| **GND** | – | GND |

115200 Baud, 8N1, 3,3 V. Der komfortable Panel-Befehl (`fan <Taste>`) kommt, sobald
der Sende-Test zeigt, dass der Lüfter ein nachgesendetes Paket annimmt.

---

← Zurück zu [Geräte ohne Unterstützung](Nicht-unterstuetzte-Geraete) · [Startseite](Home)
