#!/usr/bin/env python3
"""Pure-Python WFM3 codec (dialogue text + glyph table) for the Tomba! PAL files; no external tools needed.

File layout (little endian):
  "WFM3", u32 padding, u32 dpt (offset of the dialogue pointer table), u16 n_dialogues, u16 n_glyphs, 128 reserved bytes
  u16 glyph_ptr[n_glyphs]            offsets from the start of the file
  glyphs: u16 clut, u16 height, u16 width, u16 handakuten, then (width*height+1)//2 bytes of 4bpp pixels (low nibble first)
  at dpt: u16 dialogue_ptr[n_dialogues]  offsets from dpt; each dialogue is a stream of u16 words ended by 0xFFFE / 0xFFFF
  (a few files end with an unterminated stream) and, rarely, trailing bytes.
Glyph header, as the game reads it: u16 w in VRAM words (4 px each; stored here as `clut`), u16 height, u16 advance (stored
as `width`; equals 4*w in all 36,046 glyphs), u16 handakuten. So the `font` of a dialogue, (height, clut), is really (height, w).
Words: 0x8000 + n = glyph n of the file (the engine uses the low 12 bits as id and the top nibble as flags: 8 normal, 0xC drawn
in the corner of the box without moving the cursor, 0xE no cursor advance; the 0xC0xx words, e.g. {C04D} {C052}, are therefore
corner icons such as the "next page" arrow); 0xFFF2..0xFFFD are control codes (below); anything else is kept as a raw word.
There are no character codes in the file: a glyph is a bitmap. tools/wfm_charmap.json maps bitmap hashes to characters
(made by tools/wfm_charmap_gen.py), so text can be shown and written as normal strings.

Event titles (24 px glyphs, CFNT999*) hold only their letters: the gaps between words and the line breaks are stored in the code overlays
(tools/title_layout.py); text_to_words ignores ' ' and {NL} for that font.  An edited title may be followed by a layout tail for the
native port's free-form titles (title_tail: 0xFFF1, then per letter after the first its spaces, 0x100 = line break); the console reads
only as many letters as its layout list has, never the tail; words_to_text turns a tail back into spaces and {NL}.

Text syntax (what words_to_text writes and text_to_words reads; real line feeds are cosmetic and ignored when encoding):
  plain characters            glyphs with a known character
  {G:n}                       glyph n without a character (or one the encoder could not pick back); keeps the file lossless
  {XXXX}                      any other raw word, four hex digits (for example {C052})
  {NL} {CLEAR} {WAIT} {HALT} {CHOICE} {F4}            0xFFFD 0xFFFB 0xFFFC 0xFFF3 0xFFF5 0xFFF4
  {BOX w h} {MOVE dx dy} {VOICE tone tail}             0xFFFA 0xFFF6 0xFFF8   (two arguments)
  {COLOR n} {PAUSE frames} {POSE n}                    0xFFF7 0xFFF9 0xFFF2   (one argument)
The terminator (0xFFFE close / 0xFFFF end / none) is a property of the dialogue, not part of the text.

  python3 tools/wfm_py.py --check [PATH]     decode+encode every WFM and count the byte-identical ones
"""
import hashlib, json, os, re, struct, sys, unicodedata
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i18n, text_strings
from i18n import tr

MAGIC = b"WFM3"
GLYPH_BASE = 0x8000
CTRL = {  # code: (name, number of arguments)
    0xFFF2: ("POSE", 1), 0xFFF3: ("HALT", 0), 0xFFF4: ("F4", 0), 0xFFF5: ("CHOICE", 0), 0xFFF6: ("MOVE", 2),
    0xFFF7: ("COLOR", 1), 0xFFF8: ("VOICE", 2), 0xFFF9: ("PAUSE", 1), 0xFFFA: ("BOX", 2), 0xFFFB: ("CLEAR", 0),
    0xFFFC: ("WAIT", 0), 0xFFFD: ("NL", 0),
}
NAME2CODE = {v[0]: k for k, v in CTRL.items()}
TERMINATORS = (0xFFFE, 0xFFFF)
TITLE_HEIGHT = 24        # the event title font (CFNT999*): letters only, spacing and line breaks live in the overlays
NEWLINE_AFTER = ("NL", "CLEAR", "BOX")   # cosmetic line feed written after these tags

CHARMAP_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "wfm_charmap.json")


class WfmError(Exception):
    """Error in a text file."""
    pass


class UnknownGlyph(WfmError):
    """A character has no glyph in the file and none could be borrowed from another file."""


def glyph_key(height, width, image):
    """Key that identifies a glyph's drawing."""
    return "%d:%d:%s" % (height, width, hashlib.sha1(bytes(image)).hexdigest()[:12])


_charmap = None


def charmap():
    """Table of which character each drawing is."""
    global _charmap
    if _charmap is None:
        cands = [CHARMAP_PATH, os.path.join(getattr(sys, "_MEIPASS", ""), "wfm_charmap.json")]
        for p in cands:
            if os.path.isfile(p):
                _charmap = json.load(open(p, encoding="utf-8"))
                break
        else:
            raise WfmError("wfm_charmap.json not found (tools/wfm_charmap_gen.py makes it)")
    return _charmap


class Glyph:
    """A letter's drawing."""
    __slots__ = ("clut", "height", "width", "hand", "image", "char")

    def __init__(self, clut, height, width, hand, image):
        self.clut, self.height, self.width, self.hand, self.image = clut, height, width, hand, bytes(image)
        self.char = charmap().get(glyph_key(height, width, self.image))

    def pixels(self):
        """Row-major list of palette indices (0..15)."""
        px = []
        for b in self.image:
            px.append(b & 15)
            px.append(b >> 4)
        return px[:self.width * self.height]

    def raw(self):
        """Glyph as bytes."""
        return struct.pack("<4H", self.clut, self.height, self.width, self.hand) + self.image


