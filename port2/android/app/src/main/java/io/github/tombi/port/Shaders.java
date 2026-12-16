package io.github.tombi.port;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * RetroArch GLSL shader presets for the Android launcher: the Java copy of tools/shader_presets.py (docs/PORT.md
 * "RetroArch shaders").  The pack is libretro's own (GPL): the user downloads it from the launcher into
 * filesDir/shaders/glsl; the port reads the presets with --shader PRESET.glslp --shader-param NAME=VALUE.
 * A choice is "" (none), "cur:<id>" (a curated pick) or a pack-relative .glslp path.
 */
final class Shaders {
    static final String PACK_URL = "https://buildbot.libretro.com/assets/frontend/shaders_glsl.zip";

    /** a curated pick (the same list as tools/shader_presets.py CURATED) */
    static final class Pick {
        final String id, name; final String[] presets; final Map<String, Double> params; final int heavy;
        Pick(String id, String name, String[] presets, Map<String, Double> params, int heavy) {
            this.id = id; this.name = name; this.presets = presets; this.params = params; this.heavy = heavy;
        }
    }
    static final List<Pick> CURATED = new ArrayList<>();
    static {
        Map<String, Double> glow = new LinkedHashMap<>();
        glow.put("SCANLINE_WEIGHT", 12.0); glow.put("MASK_DARK", 0.4); glow.put("blurx", 0.5); glow.put("blury", -0.2);
        Map<String, Double> none = Collections.emptyMap();
        CURATED.add(new Pick("pixel_aa", "pixel_aa_fast", new String[]{"pixel-art-scaling/pixel_aa_fast.glslp"}, none, 1));
        CURATED.add(new Pick("bandlimit", "bandlimit-pixel", new String[]{"interpolation/bandlimit-pixel.glslp"}, none, 1));
        CURATED.add(new Pick("crt_1tap", "crt-1tap", new String[]{"crt/crt-1tap.glslp"}, none, 1));
        CURATED.add(new Pick("zfast", "zfast-crt", new String[]{"crt/zfast_crt_geo_svideo.glslp"}, none, 1));
        CURATED.add(new Pick("glow_crt", null, new String[]{"blurs/kawase_glow.glslp", "crt/zfast_crt_geo_svideo.glslp"}, glow, 2));
        CURATED.add(new Pick("blurpi", "crt-blurPi", new String[]{"crt/crt-blurPi.glslp"}, none, 1));
        CURATED.add(new Pick("consumer", "crt-consumer", new String[]{"crt/crt-consumer.glslp"}, none, 2));
        CURATED.add(new Pick("royale", "crt-royale", new String[]{"crt/crt-royale.glslp"}, none, 3));
    }
    static Pick pick(String choice) {
        if (choice == null || !choice.startsWith("cur:")) return null;
        for (Pick c : CURATED) if (c.id.equals(choice.substring(4))) return c;
        return null;
    }

    final File app;
    Shaders(File filesDir) { app = filesDir; }
    File packDir() { return new File(new File(app, "shaders"), "glsl"); }
    boolean ready() { return new File(packDir(), "crt/crt-1tap.glslp").isFile(); }

    interface Progress { void at(long done, long total, boolean unpacking); }

    /** Download the pack and unpack it into packDir() (replacing an older one).  Blocking: call it on a thread. */
    void download(Progress pr) throws IOException {
        File base = new File(app, "shaders"), zip = new File(base, "pack.zip.tmp"), nw = new File(base, "glsl.new");
        base.mkdirs();
        java.net.HttpURLConnection h = (java.net.HttpURLConnection) new java.net.URL(PACK_URL).openConnection();
        h.setConnectTimeout(15000); h.setReadTimeout(60000);
        h.setRequestProperty("User-Agent", "tombi-port-launcher");
        try {
            if (h.getResponseCode() != 200) throw new IOException("HTTP " + h.getResponseCode());
            long total = h.getContentLength(), got = 0;
            InputStream in = h.getInputStream();
            OutputStream out = new FileOutputStream(zip);
            try {
                byte[] buf = new byte[65536]; int n;
                while ((n = in.read(buf)) > 0) { out.write(buf, 0, n); got += n; if (pr != null) pr.at(got, total, false); }
            } finally { out.close(); in.close(); }
            if (total > 0 && got != total) throw new IOException("short download: " + got + " / " + total);
        } finally { h.disconnect(); }
        try {
            deleteTree(nw);
            if (pr != null) pr.at(0, 0, true);
            java.util.zip.ZipInputStream z = new java.util.zip.ZipInputStream(new java.io.BufferedInputStream(new FileInputStream(zip)));
            try {
                java.util.zip.ZipEntry e;
                byte[] buf = new byte[65536];
                String root = nw.getCanonicalPath() + File.separator;
                while ((e = z.getNextEntry()) != null) {
                    String name = e.getName().replace('\\', '/');
                    if (name.startsWith("/") || ("/" + name + "/").contains("/../")) continue;   // (stays inside nw/)
                    File f = new File(nw, name);
                    if (!f.getCanonicalPath().startsWith(root)) continue;
                    if (e.isDirectory()) { f.mkdirs(); continue; }
                    f.getParentFile().mkdirs();
                    OutputStream out = new FileOutputStream(f);
                    try { int n; while ((n = z.read(buf)) > 0) out.write(buf, 0, n); } finally { out.close(); }
                }
            } finally { z.close(); }
            if (!new File(nw, "crt/crt-1tap.glslp").isFile()) throw new IOException("the pack has no crt/crt-1tap.glslp");
            deleteTree(packDir());
            if (!nw.renameTo(packDir())) throw new IOException("cannot move " + nw);
        } finally { zip.delete(); deleteTree(nw); }
    }
    static void deleteTree(File f) {
        File[] l = f.listFiles();
        if (l != null) for (File c : l) deleteTree(c);
        f.delete();
    }

