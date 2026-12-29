package de.simpleopencamper.btcheck.proto;

/**
 * JBD / Xiaoxiang (auch CS-BATTERIES mit Anmeldung, Berger LFP). Rahmen DD CMD STATUS LEN DATEN SUM(2, BE) 77,
 * SUM = 0x10000 - Summe(STATUS..DATEN). Grunddaten 0x03, Zellspannungen 0x04. Nur lesen.
 */
public class Jbd extends BaseA {
    private static final byte[] REQ3 = hex("DD A5 03 00 FF FD 77");
    private static final byte[] REQ4 = hex("DD A5 04 00 FF FC 77");
    private static final String APP_KEY = "721747";   // fester App-Key der CS-BATTERIES-App
    private static final String[] PROT = {
        "Zelle Überspannung", "Zelle Unterspannung", "Akku Überspannung", "Akku Unterspannung",
        "Übertemperatur beim Laden", "Untertemperatur beim Laden", "Übertemperatur beim Entladen",
        "Untertemperatur beim Entladen", "Überstrom beim Laden", "Überstrom beim Entladen", "Kurzschluss",
        "Fehler Mess-Baustein", "MOSFET per Software gesperrt"};

    private final boolean berger;   // Berger-Anordnung FFF0 / Notify FFF2 / Schreiben FFF1
    private int auth;               // -1 unbekannt, 0 keine Anmeldung noetig, 1 App-Key angenommen
    private int rev;                // -1 unbekannt, 0 MAC normal, 1 MAC umgedreht
    private int wait;               // 0 Daten, 0x21 Antwort auf App-Key, 0x18 Antwort auf Passwort
    private boolean triedRev, gotBasic, pwBad;
    private int misses;

    public Jbd(String svc, String ntf, String wr) {
        super(svc, ntf, wr);
        berger = "FFF0".equals(svc) && "FFF2".equals(ntf) && "FFF1".equals(wr);
    }

    @Override
    public String id() {
        return "JBD";
    }

    @Override
    public String variant() {
        return super.variant() + (berger ? " (Berger LFP)" : "");
    }

    @Override
    public int match(Link l) {
        if (!layout(l)) return 0;
        String un = upName(l);
        if (un.startsWith("ISP_")) return 0;   // CARAWATER-Pumpe mit Dienst FF00
        boolean ber = un.startsWith("11608") || un.startsWith("BER11608");
        if (berger) return ber ? 2 : 1;
        boolean nm = un.startsWith("JBD") || un.contains("XIAOXIANG") || ber
            || ((un.startsWith("SP") || un.startsWith("DP")) && un.length() > 2 && Character.isDigit(un.charAt(2)))
            || wcHint(l, un) == 2;
        return nm ? 2 : 1;
    }

    @Override
    public void start(Link l) {
        auth = -1;
        rev = -1;
        triedRev = false;
        pwBad = false;
        misses = 0;
        askBasic(l);
    }

    @Override
    public void poll(Link l) {
        if (!gotBasic) misses++;
        if (auth == 1) {   // wie die Firmware: vor jeder Abfrage neu anmelden
            if (wait == 0x21 && !gotBasic) {   // Anmeldung blieb unbeantwortet: direkt fragen
                askBasic(l);
                return;
            }
            sendKey(l, 0x21, APP_KEY, rev == 1);
            return;
        }
        // Antwortet der Akku nicht, abwechselnd App-Key (CS-BATTERIES / neuere JBD) und einfache Abfrage versuchen
        if (auth < 0 && !gotBasic && (misses % 2) == 1 && macBytes(l.mac()) != null) {
            triedRev = false;
            sendKey(l, 0x21, APP_KEY, false);
            return;
        }
        askBasic(l);
    }

    private void askBasic(Link l) {
        rxClear();
        wait = 0;
        gotBasic = false;
        send(l, REQ3);
    }

    /** Anmeldung FF AA CMD 07 K0..K5 81 SUM, Ki = (MAC[i] ^ Zeichen[i]) + 0x81, SUM = Summe Byte 2..10. */
    private void sendKey(Link l, int cmd, String pw, boolean reverse) {
        int[] m = macBytes(l.mac());
        if (m == null || pw.length() != 6) {
            askBasic(l);
            return;
        }
        byte[] p = new byte[12];
        p[0] = (byte) 0xFF;
        p[1] = (byte) 0xAA;
        p[2] = (byte) cmd;
        p[3] = 0x07;
        for (int i = 0; i < 6; i++) p[4 + i] = (byte) (((m[reverse ? 5 - i : i] ^ (pw.charAt(i) & 0xFF)) + 0x81) & 0xFF);
        p[10] = (byte) 0x81;
        int sum = 0;
        for (int i = 2; i < 11; i++) sum += p[i] & 0xFF;
        p[11] = (byte) sum;
        rxClear();
        wait = cmd;
        gotBasic = false;
        if (cmd == 0x21) triedRev = reverse;
        send(l, p);
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        try {
            if (data == null || !ntf.equals(chr)) return;
            rxAdd(data);
            if (wait != 0) loginReply(l);
            else frames(l);
        } catch (RuntimeException e) {
            rxClear();
        }
    }

