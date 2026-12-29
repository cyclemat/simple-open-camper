import de.simpleopencamper.btcheck.proto.*;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** Pruefung der Gruppe A am PC. Nur der erste JBD-Rahmen ist echt, alle anderen Rahmen sind selbst gebaut. */
public class TestA {
    static int fails = 0, checks = 0;

    static class Fake implements Link {
        String name = "", mac = "AA:BB:CC:DD:EE:FF", code = "";
        int mfr = -1;
        byte[] mfrData = new byte[0], adv = new byte[0];
        long t = 1000;
        Map<String, Integer> props = new HashMap<>();
        List<byte[]> out = new ArrayList<>();
        List<String> outChr = new ArrayList<>();
        List<String> logs = new ArrayList<>();

        Fake chr(String svc, String c, int p) {
            props.put(svc + "/" + c, p);
            props.put(svc, 0);
            return this;
        }

        public String name() { return name; }
        public String mac() { return mac; }
        public byte[] adv() { return adv; }
        public int mfrId() { return mfr; }
        public byte[] mfrData() { return mfrData; }
        public boolean hasService(String svc) { return props.containsKey(svc); }
        public int props(String svc, String c) { Integer p = props.get(svc + "/" + c); return p == null ? 0 : p; }
        public void write(String svc, String c, byte[] data) { out.add(data); outChr.add(c); }
        public void writeResp(String svc, String c, byte[] data) { out.add(data); outChr.add(c); }
        public void read(String svc, String c) { }
        public void log(String s) { logs.add(s); }
        public long now() { return t; }
        public String userCode() { return code; }
    }

    static byte[] hex(String s) {
        s = s.replace(" ", "");
        byte[] b = new byte[s.length() / 2];
        for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
        return b;
    }

    static String hx(byte[] b) {
        StringBuilder s = new StringBuilder();
        for (byte x : b) s.append(String.format("%02X ", x));
        return s.toString().trim();
    }

    static void check(String what, boolean ok) {
        checks++;
        if (!ok) fails++;
        System.out.println((ok ? "  ok    " : "  FEHLER ") + what);
    }

    static void near(String what, double got, double want) {
        check(what + " = " + got + " (soll " + want + ")", Math.abs(got - want) < 0.051);
    }

    static int crc(byte[] b, int off, int len) {
        int c = 0xFFFF;
        for (int i = off; i < off + len; i++) {
            c ^= b[i] & 0xFF;
            for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? (c >>> 1) ^ 0xA001 : c >>> 1;
        }
        return c;
    }

    static void feed(Proto p, Fake l, String chr, byte[] f, int piece) {
        for (int o = 0; o < f.length; o += piece) {
            byte[] part = new byte[Math.min(piece, f.length - o)];
            System.arraycopy(f, o, part, 0, part.length);
            p.onData(chr, part, l);
        }
    }

    static void be16(byte[] b, int o, int v) { b[o] = (byte) (v >> 8); b[o + 1] = (byte) v; }
    static void le16(byte[] b, int o, int v) { b[o] = (byte) v; b[o + 1] = (byte) (v >> 8); }
    static void le32(byte[] b, int o, long v) { le16(b, o, (int) (v & 0xFFFF)); le16(b, o + 2, (int) ((v >> 16) & 0xFFFF)); }

    static byte[] jbdFrame(int cmd, byte[] data) {
        byte[] f = new byte[data.length + 7];
        f[0] = (byte) 0xDD; f[1] = (byte) cmd; f[2] = 0; f[3] = (byte) data.length;
        System.arraycopy(data, 0, f, 4, data.length);
        int sum = 0;
        for (int k = 2; k < 4 + data.length; k++) sum += f[k] & 0xFF;
        be16(f, 4 + data.length, (0x10000 - sum) & 0xFFFF);
        f[f.length - 1] = 0x77;
        return f;
    }

    static byte[] modbus(int adr, byte[] data) {
        byte[] f = new byte[data.length + 5];
        f[0] = (byte) adr; f[1] = 3; f[2] = (byte) data.length;
        System.arraycopy(data, 0, f, 3, data.length);
        int c = crc(f, 0, f.length - 2);
        f[f.length - 2] = (byte) c; f[f.length - 1] = (byte) (c >> 8);
        return f;
    }

