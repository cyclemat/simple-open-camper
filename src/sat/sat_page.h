// Satellit: Weboberflaeche (eine Seite, wird direkt aus dem Flash ausgeliefert)
#pragma once
#include <pgmspace.h>

// Die Seite besteht aus Teilen; jede Firmware enthaelt nur die Karten, die sie wirklich hat (spart Flash).
// Ausgeliefert nacheinander (sat_web.cpp, SAT_PAGE_PARTS). Teile ohne Gegenstueck: siehe #if.
#include "sat_oled.h"
#include "sat_sens.h"
#include "sat_shunt.h"
#include "../lin_heat.h"   // WITH_LIN (Karte Heizung am LIN-Bus)
#include "../cibus.h"      // WITH_CIBUS (Karte Kühlschrank am CI-BUS)
#ifndef SAT_BLE_SENS
#define SAT_BLE_SENS 1
#endif
#ifndef SAT_DISPLAY
#define SAT_DISPLAY 0
#endif
#ifndef SAT_REMOTE
#define SAT_REMOTE 0
#endif
#ifndef SAT_ROUND
#define SAT_ROUND 0
#endif
#define SAT_PAGE_DP (SAT_DISPLAY || SAT_REMOTE || SAT_ROUND)
static const char SAT_PAGE_A[] PROGMEM = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PanelSat</title>
<style>
:root{--bg:#0F1317;--card:#181D22;--line:#272E36;--tx:#E8ECEF;--tx2:#9AA5B1;--ac:#3C8DFF;--ok:#5BD38A;--warn:#F3A43B;--err:#FF6A5C}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.45 system-ui,-apple-system,"Segoe UI",sans-serif}
main{max-width:760px;margin:0 auto;padding:16px}
h1{font-size:22px;margin:4px 0 2px}h2{font-size:16px;margin:0 0 10px}.sub{color:var(--tx2);margin:0 0 14px}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:16px;margin:0 0 14px}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin:0 0 14px}.chip{border:1px solid var(--line);border-radius:999px;padding:3px 10px;font-size:13px;color:var(--tx2)}
.chip.ok{color:var(--ok);border-color:#2c5a3e}.chip.err{color:var(--err);border-color:#5a2c2c}
label.f{display:block;margin:0 0 10px}label.f span{display:block;font-size:13px;color:var(--tx2);margin:0 0 4px}
input,select{width:100%;background:#0F1317;color:var(--tx);border:1px solid var(--line);border-radius:10px;padding:9px 10px;font:inherit}
input[type=checkbox]{width:auto;margin:0 8px 0 0;transform:scale(1.2)}
.row{display:flex;gap:10px;flex-wrap:wrap}.row>*{flex:1;min-width:140px}
.ck{display:flex;align-items:center;margin:6px 0}
button{background:#232A31;color:var(--tx);border:1px solid var(--line);border-radius:10px;padding:8px 14px;font:inherit;cursor:pointer}
button.p{background:var(--ac);border-color:var(--ac);color:#fff}button.d{color:var(--err)}button:disabled{opacity:.5;cursor:default}
.dev{border-top:1px solid var(--line);padding:10px 0;display:flex;gap:10px;flex-wrap:wrap;align-items:center}
.dev:first-child{border-top:0}.dev .t{flex:1;min-width:180px}.dev .v{color:var(--tx2);font-size:13px}
.hint{color:var(--tx2);font-size:13px;margin:6px 0 10px}.mono{font-family:ui-monospace,monospace}
.io{border:1px solid var(--line);border-radius:12px;padding:12px;margin:0 0 10px}.ioh{display:flex;gap:10px;align-items:center;margin:0 0 8px}.ioh b{flex:1}
.live{color:var(--tx2);font-size:13px}.sec{margin:16px 0 8px;font-size:15px}.pr{display:flex;gap:8px;align-items:flex-end;flex-wrap:wrap}.pr>*{flex:1;min-width:110px}
.pr .lbl{flex:none;width:70px;padding-bottom:18px;color:var(--tx2);font-size:13px}button.s{padding:5px 10px;font-size:13px}
#toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:#232A31;border:1px solid var(--line);border-radius:12px;padding:10px 16px;display:none;max-width:90%}
.dpp{margin:0 0 14px}.dph{display:flex;align-items:center;gap:8px;margin:0 0 6px}.dph b{flex:1}.dph select{width:auto;padding:4px 8px}
.scr{width:100%;max-width:320px;aspect-ratio:4/3;background:#000;border-radius:10px;padding:5px;display:grid;gap:5px}
.scr.n1{grid-template:1fr/1fr}.scr.n2{grid-template:1fr 1fr/1fr}.scr.n4{grid-template:1fr 1fr/1fr 1fr}
.tl{background:#1E252C;border:1px solid var(--line);border-radius:9px;padding:6px 9px;overflow:hidden;cursor:pointer;display:flex;flex-direction:column;justify-content:space-between;min-width:0;user-select:none;-webkit-user-select:none}
.tl .tn{font-size:12px;color:var(--tx2);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.tl .tv{font-size:15px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.scr.n1 .tv{font-size:30px}.scr.n2 .tv{font-size:21px}.scr.n1 .tn{font-size:14px}
.tl.sel{border-color:var(--ac);box-shadow:0 0 0 2px var(--ac)}.tl.em{background:transparent;border-style:dashed}.tl.ov{border-color:var(--ok)}
</style></head><body><main>
<h1 id="hName">PanelSat</h1><p class="sub" id="hSub">…</p>
<div class="chips" id="chips"></div>

<div class="card" id="authCard" style="display:none"><h2 id="authT">Anmelden</h2><p class="hint" id="authH"></p>
<div id="pwSetup"><label class="f"><span>Standardpasswort (steht in der Anleitung)</span><input id="pOld" type="password" autocomplete="current-password"></label>
<label class="f"><span>Neues Passwort (mindestens 8 Zeichen)</span><input id="pNew" type="password" autocomplete="new-password"></label>
<label class="f"><span>Neues Passwort wiederholen</span><input id="pNew2" type="password" autocomplete="new-password"></label></div>
<div id="pwLogin"><label class="f"><span>Passwort</span><input id="pLogin" type="password" autocomplete="current-password"></label></div>
<div class="row"><button class="p" id="bAuth" style="flex:none">Weiter</button></div></div>
<div id="app" style="display:none">

<div class="card"><h2>Satellit</h2>
<div class="row"><label class="f"><span>Name</span><input id="cName" maxlength="32"></label>
<label class="f"><span>Kennung (Teil der Topics)</span><input id="cId" maxlength="32" class="mono"></label></div>
<h2 style="margin-top:6px">WLAN</h2>
<div class="row"><label class="f"><span>Netzname (SSID)</span><input id="cSsid" maxlength="32"></label>
<label class="f"><span>Passwort</span><input id="cWpass" type="password" maxlength="64" placeholder="unverändert"></label></div>
<label class="ck" id="cAntRow" style="display:none"><input type="checkbox" id="cAnt">Externe Antenne an der IPEX-Buchse (nur Waveshare ESP32-C5-Zero, GPIO 26) – aus = Antenne auf der Platine</label>
<div id="netList"></div>
<div class="row" style="flex:none"><button id="bScanW" style="flex:none">Netze suchen</button></div>
<p class="hint">Ohne WLAN-Verbindung öffnet der Satellit nach 30 s das Einrichtungs-WLAN „SOC-Satellite-…“, die Einstellungsseite erscheint dann von selbst (sonst http://4.3.2.1/).</p>
<h2 style="margin-top:14px">Einrichtungs-WLAN</h2>
<p class="hint">Das eigene WLAN „<span class="apSsid">…</span>“ zum Einrichten (öffnet sich, wenn keine WLAN-Verbindung besteht). Sein WLAN-Passwort ist unabhängig vom Zugangspasswort dieser Seite.</p>
<label class="ck"><input type="checkbox" id="apOn">Mit WLAN-Passwort schützen (ab Werk: <b>panelsat</b>)</label>
<div class="row" id="apPwRow"><label class="f"><span>WLAN-Passwort (mindestens 8 Zeichen)</span><input id="apPw" type="password" maxlength="63" placeholder="unverändert" autocomplete="new-password"></label></div>
<p class="hint" id="apOpenHint" style="display:none">Ohne WLAN-Passwort kann sich jeder in der Nähe mit dem Einrichtungs-WLAN verbinden – Einstellungen ändern geht trotzdem nur mit dem Zugangspasswort.</p>
<div class="row"><button id="bApSave" style="flex:none">WLAN-Passwort speichern</button><button id="bPw" style="flex:none">Zugangspasswort ändern</button></div>
<p class="hint">Notfall: 3× kurz hintereinander aus- und einschalten (je unter 10 s) öffnet das Einrichtungs-WLAN sofort, 5× setzt WLAN-Verbindung, Zugangspasswort und WLAN-Passwort zurück (beide wieder <b>panelsat</b>).</p>

<h2 style="margin-top:14px">Wege zum Panel</h2>
<label class="ck"><input type="checkbox" id="mMqtt">MQTT-Broker (auch Home Assistant)</label>
<div id="mqttBox" style="margin-left:28px">
<div class="row"><label class="f"><span>Broker</span><input id="qHost" placeholder="192.168.1.20"></label>
<label class="f" style="flex:.4"><span>Port</span><input id="qPort" type="number" min="1" max="65535"></label></div>
<div class="row"><label class="f"><span>Benutzer</span><input id="qUser" autocomplete="off"></label>
<label class="f"><span>Passwort</span><input id="qPass" type="password" placeholder="unverändert" autocomplete="off"></label></div>
<div class="row"><label class="f"><span>Basis-Topic</span><input id="qBase" class="mono"></label>
<label class="f"><span>Home-Assistant-Präfix</span><input id="qHa" class="mono"></label></div>
<label class="ck"><input type="checkbox" id="qHaOn">Home-Assistant-Discovery (Sensoren erscheinen automatisch in HA)</label>
</div>
<label class="ck"><input type="checkbox" id="mUdp">UDP direkt ans Panel (im WLAN, ohne Broker)</label>
<div id="udpBox" style="margin-left:28px"><label class="f"><span>Panel-IP (leer = an alle im Netz)</span><input id="uIp" placeholder="leer = Broadcast" class="mono"></label></div>
<label class="ck"><input type="checkbox" id="mRs">RS485-Kabel zum Panel (Beta, ohne WLAN)</label>
<div id="rsBox" style="margin-left:28px">
<div class="row"><label class="f"><span>Schnittstelle</span><select id="rsUart"></select></label><label class="f"><span>Baudrate</span><select id="rsBaud"><option>9600</option><option>19200</option><option>38400</option><option>57600</option><option>115200</option></select></label></div>
<div class="row"><label class="f"><span>RX (GPIO)</span><input id="rsRx" type="number" min="-1" max="48"></label><label class="f"><span>TX (GPIO)</span><input id="rsTx" type="number" min="-1" max="48"></label><label class="f"><span>Richtung DE (GPIO, -1 = keiner)</span><input id="rsDe" type="number" min="-1" max="48"></label></div>
<p class="hint">RS485-Wandler an RX/TX des Satelliten, A und B an den Bus zum Panel. Wandler mit automatischer Umschaltung brauchen keinen DE-Pin. Am Panel unter Einstellungen → RS485 den Modus „Satelliten“ einschalten – der Satellit wird dort von selbst gefunden. <span id="rsStat"></span></p>
</div>
<div id="bleBox"><label class="f"><span>Satelliten-Passwort (wie im Panel unter Einstellungen → Geräte → Satelliten, verschlüsselt die Pakete)</span><input id="sBlePw" maxlength="32" autocomplete="off"></label>
<p class="hint" id="bleName"></p></div>

<h2 style="margin-top:14px" id="bleH">Bluetooth-Geräte auswerten</h2>
<label class="ck"><input type="checkbox" id="pTruma">Truma LevelControl</label>
<label class="ck"><input type="checkbox" id="pMopeka">Mopeka</label>
<label class="ck"><input type="checkbox" id="pVictron">Victron (Instant Readout)</label>
<label class="ck" id="pHymerL" style="display:none"><input type="checkbox" id="pHymer">Hymer Connect (SCU im Fahrzeug)</label>
<label class="ck" id="pBmsL" style="display:none"><input type="checkbox" id="pBms">Akkus, Power Stations, Heizung, Kühlbox, Sensoren</label>
<div class="row" style="margin-top:10px"><button class="p" id="bSave" style="flex:none">Speichern</button></div>
</div>

<div class="card" id="ioCard"><h2>Anschlüsse (GPIO)</h2>
<p class="hint">Hier legst du fest, was an den Pins des Satelliten hängt. Die Werte gehen auf denselben Wegen ans Panel wie die Bluetooth-Geräte (MQTT mit Home Assistant, UDP, Bluetooth).</p>
<div class="row"><label class="f"><span>Sensoren abfragen alle … Sekunden</span><input id="ioInt" type="number" min="2" max="3600"></label>
<label class="f"><span>Tanksonden abfragen alle … Sekunden</span><input id="ioTInt" type="number" min="2" max="65535"></label></div>
<div id="ioBody"><p class="hint">Lädt …</p></div>
<div class="row" style="margin-top:10px"><button class="p" id="bIoSave" style="flex:none">Belegung speichern</button><button id="bIoTank" style="flex:none">Tanks jetzt messen</button></div>
</div>
)HTML";
#if SAT_SENS
static const char SAT_PAGE_SN_CARD[] PROGMEM = R"HTML(<div class="card" id="snCard" style="display:none"><h2>Weitere Sensoren</h2>
<p class="hint">Klima (BME280, SHT, AHT20, DHT22, CO₂), Strom (INA219/226), genaue Spannungen (ADS1115, 4 Kanäle – die Analogeingänge des ESP32 sind ungenau), Gewicht (HX711, z. B. Gasflasche), Durchfluss und Tanks (Ultraschall, Schwimmer mit Widerstandsgeber, Schwimmerschalter). Jeder Wert erscheint als eigene Kachel – der Name steht davor (z. B. „Bad Temperatur“). Tanks erscheinen als Tank mit %.</p>
<div id="snBus"></div><div id="snBody"></div>
<div class="row" style="margin-top:8px"><button id="bSnAdd" style="flex:none">+ Sensor</button><button id="bSnSave" style="flex:none">Speichern</button></div></div>)HTML";
#endif
#if !SAT_BLE_SENS
// Firmware ohne Bluetooth-Sensoren: Karten bleiben im Dokument (das Skript greift darauf zu), sind aber unsichtbar
static const char SAT_PAGE_NOBLE[] PROGMEM = R"HTML(<style>#trCard,#moCard,#viCard,#hyCard,#pHymerL,label:has(#pTruma),label:has(#pMopeka),label:has(#pVictron){display:none!important}</style>)HTML";
#endif
#if SAT_SHUNT
static const char SAT_PAGE_SH_CARD[] PROGMEM = R"HTML(<div class="card" id="shCard" style="display:none"><h2>SmartShunt</h2>
<p class="hint">Batteriewächter mit INA228 und externem Shunt (Kelvin-Leitungen direkt an die Messschrauben). Strom + = Laden, − = Entladen. Keine Schutzfunktion – Sicherungen und BMS bleiben nötig.</p>
<div id="shLive" class="hint"></div>
<div class="row"><label class="ck"><input type="checkbox" id="shOn">SmartShunt an</label></div>
<div class="row"><label class="f"><span>I²C SDA (GPIO)</span><input id="shSda" type="number" min="0" max="48"></label><label class="f"><span>I²C SCL (GPIO)</span><input id="shScl" type="number" min="0" max="48"></label><label class="f"><span>Adresse</span><input id="shAddr" placeholder="0x40"></label></div>
<div class="row"><label class="f"><span>Shunt Nennstrom (A)</span><input id="shA" type="number" step="1"></label><label class="f"><span>Shunt Nennspannung (mV)</span><input id="shMv" type="number" step="1"></label><label class="ck"><input type="checkbox" id="shInv">Strom umkehren</label></div>
<div class="row"><label class="f"><span>Kapazität (Ah)</span><input id="shCap" type="number" step="1"></label><label class="f"><span>Bezugszeit (h, z. B. 20 = C20)</span><input id="shRh" type="number" step="1"></label><label class="f"><span>Entladeboden (%)</span><input id="shFloor" type="number" step="1"></label></div>
<div class="row"><label class="f"><span>Ladespannung „voll“ (V)</span><input id="shCv" type="number" step="0.01"></label><label class="f"><span>Schweifstrom (% der Kapazität)</span><input id="shTail" type="number" step="0.1"></label><label class="f"><span>Erkennungszeit (min)</span><input id="shDet" type="number" step="1"></label><label class="ck"><input type="checkbox" id="shAuto">Automatisch auf 100 %</label></div>
<div class="row"><label class="f"><span>Peukert-Exponent</span><input id="shPk" type="number" step="0.01"></label><label class="f"><span>Ladewirkungsgrad (%)</span><input id="shCef" type="number" step="1"></label><label class="f"><span>Stromschwelle (A)</span><input id="shThr" type="number" step="0.01"></label><label class="f"><span>Restzeit-Mittel (min)</span><input id="shTtg" type="number" step="1"></label></div>
<div class="row"><label class="f"><span>Alarm Ladezustand unter (%) – 0 = aus</span><input id="shAlS" type="number" step="1"></label><label class="f"><span>… aus ab (%)</span><input id="shAlSc" type="number" step="1"></label><label class="f"><span>Alarm unter (V) – 0 = aus</span><input id="shAlLo" type="number" step="0.1"></label><label class="f"><span>Alarm über (V) – 0 = aus</span><input id="shAlHi" type="number" step="0.1"></label></div>
<details><summary class="hint">VE.Direct (an Victron GX)</summary><p class="hint">Sendet die Werte wie ein Victron-Batteriewächter (VE.Direct-Text, 19200 Baud) an einem Pin – z. B. über einen Pegelwandler bzw. galvanisch getrennt an den VE.Direct-Anschluss eines GX. Ab Werk mit unserer eigenen Kennung 0xA38F. Der GX erkennt Geräte an der Produkt-ID; wer möchte, trägt selbst eine ein (Victron: SmartShunt 500 A 0xA389, 1000 A 0xA38A, 2000 A 0xA38B, BMV-712 0xA381) – auf eigene Verantwortung. Leer = eigene Kennung. Nur Senden (kein HEX-Protokoll).</p>
<div class="row"><label class="ck"><input type="checkbox" id="shVd">VE.Direct senden</label><label class="f"><span>TX (GPIO)</span><input id="shVtx" type="number" min="-1" max="48"></label><label class="f"><span>RX (GPIO, -1 = keiner)</span><input id="shVrx" type="number" min="-1" max="48"></label><label class="f"><span>Produkt-ID</span><input id="shPid" placeholder="0xA38F"></label></div></details>
<details><summary class="hint">Kalibrierung</summary><div class="row"><label class="f"><span>Strom-Offset (A)</span><input id="shIo" type="number" step="0.001"></label><label class="f"><span>Strom-Faktor</span><input id="shIg" type="number" step="0.0001"></label><label class="f"><span>Spannungs-Offset (V)</span><input id="shVo" type="number" step="0.001"></label><label class="f"><span>Spannungs-Faktor</span><input id="shVg" type="number" step="0.0001"></label></div></details>
<div class="row" style="margin-top:8px"><button class="p" id="bShSave" style="flex:none">Speichern</button><button id="bShSync" style="flex:none">Auf 100 % setzen</button><button id="bShSoc" style="flex:none">Ladezustand setzen …</button><button id="bShZero" style="flex:none">Nullpunkt abgleichen</button><button class="d" id="bShHist" style="flex:none">Historie löschen</button></div>
<div id="shHist" class="hint" style="margin-top:8px"></div></div>)HTML";
#endif
static const char SAT_PAGE_B[] PROGMEM = R"HTML(<div class="card" id="trCard"><h2>Truma LevelControl</h2><div id="trList"></div>
<div class="row" style="margin-top:8px"><label class="f" style="flex:none;width:200px"><span>Messen alle … Minuten</span><input id="trInt" type="number" min="1" max="1440"></label></div>
<div class="row"><button id="bTrScan" style="flex:none">Sensoren suchen</button><button id="bTrMeasure" style="flex:none">Jetzt messen</button></div>
<div id="trFound"></div></div>

<div class="card" id="moCard"><h2>Mopeka</h2><div id="moList"></div>
<div class="row" style="margin-top:8px"><button id="bMoScan" style="flex:none">Sensoren suchen</button></div>
<div id="moFound"></div></div>

<div class="card" id="viCard"><h2>Victron</h2>
<p class="hint">Pro Gerät den Schlüssel aus VictronConnect: Einstellungen → Produktinfo → Instant Readout → Details anzeigen.</p>
<div id="viList"></div>
<div class="row" style="margin-top:8px"><button id="bViScan" style="flex:none">Geräte suchen</button></div>
<div id="viFound"></div></div>

<div class="card" id="hyCard" style="display:none"><h2>Hymer Connect</h2>
<p class="hint">Liest Licht, Batterie, Tanks und Schalter direkt von der SCU im Hymer (bzw. Bürstner, Dethleffs, Eriba, LMC …) – ohne Cloud. Koppeln: hier „Koppeln“ drücken, dann am Bedienteil im Fahrzeug „CONNECTION“ drücken (3 Minuten Zeit). Die Werte gehen wie die anderen Anschlüsse ans Panel.</p>
<p class="hint" id="hyStatus"></p>
<div id="hyList"></div>
<div class="row" style="margin-top:8px"><button id="bHyPair" style="flex:none">Koppeln</button><button class="d" id="bHyForget" style="flex:none">Kopplung lösen</button></div></div>
)HTML";
#if SAT_PAGE_DP
static const char SAT_PAGE_DP_CARD[] PROGMEM = R"HTML(<div class="card" id="rdCard" style="display:none"><h2>Kacheln vom Hauptpanel</h2>
<p class="hint">Welche Kacheln dieses Display zeigt. „Geräteliste holen“ fragt das Hauptpanel nach allen Kacheln – die Liste wird hier nicht gespeichert, gemerkt wird nur deine Auswahl (im Hauptpanel). Anordnen auf Seiten: Karte „Display“ darunter.</p>
<div class="row"><button id="bRdLoad" style="flex:none">Geräteliste vom Hauptpanel holen</button></div>
<div id="rdList"></div>
<div class="row" id="rdSaveRow" style="display:none;margin-top:8px"><button class="p" id="bRdSave" style="flex:none">Auswahl speichern</button></div></div>

<div class="card" id="dpCard" style="display:none"><h2>Display</h2>
<p class="hint">Welche Werte das Display zeigt, in welcher Reihenfolge und unter welchem Namen. Neue Geräte erscheinen automatisch hinten.</p>
<p class="hint">Vorschau des Displays. Kachel antippen, dann den Zielplatz antippen (belegt = tauschen, frei = verschieben) – am PC auch ziehen. Je Seite 1, 2 oder 4 Kacheln, weitere Seiten mit „+ Seite hinzufügen“. Erst „Speichern“ übernimmt es aufs Display.</p>
<div id="dpEd"></div><div id="dpSel"></div><div id="dpHid"></div>
<div class="row" style="margin-top:10px">
<label class="f"><span>Kacheln je Seite für neue Seiten</span><select id="dpPer"><option value="4">4 (2 × 2)</option><option value="2">2 (groß)</option><option value="1">1 (ganzer Bildschirm)</option></select></label>
<label class="f"><span>Helligkeit</span><input type="range" id="dpBright" min="20" max="255"></label>
<label class="f" id="dpLedL" style="display:none"><span>LED-Ampel auf der Rückseite</span><select id="dpLed"></select></label>
<label class="f" id="dpSvL" style="display:none"><span>Nach der Dimm-Zeit</span><select id="dpSv"><option value="0">nur abdunkeln</option><option value="1">Uhr zeigen (Zeit vom Hauptpanel)</option></select></label>
<label class="f"><span>Dimmen nach</span><select id="dpDim"><option value="1">1 Minute</option><option value="2">2 Minuten</option><option value="5">5 Minuten</option><option value="10">10 Minuten</option><option value="0">nie</option></select></label>
<label class="ck"><input type="checkbox" id="dpAuto">Helligkeit automatisch (Lichtsensor vorne am Display)</label>
<label class="f"><span>Helligkeit bei Dunkelheit</span><input type="range" id="dpNight" min="5" max="255"></label>
<label class="f"><span>Dunkel ab Messwert</span><input type="number" id="dpThr" min="1" max="4095"></label>
<p class="hint"><span id="ldrNow">Lichtsensor: …</span> Größerer Wert = dunkler. Zum Einstellen: Raum abdunkeln, Wert ablesen und etwas darunter als Grenze eintragen.</p>
</div>
<div class="row" style="margin-top:8px"><button id="bDpSave" style="flex:none">Speichern</button></div></div>
)HTML";
#endif
#if SAT_OLED
static const char SAT_PAGE_OL_CARD[] PROGMEM = R"HTML(<div class="card" id="olCard" style="display:none"><h2>OLED</h2>
<p class="hint">Was das kleine Display zeigt. <b>Automatisch</b>: mit Lagesensor (MPU-6050) die Wasserwaage in zwei Richtungen, sonst alle Sensoren nacheinander, ohne Sensor Name und Adresse des Satelliten. Der MPU-6050 hängt am selben I²C wie das OLED (SDA GPIO <span id="olSda"></span>, SCL GPIO <span id="olScl"></span>). Läuft die Blase falsch herum: unter Anschlüsse beim MPU-6050 die Achsen tauschen bzw. umkehren.</p>
<p class="hint" id="olMiss" style="display:none;color:#e5534b">Das OLED antwortet nicht – Anschluss bzw. Board prüfen.</p>
<div class="row">
<label class="f"><span>Anzeige</span><select id="olSrc"></select></label>
<label class="f"><span>Helligkeit (Kontrast)</span><input type="range" id="olCon" min="1" max="255"></label>
</div>
<label class="ck"><input type="checkbox" id="olOn">Display an</label>
<label class="ck"><input type="checkbox" id="olRot">Um 180° drehen</label>
<div class="row" style="margin-top:8px"><button id="bOlSave" style="flex:none">Speichern</button></div></div>)HTML";
#endif
static const char SAT_PAGE_C[] PROGMEM = R"HTML(<div class="card" id="dbCard" style="display:none"><h2>Fehlersuche (Debug-Log)</h2>
<label class="ck"><input type="checkbox" id="dbOn">Debug-Log mitschreiben</label>
<p class="hint" id="dbInfo"></p>
<div class="row" id="dbBtns" style="display:none"><button id="bDbView" style="flex:none">Log ansehen</button><a href="/api/dbglog?ring=1" download="log-arbeitsspeicher.txt" style="align-self:center">Arbeitsspeicher herunterladen</a></div>
<pre id="dbPre" class="mono" style="display:none;max-height:50vh;overflow:auto;font-size:11px;line-height:1.35;white-space:pre-wrap;word-break:break-word;background:var(--bg);border:1px solid var(--line);border-radius:10px;padding:8px;margin:8px 0"></pre>
<div id="dbFiles"></div></div>
<div class="card"><h2>Firmware</h2>
<p class="hint" id="fwInfo"></p>
<div id="updRow" style="display:none"><p class="hint">Update: „Update-Modus starten“ – das Gerät startet in den kleinen Updater (gleiche Adresse, gleiches Passwort). Dort die neue Firmware hochladen; danach startet sie von selbst. Hier unten lässt sich nur der Updater selbst erneuern (max. 1 MB).</p>
<div class="row"><button id="bUpd" style="flex:none">Update-Modus starten</button></div></div>
<p class="hint" id="usbOnly" style="display:none">Update nur per USB: im <a href="https://cyclemat.github.io/simple-open-camper/flasher/" target="_blank">Online-Flasher</a> „Nur Firmware“ wählen – die Einstellungen bleiben. (Seit 0.2.27 nutzt die Firmware den ganzen Speicher, für ein Update über WLAN ist kein Platz mehr.) / Update via USB only: choose "Firmware only" in the online flasher – settings stay.</p>
<div class="row"><span id="fwUp" style="display:contents"><input type="file" id="fwFile" accept=".bin"><button id="bFw" style="flex:none">Hochladen</button></span><button id="bReboot" style="flex:none">Neu starten</button></div>
</div>
</div>
</main><div id="toast"></div>
<script>
const $=s=>document.querySelector(s);let S=null,loaded=false;
const esc=s=>String(s==null?'':s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
function toast(t,err){const e=$('#toast');e.textContent=t;e.style.display='block';e.style.color=err?'var(--err)':'';clearTimeout(e._t);e._t=setTimeout(()=>e.style.display='none',3500)}
async function post(u,d){const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d)});const j=await r.json().catch(()=>({}));if(!r.ok)throw new Error(j.error||r.statusText);return j}
const act=(u,d,msg)=>post(u,d).then(()=>{if(msg)toast(msg);load()}).catch(e=>toast(e.message,true));
const age=s=>s==null||s<0?'noch nichts':s<60?'gerade eben':s<3600?'vor '+Math.round(s/60)+' Min.':'vor '+Math.round(s/3600)+' Std.';
const sig=r=>r>-65?'stark':r>-80?'mittel':'schwach';
const num=(v,d,u)=>v==null?'–':v.toFixed(d).replace('.',',')+' '+u;
function fill(){
 $('#cName').value=S.name;$('#cId').value=S.id;$('#cSsid').value=S.wifi.ssid;if('ant' in S.wifi){$('#cAntRow').style.display='';$('#cAnt').checked=S.wifi.ant}
 $('#mMqtt').checked=S.modes.mqtt;$('#mUdp').checked=S.modes.udp;
 if(S.rs485){$('#mRs').checked=!!S.modes.rs485;const u=$('#rsUart');u.innerHTML='';for(let i=1;i<S.rs485.uarts;i++)u.add(new Option('UART'+i,i));u.value=S.rs485.uart;
  $('#rsBaud').value=S.rs485.baud;$('#rsRx').value=S.rs485.rx;$('#rsTx').value=S.rs485.tx;$('#rsDe').value=S.rs485.de}
 $('#qHost').value=S.mqtt.host;$('#qPort').value=S.mqtt.port;$('#qUser').value=S.mqtt.user;$('#qBase').value=S.mqtt.base;
 $('#qHa').value=S.mqtt.ha_prefix;$('#qHaOn').checked=S.mqtt.ha;$('#qPass').placeholder=S.mqtt.has_pass?'unverändert':'kein Passwort';
 $('#uIp').value=S.udp_target;$('#sBlePw').value=S.ble_pw;$('#pTruma').checked=S.ble.truma;$('#pMopeka').checked=S.ble.mopeka;$('#pVictron').checked=S.ble.victron;if('hymer' in S.ble){$('#pHymerL').style.display='';$('#pHymer').checked=S.ble.hymer}if('bms' in S.ble){$('#pBmsL').style.display='';$('#pBms').checked=S.ble.bms}
 $('#trInt').value=S.truma.interval;boxes();
}
function boxes(){$('#mqttBox').style.display=$('#mMqtt').checked?'':'none';$('#udpBox').style.display=$('#mUdp').checked?'':'none';$('#rsBox').style.display=$('#mRs').checked?'':'none'}
function render(){
 $('#hName').textContent=S.name;document.title=S.name+' – PanelSat';
 $('#hSub').textContent='Kennung '+S.id+(S.wifi.ip?' · '+S.wifi.ip:'');
 const c=[];c.push(S.wifi.connected?['ok','WLAN '+S.wifi.ssid+' ('+S.wifi.rssi+' dBm)']:['err',S.wifi.ssid?'WLAN getrennt':'kein WLAN eingerichtet']);
 if(S.wifi.ap)c.push(['','Einrichtungs-WLAN '+S.wifi.ap_ssid]);
 if(S.modes.mqtt)c.push([S.mqtt.connected?'ok':'err','MQTT: '+S.mqtt.status]);
 if(S.modes.udp&&!S.remote)c.push(['ok','UDP: '+S.udp_sent+' Pakete']);
 if(S.modes.rs485&&S.rs485){c.push([S.rs485.connected?'ok':'err','RS485: '+S.rs485.status]);const rs=$('#rsStat');if(rs)rs.textContent='Status: '+S.rs485.status+'.'}
 if(S.remote){c.push([/^verbunden/.test(S.rd)?'ok':'err','Hauptpanel: '+S.rd]);$('#rdCard').style.display='';
  ['#ioCard','#trCard','#moCard','#viCard','#bleH'].forEach(s=>{const e=$(s);if(e)e.style.display='none'});
  ['#pTruma','#pMopeka','#pVictron','#mUdp'].forEach(s=>{const e=$(s);if(e)e.closest('label').style.display='none'});
  const ub=$('#udpBox');if(ub){ub.style.marginLeft='0';const sp=ub.querySelector('span');if(sp)sp.textContent='IP des Hauptpanels (wird beim Anlernen eingetragen und automatisch nachgeführt)'}}

 $('#chips').innerHTML=c.map(x=>`<span class="chip ${x[0]}">${esc(x[1])}</span>`).join('');
 $('#bleName').textContent='Per Bluetooth heißt dieser Satellit „'+S.ble_name+'“. Das Panel nimmt ihn automatisch auf, wenn das Passwort passt.';
 $('#fwInfo').textContent='Version '+S.fw+(S.chip?' ('+S.chip+')':'')+', freier Speicher '+Math.round(S.heap/1024)+' KB, läuft seit '+Math.round(S.uptime/60)+' Min.'+(S.upd_slot?(S.upd_ok?' · Updater vorhanden':' · Updater fehlt (einmal per USB aufspielen)'):'');$('#updRow').style.display=S.upd_slot?'':'none';$('#bUpd').disabled=!S.upd_ok;$('#usbOnly').style.display=S.ota===false?'':'none';$('#fwUp').style.display=S.ota===false?'none':'contents';
 if(document.activeElement&&document.activeElement.closest('.card')&&document.activeElement.closest('#trList,#moList,#viList'))return;
 const T=S.truma;
 $('#trList').innerHTML=T.sensors.length?T.sensors.map(x=>`<div class="dev"><div class="t"><input value="${esc(x.name)}" data-trn="${x.mac}" maxlength="32">
  <div class="v">${x.has?x.percent+' % · '+num(x.kg,1,'kg')+' · Akku '+x.battery+' % · '+age(x.age):esc(x.status)}${x.busy?' · misst …':''} · <span class="mono">${x.mac}</span></div></div>
  <button data-trm="${x.mac}">Messen</button><button class="d" data-trr="${x.mac}">Entfernen</button></div>`).join(''):'<p class="hint">Noch kein Sensor eingerichtet.</p>';
 $('#bTrScan').disabled=T.scanning||T.sensors.length>=T.max;$('#bTrScan').textContent=T.scanning?'Suche läuft …':'Sensoren suchen';
 $('#trFound').innerHTML=T.scanning||T.found.length?'<h2 style="margin-top:12px">Gefunden</h2>'+(T.found.length?T.found.map((f,i)=>`<div class="dev"><div class="t mono">${f.mac}<div class="v">Signal ${sig(f.rssi)}${f.configured?', eingerichtet':''}</div></div><button data-tra="${i}" ${f.configured?'disabled':''}>Hinzufügen</button></div>`).join(''):'<p class="hint">Noch nichts gefunden …</p>'):'';
 const M=S.mopeka;
 $('#moList').innerHTML=M.sensors.length?M.sensors.map(x=>`<div class="dev"><div class="t"><input value="${esc(x.name)}" data-mon="${x.mac}" maxlength="32">
  <div class="v">${esc(x.model)} · ${x.has?x.percent+' % · '+x.mm+' mm'+(x.capacity>0?' · '+num(x.amount,1,x.unit):''):esc(x.status)} · Akku ${x.battery} % · <span class="mono">${x.mac}</span></div></div>
  <select data-mot="${x.mac}">${M.tanks.map((t,i)=>`<option value="${i}" ${i===x.tank?'selected':''}>${esc(t)}</option>`).join('')}${x.tank===255?'<option selected value="255">eigene Werte</option>':''}</select>
  <button class="d" data-mor="${x.mac}">Entfernen</button></div>`).join(''):'<p class="hint">Noch kein Sensor eingerichtet.</p>';
 $('#bMoScan').disabled=M.scanning||M.sensors.length>=M.max;$('#bMoScan').textContent=M.scanning?'Suche läuft … (Taste am Sensor drücken)':'Sensoren suchen';
 $('#moFound').innerHTML=M.scanning||M.found.length?'<h2 style="margin-top:12px">Gefunden</h2>'+(M.found.length?M.found.map((f,i)=>`<div class="dev"><div class="t">${esc(f.model)} <span class="mono">${f.mac}</span><div class="v">Signal ${sig(f.rssi)}${f.button?', Taste gedrückt':''}${f.configured?', eingerichtet':''}</div></div><button data-moa="${i}" ${f.configured?'disabled':''}>Hinzufügen</button></div>`).join(''):'<p class="hint">Noch nichts gefunden …</p>'):'';
 const H=S.hymer;$('#hyCard').style.display=H&&S.ble.hymer?'':'none';
 if(H){$('#hyStatus').textContent=(H.connected?'Verbunden':H.paired?'Gekoppelt':'Nicht gekoppelt')+' – '+H.status;
  $('#hyList').innerHTML=H.values.length?H.values.map(x=>`<div class="dev"><div class="t">${esc(x.name)}<div class="v">${x.on!=null?(x.on?(x.switch||x.onoff?'An':'zu'):(x.switch||x.onoff?'Aus':'offen')):x.value!=null?num(x.value,x.unit==='%'?0:2,x.unit):'–'}</div></div>${x.switch?`<button data-hys="${x.id}" data-on="${x.on?0:1}">${x.on?'Aus':'An'}</button>`:''}</div>`).join(''):'<p class="hint">Noch keine Werte.</p>';
  $('#bHyPair').disabled=H.pairing;$('#bHyPair').textContent=H.pairing?'Kopplung läuft … (CONNECTION drücken)':H.paired?'Neu koppeln':'Koppeln';$('#bHyForget').style.display=H.paired?'':'none'}
 const V=S.victron;
 $('#viList').innerHTML=V.devices.length?V.devices.map(x=>`<div class="dev"><div class="t"><input value="${esc(x.name)}" data-vin="${x.mac}" maxlength="32">
  <div class="v">${esc(x.kind_text)} · ${x.has?[x.pv!=null?num(x.pv,0,'W'):'',x.soc!=null?num(x.soc,0,'%'):'',num(x.v,2,'V'),num(x.i,1,'A'),x.state_text||''].filter(Boolean).join(' · '):esc(x.status)} · <span class="mono">${x.mac}</span></div></div>
  <button data-vik="${x.mac}">Schlüssel</button><button class="d" data-vir="${x.mac}">Entfernen</button></div>`).join(''):'<p class="hint">Noch kein Gerät eingerichtet.</p>';
 $('#bViScan').disabled=V.scanning||V.devices.length>=V.max;$('#bViScan').textContent=V.scanning?'Suche läuft …':'Geräte suchen';
 $('#viFound').innerHTML=V.scanning||V.found.length?'<h2 style="margin-top:12px">Gefunden</h2>'+(V.found.length?V.found.map((f,i)=>`<div class="dev"><div class="t">${esc(f.name||'Victron')} <span class="mono">${f.mac}</span><div class="v">Signal ${sig(f.rssi)}${f.configured?', eingerichtet':''}</div></div><button data-via="${i}" ${f.configured?'disabled':''}>Hinzufügen</button></div>`).join(''):'<p class="hint">Noch nichts gefunden …</p>'):'';
}
let DB=null,dbT=null;
async function dbLoad(){try{const r=await fetch('/api/dbglog');if(!r.ok)return;DB=await r.json();$('#dbCard').style.display='';dbRender()}catch(e){}}
function dbKB(n){return n<1024?n+' B':(n/1024).toFixed(n<10240?1:0)+' KB'}
function dbRender(){$('#dbOn').checked=DB.on;
 $('#dbInfo').textContent=(DB.files_ok?'Dateien auf der SD-Karte (Ordner logs, je bis 1 MB, die letzten 10). ':DB.sd?'Keine SD-Karte gefunden – nur die letzten '+DB.ring_kb+' KB im Arbeitsspeicher. ':'Die letzten '+DB.ring_kb+' KB im Arbeitsspeicher. ')+'Alle Meldungen mit Uhrzeit, alle 60 s Speicher und WLAN. Ab Werk aus – nur zur Fehlersuche einschalten.';
 $('#dbBtns').style.display=DB.on?'':'none';
 $('#dbFiles').innerHTML=(DB.files||[]).slice().reverse().map(f=>`<div class="row" style="align-items:center"><span class="mono" style="flex:1">${f.name} · ${dbKB(f.size)}${f.name===DB.current?' · läuft':''}</span><a href="/api/dbglog?file=${f.name}" download="${f.name}">Herunterladen</a>${f.name===DB.current?'':`<button class="s" data-dbdel="${f.name}" style="flex:none">Löschen</button>`}</div>`).join('')}
$('#dbOn').onchange=()=>post('/api/dbglog',{on:$('#dbOn').checked}).then(()=>{toast($('#dbOn').checked?'Debug-Log läuft.':'Debug-Log ist aus.');dbLoad()}).catch(e=>toast(e.message,true));
$('#bDbView').onclick=()=>{const p=$('#dbPre');if(p.style.display===''){p.style.display='none';clearTimeout(dbT);$('#bDbView').textContent='Log ansehen';return}
 p.style.display='';$('#bDbView').textContent='Log ausblenden';
 const ld=async()=>{try{const t=await (await fetch('/api/dbglog?ring=1')).text();const end=p.scrollTop+p.clientHeight>=p.scrollHeight-30;p.textContent=t||'Noch nichts mitgeschrieben.';if(end)p.scrollTop=p.scrollHeight}catch(e){}if(p.style.display==='')dbT=setTimeout(ld,2000)};ld()};
$('#dbFiles').onclick=e=>{const b=e.target.closest('[data-dbdel]');if(!b||!confirm('Datei '+b.dataset.dbdel+' löschen?'))return;post('/api/dbglog',{delete:b.dataset.dbdel}).then(dbLoad).catch(er=>toast(er.message,true))};
async function apLoad(){try{const r=await fetch('/api/appw');if(!r.ok)return;const j=await r.json();$('#apOn').checked=j.on;apShow();document.querySelectorAll('.apSsid').forEach(e=>e.textContent=j.ssid||'…');$('#apPw').placeholder=j.custom?'unverändert':'unverändert (panelsat)'}catch(e){}}
function apShow(){$('#apPwRow').style.display=$('#apOn').checked?'':'none';$('#apOpenHint').style.display=$('#apOn').checked?'none':''}
$('#apOn').onchange=apShow;
$('#bApSave').onclick=()=>{const pw=$('#apPw').value;if($('#apOn').checked&&pw&&pw.length<8)return toast('Das WLAN-Passwort braucht mindestens 8 Zeichen.',true);
 post('/api/appw',{on:$('#apOn').checked,pw:pw}).then(()=>{$('#apPw').value='';toast('Gespeichert – das Einrichtungs-WLAN startet gleich mit der neuen Einstellung neu.');apLoad()}).catch(e=>toast(e.message,true))};
let AUTH=null;
function showAuth(mode){AUTH=mode;$('#app').style.display='none';$('#authCard').style.display='';
 const setup=mode==='setup';$('#pwSetup').style.display=setup?'':'none';$('#pwLogin').style.display=setup?'none':'';
 $('#authT').textContent=setup?'Erste Einrichtung: Passwort vergeben':'Anmelden';
 $('#authH').textContent=setup?'Zum Schutz zuerst das Standardpasswort eingeben und ein eigenes Zugangspasswort für diese Seite vergeben. Das WLAN-Passwort des Einrichtungs-WLANs stellst du danach getrennt ein.':'Passwort des Satelliten eingeben.';$('#hSub').textContent=''}
$('#bAuth').onclick=async()=>{try{
 if(AUTH==='setup'){if($('#pNew').value!==$('#pNew2').value)return toast('Die neuen Passwörter sind nicht gleich.',true);
  await post('/api/setpw',{old:$('#pOld').value,new:$('#pNew').value});toast('Zugangspasswort gespeichert.')}
 else await post('/api/login',{pw:$('#pLogin').value});
 setTimeout(()=>location.reload(),800)}catch(e){toast(e.message,true)}};
$('#bPw').onclick=async()=>{const o=prompt('Aktuelles Zugangspasswort');if(o==null)return;const n=prompt('Neues Passwort (mindestens 8 Zeichen)');if(!n)return;if(prompt('Neues Passwort wiederholen')!==n)return toast('Nicht gleich.',true);
 try{await post('/api/setpw',{old:o,new:n});toast('Passwort geändert.')}catch(e){toast(e.message,true)}};
$('#netList').addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;const n=$('#netList')._n[+b.dataset.net];$('#cSsid').value=n.ssid;$('#netList').innerHTML='';$('#cWpass').value='';$('#cWpass').focus();toast('„'+n.ssid+'“ gewählt – Passwort eingeben und speichern.')});
async function load(){try{const r=await fetch('/api/state');if(r.status===401){const j=await r.json();if(AUTH!==j.auth)showAuth(j.auth);return}
 AUTH=null;$('#authCard').style.display='none';$('#app').style.display='';S=await r.json();if(!loaded){fill();apLoad();dbLoad();loaded=true}render();ioLive();if(window.ldrShow)ldrShow()}catch(e){$('#hSub').textContent='Keine Verbindung zum Satelliten …'}}
