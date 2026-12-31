"""The Russian title logo: the disc's own logo page (256x256, 8 bits a texel) with the letters that change drawn over it
as polygons, in the logo's colours (its CLUT is kept): the B turned into a Be on both discs, as the Russian fan
translation did (ExclusivE, 2011), and on the PAL disc the I into an A, with the exclamation mark moved over for it.
Nothing of the pictures is stored here: only the outlines of the new letters.

  usa(page, clut) -> page       the sprites stay as they are
  pal(page, clut) -> page       needs the sprite list PAL_SPRITES (menu_text.py "logo")
  card(...) -> (rows, changed)  the same change on the pale small logos behind the load / save screen
"""
import math
from PIL import Image, ImageChops, ImageDraw, ImageFilter

SS = 8
GREEN, YELLOW, PINK = (148, 198, 57), (255, 222, 0), (239, 156, 189)
BLACK, WHITE = (8, 8, 8), (255, 255, 255)

# x, y, u, v, w, h of the two sprites the PAL title draws the logo with, once it is as wide as the USA one
PAL_SPRITES = ((4, 24, 0, 0, 256, 112), (260, 24, 8, 112, 56, 112))
PAL_OLD = ((16, 24, 8, 0, 240, 112), (256, 24, 8, 112, 48, 112))

# outlines (the middle of the black stroke), in the USA page's texels: a point, or (control point, point) for a curve
BE = [(158.8, 54.6), (184.5, 37.5), (194.5, 49.5), ((186, 52), (178, 57.5)), (181, 62.5), ((190, 58), (198, 63)),
      ((205, 68), (204.5, 76)), ((203, 92.5), (184, 93.5)), ((174, 93.5), (165, 90.8)), ((169.5, 76), (164.8, 61))]
BE_FLAG = [(158.8, 54.6), (184.5, 37.5), (194.5, 49.5), (178, 57.5)]
BE_HOLE = [(180.6, 73.4), ((184, 71.6), (187.4, 73.4)), ((188.6, 76.6), (187.2, 80)), ((184, 81.6), (180.8, 80.2)), ((179.6, 76.6), (180.6, 73.4))]
BODY = [(179, 57), (192, 49), (205, 46), (214, 46), (214, 60), (206, 73), (198, 63), (184, 62)]
A = [(226.5, 42.5), (238.5, 46.5), ((243, 68), (253.5, 87.5)), (236.5, 98.5), (230, 85.5), (220.5, 84.5), (219.5, 96), (202, 89.5), ((217, 68), (226.5, 42.5))]
A_HOLE = [(227.6, 63), (223, 75), (229.2, 76)]


def _flat(path, f):
    """the path's points, its curves in steps, through f"""
    out = []
    for p in path:
        if isinstance(p[0], tuple):
            (cx, cy), (x, y) = p
            x0, y0 = out[-1]
            for k in range(1, 13):
                t = k / 12
                out.append(((1 - t) ** 2 * x0 + 2 * t * (1 - t) * cx + t * t * x, (1 - t) ** 2 * y0 + 2 * t * (1 - t) * cy + t * t * y))
        else:
            out.append(p)
    return [f(x, y) for x, y in out]


