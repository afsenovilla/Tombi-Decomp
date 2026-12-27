#!/usr/bin/env python3
"""The 3D models of the website that can be turned with a finger: pictures from every side, made from your own discs.

  bash tools/disc_fetch.sh T2_USA      # Tombi! 2 -> game_t2_usa/fs (any release, or --disc2 DISC)
  python3 tools/site_models.py [--out build/site/media/m3d]

The website never gets a mesh or a texture: tools/site_models.c draws the port's own models (port2/runtime/tomba3d.c, pigs3d.c,
birds3d.c) turned a few degrees at a time, and each sheet NAME.webp holds those pictures, `turns` to a row group and one group
for each `steps` of the movement.  site.js shows the one the finger asks for.  SHEETS below is what tools/site_build.py reads to
write the viewer.  As the rest of the site's pictures the sheets are never committed to master, only to gh-pages.

The colours are the first game's: its palettes are read from the VRAM of the port running headless.
"""
import argparse, os, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = os.path.join(ROOT, "build", "port2", "tombi2")
RT = os.path.join(ROOT, "port2", "runtime")
TILT = 7                                            # degrees the eye looks down from
STILL = dict(turns=48, steps=1, size=400)
MOVE = dict(turns=18, steps=16, size=284, files=2)    # (in two files: a phone does not like one picture of 22 megapixels)
COLS = 12                                           # pictures in a row of a sheet

# the sprite's palettes in VRAM: Tomba's head and arms, his trousers (Normal, Jumping, Dashing, Flash: DAT_8007A024), the pig's, the bird's
HEAD, PANTS, PIG, BIRD = 0x7808, {"green": 0x7848, "purple": 0x78C8, "grey": 0x7948, "red": 0x79C8}, 0x7C13, 0x7C0E

# name: (program, palette, first pose, poses in the loop, sheet shape, degrees the first picture is turned).  Tomba's run is
# the second game's own, four poses followed on a curve, and so is the way he stands (its pose 0): the port's (drawings 0, 25-40)
# are fitted to the sprite, and only look right from the side (the user, 2026-12-27: "Tombi en movimiento es súper ortopédico",
# "El modelo quieto de tombi tiene una postura rara en la web")
SHEETS = {}
for _c in PANTS:
    SHEETS["tomba-" + _c] = (1, _c, 1000, 1, STILL, 50)
    SHEETS["tomba-run-" + _c] = (1, _c, 1024, 4, MOVE, 40)
SHEETS["pig"] = (2, "pig", 128, 1, STILL, 40)
SHEETS["pig-walk"] = (2, "pig", 299, 14, MOVE, 40)
SHEETS["kokka"] = (3, "bird", 0, 1, STILL, 40)
SHEETS["kokka-fly"] = (3, "bird", 2, 8, MOVE, 40)


def files(name):
    """the files of a sheet"""
    n = SHEETS[name][4].get("files", 1)
    return [name + ("" if n == 1 else "-%d" % (k + 1)) + ".webp" for k in range(n)]


