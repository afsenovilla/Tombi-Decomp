#!/usr/bin/env python3
"""Pictures and sounds of the unused content index (docs/unused/), decoded from YOUR OWN disc.

The repository ships no game graphics: docs/unused/ only knows where every picture is (file, VRAM position, size, colour
depth, CLUT).  This script reads the discs that are present, draws every sprite with its own CLUT and writes the PNG / GIF /
WAV files to docs/unused/img/ (git-ignored) plus img/manifest.js, which the pages load when it exists.

  python3 tools/unused_gfx.py                 everything the discs present allow
  python3 tools/unused_gfx.py ID [ID ...]     only these pictures (the manifest keeps the others)
  python3 tools/unused_gfx.py --list          ids, and the disc each one needs
  python3 tools/unused_gfx.py --meta          also rewrite docs/unused/tables/gfx.json (coordinates only, committed)

Discs: PAL in game/disc/fs (needed); the demos in game_<name>/fs as tools/disc_fetch.sh leaves them (optional)."""
import json
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.dirname(HERE)
OUT = os.path.join(ROOT, "docs", "unused", "img")
META = os.path.join(ROOT, "docs", "unused", "tables", "gfx.json")
HZ = {"pal": 50}        # AnimAdvance runs once per screen refresh (measured in five rooms, 2026-12-31): 1/50 s on PAL, 1/60 s on the Japanese demos
ZOOM = 3
ICON_SETS = ("event-icons", "event-icons-jpdemo", "items-unused", "item-iron-wheel")     # sheets whose cells are also saved one by one
BG = (54, 58, 74, 255)

import animobj as M     # noqa: E402
import area000 as A     # noqa: E402
import civ_anim         # noqa: E402
import unused_media     # noqa: E402
import vram             # noqa: E402
from PIL import Image, ImageDraw, ImageFont    # noqa: E402


class Pic:
    """One picture entry: frames (label, image, offset), animations, where the pixels are and which palettes they use."""

    def __init__(self):
        self.frames, self.anims, self.meta, self.pals = [], [], [], {}
        self.extra = []         # frames that only the animations show
        self.files = []         # disc files of a photograph (tools/unused_media.py), which has no parts or palettes

    def add(self, label, im, off=(0, 0)):
        """Adds a drawn frame."""
        self.frames.append((str(label), im, off))

    def pal(self, word, colours, src, sure):
        """Remembers a palette: CLUT word, 16-bit colours, where it comes from, and how certain it is."""
        self.pals.setdefault(word, (list(colours), src, sure))


# ------------------------------------------------------------------ helpers
def disc(name):
    """Root folder of a disc (the folder that holds AREAnn and SYSTEM), or None when it is not there."""
    p = {"pal": "game/disc/fs", "pp9": "game_prepre9/fs/TOMBA", "pp8": "game_prepre8/fs/TOMBA", "jpdemo": "game_jp_demo/fs", "jp": "game_jp/fs", "beta": "game_beta980203/fs",
         "hyper12": "game_hyper12/fs/TOMBA"}[name]
    p = os.path.join(ROOT, p)
    return p if os.path.isdir(p) else None


def load(fs, rel):
    """Reads a file of a disc, unpacked when it is a .GAM."""
    d = open(os.path.join(fs, rel), "rb").read()
    return A.gam_unpack(d) if d[:4] == b"GAM\0" else d


