# 📶 Netzwerk

**Einstellungen → Netzwerk** am Panel · Reiter **Netzwerk** im Editor

## Bedienung

**Betriebsart** des Panels:

| Modus | Beschreibung |
|---|---|
| Netzwerk | Panel und Hub im Camp-WLAN |
| Router | Panel öffnet ein eigenes WLAN mit DHCP; der SMHUB Nano bucht sich ein, das Panel findet den Broker automatisch |
| Kombi | Eigenes WLAN für den Hub **und** Camp-WLAN, mit Internet-Weiterleitung (NAT) |

- **Panel-WLAN:** eigenes Netz des Panels – Name, Kanal, Passwort.
- **Camp-WLAN:** das Panel als Teilnehmer in einem vorhandenen WLAN.
- **Ausweich-WLAN** *(ab 0.2.41, Beta, optional)*: zweites Netz, z. B. ein mobiler Router – nur im Editor bzw. per
  seriellem Befehl `wifi2`. Siehe [unten](#ausweich-wlan).
- **Zugangspasswort** der Weboberfläche. Erster Start und Zugang: [Installation](Installation).
- **Funkkanäle:** WLAN und Zigbee teilen sich 2,4 GHz – siehe [Konfiguration → SMHUB Nano](Konfiguration#smhub-nano).
- Satelliten bekommen den WLAN-Zugang passend zur Betriebsart: [Satelliten einrichten](Satelliten-Einrichten).

## Ausweich-WLAN

*Ab 0.2.41, Beta, ungetestet.* Für alle, die zwischen Heimnetz und mobilem Router wechseln: Im Editor unter
**Netzwerk → Ausweich-WLAN** Name und Passwort des zweiten Netzes eintragen (leer = aus, ab Werk aus).

- Ist das **Camp-WLAN 30 s nicht erreichbar** (Kombi-Modus 60 s), verbindet sich das Panel mit dem Ausweich-WLAN.
  Klappt auch das nicht, probiert es abwechselnd beide Netze.
- **Zurück ins Camp-WLAN** geht es von selbst – ohne Dauer-Suche: Am Ausweich-WLAN sieht das Panel nach 2, 5, 10,
  20 und dann alle 30 Minuten kurz gezielt nach dem Camp-WLAN (die Verbindung bleibt dabei bestehen). Ist es zweimal
  hintereinander in Reichweite, wechselt das Panel zurück.
- Über das USB-Kabel: `wifi2 <Name> <Passwort>`, `wifi2 delete`; `wifi` zeigt, welches Netz gerade genutzt wird.
- Satelliten kennen bisher nur ein WLAN.

## Themen

| Seite | Inhalt |
|---|---|
| [Tailscale – Fernzugriff](Tailscale) | von unterwegs aufs Panel (P4 und rundes Panel, Beta) |
| [Home Assistant](Home-Assistant) | Integration „Simple Open Camper“ mit Zugangscode |
| [Nachrichten aufs Handy (ntfy)](Regeln#nachrichten-aufs-handy-ntfy) | Meldungen aus Regeln |
| [Mobilfunk-Modem (LTE)](Mobilfunk-Modem) | Internet über SIM-Karte, z. B. A7670E (Beta) |
| [Meshtastic (LoRa)](Meshtastic) | Nachrichten aus Regeln übers LoRa-Mesh, ohne Internet (Beta) |
| [App „S.O.C. Live“](App) · [Live-Ansicht](Live-Ansicht) | Panel im Netz bedienen |

---

← Zurück zur [Startseite](Home)
