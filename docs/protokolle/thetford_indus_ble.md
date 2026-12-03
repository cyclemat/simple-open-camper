# Thetford-App 1.12.0 – Bluetooth-Geräte & Protokoll

> **Quelle:** `Thetford_1_12_0_APKPure.xapk` – Paket `nl.thetford`, Version 1.12.0 (versionCode 22), minSdk 26 / targetSdk 36. Der App-Code selbst liegt im Namensraum `nl.esites.thetford`.
> **Methode:** statische Analyse von DEX-Bytecode und Ressourcen (eigener Disassembler, kein Live-Mitschnitt). Alles unten stammt direkt aus dem Code oder den App-Texten. Stellen, an denen ich etwas ableite, sind mit *(abgeleitet)* oder *(vermutlich)* markiert.

---

## Kurzfassung

- **Die App unterstützt genau ein Bluetooth-Gerät: das Thetford iNDUS Sanitärsystem.** Andere Thetford-Produkte (Kühlschränke, Kassettentoiletten usw.) kommen im Code nicht vor. Es gibt nur ein einziges BLE-Profil.
- iNDUS besteht aus mehreren Modulen (Toilette, Tank, Dosierung, optional Frischwasser). Die App spricht alle über **ein** BLE-Modul an.
- **Transport:** Bluetooth Low Energy mit einem proprietären, UART-artigen Service `a6b80001-ac25-4f3c-aaf5-9121ab9c5d18`. Die App schreibt auf `…0002` und empfängt Notifications auf `…0003`.
- **Protokoll:** Klartext-ASCII-Frames, z. B. `[33,1,5]` = „lies Grauwasser-Füllstand“. Antworten kommen im selben Format. Es gibt keine Checksumme, keine Verschlüsselung und keine Authentifizierung auf Anwendungsebene.
- **Kopplung:** Die App startet kein Bonding. Zum Einrichten hält man beide Spültasten mindestens 5 s gedrückt, bis die blaue LED blinkt, und scannt dann.

---

## 1. Unterstützte Geräte

### 1.1 Gerät

| Gerät | Erkennung beim Scan | Hinweis |
|---|---|---|
| **Thetford iNDUS** (Sanitärsystem: Toilette mit Mazerator, Grau-/Schwarzwassertank, automatische Dosierung) | Advertising enthält die Service-UUID `a6b80001-ac25-4f3c-aaf5-9121ab9c5d18` | Es gibt **keinen** Namensfilter. Das **erste** gefundene Gerät mit dieser UUID wird verbunden. |

Scan-Einstellungen der App: Modus `LOW_LATENCY`, Report-Delay 1000 ms, Scan-Dauer 30 s, kein Hardware-Batching. Die MAC-Adresse wird gespeichert, danach verbindet sich die App direkt per MAC.

### 1.2 iNDUS-Module (Unterbaugruppen)

Die Module sind keine eigenen BLE-Geräte. Sie hängen intern am iNDUS, und die App erreicht sie über das BLE-Modul. Jedes Modul hat in Base 1 eigene Einträge für Software, Hardware und Seriennummer, und jedes lässt sich per Firmware-Update aktualisieren.

| Kürzel | Name in der App (de) | Funktion | Versions-Items (Base 1) | „vorhanden“-Flag |
|---|---|---|---|---|
| **TLTU** | iNDUS Toilette | Toilette / Bedienteil (Spültasten, Schüsselventil, Mazerator, Spülpumpe) | 1 SW, 2 HW, 3 SN | – (immer da) |
| **TNKU** | iNDUS Tank | Tankmodul (Grau-/Schwarzwasser-Füllstand, Ventile, Pumpen) | 4 SW, 5 HW, 6 SN | Base 3 / Item 0 `TNKU_PRESENT` |
| **CRTU** | iNDUS Dosierung | Dosiermodul mit 3 Kartuschen („ABC“) für Spül-, Grau- und Schwarzwasser | 7 SW, 8 HW, 9 SN | Base 3 / Item 1 `CRTU_PRESENT` |
| **FWLU** | iNDUS Wandler | Frischwasser-Füllstandsmodul (neuer, Item-Nummern ab 76) | 17 SW, 18 HW, 19 SN | Base 3 / Item 76 `FWLU_PRESENT` |
| **BTLE** | Bluetooth | das BLE-Modul selbst | 16 SW | – |

Laut Fehlertexten gibt es außerdem ein **Entleerungsmodul** („discharge module“, Fehler 7010100). Es hat im Protokoll keine eigenen Versions-Items.

Die Kartuschen liefern zusätzlich Seriennummer und Marke als Strings (Base 1, Items 10–15), dazu Füllstand, Serie, Typ, Nummer und Dosen (Base 3, Items 41–61).

---

## 2. BLE-Ebene (GATT)

| UUID | Rolle | Verwendung durch die App |
|---|---|---|
| `a6b80001-ac25-4f3c-aaf5-9121ab9c5d18` | Primary Service | Scan-Filter und Pflicht-Service (`isRequiredServiceSupported`) |
| `a6b80002-ac25-4f3c-aaf5-9121ab9c5d18` | **RX** (App → iNDUS) | Write. Hier gehen alle Kommandos hin (App-Feld `rxCharacteristic`) |
| `a6b80003-ac25-4f3c-aaf5-9121ab9c5d18` | **TX** (iNDUS → App) | Notify. Die App aktiviert den CCCD `0x2902` (App-Feld `txCharacteristic`) |

Ablauf beim Verbinden (Nordic Android-BLE-Library):

1. `connect(device)`. Kein `createBond()`, die App fordert also selbst keine Kopplung an.
2. Notification-Callback auf TX setzen, mit einem eigenen **Merger**.
3. **MTU 256** anfordern.
4. Notifications auf TX einschalten.

**Fragmentierung beim Senden:** Ein Frame wird in Stücke von (MTU − 3) Byte geteilt, bei MTU 256 also 253 Byte.

**Zusammensetzen beim Empfang:** Die App hängt Notification-Pakete aneinander, bis ein Paket **mit `]` endet**. Danach teilt sie den Text vor jedem `[` (Regex `(?=\[)`), denn eine Notification kann mehrere Frames enthalten.

**Taktung:** Die App hat eine Warteschlange und schickt ein Kommando nach dem anderen. Das nächste geht raus, sobald der Write bestätigt ist, nicht erst nach der Antwort.

**Verbindungspriorität:** Während des Firmware-Uploads setzt die App `HIGH`, sonst `BALANCED`.

**Kopplung/Einrichtung** (App-Text): „Halten Sie beide Spültasten gleichzeitig mindestens 5 Sekunden lang gedrückt, bis die blaue LED blinkt. Anschließend drücken Sie die Verbindungstaste.“ Vermutlich öffnet das ein Zeitfenster, in dem iNDUS advertised oder neue Verbindungen annimmt *(abgeleitet)*.

---

## 3. Anwendungsprotokoll (ASCII)

Alle Frames sind UTF-8/ASCII-Text. Zahlen stehen dezimal, ohne Leerzeichen und ohne Checksumme.

### 3.1 Request-Frame

```
[<B><A>,<N>,<arg1>,<arg2>,...]
```

| Feld | Bedeutung |
|---|---|
| `B` | **Base** = Parametergruppe, eine Ziffer 1–8 (siehe 3.3) |
| `A` | **Action**, eine Ziffer (siehe 3.2) |
| `N` | In der App heißt das Feld „count“. Es ist die Anzahl der folgenden Argumente: GET = 1, SET = 2, COUNT = 0 *(abgeleitet aus allen Operation-Klassen)* |
| `arg…` | GET: `item`. SET: `item,value`. COUNT: nichts |

`B` und `A` stehen direkt hintereinander: `33` heißt Base 3, Action 3 (GET).

### 3.2 Actions

| Nr. | Name | Richtung | genutzt? |
|---:|---|---|---|
| 0 | ALL | – | nur intern (Sammel-GET) |
| 1 | COUNT_REQUEST | App → iNDUS | ja (Sync) |
| 2 | COUNT_RESPONSE | iNDUS → App | ja |
| 3 | GET | App → iNDUS | ja |
| 4 | SET | App → iNDUS | ja |
| 5 | RESPONSE | iNDUS → App | ja (erwartet) |
| 6 | GET_ALL_META_DATA | App → iNDUS | definiert, nicht genutzt |
| 7 | GET_META_DATA | App → iNDUS | Klasse vorhanden, nicht genutzt |
| 8 | RESPONSE_META_DATA | iNDUS → App | definiert, nicht genutzt |
| 9 | UNKNOWN | – | intern für Firmware-Frames |

