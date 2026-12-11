# Mobilfunk-Modem (LTE) – Internet über SIM-Karte

**Einstellungen → [Netzwerk](Netzwerk)** · *ab 0.2.36, Beta, an keinem Modem getestet*

Mit einem LTE-Modem und einer SIM-Karte geht das Panel auch **ohne Camp-WLAN ins Internet** – für Nachrichten aufs
Handy, Tailscale, Zeitabgleich und Updates. Nur Panels (P4, Waveshare S3), nicht das runde 1,46" und das Freenove 2,8".

## Welche Modems?

| Auswahl | Beispiele |
|---|---|
| SIMCom A7670E / A7608 / SIM7600 (LTE) | A7670E (LTE Cat 1, Europa), LilyGO T-A7670, SIM7600E |
| Quectel EC25 / EG25 / BG95 / BG96 | EC25-E, EG25-G |
| SIMCom SIM7070 / SIM7080 / SIM7000 | LTE-M / NB-IoT (wenig Daten, sparsam) |
| Anderes Modem | allgemeine AT-Befehle (3GPP) |

**5G:** 5G-Module (z. B. Quectel RM500Q, SIMCom SIM8200) hängen fast immer per **USB** an einem Rechner. Über die
serielle Schnittstelle gehen nur Module mit UART-Anschluss – die UART begrenzt dann die Geschwindigkeit auf einige
Mbit/s. Für Nachrichten, Fernzugriff und Werte reicht schon LTE Cat 1 (A7670E) bei Weitem.

## Anschluss

| Modem | Panel |
|---|---|
| TXD | RX-Pin (freier GPIO) |
| RXD | TX-Pin (freier GPIO) |
| GND | GND |
| PWRKEY | Einschalt-Pin (optional) |
| RESET | Reset-Pin (optional, aktiv low) |
| RTS / CTS | optional, Flusssteuerung (beide oder keiner) |
| VCC | **eigene kräftige Versorgung** (Spitzen bis 2 A) – nicht der 3,3-V-Pin des Panels |

- **Pegel:** Die meisten Modem-Platinen haben 3,3-V-Pegel an TX/RX (A7670E-Module meist mit Pegelwandler). Nackte Module
  mit 1,8 V brauchen einen Pegelwandler.
- **Einschalt-Pin:** Antwortet das Modem nicht, „drückt“ das Panel kurz PWRKEY (vorher nicht – bei laufendem Modem
  würde derselbe Druck es ausschalten). LilyGO T-A7670: PWRKEY über Transistor = „High“.
- Antenne(n) anschließen, SIM-Karte mit Datentarif einlegen.

## Einrichten

1. Editor → **Einstellungen → Netzwerk → Mobilfunk-Modem (LTE, Beta)** einschalten.
2. Modem wählen, **APN** des Anbieters eintragen (z. B. `internet`, `internet.telekom`, `web.vodafone.de`), ggf. SIM-PIN.
3. Schnittstelle, Pins und Baudrate (meist 115200) eintragen, **Speichern**.
4. „Stand“ zeigt den Ablauf: Modem → Netzsuche → Datenverbindung → **Online**, dazu Netz und Signalstärke.

**Internet über:** *Modem nur ohne Camp-WLAN (Ersatz)* – das Panel nimmt das WLAN, solange es verbunden ist, sonst das
Modem. *Immer das Modem* – alles läuft über Mobilfunk.

**Datenvolumen:** Tailscale, MQTT zu einem Server im Internet, Handy-Nachrichten und Updates laufen dann über
Mobilfunk. Werte im Panel selbst (Bluetooth, Kabel, Panel-WLAN) brauchen kein Datenvolumen.

Diagnose: serieller Befehl `modem`. Technik: [docs/protokolle/modem_ppp.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/modem_ppp.md).

---

← Zurück zu [Netzwerk](Netzwerk)
