#!/usr/bin/env python3
"""Fahrzeug-CAN: Herstellerdateien fuer die SD-Karte aus opendbc erzeugen.

Liest ausgewaehlte DBC-Dateien von commaai/opendbc (MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.) direkt von GitHub
(nur in den Speicher, nichts wird abgelegt) und schreibt je Hersteller eine Datei nach FahrzeugSD_Files/ im Format
von src/vehcan.h:

  H|<Hersteller>
  T|<typ>|<Name>|<kbit/s>|<Hinweis>
  S|<punkt>|<Kennung hex>|<Startbit>|<Laenge>|<i|m>[s]|<Bedingung>              (Ein/Aus)
  S|<punkt>|<Kennung hex>|<Startbit>|<Laenge>|<i|m>[s]|<Faktor>|<Offset>[|<ungueltig ab>]   (Werte)

Welche DBC-Signale welchem Punkt entsprechen, steht in TYPES unten (von Hand aus den DBC-Dateien ausgesucht).
Startbit/Laenge/Byte-Reihenfolge/Faktor/Offset kommen immer aus der DBC-Datei selbst.

Aufruf:  python tools/opendbc_export.py            (alle Hersteller)
         python tools/opendbc_export.py --dbc PFAD  (lokaler opendbc-Ordner opendbc/dbc statt GitHub)

Ehrlich: Die Signale stammen aus opendbc und sind an keinem Fahrzeug mit Simple Open Camper geprueft. opendbc
beschreibt meist den Bus am Kamera-/Radarstecker bzw. Antriebs-CAN – am OBD-Stecker sperrt oft ein Gateway.
"""
import argparse
import io
import os
import re
import sys
import urllib.request

RAW = "https://raw.githubusercontent.com/commaai/opendbc/master/opendbc/dbc/%s.dbc"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "FahrzeugSD_Files")

HINT_PT = "Signale aus opendbc (%s.dbc), ungeprueft. Antriebs-/Kamera-CAN; am OBD-Stecker oft durch das Gateway gesperrt."

