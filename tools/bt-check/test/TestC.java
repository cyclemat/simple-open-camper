import de.simpleopencamper.btcheck.proto.BatData;
import de.simpleopencamper.btcheck.proto.Link;
import de.simpleopencamper.btcheck.proto.Liontron;
import de.simpleopencamper.btcheck.proto.Proto;
import de.simpleopencamper.btcheck.proto.ProtosC;

import java.io.ByteArrayOutputStream;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** Pruefung der Gruppe C am PC: Rahmen (selbst gebaut, soweit nicht anders vermerkt) einspeisen, Werte und Anfragen pruefen. */
public class TestC {
    static int fails = 0, checks = 0;

    static class Fake implements Link {
        String name = "", code = "";
        int mfr = -1;
        byte[] mfrData = new byte[0], adv = new byte[0];
        long now = 1000;
        Map<String, Integer> props = new HashMap<>();
        List<String> sent = new ArrayList<>();      // "chr:HEX" bzw. "chr!HEX" (mit Antwort), "chr?" (lesen)
        List<byte[]> raw = new ArrayList<>();
        List<String> logs = new ArrayList<>();

        Fake chr(String svc, String c, int p) {
            props.put(svc + "/" + c, p);
            return this;
        }

        public String name() { return name; }
        public String mac() { return "AA:BB:CC:DD:EE:FF"; }
        public byte[] adv() { return adv; }
        public int mfrId() { return mfr; }
        public byte[] mfrData() { return mfrData; }
        public boolean hasService(String svc) {
            for (String k : props.keySet()) if (k.startsWith(svc + "/")) return true;
            return false;
        }
        public int props(String svc, String c) {
            Integer p = props.get(svc + "/" + c);
            return p == null ? 0 : p;
        }
        public void write(String svc, String c, byte[] d) { sent.add(sh(c) + ":" + hx(d)); raw.add(d); }
        public void writeResp(String svc, String c, byte[] d) { sent.add(sh(c) + "!" + hx(d)); raw.add(d); }
        public void read(String svc, String c) { sent.add(sh(c) + "?"); }
        public void log(String s) { logs.add(s); }
        public long now() { return now; }
        public String userCode() { return code; }
    }

    static String sh(String c) {
        return c.length() > 8 ? c.substring(0, 8) : c;
    }

    static String hx(byte[] b) {
        StringBuilder s = new StringBuilder();
        for (byte x : b) s.append(String.format("%02X", x));
        return s.toString();
    }

    static byte[] hex(String s) {
        s = s.replace(" ", "");
        byte[] b = new byte[s.length() / 2];
        for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
        return b;
    }

    static byte[] asc(String s) {
        byte[] b = new byte[s.length()];
        for (int i = 0; i < b.length; i++) b[i] = (byte) s.charAt(i);
        return b;
    }

    static void eq(String what, Object got, Object want) {
        checks++;
        if (!String.valueOf(got).equals(String.valueOf(want))) {
            fails++;
            System.out.println("FEHLER " + what + ": ist " + got + ", soll " + want);
        }
    }

    static void near(String what, double got, double want) {
        checks++;
        if (!(Math.abs(got - want) < 0.0006)) {
            fails++;
            System.out.println("FEHLER " + what + ": ist " + got + ", soll " + want);
        }
    }

    /** In Stuecken zu n Byte einspeisen. */
    static void feed(Proto p, Fake l, String chr, byte[] d, int n) {
        for (int o = 0; o < d.length; o += n) {
            byte[] c = new byte[Math.min(n, d.length - o)];
            System.arraycopy(d, o, c, 0, c.length);
            p.onData(chr, c, l);
        }
    }

    static Proto find(String id) {
        for (Proto p : ProtosC.list()) if (p.id().equals(id)) return p;
        throw new RuntimeException("fehlt: " + id);
    }

    /** Eigene Modbus-CRC (unabhaengig von Proto.crc16). */
    static int crc(byte[] b, int n) {
        int c = 0xFFFF;
        for (int i = 0; i < n; i++) {
            c ^= b[i] & 0xFF;
            for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? (c >> 1) ^ 0xA001 : c >> 1;
        }
        return c;
    }

