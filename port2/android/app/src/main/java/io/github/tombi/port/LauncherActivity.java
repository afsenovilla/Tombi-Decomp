package io.github.tombi.port;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.database.Cursor;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextPaint;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.VelocityTracker;
import android.view.View;
import android.widget.OverScroller;
import android.widget.Toast;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * The launcher shown before the game ("Selva" design, docs/PORT.md "4. Android"): the game library as its home (one card
 * per disc added, Library.java; three looks: carousel, list, cover), options (persisted in SharedPreferences, turned
 * into port flags for TombiActivity, per game version), the selected game's disc screen with the image picker (SAF), quit.
 * Drawn on a Canvas in a 1280x720 virtual space scaled to the screen; gamepad (D-pad/A/B/Start) and touch.
 * Options > Controls / Button mapping: the 14 PS1 buttons and the panel's actions, each bound by pressing the controller
 * button / trigger / stick (PadMap; saved as "padmap", handed to TombiActivity as EXTRA_PADMAP).
 * The look (stone, plank tabs, cream windows, leaves) is Skin.java's.  Fonts (Tombi Port Title, tools/title_font.py: Luckiest Guy, Apache 2.0, plus Russian letters; Nunito, OFL:
 * assets/fonts) are put there by the CI build; without them the system bold face is used.
 */
public class LauncherActivity extends Activity {
    // --lang; appended, stored indices keep their meaning.  Negative: a language in testing the disc does not have
    // (TEST_PATCH[-n - 1]; docs/PORT.md "Testing languages"), played over the English game
    static final int[] LANG_N = {0, 5, 6, 7, 8, 1, 2, 3, 4, -1, -2, -3};
    static final String[] LANG_NAME = {"English", "Español", "Português", "Svenska", "Dansk", "Français", "Deutsch", "Italiano", "Nederlands", "Polski", "Հայերեն", "Русский"};
    static final String[] TEST_PATCH = {"pl_test", "hy_test", "ru_test"};   // assets/patches/<name>.tpatch (text), .tbtr (graphics recipe)
    static final String[] INTRO_KEY = {"pl", "hy", "ru"};   // assets/patches/<key>_intro.wav: the language's dubbed intro (optional)
    static final String[] ASPECTS = {"auto", "4:3", "16:9", "21:9"};
    static final String[] PROMPTS = {"auto", "playstation", "xbox", "nintendo", "generic", "thor", "thor-black", "thor-white", "custom"};   // button icons (--prompts); new ones appended: stored indices keep their meaning; custom last (pcSet)
    static final int REQ_DISC = 2, REQ_EXPORT = 3, REQ_SAVE_IMPORT = 4, REQ_SAVE_EXPORT = 5, REQ_TRANSLATION = 6, REQ_WINGS_JP = 7, REQ_WINGS_P9 = 8, REQ_TOMBA2 = 9;
    static final String MAIN0_SHA1 = "bec8dc5f4116f5e497f2337eef8c523ff6dee8fc";   // EXE/MAIN0.EXE of SCES-01331
    static final String TEXT_PATCH = "es_mejorada.tombipatch.json";

    SharedPreferences prefs;
    Library lib;          // the game library (Library.java): the discs added, the selected one
    LauncherView view;
    SelvaDialog dlg;
    volatile String importStatus;
    /** the Disc screen shows the add flow (a disc being picked / added: its file name, its progress and its error), not
     *  the selected game; addName = the picked file; addFromLib = opened by "Add game" (a cancelled picker goes back) */
    volatile boolean adding, addFromLib;
    volatile String addName;

    /* the launcher's own language (Options > Game > Launcher language), independent of the game language: "" = the
     * system's, else one of the translations in res/values-xx.  Applied without a restart: getResources() hands out
     * resources for that locale (every getString / getStringArray / Toast / dialog of this activity goes through it)
     * and the view rebuilds its rows on the next draw */
    static final String[] UI_LANGS = {"", "en", "es", "fr", "de", "it", "nl", "pt", "sv", "da", "pl", "hy", "ru"};
    static final String[] UI_LANG_NAME = {null, "English", "Español", "Français", "Deutsch", "Italiano", "Nederlands", "Português", "Svenska", "Dansk", "Polski", "Հայերեն", "Русский"};
    Resources uiRes;

    /** Index of the launcher's language in UI_LANGS (0 = the device's). */
    int uiLangIdx() { return prefs == null ? 0 : clamp(prefs.getInt("uilang", 0), UI_LANGS.length); }
    /** Name of a launcher language, as shown in the options. */
    String uiLangName(int i) { return i == 0 ? getString(R.string.uilang_auto) : UI_LANG_NAME[i]; }
    /** c with the launcher's language, for the other screens (TouchEditActivity, the question in the game) */
    static Context uiContext(Context c) {
        int i = c.getSharedPreferences("launcher", 0).getInt("uilang", 0);
        if (i <= 0 || i >= UI_LANGS.length) return c;
        Configuration cfg = new Configuration(c.getResources().getConfiguration());
        cfg.setLocale(new Locale(UI_LANGS[i]));
        return c.createConfigurationContext(cfg);
    }
    /** Loads the texts in the language chosen for the launcher. */
    void applyUiLang() {
        String c = UI_LANGS[uiLangIdx()];
        if (c.isEmpty()) { uiRes = null; return; }
        Configuration cfg = new Configuration(super.getResources().getConfiguration());
        cfg.setLocale(new Locale(c));
        uiRes = createConfigurationContext(cfg).getResources();
    }
    /** Gives the resources in the chosen language, once they are loaded. */
    @Override
    public Resources getResources() { Resources r = uiRes; return r != null ? r : super.getResources(); }
    /** Loads the chosen language again when the device's settings change. */
    @Override
    public void onConfigurationChanged(Configuration c) {   // orientation / screen size (configChanges): rebuild for the new metrics
        super.onConfigurationChanged(c);
        if (uiRes != null) applyUiLang();
    }

