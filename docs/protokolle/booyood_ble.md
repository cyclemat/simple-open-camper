# Booyood Dieselheizung – Bluetooth-Protokoll

> Umsetzung im Panel: `src/bms.cpp` (Dieselheizung, Variante 3 = V2.1: `v21_*`, `heater_poll_v21`). Die erwähnte
> Python-Referenz `booyood_ble.py` liegt nicht im Repo; die Beispielrahmen aus 4.5 wurden gegen den Rahmenbau geprüft.

Reverse Engineering der App **Booyood** (`com.booyood.www.airHeaterByBLE`, Version 2.2.020).
Die App ist eine uni-app. Die Protokolllogik steht im Klartext im JavaScript-Bundle
(`common/bluetooth/useBluetooth.js`, `parseBluetoothData.js`, `version/2.1/encrypt.js`,
`sendCommand.js`, `parseData.js`).

> **Stand:** Alles hier stammt aus dem App-Code. Die Beispielrahmen sind mit den
> Original-JavaScript-Funktionen der App erzeugt und mit `booyood_ble.py` gegengeprüft.
> An echter Hardware ist das noch **nicht** getestet.

---

## 1. Bluetooth-Grunddaten

| Was | Wert |
|---|---|
| Service | `0000FFE0-0000-1000-8000-00805F9B34FB` |
| Notify + Write | `0000FFE1-0000-1000-8000-00805F9B34FB` (dieselbe Characteristic) |
| MTU | 247 |
| Firmware-Upload (YMODEM) | Service `FFF0`, Notify `FFF1`, Write `FFF2` |
| OTA | Service `FEE0`, Notify/Write `FEE1` |
| Gerätenamen | `BYD-…`, `BYD-MD-…`, `BAC-…` |
| Namen im OTA-Modus | `BYDOTA-…`, `BACOTA-…` |
| Standard-Bluetooth-Passwort | `1234` |

Die App hat zusätzlich einen 4G/Cloud-Kanal („Cellular“). Dieses Dokument beschreibt nur den lokalen Bluetooth-Weg.

---

## 2. Drei Protokollversionen

Die App verbindet sich, schaltet Notify auf `FFE1` ein und schickt einen Lese-Befehl
im alten Format (Passwort 1234, Befehl 1):

```
AA 55 0C 22 01 00 00 2F
```

An der **ersten Antwort** erkennt sie die Version:

| Antwort beginnt mit | Version | Befehle | Antworten |
|---|---|---|---|
| `AA 55` oder `AA 66` (Klartext) | **V1** | Format „AA 55“, unverschlüsselt | Klartext, Little Endian |
| unlesbar, nach XOR mit `"password"` dann `AA 55` / `AA 66` | **V2.0** | Format „AA 55“, unverschlüsselt | XOR mit `"password"`, Big Endian |
| `AA 77 <ver>` | **V2.1** | neues Format „FE AA“, doppelt XOR-verschlüsselt | dito |

Bei V2.1 mit `ver = 10` stehen in Byte 3–4 der Antwort zusätzlich ein Gerätetyp
(Little Endian). Danach meldet sich die App mit dem Passwort an (siehe 4.3).

---

## 3. V1 und V2.0 – Protokoll „AA 55“

### 3.1 Befehl (8 Byte, immer unverschlüsselt)

```
AA 55 | PW/100 | PW%100 | CMD | DATA_lo | DATA_hi | CHK
CHK = (Byte2 + Byte3 + Byte4 + Byte5 + Byte6) & 0xFF
```

Passwort 1234 ergibt also `0C 22`.

| CMD | Bedeutung | DATA |
|---|---|---|
| 1 | Status lesen (wird auch zyklisch gepollt) | 0 |
| 2 | Modus setzen | 1 Stufe, 2 Temperatur, 3 Lüftung |
| 3 | Ein / Aus | 1 = Ein, 0 = Aus |
| 4 | Stufe oder Solltemperatur setzen | Stufe 1–10 bzw. °C |
| 5 | Modusdaten setzen | |
| 6 | Diesel vorpumpen | |
| 10 | Uhrzeit setzen | |
| 11 | Auto-Startzeit | |
| 12 | Auto-Laufzeit | |
| 13 | Auto-Schalter | |
| 14 | Sprache | |
| 15 | Temperatureinheit | |
| 16 | Tankgröße | |
| 17 | Pumpentyp | |
| 18 | Auto Start/Stopp | |
| 19 | Höheneinheit | |
| 20 | Temperatur-Offset | |
| 21 | Hintergrundbeleuchtung | |
| 22 | Stufenkompensation | |
| 23 | OTA-Modus starten | |

