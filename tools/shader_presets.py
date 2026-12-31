"""RetroArch shader presets for the launchers (docs/PORT.md "RetroArch shaders").

The port draws through libretro's GLSL presets (--shader PRESET.glslp, --shader-param NAME=VALUE).  The presets come
from libretro's own pack, which the user downloads from the launcher (it is GPL: the port never ships it), unpacked
into <app>/shaders/glsl.  This module: the download, the list of presets, the curated picks (Retro Game Corps' PS1
recommendations and a few more), a preset's parameters (#pragma parameter), the preset file the port is given (a
curated pick can join two presets, as RetroArch's "append"), and the preview command lines (--shader-preview).
Also Hari's 1080p presets (download_hari): slang presets (.slangp) over guest.r's CRT shaders, put inside the same pack
folder (hari/, and the few files of libretro's slang shaders they use in shaders_slang/, as in RetroArch).
"""
import concurrent.futures, hashlib, io, os, re, shutil, tempfile, threading, urllib.request, zipfile

PACK_URL = "https://buildbot.libretro.com/assets/frontend/shaders_glsl.zip"

# the curated picks: id, the presets joined in order (relative to the pack), their parameter values, how heavy
# (1 light .. 3 heavy). Names and descriptions: the launchers' texts ("sh.<id>", "shd.<id>").
CURATED = [
    {"id": "pixel_aa", "presets": ["pixel-art-scaling/pixel_aa_fast.glslp"], "heavy": 1},
    {"id": "bandlimit", "presets": ["interpolation/bandlimit-pixel.glslp"], "heavy": 1},
    {"id": "crt_1tap", "presets": ["crt/crt-1tap.glslp"], "heavy": 1},
    {"id": "zfast", "presets": ["crt/zfast_crt_geo_svideo.glslp"], "heavy": 1},
    {"id": "blurpi", "presets": ["crt/crt-blurPi.glslp"], "heavy": 1},
    {"id": "consumer", "presets": ["crt/crt-consumer.glslp"], "heavy": 2},
    {"id": "royale", "presets": ["crt/crt-royale.glslp"], "heavy": 3},
    {"id": "royale_pal", "presets": ["crt/crt-royale-pal-r57shell.glslp"], "heavy": 3},   # (the user's pick, 2026-12-16)
]
# Hari's 1080p shader pack (the user, 2026-12-25; GPL, downloaded by the user like libretro's): its presets without a
# bezel (the bezel ones need two more packs of pictures and up to 100 passes) and what they use of libretro's slang
# shaders, one file at a time from a fixed commit (440 KB instead of the 54 MB pack)
HARI_URL = "https://github.com/Hari-82/Hari-1080p-Shaders-Pack/releases/download/v2.14/hari-1080p-v2.14.zip"
HARI_KEEP = ("hari/01 - Standard/", "hari/02 - NTSC/", "hari/03 - Edge Smoothing/", "hari/05 - Upscaled Internal Resolution/",
             "hari/07 - Glass/", "hari/base/1-standard/", "hari/base/2-ntsc/", "hari/base/3-edge-smoothing/",
             "hari/base/5-upscaled-internal/", "hari/base/shaders/")
