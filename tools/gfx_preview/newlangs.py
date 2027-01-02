"""first drafts for languages the disc does not have (Polish, Armenian): shapes the generators lack come from a
system font (DejaVu Sans Bold) as silhouettes and get the same treatment (rim, fill, arch, bands, hand-painted)"""
import sys, os, struct, base64, io, math, random
HERE = os.path.dirname(os.path.abspath(__file__))
if os.path.dirname(HERE) not in sys.path:
    sys.path.insert(0, os.path.dirname(HERE))
from gfx_es import cargando as C, cargar_guardar as G, tryagain as T
import area000 as A, port_fonts
from PIL import Image, ImageFont, ImageDraw
raw = p4 = gam = L = TL = None


def init(data=None):
    """Reads the disc's pictures the drafts are made from (the loading page, the memory card page, HUD page 1) from the
    extracted data/ folder; called before anything else here (lang_tbtx.build does)."""
    global raw, p4, gam, L, TL
    data = data or os.path.join(os.path.dirname(os.path.dirname(HERE)), "data")
    raw = open(os.path.join(data, "SYSTEM", "A00900.000"), "rb").read()
    p4 = open(os.path.join(data, "SYSTEM", "A00400.000"), "rb").read()
    gam = A.read_resource("SYSTEM/A10003", data)
    L = C._letters(raw)
    TL = T.cut_letters(px)


