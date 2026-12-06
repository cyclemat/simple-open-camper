# 🚐 Lippert OneControl (WLAN-Gateway)

**Einstellungen → Fahrzeug** (Editor: Reiter Fahrzeug) · Stand: *Beta, an keinem Gateway getestet* · Anbindung:
WLAN (TCP) · seit 0.2.28

Viele (meist amerikanische) Wohnmobile und Wohnwagen haben die Bordsteuerung **Lippert / LCI OneControl**. Hat sie
ein **WLAN-Gateway**, liest das Panel Lichter, Wasserpumpe, Boiler und Tanks mit und kann Lichter, Pumpe und Boiler
schalten. Die Werte stehen wie die Anschlüsse eines Satelliten „OneControl“ in der Geräteliste.

## Was geht

| Wert in der Geräteliste („OneControl“) | Kachel |
|---|---|
| Lichter (Küche, Wohnraum, Schlafraum, Eingang, Außen, Markisenlicht …) | Schalter ein/aus |
| Wasserpumpe, Boiler Gas / Elektro, Tankheizung | Schalter ein/aus |
| Frisch-, Grau-, Schwarzwasser, Gastank | Tank in % |
| Markise, Stützen, Slide-out, Generator, Dachhaube | nur an/aus-Anzeige – **wird bewusst nicht geschaltet** |

Nicht dabei: Dimmen, RGB-Licht, Klimaanlage, Generator starten.

## Anschluss

Keine Kabel. Das Panel muss das Gateway im Netz erreichen:

- **Üblich:** Das OneControl-Gateway spannt ein eigenes WLAN auf. Panel in **Einstellungen → WLAN** mit diesem WLAN
  verbinden; das Gateway hat dann die Adresse **192.168.1.1**, Port **6969**.
- Hängt das Gateway in deinem Bord-WLAN, seine Adresse (Router-Liste) eintragen.

```
[OneControl-Gateway] ──WLAN── [Panel]
   192.168.1.1:6969
```

## Einrichten

1. Panel mit dem WLAN des Gateways verbinden (oder Gateway ins eigene WLAN).
2. Editor → **Fahrzeug** → **OneControl-Gateway über WLAN verbinden** einschalten.
3. Adresse und Port prüfen (ab Werk 192.168.1.1 : 6969) → **Speichern**.
4. Nach einigen Sekunden: Stand „Verbunden“, Geräte-Zahl > 0. Werte in der Geräteliste unter **„OneControl“**.

## Gut zu wissen

- Das Panel liest alle 10 s für 3 s mit; ein Schaltbefehl öffnet eine eigene Verbindung mit Anmeldung (Seed/Schlüssel).
- Die Busnummern wechseln nach einem Neustart des Gateways – das Panel ordnet über die feste Funktionsnummer zu.
  Unbekannte Funktionen heißen „Relais NN“ bzw. „Tank NN“.
- Nur die WLAN-Gateways werden unterstützt. Die Bluetooth-Variante (Compass-Konsole, Unity) ist noch nicht dabei.
- Protokollwissen aus [manos/HomeAssistant-Lippert-OneControl-Integration](https://github.com/manos/HomeAssistant-Lippert-OneControl-Integration)
  (MIT), eigene Umsetzung:
  [docs/protokolle/lippert_onecontrol.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/lippert_onecontrol.md).

---

← Zurück zu [Fahrzeug](Fahrzeug)
