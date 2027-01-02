# ☀️ Victron per Bluetooth (Instant Readout)

**Einstellungen → [Victron](Victron)** · Anbindung: Bluetooth, nur mithören (Orion: kurze Verbindung zum Schalten)

- In VictronConnect **Instant Readout** aktivieren (**Einstellungen → Produktinfo → Instant Readout**).
- Pro Gerät den Schlüssel aus **Details anzeigen** im Editor einfügen oder am Panel eintippen.
- Nur Anzeige – Schalten geht über Instant Readout nicht. Ausnahme *(Beta)*: **Orion XS / Orion Smart** lassen sich im
  Kachelfenster **ein- und ausschalten** und der **Ladestrom (max.)** einstellen – das Panel verbindet sich dafür kurz
  per Bluetooth (PIN aus VictronConnect, ab Werk 000000, Knopf „PIN“). Über den Cerbo GX geht Ein/Aus ebenso.
- **Schlüssel und PIN sind zwei verschiedene Dinge:**
  - **Schlüssel** (Instant Readout, 32 Zeichen): nur zum **Lesen** der Werte aus den Funkpaketen, ohne Verbindung.
    Für jedes Victron-Gerät nötig (außer SolarSense 750, siehe unten).
  - **PIN** (6 Ziffern, Bluetooth-Kopplung): nur zum **Schalten** des Orion, weil Victron Befehle nur über eine echte
    Verbindung annimmt. Ab Werk `000000` – die nimmt das Panel von selbst. Nur eintragen, wenn in VictronConnect eine
    eigene PIN vergeben wurde (**Produktinfo → Bluetooth → PIN**). VictronConnect dabei trennen, der Orion spricht nur
    mit einem Gerät.

## SolarSense 750 *(Beta, an keinem Gerät getestet)*

Der **Victron SolarSense 750** ist ein kleiner Messfühler fürs Solarmodul: Er lädt nichts, sondern misst die
**Einstrahlung** (W/m²) und die **Temperatur der Solarzelle** und schätzt daraus die **Leistung der Anlage** und den
**Ertrag heute**.

- Er sendet **unverschlüsselt** – beim Einrichten wird **kein Schlüssel** abgefragt. Instant Readout muss in
  VictronConnect eingeschaltet sein.
- Die Kachel zeigt die geschätzte Leistung groß, darunter Einstrahlung, Zelltemperatur und Ertrag heute.
- In der **Energiefluss-Übersicht** zählt er **nicht** zur Solarleistung der Laderegler (er lädt ja nicht) – sonst würde
  die Leistung doppelt gezählt.
- Datenaufbau nach [victron-ble](https://github.com/keshavdv/victron-ble) (Unlicense) und einem echten Mitschnitt aus
  der Home-Assistant-Gemeinde. Wer einen SolarSense hat: Rückmeldung gern in den
  [Issues](https://github.com/cyclemat/simple-open-camper/issues).

---

← Zurück zu [Victron](Victron)
