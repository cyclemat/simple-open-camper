package de.simpleopencamper.btcheck.proto;

/**
 * Daly / Bulltron (Modbus-RTU ueber BLE). Variante D2: Adresse 0xD2, 62 Register ab 0 (Laufdaten), 41 ab 0x80
 * (Nennkapazitaet). Variante 0x81 (Antwortadresse 0x51): 64 Register ab 0 und 62 ab 0x41. Nur Funktion 03 (lesen).
 */
public class Daly extends BaseA {
    private int mode;          // -1 unbekannt, 0 = D2, 1 = 0x81
    private boolean capAsked;
    private byte[] m64;        // erster Block der Variante 0x81

    public Daly(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
    }

    @Override
    public String id() {
        return "Daly/Bulltron";
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        String un = upName(l), name = rawName(l);
        int mid = l.mfrId();
        boolean hit = un.startsWith("DL-") || un.startsWith("DALY") || mid == 0x102 || mid == 0x104 || mid == 0x107
            || mid == 0x302 || mid == 0x303 || mid == 0x402
            || (un.length() >= 7 && un.startsWith("LC") && un.charAt(5) == 'S' && un.charAt(6) == '-')
            || name.contains("DL") || name.contains("JHB");
        if (!hit) {   // rohe Werbedaten: "JHB" oder "DL" (der Dienst FFF0 ist hier ohnehin vorhanden)
            byte[] a = l.adv();
            hit = a != null && (find(a, "JHB") || find(a, "DL"));
        }
        return hit ? 2 : 1;
    }

    private static boolean find(byte[] a, String s) {
        for (int i = 0; i + s.length() <= a.length; i++) {
            boolean eq = true;
            for (int k = 0; k < s.length() && eq; k++) eq = (a[i + k] & 0xFF) == s.charAt(k);
            if (eq) return true;
        }
        return false;
    }

    private static byte[] req(int dev, int reg, int cnt) {
        byte[] r = {(byte) dev, 0x03, (byte) (reg >> 8), (byte) reg, (byte) (cnt >> 8), (byte) cnt, 0, 0};
        int c = crc16(r, 0, 6);
        r[6] = (byte) c;
        r[7] = (byte) (c >> 8);
        return r;
    }

    @Override
    public void start(Link l) {
        mode = -1;
        capAsked = false;
        m64 = null;
        ask(l);
    }

    @Override
    public void poll(Link l) {
        ask(l);
    }

    private void ask(Link l) {
        rxClear();
        if (mode != 1) send(l, req(0xD2, 0x0000, 62));
        // Variante noch unbekannt: gleich auch 0x81 fragen (die Firmware probiert sie erst nach dem Timeout)
        if (mode != 0) send(l, req(0x81, 0x0000, 64));
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !(ntf.equals(chr) || wr.equals(chr))) return;
            rxAdd(data);
            int i = 0;
            while (i + 5 <= rxn) {
                int adr = u8(rx, i), len = u8(rx, i + 2);
                boolean cand = u8(rx, i + 1) == 0x03
                    && ((adr == 0xD2 && (len == 124 || len == 82)) || (adr == 0x51 && (len == 128 || len == 124)));
                int total = len + 5;
                if (!cand || i + total > rxn) {
                    i++;
                    continue;
                }
                int c = crc16(rx, i, total - 2);
                if (u8(rx, i + total - 2) != (c & 0xFF) || u8(rx, i + total - 1) != (c >> 8)) {
                    i++;
                    continue;
                }
                byte[] q = rxCopy(i + 3, len);
                rxDrop(i + total);
                i = 0;
                if (adr == 0xD2 && len == 124) d2(q, l);
                else if (adr == 0xD2) cap(q);
                else if (len == 128) {
                    m64 = q;
                    send(l, req(0x81, 0x0041, 62));
                } else if (m64 != null) x81(m64, q, l);
            }
            if (rxn > 700) rxDrop(rxn - 350);
        } catch (RuntimeException e) {
            rxClear();
        }
    }

    /** Einstellungen ab 0x80: erstes Register = Nennkapazitaet x 0,1 Ah. */
    private void cap(byte[] q) {
        int v = be16(q, 0);
        if (v > 0) d.fullAh = v / 10.0;
    }

    /** Laufdaten D2, 62 Register Big Endian. */
    private void d2(byte[] q, Link l) {
        double[] c = new double[32];
        int n = 0;
        for (int i = 0; i < 32; i++) if (be16(q, 2 * i) != 0) c[n++] = be16(q, 2 * i) / 1000.0;
        d.cells = java.util.Arrays.copyOf(c, n);
        int nt = Math.min(be16(q, 100), 8);
        double[] t = new double[nt];
        for (int i = 0; i < nt; i++) t[i] = be16(q, 2 * (32 + i)) - 40;
        d.temps = t;
        d.volt = be16(q, 80) * 0.1;
        double a = (be16(q, 82) - 30000) * 0.1;
        d.soc = be16(q, 84) / 10.0;
        int state = be16(q, 94);
        if (state == 1) a = Math.abs(a);   // Zustandsregister entscheidet ueber das Vorzeichen (wie die Firmware)
        if (state == 2) a = -Math.abs(a);
        d.amp = a;
        d.remAh = be16(q, 96) * 0.1;
        d.cycles = be16(q, 102);
        d.chgOn = be16(q, 106) == 1 ? 1 : 0;
        d.disOn = be16(q, 108) == 1 ? 1 : 0;
        int a0 = be16(q, 116), a1 = be16(q, 118), a2 = be16(q, 120), a3 = be16(q, 122);
        d.alarm = (a0 | a1 | a2 | a3) != 0
            ? "Schutzregister " + hex4(a0) + " " + hex4(a1) + " " + hex4(a2) + " " + hex4(a3) : "";
        d.extra.put("Protokoll", "Daly D2 (Modbus)");
        d.extra.put("Zustand", state == 1 ? "lädt" : state == 2 ? "entlädt" : state == 0 ? "Ruhe" : String.valueOf(state));
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        mode = 0;
        d.ok(l.now());
        if (!capAsked) {   // einmal die Nennkapazitaet holen
            capAsked = true;
            send(l, req(0xD2, 0x0080, 41));
        }
    }

    /** Variante 0x81: Positionen in Bytes (ohne Kopf) wie in der Firmware. */
    private void x81(byte[] a, byte[] b, Link l) {
        d.volt = be16(a, 112) / 10.0;
        d.amp = (be16(a, 114) - 30000) / 10.0;
        d.soc = be16(a, 116) / 10.0;
        int nt = Math.min(be16(a, 122), 8);
        double[] t = new double[nt];
        for (int i = 0; i < nt; i++) t[i] = be16(a, 96 + 2 * i) - 40;
        d.temps = t;
        d.cycles = be16(b, 22);
        long al = ((long) be16(b, 88) << 16) | be16(b, 90);
        d.alarm = al != 0 ? "Schutzbits " + String.format(java.util.Locale.ROOT, "0x%08X", al) : "";
        d.chgOn = be16(b, 34) != 0 ? 1 : 0;
        d.disOn = be16(b, 36) != 0 ? 1 : 0;
        d.extra.put("Protokoll", "Daly 0x81 (Modbus)");
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        if (mode != 1) l.log("Daly-Protokoll 0x81");
        mode = 1;
        m64 = null;
        d.ok(l.now());
    }
}
