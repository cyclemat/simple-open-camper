# 📡 Weitere Bluetooth-Geräte

**Einstellungen → Sensoren → „Weitere Bluetooth-Geräte“** · Stand: *Beta, an keinem Gerät getestet* · seit 0.2.28

Diese Geräte hört das Panel per Bluetooth mit (bzw. verbindet sich). Die Werte stehen wie die Anschlüsse eines
Satelliten **„BT-Geräte“** in der Geräteliste – je Gerät mit seinem Namen davor.

## Was geht

| Gerät | Anbindung | Werte |
|---|---|---|
| **Govee** H5072, H5075, H5074, H5179, H5101, H5102, H5177 … | nur mithören | Temperatur, Luftfeuchte, Batterie |
| **Inkbird** IBS-TH, IBS-TH2, ITH-11-B/13-B/21-B | nur mithören | Temperatur, Luftfeuchte, Batterie |
| **Xiaomi** mit Original-Firmware (LYWSD03MMC, MJWSD05MMC …) | nur mithören, **Bindkey nötig** | Temperatur, Luftfeuchte, Batterie |
| **BM2** Batteriewächter (Starterbatterie) | nur mithören | Spannung, Ladestand |
| **Junctek KG-F / KH-F** Batteriewächter (Modul „BTG…“) | Verbindung | Spannung, Strom (+ laden / − entladen), Leistung, Restkapazität, Restzeit, Temperatur |
| **LevelMate Pro** Nivellier-Sensor | Verbindung, nur lesen | Neigung seitlich und vorn/hinten in cm, Temperatur |
| **Xantrex Freedom X / XC** Wechselrichter-Lader (Name „ID…“) | Verbindung | AC-Eingang/-Ausgang, Last W und %, Batterie, Ladestrom, Ladestand, Frequenz, Betriebsart; **Wechselrichter ein/aus** |
| **SkyRC-Wasserwaage** RVLevel / RVbalance (App „Berger Smart Level“) *(ab 0.2.31)* | Verbindung, nur lesen | Neigung seitlich und vorn/hinten in Grad, Akku – auch als Sensor der [Wasserwaage](Wasserwaage) |
| **SkyRC-Batteriewächter** BatterySense, BatMonitor, BVM02, BVM48, CarCell *(ab 0.2.31)* | Verbindung, nur lesen | Spannung, Temperatur |
| **Berger/HY Nivellier-Kreisel** RVLeveler, HY_EasyLevel (App „Berger Smart“) *(ab 0.2.31)* | Verbindung | Neigung seitlich und vorn/hinten in Grad, Ausgleich je Ecke in cm, Akku, Temperatur – auch als Sensor der [Wasserwaage](Wasserwaage) |
| **WitMotion-Neigungssensor** WT901BLECL, BWT901BLECL5.0, WT9011DCL (Name „WT901BLE…“, App „Level light“) *(ab 0.2.72, Beta, ungetestet)* | Verbindung, nur lesen | Neigung seitlich und vorn/hinten in Grad – auch als Sensor der [Wasserwaage](Wasserwaage) (dort über den Beschleunigungssensor, Einbaulage beliebig) |
| **Berger/HY Achslast-Waage** Berger Smart Scale (App „Berger Smart“) *(ab 0.2.31)* | Verbindung | Gewicht in kg am gewählten Rad, Rad-Nummer, Akku |
| **Berger/HY Reifendruck** (App „Berger Smart“) *(ab 0.2.31, Beta, ungetestet, unklar)* | mithören | nur **Rohwerte**: Spannung, Druck, Temperatur, Beschleunigung – die Umrechnung ist noch unbekannt, siehe unten |

Nicht dabei: BM6 (anderer Schlüssel), Junctek KM-F (nur WLAN), Xiaomi mit alter Verschlüsselung (v2/v3).
Xiaomi-Sensoren mit **pvvx/ATC-Firmware** laufen schon über [BTHome](Sensor-BTHome).

## Anschluss

Nur Bluetooth, keine Kabel. Die Hersteller-App am Handy schließen, wenn das Gerät eine Verbindung braucht (Junctek,
LevelMate, Xantrex, SkyRC, Berger/HY) – es spricht nur mit einem Gerät. Das Panel hält höchstens **eine** solche Verbindung gleichzeitig und wechselt **reihum**
(siehe „Gut zu wissen“).

## Einrichten

1. Editor → **Sensoren** → **Weitere Bluetooth-Geräte** → **Geräte suchen** (60 s).
2. Gefundenes Gerät antippen – es steht dann oben in der Liste mit Stand „Empfängt“.
3. **Xiaomi:** den **Bindkey** (32 Hex-Zeichen) eintragen. Er stammt aus der Mi-Home-App, z. B. mit dem
   „Xiaomi Cloud Tokens Extractor“ auslesen.
4. Werte in der Geräteliste unter **„BT-Geräte“** aufs Panel ziehen.

## Gut zu wissen

- Junctek: Der Shunt kennt keinen Ladestand in % – angezeigt wird die Restkapazität in Ah.
- Govee H5074/H5179 senden ihre Werte nur auf Nachfrage – dafür sucht das Panel aktiv (etwas mehr Funkverkehr).
- **Mehrere Geräte mit Verbindung** *(ab 0.2.31, Beta)*: Das Panel wechselt reihum. Ist nur ein Gerät eingerichtet,
  bleibt es dauerhaft verbunden. Warten andere, ist jedes etwa **1 Minute** dran, der Sensor der
  [Wasserwaage](Wasserwaage) **5 Minuten**. Der SkyRC-Batteriewächter wird nur **alle 2 Minuten** kurz gelesen.
  Werte von Geräten, die gerade nicht dran sind, bleiben stehen (bis 5 Minuten gelten sie als aktuell).
  Ein Gerät, das nicht antwortet, wird mit wachsendem Abstand erneut versucht.
- **Powerstations und Akkus haben Vorrang:** Die Geräte hier verbinden sich nur, wenn danach noch ein
  Bluetooth-Platz frei bleibt (das Panel hat 3, das runde 5). Powerstations, Akkus (BMS) und die Victron-Bedienung
  kommen so weiter durch.
- SkyRC und Berger/HY: Das Vorzeichen der Neigung ist noch nicht am Gerät geprüft. Für die Wasserwaage egal – der
  Einrichtungs-Assistent stellt die Richtung selbst ein.
- **Berger/HY Reifendruck** *(Beta, ungetestet, unklar)*: Der Sensor wird erkannt, die Bedeutung der Bytes ist aber
  noch nicht bekannt – angezeigt werden Rohzahlen. Wer einen hat: bitte ein Debug-Log schicken (siehe unten), am
  besten mit dem Druck, den die App gleichzeitig zeigt.
- **SkyRC, Berger/HY: keine oder unsinnige Werte?** Es kann so schon funktionieren – oder es braucht ein Debug-Log:
  [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), das Gerät hinzufügen, ein paar Minuten
  warten, das Log herunterladen und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Panel schreibt dann die
  Rohdaten des Geräts mit, damit lässt sich die Umrechnung prüfen.
- Protokolle und Quellen (alle MIT bzw. Apache, eigene Umsetzung):
  [docs/protokolle/blesens.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/blesens.md);
  SkyRC und Berger/HY: [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md)
  (Protokollwissen aus den Hersteller-Apps, eigene Umsetzung).

---

← Zurück zu [Sensoren](Sensoren)