    public static void main(String[] a) {
        jbd();
        jbdLogin();
        jk();
        daly();
        litime();
        ant();
        berger();
        btbat();
        matching();
        System.out.println();
        System.out.println(fails == 0 ? "ALLE " + checks + " PRUEFUNGEN OK" : fails + " von " + checks + " PRUEFUNGEN FEHLGESCHLAGEN");
        if (fails != 0) System.exit(1);
    }

    static void jbd() {
        System.out.println("JBD (echter Rahmen vom SX150Polar, in zwei Stuecken auf FF01)");
        Fake l = new Fake().chr("FF00", "FF01", Link.P_READ | Link.P_NOTIFY).chr("FF00", "FF02", Link.P_READ | Link.P_WRITE_NR);
        l.name = "SX150Polar-B000000";
        Jbd p = new Jbd("FF00", "FF01", "FF02");
        check("match = " + p.match(l) + " (soll 1: Anordnung passt, Name unbekannt)", p.match(l) == 1);
        p.start(l);
        check("Anfrage " + hx(l.out.get(0)) + " an " + l.outChr.get(0), l.out.size() == 1 && hx(l.out.get(0)).equals("DD A5 03 00 FF FD 77") && l.outChr.get(0).equals("FF02"));
        byte[] f = hex("DD 03 00 24 05 32 00 00 2F 99 3A 98 00 00 34 FE 00 00 00 00 00 00 10 4B 03 04 02 0B 4B 0B 4B 00 00 00 4E 20 00 00 00 00 FB 5B 77");
        byte[] f1 = new byte[20], f2 = new byte[f.length - 20];
        System.arraycopy(f, 0, f1, 0, 20);
        System.arraycopy(f, 20, f2, 0, f2.length);
        p.onData("FF01", f1, l);
        check("nach dem ersten Stueck noch nicht gueltig", !p.d.valid);
        p.onData("FF01", f2, l);
        check("gueltig", p.d.valid);
        near("Spannung", p.d.volt, 13.30);
        near("Strom", p.d.amp, 0);
        near("Rest Ah", p.d.remAh, 121.85);
        near("Nenn Ah", p.d.fullAh, 150.00);
        near("SOC", p.d.soc, 75);
        check("Zellenzahl " + p.d.extra.get("Zellenzahl"), "4".equals(p.d.extra.get("Zellenzahl")));
        check("2 Temperaturen", p.d.temps.length == 2);
        if (p.d.temps.length == 2) {
            near("Temperatur 1", p.d.temps[0], 16.0);
            near("Temperatur 2", p.d.temps[1], 16.0);
        }
        check("Laden an / Entladen an", p.d.chgOn == 1 && p.d.disOn == 1);
        check("keine Schutzmeldung: \"" + p.d.alarm + "\"", p.d.alarm.isEmpty());
        check("Zyklen " + p.d.cycles, p.d.cycles == 0);
        System.out.println("        extra: " + p.d.extra);
        check("danach Zell-Anfrage " + hx(l.out.get(l.out.size() - 1)), l.out.size() == 2 && hx(l.out.get(1)).equals("DD A5 04 00 FF FC 77"));

        System.out.println("JBD Zellen (selbst gebaut), Muell davor, 20-Byte-Stuecke");
        byte[] cd = new byte[8];
        be16(cd, 0, 3325); be16(cd, 2, 3326); be16(cd, 4, 3324); be16(cd, 6, 3325);
        byte[] cf = jbdFrame(4, cd);
        byte[] junk = hex("01 02 DD 99");
        byte[] all = new byte[junk.length + cf.length];
        System.arraycopy(junk, 0, all, 0, junk.length);
        System.arraycopy(cf, 0, all, junk.length, cf.length);
        feed(p, l, "FF01", all, 5);
        check("4 Zellen", p.d.cells.length == 4);
        if (p.d.cells.length == 4) near("Zelle 2", p.d.cells[1], 3.326);

        System.out.println("JBD falsche Pruefsumme / Schutzbits (selbst gebaut)");
        Jbd p2 = new Jbd("FF00", "FF01", "FF02");
        p2.start(l);
        byte[] bad = f.clone();
        bad[5] ^= 1;
        p2.onData("FF01", bad, l);
        check("falsche Pruefsumme verworfen", !p2.d.valid);
        byte[] bd = new byte[27];
        System.arraycopy(f, 4, bd, 0, 27);
        be16(bd, 2, -1250 & 0xFFFF);   // -12,50 A
        be16(bd, 16, 0x0402);          // Zelle Unterspannung + Kurzschluss
        bd[20] = 0x01;                 // nur Laden an
        p2.onData("FF01", jbdFrame(3, bd), l);
        check("gueltig", p2.d.valid);
        near("Strom", p2.d.amp, -12.5);
        check("Schutz: " + p2.d.alarm, p2.d.alarm.equals("Zelle Unterspannung, Kurzschluss"));
        check("Laden an / Entladen aus", p2.d.chgOn == 1 && p2.d.disOn == 0);
        p2.onData("FF01", new byte[0], l);
        p2.onData("FF01", null, l);
        p2.onData("FF01", hex("DD 03 00"), l);
        p2.onData("FF01", hex("DD 03 00 FF"), l);
        check("kurze/leere Pakete ohne Ausnahme", true);
    }

