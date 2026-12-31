"""CARGANDO: the Spanish redraw of the NOW LOADING logo (--lang 5, port only).

Built from the user's own SYSTEM/A00900.000 (the 4bpp page NOW LOADING is cut from, 64 words x 72 rows, CLUT at
(16,71) inside it). The letters A G A N D O are cut from the original logo; the R is drawn in the same style
(supersampled 8x, palette-shaded with the shared rim rules); the C is LOADING's own G with its bar removed (top half
mirrored), scaled x1.95 and rotated 12 degrees to follow the arc, then re-shaded so its rims stay 1 px. Each letter
keeps its own dark outline + drop shadow and overlaps its neighbour by 3 px on an arch, like the original.

The result is one 144x71 block at VRAM (0,72), right under NOW LOADING in the same texture page / CLUT, unused while the
loading screen shows; drawNowLoadingSprite draws it as sprite 0 (port/fixes.txt). Needs Pillow.

That is version 1 (image_v1, kept). VERSION 2 (image_v2, the one used) keeps every letter at the logo's own pixel size:
A G A N D O cut from the logo as above (the first A recoloured plain yellow), a C and an R drawn by hand in the logo's
style (C_GRID, R_GRID: a thick red C whose inner curve follows the outer one, an R built like the logo's blue D), set on a
gentle arch, each with its dark ring + drop shadow, and the outer edge of that dark shape softened with the logo's two
browns (indices 3 and 10) as the original does. 108x34 at VRAM (0,72), drawn centred where NOW LOADING sits. No Pillow.
"""
import struct

VERSION = 2               # 1: the first CARGANDO (big C, upscaled letters); 2: letters at the logo's own size
VRAM_X, VRAM_Y = 0, 72
OUT_W1, OUT_H1 = 144, 71  # version 1
OUT_W2, OUT_H2 = 108, 34  # version 2
OUT_W, OUT_H = (OUT_W2, OUT_H2) if VERSION == 2 else (OUT_W1, OUT_H1)
PW, PH = 112, 64          # logo area of the page
BG = {0, 2, 3, 10, 11}    # transparent / outline / shadow indices of the original logo
K = 8                     # supersampling


def _letters(raw):
    """Cuts the letters out of the "loading" picture."""
    px = [[(raw[y*128+(x >> 1)] >> (4*(x & 1))) & 15 for x in range(PW)] for y in range(PH)]

    def comp(seed):
        """Connected pixels that start at a point."""
        st = [seed]; seen = {seed}
        while st:
            a, b = st.pop()
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                p = (a+dx, b+dy)
                if 0 <= p[0] < PW and 0 <= p[1] < PH and p not in seen and px[p[1]][p[0]] not in BG:
                    seen.add(p); st.append(p)
        return seen

    def auto_holes(c):
        """Holes inside a letter."""
        xs = [p[0] for p in c]; ys = [p[1] for p in c]
        x0, x1, y0, y1 = min(xs)-1, max(xs)+1, min(ys)-1, max(ys)+1
        out = {(x0, y0)}; st = [(x0, y0)]
        while st:
            a, b = st.pop()
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                p = (a+dx, b+dy)
                if x0 <= p[0] <= x1 and y0 <= p[1] <= y1 and p not in out and p not in c: out.add(p); st.append(p)
        return {(x, y) for x in range(x0, x1+1) for y in range(y0, y1+1) if (x, y) not in out and (x, y) not in c}

    def near(p, cols, rad=3):
        """Distance to the nearest pixel of some colours."""
        x, y = p; best = 99
        for yy in range(y-rad, y+rad+1):
            for xx in range(x-rad, x+rad+1):
                if 0 <= xx < PW and 0 <= yy < PH and px[yy][xx] in cols: best = min(best, abs(xx-x)+abs(yy-y))
        return best

    def grab(seed, keep=None):
        """Cuts out one letter."""
        c = comp(seed)
        if keep: c = {p for p in c if keep(p)}
        allp = c | auto_holes(c)
        x0 = min(p[0] for p in allp); y0 = min(p[1] for p in allp)
        return {(x-x0, y-y0): (px[y][x] if (x, y) in c else 2) for (x, y) in allp}

    return {
        'O': grab((32, 45)),
        'A': grab((48, 45), lambda p: near(p, {6, 15}) <= near(p, {7, 14})),
        'D': grab((60, 45), lambda p: near(p, {7, 14}) < near(p, {6, 15})),
        'N': grab((80, 45)),
        'G': grab((93, 47)),
        'NC': grab((36, 9)), 'OC': grab((51, 14)), 'I': grab((70, 36)), 'L': grab((15, 42)), 'W': grab((58, 12)),
    }


def _shade(m, fill, shd):
    """Recolours a letter with a fill and a shadow."""
    cols = {}
    for v in m.values(): cols[v] = cols.get(v, 0) + 1
    old = sorted((c for c in cols if c not in (2, 9)), key=lambda c: -cols[c])
    mp = {old[0]: fill}
    for c in old[1:]: mp[c] = shd
    return {p: mp.get(v, v) for p, v in m.items()}


# Scales a list of points.
def _P(*pts): return [(x*K, y*K) for x, y in pts]


def _bez(p0, p1, p2, n=12):
    """Points of a Bezier curve."""
    return [((1-t)**2*p0[0]+2*(1-t)*t*p1[0]+t*t*p2[0], (1-t)**2*p0[1]+2*(1-t)*t*p1[1]+t*t*p2[1])
            for t in [i/n for i in range(n+1)]]


