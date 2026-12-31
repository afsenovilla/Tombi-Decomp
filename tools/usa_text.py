#!/usr/bin/env python3
"""Text patches on the USA disc (Tomba!, SCUS-94236), first stage: the dialogue banks.

The USA disc has no *.WFM files: its WFM3 banks (the same format, tools/wfm_py.py) are sections of the GAM-compressed
area containers (AREAnn/A0xx.GAM, D*.GAM).  A container unpacks to the sections of the area's load list
(SYS/LDARnn.BIN: 20-byte entries, the type in the top byte of the word at +4, the size at +12) one after another,
4-aligned; a bank is a section of type 0xD0 + n.  Every USA bank has a PAL English twin with the same dialogues in the
same order (docs/USA.md "English text: USA vs PAL"), told apart by its number of dialogues (BANKS below), so the
"edits" of a text patch (PAL path -> {index: text}) apply to it as they are.

  usa_text.py list USA_FS                      the banks: file, offset, size, dialogues, glyphs, PAL twin
  usa_text.py dump USA_FS PAL_NAME [N]         the first N (all) dialogues of the bank paired with e.g. MFNT000B
  usa_text.py tpatch USA_DATA PATCH.json -o OUT.tpatch   the patch compiled for the USA port (USA_DATA: data_usa of
                                               tools/extract_data.py; cmd_tpatch)
  usa_text.py build USA_FS PATCH.json OUT_DIR  the patched files (containers repacked, load lists with the new sizes)
                                               under OUT_DIR, and a check that every new bank reads back from them

The event titles (the CFNT999B bank) carry their own layout after the letters (free-form titles of the port).
Not done here (docs/STATUS.md): the sub-screens' banks of SYSTEM/DSPSUB*.BIN, the file table of SCUS_942.36 (the repacked containers change size), the
.tpatch form and the runtime side.
"""
import argparse, glob, json, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gam_py
import title_layout as TL
import wfm_py as W

# dialogues in the bank -> the PAL English file with the same dialogues (every count is different)
BANKS = {136: "CFNT999B", 174: "MFNT000B", 118: "MFNT001B", 345: "MFNT010B", 461: "MFNT020B", 259: "MFNT030B",
         258: "MFNT040B", 318: "MFNT050B", 220: "MFNT060B", 213: "MFNT080B", 223: "MFNT090B", 275: "MFNT100B",
         267: "MFNT110B", 208: "MFNT130B", 227: "MFNT140B", 249: "MFNT160B", 290: "MFNT170B", 247: "MFNT180B",
         424: "MFNT190B"}
ENTRY = struct.Struct("<hBBIIIi")
# a patch's "menus" file (PAL, English) -> the USA file with the same tables
EXE = "SCUS_942.36"
# list names the USA disc words differently: PAL's English name (the patches' key) -> the USA one
USA_NAMES = {"Treasures of the Mansion?": "Treasures from the Mansion?", "The Greatest Smile!": "The World's Greatest Smile!",
             "The Greatest Pout?": "The World's Greatest Pout?", "Familiar Looking Mansion": "A Familiar Looking Mansion",
             "When the Wind Dies...": "When the Wind Dies Down...", "Precious Treasure Chest?": "A Precious Treasure Chest?",
             "The Black Water": "Wonders of the Black Water"}
MENU_FILES = {"SYSTEM/D0SPSUB.BIN": "SYSTEM/DSPSUB.BIN", "SYSTEM/D0SPSUB3.BIN": "SYSTEM/DSPSUB3.BIN",
              "SYSTEM/D0SPSUB2.BIN": "SYSTEM/DSPSUB2.BIN"}
Z8 = (("P", 0, 0), ("'", 1, 0), ("'", 1, -1), ("'", 1, -2), ("'", 1, -3), ("'", 1, -4), ("+", 3, 0))   # add_missing


def usa_charmap():
    """the PAL table plus the retouched USA glyphs (tools/wfm_charmap_usa.json), installed for wfm_py"""
    cm = W.charmap()
    cm.update(json.load(open(os.path.join(HERE, "wfm_charmap_usa.json"), encoding="utf-8")))
    return cm