**Beispiele (Passwort 1234):**

| Aktion | Rahmen |
|---|---|
| Status lesen | `AA550C220100002F` |
| Ein | `AA550C2203010032` |
| Aus | `AA550C2203000031` |
| Stufe 5 | `AA550C2204050037` |

### 3.2 Entschlüsselung der V2.0-Antworten

Jedes Byte wird mit dem Schlüssel `"password"` (ASCII, 8 Byte) verknüpft, blockweise wiederholt:

```
klar[i] = roh[i] XOR "password"[i % 8]
```

### 3.3 Statusrahmen V1 (Klartext, Little Endian)

| Byte | Inhalt |
|---|---|
| 0–1 | `AA 55` oder `AA 66` |
| 2 | Befehls-Echo |
| 3 | Ein/Aus-Rohwert |
| 4 | Fehlercode (bei `AA 55`) |
| 5 | Betriebsphase |
| 6–7 | Höhe (LE) |
| 8 | Modus (nur wenn Byte 3 ≠ 0) |
| 9 | Modus 1: Stufe / Modus 2: Solltemperatur |
| 10 | Stufe − 1 (bei Modus 0, 2, 3) |
| 11–12 | Spannung (LE) ÷ 10 |
| 13–14 | Gehäusetemperatur (LE, signed) |
| 15–16 | Raumtemperatur (LE, signed, ganze Grad) |
| 17 | Fehlercode (bei `AA 66`) |

### 3.4 Statusrahmen V2.0 (nach dem Entschlüsseln, Big Endian)

| Byte | Inhalt |
|---|---|
| 0–1 | `AA 55` oder `AA 66` |
| 2 | Befehls-Echo |
| 3 | Zustand: 0 aus, 1 ein, 2 Fehler, 3 Standby |
| 4 | Fehlercode (bei `AA 55`) |
| 5 | Betriebsphase: 1 Selbsttest, 2 Zündung, 3 Heizen, 4 Abkühlen |
| 6–7 | Höhe (BE) ÷ 10 |
| 8 | Modus (nur wenn Byte 3 ≠ 0) |
| 9 | Solltemperatur (8–36 °C bzw. 40–99 °F) |
| 10 | Stufe 1–10 |
| 11–12 | Spannung (BE) ÷ 10 |
| 13–14 | Gehäusetemperatur (BE, signed) |
| 15 | Stufenkompensation (gültig, wenn oberes Nibble = `F`) |
| 17 | `0xF0` → Stufenbereich nur 1–4 |
| 19–20 | Startzeit |
| 21–22 | Auto-Zeit |
| 23–24 | Laufzeit |
| 25 | Auto aktiv |
| 26 | Sprache (unteres Nibble: 0 EN, 1 ZH, 2 RU, 3 aus, 4 DE) |
| 27 | Temperatureinheit (unteres Nibble: 0 °C, 1 °F, `F` = °C) |
| 28 | Tankvolumen (`FF` = nicht vorhanden) |
| 29 | Pumpentyp (`FF` = nicht vorhanden; 20/21 = 433-MHz-Fernbedienung aus/ein) |
| 30 | Höheneinheit (unteres Nibble) |
| 31 | Auto |
| 32–33 | Raumtemperatur (BE, signed) ÷ 10 |
| 34 | Temperatur-Offset (int8) |
| 35 | Fehler (bei `AA 66`): Bit 0–5 Code, Bit 6–7 Typ (0 = XMZ, 1 = JW) |
| 36 | Hintergrundbeleuchtung |
| 37 | 1 = CO-Sensor vorhanden |
| 38–39 | CO in ppm (BE) |
| 40–43 | Teilenummer (LE32, als Hex angezeigt) |
| 44 | Mainboard-Version (3/4 → zusätzlich Lüftung, 5 → Lüftung + Plus, 6 → Stufen 1–5, Fehlercode roh) |
| 45 | Software-Version des Bedienteils |

**Sonderfall:** Fehlercode 50 bei `AA 55` (bzw. Code 2 / Typ XMZ bei `AA 66`) ist kein
echter Fehler. Die App zeigt dann nur „Ein“ oder „Aus“ an.

---

## 4. V2.1 – Protokoll „FE AA“

### 4.1 Rahmenaufbau (Klartext)