    // ---------------------------------------------------------------- Offgridtec
    static void offgridtec() {
        Proto p = find("Offgridtec / Topband / Wattstunde");
        Fake l = new Fake().chr("FFE0", "FFE4", Link.P_NOTIFY | Link.P_WRITE_NR);
        eq("ogt match ohne Hinweis", p.match(l), 1);
        l.mfr = 0xFFFF;
        l.adv = hex("02 01 06 03 03 E0 FF 05 FF FF FF 01 02");
        eq("ogt match mit Hersteller-ID FFFF + FFE0", p.match(l), 2);
        eq("ogt match ohne Dienst", p.match(new Fake()), 0);
        eq("ogt passiv", p.passive(), true);

        byte[] q = new byte[54];
        put32(q, 0, 13280);     // mV
        put32(q, 4, -2500);     // mA (entladen)
        put32(q, 8, 100000);    // mAh
        put16(q, 12, 12);       // Zyklen
        put16(q, 14, 87);       // SoC
        put16(q, 16, 2981);     // 25,0 °C
        q[18] = 0x04;
        q[20] = 0x20;           // Kurzschluss
        for (int k = 0; k < 4; k++) put16(q, 22 + 2 * k, 3320 + k);
        int sum = 0;
        StringBuilder f = new StringBuilder("m");
        for (byte b : q) {
            f.append(String.format("%02X", b));
            sum += b & 0xFF;
        }
        String good = f + String.format("%04X", sum & 0xFFFF) + "0000000\n";
        eq("ogt Rahmenlaenge", good.length(), 121);
        String bad = f + String.format("%04X", (sum + 1) & 0xFFFF) + "0000000\n";

        p.start(l);
        feed(p, l, "FFE4", asc("12AB" + bad), 20);
        eq("ogt falsche Pruefsumme -> ungueltig", p.d.valid, false);
        feed(p, l, "FFE4", asc(good), 20);
        eq("ogt gueltig", p.d.valid, true);
        near("ogt V", p.d.volt, 13.28);
        near("ogt A", p.d.amp, -2.5);
        near("ogt SoC", p.d.soc, 87);
        near("ogt Ah", p.d.fullAh, 100);
        eq("ogt Zyklen", p.d.cycles, 12);
        near("ogt Temp", p.d.temps[0], 25.0);
        eq("ogt Zellen", p.d.cells.length, 4);
        near("ogt Zelle 4", p.d.cells[3], 3.323);
        eq("ogt Alarm", p.d.alarm, "Schutzbits 0x04, Kurzschluss");
        p.poll(l);
        eq("ogt sendet nie", l.sent.size(), 0);
    }

    static void put16(byte[] b, int o, int v) {
        b[o] = (byte) v;
        b[o + 1] = (byte) (v >> 8);
    }

    static void put32(byte[] b, int o, int v) {
        put16(b, o, v);
        put16(b, o + 2, v >> 16);
    }

    // ---------------------------------------------------------------- SmartBat
    /** Geraet nachbilden: letzte Anfrage entschluesseln, Antwort (XOR Schluessel) in zwei Stuecken schicken. */
    static List<String> smartbatRun(Proto p, Fake l, int key, Map<String, String> regs) {
        List<String> asked = new ArrayList<>();
        int done = 0;
        for (int guard = 0; guard < 60 && done < l.raw.size(); guard++) {
            byte[] rq = l.raw.get(done++);
            StringBuilder t = new StringBuilder();
            for (byte b : rq) t.append((char) ((b ^ key) & 0xFF));
            asked.add(t.toString());
            String reg = t.substring(4, 6);
            String ans = regs.containsKey(reg) ? "+RD," + reg + regs.get(reg) + "\r\n" : "ERR\r\n";
            byte[] a = asc(ans);
            for (int i = 0; i < a.length; i++) a[i] ^= key;
            feed(p, l, "FFF4", a, 7);
        }
        return asked;
    }