### 3.3 Bases (Parametergruppen)

| Base | Enum in der App | Inhalt | Werttyp |
|---:|---|---|---|
| 1 | `SystemInfoGet` | Gerätename, SW/HW-Versionen, Seriennummern, Kartuschenmarken | **String** |
| 2 | `IndusParaGet` | Uhrzeit/Zeitzone, Low-Level-Parameter für Motoren/Ventile/Pumpen (PWM, Ströme, Timeouts), Kalibrierung, Dosiervolumina | Integer |
| 3 | `IndusInfoGet` | Live-Status: Füllstände, Ventile/Pumpen (enabled/error/position), Kartuschen, Spannung, Temperatur, Beschleunigung, Fehlercodes | Integer |
| 4 | `AppParaGet` | System-/Benutzereinstellungen: Tankvolumen, Schwellen, Spül-/Mischzeiten, Nachtruhe, Eco-Modus | Integer |
| 5 | `ProcessInfoGet` | Prozesszustände (je SUBSTATE / ERROR / RUNS): Spülen, Nachspülen, Mischen, Entleeren, Einlagern, Umpumpen, SW-Update … | Integer |
| 6 | `SwUploadInfo` | Firmware: zuletzt empfangener Block | Integer |
| 7 | `SwUpdateCsmParaGet` | Firmware: Imagegröße, Puffergröße, Puffer leeren, Upload fertig | Integer |
| 8 | `ControlRequestGet` | **Aktionen auslösen** (große Spülung, Umpumpen, SW-Update) | Integer |

### 3.4 Antworten (iNDUS → App)

So zerlegt die App eine Antwort: äußere `[ ]` entfernen, an `,` splitten, Feld 0 muss **genau 2 Zeichen** haben und darf nicht `"0"` sein. Erste Ziffer = Base, letzte Ziffer = Action.

| Typ | Format | Bemerkung |
|---|---|---|
| Zahlenwert | `[<B>5,<N>,<item>,<value>,<error>]` | wird zu `ValueItem(base, action, item, value, error)` |
| String (nur Base 1) | `[15,<N>,<item>,"<name>","<value>"]` | Anführungszeichen werden entfernt. **Kommas im Wert sind nicht möglich**, weil an `,` gesplittet wird |
| Count | `[<B>2,<N>,<anzahl>]` | Anzahl der Items in Base B (die App liest Feld 3) |
| ungültig | Feld 0 = `0` oder nicht 2-stellig | „received invalid response …, dropping“ |

- **Auch SET wird beantwortet.** Beim Firmware-Update prüft die App, dass die Antwort auf `[74,2,7,1]` den Wert 1 zurückgibt.
- **`error`-Feld:** Vermutlich ein Code aus dem Enum `ValueListError` (0 NO_ERROR, 1 UNKNOWN_ERROR, 2 NOT_AVAILABLE, 3 NOT_WRITEABLE, 4 OUT_OF_BOUND, 5 INCREMENT_MISMATCH). Das Enum steht im Code, die App wertet es aber nirgends aus *(vermutlich)*.
- Ob iNDUS auch **unaufgefordert** Frames schickt, sieht man im Code nicht. Die App fragt zyklisch ab und behandelt jede Notification gleich.

### 3.5 Beispiele

| Zweck | Frame |
|---|---|
| Anzahl Items in Base 3 abfragen | `[31,0]` |
| Toiletten-Firmware lesen (Base 1, Item 1) | `[13,1,1]` → Antwort z. B. `[15,3,1,"…","…"]` |
| Grauwasser-Füllstand lesen (Base 3, Item 5) | `[33,1,5]` → Antwort z. B. `[35,3,5,42,0]` |
| Schwarzwasser-Füllstand lesen | `[33,1,7]` |
| Frischwasser-Füllstand lesen (mit FWLU) | `[33,1,78]` |
| Aktuellen Fehlercode lesen | `[33,1,65]` |
| Uhrzeit setzen (Unix-Sekunden) | `[24,2,0,1796256000]` |
| Pulsspülung einschalten | `[44,2,30,3]` |
| Große Spülung auslösen | `[84,2,6,1]` |
| Mehrere GETs in **einem** Write (so macht es der Sync, max. 5) | `[33,1,5][33,1,7][33,1,78]` |

### 3.6 Firmware-Datenframe (geschweifte Klammern)

Nur für den Firmware-Upload gibt es ein zweites Frameformat:

```
{70,<L>,<bbbb>,<nnnn>,<cccc>,<hexdaten>}
```

| Feld | Inhalt |
|---|---|
| `70` | feste Kennung (`HexOperation.COMMAND = "70"`) |
| `L` | Länge (dezimal) des Strings `<bbbb>,<nnnn>,<cccc>,<hexdaten>` |
| `bbbb` | Blocknummer, **hex**, 4-stellig mit Nullen aufgefüllt (die letzten 4 Stellen) |
| `nnnn` | Anzahl Datenbytes im Block, **dezimal**, 4-stellig mit Nullen aufgefüllt |
| `cccc` | **CRC-16/XMODEM** über die Rohbytes (Polynom 0x1021, Startwert 0x0000, nicht reflektiert), hex, 4-stellig |
| `hexdaten` | Blockdaten als Hex-String (Kleinbuchstaben) |

---

## 4. Abläufe in der App

### 4.1 Beim Verbinden (Standardeinstellungen)

```
[33,1,1]            GET  CRTU_PRESENT        (Dosiermodul vorhanden?)
[43,1,70]           GET  ECO_MODE_ENABLED
[24,2,0,<epoch>]    SET  UTC_EPOCH_TIME      (Unix-Sekunden)
[24,2,1,<std>]      SET  TIMEZONE            (UTC-Offset in ganzen Stunden, inkl. aktueller Sommerzeit)
[24,2,2,0]          SET  AUTO_DAYLIGHT_SAVING = 0
```

### 4.2 Daten-Sync

1. Nach 2 s Pause fragt die App die Item-Anzahl aller Bases ab: `[11,0] [21,0] [31,0] [41,0] [51,0]`.
2. Für die gewählten Bases holt sie dann **alle Items 0 … n−1** per GET, jeweils 5 Frames in einem Write.
   - „Sync All“: Base 1, 5, 3
   - „Daily“: Base 1, 5
   - „InfoGet“: Base 3
3. Timeout: 30 s.

### 4.3 Hintergrund-Prüfung

Ein WorkManager-Job läuft **alle 15 min** (Flex 10 min). Er verbindet sich, liest `[33,1,65]` (`ERROR_WARNING_1`) und schickt bei einem neuen Code eine Push-Nachricht.

### 4.4 Reinigung und Einlagerung

Die Buttons „Reinigung“ und „Einlagerung“ lösen **dieselbe** BLE-Sequenz aus (`CleaningManager.startCleanProcess`):

```
[84,2,6,1]                 SET FLUSHING_LARGE_REQUEST = 1   (große Spülung)
loop alle 5 s:
  [53,1,51]                GET PUMPOVER_SUBSTATE
  wenn 0 → [84,2,13,1]     SET PUMPOVER_REQUEST = 1   (höchstens 3 Mal)
  [33,1,7]                 GET BLACK_WATER_LEVEL → Abbruch bei ≥ 80 %
```

### 4.5 Firmware-Update (pro Modul TLTU / TNKU / CRTU / BTLE / FWLU)

1. Die Firmware wird vom Thetford-Backend (`thetford.ulma.app`) heruntergeladen.
2. Aktuelle Version des Moduls lesen, z. B. `[13,1,1]` für TLTU.
3. `[73,1,5]` → `SW_UPLOAD_BUFFER_SIZE` = **Blockgröße**.
4. `[74,2,0,<dateigröße>]` → `IMAGE_SIZE`.
5. `[74,2,6,1]` → `SW_UPLOAD_BUFFER_CLEAR`.
6. Verbindungspriorität HIGH, dann die Blöcke als `{70,…}`-Frames senden (Blockgröße aus Schritt 3).
7. In Abständen und am Ende `[63,1,2]` → `UPLOAD_REVISION` = letzter empfangener Block. Weicht er ab, setzt die App die Übertragung ab diesem Block neu auf.
8. `[74,2,7,1]` → `SW_UPLOAD_COMPLETE`. Die Antwort muss den Wert 1 liefern.
9. `[84,2,9,1]` → `SWUPDATE_REQUEST`.
10. `[53,1,36]` (`SWUPDATE_SUBSTATE`) abfragen: erst auf ≠ 0 warten, dann auf 0.
11. Versionen erneut lesen und vergleichen.

