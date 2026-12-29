package de.simpleopencamper.btcheck.proto;

import java.nio.charset.StandardCharsets;

/**
 * Super B (aeltere Epsilon, App "Be in Charge"): Textkonsole mit "SuperB" entsperren, danach schickt der Akku sein
 * Statuspaket von selbst. Statuspaket (Big Endian): [1] Flags, [2] SoC, [3] SoH, [4..7] Restzeit s, [8..11] Strom A
 * (float), [12..15] Spannung V (float). Keine Pruefsumme – darum Plausibilitaetspruefung.
 */
public class SuperB extends Proto {
    static final String SVC = "74b9c2d1-dc6d-42cf-a2e9-7398b8fc2e70";
    static final String STATUS = "6edadbe4-4f53-4a5a-96ed-02f93db93790";
    static final String RPC = "93618162-0634-49ad-8510-798a91645056";
    static final String[] HINTS = {"epsilon", "super b", "superb"};

    private final StringBuilder con = new StringBuilder();
    private boolean unlocked;
    private int tries;

    @Override
    public String id() {
        return "Super B";
    }

    @Override
    public String variant() {
        return "Dienst 74b9c2d1, Status 6edadbe4 (Notify), Konsole 93618162";
    }

    static boolean hint(Link l) {
        String ln = l.name() == null ? "" : l.name().toLowerCase(java.util.Locale.ROOT);
        for (String h : HINTS) if (ln.contains(h)) return true;
        return false;
    }

    @Override
    public int match(Link l) {
        if (!l.hasService(SVC) || l.props(SVC, STATUS) == 0 || l.props(SVC, RPC) == 0) return 0;
        return hint(l) ? 2 : 1;
    }

    private void unlock(Link l) {
        con.setLength(0);
        l.write(SVC, RPC, "\n".getBytes(StandardCharsets.US_ASCII));   // Konsole zuruecksetzen
        l.write(SVC, RPC, "SuperB\n".getBytes(StandardCharsets.US_ASCII));
    }

    @Override
    public void start(Link l) {
        unlocked = false;
        tries = 1;
        unlock(l);
        // Geraete-Info: Modell, Seriennummer, Firmware
        for (String c : new String[] {"2A24", "2A25", "2A26"})
            if ((l.props("180A", c) & Link.P_READ) != 0) l.read("180A", c);
    }

    @Override
    public void poll(Link l) {
        if (!unlocked && !d.valid && tries < 3) {   // wie die Firmware: hoechstens drei Versuche
            tries++;
            unlock(l);
        }
    }

    @Override
    public int timeoutMs() {
        return 5000;
    }

    @Override
    public void onData(String chr, byte[] b, Link l) {
        if (chr == null || b == null) return;
        if (chr.equalsIgnoreCase(RPC)) {
            if (con.length() < 256) con.append(new String(b, StandardCharsets.ISO_8859_1));
            int nl = con.indexOf("\n");
            if (nl >= 0 && !unlocked) {
                unlocked = true;
                String ans = con.substring(0, nl).trim();
                l.log("Super B entsperrt: \"" + (ans.length() > 40 ? ans.substring(0, 40) : ans) + "\"");
            }
            return;
        }
        if (chr.equalsIgnoreCase("2A24") || chr.equalsIgnoreCase("2A25") || chr.equalsIgnoreCase("2A26")) {
            String t = UtilB.text(b, 0, b.length);
            if (t.isEmpty()) return;
            d.extra.put(chr.equalsIgnoreCase("2A24") ? "Modell" : chr.equalsIgnoreCase("2A25") ? "Seriennummer" : "Firmware", t);
            return;
        }
        if (!chr.equalsIgnoreCase(STATUS) || b.length < 16) return;
        int flags = u8(b, 1), soc = u8(b, 2), soh = u8(b, 3);
        long ttg = (int) be32(b, 4);
        float a = Float.intBitsToFloat((int) be32(b, 8)), v = Float.intBitsToFloat((int) be32(b, 12));
        // keine Pruefsumme: nur plausible Pakete annehmen
        if (Float.isNaN(v) || Float.isInfinite(v) || v < 1 || v > 100 || soc > 100) return;
        if (Float.isNaN(a) || Float.isInfinite(a) || Math.abs(a) > 2000) return;
        d.volt = v;
        d.amp = a;
        d.soc = soc;
        d.chgOn = (flags & 0x10) != 0 ? 1 : 0;
        d.disOn = (flags & 0x20) != 0 ? 1 : 0;
        if (soh <= 100) d.extra.put("Gesundheit (SoH)", soh + UtilB.SP + "%");
        if (ttg > 0) d.extra.put("Restzeit", UtilB.dur(ttg));
        else d.extra.remove("Restzeit");
        String st = (flags & 0x01) != 0 ? "in Ordnung" : "Störung";
        if ((flags & 0x04) != 0) st += ", lädt";
        if ((flags & 0x02) != 0) st += ", entlädt";
        d.extra.put("Zustand", st + String.format(" (0x%02X)", flags));
        String al = "";
        if ((flags & 0x01) == 0) al = "Akku meldet Störung";
        if ((flags & 0x08) != 0) al += (al.isEmpty() ? "" : ", ") + "Ladezustand niedrig";
        d.alarm = al;
        d.ok(l.now());
    }
}
