# 📡 IR-Satellit (Infrarot-Fernbedienung)

**Weboberfläche des Satelliten → IR-Sender** · Stand: *Beta, an keinem Gerät getestet* · seit 0.2.28

Manche Geräte im Wohnwagen haben nur eine **Infrarot-Fernbedienung** – Dachlüfter (MaxxFan), Klimaanlagen (Truma
Saphir) und andere. Ein Satellit mit **mehreren IR-LEDs**, die in alle Richtungen strahlen, ersetzt die Fernbedienung
für den ganzen Wohnwagen. Die Geräte erscheinen am Panel als Kachel **„Klima“** und werden dort bedient (Ein/Aus,
Modus, Soll, Lüfter).

> IR ist eine Einbahnstraße: Das Gerät meldet nichts zurück. Die Kachel zeigt, was zuletzt gesendet wurde. Wer an der
> Original-Fernbedienung etwas ändert, sieht das am Panel nicht.

## Geräte

| Gerät | Was geht | Seite |
|---|---|---|
| **MaxxFan Deluxe** (MaxxAir) | Ein/Aus, Abluft / Zuluft / Umluft (Deckel zu) / Auto mit Soll-Temperatur, Tempo 10–100 % | unten |
| **Truma Saphir** (ohne CP Plus) | Tasten der Original-Fernbedienung anlernen, am Panel als Schalter | unten |
| **jedes andere IR-Gerät** | bis zu 6 angelernte Tasten | unten |

## Bauteile und Anschluss

- Ein Satellit mit **ESP32-C3, -S3 oder -C6** – [Satelliten-Platinen](Satelliten-Platinen). Der klassische ESP32
  (WROOM, esp32dev) hat dafür zu wenig schnellen Speicher (IRAM); dort fehlt die Karte „IR-Sender“.
- **IR-LEDs 940 nm** (z. B. TSAL6200, SFH 4544 o. ä., 5 mm, 100 mA): 2–6 Stück, auf das Gehäuse verteilt in
  verschiedene Richtungen (Decke, Fenster, Dachlüfter). An einer hellen Decke reicht oft eine LED, weil die Decke das
  Licht verteilt.
- Ein **N-Kanal-MOSFET mit Logikpegel** (z. B. IRLZ44N, AO3400, IRLML6344) oder NPN-Transistor (BC337 mit 1 kΩ an der
  Basis) – der GPIO allein schafft nur wenige mA.
- Je LED-Strang ein Vorwiderstand.

```
 +5 V ──[R]──|>|──|>|──┐            Strang: 2 IR-LEDs in Reihe, R = 22 Ω (5 V, ca. 100 mA Spitze)
 +5 V ──[R]──|>|──|>|──┤            weitere Stränge parallel
                       │ Drain
 GPIO ──[100 Ω]──── Gate  MOSFET (AO3400 / IRLZ44N)
        [100 kΩ] Gate → GND (hält aus beim Start)
                       │ Source
 GND ──────────────────┘
```

- Die LEDs blinken nur kurz (38 kHz, etwa ⅓ an) – Spitzenstrom bis 100 mA je Strang ist in Ordnung, der Mittelwert ist
  klein. 5 V vom Satelliten-Netzteil, nicht vom 3,3-V-Regler.
- Mit dem Handy prüfen: Die Kamera zeigt IR-Licht als violettes Leuchten, wenn am Panel geschaltet wird.

## Einrichten

1. Weboberfläche des Satelliten → **IR-Sender** → GPIO der LED-Stufe eintragen, Geräte ankreuzen (z. B. **MaxxFan
   Deluxe**) → **Speichern**. „Bereit“ erscheint.
2. Am Panel im Editor die Kachel **„Klima“** des Satelliten (z. B. „MaxxFan Deluxe (IR)“) aufs Panel ziehen.

## MaxxFan Deluxe

- **Modi:** **Abluft** (Deckel auf, saugt raus), **Zuluft** (Deckel auf, bläst rein), **Umluft** (Deckel zu,
  Deckenventilator), **Auto** (Thermostat: der Lüfter regelt nach der **Soll-Temperatur**).
