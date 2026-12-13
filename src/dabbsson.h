// ============================================================================
//  Dabbsson Powerstations (Tuya)  –  BEWUSST ZURÜCKGESTELLT ("zu kompliziert")
// ============================================================================
//
//  Stand 2026-12-13: NICHT gebaut, NICHT eingebunden. Nur dieses Gerüst liegt
//  im Code, damit man es später in einem Rutsch wieder reinnehmen kann, ohne
//  die Analyse neu zu machen. Der Schalter WITH_DABBSSON ist ab Werk 0, der
//  ganze Inhalt steht hinter #if WITH_DABBSSON und wird von keiner Datei
//  eingebunden – es kann also keinen Build brechen.
//
//  WARUM ZURÜCKGESTELLT:
//  Dabbsson-Powerstations sind TUYA-Geräte und werden NICHT wie unsere übrigen
//  Powerstations (EcoFlow, Anker, Bluetti …) über Bluetooth ausgelesen. Tuya
//  spricht entweder über WLAN (Protokoll 3.4/3.5, TCP Port 6668, AES) oder über
//  ein eigenes Tuya-BLE-Protokoll – in BEIDEN Fällen ist alles mit einem
//  `local_key` verschlüsselt, den beim Koppeln die Tuya-Cloud vergibt.
//
//  Zwei dicke Hürden, deshalb erst mal weggelegt:
//   1. local_key: Ohne ihn geht lokal gar nichts. Man muss ihn einmalig über
//      ein Tuya-Entwicklerkonto + `tinytuya wizard` ziehen (Gerät mit der
//      Tuya-Smart-App koppeln, NICHT der Dabbsson-App). Für normale Nutzer eine
//      echte Hürde – egal ob WLAN oder BT, der Schlüssel wird so oder so gebraucht.
//   2. Neues Teilsystem: Der erprobte Weg ist WLAN (TCP + AES-Sitzung wie
//      tinytuya; 3.5 = AES-GCM). Das ist KEIN BLE-Treiber wie der Rest, sondern
//      ein eigener WLAN-Client. Der BT-Weg wäre Neuland (kein Projekt liest
//      Dabbsson über BT) und spart den local_key trotzdem nicht.
//
//  Protokollwissen (privat gesichert, nicht im öffentlichen Repo):
//    C:\zp\_fremd\apk neu\Dabbsson\DABBSSON_TUYA_PROTOCOL.md
//  Darin: Tuya 3.4/3.5 lokal (tinytuya/tuya-local), Cloud-Fallback v2.0,
//  Datenpunkte (DPs) für DBS2000L und DBS2300(Plus), gefährliche DPs
//  (129 Aus, 142 Werksreset), Sonderfälle (DP 156 Binärpuffer, 137 Ladebits).
//
//  SICHERHEIT (falls es später kommt): Lesen + die Schalter, die es in der
//  Dabbsson-App genauso gibt (AC/DC/USB-Ausgang, Ladeleistung, LED) sind die
//  ausdrückliche Ausnahme der Sicherheitsregel – normale Rückfrage reicht, die
//  Schutzfunktionen der Station bleiben aktiv. ABER: DP 142 (Werksreset) NICHT
//  einbauen, DP 129 (Aus) nur mit Rückfrage.
//
//  WIE WIEDER EINBINDEN (später, wenn ein Testgerät + local_key da sind):
//   1. WITH_DABBSSON unten auf 1 (bzw. per Build-Flag), ab Werk weiter aus (Modul
//      startet nur, wenn eingeschaltet und eingerichtet) – wie alle Module.
//   2. src/dabbsson.cpp anlegen: Tuya-WLAN-Client (TCP 6668, Sitzung 3.4/3.5 mit
//      mbedtls/aes.h; DPs lesen/schreiben). Task nur wenn an. NVS "dabbsson"
//      (on, host/ip, devid, local_key, ver 34/35).
//   3. main.cpp: dabbsson_begin(); – webserver.cpp: /api/dabbsson GET/POST +
//      feat.dabbsson. – bms.cpp bzw. victron_from_*: Werte in eine
//      VIC_PSTATION-Kachel (SoC, rein/raus, AC/DC/USB-Leistung, Temperatur).
//   4. Editor-Karte (Seite Power Stations / Netzwerk): host, devid, local_key, ver.
//   5. Roh-DP-Diagnose einbauen (DP-Nummern sind je Modell/Firmware verschieden;
//      sauber dokumentiert sind nur 2000L und 2300(Plus) – andere Modelle müssen
//      Besitzer selbst zuordnen).
//   6. Wiki: gute Anleitung zum local_key (Tuya-IoT-Konto, tinytuya), sonst
//      scheitern die Nutzer an der Hürde. Lizenzhinweis tinytuya/tuya-local.
// ============================================================================
#pragma once

#ifndef WITH_DABBSSON
#define WITH_DABBSSON 0   // bewusst 0 – zurückgestellt, siehe Kopf. Nicht einfach anschalten,
                          // ohne dabbsson.cpp anzulegen (sonst Linkfehler auf die Stubs unten).
#endif

#if WITH_DABBSSON
#include <stdint.h>
#include <string>

struct DabbssonCfg {
  bool on = false;
  std::string host;        // feste IP der Station im WLAN (Router: fester Eintrag empfohlen)
  std::string devid;       // Tuya-Geräte-ID (aus `tinytuya wizard`)
  std::string local_key;   // Tuya local_key (aus `tinytuya wizard`) – ändert sich bei jedem Neu-Koppeln
  uint8_t ver = 35;        // Tuya-Protokollversion: 34 (DBS2300 Plus) oder 35 (DBS2000L)
};

void dabbsson_begin();                 // TODO in dabbsson.cpp
DabbssonCfg dabbsson_cfg();            // TODO
std::string dabbsson_set(const DabbssonCfg &c);  // TODO: prüfen, speichern, anwenden; Fehlertext oder ""
#else
// Ausgeklammert: keine Symbole, kein Code. Absichtlich leer.
static inline void dabbsson_begin() {}
#endif
