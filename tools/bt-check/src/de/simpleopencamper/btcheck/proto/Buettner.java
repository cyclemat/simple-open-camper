package de.simpleopencamper.btcheck.proto;

import java.util.Map;
import java.util.TreeMap;

/**
 * Büttner / Dometic N-BUS über Bluetooth (BETA): Telit Terminal I/O, Dienst FEFB, kreditbasiert. NUR LESEN.
 * Merkmale 0000xxxx-0000-1000-8000-008025000000: 0001 Schreiben, 0002 Daten (Notify), 0003 Kredite geben,
 * 0004 Kredite vom Geraet (Indicate), 0009 MTU zurueckschreiben, 000A MTU vom Geraet (Indicate).
 * Ablauf: 255 Kredite geben -> nach 700 ms "APP+AEN=<Token>" -> "MST+AEN" -> "APP+NET" -> "APP+RDN=1" -> alle 8 s
 * "APP+NET". Werte als 8-Byte-Rahmen '#' Familie 85 (TEMPRA-Akku), ohne Pruefsumme. Das Token (15 Zeichen aus der
 * Original-App) kommt aus Link.userCode(). Schalt-/Einstellbefehle sind bewusst nicht enthalten.
 * Die Firmware abonniert in fester Reihenfolge 000A, 0004, 0002 – hier schaltet die App die Meldungen selbst ein.
 */
public class Buettner extends Proto {
    static final String SVC = "FEFB";
    static final String C_WR = u(1), C_NT = u(2), C_CRD = u(3), C_CI = u(4), C_MW = u(9), C_MI = u(10);

    private int st;             // 1 AEN senden, 2 auf MST+AEN warten, 3 NET senden, 4 RDN senden, 5 laeuft
    private int auth;           // 0 offen, 1 MST+AEN, 2 MST+ANE (abgelehnt), 3 MST+WAI (warten)
    private int aen;            // AEN-Versuche
    private int tx;             // Kredite vom Geraet – gehoeren zur Verbindung, start() setzt sie nicht zurueck
    private int rxc;            // Kredite, die wir dem Geraet gegeben haben (Rest)
    private long t0, ka;
    private boolean t14, stopped, said;
    private String token = "";
    private final Map<Integer, Long> alarms = new TreeMap<>();

    private static String u(int x) {
        return String.format("0000%04x-0000-1000-8000-008025000000", x);
    }

    @Override
    public String id() {
        return "Büttner / Dometic (Bluetooth)";
    }

    @Override
    public String variant() {
        return "Dienst FEFB (Telit Terminal I/O), Schreiben 0001, Notify 0002, Kredite 0003/0004";
    }

    @Override
    public int match(Link l) {
        if (!l.hasService(SVC) || l.props(SVC, C_WR) == 0 || l.props(SVC, C_CRD) == 0 || l.props(SVC, C_CI) == 0) return 0;
        if ((l.props(SVC, C_NT) & (Link.P_NOTIFY | Link.P_INDICATE)) == 0) return 0;
        byte[] m = l.mfrData();
        boolean m1485 = l.mfrId() == 0x0845 && m != null && m.length >= 2 && (m[0] & 0xFF) == 0x14 && (m[1] & 0xFF) == 0x85;
        return m1485 || ProtosC.advHasUuid16(l.adv(), 0xFEFB) ? 2 : 1;
    }

    @Override
    public int timeoutMs() {
        return 12000;   // Anmeldung in mehreren Schritten
    }

    @Override
    public void start(Link l) {
        auth = 0;
        aen = 0;
        t14 = false;
        stopped = false;
        said = false;
        token = l.userCode() == null ? "" : l.userCode().trim();
        l.writeResp(SVC, C_CRD, new byte[] {(byte) 0xFF});   // 255 Kredite geben
        rxc = 255;
        st = 1;
        t0 = l.now();
        ka = t0;
    }

    @Override
    public void poll(Link l) {
        step(l);
    }

    /** Ein Befehl an 0001 in Stuecken zu 20 Byte; jedes Stueck kostet einen Kredit des Geraets. */
    private boolean send(Link l, String cmd) {
        byte[] b = ProtosC.ascii(cmd);
        int chunks = (b.length + 19) / 20;
        if (tx < chunks) {
            if (!said) l.log("Büttner: noch keine Kredite vom Gerät (0004)");
            said = true;
            return false;
        }
        for (int off = 0; off < b.length; off += 20) {
            byte[] c = new byte[Math.min(20, b.length - off)];
            System.arraycopy(b, off, c, 0, c.length);
            l.write(SVC, C_WR, c);
        }
        tx -= chunks;
        return true;
    }

