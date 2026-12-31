package io.github.tombi.port;

/** render harness stub: the constants LauncherActivity uses (the real one extends SDL's SDLActivity) */
public class TombiActivity extends android.app.Activity {
    public static final String EXTRA_ARGS = "io.github.tombi.port.ARGS";
    public static final String EXTRA_PADMAP = "io.github.tombi.port.PADMAP";
    public static final String EXTRA_TOUCH = "io.github.tombi.port.TOUCH";
    public static final String EXTRA_TOUCH_STYLE = "io.github.tombi.port.TOUCH_STYLE";
    public static final String EXTRA_TOUCH_ALPHA = "io.github.tombi.port.TOUCH_ALPHA";
    public static final String EXTRA_TOUCH_SIZE = "io.github.tombi.port.TOUCH_SIZE";
    public static final String EXTRA_TOUCH_LAYOUT = "io.github.tombi.port.TOUCH_LAYOUT";
    /** Does nothing: this stand-in is only for the renders made on the PC. */
    static void vibrate(android.os.Vibrator v, int amp, int ms) { }
}
