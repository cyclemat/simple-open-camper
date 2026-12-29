package de.simpleopencamper.btcheck.proto;

/**
 * JK-BMS (JK02). Anfragen AA 55 90 EB CMD … SUM (20 Byte): 0x97 Geraeteinfo, 0x96 Zelldaten. Antworten 300 Byte
 * 55 AA EB 90 TYP …, Byte 299 = Summe der Bytes 0..298. TYP 2 = Zelldaten, 3 = Geraeteinfo. Nur lesen.
 */
public class Jk extends BaseA {
    private int sw;          // Firmware-Hauptversion, -1 unbekannt (ab 11 = Aufbau 32S)
    private long lastCell;   // Zeitpunkt des letzten Zelldaten-Rahmens

    public Jk(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
    }

    @Override
    public String id() {
        return "JK-BMS";
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        String un = upName(l);
        int mid = l.mfrId();
        return un.startsWith("JK") || mid == 0x0B65 || mid == 0x4B4A || wcHint(l, un) == 3 ? 2 : 1;
    }

    private static byte[] req(int cmd) {
        byte[] f = new byte[20];
        f[0] = (byte) 0xAA;
        f[1] = 0x55;
        f[2] = (byte) 0x90;
        f[3] = (byte) 0xEB;
        f[4] = (byte) cmd;
        int sum = 0;
        for (int i = 0; i < 19; i++) sum += f[i] & 0xFF;
        f[19] = (byte) sum;
        return f;
    }

    @Override
    public void start(Link l) {
        sw = -1;
        lastCell = -1;
        rxClear();
        send(l, req(0x97));
        send(l, req(0x96));
    }

    @Override
    public void poll(Link l) {
        // Nach 0x96 schickt das BMS die Zelldaten von selbst weiter; nur neu anfordern, wenn nichts mehr kommt
        if (lastCell >= 0 && l.now() - lastCell < 5000) return;
        if (sw < 0) send(l, req(0x97));
        send(l, req(0x96));
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !ntf.equals(chr)) return;
            rxAdd(data);
            int i = 0;
            while (i + 4 <= rxn) {
                if (u8(rx, i) != 0x55 || u8(rx, i + 1) != 0xAA || u8(rx, i + 2) != 0xEB || u8(rx, i + 3) != 0x90) {
                    i++;
                    continue;
                }
                if (i + 300 > rxn) {
                    rxDrop(i);
                    return;
                }
                int sum = 0;
                for (int k = 0; k < 299; k++) sum += u8(rx, i + k);
                if ((sum & 0xFF) != u8(rx, i + 299)) {
                    i++;
                    continue;
                }
                byte[] q = rxCopy(i, 300);
                rxDrop(i + 300);
                i = 0;
                if (u8(q, 4) == 0x03) info(q, l);
                else if (u8(q, 4) == 0x02) cellData(q, l);
            }
            if (rxn > 3) rxDrop(rxn - 3);
        } catch (RuntimeException e) {
            rxClear();
        }
    }

    /** Geraeteinfo: Firmware-Version als Text ab Byte 30 ("11.XW" …). */
    private void info(byte[] q, Link l) {
        StringBuilder s = new StringBuilder();
        for (int k = 30; k < 38; k++) {
            int c = u8(q, k);
            if (c == 0) break;
            if (c >= 0x20 && c < 0x7F) s.append((char) c);
        }
        String fw = s.toString().trim();
        int v = 0, n = 0;
        while (n < fw.length() && Character.isDigit(fw.charAt(n))) v = v * 10 + (fw.charAt(n++) - '0');
        int nsw = n > 0 ? v : 0;
        if (nsw != sw) l.log("JK: Firmware " + fw + ", Aufbau " + (nsw >= 11 ? "32S" : "24S"));
        sw = nsw;
        if (fw.length() > 0) d.extra.put("Firmware", fw);
    }

    private void cellData(byte[] q, Link l) {
        // 24S-/32S-Aufbau: nach Firmware (ab 11 = 32S); ohne Info an Byte 287 erkennen
        int o = sw >= 0 ? (sw >= 11 ? 32 : 0) : (u8(q, 287) > 0 ? 32 : 0);
        d.volt = le16(q, 118 + o) / 1000.0;
        d.amp = (int) le32(q, 126 + o) / 1000.0;
        d.temps = new double[] {le16s(q, 130 + o) / 10.0, le16s(q, 132 + o) / 10.0};
        d.soc = u8(q, 141 + o);
        d.remAh = le32(q, 142 + o) / 1000.0;   // nicht aus der Firmware (bekannter JK02-Aufbau)
        d.fullAh = le32(q, 146 + o) / 1000.0;
        d.cycles = (int) le32(q, 150 + o);
        d.chgOn = u8(q, 166 + o) != 0 ? 1 : 0;
        d.disOn = u8(q, 167 + o) != 0 ? 1 : 0;
        long al = o != 0 ? (le32(q, 166) >>> 16) : (le32(q, 134) & 0xFFFF);
        d.alarm = al != 0 ? "Schutzbits " + hex4(al) : "";
        int nc = Long.bitCount(le32(q, 54 + o / 2));
        double[] c = new double[32];
        int n = 0;
        for (int k = 0; k < nc && k < 32; k++) {
            int mv = le16(q, 6 + 2 * k);
            if (mv != 0) c[n++] = mv / 1000.0;
        }
        d.cells = java.util.Arrays.copyOf(c, n);
        d.extra.put("Aufbau", o != 0 ? "32S" : "24S");
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        lastCell = l.now();
        d.ok(l.now());
    }
}
