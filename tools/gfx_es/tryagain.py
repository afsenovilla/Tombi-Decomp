"""VUELVE A / INTENTARLO: the Spanish redraw of the TRY AGAIN prompt (--lang 5, port only).

Built from the user's own SYSTEM/A10003.GAM (the 256x256 4bpp page the TRY / AGAIN sprites are cut from, CLUT (352,509)):
the letters A G A I N T R are cut from the original sprites and recoloured, V U E L O are drawn in the same chunky,
hand-painted style (thick wobbly strokes supersampled 8x, palette-shaded like the originals). The result is one 116x32
block (two lines) at u 92 v 223 of the page itself (VRAM (279,479), tpage 0x14 as the originals), empty space under
the sprites inside the page's own upload; drawNowLoading draws it as one sprite (port/fixes.txt). Needs Pillow.
"""
import math, random, struct

PAGE_X, PAGE_Y = 256, 256        # where the game uploads the page (tpage 0x14)
U, V = 92, 223                   # empty in the page; row 255 (VRAM 511) is left to the CLUTs the game loads there
VRAM_X, VRAM_Y = PAGE_X + U // 4, PAGE_Y + V
HL = {13, 15}
FAM = {'red': (8, 9), 'yellow': (5, 4), 'orange': (4, 14), 'pink': (1, 10), 'green': (6, 11), 'blue': (7, 12)}
S = 8


def comps(px, x0, y0, w, h):
    """8-connected components of the non-zero pixels of a rect"""
    seen = set(); out = []
    for y in range(y0, y0+h):
        for x in range(x0, x0+w):
            if not px(x, y) or (x, y) in seen: continue
            st = [(x, y)]; seen.add((x, y)); c = []
            while st:
                a, b = st.pop(); c.append((a, b))
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        p = (a+dx, b+dy)
                        if x0 <= p[0] < x0+w and y0 <= p[1] < y0+h and p not in seen and px(*p): seen.add(p); st.append(p)
            out.append(c)
    return out


def cut_letters(px):
    """Cuts the letters out of the "try again" picture."""
    def cut(c, keep=lambda p, v: True):
        """Moves a letter to position 0, 0."""
        m = {p: px(*p) for p in c if keep(p, px(*p))}
        x0 = min(p[0] for p in m); return {(x-x0, y): v for (x, y), v in m.items()}
    t1 = comps(px, 184, 192, 40, 16); t2 = comps(px, 184, 208, 56, 16)
    big = max(t1, key=len)
    L = {}
    L['T'] = cut(big, lambda p, v: v in (8, 9) or (v in HL and p[0] <= 198))
    L['R'] = cut(big, lambda p, v: not (v in (8, 9) or (v in HL and p[0] <= 198)))
    L['Y'] = cut([c for c in t1 if c is not big][0])
    a1, g, a2, i, n = sorted(t2, key=lambda c: min(p[0] for p in c))
    L['A1'], L['G'], L['A2'], L['I'], L['N'] = map(cut, (a1, g, a2, i, n))
    for k in L:   # y relative to the line top (192 / 208)
        top = 192 if k in 'TRY' else 208
        L[k] = {(x, y-top): v for (x, y), v in L[k].items()}
    return L


def recolour(m, fam):
    """Changes a letter's colour family."""
    cnt = {}
    for v in m.values():
        if v not in HL: cnt[v] = cnt.get(v, 0) + 1
    fill = max(cnt, key=cnt.get); f, s = FAM[fam]
    hl = 15 if fam == 'blue' else 13
    return {p: (hl if v in HL else f if v == fill else s) for p, v in m.items()}


def kern(row, gap=1, space=5, DY=(-1, 0, 1)):
    """place each letter as far left as possible with `gap` empty pixels to everything already placed"""
    out = {}; x = 0; sp = 0
    for m in row:
        if m is None: sp = max(p[0] for p in out) + 1 + space; continue
        occ = {(a+dx, b+dy) for (a, b) in out for dx in range(-gap, gap+1) for dy in DY}
        lo = (max(p[0] for p in out) - 12) if out else 0
        ox = max(lo, x - 6, sp)
        while any((a+ox, b) in occ for (a, b) in m): ox += 1
        for (a, b), v in m.items(): out[(a+ox, b)] = v
        x = ox + 1
    return out


