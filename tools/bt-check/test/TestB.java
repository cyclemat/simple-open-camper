import de.simpleopencamper.btcheck.proto.*;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * Pruefung der Gruppe B (Super B, Power Quarry, Renogy, Eco-Worthy, Vatrer, TBS) am PC: selbst gebaute Rahmen mit
 * gueltiger Pruefsumme in Stuecken einspeisen, Werte pruefen, gesendete Anfragen mit der Firmware vergleichen.
 * Die Rahmen sind NICHT von echten Geraeten.
 */
public class TestB {
    static int fails = 0, checks = 0;

    static class Fake implements Link {
        String name = "", mac = "AA:BB:CC:DD:EE:FF";
        int mfr = -1;
        byte[] mfrData = new byte[0];
        long t = 1000;
        boolean quiet;
        final Map<String, Integer> props = new HashMap<>();
        final List<String> sent = new ArrayList<>();   // "CHR:HEX"
        final List<String> reads = new ArrayList<>();

        Fake chr(String svc, String c, int p) {
            props.put(svc + "|" + c, p);
            return this;
        }

        public String name() { return name; }
        public String mac() { return mac; }
        public byte[] adv() { return new byte[0]; }
        public int mfrId() { return mfr; }
        public byte[] mfrData() { return mfrData; }
        public boolean hasService(String svc) {
            for (String k : props.keySet()) if (k.startsWith(svc + "|")) return true;
            return false;
        }
        public int props(String svc, String c) {
            Integer p = props.get(svc + "|" + c);
            return p == null ? 0 : p;
        }
        public void write(String svc, String c, byte[] d) { sent.add(c + ":" + hx(d)); }
        public void writeResp(String svc, String c, byte[] d) { sent.add(c + ":" + hx(d)); }
        public void read(String svc, String c) { reads.add(c); }
        public void log(String s) { if (!quiet) System.out.println("      log: " + s); }
        public long now() { return t; }
        public String userCode() { return ""; }

        /** Naechste gesendete Anfrage holen ("" wenn keine). */
        String take() {
            return sent.isEmpty() ? "" : sent.remove(0);
        }
    }

    static String hx(byte[] b) {
        StringBuilder s = new StringBuilder();
        for (byte x : b) s.append(String.format("%02X", x & 0xFF));
        return s.toString();
    }

    static byte[] bytes(String s) {
        s = s.replace(" ", "");
        byte[] b = new byte[s.length() / 2];
        for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
        return b;
    }

    static void eq(String what, Object got, Object want) {
        checks++;
        if (!String.valueOf(got).equals(String.valueOf(want))) {
            fails++;
            System.out.println("  FEHLER " + what + ": ist " + got + ", soll " + want);
        }
    }

    static void near(String what, double got, double want) {
        checks++;
        if (Double.isNaN(got) || Math.abs(got - want) > 1e-3) {
            fails++;
            System.out.println("  FEHLER " + what + ": ist " + got + ", soll " + want);
        }
    }

    /** Eigene CRC-16/Modbus (unabhaengig von Proto.crc16). */
    static int crc(byte[] b, int n) {
        int c = 0xFFFF;
        for (int i = 0; i < n; i++) {
            c ^= b[i] & 0xFF;
            for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? (c >> 1) ^ 0xA001 : c >> 1;
        }
        return c;
    }

    static byte[] withCrc(byte[] b) {
        byte[] o = java.util.Arrays.copyOf(b, b.length + 2);
        int c = crc(b, b.length);
        o[b.length] = (byte) c;
        o[b.length + 1] = (byte) (c >> 8);
        return o;
    }

    static String mbReq(int dev, int reg, int cnt) {
        return hx(withCrc(new byte[] {(byte) dev, 3, (byte) (reg >> 8), (byte) reg, (byte) (cnt >> 8), (byte) cnt}));
    }

    static byte[] mbResp(int dev, byte[] data) {
        byte[] b = new byte[3 + data.length];
        b[0] = (byte) dev;
        b[1] = 3;
        b[2] = (byte) data.length;
        System.arraycopy(data, 0, b, 3, data.length);
        return withCrc(b);
    }

    static void put16(byte[] b, int i, int v) {
        b[i] = (byte) (v >> 8);
        b[i + 1] = (byte) v;
    }

    static void put32(byte[] b, int i, long v) {
        put16(b, i, (int) (v >> 16));
        put16(b, i + 2, (int) v);
    }

    /** In Stuecken (wie Notify-Pakete) einspeisen. */
    static void feed(Proto p, Fake l, String chr, byte[] b, int chunk) {
        for (int o = 0; o < b.length; o += chunk)
            p.onData(chr, java.util.Arrays.copyOfRange(b, o, Math.min(b.length, o + chunk)), l);
    }

