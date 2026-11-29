# Fertige Firmware – Version 0.2.10

Gebaut aus Commit 29c1713 (2026-11-29 14:38 UTC).

**Per USB (komplett, Adresse 0x0):** die Datei des Boards in diesem Ordner, z. B.
`esptool.py write_flash 0x0 panel-waveshare-7b.bin` – fuer neue Geraete. **Achtung: loescht die Einstellungen**
(WLAN, Geraete, Kacheln), weil die Datei auch den Einstellungsbereich enthaelt.

**Per USB, Einstellungen behalten:** die gleichnamige Datei aus `ota/` an Adresse 0x10000, z. B.
`esptool.py write_flash 0x10000 ota/panel-waveshare-7b.bin`.

**Ueber die Weboberflaeche (Update):** die gleichnamige Datei in `ota/`.

| Board | Version | Komplett (USB) | Update (Weboberflaeche) | vorige Fassung |
|---|---|---|---|---|
| panel-crowpanel-146-es | 0.2.10 (9772fa3) | [panel-crowpanel-146-es.bin](panel-crowpanel-146-es.bin) (3960 KB) | [ota/panel-crowpanel-146-es.bin](ota/panel-crowpanel-146-es.bin) (3896 KB) | – |
| panel-crowpanel-146-fr | 0.2.10 (9772fa3) | [panel-crowpanel-146-fr.bin](panel-crowpanel-146-fr.bin) (3963 KB) | [ota/panel-crowpanel-146-fr.bin](ota/panel-crowpanel-146-fr.bin) (3899 KB) | – |
| panel-crowpanel-146 | 0.2.10 (6149b95) | [panel-crowpanel-146.bin](panel-crowpanel-146.bin) (3890 KB) | [ota/panel-crowpanel-146.bin](ota/panel-crowpanel-146.bin) (3826 KB) | – |
| panel-crowpanel-p4-5-es | 0.2.10 (29c1713) | [panel-crowpanel-p4-5-es.bin](panel-crowpanel-p4-5-es.bin) (4458 KB) | [ota/panel-crowpanel-p4-5-es.bin](ota/panel-crowpanel-p4-5-es.bin) (4394 KB) | – |
| panel-crowpanel-p4-5-fr | 0.2.10 (29c1713) | [panel-crowpanel-p4-5-fr.bin](panel-crowpanel-p4-5-fr.bin) (4461 KB) | [ota/panel-crowpanel-p4-5-fr.bin](ota/panel-crowpanel-p4-5-fr.bin) (4397 KB) | – |
| panel-crowpanel-p4-5 | 0.2.10 (29c1713) | [panel-crowpanel-p4-5.bin](panel-crowpanel-p4-5.bin) (4381 KB) | [ota/panel-crowpanel-p4-5.bin](ota/panel-crowpanel-p4-5.bin) (4317 KB) | – |
| panel-crowpanel-p4-es | 0.2.10 (9772fa3) | [panel-crowpanel-p4-es.bin](panel-crowpanel-p4-es.bin) (4468 KB) | [ota/panel-crowpanel-p4-es.bin](ota/panel-crowpanel-p4-es.bin) (4404 KB) | – |
| panel-crowpanel-p4-fr | 0.2.10 (9772fa3) | [panel-crowpanel-p4-fr.bin](panel-crowpanel-p4-fr.bin) (4471 KB) | [ota/panel-crowpanel-p4-fr.bin](ota/panel-crowpanel-p4-fr.bin) (4407 KB) | – |
| panel-crowpanel-p4 | 0.2.10 (6149b95) | [panel-crowpanel-p4.bin](panel-crowpanel-p4.bin) (4413 KB) | [ota/panel-crowpanel-p4.bin](ota/panel-crowpanel-p4.bin) (4349 KB) | – |
| panel-waveshare-7b | 0.2.10 (6149b95) | [panel-waveshare-7b.bin](panel-waveshare-7b.bin) (3631 KB) | [ota/panel-waveshare-7b.bin](ota/panel-waveshare-7b.bin) (3567 KB) | – |
| satellit-cyd | 0.2.10 (9772fa3) | [satellit-cyd.bin](satellit-cyd.bin) (2101 KB) | [ota/satellit-cyd.bin](ota/satellit-cyd.bin) (2037 KB) | – |
| satellit-esp32-c3-oled | 0.2.10 (9772fa3) | [satellit-esp32-c3-oled.bin](satellit-esp32-c3-oled.bin) (2026 KB) | [ota/satellit-esp32-c3-oled.bin](ota/satellit-esp32-c3-oled.bin) (1962 KB) | – |
| satellit-esp32-c3 | 0.2.10 (9772fa3) | [satellit-esp32-c3.bin](satellit-esp32-c3.bin) (1998 KB) | [ota/satellit-esp32-c3.bin](ota/satellit-esp32-c3.bin) (1934 KB) | – |
| satellit-esp32-c6 | 0.2.10 (9772fa3) | [satellit-esp32-c6.bin](satellit-esp32-c6.bin) (2061 KB) | [ota/satellit-esp32-c6.bin](ota/satellit-esp32-c6.bin) (1997 KB) | – |
| satellit-esp32-s3 | 0.2.10 (9772fa3) | [satellit-esp32-s3.bin](satellit-esp32-s3.bin) (1797 KB) | [ota/satellit-esp32-s3.bin](ota/satellit-esp32-s3.bin) (1733 KB) | – |
| satellit-esp32 | 0.2.10 (9772fa3) | [satellit-esp32.bin](satellit-esp32.bin) (1867 KB) | [ota/satellit-esp32.bin](ota/satellit-esp32.bin) (1803 KB) | – |
| satellit-relay16 | 0.2.10 (9772fa3) | [satellit-relay16.bin](satellit-relay16.bin) (1868 KB) | [ota/satellit-relay16.bin](ota/satellit-relay16.bin) (1804 KB) | – |
| satellit-shunt-c3 | 0.2.10 (9772fa3) | [satellit-shunt-c3.bin](satellit-shunt-c3.bin) (1984 KB) | [ota/satellit-shunt-c3.bin](ota/satellit-shunt-c3.bin) (1920 KB) | – |
| updater-esp32 | 0.2.10 (9772fa3) | – | [ota/updater-esp32.bin](ota/updater-esp32.bin) (936 KB) | – |
| zigbee-modul-h2 | 0.2.10 (9772fa3) | [zigbee-modul-h2.bin](zigbee-modul-h2.bin) (3549 KB) | [ota/zigbee-modul-h2.bin](ota/zigbee-modul-h2.bin) (826 KB) | – |
| zusatzdisplay-146 | 0.2.10 (9772fa3) | [zusatzdisplay-146.bin](zusatzdisplay-146.bin) (2224 KB) | [ota/zusatzdisplay-146.bin](ota/zusatzdisplay-146.bin) (2160 KB) | – |
| zusatzdisplay-cyd | 0.2.10 (9772fa3) | [zusatzdisplay-cyd.bin](zusatzdisplay-cyd.bin) (3944 KB) | [ota/zusatzdisplay-cyd.bin](ota/zusatzdisplay-cyd.bin) (2274 KB) | – |

**P4 – neue Speicheraufteilung seit 0.2.7** (2 x 6 MB Programm): Umstieg ohne Einstellungsverlust per USB
`esptool.py --chip esp32p4 write_flash 0x2000 ota/p4-bootloader.bin 0x8000 ota/p4-partitionen.bin 0x10000 ota/panel-crowpanel-p4.bin`
(bzw. Online-Flasher "Nur Firmware (Update)"). Das Dateisystem (Kachel-Anordnung, Regeln, Bilder) ist danach leer.

**Zigbee-Modul (ESP32-H2):** [zb_drivers.bin](zb_drivers.bin) (1565 KB) = Geraetetreiber allein,
per USB nach `0x1F0000` – das Programm (`ota/zigbee-modul-h2.bin` nach `0x10000`) bleibt dabei unberuehrt.

**Android-App „S.O.C. Live“:** [soc-live.apk](soc-live.apk) (7677 KB) – Live-Ansicht des Panels als App,
Android 7 oder neuer, 64 Bit; Installation aus unbekannten Quellen erlauben.