    /** the pack's folders (top level) that hold presets, sorted */
    List<String> folders() {
        List<String> out = new ArrayList<>();
        File[] l = packDir().listFiles();
        if (l != null) for (File d : l) if (d.isDirectory() && hasPreset(d)) out.add(d.getName());
        Collections.sort(out, String.CASE_INSENSITIVE_ORDER);
        return out;
    }
    static boolean hasPreset(File d) {
        File[] l = d.listFiles();
        if (l != null) for (File f : l) if (f.isDirectory() ? hasPreset(f) : f.getName().endsWith(".glslp")) return true;
        return false;
    }
    int total = -1;
    /** how many presets the pack has (counted once) */
    int total() {
        if (total < 0) { List<String> l = new ArrayList<>(); walk(packDir(), "", l); total = l.size(); }
        return total;
    }
    /** the presets under one folder, relative to the pack (with /), sorted */
    List<String> presets(String folder) {
        List<String> out = new ArrayList<>();
        walk(new File(packDir(), folder), folder, out);
        Collections.sort(out, String.CASE_INSENSITIVE_ORDER);
        return out;
    }
    static void walk(File d, String rel, List<String> out) {
        File[] l = d.listFiles();
        if (l == null) return;
        for (File f : l) {
            if (f.isDirectory()) walk(f, rel + "/" + f.getName(), out);
            else if (f.getName().endsWith(".glslp")) out.add(rel + "/" + f.getName());
        }
    }

    /** a choice's display name: the curated pick's name (null: its own string), else the preset's file name */
    static String fileName(String choice) {
        String s = choice.substring(choice.lastIndexOf('/') + 1);
        return s.endsWith(".glslp") ? s.substring(0, s.length() - 6) : s;
    }

    /** the preset files of a choice, in order (empty: none / missing) */
    List<File> files(String choice) {
        List<File> out = new ArrayList<>();
        if (choice == null || choice.isEmpty()) return out;
        Pick c = pick(choice);
        if (c != null) for (String p : c.presets) out.add(new File(packDir(), p));
        else if (!choice.startsWith("cur:")) out.add(new File(packDir(), choice));
        for (File f : out) if (!f.isFile()) { out.clear(); break; }
        return out;
    }

