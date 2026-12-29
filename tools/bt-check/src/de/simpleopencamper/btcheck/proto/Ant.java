package de.simpleopencamper.btcheck.proto;

/**
 * ANT-BMS. Statusanfrage 7E A1 01 00 00 BE CRC AA 55; Antwort 7E A1 11 ADR(2) LEN DATEN CRC(2, Modbus ueber
 * Byte 1..LEN+5, LE) AA 55. Felder liegen hinter den Zellen und Temperaturen. Nur lesen.
 */
public class Ant extends BaseA {
    public Ant(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
    }

    @Override
    public String id() {
        return "ANT";
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        String un = upName(l);
        return un.length() >= 8 && un.startsWith("ANT") && un.startsWith("BLE", 4) ? 2 : 1;
    }

    @Override
    public void start(Link l) {
        byte[] req = hex("7E A1 01 00 00 BE 00 00 AA 55");
        int c = crc16(req, 1, 5);
        req[6] = (byte) c;
        req[7] = (byte) (c >> 8);
        rxClear();
        send(l, req);
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !ntf.equals(chr)) return;
            rxAdd(data);
            int i = 0;
            while (i + 10 <= rxn) {
                if (u8(rx, i) != 0x7E || u8(rx, i + 1) != 0xA1 || u8(rx, i + 2) != 0x11) {
                    i++;
                    continue;
                }
                int len = u8(rx, i + 5) + 10;
                if (i + len > rxn) {
                    rxDrop(i);
                    return;
                }
                int c = crc16(rx, i + 1, len - 5);
                if (u8(rx, i + len - 2) != 0xAA || u8(rx, i + len - 1) != 0x55 || u8(rx, i + len - 4) != (c & 0xFF)
                    || u8(rx, i + len - 3) != (c >> 8)) {
                    i++;
                    continue;
                }
                byte[] q = rxCopy(i, len);
                rxDrop(i + len);
                i = 0;
                status(q, l);
            }
            if (rxn > 600) rxClear();
        } catch (RuntimeException e) {
            rxClear();
        }
    }

    private void status(byte[] q, Link l) {
        if (q.length < 90) return;
        int cells = Math.min(u8(q, 9), 32), tc = Math.min(u8(q, 8), 6);
        int sh = (tc + cells) * 2;
        if (62 + sh > q.length) return;
        d.volt = le16(q, 38 + sh) / 100.0;
        d.amp = le16s(q, 40 + sh) / 10.0;
        d.soc = le16(q, 42 + sh);
        int cm = u8(q, 46 + sh), dm = u8(q, 47 + sh);   // Zustand Lade-/Entlade-MOSFET, 1 = an
        d.chgOn = cm == 0x1 ? 1 : 0;
        d.disOn = dm == 0x1 ? 1 : 0;
        // wie die Firmware: nur Zustaende melden, die kein gewoehnliches An/Aus sind
        int dn = dm & 0xF, cn = cm & 0xF;
        boolean da = dm != 0x1 && dm != 0x4 && dm != 0xF && dn != 0;
        boolean ca = cn != 0x1 && cn != 0x4 && cn != 0xB && cn != 0xF && cn != 0;
        String al = "";
        if (ca) al = "Lade-MOSFET Zustand " + cn;
        if (da) al += (al.isEmpty() ? "" : ", ") + "Entlade-MOSFET Zustand " + dn;
        d.alarm = al;
        d.fullAh = le32(q, 50 + sh) / 1000000.0;
        double[] c = new double[cells];
        int n = 0;
        for (int k = 0; k < cells; k++) {
            int mv = le16(q, 34 + 2 * k);
            if (mv != 0) c[n++] = mv / 1000.0;
        }
        d.cells = java.util.Arrays.copyOf(c, n);
        double[] t = new double[tc];
        for (int k = 0; k < tc; k++) t[k] = le16s(q, 34 + cells * 2 + 2 * k);
        d.temps = t;
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        d.ok(l.now());
    }
}
