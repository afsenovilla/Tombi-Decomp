"""Select menu labels (the wooden tabs, the leaf buttons) rewritten with the disc's own letters: a Python composer on
tools/subscreen_glyphs.py (what port2/runtime/subscreen_es.c does for Spanish), for the preview page"""
import sys, os, json, io, base64
HERE = os.path.dirname(os.path.abspath(__file__))
if os.path.dirname(HERE) not in sys.path:
    sys.path.insert(0, os.path.dirname(HERE))
import subscreen_glyphs as G, subscreen_extra_glyphs as E, port_fonts, cyrillic
from PIL import Image
pages = table = cleans = None


def init(data=None):
    """Reads the Select screen's pages from the extracted data/ folder; called before compose (lang_tbtx.build does)."""
    global pages, table, cleans
    pages = G.read_pages(data=data or os.path.join(os.path.dirname(os.path.dirname(HERE)), "data"))
    table, cleans = G.build(pages)

EXTRA = {"tab": E.TAB, "leaf": getattr(E, "LEAF", {})}
MARKED = {"ż": ("z", ("##", "##")), "ź": ("z", E.ACUTE), "ć": ("c", E.ACUTE), "ń": ("n", E.ACUTE), "ś": ("s", E.ACUTE), "ó": ("o", E.ACUTE), "ä": ("a", E.DIAERESIS), "ö": ("o", E.DIAERESIS), "ü": ("u", E.DIAERESIS), "å": ("a", (".##.", "#..#", ".##."))}

OWN_FIRST = set()     # (font, letter): ours even when the disc has one (a disc with one language: its only copy is a bad cut)

def glyph(font, ch):
    """({(dx, dy): index} relative to the pen and the baseline, advance) of a letter: the disc's, else ours"""
    if cyrillic.is_cyrillic(ch): return font_glyph(font, ch, True)      # all of one hand: not the disc's for some
    f = table["fonts"][font]; g = f["glyphs"].get(ch)
    if ch in MARKED:                       # a letter with a mark over it: the letter, then the mark in the text colour
        base, rows = MARKED[ch]; tx, adv = glyph(font, base); ti = f["text_indices"][0]
        ink = [p for p, t in tx.items() if t == ti]
        x0 = min(p[0] for p in ink); x1 = max(p[0] for p in ink); top = min(p[1] for p in ink)
        mx = x0 + (x1 - x0 + 1 - len(rows[0])) // 2 + 1; my = top - 1 - len(rows)
        mark = {(mx + x, my + y) for y, r in enumerate(rows) for x, c in enumerate(r) if c == '#'}
        tx = dict(tx); tx.update({p: ti for p in mark})
        if font == "tab":
            for (x, y) in mark: tx.setdefault((x + 1, y + 1), f["edge"])
        return tx, adv
    if g and (font, ch) not in OWN_FIRST:
        tx = G.glyph_texels(pages[g["file"]], font, g["slot"], g, cleans[(font, g["slot"])])
        return {(x - g["u"], y - g["baseline"]): t for (x, y), t in tx.items()}, g["advance"]
    if ch not in EXTRA[font]: return font_glyph(font, ch)
    base, rows = EXTRA[font][ch]
    ink = {(x, y - base) for y, r in enumerate(rows) for x, c in enumerate(r) if c == '#'}
    out = {p: f["text_indices"][0] for p in ink}
    if font == "tab":                      # the shaded edge, down-right of the ink
        for (x, y) in ink:
            if (x + 1, y + 1) not in ink: out.setdefault((x + 1, y + 1), f["edge"])
    return out, len(rows[0]) + f["gap"]