```
FE AA | VER | 00 | LEN_lo LEN_hi | CMD1 | CMD2 | [DEVTYPE_lo DEVTYPE_hi] | DATEN … | CHK
```

| Feld | Inhalt |
|---|---|
| `VER` | Version aus der `AA 77`-Antwort (Heizung meist 0, Klimaanlage 10) |
| Byte 3 | Paketnummer, immer 0 |
| `LEN` | Gesamtlänge des Rahmens inkl. Prüfsumme (LE16) |
| `DEVTYPE` | nur wenn die Antwort einen Gerätetyp ≠ 0 geliefert hat; alle Daten verschieben sich dann um 2 Byte |
| `CHK` | Summe **aller** vorherigen Bytes & 0xFF |
| Antworten | `CMD1` mit gesetztem Bit 7 (`00`→`80`, `01`→`81`, `06`→`86` …) |

### 4.2 Verschlüsselung (gilt in beide Richtungen)

Zwei XOR-Durchgänge über den ganzen Rahmen, jeweils mit zyklisch wiederholtem Schlüssel:

1. Schlüssel 1: `"passwordA2409PW"` (ASCII, 15 Byte)
2. Schlüssel 2: die **MAC-Adresse der Heizung**, groß geschrieben, ohne Doppelpunkte, als ASCII
   (z. B. `A1:B2:C3:D4:E5:F6` → `"A1B2C3D4E5F6"`)

```
out[i] = in[i] XOR K1[i % 15]
out[i] = out[i] XOR K2[i % 12]
```

Entschlüsseln funktioniert identisch, weil XOR sich selbst aufhebt.

### 4.3 Befehle

| CMD1 CMD2 | Funktion | Daten |
|---|---|---|
| `06 00` | Anmelden | `PW%100`, `PW/100`. Antwort `86 00`, Byte 8 = 1 → Passwort richtig |
| `00 00` | Status lesen | – |
| `00 03` | Geräteinfos lesen | – |
| `01 01` | **Ein**, oder im Betrieb Modus/Stufe/Temperatur ändern | Modus, Parameter, Restlaufzeit (LE16, Minuten; `FFFF` = unbegrenzt) |
| `01 00` | **Aus** | ohne Daten, oder dieselben 4 Byte als Startparameter für den nächsten Start |
| `02 00` | Timer lesen | |
| `02 02` | Timer schreiben | |
| `03 00` | Einstellungen lesen | |
| `03 01` | Einstellungen schreiben | 13 Byte: Höheneinheit, Temp-Einheit, Uhrzeit (LE16), Temp-Offset, Sprache, Tankvolumen, Pumpenmodell, Beleuchtung, Einschalt- und Ausschalt-Temperaturdifferenz, WLAN, i-Stop. **Zeitsync:** Uhrzeit = Minuten seit 0 Uhr + `0x8000`, dann stehen in den Feldern Temp-Offset/Sprache/Tankvolumen/Pumpenmodell stattdessen Jahr, Monat, Tag und Wochentag. Ohne Zeitsync ist die Uhrzeit 0 |
| `E0 xx` / `F0–F2 xx` / `04 xx` | OTA / WLAN-Konfiguration | |

Wenn die Heizung aus ist und man in der App den Modus wechselt, schickt die App `01 00`
mit den neuen Parametern. Damit werden nur die Startwerte gespeichert, die Heizung bleibt aus.

### 4.4 Modi und Parameter

| Modus | Name in der App | Parameter |
|---|---|---|
| 1 | Stufe | Stufe 1–10 |
| 2 | Temperatur / Thermostat | Solltemperatur (8–36 °C, Standard 24) |
| 3 | Lüftung | Stufe |
| 4 | Plus (Starkheizen) | Stufe |
| 5 | Einmal | Temperatur |
| 6 | Konstanttemperatur | Temperatur |

Bei den Modi 1, 3 und 4 ist der Parameter die Stufe, sonst die Temperatur. Welche Modi
eine Heizung kann, hängt vom Mainboard ab (`mainboard_type` im Status, bzw. eine Bitmaske
in den Geräteinfos: Bit 0 Stufe, Bit 1 Temperatur, Bit 2 Lüftung, Bit 3 Plus).

### 4.5 Beispiele (MAC `A1:B2:C3:D4:E5:F6`, Version 0, kein Gerätetyp)

