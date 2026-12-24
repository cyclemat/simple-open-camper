# 🔌 E-Blocks (Elektroblöcke)

Der **Elektroblock** (E-Block, Verteiler) sitzt in fast jedem Reisemobil und Wohnwagen: Er verteilt die 12 V auf
Licht, Pumpe und Steckdosen, trennt Aufbau- und Starterbatterie und misst die Tanks. Bedient wird er über ein kleines
Bedienteil an der Wand. Das Panel kann dieses Bedienteil ersetzen oder mithören – je nach Hersteller auf
unterschiedlichem Weg.

## Unterstützte E-Blocks

| E-Block | Bedienteil | Anbindung | Panel | Stand | Seite |
|---|---|---|---|---|---|
| **CBE DS-300** (auch DS-300/E) | PC-100, PC-200, PC220 | I²C: Relaismodul + Messwandler am 16-poligen Stecker 17 | nur ESP32-P4 | Beta, ungetestet | [CBE DS-300](E-Block-CBE-DS300) |
| **Nordelettronica** NE185, NE355 | NE187, NE334, NE274 | RS485-Kabel (mithören, Schalten optional) | alle mit RS485 | Beta, ungetestet | [Nordelettronica](E-Block-Nordelettronica) |
| **ArSilicii** (TTK-Bus, z. B. CP5L24, AL-BK20) | CP5-TTK | LIN-Modul (Eindraht-Bus, mithören oder Bedienteil ersetzen) | – | in Vorbereitung (Protokoll bekannt, Mittester gesucht) | [ArSilicii](E-Block-ArSilicii) |

Weitere Hersteller (z. B. Schaudt) folgen, sobald jemand mit so einem Block mittesten kann – bitte im
[Discord](https://discord.gg/wvPvU5Mc6G) oder als Issue melden.

## Werte auf dem Panel

Alle E-Blocks erscheinen im Editor wie die Anschlüsse eines Satelliten (z. B. „CBE“ bzw. „RS485“): Tanks,
Temperaturen, Spannungen und Schalter lassen sich einzeln als Kacheln aufs Panel ziehen, auch in Home Assistant
(über MQTT) und in den [Regeln](Regeln).

Dazu gibt es eine **ganze Seite „E-Block“** (Editor → Seite → **Ganze Seite: E-Block**): oben die Schalter groß
(CBE: 12-V-Verbraucher, Wasserpumpe; Nordelettronica: Licht innen/außen, Wasserpumpe), darunter Tanks,
Temperaturen und Spannungen. Im Editor fasst der Reiter **Einstellungen → E-Block** beide zusammen (CBE wird dort
eingerichtet, Nordelettronica am RS485-Anschluss).

---

← Zurück zur [Startseite](Home) · 🇬🇧 [English](EN-E-Blocks)
