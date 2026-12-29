package de.simpleopencamper.btcheck.proto;

import java.nio.charset.StandardCharsets;

/**
 * Power Quarry / Shentec (CBT-BMS): Schreiben FFE5/FFE9, Empfang FFE0/FFE4.
 * Binaer: AA 55 CMD LEN DATA SUM 0A 0D (Antwort endet auch 0D 0A), SUM = (CMD + LEN + DATA) & 0xFF.
 * ASCII: "~" ... "\r" (Hex-Ziffern), Pruefsumme und Laenge wie in der Firmware.
 * Nur Messwert-Abfragen.
 */
public class PowerQuarry extends SeqB {
    static final int UNKNOWN = 0, HEX = 1, ASCII = 2;

    /** Produkttabelle der App: Code (Namensanfang), Modell, Ah, Zellen. */
    static final String[][] PRODUCTS = {
        {"0A", "VB101", "172", "4"}, {"0B", "VB201", "172", "4"}, {"0C", "VB001", "172", "4"}, {"0D", "VB002", "258", "4"},
        {"0E", "VB007", "120", "4"}, {"0F", "VB102", "258", "4"}, {"09", "VB016", "200", "4"}, {"08", "VB103", "240", "4"},
        {"07", "VB104", "480", "4"}, {"10", "VB029", "40", "4"}, {"11", "VB030", "100", "4"}, {"12", "VB031", "750", "4"},
        {"16", "VB028", "300", "4"}, {"18", "VB107", "135", "4"}, {"19", "VB038", "50", "4"}, {"1C", "VB042", "60", "4"},
        {"1A", "VB043", "150", "4"}, {"CBT001", "CBT001", "480", "4"}, {"VB106", "VB106", "42", "4"}, {"13", "VB032", "100", "8"},
        {"A0", "VB032", "100", "8"}, {"A1", "VB017", "135", "8"}, {"A2", "VB033", "200", "8"}, {"C0", "VB039", "50", "16"},
        {"20", "VB046", "175", "4"}, {"17", "VB024", "200", "4"}, {"14", "VB037", "135", "4"}, {"15", "VB035", "270", "4"},
    };
    /** Binaer-Abfragen eines Durchlaufs: Kapazitaet/Zyklen, SoC/MOS, Spannung/Strom, Temperatur, Zellen, Alarme. */
    static final int[] CMDS = {0x15, 0x0A, 0x0B, 0x09, 0x05, 0x06, 0x07, 0x08, 0x21};
    static final String ASCII_REQ = "~11014642E00201FD35\r";

    private final int mode;
    private String[] prod;
    private int cells = 4;
    private double[] cmv = new double[0];
    private boolean cellsDone;

    public PowerQuarry(boolean ascii) {
        mode = ascii ? ASCII : HEX;
    }

    @Override
    public String id() {
        return "Power Quarry";
    }

    @Override
    public String variant() {
        return (mode == ASCII ? "ASCII" : "binär") + ": Schreiben FFE5/FFE9, Notify FFE0/FFE4";
    }

    static String[] byCode(String code) {
        for (String[] p : PRODUCTS) if (code.equals(p[0])) return p;
        return null;
    }

    static String[] byPrefix(String name) {
        for (String[] p : PRODUCTS) if (name.startsWith(p[0])) return p;
        for (String[] p : PRODUCTS) if (name.startsWith(p[1])) return p;
        return null;
    }

    /** Erkennung wie die Firmware (pq_detect). out[0] = Produkt oder null. */
    static int detect(String rawName, int mfrId, byte[] mfrData, String[][] out) {
        out[0] = null;
        if (rawName == null || rawName.isEmpty()) return UNKNOWN;
        String name = UtilB.up(rawName);
        while (name.endsWith(" ")) name = name.substring(0, name.length() - 1);
        // Herstellerdaten samt ID-Bytes: "CBT^", Version, ...
        if (mfrId == 0x4243 && mfrData != null && mfrData.length >= 4 && mfrData[0] == 'T' && mfrData[1] == '^'
            && (mfrData[2] & 0xFF) > 1) {
            out[0] = byPrefix(name);
            return (mfrData[2] & 0xFF) == 2 ? ASCII : UNKNOWN;
        }
        if (name.length() == 10 && (out[0] = byCode(name.substring(0, 2))) != null) return HEX;
        if (name.startsWith("VB") || name.startsWith("CBT")) {
            out[0] = byPrefix(name);
            return HEX;
        }
        return UNKNOWN;
    }