# Punkt, Signal ("NAME" oder "NACHRICHT.NAME"), Bedingung (Ein/Aus) bzw. None (Wert), ungueltig ab (nur Werte)
TYPES = [
    # ------------------------------------------------------------------ Volkswagen-Konzern
    dict(file="vw", maker="Volkswagen-Konzern (VW, Audi, Seat, Skoda, Cupra)", key="vw-mqb", dbc="vw_mqb", kbit=500,
         name="MQB (Golf 7/8, Passat B8, Tiguan 2, Touran 2, T-Roc, Octavia 3/4 …)",
         sig=[("zuendung", "Klemmen_Status_01.ZAS_Kl_15", "=1"),
              ("tuer_fl", "ZV_FT_offen", "=1"), ("tuer_fr", "ZV_BT_offen", "=1"),
              ("tuer_hl", "ZV_HFS_offen", "=1"), ("tuer_hr", "ZV_HBFS_offen", "=1"), ("heck", "ZV_HD_offen", "=1"),
              ("handbremse", "Kombi_01.KBI_Handbremse", "=1"), ("rueckwaerts", "ESP_Rueckwaertsfahrt_erkannt", "=1"),
              ("drehzahl", "MO_Drehzahl_01", None, 65535), ("tempo", "ESP_21.ESP_v_Signal", None, 65533),
              ("tank", "KBI_Tankfuellstand_Prozent", None, 126), ("tank_l", "Kombi_02.KBI_Inhalt_Tank", None, 127),
              ("km", "Kombi_02.KBI_Kilometerstand", None, 1048574), ("aussen", "Kombi_02.KBI_Aussen_Temp_gef", None, 253)]),
    dict(file="vw", key="vw-mlb", dbc="vw_mlb", kbit=500, name="MLB (Audi A4 B9, A5, Q5 2, Q7 2 …)",
         sig=[("zuendung", "Klemmen_Status_01.ZAS_Kl_15", "=1"),
              ("tuer_fl", "FT_Tuer_geoeffnet", "=1"), ("tuer_fr", "BT_Tuer_geoeffnet", "=1"),
              ("tuer_hl", "HL_Tuer_geoeffnet", "=1"), ("tuer_hr", "HR_Tuer_geoeffnet", "=1"),
              ("verriegelt", "ZV_verriegelt_extern_soll_02", "=1"),
              ("handbremse", "Kombi_01.KBI_Handbremse", "=1"), ("rueckwaerts", "ESP_Rueckwaertsfahrt_erkannt", "=1"),
              ("drehzahl", "Motor_03.MO_Drehzahl_01", None, 65535), ("tempo", "ESP_01.ESP_v_Signal", None, 65533),
              ("tank_l", "Kombi_02.KBI_Inhalt_Tank", None, 127), ("km", "Kombi_02.KBI_Kilometerstand", None, 1048574),
              ("aussen", "Kombi_02.KBI_Aussen_Temp_gef", None, 253)]),
    dict(file="vw", key="vw-pq", dbc="vw_pq", kbit=500,
         name="PQ (Golf 5/6, Passat B6/B7, Caddy 3, Touran 1 …; T5/T6 evtl. aehnlich, ungeprueft)",
         sig=[("zuendung", "ZAS_1.Klemme_15__Z_ndung_ein_", "=1"),
              ("tuer_fl", "BSG_Kombi.Fahrertuer_geoeffnet", "=1"), ("tuer_fr", "BSG_Kombi.Beifahrertuer_geoeffnet", "=1"),
              ("tuer_hl", "BSG_Kombi.Tuer_hinten_links_geoeffnet", "=1"),
              ("tuer_hr", "BSG_Kombi.Tuer_hinten_rechts_geoeffnet", "=1"),
              ("rueckwaerts", "Gate_Komf_1.GK1_Rueckfahr", "=1"),
              ("drehzahl", "Motor_1.Motordrehzahl", None, 0), ("tempo", "Kombi_1.Geschwindigkeit__Kombi_1_", None, 0),
              ("tank_l", "Kombi_1.Tankinhalt", None, 127), ("km", "Kombi_3.Kilometerstand", None, 0),
              ("aussen", "Kombi_2.Aussentemperatur_gefiltert", None, 0)]),
    # ------------------------------------------------------------------ Ford
    dict(file="ford", maker="Ford", key="ford-cgea-ms", dbc="ford_cgea1_2_bodycan_2011", kbit=125,
         name="CGEA 1.2 Body-CAN (Focus/C-Max/Kuga ab 2011 …)",
         hint="Signale aus opendbc (ford_cgea1_2_bodycan_2011.dbc), ungeprueft. MS-CAN 125 kbit/s, am OBD-Stecker meist Pin 3 (H) und 11 (L).",
         sig=[("zuendung", "Ignition_Switch_PositionM.Ignition_Status", ">3"),
              ("tuer_fl", "DF_Door_Ajar_Status", "=1"), ("tuer_fr", "PF_Door_Ajar_Status", "=1"),
              ("tuer_hl", "DR_Door_Ajar_Status", "=1"), ("tuer_hr", "PR_Door_Ajar_Status", "=1"),
              ("heck", "LG_Door_Ajar_Status", "=1"), ("haube", "Ajar_Stat.Hood_Ajar_Status", "=1"),
              ("handbremse", "BCM_to_MS_Body.Park_Brake_Status", "=1"),
              ("drehzahl", "Engine_Data_2_MS.EngAout_N_Actl", None, 8191),
              ("km", "Ignition_Switch_PositionM.OdometerMasterValue", None, 16777215)]),
    dict(file="ford", key="ford-hs-neu", dbc="ford_lincoln_base_pt", kbit=500,
         name="neuere Plattform HS-CAN (Bronco Sport, Escape/Kuga 3, Maverick, F-150 …)",
         sig=[("zuendung", "BodyInfo_3_FD1.Ignition_Status", ">3"), ("haube", "BodyInfo_3_FD1.DrStatHood_B_Actl", "=1"),
              ("verriegelt", "Locking_Systems_2_FD1.Veh_Lock_Status", "<2"),
              ("drehzahl", "EngVehicleSpThrottle.EngAout_N_Actl", None, 8191),
              ("km", "Cluster_Info1_FD1.OdometerMasterValue", None, 16777215)]),
    # ------------------------------------------------------------------ PSA / Stellantis (AEE2010)
    dict(file="psa", maker="Peugeot, Citroën, DS, Opel (PSA-Plattformen)", key="psa-aee2010", dbc="psa_aee2010_r3", kbit=500,
         name="AEE2010 / EMP2 (208, 308, 3008, C4, Expert/Jumpy/Proace ab 2016 …)",
         sig=[("zuendung", "RESTRAINTS.IGNITION", "=1"),
              ("tuer_fl", "Dat_BSI.DRIVER_DOOR", "=1"), ("tuer_fr", "Dat_BSI.PASSENGER_DOOR", "=1"),
              ("handbremse", "Dat_BSI.PARKING_BRAKE", "=1")]),
    # ------------------------------------------------------------------ Mercedes-Benz
    dict(file="mercedes", maker="Mercedes-Benz", key="mb-w212", dbc="mercedes_benz_e350_2010", kbit=500,
         name="E-Klasse W212 (2010)",
         sig=[("tuer_fl", "DOOR_OPEN_FL", "=1"), ("tuer_fr", "DOOR_OPEN_FR", "=1"),
              ("tuer_hl", "DOOR_OPEN_RL", "=1"), ("tuer_hr", "DOOR_OPEN_RR", "=1"),
              ("rueckwaerts", "GEAR_LEVER.REVERSE", "=1")]),
    # ------------------------------------------------------------------ Hyundai / Kia
    dict(file="hyundai-kia", maker="Hyundai, Kia", key="hk-ccan-2015", dbc="hyundai_2015_ccan", kbit=500,
         name="C-CAN ab ca. 2015 (viele Modelle mit Gateway CGW)",
         sig=[("zuendung", "CGW1.CF_Gway_Ign1", "=1"),
              ("tuer_fl", "CGW1.CF_Gway_DrvDrSw", "!0"), ("tuer_fr", "CGW1.CF_Gway_AstDrSw", "!0"),
              ("tuer_hl", "CGW2.CF_Gway_RLDrSw", "!0"), ("tuer_hr", "CGW2.CF_Gway_RRDrSw", "!0"),
              ("heck", "CGW1.CF_Gway_TrunkTgSw", "!0"), ("haube", "CGW1.CF_Gway_HoodSw", "!0"),
              ("handbremse", "CGW1.CF_Gway_ParkBrakeSw", "!0"),
              ("drehzahl", "EMS11.N", None, 0), ("tempo", "CLU11.CF_Clu_Vanz", None, 0),
              ("km", "CLU12.CF_Clu_Odometer", None, 0)]),
    dict(file="hyundai-kia", key="hk-i30-2014", dbc="hyundai_i30_2014", kbit=500, name="i30 (2014)",
         sig=[("heck", "CLU2.CF_Clu_TrunkTgSw", "!0"), ("haube", "CLU2.CF_Clu_HoodSw", "!0"),
              ("handbremse", "CLU1.CF_Clu_ParkBrakeSw", "=1"),
              ("drehzahl", "EMS1.N", None, 0), ("km", "CLU1.CF_Clu_Odometer", None, 0)]),
    # ------------------------------------------------------------------ Toyota
    dict(file="toyota", maker="Toyota, Lexus", key="toyota-pt", dbc="toyota_prius_2010_pt", kbit=500,
         name="Antriebs-CAN (Prius 2010; Tuer-Nachricht 0x620 bei vielen Toyota gleich)",
         sig=[("tuer_fl", "DOOR_OPEN_FL", "=1"), ("tuer_fr", "DOOR_OPEN_FR", "=1"),
              ("tuer_hl", "DOOR_OPEN_RL", "=1"), ("tuer_hr", "DOOR_OPEN_RR", "=1"),
              ("rueckwaerts", "GEAR_PACKET.GEAR", "=1"), ("drehzahl", "POWERTRAIN.ENGINE_RPM", None, 0)]),
    dict(file="toyota", key="toyota-iq", dbc="toyota_iQ_2009_can", kbit=500, name="iQ (2009)",
         sig=[("tuer_fl", "DOOR_LEFT", "=1"), ("tuer_fr", "DOOR_RIGHT", "=1"), ("heck", "DOOR_TRUNK", "=1"),
              ("handbremse", "DOORS.HANDBRAKE", "=1"), ("drehzahl", "ENGINE.ENGINE_RPM", None, 0)]),
    # ------------------------------------------------------------------ BMW
    dict(file="bmw", maker="BMW", key="bmw-e9x", dbc="bmw_e9x_e8x", kbit=500, name="1er/3er E8x/E9x (2004–2013)",
         sig=[("zuendung", "TerminalStatus.IgnitionOff", "=0"), ("rueckwaerts", "Speed.MovingReverse", "=1"),
              ("handbremse", "InstrumentClusterStatus_KOMBI.HandbrakeActive", "=1"),
              ("drehzahl", "AccPedal.EngineSpeed", None, 0)]),
    # ------------------------------------------------------------------ Mazda
    dict(file="mazda", maker="Mazda", key="mazda-2017", dbc="mazda_2017", kbit=500, name="CX-5/CX-9/Mazda 3/6 (ca. 2017)",
         sig=[("verriegelt", "DOORS.DOORS_UNLOCKED", "=0"), ("drehzahl", "ENGINE_DATA.RPM", None, 0),
              ("aussen", "CHECK_AND_TEMP.OUTDOOR_TEMP", None, 0)]),
    # ------------------------------------------------------------------ Volvo
    dict(file="volvo", maker="Volvo", key="volvo-v60-2015", dbc="volvo_v60_2015_pt", kbit=500, name="V60/S60 (2015)",
         sig=[("tuer_fl", "Doors.DriverDoorClosed", "=0"), ("tuer_fr", "Doors.PassengerDoorClosed", "=0"),
              ("drehzahl", "EngineData.EngineRpm", None, 0)]),
    # ------------------------------------------------------------------ MG (SAIC)
    dict(file="mg", maker="MG (SAIC)", key="mg-hsc2", dbc="mg", kbit=500, name="MG4/ZS EV u. a. (Gateway HSC2)",
         sig=[("tuer_fl", "DrvrDoorOpenStsHSC2", "!0"), ("tuer_fr", "FrtPsngDoorOpenStsHSC2", "!0"),
              ("tuer_hl", "RLDoorOpenStsHSC2", "!0"), ("tuer_hr", "RRDoorOpenStsHSC2", "!0")]),
    # ------------------------------------------------------------------ Jeep / Chrysler / Dodge
    dict(file="jeep-chrysler", maker="Jeep, Chrysler, Dodge (FCA)", key="fca-cusw", dbc="chrysler_cusw", kbit=500,
         name="CUSW (Jeep Cherokee KL, Chrysler 200, Dodge Dart …)",
         sig=[("tuer_fl", "DOOR_OPEN_FL", "=1"), ("tuer_fr", "DOOR_OPEN_FR", "=1"),
              ("tuer_hl", "DOOR_OPEN_RL", "=1"), ("tuer_hr", "DOOR_OPEN_RR", "=1"), ("heck", "DOORS.TRUNK", "=1")]),
    # ------------------------------------------------------------------ BYD
    dict(file="byd", maker="BYD", key="byd-atto3", dbc="byd_atto3", kbit=500, name="Atto 3",
         sig=[("tuer_fl", "FRONT_LEFT_DOOR", "=1"), ("tuer_fr", "FRONT_RIGHT_DOOR", "=1"),
              ("tuer_hl", "BACK_LEFT_DOOR", "=1"), ("tuer_hr", "BACK_RIGHT_DOOR", "=1")]),
    # ------------------------------------------------------------------ Tesla
    dict(file="tesla", maker="Tesla", key="tesla-s", dbc="tesla_can", kbit=500, name="Model S (Fahrzeug-CAN)",
         sig=[("tuer_fl", "DOOR_STATE_FL", "=1"), ("tuer_fr", "DOOR_STATE_FR", "=1"),
              ("tuer_hl", "DOOR_STATE_RL", "=1"), ("tuer_hr", "DOOR_STATE_RR", "=1"),
              ("haube", "DOOR_STATE_FrontTrunk", "=1")]),
]

