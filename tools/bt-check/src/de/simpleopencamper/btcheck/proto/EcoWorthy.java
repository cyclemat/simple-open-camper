package de.simpleopencamper.btcheck.proto;

/**
 * Eco-Worthy / DCHouse: Dienst FFF0, Notify FFF1, Schreiben FFF2. Nach zwei Startbefehlen schickt der Akku die Rahmen
 * A1 (Werte) und A2 (Zellen, Temperaturen), beginnend mit A1/A2 (Version 1) oder MAC + A1/A2 (Version 2, vorn um
 * 2 Byte aufgefuellt), am Ende CRC-16/Modbus (Little Endian).
 */
public class EcoWorthy extends Proto {
    static final byte[] INIT1 = hex("FF 08 02 00 0B 01 00 64 01 FF FF FF FF FF FF FF 00 2D");
    static final byte[] INIT2 = hex("FF 08 02 00 0B 01 00 14 01 FF FF FF FF FF FF FF 65 EF");

    private final byte[] rx = new byte[400];
    private int n;
    private long lastRx;

    @Override
    public String id() {
        return "Eco-Worthy";
    }

    @Override
    public String variant() {
        return "Dienst FFF0, Notify FFF1, Schreiben FFF2";
    }

    @Override
    public int match(Link l) {
        if (l.props("FFF0", "FFF1") == 0 || l.props("FFF0", "FFF2") == 0) return 0;
        String un = UtilB.up(l.name());
        return un.startsWith("ECO-WORTHY") || un.startsWith("DCHOUSE") ? 2 : 1;
    }

    private void init(Link l) {
        l.write("FFF0", "FFF2", INIT1);
        l.write("FFF0", "FFF2", INIT2);
    }

    @Override
    public void start(Link l) {
        n = 0;
        lastRx = l.now();
        init(l);
    }

    @Override
    public void poll(Link l) {
        if (l.now() - lastRx < 4000) return;   // Akku sendet noch von selbst
        lastRx = l.now();
        init(l);
    }

    @Override
    public int timeoutMs() {
        return 4000;
    }

    private static boolean crcOk(byte[] b, int len) {
        if (len < 10) return false;
        int c = crc16(b, 0, len - 2);
        return u8(b, len - 2) == (c & 0xFF) && u8(b, len - 1) == (c >> 8);
    }

    @Override
    public void onData(String chr, byte[] b, Link l) {
        if (chr == null || b == null || !chr.equalsIgnoreCase("FFF1")) return;
        // Firmware: jeder Notify ist ein ganzer Rahmen. Bei kleiner MTU zusaetzlich: Stuecke sammeln, bis die CRC passt.
        if (crcOk(b, b.length)) {
            n = 0;
            frame(b, b.length, l);
            return;
        }
        if (b.length > rx.length) return;
        if (n + b.length > rx.length) n = 0;
        System.arraycopy(b, 0, rx, n, b.length);
        n += b.length;
        if (crcOk(rx, n)) {
            int len = n;
            n = 0;
            frame(rx, len, l);
        }
    }

    private void frame(byte[] f, int len, Link l) {
        byte[] m = UtilB.mac(l.mac());
        boolean v2 = m != null && len > 7 && (u8(f, 6) == 0xA1 || u8(f, 6) == 0xA2);
        for (int i = 0; v2 && i < 6; i++) v2 = f[i] == m[i];
        boolean v1 = u8(f, 0) == 0xA1 || u8(f, 0) == 0xA2;
        if (!v1 && !v2) return;
        int typ = v2 ? u8(f, 6) : u8(f, 0), sh = v2 ? 2 : 0;
        byte[] q = new byte[len + sh];
        System.arraycopy(f, 0, q, sh, len);
        lastRx = l.now();
        if (typ == 0xA1) {
            if (q.length < 53) return;
            boolean cA = u8(q, 0) == 0xA1;   // Version 1: Strom in 0,01 A, Version 2: 0,1 A
            d.soc = be16(q, 16);
            d.volt = be16(q, 20) / 100.0;
            d.amp = be16s(q, 22) / (cA ? 100.0 : 10.0);
            if (be16(q, 26) > 0) d.fullAh = be16(q, 26) / 100.0;
            int al = be16(q, 51);
            d.alarm = al == 0 ? "" : String.format("Schutzmeldung (Bits 0x%04X)", al);
            d.extra.put("Rahmenversion", v2 ? "2 (mit MAC)" : "1");
            d.ok(l.now());
        } else {
            if (q.length < 84) return;
            int nc = be16(q, 14), k = 0;
            double[] c = new double[32];
            for (int i = 0; i < nc && i < 32 && 17 + 2 * i < q.length; i++) {
                int mv = be16(q, 16 + 2 * i);
                if (mv != 0) c[k++] = mv / 1000.0;
            }
            d.cells = java.util.Arrays.copyOf(c, k);
            if (be16(q, 80) > 0) d.temps = new double[] {be16s(q, 82) / 10.0};
        }
    }
}