def sil(ch, height, deg=0, k=8, bold=0):
    """silhouette of a font glyph, cap height `height` px, turned deg (clockwise), as a set of pixels"""
    ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSans-Bold.ttf"), int(height * k / 0.729))          # DejaVu cap height = 0.729 em
    x0, y0, x1, y1 = ft.getbbox(ch)
    im = Image.new('L', (x1 - x0 + 8*k, y1 - y0 + 8*k)); d = ImageDraw.Draw(im)
    d.text((4*k - x0, 4*k - y0), ch, font=ft, fill=255, stroke_width=bold, stroke_fill=255)
    if deg: im = im.rotate(-deg, Image.BICUBIC)
    sm = im.resize((im.width // k, im.height // k), Image.BOX)
    return {(x, y) for y in range(sm.height) for x in range(sm.width) if sm.getpixel((x, y)) >= 128}

def holes_of(body):
    """Holes inside a letter's shape."""
    xs = [p[0] for p in body]; ys = [p[1] for p in body]
    x0, x1, y0, y1 = min(xs)-1, max(xs)+1, min(ys)-1, max(ys)+1
    out = set(); st = [(x0, y0)]
    while st:
        p = st.pop()
        if p in out or p in body or not (x0 <= p[0] <= x1 and y0 <= p[1] <= y1): continue
        out.add(p); st += [(p[0]+1, p[1]), (p[0]-1, p[1]), (p[0], p[1]+1), (p[0], p[1]-1)]
    return {(x, y) for x in range(x0, x1+1) for y in range(y0, y1+1) if (x, y) not in body and (x, y) not in out}

# Ł: a slim stem and foot, and the stroke clearly across the stem (cut paper, like the E)
LSTROKE = [[(3.4, 0), (6.8, 0), (6.8, 16), (3.4, 16)], [(3.4, 12.4), (13, 12), (13.4, 16.6), (3.4, 16)],
           [(-1.4, 8.4), (11.6, 6.6), (11.6, 9.8), (-1.4, 11.6)]]      # nearly level: the whole letter is then turned like LOADING's L
BOLD = {'W': 4, 'Ռ': 4}
# Բ drawn (the font's, thickened, closes up): stem, the arch with its short right leg, the bar under it
BEN = [[(0, 3), (5.4, 3), (5.4, 20), (0, 20)],
       [(0, 3.4), (1.2, 1), (3.6, 0), (10, 0), (12.6, 1), (14, 3.4), (14, 8.2), (8.6, 8.2), (8.6, 6), (7.8, 5.4), (6.2, 5.4), (5.4, 6), (5.4, 8), (0, 8)],
       [(0, 10.6), (15, 10.6), (15, 15.6), (0, 15.6)]]

# Д and Ё drawn too: the font's close up at this size (the Д's hole, the Ё's dots)
DE = [[(4.8, 0), (16, 0), (16, 13), (11.4, 13), (11.4, 4), (9, 4), (8, 13), (3, 13)],
      [(0, 11), (19, 11), (19, 15.6), (0, 15.6)], [(0, 11), (4, 11), (4, 18.6), (0, 18.6)], [(15, 11), (19, 11), (19, 18.6), (15, 18.6)]]
YO = [[(0, 5.4), (5.4, 5.4), (5.4, 20.4), (0, 20.4)], [(0, 5.4), (13.4, 5.4), (13.4, 9.8), (0, 9.8)],
      [(0, 10.8), (11.4, 10.8), (11.4, 15), (0, 15)], [(0, 16), (13.8, 16), (13.8, 20.4), (0, 20.4)],
      [(0.6, 0), (5.6, 0), (5.6, 4.4), (0.6, 4.4)], [(8, 0), (13, 0), (13, 4.4), (8, 4.4)]]

DRAWN = {'Բ': BEN, 'Д': DE, 'Ё': YO}
def logo_letter(ch, fam, deg):
    """Draws a letter of the "loading" picture that the disc does not have."""
    if ch in DRAWN: return C._poly_letter(DRAWN[ch], deg, fam, shade=False)
    if ch == 'Ł':        # literally LOADING's L (the disc's own pixels), with a stroke across its stem
        m = dict(L['L']); a, b = (0.9, 12.2), (9.6, 2.3)
        dx, dy = b[0]-a[0], b[1]-a[1]; n2 = dx*dx + dy*dy
        slash = set()
        for y in range(-2, 20):
            for x in range(-3, 22):
                t = max(0, min(1, ((x-a[0])*dx + (y-a[1])*dy) / n2))
                if math.hypot(x - (a[0]+t*dx), y - (a[1]+t*dy)) <= 1.7: slash.add((x, y))
        body = set(m) | slash
        new = C._colour(body, set(), 1, 1)
        out = {p: (m[p] if p in m and all((p[0]+i, p[1]+j) not in slash - set(m) for i, j in ((1,0),(-1,0),(0,1),(0,-1))) else v) for p, v in new.items()}
        return C._norm(out)
    b = C._despike(sil(ch, 16, deg, bold=BOLD.get(ch, 6))); f = C.FAM[fam][0]
    return C._norm(C._colour(b, holes_of(b), f, f))

def loading(spec, top=None):
    """spec: [(source, colour, turn)], source a font character, or ('cut', name) for one of the disc's letters.  top: a
    shorter word over it, as NOW sits over LOADING: the same, with how many rows each letter goes down"""
    def letters(line):
        """The letters of a line: (drawing, what is added to its position across, to its position down)."""
        for src, col, deg, *d in line:
            if isinstance(src, tuple):
                m = L[src[1]]
                if col: m = C._shade(m, *C.FAM[col])
            elif src == 'E': m = C._poly_letter([[(x, y*.93) for x, y in p] for p in C.E_POLY], deg, col, shade=False)
            else: m = logo_letter(src, col, deg)
            yield m, d[0] if d else 0, d[1] if len(d) > 1 else 0
    wd = lambda m: max(p[0] for p in m)+1; ht = lambda m: max(p[1] for p in m)+1
    items = list(letters(spec))
    arc = C._arch(len(items)); hmax = max(ht(m) for m, _, _ in items)
    its = []; x = 10; y = 12
    if top:
        row = list(letters(top)); h = max(ht(m) + dy for m, _, dy in row); tx = 0
        for m, dx, dy in row:
            tx += dx
            its.append((m, tx, 4 + dy)); tx += wd(m) - 2
        w = sum(wd(m) - 2 + dx for m, dx, _ in items)
        its = [(m, 10 + (w - tx)//2 + px_, py) for m, px_, py in its]
        y = 4 + h + 1
    low = []
    for (m, dx, _), a in zip(items, arc):
        x += dx
        low.append((m, x, y + a + hmax - ht(m))); x += wd(m) - 2
    return C._soften(C._render(its[::-1] + low[::-1], x + 20, 90))

def band_grid(ch):
    """8x10-ish grid of the load / save lettering from the font (cap height 10)"""
    b = sil(ch, 10, 0, bold=0)
    x0 = min(p[0] for p in b); y0 = min(p[1] for p in b); x1 = max(p[0] for p in b); y1 = max(p[1] for p in b)
    rows = [''.join('#' if (x, y) in b else '.' for x in range(x0, x1+1)) for y in range(y1-9, y1+1)]
    return rows

def bands(key, load, save, extra):
    """Builds the words for loading and saving of a language."""
    for ch in set(load + save):
        if ch not in G.GRIDS and ch not in G.CUT and ch not in G.ACCENT:
            G.GRIDS[ch] = extra.get(ch) or band_grid(ch); G.WIDE.add(ch)
    G.WORDS[key] = ((load, 0, 8), (save, 0, 8))
    return G.build(p4, key)

# Armenian letters drawn by hand for TRY AGAIN (strokes, like the Latin ones): Ձ with an open loop, Լ with the small
# stroke down at the end of its foot
T.G['Ձ'] = ([[(0.8, 3.4), (2, 1), (4.4, 0), (6.8, 1), (7.8, 3.6), (7.8, 9), (6.4, 11.2), (3.8, 11.8), (1.4, 11), (0.4, 9.2),
              (1.2, 7.2), (3.4, 6.4), (7.8, 6.8)]], 9, 12)
T.G['Լ'] = ([[(0.2, 0), (0, 5), (0.4, 9.4), (5.8, 9.6), (6, 12)]], 7, 12)
T.FULL |= {'Ձ', 'Լ'}
PTHIN = {'Ձ'}       # the font's Ձ, thinner and taller so its loop stays open (the hand-drawn one lost its tail)       # glyphs with a small loop: thinner and a pixel taller, so the loop stays open

def painted(lines, seed0):
    """try again: [[(source, family, turn)]] per line; a font glyph gets a chunky hand-painted look"""
    rnd = random.Random(seed0); out = []
    for li, line in enumerate(lines):
        row = []
        for i, (src, fam, deg) in enumerate(line):
            if src is None: row.append(None); continue
            if isinstance(src, tuple): row.append(T.letter(src[1], fam, seed0 + 2*len(row) + 20*li, deg, 1 + li, 2.5 if src[1] in ('B2', 'P2', 'Ó') else 2.3 if src[1] in 'ՁԼ' else 2.8, flat=True) if src[0] == 'draw'
                                                  else (T.recolour(TL[src[1]], fam) if fam else TL[src[1]])); continue
            b = sil(src, 12 if src in PTHIN else 11, deg, bold=0 if src in PTHIN else 2)
            for _ in range(2): b = {p for p in b if sum((p[0]+a, p[1]+c) in b for a, c in ((1,0),(-1,0),(0,1),(0,-1))) >= 2}
            if src == 'Ձ':                       # a longer tail: two more steps down and right from its tip
                tx, ty = max(b, key=lambda p: (p[1], p[0]))
                b |= {(tx + 1, ty), (tx + 1, ty + 1), (tx + 2, ty + 1), (tx + 2, ty + 2), (tx, ty + 1)}
            x0 = min(p[0] for p in b); y0 = min(p[1] for p in b)
            row.append(T.colour({(x-x0, y-y0) for x, y in b}, fam, seed0 + i, 1 + li))
        out.append(row)
    r1 = T.kern(out[0]); r2 = T.kern(out[1], gap=1, DY=(0,)) if len(out) > 1 else {}
    wd = lambda r: max(p[0] for p in r)+1; top = lambda r: min(p[1] for p in r); bot = lambda r: max(p[1] for p in r)
    W = (max(wd(r1), wd(r2) if r2 else 0) + 5)//4*4; H = 34
    g = [[0]*W for _ in range(H)]
    y1 = 0 - top(r1); rows = [(r1, y1)] + ([(r2, y1 + bot(r1) + 2 - top(r2))] if r2 else [])
    for r, y0 in rows:
        x0 = (W - wd(r))//2
        for (x, y), v in r.items():
            if 0 <= y + y0 < H: g[y+y0][x+x0] = v
    return g
px = lambda x, y: (gam[y*128+(x >> 1)] >> (4*(x & 1))) & 15

# ---------------------------------------------------------------- palettes / png
def vp(f, cx, cy):
    v = open(f, "rb").read(); return [None]+[((c&31)*255//31, ((c>>5)&31)*255//31, ((c>>10)&31)*255//31) for c in (struct.unpack_from("<H", v, 2*(cy*1024+cx+i))[0] for i in range(1, 16))]
P_LOAD = P_CG = P_TA = None
def palettes(S):
    """the previews' palettes: the loading page's own, and two read from VRAM dumps of the port (SCRATCH/v1, v2)"""
    global P_LOAD, P_CG, P_TA
    P_LOAD = [None]+[((c&31)*255//31, ((c>>5)&31)*255//31, ((c>>10)&31)*255//31) for c in (struct.unpack_from('<H', raw, 71*128+32+2*i)[0] for i in range(1, 16))]
    P_CG = vp(S+"/v1/vram.bin", 304, 499); P_TA = vp(S+"/v2/vram.bin", 352, 509)
def png(g, pal, sc=3, bg=None):
    """Picture of a grid of colour numbers."""
    im = Image.new("RGBA", (len(g[0]), len(g)), bg or (0, 0, 0, 0))
    for y, r in enumerate(g):
        for x, v in enumerate(r):
            if v: im.putpixel((x, y), pal[v]+(255,))
    if not bg: im = im.crop(im.getbbox())
    return im.resize((im.width*sc, im.height*sc), Image.NEAREST)
def rect_grid(rect):
    """Colour numbers of a VRAM rectangle."""
    x, y, w, h, ws = rect
    return [[(ws[r*w + i//4] >> (4*(i % 4))) & 15 for i in range(w*4)] for r in range(h)]

Z = ["########", "########", ".....###", "....###.", "...###..", "..###...", ".###....", "###.....", "########", "########"]
Y = ["##....##", "##....##", "###..###", ".######.", "..####..", "...##...", "...##...", "...##...", "...##...", "...##..."]
J = ["....####", "....####", "......##", "......##", "......##", "......##", "##....##", "###..###", "########", ".######."]
c = lambda n: ('cut', n); d = lambda n: ('draw', n)
LANGS = {
 'pl': dict(name="Polski", words=["ŁADOWANIE", "WCZYTAJ", "ZAPISZ", "SPRÓBUJ PONOWNIE"],
    loading=[('Ł', 'pink', 0), (c('A'), None, 0), (c('D'), None, 0), (c('OC'), None, 0), ('W', 'orange', 6), (c('A'), 'red', 0),
             (c('N'), None, 0), (c('I'), 'green', 0, -2), ('E', 'blue', 17, -1)],
    bands=("WCZYTAJ", "ZAPISZ", {'Z': Z, 'Y': Y, 'J': J}),
    painted=[[(d('S'), 'pink', -6), (d('p'), 'green', 4), (c('R'), 'red', 0), (d('Ó'), 'yellow', 5), (d('B2'), 'blue', -5), (d('U'), 'orange', 4), (d('J'), 'pink', -4)],
             [(d('P2'), 'yellow', -4), (d('O'), 'blue', 6), (d('N'), 'red', 4), (d('O'), 'green', -6), (d('W'), 'orange', 5), (d('N'), 'pink', -4), (c('I'), None, 0), (d('E'), 'blue', -4)]]),
 'hy': dict(name="Հայերեն", words=["ԲԵՌՆՈՒՄ", "ԲԵՌՆԵԼ", "ՊԱՀՊԱՆԵԼ", "ՓՈՐՁԵԼ ԿՐԿԻՆ"],
    loading=[('Բ', 'red', -8), ('Ե', 'yellow', 6), ('Ռ', 'blue', -5), ('Ն', 'green', 7), ('Ո', 'orange', -6), ('Ւ', 'pink', 5), ('Մ', 'blue', 8)],
    bands=("ԲԵՌՆԵԼ", "ՊԱՀՊԱՆԵԼ", {'Ա': ['##....##.']*6 + ['##...###.', '###.####.', '.########', '..####.##']}),
    painted=[[('Փ', 'pink', -5), ('Ո', 'green', 4), ('Ր', 'red', -4), ('Ձ', 'yellow', 5), ('Ե', 'blue', -5), (d('Լ'), 'orange', 4)],
             [('Կ', 'yellow', 4), ('Ր', 'blue', -5), ('Կ', 'red', 5), ('Ի', 'green', -4), ('Ն', 'pink', 5)]]),
 'ru': dict(name="Русский", words=["ИДЁТ ЗАГРУЗКА", "ЗАГРУЗКА", "СОХРАНЕНИЕ", "ЕЩЕ РАЗОК!"],
    loading=[('З', 'pink', -6), (c('A'), None, 0), ('Г', 'yellow', 6), ('Р', 'blue', -5), ('У', 'orange', 6), ('З', 'green', -5), ('К', 'pink', 6), (c('A'), 'red', 0)],
    loading_top=[('И', 'red', -6, 0, 2), ('Д', 'green', 0, 0, 1), ('Ё', 'pink', -4, 1, -3), ('Т', 'blue', 6, 1, 1)],   # the translators' words
    bands=("ЗАГРУЗКА", "СОХРАНЕНИЕ", {}),
    painted=[[(d('E'), 'pink', -4), ('Щ', 'green', 4), (d('E'), 'blue', 4)],
             [('Р', 'yellow', -4), (c('A1'), 'red', 0), ('З', 'green', 4), (d('O'), 'orange', -5), ('К', 'blue', 5), ('!', 'pink', 4)]]),
}
def build(key):
    """Builds a language's pictures."""
    sp = LANGS[key]
    l, s = bands(key, *sp['bands'])
    return dict(loading=png(loading(sp['loading'], sp.get('loading_top')), P_LOAD), load=png(rect_grid(l), P_CG), save=png(rect_grid(s), P_CG),
                tryagain=png(painted(sp['painted'], {'pl': 200, 'ru': 400}.get(key, 300)), P_TA))
if __name__ == "__main__":
    S = sys.argv[1]
    init(); palettes(S)
    BG = (29, 43, 34, 255)
    for key in LANGS:
        ims = list(build(key).values())
        W = max(i.width for i in ims)*2; sh = Image.new("RGBA", (W, sum(i.height*2 + 12 for i in ims)), BG); y = 0
        for i in ims:
            i = i.resize((i.width*2, i.height*2), Image.NEAREST); sh.alpha_composite(i, (0, y)); y += i.height + 12
        sh.save(S + "/new_%s.png" % key)
