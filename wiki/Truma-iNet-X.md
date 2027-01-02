# 🔥 Truma iNet X

**Einstellungen → Gas/Heizung → [Heizung](Heizung)** · Anbindung: Bluetooth

In den Einstellungen das Protokoll einschalten, **„iNet X koppeln“** tippen und dann am Bedienteil
**„Gerät hinzufügen“** öffnen (3 Minuten Zeit). Das iNet X merkt sich höchstens vier Geräte.

**Dieselheizung am iNet X:** Das Panel zeigt als Energie zunächst „Gas“. Bei einer Diesel-Combi in der Weboberfläche unter
**Gas/Heizung** beim iNet X **„Dieselheizung (zeigt „Diesel“ statt „Gas“)“** einschalten. Das ändert nur die Beschriftung,
nicht die Steuerung. „Entkoken“ gibt es am iNet X nicht.

**Alde am iNet X** *(seit 0.2.28, Beta, an keiner Alde getestet)*: Hängt statt der Truma-Combi eine **Alde Compact
3020/3030** am iNet X, erkennt das Panel sie von selbst (Gerät 0x0404) und zeigt die Heizungskachel mit der Alde-Bedienung:
Heizung ein/aus und Soll, Boiler an/Boost, **Gas an/aus** und **Elektro 1–3 kW** unabhängig, Außentemperatur. Geheizt
wird nur, wenn mindestens eine Energiequelle an ist. Protokollwissen aus darenshaw/truma-inet-x-to-alde-3020.

**Truma Aventa (Klimaanlage, 2. Generation)** *(seit 0.2.28, Beta, an keiner Aventa getestet)*: Die Aventa comfort/eco
der 2. Generation spricht dasselbe Protokoll – entweder über ein **iNet-X-Bedienteil** (zusammen mit der Combi) oder
über ihre **eigene Bluetooth-Schnittstelle** (Aventa ohne iNet X). Gekoppelt wird genauso: „iNet X koppeln“ tippen und
an der Aventa bzw. am iNet X **„Gerät hinzufügen“** wählen. Sobald die Aventa Werte meldet, erscheint im Editor das Gerät
**„Klima“** (Truma, iNet X) – eine eigene Kachel neben der Heizung:
- **Ein/Aus**, **Modus** Auto / Kühlen / Heizen (Wärmepumpe) / Lüften, **Soll 16–30 °C**
- **Lüfter** Auto / Niedrig / Mittel / Hoch / Nacht (gilt für den gerade laufenden Modus)
- Innentemperatur (gemessen an der Aventa), „Läuft“ solange Kompressor bzw. Lüfter arbeitet
- „Entfeuchten“ lässt sich nur an der Aventa wählen, das Panel zeigt es an.
- Ohne Combi gibt es nur die Klima-Kachel. Mit Combi am selben iNet X gilt: es läuft entweder die Heizung oder die
  Klimaanlage (ein gemeinsamer Modus) – „Klima aus“ schaltet auch die Heizung aus.
- Keine Kabel nötig – nur Funkreichweite.
- **Ambiente-Licht** *(seit 0.2.33, Beta, an keiner Aventa getestet)*: Meldet die Aventa ihr Licht, erscheint die
  dimmbare Lampe **„Aventa-Licht“** – als Kachel, in Regeln und in Home Assistant. Die Helligkeitsstufen sind noch
  nicht geprüft.
- Seit 0.2.33 meldet sich das Panel stabiler an: es holt die Geräteliste beim iNet X und fragt jedes Gerät einzeln ab,
  statt alle auf einmal zu rufen.

Protokollwissen aus omc69/Truma-Aventa2-HomeAssistant-Integration (MIT).

## Elektroblock und Gasflaschen *(seit 0.2.72, Beta, an keiner Anlage getestet)*

Kennt das iNet-X-Bedienteil weitere Geräte, zeigt das Panel deren Werte als Punkte unter **„iNet X“** – für Kacheln,
Regeln und Home Assistant. Was eine Anlage nicht meldet, erscheint nicht.

- **Elektroblock** (z. B. Nordelettronica NE315, Schaudt EBL; laut Truma nur mit dem iNet X Pro Panel):
  Frisch- und Abwasser, Aufbau- und Starterbatterie (Spannung), Ladestand und **Strom der Aufbaubatterie**
  (+ = Laden), **Nennkapazität** (mit Batterietyp AGM/Gel/Blei/LiFePO4 im Namen – die Zuordnung der Typen ist nur
  vermutet), Solar-Ladestrom, Landstrom, Motor läuft (D+), **12-V-Versorgung**, **Hauptschalter**,
  **Abwasserheizung** (nur Anzeige, „an“ heißt eingeschaltet, nicht unbedingt heizend; wird evtl. auch ohne Heizung
  gemeldet).
- **Schalter** Wasserpumpe, Innenlicht, Außenlicht – ob das Bedienteil das Schalten annimmt, ist noch ungeprüft.
- **Truma LevelControl** je Gasflasche: Füllstand, Inhalt in kg, Temperatur, Batterie des Sensors (benannt wie am
  Bedienteil).
- Die Faktoren für **Ströme** (1/1000 A) sind noch an keinem Fahrzeug mit echtem Ladestrom bestätigt.

> ⚠️ **Vorsicht beim Licht-Schalter:** Prüfe, was sonst noch am Lichtkreis hängt. Schaltest du das Licht aus, geht
> dort angeschlossenes auch aus – etwa ein Satellit oder ein anderer ESP32. Versorgt er gerade die Verbindung zum
> iNet X, lässt sich das Licht aus der Ferne nicht wieder einschalten (nur noch am Bedienteil oder am Fahrzeugschalter).
> Solche Geräte an eine Versorgung hängen, die immer an bleibt.

Protokollwissen zu Elektroblock und Gasflaschen aus darenshaw/Truma-INET-X-HA (GPL-3.0, nur das Wissen übernommen).

---

← Zurück zu [Heizung](Heizung)
