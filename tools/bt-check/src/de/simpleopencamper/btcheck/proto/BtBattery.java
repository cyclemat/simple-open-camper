package de.simpleopencamper.btcheck.proto;

/**
 * "BT-Battery" (PowerBoozt, Wattstunde Nova, Caratec). Dienst FFF0, Antworten FFF1, Anfrage ":015150000EFE~" an FFF2
 * oder FFF1 (je nach Funkmodul – darum zwei Instanzen). Antwort ":" + Hex-Text + "~", dazwischen evtl. Nullbytes.
 * Als Bytes: [0..1] 01 54 · [3] Schluessel (alles damit XOR) · [12] 16 Zellen je 2 (mV) · [44] Zustand 2 ·
 * [48] 4 Temperaturen (-40 °C) · [54] Strom 4 (mA, Bit 31 = entladen) · [62] Spannung 2 (mV) · [67] Zyklen 2 ·
 * [69] Ladestand · [70] Nennkapazitaet 4 (mAh). Die Pruefsumme stimmt bei Nova nicht -> Plausibilitaetspruefung.
 */
public class BtBattery extends BaseA {
    public BtBattery(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
    }

    @Override
    public String id() {
        return "PowerBoozt / Wattstunde Nova";
    }

    /** Anfragen an FFF1 bei MAC 10:23:81 / 60:6E:41 (Nova), sonst an FFF2. */
    private static boolean preferFff1(String mac) {
        String m = mac == null ? "" : mac.toUpperCase(java.util.Locale.ROOT);
        return m.startsWith("10:23:81") || m.startsWith("60:6E:41");
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        String un = upName(l);
        boolean hit = un.startsWith("BT-BATTERY") || un.endsWith(" NOVA");
        if (!hit) {   // Nova Core: Herstellerdaten (6 Byte samt ID-Bytes) = eigene MAC
            byte[] m = fullMfr(l);
            int[] a = macBytes(l.mac());
            hit = m.length == 6 && a != null;
            for (int i = 0; hit && i < 6; i++) hit = (m[i] & 0xFF) == a[i];
        }
        if (!hit) return 1;
        boolean mine = "FFF1".equals(wr) == preferFff1(l.mac());
        return mine ? 2 : 1;   // die andere Schreib-Variante bleibt als zweiter Versuch
    }

    @Override
    public void start(Link l) {
        rxClear();
        send(l, ascii(Berger.REQ));
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !ntf.equals(chr)) return;
            rxAdd(data);
            int from = 0;
            while (true) {
                int a = idx(':', from);
                if (a < 0) {
                    if (rxn > 800) rxClear();
                    return;
                }
                int e = idx('~', a);
                if (e < 0) {
                    if (rxn > 800) rxClear();
                    return;
                }
                byte[] p = decode(a + 1, e);
                if (p != null) {
                    rxDrop(e + 1);
                    parse(p, l);
                    return;
                }
                from = a + 1;
            }
        } catch (RuntimeException ex) {
            rxClear();
        }
    }

    private int idx(char c, int from) {
        for (int i = from; i < rxn; i++) if (u8(rx, i) == c) return i;
        return -1;
    }

    /** Hex-Text rx[a..e) -> entschluesselte Bytes; null wenn kein gueltiger Datenrahmen. */
    private byte[] decode(int a, int e) {
        byte[] p = new byte[(e - a) / 2 + 1];
        int n = 0, hi = -1;
        for (int i = a; i < e; i++) {
            if (rx[i] == 0) continue;   // Fuellbytes
            int x = nib(u8(rx, i));
            if (x < 0) return null;
            if (hi < 0) hi = x;
            else {
                p[n++] = (byte) (hi << 4 | x);
                hi = -1;
            }
        }
        if (hi >= 0 || n < 75) return null;   // 74 Byte Werte + Pruefsumme
        int key = p[3] & 0xFF;
        byte[] o = new byte[n];
        for (int i = 0; i < n; i++) o[i] = (byte) (p[i] ^ key);
        if ((o[0] & 0xFF) != 0x01 || (o[1] & 0xFF) != 0x54) return null;
        return o;
    }

    private void parse(byte[] q, Link l) {
        if (q.length < 75) return;
        double[] c = new double[16];
        int n = 0;
        for (int k = 0; k < 16; k++) {
            int mv = be16(q, 12 + 2 * k);
            if (mv > 1000 && mv < 5000) c[n++] = mv / 1000.0;
        }
        int state = be16(q, 44);
        double[] t = new double[4];
        int tn = 0;
        for (int k = 0; k < 4; k++) {
            int x = u8(q, 48 + k);
            if (x != 0) t[tn++] = x - 40;   // 0 = kein Fuehler
        }
        long cur = be32(q, 54);
        double a = (cur & 0x7FFFFFFFL) / 1000.0 * ((cur & 0x80000000L) != 0 ? -1 : 1);
        double v = be16(q, 62) / 1000.0;
        int soc = u8(q, 69);
        if (!(v > 5 && v < 70) || soc > 100 || !(a > -2000 && a < 2000)) {
            l.log("BT-Battery: Antwort unplausibel");
            return;
        }
        d.cells = java.util.Arrays.copyOf(c, n);
        d.temps = java.util.Arrays.copyOf(t, tn);
        d.amp = a;
        d.volt = v;
        d.cycles = be16(q, 67);
        d.soc = soc;
        d.fullAh = be32(q, 70) / 1000.0;
        int al = state & 0x0FFC;   // Schutzbits 2..11 des Zustands
        d.alarm = al != 0 ? "Schutzbits " + hex4(al) : "";
        d.extra.put("Zustand", state == 0xF001 ? "lädt" : state == 0xF002 ? "entlädt" : state == 0xF000 ? "Ruhe" : hex4(state));
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        d.ok(l.now());
    }
}