SLANG_URL = "https://raw.githubusercontent.com/libretro/slang-shaders/3f4b8a3570d77de3f954effe053f62e855350885/"
SLANG_FILES = [
    "anti-aliasing/shaders/smaa/AreaTex.png",
    "anti-aliasing/shaders/smaa/SMAA.hlsl",
    "anti-aliasing/shaders/smaa/SearchTex.png",
    "anti-aliasing/shaders/smaa/smaa-pass0.slang",
    "anti-aliasing/shaders/smaa/smaa-pass1.slang",
    "anti-aliasing/shaders/smaa/smaa-pass2.slang",
    "crt/shaders/guest/advanced/afterglow0.slang",
    "crt/shaders/guest/advanced/avg-lum-ntsc.slang",
    "crt/shaders/guest/advanced/avg-lum.slang",
    "crt/shaders/guest/advanced/bloom_horizontal.slang",
    "crt/shaders/guest/advanced/bloom_vertical.slang",
    "crt/shaders/guest/advanced/crt-guest-advanced-ntsc-pass1.slang",
    "crt/shaders/guest/advanced/crt-guest-advanced-ntsc-pass2.slang",
    "crt/shaders/guest/advanced/crt-guest-advanced.slang",
    "crt/shaders/guest/advanced/custom-fast-sharpen.slang",
    "crt/shaders/guest/advanced/deconvergence-ntsc.slang",
    "crt/shaders/guest/advanced/deconvergence.slang",
    "crt/shaders/guest/advanced/gaussian_horizontal.slang",
    "crt/shaders/guest/advanced/gaussian_vertical.slang",
    "crt/shaders/guest/advanced/linearize-ntsc.slang",
    "crt/shaders/guest/advanced/linearize.slang",
    "crt/shaders/guest/advanced/lut/nec-lut.png",
    "crt/shaders/guest/advanced/lut/ntsc-lut.png",
    "crt/shaders/guest/advanced/ntsc/ntsc-pass1.slang",
    "crt/shaders/guest/advanced/ntsc/ntsc-pass2.slang",
    "crt/shaders/guest/advanced/ntsc/ntsc-pass3.slang",
    "crt/shaders/guest/advanced/pre-shaders-afterglow.slang",
    "crt/shaders/guest/advanced/stock.slang",
    "crt/shaders/guest/hd/bloom_horizontal.slang",
    "crt/shaders/guest/hd/gaussian_horizontal.slang",
    "edge-smoothing/scalefx/shaders/scalefx-pass0.slang",
    "edge-smoothing/scalefx/shaders/scalefx-pass1.slang",
    "edge-smoothing/scalefx/shaders/scalefx-pass2.slang",
    "edge-smoothing/scalefx/shaders/scalefx-pass3.slang",
    "edge-smoothing/scalefx/shaders/scalefx-pass4.slang",
    "edge-smoothing/xbr/shaders/support/b-spline-x.slang",
    "edge-smoothing/xbr/shaders/support/b-spline-y.slang",
    "edge-smoothing/xbr/shaders/support/delinearize.slang",
    "edge-smoothing/xbr/shaders/support/linearize.slang",
    "edge-smoothing/xbr/shaders/xbr-lv2-multipass/xbr-lv2-pass0.slang",
    "edge-smoothing/xbr/shaders/xbr-lv2-multipass/xbr-lv2-pass1.slang",
    "include/colorspace-tools.h",
    "include/img/col_tools.h",
    "include/img/helper_macros.h",
    "include/img/param_floats.h",
    "include/img/white_point.h",
    "misc/shaders/glass.slang",
    "misc/shaders/grade.slang",
    "reshade/shaders/LUT/32.png",
    "reshade/shaders/LUT/64.png",
    "stock.slang",
]
HARI_CHECK = "hari/01 - Standard/Aperture Grill/010 - Preset - A - Aperture Grill.slangp"   # (there: installed)
CURATED += [
    {"id": "hari_ag", "presets": [HARI_CHECK], "heavy": 3},
    {"id": "hari_slot", "presets": ["hari/01 - Standard/Slot Mask/010 - Preset - A - Slot Mask.slangp"], "heavy": 3},
    {"id": "hari_ntsc", "presets": ["hari/02 - NTSC/Aperture Grill/011 - Preset - A - NTSC - Aperture Grille - Composite.slangp"],
     "heavy": 3},
    {"id": "hari_4x", "presets": ["hari/05 - Upscaled Internal Resolution/"
                                  "Playstation - 1080p - Slot Mask - No Scanlines - A.slangp"], "heavy": 3},
]
CURATED_IDS = [c["id"] for c in CURATED]


def pack_dir(app):
    """Folder of the shader pack."""
    return os.path.join(app, "shaders", "glsl")


def pack_ready(app):
    """Tells whether the shader pack is downloaded."""
    return os.path.isfile(os.path.join(pack_dir(app), "crt", "crt-1tap.glslp"))


