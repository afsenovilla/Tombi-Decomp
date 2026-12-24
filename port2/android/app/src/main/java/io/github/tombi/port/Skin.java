package io.github.tombi.port;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.BitmapShader;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.PorterDuff;
import android.graphics.PorterDuffColorFilter;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.os.Build;

import java.io.File;
import java.io.FileOutputStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * The launcher's look, as the game's own Select menu: stone behind, plank tabs, cream windows, the leaf Play button and
 * Tombi's face.  Nothing of the game is in the APK: the pieces are cut from the player's own disc (coordinates only here)
 * into the game's folder (skin/), and until a disc is added the same pieces are drawn by the code below (fallback()).
 * The PC launcher has the same code in tools/launcher_skin.py: keep the two in step (RenderTest.skin prints the checksum
 * of the drawn set and of a cut one; tools/test_launcher_skin.py holds the drawn one's).
 *
 * Pieces, at the console's own pixel size (enlarged with hard pixels):
 *   stone 80x56 (tiles)   bar 512x24 (plank, tiles along x)   win9 24x24 (nine-slice, 8 px corners)
 *   leaf 56x40 (the button without its word)   face0..face3 24x24 (normal, trousers, angry, laughing)
 *   title 320x240 (the title screen, the picture of the selected game; only from a disc)
 */
final class Skin {
    static final int FORMAT = 1;       // bump when the pieces change: older folders are made again
    static final String[] PIECES = {"stone", "bar", "win9", "leaf", "face0", "face1", "face2", "face3"};

    // the launcher's colours (tools/port_launcher.py THEME)
    static final int INK = 0xff281810, EDGE = 0xffaa826e, GOLD = 0xffffe060, PAPER = 0xfffaf6e6, FIELD = 0xfff8c8c0,
            LINE = 0xffdcbba0, MUTED = 0xff745040, GREEN = 0xff3f9a1c, GREEN_EDGE = 0xff1f4a0c, OK = 0xff3f7d16, BAD = 0xffb3261e,
            INPUT = 0xfffffaf4, INPUT_LINE = 0xff8a4a2c, TITLE = 0xff8a4a22, WOOD = 0xff9a5a2c, WOOD_HI = 0xffc98a52,
            WOOD_EDGE = 0xff4a2612, OFF = 0xffb39a8a, OFF_EDGE = 0xff6b5547, FRAME = 0xffe0a030;

    /** w x h pixels, ARGB */
    static final class Pic {
        final int w, h; final int[] px;
        Pic(int w, int h, int fill) { this.w = w; this.h = h; px = new int[w * h]; java.util.Arrays.fill(px, fill); }
        Pic(int w, int h) { this(w, h, 0); }
        int get(int x, int y) { return px[y * w + x]; }
        void put(int x, int y, int c) { px[y * w + x] = c; }
        Bitmap bitmap() { return Bitmap.createBitmap(px, w, h, Bitmap.Config.ARGB_8888); }
    }
    /** a small generator written out, so that the PC launcher draws the same picture */
    static final class Rnd {
        long s;
        Rnd(int seed) { s = seed; }
        int n(int k) { s = (s * 1103515245L + 12345) & 0x7FFFFFFFL; return (int) ((s >> 8) % k); }
    }
    static int rgb(int r, int g, int b) { return 0xFF000000 | r << 16 | g << 8 | b; }

    // ---- from the disc ----
    /** where a version keeps the sub-screen page (4 bpp): its files (each a variant), bytes per row in the file, the file
     *  and offset of its 48-colour CLUT rows */
    static final class Source {
        final String[] pages; final int stride; final String clut; final int off;
        Source(String[] pages, int stride, String clut, int off) { this.pages = pages; this.stride = stride; this.clut = clut; this.off = off; }
    }
    static Source source(Library.Version v) {
        if (v == null) return null;
        if (v.palFamily()) {
            String[] p = new String[9];
            for (int i = 0; i < 9; i++) p[i] = "SYSTEM/A" + (i + 1) + "0301.000";
            return new Source(p, 128, "SYSTEM/D0SPSUB.BIN", 0x98B8);
        }
        if ("usa".equals(v.key)) return new Source(new String[]{"SYSTEM/A00014.000"}, 512, "SYSTEM/DSPSUB.BIN", 0x962C);
        if ("jp".equals(v.key)) return new Source(new String[]{"SYSTEM/A00014.000"}, 768, "SYSTEM/DSPSUB.BIN", 0x94B8);
        return null;
    }

    static int c8(int v) { return v << 3 | v >> 2; }
    static Pic sprite(byte[] page, int stride, byte[] clut, int co, int u, int v, int w, int h, int row) {
        Pic out = new Pic(w, h);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int b = page[(v + y) * stride + (u + x) / 2] & 255;
            int o = co + row * 96 + 2 * (((u + x) & 1) != 0 ? b >> 4 : b & 15);
            int c = (clut[o] & 255) | (clut[o + 1] & 255) << 8;
            if (c != 0) out.put(x, y, rgb(c8(c & 31), c8(c >> 5 & 31), c8(c >> 10 & 31)));
        }
        return out;
    }

    static boolean word(int c) { return c >>> 24 != 0 && (c & 255) > 120; }
    /** (r, g, b, a) in the order of the PC launcher's tuples */
    static long order(int c) { return (c & 0xFFFFFFL) << 8 | c >>> 24; }
    static long bySum(int c) { return (long) ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)) << 32 | order(c); }
    /** the leaf button without its word: per pixel the most common colour that is not the word's (the only thing with blue
     *  in it), and what every variant covers taken from the pixels around */
    static Pic blankLeaf(List<Pic> variants) {
        int w = variants.get(0).w, h = variants.get(0).h;
        Pic out = new Pic(w, h);
        List<Integer> hole = new ArrayList<>();
        for (int i = 0; i < w * h; i++) {
            Map<Integer, Integer> n = new HashMap<>();
            for (Pic s : variants) if (!word(s.px[i])) { Integer k = n.get(s.px[i]); n.put(s.px[i], k == null ? 1 : k + 1); }
            if (n.isEmpty()) { hole.add(i); continue; }
            int best = 0, bc = 0;
            for (Map.Entry<Integer, Integer> e : n.entrySet())
                if (e.getValue() > best || e.getValue() == best && order(e.getKey()) < order(bc)) { best = e.getValue(); bc = e.getKey(); }
            out.px[i] = bc;
        }
        while (!hole.isEmpty()) {
            List<Integer> left = new ArrayList<>();
            List<int[]> found = new ArrayList<>();
            for (int i : hole) {
                int x = i % w, y = i / w;
                List<Long> near = new ArrayList<>();
                for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++)
                    if (x + a >= 0 && x + a < w && y + b >= 0 && y + b < h && out.get(x + a, y + b) >>> 24 != 0) near.add(bySum(out.get(x + a, y + b)));
                if (near.isEmpty()) { left.add(i); continue; }
                java.util.Collections.sort(near);
                long m = near.get(near.size() / 2);
                found.add(new int[]{i, 0xFF000000 | (int) (m >> 8 & 0xFFFFFF)});
            }
            for (int[] f : found) out.px[f[0]] = f[1];
            if (found.isEmpty()) break;
            hole = left;
        }
        return out;
    }

    /** a long plank without seams from the 31 px middle piece of the game's: each run of rows mirrored and shifted */
    static Pic bar(Pic m) {
        final int w = 512;
        Rnd r = new Rnd(3);
        Pic out = new Pic(w, 24);
        int off = 0;
        for (int y = 3; y < 20; y++) {
            if (y == 3 || r.n(100) < 45) off = r.n(62);
            for (int x = 0; x < w; x++) { int k = (x + off) % 62; out.put(x, y, m.get(k < 31 ? k : 61 - k, y)); }
        }
        for (int x = 0; x < w; x++) {
            int k = x % 36, c = 13 + (k < 18 ? k : 35 - k), t = (x + 9) % 14;
            if (t >= 7) t = 13 - t;
            for (int y = 20; y < 24; y++) out.put(x, y, m.get(c, y));
            for (int y = 0; y < 3; y++) out.put(x, y, m.get(t, y));
        }
        for (int x0 : new int[]{60, 215, 390})   // the plank's own chipped edge here and there
            for (int x = 0; x < 13; x++) for (int y = 18; y < 24; y++) out.put(x0 + x, y, m.get(x, y));
        return out;
    }
    /** 24 x 24 nine-slice of the 248 x 32 window: its corners, one clean column / row of every side */
    static Pic win9(Pic s) {
        Pic out = new Pic(24, 24);
        for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++)
            out.put(x, y, s.get(x < 8 ? x : x >= 16 ? s.w - 24 + x : 124, y < 8 ? y : y >= 16 ? s.h - 24 + y : 16));
        return out;
    }

    interface Files { byte[] read(String name); }
    /** the pieces from the player's disc, null when it is not the picture expected.  The Japanese menu has no wood, stone or
     *  leaves (another design): only its faces and window, the rest is drawn. */
    static Map<String, Pic> cut(Files src, Library.Version v) {
        Source d = source(v);
        if (d == null) return null;
        List<byte[]> pages = new ArrayList<>();
        for (String n : d.pages) { byte[] p = src.read(n); if (p != null && p.length >= d.stride * 256) pages.add(p); }
        byte[] clut = src.read(d.clut);
        if (pages.isEmpty() || clut == null || clut.length < d.off + 96 * 31) return null;
        byte[] p0 = pages.get(0);
        int st = d.stride, o = d.off;
        boolean jp = "jp".equals(v.key);
        Map<String, Pic> out = fallback(jp);
        if (jp) out.put("win9", win9(sprite(p0, st, clut, o, 0, 216, 248, 32, 0)));
        else {
            out.put("stone", sprite(p0, st, clut, o, 152, 0, 80, 56, 0));
            out.put("bar", bar(sprite(p0, st, clut, o, 193, 128, 31, 24, 1)));
            out.put("win9", win9(sprite(p0, st, clut, o, 0, 216, 248, 32, 7)));
            List<Pic> l = new ArrayList<>();
            for (byte[] p : pages) for (int[] q : new int[][]{{0x28, 0x40}, {0x08, 0x68}, {0x40, 0x68}}) l.add(sprite(p, st, clut, o, q[0], q[1], 56, 40, 4));
            out.put("leaf", blankLeaf(l));
        }
        for (int i = 0; i < 4; i++) out.put("face" + i, sprite(p0, st, clut, o, 8 + i * 24, 8, 24, 24, 2));
        // what every version shows: an opaque stone, a light window, green leaves
        int mid = out.get("win9").get(12, 12), all = 0, green = 0;
        for (int c : out.get("stone").px) if (c >>> 24 == 0) return null;
        for (int c : out.get("leaf").px) if (c >>> 24 != 0) { all++; if ((c >> 8 & 255) > (c >> 16 & 255)) green++; }
        if (Math.min(mid >> 16 & 255, Math.min(mid >> 8 & 255, mid & 255)) < 150 || all == 0 || green * 2 < all) return null;
        return out;
    }

    /** the title screen as a picture: the 320 x 240 landscape with the logo where the game draws it
     *  (tools/game_library.py title_rgba), or null */
    static Pic title(Files src, Library.Version v) {
        if (v == null || v.landPage == null) return null;
        byte[] land = src.read(v.landPage), lc = src.read(v.landClut), page = src.read(v.logoPage), pc = src.read(v.logoClut), ovl = src.read(v.logoOvl);
        if (land == null || lc == null || lc.length < 512) return null;
        land = gamUnpack(land);
        if (land == null || land.length < 512 * 240) return null;
        int[] pal = clut256(lc);
        Pic out = new Pic(320, 240);
        for (int y = 0; y < 240; y++) for (int x = 0; x < 320; x++) out.put(x, y, 0xFF000000 | pal[land[y * 512 + x] & 255]);
        int[] spr = ovl == null ? null : Library.logoSprites(ovl);
        if (spr == null || page == null || pc == null || pc.length < 512) return out;
        pal = clut256(pc);
        for (int k = 0; k < spr.length; k += 6)
            for (int y = 0; y < spr[k + 5]; y++) for (int x = 0; x < spr[k + 4]; x++) {
                int i = (spr[k + 3] + y) * 256 + spr[k + 2] + x, tx = spr[k] + x, ty = spr[k + 1] + y - v.landY;
                if (i >= page.length || tx < 0 || tx >= 320 || ty < 0 || ty >= 240) continue;
                int c = pal[page[i] & 255];
                if (c != 0) out.put(tx, ty, c);
            }
        return out;
    }
    static int[] clut256(byte[] clut) {
        int[] pal = new int[256];
        for (int i = 0; i < 256; i++) {
            int v = (clut[2 * i] & 255) | (clut[2 * i + 1] & 255) << 8;
            pal[i] = v == 0 ? 0 : rgb(c8(v & 31), c8(v >> 5 & 31), c8(v >> 10 & 31));
        }
        return pal;
    }
    /** "GAM\0", u32 size, then 16-bit flag words (bit set: copy `length` bytes from `offset` back); null when it is not one */
    static byte[] gamUnpack(byte[] d) {
        if (d.length < 8 || d[0] != 'G' || d[1] != 'A' || d[2] != 'M' || d[3] != 0) return null;
        int size = (d[4] & 255) | (d[5] & 255) << 8 | (d[6] & 255) << 16 | (d[7] & 255) << 24;
        if (size <= 0 || size > 1 << 22) return null;
        byte[] out = new byte[size];
        int n = 0, p = 8, flags = 0, left = 0;
        try {
            while (n < size) {
                if (left == 0) { flags = (d[p] & 255) | (d[p + 1] & 255) << 8; p += 2; left = 16; }
                boolean copy = (flags & 1) != 0;
                flags >>= 1; left--;
                if (copy) {
                    int off = d[p] & 255, len = d[p + 1] & 255;
                    p += 2;
                    for (int i = 0; i < len && n < size; i++, n++) out[n] = out[n - off];
                } else out[n++] = d[p++];
            }
        } catch (ArrayIndexOutOfBoundsException e) { return null; }
        return out;
    }

    // ---- drawn here ----
    static int mix(int[] a, int[] b, int k, int n) {
        return rgb((a[0] * (n - k) + b[0] * k) / n, (a[1] * (n - k) + b[1] * k) / n, (a[2] * (n - k) + b[2] * k) / n);
    }
    static Pic drawStone() {
        Rnd r = new Rnd(11);
        Pic out = new Pic(80, 56);
        int[][] pts = new int[56][];
        for (int gy = 0; gy < 7; gy++) for (int gx = 0; gx < 8; gx++) {
            int px = gx * 10 + 1 + r.n(8), py = gy * 8 + 1 + r.n(6);
            pts[gy * 8 + gx] = new int[]{px, py, r.n(5)};
        }
        int[][] tones = {{126, 108, 98}, {142, 120, 112}, {112, 98, 92}, {134, 116, 100}, {120, 104, 106}};
        for (int y = 0; y < 56; y++) for (int x = 0; x < 80; x++) {
            int best = 1 << 30, second = 1 << 30, tone = 0;
            boolean top = false;
            for (int[] q : pts) {
                int dx = Math.abs(x - q[0]), dy = Math.abs(y - q[1]);
                dx = Math.min(dx, 80 - dx); dy = Math.min(dy, 56 - dy);
                int k = dx * dx * 2 + dy * dy * 3;
                if (k < best) { second = best; best = k; tone = q[2]; top = (y - q[1] + 56) % 56 > 28; }
                else if (k < second) second = k;
            }
            int[] c = tones[tone];
            int add = 0;
            if (second - best < 14) c = new int[]{74, 60, 56};
            else if (second - best < 34) add = top ? 22 : -14;
            else if (r.n(9) == 0) add = -10;
            out.put(x, y, rgb(c[0] + add, c[1] + add, c[2] + add));
        }
        return out;
    }
    /** the 31 x 24 middle piece bar() repeats */
    static Pic drawPlank() {
        Rnd r = new Rnd(5);
        Pic out = new Pic(31, 24);
        int[] light = {206, 140, 66}, dark = {140, 82, 34};
        for (int y = 0; y < 24; y++) {
            int k = 20 + 60 * Math.abs(y - 8) / 16 + r.n(26);
            for (int x = 0; x < 31; x++) {
                if (x % 6 == 0) k = Math.max(6, Math.min(96, k + r.n(17) - 8));
                out.put(x, y, mix(light, dark, k, 100));
            }
        }
        for (int x = 0; x < 31; x++) {
            out.put(x, 0, rgb(66, 36, 16)); out.put(x, 1, rgb(232, 176, 98)); out.put(x, 2, rgb(214, 152, 78));
            out.put(x, 21, rgb(112, 62, 26)); out.put(x, 22, rgb(84, 46, 20)); out.put(x, 23, rgb(50, 26, 12));
        }
        for (int[] q : new int[][]{{3, 21}, {4, 21}, {5, 21}, {6, 21}, {4, 20}, {5, 20}, {9, 21}, {10, 21}}) out.put(q[0], q[1], rgb(66, 36, 16));   // the chip
        for (int x = 3; x < 8; x++) { out.put(x, 22, 0); out.put(x, 23, 0); }
        return out;
    }
    static Pic drawWindow() {
        int[] rings = {rgb(92, 68, 34), rgb(176, 150, 98), rgb(222, 200, 150), rgb(198, 172, 118), rgb(140, 110, 66), rgb(236, 214, 184)};
        Pic out = new Pic(24, 24, rgb(255, 238, 222));
        for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) {
            int a = Math.min(x, 23 - x), b = Math.min(y, 23 - y), k = Math.min(a, b);
            if (a < 3 && b < 3 && a + b < 5) k = a + b - 2;   // round corners, in steps
            if (k < 0) out.put(x, y, 0);
            else if (k < rings.length) out.put(x, y, rings[k]);
        }
        return out;
    }
    /** a bunch of pointed leaves: {tip x, tip y, stem x, stem y, half width}, back to front */
    static Pic drawLeaf() {
        int[][] fan = {{13, 1, 24, 24, 5}, {43, 1, 32, 24, 5}, {28, 0, 28, 22, 5}, {1, 11, 26, 20, 5}, {54, 11, 30, 20, 5},
                       {10, 39, 26, 12, 6}, {46, 39, 30, 12, 6}, {3, 27, 26, 13, 6}, {52, 27, 30, 13, 6}, {28, 39, 28, 10, 6},
                       {19, 37, 23, 11, 6}, {37, 37, 33, 11, 6}};
        int[] lo = {70, 142, 20}, hi = {150, 214, 44};
        Pic out = new Pic(56, 40);
        for (int[] f : fan) {
            int bx = f[2], by = f[3], dx = f[0] - bx, dy = f[1] - by, q = dx * dx + dy * dy;
            for (int y = 0; y < 40; y++) for (int x = 0; x < 56; x++) {
                int along = ((x - bx) * dx + (y - by) * dy) * 1000, t = along / q;   // 0 at the stem .. 1000 at the tip
                if (along < 0 || t > 1000) continue;
                int k = t < 400 ? (400 - t) * 1000 / 400 : (t - 400) * 1000 / 600;
                int half = f[4] * (1000 - k * k / 1000) / 10;                       // 1/100 px: a belly, then a point
                long side = (x - bx) * dy - (y - by) * dx, d2 = side * side * 10000 / q;   // 1/100 px, squared
                if (d2 > (long) half * half) continue;
                long edge = Math.max(0, half - 120);
                out.put(x, y, d2 > edge * edge ? rgb(24, 66, 10) : d2 < 3000 ? rgb(46, 108, 18)   // the edge, the rib
                    : mix(lo, hi, side * (dx >= 0 ? 1 : -1) < 0 ? t : t / 2, 1000));
            }
        }
        return out;
    }
    /** in place of Tombi's face: a disc, on the green square of the game's */
    static Pic drawDisc() {
        Pic out = new Pic(24, 24, rgb(24, 104, 34));
        for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) {
            int a = 2 * x - 23, b = 2 * y - 23, q = a * a + b * b, k = a * b, c;
            if (Math.min(Math.min(x, y), Math.min(23 - x, 23 - y)) == 0) c = rgb(18, 14, 12);
            else if (q <= 9) c = rgb(24, 104, 34);
            else if (q <= 25 || 361 < q && q <= 441) c = rgb(40, 36, 48);
            else if (q <= 64) c = rgb(196, 200, 214);
            else if (q <= 361) c = k > 90 ? rgb(246, 248, 255) : k > 0 ? rgb(176, 184, 206) : k > -90 ? rgb(208, 190, 224) : rgb(222, 226, 238);
            else continue;
            out.put(x, y, c);
        }
        return out;
    }
    static Map<String, Pic> fallback(boolean all) {
        Map<String, Pic> out = new HashMap<>();
        if (!all) return out;
        Pic d = drawDisc();
        out.put("stone", drawStone()); out.put("bar", bar(drawPlank())); out.put("win9", drawWindow()); out.put("leaf", drawLeaf());
        for (int i = 0; i < 4; i++) out.put("face" + i, d);
        return out;
    }
    /** SHA-1 of a set, as tools/test_launcher_skin.py checksum() */
    static String checksum(Map<String, Pic> pics) throws Exception {
        java.security.MessageDigest h = java.security.MessageDigest.getInstance("SHA-1");
        for (String n : PIECES) {
            Pic q = pics.get(n);
            h.update((n + " " + q.w + " " + q.h + "\n").getBytes("US-ASCII"));
            byte[] b = new byte[q.px.length * 4];
            for (int i = 0; i < q.px.length; i++) { int c = q.px[i]; b[4 * i] = (byte) (c >> 16); b[4 * i + 1] = (byte) (c >> 8); b[4 * i + 2] = (byte) c; b[4 * i + 3] = (byte) (c >>> 24); }
            h.update(b);
        }
        StringBuilder sb = new StringBuilder();
        for (byte b : h.digest()) sb.append(String.format(java.util.Locale.ROOT, "%02x", b & 255));
        return sb.toString();
    }

    // ---- the game's folder ----
    static File dir(Library.Game g) { return new File(g.dir, "skin"); }
    static boolean cached(File d) {
        String f = Library.readSmall(new File(d, "format.txt"));
        return f != null && f.trim().equals(String.valueOf(FORMAT));
    }
    static boolean save(Files src, Library.Game g) {
        Map<String, Pic> m;
        try { m = cut(src, g.ver); } catch (RuntimeException e) { m = null; }
        if (m == null) return false;
        File d = dir(g);
        d.mkdirs();
        for (String n : PIECES) Library.save(m.get(n).bitmap(), new File(d, n + ".png"));
        Pic t = null;
        try { t = title(src, g.ver); } catch (RuntimeException e) { /* no picture: the card shows the logo */ }
        if (t != null) Library.save(t.bitmap(), new File(d, "title.png"));
        try (FileOutputStream o = new FileOutputStream(new File(d, "format.txt"))) { o.write((FORMAT + "\n").getBytes()); }
        catch (Exception e) { return false; }
        return true;
    }
    /** makes the pieces of a game from its extracted data, once; false when it has none */
    static boolean make(final Library.Game g) {
        if (g == null || g.ver == null) return false;
        if (cached(dir(g))) return true;
        if (!g.extracted()) return false;
        final File data = g.data();
        return save(new Files() { public byte[] read(String n) { return Library.readAll(new File(data, n), 4 << 20); } }, g);
    }
    /** ... of a game not extracted, straight from its disc image (as Library.logoFromImage) */
    static boolean makeFromImage(Library.Game g, String image) {
        Source d = g == null ? null : source(g.ver);
        if (d == null || image == null || !LauncherActivity.nativeOk) return false;
        final List<String> names = new ArrayList<>(java.util.Arrays.asList(d.pages));
        for (String n : new String[]{d.clut, g.ver.landPage, g.ver.landClut, g.ver.logoPage, g.ver.logoClut, g.ver.logoOvl}) names.add(n);
        final byte[][] r = LauncherActivity.nativeReadFiles(image, names.toArray(new String[0]));
        if (r == null || r.length != names.size()) return false;
        return save(new Files() { public byte[] read(String n) { return r[names.indexOf(n)]; } }, g);
    }

    private static Skin last; private static String lastKey;
    /** the look of game g (null, or one without pictures: the drawn set); kept until another game is asked for */
    static Skin of(Library.Game g) {
        boolean disc = false;
        try { disc = make(g); } catch (Throwable t) { /* the drawn set */ }
        String key = disc ? dir(g).getPath() + new File(dir(g), "format.txt").lastModified() : "";
        if (last == null || !key.equals(lastKey)) { last = new Skin(disc ? dir(g) : null); lastKey = key; }
        return last;
    }
    /** the look of the game selected in the launcher */
    static Skin of(Context c) {
        try {
            android.content.SharedPreferences pr = c.getSharedPreferences("launcher", 0);
            return of(new Library(c, pr).get(pr.getString("game", "")));
        } catch (Throwable t) { return of((Library.Game) null); }
    }

    // ---- drawing: on a canvas scaled by s, where a game pixel is a whole number of the screen's ----
    final Bitmap stone, bar, win9, leaf;
    final Bitmap[] faces = new Bitmap[4];
    /** the title screen, null without a disc */
    final Bitmap title;
    final boolean disc;
    private final Paint px = new Paint();                 // no filtering: hard pixels
    private final BitmapShader stoneS, barS;
    private final Paint stoneP = new Paint(), barP = new Paint();
    private final Matrix mx = new Matrix();
    private final Rect src = new Rect();
    private final RectF dst = new RectF();

    private Skin(File d) {
        Map<String, Pic> drawn = null;
        Bitmap[] b = new Bitmap[PIECES.length];
        for (int i = 0; i < b.length; i++) {
            if (d != null) b[i] = BitmapFactory.decodeFile(new File(d, PIECES[i] + ".png").getPath());
            if (b[i] == null) { if (drawn == null) drawn = fallback(true); b[i] = drawn.get(PIECES[i]).bitmap(); }
        }
        disc = d != null;
        stone = b[0]; bar = b[1]; win9 = b[2]; leaf = b[3];
        System.arraycopy(b, 4, faces, 0, 4);
        title = d != null ? BitmapFactory.decodeFile(new File(d, "title.png").getPath()) : null;
        px.setFilterBitmap(false);
        stoneS = new BitmapShader(stone, Shader.TileMode.REPEAT, Shader.TileMode.REPEAT);
        barS = new BitmapShader(bar, Shader.TileMode.REPEAT, Shader.TileMode.CLAMP);
        stoneP.setFilterBitmap(false); stoneP.setShader(stoneS);
        barP.setFilterBitmap(false); barP.setShader(barS);
    }

    /** the size of a game pixel drawn about k units large at scale s */
    static float dot(float k, float s) { return Math.max(1, Math.round(k * s)) / s; }
    static float snap(float v, float s) { return Math.round(v * s) / s; }

    /** the stone wall over l, t, r, b, darker than in the game (it is behind everything) */
    void stone(Canvas c, float s, float l, float t, float r, float b) {
        float k = dot(2, s);
        mx.setScale(k, k); mx.postTranslate(snap(l, s), snap(t, s));
        stoneS.setLocalMatrix(mx);
        c.drawRect(l, t, r, b, stoneP);
        px.setColor(0x762c1a14);
        c.drawRect(l, t, r, b, px);
        px.setColor(0xFF000000);
    }
    /** a cream window (nine-slice) */
    void window(Canvas c, float s, RectF w) {
        float k = 8 * dot(2, s), l = snap(w.left, s), t = snap(w.top, s), r = snap(w.right, s), b = snap(w.bottom, s);
        float[] xs = {l, l + k, r - k, r}, ys = {t, t + k, b - k, b};
        for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
            src.set(8 * i, 8 * j, 8 * i + 8, 8 * j + 8);
            dst.set(xs[i], ys[j], xs[i + 1], ys[j + 1]);
            c.drawBitmap(win9, src, dst, px);
        }
    }
    /** a plank from l to r with its top at t (24 game pixels high); tint: an ARGB laid over it, `ends`: sawn at both sides */
    float plank(Canvas c, float s, float l, float t, float r, int shift, int tint, boolean ends) { return plank(c, s, l, t, r, shift, tint, ends, dot(2, s)); }
    float plank(Canvas c, float s, float l, float t, float r, int shift, int tint, boolean ends, float k) {
        l = snap(l, s); r = snap(r, s); t = snap(t, s);
        mx.setScale(k, k); mx.postTranslate(l - shift * k, t);
        barS.setLocalMatrix(mx);
        c.drawRect(l, t, r, t + 24 * k, barP);
        px.setColor(tint);
        c.drawRect(l, t + k, r, t + 21 * k, px);
        px.setColor(INK);
        if (ends) { c.drawRect(l, t, l + k, t + 23 * k, px); c.drawRect(r - k, t, r, t + 23 * k, px); }
        px.setColor(0xFF000000);
        return 24 * k;
    }
    /** Tombi's face: 3 laughing (all is ready), 2 angry (something is wrong), 0 normal; returns its size */
    float face(Canvas c, float s, int mood, float x, float y, float want) {
        float z = 24 * dot(want / 24, s);
        dst.set(snap(x, s), snap(y, s), snap(x, s) + z, snap(y, s) + z);
        c.drawBitmap(faces[mood], null, dst, px);
        return z;
    }
    /** the leaves over r (56 x 40 game pixels); glow: a gold edge (the focus) */
    void leaf(Canvas c, float s, RectF r, boolean dim, boolean glow) {
        if (glow) {
            px.setColorFilter(new PorterDuffColorFilter(GOLD, PorterDuff.Mode.SRC_IN));
            float g = Math.max(1, Math.round(4 * s)) / s;
            for (int i = 0; i < 8; i++) {
                float a = (float) (i * Math.PI / 4);
                dst.set(r); dst.offset(g * Math.round(Math.cos(a)), g * Math.round(Math.sin(a)));
                c.drawBitmap(leaf, null, dst, px);
            }
        }
        px.setColorFilter(dim ? new PorterDuffColorFilter(0x96786858, PorterDuff.Mode.SRC_ATOP) : null);
        c.drawBitmap(leaf, null, r, px);
        px.setColorFilter(null);
    }

    // ---- letters and buttons ----
    /** the title font (Luckiest Guy) has every Latin letter of the launcher's languages, but no Armenian or Cyrillic:
     *  those are drawn in the system's bold, a little smaller */
    static boolean titleGlyphs(String t) {
        for (int i = 0; i < t.length(); i++) { char c = t.charAt(i); if (c >= 0x370 && !(c >= 0x2000 && c < 0x2100)) return false; }
        return true;
    }
    static Typeface titleFont(Context c) {
        Typeface t = SelvaDialog.font(c, "fonts/LuckiestGuy-Regular.ttf", 0);
        return t != null ? t : Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD);
    }
    static final Typeface PLAIN = Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD);
    /** sets p for the title text t at size */
    static void titlePaint(Paint p, Typeface title, String t, float size) {
        boolean ok = titleGlyphs(t);
        p.setTypeface(ok ? title : PLAIN); p.setTextSize(ok ? size : size * 0.82f);
        p.setLetterSpacing(0); p.setStyle(Paint.Style.FILL);
    }
    /** the baseline that centres p's capitals on cy */
    static float capBase(Paint p, float cy) {
        p.getTextBounds("H", 0, 1, capR);
        return cy + capR.height() / 2f;
    }
    private static final Rect capR = new Rect();
    /** t at x on the baseline (p's alignment) with the game's dark outline, `width` wide in all */
    static void outlined(Canvas c, Paint p, String t, float x, float base, int fill, int edge, float width) {
        p.setStyle(Paint.Style.STROKE); p.setStrokeJoin(Paint.Join.ROUND); p.setStrokeWidth(width); p.setColor(edge);
        c.drawText(t, x, base, p);
        p.setStyle(Paint.Style.FILL); p.setColor(fill);
        c.drawText(t, x, base, p);
    }
    /** the focus of the controller: a gold line with a dark edge around r */
    static void ring(Canvas c, Paint p, RectF r) {
        box(c, p, r.left - 7, r.top - 7, r.right + 7, r.bottom + 7, INK, 3);
        box(c, p, r.left - 5, r.top - 5, r.right + 5, r.bottom + 5, GOLD, 4);
        box(c, p, r.left - 1, r.top - 1, r.right + 1, r.bottom + 1, INK, 2);
    }
    /** the outline of a rectangle, w wide inwards, with square corners */
    static void box(Canvas c, Paint p, float l, float t, float r, float b, int col, float w) {
        p.setStyle(Paint.Style.FILL); p.setColor(col);
        c.drawRect(l, t, r, t + w, p); c.drawRect(l, b - w, r, b, p);
        c.drawRect(l, t + w, l + w, b - w, p); c.drawRect(r - w, t + w, r, b - w, p);
    }
    static void box(Canvas c, Paint p, RectF r, int col, float w) { box(c, p, r.left, r.top, r.right, r.bottom, col, w); }
    /** a wooden button (green: the one to press); its text goes on it in PAPER */
    static void button(Canvas c, Paint p, RectF r, boolean green, boolean pressed, boolean focused) {
        if (focused) ring(c, p, r);
        p.setStyle(Paint.Style.FILL);
        p.setColor(pressed ? (green ? 0xff2f7a14 : 0xff7c4520) : green ? GREEN : WOOD);
        c.drawRect(r, p);
        p.setColor(green ? 0xff6cc23c : WOOD_HI);
        c.drawRect(r.left, r.top, r.right, r.top + 5, p);
        p.setColor(green ? GREEN_EDGE : WOOD_EDGE);
        c.drawRect(r.left, r.bottom - 6, r.right, r.bottom, p);
        box(c, p, r, INK, 2.5f);
    }
}