def font_glyph(font, ch, bold=False):
    """a letter neither the disc nor our hand-drawn set has (Armenian): its shape from a system font, at the lettering's
    size, as ink in the text colour (+ the tab's shaded edge); bold (Russian): the font's bold face, narrower"""
    from PIL import ImageFont, ImageDraw
    f = table["fonts"][font]; k = 8; cap = 11
    ft = ImageFont.truetype(port_fonts.dejavu("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"), int(cap * k / 0.729))
    x0, y0, x1, y1 = ft.getbbox(ch); asc = ft.getmetrics()[0]
    im = Image.new('L', (x1 - x0 + 2 * k, asc + 6 * k)); ImageDraw.Draw(im).text((k - x0, 0), ch, font=ft, fill=255, stroke_width=0 if bold else 1, stroke_fill=255)
    # narrowed to 4/5: six-letter words fit their plank without pushing the letters into each other
    im = im.resize((max(k, int(im.width * 0.74) if bold else im.width * 4 // 5), im.height), Image.LANCZOS)
    sm = im.resize((im.width // k, im.height // k), Image.BOX); base = asc // k
    ink = {(x, y - base) for y in range(sm.height) for x in range(sm.width) if sm.getpixel((x, y)) >= 120}
    mx = min(p[0] for p in ink); ink = {(x - mx, y) for x, y in ink}
    out = {p: f["text_indices"][0] for p in ink}
    if font == "tab":
        for (x, y) in ink:
            if (x + 1, y + 1) not in ink: out.setdefault((x + 1, y + 1), f["edge"])
    return out, max(p[0] for p in ink) + 2 + f["gap"] + (1 if font == "leaf" else 0) - bold      # a texel more between letters: an OCR pass reads them better

def original(font, slot, n):
    """Original letter of the menu font."""
    r = G.FONTS[font]["slots"][slot]
    return [[G.texel(pages[n], r[0] + x, r[1] + y) for x in range(r[2])] for y in range(r[3])]

TIGHT = {}      # (font, slot, language) -> texels taken off each step to make the word fit
NUDGE = {('tab', 'exit', 5, 'Terug'): {1: -2},
         ('leaf', 'sort', 1, 'Sortuj'): {0: -2, 1: -2, 2: -1, 4: 1, 5: 3}}      # (font, slot, language, text) -> {letter index: texels moved (left < 0)}

def compose(font, slot, n, text):
    """the slot's picture (indices) with `text` ("line1|line2") in place of language n's label; also how wide it is"""
    r = G.FONTS[font]["slots"][slot]; cl = cleans[(font, slot)]
    g = [row[:] for row in cl]
    lab = next(l for l in table["fonts"][font]["labels"] if l["file"] == n and l["slot"] == slot)
    xs = [gl["u"] - r[0] + k for line in lab["lines"] for gl in line["glyphs"] for k in (0, gl["w"])]
    centre = (min(xs) + max(xs)) / 2
    lines = text.split("|"); bases = [l["baseline"] - r[1] for l in lab["lines"]]
    if len(lines) == 2 and len(bases) == 1: bases = [bases[0] - 6, bases[0] + 7]
    if len(lines) == 1 and len(bases) == 2: bases = [(bases[0] + bases[1]) // 2]
    widest = 0
    for line, base in zip(lines, bases):
        gl = [glyph(font, ch) if ch != ' ' else ({}, 4) for ch in line]
        full = lambda k: sum(a - k for _, a in gl[:-1]) + (max((p[0] for p in gl[-1][0]), default=0) + 1)
        tight = 0
        while full(tight) > r[2] - 7 and tight < 2: tight += 1          # too wide for the plank / leaf: letters a texel closer
        TIGHT[(font, slot, n)] = max(TIGHT.get((font, slot, n), 0), tight)
        gl = [(tx, a - tight) for tx, a in gl]
        width = full(0)
        widest = max(widest, width); x = int(round(centre - width / 2))
        ti = table["fonts"][font]["text_indices"]
        for ink in (False, True):              # every edge first, then every letter: a neighbour's edge never eats ink
            xx = x; nudge = NUDGE.get((font, slot, n, text), {})
            for k, (tx, adv) in enumerate(gl):
                for (dx, dy), t in tx.items():
                    dx += nudge.get(k, 0)
                    if (t in ti) == ink and 0 <= xx + dx < r[2] and 0 <= base + dy < r[3]: g[base + dy][xx + dx] = t
                xx += adv
    return g, widest, r[2]

def png(grid, pal, sc=4):
    """Picture of a grid of colour numbers."""
    im = Image.new("RGB", (len(grid[0]), len(grid)))
    for y, row in enumerate(grid):
        for x, t in enumerate(row): im.putpixel((x, y), pal.get(t, (255, 0, 255)))
    return im.resize((im.width * sc, im.height * sc), Image.NEAREST)

# language file number -> [(font, slot, new text, why)]
CHANGES = {
    3: [("tab", "event", "Ereignis", 'the disc abbreviates: "Ereign."'), ("leaf", "use", "Objekt|nutzen", 'the disc abbreviates: "Obj. verw."'),
        ("leaf", "sort", "Ordnen", 'the disc abbreviates: "Sort." ("Sortieren" does not fit the leaf)')],
    5: [("tab", "item", "Voorwerp", 'the disc abbreviates: "Vrwerp."'),
        ("tab", "exit", "Terug", 'a Dutch player\'s advice (the disc says "Weg")')],
    6: [("tab", "item", "Objetos", 'already in the port (the disc says "Elmto.")'), ("leaf", "use", "Usar|objeto", 'already in the port (the disc says "Usar elmto")')],
    8: [("leaf", "use", "Använd|objekt", 'the disc abbreviates: "Anv Obj"'), ("leaf", "sort", "Sortera", 'the disc abbreviates: "Sort"')],
    9: [("tab", "event", "Handling", 'the disc abbreviates: "Handln."')],
}
# languages the disc does not have: the eight labels, written over the English page's layout
NEW = {
    "pl": {("tab", "item"): "Rzeczy", ("tab", "event"): "Zadania", ("tab", "status"): "Status", ("tab", "map"): "Mapa", ("tab", "exit"): "Wróć",
           ("leaf", "use"): "Użyj|rzeczy", ("leaf", "view"): "Zobacz", ("leaf", "sort"): "Sortuj"},
    "hy": {("tab", "item"): "Իրեր", ("tab", "event"): "Դեպքեր", ("tab", "status"): "Վիճակ", ("tab", "map"): "Քարտեզ", ("tab", "exit"): "Ելք",
           ("leaf", "use"): "Օգտվել", ("leaf", "view"): "Դիտել", ("leaf", "sort"): "Շարել"},
    "ru": {("tab", "item"): "Вещи", ("tab", "event"): "События", ("tab", "status"): "Статус", ("tab", "map"): "Карта", ("tab", "exit"): "Выход",
           ("leaf", "use"): "Приме-|нить", ("leaf", "view"): "Изучить", ("leaf", "sort"): "Сорти-|ровать"},
}
if __name__ == "__main__":
    S = sys.argv[1]
    init()
    PAL = {k: {int(i): tuple(c) for i, c in v.items()} for k, v in json.load(open(S + "/v3/pal.json")).items()}      # a palette dump of the port
    ims = []
    for n, ch in CHANGES.items():
        for font, slot, text, why in ch:
            new, w, room = compose(font, slot, n, text)
            print(G.LANG[n], font, slot, text, "width", w, "of", room, "TOO WIDE" if w > room - 4 else "")
            a = png(original(font, slot, n), PAL[font]); b = png(new, PAL[font])
            im = Image.new("RGB", (a.width + b.width + 16, a.height), (29, 43, 34)); im.paste(a, (0, 0)); im.paste(b, (a.width + 16, 0)); ims.append(im)
    W = max(i.width for i in ims); sh = Image.new("RGB", (W, sum(i.height + 8 for i in ims)), (29, 43, 34)); y = 0
    for i in ims: sh.paste(i, (0, y)); y += i.height + 8
    sh.save(S + "/menu.png")
    ims = []
    for key, labs in NEW.items():
        for (font, slot), text in labs.items():
            new, w, room = compose(font, slot, 1, text)
            print(key, font, slot, text, "width", w, "of", room, "TOO WIDE" if w > room - 4 else "", TIGHT.get((font, slot, 1)))
            ims.append(png(new, PAL[font]))
    W = max(i.width for i in ims); sh = Image.new("RGB", (W * 2 + 8, sum(i.height + 8 for i in ims[:8])), (29, 43, 34)); y = 0
    for a, b in zip(ims[:8], ims[8:]):
        sh.paste(a, (0, y)); sh.paste(b, (W + 8, y)); y += a.height + 8
    sh.save(S + "/menu_new.png")
