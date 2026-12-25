# 🔋 Wattstunde

**Einstellungen → [Akkus (BMS)](Akkus)**

| | |
|---|---|
| **Hersteller** | **WATTSTUNDE** (Marke); das BMS stammt von **Topband** |
| **Geräte** | LiFePO4-Akkus mit Bluetooth und der App **„WATTSTUNDE“** (12 V und 24 V) – **nicht** Wattstunde Nova |
| **Geräteart** | Akku (BMS) |
| **Typ im Panel** | **„Offgridtec / Topband / Wattstunde (ungetestet)“** – Gruppe „Akkus“ |
| **Anbindung** | Bluetooth, Verbindung, nur zuhören · von Hand zuordnen (kein fester Name) |
| **Kann** | Werte lesen (nur lesen) |
| **Status** | ***Beta*** – eingebaut ab 0.2.62, **an keinem echten Akku getestet** |

Der Akku spricht dasselbe Protokoll wie [Offgridtec](Akku-Offgridtec), nur mit anderem Startzeichen – darum teilen sich
beide einen Typ im Panel.

## Welcher Typ für welchen Akku?

| Akku | Typ im Panel | Erkennung |
|---|---|---|
| Wattstunde-Akku mit der App „WATTSTUNDE“ | **Offgridtec / Topband / Wattstunde** | von Hand zuordnen (diese Seite) |
| **Wattstunde Nova** (Bluetooth-Name „BT-Battery“) | **PowerBoozt / Wattstunde Nova** | automatisch – siehe [PowerBoozt / Wattstunde Nova](Akku-PowerBoozt) |

Im Zweifel: Meldet sich der Akku in der Suche als „BT-Battery“, ist es ein Nova. Sonst diese Seite.

## Einrichten

Du brauchst Firmware **ab 0.2.62**. Ältere Versionen finden in den Rahmen des Akkus das Startzeichen nicht.

> **Ab 0.2.63** *(Beta)* erkennt das Panel Topband-Akkus meist von selbst: Sie werben den Dienst `FFE0` mit
> Herstellerdaten der Kennung `0x0000` oder `0xFFFF` und ohne Dienstdaten. Dann steht der Akku gleich bei den
> erkannten Akkus. Steht er dort nicht, so von Hand zuordnen:

1. **Wattstunde-App am Handy schließen** (oder Bluetooth am Handy aus). Der Akku spricht nur mit einem Gerät.
2. **Namen des Akkus herausfinden:** Die Wattstunde-App zeigt ihn in der Geräteliste. Ohne App: mit **nRF Connect**
   suchen – der Akku bewirbt den Dienst `FFE0` und hat dicht daneben das stärkste Signal.
3. Im Editor **Akkus (BMS) → Suchen** (oder **Bluetooth-Suche → Suchen**).
4. Der Akku steht **nicht** bei den erkannten Akkus, sondern unten bei
   **„Andere Bluetooth-Geräte in der Nähe – Akku nicht erkannt? Hier von Hand zuordnen“**
   (in der Bluetooth-Suche: „Nicht erkannte Bluetooth-Geräte in der Nähe“). Dort den Akku auswählen (Dienst `ffe0`).
5. Als Typ **„Offgridtec / Topband / Wattstunde (ungetestet)“** wählen und **Hinzufügen**.
6. Nach etwa einer halben Minute erscheinen die Werte unter **Akkus**. Ab jetzt gilt die MAC-Adresse – benennst du den
   Akku in der App um, bleibt er trotzdem zugeordnet.

Mehrere Akkus richtest du nacheinander genauso ein. Zuordnen geht nur in der Weboberfläche, nicht am Panel selbst.
Im Mini-Display gibt es den Typ nicht.

**Kein Passwort nötig:** Das Passwort „5678“ in der App sperrt nur das Umbenennen in der App; der Akku selbst prüft
nichts. Das Panel sendet nichts an den Akku, es hört nur zu.

### Warum nicht automatisch?

Der Akku hat **keinen festen Namen** (er ist frei umbenennbar) und **keine Hersteller-Kennung** im Werbepaket. Das
einzige Merkmal ist der Dienst `FFE0` – den bewerben aber auch JK-, ANT- und LiTime-Akkus, Dieselheizungen und viele
einfache Bluetooth-Funkmodule. Am Werbepaket allein lässt sich ein Wattstunde-Akku darum nicht sicher erkennen.

## Angezeigte Werte

- Ladezustand, Spannung, Strom (laden/entladen), Temperatur, Zyklen, Restkapazität, Zellspannungen (12 V: 4 Zellen,
  24 V: 8 Zellen, bis 16).
- Alarme: Über-/Untertemperatur beim Laden und Entladen, Überstrom beim Laden und Entladen, Unter-/Überspannung,
  Kurzschluss.
- **Nur lesen** – Schalten oder Einstellen geht nicht (die App kann das auch nicht).

## Wenn keine Werte kommen

- Ist die Wattstunde-App am Handy wirklich zu? Solange sie verbunden ist, kommt das Panel nicht an den Akku.
- Richtiges Gerät gewählt? Ein anderes `ffe0`-Gerät liefert keine passenden Rahmen.
- Ist es vielleicht ein **Nova** („BT-Battery“)? Dann den Typ „PowerBoozt / Wattstunde Nova“ nehmen.
- [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), ein paar Minuten warten, das Log herunterladen und
  im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Kommt kein gültiger Rahmen, steht dort
  „kein Offgridtec-/Wattstunde-Rahmen in 8 s“ mit den empfangenen Rohzeichen – daran sehen wir, was der Akku sendet.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Dienst `FFE0`, Notify `FFE4`, Umbenennen über `FFE6` (vom Panel nicht benutzt). Kein Pairing, keine Anmeldung.
- Der Akku sendet von selbst Text-Rahmen mit 121 Zeichen: Startzeichen **0xE8**, Messwerte als Hex-Text, Prüfsumme,
  Endzeichen **0x13**. Offgridtec nutzt dieselben Rahmen mit `m` … `0x03`.
- Einzelheiten:
  [docs/protokolle/offgridtec_topband.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/offgridtec_topband.md).

## Quellen

- Protokollwissen aus der Hersteller-App „WATTSTUNDE“ (Topband-Bibliothek, nicht frei lizenziert), eigene Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
