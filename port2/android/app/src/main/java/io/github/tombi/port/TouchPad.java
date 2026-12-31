package io.github.tombi.port;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;

/**
 * The on-screen controls for devices without buttons (phones, tablets): a d-pad, the four face buttons, L1 / L2 /
 * R1 / R2 and Select / Start, drawn over the game's surface (TombiActivity adds it; launcher: Controls > "Touch
 * controls").  Multi-touch: each finger keeps the control it went down on (the d-pad follows the finger's direction
 * even past its edge, 8 ways; a finger on the face buttons slides from one to the next, and between two neighbours
 * presses both, for jump + attack); the buttons held go to the game as the pad's bits (PadMap.BITS, runtime/sdl.c
 * nativePadState) through the listener.  Sizes follow the screen's short side, so a phone and a tablet look alike.
 * Styles: 0 grey discs with the PlayStation symbols in their colours, 1 outlines only, 2 the launcher's colours,
 * 3 as 0 with a round d-pad.
 */
final class TouchPad extends View {
    static final int ACCENT = 0xffff6aa8, ACCENT_TEXT = 0xff4a1530, CREAM = 0xfffff8e6;   // the third style's pink, dark and cream
    static final int SELECT = 0x1, START = 0x8, UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80,
            L2 = 0x100, R2 = 0x200, L1 = 0x400, R1 = 0x800, TRIANGLE = 0x1000, CIRCLE = 0x2000, CROSS = 0x4000, SQUARE = 0x8000;
    static final int DPAD_BITS = UP | RIGHT | DOWN | LEFT;

    interface Listener { void changed(int bits); }

    private Listener listener;
    private int style;
    private float opacity = 0.6f;

    // ---- layout (onSizeChanged) ----
    private float u, dcx, dcy, dR, fcx, fcy, fOff, fR;
    /* face buttons: triangle (up), circle (right), cross (down), square (left) */
    private final float[] fx = new float[4], fy = new float[4];
    private static final int[] FACE = {TRIANGLE, CIRCLE, CROSS, SQUARE};
    /* the rectangle buttons: L1 L2 R1 R2 SELECT START */
    /* (L2 / R2 send the port's actions as the controller's triggers do, PadMap "zoom" / "turbo": the game reads
       neither button) */
    private static final int[] RECT_BITS = {L1, 0x10000, 0x20000, R1, SELECT, START};
    private static final String[] RECT_LABELS = {"L1", "L2", "R2", "R1", "SELECT", "START"};
    private final RectF[] rects = new RectF[6];

