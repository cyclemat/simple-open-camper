# 🔋 SmartBat

*Seit 0.2.36. Von einem Nutzer getestet (Dezember 2026, 0.2.45, Offgridtec-Akku mit SmartBat-BMS): Werte stimmen mit der App überein, auch in der Live-Ansicht.*

**Für:** Akkus, die sich per Bluetooth als **„SmartBat-A…“** oder **„SmartBat-B…“** melden (App „LiFePO4 Power“).

## Einrichten

- **Akkus suchen** (Editor → Bluetooth-Suche bzw. am Panel Einstellungen → Akkus (BMS) → Suchen) – der Akku wird am
  Namen erkannt. Antippen bzw. **Hinzufügen**.
- Die App „LiFePO4 Power“ am Handy vorher schließen – der Akku spricht nur mit einem Gerät.
- Kein Passwort nötig. Die Verschlüsselung leitet das Panel selbst aus dem Bluetooth-Namen ab. Umbenennen im Panel ist
  erlaubt; das Panel merkt sich den Originalnamen.

## Angezeigte Werte

- Ladezustand, Spannung, Strom (laden/entladen), Temperatur, Zyklen, Nennkapazität.
- Zellspannungen (bis 15) – nur bei „SmartBat-B…“; „SmartBat-A…“ liefert keine Zellen.
- **Nur lesen** – am Akku wird nichts geschaltet oder eingestellt.

## Wenn keine Werte kommen

- [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), ein paar Minuten warten, das Log herunterladen
  und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Protokoll der Bluetooth-Suche zeigt außerdem, was
  gesendet und empfangen wurde.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Dienst `FFF0`, Notify `FFF4`, Schreiben `FFF6`. Befehle `+R<Adresse><Register><Anzahl>` als Text, Antworten
  `+RD,<Register><Daten>`; jedes Byte mit einem Schlüssel aus dem Namen XOR-verknüpft. Typ B nutzt die Register des
  Smart-Battery-Standards.
- Einzelheiten:
  [docs/protokolle/smartbat.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/smartbat.md).

## Quellen

- Protokollwissen aus der Hersteller-App „LiFePO4 Power“ (nicht frei lizenziert), eigene Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
