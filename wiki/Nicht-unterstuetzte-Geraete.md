# 🚫 Geräte ohne Unterstützung (und warum)

Stand 0.2.28. Diese Geräte wurden geprüft, lassen sich aber (noch) nicht einbinden. Simple Open Camper arbeitet
**nur lokal** (ohne Cloud) und übernimmt fremden Code nur mit passender Lizenz – deshalb fehlen hier einige Geräte,
für die es zwar Apps oder Cloud-Zugänge gibt.

| Gerät | Warum nicht | Was stattdessen geht |
|---|---|---|
| **Carbest VanVent** (Dachlüfter) | Kein Bluetooth/WLAN; die einzige Quelle zeigt nur Lötpunkte einer seriellen Leitung ohne Daten und hat keine Lizenz. | Dachlüfter mit IR-Fernbedienung über den [IR-Satelliten](Satelliten-IR) (Tasten anlernen). |
| **Berger Plus Fan** (Dachlüfter) | Funkfernbedienung auf 2,4 GHz (GFSK); das Funkprotokoll wird gerade untersucht. Chip/Modul: [bei Amazon](https://link.amazon/B0dsEN4Sl). | Noch offen – wer einen kompletten Lüfter hat und mitschneiden kann: bitte melden ([Mitmachen](Mitmachen)). |
| **Renogy ONE** (Bildschirm/Gateway) | Daten nur über die Renogy-Cloud (Anmeldung mit Passwort). | Renogy-Laderegler und -Akkus **direkt** per Bluetooth – siehe [Renogy](Akku-Renogy). |
| **Mastervolt MasterBus** | Der Rahmenaufbau ist bekannt, aber nicht, in welchem Feld Spannung, Strom usw. der einzelnen Geräte stehen. Dafür braucht es einen Mitschnitt am echten Bus. | Wer einen MasterBus hat und mitschneiden kann: bitte melden ([Mitmachen](Mitmachen)). |
| **EcoFlow Wave 2 / Wave 3** (Klimaanlage) | Wave 3 nur über die EcoFlow-Cloud; zur Wave 2 gibt es nur einen Nachbau des internen Akku-Busses, keine Fernsteuerung. | EcoFlow-Powerstations per Bluetooth – siehe [EcoFlow](PS-EcoFlow). |
| **Schaudt EBL** (Elektroblock) | Hat keinen Datenbus – Anzeigen hängen direkt an Leitungen. | Spannungen und Tanks über einen [Satelliten](Satelliten) (Analogeingänge, Tanksonden) messen. |
| **Redarc** (Laderegler/Manager) | Keine verwertbare Protokollbeschreibung gefunden. | – |

Wer eines dieser Geräte hat und Mitschnitte beisteuern kann, hilft sehr – siehe [Mitmachen](Mitmachen).

---

← Zurück zur [Startseite](Home)
