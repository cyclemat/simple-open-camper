// Erzeugt von tools/make_vehcan_files.py aus FahrzeugSD_Files/ – nicht von Hand aendern.
// Fahrzeug-CAN fuer Satelliten (keine SD-Karte): Herstellerdateien fest in der Firmware.
// Dateien aus opendbc (commaai/opendbc, MIT-Lizenz, siehe VEHCAN_LICENSE) und eigene (fiat.txt).
#pragma once

struct VehCanEmbFile {
  const char *file;
  const char *text;
};

static const char VEHCAN_EMB_0[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|BMW\n"
    "T|bmw-e9x|1er/3er E8x/E9x (2004\342\200\2232013)|500|Signale aus opendbc (bmw_e9x_e8x.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|130|22|1|i|=0\n"
    "S|rueckwaerts|1A0|13|1|i|=1\n"
    "S|handbremse|1B4|41|1|i|=1\n"
    "S|drehzahl|0AA|32|16|i|0.25|0\n";
static const char VEHCAN_EMB_1[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|BYD\n"
    "T|byd-atto3|Atto 3|500|Signale aus opendbc (byd_atto3.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|294|3|1|m|=1\n"
    "S|tuer_fr|294|1|1|i|=1\n"
    "S|tuer_hl|294|5|1|i|=1\n"
    "S|tuer_hr|294|7|1|m|=1\n";
static const char VEHCAN_EMB_2[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Von Hand gepflegt (nicht von tools/opendbc_export.py erzeugt).\n"
    "# Quellen (Signale am Fahrzeug gemessen, nur mitgehoert):\n"
    "#   X290: github.com/rene-o/x290-body-can \342\200\223 Code MIT, Signalkarte CC BY 4.0, (c) rene-o; Citroen Jumper 2018.\n"
    "#   X250: github.com/danderik88/fiat-ducato-x250-wican \342\200\223 MIT, (c) danderik88; Fiat Ducato 2009.\n"
    "#   Hier nur die Bitlagen in unser Format uebertragen. Beta: mit Simple Open Camper an keinem Fahrzeug geprueft.\n"
    "# Ducato, Jumper und Boxer (X250/X290) haben dieselbe Fiat-Elektronik \342\200\223 nicht die PSA-Plattform aus psa.txt.\n"
    "# Karosserie-CAN = 50 kbit/s \"fault-tolerant\" (ISO 11898-3). Ein SN65HVD230 hat bei rene-o mitgelesen, solange beide\n"
    "# Leitungen intakt sind; sicherer ist ein TJA1055. Keinen 120-Ohm-Abschluss setzen.\n"
    "H|Fiat Ducato, Citro\303\253n Jumper, Peugeot Boxer\n"
    "T|ducato-x290|Ducato/Jumper/Boxer X290 (2014 \342\200\223 ca. 2021)|50|Karosserie-CAN, 29-Bit-Kennungen. Am OBD-Stecker je nach Baujahr Pin 6/14 oder 1/9 (messen). Rueckwaertsgang nur mit Einparkhilfe hinten. Ab ca. 2021 Security-Gateway, andere Kennungen.\n"
    "S|zuendung|08014000|6|1|i|=1\n"
    "S|tuer_fl|06214000|10|1|i|=1\n"
    "S|tuer_fr|06214000|11|1|i|=1\n"
    "# Schiebetuer: zwei Bits (0x30), welche Seite welches Bit ist, ist offen \342\200\223 beide zusammen als \"rechts\" (ueblich beim Ducato)\n"
    "S|schiebe_r|06214000|12|2|i|!0\n"
    "S|heck|06214000|14|1|i|=1\n"
    "S|handbremse|06214000|5|1|i|=1\n"
    "# Rueckwaertsgang: Einparkhilfe hinten aktiv (b0 ungleich 0xC0)\n"
    "S|rueckwaerts|06314018|0|8|i|!192\n"
    "S|drehzahl|04214001|48|8|i|32|0\n"
    "S|tempo|04394000|7|16|m|0.0625|0\n"
    "S|tank|06214000|40|8|i|1|0\n"
    "S|km|0C054003|11|20|m|1|0\n"
    "S|aussen|063D4000|0|8|i|0.5|-40\n"
    "S|kuehlwasser|04214001|24|8|i|1|-40\n"
    "# Starterbatterie: Faktor 0,16 beim X250 gegen einen Shunt gemessen, beim X290 nur wahrscheinlich\n"
    "S|spannung|063D4000|8|8|i|0.16|0\n"
    "\n"
    "T|ducato-x250|Ducato/Jumper/Boxer X250 (2006 \342\200\223 2014)|50|Karosserie-CAN, 11-Bit-Kennungen, am OBD Pin 6/14 (Baujahr 2009; Euro 5 evtl. 1/9). Tueren nur als Sammelmeldung (erscheint als Fahrertuer), Zuendung nicht bekannt. Ohne Schluessel ist der Bus still.\n"
    "# Tueren: b1 = 0x0C, sobald irgendeine Tuer offen ist (beim Wohnmobil der Quelle ein gemeinsamer Kreis)\n"
    "S|tuer_fl|380|10|2|i|!0\n"
    "S|handbremse|380|5|1|i|=1\n"
    "S|rueckwaerts|380|18|1|i|=1\n"
    "S|drehzahl|281|40|16|i|0.125|0\n"
    "S|tempo|286|23|16|m|0.0625|0\n"
    "# Tank: Liter (voller 90-l-Tank zeigte 91)\n"
    "S|tank_l|380|40|8|i|1|0\n"
    "S|km|603|11|20|m|1|0\n"
    "S|kuehlwasser|281|24|8|i|1|-40\n"
    "S|spannung|380|24|8|i|0.16|0\n";
static const char VEHCAN_EMB_3[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Ford\n"
    "T|ford-cgea-ms|CGEA 1.2 Body-CAN (Focus/C-Max/Kuga ab 2011 \342\200\246)|125|Signale aus opendbc (ford_cgea1_2_bodycan_2011.dbc), ungeprueft. MS-CAN 125 kbit/s, am OBD-Stecker meist Pin 3 (H) und 11 (L).\n"
    "S|zuendung|3A0|7|4|m|>3\n"
    "S|tuer_fl|3B1|7|1|m|=1\n"
    "S|tuer_fr|3B1|6|1|m|=1\n"
    "S|tuer_hl|3B1|5|1|m|=1\n"
    "S|tuer_hr|3B1|4|1|m|=1\n"
    "S|heck|3B1|1|1|m|=1\n"
    "S|haube|3B1|0|1|m|=1\n"
    "S|handbremse|3C3|4|1|m|=1\n"
    "S|drehzahl|425|28|13|m|2|0|8191\n"
    "S|km|3A0|31|24|m|1|0|16777215\n"
    "\n"
    "T|ford-hs-neu|neuere Plattform HS-CAN (Bronco Sport, Escape/Kuga 3, Maverick, F-150 \342\200\246)|500|Signale aus opendbc (ford_lincoln_base_pt.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|3B3|7|4|m|>3\n"
    "S|haube|3B3|59|1|m|=1\n"
    "S|verriegelt|331|34|2|m|<2\n"
    "S|drehzahl|204|28|13|m|2|0|8191\n"
    "S|km|430|15|24|m|1|0|16777215\n";
static const char VEHCAN_EMB_4[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Hyundai, Kia\n"
    "T|hk-ccan-2015|C-CAN ab ca. 2015 (viele Modelle mit Gateway CGW)|500|Signale aus opendbc (hyundai_2015_ccan.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|541|58|1|i|=1\n"
    "S|tuer_fl|541|8|2|i|!0\n"
    "S|tuer_fr|541|35|1|i|!0\n"
    "S|tuer_hl|553|24|1|i|!0\n"
    "S|tuer_hr|553|23|1|i|!0\n"
    "S|heck|541|12|2|i|!0\n"
    "S|haube|541|17|2|i|!0\n"
    "S|handbremse|541|60|2|i|!0\n"
    "S|drehzahl|316|16|16|i|0.25|0\n"
    "S|tempo|4F1|8|9|i|0.5|0\n"
    "S|km|5B0|0|24|i|0.1|0\n"
    "\n"
    "T|hk-i30-2014|i30 (2014)|500|Signale aus opendbc (hyundai_i30_2014.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|heck|690|18|2|i|!0\n"
    "S|haube|690|22|2|i|!0\n"
    "S|handbremse|4F0|7|1|i|=1\n"
    "S|drehzahl|316|16|16|i|0.25|0\n"
    "S|km|4F0|40|24|i|0.1|0\n";
static const char VEHCAN_EMB_5[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Jeep, Chrysler, Dodge (FCA)\n"
    "T|fca-cusw|CUSW (Jeep Cherokee KL, Chrysler 200, Dodge Dart \342\200\246)|500|Signale aus opendbc (chrysler_cusw.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|4E2|10|1|m|=1\n"
    "S|tuer_fr|4E2|11|1|m|=1\n"
    "S|tuer_hl|4E2|12|1|m|=1\n"
    "S|tuer_hr|4E2|13|1|m|=1\n"
    "S|heck|4E2|14|1|m|=1\n";
static const char VEHCAN_EMB_6[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Mazda\n"
    "T|mazda-2017|CX-5/CX-9/Mazda 3/6 (ca. 2017)|500|Signale aus opendbc (mazda_2017.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|verriegelt|43E|30|1|m|=0\n"
    "S|drehzahl|202|7|16|m|0.25|0\n"
    "S|aussen|420|63|8|m|0.25|-63\n";
static const char VEHCAN_EMB_7[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Mercedes-Benz\n"
    "T|mb-w212|E-Klasse W212 (2010)|500|Signale aus opendbc (mercedes_benz_e350_2010.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|283|1|1|m|=1\n"
    "S|tuer_fr|283|3|1|i|=1\n"
    "S|tuer_hl|283|5|1|m|=1\n"
    "S|tuer_hr|283|7|1|m|=1\n"
    "S|rueckwaerts|06D|8|1|m|=1\n";
static const char VEHCAN_EMB_8[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|MG (SAIC)\n"
    "T|mg-hsc2|MG4/ZS EV u. a. (Gateway HSC2)|500|Signale aus opendbc (mg.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|46A|1|2|m|!0\n"
    "S|tuer_fr|46A|43|2|m|!0\n"
    "S|tuer_hl|46A|41|2|m|!0\n"
    "S|tuer_hr|46A|5|2|m|!0\n";
static const char VEHCAN_EMB_9[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Peugeot, Citro\303\253n, DS, Opel (PSA-Plattformen)\n"
    "T|psa-aee2010|AEE2010 / EMP2 (208, 308, 3008, C4, Expert/Jumpy/Proace ab 2016 \342\200\246)|500|Signale aus opendbc (psa_aee2010_r3.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|572|32|1|m|=1\n"
    "S|tuer_fl|412|51|1|m|=1\n"
    "S|tuer_fr|412|52|1|m|=1\n"
    "S|handbremse|412|3|1|m|=1\n";
static const char VEHCAN_EMB_10[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Tesla\n"
    "T|tesla-s|Model S (Fahrzeug-CAN)|500|Signale aus opendbc (tesla_can.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|318|12|2|i|=1\n"
    "S|tuer_fr|318|14|2|i|=1\n"
    "S|tuer_hl|318|22|2|i|=1\n"
    "S|tuer_hr|318|29|2|i|=1\n"
    "S|haube|318|50|2|i|=1\n";
static const char VEHCAN_EMB_11[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Toyota, Lexus\n"
    "T|toyota-pt|Antriebs-CAN (Prius 2010; Tuer-Nachricht 0x620 bei vielen Toyota gleich)|500|Signale aus opendbc (toyota_prius_2010_pt.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|620|45|1|m|=1\n"
    "S|tuer_fr|620|44|1|m|=1\n"
    "S|tuer_hl|620|42|1|m|=1\n"
    "S|tuer_hr|620|43|1|m|=1\n"
    "S|rueckwaerts|127|47|4|m|=1\n"
    "S|drehzahl|1C4|7|16|m|1|0\n"
    "\n"
    "T|toyota-iq|iQ (2009)|500|Signale aus opendbc (toyota_iQ_2009_can.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|620|45|1|m|=1\n"
    "S|tuer_fr|620|44|1|m|=1\n"
    "S|heck|620|41|1|i|=1\n"
    "S|handbremse|620|60|1|m|=1\n"
    "S|drehzahl|1C4|7|16|m|1|0\n";
static const char VEHCAN_EMB_12[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Volvo\n"
    "T|volvo-v60-2015|V60/S60 (2015)|500|Signale aus opendbc (volvo_v60_2015_pt.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|tuer_fl|3EE|8|1|m|=0\n"
    "S|tuer_fr|3EE|9|1|m|=0\n"
    "S|drehzahl|12A|52|13|m|1|0\n";
static const char VEHCAN_EMB_13[] =
    "# Simple Open Camper \342\200\223 Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n"
    "# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc \342\200\223 MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n"
    "# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n"
    "# Nicht von Hand aendern (wird ueberschrieben) \342\200\223 eigene Ergebnisse gehoeren in eigene.txt.\n"
    "H|Volkswagen-Konzern (VW, Audi, Seat, Skoda, Cupra)\n"
    "T|vw-mqb|MQB (Golf 7/8, Passat B8, Tiguan 2, Touran 2, T-Roc, Octavia 3/4 \342\200\246)|500|Signale aus opendbc (vw_mqb.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|3C0|17|1|i|=1\n"
    "S|tuer_fl|3DB|26|1|i|=1\n"
    "S|tuer_fr|3DB|24|1|i|=1\n"
    "S|tuer_hl|3DB|20|1|i|=1\n"
    "S|tuer_hr|3DB|21|1|i|=1\n"
    "S|heck|3DB|30|1|i|=1\n"
    "S|handbremse|30B|23|1|i|=1\n"
    "S|rueckwaerts|106|39|1|i|=1\n"
    "S|drehzahl|0A8|48|16|i|0.25|0|65535\n"
    "S|tempo|0FD|32|16|i|0.01|0|65533\n"
    "S|tank|6B8|18|7|i|1|0|126\n"
    "S|tank_l|6B7|40|7|i|1|0|127\n"
    "S|km|6B7|0|20|i|1|0|1048574\n"
    "S|aussen|6B7|56|8|i|0.5|-50|253\n"
    "\n"
    "T|vw-mlb|MLB (Audi A4 B9, A5, Q5 2, Q7 2 \342\200\246)|500|Signale aus opendbc (vw_mlb.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|3C0|17|1|i|=1\n"
    "S|tuer_fl|39C|33|1|i|=1\n"
    "S|tuer_fr|39C|50|1|i|=1\n"
    "S|tuer_hl|39C|51|1|i|=1\n"
    "S|tuer_hr|39C|52|1|i|=1\n"
    "S|verriegelt|3C0|12|1|i|=1\n"
    "S|handbremse|30B|23|1|i|=1\n"
    "S|rueckwaerts|106|39|1|i|=1\n"
    "S|drehzahl|105|16|16|i|0.25|0|65535\n"
    "S|tempo|100|32|16|i|0.01|0|65533\n"
    "S|tank_l|6B7|40|7|i|1|0|127\n"
    "S|km|6B7|0|20|i|1|0|1048574\n"
    "S|aussen|6B7|56|8|i|0.5|-50|253\n"
    "\n"
    "T|vw-pq|PQ (Golf 5/6, Passat B6/B7, Caddy 3, Touran 1 \342\200\246; T5/T6 evtl. aehnlich, ungeprueft)|500|Signale aus opendbc (vw_pq.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt.\n"
    "S|zuendung|572|1|1|i|=1\n"
    "S|tuer_fl|470|8|1|i|=1\n"
    "S|tuer_fr|470|9|1|i|=1\n"
    "S|tuer_hl|470|10|1|i|=1\n"
    "S|tuer_hr|470|11|1|i|=1\n"
    "S|rueckwaerts|390|28|1|i|=1\n"
    "S|drehzahl|280|16|16|i|0.25|0\n"
    "S|tempo|320|25|15|i|0.01|0\n"
    "S|tank_l|320|16|7|i|1|0|127\n"
    "S|km|520|40|20|i|1|0\n"
    "S|aussen|420|8|8|i|0.5|-50\n";

static const VehCanEmbFile VEHCAN_EMB[] = {
    {"bmw.txt", VEHCAN_EMB_0},
    {"byd.txt", VEHCAN_EMB_1},
    {"fiat.txt", VEHCAN_EMB_2},
    {"ford.txt", VEHCAN_EMB_3},
    {"hyundai-kia.txt", VEHCAN_EMB_4},
    {"jeep-chrysler.txt", VEHCAN_EMB_5},
    {"mazda.txt", VEHCAN_EMB_6},
    {"mercedes.txt", VEHCAN_EMB_7},
    {"mg.txt", VEHCAN_EMB_8},
    {"psa.txt", VEHCAN_EMB_9},
    {"tesla.txt", VEHCAN_EMB_10},
    {"toyota.txt", VEHCAN_EMB_11},
    {"volvo.txt", VEHCAN_EMB_12},
    {"vw.txt", VEHCAN_EMB_13},
};
static const int VEHCAN_EMB_N = 14;

static const char VEHCAN_LICENSE[] =
    "Copyright (c) 2020, Comma.ai, Inc.\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the \"Software\"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.\n"
    "\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.\n";
