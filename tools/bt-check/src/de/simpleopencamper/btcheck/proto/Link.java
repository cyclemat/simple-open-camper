package de.simpleopencamper.btcheck.proto;

/**
 * Was ein Protokoll vom verbundenen Geraet sieht und tun darf. Reines Java (kein Android), damit sich die Protokolle
 * am PC pruefen lassen. UUIDs immer in Kurzform: 16-Bit als vier Grossbuchstaben ("FFE0"), sonst die ganze UUID klein.
 *
 * Die App schaltet Notify/Indicate fuer alle Eintraege selbst ein, bevor ein Protokoll startet.
 */
public interface Link {
    int P_READ = 1, P_WRITE = 2, P_WRITE_NR = 4, P_NOTIFY = 8, P_INDICATE = 16;

    /** Bluetooth-Name, "" wenn keiner. */
    String name();

    /** Adresse "AA:BB:CC:DD:EE:FF" (Grossbuchstaben). */
    String mac();

    /** Rohe Werbedaten (AD-Strukturen), evtl. leer. */
    byte[] adv();

    /** Hersteller-ID aus den Werbedaten, -1 wenn keine. */
    int mfrId();

    /** Herstellerdaten aus den Werbedaten ohne die zwei ID-Bytes, evtl. leer. */
    byte[] mfrData();

    boolean hasService(String svc);

    /** Eigenschaften eines Eintrags (P_*), 0 wenn es ihn nicht gibt. */
    int props(String svc, String chr);

    /** Schreiben (ohne Antwort, wenn der Eintrag das kann, sonst mit). Wird eingereiht, kehrt sofort zurueck. */
    void write(String svc, String chr, byte[] data);

    /** Schreiben mit Antwort erzwingen. */
    void writeResp(String svc, String chr, byte[] data);

    /** Wert lesen; das Ergebnis kommt ueber Proto.onData(). */
    void read(String svc, String chr);

    /** Zeile ins Ablaufprotokoll (kurz halten). */
    void log(String s);

    /** Millisekunden, monoton. */
    long now();

    /** Vom Benutzer eingegebener Geraete-Code/PIN (z. B. CTEK), "" wenn keiner. */
    String userCode();
}
