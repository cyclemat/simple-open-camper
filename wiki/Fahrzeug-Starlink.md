# 🛰️ Starlink

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug) · Stand: *Beta, an keiner Schüssel getestet* · Anbindung:
WLAN (lokal, ohne Cloud) · seit 0.2.28

Das Panel fragt die Starlink-Schüssel direkt ab – ohne Konto, ohne Internet – und zeigt die Werte wie die Anschlüsse
eines Satelliten **„Starlink“**.

## Was geht

| Wert in der Geräteliste („Starlink“) | Kachel |
|---|---|
| Download, Upload (Mbit/s), Latenz (ms) | Wert |
| Paketverlust, Hindernisse (%) | Wert |
| Azimut, Neigung (°), Laufzeit (h), GPS-Satelliten, Ethernet (Mbit/s) | Wert |
| Starlink online (mit Grund bei Ausfall: Hindernis, verstaut, sucht …) | an/aus |
| Hindernis jetzt, Starlink Warnung (Motor, Hitze, Mast, Ethernet …) | an/aus |
| Starlink verstaut | Schalter – **nur wenn erlaubt** (verstauen / ausfahren) |

## Anschluss

Keine Kabel. Das Panel muss die Schüssel unter **192.168.100.1** erreichen – am einfachsten das Panel in
**Einstellungen → WLAN** mit dem WLAN des Starlink-Routers verbinden.

```
[Starlink-Schüssel] ── Kabel ── [Starlink-Router] ──WLAN── [Panel]
   192.168.100.1:9200
```

Mit eigenem Router hinter Starlink (Bypass-Modus) ist die Schüssel oft trotzdem unter 192.168.100.1 erreichbar.

## Einrichten

1. Editor → **Fahrzeug** → **Starlink-Schüssel abfragen** einschalten.
2. Adresse prüfen (ab Werk 192.168.100.1) → **Speichern**.
3. Optional **Verstauen und Ausfahren erlauben** – dann gibt es den Schalter „Starlink verstaut“ (z. B. vor der
   Abfahrt per [Regel](Regeln)).
4. Werte in der Geräteliste unter **„Starlink“** aufs Panel ziehen.

## Gut zu wissen

- Abfrage alle 10 s. Ältere Schüssel-Firmware meldet Ausrichtung, GPS und Ethernet evtl. nicht.
- Protokoll: [docs/protokolle/starlink_grpc.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/starlink_grpc.md)
  (Feldnummern aus ewilken/starlink-rs, MIT/Apache).

---

← Zurück zu [Fahrzeug](Fahrzeug)
