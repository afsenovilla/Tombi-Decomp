package io.github.tombi.port;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.Build;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextPaint;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;

/**
 * A dialog drawn in the launcher's own look (Skin.java) instead of the system AlertDialog: a cream window of the game's
 * menu over the dimmed screen, the title in Luckiest Guy, the message in Nunito, and the choices as the launcher's wooden
 * buttons (the focused one with the gold line around it).
 * An overlay View laid over the activity's content (the launcher's LauncherView, the game's SDL surface), GONE until
 * show(); it eats every touch while shown.  Keys come from the activity (key()): D-pad moves between the buttons,
 * A / Enter chooses, B / Back / Esc is the cancel choice.  Same 1280x720 virtual space scaled to the view as the
 * launcher.
 */
final class SelvaDialog extends View {
    String title, msg;
    String[] btns = new String[0];
    Runnable[] acts = new Runnable[0];
    RectF[] r = new RectF[0];
    int cancel, focus, pressed = -1;
    final RectF panel = new RectF(), tmp = new RectF();
    final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    final TextPaint tp = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    final Typeface titleFont, nunito;
    Skin sk;
    float s = 1, ox, oy;
    StaticLayout body;
    boolean stacked;

    /** Loads the fonts of the dialog. */
    SelvaDialog(Context c) {
        super(c);
        Typeface n = font(c, "fonts/Nunito.ttf", 800);
        titleFont = Skin.titleFont(c);
        nunito = n != null ? n : Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD);
        setVisibility(GONE);
    }

    /** Loads a font of the app with a given weight. */
    static Typeface font(Context c, String path, int weight) {
        try {
            if (weight > 0 && Build.VERSION.SDK_INT >= 26)
                return new Typeface.Builder(c.getAssets(), path).setFontVariationSettings("'wght' " + weight).build();
            return Typeface.createFromAsset(c.getAssets(), path);
        } catch (Exception e) { return null; }
    }

    /** shows the dialog (replacing one already shown): title (null: none), message, the buttons and what each does
     *  (null: just close), the index B / Back chooses.  Focus starts on the first button. */
    void show(String title, String msg, String[] btns, Runnable[] acts, int cancel) {
        show(title, msg, btns, acts, cancel, 0);
    }
    /** ... with the focus starting on button `focus` */
    void show(String title, String msg, String[] btns, Runnable[] acts, int cancel, int focus) {
        this.title = title; this.msg = msg == null ? "" : msg; this.btns = btns; this.acts = acts;
        this.cancel = Math.max(0, Math.min(cancel, btns.length - 1));
        r = new RectF[btns.length];
        for (int i = 0; i < r.length; i++) r[i] = new RectF();
        this.focus = Math.max(0, Math.min(focus, btns.length - 1)); pressed = -1; body = null;
        sk = Skin.of(getContext());
        setVisibility(VISIBLE);
        bringToFront();
        invalidate();
    }

    /** Checks if the dialog is open. */
    boolean showing() { return getVisibility() == VISIBLE; }

    /** closes the dialog and runs button i's action (which may show another dialog) */
    void choose(int i) {
        setVisibility(GONE);
        Runnable a = i >= 0 && i < acts.length ? acts[i] : null;
        if (a != null) a.run();
    }
    /** Closes the dialog as with its cancel button. */
    void cancel() { choose(cancel); }

    /** a key pressed while shown (always consumed).  A held key's repeats move the focus but never choose, so
     *  holding A on one dialog does not also answer the next one. */
    boolean key(int code, int repeat) {
        int n = btns.length;
        if (n == 0) { setVisibility(GONE); return true; }
        switch (code) {
            case KeyEvent.KEYCODE_DPAD_LEFT: case KeyEvent.KEYCODE_DPAD_UP:
                focus = (focus + n - 1) % n; break;
            case KeyEvent.KEYCODE_DPAD_RIGHT: case KeyEvent.KEYCODE_DPAD_DOWN:
                focus = (focus + 1) % n; break;
            case KeyEvent.KEYCODE_BUTTON_A: case KeyEvent.KEYCODE_DPAD_CENTER: case KeyEvent.KEYCODE_ENTER:
            case KeyEvent.KEYCODE_NUMPAD_ENTER: case KeyEvent.KEYCODE_SPACE: case KeyEvent.KEYCODE_BUTTON_START:
                if (repeat == 0) choose(focus);
                break;
            case KeyEvent.KEYCODE_BUTTON_B: case KeyEvent.KEYCODE_BACK: case KeyEvent.KEYCODE_ESCAPE:
                if (repeat == 0) cancel();
                break;
            default:
                return true;
        }
        invalidate();
        return true;
    }

    /** Handles the finger on the buttons. */
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        float x = (e.getX() - ox) / s, y = (e.getY() - oy) / s;
        int hit = -1;
        for (int i = 0; i < r.length; i++) {
            tmp.set(r[i]); tmp.inset(-6, -8);   // a little slack around the buttons
            if (tmp.contains(x, y)) hit = i;
        }
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                pressed = hit;
                if (hit >= 0) focus = hit;
                invalidate();
                break;
            case MotionEvent.ACTION_UP:
                if (hit >= 0 && hit == pressed) { pressed = -1; choose(hit); }
                else { pressed = -1; invalidate(); }
                break;
            case MotionEvent.ACTION_CANCEL:
                pressed = -1; invalidate();
                break;
        }
        return true;
    }

    // ---- drawing ----
    static final float W = 840, PAD = 44, BTN_H = 62, BTN_GAP = 22;

    /** Sets the font, the size and the colour of the text. */
    void text(Typeface tf, float size, int color) {
        p.setTypeface(tf); p.setTextSize(size); p.setColor(color); p.setLetterSpacing(0);
        p.setTextAlign(Paint.Align.CENTER); p.setStyle(Paint.Style.FILL);
    }

    /** Splits the message into lines with that size of text. */
    @SuppressWarnings("deprecation")
    StaticLayout layoutBody(float size) {
        tp.setTypeface(nunito); tp.setTextSize(size); tp.setColor(Skin.INK);
        tp.setTextAlign(Paint.Align.LEFT);
        return new StaticLayout(msg, tp, (int) (W - 2 * PAD), Layout.Alignment.ALIGN_CENTER, 1.15f, 0, false);
    }

    /** Draws the dialog. */
    @Override
    protected void onDraw(Canvas c) {
        int w = getWidth(), h = getHeight();
        s = Math.min(w / 1280f, h / 720f);
        ox = Math.round((w - 1280 * s) / 2); oy = Math.round((h - 720 * s) / 2);
        c.drawColor(0xb0000000);
        c.save();
        c.translate(ox, oy);
        c.scale(s, s);
        int n = btns.length;
        // buttons: one row when they fit, else one under the other
        text(nunito, 24, Skin.PAPER);
        float rowW = -BTN_GAP;
        float[] bw = new float[n];
        for (int i = 0; i < n; i++) { bw[i] = Math.max(190, p.measureText(btns[i]) + 70); rowW += bw[i] + BTN_GAP; }
        stacked = rowW > W - 2 * PAD;
        float btnsH = n == 0 ? 0 : stacked ? n * BTN_H + (n - 1) * BTN_GAP : BTN_H;
        float titleH = title == null ? 0 : 72;
        // the message, shrunk until the panel fits the screen
        float size = 23, maxH = 690 - (PAD + titleH + 26 + btnsH + PAD + 8);
        if (body == null) {
            body = layoutBody(size);
            while (body.getHeight() > maxH && size > 13) { size -= 1.5f; body = layoutBody(size); }
        }
        float bodyH = msg.isEmpty() ? 0 : body.getHeight();
        float ph = PAD + titleH + bodyH + (n > 0 ? 34 : 0) + btnsH + PAD;
        float top = Math.max(12, 360 - ph / 2);
        panel.set(640 - W / 2, top, 640 + W / 2, top + ph);
        if (sk == null) sk = Skin.of(getContext());
        sk.window(c, s, panel);
        float y = panel.top + PAD;
        if (title != null) {   // shrunk to the panel
            Skin.titlePaint(p, titleFont, title, 42); p.setColor(Skin.TITLE); p.setTextAlign(Paint.Align.CENTER);
            float tw = p.measureText(title), mw = W - 2 * PAD;
            if (tw > mw) p.setTextSize(p.getTextSize() * mw / tw);
            c.drawText(title, 640, y + 38, p);
            y += titleH;
        }
        if (!msg.isEmpty()) {
            c.save();
            c.translate(panel.left + PAD, y);
            body.draw(c);
            c.restore();
            y += bodyH;
        }
        y += 34;
        float x = 640 - rowW / 2;
        for (int i = 0; i < n; i++) {
            if (stacked) r[i].set(640 - 300, y, 640 + 300, y + BTN_H);
            else { r[i].set(x, y, x + bw[i], y + BTN_H); x += bw[i] + BTN_GAP; }
            boolean f = i == focus;
            Skin.button(c, p, r[i], false, i == pressed, f);
            text(nunito, 24, f ? Skin.GOLD : Skin.PAPER);
            float tw = p.measureText(btns[i]), mw = r[i].width() - 40;
            if (tw > mw) p.setTextSize(24 * mw / tw);
            c.drawText(btns[i], r[i].centerX(), r[i].centerY() - (p.descent() + p.ascent()) / 2, p);
            if (stacked) y += BTN_H + BTN_GAP;
        }
        c.restore();
    }
}
