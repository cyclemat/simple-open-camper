package de.simpleopencamper.btcheck.proto;

import java.util.Locale;

/** Kleine Helfer der Gruppe B (Super B, Power Quarry, Renogy, Eco-Worthy, Vatrer, TBS). */
final class UtilB {
    /** Schmales Leerzeichen vor Einheiten. */
    static final String SP = "\u202F";

    private UtilB() {
    }

    /** Name in Grossbuchstaben, nie null. */
    static String up(String s) {
        return s == null ? "" : s.toUpperCase(Locale.ROOT);
    }

    /** Zahl mit Dezimalkomma. */
    static String f(double v, int dec) {
        return String.format(Locale.GERMANY, "%." + dec + "f", v);
    }

    /** Sekunden als "3:07 h". */
    static String dur(long sec) {
        long min = sec / 60;
        return String.format(Locale.ROOT, "%d:%02d", min / 60, min % 60) + SP + "h";
    }

    static String hex(byte[] b, int off, int len) {
        StringBuilder s = new StringBuilder();
        for (int i = off; i < off + len && i < b.length; i++) {
            if (s.length() > 0) s.append(' ');
            s.append(String.format(Locale.ROOT, "%02X", b[i] & 0xFF));
        }
        return s.toString();
    }

    static boolean startsAny(String u, String... pre) {
        for (String p : pre) if (u.startsWith(p)) return true;
        return false;
    }

    /** Text aus Registern/Eintraegen: nur druckbare Zeichen, Leerzeichen vorn und hinten weg. */
    static String text(byte[] d, int off, int len) {
        StringBuilder s = new StringBuilder();
        for (int i = off; i < off + len && i < d.length; i++) {
            int ch = d[i] & 0xFF;
            if (ch > 0x20 && ch < 0x7F) s.append((char) ch);
            else if (ch == ' ' && s.length() > 0) s.append(' ');
        }
        while (s.length() > 0 && s.charAt(s.length() - 1) == ' ') s.setLength(s.length() - 1);
        return s.toString();
    }

    /** "AA:BB:CC:DD:EE:FF" -> 6 Byte, null wenn nicht lesbar. */
    static byte[] mac(String mac) {
        if (mac == null) return null;
        String[] p = mac.split(":");
        if (p.length != 6) return null;
        byte[] m = new byte[6];
        try {
            for (int i = 0; i < 6; i++) m[i] = (byte) Integer.parseInt(p[i], 16);
        } catch (NumberFormatException e) {
            return null;
        }
        return m;
    }
}
