package de.simpleopencamper.btcheck.proto;

/**
 * Renogy Smart Shunt 500 (RNGSHUNT500…, Modbus an 0xFF, BETA): 0x0201 x8 Modell, 0x1000 x23 (sonst x6): Spannung
 * 0,01 V, 0x1001/02 Strom s32 0,01 A (+ laden), 0x1005 Temperatur s16 0,1 Grad, 0x1016 Zyklen; 0x2019 Kapazitaet
 * 0,1 Ah, 0x201A SoC 0,1 %. Nur lesen.
 */
public class RenogyShunt500 extends SeqB {
    private boolean full, got;
    private String model = "";

    @Override
    public String id() {
        return "Renogy Smart Shunt 500";
    }

    @Override
    public String variant() {
        return "Modbus 0xFF: Notify FFF0/FFF1, Schreiben FFD0/FFD1";
    }

    @Override
    public int match(Link l) {
        if (!Renogy.layout(l)) return 0;
        return Renogy.detect(UtilB.up(l.name()), l.mfrId()) == Renogy.K_SHUNT500 ? 2 : 1;
    }

    @Override
    protected void reset(Link l) {
        model = "";
        full = got = false;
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

    private static final int[] REG = {0x0201, 0x1000, 0x1000, 0x2019}, CNT = {8, 0x17, 6, 2};

    @Override
    protected boolean send(int s, Link l) {
        if (s == 0 && (!first || !model.isEmpty())) return false;
        if (s == 1) full = got = false;
        if (s == 2 && full) return false;   // kurzer Block nur, wenn der lange ausblieb
        if (s == 3 && !got) return false;
        l.write("FFD0", "FFD1", mbReq(0xFF, REG[s], CNT[s]));
        return true;
    }

    @Override
    protected int parse(int s, Link l) {
        byte[] p = mbFind(0, CNT[s] * 2);
        if (p == null) return mbError(0) ? NEXT : MORE;
        switch (s) {
            case 0: {
                String t = UtilB.text(p, 0, 16);
                if (!t.isEmpty()) {
                    model = t;
                    d.extra.put("Modell", "Renogy " + t);
                }
                break;
            }
            case 1:
            case 2:
                got = true;
                full = s == 1;
                d.volt = be16(p, 0) / 100.0;
                d.amp = (int) be32(p, 2) / 100.0;
                if (be16(p, 10) != 0xFFFF) d.temps = new double[] {be16s(p, 10) / 10.0};
                if (full) d.cycles = be16(p, 0x16 * 2);
                d.ok(l.now());
                break;
            default:
                if (be16(p, 0) > 0) d.fullAh = be16(p, 0) / 10.0;
                if (be16(p, 2) <= 1000) d.soc = be16(p, 2) / 10.0;
        }
        return NEXT;
    }
}