def render(strokes, w, h, rot, seed, wid, flat=False):
    """strokes: polylines in letter units (x right, y down, box w x h). Thick round strokes, jittered, rotated."""
    from PIL import Image, ImageDraw
    rnd = random.Random(seed)
    im = Image.new('L', ((w+6)*S, (h+6)*S), 0); dr = ImageDraw.Draw(im)
    cx, cy = w/2, h/2; ca, sa = math.cos(math.radians(rot)), math.sin(math.radians(rot))
    def tf(p):
        """Moves, rotates and scales a point, with a little randomness."""
        x, y = p[0]+rnd.uniform(-.35, .35)-cx, p[1]+rnd.uniform(-.35, .35)-cy
        return ((x*ca-y*sa+cx+3)*S, (x*sa+y*ca+cy+3)*S)
    for pl in strokes:
        sw = wid*rnd.uniform(.9, 1.12)
        pts = [tf(p) for p in pl]
        if flat:                            # this stroke on its own layer, so its ends can be cut square
            from PIL import ImageChops
            main, im = im, Image.new('L', im.size, 0); dr = ImageDraw.Draw(im)
            if math.dist(pts[0], pts[-1]) > 1.5*S:      # the square end sits where the round cap reached
                for i, j in ((0, 1), (-1, -2)):
                    d = math.dist(pts[i], pts[j]) or 1; e = sw*S*.42
                    pts[i] = (pts[i][0]+(pts[i][0]-pts[j][0])/d*e, pts[i][1]+(pts[i][1]-pts[j][1])/d*e)
        for a, b in zip(pts, pts[1:]):     # densified so the width varies along the stroke (blobby)
            n = max(2, int(math.dist(a, b)/S*2))
            for k in range(n+1):
                t = k/n; x = a[0]+(b[0]-a[0])*t; y = a[1]+(b[1]-a[1])*t
                r = sw*S/2*(1+.12*math.sin(t*5+seed))
                dr.ellipse((x-r, y-r, x+r, y+r), fill=255)
        if flat:
            if math.dist(pts[0], pts[-1]) > 1.5*S:      # an open stroke (not an O, not a dot): no round caps
                R = sw*S*.75
                for e, q, rest in ((pts[0], pts[1], pts[3:]), (pts[-1], pts[-2], pts[:-3])):
                    if any(math.dist(e, r) < R * 1.5 for r in rest): continue     # the end rests on its own stroke (a P's bowl): nothing to square
                    d = math.dist(e, q) or 1; ux, uy = (e[0]-q[0])/d, (e[1]-q[1])/d
                    dr.polygon([(e[0]-uy*R, e[1]+ux*R), (e[0]+uy*R, e[1]-ux*R),
                                (e[0]+uy*R+ux*R, e[1]-ux*R+uy*R), (e[0]-uy*R+ux*R, e[1]+ux*R+uy*R)], fill=0)
            im = ImageChops.lighter(main, im); dr = ImageDraw.Draw(im)
    small = im.resize((w+6, h+6), Image.BOX)
    m = {(x, y) for y in range(h+6) for x in range(w+6) if small.getpixel((x, y)) >= 128}
    for _ in range(2):   # clean: drop spurs, fill pinholes
        m = {p for p in m if sum((p[0]+dx, p[1]+dy) in m for dx, dy in ((1,0),(-1,0),(0,1),(0,-1))) >= 2}
        xs = range(min(p[0] for p in m), max(p[0] for p in m)+1); ys = range(min(p[1] for p in m), max(p[1] for p in m)+1)
        m |= {(x, y) for x in xs for y in ys if (x, y) not in m and sum((x+dx, y+dy) in m for dx, dy in ((1,0),(-1,0),(0,1),(0,-1))) >= 4}
    x0 = min(p[0] for p in m); y0 = min(p[1] for p in m)
    return {(x-x0, y-y0) for x, y in m}


def colour(body, fam, seed, dy):
    """Colours a shape."""
    rnd = random.Random(seed)
    f, s = FAM[fam]; hl = 15 if fam == 'blue' else 13
    h = max(y for _, y in body)+1; m = {}
    for (x, y) in body:
        left = (x-1, y) not in body; below = (x, y+1) not in body; right = (x+1, y) not in body
        m[(x, y)] = s if (left and rnd.random() < .8) or (below and (left or right or rnd.random() < .5)) else f
    for y in range(1, int(h*.55)+1):   # white streak: 2nd pixel of the leftmost run, upper ~55%
        xs = sorted(x for (x, yy) in body if yy == y)
        if len(xs) >= 3 and xs[1] == xs[0]+1 and xs[2] == xs[0]+2:
            m[(xs[0]+1, y)] = hl
            if y == 2 and len(xs) >= 4 and xs[3] == xs[0]+3: m[(xs[0]+2, y)] = hl
    return {(x, y+dy): v for (x, y), v in m.items()}


