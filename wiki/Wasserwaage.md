# 📐 Wasserwaage (Wohnwagen und Reisemobil) *(mit MPU-6050 getestet)*

**Einstellungen → Wasserwaage**

Zeigt auf dem Panel, wie schief das Fahrzeug steht und **was zu tun ist**:

- **Wohnwagen:** welche Seite wie viele Zentimeter anheben (Spurweite) und das **Stützrad** wie viele Zentimeter
  hoch- oder runterkurbeln (Abstand Achse–Stützrad).
- **Reisemobil:** die **Keilhöhe je Rad** in Zentimetern (Radstand, Spurweite). Ist die nötige Höhe größer als die
  höchste Stufe der Auffahrkeile, wird es rot („Keile zu klein“). Ein Rad bleibt immer bei 0 – das ist der höchste Punkt.
- Kachel: größte Neigung in Grad, darunter der nächste Schritt („Vorne rechts 6,5 cm auffahren“). Grün = gerade
  (ab Werk bis 0,3°), Bernstein = fast gerade (bis 1,5°), Rot = schief bzw. Keile zu klein. Kachel antippen =
  Draufsicht mit Zentimetern an den Rädern und Libelle.
- **Im Browser und in der App** *(ab 0.2.29, Beta)*: dieselbe Draufsicht mit Libelle in der Weboberfläche
  (Einstellungen → Wasserwaage) und in der Live-Ansicht bzw. App „S.O.C. Live“ (Kachel antippen), jede Sekunde neu.
- **Als ganze Seite** *(ab 0.2.30, Beta)*: Im Editor eine Seite wählen und rechts unter **Inhalt der Seite** den
  Schalter **„Ganze Seite: Wasserwaage“** einschalten, speichern. Das Panel zeigt dann groß den nächsten Schritt in der
  Zustandsfarbe, darunter die Neigung längs/quer, die Draufsicht mit Zentimetern und die Libelle – praktisch beim
  Rangieren auf dem Stellplatz. Live-Ansicht und App zeigen dieselbe Seite mit Werten, die App hochkant mit Draufsicht
  und Libelle untereinander. Nur Panels ab 800 Pixel Breite (nicht rund).
- **Ganze Seite drehen** *(ab 0.2.34, Beta)*: Ist das Panel quer oder kopfüber eingebaut, im Editor bei der Seite
  „Wasserwaage“ unter **„Libelle und Fahrzeug drehen“** 0°, 90°, 180° oder 270° (im Uhrzeigersinn) wählen. Draufsicht
  und Libelle drehen sich mit, damit man sieht, wohin sich das Fahrzeug wirklich neigt; die Schrift bleibt aufrecht.