    @Override
    public int match(Link l) {
        if (l.props("FFE5", "FFE9") == 0 || l.props("FFE0", "FFE4") == 0) return 0;
        String[][] p = new String[1][];
        return detect(l.name(), l.mfrId(), l.mfrData(), p) == mode ? 2 : 1;
    }

    @Override
    protected void reset(Link l) {
        cells = 4;
        cmv = new double[0];
        cellsDone = false;
        String[][] p = new String[1][];
        detect(l.name(), l.mfrId(), l.mfrData(), p);
        prod = p[0];
        if (prod != null) {
            cells = Integer.parseInt(prod[3]);
            d.extra.put("Modell", prod[1] + " (" + prod[2] + UtilB.SP + "Ah, " + prod[3] + " Zellen)");
        }
    }

    @Override
    protected boolean isRx(String chr) {
        return chr.equalsIgnoreCase("FFE4");
    }

    @Override
    protected int steps() {
        return mode == ASCII ? 1 : CMDS.length;
    }

    @Override
    protected boolean send(int s, Link l) {
        if (mode == ASCII) {
            l.write("FFE5", "FFE9", ASCII_REQ.getBytes(StandardCharsets.US_ASCII));
            return true;
        }
        int cmd = CMDS[s];
        if (s == 0) {
            cmv = new double[0];
            cellsDone = false;
        }
        if (cmd >= 0x05 && cmd <= 0x08 && (cellsDone || cmv.length >= cells)) return false;
        l.write("FFE5", "FFE9", new byte[] {(byte) 0xAA, 0x55, (byte) cmd, 0x00, (byte) cmd, 0x0A, 0x0D});
        return true;
    }

    @Override
    protected int onTimeout(int s, Link l) {
        if (mode == HEX && CMDS[s] >= 0x05 && CMDS[s] <= 0x08) cellsDone = true;   // wie die Firmware: Rest auslassen
        return NEXT;
    }

    /** Binaer-Rahmen zum Befehl cmd suchen; null = (noch) keiner. */
    private byte[] hexFrame(int cmd) {
        for (int i = 0; i + 4 <= rxLen; i++) {
            if (u8(rx, i) != 0xAA || u8(rx, i + 1) != 0x55) continue;
            int total = u8(rx, i + 3) + 7;
            if (i + total > rxLen) return null;
            int sum = 0;
            for (int k = 2; k < total - 3; k++) sum += u8(rx, i + k);
            int t1 = u8(rx, i + total - 2), t2 = u8(rx, i + total - 1);
            boolean tail = (t1 == 0x0A && t2 == 0x0D) || (t1 == 0x0D && t2 == 0x0A);
            if ((sum & 0xFF) == u8(rx, i + total - 3) && tail && u8(rx, i + 2) == cmd) {
                byte[] o = new byte[u8(rx, i + 3)];
                System.arraycopy(rx, i + 4, o, 0, o.length);
                return o;
            }
        }
        return null;
    }

    private static int hx(int c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    }

