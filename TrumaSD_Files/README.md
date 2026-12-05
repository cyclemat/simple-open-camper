# Truma-Fehlercodes für Simple Open Camper / LIN-Werkzeug

🇩🇪 Deutsch · [🇬🇧 English](#english)

Kleine, frei nutzbare Sammlung der Truma-Fehlercodes, wie sie am Bedienteil CP plus / iNet X erscheinen (z. B. **E 517 H**). Die Texte sind **eigene Kurzbeschreibungen** nach den öffentlich zugänglichen Bedienungsanleitungen und FAQ von Truma – kein offizielles Truma-Dokument, ohne Gewähr.

- **Download:** [truma_db.json](truma_db.json) (Rechtsklick → Ziel speichern unter, oder „Download raw file“ auf GitHub)
- **Simple Open Camper (Panel):** [truma-fehler-de.txt](truma-fehler-de.txt) bzw. [truma-fehler-en.txt](truma-fehler-en.txt) auf der SD-Karte in den Ordner `panel/` kopieren – dann erklärt „Was bedeutet das?“ an der Heizung die Störung. Erzeugt aus `truma_db.json` mit `python tools/truma_fehlertexte.py --db TrumaSD_Files/truma_db.json --out TrumaSD_Files`.
- **CYD-Diagnosegerät:** `truma_db.json` ins Hauptverzeichnis der SD-Karte kopieren.
- **Online-Diagnose im Browser:** Gerät → Fehlertexte → Datei wählen.

**Anzeige am Bedienteil:** W = Warnung (Geraet laeuft weiter), E = Stoerung (Geraet stoppt, nach Beheben quittieren). Letzter Buchstabe = Geraet: H = Heizung, A = Klimaanlage, W = Warmwasser (AquaGo).

Maßgeblich ist immer die Gebrauchsanweisung des eigenen Geräts. Arbeiten an Gas- und Heizungsanlagen nur durch Fachleute. ⚠️ = Zuordnung aus den Quellen nicht eindeutig. Fehlt W/E, ist die Art in den Quellen nicht belegt.

### Combi Gas (bis 2018)

| Code | Art | Bedeutung | Abhilfe |
|---|---|---|---|
| 17 | W | Warmwasser-Betrieb, aber der Wasserbehaelter ist leer. | Heizung ausschalten und abkuehlen lassen · Boiler mit Wasser fuellen, dann neu starten |
| 18 | W | Warmluft zu heiss: Ausstroemer oder Umluftansaugung verdeckt, nicht alle Warmluftrohre angeschlossen. | Ausstroemer und Umluftansaugung freimachen · Alle Warmluftrohre anschliessen |
| 21 | – | Raumtemperaturfuehler oder sein Kabel defekt. | Kabel und Stecker pruefen · Fuehlerwiderstand messen: etwa 16,2 kOhm bei 15 Grad C, 12,6 kOhm bei 20 Grad C, 10,0 kOhm bei 25 Grad C · Fuehler tauschen |
| 24 | – | Batteriespannung wird knapp (unter 10,4 V). | Batterie laden |
| 29 | – | Kurzschluss im Heizelement des FrostControl. | Heizelement abstecken · Heizelement tauschen |
| 42 | W | Fenster ueber dem Kamin ist offen (Fensterschalter). | Fenster schliessen |
| 43 | E | Ueberspannung (ueber 16,4 V). | Batterie und Ladegeraet pruefen |
| 44 | E | Unterspannung (unter 10,0 V). | Batterie laden · Alte Batterie ggf. ersetzen |
| 45 | W | Keine 230 V fuer den Elektrobetrieb, 230-V-Sicherung defekt oder Ueberhitzungsschutz ausgeloest. | 230-V-Versorgung herstellen · 230-V-Sicherung tauschen · Hilft das nicht: Truma-Service |
| 112 | E | Kein Gas: Gasflasche leer oder Flaschen-/Schnellschlussventil zu. ⚠️ | Gasflasche pruefen bzw. tauschen · Ventile oeffnen, dann Stoerung quittieren |
| 202 | E | Kein Gas: Gasflasche leer oder Flaschen-/Absperrventil zu. ⚠️ | Gasflasche pruefen bzw. tauschen · Ventile oeffnen, dann Stoerung quittieren |
| 121 | – | Gasdruckregler vereist oder zu viel Butan in der Flasche. ⚠️ | Reglerheizung verwenden (z. B. EisEx) · Propan verwenden - Butan ist unter 10 Grad C ungeeignet |
| 211 | E | Gasdruckregler vereist oder zu viel Butan; laut Truma-FAQ auch Ventil zu oder Ueberhitzungsschutz. ⚠️ | Propan verwenden · Reglerheizung verwenden · Gasversorgung und Ventile pruefen |
| 122 | – | Verbrennungsluft-Ansaugung oder Abgasaustritt verstopft. ⚠️ | Kamin von Schneematsch, Eis oder Laub befreien |
| 212 | E | Verbrennungsluft/Abgas verstopft, Ventil zu, Gasdruckregler defekt oder Ueberhitzung. ⚠️ | Kamin freimachen · Gasventile oeffnen · Abkuehlen lassen, Wasser nachfuellen · Hilft das nicht: Gasdruckregler bzw. Elektronik vom Service pruefen lassen |
| 255 | W | Keine Verbindung zur Heizung: keine 12 V an der Heizung oder Kabel zum Bedienteil fehlt/defekt. | 12-V-Versorgung der Heizung pruefen · Verbindung Heizung - Bedienteil pruefen · Hilft das nicht: Truma-Service |

### Combi Gas (ab 2018)

| Code | Art | Bedeutung | Abhilfe |
|---|---|---|---|
| 255 | W | Keine Verbindung zur Heizung: keine 12 V an der Heizung oder Kabel zum Bedienteil fehlt/defekt. | 12-V-Versorgung der Heizung pruefen · Verbindung Heizung - Bedienteil pruefen |
| 301 | – | Ueberspannung (ueber 16,4 V). | Batterie und Ladegeraet pruefen |
| 302 | – | Unterspannung (unter 10,0 V). | Batterie laden · Alte Batterie ggf. ersetzen |
| 303 | – | Batteriespannung wird knapp (unter 10,4 V). | Batterie laden |
| 401 | – | Sommerbetrieb, aber der Wasserbehaelter ist leer. | Abkuehlen lassen · Boiler mit Wasser fuellen |
| 402 | – | Warmluft zu heiss: Ausstroemer oder Umluftansaugung verdeckt, nicht alle Warmluftrohre angeschlossen. | Ausstroemer und Umluftansaugung freimachen · Warmluftrohre pruefen |
| 407 | – | Keine 230 V oder 230-V-Sicherung defekt. | 230-V-Versorgung herstellen · 230-V-Sicherung tauschen |
| 408 | W | Mischbetrieb: kein Gas, die Heizung laeuft nur noch elektrisch. | Gasversorgung pruefen (wie bei 507/516) |
| 412 | W | Fenster ueber oder neben dem Kamin ist offen (Fensterschalter). | Fenster schliessen |
| 419 | – | Ueberhitzungsschutz des Elektroteils hat ausgeloest; im Mischbetrieb laeuft Gas weiter. | Ueberhitzungsschutz zuruecksetzen lassen · Hilft das nicht: Truma-Service |
| 507 | E | Kein Gas: Gasflasche leer. | Volle Gasflasche anschliessen, dann Stoerung quittieren |
| 516 | E | Kein Gas: Flaschen- oder Schnellschlussventil zu. | Gasversorgung pruefen, Ventile oeffnen, dann Stoerung quittieren |
| 517 | E | Gaszufuhr gestoert: Regler vereist, zu viel Butan, Verbrennungsluft/Abgas verstopft oder Gasdruckregler defekt. | Reglerheizung verwenden (z. B. EisEx) · Propan verwenden - Butan ist unter 10 Grad C ungeeignet · Kamin von Schnee, Eis oder Laub befreien · Hilft das nicht: Gasdruckregler pruefen lassen |
| 607 | – | Zu oft hintereinander quittiert - Sperre. | 15 Minuten warten, dann erneut quittieren |
| 621 | – | Raumtemperaturfuehler oder sein Kabel defekt. ⚠️ | Kabel und Stecker pruefen · Fuehlerwiderstand messen (etwa 12,6 kOhm bei 20 Grad C) · Fuehler tauschen |
| 624 | – | Kurzschluss im Heizelement des FrostControl. ⚠️ | Heizelement tauschen |

### Combi D Diesel

*Quellen beschreiben die Combi D bis 2018; fuer Geraete ab 2018 nicht bestaetigt.*

| Code | Art | Bedeutung | Abhilfe |
|---|---|---|---|
| 111 | E | Raumtemperaturfuehler oder sein Kabel defekt. | Kabel pruefen · Fuehlerwiderstand messen · Fuehler tauschen |
| 122 | E | Kein Kraftstoff: Tank leer, zu wenig im Tank oder Fahrzeug steht schraeg. | Tanken · Kraftstoffleitung wie bei der Erstinbetriebnahme befuellen |
| 131 | E | Keine Verbindung zwischen Heizung und Bedienteil. | Verbindung Heizung - Bedienteil pruefen · Hilft das nicht: Truma-Service |
| 132 | E | Kurzschluss im Heizelement des FrostControl. | Heizelement abstecken und tauschen |
| 150 | E | Warmluft zu heiss: nicht alle 4 Warmluftrohre angeschlossen, Ausstroemer oder Ansaugung verdeckt. | Alle 4 Warmluftrohre anschliessen · Ausstroemer und Ansaugung freimachen |
| 151 | E | Wasser zu heiss (Winterbetrieb bzw. leerer Wasserbehaelter - Quellen uneinig). ⚠️ | Ausschalten und abkuehlen lassen · Boiler mit Wasser fuellen · Ausstroemer und Ansaugung freimachen |
| 152 | E | Wasser zu heiss im Sommerbetrieb (meist leerer Wasserbehaelter). | Ausschalten und abkuehlen lassen · Boiler mit Wasser fuellen |
| 160 | E | Unterspannung (unter 10,2 V). | Batterie laden · Kurzfristig grosse Verbraucher aus oder Motor ca. 4 min laufen lassen · Schwache Batterie ersetzen |
| 161 | E | Ueberspannung (ueber 16,4 V). | Batterie und Ladegeraet pruefen |
| 162 | E | Fenster ueber dem Kamin ist offen (Fensterschalter). | Fenster schliessen |
| 164 | E | Keine 230 V, 230-V-Sicherung defekt oder Ueberhitzungsschutz ausgeloest. | 230-V-Versorgung herstellen · 230-V-Sicherung tauschen · Ueberhitzungsschutz zuruecksetzen lassen |
| 170 | – | Batteriespannung wird knapp (unter 11,5 V). | Verbraucher reduzieren · Batterie laden |

### VarioHeat

| Code | Art | Bedeutung | Abhilfe |
|---|---|---|---|
| 2 | E | Keine Flamme erkannt. | Gasversorgung pruefen, Ventile oeffnen · Stoerung quittieren; bleibt sie: Truma-Service |
| 16 | E | Gaszufuhr gestoert: Flasche leer, Ventil zu, zu viel Butan oder Verbrennungsluft/Abgas verstopft. | Gasflasche tauschen bzw. Ventile oeffnen · Propan verwenden · Kamin von Schnee, Eis oder Laub befreien |
| 25 | W | Ueberspannung (ueber 16,4 V). | Batterie und Ladegeraet pruefen |
| 26 | W | Unterspannung (unter 10 V). | Batterie laden · Alte Batterie ggf. ersetzen |
| 27 | W | Warmluft-Ausstroemer oder Umluftansaugung verdeckt, Endausstroemer geschlossen. | Ausstroemer und Ansaugung freimachen · Endausstroemer oeffnen |
| 29 | W | Batteriespannung wird knapp (unter 10,4 V). | Batterie laden |
| 255 | W | Keine Verbindung zur Heizung: keine 12 V an der Heizung oder Kabel zum Bedienteil fehlt/defekt. | 12-V-Versorgung pruefen · Verbindung Heizung - Bedienteil pruefen |

### AquaGo

*Abhilfe in den Quellen nicht lesbar; die Hinweise sind allgemein gehalten.*

| Code | Art | Bedeutung | Abhilfe |
|---|---|---|---|
| 1 | E | Keine Flamme nach Gasfreigabe und Zuendung (nach 3 Versuchen). | Gasversorgung pruefen, Ventile oeffnen · Bleibt der Fehler: Truma-Service |
| 2 | E | Uebertemperaturschalter offen oder abgesteckt. | Abkuehlen lassen, Stoerung quittieren · Bleibt der Fehler: Truma-Service |
| 3 | E | Abgas-Druckschalter meldet falsch (Abgasweg verstopft oder Schalter/Geblaese defekt). | Abgasweg freimachen · Bleibt der Fehler: Truma-Service |
| 4 | E | Wasser zu heiss (ueber 85 Grad C), Uebertemperaturschalter hat ausgeloest. | Abkuehlen lassen, Stoerung quittieren |
| 5 | E | Flamme zur falschen Zeit erkannt. | Truma-Service |
| 6 | E | Gasventil-Sicherheitskreis: Waerme angefordert, aber Gas nicht freigegeben. ⚠️ | Truma-Service |
| 7 | E | Interner Fehler der Brennersteuerung. | Truma-Service |
| 9 | E | Fuehler Wasser-Austrittstemperatur: Kurzschluss, unterbrochen oder unter -10 Grad C. | Bei Frost: Geraet auftauen lassen · Sonst: Truma-Service |
| 10 | E | Sicherheitskreis offen (einer der Temperatur- oder Druckschalter). ⚠️ | Truma-Service |
| 11 | E | Ueberwachung der Gasfreigabe hat ausgeloest. ⚠️ | Truma-Service |
| 12 | – | Interner Fehler. ⚠️ | Truma-Service |

### Klimaanlage (Aventa/Saphir)

| Code | Art | Bedeutung | Abhilfe |
|---|---|---|---|
| 1 | – | Raumtemperaturfuehler ausgefallen (Kurzschluss oder Kabelbruch). | Truma-Service |
| 2 | – | Innerer Vereisungsfuehler hat angesprochen. | Filter pruefen, ggf. tauschen |
| 4 | – | Aeusserer Vereisungsfuehler hat angesprochen (falls vorhanden). | Luftoeffnungen auf dem Dach von Laub und Hindernissen freihalten |
| 8 | – | IR-Empfaenger abgesteckt oder Kabel unterbrochen. | Anschluss des IR-Empfaengers pruefen · Sonst: Truma-Service |
| 17 | – | Spannungseinbruch an der 230-V-Versorgung. ⚠️ | 230-V-Versorgung pruefen · Der Verdichter startet nach etwa 3 Minuten selbst wieder |

**Quellen:**

- Q1: Truma CP plus Gebrauchsanweisung, Fehlersuchanleitung Combi Gas / Combi Diesel / Klima
- Q2: Truma CP plus Gebrauchsanweisung, Combi Gas ab Baujahr 04/2018
- Q3: Truma CP plus VarioHeat Gebrauchsanweisung, Fehlersuchanleitung VarioHeat (H) und AquaGo (W)
- Q4: truma.com FAQ (Fehler / Bedienung) und Tech-Tip 'Truma Combi Error Codes'

Ergänzungen und Korrekturen gern als Issue oder im Discord.

---

<a id="english"></a>

## English

Small, freely usable collection of Truma fault codes as shown on the CP plus / iNet X panel (e.g. **E 517 H**). The texts are **our own short descriptions** based on Truma's publicly available operating instructions and FAQ – not an official Truma document, no warranty.

- **Download:** [truma_db.json](truma_db.json)
- **Simple Open Camper (panel):** copy [truma-fehler-en.txt](truma-fehler-en.txt) or [truma-fehler-de.txt](truma-fehler-de.txt) to the `panel/` folder on the SD card – then "What does this mean?" on the heater explains the fault. Created from `truma_db.json` with `python tools/truma_fehlertexte.py --db TrumaSD_Files/truma_db.json --out TrumaSD_Files`.
- **CYD diagnostic device:** copy `truma_db.json` to the root of the SD card.
- **Online diagnostics in the browser:** Device → Fault texts → choose file.

**Panel display:** W = warning (appliance keeps running), E = fault (appliance stops, acknowledge after fixing). Last letter = appliance: H = heater, A = air conditioner, W = water heater (AquaGo).

The operating instructions of your own appliance always take precedence. Work on gas and heating systems by qualified persons only. ⚠️ = mapping not unambiguous in the sources. No W/E = type not documented.

### Combi gas (before 2018)

| Code | Type | Meaning | What to do |
|---|---|---|---|
| 17 | W | Hot-water mode, but the water container is empty. | Switch off the heater and let it cool down · Fill the boiler with water, then restart |
| 18 | W | Warm air too hot: outlets or circulating-air intake blocked, not all warm-air ducts connected. | Clear the outlets and the circulating-air intake · Connect all warm-air ducts |
| 21 | – | Room temperature sensor or its cable faulty. | Check cable and plug · Measure sensor resistance: about 16.2 kOhm at 15 deg C, 12.6 kOhm at 20 deg C, 10.0 kOhm at 25 deg C · Replace the sensor |
| 24 | – | Battery voltage getting low (below 10.4 V). | Charge the battery |
| 29 | – | Short circuit in the FrostControl heating element. | Unplug the heating element · Replace the heating element |
| 42 | W | Window above the cowl is open (window switch). | Close the window |
| 43 | E | Overvoltage (above 16.4 V). | Check battery and charger |
| 44 | E | Undervoltage (below 10.0 V). | Charge the battery · Replace an old battery if needed |
| 45 | W | No 230 V for electric mode, 230 V fuse blown or overheating protection tripped. | Restore the 230 V supply · Replace the 230 V fuse · If that does not help: Truma service |
| 112 | E | No gas: cylinder empty or cylinder/quick-acting valve closed. ⚠️ | Check or replace the gas cylinder · Open the valves, then acknowledge the fault |
| 202 | E | No gas: cylinder empty or cylinder/shut-off valve closed. ⚠️ | Check or replace the gas cylinder · Open the valves, then acknowledge the fault |
| 121 | – | Gas pressure regulator iced up or too much butane in the cylinder. ⚠️ | Use a regulator heater (e.g. EisEx) · Use propane - butane is unsuitable below 10 deg C |
| 211 | E | Gas pressure regulator iced up or too much butane; per Truma FAQ also valve closed or overheating protection. ⚠️ | Use propane · Use a regulator heater · Check gas supply and valves |
| 122 | – | Combustion-air intake or exhaust outlet blocked. ⚠️ | Clear the cowl of slush, ice or leaves |
| 212 | E | Combustion air/exhaust blocked, valve closed, gas regulator faulty or overheating. ⚠️ | Clear the cowl · Open the gas valves · Let it cool down, refill water · If that does not help: have the regulator or electronics checked by service |
| 255 | W | No connection to the heater: no 12 V at the heater or cable to the panel missing/faulty. | Check the heater's 12 V supply · Check the heater-panel connection · If that does not help: Truma service |

### Combi gas (2018+)

| Code | Type | Meaning | What to do |
|---|---|---|---|
| 255 | W | No connection to the heater: no 12 V at the heater or cable to the panel missing/faulty. | Check the heater's 12 V supply · Check the heater-panel connection |
| 301 | – | Overvoltage (above 16.4 V). | Check battery and charger |
| 302 | – | Undervoltage (below 10.0 V). | Charge the battery · Replace an old battery if needed |
| 303 | – | Battery voltage getting low (below 10.4 V). | Charge the battery |
| 401 | – | Summer mode, but the water container is empty. | Let it cool down · Fill the boiler with water |
| 402 | – | Warm air too hot: outlets or circulating-air intake blocked, not all warm-air ducts connected. | Clear the outlets and the circulating-air intake · Check the warm-air ducts |
| 407 | – | No 230 V or 230 V fuse blown. | Restore the 230 V supply · Replace the 230 V fuse |
| 408 | W | Mixed mode: no gas, the heater keeps running on electricity only. | Check the gas supply (as for 507/516) |
| 412 | W | Window above or next to the cowl is open (window switch). | Close the window |
| 419 | – | Overheating protection of the electric part tripped; in mixed mode gas keeps running. | Have the overheating protection reset · If that does not help: Truma service |
| 507 | E | No gas: cylinder empty. | Connect a full cylinder, then acknowledge the fault |
| 516 | E | No gas: cylinder or quick-acting valve closed. | Check the gas supply, open the valves, then acknowledge the fault |
| 517 | E | Gas supply disturbed: regulator iced up, too much butane, combustion air/exhaust blocked or gas regulator faulty. | Use a regulator heater (e.g. EisEx) · Use propane - butane is unsuitable below 10 deg C · Clear the cowl of snow, ice or leaves · If that does not help: have the gas regulator checked |
| 607 | – | Fault acknowledged too often in a row - lockout. | Wait 15 minutes, then acknowledge again |
| 621 | – | Room temperature sensor or its cable faulty. ⚠️ | Check cable and plug · Measure sensor resistance (about 12.6 kOhm at 20 deg C) · Replace the sensor |
| 624 | – | Short circuit in the FrostControl heating element. ⚠️ | Replace the heating element |

### Combi D diesel

| Code | Type | Meaning | What to do |
|---|---|---|---|
| 111 | E | Room temperature sensor or its cable faulty. | Check the cable · Measure sensor resistance · Replace the sensor |
| 122 | E | No fuel: tank empty, too little fuel or vehicle on a slope. | Refuel · Fill the fuel line as for first start-up |
| 131 | E | No connection between heater and panel. | Check the heater-panel connection · If that does not help: Truma service |
| 132 | E | Short circuit in the FrostControl heating element. | Unplug and replace the heating element |
| 150 | E | Warm air too hot: not all 4 warm-air ducts connected, outlets or intake blocked. | Connect all 4 warm-air ducts · Clear the outlets and the intake |
| 151 | E | Water too hot (winter mode or empty water container - sources disagree). ⚠️ | Switch off and let it cool down · Fill the boiler with water · Clear the outlets and the intake |
| 152 | E | Water too hot in summer mode (usually empty water container). | Switch off and let it cool down · Fill the boiler with water |
| 160 | E | Undervoltage (below 10.2 V). | Charge the battery · Short term: switch off big loads or run the engine for about 4 min · Replace a weak battery |
| 161 | E | Overvoltage (above 16.4 V). | Check battery and charger |
| 162 | E | Window above the cowl is open (window switch). | Close the window |
| 164 | E | No 230 V, 230 V fuse blown or overheating protection tripped. | Restore the 230 V supply · Replace the 230 V fuse · Have the overheating protection reset |
| 170 | – | Battery voltage getting low (below 11.5 V). | Reduce consumption · Charge the battery |

### VarioHeat

| Code | Type | Meaning | What to do |
|---|---|---|---|
| 2 | E | No flame detected. | Check the gas supply, open the valves · Acknowledge the fault; if it persists: Truma service |
| 16 | E | Gas supply disturbed: cylinder empty, valve closed, too much butane or combustion air/exhaust blocked. | Replace the cylinder or open the valves · Use propane · Clear the cowl of snow, ice or leaves |
| 25 | W | Overvoltage (above 16.4 V). | Check battery and charger |
| 26 | W | Undervoltage (below 10 V). | Charge the battery · Replace an old battery if needed |
| 27 | W | Warm-air outlets or circulating-air intake blocked, end outlet closed. | Clear the outlets and the intake · Open the end outlet |
| 29 | W | Battery voltage getting low (below 10.4 V). | Charge the battery |
| 255 | W | No connection to the heater: no 12 V at the heater or cable to the panel missing/faulty. | Check the 12 V supply · Check the heater-panel connection |

### AquaGo

| Code | Type | Meaning | What to do |
|---|---|---|---|
| 1 | E | No flame after gas release and ignition (after 3 attempts). | Check the gas supply, open the valves · If it persists: Truma service |
| 2 | E | Over-temperature switch open or unplugged. | Let it cool down, acknowledge the fault · If it persists: Truma service |
| 3 | E | Exhaust pressure switch reports wrongly (exhaust blocked or switch/fan faulty). | Clear the exhaust path · If it persists: Truma service |
| 4 | E | Water too hot (above 85 deg C), over-temperature switch tripped. | Let it cool down, acknowledge the fault |
| 5 | E | Flame detected at the wrong time. | Truma service |
| 6 | E | Gas valve safety circuit: heat requested but gas not released. ⚠️ | Truma service |
| 7 | E | Internal error of the burner control. | Truma service |
| 9 | E | Water outlet temperature sensor: short circuit, open or below -10 deg C. | In frost: let the appliance thaw · Otherwise: Truma service |
| 10 | E | Safety circuit open (one of the temperature or pressure switches). ⚠️ | Truma service |
| 11 | E | Gas-release monitoring tripped. ⚠️ | Truma service |
| 12 | – | Internal error. ⚠️ | Truma service |

### Air conditioner (Aventa/Saphir)

| Code | Type | Meaning | What to do |
|---|---|---|---|
| 1 | – | Room temperature sensor failed (short circuit or broken cable). | Truma service |
| 2 | – | Internal icing sensor triggered. | Check the filter, replace if needed |
| 4 | – | External icing sensor triggered (if fitted). | Keep the roof air openings free of leaves and obstacles |
| 8 | – | IR receiver unplugged or cable broken. | Check the IR receiver connection · Otherwise: Truma service |
| 17 | – | Voltage drop on the 230 V supply. ⚠️ | Check the 230 V supply · The compressor restarts by itself after about 3 minutes |

**Sources:** Truma CP plus operating instructions (Combi gas, Combi gas from 04/2018, Combi diesel, air conditioning), Truma CP plus VarioHeat operating instructions (VarioHeat, AquaGo), truma.com FAQ.

*Truma, Combi, VarioHeat, AquaGo, Aventa, Saphir, iNet and CP plus are names/trademarks of Truma Gerätetechnik GmbH & Co. KG, mentioned only to describe compatibility. This project is not affiliated with Truma.*

*Truma, Combi, VarioHeat, AquaGo, Aventa, Saphir, iNet und CP plus sind Namen bzw. Marken der Truma Gerätetechnik GmbH & Co. KG und werden nur zur Beschreibung der Kompatibilität genannt. Kein Bezug zu Truma.*