class Sheet:
    """Picture on which the new letters are painted."""
    def __init__(self, im):
        self.im = im                                  # RGBA, alpha 0 or 255

    def mask(self, pts, grow=0.0):
        """coverage of a polygon, grown by grow texels all round (a round pen along its edge)"""
        w, h = self.im.size
        m = Image.new("L", (w * SS, h * SS), 0)
        d = ImageDraw.Draw(m)
        q = [(x * SS, y * SS) for x, y in pts]
        d.polygon(q, fill=255)
        if grow > 0:
            r = grow * SS
            d.line(q + [q[0]], fill=255, width=int(round(2 * r)))
            for x, y in q:
                d.ellipse((x - r, y - r, x + r, y + r), fill=255)
        return m.resize((w, h), Image.BOX)

    def paint(self, mask, colour):
        """colour through the mask; where nothing was, only texels at least half covered (the logo's edge is hard)"""
        base = self.im
        rgb = Image.composite(Image.new("RGB", base.size, colour), base.convert("RGB"), mask)
        hard = mask.point(lambda v: 255 if v >= 128 else 0)
        solid = base.getchannel("A")
        rgb = Image.composite(rgb, Image.new("RGB", base.size, colour), solid)
        self.im = Image.merge("RGBA", (*rgb.split(), ImageChops.lighter(solid, hard)))

    def letter(self, path, hole, colour, stroke):
        """Paints a letter with its hole and border."""
        self.paint(self.mask(path, stroke), BLACK)
        # the fill: the shape less half a stroke all round
        w, h = self.im.size
        m = Image.new("L", (w * SS, h * SS), 0)
        d = ImageDraw.Draw(m)
        q = [(x * SS, y * SS) for x, y in path]
        d.polygon(q, fill=255)
        r = stroke * SS
        d.line(q + [q[0]], fill=0, width=int(round(2 * r)))
        for x, y in q: d.ellipse((x - r, y - r, x + r, y + r), fill=0)
        self.paint(m.resize((w, h), Image.BOX), colour)
        if hole:
            self.paint(self.mask(hole, .6), BLACK)

    def rim(self, path, r):
        """Paints a white border with a black edge."""
        self.paint(self.mask(path, r + 1), BLACK)
        self.paint(self.mask(path, r), WHITE)


def _ellipses(size, boxes):
    """Mask made of ellipses."""
    m = Image.new("L", (size[0] * SS, size[1] * SS), 0)
    d = ImageDraw.Draw(m)
    for b in boxes: d.ellipse([v * SS for v in b], fill=255)
    return m.resize(size, Image.BOX).point(lambda v: 255 if v >= 128 else 0)


def _rgba(page, clut):
    """Page as RGBA with its palette."""
    im = Image.new("RGBA", (256, 256))
    im.putdata([(*clut[i][:3], 255) if clut[i][3] else (0, 0, 0, 0) for i in page[:65536]])
    return im


def _index(im, old, page, clut):
    """RGBA -> the CLUT's nearest entries; the texels that did not change keep their index"""
    cols = [(i, c[:3]) for i, c in enumerate(clut) if c[3]]
    clear = next(i for i, c in enumerate(clut) if not c[3])
    near, out = {}, bytearray(65536)
    for k, (p, q) in enumerate(zip(im.getdata(), old.getdata())):
        if p == q: out[k] = page[k]
        elif not p[3]: out[k] = clear
        else:
            c = p[:3]
            if c not in near:
                near[c] = min(cols, key=lambda ic: sum((a - b) ** 2 for a, b in zip(ic[1], c)))[0]
            out[k] = near[c]
    return bytes(out)


def _be(im, f, eyes, body):
    """the B of the sheet im turned into a Be; f maps the USA page's places to this logo's"""
    orig = im
    s = Sheet(im)
    w, h = im.size
    # the white rim over the flag: only where nothing was (and over the old rim's own dark edge there), behind the hair
    path = _flat(BE_FLAG, f)
    void, edge, hair = _void(orig, f), _edge(orig, f), _hair(orig, f)
    edge = ImageChops.multiply(edge, s.mask(path, 7.4).point(lambda v: 255 if v >= 128 else 0))
    for grow, colour, where in ((8.4, BLACK, void), (7.4, WHITE, ImageChops.lighter(void, edge))):
        s.paint(ImageChops.multiply(s.mask(path, grow), ImageChops.subtract(where, hair)), colour)
    s.paint(s.mask(_flat(body, f), 0), PINK)
    s.letter(_flat(BE, f), _flat(BE_HOLE, f), GREEN, 1.15)
    s.im.paste(orig, (0, 0), _ellipses(im.size, eyes))
    return s.im


def _void(im, f):
    """mask of the empty texels over the letters"""
    m = im.getchannel("A").point(lambda v: 255 - v)
    m.paste(0, (0, int(f(0, 60)[1]), im.size[0], im.size[1]))
    return m