// ---------------- Anschluesse (GPIO)
let IO=null,PINS=[];
const CLS=[['','Allgemein'],['temperature','Temperatur'],['humidity','Luftfeuchte'],['level','Füllstand'],['voltage','Spannung'],['pressure','Druck'],['current','Strom']];
const P5=[0,1,2,3,4],P8=[0,1,2,3,4,5,6,7];
// Tank: genutzte Plaetze (Modus 3 = Fuellstandssensoren nach Anzahl, sonst 5) und Prozentstufen gleichmaessig verteilen
const tSlots=t=>t.mode==3?Math.min(8,Math.max(1,t.cnt||3)):5;
function tSpread(t){const n=tSlots(t);for(let p=0;p<n;p++)t.pct[p]=Math.round((p+1)*100/n)}
function tFill(t){for(let p=0;p<tSlots(t);p++)if(t.pins[p]<0)t.pins[p]=freePin('in')}
// Schalter-Art: 0 Schalter, 1 Dimmer, 2 Warm/Kaltweiss, 3 RGB, 4 RGBW; LTN = Zahl der Kanaele, LTC = Kanalnamen
const LT=[[0,'Schalter (Relais, an/aus)'],[1,'Dimmer einfarbig (PWM)'],[2,'Licht Warm-/Kaltweiß (2 Kanäle)'],[3,'Licht RGB (3 Kanäle)'],[4,'Licht RGBW (4 Kanäle)']];
const LTN=[1,1,2,3,4],LTC=[[],[],['Kaltweiß','Warmweiß'],['Rot','Grün','Blau'],['Rot','Grün','Blau','Weiß']],LTK=['pin','p2','p3','p4'];
function ltFill(x){for(let k=1;k<LTN[x.lt];k++)if(!(x[LTK[k]]>=0)){x[LTK[k]]=-1;x[LTK[k]]=freePin('out')}}
function hexHs(h){const r=parseInt(h.substr(1,2),16)/255,g=parseInt(h.substr(3,2),16)/255,b=parseInt(h.substr(5,2),16)/255,mx=Math.max(r,g,b),mn=Math.min(r,g,b),d=mx-mn;let hu=0;
 if(d){hu=mx==r?((g-b)/d)%6:mx==g?(b-r)/d+2:(r-g)/d+4;hu=Math.round(hu*60);if(hu<0)hu+=360}return [hu,mx?Math.round(d/mx*100):0]}
