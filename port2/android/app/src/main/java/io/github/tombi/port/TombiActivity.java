package io.github.tombi.port;

import android.app.Presentation;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Display;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;

import java.nio.ByteBuffer;

import org.libsdl.app.SDLActivity;

/** The game: SDL2's activity, with the launcher's arguments handed to SDL_main (port2/android/loader.c).
 *  With --second-screen (launcher: "Segunda pantalla: mapa y estado") the port's map + status panel
 *  (port2/runtime/panel.c) is shown on a secondary display (dual-screen handhelds) through a Presentation;
 *  no secondary display: nothing changes; displays added / removed while playing are followed.
 *  The controller is read here with the launcher's button mapping (PadMap, EXTRA_PADMAP) and the PS1 buttons handed to
 *  the game through nativePadState (runtime/sdl.c); until the game has registered it, SDL reads the controller. */
public class TombiActivity extends SDLActivity {
    public static final String EXTRA_ARGS = "io.github.tombi.port.ARGS";
    public static final String EXTRA_PADMAP = "io.github.tombi.port.PADMAP";
    /* the on-screen controls (TouchPad): "auto" (shown while no controller is in use), "on", "off"; their style and opacity (%) */
    public static final String EXTRA_TOUCH = "io.github.tombi.port.TOUCH";
    public static final String EXTRA_TOUCH_STYLE = "io.github.tombi.port.TOUCH_STYLE";
    public static final String EXTRA_TOUCH_ALPHA = "io.github.tombi.port.TOUCH_ALPHA";
    public static final String EXTRA_TOUCH_SIZE = "io.github.tombi.port.TOUCH_SIZE";
    public static final String EXTRA_TOUCH_LAYOUT = "io.github.tombi.port.TOUCH_LAYOUT";

    /* registered by libtombi.so at start (runtime/sdl.c): the PS1 buttons held (shims/pad.c bits) */
    static native void nativePadState(int buttons);
    /* registered with the panel (runtime/panel.c): a panel action (IN_*) */
    static native void nativePanelKey(int action);

    /* registered at run time by libtombi.so (runtime/panel.c, RegisterNatives on this class) */
    static native int nativePanelFrame(ByteBuffer dst, int[] dims, int lastSeq);
    static native void nativePanelLayout(int w, int h);
    static native void nativePanelTouch(int x, int y, int action);   // canvas pixels; 0 down, 1 up, 2 move
    static native void nativePanelPinch(float ratio, int x, int y);  // two fingers: distance now / before, midpoint (canvas pixels)

    private DisplayManager dm;
    private PanelPresentation panel;
    private PadMap pad;
    private int padSent = -1;
    private TouchPad touch;
    private volatile int touchBits;
    private boolean touchAuto;
    private final java.util.HashSet<String> padSeen = new java.util.HashSet<>();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final DisplayManager.DisplayListener listener = new DisplayManager.DisplayListener() {
        @Override public void onDisplayAdded(int id) { updatePanel(); }
        @Override public void onDisplayRemoved(int id) { updatePanel(); }
        @Override public void onDisplayChanged(int id) { }
    };

    /* registered by libtombi.so (runtime/sdl.c, --dualshock): the left stick as the pad's analog bytes, 0..255 */
    static native void nativePadStick(int lx, int ly);

