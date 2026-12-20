# ⛽ SkyRC PTS01 (Berger Smart Level Gas)

**Einstellungen → Gas/Heizung → [Gas und Tanks](Gas-und-Tanks)** · Stand: *Beta, ungetestet* · seit 0.2.31 · Anbindung: Bluetooth, nur mithören

**Hersteller:** SkyRC, Vertrieb unter der Marke Fritz Berger

- Ultraschall-Sensor für Gasflaschen von **SkyRC**, bei Berger als „Smart Level Gas“ (App „Berger Smart Level“).
  Bluetooth-Name **„PTS01“**. Er sendet die Messwerte offen – keine Verbindung, die App bleibt nutzbar.
- Einrichten wie ein Mopeka-Sensor: Bluetooth-Protokoll **Gas- und Tanksensoren** einschalten, dann **Gas/Heizung → Gas- und Tanksensoren → Suchen** (Suchdauer 3, 10 oder 30 Minuten) – der Sensor
  erscheint als „SkyRC PTS01“. Hinzufügen und die **Flaschengröße** wählen.
- Angezeigt werden Füllstand, Füllhöhe in mm, Inhalt in kg, Temperatur und Batterie.
- Das Panel rechnet die Schallgeschwindigkeit mit der Temperatur und **reinem Propan** um (wie die App bei 100 %
  Propan).

## Gut zu wissen

- Noch nicht an einem echten Sensor geprüft: Wo genau die Werte im Funkpaket stehen, ist aus der App abgeleitet. Kommt
  nach dem Hinzufügen kein sinnvoller Wert, bitte im [Discord](https://discord.gg/wvPvU5Mc6G) melden – mit einem
  Mitschnitt (z. B. nRF Connect) lässt sich das schnell klären.
- Flaschenvorgaben und „Eigene Werte“ wie bei [Mopeka](Gas-Mopeka).
- **Keine oder unsinnige Werte?** Es kann so schon funktionieren – oder es braucht ein Debug-Log:
  [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), den Sensor hinzufügen, ein paar Minuten
  warten, das Log herunterladen und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Panel schreibt dann die
  Rohdaten des Geräts mit, damit lässt sich die Umrechnung prüfen.
- Protokoll: [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md)
  (Protokollwissen aus der Hersteller-App, eigene Umsetzung).

---

← Zurück zu [Gas und Tanks](Gas-und-Tanks)
