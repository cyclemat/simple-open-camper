// Heizungen am Satelliten (Truma CP Plus/Combi per LIN, iNet X, iNet Box, Alde): Liste und Befehle fuer das
// Satelliten-Protokoll (Typ "heat", Befehl {"dev":"heat",...}, siehe sat_proto.h). Wirkt nur fuer Module, die in der
// Satelliten-Firmware eingebaut sind (WITH_TRUMA_CPPLUS, WITH_TRUMA_INETX, WITH_TRUMA_INETBOX, WITH_ALDE).
#pragma once
#include <ArduinoJson.h>
#include <string>
#include <vector>
#include "../truma_heat.h"

std::vector<TrumaHeatInfo> sat_heat_list();   // key = TRUMA_HEAT_KEY_* (Art = alles nach "trumaheat:")
uint32_t sat_heat_version();
bool sat_heat_cmd(JsonObjectConst d);          // {"dev":"heat","id":<art>,"op":..} – false = unbekannt/nicht moeglich