    static void jbdLogin() {
        System.out.println("JBD Anmeldung CS-BATTERIES (selbst gebaut)");
        Fake l = new Fake().chr("FFE0", "FFE1", Link.P_NOTIFY | Link.P_WRITE_NR);
        l.mac = "A4:C1:38:01:02:03";
        Jbd p = new Jbd("FFE0", "FFE1", "FFE1");
        p.start(l);
        p.poll(l);   // keine Antwort auf die Abfrage -> App-Key
        byte[] k = l.out.get(l.out.size() - 1);
        // Ki = (MAC[i] ^ "721747"[i]) + 0x81
        int[] m = {0xA4, 0xC1, 0x38, 0x01, 0x02, 0x03};
        String key = "721747";
        byte[] want = new byte[12];
        want[0] = (byte) 0xFF; want[1] = (byte) 0xAA; want[2] = 0x21; want[3] = 7;
        for (int i = 0; i < 6; i++) want[4 + i] = (byte) ((m[i] ^ key.charAt(i)) + 0x81);
        want[10] = (byte) 0x81;
        int s = 0;
        for (int i = 2; i < 11; i++) s += want[i] & 0xFF;
        want[11] = (byte) s;
        check("App-Key " + hx(k), hx(k).equals(hx(want)));
        p.onData("FFE1", hex("FF AA 21 01 01 22"), l);   // abgelehnt -> MAC umgedreht
        byte[] k2 = l.out.get(l.out.size() - 1);
        check("zweiter Versuch mit umgedrehter MAC", (k2[4] & 0xFF) == (((0x03 ^ '7') + 0x81) & 0xFF) && k2[2] == 0x21);
        p.onData("FFE1", hex("FF AA 21 01 00 22"), l);   // angenommen -> Abfrage
        check("nach Annahme Abfrage 0x03: " + hx(l.out.get(l.out.size() - 1)), hx(l.out.get(l.out.size() - 1)).equals("DD A5 03 00 FF FD 77"));
        check("Vermerk: " + p.d.extra.get("Anmeldung"), "App-Key angenommen".equals(p.d.extra.get("Anmeldung")));
    }

    static byte[] jkFrame(int type) {
        byte[] f = new byte[300];
        f[0] = 0x55; f[1] = (byte) 0xAA; f[2] = (byte) 0xEB; f[3] = (byte) 0x90; f[4] = (byte) type;
        return f;
    }

    static void jkSum(byte[] f) {
        int s = 0;
        for (int i = 0; i < 299; i++) s += f[i] & 0xFF;
        f[299] = (byte) s;
    }

    static void jkFill(byte[] f, int o) {
        for (int k = 0; k < 4; k++) le16(f, 6 + 2 * k, 3300 + k);
        le32(f, 54 + o / 2, 0x0F);
        le16(f, 118 + o, 13206);
        le32(f, 126 + o, -5250 & 0xFFFFFFFFL);
        le16(f, 130 + o, 215);
        le16(f, 132 + o, -35 & 0xFFFF);
        f[141 + o] = 88;
        le32(f, 142 + o, 88000);
        le32(f, 146 + o, 100000);
        le32(f, 150 + o, 12);
        f[166 + o] = 1;
        f[167 + o] = 0;
        jkSum(f);
    }