    /** Zustandsautomat (wie bu_poll); laeuft bei poll() und nach jeder Meldung des Geraets. */
    private void step(Link l) {
        if (stopped || st == 0) return;
        long now = l.now();
        if (rxc <= 32) {   // Kredite auffuellen
            l.writeResp(SVC, C_CRD, new byte[] {(byte) (255 - rxc)});
            rxc = 255;
        }
        switch (st) {
            case 1:   // 700 ms nach dem Kredit-Geben anmelden
                if (now - t0 < 700) break;
                if (token.isEmpty()) {
                    if (!said) l.log("Büttner: Token nötig (15 Zeichen aus der Original-App, „APP+AEN=…“)");
                    said = true;
                    break;
                }
                if (send(l, "APP+AEN=" + token)) {
                    st = 2;
                    aen++;
                    t0 = now;
                }
                break;
            case 2:   // auf MST+AEN warten
                if (auth == 1) {
                    auth = 0;
                    st = 3;
                    t0 = now;
                    step(l);
                } else if (auth == 2) {
                    l.log("Büttner: Zugang abgelehnt – Token prüfen");
                    stopped = true;
                } else if (now - t0 >= 4000) {   // keine/Wartemeldung: erneut senden, nach 6 Versuchen Schluss
                    if (aen >= 6) {
                        l.log(auth == 3 ? "Büttner: Gerät beschäftigt – Anzeige/Einstellungen am Gerät prüfen"
                                : "Büttner: keine Antwort auf die Anmeldung");
                        stopped = true;
                    } else if (send(l, "APP+AEN=" + token)) {
                        aen++;
                        t0 = now;
                        auth = 0;
                    }
                }
                break;
            case 3:   // Teilnehmerliste anfordern
                if (send(l, "APP+NET")) {
                    st = 4;
                    t0 = now;
                    ka = now;
                }
                break;
            case 4:   // Live-Datenstrom ein
                if (now - t0 < 300) break;
                if (send(l, "APP+RDN=1")) {
                    st = 5;
                    t0 = now;
                    ka = now;
                }
                break;
            case 5:   // laeuft: alle 8 s wachhalten
                if (now - ka >= 8000 && send(l, "APP+NET")) ka = now;
                break;
            default:
                break;
        }
    }

    @Override
    public void onData(String chr, byte[] dt, Link l) {
        if (chr == null || dt == null || dt.length == 0) return;
        if (C_CI.equals(chr)) {   // Kredite vom Geraet (addieren, Deckel 255)
            tx = Math.min(255, tx + (dt[0] & 0xFF));
        } else if (C_MI.equals(chr)) {   // UART-MTU des Geraets unveraendert zurueckschreiben
            if (dt.length >= 2 && l.props(SVC, C_MW) != 0) l.writeResp(SVC, C_MW, new byte[] {dt[0], dt[1]});
        } else if (C_NT.equals(chr)) {
            rx(dt, l);
        } else return;
        step(l);
    }

    /** Daten-Notify: '#'-Rahmen (8 Byte, auch mehrere), "MST+…" = Textantwort, "+++" = Geraet hat getrennt. */
    private void rx(byte[] dt, Link l) {
        if (st == 0) return;
        if (--rxc < 0) rxc = 0;   // diese Notify hat einen unserer Kredite verbraucht
        int n = dt.length;
        if (n >= 3 && dt[0] == '+' && dt[1] == '+' && dt[2] == '+') {
            l.log("Büttner: Gerät hat getrennt (+++)");
            stopped = true;
            return;
        }
        if (n >= 7 && dt[0] == 'M' && dt[1] == 'S' && dt[2] == 'T' && dt[3] == '+') {
            String a = "" + (char) dt[4] + (char) dt[5] + (char) dt[6];
            if (a.equals("AEN")) auth = 1;
            else if (a.equals("ANE")) auth = 2;
            else if (a.equals("WAI")) auth = 3;
            return;
        }
        boolean any = false;
        for (int i = 0; i + 8 <= n; ) {
            if (dt[i] != '#') {   // nicht ausgerichtet: ein Byte weiterruecken
                i++;
                continue;
            }
            if ((dt[i + 1] & 0xFF) == 0x85) {   // andere Familien (Solar, DC-DC, Netzlader, Wechselrichter) nicht ausgewertet
                apply85(dt[i + 3] & 0xFF, dt, i + 4);
                any = true;
            }
            i += 8;
        }
        if (any) d.ok(l.now());
    }

