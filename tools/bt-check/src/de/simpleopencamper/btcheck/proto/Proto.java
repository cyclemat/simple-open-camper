package de.simpleopencamper.btcheck.proto;

/**
 * Ein Akku-Protokoll in genau einer Dienst-Anordnung (fuer jede Anordnung eine eigene Instanz).
 * Nur lesen: ein Protokoll schickt ausschliesslich Abfragen (und, wo noetig, die Anmeldung), nie Schalt- oder
 * Einstellbefehle.
 */
public abstract class Proto {
    public final BatData d = new BatData();

    /** Kurzname, so wie der Typ im Panel heisst, z. B. "JBD". */
    public abstract String id();

    /** Anordnung fuer die Anzeige, z. B. "Dienst FF00, Notify FF01, Schreiben FF02". */
    public abstract String variant();

    /**
     * Passt das Geraet? 0 = nein (Dienst fehlt), 1 = Anordnung passt, 2 = zusaetzlich passt Name/Hersteller-ID.
     * Nur bei > 0 wird start() aufgerufen.
     */
    public abstract int match(Link l);

    /** Erste Abfrage(n) schicken (bzw. Anmeldung beginnen). Zustand vorher zuruecksetzen. */
    public abstract void start(Link l);

    /** Wird im Live-Betrieb etwa alle 2 s aufgerufen: naechste Abfrage schicken. */
    public void poll(Link l) {
        start(l);
    }

    /** Notify/Indicate oder Leseergebnis von Eintrag chr (Kurzform). Rahmen selbst zusammensetzen und pruefen. */
    public abstract void onData(String chr, byte[] data, Link l);

    /** true: sendet nie selbst, wertet nur aus, was das Geraet von allein schickt. */
    public boolean passive() {
        return false;
    }

    /** So lange wartet die Erkennung nach start() auf d.valid. */
    public int timeoutMs() {
        return 2500;
    }

    // ---- Helfer
    protected static int u8(byte[] b, int i) {
        return b[i] & 0xFF;
    }

    protected static int be16(byte[] b, int i) {
        return ((b[i] & 0xFF) << 8) | (b[i + 1] & 0xFF);
    }

    protected static int be16s(byte[] b, int i) {
        return (short) be16(b, i);
    }

    protected static int le16(byte[] b, int i) {
        return ((b[i + 1] & 0xFF) << 8) | (b[i] & 0xFF);
    }

    protected static int le16s(byte[] b, int i) {
        return (short) le16(b, i);
    }

    protected static long be32(byte[] b, int i) {
        return ((long) be16(b, i) << 16) | be16(b, i + 2);
    }

    protected static long le32(byte[] b, int i) {
        return ((long) le16(b, i + 2) << 16) | le16(b, i);
    }

    protected static byte[] hex(String s) {
        s = s.replace(" ", "");
        byte[] b = new byte[s.length() / 2];
        for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
        return b;
    }

    /** Modbus-CRC16 (0xA001), Ergebnis wie auf der Leitung: niederwertiges Byte zuerst senden. */
    protected static int crc16(byte[] b, int off, int len) {
        int crc = 0xFFFF;
        for (int i = off; i < off + len; i++) {
            crc ^= b[i] & 0xFF;
            for (int k = 0; k < 8; k++) crc = (crc & 1) != 0 ? (crc >>> 1) ^ 0xA001 : crc >>> 1;
        }
        return crc;
    }
}