class Dialogue:
    """words: the stream without its terminator; term: 0xFFFE, 0xFFFF or None (unterminated); font: (height, clut)."""

    def __init__(self, words, term, font):
        self.words, self.term, self.font = list(words), term, font


class Wfm:
    """A text file: its glyphs and dialogues."""
    pass


def _image_size(w, h):
    """Bytes of a glyph's picture."""
    return 0 if not w or not h else (w * h + 1) // 2


def decode(data):
    """Reads a text file."""
    if data[:4] != MAGIC:
        raise WfmError("not a WFM3 file")
    pad, dpt, nd, ng = struct.unpack_from("<IIHH", data, 4)
    w = Wfm()
    w.padding, w.reserved = pad, bytes(data[16:144])
    base = 144 + 2 * ng
    if dpt < base or dpt + 2 * nd > len(data):
        raise WfmError("bad header")
    w.glyph_ptrs = list(struct.unpack_from("<%dH" % ng, data, 144))
    w.glyph_blob = bytes(data[base:dpt])
    w.glyphs = []
    for p in w.glyph_ptrs:
        clut, h, wd, hand = struct.unpack_from("<4H", data, p)
        n = _image_size(wd, h)
        w.glyphs.append(Glyph(clut, h, wd, hand, data[p + 8:p + 8 + n]))
    ptrs = struct.unpack_from("<%dH" % nd, data, dpt)
    w.dialogues = []
    end = dpt + 2 * nd
    for p in ptrs:
        pos = dpt + p
        words = []
        term = None
        while pos + 2 <= len(data):
            v = struct.unpack_from("<H", data, pos)[0]
            pos += 2
            if v in TERMINATORS:
                term = v
                break
            words.append(v)
        end = max(end, pos)
        w.dialogues.append(Dialogue(words, term, None))
    w.trailing = bytes(data[end:])
    w.charidx = _charindex(w.glyphs)
    for d in w.dialogues:
        d.font = detect_font(w, d.words)
    return w


def encode(w, share=False):
    """The file's bytes.  share: dialogues with the same words are stored once (their pointers name the same place)."""
    ng, nd = len(w.glyphs), len(w.dialogues)
    base = 144 + 2 * ng
    ptrs = list(w.glyph_ptrs)
    blob = w.glyph_blob
    extra = len(w.glyphs) - len(ptrs)       # glyphs added by the editor
    if extra:
        ptrs = [p + 2 * extra for p in ptrs]
        for g in w.glyphs[len(ptrs):]:
            ptrs.append(base + len(blob))
            blob += g.raw()
    if any(p > 0xFFFF for p in ptrs) or base + len(blob) > 0xFFFF:
        raise WfmError("glyph table does not fit in 64 KB")
    dpt = base + len(blob)
    body, dptrs, seen = b"", [], {}
    for d in w.dialogues:
        ws = d.words + ([d.term] if d.term is not None else [])
        raw = struct.pack("<%dH" % len(ws), *ws)
        if share and raw in seen:
            dptrs.append(seen[raw])
            continue
        seen[raw] = 2 * nd + len(body)
        dptrs.append(seen[raw])
        body += raw
    if 2 * nd + len(body) > 0xFFFF + 2:
        raise WfmError("dialogue data does not fit in 64 KB")
    return (MAGIC + struct.pack("<IIHH", w.padding, dpt, nd, ng) + w.reserved + struct.pack("<%dH" % ng, *ptrs)
            + blob + struct.pack("<%dH" % nd, *dptrs) + body + w.trailing)


# ---- characters <-> glyphs ----------------------------------------------------------------------------------------

def _charindex(glyphs):
    """Glyphs by their character."""
    idx = {}
    for i, g in enumerate(glyphs):
        if g.char:
            idx.setdefault(g.char, []).append(i)
    return idx


def resolve(w, ch, font, strict=False):
    """Glyph index that writes character ch for a dialogue whose font is (height, clut); None if the file has none.
    strict: only glyphs of the font's height (otherwise a glyph of another height is the last resort)."""
    c = w.charidx.get(ch)
    if not c:
        return None
    h, clut = font
    for i in c:
        if w.glyphs[i].height == h and w.glyphs[i].clut == clut:
            return i
    for i in c:
        if w.glyphs[i].height == h:
            return i
    return None if strict else c[0]


def detect_font(w, words):
    """Most common (height, clut) among the glyphs of the stream; the default of the file when there are none."""
    seen = {}
    for v in words:
        if GLYPH_BASE <= v < GLYPH_BASE + len(w.glyphs):
            g = w.glyphs[v - GLYPH_BASE]
            if g.width and g.height:
                k = (g.height, g.clut)
                seen[k] = seen.get(k, 0) + 1
    if seen:
        return max(seen, key=lambda k: (seen[k], -list(seen).index(k)))
    ks = {}
    for g in w.glyphs:
        if g.height == 8:
            ks[g.clut] = ks.get(g.clut, 0) + 1
    return (8, max(ks, key=ks.get)) if ks else ((w.glyphs[0].height, w.glyphs[0].clut) if w.glyphs else (8, 0))


TITLE_TAIL, TAIL_NL = 0xFFF1, 0x100


def title_tail(lines):
    """Layout tail of a title laid out as `lines` (title_layout.text_to_lines: [[spaces before each letter]])."""
    out = [TITLE_TAIL]
    for li, gaps in enumerate(lines):
        for j, g in enumerate(gaps):
            if li == 0 and j == 0:
                continue
            out.append(TAIL_NL if j == 0 else min(g, 0xFF))
    return out


def split_title_tail(words):
    """(letter words, [spaces before each letter or TAIL_NL]) of a title dialogue with a layout tail, or None."""
    if TITLE_TAIL not in words:
        return None
    t = words.index(TITLE_TAIL)
    codes = list(words[t + 1:])
    if len(codes) + 1 > t:
        return None
    return list(words[:len(codes) + 1]), [0] + codes


