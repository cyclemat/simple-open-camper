// Diagnose-Befehle des Satelliten ueber USB (wie die Panels, src/debug_cmd.cpp) – fuer die Diagnose-Seite
// (diagnose/index.html) und die serielle Konsole. Nur auf Anfrage, kein Dauer-Log, kein Task: 64 Byte Zeilenpuffer.
// Befehle: info (debug/ram/status), tasks, boot, log [an|aus|zeigen], can [mit|stop], mitschnitt …, swift …,
// fahrzeug …, hymer, inetbox, ble, renogy scan, wlan, webpw, neustart, hilfe. Satelliten mit Display lesen die
// Konsole selbst ("lcd …") und geben alles andere hierher weiter.
#pragma once

bool sat_diag_cmd(const char *line);   // eine Befehlszeile ausfuehren
void sat_diag_loop();                  // aus loop(): Konsole lesen (ohne Display) und Mitschnitt ausgeben