def rgba(w):
    """Turns a 15-bit colour into RGBA; 0 is transparent."""
    return ((w & 31) * 255 // 31, (w >> 5 & 31) * 255 // 31, (w >> 10 & 31) * 255 // 31, 255 if w else 0)


def source(v, x, y):
    """(file, x and y inside it) of the disc file that put VRAM word (x, y) there."""
    for name, rx, ry, w, h, _ in reversed(v.recs):
        if rx <= x < rx + w and ry <= y < ry + h:
            return name, x - rx, y - ry
    return None, 0, 0


def clut_xy(word):
    """VRAM position of a CLUT word."""
    return (word & 63) * 16, word >> 6 & 511


def note_part(pic, v, label, tpage, u, vv, w, h, clut, sure, q=None):
    """Records where a piece of a frame and its palette are (q = VRAM that holds the palette, when it is another one)."""
    q = q or v
    px, py = (tpage & 15) * 64, (tpage >> 4 & 1) * 256
    f, _, _ = source(v, px + u // 4, py + vv)
    cx, cy = clut_xy(clut)
    cf, rx, ry = source(q, cx, cy)
    csrc = "%s row %d column %d" % (cf, ry, rx // 16) if cf else "set at run time"
    pic.meta.append(dict(frame=label, file=f, page=[px, py], uv=[u, vv], size=[w, h], bpp=4, clut="0x%04X" % clut, clut_xy=[cx, cy],
                         clut_src=csrc))
    pic.pal(clut, q.palette(clut, 16)[2], csrc, sure)


def spr(table, ctx, base, frames, anims=(), clut=None, sure="table"):
    """Frames of an SPR table drawn from the VRAM of a load list, with the texture page offset the object's code sets.
    clut: one word for every part, or {word of the table: word to use}, which leaves out the other parts (shadows)."""
    def draw():
        """Draws the entry."""
        pic, v = Pic(), vram.ctx_get(*ctx)
        parts = vram.parse_spr(M.spr_table(*table))
        for f in frames:
            items = []
            for p in parts[f]:
                if not p[8] or not p[9]:
                    continue
                if isinstance(clut, dict):
                    if clut.get(p[2] & 0x7FFF) is None:
                        continue
                    p = (p[0], p[1], clut[p[2] & 0x7FFF]) + tuple(p[3:])
                elif clut is not None:
                    p = (p[0], p[1], clut) + tuple(p[3:])
                w, h, _, rows, blank, _ = vram.render_part(v, p, base)
                if blank:
                    continue
                items.append((p[12], p[13], w, h, rows))
                note_part(pic, v, "frame %d" % f, p[5] + base, min(p[0], p[3]), min(p[1], p[7]), w, h, p[2], sure)
            ox, oy, W, H, rows = vram.compose_rgba(items)
            pic.add(f, Image.frombytes("RGBA", (W, H), b"".join(rows)), (-ox, -oy))
        pic.anims = [script(*a) for a in anims]
        return pic
    draw.disc = "pal"
    return draw


def biggest(rows):
    """Keeps the largest connected drawing of a rectangle of colour indices and blanks the rest (corners of its neighbours)."""
    left, best = {(x, y) for y, r in enumerate(rows) for x, i in enumerate(r) if i}, set()
    while left:
        todo, blob = [left.pop()], set()
        while todo:
            x, y = todo.pop()
            blob.add((x, y))
            near = {(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1)} & left
            left -= near
            todo += near
        best = max(best, blob, key=len)
    return [[i if (x, y) in best else 0 for x, i in enumerate(r)] for y, r in enumerate(rows)]


def crop(ctx, boxes, sure="model", pal_ctx=None, alone=False):
    """Rectangles of VRAM (label, tpage, u, v, w, h, clut word) drawn with a CLUT, or with the CLUT of another load list (pal_ctx); alone: only the
    largest drawing of each one."""
    def draw():
        """Draws the entry."""
        pic, v = Pic(), vram.ctx_get(*ctx)
        for label, tp, u, vv, w, h, cl in boxes:
            rows = vram.unpack_idx(v.nib, 4096, ((tp >> 4) * 256) * 4096 + (tp & 15) * 256, u, vv, w, h, False, False)
            rows = biggest(rows) if alone else rows
            q = vram.ctx_get(*pal_ctx) if pal_ctx else v
            col = [rgba(c) for c in q.palette(cl, 16)[2]]
            im = Image.new("RGBA", (w, h))
            im.putdata([col[i] for r in rows for i in r])
            pic.add(label, im)
            note_part(pic, v, label, tp, u, vv, w, h, cl, sure, q)
        return pic
    draw.disc = "pal"
    return draw


def join(*parts):
    """Several drawing functions as one entry."""
    def draw():
        """Draws the entry."""
        pic = Pic()
        for p in parts:
            q = p()
            pic.frames += q.frames
            pic.anims += q.anims
            pic.meta += q.meta
            for k, x in q.pals.items():
                pic.pals.setdefault(k, x)
        return pic
    draw.disc = parts[0].disc
    return draw


# ------------------------------------------------------------------ icons
def item_icons(ids, name="pal"):
    """Inventory icons: PAL page SYSTEM/A00300.000 words 64..127, Japanese demo page SYSTEM/A00012.000 from x 512."""
    def draw():
        """Draws the entry."""
        import event_icons as E
        pic, D = Pic(), E.Disc(name)
        page = {n: (row, px) for n, row, px in E.item_page(name)}
        word = "item" if name == "pal" else "slot"
        for n in ids:
            row, px = page[n]
            im = Image.new("RGBA", (16, 16))
            im.putdata([c for r in px for c in r])
            pic.add("%s %d" % (word, n), im)
            cw = (480 + row) << 6 | 0x13
            src = "%s (48x31 block) row %d column 1" % ("SYSTEM/D0SPSUB.BIN +0x98B8" if name == "pal" else "SYSTEM/DSPCLUT.TIM", row)
            pic.meta.append(dict(frame="%s %d" % (word, n), file=os.path.relpath(D.page_file, D.fs), page=[192, 0], uv=[n % 15 * 16 + 8, n // 15 * 16 + 8],
                                 size=[16, 16], bpp=4, clut="0x%04X" % cw, clut_xy=[304, 480 + row], clut_src=src))
            pic.pal(cw, D.palette(cw), src, "table")
        return pic
    draw.disc = name
    return draw


def pipe_rows():
    """The Pipe's icon with each of the ten palette rows the item icons use: none of them gives the colours of the wheel in the game."""
    import event_icons as E
    pic, D = Pic(), E.Disc("pal")
    for row in range(10):
        cw = (480 + row) << 6 | 0x13
        cols = D.palette(cw)
        im = Image.new("RGBA", (16, 16))
        im.putdata([rgba(cols[D.page[D.org - 128 + (72 + y) * D.stride + (72 + x) // 2] >> 4 * (x & 1) & 15]) for y in range(16) for x in range(16)])
        pic.add("0x%04X" % cw, im)
        src = "SYSTEM/D0SPSUB.BIN +0x98B8 (48x31 block) row %d column 1" % row
        pic.meta.append(dict(frame="0x%04X" % cw, file="SYSTEM/A00300.000", page=[192, 0], uv=[72, 72], size=[16, 16], bpp=4, clut="0x%04X" % cw, clut_xy=[304, 480 + row], clut_src=src))
        pic.pal(cw, cols, src, "table" if row == D.item_cluts[64] else "tried")
    return pic


pipe_rows.disc = "pal"


def pipe_painted():
    """The Pipe's icon painted by us with the colours of the wheel that lies in the game world: no palette of the disc does it."""
    import event_icons as E
    pic, D = Pic(), E.Disc("pal")
    cols = D.palette(0x7853)
    wheel = spr(("AR08", 2, 0x33), ("AR08", 2), 15, [2])().pals[0x7893][0]
    ours = {13: wheel[11], 7: wheel[12], 12: wheel[10], 5: wheel[4]}      # wheel index of the icon -> colour of the object, light to dark
    im = Image.new("RGBA", (16, 16))
    for y in range(16):
        for x in range(16):
            i = D.page[D.org - 128 + (72 + y) * D.stride + (72 + x) // 2] >> 4 * (x & 1) & 15
            im.putpixel((x, y), rgba(ours[i] if 4 <= x <= 11 and 2 <= y <= 12 and i in ours else cols[i]))
    pic.add("painted", im)
    return pic


pipe_painted.disc = "pal"


# European event icons whose table entry points at the wrong palette: frame -> (right CLUT, how we know).  "match": the event list draws the very same
# picture for another event, with this palette.  The table still has the palette of the drawing that was in the cell before (the Japanese demo has some)
RIGHT_CLUT = {107: (0x7BD4, "match"), 115: (0x7BD4, "match"), 139: (0x7BD4, "match"), 140: (0x7BD4, "match"), 172: (0x7914, "match"), 173: (0x7914, "match"), 183: (0x7DD2, "match"),
              192: (0x7A93, "match"), 193: (0x7AD3, "match"), 194: (0x7B13, "match"), 197: (0x7B53, "match"), 199: (0x7D12, "match"), 203: (0x7D52, "match"), 205: (0x7D92, "match"),
              209: (0x7BD4, "match"), 210: (0x7B92, "guess"), 213: (0x78D4, "match"), 266: (0x7B92, "guess")}


def event_icons(name, frames, page_xy=(256, 0), fix=True):
    """Event list icons of a disc: {frame: label}.  fix: wrong palettes of the table corrected (RIGHT_CLUT)."""
    def draw():
        """Draws the entry."""
        import event_icons as E
        pic, D = Pic(), E.Disc(name)
        ev = D.events_of()
        for f, label in frames.items():
            force = next((E.CLUT_FORCE[e] for e in ev.get(f, ()) if e in E.CLUT_FORCE), None) if name == "pal" else None
            sure, given = "table", force or D.frame_image(f)[1]
            if name == "pal" and fix and f in RIGHT_CLUT:
                force, sure = RIGHT_CLUT[f]
            px, cw, (u, v) = D.frame_image(f, force)
            im = Image.new("RGBA", (len(px[0]), len(px)))
            im.putdata([c for r in px for c in r])
            pic.add(label, im)
            cx, cy = clut_xy(cw)
            src = "%s (block at (%d,480)) row %d column %d" % (D.clut_src, D.clut_x, cy - 480, (cx - D.clut_x) // 16)
            pic.meta.append(dict(frame="frame %d" % f, file=os.path.relpath(D.page_file, D.fs), page=list(page_xy), uv=[u, v],
                                 size=[len(px[0]), len(px)], bpp=4, clut="0x%04X" % cw, clut_xy=[cx, cy], clut_src=src, clut_how=sure))
            if cw != given:
                pic.meta[-1]["clut_table"] = "0x%04X" % given
            pic.pal(cw, D.palette(cw), src, "table" if fix else "wrong")
        return pic
    draw.disc = name
    return draw


# ------------------------------------------------------------------ pages of other builds
def flat(name, rel, stride, boxes, clut_rel, clut_w, clut_org, page_xy, sure, note=None):
    """Rectangles (label, x, y, w, h, clut word) of a raw 4 bpp page `rel` (stride = bytes per row, None = the file is 256 rows) of a demo disc; the CLUT file is
    clut_w words wide and sits at clut_org in VRAM."""
    def draw():
        """Draws the entry."""
        fs, pic = disc(name), Pic()
        d, c = load(fs, rel), load(fs, clut_rel)
        step = stride or len(d) // 256
        if clut_rel.endswith(".TIM") and c[:4] == b"\x10\0\0\0":
            c = c[20:]
        for label, x0, y0, w, h, cl in boxes:
            cx, cy = clut_xy(cl)
            col = cy - clut_org[1], (cx - clut_org[0]) // 16
            ws = struct.unpack_from("<16H", c, (col[0] * clut_w + col[1] * 16) * 2)
            P = [rgba(k) for k in ws]
            im = Image.new("RGBA", (w, h))
            im.putdata([P[d[y * step + x // 2] >> 4 * (x & 1) & 15] for y in range(y0, y0 + h) for x in range(x0, x0 + w)])
            pic.add(label, im)
            src = "%s row %d column %d" % (clut_rel, col[0], col[1])
            pic.meta.append(dict(frame=str(label), file=rel, page=list(page_xy), uv=[x0, y0], size=[w, h], bpp=4, clut="0x%04X" % cl,
                                 clut_xy=[cx, cy], clut_src=src))
            pic.pal(cl, ws, src, sure)
        return pic
    draw.disc = name
    return draw


def painted(name, rel, size, regions, marks=None):
    """One sheet drawn as it is on the disc, each region with the palette of what it shows.  regions: (x, y, w, h, what, CLUT word, CLUT file), later ones on top;
    the CLUT file is 256 words wide and sits at (128, 480).  marks: place of one of the crossed 8x8 boxes that fill the artists' empty cells, left out."""
    def draw():
        """Draws the entry."""
        fs, pic, (W, H) = disc(name), Pic(), size
        d = load(fs, rel)
        step = len(d) // 256
        px = [[d[y * step + x // 2] >> 4 * (x & 1) & 15 for x in range(W)] for y in range(H)]
        if marks:
            mark = [px[marks[1] + y][marks[0]:marks[0] + 8] for y in range(8)]
            for y0 in range(0, H - 7, 8):
                for x0 in range(0, W, 8):
                    if [px[y0 + y][x0:x0 + 8] for y in range(8)] == mark:
                        for y in range(8):
                            px[y0 + y][x0:x0 + 8] = [0] * 8
        out = Image.new("RGBA", size)
        for x0, y0, w, h, what, cl, f in regions:
            cx, cy = clut_xy(cl)
            ws = struct.unpack_from("<16H", load(fs, f), ((cy - 480) * 256 + cx - 128) * 2)
            P, im = [rgba(k) for k in ws], Image.new("RGBA", (w, h))
            im.putdata([P[px[y][x]] for y in range(y0, y0 + h) for x in range(x0, x0 + w)])
            out.paste(im, (x0, y0))
            src = "%s row %d column %d" % (f, cy - 480, (cx - 128) // 16)
            pic.meta.append(dict(frame=what, file=rel, page=None, uv=[x0, y0], size=[w, h], bpp=4, clut="0x%04X" % cl, clut_xy=[cx, cy], clut_src=src))
            pic.pal(cl, ws, src, "guess" if cl == ELDER else "match")
        pic.add("", out)
        return pic
    draw.disc = name
    return draw


def wpp_frames(name, wpp_rel, wpp_off, spr_rel, spr_off, clut_rel, frames, anims=(), rows=None):
    """Tomba's own frames: a WPP table (compressed 4 bpp pictures) with an SPR table that cuts each picture into parts, says where each part goes and
    which CLUT row colours it.  rows: {frame: {part: row}} where the disc names a wrong row."""
    def draw():
        """Draws the entry."""
        import wpp
        fs, pic = disc(name), Pic()
        d = load(fs, wpp_rel)[wpp_off:]
        n = struct.unpack_from("<I", d)[0]
        offs = struct.unpack_from("<%dI" % (n + 1), d, 4)
        parts = vram.parse_spr(load(fs, spr_rel)[spr_off:])
        clut = load(fs, clut_rel)

        def frame(i):
            """Frame i put together from its parts: (picture, offset, size of the stored picture, CLUT rows)."""
            px, w, h = vram.wpp_plane(wpp.wpp_decode(d[offs[i]:offs[i + 1]]))
            ps = [p for p in parts[i] if p[8] and p[9]]
            x0, y0 = min(p[12] for p in ps), min(p[13] for p in ps)
            im, used = Image.new("RGBA", (max(p[12] + p[8] for p in ps) - x0, max(p[13] + p[9] for p in ps) - y0)), set()
            for k, p in enumerate(ps):
                r = ((p[2] >> 6) & 0x1FF) - 480
                r = (rows or {}).get(i, {}).get(k, r if 0 <= r < 32 else 0)
                used.add(r)
                pal = [rgba(c) for c in struct.unpack_from("<16H", clut, r * 512)]
                u, v = min(p[0], p[3], p[6], p[10]), min(p[1], p[4], p[7], p[11])
                part = Image.new("RGBA", (p[8], p[9]))
                part.putdata([pal[px[y][x]] if y < h and x < w and px[y][x] else (0, 0, 0, 0) for y in range(v, v + p[9]) for x in range(u, u + p[8])])
                im.alpha_composite(part, (p[12] - x0, p[13] - y0))
            return im, (x0, y0), (w, h), sorted(used)
        for i in frames or sorted({f for a in anims for f, _ in script(*a)[2]}):
            im, off, (w, h), rr = frame(i)
            pic.add(i, im, off)
            words = [(480 + r) << 6 | 8 for r in rr]
            pic.meta.append(dict(frame="frame %d" % i, file="%s%s, WPP entry %d" % (wpp_rel, " +0x%X" % wpp_off if wpp_off else "", i),
                                 page=None, uv=[0, 0], size=[w, h], bpp=4, clut=" / ".join("0x%04X" % x for x in words), clut_xy=[128, 480 + rr[0]],
                                 clut_src="%s rows %s column 0" % (clut_rel, " and ".join(map(str, rr)))))
            for r, x in zip(rr, words):
                pic.pal(x, struct.unpack_from("<16H", clut, r * 512), "%s row %d column 0" % (clut_rel, r), "table")
        pic.anims = [script(*a) for a in anims]
        return pic
    draw.disc = name
    return draw


def early_title():
    """The PrePre 8 title landscape: 8 bpp page SYS005 with the 256 colours of SYS006."""
    fs, pic = disc("pp8"), Pic()
    d, c = load(fs, "SYSTEM/SYS005.GAM"), load(fs, "SYSTEM/SYS006.000")
    P = [rgba(w)[:3] + (255,) for w in struct.unpack_from("<256H", c)]
    s = len(d) // 256
    im = Image.new("RGBA", (320, 240))
    im.putdata([P[d[y * s + x]] for y in range(240) for x in range(320)])
    pic.add("title landscape", im)
    pic.meta.append(dict(frame="landscape", file="SYSTEM/SYS005.GAM", page=[0, 0], uv=[0, 0], size=[320, 240], bpp=8, clut="256 colours",
                         clut_xy=None, clut_src="SYSTEM/SYS006.000"))
    return pic


early_title.disc = "pp8"


def disclaimer():
    """The start-up notice of the Japanese demo: page A00007 (64 words wide) with the palette A00006."""
    fs, pic = disc("jpdemo"), Pic()
    d, c = load(fs, "SYSTEM/A00007.000"), load(fs, "SYSTEM/A00006.000")
    ws = struct.unpack_from("<16H", c)
    P = [rgba(w)[:3] + (255,) for w in ws]
    im = Image.new("RGBA", (256, len(d) // 128))
    im.putdata([P[b >> k & 15] for b in d[:128 * im.height] for k in (0, 4)])
    half = im.height // 2           # the page holds the left half of the notice above the right half
    whole = Image.new("RGBA", (512, half))
    whole.paste(im.crop((0, 0, 256, half)), (0, 0))
    whole.paste(im.crop((0, half, 256, 2 * half)), (256, 0))
    pic.add("notice", whole)
    pic.meta.append(dict(frame="two halves", file="SYSTEM/A00007.000", page=[0, 256], uv=[0, 0], size=list(im.size), bpp=4, clut="first 16 colours",
                         clut_xy=None, clut_src="SYSTEM/A00006.000"))
    return pic


disclaimer.disc = "jpdemo"


MENU_PAGE = 1       # texture page of the menu lists: (64, 0)
KNOWN_RESIDENTS = ((16, 2), (17, 0))      # palette proven (tools/civ_sheets.py PERS_SPRITES); the others are chosen by likeness


def resident(area, sub, seq, first, anims, order=None):
    """A top-down resident of the cut Civilization towns.  The table that cuts the frames is lost: seq says which figure of the page (tools/civ_anim.py,
    negative = mirrored) each frame from `first` on is; order = the figures to number, when seq does not use the page's own numbers."""
    def draw():
        """Draws the entry."""
        import civ_sheets as C
        from civ_anim import anchor
        from PIL import ImageOps
        pic, (pg, ci, (cf, strip), _) = Pic(), C.PERS_SPRITES[(area, sub)][:4]
        p = C.page(pg)
        cs = C.comps(p)
        if order == "rows":
            cs = [None] + sorted(cs, key=lambda c: (c[1] // 40, c[0]))
        elif order:
            cs = [None] + sorted((cs[i] for i in order), key=lambda c: (c[1] // 40, c[0]))
        r, k = strip // 16, strip % 16
        word, src = (480 + r) << 6 | (8 + k), "%s row %d column %d" % (cf + ".GAM", r, k)
        ws = struct.unpack_from("<16H", A.read_resource(cf), strip * 32)
        P = [rgba(w) for w in ws]
        for n, fig in enumerate(seq):
            flip, bb = isinstance(fig, str) or fig < 0, cs[abs(int(fig))]
            w, h, ax = bb[2] - bb[0] + 1, bb[3] - bb[1] + 1, anchor(p, bb)
            im = Image.new("RGBA", (w, h))
            im.putdata([P[p[y][x]] for y in range(bb[1], bb[3] + 1) for x in range(bb[0], bb[2] + 1)])
            if (pg, abs(int(fig))) == ("A07600", 2) and not flip and sub == 2:
                # the strong man's back is stored in two parts, split at v 208: the head is 8 pixels to the left of where it joins the body
                # (the ears' rows run on exactly); page marks and the boy's head touch it
                head, body = im.crop((5, 10, 31, 22)), im.crop((0, 22, 50, h))
                im = Image.new("RGBA", (50, h - 10))
                im.paste(head, (13, 0))
                im.paste(body, (0, 12))
                bb = [bb[0], bb[1] + 10, bb[0] + 49, bb[3]]
                w, h, ax = 50, h - 10, 25
            if flip:
                im, ax = ImageOps.mirror(im), w - 1 - ax
            pic.add(first + n, im, (-ax, -h))
            pic.meta.append(dict(frame="%d%s" % (first + n, " (mirrored)" if flip else ""), file="SYSTEM/%s.000" % pg, page=None, uv=[bb[0], bb[1]],
                                 size=[w, h], bpp=4, clut="0x%04X" % word, clut_xy=clut_xy(word), clut_src=src))
        pic.pal(word, ws, src, "match" if (area, sub) in KNOWN_RESIDENTS else "guess")
        pic.anims = [script("i0nfo2", *a) for a in anims]
        return pic
    draw.disc = "pal"
    return draw


def bird():
    """The flying enemy of PrePre 8: the 18-frame sprite table at +0x74F0 of AREA00/DATA000.GAM, its texture TIM000 and its seven scripts (table 0x80013DE4).
    Thrown, the game holds frame 14 and turns the whole drawing by 20/256 of a turn on every tick (measured in the emulator); the GIF shows every second tick."""
    fs, pic = disc("pp8"), Pic()
    bank, page, clut = load(fs, "AREA00/DATA000.GAM")[0x74F0:], load(fs, "AREA00/TIM000.GAM"), load(fs, "AREA00/CLUT00.GAM")
    ws = struct.unpack_from("<16H", clut, (16 * 640 + 96) * 2)
    P = [rgba(w) for w in ws]
    for f in range(18):
        n, off = struct.unpack_from("<HH", bank, 4 * f)
        ps = []
        for k in range(n):
            u, v = struct.unpack_from("<BB", bank, off + 16 * k)
            w, h = bank[off + 16 * k + 10], bank[off + 16 * k + 11]
            ps.append((u, v, w, h) + struct.unpack_from("<bb", bank, off + 16 * k + 14))
            pic.meta.append(dict(frame="frame %d" % f, file="AREA00/TIM000.GAM", page=None, uv=[1792 + u, v], size=[w, h], bpp=4, clut="0x7C1E",
                                 clut_xy=[480, 496], clut_src="AREA00/CLUT00.GAM row 16 column 6"))
        x0, y0 = min(q[4] for q in ps), min(q[5] for q in ps)
        out = Image.new("RGBA", (max(q[4] + q[2] for q in ps) - x0, max(q[5] + q[3] for q in ps) - y0))
        for u, v, w, h, x, y in reversed(ps):
            im = Image.new("RGBA", (w, h))
            im.putdata([P[page[yy * 1024 + (1792 + xx) // 2] >> 4 * (xx & 1) & 15] for yy in range(v, v + h) for xx in range(u, u + w)])
            out.alpha_composite(im, (x - x0, y - y0))
        pic.add(f, out, (x0, y0))
    pic.pal(0x7C1E, ws, "AREA00/CLUT00.GAM row 16 column 6", "table")
    pic.anims = [script("pp8", *a) for a in ((0x80013E14, "flying"), (0x80013E58, "hit"))]
    im, off = next((i, o) for la, i, o in pic.frames if la == "14")
    R0, spin = 48, []
    for k in range(32):
        c = Image.new("RGBA", (2 * R0, 2 * R0))
        c.alpha_composite(im, (R0 + off[0], R0 + off[1]))
        c = c.rotate(-360 * 40 * k / 256, Image.NEAREST)
        pic.extra.append(("14 turned %d/256" % (40 * k % 256), c, (-R0, -R0)))
        spin.append(("14 turned %d/256" % (40 * k % 256), 2))
    pic.anims.append(("0x80013E7C", "thrown by Tomba: the game keeps the first drawing and turns it", spin, True))
    return pic


bird.disc = "pp8"


def red_bird():
    """The red Kokka bird of the village: the 12 drawings of its 83-frame WPP table that the game never shows.  Its CLUT is set by updateRedBird."""
    import wpp
    fs, pic = disc("pal"), Pic()
    d = load(fs, "AREA00/A004.000")[0x2E008:]
    offs = struct.unpack_from("<84I", d, 4)
    ws = struct.unpack_from("<16H", load(fs, "AREA00/CLUT01.GAM"), 16 * 512 + 192)
    pal = [rgba(w) for w in ws]
    parts = vram.parse_spr(M.spr_table("AR00", 0, red_bird.kind))
    for f in R(30, 33) + R(74, 81):
        px, w, h = vram.wpp_plane(wpp.wpp_decode(d[offs[f]:offs[f + 1]]))
        im = Image.new("RGBA", (w, h))
        im.putdata([pal[px[y][x]] if px[y][x] else (0, 0, 0, 0) for y in range(h) for x in range(w)])
        q = [p for p in parts[f] if p[8] and p[9]][0]
        pic.add(f, im, (q[12], q[13]))
        pic.meta.append(dict(frame="frame %d" % f, file="AREA00/A004.000 +0x2E008, WPP entry %d" % f, page=None, uv=[0, 0], size=[w, h], bpp=4, clut="0x7C0E",
                             clut_xy=[224, 496], clut_src="AREA00/CLUT01.GAM row 16 column 6"))
    pic.pal(0x7C0E, ws, "AREA00/CLUT01.GAM row 16 column 6", "code")
    pic.anims = [script(0, 0x8013AEFC, "shakes its wings on its perch"), script(0, [(f, 7) for f in R(74, 81)], "one more way of flying, with its legs hanging")]
    return pic


red_bird.disc, red_bird.kind = "pal", 0x35
PP8_MOVES = [
    ("pp8", 0x800110AC, "lifts something heavy, part 1: picks it up"),
    ("pp8", 0x800110C4, "lifts something heavy, part 2: walks with it in his arms"),
    ("pp8", 0x80011720, "squats with his hands on the ground, then springs up"),
    ("pp8", 0x800110F4, "on an edge, about to fall, swinging his arms"),
    ("pp8", 0x800111A4, "hangs from a ledge by both hands, seen from behind"),
    ("pp8", 0x80011634, "walks with his arms out, keeping his balance"),
    ("pp8", 0x80011674, "loses his balance, on one foot"),
    ("pp8", 0x8001154C, "vomits (the Kokka chicks?)"),
    ("pp8", 0x8001138C, "swings a weapon in the air: forwards"),
    ("pp8", 0x800113AC, "swings a weapon in the air: diagonally up"),
    ("pp8", 0x800113CC, "swings a weapon in the air: straight up"),
    ("pp8", 0x800115C8, "straight punch from a wide stance"),
    ("pp8", 0x8001160C, "falls on his back and rolls over"),
    ("pp8", 0x8001152C, "lying face down on his arms")]


def early_tomba():
    """Tomba's first drawings in PrePre 8 (AREA00/PLAYER.WPP, part table at +0x1440 of DATA000.GAM, palette in the program): the moves that the later demos also leave unused."""
    import wpp
    fs, pic = disc("pp8"), Pic()
    d, bank = load(fs, "AREA00/PLAYER.WPP"), load(fs, "AREA00/DATA000.GAM")[0x1440:]
    offs = struct.unpack_from("<%dI" % (struct.unpack_from("<I", d)[0] + 1), d, 4)
    ws = struct.unpack_from("<16H", open(os.path.join(fs, "TOMBA.EXE"), "rb").read(), 0x989A8)
    P = [rgba(w) for w in ws]
    pic.anims = [script(*a) for a in PP8_MOVES]
    for i in sorted({f for a in pic.anims for f, _ in a[2]}):
        px, w, h = vram.wpp_plane(wpp.wpp_decode(d[offs[i]:offs[i + 1]]))
        o = struct.unpack_from("<HH", bank, 4 * i)[1]
        im = Image.new("RGBA", (w, h))
        im.putdata([P[px[y][x]] if px[y][x] else (0, 0, 0, 0) for y in range(h) for x in range(w)])
        pic.add(i, im, struct.unpack_from("<bb", bank, o + 14))
        pic.meta.append(dict(frame="frame %d" % i, file="AREA00/PLAYER.WPP, entry %d" % i, page=None, uv=[0, 0], size=[w, h], bpp=4, clut="0x7800",
                             clut_xy=[0, 480], clut_src="TOMBA.EXE +0x989A8"))
    pic.pal(0x7800, ws, "TOMBA.EXE +0x989A8", "table")
    return pic


early_tomba.disc = "pp8"


def glide():
    """The rebuilt top-down Charity Wings glide (tools/wings_glide.py)."""
    import wings_glide as W
    from PIL import ImageOps
    fs, pic = disc("jpdemo"), Pic()
    t, fe = W.topdown_frames(fs), W.feather_frames(fs)
    cyc = [fe[159], fe[160], fe[161], ImageOps.mirror(fe[160]), ImageOps.mirror(fe[159]), ImageOps.mirror(fe[160]), fe[161], fe[160]]
    own = [f for f, t in script("jpdemo", 0x800119FC, "")[2] for _ in range(t)]      # Tomba's frame on every tick of his script (36 ticks)
    steps = 2 * len(own)                    # of 2 ticks: four turns of his script, nine of the feather
    for s in range(steps):
        f = own[2 * s % len(own)]
        ft, cv = cyc[s % 8], Image.new("RGBA", (72, 84))
        x, y = 16, 30 + round(W.FLOAT_PX * math.sin(4 * math.pi * s / steps))
        (hx, hy), (qx, qy) = W.hand_top(t[f]), W.quill(ft)
        cv.alpha_composite(ft, (x + hx - qx, y + hy - 1 - qy))
        cv.alpha_composite(t[f], (x, y))
        pic.add(s, cv)
    pic.anims = [("0x800119FC", "Tomba as in his script; the feather's turn is ours", [(s, 2) for s in range(steps)], True)]
    pic.frames_hidden = True
    return pic


glide.disc = "jpdemo"


def berries():
    """The berry pick-up (SPR 0x34 frame 0) in the four palettes initItemObject can choose: CLUT (352, 501 + b0c)."""
    pic = Pic()
    for k, name in enumerate(("b0c 0", "b0c 1", "b0c 2 silver", "b0c 3 gold")):
        q = spr(("AR01", 0, 0x34), ("AR01", 1), 0x15, [0], clut=(501 + k) << 6 | 22, sure="code")()
        pic.add(name, q.frames[0][1])
        pic.meta += [dict(m, frame=name) for m in q.meta]
        pic.pals.update(q.pals)
    return pic


berries.disc = "pal"


def menu(frames, clut, paper=None, colours=None):
    """Pieces of the pause menu: its own sprite table (kind 0x39) over the page of the item and event lists, which no area loads.  paper: a plain
    background for the dark letters.  colours: the disc whose SYSTEM/DSPCLUT.TIM gives the palette, when the European one no longer has it."""
    def draw():
        """Draws the entry."""
        pic, v = Pic(), vram.resident(vram.Vram())
        v.ld = "AR00"
        vram.place(v, vram.first_area_clut("AR00"))
        for r in (A.load_lists()["SYS"][4], A.load_lists()["SYS"][3]):       # the first one only for the menu's palettes
            vram.load_list(v, r)
        table = next(vram.parse_spr(d) for r, d in A.list_blocks("AR00", 0) if r["kind"] == 0x39 and d)
        x, y = clut_xy(clut)
        ws = v.words(x, y, 16)
        if colours:
            d = open(os.path.join(disc(colours), "SYSTEM/DSPCLUT.TIM"), "rb").read()
            ws = struct.unpack_from("<16H", d, ((y - 480) * 48 + x - 288) * 2)
        P = [rgba(w) for w in ws]
        for f, label in frames:
            ps = [p for p in table[f] if p[8]]
            x0, y0 = min(p[12] for p in ps), min(p[13] for p in ps)
            out = Image.new("RGBA", (max(p[12] + p[8] for p in ps) - x0, max(p[13] + p[9] for p in ps) - y0))
            for p in reversed(ps):
                u, t = min(p[0], p[3]), min(p[1], p[7])
                im = Image.new("RGBA", (p[8], p[9]))
                im.putdata([P[v.nib[(256 * (MENU_PAGE >> 4) + t + b) * 4096 + 256 * (MENU_PAGE & 15) + u + a]] for b in range(p[9]) for a in range(p[8])])
                out.alpha_composite(im, (p[12] - x0, p[13] - y0))
                pic.meta.append(dict(frame=label, file="SYSTEM/A10301.000", page=[64, 0], uv=[u, t], size=[p[8], p[9]], bpp=4, clut="0x%04X" % clut,
                                     clut_xy=[x, y], clut_src="the menu's code"))
            if paper:
                back = Image.new("RGBA", (out.width + 6, out.height + 4), paper)
                back.alpha_composite(out, (3, 2))
                out = back
            pic.add(label, out)
        pic.pal(clut, ws, "SYSTEM/DSPCLUT.TIM of the Japanese disc" if colours else "CLUT (%d, %d)" % (x, y), "code")
        return pic
    draw.disc = "pal"
    return draw


def early_table(table, page, cells, anims=()):
    """Frames of a sprite table of PrePre 8 (at `table` of AREA00/DATA000.GAM) cut from `page` = (file, first texel); cells = [(frame, label)]."""
    def draw():
        """Draws the entry."""
        fs, pic, (rel, org) = disc("pp8"), Pic(), page
        bank, tex, clut = load(fs, "AREA00/DATA000.GAM")[table:], load(fs, rel), load(fs, "AREA00/CLUT00.GAM")
        row = len(tex) // 256
        for f, label in cells:
            ps = [p for p in vram.parse_spr(bank)[f] if p[8]]
            x0, y0 = min(p[12] for p in ps), min(p[13] for p in ps)
            out = Image.new("RGBA", (max(p[12] + p[8] for p in ps) - x0, max(p[13] + p[9] for p in ps) - y0))
            for p in reversed(ps):
                word, (u, v) = p[2] & 0x7FFF, (min(p[0], p[3]), min(p[1], p[7]))
                cx, cy = clut_xy(word)
                ws = struct.unpack_from("<16H", clut, ((cy - 480) * 640 + cx - 384) * 2)
                P = [rgba(w) for w in ws]
                im = Image.new("RGBA", (p[8], p[9]))
                im.putdata([P[tex[b * row + (org + a) // 2] >> 4 * (a & 1) & 15] for b in range(v, v + p[9]) for a in range(u, u + p[8])])
                out.alpha_composite(im, (p[12] - x0, p[13] - y0))
                src = "AREA00/CLUT00.GAM row %d column %d" % (cy - 480, (cx - 384) // 16)
                pic.meta.append(dict(frame=label, file=rel, page=None, uv=[org + u, v], size=[p[8], p[9]], bpp=4, clut="0x%04X" % word, clut_xy=[cx, cy], clut_src=src))
                pic.pal(word, ws, src, "table")
            pic.add(label, out, (x0, y0))
        pic.anims = [(a, note, [(dict(cells)[f], t) for f, t in seq], loop) for a, note, seq, loop in anims]
        return pic
    draw.disc = "pp8"
    return draw


def R(a, b):
    """The numbers a..b, both included."""
    return list(range(a, b + 1))


PROGRAMS = {"pp9": ("pp9", "TOMBA.EXE", None), "pp8": ("pp8", "TOMBA.EXE", None), "jpdemo": ("jpdemo", "SLPM_801.65", None), "main0": ("pal", "EXE/MAIN0.EXE", None),
            "i0nfo2": ("pal", "SYSTEM/I0NFO2.BIN", 0x800E8028), "i0nfo3": ("pal", "SYSTEM/I0NFO3.BIN", 0x800E8028)}     # disc, file, load address (None: in the PS-X EXE header)


def script(src, addr, note):
    """The animation script at `addr`, read from an area's overlay (its number) or from one of PROGRAMS: (address, note, [(frame, ticks)], loops).
    A list instead of an address is an order of our own."""
    if isinstance(addr, list):
        return "ours", note + " (order and timing are ours)", addr, True
    if src in PROGRAMS:
        name, rel, base = PROGRAMS[src]
        d = open(os.path.join(disc(name), rel), "rb").read()
        if base is None:
            base, d = struct.unpack_from("<I", d, 0x18)[0], d[0x800:]
        ov = M.Overlay.__new__(M.Overlay)
        ov.d, ov.u16, ov.u32 = d, lambda a: struct.unpack_from("<H", d, a - base)[0], lambda a: struct.unpack_from("<I", d, a - base)[0]
        ov.inside = lambda a, n=1: base <= a and a + n - base <= len(d)
    else:
        ov = M.overlay(src)
    s = M.script_at(ov, addr)
    if s is None:       # the last step jumps to an address that is not a script (JP demo 0x80011A20): the steps up to it
        fr, a = [], addr
        while True:
            fr.append((ov.u16(a), ov.u16(a + 6) & 0x3FFF))
            if ov.u16(a + 6) & 0xC000:
                return "0x%08X" % addr, note, fr, False
            a += 8
    return "0x%08X" % addr, note, [(e["frame"], e["dur"]) for e in s["entries"]], s["end"] == "loop"


J, K = "AR10", (lambda i: ("AR10", i))
PP9 = ("pp9", "AREA01/A007.000", 0, "AREA01/A008.GAM", 0x14A0, "AREA01/CLUT01.GAM")
ORPHANS = [
    ("pp9", 0x80011A50, "lifts something heavy, part 1: picks it up"),
    ("pp9", 0x80011ECC, "lifts something heavy, part 2: walks with it in his arms"),
    ("pp9", 0x80011B80, "squats with both hands on the ground (to lift something?)"),
    ("pp9", 0x80011EFC, "on an edge, about to fall, swinging his arms to keep his balance"),
    ("pp9", 0x80011FAC, "hangs from a ledge by both hands, seen from behind"),
    ("pp9", 0x80012428, "walks with his arms out, keeping his balance"),
    ("pp9", 0x80012468, "loses his balance, on one foot"),
    ("pp9", 0x800124A8, "hangs from the ceiling or a rope by one hand"),
    ("pp9", 0x800124C8, "moves along the ceiling hand over hand"),
    ("pp9", 0x80012550, "back to us, pressed against a wall, edging along"),
    ("pp9", 0x80012328, "vomits (the Kokka chicks?)"),
    ("pp9", 0x80012178, "swings a weapon in the air: forwards"),
    ("pp9", 0x80012198, "swings a weapon in the air: diagonally up"),
    ("pp9", 0x800121B8, "swings a weapon in the air: straight up"),
    ("pp9", 0x800123B8, "straight punch from a wide stance"),
    ("pp9", 0x80012400, "falls on his back and rolls over"),
    ("pp9", 0x80012308, "lying face down on his arms"),
    ("pp9", 0x800125E8, "slow walk, leaning forward")]
FOREST, ELDER, SMALL, AXE, MOUSE = 0x7C53, 0x7813, 0x7CD3, 0x7D12, 0x7A49       # palettes of the dwarfs, their axes and the small white figures
EV = "table"


def dwarf_walks():
    """The walks of the two dwarfs of PrePre 9's sheet, cut out of its 32-pixel cells.  The demo has no table for them: order and timing are ours."""
    fs, pic = disc("pp9"), Pic()
    d, clut = load(fs, "AREA02/B000.GAM"), load(fs, "AREA01/CLUT01.GAM")
    for who, x0, rows, word in (("big", 0, ((0, 37), (39, 39)), FOREST), ("small", 256, ((0, 30), (32, 30)), SMALL)):
        row = (word >> 6 & 511) - 480
        ws = struct.unpack_from("<16H", clut, (row * 256 + 176) * 2)
        P = [rgba(w) for w in ws]
        pic.pal(word, ws, "AREA01/CLUT01.GAM row %d column 11" % row, "match")
        for way, cells in (("away", (3, 4, 5, 6)), ("side", (7, 8, 9, 10)), ("front", (11, 12, 13, 14))):
            for n, c in enumerate(cells):
                (y, h), x = rows[c // 8], x0 + 32 * (c % 8)
                im = Image.new("RGBA", (32, h))
                im.putdata([P[d[yy * 256 + xx // 2] >> 4 * (xx & 1) & 15] for yy in range(y, y + h) for xx in range(x, x + 32)])
                bb = im.getbbox()
                pic.add("%s %s %d" % (who, way, n + 1), im.crop((0, bb[1], 32, bb[3])), (0, bb[1] - bb[3]))
                pic.meta.append(dict(frame="%s %s %d" % (who, way, n + 1), file="AREA02/B000.GAM", page=[0, 0], uv=[x, y + bb[1]], size=[32, bb[3] - bb[1]], bpp=4,
                                     clut="0x%04X" % word, clut_xy=list(clut_xy(word)), clut_src="AREA01/CLUT01.GAM row %d column 11" % row))
            pic.anims.append(script(None, [("%s %s %d" % (who, way, n), 8) for n in (1, 2, 3, 4)],
                                    who + " dwarf " + {"away": "walks away", "side": "walks sideways", "front": "walks towards us"}[way]))
    return pic


dwarf_walks.disc = "pp9"


def WALK_TALK(*a):
    """The six moving scripts every resident has."""
    return list(zip(a, ("walks away", "walks sideways", "walks towards us", "talks, from behind", "talks, sideways", "talks, facing us")))



def boxes(name, page, clut, rects):
    """Boxes for crop(): several pieces of one kind on one texture page with one CLUT, numbered from 1."""
    return [("%s %d" % (name, k + 1), page) + tuple(r) + (clut,) for k, r in enumerate(rects)]


# id -> drawing function.  Animations: (address, what it shows, [(frame, ticks)], loops)
PICS = {
    "funga-chief": spr((J, 3, 0x32), K(3), 3, R(0, 13), [
        (10, 0x801323AC, "standing"),
        (10, 0x801323B4, "walk"),
        (10, 0x801323F4, "talk, standing"),
        (10, 0x80132404, "sitting"),
        (10, 0x8013240C, "talk, sitting"),
        (10, 0x8013241C, "gets up")]),
    "whelk": spr((J, 4, 0x35), K(4), 5, R(0, 12), [
        (10, 0x80132A5C, "crawl"),
        (10, 0x80132A88, "second loop"),
        (10, 0x80132AB4, "third loop")]),
    "puffer-fish": spr((J, 4, 0x35), K(4), 5, R(34, 43) + [48], [
        (10, 0x80132BE0, "swim"),
        (10, 0x80132C0C, "turn"),
        (10, 0x80132C34, "defeated")]),
    "small-fish": spr((J, 0, 0x33), K(4), 8, R(78, 89), [
        (10, 0x80131FCC, "orange"), (10, 0x80131FEC, "green"),
        (10, 0x8013200C, "blue"), (10, 0x8013202C, "pink")]),
    "electric-eel": spr((J, 0, 0x33), K(1), 12, R(33, 35), [(10, 0x80131F1C, "swim, last frame held")]),
    "jungle-decor": spr((J, 0, 0x33), K(1), 12, R(5, 9), [(10, [(5, 10), (6, 10)], "swaying plant"), (10, [(7, 4), (8, 4), (9, 4)], "falling water")]),
    "green-guide": spr(("AR04", 0, 0x33), ("AR04", 1, 28), 6, R(141, 149) + [152, 153], [
        (4, 0x8013536C, "walk"),
        (4, 0x8013539C, "talk"),
        (4, 0x801353D4, "jump / carried"),
        (4, 0x801353DC, "slow walk")]),
    "jellyfish": spr(("AR09", 1, 0x3A), ("AR09", 1), 4, R(42, 50), [
        (9, 0x8012F144, "squash"), (9, 0x8012F164, "spring up"),
        (9, 0x8012F17C, "stand on the tentacles")], clut=30930, sure="code"),
    "octopus": spr(("AR09", 1, 0x3A), ("AR09", 1), 4, R(42, 50), [
        (11, 0x8011C6E4, "squash"), (11, 0x8011C704, "spring up"), (11, 0x8011C71C, "stand on the tentacles")], clut=31058, sure="code"),
    "wind-villagers": spr(("AR03", 1, 0x32), ("AR03", 1), 1, R(24, 27) + R(29, 35) + R(38, 44) + [46, 47],
                          [(3, 0x8013A074, "brown hat"), (3, 0x8013A0A4, "brown hat"), (3, 0x8013A0E4, "sombrero"), (3, 0x8013A114, "sombrero"),
                           (3, 0x8013A194, "old dwarf"), (3, 0x8013A1A4, "old dwarf"), (3, 0x8013A1B4, "old dwarf")]),
    "mansion-sombrero": spr(("AR04", 5, 0x32), ("AR04", 5), 1, R(185, 192) + [195, 196],
                             [(4, 0x801354EC, "gesture 1"), (4, 0x8013551C, "gesture 2"), (4, 0x8013554C, "gesture 3")]),
    "hop-plant-tuft": spr(("AR03", 0, 0x33), ("AR03", 1), 8, R(12, 15), [(3, 0x80139130, "swaying")]),
    "stone-slab": spr(("AR04", 0, 0x33), ("AR04", 1), 8, R(16, 19), [(4, 0x80134E7C, "opens"), (4, 0x80134E9C, "closes")]),
    "question-bubble": spr(("AR01", 0, 0x34), ("AR01", 1), 0x15, [48, 49]),
    "berries": berries,
    "gokart-cacti": crop(("AR06", 1), [("cactus 1", 0x12, 0, 0, 64, 56, 0x7C10), ("cactus 2", 0x12, 64, 0, 57, 56, 0x7C10),
                                       ("cactus 3", 0x12, 121, 0, 64, 56, 0x7C10), ("sign", 0x12, 68, 92, 45, 21, 0x7DD1)], "guess"),
    "tunnel-glyphs": crop(("AR02", 4), [("numerals 1-9 and 0", 13, 0, 72, 240, 24, 0x7D8F), ("ten symbols", 13, 0, 96, 240, 24, 0x7D8F),
                                        ("plain stone and 10", 13, 0, 120, 96, 24, 0x7D8F)], "match"),
    "graffiti-rocks": join(
        crop(("AR01", 1), [("2", 12, 102, 64, 42, 51, 0x7849)]), crop(("AR04", 1), [("5", 15, 142, 192, 42, 51, 0x7ACF)]),
        crop(("AR03", 1), [("18", 17, 142, 24, 42, 51, 0x7849)], "borrowed", ("AR01", 1)),
        crop(("AR10", 1), [("139", 17, 10, 176, 42, 51, 0x7849)], "borrowed", ("AR01", 1)),
        crop(("AR11", 2), [("59", 8, 10, 136, 42, 51, 0x7849)], "borrowed", ("AR01", 1))),
    "stone-plants": spr(("AR14", 0, 0x33), ("AR14", 6), 11, R(9, 20), [
        (14, 0x8012A58C, "tall bulbs, swaying"), (14, 0x8012A5AC, "tall bulbs, second plant"), (14, 0x8012A5CC, "squat bulbs, swaying"),
        (14, 0x8012A5EC, "mushrooms, swaying")], clut={0x7851: 0x7852, 0x7891: 0x7852, 0x78D1: 0x7812, 0x7811: 0x7812}, sure="guess"),
    "old-men-sticks": join(
        crop(("AR10", 9), boxes("crystal ball staff", 7, 0x7853, [(179, 113, 20, 71), (188, 188, 35, 64), (225, 188, 30, 67)]), "table"),
        crop(("AR02", 6), boxes("blue crystal staff", 8, 0x784C, [(5, 195, 15, 53), (57, 195, 14, 53), (75, 195, 12, 53), (92, 194, 11, 53), (129, 193, 13, 60),
                                                                 (145, 193, 14, 60)]), "table"),
        crop(("AR19", 3), boxes("walking stick", 9, 0x790A, [
            (1, 231, 27, 17), (34, 230, 30, 10), (35, 245, 24, 9), (64, 224, 6, 31), (78, 224, 10, 31), (88, 224, 6, 31), (101, 225, 10, 30), (113, 225, 9, 30),
            (130, 224, 4, 31), (136, 224, 9, 30), (155, 224, 10, 29), (170, 226, 10, 26), (243, 4, 11, 27), (245, 33, 10, 31), (244, 96, 10, 32)]), "table")),
    "million-man-pose": crop(("AR02", 5), [("unused pose", 7, 162, 1, 51, 47, 0x7C13)], "table"),
    "evil-pig-weapons": join(
        crop(("AR14", 1), boxes("pig 1, no.", 5, 0x7C4D, [(93, 212, 24, 39)]), "table", alone=True),
        crop(("AR14", 2), boxes("pig 2, no.", 5, 0x7C4D, [(17, 244, 36, 8), (43, 213, 26, 27), (106, 184, 28, 19)]), "table"),
        crop(("AR14", 3), boxes("pig 3, no.", 7, 0x7C4F, [(4, 124, 27, 43), (5, 19, 49, 27), (117, 6, 50, 10), (205, 41, 34, 39)]), "table"),
        crop(("AR14", 4), boxes("pig 4, no.", 5, 0x7C4D, [(75, 233, 51, 22), (225, 66, 30, 28)]), "table"),
        crop(("AR14", 6), boxes("pig 6, no.", 4, 0x7C4C, [(4, 219, 23, 26), (188, 10, 17, 34)]), "table"),
        crop(("AR14", 6), [("pig 6, no. 3", 5, 148, 186, 17, 36, 0x7C4D), ("pig 6, no. 4", 5, 170, 187, 18, 35, 0x7C4D)], "table"),
        crop(("AR14", 7), boxes("pig 7, no.", 5, 0x7C4D, [(111, 68, 15, 44), (173, 96, 42, 15)]), "table"),
        crop(("AR14", 7), [("pig 7, no. 3", 7, 6, 52, 32, 32, 0x7C4F)], "table")),
    "jungle-mask": crop(("AR10", 1), [("three-quarter view", 2, 235, 56, 19, 40, 0x784B)], "table"),
    "spare-pitchfork": crop(("AR00", 1), [("upright pitchfork", 4, 240, 120, 13, 47, 0x7C13)], "table"),
    "loose-textures": join(
        crop(("AR03", 1), [("log post", 17, 243, 1, 11, 55, 0x78CF), ("tall grass", 17, 160, 140, 96, 116, 0x7848)], "guess"),
        crop(("AR04", 1), [("stone ring", 14, 6, 169, 41, 36, 0x7DCF), ("twig", 15, 91, 237, 23, 18, 0x7908)], "guess")),
    "item-pickups": crop(("AR02", 6), [("Rubber Gloves", 15, 156, 129, 19, 15, 0x784A), ("Iron", 15, 120, 153, 23, 20, 0x784A),
                                       ("Iron Wheel", 15, 153, 116, 22, 11, 0x784A)], "guess"),
    "event-icons": event_icons("pal", {f: "%d" % f for f in (
        116, 127, 129, 133, 137, 140, 156, 168, 173, 196, 198, 248, 253, 255, 266, 107, 115, 139, 159, 172, 183, 192, 193, 194, 197, 199,
        200, 201, 203, 205, 209, 210, 213, 214, 216, 226, 227, 230, 249, 202)}),
    "event-icons-table": event_icons("pal", {f: "%d" % f for f in RIGHT_CLUT}, fix=False),
    "event-icons-jpdemo": event_icons("jpdemo", {f: "%d" % f for f in (79, 87, 110, 111, 112, 136, 144, 151)}),
    "event-icons-prepre8": event_icons("pp8", {f: "%d" % f for f in (59, 67, 72)}),
    "items-unused": item_icons([52, 57, 58, 59, 61, 90, 91, 97, 108, 109, 110, 111, 112, 113, 114, 119, 122, 123, 137, 140, 147]),
    "items-jpdemo": item_icons([24, 34, 36, 44, 45, 52, 61], "jpdemo"),
    "item-pipe": item_icons([64]),
    "item-pipe-painted": pipe_painted,
    "item-pipe-rows": pipe_rows,
    "item-pipe-pickup": spr(("AR08", 2, 0x33), ("AR08", 2), 15, [2]),
    "item-iron-wheel": item_icons([62]),
    "civ-worker": resident(11, 0, civ_anim.WORKER, 0, WALK_TALK(0x80107780, 0x801077B4, 0x801077E8, 0x8010781C, 0x80107848, 0x80107874)),
    "civ-teller": spr(("AR02", 4, 0x33), ("AR02", 4), 3, R(10, 46), [("i0nfo3", a, t) for a, t in (
        (0x800F16D8, "walks away"), (0x800F170C, "walks sideways"), (0x800F1740, "walks towards us"), (0x800F15F4, "talks, from behind"), (0x800F1640, "talks, sideways"),
        (0x800F168C, "talks, facing us"), (0x800F177C, "extra 1"), (0x800F17E8, "extra 2"))], clut={0x780D: 0x784D}, sure="guess"),
    "civ-woman": resident(16, 0, civ_anim.WOMAN, 30, WALK_TALK(0x80108D98, 0x80108DCC, 0x80108E00, 0x80108E34, 0x80108E48, 0x80108E5C)),
    "civ-boy": resident(16, 1, civ_anim.BOY, 60, [(0x80108ED4, "walks sideways"), (0x80108F08, "walks towards us")], civ_anim.BOY_COMPS),
    "civ-man": resident(16, 2, [1, 2, 3], 90, [], [29, 32, 34]),
    "civ-iron": resident(17, 0, civ_anim.IRON, 0, WALK_TALK(0x801084E8, 0x8010851C, 0x80108550, 0x80108584, 0x801085B8, 0x801085EC), "rows"),
    "pp9-tombi": wpp_frames(*PP9, None, ORPHANS, rows={285: {1: 1}}),
    "jpdemo-topdown": wpp_frames("jpdemo", "AREA08/D002.000", 0x3FA28, "AREA08/D003.GAM", 0, "AREA08/CLUT01.GAM",
                                 R(25, 36) + R(77, 85) + [88, 89, 95, 96, 97], [("jpdemo", a, t) for a, t in (
                                     (0x80011848, "pushes, from behind"), (0x80011858, "pushes, sideways"), (0x80011868, "pushes, facing us"),
                                     (0x80011878, "shrugs, from behind"), (0x80011888, "shrugs, sideways"), (0x80011898, "shrugs, facing us"),
                                     (0x80011A20, "reaches down, from behind"), (0x80011A30, "reaches down, sideways"), (0x80011A40, "reaches down, facing us"),
                                     (0x80011A68, "nod"), (0x80011AC0, "looks around"))]),
    "wings-glide": glide,
    "pp9-dwarf-sheet": painted("pp9", "AREA02/B000.GAM", (512, 160), [
        (0, 0, 256, 120, "forest dwarf", FOREST, "AREA01/CLUT01.GAM"), (256, 0, 256, 64, "small dwarf", SMALL, "AREA01/CLUT01.GAM"), (256, 64, 256, 56, "elder", ELDER, "AREA02/CLUT02.GAM"),
        (0, 120, 139, 40, "axes", AXE, "AREA02/CLUT02.GAM"), (139, 120, 373, 40, "small white figures", MOUSE, "AREA02/CLUT01.GAM")], (496, 40)),
    "jpdemo-small-tomba": flat("jpdemo", "SYSTEM/A00012.000", 768, [("small Tomba", 10, 67, 28, 36, (489 << 6) | 0x12)], "SYSTEM/DSPCLUT.TIM", 48, (288, 480), (0, 0), "table"),
    "jpdemo-notice": disclaimer,
    "pp8-title": early_title,
    "pp9-dwarf-walk": dwarf_walks,
    "pp8-bird": bird,
    "red-bird-moves": red_bird,
    "blue-bird-moves": spr(("AR04", 1, 0x35), ("AR04", 1), 1, R(16, 23) + R(44, 57) + R(70, 72) + R(83, 104), [
        (4, 0x80134704, "walks"), (4, 0x801347C0, "looks down to one side"), (4, 0x801347EC, "looks down to the other side"), (4, 0x801348B4, "flies with its legs down"),
        (4, 0x80134848, "lies flat on the ground"), (4, 0x8013490C, "turns round in the air"), (4, 0x80134950, "turns round and glides away"),
        (4, 0x801349AC, "glides in circles")], clut=0x7C0E, sure="code"),
    "pp8-tombi": early_tomba,
    "menu-body-words": menu([(34, "Thin"), (35, "Fat"), (26, "Chick"), (27, "Frog"), (28, "Banana"), (29, "Missing Child"), (30, "Dwarf Language")], 0x7C15, (226, 212, 176, 255)),
    "menu-body-icon": menu([(4, "body icon")], 0x7852, None, "jp"),
    "jp-menu-icons": flat("jp", "SYSTEM/A00014.000", None, [(n, 8 + 24 * k, 8, 24, 24, 0x7852 if "body" in n else 0x7892) for k, n in enumerate(
        ("normal face", "normal body", "crying", "laughing", "fat body", "thin body"))], "SYSTEM/DSPCLUT.TIM", 48, (288, 480), (0, 0), "code"),
    "signboard": spr(("AR00", 0, 0x34), ("AR00", 1), 0x15, [51]),
    "turning-feather": spr(("AR00", 0, 0x34), ("AR00", 1), 0x14, R(159, 168), [("main0", 0x8001283C, "turning, large"), ("main0", 0x8001285C, "small, still"),
                                                                                ("main0", 0x80012864, "turning, small")]),
    "tomba-moves": wpp_frames("pal", "AREA00/A004.000", 0, "AREA00/A005.GAM", 0x18C8, "AREA00/CLUT01.GAM", [48, 49, 50, 51, 100, 106, 107, 108, 196, 197, 198, 199, 200, 320, 321, 322, 323], [
        ("main0", 0x80010A0C, "gets up"), ("main0", 0x80010CC8, "reaches up"), ("main0", 0x800110BC, "sits back, then springs up"), ("main0", 0x800115E0, "turns in the water")]),
    "pal-dwarf-sheet": painted("pal", "SYSTEM/A01800.000", (256, 224), [
        (0, 0, 256, 224, "forest dwarf", FOREST, "AREA01/CLUT01.GAM"), (130, 80, 126, 18, "axes", AXE, "AREA02/CLUT02.GAM"), (130, 98, 98, 22, "axes", AXE, "AREA02/CLUT02.GAM"),
        (228, 98, 28, 22, "small white figures", MOUSE, "AREA02/CLUT01.GAM")], (248, 40)),
    "pp8-monkey": early_table(0x4388, ("AREA00/TIM001.GAM", 0), [(16, "umbrella closed"), (17, "umbrella open")]),
    "pp8-yan": early_table(0x4388, ("AREA00/TIM001.GAM", 0), [(18, "18"), (19, "19"), (20, "20")],
                           [("0x80014228", "eyes, first script", [(18, 7), (19, 7)], False), ("0x80014238", "eyes, second script", [(18, 5), (20, 4)], False)]),
    "pp8-man": early_table(0x4388, ("AREA00/TIM010.GAM", 0), [(193, "193"), (194, "194")]),
    "pp8-old-man": early_table(0x4388, ("AREA00/TIM007.GAM", 0), [(203, "203")]),
    "pp8-countdown": early_table(0x5F00, ("SYSTEM/SYS000.GAM", 0), [(k, str(10 - k)) for k in range(2, 10)],
                                 [("ours", "the eight dials in order (timing is ours)", [(k, 25) for k in range(2, 10)], True)]),
}


# ------------------------------------------------------------------ output
def photo(f):
    """A drawing function for a photograph of tools/unused_media.py."""
    def draw():
        """Draws the entry."""
        pic = Pic()
        f(pic)
        return pic
    draw.disc = f.disc
    return draw


PICS.update({k: photo(f) for k, f in unused_media.PHOTOS.items()})


def font(size):
    """Label font: DejaVu when installed, else the one inside PIL."""
    try:
        return ImageFont.truetype("DejaVuSans.ttf", size)
    except OSError:
        return ImageFont.load_default()


def sheet(pic, path):
    """All frames of an entry, enlarged, with their numbers under them."""
    big = max(im.width for _, im, _ in pic.frames)
    z = 1 if pic.files else 2 if big > 150 else ZOOM
    f = font(12)
    cells = [(la, im.resize((im.width * z, im.height * z), Image.NEAREST)) for la, im, _ in pic.frames]
    cw = [max(im.width, int(f.getlength(la))) + 14 for la, im in cells]
    rows, cur, x = [], [], 0
    for c, w in zip(cells, cw):
        if cur and x + w > (1010 if pic.files else 960):
            rows.append(cur)
            cur, x = [], 0
        cur.append((x, w, c))
        x += w
    rows.append(cur)
    W = max(r[-1][0] + r[-1][1] for r in rows)
    H = sum(max(c[1].height for _, _, c in r) + 28 for r in rows)
    out = Image.new("RGBA", (W, H), BG)
    d, y = ImageDraw.Draw(out), 0
    for r in rows:
        h = max(c[1].height for _, _, c in r)
        for x, w, (la, im) in r:
            out.alpha_composite(im, (x + (w - im.width) // 2, y + 6 + h - im.height))
            d.text((x + (w - f.getlength(la)) // 2, y + h + 10), la, font=f, fill=(225, 230, 240, 255))
        y += h + 28
    out.convert("RGB").save(path)
    return [W, H]


# Animations that the game plays once and then holds on the last drawing: their GIF waits there for a second before it starts again.
ONCE = {("funga-chief", "0x8013241C"), ("puffer-fish", "0x80132C0C"), ("electric-eel", "0x80131F1C"), ("hop-plant-tuft", "0x80139130"), ("stone-slab", "0x80134E7C"),
        ("stone-slab", "0x80134E9C"), ("jpdemo-topdown", "0x80011A68"), ("jpdemo-topdown", "0x80011AC0"), ("tomba-moves", "0x80010A0C"), ("tomba-moves", "0x80010CC8"), ("tomba-moves", "0x800110BC"),
        ("tomba-moves", "0x800115E0"), ("pp8-yan", "0x80014228"), ("pp8-yan", "0x80014238")}
ONCE |= {(k, a) for k, v in (("jellyfish", "8012F144 8012F164 8012F17C"), ("octopus", "8011C6E4 8011C704 8011C71C"),
                             ("pp9-tombi", "80011A50 80011B80 80011EFC 80012328 80012178 80012198 800121B8 800123B8 80012400"),
                             ("pp8-tombi", "800110AC 80011720 800110F4 8001154C 8001138C 800113AC 800113CC 800115C8 8001160C")) for a in ("0x" + x for x in v.split())}
# What the game does around a short loop: PrePre 8 keeps the hit bird shaking for 120 ticks and then it flies on (seen in the emulator).
PLAYED = {("pp8-bird", "0x80013E58"): ([(10, 3), (11, 3)] * 20 + [(f, 6) for f in range(2, 10)] * 2, ": shakes for two seconds, then flies on")}
SLOW = 4        # animations whose drawings last 4 ticks or less on average also get a copy this many times slower


def copies(key, an):
    """The GIFs of one animation: (file suffix, text added to its name, how many times slower).  One drawing per tick cannot be followed: only a copy twice as slow as the others."""
    mean = sum(t for _, t in an[2]) / len(an[2])
    if len(an[2]) < 2 or mean > 4 or " turned " in str(an[2][0][0]) or len(an[2]) > 40 or an[0] == "ours":
        return [("", "", 1)]
    n = SLOW * 2 if mean <= 1 else SLOW
    slow = ("s", " (%d times slower, to see the drawings)" % n, n)
    return [slow] if mean <= 1 else [("", "", 1), slow]


def gif(pic, an, path, hz, hold=False, slower=1):
    """One animation script with its own timing, at hz ticks per second.  GIF times are hundredths of a second: the rounding never adds up."""
    by = {la: (im, off) for la, im, off in pic.frames + pic.extra}
    fr = [(by[str(n)], t) for n, t in an[2]]
    x0, y0 = min(o[0] for (_, o), _ in fr), min(o[1] for (_, o), _ in fr)
    x1, y1 = max(o[0] + i.width for (i, o), _ in fr), max(o[1] + i.height for (i, o), _ in fr)
    seq = []
    for (im, o), _ in fr:
        c = Image.new("RGBA", (x1 - x0 + 8, y1 - y0 + 8), BG)
        c.alpha_composite(im, (o[0] - x0 + 4, o[1] - y0 + 4))
        seq.append(c.resize((c.width * ZOOM, c.height * ZOOM), Image.NEAREST).convert("RGB").quantize(128))
    ends, n = [0], 0
    for _, t in fr:
        n += min(t * slower, 2 * hz)         # a pose held for longer than 2 s is cut to that
        ends.append(round(100 * n / hz))
    if hold:
        ends[-1] = max(ends[-1], ends[-2] + 100)
    seq[0].save(path, save_all=True, append_images=seq[1:], duration=[10 * max(b - a, 2) for a, b in zip(ends, ends[1:])], loop=0, optimize=False)
    return list(seq[0].size)


def sounds():
    """The instrument samples a song loads but never plays, as WAV files (list: docs/unused/tables/sounds.json): {"BANK:vag": file}."""
    import audio
    out = {}
    for s in json.load(open(os.path.join(ROOT, "docs/unused/tables/sounds.json"))):
        d = open(os.path.join(disc("pal"), "SOUND", s["file"]), "rb").read()
        hdr, body = audio.split_wvd(d)[0]
        off = 0
        for k, sz in enumerate(audio.parse_vab(hdr)["sizes"]):
            if k in s["vags"] and sz:
                fn = "%s_vag%02d.wav" % (s["file"].split(".")[0], k)
                audio.write_wav(os.path.join(OUT, fn), [audio.decode_vag(body[off:off + sz])[0]], 22050)
                out["%s:%d" % (s["file"], k)] = fn
            off += sz if k else 0
    return out


def main(argv):
    """Command line."""
    if "--list" in argv:
        for k, f in PICS.items():
            print("%-22s %s%s" % (k, f.disc, "" if disc(f.disc) else "  (disc not present)"))
        return 0
    if not disc("pal"):
        sys.exit("game/disc/fs not found: extract your own PAL disc first (README.md)")
    only = [a for a in argv if not a.startswith("-")]
    os.makedirs(OUT, exist_ok=True)
    man_path = os.path.join(OUT, "manifest.json")
    man = json.load(open(man_path)) if only and os.path.exists(man_path) else {}
    meta = json.load(open(META)) if os.path.exists(META) else {}
    for k, f in PICS.items():
        if only and k not in only:
            continue
        if not disc(f.disc):
            print("%-22s skipped: disc '%s' not present" % (k, f.disc))
            continue
        pic = f()
        e = dict(anims=[], pals=[])
        if pic.files:
            e["photo"] = True
        if not getattr(pic, "frames_hidden", False):
            e["sheet"], e["size"] = k + ".png", sheet(pic, os.path.join(OUT, k + ".png"))
        if k in ICON_SETS:
            e["icons"] = {}
            for la, im, _ in pic.frames:
                fn = "icon_%s_%s.png" % (k, la.split()[-1])
                tile = Image.new("RGBA", (im.width + 4, im.height + 4), BG)
                tile.alpha_composite(im, (2, 2))
                tile.resize((tile.width * ZOOM, tile.height * ZOOM), Image.NEAREST).convert("RGB").save(os.path.join(OUT, fn))
                e["icons"][la.split()[-1]] = fn
        for i, an in enumerate(pic.anims):
            for suffix, text, slower in copies(k, an):
                if slower == 1 and (k, an[0]) in PLAYED:
                    fn, (seq, text) = "%s_%02d.gif" % (k, i), PLAYED[k, an[0]]
                    e["anims"].append(dict(src=fn, size=gif(pic, an[:2] + (seq, True), os.path.join(OUT, fn), HZ.get(f.disc, 60)), name=an[0], note=an[1] + text))
                    continue
                fn = "%s_%02d%s.gif" % (k, i, suffix)
                e["anims"].append(dict(src=fn, size=gif(pic, an, os.path.join(OUT, fn), HZ.get(f.disc, 60), (k, an[0]) in ONCE, slower), name=an[0], note=an[1] + text))
        e["pals"] = [dict(clut="0x%04X" % w, colours=["#%02x%02x%02x" % rgba(c)[:3] if c else "" for c in cols]) for w, (cols, _, _) in pic.pals.items()]
        man[k] = e
        meta[k] = dict(parts=pic.meta, pals=[dict(clut="0x%04X" % w, xy=clut_xy(w), src=s, sure=q) for w, (_, s, q) in pic.pals.items()], **(dict(files=pic.files) if pic.files else {}),
                       anims=[dict(name=a[0], note=a[1], frames=[list(x) for x in a[2]], loop=a[3]) for a in pic.anims])
        print("%-22s %d frames, %d animations, %d palettes" % (k, len(pic.frames), len(pic.anims), len(pic.pals)))
    if not only:
        man["sounds"] = dict(sounds(), **unused_media.demo_samples(OUT))
    if "samples" in only:
        man["sounds"].update(unused_media.demo_samples(OUT))
    if not only or "videos" in only:
        man["videos"] = unused_media.videos(OUT)
    json.dump(man, open(man_path, "w"))
    with open(os.path.join(OUT, "manifest.js"), "w") as fh:
        fh.write("window.UNUSED_IMG = %s;\n" % json.dumps(man))
    if "--meta" in argv:
        os.makedirs(os.path.dirname(META), exist_ok=True)
        with open(META, "w") as fh:
            fh.write("{\n" + ",\n".join("%s: %s" % (json.dumps(k), json.dumps(meta[k], sort_keys=True)) for k in PICS if k in meta) + "\n}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
