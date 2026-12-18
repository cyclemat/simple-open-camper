# 🔥 Heizung (Truma, Alde, Dieselheizung)

**Einstellungen → Gas/Heizung** am Panel · Reiter **Gas/Heizung** im Editor

## Bedienung

- Heizungen richtest du unter **Einstellungen → Gas/Heizung** ein (Editor: Reiter **Gas/Heizung**):
  Dieselheizungen über **Heizung suchen**, das Truma iNet X über **„iNet X koppeln“**, Heizungen per Kabel unter
  **Heizung am LIN-Bus**.
- Per Kabel läuft immer nur **eine** Heizung (CP Plus, Combi direkt, Alde, Autoterm **oder** Webasto). Kabel und Pegel:
  [Kabelanschlüsse](Kabelanschluesse).
- Die Heizungskachel öffnet mit **langem Drücken** ihre Bedienseite.
- Eine Heizung kann auch an einem [Satelliten](Satelliten) hängen und wird dann am Panel genauso bedient.
- **Störungen im Klartext** *(Beta)*: Meldet die Truma eine Störung mit Nummer, erklärt **„Was bedeutet das?“** sie –
  Bedeutung, was man selbst prüfen kann, und Hinweise für die Werkstatt. Die Texte liegen auf der SD-Karte; die
  vollständige Datei erzeugt das Werkzeug `tools/truma_fehlertexte.py` aus der Truma Diagnostic Suite:
  [Truma-Fehler im Klartext](Truma-Fehlertexte).

- **EisEx-Knopf auf der Heizungsseite** *(Beta, seit 0.2.37)*: Für die Reglerheizung der **Truma DuoControl** bzw.
  **MonoControl CS** (EisEx) kann die ganze Seite „Heizung“ oben rechts einen Knopf **EisEx an/aus** zeigen. Im Editor die
  Heizungsseite antippen → **EisEx-Schalter** → Schalter oder Relais wählen (Satelliten-Relais, Zigbee, Shelly,
  virtueller Schalter). Das EisEx-Kabel kommt dann an dieses Relais statt an den Original-Schalter; der Thermostat im
  Regler heizt weiter nur bei Kälte. Ohne Auswahl kein Knopf.

## Unterstützte Geräte

| Gerät | Anbindung | Stand |
|---|---|---|
| [Truma CP Plus](Truma-CP-Plus-LIN) | Kabel am LIN-Bus | Beta |
| [Truma Combi ohne CP Plus](Truma-Combi-direkt) | Kabel am LIN-Bus | Beta, ungetestet |
| [Truma iNet Box](Truma-iNet-Box) | Bluetooth | Beta |
| [Truma iNet X](Truma-iNet-X) | Bluetooth |  |
| [Alde Compact](Heizung-Alde) | Kabel am LIN-Bus | Beta |
| [Dieselheizung](Heizung-Diesel) (Vevor/Hcalory, HeaterCC, Booyood …) | Bluetooth | Nordkapp Air getestet, andere Beta |
| [Autoterm Air 2D/4D (Planar)](Heizung-Autoterm) | Kabel (UART, 5 V) oder Bluetooth-Adapter | Beta, ungetestet |
| [Webasto (Thermo Top, Air Top)](Heizung-Webasto) | Kabel (W-Bus) | Beta, ungetestet |
| [Truma Trumatic C 3402/4002/6002](Heizung-Trumatic-C) (analoges Bedienteil ersetzen) | Kabel am Bedienteil-Stecker, nur Satellit | Beta, ungetestet |

---

← Zurück zur [Startseite](Home)