def words_to_text(w, words, font):
    """Turns a dialogue's words into text."""
    if font and font[0] == TITLE_HEIGHT:
        tl = split_title_tail(words)
        if tl is not None:
            letters, gaps = tl
            parts = []
            for k, v in enumerate(letters):
                if k and gaps[k] == TAIL_NL:
                    parts.append("{NL}\n")
                elif k:
                    parts.append(" " * gaps[k])
                parts.append(words_to_text(w, [v], font))
            return "".join(parts)
    out, i, n = [], 0, len(words)
    while i < n:
        v = words[i]
        i += 1
        if v in CTRL and i + CTRL[v][1] <= n:
            name, na = CTRL[v]
            args = words[i:i + na]
            i += na
            out.append("{%s%s}" % (name, "".join(" %d" % a for a in args)))
            if name in NEWLINE_AFTER:
                out.append("\n")
        elif GLYPH_BASE <= v < GLYPH_BASE + len(w.glyphs):
            gi = v - GLYPH_BASE
            ch = w.glyphs[gi].char
            if ch and ch not in "{}\n" and resolve(w, ch, font, True) == gi:
                out.append(ch)
            else:
                out.append("{G:%d}" % gi)
        else:
            out.append("{%04X}" % v)
    return "".join(out)


_TAG = re.compile(r"\{([A-Za-z0-9]+)((?::\d+)|(?: +-?\d+)*)\}")


def text_to_words(w, text, font, pool=None):
    """Inverse of words_to_text. pool (GlyphPool) lets characters missing from this file borrow a glyph from another file
    (it is appended to the glyph table). Raises UnknownGlyph / WfmError with a readable message."""
    words, pos = [], 0
    text = text.replace("\r", "").replace("\n", "")
    while pos < len(text):
        c = text[pos]
        if c == "{":
            m = _TAG.match(text, pos)
            if not m:
                raise WfmError(tr("wf.badtag", repr(text[pos:pos + 12])))
            name, arg = m.group(1), m.group(2)
            pos = m.end()
            if name.upper() == "NL" and not arg and font[0] == TITLE_HEIGHT:
                continue            # event titles: line breaks are not in the WFM (see title_layout.py)
            if name == "G" and arg.startswith(":"):
                gi = int(arg[1:])
                if gi >= len(w.glyphs):
                    raise WfmError(tr("wf.glyphidx", gi, len(w.glyphs)))
                words.append(GLYPH_BASE + gi)
            elif not arg and re.fullmatch(r"[0-9A-Fa-f]{4}", name):
                words.append(int(name, 16))
            elif name.upper() in NAME2CODE and not arg.startswith(":"):
                code = NAME2CODE[name.upper()]
                args = [int(a) for a in arg.split()]
                if len(args) != CTRL[code][1]:
                    raise WfmError(tr("wf.args", name.upper(), CTRL[code][1]))
                if any(not 0 <= a <= 0xFFFF for a in args):
                    raise WfmError(tr("wf.argrange", name.upper()))
                words.append(code)
                words.extend(args)
            else:
                raise WfmError(tr("wf.unknowntag", name, arg))
            continue
        if c == " " and font[0] == TITLE_HEIGHT:
            pos += 1                # event titles (24 px): word gaps are not in the WFM but in the overlays (title_layout.py)
            continue
        gi = font_glyph(w, c, font) if FONT else None
        if gi is None:
            gi = resolve(w, c, font, True)
        if gi is None:
            # a glyph of the right height from another file beats one of the wrong height from this file
            # (an 8 px 'Z' in a 16 px message looked like a small raised z)
            try:
                gi = borrow(w, c, font, pool)
            except UnknownGlyph:
                if pool is not None:
                    raise               # nothing at this height anywhere: do not silently draw a small raised glyph
                gi = resolve(w, c, font)
                if gi is None:
                    raise
        words.append(GLYPH_BASE + gi)
        pos += 1
    return words


def borrow(w, ch, font, pool):
    """Adds to the file a letter taken from other files."""
    g = pool.find(ch, font) if pool else None
    if g is None:
        raise UnknownGlyph(tr("wf.noglyph", repr(ch), ord(ch)))
    ng = Glyph(g.clut, g.height, g.width, g.hand, g.image)
    ng.char = ch
    w.glyphs.append(ng)
    w.charidx.setdefault(ch, []).append(len(w.glyphs) - 1)
    return len(w.glyphs) - 1


# Polish letters built from the disc's own glyph rows (GlyphPool._synth_polish): letter -> (base letter, mark)
POLISH = {"\u0105": ("a", "ogonek"), "\u0119": ("e", "ogonek"), "\u0104": ("A", "ogonek"), "\u0118": ("E", "ogonek"),
          "\u0107": ("c", "acute"), "\u0144": ("n", "acute"), "\u015b": ("s", "acute"), "\u017a": ("z", "acute"),
          "\u0106": ("C", "acute"), "\u0143": ("N", "acute"), "\u015a": ("S", "acute"), "\u0179": ("Z", "acute"),
          "\u017c": ("z", "dot"), "\u017b": ("Z", "dot"), "\u0142": ("l", "stroke"), "\u0141": ("L", "stroke"),
          "\u00d3": ("O", "acute")}      # O-acute: on the disc in the 8 and 16 px fonts, not in the 24 px one


# A patch's own dialogue font ("glyphFont" of the *.tombipatch.json: a JSON beside it, {height: {character: [w, advance,
# [a row of 4 * w hex digits, ...]]}}): its characters are always written with its glyphs, never with the disc's (letters
# of one hand and their own widths; the Russian text, patches/lang/ru_font.json).  Set by set_font while a patch is applied.
FONT = {}