def download_pack(app, progress=None, url=PACK_URL):
    """Download libretro's GLSL pack and unpack it into pack_dir(app) (replacing an older one).  progress(done,
    total) is called while it downloads (total 0 = unknown).  Raises OSError / zipfile.BadZipFile."""
    dest = pack_dir(app)
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    fd, tmp = tempfile.mkstemp(suffix=".zip", dir=os.path.dirname(dest))
    os.close(fd)
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "TombiPort-launcher"})
        with urllib.request.urlopen(req, timeout=60) as r, open(tmp, "wb") as f:
            total = int(r.headers.get("Content-Length") or 0)
            done = 0
            while True:
                b = r.read(1 << 16)
                if not b:
                    break
                f.write(b)
                done += len(b)
                if progress:
                    progress(done, total)
        new = dest + ".new"
        shutil.rmtree(new, ignore_errors=True)
        with zipfile.ZipFile(tmp) as z:
            for m in z.infolist():                    # (no absolute paths or .. in a member: stays inside new/)
                name = m.filename.replace("\\", "/")
                if name.startswith("/") or ".." in name.split("/"):
                    continue
                z.extract(m, new)
        if not os.path.isfile(os.path.join(new, "crt", "crt-1tap.glslp")):
            raise OSError("the downloaded pack has no crt/crt-1tap.glslp")
        for d in ("shaders_slang", "hari"):           # (Hari's presets, downloaded apart, stay)
            if os.path.isdir(os.path.join(dest, d)) and not os.path.exists(os.path.join(new, d)):
                os.replace(os.path.join(dest, d), os.path.join(new, d))
        shutil.rmtree(dest, ignore_errors=True)
        os.replace(new, dest)
    finally:
        try:
            os.remove(tmp)
        except OSError:
            pass


def hari_ready(app):
    """Tells whether Hari's shaders are downloaded."""
    return os.path.isfile(os.path.join(pack_dir(app), HARI_CHECK))


def _get(url):
    """Downloads a file."""
    req = urllib.request.Request(url, headers={"User-Agent": "TombiPort-launcher"})
    with urllib.request.urlopen(req, timeout=60) as r:
        return r.read()


def _missing_files(path, depth=0):
    """a preset names a file that is not there (four presets of Hari's v2.14 #reference a missing .params)"""
    base = os.path.dirname(path)
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            refs = re.findall(r'^\s*#reference\s+"([^"]+)"', fh.read(), re.M)
    except OSError:
        return True
    return depth > 8 or any(_missing_files(os.path.normpath(os.path.join(base, r)), depth + 1) for r in refs)


def download_hari(app, progress=None, hari_url=HARI_URL, slang_url=SLANG_URL):
    """Hari's 1080p presets into pack_dir(app)/hari and their shaders into pack_dir(app)/shaders_slang (replacing older
    ones).  progress(done, total) counts files.  Raises OSError / zipfile.BadZipFile; nothing changes then."""
    root = pack_dir(app)
    new = root + ".hari.new"
    total = len(SLANG_FILES) + 1
    shutil.rmtree(new, ignore_errors=True)
    os.makedirs(new)
    try:
        with zipfile.ZipFile(io.BytesIO(_get(hari_url))) as z:
            for m in z.infolist():
                name = m.filename.replace("\\", "/")
                if name.startswith(HARI_KEEP) and ".." not in name.split("/"):
                    z.extract(m, new)
        if progress:
            progress(1, total)
        done = [1]
        lock = threading.Lock()

        def fetch(f):
            """Downloads one file of the pack."""
            out = os.path.join(new, "shaders_slang", f)
            data = _get(slang_url + f)
            with lock:
                os.makedirs(os.path.dirname(out), exist_ok=True)
                done[0] += 1
                if progress:
                    progress(done[0], total)
            with open(out, "wb") as fh:
                fh.write(data)
        with concurrent.futures.ThreadPoolExecutor(6) as ex:
            list(ex.map(fetch, SLANG_FILES))
        for d, _dirs, files in os.walk(os.path.join(new, "hari")):
            for f in files:
                if f.endswith(".slangp") and _missing_files(os.path.join(d, f)):
                    os.remove(os.path.join(d, f))
        if not os.path.isfile(os.path.join(new, HARI_CHECK)):
            raise OSError("the downloaded pack has not the expected presets")
        for d in ("shaders_slang", "hari"):
            shutil.rmtree(os.path.join(root, d), ignore_errors=True)
            os.replace(os.path.join(new, d), os.path.join(root, d))
    finally:
        shutil.rmtree(new, ignore_errors=True)


