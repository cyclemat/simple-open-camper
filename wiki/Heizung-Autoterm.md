# 🔥 Autoterm Air 2D/4D (Planar) per Kabel oder Bluetooth-Adapter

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
- **Fehlercodes mit Text** (z. B. „Fehler 13: keine Zündung“) und die **Phase** (Vorglühen, Zündung, Heizen …) im
  Zustand *(seit 0.2.41, Beta)*.
- Noch nicht: Pumpenfrequenz. Die Weboberfläche zeigt zum Testen den letzten Statusrahmen als Hex an – bitte bei
  Problemen mitschicken.
- **Ohne Kabel:** über den originalen **Autoterm-Bluetooth-Adapter** – siehe [unten](#bluetooth-adapter).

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

## Bluetooth-Adapter

*(Beta, seit 0.2.41, an keiner Heizung getestet)*

Wer den originalen **Autoterm-Bluetooth-Adapter** hat (App **„Autoterm Connect 2“**, Bluetooth-Name z. B. „BLE pult“,
„PU-28“ oder „Autoterm…“), braucht kein Kabel zum Panel:

1. **Einstellungen → Gas/Heizung → Heizung suchen** (Editor: Reiter Gas/Heizung). Der Adapter wird als
   Dieselheizung erkannt und heißt danach „Autoterm (Bluetooth-Adapter)“. Erscheint er nur unter „Andere
   Bluetooth-Geräte“, von Hand als **Dieselheizung** hinzufügen.
2. Die **App muss getrennt sein** – der Adapter nimmt nur eine Verbindung an.
3. Das Panel verbindet sich alle 20 s kurz (bei einem Befehl sofort), liest Einstellungen und Status und trennt wieder.

Bedienung wie bei den anderen [Dieselheizungen](Heizung-Diesel): **Ein/Aus**, **Stufe 1–10** (= Leistung 0–9 der
Heizung) oder **Solltemperatur 1–30 °C**. Angezeigt werden Zustand, Phase, Raumtemperatur, Flammfühler, Spannung und
der Fehler mit Text.

> 🛡️ **Bewusst nicht eingebaut:** Entsperren nach Fehler, Kraftstoffpumpe füllen und Gebläse-Test. Diese Funktionen
> umgehen Schutzfunktionen der Heizung und bleiben in der Autoterm-App. Bei einem Fehlercode schaltet das Panel die
> Heizung nur noch aus, nicht ein.

## Gut zu wissen

- Es läuft immer nur **eine** Kabel-Heizung (CP Plus, Combi direkt, Alde, Autoterm **oder** Webasto).
- Einschalten aus dem Zustand „Aus“ startet die Heizung (Startbefehl), weitere Änderungen werden im Betrieb
  übernommen; Ausschalten fährt die Heizung regulär herunter (Nachlauf).
- Zum Testen am Kabel und am Adapter: **Debug-Log** einschalten – Fehler und Befehle stehen dort („Autoterm: …“).
- Protokollwissen aus [timokovanen/esphome-autoterm](https://github.com/timokovanen/esphome-autoterm) (Apache-2.0),
  eigene Umsetzung: [docs/protokolle/autoterm_uart.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/autoterm_uart.md).

---

← Zurück zu [Heizung](Heizung)
