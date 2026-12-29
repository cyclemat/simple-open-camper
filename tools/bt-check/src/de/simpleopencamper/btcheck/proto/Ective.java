package de.simpleopencamper.btcheck.proto;

/**
 * ECTIVE / Olys / Antarion Solar (BETA, Solarladeregler): Dienst 18F0, Notify 2AF0, Schreiben 2AF1. "OK" an 2AF1,
 * darauf kommt ein 39-stelliger ASCII-Dezimalrahmen (20 + 19 Zeichen) ohne Trennzeichen und ohne Pruefsumme:
 * [0..2] Ladestrom /10 A, [3..5] Batteriespannung /10 V, [6..8] PV-Leistung W, [9..13] geladene Ah, [14..19] Energie Wh,
 * [20..22] PV-Spannung /10 V, [23][24] Ladezustand, [25..28] Alarme, [29] Last an, [30..32] Laststrom /10 A,
 * [33..35] Lastspannung /10 V, [36..38] Lastleistung W.
 */
public class Ective extends Proto {
    private final StringBuilder run = new StringBuilder();   // laufende Ziffernfolge seit der letzten Abfrage
    private boolean taken;

    @Override
    public String id() {
        return "ECTIVE / Olys / Antarion Solar";
    }

    @Override
    public String variant() {
        return "Dienst 18F0, Notify 2AF0, „OK“ an 2AF1";
    }

    @Override
    public int match(Link l) {
        if ((l.props("18F0", "2AF0") & (Link.P_NOTIFY | Link.P_INDICATE)) == 0) return 0;
        return l.name().equalsIgnoreCase("Solar regulator") ? 2 : 1;
    }

    @Override
    public int timeoutMs() {
        return 3000;
    }

    @Override
    public void start(Link l) {
        run.setLength(0);
        taken = false;
        if (l.props("18F0", "2AF1") != 0) l.write("18F0", "2AF1", new byte[] {'O', 'K'});
        else l.log("ECTIVE: kein Schreibkanal (2AF1)");
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (!"2AF0".equals(chr) || data == null || taken) return;
        // ersten Lauf aus 39 aufeinanderfolgenden Ziffern nach der Abfrage nehmen (wie die Firmware)
        for (byte b : data) {
            if (b >= '0' && b <= '9') {
                run.append((char) b);
                if (run.length() >= 39) break;
            } else run.setLength(0);
        }
        if (run.length() < 39) return;
        taken = true;
        apply(run.toString(), l);
    }

    private static int num(String f, int a, int n) {
        return Integer.parseInt(f.substring(a, a + n));
    }

    private void apply(String f, Link l) {
        d.volt = num(f, 3, 3) / 10.0;   // Batteriespannung = Ausgang des Reglers
        d.amp = num(f, 0, 3) / 10.0;    // Ladestrom in den Akku
        d.extra.put("PV-Spannung", ProtosC.f(num(f, 20, 3) / 10.0, 1, "V"));
        d.extra.put("PV-Leistung", num(f, 6, 3) + ProtosC.SP + "W");
        boolean full = f.charAt(23) == '0' && f.charAt(24) == '1', chg = f.charAt(23) == '0' && f.charAt(24) == '0';
        d.extra.put("Laden", full ? "voll (Erhaltung)" : chg ? "lädt" : "lädt nicht");
        d.extra.put("Geladen", num(f, 9, 5) + ProtosC.SP + "Ah");
        d.extra.put("Ertrag gesamt", num(f, 14, 6) + ProtosC.SP + "Wh");
        d.extra.put("Last", f.charAt(29) != '0' ? "an" : "aus");
        d.extra.put("Laststrom", ProtosC.f(num(f, 30, 3) / 10.0, 1, "A"));
        d.extra.put("Lastspannung", ProtosC.f(num(f, 33, 3) / 10.0, 1, "V"));
        d.extra.put("Lastleistung", num(f, 36, 3) + ProtosC.SP + "W");
        StringBuilder al = new StringBuilder();
        String[] names = {"Regler heiß", "Batterie Überspannung", "PV Überspannung", "Batterie Unterspannung"};
        for (int k = 0; k < 4; k++)
            if (f.charAt(25 + k) != '0') al.append(al.length() > 0 ? ", " : "").append(names[k]);
        d.alarm = al.toString();
        d.ok(l.now());
    }
}
