"""The --patch-tex pack (TBTK) of a testing language on the USA disc (Tomba!, SCUS-94236): the twin of lang_tbtx.py,
which reads the PAL disc.  The USA disc has one language, so nothing can be borrowed from the other languages' pages:
every letter comes from the disc's own English art, with the marks added.

Done so far:
  * the loading word, the memory card screen's LOAD / SAVE and TRY AGAIN (at the end, through newlangs.py);
  * the title screen's and the options screens' own letters;
  * the lists' own letters (accented Polish ones, the Armenian alphabet), further down;
  * the Select screen's wooden tabs and leaf buttons (below);
  * the pause / Select menu letters: the strip of 8x16 cells at v 144 of the HUD page (SYSTEM/A00003.GAM at VRAM
    (256,256)), all 32 cells, in the order of the patch's "pauseStrip" (tools/pause_text.py apply_strip).  The letters
    are those of the sub-screens' list font, which is drawn with the same strokes (SYSTEM/A00014.000: 512 bytes a row,
    the font's rows from row 104 on: v 48 digits and marks, 64 capitals, 80 small letters one cell further right).
    Polish: z-acute and e-ogonek from z and e.  Armenian: drawn from the free system font, as on the PAL disc.

  python3 tools/gfx_preview/usa_tbtx.py OUT.tbtx [pl|hy] [DATA_USA_DIR]      (SHOW=1 prints the letter grids)

The recipe that ships is made from the pack: python3 tools/tbtx_recipe.py DATA_USA_DIR OUT.tbtx -o OUT.tbtr
"""
import sys, struct, os, json
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
for _p in (os.path.dirname(HERE), HERE):
    if _p not in sys.path:
        sys.path.insert(0, _p)

LIST_FILE, LIST_STRIDE, LIST_ROW = "SYSTEM/A00014.000", 512, 104
HUD = "SYSTEM/A00003"