---

## 5. Werte, Einheiten, Berechnungen

| Größe | Item | Einheit / Interpretation (aus App-Code) |
|---|---|---|
| Grau-/Schwarz-/Frischwasser | 3/5, 3/7, 3/78 | **Prozent 0–100** (die App rechnet ÷ 100) |
| Versorgungsspannung | 3/8 `TLTU_VOLTAGE` | **mV**. Die App zeigt `wert / 1000` als „%.1f V“ |
| Temperatur | 3/9 `TLTU_TEMPERATURE` | **0,1 °C**. Die App zeigt `wert / 10` als „%.1f °C“ |
| Uhrzeit | 2/0 | Unix-Zeit in Sekunden (int32) |
| Zeitzone | 2/1 | ganze Stunden |
| Grauwasser-Anzeige | 3/4 `SENSORSTATUS_GREY` | Die App zeigt den Grautank nur, wenn der Wert **< 3** ist |
| Frischwasser-Anzeige | 4/50 `SYSTEM_W__FW_LEVEL_UNIT` | Die App zeigt Frischwasser nur, wenn der Wert **= 1** ist |
| Fehler/Meldung | 3/65–69 | 7-stelliger Code, siehe Abschnitt 7 |
| Pulsspülung | 4/30 | Die App schreibt **3** (an) oder **0** (aus) |

**Off-Grid-Zeit** (wie lange bis zum Entleeren), so rechnet die App:

```
Tage = (ERROR_LEVEL% − LEVEL%) / 100 × TANK_VOLUME / k
k = 5,4 (Schwarzwasser) bzw. 14,5 (Grauwasser)   ← feste Konstanten, vermutlich Liter/Tag
```

---

## 6. Parameter-Referenz (vollständig aus dem Code)

- **GET** = `[<B>3,1,<item>]`, **SET** = `[<B>4,2,<item>,<wert>]`
- Die Spalte „in der App genutzt“ zeigt, wo die App den Parameter liest oder schreibt. Bei „–“ steht er nur in der Liste, die App fasst ihn aber nirgends gezielt an (beim Sync wird er trotzdem mit ausgelesen).
- ⚠️ **Vorsicht beim Schreiben:** Base 2 (`IndusParaGet`) enthält Hersteller- und Serviceparameter wie PWM-Tastgrad, Stromgrenzen und Kalibrierung. Die App schreibt davon nur Uhrzeit und Zeitzone. Falsche Werte können Motoren oder Ventile beschädigen.

### Base 1 – `SystemInfoGet` (20 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 0 | `DEVICE_NAME` | `[13,1,0]` | Sync, intern | Gerätename (String) |
| 1 | `TLTU_SOFTWARE` | `[13,1,1]` | Firmware-Update, Statusseite |  |
| 2 | `TLTU_HARDWARE` | `[13,1,2]` | Statusseite |  |
| 3 | `TLTU_SERIALNB` | `[13,1,3]` | Dashboard, Firmware-Update, Statusseite, Support, intern |  |
| 4 | `TNKU_SOFTWARE` | `[13,1,4]` | Firmware-Update |  |
| 5 | `TNKU_HARDWARE` | `[13,1,5]` | – |  |
| 6 | `TNKU_SERIALNB` | `[13,1,6]` | Firmware-Update |  |
| 7 | `CRTU_SOFTWARE` | `[13,1,7]` | Firmware-Update |  |
| 8 | `CRTU_HARDWARE` | `[13,1,8]` | – |  |
| 9 | `CRTU_SERIALNB` | `[13,1,9]` | Firmware-Update |  |
| 10 | `FLUSH_CART_SERIALNB` | `[13,1,10]` | – |  |
| 11 | `FLUSH_CART_BRAND` | `[13,1,11]` | – |  |
| 12 | `GREY_CART_SERIALNB` | `[13,1,12]` | – |  |
| 13 | `GREY_CART_BRAND` | `[13,1,13]` | – |  |
| 14 | `BLACK_CART_SERIALNB` | `[13,1,14]` | – |  |
| 15 | `BLACK_CART_BRAND` | `[13,1,15]` | – |  |
| 16 | `BTLE_SOFTWARE` | `[13,1,16]` | Firmware-Update | Firmware-Version BLE-Modul |
| 17 | `FWLU_SOFTWARE` | `[13,1,17]` | Firmware-Update |  |
| 18 | `FWLU_HARDWARE` | `[13,1,18]` | – |  |
| 19 | `FWLU_SERIALNB` | `[13,1,19]` | Firmware-Update |  |