| Aktion | Klartext | Verschlüsselt (wird so gesendet) |
|---|---|---|
| Status lesen | `FEAA000009000000B1` | `CFFA31413D5C3650B5` |
| Anmelden, PW 1234 | `FEAA00000B000600220CE7` | `CFFA31413F5C3050260B95` |
| Ein, Stufe 5, unbegrenzt | `FEAA00000D0001010105FFFFBB` | `CFFA3141395C375105028DF9C3` |
| Ein, 22 °C, unbegrenzt | `FEAA00000D0001010216FFFFCD` | `CFFA3141395C375106118DF9B5` |
| Lüftung Stufe 3, 120 min | `FEAA00000D0001010303780035` | `CFFA3141395C375107040A064D` |
| Aus | `FEAA000009000100B2` | `CFFA31413D5C3750B6` |
| Aus + Startwerte Stufe 5 | `FEAA00000D0001000105FFFFBA` | `CFFA3141395C375005028DF9C2` |

### 4.6 Statusrahmen (Antwort `80 00`, Klartext, Little Endian)

| Byte | Name | Inhalt |
|---|---|---|
| 2 | protocol_version | |
| 8 | mainboard_type | bestimmt die verfügbaren Modi (0: Stufe+Temp, 1: alle vier, 10: ohne Lüftung, 11: ohne Plus …) |
| 9 | mesh_sub_devices_num | |
| 10 | run_state | siehe 4.7 |
| 11 | run_mode | Modus (siehe 4.4) |
| 12 | run_param | Stufe oder Solltemperatur |
| 13 | now_gear | aktuelle Stufe |
| 14 | run_step | Phase bei run_state 2: 1 Selbsttest, 2 Zündung, 3 Heizen, 4 Abkühlen |
| 15 | fault_display | Bit 0–5 Fehlercode, Bit 6–7 Typ (XMZ / TY / DD1 / DD2) |
| 16 | fault_code | ≥ 128: Fehler aktiv (128 XMZ, 129 TY, 130 JW) |
| 17 | temp_unit | 0 °C / 1 °F (unteres Nibble) |
| 18–19 | detect_temp | gemessene Temperatur am Fühler (int16) |
| 20 | altitude_unit | 0 m / 1 ft |
| 21–22 | altitude | Höhe |
| 23–24 | voltage | ÷ 10 = Volt |
| 25–26 | skin_temp | Gehäusetemperatur (int16) ÷ 10 |
| 27–28 | co | ÷ 10 |
| 29 | pwr_onoff | |
| 30–31 | hardware_version | |
| 32–33 | software_version | |
| 34 | temp_comp | Temperatur-Offset (int8) |
| 35 | broadcast_language | `FF` = Funktion nicht vorhanden |
| 36 | oil_volume | |
| 37 | pump_model | |
| 38 | back_light | |
| 39 | startup_temp_difference | |
| 40 | shutdown_temp_difference | |
| 41 | wifi | |
| 42 | i_stop | |
| 43 | heater_mode | |
| 44–45 | remain_run_time | Restlaufzeit in Minuten |

### 4.7 Zustände (`run_state`)

| Wert | Bedeutung |
|---|---|
| 0 | Aus (wartet) |
| 1 | Aus (schaltet ab) |
| 2 | Ein (Phase in `run_step`) |
| 3 | Abkühlen |
| 4 | Pumpen |
| 5 | Standby |
| 6 | Fehler |

Die App wertet 2, 5 und 6 als „eingeschaltet“. Im Modus 3 (Lüftung) zeigt sie statt der Phase „Lüftung“ an.

---

## 5. Ablauf für eine eigene Steuerung (z. B. ESP32)

1. Nach Namen `BYD-` / `BAC-` scannen und verbinden.
2. Notify auf `FFE1` einschalten.
3. `AA550C220100002F` schreiben und die erste Antwort auswerten (Abschnitt 2).
4. **V1 / V2.0:** Befehle im Format „AA 55“ senden und den Status regelmäßig mit CMD 1 abfragen.
5. **V2.1:** MAC als zweiten Schlüssel nehmen, mit `06 00` anmelden, Status mit `00 00` pollen, Ein/Aus mit `01 01` / `01 00`.

---

## 6. Hinweise

- Die „Verschlüsselung“ besteht nur aus festen XOR-Schlüsseln plus der MAC-Adresse. Wer in Bluetooth-Reichweite ist und das Passwort kennt (Standard 1234), kann die Heizung schalten. **Ändere das Standard-Passwort.**
- Fehlertexte holt die App vom Server. Lokal gibt es nur die Codes und Fehlertypen.
- Die Python-Referenz `booyood_ble.py` baut und zerlegt alle Rahmen dieses Dokuments.
