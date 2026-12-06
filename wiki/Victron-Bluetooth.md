# ☀️ Victron per Bluetooth (Instant Readout)

**Einstellungen → [Victron](Victron)** · Anbindung: Bluetooth, nur mithören (Orion: kurze Verbindung zum Schalten)

- In VictronConnect **Instant Readout** aktivieren (**Einstellungen → Produktinfo → Instant Readout**).
- Pro Gerät den Schlüssel aus **Details anzeigen** im Editor einfügen oder am Panel eintippen.
- Nur Anzeige – Schalten geht über Instant Readout nicht. Ausnahme *(Beta)*: **Orion XS / Orion Smart** lassen sich im
  Kachelfenster **ein- und ausschalten** und der **Ladestrom (max.)** einstellen – das Panel verbindet sich dafür kurz
  per Bluetooth (PIN aus VictronConnect, ab Werk 000000, Knopf „PIN“). Über den Cerbo GX geht Ein/Aus ebenso.
- **Schlüssel und PIN sind zwei verschiedene Dinge:**
  - **Schlüssel** (Instant Readout, 32 Zeichen): nur zum **Lesen** der Werte aus den Funkpaketen, ohne Verbindung.
    Für jedes Victron-Gerät nötig.
  - **PIN** (6 Ziffern, Bluetooth-Kopplung): nur zum **Schalten** des Orion, weil Victron Befehle nur über eine echte
    Verbindung annimmt. Ab Werk `000000` – die nimmt das Panel von selbst. Nur eintragen, wenn in VictronConnect eine
    eigene PIN vergeben wurde (**Produktinfo → Bluetooth → PIN**). VictronConnect dabei trennen, der Orion spricht nur
    mit einem Gerät.

---

← Zurück zu [Victron](Victron)