function hsHex(h,s){const f=n=>{const k=(n+h/60)%6;return Math.round(255*(1-s/100*Math.max(0,Math.min(k,4-k,1))))};return '#'+[f(5),f(3),f(1)].map(v=>v.toString(16).padStart(2,'0')).join('')}
function ioUsed(){const u=new Set(),C=IO;C.tanks.forEach(t=>{if(t.mode==1||t.mode==3){t.pins.slice(0,tSlots(t)).forEach(p=>p>=0&&u.add(p));t.mode==1&&t.gnd>=0&&u.add(t.gnd)}if(t.mode==2&&t.apin>=0)u.add(t.apin)});if(C.ow_pin>=0)u.add(C.ow_pin);C.analog.forEach(a=>a.pin>=0&&u.add(a.pin));if(C.mpu.on){u.add(C.mpu.sda);u.add(C.mpu.scl)}C.switches.forEach(x=>{if(x.pin<0)return;u.add(x.pin);if(x.lt>=2)[x.p2,x.p3,x.p4].slice(0,LTN[x.lt]-1).forEach(p=>p>=0&&u.add(p))});C.inputs.forEach(x=>x.pin>=0&&u.add(x.pin));return u}
const fits=(p,need)=>(need!='out'||p.out)&&(need!='adc'||p.adc);
function freePin(need){const u=ioUsed();const f=PINS.filter(p=>!u.has(p.pin)&&fits(p,need));return (f.find(p=>!p.note)||f[0]||{pin:-1}).pin}
function pinSel(k,v,need,opt){const u=ioUsed();return `<select data-k="${k}" data-n data-r>${opt?`<option value="-1" ${v<0?'selected':''}>– keiner –</option>`:''}${PINS.filter(p=>fits(p,need)).map(p=>`<option value="${p.pin}" ${p.pin==v?'selected':''}>${p.label||'GPIO '+p.pin}${u.has(p.pin)&&p.pin!=v?' (belegt)':''}${p.note?' – '+esc(p.note):''}</option>`).join('')}</select>`}
const fld=(l,h,st)=>`<label class="f"${st?` style="${st}"`:''}><span>${l}</span>${h}</label>`;
const inp=(k,v,a)=>`<input data-k="${k}" value="${esc(v)}" ${a||''}>`;
const nin=(k,v,a)=>inp(k,v,'type="number" data-n '+(a||''));
const ck=(k,v,l)=>`<label class="ck"><input type="checkbox" data-k="${k}" ${v?'checked':''}>${l}</label>`;
const sel=(k,v,opts,r)=>`<select data-k="${k}" ${r?'data-r':''} ${typeof opts[0][0]=='number'?'data-n':''}>${opts.map(o=>`<option value="${o[0]}" ${o[0]==v?'selected':''}>${o[1]}</option>`).join('')}</select>`;
function setK(k,v){const ps=k.split('.');let o=IO;for(let i=0;i<ps.length-1;i++)o=o[ps[i]];o[ps[ps.length-1]]=v}
function ioRender(){const C=IO;$('#ioInt').value=C.interval;$('#ioTInt').value=C.tank_interval;let h='';
 // Tanks
 h+='<h2 class="sec">Tanks mit Sonden oder Füllstandssensoren</h2><p class="hint">Je Tank bis zu 5 Sonden (Stangen verschiedener Länge) oder bis zu 8 kontaktlose Füllstandssensoren (XKC-Y25, außen am Tank). Jede Sonde bzw. jeder Sensor bekommt seine Prozentstufe; angezeigt wird die höchste Stufe, die Wasser meldet – am Panel als ein Tank mit %. Die Sonden werden nur zum Messen kurz bestromt.</p>';
 C.tanks.forEach((t,i)=>{if(!t.mode)return;const b=`tanks.${i}`;
  h+=`<div class="io"><div class="ioh"><b>Tank ${i+1}</b><span class="live" id="lt${i}"></span><button class="d s" data-iodel="tank:${i}">Entfernen</button></div>
  <div class="row">${fld('Name',inp(b+'.name',t.name,'maxlength="32" placeholder="z. B. Frischwasser"'))}${fld('Anschluss',sel(b+'.mode',t.mode,[[1,'je Sonde ein GPIO'],[2,'Widerstandsleiter an einem Analog-Pin'],[3,'Füllstandssensoren XKC-Y25 (kontaktlos)']],1))}</div>`;
  if(t.mode==1){
   h+=`<div class="row">${fld('Masse-Stange an GPIO (optional)',pinSel(b+'.gnd',t.gnd,'out',1))}${fld('Kontakt bedeutet',sel(b+'.inv',t.inv?1:0,[[0,'Low – Sonde gegen Masse'],[1,'High – Modul mit Ausgang']]))}</div>`;
   h+=P5.map(p=>`<div class="pr"><span class="lbl">Sonde ${p+1}</span>${fld('GPIO',pinSel(`${b}.pins.${p}`,t.pins[p],'in',1))}${fld('Stufe in %',nin(`${b}.pct.${p}`,t.pct[p],'min="0" max="100"'),'flex:.5')}</div>`).join('');
   {const np=PINS.filter(p=>!p.pull).map(p=>p.pin);h+='<p class="hint">Gemeinsame Stange an GND (oder an den Masse-GPIO).'+(np.length?` GPIO ${np.join(', ')} brauchen einen externen Pull-up (z. B. 47 kΩ an 3,3 V).`:'')+'</p>'}
  }else if(t.mode==3){
   const n=tSlots(t);
   h+=`<div class="row">${fld('Anzahl Sensoren',sel(b+'.cnt',n,P8.map(p=>[p+1,String(p+1)]),1))}${fld('Signal bei Wasser',sel(b+'.inv',t.inv?1:0,[[0,'Low – Standard (NPN)'],[1,'High – Logik vertauscht']]))}</div>`;
   h+=P8.slice(0,n).map(p=>`<div class="pr"><span class="lbl">Sensor ${p+1}</span>${fld('GPIO',pinSel(`${b}.pins.${p}`,t.pins[p],'in',1))}${fld('Füllstand in %',nin(`${b}.pct.${p}`,t.pct[p],'min="0" max="100"'),'flex:.5')}</div>`).join('');
   {const np=PINS.filter(p=>!p.pull).map(p=>p.pin);h+='<p class="hint">Sensor 1 sitzt unten, der letzte oben. XKC-Y25-NPN: braun an +5…24 V, blau an GND (gemeinsame Masse mit dem Satelliten), gelb an den GPIO – der interne Pull-up genügt. Am GPIO dürfen nie mehr als 3,3 V anliegen: vorher ohne GPIO nachmessen; zeigt Gelb gegen GND die Versorgungsspannung, eine Diode dazwischen setzen (Kathode zum Sensor). Meldet der Sensor genau verkehrt herum, „Signal bei Wasser“ umstellen.'+(np.length?` GPIO ${np.join(', ')} brauchen einen externen Pull-up (z. B. 10 kΩ an 3,3 V).`:'')+'</p>'}
  }else{
   h+=`<div class="row">${fld('Analog-Pin',pinSel(b+'.apin',t.apin,'adc',1))}${fld('Spannung ohne Kontakt (mV)',nin(b+'.mv_empty',t.mv_empty,'min="0" max="3300"'))}<button class="s" style="flex:none;align-self:center" data-cap="${b}.mv_empty|tank:${i}">übernehmen</button></div>`;
   h+=P5.map(p=>`<div class="pr"><span class="lbl">Sonde ${p+1}</span>${fld('Stufe in %',nin(`${b}.pct.${p}`,t.pct[p],'min="0" max="100"'),'flex:.5')}${fld('Spannung (mV)',nin(`${b}.mv.${p}`,t.mv[p],'min="0" max="3300"'))}<button class="s" style="flex:none;margin-bottom:10px" data-cap="${b}.mv.${p}|tank:${i}">übernehmen</button></div>`).join('');
   h+='<p class="hint">Zum Einlernen: Wasser bis zur Sonde, „Tanks jetzt messen“, dann „übernehmen“. Sonden mit 0 mV zählen nicht.</p>';
  }
  h+='</div>'});
 if(C.tanks.some(t=>!t.mode))h+='<button data-ioadd="tank">+ Tank</button>';
 // DS18B20
 h+=`<h2 class="sec">Temperatur (DS18B20)</h2><div class="row">${fld('1-Wire-Bus an GPIO',pinSel('ow_pin',C.ow_pin,'out',1))}<button style="flex:none;align-self:center" data-ioact='{"ds_search":true}'>Fühler suchen</button></div>
  <p class="hint">Mehrere Fühler an einem Draht: DQ an den GPIO, 4,7 kΩ von DQ nach 3,3 V, VDD an 3,3 V. Erst den GPIO speichern, dann suchen.</p>`;
 C.ds.forEach((d,i)=>{if(!d.addr)return;h+=`<div class="io"><div class="ioh"><b>Temperatur ${i+1}</b><span class="live" id="ld${i}"></span><button class="d s" data-iodel="ds:${i}">Entfernen</button></div>
  <div class="row">${fld('Name',inp(`ds.${i}.name`,d.name,'maxlength="32" placeholder="z. B. Innen"'))}${fld('Korrektur (°C)',nin(`ds.${i}.off`,d.off,'step="0.1" min="-10" max="10"'),'flex:.5')}</div><div class="v mono live">${d.addr}</div></div>`});
 // Analog
 h+='<h2 class="sec">Analogsensoren</h2><p class="hint">Nur GPIO '+PINS.filter(p=>p.adc).map(p=>p.pin).join(', ')+' (die anderen Analogeingänge sind bei WLAN nicht nutzbar), 0–3,1 V. Umrechnung über zwei Punkte.</p>';
 C.analog.forEach((a,i)=>{if(a.pin<0)return;const b=`analog.${i}`;
  h+=`<div class="io"><div class="ioh"><b>Analog ${i+1}</b><span class="live" id="la${i}"></span><button class="d s" data-iodel="analog:${i}">Entfernen</button></div>
  <div class="row">${fld('Name',inp(b+'.name',a.name,'maxlength="32"'))}${fld('GPIO',pinSel(b+'.pin',a.pin,'adc'))}</div>
  <div class="row">${fld('Art',sel(b+'.class',a.class,CLS))}${fld('Einheit',inp(b+'.unit',a.unit,'maxlength="8" placeholder="Standard der Art"'),'flex:.5')}${fld('Nachkommastellen',nin(b+'.dec',a.dec,'min="0" max="3"'),'flex:.5')}</div>
  <div class="pr"><span class="lbl">Punkt 1</span>${fld('mV',nin(b+'.mv0',a.mv0,'min="0" max="3300"'))}${fld('Wert',nin(b+'.v0',a.v0,'step="any"'))}<button class="s" style="flex:none;margin-bottom:10px" data-cap="${b}.mv0|an:${i}">übernehmen</button></div>
  <div class="pr"><span class="lbl">Punkt 2</span>${fld('mV',nin(b+'.mv1',a.mv1,'min="0" max="3300"'))}${fld('Wert',nin(b+'.v1',a.v1,'step="any"'))}<button class="s" style="flex:none;margin-bottom:10px" data-cap="${b}.mv1|an:${i}">übernehmen</button></div></div>`});
 if(C.analog.some(a=>a.pin<0))h+='<button data-ioadd="analog">+ Analogsensor</button>';
 // MPU
 const m=C.mpu;h+=`<h2 class="sec">Neigung (GY-521 / MPU-6050)</h2>${ck('mpu.on',m.on,'MPU-6050 angeschlossen')}`;
 if(m.on)h+=`<div class="io"><div class="ioh"><b>Neigung</b><span class="live" id="lm"></span></div>
  <div class="row">${fld('SDA',pinSel('mpu.sda',m.sda,'out'))}${fld('SCL',pinSel('mpu.scl',m.scl,'out'))}${fld('Adresse',sel('mpu.addr',m.addr,[[104,'0x68 (AD0 an GND)'],[105,'0x69 (AD0 an 3,3 V)']]))}</div>
  <div class="row">${fld('Glättung (Sekunden)',nin('mpu.smooth',m.smooth,'step="0.5" min="0" max="60"'))}${fld('Totband (Grad)',nin('mpu.dead',m.dead,'step="0.1" min="0" max="5"'))}</div>
  ${ck('mpu.still',m.still,'nur im Stillstand messen (bei Bewegung den letzten Wert halten)')}
  ${m.still?`<div class="row">${fld('Bewegung ab … Grad/s (Gyro)',nin('mpu.still_dps',m.still_dps,'step="0.5" min="0.5" max="50"'),'flex:.5')}</div>`:''}
  <p class="hint">Gegen Wackeln: Ausreißer werden verworfen und die Werte über die Glättungszeit gemittelt. Das Totband meldet erst eine Änderung ab dieser Größe. Läuft jemand im Fahrzeug, bleibt der letzte ruhige Wert stehen.</p>
  ${ck('mpu.swap',m.swap,'Achsen tauschen (längs ↔ quer)')}${ck('mpu.inv_x',m.inv_x,'längs umkehren')}${ck('mpu.inv_y',m.inv_y,'quer umkehren')}
  <div class="row" style="margin-top:6px"><button style="flex:none" data-ioact='{"tilt_zero":true}'>Nullpunkt setzen (Fahrzeug steht gerade)</button></div></div>`;
 // Schalter
 h+='<h2 class="sec">Schalter, Dimmer und Licht</h2><p class="hint">Dimmer und Lichter brauchen einen PWM-Ausgang mit MOSFET oder LED-Treiber (nicht für Relais). Ein Farblicht belegt je Farbe einen GPIO: Warm-/Kaltweiß 2, RGB 3, RGBW 4. Bei RGBW kommt Weiß aus dem eigenen Weiß-Kanal.</p>';
 C.switches.forEach((x,i)=>{if(x.pin<0)return;const b=`switches.${i}`,lt=x.lt||0,L=S&&S.io;
  h+=`<div class="io"><div class="ioh"><b>${lt>=2?'Licht':lt==1?'Dimmer':'Schalter'} ${i+1}</b><span class="live" id="ls${i}"></span><button class="s" data-iosw="${i+1}">Umschalten</button><button class="d s" data-iodel="switch:${i}">Entfernen</button></div>
  <div class="row">${fld('Name',inp(b+'.name',x.name,'maxlength="32" placeholder="'+(lt>=2?'z. B. Licht Wohnraum':'z. B. Wasserpumpe')+'"'))}${fld('Art',sel(b+'.lt',lt,LT,1))}</div>`;
  if(lt>=2)h+=`<div class="row">${LTC[lt].map((n,k)=>fld(n,pinSel(b+'.'+LTK[k],x[LTK[k]],'out',k>0))).join('')}</div>`;
  else h+=`<div class="row">${fld('Ausgang',pinSel(b+'.pin',x.pin,'out'))}</div>`;
  h+=`<div class="row">${fld('Ansteuerung',sel(b+'.low',x.low?1:0,[[0,'High = an'],[1,'Low = an (viele Relaismodule)']]))}${fld('Nach dem Start',sel(b+'.boot',x.boot,[[0,'aus'],[1,'an'],[2,'wie zuletzt']]))}</div>`;
  if(lt>=1)h+=`<div class="row"><label class="f"><span>Helligkeit testen</span><input type="range" min="0" max="100" data-iobri="${i+1}" value="${(L&&L.bri?L.bri[i]:100)}"></label>`+
   (lt==2?`<label class="f"><span>Farbtemperatur testen (warm ↔ kalt)</span><input type="range" min="153" max="370" style="direction:rtl" data-ioct="${i+1}" value="${(L&&L.col?L.col[i][2]:260)}"></label>`:'')+
   (lt>=3?`<label class="f" style="flex:.4"><span>Farbe testen</span><input type="color" data-iocol="${i+1}" value="${L&&L.col?hsHex(L.col[i][0],L.col[i][1]):'#ffffff'}" style="height:42px;padding:2px"></label>`:'')+'</div>';
  h+='</div>'});
 if(C.switches.some(x=>x.pin<0))h+='<button data-ioadd="switch">+ Schalter</button> <button data-ioadd="light">+ Farblicht</button>';
 // Eingaenge
 h+='<h2 class="sec">Eingänge (Kontakt, Taster)</h2>';
 C.inputs.forEach((x,i)=>{if(x.pin<0)return;const b=`inputs.${i}`;
  h+=`<div class="io"><div class="ioh"><b>Eingang ${i+1}</b><span class="live" id="li${i}"></span><button class="d s" data-iodel="input:${i}">Entfernen</button></div>
  <div class="row">${fld('Name',inp(b+'.name',x.name,'maxlength="32" placeholder="z. B. Tür"'))}${fld('GPIO',pinSel(b+'.pin',x.pin,'in'))}</div>
  ${ck(b+'.pull',x.pull,'interner Pull-up (Kontakt schaltet gegen Masse)')}${ck(b+'.inv',x.inv,'umkehren')}</div>`});
 if(C.inputs.some(x=>x.pin<0))h+='<button data-ioadd="input">+ Eingang</button>';
 $('#ioBody').innerHTML=h;ioLive()}
