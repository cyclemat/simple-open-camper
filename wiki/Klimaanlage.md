# ❄️ Klimaanlage

**Einstellungen → Gas/Heizung** in der Weboberfläche · Kachel „Klima“ aus der Geräteliste

Klimaanlagen bekommen dieselbe Kachel wie die Heizung, nur mit Schneeflocke: **Ein/Aus**, **Modus**, **Soll** und
**Lüfterstufe**; antippen öffnet das Bedienfenster, im Editor steht das Gerät als **„Klima“** in der Geräteliste.

| Klimaanlage | Anbindung | Seite |
|---|---|---|
| Truma Aventa / Saphir (1. und 2. Generation) | über das CP Plus am LIN-Bus | [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN) |
| Truma Saphir ohne CP Plus (nur Fernbedienung) | IR-Satellit, Tasten der Fernbedienung anlernen | [IR-Satellit](Satelliten-IR#tasten-anlernen-z-b-truma-saphir) |
| Truma Aventa comfort/eco 2. Generation | Bluetooth (iNet X oder eigene Schnittstelle) | [Truma iNet X](Truma-iNet-X) |
| Dometic FreshJet (FJX, FJZ, 1700 …) | Bluetooth | unten |
| MaxxFan Deluxe (Dachlüfter) | Infrarot über einen [IR-Satelliten](Satelliten-IR) | [IR-Satellit](Satelliten-IR) |

---

### ❄️ Dometic FreshJet per Bluetooth *(Beta, an keinem Gerät getestet)*

Dachklimaanlagen von Dometic mit Bluetooth (Name in der Bluetooth-Liste **„SHE_…“**) – FreshJet FJX4/FJX7,
FJZ7, 1700 und weitere mit der App „Dometic“. Protokollwissen aus prebsit/dometic-fjx7-ha, sjoram/esphome-dometic-ble
und icodeforyou/ha-dometic-ddm (alle MIT), eigene Umsetzung.

**Anschluss:** nur Bluetooth, keine Kabel. Das Panel muss in Funkreichweite der Klimaanlage sein (Dachgerät: Panel
nicht hinter Blech).

**Einrichten**
1. Weboberfläche → **Gas/Heizung** → **„FreshJet per Bluetooth verbinden“** einschalten.
2. Dometic-App am Handy trennen (die Klimaanlage spricht nur mit einem Gerät).
3. Am Bedienteil der Klimaanlage **+ und − 3 Sekunden** gedrückt halten, bis **„BL“** erscheint (Kopplungsmodus).
4. Das gefundene Gerät **„SHE_…“** antippen – das Panel koppelt sich und bleibt verbunden.
5. Im Editor das Gerät **„Klima“** (Dometic) aufs Panel ziehen.

**Bedienen:** Ein/Aus · Modus **Kühlen / Heizen / Lüften / Auto** · Soll **16–31 °C** · Lüfter **Niedrig / Mittel /
Hoch / Turbo / Auto**. Innentemperatur und „Läuft“ (Lüfter dreht) werden angezeigt. „Entfeuchten“ und der
Schlafmodus lassen sich nur am Gerät wählen.

**Gut zu wissen**
- Das Panel fragt alle 30 Sekunden alle Werte neu ab; Änderungen am Gerät oder per Fernbedienung kommen sofort.
- Klappt das Koppeln nicht („Kopplung abgelehnt“): Kopplungsmodus am Gerät erneut starten – das Panel versucht es
  automatisch wieder.
- **„Anderes Gerät wählen“** löst die Kopplung.

---

← Zurück zur [Startseite](Home)
