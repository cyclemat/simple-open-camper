package de.simpleopencamper.btcheck.proto;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * SmartBat (BETA, App "LiFePO4 Power"): Dienst FFF0, Notify FFF4, Schreiben FFF6. Register einzeln:
 * "+R<Adr><Reg><Anzahl>" XOR Schluessel, Antwort "+RD,<Reg><Daten-Hex>" (Little-Endian; bei Anzahl 3 ist das dritte
 * Byte ein Faktor). Schluessel aus den letzten 6 Zeichen des Namens. Typ B = Adresse 16, Typ A = Adresse AA.
 * Die Antworten haben keine Pruefsumme – gueltig erst, wenn Spannung und Ladezustand plausibel sind.
 */
public class SmartBat extends Proto {
    private static final int[] T = {2, 5, 4, 3, 1, 4, 1, 6, 8, 3, 7, 2, 5, 8, 9, 3};
    private static final int[][] SEQ_B = {{0x09, 2}, {0x0A, 3}, {0x0D, 1}, {0x08, 2}, {0x17, 2}, {0x18, 3}};
    private static final int[][] SEQ_A = {{0x02, 2}, {0x0A, 3}, {0x08, 2}, {0x10, 2}, {0x0C, 2}, {0x2C, 2}, {0x3C, 3}};

    private boolean typeA;
    private int key;
    private int step = -1;          // -1 = kein Durchlauf
    private int reg, cnt;           // laufende Anfrage
    private boolean waiting;
    private long tSent;
    private int attempts;
    private final StringBuilder rx = new StringBuilder();
    private double v, a, soc;
    private int facA;               // Typ A: Faktor fuer den Strom
    private boolean okCycle;
    private final List<Double> cells = new ArrayList<>();

    @Override
    public String id() {
        return "SmartBat";
    }

    @Override
    public String variant() {
        return "Dienst FFF0, Notify FFF4, Schreiben FFF6";
    }

    @Override
    public int match(Link l) {
        if ((l.props("FFF0", "FFF4") & (Link.P_NOTIFY | Link.P_INDICATE)) == 0) return 0;
        if ((l.props("FFF0", "FFF6") & (Link.P_WRITE | Link.P_WRITE_NR)) == 0) return 0;
        return l.name().toUpperCase(Locale.ROOT).contains("SMARTBAT") ? 2 : 1;
    }

    /** Schluessel aus dem Namen ("…B04711"): Ziffern dezimal -> Hex (mind. 4 Stellen), Tabellenwerte summieren, + 5 (A) / + 8. */
    static int key(String name) {
        while (!name.isEmpty() && (name.charAt(name.length() - 1) == ' ' || name.charAt(name.length() - 1) == 0))
            name = name.substring(0, name.length() - 1);
        String ln = name.toLowerCase(Locale.ROOT);
        if ((!ln.contains("smartbat-a") && !ln.contains("smartbat-b")) || name.length() < 6) return 0;
        String tail = name.substring(name.length() - 6);
        long num = 0;
        for (int i = 1; i < tail.length(); i++) {   // wie strtoul: fuehrende Dezimalziffern
            char c = tail.charAt(i);
            if (c < '0' || c > '9') break;
            num = num * 10 + (c - '0');
        }
        String hex = String.format("%04x", num);
        int sum = 0;
        for (int i = 0; i < hex.length(); i++) sum += T[Character.digit(hex.charAt(i), 16) & 0x0F];
        return (sum + (Character.toUpperCase(tail.charAt(0)) == 'A' ? 5 : 8)) & 0xFF;
    }

    @Override
    public void start(Link l) {
        String nm = l.name();
        typeA = nm.toLowerCase(Locale.ROOT).contains("smartbat-a");
        key = key(nm);
        waiting = false;
        begin(l);
    }

    @Override
    public void poll(Link l) {
        if (step < 0) {
            begin(l);
        } else if (waiting && l.now() - tSent >= 400) {   // Firmware: 400 ms je Versuch, drei Versuche
            if (++attempts < 3) send(l);
            else done(-1, new int[3], l);
        }
    }

    private void begin(Link l) {
        step = 0;
        v = a = soc = Double.NaN;
        facA = -1;
        okCycle = false;
        cells.clear();
        ask(l);
    }

    /** Anfrage zum aktuellen Schritt schicken oder den Durchlauf beenden. */
    private void ask(Link l) {
        int[][] seq = typeA ? SEQ_A : SEQ_B;
        if (typeA && step == 3 && facA <= 0) {   // ohne Faktor kein Strom (wie die App)
            step++;
            basics(l);
        }
        if (step < seq.length) {
            reg = seq[step][0];
            cnt = seq[step][1];
        } else if (!typeA && okCycle && step < seq.length + 15) {
            reg = 0x3F - (step - seq.length);   // Zelle 1 = 0x3F … Zelle 15 = 0x31
            cnt = 2;
        } else {
            finish();
            return;
        }
        if (step >= 3 && !okCycle && !(typeA && step == 3)) {   // Grundwerte unplausibel: Rest sparen
            finish();
            return;
        }
        attempts = 0;
        send(l);
    }