    // ---- the preset files (.glslp): key = value, #reference first ----
    static final Pattern REF = Pattern.compile("^#reference\\s+\"([^\"]+)\"");
    static final Pattern SHADER_N = Pattern.compile("shader\\d+");
    static Map<String, String> readPreset(File path, int depth) {
        Map<String, String> kv = new LinkedHashMap<>();
        String txt;
        try { txt = read(path); } catch (IOException e) { return kv; }
        File base = path.getParentFile();
        for (String line : txt.split("\r?\n")) {
            String s = line.trim();
            Matcher m = REF.matcher(s);
            if (m.find()) { if (depth < 8) kv.putAll(readPreset(norm(new File(base, m.group(1))), depth + 1)); continue; }
            if (s.isEmpty() || s.startsWith("#") || s.indexOf('=') < 0) continue;
            String k = s.substring(0, s.indexOf('=')).trim(), v = s.substring(s.indexOf('=') + 1).trim();
            if (v.startsWith("\"")) { v = v.substring(1); int q = v.indexOf('"'); if (q >= 0) v = v.substring(0, q); }
            else { int h = v.indexOf('#'); if (h >= 0) v = v.substring(0, h).trim(); }
            if (SHADER_N.matcher(k).matches()) v = norm(new File(base, v)).getPath();
            kv.put(k, v);
        }
        if (depth == 0) {   // the LUT files: relative to this file
            String tx = kv.get("textures");
            if (tx != null) for (String t : tx.split(";"))
                if (!t.isEmpty() && kv.containsKey(t) && !new File(kv.get(t)).isAbsolute()) kv.put(t, norm(new File(base, kv.get(t))).getPath());
        }
        return kv;
    }
    static File norm(File f) {
        try { return f.getCanonicalFile(); } catch (IOException e) { return f.getAbsoluteFile(); }
    }
    static String read(File f) throws IOException {
        InputStream in = new FileInputStream(f);
        try {
            java.io.ByteArrayOutputStream bo = new java.io.ByteArrayOutputStream();
            byte[] buf = new byte[16384]; int n;
            while ((n = in.read(buf)) > 0) bo.write(buf, 0, n);
            return bo.toString("UTF-8");
        } finally { in.close(); }
    }
    static int count(Map<String, String> kv) {
        try { return Integer.parseInt(kv.containsKey("shaders") ? kv.get("shaders").trim() : "0"); } catch (NumberFormatException e) { return 0; }
    }

    /** a parameter: #pragma parameter NAME "LABEL" DEFAULT MIN MAX [STEP] */
    static final class Param {
        final String name, label; final double dflt, min, max, step;
        Param(String n, String l, double d, double lo, double hi, double s) { name = n; label = l; dflt = d; min = lo; max = hi; step = s; }
    }
    static final Pattern PRAGMA = Pattern.compile("^\\s*#pragma\\s+parameter\\s+(\\S+)\\s+\"([^\"]*)\"\\s+([-\\d.eE+]+)\\s+([-\\d.eE+]+)\\s+([-\\d.eE+]+)(?:[ \\t]+([-\\d.eE+]+))?", Pattern.MULTILINE);
    final Map<String, List<Param>> paramCache = new HashMap<>();

    /** the parameters of a choice (the first definition of a name wins; the defaults are the presets' own values,
     *  then the curated pick's) */
    List<Param> params(String choice) {
        List<Param> cached = paramCache.get(choice);
        if (cached != null) return cached;
        List<Param> out = new ArrayList<>();
        Map<String, String> values = new HashMap<>();
        java.util.Set<String> seen = new java.util.HashSet<>();
        for (File p : files(choice)) {
            Map<String, String> kv = readPreset(p, 0);
            for (Map.Entry<String, String> e : kv.entrySet()) if (!values.containsKey(e.getKey())) values.put(e.getKey(), e.getValue());
            for (int i = 0, n = count(kv); i < n; i++) {
                String f = kv.get("shader" + i), src;
                if (f == null) continue;
                try { src = read(new File(f)); } catch (IOException e) { continue; }
                Matcher m = PRAGMA.matcher(src);
                while (m.find()) {
                    if (!seen.add(m.group(1))) continue;
                    try {
                        double d = Double.parseDouble(m.group(3)), lo = Double.parseDouble(m.group(4)), hi = Double.parseDouble(m.group(5));
                        double st = m.group(6) != null ? Double.parseDouble(m.group(6)) : (hi - lo) / 100;
                        if (st <= 0) st = 1;
                        out.add(new Param(m.group(1), m.group(2).trim(), d, lo, hi, st));
                    } catch (NumberFormatException ignored) { }
                }
            }
        }
        Pick c = pick(choice);
        for (int i = 0; i < out.size(); i++) {
            Param q = out.get(i);
            double d = q.dflt;
            try { if (values.containsKey(q.name)) d = Double.parseDouble(values.get(q.name)); } catch (NumberFormatException ignored) { }
            if (c != null && c.params.containsKey(q.name)) d = c.params.get(q.name);
            out.set(i, new Param(q.name, q.label, d, q.min, q.max, q.step));
        }
        paramCache.put(choice, out);
        return out;
    }

    static final String[] PASS_KEYS = {"shader", "filter_linear", "wrap_mode", "scale_type", "scale_type_x", "scale_type_y", "scale",
        "scale_x", "scale_y", "float_framebuffer", "srgb_framebuffer", "mipmap_input", "alias", "frame_count_mod"};

