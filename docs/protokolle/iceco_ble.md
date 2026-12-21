# Iceco-Kühlbox über Bluetooth LE

Stand 0.2.55 *(Beta, an echter Hardware ungetestet)*.

**Quelle:** Protokollwissen aus [jeremyroe/HA-Iceco-Integration](https://github.com/jeremyroe/HA-Iceco-Integration)
(MIT-Lizenz). Eigene Umsetzung in `src/bms.cpp` (`iceco_connect`, `iceco_line`, `iceco_poll`).

## Verbindung

| | |
|---|---|
| Werbename | `SimpleBLEPeripheral` |
| Dienst | `FFF0` |
| Schreiben | `FFF1` (ohne Bestätigung) |
| Benachrichtigung | `FFF4` |
| Kopplung | keine |

- Die Box nimmt nur **eine** Verbindung gleichzeitig an – Iceco-App vorher trennen.
- **Der Verbindungsaufbau schaltet eine ausgeschaltete Box wieder ein.** Das Panel hält deshalb eine Dauerverbindung
  (sonst würde jedes kurze Abfragen die Box einschalten).

## Meldungen der Box (ASCII, Notify FFF4)

Primärzeile (beginnt mit Komma):

```
,<SollLinks>,<SollRechts>,<Akkuschutz 1-3>,<Spannung x10>,<Zustand>
```

- Soll-Temperaturen immer in °C.
- Zustand: `0` aus, `1` an, `2` an + Tastensperre.

Sekundärzeile:

```
/S00/U/<Zonen>,<eco>,<Einheit 1=°C 2=°F>,<IstLinks>,<IstRechts>
```

- Ist-Temperaturen in der Anzeige-Einheit der Box (bei °F rechnet das Panel um).
- `eco`: Der Code der Vorlage wertet `1` als ECO, ihre PROTOCOL.md beschreibt es umgekehrt. Übernommen ist der Code
  (der im Einsatz ist) – **unsicher**, bitte melden, falls ECO/MAX vertauscht angezeigt wird.

## Befehle (Schreiben FFF1, mit Zeilenende `\n`)

| Befehl | Wirkung |
|---|---|
| `/S03/1/<v>` | Soll links (positiv `%03d`, negativ `-%02d`, z. B. `005`, `-18`) |
| `/S05/1/<v>` | Soll rechts |
| `/S00/1/-01` | Ein/Aus **umschalten** (kein fester Ein- oder Aus-Befehl) |
| `/S01/1/001` / `000` | ECO / MAX |
| `/S06/1/002` / `001` | Tastensperre an / aus |

Weil Ein/Aus nur umschaltet, sendet das Panel den Befehl nur, wenn der gemeldete Zustand vom gewünschten abweicht, und
dann nur einmal, bis eine neue Statuszeile kommt.

Soll-Bereich im Panel: −22 … +10 °C.