    static void jk() {
        System.out.println("JK02 24S (selbst gebaut, ohne Geraeteinfo)");
        Fake l = new Fake().chr("FFE0", "FFE1", Link.P_NOTIFY | Link.P_WRITE | Link.P_WRITE_NR);
        l.name = "JK-B2A24S15P";
        Jk p = new Jk("FFE0", "FFE1", "FFE1");
        check("match = 2", p.match(l) == 2);
        p.start(l);
        check("Anfragen 0x97 und 0x96: " + hx(l.out.get(1)), l.out.size() == 2 && (l.out.get(0)[4] & 0xFF) == 0x97
            && hx(l.out.get(1)).equals("AA 55 90 EB 96 00 00 00 00 00 00 00 00 00 00 00 00 00 00 10"));
        byte[] f = jkFrame(2);
        jkFill(f, 0);
        feed(p, l, "FFE1", hex("41 54 0D 0A"), 4);
        feed(p, l, "FFE1", f, 20);
        check("gueltig", p.d.valid);
        near("Spannung", p.d.volt, 13.206);
        near("Strom", p.d.amp, -5.25);
        near("SOC", p.d.soc, 88);
        near("Nenn Ah", p.d.fullAh, 100);
        check("4 Zellen, 2 Temperaturen", p.d.cells.length == 4 && p.d.temps.length == 2);
        near("Temperatur 2", p.d.temps[1], -3.5);
        check("Zyklen 12, Laden an, Entladen aus", p.d.cycles == 12 && p.d.chgOn == 1 && p.d.disOn == 0);

        System.out.println("JK02 32S (selbst gebaut, Geraeteinfo Firmware 11.XW)");
        Jk q = new Jk("FFE0", "FFE1", "FFE1");
        q.start(l);
        byte[] i3 = jkFrame(3);
        byte[] fw = "11.XW".getBytes();
        System.arraycopy(fw, 0, i3, 30, fw.length);
        jkSum(i3);
        feed(q, l, "FFE1", i3, 20);
        check("Firmware " + q.d.extra.get("Firmware") + ", noch nicht gueltig", "11.XW".equals(q.d.extra.get("Firmware")) && !q.d.valid);
        byte[] g = jkFrame(2);
        jkFill(g, 32);
        byte[] bad = g.clone();
        bad[100] ^= 0x55;
        feed(q, l, "FFE1", bad, 20);
        check("falsche Pruefsumme verworfen", !q.d.valid);
        feed(q, l, "FFE1", g, 20);
        check("gueltig, Aufbau " + q.d.extra.get("Aufbau"), q.d.valid && "32S".equals(q.d.extra.get("Aufbau")));
        near("Spannung", q.d.volt, 13.206);
        near("SOC", q.d.soc, 88);
        check("4 Zellen", q.d.cells.length == 4);
    }