const fmt=(v,d)=>v==null?'–':(+v).toFixed(d).replace('.',',');
function ioLive(){if(!IO||!S||!S.io)return;const L=S.io;
 IO.tanks.forEach((t,i)=>{const e=$('#lt'+i);if(!e)return;const x=L.tanks[i];const used=(t.mode==3?P8.slice(0,tSlots(t)):P5).filter(p=>t.mode==2?(t.pct[p]&&t.mv[p]):t.pins[p]>=0),sw=t.mode==3?'Sensor':'Sonde';
  e.innerHTML=x.ok?`<b style="color:var(--tx)">${x.pct} %</b> `+used.map(p=>`<span title="${sw} ${p+1}" style="color:${x.probes>>p&1?'var(--ac)':'var(--tx2)'}">${x.probes>>p&1?'●':'○'}</span>`).join('')+(t.mode==2?` · ${x.mv} mV`:'')+(x.odd?' · <span style="color:var(--warn)">unplausibel</span>':''):(t.mode==2&&x.mv>=0?x.mv+' mV':'noch keine Messung')});
 IO.ds.forEach((d,i)=>{const e=$('#ld'+i);if(e)e.textContent=L.ds[i].ok?fmt(L.ds[i].t,1)+' °C':'keine Antwort'});
 IO.analog.forEach((a,i)=>{const e=$('#la'+i);if(e)e.textContent=L.analog[i].mv<0?'noch keine Messung':L.analog[i].mv+' mV → '+fmt(L.analog[i].v,a.dec)+' '+(a.unit||'')});
 const m=$('#lm');if(m)m.innerHTML=L.mpu.ok?(L.mpu.x!=null?`längs ${fmt(L.mpu.x,1)}° · quer ${fmt(L.mpu.y,1)}°`+(L.mpu.moving?' · <span style="color:var(--warn)">bewegt sich – Wert gehalten</span>':''):'misst …'):`<span style="color:var(--err)">${esc(L.mpu.error||'nicht gespeichert')}</span>`;
 IO.switches.forEach((x,i)=>{const e=$('#ls'+i);if(!e)return;const c=L.col&&L.col[i];
  const dot=x.lt>=3&&c?`<span style="display:inline-block;width:12px;height:12px;border-radius:50%;vertical-align:-1px;margin-right:6px;background:${hsHex(c[0],c[1])}"></span>`:'';
  e.innerHTML=L.switches[i]?dot+'<b style="color:var(--ok)">an'+(x.lt>=1&&L.bri?' · '+L.bri[i]+' %':'')+(x.lt==2&&c?' · '+Math.round(1e6/c[2]/50)*50+' K':'')+'</b>':'aus'});
 IO.inputs.forEach((x,i)=>{const e=$('#li'+i);if(e)e.textContent=L.inputs[i]?'Kontakt geschlossen':'offen'});
 const io=S.io;void io}
async function ioLoad(){try{const r=await (await fetch('/api/io')).json();IO=r.config;PINS=r.pins;ioRender();if(window.snRender)snRender()}catch(e){$('#ioBody').innerHTML='<p class="hint">Belegung konnte nicht geladen werden.</p>'}}
document.addEventListener('change',e=>{const t=e.target;if(!t.dataset||!t.dataset.k||!IO)return;let v=t.type=='checkbox'?t.checked:('n' in t.dataset)?+t.value:t.value;
 if(t.dataset.k.endsWith('.inv')&&t.tagName=='SELECT'||t.dataset.k.endsWith('.low'))v=!!+t.value;setK(t.dataset.k,v);
 {const m=t.dataset.k.match(/^tanks\.(\d+)\.(mode|cnt)$/);if(m){const x=IO.tanks[+m[1]];if(m[2]=='mode'&&v==3){x.gnd=-1;tSpread(x);tFill(x)}else if(m[2]=='mode'){for(let p=5;p<x.pins.length;p++)x.pins[p]=-1}else{for(let p=v;p<x.pins.length;p++)x.pins[p]=-1;tSpread(x);tFill(x)}}}
 if(/^switches\.\d+\.lt$/.test(t.dataset.k)){const x=IO.switches[+t.dataset.k.split('.')[1]];x.pwm=v>=1;ltFill(x)}if('r' in t.dataset||t.type=='checkbox'&&(t.dataset.k=='mpu.on'||t.dataset.k=='mpu.still'))ioRender()});
$('#ioInt').onchange=e=>IO&&(IO.interval=+e.target.value);$('#ioTInt').onchange=e=>IO&&(IO.tank_interval=+e.target.value);
$('#bIoSave').onclick=()=>post('/api/io',IO).then(()=>{toast('Belegung gespeichert.');ioLoad();if(window.olLoad)olLoad();setTimeout(load,800)}).catch(e=>toast(e.message,true));
$('#bIoTank').onclick=()=>act('/api/io/action',{tanks_now:true},'Tanks werden gemessen.');
document.addEventListener('click',e=>{const b=e.target.closest('button');if(!b||!IO)return;const d=b.dataset;
 if(d.ioadd){const C=IO;
  if(d.ioadd=='tank'){const t=C.tanks.find(t=>!t.mode);t.mode=1;t.name=''}
  if(d.ioadd=='analog'){const a=C.analog.find(a=>a.pin<0);a.pin=freePin('adc');if(a.pin<0)return toast('Kein Analog-Pin mehr frei',true)}
  if(d.ioadd=='switch'||d.ioadd=='light'){const x=C.switches.find(x=>x.pin<0);x.pin=freePin('out');if(x.pin<0)return toast('Kein GPIO mehr frei',true);
   x.lt=d.ioadd=='light'?3:0;x.p2=x.p3=x.p4=-1;if(x.lt)ltFill(x)}
  if(d.ioadd=='input'){const x=C.inputs.find(x=>x.pin<0);x.pin=freePin('in');if(x.pin<0)return toast('Kein GPIO mehr frei',true)}
  ioRender();toast('Hinzugefügt – Pin prüfen und „Belegung speichern“.')}
 if(d.iodel){const [k,i]=d.iodel.split(':');const C=IO;
  if(k=='tank'){C.tanks[i].mode=0;C.tanks[i].pins=C.tanks[i].pins.map(()=>-1);C.tanks[i].gnd=-1;C.tanks[i].apin=-1}
  if(k=='ds'){C.ds[i].addr='';C.ds[i].name=''}
  if(k=='analog')C.analog[i].pin=-1;if(k=='switch')C.switches[i].pin=-1;if(k=='input')C.inputs[i].pin=-1;
  ioRender();toast('Entfernt – mit „Belegung speichern“ übernehmen.')}
 if(d.cap){const [k,src]=d.cap.split('|');const [w,i]=src.split(':');const mv=w=='tank'?S.io.tanks[i].mv:S.io.analog[i].mv;
  if(mv==null||mv<0)return toast('Noch kein Messwert – erst speichern und messen lassen.',true);setK(k,mv);ioRender();toast(mv+' mV übernommen.')}
 if(d.ioact)act('/api/io/action',JSON.parse(d.ioact),'Erledigt.').then(()=>ioLoad());
 if(d.iosw)act('/api/io/action',{switch:+d.iosw});
});
$('#mMqtt').onchange=$('#mUdp').onchange=$('#mRs').onchange=boxes;
document.addEventListener('change',e=>{const t=e.target;if(t.dataset&&t.dataset.iobri)act('/api/io/action',{switch:+t.dataset.iobri,bri:+t.value});
 if(t.dataset&&t.dataset.ioct)act('/api/io/action',{switch:+t.dataset.ioct,ct:+t.value});
 if(t.dataset&&t.dataset.iocol)act('/api/io/action',{switch:+t.dataset.iocol,hs:hexHs(t.value)})});
$('#bSave').onclick=()=>{
 const d={name:$('#cName').value.trim(),id:$('#cId').value.trim(),wifi:{ssid:$('#cSsid').value.trim()},
  mqtt:{host:$('#qHost').value.trim(),port:+$('#qPort').value||1883,user:$('#qUser').value.trim(),base:$('#qBase').value.trim(),ha:$('#qHaOn').checked,ha_prefix:$('#qHa').value.trim()},
  modes:{mqtt:$('#mMqtt').checked,udp:$('#mUdp').checked,rs485:$('#mRs').checked},
  rs485:{uart:+$('#rsUart').value||1,baud:+$('#rsBaud').value||115200,rx:$('#rsRx').value===''?-1:+$('#rsRx').value,tx:$('#rsTx').value===''?-1:+$('#rsTx').value,de:$('#rsDe').value===''?-1:+$('#rsDe').value},udp_target:$('#uIp').value.trim(),ble_pw:$('#sBlePw').value.trim(),
  ble:{truma:$('#pTruma').checked,mopeka:$('#pMopeka').checked,victron:$('#pVictron').checked,...('hymer' in S.ble?{hymer:$('#pHymer').checked}:{}),...('bms' in S.ble?{bms:$('#pBms').checked}:{})}};
 if('ant' in S.wifi)d.wifi.ant=$('#cAnt').checked;if($('#cWpass').value)d.wifi.pass=$('#cWpass').value;if($('#qPass').value)d.mqtt.pass=$('#qPass').value;
 post('/api/config',d).then(r=>{toast(r.restart?'Gespeichert – der Satellit startet neu und verbindet sich mit dem WLAN.':'Gespeichert.');$('#cWpass').value='';$('#qPass').value='';loaded=false;setTimeout(load,r.restart?8000:500)}).catch(e=>toast(e.message,true));
};
$('#bScanW').onclick=async()=>{$('#bScanW').disabled=true;$('#bScanW').textContent='Suche …';try{const r=await fetch('/api/wifiscan');const j=await r.json();if(!r.ok)throw new Error(j.error||'Suche fehlgeschlagen');
 $('#netList').innerHTML=j.networks.length?j.networks.map((n,i)=>`<div class="dev"><div class="t">${esc(n.ssid)}<div class="v">Signal ${sig(n.rssi)}${n.open?' · offen':''}</div></div><button data-net="${i}" style="flex:none">Wählen</button></div>`).join(''):'<p class="hint">Keine Netze gefunden.</p>';
 $('#netList')._n=j.networks}catch(e){toast(e.message,true)}$('#bScanW').disabled=false;$('#bScanW').textContent='Netze suchen'};
$('#trInt').onchange=e=>act('/api/truma',{interval:+e.target.value},'Gespeichert.');
$('#bTrScan').onclick=()=>act('/api/truma',{scan:true},'Suche gestartet (bis zu 3 Minuten).');
$('#bTrMeasure').onclick=()=>act('/api/truma',{measure:''},'Messung gestartet.');
$('#bMoScan').onclick=()=>act('/api/mopeka',{scan:true},'Suche gestartet – Taste am Sensor drücken.');
$('#bHyPair').onclick=()=>act('/api/hymer',{pair:true},'Jetzt am Bedienteil im Fahrzeug „CONNECTION“ drücken.');
$('#bHyForget').onclick=()=>{if(confirm('Kopplung mit der SCU lösen?'))act('/api/hymer',{forget:true})};
$('#bViScan').onclick=()=>act('/api/victron',{scan:true},'Suche gestartet.');
document.addEventListener('change',e=>{const t=e.target,d=t.dataset;
 if(d.trn)act('/api/truma',{rename:{mac:d.trn,name:t.value}},'Name gespeichert.');
 if(d.mon)act('/api/mopeka',{rename:{mac:d.mon,name:t.value}},'Name gespeichert.');
 if(d.vin)act('/api/victron',{rename:{mac:d.vin,name:t.value}},'Name gespeichert.');
 if(d.mot){const x=S.mopeka.sensors.find(s=>s.mac===d.mot);act('/api/mopeka',{tank:{mac:d.mot,tank:+t.value,empty:x.empty,full:x.full,capacity:x.capacity}},'Gespeichert.')}
});
document.addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;const d=b.dataset;
 if(d.trm)act('/api/truma',{measure:d.trm},'Messung gestartet.');
 if(d.trr&&confirm('Sensor entfernen?'))act('/api/truma',{remove:d.trr});
 if(d.tra){const f=S.truma.found[+d.tra];const n=prompt('Name, z. B. „Flasche links“','Gasflasche '+(S.truma.sensors.length+1));if(n!=null)act('/api/truma',{add:{mac:f.mac,addr_type:f.addr_type,name:n}},'Eingerichtet.')}
 if(d.mor&&confirm('Sensor entfernen?'))act('/api/mopeka',{remove:d.mor});
 if(d.moa){const f=S.mopeka.found[+d.moa];const n=prompt('Name, z. B. „Flasche links“','Gasflasche '+(S.mopeka.sensors.length+1));if(n!=null)act('/api/mopeka',{add:{mac:f.mac,name:n,tank:0}},'Eingerichtet – Flaschentyp wählen.')}
 if(d.hys)act('/api/hymer',{switch:d.hys,on:d.on==='1'});
 if(d.vir&&confirm('Gerät entfernen?'))act('/api/victron',{remove:d.vir});
 if(d.vik){const k=prompt('Schlüssel (32 Zeichen)');if(k)act('/api/victron',{key:{mac:d.vik,key:k.replace(/[\s:-]/g,'')}},'Schlüssel gespeichert.')}
 if(d.via){const f=S.victron.found[+d.via];const k=f.nokey?'':prompt('Schlüssel (32 Zeichen) für '+(f.name||f.mac));if(f.nokey||k){const n=prompt('Name',f.name||'Victron');act('/api/victron',{add:{mac:f.mac,key:k.replace(/[\s:-]/g,''),name:n||''}},'Eingerichtet.')}}
});
$('#bUpd').onclick=async()=>{if(!confirm('In den Update-Modus starten? Das Gerät ist bis zum Update (oder 15 Minuten) nicht erreichbar wie gewohnt.'))return;
 try{await post('/api/updater',{});toast('Starte den Updater … die Seite lädt gleich neu.');setTimeout(()=>location.reload(),12000)}catch(e){toast(e.message,true)}};
$('#bFw').onclick=async()=>{const f=$('#fwFile').files[0];if(!f)return toast('Erst eine .bin-Datei wählen',true);if(S.upd_slot&&f.size>S.upd_slot)return toast('Zu groß für den Updater-Bereich – die Firmware bitte über den Update-Modus aufspielen.',true);const fd=new FormData();fd.append('fw',f);$('#bFw').disabled=true;$('#bFw').textContent='Lädt hoch …';
 try{const r=await fetch('/api/update?size='+f.size,{method:'POST',body:fd});const j=await r.json();if(j.ok){toast('Firmware übernommen – Neustart …');setTimeout(()=>location.reload(),9000)}else toast(j.error||'Fehlgeschlagen',true)}catch(e){toast('Hochladen fehlgeschlagen',true)}$('#bFw').disabled=false;$('#bFw').textContent='Hochladen'};
$('#bReboot').onclick=()=>confirm('Satellit neu starten?')&&act('/api/reboot',{},'Startet neu …');)HTML";
#if SAT_PAGE_DP
static const char SAT_PAGE_DP_JS[] PROGMEM = R"HTML(let RDA=null;   // Kachelliste vom Hauptpanel (nur im Browser, wird nicht gespeichert)
function rdRender(){if(!RDA)return;const g=[...new Set(RDA.avail.map(x=>x.p))];
 $('#rdList').innerHTML=RDA.avail.length?g.map(p=>`<h2 style="margin:10px 0 4px;font-size:14px">${esc(p)}</h2>`+RDA.avail.filter(x=>x.p===p).map(x=>`<label class="ck"><input type="checkbox" data-rdk="${esc(x.k)}" ${RDA.sel.has(x.k)?'checked':''}>${esc(x.n)}</label>`).join('')).join(''):'<p class="hint">Das Hauptpanel hat keine Kacheln.</p>';
 $('#rdSaveRow').style.display=''}
$('#bRdLoad').onclick=async()=>{$('#bRdLoad').disabled=true;try{const r=await fetch('/api/rd/avail');const j=await r.json();if(!r.ok||j.error)throw new Error(j.error||r.statusText);RDA={avail:j.avail||[],order:j.tiles||[],sel:new Set(j.tiles||[])};rdRender()}catch(e){toast(e.message,true)}$('#bRdLoad').disabled=false};
$('#rdList').addEventListener('change',e=>{const k=e.target.dataset.rdk;if(k==null)return;if(e.target.checked)RDA.sel.add(k);else RDA.sel.delete(k)});
$('#bRdSave').onclick=()=>{if(!RDA)return;const tiles=RDA.order.filter(k=>RDA.sel.has(k)).concat(RDA.avail.map(x=>x.k).filter(k=>RDA.sel.has(k)&&!RDA.order.includes(k)));
 post('/api/rd/sel',{tiles}).then(()=>{RDA.order=tiles;toast('Gespeichert – die Kacheln kommen gleich.');setTimeout(dpLoad,3000)}).catch(e=>toast(e.message,true))};
let DP=null,dSel=null,dG=null;
function ldrShow(){const l=S.light;if(!l||l.ldr<0)return;$('#ldrNow').textContent='Lichtsensor zurzeit: '+l.ldr+' – '+(l.night?'dunkel':'hell')+(l.auto?'.':' (Automatik aus).')}
const dPl=p=>p<DP.pl.length?DP.pl[p]:DP.per,dT=k=>DP.tiles.find(t=>t.k==k);
// Seiten aufbauen wie das Display: feste Seite aus den Einstellungen, der Rest fliesst hinten auf neue Seiten
function dpBuild(){const P=[],au=[];DP.tiles.filter(t=>t.on).forEach(t=>{if(t.pg!=null&&t.pg<16){while(P.length<=t.pg)P.push({n:dPl(P.length),k:[]});P[t.pg].k.push(t.k)}else au.push(t.k)});
 P.forEach(p=>au.push(...p.k.splice(p.n)));for(let i=0;i<au.length;){const n=dPl(P.length);P.push({n,k:au.slice(i,i+n)});i+=n}
 if(!P.length)P.push({n:dPl(0),k:[]});DP.P=P}
async function dpLoad(){try{const r=await fetch('/api/display');if(!r.ok)return;DP=await r.json();DP.pl=DP.pl||[];dSel=null;dpBuild();dpRender()}catch(e){}}
// zu viele Kacheln auf einer Seite: Ueberzaehlige an den Anfang der naechsten Seite
function dpFix(){const P=DP.P;for(let p=0;p<P.length;p++){const x=P[p].k.splice(P[p].n);if(x.length){if(!P[p+1])P.push({n:DP.per,k:[]});P[p+1].k.unshift(...x)}}}
// Kachel von Platz a nach Platz b: belegt = tauschen, frei = verschieben
function dpMove(a,b){const P=DP.P,ka=P[a.p].k[a.i];if(ka==null||(a.p==b.p&&a.i==b.i))return;const kb=P[b.p].k[b.i];
 if(kb!=null){P[a.p].k[a.i]=kb;P[b.p].k[b.i]=ka}else{P[a.p].k.splice(a.i,1);P[b.p].k.push(ka)}}
