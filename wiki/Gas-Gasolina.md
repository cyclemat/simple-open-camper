# ⛽ Gasolina

**Einstellungen → Gas/Heizung → [Gas und Tanks](Gas-und-Tanks)** · Stand: *Beta, ungetestet* · seit 0.2.31 · Anbindung: Bluetooth, nur mithören

**Hersteller:** Gasolina Germany GmbH (Lemgo)

- Der Ultraschall-Sensor **Gasolina** (GSO-GCio4, „Gaso-1“) klebt unter der Gasflasche und sendet die Füllhöhe offen
  per Bluetooth. Keine Kopplung, kein Passwort – die Gasolina-App bleibt nutzbar.
- Einrichten wie ein Mopeka-Sensor: Bluetooth-Protokoll **Gas- und Tanksensoren** einschalten, dann **Gas/Heizung → Gas- und Tanksensoren → Suchen** (Suchdauer 3, 10 oder 30 Minuten) – der Sensor
  erscheint als „Gasolina“. Hinzufügen und die **Flaschengröße** wählen, dann rechnet das Panel Prozent und kg aus.
- Angezeigt werden Füllstand, Füllhöhe in mm, Inhalt in kg und die Batterie. Eine Temperatur liefert der Sensor nicht.
- Meldet der Sensor kein Echo, steht im Status „Kein Echo – Sensor richtig angebracht?“.

## Gut zu wissen

- Die Flaschenvorgaben stammen von Mopeka (Leer ab 38 mm). Passt die Anzeige nicht, unter **Flasche → Eigene Werte**
  die Füllhöhe bei leerer und voller Flasche in mm eintragen. Die Gasolina-App setzt 100 % = 80 % der Flaschenhöhe
  (11-kg-Flasche: 46,3 cm → voll bei etwa 370 mm).
- **Keine oder unsinnige Werte?** Es kann so schon funktionieren – oder es braucht ein Debug-Log:
  [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), den Sensor hinzufügen, ein paar Minuten
  warten, das Log herunterladen und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Panel schreibt dann die
  Rohdaten des Geräts mit, damit lässt sich die Umrechnung prüfen.
- Protokoll: [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md)
  (Protokollwissen aus der Hersteller-App, eigene Umsetzung).

---

← Zurück zu [Gas und Tanks](Gas-und-Tanks)