def set_font(patch, folder=None):
    """Installs the "glyphFont" of a patch dict (its path is relative to folder, default patches/); no key: none."""
    FONT.clear()
    name = (patch or {}).get("glyphFont")
    if name:
        folder = folder or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "patches")
        with open(os.path.join(folder, name), encoding="utf-8") as f:
            for h, chars in json.load(f)["glyphs"].items():
                FONT[int(h)] = {c: _font_glyph(int(h), c, *rec) for c, rec in chars.items()}


def _font_glyph(h, ch, cells, advance, rows):
    """Makes a glyph from a font file's rows."""
    g = _glyph_from_pixels(cells, h, 4 * cells, 0, [int(v, 16) for r in rows for v in r], ch)
    g.width = advance            # the bitmap keeps its rows of whole VRAM words; only the advance is the letter's
    return g


def font_glyph(w, ch, font):
    """Glyph index in w of the own font's ch at the dialogue's height (appended once per file), or None."""
    g = FONT.get(font[0], {}).get(ch)
    if g is None:
        return None
    for i, o in enumerate(w.glyphs):
        if o is g:
            return i
    w.glyphs.append(g)
    return len(w.glyphs) - 1


class GlyphPool:
    """Glyph bitmaps of every character seen in a set of decoded files, to add characters a file lacks.
    find() gives a glyph of exactly the font's height (same clut preferred); a character that exists at no file at that height
    is synthesized (see _synth)."""

    def __init__(self):
        self.by = {}

    def add(self, w):
        """Adds a file's letters to the set."""
        for g in w.glyphs:
            if g.char and g.width and g.height:
                self.by.setdefault(g.char, {}).setdefault(g.height, {}).setdefault(g.clut, g)

    def get(self, ch, h, clut):
        """Letter of a size and colour."""
        c = self.by.get(ch, {}).get(h)
        if not c:
            return None
        return c.get(clut) or next(iter(c.values()))

    def find(self, ch, font):
        """Letter of a font, built from others when it is missing."""
        h, clut = font
        return self.get(ch, h, clut) or self._synth(ch, h, clut)

    def _synth(self, ch, h, clut):
        """Characters no file has at height h: (1) the 8 px glyph stretched to h vertically (16 px glyphs are as wide as 8 px
        ones, only taller; h a multiple of 8); (2) an accented capital: the base capital with the accent rows of the lowercase
        accented letter (its difference from the plain lowercase) set just above it."""
        if ch in POLISH:
            return self._synth_polish(ch, h, clut)
        if 0x0531 <= ord(ch) <= 0x058F:
            return self._synth_armenian(ch, h, clut)
        base = unicodedata.normalize("NFD", ch)
        if len(base) == 2 and base[0].isupper():
            cap, low, low_acc = self.get(base[0], h, clut), self.get(base[0].lower(), h, clut), \
                self.get(unicodedata.normalize("NFC", base[0].lower() + base[1]), h, clut)
            if cap and low and low_acc and low.width == low_acc.width == cap.width:
                return _compose_accent(cap, low, low_acc, ch, clut)
            return None
        if ch == ":":
            return self._synth_colon(h, clut)
        g8 = self.get(ch, 8, clut)
        if g8 is not None and h > 8 and h % 8 == 0:
            f = h // 8
            wd = g8.width
            px = g8.pixels()
            out = [px[r * wd + c] for r in range(g8.height) for _ in range(f) for c in range(wd)]
            return _glyph_from_pixels(clut, h, wd, g8.hand, out, ch)
        return None

    def _synth_polish(self, ch, h, clut):
        """The Polish letters no disc has (POLISH: letter -> base letter, mark), each row a row of a disc glyph (so a
        .tpatch rebuilds them from the player's disc, tools/tpatch_build.py GLYPH): the acute of the font's own
        o-acute and the dot of its i set over the base letter, a two-row tail cut from the comma under its right foot
        (ogonek), the t's crossbar through the stem of l.  Glyphs as wide as the base only (the 8 and 16 px fonts);
        where the cell has no room for the mark (8 px capitals) the base letter stands in."""
        base, mark = POLISH[ch]
        b = self.get(base, h, clut)
        if b is None:
            return None
        if h == TITLE_HEIGHT:
            return self._synth_polish_title(ch, b, base, mark, clut)
        wd = b.width
        row = lambda g, r: g.pixels()[r * wd:(r + 1) * wd]
        ink = lambda g: [r for r in range(h) if any(row(g, r))]
        cols = lambda R: [c for c, x in enumerate(R) if x]
        centre = lambda g: sum(min(cols(row(g, r))) + max(cols(row(g, r))) for r in ink(g)) / (2.0 * len(ink(g)))
        shift = lambda R, dx: [R[c - dx] if 0 <= c - dx < wd else 0 for c in range(wd)]
        fits = lambda R, dx: all(0 <= c + dx < wd for c in cols(R))
        out = [list(row(b, r)) for r in range(h)]
        bi = ink(b)
        if mark in ("acute", "dot"):
            src, plain = (self.get("\u00f3", h, clut), self.get("o", h, clut)) if mark == "acute" else (self.get("i", h, clut), None)
            if src is None or src.width != wd:
                return b
            si = ink(src)
            top = [r for r in si if r < si[0] + 4 and all(q in si for q in range(si[0], r + 1))]      # the mark: ink rows before the first gap
            if len(top) == len(si):                    # no gap (the 16 px o-acute): the rows the plain letter lacks
                top = [r for r in si if plain is not None and not any(row(plain, r))]
            if not top:
                return b
            n = len(top)
            dx = int(round(centre(b) - sum(min(cols(row(src, r))) + max(cols(row(src, r))) for r in top) / (2.0 * n)))
            if mark == "acute" and base.islower():
                dx += 1                                   # the acute leans right: over the letter's right half
            first = bi[0] - n - (1 if bi[0] - n - 1 >= 0 and base.islower() else 0)
            if base.isupper() and h >= 16 and len(bi) > 2 * n + 4:
                # a capital: as the disc draws its own accented capitals (O-acute), the mark takes the letter's top
                # rows and the letter is n rows shorter, so the rows over the cell's letters stay free and two lines of
                # text never touch.  The rows taken out are the ones most like their neighbour (a stem's repeats).
                body = [out[r] for r in bi]
                for _ in range(n):
                    k = min(range(2, len(body) - 2), key=lambda i: (sum(a != c for a, c in zip(body[i], body[i - 1])), abs(i - len(body) // 2)))
                    del body[k]
                out = [[0] * wd for _ in range(h)]
                for k, R in enumerate(body):
                    out[bi[0] + n + k] = R
                first = bi[0]
            if first < 0:                               # no room above: move the letter down if the cell has it
                down = -first
                if bi[-1] + down >= h:
                    return b
                out = [[0] * wd] * down + out[:h - down]
                first = 0
            for k, r in enumerate(top):
                R = row(src, r)
                if not fits(R, dx):
                    return b
                out[first + k] = shift(R, dx)
        elif mark == "ogonek":
            comma = self.get(",", h, clut)
            if comma is None or comma.width != wd or bi[-1] + 1 >= h:
                return b
            ci = ink(comma)[:2]
            foot = max(cols(row(b, bi[-1])))
            for k, r in enumerate(ci):
                if bi[-1] + 1 + k >= h:
                    break
                R = row(comma, r)
                dx = foot - max(cols(R)) + k               # under the right foot, the second row a step right (a hook)
                while not fits(R, dx) and dx > 0:
                    dx -= 1
                out[bi[-1] + 1 + k] = shift(R, dx)
        elif mark == "stroke":
            t = self.get("t", h, clut)
            if t is None or t.width != wd:
                return b
            ti = ink(t)
            bar = max(ti, key=lambda r: (len(cols(row(t, r))), -r))          # the crossbar: t's widest row
            stem_t = min(cols(row(t, ti[0])))               # the stem above the bar
            mid = bi[len(bi) // 2 - (1 if base.isupper() else 0)]
            stem_b = min(cols(row(b, mid)))
            R = row(t, bar)
            dx = stem_b - stem_t
            while not fits(R, dx) and dx < 0:
                dx += 1
            if not fits(R, dx):
                return b
            out[mid] = shift(R, dx)
        return _glyph_from_pixels(clut, h, wd, b.hand, [x for R in out for x in R], ch)

    def _synth_polish_title(self, ch, b, base, mark, clut):
        """The 24 px font of the event titles (outlined letters; 0 and 10 are both background): the same idea as
        _synth_polish, every row a row of a disc glyph.  The marks: the acute of i-acute, the dot of i, the comma's
        tail under the right foot (the letter raised and a row or two shorter, as the disc does for its c-cedilla),
        the t's crossbar through l, its rows stepped to lean like the stroke."""
        h, wd = TITLE_HEIGHT, b.width
        BG = (0, 10)
        row = lambda g, r: g.pixels()[r * wd:(r + 1) * wd]
        cols = lambda R: [c for c, x in enumerate(R) if x not in BG]
        ink = lambda g: [r for r in range(h) if cols(row(g, r))]
        mid = lambda R: (min(cols(R)) + max(cols(R))) / 2.0
        shift = lambda R, dx: [R[c - dx] if 0 <= c - dx < wd else 0 for c in range(wd)]
        fits = lambda R, dx: all(0 <= c + dx < wd for c in cols(R))
        blank = [0] * wd
        body = [list(row(b, r)) for r in ink(b)]
        top0 = ink(b)[0]

        def squeeze(body, n):                       # n rows out: the ones most like the row above (a stem's repeats)
            body = list(body)
            for _ in range(n):
                k = min(range(2, len(body) - 2), key=lambda i: (sum(a != c for a, c in zip(body[i], body[i - 1])), abs(i - len(body) // 2)))
                del body[k]
            return body

        if mark in ("acute", "dot"):
            src = self.get("\u00ed" if mark == "acute" else "i", h, clut)
            if src is None or src.width != wd:
                return b
            si = ink(src)
            if mark == "acute":
                m = [r for r in si if all(q in si for q in range(si[0], r + 1))]          # up to the first empty row
            else:                                                                      # the dot: down to the row that repeats its first
                k = next((k for k in range(2, 8) if si[0] + k in si and row(src, si[0] + k) == row(src, si[0])), None)
                m = list(range(si[0], si[0] + k + 1)) if k else []
            if not m or len(m) > 6:
                return b
            n = len(m)
            first = max(0, top0 - n - 1)             # a free row between mark and letter where the cell has it
            body = squeeze(body, max(0, first + n - top0))
            dx = int(round(sum(mid(R) for R in body) / len(body) - sum(mid(row(src, r)) for r in m) / n))
            if mark == "acute" and base.islower():
                dx += 1
            out = [blank] * h
            for k, r in enumerate(m):
                if not fits(row(src, r), dx):
                    return b
                out[first + k] = shift(row(src, r), dx)
            y = h - (h - 1 - ink(b)[-1]) - len(body)
            for k, R in enumerate(body):
                out[y + k] = R
        elif mark == "ogonek":
            comma = self.get(",", h, clut)
            if comma is None or comma.width != wd:
                return b
            tail = [row(comma, r) for r in ink(comma)[-4:]]
            end = h - len(tail)                       # the letter ends here, the tail fills the cell's last rows
            y = max(1 if base.isupper() else 4, top0 - 2)
            body = squeeze(body, max(0, y + len(body) - end))
            y = end - len(body)
            out = [blank] * h
            for k, R in enumerate(body):
                out[y + k] = R
            foot = max(cols(body[-1]))
            for k, R in enumerate(tail):
                dx = foot - max(cols(tail[0]))
                while not fits(R, dx) and dx > 0:
                    dx -= 1
                out[end + k] = shift(R, dx)
        else:                                          # stroke
            t = self.get("t", h, clut)
            if t is None or t.width != wd:
                return b
            ti = ink(t)
            wide = max(len(cols(row(t, r))) for r in ti)
            bar = [r for r in ti if len(cols(row(t, r))) >= wide - 1]
            bar = [r for r in bar if r - bar[0] < 6]
            bi = ink(b)
            y = bi[len(bi) // 2] - len(bar) // 2 - (2 if base.isupper() else 0)
            st = lambda g, r: min(cols(row(g, r)))
            dx = st(b, bi[len(bi) // 2]) - st(t, ti[0])
            out = [list(row(b, r)) for r in range(h)]
            for k, r in enumerate(bar):
                lean = (1 if k < len(bar) // 2 else -1 if k > len(bar) // 2 else 0)
                R = row(t, r)
                d = dx + lean
                while not fits(R, d) and d < 0:
                    d += 1
                if not fits(R, d):
                    return b
                out[y + k] = shift(R, d)
        return _glyph_from_pixels(clut, h, wd, b.hand, [x for R in out for x in R], ch)

    # Armenian: a script the disc has no letter of, so nothing can be built from its glyphs.  The letters are drawn from
    # a free system font (DejaVu Sans Mono: every letter is one 8 px cell wide at 13 px, like the game's own font) with
    # the dialogue font's grey levels, or with the event titles' outline.  A draft: the result depends on the font file.
    ARMENIAN_FONTS = ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf")
    # pixel value from the ink coverage of the pixel: the strokes solid black as the disc's letters (value 1), the greys
    # (3 dark .. 2 light) only on their edges
    DIALOGUE_GREYS = ((.38, 1), (.30, 3), (.24, 4), (.18, 5), (.12, 2))
    # the same for the reduced semibold face, with a wider fade: the disc's dialogue letters have greys on every side
    # of a stroke (anti-aliasing), not a shade on one side
    DIALOGUE_BOLD = ((.48, 1), (.36, 3), (.26, 4), (.17, 5), (.09, 2))
    ARMENIAN_MARKS = "\u055b\u055c\u055d\u055e"      # emphasis, exclamation, comma, question: set over / after a letter

    # a pixel font with the Armenian alphabet for the 8 px cell: Monocraft (https://github.com/IdreesInc/Monocraft,
    # SIL OFL 1.1), looked for in $TOMBI_PIXEL_FONT, tools/fonts/ and the user's font folders; without it the 8 px
    # letters fall back to the capitals drawn from the system font
    PIXEL_FONT_NAMES = ("Monocraft.ttc", "Monocraft.ttf", "Monocraft.otf")
    _pixel = False

    def _pixel_font(self):
        """Font used for the letters that the disc does not have."""
        if GlyphPool._pixel is False:
            GlyphPool._pixel = None
            here = os.path.dirname(os.path.abspath(__file__))
            dirs = [os.path.join(here, "fonts"), os.path.expanduser("~/.fonts"), os.path.expanduser("~/.local/share/fonts"),
                    "/usr/share/fonts/truetype/monocraft", "/usr/local/share/fonts"]
            paths = [os.environ.get("TOMBI_PIXEL_FONT", "")] + [os.path.join(d, n) for d in dirs for n in self.PIXEL_FONT_NAMES]
            for path in paths:
                if path and os.path.isfile(path):
                    try:
                        from PIL import ImageFont
                        GlyphPool._pixel = ImageFont.truetype(path, 9)
                        break
                    except Exception:
                        pass
        return GlyphPool._pixel

    def _synth_armenian(self, ch, h, clut):
        """Builds an Armenian letter."""
        ref = self.get("a", h, clut)
        if ref is None or h not in (8, 16, TITLE_HEIGHT):
            return None
        if h == 8 and self._pixel_font() is not None:
            # the 8 px font (item names, short notices) from a pixel font made for this size (Monocraft, SIL OFL 1.1:
            # 5 px letters on a 6 px advance, 8 rows with the descender, both cases): its own pixels at its native
            # 9 px size, nothing scaled.  The bitmap keeps the cell's row size; only the advance is the font's
            from PIL import Image, ImageDraw
            font = self._pixel_font()
            wd = ref.width
            im = Image.new("L", (wd + 4, h + 4), 0)
            ImageDraw.Draw(im).text((0, -1), ch, font=font, fill=255)
            im = im.point(lambda v: 255 if v >= 128 else 0)
            box = im.getbbox()
            missing = Image.new("L", im.size, 0)
            ImageDraw.Draw(missing).text((0, -1), "\uffff", font=font, fill=255)
            if box is not None and box[3] <= h and im.tobytes() != missing.point(lambda v: 255 if v >= 128 else 0).tobytes():
                adv = max(2, min(wd, int(round(font.getlength(ch)))))
                if ch in self.ARMENIAN_MARKS:
                    im, adv = im.crop((box[0], 0, box[0] + wd, h)), min(wd, box[2] - box[0] + 1)   # a mark: its own columns
                # bold the bitmap way: every pixel doubled to the right (the font's own bold faces are not on the pixel
                # grid at this size, and 1 px strokes looked thin beside the disc's), and two more pixels of advance:
                # one for the wider strokes, one so that the bold letters do not touch (the whole 8 px cell)
                from PIL import ImageChops
                im = ImageChops.lighter(im, ImageChops.offset(im, 1, 0))
                adv = min(wd, adv + 2)
                px = [1 if v else 0 for v in im.crop((0, 0, wd, h)).tobytes()]
                # ... and the disc letters' shade: a grey pixel (value 2) to the right of every stroke
                for i in range(len(px)):
                    if not px[i] and i % wd and px[i - 1] == 1:
                        px[i] = 2
                g = _glyph_from_pixels(clut, h, wd, ref.hand, px, ch)
                g.width = adv
                return g
            # a character the pixel font lacks: the system font's shape below
        if h == 8:
            # the 8 px font (item names, short notices): the cell is too small for the lowercase shapes, so both cases
            # are the capital, 7 x 7 and solid
            try:
                from PIL import Image, ImageDraw, ImageFont
                font = ImageFont.truetype(self.ARMENIAN_FONTS[0], 96)
            except Exception:
                return None
            up = ch.upper() if len(ch.upper()) == 1 and 0x0531 <= ord(ch.upper()) <= 0x0556 else ch
            x0, y0, x1, y1 = font.getbbox(up)
            if x1 <= x0 or y1 <= y0:
                return None
            cy0, base = font.getbbox("\u0540")[1], font.getmetrics()[0]
            letter = 0x0531 <= ord(up) <= 0x0556
            top, bot = (cy0, base) if letter else (min(y0, cy0), max(y1, base))
            im = Image.new("L", (x1 - x0, bot - top), 0)
            ImageDraw.Draw(im).text((-x0, -top), up, font=font, fill=255)
            wd = ref.width
            sm = im.resize((7 if letter else max(2, min(7, int(round((x1 - x0) * 7.0 / (base - cy0))))), 7), Image.LANCZOS)
            px = [0] * (wd * h)
            for y in range(7):
                for x in range(sm.width):
                    if sm.getpixel((x, y)) >= 80 and x < wd:
                        px[y * wd + x] = 1
            return _glyph_from_pixels(clut, h, wd, ref.hand, px, ch)
        try:
            from PIL import Image, ImageDraw, ImageFont
            font = ImageFont.truetype(self.ARMENIAN_FONTS[0], 80)
        except Exception:
            return None
        wd = ref.width
        if h == 16:
            # the dialogue font: a semibold drawn 8 times the size and reduced to the 8 x 16 cell, so the letters are
            # as tall as the disc's (baseline on row 12, x-height 8 rows); the regular face at 13 px was two rows lower
            # and one pixel thin, hard to read next to the disc's letters, and the bold one alone too heavy
            K = 8
            try:
                bold = ImageFont.truetype(self.ARMENIAN_FONTS[1], int(14.5 * K))
            except Exception:
                return None
            big = Image.new("L", (int(bold.getlength("\u0561")), h * K), 0)
            ImageDraw.Draw(big).text((0, 12 * K - bold.getmetrics()[0]), ch, font=bold, fill=255)
            # semibold: the font has no such face, so the regular and the bold ones half and half
            reg = ImageFont.truetype(self.ARMENIAN_FONTS[0], int(14.5 * K))
            thin = Image.new("L", big.size, 0)
            ImageDraw.Draw(thin).text((0, 12 * K - reg.getmetrics()[0]), ch, font=reg, fill=255)
            big = Image.blend(big, thin, 0.5)
            sm = big.resize((wd, h), Image.LANCZOS)
            width = wd
            if ch in self.ARMENIAN_MARKS:
                # a mark inside a word: a 4 px cell (a whole one split the word in two), the mark's own columns only
                box = sm.point(lambda v: 255 if v >= 90 else 0).getbbox()
                if box is None:
                    return None
                x0 = max(0, min(box[0], wd - 4))
                mark = Image.new("L", (wd, h), 0)
                mark.paste(sm.crop((x0, 0, x0 + 4, h)), (0, 0))
                sm, width = mark, 4
            px = [next((v for t, v in self.DIALOGUE_BOLD if c / 255.0 >= t), 0) for c in sm.tobytes()]
            g = _glyph_from_pixels(clut, h, wd, ref.hand, px, ch)
            # the bitmap keeps the cell's row size (the header's first word, rows of 16-bit words, which the game loads
            # the glyph with); only the advance is 4.  Packed 4 px a row, the game read every other row and then the
            # next glyph's data (a stray pixel under the mark)
            g.width = width
            return g
        # event titles: 16 x 24, a fill (2) inside a 1 px outline (1); drawn big, narrowed to the cell and thresholded
        asc, desc = font.getmetrics()
        adv = int(round(font.getlength(ch)))
        big = Image.new("L", (adv, asc + desc), 0)
        ImageDraw.Draw(big).text((0, 0), ch, font=font, fill=255)
        cap = font.getbbox("\u0540")                                     # a capital's top .. baseline
        sy = 19.0 / (asc - cap[1])                                         # capitals: 19 rows of fill (rows 3..21)
        small = big.resize((13, max(1, int(round((asc + desc) * sy)))), Image.LANCZOS)
        top = 3 - int(round(cap[1] * sy))
        fill = set()
        sp = small.load()
        for y in range(small.height):
            for x in range(13):
                if sp[x, y] >= 96:
                    fill.add((x + 1, y + top))
        if not fill:
            return None
        low = max(y for x, y in fill)
        if low > 22:                                                       # descenders: the letter goes up, as the disc's g
            fill = {(x, y - (low - 22)) for x, y in fill}
        hi = min(y for x, y in fill)
        if hi < 1:
            fill = {(x, y + 1 - hi) for x, y in fill if y + 1 - hi <= 22}
        px = [0] * (wd * h)
        for x, y in fill:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    if 0 <= x + dx < wd and 0 <= y + dy < h:
                        px[(y + dy) * wd + x + dx] = 1
        for x, y in fill:
            if 0 <= x < wd and 0 <= y < h:
                px[y * wd + x] = 2
        return _glyph_from_pixels(clut, h, wd, ref.hand, px, ch)

    def _synth_colon(self, h, clut):
        """':' is on no disc: the '.' glyph plus a copy of its dot raised to where ';' has its upper dot (or, without ';',
        as far above the dot as the dot is tall plus a gap of the same size)."""
        dot = self.get(".", h, clut)
        if dot is None:
            return None
        wd = dot.width
        dp = dot.pixels()
        rows = lambda p, r: p[r * wd:(r + 1) * wd]
        drows = [r for r in range(h) if any(rows(dp, r))]
        if not drows:
            return None
        semi = self.get(";", h, clut)
        top = None
        if semi is not None and semi.width == wd:
            sp = semi.pixels()
            srows = [r for r in range(h) if any(rows(sp, r))]
            if srows:
                top = srows[0]
        n = drows[-1] - drows[0] + 1
        if top is None or top + n > drows[0]:
            top = drows[0] - 2 * n
        if top < 0:
            return None
        out = list(dp)
        for i, r in enumerate(drows):
            out[(top + r - drows[0]) * wd:(top + r - drows[0] + 1) * wd] = rows(dp, r)
        return _glyph_from_pixels(clut, h, wd, dot.hand, out, ":")


def _shift_up(px, wd, h):
    """Moves the glyph up one row: drops the first empty row between ink rows (the gap under an accent), or the top row
    when there is none (an accented capital that fills the cell: its accent loses one row). The last row becomes empty."""
    rows = [r for r in range(h) if any(px[r * wd:(r + 1) * wd])]
    if not rows or rows[-1] == 0:
        return px
    gap = next((r for r in range(rows[0] + 1, rows[-1]) if r not in rows), None)
    drop = gap if gap is not None else 0
    return px[:drop * wd] + px[(drop + 1) * wd:] + [0] * wd


def shift_glyphs(w, shifts):
    """shifts: {height (str/int): {char: dx or [dx, dy]}}. Moves the bitmap of every glyph of w with that character and
    height dx pixels right (negative: left) inside its cell, where the cell has empty columns to spare (the advance is fixed
    by the cell width, so this is how a glyph gets more room on one side, e.g. the 16 px ',' that sat on the column of the
    letter before it). A negative dy moves it up that many rows (_shift_up: the empty row under the accent goes first), for
    the 8 px accented letters of the PAL Spanish font, drawn one row below the baseline of the plain ones (á, é, ñ, Á...).
    Replaces the Glyph objects (they can be shared with other clones); returns how many glyphs moved."""
    n = 0
    for i, g in enumerate(w.glyphs):
        v = (shifts.get(str(g.height)) or {}).get(g.char) if g.char and g.width and g.height else None
        dx, dy = (v[0], v[1]) if isinstance(v, (list, tuple)) else (v or 0, 0)
        if not dx and not dy:
            continue
        wd, px = g.width, g.pixels()
        cols = [c for c in range(wd) if any(px[r * wd + c] for r in range(g.height))]
        if not cols:
            continue
        dx = max(min(dx, wd - 1 - cols[-1]), -cols[0])
        if not dx and dy >= 0:
            continue
        out = [0] * (wd * g.height)
        for r in range(g.height):
            for c in range(cols[0], cols[-1] + 1):
                out[r * wd + c + dx] = px[r * wd + c]
        for _ in range(max(0, -dy)):
            out = _shift_up(out, wd, g.height)
        ng = _glyph_from_pixels(g.clut, g.height, wd, g.hand, out, g.char)
        w.glyphs[i] = ng
        if i < len(w.glyph_ptrs):          # an original glyph: encode() copies glyph_blob, so rewrite it there (same size)
            o = w.glyph_ptrs[i] - (144 + 2 * len(w.glyph_ptrs))
            w.glyph_blob = w.glyph_blob[:o] + ng.raw() + w.glyph_blob[o + len(ng.raw()):]
        n += 1
    return n


def _glyph_from_pixels(clut, h, wd, hand, px, ch):
    """Makes a glyph from its pixels."""
    if len(px) % 2:
        px = px + [0]
    img = bytes(px[i] | (px[i + 1] << 4) for i in range(0, len(px), 2))
    g = Glyph(clut, h, wd, hand, img)
    g.char = ch
    return g


def _compose_accent(cap, low, low_acc, ch, clut):
    """Builds a capital with an accent from other letters."""
    wd, h = cap.width, cap.height
    cp, lp, ap = cap.pixels(), low.pixels(), low_acc.pixels()
    rows = lambda p, r: p[r * wd:(r + 1) * wd]
    acc = [r for r in range(h) if rows(ap, r) != rows(lp, r) and any(rows(ap, r)) and not any(rows(lp, r))]
    if not acc or acc != list(range(acc[0], acc[-1] + 1)):
        return None
    top = next((r for r in range(h) if any(rows(cp, r))), h)
    shift = top - 1 - acc[-1]               # accent sits right above the capital
    if acc[0] + shift < 0:
        return None
    out = list(cp)
    for r in acc:
        out[(r + shift) * wd:(r + shift + 1) * wd] = rows(ap, r)
    return _glyph_from_pixels(clut, h, wd, cap.hand, out, ch)


# ---- self test ----------------------------------------------------------------------------------------------------

def check(path):
    """Checks that files are the same after decoding and encoding them."""
    files = [path] if os.path.isfile(path) else sorted(
        os.path.join(d, f) for d, _, fs in os.walk(path) for f in fs if f.upper().endswith(".WFM"))
    ok = textok = 0
    for f in files:
        data = open(f, "rb").read()
        try:
            w = decode(data)
            same = encode(w) == data
            t = all(text_to_words(w, words_to_text(w, d.words, d.font), d.font) == d.words for d in w.dialogues)
        except Exception as e:
            print("%s: %s" % (f, e))
            continue
        ok += same
        textok += t
        if not same or not t:
            print("%s: %s" % (f, "bytes differ" if not same else "text differs"))
    print("identical: %d/%d (text round trip %d/%d)" % (ok, len(files), textok, len(files)))
    return 0 if ok == len(files) == textok else 1


if __name__ == "__main__":
    a = [x for x in sys.argv[1:] if x != "--check"]
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    sys.exit(check(a[0] if a else os.path.join(root, "game", "disc", "fs")))
