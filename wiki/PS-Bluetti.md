# ⚡ Bluetti

**Einstellungen → [Power Stations](Power-Stations)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- Werbename „<Typ><Seriennummer>“, z. B. „AC1802235000123“. Typen u. a. **AC2A, AC2P, AC50B, AC60(P), AC70(P), AC180(T/P), AC200L/M/PL, AC300, AC500, AP300, EB3A, EL10, EL30V2, EL100V2, EP500(P), EP600, EP760, EP800, EP2000, Handsfree, PR30V2, PR100V2**.

## Einrichten

- Suchen, antippen – keine PIN. Verschlüsselung neuerer Modelle erledigt das Panel selbst.

## Angezeigte Werte

- Ladestand, Leistung rein/raus; **AC- und DC-Ausgang schaltbar**.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Modbus-RTU, Adresse `0x01`, über Dienst `FF00` (Notify `FF01`, Schreiben `FF02`).
- Zwei Register-Generationen („iot 1“: SoC 43, Leistungen 36…39; „iot 2“: SoC 102, Leistungen 140…146). Schalten: Register 3007/3008 bzw. 2011/2012.
- Neuere Geräte: Aufforderung `**`, Schlüssel aus MD5, P-256-Schlüsseltausch, danach AES-256-CBC je Nachricht.

## Quellen

- [Patrick762/bluetti-bt-lib](https://github.com/Patrick762/bluetti-bt-lib) (MIT)
- [warhammerkid/bluetti_mqtt](https://github.com/warhammerkid/bluetti_mqtt) (MIT)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Power Stations](Power-Stations)
