# 💧 Tanksonden am Satelliten

**Einstellungen → Geräte → [Satelliten](Satelliten)**

Mehrere Edelstahl-Stangen verschiedener Länge im Tank plus eine gemeinsame Masse-Stange. Steht Wasser an einer Sonde,
leitet es zur Masse; angezeigt wird die höchste Stufe mit Kontakt (z. B. 20 / 40 / 60 / 80 / 100 %).

- **Je Sonde ein GPIO** – am einfachsten. Die Masse-Stange kommt an GND oder an einen eigenen GPIO.
  Für Module mit Transistor gibt es „Kontakt = High“.
- **Widerstandsleiter an einem Analog-Pin** – alle Sonden über Widerstände an einem Pin. Im Web-IF trägst du je Stufe
  die gemessene Spannung ein, der Satellit wählt die nächstliegende.
- **Gegen Korrosion** bekommen die Sonden nur beim Messen kurz Strom (eigenes Intervall, Standard 60 s) und sind
  sonst stromlos. Jede Sonde wird dreimal gelesen, es zählt die Mehrheit.
- Ist eine höhere Sonde nass und eine niedrigere trocken, meldet der Satellit den Wert als **unplausibel** – meist
  eine verschmutzte Stange oder ein Kabelfehler.

## Kontaktlose Füllstandssensoren (XKC-Y25-NPN) *(Beta)*

Die Sensoren werden **außen** an die Tankwand geklebt (Kunststoff bis ca. 20 mm) und melden, ob dahinter Wasser steht –
nichts im Tank, keine Korrosion. Mehrere Sensoren übereinander ergeben die Füllstandsstufen; am Panel erscheint
**ein** Tank mit % (der Wert des höchsten Sensors, der Wasser meldet).

- **Einrichten:** Tank hinzufügen, Anschluss **„Füllstandssensoren XKC-Y25 (kontaktlos)“**, **Anzahl Sensoren** (1–8)
  wählen. Jeder Sensor bekommt einen freien GPIO und einen Prozentwert vorgeschlagen (bei 4 Sensoren 25 / 50 / 75 /
  100 %) – beides lässt sich ändern. Sensor 1 ist der unterste.
- **Anschluss:** braun an +5…24 V, blau an GND (gemeinsame Masse mit dem Satelliten), gelb an den GPIO. Der Ausgang
  ist ein NPN-Transistor gegen Masse, der interne Pull-up des Satelliten genügt.
- **Wichtig:** Am GPIO dürfen nie mehr als 3,3 V anliegen. Vor dem Anschließen ohne GPIO nachmessen: Zeigt Gelb gegen
  GND die Versorgungsspannung, hat der Sensor einen eigenen Pull-up – dann eine Diode dazwischensetzen (Kathode zum
  Sensor, z. B. 1N4148).
- **Signal bei Wasser:** Standard ist „Low“. Meldet ein Sensor genau verkehrt herum (manche Ausführungen drehen die
  Logik über die schwarze Ader), auf „High – Logik vertauscht“ umstellen.
- Im Web-IF zeigt die Zeile des Tanks live, welche Sensoren Wasser melden (●) und welche nicht (○).

---

← Zurück zu [Satelliten](Satelliten)