def palettes(tmp):
    """{name: 32 words}, from the VRAM of the Village of All Beginnings (a pig and the Kokka bird are there)"""
    raw = os.path.join(tmp, "vram.bin")
    os.makedirs(os.path.join(tmp, "f"))
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_VRAM_RAW=raw)
    subprocess.run([PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--skip-movies", "--save-dir", tmp,
                    "--pad-script", "1000:start,1300:circle:3", "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:0:2",
                    "--poke", "1250:8009C962:1:2", "--dump-frames", os.path.join(tmp, "f"), "--dump-every", "50", "--dump-from",
                    "1700", "--dump-vram", "--frames", "1701"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
    vram = open(raw, "rb").read()
    row = lambda i: vram[((i >> 6) * 1024 + (i & 63) * 16) * 2:][:32]
    out = {n: row(HEAD) + row(c) for n, c in PANTS.items()}
    out["pig"], out["bird"] = row(PIG) * 2, row(BIRD) * 2
    return out


def build(tmp, model):
    exe = os.path.join(tmp, "m%d" % model)
    more = {1: [], 2: ["tomba3d.c"], 3: ["tomba3d.c", "pigs3d.c"]}[model]
    subprocess.run(["gcc", "-w", "-O2", "-DMODEL=%d" % model, "-I" + os.path.join(ROOT, "port2", "include"), "-I" + RT,
                    "-I" + os.path.join(ROOT, "include"), "-o", exe, os.path.join(ROOT, "tools", "site_models.c")]
                   + [os.path.join(RT, f) for f in more] + ["-lm"], check=True)
    return exe


def draw(exe, disc, pal, jobs, w, h, scale, cy):
    r = subprocess.run([exe, disc, pal, str(w), str(h), "%f" % scale, "0", "%f" % cy, str(TILT)], stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL, input="".join("%d %d %f %f 0\n" % j for j in jobs).encode(), check=True)
    n = w * h * 4
    return [r.stdout[i:i + n] for i in range(0, len(r.stdout), n)]


def sheet(name, exe, disc, pal, out, quality):
    from PIL import Image
    _, _, pose, count, shape, first = SHEETS[name]
    turns, steps = shape["turns"], shape["steps"]
    jobs = [(pose, count, i * count / steps, first + k * 360 / turns) for i in range(steps) for k in range(turns)]
    # how much room it takes from every side: the axis it turns on stays in the middle of the picture
    box = None
    for px in draw(exe, disc, pal, jobs, 200, 200, 0.2, 0):
        b = Image.frombytes("RGBA", (200, 200), px).getchannel("A").getbbox()
        box = b if box is None else (min(box[0], b[0]), min(box[1], b[1]), max(box[2], b[2]), max(box[3], b[3]))
    assert min(box[:2]) > 0 and max(box[2:]) < 200, name
    half, top, bottom = max(100 - box[0], box[2] - 100) / 0.2, (box[1] - 100) / 0.2, (box[3] - 100) / 0.2
    scale = (shape["size"] - 8) / max(2 * half, bottom - top)
    w, h = (int(n * scale + 8) // 2 * 2 for n in (2 * half, bottom - top))
    pictures, names, kb = draw(exe, disc, pal, jobs, w, h, scale, (top + bottom) / 2), files(name), 0
    each = len(pictures) // len(names)
    for f, dst in enumerate(names):
        im = Image.new("RGBA", (w * COLS, h * ((each + COLS - 1) // COLS)))
        for i, px in enumerate(pictures[f * each:(f + 1) * each]):
            im.paste(Image.frombytes("RGBA", (w, h), px), (i % COLS * w, i // COLS * h))
        dst = os.path.join(out, dst)
        im.save(dst, "WEBP", quality=quality, alpha_quality=90, method=4)
        kb += os.path.getsize(dst) // 1024
    return "%s: %d x %d, %d pictures, %d KB" % (name, w, h, len(jobs), kb)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "site", "media", "m3d"))
    ap.add_argument("--disc2", default=os.path.join(ROOT, "game_t2_usa", "fs"))
    ap.add_argument("--only", default="")
    ap.add_argument("--quality", type=int, default=60)
    a = ap.parse_args()
    if not os.path.exists(a.disc2):
        sys.exit("no Tombi! 2 disc: bash tools/disc_fetch.sh T2_USA, or --disc2 DISC")
    os.makedirs(a.out, exist_ok=True)
    names = [n for n in SHEETS if not a.only or n in a.only.split(",")]
    with tempfile.TemporaryDirectory() as tmp:
        pal = {}
        for n, p in palettes(tmp).items():
            pal[n] = os.path.join(tmp, n + ".pal")
            open(pal[n], "wb").write(p)
        exe = {m: build(tmp, m) for m in {SHEETS[n][0] for n in names}}
        with ThreadPoolExecutor(os.cpu_count()) as ex:
            for line in ex.map(lambda n: sheet(n, exe[SHEETS[n][0]], a.disc2, pal[SHEETS[n][1]], a.out, a.quality), names):
                print(line)


if __name__ == "__main__":
    main()