class Bank:
    """A group of texts of the American version."""
    def __init__(self, rel, off, data, sizes):
        """data: the container from the bank on; sizes: the sizes of the bank sections of the area's load list (the
        bank's own end is not in its header: it is the one size that decodes and encodes back to the same bytes)"""
        self.rel, self.off, self.w = rel, off, None
        for size in sorted(set(sizes)):          # the smallest that fits (a longer slice can be read too: a last
            try:                                 # dialogue without a terminator takes what follows)
                w = W.decode(data[:size])
                enc = W.encode(w)
            except Exception:
                continue
            if len(enc) + 3 & ~3 == size and enc == data[:len(enc)]:
                self.w, self.size = w, len(enc)
                break
        if self.w is None:
            raise SystemExit("%s @%X: no bank section of the load list fits (%s)" % (rel, off, sorted(set(sizes))))
        self.pal = BANKS.get(len(self.w.dialogues))


def load_patch(path):
    """A translation JSON as the USA disc takes it: "usaWords", [[PAL's, USA's], ...], are words that differ there (the
    hero is Tombi on the PAL disc and Tomba on this one), changed in every text in the order given."""
    patch = json.load(open(path, encoding="utf-8"))
    words = patch.pop("usaWords", [])

    def change(v):
        """Changes some words of a text."""
        if isinstance(v, str):
            for old, new in words: v = v.replace(old, new)
            return v
        if isinstance(v, list): return [change(x) for x in v]
        if isinstance(v, dict): return {k: change(x) for k, x in v.items()}
        return v
    return change(patch) if words else patch


def list_sizes(fs, rel):
    """the sizes of the bank sections (type 0xD0 + n) of the load list of rel's area"""
    lst = open(os.path.join(fs, "SYS", "LDAR%s.BIN" % rel[4:6]), "rb").read()
    return [ENTRY.unpack_from(lst, o)[5] for o in range(0, len(lst) - 19, 20) if ENTRY.unpack_from(lst, o)[3] >> 28 == 0xD]


def containers(fs):
    """{relative path: unpacked bytes} of the area files that hold a bank"""
    out = {}
    for f in sorted(glob.glob(os.path.join(fs, "AREA*", "*.GAM")) + glob.glob(os.path.join(fs, "AREA*", "*.000"))):
        raw = open(f, "rb").read()
        try:
            d = gam_py.unpack(raw) if raw[:4] == b"GAM\0" else raw
        except Exception:
            continue
        if b"WFM3" in d:
            out[os.path.relpath(f, fs).replace(os.sep, "/")] = d
    return out


def banks(fs):
    """[Bank] of every area container, and the unpacked containers"""
    usa_charmap()
    cont, out = containers(fs), []
    for rel, d in cont.items():
        o = d.find(b"WFM3")
        while o >= 0:
            out.append(Bank(rel, o, d[o:], list_sizes(fs, rel)))
            o = d.find(b"WFM3", o + 4)
    return out, cont