VALUE_PTS = {"drehzahl", "tempo", "tank", "tank_l", "km", "aussen", "kuehlwasser", "spannung"}


def load_dbc(name, local):
    if local:
        with io.open(os.path.join(local, name + ".dbc"), encoding="latin-1") as f:
            return f.read()
    return urllib.request.urlopen(RAW % name, timeout=60).read().decode("latin-1")


def parse_dbc(txt):
    """{(msg, sig): (id, ext, start, len, motorola, signed, factor, offset)} und {sig: [..]} fuer eindeutige Namen"""
    full, by_sig = {}, {}
    cur = None
    for line in txt.splitlines():
        m = re.match(r'^BO_ (\d+) (\w+)\s*:', line)
        if m:
            raw = int(m.group(1))
            cur = (raw & 0x1FFFFFFF, bool(raw & 0x80000000) or (raw & 0x1FFFFFFF) > 0x7FF, m.group(2))
            continue
        m = re.match(r'^\s+SG_ (\w+)\s*(?:m\d+|M)?\s*:\s*(\d+)\|(\d+)@([01])([+-]) \(([^,]+),([^)]+)\)', line)
        if m and cur:
            v = (cur[0], cur[1], int(m.group(2)), int(m.group(3)), m.group(4) == "0", m.group(5) == "-",
                 float(m.group(6)), float(m.group(7)))
            full[(cur[2], m.group(1))] = v
            by_sig.setdefault(m.group(1), []).append(v)
    return full, by_sig


