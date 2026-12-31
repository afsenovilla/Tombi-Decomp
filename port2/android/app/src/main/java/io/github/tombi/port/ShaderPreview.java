package io.github.tombi.port;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;

/** The Filters page's shader previews (docs/PORT.md "RetroArch shaders"): libtombishader.so (port2/android/
 *  shaderprev.c) runs the port's own preset engine on an OpenGL ES 3 context of the launcher process, over one still of
 *  the user's game (made once by the game itself: LauncherActivity.makePreviewSource), as the PC launcher's previews. */
final class ShaderPreview {
    static final boolean LOADED;
    static {
        boolean ok;
        try { System.loadLibrary("tombishader"); ok = true; } catch (Throwable t) { ok = false; }
        LOADED = ok;
    }
    /** the game's frame the previews start from (tools/shader_presets.py SOURCE_FRAME: debug select 0:0, frame 1700) */
    static final int SOURCE_FRAME = 1700;

    /** preset ("" / null: the frame as it is), params "NAME=VALUE;...": 0 drawn, 1 drawn without the preset (it
     *  failed), -1 no OpenGL ES 3 */
    static native int render(String preset, String params, byte[] src, int w, int h, byte[] dst, int W, int H);

    /** a LUT picture of a preset, for shaderprev.c: {w, h, ARGB...}, null if it does not decode */
    static int[] png(String path) {
        try {
            BitmapFactory.Options o = new BitmapFactory.Options();
            o.inScaled = false; o.inPreferredConfig = Bitmap.Config.ARGB_8888; o.inPremultiplied = false;
            Bitmap b = BitmapFactory.decodeFile(path, o);
            if (b == null) return null;
            int w = b.getWidth(), h = b.getHeight();
            int[] out = new int[2 + w * h];
            out[0] = w; out[1] = h;
            b.getPixels(out, 2, w, 0, 0, w, h);
            b.recycle();
            return out;
        } catch (Throwable t) { return null; }
    }

    /** Folder with the pictures of the previews. */
    static File dir(File filesDir) { return new File(new File(filesDir, "shaders"), "previews"); }
    /** The picture of the game used for the previews. */
    static File source(File filesDir) { return new File(dir(filesDir), String.format(java.util.Locale.ROOT, "frame_%06d.png", SOURCE_FRAME)); }

    /** one preview, W x H (the whole picture at 4:3, as the game shows it), into out (PNG); false when it could not
     *  be drawn (the reason is in logcat, tag tombishader) */
    static boolean make(File src, String preset, String params, int W, int H, File out) {
        if (!LOADED) return false;
        BitmapFactory.Options o = new BitmapFactory.Options();
        o.inScaled = false; o.inPreferredConfig = Bitmap.Config.ARGB_8888;
        Bitmap s = BitmapFactory.decodeFile(src.getAbsolutePath(), o);
        if (s == null) return false;
        int w = s.getWidth(), h = s.getHeight();
        int[] px = new int[w * h];
        s.getPixels(px, 0, w, 0, 0, w, h);
        s.recycle();
        byte[] rgba = new byte[w * h * 4];
        for (int i = 0; i < px.length; i++) {
            int c = px[i];
            rgba[4 * i] = (byte) (c >> 16); rgba[4 * i + 1] = (byte) (c >> 8); rgba[4 * i + 2] = (byte) c; rgba[4 * i + 3] = (byte) 0xff;
        }
        byte[] dst = new byte[W * H * 4];
        int rc = render(preset == null ? "" : preset, params == null ? "" : params, rgba, w, h, dst, W, H);
        if (rc != 0) return false;
        int[] op = new int[W * H];
        for (int i = 0; i < op.length; i++)
            op[i] = 0xff000000 | (dst[4 * i] & 0xff) << 16 | (dst[4 * i + 1] & 0xff) << 8 | (dst[4 * i + 2] & 0xff);
        Bitmap b = Bitmap.createBitmap(op, W, H, Bitmap.Config.ARGB_8888);
        File tmp = new File(out.getPath() + ".tmp");
        try {
            out.getParentFile().mkdirs();
            OutputStream f = new FileOutputStream(tmp);
            try { b.compress(Bitmap.CompressFormat.PNG, 100, f); } finally { f.close(); }
            return tmp.renameTo(out);
        } catch (Throwable t) { tmp.delete(); return false; }
        finally { b.recycle(); }
    }
}
