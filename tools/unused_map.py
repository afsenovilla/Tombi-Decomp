#!/usr/bin/env python3
"""The world map of the Map page seen from above, with its points, for the unused content index.

  python3 tools/unused_map.py OUT_DIR     writes map_jp.png, map_usa.png and island.png

The Japanese map picture has an island in the western sea that no other version has, and every version keeps a map point
for it that no road reaches (docs/CUT_CONTENT.md "The island of the Japanese map").  Everything is read from the discs; the
pictures are never committed."""
import os
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
SCALE = 3                       # pixels per unit of the model
ISLAND = 41                     # number of the map point without roads
# disc -> (folder, menu program, offset of the points, offset of the roads)
DISCS = {"jp": ("game_jp/fs", "SYSTEM/DSPSUB.BIN", 0x19414, 0x19A10), "usa": ("game_usa/fs", "SYSTEM/DSPSUB.BIN", 0x1515C, 0x157F8)}


def read(build, name):
    """Bytes of a file of a disc."""
    return open(os.path.join(ROOT, DISCS[build][0], name), "rb").read()


def picture(build):
    """The map picture (8 bits per pixel, 512 x 256) with its palette."""
    pal = [((w & 31) * 255 // 31, (w >> 5 & 31) * 255 // 31, (w >> 10 & 31) * 255 // 31) for w in struct.unpack("<256H", read(build, "SYSTEM/A00025.000")[:512])]
    return np.array(pal, np.uint8)[np.frombuffer(read(build, "SYSTEM/A00024.000")[:0x20000], np.uint8).reshape(256, 512)]


def japanese_model(d):
    """Textured polygons of the Japanese SUBMAP.WMD, whose packets keep the order of the graphics chip: [(texture page, [(x, y, z, u, v)])]."""
    p, out = 8, []
    for _ in range(4):
        n = struct.unpack_from("<I", d, p)[0]
        p += 4
        for _ in range(n):
            cmd = d[p + 3]
            corners, uv, page = 4 if cmd & 8 else 3, [], 0
            p += 4
            for k in range(corners):
                p += 4 if cmd & 0x10 and k else 0
                if cmd & 4:
                    u, v, w = struct.unpack_from("<BBH", d, p)
                    uv.append((u, v))
                    page = w if k == 1 else page
                    p += 4
            points = [struct.unpack_from("<3h", d, p + 8 * k) for k in range(corners)]
            p += 8 * corners
            if cmd & 4:
                out.append((page, [q + t for q, t in zip(points, uv)]))
    return out


def model(build):
    """Textured polygons of the map: [(texture page, [(x, y, z, u, v)])]."""
    d = read(build, "SYSTEM/SUBMAP.WMD")
    if build == "jp":
        return japanese_model(d)
    import room
    return [(p[1], p[3]) for p in room.parse_wmd_ex(d, lenient=True) if p[2] & 4]


def from_above(build):
    """Draws the map from above: (picture, function that turns a map point into pixels)."""
    tex, polys = picture(build), model(build)
    v = np.array([q[:3] for _, c in polys for q in c])
    lo, hi = v.min(0), v.max(0)
    h, w = int((hi[2] - lo[2]) * SCALE) + 2, int((hi[0] - lo[0]) * SCALE) + 2
    out, depth = np.zeros((h, w, 3), np.uint8), np.full((h, w), 1e9)
    for page, c in polys:
        for t in [c[:3]] + ([c[1:]] if len(c) == 4 else []):
            x, y = [(q[0] - lo[0]) * SCALE for q in t], [(hi[2] - q[2]) * SCALE for q in t]
            den = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if not den:
                continue
            yy, xx = np.mgrid[int(min(y)):int(max(y)) + 1, int(min(x)):int(max(x)) + 1]
            a = ((y[1] - y[2]) * (xx - x[2]) + (x[2] - x[1]) * (yy - y[2])) / den
            b = ((y[2] - y[0]) * (xx - x[2]) + (x[0] - x[2]) * (yy - y[2])) / den
            m = (a >= -.01) & (b >= -.01) & (a + b <= 1.01) & (yy < h) & (xx < w)
            a, b, yy, xx = a[m], b[m], yy[m], xx[m]
            d, tu, tv = (a * t[0][i] + b * t[1][i] + (1 - a - b) * t[2][i] for i in (1, 3, 4))
            tu, tv = tu.astype(int) + ((page & 15) * 64 - 192) * 2, tv.astype(int)
            k = (d < depth[yy, xx]) & (tu >= 0) & (tu < 512) & (tv >= 0) & (tv < 256)
            out[yy[k], xx[k]], depth[yy[k], xx[k]] = tex[tv[k], tu[k]], d[k]
    return Image.fromarray(out), lambda p: ((p[0] - lo[0]) * SCALE, (hi[2] - p[2]) * SCALE)


def points(build):
    """(map points, roads): 55 points of x, y, z and 47 pairs of point numbers."""
    _, name, at, roads = DISCS[build]
    d = read(build, name)
    return [struct.unpack_from("<3h", d, at + 8 * i) for i in range(55)], [tuple(d[roads + 6 * i:roads + 6 * i + 2]) for i in range(47)]


def with_points(build):
    """The map from above with the roads and points of the menu; the point without roads in a red ring."""
    im, at = from_above(build)
    dr = ImageDraw.Draw(im)
    nodes, roads = points(build)
    for a, b in roads:
        dr.line(at(nodes[a]) + at(nodes[b]), fill="white", width=6)
    for i in sorted({n for r in roads for n in r}):
        x, y = at(nodes[i])
        dr.ellipse((x - 11, y - 11, x + 11, y + 11), fill=(255, 40, 40), outline="white", width=3)
    x, y = at(nodes[ISLAND])
    dr.ellipse((x - 110, y - 110, x + 110, y + 110), outline=(255, 30, 30), width=10)
    dr.ellipse((x - 11, y - 11, x + 11, y + 11), fill=(255, 230, 0), outline="black", width=3)
    return im.resize((im.width // 2, im.height // 2), Image.LANCZOS)


def island():
    """The island of the Japanese picture, as drawn and turned 45 degrees so that the face is upright."""
    im = Image.fromarray(picture("jp")).crop((6, 68, 66, 128))
    big = im.resize((840, 840), Image.LANCZOS).rotate(-45, resample=Image.BICUBIC).crop((170, 170, 670, 670))
    return im.resize((480, 480), Image.NEAREST), big.resize((480, 480), Image.LANCZOS)


# outlines of the three towns of Civilization, read by eye from the drawing (pixels of civilization()), west, east and south
TOWNS = {"jp": {"Stone: Clock Tower": [(340, 195), (478, 250), (488, 378), (305, 518), (143, 490), (130, 350)],
                "Wood: the Factory": [(675, 190), (808, 265), (808, 470), (705, 525), (622, 420), (480, 372), (474, 245)],
                "Iron: Iron Castle": [(490, 365), (690, 440), (685, 640), (530, 715), (385, 675), (300, 515)]},
         "usa": {"Stone: Clock Tower": [(350, 180), (482, 240), (495, 410), (365, 480), (215, 415), (213, 240)],
                 "Wood: the Factory": [(618, 183), (750, 250), (755, 405), (690, 432), (505, 412), (490, 240)],
                 "Iron: Iron Castle": [(500, 415), (632, 482), (632, 690), (508, 775), (365, 670), (365, 482)]}}


def civilization(build, outlines=False):
    """The Village of Civilization on the map, enlarged; with the outlines and names of its three towns when asked."""
    im, at = from_above(build)
    x, y = at(points(build)[0][36])                 # the point of the Y Crossing
    im = im.crop((int(x) - 300, int(y) - 140, int(x) + 300, int(y) + 460)).resize((970, 970), Image.NEAREST)
    if outlines:
        dr = ImageDraw.Draw(im)
        font = ImageFont.truetype("DejaVuSans-Bold.ttf", 30)
        for (name, c), col, pos in zip(TOWNS[build].items(), ((255, 255, 255), (255, 200, 60), (90, 220, 255)), ((20, 115), (600, 115), (330, 800))):
            dr.line(c + c[:1], fill="black", width=13, joint="curve")
            dr.line(c + c[:1], fill=col, width=7, joint="curve")
            dr.text(pos, name, font=font, fill=col, stroke_width=4, stroke_fill="black")
    return im.crop((0, 90, 970, 860)).resize((776, 616), Image.LANCZOS)


if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for b in DISCS:
        with_points(b).save(os.path.join(out, "map_%s.png" % b))
    for k, i in zip(("island", "island_turned"), island()):
        i.save(os.path.join(out, k + ".png"))