def num(x):
    s = ("%.6f" % x).rstrip("0").rstrip(".")
    return s if s not in ("-0", "") else "0"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--dbc", help="lokaler Ordner opendbc/dbc (statt GitHub)")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    files = {}
    cache = {}
    for t in TYPES:
        if t["dbc"] not in cache:
            print("lese", t["dbc"])
            cache[t["dbc"]] = parse_dbc(load_dbc(t["dbc"], a.dbc))
        full, by_sig = cache[t["dbc"]]
        f = files.setdefault(t["file"], {"maker": t.get("maker", t["file"]), "lines": []})
        hint = t.get("hint", HINT_PT % t["dbc"])
        L = f["lines"]
        L.append("")
        L.append("T|%s|%s|%d|%s" % (t["key"], t["name"], t["kbit"], hint))
        for s in t["sig"]:
            pt, ref, cond = s[0], s[1], s[2]
            if "." in ref:
                v = full.get(tuple(ref.split(".", 1)))
            else:
                c = by_sig.get(ref, [])
                if len(c) > 1:
                    sys.exit("%s: Signal %s mehrdeutig – NACHRICHT.SIGNAL angeben" % (t["dbc"], ref))
                v = c[0] if c else None
            if not v:
                sys.exit("%s: Signal %s fehlt" % (t["dbc"], ref))
            cid, ext, start, ln, mot, sgn, fac, off = v
            art = ("m" if mot else "i") + ("s" if sgn else "")
            idt = ("%08X" if ext else "%03X") % cid
            if pt in VALUE_PTS:
                if cond is not None:
                    sys.exit("%s: Wert %s ohne Bedingung angeben" % (t["key"], pt))
                inval = s[3] if len(s) > 3 else 0
                L.append("S|%s|%s|%d|%d|%s|%s|%s%s" % (pt, idt, start, ln, art, num(fac), num(off),
                                                        ("|%d" % inval) if inval else ""))
            else:
                L.append("S|%s|%s|%d|%d|%s|%s" % (pt, idt, start, ln, art, cond))
    os.makedirs(a.out, exist_ok=True)
    for name, f in sorted(files.items()):
        path = os.path.join(a.out, name + ".txt")
        with io.open(path, "w", encoding="utf-8", newline="\n") as o:
            o.write("# Simple Open Camper – Fahrzeug-CAN, Hersteller-Datei (Format: src/vehcan.h, Anleitung: README.md)\n")
            o.write("# Erzeugt mit tools/opendbc_export.py aus commaai/opendbc – MIT-Lizenz, Copyright (c) 2020 Comma.ai, Inc.,\n")
            o.write("# siehe LICENSE-opendbc.txt. Beta: an keinem Fahrzeug mit Simple Open Camper geprueft.\n")
            o.write("# Nicht von Hand aendern (wird ueberschrieben) – eigene Ergebnisse gehoeren in eigene.txt.\n")
            o.write("H|%s\n" % f["maker"])
            o.write("\n".join(f["lines"]).lstrip("\n") + "\n")
        print("geschrieben", path)


if __name__ == "__main__":
    main()