    static void smartbat() {
        // Typ B: "B04711" -> 4711 = 0x1267 -> T[1]+T[2]+T[6]+T[7] = 5+4+1+6 = 16, + 8 = 0x18
        Proto p = find("SmartBat");
        Fake l = new Fake().chr("FFF0", "FFF4", Link.P_NOTIFY).chr("FFF0", "FFF6", Link.P_WRITE_NR);
        eq("sb match ohne Namen", p.match(l), 1);
        l.name = "SmartBat-B04711";
        eq("sb match mit Namen", p.match(l), 2);
        Map<String, String> r = new HashMap<>();
        r.put("09", "E033");      // 13280 mV
        r.put("0A", "3CF601");    // -2500 mA, Faktor 1
        r.put("0D", "57");        // 87 %
        r.put("08", "A50B");      // 2981 -> 25,0 °C
        r.put("17", "0C00");      // 12 Zyklen
        r.put("18", "10270A");    // 10000 x 10 mAh = 100 Ah
        r.put("3F", "F80C");
        r.put("3E", "F90C");
        r.put("3D", "FA0C");
        r.put("3C", "FB0C");      // 0x3B -> ERR = keine weitere Zelle
        p.start(l);
        eq("sb erste Anfrage", hx(l.raw.get(0)), hx(xor(asc("+R160902"), 0x18)));
        List<String> asked = smartbatRun(p, l, 0x18, r);
        eq("sb Anfragen", asked.toString(),
                "[+R160902, +R160A03, +R160D01, +R160802, +R161702, +R161803, +R163F02, +R163E02, +R163D02, +R163C02, +R163B02]");
        eq("sb gueltig", p.d.valid, true);
        near("sb V", p.d.volt, 13.28);
        near("sb A", p.d.amp, -2.5);
        near("sb SoC", p.d.soc, 87);
        near("sb Temp", p.d.temps[0], 25.0);
        eq("sb Zyklen", p.d.cycles, 12);
        near("sb Ah", p.d.fullAh, 100);
        eq("sb Zellen", p.d.cells.length, 4);
        near("sb Zelle 1", p.d.cells[0], 3.320);
        int n = l.raw.size();
        p.poll(l);
        eq("sb poll startet neuen Durchlauf", hx(l.raw.get(n)), hx(xor(asc("+R160902"), 0x18)));

        // keine Antwort: nach 3 Versuchen (je poll() einer) weiter zum naechsten Register
        Proto t = find("SmartBat");
        Fake lt = new Fake().chr("FFF0", "FFF4", Link.P_NOTIFY).chr("FFF0", "FFF6", Link.P_WRITE_NR);
        lt.name = "SmartBat-B04711";
        t.start(lt);
        for (int i = 0; i < 3; i++) {
            lt.now += 2000;
            t.poll(lt);
        }
        eq("sb Wiederholungen", lt.raw.size(), 4);
        eq("sb nach 3 Versuchen naechstes Register", hx(lt.raw.get(3)), hx(xor(asc("+R160A03"), 0x18)));
        eq("sb ohne Antwort ungueltig", t.d.valid, false);

        // Typ A: "A00123" -> 123 = 0x007b -> T[0]+T[0]+T[7]+T[11] = 2+2+6+2 = 12, + 5 = 0x11
        Proto a = find("SmartBat");
        Fake la = new Fake().chr("FFF0", "FFF4", Link.P_NOTIFY).chr("FFF0", "FFF6", Link.P_WRITE_NR);
        la.name = "SmartBat-A00123";
        Map<String, String> ra = new HashMap<>();
        ra.put("02", "5700");     // 87 %
        ra.put("0A", "000002");   // Faktor 2
        ra.put("08", "E033");     // 13280 mV
        ra.put("10", "E803");     // 1000 x 2 mA = +2 A
        ra.put("0C", "A50B");
        ra.put("2C", "0C00");
        ra.put("3C", "A08601");   // 34464 x 1 mAh
        a.start(la);
        List<String> askedA = smartbatRun(a, la, 0x11, ra);
        eq("sbA Anfragen", askedA.toString(), "[+RAA0202, +RAA0A03, +RAA0802, +RAA1002, +RAA0C02, +RAA2C02, +RAA3C03]");
        eq("sbA gueltig", a.d.valid, true);
        near("sbA V", a.d.volt, 13.28);
        near("sbA A", a.d.amp, 2.0);
        near("sbA SoC", a.d.soc, 87);
        near("sbA Ah", a.d.fullAh, 34.464);
    }

