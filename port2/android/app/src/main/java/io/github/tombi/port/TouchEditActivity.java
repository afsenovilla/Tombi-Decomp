package io.github.tombi.port;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;

/** The launcher's "Move the touch controls": the touch controls (TouchPad, in edit mode) over the place the game's
 *  picture takes; a finger drags a group (d-pad, face buttons, L1 + L2, R2 + R1, Select, Start).  "Reset" puts them
 *  back, "Done" / Back saves (launcher prefs touch_layout, handed to the game as TombiActivity.EXTRA_TOUCH_LAYOUT). */
public class TouchEditActivity extends Activity {
    private SharedPreferences prefs;
    private EditView view;

    /** Opens the editor of the touch buttons. */
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        prefs = getSharedPreferences("launcher", MODE_PRIVATE);
        view = new EditView(this, prefs);
        setContentView(view);
    }
    /* the whole screen while the controls are moved, as in the game (Immersive.hideBars) */
    @Override
    public void onWindowFocusChanged(boolean f) {
        super.onWindowFocusChanged(f);
        if (f) Immersive.hideBars(getWindow());
    }
    /** Saves the layout when the editor closes. */
    @Override
    protected void onPause() { save(); super.onPause(); }
    /** Saves the layout of the touch buttons. */
    void save() {
        if (view != null) prefs.edit().putString("touch_layout", view.pad.isDefaultLayout() ? "" : view.pad.layoutString()).apply();
    }

    static class EditView extends View {
        final TouchPad pad;
        final RectF reset = new RectF(), done = new RectF();
        final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        final Typeface nunito;
        final Context words;        // in the launcher's language
        private int pressed = -1;   // 0 reset, 1 done

        /** The view of the editor, with its fonts and texts. */
        EditView(Context c, SharedPreferences prefs) {
            super(c);
            words = LauncherActivity.uiContext(c);
            Typeface n = SelvaDialog.font(c, "fonts/Nunito.ttf", 800);
            nunito = n != null ? n : Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD);
            pad = new TouchPad(c);
            pad.setStyle(prefs.getInt("touch_style", 0));
            int[] alpha = LauncherActivity.TOUCH_ALPHA;
            int ai = prefs.getInt("touch_alpha", 4);
            pad.setOpacity((ai >= 0 && ai < alpha.length ? alpha[ai] : 60) / 100f);
            int[] size = LauncherActivity.TOUCH_SIZE;
            int si = prefs.getInt("touch_size", LauncherActivity.TOUCH_SIZE_DEFAULT);
            pad.setSize(si >= 0 && si < size.length ? size[si] : 100);
            pad.setLayout(prefs.getString("touch_layout", ""));
            pad.setEditMode(true);
        }

        /** Places the touch buttons and the editor's own buttons for the size of the screen. */
        @Override
        protected void onSizeChanged(int w, int h, int ow, int oh) {
            super.onSizeChanged(w, h, ow, oh);
            pad.measure(MeasureSpec.makeMeasureSpec(w, MeasureSpec.EXACTLY), MeasureSpec.makeMeasureSpec(h, MeasureSpec.EXACTLY));
            pad.layout(0, 0, w, h);
        }

        /** Moves the touch buttons and presses the editor's own buttons. */
        @Override
        public boolean onTouchEvent(MotionEvent e) {
            int a = e.getActionMasked();
            float x = e.getX(), y = e.getY();
            if (a == MotionEvent.ACTION_DOWN && pad.dragGroup() < 0) {
                pressed = reset.contains(x, y) ? 0 : done.contains(x, y) ? 1 : -1;
                if (pressed >= 0) { invalidate(); return true; }
            }
            if (pressed >= 0) {
                if (a == MotionEvent.ACTION_UP) {
                    if (pressed == 0 && reset.contains(x, y)) pad.setLayout("");
                    if (pressed == 1 && done.contains(x, y)) ((Activity) getContext()).finish();
                    pressed = -1;
                } else if (a == MotionEvent.ACTION_CANCEL) pressed = -1;
                invalidate();
                return true;
            }
            pad.onTouchEvent(e);
            invalidate();
            return true;
        }

        /** Draws the game's area, the touch buttons and the editor's own buttons. */
        @Override
        protected void onDraw(Canvas c) {
            int W = getWidth(), H = getHeight();
            float u = Math.min(W, H) / 100f;
            c.drawColor(0xff4a3a32);
            // where the game's picture goes (4:3, fitted)
            float gw = Math.min(W, H * 4f / 3f), gh = gw * 3 / 4;
            RectF g = new RectF((W - gw) / 2, (H - gh) / 2, (W + gw) / 2, (H + gh) / 2);
            p.setStyle(Paint.Style.FILL);
            p.setColor(0xff2e2420);
            c.drawRect(g, p);
            p.setTypeface(nunito);
            p.setTextAlign(Paint.Align.CENTER);
            p.setColor(Skin.PAPER);
            p.setTextSize(4.2f * u);
            String hint = words.getString(R.string.touch_edit_hint);
            c.drawText(hint, W / 2f, H * 0.36f, p);
            p.setTextSize(3.2f * u);
            p.setAlpha(170);
            c.drawText(words.getString(R.string.touch_edit_game), W / 2f, H * 0.36f + 6 * u, p);
            p.setAlpha(255);
            pad.draw(c);
            // the two buttons, under the middle of the hint
            p.setTextSize(3.6f * u);
            String rs = words.getString(R.string.touch_reset), ds = words.getString(R.string.touch_done);
            float bh = 9 * u, rw = p.measureText(rs) + 8 * u, dw = p.measureText(ds) + 8 * u, gap = 3 * u, y0 = H * 0.36f + 13 * u;
            float x0 = W / 2f - (rw + dw + gap) / 2;
            reset.set(x0, y0, x0 + rw, y0 + bh);
            done.set(x0 + rw + gap, y0, x0 + rw + gap + dw, y0 + bh);
            button(c, reset, rs, false, pressed == 0);
            button(c, done, ds, true, pressed == 1);
        }
        /** Draws one of the editor's own buttons. */
        private void button(Canvas c, RectF r, String s, boolean green, boolean down) {
            Skin.button(c, p, r, green, down, false);
            p.setColor(Skin.PAPER);
            c.drawText(s, r.centerX(), r.centerY() - (p.descent() + p.ascent()) / 2, p);
        }
    }
}
