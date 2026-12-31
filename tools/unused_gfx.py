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
TICK_MS = 40            # one game tick (25 pictures per second)
ZOOM = 3
ICON_SETS = ("event-icons", "items-unused", "item-iron-wheel")     # sheets whose cells are also saved one by one
BG = (54, 58, 74, 255)

import animobj as M     # noqa: E402
import area000 as A     # noqa: E402
import vram             # noqa: E402
from PIL import Image, ImageDraw, ImageFont    # noqa: E402


class Pic:
    """One picture entry: frames (label, image, offset), animations, where the pixels are and which palettes they use."""

    def __init__(self):
        self.frames, self.anims, self.meta, self.pals = [], [], [], {}

    def add(self, label, im, off=(0, 0)):
        """Adds a drawn frame."""
        self.frames.append((str(label), im, off))

    def pal(self, word, colours, src, sure):
        """Remembers a palette: CLUT word, 16-bit colours, where it comes from, and how certain it is."""
        self.pals.setdefault(word, (list(colours), src, sure))


# ------------------------------------------------------------------ helpers
def disc(name):
    """Root folder of a disc (the folder that holds AREAnn and SYSTEM), or None when it is not there."""
    p = {"pal": "game/disc/fs", "pp9": "game_prepre9/fs/TOMBA", "pp8": "game_prepre8/fs/TOMBA", "jpdemo": "game_jp_demo/fs"}[name]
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
    """Frames of an SPR table drawn from the VRAM of a load list, with the texture page offset the object's code sets."""
    def draw():
        """Draws the entry."""
        pic, v = Pic(), vram.ctx_get(*ctx)
        parts = vram.parse_spr(M.spr_table(*table))
        for f in frames:
            items = []
            for p in parts[f]:
                if not p[8] or not p[9]:
                    continue
                if clut is not None:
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


def crop(ctx, boxes, sure="model", pal_ctx=None):
    """Rectangles of VRAM (label, tpage, u, v, w, h, clut word) drawn with a CLUT, or with the CLUT of another load list (pal_ctx)."""
    def draw():
        """Draws the entry."""
        pic, v = Pic(), vram.ctx_get(*ctx)
        for label, tp, u, vv, w, h, cl in boxes:
            rows = vram.unpack_idx(v.nib, 4096, ((tp >> 4) * 256) * 4096 + (tp & 15) * 256, u, vv, w, h, False, False)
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


