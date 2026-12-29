package de.simpleopencamper.btcheck.proto;

import java.util.ArrayList;
import java.util.List;

/** Gruppe A: JBD, JK, Daly/Bulltron, LiTime, ANT, Berger, BT-Battery – je Dienst-Anordnung eine neue Instanz. */
public final class ProtosA {
    private static final String NUS = "-b5a3-f393-e0a9-e50e24dcca9e";

    private ProtosA() {
    }

    public static List<Proto> list() {
        List<Proto> p = new ArrayList<>();
        // JBD in der Reihenfolge der Firmware (die Berger-Anordnung meldet 2 nur bei Namen "11608…"/"BER11608…")
        p.add(new Jbd("FF00", "FF01", "FF02"));
        p.add(new Jbd("FFF0", "FFF1", "FFF2"));
        p.add(new Jbd("FFE0", "FFE1", "FFE1"));
        p.add(new Jbd("FFF0", "FFF2", "FFF1"));
        p.add(new Jk("FFE0", "FFE1", "FFE1"));
        p.add(new Daly("FFF0", "FFF1", "FFF2"));
        p.add(new LiTime("FFE0", "FFE1", "FFE2"));
        p.add(new Ant("FFE0", "FFE1", "FFE1"));
        p.add(new BtBattery("FFF0", "FFF1", "FFF2"));
        p.add(new BtBattery("FFF0", "FFF1", "FFF1"));
        p.add(new Berger("FFF0", "FFF6", "FFF6"));
        p.add(new Berger("6e40fff0" + NUS, "6e40fff1" + NUS, "6e40fff2" + NUS));
        return p;
    }
}
