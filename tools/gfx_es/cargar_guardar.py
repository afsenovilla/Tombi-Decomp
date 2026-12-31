"""CARGAR / GUARDAR: the redraw of the memory card screen title (LOAD / SAVE) in the PAL disc's languages, port only.

The originals are 40x16 sprites at u=168 v=136 (LOAD) / v=120 (SAVE) of the SYSTEM/A00400 page (768x256 4bpp at VRAM x 64,
CLUT (304,499)). The letters of SAVE and LOAD are cut from them (S A V E / L O A D); the others are drawn on the letters'
horizontal colour bands (GRIDS: C, G, R, U for Spanish, then the letters the other languages need). The LOAD word goes to
u=0 v=160 and the SAVE word to u=0 v=176, free space of the same page (port/fixes.txt: memCardDrawModeTitle, which reads
the width from the loaded rect). Rows 2-3 hold the accents (Ä): drawn in the top band's colour.

WORDS[lang] = ((load word, width, letter width), (save word, width, letter width)); width 0 = the word's own, rounded up
to 4 px.  The words are the disc's own (title menu "LOAD GAME" and the save point question "Save DATA?").
"""
VRAM_X = 64
BAND = {2: 9, 3: 9, 4: 9, 5: 7, 6: 7, 7: 6, 8: 6, 9: 6, 10: 1, 11: 1, 12: 8, 13: 8}   # row -> colour of the letters' bands
AA = {9: 6, 7: 6, 6: 5, 1: 5, 8: 5}                                        # band colour -> its antialias colour

GRIDS = {
    'C': [".+######", "+#######", "##+.....", "##......", "##......", "##......", "##......", "###.....", "########", ".#######"],
    'G': [".+######", "+#######", "##+.....", "##......", "##..####", "##..####", "##....##", "###..###", "########", ".######."],
    'R': ["######..", "#######.", "##...###", "##....##", "##...###", "#######.", "######..", "##..###.", "##...###", "##....##"],
    'U': ["##....##"] * 7 + ["###..###", "########", ".######."],
    'H': ["##....##"] * 4 + ["########"] * 2 + ["##....##"] * 4,
    'I': ["##"] * 10,
    'T': ["######"] * 2 + ["..##.."] * 8,
    'N': ["##...##", "###..##", "####.##", "##+#+##", "##.####", "##..###", "##...##", "##...##", "##...##", "##...##"],
    'M': ["##....##", "###..###", "########", "##+##+##", "##.##.##", "##....##", "##....##", "##....##", "##....##", "##....##"],
    'P': ["######..", "#######.", "##...###", "##....##", "##...###", "#######.", "######..", "##......", "##......", "##......"],
    'B': ["######..", "#######.", "##...###", "##...###", "#######.", "#######.", "##...###", "##....##", "########", "#######."],
    'W': ["##....##"] * 4 + ["##.##.##", "##.##.##", "##.##.##", "########", "###++###", ".##..##."],
    'Æ': ["....+######", "...+#######", "...##.##...", "..##..##...", "..##..#####", ".##...#####", ".#######...",
          "##....##...", "##....#####", "##....#####"],
}
WIDE = {'Æ'}                                   # drawn at their own width (not narrowed to the word's letter width)
ACCENT = {'Ä': ('A', "..##.##.")}              # letter + the dots over it (rows 2-3)
# cut from the originals: letter -> (v of the sprite, first column, last column)
CUT = {'S': (120, 1, 8), 'V': (120, 21, 29), 'E': (120, 31, 38), 'L': (136, 1, 8), 'O': (136, 11, 19),
       'A': (136, 21, 29), 'D': (136, 31, 38)}

WORDS = {
    1: (("CHARGER", 0, 8), ("ENREGISTRER", 0, 7)),
    2: (("LADEN", 0, 8), ("SPEICHERN", 0, 8)),
    3: (("CARICA", 0, 8), ("SALVA", 0, 8)),
    4: (("LADEN", 0, 8), ("OPSLAAN", 0, 8)),      # a Dutch player's advice (the disc says "Laad spel" / "Bewaar data")
    5: (("CARGAR", 64, 8), ("GUARDAR", 72, 7)),
    6: (("CARREGAR", 0, 8), ("GRAVAR", 0, 8)),
    7: (("HÄMTA", 0, 8), ("SPARA", 0, 8)),
    8: (("INDLÆS", 0, 8), ("GEM", 0, 8)),
}
V_LOAD, V_SAVE = 160, 176


