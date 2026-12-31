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
HOVER = dict(turns=36, steps=8, size=284, files=2, swing=True)    # (still but for its wings: there and back over the same pictures)
COLS = 12                                           # pictures in a row of a sheet

# the sprite's palettes in VRAM: Tomba's head and arms, his trousers (Normal, Jumping, Dashing, Flash: DAT_8007A024), the pig's, the bird's
HEAD, PANTS, PIG, BIRD, WINGED = 0x7808, {"green": 0x7848, "purple": 0x78C8, "grey": 0x7948, "red": 0x79C8}, 0x7C13, 0x7C0E, 0x7C10
WINGED_ROOM = (3, 2, 1900, -1100)                   # the winged pigs' own room (Lava Caves) and where Tomba is put to be near one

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
SHEETS["wings"] = (2, "winged", 1126, 10, HOVER, 40)      # (from 1000 on: purple and with wings, tools/site_models.c)
SHEETS["wings-fly"] = (2, "winged", 1200, 4, MOVE, 40)
SHEETS["kokka"] = (3, "bird", 0, 1, STILL, 40)
SHEETS["kokka-fly"] = (3, "bird", 2, 8, MOVE, 40)

# Tomba's own drawings (tools/anim.py), to stand beside the model in the same viewer: tomba-2d-COLOUR.webp, cells of CELL
# with his feet's middle at PIVOT.  First the ones the game turns him round with while he stands, from the front (90 degrees)
# through his right side (0) to the back (-90); site.js mirrors them for the other half.  Then his run, which was only ever
# drawn from the side: there site.js turns the drawing itself, as a sheet of card.
TURN, RUN, CELL, PIVOT = [2, 0, 3, 4, 5, 6, 7, 1], list(range(25, 41)), 72, (36, 40)


def files(name):
    """the files of a sheet"""
    n = SHEETS[name][4].get("files", 1) if name in SHEETS else 1
    return [name + ("" if n == 1 else "-%d" % (k + 1)) + ".webp" for k in range(n)]


def vram_of(tmp, area, section, frames, more=()):
    """the VRAM of the port `frames` frames into a run that enters a room from the debug select"""
    d = os.path.join(tmp, "%d-%d" % (area, section))
    os.makedirs(d)
    raw = os.path.join(d, "vram.bin")
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_VRAM_RAW=raw)
    subprocess.run([PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--skip-movies", "--save-dir", d,
                    "--pad-script", "1000:start,1300:circle:3", "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:%X:2" % area,
                    "--poke", "1250:8009C962:%X:2" % section, *more, "--dump-frames", d, "--dump-every", "50", "--dump-from",
                    str(frames), "--dump-vram", "--frames", str(frames + 1)], env=env, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL, timeout=300)
    return open(raw, "rb").read()


def palettes(tmp):
    """{name: 32 words}, from the VRAM of the Village of All Beginnings (a pig and the Kokka bird are there) and of the
    Lava Caves (the winged pig)"""
    area, section, x, y = WINGED_ROOM
    there = [a for f in range(1560, 1660, 10) for p, v in ((0x800A604A, x), (0x800A604E, y))
             for a in ("--poke", "%d:%X:%X:2" % (f, p, v & 0xFFFF))]
    with ThreadPoolExecutor(2) as ex:
        village = ex.submit(vram_of, tmp, 0, 1, 1700)
        caves = ex.submit(vram_of, tmp, area, section, 2100, there + ["--poke-every", "1:8009D2C3:4:1"])      # (vitality kept)
        village, caves = village.result(), caves.result()
    row = lambda vram, i: vram[((i >> 6) * 1024 + (i & 63) * 16) * 2:][:32]
    out = {n: row(village, HEAD) + row(village, c) for n, c in PANTS.items()}
    out["pig"], out["bird"], out["winged"] = row(village, PIG) * 2, row(village, BIRD) * 2, row(caves, WINGED) * 2
    return out


def drawings(pal, out):
    """tomba-2d-COLOUR.webp for the four trousers"""
    import anim
    from PIL import Image
    spr = anim.Sprites()
    im = Image.new("RGBA", (CELL * 8, CELL * 3))
    for k, i in enumerate(TURN + RUN):
        pic, (x, y) = spr.frame(i)
        box = pic.getbbox()
        x, y, pic = x + box[0] + PIVOT[0], y + box[1] + PIVOT[1], pic.crop(box)
        assert x >= 0 and y >= 0 and x + pic.width <= CELL and y + pic.height <= CELL, i
        im.paste(pic, (k % 8 * CELL + x, k // 8 * CELL + y))
    raw = im.tobytes()
    was = [tuple(raw[i:i + 4]) for i in range(0, len(raw), 4)]
    rgb = lambda p: [anim.A.rgb555(v) for v in struct.unpack("<16H", p[32:])]
    for c in PANTS:
        to = {tuple(a): tuple(b) for a, b in zip(rgb(pal["green"])[1:], rgb(pal[c])[1:]) if a != b}
        px = [to[p[:3]] + p[3:] if p[3] and p[:3] in to else p for p in was]
        assert c == "green" or px != was, c
        o = Image.new("RGBA", im.size)
        o.putdata(px)
        o.save(os.path.join(out, "tomba-2d-%s.webp" % c), "WEBP", lossless=True)
    return "tomba-2d: %d drawings, four trousers" % len(TURN + RUN)


def build(tmp, model):
    """Compiles the drawing program for a model."""
    exe = os.path.join(tmp, "m%d" % model)
    more = {1: [], 2: ["tomba3d.c"], 3: ["tomba3d.c", "pigs3d.c"]}[model]
    subprocess.run(["gcc", "-w", "-O2", "-DMODEL=%d" % model, "-I" + os.path.join(ROOT, "port2", "include"), "-I" + RT,
                    "-I" + os.path.join(ROOT, "include"), "-o", exe, os.path.join(ROOT, "tools", "site_models.c")]
                   + [os.path.join(RT, f) for f in more] + ["-lm"], check=True)
    return exe


def draw(exe, disc, pal, jobs, w, h, scale, cy):
    """Runs the drawing program."""
    r = subprocess.run([exe, disc, pal, str(w), str(h), "%f" % scale, "0", "%f" % cy, str(TILT)], stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL, input="".join("%d %d %f %f 0\n" % j for j in jobs).encode(), check=True)
    n = w * h * 4
    return [r.stdout[i:i + n] for i in range(0, len(r.stdout), n)]


def sheet(name, exe, disc, pal, out, quality):
    """Saves a model's frames as one picture."""
    from PIL import Image
    _, _, pose, count, shape, first = SHEETS[name]
    turns, steps = shape["turns"], shape["steps"]
    jobs = [(pose, count, i * count / 2 / (steps - 1) if shape.get("swing") else i * count / steps, first + k * 360 / turns) for i in range(steps) for k in range(turns)]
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
    """Command line entry."""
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
        colours = palettes(tmp)
        if not a.only or "tomba-2d" in a.only.split(","):
            print(drawings(colours, a.out))
        for n, p in colours.items():
            pal[n] = os.path.join(tmp, n + ".pal")
            open(pal[n], "wb").write(p)
        exe = {m: build(tmp, m) for m in {SHEETS[n][0] for n in names}}
        with ThreadPoolExecutor(os.cpu_count()) as ex:
            for line in ex.map(lambda n: sheet(n, exe[SHEETS[n][0]], a.disc2, pal[SHEETS[n][1]], a.out, a.quality), names):
                print(line)


if __name__ == "__main__":
    main()
