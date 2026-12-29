package de.simpleopencamper.btcheck.proto;

import java.util.LinkedHashMap;
import java.util.Map;

/** Ausgewertete Werte eines Geraets. Unbekanntes bleibt NaN bzw. -1. */
public class BatData {
    /** true, sobald mindestens ein gepruefter (Pruefsumme/Rahmen) Datensatz ausgewertet wurde. */
    public boolean valid;
    /** Zeitpunkt des letzten gueltigen Datensatzes (Link.now()). */
    public long stamp;

    /** Gesamtspannung in V. */
    public double volt = Double.NaN;
    /** Strom in A, positiv = laden, negativ = entladen. */
    public double amp = Double.NaN;
    /** Ladezustand in %. */
    public double soc = Double.NaN;
    /** Restkapazitaet / Nennkapazitaet in Ah. */
    public double remAh = Double.NaN, fullAh = Double.NaN;
    /** Zellspannungen in V. */
    public double[] cells = new double[0];
    /** Temperaturen in Grad C. */
    public double[] temps = new double[0];
    /** Ladezyklen, -1 = unbekannt. */
    public int cycles = -1;
    /** Lade-/Entlade-Schalter: 1 an, 0 aus, -1 unbekannt. */
    public int chgOn = -1, disOn = -1;
    /** Schutz-/Fehlermeldungen als Text, "" = keine. */
    public String alarm = "";
    /** Weitere Werte: Bezeichnung -> fertiger Text mit Einheit (z. B. "Firmware" -> "1.2"). */
    public final Map<String, String> extra = new LinkedHashMap<>();

    public void ok(long now) {
        valid = true;
        stamp = now;
    }
}
