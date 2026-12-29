package de.simpleopencamper.btcheck.proto;

import java.util.Locale;

/**
 * WattCycle "WATT" (BETA): Dienst FFF0, Antworten FFF1 (Notify), Anfragen FFF2; vorher "HiLink" an FFFA.
 * Anfrage HEAD(7E/1E) FLAG 01 03 REG(2) 00 00 [INFO] CRC(2) 0D; Antwort HEAD VERSION ADDR FUNC REG(2) LEN(2) DATEN
 * CRC(2) 0D, alles Big-Endian, CRC-16/Modbus (Byte-Reihenfolge je nach Geraet – beides annehmen). Nur lesen.
 * Kopf und CRC-Reihenfolge werden beim ersten Mal durchprobiert (Register 30, dann 140); weiter geht es bei
 * ausbleibender Antwort erst mit dem naechsten poll().
 */
public class WattCycle extends Proto {
    private static final int IDLE = 0, P30 = 1, P140 = 2, R140 = 3, R140ALT = 4, R141 = 5, R146 = 6;
    private static final byte[] INFO = {0x00, 0x05, 0x01, 0x00, 0x20, 0x00, 0x20};

    private int mode = -1;      // Bit 0: Kopf 1E statt 7E, Bit 1: CRC Low-Byte zuerst
    private int nf = -1;        // 1 = neues Framing (FLAG 01 + INFO-Block)
    private boolean info;       // Register 146 schon gelesen
    private int phase = IDLE, m2;
    private int reg = 140, ver;
    private boolean waiting;
    private long tSent;
    private int timeout;
    private byte[] rx = new byte[0];

    @Override
    public String id() {
        return "WattCycle";
    }

    @Override
    public String variant() {
        return "Dienst FFF0, Notify FFF1, Schreiben FFF2, „HiLink“ an FFFA";
    }

    @Override
    public int timeoutMs() {
        return 9000;   // bis zu vier Schreibarten probieren (je poll() eine)
    }

    /** Wie wc_detect der Firmware: 1 = WattCycle, 0 = unbekannt, -1 = anderes BMS (JBD/JK/PACE) derselben App. */
    static int detect(String un, byte[] md, boolean ff00) {
        boolean wt = un.startsWith("WT") && !un.startsWith("WT-");   // "WT-…" = Alpicool-Kuehlbox
        boolean xdzn = un.startsWith("XDZN");
        if (md.length == 14 && (md[6] & 0xFF) == 0x57 && (md[7] & 0xFF) == 0x54) return 1;
        if (md.length == 14 && (md[6] & 0xFF) == 0x20 && md[7] == 0 && (wt || un.startsWith("DH"))) return -1;
        if (md.length >= 4 && (md[0] & 0xFF) == 0x54 && (md[1] & 0xFF) == 0x57) {
            int h = (md[2] != 0 ? md[2] : md[3]) & 0x0F;
            if (h == 1) return 1;
            if (h == 2 || h == 3 || h == 4) return -1;
            return wt || xdzn ? 1 : 0;
        }
        if (xdzn) return 1;
        if (wt && !ff00) return 1;   // mit Dienst FF00 = JBD-BMS
        return 0;
    }

    @Override
    public int match(Link l) {
        if ((l.props("FFF0", "FFF1") & (Link.P_NOTIFY | Link.P_INDICATE)) == 0) return 0;
        if ((l.props("FFF0", "FFF2") & (Link.P_WRITE | Link.P_WRITE_NR)) == 0) return 0;
        byte[] md = new byte[0];
        if (l.mfrId() >= 0) {   // Herstellerdaten wie in der Firmware samt der zwei ID-Bytes
            byte[] m = l.mfrData();
            md = new byte[2 + m.length];
            md[0] = (byte) l.mfrId();
            md[1] = (byte) (l.mfrId() >> 8);
            System.arraycopy(m, 0, md, 2, m.length);
        }
        return detect(l.name().toUpperCase(Locale.ROOT), md, l.hasService("FF00")) == 1 ? 2 : 1;
    }

