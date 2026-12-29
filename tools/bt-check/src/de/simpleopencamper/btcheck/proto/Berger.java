package de.simpleopencamper.btcheck.proto;

/**
 * Berger-Akku (App "Berger", ASCII). Anfrage ":015150000EFE~", Antwort ":0154…~" als Hex-Text. Ab Zeichen 25:
 * 16 Zellen je 4 (mV) · Zustand 4 · 4 frei · 4 Temperaturen je 2 (-40 °C) · 4 frei · Strom 8 (mA, Bit 31 = negativ) ·
 * 8 frei · Spannung 4 (mV) · 6 frei · Zyklen 4 · SoC 2 · Nennkapazitaet 8 (mAh). Keine Pruefsumme in der Firmware,
 * darum Plausibilitaetspruefung. In der Firmware BETA (ungetestet).
 */
public class Berger extends BaseA {
    static final String REQ = ":015150000EFE~";

    public Berger(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
    }

    @Override
    public String id() {
        return "Berger (ASCII)";
    }

    @Override
    public int match(Link l) {
        return layout(l) ? 1 : 0;   // die Firmware erkennt diesen Typ nicht am Namen (nur Handzuordnung)
    }

    @Override
    public void start(Link l) {
        rxClear();
        send(l, ascii(REQ));
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !ntf.equals(chr)) return;
            rxAdd(data);
            StringBuilder sb = new StringBuilder(rxn);
            for (int i = 0; i < rxn; i++) sb.append((char) u8(rx, i));
            String s = sb.toString();
            int a = s.indexOf(":0154");
            if (a < 0) {
                if (rxn > 600) rxClear();
                return;
            }
            int e = s.indexOf('~', a);
            if (e < 0) {
                if (rxn > 600) rxClear();
                return;
            }
            String f = s.substring(a, e + 1);
            rxDrop(e + 1);
            parse(f, l);
        } catch (RuntimeException ex) {
            rxClear();
        }
    }

    private static long hx(String f, int o, int n) {
        return Long.parseLong(f.substring(o, o + n), 16);
    }

    private void parse(String f, Link l) {
        if (f.length() < 150) return;
        for (int k = 1; k < 149; k++) if (nib(f.charAt(k)) < 0) return;
        double[] c = new double[16];
        int n = 0;
        for (int k = 0; k < 16; k++) {
            long mv = hx(f, 25 + 4 * k, 4);
            if (mv > 1000 && mv < 5000) c[n++] = mv / 1000.0;
        }
        long st = hx(f, 89, 4);
        double[] t = new double[4];
        int tn = 0;
        for (int k = 0; k < 4; k++) {
            long x = hx(f, 97 + 2 * k, 2);
            if (x != 0) t[tn++] = x - 40;
        }
        long cur = hx(f, 109, 8);
        double a = (cur & 0x7FFFFFFFL) / 1000.0 * ((cur & 0x80000000L) != 0 ? -1 : 1);
        double v = hx(f, 125, 4) / 1000.0;
        long soc = hx(f, 139, 2);
        if (!(v > 5 && v < 70) || soc > 100) {
            l.log("Berger: Antwort unplausibel");
            return;
        }
        d.cells = java.util.Arrays.copyOf(c, n);
        d.temps = java.util.Arrays.copyOf(t, tn);
        d.amp = a;
        d.volt = v;
        d.cycles = (int) hx(f, 135, 4);
        d.soc = soc;
        d.fullAh = hx(f, 141, 8) / 1000.0;
        boolean normal = st == 0xF000 || st == 0xF001 || st == 0xF002;
        d.alarm = normal ? "" : "Zustand " + hex4(st);
        d.extra.put("Zustand", st == 0xF001 ? "lädt" : st == 0xF002 ? "entlädt" : st == 0xF000 ? "Ruhe" : hex4(st));
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        d.ok(l.now());
    }
}