    static final int RN = Link.P_READ | Link.P_NOTIFY, WR = Link.P_WRITE | Link.P_WRITE_NR;

    // ------------------------------------------------------------------ Super B
    static void superB() {
        System.out.println("Super B (alt)");
        String svc = "74b9c2d1-dc6d-42cf-a2e9-7398b8fc2e70", st = "6edadbe4-4f53-4a5a-96ed-02f93db93790",
            rpc = "93618162-0634-49ad-8510-798a91645056";
        Fake l = new Fake().chr(svc, st, RN).chr(svc, rpc, WR | Link.P_NOTIFY).chr("180A", "2A24", Link.P_READ);
        Proto p = new SuperB();
        eq("match ohne Name", p.match(l), 1);
        l.name = "Epsilon 12V100";
        eq("match mit Name", p.match(l), 2);
        eq("match ohne Dienst", p.match(new Fake()), 0);
        p.start(l);
        eq("Konsole zuruecksetzen", l.take(), rpc + ":0A");
        eq("Entsperren", l.take(), rpc + ":" + hx("SuperB\n".getBytes(StandardCharsets.US_ASCII)));
        eq("liest Modell", l.reads.toString(), "[2A24]");
        p.onData(rpc, "OK\r\n".getBytes(StandardCharsets.US_ASCII), l);
        p.onData("2A24", "Epsilon 100\0".getBytes(StandardCharsets.US_ASCII), l);
        byte[] f = new byte[16];
        f[1] = 0x35;
        f[2] = 87;
        f[3] = 99;
        put32(f, 4, 3600);
        put32(f, 8, Float.floatToIntBits(-5.5f));
        put32(f, 12, Float.floatToIntBits(13.3f));
        eq("vorher ungueltig", p.d.valid, false);
        p.onData(st, java.util.Arrays.copyOf(f, 10), l);   // zu kurz
        eq("kurzes Paket verworfen", p.d.valid, false);
        p.onData(st, f, l);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.3);
        near("Strom", p.d.amp, -5.5);
        near("SoC", p.d.soc, 87);
        eq("Laden erlaubt", p.d.chgOn, 1);
        eq("Entladen erlaubt", p.d.disOn, 1);
        eq("Alarm", p.d.alarm, "");
        eq("Modell", p.d.extra.get("Modell"), "Epsilon 100");
        eq("SoH", p.d.extra.get("Gesundheit (SoH)"), "99\u202F%");
        eq("Restzeit", p.d.extra.get("Restzeit"), "1:00\u202Fh");
        p.poll(l);
        eq("poll sendet nichts", l.take(), "");
    }

    static void superB2() {
        System.out.println("Super B Epsilon V2");
        String svc = "cf9ccdf7-eee9-43ce-87a5-82b54af5324e", rxtx = "cf9ccdfa-eee9-43ce-87a5-82b54af5324e",
            nch = "e0fef453-9d2b-4005-a1e3-69fe1102b436";
        Fake l = new Fake().chr(svc, rxtx, WR | Link.P_NOTIFY).chr("e0fef452-9d2b-4005-a1e3-69fe1102b436", nch, Link.P_NOTIFY)
            .chr("180F", "2A19", RN);
        Proto p = new SuperB2();
        eq("match", p.match(l), 1);
        l.mfr = 0x50BE;
        eq("match Hersteller-ID", p.match(l), 2);
        p.start(l);
        eq("Anfrage", l.take(), rxtx + ":215400");
        eq("liest Batteriestand", l.reads.toString(), "[2A19]");
        p.onData("2A19", new byte[] {77}, l);
        near("SoC aus 2A19", p.d.soc, 77);
        eq("noch ungueltig", p.d.valid, false);
        byte[] f = new byte[24];
        f[0] = 2;
        put32(f, 6, -1500);
        put16(f, 10, 13250);
        put16(f, 14, 0x0963);   // aus dem Firmware-Kommentar: 0x0963 = 24,03 Grad
        p.onData(nch, f, l);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.25);
        near("Strom", p.d.amp, -1.5);
        near("Temperatur", p.d.temps[0], 24.03);
        byte[] g = new byte[24];
        g[1] = 80;
        g[18] = 12;
        g[19] = 98;
        put32(g, 20, 0xFFFFFFFFL);
        p.onData(rxtx, g, l);
        near("SoC", p.d.soc, 80);
        eq("Zyklen", p.d.cycles, 12);
        eq("keine Restzeit", p.d.extra.get("Restzeit"), null);
        p.onData(nch, new byte[23], l);   // falsche Laenge
        l.t += 2000;
        p.poll(l);
        eq("poll nach 2 s still", l.take(), "");
        l.t += 9000;
        p.poll(l);
        eq("poll nach 10 s", l.take(), rxtx + ":215400");
    }

    // ------------------------------------------------------------------ Power Quarry
    static byte[] pqHex(int cmd, byte[] data, boolean app) {
        byte[] b = new byte[data.length + 7];
        b[0] = (byte) 0xAA;
        b[1] = 0x55;
        b[2] = (byte) cmd;
        b[3] = (byte) data.length;
        System.arraycopy(data, 0, b, 4, data.length);
        int s = cmd + data.length;
        for (byte x : data) s += x & 0xFF;
        b[4 + data.length] = (byte) s;
        b[5 + data.length] = (byte) (app ? 0x0A : 0x0D);
        b[6 + data.length] = (byte) (app ? 0x0D : 0x0A);
        return b;
    }

    static String pqAsk(int cmd) {
        return "FFE9:" + hx(new byte[] {(byte) 0xAA, 0x55, (byte) cmd, 0, (byte) cmd, 0x0A, 0x0D});
    }

    static void powerQuarryHex() {
        System.out.println("Power Quarry binaer");
        Fake l = new Fake().chr("FFE5", "FFE9", WR).chr("FFE0", "FFE4", Link.P_NOTIFY);
        Proto p = new PowerQuarry(false), a = new PowerQuarry(true);
        eq("match ohne Name", p.match(l), 1);
        l.name = "1412345678";   // Code 14 = VB037, 10 Zeichen
        eq("match binaer", p.match(l), 2);
        eq("match ASCII bei Binaer-Namen", a.match(l), 1);
        p.start(l);
        eq("Abfrage 15", l.take(), pqAsk(0x15));
        feed(p, l, "FFE4", pqHex(0x15, bytes("87 00 2A 00"), false), 5);
        eq("Abfrage 0A", l.take(), pqAsk(0x0A));
        near("Kapazitaet", p.d.fullAh, 135);
        eq("Zyklen", p.d.cycles, 42);
        feed(p, l, "FFE4", pqHex(0x0A, bytes("62 02"), false), 20);
        eq("Abfrage 0B", l.take(), pqAsk(0x0B));
        eq("noch ungueltig", p.d.valid, false);
        byte[] bad = pqHex(0x0B, bytes("E8 33 00 00 18 FC FF FF"), false);
        bad[6] ^= 1;   // Pruefsumme stimmt nicht
        feed(p, l, "FFE4", bad, 20);
        eq("falsche Summe verworfen", p.d.valid, false);
        eq("keine neue Abfrage", l.take(), "");
        l.t += 2000;
        p.poll(l);   // Antwort blieb aus -> naechster Schritt
        eq("weiter mit 09", l.take(), pqAsk(0x09));
        feed(p, l, "FFE4", pqHex(0x09, bytes("17 00"), true), 20);
        eq("Abfrage 05", l.take(), pqAsk(0x05));
        feed(p, l, "FFE4", pqHex(0x05, bytes("E4 0C E5 0C E6 0C E7 0C 00 00"), false), 7);
        eq("Abfrage 21 (06..08 ausgelassen)", l.take(), pqAsk(0x21));
        feed(p, l, "FFE4", pqHex(0x21, bytes("00 00 00 00"), false), 20);
        eq("Durchlauf zu Ende", l.take(), "");
        eq("Zellen", p.d.cells.length, 4);
        near("Zelle 4", p.d.cells[3], 3.303);
        near("Temperatur", p.d.temps[0], 23);
        // zweiter Durchlauf: diesmal mit Spannung/Strom
        l.t += 2000;
        p.poll(l);
        eq("neuer Durchlauf", l.take(), pqAsk(0x15));
        feed(p, l, "FFE4", pqHex(0x15, bytes("87 00 2A 00"), false), 20);
        l.take();
        feed(p, l, "FFE4", pqHex(0x0A, bytes("62 02"), false), 20);
        l.take();
        feed(p, l, "FFE4", pqHex(0x0B, bytes("E8 33 00 00 18 FC FF FF"), false), 6);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.288);
        near("Strom", p.d.amp, -1.0);
        near("SoC", p.d.soc, 98);
        eq("Modell", p.d.extra.get("Modell"), "VB037 (135\u202FAh, 4 Zellen)");
    }

    static void powerQuarryAscii() {
        System.out.println("Power Quarry ASCII");
        Fake l = new Fake().chr("FFE5", "FFE9", WR).chr("FFE0", "FFE4", Link.P_NOTIFY);
        l.name = "VB032-0001";
        l.mfr = 0x4243;   // "CB"
        l.mfrData = new byte[] {'T', '^', 2, 0};
        Proto p = new PowerQuarry(true);
        eq("match ASCII", p.match(l), 2);
        eq("match binaer bei CBT^-Daten", new PowerQuarry(false).match(l), 1);
        p.start(l);
        eq("Anfrage", l.take(), "FFE9:" + hx("~11014642E00201FD35\r".getBytes(StandardCharsets.US_ASCII)));
        // INFO: 4 Zellen, 1 MOS- und 2 Zellfuehler
        ByteArrayOutputStream info = new ByteArrayOutputStream();
        info.write(4);
        for (int mv : new int[] {3301, 3302, 3303, 3304}) { info.write(mv >> 8); info.write(mv); }
        info.write(0x12);
        info.write(0); info.write(250);          // MOS 25,0
        info.write(0); info.write(215);          // 21,5
        info.write(0); info.write(220);          // 22,0
        info.write(0xFF); info.write(0xCE);      // -5,0 A
        info.write(0); info.write(132);          // 13,2 V
        info.write(0); info.write(76);           // 76 %
        info.write(0);
        info.write(0); info.write(17);           // 17 Zyklen
        for (int i = 0; i < 12; i++) info.write(0);
        byte[] in = info.toByteArray();
        String body = "11014600" + String.format("%04X", in.length * 2) + hx(in);
        int sum = 0;
        for (char c : body.toCharArray()) sum += c;
        String frame = "~" + body + String.format("%04X", (-sum) & 0xFFFF) + "\r";
        byte[] fb = frame.getBytes(StandardCharsets.US_ASCII);
        byte[] bad = fb.clone();
        bad[20] = (byte) (bad[20] == '0' ? '1' : '0');
        feed(p, l, "FFE4", bad, 20);
        eq("falsche Summe verworfen", p.d.valid, false);
        l.t += 2000;
        p.poll(l);
        l.take();
        feed(p, l, "FFE4", fb, 20);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.2);
        near("Strom", p.d.amp, -5.0);
        near("SoC", p.d.soc, 76);
        eq("Zyklen", p.d.cycles, 17);
        eq("Zellen", p.d.cells.length, 4);
        near("Zelle 3", p.d.cells[2], 3.303);
        eq("Temperaturen", p.d.temps.length, 2);
        near("Temperatur 2", p.d.temps[1], 22.0);
    }

    // ------------------------------------------------------------------ Renogy
    static Fake renogyLink() {
        return new Fake().chr("FFF0", "FFF1", RN).chr("FFD0", "FFD1", WR);
    }

    static byte[] rn13b2(int rawA) {
        byte[] v = new byte[14];
        put16(v, 0, rawA);
        put16(v, 2, 132);
        put32(v, 4, 50000);
        put32(v, 8, 100000);
        put16(v, 12, 42);
        return v;
    }

    static void renogy() {
        System.out.println("Renogy Akku (0x30)");
        Fake l = renogyLink();
        Proto p = new Renogy(false), pro = new Renogy(true);
        eq("match ohne Name", p.match(l), 1);
        l.name = "BT-TH-BATT1234";
        eq("match Akku", p.match(l), 2);
        eq("match Pro bei BT-TH-BATT", pro.match(l), 1);
        l.name = "RNGRBP12100";
        eq("match Pro", pro.match(l), 2);
        l.name = "";
        l.mfr = 0xE14C;
        eq("match Pro ueber Hersteller-ID", pro.match(l), 2);
        p.start(l);
        eq("Abfrage 13B2", l.take(), "FFD1:" + mbReq(0x30, 0x13B2, 7));
        byte[] r = mbResp(0x30, rn13b2(-250));
        byte[] bad = r.clone();
        bad[5] ^= 0x10;
        feed(p, l, "FFF1", bad, 20);
        eq("falsche CRC verworfen", p.d.valid, false);
        l.t += 3000;
        p.poll(l);
        eq("erneut 13B2 (gleiche Adresse)", l.take(), "FFD1:" + mbReq(0x30, 0x13B2, 7));
        feed(p, l, "FFF1", r, 20);
        eq("gueltig", p.d.valid, true);
        near("Strom 0,01 A", p.d.amp, -2.5);
        near("Spannung", p.d.volt, 13.2);
        near("SoC", p.d.soc, 50);
        near("Rest-Ah", p.d.remAh, 50);
        near("Voll-Ah", p.d.fullAh, 100);
        eq("Zyklen", p.d.cycles, 42);
        eq("Abfrage Modell", l.take(), "FFD1:" + mbReq(0x30, 0x1402, 8));
        feed(p, l, "FFF1", mbResp(0x30, "RBT12100LFP-BT\0\0".getBytes(StandardCharsets.US_ASCII)), 20);
        eq("Modell", p.d.extra.get("Modell"), "Renogy RBT12100LFP-BT");
        near("Strom nach Modell 0,1 A", p.d.amp, -25.0);
        eq("Abfrage Zellen", l.take(), "FFD1:" + mbReq(0x30, 0x1388, 0x22));
        byte[] c = new byte[68];
        put16(c, 0, 4);
        for (int k = 0; k < 4; k++) put16(c, 2 + 2 * k, 33 + (k == 2 ? 1 : 0));
        put16(c, 34, 2);
        put16(c, 36, 215);
        put16(c, 38, 0xFFF6);   // -1,0
        feed(p, l, "FFF1", mbResp(0x30, c), 20);
        eq("Zellen", p.d.cells.length, 4);
        near("Zelle 3", p.d.cells[2], 3.4);
        near("Temperatur 1", p.d.temps[0], 21.5);
        near("Temperatur 2", p.d.temps[1], -1.0);
        eq("Abfrage Alarme", l.take(), "FFD1:" + mbReq(0x30, 0x13EC, 8));
        byte[] al = new byte[16];
        al[13] = 0x06;
        feed(p, l, "FFF1", mbResp(0x30, al), 20);
        eq("Laden an", p.d.chgOn, 1);
        eq("Entladen an", p.d.disOn, 1);
        eq("kein Alarm", p.d.alarm, "");
        eq("Durchlauf zu Ende", l.take(), "");
        l.t += 2000;
        p.poll(l);
        eq("zweiter Durchlauf", l.take(), "FFD1:" + mbReq(0x30, 0x13B2, 7));
        feed(p, l, "FFF1", r, 20);
        eq("Modell nicht erneut", l.take(), "FFD1:" + mbReq(0x30, 0x1388, 0x22));
        al[2] = 0x40;
        al[13] = 0x02;
        l.t += 3000;
        p.poll(l);
        l.take();
        feed(p, l, "FFF1", mbResp(0x30, al), 20);
        eq("Entladen aus", p.d.disOn, 0);
        eq("Alarm gesetzt", p.d.alarm.isEmpty(), false);

        System.out.println("Renogy Pro (0xFF) und Adresswechsel");
        Fake l2 = renogyLink();
        pro.start(l2);
        eq("Abfrage 13B2 an FF", l2.take(), "FFD1:" + mbReq(0xFF, 0x13B2, 7));
        feed(pro, l2, "FFF1", mbResp(0x01, rn13b2(55)), 20);   // antwortet mit eigener Adresse
        near("Strom 0,1 A", pro.d.amp, 5.5);
        eq("Abfrage Modell", l2.take(), "FFD1:" + mbReq(0xFF, 0x1402, 8));
        feed(pro, l2, "FFF1", withCrc(bytes("01 83 02")), 20);   // Register unbekannt
        eq("weiter mit Zellen", l2.take(), "FFD1:" + mbReq(0xFF, 0x1388, 0x22));
        Fake l3 = renogyLink();
        Proto q = new Renogy(false);
        q.start(l3);
        l3.take();
        l3.t += 3000;
        q.poll(l3);
        eq("zweiter Versuch 0x30", l3.take(), "FFD1:" + mbReq(0x30, 0x13B2, 7));
        l3.t += 3000;
        q.poll(l3);
        eq("dann Adresse 0xFF", l3.take(), "FFD1:" + mbReq(0xFF, 0x13B2, 7));
    }

    static void shunt500() {
        System.out.println("Renogy Smart Shunt 500");
        Fake l = renogyLink();
        l.name = "RNGSHUNT500AB12";
        Proto p = new RenogyShunt500();
        eq("match", p.match(l), 2);
        p.start(l);
        eq("Abfrage Modell", l.take(), "FFD1:" + mbReq(0xFF, 0x0201, 8));
        feed(p, l, "FFF1", mbResp(0xFF, "  RSHST-B02P500 ".getBytes(StandardCharsets.US_ASCII)), 20);
        eq("Modell", p.d.extra.get("Modell"), "Renogy RSHST-B02P500");
        eq("Abfrage 1000 x23", l.take(), "FFD1:" + mbReq(0xFF, 0x1000, 0x17));
        byte[] v = new byte[46];
        put16(v, 0, 1325);
        put32(v, 2, -1234);
        put16(v, 10, 0xFFF1);   // -1,5
        put16(v, 44, 7);
        feed(p, l, "FFF1", mbResp(0xFF, v), 20);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.25);
        near("Strom", p.d.amp, -12.34);
        near("Temperatur", p.d.temps[0], -1.5);
        eq("Zyklen", p.d.cycles, 7);
        eq("Abfrage 2019 (x6 ausgelassen)", l.take(), "FFD1:" + mbReq(0xFF, 0x2019, 2));
        feed(p, l, "FFF1", mbResp(0xFF, bytes("07 D0 03 55")), 3);
        near("Kapazitaet", p.d.fullAh, 200);
        near("SoC", p.d.soc, 85.3);
        // langer Block bleibt aus -> kurzer Block
        Fake l2 = renogyLink();
        Proto q = new RenogyShunt500();
        q.start(l2);
        l2.take();
        l2.t += 3000;
        q.poll(l2);
        eq("ohne Modell weiter", l2.take(), "FFD1:" + mbReq(0xFF, 0x1000, 0x17));
        l2.t += 3000;
        q.poll(l2);
        eq("kurzer Block", l2.take(), "FFD1:" + mbReq(0xFF, 0x1000, 6));
        feed(q, l2, "FFF1", mbResp(0xFF, java.util.Arrays.copyOf(v, 12)), 20);
        near("Spannung (kurz)", q.d.volt, 13.25);
        eq("Zyklen unbekannt", q.d.cycles, -1);
    }

    static void shunt300() {
        System.out.println("Renogy Smart Shunt 300");
        Fake l = new Fake().chr("C011", "C411", Link.P_NOTIFY);
        Proto p = new RenogyShunt();
        eq("match Anordnung", p.match(l), 1);
        Fake n = new Fake();
        n.name = "RTMShunt300ABCD";
        eq("match Name", p.match(n), 2);
        eq("passiv", p.passive(), true);
        p.start(l);
        eq("sendet nichts", l.take(), "");
        byte[] f = new byte[5 + 110];
        f[0] = 0x11;
        int o = 5;
        f[o] = 0x42; f[o + 1] = 0x57; f[o + 2] = 0x01; f[o + 3] = 0x19;
        int ma = -2500 & 0xFFFFFF;
        f[o + 21] = (byte) (ma >> 16); f[o + 22] = (byte) (ma >> 8); f[o + 23] = (byte) ma;
        f[o + 25] = 0; f[o + 26] = (byte) (13310 >> 8); f[o + 27] = (byte) 13310;
        put16(f, o + 30, 12650);
        put16(f, o + 34, 873);
        put16(f, o + 66, 198);
        feed(p, l, "C411", f, 20);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.31);
        near("Strom", p.d.amp, -2.5);
        near("SoC", p.d.soc, 87.3);
        near("Temperatur", p.d.temps[0], 19.8);
        eq("Starterbatterie", p.d.extra.get("Starterbatterie"), "12,65\u202FV");
    }

    // ------------------------------------------------------------------ Eco-Worthy
    static void ecoWorthy() {
        System.out.println("Eco-Worthy");
        Fake l = new Fake().chr("FFF0", "FFF1", RN).chr("FFF0", "FFF2", WR);
        Proto p = new EcoWorthy();
        eq("match ohne Name", p.match(l), 1);
        l.name = "ECO-WORTHY 02_B8EF";
        eq("match Name", p.match(l), 2);
        p.start(l);
        eq("Start 1", l.take(), "FFF2:FF0802000B01006401FFFFFFFFFFFFFF002D");
        eq("Start 2", l.take(), "FFF2:FF0802000B01001401FFFFFFFFFFFFFF65EF");
        // Version 1: A1 vorn
        byte[] a1 = new byte[53];
        a1[0] = (byte) 0xA1;
        put16(a1, 16, 83);
        put16(a1, 20, 1328);
        put16(a1, 22, -750 & 0xFFFF);
        put16(a1, 26, 10000);
        put16(a1, 51, 0);
        byte[] f1 = withCrc(a1);
        byte[] bad = f1.clone();
        bad[20] ^= 1;
        p.onData("FFF1", bad, l);
        eq("falsche CRC verworfen", p.d.valid, false);
        p.onData("FFF1", f1, l);
        eq("gueltig", p.d.valid, true);
        near("SoC", p.d.soc, 83);
        near("Spannung", p.d.volt, 13.28);
        near("Strom V1 (0,01 A)", p.d.amp, -7.5);
        near("Kapazitaet", p.d.fullAh, 100);
        byte[] a2 = new byte[84];
        a2[0] = (byte) 0xA2;
        put16(a2, 14, 4);
        for (int k = 0; k < 4; k++) put16(a2, 16 + 2 * k, 3320 + k);
        put16(a2, 80, 1);
        put16(a2, 82, 185);
        feed(p, l, "FFF1", withCrc(a2), 20);   // in Stuecken (kleine MTU)
        eq("Zellen", p.d.cells.length, 4);
        near("Zelle 4", p.d.cells[3], 3.323);
        near("Temperatur", p.d.temps[0], 18.5);
        // Version 2: MAC + A1, Positionen um 2 nach hinten
        Proto q = new EcoWorthy();
        q.start(l);
        byte[] v2 = new byte[51];
        byte[] mac = bytes("AA BB CC DD EE FF");
        System.arraycopy(mac, 0, v2, 0, 6);
        v2[6] = (byte) 0xA1;
        put16(v2, 14, 64);
        put16(v2, 18, 1310);
        put16(v2, 20, 125);
        put16(v2, 49, 0x0004);
        q.onData("FFF1", withCrc(v2), l);
        eq("V2 gueltig", q.d.valid, true);
        near("V2 SoC", q.d.soc, 64);
        near("V2 Spannung", q.d.volt, 13.1);
        near("V2 Strom (0,1 A)", q.d.amp, 12.5);
        eq("V2 Alarm", q.d.alarm, "Schutzmeldung (Bits 0x0004)");
        l.take();
        l.take();
        l.t += 2000;
        q.poll(l);
        eq("poll still, solange Rahmen kommen", l.take(), "");
        l.t += 5000;
        q.poll(l);
        eq("poll startet neu", l.take(), "FFF2:FF0802000B01006401FFFFFFFFFFFFFF002D");
    }

    // ------------------------------------------------------------------ Vatrer
    static void vatrer() {
        System.out.println("Vatrer");
        String svc = "6e400001-b5a3-f393-e0a9-e50e24dcca9e", rx = "6e400003-b5a3-f393-e0a9-e50e24dcca9e",
            tx = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";
        Fake l = new Fake().chr(svc, rx, Link.P_NOTIFY).chr(svc, tx, WR);
        Proto p = new Vatrer();
        eq("match ohne Name", p.match(l), 1);
        // Das Beispiel im Firmware-Kommentar ("2403151280100A1") erfuellt die Pruefung der Firmware selbst nicht
        // ("512" muss an Stelle 6..8 stehen) – hier wie der Code, nicht wie der Kommentar.
        l.name = "2403151280100A1";
        eq("match Kommentar-Beispiel", p.match(l), 1);
        l.name = "2403155121000A1";   // Muster [2-9]???[0-3]?512??00??
        eq("match Name", p.match(l), 2);
        p.start(l);
        eq("Abfrage Werte", l.take(), tx + ":" + mbReq(2, 0, 0x14));
        byte[] v = new byte[40];
        put16(v, 0, 1334);
        put32(v, 2, -1050);
        put16(v, 6, 91);
        put16(v, 12, 33);
        feed(p, l, rx, mbResp(2, v), 20);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 13.34);
        near("Strom", p.d.amp, -10.5);
        near("SoC", p.d.soc, 91);
        eq("Zyklen", p.d.cycles, 33);
        eq("Abfrage Temperaturen", l.take(), tx + ":" + mbReq(2, 0x34, 0x12));
        byte[] t = new byte[36];
        put16(t, 0, 2);
        put16(t, 2, 21);
        put16(t, 4, 0xFFFD);
        t[29] = 0x10;
        feed(p, l, rx, mbResp(2, t), 20);
        eq("Temperaturen", p.d.temps.length, 2);
        near("Temperatur 2", p.d.temps[1], -3);
        eq("Laden an", p.d.chgOn, 1);
        eq("Entladen aus", p.d.disOn, 0);
        eq("kein Alarm", p.d.alarm, "");
        eq("Abfrage Zellen", l.take(), tx + ":" + mbReq(2, 0x15, 0x1F));
        byte[] c = new byte[62];
        put16(c, 0, 4);
        for (int k = 0; k < 4; k++) put16(c, 2 + 2 * k, 3335 + k);
        feed(p, l, rx, mbResp(2, c), 20);
        eq("Zellen", p.d.cells.length, 4);
        near("Zelle 1", p.d.cells[0], 3.335);
        eq("Durchlauf zu Ende", l.take(), "");
    }

    // ------------------------------------------------------------------ TBS
    static byte[] ql(int src, long pgn, byte[] data) {
        ByteArrayOutputStream raw = new ByteArrayOutputStream();
        raw.write(src);
        raw.write(0xFD);
        raw.write((int) (pgn & 0xFF));
        raw.write((int) (pgn >> 8 & 0xFF));
        raw.write(data.length);
        raw.write(data, 0, data.length);
        int s = 0;
        for (byte b : raw.toByteArray()) s += b & 0xFF;
        raw.write((0x100 - (s & 0xFF)) & 0xFF);
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        out.write(0xAA);
        for (byte b : raw.toByteArray()) {
            int x = b & 0xFF;
            if (x == 0xAA || x == 0x99 || x == 0xA9) {
                out.write(0xA9);
                out.write(x ^ 0x20);
            } else {
                out.write(x);
            }
        }
        out.write(0x99);
        return out.toByteArray();
    }

    static void tbs() {
        System.out.println("Enerdrive / TBS");
        String svc = "65333333-a115-11e2-9e9a-0800200ca100", c1 = "65333333-a115-11e2-9e9a-0800200ca101",
            c2 = "65333333-a115-11e2-9e9a-0800200ca102";
        Fake l = new Fake().chr(svc, c1, WR).chr(svc, c2, Link.P_NOTIFY);
        Proto p = new Tbs();
        eq("match", p.match(l), 1);
        eq("match ohne Dienst", p.match(new Fake()), 0);
        p.start(l);
        // von Hand nach der Firmware (tbsq::encode) gerechnet
        eq("NAME-Request", l.take(), c1 + ":AAFD0000EA0300EE002899");
        eq("alles senden (neu)", l.take(), c1 + ":AAFD0000EF001499");
        eq("alles senden (alt)", l.take(), c1 + ":AAFD0003F008FFFFFFFFFFFFFFFF1099");
        byte[] x = new byte[8];
        x[2] = (byte) 0x99;   // 0x0599 = 14,33 V (Byte 0x99 muss maskiert werden)
        x[3] = 0x05;
        int a = 7998750;      // (80000 - 12,5) * 100
        x[4] = (byte) a; x[5] = (byte) (a >> 8); x[6] = (byte) (a >> 16);
        x[7] = (byte) 130;    // 25 Grad
        byte[] f0 = ql(0x10, 127000, x);
        byte[] bad = f0.clone();
        bad[8] ^= 2;
        feed(p, l, c2, bad, 20);
        eq("falsche Summe verworfen", p.d.valid, false);
        feed(p, l, c2, f0, 4);
        eq("gueltig", p.d.valid, true);
        near("Spannung", p.d.volt, 14.33);
        near("Strom", p.d.amp, -12.5);
        near("Temperatur", p.d.temps[0], 25);
        byte[] y = new byte[8];
        y[2] = (byte) 8550; y[3] = (byte) (8550 >> 8);
        y[4] = (byte) 9900; y[5] = (byte) (9900 >> 8);
        y[6] = 120;
        byte[] z = new byte[8];
        z[4] = (byte) 200;
        byte[] nm = new byte[8];
        nm[6] = 0x34; nm[7] = (byte) 0xF2;
        ByteArrayOutputStream all = new ByteArrayOutputStream();
        for (byte[] f : new byte[][] {ql(0x10, 127002, y), ql(0x10, 127008, z), ql(0x10, 60928, nm),
            ql(0x10, 126994, new byte[] {2, 11, 93})})
            all.write(f, 0, f.length);
        feed(p, l, c2, all.toByteArray(), 20);
        near("SoC", p.d.soc, 85.5);
        near("Kapazitaet", p.d.fullAh, 200);
        eq("SoH", p.d.extra.get("Gesundheit (SoH)"), "99\u202F%");
        eq("Restzeit", p.d.extra.get("Restzeit"), "120\u202Fmin");
        eq("Geraete-ID", p.d.extra.get("Ger\u00e4te-ID"), String.valueOf(0xF234 & 0x1FFF));
        eq("Fehlertext", p.d.alarm, "Batteriespannung zu niedrig, Sicherung defekt");
    }

    public static void main(String[] args) {
        byte[] w = bytes("FF 03 01 00 00 22");   // Testrahmen aus wiki/Akku-Enerdrive.md: FF 03 01 00 00 22 D1 F1
        eq("CRC des Wiki-Testrahmens", hx(withCrc(w)), "FF0301000022D1F1");
        eq("Anzahl Varianten", ProtosB.list().size(), 11);
        superB();
        superB2();
        powerQuarryHex();
        powerQuarryAscii();
        renogy();
        shunt500();
        shunt300();
        ecoWorthy();
        vatrer();
        tbs();
        // Muell darf nie eine Ausnahme ausloesen
        java.util.Random rnd = new java.util.Random(7);
        Fake l = new Fake();
        l.quiet = true;
        String[] chrs = {"FFE4", "FFF1", "C411", "2A19", "6edadbe4-4f53-4a5a-96ed-02f93db93790",
            "cf9ccdfa-eee9-43ce-87a5-82b54af5324e", "6e400003-b5a3-f393-e0a9-e50e24dcca9e",
            "65333333-a115-11e2-9e9a-0800200ca102", "93618162-0634-49ad-8510-798a91645056"};
        byte[] heads = bytes("AA 55 7E 0D A1 A2 42 57 01 19 30 03 02 FF 99 A9 DD");
        for (Proto p : ProtosB.list()) {
            try {
                p.start(l);
                for (int i = 0; i < 20000; i++) {
                    byte[] b = new byte[rnd.nextInt(60)];
                    rnd.nextBytes(b);
                    for (int k = 0; k < b.length; k++) if (rnd.nextInt(3) == 0) b[k] = heads[rnd.nextInt(heads.length)];
                    p.onData(chrs[rnd.nextInt(chrs.length)], b, l);
                    if (i % 50 == 0) { l.t += 2000; p.poll(l); }
                    l.sent.clear();
                }
                checks++;
            } catch (Throwable e) {
                fails++;
                System.out.println("  FEHLER Ausnahme bei Muell in " + p.id() + " / " + p.variant() + ": " + e);
            }
        }
        System.out.println(fails == 0 ? "OK: " + checks + " Pruefungen bestanden" : fails + " von " + checks + " Pruefungen FEHLGESCHLAGEN");
        if (fails != 0) System.exit(1);
    }
}