const dFlat=()=>{const f=[];DP.P.forEach((p,pi)=>p.k.forEach((k,i)=>f.push({p:pi,i})));return f};
function dpRender(){if(!DP)return;$('#dpCard').style.display='';let h='';
 DP.P.forEach((pg,p)=>{let c='';for(let i=0;i<pg.n;i++){const k=pg.k[i],t=k!=null&&dT(k),sel=dSel&&dSel.p==p&&dSel.i==i;
   c+=t?`<div class="tl${sel?' sel':''}" draggable="true" data-p="${p}" data-i="${i}"><div class="tn">${esc(t.n||t.name)}</div><div class="tv">${esc((t.value||'–').split('  ·  ')[0])}</div></div>`:`<div class="tl em" data-p="${p}" data-i="${i}"></div>`}
  h+=`<div class="dpp"><div class="dph"><b>Seite ${p+1}</b>${!pg.k.length&&DP.P.length>1?`<button class="s d" data-dpdel="${p}">Seite löschen</button>`:''}<select data-pl="${p}">${[4,2,1].map(v=>`<option value="${v}"${v==pg.n?' selected':''}>${v} ${v==1?'Kachel':'Kacheln'}</option>`).join('')}</select></div><div class="scr n${pg.n}">${c}</div></div>`});
 $('#dpEd').innerHTML=(DP.tiles.length?h:'<p class="hint">Noch keine Werte – erst Geräte oder Anschlüsse einrichten.</p>')+(DP.tiles.length?'<button id="dpAdd" style="margin:0 0 12px">+ Seite hinzufügen</button>':'');
 const sk=dSel&&DP.P[dSel.p].k[dSel.i],t=sk!=null&&sk!==undefined&&dT(sk),F=dFlat(),fi=dSel?F.findIndex(x=>x.p==dSel.p&&x.i==dSel.i):-1;
 $('#dpSel').innerHTML=t?`<div class="io"><div class="ioh"><b>${esc(t.name)}</b><button class="s" data-dmv="-1" ${fi>0?'':'disabled'}>◀</button><button class="s" data-dmv="1" ${fi>=0&&fi<F.length-1?'':'disabled'}>▶</button></div><label class="f"><span>Eigener Name (leer = ${esc(t.name)})</span><input id="dpName" maxlength="32" value="${esc(t.n||'')}"></label><div class="row"><button class="d" id="dpHide" style="flex:none">Ausblenden</button><button id="dpDone" style="flex:none">Fertig</button></div></div>`:'';
 const H=DP.tiles.filter(t=>!t.on);
 $('#dpHid').innerHTML=H.length?'<h2 style="margin-top:6px">Ausgeblendet</h2>'+H.map(t=>`<div class="dev"><div class="t">${esc(t.n||t.name)}<div class="v">${esc(t.value||'')}</div></div><button data-dshow="${esc(t.k)}">Einblenden</button></div>`).join(''):'';
 $('#dpSvL').style.display=DP.clock?'':'none';
 if(DP.led_tiles){$('#dpLedL').style.display='';$('#dpLed').innerHTML='<option value="0">aus</option><option value="1">automatisch (niedrigster Pegel)</option>'+DP.led_tiles.map(t=>`<option value="k:${esc(t.k)}">${esc(t.n)}</option>`).join('');$('#dpLed').value=DP.led==2?'k:'+DP.led_key:String(DP.led)}$('#dpSv').value=DP.saver||0;$('#dpPer').value=DP.per;$('#dpBright').value=DP.bright;$('#dpDim').value=DP.dim;$('#dpAuto').checked=DP.auto;$('#dpNight').value=DP.night;$('#dpThr').value=DP.ldr_thr;
 if(DP.round){document.querySelectorAll('#dpEd .dph select,#dpAdd').forEach(x=>x.style.display='none');['#dpPer','#dpAuto','#dpNight','#dpThr'].forEach(q=>{const e=$(q);if(e)(e.closest('label')||e).style.display='none'});const l=$('#ldrNow');if(l)l.parentNode.style.display='none'}}
$('#dpEd').addEventListener('click',e=>{const b=e.target.closest('button');
 if(b&&b.id=='dpAdd'){DP.P.push({n:DP.per,k:[]});dSel=null;return dpRender()}
 if(b&&b.dataset.dpdel){DP.P.splice(+b.dataset.dpdel,1);dSel=null;return dpRender()}
 const el=e.target.closest('.tl');if(!el)return;const at={p:+el.dataset.p,i:+el.dataset.i},has=DP.P[at.p].k[at.i]!=null;
 if(!dSel){if(has)dSel=at}else if(dSel.p==at.p&&dSel.i==at.i)dSel=null;else{dpMove(dSel,at);dSel=null}dpRender()});
$('#dpEd').addEventListener('change',e=>{const d=e.target.dataset;if(d.pl==null)return;DP.P[+d.pl].n=+e.target.value;dpFix();dSel=null;dpRender()});
$('#dpEd').addEventListener('dragstart',e=>{const el=e.target.closest('.tl');if(!el||el.classList.contains('em'))return;dG={p:+el.dataset.p,i:+el.dataset.i};e.dataTransfer.effectAllowed='move';e.dataTransfer.setData('text/plain','x')});
$('#dpEd').addEventListener('dragover',e=>{const el=e.target.closest('.tl');if(!dG||!el)return;e.preventDefault();document.querySelectorAll('.tl.ov').forEach(x=>x.classList.remove('ov'));el.classList.add('ov')});
$('#dpEd').addEventListener('drop',e=>{const el=e.target.closest('.tl');if(!el||!dG)return;e.preventDefault();dpMove(dG,{p:+el.dataset.p,i:+el.dataset.i});dG=null;dSel=null;dpRender()});
$('#dpEd').addEventListener('dragend',()=>{dG=null;document.querySelectorAll('.tl.ov').forEach(x=>x.classList.remove('ov'))});
$('#dpSel').addEventListener('click',e=>{const b=e.target.closest('button');if(!b||!dSel)return;
 if(b.dataset.dmv){const F=dFlat(),fi=F.findIndex(x=>x.p==dSel.p&&x.i==dSel.i),to=F[fi+(+b.dataset.dmv)];if(to){dpMove(dSel,to);dSel=to}}
 if(b.id=='dpHide'){const k=DP.P[dSel.p].k.splice(dSel.i,1)[0];dT(k).on=false;dSel=null}
 if(b.id=='dpDone')dSel=null;dpRender()});
$('#dpSel').addEventListener('input',e=>{if(e.target.id!='dpName'||!dSel)return;const t=dT(DP.P[dSel.p].k[dSel.i]);if(t)t.n=e.target.value});
$('#dpHid').addEventListener('click',e=>{const b=e.target.closest('button');if(!b||!b.dataset.dshow)return;const t=dT(b.dataset.dshow);if(!t)return;t.on=true;
 let L=DP.P[DP.P.length-1];if(L.k.length>=L.n){L={n:DP.per,k:[]};DP.P.push(L)}L.k.push(t.k);dpRender()});
$('#dpPer').onchange=e=>{DP.per=+e.target.value};
// Speichern: leere Seiten fallen weg, jede Kachel bekommt ihre Seite
$('#bDpSave').onclick=()=>{const P=DP.P.filter(p=>p.k.length),tiles=[];P.forEach((p,pi)=>p.k.forEach(k=>{const t=dT(k);tiles.push({k,on:true,n:t.n||'',pg:pi})}));
 DP.tiles.filter(t=>!t.on).forEach(t=>tiles.push({k:t.k,on:false,n:t.n||''}));
 post('/api/display',{tiles,pl:P.map(p=>p.n),saver:+$('#dpSv').value,...(DP.led_tiles?{led:$('#dpLed').value.startsWith('k:')?2:+$('#dpLed').value,led_key:$('#dpLed').value.startsWith('k:')?$('#dpLed').value.slice(2):''}:{}),per:+$('#dpPer').value,bright:+$('#dpBright').value,dim:+$('#dpDim').value,auto:$('#dpAuto').checked,night:+$('#dpNight').value,ldr_thr:+$('#dpThr').value}).then(()=>{toast('Display gespeichert.');dpLoad()}).catch(e=>toast(e.message,true))};
dpLoad();)HTML";
#endif
#if SAT_OLED
static const char SAT_PAGE_OL_JS[] PROGMEM = R"HTML(async function olLoad(){try{const r=await fetch('/api/oled');if(!r.ok)return;const o=await r.json();$('#olCard').style.display='';$('#olSda').textContent=o.sda;$('#olScl').textContent=o.scl;$('#olMiss').style.display=o.present?'none':'';
 $('#olSrc').innerHTML='<option value="">Automatisch</option><option value="level">Wasserwaage (MPU-6050)</option>'+(o.pts||[]).map(p=>`<option value="${esc(p.id)}">${esc(p.name)}</option>`).join('');$('#olSrc').value=o.src||'';if($('#olSrc').value!==(o.src||''))$('#olSrc').value='';$('#olCon').value=o.con;$('#olOn').checked=o.on;$('#olRot').checked=o.rot}catch(e){}}
$('#bOlSave').onclick=()=>post('/api/oled',{src:$('#olSrc').value,con:+$('#olCon').value,on:$('#olOn').checked,rot:$('#olRot').checked}).then(()=>toast('OLED gespeichert.')).catch(e=>toast(e.message,true));
olLoad();)HTML";
#endif
#if SAT_SHUNT
static const char SAT_PAGE_SH_JS[] PROGMEM = R"HTML(// ---------------- SmartShunt
let SH=null;const shF={shSda:'sda',shScl:'scl',shA:'shunt_a',shMv:'shunt_mv',shCap:'cap_ah',shRh:'rated_h',shFloor:'floor_pct',shCv:'charged_v',shTail:'tail_pct',shDet:'det_min',shPk:'peukert',shCef:'cef_pct',shThr:'thr_a',shTtg:'ttg_min',shAlS:'al_soc',shAlSc:'al_soc_clr',shAlLo:'al_vlo',shAlHi:'al_vhi',shIo:'i_off',shIg:'i_gain',shVo:'v_off',shVg:'v_gain'};
const shN=(v,d,u)=>v==null?'–':String(v.toFixed(d)).replace('.',',')+(u?' '+u:'');
function shLive(){if(!SH)return;const m=SH.live||{},h=SH.hist||{};
 $('#shLive').innerHTML=(m.err?`<b style="color:var(--err)">${esc(m.err)}</b><br>`:'')+(m.alarm?`<b style="color:var(--warn)">Alarm: ${esc(m.alarm)}</b><br>`:'')+
  `<b>${shN(m.v,2,'V')} · ${shN(m.i,2,'A')} · ${shN(m.p,0,'W')}</b> · Ladezustand ${m.soc==null?'unbekannt':shN(m.soc,1,'%')}${m.rem_ah!=null?' ('+shN(m.rem_ah,1,'Ah')+')':''} · Restzeit ${m.ttg_h==null?'–':shN(m.ttg_h,1,'h')} · Shunt ${shN(m.vsh_mv,3,'mV')} · Chip ${shN(m.chip,1,'°C')}`;
 $('#shHist').innerHTML=`Geladen ${shN(h.chg_ah,1,'Ah')} / ${shN(h.chg_kwh,2,'kWh')} · Entladen ${shN(h.dis_ah,1,'Ah')} / ${shN(h.dis_kwh,2,'kWh')} · Zyklen ${h.cycles} · tiefste Entladung ${shN(h.deepest_ah,1,'Ah')} · letzte ${shN(h.last_ah,1,'Ah')} · Synchronisierungen ${h.syncs_auto} auto / ${h.syncs_man} von Hand · vollständige Entladungen ${h.full_dis} · Spannung ${shN(h.v_min,2,'')}–${shN(h.v_max,2,'V')} · max. ${shN(h.i_max_c,1,'A')} laden / ${shN(h.i_max_d,1,'A')} entladen · Alarme ${h.alarms}`}
async function shLoad(full){try{const r=await fetch('/api/shunt');if(!r.ok)return;const j=await r.json();$('#shCard').style.display='';const first=!SH;SH=j;
 if(first||full){const c=j.cfg;for(const id in shF)$('#'+id).value=c[shF[id]];$('#shAddr').value='0x'+c.addr.toString(16);$('#shOn').checked=c.on;$('#shInv').checked=c.inv;$('#shAuto').checked=c.auto_sync;$('#shVd').checked=c.vd_on;$('#shVtx').value=c.vd_tx;$('#shVrx').value=c.vd_rx;$('#shPid').value=c.vd_pid==c.vd_own?'':c.vd_pid}
 shLive()}catch(e){}}
$('#bShSave').onclick=()=>{const b={on:$('#shOn').checked,inv:$('#shInv').checked,auto_sync:$('#shAuto').checked,addr:parseInt($('#shAddr').value,16)||64,vd_on:$('#shVd').checked,vd_tx:+$('#shVtx').value,vd_rx:+$('#shVrx').value,vd_pid:$('#shPid').value.trim()};for(const id in shF)b[shF[id]]=+$('#'+id).value;
 post('/api/shunt',b).then(()=>{toast('SmartShunt gespeichert.');shLoad(1)}).catch(e=>toast(e.message,true))};
const shAct=(b,m)=>post('/api/shunt/action',b).then(()=>{toast(m);shLoad()}).catch(e=>toast(e.message,true));
$('#bShSync').onclick=()=>shAct({act:'sync'},'Auf 100 % gesetzt.');
$('#bShSoc').onclick=()=>{const v=prompt('Ladezustand in %');if(v!=null&&v!=='')shAct({act:'soc',soc:+String(v).replace(',','.')},'Ladezustand gesetzt.')};
$('#bShZero').onclick=()=>{if(confirm('Nur abgleichen, wenn wirklich kein Strom fließt (alle Verbraucher und Lader getrennt). Weiter?'))shAct({act:'zero'},'Nullpunkt übernommen.')};
$('#bShHist').onclick=()=>{if(confirm('Historie löschen? Der Ladezustand bleibt.'))shAct({act:'reset_hist'},'Historie gelöscht.')};
setInterval(()=>shLoad(),2000);shLoad();)HTML";
#endif
#if SAT_SENS
static const char SAT_PAGE_SN_JS[] PROGMEM = R"HTML(// ---------------- Weitere Sensoren
let SN=null;
const SNU={1:['°C','% rF','hPa'],2:['°C','','hPa'],3:['°C','% rF'],4:['°C','% rF'],5:['°C','% rF'],6:['ppm','°C','% rF'],7:['V','A','W'],8:['V','A','W'],9:['°C','% rF'],10:['kg','%'],11:['%'],12:['l/min','l','l heute'],13:['%'],14:['%'],15:['V','V','V','V'],25:['U/min','%','°C']};
const SND={7:{a:100},8:{a:100},10:{a:21000,b:0,c:0,d:11},11:{a:25,b:100},12:{a:450},13:{a:330,b:240,c:33},15:{a:1,b:1,c:1,d:1},25:{mode:1,a:30,b:39,c:20,d:0,hz:25000,src:''}};
const CLIM=[1,2,3,4,5,6,9];
function snPin(i,k,v,need,opt){return `<select data-sn="${i}.${k}" data-num>${opt?`<option value="-1" ${v<0?'selected':''}>– keiner –</option>`:''}${PINS.filter(p=>fits(p,need)).map(p=>`<option value="${p.pin}" ${p.pin==v?'selected':''}>${p.label||'GPIO '+p.pin}${p.note?' – '+esc(p.note):''}</option>`).join('')}</select>`}
const snIn=(i,k,v,a)=>`<input data-sn="${i}.${k}" data-num type="number" value="${v==null?'':v}" ${a||''}>`;
function snLive(i){const l=SN.live[i]||{},u=SNU[SN.list[i].type]||[];let t=(l.v||[]).map((x,j)=>x==null||!u[j]?'':String(x).replace('.',',')+' '+u[j]).filter(Boolean).join(' · ');if(l.status)t+=(t?' · ':'')+l.status;return t||'misst …'}
function snRender(){if(!SN)return;$('#snCard').style.display='';
 $('#snBus').innerHTML=SN.oled?`<p class="hint">I²C-Sensoren hängen am Bus des OLED: SDA GPIO ${SN.bus_sda}, SCL GPIO ${SN.bus_scl}.</p>`:`<div class="row">${fld('I²C SDA',snPin('bus','sda',SN.sda,'out',1))}${fld('I²C SCL',snPin('bus','scl',SN.scl,'out',1))}</div><p class="hint">Gemeinsamer Bus für alle I²C-Sensoren und den MPU-6050 („– keiner –“ = Standard des Boards: SDA ${SN.bus_sda}, SCL ${SN.bus_scl}). VCC an 3,3 V.</p>`;
 let h='';SN.list.forEach((c,i)=>{if(!c.type)return;const t=c.type,ti=SN.types.find(x=>x.id==t)||{};
  h+=`<div class="io"><div class="ioh"><b>Sensor ${i+1}</b><span class="live" id="sl${i}">${esc(snLive(i))}</span><button class="d s" data-sndel="${i}">Entfernen</button></div>
  <div class="row">${fld('Typ',`<select data-sntype="${i}">${SN.types.map(x=>`<option value="${x.id}" ${x.id==t?'selected':''}>${esc(x.name)}</option>`).join('')}</select>`)}${fld('Name',`<input data-sn="${i}.name" value="${esc(c.name||'')}" maxlength="32" placeholder="z. B. Bad">`)}</div><div class="row">`;
  if(ti.i2c)h+=fld('I²C-Adresse',`<input data-sn="${i}.addr" data-hex value="${c.addr?'0x'+c.addr.toString(16):''}" placeholder="0x${(ti.addr||0).toString(16)}">`,'flex:.5');
  if(t==9)h+=fld('Daten an GPIO',snPin(i,'p1',c.p1,'out'));
  if(CLIM.includes(t))h+=fld('Temperatur-Korrektur (°C)',snIn(i,'a',c.a,'step="0.1"'),'flex:.6');
  if(t==7||t==8)h+=fld('Shunt (mΩ)',snIn(i,'a',c.a,'step="0.1" min="0.1"'),'flex:.6')+`<label class="ck"><input type="checkbox" data-sn="${i}.inv" ${c.inv?'checked':''}>Strom umkehren</label>`;
  if(t==10)h+=fld('DT an GPIO',snPin(i,'p1',c.p1,'in'))+fld('SCK an GPIO',snPin(i,'p2',c.p2,'out'))+'</div><div class="row">'+fld('Leergewicht Behälter (kg)',snIn(i,'c',c.c,'step="0.1"'))+fld('Inhalt voll (kg, 0 = nur wiegen)',snIn(i,'d',c.d,'step="0.1"'))+`<button class="s" style="flex:none;align-self:center" data-snact="${i}|tare">Tara (ohne Last)</button><button class="s" style="flex:none;align-self:center" data-snact="${i}|cal">Kalibrieren …</button>`;
  if(t==11)h+=fld('Trig an GPIO',snPin(i,'p1',c.p1,'out'))+fld('Echo an GPIO',snPin(i,'p2',c.p2,'in'))+'</div><div class="row">'+fld('Abstand bei voll (cm)',snIn(i,'a',c.a,'step="1"'))+fld('Abstand bei leer (cm)',snIn(i,'b',c.b,'step="1"'))+`<button class="s" style="flex:none;align-self:center" data-snact="${i}|full">jetzt = voll</button><button class="s" style="flex:none;align-self:center" data-snact="${i}|empty">jetzt = leer</button>`;
  if(t==12)h+=fld('Impuls an GPIO',snPin(i,'p1',c.p1,'in'))+fld('Impulse je Liter',snIn(i,'a',c.a,'step="1" min="1"'))+`<button class="s" style="flex:none;align-self:center" data-snact="${i}|reset">Zähler auf 0</button>`+'</div><div class="row">'+fld('Tankgröße (l, 0 = nur zählen)',snIn(i,'b',c.b,'step="1" min="0"'))+(c.b>0?`<button class="s" style="flex:none;align-self:center" data-snact="${i}|fill">Tank voll</button><button class="s" style="flex:none;align-self:center" data-snact="${i}|add">Nachgefüllt …</button><button class="s" style="flex:none;align-self:center" data-snact="${i}|setl">Inhalt …</button>`:'');
  if(t==13)h+=fld('Geber an Analog-Pin',snPin(i,'p1',c.p1,'adc'))+fld('Vorwiderstand (Ω)',snIn(i,'a',c.a,'step="1" min="1"'))+'</div><div class="row">'+fld('Ω bei leer',snIn(i,'b',c.b,'step="1"'))+fld('Ω bei voll',snIn(i,'c',c.c,'step="1"'))+`<button class="s" style="flex:none;align-self:center" data-snact="${i}|empty">jetzt = leer</button><button class="s" style="flex:none;align-self:center" data-snact="${i}|full">jetzt = voll</button>`;
  if(t==14)h+=fld('Schalter „voll“ an GPIO',snPin(i,'p1',c.p1,'in',1))+fld('Schalter „leer“ an GPIO',snPin(i,'p2',c.p2,'in',1))+`<label class="ck"><input type="checkbox" data-sn="${i}.inv" ${c.inv?'checked':''}>Kontakt meldet High (statt gegen Masse)</label>`;
  if(t==25){const m=c.mode||1,tl=SN.temps||[];
   h+=fld('Art',`<select data-sn="${i}.mode" data-num>${[[1,'4-polig (PWM-Ader)'],[2,'3-polig (über MOSFET)'],[3,'2-polig (über MOSFET)']].map(([v,n])=>`<option value="${v}" ${v==m?'selected':''}>${n}</option>`).join('')}</select>`)+fld('Steuerung (PWM) an GPIO',snPin(i,'p1',c.p1,'out'))+(m!=3?fld('Tacho an GPIO',snPin(i,'p2',c.p2,'in',1)):'');
   h+='</div><div class="row">'+fld('Regeln nach Temperatur',`<select data-sn="${i}.src"><option value="">– bitte wählen –</option>${tl.map(x=>`<option value="${esc(x.id)}" ${x.id==c.src?'selected':''}>${esc(x.name)}</option>`).join('')}${c.src&&!tl.some(x=>x.id==c.src)?`<option value="${esc(c.src)}" selected>${esc(c.src)} (nicht gefunden)</option>`:''}</select>`,'flex:2');
   h+='</div><div class="row">'+fld('Ein ab (°C)',snIn(i,'a',c.a,'step="0.5"'))+fld('Volle Leistung ab (°C)',snIn(i,'b',c.b,'step="0.5"'))+fld('Mindestleistung (%)',snIn(i,'c',c.c,'step="1" min="0" max="100"'))+fld('Anlaufzeit (s)',snIn(i,'d',c.d,'step="0.5" min="0" max="30"'));
   if(m!=1)h+='</div><div class="row">'+fld('PWM-Frequenz',`<select data-sn="${i}.hz" data-num>${[[25000,'25 kHz (leise)'],[100,'100 Hz (einfache MOSFET-Stufe)']].map(([v,n])=>`<option value="${v}" ${v==(c.hz||25000)?'selected':''}>${n}</option>`).join('')}</select>`);
   h+=`<label class="ck"><input type="checkbox" data-sn="${i}.inv" ${c.inv?'checked':''}>Ausgang umkehren</label>`}
  if(t==15)['a','b','c','d'].forEach((k,ch)=>{h+='</div><div class="row">'+fld('A'+ch+': Faktor (0 = aus)',snIn(i,k,c[k],'step="0.001" min="0"'))+`<button class="s" style="flex:none;align-self:center" data-snact="${i}|vcal|${ch}">Abgleichen …</button>`});
  h+='</div>';
  const H={25:'4-polig: Gelb 12 V, Schwarz GND, Blau (PWM) an den Steuer-GPIO, Grün (Tacho) an den Tacho-GPIO mit 10 kΩ nach 3,3 V. Der Lüfter hängt dauernd an 12 V, die Drehzahl kommt über das PWM-Signal (25 kHz); viele 4-polige Lüfter drehen bei 0 % noch langsam weiter. 3- und 2-polig: Logic-Level-MOSFET (z. B. IRLZ44N, AO3400) in der Minusleitung, Gate über 100 Ω an den Steuer-GPIO und 10 kΩ nach GND, Freilaufdiode (z. B. 1N5819) über den Lüfter. 3-polig: Tacho über 1 kΩ an den Tacho-GPIO, 10 kΩ nach 3,3 V – gemessen wird alle 10 s kurz mit voller Leistung. Die Anlaufzeit gibt beim Einschalten erst volle Leistung, damit der Lüfter sicher anläuft. Fehlt die Temperatur länger als 1 min, läuft er voll. Am Panel erscheinen der Lüfter (Leistung einstellen = von Hand), „Automatik“ und mit Tacho „Störung“ (dreht nicht).',15:'Eingänge A0–A3 gegen Masse, höchstens so viel wie VDD (3,3 V) – nie mehr! Höhere Spannungen über einen Spannungsteiler, Faktor = (R1 + R2) / R2, z. B. 100 kΩ / 22 kΩ = 5,545 (bis ca. 18 V). „Abgleichen“: Spannung mit dem Multimeter messen und eintragen, der Faktor wird angepasst. Adresse: ADDR an GND = 0x48, an VDD = 0x49, an SDA = 0x4a, an SCL = 0x4b.',9:'Daten-Pin mit 10 kΩ an 3,3 V (Module haben ihn meist schon).',10:'Wägezelle an E+/E−/A+/A−. Erst ohne Last „Tara“, dann ein bekanntes Gewicht auflegen und „Kalibrieren“. Für die Gasflasche: Leergewicht (steht auf der Flasche) und Inhalt (z. B. 11 kg) eintragen.',11:'JSN-SR04T/HC-SR04 mit 5 V versorgen; Echo über Spannungsteiler (z. B. 1 kΩ/2 kΩ) an den GPIO – 5 V nicht direkt anschließen! Der JSN-SR04T misst erst ab ca. 25 cm.',12:'YF-S201: Signal an den GPIO (interner Pull-up), 5 V und GND. Der Zähler wird jede Minute gesichert. Mit Tankgröße zählt er zusätzlich den Tankinhalt herunter (Tank-Kachel): nach dem Befüllen „Tank voll“, beim Nachfüllen mit dem Kanister „Nachgefüllt …“.',13:'3,3 V – Vorwiderstand – Pin – Geber – Masse. Übliche Geber: EU 240 Ω leer / 33 Ω voll, US 0 Ω leer / 190 Ω voll.',14:'Schalter gegen Masse (interner Pull-up). „voll“ meldet oben erreicht, „leer“ meldet unten unterschritten; dazwischen = 50 %.'};
  if(H[t])h+=`<p class="hint">${H[t]}</p>`;
  h+='</div>'});
 $('#snBody').innerHTML=h||'<p class="hint">Noch kein Sensor – „+ Sensor“ wählen.</p>';
 $('#bSnAdd').style.display=SN.list.some(c=>!c.type)?'':'none'}
