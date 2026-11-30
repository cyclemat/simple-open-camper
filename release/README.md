# Fertige Firmware – Version 0.2.11

Gebaut aus Commit 4eec08a (2026-11-30 02:48 UTC).

**Per USB (komplett, Adresse 0x0):** die Datei des Boards in diesem Ordner, z. B.
`esptool.py write_flash 0x0 panel-waveshare-7b.bin` – fuer neue Geraete. **Achtung: loescht die Einstellungen**
(WLAN, Geraete, Kacheln), weil die Datei auch den Einstellungsbereich enthaelt.

**Per USB, Einstellungen behalten:** die gleichnamige Datei aus `ota/` an Adresse 0x10000, z. B.
`esptool.py write_flash 0x10000 ota/panel-waveshare-7b.bin`.

**Ueber die Weboberflaeche (Update):** die gleichnamige Datei in `ota/`.

| Board | Version | Komplett (USB) | Update (Weboberflaeche) | vorige Fassung |
|---|---|---|---|---|
| panel-crowpanel-146-es | 0.2.11 (4eec08a) | [panel-crowpanel-146-es.bin](panel-crowpanel-146-es.bin) (3973 KB) | [ota/panel-crowpanel-146-es.bin](ota/panel-crowpanel-146-es.bin) (3909 KB) | – |
| panel-crowpanel-146-fr | 0.2.11 (4eec08a) | [panel-crowpanel-146-fr.bin](panel-crowpanel-146-fr.bin) (3976 KB) | [ota/panel-crowpanel-146-fr.bin](ota/panel-crowpanel-146-fr.bin) (3912 KB) | – |
| panel-crowpanel-146 | 0.2.11 (4eec08a) | [panel-crowpanel-146.bin](panel-crowpanel-146.bin) (3897 KB) | [ota/panel-crowpanel-146.bin](ota/panel-crowpanel-146.bin) (3833 KB) | – |
| panel-crowpanel-p4-5-es | 0.2.11 (4eec08a) | [panel-crowpanel-p4-5-es.bin](panel-crowpanel-p4-5-es.bin) (4466 KB) | [ota/panel-crowpanel-p4-5-es.bin](ota/panel-crowpanel-p4-5-es.bin) (4402 KB) | – |
| panel-crowpanel-p4-5-fr | 0.2.11 (4eec08a) | [panel-crowpanel-p4-5-fr.bin](panel-crowpanel-p4-5-fr.bin) (4469 KB) | [ota/panel-crowpanel-p4-5-fr.bin](ota/panel-crowpanel-p4-5-fr.bin) (4405 KB) | – |
| panel-crowpanel-p4-5 | 0.2.11 (4eec08a) | [panel-crowpanel-p4-5.bin](panel-crowpanel-p4-5.bin) (4389 KB) | [ota/panel-crowpanel-p4-5.bin](ota/panel-crowpanel-p4-5.bin) (4325 KB) | – |
| panel-crowpanel-p4-es | 0.2.11 (4eec08a) | [panel-crowpanel-p4-es.bin](panel-crowpanel-p4-es.bin) (4499 KB) | [ota/panel-crowpanel-p4-es.bin](ota/panel-crowpanel-p4-es.bin) (4435 KB) | – |
| panel-crowpanel-p4-fr | 0.2.11 (4eec08a) | [panel-crowpanel-p4-fr.bin](panel-crowpanel-p4-fr.bin) (4315 KB) | [ota/panel-crowpanel-p4-fr.bin](ota/panel-crowpanel-p4-fr.bin) (4251 KB) | – |
| panel-crowpanel-p4 | 0.2.11 (4eec08a) | [panel-crowpanel-p4.bin](panel-crowpanel-p4.bin) (4422 KB) | [ota/panel-crowpanel-p4.bin](ota/panel-crowpanel-p4.bin) (4358 KB) | – |
| panel-waveshare-7b | 0.2.11 (4eec08a) | [panel-waveshare-7b.bin](panel-waveshare-7b.bin) (3639 KB) | [ota/panel-waveshare-7b.bin](ota/panel-waveshare-7b.bin) (3575 KB) | – |
| panel-waveshare-p4-4c-es | 0.2.11 (4eec08a) | [panel-waveshare-p4-4c-es.bin](panel-waveshare-p4-4c-es.bin) (4708 KB) | [ota/panel-waveshare-p4-4c-es.bin](ota/panel-waveshare-p4-4c-es.bin) (4644 KB) | – |
| panel-waveshare-p4-4c-fr | 0.2.11 (4eec08a) | [panel-waveshare-p4-4c-fr.bin](panel-waveshare-p4-4c-fr.bin) (4711 KB) | [ota/panel-waveshare-p4-4c-fr.bin](ota/panel-waveshare-p4-4c-fr.bin) (4647 KB) | – |
| panel-waveshare-p4-4c-r1 | 0.2.11 (4eec08a) | [panel-waveshare-p4-4c-r1.bin](panel-waveshare-p4-4c-r1.bin) (4626 KB) | [ota/panel-waveshare-p4-4c-r1.bin](ota/panel-waveshare-p4-4c-r1.bin) (4562 KB) | – |
| panel-waveshare-p4-4c | 0.2.11 (4eec08a) | [panel-waveshare-p4-4c.bin](panel-waveshare-p4-4c.bin) (4628 KB) | [ota/panel-waveshare-p4-4c.bin](ota/panel-waveshare-p4-4c.bin) (4564 KB) | – |
| satellit-cyd | 0.2.11 (4eec08a) | [satellit-cyd.bin](satellit-cyd.bin) (2111 KB) | [ota/satellit-cyd.bin](ota/satellit-cyd.bin) (2047 KB) | – |
| satellit-esp32-c3-oled | 0.2.11 (4eec08a) | [satellit-esp32-c3-oled.bin](satellit-esp32-c3-oled.bin) (2038 KB) | [ota/satellit-esp32-c3-oled.bin](ota/satellit-esp32-c3-oled.bin) (1974 KB) | – |
| satellit-esp32-c3 | 0.2.11 (4eec08a) | [satellit-esp32-c3.bin](satellit-esp32-c3.bin) (2010 KB) | [ota/satellit-esp32-c3.bin](ota/satellit-esp32-c3.bin) (1946 KB) | – |
| satellit-esp32-c6 | 0.2.11 (4eec08a) | [satellit-esp32-c6.bin](satellit-esp32-c6.bin) (2062 KB) | [ota/satellit-esp32-c6.bin](ota/satellit-esp32-c6.bin) (1998 KB) | – |
| satellit-esp32-s3 | 0.2.11 (4eec08a) | [satellit-esp32-s3.bin](satellit-esp32-s3.bin) (1808 KB) | [ota/satellit-esp32-s3.bin](ota/satellit-esp32-s3.bin) (1744 KB) | – |
| satellit-esp32 | 0.2.11 (4eec08a) | [satellit-esp32.bin](satellit-esp32.bin) (1879 KB) | [ota/satellit-esp32.bin](ota/satellit-esp32.bin) (1815 KB) | – |
| satellit-relay16 | 0.2.11 (4eec08a) | [satellit-relay16.bin](satellit-relay16.bin) (1880 KB) | [ota/satellit-relay16.bin](ota/satellit-relay16.bin) (1816 KB) | – |
| satellit-shunt-c3 | 0.2.11 (4eec08a) | [satellit-shunt-c3.bin](satellit-shunt-c3.bin) (1996 KB) | [ota/satellit-shunt-c3.bin](ota/satellit-shunt-c3.bin) (1932 KB) | – |
| updater-esp32 | 0.2.11 (4eec08a) | – | [ota/updater-esp32.bin](ota/updater-esp32.bin) (936 KB) | – |
| zigbee-modul-h2 | 0.2.11 (4eec08a) | [zigbee-modul-h2.bin](zigbee-modul-h2.bin) (3549 KB) | [ota/zigbee-modul-h2.bin](ota/zigbee-modul-h2.bin) (826 KB) | – |
| zusatzdisplay-146 | 0.2.11 (4eec08a) | [zusatzdisplay-146.bin](zusatzdisplay-146.bin) (2235 KB) | [ota/zusatzdisplay-146.bin](ota/zusatzdisplay-146.bin) (2171 KB) | – |
| zusatzdisplay-cyd | 0.2.11 (4eec08a) | [zusatzdisplay-cyd.bin](zusatzdisplay-cyd.bin) (3944 KB) | [ota/zusatzdisplay-cyd.bin](ota/zusatzdisplay-cyd.bin) (2286 KB) | – |

**P4 – neue Speicheraufteilung seit 0.2.7** (2 x 6 MB Programm): Umstieg ohne Einstellungsverlust per USB
`esptool.py --chip esp32p4 write_flash 0x2000 ota/p4-bootloader.bin 0x8000 ota/p4-partitionen.bin 0x10000 ota/panel-crowpanel-p4.bin`
(bzw. Online-Flasher "Nur Firmware (Update)"). Das Dateisystem (Kachel-Anordnung, Regeln, Bilder) ist danach leer.

**Zigbee-Modul (ESP32-H2):** [zb_drivers.bin](zb_drivers.bin) (1565 KB) = Geraetetreiber allein,
per USB nach `0x1F0000` – das Programm (`ota/zigbee-modul-h2.bin` nach `0x10000`) bleibt dabei unberuehrt.

**Android-App „S.O.C. Live“:** [soc-live.apk](soc-live.apk) (7677 KB) – Live-Ansicht des Panels als App,
Android 7 oder neuer, 64 Bit; Installation aus unbekannten Quellen erlauben.
