package de.simpleopencamper.btcheck.proto;

import java.security.MessageDigest;
import java.util.Locale;

/**
 * CTEK Battery Sense (12-V-Batteriewaechter): freischalten mit MD5(Salt + Aufkleber-Code) auf das Unlock-Merkmal
 * (mit Bestaetigung), danach Spannung (2 Byte LE / 2048 = V) und Temperatur (1 Byte mit Vorzeichen / 2 = °C) lesen.
 * Die Lese-Merkmale brauchen eine verschluesselte Verbindung (Kopplung "Just Works") – die loest hier das Handy beim
 * ersten Lesen selbst aus. Der Code kommt aus Link.userCode(); ohne Code bleibt alles ungueltig. Nur lesen.
 */
public class Ctek extends Proto {
    static final String SVC = "812ca8ed-a177-4d74-aefa-70098c5416af";
    static final String UNLOCK = "a1d67c01-fe3f-01bf-7d49-7dbdc43b02a6";
    static final String VOLT = "631994f8-fd2e-48bf-af8f-e86320e17d94";
    static final String TEMP = "b5634099-97c4-4f37-adf3-771246e77754";
    private static final byte[] SALT = hex("E1 DA 71 95 EC ED 40 E4 BC 16 55 9E 9D E7 3B A4");

    private boolean unlocked;

    @Override
    public String id() {
        return "CTEK Battery Sense";
    }

    @Override
    public String variant() {
        return "Dienst 812ca8ed…, Freischalten a1d67c01…, Spannung 631994f8…, Temperatur b5634099…";
    }

    @Override
    public int match(Link l) {
        if (!l.hasService(SVC) || l.props(SVC, UNLOCK) == 0) return 0;
        boolean hit = ProtosC.advHasUuid128(l.adv(), SVC) || l.name().toUpperCase(Locale.ROOT).equals("CTEK");
        return hit ? 2 : 1;
    }

    @Override
    public int timeoutMs() {
        return 8000;   // Kopplung beim ersten Lesen braucht Zeit
    }

    /** Aufkleber-Code auf 16 Zeichen: Leerzeichen weg, Grossbuchstaben; 11-stellige Sender-ID bekommt "40149" davor. */
    static String code(String pin) {
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < pin.length(); i++)
            if (!Character.isWhitespace(pin.charAt(i))) s.append(Character.toUpperCase(pin.charAt(i)));
        if (s.length() == 11) s.insert(0, "40149");
        return s.length() == 16 ? s.toString() : "";
    }

    /** Freischalt-Wert: MD5(Salt + Code-ASCII), 16 Byte. */
    static byte[] unlockValue(String code16) {
        try {
            MessageDigest md = MessageDigest.getInstance("MD5");
            md.update(SALT);
            md.update(ProtosC.ascii(code16));
            return md.digest();
        } catch (Exception e) {
            return null;
        }
    }

    @Override
    public void start(Link l) {
        unlocked = false;
        String c = code(l.userCode() == null ? "" : l.userCode());
        if (c.isEmpty()) {
            l.log("CTEK: Aufkleber-Code (11 oder 16 Zeichen) nötig");
            return;
        }
        byte[] v = unlockValue(c);
        if (v == null) {
            l.log("CTEK: MD5 nicht verfügbar");
            return;
        }
        l.writeResp(SVC, UNLOCK, v);
        unlocked = true;
        readAll(l);
    }

    @Override
    public void poll(Link l) {
        if (!unlocked) start(l);   // Code inzwischen eingegeben?
        else readAll(l);
    }

    private void readAll(Link l) {
        if ((l.props(SVC, VOLT) & Link.P_READ) != 0) l.read(SVC, VOLT);
        if ((l.props(SVC, TEMP) & Link.P_READ) != 0) l.read(SVC, TEMP);
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (!unlocked || data == null || chr == null) return;
        if (TEMP.equals(chr)) {
            if (data.length >= 1) d.temps = new double[] {data[0] / 2.0};
            return;
        }
        if (!VOLT.equals(chr) || data.length < 2) return;
        double volt = le16(data, 0) / 2048.0;
        d.volt = volt;
        // Ladezustand grob aus der Spannung (11,55 V ~ 0 %, 12,83 V ~ 100 %) – nur Schaetzung
        long soc = Math.round((volt - 11.55) * 78.0);
        d.soc = soc < 0 ? 0 : soc > 100 ? 100 : soc;
        d.extra.put("Hinweis", "Ladezustand nur aus der Spannung geschätzt");
        d.ok(l.now());
    }
}
