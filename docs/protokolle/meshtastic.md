# Meshtastic – Client-Schnittstelle (Seriell / TCP)

Eigene Umsetzung in `src/meshtastic.cpp` nach der öffentlichen Meshtastic-Doku („Client API“) und den Feldnummern aus
`meshtastic/protobufs` (mesh.proto). Kein Code übernommen, keine Protobuf-Bibliothek – nur die wenigen Felder von Hand.

## Rahmen

Seriell (Serial-Modul im Modus PROTO bzw. USB-Konsole) und TCP (Port 4403) nutzen dasselbe Format:

```
0x94 0xC3 <Länge High> <Länge Low> <Protobuf, max. 512 Byte>
```

Bytes außerhalb solcher Rahmen sind Protokollzeilen des Geräts und werden ignoriert. Vor dem ersten Rahmen schickt
der Client 32 × `0xC3` (weckt ein schlafendes Gerät, bringt den Leser in Tritt), dann `want_config_id`.

## ToRadio (Panel → Gerät)

| Feld | Nr. | Typ | Verwendung |
|---|---|---|---|
| packet | 1 | MeshPacket | Textnachricht |
| want_config_id | 3 | uint32 | Zufallszahl – Gerät schickt eigene Daten, Kanäle, Geräteliste, dann config_complete_id |
| heartbeat | 7 | Heartbeat (leer) | alle 5 min, hält die Verbindung |

MeshPacket: `to` 2 (fixed32, 0xFFFFFFFF = alle), `channel` 3 (Index 0–7), `decoded` 4 (Data), `id` 6 (fixed32,
zufällig), `hop_limit` 9 (= 3), `want_ack` 10 (nur bei Nachricht an ein Gerät). `from` bleibt leer, das Gerät setzt
seine eigene Nummer.
Data: `portnum` 1 (TEXT_MESSAGE_APP = 1), `payload` 2 (UTF-8, hier max. 200 Byte).

## FromRadio (Gerät → Panel)

| Feld | Nr. | Inhalt |
|---|---|---|
| packet | 2 | empfangenes MeshPacket (Text: portnum 1) |
| my_info | 3 | MyNodeInfo, Feld 1 = eigene Nummer |
| node_info | 4 | NodeInfo: num 1, user 2 (User: long_name 2, short_name 3) |
| config_complete_id | 7 | Ende der Konfiguration → verbunden |
| rebooted | 8 | Gerät neu gestartet → Konfiguration neu anfordern |

Geräte-Kennung als Text: `!` + 8 Hex-Ziffern der Nummer (wie in der App).

## Positionen (ab 0.2.48)

Position (mesh.proto): `latitude_i` 1 / `longitude_i` 2 (sfixed32, 1e-7 Grad; 0/0 = keine), `altitude` 3 (int32, m),
`time` 4 (fixed32, Unix), `ground_speed` 15 (km/h), `ground_track` 16 (Firmware schreibt 1e-5 Grad, die .proto sagt
1/100 Grad – Werte > 36000 werden als 1e-5 gelesen), `sats_in_view` 19.
Quellen: `node_info.position` (Feld 3 von NodeInfo, beim Verbinden) und Pakete mit `portnum` 3 (POSITION_APP),
payload = Position.

Eigene Position auffrischen (GPS-Quelle „Meshtastic“): alle 30 s ein MeshPacket an die **eigene** Knotennummer,
Data `portnum` 3, `want_response` 3 = 1, ohne payload. Pakete an die eigene Nummer verlässt das Gerät nicht (keine
Funkzeit); die Antwort kommt als POSITION_APP zurück. Ungetestet – ob jede Firmware-Version antwortet, ist offen; die
regelmäßigen Positionsmeldungen des Geräts kommen in jedem Fall an.

## Schutz der Funkzeit

Gleiche Nachricht an dasselbe Ziel höchstens 1× pro Minute, höchstens 30 pro Stunde, 3 s Abstand, Warteschlange 8.
