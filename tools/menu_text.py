#!/usr/bin/env python3
"""Texts of the title screen and the options menus (SYSTEM/OnPTSUB0.BIN, n = language 0..8; decomp: src/o0ptsub0/).

These are not WFM dialogues: they are glyph-id strings (s16, -3 then -1 ends one) in the overlay's data, reached through two
pointer tables (absolute addresses; the overlay's load address differs per language and is found from the data itself):

  TITLE_STRINGS[5]    titleDrawText (0 = "PRESS (START) or (x) BUTTON", 1 = copyright, 2 = TITLE_MENU_GLYPHS of the
                      carousel, 3/4 = arrows), followed by 0, 0 and TITLE_STRING_PALETTES (one palette byte per drawn glyph,
                      glyph 0 = space draws nothing and takes no byte)
  OPTIONS_STRINGS[]   optionsDrawLabel* (0..5 options rows, 6.. values, 0x14.. bottom help lines, 0x17.. controls screen)

Fonts (5-byte {u v w h big} records, TITLE_FONT / OPTIONS_FONT): a character is latin-1 minus 32 below 0x80, and
0xC0..0xFF -> 96..159 (so 'É' = 105, 'Ó' = 115, 'ó' = 147); the options font has a second, small copy of all of it at +168
(the mixed-case help lines).  A space is glyph 0 (big) / 168 (small); "{N}" writes glyph N (title: 176 = (x) button).

Edits (the "menus" section of a *.tombipatch.json, keyed by file):
  "options": {"<index>": "TEXT"}            the options strings are repacked in their own pool (index order, 4-byte aligned; a string equal
                                            to the end of one already placed points into it)
                                            and the table is rewritten: they may grow as long as the pool still holds them all
  "title":   {"<index>": {"text": T, "pal": [p, ...]}}   rewritten in place (no room to move); pal: one byte per drawn glyph,
                                            it may run past its array only into bytes that already hold the same values
  "cursorRects":    {"<i>": [x, y, w, h]}   OPTIONS_CURSOR_RECTS (green box of the options rows; 4.. also _NO_ACTUATOR)
  "optionsSprites": {"<i>": [x, y]}         OPTIONS_MENU_SPRITES (0/1 = the (x) / (o) icons of the help lines)
  "buttonSprites":  {"<i>": [x, y]}         BUTTON_CONFIG_SPRITES (same first two entries on the controls screen)
  "adjustSprites":  {"<i>": [x, y]}         SCREEN_ADJUST_SPRITES (the two icons of the screen adjust help lines)
  "optionsFont":    {"<glyph>": [u, v, w, h]} an OPTIONS_FONT record, the same way (a small 8x8 glyph may become 8x16)
  "letters":        "ru": the alphabet (tools/cyrillic.py) its {96 + k} / {264 + k} / title glyphs stand for on the USA disc
  "logo":           [[x, y, u, v, w, h], ...] the sprites the title draws the logo with (all of them, in their order), for
                    a pack that draws another logo on its page (tools/gfx_preview/logo_ru.py)
  "titleFont":      {"<glyph>": [u, v, w, h]} a TITLE_FONT record: where the glyph is on the font's page and its size (the
                                            native port's new languages draw their letters on free space of the page)
  "optionsAfter":   {"<i>": "TEXT"}         an extra string stored right behind options string i, in no
                                            table: --lang 5 of the native port draws it as the controls screen title
Positions given in the code (x of each label) are not data: the native port moves those through port/fixes.txt.

  menu_text.py dump FILE.BIN          prints the tables
"""
import re, struct, sys

import cyrillic as CY

TS_TO_RECTS = -0x6C        # OPTIONS_CURSOR_RECTS relative to TITLE_STRINGS (the same in every language)
TS_TO_TITLE_PAL = 0x1C       # the pointers of the title strings' palettes
TS_TO_OPTIONS = 0x30
TS_TO_OPT_SPRITES = 0x19C
TS_TO_BTN_SPRITES = 0x1CC
TS_TO_ADJ_SPRITES = 0x37C
SMALL = 168