### Base 2 – `IndusParaGet` (96 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 0 | `UTC_EPOCH_TIME` | `[23,1,0]` | Sync, Verbindungsaufbau | Unix-Zeit in s – App setzt sie bei jeder Verbindung |
| 1 | `TIMEZONE` | `[23,1,1]` | Verbindungsaufbau | UTC-Offset in ganzen Stunden (inkl. aktueller Sommerzeit) – App setzt |
| 2 | `AUTO_DAYLIGHT_SAVING` | `[23,1,2]` | Verbindungsaufbau | App setzt immer 0 |
| 3 | `BOWLVALVE_PWM_DUTYCYCLE` | `[23,1,3]` | – |  |
| 4 | `BOWLVALVE_RAMP_UP_TIME` | `[23,1,4]` | – |  |
| 5 | `BOWLVALVE_CHECK_MASKTIME` | `[23,1,5]` | – |  |
| 6 | `BOWLVALVE_CURRENT_LOW` | `[23,1,6]` | – |  |
| 7 | `BOWLVALVE_CURRENT_HIGH` | `[23,1,7]` | – |  |
| 8 | `BOWLVALVE_MOTION_TIMEOUT` | `[23,1,8]` | – |  |
| 9 | `FRESHVALVE_PWM_DUTYCYCLE` | `[23,1,9]` | – |  |
| 10 | `FRESHVALVE_RAMP_UP_TIME` | `[23,1,10]` | – |  |
| 11 | `FRESHVALVE_CHECK_MASKTIME` | `[23,1,11]` | – |  |
| 12 | `FRESHVALVE_CURRENT_LOW` | `[23,1,12]` | – |  |
| 13 | `FRESHVALVE_CURRENT_HIGH` | `[23,1,13]` | – |  |
| 14 | `FRESHVALVE_MOTION_TIMEOUT` | `[23,1,14]` | – |  |
| 15 | `GREYVALVE_PWM_DUTYCYCLE` | `[23,1,15]` | – |  |
| 16 | `GREYVALVE_RAMP_UP_TIME` | `[23,1,16]` | – |  |
| 17 | `GREYVALVE_CHECK_MASKTIME` | `[23,1,17]` | – |  |
| 18 | `GREYVALVE_CURRENT_LOW` | `[23,1,18]` | – |  |
| 19 | `GREYVALVE_CURRENT_HIGH` | `[23,1,19]` | – |  |
| 20 | `GREYVALVE_MOTION_TIMEOUT` | `[23,1,20]` | – |  |
| 21 | `FLUSHPUMP_PWM_DUTYCYCLE` | `[23,1,21]` | – |  |
| 22 | `FLUSHPUMP_RAMP_UP_TIME` | `[23,1,22]` | – |  |
| 23 | `FLUSHPUMP_CHECK_MASKTIME` | `[23,1,23]` | – |  |
| 24 | `FLUSHPUMP_CURRENT_LOW` | `[23,1,24]` | – |  |
| 25 | `FLUSHPUMP_CURRENT_HIGH` | `[23,1,25]` | – |  |
| 26 | `FLUSHPUMP_MOTION_TIMEOUT` | `[23,1,26]` | – |  |
| 27 | `AIRPUMP_PWM_DUTYCYCLE` | `[23,1,27]` | – |  |
| 28 | `AIRPUMP_RAMP_UP_TIME` | `[23,1,28]` | – |  |
| 29 | `AIRPUMP_CHECK_MASKTIME` | `[23,1,29]` | – |  |
| 30 | `AIRPUMP_CURRENT_LOW` | `[23,1,30]` | – |  |
| 31 | `AIRPUMP_CURRENT_HIGH` | `[23,1,31]` | – |  |
| 32 | `AIRPUMP_MOTION_TIMEOUT` | `[23,1,32]` | – |  |
| 33 | `MACERATOR_HIGH_PWM_DUTYCYCLE` | `[23,1,33]` | – |  |
| 34 | `MACERATOR_HIGH_RAMP_TIME` | `[23,1,34]` | – |  |
| 35 | `MACERATOR_HIGH_CHECK_MASKTIME` | `[23,1,35]` | – |  |
| 36 | `MACERATOR_HIGH_CURRENT_LOW` | `[23,1,36]` | – |  |
| 37 | `MACERATOR_HIGH_CURRENT_HIGH` | `[23,1,37]` | – |  |
| 38 | `MACERATOR_HIGH_MOTION_TIMEOUT` | `[23,1,38]` | – |  |
| 39 | `MACERATOR_LOW_PWM_DUTYCYCLE` | `[23,1,39]` | – |  |
| 40 | `MACERATOR_LOW_RAMP_UP_TIME` | `[23,1,40]` | – |  |
| 41 | `MACERATOR_LOW_CHECK_MASKTIME` | `[23,1,41]` | – |  |
| 42 | `MACERATOR_LOW_CURRENT_LOW` | `[23,1,42]` | – |  |
| 43 | `MACERATOR_LOW_CURRENT_HIGH` | `[23,1,43]` | – |  |
| 44 | `MACERATOR_LOW_MOTION_TIMEOUT` | `[23,1,44]` | – |  |
| 45 | `MULTIVALVE_PWM_DUTYCYCLE` | `[23,1,45]` | – |  |
| 46 | `MULTIVALVE_RAMP_UP_TIME_TIME` | `[23,1,46]` | – |  |
| 47 | `MULTIVALVE_CHECK_MASKTIME` | `[23,1,47]` | – |  |
| 48 | `MULTIVALVE_CURRENT_LOW` | `[23,1,48]` | – |  |
| 49 | `MULTIVALVE_CURRENT_HIGH` | `[23,1,49]` | – |  |
| 50 | `MULTIVALVE_MOTION_TIMEOUT` | `[23,1,50]` | – |  |
| 51 | `GREYPUMP_PWM_DUTYCYCLE` | `[23,1,51]` | – |  |
| 52 | `GREYPUMP_RAMP_UP_TIME` | `[23,1,52]` | – |  |
| 53 | `GREYPUMP_CHECK_MASKTIME` | `[23,1,53]` | – |  |
| 54 | `GREYPUMP_CURRENT_LOW` | `[23,1,54]` | – |  |
| 55 | `GREYPUMP_CURRENT_HIGH` | `[23,1,55]` | – |  |
| 56 | `GREYPUMP_MOTION_TIMEOUT` | `[23,1,56]` | – |  |
| 57 | `BLACKPUMP_PWM_DUTYCYCLE` | `[23,1,57]` | – |  |
| 58 | `BLACKPUMP_RAMP_UP_TIME` | `[23,1,58]` | – |  |
| 59 | `BLACKPUMP_CHECK_MASKTIME` | `[23,1,59]` | – |  |
| 60 | `BLACKPUMP_CURRENT_LOW` | `[23,1,60]` | – |  |
| 61 | `BLACKPUMP_CURRENT_HIGH` | `[23,1,61]` | – |  |
| 62 | `BLACKPUMP_MOTION_TIMEOUT` | `[23,1,62]` | – |  |
| 63 | `FLUSHADDPUMP_PWM_DUTYCYCLE` | `[23,1,63]` | – |  |
| 64 | `FLUSHADDPUMP_RAMP_UP_TIME` | `[23,1,64]` | – |  |
| 65 | `FLUSHADDPUMP_CHECK_MASKTIME` | `[23,1,65]` | – |  |
| 66 | `FLUSHADDPUMP_CURRENT_LOW` | `[23,1,66]` | – |  |
| 67 | `FLUSHADDPUMP_CURRENT_HIGH` | `[23,1,67]` | – |  |
| 68 | `FLUSHADDPUMP_MOTION_TIMEOUT` | `[23,1,68]` | – |  |
| 69 | `GREYADDPUMP_PWM_DUTYCYCLE` | `[23,1,69]` | – |  |
| 70 | `GREYADDPUMP_RAMP_UP_TIME` | `[23,1,70]` | – |  |
| 71 | `GREYADDPUMP_CHECK_MASKTIME` | `[23,1,71]` | – |  |
| 72 | `GREYADDPUMP_CURRENT_LOW` | `[23,1,72]` | – |  |
| 73 | `GREYADDPUMP_CURRENT_HIGH` | `[23,1,73]` | – |  |
| 74 | `GREYADDPUMP_MOTION_TIMEOUT` | `[23,1,74]` | – |  |
| 75 | `BLACKADDPUMP_PWM_DUTYCYCLE` | `[23,1,75]` | – |  |
| 76 | `BLACKADDPUMP_RAMP_UP_TIME` | `[23,1,76]` | – |  |
| 77 | `BLACKADDPUMP_CHECK_MASKTIME` | `[23,1,77]` | – |  |
| 78 | `BLACKADDPUMP_CURRENT_LOW` | `[23,1,78]` | – |  |
| 79 | `BLACKADDPUMP_CURRENT_HIGH` | `[23,1,79]` | – |  |
| 80 | `BLACKADDPUMP_MOTION_TIMEOUT` | `[23,1,80]` | – |  |
| 81 | `CALIB_GREY_LOW_LEVEL` | `[23,1,81]` | – |  |
| 82 | `CALIB_GREY_RANGE` | `[23,1,82]` | – |  |
| 83 | `CALIB_BLACK_LOW_LEVEL` | `[23,1,83]` | – |  |
| 84 | `CALIB_BLACK_RANGE` | `[23,1,84]` | – |  |
| 85 | `FLUSHADDPUMP_VOLUME` | `[23,1,85]` | – |  |
| 86 | `GREYADDPUMP_VOLUME` | `[23,1,86]` | – |  |
| 87 | `BLACKADDPUMP_VOLUME` | `[23,1,87]` | – |  |
| 88 | `FLUSHADD_VOLUME_SMALL` | `[23,1,88]` | – |  |
| 89 | `FLUSHADD_VOLUME_LARGE` | `[23,1,89]` | – |  |
| 90 | `GREYADD_VOLUME` | `[23,1,90]` | – |  |
| 91 | `BLACKADD_VOLUME_SMALL` | `[23,1,91]` | – |  |
| 92 | `BLACKADD_VOLUME_LARGE` | `[23,1,92]` | – |  |
| 93 | `FLUSHADDTUBE_VOLUME` | `[23,1,93]` | – |  |
| 94 | `GREYADDTUBE_VOLUME` | `[23,1,94]` | – |  |
| 95 | `BLACKADDTUBE_VOLUME` | `[23,1,95]` | – |  |