    /** Antwort FF AA CMD LEN STATUS, Status 0 = angenommen. */
    private void loginReply(Link l) {
        for (int i = 0; i + 5 <= rxn; i++) {
            if (u8(rx, i) != 0xFF || u8(rx, i + 1) != 0xAA || u8(rx, i + 2) != wait) continue;
            int st = u8(rx, i + 4), cmd = wait;
            rxClear();
            if (cmd == 0x21) {
                if (st == 0) {
                    if (auth != 1) l.log("JBD: App-Key angenommen" + (triedRev ? " (MAC umgedreht)" : ""));
                    auth = 1;
                    rev = triedRev ? 1 : 0;
                    d.extra.put("Anmeldung", "App-Key angenommen");
                    String pw = l.userCode();
                    if (pw != null && pw.length() == 6 && !pwBad) sendKey(l, 0x18, pw, rev == 1);
                    else askBasic(l);
                } else if (!triedRev && rev < 0) {
                    sendKey(l, 0x21, APP_KEY, true);
                } else {
                    l.log("JBD: App-Key abgelehnt (Status " + st + ")");
                    d.extra.put("Anmeldung", "abgelehnt (Status " + st + ")");
                    wait = 0;
                }
            } else {
                if (st == 0) {
                    d.extra.put("Anmeldung", "Passwort angenommen");
                } else {
                    pwBad = true;
                    l.log("JBD: Passwort abgelehnt (Status " + st + ")");
                    d.extra.put("Anmeldung", "Passwort abgelehnt");
                }
                askBasic(l);
            }
            return;
        }
        if (rxn > 256) rxClear();
    }

    private void frames(Link l) {
        int i = 0;
        while (i + 4 <= rxn) {
            int cmd = u8(rx, i + 1);
            if (u8(rx, i) != 0xDD || (cmd != 0x03 && cmd != 0x04)) {
                i++;
                continue;
            }
            int len = u8(rx, i + 3), total = len + 7;
            if (i + total > rxn) {   // noch nicht alles da
                rxDrop(i);
                return;
            }
            boolean good = u8(rx, i + total - 1) == 0x77 && u8(rx, i + 2) == 0;
            if (good) {
                int sum = 0;
                for (int k = 2; k < 4 + len; k++) sum += u8(rx, i + k);
                good = ((0x10000 - sum) & 0xFFFF) == be16(rx, i + 4 + len);
            }
            if (!good) {
                i++;
                continue;
            }
            byte[] q = rxCopy(i + 4, len);
            rxDrop(i + total);
            i = 0;
            if (cmd == 0x03) basic(q, l);
            else cells(q, l);
        }
        if (rxn > 3) rxDrop(rxn - 3);   // Rest ohne Rahmenanfang verwerfen
    }

    /** V u16/100, I s16/100 (+ laden), Rest/Nenn u16/100 Ah, Zyklen, Datum, Balance, Schutz, Version, SoC, FET, Zellen, NTC. */
    private void basic(byte[] q, Link l) {
        if (q.length < 23) return;
        d.volt = be16(q, 0) / 100.0;
        d.amp = be16s(q, 2) / 100.0;
        d.remAh = be16(q, 4) / 100.0;
        d.fullAh = be16(q, 6) / 100.0;
        d.cycles = be16(q, 8);
        int date = be16(q, 10);
        long bal = ((long) be16(q, 14) << 16) | be16(q, 12);
        int prot = be16(q, 16);
        d.soc = u8(q, 19);
        d.chgOn = (u8(q, 20) & 0x01) != 0 ? 1 : 0;
        d.disOn = (u8(q, 20) & 0x02) != 0 ? 1 : 0;
        int nc = u8(q, 21), nt = u8(q, 22);
        int cnt = 0;
        for (int t = 0; t < nt && 23 + 2 * t + 1 < q.length; t++) cnt++;
        double[] tt = new double[cnt];
        for (int t = 0; t < cnt; t++) tt[t] = be16(q, 23 + 2 * t) / 10.0 - 273.15;
        d.temps = tt;
        StringBuilder al = new StringBuilder();
        for (int b = 0; b < 16; b++) {
            if ((prot & (1 << b)) == 0) continue;
            if (al.length() > 0) al.append(", ");
            al.append(b < PROT.length ? PROT[b] : "Schutzbit " + b);
        }
        d.alarm = al.toString();
        d.extra.put("Zellenzahl", String.valueOf(nc));
        d.extra.put("Leistung", num(d.volt * d.amp, 1) + "\u202FW");
        d.extra.put("Version", (u8(q, 18) >> 4) + "." + (u8(q, 18) & 0x0F));
        if (date != 0)
            d.extra.put("Herstelldatum", String.format(java.util.Locale.ROOT, "%04d-%02d-%02d", 2000 + (date >> 9),
                (date >> 5) & 0x0F, date & 0x1F));
        if (bal == 0) d.extra.put("Balancing", "aus");
        else {
            StringBuilder s = new StringBuilder();
            for (int k = 0; k < 32; k++)
                if ((bal & (1L << k)) != 0) s.append(s.length() > 0 ? ", " : "Zelle ").append(k + 1);
            d.extra.put("Balancing", s.toString());
        }
        if (auth < 0) auth = 0;   // antwortet ohne App-Key
        gotBasic = true;
        misses = 0;
        d.ok(l.now());
        send(l, REQ4);   // gleich die Zellspannungen hinterher
    }

    private void cells(byte[] q, Link l) {
        int n = Math.min(q.length / 2, 32);
        double[] c = new double[n];
        for (int k = 0; k < n; k++) c[k] = be16(q, 2 * k) / 1000.0;
        d.cells = c;
        d.ok(l.now());
    }
}