def _edge(im, f):
    """mask of the rim's dark edge: the texels next to an empty one, or one further in, that are not white"""
    v = _void(im, f).filter(ImageFilter.MaxFilter(5))
    grey = im.convert("L").point(lambda v: 255 if v < 250 else 0)
    return ImageChops.subtract(ImageChops.multiply(v, grey), _void(im, f))


def _hair(im, f):
    """mask of the hair by the flag: its pink and the thin line round it"""
    w, h = im.size
    px = im.load()
    m = Image.new("L", im.size, 0)
    q = m.load()
    x0, y0 = f(183, 0); x1, y1 = f(200, 50)
    pink = lambda x, y: px[x, y][3] and px[x, y][0] > 200 and 110 < px[x, y][1] < 190 and px[x, y][2] > 140
    for y in range(0, int(y1)):
        for x in range(int(x0), int(x1)):
            if any(pink(x + a, y + b) for a in (0, 1) for b in (-1, 0, 1) if 0 <= y + b < h): q[x, y] = 255
    return m


def usa_sheet(im):
    """Paints the new letters on the American logo."""
    return _be(im, lambda x, y: (x, y), ((190.2, 31.4, 207.8, 52.4), (203, 27.4, 222, 50.6)), BODY)


def usa(page, clut):
    """American logo page with the Russian title."""
    im = _rgba(page, clut)
    return _index(usa_sheet(im), im, page, clut)


# ---- the PAL logo, on one sheet 320 texels wide (its page's places; the right sprite's follow at x + 240, y - 112)
MOVE = 24                                    # the exclamation mark, texels to the right
MARK = [(246, 45.5), ((258, 47), (267.5, 54)), ((257, 66), (252, 79.5)), (242.5, 79.5), ((241, 62), (246, 45.5))]
MARK_DOT = [(236, 92), ((236, 81), (247, 81)), ((258, 81), (258, 92)), ((258, 101), (247, 101)), ((236, 101), (236, 92))]
OLD_I = [(217, 50), (229, 48.6), (232.6, 46.6), (240, 42.4), (250, 38), (320, 38), (320, 112), (212, 112), (212, 97), (206, 97.6), (207, 90)]
BODY_PAL = BODY[:3] + [(222, 44), (231, 41), (212, 80)] + BODY[5:]


def pal_place(x, y):
    """a place of the USA logo on the PAL one, whose letters are a little larger"""
    return 171 + (x - 164.6) * 1.03, 97 + (y - 93.7) * 1.05


def pal_sheets(old):
    """(the disc's logo, the Russian one, the TM left out of both) on the sheet"""
    im = Image.new("RGBA", (320, 112), (0, 0, 0, 0))
    im.paste(old.crop((8, 0, 248, 112)), (8, 0))
    im.paste(old.crop((8, 112, 56, 224)), (248, 0))
    tm = im.crop((270, 28, 300, 48))
    im.paste((0, 0, 0, 0), (270, 28, 300, 48))
    none = Image.new("RGBA", im.size, (0, 0, 0, 0))
    f = pal_place
    # what stays: all but the I and what is right of it
    cut = Image.new("L", im.size, 0)
    ImageDraw.Draw(cut).polygon(OLD_I, fill=255)
    keep = Image.composite(none, im, cut)
    # the mark with the rim on its right
    m = Image.new("L", im.size, 0)
    ImageDraw.Draw(m).polygon([(253, 36), (320, 36), (320, 112), (241, 112), (241, 104), (232, 96), (232, 86), (240, 78), (240, 60), (243, 44), (253, 44)], fill=255)
    mark = Image.composite(im, none, m)
    # the rim of the new right half, under everything
    s = Sheet(none.copy())
    to = lambda x, y: (x + MOVE, y)
    same = lambda x, y: (x, y)
    shapes = [_flat(A, f), _flat(MARK, to), _flat(MARK_DOT, to)]
    for grow, colour in ((8.2, BLACK), (7.2, WHITE)):
        for q in shapes: s.paint(s.mask(q, grow), colour)
    s.im = Image.alpha_composite(s.im, keep)
    s.im.alpha_composite(mark, (MOVE, 0))
    s.im = _be(s.im, f, ((196.4, 30, 214, 51.4), (209.4, 25.6, 228, 49.4)), BODY_PAL)
    s.letter(_flat(A, f), _flat(A_HOLE, f), YELLOW, 1.15)
    return im, s.im, tm