- **Lüfter:** 10, 30, 50, 70, 90, 100 % – eine Stufe wählen schaltet von Auto auf Abluft (wie an der Fernbedienung).
- Jeder Befehl enthält den ganzen Zustand (Ein/Aus, Richtung, Deckel, Tempo, Soll) – ein verpasster Befehl wird mit dem
  nächsten richtig.
- Protokollwissen aus [brown-studios/esphome-maxxfan-protocol](https://github.com/brown-studios/esphome-maxxfan-protocol)
  (MIT, Jeff Brown) und [mcgyver78/dbus-maxxfan](https://github.com/mcgyver78/dbus-maxxfan) (MIT), eigene Umsetzung:
  [docs/protokolle/maxxfan_ir.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/maxxfan_ir.md).

## Tasten anlernen (z. B. Truma Saphir)

Der IR-Code des Truma Saphir ist nicht entschlüsselt. Deshalb lernt der Satellit die Tasten der **Original-
Fernbedienung** an und sendet sie später genauso wieder. Das geht mit fast jeder IR-Fernbedienung (38 kHz).

**Zusätzlich nötig:** ein **IR-Empfänger** TSOP38238, TSOP4838 oder VS1838B (3 Beinchen, 3,3 V) an einem zweiten GPIO.
Er wird nur zum Anlernen gebraucht und kann danach wieder ab.

```
 TSOP38238 / VS1838B (von vorn, Kuppel zu dir)
   OUT ─────────── GPIO (z. B. 27)
   GND ─────────── GND
   VS  ──[100 Ω]── 3,3 V   (+ 4,7 µF von VS nach GND, gegen Störungen)
```

Bei VS1838B-Modulen auf kleiner Platine ist die Reihenfolge oft anders aufgedruckt (S / − / +) – nach Aufdruck
anschließen.

1. Weboberfläche des Satelliten → **IR-Sender** → **IR-Empfänger (GPIO)** eintragen → **Speichern**.
2. Bei einer Taste **Namen** eintragen (z. B. „Saphir Kühlen 22 °C“), **An anlernen** drücken, die Fernbedienung aus
   etwa 10 cm auf den Empfänger richten und die Taste **einmal** drücken. „Angelernt: … Flanken“ erscheint.
3. Optional **Aus anlernen** (z. B. die Aus-Taste der Fernbedienung): Dann ist es am Panel ein **Schalter** mit
   Zustand (an = An-Code, aus = Aus-Code). Ohne Aus-Code ist es ein **Taster**, der bei jedem Einschalten den Code sendet.
4. **Testen** sendet den An-Code über die IR-LEDs. Die Tasten erscheinen am Panel als Schalter des Satelliten
   („switch90“ … „switch95“) und lassen sich wie jeder Schalter aufs Panel ziehen, in Regeln und in Home Assistant nutzen.

**Gut zu wissen**
- Klimaanlagen-Fernbedienungen senden mit **jedem** Tastendruck den ganzen Zustand (Modus, Temperatur, Lüfter). Eine
  angelernte Taste stellt also genau den Zustand ein, der beim Anlernen auf der Fernbedienung stand – für den Saphir
  z. B. „Kühlen 22 °C Auto“ als eine Taste, „Heizen 20 °C“ als zweite und „Aus“ als Aus-Code.
- Bis zu **6 Tasten**, zusammen bis 6000 Byte (ein Klima-Code braucht etwa 300–600 Byte). Gespeichert im Satelliten,
  bleibt bei Updates erhalten.
- Kommt „Nichts empfangen“: Verdrahtung und GPIO prüfen, näher rangehen, keine Leuchtstofflampe/Sonne direkt auf den
  Empfänger. Kommt „Nur Störungen empfangen“: noch einmal, Taste kurz drücken.
- Der Empfänger hört nur während des Anlernens (höchstens 20 s), sonst ist der GPIO ruhig.

---

← Zurück zu [Satelliten](Satelliten)