    /** The game's command line, sent by the launcher. */
    @Override
    protected String[] getArguments() {
        String[] a = getIntent() != null ? getIntent().getStringArrayExtra(EXTRA_ARGS) : null;
        if (a == null) return new String[0];
        // --prompts auto: the style from the controller's name; and --prompt-map: the physical button of each PS1
        // face button with the player's mapping (shims/prompts.c)
        java.util.ArrayList<String> out = new java.util.ArrayList<>();
        boolean prompts = false;
        String style = null;
        for (int i = 0; i < a.length; i++) {
            if ("--prompts".equals(a[i]) && i + 1 < a.length) {
                prompts = true;
                style = "auto".equals(a[i + 1]) ? autoPromptStyle() : a[i + 1];
                out.add(a[i]); out.add(style); i++;
            } else out.add(a[i]);
        }
        if (prompts) {
            PadMap pm = pad != null ? pad : new PadMap(getIntent().getStringExtra(EXTRA_PADMAP));
            /* Thor / Retroid / Nintendo pads send Android's key codes by their printed labels (A east, B south, X north,
               Y west); prompts.c takes positions (Xbox names: a south, b east, x west, y north): swap the pairs */
            String dev = autoPromptStyle();   // custom: positions; whether the pad sends label key codes depends on the pad
            boolean labels = "thor".equals(style) || "thor-black".equals(style) || "thor-white".equals(style) || "nintendo".equals(style)
                    || ("custom".equals(style) && (dev.startsWith("thor") || "nintendo".equals(dev)));
            out.add("--prompt-map"); out.add(promptMap(pm, labels));
        }
        out.add("--launcher-exit");   // the pause menu / title QUIT entries: back here (quitToLauncher)
        return out.toArray(new String[0]);
    }
    /** Checks if the game was started as with a DualShock. */
    private boolean dualshock() {
        String[] a = getIntent() != null ? getIntent().getStringArrayExtra(EXTRA_ARGS) : null;
        if (a != null) for (String s : a) if ("--dualshock".equals(s)) return true;
        return false;
    }
    /* the style for the controller in use: its name (Xbox / PlayStation / Nintendo pads; the AYN Thor's "Odin
       Controller" and the Retroid handhelds label their buttons A B X Y as Android's key codes, SNES-coloured: Thor) */
    static String autoPromptStyle() {
        try {
            for (int id : InputDevice.getDeviceIds()) {
                InputDevice d = InputDevice.getDevice(id);
                if (d == null || d.isVirtual() || (d.getSources() & InputDevice.SOURCE_GAMEPAD) != InputDevice.SOURCE_GAMEPAD) continue;
                String n = d.getName() == null ? "" : d.getName().toLowerCase(java.util.Locale.ROOT);
                if (n.contains("xbox") || n.contains("x-box")) return "xbox";
                if (n.contains("dualsense") || n.contains("dualshock") || n.contains("playstation") || n.contains("wireless controller")
                        || n.contains("ps4") || n.contains("ps5") || n.contains("ps3")) return "playstation";
                if (n.contains("odin") || n.contains("ayn") || n.contains("thor") || n.contains("retroid")) return "thor-black";   // the colour variant is not reported: black buttons by default, the white / rainbow ones by hand
                if (n.contains("nintendo") || n.contains("pro controller") || n.contains("joy-con")) return "nintendo";
                return "generic";
            }
        } catch (Throwable ignored) { }
        return "playstation";   // no controller (touch): the game's own glyphs
    }
    /** The button of the controller that does each action, for the icons in the game. */
    static String promptMap(PadMap pm) { return promptMap(pm, false); }
    /** Same, by position or by the letter written on the buttons. */
    static String promptMap(PadMap pm, boolean labels) {
        String[] ps = {"cross", "circle", "square", "triangle"};
        StringBuilder b = new StringBuilder();
        for (String p : ps) {
            String src = "none";
            for (String s : pm.src[PadMap.index(p)]) { String v = promptSrc(s); if (v != null) { src = labels ? labelToPos(v) : v; break; } }
            if (b.length() > 0) b.append(',');
            b.append(p).append('=').append(src);
        }
        return b.toString();
    }
    /** Swaps the letters of the buttons as on a Nintendo controller. */
    static String labelToPos(String v) {
        switch (v) { case "a": return "b"; case "b": return "a"; case "x": return "y"; case "y": return "x"; default: return v; }
    }
    /** Name of a controller button for the icons in the game. */
    static String promptSrc(String s) {
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_A)) return "a";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_B)) return "b";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_X)) return "x";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_Y)) return "y";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_L1)) return "l1";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_R1)) return "r1";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_L2) || s.startsWith("a" + MotionEvent.AXIS_LTRIGGER)) return "l2";
        if (s.equals("k" + KeyEvent.KEYCODE_BUTTON_R2) || s.startsWith("a" + MotionEvent.AXIS_RTRIGGER)) return "r2";
        return null;
    }

    // ---- vibration (--dualshock: the game's PadSetAct, runtime/sdl.c calls rumble) ----
    private static TombiActivity self;
    private static InputDevice lastPad;
    /* one shot at amplitude 1..255 (API 26+: VibrationEffect; older devices only have on / off) */
    @SuppressWarnings("deprecation")
    static void vibrate(android.os.Vibrator v, int amp, long ms) {
        if (android.os.Build.VERSION.SDK_INT >= 26)
            v.vibrate(android.os.VibrationEffect.createOneShot(ms, Math.max(1, Math.min(255, amp))));
        else v.vibrate(ms);
    }

    /* small motor level 0..255 (160 = on at 100 %), big motor 0..255, both scaled by --rumble; 0, 0 stops.  The controller's vibrator, else the device's own */
    static void rumble(int small, int big) {
        try {
            TombiActivity a = self;
            if (a == null) return;
            android.os.Vibrator v = null;
            InputDevice d = lastPad;
            if (d != null) { android.os.Vibrator dv = d.getVibrator(); if (dv != null && dv.hasVibrator()) v = dv; }
            if (v == null) v = (android.os.Vibrator) a.getSystemService(Context.VIBRATOR_SERVICE);
            if (v == null || !v.hasVibrator()) return;
            int amp = Math.max(big, small);   // both already scaled by --rumble (runtime/sdl.c)
            if (amp <= 0) { v.cancel(); return; }
            vibrate(v, amp, 2000);
        } catch (Throwable ignored) { }
    }

    /** Checks if the launcher asked for the second screen's panel. */
    private boolean panelWanted() {
        for (String s : getArguments()) if ("--second-screen".equals(s)) return true;
        return false;
    }

    /** Starts the game and writes to the log if it fails. */
    @Override
    protected void onCreate(Bundle b) {
        final Context app = getApplicationContext();
        try { onCreateLogged(app, b); }
        catch (Throwable t) {   // anything before / in SDL's start-up: into tombi.log and the marker, then the usual crash
            CrashLog.append(app, "TombiActivity.onCreate FAILED: " + CrashLog.stack(t));
            CrashLog.writeMarker(app, CrashLog.CRASHED, "TombiActivity.onCreate: " + t + "\n");
            if (t instanceof RuntimeException) throw (RuntimeException) t;
            if (t instanceof Error) throw (Error) t;
            throw new RuntimeException(t);
        }
    }

    /** Starts the game: log, controller, sound, touch buttons and second screen. */
    private void onCreateLogged(final Context app, Bundle b) {
        // the log first (CrashLog): a fresh tombi.log, its dir handed to libmain.so (loaded by super.onCreate, whose
        // JNI_OnLoad opens it), Java exceptions and a blocked UI thread written into it
        CrashLog.rotate(app);
        CrashLog.append(app, "TombiActivity.onCreate, pid " + android.os.Process.myPid() + (b != null ? " (restored state)" : ""));
        CrashLog.append(app, CrashLog.deviceInfo(app).replace("\n", "; "));
        StringBuilder a = new StringBuilder("arguments:");
        for (String s : getArguments()) a.append(' ').append(s);
        CrashLog.append(app, a.toString());
        try { android.system.Os.setenv("TOMBI_LOG_DIR", CrashLog.dir(app).getAbsolutePath(), true); }
        catch (Throwable t) { CrashLog.append(app, "setenv TOMBI_LOG_DIR: " + t); }
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override public void uncaughtException(Thread t, Throwable e) {
                CrashLog.append(app, "UNCAUGHT EXCEPTION in thread \"" + t.getName() + "\": " + CrashLog.stack(e));
                CrashLog.writeMarker(app, CrashLog.CRASHED, "java exception: " + e + "\n");
                if (prev != null) prev.uncaughtException(t, e); else System.exit(2);
            }
        });
        startUiWatchdog(app);
        self = this;
        try {
            pad = new PadMap(getIntent() != null ? getIntent().getStringExtra(EXTRA_PADMAP) : null);
            if (dualshock()) pad.dropStickDpad();   // the stick goes to the game as analog (nativePadStick), not as d-pad
            CrashLog.append(app, "button mapping: " + (pad.save().isEmpty() ? "defaults" : pad.save()));
        } catch (Throwable t) { pad = null; CrashLog.append(app, "button mapping failed, SDL reads the controller: " + CrashLog.stack(t)); }
        logControllers(app);
        super.onCreate(b);
        CrashLog.append(app, "SDLActivity.onCreate done");
        immersive();
        achScenesNotice();
        setupTouch(app);
        if (panelWanted()) {
            try {
                dm = (DisplayManager) getSystemService(Context.DISPLAY_SERVICE);
                if (dm != null) { dm.registerDisplayListener(listener, ui); updatePanel(); }
            } catch (Throwable t) {
                CrashLog.append(app, "second screen: setup failed, playing without it: " + CrashLog.stack(t));
                dm = null;
            }
        }
    }

    /* the achievements' scene pictures being made (--ach-scenes-make, LauncherActivity.makeAchScenes: headless, a black
       screen for some seconds): "Generating the achievements, please wait" over it until the run ends */
    private void achScenesNotice() {
        try {
            if (!java.util.Arrays.asList(getArguments()).contains("--ach-scenes-make")) return;
            android.widget.LinearLayout box = new android.widget.LinearLayout(this);
            box.setOrientation(android.widget.LinearLayout.VERTICAL);
            box.setGravity(android.view.Gravity.CENTER);
            box.setBackgroundColor(0xFF000000);
            android.widget.ProgressBar spin = new android.widget.ProgressBar(this);
            spin.setIndeterminate(true);
            box.addView(spin);
            android.widget.TextView t = new android.widget.TextView(this);
            t.setText(LauncherActivity.uiContext(this).getString(R.string.ach_scenes_make));
            t.setTextColor(0xFFFFFFFF);
            t.setTextSize(android.util.TypedValue.COMPLEX_UNIT_SP, 20);
            t.setGravity(android.view.Gravity.CENTER);
            t.setPadding(48, 32, 48, 0);
            box.addView(t);
            addContentView(box, new android.view.ViewGroup.LayoutParams(android.view.ViewGroup.LayoutParams.MATCH_PARENT,
                    android.view.ViewGroup.LayoutParams.MATCH_PARENT));
        } catch (Throwable t) { CrashLog.append(getApplicationContext(), "achievement scenes notice: " + t); }
    }

    // ---- the controller (PadMap) ----
    /* every controller with the keys / axes the mapping cares about, into the log (for "button X does nothing") */
    private void logControllers(Context app) {
        try {
            for (int id : InputDevice.getDeviceIds()) {
                InputDevice d = InputDevice.getDevice(id);
                if (d == null || (d.getSources() & (InputDevice.SOURCE_GAMEPAD | InputDevice.SOURCE_JOYSTICK)) == 0) continue;
                int[] k = {KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2,
                        KeyEvent.KEYCODE_BUTTON_THUMBL, KeyEvent.KEYCODE_BUTTON_THUMBR};
                boolean[] has = d.hasKeys(k);
                StringBuilder sb = new StringBuilder("controller \"" + d.getName() + "\" (vendor " + d.getVendorId() + ", product " + d.getProductId()
                        + ", sources 0x" + Integer.toHexString(d.getSources()) + "): hasKeys L1 " + has[0] + " R1 " + has[1] + " L2 " + has[2] + " R2 " + has[3]
                        + " L3 " + has[4] + " R3 " + has[5] + "; axes");
                for (InputDevice.MotionRange r : d.getMotionRanges()) sb.append(' ').append(MotionEvent.axisToString(r.getAxis()).replace("AXIS_", ""));
                CrashLog.append(app, sb.toString());
            }
        } catch (Throwable t) { CrashLog.append(app, "controllers: " + t); }
    }
    private void padSeen(String s) {   // each key / axis once in the log
        if (padSeen.size() < 64 && padSeen.add(s)) CrashLog.append(getApplicationContext(), "controller input: " + s + " (" + PadMap.srcName(s, false) + ")");
    }
    /* the mapping's state to the game; false: the natives are not registered yet (the game registers them as it
       starts), SDL keeps the controller meanwhile */
    private boolean padSend() {
        int t = pad != null ? pad.targets() : 0, bits = PadMap.ps1Bits(t) | touchBits;
        try {
            if (bits != padSent) { nativePadState(bits); padSent = bits; }
        } catch (UnsatisfiedLinkError e) {
            return false;
        }
        if (pad == null) return true;
        int p = pad.pressed(t);
        for (int i = PadMap.PS1; i < PadMap.ACT; i++)
            if ((p >> i & 1) != 0) try { nativePanelKey(PadMap.PANEL_ACTION[i - PadMap.PS1]); } catch (UnsatisfiedLinkError ignored) { }
        return true;
    }
    /** Sends the keys and buttons to the exit dialog or to the game. */
    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        int code = e.getKeyCode();
        if (quitDialog != null && quitDialog.showing() && e.getAction() != KeyEvent.ACTION_UP) {
            if (e.getAction() == KeyEvent.ACTION_DOWN) { dialogKeys.add(code); quitDialog.key(code, e.getRepeatCount()); }
            return true;
        }
        // the release of a key the dialog took (B / Back that closed it must not reopen it, A must not reach the game)
        if (e.getAction() == KeyEvent.ACTION_UP && dialogKeys.remove(code)) return true;
        if (pad != null && !PadMap.systemKey(code) && PadMap.fromController(e.getDevice(), e.getSource())
                && (e.getAction() == KeyEvent.ACTION_DOWN || e.getAction() == KeyEvent.ACTION_UP)) {
            if (e.getAction() == KeyEvent.ACTION_DOWN && e.getRepeatCount() == 0) { padSeen("k" + code); touchHide(); }
            pad.key(code, e.getAction() == KeyEvent.ACTION_DOWN);
            if (padSend()) return true;
        }
        // Back (key or gesture, not a controller button: those are the pad's Select) asks before leaving the game
        if (code == KeyEvent.KEYCODE_BACK && !PadMap.fromController(e.getDevice(), e.getSource())) {
            if (e.getAction() == KeyEvent.ACTION_UP && !e.isCanceled()) confirmQuit();
            return true;
        }
        return super.dispatchKeyEvent(e);
    }
    /** Opens or closes the exit dialog. */
    @Override
    public void onBackPressed() {
        if (quitDialog != null && quitDialog.showing()) quitDialog.cancel(); else confirmQuit();
    }

    // ---- back to the launcher (--launcher-exit: runtime/launcher_exit.c; Back) ----
    /* the question, drawn in the launcher's style (SelvaDialog) over the game's surface: while it is up the key
       presses go to it (D-pad, A = choose, B / Back = No), the releases still reach the pad mapping so no button
       stays held; the game keeps running behind it, as it did behind the old AlertDialog */
    private SelvaDialog quitDialog;
    private final java.util.HashSet<Integer> dialogKeys = new java.util.HashSet<>();
    /** Asks if the player wants to leave the game. */
    void confirmQuit() {
        if (isFinishing() || (quitDialog != null && quitDialog.showing())) return;
        android.content.Context c = LauncherActivity.uiContext(this);   // in the launcher's language
        if (quitDialog == null) {
            quitDialog = new SelvaDialog(this);
            addContentView(quitDialog, new android.view.ViewGroup.LayoutParams(-1, -1));
        }
        quitDialog.show(c.getString(R.string.quit_ask), c.getString(R.string.quit_text),
                new String[]{c.getString(R.string.quit_yes), c.getString(R.string.quit_no)},
                new Runnable[]{new Runnable() { public void run() { quitGame("Back"); } }, null}, 1, 1);   // focus on No: a stray A (jump) never quits
    }
    /* the game finishes: onDestroy sends SDL_QUIT, the game ends the :game process with status 0 (port_quit) and
       LauncherActivity, under this one in the task, shows again */
    void quitGame(String why) {
        if (isFinishing()) return;
        CrashLog.append(getApplicationContext(), "back to the launcher (" + why + ")");
        markClean();
        finish();
        // safety net: if onDestroy never comes (SDL's thread join stuck), end the ":game" process anyway
        ui.postDelayed(new Runnable() { public void run() {
            CrashLog.append(getApplicationContext(), "quit: onDestroy did not end the process in 4 s; killing it");
            android.os.Process.killProcess(android.os.Process.myPid());
        } }, 4000);
    }
    /* an intentional end: the "clean" marker (CrashLog.crashedLastRun ignores the others) and the native flag, so a
       fault while the process tears down is not written as a crash (loader.c checks port_clean_exit) */
    private void markClean() {
        try { CrashLog.writeMarker(getApplicationContext(), CrashLog.CLEAN, "quit " + System.currentTimeMillis() + "\n"); } catch (Throwable ignored) { }
        try { nativeCleanExit(); } catch (Throwable ignored) { }
    }
    private static native void nativeCleanExit();
    /* the whole screen for the game, without Android's navigation bar (the user, 2026-12-18: "a veces sale la barra
       inferior de android y me corta la UI"). SDLActivity.onCreate asks for the bars VISIBLE plus
       FLAG_FORCE_NOT_FULLSCREEN (its windowed style: the port's window is not SDL_WINDOW_FULLSCREEN on Android), so
       the bar came back after every focus change and the picture lost its bottom rows to it. Hidden here as the
       launcher does (immersive sticky: a swipe from the edge shows it for a moment), again on each focus gain / resume,
       and whenever the system shows it (onSystemUiVisibilityChange). mFullscreenModeActive: SDL's own re-hide. */
    private void immersive() {
        mFullscreenModeActive = true;
        Immersive.hideBars(getWindow());
    }
    private final Runnable rehide = new Runnable() { public void run() { immersive(); } };
    /** Hides the system bars again when the window gets the focus. */
    @Override
    public void onWindowFocusChanged(boolean f) {
        super.onWindowFocusChanged(f);
        if (f) immersive();
    }
    /** Hides the system bars when the game comes back. */
    @Override
    protected void onResume() {
        super.onResume();
        immersive();
    }
    /** Hides the system bars again if they appear. */
    @Override
    public void onSystemUiVisibilityChange(int v) {
        if ((v & (View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION))
                != (View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION)) {
            ui.removeCallbacks(rehide);
            ui.postDelayed(rehide, 1500);   // after a moment, as SDL does (no hide loop while the player swipes)
        }
    }
    /** Deletes the mark that says the game is in the background. */
    @Override
    protected void onStart() {
        super.onStart();
        try { CrashLog.file(getApplicationContext(), CrashLog.BACKGROUND).delete(); } catch (Throwable ignored) { }
    }
    /** Leaves a mark that says the game went to the background. */
    @Override
    protected void onStop() {
        try { if (!isFinishing()) CrashLog.writeMarker(getApplicationContext(), CrashLog.BACKGROUND, "stop " + System.currentTimeMillis() + "\n"); } catch (Throwable ignored) { }
        super.onStop();
    }
    /* called by libtombi.so (runtime/launcher_exit.c) from the game thread: the pause menu / title QUIT entry */
    static void quitToLauncher() {
        final TombiActivity a = self;
        if (a == null) return;
        a.ui.post(new Runnable() { public void run() { a.quitGame("game menu"); } });
    }
    /** Reads the sticks and the analogue triggers. */
    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if (pad != null && e.getActionMasked() == MotionEvent.ACTION_MOVE && (e.getSource() & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) {
            pad.motion(e);
            lastPad = e.getDevice();
            if (dualshock()) {
                try { nativePadStick(stickByte(e.getAxisValue(MotionEvent.AXIS_X)), stickByte(e.getAxisValue(MotionEvent.AXIS_Y))); }
                catch (UnsatisfiedLinkError ignored) { }
            }
            for (int a : new int[]{MotionEvent.AXIS_LTRIGGER, MotionEvent.AXIS_RTRIGGER, MotionEvent.AXIS_BRAKE, MotionEvent.AXIS_GAS,
                    MotionEvent.AXIS_HAT_X, MotionEvent.AXIS_HAT_Y, MotionEvent.AXIS_Z, MotionEvent.AXIS_RZ}) {
                float v = e.getAxisValue(a);
                if (v > 0.5f) padSeen("a" + a + "+"); else if (v < -0.5f) padSeen("a" + a + "-");
                if (Math.abs(v) > 0.5f) touchHide();
            }
            if (padSend()) return true;
        }
        return super.dispatchGenericMotionEvent(e);
    }

    // ---- the on-screen controls (TouchPad; launcher: Controls > Touch controls) ----
    private final android.hardware.input.InputManager.InputDeviceListener devices = new android.hardware.input.InputManager.InputDeviceListener() {
        @Override public void onInputDeviceAdded(int id) { }
        @Override public void onInputDeviceChanged(int id) { }
        @Override public void onInputDeviceRemoved(int id) { if (touchAuto && !gamepadConnected()) touchShow(); }   // the controller went away
    };
    /** Adds the touch buttons, if the launcher asked for them. */
    private void setupTouch(Context app) {
        String mode = getIntent() != null ? getIntent().getStringExtra(EXTRA_TOUCH) : null;
        if (mode == null) mode = "off";   // only when the launcher asks for them (its other runs, e.g. the shader preview still, never)
        if ("off".equals(mode)) return;
        try {
            touch = new TouchPad(this);
            touch.setStyle(getIntent().getIntExtra(EXTRA_TOUCH_STYLE, 0));
            touch.setOpacity(getIntent().getIntExtra(EXTRA_TOUCH_ALPHA, 60) / 100f);
            touch.setSize(getIntent().getIntExtra(EXTRA_TOUCH_SIZE, 100));
            touch.setLayout(getIntent().getStringExtra(EXTRA_TOUCH_LAYOUT));   // (launcher: TouchEditActivity)
            touch.setListener(new TouchPad.Listener() { @Override public void changed(int bits) { touchBits = bits; padSend(); } });
            touchAuto = "auto".equals(mode);
            boolean pads = gamepadConnected();
            touch.setVisibility(touchAuto && pads ? View.GONE : View.VISIBLE);
            addContentView(touch, new android.view.ViewGroup.LayoutParams(-1, -1));
            if (touchAuto) {
                android.hardware.input.InputManager im = (android.hardware.input.InputManager) getSystemService(Context.INPUT_SERVICE);
                if (im != null) im.registerInputDeviceListener(devices, ui);
            }
            CrashLog.append(app, "touch controls: " + mode + ", style " + getIntent().getIntExtra(EXTRA_TOUCH_STYLE, 0) + (touchAuto ? (pads ? ", hidden (a controller is connected)" : ", shown (no controller)") : ""));
        } catch (Throwable t) {
            CrashLog.append(app, "touch controls failed, playing without them: " + CrashLog.stack(t));
            touch = null;
        }
    }
    /* a physical controller (the handheld's own, or one paired): auto mode starts without the overlay */
    static boolean gamepadConnected() {
        try {
            for (int id : InputDevice.getDeviceIds()) {
                InputDevice d = InputDevice.getDevice(id);
                if (d != null && !d.isVirtual() && (d.getSources() & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD) return true;
            }
        } catch (Throwable ignored) { }
        return false;
    }
    /* auto mode: a controller's button or stick hides the overlay (its fingers let go); a touch on the screen brings it back only
     * while no controller is connected ("Auto (no controller)": a handheld's built-in controller, e.g. the AYN Thor's, keeps it hidden) */
    private void touchHide() {
        if (touch == null || !touchAuto || touch.getVisibility() != View.VISIBLE) return;
        touch.releaseAll();
        touch.setVisibility(View.GONE);
    }
    /** Shows the touch buttons. */
    private void touchShow() {
        if (touch != null && touch.getVisibility() != View.VISIBLE) touch.setVisibility(View.VISIBLE);
    }
    /** Shows the touch buttons when the player touches the screen. */
    @Override
    public boolean dispatchTouchEvent(MotionEvent e) {
        // shown at the finger's down, before the dispatch picks the touch targets: this finger already presses a button
        if (touch != null && e.getActionMasked() == MotionEvent.ACTION_DOWN && touch.getVisibility() != View.VISIBLE
                && (quitDialog == null || !quitDialog.showing()) && !gamepadConnected()) touchShow();
        return super.dispatchTouchEvent(e);
    }
    /** Lets go of all the touch buttons. */
    @Override
    protected void onPause() {
        if (touch != null) touch.releaseAll();   // no button stays held while away
        super.onPause();
    }

    /* a 15 % dead zone, full deflection from 90 % (as runtime/sdl.c on the PC) */
    static int stickByte(float f) {
        float a = Math.abs(f);
        if (a < 0.15f) return 0x80;
        a = Math.min(1f, (a - 0.15f) / 0.75f);
        int r = (int) (a * 127.5f + 0.5f);
        return f < 0 ? Math.max(0, 0x80 - r) : Math.min(0xFF, 0x7F + r);
    }

    /* "se cuelga y se cierra": the UI thread blocked (an ANR) leaves its stack in the log every 5 s (at most 4 times) */
    private volatile long uiTick;
    /** Watches the interface's thread and writes to the log if it stops. */
    private void startUiWatchdog(final Context app) {
        uiTick = android.os.SystemClock.uptimeMillis();
        final Runnable tick = new Runnable() { @Override public void run() { uiTick = android.os.SystemClock.uptimeMillis(); } };
        Thread w = new Thread(new Runnable() {
            @Override public void run() {
                int reports = 0;
                while (reports < 4) {
                    try { Thread.sleep(1000); } catch (InterruptedException e) { return; }
                    ui.post(tick);
                    long late = android.os.SystemClock.uptimeMillis() - uiTick;
                    if (late < 5000 * (reports + 1)) continue;
                    reports++;
                    StringBuilder b = new StringBuilder("UI thread blocked for " + late / 1000 + " s (ANR?); its stack:");
                    for (StackTraceElement e : Looper.getMainLooper().getThread().getStackTrace()) b.append("\n    at ").append(e);
                    CrashLog.append(app, b.toString());
                }
            }
        }, "tombi-ui-watchdog");
        w.setDaemon(true);
        w.start();
    }

    /** Shows or hides the panel when the second screen changes. */
    private void updatePanel() {
        if (dm == null || isFinishing()) return;
        try {
            Display[] ds = dm.getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION);
            Display d = ds != null && ds.length > 0 ? ds[0] : null;
            if (panel != null && (d == null || panel.getDisplay().getDisplayId() != d.getDisplayId())) {
                try { panel.dismiss(); } catch (Throwable ignored) { }
                panel = null;
            }
            if (d != null && panel == null) {
                CrashLog.append(getApplicationContext(), "second screen: Presentation on display #" + d.getDisplayId() + " \"" + d.getName() + "\"");
                panel = new PanelPresentation(this, d);
                panel.show();
            }
        } catch (Throwable t) {   // InvalidDisplayException, BadTokenException, ...: play without the panel
            CrashLog.append(getApplicationContext(), "second screen: Presentation failed, playing without it: " + CrashLog.stack(t));
            panel = null;
        }
    }

    /** Closes the panel and ends the game. */
    @Override
    protected void onDestroy() {
        boolean finishing = isFinishing();
        CrashLog.append(getApplicationContext(), "TombiActivity.onDestroy (finishing " + finishing + ")");
        try { if (dm != null) dm.unregisterDisplayListener(listener); } catch (Throwable ignored) { }
        try { if (touchAuto) ((android.hardware.input.InputManager) getSystemService(Context.INPUT_SERVICE)).unregisterInputDeviceListener(devices); } catch (Throwable ignored) { }
        try { if (panel != null) panel.dismiss(); } catch (Throwable ignored) { }
        panel = null;
        if (finishing) { CrashLog.file(getApplicationContext(), CrashLog.RUNNING).delete(); markClean(); }   // a clean end ("crashed" stays if loader.c wrote it)
        super.onDestroy();
        // the ":game" process cannot start the game twice (the low range is reserved once, in JNI_OnLoad)
        // SIGKILL rather than System.exit: no atexit / static destructors racing the game thread (which may itself be in
        // exit() from port_quit), so the process is gone for sure before the launcher starts the next game
        if (finishing) android.os.Process.killProcess(android.os.Process.myPid());
    }

    /** The panel on the secondary display: polls the native buffer ~30 times a second and draws it scaled to fit.
     *  Not focusable, so the game keeps the controller and the keys. */
    static class PanelPresentation extends Presentation {
        /** The window of the panel on the second screen. */
        PanelPresentation(Context c, Display d) { super(c, d); }

        /** Sets up the window so that it does not take the focus from the game. */
        @Override
        protected void onCreate(Bundle b) {
            super.onCreate(b);
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL   // touchable, never takes the controller
                    | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            setContentView(new PanelView(getContext()));
            Immersive.hideBars(getWindow());   // a second screen that shows a navigation bar: the panel takes all of it
        }
    }

    static class PanelView extends View {
        private final ByteBuffer buf = ByteBuffer.allocateDirect(960 * 960 * 4);
        private final int[] dims = new int[2];
        private Bitmap bmp;
        private int seq;
        private boolean nativeReady = true, layoutSent;
        // nearest neighbour: the panel is pixel art.  new Paint() has FILTER_BITMAP_FLAG set on Android 9+ (bilinear: the
        // integer-scaled canvas came out blurred / "pixelated" on the AYN Thor), so it is cleared explicitly
        private final Paint paint = new Paint();
        { paint.setFilterBitmap(false); paint.setAntiAlias(false); paint.setDither(false); }
        private final Rect src = new Rect(), dst = new Rect();
        private final Runnable tick = new Runnable() {
            @Override public void run() { poll(); postDelayed(this, 33); }
        };

        /** The view that shows the panel's picture. */
        PanelView(Context c) { super(c); setBackgroundColor(Color.rgb(0x60, 0x50, 0x48)); }

        // the canvas follows the view's size (the display's, 1240 x 1080 on the Thor: canvas 413 x 360, k = 3)
        @Override protected void onSizeChanged(int w, int h, int ow, int oh) { super.onSizeChanged(w, h, ow, oh); layoutSent = false; }

        /** Starts to ask for the panel's picture. */
        @Override protected void onAttachedToWindow() { super.onAttachedToWindow(); post(tick); }
        /** Stops asking for the panel's picture. */
        @Override protected void onDetachedFromWindow() { removeCallbacks(tick); super.onDetachedFromWindow(); }

        /** Asks the game for the panel's picture and shows it if it has changed. */
        private void poll() {
            if (!nativeReady) return;
            try {
                if (!layoutSent && getWidth() > 0) { nativePanelLayout(getWidth(), getHeight()); layoutSent = true; }
                int s = nativePanelFrame(buf, dims, seq);
                if (s == 0) return;
                seq = s;
                int w = dims[0], h = dims[1];
                if (bmp == null || bmp.getWidth() != w || bmp.getHeight() != h) bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
                buf.rewind();
                buf.limit(w * h * 4);
                bmp.copyPixelsFromBuffer(buf);
                buf.clear();
                invalidate();
            } catch (UnsatisfiedLinkError e) {
                // the game has not registered the natives yet (it does on its first panel frame): try again later
                layoutSent = false;
            }
        }

        private int scale = 1;
        private boolean pinching;
        private float pinchDist;

        /** Sends the touches on the panel to the game. */
        @Override
        public boolean onTouchEvent(android.view.MotionEvent e) {
            int a = e.getActionMasked();
            if (bmp == null) return true;
            /* two fingers: a pinch (zoom on the map tab); the one-finger drag / tap is ended first and the rest of the
               gesture is ignored until every finger is up */
            if (e.getPointerCount() >= 2 && (a == android.view.MotionEvent.ACTION_POINTER_DOWN || a == android.view.MotionEvent.ACTION_MOVE)) {
                float dx = e.getX(1) - e.getX(0), dy = e.getY(1) - e.getY(0), d = (float) Math.sqrt(dx * dx + dy * dy);
                int mx = (int) (((e.getX(0) + e.getX(1)) / 2 - dst.left) / scale), my = (int) (((e.getY(0) + e.getY(1)) / 2 - dst.top) / scale);
                try {
                    if (!pinching) { pinching = true; nativePanelTouch(-10000, -10000, 1); }
                    else if (pinchDist > 8 && d > 8) nativePanelPinch(d / pinchDist, mx, my);
                } catch (UnsatisfiedLinkError ignored) {
                }
                pinchDist = d;
                return true;
            }
            if (a == android.view.MotionEvent.ACTION_DOWN) pinching = false;
            if (pinching) { if (a == android.view.MotionEvent.ACTION_UP || a == android.view.MotionEvent.ACTION_CANCEL) pinching = false; return true; }
            int act = a == android.view.MotionEvent.ACTION_DOWN ? 0 : a == android.view.MotionEvent.ACTION_UP ? 1
                    : a == android.view.MotionEvent.ACTION_MOVE ? 2 : -1;
            if (act < 0) return true;
            try {
                nativePanelTouch((int) ((e.getX() - dst.left) / scale), (int) ((e.getY() - dst.top) / scale), act);
            } catch (UnsatisfiedLinkError ignored) {
            }
            return true;
        }

        /** Draws the panel's picture, scaled by whole numbers. */
        @Override
        protected void onDraw(Canvas c) {
            if (bmp == null) return;
            int W = getWidth(), H = getHeight(), w = bmp.getWidth(), h = bmp.getHeight();
            int k = Math.max(1, Math.min(W / w, H / h));   // integer scale (the canvas is the display / k)
            int dw = w * k, dh = h * k;
            scale = k;
            src.set(0, 0, w, h);
            dst.set((W - dw) / 2, (H - dh) / 2, (W - dw) / 2 + dw, (H - dh) / 2 + dh);
            c.drawBitmap(bmp, src, dst, paint);
        }
    }
}
