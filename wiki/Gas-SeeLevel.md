# 💧 Garnet SeeLevel II (709-BT, BTP3, BTP7)

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug) · Stand: *Beta, an keinem Gerät getestet* · Anbindung:
Bluetooth, nur mithören · seit 0.2.28

Die Tankanzeige **Garnet SeeLevel II** mit Bluetooth-Modul (709-BT, 709-BTP3, 709-BTP7) sendet ihre Werte offen per
Bluetooth. Das Panel hört mit – keine Verbindung, kein Pairing, die SeeLevel-App bleibt nutzbar.

## Was geht

| Wert in der Geräteliste („SeeLevel“) | Kachel |
|---|---|
| Frisch-, Grau-, Schwarzwasser (auch 2./3. Tank), Gas, Küchenwasser, Chemie | Tank in % |
| Temperatur 1–4 (nur 709-BT/BTP3) | Temperatur |
| Batterie | Spannung |

Sensorfehler (Kurzschluss, Prüfsumme …) erscheinen als Hinweis in der Kachel; nicht angeschlossene Tanks blendet das
Panel aus.

## Anschluss

Nur Bluetooth, keine Kabel. Das Panel muss in Funkreichweite des SeeLevel-Moduls sein.

## Einrichten

1. Editor → **Fahrzeug** → **SeeLevel-Tankanzeige mithören** einschalten.
2. Das Panel übernimmt das erste gefundene SeeLevel; seine Kennung steht unter „Gerät“. Bei mehreren Fahrzeugen in
   der Nähe (Campingplatz) mit **Anderes Gerät wählen** neu suchen.
3. Werte in der Geräteliste unter **„SeeLevel“** aufs Panel ziehen.

## Gut zu wissen

- Protokollwissen aus [TechBlueprints/victron-seelevel-python](https://github.com/TechBlueprints/victron-seelevel-python)
  (Apache-2.0), eigene Umsetzung:
  [docs/protokolle/seelevel_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/seelevel_ble.md).

---

← Zurück zu [Gas und Tanks](Gas-und-Tanks)
