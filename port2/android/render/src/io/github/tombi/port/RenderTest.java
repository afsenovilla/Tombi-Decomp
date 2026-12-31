package io.github.tombi.port;

import android.app.Application;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.view.MotionEvent;
import android.view.View;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.Robolectric;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Config;
import org.robolectric.annotation.GraphicsMode;
import org.robolectric.android.controller.ActivityController;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/** Renders the launcher's screens (the real LauncherActivity code, Robolectric native graphics = Android's Skia) to
 *  PNGs at the AYN Thor's top screen size, and checks the library's migration, key / touch navigation and the
 *  arguments per version (printed).  port2/android/render/render.py runs it: -Dout=DIR, -Dpal=FS -Dusa=FS (folders
 *  with SYSTEM/ of the player's own discs: the logos are cut from them as on the device; without them the cards show
 *  the names), -Djp=IMAGE (the Japanese disc image: its logo read from it, Library.logoFromImage), -Duilang=N (LauncherActivity.UI_LANGS index, 2 = es). */
@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34, qualifiers = "w1920dp-h1080dp-land-mdpi")
@GraphicsMode(GraphicsMode.Mode.NATIVE)
public class RenderTest {
    static int W = 1920, H = 1080;   // --size WxH of render.py: another screen shape (a phone: 2400x1080)
    static {
        String z = System.getProperty("size");
        if (z != null) { W = Integer.parseInt(z.split("x")[0]); H = Integer.parseInt(z.split("x")[1]); }
    }

