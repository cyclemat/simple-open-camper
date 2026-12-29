package de.simpleopencamper.btcheck.proto;

/**
 * LiTime / Redodo / PowerQueen. Anfrage 00 00 04 01 13 55 AA 17, Antwort mindestens 104 Byte (Little Endian).
 * Die Firmware kennt hier keine Pruefsumme (nur die Laenge) – darum zusaetzlich eine Plausibilitaetspruefung.
 */
public class LiTime extends BaseA {
    private static final byte[] REQ = hex("00 00 04 01 13 55 AA 17");
    private boolean waiting;

    public LiTime(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
    }

    @Override
    public String id() {
        return "LiTime";
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        String un = upName(l);
        boolean nm = un.length() >= 4 && (un.charAt(0) == 'L' || un.charAt(0) == 'R' || un.charAt(0) == 'P')
            && un.charAt(1) == '-' && Character.isDigit(un.charAt(2)) && Character.isDigit(un.charAt(3));
        return l.mfrId() == 0x585A || nm ? 2 : 1;
    }

    @Override
    public void start(Link l) {
        rxClear();
        waiting = true;
        send(l, REQ);
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !ntf.equals(chr) || !waiting) return;
            rxAdd(data);
            if (rxn < 104) return;
            byte[] q = rxCopy(0, rxn);
            rxClear();
            waiting = false;
            double v = le32(q, 8) / 1000.0, a = (int) le32(q, 48) / 1000.0;
            int soc = le16(q, 90);
            if (!(v > 5 && v < 70) || soc > 100 || Math.abs(a) > 2000) {
                l.log("LiTime: Antwort unplausibel (" + q.length + " Byte)");
                return;
            }
            d.volt = v;
            d.amp = a;
            d.temps = new double[] {le16s(q, 52)};
            d.remAh = le16(q, 62) / 100.0;
            d.fullAh = le16(q, 64) / 100.0;
            long prot = le32(q, 76);
            int st = le16(q, 88);
            d.soc = soc;
            d.cycles = (int) le32(q, 96);
            d.chgOn = st != 4 ? 1 : 0;
            d.disOn = !(le32(q, 68) == 0x80 || prot == 0x20 || prot == 0x80) ? 1 : 0;
            d.alarm = prot != 0 ? "Schutzbits " + String.format(java.util.Locale.ROOT, "0x%08X", prot) : "";
            // Zellspannungen ab Byte 16 (je u16 mV): nicht aus der Firmware, nur plausible Werte uebernehmen
            double[] c = new double[16];
            int n = 0;
            for (int k = 0; k < 16; k++) {
                int mv = le16(q, 16 + 2 * k);
                if (mv > 1000 && mv < 5000) c[n++] = mv / 1000.0;
            }
            d.cells = java.util.Arrays.copyOf(c, n);
            d.extra.put("Zustand", String.format(java.util.Locale.ROOT, "0x%04X", st));
            d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
            d.ok(l.now());
        } catch (RuntimeException e) {
            rxClear();
        }
    }
}