    static byte[] xor(byte[] b, int k) {
        for (int i = 0; i < b.length; i++) b[i] ^= k;
        return b;
    }

    // ---------------------------------------------------------------- WattCycle
    static byte[] wcAnswer(int head, int ver, int reg, byte[] data, boolean lowFirst) {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        o.write(head);
        o.write(ver);
        o.write(1);
        o.write(3);
        o.write(reg >> 8);
        o.write(reg);
        o.write(data.length >> 8);
        o.write(data.length);
        o.write(data, 0, data.length);
        byte[] b = o.toByteArray();
        int c = crc(b, b.length);
        o.write(lowFirst ? c : c >> 8);
        o.write(lowFirst ? c >> 8 : c);
        o.write(0x0D);
        return o.toByteArray();
    }

    static String wcReq(String body, boolean lowFirst) {
        byte[] b = hex(body);
        int c = crc(b, b.length);
        return "FFF2:" + hx(b) + (lowFirst ? String.format("%02X%02X", c & 0xFF, c >> 8) : String.format("%02X%02X", c >> 8, c & 0xFF)) + "0D";
    }

    static void wattcycle() {
        eq("CRC-Probe (Modbus 01 03 00 00 00 0A -> C5 CD)", String.format("%04X", crc(hex("01 03 00 00 00 0A"), 6)), "CDC5");
        byte[] d140 = hex("04 0CF8 0CF9 0CF7 0CFA" + "04 0BA4 0BAE 0B86 0B90" + "C07D 0530 0366 03E8 000C 03E8 0057 0063");
        byte[] d141 = hex("04 00 00 00 00 04 00 00 00 00 00 00 00 01 05 02 06 00 08 00 00 00 00 00");
        ByteArrayOutputStream s = new ByteArrayOutputStream();
        for (String x : new String[] {"V1.23", "WattCycle", "SN0001"}) {
            byte[] f = new byte[20];
            System.arraycopy(asc(x), 0, f, 0, x.length());
            s.write(f, 0, 20);
        }
        byte[] d146 = s.toByteArray();

        // A) Akku antwortet nur auf Kopf 1E mit Low-Byte zuerst (vierte Schreibart), altes Framing
        Proto p = find("WattCycle");
        Fake l = new Fake().chr("FFF0", "FFF1", Link.P_NOTIFY).chr("FFF0", "FFF2", Link.P_WRITE_NR)
                .chr("FFF0", "FFFA", Link.P_WRITE | Link.P_WRITE_NR);
        eq("wc match ohne Namen", p.match(l), 1);
        l.name = "WT-12345";
        eq("wc match Kuehlbox WT-", p.match(l), 1);
        l.name = "WT12100AH";
        eq("wc match WT…", p.match(l), 2);
        l.name = "";
        l.mfr = 0x5754;
        l.mfrData = hex("01 00");
        eq("wc match Kennung 5754 Hinweis 1", p.match(l), 2);
        l.mfrData = hex("02 00");
        eq("wc match Kennung 5754 Hinweis 2 (JBD)", p.match(l), 1);
        l.name = "XDZN_001";
        l.mfr = -1;
        p.start(l);
        eq("wc HiLink", l.sent.get(0), "FFFA!" + hx(asc("HiLink")));
        eq("wc Probe 1", l.sent.get(1), wcReq("7E 00 01 03 00 1E 00 00", false));
        for (int i = 0; i < 3; i++) {
            l.now += 2000;
            p.poll(l);
        }
        eq("wc Probe 2", l.sent.get(2), wcReq("1E 00 01 03 00 1E 00 00", false));
        eq("wc Probe 3", l.sent.get(3), wcReq("7E 00 01 03 00 1E 00 00", true));
        eq("wc Probe 4", l.sent.get(4), wcReq("1E 00 01 03 00 1E 00 00", true));
        feed(p, l, "FFF1", wcAnswer(0x1E, 0, 30, hex("00"), true), 20);
        eq("wc Register 140 alt", l.sent.get(5), wcReq("1E 00 01 03 00 8C 00 00", true));
        byte[] a140 = wcAnswer(0x1E, 0, 140, d140, true);
        byte[] broken = a140.clone();
        broken[12] ^= 1;
        feed(p, l, "FFF1", broken, 20);
        eq("wc falsche CRC -> ungueltig", p.d.valid, false);
        l.now += 2000;
        p.poll(l);   // Zeitueberschreitung -> andere Rahmenart
        eq("wc andere Rahmenart", l.sent.get(6), wcReq("1E 01 01 03 00 8C 00 00 00 05 01 00 20 00 20", true));
        feed(p, l, "FFF1", a140, 20);
        eq("wc gueltig", p.d.valid, true);
        near("wc V", p.d.volt, 13.28);
        near("wc A", p.d.amp, -12.5);
        near("wc SoC", p.d.soc, 87);
        near("wc Rest", p.d.remAh, 87.0);
        near("wc Nenn", p.d.fullAh, 100.0);
        eq("wc Zyklen", p.d.cycles, 12);
        eq("wc Zellen", p.d.cells.length, 4);
        near("wc Zelle 2", p.d.cells[1], 3.321);
        eq("wc Temps", p.d.temps.length, 2);
        near("wc Temp 1", p.d.temps[0], 22.0);
        eq("wc SoH", p.d.extra.get("Gesundheit"), "99\u202F%");
        eq("wc Register 141 (neues Framing, weil die andere Rahmenart antwortete)", l.sent.get(7),
                wcReq("1E 01 01 03 00 8D 00 00 00 05 01 00 20 00 20", true));
        feed(p, l, "FFF1", wcAnswer(0x1E, 1, 141, d141, true), 20);
        eq("wc Laden an", p.d.chgOn, 1);
        eq("wc Entladen an", p.d.disOn, 1);
        eq("wc Alarm", p.d.alarm, "Schutz Spannung/Strom 0x05, Schutz Temperatur 0x02, Fehler 0x08");
        eq("wc Register 146", l.sent.get(8), wcReq("1E 01 01 03 00 92 00 00 00 00", true));
        feed(p, l, "FFF1", wcAnswer(0x1E, 1, 146, d146, true), 20);
        eq("wc Firmware", p.d.extra.get("Firmware"), "V1.23");
        eq("wc Seriennummer", p.d.extra.get("Seriennummer"), "SN0001");
        l.now += 2000;
        p.poll(l);
        eq("wc naechster Durchlauf", l.sent.get(9), wcReq("1E 01 01 03 00 8C 00 00 00 05 01 00 20 00 20", true));
        eq("wc Anzahl Schreibvorgaenge", l.sent.size(), 10);

        // B) App-Schreibart (7E, High-Byte zuerst), Register 30 meldet Verbindungsmodus + VERSION 1 -> neues Framing
        Proto n = find("WattCycle");
        Fake ln = new Fake().chr("FFF0", "FFF1", Link.P_NOTIFY).chr("FFF0", "FFF2", Link.P_WRITE_NR);
        n.start(ln);
        eq("wcB ohne FFFA: Hinweis", ln.logs.size(), 1);
        feed(n, ln, "FFF1", wcAnswer(0x7E, 1, 30, hex("01 02 00 00"), false), 20);
        eq("wcB Register 140 neu", ln.sent.get(1), wcReq("7E 01 01 03 00 8C 00 00 00 05 01 00 20 00 20", false));
        feed(n, ln, "FFF1", wcAnswer(0x7E, 1, 140, d140, false), 5);
        eq("wcB gueltig", n.d.valid, true);
        near("wcB V", n.d.volt, 13.28);
    }