def event_icons(name, frames, page_xy=(256, 0)):
    """Event list icons of a disc: {frame: label}."""
    def draw():
        """Draws the entry."""
        import event_icons as E
        pic, D = Pic(), E.Disc(name)
        ev = D.events_of()
        for f, label in frames.items():
            force = next((E.CLUT_FORCE[e] for e in ev.get(f, ()) if e in E.CLUT_FORCE), None) if name == "pal" else None
            px, cw, (u, v) = D.frame_image(f, force)
            im = Image.new("RGBA", (len(px[0]), len(px)))
            im.putdata([c for r in px for c in r])
            pic.add(label, im)
            cx, cy = clut_xy(cw)
            src = "%s (block at (%d,480)) row %d column %d" % (D.clut_src, D.clut_x, cy - 480, (cx - D.clut_x) // 16)
            pic.meta.append(dict(frame="frame %d" % f, file=os.path.relpath(D.page_file, D.fs), page=list(page_xy), uv=[u, v],
                                 size=[len(px[0]), len(px)], bpp=4, clut="0x%04X" % cw, clut_xy=[cx, cy], clut_src=src))
            pic.pal(cw, D.palette(cw), src, "table")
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


def wpp_frames(name, wpp_rel, wpp_off, spr_rel, spr_off, clut_rel, frames, anims=()):
    """Tomba's own frames: a WPP table (compressed 4 bpp pictures) with an SPR table that says which CLUT row colours each piece."""
    def draw():
        """Draws the entry."""
        import wpp
        fs, pic = disc(name), Pic()
        d = load(fs, wpp_rel)[wpp_off:]
        n = struct.unpack_from("<I", d)[0]
        offs = struct.unpack_from("<%dI" % (n + 1), d, 4)
        parts = vram.parse_spr(load(fs, spr_rel)[spr_off:])
        clut = load(fs, clut_rel)

        def row(r):
            """16 colours of row r of the area palette."""
            return struct.unpack_from("<16H", clut, r * 512)
        for i in frames or sorted({f for a in anims for f, _ in script(*a)[2]}):
            rows, w, h = vram.wpp_plane(wpp.wpp_decode(d[offs[i]:offs[i + 1]]))
            ps = [p for p in parts[i] if p[8] and p[9]]
            r0 = ((ps[0][2] >> 6) & 0x1FF) - 480 if ps else 0
            r0 = r0 if 0 <= r0 < 32 else 0
            use = [[r0] * w for _ in range(h)]
            for p in ps[1:]:
                pr = ((p[2] >> 6) & 0x1FF) - 480
                if not 0 <= pr < 32:
                    continue
                u0, v0 = min(p[0], p[3], p[6], p[10]), min(p[1], p[4], p[7], p[11])
                for y in range(max(v0, 0), min(v0 + p[9], h)):
                    for x in range(max(u0, 0), min(u0 + p[8], w)):
                        use[y][x] = pr
            im = Image.new("RGBA", (w, h))
            im.putdata([rgba(row(use[y][x])[rows[y][x]]) if rows[y][x] else (0, 0, 0, 0) for y in range(h) for x in range(w)])
            off = (min(p[12] for p in ps), min(p[13] for p in ps)) if ps else (0, 0)
            pic.add(i, im, off)
            rr = sorted({r for q in use for r in q})
            words = [(480 + r) << 6 | 8 for r in rr]
            pic.meta.append(dict(frame="frame %d" % i, file="%s%s, WPP entry %d" % (wpp_rel, " +0x%X" % wpp_off if wpp_off else "", i),
                                 page=None, uv=[0, 0], size=[w, h], bpp=4, clut=" / ".join("0x%04X" % x for x in words), clut_xy=[128, 480 + rr[0]],
                                 clut_src="%s rows %s column 0" % (clut_rel, " and ".join(map(str, rr)))))
            for r, x in zip(rr, words):
                pic.pal(x, row(r), "%s row %d column 0" % (clut_rel, r), "table")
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


KNOWN_RESIDENTS = ((16, 2), (17, 0))      # palette proven (tools/civ_sheets.py PERS_SPRITES); the others are chosen by likeness


def residents(keys):
    """Top-down residents of the cut Civilization towns (tools/civ_sheets.py knows page, figure and palette)."""
    def draw():
        """Draws the entry."""
        import civ_sheets as C
        pic = Pic()
        for (area, sub), label in keys.items():
            im = C._pers_sprite(area, sub)[0]
            pg, ci, (cf, row), conf = C.PERS_SPRITES[(area, sub)][:4]
            pic.add(label, im)
            bb = C._PAGES[pg][1][ci]
            blob = A.read_resource(cf)
            # the CLUT rows of civ_sheets count 16-colour strips along the 256 word wide file
            r, k = row // 16, row % 16
            word = (480 + r) << 6 | (8 + k)
            src = "%s row %d column %d" % (cf + ".GAM", r, k)
            pic.meta.append(dict(frame=label, file="AREA02/B300.000" if pg == "B300" else "SYSTEM/%s.000" % pg, page=None, uv=[bb[0], bb[1]],
                                 size=[im.width, im.height], bpp=4, clut="0x%04X" % word, clut_xy=[128 + k * 16, 480 + r], clut_src=src))
            pic.pal(word, struct.unpack_from("<16H", blob, row * 32), src, "match" if (area, sub) in KNOWN_RESIDENTS else "guess")
        return pic
    draw.disc = "pal"
    return draw


def bird():
    """The flying enemy of PrePre 8: every part of the sprite bank AREA00/DATA000.GAM that uses its CLUT (480,496), cut from TIM000."""
    fs, pic = disc("pp8"), Pic()
    bank, page, clut = load(fs, "AREA00/DATA000.GAM"), load(fs, "AREA00/TIM000.GAM"), load(fs, "AREA00/CLUT00.GAM")
    ws = struct.unpack_from("<16H", clut, (16 * 640 + 96) * 2)
    P, seen = [rgba(w) for w in ws], set()
    for o in range(0, len(bank) - 16, 4):
        u, v, cl, u1, _, tp, _, v2, w, h = struct.unpack_from("<BBHBBHBBBB", bank, o)
        if cl != 0x7C1E or not (8 <= w <= 128 and 8 <= h <= 128) or abs(u1 - u) not in (w, w - 1) or abs(v2 - v) not in (h, h - 1) or (u, v, w, h) in seen:
            continue
        seen.add((u, v, w, h))
        im = Image.new("RGBA", (w, h))
        im.putdata([P[page[y * 1024 + (1792 + x) // 2] >> 4 * (x & 1) & 15] for y in range(v, v + h) for x in range(u, u + w)])
        pic.add(len(seen) - 1, im)
        pic.meta.append(dict(frame="pose %d" % (len(seen) - 1), file="AREA00/TIM000.GAM", page=None, uv=[1792 + u, v], size=[w, h], bpp=4, clut="0x7C1E",
                             clut_xy=[480, 496], clut_src="AREA00/CLUT00.GAM row 16 column 6"))
    pic.pal(0x7C1E, ws, "AREA00/CLUT00.GAM row 16 column 6", "table")
    return pic


bird.disc = "pp8"


def glide():
    """The rebuilt top-down Charity Wings glide (tools/wings_glide.py)."""
    import wings_glide as W
    from PIL import ImageOps
    fs, pic = disc("jpdemo"), Pic()
    t, fe = W.topdown_frames(fs), W.feather_frames(fs)
    cyc = [fe[159], fe[160], fe[161], ImageOps.mirror(fe[160]), ImageOps.mirror(fe[159]), ImageOps.mirror(fe[160]), fe[161], fe[160]]
    for s in range(W.SPIN_STEPS):
        f = W.TOMBA_FRAMES[s // 2 % len(W.TOMBA_FRAMES)]
        ft, cv = cyc[s % 8], Image.new("RGBA", (72, 84))
        x, y = 16, 30 + round(W.FLOAT_PX * math.sin(2 * math.pi * s / W.SPIN_STEPS))
        (hx, hy), (qx, qy) = W.hand_top(t[f]), W.quill(ft)
        cv.alpha_composite(ft, (x + hx - qx, y + hy - 1 - qy))
        cv.alpha_composite(t[f], (x, y))
        pic.add(s, cv)
    pic.anims = [("reconstruction", "spin order and timing are ours", [(s, 2) for s in range(W.SPIN_STEPS)], True)]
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


def R(a, b):
    """The numbers a..b, both included."""
    return list(range(a, b + 1))


def script(src, addr, note):
    """The animation script at `addr`, read from an overlay (its number) or from the PrePre 9 program: (address, note, [(frame, ticks)], loops)."""
    if src == "pp9":
        d = open(os.path.join(disc("pp9"), "TOMBA.EXE"), "rb").read()
        ov = M.Overlay.__new__(M.Overlay)
        base = struct.unpack_from("<I", d, 0x18)[0]
        ov.d, ov.u16, ov.u32 = d[0x800:], lambda a: struct.unpack_from("<H", d, a - base + 0x800)[0], lambda a: struct.unpack_from("<I", d, a - base + 0x800)[0]
        ov.inside = lambda a, n=1: base <= a and a + n - base + 0x800 <= len(d)
    else:
        ov = M.overlay(src)
    s = M.script_at(ov, addr)
    return "0x%08X" % addr, note, [(e["frame"], e["dur"]) for e in s["entries"]], s["end"] == "loop"


J, K = "AR10", (lambda i: ("AR10", i))
PP9 = ("pp9", "AREA01/A007.000", 0, "AREA01/A008.GAM", 0x14A0, "AREA01/CLUT01.GAM")
ORPHANS = [
    ("pp9", 0x80011A50, "lift, part 1: crouch and grab"),
    ("pp9", 0x80011ECC, "lift, part 2: raise it overhead"),
    ("pp9", 0x80011EFC, "lift, part 3: put it down"),
    ("pp9", 0x800123B8, "pull with both hands"),
    ("pp9", 0x80012178, "strike pose 1"),
    ("pp9", 0x80012198, "strike pose 2"),
    ("pp9", 0x800121B8, "strike pose 3"),
    ("pp9", 0x80012400, "fast wind-up, then a long hold"),
    ("pp9", 0x80012428, "slow heavy walk"),
    ("pp9", 0x80012468, "strain, rocking back and forth"),
    ("pp9", 0x800124A8, "raised fist"),
    ("pp9", 0x800124C8, "flip with kicks"),
    ("pp9", 0x80012308, "lying down"),
    ("pp9", 0x80012328, "scream / shiver"),
    ("pp9", 0x80011FAC, "arms up, seen from behind"),
    ("pp9", 0x80012530, "three-frame gesture"),
    ("pp9", 0x80012550, "guard pose"),
    ("pp9", 0x800125C8, "crouched, charging"),
    ("pp9", 0x800125E8, "hunched walk"),
    ("pp9", 0x80011B80, "two-frame pose")]
DWARF = [(480 + r) << 6 | 0x13 for r in (17, 18, 19)]
EV = "table"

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
    "jungle-decor": spr((J, 0, 0x33), K(1), 12, R(5, 9)),
    "green-guide": spr(("AR04", 0, 0x33), ("AR04", 1, 28), 6, R(141, 149) + [152, 153], [
        (4, 0x8013536C, "walk"),
        (4, 0x8013539C, "talk"),
        (4, 0x801353D4, "jump / carried"),
        (4, 0x801353DC, "slow walk")]),
    "jellyfish": spr(("AR09", 1, 0x3A), ("AR09", 1), 4, R(42, 50), [
        (9, 0x8012F144, "squash"), (9, 0x8012F164, "spring up"),
        (9, 0x8012F17C, "stand on the tentacles")], clut=30930, sure="code"),
    "octopus": spr(("AR09", 1, 0x3A), ("AR09", 1), 4, R(42, 50), clut=31058, sure="code"),
    "wind-villagers": spr(("AR03", 1, 0x32), ("AR03", 1), 1, R(24, 27) + R(29, 35) + R(38, 44) + [46, 47],
                          [(3, 0x8013A074, "brown hat"), (3, 0x8013A0A4, "brown hat"), (3, 0x8013A0E4, "sombrero"), (3, 0x8013A114, "sombrero"),
                           (3, 0x8013A194, "old dwarf"), (3, 0x8013A1A4, "old dwarf"), (3, 0x8013A1B4, "old dwarf")]),
    "mansion-sombrero": spr(("AR04", 5, 0x32), ("AR04", 5), 1, R(185, 192) + [195, 196],
                             [(4, 0x801354EC, "gesture 1"), (4, 0x8013551C, "gesture 2"), (4, 0x8013554C, "gesture 3")]),
    "hop-plant-tuft": spr(("AR03", 0, 0x33), ("AR03", 1), 8, R(12, 15), [(3, 0x80139130, "swaying")]),
    "stone-slab": spr(("AR04", 0, 0x33), ("AR04", 1), 8, R(16, 19), [(4, 0x80134E7C, "turning one way"), (4, 0x80134E9C, "and back")]),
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
    "event-icons": event_icons("pal", {f: "%d" % f for f in (
        116, 127, 129, 133, 137, 140, 156, 168, 173, 196, 198, 248, 253, 255, 266, 107, 115, 139, 159, 172, 183, 192, 193, 194, 197, 199,
        200, 201, 203, 205, 209, 210, 213, 214, 216, 226, 227, 230, 249, 202)}),
    "event-icons-jpdemo": event_icons("jpdemo", {f: "%d" % f for f in (79, 87, 110, 111, 112, 136, 144, 151)}),
    "event-icons-prepre8": event_icons("pp8", {f: "%d" % f for f in (59, 67, 72)}),
    "items-unused": item_icons([52, 57, 58, 59, 61, 90, 91, 97, 108, 109, 110, 111, 112, 113, 114, 119, 122, 123, 137, 140, 147]),
    "items-jpdemo": item_icons([24, 34, 36, 44, 45, 52, 61], "jpdemo"),
    "item-pipe": item_icons([64]),
    "item-iron-wheel": item_icons([62]),
    "civ-residents": residents({(11, 0): "Wood town: factory worker", (11, 4): "Wood town: green fortune teller", (16, 0): "Stone town: woman",
                                (16, 1): "Stone town: boy", (16, 2): "Stone town: man", (17, 0): "Iron town: resident"}),
    "pp9-tombi": wpp_frames(*PP9, None, ORPHANS),
    "jpdemo-topdown": wpp_frames("jpdemo", "AREA08/D002.000", 0x3FA28, "AREA08/D003.GAM", 0, "AREA08/CLUT01.GAM",
                                 R(25, 29) + R(31, 35) + R(77, 85) + [89, 96, 97]),
    "wings-glide": glide,
    "pp9-dwarf-sheet": flat("pp9", "AREA02/B000.GAM", None, [("CLUT 0x%04X" % c, 0, 0, 512, 160, c) for c in DWARF], "AREA01/CLUT01.GAM", 256, (128, 480), (0, 0), "match"),
    "jpdemo-small-tomba": flat("jpdemo", "SYSTEM/A00012.000", 768, [("small Tomba", 10, 67, 28, 36, (489 << 6) | 0x12)], "SYSTEM/DSPCLUT.TIM", 48, (288, 480), (0, 0), "match"),
    "jpdemo-notice": disclaimer,
    "pp8-title": early_title,
    "pp8-bird": bird,
}


# ------------------------------------------------------------------ output
def font(size):
    """Label font: DejaVu when installed, else the one inside PIL."""
    try:
        return ImageFont.truetype("DejaVuSans.ttf", size)
    except OSError:
        return ImageFont.load_default()


def sheet(pic, path):
    """All frames of an entry, enlarged, with their numbers under them."""
    big = max(im.width for _, im, _ in pic.frames)
    z = 2 if big > 150 else ZOOM
    f = font(12)
    cells = [(la, im.resize((im.width * z, im.height * z), Image.NEAREST)) for la, im, _ in pic.frames]
    cw = [max(im.width, int(f.getlength(la))) + 14 for la, im in cells]
    rows, cur, x = [], [], 0
    for c, w in zip(cells, cw):
        if cur and x + w > 960:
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


def gif(pic, an, path):
    """One animation script with its own timing."""
    by = {la: (im, off) for la, im, off in pic.frames}
    fr = [(by[str(n)], t) for n, t in an[2]]
    x0, y0 = min(o[0] for (_, o), _ in fr), min(o[1] for (_, o), _ in fr)
    x1, y1 = max(o[0] + i.width for (i, o), _ in fr), max(o[1] + i.height for (i, o), _ in fr)
    seq = []
    for (im, o), _ in fr:
        c = Image.new("RGBA", (x1 - x0 + 8, y1 - y0 + 8), BG)
        c.alpha_composite(im, (o[0] - x0 + 4, o[1] - y0 + 4))
        seq.append(c.resize((c.width * ZOOM, c.height * ZOOM), Image.NEAREST).convert("RGB").quantize(128))
    seq[0].save(path, save_all=True, append_images=seq[1:], duration=[t * TICK_MS for _, t in fr], loop=0, optimize=False)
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
            fn = "%s_%02d.gif" % (k, i)
            e["anims"].append(dict(src=fn, size=gif(pic, an, os.path.join(OUT, fn)), name=an[0], note=an[1]))
        e["pals"] = [dict(clut="0x%04X" % w, colours=["#%02x%02x%02x" % rgba(c)[:3] if c else "" for c in cols]) for w, (cols, _, _) in pic.pals.items()]
        man[k] = e
        meta[k] = dict(parts=pic.meta, pals=[dict(clut="0x%04X" % w, xy=clut_xy(w), src=s, sure=q) for w, (_, s, q) in pic.pals.items()],
                       anims=[dict(name=a[0], note=a[1], frames=[list(x) for x in a[2]], loop=a[3]) for a in pic.anims])
        print("%-22s %d frames, %d animations, %d palettes" % (k, len(pic.frames), len(pic.anims), len(pic.pals)))
    if not only:
        man["sounds"] = sounds()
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