    private void send(Link l) {
        String t = String.format("+R%s%02X%02X", typeA ? "AA" : "16", reg, cnt);
        byte[] q = new byte[8];
        for (int k = 0; k < 8; k++) q[k] = (byte) (t.charAt(k) ^ key);
        rx.setLength(0);
        waiting = true;
        tSent = l.now();
        l.write("FFF0", "FFF6", q);
    }

    private void finish() {
        if (okCycle && !typeA) {
            d.cells = new double[cells.size()];
            for (int k = 0; k < cells.size(); k++) d.cells[k] = cells.get(k);
        }
        step = -1;
        waiting = false;
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (!"FFF4".equals(chr) || data == null || !waiting) return;
        if (rx.length() < 600) for (byte b : data) rx.append((char) ((b ^ key) & 0xFF));
        String s = rx.toString();
        if (s.contains("ERR") || s.contains("err")) {   // Register unbekannt
            done(0, new int[3], l);
            return;
        }
        for (int at = s.indexOf("+RD,"); at >= 0; at = s.indexOf("+RD,", at + 1)) {
            if (at + 6 + 2 * cnt > s.length()) return;   // noch nicht alles da
            if (hx(s, at + 4) != reg) continue;
            int[] rb = new int[3];
            int n = 0;
            for (int k = 0; k < cnt; k++) {
                int x = hx(s, at + 6 + 2 * k);
                if (x < 0) break;
                rb[n++] = x;
            }
            if (n == 0) continue;
            done(n, rb, l);
            return;
        }
    }

    private static int hx(String s, int i) {
        if (i + 1 >= s.length()) return -1;
        int h = Offgridtec.hexv(s.charAt(i)), lo = Offgridtec.hexv(s.charAt(i + 1));
        return h < 0 || lo < 0 ? -1 : h << 4 | lo;
    }

    /** Spannung und Ladezustand plausibel? Dann Grundwerte uebernehmen. */
    private void basics(Link l) {
        okCycle = v > 5 && v < 70 && soc >= 0 && soc <= 100;
        if (!okCycle) return;
        d.volt = v;
        if (!Double.isNaN(a)) d.amp = a;
        d.soc = soc;
        d.extra.put("Typ", (typeA ? "A" : "B") + String.format(", Schlüssel 0x%02X", key));
        d.ok(l.now());
    }

    /** Ergebnis der laufenden Anfrage: g = -1 keine Antwort, 0 ERR, sonst Anzahl Bytes in rb. */
    private void done(int g, int[] rb, Link l) {
        waiting = false;
        int w = g >= 2 ? rb[0] | rb[1] << 8 : g == 1 ? rb[0] : -1;
        int s16 = w >= 0x8000 ? w - 0x10000 : w;
        int fac = g >= 3 && rb[2] != 0 ? rb[2] : 1;
        if (!typeA) {
            switch (step) {
                case 0: if (g >= 2) v = w / 1000.0; break;
                case 1: if (g >= 2) a = s16 * fac / 1000.0; break;
                case 2:
                    if (g >= 1) soc = rb[0];
                    basics(l);
                    break;
                case 3: if (g >= 2 && w > 2000 && w < 4000) d.temps = new double[] {(w - 2731) / 10.0}; break;
                case 4: if (g >= 2) d.cycles = w; break;
                case 5: if (g >= 2 && w > 0) d.fullAh = w * fac / 1000.0; break;
                default:   // Zellen: 0/ERR/keine Antwort = keine weitere Zelle
                    if (g < 2 || w == 0) {
                        finish();
                        return;
                    }
                    cells.add(w / 1000.0);
            }
        } else {
            switch (step) {
                case 0: if (g >= 1) soc = rb[0]; break;
                case 1: if (g >= 3) facA = rb[2]; break;
                case 2: if (g >= 2) v = w / 1000.0; break;
                case 3:
                    if (g >= 2) a = s16 * facA / 1000.0;
                    basics(l);
                    break;
                case 4: if (g >= 2 && w > 2000 && w < 4000) d.temps = new double[] {(w - 2731) / 10.0}; break;
                case 5: if (g >= 2) d.cycles = w; break;
                case 6: if (g >= 2 && w > 0) d.fullAh = w * fac / 1000.0; break;
                default: break;
            }
        }
        step++;
        ask(l);
    }
}
