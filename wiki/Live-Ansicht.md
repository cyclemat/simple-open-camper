# Live-Ansicht

### 📱 Live-Ansicht (Panel im Browser bedienen)

- **`http://<panel>/live`** (bzw. Knopf **„Live“** oben im Editor) zeigt das Panel mit seinen Seiten und Kacheln im
  Browser – **Antippen schaltet**, **lange drücken** öffnet Helligkeit bzw. Ein/Aus. Werte frischen sich alle 1,5 s auf.
- **Heizung antippen** *(ab 0.2.27, Beta)*: Werte und Bedienung wie am Panel – Ein/Aus, Solltemperatur (bzw.
  Lüftungsstufe), Stufe, Boiler und Energie. Das gilt auch für die App „S.O.C. Live“, die diese Seite anzeigt.
- Geschützt durch das **Zugangspasswort** (wie der Editor). Am Handy „Zum Startbildschirm hinzufügen“ (iPhone: siehe [iPhone](iPhone)) – dann startet
  sie wie eine App; quer gehalten wird das Panel größer. Mit **Tailscale** auch von unterwegs
  (`http://<name-im-tailnet>/live`).
- Kostet am Panel nur Rechenzeit, solange jemand zuschaut; geschaltet wird über dieselben Wege wie am Bildschirm.
- **Änderungen kommen von allein** *(ab 0.2.29, Beta)*: Werden am Panel oder im Editor Kacheln, Seiten, Hintergründe
  oder eigene Symbole geändert, zeigt eine offene Live-Ansicht nach wenigen Sekunden den neuen Stand – ohne Neuladen.
- **Ganze Seiten** *(ab 0.2.29, Beta)*: Eine Seite „Victron-Übersicht“ zeigt in der Live-Ansicht echte Werte mit
  Kurzinfo, Übersicht, Füllständen und Meldungen (siehe [GX Display Emulation](GX-Display-Emulation)), eine Seite
  „Heizung“ die Heizung mit Bedienung. Bisher war dort nur eine Vorschau ohne Werte zu sehen. Ab 0.2.30 *(Beta)*
  auch eine Seite „Wasserwaage“ (siehe [Wasserwaage](Wasserwaage)); hochkant ordnet die App ganze Seiten
  untereinander an, statt sie klein in die Mitte zu setzen.
- **Schneller Start** *(ab 0.2.29, Beta)*: Die Seite selbst wird nur nach einem Firmware-Update neu übertragen, sonst
  kommen nur noch die Werte. Das merkt man vor allem über Tailscale.