def build(out, LANG, data=None, patch=None):
    """Writes the pack of the language LANG ("pl" / "hy") to out, from the extracted USA disc in data (default: the
    checkout's data_usa/) and the language's text patch JSON; returns the number of rects."""
    import gfx_es, port_fonts, area000 as A, cyrillic as CY
    from gfx_es import tryagain as TA
    data = data or os.path.join(ROOT, "data_usa")
    patch = patch or os.path.join(ROOT, "patches", "%s_test.tombipatch.json" % LANG)
    rd = lambda name: open(os.path.join(data, *name.split("/")), "rb").read()
    SHOW = bool(os.environ.get("SHOW"))
    rects = []

    lp = rd(LIST_FILE)
    li = lambda u, v: (lp[(LIST_ROW + v) * LIST_STRIDE + (u >> 1)] >> (4 * (u & 1))) & 15
    lcell = lambda u, v: [[li(u + c, v + r) for c in range(8)] for r in range(16)]

    def letter(ch):
        """Letter of the list font."""
        if ch == "?":                    # not in the list font: the English strip's own (its 10th cell, UV table of
            hud = A.read_resource(HUD, data)   # SCUS_942.36 at 0x6F496, as runtime/launcher_exit.c reads it)
            exe = rd("SCUS_942.36"); u, v = exe[0x6F496 + 2 * 9], exe[0x6F496 + 2 * 9 + 1]
            return [[(hud[(v + r) * 128 + ((u + c) >> 1)] >> (4 * ((u + c) & 1))) & 15 for c in range(8)]
                    for r in range(16)]
        if "A" <= ch <= "Z": return lcell((ord(ch) - 0x40) * 8, 64)
        if "a" <= ch <= "z": return lcell((ord(ch) - 0x60) * 8 + 8, 80)
        if " " < ch < "@": return lcell((ord(ch) - 0x20) * 8, 48)
        if ch == "ź":                    # z-acute: a two-row acute over the small z
            o = letter("z")
            o[3][4], o[3][5], o[4][3], o[4][4] = 1, 3, 1, 3
            return o
        if ch == "ę":                    # e-ogonek: a tail under the e
            o = letter("e")
            o[14][5], o[14][6], o[15][6], o[15][7] = 3, 1, 1, 4
            return o
        raise ValueError("pause strip: no way to draw %r" % ch)

    def cyr(ch, font):                        # Russian: the font's Latin twin, else tools/cyrillic.py's letter
        return font(CY.LATIN[ch]) if ch in CY.LATIN else CY.big(ch, font("e" if ch == "\u0451" else "E"))

    def drawn(ch):                            # Armenian: the font at 13 px, baseline on row 13, the strip's greys
        from PIL import Image, ImageDraw, ImageFont
        ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono.ttf"), 13)
        im = Image.new("L", (8, 18), 0); ImageDraw.Draw(im).text((0, -1), ch, font=ft, fill=255)
        G = ((.45, 1), (.34, 3), (.26, 4), (.19, 5), (.12, 2))
        return [[next((v for t, v in G if im.getpixel((x, y)) / 255.0 >= t), 0) for x in range(8)] for y in range(16)]

    strip = json.load(open(patch, encoding="utf-8")).get("menus", {}).get("EXE/MAIN0.EXE", {}).get("pauseStrip")
    if strip:
        cells = [(drawn(c) if 0x0531 <= ord(c) <= 0x058F else cyr(c, letter) if CY.is_cyrillic(c) else letter(c)) for c in strip]
        cells += [[[0] * 8 for _ in range(16)]] * (32 - len(cells))
        grid = [sum((c[r] for c in cells), []) for r in range(16)]
        rects.append((256, 400, grid, TA.key(A.read_resource(HUD, data))))
        if SHOW:
            for r in grid: print("".join(".123456789abcdef"[v] for v in r)[:8 * len(strip)])

    # ---- the Select screen's wooden tabs and leaf buttons (pictures, not text): the screen's page is the first 256
    # texels of every row of the list font's file, the same texels as PAL's English SYSTEM/A10301.000, at the same place
    # in VRAM (64,0).  menu.py's composer rewrites each label in its own rect with the words of its NEW table; with one
    # language on the disc it finds fewer letters there and draws the rest from the free font.
    import menu as M, subscreen_glyphs as G
    if LANG in M.NEW:
        mp = b"".join(lp[r * LIST_STRIDE:r * LIST_STRIDE + 128] for r in range(256))
        M.pages = {1: mp}
        M.table, M.cleans = G.build(M.pages)
        M.OWN_FIRST = {("tab", "i"), ("leaf", "r")}      # the English page's only copies lean or drag a neighbour
        M.NUDGE = {}                                     # (tuned for the PAL disc's letters)
        mkey = gfx_es.page_key(mp, 128, 64, 0, 0, 0, 256, 16)
        for (font, slot), text in M.NEW[LANG].items():
            u, v, w, h = G.FONTS[font]["slots"][slot]
            rects.append((64 + u // 4, v, [list(r) for r in M.compose(font, slot, 1, text)[0]], mkey))

    # ---- the lists' own letters: the USA font (8x16 cells of the Select page, VRAM (64,0): v 152 marks and digits,
    # 168 capitals, 184 small letters) has no accented letters and its page no free room, so the patch writes them as
    # glyphs USA_NEW + k (tools/subscreen_text.py usa_chars) and the port draws cell k of the rows from (128,56), free
    # room of the next page.  Polish: built from the font's letters; Armenian: drawn from the free system font.
    import subscreen_text as SS
    spec = json.load(open(patch, encoding="utf-8")).get("menus", {}).get("SYSTEM/D0SPSUB.BIN") or {}
    new = sorted(SS.usa_chars(spec).items(), key=lambda cg: cg[1])
    if new:
        fp = b"".join(lp[r * LIST_STRIDE + 128:r * LIST_STRIDE + 256] for r in range(256))     # the page at (128,0)
        base = lambda ch: letter(ch)
        ACUTE = ([0, 0, 0, 0, 1, 3, 0, 0], [0, 0, 0, 1, 3, 0, 0, 0])
        DOT = ([0, 0, 0, 1, 3, 0, 0, 0], [0, 0, 0, 1, 3, 0, 0, 0])

        def marked(b, mark, small):
            """Letter with an accent."""
            rows = [r for r in b if any(r)]; top = next(i for i, r in enumerate(b) if any(r))
            o = [[0] * 8 for _ in range(16)]
            if small:                                   # the mark over the letter, which keeps its height
                for k, r in enumerate(mark): o[top - 3 + k] = list(r)
                for k, r in enumerate(rows): o[top + k] = r
            else:                                       # a capital: the mark on its first rows, the letter two rows shorter
                n, m = len(rows), len(rows) - len(mark)
                body = [rows[min(n - 1, (k * n + m // 2) // m)] for k in range(m)]
                for k, r in enumerate(mark): o[top + k] = list(r)
                for k, r in enumerate(body): o[top + len(mark) + k] = r
            return o

        def tail(b):                                    # the ogonek: two texels under the letter's right foot
            o = [list(r) for r in b]; low = max(i for i, r in enumerate(o) if any(r))
            foot = max(x for x in range(8) if o[low][x])
            for k, (dx, v) in enumerate(((-1, 3), (0, 1))):
                x = min(foot + dx + k, 7)
                if low + 1 + k < 16: o[low + 1 + k][x - 1], o[low + 1 + k][x] = v, 1
            return o

        def stroke(b, small):                           # the l's slash
            o = [list(r) for r in b]
            for (x, y), v in ({(5, 6): 3, (4, 6): 1, (4, 7): 1, (2, 8): 1, (2, 9): 3} if small else
                              {(4, 6): 3, (3, 6): 1, (3, 7): 1, (0, 8): 1, (0, 9): 3}).items(): o[y][x] = v
            return o

        BUILT = {"Ą": lambda: tail(base("A")), "ą": lambda: tail(base("a")), "Ę": lambda: tail(base("E")), "ę": lambda: tail(base("e")),
                 "Ł": lambda: stroke(base("L"), 0), "ł": lambda: stroke(base("l"), 1),
                 "Ż": lambda: marked(base("Z"), DOT, 0), "ż": lambda: marked(base("z"), DOT, 1)}
        for cap, low in ("Ćć", "Ńń", "Śś", "Źź", "Óó"):
            BUILT[cap] = (lambda c=cap: marked(base("CNSZO"["ĆŃŚŹÓ".index(c)]), ACUTE, 0))
            BUILT[low] = (lambda c=low: marked(base("cnszo"["ćńśźó".index(c)]), ACUTE, 1))
        cells = []
        for ch, g in new:
            if ch in BUILT: cells.append(BUILT[ch]())
            elif CY.is_cyrillic(ch): cells.append(cyr(ch, base))
            elif 0x0531 <= ord(ch) <= 0x058F: cells.append(drawn(ch))
            else: raise ValueError("list font: no way to draw %r" % ch)
        nrows = (len(cells) + 31) // 32
        cells += [[[0] * 8 for _ in range(16)]] * (nrows * 32 - len(cells))
        lg = []
        for row in range(nrows):
            lg += [sum((cells[row * 32 + k][r] for k in range(32)), []) for r in range(16)]
        rects.append((128, 56, lg, gfx_es.page_key(fp, 128, 128, 0, 0, 0, 128, 16)))
        if SHOW:
            for r in lg: print("".join(".123456789abcdef"[v] for v in r)[:8 * min(len(new), 32)])

    # ---- the small font's own letters (the place names of the warp popup; tools/subscreen_text.py usa_small_chars):
    # 8x8 cells from (160,0), right of the font in its own page, or 8x16 cells for a tall language.  Polish: the
    # font's letters with the marks, a capital shortened under its mark; Armenian: one capital per letter, 7x11.
    small = sorted({g: c for c, g in sorted(SS.usa_small_chars(spec).items(), reverse=True)}.items())
    if small:
        fp = b"".join(lp[r * LIST_STRIDE + 128:r * LIST_STRIDE + 256] for r in range(256))
        tall = small[0][0] >= SS.USA_TALL
        ink = lambda v: v in (1, 2)

        def scell(ch):
            """Letter of the small font."""
            g = struct.unpack("<h", SS.usa_small_encode(ch, {}))[0] - 90
            return [[(lambda v: v if ink(v) else 0)((fp[(8 * (g // 16) + r) * 128 + (((g % 16) * 8 + c) >> 1)] >> (4 * (c & 1))) & 15)
                     for c in range(8)] for r in range(8)]

        def squeeze(rows, n):
            """Removes n rows from a letter."""
            rows = [list(r) for r in rows]
            for _ in range(n):
                k = min(range(1, len(rows) - 1), key=lambda i: (sum(a != c for a, c in zip(rows[i], rows[i - 1])), abs(i - len(rows) // 2)))
                del rows[k]
            return rows
        S_ACUTE = ([0, 0, 0, 0, 1, 2, 0, 0], [0, 0, 0, 1, 2, 0, 0, 0])
        S_DOT = ([0, 0, 0, 1, 2, 0, 0, 0], [0] * 8)

        def s_mark(ch, mark):
            """Small font: letter with an accent."""
            rows = [r for r in scell(ch) if any(r)]
            room = 8 - len(mark)
            body = squeeze(rows, max(0, len(rows) - room))
            return [list(r) for r in mark] + [[0] * 8] * (room - len(body)) + body

        def s_tail(ch):
            """Small font: letter with a tail."""
            c = scell(ch); rows = [r for r in c if any(r)]; top = next(i for i, r in enumerate(c) if any(r))
            body = squeeze(rows, 1) if top + len(rows) >= 8 else rows
            foot = max(x for x in range(8) if body[-1][x] == 1)
            t = [0] * 8; t[max(0, foot - 1)] = 2; t[foot] = 1
            out = [[0] * 8] * top + body + [t]
            return out + [[0] * 8] * (8 - len(out))

        def s_stroke(ch, stem):
            """Small font: letter with a stroke."""
            c = scell(ch)
            for (x, y), v in {(stem + 2, 2): 2, (stem + 1, 3): 1, (stem - 2, 5): 1 if stem >= 2 else 0}.items():
                if 0 <= x < 8 and v: c[y][x] = v
            return c
        SB = {"Ą": lambda: s_tail("A"), "ą": lambda: s_tail("a"), "Ę": lambda: s_tail("E"), "ę": lambda: s_tail("e"),
              "Ł": lambda: s_stroke("L", 1), "ł": lambda: s_stroke("l", 4), "Ż": lambda: s_mark("Z", S_DOT[:1]), "ż": lambda: s_mark("z", S_DOT)}
        for cap, low, a, z in zip("ĆŃŚŹÓ", "ćńśźó", "CNSZO", "cnszo"):
            SB[cap] = (lambda a=a: s_mark(a, S_ACUTE)); SB[low] = (lambda z=z: s_mark(z, S_ACUTE))

        def s_drawn(ch):                         # a capital (or mark) from the free font, 7x11 in an 8x16 cell
            from PIL import Image, ImageDraw, ImageFont
            ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSans.ttf"), 40)
            x0, y0, x1, y1 = ft.getbbox(ch); cy0 = ft.getbbox("\u0540")[1]; base = ft.getmetrics()[0]
            im = Image.new("L", (x1 - x0, base - cy0), 0); ImageDraw.Draw(im).text((-x0, -cy0), ch, font=ft, fill=255)
            letter = 0x0531 <= ord(ch) <= 0x0556
            w, hh = (7, 11) if letter else (3, 7)
            sm = im.resize((w, hh), Image.LANCZOS).load()
            o = [[0] * 8 for _ in range(16)]
            for y in range(hh):
                for x in range(w):
                    v = sm[x, y] / 255.0
                    o[(2 if letter else 6) + y][x] = 1 if v >= .36 else 2 if v >= .2 else 0
            return o
        for c in CY.LATIN: SB[c] = lambda c=c: scell(CY.LATIN[c])
        for c in CY.CAPS + CY.LOWS: SB[c] = lambda c=c: CY.small(c)
        ch_h = 16 if tall else 8
        scells = [(s_drawn(c) if tall else SB[c]()) for g, c in small]
        srows = (len(scells) + 15) // 16
        scells += [[[0] * 8 for _ in range(ch_h)]] * (srows * 16 - len(scells))
        sg = []
        for row in range(srows):
            sg += [sum((scells[row * 16 + k][r] for k in range(16)), []) for r in range(ch_h)]
        rects.append((160, 0, sg, gfx_es.page_key(fp, 128, 128, 0, 0, 0, 128, 16)))
        # the same cells where the memory card screen loads the page (VRAM (256,0)); its spec's letters are the same
        rects.append((288, 0, [list(r) for r in sg], gfx_es.page_key(fp, 128, 256, 0, 0, 0, 128, 16)))
        if SHOW:
            for r in sg: print("".join(".123456789abcdef"[v] for v in r))

    # ---- the options screens (tools/menu_text.py usa_plan): the own letters of the labels as 8x16 cells from (576,144),
    # free rows of the big font's page (SYSTEM/A00029A.000), and those of the help lines' small font as cells from
    # (162,104) of the page at (128,0), 8x8, or 8x16 for a tall language
    import menu_text as MT
    ospec = json.load(open(patch, encoding="utf-8")).get("menus", {}).get("SYSTEM/O0PTSUB0.BIN") or {}
    if ospec.get("options") and new and small:
        _, _, _, obig, osmall, _, _, otall = MT.usa_plan(rd("SYSTEM/OPTSUB00.BIN"), ospec, LANG)
        op = rd("SYSTEM/A00029A.000")

        def ocell(ch):
            """Letter of the outline font."""
            g = ord(ch) - 32 if ord(ch) < 64 else ord(ch) - 33
            u, v = (8 * g, 0) if g < 31 else (8 * (g - 31), 16) if g < 62 else (8 * (g - 62), 32)
            return [[(op[(v + r) * 128 + ((u + c) >> 1)] >> (4 * ((u + c) & 1))) & 15 for c in range(8)] for r in range(16)]
        OB = {"Ą": lambda: tail(ocell("A")), "Ę": lambda: tail(ocell("E")), "Ł": lambda: stroke(ocell("L"), 0),
              "Ż": lambda: marked(ocell("Z"), DOT, 0), "ą": lambda: tail(ocell("a")), "ę": lambda: tail(ocell("e")),
              "ł": lambda: stroke(ocell("l"), 1), "ż": lambda: marked(ocell("z"), DOT, 1)}
        for cap, low, a, z in zip("ĆŃŚŹÓ", "ćńśźó", "CNSZO", "cnszo"):
            OB[cap] = (lambda a=a: marked(ocell(a), ACUTE, 0)); OB[low] = (lambda z=z: marked(ocell(z), ACUTE, 1))

        for c in CY.CAPS + CY.LOWS: OB[c] = lambda c=c: cyr(c, ocell)

        def cap_drawn(ch):                       # an Armenian capital 7x12 in the cell, as the PAL pack draws the labels' ones
            from PIL import Image, ImageDraw, ImageFont
            ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono.ttf"), 96)
            x0, y0, x1, y1 = ft.getbbox(ch); cy0 = ft.getbbox("\u0540")[1]; base_ = ft.getmetrics()[0]
            im = Image.new("L", (x1 - x0, base_ - cy0), 0); ImageDraw.Draw(im).text((-x0, -cy0), ch, font=ft, fill=255)
            sm = im.resize((7, 12), Image.LANCZOS).load()
            o = [[0] * 8 for _ in range(16)]
            for y in range(12):
                for x in range(7):
                    o[2 + y][x] = next((v for t, v in ((.42, 1), (.32, 3), (.25, 4), (.19, 5), (.13, 2)) if sm[x, y] / 255.0 >= t), 0)
            return o
        if obig:
            cells = [(cap_drawn(c) if 0x0531 <= ord(c) <= 0x058F else OB[c]()) for c in obig]
            n = (len(cells) + 31) // 32
            cells += [[[0] * 8 for _ in range(16)]] * (n * 32 - len(cells))
            g = []
            for row in range(n):
                g += [sum((cells[row * 32 + k][r] for k in range(32)), []) for r in range(16)]
            rects.append((576, 144, g, gfx_es.page_key(op, 128, 576, 0, 0, 0, 256, 16)))
        if osmall:
            hh = 16 if otall else 8
            cells = [(s_drawn(c) if otall else SB[c]()) for c in osmall]
            n = (len(cells) + 14) // 15
            cells += [[[0] * 8 for _ in range(hh)]] * (n * 15 - len(cells))
            g = []
            for row in range(n):
                g += [sum((cells[row * 15 + k][r] for k in range(15)), []) for r in range(hh)]
            rects.append((162, 104, g, gfx_es.page_key(fp, 128, 128, 0, 0, 0, 128, 16)))

    # ---- the title screen (tools/menu_text.py usa_title_plan): its texts' letters with the dark rim of the title font
    # (SYSTEM/A000131.000 at VRAM (384,0)), which has the rimmed letters of the English texts only.  The cells go to the
    # free rows from v 216.  Polish: the missing plain letters drawn in the font's strokes (verticals two texels wide
    # with a shade, horizontals one), b from the font's d, the marks added to its S and E; Armenian: capitals from the
    # free system font, 10x11 of fill in 12 px cells, as the PAL pack draws them.
    if ospec.get("title"):
        _, _, _, _, town, _, tw = MT.usa_title_plan(rd("SYSTEM/OPTSUB00.BIN"), ospec, LANG)
        tp = rd("SYSTEM/A000131.000")
        TFILL = (1, 2, 3, 4, 5)

        def tcell(ch):
            """Letter of the title font."""
            g = ord(ch) - 32 if ord(ch) < 64 else ord(ch) - 33
            u, v = (8 * g, 152) if g < 31 else (8 * (g - 31), 168) if g < 62 else (8 * (g - 62), 184)
            return [[(tp[(v + r) * 128 + ((u + c) >> 1)] >> (4 * ((u + c) & 1))) & 15 for c in range(8)] for r in range(16)]

        def rim(o, diag=15):                     # the font's rim: f beside the fill, e at its corners
            w = len(o[0])
            fill = [(x, y) for y in range(16) for x in range(w) if o[y][x] in TFILL]
            for x, y in fill:
                for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
                    if 0 <= x + dx < w and 0 <= y + dy < 16 and o[y + dy][x + dx] == 0: o[y + dy][x + dx] = diag
            for x, y in fill:
                for dx, dy in ((-1, 0), (0, -1), (1, 0), (0, 1)):
                    if 0 <= x + dx < w and 0 <= y + dy < 16 and o[y + dy][x + dx] not in TFILL: o[y + dy][x + dx] = 15
            return o

        def hand(rows, top=3):                   # six columns of fill from column 1
            o = [[0] * 8 for _ in range(16)]
            for k, r in enumerate(rows):
                for x, c in enumerate(r):
                    if c != ".": o[top + k][1 + x] = int(c)
            return rim(o, 14)
        def tsqueeze(rows, n):                   # n rows out: the ones most like the row above
            rows = [list(r) for r in rows]
            for _ in range(n):
                k = min(range(2, len(rows) - 2), key=lambda i: (sum(x != y for x, y in zip(rows[i], rows[i - 1])), abs(i - len(rows) // 2)))
                del rows[k]
            return rows
        fill_of = lambda ch: [[v if v in TFILL else 0 for v in r] for r in tcell(ch)]

        def t_b():                               # the d mirrored, the shade of its bare stem kept on the right
            o = [r[::-1] for r in fill_of("d")]
            for r in o:
                if sum(1 for v in r if v) == 2:
                    x = next(i for i, v in enumerate(r) if v)
                    r[x], r[x + 1] = 1, 3
            return rim(o, 14)

        def t_l():                               # the d's stem alone, centred
            o = [[0] * 8 for _ in range(16)]
            for y, r in enumerate(fill_of("d")):
                if r[5] or r[6]: o[y][3], o[y][4] = 1, 3
            return rim(o, 14)

        def t_u():                               # the o open at the top
            f = fill_of("o"); mid = f[9]
            o = [[0] * 8 for _ in range(16)]
            for y in range(6, 12): o[y] = list(mid)
            o[12], o[13] = list(f[12]), list(f[13])
            return rim(o, 14)

        def t_acute(ch):                         # a two-row acute on top, the letter two rows shorter under it
            f = fill_of(ch); rows = [r for r in f if any(r)]; top = next(i for i, r in enumerate(f) if any(r))
            body = tsqueeze(rows, 2)
            o = [[0] * 8 for _ in range(16)]
            o[top - 1][4], o[top - 1][5], o[top][3], o[top][4] = 1, 4, 1, 4
            for k, r in enumerate(body): o[top + 2 + k] = list(r)
            return rim(o, 14)

        def t_tail(ch):                          # the letter a row shorter, a hook under its right foot
            f = fill_of(ch); rows = [r for r in f if any(r)]; top = next(i for i, r in enumerate(f) if any(r))
            body = tsqueeze(rows, 1)
            o = [[0] * 8 for _ in range(16)]
            for k, r in enumerate(body): o[top + k] = list(r)
            y = top + len(body) - 1
            fx = max(x for x in range(8) if o[y][x])
            o[y + 1][fx - 1], o[y + 1][fx] = 4, 1
            return rim(o, 14)

        def t_stroke():
            """Title font: L with a stroke."""
            o = fill_of("L")
            for x, y in ((3, 8), (4, 7), (5, 6), (0, 9)): o[y][x] = 1
            return rim(o, 14)
        TB = {"J": lambda: hand(("....14", "....14", "....14", "....14", "....14", "....14", "....14", "14..14", "14..14", "411114", ".4114.")),
              "Z": lambda: hand(("111111", "....14", "....14", "...14.", "...14.", "..14..", "..14..", ".14...", ".14...", "14....", "111111")),
              "Y": lambda: hand(("14..14", "14..14", "14..14", "41..14", ".1414.", ".4114.", "..14..", "..14..", "..14..", "..14..", "..14..")),
              "b": t_b, "l": t_l, "u": t_u, "Ł": t_stroke}
        for c in CY.TITLE_OWN + "K": TB[c] = lambda c=c: CY.title(c)
        Zc = TB["Z"]
        for cap, a in zip("ĆŃŚÓ", "CNSO"):
            TB[cap] = (lambda a=a: t_acute(a))
        TB["Ą"], TB["Ę"] = (lambda: t_tail("A")), (lambda: t_tail("E"))

        def t_z(mark):                           # Z has no rimmed cell on the disc: the mark over the hand-drawn one
            z = [[v if v in TFILL else 0 for v in r] for r in Zc()]
            rows = tsqueeze([r for r in z if any(r)], 2)
            o = [[0] * 8 for _ in range(16)]
            if mark == "acute": o[2][4], o[2][5], o[3][3], o[3][4] = 1, 4, 1, 4
            else: o[3][3], o[3][4] = 1, 4
            for k, r in enumerate(rows): o[5 + k] = list(r)
            return rim(o, 14)
        TB["Ź"], TB["Ż"] = (lambda: t_z("acute")), (lambda: t_z("dot"))

        def t_drawn(ch):                         # an Armenian capital, 10x11 of fill, rimmed on every side
            from PIL import Image, ImageDraw, ImageFont
            ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono.ttf"), 96)
            x0, y0, x1, y1 = ft.getbbox(ch); cy0 = ft.getbbox("\u0540")[1]; base_ = ft.getmetrics()[0]
            im = Image.new("L", (x1 - x0, base_ - cy0), 0); ImageDraw.Draw(im).text((-x0, -cy0), ch, font=ft, fill=255)
            sm = im.resize((10, 11), Image.LANCZOS).load()
            o = [[0] * 12 for _ in range(16)]
            for y in range(11):
                for x in range(10):
                    if sm[x, y] >= 70: o[3 + y][1 + x] = 1
            return rim(o, 15)
        if town:
            cells = [(t_drawn(c) if 0x0531 <= ord(c) <= 0x058F else TB[c]()) for c in town]
            wide = 256
            tg = [[0] * wide for _ in range(16 * (1 + MT.usa_title_cell(len(cells) - 1, tw)[1] // 16 - MT.USA_TITLE_V // 16))]
            for k, c in enumerate(cells):
                u, v = MT.usa_title_cell(k, tw)
                for r in range(16):
                    tg[v - MT.USA_TITLE_V + r][u:u + tw] = c[r]
            rects.append((384, MT.USA_TITLE_V, tg, gfx_es.page_key(tp, 128, 384, 0, 0, 152, 256, 16)))
            if SHOW:
                for r in tg: print("".join(".123456789abcdef"[v] for v in r)[:tw * len(cells)])

    # ---- the loading word, the memory card screen's title words (LOAD / SAVE) and TRY AGAIN, as tools/gfx_preview/
    # newlangs.py draws them for the PAL disc: the same rects, keys and code hooks.  The USA disc has the same pictures:
    # the loading page is SYSTEM/A00030.000 (PAL's A00900.000), HUD page SYSTEM/A00003.GAM (PAL's A10003.GAM), and the
    # memory card page is the first 768 texels of every row of SYSTEM/A00017.000 (512 bytes a row; PAL's A00400.000 is
    # 384 bytes a row), at the same place in VRAM.
    import newlangs as N
    from gfx_es import cargando as C, cargar_guardar as CG
    if LANG in N.LANGS:
        card = rd("SYSTEM/A00017.000")
        N.raw = rd("SYSTEM/A00030.000")
        N.p4 = b"".join(card[r * 512:r * 512 + 384] for r in range(256))
        N.gam = A.read_resource(HUD, data)
        N.L = C._letters(N.raw)
        N.TL = TA.cut_letters(N.px)
        g = N.loading(N.LANGS[LANG]["loading"], N.LANGS[LANG].get("loading_top"))
        xs = [x for r in g for x, v in enumerate(r) if v]; ys = [y for y, r in enumerate(g) if any(r)]
        x0, y0 = min(xs), min(ys); w = (max(xs) - x0 + 1 + 3) // 4 * 4; h = max(ys) - y0 + 1
        rects.append((C.VRAM_X, C.VRAM_Y, [[r[x0 + x] if x0 + x < len(r) else 0 for x in range(w)] for r in g[y0:y0 + h]], C.key(N.raw)))
        for _r in N.bands(LANG, *N.LANGS[LANG]["bands"]):
            rects.append((_r[0], _r[1], N.rect_grid(_r), CG.key(N.p4)))
        _g = N.painted(N.LANGS[LANG]["painted"], {"pl": 200, "ru": 400}.get(LANG, 300))
        _w = len(_g[0]); assert _w <= 116 and not any(any(r) for r in _g[32:])
        _pad = (116 - _w) // 2
        rects.append((TA.VRAM_X, TA.VRAM_Y, [[0] * _pad + r + [0] * (116 - _w - _pad) for r in _g[:32]], TA.key(N.gam)))

    if LANG in ("ru", "hy"):             # the title's logo, in the language's letters
        import logo_ru, logo_hy
        logo = logo_hy if LANG == "hy" else logo_ru
        rects += logo.rects(rd("SYSTEM/A00012.000"), rd("SYSTEM/A00013.000"), False)
        rects += logo.card_rects([(rd("SYSTEM/A00017.000"), rd("SYSTEM/A00018.000"), 512),
                                  (rd("SYSTEM/A00019.000"), rd("SYSTEM/A00020.000"), 512)],
                                 rd("SYSTEM/A00012.000"), rd("SYSTEM/A00013.000"), False)

    b = bytearray(b"TBTK" + struct.pack("<I", len(rects)))
    for x, y, g, (kx, ky, kw, kh, kwords) in rects:
        w = len(g[0]); words = [r[i] | r[i+1] << 4 | r[i+2] << 8 | r[i+3] << 12 for r in g for i in range(0, w, 4)]
        b += struct.pack("<8HI", x, y, w // 4, len(g), kx, ky, kw, kh, gfx_es.fnv1a(struct.pack("<%dH" % len(kwords), *kwords)))
        b += struct.pack("<%dH" % len(words), *words)
    with open(out + ".part", "wb") as f:
        f.write(b)
    os.replace(out + ".part", out)
    return len(rects)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    print("%d rects" % build(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "pl", sys.argv[3] if len(sys.argv) > 3 else None))