def add_missing(pool):
    """The characters the patches borrow on the PAL disc from its other languages, which the English-only USA disc
    lacks, built as the PAL disc draws them (compared with its glyphs; the plain 'o' is the same bitmap on both discs):
      o-acute, 16 px: the 'o' with the two rows of the acute over it, which are row 4 of the USA 'd' (two pixels)
                      moved 2 and 3 pixels left;
      o-acute, 8 px:  the 'o' one row lower and the acute in rows 0-1.  No USA 8 px glyph has those two rows, so they
                      are written here: three pixels each (column, palette index);
      '-', 8 px:      the bar of the 8 px '+' (its row 3) alone.
      'Z', 8 px:      every row of the PAL 'Z' is a row of a USA 8 px glyph moved sideways (Z8: source letter, row,
                      pixels to the right): the top of 'P', the apostrophe's stroke stepping left, the bar of '+'.
    The Polish letters with an acute (wfm_py.GlyphPool._synth_polish) take their mark from this o-acute."""
    shift = lambda R, dx: [R[c - dx] if 0 <= c - dx < len(R) else 0 for c in range(len(R))]
    for clut, o in list(pool.by.get("o", {}).get(16, {}).items()):
        d = pool.get("d", 16, clut)
        if d is None or d.width != o.width or pool.get("\u00f3", 16, clut):
            continue
        wd = o.width
        px, bar = o.pixels(), d.pixels()[4 * wd:5 * wd]
        px[2 * wd:3 * wd], px[3 * wd:4 * wd] = shift(bar, -2), shift(bar, -3)
        pool.by.setdefault("\u00f3", {}).setdefault(16, {})[clut] = W._glyph_from_pixels(clut, 16, wd, o.hand, px, "\u00f3")
    for clut, o in list(pool.by.get("o", {}).get(8, {}).items()):
        if pool.get("\u00f3", 8, clut) or o.width != 8:
            continue
        px = o.pixels()
        px = [0] * 8 + px[:56]                       # one row lower
        for r, cells in ((0, ((3, 0xE), (4, 1), (5, 2))), (1, ((3, 1), (4, 2), (5, 0xE)))):
            for c, v in cells:
                px[r * 8 + c] = v
        pool.by.setdefault("\u00f3", {}).setdefault(8, {})[clut] = W._glyph_from_pixels(clut, 8, 8, o.hand, px, "\u00f3")
    for clut, p8 in list(pool.by.get("P", {}).get(8, {}).items()):
        src = {ch: pool.get(ch, 8, clut) for ch, _, _ in Z8}
        if pool.get("Z", 8, clut) or any(g is None or g.width != 8 for g in src.values()):
            continue
        px = []
        for ch, r, dx in Z8:
            px += shift(src[ch].pixels()[r * 8:r * 8 + 8], dx)
        px += [0] * (64 - len(px))
        pool.by.setdefault("Z", {}).setdefault(8, {})[clut] = W._glyph_from_pixels(clut, 8, 8, p8.hand, px, "Z")
    for clut, plus in list(pool.by.get("+", {}).get(8, {}).items()):
        if pool.get("-", 8, clut) or plus.width != 8:
            continue
        px = [0] * 64
        px[24:32] = plus.pixels()[24:32]
        pool.by.setdefault("-", {}).setdefault(8, {})[clut] = W._glyph_from_pixels(clut, 8, 8, plus.hand, px, "-")


def add_title_glyphs(pool):
    """The 24 px letters of tools/usa_glyphs24.json (Z, j, i-acute, '-': tools/usa_glyph_recipes.py), built from spans
    of rows of the USA disc's own 24 px glyphs; the Polish title letters (wfm_py.GlyphPool._synth_polish_title) take
    their base letters and the acute from them."""
    table = json.load(open(os.path.join(HERE, "usa_glyphs24.json"), encoding="utf-8"))
    for clut, t in list(pool.by.get("T", {}).get(24, {}).items()):
        wd = t.width
        for ch, rec in table.items():
            if pool.get(ch, 24, clut):
                continue
            px = [0] * (wd * 24)
            for r, row in enumerate(rec):
                for sch, sr, dx, c0, c1 in row:
                    g = pool.get(sch, 24, clut)
                    if g is None or g.width != wd:
                        px = None
                        break
                    spx = g.pixels()
                    for c in range(c0, c1):
                        px[r * wd + c] = spx[sr * wd + c - dx]
                if px is None:
                    break
            if px is not None:
                pool.by.setdefault(ch, {}).setdefault(24, {})[clut] = W._glyph_from_pixels(clut, 24, wd, t.hand, px, ch)


def explain_spans(TB, gp, d, o, w, h, most=4):
    """A span op (3, w, h, rows) for a bitmap whose rows are made of stretches of rows of the disc's glyphs
    (add_title_glyphs and the letters built on them): rows = [[(source, glyph offset, row, dx, first column, end
    column), ...]]; None when a row needs more than `most` spans."""
    key = ("spans", w, h)
    if key not in gp.rowidx:
        seen = {}
        for si, go in gp.byfile.get((None, w, h), ()):
            for r, R in enumerate(TB.glyph_rows(gp.sources[si][1], go, w, h)):
                seen.setdefault(R, (si, go, r))
        gp.rowidx[key] = list(seen.items())
    rows, out = gp.rowidx[key], []
    for T in TB.glyph_rows(d, o, w, h):
        spans, c = [], 0
        while c < w:
            if not T[c]:
                c += 1
                continue
            best = None
            for R, (si, go, r) in rows:
                for dx in range(-10, 11):
                    e = c
                    while e < w and 0 <= e - dx < w and R[e - dx] == T[e]:
                        e += 1
                    while e > c and not T[e - 1]:
                        e -= 1
                    if e > c and (best is None or e - c > best[5] - best[4]):
                        best = (si, go, r, dx, c, e)
            if best is None:
                return None
            spans.append(best)
            c = best[5]
        if len(spans) > most:
            return None
        out.append(spans)
    return (3, w, h, out)