    @Override
    public void start(Link l) {
        mode = -1;
        nf = -1;
        info = false;
        waiting = false;
        // Freischalten wie die App: "HiLink" an FFFA (die App sucht FFFA in allen Diensten; hier die ueblichen)
        boolean sent = false;
        for (String svc : new String[] {"FFF0", "FFE0", "FF00", "FFA0", "FFB0", "FFC0", "FFD0"}) {
            int p = l.props(svc, "FFFA");
            if ((p & (Link.P_WRITE | Link.P_WRITE_NR)) == 0) continue;
            byte[] hi = ProtosC.ascii("HiLink");
            if ((p & Link.P_WRITE) != 0) l.writeResp(svc, "FFFA", hi);
            else l.write(svc, "FFFA", hi);
            sent = true;
            break;
        }
        if (!sent) l.log("WattCycle: FFFA fehlt – ohne Freischalten weiter");
        cycle(l);
    }

    @Override
    public void poll(Link l) {
        if (phase == IDLE) {
            cycle(l);
            return;
        }
        if (!waiting || l.now() - tSent < timeout) return;
        switch (phase) {   // keine Antwort
            case P30:
                if (++m2 < 4) send(l, 30, m2, false, 1200);
                else {   // Register 30 unbekannt: gleich die Werte probieren
                    phase = P140;
                    m2 = 0;
                    send(l, 140, m2, false, 1200);
                }
                break;
            case P140:
                if (++m2 < 4) send(l, 140, m2, false, 1200);
                else idle();
                break;
            case R140:   // andere Rahmenart probieren
                phase = R140ALT;
                send(l, 140, mode, nf != 1, 1800);
                break;
            case R140ALT:   // gar keine Antwort mehr: beim naechsten Mal neu suchen
                mode = -1;
                idle();
                break;
            default:
                idle();
        }
    }

    private void idle() {
        phase = IDLE;
        waiting = false;
    }

    private void cycle(Link l) {
        if (mode < 0) {
            phase = P30;
            m2 = 0;
            send(l, 30, 0, false, 1200);
        } else {
            phase = R140;
            send(l, 140, mode, nf == 1, 1800);
        }
    }

    /** Leseanfrage bauen (wie die Firmware). */
    static byte[] request(int reg, int md, boolean newf) {
        byte[] f = new byte[24];
        int k = 0;
        f[k++] = (byte) ((md & 1) != 0 ? 0x1E : 0x7E);
        f[k++] = (byte) (newf && reg != 30 ? 0x01 : 0x00);
        f[k++] = 0x01;
        f[k++] = 0x03;
        f[k++] = (byte) (reg >> 8);
        f[k++] = (byte) reg;
        f[k++] = 0x00;   // LEN: beim Lesen immer 00 00
        f[k++] = 0x00;
        if (newf && reg != 30) {
            if (reg == 140 || reg == 141) {
                System.arraycopy(INFO, 0, f, k, INFO.length);
                k += INFO.length;
            } else {
                f[k++] = 0x00;
                f[k++] = 0x00;
            }
        }
        int c = crc16(f, 0, k);
        f[k++] = (byte) ((md & 2) != 0 ? c : c >> 8);
        f[k++] = (byte) ((md & 2) != 0 ? c >> 8 : c);
        f[k++] = 0x0D;
        byte[] r = new byte[k];
        System.arraycopy(f, 0, r, 0, k);
        return r;
    }

