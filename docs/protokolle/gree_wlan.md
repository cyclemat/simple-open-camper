# Gree-Klimaanlagen im WLAN (Kurzfassung)

Grundlage: [cmroche/greeclimate](https://github.com/cmroche/greeclimate) und
[tomikaa87/gree-remote](https://github.com/tomikaa87/gree-remote) (beide GPL-3.0), nur Protokollwissen, kein Code
übernommen. Eigene Umsetzung in `src/gree_proto.h` (Rahmen) und `src/gree.cpp` (Netzwerk, Kachel `trumaheat:gree`,
Schalter `WITH_GREE`), Probe am PC: `tools/test_gree.cpp`. **Mit einer Berger Arktar Roof 3600 (meldet
sich als Marke „gree“, WLAN-Modul V1.45) getestet: Suche, Schlüssel, Auslesen und Schalten.**

## Rahmen

UDP-Port 7000, JSON. Außen unverschlüsselt, `pack` ist Base64 von verschlüsseltem JSON:

```
{"cid":"app","i":1,"t":"pack","uid":0,"tcid":"<mac>","pack":"…","tag":"…"}
```

`i` = 1 bei `bind`, sonst 0. `tag` nur bei Verschlüsselung 2.

| | Verfahren | fester Schlüssel (Suche, `bind`) |
|---|---|---|
| 1 | AES-128-ECB, PKCS#7 | `a3K8Bx%2r8Y7#xDh` |
| 2 | AES-128-GCM, IV `54 40 78 44 49 67 5a 51 6c 5e 63 13`, Zusatzdaten `qualcomm-test` | `{yxAHAY_Lm6pbC/<` |

Die Schlüssel sind für alle Geräte gleich und öffentlich bekannt. Nach `bind` gilt der Schlüssel des Geräts.
Das geprüfte Gerät antwortet auf die Suche mit Verfahren 1, `bind` und `status` laufen mit Verfahren 2 – das Panel
probiert deshalb beide.

## Ablauf (inneres JSON)

| Schritt | Anfrage | Antwort |
|---|---|---|
| Suche (Broadcast, ohne `pack`) | `{"t":"scan"}` | `t` = `dev`, `mac`, `name`, `ver` |
| Schlüssel | `{"mac":…,"t":"bind","uid":0}` | `t` = `bindok`, `key` (16 Zeichen) |
| Auslesen | `{"cols":[…],"mac":…,"t":"status"}` | `t` = `dat`, `cols`, `dat` |
| Schalten | `{"opt":[…],"p":[…],"t":"cmd","sub":…}` | `t` = `res`, `r` = 200, `opt`, `val`/`p` |

## Werte

| Name | Bedeutung |
|---|---|
| `Pow` | 0 aus, 1 an |
| `Mod` | 0 Auto, 1 Kühlen, 2 Entfeuchten, 3 Lüften, 4 Heizen |
| `SetTem` | Soll 16–30 °C |
| `TemSen` | Raumfühler, °C + 40 (WLAN-Modul Version 4: °C ohne Versatz); 0 = keiner |
| `WdSpd` | Lüfter, 0 Auto, 1–5; Geräte mit drei Stufen: 1 niedrig, 3 mittel, 5 hoch |
| `Quiet`, `Tur` | Leise, Turbo – werden beim Wählen einer Lüfterstufe auf 0 gesetzt, bei Turbo ist `Tur` 1 |
| `SwUpDn` | Luftklappe auf/ab, 0 Grundstellung, 1 schwenken (2–11 feste Stellungen und Teilbereiche); vom Panel nicht genutzt |
| `SwhSlp`, `SlpMod` | Schlafmodus, das Panel setzt beide auf 0 bzw. 1 |
| `Lig` | Licht („Light“) |
| `LedLig` | LED-Licht („LED Light“) |
| `hid` | Kennung des WLAN-Moduls, endet auf die Version (`…V1.45.bin`) |

`Quiet` am geprüften Gerät (Heizen, Lüfter Auto): Der Wert 1 oder 2 wird angenommen, springt aber nach wenigen Sekunden auf
0, und `WdSpd` steht dann auf 1. Leise ist dort also dasselbe wie die niedrige Stufe; das Panel bietet es nicht an.

Namen, die das Gerät nicht kennt, fehlen in der Antwort auf `status`; so erkennt das Panel die vorhandenen Funktionen.

Befehle ohne Verbindung oder ohne Antwort verfallen; das Panel holt sie nicht nach.
