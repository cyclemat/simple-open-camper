package de.simpleopencamper.btcheck.proto;

/**
 * Renogy-Akku (Modbus): Antworten FFF0/FFF1, Anfragen FFD0/FFD1. Alt (am BT-1/BT-2) an Adresse 0x30, "Pro" an 0xFF –
 * bleibt die Antwort aus, die andere Adresse probieren. 0x13B2 x7 = Strom/Spannung/Ladung/Kapazitaet/Zyklen,
 * 0x1402 x8 = Modell, 0x1388 x34 = Zellen/Temperaturen, 0x13EC x8 = Alarme und Schalter. Nur lesen.
 */
public class Renogy extends SeqB {
    // Geraetearten wie renogy_detect der Firmware
    static final int K_NONE = 0, K_BAT = 1, K_PRO = 2, K_BT = 3, K_SHUNT = 4, K_SHUNT500 = 5, K_OTHER = 6;
    /** Modelle mit Strom in 0,1 A (Renogy-App 1.10.86), uebrige RBT/DBT in 0,01 A. */
    static final String[] AMP10 = {"RBT12100LFP-BT", "RBT12200LFP-BT", "RBT12104LFP-SSL", "RBT-L12100", "RBT-L12200",
        "RBT-L12314", "RBT12200LFP-B", "RBT48105LFP-GC", "RBT-L12150U-B1"};

    private final boolean pro;
    private int dev;
    private boolean got;
    private int fails, swaps;
    private String model = "";
    private int rawA;

    public Renogy(boolean pro) {
        this.pro = pro;
    }

    @Override
    public String id() {
        return pro ? "Renogy Pro" : "Renogy";
    }

    @Override
    public String variant() {
        return "Akku, Adresse " + (pro ? "0xFF" : "0x30") + ": Notify FFF0/FFF1, Schreiben FFD0/FFD1";
    }

    /** Name bzw. Hersteller-ID -> Geraeteart (Reihenfolge wie die Firmware). */
    static int detect(String un, int mid) {
        if (UtilB.startsAny(un, "RNGRBC2150DS", "RNGRBC2160DS")) return K_OTHER;   // DC-DC-Lader
        if (UtilB.startsAny(un, "RNGRCC", "RNGRCB", "RNGP2830", "RNGREGO23MPPT", "RNGCCM30REGO")) return K_BT;
        if (UtilB.startsAny(un, "RNGUSBATC150", "RNGBGBATT", "RNGBGBATB", "RNGRBP", "RNGPRO12BAT", "RNGPRO125BAT",
            "RNGPR0125BAT", "RNGTM", "RNGSSL121BAT")) return K_PRO;
        if (UtilB.startsAny(un, "BTRIL23", "BTRI213", "BTRIC", "BTRIV", "RNGRIU", "RNGRIH", "RNG13ECH1S", "RNG12ECH1S",
            "RNGINV4835", "RNG13PCH1S", "RNG12PCH1S")) return K_OTHER;   // Wechselrichter
        if (un.startsWith("RNGRPS")) return K_OTHER;   // Powerstation
        if (un.startsWith("RNGSHUNT500")) return K_SHUNT500;
        if (un.startsWith("RTMSHUNT")) return K_SHUNT;
        if (un.startsWith("RNGPRO")) return K_PRO;
        if (un.startsWith("RNGC") || mid == 0xE14C) return K_PRO;
        if (un.startsWith("BT-TH-")) return un.indexOf("BATT", 6) >= 0 ? K_BAT : K_BT;
        return K_NONE;
    }

    static boolean layout(Link l) {
        return l.props("FFF0", "FFF1") != 0 && l.props("FFD0", "FFD1") != 0;
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        return detect(UtilB.up(l.name()), l.mfrId()) == (pro ? K_PRO : K_BAT) ? 2 : 1;
    }

    @Override
    protected void reset(Link l) {
        dev = pro ? 0xFF : 0x30;
        got = false;
        fails = swaps = 0;
        model = "";
        waitMs = 2500;
    }

