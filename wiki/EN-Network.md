# 📶 Network

**Settings → Network** on the panel · **Network** tab in the editor

## Operation

**Operating mode** of the panel:

| Mode | Description |
|---|---|
| Network | Panel and hub on your home Wi-Fi |
| Router | Panel opens its own Wi-Fi with DHCP; the SMHUB Nano joins it, the panel finds the broker automatically |
| Combined | Own Wi-Fi for the hub **and** home Wi-Fi, with internet forwarding (NAT) |

- **Panel Wi-Fi:** the panel's own network – name, channel, password.
- **Camp Wi-Fi:** the panel as a client in an existing Wi-Fi.
- **Fallback Wi-Fi** *(from 0.2.41, beta, optional)*: a second network, e.g. a mobile router – only in the editor or
  via the serial command `wifi2`. See [below](#fallback-wi-fi).
- **Access password** of the web interface. First start and access: [Installation](EN-Installation).
- **Radio channels:** Wi-Fi and Zigbee share 2.4 GHz – see [Configuration → SMHUB Nano](EN-Configuration).
- Satellites get their Wi-Fi access to match the operating mode: [Setting up a satellite](EN-Satellite-Setup).

## Fallback Wi-Fi

*From 0.2.41, beta, untested.* For everyone switching between a home network and a mobile router: in the editor under
**Network → Fallback Wi-Fi** enter name and password of the second network (empty = off, off by default).

- If the **camp Wi-Fi cannot be reached for 30 s** (combined mode 60 s), the panel connects to the fallback Wi-Fi.
  If that fails too, it tries both networks alternately.
- **Back to the camp Wi-Fi** happens by itself – without constant scanning: while on the fallback Wi-Fi the panel
  briefly looks for the camp Wi-Fi after 2, 5, 10, 20 and then every 30 minutes (the connection stays up). If it is in
  range twice in a row, the panel switches back.
- Via the USB cable: `wifi2 <name> <password>`, `wifi2 delete`; `wifi` shows which network is in use.
- Satellites only know one Wi-Fi so far.

## Topics

| Page | Content |
|---|---|
| [Tailscale – remote access](EN-Tailscale) | reach the panel from anywhere (P4 and round panel, beta) |
| [Home Assistant](EN-Home-Assistant) | "Simple Open Camper" integration with access code |
| [Phone notifications (ntfy)](EN-Rules#phone-notifications-ntfy) | messages from rules (German page) |
| [Cellular modem (LTE)](EN-Mobile-Modem) | internet via SIM card, e.g. A7670E (beta) |
| [Meshtastic (LoRa)](EN-Meshtastic) | messages from rules over the LoRa mesh, no internet (beta) |
| [App "S.O.C. Live"](EN-App) · [Live view](EN-Live-View) | use the panel over the network |

---

← Back to the [start page](EN-Home)
