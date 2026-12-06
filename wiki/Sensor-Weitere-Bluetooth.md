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

Nicht dabei: BM6 (anderer Schlüssel), Junctek KM-F (nur WLAN), Xiaomi mit alter Verschlüsselung (v2/v3).
Xiaomi-Sensoren mit **pvvx/ATC-Firmware** laufen schon über [BTHome](Sensor-BTHome).

## Anschluss

Nur Bluetooth, keine Kabel. Die Hersteller-App am Handy schließen, wenn das Gerät eine Verbindung braucht (Junctek,
LevelMate, Xantrex) – es spricht nur mit einem Gerät. Das Panel hält höchstens **eine** solche Verbindung gleichzeitig.

## Einrichten

1. Editor → **Sensoren** → **Weitere Bluetooth-Geräte** → **Geräte suchen** (60 s).
2. Gefundenes Gerät antippen – es steht dann oben in der Liste mit Stand „Empfängt“.
3. **Xiaomi:** den **Bindkey** (32 Hex-Zeichen) eintragen. Er stammt aus der Mi-Home-App, z. B. mit dem
   „Xiaomi Cloud Tokens Extractor“ auslesen.
4. Werte in der Geräteliste unter **„BT-Geräte“** aufs Panel ziehen.

## Gut zu wissen

- Junctek: Der Shunt kennt keinen Ladestand in % – angezeigt wird die Restkapazität in Ah.
- Govee H5074/H5179 senden ihre Werte nur auf Nachfrage – dafür sucht das Panel aktiv (etwas mehr Funkverkehr).
- Protokolle und Quellen (alle MIT bzw. Apache, eigene Umsetzung):
  [docs/protokolle/blesens.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/blesens.md).

---

← Zurück zu [Sensoren](Sensoren)
