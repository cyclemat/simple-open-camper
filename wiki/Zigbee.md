# 🐝 Zigbee direkt (Funkmodul ESP32-H2)

**Einstellungen → Zigbee** im Browser-Editor · Stand: *Beta, ungetestet* · nur P4 und rundes Panel

Zigbee-Geräte direkt am Panel – **ohne Zigbee2MQTT und ohne Broker** – über das Elecrow-Funkmodul **ESP32-H2**. Nur P4 und rundes Panel.

- **CrowPanel P4:** Das Modul steckt im Steckplatz und nutzt **UART3 / GPIO 27/28** – diese Pins dann nicht anderweitig verwenden ([Board-Infos: CrowPanel Advanced 7"](Board-CrowPanel-Advanced-7-P4)).
- **Rundes Panel 1,46":** Anschluss an die UART-Buchse hinten, siehe unten.

## Funkkanal *(Beta)*

Ab Werk sucht sich das Modul beim Anlegen des Netzes selbst einen Kanal. Unter **Einstellungen → Zigbee → Funkkanal**
lässt er sich fest einstellen: **Automatisch** oder Kanal **11–26**. Neben einem 2,4-GHz-WLAN sind meist **15, 20 und
25** am ruhigsten (zwischen den WLAN-Kanälen 1, 6 und 11). Das Panel fragt vor dem Umstellen nach. Das ganze Netz
wechselt mit: Geräte mit Dauerstrom sofort, Geräte mit Batterie beim nächsten Aufwachen – einzelne Geräte müssen
danach eventuell neu angelernt werden. Die Kanalwahl braucht die Zigbee-Firmware ab 1.0.0.

## H2-Modul als Bluetooth-Funkteil statt Zigbee *(Beta)*

Beim P4 kann das H2-Modul im Steckplatz statt Zigbee auch das **Bluetooth des Panels** übernehmen – das WLAN hat den
Funkchip C6 dann für sich. Dafür bekommt das Modul eine eigene Firmware (Online-Flasher → Satelliten und Zubehör →
„Bluetooth-Funkmodul ESP32-H2“, über die USB-C-Buchse des Moduls). **Zigbee und Bluetooth-Modul gehen nur
abwechselnd** – zurück zu Zigbee mit der Zigbee-Firmware. Einrichten: [RS485 → Externes Bluetooth-Modul](RS485).

## Verkabelung am runden Panel

**Zigbee-Funkmodul (ESP32-H2) am runden Panel** *(Beta, ungetestet)*: Das Modul ist für den 3,3-V-Steckplatz des P4
gebaut, die Buchse hinten am runden Panel liefert aber 5 V und 5-V-Pegel. Dazwischen gehören:

| Von der Buchse | Über | Zum H2-Modul |
|---|---|---|
| Pin 3 (5 V) | 3,3-V-Regler (z. B. AMS1117-3.3, HT7333) | 3V3 |
| Pin 4 (GND) | – | GND |
| Pin 2 (TX des Panels) | Pegelwandler 5 V → 3,3 V (z. B. BSS138-Modul) | RX des Moduls |
| Pin 1 (RX des Panels) | Pegelwandler 3,3 V → 5 V | TX des Moduls |

Danach im Browser-Editor **Einstellungen → Zigbee → „Zigbee-Modul verwenden“** einschalten (ab Werk aus) und Geräte
anlernen; dort lassen sie sich auch umbenennen, einstellen und entfernen. Neue Geräte bekommen von selbst eine Kachel.
Die Belegung stammt aus Elecrows Schaltplan – vor dem Löten nachmessen. **Nie 5 V oder 5-V-Pegel direkt an das H2!**

Zigbee über einen Hub mit Zigbee2MQTT: [MQTT](MQTT).

---

← Zurück zur [Startseite](Home)
