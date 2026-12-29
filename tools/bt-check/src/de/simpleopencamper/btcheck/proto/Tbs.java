package de.simpleopencamper.btcheck.proto;

/**
 * Enerdrive ePRO / TBS Dashboard, QuickLink ueber den Dongle (BETA, an keinem Geraet getestet): Dienst
 * 65333333-a115-11e2-9e9a-0800200ca100, Eintraege …ca101/…ca102. Rahmen AA | esc(SRC DST PGNlo PGNhi LEN DATA… CHK)
 * | 99; Escape A9 (naechstes Byte XOR 0x20); PGN >= 0xF000 liegt auf Datenseite 1 (+0x10000); Summe SRC..CHK = 0.
 * Nur lesen: NAME-Request + "alles senden", danach die Live-PGNs 127000 ff. auswerten.
 */
public class Tbs extends Proto {
    static final String SVC = "65333333-a115-11e2-9e9a-0800200ca100";
    static final String C1 = "65333333-a115-11e2-9e9a-0800200ca101";
    static final String C2 = "65333333-a115-11e2-9e9a-0800200ca102";
    static final int START = 0xAA, END = 0x99, ESC = 0xA9, EXOR = 0x20, SRC = 0xFD;

    // Zustand des Rahmenlesers
    private boolean active, esc;
    private int sum, lo, len, cnt;
    private long pgn;
    private final byte[] data = new byte[16];
    // Werte je Bank
    private final double[] bv = new double[3], ba = new double[3], bt = new double[3], bsoc = new double[3], bsoh = new double[3];
    private final int[] bcap = new int[3], brem = new int[3];
    private final boolean[] bok = new boolean[3];
    private int devid, errc;
    private final int[] err = new int[16];
    private long lastRx;
    private boolean warned;

    @Override
    public String id() {
        return "Enerdrive / TBS";
    }

    @Override
    public String variant() {
        return "QuickLink: Dienst 65333333-…ca100, Einträge …ca101/…ca102";
    }

    @Override
    public int match(Link l) {
        if (!l.hasService(SVC)) return 0;
        int n = Link.P_NOTIFY | Link.P_INDICATE;
        return ((l.props(SVC, C1) | l.props(SVC, C2)) & n) != 0 ? 1 : 0;   // kein Namensfilter bekannt
    }

    static byte[] encode(int dst, long pgn, byte[] dat) {
        int n = dat.length;
        byte[] raw = new byte[6 + n];
        raw[0] = (byte) SRC;
        raw[1] = (byte) dst;
        raw[2] = (byte) pgn;
        raw[3] = (byte) (pgn >> 8);
        raw[4] = (byte) n;
        System.arraycopy(dat, 0, raw, 5, n);
        int s = 0;
        for (int i = 0; i < 5 + n; i++) s += raw[i] & 0xFF;
        raw[5 + n] = (byte) -s;
        byte[] out = new byte[2 * raw.length + 2];
        int o = 0;
        out[o++] = (byte) START;
        for (byte r : raw) {
            int b = r & 0xFF;
            if (b == START || b == END || b == ESC) {
                out[o++] = (byte) ESC;
                out[o++] = (byte) (b ^ EXOR);
            } else {
                out[o++] = (byte) b;
            }
        }
        out[o++] = (byte) END;
        return java.util.Arrays.copyOf(out, o);
    }

    static byte[] nameReq() {
        return encode(0, 59904, new byte[] {0x00, (byte) 0xEE, 0x00});
    }

    static byte[] sendAllNew() {
        return encode(0, 61184, new byte[0]);
    }

    static byte[] sendAllOld() {
        return encode(0, 126979, hex("FF FF FF FF FF FF FF FF"));
    }

    private void ask(Link l) {
        int w = Link.P_WRITE | Link.P_WRITE_NR;
        String ch = (l.props(SVC, C1) & w) != 0 ? C1 : (l.props(SVC, C2) & w) != 0 ? C2 : null;
        if (ch == null) {
            if (!warned) l.log("TBS: kein Schreibkanal (ca101/ca102) – höre nur mit");
            warned = true;
            return;
        }
        l.write(SVC, ch, nameReq());
        l.write(SVC, ch, sendAllNew());
        l.write(SVC, ch, sendAllOld());
    }

    @Override
    public void start(Link l) {
        active = esc = false;
        devid = errc = 0;
        for (int i = 0; i < 3; i++) {
            bv[i] = ba[i] = bt[i] = bsoc[i] = bsoh[i] = Double.NaN;
            bcap[i] = 0;
            brem[i] = 0xFFFF;
            bok[i] = false;
        }
        lastRx = l.now();
        ask(l);
    }

    @Override
    public void poll(Link l) {
        if (l.now() - lastRx < 4000) return;   // Geraet sendet noch
        lastRx = l.now();
        ask(l);
    }

    @Override
    public int timeoutMs() {
        return 4500;
    }

    private static int le24(byte[] p, int i) {
        return u8(p, i) | u8(p, i + 1) << 8 | u8(p, i + 2) << 16;
    }

