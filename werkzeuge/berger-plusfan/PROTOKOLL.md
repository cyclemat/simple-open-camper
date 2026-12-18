# Berger Plus Fan – Funk der Fernbedienung (Stand 2026-12-18, aus eigenen Mitschnitten)

FB 3J-PF (FCC 2BNB6-PLUSFAN-RC). Mitschnitt mit nice!nano (nRF52840), Firmware `src/main.cpp`, Rohdaten `tasten/*.log`.

## Funk
- GFSK, **2 Mbit/s** (Nordic-kompatibel; 1 Mbit/250 kbit: nichts).
- Kanalsprung über **14 Kanäle 2409, 2413, 2417, 2422, 2426, 2430, 2435, 2440, 2445, 2450, 2455, 2460, 2465, 2470 MHz**,
  **64 ms je Kanal**, feste Reihenfolge aufsteigend, Durchlauf ~0,96 s (2402/2480 nur schwach gesehen).
- FB sendet nach einem Tastendruck eine Weile dauernd (alle 2–3 ms ein Paket), dann Ruhe. Ohne Batterie nichts.
- Lange Präambel (0101…), danach Sync-Wort **`18 02 27 B9`** (Bitfolge direkt, MSB zuerst). Feste nRF-Adresse darauf
  ergab keine Treffer (Präambel/Sync passt nicht zum nRF-Schema) – Empfang mit Behelfsmuster `preset 6` + Ausrichten am PC
  (`align.py`).

## Paket nach dem Sync-Wort (Bytes)
| Byte | Inhalt |
|---|---|
| 0 | Zähler (+1 je Paketgruppe) |
| 1 | `90`/`91`/`92` – jedes Paket 3× wiederholt |
| 2–3 | 16-Bit-Zähler (LE), steigt |
| 4–7 | `50 80 9C 88` (fest) |
| 8–18 | `00` |
| 19–21 | `02 22 0C` (fest) |
| 22 | `00` |
| 23 | steigt mit der Zeit |
| 24 | `03` |
| **25** | **Tastencode** |
| 26 | `01` |
| 27–28 | `00 00` |
| 29–32 | `C2 ED C5 1D` – vermutlich Kennung dieser FB |
| 33–34 | `16 02` |
| 35 | steigt mit der Zeit (keine einfache Summe/XOR über einen Bereich) |
| 36–37 | `65 03` |
| 38… | `00` |

## Tastencodes (Byte 25)
| Taste | Code |
|---|---|
| Power | `57` |
| In/Out | `58` |
| A (Automatik) | `59` |
| Plus | `5A` |
| Minus | `5B` |
| Licht | `5C` |
| Klappe auf | `5D` |
| Klappe zu | `5E` |

## Byte 23 und 35
- Beide steigen je Paketgruppe (Byte 0) um +1 bzw. +4 im Wechsel – offenbar zwei laufende Zähler (Zeit/Rollcode).
- Byte 35 ist **keine** Summe/XOR/Nibble-Summe über irgendeinen Bereich (bestes Muster passt nur auf 58 von 569 Paketen).
- Gleiches Byte 23 bedeutet nicht gleiches Byte 35, es ist also keine feste Funktion von Byte 23.
- Weg zum Nachsenden: erst prüfen, ob der Lüfter ein **unverändert wiederholtes** Paket annimmt (Replay-Test).

## Senden (Firmware ab 2026-12-18)
- Neue Befehle: `txclr`, `txadd <hex>`, `txgo <sek> [MHz|hop]`, `txpow <dBm>`. Sendet nur auf `txgo`, max 10 s.
- Getestet: 60-Byte-Paket, 2440 MHz, 8 dBm → 1089 Pakete in 2 s. Ob der Lüfter es annimmt: noch offen (Rollcode?).
- UF2 aus firmware.hex selbst gebaut (Family 0xADA52840, App ab 0x26000), drag-and-drop am nice!nano bestätigt.

## Kit für Fremd-Lüfter (kit\, Berger-PlusFan-Kit.zip)
- Windows-Satz ohne Installation: firmware.uf2, START.bat, assistent.ps1 (PowerShell), ANLEITUNG.txt (DE/EN).
- Assistent: Port-Suche (überspringt Bluetooth-COMs), nimmt 8 Tasten + Koppeln auf, optionaler Sende-Test.
- WICHTIG: Bekannter muss mit SEINER Fernbedienung aufnehmen (eigene Kennung Byte 29–32) und an SEINEN Lüfter senden.

## Panel-Anschluss (UART, ab 2026-12-18 eingebaut, an Draht noch ungetestet = Beta)
- Zweite serielle Schnittstelle: **TX = P0.06, RX = P0.08, GND**, 115200 8N1, 3,3 V (UARTE1, register-direkt).
- Verdrahtung: nano TX (P0.06) → Panel RX; nano RX (P0.08) ← Panel TX; GND gemeinsam.
- Das Panel schickt dieselben Textbefehle wie über USB (z. B. `txadd …`, `txgo 3 hop`). Antworten auf UART-Befehle
  kommen über die UART zurück; der schnelle Sniff-Strom NICHT (nur die Quelle des letzten Befehls bekommt die Ausgabe).

## Panel-Sender (nächster Schritt, erst nach erfolgreichem Replay-Test)
- P4 hat keinen passenden 2,4-GHz-Funk → nice!nano bleibt als UART-Funkzusatz am Panel (siehe oben).
- Dann komfortabler Panel-Befehl `fan <taste>` + gespeicherte Pakete. Baue ich erst, wenn der Lüfter ein Replay annimmt.

## Offen
- Mehrere steigende Zähler (Byte 0, 2–3, 23, 35) – Rollcode? Akzeptiert der Lüfter ein wiederholtes Paket?
- Koppeln: Lüfter einschalten, innerhalb 20 s In/Out + Licht gleichzeitig – noch nicht mitgeschnitten.
- Funkt der Lüfter zurück?
- Kein Sendetest bisher (nice!nano sendet nichts).
