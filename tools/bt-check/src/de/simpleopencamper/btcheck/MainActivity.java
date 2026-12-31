package de.simpleopencamper.btcheck;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanRecord;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;
import android.os.SystemClock;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.BaseAdapter;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.ScrollView;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;

import de.simpleopencamper.btcheck.proto.BatData;
import de.simpleopencamper.btcheck.proto.Link;
import de.simpleopencamper.btcheck.proto.Liontron;
import de.simpleopencamper.btcheck.proto.Proto;
import de.simpleopencamper.btcheck.proto.Protos;

import java.text.SimpleDateFormat;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Date;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.UUID;

/**
 * SOC BT-Check: sucht Bluetooth-LE-Geraete, liest von einem ausgewaehlten Geraet Werbedaten, Dienste, lesbare Werte
 * und mitgeschickte Daten (Notify) aus und gibt alles als Textbericht zum Teilen weiter (WhatsApp, Mail, Discord …).
 * Auf Wunsch probiert die App die Leseanfragen aller bekannten Akku-Protokolle (Paket proto) durch und zeigt bei
 * einem Treffer die Werte laufend an.
 */
public class MainActivity extends Activity {
    static final int C_BG = 0xFF0F1215, C_HEAD = 0xFF0B0D10, C_CARD = 0xFF181D22, C_LINE = 0xFF272E36,
            C_TXT = 0xFFE9EDF1, C_DIM = 0xFF8D97A2, C_AMBER = 0xFFF3A43B, C_DARK = 0xFF1E1206, C_BLUE = 0xFF3C8DFF,
            C_RED = 0xFFFF6A5C, C_INPUT = 0xFF20262D;
    static final int LISTEN_MS = 15000, MAX_NOTIFY_LINES = 300;
    static final UUID CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    static final String BASE_TAIL = "-0000-1000-8000-00805f9b34fb";

    static class Dev {
        BluetoothDevice dev;
        String mac, name, svc = "";
        int rssi;
        byte[] rec;
    }

    final boolean de = "de".equals(Locale.getDefault().getLanguage());
    final Handler h = new Handler(Looper.getMainLooper());
    final Map<String, Dev> found = new HashMap<>();
    final List<Dev> shown = new ArrayList<>();
    final ArrayDeque<Runnable> ops = new ArrayDeque<>();
    final StringBuilder logSb = new StringBuilder();
    final Map<String, byte[]> reads = new LinkedHashMap<>();
    final Map<String, String> readErr = new HashMap<>();
    final Map<String, Integer> hits = new LinkedHashMap<>();

    BluetoothAdapter adapter;
    BluetoothLeScanner scanner;
    BluetoothGatt gatt;
    List<BluetoothGattService> svcs = new ArrayList<>();
    Dev cur;
    boolean scanning, active, probed;
    String pending, curProbe, report = "";
    long t0;
    int notifyCount, writeCount, mtu = 23;

    // Erkennung und Live-Anzeige
    static final int LISTEN_PROBE_MS = 5000, POLL_MS = 2000, MAX_WRITE_LINES = 120, MAX_FRAMES = 200;
    final ArrayDeque<Runnable> wq = new ArrayDeque<>();
    final List<Proto> cands = new ArrayList<>(), passives = new ArrayList<>();
    final List<String> tried = new ArrayList<>();
    final List<byte[]> frames = new ArrayList<>();
    Proto curProto, liveProto;
    String wideInfo;
    BatData advData;
    String pumpKey;
    int detectIdx;
    long detectEnd, shownStamp = -1;
    boolean shownStale;
    long nextPoll;

    LinearLayout pageList, pageReport, pageBat, batBody;
    Button scanBtn, shareBtn, copyBtn, backBtn;
    Switch probeSw;
    android.widget.EditText codeIn;
    TextView hint, status, repView, batHead;
    ScrollView repScroll;
    ListView list;
    DevAdapter devAdapter;

    String t(String d, String e) {
        return de ? d : e;
    }

    int dp(int v) {
        return (int) (v * getResources().getDisplayMetrics().density + 0.5f);
    }

    // ------------------------------------------------------------------ Oberflaeche

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().setStatusBarColor(C_HEAD);
        getWindow().setNavigationBarColor(C_BG);
        BluetoothManager bm = (BluetoothManager) getSystemService(Context.BLUETOOTH_SERVICE);
        adapter = bm == null ? null : bm.getAdapter();

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(C_BG);
        root.setFitsSystemWindows(true);

        LinearLayout head = new LinearLayout(this);
        head.setOrientation(LinearLayout.VERTICAL);
        head.setBackgroundColor(C_HEAD);
        head.setPadding(dp(16), dp(12), dp(16), dp(12));
        TextView title = text("SOC BT-Check", 20, C_AMBER);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        head.addView(title);
        head.addView(text(t("Bluetooth-Gerät auslesen und Bericht teilen", "Read a Bluetooth device and share the report")
                + "  ·  " + BuildConfig.VERSION, 13, C_DIM));
        root.addView(head);

        // Seite 1: Geraeteliste
        pageList = new LinearLayout(this);
        pageList.setOrientation(LinearLayout.VERTICAL);
        pageList.setPadding(dp(12), dp(12), dp(12), dp(8));
        scanBtn = pill("", C_AMBER, C_DARK);
        scanBtn.setOnClickListener(v -> {
            if (scanning) stopScan();
            else startScan();
        });
        pageList.addView(scanBtn, new LinearLayout.LayoutParams(-1, -2));

        probeSw = new Switch(this);
        probeSw.setText(t("Akku erkennen und Werte anzeigen", "Detect battery and show values"));
        probeSw.setTextColor(C_TXT);
        probeSw.setTextSize(15);
        probeSw.setPadding(dp(4), dp(14), dp(4), dp(2));
        probeSw.setOnClickListener(v -> {
            if (!probeSw.isChecked()) return;
            new AlertDialog.Builder(this)
                    .setTitle(t("Leseanfragen senden?", "Send read requests?"))
                    .setMessage(t("Die App probiert dann die Leseanfragen aller Akku-Typen durch, die das Panel kennt "
                                    + "(JBD, JK, Daly, LiTime und weitere), und zeigt bei einem Treffer die Werte an. "
                                    + "Das sind reine Abfragen, geschaltet oder verstellt wird nichts. Bitte nur bei "
                                    + "Akkus einschalten, nicht bei Heizungen oder anderen Geräten.",
                            "The app will then try the read requests of all battery types the panel knows (JBD, JK, "
                                    + "Daly, LiTime and more) and shows the values on a match. These only query data, "
                                    + "nothing is switched or changed. Please enable this for batteries only, not for "
                                    + "heaters or other devices."))
                    .setPositiveButton(t("Einschalten", "Enable"), null)
                    .setNegativeButton(t("Abbrechen", "Cancel"), (d, w) -> probeSw.setChecked(false))
                    .setOnCancelListener(d -> probeSw.setChecked(false))
                    .show();
        });
        pageList.addView(probeSw);

        codeIn = new android.widget.EditText(this);
        codeIn.setHint(t("Geräte-Code (nur CTEK, Büttner, JBD mit Passwort)", "Device code (CTEK, Büttner, JBD with password only)"));
        codeIn.setSingleLine(true);
        codeIn.setTextSize(14);
        codeIn.setTextColor(C_TXT);
        codeIn.setHintTextColor(C_DIM);
        codeIn.setBackground(box(C_INPUT, 0, 12));
        codeIn.setPadding(dp(12), dp(10), dp(12), dp(10));
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(-1, -2);
        clp.setMargins(dp(4), dp(8), dp(4), 0);
        pageList.addView(codeIn, clp);

        hint = text("", 13, C_DIM);
        hint.setPadding(dp(4), dp(6), dp(4), dp(10));
        pageList.addView(hint);

        list = new ListView(this);
        list.setDivider(null);
        list.setDividerHeight(dp(8));
        list.setSelector(android.R.color.transparent);
        devAdapter = new DevAdapter();
        list.setAdapter(devAdapter);
        list.setOnItemClickListener((p, v, pos, id) -> {
            if (pos >= 0 && pos < shown.size()) startCheck(shown.get(pos));
        });
        pageList.addView(list, new LinearLayout.LayoutParams(-1, 0, 1));
        root.addView(pageList, new LinearLayout.LayoutParams(-1, 0, 1));

