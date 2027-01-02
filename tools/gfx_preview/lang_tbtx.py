"""A --patch-tex pack (TBTK) with the drafts of a new language for the port, to try them in the game (--gfx-loc):
  * the loading word (newlangs.py) at the NOW LOADING page;
  * the capitals the title font lacks, over cells the language's texts do not use (A-grave ..., glyphs 96.. of
    SYSTEM/OnPTSUB0's TITLE_FONT, written "{96}" ... in the patch's title strings).  Polish: built from the font's own
    letters (the acute of O-acute, the dot of i, a tail under the right foot, a stroke across the L).  Armenian: drawn
    from a free system font (DejaVu Sans Mono Bold) with the font's fill and rim.

  python3 tools/gfx_preview/lang_tbtx.py OUT.tbtx [pl|hy] [DATA_DIR]      (SHOW=1 prints the letter grids)

build(out, lang, data, patch) is what the PC launcher calls for a testing language (tools/port_launcher.py TEST_LANGS):
everything is read from the player's extracted data/ and drawn from the DejaVu fonts (tools/port_fonts.py), nothing
is shipped.
"""
import sys, struct, os, importlib
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
for _p in (os.path.dirname(HERE), HERE):
    if _p not in sys.path:
        sys.path.insert(0, _p)


def pack_id(lang, patch):
    """What a pack was made from: this generator's code and the language's text patch (the .ver file beside the pack)."""
    import hashlib, importlib.util, marshal
    import gfx_es
    h = hashlib.sha1((lang + "\0" + gfx_es.generator_id()).encode())
    for name in ("lang_tbtx", "newlangs", "menu", "cyrillic", "logo_ru", "logo_hy", "subscreen_glyphs", "subscreen_extra_glyphs"):
        spec = importlib.util.find_spec(name)
        code = spec.loader.get_code(name) if spec and spec.loader else None
        h.update(name.encode() + b"\0" + (marshal.dumps(code) if code else b""))
    with open(patch, "rb") as f:
        h.update(f.read())
    return h.hexdigest()


def is_current(path, lang, patch):
    """True when path is the pack this generator makes for lang with that text patch (else the launcher rebuilds it)."""
    try:
        with open(path, "rb") as f:
            if f.read(4) != b"TBTK":
                return False
        return open(path + ".ver", encoding="utf-8").read().strip() == pack_id(lang, patch)
    except OSError:
        return False


