package de.simpleopencamper.btcheck.proto;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Gruppe C (Sonderfaelle): Liste der Protokolle und gemeinsame Helfer. Liontron (nur Werbepakete) siehe Liontron.fromAdv(). */
public final class ProtosC {
    private ProtosC() {
    }

    /** Neue Instanzen aller Varianten; Eindeutiges (eigene Dienste) zuerst, das Allgemeine (FFF0/FFE0) zuletzt. */
    public static List<Proto> list() {
        List<Proto> r = new ArrayList<>();
        r.add(new Ctek());
        r.add(new Buettner());
        r.add(new Ective());
        r.add(new Intact());
        r.add(new WattCycle());
        r.add(new SmartBat());
        r.add(new Offgridtec());
        return r;
    }

    // ---- Helfer (paketintern)

    /** Schmales geschuetztes Leerzeichen zwischen Zahl und Einheit. */
    static final String SP = "\u202F";

    /** Zahl mit Dezimalkomma und Einheit, z. B. "13,30 V". */
    static String f(double v, int dec, String unit) {
        return String.format(Locale.GERMANY, "%." + dec + "f", v) + SP + unit;
    }

    /** Bytes 1:1 als Zeichen (Latin-1). */
    static String latin1(byte[] b) {
        StringBuilder s = new StringBuilder(b.length);
        for (byte x : b) s.append((char) (x & 0xFF));
        return s.toString();
    }

    static byte[] ascii(String s) {
        byte[] b = new byte[s.length()];
        for (int i = 0; i < b.length; i++) b[i] = (byte) s.charAt(i);
        return b;
    }

    /** Sucht in den Werbedaten (AD-Strukturen) den ersten Eintrag eines Typs; liefert dessen Daten oder null. */
    static byte[] advField(byte[] adv, int type, int nth) {
        if (adv == null) return null;
        for (int i = 0; i + 1 < adv.length; ) {
            int len = adv[i] & 0xFF;
            if (len == 0 || i + 1 + len > adv.length) break;
            if ((adv[i + 1] & 0xFF) == type && nth-- == 0) {
                byte[] r = new byte[len - 1];
                System.arraycopy(adv, i + 2, r, 0, len - 1);
                return r;
            }
            i += 1 + len;
        }
        return null;
    }

    /** Wird der 16-Bit-Dienst beworben (AD-Typ 02/03)? */
    static boolean advHasUuid16(byte[] adv, int uuid) {
        for (int type = 2; type <= 3; type++)
            for (int n = 0; ; n++) {
                byte[] f = advField(adv, type, n);
                if (f == null) break;
                for (int i = 0; i + 1 < f.length; i += 2)
                    if (((f[i] & 0xFF) | (f[i + 1] & 0xFF) << 8) == uuid) return true;
            }
        return false;
    }

    /** Wird der 128-Bit-Dienst beworben (AD-Typ 06/07)? uuid klein mit Bindestrichen. */
    static boolean advHasUuid128(byte[] adv, String uuid) {
        String h = uuid.replace("-", "");
        if (h.length() != 32) return false;
        byte[] want = new byte[16];
        for (int i = 0; i < 16; i++) want[15 - i] = (byte) Integer.parseInt(h.substring(2 * i, 2 * i + 2), 16);   // im Funk LSB zuerst
        for (int type = 6; type <= 7; type++)
            for (int n = 0; ; n++) {
                byte[] f = advField(adv, type, n);
                if (f == null) break;
                for (int i = 0; i + 16 <= f.length; i += 16) {
                    boolean eq = true;
                    for (int k = 0; k < 16 && eq; k++) eq = f[i + k] == want[k];
                    if (eq) return true;
                }
            }
        return false;
    }

    /** Enthalten die Werbedaten Dienstdaten (AD-Typ 16/20/21)? */
    static boolean advHasServiceData(byte[] adv) {
        return advField(adv, 0x16, 0) != null || advField(adv, 0x20, 0) != null || advField(adv, 0x21, 0) != null;
    }
}
