# 🔥 Webasto am W-Bus (Thermo Top, Air Top …)

**Einstellungen → Gas/Heizung → Heizung per Kabel** (Editor: Reiter Gas/Heizung) · Stand: *Beta, an keiner Heizung
getestet* · Anbindung: W-Bus (Eindraht, 12 V, 2400 Baud 8E1) · seit 0.2.28

Webasto-Standheizungen (Wasserheizungen **Thermo Top C/E/Evo**, Luftheizungen **Air Top 2000/3500/5000** u. a.)
haben eine Eindraht-Leitung, den **W-Bus**. Daran hängen sonst Uhr, MultiControl oder Telestart. Panel oder
[Satellit](Satelliten) übernehmen diese Aufgabe – die Heizung bekommt dieselbe Kachel wie die Truma (Gerät „Webasto“).

## Was geht

- **Heizen** (Standheizen) und **Lüften** für die eingestellte **Laufzeit** (10–120 min), **Aus** jederzeit.
- Anzeige: Betriebszustand (Startet, Brennt Teil-/Volllast, Nachlauf, Aus, Verriegelt …), Temperatur am Fühler der
  Heizung (Thermo Top: Kühlwasser, Air Top: Ansaugluft), Bordspannung, Heizleistung in W, Restlaufzeit, Einträge im
  Fehlerspeicher.
- Kein Soll: Die Heizung regelt selbst (Air Top: Regler am Bedienelement). Fehlerspeicher löschen geht noch nicht.

## Anschluss

Wie beim LIN-Bus ein **LIN-Transceiver** (TJA1020/TJA1021-Modul [bei Amazon](https://link.amazon/B0iOdFabL), L9637) an einer seriellen Schnittstelle:

| Transceiver | Verbindung |
|---|---|
| **LIN** | W-Bus-Leitung der Heizung (im Webasto-Schaltplan meist **blau/weiß**; dieselbe Ader wie an der Uhr bzw. am Diagnosestecker) |
| **VBAT / 12 V** | Dauerplus (abgesichert) |
| **GND** | Masse der Heizung |
| **TXD / RXD** | TX- bzw. RX-Pin am Panel/Satelliten |
| **SLP/EN** | Freigabe-Pin oder fest auf 3,3 V |

- **Kein Master-Widerstand/Jumper** am Transceiver – den Pull-up hat die Heizung.
- Eine vorhandene Uhr bzw. Telestart darf angeschlossen bleiben, sollte aber nicht gleichzeitig bedient werden.
- Kommt keine Antwort: RX und TX tauschen; im Zweifel Ader im Schaltplan der Heizung prüfen.

## Einrichten

1. **Gas/Heizung → Heizung per Kabel → Heizung: „Webasto W-Bus (Thermo Top, Air Top, Beta)“**.
2. Schnittstelle, RX, TX und ggf. Freigabe-Pin eintragen.
3. **Laufzeit je Einschalten** wählen (ab Werk 60 min). Das Panel hält die Heizung währenddessen wach (alle 10 s) –
   danach schaltet sie selbst ab.
4. Am Satelliten: Weboberfläche → **Heizung per Kabel (LIN / UART)** – gleiche Felder.

## Gut zu wissen

- Thermo Top: „Heizen“ ist Standheizen (Wasserkreislauf, Fahrzeuggebläse je nach Verkabelung), „Lüften“ schaltet nur
  das Fahrzeuggebläse (wenn verdrahtet).
- Die Befehle stammen aus der W-Bus-Beschreibung für Thermo Top V; andere Modelle können einzelne Werte anders melden.
- Protokollwissen aus libwbus (SourceForge, BSD) und [Moki38/webasto-wbus](https://github.com/Moki38/webasto-wbus)
  (MIT), eigene Umsetzung:
  [docs/protokolle/webasto_wbus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/webasto_wbus.md).

---

← Zurück zu [Heizung](Heizung)