def pal(page, clut):
    """European logo page with the Russian title."""
    old = _rgba(page, clut)
    _, new, tm = pal_sheets(old)
    new.alpha_composite(tm, (270 + 14, 28 - 7))
    # back into the page, the way PAL_SPRITES reads it
    out = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    out.paste(old.crop((0, 224, 256, 256)), (0, 224))
    out.paste(new.crop((8, 0, 264, 112)), (0, 0))
    out.paste(new.crop((264, 0, 320, 112)), (8, 112))
    return _index(out, old, page, clut)


# ---- the load / save screen's background: 160 texels wide, the logo at about half its size, four rows, every other one
# half a width to the side.  Scale and place of the first one on the title's sheet, measured on both discs' pictures.
CARD = {True: (0.5388, 0.5370, 2.67, 2.44, 64), False: (0.4853, 0.4865, 6.03, 1.29, 56)}      # is_pal: x scale, y scale, x, y, rows apart


def _small(im, fit, w, h, soft=0.0):
    """the sheet at the background's size: premultiplied colour and coverage, texels w x h, blurred by soft"""
    import numpy as np
    sx, sy, ox, oy = fit
    k = 4
    t = im.convert("RGBa").transform((w * k, h * k), Image.AFFINE, (1 / sx / k, 0, -ox / sx, 0, 1 / sy / k, -oy / sy), Image.BILINEAR)
    if soft: t = t.filter(ImageFilter.GaussianBlur(soft * k))
    a = np.asarray(t.resize((w, h), Image.BOX), np.float32)
    return a[..., :3], a[..., 3:] / 255


def card(back, clut, logo, logo_clut, is_pal, sheets=None):
    """back: 160 x 256 texels (8 bits each).  Where the new logo differs from the old one, at that size and in that
    picture's paler colours, every logo of the background is drawn anew.  sheets(old, is_pal) -> (before, after, parts):
    another language's logo, drawn whole (logo_hy.py); parts: (mask, (dx, dy)) of what it has from the disc's logo and
    how far that went, in the background's texels"""
    import numpy as np
    old = _rgba(logo, logo_clut)
    if sheets: before, after, parts = sheets(old, is_pal)
    elif is_pal: before, after, _ = pal_sheets(old)
    else:                                   # only the Be changes: the sheet without the mark (the page's lower half)
        after = usa_sheet(old).crop((0, 0, 256, 112))
        before = old.crop((0, 0, 256, 112))
    *fit, step = CARD[is_pal]
    pal = np.array([c[:3] for c in clut], np.float32)
    px = np.frombuffer(back, np.uint8).reshape(256, 160)
    rgb = pal[px]
    soft = .6 if sheets else 0                  # (the backgrounds' own softness, measured; a few letters show less of it)
    (c0, a0), (c1, a1) = _small(before, fit, 176, step, soft), _small(after, fit, 176, step, soft)
    ground = rgb[0, 0]
    seen = slice(0, 160 if is_pal or sheets else 120)
    x = np.concatenate([c0, a0], 2)[:, seen].reshape(-1, 4)
    q = np.linalg.lstsq(x, (rgb[:step] - ground * (1 - a0[:, :160]))[:, seen].reshape(-1, 3), rcond=None)[0]      # the paler colours
    was, now = (np.concatenate(ca, 2) @ q + ground * (1 - ca[1]) for ca in ((c0, a0), (c1, a1)))
    diff = np.abs(now - was).max(2)
    for v in (diff, now): v[:, :16] = np.where((diff[:, 160:] > 2).reshape((step, 16) + (1,) * (v.ndim - 2)), v[:, 160:], v[:, :16])
    diff, now = diff[:, :160], now[:, :160]                       # (a logo wider than the picture goes on at its other side)
    out, changed = px.copy(), np.zeros(px.shape, bool)
    for row in range(4):
        y = row * step
        if y + step > 256: break
        hit, new = np.roll(diff, 80 * (row % 2), 1) > 6, np.roll(now, 80 * (row % 2), 1)
        if sheets: hit = np.abs(new - rgb[y:y + step]).max(2) > 3        # nothing of the old logo is left
        near = ((new[:, :, None] - pal[None, None]) ** 2).sum(3).argmin(2)
        if is_pal and not sheets:           # the mark is the picture's own, moved: a copy of the disc's texels
            own = np.roll(px[y:y + step], round(MOVE * fit[0]), 1)
            at = np.roll(np.arange(160), 80 * (row % 2))
            near = np.where((np.abs(pal[own] - new).max(2) < 30) & ((at >= 143) | (at < 5)), own, near)
        for mask, (dx, dy) in parts if sheets else ():       # the moved parts are the picture's own: copies of the disc's texels
            inside = _small(Image.merge("RGBA", (mask,) * 4), fit, 160, step, soft)[1][..., 0] > .97
            own = np.roll(px[y:y + step], (dy, dx), (0, 1))
            near = np.where(np.roll(inside, 80 * (row % 2), 1), own, near)
            hit |= np.roll(inside, 80 * (row % 2), 1)
        out[y:y + step][hit] = near[hit]
        changed[y:y + step] = hit & (near != px[y:y + step])
    return out, changed