    // ---------------------------------------------------------------- ECTIVE
    static void ective() {
        Proto p = find("ECTIVE / Olys / Antarion Solar");
        Fake l = new Fake().chr("18F0", "2AF0", Link.P_NOTIFY).chr("18F0", "2AF1", Link.P_WRITE_NR);
        eq("ec match", p.match(l), 1);
        l.name = "Solar regulator";
        eq("ec match Name", p.match(l), 2);
        p.start(l);
        eq("ec Abfrage", l.sent.get(0), "2AF1:" + hx(asc("OK")));
        //           A   V   W   Ah    Wh     PV  Z  Alarm L A   V   W
        String f = "125" + "134" + "180" + "00321" + "004567" + "215" + "00" + "0100" + "1" + "023" + "133" + "030";
        eq("ec Rahmenlaenge", f.length(), 39);
        feed(p, l, "2AF0", asc(f.substring(0, 20)), 20);
        eq("ec halb -> ungueltig", p.d.valid, false);
        feed(p, l, "2AF0", asc(f.substring(20)), 20);
        eq("ec gueltig", p.d.valid, true);
        near("ec V", p.d.volt, 13.4);
        near("ec A", p.d.amp, 12.5);
        eq("ec PV-Leistung", p.d.extra.get("PV-Leistung"), "180\u202FW");
        eq("ec PV-Spannung", p.d.extra.get("PV-Spannung"), "21,5\u202FV");
        eq("ec Ertrag", p.d.extra.get("Ertrag gesamt"), "4567\u202FWh");
        eq("ec Laden", p.d.extra.get("Laden"), "lädt");
        eq("ec Alarm", p.d.alarm, "Batterie Überspannung");
        p.poll(l);
        eq("ec poll fragt erneut", l.sent.size(), 2);
    }