def fix_list(lst, area_rel, old, new):
    """the load list with the size of every bank section of `old` bytes (4-aligned) set to `new`; the count changed"""
    lst, n = bytearray(lst), 0
    for o in range(0, len(lst) - 19, 20):
        _, _, _, word, _, size, _ = ENTRY.unpack_from(lst, o)
        if word >> 28 == 0xD and size == (old + 3 & ~3):
            struct.pack_into("<I", lst, o + 12, new + 3 & ~3)
            n += 1
    return bytes(lst), n


def cmd_list(a):
    """Command "list": prints the groups of texts."""
    bs, _ = banks(a.fs)
    for b in bs:
        print("%-18s @%05X  %5d bytes  %3d dialogues  %3d glyphs  %s" % (b.rel, b.off, b.size, len(b.w.dialogues),
                                                                        len(b.w.glyphs), b.pal or "?"))
    print("%d banks in %d files" % (len(bs), len({b.rel for b in bs})))


def cmd_dump(a):
    """Command "dump": prints a group's texts."""
    bs, _ = banks(a.fs)
    b = next(b for b in bs if b.pal == a.name)
    for k, d in enumerate(b.w.dialogues[:a.n or None]):
        print("#%d %r" % (k, W.words_to_text(b.w, d.words, d.font)))