    /** ASCII-Rahmen pruefen, INFO als Bytes; null = (noch) keiner. */
    private byte[] asciiFrame() {
        int a = -1, e = -1;
        for (int i = 0; i < rxLen && a < 0; i++) if (rx[i] == '~') a = i;
        if (a < 0) return null;
        for (int i = a; i < rxLen && e < 0; i++) if (rx[i] == '\r') e = i;
        if (e < 0) return null;
        int n = e - a - 1;   // Zeichen zwischen ~ und \r
        if (n < 16 || n % 2 != 0) return null;
        int sum = 0;
        for (int i = 0; i + 4 < n; i++) sum += u8(rx, a + 1 + i);
        byte[] b = new byte[n / 2];
        for (int i = 0; i < n; i += 2) {
            int h = hx(u8(rx, a + 1 + i)), lo = hx(u8(rx, a + 2 + i));
            if (h < 0 || lo < 0) return null;
            b[i / 2] = (byte) (h << 4 | lo);
        }
        int cs = be16(b, b.length - 2);
        if (((sum + cs) & 0xFFFF) != 0) return null;
        if ((be16(b, 4) & 0xFFF) != n - 16) return null;
        byte[] info = new byte[b.length - 8];
        System.arraycopy(b, 6, info, 0, info.length);
        return info;
    }

    @Override
    protected int parse(int s, Link l) {
        return mode == ASCII ? parseAscii(l) : parseHex(CMDS[s], l);
    }

    private int parseAscii(Link l) {
        byte[] p = asciiFrame();
        if (p == null) return MORE;
        int n = p.length;
        if (n < 1) return NEXT;
        int m = u8(p, 0);
        if (n < 1 + 2 * m + 1) return NEXT;
        int tc = u8(p, 1 + 2 * m), nmos = tc >> 4, nct = tc & 0x0F;
        if (n != 2 * m + 2 * (nmos + nct) + 23) {
            l.log("Power Quarry: ASCII-Antwort hat unerwartete Länge " + n);
            return NEXT;
        }
        int i = 1;
        double[] c = new double[m];
        for (int k = 0; k < m; k++, i += 2) c[k] = be16(p, i) / 1000.0;
        i++;
        i += 2 * nmos;   // MOS-Temperaturen: wie die Firmware uebersprungen
        double[] t = new double[nct];
        for (int k = 0; k < nct; k++, i += 2) t[k] = be16s(p, i) / 10.0;
        d.amp = be16s(p, i) / 10.0;
        i += 2;
        d.volt = be16(p, i) / 10.0;
        i += 2;
        d.soc = be16s(p, i);
        i += 3;
        d.cycles = be16(p, i);
        d.cells = c;
        d.temps = t;
        d.ok(l.now());
        return NEXT;
    }

    private int parseHex(int cmd, Link l) {
        byte[] p = hexFrame(cmd);
        if (p == null) return MORE;
        switch (cmd) {
            case 0x15:   // Kapazitaet Ah, Zyklen
                if (p.length >= 4) {
                    if (le16(p, 0) > 0) d.fullAh = le16(p, 0);
                    d.cycles = le16(p, 2);
                }
                break;
            case 0x0A:   // SoC, MOS-Status (Bedeutung am Akku unklar: nur Rohwert zeigen)
                if (p.length >= 2) {
                    d.soc = u8(p, 0);
                    d.extra.put("MOS-Status (roh)", String.format("0x%02X", u8(p, 1)));
                    if (!Double.isNaN(d.volt)) d.ok(l.now());
                }
                break;
            case 0x0B:   // Spannung mV, Strom mA (+ laden)
                if (p.length >= 8) {
                    d.volt = le32(p, 0) / 1000.0;
                    d.amp = (int) le32(p, 4) / 1000.0;
                    d.ok(l.now());
                }
                break;
            case 0x09:
                if (p.length >= 2) d.temps = new double[] {le16s(p, 0)};
                break;
            case 0x21:
                if (p.length >= 4) {
                    int al = u8(p, 1) | u8(p, 2) << 8 | u8(p, 3) << 16;
                    d.alarm = al == 0 ? "" : String.format("Schutzmeldung (Bits 0x%06X)", al);
                }
                break;
            default: {   // 0x05..0x08: je bis zu fuenf Zellen in mV
                int add = Math.min(p.length / 2, 5);
                double[] c = new double[Math.min(cmv.length + add, cells)];
                for (int k = 0; k < c.length; k++) c[k] = k < cmv.length ? cmv[k] : le16(p, 2 * (k - cmv.length)) / 1000.0;
                cmv = c;
                d.cells = c.clone();
            }
        }
        return NEXT;
    }
}
