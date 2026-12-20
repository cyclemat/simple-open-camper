# 🛢️ Rotarex DIMES

**Einstellungen → Gas/Heizung → [Gas und Tanks](Gas-und-Tanks)** · Stand: *Beta, ungetestet* · Anbindung: Bluetooth, nur mithören

- Der **Rotarex DIMES** (Funkname „SRG-1-WAVE“) misst den Füllstand einer LPG-Gasflasche und sendet ihn offen per
  Bluetooth. Keine Kopplung, kein Passwort, die Rotarex-App bleibt nutzbar.
- Einrichten wie ein Mopeka-Sensor: Bluetooth-Protokoll **Gas- und Tanksensoren** einschalten, dann **Gas/Heizung → Gas- und Tanksensoren → Suchen** (Suchdauer 3, 10 oder 30 Minuten) – der Sensor
  erscheint als „Rotarex DIMES“. Flaschengröße wählen, dann rechnet das Panel die kg aus.
- Findet die Suche ihn nicht (er sendet nur selten): im Web-Editor unter **Gas/Heizung** bei „Von Hand“ die
  **Bluetooth-Adresse (MAC)** eintragen, Typ „Rotarex DIMES“ wählen, **Hinzufügen** *(ab 0.2.52, Beta)*. Die Adresse
  zeigt die Hersteller-App. Der Wert erscheint, sobald der Sensor das nächste Mal sendet.

## Anzeige: Rohwert oder „wie App“

Der Sensor meldet einen **Rohwert**. Die Rotarex-App zeigt stattdessen einen umgerechneten Wert (EU-Kurve).
Darum gibt es je Flasche den Schalter **„Anzeige wie App (EU)“**:

- **aus** (ab Werk): das Panel zeigt den **Rohwert** des Sensors.
- **ein**: das Panel rechnet um wie die App (`round(0,7 × Rohwert + 14,07)`).

So kannst du selbst vergleichen, welcher Wert zu deiner Flasche passt.

- Batterie und Status stehen in der Kachel. Bei einem Sensorfehler zeigt der Status „Füllstand nicht lesbar“.

---

← Zurück zu [Gas und Tanks](Gas-und-Tanks)
