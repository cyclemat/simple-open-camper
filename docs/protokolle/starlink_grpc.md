# Starlink-Schüssel lokal (gRPC)

Stand 0.2.28, **Beta – an keiner Schüssel getestet**. Umsetzung: `src/starlink.cpp`.

Quelle der Feldnummern: [ewilken/starlink-rs](https://github.com/ewilken/starlink-rs) (MIT/Apache-2.0, nachgebaute
.proto); Abgleich mit neueren Nummern aus öffentlichen Proto-Sammlungen. Eigene, schlanke Umsetzung.

## Verbindung

- `192.168.100.1:9200`, gRPC über **HTTP/2 ohne TLS** (h2c mit Vorwissen), keine Anmeldung.
- Methode `/SpaceX.API.Device.Device/Handle`, `content-type: application/grpc`, `te: trailers`.
- Das Panel spricht nur das Nötigste von HTTP/2: Vorspann, SETTINGS (und bestätigt die der Schüssel), ein HEADERS-
  Rahmen (HPACK ohne Tabelle/Huffman), ein DATA-Rahmen, PING-Antwort; Antwort aus DATA bis zum Trailer.
- gRPC-Nachricht: 1 Byte 0 (nicht komprimiert), 4 Byte Länge BE, Protobuf.

## Anfragen

| Zweck | Protobuf |
|---|---|
| Status | `get_status` = 1004, leer → `E2 3E 00` |
| Verstauen | `dish_stow` = 2002, leer → `92 7D 00` |
| Ausfahren | `dish_stow` = 2002 { `unstow` = 1: true } → `92 7D 02 08 01` |

## Antwort `dish_get_status` = 2004

| Feld | Nr. | Typ |
|---|---|---|
| device_info { software_version } | 1 { 3 } | Text |
| device_state { uptime_s } | 2 { 1 } | Zahl |
| pop_ping_drop_rate | 1003 | float (0–1) |
| obstruction_stats { fraction_obstructed, currently_obstructed } | 1004 { 1, 5 } | float, bool |
| alerts { motors_stuck 1, thermal_shutdown 2, thermal_throttle 3, unexpected_location 4, mast_not_near_vertical 5, slow_ethernet_speeds 6 } | 1005 | bool |
| downlink / uplink throughput bps | 1007 / 1008 | float |
| pop_ping_latency_ms | 1009 | float |
| stow_requested | 1010 | bool |
| boresight_azimuth_deg / elevation_deg | 1011 / 1012 | float |
| outage { cause } | 1014 { 1 } | Enum: 1 startet, 2 verstaut, 3 Hitzeabschaltung, 4 kein Zeitplan, 5 keine Satelliten, 6 Hindernis, 7 kein Empfang, 8 keine Pings, 9 Motor, 10 Kabeltest, 11 Ruhe, 13 sucht, 14 Funk gesperrt |
| gps_stats { gps_valid, gps_sats } | 1015 { 1, 2 } | bool, Zahl |
| eth_speed_mbps | 1016 | Zahl |
| is_snr_above_noise_floor | 1018 | bool |

Ältere Firmware kennt 1011–1018 evtl. nicht – dann bleiben diese Werte leer.
