#!/usr/bin/env python3
"""The launcher's look: the wood, stone, windows, leaves and Tombi faces of the game's own Select menu.

Nothing of the game is shipped: the pieces are cut from the player's own disc (coordinates only here) into the launcher's
cache (library/<serial>/skin/), and until a disc is added the same pieces are drawn by the code below (fallback).
The Android launcher has the same code in Skin.java: keep the two in step (both print the same bytes: test_launcher_skin.py
holds the checksums of the drawn set).

  python3 tools/launcher_skin.py DATA_DIR OUT_DIR      cut the pieces of an extracted game
  python3 tools/launcher_skin.py - OUT_DIR             the drawn set

Pieces, RGBA at the console's own pixel size (scale them with nearest neighbour):
  stone 80x56 (tiles)   bar 512x24 (plank, tiles along x)   win9 24x24 (nine-slice, 8 px corners)
  leaf 56x40 (the button without its word)   face0..face3 24x24 (normal, trousers, angry, laughing)
"""
import os, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game_library as GL

FORMAT = 1                     # bump when the pieces change: older caches are made again
PIECES = ("stone", "bar", "win9", "leaf", "face0", "face1", "face2", "face3")

# the sub-screen page (4 bpp, 128 bytes of it per row): (files holding a variant of it, bytes per row in the file); the
# page's CLUT rows: (sub-screen overlay, file offset of the 48-colour rows).  The leaf button has a word baked in: the
# blank one is put together from every variant the disc has.
_PAL = dict(pages=tuple("SYSTEM/A%d0301.000" % n for n in range(1, 10)), stride=128,
            clut="SYSTEM/D0SPSUB.BIN", off=0x98B8)
SOURCES = {
    GL.PAL_SHA1: _PAL,
    GL.PAL_REV0_SHA1: _PAL,
    GL.USA_SHA1: dict(pages=("SYSTEM/A00014.000",), stride=512, clut="SYSTEM/DSPSUB.BIN", off=0x962C),
    GL.JP_SHA1: dict(pages=("SYSTEM/A00014.000",), stride=768, clut="SYSTEM/DSPSUB.BIN", off=0x94B8),   # see cut()
}
FULL = (GL.PAL_SHA1, GL.PAL_REV0_SHA1, GL.USA_SHA1)         # the discs with the whole look
LEAVES = ((0x28, 0x40), (0x08, 0x68), (0x40, 0x68))


class Pic:
    """w x h pixels, each (r, g, b, a)."""
    def __init__(self, w, h, fill=(0, 0, 0, 0)):
        self.w, self.h, self.px = w, h, [fill] * (w * h)

    def get(self, x, y):
        return self.px[y * self.w + x]

    def put(self, x, y, c):
        self.px[y * self.w + x] = c

    def rgba(self):
        return b"".join(bytes(c) for c in self.px)


class Rnd:
    """A small generator written out, so that Skin.java draws the same picture."""
    def __init__(self, seed):
        self.s = seed

    def n(self, k):
        self.s = (self.s * 1103515245 + 12345) & 0x7FFFFFFF
        return (self.s >> 8) % k