    // ---------------------------------------------------------------- intAct
    static void intact() {
        Proto p = find("intAct Battery-Guard");
        Fake l = new Fake().chr("1814", "2A53", Link.P_NOTIFY);
        eq("ia match", p.match(l), 1);
        l.name = "BLE-VoltageCheck";
        eq("ia match Name", p.match(l), 2);
        p.start(l);
        p.onData("2A53", hex("00 F0"), l);
        eq("ia zu kurz -> ungueltig", p.d.valid, false);
        p.onData("2A53", hex("00 F0 2E"), l);   // Beispiel aus wiki/Akku-Intact.md: 12,016 V
        eq("ia gueltig", p.d.valid, true);
        near("ia V", p.d.volt, 12.016);
        near("ia SoC", p.d.soc, 24);
        eq("ia Zustand", p.d.extra.get("Zustand"), "tiefentladen (12\u202FV)");
        eq("ia sendet nie", l.sent.size(), 0);
    }

    // ---------------------------------------------------------------- CTEK
    static void ctek() throws Exception {
        String svc = "812ca8ed-a177-4d74-aefa-70098c5416af", un = "a1d67c01-fe3f-01bf-7d49-7dbdc43b02a6";
        String vo = "631994f8-fd2e-48bf-af8f-e86320e17d94", te = "b5634099-97c4-4f37-adf3-771246e77754";
        Proto p = find("CTEK Battery Sense");
        Fake l = new Fake().chr(svc, un, Link.P_WRITE).chr(svc, vo, Link.P_READ).chr(svc, te, Link.P_READ);
        eq("ct match", p.match(l), 1);
        l.adv = hex("02 01 06 11 07 AF 16 54 8C 09 70 FA AE 74 4D 77 A1 ED A8 2C 81");
        eq("ct match beworbener Dienst", p.match(l), 2);
        p.start(l);
        eq("ct ohne Code: nichts gesendet", l.sent.size(), 0);
        eq("ct ohne Code: Hinweis", l.logs.size(), 1);
        p.onData(vo, hex("00 64"), l);
        eq("ct ohne Code ungueltig", p.d.valid, false);

        l.code = "123 4567 8901";   // 11 Zeichen -> "40149" davor
        MessageDigest md = MessageDigest.getInstance("MD5");
        md.update(hex("E1 DA 71 95 EC ED 40 E4 BC 16 55 9E 9D E7 3B A4"));
        md.update(asc("4014912345678901"));
        p.poll(l);
        eq("ct Freischalten", l.sent.get(0), "a1d67c01!" + hx(md.digest()));
        eq("ct liest Spannung", l.sent.get(1), "631994f8?");
        eq("ct liest Temperatur", l.sent.get(2), "b5634099?");
        p.onData(vo, hex("00 64"), l);   // 25600 / 2048 = 12,5 V
        p.onData(te, hex("D5"), l);      // -43 / 2 = -21,5 °C
        eq("ct gueltig", p.d.valid, true);
        near("ct V", p.d.volt, 12.5);
        near("ct Temp", p.d.temps[0], -21.5);
        near("ct SoC", p.d.soc, 74);
        p.poll(l);
        eq("ct poll liest nur", l.sent.subList(3, l.sent.size()).toString(), "[631994f8?, b5634099?]");
    }

