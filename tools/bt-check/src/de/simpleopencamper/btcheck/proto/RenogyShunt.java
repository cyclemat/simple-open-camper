package de.simpleopencamper.btcheck.proto;

/**
 * Renogy Smart Shunt 300 (RTMSHUNT…): schickt seine Werte von selbst auf C411, geschrieben wird nichts. Rahmen ab
 * 42 57 01 19 (ohne Pruefsumme, darum Plausibilitaetsgrenzen): Strom s24 @21 mA, Spannung u24 @25 mV,
 * Starterbatterie u16 @30 mV, SoC u16 @34 x0,1 %, Temperatur u16 @66 x0,1 Grad.
 */
public class RenogyShunt extends Proto {
    /** Dienste, in denen C411 liegen kann (die Firmware sucht in allen; Link kann das nicht). */
    static final String[] SVCS = {"C011", "FFF0", "FFD0", "C411"};

    private final byte[] rx = new byte[400];
    private int n;

    @Override
    public String id() {
        return "Renogy Smart Shunt";
    }

    @Override
    public String variant() {
        return "Notify C411 (sendet von selbst)";
    }

    @Override
    public int match(Link l) {
        if (Renogy.detect(UtilB.up(l.name()), l.mfrId()) == Renogy.K_SHUNT) return 2;
        for (String s : SVCS) if (l.props(s, "C411") != 0) return 1;
        return 0;
    }

    @Override
    public boolean passive() {
        return true;
    }

    @Override
    public int timeoutMs() {
        return 5000;
    }

    @Override
    public void start(Link l) {
        n = 0;
    }

    @Override
    public void poll(Link l) {
    }

    private long u(int x, int cnt) {
        long r = 0;
        for (int i = 0; i < cnt; i++) r = r << 8 | u8(rx, x + i);
        return r;
    }

    @Override
    public void onData(String chr, byte[] b, Link l) {
        if (chr == null || b == null || !chr.equalsIgnoreCase("C411") || b.length > 200) return;
        if (n + b.length > rx.length) {   // wie die Firmware: vorn 200 Byte wegwerfen
            System.arraycopy(rx, 200, rx, 0, n - 200);
            n -= 200;
        }
        System.arraycopy(b, 0, rx, n, b.length);
        n += b.length;
        int at = -1;
        for (int i = 0; i + 4 <= n && at < 0; i++)
            if (u8(rx, i) == 0x42 && u8(rx, i + 1) == 0x57 && u8(rx, i + 2) == 0x01 && u8(rx, i + 3) == 0x19) at = i;
        if (at < 0 || n < at + 68) return;
        if (at > 0) {
            System.arraycopy(rx, at, rx, 0, n - at);
            n -= at;
        }
        int ma = (int) (u(21, 3) << 8) >> 8;   // 24 Bit mit Vorzeichen
        double sv = u(25, 3) / 1000.0, sa = ma / 1000.0;
        if (sv >= 6 && sv <= 80 && Math.abs(sa) <= 500 && Math.abs(sv * sa) <= 10000) {
            d.volt = sv;
            d.amp = sa;
            d.extra.put("Starterbatterie", UtilB.f(u(30, 2) / 1000.0, 2) + UtilB.SP + "V");
            double s = u(34, 2) / 10.0;
            if (s <= 100) d.soc = s;
            double t = u(66, 2) / 10.0;
            if (t >= -40 && t <= 100) d.temps = new double[] {t};
            d.ok(l.now());
        }
        n = 0;   // Rahmen verbraucht, auf den naechsten warten
    }
}