    private void apply(long pgn, byte[] x, int len) {
        if (pgn >= 127000 && pgn < 127030 && len >= 8) {   // Bank 1..3 (je +10)
            int b = (int) ((pgn - 127000) / 10), k = (int) ((pgn - 127000) % 10);
            if (k == 0) {
                if (le16(x, 2) != 0xFFFF) bv[b] = le16(x, 2) * 0.01;
                if (le24(x, 4) != 0xFFFFFF) ba[b] = le24(x, 4) * 0.01 - 80000.0;
                bt[b] = u8(x, 7) >= 0xFE ? Double.NaN : u8(x, 7) * 0.5 - 40.0;
                bok[b] = true;
            } else if (k == 2) {
                bsoc[b] = le16(x, 2) * 0.01;
                bsoh[b] = le16(x, 4) * 0.01;
                brem[b] = le16(x, 6);
            } else if (k == 8) {
                bcap[b] = le16(x, 4);
            }
            return;
        }
        if (pgn == 60928 && len >= 8) {   // Address Claim -> Geraete-ID
            devid = le16(x, 6) & 0x1FFF;
        } else if (pgn == 126994 && len >= 1) {   // aktive Fehler
            errc = Math.min(u8(x, 0), 16);
            for (int i = 0; i < errc && i + 1 < len; i++) err[i] = u8(x, i + 1);
        }
    }

    static String errorText(int code) {
        switch (code) {
            case 1: return "Wandler-Überlast";
            case 2: return "Wandler-Übertemperatur";
            case 10: return "Tiefentladeschutz";
            case 11: return "Batteriespannung zu niedrig";
            case 12: return "Batteriespannung zu hoch";
            case 15: return "Restwelligkeit zu hoch";
            case 16: return "Batterietemperatur zu niedrig";
            case 17: return "Batterietemperatur zu hoch";
            case 20: return "Batterie verpolt";
            case 51: return "AC-Eingang Unterspannung";
            case 52: return "AC-Eingang Überspannung";
            case 79: return "Ladeprogramm-Fehler";
            case 93: return "Sicherung defekt";
            case 98: return "Hardwarefehler";
            default: return "Fehler " + code;
        }
    }

    private void publish(Link l) {
        if (!bok[0]) return;
        if (!Double.isNaN(bsoc[0])) d.soc = bsoc[0];
        if (!Double.isNaN(bv[0])) d.volt = bv[0];
        if (!Double.isNaN(ba[0])) d.amp = ba[0];
        d.temps = Double.isNaN(bt[0]) ? new double[0] : new double[] {bt[0]};
        if (bcap[0] > 0) d.fullAh = bcap[0];
        if (!Double.isNaN(bsoh[0]) && bsoh[0] >= 0 && bsoh[0] <= 100)
            d.extra.put("Gesundheit (SoH)", UtilB.f(bsoh[0], 0) + UtilB.SP + "%");
        if (brem[0] != 0xFFFF && brem[0] > 0) d.extra.put("Restzeit", brem[0] + UtilB.SP + "min");
        if (devid != 0) d.extra.put("Geräte-ID", String.valueOf(devid));
        for (int b = 1; b < 3; b++)
            if (bok[b] && !Double.isNaN(bv[b]))
                d.extra.put("Bank " + (b + 1), UtilB.f(bv[b], 2) + UtilB.SP + "V"
                    + (Double.isNaN(ba[b]) ? "" : ", " + UtilB.f(ba[b], 2) + UtilB.SP + "A"));
        StringBuilder al = new StringBuilder();
        for (int i = 0; i < errc; i++) al.append(al.length() > 0 ? ", " : "").append(errorText(err[i]));
        d.alarm = al.toString();
        d.ok(l.now());
    }

    @Override
    public void onData(String chr, byte[] in, Link l) {
        if (chr == null || in == null || (!chr.equalsIgnoreCase(C1) && !chr.equalsIgnoreCase(C2))) return;
        for (byte raw : in) {
            int b = raw & 0xFF;
            if (b == START) {
                active = true;
                esc = false;
                cnt = sum = len = 0;
                pgn = 0;
                continue;
            }
            if (!active) continue;
            if (b == END) {
                active = false;
                if (cnt == len + 6 && (sum & 0xFF) == 0 && len <= 16) {
                    lastRx = l.now();
                    apply(pgn, data, len);
                    publish(l);
                }
                continue;
            }
            if (b == ESC) {
                esc = true;
                continue;
            }
            if (esc) {
                b ^= EXOR;
                esc = false;
            }
            switch (cnt) {
                case 0:   // SRC
                case 1:   // DST
                    break;
                case 2:
                    lo = b;
                    break;
                case 3: {
                    long p = lo | (long) b << 8;
                    if (p >= 0xF000) p |= 0x10000;
                    pgn = p;
                    break;
                }
                case 4:
                    len = b;
                    break;
                default:
                    if (cnt - 5 < len && cnt - 5 < 16) data[cnt - 5] = (byte) b;   // CHK liegt bei cnt == len + 5
            }
            sum += b;
            if (cnt < 1000) cnt++;
        }
    }
}