        // Seite 2: Ablauf und Bericht
        pageReport = new LinearLayout(this);
        pageReport.setOrientation(LinearLayout.VERTICAL);
        pageReport.setPadding(dp(12), dp(12), dp(12), dp(8));
        pageReport.setVisibility(View.GONE);
        status = text("", 15, C_TXT);
        status.setPadding(dp(4), 0, dp(4), dp(8));
        pageReport.addView(status);
        repView = text("", 11, C_TXT);
        repView.setTypeface(Typeface.MONOSPACE);
        repView.setTextIsSelectable(true);
        repView.setPadding(dp(10), dp(10), dp(10), dp(10));
        repScroll = new ScrollView(this);
        repScroll.setBackground(box(C_CARD, C_LINE, 14));
        repScroll.addView(repView);
        pageReport.addView(repScroll, new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout row = new LinearLayout(this);
        row.setPadding(0, dp(10), 0, 0);
        shareBtn = pill(t("Teilen", "Share"), C_AMBER, C_DARK);
        copyBtn = pill(t("Kopieren", "Copy"), C_INPUT, C_TXT);
        backBtn = pill(t("Abbrechen", "Cancel"), C_INPUT, C_TXT);
        shareBtn.setOnClickListener(v -> share());
        copyBtn.setOnClickListener(v -> {
            ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
            cm.setPrimaryClip(ClipData.newPlainText("SOC BT-Check", report));
            Toast.makeText(this, t("Bericht kopiert", "Report copied"), Toast.LENGTH_SHORT).show();
        });
        backBtn.setOnClickListener(v -> leaveReport());
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, -2, 1);
        lp.setMargins(dp(3), 0, dp(3), 0);
        row.addView(shareBtn, lp);
        row.addView(copyBtn, lp);
        row.addView(backBtn, lp);
        pageReport.addView(row);
        root.addView(pageReport, new LinearLayout.LayoutParams(-1, 0, 1));

        // Seite 3: erkannter Akku, Werte laufend
        pageBat = new LinearLayout(this);
        pageBat.setOrientation(LinearLayout.VERTICAL);
        pageBat.setPadding(dp(12), dp(12), dp(12), dp(8));
        pageBat.setVisibility(View.GONE);
        batHead = text("", 14, C_DIM);
        batHead.setPadding(dp(4), 0, dp(4), dp(8));
        pageBat.addView(batHead);
        batBody = new LinearLayout(this);
        batBody.setOrientation(LinearLayout.VERTICAL);
        ScrollView bs = new ScrollView(this);
        bs.addView(batBody);
        pageBat.addView(bs, new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout brow = new LinearLayout(this);
        brow.setPadding(0, dp(10), 0, 0);
        Button repBtn = pill(t("Bericht", "Report"), C_AMBER, C_DARK);
        Button endBtn = pill(t("Zurück", "Back"), C_INPUT, C_TXT);
        repBtn.setOnClickListener(v -> finishCheck());
        endBtn.setOnClickListener(v -> leaveReport());
        brow.addView(repBtn, lp);
        brow.addView(endBtn, lp);
        pageBat.addView(brow);
        TextView bn = text(t("„Bericht“ trennt die Verbindung und zeigt den Textbericht zum Teilen.",
                "\"Report\" disconnects and shows the text report for sharing."), 12, C_DIM);
        bn.setPadding(dp(4), dp(6), dp(4), 0);
        pageBat.addView(bn);
        root.addView(pageBat, new LinearLayout.LayoutParams(-1, 0, 1));

        setContentView(root);
        updateScanUi();
    }

    TextView text(String s, int sp, int color) {
        TextView v = new TextView(this);
        v.setText(s);
        v.setTextSize(sp);
        v.setTextColor(color);
        return v;
    }

