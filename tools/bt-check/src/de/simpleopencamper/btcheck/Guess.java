package de.simpleopencamper.btcheck;

import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;

/**
 * Sucht in empfangenen Paketen eines unbekannten Geraets nach Feldern, die wie Akku-Werte aussehen.
 * Das sind Vermutungen fuer die Protokoll-Analyse, keine Messwerte.
 */
final class Guess {
    private Guess() {
    }

    static int u16(byte[] b, int i, boolean le) {
        int a = b[i] & 0xFF, c = b[i + 1] & 0xFF;
        return le ? (c << 8) | a : (a << 8) | c;
    }

    static List<String> lines(List<byte[]> frames, boolean de) {
        Set<String> out = new LinkedHashSet<>();
        for (byte[] f : frames) {
            if (f.length < 4) continue;
            for (int le = 0; le < 2 && out.size() < 24; le++) {
                String order = le == 1 ? "LE" : "BE";
                // Zellspannungen: mindestens 4 Werte hintereinander zwischen 2,5 und 3,7 V (in mV)
                double cellSum = 0;
                for (int i = 0; i + 8 <= f.length; i++) {
                    int n = 0;
                    double sum = 0;
                    while (i + 2 * n + 2 <= f.length) {
                        int v = u16(f, i + 2 * n, le == 1);
                        if (v < 2500 || v > 3700) break;
                        sum += v / 1000.0;
                        n++;
                    }
                    if (n >= 4) {
                        cellSum = sum;
                        out.add(String.format(Locale.US, de
                                        ? "[%d Byte] Byte %d–%d: %d Zellspannungen (mV, %s), Summe %.2f V"
                                        : "[%d bytes] byte %d–%d: %d cell voltages (mV, %s), sum %.2f V",
                                f.length, i, i + 2 * n - 1, n, order, sum));
                        i += 2 * n - 1;
                    }
                }
                // Gesamtspannung: 10–15 V bzw. 20–30 V als 0,01 V oder mV
                for (int i = 0; i + 2 <= f.length; i++) {
                    int v = u16(f, i, le == 1);
                    double volt = 0;
                    String unit = "";
                    if ((v >= 1000 && v <= 1500) || (v >= 2000 && v <= 3000)) {
                        volt = v / 100.0;
                        unit = "0,01 V";
                    } else if ((v >= 10000 && v <= 15000) || (v >= 20000 && v <= 30000)) {
                        volt = v / 1000.0;
                        unit = "mV";
                    }
                    if (volt == 0) continue;
                    // ohne Zellen als Gegenprobe nur die typischen 12–14,6 V nennen
                    boolean fits = cellSum > 0 ? Math.abs(volt - cellSum) < 0.15 : volt >= 12.0 && volt <= 14.6;
                    if (!fits) continue;
                    out.add(String.format(Locale.US, de
                                    ? "[%d Byte] Byte %d–%d: Gesamtspannung %.2f V? (%s, %s)%s"
                                    : "[%d bytes] byte %d–%d: pack voltage %.2f V? (%s, %s)%s",
                            f.length, i, i + 1, volt, unit, order,
                            cellSum > 0 ? (de ? " – passt zur Zellsumme" : " – matches the cell sum") : ""));
                }
            }
            if (out.size() >= 24) break;
        }
        return new ArrayList<>(out);
    }
}