def key(page):
    """the original SAVE / LOAD sprites (u 168..207, v 120..151) of the page uploaded at VRAM (64,0)"""
    from gfx_es import page_key
    return page_key(page, 384, VRAM_X, 0, 168, 120, 40, 32)


def build(page, lang=5):
    """page: SYSTEM/A00400.000 as stored (384 bytes a row). Returns [(vram_x, vram_y, w_words, h, words)]."""
    idx = lambda u, v: (page[v*384+(u >> 1)] >> (4*(u & 1))) & 15

    def tomask(v0, u0=168, w=40):
        """Reads a letter of the page as rows of characters."""
        m = []
        for r in range(16):
            s = ''
            for x in range(w):
                c = idx(u0+x, v0+r); b = BAND.get(r)
                if c in (1, 6, 7, 8, 9) and c == b: s += '#'
                elif b and c == AA[b] and c != 5: s += '+'
                elif c in (1, 6, 7, 8, 9): s += '?'
                else: s += '.'
            m.append(s)
        return m

    def render(m):
        """Turns rows of characters into colour numbers."""
        w = len(m[0]); out = []
        end = max(x for r in m for x, ch in enumerate(r) if ch in '#+') + 1          # the band stops at the shadow
        ink = lambda a, b: 0 <= b < len(m) and 0 <= a < w and m[b][a] in '#+'
        for r in range(16):
            row = []
            for x in range(w):
                ch = m[r][x]
                if ch == '#': row.append(BAND[r])
                elif ch == '+': row.append(AA[BAND[r]])
                elif ink(x-1, r) or (ink(x, r-1) and (ink(x-1, r-1) or r == 14)): row.append(5)     # drop shadow
                else: row.append(12 if r >= 10 and x <= end else 0)
            out.append(row)
        return out

    masks = {v0: tomask(v0) for v0 in (120, 136)}

    def letter(ch):
        """Drawing of a letter."""
        if ch in GRIDS: return GRIDS[ch]
        v0, a, b = CUT[ch]
        return [r[a:b+1].replace('?', '#') for r in masks[v0][4:14]]

    def narrow(L, w=7):                                          # drop repeated interior columns down to w wide
        while len(L[0]) > w:
            i = next((i for i in range(2, len(L[0]) - 2) if all(r[i] == r[i+1] for r in L)), len(L[0]) // 2)
            L = [r[:i] + r[i+1:] for r in L]
        return L

    def word(text, W, lw):                                       # lw-wide letters, 1 px gap (the shadow)
        rows = [''] * 12                                          # 2 accent rows + the 10 of the letters
        for ch in text:
            base, dots = ACCENT.get(ch, (ch, ''))
            L = letter(base)
            if base not in WIDE: L = narrow(L, lw)
            top = [(dots + '.' * len(L[0]))[:len(L[0])], '.' * len(L[0])] if dots else ['.' * len(L[0])] * 2
            for i, r in enumerate(top + L): rows[i] += r + '.'
        x0 = 1                                                  # left edge of the ink at column 1, as in LOAD
        if not W: W = (x0 + len(rows[0]) + 3) // 4 * 4
        rows = ['.' * x0 + r for r in rows]; rows = [(r + '.' * W)[:W] for r in rows]
        return ['.' * W] * 2 + rows + ['.' * W] * 2

    out = []
    (lw_text, lW, llw), (sw_text, sW, slw) = WORDS[lang]
    for g, v in ((render(word(lw_text, lW, llw)), V_LOAD), (render(word(sw_text, sW, slw)), V_SAVE)):
        words = [sum(r[x+k] << (4*k) for k in range(4)) for r in g for x in range(0, len(r), 4)]
        out.append((VRAM_X, v, len(g[0]) // 4, 16, words))
    return out