    private void send(Link l, int r, int md, boolean newf, int to) {
        reg = r;
        rx = new byte[0];
        waiting = true;
        tSent = l.now();
        timeout = to;
        l.write("FFF0", "FFF2", request(r, md, newf));
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (!"FFF1".equals(chr) || data == null || !waiting) return;
        if (rx.length + data.length > 1200) rx = new byte[0];   // Muell verwerfen
        byte[] n = new byte[rx.length + data.length];
        System.arraycopy(rx, 0, n, 0, rx.length);
        System.arraycopy(data, 0, n, rx.length, data.length);
        rx = n;
        byte[] out = frame();
        if (out == null) return;
        waiting = false;
        switch (phase) {
            case P30: {
                mode = m2;
                int nb = out.length == 0 ? 0 : u8(out, 0);
                nf = out.length > 0 && out.length >= 1 + nb + 2 && ver >= 1 ? 1 : 0;
                found(l);
                phase = R140;
                send(l, 140, mode, nf == 1, 1800);
                break;
            }
            case P140:
                mode = m2;
                nf = 0;
                found(l);
                after140(out, l);
                break;
            case R140ALT:
                nf = nf == 1 ? 0 : 1;
                after140(out, l);
                break;
            case R140:
                after140(out, l);
                break;
            case R141:
                parse141(out);
                if (!info) {
                    phase = R146;
                    send(l, 146, mode, nf == 1, 1800);
                } else idle();
                break;
            case R146:
                parse146(out);
                info = true;
                idle();
                break;
            default:
                idle();
        }
    }

    private void found(Link l) {
        l.log("WattCycle: Kopf " + ((mode & 1) != 0 ? "1E" : "7E") + ", CRC " + ((mode & 2) != 0 ? "Low" : "High")
                + "-Byte zuerst, " + (nf == 1 ? "neues" : "altes") + " Framing");
    }

    private void after140(byte[] out, Link l) {
        if (parse140(out, l)) {
            phase = R141;
            send(l, 141, mode, nf == 1, 1800);
        } else idle();
    }

    /** Antwort zum erwarteten Register suchen; null = noch keine, leer = Fehlerantwort (FUNC 86). */
    private byte[] frame() {
        byte[] b = rx;
        int n = b.length;
        for (int i = 0; i + 8 <= n; i++) {
            int head = u8(b, i), func = u8(b, i + 3);
            if ((head != 0x7E && head != 0x1E) || (func != 0x03 && func != 0x86)) continue;
            if (be16(b, i + 4) != reg) continue;
            int len = be16(b, i + 6), total = len + 11;
            if (len > 500) continue;
            if (i + total > n) return null;   // noch nicht alles da
            if (u8(b, i + total - 1) != 0x0D) continue;
            int c = crc16(b, i, total - 3);
            int h = u8(b, i + total - 3), lo = u8(b, i + total - 2);
            if (!((h == (c >> 8) && lo == (c & 0xFF)) || (h == (c & 0xFF) && lo == (c >> 8)))) continue;
            ver = u8(b, i + 1);
            byte[] out = new byte[func == 0x86 ? 0 : len];
            System.arraycopy(b, i + 8, out, 0, out.length);
            return out;
        }
        return null;
    }

    /** Strom: Bit 15 = negativ (entladen), Bit 14 = Wert in 0,1 A (sonst ganze A), Bit 13..0 = Betrag. */
    private static double cur(int w) {
        double x = (w & 0x3FFF) / ((w & 0x4000) != 0 ? 10.0 : 1.0);
        return (w & 0x8000) != 0 ? -x : x;
    }

