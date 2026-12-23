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
| Gree und baugleiche Geräte anderer Marken, z. B. Berger Arktar Roof (WLAN, App „Gree+“) | WLAN, lokal ohne Cloud | unten |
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

### ❄️ Gree per WLAN *(Beta: mit einer Berger Arktar Roof 3600 getestet)*

Klimaanlagen von Gree mit WLAN-Modul (App **„Gree+“**). Das Panel spricht direkt im WLAN mit dem Gerät, ohne Cloud und
ohne Konto. Protokollwissen aus cmroche/greeclimate und tomikaa87/gree-remote, eigene Umsetzung.

**Welche Geräte?** Viele Klimaanlagen stammen von Gree, werden aber unter anderen Marken verkauft. Getestet wurde mit der
[Berger Arktar Roof 3600](https://www.fritz-berger.de/artikel/berger-arktar-roof-dachklimaanlage-mit-heizung-2.650-3.600-w-480408) (Dachklimaanlage mit Heizung), die sich im WLAN als „gree“ meldet. Lässt sich eine Klimaanlage mit der App „Gree+“ bedienen,
stehen die Chancen gut – andere Modelle sind noch nicht ausprobiert.

**Anschluss:** keine Kabel. Klimaanlage und Panel müssen im **selben WLAN** sein (2,4 GHz, z. B. der Router im
Fahrzeug). Ein Gast-WLAN oder „Geräte voneinander trennen“ im Router verhindert die Verbindung.

**Einrichten**
1. Die Klimaanlage einmal mit der App „Gree+“ ins WLAN bringen.
2. Weboberfläche → **Gas/Heizung** → **„Gree-Klimaanlage im WLAN verbinden“** einschalten.
3. Das gefundene Gerät antippen.
4. Im Editor das Gerät **„Klima“** (Gree) aufs Panel ziehen.

**Bedienen:** Ein/Aus · Modus **Kühlen / Heizen / Lüften / Entfeuchten / Auto** · Soll **16–30 °C** · Lüfter **Auto /
Niedrig / Mittel / Hoch / Turbo**. Die Raumtemperatur kommt vom Fühler im Gerät.

**Schlafmodus, Licht und LED-Licht** stehen als eigene Schalter in der Geräteliste (Zusatz „Gree (WLAN)“). Angezeigt wird
nur, was die Klimaanlage meldet.

**Schlafmodus:** Laut Gree-Anleitungen anderer Modelle hebt er beim Kühlen das Soll nach 1 Stunde um 1 °C und nach 2
Stunden um 2 °C an, beim Heizen senkt er es entsprechend. In „Lüften“ und „Auto“ nehmen manche Geräte ihn nicht an, der
Schalter springt dann zurück. Leiser wird es mit Lüfter „Niedrig“.

**Gut zu wissen**
- Das Panel fragt alle 10 Sekunden ab; so lange kann es dauern, bis Änderungen per Fernbedienung erscheinen.
- Ist die Klimaanlage nicht erreichbar, verfällt ein Befehl („Befehl wurde nicht bestätigt“) – sie schaltet später nicht
  von selbst.
- Bekommt die Klimaanlage vom Router eine neue Adresse, findet das Panel sie selbst wieder.
- Es gibt Berichte, dass Updates des WLAN-Moduls über die App den lokalen Zugang schließen. Läuft alles, das Update
  besser auslassen.

---

← Zurück zur [Startseite](Home)
