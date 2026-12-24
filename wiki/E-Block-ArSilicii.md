# 🔌 ArSilicii (TTK-Bus, z. B. CP5L24 / AL-BK20, Bedienteil CP5-TTK)

Stand: *in Vorbereitung – noch nicht eingebaut* · Anbindung: Eindraht-Bus (LIN-Pegel, 19 200 Baud)

Elektroblöcke von **ArSilicii** stecken in vielen italienischen Reisemobilen (z. B. Rimor, Giottiline). Elektroblock
(„Masterbox“ im E-Fach) und Bedienteil an der Wand reden über den **TTK-Bus** – so nennt ArSilicii den Bus zu seinen
Bedienteilen (auch „S-TTK“). Diese Seite sammelt, was über den Bus bekannt ist. Wer so einen Block hat und mittesten
möchte: bitte im [Discord](https://discord.gg/wvPvU5Mc6G) melden.

> Ob alle ArSilicii-Blöcke (auch „S-TTK“) genau so reden, ist **nicht geprüft**. Die Angaben unten stammen von einem
> CP5L24 (Giottiline W63).

## Geplant

| Wert | Richtung |
|---|---|
| Aufbau- und Starterbatterie | Spannung (0,1 V genau) |
| Frischwasser S1 | Stufen niedrig / mittel / voll, Überlauf |
| Grauwasser S2, S3 | Stufen niedrig / mittel / voll |
| Landstrom, „Sicherung draußen“ | an/aus |
| Licht, Außenlicht, Wasserpumpe | Zustand; schalten nur, wenn das Panel das Bedienteil ersetzt |

## Anschluss (vorläufig)

Gebraucht wird ein **LIN-Transceiver** – dasselbe grüne **TJA1021-Modul** wie bei Truma (oder ein TJA1027 mit
`VIO` an 3,3 V). Im Original-Bedienteil steckt ebenfalls ein LIN-Baustein (TJA2020).

- **LIN** an die Datenader des TTK-Steckers, **GND** an Masse, **VBAT** an 12 V; RX/TX an den Satelliten bzw. das
  Panel wie bei Truma.
- Die Bus-Stecker sind 4-polig: ein Aderpaar versorgt kleine Lasten, das andere führt die Daten. **Welche Ader die
  Daten trägt, vorher messen:** sie liegt in Ruhe bei etwa 12 V und flackert im Betrieb.
- **Nur mithören** (Bedienteil bleibt dran, ist der Master): TX frei lassen, am Modul **keinen Master-Widerstand**
  (1 kΩ) aktivieren.
- **Bedienteil ersetzen** (Panel schaltet selbst): Bedienteil abstecken, am Modul den **Master-Widerstand**
  (1 kΩ mit Diode nach 12 V) aktivieren – sonst stören sich zwei Master.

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

Die Bedeutung der übrigen Kennungen (`49`, `55`, `A6`, `8B`, `64`) ist noch unbekannt.

## Quellen

- Protokollwissen aus [pkoevesdi/ars2mqtt](https://github.com/pkoevesdi/ars2mqtt) (Mitschnitt an einem CP5L24,
  dort auch eine MQTT-Brücke) – **ohne Lizenz, daher nur Wissen übernommen**, eigene Umsetzung. Danke!
- ArSilicii-Handbücher: [DCC-530](https://www.manualslib.com/manual/2437560/Arsilicii-Dcc-530.html?page=11)
  (TTK-Bus mit ArSilicii-Bedienteilen), [AL-BK20](https://www.manualslib.de/manual/685837/Arsilicii-Al-Bk20.html).

---

← [E-Blocks](E-Blocks) · [Startseite](Home) · 🇬🇧 [English](EN-E-Block-ArSilicii)
