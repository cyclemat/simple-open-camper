package de.simpleopencamper.btcheck.proto;

import java.util.ArrayList;
import java.util.List;

/** Alle bekannten Protokolle in der Reihenfolge, in der sie probiert werden (verbreitete zuerst). */
public final class Protos {
    private Protos() {
    }

    /** Neue Instanzen aller Protokolle und Dienst-Anordnungen. */
    public static List<Proto> all() {
        List<Proto> l = new ArrayList<>();
        l.addAll(ProtosA.list());
        l.addAll(ProtosB.list());
        l.addAll(ProtosC.list());
        return l;
    }
}
