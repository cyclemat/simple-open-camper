# 🔋 Akku am RS485-Kabel

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: RS485-Kabel: JBD, Daly, JK

## Erkennung

- Akkus mit **JBD-, Daly- oder JK-BMS** per Kabel statt Bluetooth. Ein Akku je RS485-Anschluss; er erscheint bei der Suche als „… an RS485“.

## Einrichten

- In der Weboberfläche einen RS485-Anschluss auf den Modus **„Akku (BMS)“** stellen und das BMS wählen, dann suchen.
- Verkabelung und Anschlüsse: [RS485](RS485).

## Angezeigte Werte

- Wie per Bluetooth beim jeweiligen BMS: [JBD](Akku-JBD), [Daly](Akku-Daly-Bulltron), [JK](Akku-JK).

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Abfrage und Rahmen wie beim jeweiligen BMS, nur über die serielle Leitung.
- Alles im Detail: [`docs/protokolle/rs485_akku.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/rs485_akku.md)

## Quellen

- Siehe JBD, Daly, JK / see JBD, Daly, JK
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