### Base 3 – `IndusInfoGet` (73 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 0 | `TNKU_PRESENT` | `[33,1,0]` | Firmware-Update, Sync | Tankmodul vorhanden |
| 1 | `CRTU_PRESENT` | `[33,1,1]` | Dashboard, Firmware-Update, Onboarding, Verbindungsaufbau | Dosiermodul vorhanden (App blendet Kartuschen danach ein/aus) |
| 2 | `DPLUS_PRESENT` | `[33,1,2]` | – | D+-Signal (Motor läuft) vorhanden |
| 3 | `FLUSH_TANK_FULL` | `[33,1,3]` | – |  |
| 4 | `SENSORSTATUS_GREY` | `[33,1,4]` | Dashboard, Tankanzeige | Sensorstatus – App zeigt Grauwasser nur bei Wert < 3 |
| 5 | `GREY_WATER_LEVEL` | `[33,1,5]` | Dashboard, Off-Grid-Rechnung, Tankanzeige | Füllstand Grauwasser in % |
| 6 | `SENSORSTATUS_BLACK` | `[33,1,6]` | – |  |
| 7 | `BLACK_WATER_LEVEL` | `[33,1,7]` | Dashboard, Off-Grid-Rechnung, Reinigung, Tankanzeige | Füllstand Schwarzwasser in % (Reinigung bricht ab ≥ 80) |
| 8 | `TLTU_VOLTAGE` | `[33,1,8]` | Statusseite | Versorgungsspannung in mV (App ÷ 1000 → V) |
| 9 | `TLTU_TEMPERATURE` | `[33,1,9]` | Statusseite | Temperatur in 0,1 °C (App ÷ 10) |
| 10 | `TNKU_VOLTAGE` | `[33,1,10]` | – |  |
| 11 | `TNKU_TEMPERATURE` | `[33,1,11]` | – |  |
| 12 | `BOWLVALVE_ENABLED` | `[33,1,12]` | – |  |
| 13 | `BOWLVALVE_ERROR` | `[33,1,13]` | – |  |
| 14 | `BOWLVALVE_POSITION` | `[33,1,14]` | – |  |
| 15 | `FRESHVALVE_ENABLED` | `[33,1,15]` | – |  |
| 16 | `FRESHVALVE_ERROR` | `[33,1,16]` | – |  |
| 17 | `FRESHPUMP_ENABLED` | `[33,1,17]` | – |  |
| 18 | `FRESHPUMP_ERROR` | `[33,1,18]` | – |  |
| 19 | `GREYVALVE_ENABLED` | `[33,1,19]` | – |  |
| 20 | `GREYVALVE_ERROR` | `[33,1,20]` | – |  |
| 21 | `GREYVALVE_POSITION` | `[33,1,21]` | – |  |
| 22 | `FLUSHPUMP_ENABLED` | `[33,1,22]` | – |  |
| 23 | `FLUSHPUMP_ERROR` | `[33,1,23]` | – |  |
| 24 | `AIRPUMP_ENABLED` | `[33,1,24]` | – |  |
| 25 | `AIRPUMP_ERROR` | `[33,1,25]` | – |  |
| 26 | `MACERATOR_ENABLED` | `[33,1,26]` | – |  |
| 27 | `MACERATOR_ERROR` | `[33,1,27]` | – |  |
| 28 | `MULTIVALVE_ENABLED` | `[33,1,28]` | – |  |
| 29 | `MULTIVALVE_ERROR` | `[33,1,29]` | – |  |
| 30 | `MULTIVALVE_POSITION` | `[33,1,30]` | – |  |
| 31 | `GREYPUMP_ENABLED` | `[33,1,31]` | – |  |
| 32 | `GREYPUMP_ERROR` | `[33,1,32]` | – |  |
| 33 | `BLACKPUMP_ENABLED` | `[33,1,33]` | – |  |
| 34 | `BLACKPUMP_ERROR` | `[33,1,34]` | – |  |
| 35 | `FLUSHADDPUMP_ENABLED` | `[33,1,35]` | – |  |
| 36 | `FLUSHADDPUMP_ERROR` | `[33,1,36]` | – |  |
| 37 | `GREYADDPUMP_ENABLED` | `[33,1,37]` | – |  |
| 38 | `GREYADDPUMP_ERROR` | `[33,1,38]` | – |  |
| 39 | `BLACKADDPUMP_ENABLED` | `[33,1,39]` | – |  |
| 40 | `BLACKADDPUMP_ERROR` | `[33,1,40]` | – |  |
| 41 | `FLUSHADD_PRESENT` | `[33,1,41]` | Dashboard, Kartuschen | Kartusche Spülwasser eingesetzt |
| 42 | `FLUSHADD_LEVEL` | `[33,1,42]` | Dashboard, Kartuschen | Füllstand Kartusche Spülwasser |
| 43 | `FLUSHADD_SERIES` | `[33,1,43]` | – |  |
| 44 | `FLUSHADD_TYPE` | `[33,1,44]` | – |  |
| 45 | `FLUSHADD_NUMBER` | `[33,1,45]` | – |  |
| 46 | `FLUSHADD_SMALL_DOSE` | `[33,1,46]` | – |  |
| 47 | `FLUSHADD_LARGE_DOSE` | `[33,1,47]` | – |  |
| 48 | `GREYADD_PRESENT` | `[33,1,48]` | Dashboard, Kartuschen | Kartusche Grauwasser eingesetzt |
| 49 | `GREYADD_LEVEL` | `[33,1,49]` | Dashboard, Kartuschen | Füllstand Kartusche Grauwasser |
| 50 | `GREYADD_SERIES` | `[33,1,50]` | – |  |
| 51 | `GREYADD_TYPE` | `[33,1,51]` | – |  |
| 52 | `GREYADD_NUMBER` | `[33,1,52]` | – |  |
| 53 | `GREYADD_SMALL_DOSE` | `[33,1,53]` | – |  |
| 54 | `GREYADD_LARGE_DOSE` | `[33,1,54]` | – |  |
| 55 | `BLACKADD_PRESENT` | `[33,1,55]` | Dashboard, Kartuschen | Kartusche Schwarzwasser eingesetzt |
| 56 | `BLACKADD_LEVEL` | `[33,1,56]` | Dashboard, Kartuschen | Füllstand Kartusche Schwarzwasser |
| 57 | `BLACKADD_SERIES` | `[33,1,57]` | – |  |
| 58 | `BLACKADD_TYPE` | `[33,1,58]` | – |  |
| 59 | `BLACKADD_NUMBER` | `[33,1,59]` | – |  |
| 60 | `BLACKADD_SMALL_DOSE` | `[33,1,60]` | – |  |
| 61 | `BLACKADD_LARGE_DOSE` | `[33,1,61]` | – |  |
| 62 | `ACCELERO_X` | `[33,1,62]` | – |  |
| 63 | `ACCELERO_Y` | `[33,1,63]` | – |  |
| 64 | `ACCELERO_Z` | `[33,1,64]` | – |  |
| 65 | `ERROR_WARNING_1` | `[33,1,65]` | Dashboard, Fehlerauswertung, Hauptansicht, Hintergrund-Check, Statusseite, Support | aktueller 7-stelliger Fehler-/Meldungscode (→ Fehlercodes) |
| 66 | `ERROR_WARNING_2` | `[33,1,66]` | Support | weiterer Code (Support-Seite) |
| 67 | `ERROR_WARNING_3` | `[33,1,67]` | Support | weiterer Code (Support-Seite) |
| 68 | `ERROR_WARNING_4` | `[33,1,68]` | Support | weiterer Code (Support-Seite) |
| 69 | `ERROR_WARNING_5` | `[33,1,69]` | Support | weiterer Code (Support-Seite) |
| 76 | `FWLU_PRESENT` | `[33,1,76]` | Firmware-Update | Frischwasser-Modul („iNDUS Wandler“) vorhanden |
| 78 | `FRESH_WATER_LEVEL` | `[33,1,78]` | Dashboard, Tankanzeige | Füllstand Frischwasser in % (nur mit FWLU) |
| 80 | `FWLURELAY_ERROR` | `[33,1,80]` | Einstellungen | Relaisfehler Frischwasser-Modul |