    /** Opens the launcher: crash log, settings, native library, games and view. */
    @Override
    protected void onCreate(Bundle b) {
        // a launcher crash (menus, button mapping...) into tombi.log + the "crashed" marker: the crash card next time
        final android.content.Context app = getApplicationContext();
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override public void uncaughtException(Thread t, Throwable e) {
                CrashLog.append(app, "LAUNCHER UNCAUGHT EXCEPTION in thread \"" + t.getName() + "\" (" + version() + "): " + CrashLog.stack(e));
                CrashLog.writeMarker(app, CrashLog.CRASHED, "launcher exception: " + e + "\n");
                if (prev != null) prev.uncaughtException(t, e); else System.exit(2);
            }
        });
        super.onCreate(b);
        prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        lib = new Library(this, prefs);
        try { lib.migrate(); } catch (Throwable t) { CrashLog.append(this, "launcher: library migration: " + CrashLog.stack(t)); }
        applyUiLang();
        view = new LauncherView(this);
        dlg = new SelvaDialog(this);   // the launcher's dialogs, drawn over the menus (no system AlertDialog)
        android.widget.FrameLayout root = new android.widget.FrameLayout(this);
        root.addView(view, new android.widget.FrameLayout.LayoutParams(-1, -1));
        root.addView(dlg, new android.widget.FrameLayout.LayoutParams(-1, -1));
        setContentView(root);
        view.setFocusable(true);
        view.setFocusableInTouchMode(true);
        view.requestFocus();
    }

    // ---- the update check at start (one request to GitHub's releases API; silent offline or on any error) ----
    // The update row then installs the update itself: the release's APK is downloaded to the cache and handed to the
    // system's installer (a PackageInstaller session: no file provider, no storage permission), which asks the player
    // to confirm.  Anything that fails (no APK in the release, the download, a different signing key) opens the
    // release page in the browser, as the row did before.
    volatile String updateVer, updateUrl, updateApk, updateBusy;      // updateBusy: the row's text while it works
    static String updatePrefix = "https://github.com/afsenovilla/Tombi-Decomp/releases/download/";   // the only place an APK may come from
    static final String ACTION_UPDATE = "io.github.tombi.port.UPDATE_STATUS";
    /** major, minor, patch, quick-fix letter ("0.9.13a": 0.9.13 < 0.9.13a < 0.9.14; none = 0) */
    static int[] verTuple(String v) {
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("^v?(\\d+)\\.(\\d+)\\.(\\d+)([a-z]?)$").matcher(v == null ? "" : v.trim());
        return m.matches() ? new int[]{Integer.parseInt(m.group(1)), Integer.parseInt(m.group(2)), Integer.parseInt(m.group(3)),
                                       m.group(4).isEmpty() ? 0 : m.group(4).charAt(0)} : null;
    }
    /** Checks if version a is newer than version b. */
    static boolean newer(int[] a, int[] b) {
        for (int i = 0; i < 4; i++) if (a[i] != b[i]) return a[i] > b[i];
        return false;
    }
    /** The APK of a release (GitHub's JSON): the asset named ...-android.apk, from this project's downloads only. */
    static String apkAsset(org.json.JSONObject release) {
        org.json.JSONArray as = release.optJSONArray("assets");
        for (int i = 0; as != null && i < as.length(); i++) {
            org.json.JSONObject a = as.optJSONObject(i);
            if (a == null) continue;
            String u = a.optString("browser_download_url", "");
            if (a.optString("name", "").endsWith("-android.apk") && u.startsWith(updatePrefix)) return u;
        }
        return null;
    }
    long updLast;     // when the last check started
    String updNote;   // the result of the last "Check for updates now" (the row's status)
    /** Changes the text of the update row, from any thread. */
    void updateNote(final String t) {
        runOnUiThread(new Runnable() { public void run() { updNote = t; if (view != null) { view.build(); view.invalidate(); } } });
    }
    /** Asks GitHub in the background if there is a newer version. "manual" shows the answer always. */
    void checkUpdate(final boolean manual) {
        final String cur = version().substring(1);
        updLast = System.currentTimeMillis();
        if (manual) updateNote(getString(R.string.upd_checking));
        new Thread(new Runnable() { public void run() {
            try {
                int[] c = verTuple(cur);
                if (c == null) { if (manual) updateNote(getString(R.string.upd_latest, cur)); return; }
                java.net.HttpURLConnection h = (java.net.HttpURLConnection) new java.net.URL("https://api.github.com/repos/afsenovilla/Tombi-Decomp/releases/latest").openConnection();
                h.setConnectTimeout(6000); h.setReadTimeout(6000);
                h.setRequestProperty("Accept", "application/vnd.github+json");
                h.setRequestProperty("User-Agent", "tombi-port-launcher");
                if (h.getResponseCode() != 200) { if (manual) updateNote(getString(R.string.upd_failed)); return; }
                java.io.InputStream in = h.getInputStream();
                java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
                byte[] buf = new byte[8192]; int n;
                while ((n = in.read(buf)) > 0) bo.write(buf, 0, n);
                in.close(); h.disconnect();
                org.json.JSONObject j = new org.json.JSONObject(bo.toString("UTF-8"));
                int[] t = verTuple(j.optString("tag_name"));
                if (t == null || !newer(t, c) || j.optBoolean("draft") || j.optBoolean("prerelease")) {
                    if (manual) updateNote(getString(R.string.upd_latest, cur));
                    return;
                }
                final String v = t[0] + "." + t[1] + "." + t[2] + (t[3] != 0 ? String.valueOf((char) t[3]) : ""), url = j.optString("html_url", "https://github.com/afsenovilla/Tombi-Decomp/releases/latest");
                final String apk = apkAsset(j);
                runOnUiThread(new Runnable() { public void run() {
                    updateVer = v; updateUrl = url; updateApk = apk; updNote = getString(R.string.upd_new, v);
                    if (view != null) { view.build(); view.invalidate(); }
                } });
            } catch (Throwable t) { if (manual) updateNote(getString(R.string.upd_failed)); }
        } }, "tombi-update").start();
    }
    /** Opens the page of the new version in the browser. */
    void openUpdatePage() {
        try { startActivity(new Intent(Intent.ACTION_VIEW, android.net.Uri.parse(updateUrl))); }
        catch (Throwable t) { status(updateUrl); }
    }
    /** The update row's text while it works (null: the row offers the update again). */
    void updateRow(final String text) {
        runOnUiThread(new Runnable() { public void run() {
            updateBusy = text;
            if (view != null) { view.build(); view.invalidate(); }
        } });
    }
    /** Ends a failed update and, if asked, opens the download page instead. */
    void updateFailed(final boolean page) {
        runOnUiThread(new Runnable() { public void run() {
            updateBusy = null;
            if (view != null) { view.build(); view.invalidate(); }
            if (page) openUpdatePage();
        } });
    }
    /** Downloads and installs the new version, or opens its page when it has no APK. */
    void openUpdate() {
        if (updateBusy != null) return;                    // already downloading
        if (updateApk == null) { openUpdatePage(); return; }
        final String ver = updateVer, apk = updateApk;
        updateBusy = getString(R.string.upd_downloading, ver, 0);
        if (view != null) { view.build(); view.invalidate(); }
        new Thread(new Runnable() { public void run() {
            java.io.File f = new java.io.File(getCacheDir(), "update.apk");
            try {
                downloadUpdate(apk, f, ver);
                updateRow(getString(R.string.upd_installing, ver));
                installUpdate(f);
            } catch (Throwable t) {
                android.util.Log.w("tombi", "update: " + t);
                f.delete();
                updateFailed(true);
            }
        } }, "tombi-update-get").start();
    }
    /** Downloads the APK of the new version to a file and shows the progress. */
    void downloadUpdate(String url, java.io.File to, String ver) throws Exception {
        java.net.HttpURLConnection h = (java.net.HttpURLConnection) new java.net.URL(url).openConnection();
        h.setConnectTimeout(15000); h.setReadTimeout(30000);
        h.setRequestProperty("User-Agent", "tombi-port-launcher");
        try {
            if (h.getResponseCode() != 200) throw new java.io.IOException("HTTP " + h.getResponseCode());
            long total = h.getContentLength(), got = 0;
            int shown = 0, n;
            java.io.InputStream in = h.getInputStream();
            java.io.OutputStream out = new java.io.FileOutputStream(to);
            try {
                byte[] buf = new byte[65536];
                while ((n = in.read(buf)) > 0) {
                    out.write(buf, 0, n);
                    got += n;
                    int pct = total > 0 ? (int) (got * 100 / total) : 0;
                    if (pct != shown) { shown = pct; updateRow(getString(R.string.upd_downloading, ver, pct)); }
                }
            } finally { out.close(); in.close(); }
            if (got < 1000000 || (total > 0 && got != total)) throw new java.io.IOException("short download: " + got);
        } finally { h.disconnect(); }
    }
    /** Hands the APK to the system's installer; its answer comes back to onNewIntent (ACTION_UPDATE). */
    void installUpdate(java.io.File f) throws Exception {
        android.content.pm.PackageInstaller pi = getPackageManager().getPackageInstaller();
        android.content.pm.PackageInstaller.SessionParams sp = new android.content.pm.PackageInstaller.SessionParams(
            android.content.pm.PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        sp.setAppPackageName(getPackageName());
        int id = pi.createSession(sp);
        android.content.pm.PackageInstaller.Session se = pi.openSession(id);
        try {
            java.io.OutputStream out = se.openWrite("update.apk", 0, f.length());
            java.io.InputStream in = new java.io.FileInputStream(f);
            try {
                byte[] buf = new byte[65536]; int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                se.fsync(out);
            } finally { in.close(); out.close(); }
            Intent back = new Intent(this, LauncherActivity.class).setAction(ACTION_UPDATE).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP);
            int fl = android.app.PendingIntent.FLAG_UPDATE_CURRENT | (android.os.Build.VERSION.SDK_INT >= 31 ? 0x02000000 /* FLAG_MUTABLE */ : 0);
            se.commit(android.app.PendingIntent.getActivity(this, id, back, fl).getIntentSender());
        } finally { se.close(); }
    }
    /** Gets the answer of the Android installer. */
    @Override
    protected void onNewIntent(Intent in) {
        super.onNewIntent(in);
        if (in == null || !ACTION_UPDATE.equals(in.getAction())) return;
        int st = in.getIntExtra(android.content.pm.PackageInstaller.EXTRA_STATUS, android.content.pm.PackageInstaller.STATUS_FAILURE);
        if (st == android.content.pm.PackageInstaller.STATUS_PENDING_USER_ACTION) {      // the system's "install this update?" screen
            try { startActivity((Intent) in.getParcelableExtra(Intent.EXTRA_INTENT)); }
            catch (Throwable t) { updateFailed(true); }
            return;
        }
        new java.io.File(getCacheDir(), "update.apk").delete();
        if (st == android.content.pm.PackageInstaller.STATUS_SUCCESS) return;            // the new version replaces this process
        android.util.Log.w("tombi", "update: installer status " + st + " " + in.getStringExtra(android.content.pm.PackageInstaller.EXTRA_STATUS_MESSAGE));
        updateFailed(st != android.content.pm.PackageInstaller.STATUS_FAILURE_ABORTED);   // cancelled by the player: just the row again
    }

    /** Hides the system bars, checks for updates (once an hour at most) and refreshes the screen. */
    @Override
    protected void onResume() {
        super.onResume();
        immersive();
        // the automatic update check (the user, 2026-12-18): at start, and again when the launcher comes back (from the
        // game, from another app) an hour or more after the last one; "Check for updates now" on the App page anytime
        if (prefs.getBoolean("checkupdates", true) && System.currentTimeMillis() - updLast > 3600 * 1000L) checkUpdate(false);
        // the last game run ended abnormally (CrashLog markers): the crash card with the log, once
        try {
            if (CrashLog.markersStale(this)) CrashLog.clearMarkers(this);   // left by the build before an update
            else if (view.screen != LauncherView.CRASH && CrashLog.crashedLastRun(this)) view.setScreen(LauncherView.CRASH);
        } catch (Throwable ignored) { }
        view.invalidate();
        if (achScenesPending) {   // the achievement pictures' run has ended: now the game itself
            achScenesPending = false;
            CrashLog.clearMarkers(this);
            view.post(this::play);
        }
    }

    // ---- the game's log (CrashLog): copy / share / export ----
    void copyReport() {
        try {
            android.content.ClipboardManager cm = (android.content.ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
            cm.setPrimaryClip(android.content.ClipData.newPlainText("Tombi! log", CrashLog.report(this, 48 * 1024)));
            Toast.makeText(this, R.string.log_copied, Toast.LENGTH_SHORT).show();
        } catch (Throwable t) { Toast.makeText(this, String.valueOf(t), Toast.LENGTH_LONG).show(); }
    }
    /** Shares the log with another app. */
    void shareReport() {
        try {
            Intent i = new Intent(Intent.ACTION_SEND);
            i.setType("text/plain");
            i.putExtra(Intent.EXTRA_SUBJECT, "Tombi! Android log");
            i.putExtra(Intent.EXTRA_TEXT, CrashLog.report(this, 96 * 1024));
            startActivity(Intent.createChooser(i, getString(R.string.log_share)));
        } catch (Throwable t) { Toast.makeText(this, String.valueOf(t), Toast.LENGTH_LONG).show(); }
    }
    /** Asks where to save the log. */
    void exportReport() {
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("text/plain");
        i.putExtra(Intent.EXTRA_TITLE, "tombi-log-" + new java.text.SimpleDateFormat("yyyyMMdd-HHmmss", Locale.ROOT).format(new java.util.Date()) + ".txt");
        try { startActivityForResult(i, REQ_EXPORT); }
        catch (ActivityNotFoundException e) { Toast.makeText(this, getString(R.string.log_export_fail, String.valueOf(e.getMessage())), Toast.LENGTH_LONG).show(); }
    }
    /** Writes the log to the file that the player chose. */
    void writeExport(Uri u) {
        try {
            OutputStream o = getContentResolver().openOutputStream(u);
            if (o == null) throw new Exception("openOutputStream");
            try { o.write(CrashLog.report(this, 8 * 1024 * 1024).getBytes("UTF-8")); } finally { o.close(); }
            Toast.makeText(this, R.string.log_exported, Toast.LENGTH_SHORT).show();
        } catch (Throwable t) { Toast.makeText(this, getString(R.string.log_export_fail, String.valueOf(t.getMessage())), Toast.LENGTH_LONG).show(); }
    }

    /** Hides the system bars again when the window gets the focus. */
    @Override
    public void onWindowFocusChanged(boolean f) {
        super.onWindowFocusChanged(f);
        if (f) immersive();
    }

    /** Hides the system bars. */
    void immersive() {
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
    }

    // ---- settings ----
    int langIdx() {
        int def = Locale.getDefault().getLanguage().equals("es") ? 1 : 0;
        return clamp(prefs.getInt("lang", def), LANG_N.length);
    }
    /** the testing language chosen (its patch name), null for a language of the disc */
    String testPatch() { int n = LANG_N[langIdx()]; return n < 0 ? TEST_PATCH[-n - 1] : null; }
    /** Name of a game language, marked when it is still being tested. */
    String langName(int i) { return LANG_N[i] < 0 ? getString(R.string.lang_testing, LANG_NAME[i]) : LANG_NAME[i]; }
    /** the USA game's language: 0 English, k the k-th testing language (assets/patches/<TEST_PATCH[k - 1]>_usa.tpatch /
     *  .tbtr, made from the same translations by tools/usa_text.py and tools/gfx_preview/usa_tbtx.py) */
    boolean usaGame() { Library.Version v = ver(); return v != null && "usa".equals(v.key); }
    /** Index of the language chosen for the American disc (0 = English). */
    int usaLangIdx() { return clamp(prefs.getInt("lang_usa", 0), TEST_PATCH.length + 1); }
    /** Name of a language of the American disc. */
    String usaLangName(int k) {
        if (k == 0) return LANG_NAME[0];
        for (int i = 0; i < LANG_N.length; i++) if (LANG_N[i] == -k) return langName(i);
        return LANG_NAME[0];
    }
    /** Index of the chosen aspect ratio. */
    int aspectIdx() { return clamp(prefs.getInt("aspect", 0), ASPECTS.length); }
    static final int[] RUMBLE = { 0, 25, 50, 75, 100, 125, 150, 200 };   // --rumble steps, %
    /** Index of the chosen vibration strength. */
    int rumbleIdx() { return clamp(prefs.getInt("rumble", 4), RUMBLE.length); }
    static final String[] TOUCH = { "auto", "on", "off" };   // TombiActivity.EXTRA_TOUCH
    int touchIdx() { return clamp(prefs.getInt("touch", 2), TOUCH.length); }   // "off" until the player picks them (the user, 2026-12-17)
    static final int[] TOUCH_ALPHA = { 20, 30, 40, 50, 60, 70, 80, 100 };   // TombiActivity.EXTRA_TOUCH_ALPHA, %
    static final int[] TOUCH_SIZE = { 70, 80, 90, 100, 110, 120, 135, 150 };   // TombiActivity.EXTRA_TOUCH_SIZE, %
    static final int TOUCH_SIZE_DEFAULT = 3;
    /** Index of the chosen size of the touch buttons. */
    int touchSizeIdx() { int i = prefs.getInt("touch_size", TOUCH_SIZE_DEFAULT); return i >= 0 && i < TOUCH_SIZE.length ? i : TOUCH_SIZE_DEFAULT; }
    /** Index of the chosen opacity of the touch buttons. */
    int touchAlphaIdx() { return clamp(prefs.getInt("touch_alpha", 4), TOUCH_ALPHA.length); }
    /** Name of a vibration strength. */
    String rumbleName(int i) { return RUMBLE[i] == 0 ? getString(R.string.rumble_off) : RUMBLE[i] + " %"; }
    // --fps (shims/hfr.inc): presents per second, the in-between ones interpolated; the game keeps its 50 Hz speed.
    // "off" = one frame per vblank (the default); the old "fps60" switch counts as auto
    static final String[] FPS = { "off", "auto", "60", "90", "120", "144", "unlimited" };
    // OpenGL only: --internal-res and the graphics options --crt / --aa / --texture-filter (docs/PORT.md "Graphics options")
    static final int[] IRES = { 1, 2, 3, 4 };
    static final String[] CRT = { "off", "scanlines", "aperture", "tv" }, AA = { "off", "fxaa", "ssaa" }, TF = { "off", "bilinear", "3d" };
    /** Reads an option that is an index, kept below n. */
    int pick(String key, int n) { return clamp(prefs.getInt(key, 0), n); }
    /** Name of an internal resolution. */
    String iresName(int i) { return i == 0 ? getString(R.string.ires_orig) : IRES[i] + "x"; }
    /** Name of a CRT filter. */
    String crtName(int i) { return getString(new int[]{ R.string.fx_off, R.string.crt_scanlines, R.string.crt_aperture, R.string.crt_tv }[i]); }
    /** Name of an antialiasing mode. */
    String aaName(int i) { return i == 0 ? getString(R.string.fx_off) : AA[i].toUpperCase(); }
    /** Name of a texture filter. */
    String tfName(int i) { return getString(new int[]{ R.string.fx_off, R.string.tf_bilinear, R.string.tf_3d }[i]); }
    // --zoom-out ROWS: more picture above the frame, the frame wider in proportion (docs/PORT.md "Zoom out")
    static final int[] ZOOM = { 0, 16, 32, 48, 64 };
    /** Name of a zoom out level. */
    String zoomName(int i) { return i == 0 ? getString(R.string.fx_off) : String.valueOf(i); }
    /** Adds the arguments of the graphics options to the game's command line. */
    void gfxArgs(List<String> a) {
        if (pick("zoom", ZOOM.length) > 0) { a.add("--zoom-out"); a.add(String.valueOf(ZOOM[pick("zoom", ZOOM.length)])); }
        // the option off: level 4 set up but not shown until the zoom action (L2 by default, PadMap "zoom") turns it on
        else { a.add("--zoom-out"); a.add("64"); a.add("--zoom-start"); a.add("off"); }
        // rewind is optional: with no button bound to it the game keeps no history (runtime/rewind.c)
        if (new PadMap(prefs.getString("padmap", "")).src[PadMap.index("rewind")].length == 0) { a.add("--rewind-mb"); a.add("0"); }
        if (!flag("gl", false)) return;
        if (pick("ires", IRES.length) > 0) { a.add("--internal-res"); a.add(String.valueOf(IRES[pick("ires", IRES.length)])); }
        if (pick("crt", CRT.length) > 0) { a.add("--crt"); a.add(CRT[pick("crt", CRT.length)]); }
        if (pick("aa", AA.length) > 0) { a.add("--aa"); a.add(AA[pick("aa", AA.length)]); }
        if (pick("tf", TF.length) > 0) { a.add("--texture-filter"); a.add(TF[pick("tf", TF.length)]); }
        String sh = shaderChoice();   // a RetroArch preset (Shaders.java; the port draws it instead of the CRT filter / FXAA)
        if (!sh.isEmpty()) shaders().args(sh, shaderUser(sh), a);
    }

    // ---- RetroArch shaders (Shaders.java; docs/PORT.md "RetroArch shaders") ----
    Shaders shaders;
    String shBusy, shErr;   // the download row's status while it works / after it failed
    /** The shader collection, opened the first time it is needed. */
    Shaders shaders() { if (shaders == null) shaders = new Shaders(getFilesDir()); return shaders; }
    /** the chosen preset: "" (none), "cur:<id>" or a pack-relative .glslp / .slangp; "" while the pack is missing */
    String shaderSel() {
        String c = prefs.getString("shader", "");
        return c == null || c.isEmpty() || !shaders().ready() || shaders().files(c).isEmpty() ? "" : c;
    }
    /** the switch apart from the picker (the user, 2026-12-22): off keeps the chosen preset; before it, a chosen
     *  preset meant on */
    boolean shaderOn() { return prefs.getBoolean("shader_on", !prefs.getString("shader", "").isEmpty()); }
    /** the preset the game uses: the chosen one with the switch on, else "" */
    String shaderChoice() { return shaderOn() ? shaderSel() : ""; }
    /** choosing a preset turns the switch on */
    void shaderSet(String p) { prefs.edit().putString("shader", p).putBoolean("shader_on", true).apply(); }
    /** The player's own values for the parameters of a shader. */
    java.util.Map<String, Double> shaderUser(String choice) { return Shaders.parseUser(prefs.getString("shp:" + choice, "")); }
    /** Name of a shader, as shown in the options. */
    String shaderName(String choice) {
        if (choice.isEmpty()) return getString(R.string.sh_none);
        Shaders.Pick c = Shaders.pick(choice);
        if (c != null) return c.name != null ? c.name : c.id;
        return Shaders.fileName(choice);
    }
    /** the help line under the Filters page: the focused shader's description */
    String shaderDesc(String choice) {
        Shaders.Pick c = Shaders.pick(choice);
        if (choice.isEmpty()) return getString(R.string.sh_d_off);
        if (c == null) return choice.startsWith("hari/") ? getString(R.string.sh_d_hari) : getString(R.string.sh_d_pack, choice);
        int[] ids = {R.string.sh_d_pixel_aa, R.string.sh_d_bandlimit, R.string.sh_d_crt_1tap, R.string.sh_d_zfast,
                     R.string.sh_d_blurpi, R.string.sh_d_consumer, R.string.sh_d_royale, R.string.sh_d_royale_pal,
                     R.string.sh_d_hari_ag, R.string.sh_d_hari_slot, R.string.sh_d_hari_ntsc, R.string.sh_d_hari_4x};
        return getString(ids[Shaders.CURATED.indexOf(c)]);
    }
    /** the favourite shaders (the user, 2026-12-16): choices as in "shader", one per line, those the pack still has */
    List<String> shaderFavs() {
        List<String> r = new ArrayList<>();
        for (String x : prefs.getString("sh_favs", "").split("\n"))
            if (!x.isEmpty() && !r.contains(x) && !shaders().files(x).isEmpty()) r.add(x);
        return r;
    }
    /** Adds a shader to the favourites, or takes it out. */
    void shaderFavToggle(String choice) {
        List<String> f = new ArrayList<>();
        for (String x : prefs.getString("sh_favs", "").split("\n")) if (!x.isEmpty() && !f.contains(x)) f.add(x);
        if (f.contains(choice)) f.remove(choice); else f.add(choice);
        StringBuilder b = new StringBuilder();
        for (String x : f) { if (b.length() > 0) b.append('\n'); b.append(x); }
        prefs.edit().putString("sh_favs", b.toString()).apply();
    }
    /** Shows the progress or the error of the shader download, from any thread. */
    void shaderRefresh(final String busy, final String err) {
        runOnUiThread(new Runnable() { public void run() {
            shBusy = busy; shErr = err;
            if (view != null) { view.build(); view.invalidate(); }
        } });
    }
    /** libretro's pack, or Hari's small one inside it */
    void downloadShaders(final boolean hari) {
        if (shBusy != null) return;
        shBusy = getString(R.string.sh_dl_pct, 0); shErr = null;
        if (view != null) { view.build(); view.invalidate(); }
        new Thread(new Runnable() { public void run() {
            final int[] shown = {-1};
            try {
                Shaders.Progress pr = new Shaders.Progress() { public synchronized void at(long done, long total, boolean unpacking) {
                    if (unpacking) { shaderRefresh(getString(R.string.sh_unzip), null); return; }
                    int pct = total > 0 ? (int) (done * 100 / total) : 0;
                    if (pct > shown[0]) { shown[0] = pct; shaderRefresh(getString(R.string.sh_dl_pct, pct), null); }
                } };
                if (hari) shaders().downloadHari(pr); else shaders().download(pr);
                shaders().paramCache.clear(); shaders().total = -1;
                File[] old = ShaderPreview.dir(getFilesDir()).listFiles();   // (the old pack's previews; the still stays)
                if (old != null) for (File f : old) if (!f.equals(ShaderPreview.source(getFilesDir()))) f.delete();
                runOnUiThread(new Runnable() { public void run() { shPrevMem.clear(); shPrevBad.clear(); } });
                shaderRefresh(null, null);
            } catch (Throwable t) {
                CrashLog.append(LauncherActivity.this, "launcher: shader pack download: " + t);
                shaderRefresh(null, getString(R.string.sh_dl_fail));
            }
        } }, "tombi-shaders").start();
    }
    // ---- shader previews (ShaderPreview.java, libtombishader.so): one still of the user's own game, then each preset
    // drawn over it on the launcher's own OpenGL ES context, cached as PNGs (filesDir/shaders/previews) ----
    final java.util.Map<String, android.graphics.Bitmap> shPrevMem = new java.util.LinkedHashMap<String, android.graphics.Bitmap>(8, 0.75f, true) {
        @Override protected boolean removeEldestEntry(java.util.Map.Entry<String, android.graphics.Bitmap> e) { return size() > 6; }
    };
    final java.util.Set<String> shPrevBad = java.util.Collections.synchronizedSet(new java.util.HashSet<String>());
    final Object shPrevLock = new Object();
    String shPrevJob, shPrevJobKey;   // the latest preview asked for (only the latest is drawn next)
    String shPrevDoing;               // the one being drawn
    boolean shPrevRunning;
    /** the file name of a preview: the choice and the user's values for it */
    int shPrevW = 660, shPrevH = 495;   // the preview's size: the panel's on this screen, in screen pixels
    /** Name of the file that keeps the preview of a shader with its current values. */
    String shPrevKey(String choice) {
        // (r2: the engine at full precision on GL ES, 2026-12-18: the green previews drawn before are redrawn)
        String id = choice + "\n" + prefs.getString("shp:" + choice, "") + "\n" + shPrevW + "x" + shPrevH + "\nr2";
        String h;
        try {
            byte[] d = java.security.MessageDigest.getInstance("SHA-1").digest(id.getBytes("UTF-8"));
            StringBuilder b = new StringBuilder();
            for (int i = 0; i < 6; i++) b.append(String.format(java.util.Locale.ROOT, "%02x", d[i] & 0xff));
            h = b.toString();
        } catch (Throwable t) { h = Integer.toHexString(id.hashCode()); }
        String n = choice.isEmpty() ? "none" : choice.replaceAll("[^A-Za-z0-9]+", "_");
        return (n.length() > 40 ? n.substring(n.length() - 40) : n) + "_" + h;
    }
    /** Checks if there is a picture of the game for the shader previews. */
    boolean shPrevSource() { return ShaderPreview.source(getFilesDir()).isFile(); }
    /** previews on the Filters page: the shader pack there, OpenGL ES on (else the page says the filters need it) */
    boolean shPrevOn() { return flag("gl", false) && shaders().ready(); }
    /** the preview of a choice when it is ready (null: being drawn, or it failed: shPrevBad), asked for when it is not */
    android.graphics.Bitmap shPreview(String choice) {
        String k = shPrevKey(choice);
        android.graphics.Bitmap b = shPrevMem.get(k);
        if (b != null || shPrevBad.contains(k)) return b;
        File f = new File(ShaderPreview.dir(getFilesDir()), k + ".png");
        if (f.isFile()) {
            b = android.graphics.BitmapFactory.decodeFile(f.getAbsolutePath());
            if (b != null) { shPrevMem.put(k, b); return b; }
        }
        shaders();   // (made here, on the UI thread, before the worker uses it)
        synchronized (shPrevLock) {
            if (k.equals(shPrevDoing)) return null;
            shPrevJob = choice; shPrevJobKey = k;
            if (shPrevRunning) return null;
            shPrevRunning = true;
        }
        new Thread(new Runnable() { public void run() {
            while (true) {
                String c, key;
                synchronized (shPrevLock) {
                    c = shPrevJob; key = shPrevJobKey; shPrevJob = shPrevJobKey = null;
                    shPrevDoing = key;
                    if (c == null) { shPrevRunning = false; return; }
                }
                boolean ok = false;
                try {
                    List<String> a = new ArrayList<>();
                    if (!c.isEmpty()) shaders().args(c, shaderUser(c), a);
                    String preset = "";
                    StringBuilder params = new StringBuilder();
                    for (int i = 0; i + 1 < a.size(); i += 2) {
                        if ("--shader".equals(a.get(i))) preset = a.get(i + 1);
                        else if ("--shader-param".equals(a.get(i))) { if (params.length() > 0) params.append(';'); params.append(a.get(i + 1)); }
                    }
                    if (c.isEmpty() || !preset.isEmpty())
                        ok = ShaderPreview.make(ShaderPreview.source(getFilesDir()), preset, params.toString(), shPrevW, shPrevH,
                                                new File(ShaderPreview.dir(getFilesDir()), key + ".png"));
                } catch (Throwable t) { CrashLog.append(LauncherActivity.this, "launcher: shader preview " + c + ": " + t); }
                final boolean fok = ok; final String fc = c;
                if (!ok) shPrevBad.add(key);
                synchronized (shPrevLock) { shPrevDoing = null; }
                runOnUiThread(new Runnable() { public void run() {
                    if (!fok) CrashLog.append(LauncherActivity.this, "launcher: shader preview failed: " + fc);
                    if (view != null) view.invalidate();
                } });
            }
        } }, "tombi-shader-preview").start();
        return null;
    }
    /** a preview of this choice is being drawn or waits for its turn */
    boolean shPrevPending(String choice) {
        String k = shPrevKey(choice);
        synchronized (shPrevLock) { return shPrevRunning && !shPrevBad.contains(k) && !shPrevMem.containsKey(k); }
    }
    /** the still the previews are drawn on: the game itself, headless, a few seconds (debug area select 0:0, Village of
     *  All Beginnings, frame 1700: tools/shader_presets.py source_frame_cmd), into filesDir/shaders/previews */
    void makePreviewSource() {
        File pd = ShaderPreview.dir(getFilesDir());
        File[] old = pd.listFiles();   // (again: the still and every preview drawn on it go)
        if (old != null) for (File f : old) f.delete();
        shPrevMem.clear();
        pd.mkdirs();
        List<String> a = new ArrayList<>();
        File disc = discFile();
        if (dataReady()) { a.add("--data"); a.add(dataDir().getAbsolutePath()); }
        else if (disc != null) { a.add("--disc"); a.add(disc.getAbsolutePath()); }
        else return;
        a.add("--game-lib"); a.add("libtombi.so");
        a.add("--save-sub"); a.add("preview_saves");   // (the debug select saves nothing; the player's cards stay apart anyway)
        a.add("--files-dir"); a.add(filesDir().getAbsolutePath());
        String[] x = {"--headless", "--frames", String.valueOf(ShaderPreview.SOURCE_FRAME), "--skip-movies",
                      "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:0:2", "--poke", "1250:8009C962:0:2",
                      "--pad-script", "1000:start,1300:circle:3", "--dump-frames", pd.getAbsolutePath(),
                      "--dump-every", String.valueOf(ShaderPreview.SOURCE_FRAME), "--dump-from", String.valueOf(ShaderPreview.SOURCE_FRAME)};
        java.util.Collections.addAll(a, x);
        // the run ends by itself at that frame (exit status 0): not a crash for the crash card
        CrashLog.clearMarkers(this);
        CrashLog.writeMarker(this, CrashLog.CLEAN, "shader preview still " + System.currentTimeMillis() + "\n");
        CrashLog.append(this, "launcher: making the shader preview still");
        killStaleGame();
        shPrevBad.clear();
        try {
            Intent i = new Intent(this, TombiActivity.class);
            i.putExtra(TombiActivity.EXTRA_ARGS, a.toArray(new String[0]));
            startActivity(i);
            Toast.makeText(this, R.string.sh_prev_make_sub, Toast.LENGTH_SHORT).show();
        } catch (Throwable t) { CrashLog.append(this, "launcher: preview still: " + CrashLog.stack(t)); }
    }
    /** Index of the chosen frame rate. */
    int fpsIdx() { return clamp(prefs.getInt("fps", flag("fps60", false) ? 1 : 0), FPS.length); }
    /** "off" = the game's own rate: 60 for the USA / Japanese game and for PAL with the 60 Hz switch on, else 50 */
    String fpsName(int i) { return i == 0 ? (palGame() && !flag("hz60", false) ? "50 (PAL)" : "60 (NTSC)") : i == 1 ? "Auto" : i == FPS.length - 1 ? getString(R.string.fps_unlimited) : FPS[i]; }
    /* a short test buzz at the chosen strength on the device's own vibrator (what the game does at full big motor) */
    void rumbleTest() {
        try {
            int amp = Math.min(255, 255 * RUMBLE[rumbleIdx()] / 100);
            if (amp <= 0) return;
            android.os.Vibrator v = (android.os.Vibrator) getSystemService(VIBRATOR_SERVICE);
            if (v != null && v.hasVibrator()) TombiActivity.vibrate(v, amp, 250);
        } catch (Throwable ignored) { }
    }
    /** Index of the chosen button icons. */
    int promptIdx() { return clamp(prefs.getInt("prompts", 0), PROMPTS.length); }

    // ---- custom button icons: --prompts custom --prompt-colors (shims/prompts.c; tools/prompt_custom.py is the PC copy) ----
    /* per position (south, east, west, north = a b x y) a disc and a letter colour: pc_c<2*pos> / pc_c<2*pos+1>;
       pc_sym: the symbols (Xbox letters, Nintendo / Thor letters, PlayStation shapes) */
    static final String[] PC_SYMS = {"xbox", "nintendo", "ps"};
    static final int[] PC_PRESET_SYM = {1, 1, 1, 0, 1, 2, 0, 1, 1, 1, 0};   // names: R.array.pc_presets
    static final int[][] PC_PRESET_COLS = {
        {0x181818, 0xFFFFFF, 0x181818, 0xFFFFFF, 0x181818, 0xFFFFFF, 0x181818, 0xFFFFFF},   // Thor negro
        {0xECECE8, 0x828282, 0xECECE8, 0x828282, 0xECECE8, 0x828282, 0xECECE8, 0x828282},   // Thor blanco
        {0xF2C230, 0xFFFFFF, 0xC8281E, 0xFFFFFF, 0x2E8B4E, 0xFFFFFF, 0x1E3FB0, 0xFFFFFF},   // Thor arcoíris
        {0x292929, 0x3CB043, 0x292929, 0xE03C31, 0x292929, 0x2F6FD6, 0x292929, 0xF5C518},   // Xbox
        {0x292929, 0xFFEFDE, 0x292929, 0xFFEFDE, 0x292929, 0xFFEFDE, 0x292929, 0xFFEFDE},   // Nintendo
        {0x292929, 0x6B94FF, 0x292929, 0xFF5A52, 0x292929, 0xFF8484, 0x292929, 0x00FF00},   // PlayStation
        {0x1FAE4B, 0xFFFFFF, 0xD8D8D8, 0x404040, 0xE03C31, 0xFFFFFF, 0xD8D8D8, 0x404040},   // GameCube
        {0x5B3F9E, 0xFFFFFF, 0x5B3F9E, 0xFFFFFF, 0xB8A8E0, 0x3A2A6E, 0xB8A8E0, 0x3A2A6E},   // SNES (US)
        {0xF0C020, 0x5A4000, 0xD0302A, 0xFFE0D8, 0x3A9A50, 0xE0FFE0, 0x3050C0, 0xE0E8FF},   // SNES PAL / Super Famicom
        {0xB02828, 0xFFFFFF, 0xB02828, 0xFFFFFF, 0xD8C8A0, 0x7A1E1E, 0xD8C8A0, 0x7A1E1E},   // Famicom
        {0xA8E6CF, 0x3A3A3A, 0xFFB7B2, 0x3A3A3A, 0xC7CEEA, 0x3A3A3A, 0xFFDAC1, 0x3A3A3A},   // Pastel
    };
    static final int[] PC_PALETTE = {0x000000, 0x181818, 0x404040, 0x828282, 0xC8C8C8, 0xFFFFFF, 0xFFEFDE, 0xC8281E,
        0x7A1E1E, 0xF08030, 0xF5C518, 0xF2C230, 0x8CD040, 0x3CB043, 0x2E8B4E, 0x20A0A0, 0x40C8F0, 0x2F6FD6, 0x1E3FB0,
        0x5B3F9E, 0xB8A8E0, 0xFF8484, 0xE040A0, 0x8B5A2B};
    /** Colour of one of the custom button icons. */
    int pcCol(int i) { return prefs.getInt("pc_c" + i, PC_PRESET_COLS[0][i]) & 0xFFFFFF; }
    /** Index of the symbols of the custom button icons. */
    int pcSym() { return clamp(prefs.getInt("pc_sym", 1), PC_SYMS.length); }
    /** Index of the preset of the custom button icons. */
    int pcPreset() { return clamp(prefs.getInt("pc_preset", 0), PC_PRESET_COLS.length); }
    /* any change here selects the custom style ("Iconos de botones" = Personalizado) */
    void pcSet(int i, int rgb) { prefs.edit().putInt("pc_c" + i, rgb & 0xFFFFFF).putInt("prompts", PROMPTS.length - 1).apply(); }
    /** Chooses the symbols of the custom icons, and turns the custom icons on. */
    void pcSetSym(int s) { prefs.edit().putInt("pc_sym", s).putInt("prompts", PROMPTS.length - 1).apply(); }
    /** Applies a preset of colours and symbols to the custom icons. */
    void pcApplyPreset(int n) {
        SharedPreferences.Editor e = prefs.edit().putInt("pc_preset", n).putInt("pc_sym", PC_PRESET_SYM[n]).putInt("prompts", PROMPTS.length - 1);
        for (int i = 0; i < 8; i++) e.putInt("pc_c" + i, PC_PRESET_COLS[n][i]);
        e.apply();
    }
    /** The custom icons, written as an argument for the game. */
    String pcArg() {
        StringBuilder b = new StringBuilder();
        for (int pos = 0; pos < 4; pos++)
            b.append("abxy".charAt(pos)).append('=').append(String.format(java.util.Locale.ROOT, "%06X:%06X", pcCol(2 * pos), pcCol(2 * pos + 1))).append(',');
        return b.append("sym=").append(PC_SYMS[pcSym()]).toString();
    }
    static final String[] PC_DISC = {"...BCDDCB...", ".EC666666CE.", ".C66666666C.", "B6666666666B", "C6666666666C", "D6666666666D",
        "D6666666666D", "C6666666666C", "B6666666666B", ".C66666666C.", ".EC666666CE.", "...BCDDCB..."};
    static final int[][] PC_FONT6 = {{0x0C, 0x12, 0x21, 0x21, 0x3F, 0x21, 0x21, 0x21}, {0x3E, 0x21, 0x21, 0x3E, 0x21, 0x21, 0x21, 0x3E},
        {0x21, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x33, 0x21}, {0x21, 0x33, 0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C}};   // A B X Y
    /** Mixes two colours, t per cent of the second. */
    static int pcMix(int a, int b, int t) {
        int o = 0;
        for (int k = 0; k < 24; k += 8) { int x = a >> k & 255, y = b >> k & 255; o |= (x + (y - x) * t / 100) << k; }
        return o;
    }
    static int pcQ(int c) {   // 5 bits per channel, expanded as the port GPU does
        int o = 0;
        for (int k = 0; k < 24; k += 8) { int v = c >> k & 255; o |= ((v & 248) | (v >> 5)) << k; }
        return 0xFF000000 | o;
    }
    /** the 12 x 16 glyph of position pos as the game draws it (prompts.c draw(), PROMPT_CUSTOM): ARGB, 0 = transparent */
    static int[] pcGlyph(int pos, int sym, int disc, int letter) {
        char[] k = new char[16 * 12];   // '.', 'F' fill, 'S' shadow, 'Z' soft edge, or a rim letter B C D E
        boolean[] m = new boolean[16 * 12];
        java.util.Arrays.fill(k, '.');
        for (int y = 0; y < 12; y++) for (int x = 0; x < 12; x++) { char c = PC_DISC[y].charAt(x); k[(y + 2) * 12 + x] = c == '6' ? 'F' : c; }
        if (sym == 2) {
            if (pos == 0) for (int i = 0; i < 6; i++) { m[(5 + i) * 12 + 3 + i] = true; m[(5 + i) * 12 + 8 - i] = true; }
            else if (pos == 1) { int[] ring = {0x3C, 0x42, 0x81, 0x81, 0x81, 0x81, 0x42, 0x3C};
                for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) if ((ring[y] >> (7 - x) & 1) != 0) m[(4 + y) * 12 + 2 + x] = true; }
            else if (pos == 2) for (int i = 0; i < 6; i++) { m[5 * 12 + 3 + i] = m[10 * 12 + 3 + i] = m[(5 + i) * 12 + 3] = m[(5 + i) * 12 + 8] = true; }
            else { for (int y = 0; y <= 6; y++) { m[(4 + y) * 12 + 5 - y / 2] = true; m[(4 + y) * 12 + 6 + y / 2] = true; }
                for (int x = 2; x <= 9; x++) m[10 * 12 + x] = true; }
        } else {
            String order = sym == 0 ? "ABXY" : "BAYX";
            int ch = "ABXY".indexOf(order.charAt(pos));
            for (int y = 0; y < 8; y++) for (int x = 0; x < 6; x++) if ((PC_FONT6[ch][y] >> (5 - x) & 1) != 0) m[(4 + y) * 12 + 3 + x] = true;
        }
        for (int y = 14; y >= 0; y--) for (int x = 10; x >= 0; x--)
            if (m[y * 12 + x] && !m[(y + 1) * 12 + x + 1] && k[(y + 1) * 12 + x + 1] == 'F') k[(y + 1) * 12 + x + 1] = 'S';
        for (int y = 0; y < 16; y++) for (int x = 0; x < 12; x++) {
            if (k[y * 12 + x] != 'F' || m[y * 12 + x]) continue;
            if ((x > 0 && m[y * 12 + x - 1]) || (x < 11 && m[y * 12 + x + 1]) || (y > 0 && m[(y - 1) * 12 + x]) || (y < 15 && m[(y + 1) * 12 + x]))
                k[y * 12 + x] = 'Z';
        }
        int[] out = new int[16 * 12];
        for (int y = 0; y < 15; y++) for (int x = 0; x < 12; x++) {   // 1 px lower (rows 3..14)
            int i = y * 12 + x, c;
            if (m[i]) c = pcQ(letter);
            else switch (k[i]) {
                case 'F': c = pcQ(disc); break;
                case 'S': c = pcQ(pcMix(disc, 0, 30)); break;
                case 'Z': c = pcQ(pcMix(disc, letter, 35)); break;
                case 'B': c = 0xFFCEC6A5; break; case 'C': c = 0xFFA59C8C; break; case 'D': c = 0xFF8C8473; break;
                case 'E': c = 0xFFFFEFDE; break;
                default: c = 0;
            }
            out[i + 12] = c;
        }
        return out;
    }
    /** Changes the hue, the saturation and the brightness of a colour. */
    static int pcHsv(int rgb, int dh, int ds, int dv) {
        float[] h = new float[3];
        Color.colorToHSV(0xFF000000 | rgb, h);
        h[0] = (h[0] + dh + 360) % 360; h[1] = Math.max(0, Math.min(1, h[1] + ds / 100f)); h[2] = Math.max(0, Math.min(1, h[2] + dv / 100f));
        return Color.HSVToColor(h) & 0xFFFFFF;
    }
    // 60 Hz (NTSC speed, the speed the game was made for) is the default; 50 Hz is the original PAL speed, slower
    boolean flag(String k, boolean def) { return prefs.getBoolean(k, "hz60".equals(k) || def); }

    // ---- cut content: one switch per item (port/fixes.txt, --cut-content=LIST; the PC launcher's CUT_ITEMS) ----
    static final String[] CUT_ITEMS = {"boatman", "letter", "board", "berries", "bubble", "titles", "funga"};
    static final String CUT_PAL_ONLY = "titles";   // (reads PAL's title table: not offered for a USA game)
    static final int[] CUT_MORE = {1, 2, 3, 4, 5};   // the items of the Extras page's section "More cut content"
    static final int[] CUT_LABELS = {R.string.cut_boatman, R.string.cut_letter, R.string.cut_board, R.string.cut_berries, R.string.cut_bubble, R.string.cut_titles, R.string.cut_funga};
    /** the items switched on; settings saved with the old single switch ("cut") meant every item */
    List<String> cutItems() {
        if (prefs.contains("cut") && !prefs.contains("cut_boatman")) {
            boolean on = flag("cut", false);
            SharedPreferences.Editor e = prefs.edit();
            for (String k : CUT_ITEMS) e.putBoolean("cut_" + k, on);
            e.remove("cut").apply();
        }
        List<String> on = new ArrayList<>();
        for (String k : CUT_ITEMS) if (flag("cut_" + k, false)) on.add(k);
        return on;
    }

    // ---- the Charity Wings glide: the files it needs from the two demo discs, pulled out of the player's images ----
    static final String[][] WINGS_FILES = {{"AREA08/D002.000", "AREA08/D003.GAM", "SYSTEM/A00000.GAM"}, {"TOMBA/A00002.GAM", "TOMBA/AREA01/A007.000", "TOMBA/AREA01/A008.GAM"},
            {"MAIN.EXE", "CD/TOMBA2.IDX", "CD/TOMBA2.DAT", "CD/TOMBA2.IMG", "BIN/A00.BIN", "BIN/A04.BIN",
             "BIN/A07.BIN"}};   // 2: any Tombi! 2 disc, for --tomba3d, --pigs3d (A00.BIN) and --birds3d (A04.BIN; A07.BIN: its parrot, a sprite without it)
    static final int TOMBA2 = 2;
    static final String[] WINGS_SERIAL = {"SLPM-80165", "PCPX-96093", null};   // (null: every release has the files)
    static final int[] WINGS_TITLE = {R.string.wings_jp, R.string.wings_p9, R.string.tomba3d_disc};
    volatile String[] wingsStatus = new String[3];   // while checking an image (shown as the row's value)
    /** Folder with the files taken from another disc (demos or Tomba! 2). */
    File wingsDir(int which) { return new File(new File(filesDir(), "wings"), which == 0 ? "jpdemo" : which == 1 ? "pre9" : "tomba2"); }
    /** Checks if all the files taken from that disc are there. */
    boolean wingsReady(int which) {
        for (String n : WINGS_FILES[which]) if (!new File(wingsDir(which), n).isFile()) return false;
        return true;
    }
    /** the one switch of Tombi! 2's 3D models; up to 0.9.18b each had its own: on if any of them was */
    boolean models3d() { return flag("models3d", flag("tomba3d", false) || flag("pigs3d", false) || flag("birds3d", false)); }
    /** the files of one of the models: the common ones and its own (own: "BIN/A00.BIN" of --pigs3d, "BIN/A04.BIN" of --birds3d,
     *  null for --tomba3d); a folder imported before a model existed still gives the others */
    boolean tomba2Ready(String own) {
        for (String n : WINGS_FILES[TOMBA2]) if ((!n.startsWith("BIN/") || n.equals(own)) && !new File(wingsDir(TOMBA2), n).isFile()) return false;
        return true;
    }
    /** the row's value: busy, the checked image's name, or "not set" */
    String wingsValue(int which) {
        if (wingsStatus[which] != null) return wingsStatus[which];
        if (wingsReady(which)) return getString(R.string.wings_ok, prefs.getString("wings_name" + which, "?"), WINGS_FILES[which].length);
        // (a folder imported before a model existed: Tomba works and the new one does not, so the row says what to do)
        if (which == TOMBA2 && tomba2Ready(null)) return getString(R.string.tomba3d_again);
        return getString(R.string.wings_notset);
    }
    /** Asks for the image of the disc with the extra content. */
    void pickWings(int which) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);   // (updateModels)
        try { startActivityForResult(i, which == 0 ? REQ_WINGS_JP : which == 1 ? REQ_WINGS_P9 : REQ_TOMBA2); }
        catch (ActivityNotFoundException e) { status(getString(R.string.disc_nosaf)); }
    }
    /** "Update 3D models": the files of Tombi! 2's models out of the player's disc image once more, for the models a new version
     *  brings; the image picked last time while it can still be read, else (or picked before it was remembered) the picker */
    void updateModels() {
        if (wingsStatus[TOMBA2] != null) return;
        String saved = prefs.getString("wings_uri" + TOMBA2, null);
        if (saved != null) {
            final Uri u = Uri.parse(saved);
            try (InputStream in = getContentResolver().openInputStream(u)) {
                if (in != null && in.read() >= 0) {
                    wingsStatus[TOMBA2] = getString(R.string.wings_busy);
                    if (view != null) view.setScreen(view.screen);
                    new Thread(new Runnable() { public void run() { wingsImport(u, TOMBA2); } }, "tombi-wings").start();
                    return;
                }
            } catch (Exception e) { CrashLog.append(this, "update models: " + e); }   // (moved, deleted, permission gone)
        }
        pickWings(TOMBA2);
    }
    /** Reads the files WINGS_FILES[which] out of the picked image (.bin/.iso/.chd, inside a .zip/.7z, or a .zip of the
     *  disc's loose files) into files/wings/<disc>/ after checking the disc's serial (SYSTEM.CNF); runs on its own thread. */
    void wingsImport(Uri u, final int which) {
        final String name = displayName(u);
        wingsStatus[which] = getString(R.string.wings_busy);
        if (view != null) view.postInvalidate();
        File tmpDir = new File(getCacheDir(), "wings-import");
        deleteTree(tmpDir);
        tmpDir.mkdirs();
        android.os.ParcelFileDescriptor pfd = null;
        String msg;
        try {
            byte[] head = new byte[DiscArchive.headBytes()]; int hn = 0;
            try (InputStream hin = getContentResolver().openInputStream(u)) {
                int r0;
                while (hin != null && hn < head.length && (r0 = hin.read(head, hn, head.length - hn)) > 0) hn += r0;
            }
            int kind = DiscArchive.kind(head, hn, name);
            CrashLog.append(this, "wings import " + which + ": " + name + ", kind " + kind);
            String path = null, serial = null;
            java.util.Map<String, byte[]> got = null;
            if (kind == DiscArchive.RAR || kind == DiscArchive.NOT_IMAGE) { msg = getString(R.string.disc_notimage, name); throw new Exception(msg); }
            if (kind == DiscArchive.ZIP) {
                DiscArchive.Result zr;
                try (InputStream zin = getContentResolver().openInputStream(u)) {
                    if (zin == null) throw new java.io.FileNotFoundException(name);
                    zr = DiscArchive.unzip(zin, tmpDir, 64L << 20, null);
                }
                if (zr.image != null) path = zr.image.getAbsolutePath();
                else if (zr.looseFiles) {   // the disc's files as they are: take the ones needed straight from the zip
                    try (InputStream zin = getContentResolver().openInputStream(u)) {
                        got = DiscArchive.members(zin, WINGS_FILES[which]);
                    }
                    serial = zr.serial;
                } else { msg = getString(R.string.disc_zip_bad, name, "no disc image"); throw new Exception(msg); }
            } else {
                try {
                    pfd = getContentResolver().openFileDescriptor(u, "r");
                    if (pfd != null && pfd.getStatSize() > 0) path = "/proc/self/fd/" + pfd.getFd();
                } catch (Throwable t) { CrashLog.append(this, "wings import: no file descriptor (" + t + "): copying"); }
                if (path == null) {   // a stream only: copied to the cache
                    long size = sizeOf(u), free = getCacheDir().getUsableSpace();
                    if (free < (size > 0 ? size : 700L << 20) + (64L << 20)) { msg = getString(R.string.disc_space, (size > 0 ? size : 700L << 20) >> 20, free >> 20); throw new Exception(msg); }
                    File t = new File(tmpDir, kind == DiscArchive.SEVENZ ? "archive.7z" : "image.bin");
                    try (InputStream in = getContentResolver().openInputStream(u); FileOutputStream out = new FileOutputStream(t)) {
                        if (in == null) throw new java.io.FileNotFoundException(name);
                        byte[] buf = new byte[1 << 18]; int n;
                        while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                    }
                    path = t.getAbsolutePath();
                }
                if (kind == DiscArchive.SEVENZ) {
                    if (!nativeOk) throw new Exception("libtombidisc.so missing");
                    File o7 = new File(tmpDir, "7z");
                    o7.mkdirs();
                    String r7 = nativeUn7z(path, o7.getAbsolutePath());
                    CrashLog.append(this, "wings import: 7z: " + r7.replace('\n', ' '));
                    DiscArchive.Result zr = r7.startsWith("ok") ? DiscArchive.fromNative(r7, o7) : null;
                    if (zr == null || zr.image == null) { msg = getString(R.string.wings_7z, name); throw new Exception(msg); }
                    path = zr.image.getAbsolutePath();
                }
            }
            if (got == null) {   // an image: its ISO9660 files by path (disccheck.c)
                if (!nativeOk) throw new Exception("libtombidisc.so missing");
                String[] want = new String[WINGS_FILES[which].length + 1];
                System.arraycopy(WINGS_FILES[which], 0, want, 0, WINGS_FILES[which].length);
                want[want.length - 1] = "SYSTEM.CNF";
                byte[][] rd = nativeReadFiles(path, want);
                if (rd == null) { msg = getString(R.string.disc_notimage, name); throw new Exception(msg); }
                got = new java.util.HashMap<>();
                for (int i = 0; i < WINGS_FILES[which].length; i++) if (rd[i] != null) got.put(WINGS_FILES[which][i], rd[i]);
                byte[] cnf = rd[want.length - 1];
                if (cnf != null) serial = DiscArchive.serialOf(DiscArchive.bootOf(new String(cnf, "ISO-8859-1")));
            }
            List<String> missing = new ArrayList<>();
            for (String n : WINGS_FILES[which]) if (got.get(n) == null) missing.add(n);
            CrashLog.append(this, "wings import " + which + ": serial " + serial + ", missing " + missing);
            if (WINGS_SERIAL[which] != null && !WINGS_SERIAL[which].equals(serial)) { msg = getString(R.string.wings_bad, name, WINGS_SERIAL[which], serial == null ? "?" : serial); throw new Exception(msg); }
            if (!missing.isEmpty()) { msg = getString(R.string.wings_missing, name, android.text.TextUtils.join(", ", missing)); throw new Exception(msg); }
            File dir = wingsDir(which);
            deleteTree(dir);
            for (String n : WINGS_FILES[which]) {
                File f = new File(dir, n);
                f.getParentFile().mkdirs();
                try (FileOutputStream o = new FileOutputStream(f)) { o.write(got.get(n)); }
            }
            prefs.edit().putString("wings_name" + which, name).putString("wings_uri" + which, u.toString()).apply();
            if (which == TOMBA2) prefs.edit().putBoolean("models3d", true).apply();   // (picking the disc is asking for them)
            msg = null;
        } catch (Exception e) {
            msg = e.getMessage() != null && !e.getMessage().isEmpty() ? e.getMessage() : String.valueOf(e);
            CrashLog.append(this, "wings import " + which + " failed: " + e);
        } finally {
            if (pfd != null) try { pfd.close(); } catch (Exception ignored) { }
            deleteTree(tmpDir);
        }
        wingsStatus[which] = null;
        final String fm = msg;
        runOnUiThread(new Runnable() { public void run() {
            if (fm != null) saveDialog(getString(WINGS_TITLE[which]), fm);
            else {
                Toast.makeText(LauncherActivity.this, getString(R.string.wings_ok, name, WINGS_FILES[which].length), Toast.LENGTH_LONG).show();
                if (view != null && which == TOMBA2) view.setScreen(view.screen);   // (its switch may be on now)
            }
            if (view != null) view.invalidate();
        } });
    }
    /* second screen panel (runtime/panel.c, TombiActivity): default on when the device has a secondary display */
    boolean hasSecondDisplay() {
        try {
            android.hardware.display.DisplayManager dm = (android.hardware.display.DisplayManager) getSystemService(DISPLAY_SERVICE);
            android.view.Display[] ds = dm != null ? dm.getDisplays(android.hardware.display.DisplayManager.DISPLAY_CATEGORY_PRESENTATION) : null;
            return ds != null && ds.length > 0;
        } catch (Throwable t) { return false; }
    }
    /** Checks if the second screen's panel is on. */
    boolean secondScreenOn() { return flag("secondscreen", hasSecondDisplay()); }
    /* the game's HUD on the panel instead of the top screen (--hud-bottom): default on with a secondary display */
    boolean hudBottomOn() { return flag("hudbottom", hasSecondDisplay()); }
    /** Returns v, or 0 when it is not below n. */
    static int clamp(int v, int n) { return v < 0 || v >= n ? 0 : v; }

    /** The app's folder: the external one if there is one. */
    File filesDir() {
        File f = getExternalFilesDir(null);
        return f != null ? f : getFilesDir();
    }

    // ---- the selected game of the library (Library.java) ----
    Library.Game game() { return lib == null ? null : lib.selected(); }
    /** Version of the chosen game. */
    Library.Version ver() { Library.Game g = game(); return g == null ? null : g.ver; }
    /** the PAL game, Rev 1 or Rev 0 (or none yet): every option; another version shows only the options its port has
     *  (USA: no disc languages, translations, 50/60 Hz switch, glide; JP: also no panel, cut content, button icons) */
    boolean palGame() { Library.Version v = ver(); return v == null || v.palFamily(); }
    /** the version's game library is in this APK (libtombi_usa.so is only built when the CI has that disc) */
    boolean libPresent(Library.Version v) {
        if (v == null || v.lib == null) return false;
        String d = getApplicationInfo().nativeLibraryDir;
        return d == null || !new File(d).isDirectory() || new File(d, v.lib).isFile();
    }
    /** Disc image of the chosen game, when it is an old import that kept it. */
    File discFile() { Library.Game g = game(); return g == null ? null : g.legacyDisc(); }
    /** Checks if the chosen game can be played. */
    boolean ready() { Library.Game g = game(); return g != null && g.ready() && libPresent(g.ver); }
    /** Checks if the improved translation is on. */
    boolean textPatchOn() { return flag("textpatch", LANG_N[langIdx()] == 5); }

    /** files/patches/<name>, (re)extracted from the APK's assets/patches (the files are small; copying each time keeps
     *  them in step with an updated APK); null without it. */
    File patchAsset(String name) {
        // the PAL Rev 0 compile of the same file (NAME_rev0.tpatch / .tbtr) beside it: tombi2's Rev 0 build picks it by
        // itself (shims/tpatch.c, shims/gfx_recipe.c)
        int dot = name.lastIndexOf('.');
        if (dot > 0 && (name.endsWith(".tpatch") || name.endsWith(".tbtr")) && !name.contains("_rev0."))
            copyAsset(name.substring(0, dot) + "_rev0" + name.substring(dot));
        return copyAsset(name);
    }
    /** Copies a patch of the app to a file that the game can open. */
    File copyAsset(String name) {
        File f = new File(new File(filesDir(), "patches"), name);
        try {
            InputStream in = getAssets().open("patches/" + name);
            f.getParentFile().mkdirs();
            OutputStream out = new FileOutputStream(f);
            byte[] buf = new byte[1 << 15]; int n;
            try { while ((n = in.read(buf)) > 0) out.write(buf, 0, n); } finally { in.close(); out.close(); }
            return f;
        } catch (Exception e) { return f.isFile() ? f : null; }
    }

    /** the text patch and its compiled twin (tombi2 --text-patch X.tombipatch.json reads X.tpatch: tools/tpatch_build.py) */
    File textPatch() {
        patchAsset(TEXT_PATCH.replace(".tombipatch.json", ".tpatch"));
        return patchAsset(TEXT_PATCH);
    }

    /** the player's own translation (Options > Data > Import translation: a .tpatch made with tombi-text, docs/PORT.md
        "Your own translation file"); passed first, tombi2 then skips a later text patch that rebuilds the same files */
    File translationFile() { return new File(filesDir(), "translation.tpatch"); }

    /** Builds the game's command line from the launcher's options. */
    String[] buildArgs() {
        List<String> a = new ArrayList<>();
        File disc = discFile();
        Library.Version v = ver();
        if (dataReady()) { a.add("--data"); a.add(dataDir().getAbsolutePath()); }   // extracted on the device
        else if (disc != null) { a.add("--disc"); a.add(disc.getAbsolutePath()); }  // an image copied by an older version
        // the game library and saves folder of the version (loader.c; PAL: libtombi.so and files/saves as before)
        a.add("--game-lib"); a.add(v != null && v.lib != null ? v.lib : "libtombi.so");
        a.add("--save-sub"); a.add(v != null && v.saveSub != null ? v.saveSub : "saves");
        a.add("--files-dir"); a.add(filesDir().getAbsolutePath());   // the loader's files dir (taken out before port_main)
        if (!palGame()) return buildArgsOther(a);
        // a testing language: the English game with the language's text patch, the recipe of its graphics (tombi2
        // rebuilds them from the disc data at startup, shims/gfx_recipe.c) and the port's rules for them; the
        // player's own translation is not loaded with it
        String test = testPatch();
        File testText = test == null ? null : patchAsset(test + ".tpatch"), testGfx = test == null ? null : patchAsset(test + ".tbtr");
        boolean testing = testText != null && testGfx != null;
        if (testing) {
            a.add("--text-patch"); a.add(testText.getAbsolutePath());
            a.add("--gfx-recipe"); a.add(testGfx.getAbsolutePath());
            a.add("--gfx-loc");
            // its dubbed intro, when it has one: played in place of the audio of the English game's intro movie
            // (100_B.STR on PAL Rev 1 and Rev 0)
            introArgs(a, -LANG_N[langIdx()] - 1, "100_B");
        } else if (translationFile().isFile()) { a.add("--text-patch"); a.add(translationFile().getAbsolutePath()); }
        if (textPatchOn() && LANG_N[langIdx()] == 5) {
            File tp = textPatch();
            if (tp != null) { a.add("--text-patch"); a.add(tp.getAbsolutePath()); }
        }
        a.add("--lang"); a.add(String.valueOf(Math.max(0, LANG_N[langIdx()])));
        // the graphic redraws in the language's words (NOW LOADING, LOAD / SAVE, TRY AGAIN) are built by tombi2 itself
        // from the disc data at startup for every --lang 1-8 (shims/gfx_es.c); --gfx-es is its default
        if (LANG_N[langIdx()] == 5) a.add("--gfx-es");
        a.add("--aspect"); a.add(ASPECTS[aspectIdx()]);
        if (flag("squarepx", false)) { a.add("--pixels"); a.add("square"); }   // the wide frame with square pixels, not a TV's (runtime/main.c)
        a.add("--renderer"); a.add(flag("gl", false) ? "gl" : "soft");
        gfxArgs(a);
        List<String> cut = cutItems();   // the pick list (--cut-content=LIST; every item = the plain switch)
        if (!cut.isEmpty()) {
            a.add(cut.size() == CUT_ITEMS.length ? "--cut-content" : "--cut-content=" + android.text.TextUtils.join(",", cut));
            // English cut lines: tombi2 picks en_cut_content.tpatch from --patch-dir by itself (as the PC launcher does)
            if (LANG_N[langIdx()] == 0 && (cut.contains("boatman") || cut.contains("letter") || cut.contains("board"))
                    && patchAsset("en_cut_content.tpatch") != null) { a.add("--patch-dir"); a.add(new File(filesDir(), "patches").getAbsolutePath()); }
        }
        // the lost Charity Wings glide (runtime/wings.c): its own switch, the files of the two demo discs (wingsImport)
        if (flag("wings", false) && wingsReady(0) && wingsReady(1)) {
            a.add("--wings-glide"); a.add(wingsDir(0).getAbsolutePath());
            a.add("--wings-pre9"); a.add(wingsDir(1).getAbsolutePath());
        }
        if (flag("debugmenu", false)) a.add("--debug-menu");
        if (flag("showcoll", false)) a.add("--show-collision");
        // the panel only with the option on AND a secondary display present now (off: no Presentation, no HUD move)
        boolean panel = secondScreenOn() && hasSecondDisplay();
        if (panel) a.add("--second-screen");
        if (panel && hudBottomOn()) a.add("--hud-bottom");
        if (flag("dualshock", false)) a.add("--dualshock");
        a.add("--rumble"); a.add(String.valueOf(RUMBLE[rumbleIdx()]));   // runtime/sdl.c: vibration intensity
        a.add("--prompts"); a.add(PROMPTS[promptIdx()]);
        if ("custom".equals(PROMPTS[promptIdx()])) { a.add("--prompt-colors"); a.add(pcArg()); }
        if (flag("skipintro", false)) a.add("--skip-intro");
        if (flag("subtitles", false)) a.add("--subtitles");
        achArgs(a, testing ? INTRO_KEY[-LANG_N[langIdx()] - 1] : null);
        if (flag("hz60", false)) { a.add("--hz"); a.add("60"); }
        if (fpsIdx() > 0) { a.add("--fps"); a.add(FPS[fpsIdx()]); }
        if (flag("showfps", false)) a.add("--show-fps");
        if (flag("fastload", false)) a.add("--fast-load");   // the loader's steps in one go, no NOW LOADING (shims/psyq.c)
        a.add("--fit");   // the game always fills the screen (aspect kept)
        cheatArgs(a);
        return a.toArray(new String[0]);
    }
    /** the cheats (tools/port_mods.py): the --poke NAME+OFF forms, which each build resolves to its own release's GAME
     *  (shims/psyq.c port_addr_of_name), so they are the same for PAL and USA */
    void cheatArgs(List<String> a) {
        // the port's own logo on the title screen (runtime/rewilded.c): PAL and USA
        if (flag("rewilded", false) && (palGame() || usaGame())) a.add("--rewilded-logo");
        // Tombi! 2's 3D Tomba (runtime/tomba3d.c), from the files of the player's Tombi! 2 disc (wingsImport)
        if (models3d() && tomba2Ready(null)) { a.add("--tomba3d"); a.add(wingsDir(TOMBA2).getAbsolutePath()); }
        // its pigs (runtime/pigs3d.c), from the same files
        if (models3d() && tomba2Ready("BIN/A00.BIN")) { a.add("--pigs3d"); a.add(wingsDir(TOMBA2).getAbsolutePath()); }
        // and its Kokka bird (runtime/birds3d.c)
        if (models3d() && tomba2Ready("BIN/A04.BIN")) { a.add("--birds3d"); a.add(wingsDir(TOMBA2).getAbsolutePath()); }
        if (flag("inflives", false)) { a.add("--poke-every"); a.add("50:GAME+20:63:1"); }
        if (flag("infhealth", false)) { a.add("--poke-every"); a.add("1:GAME+10:4:1"); }
        // loading a save keeps the saved vitality (port/fixes.txt memCardFileListStep; PAL and USA refill it, JP never does)
        if (flag("nosaveheal", false)) a.add("--no-save-heal");
    }
    /** the achievements and their pop-up (runtime/achievements.c, ach_toast.c): on unless switched off; lang, the
     *  testing language's code (pl, hy) for the pop-up's words, the game being English then */
    void achArgs(List<String> a, String lang) {
        if (!flag("achievements", true)) return;
        a.add("--achievements");
        if (lang != null) { a.add("--ach-lang"); a.add(lang); }
    }
    /** the dubbed intro of testing language k (assets/patches/<INTRO_KEY[k]>_intro.wav), when it has one: --movie-audio
     *  MOVIE=FILE, MOVIE being the English intro movie of the game's disc */
    void introArgs(List<String> a, int k, String movie) {
        File intro = k >= 0 && k < INTRO_KEY.length ? patchAsset(INTRO_KEY[k] + "_intro.wav") : null;
        if (intro != null) { a.add("--movie-audio"); a.add(movie + "=" + intro.getAbsolutePath()); }
    }

    /** another version (USA): English (or a testing language) and its own 60 Hz; the disc languages, text patch, NTSC picture, glide and
     *  event-title cut content are PAL-only in the port (docs/USA.md "Native port"); the panel, the debug menu and the cheats run in both */
    String[] buildArgsOther(List<String> a) {
        if (usaGame() && usaLangIdx() > 0) {   // a testing language over the USA game: its USA text patch and graphics recipe
            String test = TEST_PATCH[usaLangIdx() - 1] + "_usa";
            File testText = patchAsset(test + ".tpatch"), testGfx = patchAsset(test + ".tbtr");
            if (testText != null && testGfx != null) {
                a.add("--text-patch"); a.add(testText.getAbsolutePath());
                a.add("--gfx-recipe"); a.add(testGfx.getAbsolutePath());
                a.add("--gfx-loc");
                introArgs(a, usaLangIdx() - 1, "100US");   // the same English audio as PAL's 100_B.STR
            }
        }
        a.add("--aspect"); a.add(ASPECTS[aspectIdx()]);
        if (flag("squarepx", false)) { a.add("--pixels"); a.add("square"); }   // the wide frame with square pixels, not a TV's (runtime/main.c)
        a.add("--renderer"); a.add(flag("gl", false) ? "gl" : "soft");
        gfxArgs(a);
        if (usaGame()) {   // the second-screen panel, as on PAL (docs/USA.md "Second-screen panel")
            boolean panel = secondScreenOn() && hasSecondDisplay();
            if (panel) a.add("--second-screen");
            if (panel && hudBottomOn()) a.add("--hud-bottom");
        }
        if (flag("dualshock", false)) a.add("--dualshock");
        a.add("--rumble"); a.add(String.valueOf(RUMBLE[rumbleIdx()]));
        if (usaGame()) {   // the button icons of the pad in use, as on PAL
            a.add("--prompts"); a.add(PROMPTS[promptIdx()]);
            if ("custom".equals(PROMPTS[promptIdx()])) { a.add("--prompt-colors"); a.add(pcArg()); }
        }
        if (usaGame()) {   // the cut content the USA build has (runtime/main.c): every item but the event titles
            List<String> cut = cutItems();
            cut.remove(CUT_PAL_ONLY);
            if (!cut.isEmpty()) {
                a.add("--cut-content=" + android.text.TextUtils.join(",", cut));
                // English cut lines: tombi2 picks en_cut_content_usa.tpatch from --patch-dir (not over a testing language)
                if (usaLangIdx() == 0 && (cut.contains("boatman") || cut.contains("letter") || cut.contains("board"))
                        && patchAsset("en_cut_content_usa.tpatch") != null) { a.add("--patch-dir"); a.add(new File(filesDir(), "patches").getAbsolutePath()); }
            }
        }
        if (flag("skipintro", false)) a.add("--skip-intro");
        if (flag("subtitles", false)) a.add("--subtitles");
        if (usaGame()) achArgs(a, usaLangIdx() > 0 ? INTRO_KEY[usaLangIdx() - 1] : null);
        if (fpsIdx() > 0) { a.add("--fps"); a.add(FPS[fpsIdx()]); }
        if (flag("showfps", false)) a.add("--show-fps");
        if (flag("fastload", false)) a.add("--fast-load");   // the loader's steps in one go, no NOW LOADING (shims/psyq.c)
        a.add("--fit");
        if (flag("debugmenu", false)) a.add("--debug-menu");
        if (flag("showcoll", false)) a.add("--show-collision");
        cheatArgs(a);
        return a.toArray(new String[0]);
    }

    /* a ":game" process left from an earlier game (still tearing down, or kept cached by Android) would be reused for the
       new TombiActivity, where the low range is already taken: kill it (same UID) and wait until it is gone */
    void killStaleGame() {
        try {
            android.app.ActivityManager am = (android.app.ActivityManager) getSystemService(Context.ACTIVITY_SERVICE);
            String name = getPackageName() + ":game";
            for (int tries = 0; tries < 40; tries++) {
                int pid = 0;
                java.util.List<android.app.ActivityManager.RunningAppProcessInfo> l = am.getRunningAppProcesses();
                if (l != null) for (android.app.ActivityManager.RunningAppProcessInfo p : l) if (name.equals(p.processName)) pid = p.pid;
                if (pid == 0) { if (tries > 0) CrashLog.append(this, "launcher: stale :game process gone"); return; }
                if (tries == 0) CrashLog.append(this, "launcher: a :game process (pid " + pid + ") is still there: killing it");
                android.os.Process.killProcess(pid);
                try { Thread.sleep(50); } catch (InterruptedException ignored) { }
            }
            CrashLog.append(this, "launcher: the stale :game process did not go away in 2 s; starting anyway");
        } catch (Throwable t) { CrashLog.append(this, "launcher: killStaleGame: " + t); }
    }

    /** Starts the chosen game, or says why it can not start. */
    void play() {
        Library.Game g = game();
        if (g != null && g.ver != null && (!g.ver.supported() || !libPresent(g.ver))) {
            saveDialog(versionName(g.ver), getString(g.ver.supported() ? R.string.lib_nolib_long : R.string.lib_unsupported_long, versionName(g.ver)));
            return;
        }
        if (!ready()) {
            if (g == null) { view.setScreen(LauncherView.DISC); addFromLib = true; pickDisc(); return; }   // (the progress is drawn there)
            Toast.makeText(this, R.string.need_disc, Toast.LENGTH_LONG).show();
            view.setScreen(LauncherView.DISC);
            return;
        }
        String[] args;
        try { args = buildArgs(); }
        catch (Throwable t) { Toast.makeText(this, String.valueOf(t), Toast.LENGTH_LONG).show(); return; }
        if (makeAchScenes(g, args)) return;   // (the game starts once they are made: onResume)
        // markers (CrashLog): "running" until TombiActivity finishes cleanly; a stale "crashed" is cleared
        CrashLog.clearMarkers(this);
        CrashLog.writeMarker(this, CrashLog.RUNNING, "launcher " + version() + " " + System.currentTimeMillis() + "\n");
        CrashLog.append(this, "launcher: playing " + g.serial + " (" + (g.ver != null ? g.ver.key : "?") + ")");
        killStaleGame();
        try {
            Intent i = new Intent(this, TombiActivity.class);
            i.putExtra(TombiActivity.EXTRA_ARGS, args);
            String pm = "";
            try { pm = prefs.getString("padmap", ""); } catch (Throwable t) { CrashLog.append(this, "launcher: padmap pref: " + t); }
            i.putExtra(TombiActivity.EXTRA_PADMAP, pm);
            i.putExtra(TombiActivity.EXTRA_TOUCH, TOUCH[touchIdx()]);
            i.putExtra(TombiActivity.EXTRA_TOUCH_STYLE, prefs.getInt("touch_style", 0));
            i.putExtra(TombiActivity.EXTRA_TOUCH_ALPHA, TOUCH_ALPHA[touchAlphaIdx()]);
            i.putExtra(TombiActivity.EXTRA_TOUCH_SIZE, TOUCH_SIZE[touchSizeIdx()]);
            i.putExtra(TombiActivity.EXTRA_TOUCH_LAYOUT, prefs.getString("touch_layout", ""));
            startActivity(i);
        }
        catch (Throwable t) {
            CrashLog.append(this, "launcher: startActivity(TombiActivity) failed: " + CrashLog.stack(t));
            CrashLog.writeMarker(this, CrashLog.CRASHED, "startActivity failed: " + t + "\n");
            view.setScreen(LauncherView.CRASH);
        }
    }

    /** the pictures of the achievements that are scenes of the game (runtime/ach_scenes.c): made once by the game
     *  itself, headless (a few seconds), into the version's saves folder, before the first game with the achievements
     *  on; true when that run was started (play() again from onResume when it ends).  Tried once per launcher run. */
    static final String ACH_SCENES_DONE = "done_7";   // = ach_scenes.c SCENES_DONE
    boolean achScenesPending, achScenesTried;
    /** Folder with the pictures of the achievements of a game. */
    File achScenesDir(Library.Game g) {
        String sub = g != null && g.ver != null && g.ver.saveSub != null ? g.ver.saveSub : "saves";
        return new File(new File(filesDir(), sub), "ach_scenes");
    }
    /** the achievements switched on (the user, 2026-12-18: off and on again makes the pictures again): the old pictures
     *  deleted and made now, the game's screen saying so until they are done; the game does not start after them */
    void remakeAchScenes() {
        Library.Game g = game();
        if (g == null || !ready()) return;
        File[] old = achScenesDir(g).listFiles();
        if (old != null) for (File f : old) f.delete();
        String[] args;
        try { args = buildArgs(); } catch (Throwable t) { return; }
        achScenesTried = false;
        if (makeAchScenes(g, args)) achScenesPending = false;
    }
    /** Makes the pictures of the achievements before the first game, if they are missing. */
    boolean makeAchScenes(Library.Game g, String[] args) {
        if (achScenesTried || !java.util.Arrays.asList(args).contains("--achievements")) return false;
        if (new File(achScenesDir(g), ACH_SCENES_DONE).isFile()) return false;
        achScenesTried = true;
        List<String> a = new ArrayList<>(java.util.Arrays.asList(args));
        a.add("--headless"); a.add("--ach-scenes-make");
        // the run ends by itself (exit status 0): not a crash for the crash card
        CrashLog.clearMarkers(this);
        CrashLog.writeMarker(this, CrashLog.CLEAN, "achievement scenes " + System.currentTimeMillis() + "\n");
        CrashLog.append(this, "launcher: making the achievement scene pictures");
        killStaleGame();
        try {
            Intent i = new Intent(this, TombiActivity.class);
            i.putExtra(TombiActivity.EXTRA_ARGS, a.toArray(new String[0]));
            startActivity(i);
            achScenesPending = true;
            return true;   // (TombiActivity shows the notice over the run: ach_scenes_make)
        } catch (Throwable t) {
            CrashLog.append(this, "launcher: achievement scenes: " + CrashLog.stack(t));
            return false;
        }
    }

    /** "Tomba! (USA)" in the launcher's language */
    String versionName(Library.Version v) {
        if (v == null) return "?";
        return v.title + " (" + getResources().getStringArray(R.array.lib_regions)[v.region] + ")";
    }

    /** Version of the app, as text. */
    String version() {
        try {
            String v = getPackageManager().getPackageInfo(getPackageName(), 0).versionName;
            return v != null ? "v" + v : "v?";
        }
        catch (Exception e) { return "v?"; }
    }

    // ---- SAF disc picker ----
    void pickDisc() {
        adding = true; addName = null; importStatus = null; result = 0;
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);   // a .cue together with its .bin
        try { startActivityForResult(i, REQ_DISC); }
        catch (ActivityNotFoundException e) { status(getString(R.string.disc_nosaf)); }
    }

    /** Name of a file that the player chose. */
    String displayName(Uri u) {
        Cursor c = getContentResolver().query(u, new String[]{android.provider.OpenableColumns.DISPLAY_NAME}, null, null, null);
        if (c != null) try { if (c.moveToFirst() && c.getString(0) != null) return c.getString(0); } finally { c.close(); }
        String l = u.getLastPathSegment();
        return l != null ? l.replaceAll(".*[/:]", "") : "disc.bin";
    }

    // ---- import state (written by the "tombi-disc" thread, drawn by the view at ~10 Hz while busy) ----
    static final int IDLE = 0, COPYING = 1, CHECKING = 2, EXTRACTING = 3, UNZIPPING = 4;
    /* nativeExtract's content SHA-1 (every ISO9660 file as stored in data/, by LBA) for a raw .bin of the reference PAL disc */
    static final String CONTENT_SHA1 = "33d5f861ed02909236e9887376d80deaadbd234f";
    volatile int phase = IDLE;
    volatile long copied, copyTotal;          // bytes; copyTotal <= 0: size unknown (no OpenableColumns.SIZE)
    volatile boolean cancelImport;
    volatile int result;                       // 0 none, 1 success, -1 failure (after an import)

    static boolean nativeOk;
    static {
        try { System.loadLibrary("tombidisc"); nativeOk = true; } catch (Throwable t) { nativeOk = false; }
    }
    /** "sha1:<hex>" or "err:<reason>" ("err:nomain0"): port2/android/disccheck.c, the same for .bin/.iso/.chd */
    static native String nativeMain0Sha1(String path);
    /** "id:serial=SCUS-94236;boot=SCUS_942.36;sha1=<boot exe sha1>;main0=<MAIN0.EXE sha1>" or "err:<reason>"
     *  ("err:noboot": no game executable): which game the image is (Library.Version) */
    static native String nativeIdentify(String path);
    static native int nativeCheckProgress();
    /** extracts the image into outDir for the port's --data mode (manifest.txt last): "ok:<summary>" or "err:<reason>" */
    static native String nativeExtract(String image, String outDir);
    static native int nativeExtractCount();   // files done << 16 | files total
    static native void nativeCancel();
    /** the disc image of a .7z into outDir (port2/android/un7z.c): "ok\n" + "image FILE\tPATH" / "cnf" / "exe NAME SHA1" /
     *  "cue TRACK" / "nested" lines, or "err:<reason>" ("err:space:NEED:FREE", "err:cancelled") */
    static native String nativeUn7z(String archive, String outDir);
    static native long nativeUnpackBytes(int which);   // 0: bytes written, 1: the image's size
    /** files of the image by path ("SYSTEM/OPTSUB00.BIN"), read straight from it (.bin / .iso / .chd): one byte[] per
     *  path, null where missing; null when the image is not readable (Library.logoFromImage) */
    static native byte[][] nativeReadFiles(String image, String[] paths);
    volatile boolean native7z;                         // UNZIPPING a .7z: the progress comes from un7z.c

    /** Cancels the import of the disc. */
    void requestCancel() { cancelImport = true; if (nativeOk) try { nativeCancel(); } catch (Throwable ignored) { } }

    /** Size of a file that the player chose. */
    long sizeOf(Uri u) {
        try (Cursor c = getContentResolver().query(u, new String[]{android.provider.OpenableColumns.SIZE}, null, null, null)) {
            if (c != null && c.moveToFirst() && !c.isNull(0)) return c.getLong(0);
        } catch (Exception e) { /* unknown */ }
        return -1;
    }

    /** The game's data, extracted on the device (docs/PORT.md "4. Android"): internal files/data with the manifest the
     *  port's --data mode reads; files/data.tmp while extracting (renamed when complete). */
    File dataDir() { Library.Game g = game(); return g != null ? g.data() : new File(getFilesDir(), "data"); }
    /** Checks if the files of the chosen game have been extracted. */
    boolean dataReady() { Library.Game g = game(); return g != null && g.extracted(); }

    /** The picked .bin/.iso/.chd (a .cue alongside is ignored: the data track is the image) is read in place through
     *  its file descriptor when the provider gives a real file, else copied to the cache first; then MAIN0.EXE's SHA-1,
     *  then every file extracted into files/data.tmp (each size-checked, any unreadable sector fails), renamed to
     *  files/data.  Cancel (B / "Cancel") stops and deletes the partial files. */
    void importDisc(List<Uri> uris) {
        cancelImport = false; result = 0; copied = 0; copyTotal = -1;
        adding = true; addName = null;
        phase = CHECKING;
        status(null);
        File tmpDir = new File(getCacheDir(), "import"), tmp = new File(getFilesDir(), "data.tmp");   // (tmp: the game's data.tmp once known)
        deleteTree(tmpDir);
        List<android.os.ParcelFileDescriptor> fds = new ArrayList<>();
        try {
            Uri img = null; String name = null;
            for (Uri u : uris) {
                String nm = displayName(u);
                if (!nm.toLowerCase(Locale.ROOT).endsWith(".cue") && img == null) { img = u; name = nm; }
            }
            if (img == null) { fail(getString(R.string.disc_needbin)); return; }
            addName = name;
            long size = sizeOf(img);
            CrashLog.append(this, "disc import: " + name + " (" + (size >= 0 ? size + " bytes" : "size unknown") + "), " + uris.size() + " file(s) picked");
            // what it is (DiscArchive.kind: its first bytes): an image, a .zip holding one, a .7z / .rar, something else
            byte[] head = new byte[DiscArchive.headBytes()]; int hn = 0;
            try (InputStream hin = getContentResolver().openInputStream(img)) {
                int r0;
                while (hin != null && hn < head.length && (r0 = hin.read(head, hn, head.length - hn)) > 0) hn += r0;
            }
            int kind = DiscArchive.kind(head, hn, name);
            CrashLog.append(this, "disc import: kind " + kind + " (" + hn + " head bytes)");
            if (kind == DiscArchive.RAR) { fail(getString(R.string.disc_archive, name)); return; }
            if (kind == DiscArchive.NOT_IMAGE) { fail(getString(R.string.disc_notimage, name)); return; }
            if (kind == DiscArchive.CUE) { fail(getString(R.string.disc_needbin)); return; }
            long free = getFilesDir().getUsableSpace(), need = (size > 0 ? size : 700L << 20) + (64L << 20);
            if (kind != DiscArchive.ZIP && free < need) { fail(getString(R.string.disc_space, need >> 20, free >> 20)); return; }
            String path = null, shown = name;
            if (kind == DiscArchive.ZIP) {   // the image inside, written to the cache (the ISO reader needs random access)
                phase = UNZIPPING; copyTotal = size; copied = 0;
                view.postInvalidate();
                DiscArchive.Result zr;
                try (InputStream zin = getContentResolver().openInputStream(img)) {
                    if (zin == null) throw new java.io.FileNotFoundException(name);
                    zr = DiscArchive.unzip(zin, tmpDir, 64L << 20, new DiscArchive.Progress() {
                        public void read(long n) { copied = n; }
                        public boolean cancelled() { return cancelImport; }
                    });
                } catch (DiscArchive.SpaceException x) {
                    fail(getString(R.string.disc_space, x.needMb, x.freeMb)); return;
                } catch (java.util.zip.ZipException x) {
                    CrashLog.append(this, "disc import: zip: " + x);
                    fail(getString(R.string.disc_zip_bad, name, String.valueOf(x.getMessage()))); return;
                }
                CrashLog.append(this, "disc import: zip: " + zr.entries + " entries, image " + zr.entry + " (" + zr.imageBytes + " bytes)"
                    + (zr.looseFiles ? ", loose files: boot " + zr.boot + " " + zr.bootSha1 : "") + (zr.cueMissing != null ? ", cue names " + zr.cueMissing : ""));
                if (zr.image == null) { noImage(zr, name); return; }
                path = zr.image.getAbsolutePath();
                shown = name + " › " + zr.entry.substring(zr.entry.lastIndexOf('/') + 1);
            }
            if (path == null) try {
                android.os.ParcelFileDescriptor pfd = getContentResolver().openFileDescriptor(img, "r");
                if (pfd != null) {
                    fds.add(pfd);
                    long st = pfd.getStatSize();
                    CrashLog.append(this, "disc import: provider fd " + pfd.getFd() + ", stat size " + st);
                    if (st > 0 && (size < 0 || st == size)) path = "/proc/self/fd/" + pfd.getFd();
                }
            } catch (Throwable t) { CrashLog.append(this, "disc import: no file descriptor (" + t + "): copying"); }
            if (path == null) {   // a stream only (cloud providers ...): copy to the cache, checked against the size
                if (free < need + (size > 0 ? size : 700L << 20)) { fail(getString(R.string.disc_space, (need + Math.max(size, 0)) >> 20, free >> 20)); return; }
                phase = COPYING; copyTotal = size;
                tmpDir.mkdirs();
                String low = name.toLowerCase(Locale.ROOT);
                File t = new File(tmpDir, kind == DiscArchive.SEVENZ ? "archive.7z" : "image" + (low.endsWith(".chd") ? ".chd" : low.endsWith(".iso") ? ".iso" : ".bin"));
                InputStream in = getContentResolver().openInputStream(img);
                if (in == null) throw new Exception(name);
                FileOutputStream out = new FileOutputStream(t);
                byte[] buf = new byte[1 << 18]; long got = 0; int n;
                try {
                    while ((n = in.read(buf)) >= 0) {
                        if (cancelImport) throw new InterruptedException();
                        if (n == 0) continue;
                        out.write(buf, 0, n); copied += n; got += n;
                    }
                    out.flush(); out.getFD().sync();
                } finally { in.close(); out.close(); }
                CrashLog.append(this, "disc import: copied " + got + " bytes" + (size >= 0 ? " of " + size : ""));
                if (size >= 0 && got != size) { fail(getString(R.string.disc_short, name, got, size)); return; }
                path = t.getAbsolutePath();
            }
            if (!nativeOk) { fail(getString(R.string.disc_add_fail, "libtombidisc.so missing")); return; }
            if (kind == DiscArchive.SEVENZ) {   // the image inside the .7z, written to the cache (un7z.c: the LZMA SDK, streamed)
                phase = UNZIPPING; native7z = true; copied = 0; copyTotal = -1;
                view.postInvalidate();
                File o7 = new File(tmpDir, "7z");
                o7.mkdirs();
                String u;
                try { u = nativeUn7z(path, o7.getAbsolutePath()); } finally { native7z = false; }
                CrashLog.append(this, "disc import: 7z: " + u.replace('\n', ' ').replace('\t', ' '));
                if (u.equals("err:cancelled")) throw new InterruptedException();
                if (u.startsWith("err:space:")) {
                    String[] sp = u.split(":");
                    fail(getString(R.string.disc_space, Long.parseLong(sp[2]) >> 20, Long.parseLong(sp[3]) >> 20)); return;
                }
                if (!u.startsWith("ok")) { fail(getString(R.string.disc_zip_bad, name, u.startsWith("err:") ? u.substring(4) : u)); return; }
                DiscArchive.Result zr = DiscArchive.fromNative(u, o7);
                if (zr.image == null) { noImage(zr, name); return; }
                path = zr.image.getAbsolutePath();
                shown = name + " › " + zr.entry.substring(zr.entry.lastIndexOf('/') + 1);
            }
            phase = CHECKING;
            view.postInvalidate();
            // which game (disccheck.c nativeIdentify): the boot executable SYSTEM.CNF names and its SHA-1
            String r = nativeIdentify(path);
            CrashLog.append(this, "disc import: identify: " + r);
            if (!r.startsWith("id:")) {
                fail(r.equals("err:noboot") ? getString(R.string.disc_nomain0)
                     : r.startsWith("err:sector 16") ? getString(R.string.disc_notimage, name)
                     : getString(R.string.disc_add_fail, r.substring(4)));
                return;
            }
            java.util.Map<String, String> id = new java.util.HashMap<>();
            for (String kv : r.substring(3).split(";")) { int e = kv.indexOf('='); if (e > 0) id.put(kv.substring(0, e), kv.substring(e + 1)); }
            String sha = id.get("sha1"), main0 = id.get("main0"), serial = id.get("serial");
            Library.Version v = Library.bySha1(sha);
            if (serial == null || serial.isEmpty()) serial = v != null && v.palFamily() ? "SCES-01331" : "?";
            if (v != null && "rev0".equals(v.key)) serial += Library.REV0_SUFFIX;    // its own entry and folder (sces01330rev0)
            if (v == null) {
                fail(getString(R.string.disc_unknown, serial, sha == null ? "?" : sha)); return;
            }
            if (!v.supported()) {   // recognised, no port of it yet (Japan): listed in the library, nothing extracted
                Library.Game jg = lib.put(serial, v, shown, "");
                // its card's logo from the image itself, now (a .zip / .7z's temp image is deleted when this returns)
                try {
                    jg.logoFile().delete();
                    deleteTree(Skin.dir(jg));
                    CrashLog.append(this, "disc import: logo from the image: " + (Library.logoFromImage(jg, path) != null)
                        + ", the menu's pictures: " + Skin.makeFromImage(jg, path));
                } catch (Throwable t) { CrashLog.append(this, "disc import: logo: " + t); }
                adding = false;
                phase = IDLE; result = -1;
                status(getString(R.string.lib_unsupported_long, versionName(v)));
                return;
            }
            if (!libPresent(v)) { fail(getString(R.string.lib_nolib_long, versionName(v))); return; }
            if (cancelImport) throw new InterruptedException();
            phase = EXTRACTING;
            view.postInvalidate();
            // its own folder: files/games/<serial>/data (data.tmp while extracting; renamed when complete)
            File gdir = new File(lib.root(), Library.idOf(serial));
            gdir.mkdirs();
            tmp = new File(gdir, "data.tmp");
            deleteTree(tmp);
            String x = nativeExtract(path, tmp.getAbsolutePath());
            CrashLog.append(this, "disc import: extraction: " + x);
            if (x.equals("err:cancelled")) throw new InterruptedException();
            if (!x.startsWith("ok:")) { deleteTree(tmp); fail(getString(R.string.disc_damaged, x.startsWith("err:") ? x.substring(4) : x)); return; }
            File data = new File(gdir, "data");
            deleteTree(data);
            new File(gdir, "logo.png").delete();
            deleteTree(new File(gdir, "skin"));
            if (!tmp.renameTo(data)) { deleteTree(tmp); fail(getString(R.string.disc_add_fail, "rename data.tmp")); return; }
            if (v.pal()) deleteTree(new File(filesDir(), "disc"));   // an image copied by an older version: no longer needed
            Library.Game g = lib.put(serial, v, shown, x.substring(3) + (x.endsWith(CONTENT_SHA1) ? " (= reference PAL disc)" : ""));
            try { Library.logo(g); CrashLog.append(this, "disc import: the menu's pictures: " + Skin.make(g)); } catch (Throwable t) { CrashLog.append(this, "disc import: logo: " + t); }
            adding = false;
            phase = IDLE;
            result = 1;
            status(getString(R.string.disc_added, versionName(v)));
        } catch (InterruptedException e) {
            deleteTree(tmp);
            phase = IDLE; result = -1;
            status(getString(R.string.disc_cancelled));
            CrashLog.append(this, "disc import: cancelled");
        } catch (Throwable e) {
            deleteTree(tmp);
            CrashLog.append(this, "disc import: " + CrashLog.stack(e));
            fail(getString(R.string.disc_add_fail, String.valueOf(e.getMessage())));
        } finally {
            for (android.os.ParcelFileDescriptor f : fds) try { f.close(); } catch (Throwable ignored) { }
            deleteTree(tmpDir);
        }
    }

    /** Ends a failed disc import, shows the error and writes it to the log. */
    void fail(String msg) { phase = IDLE; result = -1; status(msg); CrashLog.append(this, "disc import failed: " + msg); }
    /** an archive without a disc image: why, naming the archive (and the game, for its loose files) */
    void noImage(DiscArchive.Result zr, String name) {
        if (zr.looseFiles) {
            Library.Version lv = zr.bootSha1 != null ? Library.bySha1(zr.bootSha1) : null;
            String what = lv != null ? versionName(lv) : zr.serial != null ? zr.serial : "?";
            fail(getString(R.string.disc_zip_files, name, what));
        } else if (zr.cueMissing != null) fail(getString(R.string.disc_zip_cue, name, zr.cueMissing));
        else fail(getString(zr.archiveInside ? R.string.disc_zip_nested : R.string.disc_zip_noimage, name));
    }

    /** Deletes a folder and all that it holds. */
    static void deleteTree(File f) {
        if (f == null || !f.exists()) return;
        File[] k = f.listFiles();
        if (k != null) for (File c : k) deleteTree(c);
        f.delete();
    }
    /** "Delete data" (Disc screen): the copied disc, the extracted patches, the caches and the markers; the saves only
     *  when asked; the disc selection reset */
    void wipeData(boolean saves) {
        File fd = filesDir();
        lib.removeAll();                                   // every game of the library (files/games)
        deleteTree(new File(getFilesDir(), "data"));
        deleteTree(new File(getFilesDir(), "data.tmp"));
        deleteTree(new File(fd, "disc"));
        deleteTree(new File(fd, "patches"));
        File[] cache = getCacheDir().listFiles();
        if (cache != null) for (File c : cache) deleteTree(c);
        if (getExternalCacheDir() != null) { File[] ec = getExternalCacheDir().listFiles(); if (ec != null) for (File c : ec) deleteTree(c); }
        if (saves) for (Library.Version v : Library.VERSIONS) if (v.saveSub != null) deleteTree(new File(fd, v.saveSub));
        CrashLog.clearMarkers(this);
        prefs.edit().remove("disc").remove("disc_ok").remove("disc_info").remove("disc_name").apply();
        CrashLog.append(this, "launcher: data deleted (saves " + (saves ? "deleted" : "kept") + ")");
        result = 1;
        status(getString(saves ? R.string.disc_wiped_saves : R.string.disc_wiped));
    }

    /** Disc screen: "Remove this game": its extracted data and card (the saves stay, files/saves*) */
    void removeGame() {
        Library.Game g = game();
        if (g == null) return;
        String nm = versionName(g.ver) + " · " + g.serial;
        lib.remove(g.id);
        CrashLog.append(this, "launcher: game removed from the library: " + g.serial);
        result = 1;
        status(getString(R.string.lib_removed, nm));
    }
    /** the library's look (Options > Game > Library style): 0 carousel, 1 list, 2 cover */

    // ---- save import / export (SaveImport.java; the game's single card: files/saves/tombi_mc0.mcd, the USA game's in
    //      files/saves_usa: Library.Version.saveSub, the folder the loader gets as --save-sub) ----
    File cardFile() {
        Library.Version v = ver();
        File d = new File(filesDir(), v != null && v.saveSub != null ? v.saveSub : "saves");
        d.mkdirs();
        return new File(d, "tombi_mc0.mcd");
    }
    /** Asks for a save file to import. */
    void pickSaveImport() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        try { startActivityForResult(i, REQ_SAVE_IMPORT); }
        catch (ActivityNotFoundException e) { Toast.makeText(this, String.valueOf(e.getMessage()), Toast.LENGTH_LONG).show(); }
    }
    /** Asks where to save a copy of the memory card. */
    void pickSaveExport() {
        Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("application/octet-stream");
        i.putExtra(Intent.EXTRA_TITLE, "tombi.mcd");
        try { startActivityForResult(i, REQ_SAVE_EXPORT); }
        catch (ActivityNotFoundException e) { Toast.makeText(this, String.valueOf(e.getMessage()), Toast.LENGTH_LONG).show(); }
    }
    // ---- translation import (a .tpatch; the .tombipatch.json needs tools/tpatch_build.py on a PC first)
    void pickTranslation() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        try { startActivityForResult(i, REQ_TRANSLATION); }
        catch (ActivityNotFoundException e) { Toast.makeText(this, String.valueOf(e.getMessage()), Toast.LENGTH_LONG).show(); }
    }
    /** Imports a translation patch made by the player. */
    void doTranslationImport(Uri u) {
        try {
            InputStream in = getContentResolver().openInputStream(u);
            if (in == null) throw new java.io.IOException("openInputStream");
            byte[] raw;
            try { raw = SaveImport.readAll(in, 32 << 20); } finally { in.close(); }
            if (raw.length < 58 || raw[0] != 'T' || raw[1] != 'P' || raw[2] != 'C' || raw[3] != 'H') {
                saveDialog(getString(R.string.tr_import), getString(raw.length > 0 && raw[0] == '{' ? R.string.tr_json : R.string.tr_bad));
                return;
            }
            File f = translationFile(), tmp = new File(f.getPath() + ".part");
            OutputStream o = new FileOutputStream(tmp);
            try { o.write(raw); } finally { o.close(); }
            if (!tmp.renameTo(f)) throw new java.io.IOException("rename " + tmp);
            int tl = (raw[56] & 255) | (raw[57] & 255) << 8;
            String title = new String(raw, 58, Math.max(0, Math.min(tl, raw.length - 58)), "UTF-8");
            CrashLog.append(this, "launcher: translation imported: " + title);
            saveDialog(getString(R.string.tr_import), getString(R.string.tr_done, title));
            status(getString(R.string.tr_done, title));
        } catch (Exception e) {
            saveDialog(getString(R.string.tr_import), getString(R.string.save_fail, String.valueOf(e.getMessage())));
        }
    }

    /** a dialog in the launcher's style (SelvaDialog): buttons with their actions (null: just close), cancel = the
     *  index B / Back chooses */
    void dialog(String title, String msg, String[] btns, Runnable[] acts, int cancel) {
        dlg.show(title, msg, btns, acts, cancel);
    }
    /** Shows a message with an OK button. */
    void saveDialog(String title, String msg) {
        dialog(title, msg, new String[]{"OK"}, new Runnable[]{null}, 0);
    }
    /** Checks if the launcher is in Spanish. */
    boolean uiSpanish() { return getResources().getConfiguration().locale.getLanguage().equals("es"); }

    /* Import save: a single save whose name is already on the card asks right away (replace it / save it to another
     * slot of the card when it has room and a free slot number / cancel); anything else asks the usual confirmation first */
    void doSaveImport(final Uri u) {
        final byte[] raw;
        try {
            InputStream in = getContentResolver().openInputStream(u);
            if (in == null) throw new java.io.IOException("openInputStream");
            try { raw = SaveImport.readAll(in, 4 << 20); } finally { in.close(); }
        } catch (Exception e) {
            saveDialog(getString(R.string.save_import), getString(R.string.save_fail, String.valueOf(e.getMessage())));
            return;
        }
        SaveImport.Conflict c = null;
        try { c = SaveImport.conflict(raw, cardFile(), uiSpanish()); } catch (Exception ignored) { }
        if (c != null) { askReplace(raw, c); return; }
        dialog(getString(R.string.save_import), getString(R.string.save_import_confirm),
                new String[]{getString(R.string.save_import_go), getString(R.string.cancel)},
                new Runnable[]{new Runnable() { public void run() { runSaveImport(raw, cardFile(), false, false); } }, null}, 1);
    }
    /** Asks what to do when the imported save is already on the memory card. */
    void askReplace(final byte[] raw, final SaveImport.Conflict c) {
        List<String> b = new ArrayList<>();
        List<Runnable> a = new ArrayList<>();
        b.add(getString(R.string.save_replace));
        a.add(new Runnable() { public void run() { runSaveImport(raw, c.dest, true, false); } });
        if (c.newSlot != null) {
            b.add(getString(R.string.save_new_slot));
            a.add(new Runnable() { public void run() { runSaveImport(raw, c.dest, false, true); } });
        }
        b.add(getString(R.string.cancel));
        a.add(null);
        dialog(getString(R.string.save_import), c.question(uiSpanish()), b.toArray(new String[0]), a.toArray(new Runnable[0]), b.size() - 1);
    }
    /** Imports a save to the memory card and shows the result. */
    void runSaveImport(byte[] raw, File dest, boolean overwrite, boolean newSlot) {
        try {
            SaveImport.Result r = SaveImport.importBytes(raw, dest, uiSpanish(), overwrite, newSlot);
            StringBuilder sb = new StringBuilder();
            for (String l : r.lines) sb.append(l).append('\n');
            if (r.warn != null) sb.append('\n').append(r.warn);
            CrashLog.append(this, "launcher: save imported: " + r.lines.get(0));
            saveDialog(getString(R.string.save_import), sb.toString().trim());
        } catch (SaveImport.Conflict c) {
            askReplace(raw, c);
        } catch (Exception e) {
            saveDialog(getString(R.string.save_import), getString(R.string.save_fail, String.valueOf(e.getMessage())));
        }
    }
    /** Writes the memory card to the file that the player chose. */
    void doSaveExport(Uri u) {
        try {
            byte[] c = SaveImport.exportCard(cardFile());
            OutputStream o = getContentResolver().openOutputStream(u);
            if (o == null) throw new java.io.IOException("openOutputStream");
            try { o.write(c); } finally { o.close(); }
            Toast.makeText(this, R.string.save_exported, Toast.LENGTH_LONG).show();
        } catch (Exception e) {
            saveDialog(getString(R.string.save_export), getString(R.string.save_fail, String.valueOf(e.getMessage())));
        }
    }

    /** Gets the file that the player chose and goes on with what was asked. */
    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req == REQ_EXPORT && res == RESULT_OK && data != null && data.getData() != null) { writeExport(data.getData()); return; }
        if (req == REQ_SAVE_IMPORT && res == RESULT_OK && data != null && data.getData() != null) { doSaveImport(data.getData()); return; }
        if (req == REQ_SAVE_EXPORT && res == RESULT_OK && data != null && data.getData() != null) { doSaveExport(data.getData()); return; }
        if (req == REQ_TRANSLATION && res == RESULT_OK && data != null && data.getData() != null) { doTranslationImport(data.getData()); return; }
        if ((req == REQ_WINGS_JP || req == REQ_WINGS_P9 || req == REQ_TOMBA2) && res == RESULT_OK && data != null && data.getData() != null) {
            final Uri wu = data.getData(); final int which = req == REQ_WINGS_JP ? 0 : req == REQ_WINGS_P9 ? 1 : TOMBA2;
            if (which == TOMBA2)   // (readable after a restart too: updateModels)
                try { getContentResolver().takePersistableUriPermission(wu, Intent.FLAG_GRANT_READ_URI_PERMISSION); }
                catch (Exception e) { CrashLog.append(this, "wings: not kept: " + e); }
            new Thread(new Runnable() { public void run() { wingsImport(wu, which); } }, "tombi-wings").start();
            return;
        }
        if (req == REQ_DISC && (res != RESULT_OK || data == null) && phase == IDLE && importStatus == null) {   // picker closed
            adding = false;
            if (addFromLib && view != null) view.setScreen(LauncherView.MAIN);
            if (view != null) view.invalidate();
            return;
        }
        if (req == REQ_DISC && res == RESULT_OK && data != null) {
            final List<Uri> uris = new ArrayList<>();
            if (data.getClipData() != null)
                for (int i = 0; i < data.getClipData().getItemCount(); i++) uris.add(data.getClipData().getItemAt(i).getUri());
            else if (data.getData() != null) uris.add(data.getData());
            if (!uris.isEmpty()) new Thread(new Runnable() { public void run() { importDisc(uris); } }, "tombi-disc").start();
        }
    }

    /** Shows a line of status. */
    void status(String s) { importStatus = s; if (view != null) view.postInvalidate(); }

    /** Sends a key or a button to the open dialog, to the button mapping or to the launcher. */
    @Override
    public boolean onKeyDown(int code, KeyEvent e) {
        if (dlg != null && dlg.showing()) return dlg.key(code, e.getRepeatCount());
        if (view.capture >= 0) return view.captureKey(code, e, true);
        return view.key(code) || super.onKeyDown(code, e);
    }
    /** Same as onKeyDown when the key goes up. */
    @Override
    public boolean onKeyUp(int code, KeyEvent e) {
        if (dlg != null && dlg.showing()) return true;
        if (view.capture >= 0 || view.swallowUp == code) return view.captureKey(code, e, false);
        return super.onKeyUp(code, e);
    }
    /** Handles the sticks and the wheel of the mouse. */
    @Override
    public boolean onGenericMotionEvent(MotionEvent e) {
        if (dlg != null && dlg.showing()) return true;
        if (view.capture >= 0 && view.captureMotion(e)) return true;
        if (e.getActionMasked() == MotionEvent.ACTION_SCROLL && view.wheel(e.getAxisValue(MotionEvent.AXIS_VSCROLL))) return true;
        return super.onGenericMotionEvent(e);
    }

    // ---------------------------------------------------------------------------------------------------------------
    static class Item {
        String label; String value; String sub; RectF r = new RectF(); boolean primary;   // sub: category summary
        Runnable act; Adjust adj;
        int check = -1;   // on/off option: 0/1, drawn as a tick box instead of a value
        int swatch = -1;  // a colour row (custom buttons): its RGB, drawn as a swatch next to the value
        float gap;        // a page row: extra space above it
        String head;      // a page row: the title of the section it starts, drawn in that space
        float v0, v1;     // a "◀ value ▶" row: the x range of its value slot (the arrows at its two ends), set when drawn
        boolean actFirst; // A / tap runs act (open the editor); left / right still adjust
        int game = -1;    // the library: a game card (index in LauncherView.games)
        boolean add, dim; // the library: the "Add game" card; a button that cannot act now (drawn faded)
        String[] opts; int sel; RectF[] optR;   // a segmented row: the choices as chips, the chosen one; their rects (tap)
        int rail = -1;    // the tabs (MAIN): the page this one opens
        String shader;    // the Filters page: the RetroArch preset this row shows (its description is the help line)
        String hint;      // the help line instead of that description
        /** A row or button of a screen, with its text and what it does. */
        Item(String l, Runnable a) { label = l; act = a; }
    }
    interface Adjust { void by(int d); }

    class LauncherView extends View {
        static final int MAIN = 0, DISC = 2, CRASH = 3, LOG = 4, PADMAP = 5, CUSTOM = 7, COLOR = 8;
        /* MAIN: the tabs (drawTabs) and one of their pages (page): PLAY = the library, the selected game and the
         *  essentials; IMAGE / PAD / EXTRAS / DISC / APP = one flat page each (buildPage, drawPage), controls drawn
         *  as switches, segments or "◀ value ▶" rows; never more than one level.  The other screens (Disc, the pad
         *  mapping, the custom buttons, the log) open from a page and B returns to MAIN.
         *  CUSTOM: "Customise buttons" (custom style): preset, symbols, 8 colour rows, live preview; COLOR: one colour
         *  (pcEdit = 2 * position + 0 disc / 1 letter): R G B, H S V, a palette of swatches */
        static final int PG_PLAY = 0, PG_IMAGE = 1, PG_PAD = 2, PG_EXTRAS = 3, PG_DISC = 4, PG_APP = 5, PG_FX = 6;
        /** every text of the launcher is drawn this much larger than the sizes written in the code (text(), tp sizes) */
        static final float TS = 1.15f;
        int pcEdit;
        final RectF[] pcSw = new RectF[PC_PALETTE.length];
        int screen = MAIN, focus = 0, page = PG_PLAY;
        boolean extrasMore;   // the Extras page shows its section "More cut content"
        int fxSub;            // the Filters page: 0 its rows, 1 the pack's folders, 2 the presets of shFolder, 3 the shader's settings, 4 the favourites
        String shFolder;
        int[] lastFocus = new int[9];
        /* Scrolling list (only the pad-mapping list overflows now; the 1280x720 canvas is scaled to fit any screen,
         *  so Options needs none): listScroll/listMax in canvas units. Keys keep the focused row visible
         *  (followFocus); a drag moves the list, with fling from the release velocity; a touch that moved less than
         *  the slop (8dp) is a tap. */
        float listScroll, listMax;
        boolean followFocus = true, dragging;
        int downFocus = -1;                        // the focused item when the touch went down
        float downX, downY, lastY;
        final float slop = 8 * getResources().getDisplayMetrics().density;
        VelocityTracker vt;
        final OverScroller scroller = new OverScroller(getContext());

        /** Checks if the current list is longer than the screen. */
        boolean scrolls() { return (screen == PADMAP || screen == MAIN && page != PG_PLAY) && listMax > 0; }

        /** Scrolls the list with the wheel of the mouse. */
        boolean wheel(float v) {
            if (!scrolls() || v == 0) return false;
            scroller.forceFinished(true);
            followFocus = false;
            listScroll = Math.max(0, Math.min(listMax, listScroll - v * 60));
            invalidate();
            return true;
        }

        /** Moves the list on after the finger lets go. */
        @Override
        public void computeScroll() {
            if (scroller.computeScrollOffset()) {
                listScroll = Math.max(0, Math.min(listMax, scroller.getCurrY() / s));
                postInvalidateOnAnimation();
            }
        }
        List<Library.Game> games = new ArrayList<>();   // the library's cards (build, MAIN)
        boolean mainFocusSet;
        RectF[] drawn = new RectF[0];                   // the items' rectangles of the last frame (spatial navigation)
        final java.util.HashMap<String, android.graphics.Bitmap> logos = new java.util.HashMap<>();
        List<String> logLines = new ArrayList<>();
        List<Item> items = new ArrayList<>();
        final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        final TextPaint tp = new TextPaint(Paint.ANTI_ALIAS_FLAG);
        Typeface title, nunito;
        float s = 1, ox, oy;
        float VH = 720;   // the canvas height in the 1280-wide space: 720, more on a screen taller than 16:9 (MAIN only)
        final RectF tmp = new RectF();

        /** Loads the fonts and pictures of the launcher. */
        LauncherView(Context c) {
            super(c);
            title = Skin.titleFont(c);
            nunito = SelvaDialog.font(c, "fonts/Nunito.ttf", 800);
            if (nunito == null) nunito = Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD);
        }

        boolean confirmWipe, wipeSaves;

        /** Changes to another screen of the launcher. */
        void setScreen(int sc) {
            confirmWipe = false;
            padStatus = null; capture = -1;
            lastFocus[screen] = focus;
            if (phase == IDLE && (sc != DISC || screen != DISC)) { importStatus = null; result = 0; }   // a new visit: no old message
            if (phase == IDLE && sc != DISC) { adding = false; addFromLib = false; }
            if (phase == IDLE && sc == DISC && screen != DISC) { adding = false; addFromLib = false; }
            screen = sc;
            focus = lastFocus[sc];
            listScroll = 0; followFocus = true; scroller.forceFinished(true);
            if (sc == CRASH || sc == LOG) {
                try { logLines = CrashLog.tail(LauncherActivity.this, 40); } catch (Throwable t) { logLines = new ArrayList<>(); }
                focus = 0;
            }
            invalidate();
        }

        /** Text of an option that is on or off. */
        String onoff(boolean b) { return getString(b ? R.string.on : R.string.off); }

        /** the library: focus on a card selects that game */
        void focusMoved() {
            if (screen != MAIN || focus < 0 || focus >= items.size()) return;
            Item it = items.get(focus);
            if (it.game >= 0 && it.game < games.size()) lib.select(games.get(it.game).id);
        }
        /** the library: the item nearest in direction (dx, dy) from the focused one, by the drawn rectangles; -1 none */
        int spatial(int dx, int dy) {
            if (drawn.length != items.size() || focus >= drawn.length) return -1;
            RectF c = drawn[focus];
            int best = -1; float bd = Float.MAX_VALUE;
            for (int i = 0; i < drawn.length; i++) {
                if (i == focus || drawn[i].isEmpty()) continue;
                if (dx != 0 && items.get(i).rail >= 0 != items.get(focus).rail >= 0) continue;   // (sideways: the tabs among themselves)
                RectF r = drawn[i];
                float vx = r.centerX() - c.centerX(), vy = r.centerY() - c.centerY();
                float along = vx * dx + vy * dy, across = Math.abs(vx * dy) + Math.abs(vy * dx);
                // in front, and overlapping the row / column more than off to the side
                boolean overlap = dx != 0 ? r.bottom > c.top && r.top < c.bottom : r.right > c.left && r.left < c.right;
                if (along <= 1) continue;
                float d = along + across * (overlap ? 0.5f : 3f);
                if (d < bd) { bd = d; best = i; }
            }
            return best;
        }
        /** Logo of a game, read from the files taken from its disc. */
        android.graphics.Bitmap logoOf(Library.Game g) {
            if (g == null) return null;
            // (a card without one is asked again once its logo.png exists: the disc added again while the launcher runs)
            if (!logos.containsKey(g.id) || logos.get(g.id) == null && g.logoFile().isFile()) {
                android.graphics.Bitmap b = null;
                try { b = Library.logo(g); } catch (Throwable t) { CrashLog.append(LauncherActivity.this, "launcher: logo " + g.id + ": " + t); }
                logos.put(g.id, b);
            }
            return logos.get(g.id);
        }

        /** the row starts a section of the page, with this title over it */
        void section(Item it, int title) { it.head = getString(title); it.gap = 52; }
        /** A row that turns an option on and off. */
        Item toggle(int label, final String key) { return toggle(label, key, false); }
        /** A row that turns an option on and off, with its default value. */
        Item toggle(int label, final String key, final boolean def) {
            final Item it = new Item(getString(label), null);
            it.check = flag(key, def) ? 1 : 0;
            it.adj = new Adjust() { public void by(int d) { prefs.edit().putBoolean(key, !flag(key, def)).apply(); } };
            return it;
        }

        /** the switch of Tombi! 2's models, all of them (the user, 2026-12-27): turned on without their files (none, or a folder
         *  from before one of them), it asks for the disc at once instead of doing nothing in the game */
        Item models3dItem() {
            final Item it = toggle(R.string.opt_models3d, "models3d", models3d());
            it.hint = getString(R.string.opt_models3d_d);
            final Adjust flip = it.adj;
            it.adj = new Adjust() { public void by(int d) {
                flip.by(d);
                if (models3d() && !wingsReady(TOMBA2) && wingsStatus[TOMBA2] == null) updateModels();
            } };
            return it;
        }

        /** Builds the rows of the current screen from the options. */
        void build() {
            items.clear();
            if (screen == MAIN) {   // the rail, then the page's rows (buildPage)
                int[] pages = palGame() || usaGame() ? new int[]{PG_PLAY, PG_IMAGE, PG_FX, PG_PAD, PG_EXTRAS, PG_DISC, PG_APP} : new int[]{PG_PLAY, PG_IMAGE, PG_FX, PG_PAD, PG_DISC, PG_APP};
                boolean have = false;
                for (int pg : pages) have |= pg == page;
                if (!have) page = PG_PLAY;
                for (final int pg : pages) {
                    Item it = new Item(getString(railName(pg)), new Runnable() { public void run() { openPage(pg); } });
                    it.rail = pg;
                    items.add(it);
                }
                buildPage(page);
            } else if (screen == PADMAP) {
                PadMap pm = new PadMap(prefs.getString("padmap", ""));
                String[] names = getResources().getStringArray(R.array.pad_names);
                for (int t = 0; t < PadMap.NAMES.length; t++) {
                    final int target = t;
                    Item it = new Item(t < names.length ? names[t] : PadMap.NAMES[t], new Runnable() { public void run() { startCapture(target); } });
                    it.value = pm.describe(t, padWords());
                    items.add(it);
                }
                items.add(new Item(getString(R.string.pad_reset), new Runnable() { public void run() {
                    prefs.edit().remove("padmap").apply(); padStatus = getString(R.string.pad_reset_done); } }));
                items.add(new Item(getString(R.string.back), new Runnable() { public void run() { setScreen(MAIN); } }));
            } else if (screen == CUSTOM) {
                buildCustom();
            } else if (screen == COLOR) {
                buildColor();
            } else if (screen == CRASH || screen == LOG) {
                items.add(new Item(getString(R.string.log_copy), new Runnable() { public void run() { copyReport(); } }));
                items.add(new Item(getString(R.string.log_share), new Runnable() { public void run() { shareReport(); } }));
                items.add(new Item(getString(R.string.log_export), new Runnable() { public void run() { exportReport(); } }));
                items.add(new Item(getString(screen == CRASH ? R.string.log_close : R.string.back), new Runnable() { public void run() { closeLog(); } }));
            } else if (phase != IDLE) {   // importing: the only action is Cancel (also B)
                items.add(new Item(getString(R.string.cancel), new Runnable() { public void run() { requestCancel(); } }));
            } else if (confirmWipe) {   // in-page confirmation of "Delete data"
                items.add(new Item(getString(R.string.disc_wipe_yes), new Runnable() { public void run() { wipeData(wipeSaves); confirmWipe = false; } }));
                final Item sv = new Item(getString(R.string.disc_wipe_saves), null);
                sv.value = onoff(wipeSaves);
                sv.adj = new Adjust() { public void by(int d) { wipeSaves = !wipeSaves; } };
                items.add(sv);
                items.add(new Item(getString(R.string.cancel), new Runnable() { public void run() { confirmWipe = false; focus = 0; } }));
            } else if (adding) {   // the add flow: pick (again) or back
                items.add(new Item(getString(R.string.disc_pick), new Runnable() { public void run() { pickDisc(); } }));
                items.add(new Item(getString(R.string.back), new Runnable() { public void run() { setScreen(MAIN); } }));
            } else {
                items.add(new Item(getString(R.string.disc_pick), new Runnable() { public void run() { pickDisc(); } }));
                if (game() != null) items.add(new Item(getString(R.string.lib_remove), new Runnable() { public void run() { removeGame(); } }));
                items.add(new Item(getString(R.string.disc_wipe), new Runnable() { public void run() { confirmWipe = true; wipeSaves = false; focus = 0; } }));
                items.add(new Item(getString(R.string.back), new Runnable() { public void run() { setScreen(MAIN); } }));
            }
            if (focus >= items.size()) focus = 0;
        }

        /** Builds the screen of the custom button icons. */
        void buildCustom() {
            final String[] presets = getResources().getStringArray(R.array.pc_presets);
            Item pr = new Item(getString(R.string.pc_preset), null);
            pr.value = presets[pcPreset()];
            pr.adj = new Adjust() { public void by(int d) { pcApplyPreset((pcPreset() + d + presets.length) % presets.length); } };
            items.add(pr);
            final String[] syms = getResources().getStringArray(R.array.pc_syms);
            Item sy = new Item(getString(R.string.pc_sym), null);
            sy.value = syms[pcSym()];
            sy.adj = new Adjust() { public void by(int d) { pcSetSym((pcSym() + d + syms.length) % syms.length); } };
            items.add(sy);
            String[] pos = getResources().getStringArray(R.array.pc_pos);
            for (int i = 0; i < 8; i++) {
                final int idx = i;
                Item c = new Item(pos[i / 2] + " · " + getString(i % 2 == 0 ? R.string.pc_disc : R.string.pc_letter),
                        new Runnable() { public void run() { pcEdit = idx; setScreen(COLOR); focus = 0; } });
                c.swatch = pcCol(i);
                c.value = String.format(java.util.Locale.ROOT, "#%06X", c.swatch);
                c.actFirst = true;
                c.adj = new Adjust() { public void by(int d) {   // steps through the palette from the nearest swatch
                    int cur = pcCol(idx), best = 0; long bd = Long.MAX_VALUE;
                    for (int k = 0; k < PC_PALETTE.length; k++) {
                        int q = PC_PALETTE[k]; long dd = 0;
                        for (int s = 0; s < 24; s += 8) { long e = (cur >> s & 255) - (q >> s & 255); dd += e * e; }
                        if (dd < bd) { bd = dd; best = k; }
                    }
                    int n = bd == 0 ? (best + d + PC_PALETTE.length) % PC_PALETTE.length : best;
                    pcSet(idx, PC_PALETTE[n]); } };
                items.add(c);
            }
            items.add(new Item(getString(R.string.back), new Runnable() { public void run() { setScreen(MAIN); } }));
        }

        /** Builds the screen that edits the colour of one button icon. */
        void buildColor() {
            final int idx = pcEdit;
            final int c = pcCol(idx);
            String[] names = getResources().getStringArray(R.array.pc_channels);   // R G B H S V
            for (int ch = 0; ch < 6; ch++) {
                final int k = ch;
                Item it = new Item(names[ch], null);
                if (ch < 3) it.value = String.valueOf(c >> (16 - 8 * ch) & 255);
                else { float[] h = new float[3]; Color.colorToHSV(0xFF000000 | c, h);
                    it.value = ch == 3 ? Math.round(h[0]) + "°" : Math.round(h[ch - 3] * 100) + " %"; }
                it.adj = new Adjust() { public void by(int d) {
                    int v = pcCol(idx);
                    if (k < 3) { int sh = 16 - 8 * k, x = Math.max(0, Math.min(255, (v >> sh & 255) + d * 8)); v = (v & ~(255 << sh)) | x << sh; }
                    else v = pcHsv(v, k == 3 ? d * 10 : 0, k == 4 ? d * 5 : 0, k == 5 ? d * 5 : 0);
                    pcSet(idx, v); } };
                items.add(it);
            }
            Item pal = new Item(getString(R.string.pc_palette), null);
            pal.swatch = c;
            pal.value = String.format(java.util.Locale.ROOT, "#%06X", c);
            pal.adj = new Adjust() { public void by(int d) {
                int cur = pcCol(idx), n = 0;
                for (int k = 0; k < PC_PALETTE.length; k++) if (PC_PALETTE[k] == cur) n = (k + d + PC_PALETTE.length) % PC_PALETTE.length;
                pcSet(idx, PC_PALETTE[n]); } };
            items.add(pal);
            items.add(new Item(getString(R.string.pc_done), new Runnable() { public void run() { setScreen(CUSTOM); } }));
        }

        /* leaving the crash card clears the markers (the log stays: Options > View last log) */
        void closeLog() {
            if (screen == CRASH) { CrashLog.clearMarkers(LauncherActivity.this); setScreen(MAIN); }
            else setScreen(MAIN);
        }

        /** a row of the Options list: opens page c (focus on its first row) */
        // ---- the options, as groups of rows (one method per group) in six categories by topic ----
        int railName(int pg) {
            switch (pg) {
                case PG_PLAY: return R.string.rail_play; case PG_IMAGE: return R.string.rail_image; case PG_PAD: return R.string.rail_pad;
                case PG_EXTRAS: return R.string.rail_extras; case PG_FX: return R.string.rail_fx; case PG_DISC: return R.string.rail_disc; default: return R.string.rail_app;
            }
        }
        /** Title of a page of options. */
        int pageTitle(int pg) {
            switch (pg) {
                case PG_IMAGE: return R.string.cat_image; case PG_PAD: return R.string.cat_pad; case PG_EXTRAS: return extrasMore ? R.string.cut_more_title : R.string.page_extras;
                case PG_FX: return R.string.cat_fx; case PG_DISC: return R.string.cat_disc; default: return R.string.cat_launchdbg;
            }
        }
        /** How many buttons the side bar has. */
        int railCount() { int n = 0; for (Item it : items) if (it.rail >= 0) n++; return n; }
        /** the tabs: open a page, the focus on its first row */
        void openPage(int pg) {
            if (pg != PG_EXTRAS) extrasMore = false;
            if (pg != PG_FX) fxSub = 0;
            page = pg; confirmWipe = false;
            listScroll = 0; followFocus = true; scroller.forceFinished(true);
            build();
            focus = Math.min(railCount(), items.size() - 1);
            invalidate();
        }
        /** A row that shows all its choices side by side. */
        Item seg(int label, String[] opts, int sel, Adjust adj) {
            Item it = new Item(getString(label), null);
            it.opts = opts; it.sel = sel; it.adj = adj;
            return it;
        }
        /** Goes round the choices of an option that is an index. */
        Adjust cycle(final String key, final int n) {
            return new Adjust() { public void by(int d) { prefs.edit().putInt(key, (pick(key, n) + d + n) % n).apply(); } };
        }
        /** A row that shows its value between two arrows. */
        Item valueRow(int label, String value, Adjust adj) {
            Item it = new Item(getString(label), null);
            it.value = value; it.adj = adj;
            return it;
        }
        /** the Filters page's RetroArch rows: the download, or the preset (none + the curated picks; left / right),
         *  "All shaders" and the chosen preset's settings */
        void fxShaderRows() {
            // the switch first, a row of its own (the user, 2026-12-22): off hides every other shader row and keeps
            // the chosen preset
            final String sel = shaderSel();
            final String kept = prefs.getString("shader", "");
            final boolean on = shaderOn() && !(shaders().ready() ? sel : kept).isEmpty();
            final String cur = sel.isEmpty() ? "cur:" + Shaders.CURATED.get(0).id : sel;
            Item sw = new Item(getString(R.string.sh_on), null);
            sw.check = on ? 1 : 0;
            sw.adj = new Adjust() { public void by(int d) {
                if (on) prefs.edit().putBoolean("shader_on", false).apply();
                else if (!shaders().ready() && !kept.isEmpty()) prefs.edit().putBoolean("shader_on", true).apply();
                else shaderSet(cur); } };
            sw.gap = 22; sw.shader = on ? cur : "";
            items.add(sw);
            if (!on) return;
            if (!shaders().ready()) {
                Item d = new Item(getString(R.string.sh_dl), new Runnable() { public void run() { downloadShaders(false); } });
                d.sub = shBusy != null ? shBusy : shErr != null ? shErr : getString(R.string.sh_dl_size);
                d.shader = "";
                items.add(d);
                return;
            }
            final List<String> cyc = new ArrayList<>();
            final List<String> favs = shaderFavs();
            cyc.addAll(favs);
            for (Shaders.Pick c : shaders().picks()) if (!cyc.contains("cur:" + c.id)) cyc.add("cur:" + c.id);
            if (!cyc.contains(cur)) cyc.add(cur);   // (a preset from "All shaders": in the cycle until another is chosen)
            Item r = valueRow(R.string.sh_row, shaderName(cur), new Adjust() { public void by(int d) {
                int i = (cyc.indexOf(cur) + d + cyc.size()) % cyc.size();
                shaderSet(cyc.get(i)); } });
            r.shader = cur;
            items.add(r);
            if (shPrevOn() && palGame() && !shPrevSource()) {   // the still the previews are drawn on, made once
                Item mk = new Item(getString(R.string.sh_prev_make), new Runnable() { public void run() { makePreviewSource(); } });
                mk.sub = getString(R.string.sh_prev_make_sub);
                items.add(mk);
            }
            {   // the chosen one into / out of the favourites
                final boolean in = favs.contains(cur);
                Item fv = new Item((in ? "\u2605  " : "\u2606  ") + getString(in ? R.string.sh_fav_del : R.string.sh_fav_add),
                    new Runnable() { public void run() { shaderFavToggle(cur); build(); focusLabel(
                        (favs.contains(cur) ? "\u2606  " : "\u2605  ") + getString(favs.contains(cur) ? R.string.sh_fav_add : R.string.sh_fav_del)); } });
                fv.shader = cur;
                items.add(fv);
            }
            if (!favs.isEmpty()) {
                Item fl = new Item(getString(R.string.sh_fav), new Runnable() { public void run() { fxOpen(4, null); } });
                fl.sub = String.valueOf(favs.size());
                items.add(fl);
            }
            Item all = new Item(getString(R.string.sh_all), new Runnable() { public void run() { fxOpen(1, null); } });
            all.sub = String.valueOf(shaders().total());   // (how many presets the pack has)
            items.add(all);
            if (!shaders().hariReady()) {   // Hari's 1080p presets (the user, 2026-12-25): a small download of its own
                Item h = new Item(getString(R.string.sh_hari), new Runnable() { public void run() { downloadShaders(true); } });
                h.sub = shBusy != null ? shBusy : shErr != null ? shErr : getString(R.string.sh_hari_size);
                h.shader = cur; h.hint = getString(R.string.sh_d_hari);
                items.add(h);
            }
            {
                int n = shaders().params(cur).size();
                if (n > 0) {
                    Item s = new Item(getString(R.string.sh_params), new Runnable() { public void run() { fxOpen(3, null); } });
                    s.sub = String.valueOf(n);
                    items.add(s);
                }
            }
            if (shPrevOn() && palGame() && shPrevSource()) {   // the still made again (the user, 2026-12-18)
                Item rg = new Item(getString(R.string.sh_prev_redo), new Runnable() { public void run() { makePreviewSource(); } });
                rg.sub = getString(R.string.sh_prev_make_sub);
                items.add(rg);
            }
        }
        /** Opens a page of the filters and shaders. */
        void fxOpen(int sub, String folder) {
            fxSub = sub; if (folder != null) shFolder = folder;
            listScroll = 0; followFocus = true; scroller.forceFinished(true);
            build();
            focus = Math.min(railCount(), items.size() - 1);
            invalidate();
        }
        /** B / Back in a section of the Filters page: a folder's presets go back to the folders, the rest to the page */
        void fxBack() {
            if (fxSub == 2) { String f = shFolder; fxOpen(1, null); focusLabel(f); }
            else { int was = fxSub; fxOpen(0, null); focusLabel(getString(was == 3 ? R.string.sh_params : was == 4 ? R.string.sh_fav : R.string.sh_all)); }
        }
        /** Puts the focus on the row with that text. */
        void focusLabel(String label) {
            for (int i = 0; i < items.size(); i++) if (items.get(i).rail < 0 && label != null && label.equals(items.get(i).label)) { focus = i; break; }
            invalidate();
        }
        /** Builds the inner pages of the shaders: folders, presets, favourites and parameters. */
        void fxSubPage() {
            final String cur = shaderSel().isEmpty() ? "cur:" + Shaders.CURATED.get(0).id : shaderSel();
            if (fxSub == 1) {   // the pack's folders, each with its number of presets
                for (final String f : shaders().folders()) {
                    Item it = new Item(f, new Runnable() { public void run() { fxOpen(2, f); } });
                    int n = shaders().presets(f).size();
                    it.sub = cur.startsWith(f + "/") ? "\u25cf  " + n : String.valueOf(n);
                    items.add(it);
                }
            } else if (fxSub == 2) {   // the presets of one folder: A chooses one and goes back to the page
                for (final String p : shaders().presets(shFolder)) {
                    String name = p.substring(shFolder.length() + 1);
                    Item it = new Item(Shaders.isPreset(name) ? name.substring(0, name.lastIndexOf('.')) : name, new Runnable() { public void run() {
                        shaderSet(p); fxOpen(0, null); focusLabel(getString(R.string.sh_row)); } });
                    it.sub = p.equals(cur) ? "\u25cf" : "";   // (the chosen one marked; a sub keeps the names left-aligned)
                    it.shader = p;
                    items.add(it);
                }
            } else if (fxSub == 4) {   // the favourites: A chooses one and goes back to the page
                for (final String p : shaderFavs()) {
                    Item it = new Item(shaderName(p), new Runnable() { public void run() {
                        shaderSet(p); fxOpen(0, null); focusLabel(getString(R.string.sh_row)); } });
                    it.sub = p.equals(cur) ? "\u25cf" : "";
                    it.shader = p;
                    items.add(it);
                }
            } else if (fxSub == 3 && !cur.isEmpty()) {   // the preset's parameters: left / right by its step
                final java.util.Map<String, Double> user = shaderUser(cur);
                for (final Shaders.Param q : shaders().params(cur)) {
                    double v = user.containsKey(q.name) ? user.get(q.name) : q.dflt;
                    Item it = new Item(q.label.isEmpty() ? q.name : q.label, null);
                    it.value = Shaders.num(v);
                    it.adj = new Adjust() { public void by(int d) {
                        java.util.Map<String, Double> u = shaderUser(cur);
                        double x = u.containsKey(q.name) ? u.get(q.name) : q.dflt;
                        x = Math.max(q.min, Math.min(q.max, Math.round((x + d * q.step) * 1e6) / 1e6));
                        if (Math.abs(x - q.dflt) < q.step / 1000) u.remove(q.name); else u.put(q.name, x);
                        prefs.edit().putString("shp:" + cur, Shaders.formatUser(u)).apply(); } };
                    items.add(it);
                }
                items.add(new Item(getString(R.string.sh_reset), new Runnable() { public void run() {
                    prefs.edit().remove("shp:" + cur).apply(); build(); invalidate(); } }));
            }
            items.add(new Item(getString(R.string.back), new Runnable() { public void run() { fxBack(); } }));
        }
        /** the rows of one page (the PAL-only ones left out for another version: docs/USA.md "Native port") */
        void buildPage(int pg) {
            boolean pal = palGame();
            if (pg == PG_PLAY) {   // the game cards, "Add game", Play, then the essentials (drawPlay)
                games = lib.games();
                for (int i = 0; i < games.size(); i++) {
                    final Library.Game g = games.get(i);
                    Item it = new Item(versionName(g.ver), new Runnable() { public void run() { lib.select(g.id); play(); } });
                    it.game = i;
                    items.add(it);
                }
                Item ad = new Item(getString(R.string.lib_add), new Runnable() { public void run() { setScreen(DISC); addFromLib = true; pickDisc(); } });
                ad.add = true;
                items.add(ad);
                Item a = new Item(getString(R.string.play), new Runnable() { public void run() { play(); } });
                a.primary = true; a.dim = !ready(); items.add(a);
                if (!mainFocusSet) { mainFocusSet = true; focus = items.size() - 1; }   // first time: on Play
                if (updateVer != null) items.add(new Item(updateBusy != null ? updateBusy : getString(R.string.upd_new, updateVer), new Runnable() { public void run() { openUpdate(); } }));
                if (pal) {
                    items.add(valueRow(R.string.opt_lang, langName(langIdx()), new Adjust() { public void by(int d) {
                        prefs.edit().putInt("lang", (langIdx() + d + LANG_N.length) % LANG_N.length).apply(); } }));
                    Item tpi = new Item(getString(R.string.opt_textpatch), null);
                    tpi.check = textPatchOn() ? 1 : 0;
                    tpi.adj = new Adjust() { public void by(int d) { prefs.edit().putBoolean("textpatch", !textPatchOn()).apply(); } };
                    items.add(tpi);
                } else if (usaGame()) {   // English, or a language in testing
                    items.add(valueRow(R.string.opt_lang, usaLangName(usaLangIdx()), new Adjust() { public void by(int d) {
                        int n = TEST_PATCH.length + 1;
                        prefs.edit().putInt("lang_usa", (usaLangIdx() + d + n) % n).apply(); } }));
                }
                items.add(aspectSeg());
                items.add(toggle(R.string.opt_skipintro, "skipintro"));
                items.add(toggle(R.string.opt_subtitles, "subtitles"));
                if (pal || usaGame()) {   // achievements (runtime/achievements.c): on by default; not JP (no addresses)
                    Item ach = new Item(getString(R.string.opt_achievements), null);
                    ach.check = flag("achievements", true) ? 1 : 0;
                    ach.adj = new Adjust() { public void by(int d) {
                        boolean on = !flag("achievements", true);
                        prefs.edit().putBoolean("achievements", on).apply();
                        if (on) remakeAchScenes();   // (switched on: the pictures made again now, with the notice)
                    } };
                    items.add(ach);
                }
            } else if (pg == PG_IMAGE) {
                items.add(aspectSeg());
                if (!"4:3".equals(ASPECTS[aspectIdx()])) {
                    Item sq = toggle(R.string.opt_squarepx, "squarepx");
                    sq.hint = getString(R.string.opt_squarepx_d);
                    items.add(sq);
                }
                Item zm = valueRow(R.string.opt_zoom, zoomName(pick("zoom", ZOOM.length)), cycle("zoom", ZOOM.length));
                zm.hint = getString(R.string.opt_zoom_d);   // (the few rooms that keep bars: shims/gpu.c zoom_flat)
                items.add(zm);
                items.add(seg(R.string.opt_renderer, new String[]{getString(R.string.renderer_soft), getString(R.string.renderer_gl_short)}, flag("gl", false) ? 1 : 0,
                    new Adjust() { public void by(int d) { prefs.edit().putBoolean("gl", !flag("gl", false)).apply(); } }));
                if (flag("gl", false)) {   // (OpenGL only)
                    items.add(valueRow(R.string.opt_ires, iresName(pick("ires", IRES.length)), cycle("ires", IRES.length)));
                }
                if (pal) items.add(toggle(R.string.opt_hz60, "hz60"));   // (USA: 60 Hz is its own speed)
                items.add(valueRow(R.string.opt_fps, fpsName(fpsIdx()), new Adjust() { public void by(int d) {
                    prefs.edit().putInt("fps", (fpsIdx() + d + FPS.length) % FPS.length).apply(); } }));
                items.add(toggle(R.string.opt_showfps, "showfps"));
                items.add(toggle(R.string.opt_fastload, "fastload"));   // --fast-load (shims/psyq.c), off by default
                if (pal || usaGame()) {   // (the panel: PAL and USA, runtime/panel_addrs.h; docs/USA.md "Second-screen panel")
                    Item ss = new Item(getString(R.string.opt_secondscreen), null);
                    ss.check = secondScreenOn() ? 1 : 0;
                    ss.adj = new Adjust() { public void by(int d) { prefs.edit().putBoolean("secondscreen", !secondScreenOn()).apply(); } };
                    items.add(ss);
                    Item hb = new Item(getString(R.string.opt_hudbottom), null);
                    hb.check = hudBottomOn() ? 1 : 0;
                    hb.adj = new Adjust() { public void by(int d) { prefs.edit().putBoolean("hudbottom", !hudBottomOn()).apply(); } };
                    items.add(hb);
                }
            } else if (pg == PG_PAD) {
                items.add(toggle(R.string.opt_dualshock, "dualshock"));   // --dualshock (shims/pad.c)
                items.add(valueRow(R.string.opt_rumble, rumbleName(rumbleIdx()), new Adjust() { public void by(int d) {   // --rumble (runtime/sdl.c)
                    int n = (rumbleIdx() + d + RUMBLE.length) % RUMBLE.length;
                    prefs.edit().putInt("rumble", n).apply(); rumbleTest(); } }));
                if (pal || usaGame()) {   // (the button icons: PAL and USA, shims/prompts.c)
                    items.add(valueRow(R.string.opt_prompts, getResources().getStringArray(R.array.prompt_names)[promptIdx()], new Adjust() { public void by(int d) {
                        prefs.edit().putInt("prompts", (promptIdx() + d + PROMPTS.length) % PROMPTS.length).apply(); } }));
                    items.add(new Item(getString(R.string.pc_open), new Runnable() { public void run() { setScreen(CUSTOM); } }));
                }
                items.add(new Item(getString(R.string.opt_padmap), new Runnable() { public void run() { setScreen(PADMAP); } }));
                items.add(valueRow(R.string.opt_touch, getResources().getStringArray(R.array.touch_names)[touchIdx()], new Adjust() { public void by(int d) {   // TouchPad
                    prefs.edit().putInt("touch", (touchIdx() + d + TOUCH.length) % TOUCH.length).apply(); } }));
                if (touchIdx() != 2) items.add(valueRow(R.string.opt_touch_alpha, TOUCH_ALPHA[touchAlphaIdx()] + " %", new Adjust() { public void by(int d) {
                    prefs.edit().putInt("touch_alpha", (touchAlphaIdx() + d + TOUCH_ALPHA.length) % TOUCH_ALPHA.length).apply(); } }));
                if (touchIdx() != 2) items.add(valueRow(R.string.opt_touch_size, TOUCH_SIZE[touchSizeIdx()] + " %", new Adjust() { public void by(int d) {
                    prefs.edit().putInt("touch_size", (touchSizeIdx() + d + TOUCH_SIZE.length) % TOUCH_SIZE.length).apply(); } }));
                if (touchIdx() != 2) items.add(new Item(getString(R.string.opt_touch_edit), new Runnable() { public void run() {   // TouchEditActivity
                    try { startActivity(new Intent(LauncherActivity.this, TouchEditActivity.class)); }
                    catch (Throwable t) { CrashLog.append(LauncherActivity.this, "launcher: touch editor: " + t); } } }));
            } else if (pg == PG_FX) {   // the picture filters' own page (the user, 2026-12-16); OpenGL only
                if (!flag("gl", false))   // (the filters need OpenGL: the switch here too, then the filters show)
                    items.add(seg(R.string.opt_renderer, new String[]{getString(R.string.renderer_soft), getString(R.string.renderer_gl_short)}, 0,
                        new Adjust() { public void by(int d) { prefs.edit().putBoolean("gl", !flag("gl", false)).apply(); } }));
                else if (fxSub > 0) fxSubPage();
                else {
                    items.add(valueRow(R.string.opt_crt, crtName(pick("crt", CRT.length)), cycle("crt", CRT.length)));
                    items.add(valueRow(R.string.opt_aa, aaName(pick("aa", AA.length)), cycle("aa", AA.length)));
                    items.add(valueRow(R.string.opt_tf, tfName(pick("tf", TF.length)), cycle("tf", TF.length)));
                    fxShaderRows();
                }
            } else if (pg == PG_EXTRAS) {   // (PAL and USA: the rail hides it otherwise)
                cutItems();
                // (pal, above. USA: the items but the event titles, no glide, no translation file)
                if (extrasMore) {   // the section "More cut content": the smaller items, and Back
                    for (int k : CUT_MORE) if (pal || !CUT_PAL_ONLY.equals(CUT_ITEMS[k])) items.add(toggle(CUT_LABELS[k], "cut_" + CUT_ITEMS[k]));
                    items.add(new Item(getString(R.string.back), new Runnable() { public void run() { extrasMore = false; openPage(PG_EXTRAS); } }));
                    return;
                }
                // the port's new look, a section of its own (the user, 2026-12-26): the title logo and Tombi! 2's 3D models
                Item rl = toggle(R.string.opt_rewilded, "rewilded");   // --rewilded-logo (runtime/rewilded.c), off by default
                rl.hint = getString(R.string.opt_rewilded_d);
                section(rl, R.string.ex_look);
                items.add(rl);
                items.add(models3dItem());   // --tomba3d, --pigs3d and --birds3d (runtime/tomba3d.c, pigs3d.c, birds3d.c), off by default
                Item t2 = new Item(getString(R.string.tomba3d_disc), new Runnable() { public void run() {
                    if (wingsStatus[TOMBA2] == null) pickWings(TOMBA2); } });
                t2.sub = wingsValue(TOMBA2);
                items.add(t2);
                if (tomba2Ready(null)) items.add(new Item(getString(R.string.models3d_update), new Runnable() { public void run() { updateModels(); } }));
                int cut0 = items.size();
                for (int k = 0; k < CUT_ITEMS.length; k++) {
                    boolean more = false;
                    for (int m : CUT_MORE) more |= m == k;
                    if (!more) items.add(toggle(CUT_LABELS[k], "cut_" + CUT_ITEMS[k]));
                }
                if (pal) items.add(toggle(R.string.opt_wings, "wings"));
                for (int w = 0; pal && w < 2; w++) {
                    final int which = w;
                    Item wi = new Item(getString(w == 0 ? R.string.wings_jp : R.string.wings_p9), new Runnable() { public void run() {
                        if (wingsStatus[which] == null) pickWings(which); } });
                    wi.sub = wingsValue(w);   // (an action row with its status on the right)
                    items.add(wi);
                }
                {   // the section of the smaller cut-content items, after the switches
                    int on = 0, n = 0;
                    for (int k : CUT_MORE) if (pal || !CUT_PAL_ONLY.equals(CUT_ITEMS[k])) { n++; if (flag("cut_" + CUT_ITEMS[k], false)) on++; }
                    Item mi = new Item(getString(R.string.cut_more), new Runnable() { public void run() { extrasMore = true; openPage(PG_EXTRAS); } });
                    mi.sub = on + " / " + n;   // (how many of them are on)
                    items.add(mi);
                }
                section(items.get(cut0), R.string.ex_cut);
                int cheat0 = items.size();
                items.add(toggle(R.string.opt_inflives, "inflives"));   // (named fields: every version, cheatArgs)
                items.add(toggle(R.string.opt_infhealth, "infhealth"));
                items.add(toggle(R.string.opt_nosaveheal, "nosaveheal"));
                section(items.get(cheat0), R.string.ex_cheats);
                if (!pal) return;   // (the translation file is a PAL text patch)
                Item ti = new Item(getString(R.string.tr_import), new Runnable() { public void run() { pickTranslation(); } });
                ti.gap = 18;   // (another matter than the switches above: a little apart, at the end)
                items.add(ti);
                if (translationFile().isFile())
                    items.add(new Item(getString(R.string.tr_remove), new Runnable() { public void run() {
                        translationFile().delete(); status(getString(R.string.tr_removed)); setScreen(screen); } }));
            } else if (pg == PG_DISC) {
                items.add(new Item(getString(R.string.save_import), new Runnable() { public void run() { pickSaveImport(); } }));
                items.add(new Item(getString(R.string.save_export), new Runnable() { public void run() { pickSaveExport(); } }));
                items.add(new Item(getString(R.string.opt_disc), new Runnable() { public void run() { setScreen(DISC); } }));
                if (game() != null) items.add(new Item(getString(R.string.lib_remove), new Runnable() { public void run() { removeGame(); } }));
                items.add(new Item(getString(R.string.disc_wipe), new Runnable() { public void run() {
                    setScreen(DISC); confirmWipe = true; wipeSaves = false; focus = 0; } }));
            } else {   // PG_APP: the launcher's own language (applyUiLang), the debug menu, the log, quit
                items.add(valueRow(R.string.opt_uilang, uiLangName(uiLangIdx()), new Adjust() { public void by(int d) {
                    prefs.edit().putInt("uilang", (uiLangIdx() + d + UI_LANGS.length) % UI_LANGS.length).apply();
                    applyUiLang(); } }));
                items.add(toggle(R.string.opt_debug, "debugmenu"));
                items.add(toggle(R.string.opt_showcoll, "showcoll"));
                Item cu = new Item(getString(R.string.opt_checkupd), null);
                cu.check = prefs.getBoolean("checkupdates", true) ? 1 : 0;
                cu.adj = new Adjust() { public void by(int d) { prefs.edit().putBoolean("checkupdates", !prefs.getBoolean("checkupdates", true)).apply(); } };
                items.add(cu);
                Item cn = new Item(getString(R.string.upd_check), new Runnable() { public void run() {
                    if (updateVer != null) openUpdate(); else checkUpdate(true); } });
                cn.sub = updNote != null ? updNote : version();
                items.add(cn);
                items.add(new Item(getString(R.string.opt_viewlog), new Runnable() { public void run() { setScreen(LOG); } }));
                items.add(new Item(getString(R.string.quit), new Runnable() { public void run() { finish(); } }));
            }
        }
        /** The row that chooses the aspect ratio. */
        Item aspectSeg() {
            String[] names = new String[ASPECTS.length];
            for (int i = 0; i < names.length; i++) names[i] = aspectName(i);
            return seg(R.string.opt_aspect, names, aspectIdx(), new Adjust() { public void by(int d) {
                prefs.edit().putInt("aspect", (aspectIdx() + d + ASPECTS.length) % ASPECTS.length).apply(); } });
        }

        /** Name of an aspect ratio. */
        String aspectName(int i) { return i == 0 ? getString(R.string.aspect_auto) : ASPECTS[i]; }

        // ---- input ----
        boolean key(int code) {
            build();
            int n = items.size();
            if (screen == MAIN && (code == KeyEvent.KEYCODE_DPAD_UP || code == KeyEvent.KEYCODE_DPAD_DOWN
                    || code == KeyEvent.KEYCODE_DPAD_LEFT || code == KeyEvent.KEYCODE_DPAD_RIGHT)) {
                int dx = code == KeyEvent.KEYCODE_DPAD_LEFT ? -1 : code == KeyEvent.KEYCODE_DPAD_RIGHT ? 1 : 0;
                int dy = code == KeyEvent.KEYCODE_DPAD_UP ? -1 : code == KeyEvent.KEYCODE_DPAD_DOWN ? 1 : 0;
                Item cur = focus < n ? items.get(focus) : null;
                if (dx != 0 && cur != null && cur.adj != null) {   // a value / segment / switch row: left / right change it
                    if (cur.check >= 0) { if (dx > 0 && cur.check == 0 || dx < 0 && cur.check == 1) cur.adj.by(dx); }
                    else if (cur.opts != null) { if (cur.sel + dx >= 0 && cur.sel + dx < cur.opts.length) cur.adj.by(dx); }
                    else cur.adj.by(dx);
                    invalidate();
                    return true;
                }
                int t = -1, rc = railCount();
                // a page's rows in list order (some may be scrolled out); up from anywhere: the open page's tab
                if (dy != 0 && page != PG_PLAY && focus >= rc && focus + dy >= rc && focus + dy < n) t = focus + dy;
                else {
                    t = spatial(dx, dy);
                    if (dx < 0 && page == PG_PLAY && cur != null && cur.rail < 0 && cur.game < 0 && !cur.add)   // from Play: to the selected game
                        for (int i = 0; i < n; i++) if (isSel(gameOf(items.get(i)))) t = i;
                    if (dy > 0 && t < 0 && page != PG_PLAY && focus >= rc || t >= 0 && t < rc && focus >= rc)
                        for (int i = 0; i < rc; i++) if (items.get(i).rail == page) t = i;
                    if (dy > 0 && focus < rc && page != PG_PLAY) t = Math.min(rc, n - 1);
                }
                if (t < 0 && dy != 0) t = (focus + n + dy) % n;   // (no rectangles yet, or at an edge: in list order)
                if (t >= 0) { focus = t; focusMoved(); }
                invalidate();
                return true;
            }
            switch (code) {
                case KeyEvent.KEYCODE_DPAD_UP: focus = (focus + n - 1) % n; break;
                case KeyEvent.KEYCODE_DPAD_DOWN: focus = (focus + 1) % n; break;
                case KeyEvent.KEYCODE_DPAD_LEFT: case KeyEvent.KEYCODE_DPAD_RIGHT: {
                    if (screen == CRASH || screen == LOG) { focus = (focus + (code == KeyEvent.KEYCODE_DPAD_LEFT ? n - 1 : 1)) % n; break; }
                    Item it = items.get(focus);
                    if (it.adj != null) it.adj.by(code == KeyEvent.KEYCODE_DPAD_LEFT ? -1 : 1);
                    break;
                }
                case KeyEvent.KEYCODE_BUTTON_A: case KeyEvent.KEYCODE_DPAD_CENTER: case KeyEvent.KEYCODE_ENTER:
                case KeyEvent.KEYCODE_NUMPAD_ENTER: case KeyEvent.KEYCODE_SPACE:
                    activate(items.get(focus)); break;
                case KeyEvent.KEYCODE_BUTTON_B: case KeyEvent.KEYCODE_BACK: case KeyEvent.KEYCODE_ESCAPE:
                    if (phase != IDLE) requestCancel();
                    else if (screen == CRASH || screen == LOG) closeLog();
                    else if (screen == MAIN) { if (page == PG_PLAY) finish(); else if (extrasMore) { extrasMore = false; openPage(PG_EXTRAS); } else if (page == PG_FX && fxSub > 0) fxBack(); else openPage(PG_PLAY); }
                    else if (screen == COLOR) setScreen(CUSTOM);
                    else setScreen(MAIN);
                    break;
                case KeyEvent.KEYCODE_BUTTON_L1: case KeyEvent.KEYCODE_BUTTON_R1:
                    if (screen != MAIN) return false;
                    {   // the rail's neighbour page
                        int k = -1, rc = railCount();
                        for (int i = 0; i < rc; i++) if (items.get(i).rail == page) k = i;
                        k = (k + (code == KeyEvent.KEYCODE_BUTTON_L1 ? rc - 1 : 1)) % rc;
                        openPage(items.get(k).rail);
                    }
                    break;
                case KeyEvent.KEYCODE_BUTTON_START:
                    if (phase != IDLE) break;
                    if (screen == CRASH || screen == LOG) closeLog();
                    else if (screen == MAIN) { if (page != PG_PLAY) openPage(PG_PLAY); play(); } else setScreen(MAIN);
                    break;
                default: return false;
            }
            followFocus = true;
            invalidate();
            return true;
        }

        /** Does what a row does when it is pressed. */
        void activate(Item it) {
            if (it.actFirst && it.act != null) it.act.run();
            else if (it.adj != null) it.adj.by(1);
            else if (it.act != null) it.act.run();
            invalidate();
        }

        /** Handles the finger: presses, drags and scrolls. */
        @Override
        public boolean onTouchEvent(MotionEvent e) {
            if (capture >= 0) { if (e.getActionMasked() == MotionEvent.ACTION_UP) endCapture(null); return true; }
            float x = (e.getX() - ox) / s, y = (e.getY() - oy) / s;
            int hit = -1;
            for (int i = 0; i < items.size(); i++) if (items.get(i).r.contains(x, y)) hit = i;
            int act = e.getActionMasked();
            if (vt == null) vt = VelocityTracker.obtain();
            vt.addMovement(e);
            if (act == MotionEvent.ACTION_DOWN) {
                boolean flinging = !scroller.isFinished();
                scroller.forceFinished(true);
                downX = e.getX(); downY = lastY = e.getY(); dragging = flinging;   // a touch that stops a fling is no tap
                downFocus = focus;
                if (hit >= 0 && !flinging) { focus = hit; focusMoved(); invalidate(); }
                return true;
            }
            if (act == MotionEvent.ACTION_MOVE) {
                if (!dragging && Math.hypot(e.getX() - downX, e.getY() - downY) > slop) dragging = true;
                if (dragging && scrolls()) {
                    followFocus = false;
                    listScroll = Math.max(0, Math.min(listMax, listScroll - (e.getY() - lastY) / s));
                    invalidate();
                }
                lastY = e.getY();
                return true;
            }
            if (act == MotionEvent.ACTION_UP || act == MotionEvent.ACTION_CANCEL) {
                boolean wasDrag = dragging;
                dragging = false;
                if (wasDrag && scrolls() && act == MotionEvent.ACTION_UP) {
                    vt.computeCurrentVelocity(1000);
                    float vy = vt.getYVelocity();
                    if (Math.abs(vy) > 50 * getResources().getDisplayMetrics().density) {
                        scroller.fling(0, Math.round(listScroll * s), 0, Math.round(-vy), 0, 0, 0, Math.round(listMax * s));
                        postInvalidateOnAnimation();
                    }
                }
                vt.recycle(); vt = null;
                if (wasDrag || act == MotionEvent.ACTION_CANCEL) return true;
            }
            if (act == MotionEvent.ACTION_UP && screen == MAIN && hit < 0) {   // the L1 / R1 signs beside the tabs
                if (signL.contains(x, y)) { key(KeyEvent.KEYCODE_BUTTON_L1); return true; }
                if (signR.contains(x, y)) { key(KeyEvent.KEYCODE_BUTTON_R1); return true; }
            }
            if (act == MotionEvent.ACTION_UP && screen == COLOR) {   // a palette swatch
                for (int k = 0; k < pcSw.length; k++) if (pcSw[k] != null && pcSw[k].contains(x, y)) { pcSet(pcEdit, PC_PALETTE[k]); invalidate(); return true; }
            }
            // the library: a tap on another game's card only selects it; a tap on the selected card plays
            if (act == MotionEvent.ACTION_UP && screen == MAIN && hit >= 0 && hit < items.size() && items.get(hit).game >= 0 && downFocus != hit) return true;
            if (act == MotionEvent.ACTION_UP && hit >= 0 && hit == focus) {
                float v0 = items.get(hit).v0, v1 = items.get(hit).v1;   // (as drawn: build() makes new items)
                build();
                if ((screen == MAIN || screen == CUSTOM || screen == COLOR) && hit < items.size()) {   // value button: the half of its value slot under the finger
                    Item it = items.get(hit);
                    if (it.opts != null && it.optR != null) {   // a segment: the chip under the finger
                        for (int k = 0; k < it.optR.length; k++) if (it.optR[k] != null && it.optR[k].contains(x, y) && k != it.sel) { it.adj.by(k - it.sel); invalidate(); return true; }
                        if (it.opts != null) return true;
                    }
                    if (it.adj != null && it.check < 0 && !it.actFirst && it.value != null) { it.adj.by(v1 > v0 && x >= v0 - 14 && x < (v0 + v1) / 2 ? -1 : 1); invalidate(); return true; }   // the slot's left half (its ◀): previous; its right half and the label: next
                }
                if (hit < items.size()) activate(items.get(hit));
            }
            return true;
        }

        // ---- drawing ----
        void text(Typeface tf, float size, int color) {
            p.setTypeface(tf); p.setTextSize(size * TS); p.setColor(color); p.setLetterSpacing(0);
            p.setTextAlign(Paint.Align.CENTER); p.setStyle(Paint.Style.FILL);
        }

        /** Base line of a text centred in a box. */
        float midBase(RectF r) { return r.centerY() - (p.descent() + p.ascent()) / 2; }

        /** t at x, centred in r's height, in the current paint, shrunk to at most maxW wide (the translations differ
         *  in length; nothing runs past its pill) */
        void drawFit(String t, float x, RectF r, float maxW) {
            float sz = p.getTextSize(), w = p.measureText(t);
            if (w > maxW && maxW > 0) p.setTextSize(sz * maxW / w);
            canvas.drawText(t, x, midBase(r), p);
            p.setTextSize(sz);
        }
        /** Draws a text, smaller if it is wider than its place. */
        void drawFitAt(String t, float x, float base, float maxW) {
            float sz = p.getTextSize(), w = p.measureText(t);
            if (w > maxW && maxW > 0) p.setTextSize(sz * maxW / w);
            canvas.drawText(t, x, base, p);
            p.setTextSize(sz);
        }

        /** a text in the title font at x on the baseline, in one colour, shrunk to maxW */
        void titleAt(String t, float x, float base, float size, float maxW, Paint.Align al) {
            Skin.titlePaint(p, title, t, size);
            p.setColor(Skin.TITLE); p.setTextAlign(al);
            drawFitAt(t, x, base, maxW);
        }
        /** a window's title with the line under it; returns the y where its contents start */
        float windowTitle(RectF w, String t) {
            titleAt(t, w.left + 26, w.top + 48, 32, w.width() - 52, Paint.Align.LEFT);
            p.setStyle(Paint.Style.FILL); p.setColor(Skin.LINE);
            canvas.drawRect(w.left + 26, w.top + 60, w.right - 26, w.top + 62, p);
            return w.top + 70;
        }
        /** the screens over the whole 1280x720 space (disc, button mapping, log ...): the pink field, one window, the title */
        void panel(String t) {
            field(new RectF(18, 18, 1262, 702));
            tmp.set(30, 30, 1250, 690);
            sk.window(canvas, s, tmp);
            titleAt(t, 640, 80, 40, 1140, Paint.Align.CENTER);
        }
        /** Draws the frame and the background of a value. */
        void field(RectF r) {
            p.setStyle(Paint.Style.FILL);
            p.setColor(Skin.INK); canvas.drawRect(r.left - 4, r.top - 4, r.right + 4, r.bottom + 4, p);
            p.setColor(Skin.EDGE); canvas.drawRect(r.left - 2, r.top - 2, r.right + 2, r.bottom + 2, p);
            p.setColor(Skin.FIELD); canvas.drawRect(r, p);
        }
        /** a wooden button with its text */
        void button(Item it, boolean f, float size, boolean green) {
            Skin.button(canvas, p, it.r, green, false, f);
            text(nunito, size, f ? Skin.GOLD : Skin.PAPER);
            drawFit(it.label, it.r.centerX(), it.r, it.r.width() - 30);
        }

        Canvas canvas;
        Skin sk; String skFor;
        float XL, XR;                                        // MAIN: the left and right ends of the pages (a wide phone: past 0..1280)
        final RectF signL = new RectF(), signR = new RectF();   // the L1 / R1 signs
        /** the look, from the selected game's disc */
        Skin skin() {
            Library.Game g = game();
            String k = g == null ? "" : g.id + (g.extracted() ? "+" : "-");
            if (sk == null || !k.equals(skFor) && phase == IDLE) { sk = Skin.of(g); skFor = k; }
            return sk;
        }

        /** Draws the current screen. */
        @Override
        protected void onDraw(Canvas c) {
            canvas = c;
            int w = getWidth(), h = getHeight();
            s = Math.min(w / 1280f, h / 720f);
            ox = Math.round((w - 1280 * s) / 2); oy = Math.round((h - 720 * s) / 2);
            // a screen taller than 16:9 (the AYN Thor's lower one, 1240x1080): the pages fill its height, and one wider
            // (a phone) up to 1600 of its width (the other screens keep their 1280x720 layout, centred)
            VH = 720; XL = 0; XR = 1280;
            if (screen == MAIN && h / s > 724) { VH = h / s; oy = 0; }
            if (w / s > 1284) { float x = Math.min(160, ox / s); XL = -x; XR = 1280 + x; }
            build();
            skin();
            c.save();
            c.translate(ox, oy);
            c.scale(s, s);
            sk.stone(c, s, -ox / s, -oy / s, (w - ox) / s + 1, (h - oy) / s + 1);
            if (screen == MAIN) { drawTabs(); if (page == PG_PLAY) drawPlay(); else drawPage(); }
            else if (screen == PADMAP) drawPadMap();
            else if (screen == CUSTOM || screen == COLOR) drawCustom();
            else if (screen == CRASH || screen == LOG) drawLog();
            else drawDisc();
            c.restore();
            if (drawn.length != items.size()) drawn = new RectF[items.size()];
            for (int i = 0; i < items.size(); i++) drawn[i] = new RectF(items.get(i).r);
        }

        /** Game shown in a row. */
        Library.Game gameOf(Item it) { return it.game >= 0 && it.game < games.size() ? games.get(it.game) : null; }
        /** Checks if that game is the chosen one. */
        boolean isSel(Library.Game g) { Library.Game s = game(); return g != null && s != null && g.id.equals(s.id); }
        /** status line of a card: ready / no data / not supported / not in this APK */
        String statusOf(Library.Game g) {
            if (g.ver == null || !g.ver.supported()) return getString(R.string.lib_unsupported);
            if (!libPresent(g.ver)) return getString(R.string.lib_nolib);
            return g.ready() ? getString(R.string.lib_ready) : getString(R.string.disc_missing);
        }
        /** Checks if that game can be played. */
        boolean okOf(Library.Game g) { return g.ready() && libPresent(g.ver); }

        /** the game's logo (from the player's disc) fitted in r, centred; the name in the title font without one */
        void drawLogo(Library.Game g, RectF r, boolean big) {
            android.graphics.Bitmap b = logoOf(g);
            if (b != null) {
                float sc = Math.min(r.width() / b.getWidth(), r.height() / b.getHeight());
                float w = b.getWidth() * sc, h = b.getHeight() * sc;
                RectF d = new RectF(r.centerX() - w / 2, r.centerY() - h / 2, r.centerX() + w / 2, r.centerY() + h / 2);
                Paint bp = new Paint();
                bp.setFilterBitmap(sc < 1.5f);   // pixel art: sharp when enlarged
                canvas.drawBitmap(b, null, d, bp);
                return;
            }
            String t = g != null && g.ver != null ? g.ver.logoText : "?";
            Skin.titlePaint(p, title, t, big ? 90 : 34); p.setTextAlign(Paint.Align.CENTER);
            float w = p.measureText(t), max = r.width() - 12;
            if (w > max) p.setTextSize(p.getTextSize() * max / w);
            Skin.outlined(canvas, p, t, r.centerX(), Skin.capBase(p, r.centerY()), Skin.GOLD, Skin.INK, big ? 12 : 6);
        }

        /** a coloured dot and the game's state from x, its text centred on cy */
        void statusLine(Library.Game g, float x, float cy, float maxW, float size, int lines) {
            boolean ok = okOf(g);
            p.setStyle(Paint.Style.FILL); p.setColor(ok ? 0xff2fae4a : 0xffd8402c);
            canvas.drawCircle(x + 6, cy, 6, p);
            String t = statusOf(g);
            text(nunito, size, ok ? Skin.INK : Skin.BAD); p.setTextAlign(Paint.Align.LEFT);
            tmp.set(x, cy - 10, x + maxW, cy + 10);
            if (lines > 1 && p.measureText(t) > (maxW - 20) * 1.12f) {   // a long one takes a second line
                tp.setTypeface(nunito); tp.setColor(p.getColor()); tp.setTextAlign(Paint.Align.LEFT);
                StaticLayout l = wrapFit(t, maxW - 20, size * TS, lines, 0);
                canvas.save(); canvas.translate(x + 20, cy - l.getHeight() / 2f); l.draw(canvas); canvas.restore();
                return;
            }
            drawFit(t, x + 20, tmp, maxW - 20);
        }

        /** the "Add game" row: a dashed outline, a plus, the label and the formats */
        void addCard(Item it, boolean f) {
            RectF r = it.r;
            if (f) Skin.ring(canvas, p, r);
            p.setStyle(Paint.Style.FILL); p.setColor(f ? 0xfffff3d0 : 0x60ffffff);
            canvas.drawRect(r, p);
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(2.5f); p.setColor(0xffb98a68);
            p.setPathEffect(new android.graphics.DashPathEffect(new float[]{10, 7}, 0));
            canvas.drawRect(r.left + 2, r.top + 2, r.right - 2, r.bottom - 2, p);
            p.setPathEffect(null); p.setStyle(Paint.Style.FILL);
            float cy = r.centerY(), cx = r.left + 34;
            p.setColor(Skin.TITLE); canvas.drawRect(cx - 11, cy - 3, cx + 11, cy + 3, p); canvas.drawRect(cx - 3, cy - 11, cx + 3, cy + 11, p);
            boolean tall = r.height() >= 88;   // room for the formats on two lines
            text(nunito, 19, Skin.TITLE); p.setTextAlign(Paint.Align.LEFT);
            drawFitAt(it.label, r.left + 66, tall ? cy - 14 : cy - 5, r.width() - 82);
            wrapLeft(getString(R.string.lib_add_sub), r.left + 66, tall ? cy - 7 : cy, r.width() - 82, 14, Skin.MUTED, tall ? 2 : 1);
        }

        /** the title screen of the selected game in a gold frame (its logo on pink when there is no picture) */
        void framed(Library.Game g, RectF r) {
            p.setStyle(Paint.Style.FILL);
            p.setColor(Skin.INK); canvas.drawRect(r, p);
            p.setColor(Skin.FRAME); canvas.drawRect(r.left + 2, r.top + 2, r.right - 2, r.bottom - 2, p);
            p.setColor(Skin.INK); canvas.drawRect(r.left + 7, r.top + 7, r.right - 7, r.bottom - 7, p);
            RectF d = new RectF(r.left + 9, r.top + 9, r.right - 9, r.bottom - 9);
            android.graphics.Bitmap b = sk.title;
            if (b == null || !isSel(g)) { p.setColor(Skin.FIELD); canvas.drawRect(d, p); d.inset(14, 10); drawLogo(g, d, true); return; }
            // filled, cut at the sides or at the bottom (the logo is in the upper part)
            float k = Math.max(d.width() / b.getWidth(), d.height() / b.getHeight()), sw = d.width() / k, sh = d.height() / k;
            float sx = (b.getWidth() - sw) / 2, sy = Math.min(b.getHeight() - sh, sh < 130 ? 8 : 0);
            canvas.save(); canvas.clipRect(d);
            Paint bp = new Paint(); bp.setFilterBitmap(true);
            canvas.drawBitmap(b, null, new RectF(d.left - sx * k, d.top - sy * k, d.left - sx * k + b.getWidth() * k, d.top - sy * k + b.getHeight() * k), bp);
            canvas.restore();
        }

        /** a small drawn flag (no image files): 0 UK, 1 FR, 2 DE, 3 IT, 4 NL, 5 ES, 6 PT, 7 SV, 8 DA, 9 US, 10 JP, as the
         *  PC launcher's flag_pixmap; w = 1.5 h, top-left at x, y */
        void drawFlag(int n, float x, float y, float h) {
            float w = h * 1.5f;
            p.setStyle(Paint.Style.FILL);
            canvas.save();
            canvas.clipRect(x, y, x + w, y + h);
            switch (n) {
                case 0:   // United Kingdom (simplified)
                    box(x, y, w, h, 0, 0, 1, 1, 0xff012169);
                    p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(h * 0.19f); p.setColor(Color.WHITE);
                    canvas.drawLine(x, y, x + w, y + h, p); canvas.drawLine(x + w, y, x, y + h, p);
                    p.setStrokeWidth(h * 0.07f); p.setColor(0xffC8102E);
                    canvas.drawLine(x, y, x + w, y + h, p); canvas.drawLine(x + w, y, x, y + h, p);
                    p.setStyle(Paint.Style.FILL);
                    box(x, y, w, h, 0, 0.31f, 1, 0.69f, Color.WHITE); box(x, y, w, h, 0.375f, 0, 0.625f, 1, Color.WHITE);
                    box(x, y, w, h, 0, 0.375f, 1, 0.625f, 0xffC8102E); box(x, y, w, h, 0.417f, 0, 0.583f, 1, 0xffC8102E);
                    break;
                case 1: vert(x, y, w, h, 0xff0055A4, Color.WHITE, 0xffEF4135); break;
                case 2: horiz(x, y, w, h, 0xff000000, 0xffDD0000, 0xffFFCE00); break;
                case 3: vert(x, y, w, h, 0xff009246, Color.WHITE, 0xffCE2B37); break;
                case 4: horiz(x, y, w, h, 0xffAE1C28, Color.WHITE, 0xff21468B); break;
                case 5: box(x, y, w, h, 0, 0, 1, 1, 0xffAA151B); box(x, y, w, h, 0, 0.25f, 1, 0.75f, 0xffF1BF00); break;
                case 6:
                    box(x, y, w, h, 0, 0, 0.4f, 1, 0xff006600); box(x, y, w, h, 0.4f, 0, 1, 1, 0xffFF0000);
                    p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(h * 0.1f); p.setColor(0xffFFE000);
                    canvas.drawCircle(x + w * 0.4f, y + h / 2, h / 4, p); p.setStyle(Paint.Style.FILL);
                    break;
                case 7: nordic(x, y, w, h, 0xff006AA7, 0xffFECC02); break;
                case 8: nordic(x, y, w, h, 0xffC8102E, Color.WHITE); break;
                case 9:
                    for (int i = 0; i < 13; i++) box(x, y, w, h, 0, i / 13f, 1, (i + 1) / 13f, i % 2 == 0 ? 0xffB22234 : Color.WHITE);
                    box(x, y, w, h, 0, 0, 0.42f, 7 / 13f, 0xff3C3B6E);
                    break;
                case 10:
                    box(x, y, w, h, 0, 0, 1, 1, Color.WHITE);
                    p.setColor(0xffBC002D); canvas.drawCircle(x + w / 2, y + h / 2, h * 0.3f, p);
                    break;
                default: box(x, y, w, h, 0, 0, 1, 1, 0xff888888);
            }
            canvas.restore();
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(1); p.setColor(0x3c000000);
            canvas.drawRect(x + 0.5f, y + 0.5f, x + w - 0.5f, y + h - 0.5f, p);
            p.setStyle(Paint.Style.FILL);
        }
        /** Fills a part of a flag, given as fractions of its size. */
        void box(float x, float y, float w, float h, float x0, float y0, float x1, float y1, int c) {
            p.setColor(c); canvas.drawRect(x + w * x0, y + h * y0, x + w * x1, y + h * y1, p);
        }
        /** Draws a flag with three vertical stripes. */
        void vert(float x, float y, float w, float h, int a, int b, int c) {
            box(x, y, w, h, 0, 0, 1 / 3f, 1, a); box(x, y, w, h, 1 / 3f, 0, 2 / 3f, 1, b); box(x, y, w, h, 2 / 3f, 0, 1, 1, c);
        }
        /** Draws a flag with three horizontal stripes. */
        void horiz(float x, float y, float w, float h, int a, int b, int c) {
            box(x, y, w, h, 0, 0, 1, 1 / 3f, a); box(x, y, w, h, 0, 1 / 3f, 1, 2 / 3f, b); box(x, y, w, h, 0, 2 / 3f, 1, 1, c);
        }
        /** Draws a flag with a Nordic cross. */
        void nordic(float x, float y, float w, float h, int bg, int cross) {
            box(x, y, w, h, 0, 0, 1, 1, bg); box(x, y, w, h, 0, 0.4f, 1, 0.6f, cross); box(x, y, w, h, 0.29f, 0, 0.46f, 1, cross);
        }
        /** the disc's languages as flags in a row from x, centred on cy; returns the right end (x when none) */
        float flags(Library.Game g, float x, float cy, float h) {
            int[] f = Library.flagsOf(g.serial), e = Library.extraFlagsOf(g.serial);
            for (int n : f) { drawFlag(n, x, cy - h / 2, h); x += h * 1.5f + 5; }
            if (e.length > 0) {   // "+" and the languages the port adds (same size)
                text(nunito, h * 0.95f, Skin.MUTED); p.setTextAlign(Paint.Align.CENTER);
                canvas.drawText("+", x + h * 0.45f, cy + h * 0.34f, p);
                x += h * 0.9f + 6;
                for (int n : e) { drawFlag(n, x, cy - h / 2, h); x += h * 1.5f + 5; }
            }
            return f.length > 0 ? x - 5 : x;
        }
        /** Width of the flags of a game. */
        float flagsWidth(Library.Game g, float h) {
            int n = Library.flagsOf(g.serial).length, e = Library.extraFlagsOf(g.serial).length;
            return n == 0 ? 0 : n * (h * 1.5f + 5) - 5 + (e == 0 ? 0 : h * 0.9f + 6 + e * (h * 1.5f + 5));
        }

        // ---- MAIN: the tabs and their pages ----
        /** the open page's tab hangs lower with gold letters; L1 / R1 at the two ends */
        void drawTabs() {
            float k = Skin.dot(2.4f, s), th = 24 * k, bottom = 72, y = bottom - th, sw = 50, gap = 6;
            signL.set(XL + 16, bottom - 52, XL + 16 + sw, bottom - 12); signR.set(XR - 16 - sw, bottom - 52, XR - 16, bottom - 12);
            for (int i = 0; i < 2; i++) {
                RectF r = i == 0 ? signL : signR;
                p.setStyle(Paint.Style.FILL); p.setColor(Skin.INPUT); canvas.drawRect(r, p);
                Skin.box(canvas, p, r, Skin.INK, 3);
                text(nunito, 17, Skin.INK); drawFit(i == 0 ? "L1" : "R1", r.centerX(), r, sw - 8);
            }
            int rc = railCount();
            float x = signL.right + 10, room = signR.left - 10 - x - (rc - 1) * gap, sum = 0, size = 31;
            float[] need = new float[rc];
            for (; ; size -= 0.5f) {   // the names set the widths; smaller letters when they are long
                sum = 0;
                for (int i = 0; i < rc; i++) { Skin.titlePaint(p, title, items.get(i).label, size); sum += need[i] = p.measureText(items.get(i).label) + 26; }
                if (sum <= room || size <= 10) break;
            }
            float spare = (room - sum) / rc;
            for (int i = 0; i < rc; i++) { float w = need[i] + spare; items.get(i).r.set(x, 0, x + w, 78); x += w + gap; }
            for (int pass = 0; pass < 2; pass++) for (int i = 0; i < rc; i++) {
                Item it = items.get(i);
                boolean f = i == focus, open = it.rail == page;
                if (f != (pass == 1)) continue;   // (the focused one last: its ring lies over the others)
                float ty = open ? y + 6 : y;
                if (f) { tmp.set(it.r.left, ty, it.r.right, ty + th - k); Skin.ring(canvas, p, new RectF(tmp)); }
                sk.plank(canvas, s, it.r.left, ty, it.r.right, 37 * i % 350, open ? 0x3cffbe50 : f ? 0x20ffdc96 : 0x3c321400, true, k);
                Skin.titlePaint(p, title, it.label, size); p.setTextAlign(Paint.Align.CENTER);
                Skin.outlined(canvas, p, it.label, it.r.centerX(), Skin.capBase(p, ty + th / 2 - k), open ? Skin.GOLD : Skin.PAPER, Skin.INK, size > 22 ? 7 : 5);
            }
        }

        /** the Play page: the games at the left (the selected one with its title screen), its essentials and Play at the right */
        void drawPlay() {
            RectF fd = new RectF(XL + 18, 84, XR - 18, VH - 16);
            field(fd);
            float m = 12, mid = fd.left + m + (fd.width() - 3 * m) * 0.46f;
            RectF lw = new RectF(fd.left + m, fd.top + m, mid, fd.bottom - m), rw = new RectF(mid + m, fd.top + m, fd.right - m, 0);
            List<Item> rows = new ArrayList<>(), rest = new ArrayList<>();
            Item play = null;
            for (Item it : items) { if (it.rail >= 0) continue; if (it.primary) play = it; else (it.game >= 0 || it.add ? rows : rest).add(it); }

            // ---- the games: the list keeps its order, the selected one opens in its place
            if (rows.size() == 1) lw.bottom = lw.top + 78 + (VH > 724 ? 96 : 88) + 26;   // (no games yet: only "Add game")
            sk.window(canvas, s, lw);
            float y = windowTitle(lw, getString(R.string.lib_title)) + 8, cl = lw.left + 26, cr = lw.right - 26, gap = 13;
            float room = lw.bottom - 26 - y, cw = cr - cl;
            int others = 0;
            boolean any = false;
            for (Item it : rows) if (it.game >= 0) { if (isSel(gameOf(it))) any = true; else others++; }
            float ah = VH > 724 ? 96 : others == 0 || others == 2 ? 88 : 66, oh = Math.min(VH > 724 ? 92 : 72, (room - ah - (any ? 130 : 0) - (others + 1) * gap) / Math.max(1, others));
            float sh = room - ah - gap - others * (oh + gap), art = Math.min(sh - 92, cw * 0.75f);
            boolean wide = art < 150 + cw * 0.16f;   // little height (several games; the logo would be cut): the picture beside the texts
            if (!wide) sh = art + 92; else sh = Math.min(sh, 190);
            for (Item it : rows) {
                boolean f = items.indexOf(it) == focus;
                Library.Game g = it.add ? null : gameOf(it);
                boolean sel = g != null && isSel(g);
                float h = it.add ? ah : sel ? sh : oh;
                it.r.set(cl, y, cr, y + h);
                y += h + gap;
                if (it.add) { addCard(it, f); continue; }
                if (f) Skin.ring(canvas, p, it.r);
                if (sel) {
                    if (f) { p.setColor(0xfffff3d0); canvas.drawRect(it.r, p); }
                    RectF a = wide ? new RectF(cl, it.r.top, cl + Math.min(cw * 0.46f, h * 1.5f), it.r.bottom) : new RectF(cl, it.r.top, cr, it.r.top + art);
                    framed(g, a);
                    float tx = wide ? a.right + 16 : cl + 8, tw = cr - 8 - tx, ty = wide ? it.r.centerY() - 52 : a.bottom + 6;
                    text(nunito, 21, Skin.INK); p.setTextAlign(Paint.Align.LEFT);
                    drawFitAt(versionName(g.ver), tx, ty + 22, tw);
                    boolean own = wide && Library.extraFlagsOf(g.serial).length > 0;   // many flags: on their own line
                    if (own) {
                        text(nunito, 15, Skin.MUTED); p.setTextAlign(Paint.Align.LEFT);
                        drawFitAt(g.serial, tx, ty + 44, tw);
                        float fh = 14;
                        while (fh > 5 && flagsWidth(g, fh) > tw) fh -= 0.5f;
                        flags(g, tx, ty + 62, fh);
                    } else serial(g, tx, ty + 42, tw, 15, 14);
                    statusLine(g, tx, own ? ty + 92 : wide ? ty + 74 : ty + 67, tw, 16, wide ? 2 : 1);
                } else {
                    p.setStyle(Paint.Style.FILL); p.setColor(Skin.INPUT); canvas.drawRect(it.r, p);
                    Skin.box(canvas, p, it.r, Skin.LINE, 2.5f);
                    float lx = cl + 10, lwid = Math.min(150, oh * 2.1f);
                    drawLogo(g, new RectF(lx, it.r.top + 7, lx + lwid, it.r.bottom - 7), false);
                    float tx = lx + lwid + 14, tw = cr - 12 - tx, cy = it.r.centerY();
                    text(nunito, 18, Skin.INK); p.setTextAlign(Paint.Align.LEFT);
                    drawFitAt(versionName(g.ver), tx, cy - 5, tw);
                    serial(g, tx, cy + 15, tw, 14, 13);
                }
            }

            // ---- Play, Tombi and what they say
            Library.Game g = game();
            boolean ok = g != null && okOf(g);
            float lk = Skin.dot(4.2f, s), lfw = 56 * lk, lfh = 40 * lk;
            RectF lf = new RectF(rw.right - lfw + 4, VH - 6 - lfh, 0, 0);
            lf.set(Skin.snap(lf.left, s), Skin.snap(lf.top, s), Skin.snap(lf.left, s) + lfw, Skin.snap(lf.top, s) + lfh);

            // ---- the essentials
            float rh = rest.isEmpty() ? 0 : Math.min(VH > 724 ? 70 : 54, (lf.top - 8 - rw.top - 70 - 24) / rest.size());
            rw.bottom = rw.top + 70 + rest.size() * rh + 24;
            sk.window(canvas, s, rw);
            y = windowTitle(rw, getString(R.string.options));
            for (Item it : rest) {
                boolean f = items.indexOf(it) == focus;
                it.r.set(rw.left + 18, y + 1, rw.right - 18, y + rh - 1);
                if (it.value == null && it.check < 0 && it.opts == null) { it.r.inset(8, 4); button(it, f, 18, true); }   // the update
                else row(it, f, 19 * Math.min(1.2f, rh / 50), it != rest.get(rest.size() - 1));
                y += rh;
            }
            if (play != null) {
                boolean f = items.indexOf(play) == focus;
                float fz = 24 * Skin.dot(3.2f, s), fx = lf.left - fz - 12, fy = fd.bottom - m - fz;
                sk.face(canvas, s, ok ? 2 : g == null ? 0 : 1, fx, fy, fz);
                String say = g == null ? getString(R.string.lib_empty) : statusOf(g);
                RectF b = new RectF(rw.left + 4, 0, fx - 20, 0);
                tp.setTypeface(nunito); tp.setColor(Skin.INK); tp.setTextAlign(Paint.Align.LEFT);
                float bmax = fd.bottom - m - rw.bottom - 14 - 24;
                StaticLayout l = wrapFit(say, b.width() - 32, 18 * TS, 6, Math.min(bmax, 130));
                float bh = Math.max(56, l.getHeight() + 24), tw = 0;
                for (int i = 0; i < l.getLineCount(); i++) tw = Math.max(tw, l.getLineWidth(i));
                b.left = Math.max(b.left, b.right - tw - 34);   // (as wide as its text, beside the face)
                b.top = Math.max(rw.bottom + 10, Math.min(fy + fz / 2 - bh / 2, fd.bottom - m - bh)); b.bottom = b.top + bh;
                p.setStyle(Paint.Style.FILL); p.setColor(Skin.INPUT); canvas.drawRect(b, p);
                Skin.box(canvas, p, b, Skin.INK, 3);
                float ay = fy + fz / 2;
                tri.reset(); tri.moveTo(b.right - 3, ay - 11); tri.lineTo(b.right + 12, ay); tri.lineTo(b.right - 3, ay + 11); tri.close();
                p.setColor(Skin.INK); canvas.drawPath(tri, p);
                tri.reset(); tri.moveTo(b.right - 4, ay - 6); tri.lineTo(b.right + 6, ay); tri.lineTo(b.right - 4, ay + 6); tri.close();
                p.setColor(Skin.INPUT); canvas.drawPath(tri, p);
                canvas.save(); canvas.translate(b.left + 16, b.centerY() - l.getHeight() / 2f); l.draw(canvas); canvas.restore();
                play.r.set(lf);
                sk.leaf(canvas, s, lf, play.dim, f);
                leafText(play.label, lf, play.dim, f);
            }
        }
        /** the word on the leaves: in one line, or in two when it is long */
        void leafText(String t, RectF r, boolean dim, boolean f) {
            float max = r.width() - 18, size = r.height() * 0.30f;
            String[] ls = {t};
            Skin.titlePaint(p, title, t, size * 0.72f);
            int sp = t.trim().lastIndexOf(' ');
            if (sp > 0 && p.measureText(t) > max) { ls = new String[]{t.substring(0, sp), t.substring(sp + 1)}; size *= 0.8f; }
            float w = 0;
            for (; size > 10; size -= 1) {
                w = 0;
                for (String q : ls) { Skin.titlePaint(p, title, t, size); w = Math.max(w, p.measureText(q)); }
                if (w <= max) break;
            }
            p.setTextAlign(Paint.Align.CENTER);
            float step = size * 0.98f, cy = r.centerY() + r.height() * 0.05f - step * (ls.length - 1) / 2;
            for (String q : ls) {
                Skin.outlined(canvas, p, q, r.centerX(), Skin.capBase(p, cy), f ? Skin.GOLD : dim ? 0xffd8d0c4 : Color.WHITE, 0xff12300a, size * 0.24f);
                cy += step;
            }
        }
        /** the serial and the languages of the disc as flags, always inside w */
        void serial(Library.Game g, float x, float cy, float w, float size, float fh) {
            text(nunito, size, Skin.MUTED); p.setTextAlign(Paint.Align.LEFT);
            tmp.set(x, cy - 10, x + w, cy + 10);
            float sw = Math.min(w, p.measureText(g.serial));
            drawFit(g.serial, x, tmp, w);
            while (fh > 5 && sw + 12 + flagsWidth(g, fh) > w) fh -= 0.5f;
            if (flagsWidth(g, fh) > 0) flags(g, x + sw + 12, cy, fh);
        }

        /** a flat page: its title and rows (switches, segments, values, actions), one column */
        void drawPage() {
            // the Filters page with the shader pack: the rows on the left, the preview of the focused / chosen preset on the right
            boolean prev = page == PG_FX && shPrevOn() && shaderOn() && !prefs.getString("shader", "").isEmpty();   // (switch off: no panel)
            float bk = Skin.dot(2.4f, s), bar = 24 * bk;   // the plank at the bottom: Tombi and the help
            RectF fd = new RectF(XL + 18, 84, XR - 18, VH - bar - 10);
            field(fd);
            int nr = items.size() - railCount();
            float gaps = 0;
            for (Item it : items) gaps += it.gap;
            // (a screen taller than 16:9: taller rows, and the window ends after the last one)
            float rowH = Math.max(56, Math.min(70, (fd.height() - 24 - 72 - 26 - gaps) / Math.max(1, nr))), bh = rowH - 2;
            float full = 72 + nr * rowH + gaps + 26;
            RectF w = new RectF(fd.left + 12, fd.top + 12, prev ? fd.left + fd.width() * 0.62f : fd.right - 12, fd.bottom - 12);
            if (VH > 724 && page != PG_FX) w.bottom = Math.min(w.bottom, w.top + full);
            sk.window(canvas, s, w);
            String t = page == PG_FX && fxSub == 2 ? shFolder : page == PG_FX && fxSub == 3 ? shaderName(shaderSel())
                : page == PG_FX && fxSub == 4 ? getString(R.string.sh_fav)
                : page == PG_FX && fxSub == 1 ? getString(R.string.sh_all) : getString(pageTitle(page));
            float top = windowTitle(w, t) + 2;
            List<Item> rows = new ArrayList<>();
            for (Item it : items) if (it.rail < 0) rows.add(it);
            // (a page with more rows than fit scrolls, by finger or following the focus: the rows are never squeezed)
            float left = w.left + 18, right = w.right - 18, bottom = w.bottom - 20;
            int fr = -1;
            for (int i = 0; i < rows.size(); i++) if (items.indexOf(rows.get(i)) == focus) fr = i;
            float[] ry = new float[rows.size() + 1];   // each row's y in the list (Item.gap: extra space above a row)
            for (int i = 0; i < rows.size(); i++) { ry[i] = (i > 0 ? ry[i - 1] + rowH : 0) + rows.get(i).gap; }
            float total = rows.isEmpty() ? 0 : ry[rows.size() - 1] + bh;
            listMax = Math.max(0, total - (bottom - top));
            if (listMax > 0) right -= 18;   // (the scroll bar)
            if (followFocus && fr >= 0)   // (a section's first row: with its title)
                listScroll = Math.max(ry[fr] - (bottom - top) + bh, Math.min(listScroll, ry[fr] - (rows.get(fr).head != null ? rows.get(fr).gap : 0)));
            listScroll = Math.max(0, Math.min(listMax, listScroll));
            canvas.save();
            if (listMax > 0) canvas.clipRect(left - 4, top, right + 4, bottom);
            for (int i = 0; i < rows.size(); i++) {
                Item it = rows.get(i);
                float y = top + ry[i] - listScroll;
                if (it.head != null && y > top && y - it.gap < bottom) {
                    titleAt(it.head, left + 14, y - 14, 24, right - left - 28, Paint.Align.LEFT);
                    p.setStyle(Paint.Style.FILL); p.setColor(Skin.LINE);
                    canvas.drawRect(left + 14, y - 6, right - 14, y - 4, p);
                }
                it.r.set(left, y, right, y + bh);
                if (y + bh < top + 4 || y > bottom - 4) { it.r.set(-1, -1, -1, -1); continue; }
                row(it, items.indexOf(it) == focus, 20 * Math.min(1.1f, rowH / 56), i < rows.size() - 1);
            }
            if (page == PG_FX && !flag("gl", false) && !rows.isEmpty()) {   // the filters need OpenGL ES: said under the switch
                tp.setTypeface(nunito); tp.setTextSize(18 * TS); tp.setColor(Skin.MUTED); tp.setTextAlign(Paint.Align.LEFT);
                @SuppressWarnings("deprecation")
                StaticLayout l = new StaticLayout(getString(R.string.fx_needs_gl), tp, (int) (right - left - 40), Layout.Alignment.ALIGN_NORMAL, 1.15f, 0, false);
                canvas.save();
                canvas.translate(left + 14, rows.get(rows.size() - 1).r.bottom + 20);
                l.draw(canvas);
                canvas.restore();
            }
            canvas.restore();
            if (listMax > 0) {   // a scroll bar at the right edge
                float th = (bottom - top) * (bottom - top) / total, ty = top + (bottom - top - th) * listScroll / listMax;
                p.setStyle(Paint.Style.FILL);
                p.setColor(0xffeccbb4); canvas.drawRect(right + 8, top, right + 18, bottom, p);
                p.setColor(Skin.WOOD); canvas.drawRect(right + 8, ty, right + 18, ty + th, p);
                Skin.box(canvas, p, right + 8, ty, right + 18, ty + th, Skin.WOOD_EDGE, 2);
            }
            if (prev) {
                RectF pw = new RectF(w.right + 12, w.top, fd.right - 12, 0);
                pw.bottom = pw.top + 32 + (pw.width() - 64) * 3 / 4 + 64;
                sk.window(canvas, s, pw);
                drawShaderPreview(pw.left + 32, pw.top + 32, pw.right - 32);
            }
            float by = VH - bar, fz = 24 * Skin.dot(2.1f, s), hx = XL + 26 + fz + 16;
            sk.plank(canvas, s, -ox / s, by, (getWidth() - ox) / s + 1, 0, 0, false, bk);
            sk.face(canvas, s, 0, XL + 26, by + (bar - fz) / 2, fz);
            String hint = getString(R.string.opt_hint);
            if (focus >= 0 && focus < items.size()) {
                Item fi = items.get(focus);
                if (fi.hint != null) hint = fi.hint;
                else if (page == PG_FX && fi.shader != null) hint = shaderDesc(fi.shader);
            }
            tp.setTypeface(nunito); tp.setColor(Color.WHITE); tp.setTextAlign(Paint.Align.LEFT);
            tp.setShadowLayer(2.5f, 1, 1.5f, 0xff2a1206);
            StaticLayout l = wrapFit(hint, XR - 26 - hx, 16 * TS, 2, bar - 14);
            canvas.save(); canvas.translate(hx, by + (bar - 4 - l.getHeight()) / 2); l.draw(canvas); canvas.restore();
            tp.clearShadowLayer();
        }

        final Paint prevPaint = new Paint();   // (no filtering: the preview is drawn 1:1 on the screen's pixels)
        final android.graphics.Rect prevSrc = new android.graphics.Rect();
        /** the shader preview panel (x0..x1 from y0, 4:3): the focused row's preset, else the chosen one */
        void drawShaderPreview(float x0, float y0, float x1) {
            Item fi = focus >= 0 && focus < items.size() ? items.get(focus) : null;
            String choice = fi != null && fi.shader != null ? fi.shader : shaderChoice();
            float pw = x1 - x0, ph = pw * 3 / 4;
            shPrevW = Math.max(64, Math.round(pw * s)); shPrevH = Math.max(48, Math.round(ph * s));
            RectF box = new RectF(x0, y0, x1, y0 + ph);
            p.setStyle(Paint.Style.FILL);
            p.setColor(Skin.INK); canvas.drawRect(box.left - 9, box.top - 9, box.right + 9, box.bottom + 9, p);
            p.setColor(Skin.FRAME); canvas.drawRect(box.left - 7, box.top - 7, box.right + 7, box.bottom + 7, p);
            p.setColor(Skin.INK); canvas.drawRect(box.left - 2, box.top - 2, box.right + 2, box.bottom + 2, p);
            String msg = null;
            android.graphics.Bitmap b = null;
            if (!palGame()) msg = getString(R.string.sh_prev_pal);
            else if (!shPrevSource()) msg = getString(R.string.sh_prev_need);
            else if ((b = shPreview(choice)) == null) msg = getString(shPrevBad.contains(shPrevKey(choice)) ? R.string.sh_prev_fail : R.string.sh_prev_busy);
            if (b != null) {
                // the whole picture, drawn by the shader at the panel's own size in screen pixels (its mask and scanlines
                // as on a screen that size: the user wanted all of Tombi in it, 2026-12-18)
                prevSrc.set(0, 0, b.getWidth(), b.getHeight());
                canvas.drawBitmap(b, prevSrc, box, prevPaint);
            } else {
                tp.setTypeface(nunito); tp.setTextSize(17 * TS); tp.setColor(Skin.PAPER); tp.setTextAlign(Paint.Align.LEFT);
                @SuppressWarnings("deprecation")
                StaticLayout l = wrapFit(msg, pw - 40, 17 * TS, 20, ph - 20);
                canvas.save();
                canvas.translate(x0 + 20, y0 + (ph - l.getHeight()) / 2);
                l.draw(canvas);
                canvas.restore();
            }
            text(nunito, 17, Skin.INK); p.setTextAlign(Paint.Align.CENTER);
            drawFit(getString(R.string.sh_prev) + ": " + shaderName(choice), (x0 + x1) / 2, new RectF(x0, y0 + ph + 10, x1, y0 + ph + 44), pw);
        }

        /** one row in its rect: a switch (check), a segment (opts), a value ("◀ value ▶"), an action with a summary
         *  (sub) or a plain action */
        void row(Item it, boolean f, float sz, boolean line) {
            p.setStyle(Paint.Style.FILL);
            if (f) {   // the focus: a wooden slat with gold letters
                p.setColor(Skin.WOOD); canvas.drawRect(it.r, p);
                p.setColor(Skin.WOOD_HI); canvas.drawRect(it.r.left, it.r.top, it.r.right, it.r.top + 5, p);
                Skin.box(canvas, p, it.r, Skin.INK, 2.5f);
            } else if (line) { p.setColor(0x90dcbba0); canvas.drawRect(it.r.left + 8, it.r.bottom, it.r.right - 8, it.r.bottom + 2, p); }
            int col = f ? Skin.GOLD : Skin.INK;
            text(nunito, sz, col);
            sz *= TS;   // (the sizes below are set on the paint directly)
            float pad = 14;
            if (it.check >= 0) {   // a switch on the right
                p.setTextAlign(Paint.Align.LEFT);
                drawLabel(it.label, it.r.left + pad, it.r, it.r.width() - pad - 80 - 16);
                float sw = 54, sh = 30, sx = it.r.right - pad - sw, sy = it.r.centerY() - sh / 2;
                boolean on = it.check == 1;
                tmp.set(sx, sy, sx + sw, sy + sh);
                p.setColor(on ? Skin.GREEN : Skin.OFF); canvas.drawRect(tmp, p);
                Skin.box(canvas, p, tmp, f ? Skin.INK : on ? Skin.GREEN_EDGE : Skin.OFF_EDGE, 2.5f);
                p.setColor(Skin.INPUT);
                float kx = on ? sx + sw - 6 - 20 : sx + 6;
                canvas.drawRect(kx, sy + 5.5f, kx + 20, sy + sh - 5.5f, p);
            } else if (it.opts != null) {   // the choices as chips, the chosen one filled
                p.setTextAlign(Paint.Align.LEFT);
                if (it.optR == null || it.optR.length != it.opts.length) it.optR = new RectF[it.opts.length];
                float csz = Math.min(sz - 2 * TS, 19 * TS);
                p.setTextSize(csz);
                float total = -2.5f;
                for (String o : it.opts) total += p.measureText(o) + 28 - 2.5f;
                total += 2.5f;
                float x = it.r.right - pad - total, ch = Math.min(40, it.r.height() - 10);
                p.setTextSize(sz);
                drawLabel(it.label, it.r.left + pad, it.r, x - 16 - (it.r.left + pad));
                p.setTextSize(csz);
                for (int k = 0; k < it.opts.length; k++) {
                    float w = p.measureText(it.opts[k]) + 28;
                    if (it.optR[k] == null) it.optR[k] = new RectF();
                    it.optR[k].set(x, it.r.centerY() - ch / 2, x + w, it.r.centerY() + ch / 2);
                    boolean on = k == it.sel;
                    p.setStyle(Paint.Style.FILL);
                    p.setColor(on ? Skin.OK : Skin.INPUT);
                    canvas.drawRect(it.optR[k], p);
                    Skin.box(canvas, p, it.optR[k], f ? Skin.INK : Skin.INPUT_LINE, 2.5f);
                    p.setColor(on ? Color.WHITE : Skin.INK);
                    p.setTextAlign(Paint.Align.CENTER);
                    canvas.drawText(it.opts[k], it.optR[k].centerX(), midBase(it.optR[k]), p);
                    x += w - 2.5f;   // (joined: they share the line between)
                }
            } else if (it.sub != null) {   // an action with its status on the right
                p.setTextSize(Math.min(sz, 17 * TS)); p.setTextAlign(Paint.Align.RIGHT);
                if (!f) p.setColor(Skin.MUTED);
                float ax = it.act != null ? 24 : 0, sw = Math.min(p.measureText(it.sub), 420);
                drawFit(it.sub, it.r.right - pad - ax, it.r, 420);
                p.setTextSize(sz); p.setTextAlign(Paint.Align.LEFT); p.setColor(col);
                drawLabel(it.label, it.r.left + pad, it.r, it.r.width() - 2 * pad - ax - sw - 20);
                if (ax > 0) { p.setColor(f ? Skin.GOLD : Skin.TITLE); arrow(it.r.right - pad - 12, it.r.centerY(), 1); }
            } else if (it.value == null) {   // an action
                p.setTextAlign(Paint.Align.LEFT);
                drawLabel(it.label, it.r.left + pad, it.r, it.r.width() - 2 * pad - 24);
                p.setColor(f ? Skin.GOLD : Skin.TITLE); arrow(it.r.right - pad - 12, it.r.centerY(), 1);
            } else {   // "◀ value ▶": a slot of a fixed width on the right, an arrow at each end, the value centred
                float cy = it.r.centerY(), vw = p.measureText(it.value);
                it.v1 = it.r.right - pad;
                it.v0 = it.v1 - Math.max(vw + 80, Math.min(300, it.r.width() * 0.36f));   // (the arrows do not move as the value changes)
                p.setTextAlign(Paint.Align.LEFT);
                drawLabel(it.label, it.r.left + pad, it.r, it.v0 - 14 - (it.r.left + pad));
                valueBox(it, f);
                p.setTextAlign(Paint.Align.CENTER);
                canvas.drawText(it.value, (it.v0 + it.v1) / 2, midBase(it.r), p);
                p.setColor(Skin.TITLE);
                arrow(it.v1 - 24, cy, 1);
                arrow(it.v0 + 24, cy, -1);
            }
        }

        /** the white slot of a "◀ value ▶" row, from v0 to v1; leaves the ink colour set */
        void valueBox(Item it, boolean f) {
            float h = Math.min(40, it.r.height() - 10) / 2, cy = it.r.centerY();
            p.setStyle(Paint.Style.FILL); p.setColor(Skin.INPUT); canvas.drawRect(it.v0, cy - h, it.v1, cy + h, p);
            Skin.box(canvas, p, it.v0, cy - h, it.v1, cy + h, f ? Skin.INK : Skin.INPUT_LINE, 2.5f);
            p.setColor(Skin.INK);
        }

        final android.graphics.Path tri = new android.graphics.Path();
        /** a filled 12x16 triangle pointing right (dir 1) or left (-1) from x, in the current paint colour */
        void arrow(float x, float cy, int dir) {
            tri.reset();
            tri.moveTo(x + dir * 12, cy); tri.lineTo(x, cy - 8); tri.lineTo(x, cy + 8); tri.close();
            p.setStyle(Paint.Style.FILL);
            canvas.drawPath(tri, p);
        }

        /** the custom buttons pages: the rows on the left, the preview (drawn as the game draws it) on the right */
        void drawCustom() {
            panel(getString(R.string.pc_title));
            float top = 98, bottom = 622, rowH = Math.min(56, (bottom - top + 8) / Math.max(1, items.size())), bh = rowH - 8;
            for (int i = 0; i < items.size(); i++) {
                Item it = items.get(i);
                boolean f = i == focus;
                float y = top + i * rowH;
                it.r.set(52, y, 716, y + bh);
                if (it.value == null) { it.r.inset(12, 0); button(it, f, 19, false); continue; }
                if (f) { p.setStyle(Paint.Style.FILL); p.setColor(Skin.WOOD); canvas.drawRect(it.r, p); Skin.box(canvas, p, it.r, Skin.INK, 2.5f); }
                int col = f ? Skin.GOLD : Skin.INK;
                text(nunito, 19, col);
                float cy = it.r.centerY(), tw = p.measureText(it.value), vw = tw + (it.swatch >= 0 ? 40 : 0);
                it.v1 = it.r.right - 14;
                it.v0 = it.v1 - Math.max(vw + 80, Math.min(280, it.r.width() * 0.42f));   // a fixed slot, as LauncherView.row
                p.setTextAlign(Paint.Align.LEFT);
                drawFit(it.label, it.r.left + 22, it.r, it.v0 - 14 - (it.r.left + 22));
                valueBox(it, f); col = Skin.INK;
                float vl = (it.v0 + it.v1) / 2 - vw / 2 + (it.swatch >= 0 ? 40 : 0);
                canvas.drawText(it.value, vl, midBase(it.r), p);
                if (it.swatch >= 0) {
                    tmp.set(vl - 40, cy - 13, vl - 12, cy + 13);
                    p.setColor(0xFF000000 | it.swatch); canvas.drawRect(tmp, p);
                    Skin.box(canvas, p, tmp, col, 2.5f);
                }
                p.setColor(Skin.TITLE);
                arrow(it.v1 - 24, cy, 1);
                arrow(it.v0 + 24, cy, -1);
            }
            // preview panel
            tmp.set(748, 104, 1226, 616);
            p.setColor(0xff3a4a3c); canvas.drawRect(tmp, p);
            Skin.box(canvas, p, tmp, Skin.INK, 3);
            Paint px = new Paint();   // nearest: one rect per glyph pixel
            if (screen == CUSTOM) {
                float sc = 8, gw = 12 * sc, gh = 16 * sc, cx = 990, cy = 330;
                float[][] at = {{cx - gw / 2, cy + 40}, {cx + 70, cy - gh / 2}, {cx - 70 - gw, cy - gh / 2}, {cx - gw / 2, cy - 40 - gh}};
                for (int pos = 0; pos < 4; pos++) glyphAt(px, pcGlyph(pos, pcSym(), pcCol(2 * pos), pcCol(2 * pos + 1)), at[pos][0], at[pos][1], sc);
                text(nunito, 16, Color.WHITE);
                canvas.drawText(getString(R.string.pc_preview), 987, 598, p);
            } else {
                int pos = pcEdit / 2;
                glyphAt(px, pcGlyph(pos, pcSym(), pcCol(2 * pos), pcCol(2 * pos + 1)), 990 - 60, 120, 10);
                float sw = 64, gap = 12, x0 = 990 - (6 * sw + 5 * gap) / 2, y0 = 300;
                for (int k = 0; k < PC_PALETTE.length; k++) {
                    if (pcSw[k] == null) pcSw[k] = new RectF();
                    float x = x0 + (k % 6) * (sw + gap), y = y0 + (k / 6) * (sw + gap);
                    pcSw[k].set(x, y, x + sw, y + sw);
                    p.setColor(0xFF000000 | PC_PALETTE[k]); canvas.drawRect(pcSw[k], p);
                    if (PC_PALETTE[k] == pcCol(pcEdit)) {
                        Skin.ring(canvas, p, pcSw[k]);
                    }
                }
            }
            help(getString(R.string.pc_hint), 628);
        }

        /** a help text centred at the bottom of a panel(), at most two lines */
        void help(String t, float top) {
            tp.setTypeface(nunito); tp.setColor(Skin.MUTED); tp.setTextAlign(Paint.Align.LEFT);
            float sz = 15 * TS;
            StaticLayout l;
            do {
                tp.setTextSize(sz);
                l = new StaticLayout(t, tp, 1140, Layout.Alignment.ALIGN_CENTER, 1.05f, 0, false);
                sz -= 0.5f;
            } while ((l.getLineCount() > 2 || l.getHeight() > 672 - top) && sz > 9);
            canvas.save(); canvas.translate(70, top + (672 - top - l.getHeight()) / 2); l.draw(canvas); canvas.restore();
        }

        /** Draws a letter of the game's font, point by point. */
        void glyphAt(Paint px, int[] g, float x0, float y0, float sc) {
            for (int y = 0; y < 16; y++) for (int x = 0; x < 12; x++) {
                int c = g[y * 12 + x];
                if (c == 0) continue;
                px.setColor(c);
                canvas.drawRect(x0 + x * sc, y0 + y * sc, x0 + (x + 1) * sc, y0 + (y + 1) * sc, px);
            }
        }

        // ---- Options > Controls / Button mapping ----
        int capture = -1, swallowUp = -1;        // the target waiting for a button; a key whose release is eaten
        String padStatus;
        long bDownAt;
        final float[] axisBase = new float[64];
        final boolean[] axisSeen = new boolean[64];
        final Runnable holdCancel = new Runnable() { public void run() {
            if (capture >= 0 && bDownAt != 0) { swallowUp = KeyEvent.KEYCODE_BUTTON_B; endCapture(null); }
        } };

        /** Words used to name the buttons of a controller. */
        String[] padWords() { return new String[]{getString(R.string.pad_dpad) + " ", getString(R.string.pad_axis) + " ", getString(R.string.pad_none)}; }
        /** Waits for the button that the player wants for an action. */
        void startCapture(int t) {
            capture = t; bDownAt = 0; padStatus = null;
            java.util.Arrays.fill(axisSeen, false);
            invalidate();
        }
        /* s: the source to bind ("k103", "a18+"), null: cancelled.  A source another target had moves there from it:
           that target gets this one's old first source instead (a swap), so no button does two things by accident */
        void endCapture(String s) {
            int t = capture;
            capture = -1; bDownAt = 0;
            removeCallbacks(holdCancel);
            String[] names = getResources().getStringArray(R.array.pad_names);
            if (s == null || t < 0) { padStatus = getString(R.string.pad_cancelled); invalidate(); return; }
            PadMap pm = new PadMap(prefs.getString("padmap", ""));
            String old = pm.src[t].length > 0 ? pm.src[t][0] : null;
            for (int u = 0; u < PadMap.NAMES.length; u++) {
                if (u == t) continue;
                List<String> l = new ArrayList<>();
                boolean had = false;
                for (String x : pm.src[u]) { if (x.equals(s)) { had = true; if (old != null && !l.contains(old)) l.add(old); } else l.add(x); }
                if (had) pm.src[u] = l.toArray(new String[0]);
            }
            pm.src[t] = new String[]{s};
            prefs.edit().putString("padmap", pm.save()).apply();
            padStatus = getString(R.string.pad_bound, t < names.length ? names[t] : PadMap.NAMES[t], PadMap.srcName(s, padWords()));
            invalidate();
        }
        /* a key while waiting: a controller button binds (B: on release, unless held 1 s = cancel); Esc / the
           system back cancel */
        boolean captureKey(int code, KeyEvent e, boolean down) {
            if (capture < 0) { if (!down && code == swallowUp) { swallowUp = -1; return true; } return false; }
            boolean pad = PadMap.fromController(e.getDevice(), e.getSource());
            if (down && e.getRepeatCount() > 0) return true;
            if (code == KeyEvent.KEYCODE_ESCAPE || (code == KeyEvent.KEYCODE_BACK && !pad)) { if (down) { swallowUp = code; endCapture(null); } return true; }
            if (PadMap.systemKey(code) || !pad) return false;
            if (code == KeyEvent.KEYCODE_BUTTON_B) {
                if (down) { bDownAt = android.os.SystemClock.uptimeMillis(); postDelayed(holdCancel, 1000); }
                else if (bDownAt != 0) endCapture("k" + code);
                return true;
            }
            if (down) { swallowUp = code; endCapture("k" + code); }
            return true;
        }
        /* an axis while waiting: moved past half way from where it rested binds that direction */
        boolean captureMotion(MotionEvent e) {
            if ((e.getSource() & android.view.InputDevice.SOURCE_JOYSTICK) != android.view.InputDevice.SOURCE_JOYSTICK || e.getDevice() == null) return false;
            for (android.view.InputDevice.MotionRange r : e.getDevice().getMotionRanges()) {
                int a = r.getAxis();
                if (a < 0 || a >= axisBase.length) continue;
                float v = e.getAxisValue(a);
                if (!axisSeen[a]) { axisSeen[a] = true; axisBase[a] = Math.abs(v) > 0.5f ? 0 : v; }
                if (Math.abs(v - axisBase[a]) > 0.6f && Math.abs(v) > 0.5f) { endCapture("a" + a + (v > 0 ? "+" : "-")); return true; }
            }
            return true;
        }

        /** Draws the screen that maps the buttons. */
        void drawPadMap() {
            panel(getString(R.string.pad_title));
            float top = 98, bottom = 624, rowH = 46;
            listMax = Math.max(0, items.size() * rowH - (bottom - top));
            if (followFocus)   // keyboard / pad: keep the focused row inside the window
                listScroll = Math.max(focus * rowH - (bottom - top) + rowH, Math.min(listScroll, focus * rowH));
            listScroll = Math.max(0, Math.min(listMax, listScroll));
            float y = top - listScroll;
            canvas.save();
            canvas.clipRect(0, top, 1280, bottom);
            for (int i = 0; i < items.size(); i++) {
                Item it = items.get(i);
                boolean f = i == focus;
                it.r.set(640 - 430, y, 640 + 430, y + rowH - 2);
                if (y + rowH < top + 4 || y > bottom - 4) it.r.set(-1, -1, -1, -1);
                else {
                    p.setStyle(Paint.Style.FILL);
                    if (f) { p.setColor(Skin.WOOD); canvas.drawRect(it.r, p); Skin.box(canvas, p, it.r, Skin.INK, 2.5f); }
                    else { p.setColor(0x90dcbba0); canvas.drawRect(it.r.left + 8, it.r.bottom, it.r.right - 8, it.r.bottom + 2, p); }
                    text(nunito, 19, f ? Skin.GOLD : Skin.INK);
                    if (it.value == null) { p.setTextAlign(Paint.Align.LEFT); drawFit(it.label, it.r.left + 16, it.r, it.r.width() - 60); arrow(it.r.right - 28, it.r.centerY(), 1); }
                    else {   // the button bound, in a white slot
                        it.v1 = it.r.right - 12; it.v0 = it.v1 - 470;
                        p.setTextAlign(Paint.Align.LEFT); drawFit(it.label, it.r.left + 16, it.r, it.v0 - 14 - it.r.left - 16);
                        valueBox(it, f);
                        p.setTextAlign(Paint.Align.CENTER); drawFit(it.value, (it.v0 + it.v1) / 2, it.r, 450);
                    }
                }
                y += rowH;
            }
            canvas.restore();
            if (listMax > 0) {
                float th = (bottom - top) * (bottom - top) / (items.size() * rowH), ty = top + (bottom - top - th) * listScroll / listMax;
                p.setStyle(Paint.Style.FILL);
                p.setColor(0xffeccbb4); canvas.drawRect(1086, top, 1096, bottom, p);
                p.setColor(Skin.WOOD); canvas.drawRect(1086, ty, 1096, ty + th, p);
            }
            help(padStatus != null ? padStatus : getString(R.string.pad_hint), 628);
            if (capture >= 0) {   // the waiting card over the list
                String[] names = getResources().getStringArray(R.array.pad_names);
                p.setStyle(Paint.Style.FILL); p.setColor(0xc0000000);
                canvas.drawRect(0, 0, 1280, 720, p);
                tmp.set(640 - 380, 250, 640 + 380, 470);
                sk.window(canvas, s, tmp);
                titleAt(getString(R.string.pad_press, capture < names.length ? names[capture] : PadMap.NAMES[capture]), 640, 348, 34, 690, Paint.Align.CENTER);
                text(nunito, 18, Skin.INK);
                drawFitAt(getString(R.string.pad_cancel), 640, 402, 690);
            }
        }

        /** t wrapped (never cut) in a centred column 900 wide from top; returns its height */
        /** t from x, its first line's top at top, wrapped to w in the body font at size (before TS) and at most
         *  maxLines lines: a text that needs more is drawn smaller until it fits, never cut; returns its height */
        float wrapLeft(String t, float x, float top, float w, float size, int color, int maxLines) {
            tp.setTypeface(nunito); tp.setColor(color); tp.setTextAlign(Paint.Align.LEFT);
            StaticLayout l = wrapFit(t, w, size * TS, maxLines, 0);
            canvas.save(); canvas.translate(x, top); l.draw(canvas); canvas.restore();
            return l.getHeight();
        }
        /** t in tp, wrapped to w, from size down until it takes at most maxLines lines (and maxH of height, 0 = any) */
        StaticLayout wrapFit(String t, float w, float size, int maxLines, float maxH) {
            String[] words = t.split("\\s+");
            for (float sz = size; ; sz *= 0.94f) {
                tp.setTextSize(sz);
                boolean whole = true;   // (a word is never broken in two)
                for (String wd : words) if (tp.measureText(wd) > w) whole = false;
                if (!whole && sz >= 8) continue;
                @SuppressWarnings("deprecation")
                StaticLayout k = new StaticLayout(t, tp, (int) w, Layout.Alignment.ALIGN_NORMAL, 1.0f, 0, false);
                if ((k.getLineCount() <= maxLines && (maxH <= 0 || k.getHeight() <= maxH)) || sz < 8) return k;
            }
        }
        /** a row's label from x, centred in r's height: on one line, or on two when one line would have to shrink
         *  below 4/5 of its size (the current paint p gives font, size and colour) */
        void drawLabel(String t, float x, RectF r, float maxW) {
            if (maxW <= 0 || p.measureText(t) <= maxW * 1.25f) { drawFit(t, x, r, maxW); return; }
            tp.setTypeface(p.getTypeface()); tp.setColor(p.getColor()); tp.setTextAlign(Paint.Align.LEFT);
            StaticLayout l = wrapFit(t, maxW, p.getTextSize(), 2, r.height() - 4);
            // (two lines only when they come out larger than the one shrunk line would)
            if (l.getLineCount() < 2 || tp.getTextSize() < p.getTextSize() * maxW / p.measureText(t) * 1.15f) { drawFit(t, x, r, maxW); return; }
            canvas.save(); canvas.translate(x, r.centerY() - l.getHeight() / 2f); l.draw(canvas); canvas.restore();
        }

        /** Draws a text on several lines, centred. */
        float wrapped(String t, float top) { return wrapped(t, top, 900); }
        /** Draws a text on several lines of that width, centred. */
        float wrapped(String t, float top, int width) {
            @SuppressWarnings("deprecation")
            StaticLayout l = new StaticLayout(t, tp, width, Layout.Alignment.ALIGN_CENTER, 1.1f, 0, false);
            canvas.save();
            canvas.translate(640 - width / 2f, top);
            l.draw(canvas);
            canvas.restore();
            return l.getHeight();
        }

        /** the progress of an import: a white slot filled with green; phase / % / MB */
        void progressBar(int ph, float top) {
            long done = copied, tot = copyTotal;
            if (ph == UNZIPPING && native7z && nativeOk) { done = nativeUnpackBytes(0); tot = nativeUnpackBytes(1); }
            float frac;
            if (ph == CHECKING || ph == EXTRACTING) frac = nativeOk ? Math.max(0, Math.min(1, nativeCheckProgress() / 1000f)) : 0;   // (UNZIPPING: bytes of the zip)
            else frac = tot > 0 ? Math.min(1f, done / (float) tot) : 0;
            String label = getString(ph == EXTRACTING ? R.string.disc_phase_extract : ph == CHECKING ? R.string.disc_phase_check
                                     : ph == UNZIPPING ? R.string.disc_phase_unzip : R.string.disc_phase_copy);
            text(nunito, 20, Skin.INK);
            p.setTextAlign(Paint.Align.LEFT);
            canvas.drawText(label, 640 - 300, top + 6, p);
            p.setTextAlign(Paint.Align.RIGHT);
            String pct = ph == CHECKING || ph == EXTRACTING || tot > 0 ? Math.round(frac * 100) + " %" : "";
            canvas.drawText(pct, 640 + 300, top + 6, p);
            RectF track = new RectF(640 - 300, top + 20, 640 + 300, top + 50);
            p.setColor(Skin.INPUT); canvas.drawRect(track, p);
            if (frac > 0) {
                float fx = track.left + track.width() * frac;
                p.setColor(Skin.GREEN); canvas.drawRect(track.left, track.top, fx, track.bottom, p);
                p.setColor(0xff6cc23c); canvas.drawRect(track.left, track.top + 2, fx, track.top + 8, p);
            }
            Skin.box(canvas, p, track, Skin.INK, 3);
            text(nunito, 17, Skin.MUTED);
            String mb = ph == EXTRACTING ? extractDetail() : ph == CHECKING ? "SYSTEM.CNF · BOOT (SHA-1)"
                    : tot > 0 ? (done >> 20) + " / " + (tot >> 20) + " MB" : (done >> 20) + " MB";
            canvas.drawText(mb, 640, top + 78, p);
        }

        /** How many files of the disc have been extracted. */
        String extractDetail() {
            int c = nativeOk ? nativeExtractCount() : 0;
            return getString(R.string.disc_extract_files, (c >>> 16) & 0xFFFF, c & 0xFFFF);
        }

        /** the result of an import / a removal: a tinted box as tall as its wrapped text; returns its bottom */
        float resultBox(boolean ok, String msg, float top) {
            tp.setTypeface(nunito); tp.setTextAlign(Paint.Align.LEFT); tp.setTextSize(18 * TS); tp.setColor(ok ? 0xff1f4a0c : 0xff7a1812);
            @SuppressWarnings("deprecation")
            StaticLayout l = new StaticLayout((ok ? "✓  " : "✗  ") + msg, tp, 680, Layout.Alignment.ALIGN_CENTER, 1.05f, 0, false);
            tmp.set(640 - 370, top, 640 + 370, top + Math.max(64, l.getHeight() + 28));
            p.setStyle(Paint.Style.FILL);
            p.setColor(ok ? 0xffdff0c8 : 0xffffd9d0);
            canvas.drawRect(tmp, p);
            Skin.box(canvas, p, tmp, ok ? Skin.OK : Skin.BAD, 2.5f);
            float bottom = tmp.bottom;
            canvas.save();
            canvas.translate(640 - 340, tmp.centerY() - l.getHeight() / 2f);
            l.draw(canvas);
            canvas.restore();
            return bottom;
        }

        /* the crash card / the last log: title, the last 40 lines (monospace), the four buttons in a row */
        void drawLog() {
            boolean crash = screen == CRASH;
            panel(getString(crash ? R.string.crash_title : R.string.log_title));
            tp.setTypeface(nunito); tp.setTextAlign(Paint.Align.LEFT); tp.setTextSize(15 * TS); tp.setColor(Skin.MUTED);
            float ltop = crash ? 94 + wrapped(getString(R.string.crash_hint), 88, 1100) : 98;
            tmp.set(52, ltop, 1228, 602);
            p.setStyle(Paint.Style.FILL); p.setColor(0xff221a16);
            canvas.drawRect(tmp, p);
            Skin.box(canvas, p, tmp, Skin.INK, 3);
            p.setTypeface(Typeface.MONOSPACE); p.setTextSize(11.5f * TS); p.setTextAlign(Paint.Align.LEFT); p.setLetterSpacing(0);
            canvas.save();
            canvas.clipRect(tmp.left + 8, tmp.top + 4, tmp.right - 8, tmp.bottom - 4);
            if (logLines.isEmpty()) { p.setColor(Color.WHITE); canvas.drawText(getString(R.string.log_none), 68, ltop + 30, p); }
            float ly = ltop + 17;
            int skip = Math.max(0, logLines.size() - (int) ((602 - 8 - ltop - 13) / 14f));   // (the last lines are the ones that matter)
            for (String l : logLines.subList(skip, logLines.size())) {
                boolean bad = l.contains("FATAL") || l.contains("FAILED") || l.contains("signal") || l.contains("EXCEPTION") || l.contains("blocked");
                p.setColor(bad ? 0xffff8a8a : 0xffe8f0e0);
                canvas.drawText(l, 64, ly, p);
                ly += 14;
            }
            canvas.restore();
            float bw = 270, gap = 16, x = 640 - (items.size() * bw + (items.size() - 1) * gap) / 2;
            for (int i = 0; i < items.size(); i++) {
                Item it = items.get(i);
                boolean f = i == focus;
                it.r.set(x, 616, x + bw, 668);
                button(it, f, 20, false);
                x += bw + gap;
            }
        }

        /** the Disc screen: the selected game (its status, where its data came from) or, while adding a disc, the file
         *  being added; the help; the progress / result; the buttons.  One column: each block is wrapped (never cut) and
         *  starts below the previous one, the buttons below them all (closer together when the column is long). */
        void drawDisc() {
            Library.Game g = adding ? null : game();
            panel(adding ? getString(R.string.lib_add) : g != null && g.ver != null ? versionName(g.ver) : getString(R.string.disc));
            float y = 104;
            if (adding) {   // the file being added (its name: the error below belongs to it, not to the selected game)
                String nm = addName;
                String t = nm != null ? getString(R.string.disc_adding, nm) : getString(R.string.lib_add_sub);
                tp.setTypeface(nunito); tp.setTextAlign(Paint.Align.LEFT); tp.setTextSize(19 * TS); tp.setColor(Skin.INK);
                @SuppressWarnings("deprecation")
                StaticLayout l = new StaticLayout(t, tp, 860, Layout.Alignment.ALIGN_CENTER, 1.05f, 0, false);
                tmp.set(640 - 450, y, 640 + 450, y + Math.max(40, l.getHeight() + 14));
                p.setStyle(Paint.Style.FILL); p.setColor(Skin.INPUT); canvas.drawRect(tmp, p);
                Skin.box(canvas, p, tmp, Skin.LINE, 2.5f);
                canvas.save(); canvas.translate(640 - 430, tmp.centerY() - l.getHeight() / 2f); l.draw(canvas); canvas.restore();
                y = tmp.bottom + 12;
            } else {
                File disc = discFile();
                boolean ok = g != null && okOf(g);
                String head = g == null ? getString(R.string.disc_missing) : statusOf(g) + "  ·  " + g.serial;
                tmp.set(640 - 300, y, 640 + 300, y + 40);
                p.setStyle(Paint.Style.FILL); p.setColor(Skin.INPUT); canvas.drawRect(tmp, p);
                Skin.box(canvas, p, tmp, Skin.LINE, 2.5f);
                text(nunito, 19, ok ? Skin.OK : Skin.BAD);
                drawFit((ok ? "✓  " : "✗  ") + head, 640, tmp, tmp.width() - 30);
                y = tmp.bottom + 10;
                tp.setTypeface(nunito); tp.setTextAlign(Paint.Align.LEFT);
                tp.setTextSize(14 * TS); tp.setColor(Skin.MUTED);
                if (g != null && dataReady()) y += wrapped(getString(R.string.disc_data, g.name == null || g.name.isEmpty() ? "?" : g.name, g.info == null ? "" : g.info), y, 1060) + 12;
                else if (disc != null) y += wrapped(getString(R.string.disc_path, disc.getAbsolutePath()), y, 1060) + 12;
            }
            tp.setTypeface(nunito); tp.setTextAlign(Paint.Align.LEFT);
            tp.setTextSize(16 * TS); tp.setColor(Skin.INK);
            y += wrapped(getString(R.string.disc_howto), y, 1000) + 16;
            int ph = phase;
            if (ph != IDLE) { progressBar(ph, y + 18); y += 110; postInvalidateDelayed(100); }   // ~10 Hz while busy
            else if (result != 0 && importStatus != null) y = resultBox(result > 0, importStatus, y) + 14;
            else if (importStatus != null) { tp.setColor(Skin.INK); tp.setTextSize(18 * TS); y += wrapped(importStatus, y) + 14; }
            if (confirmWipe) { tp.setColor(Skin.BAD); tp.setTextSize(18 * TS); y += wrapped(getString(R.string.disc_wipe_confirm), y) + 14; }
            // the buttons: from y (at least 384 as before), the spacing shrinks to fit above the bottom edge
            int n = items.size();
            float top = Math.max(y + 6, n > 2 ? 384 : 400), bh = n > 2 ? 52 : 58, step = bh + 19;
            if (n > 0 && top + (n - 1) * step + bh > 672) { step = Math.max(bh + 6, (672 - top - bh) / Math.max(1, n - 1)); if (top + (n - 1) * step + bh > 672) top = 672 - (n - 1) * step - bh; }
            for (int i = 0; i < n; i++) {
                Item it = items.get(i);
                boolean f = i == focus;
                it.r.set(640 - 260, top + i * step, 640 + 260, top + i * step + bh);
                if (it.value == null) { button(it, f, 21, false); continue; }
                Skin.button(canvas, p, it.r, false, false, f);
                text(nunito, 21, f ? Skin.GOLD : Skin.PAPER);
                p.setTextAlign(Paint.Align.RIGHT); canvas.drawText("‹  " + it.value + "  ›", it.r.right - 26, midBase(it.r), p);
                float vw = p.measureText("‹  " + it.value + "  ›");
                p.setTextAlign(Paint.Align.LEFT); drawFit(it.label, it.r.left + 26, it.r, it.r.width() - 66 - vw);
            }
        }
    }
}