G = {   # letter skeletons (stroke centres), box ~ w x 10
 'V': ([[(0, 0), (1.2, 4.5), (3.6, 9.4)], [(3.6, 9.4), (5.6, 4.8), (7.4, 0.2)]], 8, 10),
 'U': ([[(0, 0), (0.1, 6.8), (1.6, 9.4), (3.8, 9.8), (5.8, 8.8), (6.5, 6), (6.6, 0)]], 7, 10),
 'E': ([[(5.8, 0.2), (0.4, 0), (0, 4.6), (0.2, 9.6), (6, 9.8)], [(0.2, 4.8), (4.6, 4.6)]], 6, 10),
 'L': ([[(0.2, 0), (0, 5), (0.4, 9.6), (5.6, 9.8)]], 6, 10),
 'O': ([[(3.6, 0), (6.4, 1.2), (7.2, 5), (6.2, 8.8), (3.4, 9.9), (0.8, 8.6), (0, 4.6), (1.0, 1.0), (3.6, 0)]], 7, 10),
}


G.update({   # the letters the other PAL languages need
 'S': ([[(6, 0.8), (3.5, 0), (0.8, 0.8), (0.3, 2.6), (1.8, 4.2), (4.8, 5.4), (6.4, 7.2), (5.6, 9.2), (3, 9.9), (0.2, 9)]], 7, 10),
 'C': ([[(6.6, 0.8), (3.8, 0), (1.0, 1.0), (0, 4.8), (0.9, 8.6), (3.6, 9.9), (6.6, 9.0)]], 7, 10),
 'H': ([[(0.2, 0), (0, 5), (0.2, 9.8)], [(6.4, 0), (6.6, 5), (6.4, 9.8)], [(0.2, 4.8), (6.4, 4.8)]], 7, 10),
 'M': ([[(0, 9.8), (0.6, 0.2), (5, 8.2), (9.4, 0.2), (10, 9.8)]], 10, 10),
 'N': ([[(0.2, 11), (0, 0.2), (7.6, 10.8), (7.8, 0)]], 8, 11),
 'P': ([[(0.2, 9.8), (0, 4.8), (0.2, 0), (4.4, 0.2), (6.2, 1.6), (6, 3.6), (4.2, 5), (0.4, 5)]], 7, 10),
 'D': ([[(0.2, 0), (0, 5), (0.2, 9.8), (3.6, 9.8), (6.2, 8), (6.8, 5), (6, 1.8), (3.6, 0), (0.2, 0)]], 7, 10),
 'W': ([[(0, 0), (1.6, 9.6), (4.5, 2.6), (7.4, 9.6), (9, 0)]], 9, 10),
 'B': ([[(0.2, 10.6), (0, 5), (0.2, 0), (4.4, 0.2), (6, 1.6), (5.6, 3.8), (3.8, 5), (0.4, 5)],
        [(3.8, 5), (6.6, 6), (7, 8.6), (5, 10.6), (0.2, 10.6)]], 8, 11),
 'F': ([[(5.8, 0.2), (0.4, 0), (0, 4.6), (0.2, 9.8)], [(0.2, 4.8), (4.6, 4.6)]], 6, 10),      # the E without its bottom arm
 'K': ([[(0.2, 0), (0, 5), (0.2, 9.8)], [(6.2, 0), (0.6, 5.4)], [(2.4, 4.2), (6.6, 9.8)]], 7, 10),
})
G['J'] = ([[(5.8, 0), (6, 7), (4.8, 9.2), (2.8, 9.9), (0.4, 8.6)]], 7, 10)                  # a stem and its hook, no top bar
G['P2'] = ([[(0.2, 9.8), (0, 4.8), (0.2, 0), (5, 0.2), (7.2, 1.8), (7, 4.2), (5, 5.8), (0.4, 5.8)]], 8, 10)   # a P with a roomier bowl
G['B2'] = ([[(0.2, 9.8), (0, 5), (0.2, 0), (4.6, 0.2), (6.4, 1.6), (6, 3.6), (4, 4.8), (0.4, 4.8)],
            [(4, 4.8), (7, 5.8), (7.4, 8), (5.4, 9.8), (0.2, 9.8)]], 8, 10)                         # a B with two open bowls