def preset_name(p):
    """a preset's path or file name without its extension"""
    return os.path.splitext(p)[0] if p.endswith((".glslp", ".slangp")) else p


def list_presets(app):
    """Every .glslp / .slangp of the pack, relative paths with /, sorted (folder, then name)."""
    root = pack_dir(app)
    out = []
    for d, _dirs, files in os.walk(root):
        for f in files:
            if f.endswith((".glslp", ".slangp")):
                p = os.path.relpath(os.path.join(d, f), root).replace(os.sep, "/")
                if not p.startswith("hari/base/"):       # (the parts its presets are made of)
                    out.append(p)
    return sorted(out, key=lambda p: (p.count("/") == 0, p.lower()))


def _read_preset(path, depth=0):
    """key -> value of a .glslp (with its #reference files first); shaderN joined to full paths."""
    kv, own = {}, set()
    base = os.path.dirname(path)
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            lines = fh.read().splitlines()
    except OSError:
        return kv
    for line in lines:
        s = line.strip()
        if s.startswith("#reference") and depth < 8:
            m = re.search(r'"([^"]+)"', s)
            if m:
                kv.update(_read_preset(os.path.normpath(os.path.join(base, m.group(1))), depth + 1))
            continue
        if not s or s.startswith("#") or "=" not in s:
            continue
        k, v = s.split("=", 1)
        k, v = k.strip(), v.strip()
        if k in own:                 # (twice in one file: the first one counts, as in RetroArch)
            continue
        own.add(k)
        if v.startswith('"'):
            v = v[1:].split('"', 1)[0]
        else:
            v = v.split("#", 1)[0].strip()
        if re.fullmatch(r"shader\d+", k):
            v = os.path.normpath(os.path.join(base, v))
        kv[k] = v
    # the LUT files: relative to this file
    for t in (kv.get("textures") or "").split(";"):
        if t and t in kv and not os.path.isabs(kv[t]) and depth == 0:
            kv[t] = os.path.normpath(os.path.join(base, kv[t]))
    return kv


PASS_KEYS = ("shader", "filter_linear", "wrap_mode", "scale_type", "scale_type_x", "scale_type_y", "scale", "scale_x",
             "scale_y", "float_framebuffer", "srgb_framebuffer", "mipmap_input", "alias", "frame_count_mod")


def _read_shader(path, depth=0):
    """a shader's text, a slang one with its #include files in place ("" when it cannot be read)"""
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            src = fh.read()
    except (OSError, TypeError):
        return ""
    if depth > 8 or not path.endswith((".slang", ".h", ".inc")):
        return src
    return re.sub(r'^[ \t]*#include[ \t]+"([^"]+)".*$',
                  lambda m: _read_shader(os.path.normpath(os.path.join(os.path.dirname(path), m.group(1))), depth + 1),
                  src, flags=re.M)


def parameters(preset_paths):
    """The parameters of the presets joined in order: [(name, label, default, min, max, step)], the first definition
    of a name wins (as in RetroArch), defaults overridden by the presets' own values."""
    out, seen, values = [], set(), {}
    for p in preset_paths:
        kv = _read_preset(p)
        for k, v in kv.items():
            values.setdefault(k, v)
        n = int(kv.get("shaders") or 0)
        for i in range(n):
            f = kv.get("shader%d" % i)
            src = _read_shader(f)
            for m in re.finditer(r'^\s*#pragma\s+parameter\s+(\S+)\s+"([^"]*)"\s+([-\d.eE+]+)\s+([-\d.eE+]+)\s+'
                                 r'([-\d.eE+]+)(?:\s+([-\d.eE+]+))?', src, re.M):
                name = m.group(1)
                if name in seen:
                    continue
                seen.add(name)
                dflt, lo, hi = float(m.group(3)), float(m.group(4)), float(m.group(5))
                step = float(m.group(6)) if m.group(6) else (hi - lo) / 100 or 1
                if name.startswith("bogus"):         # (guest.r's headings: "[ BRIGHTNESS SETTINGS ]:" 0.0 0.0 1.0 1.0)
                    hi = lo
                out.append([name, m.group(2).strip(), dflt, lo, hi, step])
    for e in out:
        try:
            e[2] = float(values[e[0]])
        except (KeyError, ValueError):
            pass
    return [tuple(e) for e in out]