async function snLoad(){try{const r=await fetch('/api/sens');if(!r.ok)return;const j=await r.json();const keep=SN&&SN._dirty;if(!keep)SN=j;else SN.live=j.live;snRender()}catch(e){}}
function snLiveUpd(){if(!SN||!SN._dirty)return snLoad();fetch('/api/sens').then(r=>r.json()).then(j=>{SN.live=j.live;SN.list.forEach((c,i)=>{const e=$('#sl'+i);if(e)e.textContent=snLive(i)})}).catch(()=>{})}
$('#snCard').addEventListener('change',e=>{const t=e.target;if(t.dataset.sntype!=null){const i=+t.dataset.sntype,ty=+t.value;SN.list[i]=Object.assign({type:ty,name:SN.list[i].name||'',p1:-1,p2:-1,addr:0,a:0,b:0,c:0,d:0,inv:false},SND[ty]||{});SN._dirty=1;return snRender()}
 const k=t.dataset.sn;if(!k)return;const [i,f]=k.split('.');let v=t.type=='checkbox'?t.checked:t.value;if(t.dataset.num!=null)v=v===''?0:+v;if(t.dataset.hex!=null)v=v?parseInt(v,16)||0:0;if(i=='bus')SN[f]=v;else SN.list[+i][f]=v;SN._dirty=1;const L=i=='bus'?null:SN.list[+i];if(L&&L.type==25&&f=='mode'){Object.assign(L,v==1?{c:20,d:0,hz:25000}:{c:40,d:2});if(v==3)L.p2=-1;snRender()}});
$('#snCard').addEventListener('input',e=>{if(SN&&e.target.dataset.sn)SN._dirty=1});
$('#snCard').addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;
 if(b.dataset.sndel!=null){SN.list[+b.dataset.sndel]={type:0};SN._dirty=1;return snRender()}
 if(b.dataset.snact){const [i,a,ch]=b.dataset.snact.split('|');if(SN._dirty)return toast('Erst speichern.',true);let kg,v;if(a=='cal'){kg=prompt('Bekanntes Gewicht, das jetzt auf der Waage liegt (kg)');if(!kg)return;kg=+kg.replace(',','.')}
  if(a=='vcal'){v=prompt('Spannung, die das Multimeter jetzt an A'+ch+' bzw. vor dem Spannungsteiler misst (V)');if(!v)return;v=+v.replace(',','.')}
  let l;if(a=='add'||a=='setl'){l=prompt(a=='add'?'Wie viele Liter wurden nachgefüllt?':'Wie viele Liter sind jetzt im Tank?');if(!l)return;l=+l.replace(',','.')}
  post('/api/sens/action',{slot:+i,act:a,kg,ch:ch==null?undefined:+ch,v,l}).then(()=>{toast('Übernommen.');snLoad()}).catch(er=>toast(er.message,true))}});
$('#bSnAdd').onclick=()=>{const i=SN.list.findIndex(c=>!c.type);if(i<0)return;const ty=SN.types[0].id;SN.list[i]=Object.assign({type:ty,name:'',p1:-1,p2:-1,addr:0,a:0,b:0,c:0,d:0,inv:false},SND[ty]||{});SN._dirty=1;snRender()};
$('#bSnSave').onclick=()=>post('/api/sens',{sda:SN.sda,scl:SN.scl,list:SN.list}).then(()=>{toast('Sensoren gespeichert.');SN._dirty=0;snLoad();setTimeout(load,1500)}).catch(e=>toast(e.message,true));
setInterval(snLiveUpd,5000);
snLoad();)HTML";
#endif
#if WITH_BMS && SAT_BLE_SENS
// Akku-Modul (wie im Victron-Display, vicdisp/vd_page.h): alle Geraete in einer Karte. Die Werte gehen ans Panel und
// erscheinen dort wie eigene Geraete; bedienen geht hier und am Panel.
static const char SAT_PAGE_BM_CARD[] PROGMEM = R"HTML(<div class="card" id="bmCard" style="display:none"><h2>Akkus, Power Stations, Heizung, Kühlbox und Sensoren</h2>
<p class="hint">Bluetooth-Geräte wie am Panel: Akkus mit eigenem BMS (Super B, Power Quarry, Daly/Bulltron, JBD, JK, LiTime, Renogy, Eco-Worthy, ANT, Vatrer, Liontron), Renogy-Laderegler, DC-DC-Lader und Wechselrichter, Power Stations (Bluetti, Allpowers, Anker SOLIX, EcoFlow, BrightEMS), China-Dieselheizung, Kompressor-Kühlbox sowie Ruuvi, SwitchBot, BTHome und Simarine. Alle Werte gehen ans Panel und erscheinen dort wie eigene Geräte; Ausgänge, Heizung und Kühlbox lassen sich hier und am Panel bedienen. Die App des Herstellers vorher schließen – viele Geräte sprechen nur mit einem. Beta, ungetestet.</p>
<p class="hint" id="bmOff" style="display:none"><b>Ausgeschaltet:</b> oben unter „Bluetooth-Geräte auswerten“ den Haken bei „Akkus, Power Stations …“ setzen und speichern.</p>
<div id="bmList"></div>
<div class="row" style="margin-top:8px"><button id="bBmScan" style="flex:none">Geräte suchen</button></div>
<div id="efBox" style="display:none;margin-top:10px"><h2 style="font-size:14px">EcoFlow-Konto</h2><p class="hint" id="efState"></p><div class="row"><label class="f"><span>E-Mail</span><input id="efMail" type="email" autocomplete="username"></label><label class="f"><span>Passwort (wird nicht gespeichert)</span><input id="efPw" type="password" autocomplete="current-password"></label></div><div class="row"><button id="bEfLogin" style="flex:none">Anmelden und Benutzer-ID holen</button></div><p class="hint">EcoFlow-Power-Stations verlangen die Benutzer-ID des Kontos. Der Satellit holt sie einmal über das Internet (WLAN mit Internet nötig).</p></div>
<div id="bmFound"></div>
<details style="margin-top:10px"><summary class="hint">Protokoll (für die Fehlersuche)</summary><pre id="bmLog" class="mono" style="white-space:pre-wrap;font-size:12px"></pre></details></div>
)HTML";
static const char SAT_PAGE_BM_JS[] PROGMEM = R"HTML(// ---------------- Akku-Modul
const BMN={1:'Super B',2:'Power Quarry',3:'Power Quarry',4:'Daly/Bulltron',5:'JBD',6:'JK-BMS',7:'LiTime',8:'Renogy',9:'Eco-Worthy',10:'ANT',11:'Vatrer',12:'Renogy BT-1/BT-2',13:'Renogy Laderegler',14:'Renogy DC-DC-Lader',15:'Renogy Wechselrichter',16:'Renogy Smart Shunt',17:'Renogy Pro',18:'Bluetti',19:'Allpowers',20:'Anker SOLIX',21:'Anker SOLIX C300',22:'Anker SOLIX Gen 2',23:'Anker SOLIX F3800',24:'EcoFlow',25:'EcoFlow',26:'SuperSense Tankmodul (Beta)',27:'Ruuvi',28:'SwitchBot',29:'Simarine STRx',30:'BTHome',31:'Dieselheizung',32:'Kühlbox',33:'BrightEMS (Fossibot/AFERIY)',35:'Liontron'};
function bmRender(){const B=S.bms;if(!B)return;$('#bmCard').style.display='';$('#bmOff').style.display=S.ble.bms?'none':'';
 if(document.activeElement&&document.activeElement.closest('#bmList'))return;
 const row=x=>`<div class="dev"><div class="t"><input value="${esc(x.name)}" data-bmn="${x.mac}" maxlength="32">
  <div class="v">${esc(x.model)} · ${x.has?esc(x.sum)+' · '+(x.connected?age(x.age):'getrennt'):esc(x.status)} · <span class="mono">${x.mac}</span></div>
  <div class="v">PIN / Passwort: <input data-bmp="${x.mac}" maxlength="32" style="width:7em;padding:4px 8px" placeholder="${x.pin?'gespeichert':'keine'}">${x.pin_need&&!x.pin?' <b style="color:var(--err)">– Gerät verlangt eine PIN</b>':''}</div></div>
  ${x.ac!=null?`<button data-bmo="${x.mac}" data-ac="1" data-on="${x.ac==1?0:1}">AC ${x.ac==1?'aus':'ein'}</button>`:''}${x.dc!=null?`<button data-bmo="${x.mac}" data-ac="0" data-on="${x.dc==1?0:1}">DC ${x.dc==1?'aus':'ein'}</button>`:''}${x.usb!=null?`<button data-bmo="${x.mac}" data-ac="2" data-on="${x.usb==1?0:1}">USB ${x.usb==1?'aus':'ein'}</button>`:''}${x.dev==8?`<button data-bmh="${x.mac}" data-w="0" data-v="${x.hon==1?0:1}">Heizung ${x.hon==1?'aus':'ein'}</button><button data-bmh="${x.mac}" data-w="${x.hmode==2?2:1}" data-v="${x.hmode==2?(x.hset||20)-1:(x.hlv||5)-1}">−</button><button data-bmh="${x.mac}" data-w="${x.hmode==2?2:1}" data-v="${x.hmode==2?(x.hset||20)+1:(x.hlv||5)+1}">+</button>`:''}${x.dev==9&&x.fon!=null?`<button data-bmf="${x.mac}" data-w="0" data-v="${x.fon==1?0:1}">Kühlbox ${x.fon==1?'aus':'ein'}</button><button data-bmf="${x.mac}" data-w="1" data-v="${x.fset-1}">−</button><button data-bmf="${x.mac}" data-w="1" data-v="${x.fset+1}">+</button>`:''}<button class="d" data-bmr="${x.mac}">Entfernen</button></div>`;
 $('#bmList').innerHTML=B.devices.length?B.devices.map(row).join(''):'<p class="hint">Noch kein Gerät eingerichtet.</p>';
 $('#bBmScan').disabled=!S.ble.bms||B.scanning||B.devices.length>=B.max;$('#bBmScan').textContent=B.scanning?'Suche läuft …':'Geräte suchen';
 $('#bmFound').innerHTML=B.scanning||B.found.length?'<h2 style="margin-top:12px">Gefunden</h2>'+(B.found.length?B.found.map((f,i)=>`<div class="dev"><div class="t">${esc(f.name||'Gerät')} <span class="mono">${f.mac}</span><div class="v">${BMN[f.model]||'Power Quarry'+(f.product?' '+esc(f.product):'')} · Signal ${sig(f.rssi)}${f.configured?', eingerichtet':''}</div></div><button data-bma="${i}" ${f.configured?'disabled':''}>Hinzufügen</button></div>`).join(''):'<p class="hint">Noch nichts gefunden … Gerät eingeschaltet und in der Nähe?</p>'):'';
 $('#efBox').style.display=B.ecoflow?'':'none';if(B.ecoflow)$('#efState').textContent=(B.ef_uid_set?'Benutzer-ID gespeichert ('+(B.ef_uid_hint||'')+').':'Noch keine Benutzer-ID.')+(B.ef_login_text?' '+B.ef_login_text:'');
 $('#bmLog').textContent=(B.log||[]).join('\n')||'–'}
{const r0=render;render=function(){r0();bmRender()}}
function bmAddDlg(f){const o=document.createElement('div');o.style.cssText='position:fixed;inset:0;background:rgba(0,0,0,.6);display:flex;align-items:center;justify-content:center;padding:16px;z-index:9';
 o.innerHTML=`<div class="card" style="width:100%;max-width:380px;margin:0"><h2>Gerät hinzufügen</h2><p class="hint mono">${esc(f.name||'')} ${f.mac}</p>
 <label class="f"><span>Name, z. B. „Bordbatterie“</span><input id="dN" maxlength="32"></label>
 <label class="f"><span>Ist eine Kopplungs-PIN bzw. ein Schlüssel nötig?</span><select id="dQ"><option value="0">Nein</option><option value="1">Ja</option></select></label>
 <label class="f" id="dPl" style="display:none"><span>PIN bzw. Passwort aus der App des Herstellers (Simarine/BTHome: Schlüssel, 32 Zeichen)</span><input id="dP" maxlength="32" autocomplete="off"></label>
 <div style="display:flex;gap:8px;justify-content:flex-end"><button id="dC">Abbrechen</button><button class="p" id="dO">Hinzufügen</button></div></div>`;
 document.body.appendChild(o);const q=s=>o.querySelector(s);q('#dN').value=f.name||'Gerät';q('#dQ').value=f.model==1?'1':'0';if(f.model==27||f.model==28)q('#dQ').parentNode.style.display='none';
 const sh=()=>{q('#dPl').style.display=q('#dQ').value=='1'?'':'none'};sh();q('#dQ').onchange=()=>{sh();if(q('#dQ').value=='1')q('#dP').focus()};
 q('#dC').onclick=()=>o.remove();
 q('#dO').onclick=()=>{const pin=q('#dQ').value=='1'?q('#dP').value.replace(/[^0-9A-Za-z]/g,''):'';if(q('#dQ').value=='1'&&!pin)return toast('Bitte die PIN bzw. das Passwort eingeben.',true);
  o.remove();act('/api/bms',{add:{mac:f.mac,addr_type:f.addr_type,name:q('#dN').value.trim()||'Gerät',model:f.model,cap:f.cap,cells:f.cells,pin:pin}},pin?'Eingerichtet – koppele mit PIN …':'Eingerichtet – verbinde …')}}
$('#bBmScan').onclick=()=>act('/api/bms',{scan:true},'Suche gestartet (1 Minute).');
$('#bEfLogin').onclick=()=>{const m=$('#efMail').value.trim(),w=$('#efPw').value;if(!m||!w)return toast('E-Mail und Passwort eingeben.',true);act('/api/bms',{ef_login:{email:m,password:w}},'Anmeldung läuft …');$('#efPw').value=''};
document.addEventListener('change',e=>{const t=e.target,d=t.dataset;
 if(d.bmn)act('/api/bms',{rename:{mac:d.bmn,name:t.value}},'Name gespeichert.');
 if(d.bmp)act('/api/bms',{pin:{mac:d.bmp,pin:t.value}},'PIN gespeichert – verbinde neu.')});