- **Im Victron-Display (CYD 2,8")** *(ab 0.2.34, Beta, ungetestet)*: mit einem **MPU-6050 direkt am Stecker CN1**
  (3,3 V, GND, GPIO 27 = SDA, GPIO 22 = SCL) oder einem **Ruuvi Tag**. Kachel antippen = Vollbild mit Draufsicht und
  Libelle, drehbar. Einrichten in der Weboberfläche des Displays (Karte „Wasserwaage“) – siehe
  [Victron Edition](Victron-Display).

## Sensor

Möglichkeiten:

- **Satellit mit MPU-6050** (GY-521-Platine, wenige Euro) – erfolgreich getestet. Der Satellit glättet die Werte
  (Wackeln, Wind) und schickt sie ans Panel.
- **MPU-6050 direkt am Panel** *(ab 0.2.35, Beta, ungetestet)* – unter **Einstellungen → Sensoren → Sensoren am Kabel**
  als „MPU-6050 (Neigung für die Wasserwaage)“ anlegen, dann hier als Sensor „MPU-6050 (Sensoren am Kabel)“ wählen.
  Beim **CrowPanel P4** kommt er an den I²C-Stecker **J13** (HY2.0: 1 SCL → SCL, 2 SDA → SDA, 3 3,3 V → VCC,
  4 GND → GND), keine Pins einzutragen; Adresse 0x68 (AD0 an 3,3 V = 0x69). Bei den S3-Panels an zwei freie GPIOs.
  Einbaulage beliebig, auch senkrecht an der Wand – dann **erst den Nullpunkt setzen, danach den Assistenten**.
- **Ruuvi Tag** *(Beta, ungetestet)* – unter **Einstellungen → Sensoren** hinzufügen; die Wasserwaage nutzt seinen
  Beschleunigungssensor (Datenformat 5). Ohne Kabel.
- **SkyRC-Wasserwaage** (RVLevel/RVbalance) oder **Berger/HY Nivellier-Kreisel** *(ab 0.2.31, Beta, ungetestet)* –
  unter Sensoren → [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) hinzufügen, dann hier als Sensor wählen.
  Das Panel verbindet sich per Bluetooth und übernimmt die Neigung in Grad. Nullpunkt und Assistent wie beim Satelliten.
- **WitMotion-Neigungssensor** WT901BLECL, BWT901BLECL5.0 oder WT9011DCL (Name „WT901BLE…“, die Sensoren der App
  „Level light“) *(ab 0.2.72, Beta, ungetestet)* – ebenfalls unter [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth)
  hinzufügen. Das Panel nutzt seinen Beschleunigungssensor wie beim Ruuvi, die Einbaulage ist also beliebig.
  Der Sensor sendet von selbst (10 Mal je Sekunde); das Panel schickt ihm nichts.

### MPU-6050 anschließen

![MPU-6050 am Satelliten](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_wasserwaage.svg)

Vier Leitungen: **3,3 V → VCC**, **GND → GND**, **SDA → SDA**, **SCL → SCL**. Die Pins sind im Web-IF des Satelliten
wählbar; die Tabelle im Bild zeigt die üblichen. **AD0** offen lassen (Adresse 0x68) – nur wenn schon ein anderes
Gerät auf 0x68 sitzt, AD0 an 3,3 V legen und im Web-IF 0x69 wählen. Beim ESP32-C3 mit OLED teilt sich der MPU-6050
die Pins mit dem Display (SDA GPIO 5, SCL GPIO 6); das OLED zeigt dann selbst eine Libelle.

Im **Web-IF des Satelliten** (Karte MPU-6050): einschalten, Pins und Adresse wählen, speichern. Danach meldet der Satellit
die Neigung längs und quer ans Panel. Beruhigung (Tiefpass, Median, Zeitfilter, Totband, nur bei Stillstand): siehe
[Satelliten → Neigung beruhigen](Satelliten-Neigung).

**Wo** der Sensor sitzt, ist egal – das Fahrzeug ist starr, die Neigung ist überall gleich. Die Zentimeter rechnet das
Panel nur aus dem Winkel und den Fahrzeugmaßen. Wichtig ist nur, **wie herum** er eingebaut ist.

## Im Panel einrichten

**Nur im Editor** (Einstellungen → **Wasserwaage**), absichtlich nicht am Panel, damit niemand den
Nullpunkt aus Versehen verstellt:

1. Einschalten, **Sensor** und **Fahrzeug** (Wohnwagen/Reisemobil) wählen, **Maße** eintragen (Spurweite; Wohnwagen:
   Achse bis Stützrad; Reisemobil: Radstand und höchste Keilstufe).
2. Fahrzeug auf einem ebenen Platz gerade hinstellen (mit einer echten Wasserwaage prüfen) und **Nullpunkt setzen**.
   Danach muss der Sensor nicht genau gerade eingebaut sein – auch schräg oder (Ruuvi) senkrecht an der Wand geht.
3. **Einbaulage:** angeben, wohin die Kante/der Pfeil des Sensors zeigt (vorne, rechts, hinten, links) und ob links/
   rechts vertauscht ist – **oder den Assistenten nehmen**: „Assistent starten“, dann die Front anheben (Reisemobil:
   mit beiden Vorderrädern auf die Keile fahren; Wohnwagen: Stützrad hochkurbeln) und „Weiter“. Optional danach die
   rechte Seite anheben und „Weiter“ – damit prüft er auch links/rechts. Der Assistent stellt die Einbaulage selbst
   ein, auch wenn der Sensor schräg zur Fahrtrichtung sitzt.

Vorzeichen in der Weboberfläche: längs + = Front tiefer, quer + = rechte Seite höher. API: `/api/level`.

---

← Zurück zur [Startseite](Home)
