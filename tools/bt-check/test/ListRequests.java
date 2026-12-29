import de.simpleopencamper.btcheck.proto.Link;
import de.simpleopencamper.btcheck.proto.Proto;
import de.simpleopencamper.btcheck.proto.Protos;

import java.util.LinkedHashMap;
import java.util.Map;

/** Listet die ersten Anfragen aller Protokolle auf – dieselben, die die „breite Suche“ der App verschickt. */
public class ListRequests {
    public static void main(String[] a) {
        final Map<String, String> out = new LinkedHashMap<>();
        for (final Proto p : Protos.all()) {
            if (p.passive()) continue;
            Link cap = new Link() {
                public String name() { return a.length > 0 ? a[0] : "TEST"; }
                public String mac() { return "AA:BB:CC:DD:EE:FF"; }
                public byte[] adv() { return new byte[0]; }
                public int mfrId() { return -1; }
                public byte[] mfrData() { return new byte[0]; }
                public boolean hasService(String s) { return true; }
                public int props(String s, String c) { return 31; }
                public void write(String s, String c, byte[] d) {
                    StringBuilder h = new StringBuilder();
                    for (byte b : d) h.append(String.format("%02X ", b & 0xFF));
                    if (!out.containsKey(h.toString())) out.put(h.toString(), p.id() + " [" + c + "]");
                }
                public void writeResp(String s, String c, byte[] d) { write(s, c, d); }
                public void read(String s, String c) { }
                public void log(String x) { }
                public long now() { return System.currentTimeMillis(); }
                public String userCode() { return ""; }
            };
            try {
                p.start(cap);
                p.poll(cap);
                p.poll(cap);
            } catch (Throwable e) {
                System.out.println(p.id() + ": " + e);
            }
        }
        for (Map.Entry<String, String> e : out.entrySet()) System.out.println(e.getValue() + ": " + e.getKey());
        System.out.println(out.size() + " Anfragen");
    }
}
