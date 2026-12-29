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
 * Auf Wunsch schickt die App zusaetzlich die bekannten Leseanfragen gaengiger Akku-Protokolle.
 */
public class MainActivity extends Activity {
    static final int C_BG = 0xFF0F1215, C_HEAD = 0xFF0B0D10, C_CARD = 0xFF181D22, C_LINE = 0xFF272E36,
            C_TXT = 0xFFE9EDF1, C_DIM = 0xFF8D97A2, C_AMBER = 0xFFF3A43B, C_DARK = 0xFF1E1206, C_BLUE = 0xFF3C8DFF,
            C_RED = 0xFFFF6A5C, C_INPUT = 0xFF20262D;
    static final int LISTEN_MS = 15000, MAX_NOTIFY_LINES = 300;
    static final UUID CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    static final String BASE_TAIL = "-0000-1000-8000-00805f9b34fb";

    /** Bekannte reine Leseanfragen (aendern nichts am Geraet). */
    static final String[] PROBE_NAME = {"LiTime", "JBD", "JK", "Daly"};
    static final byte[][] PROBE_DATA = {
            hexBytes("000004011355AA17"),
            hexBytes("DDA50300FFFD77"),
            jkFrame(0x96),
            hexBytes("A58090080000000000000000" + "BD"),
    };

    /** JK-Rahmen: AA 55 90 EB, Befehl, 14 Nullen, Summe ueber die ersten 19 Byte (zusammen 20 Byte). */
    static byte[] jkFrame(int cmd) {
        byte[] f = new byte[20];
        f[0] = (byte) 0xAA;
        f[1] = 0x55;
        f[2] = (byte) 0x90;
        f[3] = (byte) 0xEB;
        f[4] = (byte) cmd;
        int sum = 0;
        for (int i = 0; i < 19; i++) sum += f[i] & 0xFF;
        f[19] = (byte) sum;
        return f;
    }
    /** Nur in diese Dienste wird bei „Leseanfragen probieren“ geschrieben. */
    static final String[] PROBE_SERVICES = {"FFE0", "FFF0", "FF00", "6e400001-b5a3-f393-e0a9-e50e24dcca9e"};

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
    int notifyCount, mtu = 23;

    LinearLayout pageList, pageReport;
    Button scanBtn, shareBtn, copyBtn, backBtn;
    Switch probeSw;
    TextView hint, status, repView;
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
        probeSw.setText(t("Bekannte Leseanfragen probieren (nur bei Akkus)", "Try known read requests (batteries only)"));
        probeSw.setTextColor(C_TXT);
        probeSw.setTextSize(15);
        probeSw.setPadding(dp(4), dp(14), dp(4), dp(2));
        probeSw.setOnClickListener(v -> {
            if (!probeSw.isChecked()) return;
            new AlertDialog.Builder(this)
                    .setTitle(t("Leseanfragen senden?", "Send read requests?"))
                    .setMessage(t("Die App schickt dann die Leseanfragen von LiTime, JBD, JK und Daly an das Gerät. "
                                    + "Das sind reine Abfragen. Bitte nur bei Akkus einschalten, nicht bei Heizungen "
                                    + "oder anderen Geräten.",
                            "The app will then send the read requests of LiTime, JBD, JK and Daly to the device. "
                                    + "These only query data. Please enable this for batteries only, not for heaters "
                                    + "or other devices."))
                    .setPositiveButton(t("Einschalten", "Enable"), null)
                    .setNegativeButton(t("Abbrechen", "Cancel"), (d, w) -> probeSw.setChecked(false))
                    .setOnCancelListener(d -> probeSw.setChecked(false))
                    .show();
        });
        pageList.addView(probeSw);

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
        if (pageReport.getVisibility() == View.VISIBLE) leaveReport();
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
                if (st != BluetoothGatt.GATT_SUCCESS) log("   " + t("schreiben: Fehler ", "write: error ") + st);
                done("w:" + key(c));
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
            if (st == BluetoothGatt.GATT_SUCCESS && v != null) {
                reads.put(k, v);
                log(t("gelesen ", "read ") + su(c.getUuid()) + " [" + v.length + "]: " + hex(v) + ascii(v));
            } else {
                readErr.put(k, String.valueOf(st));
                log(t("lesen ", "read ") + su(c.getUuid()) + ": " + t("Fehler ", "error ") + st);
            }
            done("r:" + k);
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
        });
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

        ops.add(() -> {
            setStatus(t("Höre " + LISTEN_MS / 1000 + " s mit, ob das Gerät von selbst sendet …",
                    "Listening " + LISTEN_MS / 1000 + " s whether the device sends by itself …"));
            log(t("höre mit", "listening"));
            advance();
        });
        addWait(LISTEN_MS);

        if (probed) {
            final List<BluetoothGattCharacteristic> targets = new ArrayList<>();
            for (BluetoothGattService s : svcs) {
                String u = su(s.getUuid());
                boolean ok = false;
                for (String a : PROBE_SERVICES) if (a.equalsIgnoreCase(u)) ok = true;
                if (!ok) continue;
                for (BluetoothGattCharacteristic c : s.getCharacteristics())
                    if ((c.getProperties() & (BluetoothGattCharacteristic.PROPERTY_WRITE
                            | BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE)) != 0) targets.add(c);
            }
            if (targets.isEmpty())
                ops.add(() -> {
                    log(t("Leseanfragen: kein passender Dienst (FFE0/FFF0/FF00) – nichts gesendet",
                            "read requests: no matching service (FFE0/FFF0/FF00) – nothing sent"));
                    advance();
                });
            for (int i = 0; i < PROBE_NAME.length; i++) {
                final String name = PROBE_NAME[i];
                final byte[] data = PROBE_DATA[i];
                for (final BluetoothGattCharacteristic c : targets) {
                    ops.add(() -> {
                        curProbe = name + " -> " + su(c.getUuid());
                        setStatus(t("Leseanfrage ", "Read request ") + curProbe + " …");
                        log(">> " + curProbe + ": " + hex(data));
                        String k = "w:" + key(c);
                        arm(k, 2500);
                        try {
                            boolean noResp = (c.getProperties()
                                    & BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) != 0;
                            c.setWriteType(noResp ? BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE
                                    : BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);
                            c.setValue(data);
                            if (!g.writeCharacteristic(c)) {
                                log("   " + t("schreiben abgelehnt", "write refused"));
                                done(k);
                            }
                        } catch (SecurityException e) {
                            done(k);
                        }
                    });
                    addWait(1500);
                }
            }
            ops.add(() -> {
                curProbe = null;
                advance();
            });
        }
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
        log(t("fertig", "done"));
        closeGatt();
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        report = buildReport();
        repView.setText(report);
        repScroll.post(() -> repScroll.scrollTo(0, 0));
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
            }
        }

        s.append('\n').append(t("--- Leseanfragen ---", "--- Read requests ---")).append('\n');
        if (!probed) s.append(t("nicht gesendet (Schalter aus)", "not sent (switch off)")).append('\n');
        else if (hits.isEmpty()) s.append(t("keine Antwort auf LiTime, JBD, JK, Daly",
                "no answer to LiTime, JBD, JK, Daly")).append('\n');
        else for (Map.Entry<String, Integer> e : hits.entrySet())
                s.append(e.getKey()).append("  ").append(e.getValue()).append(" Byte\n");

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
}