    static void daly() {
        System.out.println("Daly D2 (selbst gebaut)");
        Fake l = new Fake().chr("FFF0", "FFF1", Link.P_NOTIFY).chr("FFF0", "FFF2", Link.P_WRITE | Link.P_NOTIFY);
        l.name = "DL-40D4F3A1B2C3";
        Daly p = new Daly("FFF0", "FFF1", "FFF2");
        check("match = 2", p.match(l) == 2);
        p.start(l);
        byte[] r = {(byte) 0xD2, 3, 0, 0, 0, 62, 0, 0};
        int c = crc(r, 0, 6);
        r[6] = (byte) c; r[7] = (byte) (c >> 8);
        check("erste Anfrage " + hx(l.out.get(0)), hx(l.out.get(0)).equals(hx(r)));
        check("zweite Anfrage an 0x81: " + hx(l.out.get(1)), (l.out.get(1)[0] & 0xFF) == 0x81 && l.out.get(1)[5] == 64);
        byte[] dt = new byte[124];
        for (int i = 0; i < 4; i++) be16(dt, 2 * i, 3301 + i);
        be16(dt, 2 * 32, 61); be16(dt, 2 * 33, 62);
        be16(dt, 2 * 40, 132);
        be16(dt, 2 * 41, 30000 + 105);
        be16(dt, 2 * 42, 955);
        be16(dt, 2 * 47, 2);       // entladen -> Strom negativ
        be16(dt, 2 * 48, 955);
        be16(dt, 2 * 50, 2);
        be16(dt, 2 * 51, 7);
        be16(dt, 2 * 53, 1);
        be16(dt, 2 * 54, 1);
        feed(p, l, "FFF1", modbus(0xD2, dt), 20);
        check("gueltig", p.d.valid);
        near("Spannung", p.d.volt, 13.2);
        near("Strom (Zustand 2 = entladen)", p.d.amp, -10.5);
        near("SOC", p.d.soc, 95.5);
        near("Rest Ah", p.d.remAh, 95.5);
        check("4 Zellen, 2 Temperaturen", p.d.cells.length == 4 && p.d.temps.length == 2);
        near("Temperatur 1", p.d.temps[0], 21);
        check("Zyklen 7, Schalter an, kein Alarm", p.d.cycles == 7 && p.d.chgOn == 1 && p.d.disOn == 1 && p.d.alarm.isEmpty());
        byte[] last = l.out.get(l.out.size() - 1);
        check("danach Nennkapazitaet fragen: " + hx(last), (last[0] & 0xFF) == 0xD2 && (last[3] & 0xFF) == 0x80 && last[5] == 41);
        byte[] cp = new byte[82];
        be16(cp, 0, 1000);
        feed(p, l, "FFF2", modbus(0xD2, cp), 20);
        near("Nenn Ah", p.d.fullAh, 100);
        int n = l.out.size();
        p.poll(l);
        check("poll fragt nur noch D2", l.out.size() == n + 1 && (l.out.get(n)[0] & 0xFF) == 0xD2);

        System.out.println("Daly 0x81 (selbst gebaut)");
        Daly q = new Daly("FFF0", "FFF1", "FFF2");
        q.start(l);
        byte[] m64 = new byte[128], m62 = new byte[124];
        be16(m64, 112, 133); be16(m64, 114, 30000 + 50); be16(m64, 116, 800); be16(m64, 122, 1); be16(m64, 96, 65);
        be16(m62, 22, 33); be16(m62, 34, 1); be16(m62, 36, 0);
        byte[] bad = modbus(0x51, m64);
        bad[10] ^= 1;
        feed(q, l, "FFF1", bad, 20);
        feed(q, l, "FFF1", modbus(0x51, m64), 20);
        byte[] nx = l.out.get(l.out.size() - 1);
        check("zweiter Block angefragt: " + hx(nx), (nx[0] & 0xFF) == 0x81 && nx[3] == 0x41 && nx[5] == 62);
        check("noch nicht gueltig", !q.d.valid);
        feed(q, l, "FFF1", modbus(0x51, m62), 20);
        check("gueltig", q.d.valid);
        near("Spannung", q.d.volt, 13.3);
        near("Strom", q.d.amp, 5.0);
        near("SOC", q.d.soc, 80);
        check("Temperatur 25, Zyklen 33, Laden an, Entladen aus", q.d.temps.length == 1 && q.d.temps[0] == 25 && q.d.cycles == 33 && q.d.chgOn == 1 && q.d.disOn == 0);
    }

    static void litime() {
        System.out.println("LiTime (selbst gebaut, keine Pruefsumme im Protokoll der Firmware)");
        Fake l = new Fake().chr("FFE0", "FFE1", Link.P_NOTIFY).chr("FFE0", "FFE2", Link.P_WRITE_NR);
        l.name = "L-12100BNNA70";
        LiTime p = new LiTime("FFE0", "FFE1", "FFE2");
        check("match = 2", p.match(l) == 2);
        p.start(l);
        check("Anfrage " + hx(l.out.get(0)) + " an " + l.outChr.get(0), hx(l.out.get(0)).equals("00 00 04 01 13 55 AA 17") && l.outChr.get(0).equals("FFE2"));
        byte[] f = new byte[105];
        le32(f, 8, 13280);
        le32(f, 48, -2500 & 0xFFFFFFFFL);
        le16(f, 52, 18);
        le16(f, 62, 9000);
        le16(f, 64, 10000);
        le16(f, 90, 90);
        le32(f, 96, 21);
        for (int k = 0; k < 4; k++) le16(f, 16 + 2 * k, 3320);
        feed(p, l, "FFE1", f, 20);
        check("gueltig", p.d.valid);
        near("Spannung", p.d.volt, 13.28);
        near("Strom", p.d.amp, -2.5);
        near("SOC", p.d.soc, 90);
        near("Rest Ah", p.d.remAh, 90);
        near("Nenn Ah", p.d.fullAh, 100);
        check("Temperatur 18, Zyklen 21, 4 Zellen, Schalter an", p.d.temps[0] == 18 && p.d.cycles == 21 && p.d.cells.length == 4 && p.d.chgOn == 1 && p.d.disOn == 1);
        LiTime q = new LiTime("FFE0", "FFE1", "FFE2");
        q.start(l);
        feed(q, l, "FFE1", new byte[104], 20);
        check("Nullen (0 V) als unplausibel verworfen", !q.d.valid);
    }