    /** Copies a file. */
    static void copy(File a, File b) throws Exception {
        b.getParentFile().mkdirs();
        try (InputStream in = new FileInputStream(a); OutputStream o = new FileOutputStream(b)) {
            byte[] buf = new byte[1 << 16]; int n;
            while ((n = in.read(buf)) > 0) o.write(buf, 0, n);
        }
    }
    /** an extracted game: its manifest and, from fs, the files of its logo, title screen and menu pictures */
    static void game(Application app, String id, String fs, String ver) throws Exception {
        File d = new File(new File(new File(app.getFilesDir(), "games"), id), "data");
        d.mkdirs();
        try (OutputStream o = new FileOutputStream(new File(d, "manifest.txt"))) { o.write("tombi-data 1\n".getBytes()); }
        Library.Version v = Library.byKey(ver);
        if (fs == null) return;
        java.util.List<String> l = new java.util.ArrayList<>(java.util.Arrays.asList(v.logoPage, v.logoClut, v.logoOvl, v.landPage, v.landClut, Skin.source(v).clut));
        l.addAll(java.util.Arrays.asList(Skin.source(v).pages));
        for (String f : l) if (new File(fs, f).isFile()) copy(new File(fs, f), new File(d, f));
    }
    /** Writes a text file for the test. */
    static void put(java.io.File root, String rel, String text) throws Exception {
        java.io.File f = new java.io.File(root, rel);
        f.getParentFile().mkdirs();
        try (java.io.FileOutputStream o = new java.io.FileOutputStream(f)) { o.write(text.getBytes("UTF-8")); }
    }
    /** Puts the focus on the row of the shaders. */
    static void focusShader(LauncherActivity a) {
        for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.sh_row).equals(a.view.items.get(i).label)) { a.view.focus = i; break; }
    }
    /** a shot of the Filters page once the focused preset's preview is drawn (by its worker thread, as on the device) */
    static void prevShot(LauncherActivity a, String name) throws Exception {
        LauncherActivity.Item fi = a.view.items.get(a.view.focus);
        String c = fi.shader != null ? fi.shader : a.shaderChoice();
        a.shPreview(c);
        java.io.File f = new java.io.File(ShaderPreview.dir(a.getFilesDir()), a.shPrevKey(c) + ".png");
        long t0 = System.currentTimeMillis();
        while (!f.isFile() && !a.shPrevBad.contains(a.shPrevKey(c)) && System.currentTimeMillis() - t0 < 180000) Thread.sleep(100);
        System.out.println("preview " + c + ": " + (f.isFile() ? "drawn" : "failed") + " in " + (System.currentTimeMillis() - t0) + " ms");
        shot(a, name);
    }
    /** Draws the launcher and saves the picture. */
    static void shot(LauncherActivity a, String name) throws Exception {
        Bitmap b = draw(a);
        File out = new File(System.getProperty("out"), name + ".png");
        try (OutputStream o = new FileOutputStream(out)) { b.compress(Bitmap.CompressFormat.PNG, 100, o); }
        System.out.println("wrote " + out);
    }
    /** one frame of the launcher (and its dialog, when one is up) at W x H */
    static Bitmap draw(LauncherActivity a) {
        View v = a.view;
        v.measure(View.MeasureSpec.makeMeasureSpec(W, View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(H, View.MeasureSpec.EXACTLY));
        v.layout(0, 0, W, H);
        Bitmap b = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(b);
        v.draw(c);
        v.draw(c);    // twice: the spatial navigation's rectangles come from the previous frame
        if (a.dlg != null && a.dlg.showing()) {
            a.dlg.measure(View.MeasureSpec.makeMeasureSpec(W, View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(H, View.MeasureSpec.EXACTLY));
            a.dlg.layout(0, 0, W, H);
            a.dlg.draw(c);
        }
        return b;
    }
    /** Finds the row of the Play button. */
    static int indexOfPlay(LauncherActivity a) {
        a.view.build();
        for (int i = 0; i < a.view.items.size(); i++) if (a.view.items.get(i).primary) return i;
        return 0;
    }

    /** the screens outside the tabs: button mapping (waiting for a button too), custom buttons, a colour, the log, a
     *  dialog, an import running / failed, "Delete data", the touch controls' editor */
    @Test
    public void screens() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).putString("games", "sces01331").putString("game", "sces01331")
            .putString("g.sces01331.ver", "pal").putString("g.sces01331.serial", "SCES-01331").putString("g.sces01331.name", "Tombi! (Europe) (En,Es,Pt,Sv,Da).bin")
            .putString("g.sces01331.info", "1108 files, 209358 sectors (2352-byte source sectors), main0 bec8dc5f").commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        for (int i = 0; i < 60; i++) CrashLog.append(app, "launcher: line " + i + (i % 9 == 0 ? " FAILED: an example of a line that is marked" : " of the log, as long as they usually are: --lang 5 --zoom-out 64"));
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        a.view.focus = indexOfPlay(a);
        shot(a, "scr_one_game");
        a.view.setScreen(LauncherActivity.LauncherView.PADMAP); a.view.focus = 2;
        shot(a, "scr_padmap");
        a.view.startCapture(11);
        shot(a, "scr_padmap_wait");
        a.view.endCapture(null);
        a.view.setScreen(LauncherActivity.LauncherView.CUSTOM); a.view.focus = 3;
        shot(a, "scr_custom");
        a.view.pcEdit = 3; a.view.setScreen(LauncherActivity.LauncherView.COLOR); a.view.focus = 1;
        shot(a, "scr_color");
        a.view.setScreen(LauncherActivity.LauncherView.LOG);
        shot(a, "scr_log");
        a.view.setScreen(LauncherActivity.LauncherView.CRASH);
        shot(a, "scr_crash");
        a.view.setScreen(LauncherActivity.LauncherView.DISC); a.view.confirmWipe = true;
        shot(a, "scr_wipe");
        a.view.confirmWipe = false; a.adding = true; a.addName = "Tomba! (USA).zip"; a.phase = LauncherActivity.COPYING; a.copied = 120L << 20; a.copyTotal = 190L << 20;
        shot(a, "scr_import");
        a.phase = LauncherActivity.IDLE; a.result = -1; a.importStatus = a.getString(R.string.disc_zip_files, "Tomba! (USA).zip", "SYSTEM.CNF, SCUS_942.36, SYSTEM/...");
        shot(a, "scr_import_failed");
        a.adding = false; a.result = 0; a.importStatus = null;
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        a.dialog(a.getString(R.string.save_import), a.getString(R.string.save_import_confirm), new String[]{a.getString(R.string.save_import_go), a.getString(R.string.cancel)}, new Runnable[]{null, null}, 1);
        shot(a, "scr_dialog");
        a.dialog(a.getString(R.string.save_import), a.getString(R.string.save_import_confirm), new String[]{a.getString(R.string.save_replace), a.getString(R.string.save_new_slot), a.getString(R.string.cancel)}, new Runnable[]{null, null, null}, 1);
        shot(a, "scr_dialog3");
        c.pause().stop().destroy();
        prefs.edit().putInt("touch", 1).commit();
        TouchEditActivity e = Robolectric.buildActivity(TouchEditActivity.class).setup().get();
        View v = ((android.view.ViewGroup) e.findViewById(android.R.id.content)).getChildAt(0);
        v.measure(View.MeasureSpec.makeMeasureSpec(W, View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(H, View.MeasureSpec.EXACTLY));
        v.layout(0, 0, W, H);
        Bitmap b = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        v.draw(new Canvas(b));
        try (OutputStream o = new FileOutputStream(new File(System.getProperty("out"), "scr_touchedit.png"))) { b.compress(Bitmap.CompressFormat.PNG, 100, o); }
    }

    /** the launcher's pictures (Skin.java): the checksum of the drawn set, the same as tools/launcher_skin.py's
     *  (tools/test_launcher_skin.py DRAWN), and of the sets cut from the discs given (python3 tools/launcher_skin.py) */
    @Test
    public void skin() throws Exception {
        String drawn = Skin.checksum(Skin.fallback());
        System.out.println("skin drawn " + drawn);
        for (String k : new String[]{"pal", "usa"}) {
            final String fs = System.getProperty(k);
            if (fs == null) continue;
            java.util.Map<String, Skin.Pic> m = Skin.cut(new Skin.Files() { public byte[] read(String n) { return Library.readAll(new File(fs, n), 4 << 20); } }, Library.byKey(k));
            System.out.println("skin " + k + " " + (m == null ? "none" : Skin.checksum(m)));
        }
        org.junit.Assert.assertEquals("b58823fd80037240540aae979646a340c88a2441", drawn);
    }

    /** an install from before the library (files/data of the PAL disc) becomes the PAL entry; the keys move between
     *  the cards and the selection follows; the arguments name the version's library */
    @Test
    public void migrateAndKeys() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        File old = new File(app.getFilesDir(), "data");
        old.mkdirs();
        try (OutputStream o = new FileOutputStream(new File(old, "manifest.txt"))) { o.write("tombi-data 1\nsectors 1\nmain0_sha1 bec8\n".getBytes()); }
        try (OutputStream o = new FileOutputStream(new File(old, "SYSTEM.CNF"))) { o.write("BOOT = cdrom:\\SCES_013.31;1\r\nTCB = 4\r\n".getBytes()); }
        String pal = System.getProperty("pal");
        if (pal != null) for (String f : new String[]{"SYSTEM/A00202.000", "SYSTEM/A00203.000", "SYSTEM/O0PTSUB0.BIN"})
            copy(new File(pal, f), new File(old, f));
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putString("disc_name", "Tombi.bin").putString("disc_info", "old info").putBoolean("disc_ok", true).commit();
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        System.out.println("migrate: games=" + prefs.getString("games", "") + " game=" + prefs.getString("game", "")
            + " old data gone=" + !old.exists() + " new manifest=" + new File(app.getFilesDir(), "games/sces01331/data/manifest.txt").isFile()
            + " name=" + prefs.getString("g.sces01331.name", "") + " disc_name left=" + prefs.contains("disc_name"));
        System.out.println("args PAL: " + java.util.Arrays.toString(a.buildArgs()));
        // a USA entry too
        game(app, "scus94236", System.getProperty("usa"), "usa");
        prefs.edit().putString("games", "sces01331,scus94236").putString("g.scus94236.ver", "usa").putString("g.scus94236.serial", "SCUS-94236").commit();
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        draw(a);
        System.out.println("focus " + a.view.focus + " (" + a.view.items.get(a.view.focus).label + ")");
        int[] keys = {android.view.KeyEvent.KEYCODE_DPAD_LEFT, android.view.KeyEvent.KEYCODE_DPAD_UP, android.view.KeyEvent.KEYCODE_DPAD_UP,
                      android.view.KeyEvent.KEYCODE_DPAD_DOWN, android.view.KeyEvent.KEYCODE_DPAD_RIGHT, android.view.KeyEvent.KEYCODE_DPAD_UP,
                      android.view.KeyEvent.KEYCODE_DPAD_UP, android.view.KeyEvent.KEYCODE_DPAD_UP, android.view.KeyEvent.KEYCODE_DPAD_UP, android.view.KeyEvent.KEYCODE_DPAD_DOWN};
        for (int k : keys) {
            a.view.key(k);
            draw(a);
            System.out.println("key " + android.view.KeyEvent.keyCodeToString(k) + " -> focus " + a.view.focus + " (" + a.view.items.get(a.view.focus).label
                + "), selected " + a.game().id);
        }
        // a page: down through its rows (past the ones scrolled out), the last one and the first one lead to the open tab;
        // R1 and a touch on the L1 / R1 signs change the page
        a.view.openPage(LauncherActivity.LauncherView.PG_IMAGE);
        draw(a);
        StringBuilder path = new StringBuilder();
        for (int k = 0; k < a.view.items.size() - a.view.railCount() + 1; k++) {
            path.append(' ').append(a.view.focus);
            a.view.key(android.view.KeyEvent.KEYCODE_DPAD_DOWN); draw(a);
        }
        System.out.println("page rows down:" + path + ", scroll " + a.view.listScroll + "; up from the first: ");
        a.view.openPage(LauncherActivity.LauncherView.PG_IMAGE); draw(a);
        a.view.key(android.view.KeyEvent.KEYCODE_DPAD_UP); draw(a);
        System.out.println("  tab " + a.view.items.get(a.view.focus).label);
        a.view.key(android.view.KeyEvent.KEYCODE_DPAD_RIGHT); draw(a);
        System.out.println("  right: tab " + a.view.items.get(a.view.focus).label);
        a.view.key(android.view.KeyEvent.KEYCODE_BUTTON_R1); draw(a);
        System.out.println("  R1: page " + a.view.page);
        for (android.graphics.RectF sg : new android.graphics.RectF[]{a.view.signL, a.view.signL, a.view.signR}) {
            float x = a.view.ox + sg.centerX() * a.view.s, y = a.view.oy + sg.centerY() * a.view.s;
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 0, android.view.MotionEvent.ACTION_DOWN, x, y, 0));
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 10, android.view.MotionEvent.ACTION_UP, x, y, 0));
            draw(a);
            System.out.println("  sign: page " + a.view.page);
        }
        a.view.openPage(LauncherActivity.LauncherView.PG_PLAY);
        // touch: a tap on the other card selects it only; a second tap starts the game with its library
        prefs.edit().putString("game", "sces01331").commit();
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        draw(a);
        android.graphics.RectF r = a.view.items.get(a.view.railCount() + 1).r;   // the USA card (after the rail's icons)
        float sc = a.view.s;
        for (int t = 0; t < 2; t++) {
            float x = a.view.ox + r.centerX() * sc, y = a.view.oy + r.centerY() * sc;
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 0, android.view.MotionEvent.ACTION_DOWN, x, y, 0));
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 10, android.view.MotionEvent.ACTION_UP, x, y, 0));
            draw(a);
            android.content.Intent in = org.robolectric.Shadows.shadowOf(app).getNextStartedActivity();
            System.out.println("tap " + t + ": selected " + a.game().id + ", started " + (in == null ? "nothing" : java.util.Arrays.toString(in.getStringArrayExtra(TombiActivity.EXTRA_ARGS))));
        }
        prefs.edit().putString("game", "scus94236").commit();
        System.out.println("args USA: " + java.util.Arrays.toString(a.buildArgs()));
        // a PAL Rev 0 entry (Steam's t_data_e.car, docs/REV0.md): the PAL options, its own library and card folder
        game(app, "sces01330rev0", System.getProperty("pal"), "rev0");
        prefs.edit().putString("games", "sces01331,scus94236,sces01330rev0").putString("g.sces01330rev0.ver", "rev0")
            .putString("g.sces01330rev0.serial", "SCES-01330 Rev 0").putString("game", "sces01330rev0").commit();
        System.out.println("args Rev 0: " + java.util.Arrays.toString(a.buildArgs()) + " lib " + a.game().ver.lib
            + " palFamily " + a.game().ver.palFamily());
        prefs.edit().putString("games", "sces01331,scus94236").putString("game", "scus94236").commit();
        System.out.println("logo PAL " + (Library.logo(a.lib.get("sces01331")) != null) + ", USA " + (Library.logo(a.lib.get("scus94236")) != null));
        a.removeGame();
        System.out.println("after remove: games=" + prefs.getString("games", "") + " dir gone=" + !new File(app.getFilesDir(), "games/scus94236").exists() + " status=" + a.importStatus);
        c.pause().stop().destroy();
    }

    /** "Add game" with real picked files (-Ddiscs=DIR: each file of DIR in name order, as a file:// document; the
     *  disc check is the real disccheck.c when render.py could build it for the PC, see --native): the result, the
     *  library and the Disc screen after each.  Without -Ddiscs only the add screens (picking, unzipping) are drawn. */
    @Test
    public void addFlow() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).commit();
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        System.out.println("native disc check: " + LauncherActivity.nativeOk);
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        a.view.setScreen(LauncherActivity.LauncherView.DISC); a.addFromLib = true; a.pickDisc();
        shot(a, "add_0_picking");
        a.addName = "Tomba! (USA).zip"; a.phase = LauncherActivity.UNZIPPING; a.copied = 120L << 20; a.copyTotal = 190L << 20;
        shot(a, "add_0_unzipping");
        a.phase = LauncherActivity.IDLE;
        String dir = System.getProperty("discs");
        File[] picks = dir == null ? new File[0] : new File(dir).listFiles();
        if (picks == null) picks = new File[0];
        java.util.Arrays.sort(picks);
        for (File f : picks) {
            a.view.setScreen(LauncherActivity.LauncherView.MAIN);
            a.view.setScreen(LauncherActivity.LauncherView.DISC); a.addFromLib = true; a.pickDisc();
            long t0 = System.currentTimeMillis();
            a.importDisc(java.util.Collections.singletonList(android.net.Uri.fromFile(f)));
            Library.Game g = a.game();
            String man = g == null ? null : Library.readSmall(new File(g.data(), "manifest.txt"));
            String mserial = null, msrc = null;
            if (man != null) for (String l : man.split("\n")) { if (l.startsWith("serial ")) mserial = l.substring(7); if (l.startsWith("source ")) msrc = l.substring(7); }
            String[] left = new File(a.getCacheDir(), "import").list();
            System.out.println("ADD " + f.getName() + " (" + (System.currentTimeMillis() - t0) / 1000 + " s): result " + a.result + ", adding " + a.adding
                + ", status: " + a.importStatus + "\n    games " + prefs.getString("games", "") + ", selected " + (g == null ? "-" : g.id + " name=" + g.name)
                + ", manifest serial " + mserial + " source " + msrc + ", logo.png " + (g != null && g.logoFile().isFile()) + ", cache left " + (left == null ? "none" : java.util.Arrays.toString(left)));
            a.view.focus = 0;
            shot(a, "add_" + f.getName().replaceAll("[^A-Za-z0-9]+", "_"));
        }
        if (picks.length > 0) {
            a.view.setScreen(LauncherActivity.LauncherView.MAIN);
            a.view.focus = indexOfPlay(a);
            shot(a, "add_lib_after");
        }
        c.pause().stop().destroy();
    }

    /** Extras > the port's own title logo (--rewilded-logo): off by default, passed when it is on, its help line */
    @Test
    public void rewilded() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).putString("games", "sces01331")
            .putString("g.sces01331.ver", "pal").putString("game", "sces01331").commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        LauncherActivity a = Robolectric.buildActivity(LauncherActivity.class).setup().get();
        System.out.println("--rewilded-logo, off: " + java.util.Arrays.asList(a.buildArgs()).contains("--rewilded-logo"));
        prefs.edit().putBoolean("rewilded", true).commit();
        System.out.println("--rewilded-logo, on: " + java.util.Arrays.asList(a.buildArgs()).contains("--rewilded-logo"));
        a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.opt_rewilded).equals(a.view.items.get(i).label)) a.view.focus = i;
        shot(a, "rewilded");
        for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.opt_inflives).equals(a.view.items.get(i).label)) a.view.focus = i;
        shot(a, "extras_cheats");   // (the page's other sections)
    }
    /** Picture > Zoom out: its help line (the few rooms that keep black bars), in every launcher language */
    @Test
    public void zoomHint() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putString("games", "sces01331").putString("g.sces01331.ver", "pal").putString("game", "sces01331").commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        for (int l = 1; l <= 12; l++) {
            prefs.edit().putInt("uilang", l).commit();
            LauncherActivity a = Robolectric.buildActivity(LauncherActivity.class).setup().get();
            a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(LauncherActivity.LauncherView.PG_IMAGE);
            for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.opt_zoom).equals(a.view.items.get(i).label)) a.view.focus = i;
            shot(a, "zoom_hint_" + l);
        }
    }
    /** Which 3D model options the launcher sends to the game. */
    static String models(LauncherActivity a) {
        String r = "";
        for (String o : new String[]{"--tomba3d", "--pigs3d", "--birds3d"}) if (java.util.Arrays.asList(a.buildArgs()).contains(o)) r += " " + o;
        return r;
    }
    /** presses the switch of Tombi! 2's 3D models (there is one) */
    static void flip(LauncherActivity a) {
        int n = 0;
        for (LauncherActivity.Item it : new java.util.ArrayList<>(a.view.items)) if (a.getString(R.string.opt_models3d).equals(it.label)) { it.adj.by(1); n++; }
        if (n != 1) throw new AssertionError(n + " switches");
    }
    /** Extras > the Tombi! 2 disc of --tomba3d, --pigs3d and --birds3d (-Ddiscs = a folder with its image): picked, checked, passed to the game */
    @Test
    public void tomba3d() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).putString("games", "sces01331")
            .putString("g.sces01331.ver", "pal").putString("game", "sces01331").commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        shot(a, "tomba3d_before");
        System.out.println("before: " + java.util.Arrays.asList(a.buildArgs()).contains("--tomba3d"));
        for (File f : new File(System.getProperty("discs")).listFiles()) {
            a.wingsImport(android.net.Uri.fromFile(f), LauncherActivity.TOMBA2);
            org.robolectric.shadows.ShadowLooper.idleMainLooper();
            java.util.List<String> l = java.util.Arrays.asList(a.buildArgs());
            int i = l.indexOf("--tomba3d");
            System.out.println(f.getName() + ": " + a.wingsValue(LauncherActivity.TOMBA2) + ", " + (i < 0 ? "no --tomba3d" : l.subList(i, i + 2)) + (l.contains("--pigs3d") ? ", --pigs3d" : ", no --pigs3d") + (l.contains("--birds3d") ? ", --birds3d" : ", no --birds3d"));
        }
        a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.opt_models3d).equals(a.view.items.get(i).label)) a.view.focus = i;
        shot(a, "tomba3d_after");
        // the switches of up to 0.9.18b, one per model: any of them on = the one switch on
        for (String was : new String[]{"tomba3d", "pigs3d", "birds3d", ""}) {
            prefs.edit().remove("models3d").putBoolean("tomba3d", false).putBoolean("pigs3d", false).putBoolean("birds3d", false).commit();
            if (!was.isEmpty()) prefs.edit().putBoolean(was, true).commit();
            System.out.println("old switch \"" + was + "\" on: " + models(a));
            if (!models(a).equals(was.isEmpty() ? "" : " --tomba3d --pigs3d --birds3d")) throw new AssertionError(was);
        }
        // the switch: off, and on again
        prefs.edit().putBoolean("birds3d", true).commit();
        for (String want : new String[]{"", " --tomba3d --pigs3d --birds3d"}) {
            a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
            flip(a);
            if (!models(a).equals(want)) throw new AssertionError("switch:" + models(a));
        }
        // a folder from before the Kokka bird: the disc's row says so; the switch, the button and picking the disc bring its file
        File bird = new File(a.wingsDir(LauncherActivity.TOMBA2), "BIN/A04.BIN");
        String uri = prefs.getString("wings_uri2", null);
        if (!bird.delete()) throw new AssertionError("no BIN/A04.BIN");
        a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        shot(a, "tomba3d_again");
        if (!models(a).equals(" --tomba3d --pigs3d")) throw new AssertionError("old folder:" + models(a));
        while (org.robolectric.Shadows.shadowOf(a).getNextStartedActivity() != null) { }
        prefs.edit().putBoolean("models3d", false).remove("wings_uri2").commit();   // (picked by a version that did not remember it)
        a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        flip(a);
        if (org.robolectric.Shadows.shadowOf(a).getNextStartedActivity() == null) throw new AssertionError("the switch does not ask for the disc");
        prefs.edit().putBoolean("models3d", false).putString("wings_uri2", "file:///gone.img").commit();
        LauncherActivity.Item up = null;
        a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        for (LauncherActivity.Item it : a.view.items) if (a.getString(R.string.models3d_update).equals(it.label)) up = it;
        up.act.run();
        if (org.robolectric.Shadows.shadowOf(a).getNextStartedActivity() == null) throw new AssertionError("no picker");
        prefs.edit().putString("wings_uri2", uri).commit();
        up.act.run();
        for (int i = 0; i < 600 && a.wingsStatus[LauncherActivity.TOMBA2] != null; i++) Thread.sleep(100);
        System.out.println("button:" + models(a));
        if (!bird.isFile() || !models(a).equals(" --tomba3d --pigs3d --birds3d")) throw new AssertionError("button");
        prefs.edit().putBoolean("models3d", false).commit();
        bird.delete();
        for (File f : new File(System.getProperty("discs")).listFiles()) a.wingsImport(android.net.Uri.fromFile(f), LauncherActivity.TOMBA2);
        org.robolectric.shadows.ShadowLooper.idleMainLooper();
        System.out.println("picked again:" + models(a));
        if (!models(a).equals(" --tomba3d --pigs3d --birds3d")) throw new AssertionError("picked again");
        c.pause().stop().destroy();
    }

    /** Draws every screen of the launcher and checks what it sends to the game. */
    @Test
    public void render() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        String pal = System.getProperty("pal"), usa = System.getProperty("usa");
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        String lang = System.getProperty("uilang", "2");   // 2 = es (LauncherActivity.UI_LANGS)
        prefs.edit().putInt("uilang", Integer.parseInt(lang)).putInt("lang", 1).commit();

        // 1. the empty library (first start)
        ActivityController<LauncherActivity> c0 = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a0 = c0.get();
        shot(a0, "lib_empty");
        c0.pause().stop().destroy();

        // 2. a library of three discs: PAL (ready), USA (ready), Japan (ready with -Djpready, else recognised without data)
        game(app, "sces01331", pal, "pal");
        game(app, "scus94236", usa, "usa");
        // -Djpready=1: the Japanese game extracted too (its card reads "ready"; its logo from -Djp=IMAGE); without it,
        // recognised but no data yet
        if (System.getProperty("jpready") != null) game(app, "slps01144", null, "jp");
        prefs.edit().putString("games", "sces01331,scus94236,slps01144").putString("game", "sces01331")
            .putString("g.sces01331.ver", "pal").putString("g.sces01331.serial", "SCES-01331").putString("g.sces01331.name", "Tombi! (Europe) (En,Es,Pt,Sv,Da).bin")
            .putString("g.sces01331.info", "1108 files, 209358 sectors (2352-byte source sectors), main0 bec8dc5f…")
            .putString("g.scus94236.ver", "usa").putString("g.scus94236.serial", "SCUS-94236").putString("g.scus94236.name", "Tomba! (USA).chd")
            .putString("g.scus94236.info", "1112 files, 119130 sectors (2352-byte source sectors, chd), SCUS-94236 SCUS_942.36 81cbc79f…")
            .putString("g.slps01144.ver", "jp").putString("g.slps01144.serial", "SLPS-01144").putString("g.slps01144.name", "Ore! Tomba.bin")
            .commit();
        // the Japanese disc is not extracted: its logo comes straight from the image (-Djp=IMAGE), as when it is added
        String jp = System.getProperty("jp");
        if (jp != null) {
            Library lb = new Library(app, prefs);
            System.out.println("menu pictures from the JP image: " + Skin.makeFromImage(lb.get("slps01144"), jp));
            System.out.println("logo from the JP image: " + (Library.logoFromImage(lb.get("slps01144"), jp) != null)
                + " (native " + LauncherActivity.nativeOk + ")");
        }
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        // each card's logo.png as the launcher cached it (to compare with tools/game_library.py --art)
        for (Library.Game g : a.lib.games())
            if (Library.logo(g) != null) copy(g.logoFile(), new File(System.getProperty("out"), "logo_" + g.id + ".png"));
        prefs.edit().putString("game", "sces01331").commit();
        a.view.page = LauncherActivity.LauncherView.PG_PLAY;
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        a.view.focus = indexOfPlay(a);
        shot(a, "lib_pal");
        a.updateVer = "9.9.9"; a.updateUrl = "https://github.com/";   // the update check found a newer release
        a.view.build(); a.view.focus = indexOfPlay(a) + 1;
        shot(a, "lib_pal_update");
        a.updateVer = null; a.view.build(); a.view.focus = indexOfPlay(a);
        prefs.edit().putString("game", "scus94236").commit();
        a.view.focus = a.view.railCount() + 1;   // the USA card focused (and selected)
        shot(a, "lib_usa_focus");
        prefs.edit().putString("game", "slps01144").commit();
        a.view.focus = indexOfPlay(a);
        shot(a, "lib_jp");
        // four discs (PAL SCES-01331 and SCES-01330, USA, Japan): their languages as flags beside the serial
        game(app, "sces01330", pal, "pal");
        prefs.edit().putString("games", "sces01331,sces01330,scus94236,slps01144").putString("g.sces01330.ver", "pal")
            .putString("g.sces01330.serial", "SCES-01330").putString("g.sces01330.name", "Tombi! (Europe) (En,Fr,De,It,Nl).bin").commit();
        prefs.edit().putString("game", "sces01331").commit();
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        a.view.focus = indexOfPlay(a);
        shot(a, "lib_four");
        prefs.edit().putString("games", "sces01331,scus94236,slps01144").commit();
        // the pages of the USA game (no languages / translations / panel / extras) and of the PAL one
        prefs.edit().putString("game", "scus94236").commit();
        int[] pgs = {LauncherActivity.LauncherView.PG_IMAGE, LauncherActivity.LauncherView.PG_FX, LauncherActivity.LauncherView.PG_PAD, LauncherActivity.LauncherView.PG_EXTRAS,
                     LauncherActivity.LauncherView.PG_DISC, LauncherActivity.LauncherView.PG_APP};
        String[] pgNames = {"image", "fx", "pad", "extras", "disc", "app"};
        a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(LauncherActivity.LauncherView.PG_IMAGE);
        shot(a, "page_usa_image");
        a.view.openPage(LauncherActivity.LauncherView.PG_PAD);
        shot(a, "page_usa_pad");
        prefs.edit().putString("game", "sces01331").commit();
        for (int pi = 0; pi < pgs.length; pi++) {   // every page of the PAL game
            a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(pgs[pi]);
            shot(a, "page_pal_" + pgNames[pi]);
        }
        // OpenGL on: the internal resolution and the graphics options (docs/PORT.md "Graphics options")
        prefs.edit().putBoolean("gl", true).putInt("ires", 3).putInt("crt", 3).putInt("aa", 1).putInt("tf", 2).commit();
        a.view.setScreen(LauncherActivity.LauncherView.MAIN); a.view.openPage(LauncherActivity.LauncherView.PG_IMAGE);
        shot(a, "page_pal_image_gl");
        a.view.openPage(LauncherActivity.LauncherView.PG_FX);
        shot(a, "page_pal_fx_gl");   // (no shader pack yet: the download row)
        {   // RetroArch shaders (Shaders.java): a small stand-in for libretro's pack, a curated pick, the favourites,
            // "All shaders", one folder, the settings; the arguments Play would pass
            java.io.File pk = new java.io.File(a.getFilesDir(), "shaders/glsl");
            put(pk, "crt/crt-1tap.glslp", "shaders = 1\nshader0 = shaders/crt-1tap.glsl\n");
            put(pk, "crt/shaders/crt-1tap.glsl", "#pragma parameter SCANLINE_WEIGHT \"Scanline Weight\" 6.0 0.0 15.0 0.1\n");
            put(pk, "crt/zfast_crt_geo_svideo.glslp", "shaders = 1\nshader0 = shaders/zfast_crt/zfast_crt_geo_svideo.glsl\nfilter_linear0 = true\n");
            put(pk, "crt/shaders/zfast_crt/zfast_crt_geo_svideo.glsl", "#pragma parameter SCANLINE_WEIGHT \"Scanline Shape\" 6.0 0.0 15.0 0.5\n"
                + "#pragma parameter MASK_DARK \"Mask Effect Amount\" 0.3 0.0 1.0 0.05\n#pragma parameter CURVATURE \"Curvature\" 0.02 0.0 0.1 0.01\n");
            put(pk, "crt/crt-royale.glslp", "shaders = 1\nshader0 = shaders/crt-1tap.glsl\n");
            put(pk, "crt/crt-royale-pal-r57shell.glslp", "shaders = 2\nshader0 = ../pal/shaders/pal-r57shell.glsl\nshader1 = shaders/crt-1tap.glsl\n");
            put(pk, "pal/shaders/pal-r57shell.glsl", "#pragma parameter Gamma \"Gamma\" 2.5 0.0 5.0 0.1\n#pragma parameter HueShift \"Hue shift\" -2.5 -6.0 6.0 0.5\n");
            put(pk, "blurs/kawase_glow.glslp", "shaders = 2\nshader0 = shaders/kawase/linearize.glsl\nscale_type0 = source\nshader1 = shaders/kawase/delinearize.glsl\n");
            put(pk, "blurs/shaders/kawase/linearize.glsl", "#pragma parameter blurx \"Blur X\" 1.0 -5.0 5.0 0.1\n#pragma parameter blury \"Blur Y\" 1.0 -5.0 5.0 0.1\n");
            put(pk, "blurs/shaders/kawase/delinearize.glsl", "\n");
            put(pk, "pixel-art-scaling/pixel_aa_fast.glslp", "shaders = 1\nshader0 = shaders/pixel_aa.glsl\n");
            put(pk, "pixel-art-scaling/shaders/pixel_aa.glsl", "\n");
            prefs.edit().putString("shader", "cur:royale_pal").putString("shp:cur:royale_pal", "Gamma=2.2").commit();
            a.view.openPage(LauncherActivity.LauncherView.PG_FX);
            focusShader(a);
            shot(a, "page_pal_fx_shader");
            java.util.List<String> args = new java.util.ArrayList<>();
            a.gfxArgs(args);
            System.out.println("shader args: " + args);
            // the switch, a row of its own (2026-12-22): off keeps the chosen preset, no --shader
            a.view.focus = a.view.railCount() + 0;
            for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.sh_on).equals(a.view.items.get(i).label)) a.view.focus = i;
            a.view.items.get(a.view.focus).adj.by(1);
            a.view.build();
            shot(a, "page_pal_fx_shader_off");
            args.clear(); a.gfxArgs(args);
            System.out.println("shader switch off: " + args + ", kept " + prefs.getString("shader", "?"));
            a.view.items.get(a.view.focus).adj.by(1);
            a.view.build();
            args.clear(); a.gfxArgs(args);
            System.out.println("shader switch on: " + args);
            focusShader(a);
            // the favourites: the chosen one added from its row, one more from the pack; the cycle starts with them
            for (int i = 0; i < a.view.items.size(); i++) if (a.view.items.get(i).label.endsWith(a.getString(R.string.sh_fav_add))) { a.view.items.get(i).act.run(); break; }
            a.shaderFavToggle("crt/crt-1tap.glslp");
            a.view.build();
            System.out.println("favourites: " + a.shaderFavs() + ", focus " + a.view.items.get(a.view.focus).label);
            shot(a, "page_pal_fx_favs");
            a.view.fxOpen(4, null);
            shot(a, "page_pal_fx_favlist");
            a.view.items.get(a.view.railCount() + 1).act.run();   // (crt/crt-1tap: back on the page)
            System.out.println("chosen from the favourites: " + prefs.getString("shader", "?") + ", page " + a.view.fxSub);
            a.view.fxOpen(1, null);
            shot(a, "page_pal_fx_all");
            a.view.fxOpen(2, "crt");
            shot(a, "page_pal_fx_folder");
            a.view.items.get(a.view.railCount() + 2).act.run();   // (crt/crt-royale: back on the page)
            System.out.println("chosen: " + prefs.getString("shader", "?") + ", page " + a.view.fxSub);
            prefs.edit().putString("shader", "cur:royale_pal").commit();
            a.view.fxOpen(3, null);
            a.view.focus = a.view.railCount() + 1;
            a.view.items.get(a.view.focus).adj.by(1);   // (HueShift -2.5 -> -2)
            a.view.build();
            shot(a, "page_pal_fx_params");
            System.out.println("user values: " + prefs.getString("shp:cur:royale_pal", "?"));
            a.view.fxBack();
            prefs.edit().remove("shader").remove("shp:cur:royale_pal").remove("sh_favs").commit();
            Shaders.deleteTree(new java.io.File(a.getFilesDir(), "shaders"));
        }
        if (System.getProperty("shpack") != null) {   // the shader previews (ShaderPreview.java): libretro's real pack, the PC libtombishader.so
            java.io.File sd = new java.io.File(a.getFilesDir(), "shaders");
            sd.mkdirs();
            java.nio.file.Files.createSymbolicLink(new java.io.File(sd, "glsl").toPath(), new java.io.File(System.getProperty("shpack")).toPath());
            prefs.edit().putString("shader", "cur:royale_pal").commit();
            a.view.openPage(LauncherActivity.LauncherView.PG_FX);
            focusShader(a);
            shot(a, "page_pal_fx_prev_need");   // (no still yet: the row that makes it, and why)
            System.out.println("preview library loaded: " + ShaderPreview.LOADED);
            if (System.getProperty("shsrc") != null) {
                ShaderPreview.dir(a.getFilesDir()).mkdirs();
                java.nio.file.Files.copy(new java.io.File(System.getProperty("shsrc")).toPath(), ShaderPreview.source(a.getFilesDir()).toPath());
                a.view.build();
                focusShader(a);
                prevShot(a, "page_pal_fx_prev_royale_pal");
                a.view.items.get(a.view.focus).adj.by(-1);   // (left: the preset before it in the cycle)
                a.view.build();
                focusShader(a);
                prevShot(a, "page_pal_fx_prev_cycle");
                a.view.fxOpen(2, "crt");
                for (int i = 0; i < a.view.items.size(); i++) if ("crt/crt-1tap.glslp".equals(a.view.items.get(i).shader)) { a.view.focus = i; break; }
                prevShot(a, "page_pal_fx_prev_folder");
                a.view.fxBack(); a.view.fxBack();
                for (int i = 0; i < a.view.items.size(); i++) if (a.view.items.get(i).label.equals(a.getString(R.string.sh_prev_redo))) a.view.focus = i;
                shot(a, "page_pal_fx_prev_redo");   // (the row that makes the still again, at the end)
                a.view.fxOpen(2, "crt");
                a.view.fxBack(); a.view.fxBack();
            }
            // Hari's 1080p presets: in the pack or the row that downloads them; one of its folders, one preset's settings
            a.shaders().total = -1; a.shaders().paramCache.clear();   // (counted before on the stand-in pack)
            System.out.println("Hari's presets there: " + a.shaders().hariReady() + ", picks " + a.shaders().picks().size() + ", folders " + a.shaders().folders());
            if (a.shaders().hariReady()) {
                prefs.edit().putString("shader", "cur:hari_slot").commit();
                a.view.openPage(LauncherActivity.LauncherView.PG_FX);
                focusShader(a);
                if (System.getProperty("shsrc") != null) prevShot(a, "page_pal_fx_hari"); else shot(a, "page_pal_fx_hari");
                a.view.fxOpen(1, null);
                a.view.focusLabel("hari/01 - Standard");
                shot(a, "page_pal_fx_hari_all");
                a.view.fxOpen(2, "hari/01 - Standard");
                shot(a, "page_pal_fx_hari_folder");
                a.view.fxOpen(3, null);
                shot(a, "page_pal_fx_hari_params");
                a.view.fxBack();
            } else {
                a.view.build();
                for (int i = 0; i < a.view.items.size(); i++) if (a.view.items.get(i).label.equals(a.getString(R.string.sh_hari))) a.view.focus = i;
                shot(a, "page_pal_fx_hari_dl");
            }
            prefs.edit().remove("shader").commit();
            new java.io.File(sd, "glsl").delete();   // (the link first: deleteTree would empty the real pack through it)
            Shaders.deleteTree(sd);
        }
        prefs.edit().putBoolean("gl", false).remove("ires").remove("crt").remove("aa").remove("tf").commit();
        a.view.openPage(LauncherActivity.LauncherView.PG_PLAY);
        // the game screen (Disc) of the PAL game: the long status of a real extraction (the device report: it overlapped
        // the help paragraph)
        prefs.edit().putString("game", "sces01331").putString("g.sces01331.info",
            "1108 files, 209358 sectors (2352-byte source sectors), main0 bec8dc5f4116f5e497f2337eef8c523ff6dee8fc, SCES-01331 "
            + "EXE/MAIN0.EXE bec8dc5f4116f5e497f2337eef8c523ff6dee8fc, content sha1 33d5f861ed02909236e9887376d80deaadbd234f (= reference PAL disc)").commit();
        a.result = 0; a.importStatus = null;
        a.view.setScreen(LauncherActivity.LauncherView.DISC); a.view.focus = 0;
        shot(a, "disc_pal");
        // the game screen (Disc) of the USA game after adding it, and the Japanese one
        prefs.edit().putString("game", "scus94236").commit();
        a.view.setScreen(LauncherActivity.LauncherView.DISC); a.view.focus = 0;
        a.result = 1; a.importStatus = a.getString(R.string.disc_added, "Tomba! (EE. UU.)");
        shot(a, "disc_usa_added");
        prefs.edit().putString("game", "slps01144").commit();
        a.result = -1; a.importStatus = a.getString(R.string.lib_unsupported_long, "Ore! Tomba (Japón)");
        shot(a, "disc_jp");
        // the dialog when Play is pressed on the Japanese game
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        a.play();
        shot(a, "lib_jp_play");
        c.pause().stop().destroy();
    }

    /** The "◀ value ▶" rows by touch: a tap on the left arrow gives the previous value, on the right arrow (or on the
     *  label) the next; the library and the controls page at the size asked (--size 2400x1080: the rail stays at the
     *  screen's left edge). */
    @Test
    public void taps() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        prefs.edit().putString("games", "sces01331").putString("game", "sces01331").putString("g.sces01331.ver", "pal")
            .putString("g.sces01331.serial", "SCES-01331").commit();
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        shot(a, "taps_lib");
        a.view.openPage(LauncherActivity.LauncherView.PG_PAD);
        draw(a);
        int row = -1;
        for (int i = 0; i < a.view.items.size(); i++) if (row < 0 && a.view.items.get(i).v1 > a.view.items.get(i).v0) row = i;
        a.view.focus = row;
        shot(a, "taps_pad");
        // 0 = on the left arrow, 1 = on the right arrow, 2 = on the label
        int[] where = {0, 0, 0, 1, 1, 1, 1, 2, 0};
        for (int w : where) {
            LauncherActivity.Item it = a.view.items.get(row);
            float vx = w == 0 ? it.v0 + 12 : w == 1 ? it.v1 - 12 : it.r.left + 60;
            float x = a.view.ox + vx * a.view.s, y = a.view.oy + it.r.centerY() * a.view.s;
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 0, android.view.MotionEvent.ACTION_DOWN, x, y, 0));
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 10, android.view.MotionEvent.ACTION_UP, x, y, 0));
            draw(a);
            System.out.println("tap " + (w == 0 ? "left arrow " : w == 1 ? "right arrow" : "label      ") + " -> " + a.view.items.get(row).label
                + " = " + a.view.items.get(row).value);
        }
        // the rail by touch (it is drawn at the screen's left edge)
        android.graphics.RectF rr = a.view.items.get(1).r;
        float x = a.view.ox + rr.centerX() * a.view.s, y = a.view.oy + rr.centerY() * a.view.s;
        for (int t = 0; t < 2; t++) {
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 0, android.view.MotionEvent.ACTION_DOWN, x, y, 0));
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 10, android.view.MotionEvent.ACTION_UP, x, y, 0));
            draw(a);
        }
        System.out.println("rail tap at x " + x + " of " + W + " -> page " + a.view.page);
        shot(a, "taps_image");
        // a page with more rows than fit (Extras): it scrolls, following the focus and by finger
        a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        shot(a, "taps_extras_top");
        for (int k = 0; k < 13; k++) { a.view.key(android.view.KeyEvent.KEYCODE_DPAD_DOWN); draw(a); }
        System.out.println("extras: " + (a.view.items.size() - a.view.railCount()) + " rows, after 13 x down: focus " + a.view.focus
            + " (" + a.view.items.get(a.view.focus).label + "), scroll " + a.view.listScroll + " of " + a.view.listMax);
        shot(a, "taps_extras_end");
        float dx = a.view.ox + 700 * a.view.s, dy0 = a.view.oy + 300 * a.view.s, dy1 = a.view.oy + 500 * a.view.s;
        a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 0, android.view.MotionEvent.ACTION_DOWN, dx, dy0, 0));
        for (int k = 1; k <= 10; k++)
            a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 400 * k, android.view.MotionEvent.ACTION_MOVE, dx, dy0 + (dy1 - dy0) * k / 10, 0));
        a.view.onTouchEvent(android.view.MotionEvent.obtain(0, 5000, android.view.MotionEvent.ACTION_UP, dx, dy1, 0));
        draw(a);
        System.out.println("extras: after a drag of 200 down: scroll " + a.view.listScroll + " of " + a.view.listMax);
        shot(a, "taps_extras_drag");
        // the section "More cut content": opened from its row, B returns to Extras
        a.view.openPage(LauncherActivity.LauncherView.PG_EXTRAS);
        draw(a);
        for (int i = 0; i < a.view.items.size(); i++) if (a.getString(R.string.cut_more).equals(a.view.items.get(i).label)) a.view.focus = i;
        a.view.key(android.view.KeyEvent.KEYCODE_BUTTON_A);
        shot(a, "taps_extras_more");
        System.out.println("extras more: " + a.view.extrasMore + ", rows " + (a.view.items.size() - a.view.railCount()));
        a.view.key(android.view.KeyEvent.KEYCODE_BUTTON_B);
        draw(a);
        System.out.println("after B: more " + a.view.extrasMore + ", page " + a.view.page + ", rows " + (a.view.items.size() - a.view.railCount()));
        a.view.setScreen(LauncherActivity.LauncherView.CUSTOM); a.view.focus = 1;
        shot(a, "taps_custom");
        c.pause().stop().destroy();
    }

    /** The languages in testing (Polski, Հայերեն): the main page with each chosen as the game language, and the
     *  arguments Play would start the game with (the text patch, the graphics recipe and --gfx-loc over --lang 0). */
    @Test
    public void testLang() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        prefs.edit().putString("games", "sces01331").putString("game", "sces01331")
            .putString("g.sces01331.ver", "pal").putString("g.sces01331.serial", "SCES-01331").putString("g.sces01331.name", "Tombi! (Europe) (En,Es,Pt,Sv,Da).bin").commit();
        for (int i = 0; i < LauncherActivity.LANG_N.length; i++) {
            if (LauncherActivity.LANG_N[i] >= 0 && LauncherActivity.LANG_N[i] != 5) continue;
            prefs.edit().putInt("lang", i).commit();
            ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
            LauncherActivity a = c.get();
            a.view.page = LauncherActivity.LauncherView.PG_PLAY;
            a.view.setScreen(LauncherActivity.LauncherView.MAIN);
            a.view.focus = indexOfPlay(a) + 1;       // on the game language row
            System.out.println("args " + LauncherActivity.LANG_NAME[i] + ": " + java.util.Arrays.toString(a.buildArgs()));
            if (LauncherActivity.LANG_N[i] < 0) shot(a, "testlang_" + LauncherActivity.TEST_PATCH[-LauncherActivity.LANG_N[i] - 1]);
            c.pause().stop().destroy();
        }
    }

    /** The update row: it finds the release's APK, downloads it (a local server stands in for GitHub), hands it to the
     *  system installer (a PackageInstaller session) and follows the installer's answers; shots of the row's states. */
    @Test
    public void testUpdate() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).putBoolean("checkupdates", false).commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        prefs.edit().putString("games", "sces01331").putString("game", "sces01331")
            .putString("g.sces01331.ver", "pal").putString("g.sces01331.serial", "SCES-01331").putString("g.sces01331.name", "Tombi! (Europe) (En,Es,Pt,Sv,Da).bin").commit();
        final byte[] apk = new byte[3 * 1024 * 1024 + 123];
        new java.util.Random(7).nextBytes(apk);
        final java.net.ServerSocket srv = new java.net.ServerSocket(0, 5, java.net.InetAddress.getByName("127.0.0.1"));
        Thread st = new Thread(new Runnable() { public void run() {
            try {
                while (true) {
                    java.net.Socket c = srv.accept();
                    java.io.BufferedReader r = new java.io.BufferedReader(new java.io.InputStreamReader(c.getInputStream()));
                    String line = r.readLine(), l;
                    while ((l = r.readLine()) != null && l.length() > 0) { }
                    java.io.OutputStream o = c.getOutputStream();
                    if (line != null && line.contains("-android.apk")) {
                        o.write(("HTTP/1.1 200 OK\r\nContent-Length: " + apk.length + "\r\nConnection: close\r\n\r\n").getBytes());
                        o.write(apk);
                    } else o.write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".getBytes());
                    o.flush(); c.close();
                }
            } catch (Exception e) { }
        } });
        st.setDaemon(true); st.start();
        String base = "http://127.0.0.1:" + srv.getLocalPort() + "/dl/";
        LauncherActivity.updatePrefix = base;
        // the release JSON: only the -android.apk asset under the allowed prefix is taken
        org.json.JSONObject rel = new org.json.JSONObject("{\"assets\":[{\"name\":\"tombi-port-9.9.9-windows-x64.exe\",\"browser_download_url\":\"" + base + "x.exe\"},"
            + "{\"name\":\"tombi-port-9.9.9-android.apk\",\"browser_download_url\":\"https://example.com/tombi-port-9.9.9-android.apk\"},"
            + "{\"name\":\"tombi-port-9.9.9-android.apk\",\"browser_download_url\":\"" + base + "tombi-port-9.9.9-android.apk\"}]}");
        String found = LauncherActivity.apkAsset(rel);
        System.out.println("update: asset " + found);
        if (!(base + "tombi-port-9.9.9-android.apk").equals(found)) throw new AssertionError("apkAsset: " + found);
        if (LauncherActivity.apkAsset(new org.json.JSONObject("{}")) != null) throw new AssertionError("apkAsset of a release without assets");

        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        a.view.page = LauncherActivity.LauncherView.PG_PLAY;
        a.view.setScreen(LauncherActivity.LauncherView.MAIN);
        a.updateVer = "9.9.9"; a.updateUrl = "https://github.com/"; a.updateApk = found;
        a.view.build(); a.view.focus = indexOfPlay(a) + 1;
        shot(a, "update_1_new");
        a.updateBusy = a.getString(R.string.upd_downloading, "9.9.9", 42);
        a.view.build(); a.view.focus = indexOfPlay(a) + 1;
        shot(a, "update_2_downloading");
        a.updateBusy = a.getString(R.string.upd_installing, "9.9.9");
        a.view.build(); a.view.focus = indexOfPlay(a) + 1;
        shot(a, "update_3_installing");
        a.updateBusy = null; a.view.build();

        // the real path: the row's action downloads the file and commits an installer session
        a.openUpdate();
        if (a.updateBusy == null) throw new AssertionError("the row does not say it is downloading");
        java.io.File f = new java.io.File(a.getCacheDir(), "update.apk");
        android.content.pm.PackageInstaller pi = a.getPackageManager().getPackageInstaller();
        long t0 = System.currentTimeMillis();
        while (pi.getAllSessions().isEmpty() && System.currentTimeMillis() - t0 < 30000) {
            Thread.sleep(50);
            org.robolectric.shadows.ShadowLooper.idleMainLooper();
        }
        Thread.sleep(300); org.robolectric.shadows.ShadowLooper.idleMainLooper();
        System.out.println("update: downloaded " + f.length() + " of " + apk.length + " bytes, sessions " + pi.getAllSessions().size() + ", row \"" + a.updateBusy + "\"");
        if (f.length() != apk.length) throw new AssertionError("download size " + f.length());
        if (!java.util.Arrays.equals(java.nio.file.Files.readAllBytes(f.toPath()), apk)) throw new AssertionError("download differs");
        if (pi.getAllSessions().size() != 1) throw new AssertionError("no installer session");
        if (!a.getString(R.string.upd_installing, "9.9.9").equals(a.updateBusy)) throw new AssertionError("row: " + a.updateBusy);

        // (the shadow installer sends the commit's PendingIntent right away: not an activity the launcher started)
        while (org.robolectric.Shadows.shadowOf(app).getNextStartedActivity() != null) { }
        // the installer's answers: cancelled by the player -> the row offers the update again and no browser opens
        Intent ab = new Intent(a, LauncherActivity.class).setAction(LauncherActivity.ACTION_UPDATE)
            .putExtra(android.content.pm.PackageInstaller.EXTRA_STATUS, android.content.pm.PackageInstaller.STATUS_FAILURE_ABORTED);
        c.newIntent(ab);
        org.robolectric.shadows.ShadowLooper.idleMainLooper();
        Intent next = org.robolectric.Shadows.shadowOf(app).getNextStartedActivity();
        System.out.println("update: after a cancel, row busy " + a.updateBusy + ", started " + next + ", file left " + f.exists());
        if (a.updateBusy != null || next != null || f.exists()) throw new AssertionError("cancel handling");
        // a failure (another signing key...) -> the release page opens
        c.newIntent(new Intent(a, LauncherActivity.class).setAction(LauncherActivity.ACTION_UPDATE)
            .putExtra(android.content.pm.PackageInstaller.EXTRA_STATUS, android.content.pm.PackageInstaller.STATUS_FAILURE_CONFLICT));
        org.robolectric.shadows.ShadowLooper.idleMainLooper();
        next = org.robolectric.Shadows.shadowOf(app).getNextStartedActivity();
        System.out.println("update: after a failure, started " + next);
        if (next == null || !Intent.ACTION_VIEW.equals(next.getAction())) throw new AssertionError("failure handling");
        // the confirmation the system asks for is started as it comes
        Intent confirm = new Intent("test.CONFIRM_INSTALL");
        c.newIntent(new Intent(a, LauncherActivity.class).setAction(LauncherActivity.ACTION_UPDATE)
            .putExtra(android.content.pm.PackageInstaller.EXTRA_STATUS, android.content.pm.PackageInstaller.STATUS_PENDING_USER_ACTION)
            .putExtra(Intent.EXTRA_INTENT, confirm));
        next = org.robolectric.Shadows.shadowOf(app).getNextStartedActivity();
        System.out.println("update: pending user action, started " + next);
        if (next == null || !"test.CONFIRM_INSTALL".equals(next.getAction())) throw new AssertionError("confirm handling");
        // a download that fails -> the release page
        a.updateApk = base + "missing.bin"; a.updateBusy = null;
        a.openUpdate();
        t0 = System.currentTimeMillis();
        while ((next = org.robolectric.Shadows.shadowOf(app).getNextStartedActivity()) == null && System.currentTimeMillis() - t0 < 15000) {
            Thread.sleep(50);
            org.robolectric.shadows.ShadowLooper.idleMainLooper();
        }
        System.out.println("update: after a failed download, started " + next + ", row busy " + a.updateBusy);
        if (next == null || !Intent.ACTION_VIEW.equals(next.getAction()) || a.updateBusy != null) throw new AssertionError("download failure handling");
        srv.close();
        c.pause().stop().destroy();
    }

    /** the on-screen touch controls (TouchPad) over a game frame: -Dbg=PNG (a 4:3 frame of the game, drawn fitted as
     *  --fit does), -Dtouchstyles=0,1,2,3, -Dtouchalpha=60; each style idle and with fingers on the d-pad (up-right),
     *  between cross and square, and on R1.  The fingers go through onTouchEvent as on the device. */
    @Test
    public void touch() throws Exception {
        String bgPath = System.getProperty("bg");
        Bitmap bg = bgPath != null ? android.graphics.BitmapFactory.decodeFile(bgPath) : null;
        String st = System.getProperty("touchstyles", "0");
        float alpha = Integer.parseInt(System.getProperty("touchalpha", "60")) / 100f;
        for (String s : st.split(",")) {
            int style = Integer.parseInt(s.trim());
            for (int pressed = 0; pressed < 2; pressed++) {
                TouchPad t = new TouchPad(RuntimeEnvironment.getApplication());
                t.setStyle(style);
                t.setOpacity(alpha);
                t.measure(View.MeasureSpec.makeMeasureSpec(W, View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(H, View.MeasureSpec.EXACTLY));
                t.layout(0, 0, W, H);
                if (pressed == 1) {
                    float[][] f = t.demoFingers();
                    long now = android.os.SystemClock.uptimeMillis();
                    for (int n = 1; n <= f.length; n++) {
                        MotionEvent.PointerProperties[] pp = new MotionEvent.PointerProperties[n];
                        MotionEvent.PointerCoords[] pc = new MotionEvent.PointerCoords[n];
                        for (int k = 0; k < n; k++) {
                            pp[k] = new MotionEvent.PointerProperties(); pp[k].id = k; pp[k].toolType = MotionEvent.TOOL_TYPE_FINGER;
                            pc[k] = new MotionEvent.PointerCoords(); pc[k].x = f[k][0]; pc[k].y = f[k][1]; pc[k].pressure = 1; pc[k].size = 1;
                        }
                        int act = n == 1 ? MotionEvent.ACTION_DOWN : MotionEvent.ACTION_POINTER_DOWN | ((n - 1) << MotionEvent.ACTION_POINTER_INDEX_SHIFT);
                        t.onTouchEvent(MotionEvent.obtain(now, now, act, n, pp, pc, 0, 0, 1, 1, 0, 0, 0, 0));
                    }
                    System.out.println("touch style " + style + ": held 0x" + Integer.toHexString(t.bits()));
                }
                Bitmap b = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
                Canvas c = new Canvas(b);
                c.drawColor(0xff000000);
                if (bg != null) {
                    int gw = Math.min(W, H * 4 / 3), gh = gw * 3 / 4;
                    android.graphics.Paint p = new android.graphics.Paint();
                    p.setFilterBitmap(false);
                    c.drawBitmap(bg, null, new android.graphics.Rect((W - gw) / 2, (H - gh) / 2, (W + gw) / 2, (H + gh) / 2), p);
                }
                t.draw(c);
                File out = new File(System.getProperty("out"), "touch_" + W + "x" + H + "_style" + style + (pressed == 1 ? "_pressed" : "") + ".png");
                try (OutputStream o = new FileOutputStream(out)) { b.compress(Bitmap.CompressFormat.PNG, 100, o); }
                System.out.println("wrote " + out);
            }
        }
        // the launcher's editor (TouchEditActivity): the face buttons dragged up and in, the frame of the group in hand
        if ("2".equals(System.getProperty("uilang"))) RuntimeEnvironment.setQualifiers("+es");   // (the editor's words in Spanish)
        SharedPreferences pr = RuntimeEnvironment.getApplication().getSharedPreferences("launcher", 0);
        pr.edit().putString("touch_layout", "").apply();
        TouchEditActivity.EditView ev = new TouchEditActivity.EditView(RuntimeEnvironment.getApplication(), pr);
        ev.measure(View.MeasureSpec.makeMeasureSpec(W, View.MeasureSpec.EXACTLY), View.MeasureSpec.makeMeasureSpec(H, View.MeasureSpec.EXACTLY));
        ev.layout(0, 0, W, H);
        Bitmap b0 = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        ev.draw(new Canvas(b0));   // (lays the buttons out)
        float[][] f = ev.pad.demoFingers();
        long now = android.os.SystemClock.uptimeMillis();
        float fx = f[1][0], fy = f[1][1];
        ev.onTouchEvent(MotionEvent.obtain(now, now, MotionEvent.ACTION_DOWN, fx, fy, 0));
        for (int k = 1; k <= 10; k++) ev.onTouchEvent(MotionEvent.obtain(now, now + k, MotionEvent.ACTION_MOVE, fx - k * W * 0.012f, fy - k * H * 0.02f, 0));
        Bitmap b = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        ev.draw(new Canvas(b));
        File out = new File(System.getProperty("out"), "touch_" + W + "x" + H + "_editor.png");
        try (OutputStream o = new FileOutputStream(out)) { b.compress(Bitmap.CompressFormat.PNG, 100, o); }
        System.out.println("wrote " + out + " layout " + ev.pad.layoutString());
    }

    /** The controller mapping (Options > button mapping) scrolled to its end: the port's actions (zoom, fast forward,
     *  rewind) */
    @Test
    public void padmap() throws Exception {
        Application app = RuntimeEnvironment.getApplication();
        SharedPreferences prefs = app.getSharedPreferences("launcher", 0);
        prefs.edit().putInt("uilang", Integer.parseInt(System.getProperty("uilang", "2"))).commit();
        game(app, "sces01331", System.getProperty("pal"), "pal");
        prefs.edit().putString("games", "sces01331").putString("game", "sces01331").putString("g.sces01331.ver", "pal")
            .putString("g.sces01331.serial", "SCES-01331").commit();
        ActivityController<LauncherActivity> c = Robolectric.buildActivity(LauncherActivity.class).setup();
        LauncherActivity a = c.get();
        a.view.setScreen(LauncherActivity.LauncherView.PADMAP);
        a.view.build();
        shot(a, "padmap_top");
        for (int i = 0; i < a.view.items.size(); i++) if (a.view.items.get(i).label.contains("Port")) { a.view.focus = i; }
        a.view.followFocus = true;
        a.view.build();
        shot(a, "padmap_actions");
    }
}