    GradientDrawable box(int fill, int stroke, int radiusDp) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(fill);
        g.setCornerRadius(dp(radiusDp));
        if (stroke != 0) g.setStroke(dp(1), stroke);
        return g;
    }

    Button pill(String s, int bg, int fg) {
        Button b = new Button(this);
        b.setText(s);
        b.setAllCaps(false);
        b.setTextSize(16);
        b.setTextColor(fg);
        b.setBackground(box(bg, 0, 26));
        b.setMinHeight(dp(52));
        b.setPadding(dp(14), dp(10), dp(14), dp(10));
        return b;
    }

    void enable(Button b, boolean on) {
        b.setEnabled(on);
        b.setAlpha(on ? 1f : 0.4f);
    }

    void updateScanUi() {
        scanBtn.setText(scanning ? t("Suche stoppen", "Stop scanning") : t("Geräte suchen", "Scan for devices"));
        if (adapter == null) hint.setText(t("Dieses Handy hat kein Bluetooth.", "This phone has no Bluetooth."));
        else if (scanning)
            hint.setText(t("Stell dich dicht an das Gerät – es steht dann oben. Hersteller-App vorher schließen. "
                            + "Zum Auslesen antippen.",
                    "Stand close to the device – it will be at the top. Close the manufacturer app first. "
                            + "Tap to read."));
        else if (shown.isEmpty())
            hint.setText(t("Hersteller-App des Geräts schließen, dann „Geräte suchen“ tippen.",
                    "Close the device's manufacturer app, then tap \"Scan for devices\"."));
        else hint.setText(t("Zum Auslesen ein Gerät antippen.", "Tap a device to read it."));
    }

    class DevAdapter extends BaseAdapter {
        public int getCount() {
            return shown.size();
        }

        public Object getItem(int i) {
            return shown.get(i);
        }

        public long getItemId(int i) {
            return i;
        }

        public View getView(int i, View cv, ViewGroup parent) {
            LinearLayout c = new LinearLayout(MainActivity.this);
            c.setOrientation(LinearLayout.VERTICAL);
            c.setBackground(box(C_CARD, C_LINE, 16));
            c.setPadding(dp(14), dp(12), dp(14), dp(12));
            Dev d = shown.get(i);
            LinearLayout top = new LinearLayout(MainActivity.this);
            TextView n = text(d.name == null || d.name.isEmpty() ? t("(ohne Name)", "(no name)") : d.name, 17,
                    d.name == null || d.name.isEmpty() ? C_DIM : C_TXT);
            top.addView(n, new LinearLayout.LayoutParams(0, -2, 1));
            TextView r = text(d.rssi + " dBm", 15, d.rssi > -60 ? C_AMBER : C_DIM);
            r.setGravity(Gravity.END);
            top.addView(r);
            c.addView(top);
            c.addView(text(d.mac + (d.svc.isEmpty() ? "" : "  ·  " + d.svc), 12, C_DIM));
            return c;
        }
    }

    void showReport(boolean on) {
        pageReport.setVisibility(on ? View.VISIBLE : View.GONE);
        pageList.setVisibility(on ? View.GONE : View.VISIBLE);
        pageBat.setVisibility(View.GONE);
    }

    void showBat() {
        pageBat.setVisibility(View.VISIBLE);
        pageReport.setVisibility(View.GONE);
        pageList.setVisibility(View.GONE);
    }

    void leaveReport() {
        if (active) {
            log(t("abgebrochen", "cancelled"));
            finishCheck();
        }
        showReport(false);
        updateScanUi();
    }

    @Override
    public void onBackPressed() {
        if (pageReport.getVisibility() == View.VISIBLE || pageBat.getVisibility() == View.VISIBLE) leaveReport();
        else super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        stopScan();
        active = false;
        h.removeCallbacksAndMessages(null);
        closeGatt();
        super.onDestroy();
    }

    void share() {
        Intent i = new Intent(Intent.ACTION_SEND);
        i.setType("text/plain");
        i.putExtra(Intent.EXTRA_SUBJECT, "SOC BT-Check: " + (cur == null || cur.name == null ? "" : cur.name));
        i.putExtra(Intent.EXTRA_TEXT, report);
        startActivity(Intent.createChooser(i, t("Bericht teilen", "Share report")));
    }

    // ------------------------------------------------------------------ Rechte und Suche

    String[] perms() {
        if (Build.VERSION.SDK_INT >= 31)
            return new String[]{Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT};
        return new String[]{Manifest.permission.ACCESS_FINE_LOCATION};
    }

    boolean havePerms() {
        for (String p : perms()) if (checkSelfPermission(p) != PackageManager.PERMISSION_GRANTED) return false;
        return true;
    }

    @Override
    public void onRequestPermissionsResult(int rc, String[] p, int[] res) {
        if (havePerms()) startScan();
        else hint.setText(t("Ohne die Bluetooth-Erlaubnis kann die App nicht suchen. Bitte in den Einstellungen "
                        + "des Handys erlauben.",
                "Without the Bluetooth permission the app cannot scan. Please allow it in the phone settings."));
    }

    final ScanCallback scanCb = new ScanCallback() {
        @Override
        public void onScanResult(int type, ScanResult r) {
            BluetoothDevice bd = r.getDevice();
            if (bd == null) return;
            Dev d = found.get(bd.getAddress());
            if (d == null) {
                d = new Dev();
                d.mac = bd.getAddress();
                found.put(d.mac, d);
            }
            d.dev = bd;
            d.rssi = r.getRssi();
            ScanRecord sr = r.getScanRecord();
            String name = sr == null ? null : sr.getDeviceName();
            if (name == null) {
                try {
                    name = bd.getName();
                } catch (SecurityException e) {
                    name = null;
                }
            }
            if (name != null && !name.isEmpty()) d.name = name;
            if (sr != null) {
                // die laengste gesehene Werbung behalten (Scan-Antwort haengt hinten dran)
                byte[] raw = trimAdv(sr.getBytes());
                if (d.rec == null || raw.length >= d.rec.length) d.rec = raw;
                List<ParcelUuid> us = sr.getServiceUuids();
                if (us != null && !us.isEmpty()) {
                    StringBuilder sb = new StringBuilder();
                    for (ParcelUuid u : us) sb.append(sb.length() > 0 ? " " : "").append(su(u.getUuid()));
                    d.svc = sb.toString();
                }
            }
        }

        @Override
        public void onScanFailed(int code) {
            scanning = false;
            updateScanUi();
            hint.setText(t("Suche fehlgeschlagen (Fehler ", "Scan failed (error ") + code + ").");
        }
    };

    final Runnable refresh = new Runnable() {
        public void run() {
            if (!scanning) return;
            shown.clear();
            shown.addAll(found.values());
            Collections.sort(shown, (a, b) -> b.rssi - a.rssi);
            devAdapter.notifyDataSetChanged();
            h.postDelayed(this, 1000);
        }
    };

    final Runnable scanEnd = this::stopScan;

    void startScan() {
        if (adapter == null) return;
        if (!havePerms()) {
            requestPermissions(perms(), 1);
            return;
        }
        try {
            if (!adapter.isEnabled()) {
                hint.setText(t("Bitte Bluetooth einschalten und noch einmal suchen.",
                        "Please switch Bluetooth on and scan again."));
                startActivity(new Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE));
                return;
            }
            scanner = adapter.getBluetoothLeScanner();
            if (scanner == null) return;
            found.clear();
            shown.clear();
            devAdapter.notifyDataSetChanged();
            scanner.startScan(null, new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(),
                    scanCb);
            scanning = true;
            h.postDelayed(refresh, 600);
            h.postDelayed(scanEnd, 60000);
        } catch (SecurityException e) {
            hint.setText(t("Bluetooth-Erlaubnis fehlt.", "Bluetooth permission missing."));
        }
        updateScanUi();
    }

    void stopScan() {
        h.removeCallbacks(refresh);
        h.removeCallbacks(scanEnd);
        if (scanning && scanner != null) {
            try {
                scanner.stopScan(scanCb);
            } catch (Exception e) {
                // Bluetooth inzwischen aus – egal
            }
        }
        scanning = false;
        if (scanBtn != null) updateScanUi();
    }

    // ------------------------------------------------------------------ Auslesen

    void setStatus(String s) {
        status.setText(s);
    }

    void log(String s) {
        String line = String.format(Locale.US, "+%7.3f  %s\n", (SystemClock.elapsedRealtime() - t0) / 1000.0, s);
        logSb.append(line);
        repView.append(line);
        repScroll.post(() -> repScroll.fullScroll(View.FOCUS_DOWN));
    }

    void startCheck(Dev d) {
        stopScan();
        cur = d;
        active = true;
        probed = probeSw.isChecked();
        logSb.setLength(0);
        reads.clear();
        readErr.clear();
        hits.clear();
        ops.clear();
        svcs = new ArrayList<>();
        wq.clear();
        cands.clear();
        passives.clear();
        tried.clear();
        frames.clear();
        curProto = liveProto = null;
        pumpKey = null;
        shownStamp = -1;
        writeCount = 0;
        advData = null;
        wideInfo = null;
        try {
            advData = Liontron.fromAdv(d.name == null ? "" : d.name,
                    d.rec == null ? new byte[0] : d.rec);
        } catch (Throwable e) {
            advData = null;
        }
        notifyCount = 0;
        mtu = 23;
        curProbe = null;
        pending = null;
        report = "";
        t0 = SystemClock.elapsedRealtime();
        repView.setText("");
        showReport(true);
        enable(shareBtn, false);
        enable(copyBtn, false);
        backBtn.setText(t("Abbrechen", "Cancel"));
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setStatus(t("Verbinde mit ", "Connecting to ") + label(d) + " …");
        log(t("verbinde mit ", "connecting to ") + d.mac);
        try {
            gatt = d.dev.connectGatt(this, false, cb, BluetoothDevice.TRANSPORT_LE);
        } catch (SecurityException e) {
            log(t("Bluetooth-Erlaubnis fehlt", "Bluetooth permission missing"));
            finishCheck();
            return;
        }
        h.postDelayed(connTimeout, 20000);
    }

    String label(Dev d) {
        return d.name == null || d.name.isEmpty() ? d.mac : d.name;
    }

    final Runnable connTimeout = () -> {
        if (!active) return;
        log(t("keine Verbindung nach 20 s – ist die Hersteller-App noch offen?",
                "no connection after 20 s – is the manufacturer app still open?"));
        finishCheck();
    };

    final Runnable opTimeout = () -> {
        if (!active) return;
        log("   " + t("(keine Antwort)", "(no response)"));
        advance();
    };

    final Runnable waitDone = () -> {
        if (active && "wait".equals(pending)) advance();
    };

    void arm(String key, int ms) {
        pending = key;
        h.postDelayed(opTimeout, ms);
    }

    void done(String key) {
        if (active && key.equals(pending)) advance();
    }

    void advance() {
        h.removeCallbacks(opTimeout);
        pending = null;
        if (!active) return;
        Runnable r = ops.poll();
        if (r == null) finishCheck();
        else r.run();
    }

    void addWait(final int ms) {
        ops.add(() -> {
            pending = "wait";
            h.postDelayed(waitDone, ms);
        });
    }

    static String key(BluetoothGattCharacteristic c) {
        return c.getUuid() + "#" + c.getInstanceId();
    }

    final BluetoothGattCallback cb = new BluetoothGattCallback() {
        @Override
        public void onConnectionStateChange(final BluetoothGatt g, final int st, final int ns) {
            h.post(() -> {
                if (!active || g != gatt) return;
                if (ns == BluetoothProfile.STATE_CONNECTED) {
                    h.removeCallbacks(connTimeout);
                    log(t("verbunden", "connected"));
                    ops.add(() -> {
                        arm("mtu", 3000);
                        try {
                            if (!g.requestMtu(247)) done("mtu");
                        } catch (SecurityException e) {
                            done("mtu");
                        }
                    });
                    ops.add(() -> {
                        setStatus(t("Lese Dienste von ", "Reading services of ") + label(cur) + " …");
                        arm("disc", 15000);
                        try {
                            if (!g.discoverServices()) done("disc");
                        } catch (SecurityException e) {
                            done("disc");
                        }
                    });
                    advance();
                } else if (ns == BluetoothProfile.STATE_DISCONNECTED) {
                    log(t("Verbindung getrennt (Status ", "disconnected (status ") + st + ")");
                    finishCheck();
                }
            });
        }

        @Override
        public void onMtuChanged(BluetoothGatt g, final int m, int st) {
            h.post(() -> {
                if (!active) return;
                mtu = m;
                log("MTU " + m);
                done("mtu");
            });
        }

        @Override
        public void onServicesDiscovered(final BluetoothGatt g, final int st) {
            h.post(() -> {
                if (!active || g != gatt) return;
                if (st != BluetoothGatt.GATT_SUCCESS) log(t("Dienste lesen: Fehler ", "service discovery: error ") + st);
                else plan(g);
                done("disc");
            });
        }

        @Override
        public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v, int st) {
            gotRead(c, v == null ? null : v.clone(), st);
        }

        @Override
        public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, int st) {
            if (Build.VERSION.SDK_INT >= 33) return;   // dort kommt die Fassung mit Wert
            byte[] v = c.getValue();
            gotRead(c, v == null ? null : v.clone(), st);
        }

        @Override
        public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v) {
            gotNotify(c, v == null ? new byte[0] : v.clone());
        }

        @Override
        public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) {
            if (Build.VERSION.SDK_INT >= 33) return;
            byte[] v = c.getValue();
            gotNotify(c, v == null ? new byte[0] : v.clone());
        }

        @Override
        public void onCharacteristicWrite(BluetoothGatt g, final BluetoothGattCharacteristic c, final int st) {
            h.post(() -> {
                if (!active) return;
                if (st != BluetoothGatt.GATT_SUCCESS && writeCount <= MAX_WRITE_LINES)
                    log("   " + t("schreiben: Fehler ", "write: error ") + st);
                done("w:" + key(c));
                pumpDone("w:" + key(c));
            });
        }

        @Override
        public void onDescriptorWrite(BluetoothGatt g, final BluetoothGattDescriptor d, final int st) {
            h.post(() -> {
                if (!active) return;
                if (st != BluetoothGatt.GATT_SUCCESS)
                    log("   " + t("Notify einschalten: Fehler ", "enable notify: error ") + st);
                done("n:" + key(d.getCharacteristic()));
            });
        }
    };

    void gotRead(final BluetoothGattCharacteristic c, final byte[] v, final int st) {
        h.post(() -> {
            if (!active) return;
            String k = key(c);
            boolean mine = ("r:" + k).equals(pumpKey);   // von einem Protokoll angefordert
            if (st == BluetoothGatt.GATT_SUCCESS && v != null) {
                if (!mine) reads.put(k, v);
                if (!mine || writeCount <= MAX_WRITE_LINES)
                    log(t("gelesen ", "read ") + su(c.getUuid()) + " [" + v.length + "]: " + hex(v) + ascii(v));
                String rv = stdValue(su(c.getUuid()), v);
                if (!rv.isEmpty() && (!mine || writeCount <= MAX_WRITE_LINES))
                    log("   \u2192 " + stdName(su(c.getUuid())) + ": " + rv);
                if (mine) feed(su(c.getUuid()), v);
            } else {
                if (!mine) readErr.put(k, String.valueOf(st));
                log(t("lesen ", "read ") + su(c.getUuid()) + ": " + t("Fehler ", "error ") + st);
            }
            done("r:" + k);
            pumpDone("r:" + k);
        });
    }

    void gotNotify(final BluetoothGattCharacteristic c, final byte[] v) {
        h.post(() -> {
            if (!active) return;
            notifyCount++;
            String u = su(c.getUuid());
            if (curProbe != null && !u.startsWith("2A")) {
                String hk = curProbe + "  =>  " + u;
                Integer old = hits.get(hk);
                hits.put(hk, (old == null ? 0 : old) + v.length);
            }
            if (notifyCount <= MAX_NOTIFY_LINES) log("<< " + u + " [" + v.length + "]: " + hex(v));
            else if (notifyCount == MAX_NOTIFY_LINES + 1)
                log(t("… weitere Meldungen werden nicht mehr aufgeführt", "… further notifications are not listed"));
            String rv = stdValue(u, v);
            if (!rv.isEmpty() && notifyCount <= MAX_NOTIFY_LINES)
                log("   \u2192 " + stdName(u) + ": " + rv);
            if (!u.startsWith("2A") && frames.size() < MAX_FRAMES) frames.add(v);
            feed(u, v);
        });
    }

    // ------------------------------------------------------------------ Erkennung und Live-Anzeige

    /** Empfangenes an das gerade laufende Protokoll (und an die nur zuhoerenden) weitergeben. */
    void feed(String chr, byte[] v) {
        if (liveProto != null) {
            safeData(liveProto, chr, v);
            if (liveProto.d.stamp != shownStamp) renderBat();
            return;
        }
        if (curProto != null) safeData(curProto, chr, v);
        for (Proto p : passives) safeData(p, chr, v);
    }

    void safeData(Proto p, String chr, byte[] v) {
        try {
            p.onData(chr, v, link);
        } catch (Throwable e) {
            log("   " + p.id() + ": " + e);
        }
    }

    BluetoothGattCharacteristic findChar(String svc, String chr) {
        for (BluetoothGattService s : svcs) {
            if (!su(s.getUuid()).equalsIgnoreCase(svc)) continue;
            for (BluetoothGattCharacteristic c : s.getCharacteristics())
                if (su(c.getUuid()).equalsIgnoreCase(chr)) return c;
        }
        return null;
    }

    // Schreib-/Lesewarteschlange der Protokolle (laeuft, waehrend der Hauptablauf wartet)
    final Runnable pumpTimeout = this::pumpNext;

    void pumpAdd(Runnable r) {
        if (!active || wq.size() > 30) return;
        wq.add(r);
        if (pumpKey == null && wq.size() == 1) pumpNext();
    }

    void pumpNext() {
        h.removeCallbacks(pumpTimeout);
        pumpKey = null;
        if (!active) {
            wq.clear();
            return;
        }
        Runnable r = wq.poll();
        if (r != null) r.run();
    }

    void pumpArm(String k) {
        pumpKey = k;
        h.postDelayed(pumpTimeout, 1500);
    }

    void pumpDone(String k) {
        if (k.equals(pumpKey)) pumpNext();
    }

    void gattWrite(final String svc, final String chr, final byte[] data, final boolean forceResp) {
        pumpAdd(() -> {
            BluetoothGattCharacteristic c = findChar(svc, chr);
            if (c == null || gatt == null) {
                pumpNext();
                return;
            }
            boolean nr = !forceResp
                    && (c.getProperties() & BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) != 0;
            if (++writeCount <= MAX_WRITE_LINES) log(">> " + chr + ": " + hex(data));
            else if (writeCount == MAX_WRITE_LINES + 1)
                log(t("… weitere Anfragen werden nicht mehr aufgeführt", "… further requests are not listed"));
            String k = "w:" + key(c);
            pumpArm(k);
            try {
                c.setWriteType(nr ? BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE
                        : BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);
                c.setValue(data);
                if (!gatt.writeCharacteristic(c)) {
                    log("   " + t("schreiben abgelehnt", "write refused"));
                    pumpDone(k);
                }
            } catch (SecurityException e) {
                pumpDone(k);
            }
        });
    }

    final Link link = new Link() {
        public String name() {
            return cur == null || cur.name == null ? "" : cur.name;
        }

        public String mac() {
            return cur == null ? "" : cur.mac.toUpperCase(Locale.US);
        }

        public byte[] adv() {
            return cur == null || cur.rec == null ? new byte[0] : cur.rec;
        }

        byte[] mfr() {
            byte[] r = adv();
            int i = 0;
            while (i < r.length) {
                int len = r[i] & 0xFF;
                if (len == 0 || i + 1 + len > r.length) break;
                if ((r[i + 1] & 0xFF) == 0xFF && len >= 3) {
                    byte[] o = new byte[len - 1];
                    System.arraycopy(r, i + 2, o, 0, len - 1);
                    return o;
                }
                i += len + 1;
            }
            return null;
        }

        public int mfrId() {
            byte[] m = mfr();
            return m == null ? -1 : (m[0] & 0xFF) | ((m[1] & 0xFF) << 8);
        }

        public byte[] mfrData() {
            byte[] m = mfr();
            if (m == null) return new byte[0];
            byte[] o = new byte[m.length - 2];
            System.arraycopy(m, 2, o, 0, o.length);
            return o;
        }

        public boolean hasService(String svc) {
            for (BluetoothGattService s : svcs) if (su(s.getUuid()).equalsIgnoreCase(svc)) return true;
            return false;
        }

        public int props(String svc, String chr) {
            BluetoothGattCharacteristic c = findChar(svc, chr);
            if (c == null) return 0;
            int p = c.getProperties(), o = 0;
            if ((p & BluetoothGattCharacteristic.PROPERTY_READ) != 0) o |= P_READ;
            if ((p & BluetoothGattCharacteristic.PROPERTY_WRITE) != 0) o |= P_WRITE;
            if ((p & BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) != 0) o |= P_WRITE_NR;
            if ((p & BluetoothGattCharacteristic.PROPERTY_NOTIFY) != 0) o |= P_NOTIFY;
            if ((p & BluetoothGattCharacteristic.PROPERTY_INDICATE) != 0) o |= P_INDICATE;
            return o;
        }

        public void write(String svc, String chr, byte[] data) {
            gattWrite(svc, chr, data.clone(), false);
        }

        public void writeResp(String svc, String chr, byte[] data) {
            gattWrite(svc, chr, data.clone(), true);
        }

        public void read(final String svc, final String chr) {
            pumpAdd(() -> {
                BluetoothGattCharacteristic c = findChar(svc, chr);
                if (c == null || gatt == null) {
                    pumpNext();
                    return;
                }
                String k = "r:" + key(c);
                pumpArm(k);
                try {
                    if (!gatt.readCharacteristic(c)) pumpDone(k);
                } catch (SecurityException e) {
                    pumpDone(k);
                }
            });
        }

        public void log(String s) {
            if (writeCount <= MAX_WRITE_LINES) MainActivity.this.log("   " + s);
        }

        public long now() {
            return SystemClock.elapsedRealtime();
        }

        public String userCode() {
            return codeIn.getText().toString().trim();
        }
    };

    /** Passende Protokolle heraussuchen: die wahrscheinlichsten (Name/Hersteller passt) zuerst. */
    void pickProtos() {
        cands.clear();
        passives.clear();
        List<Proto> second = new ArrayList<>();
        for (Proto p : Protos.all()) {
            int m;
            try {
                m = p.match(link);
            } catch (Throwable e) {
                m = 0;
            }
            if (m <= 0) continue;
            if (p.passive()) passives.add(p);
            else if (m >= 2) cands.add(p);
            else second.add(p);
        }
        cands.addAll(second);
    }

    void beginDetect() {
        pending = "detect";
        detectIdx = -1;
        if (cands.isEmpty() && passives.isEmpty())
            log(t("Erkennung: kein bekannter Akku-Dienst – nichts gesendet",
                    "detection: no known battery service – nothing sent"));
        nextCand();
    }

    void nextCand() {
        if (!active) return;
        for (Proto p : passives)
            if (p.d.valid) {
                enterLive(p);
                return;
            }
        detectIdx++;
        if (detectIdx >= cands.size()) {
            curProto = null;
            curProbe = null;
            askWide();
            return;
        }
        curProto = cands.get(detectIdx);
        curProbe = curProto.id() + " [" + curProto.variant() + "]";
        setStatus(t("Probiere ", "Trying ") + curProto.id() + " (" + (detectIdx + 1) + "/" + cands.size() + ") …");
        log("? " + curProbe);
        detectEnd = SystemClock.elapsedRealtime() + curProto.timeoutMs();
        nextPoll = SystemClock.elapsedRealtime() + 1000;
        try {
            curProto.start(link);
        } catch (Throwable e) {
            log("   " + e);
        }
        h.postDelayed(detectTick, 150);
    }

    // ---- Breite Suche: die Leseanfragen ALLER Protokolle an jeden Schreib-Eintrag (fuer unbekannte Geraete)

    /** Dienste, in die nie geschrieben wird (Firmware-Update). */
    static final String[] NO_WRITE = {"00010203-0405-0607-0809-0a0b0c0d1911", "FE59", "FEF5",
            "8e400001-f315-4f60-9fb8-838830daea50", "f000ffc0-0451-4000-b000-000000000000",
            "1d14d6ee-fd63-4fa1-bfa4-8f47b42119f0"};

    List<BluetoothGattCharacteristic> wideTargets() {
        List<BluetoothGattCharacteristic> out = new ArrayList<>();
        for (BluetoothGattService sv : svcs) {
            String u = su(sv.getUuid());
            boolean ok = (u.length() == 4 && (u.startsWith("FF") || u.startsWith("FE")))
                    || u.startsWith("6e400001");
            for (String n : NO_WRITE) if (n.equalsIgnoreCase(u)) ok = false;
            if (!ok) continue;
            for (BluetoothGattCharacteristic c : sv.getCharacteristics())
                if ((c.getProperties() & (BluetoothGattCharacteristic.PROPERTY_WRITE
                        | BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE)) != 0) out.add(c);
        }
        return out;
    }

    /** Die ersten Anfragen jedes Protokolls einsammeln (gegen eine Attrappe, die nur mitschreibt). */
    Map<String, byte[]> wideFrames() {
        final Map<String, byte[]> out = new LinkedHashMap<>();
        final Map<String, String> seen = new HashMap<>();
        for (final Proto p : Protos.all()) {
            if (p.passive()) continue;
            Link cap = new Link() {
                public String name() { return link.name(); }
                public String mac() { return link.mac(); }
                public byte[] adv() { return link.adv(); }
                public int mfrId() { return link.mfrId(); }
                public byte[] mfrData() { return link.mfrData(); }
                public boolean hasService(String svc) { return true; }
                public int props(String svc, String chr) { return 31; }
                public void write(String svc, String chr, byte[] d) {
                    String hx = hex(d);
                    if (d.length == 0 || d.length > mtu - 3 || seen.containsKey(hx)) return;
                    seen.put(hx, p.id());
                    int n = 1;
                    String k = p.id();
                    while (out.containsKey(k)) k = p.id() + " #" + (++n);
                    out.put(k, d.clone());
                }
                public void writeResp(String svc, String chr, byte[] d) { write(svc, chr, d); }
                public void read(String svc, String chr) { }
                public void log(String x) { }
                public long now() { return SystemClock.elapsedRealtime(); }
                public String userCode() { return link.userCode(); }
            };
            try {
                p.start(cap);
                p.poll(cap);
                p.poll(cap);
            } catch (Throwable e) {
                // Protokoll kann ohne echtes Geraet nicht starten – auslassen
            }
        }
        // dazu ein paar verbreitete Anfragen, die kein Panel-Protokoll so schickt
        String[][] more = {{"Daly alt (40)", "A540900800000000000000007D"}, {"Daly alt (80)", "A58090080000000000000000BD"},
                {"Modbus Adresse 1", "0103000000104406"}};
        for (String[] m : more) if (!seen.containsKey(hex(hexBytes(m[1])))) out.put(m[0], hexBytes(m[1]));
        return out;
    }

    void askWide() {
        final List<BluetoothGattCharacteristic> targets = wideTargets();
        if (!active || targets.isEmpty()) {
            advance();
            return;
        }
        final Map<String, byte[]> fr = wideFrames();
        int secs = (int) (fr.size() * targets.size() * 1.3);
        setStatus(t("Kein bekannter Akku erkannt.", "No known battery detected."));
        new AlertDialog.Builder(this)
                .setTitle(t("Breite Suche starten?", "Start wide search?"))
                .setMessage(t("Kein bekanntes Protokoll hat geantwortet. Die App kann jetzt die Leseanfragen aller "
                                + "Protokolle (" + fr.size() + ") an jeden Schreib-Eintrag (" + targets.size()
                                + ") schicken und jede Antwort festhalten. Dauer etwa " + (secs / 60 + 1)
                                + " Minuten. Reine Abfragen – bitte nur bei Akkus.",
                        "No known protocol answered. The app can now send the read requests of all protocols ("
                                + fr.size() + ") to every writable characteristic (" + targets.size()
                                + ") and record every answer. Takes about " + (secs / 60 + 1)
                                + " minutes. Read requests only – batteries only, please."))
                .setCancelable(false)
                .setPositiveButton(t("Starten", "Start"), (d, w) -> {
                    if (!active) return;
                    planWide(targets, fr);
                    advance();
                })
                .setNegativeButton(t("Überspringen", "Skip"), (d, w) -> {
                    if (active) advance();
                })
                .show();
    }

    void planWide(List<BluetoothGattCharacteristic> targets, Map<String, byte[]> fr) {
        wideInfo = fr.size() + t(" Anfragen an ", " requests to ") + targets.size()
                + t(" Einträge", " characteristics");
        log(t("breite Suche: ", "wide search: ") + wideInfo);
        final int total = fr.size() * targets.size();
        final int[] n = {0};
        for (final Map.Entry<String, byte[]> e : fr.entrySet())
            for (final BluetoothGattCharacteristic c : targets) {
                ops.add(() -> {
                    curProbe = e.getKey() + " -> " + su(c.getUuid());
                    setStatus(t("Breite Suche ", "Wide search ") + (++n[0]) + "/" + total + ": " + curProbe);
                    log(">> " + curProbe + ": " + hex(e.getValue()));
                    String k = "w:" + key(c);
                    arm(k, 2500);
                    try {
                        boolean nr = (c.getProperties()
                                & BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) != 0;
                        c.setWriteType(nr ? BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE
                                : BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);
                        c.setValue(e.getValue());
                        if (!gatt.writeCharacteristic(c)) {
                            log("   " + t("schreiben abgelehnt", "write refused"));
                            done(k);
                        }
                    } catch (SecurityException ex) {
                        done(k);
                    }
                });
                addWait(1100);
            }
        ops.add(() -> {
            curProbe = null;
            advance();
        });
    }

    final Runnable detectTick = new Runnable() {
        public void run() {
            if (!active || !"detect".equals(pending) || curProto == null) return;
            if (curProto.d.valid) {
                enterLive(curProto);
                return;
            }
            for (Proto p : passives)
                if (p.d.valid) {
                    enterLive(p);
                    return;
                }
            // etwa jede Sekunde nachfragen: mehrstufige Protokolle (Anmeldung, Schreibarten) laufen ueber poll()
            if (SystemClock.elapsedRealtime() >= nextPoll) {
                nextPoll = SystemClock.elapsedRealtime() + 1000;
                try {
                    curProto.poll(link);
                } catch (Throwable e) {
                    log("   " + e);
                }
            }
            if (SystemClock.elapsedRealtime() >= detectEnd) {
                tried.add(curProbe);
                wq.clear();
                nextCand();
            } else h.postDelayed(this, 150);
        }
    };

    void enterLive(Proto p) {
        pending = "live";
        liveProto = p;
        curProto = null;
        curProbe = null;
        log(t("erkannt: ", "detected: ") + p.id() + " [" + p.variant() + "]");
        batHead.setText(label(cur) + "\n" + t("Erkannt als ", "Detected as ") + p.id() + "  ·  " + p.variant());
        showBat();
        renderBat();
        h.postDelayed(liveTick, POLL_MS);
    }

    final Runnable liveTick = new Runnable() {
        public void run() {
            if (!active || liveProto == null) return;
            try {
                if (!liveProto.passive()) liveProto.poll(link);
            } catch (Throwable e) {
                log("   " + e);
            }
            renderBat();
            h.postDelayed(this, POLL_MS);
        }
    };

    String num(double v, int dec) {
        return String.format(de ? Locale.GERMANY : Locale.US, "%." + dec + "f", v);
    }

    static boolean has(double v) {
        return !Double.isNaN(v);
    }

    /** Werte als Zeilen "Bezeichnung: Wert" – fuer den Bericht. */
    List<String[]> rows(BatData d) {
        List<String[]> r = new ArrayList<>();
        final String sp = "\u202F";
        if (has(d.volt)) r.add(new String[]{t("Spannung", "Voltage"), num(d.volt, 2) + sp + "V"});
        if (has(d.amp)) r.add(new String[]{t("Strom", "Current"), num(d.amp, 2) + sp + "A"});
        if (has(d.volt) && has(d.amp))
            r.add(new String[]{t("Leistung", "Power"), num(d.volt * d.amp, 0) + sp + "W"});
        if (has(d.remAh)) r.add(new String[]{t("Restkapazität", "Remaining"), num(d.remAh, 2) + sp + "Ah"});
        if (has(d.fullAh)) r.add(new String[]{t("Kapazität", "Capacity"), num(d.fullAh, 2) + sp + "Ah"});
        if (d.cycles >= 0) r.add(new String[]{t("Zyklen", "Cycles"), String.valueOf(d.cycles)});
        if (d.chgOn >= 0) r.add(new String[]{t("Laden", "Charging"), d.chgOn == 1 ? t("an", "on") : t("aus", "off")});
        if (d.disOn >= 0)
            r.add(new String[]{t("Entladen", "Discharging"), d.disOn == 1 ? t("an", "on") : t("aus", "off")});
        for (int i = 0; i < d.temps.length; i++)
            r.add(new String[]{t("Temperatur ", "Temperature ") + (i + 1), num(d.temps[i], 1) + sp + "°C"});
        return r;
    }

    View tile(String name, String val, int color) {
        LinearLayout c = new LinearLayout(this);
        c.setOrientation(LinearLayout.VERTICAL);
        c.setBackground(box(C_CARD, C_LINE, 18));
        c.setPadding(dp(14), dp(12), dp(14), dp(12));
        TextView v = text(val, 22, color);
        v.setTypeface(Typeface.DEFAULT_BOLD);
        c.addView(v);
        c.addView(text(name, 13, C_DIM));
        return c;
    }

    LinearLayout card() {
        LinearLayout c = new LinearLayout(this);
        c.setOrientation(LinearLayout.VERTICAL);
        c.setBackground(box(C_CARD, C_LINE, 18));
        c.setPadding(dp(14), dp(12), dp(14), dp(12));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.setMargins(0, dp(8), 0, 0);
        c.setLayoutParams(lp);
        return c;
    }

    View kv(String k, String v, int color) {
        LinearLayout row = new LinearLayout(this);
        row.setPadding(0, dp(3), 0, dp(3));
        row.addView(text(k, 14, C_DIM), new LinearLayout.LayoutParams(0, -2, 1));
        TextView tv = text(v, 14, color);
        tv.setGravity(Gravity.END);
        row.addView(tv);
        return row;
    }

    void renderBat() {
        if (liveProto == null) return;
        BatData d = liveProto.d;
        boolean stale = SystemClock.elapsedRealtime() - d.stamp > 8000;
        if (d.stamp == shownStamp && stale == shownStale) return;
        shownStamp = d.stamp;
        shownStale = stale;
        final String sp = "\u202F";
        batBody.removeAllViews();
        batBody.setAlpha(stale ? 0.5f : 1f);

        // Ladezustand gross, Fuellstand als Hintergrund von unten
        if (has(d.soc)) {
            LinearLayout c = new LinearLayout(this);
            c.setOrientation(LinearLayout.VERTICAL);
            boolean low = d.soc < 15;
            android.graphics.drawable.ClipDrawable fill = new android.graphics.drawable.ClipDrawable(
                    box(low ? 0x55FF6A5C : 0x4DF3A43B, 0, 18), Gravity.BOTTOM,
                    android.graphics.drawable.ClipDrawable.VERTICAL);
            fill.setLevel((int) Math.max(0, Math.min(10000, d.soc * 100)));
            c.setBackground(new android.graphics.drawable.LayerDrawable(
                    new android.graphics.drawable.Drawable[]{box(C_CARD, C_LINE, 18), fill}));
            c.setPadding(dp(16), dp(18), dp(16), dp(18));
            TextView big = text(num(d.soc, d.soc == Math.rint(d.soc) ? 0 : 1) + sp + "%", 46, low ? C_RED : C_TXT);
            big.setTypeface(Typeface.DEFAULT_BOLD);
            c.addView(big);
            String sub = t("Ladezustand", "State of charge");
            if (has(d.remAh) && has(d.fullAh))
                sub += "  ·  " + num(d.remAh, 1) + sp + "Ah " + t("von", "of") + " " + num(d.fullAh, 1) + sp + "Ah";
            else if (has(d.remAh)) sub += "  ·  " + num(d.remAh, 1) + sp + "Ah";
            c.addView(text(sub, 13, C_DIM));
            batBody.addView(c, new LinearLayout.LayoutParams(-1, -2));
        }

        // Kacheln in zwei Spalten
        List<View> tiles = new ArrayList<>();
        if (has(d.volt)) tiles.add(tile(t("Spannung", "Voltage"), num(d.volt, 2) + sp + "V", C_TXT));
        if (has(d.amp)) tiles.add(tile(d.amp > 0.05 ? t("Strom (lädt)", "Current (charging)")
                        : d.amp < -0.05 ? t("Strom (entlädt)", "Current (discharging)") : t("Strom", "Current"),
                num(d.amp, 2) + sp + "A", d.amp > 0.05 ? 0xFF5BD38A : C_TXT));
        if (has(d.volt) && has(d.amp))
            tiles.add(tile(t("Leistung", "Power"), num(d.volt * d.amp, 0) + sp + "W", C_TXT));
        if (!has(d.soc) && has(d.remAh))
            tiles.add(tile(t("Restkapazität", "Remaining"), num(d.remAh, 1) + sp + "Ah", C_TXT));
        if (d.cycles >= 0) tiles.add(tile(t("Zyklen", "Cycles"), String.valueOf(d.cycles), C_TXT));
        if (d.chgOn >= 0) tiles.add(tile(t("Laden", "Charging"), d.chgOn == 1 ? t("an", "on") : t("aus", "off"),
                d.chgOn == 1 ? 0xFF5BD38A : C_RED));
        if (d.disOn >= 0) tiles.add(tile(t("Entladen", "Discharging"),
                d.disOn == 1 ? t("an", "on") : t("aus", "off"), d.disOn == 1 ? 0xFF5BD38A : C_RED));
        for (int i = 0; i < d.temps.length; i++)
            tiles.add(tile(t("Temperatur ", "Temperature ") + (i + 1), num(d.temps[i], 1) + sp + "°C", C_TXT));
        for (int i = 0; i < tiles.size(); i += 2) {
            LinearLayout row = new LinearLayout(this);
            row.setPadding(0, dp(8), 0, 0);
            LinearLayout.LayoutParams a = new LinearLayout.LayoutParams(0, -2, 1);
            a.setMargins(0, 0, dp(4), 0);
            row.addView(tiles.get(i), a);
            LinearLayout.LayoutParams b = new LinearLayout.LayoutParams(0, -2, 1);
            b.setMargins(dp(4), 0, 0, 0);
            if (i + 1 < tiles.size()) row.addView(tiles.get(i + 1), b);
            else row.addView(new View(this), b);
            batBody.addView(row);
        }

        if (d.alarm != null && !d.alarm.isEmpty()) {
            LinearLayout c = card();
            c.addView(text(t("Schutzmeldung", "Protection"), 13, C_DIM));
            c.addView(text(d.alarm, 15, C_RED));
            batBody.addView(c);
        }

        if (d.cells.length > 0) {
            LinearLayout c = card();
            double mn = 99, mx = 0;
            for (double v : d.cells) {
                mn = Math.min(mn, v);
                mx = Math.max(mx, v);
            }
            c.addView(text(t("Zellen", "Cells") + "  ·  " + t("Differenz ", "difference ")
                    + num((mx - mn) * 1000, 0) + sp + "mV", 13, C_DIM));
            for (int i = 0; i < d.cells.length; i++)
                c.addView(kv(t("Zelle ", "Cell ") + (i + 1), num(d.cells[i], 3) + sp + "V",
                        d.cells.length > 1 && d.cells[i] == mx ? C_AMBER
                                : d.cells.length > 1 && d.cells[i] == mn ? C_BLUE : C_TXT));
            batBody.addView(c);
        }

        if (!d.extra.isEmpty()) {
            LinearLayout c = card();
            for (Map.Entry<String, String> e : d.extra.entrySet()) c.addView(kv(e.getKey(), e.getValue(), C_TXT));
            batBody.addView(c);
        }

        if (!d.valid || stale) {
            TextView w = text(t("Keine neuen Daten vom Gerät.", "No new data from the device."), 13, C_RED);
            w.setPadding(dp(4), dp(8), dp(4), 0);
            batBody.addView(w);
        }
    }

    /** Erkannte Werte als Text fuer den Bericht. */
    void appendValues(StringBuilder s, BatData d) {
        if (has(d.soc)) s.append(String.format(Locale.US, "  %-16s %s\n", t("Ladezustand", "SOC"),
                num(d.soc, 1) + " %"));
        for (String[] r : rows(d))
            s.append(String.format(Locale.US, "  %-16s %s\n", r[0], r[1].replace('\u202F', ' ')));
        for (int i = 0; i < d.cells.length; i++)
            s.append(String.format(Locale.US, "  %-16s %s V\n", t("Zelle ", "Cell ") + (i + 1), num(d.cells[i], 3)));
        if (d.alarm != null && !d.alarm.isEmpty())
            s.append(String.format(Locale.US, "  %-16s %s\n", t("Schutzmeldung", "Protection"), d.alarm));
        for (Map.Entry<String, String> e : d.extra.entrySet())
            s.append(String.format(Locale.US, "  %-16s %s\n", e.getKey(), e.getValue()));
    }

    /** Nach dem Lesen der Dienste den ganzen Ablauf in die Warteschlange legen. */
    void plan(final BluetoothGatt g) {
        svcs = new ArrayList<>(g.getServices());
        int nChar = 0;
        for (BluetoothGattService s : svcs) nChar += s.getCharacteristics().size();
        log(svcs.size() + t(" Dienste, ", " services, ") + nChar + t(" Einträge", " characteristics"));

        ops.add(() -> {
            setStatus(t("Lese Werte …", "Reading values …"));
            advance();
        });
        for (BluetoothGattService s : svcs)
            for (final BluetoothGattCharacteristic c : s.getCharacteristics()) {
                if ((c.getProperties() & BluetoothGattCharacteristic.PROPERTY_READ) == 0) continue;
                ops.add(() -> {
                    String k = "r:" + key(c);
                    arm(k, 4000);
                    try {
                        if (!g.readCharacteristic(c)) {
                            log(t("lesen ", "read ") + su(c.getUuid()) + ": " + t("abgelehnt", "refused"));
                            done(k);
                        }
                    } catch (SecurityException e) {
                        done(k);
                    }
                });
            }

        for (BluetoothGattService s : svcs) {
            if ("1801".equals(su(s.getUuid()))) continue;
            for (final BluetoothGattCharacteristic c : s.getCharacteristics()) {
                final int p = c.getProperties();
                final boolean ntf = (p & BluetoothGattCharacteristic.PROPERTY_NOTIFY) != 0;
                final boolean ind = (p & BluetoothGattCharacteristic.PROPERTY_INDICATE) != 0;
                if (!ntf && !ind) continue;
                ops.add(() -> {
                    String k = "n:" + key(c);
                    try {
                        g.setCharacteristicNotification(c, true);
                        BluetoothGattDescriptor d = c.getDescriptor(CCCD);
                        if (d == null) {
                            log("Notify " + su(c.getUuid()) + ": " + t("kein 2902-Eintrag", "no 2902 descriptor"));
                            advance();
                            return;
                        }
                        log("Notify " + su(c.getUuid()) + t(" einschalten", " enable"));
                        arm(k, 4000);
                        d.setValue(ntf ? BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                                : BluetoothGattDescriptor.ENABLE_INDICATION_VALUE);
                        if (!g.writeDescriptor(d)) done(k);
                    } catch (SecurityException e) {
                        advance();
                    }
                });
            }
        }

        pickProtos();
        final int listen = probed ? LISTEN_PROBE_MS : LISTEN_MS;
        ops.add(() -> {
            setStatus(t("Höre " + listen / 1000 + " s mit, ob das Gerät von selbst sendet …",
                    "Listening " + listen / 1000 + " s whether the device sends by itself …"));
            log(t("höre mit", "listening"));
            advance();
        });
        addWait(listen);
        if (probed) ops.add(this::beginDetect);
        // Ende: leere Warteschlange -> advance() ruft finishCheck()
    }

    void closeGatt() {
        if (gatt == null) return;
        try {
            gatt.disconnect();
            gatt.close();
        } catch (Exception e) {
            // schon weg
        }
        gatt = null;
    }

    void finishCheck() {
        if (!active) return;
        active = false;
        ops.clear();
        h.removeCallbacks(opTimeout);
        h.removeCallbacks(waitDone);
        h.removeCallbacks(connTimeout);
        h.removeCallbacks(detectTick);
        h.removeCallbacks(liveTick);
        h.removeCallbacks(pumpTimeout);
        wq.clear();
        pumpKey = null;
        curProto = null;
        log(t("fertig", "done"));
        closeGatt();
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        report = buildReport();
        repView.setText(report);
        repScroll.post(() -> repScroll.scrollTo(0, 0));
        showReport(true);
        setStatus(svcs.isEmpty()
                ? t("Nicht ausgelesen – siehe Ablauf unten. Bericht trotzdem teilbar.",
                "Not read – see log below. The report can still be shared.")
                : t("Fertig. Bericht jetzt teilen.", "Done. Share the report now."));
        enable(shareBtn, true);
        enable(copyBtn, true);
        backBtn.setText(t("Zurück", "Back"));
    }

    // ------------------------------------------------------------------ Bericht

    String buildReport() {
        StringBuilder s = new StringBuilder();
        s.append("=== SOC BT-Check ").append(BuildConfig.VERSION).append(" ===\n");
        s.append(t("Zeit:    ", "Time:    "))
                .append(new SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.US).format(new Date())).append('\n');
        s.append(t("Handy:   ", "Phone:   ")).append(Build.MANUFACTURER).append(' ').append(Build.MODEL)
                .append(", Android ").append(Build.VERSION.RELEASE).append('\n');
        s.append(t("Gerät:   ", "Device:  ")).append(cur.name == null ? "-" : cur.name).append('\n');
        s.append(t("Adresse: ", "Address: ")).append(cur.mac).append('\n');
        s.append(t("Signal:  ", "Signal:  ")).append(cur.rssi).append(" dBm\n");
        s.append("MTU:     ").append(mtu).append('\n');

        s.append('\n').append(t("--- Werbedaten ---", "--- Advertising data ---")).append('\n');
        if (cur.rec == null || cur.rec.length == 0) s.append("-\n");
        else {
            s.append("RAW: ").append(hex(cur.rec)).append('\n');
            int i = 0;
            byte[] r = cur.rec;
            while (i < r.length) {
                int len = r[i] & 0xFF;
                if (len == 0 || i + 1 + len > r.length) break;
                int type = r[i + 1] & 0xFF;
                byte[] d = new byte[len - 1];
                System.arraycopy(r, i + 2, d, 0, len - 1);
                s.append(String.format(Locale.US, "  %02X %-12s ", type, advName(type)));
                if (type == 0xFF && d.length >= 2)
                    s.append(String.format(Locale.US, "ID 0x%02X%02X  ", d[1] & 0xFF, d[0] & 0xFF)).append(hex(d));
                else if (type == 0x08 || type == 0x09) s.append('"').append(new String(d)).append('"');
                else s.append(hex(d));
                s.append('\n');
                i += len + 1;
            }
        }

        StringBuilder std = new StringBuilder();
        for (BluetoothGattService sv : svcs)
            for (BluetoothGattCharacteristic c : sv.getCharacteristics()) {
                byte[] v = reads.get(key(c));
                if (v == null) continue;
                String val = stdValue(su(c.getUuid()), v);
                if (!val.isEmpty())
                    std.append(String.format(Locale.US, "  %-16s %s\n", stdName(su(c.getUuid())), val));
            }
        if (std.length() > 0)
            s.append('\n').append(t("--- Standardwerte (Bluetooth) ---", "--- Standard values (Bluetooth) ---"))
                    .append('\n').append(std);

        s.append('\n').append(t("--- Dienste ---", "--- Services ---")).append('\n');
        if (svcs.isEmpty()) s.append(t("(nicht gelesen)", "(not read)")).append('\n');
        for (BluetoothGattService sv : svcs) {
            String u = su(sv.getUuid());
            s.append('[').append(u).append("] ").append(stdName(u)).append('\n');
            for (BluetoothGattCharacteristic c : sv.getCharacteristics()) {
                String cu = su(c.getUuid());
                s.append("  ").append(cu).append("  ").append(props(c.getProperties()));
                String n = stdName(cu);
                if (!n.isEmpty()) s.append("  (").append(n).append(')');
                s.append('\n');
                byte[] v = reads.get(key(c));
                if (v != null) s.append("      = [").append(v.length).append("] ").append(hex(v)).append(ascii(v))
                        .append('\n');
                else if (readErr.containsKey(key(c)))
                    s.append("      = ").append(t("Fehler ", "error ")).append(readErr.get(key(c))).append('\n');
                if (v != null) {
                    String stv = stdValue(cu, v);
                    if (!stv.isEmpty()) s.append("      \u2192 ").append(stv).append('\n');
                }
            }
        }

        if (advData != null && advData.valid) {
            s.append('\n').append(t("--- Werte aus den Werbedaten (Liontron) ---",
                    "--- Values from advertising data (Liontron) ---")).append('\n');
            appendValues(s, advData);
        }

        s.append('\n').append(t("--- Erkennung ---", "--- Detection ---")).append('\n');
        if (!probed) s.append(t("nicht versucht (Schalter aus)", "not tried (switch off)")).append('\n');
        else {
            if (liveProto != null) {
                s.append(t("Erkannt als: ", "Detected as: ")).append(liveProto.id()).append("  [")
                        .append(liveProto.variant()).append("]\n");
                appendValues(s, liveProto.d);
            } else s.append(t("kein bekanntes Akku-Protokoll hat geantwortet",
                    "no known battery protocol answered")).append('\n');
            if (wideInfo != null)
                s.append(t("Breite Suche: ", "Wide search: ")).append(wideInfo)
                        .append(hits.isEmpty() ? t(" – keine Antwort", " – no answer") : "").append('\n');
            if (!tried.isEmpty()) {
                s.append(t("Ohne Antwort probiert:", "Tried without answer:")).append('\n');
                for (String x : tried) s.append("  ").append(x).append('\n');
            }
            for (Map.Entry<String, Integer> e : hits.entrySet())
                s.append(t("Antwort auf ", "Answer to ")).append(e.getKey()).append("  ").append(e.getValue())
                        .append(" Byte\n");
            if (liveProto == null) {
                List<String> g = Guess.lines(frames, de);
                if (!g.isEmpty()) {
                    s.append(t("Vermutungen aus den empfangenen Daten (ungeprüft):",
                            "Guesses from the received data (unverified):")).append('\n');
                    for (String x : g) s.append("  ").append(x).append('\n');
                }
            }
        }

        s.append('\n').append(t("--- Ablauf ---", "--- Log ---")).append('\n');
        s.append(t("Meldungen vom Gerät: ", "Notifications from device: ")).append(notifyCount).append('\n');
        s.append(logSb);
        return s.toString();
    }

    // ------------------------------------------------------------------ Helfer

    static byte[] hexBytes(String s) {
        byte[] b = new byte[s.length() / 2];
        for (int i = 0; i < b.length; i++) b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
        return b;
    }

    static String hex(byte[] b) {
        StringBuilder s = new StringBuilder(b.length * 3);
        for (int i = 0; i < b.length; i++) {
            if (i > 0) s.append(' ');
            s.append(String.format(Locale.US, "%02X", b[i] & 0xFF));
        }
        return s.toString();
    }

    /** Lesbarer Text hinter den Hex-Werten, wenn der Wert ueberwiegend aus druckbaren Zeichen besteht. */
    static String ascii(byte[] b) {
        if (b.length < 2) return "";
        int ok = 0;
        StringBuilder s = new StringBuilder();
        for (byte x : b) {
            int c = x & 0xFF;
            if (c >= 32 && c < 127) {
                ok++;
                s.append((char) c);
            } else s.append('.');
        }
        return ok * 4 >= b.length * 3 ? "  \"" + s + "\"" : "";
    }

    /** Abschliessende Nullen der Werbedaten weglassen. */
    static byte[] trimAdv(byte[] r) {
        if (r == null) return new byte[0];
        int i = 0;
        while (i < r.length) {
            int len = r[i] & 0xFF;
            if (len == 0 || i + 1 + len > r.length) break;
            i += len + 1;
        }
        byte[] o = new byte[i];
        System.arraycopy(r, 0, o, 0, i);
        return o;
    }

    /** Kurze Schreibweise fuer 16-Bit-UUIDs (FFE0), sonst die ganze UUID. */
    static String su(UUID u) {
        String s = u.toString();
        if (s.startsWith("0000") && s.endsWith(BASE_TAIL)) return s.substring(4, 8).toUpperCase(Locale.US);
        return s;
    }

    static String props(int p) {
        StringBuilder s = new StringBuilder();
        if ((p & BluetoothGattCharacteristic.PROPERTY_READ) != 0) s.append("READ ");
        if ((p & BluetoothGattCharacteristic.PROPERTY_WRITE) != 0) s.append("WRITE ");
        if ((p & BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) != 0) s.append("WRITE_NO_RESP ");
        if ((p & BluetoothGattCharacteristic.PROPERTY_NOTIFY) != 0) s.append("NOTIFY ");
        if ((p & BluetoothGattCharacteristic.PROPERTY_INDICATE) != 0) s.append("INDICATE ");
        return s.toString().trim();
    }

    static String advName(int t) {
        switch (t) {
            case 0x01: return "Flags";
            case 0x02: case 0x03: return "UUID16";
            case 0x04: case 0x05: return "UUID32";
            case 0x06: case 0x07: return "UUID128";
            case 0x08: case 0x09: return "Name";
            case 0x0A: return "TX-Power";
            case 0x16: return "ServiceData";
            case 0x19: return "Appearance";
            case 0xFF: return "Hersteller";
            default: return "";
        }
    }

    static String stdName(String u) {
        switch (u) {
            case "1800": return "Generic Access";
            case "1801": return "Generic Attribute";
            case "180A": return "Device Information";
            case "180F": return "Battery Service";
            case "2A00": return "Device Name";
            case "2A01": return "Appearance";
            case "2A04": return "Conn. Parameters";
            case "2A05": return "Service Changed";
            case "2A19": return "Battery Level";
            case "2A23": return "System ID";
            case "2A24": return "Model";
            case "2A25": return "Serial";
            case "2A26": return "Firmware";
            case "2A27": return "Hardware";
            case "2A28": return "Software";
            case "2A29": return "Manufacturer";
            case "2A50": return "PnP ID";
            default: return "";
        }
    }

    /**
     * Lesbare Deutung einer Standard-Characteristic (Device-Information-Service 180A,
     * Battery Service 180F, Geraetename). Liefert "" fuer alles andere – so wie es die
     * generischen Hersteller-Apps anzeigen, auch wenn der Akku kein BMS-Protokoll kann.
     */
    String stdValue(String u, byte[] v) {
        if (v == null || v.length == 0) return "";
        switch (u) {
            case "2A19": return (v[0] & 0xFF) + " %";
            case "2A00":   // Device Name
            case "2A24":   // Model
            case "2A25":   // Serial
            case "2A26":   // Firmware
            case "2A27":   // Hardware
            case "2A28":   // Software
            case "2A29":   // Manufacturer
                return asText(v);
            default: return "";
        }
    }

    /** Druckbarer Text aus einem Byte-Puffer (nicht druckbare Zeichen weglassen). */
    static String asText(byte[] v) {
        StringBuilder s = new StringBuilder(v.length);
        for (byte b : v) {
            int c = b & 0xFF;
            if (c >= 0x20 && c < 0x7F) s.append((char) c);
        }
        return s.toString().trim();
    }
}