    static void ant() {
        System.out.println("ANT (selbst gebaut)");
        Fake l = new Fake().chr("FFE0", "FFE1", Link.P_NOTIFY | Link.P_WRITE_NR);
        l.name = "ANT-BLE20PHUB";
        Ant p = new Ant("FFE0", "FFE1", "FFE1");
        check("match = 2", p.match(l) == 2);
        p.start(l);
        byte[] rq = l.out.get(0);
        int rc = crc(rq, 1, 5);
        check("Anfrage " + hx(rq), hx(rq).startsWith("7E A1 01 00 00 BE") && (rq[6] & 0xFF) == (rc & 0xFF) && (rq[7] & 0xFF) == (rc >> 8) && hx(rq).endsWith("AA 55"));
        int cells = 4, tc = 2, sh = (cells + tc) * 2, dl = 120;
        byte[] f = new byte[dl + 10];
        f[0] = 0x7E; f[1] = (byte) 0xA1; f[2] = 0x11; f[5] = (byte) dl;
        f[8] = (byte) tc; f[9] = (byte) cells;
        for (int k = 0; k < cells; k++) le16(f, 34 + 2 * k, 3290 + k);
        le16(f, 34 + 2 * cells, 22); le16(f, 34 + 2 * cells + 2, -4 & 0xFFFF);
        le16(f, 38 + sh, 1317);
        le16(f, 40 + sh, -123 & 0xFFFF);
        le16(f, 42 + sh, 67);
        f[46 + sh] = 1; f[47 + sh] = 1;
        le32(f, 50 + sh, 200000000L);
        int c = crc(f, 1, f.length - 5);
        f[f.length - 4] = (byte) c; f[f.length - 3] = (byte) (c >> 8);
        f[f.length - 2] = (byte) 0xAA; f[f.length - 1] = 0x55;
        byte[] bad = f.clone();
        bad[40] ^= 2;
        feed(p, l, "FFE1", bad, 20);
        check("falsche Pruefsumme verworfen", !p.d.valid);
        p.start(l);
        feed(p, l, "FFE1", f, 20);
        check("gueltig", p.d.valid);
        near("Spannung", p.d.volt, 13.17);
        near("Strom", p.d.amp, -12.3);
        near("SOC", p.d.soc, 67);
        near("Nenn Ah", p.d.fullAh, 200);
        check("4 Zellen, 2 Temperaturen (22 / -4), Schalter an, kein Alarm", p.d.cells.length == 4 && p.d.temps.length == 2 && p.d.temps[0] == 22 && p.d.temps[1] == -4
            && p.d.chgOn == 1 && p.d.disOn == 1 && p.d.alarm.isEmpty());
    }

    /** 75 Byte Nutzdaten wie bms_btbat.h (Klartext). */
    static byte[] btPayload() {
        byte[] q = new byte[75];
        q[0] = 0x01; q[1] = 0x54;
        for (int k = 0; k < 4; k++) be16(q, 12 + 2 * k, 3310 + k);
        be16(q, 44, 0xF002);
        q[48] = 60; q[49] = 61;
        q[54] = (byte) 0x80; q[55] = 0; q[56] = 0x1D; q[57] = 0x4C;   // -7,5 A
        be16(q, 62, 13245);
        be16(q, 67, 44);
        q[69] = 81;
        q[70] = 0; q[71] = 0x01; q[72] = (byte) 0x86; q[73] = (byte) 0xA0;   // 100000 mAh
        return q;
    }

    static String hexText(byte[] q, int key) {
        StringBuilder s = new StringBuilder(":");
        for (byte b : q) s.append(String.format("%02X", (b ^ key) & 0xFF));
        return s.append("~").toString();
    }