document.addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;const d=b.dataset;
 if(d.bmr&&confirm('Gerät entfernen?'))act('/api/bms',{remove:d.bmr});
 if(d.bmo)act('/api/bms',{output:{mac:d.bmo,ac:d.ac=='1',usb:d.ac=='2',on:d.on=='1'}},'Gesendet.');
 if(d.bmh)act('/api/bms',{heat:{mac:d.bmh,what:+d.w,value:+d.v}},'Gesendet.');
 if(d.bmf)act('/api/bms',{fridge:{mac:d.bmf,what:+d.w,value:+d.v}},'Gesendet.');
 if(d.bma)bmAddDlg(S.bms.found[+d.bma])});
)HTML";
#endif
#if WITH_LIN
// Heizung am LIN-Bus (Truma CP Plus, Combi direkt, Alde): Einstellungen; bedient wird am Panel wie eine eigene Heizung
static const char SAT_PAGE_LIN_CARD[] PROGMEM = R"HTML(<div class="card" id="lnCard" style="display:none"><h2>Heizung per Kabel (LIN / UART)</h2>
<p class="hint">Truma CP Plus (der Satellit spielt die iNet Box), Truma Combi direkt (ohne CP Plus, der Satellit ist Master) oder Alde Compact 3020/3030 – dazu ein LIN-Transceiver (z. B. TJA1021) an einer seriellen Schnittstelle. Autoterm Air 2D/4D (Planar) direkt per UART mit 5-V-Pegelwandler. Webasto am W-Bus mit LIN-Transceiver. Die Heizung erscheint am Panel als eigene Kachel und wird dort bedient – wie eine Heizung am Panel. Beta, ungetestet.</p>
<div class="row"><label class="f"><span>Heizung</span><select id="lnDev"></select></label><label class="f"><span>Schnittstelle</span><select id="lnUart"></select></label></div>
<div class="row"><label class="f"><span>RX (GPIO, vom Transceiver)</span><input id="lnRx" type="number" min="-1" max="48"></label><label class="f"><span>TX (GPIO, zum Transceiver)</span><input id="lnTx" type="number" min="-1" max="48"></label><label class="f"><span>Freigabe EN/SLP (GPIO, -1 = fest)</span><input id="lnEn" type="number" min="-1" max="48"></label></div>
<div class="row" id="lnCv" style="display:none"><label class="ck"><input type="checkbox" id="lnDiesel">Combi D (Diesel)</label><label class="ck"><input type="checkbox" id="lnEl">mit Heizstab (E)</label></div>
<div id="lnAt" style="display:none"><div class="row"><label class="f"><span>Temperaturfühler</span><select id="lnAtS"><option value="0">Fühler der Heizung</option><option value="3">Externer Fühler</option></select></label></div>
<div class="row"><label class="f"><span>Bedienteil: Schnittstelle</span><select id="lnPu"></select></label><label class="f"><span>Bedienteil: RX (GPIO, -1 = ohne)</span><input id="lnPr" type="number" min="-1" max="48"></label><label class="f"><span>Bedienteil: TX (GPIO, -1 = ohne)</span><input id="lnPt" type="number" min="-1" max="48"></label></div>
<p class="hint">5-V-Pegel: Pegelwandler bzw. Trenner (z. B. ADUM1201) zwischen Heizung und ESP32. Ohne Bedienteil fragt der Satellit die Heizung selbst ab (Bedienteil abstecken); mit Bedienteil reicht er alles durch und fügt nur Befehle ein. Beta, ungetestet.</p><p class="hint" id="lnRaw"></p></div>
<div id="lnWb" style="display:none"><div class="row"><label class="f"><span>Laufzeit je Einschalten (Minuten)</span><select id="lnWmin"><option>10</option><option>20</option><option>30</option><option>45</option><option>60</option><option>90</option><option>120</option></select></label></div>
<p class="hint">W-Bus-Leitung an LIN des Transceivers (ohne Master-Widerstand), 12 V und Masse dazu. Der Satellit ersetzt Uhr bzw. Telestart. Beta, ungetestet.</p></div>
<div id="lnAlde" style="display:none"><div class="row"><label class="f"><span>Modell</span><select id="lnModel"><option value="3020">Compact 3020</option><option value="3030">Compact 3030</option><option value="3031">Compact 3030 Plus</option></select></label>
<label class="f"><span>Baudrate</span><select id="lnBaud"><option value="19200">19200</option><option value="9600">9600</option></select></label>
<label class="f"><span>Prüfsumme</span><select id="lnCks"><option value="0">automatisch</option><option value="1">klassisch</option><option value="2">erweitert</option></select></label></div>
<div class="row"><label class="f"><span>Roter Bus: Schnittstelle</span><select id="lnRu"></select></label><label class="f"><span>Roter Bus: RX (GPIO, -1 = keiner)</span><input id="lnRr" type="number" min="-1" max="48"></label></div></div>
<p class="hint" id="lnStat"></p>
<div class="row"><button class="p" id="bLnSave" style="flex:none">Speichern</button></div></div>
)HTML";
static const char SAT_PAGE_LIN_JS[] PROGMEM = R"HTML(// ---------------- Heizung am LIN-Bus
let lnFilled=false;
function lnRender(){const L=S.lin;if(!L)return;$('#lnCard').style.display='';
 if(!lnFilled){lnFilled=true;const dv=$('#lnDev');dv.innerHTML='';dv.add(new Option('Aus',0));if(L.cp)dv.add(new Option('Truma CP Plus',1));if(L.combi)dv.add(new Option('Truma Combi direkt (ohne CP Plus)',3));if(L.alde)dv.add(new Option('Alde Compact',2));if(L.at)dv.add(new Option('Autoterm Air 2D/4D (Planar, UART)',4));if(L.wb)dv.add(new Option('Webasto W-Bus (Thermo Top, Air Top)',5));
  for(const s of ['#lnUart','#lnRu','#lnPu']){const u=$(s);u.innerHTML='';for(let i=1;i<L.uart_n;i++)u.add(new Option('UART'+i,i))}
  dv.value=L.dev;$('#lnUart').value=L.uart;$('#lnRx').value=L.rx;$('#lnTx').value=L.tx;$('#lnEn').value=L.en;$('#lnModel').value=L.model;$('#lnBaud').value=L.baud;$('#lnCks').value=L.cks;$('#lnRu').value=L.red_uart;$('#lnRr').value=L.red_rx;$('#lnPu').value=L.red_uart;$('#lnPr').value=L.dev==4?L.red_rx:-1;$('#lnPt').value=L.ptx;$('#lnAtS').value=L.cv==3?3:0;$('#lnWmin').value=L.wmin||60;
  $('#lnDiesel').checked=!!(L.cv&1);$('#lnEl').checked=!!(L.cv&2);lnBox()}
 $('#lnRaw').textContent=L.raw&&L.dev==4?'Letzter Status: '+L.raw:'';const st=L.state;$('#lnStat').textContent=L.dev==0?'Aus.':L.status?'Fehler: '+L.status:st?(st.con?'Verbunden':'Keine Verbindung')+(st.room!=null?' · Raum '+num(st.room,1,'°C'):'')+(st.tgt!=null?' · Soll '+num(st.tgt,1,'°C'):'')+(st.wat_t!=null?' · Wasser '+num(st.wat_t,0,'°C'):'')+(st.status?' · '+st.status:''):'Läuft – warte auf die Heizung …'}
function lnBox(){const v=+$('#lnDev').value;$('#lnAlde').style.display=v==2?'':'none';$('#lnCv').style.display=v==3?'':'none';$('#lnAt').style.display=v==4?'':'none';$('#lnWb').style.display=v==5?'':'none';$('#lnEn').closest('label').style.display=v==4?'none':''}
$('#lnDev').onchange=lnBox;
{const r1=render;render=function(){r1();lnRender()}}
const lnN=id=>{const v=$(id).value;return v===''?-1:+v};
$('#bLnSave').onclick=()=>{const at=+$('#lnDev').value==4;post('/api/lin',{dev:+$('#lnDev').value,uart:+$('#lnUart').value,rx:lnN('#lnRx'),tx:lnN('#lnTx'),en:lnN('#lnEn'),model:+$('#lnModel').value,baud:+$('#lnBaud').value,cks:+$('#lnCks').value,red_uart:+$(at?'#lnPu':'#lnRu').value,red_rx:lnN(at?'#lnPr':'#lnRr'),ptx:lnN('#lnPt'),wmin:+$('#lnWmin').value,cv:at?+$('#lnAtS').value:($('#lnDiesel').checked?1:0)|($('#lnEl').checked?2:0)})
 .then(()=>{toast('Gespeichert – die Heizung startet.');lnFilled=false;load()}).catch(e=>{toast(e.message,true);lnFilled=false;load()})};
)HTML";
#endif
#if WITH_CIBUS
// Kuehlschrank am CI-BUS (seit 0.2.66, Beta): eigener Anschluss neben der Heizung; Werte/Bedienen am Panel
static const char SAT_PAGE_CI_CARD[] PROGMEM = R"HTML(<div class="card" id="ciCard" style="display:none"><h2>Kühlschrank am CI-BUS</h2>
<p class="hint">Dometic- oder Thetford-Kühlschrank, weitere Dometic-Geräte und die Truma-Klimaanlage Aventa/Saphir am CI-BUS (LIN, 19200 Baud). Eigener Anschluss neben der Heizung per Kabel – beide laufen gleichzeitig, dafür ein zweiter LIN-Transceiver (z. B. TJA1020/TJA1021) an einer anderen Schnittstelle und anderen Pins. Am Panel erscheinen die Werte unter diesem Satelliten (Kühlschrank, Störung, Kühlstufe, Betriebsart …), die Truma-Klimaanlage zusätzlich als Klima-Kachel. Beta, an keinem Gerät getestet.</p>
<div class="row"><label class="f"><span>Gerät</span><select id="ciDev"><option value="0">Aus</option><option value="2">Dometic RC10 / RCL10.4 (Kompressor)</option><option value="3">Dometic RM / RML (Absorber)</option><option value="1">Thetford N3000 / N4000 / T2000 (nur lesen)</option><option value="4">Kein Kühlschrank (nur weitere Geräte)</option></select></label></div>
<div id="ciPins"><div class="row"><label class="f"><span>Schnittstelle</span><select id="ciUart"></select></label><label class="f"><span>RX (GPIO, vom Transceiver)</span><input id="ciRx" type="number" min="-1" max="48"></label><label class="f"><span>TX (GPIO, zum Transceiver)</span><input id="ciTx" type="number" min="-1" max="48"></label><label class="f"><span>Freigabe EN/SLP (GPIO, -1 = fest)</span><input id="ciEn" type="number" min="-1" max="48"></label></div>
<div id="ciMore"><div class="row"><label class="ck"><input type="checkbox" id="ciX1">Dometic-Wechselrichter</label><label class="ck"><input type="checkbox" id="ciX2">Dometic-Solarregler</label><label class="ck"><input type="checkbox" id="ciX4">Dometic-Ladegerät</label></div>
<div class="row"><label class="f"><span>Klimaanlage</span><select id="ciAc"><option value="0">keine</option><option value="8">Dometic (nur Anzeige)</option><option value="16">Truma Aventa / Saphir</option></select></label></div>
<p class="hint">Wechselrichter, Solarregler, Lader und Dometic-Klima nur Anzeige – Einstellungen und Schutzgrenzen schickt der Satellit bewusst nicht.</p></div>
<div class="row" id="ciCtlRow"><label class="ck"><input type="checkbox" id="ciCtl">Schalten erlauben (Kühlschrank an/aus, Kühlstufe, Betriebsart bzw. Energie; Truma-Klimaanlage)</label></div>
<p class="hint">CI-BUS-Leitung an LIN des Transceivers, Masse dazu. Führt schon ein Bordpanel den Bus (Master), hört der Satellit nur mit und schaltet nicht; sonst fragt er selbst ab – dann am Transceiver den Master-Jumper bzw. 1-kΩ-Widerstand setzen. RX = TX-Ausgang des Transceivers, TX = dessen RX-Eingang – kommt nichts an, beide tauschen. ESP32-C3/C6 haben nur eine freie Schnittstelle (UART1): Heizung per Kabel und CI-BUS gehen dort nur einzeln. Mithören ohne Einrichten: Diagnose-Seite → Bus-Mitschnitt → CI-BUS.</p></div>
<p class="hint" id="ciStat"></p><p class="hint" id="ciScan"></p>
<div class="row"><button class="p" id="bCiSave" style="flex:none">Speichern</button><button id="bCiScan" style="flex:none">Gerät am Bus erkennen</button></div></div>
)HTML";
static const char SAT_PAGE_CI_JS[] PROGMEM = R"HTML(// ---------------- CI-BUS
let ciFilled=false;
function ciRender(){const C=S.cibus;if(!C)return;$('#ciCard').style.display='';
 if(!ciFilled){ciFilled=true;const u=$('#ciUart');u.innerHTML='';for(let i=1;i<C.uart_n;i++)u.add(new Option('UART'+i,i));
  $('#ciDev').value=C.dev;u.value=C.uart;$('#ciRx').value=C.rx;$('#ciTx').value=C.tx;$('#ciEn').value=C.en;$('#ciCtl').checked=!!C.ctl;
  for(const b of [1,2,4])$('#ciX'+b).checked=!!(C.ext&b);$('#ciAc').value=C.ext&8?8:C.ext&16?16:0;ciBox()}
 $('#ciStat').textContent=C.dev==0?'Aus.':C.status?'Fehler: '+C.status:'Schnittstelle läuft'+(C.raw?' · '+C.raw:'');
 $('#ciScan').textContent=C.scan||'';const b=$('#bCiScan');b.disabled=!!C.scanning;b.textContent=C.scanning?'Erkennen läuft …':'Gerät am Bus erkennen'}
function ciBox(){const v=+$('#ciDev').value,ac=+$('#ciAc').value;$('#ciPins').style.display=v?'':'none';$('#ciMore').style.display=v&&v!=1?'':'none';$('#ciCtlRow').style.display=v==2||v==3||(v==4&&ac==16)?'':'none'}
$('#ciDev').onchange=ciBox;$('#ciAc').onchange=ciBox;
{const r1=render;render=function(){r1();ciRender()}}
const ciN=id=>{const v=$(id).value;return v===''?-1:+v};
$('#bCiSave').onclick=()=>{const v=+$('#ciDev').value;let ext=0;if(v&&v!=1){for(const b of [1,2,4])if($('#ciX'+b).checked)ext|=b;ext|=+$('#ciAc').value}
 post('/api/cibus',{dev:v,uart:+$('#ciUart').value,rx:ciN('#ciRx'),tx:ciN('#ciTx'),en:ciN('#ciEn'),ctl:$('#ciCtl').checked,ext})
 .then(()=>{toast(v?'Gespeichert – der CI-BUS startet.':'Gespeichert.');ciFilled=false;load()}).catch(e=>{toast(e.message,true);ciFilled=false;load()})};
$('#bCiScan').onclick=()=>post('/api/cibus',{scan:true}).then(()=>{toast('Erkennen läuft …');load()}).catch(e=>toast(e.message,true));
)HTML";
#endif
static const char SAT_PAGE_IR_CARD[] PROGMEM = R"HTML(<div class="card" id="irCard"><h2>IR-Sender (Infrarot, Beta)</h2>
<p class="hint">Der Satellit als Fernbedienung: eine oder mehrere IR-LEDs (940 nm) über einen Transistor an einem GPIO, in alle Richtungen verteilt, damit sie jedes Gerät im Wohnwagen erreichen. Die Geräte erscheinen am Panel als Kachel „Klima“ und werden dort bedient. IR hat keine Rückmeldung – angezeigt wird, was zuletzt gesendet wurde. Ab Werk aus.</p>
<div class="row"><label class="f"><span>IR-LED (GPIO, -1 = aus)</span><input id="irPin" type="number" min="-1" max="48"></label></div>
<div class="row"><label class="ck"><input type="checkbox" id="irMf">MaxxFan Deluxe (Dachlüfter)</label></div>
<p class="hint" id="irStat"></p>
<div class="row"><button class="p" id="bIrSave" style="flex:none">Speichern</button></div>
<h2 style="margin-top:16px">Tasten anlernen (z. B. Truma Saphir)</h2>
<p class="hint">Für Geräte, deren Code nicht bekannt ist: ein IR-Empfänger (TSOP38238 oder VS1838B, 3,3 V) an einem zweiten GPIO nimmt die Tasten der Original-Fernbedienung auf. Jede Taste erscheint am Panel als Schalter. Mit „An“- und „Aus“-Code ist es ein Schalter mit Zustand, nur mit „An“-Code ein Taster. Klimaanlagen senden mit jeder Taste den ganzen Zustand – also z. B. „Kühlen 22 °C“ als eine Taste und „Aus“ als zweite anlernen.</p>
<div class="row"><label class="f"><span>IR-Empfänger (GPIO, -1 = aus)</span><input id="irRx" type="number" min="-1" max="48"></label><button id="bIrRx" style="flex:none">Speichern</button></div>
<p class="hint" id="irLmsg"></p>
<div id="irKeys"></div></div>
)HTML";
static const char SAT_PAGE_IR_JS[] PROGMEM = R"HTML(// ---------------- IR-Sender
let irFilled=false;
function irRender(){const I=S.ir;if(!I)return;
 if(!irFilled){irFilled=true;$('#irPin').value=I.pin;$('#irMf').checked=!!(I.dev&1)}
 $('#irStat').textContent=I.pin<0?'Aus.':I.err?'Fehler: '+I.err:I.ready?'Bereit – '+I.sent+' Befehle gesendet':'Nicht bereit';
 if(!irKeysFilled&&I.keys){irKeysFilled=true;$('#irRx').value=I.rx;
  $('#irKeys').innerHTML=I.keys.map((k,i)=>'<div class="row" style="align-items:flex-end"><label class="f"><span>Taste '+(i+1)+' <b id="irKs'+i+'"></b></span><input id="irKn'+i+'" maxlength="24"></label>'
   +'<button data-irl="'+i+'" style="flex:none">An anlernen</button><button data-irl="'+i+'" data-off="1" style="flex:none">Aus anlernen</button>'
   +'<button data-irt="'+i+'" style="flex:none">Testen</button><button class="d" data-ird="'+i+'" style="flex:none">Entfernen</button></div>').join('');
  I.keys.forEach((k,i)=>{const e=$('#irKn'+i);e.value=k.n;e.onchange=()=>post('/api/ir',{key:i,name:e.value}).then(()=>toast('Gespeichert.')).catch(x=>toast(x.message,true))});
  $('#irKeys').querySelectorAll('[data-irl]').forEach(b=>b.onclick=()=>post('/api/ir',{learn:+b.dataset.irl,off:!!b.dataset.off}).then(load).catch(x=>toast(x.message,true)));
  $('#irKeys').querySelectorAll('[data-irt]').forEach(b=>b.onclick=()=>post('/api/ir',{test:+b.dataset.irt}).then(()=>toast('Gesendet.')).catch(x=>toast(x.message,true)));
  $('#irKeys').querySelectorAll('[data-ird]').forEach(b=>b.onclick=()=>{if(confirm('Codes dieser Taste löschen?'))post('/api/ir',{del:+b.dataset.ird}).then(load).catch(x=>toast(x.message,true))})}
 (I.keys||[]).forEach((k,i)=>{const e=$('#irKs'+i);if(e)e.textContent=(k.on?'– An ✓':'– leer')+(k.off?' · Aus ✓':'')});
 $('#irLmsg').textContent=(I.learn>=0?'Taste '+(I.learn+1)+(I.loff?' (Aus)':' (An)')+': ':'')+(I.lmsg||'')+(I.rx>=0?' · Speicher '+I.used+' / '+I.cap+' Byte':'')}