class MenuError(Exception):
    """Error in the title menu's texts."""
    pass


def _u32(d, o):
    """Reads a 32-bit number."""
    return struct.unpack_from("<I", d, o)[0]


def _string(d, o):
    """Glyphs of a text."""
    g = []
    while True:
        c = struct.unpack_from("<h", d, o + 2 * len(g))[0]
        g.append(c)
        if c == -1:
            return g


class Layout:
    """Finds the texts and tables of the title menu's program."""
    def __init__(self, data):
        d = self.d = bytes(data)
        cop = d.find(struct.pack("<4h", 32, 0, 160, 161))        # "(c) 1997 ..." = TITLE_STRINGS[1]
        if cop < 0:
            raise MenuError("not a title/options overlay (OnPTSUB0.BIN)")
        for t in range(0, len(d) - 40, 4):
            v = struct.unpack_from("<10I", d, t)
            if v[5] == 0 and v[6] == 0 and v[1] - cop == v[1] - cop and all(0x80000000 < x < 0x80200000 for x in v[:5] + v[7:]):
                base = v[1] - cop
                if all(0 <= x - base < len(d) for x in v[:5] + v[7:]):
                    break
        else:
            raise MenuError("TITLE_STRINGS not found")
        self.base, self.ts = base, t
        self.title = list(v[:5])
        self.title_pal = list(v[7:10])
        o, self.options = t + TS_TO_OPTIONS, []
        while 0 <= _u32(d, o) - base < len(d):
            self.options.append(_u32(d, o))
            o += 4
        # options font: right after the title strings, up to the first options string
        self.font_t = None
        self.font_o = (self.title[4] - base + 2 * len(_string(d, self.title[4] - base)) + 3) & ~3
        self.font_o_n = (min(self.options) - base - self.font_o) // 5

    def off(self, a):
        """File offset of an address."""
        return a - self.base

    def string(self, a):
        """Glyphs of a text."""
        return _string(self.d, self.off(a))

    def width_o(self, glyphs):
        """Width of a text in the outline font."""
        w = 0
        for c in glyphs:
            if c >= 0:
                f = self.font_o + 5 * c
                if self.d[f + 4] == 0:
                    w += self.d[f + 2]
        return w


def encode(text, small=False):
    """Glyph ids of text (see the module doc). small: the options font's small copy (+168)."""
    out, i = [], 0
    while i < len(text):
        m = re.match(r"\{(-?\d+)\}", text[i:])
        if m:
            out.append(int(m.group(1)))
            i += m.end()
            continue
        ch = text[i]
        i += 1
        o = ord(ch)
        if ch == " ":
            c = 0
        elif 0x20 < o < 0x7F:
            c = o - 32
        elif 0xC0 <= o <= 0xFF:
            c = o - 0xC0 + 96
            if ch in "ÈÉ":
                c ^= 1          # the font draws 104 with the acute accent and 105 with the grave one (É = 104)
        else:
            raise MenuError("character %r has no glyph in the menu fonts" % ch)
        out.append(c + SMALL if small else c)
    return out + [-3, -1]


def decode(glyphs):
    """Turns glyphs into a text."""
    s = []
    for c in glyphs:
        if c in (-3, -1):
            continue
        k = c - SMALL if c >= SMALL and c < SMALL + 160 else c
        if k == 0:
            s.append(" ")
        elif 0 < k < 95:
            s.append(chr(k + 32))
        elif 96 <= k < 160:
            s.append(chr((k ^ 1 if k in (104, 105) else k) - 96 + 0xC0))
        else:
            s.append("{%d}" % c)
    return "".join(s)


def _short(glyphs):
    """An options string without the -3 (line break) before its -1 when that saves a word of the 4-byte aligned pool:
    titleDrawString stops at the -1, the break only moved the pen after the last glyph."""
    return glyphs[:-2] + [-1] if len(glyphs) % 2 else glyphs