    static void berger() {
        System.out.println("Berger ASCII (selbst gebaut, keine Pruefsumme in der Firmware)");
        Fake l = new Fake().chr("FFF0", "FFF6", Link.P_NOTIFY | Link.P_WRITE);
        Berger p = new Berger("FFF0", "FFF6", "FFF6");
        check("match = 1", p.match(l) == 1);
        p.start(l);
        check("Anfrage " + new String(l.out.get(0)), new String(l.out.get(0)).equals(":015150000EFE~"));
        byte[] t = hexText(btPayload(), 0).getBytes();
        feed(p, l, "FFF6", t, 20);
        check("gueltig", p.d.valid);
        near("Spannung", p.d.volt, 13.245);
        near("Strom", p.d.amp, -7.5);
        near("SOC", p.d.soc, 81);
        near("Nenn Ah", p.d.fullAh, 100);
        check("4 Zellen, Temperaturen 20/21, Zyklen 44, kein Alarm", p.d.cells.length == 4 && p.d.temps.length == 2 && p.d.temps[0] == 20 && p.d.temps[1] == 21
            && p.d.cycles == 44 && p.d.alarm.isEmpty());
    }

    static void btbat() {
        System.out.println("BT-Battery (selbst gebaut, Schluessel 0x5A, Nullbytes und \"AT\" davor)");
        Fake l = new Fake().chr("FFF0", "FFF1", Link.P_NOTIFY | Link.P_WRITE).chr("FFF0", "FFF2", Link.P_WRITE_NR);
        l.name = "BT-Battery   ";
        BtBattery p2 = new BtBattery("FFF0", "FFF1", "FFF2"), p1 = new BtBattery("FFF0", "FFF1", "FFF1");
        check("match FFF2 = 2, FFF1 = 1", p2.match(l) == 2 && p1.match(l) == 1);
        l.mac = "10:23:81:00:00:01";
        check("MAC 10:23:81: match FFF2 = 1, FFF1 = 2", p2.match(l) == 1 && p1.match(l) == 2);
        p2.start(l);
        check("Anfrage an " + l.outChr.get(0), l.outChr.get(0).equals("FFF2") && new String(l.out.get(0)).equals(":015150000EFE~"));
        String s = "AT\r\n:0102~" + hexText(btPayload(), 0x5A);
        byte[] raw = s.getBytes();
        byte[] t = new byte[raw.length + 3];   // drei Nullbytes mitten im Hex-Text
        int cut = 40;
        System.arraycopy(raw, 0, t, 0, cut);
        System.arraycopy(raw, cut, t, cut + 3, raw.length - cut);
        feed(p2, l, "FFF1", t, 20);
        check("gueltig", p2.d.valid);
        near("Spannung", p2.d.volt, 13.245);
        near("Strom", p2.d.amp, -7.5);
        near("SOC", p2.d.soc, 81);
        near("Nenn Ah", p2.d.fullAh, 100);
        check("4 Zellen, Temperaturen 20/21, Zyklen 44, Zustand " + p2.d.extra.get("Zustand"), p2.d.cells.length == 4 && p2.d.temps.length == 2 && p2.d.temps[0] == 20
            && p2.d.cycles == 44 && "entlädt".equals(p2.d.extra.get("Zustand")));
    }

    static void matching() {
        System.out.println("Liste und Erkennung");
        List<Proto> all = ProtosA.list();
        check(all.size() + " Varianten", all.size() == 12);
        Fake l = new Fake().chr("FF00", "FF01", Link.P_READ | Link.P_NOTIFY).chr("FF00", "FF02", Link.P_READ | Link.P_WRITE_NR);
        l.name = "SX150Polar-B000000";
        l.mfr = 0x007B;
        l.mfrData = hex("02 FF FF 7D");
        StringBuilder s = new StringBuilder();
        int hits = 0;
        for (Proto p : all) {
            int m = p.match(l);
            if (m > 0) {
                hits++;
                s.append(p.id()).append(" [").append(p.variant()).append("] = ").append(m).append("; ");
            }
        }
        check("SX150Polar: nur JBD FF00 passt: " + s, hits == 1 && s.toString().startsWith("JBD [Dienst FF00, Notify FF01, Schreiben FF02] = 1"));
        Fake e = new Fake();
        int z = 0;
        for (Proto p : all) z += p.match(e);
        check("Geraet ohne Dienste: nichts passt", z == 0);
        Fake w = new Fake().chr("FF00", "FF01", Link.P_NOTIFY).chr("FF00", "FF02", Link.P_WRITE_NR);
        w.name = "ISP_1234";
        check("ISP_ (CARAWATER-Pumpe) wird nicht als JBD genommen", new Jbd("FF00", "FF01", "FF02").match(w) == 0);
    }
}
