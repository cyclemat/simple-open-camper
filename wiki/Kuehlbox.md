# Kühlbox und Kühlschrank

**Einstellungen → Kühlbox** am Panel und im Editor · Suchen und Hinzufügen im Editor unter
**Einstellungen → [Bluetooth-Suche](Bluetooth-Suche)**, am Panel unter Einstellungen → Kühlbox → Kühlbox suchen

> **Absorber-Kühlschrank kühlt im Sommer schlecht?** Ursachen, Belüftung, Lüfter und Praxistipps:
> **[Sensoren → Lüfter → Absorber-Kühlschrank](Sensoren#absorber-kühlschrank-warum-der-lüfter-hilft)**.

### 🧊 Kühlbox *(Beta, ungetestet)*

- Kompressor-Kühlboxen mit den Apps **Alpicool / Car Fridge Freezer** und **IceCube / Plug-in Festivals**, auch
  Bodega, Brass Monkey u. a. (Namen WT-…, A1-…, AK1/2/3-…), ein- und zweizonig.
- Einrichten in der [Bluetooth-Suche](Bluetooth-Suche) (Editor) bzw. am Panel unter **Kühlbox → Kühlbox suchen**, erscheint als „Kühlbox“. Beim ersten Verbinden ggf. die
  **Settings-Taste an der Box** drücken. App vorher schließen – solange sie verbunden ist, ist die Box für andere stumm.
- Kachel: Innentemperatur groß, Soll darunter (zweite Zone daneben).
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Soll ±** je Zone. Einstellungen werden immer aus dem zuletzt
  gelesenen Stand geschrieben, nichts geraten; Reset wird nie gesendet.

### 🧊 Truma Cooler C44 / C69 *(Beta, ungetestet)*

- Kompressor-Kühlboxen von Truma mit Bluetooth: **C44** (eine Zone) und **C69** (zwei Zonen).
- **Anschluss:** nur Bluetooth, keine Kabel. Box an 12 V bzw. Netzteil wie gewohnt; das Panel muss in Funkreichweite
  sein (im Fahrzeug meist kein Problem, durch Blech wird es knapp).
- **Einrichten:** Editor → Einstellungen → **[Bluetooth-Suche](Bluetooth-Suche)** → „Bluetooth-Geräte suchen“. Der
  Bluetooth-Name der Box ist nicht sicher bekannt: erscheint sie nicht unter „Kühlbox“, unter **Nicht erkannte
  Bluetooth-Geräte in der Nähe** das Gerät mit dem stärksten
  Signal (Dienste `FFF0`) wählen, **Truma Cooler C44** bzw. **C69** einstellen und **Hinzufügen**. Truma-App vorher
  schließen.
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Soll ±** (−22 … +10 °C) je Zone. Ein neues Soll schickt das
  Panel erst, wenn die Box an ist (sonst öffnet die Box ihre Temperatureingabe und ignoriert das Einschalten).
  Beim C44 schaltet das Panel nach dem Einschalten den Turbo aus.
- Abfrage alle 10 s, dazwischen ist die Box frei.

### 🧊 Dometic CFX3 / CFX5 *(Beta, ungetestet)*

- Kompressor-Kühlboxen von Dometic mit Bluetooth: **CFX3** (Name „CFX3…“) und **CFX5**, ein- und zweizonig.
- **Anschluss:** nur Bluetooth. Die Box verlangt eine Kopplung und spricht nur mit einem Gerät – Dometic-App trennen.
- **Einrichten:** an der Box im Menü die **Bluetooth-Kopplung starten** (Symbol blinkt etwa 1 Minute), dann
  in der **[Bluetooth-Suche](Bluetooth-Suche)** (am Panel: Kühlbox → Kühlbox suchen) **Hinzufügen**. Wird die Box nicht
  erkannt: in der Bluetooth-Suche unter **Nicht erkannte Bluetooth-Geräte** von Hand **„Dometic CFX3 / CFX5“** zuordnen. Nach einer Trennung ist eine CFX3 etwa eine Minute
  unsichtbar.
- **Bedienen:** Kachel lange drücken → **Ein/Aus** (ganze Box), **Soll ±** je Fach. Die Box bleibt verbunden, Änderungen
  an der Box kommen sofort.

### 🧊 Engel MT35 / MT45 *(Beta, seit 0.2.28, ungetestet)*

- Kompressor-Kühlboxen von **Engel** mit Bluetooth (geprüft von der Vorlage nur am MT45F, weitere Modelle mit
  gleichem Protokoll sollten gehen). Erkennung am Bluetooth-Dienst 0x1000 bzw. „ENGEL“ im Namen.
- **Anschluss:** nur Bluetooth, keine Kopplung, kein PIN. Engel-App vorher trennen.
- **Einrichten:** **[Bluetooth-Suche](Bluetooth-Suche)** → **Hinzufügen** (am Panel: Kühlbox → Kühlbox suchen; sonst in
  der Bluetooth-Suche unter **Nicht erkannte Bluetooth-Geräte** von Hand **„Engel MT35 / MT45“** zuordnen).
- **Anzeige:** Ist- und Soll-Temperatur, Kompressor läuft (Kachel „an“), Bordspannung. **Bedienen:** Soll −20 … +10 °C.
  **Ein/Aus geht per Bluetooth nicht** (die Box kennt keinen solchen Befehl).
- Das Panel verbindet sich alle paar Sekunden kurz, wartet auf den nächsten Statusrahmen der Box und trennt wieder.
  Protokoll: [docs/protokolle/engel_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/engel_ble.md).

### 🧊 Iceco *(Beta, seit 0.2.55, ungetestet)*

- Kompressor-Kühlboxen von **Iceco** mit Bluetooth (ein- und zweizonig). Erkennung am Werbenamen
  „SimpleBLEPeripheral“ mit Bluetooth-Dienst FFF0. Protokollwissen aus
  [HA-Iceco-Integration](https://github.com/jeremyroe/HA-Iceco-Integration) (MIT).
- **Anschluss:** nur Bluetooth, keine Kopplung, kein PIN. **Iceco-App vorher trennen** – die Box nimmt nur eine
  Verbindung an.
- **Einrichten:** **[Bluetooth-Suche](Bluetooth-Suche)** → **Hinzufügen** (am Panel: Kühlbox → Kühlbox suchen; sonst in
  der Bluetooth-Suche unter **Nicht erkannte Bluetooth-Geräte** von Hand **„Iceco“** zuordnen).
- **Anzeige:** Ist- und Soll-Temperatur je Zone, an/aus, ECO, Bordspannung. **Bedienen:** Ein/Aus und Soll −22 … +10 °C.
- **Wichtig:** Schon der Verbindungsaufbau schaltet eine ausgeschaltete Box wieder ein. Das Panel bleibt deshalb dauerhaft
  verbunden; wer die Box ganz aus haben will, entfernt sie im Panel oder schaltet das Panel-Bluetooth ab.
- ECO/MAX könnte vertauscht angezeigt werden (die Vorlage widerspricht sich da) – bitte melden.
  Protokoll: [docs/protokolle/iceco_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/iceco_ble.md).

### 🧊 Thetford-Kühlschrank am CI-Bus *(Beta, seit 0.2.28, ungetestet, nur lesen)*

- Absorber-Kühlschränke von **Thetford** (N3000/N4000, T2000) mit CI-Bus-Anschluss, wie in vielen europäischen
  Wohnwagen.
- **Anzeige:** Kühlschrank an/aus mit Energiequelle (Auto, Gas, 12 V, 230 V, Nacht), Störung mit Klartext,
  Kühlstufe 1–5 (T2000 auch Gefrierfach), D+ (Motor läuft), Netz- und Bordspannung – in der Geräteliste unter
  **„Thetford“**. **Bedienen geht noch nicht** (die Befehle sind nicht sicher bekannt).
- **Anschluss:** CI-Bus ist ein LIN-Bus (19200 Baud). Wie bei der Heizung per Kabel einen LIN-Transceiver
  (z. B. TJA1020/TJA1021, [bei Amazon](https://link.amazon/B0iOdFabL)) an eine serielle Schnittstelle des Panels:

  ```
  CI-Bus (Kühlschrank)      LIN-Transceiver            Panel (ESP32)
  LIN  ──────────────────── LIN              TXD ───── TX-Pin
  Masse ─────────────────── GND              RXD ───── RX-Pin
  +12 V ─────────────────── VBAT             GND ───── GND
                                             SLP ───── Freigabe-Pin oder fest 3,3 V
  ```

  Fragt schon ein Bordpanel (z. B. Hobby-LSG, Truma) den Kühlschrank ab, hört das Panel nur mit. Ist der Kühlschrank
  allein, fragt das Panel selbst – dann am Transceiver den Master-Jumper bzw. 1-kΩ-Widerstand setzen.
- **Einrichten:** Einstellungen → **Gas/Heizung** → **Heizung per Kabel** → Gerät **„Kühlschrank Thetford am
  CI-Bus“**, Schnittstelle und Pins wählen. Belegt die Kabel-Schnittstelle (dann keine Heizung per Kabel gleichzeitig).
- Nur Protokollwissen aus skrebber/thetford (GPL), eigene Umsetzung:
  [docs/protokolle/thetford_cibus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/thetford_cibus.md).

---

← Zurück zur [Startseite](Home)