FULL = {'E', 'É', 'F', 'p', 'J', 'P2', 'B2'}        # drawn at full height (the others at 85 %)
G['p'] = G['P']        # the P at full height (like E and F)
ACCENTS = {'Ö': ('O', [[(0.9, 0.2), (1.6, 0.2)], [(5.6, 0.2), (6.3, 0.2)]]), 'É': ('E', [[(2.6, 1.4), (4.8, 0)]]), 'Ó': ('O', [[(2.6, 1.6), (5.4, -0.6)]]),
           'Ø': ('O', None)}


def glyph(ch):
    """(strokes, w, h) of a drawn letter; an accented one is its letter a few pixels lower with the accent strokes over it"""
    if ch not in ACCENTS: return G[ch]
    base, acc = ACCENTS[ch]; st, w, h = G[base]
    if acc is None:   # Ø: the O crossed by a slash
        st = [[(x * 1.2, y * 1.2) for x, y in pl] for pl in st]; w, h = w * 1.2, h * 1.2   # a bigger O, the slash right through it
        return st + [[(w + 1.2, -1.4), (-1.2, h + 1.4)]], int(w + .5), int(h + .5)
    if ch in 'ÖÓ':                               # a lower O (two lines must fit 32 px), its two dots well apart
        st = [[(x, y * .8) for x, y in pl] for pl in st]; h = h * .8
    lift = 5.2 if ch in 'ÉÓ' else 4.6            # the acute needs clear air over the E
    return [[(x, y + lift) for x, y in pl] for pl in st] + acc, w, h + lift


def letter(ch, fam, seed, rot, dy, wid=3.7, flat=False):
    """Draws a letter."""
    st, w, h = glyph(ch); k = 1 if ch in FULL else .85; st = [[(x, y*k) for x, y in pl] for pl in st]; h = round(h*k)
    return colour(render(st, w, h, rot, seed, wid, flat), fam, seed, dy)


def key(page):
    """the original TRY / AGAIN sprites (u 184..239, v 192..223)"""
    from gfx_es import page_key
    return page_key(page, 128, PAGE_X, PAGE_Y, 184, 192, 56, 32)


# LINES[lang]: the two lines (the second may be empty), each a list of: None (a space), ('cut', letter, colour or None)
# (A1 A2 G I N R T Y: the original letters, recoloured to colour), ('draw', letter, colour, seed, rotation, dy[, width])
# (a drawn one, glyph()).  The words are the disc's own (the "Try again?" question of AREA06 and its translations).
D = lambda ch, fam, seed, rot, dy, *w: ('draw', ch, fam, seed, rot, dy) + w
C = lambda ch, fam=None: ('cut', ch, fam)
LINES = {
    1: ([C('R', 'red'), D('É', 'yellow', 31, -5, 0, 3.0), D('E', 'green', 33, 4, 1, 3.0), D('S', 'pink', 35, -6, 2, 3.0),
         D('S', 'orange', 35, -2, 1, 3.0), C('A1', 'blue'), C('Y'), D('E', 'red', 39, 6, 1, 3.0), C('R', 'green')], []),
    2: ([D('N', 'blue', 40, -5, 1, 3.3), D('O', 'orange', 41, 6, 2), D('C', 'pink', 43, -5, 1), D('H', 'red', 45, 4, 2)],
        [D('E', 'yellow', 47, -4, 2, 3.0), C('I'), D('N', 'red', 48, 5, 2, 3.3), D('M', 'green', 49, -4, 2, 2.6), C('A2'),
         D('L', 'orange', 51, -6, 2)]),
    3: ([D('P', 'pink', 53, -5, 1, 3.0), C('R', 'green'), D('O', 'orange', 55, 6, 2), D('V', 'blue', 57, -4, 1), C('A1')],
        [D('D', 'yellow', 59, 5, 2, 3.0), C('I'), None, D('N', 'blue', 60, 4, 2, 3.3), D('U', 'pink', 61, -5, 2), D('O', 'green', 63, 7, 2),
         D('V', 'red', 65, -4, 2), D('O', 'blue', 67, 5, 2)]),
    4: ([D('O', 'orange', 69, 6, 1), D('P', 'pink', 71, -5, 1, 3.0), D('N', 'green', 72, 4, 1, 3.3), C('I'), D('E', 'red', 73, 4, 1, 3.0),
         D('U', 'yellow', 75, -6, 2), D('W', 'blue', 77, 5, 1, 2.7)],
        [D('P', 'green', 79, -4, 2, 3.0), C('R', 'red'), D('O', 'yellow', 81, 6, 2), D('B', 'pink', 83, -5, 2, 2.5),
         D('E', 'orange', 85, 4, 2, 3.0), C('R'), D('E', 'blue', 87, -5, 2, 3.0), D('N', 'green', 88, 5, 2, 3.3)]),
    6: ([C('T'), D('E', 'yellow', 89, 5, 1, 3.0), D('N', 'pink', 90, -4, 1, 3.3), C('T', 'blue'), C('A1'), C('R', 'green')],
        [D('D', 'orange', 91, -5, 2, 3.0), D('E', 'red', 93, 4, 2, 3.0), None, D('N', 'blue', 94, 4, 2, 3.3), D('O', 'pink', 95, -6, 2),
         D('V', 'green', 97, 5, 2), D('O', 'blue', 99, -4, 2)]),
    7: ([D('F', 'pink', 11, -4, 1, 3.0), D('Ö', 'green', 107, -4, 0, 2.9), C('R', 'red'), D('S', 'yellow', 35, -6, 1, 3.0),
         D('Ö', 'blue', 107, 4, 0, 2.9), D('K', 'orange', 109, -6, 1)],
        [C('I'), C('G'), D('E', 'pink', 11, -4, 0, 3.0), D('N', 'blue', 112, 4, 1, 3.3)]),
    8: ([D('p', 'yellow', 11, -4, 1, 2.8), C('R', 'pink'), D('Ø', 'green', 115, 6, 0, 2.4), D('V', 'blue', 117, -4, 1)],
        [C('I'), C('G'), D('E', 'orange', 11, -4, 0, 3.0), D('N', 'blue', 120, 4, 2, 3.3)]),
}