    /**
     * Register 140: N · N Zellen (mV) · M · MOS-, Platinen- und M-2 Zelltemperaturen ((roh - 2730) / 10) · Strom ·
     * Spannung /100 · Rest /10 Ah · Voll /10 Ah · Zyklen · Nenn /10 Ah · SoC % · [SoH %].
     */
    private boolean parse140(byte[] o, Link l) {
        int n = o.length, p = 0;
        if (n < 1) return false;
        int nc = u8(o, p++);
        if (nc < 1 || nc > 32 || p + 2 * nc + 1 > n) return false;
        double[] cells = new double[nc];
        for (int k = 0; k < nc; k++, p += 2) cells[k] = be16(o, p) / 1000.0;
        int nt = u8(o, p++);
        if (nt < 2 || nt > 16 || p + 2 * nt + 14 > n) return false;
        double[] t = new double[nt];
        for (int k = 0; k < nt; k++) t[k] = (be16(o, p + 2 * k) - 2730) / 10.0;
        p += 2 * nt;
        double a = cur(be16(o, p)), v = be16(o, p + 2) / 100.0;
        double rem = be16(o, p + 4) / 10.0, full = be16(o, p + 6) / 10.0, design = be16(o, p + 10) / 10.0;
        int cyc = be16(o, p + 8), soc = be16(o, p + 12);
        p += 14;
        int soh = p + 2 <= n ? be16(o, p) : -1;
        if (!(v > 5 && v < 70 && soc >= 0 && soc <= 100)) return false;
        d.volt = v;
        d.amp = a;
        d.soc = soc;
        d.remAh = rem;
        d.fullAh = design > 0 ? design : full;
        d.cycles = cyc;
        d.cells = cells;
        // Zellfuehler, sonst Platine (die Firmware zeigt deren Mittel)
        if (nt > 2) {
            d.temps = new double[nt - 2];
            System.arraycopy(t, 2, d.temps, 0, nt - 2);
        } else d.temps = new double[] {t[1]};
        d.extra.put("MOS-Temperatur", ProtosC.f(t[0], 1, "°C"));
        d.extra.put("Platinen-Temperatur", ProtosC.f(t[1], 1, "°C"));
        d.extra.put("Volle Kapazität", ProtosC.f(full, 1, "Ah"));
        if (soh >= 0 && soh <= 100) d.extra.put("Gesundheit", soh + ProtosC.SP + "%");
        d.ok(l.now());
        return true;
    }

    /**
     * Register 141: N · N Zellzustaende · M · M Temperaturzustaende · 3 Zustaende · Modus · Status 1 (Schutz
     * Spannung/Strom) · Status 2 (Schutz Temperatur) · Status 3 (Bit 1 Lade-MOS, Bit 2 Entlade-MOS) · frei · Status 5 (Fehler) …
     */
    private void parse141(byte[] o) {
        int n = o.length;
        if (n < 2) return;
        int p = 1 + u8(o, 0);
        if (p >= n) return;
        p += 1 + u8(o, p);
        if (p + 13 > n) return;
        int s = p + 4;
        int s1 = u8(o, s), s2 = u8(o, s + 1), s3 = u8(o, s + 2), s5 = u8(o, s + 4);
        d.chgOn = (s3 & 0x02) != 0 ? 1 : 0;
        d.disOn = (s3 & 0x04) != 0 ? 1 : 0;
        // Schutzabschaltungen und Fehler (Warnungen nicht); einzelne Bits sind nicht belegt -> als Zahl
        StringBuilder al = new StringBuilder();
        if (s1 != 0) al.append(String.format("Schutz Spannung/Strom 0x%02X", s1));
        if (s2 != 0) al.append(al.length() > 0 ? ", " : "").append(String.format("Schutz Temperatur 0x%02X", s2));
        if (s5 != 0) al.append(al.length() > 0 ? ", " : "").append(String.format("Fehler 0x%02X", s5));
        d.alarm = al.toString();
    }

    /** Register 146: Firmware, Hersteller, Seriennummer je 20 Zeichen. */
    private void parse146(byte[] o) {
        String fw = str(o, 0), manu = str(o, 20), sn = str(o, 40);
        if (!fw.isEmpty()) d.extra.put("Firmware", fw);
        if (!manu.isEmpty()) d.extra.put("Hersteller", manu);
        if (!sn.isEmpty()) d.extra.put("Seriennummer", sn);
    }

    private static String str(byte[] o, int at) {
        StringBuilder r = new StringBuilder();
        for (int k = at; k < at + 20 && k < o.length && o[k] != 0; k++)
            if (u8(o, k) >= 0x20 && u8(o, k) < 0x7F) r.append((char) u8(o, k));
        return r.toString().replaceAll(" +$", "");
    }
}