### Base 4 – `AppParaGet` (45 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 0 | `MANUAL_MODE` | `[43,1,0]` | Sync |  |
| 1 | `SYSTEM_W__FLUSH_WATER_TANK` | `[43,1,1]` | Einstellungen | Konfig: System mit Spülwassertank |
| 2 | `SYSTEM_W__TANK_UNIT` | `[43,1,2]` | Einstellungen | Konfig: System mit Tankmodul |
| 3 | `SYSTEM_IN_STORAGE` | `[43,1,3]` | – | Einlagerungsmodus |
| 4 | `GREY_TANK_VOLUME` | `[43,1,4]` | Dashboard, Off-Grid-Rechnung, Tankanzeige | Tankvolumen Grauwasser (vermutl. Liter) |
| 5 | `GREY_TANK_WARN_LEVEL` | `[43,1,5]` | – | Warnschwelle in % |
| 6 | `GREY_TANK_ERROR_LEVEL` | `[43,1,6]` | Dashboard, Off-Grid-Rechnung, Tankanzeige | „Voll“-Schwelle in % (Basis Off-Grid-Rechnung) |
| 7 | `BLACK_TANK_VOLUME` | `[43,1,7]` | Dashboard, Off-Grid-Rechnung, Tankanzeige | Tankvolumen Schwarzwasser (vermutl. Liter) |
| 8 | `BLACK_TANK_WARN_LEVEL` | `[43,1,8]` | – | Warnschwelle in % |
| 9 | `BLACK_TANK_ERROR_LEVEL` | `[43,1,9]` | Dashboard, Off-Grid-Rechnung, Tankanzeige | „Voll“-Schwelle in % (Basis Off-Grid-Rechnung) |
| 10 | `FLUSHFILL_ALLOW_GREY` | `[43,1,10]` | Einstellungen | Spülen mit Grauwasser erlauben (Schalter) |
| 11 | `FLUSHFILL_MIN_GREY_LEVEL` | `[43,1,11]` | – |  |
| 12 | `FLUSHFILL_TIMEOUT` | `[43,1,12]` | – |  |
| 13 | `DAYTIME_START_HOUR` | `[43,1,13]` | Einstellungen | Ende Nachtruhe (Stunde) |
| 14 | `DAYTIME_START_MINUTE` | `[43,1,14]` | Einstellungen | Ende Nachtruhe (Minute) |
| 15 | `DAYTIME_PERIOD_HOUR` | `[43,1,15]` | Einstellungen | Dauer der Tagphase (Stunden) = Beginn Nachtruhe − Ende |
| 16 | `DAYTIME_PERIOD_MINUTE` | `[43,1,16]` | Einstellungen | Dauer der Tagphase (Minutenanteil) |
| 17 | `MIXING_TIMES_PER_DAY` | `[43,1,17]` | – |  |
| 18 | `MIXING_MIN_LEVEL` | `[43,1,18]` | – |  |
| 19 | `MIXING_TIME` | `[43,1,19]` | – |  |
| 20 | `PRE_FLUSH_TIME` | `[43,1,20]` | – |  |
| 21 | `MC_HIGH_SMALL_TIME` | `[43,1,21]` | – |  |
| 22 | `MC_HIGH_LARGE_TIME` | `[43,1,22]` | – |  |
| 23 | `MC_LOW_SMALL_TIME` | `[43,1,23]` | – |  |
| 24 | `MC_LOW_LARGE_TIME` | `[43,1,24]` | – |  |
| 25 | `FLUSH_AIR_TIME` | `[43,1,25]` | – |  |
| 26 | `STORAGE_OPEN_VALVE_TIME` | `[43,1,26]` | – |  |
| 27 | `RINSING_SMALL_TIME` | `[43,1,27]` | Einstellungen | Spülmenge kleine Spülung (Schieberegler) |
| 28 | `RINSING_LARGE_TIME` | `[43,1,28]` | Einstellungen | Spülmenge große Spülung (Schieberegler) |
| 29 | `RINSING_STORAGE_TIME` | `[43,1,29]` | – |  |
| 30 | `RINSING_PULSE_FREQ` | `[43,1,30]` | Einstellungen | Pulsspülung: App schreibt 3 = an, 0 = aus |
| 31 | `RINSING_AFTERRUN_TIME` | `[43,1,31]` | – |  |
| 32 | `PUMPOUT_CHECK_PERIOD` | `[43,1,32]` | – |  |
| 33 | `PUMPOUT_MIN_GREY_CHANGE` | `[43,1,33]` | – |  |
| 34 | `PUMPOUT_MIN_BLACK_CHANGE` | `[43,1,34]` | – |  |
| 35 | `PUMPOUT_AFTERRUN_TIME` | `[43,1,35]` | – |  |
| 36 | `PUMPOUT_MIN_GREY_LEVEL` | `[43,1,36]` | – |  |
| 37 | `PUMPOUT_MIN_BLACK_LEVEL` | `[43,1,37]` | – |  |
| 38 | `PUMPOUT_MAX_BLACK_LEVEL` | `[43,1,38]` | – |  |
| 50 | `SYSTEM_W__FW_LEVEL_UNIT` | `[43,1,50]` | Dashboard, Einstellungen, Tankanzeige | Konfig: System mit Frischwasser-Modul (App zeigt Frischwasser nur bei 1) |
| 52 | `FRESH_TANK_WARN_LEVEL` | `[43,1,52]` | Dashboard, Tankanzeige | Warnschwelle Frischwasser in % |
| 53 | `SW_UPDATE_ALLOW_DOWNGRADE` | `[43,1,53]` | – |  |
| 59 | `ENABLE_GREYTANK_PROTECTION` | `[43,1,59]` | Einstellungen | Überlaufschutz (Schalter) |
| 70 | `ECO_MODE_ENABLED` | `[43,1,70]` | Onboarding, Verbindungsaufbau | wird beim Verbinden gelesen |
| 72 | `NEEDS_GREY_TANK` | `[43,1,72]` | – |  |

### Base 5 – `ProcessInfoGet` (39 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 0 | `FLUSHTANKFILL_SUBSTATE` | `[53,1,0]` | Sync |  |
| 1 | `FLUSHTANKFILL_ERROR` | `[53,1,1]` | – |  |
| 2 | `FLUSHTANKFILL_RUNS` | `[53,1,2]` | – |  |
| 3 | `MIXING_SUBSTATE` | `[53,1,3]` | – |  |
| 4 | `MIXING_ERROR` | `[53,1,4]` | – |  |
| 5 | `MIXING_RUNS` | `[53,1,5]` | – |  |
| 6 | `GREYADDITIVE_SUBSTATE` | `[53,1,6]` | – |  |
| 7 | `GREYADDITIVE_ERROR` | `[53,1,7]` | – |  |
| 8 | `GREYADDITIVE_RUNS` | `[53,1,8]` | – |  |
| 9 | `TOGGLEBOWLVALVE_SUBSTATE` | `[53,1,9]` | – |  |
| 10 | `TOGGLEBOWLVALVE_ERROR` | `[53,1,10]` | – |  |
| 11 | `TOGGLEBOWLVALVE_RUNS` | `[53,1,11]` | – |  |
| 12 | `PUMPANDMACERATE_SUBSTATE` | `[53,1,12]` | – |  |
| 13 | `PUMPANDMACERATE_ERROR` | `[53,1,13]` | – |  |
| 14 | `PUMPANDMACERATE_RUNS` | `[53,1,14]` | – |  |
| 15 | `FLUSHING_SUBSTATE` | `[53,1,15]` | – |  |
| 16 | `FLUSHING_ERROR` | `[53,1,16]` | – |  |
| 17 | `FLUSHING_RUNS` | `[53,1,17]` | – |  |
| 18 | `DISCHARGE_SUBSTATE` | `[53,1,18]` | – |  |
| 19 | `DISCHARGE_ERROR` | `[53,1,19]` | – |  |
| 20 | `DISCHARGE_RUNS` | `[53,1,20]` | – |  |
| 21 | `ENTERSTORAGE_SUBSTATE` | `[53,1,21]` | – |  |
| 22 | `ENTERSTORAGE_ERROR` | `[53,1,22]` | – |  |
| 23 | `ENTERSTORAGE_RUNS` | `[53,1,23]` | – |  |
| 24 | `FRESHFILL_SUBSTATE` | `[53,1,24]` | – |  |
| 25 | `FRESHFILL_ERROR` | `[53,1,25]` | – |  |
| 26 | `FRESHFILL_RUNS` | `[53,1,26]` | – |  |
| 27 | `CLOSEBOWL_SUBSTATE` | `[53,1,27]` | – |  |
| 28 | `CLOSEBOWL_ERROR` | `[53,1,28]` | – |  |
| 29 | `CLOSEBOWL_RUNS` | `[53,1,29]` | – |  |
| 30 | `RINSING_SUBSTATE` | `[53,1,30]` | – |  |
| 31 | `RINSING_ERROR` | `[53,1,31]` | – |  |
| 32 | `RINSING_RUNS` | `[53,1,32]` | – |  |
| 33 | `PUMPOUT_SUBSTATE` | `[53,1,33]` | – |  |
| 34 | `PUMPOUT_ERROR` | `[53,1,34]` | – |  |
| 35 | `PUMPOUT_RUNS` | `[53,1,35]` | – |  |
| 36 | `SWUPDATE_SUBSTATE` | `[53,1,36]` | Firmware-Update | Firmware: App wartet auf ≠ 0, dann wieder 0 |
| 37 | `SWUPDATE_ERROR` | `[53,1,37]` | – |  |
| 51 | `PUMPOVER_SUBSTATE` | `[53,1,51]` | Reinigung | Reinigung: App wartet, bis 0 (Pumpe steht) |