let irKeysFilled=false;
$('#bIrRx').onclick=()=>{const v=$('#irRx').value;post('/api/ir',{rx:v===''?-1:+v}).then(()=>{toast('Gespeichert.');irKeysFilled=false;load()}).catch(e=>toast(e.message,true))};
{const r2=render;render=function(){r2();irRender()}}
$('#bIrSave').onclick=()=>{const v=$('#irPin').value;post('/api/ir',{pin:v===''?-1:+v,dev:($('#irMf').checked?1:0)|((S.ir&&S.ir.dev)&2)})
 .then(()=>{toast('Gespeichert.');irFilled=false;load()}).catch(e=>{toast(e.message,true);irFilled=false;load()})};
)HTML";
#if !defined(WITH_SAT_TRUMAC) || WITH_SAT_TRUMAC
// Truma Trumatic C (Bedienteil-Ersatz, sat_trumac.cpp): Einstellungen und Ausprobieren; bedient wird am Panel
static const char SAT_PAGE_TC_CARD[] PROGMEM = R"HTML(<div class="card" id="tcCard"><h2>Truma Trumatic C (Bedienteil-Ersatz, Beta)</h2>
<p class="hint">Ersetzt das analoge Bedienteil der Trumatic C 3402, C 4002, C 6002 und C 6002 EH – Belegung nach Trumas Schnittstellenbeschreibung: Relais K1 „Ein“ (X2-9/10 an X2-4, Sommer und Winter), Relais K2 „Winter“ (X2-9/10 an X2-7), PhotoMOS für Boiler 40 °C und die Widerstandskette statt Drehknopf, Optokoppler für die Lampen. Am Panel erscheint eine Heizungskachel (Soll 5–30 °C wie die Skala des Drehknopfs). Schaltplan und Messungen: Wiki-Seite „Heizung Trumatic C“. Vorher am alten Bedienteil nachmessen, nur spannungslos verdrahten. Beta, an keiner Heizung getestet. Ab Werk aus.</p>
<div class="row"><label class="ck"><input type="checkbox" id="tcOn">Trumatic C einschalten</label></div>
<div class="row" id="tcPins"></div>
<div class="row" id="tcDefRow" style="display:none"><button id="bTcDef" style="flex:none">Belegung aus dem Wiki (ESP32-C3 Super Mini)</button></div>
<div class="row"><label class="ck"><input type="checkbox" id="tcRl">Relaismodul schaltet bei Low (Jumper L)</label><label class="ck"><input type="checkbox" id="tcRs">Nach einem Neustart letzten Zustand wieder einschalten</label></div>
<p class="hint">Widerstände der Kette R11–R15 (Ohm, wie bestückt):</p>
<div class="row" id="tcRv"></div>
<p class="hint">Messwert X2-7 gegen X2-5 am alten Bedienteil (Ohm; Stecker abgezogen, Schalter auf Aus, Drehknopf auf den Skalenstrich gestellt):</p>
<div class="row" id="tcM"></div>
<p class="hint" id="tcMh"></p>
<div class="row"><button class="p" id="bTcSave" style="flex:none">Speichern</button></div>
<h2 style="margin-top:16px">Ausprobieren</h2>
<p class="hint">Erst ohne gesteckten Stecker X2 prüfen: Relais klicken, Durchgang X2-9/10–X2-4 bzw. –X2-7 messen, Widerstand X2-7–X2-5 je Temperatur messen.</p>
<p class="hint" id="tcStat"></p>
<div class="row"><button data-tc="off" style="flex:none">Aus</button><button data-tc="summer" style="flex:none">Sommer</button><button data-tc="winter" style="flex:none">Winter</button><button data-tc="eco" style="flex:none">Boiler 40 °C</button><button data-tc="hot" style="flex:none">Boiler 60 °C</button></div>
<div class="row"><label class="f"><span>Raumtemperatur</span><select id="tcSt"></select></label></div></div>
)HTML";
static const char SAT_PAGE_TC_JS[] PROGMEM = R"HTML(// ---------------- Truma Trumatic C
const TC_PINS=['Relais K1 Ein','Relais K2 Winter','PhotoMOS Boiler 40 °C (-1 = ohne)','PhotoMOS R11','PhotoMOS R12','PhotoMOS R13','PhotoMOS R14','PhotoMOS R15','Spannung X2-4 (-1 = ohne)','Lampe gelb (-1 = ohne)','Lampe rot (-1 = ohne)'];
const TC6=[5,10,15,20,25,30],TC5=[1,2,3,4,5];
let tcFilled=false;
$('#tcPins').innerHTML=TC_PINS.map((n,i)=>'<label class="f"><span>'+n+' (GPIO)</span><input id="tcP'+i+'" type="number" min="-1" max="48" style="width:110px"></label>').join('');
$('#tcRv').innerHTML=TC5.map(i=>'<label class="f"><span>R1'+i+'</span><input id="tcV'+i+'" type="number" min="0" max="20000" style="width:90px"></label>').join('');
$('#tcM').innerHTML=TC6.map(i=>'<label class="f"><span>'+i+' °C</span><input id="tcM'+i+'" type="number" min="0" max="65000" style="width:90px"></label>').join('');
{const s=$('#tcSt');for(let i=5;i<=30;i++)s.add(new Option(i+' °C',i))}
function tcRender(){const T=S.tc;if(!T)return;
 if(!tcFilled){tcFilled=true;T.pin.forEach((p,i)=>$('#tcP'+i).value=p);$('#tcOn').checked=T.on;$('#tcRl').checked=T.rl;$('#tcRs').checked=T.rs;
  T.rv.forEach((r,i)=>$('#tcV'+(i+1)).value=r);T.m.forEach((r,i)=>$('#tcM'+TC6[i]).value=r);$('#tcDefRow').style.display=T.def?'':'none';if(T.st)$('#tcSt').value=T.st.temp}
 $('#tcMh').textContent=(T.mo?'':'Noch geschätzte Werte (Richtung des Drehknopfs unbekannt) – bitte eigene Messwerte eintragen. ')+'Erreicht mit der Kette (inkl. R7 '+T.r7+' Ω): '+T.got.map((g,i)=>T.mk[i]+' °C: '+g).join(' · ')+' Ω';
 const st=T.st;$('#tcStat').textContent=!T.on?'Aus.':T.err?'Fehler: '+T.err:!st?'Nicht bereit':
  (st.heat?'Winter':st.water?'Sommer':'Aus')+' (K1 '+(st.k1?'zu':'offen')+', K2 '+(st.k2?'zu':'offen')+') · Soll '+st.temp+' °C · Boiler '+(st.hot?'60':'40')+' °C · Lampen: '+[st.grn?'X2-4 hat Spannung':'',st.yel?'gelb':'',st.red?'rot':'',st.blink?'rot blinkt':''].filter(x=>x).join(', ')+(st.grn||st.yel||st.red||st.blink?'':'keine')+' · '+st.status}
{const r3=render;render=function(){r3();tcRender()}}
$('#bTcDef').onclick=()=>{(S.tc.def||[]).forEach((p,i)=>$('#tcP'+i).value=p);toast('Eingetragen – noch speichern.')};
$('#bTcSave').onclick=()=>{const pin=TC_PINS.map((n,i)=>{const v=$('#tcP'+i).value;return v===''?-1:+v});
 const rv=TC5.map(i=>+$('#tcV'+i).value),m=TC6.map(i=>+$('#tcM'+i).value);
 post('/api/trumac',{on:$('#tcOn').checked,pin,rl:$('#tcRl').checked,rs:$('#tcRs').checked,rv,m})
 .then(()=>{toast('Gespeichert.');tcFilled=false;load()}).catch(e=>{toast(e.message,true);tcFilled=false;load()})};
$('#tcCard').querySelectorAll('[data-tc]').forEach(b=>b.onclick=()=>post('/api/trumac',{op:b.dataset.tc}).then(load).catch(e=>toast(e.message,true)));
$('#tcSt').onchange=()=>post('/api/trumac',{op:'temp',v:+$('#tcSt').value}).then(load).catch(e=>toast(e.message,true));
)HTML";
#endif
#if WITH_VEHCAN
// Fahrzeug-CAN (src/vehcan.cpp): Pins, Fahrzeug, Werte, Mitschnitt-Assistent – Werte gehen als Punkte ans Panel
static const char SAT_PAGE_VC_CARD[] PROGMEM = R"HTML(<div class="card" id="vcCard"><h2>Fahrzeug-CAN (Beta)</h2>
<p class="hint">Liest Zündung, Motor, Türen, Heckklappe, Handbremse, Tempo, Tank usw. vom CAN-Bus des Basisfahrzeugs mit und gibt sie als Punkte ans Panel weiter – dort als Kacheln, in Regeln und als Melder der Alarmanlage. Der Satellit hört nur mit und sendet nie etwas auf den Fahrzeugbus. Dafür braucht es einen CAN-Transceiver mit 3,3 V (z. B. SN65HVD230) an zwei freien GPIOs: CRX an RX, CTX an TX, CAN-H/CAN-L an den Fahrzeugbus (Abschlusswiderstand 120 Ω am Transceiver entfernen). Wo man abgreift und welche Bitrate gilt: Wiki-Seite „Fahrzeug-CAN“. Beta, an keinem Fahrzeug getestet. Ab Werk aus.</p>
<div class="row"><label class="ck"><input type="checkbox" id="vcOn">Fahrzeug-CAN einschalten</label></div>
<div class="row"><label class="f"><span>RX (GPIO, an CRX des Transceivers)</span><input id="vcRx" type="number" min="-1" max="48"></label><label class="f"><span>TX (GPIO, an CTX des Transceivers)</span><input id="vcTx" type="number" min="-1" max="48"></label></div>
<div class="row"><label class="f"><span>Hersteller</span><select id="vcFile"></select></label><label class="f"><span>Fahrzeug</span><select id="vcType"></select></label></div>
<p class="hint" id="vcTh"></p>
<div class="row"><button class="p" id="bVcSave" style="flex:none">Speichern</button></div>
<p class="hint" id="vcStat"></p>
<div id="vcVals"></div>
<h2 style="margin-top:16px">Mitschnitt-Assistent</h2>
<p class="hint">Für Fahrzeuge ohne Vorlage oder fehlende Signale: Ruhe aufnehmen (nichts am Fahrzeug tun), dann eine Aktion ausführen (z. B. Fahrertür öffnen) und wieder rückgängig machen (Tür zu). Der Satellit nennt die Bits, die genau dabei umgesprungen sind; „Übernehmen“ speichert sie unter Hersteller „Eigene Fahrzeuge“, Fahrzeug „Eigenes Fahrzeug“. Nur Ein/Aus-Punkte. Vorher RX/TX eintragen und speichern (Einschalten ist dafür nicht nötig).</p>
<div class="row"><label class="f"><span>Bitrate</span><select id="vcLbr"><option value="0">wie Fahrzeug bzw. gefunden</option><option value="500000">500 kbit/s</option><option value="250000">250 kbit/s</option><option value="125000">125 kbit/s</option><option value="100000">100 kbit/s</option><option value="50000">50 kbit/s</option></select></label></div>
<div class="row"><button data-vl="suche" style="flex:none">Bitrate suchen</button><button data-vl="ruhe" style="flex:none">1. Ruhe aufnehmen</button><button data-vl="aktion" style="flex:none">2. Aktion beginnt</button><button data-vl="zurueck" id="bVcZ" style="flex:none">3. Aktion erledigt</button><button data-vl="stopp" style="flex:none">Abbrechen</button></div>
<p class="hint" id="vcLst"></p>
<div id="vcCand"></div>
<details class="hint"><summary>Herkunft der Fahrzeugdaten</summary><p>Die meisten Hersteller-Dateien sind aus opendbc (github.com/commaai/opendbc) erzeugt, die Ducato-Datei aus rene-o/x290-body-can und danderik88/fiat-ducato-x250-wican. Lizenz von opendbc:</p><pre id="vcLic" class="mono" style="white-space:pre-wrap;font-size:12px"></pre></details></div>
)HTML";
static const char SAT_PAGE_VC_JS[] PROGMEM = R"HTML(// ---------------- Fahrzeug-CAN
let vcFilled=false,vcFiles=[],vcCandSig='';
const VC_PTS=[['zuendung','Zündung'],['motor','Motor läuft'],['tuer_fl','Fahrertür'],['tuer_fr','Beifahrertür'],['tuer_hl','Tür hinten links'],['tuer_hr','Tür hinten rechts'],['schiebe_l','Schiebetür links'],['schiebe_r','Schiebetür rechts'],['heck','Heckklappe / Hecktüren'],['haube','Motorhaube'],['verriegelt','Zentralverriegelung zu'],['handbremse','Handbremse'],['rueckwaerts','Rückwärtsgang']];
async function vcLoadFiles(sel){try{const r=await fetch('/api/vehcan');const j=await r.json();vcFiles=j.files||[];$('#vcLic').textContent=j.lic||''}catch(e){vcFiles=[]}
 const f=$('#vcFile');f.innerHTML='';f.add(new Option('– wählen –',''));vcFiles.forEach(x=>f.add(new Option(x.name,x.file)));if(sel)f.value=sel.file||'';vcTypes(sel&&sel.type)}
function vcTypes(t){const f=vcFiles.find(x=>x.file==$('#vcFile').value),s=$('#vcType');s.innerHTML='';
 (f?f.types:[]).forEach(y=>s.add(new Option(y.name+(y.br?' ('+(y.br/1000)+' kbit/s)':''),y.key)));if(t)s.value=t;vcHint()}
function vcHint(){const f=vcFiles.find(x=>x.file==$('#vcFile').value),y=f&&f.types.find(z=>z.key==$('#vcType').value);$('#vcTh').textContent=y&&y.hint?'Abgriff: '+y.hint:''}
$('#vcFile').onchange=()=>vcTypes();$('#vcType').onchange=vcHint;
function vcVal(x){return !x.s?'–':x.b?(x.d?(x.on?'offen':'zu'):(x.on?'an':'aus')):num(x.v,x.u=='V'?1:0,x.u)}
function vcRender(){const V=S.vc;if(!V)return;
 if(!vcFilled){vcFilled=true;$('#vcOn').checked=V.on;$('#vcRx').value=V.rx;$('#vcTx').value=V.tx;vcLoadFiles(V)}
 $('#vcStat').textContent=!V.on?'Aus.':V.state+(V.tname?' · '+V.tname:'')+(V.br?' · '+(V.br/1000)+' kbit/s':'')+' · '+V.sigs+' Signale · '+V.frames+' Nachrichten, davon passend '+V.hits;
 $('#vcVals').innerHTML=V.on&&V.vals.length?'<p class="hint">'+V.vals.map(x=>esc(x.n)+': <b>'+esc(vcVal(x))+'</b>'+(x.s&&x.a>5?' (vor '+x.a+' s)':'')).join(' · ')+'</p>':'';
 const L=V.learn,ph=L.ph;$('#bVcZ').textContent=ph==3?'4. Rückgängig erledigt':'3. Aktion erledigt';
 $('#vcLst').textContent=ph==5?(L.msg||'Suche Bitrate …'):ph==1?'Ruhe wird aufgenommen ('+L.secs+' s, '+(L.br/1000)+' kbit/s, '+L.ids+' Kennungen, '+L.fr+' Nachrichten) – nichts am Fahrzeug tun, mindestens 10 s, dann „Aktion beginnt“.':
  ph==2?'Jetzt die Aktion ausführen (z. B. Fahrertür öffnen), dann „Aktion erledigt“. ('+L.secs+' s; Bits, die sich schon in Ruhe ändern: '+L.noisy+')':ph==3?'Jetzt rückgängig machen (z. B. Tür wieder zu), dann „Rückgängig erledigt“.':
  ph==4?(L.msg||L.cand.length+' Kandidaten – passenden Punkt wählen und übernehmen.'):(L.msg||'');
 const sig=ph==4?JSON.stringify(L.cand):'';if(sig===vcCandSig)return;vcCandSig=sig;
 $('#vcCand').innerHTML=ph==4?L.cand.map((c,i)=>'<div class="row" style="align-items:center"><span class="mono" style="flex:2">'+(i+1)+') '+(c.ext?'x':'0x')+c.id.toString(16).toUpperCase()+' · Byte '+c.by+' Bit '+c.bit+' (aktiv = '+(c.act?1:0)+')</span><select data-vcp="'+i+'">'+VC_PTS.map(p=>'<option value="'+p[0]+'">'+p[1]+'</option>').join('')+'</select><button data-vcs="'+i+'" style="flex:none">Übernehmen</button></div>').join(''):'';
 $('#vcCand').querySelectorAll('[data-vcs]').forEach(b=>b.onclick=()=>{const i=+b.dataset.vcs;
  post('/api/vehcan',{save:{pt:$('[data-vcp="'+i+'"]').value,idx:i}}).then(()=>{toast('Gespeichert unter „Eigene Fahrzeuge“.');vcLoadFiles({file:$('#vcFile').value,type:$('#vcType').value})}).catch(e=>toast(e.message,true))})}
{const r4=render;render=function(){r4();vcRender()}}
$('#bVcSave').onclick=()=>{const g=id=>{const v=$(id).value;return v===''?-1:+v};
 post('/api/vehcan',{on:$('#vcOn').checked,tx:g('#vcTx'),rx:g('#vcRx'),file:$('#vcFile').value,type:$('#vcType').value})
 .then(()=>{toast('Gespeichert.');vcFilled=false;load()}).catch(e=>toast(e.message,true))};
$('#vcCard').querySelectorAll('[data-vl]').forEach(b=>b.onclick=()=>post('/api/vehcan',{learn:b.dataset.vl,br:+$('#vcLbr').value}).then(load).catch(e=>toast(e.message,true)));
)HTML";
#endif
#if WITH_SWIFTCAN
// Swift/Sterling-CAN (src/swiftcan.cpp): Werte mitlesen, Lichter schalten (nur wenn erlaubt) – Punkte gehen ans Panel
static const char SAT_PAGE_SW_CARD[] PROGMEM = R"HTML(<div class="card" id="swCard"><h2>Swift/Sterling-CAN (Beta)</h2>
<p class="hint">Liest die Sargent-Elektrik eines Swift/Sterling-Wohnwagens (Batterien, Ströme, Temperaturen, Luftfeuchte, Warnungen, Heizungszustand, Lichter) vom CAN-Bus mit und gibt sie als Punkte ans Panel weiter – dort als Kacheln, in Regeln und als Melder der Alarmanlage. Dafür braucht es einen CAN-Transceiver mit 3,3 V (z. B. SN65HVD230) an zwei freien GPIOs: CRX an RX, CTX an TX, CAN-H/CAN-L an den Wohnwagen-Bus (125 kbit/s). Nur ein CAN-Gerät gleichzeitig – Fahrzeug-CAN oder Swift/Sterling. Beta, an keinem Wohnwagen getestet. Ab Werk aus.</p>
<div class="row"><label class="ck"><input type="checkbox" id="swOn">Swift/Sterling-CAN einschalten</label></div>
<div class="row"><label class="f"><span>RX (GPIO, an CRX des Transceivers)</span><input id="swRx" type="number" min="-1" max="48"></label><label class="f"><span>TX (GPIO, an CTX des Transceivers)</span><input id="swTx" type="number" min="-1" max="48"></label></div>
<div class="row"><label class="ck"><input type="checkbox" id="swCtl">Lichter schalten und dimmen erlauben (Satellit sendet auf den Bus)</label></div>
<p class="hint">Zum Schalten muss diese Erlaubnis gesetzt sein – sonst wird nur mitgelesen. Innen-, Vorzelt- und Eingangslicht sowie die zwei Dimmer lassen sich dann über die Kacheln am Panel schalten.</p>
<div class="row"><button class="p" id="bSwSave" style="flex:none">Speichern</button></div>
<p class="hint" id="swStat"></p>
<div id="swVals"></div>
<details class="hint"><summary>Rohdaten vom Bus (Fehlersuche)</summary><p>Fehlt ein Wert (z. B. Außentemperatur), zeigt diese Liste, was der Wohnwagen je Nachricht sendet – bitte bei Rückfragen mitschicken. Außen-/Innentemperatur stehen in 083, Bytes 3–4 bzw. 5–6 (gezählt ab 1).</p><pre id="swRaw" class="mono" style="white-space:pre-wrap;font-size:12px"></pre></details></div>
)HTML";
static const char SAT_PAGE_SW_JS[] PROGMEM = R"HTML(// ---------------- Swift/Sterling-CAN
let swFilled=false;
function swVal(x){return !x.ok?'–':(x.k==6||x.k==5)?(x.on?'an':'aus'):num(x.v,x.u=='V'?2:x.u=='%'?0:1,x.u)}
function swRender(){const V=S.sw;if(!V)return;
 if(!swFilled){swFilled=true;$('#swOn').checked=V.on;$('#swRx').value=V.rx;$('#swTx').value=V.ctx;$('#swCtl').checked=V.tx}
 $('#swStat').textContent=!V.on?'Aus.':V.n+' Nachrichtenarten · Lichter schalten '+(V.tx?'erlaubt':'aus');
 $('#swVals').innerHTML=V.on&&V.pts&&V.pts.length?'<p class="hint">'+V.pts.map(x=>esc(x.n)+': <b>'+esc(swVal(x))+'</b>').join(' · ')+'</p>':'';
 $('#swRaw').textContent=V.on?(V.raw||[]).join('\n'):'Aus.'}
{const r5=render;render=function(){r5();swRender()}}
$('#bSwSave').onclick=()=>{const g=id=>{const v=$(id).value;return v===''?-1:+v};
 post('/api/swiftcan',{on:$('#swOn').checked,tx:$('#swCtl').checked,rx:g('#swRx'),ctx:g('#swTx')})
 .then(()=>{toast('Gespeichert.');swFilled=false;load()}).catch(e=>toast(e.message,true))};
)HTML";
#endif
static const char SAT_PAGE_END[] PROGMEM = R"HTML(load();ioLoad();setInterval(load,3000);
</script></body></html>)HTML";
static const char *const SAT_PAGE_PARTS[] = {
    SAT_PAGE_A,
#if !SAT_BLE_SENS
    SAT_PAGE_NOBLE,
#endif
#if SAT_SHUNT
    SAT_PAGE_SH_CARD,
#endif
#if SAT_SENS
    SAT_PAGE_SN_CARD,
#endif
    SAT_PAGE_B,
#if WITH_BMS && SAT_BLE_SENS
    SAT_PAGE_BM_CARD,
#endif
#if WITH_LIN
    SAT_PAGE_LIN_CARD,
#endif
#if WITH_CIBUS
    SAT_PAGE_CI_CARD,
#endif
#if !defined(WITH_SAT_IR) || WITH_SAT_IR
    SAT_PAGE_IR_CARD,
#endif
#if !defined(WITH_SAT_TRUMAC) || WITH_SAT_TRUMAC
    SAT_PAGE_TC_CARD,
#endif
#if WITH_VEHCAN
    SAT_PAGE_VC_CARD,
#endif
#if WITH_SWIFTCAN
    SAT_PAGE_SW_CARD,
#endif
#if SAT_PAGE_DP
    SAT_PAGE_DP_CARD,
#endif
#if SAT_OLED
    SAT_PAGE_OL_CARD,
#endif
    SAT_PAGE_C,
#if SAT_PAGE_DP
    SAT_PAGE_DP_JS,
#endif
#if SAT_OLED
    SAT_PAGE_OL_JS,
#endif
#if SAT_SENS
    SAT_PAGE_SN_JS,
#endif
#if SAT_SHUNT
    SAT_PAGE_SH_JS,
#endif
#if WITH_BMS && SAT_BLE_SENS
    SAT_PAGE_BM_JS,
#endif
#if WITH_LIN
    SAT_PAGE_LIN_JS,
#endif
#if WITH_CIBUS
    SAT_PAGE_CI_JS,
#endif
#if !defined(WITH_SAT_IR) || WITH_SAT_IR
    SAT_PAGE_IR_JS,
#endif
#if !defined(WITH_SAT_TRUMAC) || WITH_SAT_TRUMAC
    SAT_PAGE_TC_JS,
#endif
#if WITH_VEHCAN
    SAT_PAGE_VC_JS,
#endif
#if WITH_SWIFTCAN
    SAT_PAGE_SW_JS,
#endif
    SAT_PAGE_END,
};