# ---------------------------------------------------------------------------------------------- from the disc
def _sprite(page, stride, clut, u, v, w, h, row):
    out = Pic(w, h)
    for y in range(h):
        for x in range(w):
            b = page[(v + y) * stride + (u + x) // 2]
            c = struct.unpack_from("<H", clut, row * 96 + 2 * (b >> 4 if (u + x) & 1 else b & 15))[0]
            if c:
                out.put(x, y, (GL._c8(c & 31), GL._c8(c >> 5 & 31), GL._c8(c >> 10 & 31), 255))
    return out


def _blank_leaf(variants):
    """The leaf button without its word: per pixel the most common colour that is not the word's (the word is the only
    thing with blue in it), and what every variant covers taken from the pixels around."""
    word = lambda c: c[3] and c[2] > 120
    w, h = variants[0].w, variants[0].h
    out, hole = Pic(w, h), []
    for i in range(w * h):
        n = {}
        for s in variants:
            c = s.px[i]
            if not word(c):
                n[c] = n.get(c, 0) + 1
        if n:
            best = max(n.values())
            out.px[i] = min(c for c in n if n[c] == best)
        else:
            hole.append(i)
    while hole:
        left, new = [], []
        for i in hole:
            x, y = i % w, i // w
            near = [out.get(x + a, y + b) for b in (-1, 0, 1) for a in (-1, 0, 1) if 0 <= x + a < w and 0 <= y + b < h]
            near = sorted((c for c in near if c[3]), key=lambda c: (c[0] + c[1] + c[2], c))
            (new.append((i, near[len(near) // 2])) if near else left.append(i))
        for i, c in new:
            out.px[i] = c
        if not new:
            break
        hole = left
    return out


def _bar(m, seed=3, w=512, notches=(60, 215, 390)):
    """A long plank without seams from the 31 px middle piece m of the game's: each run of rows mirrored and shifted."""
    r, out = Rnd(seed), Pic(w, 24)
    mirror = lambda x: x % 62 if x % 62 < 31 else 61 - x % 62
    off = 0
    for y in range(3, 20):
        if y == 3 or r.n(100) < 45:
            off = r.n(62)
        for x in range(w):
            out.put(x, y, m.get(mirror(x + off), y))
    for x in range(w):
        k = x % 36
        c = 13 + (k if k < 18 else 35 - k)
        t = (x + 9) % 14
        t = t if t < 7 else 13 - t
        for y in range(20, 24):
            out.put(x, y, m.get(c, y))
        for y in range(3):
            out.put(x, y, m.get(t, y))
    for x0 in notches:                       # the plank's own chipped edge here and there
        for x in range(13):
            for y in range(18, 24):
                out.put(x0 + x, y, m.get(x, y))
    return out


def _win9(s):
    """24 x 24 nine-slice of the 248 x 32 window: its corners, one clean column / row of every side."""
    W, H, out = s.w, s.h, Pic(24, 24)
    for y in range(24):
        for x in range(24):
            sx = x if x < 8 else W - 24 + x if x >= 16 else 124
            sy = y if y < 8 else H - 24 + y if y >= 16 else 16
            out.put(x, y, s.get(sx, sy))
    return out


def cut(src, sha1):
    """{piece: Pic} from the player's disc; ValueError / KeyError / OSError when it is not the picture expected.
    The Japanese menu has no wood, stone or leaves (another design): only its faces and window, the rest is drawn."""
    d = SOURCES[sha1]
    st = d["stride"]
    pages = []
    for n in d["pages"]:
        try:
            p = src.read(n)
        except (OSError, KeyError):
            continue
        if len(p) >= st * 256:
            pages.append(p)
    clut = src.read(d["clut"])[d["off"]:d["off"] + 96 * 31]
    if not pages or len(clut) < 96 * 31:
        raise ValueError("no sub-screen page")
    s = lambda *a: _sprite(pages[0], st, clut, *a)
    if sha1 == GL.JP_SHA1:
        out = dict(fallback(), win9=_win9(s(0, 216, 248, 32, 0)))
    else:
        out = {"stone": s(152, 0, 80, 56, 0), "bar": _bar(s(193, 128, 31, 24, 1)), "win9": _win9(s(0, 216, 248, 32, 7)),
               "leaf": _blank_leaf([_sprite(p, st, clut, u, v, 56, 40, 4) for p in pages for u, v in LEAVES])}
    for i in range(4):
        out["face%d" % i] = s(8 + i * 24, 8, 24, 24, 2)
    # what every version shows: an opaque stone, a light window, green leaves
    mid, leaf = out["win9"].get(12, 12), [c for c in out["leaf"].px if c[3]]
    if any(not c[3] for c in out["stone"].px) or min(mid[:3]) < 150 or not leaf or \
            sum(c[1] > c[0] for c in leaf) * 2 < len(leaf):
        raise ValueError("not the expected sub-screen page")
    return out


# ---------------------------------------------------------------------------------------------- drawn here
def _mix(a, b, k, n):
    return tuple((a[i] * (n - k) + b[i] * k) // n for i in range(3)) + (255,)


def _stone():
    r, out = Rnd(11), Pic(80, 56)
    pts = [(gx * 10 + 1 + r.n(8), gy * 8 + 1 + r.n(6), r.n(5)) for gy in range(7) for gx in range(8)]
    tones = ((126, 108, 98), (142, 120, 112), (112, 98, 92), (134, 116, 100), (120, 104, 106))
    for y in range(56):
        for x in range(80):
            best = second = 1 << 30
            tone, top = 0, 0
            for px, py, t in pts:
                dx, dy = abs(x - px), abs(y - py)
                dx, dy = min(dx, 80 - dx), min(dy, 56 - dy)
                k = dx * dx * 2 + dy * dy * 3
                if k < best:
                    second, best, tone, top = best, k, t, (y - py + 56) % 56 > 28
                elif k < second:
                    second = k
            c = tones[tone]
            if second - best < 14:
                c = (74, 60, 56)
            elif second - best < 34:
                c = tuple(v + (22 if top else -14) for v in c)
            elif r.n(9) == 0:
                c = tuple(v - 10 for v in c)
            out.put(x, y, c + (255,))
    return out


def _plank():
    """the 31 x 24 middle piece _bar repeats"""
    r, out = Rnd(5), Pic(31, 24)
    light, dark = (206, 140, 66), (140, 82, 34)
    for y in range(24):
        k = 20 + 60 * abs(y - 8) // 16 + r.n(26)
        for x in range(31):
            if x % 6 == 0:
                k = max(6, min(96, k + r.n(17) - 8))
            out.put(x, y, _mix(light, dark, k, 100))
    for x in range(31):
        out.put(x, 0, (66, 36, 16, 255))
        out.put(x, 1, (232, 176, 98, 255))
        out.put(x, 2, (214, 152, 78, 255))
        out.put(x, 21, (112, 62, 26, 255))
        out.put(x, 22, (84, 46, 20, 255))
        out.put(x, 23, (50, 26, 12, 255))
    for x, y in ((3, 21), (4, 21), (5, 21), (6, 21), (4, 20), (5, 20), (9, 21), (10, 21)):     # the chip
        out.put(x, y, (66, 36, 16, 255))
    for x in range(3, 8):
        for y in (22, 23):
            out.put(x, y, (0, 0, 0, 0))
    return out


def _window():
    rings = ((92, 68, 34), (176, 150, 98), (222, 200, 150), (198, 172, 118), (140, 110, 66), (236, 214, 184))
    out = Pic(24, 24, (255, 238, 222, 255))
    for y in range(24):
        for x in range(24):
            a, b = min(x, 23 - x), min(y, 23 - y)
            k = min(a, b)
            if a < 3 and b < 3 and a + b < 5:           # round corners, in steps
                k = a + b - 2
            if k < 0:
                out.put(x, y, (0, 0, 0, 0))
            elif k < len(rings):
                out.put(x, y, rings[k] + (255,))
    return out


def _leaf():
    """a bunch of pointed leaves: (tip x, tip y, stem x, stem y, half width), back to front"""
    fan = ((13, 1, 24, 24, 5), (43, 1, 32, 24, 5), (28, 0, 28, 22, 5), (1, 11, 26, 20, 5), (54, 11, 30, 20, 5),
           (10, 39, 26, 12, 6), (46, 39, 30, 12, 6), (3, 27, 26, 13, 6), (52, 27, 30, 13, 6), (28, 39, 28, 10, 6),
           (19, 37, 23, 11, 6), (37, 37, 33, 11, 6))
    out = Pic(56, 40)
    for tx, ty, bx, by, hw in fan:
        dx, dy = tx - bx, ty - by
        q = dx * dx + dy * dy
        for y in range(40):
            for x in range(56):
                t = ((x - bx) * dx + (y - by) * dy) * 1000 // q          # 0 at the stem .. 1000 at the tip
                if t < 0 or t > 1000:
                    continue
                k = (400 - t) * 1000 // 400 if t < 400 else (t - 400) * 1000 // 600
                half = hw * (1000 - k * k // 1000) // 10                 # 1/100 px: a belly, then a point
                side = (x - bx) * dy - (y - by) * dx
                d2 = side * side * 10000 // q                            # 1/100 px, squared
                if d2 > half * half:
                    continue
                edge = max(0, half - 120)
                if d2 > edge * edge:
                    c = (24, 66, 10)
                elif d2 < 3000:
                    c = (46, 108, 18)                                    # the rib
                else:
                    c = _mix((70, 142, 20), (150, 214, 44), t if side * (1 if dx >= 0 else -1) < 0 else t // 2, 1000)[:3]
                out.put(x, y, c + (255,))
    return out


def _disc():
    """in place of Tombi's face: a disc, on the green square of the game's"""
    out = Pic(24, 24, (24, 104, 34, 255))
    for y in range(24):
        for x in range(24):
            q = (2 * x - 23) ** 2 + (2 * y - 23) ** 2
            if min(x, y, 23 - x, 23 - y) == 0:
                c = (18, 14, 12)
            elif q <= 9:
                c = (24, 104, 34)
            elif q <= 25 or 361 < q <= 441:
                c = (40, 36, 48)
            elif q <= 64:
                c = (196, 200, 214)
            elif q <= 361:
                k = (2 * x - 23) * (2 * y - 23)
                c = (246, 248, 255) if k > 90 else (176, 184, 206) if k > 0 else (208, 190, 224) if k > -90 else (222, 226, 238)
            else:
                continue
            out.put(x, y, c + (255,))
    return out


def fallback():
    d = _disc()
    return {"stone": _stone(), "bar": _bar(_plank()), "win9": _window(), "leaf": _leaf(),
            "face0": d, "face1": d, "face2": d, "face3": d}


# ---------------------------------------------------------------------------------------------- the cache
def save(pics, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    for n in PIECES:
        p = pics[n]
        with open(os.path.join(out_dir, n + ".png"), "wb") as f:
            f.write(GL.png(p.w, p.h, p.rgba()))
    with open(os.path.join(out_dir, "format.txt"), "w") as f:
        f.write("%d\n" % FORMAT)


def cached(out_dir):
    try:
        with open(os.path.join(out_dir, "format.txt")) as f:
            return int(f.read()) == FORMAT and all(os.path.isfile(os.path.join(out_dir, n + ".png")) for n in PIECES)
    except (OSError, ValueError):
        return False


def make(src, sha1, out_dir):
    """The pieces of a game into out_dir; False when this disc has none the launcher knows."""
    try:
        save(cut(src, sha1), out_dir)
        return True
    except (OSError, ValueError, KeyError, IndexError, struct.error):
        return False


def main(argv):
    if len(argv) != 3:
        print(__doc__)
        return 2
    if argv[1] == "-":
        save(fallback(), argv[2])
        return 0
    sha1 = GL.identify_data(argv[1])
    sha1 = sha1.get("game_sha1") if isinstance(sha1, dict) else sha1
    return 0 if make(GL.DirSource(argv[1]), sha1, argv[2]) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