### Base 6 – `SwUploadInfo` (1 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 2 | `UPLOAD_REVISION` | `[63,1,2]` | Firmware-Update | zuletzt empfangener Firmware-Block |

### Base 7 – `SwUpdateCsmParaGet` (4 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 0 | `IMAGE_SIZE` | `[73,1,0]` | Firmware-Update | Firmware-Größe in Byte (SET) |
| 5 | `SW_UPLOAD_BUFFER_SIZE` | `[73,1,5]` | Firmware-Update | Blockgröße für den Upload (GET) |
| 6 | `SW_UPLOAD_BUFFER_CLEAR` | `[73,1,6]` | Firmware-Update | Puffer leeren (SET 1) |
| 7 | `SW_UPLOAD_COMPLETE` | `[73,1,7]` | Firmware-Update | Upload abschließen (SET 1, Antwort muss 1 sein) |

### Base 8 – `ControlRequestGet` (3 Einträge)

| Item | Name | GET-Frame | in der App genutzt | Bedeutung / Hinweis |
|---:|---|---|---|---|
| 6 | `FLUSHING_LARGE_REQUEST` | `[83,1,6]` | Reinigung | Aktion: große Spülung (App schreibt 1) |
| 9 | `SWUPDATE_REQUEST` | `[83,1,9]` | Firmware-Update | Aktion: Firmware installieren (App schreibt 1) |
| 13 | `PUMPOVER_REQUEST` | `[83,1,13]` | Reinigung | Aktion: Umpumpen (App schreibt 1) |


---

## 7. Fehlercodes (61 Codes)

Die Werte aus `ERROR_WARNING_1…5` (Base 3, Items 65–69) sind 7-stellige Codes. Stufe und Text unten entsprechen der Zuordnung in der App (`indusErrorCodes`). Die erste Ziffer gibt grob die Kategorie an *(abgeleitet aus den Texten)*:

1/2 = Prozesse (Spülen, Entleeren, Einlagern) · 3 = Füllstandssensoren · 4 = Tank voll · 5 = Kartuschen · 6/7 = Modulverbindung · 8 = Batteriespannung · 9 = Frost. Code `0` = keine Meldung.

| Code | Stufe | Meldung (so zeigt es die App, deutsch) | Lösungshinweis |
|---:|---|---|---|
| 1000800 | Fehler | Das Ventil der Toilettenschüssel kann nicht geöffnet oder geschlossen werden, da die Positionsschalter fehlen. | – |
| 1060500 | Fehler | Zerhackerproblem. Zerhacker ist blockiert! | 1. Trennen sie die Spannungsversorgung der Toilette.<br>2. Reinigen und leeren Sie den Zerhacker. Beachten sie die iNDUS Bedienungsanleitung. |
| 2000300 | Info | Der Wassertank der iNDUS Toilette kann nicht befüllt werden. Stellen Sie bitte sicher, dass ausreichend Frischwasser vorhanden ist. | 1. Überprüfen Sie den Füllstand Ihres Frischwassertanks.<br>2. Überprüfen Sie Ihre Frischwasserpumpe.<br>3. Überprüfen Sie Ihr Magnetventil in der iNDUS-Toilette. |
| 2030100 | Fehler | Das Toilettenventil kann nicht geöffnet oder geschlossen werden! | 1. Stellen sie sicher, dass das Ventil nicht durch Papier etc. blockiert ist.<br>2. Nutzen sie das Thetford seal lubricant, wenn das Ventil nicht richtig schließt. |
| 2050100 | Fehler | Das Toilettenventil kann nicht geöffnet oder geschlossen werden! | 1. Stellen sie sicher, dass das Ventil nicht durch Papier etc. blockiert ist.<br>2. Nutzen sie das Thetford seal lubricant, wenn das Ventil nicht richtig schließt. |
| 2050106 | Fehler | Zerhackerproblem. Zerhacker ist blockiert! | 1. Trennen sie die Spannungsversorgung der Toilette.<br>2. Reinigen und leeren Sie den Zerhacker. Beachten sie die iNDUS Bedienungsanleitung. |
| 2050208 | Warnung | Das Toilettenventil kann nicht geöffnet oder geschlossen werden! | 1. Stellen sie sicher, dass das Ventil nicht durch Papier etc. blockiert ist.<br>2. Nutzen sie das Thetford seal lubricant, wenn das Ventil nicht richtig schließt. |
| 2050300 | Fehler | Der Wassertank der iNDUS Toilette kann nicht befüllt werden. Stellen Sie bitte sicher, dass ausreichend Frischwasser vorhanden ist. | 1. Überprüfen Sie den Füllstand Ihres Frischwassertanks.<br>2. Überprüfen Sie Ihre Frischwasserpumpe.<br>3. Überprüfen Sie Ihr Magnetventil in der iNDUS-Toilette. |
| 2060000 | Info | Entleeren ausgeführt, iNDUS ist wieder einsatzbereit! | – |
| 2060210 | Fehler | Systemfehler, der Entleerungsvorgang wurde abgebrochen. | 1. Überprüfen Sie die Füllstände ihrer Tanks, sind sie noch gefüllt?<br>2. Überprüfen sie den Entleerungsstutzen, ist er geöffnet? |
| 2060500 | Info | Entleerungsvorgang manuell abgebrochen! | – |
| 2070000 | Info | Vorgang erfolgreich abgeschlossen. iNDUS ist bereit für die Wintereinlagerung. | – |
| 2070210 | Fehler | Systemfehler. Die Vorbereitung zur Wintereinlagerung wurde abgebrochen! | 1. Überprüfen Sie die Füllstände ihrer Tanks, sind sie noch gefüllt?<br>2. Überprüfen sie den Entleerungsstutzen, ist er geöffnet? |
| 2070211 | Info | Der Wassertank der iNDUS Toilette kann nicht befüllt werden. Stellen Sie bitte sicher, dass ausreichend Frischwasser vorhanden ist. | – |
| 2070500 | Info | Die Vorbereitung zur Wintereinlagerung wurde manuell abgebrochen. | – |
| 2070700 | Info | Bereit für die Wintereinlagerung: Entfernen Sie alle Kartuschen. | – |
| 2070701 | Warnung | Bereit für die Wintereinlagerung: Entfernen Sie alle Kartuschen. | – |
| 2070702 | Warnung | Bereit für die Wintereinlagerung: Entfernen Sie alle Kartuschen. | – |
| 2080100 | Fehler | Das Toilettenventil kann nicht geöffnet oder geschlossen werden! | 1. Stellen sie sicher, dass das Ventil nicht durch Papier etc. blockiert ist.<br>2. Nutzen sie das Thetford seal lubricant, wenn das Ventil nicht richtig schließt. |
| 2100600 | Fehler | Systemfehler, der Entleerungsvorgang wurde abgebrochen. | 1. Überprüfen Sie die Füllstände ihrer Tanks, sind sie noch gefüllt?<br>2. Überprüfen sie den Entleerungsstutzen, ist er geöffnet? |
| 2100601 | Fehler | Systemfehler, der Entleerungsvorgang wurde abgebrochen. | 1. Überprüfen Sie die Füllstände ihrer Tanks, sind sie noch gefüllt?<br>2. Überprüfen sie den Entleerungsstutzen, ist er geöffnet? |
| 2110300 | Info | Der Wassertank der iNDUS Toilette kann nicht befüllt werden. Stellen Sie bitte sicher, dass ausreichend Frischwasser vorhanden ist. | 1. Überprüfen Sie den Füllstand Ihres Frischwassertanks.<br>2. Überprüfen Sie Ihre Frischwasserpumpe.<br>3. Überprüfen Sie Ihr Magnetventil in der iNDUS-Toilette. |
| 2140000 | Info | Das iNDUS-Toilettenmodul funktioniert ordnungsgemäß! | – |
| 2150000 | Info | Das iNDUS-Tankmodul funktioniert ordnungsgemäß! | – |
| 2160000 | Info | Das iNDUS-Dosiermodul funktioniert ordnungsgemäß! | – |
| 3000100 | Fehler | Der iNDUS- Grauwasserstand-Sensor ist nicht richtig angeschlossen! | – |
| 3010100 | Fehler | Der iNDUS- Schwarzwasserstand-Sensor ist nicht richtig angeschlossen! | – |
| 3020100 | Fehler | Der iNDUS- Frischwasserstand-Sensor ist nicht richtig angeschlossen! | – |
| 4000100 | Warnung | Ihr Grauwassertank ist fast voll. | – |
| 4000200 | Warnung | Ihr Grauwassertank ist voll, suchen Sie eine Entsorgungsstelle! | – |
| 4010100 | Warnung | Ihr Schwarzwassertank ist fast voll. | – |
| 4010200 | Warnung | Ihr Schwarzwassertank ist voll, suchen Sie eine Entsorgungsstelle! | – |
| 5000000 | Info | Neue Kartusche(n) von Thetford eingesetzt! | – |
| 5000100 | Warnung | Eine oder mehrere Kartusche(n) ist/sind nicht eingesetzt worden! | – |
| 5000200 | Warnung | Eine oder mehrere Kartusche(n) ist/sind in den falschen Dosierungssteckplatz eingesetzt worden. | – |
| 5000300 | Warnung | Ihre Spülwasserkartusche ist leer. Setzen Sie eine neue Kartusche(n) ein! | – |
| 5000400 | Warnung | Eine oder mehrere Kartusche(n) ist/sind fast leer! | – |
| 5000500 | Warnung | Eine oder mehrere Kartuschen ist/sind nicht miteinander kompatibel. | Nutzen sie ausschließlich zusammengehörende A,B,C Kartuschen, mixen sie keine unterschiedlichen Versionen. |
| 5010000 | Info | Neue Kartusche(n) von Thetford eingesetzt! | – |
| 5010100 | Warnung | Eine oder mehrere Kartusche(n) ist/sind nicht eingesetzt worden! | – |
| 5010200 | Warnung | Eine oder mehrere Kartusche(n) ist/sind in den falschen Dosierungssteckplatz eingesetzt worden. | – |
| 5010300 | Warnung | Ihre Grauwasserkartusche ist leer. Setzen sie eine neue Kartusche ein. | – |
| 5010400 | Warnung | Eine oder mehrere Kartusche(n) ist/sind fast leer! | – |
| 5010500 | Warnung | Eine oder mehrere Kartuschen ist/sind nicht miteinander kompatibel. | Nutzen sie ausschließlich zusammengehörende A,B,C Kartuschen, mixen sie keine unterschiedlichen Versionen. |
| 5020000 | Info | Neue Kartusche(n) von Thetford eingesetzt! | – |
| 5020100 | Warnung | Eine oder mehrere Kartusche(n) ist/sind nicht eingesetzt worden! | – |
| 5020200 | Warnung | Eine oder mehrere Kartusche(n) ist/sind in den falschen Dosierungssteckplatz eingesetzt worden. | – |
| 5020300 | Fehler | Ihre Schwarzwasserkartusche ist leer. Setzen sie eine neue Kartusche ein. | – |
| 5020400 | Warnung | Eine oder mehrere Kartusche(n) ist/sind fast leer! | – |
| 5020500 | Warnung | Eine oder mehrere Kartuschen ist/sind nicht miteinander kompatibel. | Nutzen sie ausschließlich zusammengehörende A,B,C Kartuschen, mixen sie keine unterschiedlichen Versionen. |
| 6010100 | Fehler | Es kann keine Verbindung zum iNDUS-Tankmodul hergestellt werden. | – |
| 6020100 | Fehler | Es kann keine Verbindung zum iNDUS-Dosierungsmodul hergestellt werden. | – |
| 6030100 | Fehler | iNDUS kann keine Verbindung zu Ihrem Frischwasserstand-Sensor herstellen. | – |
| 7000100 | Fehler | Es kann keine Verbindung zum iNDUS-Bedienfeld hergestellt werden. | – |
| 7010100 | Fehler | Es kann keine Verbindung zum iNDUS-Entsorgungsmodul hergestellt werden. | – |
| 8000100 | Fehler | Die Batterieleistung ist für das iNDUS-System zu schwach. | – |
| 8010100 | Fehler | Die Batterieleistung ist für das iNDUS-System zu schwach. | – |
| 8020100 | Fehler | Die Batterieleistung ist für das iNDUS-System zu schwach. | – |
| 9000100 | Warnung | Die Systemtemperatur liegt derzeit unter 0°C. Das iNDUS-System ist gesperrt, um Beschädigungen zu vermeiden. | Alle Prozesse und Pumpen sind derzeit gesperrt, um Schäden am iNDUS-System zu vermeiden. |
| 9010100 | Warnung | Die Systemtemperatur liegt derzeit unter 0°C. Das iNDUS-System ist gesperrt, um Beschädigungen zu vermeiden. | Alle Prozesse und Pumpen sind derzeit gesperrt, um Schäden am iNDUS-System zu vermeiden. |
| 9020100 | Warnung | Die Systemtemperatur liegt derzeit unter 0°C. Das iNDUS-System ist gesperrt, um Beschädigungen zu vermeiden. | Alle Prozesse und Pumpen sind derzeit gesperrt, um Schäden am iNDUS-System zu vermeiden. |

