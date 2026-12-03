// Benachrichtigungen aufs Handy ueber ntfy (https://ntfy.sh, Apache-2.0/GPL-2.0 – nur die offene HTTP-Schnittstelle,
// kein Code uebernommen). BETA.
//
// Am Handy die App "ntfy" installieren und einen Kanal (Topic) abonnieren; denselben Kanal hier eintragen. Ausgeloest
// werden Meldungen von der Regel-Engine (Aktion {"k":"push",…}, rules.h) und vom Knopf "Testnachricht" im Webeditor.
// Server waehlbar (ntfy.sh oder ein eigener ntfy-Server), optional Zugangsschluessel (Bearer-Token).
//
// Speicher: Gesendet wird in einem kurzlebigen Task, der sich danach beendet – die TLS-Verbindung (einige 10 KB, auf
// den Panels mit APP_MBEDTLS_PSRAM im PSRAM) besteht nur fuer die ein, zwei Sekunden des Sendens. Im Ruhezustand nur
// Einstellungen und eine kleine Warteschlange (hoechstens NOTIFY_QUEUE Meldungen).
// Schutz vor Meldungsflut: gleiche Meldung erst nach der Wiederholsperre erneut, hoechstens NOTIFY_PER_HOUR je Stunde.
// Nachtruhe: in der eingestellten Zeit kommen Meldungen still an (ntfy-Prioritaet "niedrig"), "dringend" weiterhin laut.
//
// Build-Schalter WITH_NOTIFY (platformio.ini der Boards), ab Werk ausgeschaltet (Einstellung "on").
#pragma once
#include <ArduinoJson.h>
#include <string>

#ifndef WITH_NOTIFY
#define WITH_NOTIFY 0
#endif

#define NOTIFY_QUEUE 6
#define NOTIFY_PER_HOUR 30

#if WITH_NOTIFY
void notify_begin();
// Meldung in die Warteschlange (aus beliebigem Task). prio: 1 min … 3 normal … 5 dringend (wie ntfy).
// test = Testnachricht (ohne Wiederholsperre/Nachtruhe, auch wenn ausgeschaltet). false + err, wenn nicht gesendet wird.
// dedup = Text fuer die Wiederholsperre (Regeln: die Vorlage vor dem Einsetzen der Werte), leer = Titel + Text.
bool notify_send(const std::string &title, const std::string &text, int prio = 3, std::string *err = nullptr,
                 bool test = false, const std::string &dedup = std::string());
bool notify_enabled();
// Webserver /api/notify
void notify_json(JsonObject out);
std::string notify_save(JsonObjectConst in);   // Fehlertext oder ""
void notify_debug();                           // serieller Befehl "notify"
#endif
