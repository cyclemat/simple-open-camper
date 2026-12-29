package de.simpleopencamper.btcheck.proto;

/**
 * intAct Battery-Guard GL10 (BETA): reiner Spannungssender. Dienst 1814, Merkmal 2A53 (Notify): Byte 0 Flags,
 * Byte 1-2 Spannung in mV (Little-Endian). Keine Pruefsumme. Nur zuhoeren.
 */
public class Intact extends Proto {
    @Override
    public String id() {
        return "intAct Battery-Guard";
    }

    @Override
    public String variant() {
        return "Dienst 1814, Notify 2A53, nur zuhören";
    }

    @Override
    public int match(Link l) {
        if ((l.props("1814", "2A53") & (Link.P_NOTIFY | Link.P_INDICATE)) == 0) return 0;
        // Dienst 1814 haben auch Laufsensoren -> der Name entscheidet
        return l.name().equalsIgnoreCase("BLE-VoltageCheck") ? 2 : 1;
    }

    @Override
    public boolean passive() {
        return true;
    }

    @Override
    public int timeoutMs() {
        return 3000;
    }

    @Override
    public void start(Link l) {
    }

    @Override
    public void poll(Link l) {
    }

    @Override
    public void onData(String chr, byte[] data, Link l) {
        if (!"2A53".equals(chr) || data == null || data.length < 3) return;
        int off = data.length - 3;   // juengsten 3-Byte-Rahmen nehmen (wie die Firmware)
        double volt = le16(data, off + 1) / 1000.0;
        if (!(volt > 1.0)) return;
        int type = volt < 9.0 ? 6 : volt < 18.0 ? 12 : 24;
        double n = volt * 12.0 / type;   // auf 12-V-Ebene normiert
        long soc = Math.round((n - 11.8) / (12.7 - 11.8) * 100.0);
        d.volt = volt;
        d.soc = soc < 0 ? 0 : soc > 100 ? 100 : soc;
        String st = n < 12.03 ? "tiefentladen" : n < 12.09 ? "entladen" : n < 12.51 ? "teilgeladen" : "geladen";
        d.extra.put("Zustand", st + " (" + type + ProtosC.SP + "V)");
        d.extra.put("Hinweis", "Ladezustand nur aus der Spannung geschätzt (Blei)");
        d.ok(l.now());
    }
}
