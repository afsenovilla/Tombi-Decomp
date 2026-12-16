"""RetroArch GLSL shader presets for the launchers (docs/PORT.md "RetroArch shaders").

The port draws through libretro's GLSL presets (--shader PRESET.glslp, --shader-param NAME=VALUE).  The presets come
from libretro's own pack, which the user downloads from the launcher (it is GPL: the port never ships it), unpacked
into <app>/shaders/glsl.  This module: the download, the list of presets, the curated picks (Retro Game Corps' PS1
recommendations and a few more), a preset's parameters (#pragma parameter), the preset file the port is given (a
curated pick can join two presets, as RetroArch's "append"), and the preview command lines (--shader-preview).
"""
import hashlib, os, re, shutil, tempfile, urllib.request, zipfile

PACK_URL = "https://buildbot.libretro.com/assets/frontend/shaders_glsl.zip"

# the curated picks: id, the presets joined in order (relative to the pack), their parameter values, how heavy
# (1 light .. 3 heavy). Names and descriptions: the launchers' texts ("sh.<id>", "shd.<id>").
CURATED = [
    {"id": "pixel_aa", "presets": ["pixel-art-scaling/pixel_aa_fast.glslp"], "heavy": 1},
    {"id": "bandlimit", "presets": ["interpolation/bandlimit-pixel.glslp"], "heavy": 1},
    {"id": "crt_1tap", "presets": ["crt/crt-1tap.glslp"], "heavy": 1},
    {"id": "zfast", "presets": ["crt/zfast_crt_geo_svideo.glslp"], "heavy": 1},
    {"id": "glow_crt", "presets": ["blurs/kawase_glow.glslp", "crt/zfast_crt_geo_svideo.glslp"],
     "params": {"SCANLINE_WEIGHT": 12.0, "MASK_DARK": 0.4, "blurx": 0.5, "blury": -0.2}, "heavy": 2},
    {"id": "blurpi", "presets": ["crt/crt-blurPi.glslp"], "heavy": 1},
    {"id": "consumer", "presets": ["crt/crt-consumer.glslp"], "heavy": 2},
    {"id": "royale", "presets": ["crt/crt-royale.glslp"], "heavy": 3},
]
CURATED_IDS = [c["id"] for c in CURATED]


def pack_dir(app):
    return os.path.join(app, "shaders", "glsl")


def pack_ready(app):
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
        shutil.rmtree(dest, ignore_errors=True)
        os.replace(new, dest)
    finally:
        try:
            os.remove(tmp)
        except OSError:
            pass


def list_presets(app):
    """Every .glslp of the pack, relative paths with /, sorted (folder, then name)."""
    root = pack_dir(app)
    out = []
    for d, _dirs, files in os.walk(root):
        for f in files:
            if f.endswith(".glslp"):
                out.append(os.path.relpath(os.path.join(d, f), root).replace(os.sep, "/"))
    return sorted(out, key=lambda p: (p.count("/") == 0, p.lower()))


def _read_preset(path, depth=0):
    """key -> value of a .glslp (with its #reference files first); shaderN joined to full paths."""
    kv = {}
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
            try:
                with open(f, encoding="utf-8", errors="replace") as fh:
                    src = fh.read()
            except (OSError, TypeError):
                continue
            for m in re.finditer(r'^\s*#pragma\s+parameter\s+(\S+)\s+"([^"]*)"\s+([-\d.eE+]+)\s+([-\d.eE+]+)\s+'
                                 r'([-\d.eE+]+)(?:\s+([-\d.eE+]+))?', src, re.M):
                name = m.group(1)
                if name in seen:
                    continue
                seen.add(name)
                dflt, lo, hi = float(m.group(3)), float(m.group(4)), float(m.group(5))
                step = float(m.group(6)) if m.group(6) else (hi - lo) / 100 or 1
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
    h = hashlib.sha1(repr((choice, sorted((params or {}).items()))).encode()).hexdigest()[:12]
    return re.sub(r"[^A-Za-z0-9]+", "_", choice)[-40:] + "_" + h


def previews_dir(app):
    return os.path.join(app, "shaders", "previews")


# the still the previews are made from: the user's own game, Village of All Beginnings (debug area select 0:0),
# drawn headless by the software renderer at frame 1700 (tombi2 --dump-frames)
SOURCE_FRAME = 1700


def source_frame_cmd(exe, source_args, out_dir):
    return [exe] + list(source_args) + ["--headless", "--frames", str(SOURCE_FRAME), "--skip-movies",
                                        "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:0:2",
                                        "--poke", "1250:8009C962:0:2", "--pad-script", "1000:start,1300:circle:3",
                                        "--dump-frames", out_dir, "--dump-every", str(SOURCE_FRAME),
                                        "--dump-from", str(SOURCE_FRAME)]


def source_frame_path(out_dir):
    return os.path.join(out_dir, "frame_%06d.png" % SOURCE_FRAME)


def preview_cmd(exe, source_args, preset, param_args, src_png, out_png, size=(640, 512)):
    cmd = [exe] + list(source_args) + ["--headless", "--renderer", "gl"]
    if preset:
        cmd += ["--shader", preset] + list(param_args)
    return cmd + ["--shader-preview", "%s:%s:%dx%d" % (src_png, out_png, size[0], size[1])]