    /** Ein Messwert der Familie 85: Datentyp reg, vier Wertbytes ab v[o]. */
    private void apply85(int reg, byte[] v, int o) {
        int w12 = be16(v, o), w34 = be16(v, o + 2), b0 = u8(v, o), b1 = u8(v, o + 1);
        switch (reg) {
            case 0x02:   // Aufbaubatterie: Spannung W1W2, Strom W3W4 (Bit 15 = Entladen)
                if (w12 != 0xFFFF && w12 > 500) d.volt = w12 / 100.0;
                if (w34 != 0 && w34 != 0xFFFF) d.amp = ((w34 & 0x8000) != 0 ? -(w34 & 0x7FFF) : w34) / 100.0;
                break;
            case 0x07: if (w34 != 0 && w34 != 0xFFFF) d.fullAh = w34; break;   // Nennkapazitaet Ah
            case 0x0B: if (b0 <= 100) d.soc = b0; break;
            case 0x0C: if (!t14 && w12 != 0 && w12 != 0xFFFF) d.temps = new double[] {(w12 - 500) / 10.0}; break;   // traege
            case 0x0E: if (b0 <= 100) d.extra.put("Gesundheit", b0 + ProtosC.SP + "%"); break;
            case 0x14: {   // drei Temperaturfuehler (°C = Byte - 50); die Firmware zeigt nur den ersten
                t14 = true;
                int cnt = 0;
                double[] t = new double[3];
                for (int k = 0; k < 3; k++)
                    if (u8(v, o + k) != 0xFF) t[cnt++] = u8(v, o + k) - 50;
                if (b0 != 0xFF) {
                    d.temps = new double[cnt];
                    System.arraycopy(t, 0, d.temps, 0, cnt);
                }
                break;
            }
            case 0x34: {   // Zeit bis voll (W1W2) / bis leer (W3W4) in Minuten, FFFF = inaktiv
                int min = w34 != 0xFFFF ? w34 : w12 != 0xFFFF ? w12 : -1;
                if (min >= 0) d.extra.put(w34 != 0xFFFF ? "Zeit bis leer" : "Zeit bis voll", min / 60 + ProtosC.SP + "h " + min % 60 + ProtosC.SP + "min");
                break;
            }
            case 0x36: if (w12 != 0xFFFF) d.extra.put("Restenergie", w12 + ProtosC.SP + "Wh"); break;
            case 0x56: cell(0, w12); cell(1, w34); break;
            case 0x57: cell(2, w12); cell(3, w34); break;
            case 0x60: {   // Status: W1 Bits 7-6 = Zustand (1 ein, 2 Standby), W2 Bit 1 DC-DC-Lader, Bit 0 Heizung
                int z = b0 >> 6;
                String s = z == 1 ? "Ein" : z == 2 ? "Standby" : "Aus";
                if ((b1 & 0x02) != 0) s += ", Ladebooster aktiv";
                if ((b1 & 0x01) != 0) s += ", Heizung ein";
                d.extra.put("Zustand", s);
                break;
            }
            case 0xF0: case 0xF1: case 0xF2: {   // Alarm-/Fehlerbits (32 Bit); Bedeutung der Bits nicht belegt -> als Zahl
                alarms.put(reg, be32(v, o));
                StringBuilder s = new StringBuilder();
                for (Map.Entry<Integer, Long> e : alarms.entrySet())
                    if (e.getValue() != 0)
                        s.append(s.length() > 0 ? ", " : "").append(String.format("Fehlerbits %02X: 0x%08X", e.getKey(), e.getValue()));
                d.alarm = s.toString();
                break;
            }
            default:
                break;
        }
    }

    private void cell(int i, int mv) {
        if (d.cells.length <= i) {
            double[] c = new double[i % 2 == 0 ? i + 2 : i + 1];
            System.arraycopy(d.cells, 0, c, 0, d.cells.length);
            d.cells = c;
        }
        if (mv != 0 && mv != 0xFFFF) d.cells[i] = mv / 1000.0;
    }
}
