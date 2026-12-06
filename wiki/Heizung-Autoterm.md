# 🔥 Autoterm Air 2D/4D (Planar) per Kabel

**Einstellungen → Gas/Heizung → Heizung per Kabel** (Editor: Reiter Gas/Heizung) · Stand: *Beta, an keiner Heizung
getestet* · Anbindung: UART (2400 Baud, **5-V-Pegel**) · seit 0.2.28

Die russische bzw. lettische Dieselheizung **Autoterm Air 2D / 4D** (früher **Planar 2D / 4D / 44D**) hängt mit
einer seriellen Leitung am Panel oder an einem [Satelliten](Satelliten). Sie bekommt dieselbe Heizungskachel wie die
Truma (Gerät „Autoterm“).

## Was geht

- **Ein/Aus**, Modus **Temperatur** (Soll 1–30 °C), **Leistung** (Stufe 0–9) und **Lüften** (Stufe 1–10).
- Leistungsstufe in der Reihe **„Lüfter“** des Heizungsfensters (0, 2, 4, 6, 8, 9).
- Anzeige: Zustand (Aus, Startet, Läuft, Fährt herunter, Lüftet), Raumtemperatur (Fühler der Heizung oder externer
  Fühler), Bordspannung.
- Noch nicht: Fehlercodes, Flammen-/Gehäusetemperatur, Pumpenfrequenz (im Protokoll noch nicht entschlüsselt). Die
  Weboberfläche zeigt zum Testen den letzten Statusrahmen als Hex an – bitte bei Problemen mitschicken.

## Anschluss

> ⚠️ **Die Heizung arbeitet mit 5 V, der ESP32 mit 3,3 V.** Immer einen **Pegelwandler** oder besser einen
> **Signaltrenner** (z. B. **ADUM1201**) dazwischen. Masse gemeinsam (bzw. beim Trenner: Heizungsseite an Masse der
> Heizung).

Die Bedienteil-Leitung der Heizung hat eine **grüne** und eine **weiße** Ader:

| Ader an der Heizung | Richtung | ESP32 |
|---|---|---|
| **Grün** (Sendeleitung der Heizung) | Heizung → ESP32 | **RX** |
| **Weiß** (Empfangsleitung der Heizung) | ESP32 → Heizung | **TX** |
| Masse | – | GND |

**Zwei Arten:**

1. **Ohne Bedienteil** (einfach): Bedienteil abstecken, Heizung an RX/TX. Panel bzw. Satellit fragt die Heizung alle
   2 s selbst ab. Felder **Bedienteil: RX/TX** auf **-1** lassen.
2. **Mit Bedienteil (durchschleifen):** Das Original-Bedienteil bleibt in Betrieb. Die Leitung wird aufgetrennt:
   Heizung an **RX/TX**, Bedienteil an die **zweite Schnittstelle** (Bedienteil: RX = weiße Ader vom Bedienteil,
   Bedienteil: TX = grüne Ader zum Bedienteil). Das Panel reicht alle Rahmen in beide Richtungen durch und fügt seine
   Befehle direkt nach einer Antwort der Heizung ein. Beide Wege brauchen einen Pegelwandler (ADUM1201 hat zwei Kanäle
   je Richtung – zwei Stück nehmen).

```
 Heizung grün ──►[ADUM1201]──► RX (z. B. GPIO 16)       Bedienteil weiß ──►[ADUM1201]──► Bedienteil-RX (z. B. GPIO 5)
 Heizung weiß ◄──[ADUM1201]◄── TX (z. B. GPIO 17)       Bedienteil grün ◄──[ADUM1201]◄── Bedienteil-TX (z. B. GPIO 4)
```

Kommt nichts an, **RX und TX tauschen**. Nur Pins nehmen, die am Board frei sind.

## Einrichten

1. **Gas/Heizung → Heizung per Kabel → Heizung: „Autoterm Air 2D/4D (Planar, UART, Beta)“**.
2. Schnittstelle (UART1/2), **RX** und **TX** eintragen; bei Bedarf die Bedienteil-Pins.
3. **Temperaturfühler:** Fühler der Heizung (Ansaugluft) oder externer Fühler (am Anschluss der Heizung).
4. Die Zeile darunter zeigt „Schnittstelle läuft“ bzw. den Fehler (Pins doppelt, Schnittstelle belegt …).

Am Satelliten: Weboberfläche des Satelliten → **Heizung per Kabel (LIN / UART)** – gleiche Felder.

## Gut zu wissen

- Es läuft immer nur **eine** Kabel-Heizung (CP Plus, Combi direkt, Alde, Autoterm **oder** Webasto).
- Einschalten aus dem Zustand „Aus“ startet die Heizung (Startbefehl), weitere Änderungen werden im Betrieb
  übernommen; Ausschalten fährt die Heizung regulär herunter (Nachlauf).
- Protokollwissen aus [timokovanen/esphome-autoterm](https://github.com/timokovanen/esphome-autoterm) (Apache-2.0),
  eigene Umsetzung: [docs/protokolle/autoterm_uart.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/autoterm_uart.md).

---

← Zurück zu [Heizung](Heizung)
