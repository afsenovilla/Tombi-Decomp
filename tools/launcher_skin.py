#!/usr/bin/env python3
"""The launcher's look: the wood, stone, windows, leaves and Tombi faces of the game's own Select menu.

Nothing of the game is shipped: the pieces are cut from the player's own disc (coordinates only here) into the launcher's
cache (library/<serial>/skin/), and until a disc is added the launcher shows its own pictures (launcher_art.py).
The Android launcher has the same code in Skin.java: keep the two in step (both print the same bytes: test_launcher_skin.py
holds the checksums of the drawn set).

  python3 tools/launcher_skin.py DATA_DIR OUT_DIR      cut the pieces of an extracted game
  python3 tools/launcher_skin.py - OUT_DIR             the drawn set

Pieces, RGBA at the console's own pixel size (scale them with nearest neighbour):
  stone 80x56 (tiles)   bar 512x24 (plank, tiles along x)   win9 24x24 (nine-slice, 8 px corners)
  leaf 56x40 (the button without its word)   face0..face2 24x24 (normal, angry, laughing)
"""
import base64, os, struct, sys, zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game_library as GL
import launcher_drawn

FORMAT = 2                     # bump when the pieces change: older caches are made again
PIECES = ("stone", "bar", "win9", "leaf", "face0", "face1", "face2")
SIZES = ((80, 56), (512, 24), (24, 24), (56, 40), (24, 24), (24, 24), (24, 24))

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
        """Pixel of a picture."""
        return self.px[y * self.w + x]

    def put(self, x, y, c):
        """Changes a pixel of a picture."""
        self.px[y * self.w + x] = c

    def rgba(self):
        """Picture as RGBA bytes."""
        return b"".join(bytes(c) for c in self.px)


class Rnd:
    """A small generator written out, so that Skin.java makes the same plank."""
    def __init__(self, seed):
        self.s = seed

    def n(self, k):
        """Next number of a simple random generator."""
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
    for i, u in enumerate((8, 56, 80)):          # (the icon at 32 is another one of the page, not a face)
        out["face%d" % i] = s(u, 8, 24, 24, 2)
    # what every version shows: an opaque stone, a light window, green leaves
    mid, leaf = out["win9"].get(12, 12), [c for c in out["leaf"].px if c[3]]
    if any(not c[3] for c in out["stone"].px) or min(mid[:3]) < 150 or not leaf or \
            sum(c[1] > c[0] for c in leaf) * 2 < len(leaf):
        raise ValueError("not the expected sub-screen page")
    return out


# ---------------------------------------------------------------------------------------------- drawn by us
def fallback():
    """the launcher's own pictures (launcher_art.py draws them)"""
    d = zlib.decompress(base64.b64decode(launcher_drawn.DATA))
    pal = [(0, 0, 0, 0)] + [tuple(d[1 + 3 * i:4 + 3 * i]) + (255,) for i in range(d[0])]
    out, at = {}, 1 + 3 * d[0]
    for n, (w, h) in zip(PIECES, SIZES):
        out[n] = Pic(w, h)
        out[n].px = [pal[i] for i in d[at:at + w * h]]
        at += w * h
    return out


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
    """Tells whether the pictures were already made with this format."""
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
    """Command line entry."""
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