def card_rects(pages, logo, logo_clut_file, is_pal, sheets=None):
    """the pack's rects of the load and save backgrounds: pages = ((page, clut file, bytes a row), ...).  Both load to VRAM
    (128, 0); the second's rect starts a row lower, so that each has a place of its own to be asked for"""
    import gfx_es
    out = []
    for y0, (page, clut_file, stride) in enumerate(pages):
        back = b"".join(page[r * stride + 128:r * stride + 288] for r in range(256))
        new, changed = card(back, _clut(clut_file), logo, _clut(logo_clut_file), is_pal, sheets)
        assert sheets or not changed[:2].any()         # (a logo drawn whole: the first row has at most the hair's faint tip)
        y1 = int(changed.any(1).nonzero()[0].max())
        grid = [[n for t in new[y] for n in (int(t) & 15, int(t) >> 4)] for y in range(y0, y1 + 1)]
        out.append((128, y0, grid, gfx_es.page_key(back, 160, 128, 0, 0, 20, 160, 24)))
    return out


def _clut(data):
    """Colours of a palette file."""
    import struct
    return [((c & 31) * 255 // 31, (c >> 5 & 31) * 255 // 31, (c >> 10 & 31) * 255 // 31, 255 if c else 0)
            for (c,) in struct.iter_unpack("<H", data[:512])]


def rects(page, clut_file, is_pal, draw=None):
    """The pack's rects of the logo: the changed part of the page where the title loads it (VRAM (256, 0), 8 bits a
    texel: a texel is two of the pack's 4-bit ones).  draw(page, clut, is_pal) -> page: another language's logo"""
    import gfx_es
    clut = _clut(clut_file)
    new = draw(page, clut, is_pal) if draw else (pal if is_pal else usa)(page, clut)
    ch = [k for k in range(65536) if new[k] != page[k]]
    x0, y0 = 0, 0                    # from the page's corner on both discs: the place the title asks for (runtime/titlebg.c)
    x1, y1 = max(k % 256 for k in ch) | 1, max(k // 256 for k in ch)
    grid = [[n for x in range(x0, x1 + 1) for n in (new[y * 256 + x] & 15, new[y * 256 + x] >> 4)] for y in range(y0, y1 + 1)]
    return [(256 + x0 // 2, y0, grid, gfx_es.page_key(page, 256, 256, 0, 0, 60, 256, 16))]
