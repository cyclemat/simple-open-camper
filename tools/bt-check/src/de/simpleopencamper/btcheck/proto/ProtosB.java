package de.simpleopencamper.btcheck.proto;

import java.util.ArrayList;
import java.util.List;

/** Gruppe B: Super B, Power Quarry, Renogy (Akku, Shunts), Eco-Worthy, Vatrer, Enerdrive/TBS. */
public final class ProtosB {
    private ProtosB() {
    }

    /** Neue Instanzen aller Varianten; eindeutige Dienste zuerst, das stumme Eco-Worthy (FFF0) und Passive zuletzt. */
    public static List<Proto> list() {
        List<Proto> p = new ArrayList<>();
        p.add(new SuperB());
        p.add(new SuperB2());
        p.add(new Tbs());
        p.add(new Vatrer());
        p.add(new PowerQuarry(false));
        p.add(new PowerQuarry(true));
        p.add(new Renogy(false));
        p.add(new Renogy(true));
        p.add(new RenogyShunt500());
        p.add(new EcoWorthy());
        p.add(new RenogyShunt());
        return p;
    }
}
