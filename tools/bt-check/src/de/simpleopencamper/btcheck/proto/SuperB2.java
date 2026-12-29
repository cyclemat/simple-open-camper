package de.simpleopencamper.btcheck.proto;

/**
 * Super B Epsilon V2 (Hersteller-ID 0x50BE): Anfrage 21 54 00 -> 24-Byte-Rahmen per Notify (Typ = Byte 0, Big Endian).
 * Typ 0: [1] SoC, [18] Zyklen, [19] SoH, [20..23] Restzeit s (FFFFFFFF = keine); Typ 1/2: [6..9] mA (mit Vorzeichen),
 * [10..11] mV, [14..15] Temperatur 0,01 Grad. Ladezustand auch ueber 180F/2A19. Keine Pruefsumme.
 */
public class SuperB2 extends Proto {
    static final String SVC = "cf9ccdf7-eee9-43ce-87a5-82b54af5324e";
    static final String RXTX = "cf9ccdfa-eee9-43ce-87a5-82b54af5324e";
    static final String NSVC = "e0fef452-9d2b-4005-a1e3-69fe1102b436";   // am Akku ein Dienst, sonst ein Eintrag
    static final String NCH = "e0fef453-9d2b-4005-a1e3-69fe1102b436";
    static final byte[] REQ = {0x21, 0x54, 0x00};
    static final int POLL_MS = 10000;

    private long last;

    @Override
    public String id() {
        return "Super B";
    }

    @Override
    public String variant() {
        return "Epsilon V2: Dienst cf9ccdf7, Daten cf9ccdfa, Meldungen e0fef453";
    }

    @Override
    public int match(Link l) {
        if (!l.hasService(SVC) || l.props(SVC, RXTX) == 0) return 0;
        return l.mfrId() == 0x50BE || SuperB.hint(l) ? 2 : 1;
    }

    @Override
    public void start(Link l) {
        last = l.now();
        l.write(SVC, RXTX, REQ);
        if ((l.props("180F", "2A19") & Link.P_READ) != 0) l.read("180F", "2A19");
    }

    @Override
    public void poll(Link l) {
        // Firmware fragt alle 10 s; solange noch nichts kam, oefter
        if (d.valid && l.now() - last < POLL_MS) return;
        last = l.now();
        l.write(SVC, RXTX, REQ);
    }

    @Override
    public int timeoutMs() {
        return 4000;
    }

    @Override
    public void onData(String chr, byte[] b, Link l) {
        if (chr == null || b == null) return;
        if (chr.equalsIgnoreCase("2A19")) {
            if (b.length >= 1 && u8(b, 0) <= 100) d.soc = u8(b, 0);
            return;
        }
        if (!chr.equalsIgnoreCase(RXTX) && !chr.equalsIgnoreCase(NCH) && !chr.equalsIgnoreCase(NSVC)) return;
        if (b.length != 24) return;
        int typ = u8(b, 0);
        if (typ == 0x00) {
            if (u8(b, 1) <= 100) d.soc = u8(b, 1);
            d.cycles = u8(b, 18);
            if (u8(b, 19) <= 100) d.extra.put("Gesundheit (SoH)", u8(b, 19) + UtilB.SP + "%");
            long rt = be32(b, 20);
            if (rt != 0xFFFFFFFFL && rt > 0) d.extra.put("Restzeit", UtilB.dur(rt));
            else d.extra.remove("Restzeit");
        } else if (typ == 0x01 || typ == 0x02) {
            double a = (int) be32(b, 6) / 1000.0, v = be16(b, 10) / 1000.0;
            if (v < 1 || v > 100 || Math.abs(a) > 2000) return;   // keine Pruefsumme: nur Plausibles
            d.amp = a;
            d.volt = v;
            int t = be16s(b, 14);
            if (t > -4000 && t < 9000) d.temps = new double[] {t / 100.0};
        } else {
            return;
        }
        if (!Double.isNaN(d.volt)) d.ok(l.now());
    }
}