def _ss_mask(draw_fn, w, h, shear=0.0):
    """Draws a shape at a large size and reduces it."""
    from PIL import Image, ImageDraw
    im = Image.new('L', (w*K, h*K), 0); draw_fn(ImageDraw.Draw(im))
    if shear: im = im.transform(im.size, Image.AFFINE, (1, shear, -shear*h*K, 0, 1, 0), Image.BICUBIC)
    sm = im.resize((w, h), Image.BOX)
    return {(x, y) for y in range(h) for x in range(w) if sm.getpixel((x, y)) >= 128}


def _colour(body, holes, fill, shd):
    """Colours a shape."""
    m = {}
    for (x, y) in body:
        n4 = [(x+1, y), (x-1, y), (x, y+1), (x, y-1)]
        if any(q not in body and q not in holes for q in n4): m[(x, y)] = 9
        elif any(q in holes for q in n4): m[(x, y)] = shd
        elif (x+1, y) in body and (x+2, y) not in body and (x+2, y) not in holes: m[(x, y)] = shd
        else: m[(x, y)] = fill
    for p in holes: m[p] = 2
    return m


def _despike(body):
    """Removes loose pixels from a shape's edge."""
    for _ in range(2):
        body = {p for p in body if sum((p[0]+a, p[1]+b) in body for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 2}
    return body


def _upscale(m, sc):
    """supersampled scale of a letter: smooth silhouette, colours sampled from the source"""
    from PIL import Image, ImageFilter
    W0 = max(x for x, y in m)+1; H0 = max(y for x, y in m)+1
    im = Image.new('L', (W0*8, H0*8), 0); px = im.load()
    for (x, y) in m:
        for i in range(8):
            for j in range(8): px[x*8+i, y*8+j] = 255
    W1, H1 = round(W0*sc), round(H0*sc)
    sm = im.filter(ImageFilter.GaussianBlur(5)).resize((W1, H1), Image.BOX)
    out = {}
    for y in range(H1):
        for x in range(W1):
            if sm.getpixel((x, y)) >= 128:
                sx, sy = min(W0-1, int((x+0.5)/sc)), min(H0-1, int((y+0.5)/sc))
                v = m.get((sx, sy))
                if v is None:
                    v = min(m.items(), key=lambda kv: (kv[0][0]-sx)**2+(kv[0][1]-sy)**2)[1]
                out[(x, y)] = v
    return out


def _rot_mask(pts, deg, k=8):
    """Rotates a shape."""
    from PIL import Image, ImageDraw
    W0 = max(x for x, y in pts)+1; H0 = max(y for x, y in pts)+1
    im = Image.new('L', (W0*k, H0*k), 0); d = ImageDraw.Draw(im)
    for x, y in pts: d.rectangle((x*k, y*k, x*k+k-1, y*k+k-1), 255)
    im = im.rotate(deg, Image.BICUBIC, expand=True)
    W1, H1 = im.width//k, im.height//k; sm = im.resize((W1, H1), Image.BOX)
    out = {(x, y) for y in range(H1) for x in range(W1) if sm.getpixel((x, y)) >= 128}
    x0 = min(x for x, y in out); y0 = min(y for x, y in out)
    return {(x-x0, y-y0) for x, y in out}


def _orange_streak(m):
    """Adds the orange streak of the original letters."""
    for (x, y), v in list(m.items()):
        if v == 8 and m.get((x-1, y)) == 9: m[(x, y)] = 12
    return m


def _big_c(G):
    """Builds the big C from the G."""
    top = {(x, y): v for (x, y), v in G.items() if y <= 8}
    c = dict(top); c.update({(x, 17-y): v for (x, y), v in top.items()})
    c = {p: {6: 8, 15: 12}.get(v, v) for p, v in c.items()}
    c = _upscale(c, 1.95)
    return _orange_streak(_colour(_despike(_rot_mask(set(c), 12)), set(), 8, 12))


def _big_r():
    """Builds the big R."""
    def draw(d):
        """Draws the R's outline."""
        d.rectangle(_P((1, 0.5), (6.5, 20)), 255)
        d.rounded_rectangle(_P((1, 0.3), (15.5, 12.2)), radius=5.8*K, fill=255)
        d.polygon(_P(*(_bez((6.5, 10), (11.5, 12), (16.5, 20)) + _bez((11.3, 20), (8.8, 14.6), (6.5, 14)))), 255)

    # Draws the R's hole.
    def hole(d): d.rounded_rectangle(_P((6.3, 4), (11, 8.5)), radius=1.9*K, fill=255)
    body = _ss_mask(draw, 18, 21, shear=-0.12); hh = _ss_mask(hole, 18, 21, shear=-0.12)
    body = _despike(body - hh); hh = {p for p in hh if p not in body}
    r = _colour(body, hh, 7, 14); x0 = min(p[0] for p in r)
    return {(x-x0, y): v for (x, y), v in r.items()}


def _render(items, w, h, sh=3):
    """each letter with its own dark ring + drop shadow, composited back to front"""
    can = {}
    for m, ox, oy in items:
        for (x, y) in m:
            for k in range(sh+1):
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        can[(ox+x+dx-(k+1)//3, oy+y+dy+k)] = 2
        for (x, y), v in m.items(): can[(ox+x, oy+y)] = v
    return [[can.get((x, y), 0) for x in range(w)] for y in range(h)]


def image_v1(raw):
    """version 1: the 144x71 grid of palette indices"""
    L = _letters(raw)
    A1 = _upscale(_shade(L['A'], 5, 4), 1.18)
    A2 = _shade(L['A'], 1, 9)
    row = [_big_c(L['G']), A1, _big_r(), L['G'], A2, L['N'], L['D'], L['O']]
    base = [-14, 1, 1, 3, 4, 3, 6, 6]
    arc = [16, 7, 2, 0, 0, 2, 7, 16]
    gap = -3
    wd = lambda m: max(p[0] for p in m) + 1
    x = (OUT_W1 - (sum(wd(m) for m in row) + gap*7))//2; its = []
    for m, b, a in zip(row, base, arc):
        its.append((m, x, 12 + b + a)); x += wd(m) + gap
    return _render(its[::-1], OUT_W1, OUT_H1)


# version 2: the C and the R drawn by hand (palette indices of the logo's CLUT, '.' = empty)
C_GRID = [
    "......999999........",
    "....99c8888c999.....",
    "...9c88888888889....",
    "..9c8888888888889...",
    "..9888888888888889..",
    ".9c888888888888889..",
    ".9888888c99988889...",
    "9c8888889...9889....",
    "98888889.....99.....",
    "9888889.............",
    "9888889.............",
    "9888889.............",
    "9888889.............",
    "9888889.............",
    "98888889............",
    ".9888889......99....",
    ".98888889....9c89...",
    "..988888c9999c8889..",
    "..988888888888888c99",
    "...98888888888888889",
    "....988888888888889.",
    ".....9888888888889..",
    "......99888888c99...",
    "........9999999.....",
]
R_GRID = [
    "9999999.........",
    "977777e99.......",
    "97777777e9......",
    "977777777e9.....",
    "9777222777e9....",
    "9777222777e9....",
    "9777222777e9....",
    "97777777e99.....",
    "977777777e99....",
    "977777977777e9..",
    "97779.97777777e9",
    "97779..9777777e9",
    "97779...9777779.",
    "97779....97779..",
    "97779.....999...",
    "99999...........",
]


def _grid(rows):
    """Builds a letter from rows of characters."""
    return {(x, y): int(c, 16) for y, r in enumerate(rows) for x, c in enumerate(r) if c != '.'}


def _soften(g):
    """the outer edge of the dark ring / shadow in the logo's two lighter browns: a dark pixel with 2 or fewer filled
    4-neighbours becomes 3, one with 3 whose lower neighbour is empty becomes 10"""
    H = len(g); W = len(g[0]); out = [r[:] for r in g]
    at = lambda x, y: g[y][x] if 0 <= x < W and 0 <= y < H else 0
    for y in range(H):
        for x in range(W):
            if g[y][x] != 2: continue
            n = sum(at(x+a, y+b) != 0 for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if n <= 2: out[y][x] = 3
            elif n == 3 and at(x, y+1) == 0: out[y][x] = 10
    return out


# the other letters the PAL languages need, in the logo's style: 9 = white rim, F = fill, S = shade (the letter's colour
# family, FAM), 2 = a dark hole
GRIDS = {
    'E': ["99999999999",
          "9FFFFFFFFS9",
          "9FFFFFFFFS9",
          "9FFFS999999",
          "9FFFS9.....",
          "9FFFS9999..",
          "9FFFFFFFS9.",
          "9FFFFFFFS9.",
          "9FFFS9999..",
          "9FFFS9.....",
          "9FFFS999999",
          "9FFFFFFFFS9",
          "9FFFFFFFFS9",
          "99999999999"],
    'T': ["9999999999999", "9FFFFFFFFFFS9", "9FFFFFFFFFFS9", "99999FFFS9999"] + ["....9FFFS9..."] * 9 + ["....99999...."],
    'H': ["999999.999999",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS999FFFS9",
          "9FFFFFFFFFFS9",
          "9FFFFFFFFFFS9",
          "9FFFS999FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "999999.999999"],
    'M': ["999999...999999",
          "9FFFS99.99FFFS9",
          "9FFFFS999FFFFS9",
          "9FFFFFS9FFFFFS9",
          "9FFFFFFFFFFFFS9",
          "9FFFS9FFF9FFFS9",
          "9FFFS99F99FFFS9",
          "9FFFS9.9.9FFFS9",
          "9FFFS9...9FFFS9",
          "9FFFS9...9FFFS9",
          "9FFFS9...9FFFS9",
          "9FFFS9...9FFFS9",
          "9FFFS9...9FFFS9",
          "999999...999999"],
    'S': [".9999999999",
          "9FFFFFFFFS9",
          "9FFFFFFFFS9",
          "9FFFS999999",
          "9FFFS9.....",
          "9FFFS9999..",
          "9FFFFFFFS9.",
          ".9FFFFFFFS9",
          "..9999FFFS9",
          ".....9FFFS9",
          "999999FFFS9",
          "9FFFFFFFFS9",
          "9FFFFFFFS9.",
          "999999999.."],
    'c': ["..999999999",
          ".9FFFFFFFS9",
          "9FFFFFFFFS9",
          "9FFFS99999.",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS99999.",
          "9FFFFFFFFS9",
          ".9FFFFFFFS9",
          "..999999999"],
    'L': ["999999.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS999999",
          "9FFFFFFFFS9",
          "9FFFFFFFFS9",
          "99999999999"],
    'I': ["999999"] + ["9FFFS9"] * 12 + ["999999"],
    'Æ': ["..99999999999999",
          ".9FFFFFFFFFFFFS9",
          "9FFFFFFFFFFFFFS9",
          "9FFFS22FFFS99999",
          "9FFFS22FFFS9....",
          "9FFFS22FFFS9999.",
          "9FFFFFFFFFFFFS9.",
          "9FFFFFFFFFFFFS9.",
          "9FFFS99FFFS9999.",
          "9FFFS99FFFS9....",
          "9FFFS99FFFS99999",
          "9FFFS99FFFFFFFS9",
          "9FFFS99FFFFFFFS9",
          "9999999999999999"],
    'B': ["9999999999.",
          "9FFFFFFFS9.",
          "9FFFFFFFFS9",
          "9FFFS22FFS9",
          "9FFFS22FFS9",
          "9FFFFFFFS9.",
          "9FFFFFFFS9.",
          "9FFFS22FFS9",
          "9FFFS22FFS9",
          "9FFFS22FFS9",
          "9FFFS22FFS9",
          "9FFFFFFFFS9",
          "9FFFFFFFS9.",
          "9999999999."],
    'F': ["99999999999",
          "9FFFFFFFFS9",
          "9FFFFFFFFS9",
          "9FFFS999999",
          "9FFFS9.....",
          "9FFFS9999..",
          "9FFFFFFFS9.",
          "9FFFFFFFS9.",
          "9FFFS9999..",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "999999....."],
    'J': [".....999999",
          ".....9FFFS9",
          ".....9FFFS9",
          ".....9FFFS9",
          ".....9FFFS9",
          ".....9FFFS9",
          ".....9FFFS9",
          ".....9FFFS9",
          ".....9FFFS9",
          "99999FFFFS9",
          "9FFS9FFFFS9",
          "9FFFFFFFFS9",
          ".9FFFFFFS9.",
          "..9999999.."],
    'K': ["999999.99999",
          "9FFFS9.9FFS9",
          "9FFFS99FFS9.",
          "9FFFS9FFS9..",
          "9FFFSFFS9...",
          "9FFFFFS9....",
          "9FFFFFS9....",
          "9FFFSFFS9...",
          "9FFFS9FFS9..",
          "9FFFS99FFS9.",
          "9FFFS9.9FFS9",
          "9FFFS9.9FFS9",
          "9FFFS9..9FS9",
          "999999..9999"],
    'P': ["9999999999.",
          "9FFFFFFFS9.",
          "9FFFFFFFFS9",
          "9FFFS22FFS9",
          "9FFFS22FFS9",
          "9FFFS22FFS9",
          "9FFFFFFFFS9",
          "9FFFFFFFS9.",
          "9FFFS9999..",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "9FFFS9.....",
          "999999....."],
    'Q': ["..99999999..",
          ".9FFFFFFFS9.",
          "9FFFFFFFFFS9",
          "9FFFS22FFFS9",
          "9FFFS22FFFS9",
          "9FFFS22FFFS9",
          "9FFFS22FFFS9",
          "9FFFS22FFFS9",
          "9FFFS22FFFS9",
          "9FFFS9FFFFS9",
          "9FFFFFFFFFS9",
          ".9FFFFFFFFS9",
          "..999999FFS9",
          "........9999"],
    'U': ["999999.999999",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS999FFFS9",
          "9FFFFFFFFFFS9",
          ".9FFFFFFFFS9.",
          "..9FFFFFFS9..",
          "...9999999..."],
    'V': ["999999.999999",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          ".9FFS9.9FFS9.",
          ".9FFFS99FFS9.",
          "..9FFS99FS9..",
          "..9FFFSFFS9..",
          "...9FFFFS9...",
          "...9FFFFS9...",
          "....9FFS9....",
          ".....999....."],
    'X': ["999999.999999",
          "9FFFS9.9FFFS9",
          ".9FFFS99FFS9.",
          "..9FFFSFFS9..",
          "...9FFFFS9...",
          "...9FFFFS9...",
          "...9FFFFS9...",
          "...9FFFFS9...",
          "..9FFFSFFS9..",
          ".9FFFS99FFS9.",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          "999999.999999"],
    'Y': ["999999.999999",
          "9FFFS9.9FFFS9",
          "9FFFS9.9FFFS9",
          ".9FFFS99FFS9.",
          "..9FFFSFFS9..",
          "...9FFFFS9...",
          "....9FFS9....",
          "....9FFS9....",
          "....9FFS9....",
          "....9FFS9....",
          "....9FFS9....",
          "....9FFS9....",
          "....9FFS9....",
          "....99999...."],
    'Z': ["999999999999",
          "9FFFFFFFFFS9",
          "9FFFFFFFFFS9",
          "99999999FFS9",
          "......9FFS9.",
          ".....9FFS9..",
          "....9FFS9...",
          "...9FFS9....",
          "..9FFS9.....",
          ".9FFS9......",
          "9FFS99999999",
          "9FFFFFFFFFS9",
          "9FFFFFFFFFS9",
          "999999999999"],
    'dots': [".99..99.", "9FS99FS9", "9SS99SS9", ".99..99."],
}
FAM = {'red': (8, 12), 'yellow': (5, 5), 'orange': (4, 11), 'green': (6, 15), 'blue': (7, 14), 'pink': (1, 1)}   # fill, second tone: the tone only recolours a cut letter that already has two; drawn letters are one colour

# The other languages' words, letter by letter: (letter, colour family or None, turn in degrees (positive =
# clockwise), dx, dy).
#   cut from the disc (a '<' after the name mirrors it): A D G N (small n) O (CARGANDO's), NC (NOW's capital N), OC (NOW's O), I L W (LOADING's);
#   'C' the big C (C_GRID), 'c' the same C smaller, 'R' R_GRID; the others are LGRIDS, drawn with the R's stroke.
#   a '^' before the name puts the letter over the word (centred, moved dx; dy = how far its foot dips into it), behind it.
#   colour None keeps the letter's own colours; two letters side by side never share a colour (_fix_colours).
#   The words are the disc's own (the memory card's "loading data" messages).
WORDS = {
    1: [('C', None, 0, 0, 0), ('H', 'yellow', -11, 0, 0), ('A', None, 0, 0, 0), ('R', None, 0, 0, 0), ('G', None, 0, 0, 0),
        ('E', 'pink', 6, 0, 0), ('M', 'orange', 0, 0, 0), ('E', 'red', 6, 0, 0), ('N', None, 0, 0, 0),
        ('T', 'blue', 12, -1, 0)],                                                               # CHARGEMENT
    2: [('L', None, 0, 0, -1), ('A', None, 0, 0, 0), ('D', None, 0, 0, 0), ('E', 'red', 9, 1, 0), ('N', None, 0, 0, 0)],   # LADEN
    3: [('C', None, 0, 0, 0), ('A', 'yellow', 0, 0, 0), ('R', None, 0, 0, 0), ('I', 'orange', -20, 1, 0), ('c', 'green', 0, 1, 0),
        ('A', 'blue', 0, 2, 0), ('M', 'pink', 0, 1, 0), ('E', 'red', 7, 0, 0), ('N', None, 0, 0, 0),
        ('T', 'blue', 9, 0, 0), ('OC', None, 0, 0, 0)],                                          # CARICAMENTO
    6: [('^A', 'pink', -8, 0, -3), ('C', None, 0, 0, 0), ('A', 'yellow', 0, 0, 0),
        ('R', None, -7, 0, 0), ('R', 'green', 4, 0, 0), ('E', 'orange', -6, 0, 0), ('G', None, 0, 0, 0),
        ('A', 'yellow', 0, 0, -2), ('R', 'red', 8, 0, -3)],                                      # A CARREGAR
    7: [('H', 'red', -18, 0, 0), ('Ä', 'green', 0, -2, 0), ('M', 'yellow', 0, 0, 0), ('T', 'blue', 12, 1, 0),
        ('A', 'pink', 0, 0, 0), ('R', 'orange', 6, 0, 0)],                                       # HÄMTAR
    8: [('I<', None, 0, 0, 0), ('n', 'red', -27, 0, 2), ('D', None, 0, 1, 0), ('L', 'pink', 9, 0, 0), ('Æ', 'green', 10, 0, 0),
        ('S', 'orange', 6, 2, 0), ('E', 'yellow', 8, 0, 0), ('R', None, 0, 0, 0)],                 # INDLÆSER
}

WORDS[4] = WORDS[2]      # Dutch: LADEN too (a Dutch player's advice: better than the disc's "Inladen"), set like the German one

# letters drawn with the R's stroke (R_GRID: 9 white rim, F fill, S shade on the right, 2 the holes), or given as a
# silhouette ('#') that _colour shades the same way
LGRIDS = {
    'E': ["###########"] * 4 + ["#####......"] * 2 + ["#########.."] * 4 + ["#####......"] * 2 + ["###########"] * 4,
    'T': ["##############"] * 5 + ["....#####....."] * 10,
    'H': ["99999...99999"] + ["9FFS9...9FFS9"] * 4 + ["9FFS99999FFS9", "9FFFFFFFFFFS9", "9FFFFFFFFFFS9", "9FFS99999FFS9"]
         + ["9FFS9...9FFS9"] * 4 + ["99999...99999"],
    'M': ["####.....####", "#####...#####", "######.######", "#############", "#############", "####.###.####",
          "####..#..####"] + ["####.....####"] * 8,
}
FAMS = ['red', 'yellow', 'orange', 'green', 'blue', 'pink']
FAM_OF = {8: 'red', 5: 'yellow', 4: 'orange', 6: 'green', 7: 'blue', 1: 'pink'}


def _arch(n):
    """the arch of n letters: the Spanish one (11, 6, 2, 0, 0, 2, 6, 11) for 8, the same curve for any n"""
    if n == 8: return [11, 6, 2, 0, 0, 2, 6, 11]
    c = (n - 1) / 2; top = min(11, 11 * (n - 1) / 7)        # a short word bends less (the same curvature)
    return [int(top * (i - c) ** 2 / (c * c) + 0.5) if c else 0 for i in range(n)]


def _fill(rows, fam):
    """Colours a letter drawn with characters."""
    f, s = FAM[fam]
    return {(x, y): (f if ch == 'F' else s if ch == 'S' else int(ch, 16)) for y, r in enumerate(rows)
            for x, ch in enumerate(r) if ch != '.'}


def _norm(m):
    """Moves a letter to position 0, 0."""
    x0 = min(p[0] for p in m); y0 = min(p[1] for p in m)
    return {(x-x0, y-y0): v for (x, y), v in m.items()}


def _turn(m, deg, fam=None, shade=True):
    """a letter turned deg degrees (positive = clockwise) as two shears: every row slides sideways by a whole number of
    pixels, then every column up or down, so each stroke keeps its exact width and its edges step evenly (no stray
    pixels); then it is shaded again in its colour family (white rim, fill, shade)"""
    if not deg: return m
    import math
    fam = fam or _family(m) or 'yellow'
    t = math.tan(math.radians(deg)); sn = math.sin(math.radians(deg))
    H = max(y for x, y in m) + 1; W = max(x for x, y in m) + 1
    rows = {(x + int(round((H / 2 - y) * t)), y): v for (x, y), v in m.items()}
    W2 = max(x for x, y in rows) + 1; x0 = min(x for x, y in rows)
    cols = {(x, y + int(round((x - (x0 + W2) / 2) * sn))): v for (x, y), v in rows.items()}
    body = _despike({p for p, v in cols.items() if v != 2}); holes = {p for p, v in cols.items() if v == 2} - body
    return _norm(_colour(body, holes, FAM[fam][0], FAM[fam][0]))


def _turn_px(m, deg):
    """a cut letter turned deg degrees with its own pixels (4x supersampled, majority colour): its inner rims and
    highlights stay, which re-shading a silhouette would lose"""
    import math
    a = math.radians(deg); ca, sa = math.cos(a), math.sin(a)
    W = max(x for x, y in m) + 1; H = max(y for x, y in m) + 1; cx, cy = W / 2, H / 2
    R = int(max(W, H) * 0.8) + 2; out = {}
    for y in range(-R, R + int(cy) + 2):
        for x in range(-R, R + int(cx) + 2):
            votes = {}
            for i in range(4):
                for j in range(4):
                    px, py = x + (i + .5) / 4 - cx, y + (j + .5) / 4 - cy
                    v = m.get((int(math.floor(px * ca + py * sa + cx)), int(math.floor(-px * sa + py * ca + cy))))
                    if v is not None: votes[v] = votes.get(v, 0) + 1
            if sum(votes.values()) >= 8: out[(x, y)] = max(votes, key=lambda k: (votes[k], -k))
    return _norm(out)


def _family(m):
    """Colour family of a letter."""
    cnt = {}
    for v in m.values():
        if v in FAM_OF: cnt[v] = cnt.get(v, 0) + 1
    return FAM_OF[max(cnt, key=cnt.get)] if cnt else None


# M: four slanted strokes (left leg, the two diagonals of its V, right leg) as polygons in pixels, drawn 8x and reduced
M_POLY = [[(2, 0), (6.5, 0), (4.5, 13), (0, 13)], [(2.5, 0), (6.5, 0), (10.5, 11), (7.5, 12)],
          [(12, 1), (16, 1), (10.5, 12), (7.5, 11)], [(12, 1), (16.5, 1), (18.5, 14), (14, 14)]]


# E: cut paper. Its stem and three arms as four-sided shapes in pixels (the arms widen towards their tips, nothing is
# quite parallel); drawn 8x already turned, then reduced; one colour (no shade: flecks at three arm tips read as dirt)
E_POLY = [[(0, 0), (5.2, 0), (4.6, 17), (0.4, 17)], [(0, 0), (11, -.6), (11.4, 4.6), (0, 3.6)],
          [(0, 6.6), (9, 6), (9.2, 10.6), (0, 10.2)], [(0.3, 13.2), (11.2, 12.4), (11.6, 17.4), (0.4, 17)]]


# Æ: cut paper like the E: the A's slanted leg and crossbar, then the E (its stem is the A's right leg)
AE_POLY = [[(-2.2, 17), (2.4, 17), (9, 0), (5, 0)], [(9.6, 0), (14.2, 0), (13.8, 17), (10, 17)],
           [(5, 0), (20, -.6), (20.4, 4.6), (4.6, 3.8)], [(1.2, 9), (10, 9), (10, 12.4), (0.2, 12.4)],
           [(13.4, 6.6), (18.2, 6.1), (18.4, 10.5), (13.4, 10.2)], [(13.4, 13.2), (20.2, 12.4), (20.6, 17.4), (13.4, 17)]]
# S: one thick curved stroke (two arcs, drawn 8x with round joints and square ends), in pixels: centre, radius, the
# angles it runs between (degrees, y down), then the stroke's width
S_ARCS = [((6, 4.6), 3.5, -20, -270), ((6, 11.6), 3.5, -90, 160)]
S_WIDTH = 4.4


def _s_letter(deg, fam):
    """Draws an S."""
    from PIL import Image, ImageDraw
    import math
    k = 8; W, H = 30, 34; ox, oy = 8, 8
    a = math.radians(deg); ca, sa = math.cos(a), math.sin(a); cx, cy = 6, 8.1
    pts = []
    for (ax, ay), r, a0, a1 in S_ARCS:
        n = 40
        for i in range(n + 1):
            t = math.radians(a0 + (a1 - a0) * i / n)
            pts.append((ax + r * math.cos(t), ay + r * math.sin(t)))
    tf = lambda p: (((p[0]-cx)*ca - (p[1]-cy)*sa + cx + ox) * k, ((p[0]-cx)*sa + (p[1]-cy)*ca + cy + oy) * k)
    q = [tf(p) for p in pts]; R = S_WIDTH * k / 2
    im = Image.new('L', (W*k, H*k)); d = ImageDraw.Draw(im)
    for x, y in q: d.ellipse((x-R, y-R, x+R, y+R), fill=255)
    for e, f in ((q[0], q[3]), (q[-1], q[-4])):          # square ends: what lies beyond each end is cut away
        dd = math.dist(e, f) or 1; ux, uy = (e[0]-f[0])/dd, (e[1]-f[1])/dd; B = R * 1.6
        d.polygon([(e[0]-uy*B, e[1]+ux*B), (e[0]+uy*B, e[1]-ux*B), (e[0]+uy*B+ux*B, e[1]-ux*B+uy*B),
                   (e[0]-uy*B+ux*B, e[1]+ux*B+uy*B)], fill=0)
    sm = im.resize((W, H), Image.BOX)
    body = _despike({(x, y) for y in range(H) for x in range(W) if sm.getpixel((x, y)) >= 128})
    f = FAM[fam][0]
    return _norm(_colour(body, set(), f, f))


# N drawn (for where the disc's N must lean the other way): two stems and the diagonal, the stems a little tapered
N_POLY = [[(1.4, 0), (5, 0), (6.4, 15.4), (-2.4, 15.4)], [(1.4, 0), (5.4, 0), (19.4, 15.4), (10.2, 15.4)],
          [(11.8, 0), (21.2, 0), (19.4, 15.4), (15.2, 15.4)]]     # square corners; each leg flares towards its free end (like the top of the disc's L), the diagonal thickens downwards


def _poly_letter(polys, deg, fam, shade=True):
    """Draws a letter from polygons."""
    from PIL import Image, ImageDraw
    import math
    k = 8; a = math.radians(deg); ca, sa = math.cos(a), math.sin(a)
    xs = [x for p in polys for x, y in p]; ys = [y for p in polys for x, y in p]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2
    W = int(max(xs) - min(xs)) + 14; H = int(max(ys) - min(ys)) + 14
    im = Image.new('L', (W*k, H*k)); d = ImageDraw.Draw(im)
    for p in polys:
        d.polygon([(((x-cx)*ca - (y-cy)*sa + W/2) * k, ((x-cx)*sa + (y-cy)*ca + H/2) * k) for x, y in p], fill=255)
    sm = im.resize((W, H), Image.BOX)
    body = _despike({(x, y) for y in range(H) for x in range(W) if sm.getpixel((x, y)) >= 128})
    out = set(); st = [(0, 0)]                     # what the border reaches is outside; the rest of the empties are holes
    while st:
        p = st.pop()
        if p in out or p in body or not (0 <= p[0] < W and 0 <= p[1] < H): continue
        out.add(p); st += [(p[0]+1, p[1]), (p[0]-1, p[1]), (p[0], p[1]+1), (p[0], p[1]-1)]
    holes = {(x, y) for y in range(H) for x in range(W) if (x, y) not in body and (x, y) not in out}
    f, sh = FAM[fam]
    return _norm(_colour(body, holes, f, f))


def _m_from_n(L, fam):
    """M in the hand of the disc's N: leaning legs of the N's width, a V that stops above the feet, the right side one
    pixel lower than the left (so it dances without being turned)"""
    from PIL import Image, ImageDraw
    W, H, k = 20, 17, 8
    im = Image.new('L', (W*k, H*k)); d = ImageDraw.Draw(im)
    for p in M_POLY: d.polygon([(x*k, y*k) for x, y in p], fill=255)
    sm = im.resize((W, H), Image.BOX)
    body = {(x, y) for y in range(H) for x in range(W) if sm.getpixel((x, y)) >= 128}
    return _norm(_colour(_despike(body), set(), FAM[fam][0], FAM[fam][0]))


def _small_c(fam):
    """the big C (C_GRID) at 70 %: its silhouette scaled (supersampled), shaded again in fam"""
    from PIL import Image
    big = _grid(C_GRID); W = max(x for x, y in big) + 1; H = max(y for x, y in big) + 1; k = 8
    im = Image.new('L', (W*k, H*k)); p = im.load()
    for (x, y) in big:
        for i in range(k):
            for j in range(k): p[x*k+i, y*k+j] = 255
    w1, h1 = round(W * .7), round(H * .7)
    sm = im.resize((w1, h1), Image.BOX)
    body = _despike({(x, y) for y in range(h1) for x in range(w1) if sm.getpixel((x, y)) >= 110})
    return _colour(body, set(), FAM[fam][0], FAM[fam][0])


def _ae(L):
    """Æ: the approved A with the E's three arms grown from its right leg"""
    a = L['A']; wa = max(p[0] for p in a) + 1; ha = max(p[1] for p in a) + 1
    fam = _family(a) or 'green'
    arms = _colour({(x, y) for y, r in enumerate(LGRIDS['E']) for x, k in enumerate(r[3:]) if k == '#'}, set(), FAM[fam][0], FAM[fam][0])
    he = max(p[1] for p in arms) + 1
    m = {(x + wa - 5, y + ha - he): v for (x, y), v in arms.items()}
    for p, v in a.items():
        if v != 2 or p not in m: m[p] = v
    return m


def _a_dots(L, fam=None):
    """Ä: the cut A with the two rimmed dots (GRIDS 'dots', blue) over its left side, the right one a pixel higher"""
    a = L['A']
    if fam and fam != _family(a): a = _shade(a, *FAM[fam])
    d = _fill(GRIDS['dots'], 'blue')
    m = {(x + 2, y + 6): v for (x, y), v in a.items()}
    m.update({(x, y + (1 if x < 4 else 0)): v for (x, y), v in d.items()})
    return m


def _fix_colours(items):
    """no two neighbours of the same colour family: the second one is re-shaded to the first free family"""
    prev = None
    for i, it in enumerate(items):
        if it is None: prev = None; continue
        f = _family(it[0])
        nxt = _family(items[i+1][0]) if i + 1 < len(items) and items[i+1] is not None else None
        if f and f == prev:
            new = next(x for x in FAMS if x not in (prev, nxt))
            items[i] = (_shade(it[0], *FAM[new]),) + it[1:]; f = new
        prev = f
    return items


def _word(L, lang):
    """[(map, extra gap before it, own y offset or None, dx)] for WORDS[lang]"""
    out = []; gap = 0; over = []
    for ch, col, rot, dx, dy in WORDS[lang]:
        if ch == ' ': gap += 6; continue
        up = ch.startswith('^'); ch = ch.lstrip('^')
        if ch == 'C': m = _grid(C_GRID)
        elif ch == 'c': m = _small_c(col or 'red'); col = None
        elif ch == 'R': m = _grid(R_GRID)
        elif ch == 'M': m = _m_from_n(L, col or 'orange'); col = None
        elif ch == 'n': m = _poly_letter([[(x * .82, y) for x, y in p] for p in N_POLY], rot, col or 'orange', shade=False); col = None; rot = 0
        elif ch == 'E': m = _poly_letter([[(x, y * .93) for x, y in p] for p in E_POLY], rot, col or 'red', shade=False); col = None; rot = 0
        elif ch in LGRIDS and any('#' in r for r in LGRIDS[ch]):    # a silhouette: rim, fill and shade computed
            f = FAM[col or 'yellow'][0]
            m = _colour({(x, y) for y, r in enumerate(LGRIDS[ch]) for x, k in enumerate(r) if k == '#'}, set(), f, f)
            col = None
        elif ch in LGRIDS:                           # one colour: the grid's shade pixels take the fill
            f = FAM[col or 'yellow'][0]
            m = {p: (f if v == FAM[col or 'yellow'][1] and v != 9 else v) for p, v in _fill(LGRIDS[ch], col or 'yellow').items()}
            col = None
        elif ch == 'Ä': m = _a_dots(L, col); col = None
        elif ch == 'S': m = _s_letter(rot, col or 'red'); col = None; rot = 0
        elif ch == 'Æ': m = _poly_letter([[(x, y * .93) for x, y in p] for p in AE_POLY], rot, col or 'green'); col = None; rot = 0
        elif ch.endswith('<'):                       # a cut letter mirrored (it leans the other way)
            m = L[ch[:-1]]; w = max(p[0] for p in m)
            m = {(w - x, y): v for (x, y), v in m.items()}
        else: m = L[ch]
        if col: m = _shade(m, *FAM[col])
        if rot and ch.rstrip('<') in L and not col: m = _turn_px(m, rot)       # a cut letter in its own colours
        else: m = _turn(m, rot, col if col in FAM else None)                    # anything else: clean silhouette, one colour
        if up: over.append((m, dx, dy)); continue          # a second line over the word (like NOW over LOADING)
        out.append((m, gap, (-7 if ch == 'C' and not out else None), dx, dy)); gap = 0
    fixed = _fix_colours([(m, g, d, dx, dy) for m, g, d, dx, dy in out])
    return fixed, over


def image_v2(raw, lang=5):
    """version 2: the grid of palette indices (108x34 for Spanish)"""
    L = _letters(raw)
    if lang == 5:
        over = []
        items = [(m, 0, -7 if i == 0 else None, 0, 0) for i, m in enumerate(
            [_grid(C_GRID), {p: (5 if v in (6, 15) else v) for p, v in L['A'].items()}, _grid(R_GRID), L['G'],
             _shade(L['A'], 1, 9), L['N'], L['D'], L['O']])]
    else:
        items, over = _word(L, lang)
    arc = _arch(len(items))
    gap, top = (-3 if lang == 5 else -2), 4
    wd = lambda m: max(p[0] for p in m) + 1
    ht = lambda m: max(p[1] for p in m) + 1
    hmax = max(ht(m) for m, g, dy, dx, ddy in items if dy is None)
    W, H = (180, 60) if lang == 5 else (4 + sum(wd(m) + g + gap + abs(dx) for m, g, dy, dx, ddy in items) + 40, 70)
    x = (W - (sum(wd(m) + g for m, g, dy, dx, ddy in items) + gap*(len(items)-1)))//2; its = []
    for (m, g, dy, dx, ddy), a in zip(items, arc):
        x += g + dx
        its.append((m, x, top + (0 if lang == 5 else 8) + a + ddy + (dy if dy is not None else hmax - ht(m)))); x += wd(m) + gap
    if over:           # the upper line: dx from the row's left edge, its foot dy below the row's top
        x0r = min(x for m, x, y in its); x1r = max(x + wd(m) for m, x, y in its); push = 0
        def roof(xa, xb):          # the row's top edge under the columns xa..xb
            return min(y + min(q for (p, q) in m if xa <= x + p < xb) for m, x, y in its
                       if any(xa <= x + p < xb for (p, q) in m))
        ups = []
        for m, dx, dy in over:     # centred over the row (+ dx), standing on it: only dy pixels of its foot overlap
            xa = (x0r + x1r - wd(m)) // 2 + dx
            ups.append((m, xa, roof(xa, xa + wd(m)) + dy - ht(m)))
        push = max(0, 2 - min(y for m, x, y in ups))
        its = [(m, x, y + push) for m, x, y in its] + [(m, x, y + push) for m, x, y in ups]     # behind the row
        H += push
    g = _soften(_render(its[::-1], W, H))
    xs = [x for r in g for x, v in enumerate(r) if v]; ys = [y for y, r in enumerate(g) if any(r)]
    x0, y0 = min(xs), min(ys)
    w, h = max(xs) - x0 + 1, max(ys) - y0 + 1
    if lang == 5:
        if w > OUT_W2 or h > OUT_H2:
            raise ValueError("CARGANDO does not fit %dx%d" % (OUT_W2, OUT_H2))
        w, h = OUT_W2, OUT_H2
    else:
        w = (w + 3) // 4 * 4
    return [[g[y0+y][x0+x] if y0+y < H and x0+x < W else 0 for x in range(w)] for y in range(h)]


def image(raw, lang=5):
    """Builds the picture in a language."""
    return image_v2(raw, lang) if VERSION == 2 else image_v1(raw)


def key(raw):
    """the whole NOW LOADING page, uploaded as is at VRAM (0,0) (64 words x 72)"""
    from gfx_es import page_key
    return page_key(raw, 128, 0, 0, 0, 0, 256, 72)


def build(raw, lang=5):
    """Builds the picture as VRAM words."""
    g = image(raw, lang)
    w, h = len(g[0]), len(g)
    words = []
    for r in g:
        for x in range(0, w, 4):
            words.append(r[x] | r[x+1] << 4 | r[x+2] << 8 | r[x+3] << 12)
    return [(VRAM_X, VRAM_Y, w//4, h, words)]
