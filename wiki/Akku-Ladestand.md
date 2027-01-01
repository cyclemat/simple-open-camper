# 🔋 Bluetooth-Akku (nur Ladestand)

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta – im Panel an echter Hardware noch nicht getestet* ·
Anbindung: Bluetooth · nur lesen

Manche Akkus haben ein Bluetooth-Modul, das **kein BMS-Protokoll** spricht. Es meldet nur den **Ladestand in %** über
den allgemeinen Bluetooth-Dienst „Battery Service“ (0x180F). Diesen Wert zeigt auch eine generische Hersteller-App
an. Für solche Akkus gibt es diesen Typ: Das Panel liest den Ladestand und zeigt ihn als Akku-Kachel an.

**Beispiel:** **LiFORCE LiFOHD** (Bluetooth-Modul EHOLDER BT502, Name „PRINFI…“ oder „PRBASE…“). Der Hersteller ist
insolvent, die App gibt es nicht mehr. Mit dem [SOC BT-Check](BT-Check) haben wir geprüft, dass dieser Akku auf kein
bekanntes Akku-Protokoll antwortet, auch nicht auf die breite Suche. Er meldet nur den Ladestand.

## Was zeigt das Panel?

- **Ladestand in %**, dazu Firmware und Seriennummer, wenn das Modul sie angibt.
- **Keine** Spannung, **kein** Strom, keine Zellen: Das Modul liefert sie nicht.
- Der Ladestand lässt sich wie bei jedem Akku in Regeln, in Home Assistant und auf dem Cerbo verwenden.

## Einrichten

1. Im Panel unter **Akkus (BMS) → Gerät hinzufügen** suchen.
2. **LiFORCE** wird am Namen („PRINFI…“/„PRBASE…“) erkannt und bekommt den Typ automatisch.
3. **Andere Akkus** mit diesem Dienst unter „Nicht erkannte Bluetooth-Geräte“ von Hand als
   **„Bluetooth-Akku, nur Ladestand“** hinzufügen. Hat das Gerät den Dienst nicht, meldet das Panel
   „Kein Batteriestand-Dienst (180F/2A19)“.
4. Die Original-App schließen, falls es eine gibt: Es geht immer nur eine Bluetooth-Verbindung gleichzeitig.

## Hinweise

- Steht der Wert immer auf genau 100 %, ist der Akku entweder voll, oder das Bluetooth-Modul bekommt vom BMS gar keine
  Daten und schickt einen festen Wert. Prüfen lässt sich das mit einer Last: Fällt der Wert nach einigen Minuten
  Belastung nicht, taugt er nicht als Ladestand.
- Hat dein Akku doch ein Protokoll (eine App zeigt Spannung und Strom), lohnt ein Bericht mit dem
  [SOC BT-Check](BT-Check). Dann bauen wir einen richtigen Treiber.