def build(out, LANG, data=None, patch=None):
    """Writes the pack of the language LANG ("pl" / "hy") to out, from the extracted disc in data (default: the
    checkout's data/) and the language's text patch JSON (default: patches/<LANG>_test.tombipatch.json: its pauseStrip
    gives the pause menu's letters); returns the number of rects."""
    import newlangs as N, gfx_es, port_fonts, cyrillic as CY
    from gfx_es import cargando as C
    data = data or os.path.join(ROOT, "data")
    patch = patch or os.path.join(ROOT, "patches", "%s_test.tombipatch.json" % LANG)
    rd = lambda name: open(os.path.join(data, *name.split("/")), "rb").read()
    SHOW = bool(os.environ.get("SHOW"))
    N.init(data)
    rects = []

    # ---- the loading word
    g = N.loading(N.LANGS[LANG]['loading'], N.LANGS[LANG].get('loading_top'))
    xs = [x for r in g for x, v in enumerate(r) if v]; ys = [y for y, r in enumerate(g) if any(r)]
    x0, y0 = min(xs), min(ys); w = (max(xs) - x0 + 1 + 3) // 4 * 4; h = max(ys) - y0 + 1
    g = [[r[x0 + x] if x0 + x < len(r) else 0 for x in range(w)] for r in g[y0:y0 + h]]
    raw = rd("SYSTEM/A00900.000")
    rects.append((C.VRAM_X, C.VRAM_Y, g, C.key(raw)))

    # ---- the title font (SYSTEM/A00204.000: 256x256 4bpp at VRAM (384,0); cells of 8x16)
    TITLE_X, TITLE_V = 384, 80
    page = rd("SYSTEM/A00204.000")
    idx = lambda u, v: (page[v * 128 + (u >> 1)] >> (4 * (u & 1))) & 15
    cell = lambda u, v: [[idx(u + c, v + r) for c in range(8)] for r in range(16)]
    LAT = lambda ch: ((ord(ch) - 0x40) * 8, 48)          # '@' is the first cell of the capitals' row
    FILL = (1, 2, 3, 4, 5)

    def squeeze(body, n):                               # n rows out: the ones most like the row above
        body = [list(r) for r in body]
        for _ in range(n):
            k = min(range(2, len(body) - 2), key=lambda i: (sum(a != c for a, c in zip(body[i], body[i-1])), abs(i - len(body) // 2)))
            del body[k]
        return body

    def with_mark(base, mark):                          # the mark's rows on top, the letter a row or two shorter under it
        b = cell(*LAT(base)); rows = [r for r in b if any(r)]
        top = next(i for i, r in enumerate(b) if any(r)); end = top + len(rows)
        n = len(mark)
        body = squeeze(rows, max(0, n - top))
        o = [[0] * 8 for _ in range(16)]
        for k, r in enumerate(mark): o[end - len(body) - n + k] = list(r)
        for k, r in enumerate(body): o[end - len(body) + k] = r
        return o

    def paint(o, pts, diag=False):                                  # fill pixels with their rim
        for x, y in pts:
            if 0 <= x < len(o[0]) and 0 <= y < 16: o[y][x] = 1
        for x, y in pts:
            for dx, dy in ((-1, 0), (0, -1), (1, 0), (0, 1)) + (((-1, -1), (1, -1), (-1, 1), (1, 1)) if diag else ()):
                a, c = x + dx, y + dy
                if 0 <= a < len(o[0]) and 0 <= c < 16 and o[c][a] not in FILL: o[c][a] = 15
        return o

    oa = cell(152, 80); acute = [r for r in oa if any(r)][:3]                 # O-acute: its first three rows are the accent
    ic = cell(72, 64); irows = [r for r in ic if any(r)]
    dot = [[0] + r[:7] for r in (irows[0], irows[1], irows[3])]              # the i's dot, a row shorter, centred

    def tail(base):                                     # a small hook under the right foot
        b = cell(*LAT(base)); rows = [r for r in b if any(r)]
        top = next(i for i, r in enumerate(b) if any(r))
        body = squeeze(rows, 1)
        o = [[0] * 8 for _ in range(16)]
        for k, r in enumerate(body): o[top + k] = r
        y = top + len(body) - 1                          # the foot's rim row
        fx = max(x for x in range(8) if o[y - 1][x] in FILL)
        return paint(o, [(fx, y), (fx - 1, y + 1), (fx, y + 1)])

    def stroke():
        """Draws the letter with a stroke across it."""
        o = cell(*LAT('L'))
        return paint(o, [(3, 8), (4, 7), (5, 6), (0, 9)])

    HY_CAPS = "ՍԵՂՄՔԿԱՆՈՐԽԲՌԼԸՏ"          # glyphs 96..111: the letters of the title screen's texts

    HY_STYLE = os.environ.get("HY_STYLE", "C")         # A 6x11 bold, B 6x13 bold (8 px cells); C 10x11 regular, D 10x11 bold (12 px cells)
    HY_W, HY_H, HY_BOLD = {"A": (6, 11, 1), "B": (6, 13, 1), "C": (10, 11, 0), "D": (10, 11, 1)}[HY_STYLE]
    CELL = 8 if HY_W == 6 else 12

    def drawn(ch):                                      # a capital from the system font: HY_W x HY_H of fill inside the rim
        from PIL import Image, ImageDraw, ImageFont
        ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono%s.ttf" % ("-Bold" if HY_BOLD else "")), 96)
        x0, y0, x1, y1 = ft.getbbox(ch); cy0 = ft.getbbox("Հ")[1]; base = ft.getmetrics()[0]
        im = Image.new("L", (x1 - x0, base - cy0), 0)
        ImageDraw.Draw(im).text((-x0, -cy0), ch, font=ft, fill=255)
        sm = im.resize((HY_W, HY_H), Image.LANCZOS).load()
        o = [[0] * CELL for _ in range(16)]
        return paint(o, [(1 + x, 14 - HY_H + y) for y in range(HY_H) for x in range(HY_W) if sm[x, y] >= (100 if HY_BOLD else 70)], diag=True)

    if LANG == 'pl':
        LETTERS = [tail('A'), with_mark('C', acute), tail('E'), stroke(), with_mark('N', acute), with_mark('S', acute),
                   with_mark('Z', acute), with_mark('Z', dot)]
    elif LANG == 'ru':
        LETTERS = [CY.title(c) for c in CY.TITLE_OWN]
    else:
        LETTERS = [drawn(c) for c in HY_CAPS]
    tg = [sum((L[r] for L in LETTERS), []) for r in range(16)]
    while len(tg[0]) % 4: tg = [r + [0] for r in tg]
    if LANG == 'hy' and CELL == 12:      # wide letters: free space of the page (u 48.., v 128), their records in the patch (titleFont)
        rects.append((TITLE_X + 12, 128, tg, gfx_es.page_key(page, 128, TITLE_X, 0, 0, 48, 256, 16)))
    else:
        rects.append((TITLE_X, TITLE_V, tg, gfx_es.page_key(page, 128, TITLE_X, 0, 0, 48, 256, 16)))

    # ---- the options font (SYSTEM/A00804.000 at VRAM (576,0): thin 8x16 letters with grey edges, no rim), Polish only:
    # the same eight capitals over the same unused cells (A-grave ..., glyphs 96..103 of OPTIONS_FONT), built the way the
    # disc builds its own O-acute: the mark on the letter's first two rows and the letter two rows shorter
    if LANG == 'pl':
        op = rd("SYSTEM/A00804.000")
        oi = lambda u, v: (op[v * 128 + (u >> 1)] >> (4 * (u & 1))) & 15
        ocell = lambda u, v: [[oi(u + c, v + r) for c in range(8)] for r in range(16)]
        OCAP = lambda ch: ocell((ord(ch) - 0x40) * 8, 16)
        o_acute = ocell(152, 48)[2:4]                                       # O-acute: its accent
        o_dot = [[0] + r[:7] for r in ocell(72, 32)[2:4]]                   # the i's dot, centred
        comma = [r for r in ocell(96, 0) if any(r)][:2]

        def o_mark(base, mark):
            """Outline font: letter with an accent."""
            b = OCAP(base); rows = [r for r in b if any(r)]; top = next(i for i, r in enumerate(b) if any(r))
            body = squeeze(rows, len(mark))
            o = [[0] * 8 for _ in range(16)]
            for k, r in enumerate(mark): o[top + k] = list(r)
            for k, r in enumerate(body): o[top + len(mark) + k] = r
            return o

        def o_tail(base):                                                   # the comma's first rows under the right foot
            o = OCAP(base); low = max(i for i, r in enumerate(o) if any(r))
            foot = max(x for x in range(8) if o[low][x])
            for k, r in enumerate(comma):
                w = max(x for x in range(8) if r[x]); dx = min(foot - w + k, 7 - w)
                for x in range(8):
                    if r[x] and 0 <= x + dx < 8 and low + 1 + k < 16: o[low + 1 + k][x + dx] = r[x]
            return o

        def o_stroke():
            """Outline font: L with a stroke."""
            o = OCAP('L')
            for (x, y), v in {(4, 6): 3, (3, 6): 1, (3, 7): 1, (0, 8): 1, (0, 9): 3}.items(): o[y][x] = v
            return o

        OL = [o_tail('A'), o_mark('C', o_acute), o_tail('E'), o_stroke(), o_mark('N', o_acute), o_mark('S', o_acute),
              o_mark('Z', o_acute), o_mark('Z', o_dot)]
        og = [sum((L[r] for L in OL), []) for r in range(16)]
        rects.append((576, 48, og, gfx_es.page_key(op, 128, 576, 0, 0, 16, 256, 16)))
        if SHOW:
            for r in og: print("".join(".123456789abcdef"[v] for v in r))

    # ---- Russian: the letters the disc has no Latin twin of (cyrillic.py), as 8x16 cells over the accented rows of the
    # labels' font: capitals from u 0, v 48 (glyphs 96.. of OPTIONS_FONT).
    if LANG == 'ru':
        op = rd("SYSTEM/A00804.000")
        oi = lambda u, v: (op[v * 128 + (u >> 1)] >> (4 * (u & 1))) & 15
        ocell = lambda u, v: [[oi(u + c, v + r) for c in range(8)] for r in range(16)]
        cells = [CY.big(ch, ocell(5 * 8, 16)) for ch in CY.CAPS]
        og = [sum((L[r] for L in cells), []) for r in range(16)]
        rects.append((576, 48, og, gfx_es.page_key(op, 128, 576, 0, 0, 16, 256, 16)))
        if SHOW:
            for r in og: print("".join(".123456789abcdef"[v] for v in r))

    # ---- Armenian: the options screens' two fonts.  The capitals their texts use, drawn from the free system font:
    #   * the labels' font (A00804, as above): 8x16 cells from u 0, v 48 (glyphs 96.. of OPTIONS_FONT), letters 7x12 with
    #     the font's greys on the edges;
    #   * the help lines' small font (8x8 cells of the page at VRAM (128,0), here read from SYSTEM/A00401.000): too small
    #     for these letters, so each takes two cells one over the other (8x16 from u 0, v 24; the patch makes the records
    #     of glyphs 264.. that tall, "optionsFont"), letters 7x11.  That page keeps another picture in the same texels (values 14 / 6 under the letters),
    #     so a cell's old letter goes out by value and its background (14, drawn as nothing) stays.
    HY_OPT_BIG = "ԸՆՏՐԱՔԵՍՁՅԹՌՈՒՄԷԿԻԴՎՂԳՋՑԼ"
    HY_OPT_SMALL = "ԿՈՃԱՓԽԵԼՉՂՐՔՏԻՊՀՄՆՅՒՎԾՑ"
    if LANG == 'hy':
        from PIL import Image, ImageDraw, ImageFont
        _ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono.ttf"), 96)
        _ftb = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono-Bold.ttf"), 96)

        def cover(ch, w, h, ft=None):                   # the capital's ink coverage (0..1) in a w x h box
            ft = ft or _ft
            x0, y0, x1, y1 = ft.getbbox(ch); cy0 = ft.getbbox("Հ")[1]; base = ft.getmetrics()[0]
            im = Image.new("L", (x1 - x0, base - cy0), 0)
            ImageDraw.Draw(im).text((-x0, -cy0), ch, font=ft, fill=255)
            sm = im.resize((w, h), Image.LANCZOS).load()
            return [[sm[x, y] / 255.0 for x in range(w)] for y in range(h)]

        GREYS = ((.42, 1), (.32, 3), (.25, 4), (.19, 5), (.13, 2))        # coverage -> the labels font's value (1 solid)
        op = rd("SYSTEM/A00804.000")
        og = [[0] * (8 * len(HY_OPT_BIG)) for _ in range(16)]
        for k, ch in enumerate(HY_OPT_BIG):
            c = cover(ch, 7, 12)
            for y in range(12):
                for x in range(7): og[2 + y][8 * k + x] = next((v for t, v in GREYS if c[y][x] >= t), 0)
        while len(og[0]) % 4: og = [r + [0] for r in og]
        rects.append((576, 48, og, gfx_es.page_key(op, 128, 576, 0, 0, 16, 256, 16)))

        sp = rd("SYSTEM/A00401.000")
        si = lambda u, v: (sp[v * 128 + (u >> 1)] >> (4 * (u & 1))) & 15
        n = len(HY_OPT_SMALL); W = (8 * n + 3) // 4 * 4
        sg = [[si(u, 24 + r) for u in range(W)] for r in range(16)]      # two rows of small cells: one 8x16 cell a letter
        for k in range(n):                                # the cells' old letters out: their background values back
            for half in (0, 8):
                pat = any(sg[half + r][8 * k + x] == 14 for r in range(8) for x in range(8))
                for r in range(half, half + 8):
                    for x in range(8):
                        if sg[r][8 * k + x] in (1, 2, 3, 4, 5, 6): sg[r][8 * k + x] = 14 if pat else 0      # 6 would show as grey dots under the letters
        for k, ch in enumerate(HY_OPT_SMALL):
            c = cover(ch, 7, 11)
            for y in range(11):
                for x in range(7):
                    v = next((v for t, v in GREYS if c[y][x] >= t), 0)
                    if v: sg[y][8 * k + x] = v
        rects.append((128, 24, sg, gfx_es.page_key(sp, 128, 128, 0, 0, 8, 256, 8)))
        if SHOW:
            for r in og: print("".join(".123456789abcdef"[v] for v in r)[:120])
        if SHOW:
            for r in sg: print("".join(".123456789abcdef"[v] for v in r)[:120])

    # ---- the pause / Select menu letters: the strip of 8x16 cells at v 144 of HUD page 1 (SYSTEM/A10003.GAM at VRAM
    # (256,256)), all 32 cells, in the order of the patch's "pauseStrip" (tools/pause_text.py apply_strip).  Polish: each
    # letter from the strip of the first of the disc's nine languages that has it (their pages SYSTEM/A{n}0003.GAM), a
    # small z from the capital, W from the M turned over, the marks added.  Armenian: drawn from the free system font.
    import json as _json, area000 as _A
    from gfx_es import tryagain as _TA
    _pstrip = _json.load(open(patch, encoding="utf-8")).get("menus", {}).get("EXE/MAIN0.EXE", {}).get("pauseStrip")
    if _pstrip:
        STRIPS9 = ["EGILMNPSY?adeimnopstuvx", "ACEFGHIMNOPQRSTUabeghijnortu?", "ABDEIJKLMNOPSU\xdcabdegijklnprstu?",
                   "ACEIMNOPRSUacdegi\x01lnoprstv?", "ADEGIJKLMNPRSTUVZabdeilnoprstuvw?", "ACEGILMNPRSUadegi\xedjlmnoprstuv\xbf?",
                   "ACEGIJMNPRSUa\xe3degimnoprstv?", "ABEHJKMNOPRSTUVYa\xe4bceijkmnorstuv?y", "ADEFHIJKL\x01NOPSTU\xc6abdefgijklnoprstu"]
        # the (u, v) of code 1.. in EXE/MAINn.EXE, found by its start: eleven cells of row 144 (Rev 1 has it at 0x70b02, Rev 0,
        # the Steam game's, at 0x705ee: with Rev 1's place its letters came out as bits of other drawings, 2027-01-02)
        UVROW = bytes(b for k in range(11) for b in (k * 8, 144))
        _pages, _exes = {}, {}
        def _cell9(n, k):
            """Letter number k of a page of the 9-pixel font."""
            if n not in _pages:
                _pages[n] = _A.read_resource("SYSTEM/A%d0003" % (n + 1), data)
                exe = rd("EXE/MAIN%d.EXE" % n)
                at = exe.find(UVROW)
                if at < 0: raise ValueError("EXE/MAIN%d.EXE: no table of the pause menu's letters" % n)
                _exes[n] = exe[at:at + 128]
            pg = _pages[n]; u, v = _exes[n][2 * k], _exes[n][2 * k + 1]
            return [[(pg[(v + r) * 128 + ((u + c) >> 1)] >> (4 * ((u + c) & 1))) & 15 for c in range(8)] for r in range(16)]
        def pick(ch):
            """Finds a letter in the disc's fonts."""
            for n, st in enumerate(STRIPS9):
                if ch in st: return _cell9(n, st.index(ch))
            return None
        def p_small(cap):                     # a capital at the x-height (rows 6..13): three rows out
            b = pick(cap); rows = [r for r in b if any(r)]; body = squeeze(rows, len(rows) - 8)
            o = [[0] * 8 for _ in range(16)]
            for k, r in enumerate(body): o[6 + k] = r
            return o
        def p_letter(ch):
            """Letter for the preview, built from others when missing."""
            g = pick(ch)
            if g: return g
            if ch == "W":                     # the M turned over
                m = pick("M"); rows = [i for i, r in enumerate(m) if any(r)]
                o = [[0] * 8 for _ in range(16)]
                for k, i in enumerate(rows): o[rows[0] + k] = list(m[rows[-1] - k])
                return o
            if ch == "z": return p_small("Z")
            if ch == "\u017a":                # z-acute: the acute of the Spanish i-acute over the small z
                o = p_small("Z"); ia = pick("\xed")
                for r in (3, 4): o[r] = [0] + list(ia[r][:7])
                return o
            if ch == "\u0119":                # e-ogonek: a tail under the e
                o = [list(r) for r in pick("e")]
                o[14][5], o[14][6], o[15][6], o[15][7] = 3, 1, 1, 4
                return o
            raise ValueError("pause strip: no way to draw %r" % ch)
        def p_drawn(ch):                      # Armenian: the font at 13 px, baseline on row 13, the strip's greys
            from PIL import Image, ImageDraw, ImageFont
            ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono.ttf"), 13)
            im = Image.new("L", (8, 18), 0); ImageDraw.Draw(im).text((0, -1), ch, font=ft, fill=255)
            G = ((.45, 1), (.34, 3), (.26, 4), (.19, 5), (.12, 2))
            return [[next((v for t, v in G if im.getpixel((x, y)) / 255.0 >= t), 0) for x in range(8)] for y in range(16)]
        def p_cyr(ch):                        # Russian: the Latin twin, else cyrillic.py's
            return p_letter(CY.LATIN[ch]) if ch in CY.LATIN else CY.big(ch, pick("e" if ch == "\u0451" else "E"))
        cells = [(p_drawn(c) if 0x0531 <= ord(c) <= 0x058F else p_cyr(c) if CY.is_cyrillic(c) else p_letter(c)) for c in _pstrip]
        cells += [[[0] * 8 for _ in range(16)]] * (32 - len(cells))
        pgrid = [sum((c[r] for c in cells), []) for r in range(16)]
        hud = _A.read_resource("SYSTEM/A10003", data)
        rects.append((256, 400, pgrid, _TA.key(hud)))
        if SHOW:
            for r in pgrid: print("".join(".123456789abcdef"[v] for v in r)[:8 * len(_pstrip)])

    # ---- the sub-screens' list font: the 8x16 letters of the page at VRAM (128,0) (SYSTEM/A00401.000; rows v 64 capitals,
    # 80 small letters, 96 / 112 the accented ones, glyph = latin-1 + 140, + 74 from 0xC0).  The patch writes the new
    # letters with the glyphs of the cells they are drawn over ("listChars", tools/subscreen_text.py); LIST_CHARS below is
    # that table (print it with LIST=1).
    #   Polish: capitals over A-grave.., small ones over a-grave.. (cells 0..7 of rows 96 and 112), built from the font's
    #   own letters as the disc builds its O-acute.
    #   Armenian: its 38 capitals, 38 small letters and marks over rows 80, 96 and 112 (the small Latin letters go too).
    lp = rd("SYSTEM/A00401.000")
    li = lambda u, v: (lp[v * 128 + (u >> 1)] >> (4 * (u & 1))) & 15
    lcell = lambda u, v: [[li(u + c, v + r) for c in range(8)] for r in range(16)]
    LIST_CHARS = {}
    if LANG == 'pl':
        LCAP = lambda ch: lcell((ord(ch) - 0x40) * 8, 64)
        LLOW = lambda ch: lcell((ord(ch) - 0x60) * 8, 80)
        l_acute_c = lcell(152, 96)[3:5]                     # O-acute: its accent rows
        l_acute_s = lcell(152, 112)[3:5]                    # o-acute's
        l_dot = [[0] + r[:7] for r in lcell(72, 80)[3:5]]   # the i's dot
        l_comma = [r for r in lcell(96, 48) if any(r)][:2]

        def l_mark(b, mark, small):
            """Large font: letter with an accent."""
            rows = [r for r in b if any(r)]; top = next(i for i, r in enumerate(b) if any(r))
            o = [[0] * 8 for _ in range(16)]
            if small:                                       # the mark over the letter, which keeps its height
                for k, r in enumerate(mark): o[top - 3 + k] = list(r)
                for k, r in enumerate(rows): o[top + k] = r
            else:                                           # a capital: the mark on its first rows, the letter shorter
                body = squeeze(rows, len(mark))
                for k, r in enumerate(mark): o[top + k] = list(r)
                for k, r in enumerate(body): o[top + len(mark) + k] = r
            return o

        def l_tail(b):
            """Large font: letter with a tail."""
            o = [list(r) for r in b]; low = max(i for i, r in enumerate(o) if any(r))
            foot = max(x for x in range(8) if o[low][x])
            for k, r in enumerate(l_comma):
                w = max(x for x in range(8) if r[x]); dx = min(foot - w + k, 7 - w)
                for x in range(8):
                    if r[x] and 0 <= x + dx < 8 and low + 1 + k < 16: o[low + 1 + k][x + dx] = r[x]
            return o

        def l_stroke(b, small):
            """Large font: letter with a stroke."""
            o = [list(r) for r in b]
            for (x, y), v in ({(5, 6): 3, (4, 6): 1, (4, 7): 1, (2, 8): 1, (2, 9): 3} if small else {(4, 6): 3, (3, 6): 1, (3, 7): 1, (0, 8): 1, (0, 9): 3}).items(): o[y][x] = v
            return o

        caps = [l_tail(LCAP('A')), l_mark(LCAP('C'), l_acute_c, 0), l_tail(LCAP('E')), l_stroke(LCAP('L'), 0), l_mark(LCAP('N'), l_acute_c, 0),
                l_mark(LCAP('S'), l_acute_c, 0), l_mark(LCAP('Z'), l_acute_c, 0), l_mark(LCAP('Z'), l_dot, 0)]
        lows = [l_tail(LLOW('a')), l_mark(LLOW('c'), l_acute_s, 1), l_tail(LLOW('e')), l_stroke(LLOW('l'), 1), l_mark(LLOW('n'), l_acute_s, 1),
                l_mark(LLOW('s'), l_acute_s, 1), l_mark(LLOW('z'), l_acute_s, 1), l_mark(LLOW('z'), l_dot, 1)]
        lg = [sum((L[r] for L in caps), []) for r in range(16)] + [sum((L[r] for L in lows), []) for r in range(16)]
        rects.append((128, 96, lg, gfx_es.page_key(lp, 128, 128, 0, 0, 64, 256, 16)))
        for k, ch in enumerate("ĄĆĘŁŃŚŹŻ"): LIST_CHARS[ch] = 266 + k
        for k, ch in enumerate("ąćęłńśźż"): LIST_CHARS[ch] = 298 + k
    elif LANG == 'ru':                 # capitals over the capital accented letters, small ones over the small
        lg = []
        for row, chars in enumerate((CY.CAPS, CY.LOWS)):
            cells = [CY.big(ch, lcell(5 * 8, 80 if row else 64)) for ch in chars] + [lcell(8 * k, 96 + 16 * row) for k in range(len(chars), 32)]
            lg += [sum((c[r] for c in cells), []) for r in range(16)]
            for k, ch in enumerate(chars): LIST_CHARS[ch] = (266, 298)[row] + k
        rects.append((128, 96, lg, gfx_es.page_key(lp, 128, 128, 0, 0, 64, 256, 16)))
    elif LANG == 'hy':
        HY_ALL = [chr(c) for c in range(0x0531, 0x0557)] + [chr(c) for c in range(0x0561, 0x0587)] + ["\u0587", "\u0589", "\u055d", "\u055e", "\u055c"]
        lcells = [p_drawn(c) for c in HY_ALL] + [[[0] * 8 for _ in range(16)]] * (96 - len(HY_ALL))
        lg = []
        for row in range(3):
            lg += [sum((lcells[row * 32 + k][r] for k in range(32)), []) for r in range(16)]
        rects.append((128, 80, lg, gfx_es.page_key(lp, 128, 128, 0, 0, 64, 256, 16)))
        for k, ch in enumerate(HY_ALL): LIST_CHARS[ch] = (236, 266, 298)[k // 32] + k % 32
    if os.environ.get("LIST"):
        print(_json.dumps(LIST_CHARS, ensure_ascii=False))

    # ---- the Select screen's wooden tabs and leaf buttons (pictures, not text): each label rewritten in its own rect of
    # the screen's page (SYSTEM/A10301.000 at VRAM (64,0)) by menu.py's composer, with the words of its NEW table.
    import menu as _M, subscreen_glyphs as _G
    _M.init(data)
    if LANG in _M.NEW:
        mp = rd("SYSTEM/A10301.000")
        mkey = gfx_es.page_key(mp, 128, 64, 0, 0, 0, 256, 16)
        for (font, slot), text in _M.NEW[LANG].items():
            u, v, w, h = _G.FONTS[font]["slots"][slot]
            grid = _M.compose(font, slot, 1, text)[0]
            rects.append((64 + u // 4, v, [list(r) for r in grid], mkey))

    # ---- the small 8x8 font of the memory card screen's texts: the same page (SYSTEM/A00501.000 is A00401.000), but this
    # screen loads it at VRAM (256,0) (tpage 4); glyph g at u 8 * (g % 32), v 8 * (g / 32).
    #
    # Polish: the sixteen letters over the first eight cells of the two accented rows (glyphs 0x60.. and 0x80..), built as
    # the disc builds its own O-acute there: the mark on rows 0-1, a capital shortened under it.  CARD_CHARS is the
    # patch's "cardChars" (print it with CARD=1).
    CARD_CHARS = {}
    if LANG == 'pl':
        sc_ = lambda g: [[li(8 * (g % 32) + c, 8 * (g // 32) + r) for c in range(8)] for r in range(8)]
        SG = lambda ch: sc_(ord(ch) - 32 if ord(ch) < 0x80 else ord(ch) - 0x60)
        BG = 14                                              # the accented rows' background value

        # Tells whether a colour number is ink.
        def s_ink(v): return v in (1, 2, 3, 4, 5)
        # Small font: leaves only the letter's ink.
        def s_norm(c): return [[v if s_ink(v) else BG for v in r] for r in c]
        def s_squeeze(rows, n):
            """Removes n rows from a letter."""
            rows = [list(r) for r in rows]
            for _ in range(n):
                k = min(range(1, len(rows) - 1), key=lambda i: (sum(a != c for a, c in zip(rows[i], rows[i - 1])), abs(i - len(rows) // 2)))
                del rows[k]
            return rows
        s_acute = [r for r in s_norm(SG("\u00d3"))[:2]]     # O-acute's two accent rows
        s_dot = [[BG, BG, BG, 1, 2, BG, BG, BG], [BG] * 8]

        def s_mark(ch, mark):
            """Small font: letter with an accent."""
            c = s_norm(SG(ch)); rows = [r for r in c if any(s_ink(v) for v in r)]
            room = 8 - len(mark)                              # the letter in rows 2..7 (1..7 under a one-row mark)
            body = s_squeeze(rows, max(0, len(rows) - room))
            return [list(r) for r in mark] + [[BG] * 8] * (room - len(body)) + body

        def s_tail(ch):
            """Small font: letter with a tail."""
            c = s_norm(SG(ch)); rows = [r for r in c if any(s_ink(v) for v in r)]
            top = next(i for i, r in enumerate(c) if any(s_ink(v) for v in r))
            body = s_squeeze(rows, 1)
            foot = max(x for x in range(8) if s_ink(body[-1][x]))
            tail = [BG] * 8
            tail[max(0, foot - 1)] = 2; tail[foot] = 1
            return [[BG] * 8] * top + body + [tail]

        def s_stroke(ch, stem):
            """Small font: letter with a stroke."""
            c = s_norm(SG(ch))
            for (x, y), v in {(stem + 2, 2): 2, (stem + 1, 3): 1, (stem - 2, 5): 1 if stem >= 2 else 0}.items():
                if 0 <= x < 8 and v: c[y][x] = v
            return c

        scaps = [s_tail('A'), s_mark('C', s_acute), s_tail('E'), s_stroke('L', 1), s_mark('N', s_acute), s_mark('S', s_acute), s_mark('Z', s_acute), s_mark('Z', s_dot[:1])]   # (Z-dot: 7 rows under a one-row dot, or it reads as the small letter)
        slows = [s_tail('a'), s_mark('c', s_acute), s_tail('e'), s_stroke('l', 4), s_mark('n', s_acute), s_mark('s', s_acute), s_mark('z', s_acute), s_mark('z', s_dot)]
        sgrid = [sum((L[r] for L in scaps), []) for r in range(8)] + [sum((L[r] for L in slows), []) for r in range(8)]
        rects.append((256, 24, sgrid, gfx_es.page_key(lp, 128, 256, 0, 0, 8, 256, 8)))
        # the same letters where the Select menu loads the page (VRAM (128,0)): its small font writes the place names
        rects.append((128, 24, [list(r) for r in sgrid], gfx_es.page_key(lp, 128, 128, 0, 0, 8, 256, 8)))
        for k, ch in enumerate("ĄĆĘŁŃŚŹŻ"): CARD_CHARS[ch] = 0x60 + k
        for k, ch in enumerate("ąćęłńśźż"): CARD_CHARS[ch] = 0x80 + k
        if os.environ.get("CARD"):
            if SHOW:
                for r in sgrid: print("".join(".123456789abcdef"[v] for v in r).replace("e", "."))
    if LANG == 'ru':
        # Russian: 8x8 letters over the same two rows, in both places the page is loaded at
        W = max(len(CY.CAPS), len(CY.LOWS))
        W += W % 2
        sgrid = []
        for row, chars in enumerate((CY.CAPS, CY.LOWS)):
            cells = [CY.small(ch, 14) for ch in chars]
            cells += [[[li(8 * k + c, 24 + 8 * row + r) for c in range(8)] for r in range(8)] for k in range(len(chars), W)]
            sgrid += [sum((c[r] for c in cells), []) for r in range(8)]
            for k, ch in enumerate(chars): CARD_CHARS[ch] = (0x60, 0x80)[row] + k
        rects.append((256, 24, sgrid, gfx_es.page_key(lp, 128, 256, 0, 0, 8, 256, 8)))
        rects.append((128, 24, [list(r) for r in sgrid], gfx_es.page_key(lp, 128, 128, 0, 0, 8, 256, 8)))
        if SHOW:
            for r in sgrid: print("".join(".123456789abcdef"[v] for v in r).replace("e", "."))
    if LANG == 'hy':
        # Armenian: 8x8 cells cannot hold these letters legibly, so each of the 38 capitals (a small letter is written
        # with its capital) and the marks gets a cell two rows tall (8x16, the letter 7x11 like on the options screens)
        # over the rows of Latin and accented letters (v 8..39).  The patch's "font" records (CARD_FONT, printed with
        # CARD=1) point the glyphs 0x20.. at those cells with h 16; fixes.txt gives the screen the taller line step.
        HC = [chr(c) for c in range(0x0531, 0x0557)] + ["\u0589", "\u055d", "\u055e", "\u055c"]
        hg = [[li(u, 8 + r) for u in range(256)] for r in range(32)]
        for r0 in range(0, 32, 8):                           # the old letters out: each cell's background value back
            for x0 in range(0, 256, 8):
                pat = any(hg[r0 + r][x0 + x] == 14 for r in range(8) for x in range(8))
                for r in range(8):
                    for x in range(8): hg[r0 + r][x0 + x] = 14 if pat else 0
        CARD_FONT = {}
        for k, ch in enumerate(HC):
            letter = k < 38
            w = 7 if letter else 3
            c = cover(ch, w, 11) if letter else cover(ch, w, 7)
            r0, x0 = 16 * (k // 32), 8 * (k % 32)
            for y in range(len(c)):
                for x in range(w):
                    v = next((v for t, v in GREYS if c[y][x] >= t), 0)
                    if v: hg[r0 + (0 if letter else 4) + y][x0 + x] = v
            CARD_CHARS[ch] = 0x20 + k
            CARD_FONT["0x%X" % (0x20 + k)] = [x0, 8 + r0, 8, 16, 0]
            if letter: CARD_CHARS[chr(ord(ch) + 0x30)] = 0x20 + k
        CARD_CHARS["\u0587"] = CARD_CHARS["\u0535"]          # the ligature ev: as the capital E
        rects.append((256, 8, hg, gfx_es.page_key(lp, 128, 256, 0, 0, 0, 256, 8)))
        if os.environ.get("CARD"): print(_json.dumps(CARD_FONT))
        # The same tall letters for the Select menu's small font (the place names), where that screen loads the page
        # (VRAM (128,0)): the first 32 cells at v 8..23, the other letters and three marks at u 184.. v 24..39, right of
        # the options screen's letters (the rect at (128,24)).  POPUP_FONT: the patch's "popupFont" records.
        POPUP_FONT = {}
        pa = [r[:] for r in hg[:16]]
        pb = [[hg[16 + y][8 * k + x] for k in range(9) for x in range(8)] for y in range(16)]
        for k in range(41):
            POPUP_FONT["0x%X" % (0x20 + k)] = [8 * k, 8, 8, 16, 0] if k < 32 else [184 + 8 * (k - 32), 24, 8, 16, 0]
        rects.append((128, 8, pa, gfx_es.page_key(lp, 128, 128, 0, 0, 0, 256, 8)))
        rects.append((174, 24, pb, gfx_es.page_key(lp, 128, 128, 0, 0, 0, 256, 8)))
        if os.environ.get("CARD"): print("POPUP " + _json.dumps(POPUP_FONT))
    if os.environ.get("CARD"):
        print(_json.dumps(CARD_CHARS, ensure_ascii=False))

    # ---- the memory card screen's title words (LOAD / SAVE) and TRY AGAIN, as newlangs.py draws them: the same rects and
    # keys as the Spanish ones of tools/gfx_es (fixes.txt draws them from the rects' own sizes).
    from gfx_es import cargar_guardar as _CG
    for _r in N.bands(LANG, *N.LANGS[LANG]['bands']):
        rects.append((_r[0], _r[1], N.rect_grid(_r), _CG.key(N.p4)))
    _g = N.painted(N.LANGS[LANG]['painted'], {'pl': 200, 'ru': 400}.get(LANG, 300))
    _w = len(_g[0]); assert _w <= 116 and not any(any(r) for r in _g[32:])
    _pad = (116 - _w) // 2
    rects.append((_TA.VRAM_X, _TA.VRAM_Y, [[0] * _pad + r + [0] * (116 - _w - _pad) for r in _g[:32]], _TA.key(N.gam)))

    if LANG in ('ru', 'hy'):             # the title's logo, in the language's letters
        import logo_ru, logo_hy
        logo = logo_hy if LANG == 'hy' else logo_ru
        rects += logo.rects(rd("SYSTEM/A00202.000"), rd("SYSTEM/A00203.000"), True)
        rects += logo.card_rects([(rd("SYSTEM/A00%s00.000" % n), rd("SYSTEM/A00%s02.000" % n), 384) for n in "45"],
                                 rd("SYSTEM/A00202.000"), rd("SYSTEM/A00203.000"), True)

    b = bytearray(b"TBTK" + struct.pack("<I", len(rects)))
    for x, y, g, (kx, ky, kw, kh, kwords) in rects:
        w = len(g[0]); words = [r[i] | r[i+1] << 4 | r[i+2] << 8 | r[i+3] << 12 for r in g for i in range(0, w, 4)]
        b += struct.pack("<8HI", x, y, w // 4, len(g), kx, ky, kw, kh, gfx_es.fnv1a(struct.pack("<%dH" % len(kwords), *kwords)))
        b += struct.pack("<%dH" % len(words), *words)
    with open(out + ".part", "wb") as f:
        f.write(b)
    os.replace(out + ".part", out)
    with open(out + ".ver", "w", encoding="utf-8") as f:
        f.write(pack_id(LANG, patch) + "\n")
    return len(rects)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    print("%d rects" % build(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "pl", sys.argv[3] if len(sys.argv) > 3 else None))