    // ---------------------------------------------------------------- Büttner
    static void buettner() {
        String b = "-0000-1000-8000-008025000000";
        String wr = "00000001" + b, nt = "00000002" + b, crd = "00000003" + b, ci = "00000004" + b, mw = "00000009" + b, mi = "0000000a" + b;
        Proto p = find("Büttner / Dometic (Bluetooth)");
        Fake l = new Fake().chr("FEFB", wr, Link.P_WRITE_NR).chr("FEFB", nt, Link.P_NOTIFY).chr("FEFB", crd, Link.P_WRITE)
                .chr("FEFB", ci, Link.P_INDICATE).chr("FEFB", mw, Link.P_WRITE).chr("FEFB", mi, Link.P_INDICATE);
        eq("bu match", p.match(l), 1);
        l.mfr = 0x0845;
        l.mfrData = hex("14 85 00");
        eq("bu match Hersteller 0845 + 14 85", p.match(l), 2);
        l.code = "ABCDEFGHIJKLMNO";
        p.onData(ci, hex("10"), l);   // Kredite schon vor start(): bleiben erhalten
        p.start(l);
        eq("bu Kredite geben", l.sent.get(0), "00000003!FF");
        p.onData(mi, hex("F4 00"), l);
        eq("bu MTU zurueck", l.sent.get(1), "00000009!F400");
        eq("bu vor 700 ms keine Anmeldung", l.sent.size(), 2);
        l.now += 800;
        p.poll(l);
        eq("bu AEN Teil 1", l.sent.get(2), "00000001:" + hx(asc("APP+AEN=ABCDEFGHIJKL")));
        eq("bu AEN Teil 2", l.sent.get(3), "00000001:" + hx(asc("MNO")));
        p.onData(nt, asc("MST+AEN"), l);
        eq("bu NET", l.sent.get(4), "00000001:" + hx(asc("APP+NET")));
        l.now += 400;
        p.poll(l);
        eq("bu RDN", l.sent.get(5), "00000001:" + hx(asc("APP+RDN=1")));
        eq("bu noch ungueltig", p.d.valid, false);
        p.onData(nt, hex("23 81 00 02 05 30 00 10"), l);   // andere Familie: nicht ausgewertet
        eq("bu fremde Familie ungueltig", p.d.valid, false);
        p.onData(nt, hex("23 85 00 02 05 30 80 FA" + "23 85 00 0B 57 00 00 00"), l);   // 13,28 V, -2,50 A; 87 %
        p.onData(nt, hex("23 85 00 56 0C F8 0C F9" + "23 85 00 57 0C FA FF FF"), l);
        p.onData(nt, hex("23 85 00 0C 02 EE 00 00"), l);   // 25,0 °C (traege)
        p.onData(nt, hex("23 85 00 14 4C 4D FF 00"), l);   // 26 / 27 °C
        p.onData(nt, hex("23 85 00 0C 02 EE 00 00"), l);   // gilt nach Typ 14 nicht mehr
        p.onData(nt, hex("23 85 00 07 00 00 00 64" + "23 85 00 60 40 02 00 00"), l);
        eq("bu gueltig", p.d.valid, true);
        near("bu V", p.d.volt, 13.28);
        near("bu A", p.d.amp, -2.5);
        near("bu SoC", p.d.soc, 87);
        near("bu Ah", p.d.fullAh, 100);
        eq("bu Zellen", p.d.cells.length, 4);
        near("bu Zelle 3", p.d.cells[2], 3.322);
        near("bu Zelle 4 (FFFF = unbekannt)", p.d.cells[3], 0);
        eq("bu Temps", p.d.temps.length, 2);
        near("bu Temp 1", p.d.temps[0], 26);
        eq("bu Zustand", p.d.extra.get("Zustand"), "Ein, Ladebooster aktiv");
        int n = l.sent.size();
        l.now += 8100;
        p.poll(l);
        eq("bu Wachhalten", l.sent.get(n), "00000001:" + hx(asc("APP+NET")));

        // ohne Token: nur Kredite, Hinweis, kein APP+AEN
        Proto q = find("Büttner / Dometic (Bluetooth)");
        Fake lq = new Fake().chr("FEFB", wr, Link.P_WRITE_NR).chr("FEFB", nt, Link.P_NOTIFY).chr("FEFB", crd, Link.P_WRITE)
                .chr("FEFB", ci, Link.P_INDICATE);
        q.start(lq);
        q.onData(ci, hex("10"), lq);
        lq.now += 2000;
        q.poll(lq);
        eq("bu ohne Token: nur Kredite", lq.sent.toString(), "[00000003!FF]");
        eq("bu ohne Token: Hinweis", lq.logs.size(), 1);
    }