    @Override
    protected boolean isRx(String chr) {
        return chr.equalsIgnoreCase("FFF1");
    }

    @Override
    protected int steps() {
        return 4;
    }

    private static final int[] REG = {0x13B2, 0x1402, 0x1388, 0x13EC}, CNT = {7, 8, 0x22, 8};

    @Override
    protected boolean send(int s, Link l) {
        if (s == 1 && (!first || !model.isEmpty())) return false;   // Modell nur beim ersten Durchlauf
        l.write("FFD0", "FFD1", mbReq(dev, REG[s], CNT[s]));
        return true;
    }

    @Override
    protected int onTimeout(int s, Link l) {
        if (s != 0) return NEXT;
        if (!got && ++fails >= 2) {   // wie die Firmware: zwei Versuche, dann die andere Adresse
            fails = 0;
            dev = dev == 0x30 ? 0xFF : 0x30;
            if (swaps++ < 2) l.log("Renogy: keine Antwort, probiere Adresse " + String.format("0x%02X", dev));
        }
        return ABORT;
    }

    private void amp() {
        boolean amp10 = pro;   // ohne bekanntes Modell: "Pro" 0,1 A, sonst 0,01 A
        String u = UtilB.up(model);
        if (u.startsWith("RBT") || u.startsWith("DBT")) {
            amp10 = false;
            for (String p : AMP10) if (u.equals(p)) amp10 = true;
        }
        d.amp = (short) rawA / (amp10 ? 10.0 : 100.0);
    }

    @Override
    protected int parse(int s, Link l) {
        int addr = dev == 0xFF ? 0 : dev;   // Rundruf: das Geraet antwortet mit seiner eigenen Adresse
        byte[] p = mbFind(addr, CNT[s] * 2);
        if (p == null) {
            if (!mbError(addr)) return MORE;
            return s == 0 ? ABORT : NEXT;   // Register unbekannt
        }
        switch (s) {
            case 0: {
                got = true;
                rawA = be16(p, 0);
                amp();
                d.volt = be16(p, 2) / 10.0;
                double ah = be32(p, 4) / 1000.0, full = be32(p, 8) / 1000.0;
                d.remAh = ah;
                d.fullAh = full;
                d.cycles = be16(p, 12);
                if (full > 0) {
                    d.soc = ah / full * 100.0;
                    d.extra.put("Adresse", String.format("0x%02X", dev));
                    d.ok(l.now());
                }
                break;
            }
            case 1: {
                String t = UtilB.text(p, 0, 16);
                if (!t.isEmpty()) {
                    model = t;
                    d.extra.put("Modell", "Renogy " + t);
                    amp();
                }
                break;
            }
            case 2: {
                int nc = Math.min(be16(p, 0), 16), n = 0;
                double[] c = new double[nc];
                for (int k = 0; k < nc; k++) if (be16(p, 2 + 2 * k) != 0) c[n++] = be16(p, 2 + 2 * k) / 10.0;
                d.cells = java.util.Arrays.copyOf(c, n);
                // Firmware nimmt nur den ersten Fuehler; hier alle gemeldeten (gleicher Registerblock)
                int nt = Math.min(be16(p, 34), 16);
                double[] t = new double[nt];
                for (int k = 0; k < nt; k++) t[k] = be16s(p, 36 + 2 * k) / 10.0;
                d.temps = t;
                break;
            }
            default: {
                int st = u8(p, 13), al = 0;
                d.chgOn = (st & 0x02) != 0 ? 1 : 0;
                d.disOn = (st & 0x04) != 0 ? 1 : 0;
                for (int i = 0; i < 13; i++) al |= u8(p, i);
                al |= st & ~0x0E & 0xFF;
                d.alarm = al == 0 ? "" : "Schutz-/Warnmeldung (roh " + UtilB.hex(p, 0, 14) + ")";
            }
        }
        return NEXT;
    }
}