def join_presets(preset_paths, params, out_path):
    """Write one preset that runs preset_paths in order (RetroArch's "append"), with params (name -> value), to
    out_path; absolute paths, so it works from anywhere."""
    lines, n, luts, own = [], 0, [], {}
    for p in preset_paths:
        kv = _read_preset(p)
        cnt = int(kv.get("shaders") or 0)
        for i in range(cnt):
            for key in PASS_KEYS:
                v = kv.get("%s%d" % (key, i))
                if v not in (None, ""):
                    lines.append('%s%d = "%s"' % (key, n + i, v.replace("\\", "/")))
        n += cnt
        for t in (kv.get("textures") or "").split(";"):
            if t and t in kv and t not in [x[0] for x in luts]:
                luts.append((t, kv[t], {k: kv[k] for k in kv if k.startswith(t + "_")}))
        for k in (kv.get("parameters") or "").split(";"):   # a preset's own parameter values (a later one wins)
            if k and k in kv:
                own[k] = kv[k]
    params = dict(own, **(params or {}))
    head = ["shaders = %d" % n]
    if luts:
        head.append('textures = "%s"' % ";".join(t for t, _, _ in luts))
        for t, f, extra in luts:
            head.append('%s = "%s"' % (t, f.replace("\\", "/")))
            head += ['%s = "%s"' % (k, v) for k, v in extra.items()]
    if params:
        head.append('parameters = "%s"' % ";".join(params))
        head += ['%s = "%s"' % (k, v) for k, v in params.items()]
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        f.write("\n".join(head + lines) + "\n")
    return out_path


def resolve(app, choice):
    """The preset paths of a choice ("cur:<id>" or a pack-relative .glslp) and the curated parameter values."""
    if not choice or choice == "off":
        return [], {}
    root = pack_dir(app)
    if choice.startswith("cur:"):
        c = next((c for c in CURATED if c["id"] == choice[4:]), None)
        if not c:
            return [], {}
        return [os.path.normpath(os.path.join(root, p)) for p in c["presets"]], dict(c.get("params") or {})
    return [os.path.normpath(os.path.join(root, choice))], {}   # (normpath: one kind of separator on Windows)


def port_preset(app, choice, user_params=None):
    """(preset path for --shader, [--shader-param NAME=VALUE...]) for a choice, or (None, []) when it is off or the
    pack is missing.  A curated pick of several presets is joined into <app>/shaders/joined/<id>.glslp."""
    paths, cur = resolve(app, choice)
    if not paths or not all(os.path.isfile(p) for p in paths):
        return None, []
    if len(paths) == 1:
        preset = paths[0]
    else:
        preset = join_presets(paths, {}, os.path.join(app, "shaders", "joined", choice[4:] + ".glslp"))
    vals = dict(cur, **(user_params or {}))
    args = []
    for k, v in vals.items():
        args += ["--shader-param", "%s=%g" % (k, float(v))]
    return preset, args


def preview_key(choice, params):
    """Name of the preview of a shader with its values."""
    h = hashlib.sha1(repr((choice, sorted((params or {}).items()))).encode()).hexdigest()[:12]
    return re.sub(r"[^A-Za-z0-9]+", "_", choice)[-40:] + "_" + h


def previews_dir(app):
    """Folder of the previews."""
    return os.path.join(app, "shaders", "previews")


# the still the previews are made from: the user's own game, Village of All Beginnings (debug area select 0:0),
# drawn headless by the software renderer at frame 1700 (tombi2 --dump-frames)
SOURCE_FRAME = 1700


def source_frame_cmd(exe, source_args, out_dir):
    """Command that saves the frame used for the previews."""
    return [exe] + list(source_args) + ["--headless", "--frames", str(SOURCE_FRAME), "--skip-movies",
                                        "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:0:2",
                                        "--poke", "1250:8009C962:0:2", "--pad-script", "1000:start,1300:circle:3",
                                        "--dump-frames", out_dir, "--dump-every", str(SOURCE_FRAME),
                                        "--dump-from", str(SOURCE_FRAME)]


def source_frame_path(out_dir):
    """Path of that frame."""
    return os.path.join(out_dir, "frame_%06d.png" % SOURCE_FRAME)