    // ---------------------------------------------------------------- Liontron
    static void liontron() {
        byte[] p = new byte[27];
        p[2] = 0x40;                      // eigene PIN, kein Schutz
        p[3] = 0x02;                      // Zelle zu tief
        int vr = (1328 << 3) | 0x03;      // 13,28 V, Laden + Entladen erlaubt
        p[4] = (byte) (vr >> 8);
        p[5] = (byte) vr;
        int cur = 32767 - 250;            // -2,50 A
        p[6] = (byte) (cur >> 8);
        p[7] = (byte) cur;
        p[8] = (byte) (8700 >> 8);
        p[9] = (byte) 8700;
        p[10] = (byte) (10000 >> 8);
        p[11] = (byte) 10000;
        p[12] = (byte) (87 << 1);
        p[13] = (byte) (27 << 3 | 3);     // 4 Zellen
        p[14] = 0;
        p[15] = (byte) (12 << 2);         // 12 Zyklen
        for (int i = 0; i < 4; i++) p[17 + i] = (byte) (182 + i);   // 3320 mV + 10 mV je Zelle
        p[25] = 5;
        p[26] = 0x21;
        String adv = "02 01 06" + " 1E FF 11 02 " + hx(p) + " 06 16 2A 26 41 01 02";
        BatData d = Liontron.fromAdv("LIONTRON", hex(adv));
        eq("lt erkannt", d != null, true);
        if (d != null) {
            near("lt V", d.volt, 13.28);
            near("lt A", d.amp, -2.5);
            near("lt SoC", d.soc, 87);
            near("lt Rest", d.remAh, 87);
            near("lt Nenn", d.fullAh, 100);
            eq("lt Zyklen", d.cycles, 12);
            eq("lt Zellen", d.cells.length, 4);
            near("lt Zelle 2", d.cells[1], 3.33);
            eq("lt Laden", d.chgOn, 1);
            eq("lt Entladen", d.disOn, 1);
            eq("lt Alarm", d.alarm, "Zelle zu tief");
            eq("lt PIN", d.extra.get("PIN"), "eigene");
            eq("lt Firmware", d.extra.get("Firmware"), "A 1.2");
        }
        eq("lt fremde Hersteller-ID", Liontron.fromAdv("", hex("02 01 06 1E FF 4C 00 " + hx(p))), null);
        p[12] = (byte) (120 << 1);
        eq("lt unplausibel (SoC 120)", Liontron.fromAdv("", hex("1E FF 11 02 " + hx(p))), null);
        eq("lt leer", Liontron.fromAdv("", new byte[0]), null);
    }

    public static void main(String[] a) throws Exception {
        eq("Anzahl Protokolle", ProtosC.list().size(), 7);
        offgridtec();
        smartbat();
        wattcycle();
        ective();
        intact();
        ctek();
        buettner();
        liontron();
        System.out.println(fails == 0 ? "OK – " + checks + " Pruefungen bestanden" : fails + " von " + checks + " Pruefungen FEHLGESCHLAGEN");
        if (fails != 0) System.exit(1);
    }
}
