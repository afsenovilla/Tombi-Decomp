"""The --patch-tex pack (TBTK) of a testing language on the USA disc (Tomba!, SCUS-94236): the twin of lang_tbtx.py,
which reads the PAL disc.  The USA disc has one language, so nothing can be borrowed from the other languages' pages:
every letter comes from the disc's own English art, with the marks added.

Done so far:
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
    import gfx_es, port_fonts, area000 as A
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

    def drawn(ch):                            # Armenian: the font at 13 px, baseline on row 13, the strip's greys
        from PIL import Image, ImageDraw, ImageFont
        ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSansMono.ttf"), 13)
        im = Image.new("L", (8, 18), 0); ImageDraw.Draw(im).text((0, -1), ch, font=ft, fill=255)
        G = ((.45, 1), (.34, 3), (.26, 4), (.19, 5), (.12, 2))
        return [[next((v for t, v in G if im.getpixel((x, y)) / 255.0 >= t), 0) for x in range(8)] for y in range(16)]

    strip = json.load(open(patch, encoding="utf-8")).get("menus", {}).get("EXE/MAIN0.EXE", {}).get("pauseStrip")
    if strip:
        cells = [(drawn(c) if 0x0531 <= ord(c) <= 0x058F else letter(c)) for c in strip]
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