def rebuild(fs, patch):
    """the patch's dialogue edits applied: (banks, unpacked containers, {(rel, offset): new bank}, {rel: new unpacked
    container}, {load list path: new bytes}, dialogues written)"""
    edits = {}                                   # PAL base name -> {index: text} (the copies in other areas agree)
    for path, e in patch.get("edits", {}).items():
        edits.setdefault(os.path.splitext(os.path.basename(path))[0], {}).update({int(k): v for k, v in e.items()})
    bs, cont = banks(fs)
    W.set_font(patch)
    pool = W.GlyphPool()
    for b in bs:
        pool.add(b.w)
    add_missing(pool)
    add_title_glyphs(pool)
    shifts = {int(h): v for h, v in patch.get("glyphShift", {}).items()}
    new, done, errors = {}, 0, []
    for b in bs:
        e = edits.get(b.pal)
        if not e:
            continue
        for idx, text in sorted(e.items()):
            d = b.w.dialogues[idx]
            try:
                d.words = W.text_to_words(b.w, text, d.font, pool)
                if b.pal.startswith("CFNT") and d.words:
                    # an event title: its own layout after the letters, as tools/text_core.py writes it (the port lays
                    # the tiles out from it, port2/shims/psyq.c port_title_layout; the lists of the overlays stay)
                    lines = TL.text_to_lines(text)[0]
                    if idx == 0:                 # the "completed" banner: one line
                        flat = []
                        for l in lines:
                            flat += [1 if flat and j == 0 else g for j, g in enumerate(l)]
                        lines = [flat] if flat else []
                    if sum(map(len, lines)) != len(d.words):
                        raise W.WfmError("the title's letters and its layout differ")
                    d.words = d.words + W.title_tail(lines)
                done += 1
            except W.WfmError as ex:
                errors.append("%s (%s) #%d: %s" % (b.rel, b.pal, idx, ex))
        if shifts:
            W.shift_glyphs(b.w, shifts)
        new[(b.rel, b.off)] = W.encode(b.w)
    if errors:
        print("\n".join(errors[:40]))
        raise SystemExit("%d errors, nothing written" % len(errors))
    lists, out = {}, {}
    for rel, d in cont.items():
        mine = sorted((b for b in bs if b.rel == rel and (rel, b.off) in new), key=lambda b: -b.off)
        if not mine:
            continue
        d = bytearray(d)
        lrel = "SYS/LDAR%s.BIN" % rel[4:6]
        lst = lists.get(lrel) or open(os.path.join(fs, lrel), "rb").read()
        for b in mine:
            data = new[(rel, b.off)]
            old, size = b.size + 3 & ~3, len(data) + 3 & ~3
            d[b.off:b.off + old] = data + b"\0" * (size - len(data))
            if size != old:
                lst, n = fix_list(lst, rel, b.size, len(data))
                if not n:                        # (the same bank in another container of the area: done already)
                    n = sum(1 for o in range(0, len(lst) - 19, 20)
                            if ENTRY.unpack_from(lst, o)[3] >> 28 == 0xD and ENTRY.unpack_from(lst, o)[5] == size)
                if not n:
                    raise SystemExit("%s @%X: no entry of %d bytes in %s" % (rel, b.off, old, lrel))
        lists[lrel] = lst
        out[rel] = bytes(d)
    # the sub-screens' description banks ("Ver" of the item list, the event list's hints): WFM3 banks inside the
    # overlays' files, rewritten in their own room (tools/subscreen_text.py apply_descriptions)
    import subscreen_text as SS
    plain = {}
    for pal_path, spec in sorted((patch.get("menus") or {}).items()):
        rel = MENU_FILES.get(pal_path)
        if rel is None:
            continue
        data = open(os.path.join(fs, rel), "rb").read()
        d = data
        try:
            for key, n in (("eventDescriptions", 200), ("itemDescriptions", 205)):
                if spec.get(key):
                    d = SS.apply_descriptions(d, spec[key], n, pool)
                    done += len(spec[key])
            # the lists' names (events, items): the same strings as PAL's English ones but for USA_NAMES, in the USA
            # disc's own glyph encoding; the patch's own letters as the glyphs the port draws (SS.usa_chars)
            SS.USA, SS.CHARS = True, SS.usa_chars(spec)
            have = {t for _, t in SS.dump(d)}
            for key, fn in (("eventNames", SS.apply_event_names), ("itemNames", SS.apply_names)):
                names = {}
                for old, name in (spec.get(key) or {}).items():
                    old = USA_NAMES.get(old, old)
                    if old in have and old != name:
                        names[old] = name
                if names:
                    d = fn(d, names)
                    done += len(names)
            if spec.get("messages") or spec.get("locations"):      # the memory card screen (SS.apply_card_usa)
                d = SS.apply_card_usa(d, spec, SS.usa_small_chars(spec))
                done += len(spec.get("messages") or {}) + len(spec.get("locations") or {})
            if spec.get("placeNames"):       # the warp popup's places: the small font (SS.apply_places_usa)
                names = {o.rstrip("\n") if o.endswith("\n") else o: n[:-1] if n.endswith("\n") else n for o, n in spec["placeNames"].items()}
                d = SS.apply_places_usa(d, {o: n for o, n in names.items() if o != n}, SS.usa_small_chars(spec))
                done += len(names)
        except SS.SubscreenError as ex:
            raise SystemExit("%s: %s" % (rel, ex))
        finally:
            SS.USA, SS.CHARS = False, {}
        if d != data:
            plain[rel] = d
    # the options screens' texts and the title screen's (tools/menu_text.py apply_usa, apply_usa_title)
    spec = (patch.get("menus") or {}).get("SYSTEM/O0PTSUB0.BIN") or {}
    if spec.get("options"):
        import menu_text as MT
        rel = "SYSTEM/OPTSUB00.BIN"
        try:
            lang, src = MT.usa_lang(spec), open(os.path.join(fs, rel), "rb").read()
            plain[rel] = MT.apply_usa_title(src, spec, lang, MT.apply_usa(src, spec, lang))
        except MT.MenuError as ex:
            raise SystemExit("%s: %s" % (rel, ex))
        done += len(spec["options"])
    # the pause / Select menu words (tools/pause_text.py): the lists of the executable, which is PAL's MAIN0 here.  The
    # port has the executable compiled in and takes the lists from the patch's copy (port_tpatch_install_pause)
    spec = (patch.get("menus") or {}).get("EXE/MAIN0.EXE") or {}
    if spec.get("pauseStrip"):
        import pause_text as PT
        try:
            lists[EXE] = PT.apply_strip(open(os.path.join(fs, EXE), "rb").read(), spec, 0)
        except PT.PauseError as ex:
            raise SystemExit("%s: %s" % (EXE, ex))
    # the Status page's sprite words ("statusLabels" of the list screen's spec): the block in the executable's header
    # padding, as on PAL (subscreen_text.apply_status; the port reads it from the patch's copy, port_tpatch_install_status)
    sspec = (patch.get("menus") or {}).get("SYSTEM/D0SPSUB.BIN") or {}
    if sspec.get("statusLabels"):
        import subscreen_text as SS
        SS.USA, SS.CHARS = True, SS.usa_chars(sspec)
        try:
            lists[EXE] = SS.apply_status(lists.get(EXE) or open(os.path.join(fs, EXE), "rb").read(), sspec["statusLabels"])
        except SS.SubscreenError as ex:
            raise SystemExit("%s: %s" % (EXE, ex))
    return bs, cont, new, out, lists, done, plain