---

## 8. Minimalbeispiel: iNDUS auslesen (Python + `bleak`)

> Ungetestet, nur aus dem Protokoll oben abgeleitet. Das iNDUS muss vorher im Kopplungsmodus sein bzw. bereits bekannt.

```python
import asyncio
from bleak import BleakClient, BleakScanner

SVC = "a6b80001-ac25-4f3c-aaf5-9121ab9c5d18"
RX  = "a6b80002-ac25-4f3c-aaf5-9121ab9c5d18"   # write
TX  = "a6b80003-ac25-4f3c-aaf5-9121ab9c5d18"   # notify

buf = ""
def on_notify(_, data: bytearray):
    global buf
    buf += data.decode("utf-8", "replace")
    if buf.endswith("]"):                       # wie IndusDataMerger
        for frame in filter(None, buf.replace("[", "\n[").split("\n")):
            f = frame.strip("[]").split(",")
            if len(f[0]) == 2 and f[0] != "0":
                print("base", f[0][0], "action", f[0][1], "->", f[1:])
        buf = ""

async def main():
    dev = await BleakScanner.find_device_by_filter(
        lambda d, ad: SVC in (ad.service_uuids or []), timeout=30)
    async with BleakClient(dev) as c:
        await c.start_notify(TX, on_notify)
        for cmd in ["[33,1,5]", "[33,1,7]", "[33,1,65]", "[33,1,8]", "[33,1,9]"]:
            await c.write_gatt_char(RX, cmd.encode(), response=True)
            await asyncio.sleep(0.5)
        await asyncio.sleep(2)

asyncio.run(main())
```

---

## 9. Methodik & Grenzen

- **Kein Live-Test.** Die Antwortformate stammen aus dem Parser der App (`IndusBleOperationManager.parseToNotify`), nicht aus echtem Funkverkehr. Ein Indiz, dass die Analyse stimmt: In einer Logzeile der App steht der Frame `[74,2,7,1]` wörtlich, und er passt genau zur rekonstruierten Frame-Bildung.
- Viele Parameter (vor allem Base 2 und 5) kennt man nur über ihren Enum-Namen. Die genaue Semantik und den Wertebereich legt die iNDUS-Firmware fest.
- Die App hat Item-Lücken, z. B. Base 4: 39 → 50, 52, 53, 59, 70, 72. Wahrscheinlich gibt es weitere Items, die die App nicht benennt. Per COUNT (`[41,0]`) und anschließendem GET lassen sie sich trotzdem auslesen.
- Im Code stehen außerdem Entwickler-/Test-MAC-Adressen (unter anderem für einen „Fake-Scan“ bzw. Simulator). Für echte Geräte spielen sie keine Rolle.
- Werkzeuge: Die XAPK wurde entpackt, alle drei `classes*.dex` mit einem eigenen Python-Disassembler zerlegt (smali-ähnlich) und `resources.arsc` (de/en) für die App-Texte ausgewertet. Die Parameter- und Fehlertabellen wurden per Skript direkt aus dem Bytecode erzeugt.