def _pack(glyphs):
    """Glyphs as bytes."""
    return struct.pack("<%dh" % len(glyphs), *glyphs)


def _options_end(L):
    """File offset where the pool of the options strings ends (the disc's strings, L is the layout before the edits)."""
    return (max(a - L.base + 2 * len(L.string(a)) for a in L.options) + 3) & ~3


def _free_tail(d, lo, hi, n):
    """A 4-byte aligned place for n bytes at the end of the options strings' pool d[lo:hi] (free words there are -1)."""
    at = hi - ((n + 3) & ~3)
    if at - 2 < lo or any(b != 0xFF for b in d[at - 2:hi]):
        raise MenuError("title palettes: no %d free bytes behind the options strings" % n)
    d[at:hi] = b"\0" * (hi - at)
    return at


def _pal_room(L, i):
    """Bytes of the title string's own palette array: one a drawn glyph of the disc's string, and the padding up to the
    next string's array when that one follows at the next aligned word (Spanish "PULSA [START]": 19 + 1)."""
    p, n = L.off(L.title_pal[i]), sum(1 for c in L.string(L.title[i]) if c > 0)
    slot = ((p + n + 3) & ~3) - p
    return slot if p + slot in [L.off(x) for x in L.title_pal] else n


def apply(data, spec):
    """Returns data with the edits of spec (see the module doc) applied. Raises MenuError."""
    L = Layout(data)
    d = bytearray(data)
    base = L.base
    # options strings: repack the whole pool
    opt = spec.get("options") or {}
    if opt:
        old = [L.string(a) for a in L.options]
        new = list(old)
        for k, t in opt.items():
            i = int(k, 0)
            if not 0 <= i < len(new):
                raise MenuError("options string %s does not exist (0..%d)" % (k, len(new) - 1))
            new[i] = _short(encode(t, small=any(c >= SMALL for c in old[i] if c >= 0)))
        lo = min(L.options) - base
        hi = (max(a - base + 2 * len(g) for a, g in zip(L.options, old)) + 3) & ~3
        after = {int(k, 0): v for k, v in (spec.get("optionsAfter") or {}).items()}
        pool, ptrs = bytearray(), []
        for i, g in enumerate(new):
            b = _pack(g)
            # a string that ends another one already placed points into it; every string starts 4-byte aligned like the
            # original ones (the native port's --lang only takes aligned words for pointers, port2/runtime/lang.c)
            at = next((k for k in range(0, len(pool) - len(b) + 1, 4) if pool[k:k + len(b)] == b), -1) if i not in after else -1
            if at < 0:
                at = len(pool)
                pool += b + b"\xff\xff" * ((-len(b) // 2) % 2)
            ptrs.append(base + lo + at)
            if i in after:      # an extra string right behind string i (not in the table: the native port finds it there)
                b = _pack(_short(encode(after[i], small=any(c >= SMALL for c in g if c >= 0))))
                pool += b + b"\xff\xff" * ((-len(b) // 2) % 2)
        if len(pool) > hi - lo:
            raise MenuError("options strings: %d bytes, the pool holds %d" % (len(pool), hi - lo))
        d[lo:hi] = pool + b"\xff" * (hi - lo - len(pool))
        for i, p in enumerate(ptrs):
            struct.pack_into("<I", d, L.ts + TS_TO_OPTIONS + 4 * i, p)
    # title strings: in place
    for k, e in (spec.get("title") or {}).items():
        i = int(k, 0)
        a = L.off(L.title[i])
        room = min([L.off(x) for x in L.title if L.off(x) > a] + [len(d)]) - a
        g = encode(e["text"])
        if 2 * len(g) > room:
            raise MenuError("title string %d: %d bytes, %d of room" % (i, 2 * len(g), room))
        d[a:a + room] = _pack(g) + b"\xff" * (room - 2 * len(g))
        if "pal" in e:
            pal = bytes(e["pal"])
            if len(pal) != sum(1 for c in g if c > 0):
                raise MenuError("title string %d: %d palettes for %d glyphs" % (i, len(pal), sum(1 for c in g if c > 0)))
            p = L.off(L.title_pal[i])
            end = min([L.off(x) for x in L.title_pal if L.off(x) > p] + [p + len(pal)])
            if any(p + j < end and d[p + j] != v for j, v in enumerate(pal) if j >= _pal_room(L, i)):
                # more glyphs than its array has bytes: the array moves to what the options strings left of their pool
                p = _free_tail(d, min(L.options) - base, _options_end(L), len(pal))
                end = p + len(pal)
                struct.pack_into("<I", d, L.ts + TS_TO_TITLE_PAL + 4 * i, base + p)
            for j, v in enumerate(pal):
                if p + j < end:
                    d[p + j] = v
                elif d[p + j] != v:
                    raise MenuError("title string %d: palette %d runs past its array into a different value" % (i, j))
    for k, v in (spec.get("optionsFont") or {}).items():       # OPTIONS_FONT records {u v w h big}
        if len(v) != 4 or not 0 <= int(k, 0) < L.font_o_n:
            raise MenuError("optionsFont %s: [u, v, w, h] of a glyph 0..%d expected" % (k, L.font_o_n - 1))
        d[L.font_o + 5 * int(k, 0):L.font_o + 5 * int(k, 0) + 4] = bytes(v)
    tf = spec.get("titleFont") or {}
    if tf:                                  # TITLE_FONT records {u v w h big}: found by its first two (space, '!')
        at = bytes(d).find(bytes([0, 32, 8, 16, 0, 8, 32, 8, 16, 0]))
        if at < 0:
            raise MenuError("titleFont: TITLE_FONT not found")
        for k, v in tf.items():
            if len(v) != 4 or not 0 <= int(k, 0) < 179:
                raise MenuError("titleFont %s: [u, v, w, h] of a glyph 0..178 expected" % k)
            d[at + 5 * int(k, 0):at + 5 * int(k, 0) + 4] = bytes(v)
    logo = spec.get("logo")
    if logo:                                # the logo's sprite records {x y, u v, w h, ...}: found by their CLUT (128, 510)
        at = next((o for o in range(0, len(d) - 16 * len(logo), 2) if all(
            struct.unpack_from("<2h", d, o + 16 * i + 12) == (128, 510) for i in range(len(logo)))), -1)
        if at < 0:
            raise MenuError("logo: the title logo's sprite list not found")
        for i, (x, y, u, v, w, h) in enumerate(logo):
            struct.pack_into("<hhBBhh", d, at + 16 * i, x, y, u, v, w, h)
    for key, at, n in (("cursorRects", L.ts + TS_TO_RECTS, 4), ("optionsSprites", L.ts + TS_TO_OPT_SPRITES, 2),
                       ("buttonSprites", L.ts + TS_TO_BTN_SPRITES, 2), ("adjustSprites", L.ts + TS_TO_ADJ_SPRITES, 2)):
        size = 8 if n == 4 else 16
        for k, v in (spec.get(key) or {}).items():
            if len(v) != n:
                raise MenuError("%s %s: %d values expected" % (key, k, n))
            struct.pack_into("<%dh" % n, d, at + size * int(k, 0), *v)
    return bytes(d)


# ---- the USA disc (Tomba!, SYSTEM/OPTSUB00.BIN): one English overlay.  OPTIONS_STRINGS[45] in PAL's order; the options
# font is 170 records: 0..89 the big 8x16 font (" " 0, ASCII - 32 up to "?", ASCII - 33 from "A"; the page at VRAM
# (576,0), rows from v 128 free), 90..169 the small 8x8 font ("0".."~" as 90 + ASCII - 0x30, 169 a space; the page at
# (128,0)).  The table cannot grow, so a patch's own letters take the records no string uses, repointed to cells the
# --patch-tex pack draws (tools/gfx_preview/usa_tbtx.py): big cell k at (8 * (k % 32), 144 + 16 * (k / 32)), small cell
# k at (136 + 8 * (k % 15), 104 + h * (k / 15)), h 8, or 16 for a language with "optionsFont" (tall letters).  No
# record byte may be 0x80: the port takes an aligned word 0x80xxxxxx of the overlay's data for a pointer (v 128, u 128).
# A patch's PAL texts name its own letters by PAL glyph: {96 + k} the k-th of USA_TOKENS' big list, {264 + k} of the small.
USA_TOKENS = {"pl": ("ĄĆĘŁŃŚŹŻ", ""), "hy": ("ԸՆՏՐԱՔԵՍՁՅԹՌՈՒՄԷԿԻԴՎՂԳՋՑԼ", "ԿՈՃԱՓԽԵԼՉՂՐՔՏԻՊՀՄՆՅՒՎԾՑ"),
              "ru": (CY.CAPS, CY.CAPS + "\0" * (32 - len(CY.CAPS)) + CY.LOWS)}       # small letters: the next row of the page
# letters a language's small font gets although no options text of the USA disc uses them: the port writes them itself
# (shims/prompts.c TW_B, the keyboard's "key" in the footers: Armenian Ստեղն needs Ս and Ղ; the user, 2026-12-13).
# Appended after the used ones, so those keep their records
USA_EXTRA_SMALL = {"hy": "ՍՂ"}
USA_RECTS_Y = -16          # the cursor boxes sit 16 px higher on the NTSC screen


def usa_lang(spec):
    """Which of USA_TOKENS a patch's spec uses (a language with tall small letters carries "optionsFont",
    one with letters of its own alphabet names them: "letters")."""
    return spec.get("letters") or ("hy" if spec.get("optionsFont") else "pl")


def _usa_text(text, lang):
    """Changes the American version's glyph tags into letters."""
    big, small = USA_TOKENS[lang]
    def tok(m):
        """Letter of one tag."""
        g = int(m.group(1))
        if 96 <= g < 96 + len(big): return big[g - 96]
        if 264 <= g < 264 + len(small): return small[g - 264]
        return m.group(0)
    return re.sub(r"\{(\d+)\}", tok, text)


class UsaLayout:
    """Finds the texts and tables in the American program."""
    def __init__(self, data):
        d = self.d = bytes(data)
        f = d.find(bytes([0, 0, 8, 16, 0, 8, 0, 8, 16, 0]))
        if f < 0:
            raise MenuError("not the USA title/options overlay (OPTSUB00.BIN)")
        self.font = f
        W = struct.unpack_from("<%dI" % (len(d) // 4), d)
        import collections
        ends = [o + 4 for o in range(0, len(d) - 4, 2) if d[o:o + 4] == b"\xfd\xff\xff\xff"]
        c = collections.Counter(w - ((o + 3) & ~3) for o in ends[::3] for w in set(W) if 0x800E0000 <= w < 0x80100000)
        for base, _ in c.most_common(8):
            ok = lambda w: f + 850 <= w - base < len(d)
            one = lambda w, g: ok(w) and _string(d, w - base) == [g, -3, -1]         # entries 15..19: "A".."E"
            t = next((i for i in range(len(W) - 45) if all(ok(w) for w in W[i:i + 45]) and one(W[i + 15], 32) and one(W[i + 19], 36)), None)
            if t is not None:
                break
        else:
            raise MenuError("OPTIONS_STRINGS not found")
        self.base, self.table = base, 4 * t
        self.options = list(W[t:t + 45])
        r = next((i for i in range(0, len(d) - 64, 2) if all(struct.unpack_from("<4h", d, i + 8 * k)[3] == 24 and
                 0 < struct.unpack_from("<4h", d, i + 8 * k)[2] < 200 and 0 < struct.unpack_from("<4h", d, i + 8 * k)[0] < 320 and
                 0 < struct.unpack_from("<4h", d, i + 8 * k)[1] < 240 for k in range(8))), None)
        self.rects = r

    def string(self, a):
        """Glyphs of a text."""
        return _string(self.d, a - self.base)


def usa_plan(data, spec, lang):
    """(new glyph strings by index, big letters, small letters, {letter: record} big, {letter: record} small, tall):
    the options strings of spec in USA glyphs and the records its own letters take."""
    L = UsaLayout(data)
    old = [L.string(a) for a in L.options]
    texts = {int(k, 0): _usa_text(t, lang) for k, t in (spec.get("options") or {}).items() if int(k, 0) < len(old)}
    small_i = {i for i, g in enumerate(old) if any(90 <= c < 170 for c in g)}
    ascii_big = lambda c: c == " " or 32 < ord(c) < 64 or 65 <= ord(c) <= 122
    ascii_small = lambda c: c == " " or 0x30 <= ord(c) <= 0x7E
    big = sorted({c for i, t in texts.items() if i not in small_i for c in t if not ascii_big(c)})
    small = sorted({c for i, t in texts.items() if i in small_i for c in t if not ascii_small(c)})
    small += [c for c in USA_EXTRA_SMALL.get(lang, "") if c not in small]
    enc_b = lambda c: 0 if c == " " else ord(c) - 32 if ord(c) < 64 else ord(c) - 33
    enc_s = lambda c: 169 if c == " " else 90 + ord(c) - 0x30
    used = set()
    for i, g in enumerate(old):
        if i in texts:
            t = texts[i]
            used.update((enc_s(c) for c in t if ascii_small(c)) if i in small_i else (enc_b(c) for c in t if ascii_big(c)))
        else:
            used.update(c for c in g if c >= 0)
    keep = set(range(16, 26)) | {0, 11, 13, 26, 169}            # the digits, + - : and the spaces the code draws itself
    free_b = [g for g in list(range(27, 32)) + list(range(1, 16)) + list(range(58, 64)) + list(range(32, 58)) + list(range(64, 90)) if g not in used and g not in keep]
    free_s = [g for g in list(range(101, 107)) + list(range(133, 139)) + list(range(165, 169)) + list(range(107, 133)) + list(range(139, 165)) if g not in used and g not in keep]
    if len(big) > len(free_b) or len(small) > len(free_s):
        raise MenuError("options: %d + %d own letters, %d + %d free records" % (len(big), len(small), len(free_b), len(free_s)))
    rb, rs = dict(zip(big, free_b)), dict(zip(small, free_s))
    new = {}
    for i, t in texts.items():
        if i in small_i:
            new[i] = [rs[c] if c in rs else enc_s(c) for c in t] + [-3, -1]
        else:
            new[i] = [rb[c] if c in rb else enc_b(c) for c in t] + [-3, -1]
    return L, old, new, big, small, rb, rs, bool(spec.get("optionsFont"))


def apply_usa(data, spec, lang):
    """The USA overlay with the patch's "options" and "cursorRects" (PAL's spec; the title strings: apply_usa_title)."""
    L, old, new, big, small, rb, rs, tall = usa_plan(data, spec, lang)
    d = bytearray(data)
    for k, c in enumerate(big):
        d[L.font + 5 * rb[c]:L.font + 5 * rb[c] + 5] = bytes([8 * (k % 32), 144 + 16 * (k // 32), 8, 16, 0])
    h = 16 if tall else 8
    for k, c in enumerate(small):
        d[L.font + 5 * rs[c]:L.font + 5 * rs[c] + 5] = bytes([136 + 8 * (k % 15), 104 + h * (k // 15), 8, h, 0])
    if new:
        strs = [new.get(i, g) for i, g in enumerate(old)]
        lo = min(L.options) - L.base
        hi = (max(a - L.base + 2 * len(g) for a, g in zip(L.options, old)) + 3) & ~3
        pool, ptrs = bytearray(), []
        for g in strs:
            b = _pack(g)
            at = next((k for k in range(0, len(pool) - len(b) + 1, 4) if pool[k:k + len(b)] == b), -1)
            if at < 0:
                at = len(pool)
                pool += b + b"\xff\xff" * ((-len(b) // 2) % 2)
            ptrs.append(L.base + lo + at)
        if len(pool) > hi - lo:
            raise MenuError("options strings: %d bytes, the pool holds %d" % (len(pool), hi - lo))
        d[lo:hi] = pool + b"\xff" * (hi - lo - len(pool))
        for i, p in enumerate(ptrs):
            struct.pack_into("<I", d, L.table + 4 * i, p)
    if L.rects is not None:
        for k, r in (spec.get("cursorRects") or {}).items():
            struct.pack_into("<4h", d, L.rects + 8 * int(k, 0), r[0], r[1] + USA_RECTS_Y, r[2], r[3])
    return bytes(d)


# ---- the USA title screen: TITLE_STRINGS[5] (0 "PRESS [START] or (x) BUTTON", 2 the carousel's words) followed by their
# palette bytes and the table of pointers to those; TITLE_FONT is 109 records before the options font (8x16 cells of
# the page at VRAM (384,0), SYSTEM/A000131.000; 106 / 107 the arrows, 108 the (x) button).  The page has the rimmed
# letters of the English texts only (USA_TITLE_RIMMED); the others are the thin font.  A patch's own letters, and the
# plain ones the pack can draw with a rim (USA_TITLE_DRAWN), take records of marks no title text uses, repointed to
# cells from v 216 of the page (free): 8 px wide, or 12 for a language with "titleFont" (PAL's wide capitals).
TITLE_TOKENS = {"pl": "ĄĆĘŁŃŚŹŻ", "hy": "ՍԵՂՄՔԿԱՆՈՐԽԲՌԼԸՏ", "ru": CY.TITLE_OWN}          # {96 + k} of a patch's PAL title strings
USA_TITLE_RIMMED = ",.1789ABCDEGHILMNOPRSTUW[]dort"
USA_TITLE_DRAWN = "JZYlubK"
USA_TITLE_FREE = list(range(2, 11)) + [27, 28, 29, 30, 59, 61, 62, 63]
USA_TITLE_V = 216


def usa_title_cell(k, w):
    """(u, v) of own title cell k; no u of 128 (a record byte 0x80 can make a word the port takes for a pointer)."""
    cols = [u for u in range(0, 256 - w + 1, w) if u != 128]
    return cols[k % len(cols)], USA_TITLE_V + 16 * (k // len(cols))


def usa_title_plan(data, spec, lang):
    """(L, font offset, table offset, {index: glyphs}, own letters, {letter: record}, cell width)."""
    L = UsaLayout(data)
    d = L.d
    font = d.find(bytes([0, 152, 8, 16, 0, 8, 152, 8, 16, 0]))
    W = struct.unpack_from("<%dI" % (len(d) // 4), d)
    ok = lambda w: 0 <= w - L.base < len(d) - 6
    t = next((i for i in range(len(W) - 5) if all(ok(w) for w in W[i:i + 5]) and L.string(W[i + 3]) == [106, -3, -1]
              and L.string(W[i + 4]) == [107, -3, -1]), None)
    if font < 0 or t is None:
        raise MenuError("USA TITLE_STRINGS / TITLE_FONT not found")
    toks = TITLE_TOKENS[lang]

    def text(s):
        """Text with the tags changed into letters."""
        def tok(m):
            """Letter of one tag."""
            g = int(m.group(1))
            return "\x01" if g == 176 else toks[g - 96] if 96 <= g < 96 + len(toks) else m.group(0)
        s = re.sub(r"\{(\d+)\}", tok, s)
        if "{" in s:
            raise MenuError("title: no USA glyph for %r" % s)
        return s
    texts = {int(k, 0): text(e["text"]) for k, e in (spec.get("title") or {}).items()}
    plain = lambda c: c in " \x01" or (32 < ord(c) < 123 and c != "@" and c not in USA_TITLE_DRAWN) or c in USA_TITLE_RIMMED
    own = []
    for i in sorted(texts):
        for c in texts[i]:
            if not plain(c) and c not in own:
                own.append(c)
    if len(own) > len(USA_TITLE_FREE):
        raise MenuError("title: %d own letters, %d free records" % (len(own), len(USA_TITLE_FREE)))
    rec = dict(zip(own, USA_TITLE_FREE))
    enc = lambda c: 0 if c == " " else 108 if c == "\x01" else rec[c] if c in rec else ord(c) - 32 if ord(c) < 64 else ord(c) - 33
    return L, font, 4 * t, {i: [enc(c) for c in s] + [-3, -1] for i, s in texts.items()}, own, rec, 12 if spec.get("titleFont") else 8


def apply_usa_title(data, spec, lang, onto=None):
    """The USA overlay with the patch's "title" strings (PAL's spec) and the records of their own letters.  onto: the
    same overlay with the options texts already in (apply_usa), which gets the edits; the layout is read from data."""
    if not spec.get("title"):
        return onto or data
    L, font, t, new, own, rec, w = usa_title_plan(data, spec, lang)
    d = bytearray(onto or data)
    ptr = [_u32(d, t + 4 * i) - L.base for i in range(5)]
    pt = next((o for o in range(t + 20, len(d) - 20, 4) if _u32(d, o) - L.base == t + 20), None)
    if pt is None:
        raise MenuError("USA title palettes not found")
    pal = [_u32(d, pt + 4 * i) - L.base for i in range(5)]
    for k, c in enumerate(own):
        u, v = usa_title_cell(k, w)
        d[font + 5 * rec[c]:font + 5 * rec[c] + 5] = bytes([u, v, w, 16, 0])
    for i, g in new.items():
        room = min([x for x in ptr + [font] if x > ptr[i]]) - ptr[i]
        if i == 0:              # drawn from a fixed x: spaces in front keep a shorter line in the middle of the screen
            wd = lambda q: sum(d[font + 5 * c + 2] for c in q if c >= 0)
            n = max(0, min((wd(L.string(_u32(data, t))) - wd(g) + 8) // 16, room // 2 - len(g)))
            g = new[i] = [0] * n + g
        if 2 * len(g) > room:
            raise MenuError("title string %d: %d bytes, %d of room" % (i, 2 * len(g), room))
        d[ptr[i]:ptr[i] + 2 * len(g)] = _pack(g)
        p = spec["title"][str(i)].get("pal")
        if p:
            n = sum(1 for c in g if c > 0)
            proom = min([x for x in pal + [pt] if x > pal[i]]) - pal[i]
            if len(p) != n:
                raise MenuError("title string %d: %d palettes for %d glyphs" % (i, len(p), n))
            if n > proom:           # as in apply(): behind the options strings that apply_usa packed
                pal[i] = _free_tail(d, min(L.options) - L.base, _options_end(L), n)
                struct.pack_into("<I", d, pt + 4 * i, L.base + pal[i])
            d[pal[i]:pal[i] + n] = bytes(p)
    return bytes(d)


def dump(data):
    """Prints the program's texts."""
    L = Layout(data)
    print("load address %08x, TITLE_STRINGS at file %#x, options font at %#x" % (L.base, L.ts, L.font_o))
    for i, a in enumerate(L.title):
        print("title %d: %r" % (i, decode(L.string(a))))
    for i, a in enumerate(L.options):
        g = L.string(a)
        print("options %#x: %r (%d px)" % (i, decode(g), L.width_o(g)))
    print("cursorRects", [struct.unpack_from("<4h", L.d, L.ts + TS_TO_RECTS + 8 * i) for i in range(8)])


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "dump":
        dump(open(sys.argv[2], "rb").read())
    else:
        print(__doc__)
