package de.simpleopencamper.btcheck.proto;

/**
 * Liontron EKOcast: nur Werbepakete, keine Verbindung. Herstellerdaten 11 02 (Telink 0x0211) + 27 Byte, Big-Endian
 * (Index p[] ohne die ID): p[2..3] Schutzbits (Bit 14 = eigene PIN), p[4..5] Spannung (obere 13 Bit x 0,01 V, untere
 * 2 Bit FET), p[6..7] Strom (roh - 32767) x 0,01 A, p[8..9] Rest-Ah, p[10..11] Nenn-Ah (x 10 bei p[15] Bit 0+1),
 * p[12] SoC, p[13] Bit 0..2 Zellen - 1, Zyklen p[14] << 6 | p[15] >> 2, p[17..24] Zellen (roh x 10 + 1500 mV),
 * p[25] BMS-Version, p[26] Chip-Typ. Keine Pruefsumme – nur plausible Werte gelten (die Telink-ID haben viele Geraete).
 */
public final class Liontron {
    private Liontron() {
    }

    /** Werte aus den rohen Werbedaten (AD-Strukturen); null, wenn es kein lesbarer Liontron-Rahmen ist. */
    public static BatData fromAdv(String name, byte[] adv) {
        for (int n = 0; ; n++) {
            byte[] md = ProtosC.advField(adv, 0xFF, n);
            if (md == null) return null;
            BatData d = parse(md);
            if (d == null) continue;
            byte[] fw = serviceData(adv, 0x262A);   // Firmware: Buchstabe, Haupt-, Unterversion
            if (fw != null && fw.length >= 3) {
                char c = (char) (fw[0] & 0xFF);
                d.extra.put("Firmware", (c >= 0x20 && c < 0x7F ? c : '?') + " " + (fw[1] & 0xFF) + "." + (fw[2] & 0xFF)
                        + (c == 'B' ? " (Grund-Firmware ohne EKOcast)" : ""));
            }
            return d;
        }
    }

    private static byte[] serviceData(byte[] adv, int uuid) {
        for (int n = 0; ; n++) {
            byte[] f = ProtosC.advField(adv, 0x16, n);
            if (f == null) return null;
            if (f.length >= 2 && ((f[0] & 0xFF) | (f[1] & 0xFF) << 8) == uuid) {
                byte[] r = new byte[f.length - 2];
                System.arraycopy(f, 2, r, 0, r.length);
                return r;
            }
        }
    }

    /** md = Herstellerdaten samt der zwei ID-Bytes. */
    static BatData parse(byte[] md) {
        if (md.length < 2 || (md[0] & 0xFF) != 0x11 || (md[1] & 0xFF) != 0x02) return null;
        int n = md.length - 2;
        int[] p = new int[n];
        for (int i = 0; i < n; i++) p[i] = md[i + 2] & 0xFF;
        if (n >= 60 && p[0] == 0x01) return null;   // BLE5-Rahmen: anderer Aufbau, undokumentiert
        if (n < 27) return null;
        int vr = p[4] << 8 | p[5];
        double v = (vr >> 3) / 100.0;
        int fet = p[5] & 0x03;
        boolean x10 = (p[15] & 0x03) == 0x03;   // grosse Akkus: Strom und Kapazitaeten in 0,1 statt 0,01
        double k = x10 ? 10.0 : 1.0;
        double a = ((p[6] << 8 | p[7]) - 32767) / 100.0 * k;
        double rem = (p[8] << 8 | p[9]) / 100.0 * k, cap = (p[10] << 8 | p[11]) / 100.0 * k;
        int soc = p[12] >> 1;
        int ntc = (((p[13] & 0xF8) >> 3) | ((p[12] & 0x01) << 5)) * 2 - 30;
        int cells = (p[13] & 0x07) + 1;
        int cycles = p[14] << 6 | p[15] >> 2;
        int lock = p[2] << 8 | p[3];
        if (soc > 100 || v < 2.0 || v > 70.0) return null;
        double per = v / cells;
        if (per < 2.0 || per > 4.0) return null;

        BatData d = new BatData();
        d.volt = v;
        d.amp = a;
        d.soc = soc;
        d.remAh = rem;
        d.fullAh = cap;
        d.cycles = cycles;
        d.cells = new double[cells];
        for (int i = 0; i < cells; i++) d.cells[i] = (p[17 + i] * 10 + 1500) / 1000.0;
        d.chgOn = (fet & 1) != 0 ? 1 : 0;
        d.disOn = (fet & 2) != 0 ? 1 : 0;
        d.alarm = protText(lock & 0x3FFF);
        d.extra.put("PIN", (lock & 0x4000) != 0 ? "eigene" : "ab Werk");
        d.extra.put("BMS-Version", String.valueOf(p[25]));
        d.extra.put("Chip-Typ", String.valueOf((p[26] >> 4) & 0x07));
        if (x10) d.extra.put("Skalierung", "x10");
        d.extra.put("Funk-Temperatur", ntc + ProtosC.SP + "°C (laut Liontron fest, kein Messwert)");
        d.valid = true;   // stamp setzt der Aufrufer (hier gibt es keine Link-Uhr)
        return d;
    }

    /** Schutzbits wie die Liontron-App; "" = keine. */
    static String protText(int prot) {
        int[] bit = {0x0001, 0x0002, 0x0004, 0x0008, 0x0050, 0x00A0, 0x0100, 0x0200, 0x1000};
        String[] txt = {"Zelle zu hoch (Ausgleich)", "Zelle zu tief", "Akku zu hoch", "Akku zu tief", "zu warm", "zu kalt",
                "Überstrom Laden", "Überstrom Entladen", "gesperrt"};
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < bit.length; i++)
            if ((prot & bit[i]) != 0) s.append(s.length() > 0 ? ", " : "").append(txt[i]);
        int rest = prot & ~0x13FF;
        if (rest != 0) s.append(s.length() > 0 ? ", " : "").append(String.format("0x%04X", rest));
        return s.toString();
    }
}
