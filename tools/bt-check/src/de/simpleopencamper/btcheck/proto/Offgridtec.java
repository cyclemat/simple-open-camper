package de.simpleopencamper.btcheck.proto;

import java.util.ArrayList;
import java.util.List;

/**
 * Offgridtec / Topband / Wattstunde (BETA): Dienst FFE0, Notify FFE4. Nur zuhoeren – der Akku sendet von selbst.
 * Rahmen 121 Zeichen = Startzeichen (kein Hex-Zeichen) · 108 Hex-Zeichen (54 Byte) · 4 Hex-Zeichen Pruefsumme
 * (Summe der 54 Bytes, 16 Bit) · 7 Zeichen ungenutzt · Endzeichen (nicht geprueft).
 */
public class Offgridtec extends Proto {
    private final StringBuilder rx = new StringBuilder();

    @Override
    public String id() {
        return "Offgridtec / Topband / Wattstunde";
    }

    @Override
    public String variant() {
        return "Dienst FFE0, Notify FFE4, nur zuhören";
    }

    @Override
    public int match(Link l) {
        if ((l.props("FFE0", "FFE4") & (Link.P_NOTIFY | Link.P_INDICATE)) == 0) return 0;
        // Firmware-Suche: Herstellerdaten mit ID 0x0000/0xFFFF, keine Dienstdaten, Dienst FFE0 beworben
        int mid = l.mfrId();
        byte[] adv = l.adv();
        if ((mid == 0x0000 || mid == 0xFFFF) && !ProtosC.advHasServiceData(adv) && ProtosC.advHasUuid16(adv, 0xFFE0)) return 2;
        return 1;
    }

    @Override
    public boolean passive() {
        return true;
    }

    @Override
    public int timeoutMs() {
        return 8000;   // wie die Firmware: bis 8 s auf einen Rahmen warten
    }

    @Override
    public void start(Link l) {
        rx.setLength(0);
    }

    @Override
    public void poll(Link l) {
        // nichts senden
    }

    static int hexv(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (!"FFE4".equals(chr) || data == null) return;
        for (byte b : data) rx.append((char) (b & 0xFF));
        for (int guard = 0; guard < 8; guard++) {
            int[] end = new int[1];
            byte[] p = frame(end);
            if (p == null) break;
            rx.delete(0, end[0]);
            apply(p, l);
        }
        if (rx.length() > 400) rx.delete(0, rx.length() - 130);   // Puffer nicht volllaufen lassen
    }

    /** Ersten Rahmen mit gueltiger Pruefsumme suchen; end[0] = Position hinter der Pruefsumme. */
    private byte[] frame(int[] end) {
        for (int a = 0; a + 113 <= rx.length(); a++) {
            if (hexv(rx.charAt(a)) >= 0) continue;   // Start = jedes Zeichen, das kein Hex-Zeichen ist
            byte[] p = new byte[54];
            int sum = 0;
            boolean good = true;
            for (int k = 0; k < 54 && good; k++) {
                int h = hexv(rx.charAt(a + 1 + 2 * k)), lo = hexv(rx.charAt(a + 2 + 2 * k));
                if (h < 0 || lo < 0) good = false;
                else {
                    p[k] = (byte) (h << 4 | lo);
                    sum += h << 4 | lo;
                }
            }
            if (!good) continue;
            int cs = 0;
            for (int k = 0; k < 4 && good; k++) {
                int x = hexv(rx.charAt(a + 109 + k));
                if (x < 0) good = false;
                else cs = cs << 4 | x;
            }
            if (!good || (sum & 0xFFFF) != cs) continue;
            end[0] = a + 113;
            return p;
        }
        return null;
    }

    /** Nutzdaten Little-Endian: 0 mV · 4 mA (+ laden) · 8 mAh · 12 Zyklen · 14 SoC · 16 Temp. 0,1 K · 18 Schutz · 20 AFE · 22 Zellen. */
    private void apply(byte[] q, Link l) {
        double v = le32(q, 0) / 1000.0;
        double a = (int) le32(q, 4) / 1000.0;
        long mah = le32(q, 8);
        int soc = le16(q, 14);
        if (!(v > 5 && v < 70 && soc <= 100)) return;
        d.volt = v;
        d.amp = a;
        d.soc = soc;
        // ob Rest- oder Nennkapazitaet ist unklar – die Firmware zeigt den Wert als Kapazitaet
        if (mah > 0 && mah < 2000000L) d.fullAh = mah / 1000.0;
        d.cycles = le16(q, 12);
        int tk = le16(q, 16);
        d.temps = tk > 2000 && tk < 4000 ? new double[] {(tk - 2731) / 10.0} : new double[0];
        List<Double> c = new ArrayList<>();
        for (int k = 0; k < 16; k++) {
            int mv = le16(q, 22 + 2 * k);
            if (mv > 0) c.add(mv / 1000.0);
        }
        d.cells = new double[c.size()];
        for (int k = 0; k < c.size(); k++) d.cells[k] = c.get(k);
        // Schutzbits: die Bitreihenfolge von HTC HTD LTC LTD OCD OCC LV HV ist nicht belegt -> als Zahl zeigen
        int prot = u8(q, 18);
        String al = prot != 0 ? String.format("Schutzbits 0x%02X", prot) : "";
        if ((u8(q, 20) & 0x20) != 0) al += (al.isEmpty() ? "" : ", ") + "Kurzschluss";
        d.alarm = al;
        d.ok(l.now());
    }
}
