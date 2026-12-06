# 💧 CARAWATER-Wasserpumpe (ISP 10 / 15 / 20)

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug) · Stand: *Beta, an keiner Pumpe getestet* · Anbindung:
Bluetooth · seit 0.2.28

Die Druckwasserpumpen mit Steuerung **CARAWATER ISP** haben Bluetooth. Das Panel verbindet sich dauerhaft und zeigt
die Werte wie die Anschlüsse eines Satelliten „CARAWATER“ – aufs Panel ziehen wie jeden anderen Wert.

## Was geht

| Wert in der Geräteliste („CARAWATER“) | Kachel |
|---|---|
| Wasserpumpe | Schalter ein/aus |
| Druckstufe 1, 2, 3 | Schalter (der eingeschaltete ist die aktive Stufe) |
| Wasserdruck (bar), Durchfluss (l/min), Wasser heute (L) | Wert |
| Pumpe Spannung (V), Strom (A), Temperatur (°C) | Wert |
| Pumpe läuft | an/aus (Motor dreht gerade) |

Nicht im Protokoll bekannt: Trockenlauf-/Fehlermeldungen.

## Anschluss

Nur Bluetooth, keine Kabel, keine Kopplung, kein PIN. Die Pumpe spricht nur mit **einem** Gerät – die
CARAWATER-App am Handy ganz schließen. Panel in Funkreichweite (Pumpe sitzt oft unter dem Boden oder im Staukasten;
notfalls einen [Satelliten](Satelliten) näher hinstellen geht hier noch nicht – die Pumpe hängt direkt am Panel).

## Einrichten

1. Editor → **Fahrzeug** → **CARAWATER ISP per Bluetooth verbinden** einschalten.
2. Die Pumpe erscheint als **„ISP_…“** – antippen.
3. Stand „Verbunden“ – die Werte stehen in der Geräteliste unter **„CARAWATER“**.

## Gut zu wissen

- Das Panel schickt alle 10 s ein Lebenszeichen mit der Uhrzeit (wie die App); die Pumpe meldet etwa alle 2 s.
- Protokollwissen aus [toms2k84/Blackforest-Vanlife-SmartCamper](https://github.com/toms2k84/Blackforest-Vanlife-SmartCamper)
  (MIT, dort an einer ISP 15 aufgezeichnet), eigene Umsetzung:
  [docs/protokolle/carawater_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/carawater_ble.md).

---

← Zurück zu [Fahrzeug](Fahrzeug)
