package de.simpleopencamper.btcheck.proto;

/**
 * Vatrer: Nordic UART (Notify 6e400003, Schreiben 6e400002), Modbus an Geraet 0x02. 0x00 x20 = Werte, 0x34 x18 =
 * Temperaturen/Schalter/Alarme, 0x15 x31 = Zellen. Nur lesen.
 */
public class Vatrer extends SeqB {
    static final String SVC = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
    static final String RX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e";
    static final String TX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";
    private static final int[] REG = {0x0000, 0x0034, 0x0015}, CNT = {0x14, 0x12, 0x1F};

    @Override
    public String id() {
        return "Vatrer";
    }

    @Override
    public String variant() {
        return "Nordic UART: Notify 6e400003, Schreiben 6e400002";
    }

    /** Name: 15 Zeichen nach dem Muster [2-9]???[0-3]?512??00?? (Pruefung wie die Firmware). */
    static boolean nameOk(String un) {
        return un.length() == 15 && un.charAt(0) >= '2' && un.charAt(0) <= '9' && un.charAt(4) >= '0' && un.charAt(4) <= '3'
            && un.startsWith("512", 6) && un.startsWith("00", 11);
    }

    @Override
    public int match(Link l) {
        if (l.props(SVC, RX) == 0 || l.props(SVC, TX) == 0) return 0;
        return nameOk(UtilB.up(l.name())) ? 2 : 1;
    }

    @Override
    protected void reset(Link l) {
        waitMs = 2500;
    }

    @Override
    protected boolean isRx(String chr) {
        return chr.equalsIgnoreCase(RX);
    }

    @Override
    protected int steps() {
        return 3;
    }

    @Override
    protected boolean send(int s, Link l) {
        l.write(SVC, TX, mbReq(0x02, REG[s], CNT[s]));
        return true;
    }

    @Override
    protected int onTimeout(int s, Link l) {
        return s == 0 ? ABORT : NEXT;
    }

    @Override
    protected int parse(int s, Link l) {
        byte[] p = mbFind(0x02, CNT[s] * 2);
        if (p == null) {
            if (!mbError(0x02)) return MORE;
            return s == 0 ? ABORT : NEXT;
        }
        if (s == 0) {
            d.volt = be16(p, 0) / 100.0;
            d.amp = (int) be32(p, 2) / 100.0;
            d.soc = be16(p, 6);
            d.cycles = be16(p, 12);
            d.ok(l.now());
        } else if (s == 1) {
            // Firmware nimmt nur den ersten Fuehler; hier alle gemeldeten (bis 6, ganze Grad)
            int tc = Math.min(be16(p, 0), 6);
            double[] t = new double[tc];
            for (int k = 0; k < tc; k++) t[k] = be16s(p, 2 + 2 * k);
            d.temps = t;
            int al = 0;
            for (int i = 14; i < 29; i++) al |= u8(p, i);
            d.alarm = al == 0 ? "" : "Schutz-/Warnmeldung (roh " + UtilB.hex(p, 14, 15) + ")";
            d.chgOn = (u8(p, 29) & 0x10) != 0 ? 1 : 0;
            d.disOn = (u8(p, 29) & 0x20) != 0 ? 1 : 0;
        } else {
            int nc = Math.min(be16(p, 0), 31), n = 0;
            double[] c = new double[nc];
            for (int k = 0; k < nc && 3 + 2 * k < p.length; k++)
                if (be16(p, 2 + 2 * k) != 0) c[n++] = be16(p, 2 + 2 * k) / 1000.0;
            d.cells = java.util.Arrays.copyOf(c, n);
        }
        return NEXT;
    }
}
