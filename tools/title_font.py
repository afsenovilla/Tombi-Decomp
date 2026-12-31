#!/usr/bin/env python3
"""Adds the Russian letters to the launchers' title font.

Luckiest Guy (Astigmatic, Apache License 2.0) has no Cyrillic.  This makes a font of its own name, "Tombi Port Title", with
every glyph of Luckiest Guy unchanged plus the 66 Russian letters: the ones shared with Latin are its own, the others are put together
from its letters (mirrored N, R, P...) and from straight strokes cut like its own (wedges, never two parallel sides).

  python3 tools/title_font.py             writes tools/save_editor_assets/fonts/TombiPortTitle.ttf

Needs fonttools and skia-pathops (only to make the font)."""
import os, sys

import pathops
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "save_editor_assets", "fonts")
SRC, OUT, NAME = os.path.join(FONTS, "LuckiestGuy-Regular.ttf"), os.path.join(FONTS, "TombiPortTitle.ttf"), "Tombi Port Title"


def build():
    """Builds the Armenian title font."""
    f = TTFont(SRC)
    cmap, gs = f.getBestCmap(), f.getGlyphSet()

    def latin(ch, a=1, b=0, c=0, d=1, e=0, g=0):
        """Shape of a Latin letter, transformed."""
        p = pathops.Path()
        gs[cmap[ord(ch)]].draw(TransformPen(p.getPen(glyphSet=gs), (a, b, c, d, e, g)))
        p.simplify(fix_winding=True)
        return p

    def flip_x(ch, w):                           # left <-> right inside 0 .. w
        return latin(ch, a=-1, e=w)

    def flip_y(ch, h=1452):
        """Letter turned upside down."""
        return latin(ch, d=-1, g=h)

    def poly(*pts):
        """Shape made of straight lines."""
        p = pathops.Path()
        pen = p.getPen()
        pen.moveTo(pts[0])
        for q in pts[1:]:
            pen.lineTo(q)
        pen.closePath()
        return p

    def move(p, dx, dy=0, sx=1, sy=1):
        """Moves and scales a shape."""
        q = pathops.Path()
        p.draw(TransformPen(q.getPen(), (sx, 0, 0, sy, dx, dy)))
        return q

    def add(*ps):
        """Joins shapes."""
        q = ps[0]
        for p in ps[1:]:
            q = pathops.op(q, p, pathops.PathOp.UNION)
        return q

    def cut(p, *qs):
        """Cuts shapes out of another."""
        for q in qs:
            p = pathops.op(p, q, pathops.PathOp.DIFFERENCE)
        return p

    soft = flip_y("P")                           # P upside down
    hard_flag = poly((-6, 1438), (420, 1452), (470, 1070), (2, 1096))
    eye = latin("I")
    sha = poly((58, 1424), (470, 1444), (486, 384), (694, 376), (684, 1430), (1104, 1444), (1120, 366), (1330, 374), (1316, 1420), (1770, 1450),
               (1730, 6), (44, -8))
    pe = poly((56, 1440), (1290, 1424), (1252, -14), (800, 10), (816, 1040), (540, 1050), (520, 0), (44, 22))
    tse = poly((50, 1420), (510, 1442), (528, 400), (792, 408), (780, 1446), (1244, 1418), (1238, 392), (1400, 388), (1372, -250), (984, -226), (1000, 4), (40, 14))
    el = poly((300, 1436), (1240, 1420), (1284, -12), (826, 14), (836, 1036), (656, 1042), (626, 560), (530, 160), (330, 10), (-20, -30), (-34, 392),
              (150, 470), (250, 860))
    de = cut(poly((296, 1440), (1130, 1424), (1176, 400), (1356, 396), (1330, -270), (938, -246), (944, 12), (404, 0), (392, -254), (-4, -232), (-30, 404), (110, 396), (244, 860)),
             poly((620, 1070), (770, 1064), (780, 380), (500, 388), (590, 760)))
    che = poly((44, 1436), (486, 1420), (500, 1010), (600, 870), (770, 886), (764, 1440), (1226, 1424), (1200, -20), (744, 4), (756, 470), (560, 440), (300, 500),
               (110, 690), (50, 960))
    ge = flip_y("L", 1500)
    be = add(soft, poly((56, 1440), (1130, 1452), (1090, 1064), (60, 1050)))
    be = cut(be, poly((520, 1064), (1300, 1066), (1300, 1046), (520, 940)))
    zhe = poly((-20, 1452), (440, 1400), (640, 1000), (660, 1440), (1080, 1420), (1086, 990), (1310, 1470), (1760, 1410), (1420, 740), (1800, 60),
               (1330, -50), (1084, 470), (1076, -20), (656, 0), (650, 480), (420, -40), (-50, 40), (320, 720))
    ef = cut(add(latin("O", a=1.28, d=.84, e=0, g=120), poly((600, 1480), (1080, 1450), (1056, -60), (626, -40))),
             poly((474, 880), (610, 960), (622, 440), (500, 500)), poly((1070, 960), (1200, 860), (1180, 500), (1062, 430)))
    u = poly((-30, 1420), (450, 1452), (640, 960), (800, 1440), (1270, 1400), (900, 420), (740, 90), (540, -50), (160, -40), (120, 330), (330, 330), (410, 430))
    yu = add(latin("I", e=-10), poly((500, 880), (760, 868), (760, 540), (500, 552)), latin("O", e=600))
    e_rev = add(flip_x("C", 1056), poly((330, 900), (820, 880), (820, 570), (330, 586)))
    i_ = flip_x("N", 1452)
    breve = latin("˘", e=420, g=100)
    shcha = add(sha, poly((1530, 384), (1904, 388), (1876, -250), (1486, -226), (1502, 100)))
    L = {
        "А": (latin("A"), 1282), "Б": (be, 1240), "В": (latin("B"), 1217), "Г": (ge, 950), "Д": (de, 1350), "Е": (latin("E"), 981),
        "Ж": (zhe, 1762), "З": (latin("3"), 1081), "И": (i_, 1452), "Й": (add(i_, breve), 1452), "К": (latin("K"), 1258),
        "Л": (el, 1320), "М": (latin("M"), 1619), "Н": (latin("H"), 1282), "О": (latin("O"), 1306), "П": (pe, 1336), "Р": (latin("P"), 1220),
        "С": (latin("C"), 1054), "Т": (latin("T"), 1112), "У": (u, 1236), "Ф": (ef, 1680), "Х": (latin("X"), 1205),
        "Ц": (tse, 1420), "Ч": (che, 1276), "Ш": (sha, 1808), "Щ": (shcha, 1930), "Ъ": (add(move(soft, 300), hard_flag), 1510),
        "Ы": (add(soft, move(eye, 1210)), 1840), "Ь": (soft, 1220), "Э": (e_rev, 1066), "Ю": (yu, 1910), "Я": (flip_x("R", 1262), 1270),
        "Ё": (add(latin("E"), latin("¨", e=180, g=90)), 981),
    }
    # its own small letters where Latin has them (they are capitals of another cut)
    for ch, l in {"а": "a", "в": "b", "к": "k", "н": "h", "о": "o", "р": "p", "с": "c", "т": "t", "х": "x"}.items():
        L[ch] = (latin(l), gs[cmap[ord(l)]].width)
    for ch in list(L):
        if ch.isupper() and ch.lower() not in L:  # the others: a little lower, as its small letters are
            p, w = L[ch]
            L[ch.lower()] = (move(p, 0, 10, .985, .975), round(w * .985))
    order = f.getGlyphOrder()
    for ch in sorted(L):
        p, w = L[ch]
        p.simplify(fix_winding=True)
        pen = TTGlyphPen(None)
        p.draw(Cu2QuPen(pen, 1.0, reverse_direction=False))
        n = "uni%04X" % ord(ch)
        f["glyf"][n] = pen.glyph()
        f["glyf"][n].recalcBounds(f["glyf"])
        f["hmtx"][n] = (w, getattr(f["glyf"][n], "xMin", 0))
        for t in f["cmap"].tables:
            if t.isUnicode():
                t.cmap[ord(ch)] = n
    f.setGlyphOrder(f["glyf"].glyphOrder)
    for r in f["name"].names:
        if r.nameID in (1, 3, 4, 16):
            r.string = NAME
        elif r.nameID == 6:
            r.string = "TombiPortTitle-Regular"
        elif r.nameID == 0:
            r.string = r.toUnicode() + " Russian letters added for the Tombi! port (modified version of Luckiest Guy, Apache License 2.0)."
    f["head"].created = f["head"].modified = 3849984000
    f.recalcTimestamp = False
    f.save(OUT)


if __name__ == "__main__":
    build()
    sys.exit(0)