def preview_cmd(exe, source_args, preset, param_args, src_png, out_png, size=(640, 512)):
    """Command that draws a preview."""
    cmd = [exe] + list(source_args) + ["--headless", "--renderer", "gl"]
    if preset:
        cmd += ["--shader", preset] + list(param_args)
    return cmd + ["--shader-preview", "%s:%s:%dx%d" % (src_png, out_png, size[0], size[1])]


# the launchers' and the Steam patcher's texts for Hari's presets (Android: strings.xml, the same words)
HARI_NAMES = {
    "sh.hari_ag": "Hari: Aperture Grille",
    "sh.hari_slot": "Hari: Slot Mask",
    "sh.hari_ntsc": "Hari: NTSC",
    "sh.hari_4x": "Hari: 4x",
}
HARI_TEXTS = {
    "en": dict(HARI_NAMES, **{
        "hari.btn": "Add Hari's 1080p shaders",
        "hari.hint": "83 CRT presets by Hari over guest.r's shaders, made for 1080p screens (about 1 MB). Heavy.",
        "shd.hari_ag": "Colour stripes and fine scan lines, as on a Trinitron. For 1080p screens. Heavy.",
        "shd.hari_slot": "Slot mask of a home TV, with scan lines. For 1080p screens. Heavy.",
        "shd.hari_ntsc": "The softness and colour bleed of a composite video cable. For 1080p screens. Heavy.",
        "shd.hari_4x": "For an internal resolution of 4x or more: it keeps the sharper 3D and adds only the mask, no scan lines. Heavy.",
    }),
    "es": dict(HARI_NAMES, **{
        "hari.btn": "Añadir los shaders 1080p de Hari",
        "hari.hint": "83 ajustes CRT de Hari sobre los shaders de guest.r, pensados para pantallas 1080p (alrededor de 1 MB). Pesados.",
        "shd.hari_ag": "Bandas de color y líneas de barrido finas, como en un Trinitron. Para pantallas 1080p. Pesado.",
        "shd.hari_slot": "Máscara de ranuras de un televisor doméstico, con líneas de barrido. Para pantallas 1080p. Pesado.",
        "shd.hari_ntsc": "La suavidad y el sangrado de color de un cable de vídeo compuesto. Para pantallas 1080p. Pesado.",
        "shd.hari_4x": "Para una resolución interna de 4x o más: conserva la nitidez del 3D y solo añade la máscara, sin líneas de barrido. Pesado.",
    }),
    "fr": dict(HARI_NAMES, **{
        "hari.btn": "Ajouter les shaders 1080p de Hari",
        "hari.hint": "83 préréglages CRT de Hari sur les shaders de guest.r, conçus pour les écrans 1080p (environ 1 Mo). Lourds.",
        "shd.hari_ag": "Bandes de couleur et fines lignes de balayage, comme sur un Trinitron. Pour écrans 1080p. Lourd.",
        "shd.hari_slot": "Masque à fentes d'un téléviseur de salon, avec lignes de balayage. Pour écrans 1080p. Lourd.",
        "shd.hari_ntsc": "La douceur et les bavures de couleur d'un câble vidéo composite. Pour écrans 1080p. Lourd.",
        "shd.hari_4x": "Pour une résolution interne de 4x ou plus : garde la netteté de la 3D et n'ajoute que le masque, sans lignes de balayage. Lourd.",
    }),
    "de": dict(HARI_NAMES, **{
        "hari.btn": "Haris 1080p-Shader hinzufügen",
        "hari.hint": "83 CRT-Voreinstellungen von Hari auf Basis der Shader von guest.r, für 1080p-Bildschirme (etwa 1 MB). Aufwendig.",
        "shd.hari_ag": "Farbstreifen und feine Bildzeilen wie bei einem Trinitron. Für 1080p-Bildschirme. Aufwendig.",
        "shd.hari_slot": "Schlitzmaske eines Heimfernsehers, mit Bildzeilen. Für 1080p-Bildschirme. Aufwendig.",
        "shd.hari_ntsc": "Die Weichheit und das Farbbluten eines Composite-Videokabels. Für 1080p-Bildschirme. Aufwendig.",
        "shd.hari_4x": "Für eine interne Auflösung ab 4x: behält die schärfere 3D-Grafik und fügt nur die Maske hinzu, ohne Bildzeilen. Aufwendig.",
    }),
    "it": dict(HARI_NAMES, **{
        "hari.btn": "Aggiungi gli shader 1080p di Hari",
        "hari.hint": "83 preset CRT di Hari basati sugli shader di guest.r, pensati per schermi 1080p (circa 1 MB). Pesanti.",
        "shd.hari_ag": "Strisce di colore e linee di scansione sottili, come su un Trinitron. Per schermi 1080p. Pesante.",
        "shd.hari_slot": "Maschera a fessure di un televisore domestico, con linee di scansione. Per schermi 1080p. Pesante.",
        "shd.hari_ntsc": "La morbidezza e le sbavature di colore di un cavo video composito. Per schermi 1080p. Pesante.",
        "shd.hari_4x": "Per una risoluzione interna di 4x o più: mantiene il 3D più nitido e aggiunge solo la maschera, senza linee di scansione. Pesante.",
    }),
    "nl": dict(HARI_NAMES, **{
        "hari.btn": "Hari's 1080p-shaders toevoegen",
        "hari.hint": "83 CRT-presets van Hari op basis van de shaders van guest.r, gemaakt voor 1080p-schermen (ongeveer 1 MB). Zwaar.",
        "shd.hari_ag": "Kleurstrepen en fijne beeldlijnen, zoals op een Trinitron. Voor 1080p-schermen. Zwaar.",
        "shd.hari_slot": "Sleufmasker van een huiskamer-tv, met beeldlijnen. Voor 1080p-schermen. Zwaar.",
        "shd.hari_ntsc": "De zachtheid en kleurvervloeiing van een composietvideokabel. Voor 1080p-schermen. Zwaar.",
        "shd.hari_4x": "Voor een interne resolutie van 4x of meer: houdt de scherpere 3D en voegt alleen het masker toe, zonder beeldlijnen. Zwaar.",
    }),
    "pt": dict(HARI_NAMES, **{
        "hari.btn": "Adicionar os shaders 1080p de Hari",
        "hari.hint": "83 predefinições CRT de Hari sobre os shaders de guest.r, feitas para ecrãs 1080p (cerca de 1 MB). Pesadas.",
        "shd.hari_ag": "Faixas de cor e linhas de varrimento finas, como num Trinitron. Para ecrãs 1080p. Pesado.",
        "shd.hari_slot": "Máscara de ranhuras de um televisor doméstico, com linhas de varrimento. Para ecrãs 1080p. Pesado.",
        "shd.hari_ntsc": "A suavidade e o borrão de cor de um cabo de vídeo composto. Para ecrãs 1080p. Pesado.",
        "shd.hari_4x": "Para uma resolução interna de 4x ou mais: mantém o 3D mais nítido e acrescenta só a máscara, sem linhas de varrimento. Pesado.",
    }),
    "sv": dict(HARI_NAMES, **{
        "hari.btn": "Lägg till Haris 1080p-shaders",
        "hari.hint": "83 CRT-förinställningar av Hari byggda på guest.r:s shaders, gjorda för 1080p-skärmar (cirka 1 MB). Tunga.",
        "shd.hari_ag": "Färgränder och fina bildlinjer, som på en Trinitron. För 1080p-skärmar. Tung.",
        "shd.hari_slot": "Slitsmasken hos en hem-tv, med bildlinjer. För 1080p-skärmar. Tung.",
        "shd.hari_ntsc": "Mjukheten och färgblödningen från en kompositkabel. För 1080p-skärmar. Tung.",
        "shd.hari_4x": "För en intern upplösning på 4x eller mer: behåller den skarpare 3D-grafiken och lägger bara till masken, utan bildlinjer. Tung.",
    }),
    "da": dict(HARI_NAMES, **{
        "hari.btn": "Tilføj Haris 1080p-shaders",
        "hari.hint": "83 CRT-forudindstillinger af Hari bygget på guest.r's shaders, lavet til 1080p-skærme (ca. 1 MB). Tunge.",
        "shd.hari_ag": "Farvestriber og fine billedlinjer som på en Trinitron. Til 1080p-skærme. Tung.",
        "shd.hari_slot": "Spaltemasken fra et hjemme-tv, med billedlinjer. Til 1080p-skærme. Tung.",
        "shd.hari_ntsc": "Blødheden og farveudflydningen fra et kompositkabel. Til 1080p-skærme. Tung.",
        "shd.hari_4x": "Til en intern opløsning på 4x eller mere: beholder den skarpere 3D og tilføjer kun masken, uden billedlinjer. Tung.",
    }),
    "pl": dict(HARI_NAMES, **{
        "hari.btn": "Dodaj shadery 1080p Hari",
        "hari.hint": "83 ustawienia CRT autorstwa Hari na bazie shaderów guest.r, do ekranów 1080p (około 1 MB). Wymagające.",
        "shd.hari_ag": "Kolorowe paski i cienkie linie obrazu jak w Trinitronie. Do ekranów 1080p. Wymagający.",
        "shd.hari_slot": "Maska szczelinowa domowego telewizora, z liniami obrazu. Do ekranów 1080p. Wymagający.",
        "shd.hari_ntsc": "Miękkość i rozmycie kolorów kabla kompozytowego. Do ekranów 1080p. Wymagający.",
        "shd.hari_4x": "Do rozdzielczości wewnętrznej 4x lub wyższej: zachowuje ostrzejsze 3D i dodaje tylko maskę, bez linii obrazu. Wymagający.",
    }),
    "ru": dict(HARI_NAMES, **{
        "hari.btn": "Добавить шейдеры Hari для 1080p",
        "hari.hint": "83 CRT-пресета Hari на основе шейдеров guest.r для экранов 1080p (около 1 МБ). Тяжёлые.",
        "shd.hari_ag": "Цветные полосы и тонкие строки развёртки, как у Trinitron. Для экранов 1080p. Тяжёлый.",
        "shd.hari_slot": "Щелевая маска домашнего телевизора со строками развёртки. Для экранов 1080p. Тяжёлый.",
        "shd.hari_ntsc": "Мягкость и растекание цвета композитного видеокабеля. Для экранов 1080p. Тяжёлый.",
        "shd.hari_4x": "Для внутреннего разрешения 4x и выше: сохраняет чёткое 3D и добавляет только маску, без строк развёртки. Тяжёлый.",
    }),
    "hy": dict(HARI_NAMES, **{
        "hari.btn": "Ավելացնել Hari-ի 1080p շեյդերները",
        "hari.hint": "Hari-ի 83 CRT կարգավորում՝ guest.r-ի շեյդերների հիման վրա, 1080p էկրանների համար (մոտ 1 ՄԲ)։ Ծանր են։",
        "shd.hari_ag": "Գունավոր շերտեր և բարակ տողեր, ինչպես Trinitron-ում։ 1080p էկրանների համար։ Ծանր է։",
        "shd.hari_slot": "Տնային հեռուստացույցի ճեղքավոր դիմակ՝ տողերով։ 1080p էկրանների համար։ Ծանր է։",
        "shd.hari_ntsc": "Կոմպոզիտային մալուխի փափկությունն ու գույների տարածումը։ 1080p էկրանների համար։ Ծանր է։",
        "shd.hari_4x": "4x և ավելի ներքին թույլտվության համար՝ պահպանում է հստակ 3D-ն և ավելացնում է միայն դիմակը՝ առանց տողերի։ Ծանր է։",
    }),
    "ja": dict(HARI_NAMES, **{
        "hari.btn": "Hari の 1080p シェーダーを追加",
        "hari.hint": "guest.r のシェーダーをもとにした Hari の CRT プリセット 83 種（1080p 画面向け、約 1 MB）。重めです。",
        "shd.hari_ag": "トリニトロンのような色の縞と細い走査線。1080p 画面向け。重い。",
        "shd.hari_slot": "家庭用テレビのスロットマスクと走査線。1080p 画面向け。重い。",
        "shd.hari_ntsc": "コンポジットケーブルのやわらかさと色にじみ。1080p 画面向け。重い。",
        "shd.hari_4x": "内部解像度 4x 以上向け：くっきりした 3D を保ち、走査線なしでマスクだけを加えます。重い。",
    }),
}
