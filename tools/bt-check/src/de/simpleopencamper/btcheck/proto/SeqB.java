package de.simpleopencamper.btcheck.proto;

/**
 * Grundlage fuer Frage-Antwort-Protokolle der Gruppe B: eine Abfrage nach der anderen, die naechste geht erst raus,
 * wenn die Antwort der vorigen geprueft ist (oder beim naechsten poll() als ausgeblieben gilt).
 */
public abstract class SeqB extends Proto {
    protected static final int MORE = 0, NEXT = 1, ABORT = 2;

    protected final byte[] rx = new byte[700];
    protected int rxLen;
    /** Laufender Schritt, -1 = keine Abfrage offen. */
    protected int step = -1;
    protected long sentAt;
    /** true bis der erste Durchlauf zu Ende ist. */
    protected boolean first = true;
    /** So lange gilt eine Abfrage als offen, bevor poll() weitergeht. */
    protected int waitMs = 1500;

    /** Ist chr der Eintrag, auf dem die Antworten kommen? */
    protected abstract boolean isRx(String chr);

    protected abstract int steps();

    /** Abfrage fuer Schritt s schicken; false = Schritt auslassen. */
    protected abstract boolean send(int s, Link l);

    /** Puffer rx[0..rxLen) auf die Antwort zu Schritt s pruefen: MORE, NEXT oder ABORT. */
    protected abstract int parse(int s, Link l);

    /** Antwort blieb aus: NEXT = naechster Schritt, ABORT = Durchlauf neu beginnen. */
    protected int onTimeout(int s, Link l) {
        return NEXT;
    }

    /** Zustand der Unterklasse zuruecksetzen. */
    protected void reset(Link l) {
    }

    @Override
    public void start(Link l) {
        reset(l);
        first = true;
        step = -1;
        run(0, l);
    }

    @Override
    public void poll(Link l) {
        if (step >= 0) {
            if (l.now() - sentAt < waitMs) return;
            // Rest des Durchlaufs; war es der letzte Schritt, gleich neu beginnen
            if (onTimeout(step, l) == NEXT && run(step + 1, l)) return;
        }
        run(0, l);
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (data == null || chr == null || !isRx(chr) || step < 0) return;
        if (data.length > rx.length) return;
        if (rxLen + data.length > rx.length) rxLen = 0;   // Muell: verwerfen
        System.arraycopy(data, 0, rx, rxLen, data.length);
        rxLen += data.length;
        int r;
        try {
            r = parse(step, l);
        } catch (RuntimeException e) {
            rxLen = 0;
            return;
        }
        if (r == NEXT) run(step + 1, l);
        else if (r == ABORT) step = -1;
    }

    /** Ab Schritt from die naechste Abfrage schicken; false = Durchlauf zu Ende. */
    private boolean run(int from, Link l) {
        for (int s = from; s < steps(); s++) {
            rxLen = 0;
            step = s;
            if (send(s, l)) {
                sentAt = l.now();
                return true;
            }
        }
        step = -1;
        first = false;
        return false;
    }

    // ---- Modbus-RTU

    /** Lese-Anfrage (FC 03) mit CRC. */
    protected static byte[] mbReq(int dev, int reg, int cnt) {
        byte[] q = {(byte) dev, 0x03, (byte) (reg >> 8), (byte) reg, (byte) (cnt >> 8), (byte) cnt, 0, 0};
        int c = crc16(q, 0, 6);
        q[6] = (byte) c;
        q[7] = (byte) (c >> 8);
        return q;
    }

    /** Antwort ADR 03 LEN DATEN CRC im Puffer suchen (addr 0 = jede Adresse); null = (noch) keine. */
    protected byte[] mbFind(int addr, int len) {
        int total = len + 5;
        for (int i = 0; i + total <= rxLen; i++) {
            if ((addr != 0 && u8(rx, i) != addr) || u8(rx, i + 1) != 0x03 || u8(rx, i + 2) != len) continue;
            int c = crc16(rx, i, total - 2);
            if (u8(rx, i + total - 2) != (c & 0xFF) || u8(rx, i + total - 1) != (c >> 8)) continue;
            byte[] d = new byte[len];
            System.arraycopy(rx, i + 3, d, 0, len);
            return d;
        }
        return null;
    }

    /** Fehlerantwort ADR 83 CODE CRC im Puffer? */
    protected boolean mbError(int addr) {
        for (int i = 0; i + 5 <= rxLen; i++) {
            if ((addr != 0 && u8(rx, i) != addr) || u8(rx, i + 1) != 0x83) continue;
            int c = crc16(rx, i, 3);
            if (u8(rx, i + 3) == (c & 0xFF) && u8(rx, i + 4) == (c >> 8)) return true;
        }
        return false;
    }
}
