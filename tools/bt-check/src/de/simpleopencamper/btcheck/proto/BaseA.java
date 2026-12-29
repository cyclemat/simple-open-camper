package de.simpleopencamper.btcheck.proto;

import java.util.Locale;

/** Gemeinsames der Gruppe A: Dienst-Anordnung, Empfangspuffer, kleine Helfer. */
abstract class BaseA extends Proto {
    protected final String svc, ntf, wr;
    /** Empfangspuffer (Notify-Stuecke werden hier zusammengesetzt). */
    protected byte[] rx = new byte[512];
    protected int rxn;

    BaseA(String svc, String ntf, String wr) {
        this.svc = svc;
        this.ntf = ntf;
        this.wr = wr;
    }

    @Override
    public String variant() {
        return "Dienst " + shortId(svc) + ", Notify " + shortId(ntf) + ", Schreiben " + shortId(wr);
    }

    private static String shortId(String u) {
        return u.length() > 8 ? u.substring(0, 8).toUpperCase(Locale.ROOT) : u;
    }

    /** true, wenn Dienst, Notify-Eintrag und schreibbarer Eintrag vorhanden sind. */
    protected boolean layout(Link l) {
        if (l == null || !l.hasService(svc)) return false;
        int pn = l.props(svc, ntf), pw = l.props(svc, wr);
        return (pn & (Link.P_NOTIFY | Link.P_INDICATE)) != 0 && (pw & (Link.P_WRITE | Link.P_WRITE_NR)) != 0;
    }

    protected void send(Link l, byte[] req) {
        l.write(svc, wr, req);
    }

    // ---- Puffer
    protected void rxClear() {
        rxn = 0;
    }

    protected void rxAdd(byte[] data) {
        if (data == null || data.length == 0) return;
        if (data.length > 4096) return;
        if (rxn + data.length > 4096) rxn = 0;   // Muell: von vorn
        if (rxn + data.length > rx.length) {
            byte[] nb = new byte[Math.max(rx.length * 2, rxn + data.length)];
            System.arraycopy(rx, 0, nb, 0, rxn);
            rx = nb;
        }
        System.arraycopy(data, 0, rx, rxn, data.length);
        rxn += data.length;
    }

    /** Die ersten k Bytes entfernen. */
    protected void rxDrop(int k) {
        if (k <= 0) return;
        if (k >= rxn) {
            rxn = 0;
            return;
        }
        System.arraycopy(rx, k, rx, 0, rxn - k);
        rxn -= k;
    }

    protected byte[] rxCopy(int off, int len) {
        byte[] o = new byte[len];
        System.arraycopy(rx, off, o, 0, len);
        return o;
    }

    // ---- Erkennung
    protected static String upName(Link l) {
        String n = l.name();
        return n == null ? "" : n.toUpperCase(Locale.ROOT);
    }

    protected static String rawName(Link l) {
        String n = l.name();
        return n == null ? "" : n;
    }

    /** Herstellerdaten samt der zwei ID-Bytes (so rechnet die Firmware), leer wenn keine. */
    protected static byte[] fullMfr(Link l) {
        int id = l.mfrId();
        if (id < 0) return new byte[0];
        byte[] m = l.mfrData();
        if (m == null) m = new byte[0];
        byte[] o = new byte[m.length + 2];
        o[0] = (byte) id;
        o[1] = (byte) (id >> 8);
        System.arraycopy(m, 0, o, 2, m.length);
        return o;
    }

    /** Hinweis aus WattCycle-Herstellerdaten: 2 = JBD, 3 = JK, sonst 0. un = Name in Grossbuchstaben. */
    protected static int wcHint(Link l, String un) {
        byte[] m = fullMfr(l);
        boolean wt = un.startsWith("WT") && !un.startsWith("WT-");
        if (m.length == 14 && (m[6] & 0xFF) == 0x57 && (m[7] & 0xFF) == 0x54) return 0;
        if (m.length == 14 && (m[6] & 0xFF) == 0x20 && m[7] == 0 && (wt || un.startsWith("DH"))) return 2;
        if (m.length >= 4 && (m[0] & 0xFF) == 0x54 && (m[1] & 0xFF) == 0x57) {
            int h = (m[2] != 0 ? m[2] : m[3]) & 0x0F;
            if (h == 2) return 2;
            if (h == 3) return 3;
        }
        return 0;
    }

    /** MAC "AA:BB:.." -> 6 Bytes, null wenn nicht lesbar. */
    protected static int[] macBytes(String mac) {
        if (mac == null) return null;
        String[] p = mac.trim().split(":");
        if (p.length != 6) return null;
        int[] m = new int[6];
        try {
            for (int i = 0; i < 6; i++) m[i] = Integer.parseInt(p[i], 16) & 0xFF;
        } catch (NumberFormatException e) {
            return null;
        }
        return m;
    }

    // ---- Texte
    protected static String num(double v, int dec) {
        return String.format(Locale.GERMANY, "%." + dec + "f", v);
    }

    protected static String hex4(long v) {
        return String.format(Locale.ROOT, "0x%04X", v);
    }

    protected static int nib(int c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    }

    protected static byte[] ascii(String s) {
        byte[] b = new byte[s.length()];
        for (int i = 0; i < b.length; i++) b[i] = (byte) s.charAt(i);
        return b;
    }
}
