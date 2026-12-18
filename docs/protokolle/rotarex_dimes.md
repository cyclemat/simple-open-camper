# Rotarex DIMES – Bluetooth-Protokoll (Kurzfassung)

Grundlage: eigene Auswertung der Hersteller-App. Eigene Umsetzung im Mopeka-Modul (`src/mopeka.cpp`,
Modell `MODEL_ROTAREX = 0x500`). **Beta, an keinem Sensor getestet.**

Der Rotarex DIMES ist ein Füllstandssensor für LPG-Gasflaschen. Er sendet seine Werte **unverschlüsselt im
Werbepaket** – wie die Mopeka-Sensoren. Keine Verbindung, kein Schlüssel.

## Erkennung

- Gerätename (in der Scan-Antwort): `SRG-1-WAVE`.
- Dienst-UUID im Werbepaket: `2b67836a-183d-45da-a1bf-381b05e1bde8`.
- Hersteller-Kennung (Company-ID): `0xFFFF`. Die ist mehrdeutig (unregistriert), darum erkennt das Panel den Sensor
  **nur zusammen mit der Dienst-UUID** – sonst würden fremde `0xFFFF`-Pakete fälschlich als Rotarex gedeutet.

## Herstellerdaten (nach den zwei Bytes Company-ID)

| Byte | Bedeutung |
|---|---|
| 0 | Zähler (steigt je Paket) |
| 1 | Batterie in % |
| 2 | Füllstand in % (Rohwert); `0xFC`–`0xFF` = Fehler/kein Messwert |
| 3 | `0x00` |

## Anzeige: Rohwert oder „wie App“

Byte 2 ist ein **Rohwert**. Die Hersteller-App zeigt stattdessen einen umgerechneten Wert (EU-Kurve):

```
Anzeige-% = round(0,7 × Rohwert + 14,07)   (auf 0…100 begrenzt)
```

Das Panel bietet beides an: ab Werk den **Rohwert**, per Schalter **„Anzeige wie App (EU)“** die umgerechnete
Anzeige. Die Einstellung gilt je Sensor und wird dauerhaft gespeichert (NVS-Schlüssel `p<Index>` im Namensraum
`mopeka`, getrennt von Name/Flaschenvorgabe).

## Nur Lesen

Es wird ausschließlich mitgehört. Es werden keine Befehle an den Sensor gesendet (keine Verbindung, keine
Kalibrierung, keine Konfiguration – das bleibt in der Hersteller-App).