def _line(L, items):
    """Letters of a line of text."""
    out = []
    for it in items:
        if it is None: out.append(None)
        elif it[0] == 'cut': out.append(recolour(L[it[1]], it[2]) if it[2] else L[it[1]])
        else: out.append(letter(*(it[1:] + (3.7,))[:6], flat=True))      # the other languages: strokes end flat
    return out


def build(page, lang=5):
    """page: the unpacked A10003 page (256x256 4bpp, 32768 bytes). Returns [(vram_x, vram_y, w_words, h, words)]."""
    px = lambda x, y: (page[y*128+(x >> 1)] >> (4*(x & 1))) & 15
    L = cut_letters(px); rc = recolour
    if lang == 5:
        line1 = [letter('V', 'pink', 3, -6, 1), letter('U', 'green', 7, 5, 2), letter('E', 'yellow', 11, -4, 1, 3.0),
                 letter('L', 'orange', 5, 7, 2), letter('V', 'blue', 9, 4, 1), letter('E', 'red', 13, -6, 2, 3.0), None,
                 rc(L['A1'], 'pink')]
        line2 = [L['I'], L['N'], L['T'], letter('E', 'yellow', 21, 5, 2, 3.0), rc(L['N'], 'green'), rc(L['T'], 'pink'),
                 L['A2'], rc(L['R'], 'red'), letter('L', 'blue', 23, -5, 2), letter('O', 'orange', 29, 8, 2)]
    else:
        line1, line2 = (_line(L, x) for x in LINES[lang])
    r1 = kern(line1)
    r2 = kern(line2, gap=1, DY=(0,)) if line2 else {}
    wd = lambda r: max(p[0] for p in r)+1
    top = lambda r: min(p[1] for p in r)
    bot = lambda r: max(p[1] for p in r)
    W = max(112, (max(wd(r1), wd(r2) if r2 else 0)+2+3)//4*4); H = 32
    g = [[0]*W for _ in range(H)]
    if not r2:   # one line: centred vertically
        rows = [(r1, (H - (bot(r1) - top(r1) + 1))//2 - top(r1))]
    elif lang == 5:
        rows = [(r1, 1 - top(r1)), (r2, 17 - top(r2))]
    else:        # two lines, the first one's accents allowed above its letters
        y1 = 0 - top(r1); y2 = max(17, y1 + bot(r1) + 2) - top(r2)
        if y2 + bot(r2) >= H: y2 = y1 + bot(r1) + 1 - top(r2)      # tight (accents over line 1): the lines touch
        if y2 + bot(r2) >= H: raise ValueError("TRY AGAIN does not fit %dx%d" % (W, H))
        rows = [(r1, y1), (r2, y2)]
    for r, y0 in rows:
        x0 = (W-wd(r))//2
        for (x, y), v in r.items():
            g[y+y0][x+x0] = v
    words = [sum(g[y][xw*4+k] << (4*k) for k in range(4)) for y in range(H) for xw in range(W//4)]
    return [(VRAM_X, VRAM_Y, W//4, H, words)]