def new_offset(bs, new, rel, off):
    """where the bank at `off` of the container rel is after the banks before it changed size"""
    return off + sum((len(new[(rel, b.off)]) + 3 & ~3) - (b.size + 3 & ~3)
                     for b in bs if b.rel == rel and b.off < off and (rel, b.off) in new)


def cmd_build(a):
    """Command "build": puts a translation in the American version."""
    patch = load_patch(a.patch)
    bs, cont, new, newcont, lists, done, plain = rebuild(a.fs, patch)
    for rel, d in plain.items():
        os.makedirs(os.path.dirname(os.path.join(a.out, rel)), exist_ok=True)
        open(os.path.join(a.out, rel), "wb").write(d)
        print("%-18s descriptions rewritten in place" % rel)
    for rel, d in newcont.items():
        out = os.path.join(a.out, rel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        raw = open(os.path.join(a.fs, rel), "rb").read()
        packed = gam_py.pack(d) if raw[:4] == b"GAM\0" else d
        if raw[:4] == b"GAM\0" and gam_py.unpack(packed) != d:
            raise SystemExit("%s: the repacked container does not unpack to itself" % rel)
        open(out, "wb").write(packed)
        print("%-18s %7d -> %7d bytes (unpacked %d -> %d)" % (rel, len(raw), len(packed), len(cont[rel]), len(d)))
    for lrel, lst in lists.items():
        out = os.path.join(a.out, lrel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        open(out, "wb").write(lst)
    # read back: every written container unpacks to the bytes built above, each new bank at its place
    bad = 0
    for (rel, off), data in new.items():
        raw = open(os.path.join(a.out, rel), "rb").read()
        d = gam_py.unpack(raw) if raw[:4] == b"GAM\0" else raw
        o = new_offset(bs, new, rel, off)
        if d[o:o + len(data)] != data:
            bad += 1
    print("%d dialogues written in %d banks; %d banks do not read back" % (done, len(new), bad))


def cached_spans(TB, gp, d, o, w, h, memo={}):
    """Glyph description, computed once."""
    if h != 24:
        return None
    k = (w, h, d[o:o + (w * h + 1) // 2])
    if k not in memo:
        memo[k] = explain_spans(TB, gp, d, o, w, h)
    return memo[k]


class BankGlyphs:
    """tpatch_build.Glyphs over the banks inside the unpacked containers (sources: [(name, bytes)]; where: {source
    index: [(bank offset, bank size)]})"""

    def __new__(cls, TB, sources, where):
        """Creates the set of glyphs without reading a disc."""
        g = TB.Glyphs([])
        g.sources = sources
        for si, spans in where.items():
            b = sources[si][1]
            for off, size in spans:
                for o, w, h in TB.wfm_glyphs(b[off:off + size]):
                    o += off
                    g.img.setdefault((w, h, b[o:o + (w * h + 1) // 2]), (si, o))
                    g.byfile.setdefault((si, w, h), []).append((si, o))
                    g.byfile.setdefault((None, w, h), []).append((si, o))
        return g


def explain_rows(TB, gp, d, o, w, h, prefer, most=2):
    """A GLYPH op for a bitmap of which at most `most` rows are no row of a disc glyph (add_missing's acute of the 8 px
    letters): those rows go in the op itself, (None, their 8 pixels as nibbles, 0, 0) -> row code 0xFE in the file."""
    if w > 8:
        return None
    spec, lit = [], 0
    for r, R in enumerate(TB.glyph_rows(d, o, w, h)):
        if not any(R):
            spec.append(None)
            continue
        one = bytearray((w * h + 1) // 2)
        for c, v in enumerate(R):
            k = r * w + c
            one[k // 2] |= v << (4 if k & 1 else 0)
        op = gp.explain(bytes(one), 0, w, h, prefer)
        if op:
            spec.append(op[3][r])
        else:
            lit += 1
            spec.append((None, sum(v << 4 * c for c, v in enumerate(R)), 0, 0))
    return (2, w, h, spec) if lit <= most else None


def cmd_tpatch(a):
    """The .tpatch of the USA disc (tools/tpatch_build.py's format; port2/shims/tpatch.c).  A name ending in "|gam" is a
    GAM file taken unpacked: as a source its size and sha1 are the unpacked bytes'; as a rebuilt file the operations
    make the unpacked bytes (size and sha1 checked on them) and the game gets them packed again (the encoder of
    tools/gam_py.py, the same in C), under the name without the suffix."""
    import hashlib
    import tpatch_build as TB
    import extract_data as X
    patch = load_patch(a.patch)
    import subscreen_text as SS
    bs, cont, new, newcont, lists, done, plain = rebuild(a.data, patch)
    man = X.read_manifest(a.data)
    place = {p: (lba, n) for lba, n, stored, nbytes, p in man["files"] if stored == 2048}
    end = max(lba + n for lba, n, _, _, _ in man["files"])
    is_gam = lambda rel: open(os.path.join(a.data, rel), "rb").read(4) == b"GAM\0"
    name = lambda rel: rel + "|gam" if is_gam(rel) else rel
    sources = [(name(rel), d) for rel, d in sorted(cont.items())]
    sidx = {rel: i for i, (rel, _) in enumerate(sorted(cont.items()))}
    for lrel in sorted(lists):
        sidx[lrel] = len(sources)
        sources.append((lrel, open(os.path.join(a.data, lrel), "rb").read()))
    where = {}
    for b in bs:
        where.setdefault(sidx[b.rel], []).append((b.off, b.size))
    for rel in sorted(plain):                    # the overlays with the description banks: sources, their glyphs too
        sidx[rel] = len(sources)
        sources.append((rel, open(os.path.join(a.data, rel), "rb").read()))
        where[sidx[rel]] = [(s0, e0 - s0) for s0, e0 in SS._wfm_spans(sources[-1][1])]
    print("indexing %d sources (%d KB)" % (len(sources), sum(len(d) for _, d in sources) >> 10))
    idx, gp = TB.Index(sources), BankGlyphs(TB, sources, where)
    entries, own = [], 0
    for rel in sorted(newcont):
        d, segs = newcont[rel], []
        for b in bs:
            if b.rel != rel:
                continue
            off = new_offset(bs, new, rel, b.off)
            size = len(new[(rel, b.off)]) if (rel, b.off) in new else b.size
            for o, w, h in TB.wfm_glyphs(d[off:off + size]):
                o += off
                n = (w * h + 1) // 2
                hit = gp.img.get((w, h, d[o:o + n]))
                op = (0, hit[0], hit[1], n) if hit else gp.explain(d, o, w, h, sidx[rel]) or explain_rows(TB, gp, d, o, w, h, sidx[rel]) or cached_spans(TB, gp, d, o, w, h)
                if op:
                    segs.append((o, o + n, op))
                else:
                    own += 1                     # drawn by tools/wfm_py.py from a free font (the patch's ownGlyphs)
        ops, pos = [], 0
        for s, e, op in sorted(segs):
            if s < pos:
                continue
            if s > pos:
                ops += idx.delta(d[pos:s], sidx[rel])
            ops.append(op)
            pos = e
        if pos < len(d):
            ops += idx.delta(d[pos:], sidx[rel])
        lba, n = place[rel]
        ranges = [(lba, n)]
        if is_gam(rel):
            need = len(gam_py.encode(d)) + 2047 >> 11
            if need > n:
                ranges.append((end, need))
                end += need
        entries.append([name(rel), d, ranges, ops])
    for lrel in sorted(lists):
        entries.append([lrel, lists[lrel], [place[lrel]], idx.delta(lists[lrel], sidx[lrel])])
    for rel in sorted(plain):
        d, segs = plain[rel], []
        for s0, e0 in SS._wfm_spans(d):
            for o, w, h in TB.wfm_glyphs(d[s0:e0]):
                o += s0
                n = (w * h + 1) // 2
                hit = gp.img.get((w, h, d[o:o + n]))
                op = (0, hit[0], hit[1], n) if hit else gp.explain(d, o, w, h, sidx[rel]) or explain_rows(TB, gp, d, o, w, h, sidx[rel])
                if op:
                    segs.append((o, o + n, op))
                else:
                    own += 1
        ops, pos = [], 0
        for s0, e0, op in sorted(segs):
            if s0 < pos:
                continue
            if s0 > pos:
                ops += idx.delta(d[pos:s0], sidx[rel])
            ops.append(op)
            pos = e0
        if pos < len(d):
            ops += idx.delta(d[pos:], sidx[rel])
        entries.append([rel, d, [place[rel]], ops])
    TB.copy_disc_runs(entries, sources, TB.disc_grams(entries, sources))
    left = TB.disc_grams(entries, sources)
    if left:
        raise SystemExit("FAIL: %d literal %d-byte runs still occur in the source files (game data)" % (len(left), TB.CHECK))
    used, total = set(), 0
    for p, d, _, ops in entries:
        o = 0
        for op in ops:
            if op[0] == 0:
                used.add(op[1])
            elif op[0] == 1:
                total += len(op[1])
            elif op[0] == 3:
                used |= {sp[0] for row in op[3] for sp in row}
            else:
                used |= {sp[0] for sp in op[3] if sp and sp[0] is not None}
            o += (op[1] * op[2] + 1) // 2 if op[0] == 3 else TB.op_len(op)
        assert o == len(d), p
    used = sorted(used)
    remap = {si: k for k, si in enumerate(used)}
    title = (patch.get("title") or "").encode("utf-8")
    out = bytearray(b"TPCH" + struct.pack("<III", 2, len(used), len(entries)))
    out += hashlib.sha1(open(a.patch, "rb").read()).hexdigest().encode() + struct.pack("<H", len(title)) + title
    for si in used:
        p, d = sources[si]
        out += struct.pack("<H", len(p)) + p.encode() + struct.pack("<I", len(d)) + hashlib.sha1(d).digest()
    for p, d, ranges, ops in entries:
        out += struct.pack("<H", len(p)) + p.encode() + struct.pack("<I", len(d)) + hashlib.sha1(d).digest()
        out += struct.pack("<B", len(ranges)) + b"".join(struct.pack("<II", l, n) for l, n in ranges)
        out += struct.pack("<I", len(ops))
        for o in ops:
            if o[0] == 0:
                out += struct.pack("<BHII", 0, remap[o[1]], o[2], o[3])
            elif o[0] == 1:
                out += struct.pack("<BI", 1, len(o[1])) + o[1]
            elif o[0] == 3:
                out += struct.pack("<BHH", 3, o[1], o[2])
                for row in o[3]:
                    out += struct.pack("<B", len(row)) + b"".join(struct.pack("<HIBbBB", remap[sp[0]], *sp[1:]) for sp in row)
            else:
                out += struct.pack("<BHH", 2, o[1], o[2])
                for sp in o[3]:
                    out += (struct.pack("<HIBb", 0, 0, 0xFF, 0) if not sp else struct.pack("<HIBb", 0, sp[1], 0xFE, 0) if sp[0] is None
                            else struct.pack("<HIBb", remap[sp[0]], sp[1], sp[2], sp[3]))
    open(a.out, "wb").write(out)
    print("%s: %d dialogues, %d files from %d sources, %d literal bytes (%d glyph bitmaps among them), %d moved past "
          "the disc's end, %d bytes" % (a.out, done, len(entries), len(used), total, own,
                                        sum(len(e[2]) > 1 for e in entries), len(out)))


def main():
    """Command line entry."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list"); p.add_argument("fs"); p.set_defaults(f=cmd_list)
    p = sub.add_parser("dump"); p.add_argument("fs"); p.add_argument("name"); p.add_argument("n", nargs="?", type=int); p.set_defaults(f=cmd_dump)
    p = sub.add_parser("build"); p.add_argument("fs"); p.add_argument("patch"); p.add_argument("out"); p.set_defaults(f=cmd_build)
    p = sub.add_parser("tpatch"); p.add_argument("data"); p.add_argument("patch"); p.add_argument("-o", "--out", required=True); p.set_defaults(f=cmd_tpatch)
    a = ap.parse_args()
    a.f(a)


if __name__ == "__main__":
    main()
