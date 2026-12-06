# Fertige Firmware – Version 0.2.25

Gebaut aus Commit 51ed36f (2026-12-04 05:23 UTC).

**Per USB (komplett, Adresse 0x0):** die Datei des Boards in diesem Ordner, z. B.
`esptool.py write_flash 0x0 panel-waveshare-7b.bin` – fuer neue Geraete. **Achtung: loescht die Einstellungen**
(WLAN, Geraete, Kacheln), weil die Datei auch den Einstellungsbereich enthaelt.

**Per USB, Einstellungen behalten:** die gleichnamige Datei aus `ota/` an Adresse 0x10000, z. B.
`esptool.py write_flash 0x10000 ota/panel-waveshare-7b.bin`.

**Ueber die Weboberflaeche (Update):** die gleichnamige Datei in `ota/`.

| Board | Version | Komplett (USB) | Update (Weboberflaeche) | vorige Fassung |
|---|---|---|---|---|
| fn28-partitionen | 0.2.24 (307f893) | – | [ota/fn28-partitionen.bin](ota/fn28-partitionen.bin) (3 KB) | – |
| panel-crowpanel-146-es | 0.2.25 (51ed36f) | [panel-crowpanel-146-es.bin](panel-crowpanel-146-es.bin) (4130 KB) | [ota/panel-crowpanel-146-es.bin](ota/panel-crowpanel-146-es.bin) (4066 KB) | – |
| panel-crowpanel-146-fr | 0.2.25 (51ed36f) | [panel-crowpanel-146-fr.bin](panel-crowpanel-146-fr.bin) (4133 KB) | [ota/panel-crowpanel-146-fr.bin](ota/panel-crowpanel-146-fr.bin) (4069 KB) | – |
| panel-crowpanel-146 | 0.2.25 (51ed36f) | [panel-crowpanel-146.bin](panel-crowpanel-146.bin) (4039 KB) | [ota/panel-crowpanel-146.bin](ota/panel-crowpanel-146.bin) (3975 KB) | – |
| panel-crowpanel-p4-5-es | 0.2.25 (51ed36f) | [panel-crowpanel-p4-5-es.bin](panel-crowpanel-p4-5-es.bin) (4705 KB) | [ota/panel-crowpanel-p4-5-es.bin](ota/panel-crowpanel-p4-5-es.bin) (4641 KB) | – |
| panel-crowpanel-p4-5-fr | 0.2.25 (51ed36f) | [panel-crowpanel-p4-5-fr.bin](panel-crowpanel-p4-5-fr.bin) (4709 KB) | [ota/panel-crowpanel-p4-5-fr.bin](ota/panel-crowpanel-p4-5-fr.bin) (4645 KB) | – |
| panel-crowpanel-p4-5 | 0.2.25 (51ed36f) | [panel-crowpanel-p4-5.bin](panel-crowpanel-p4-5.bin) (4614 KB) | [ota/panel-crowpanel-p4-5.bin](ota/panel-crowpanel-p4-5.bin) (4550 KB) | – |
| panel-crowpanel-p4-es | 0.2.25 (51ed36f) | [panel-crowpanel-p4-es.bin](panel-crowpanel-p4-es.bin) (4818 KB) | [ota/panel-crowpanel-p4-es.bin](ota/panel-crowpanel-p4-es.bin) (4754 KB) | – |
| panel-crowpanel-p4-fr | 0.2.25 (51ed36f) | [panel-crowpanel-p4-fr.bin](panel-crowpanel-p4-fr.bin) (4822 KB) | [ota/panel-crowpanel-p4-fr.bin](ota/panel-crowpanel-p4-fr.bin) (4758 KB) | – |
| panel-crowpanel-p4 | 0.2.25 (51ed36f) | [panel-crowpanel-p4.bin](panel-crowpanel-p4.bin) (4727 KB) | [ota/panel-crowpanel-p4.bin](ota/panel-crowpanel-p4.bin) (4663 KB) | – |
| panel-crowpanel-s3-7 | 0.2.25 (51ed36f) | [panel-crowpanel-s3-7.bin](panel-crowpanel-s3-7.bin) (3800 KB) | [ota/panel-crowpanel-s3-7.bin](ota/panel-crowpanel-s3-7.bin) (3736 KB) | – |
| panel-freenove-28 | 0.2.25 (51ed36f) | [panel-freenove-28.bin](panel-freenove-28.bin) (4225 KB) | [ota/panel-freenove-28.bin](ota/panel-freenove-28.bin) (4161 KB) | – |
| panel-waveshare-43b | 0.2.25 (51ed36f) | [panel-waveshare-43b.bin](panel-waveshare-43b.bin) (3816 KB) | [ota/panel-waveshare-43b.bin](ota/panel-waveshare-43b.bin) (3752 KB) | – |
| panel-waveshare-7-800 | 0.2.25 (51ed36f) | [panel-waveshare-7-800.bin](panel-waveshare-7-800.bin) (3799 KB) | [ota/panel-waveshare-7-800.bin](ota/panel-waveshare-7-800.bin) (3735 KB) | – |
| panel-waveshare-7b | 0.2.25 (51ed36f) | [panel-waveshare-7b.bin](panel-waveshare-7b.bin) (3856 KB) | [ota/panel-waveshare-7b.bin](ota/panel-waveshare-7b.bin) (3792 KB) | – |
| panel-waveshare-p4-4c-es | 0.2.25 (51ed36f) | [panel-waveshare-p4-4c-es.bin](panel-waveshare-p4-4c-es.bin) (4944 KB) | [ota/panel-waveshare-p4-4c-es.bin](ota/panel-waveshare-p4-4c-es.bin) (4880 KB) | – |
| panel-waveshare-p4-4c-fr | 0.2.25 (51ed36f) | [panel-waveshare-p4-4c-fr.bin](panel-waveshare-p4-4c-fr.bin) (4947 KB) | [ota/panel-waveshare-p4-4c-fr.bin](ota/panel-waveshare-p4-4c-fr.bin) (4883 KB) | – |
| panel-waveshare-p4-4c-r1 | 0.2.25 (51ed36f) | [panel-waveshare-p4-4c-r1.bin](panel-waveshare-p4-4c-r1.bin) (4847 KB) | [ota/panel-waveshare-p4-4c-r1.bin](ota/panel-waveshare-p4-4c-r1.bin) (4783 KB) | – |
| panel-waveshare-p4-4c | 0.2.25 (51ed36f) | [panel-waveshare-p4-4c.bin](panel-waveshare-p4-4c.bin) (4849 KB) | [ota/panel-waveshare-p4-4c.bin](ota/panel-waveshare-p4-4c.bin) (4785 KB) | – |
| satellit-cyd | 0.2.25 (51ed36f) | [satellit-cyd.bin](satellit-cyd.bin) (2112 KB) | [ota/satellit-cyd.bin](ota/satellit-cyd.bin) (2048 KB) | – |
| satellit-esp32-c3-oled | 0.2.24 (06ce7ef) | [satellit-esp32-c3-oled.bin](satellit-esp32-c3-oled.bin) (2038 KB) | [ota/satellit-esp32-c3-oled.bin](ota/satellit-esp32-c3-oled.bin) (1974 KB) | – |
| satellit-esp32-c3 | 0.2.24 (06ce7ef) | [satellit-esp32-c3.bin](satellit-esp32-c3.bin) (2010 KB) | [ota/satellit-esp32-c3.bin](ota/satellit-esp32-c3.bin) (1946 KB) | – |
| satellit-esp32-c6 | 0.2.24 (06ce7ef) | [satellit-esp32-c6.bin](satellit-esp32-c6.bin) (2062 KB) | [ota/satellit-esp32-c6.bin](ota/satellit-esp32-c6.bin) (1998 KB) | – |
| satellit-esp32-s3 | 0.2.25 (51ed36f) | [satellit-esp32-s3.bin](satellit-esp32-s3.bin) (1809 KB) | [ota/satellit-esp32-s3.bin](ota/satellit-esp32-s3.bin) (1745 KB) | – |
| satellit-esp32 | 0.2.25 (51ed36f) | [satellit-esp32.bin](satellit-esp32.bin) (1880 KB) | [ota/satellit-esp32.bin](ota/satellit-esp32.bin) (1816 KB) | – |
| satellit-relay16 | 0.2.25 (51ed36f) | [satellit-relay16.bin](satellit-relay16.bin) (1881 KB) | [ota/satellit-relay16.bin](ota/satellit-relay16.bin) (1817 KB) | – |
| satellit-shunt-c3 | 0.2.24 (06ce7ef) | [satellit-shunt-c3.bin](satellit-shunt-c3.bin) (1996 KB) | [ota/satellit-shunt-c3.bin](ota/satellit-shunt-c3.bin) (1932 KB) | – |
| updater-esp32 | 0.2.25 (51ed36f) | – | [ota/updater-esp32.bin](ota/updater-esp32.bin) (936 KB) | – |
| zigbee-modul-h2 | 0.2.25 (51ed36f) | [zigbee-modul-h2.bin](zigbee-modul-h2.bin) (3549 KB) | [ota/zigbee-modul-h2.bin](ota/zigbee-modul-h2.bin) (826 KB) | – |
| zusatzdisplay-146 | 0.2.25 (51ed36f) | [zusatzdisplay-146.bin](zusatzdisplay-146.bin) (2273 KB) | [ota/zusatzdisplay-146.bin](ota/zusatzdisplay-146.bin) (2209 KB) | – |
| zusatzdisplay-cyd | 0.2.25 (51ed36f) | [zusatzdisplay-cyd.bin](zusatzdisplay-cyd.bin) (3944 KB) | [ota/zusatzdisplay-cyd.bin](ota/zusatzdisplay-cyd.bin) (2284 KB) | – |

**P4 – neue Speicheraufteilung seit 0.2.7** (2 x 6 MB Programm): Umstieg ohne Einstellungsverlust per USB
`esptool.py --chip esp32p4 write_flash 0x2000 ota/p4-bootloader.bin 0x8000 ota/p4-partitionen.bin 0x10000 ota/panel-crowpanel-p4.bin`
(bzw. Online-Flasher "Nur Firmware (Update)"). Das Dateisystem (Kachel-Anordnung, Regeln, Bilder) ist danach leer.

**Zigbee-Modul (ESP32-H2):** [zb_drivers.bin](zb_drivers.bin) (1565 KB) = Geraetetreiber allein,
per USB nach `0x1F0000` – das Programm (`ota/zigbee-modul-h2.bin` nach `0x10000`) bleibt dabei unberuehrt.

**Android-App „S.O.C. Live“:** eigenes Repository [soc-live-android](https://github.com/cyclemat/soc-live-android) – Download unter
[Releases](https://github.com/cyclemat/soc-live-android/releases) (Android 7 oder neuer, 64 Bit; Installation aus unbekannten Quellen erlauben).