    /** one preset that runs the files in order (RetroArch's "append"); absolute paths */
    static void join(List<File> presets, File out) throws IOException {
        List<String> lines = new ArrayList<>(), head = new ArrayList<>();
        Map<String, String> own = new LinkedHashMap<>();
        Map<String, String[]> luts = new LinkedHashMap<>();   // name -> file, then extra "k = v" lines
        int n = 0;
        for (File p : presets) {
            Map<String, String> kv = readPreset(p, 0);
            int cnt = count(kv);
            for (int i = 0; i < cnt; i++)
                for (String key : PASS_KEYS) {
                    String v = kv.get(key + i);
                    if (v != null && !v.isEmpty()) lines.add(key + (n + i) + " = \"" + v.replace('\\', '/') + "\"");
                }
            n += cnt;
            String tx = kv.get("textures");
            if (tx != null) for (String t : tx.split(";")) {
                if (t.isEmpty() || !kv.containsKey(t) || luts.containsKey(t)) continue;
                List<String> l = new ArrayList<>();
                l.add(kv.get(t).replace('\\', '/'));
                for (Map.Entry<String, String> e : kv.entrySet()) if (e.getKey().startsWith(t + "_")) l.add(e.getKey() + " = \"" + e.getValue() + "\"");
                luts.put(t, l.toArray(new String[0]));
            }
            String ps = kv.get("parameters");
            if (ps != null) for (String k : ps.split(";")) if (!k.isEmpty() && kv.containsKey(k)) own.put(k, kv.get(k));
        }
        head.add("shaders = " + n);
        if (!luts.isEmpty()) {
            head.add("textures = \"" + join(";", luts.keySet()) + "\"");
            for (Map.Entry<String, String[]> e : luts.entrySet()) {
                head.add(e.getKey() + " = \"" + e.getValue()[0] + "\"");
                for (int i = 1; i < e.getValue().length; i++) head.add(e.getValue()[i]);
            }
        }
        if (!own.isEmpty()) {
            head.add("parameters = \"" + join(";", own.keySet()) + "\"");
            for (Map.Entry<String, String> e : own.entrySet()) head.add(e.getKey() + " = \"" + e.getValue() + "\"");
        }
        out.getParentFile().mkdirs();
        OutputStream o = new FileOutputStream(out);
        try {
            StringBuilder sb = new StringBuilder();
            for (String s : head) sb.append(s).append('\n');
            for (String s : lines) sb.append(s).append('\n');
            o.write(sb.toString().getBytes("UTF-8"));
        } finally { o.close(); }
    }
    static String join(String sep, Iterable<String> it) {
        StringBuilder sb = new StringBuilder();
        for (String s : it) { if (sb.length() > 0) sb.append(sep); sb.append(s); }
        return sb.toString();
    }

    /** the user's own values of a choice: "NAME=VALUE;..." */
    static Map<String, Double> parseUser(String s) {
        Map<String, Double> m = new LinkedHashMap<>();
        if (s == null) return m;
        for (String kv : s.split(";")) {
            int e = kv.indexOf('=');
            if (e <= 0) continue;
            try { m.put(kv.substring(0, e), Double.parseDouble(kv.substring(e + 1))); } catch (NumberFormatException ignored) { }
        }
        return m;
    }
    static String formatUser(Map<String, Double> m) {
        StringBuilder sb = new StringBuilder();
        for (Map.Entry<String, Double> e : m.entrySet()) { if (sb.length() > 0) sb.append(';'); sb.append(e.getKey()).append('=').append(num(e.getValue())); }
        return sb.toString();
    }
    /** a number as %g would write it (no trailing zeros) */
    static String num(double v) {
        if (Math.abs(v) < 1e-9) return "0";
        String s = String.format(Locale.ROOT, "%.4f", v);
        s = s.replaceAll("0+$", "");
        return s.endsWith(".") ? s.substring(0, s.length() - 1) : s;
    }

    /** the port's arguments for a choice: --shader PRESET and --shader-param NAME=VALUE (the curated values, then
     *  the user's); nothing when it is none or the pack is missing.  A pick of several presets is joined into
     *  filesDir/shaders/joined/<id>.glslp. */
    void args(String choice, Map<String, Double> user, List<String> a) {
        List<File> fs = files(choice);
        if (fs.isEmpty()) return;
        File preset = fs.get(0);
        if (fs.size() > 1) {
            preset = new File(new File(new File(app, "shaders"), "joined"), choice.substring(4) + ".glslp");
            try { join(fs, preset); } catch (IOException e) { return; }
        }
        Map<String, Double> vals = new LinkedHashMap<>();
        Pick c = pick(choice);
        if (c != null) vals.putAll(c.params);
        if (user != null) vals.putAll(user);
        a.add("--shader"); a.add(preset.getAbsolutePath());
        for (Map.Entry<String, Double> e : vals.entrySet()) { a.add("--shader-param"); a.add(e.getKey() + "=" + num(e.getValue())); }
    }
}