    // ---- fingers ----
    private static final int MAXP = 10;
    private final int[] pid = new int[MAXP];      // pointer id, -1 free
    private final int[] owner = new int[MAXP];    // 0 d-pad, 1 face buttons, 2 + i rects[i], -1 nothing
    private final int[] held = new int[MAXP];     // the bits this finger holds
    private int bits;

    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), line = new Paint(Paint.ANTI_ALIAS_FLAG), text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path path = new Path();

    /** Sets up the touch buttons. */
    TouchPad(Context c) {
        super(c);
        for (int i = 0; i < MAXP; i++) pid[i] = -1;
        for (int i = 0; i < rects.length; i++) rects[i] = new RectF();
        line.setStyle(Paint.Style.STROKE);
        line.setStrokeCap(Paint.Cap.ROUND);
        line.setStrokeJoin(Paint.Join.ROUND);
        text.setTextAlign(Paint.Align.CENTER);
        text.setTypeface(Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD));
        setHapticFeedbackEnabled(true);
    }

    /** Sets who gets the state of the buttons. */
    void setListener(Listener l) { listener = l; }
    /** Changes the look of the buttons. */
    void setStyle(int s) { style = s; invalidate(); }
    /** 0..1: how much of the controls shows (the pressed ones a bit more) */
    void setOpacity(float a) { opacity = Math.max(0.1f, Math.min(1f, a)); invalidate(); }
    /** The buttons that are held. */
    int bits() { return bits; }

    /** every finger lifted (the overlay hides, the activity pauses) */
    void releaseAll() {
        for (int i = 0; i < MAXP; i++) { pid[i] = -1; held[i] = 0; }
        update(false);
    }

    /** Places the buttons when the size of the screen changes. */
    @Override
    protected void onSizeChanged(int w, int h, int ow, int oh) {
        super.onSizeChanged(w, h, ow, oh);
        layout(w, h);
    }

    /* the six groups the player can move (launcher: "Move the touch controls", TouchEditActivity): the d-pad, the face
       buttons, L1 + L2, R2 + R1, Select, Start.  Their offsets from the default place, in units of u (a hundredth of the
       screen's short side, so a layout fits any screen), and the size of everything (1 = 100 %). */
    static final int GROUPS = 6;
    private final float[] offX = new float[GROUPS], offY = new float[GROUPS];
    private float size = 1f;
    private int lastW, lastH;

    /** "x,y;x,y;..." of the six groups (TombiActivity.EXTRA_TOUCH_LAYOUT, pref touch_layout); empty or bad: the defaults */
    void setLayout(String saved) {
        for (int g = 0; g < GROUPS; g++) { offX[g] = 0; offY[g] = 0; }
        if (saved != null && !saved.isEmpty()) {
            String[] p = saved.split(";");
            for (int g = 0; g < GROUPS && g < p.length; g++) {
                String[] xy = p[g].split(",");
                try { if (xy.length == 2) { offX[g] = Float.parseFloat(xy[0]); offY[g] = Float.parseFloat(xy[1]); } }
                catch (NumberFormatException ignored) { }
            }
        }
        relayout();
    }
    /** The places of the button groups, as text to save. */
    String layoutString() {
        StringBuilder b = new StringBuilder();
        for (int g = 0; g < GROUPS; g++) {
            if (g > 0) b.append(';');
            b.append(Math.round(offX[g] * 10) / 10f).append(',').append(Math.round(offY[g] * 10) / 10f);
        }
        return b.toString();
    }
    /** Checks if the player has not moved any group. */
    boolean isDefaultLayout() { for (int g = 0; g < GROUPS; g++) if (offX[g] != 0 || offY[g] != 0) return false; return true; }
    /** percent of the default size (TombiActivity.EXTRA_TOUCH_SIZE) */
    void setSize(int pct) { size = Math.max(0.5f, Math.min(2f, pct / 100f)); relayout(); }
    /** Places the buttons again and draws them. */
    private void relayout() { if (lastW > 0) layout(lastW, lastH); invalidate(); }

    /** Works out the place and size of every button for the size of the screen. */
    void layout(int W, int H) {
        lastW = W; lastH = H;
        u = Math.min(W, H) / 100f;           // one hundredth of the short side
        float k = size, m = 5 * u;           // m: the margin to the screen's edges
        dR = 17 * u * k;                     // the d-pad's radius
        fOff = 12 * u * k; fR = 6.8f * u * k;   // face buttons: their distance from the centre, their radius
        float sw = 15 * u * k, sh = 8.5f * u * k, top = m - 1 * u, gap = 2.5f * u * k;
        float pw = 16 * u * k, ph = 6.5f * u * k;
        float[] gx = new float[GROUPS], gy = new float[GROUPS];   // each group's centre, by default
        gx[0] = m + dR + 2 * u; gy[0] = H * 0.56f;                 // a bit below the middle of the height (the user, 2026-12-09)
        gx[1] = W - m - fOff - fR - 2 * u; gy[1] = gy[0];
        gx[2] = m + sw + gap / 2; gy[2] = top + sh / 2;            // L1 in the corner, L2 next to it
        gx[3] = W - m - sw - gap / 2; gy[3] = gy[2];               // R2, R1 in the corner
        gx[4] = gx[2]; gy[4] = H - ph / 2 - 2.5f * u;              // Select under L1 / L2, Start under R2 / R1, on the bottom edge
        gx[5] = gx[3]; gy[5] = gy[4];
        float[] hw = {dR, fOff + fR, sw + gap / 2, sw + gap / 2, pw / 2, pw / 2}, hh = {dR, fOff + fR, sh / 2, sh / 2, ph / 2, ph / 2};
        for (int g = 0; g < GROUPS; g++) {   // moved by the player, kept whole on the screen
            gx[g] = Math.max(hw[g], Math.min(W - hw[g], gx[g] + offX[g] * u));
            gy[g] = Math.max(hh[g], Math.min(H - hh[g], gy[g] + offY[g] * u));
        }
        dcx = gx[0]; dcy = gy[0];
        fcx = gx[1]; fcy = gy[1];
        fx[0] = fcx; fy[0] = fcy - fOff;
        fx[1] = fcx + fOff; fy[1] = fcy;
        fx[2] = fcx; fy[2] = fcy + fOff;
        fx[3] = fcx - fOff; fy[3] = fcy;
        rects[0].set(gx[2] - sw - gap / 2, gy[2] - sh / 2, gx[2] - gap / 2, gy[2] + sh / 2);   // L1
        rects[1].set(gx[2] + gap / 2, gy[2] - sh / 2, gx[2] + gap / 2 + sw, gy[2] + sh / 2);   // L2
        rects[2].set(gx[3] - sw - gap / 2, gy[3] - sh / 2, gx[3] - gap / 2, gy[3] + sh / 2);   // R2
        rects[3].set(gx[3] + gap / 2, gy[3] - sh / 2, gx[3] + gap / 2 + sw, gy[3] + sh / 2);   // R1
        rects[4].set(gx[4] - pw / 2, gy[4] - ph / 2, gx[4] + pw / 2, gy[4] + ph / 2);          // SELECT
        rects[5].set(gx[5] - pw / 2, gy[5] - ph / 2, gx[5] + pw / 2, gy[5] + ph / 2);          // START
    }

    // ---- moving the groups (TouchEditActivity) ----
    private boolean edit;
    private int dragGroup = -1;
    private float dragX, dragY;
    /** Turns on or off the mode in which the groups are moved. */
    void setEditMode(boolean e) { edit = e; dragGroup = -1; invalidate(); }
    /* the group under a finger: the owner of ownerAt, rectangles by pairs */
    private int groupAt(float x, float y) {
        int o = ownerAt(x, y);
        if (o < 0) return -1;
        if (o < 2) return o;
        int r = o - 2;
        return r < 2 ? 2 : r < 4 ? 3 : r;
    }
    /** Moves a group of buttons with the finger. */
    private boolean editTouch(MotionEvent e) {
        int a = e.getActionMasked();
        if (a == MotionEvent.ACTION_DOWN) {
            dragGroup = groupAt(e.getX(), e.getY());
            dragX = e.getX(); dragY = e.getY();
        } else if (a == MotionEvent.ACTION_MOVE && dragGroup >= 0) {
            offX[dragGroup] += (e.getX() - dragX) / u;
            offY[dragGroup] += (e.getY() - dragY) / u;
            dragX = e.getX(); dragY = e.getY();
            layout(lastW, lastH);
            // what the clamp kept on the screen is what is saved (no hidden offset past the edge)
            unclamp(dragGroup);
        } else if (a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_CANCEL) dragGroup = -1;
        invalidate();
        return true;
    }
    /* the offset that gives the group's clamped place */
    private void unclamp(int g) {
        float cx, cy;
        switch (g) {
            case 0: cx = dcx; cy = dcy; break;
            case 1: cx = fcx; cy = fcy; break;
            case 2: cx = (rects[0].left + rects[1].right) / 2; cy = rects[0].centerY(); break;
            case 3: cx = (rects[2].left + rects[3].right) / 2; cy = rects[2].centerY(); break;
            default: cx = rects[g].centerX(); cy = rects[g].centerY(); break;
        }
        offX[g] = 0; offY[g] = 0;
        layout(lastW, lastH);
        float bx, by;
        switch (g) {
            case 0: bx = dcx; by = dcy; break;
            case 1: bx = fcx; by = fcy; break;
            case 2: bx = (rects[0].left + rects[1].right) / 2; by = rects[0].centerY(); break;
            case 3: bx = (rects[2].left + rects[3].right) / 2; by = rects[2].centerY(); break;
            default: bx = rects[g].centerX(); by = rects[g].centerY(); break;
        }
        offX[g] = (cx - bx) / u; offY[g] = (cy - by) / u;
        layout(lastW, lastH);
    }
    /** The group that is being moved, or -1. */
    int dragGroup() { return dragGroup; }

    // ---- input ----
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (edit) return editTouch(e);
        int a = e.getActionMasked();
        switch (a) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                int k = e.getActionIndex(), slot = free();
                if (slot < 0) break;
                float x = e.getX(k), y = e.getY(k);
                pid[slot] = e.getPointerId(k);
                owner[slot] = ownerAt(x, y);
                held[slot] = bitsFor(owner[slot], x, y);
                break;
            }
            case MotionEvent.ACTION_MOVE:
                for (int k = 0; k < e.getPointerCount(); k++) {
                    int slot = slotOf(e.getPointerId(k));
                    if (slot >= 0) held[slot] = bitsFor(owner[slot], e.getX(k), e.getY(k));
                }
                break;
            case MotionEvent.ACTION_POINTER_UP: {
                int slot = slotOf(e.getPointerId(e.getActionIndex()));
                if (slot >= 0) { pid[slot] = -1; held[slot] = 0; }
                break;
            }
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_CANCEL:
                for (int i = 0; i < MAXP; i++) { pid[i] = -1; held[i] = 0; }
                break;
            default:
                return true;
        }
        update(true);
        return true;
    }

    /** A free place for a new finger, or -1. */
    private int free() { for (int i = 0; i < MAXP; i++) if (pid[i] < 0) return i; return -1; }
    /** The place of a finger, or -1. */
    private int slotOf(int id) { for (int i = 0; i < MAXP; i++) if (pid[i] == id) return i; return -1; }

    /** what a finger going down at (x, y) works: the closest control within reach */
    int ownerAt(float x, float y) {
        float pad = 2.5f * u;
        for (int i = 0; i < rects.length; i++) {
            RectF r = rects[i];
            if (x >= r.left - pad && x <= r.right + pad && y >= r.top - pad && y <= r.bottom + pad) return 2 + i;
        }
        if (dist(x, y, dcx, dcy) < dR * 1.45f) return 0;
        if (dist(x, y, fcx, fcy) < fOff + fR * 1.9f) return 1;
        return -1;
    }

    /** Buttons that a finger holds, by where it is. */
    int bitsFor(int own, float x, float y) {
        if (own == 0) {   // the d-pad: 8 ways from the centre, a small dead zone; past its edge it still steers
            float dx = x - dcx, dy = y - dcy;
            if (dx * dx + dy * dy < (dR * 0.22f) * (dR * 0.22f)) return 0;
            double ang = Math.toDegrees(Math.atan2(-dy, dx));   // 0 right, 90 up
            if (ang < 0) ang += 360;
            int sector = (int) Math.floor((ang + 22.5) / 45) % 8;   // 0 R, 1 UR, 2 U, 3 UL, 4 L, 5 DL, 6 D, 7 DR
            final int[] dir = {RIGHT, UP | RIGHT, UP, UP | LEFT, LEFT, DOWN | LEFT, DOWN, DOWN | RIGHT};
            return dir[sector];
        }
        if (own == 1) {   // the face buttons: the nearest; between two neighbours both
            if (dist(x, y, fcx, fcy) > fOff + fR * 2.6f) return 0;   // slid far away: nothing
            int b1 = -1, b2 = -1;
            float d1 = 1e9f, d2 = 1e9f;
            for (int i = 0; i < 4; i++) {
                float d = dist(x, y, fx[i], fy[i]);
                if (d < d1) { d2 = d1; b2 = b1; d1 = d; b1 = i; }
                else if (d < d2) { d2 = d; b2 = i; }
            }
            int r = FACE[b1];
            // two neighbours (not opposite) about as close: the finger is on the gap between them
            if (b2 >= 0 && (b1 + b2) % 2 == 1 && d2 < d1 * 1.22f && d2 < fR * 1.45f) r |= FACE[b2];
            return r;
        }
        if (own >= 2) {   // a rectangle: held while the finger stays on it
            RectF rr = rects[own - 2];
            float pad = 4 * u;
            return x >= rr.left - pad && x <= rr.right + pad && y >= rr.top - pad && y <= rr.bottom + pad ? RECT_BITS[own - 2] : 0;
        }
        return 0;
    }

    /** fingers for a picture of the controls in use (render test): the d-pad up-right, between cross and square, R1 */
    float[][] demoFingers() {
        float d = dR * 0.7f;
        return new float[][]{{dcx + d * 0.7071f, dcy - d * 0.7071f}, {(fx[2] + fx[3]) / 2, (fy[2] + fy[3]) / 2}, {rects[3].centerX(), rects[3].centerY()}};
    }

    /** Box around a group of buttons. */
    RectF groupBox(int g) {
        float p = 1.5f * u;
        switch (g) {
            case 0: return new RectF(dcx - dR - p, dcy - dR - p, dcx + dR + p, dcy + dR + p);
            case 1: { float e = fOff + fR + p; return new RectF(fcx - e, fcy - e, fcx + e, fcy + e); }
            case 2: return new RectF(rects[0].left - p, rects[0].top - p, rects[1].right + p, rects[1].bottom + p);
            case 3: return new RectF(rects[2].left - p, rects[2].top - p, rects[3].right + p, rects[3].bottom + p);
            default: { RectF r = new RectF(rects[g]); r.inset(-p, -p); return r; }
        }
    }

    /** Distance between two points. */
    private static float dist(float x, float y, float cx, float cy) { float dx = x - cx, dy = y - cy; return (float) Math.sqrt(dx * dx + dy * dy); }

    /** Joins the buttons of all the fingers and tells the listener if they changed. */
    private void update(boolean haptic) {
        int b = 0;
        for (int i = 0; i < MAXP; i++) if (pid[i] >= 0) b |= held[i];
        if (b == bits) return;
        int pressed = b & ~bits;
        bits = b;
        if (haptic && pressed != 0) { try { performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); } catch (Throwable ignored) { } }
        if (listener != null) listener.changed(b);
        invalidate();
    }

    // ---- drawing ----
    private static final int[] SYMBOL = {0xff3ddc97, 0xffff6b6b, 0xff7fb3ff, 0xffff8fd0};   // triangle, circle, cross, square

    /* while a button of a kind is held the others of that kind fade (the user, 2026-12-09): face buttons, shoulders, Select / Start */
    private static final float FADE = 0.35f;
    private float fade = 1f;
    private int a(int color, float k) {   // the colour at the overlay's opacity (times k)
        int al = Math.round(Color.alpha(color) * Math.max(0f, Math.min(1f, opacity * k * fade)));
        return (color & 0x00ffffff) | (al << 24);
    }

    /** Draws the buttons. */
    @Override
    protected void onDraw(Canvas c) {
        if (u <= 0) layout(getWidth(), getHeight());
        fade = 1f;
        drawDpad(c);
        boolean anyFace = (bits & (TRIANGLE | CIRCLE | CROSS | SQUARE)) != 0;
        for (int i = 0; i < 4; i++) { boolean on = (bits & FACE[i]) != 0; fade = anyFace && !on ? FADE : 1f; drawFace(c, i, on); }
        boolean anyShoulder = (bits & (L1 | L2 | R1 | R2)) != 0, anyMid = (bits & (SELECT | START)) != 0;
        for (int i = 0; i < rects.length; i++) {
            boolean on = (bits & RECT_BITS[i]) != 0;
            fade = !on && (i < 4 ? anyShoulder : anyMid) ? FADE : 1f;
            drawRect(c, i, on);
        }
        fade = 1f;
        if (edit && dragGroup >= 0) {   // the group being moved: a frame around it
            RectF r = groupBox(dragGroup);
            line.setStrokeWidth(Math.max(2f, 0.6f * u)); line.setColor(ACCENT);
            c.drawRoundRect(r, 2 * u, 2 * u, line);
        }
    }

    /** Colour inside a button. */
    private int baseFill(boolean on) {
        switch (style) {
            case 1: return on ? a(0xffffffff, 0.55f) : 0;
            case 2: return on ? a(ACCENT, 1.1f) : a(0xff1d4424, 0.85f);
            default: return on ? a(0xffbfbfbf, 0.9f) : a(0xff1a1a1a, 0.75f);
        }
    }
    /** Colour of the edge of a button. */
    private int rim(boolean on) {
        switch (style) {
            case 1: return a(0xffffffff, on ? 1.2f : 1f);
            case 2: return a(CREAM, on ? 1.2f : 0.9f);
            default: return a(0xffffffff, on ? 1.1f : 0.55f);
        }
    }
    /** Colour of the symbol of a button. */
    private int glyph(int i, boolean on) {
        switch (style) {
            case 1: return a(0xffffffff, on ? 1.3f : 1f);
            case 2: return a(on ? ACCENT_TEXT : CREAM, 1.3f);
            default: return a(on ? 0xffffffff : SYMBOL[i], 1.3f);
        }
    }

    /** Draws the direction buttons. */
    private void drawDpad(Canvas c) {
        float rimW = Math.max(1.5f, 0.55f * u);
        if (style == 3) {   // round: a base and a knob that moves to the direction held
            fill.setColor(baseFill(false));
            c.drawCircle(dcx, dcy, dR, fill);
            line.setStrokeWidth(rimW); line.setColor(rim(false));
            c.drawCircle(dcx, dcy, dR, line);
            float kx = 0, ky = 0;
            if ((bits & UP) != 0) ky -= 1;
            if ((bits & DOWN) != 0) ky += 1;
            if ((bits & LEFT) != 0) kx -= 1;
            if ((bits & RIGHT) != 0) kx += 1;
            float n = (float) Math.sqrt(kx * kx + ky * ky);
            if (n > 0) { kx /= n; ky /= n; }
            float kr = dR * 0.45f, off = dR - kr - u;
            boolean on = (bits & DPAD_BITS) != 0;
            fill.setColor(on ? a(0xffbfbfbf, 0.9f) : a(0xff4a4a4a, 0.85f));
            c.drawCircle(dcx + kx * off, dcy + ky * off, kr, fill);
            c.drawCircle(dcx + kx * off, dcy + ky * off, kr, line);
            for (int d = 0; d < 4; d++) arrow(c, d, dR * 0.8f, 2.2f * u, a(0xffffffff, 0.9f));
            return;
        }
        // a cross: four arms; the held ones lit
        float arm = dR * 0.36f;   // half the arm's width
        path.reset();
        path.moveTo(dcx - arm, dcy - dR); path.lineTo(dcx + arm, dcy - dR); path.lineTo(dcx + arm, dcy - arm);
        path.lineTo(dcx + dR, dcy - arm); path.lineTo(dcx + dR, dcy + arm); path.lineTo(dcx + arm, dcy + arm);
        path.lineTo(dcx + arm, dcy + dR); path.lineTo(dcx - arm, dcy + dR); path.lineTo(dcx - arm, dcy + arm);
        path.lineTo(dcx - dR, dcy + arm); path.lineTo(dcx - dR, dcy - arm); path.lineTo(dcx - arm, dcy - arm);
        path.close();
        fill.setColor(baseFill(false));
        c.drawPath(path, fill);
        final int[] dirBit = {UP, RIGHT, DOWN, LEFT};
        for (int d = 0; d < 4; d++) if ((bits & dirBit[d]) != 0) {
            fill.setColor(baseFill(true));
            float x0, y0, x1, y1;
            switch (d) {
                case 0: x0 = dcx - arm; y0 = dcy - dR; x1 = dcx + arm; y1 = dcy - arm; break;
                case 1: x0 = dcx + arm; y0 = dcy - arm; x1 = dcx + dR; y1 = dcy + arm; break;
                case 2: x0 = dcx - arm; y0 = dcy + arm; x1 = dcx + arm; y1 = dcy + dR; break;
                default: x0 = dcx - dR; y0 = dcy - arm; x1 = dcx - arm; y1 = dcy + arm; break;
            }
            c.drawRect(x0, y0, x1, y1, fill);
        }
        line.setStrokeWidth(rimW); line.setColor(rim(false));
        c.drawPath(path, line);
        for (int d = 0; d < 4; d++) arrow(c, d, dR * 0.68f, 2.4f * u, (bits & dirBit[d]) != 0 && style != 1 ? a(0xff1a1a1a, 1.3f) : a(style == 2 ? CREAM : 0xffffffff, 1.1f));
    }

    /* a small triangle pointing d (0 up, 1 right, 2 down, 3 left) at distance r from the d-pad's centre */
    private void arrow(Canvas c, int d, float r, float s, int color) {
        float[] dx = {0, 1, 0, -1}, dy = {-1, 0, 1, 0};
        float cx = dcx + dx[d] * r, cy = dcy + dy[d] * r;
        float px = -dy[d], py = dx[d];   // across
        path.reset();
        path.moveTo(cx + dx[d] * s, cy + dy[d] * s);
        path.lineTo(cx - dx[d] * s * 0.6f + px * s, cy - dy[d] * s * 0.6f + py * s);
        path.lineTo(cx - dx[d] * s * 0.6f - px * s, cy - dy[d] * s * 0.6f - py * s);
        path.close();
        fill.setColor(color);
        c.drawPath(path, fill);
    }

    /** Draws one of the four round buttons. */
    private void drawFace(Canvas c, int i, boolean on) {
        float x = fx[i], y = fy[i];
        fill.setColor(baseFill(on));
        if (Color.alpha(fill.getColor()) > 0) c.drawCircle(x, y, fR, fill);
        line.setStrokeWidth(Math.max(1.5f, 0.55f * u)); line.setColor(rim(on));
        c.drawCircle(x, y, fR, line);
        // the symbol
        float s = fR * 0.5f;
        line.setColor(glyph(i, on));
        line.setStrokeWidth(Math.max(2f, 0.75f * u));
        switch (i) {
            case 0:   // triangle
                path.reset();
                path.moveTo(x, y - s * 1.05f);
                path.lineTo(x + s * 0.95f, y + s * 0.62f);
                path.lineTo(x - s * 0.95f, y + s * 0.62f);
                path.close();
                c.drawPath(path, line);
                break;
            case 1: c.drawCircle(x, y, s * 0.88f, line); break;   // circle
            case 2:   // cross
                c.drawLine(x - s * 0.8f, y - s * 0.8f, x + s * 0.8f, y + s * 0.8f, line);
                c.drawLine(x - s * 0.8f, y + s * 0.8f, x + s * 0.8f, y - s * 0.8f, line);
                break;
            default: c.drawRect(x - s * 0.75f, y - s * 0.75f, x + s * 0.75f, y + s * 0.75f, line); break;   // square
        }
    }

    /** Draws one of the long buttons (shoulders, Start, Select). */
    private void drawRect(Canvas c, int i, boolean on) {
        RectF r = rects[i];
        float rad = r.height() / 2;
        fill.setColor(baseFill(on));
        if (Color.alpha(fill.getColor()) > 0) c.drawRoundRect(r, rad, rad, fill);
        line.setStrokeWidth(Math.max(1.5f, 0.5f * u)); line.setColor(rim(on));
        c.drawRoundRect(r, rad, rad, line);
        boolean small = i >= 4;
        text.setTextSize(small ? 2.9f * u : 3.8f * u);
        text.setColor(style == 2 ? a(on ? ACCENT_TEXT : CREAM, 1.3f)
                : a(on && style != 1 ? 0xff1a1a1a : 0xffffffff, 1.2f));
        Paint.FontMetrics fm = text.getFontMetrics();
        c.drawText(RECT_LABELS[i], r.centerX(), r.centerY() - (fm.ascent + fm.descent) / 2, text);
    }
}
