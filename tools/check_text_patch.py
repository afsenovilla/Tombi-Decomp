#!/usr/bin/env python3
"""Validate a text patch (*.tombipatch.json) against the original disc with the text editor's own checks.

For every edited dialogue:
  - the text encodes (known tags, glyphs that exist in the PAL fonts): Project.validate; a character the file's own
    font lacks is added from another file's font of the same height, like the editor does (listed as a note; with
    --strict-glyphs it is an error); a character no font of the disc has (':' at 16 px, '%', ...) is always an error
  - the preview checks of the editor (text_preview): no line wider than the box (always: the original's own overflows do not
    excuse ours), no page with more lines than the box height allows, no page over 128 glyphs (for these two a problem the
    original already had is tolerated, a new one is not)
  - event titles: no more letters than the layout list (Project.title_problem; with "freeTitles": true in the patch a longer title
    is allowed: the native port lays it out from the text, the console shows its first letters, listed as console warnings), and every copy of the list (the I?NFO blocks
    and the per-area copies in X?NN, title_layout.copies) laid out as the text says (words not split, no leftover tiles); the "completed" banner (CFNT999 #0) at
    most as many letters as the executable's banner table (text_core pads a shorter one to that size)
  - control codes are kept: the sequence of tags other than {NL} and {BOX} (pauses, {WAIT}{CLEAR} pages, colours, voices,
    moves, choices, button/item codes {Cxxx}) must be identical to the original one
  - {BOX w h}: present iff the original has it; h <= original h (at {MOVE 0 0}, or the tallest box another language of
    the disc gives the same dialogue at the same place); w <= 312 when the original box is >= 240 wide or sits at
    {MOVE 0 0} (default position), <= 256 for one-line popups without MOVE, else <= original w (boxes placed next to a
    speaker with {MOVE dx dy}); dialogues 0-2 of MFNT files (item popup verbs, width constants in the executable)
    must not get wider (unless the patch sets verbFirst: the executable's box constants then follow
    the verb widths, Project.verb_deltas)
  - the patch's disc sha1 matches the disc
  - the whole patch, encoded like the tools do it (Project.encode_edited): every glyph word of every dialogue of the
    patched files is below the file's glyph count, and every WFM that changed size has its entries in the area load
    lists (SYS/LDnARxx.BIN) updated (tools/load_lists.py; a stale size let the next file overwrite the WFM's tail in
    memory: "UUUUUU" boxes and a crash in AREA00)
  - the pause menu's Si/No questions of EXE/MAIN5.EXE ("Cargar juego?", "Salir juego?", 8 px a glyph): the port widens
    their frame to the text plus a 12-px margin (port/fixes.txt, drawPauseMenu) and reads "Salir del juego?"; that box
    must still fit on the 320-px screen (pause_boxes)

  check_text_patch.py DISC.bin PATCH.tombipatch.json [-v]
Exit status 1 when anything fails.
"""
import argparse, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import text_core as C
import text_patch as TP
import text_preview as P
import wfm_py as W

MAX_W = 312
ONE_LINE_W = 256
STRICT_GLYPHS = False  # --strict-glyphs: a character the file's own font lacks is an error
NOTES = []
CONSOLE_SEEN = set()
CONSOLE = []         # freeTitles: titles longer than the console's layout lists (warnings: the native port shows them whole)
VERB_FIRST = False   # set from the patch: the executable patch (verb_order.py) then follows the verb box widths
TAG = re.compile(r"\{[^}]*\}")


def tags(text):
    """Tags of a text, without line breaks."""
    return [t for t in TAG.findall(text) if not t.startswith("{NL") and not t.startswith("{BOX")]


def placeholder(text):
    """A cut-content filler slot of the PAL disc ("···??", "!!!!!!!!!!", "..........???"): never shown by the retail game,
    so its box size says nothing about the room the speaker has; the port shows it only with --cut-content."""
    vis = re.sub(r"\s", "", TAG.sub("", text))
    return bool(vis) and all(c in ".·!?" for c in vis)


def box(text):
    """Size of the text box, when the text sets it."""
    m = re.search(r"\{BOX (\d+) (\d+)\}", text)
    return (int(m.group(1)), int(m.group(2))) if m else None


def problems_of(wc, words, detail=None):
    """Kinds of preview problems: {'wide', 'lines', 'chars'} (same rules as text_preview.render). detail (a list) gets a readable
    note per problem: page, line, width and how many px stick out of the box."""
    pages, bx = P.paginate(wc, words)
    out = set()
    for pn, p in enumerate(pages, 1):
        lines = p.lines[:-1] if len(p.lines) > 1 and not p.lines[-1] else p.lines
        if bx:
            bw, bh = bx
            for i in range(len(lines)):
                if p.width(i) > bw - 2 * P.MARGIN:
                    out.add("wide")
                    if detail is not None:
                        detail.append("page %d line %d is %d px wide, the box holds %d (%d px out: \"%s\")" % (
                            pn, i + 1, p.width(i), bw - 2 * P.MARGIN, p.width(i) - (bw - 2 * P.MARGIN), "".join(g.char or "?" for g in lines[i])))
            if len(lines) > (bh - 2 * P.MARGIN) // P.LINE_STEP:
                out.add("lines")
        if p.glyphs > P.GLYPH_LIMIT:
            out.add("chars")
    return out


def tallest_box(proj, path, idx, orig):
    """The tallest box the disc's other languages give this dialogue at the default position ({MOVE 0 0}), 0 if none:
    the retail game itself shows that height there. Only entries with the same control codes but the button / pause
    codes ({Cxxx}, numbered per file) are the same dialogue."""
    if "{MOVE 0 0}" not in orig:
        return 0
    sig = lambda t: [x for x in tags(t) if not re.match(r"\{C[0-9A-F]{3}\}", x)]
    best, (stem, ext) = 0, os.path.splitext(path)
    for lang in C.LANG_NAMES:
        try:
            other = proj.original(stem[:-1] + lang + ext, idx)
        except Exception:              # not every file has every language, nor the same number of dialogues
            continue
        b = box(other)
        if b and sig(other) == sig(orig):
            best = max(best, b[1])
    return best


def check_entry(proj, path, idx, text):
    """Checks one text of the patch; returns the errors."""
    errs = []
    orig = proj.original(path, idx)
    try:
        words, wc = proj.words(path, idx, text)
    except W.WfmError as e:
        return ["encode: %s" % e]
    if len(wc.glyphs) > len(proj.wfm(path).glyphs):
        miss = sorted({g.char or "?" for g in wc.glyphs[len(proj.wfm(path).glyphs):]})
        if STRICT_GLYPHS:
            errs.append("characters missing from this file's font (would be borrowed from another file): %s" % " ".join(miss))
        else:
            NOTES.append("%s #%d: glyphs added from another file's font of the same size: %s" % (path, idx, " ".join(miss)))
    tp = proj.title_problem(path, idx, text)
    if tp:
        errs.append("title: %s" % tp)
    cut = proj.title_console_cut(path, idx, text) if not tp else None
    if cut and (os.path.basename(path), idx) not in CONSOLE_SEEN:     # freeTitles: fine in the native port, cut on the console
        CONSOLE_SEEN.add((os.path.basename(path), idx))
        CONSOLE.append("%s #%d (and its copies in the other areas): %d letters, the console's layout shows only the first %d (the native port lays out the whole text)" % ((path, idx) + cut))
    if proj.title_max(path, idx) is None:          # ordinary dialogue
        ow, owc = proj.words(path, idx, orig)
        detail = []
        # a line wider than its box is always an error in our text (the game draws past the frame: "direcc|ión" in the
        # swimming lesson, AREA10/MFNT100S #238-243, slipped through while a 'wide' page of the original excused any other);
        # too many lines or glyphs on a page only when the original did not have that problem already
        new = (problems_of(wc, words, detail) - (problems_of(owc, ow) - {"wide"}))
        if idx in (0, 1, 2) and re.match(r"MFNT\d\d\d.\.WFM$", os.path.basename(path)):
            new.discard("lines")       # the item popup's verbs split by a line break: before / after the name
                                       # ("Zdobyto {NL}!", port2/runtime/msg_fixes.c port_popup_split), one line on screen
        if new:
            errs.append("preview: " + ", ".join(sorted(new)) + ("" if not detail else " (" + "; ".join(detail) + ")"))
        b, ob = box(text), box(orig)
        if (b is None) != (ob is None):
            errs.append("BOX added/removed")
        elif b:
            if placeholder(orig):                # filler slot: a full-size box, up to 5 lines
                if b[0] > MAX_W or b[1] > 16 + 13 * 5:
                    errs.append("BOX too big for a restored cut-content slot (%dx%d)" % b)
                b = ob = None
        if b and ob:
            if b[1] > max(ob[1], tallest_box(proj, path, idx, orig)):
                errs.append("BOX taller than original (%d > %d)" % (b[1], ob[1]))
            mv = re.search(r"\{MOVE (\d+) (\d+)\}", orig)
            if ob[0] >= 240 or (mv and mv.groups() == ("0", "0")):
                lim = MAX_W                      # full-width / default-position boxes
            elif not mv and ob[1] <= 29:
                lim = max(ob[0], ONE_LINE_W)     # one-line system popups (item names, notices) are centred by the code
            else:
                lim = ob[0]                      # boxes placed next to a speaker
            if os.path.basename(path).startswith("MFNT") and idx <= 2 and not VERB_FIRST:
                lim = ob[0]
            if b[0] > lim:
                errs.append("BOX wider than allowed (%d > %d)" % (b[0], lim))
    if tags(text) != tags(orig):
        errs.append("control codes differ: %s vs %s" % (tags(text), tags(orig)))
    return errs


def check_encoded(proj, patch):
    """Problems of the files the patch produces (glyph indices, load list sizes)."""
    import load_lists
    try:
        TP.apply_to_project(proj, patch)
        files, errors = proj.encode_edited()
    except C.CoreError as e:
        return ["encode: %s" % e]
    if errors:
        return errors[:20]
    out = []
    for path, data in sorted(files.items()):
        if not path.upper().endswith(".WFM"):
            continue
        w = W.decode(data)
        for i, d in enumerate(w.dialogues):
            j, ws = 0, d.words
            while j < len(ws):
                x = ws[j]
                if x in W.CTRL:
                    j += 1 + W.CTRL[x][1]
                    continue
                if 0x8000 <= x < 0xF000 and (x & 0xfff) >= len(w.glyphs):
                    out.append("%s #%d: glyph %d of %d" % (path, i, x & 0xfff, len(w.glyphs)))
                    break
                j += 1
    read_new = lambda p: files[p] if p in files else proj.src.read_any(p)
    names = proj.src.all_names()
    out += title_copies(proj, read_new, names)
    wfms = [p for p in files if p.upper().endswith(".WFM")]
    sizes = {p: len(files[p]) for p in wfms}
    pristine = {p: len(proj.src.read_any(p)) for p in wfms}
    out += load_lists.problems(read_new, names, sizes, pristine)
    for p in wfms:
        if sizes[p] != pristine[p] and load_lists.AREA.fullmatch(p) and \
                not load_lists._matches(read_new, names, {p: sizes[p]}):
            out.append("%s changed size (%d -> %d) but no load list entry follows it" % (p, pristine[p], sizes[p]))
    return out


def title_copies(proj, read_new, names):
    """Every copy of an edited event title's layout list (I?NFO blocks and the per-area copies of X?NN, title_layout.copies) must
    hold the letters as the text lays them out: a copy left with the original spacing shows the new letters at the old places
    (AREA01/X501.BIN: "Objetos p / erdidos", "¿Quép / asa?¡")."""
    import title_layout as TL
    out, seen = [], set()
    for path, e in sorted(proj.edits.items()):
        lay = proj.layout(path) if TL.is_title_file(path) else None
        if lay is None:
            continue
        lang = C.lang_of(path)
        ref = dict(lay.recs)        # the reference Project._title_patches gives TL.patch_files: the same copies are matched
        orig = TL.copies(proj.src.read_any, names, proj.wfm(path), lang, ref)
        for idx, text in sorted(e.items()):
            if idx not in lay.recs:
                continue
            want = proj.console_lines(lay, idx, text)
            for name, where in sorted(orig.items()):
                if idx not in where or (name, idx, text) in seen:
                    continue
                seen.add((name, idx, text))
                got = TL.parse_list(read_new(name), where[idx][0])
                n = min(TL.text_to_lines(text)[1], len(where[idx][1])) if proj.free_titles else TL.text_to_lines(text)[1]
                if got is None or len(got) != len(where[idx][1]):
                    out.append("%s #%d: the copy in %s has %s records, the list %d" % (path, idx, name, len(got or ()), len(where[idx][1])))
                elif len(where[idx][1]) < n:
                    out.append("%s #%d: %d letters, the copy in %s holds %d" % (path, idx, n, name, len(where[idx][1])))
                elif TL.records_to_lines(TL.visible(got)) != want:
                    out.append("%s #%d: the copy in %s is laid out %s, the text %s" % (path, idx, name,
                               TL.records_to_lines(TL.visible(got)), want))
    return out


PAUSE_GLYPH_W, PAUSE_MARGIN, PAUSE_SCREEN_W = 8, 12, 320
PAUSE_SALIR = (bytes([0x1e, 0x0b, 0x0d, 0x14, 0x11, 0x19, 0x00, 0x13, 0x1c, 0x0f, 0x10, 0x17, 0x1f]),
               bytes([0x1e, 0x0b, 0x0d, 0x14, 0x11, 0x19, 0x00, 0x0e, 0x0f, 0x14, 0x00, 0x13, 0x1c, 0x0f, 0x10, 0x17, 0x1f]))


def pause_boxes(proj, exe="EXE/MAIN5.EXE"):
    """The pause menu's Si/No questions (drawPauseMenu entry lists: glyph bytes, 0xFF-ended, '¿' 0x1E .. '?' 0x1F)
    in the Spanish executable, as the port draws them, and the frame width the port gives each: problems."""
    try:
        b = proj.src.read_any(exe)
    except Exception:
        return []
    out = []
    for m in re.finditer(rb"\x1e[\x00-\x1d]{1,40}\x1f\xff", b):
        q = m.group()[:-1]
        if q == PAUSE_SALIR[0]:
            q = PAUSE_SALIR[1]
        w = len(q.rstrip(b"\x00")) * PAUSE_GLYPH_W + 2 * PAUSE_MARGIN
        if w > PAUSE_SCREEN_W - 16:
            out.append("%s @%X: pause question of %d glyphs needs a %d-px box (screen %d)" % (exe, m.start(), len(q), w, PAUSE_SCREEN_W))
    return out


MEMCARD_LOCATION_PX = 229   # the save/load list row: ink from x 64 up to the frame's inner edge (x 293)
MEMCARD_LOCATION_FIT = 310  # the widest name the port brings into that row (port_mc_fit) with its letters still apart
# Opaque width (ink + shadow) of the MEMCARD_FONT glyphs, as the port measures them from VRAM (runtime/mcprop.c,
# proportional spacing, on by default): a glyph advances its width + 1, the space 4. Other letters count as 8.
MEMCARD_GLYPH_W = {" ": 0, "I": 2, "i": 2, "'": 3, ",": 3, ".": 3, "1": 3, "l": 3, "r": 6, "ó": 6}
MEMCARD_GLYPH_W.update({c: 7 for c in "0abcdeghmnopqstuxyáñ"})


def memcard_width(s):
    """ink extent in px of a place name under the port's proportional spacing (GAP 1, SPACE 4)"""
    x = last = 0
    for ch in s:
        w = MEMCARD_GLYPH_W.get(ch, 8)
        if w == 0:
            x += 4
            continue
        last = x + w
        x += w + 1
    return last


def memcard_locations(patch):
    """The save/load list draws a place name on one line (memCardDrawString mode 0 skips the "\\n") from rowX+0x20; the
    port spaces it proportionally (runtime/mcprop.c), and a name wider than the row's 229 px gets its letters closer (port_mc_fit),
    which is readable up to MEMCARD_LOCATION_FIT."""
    out = []
    for path, m in sorted((patch.get("menus") or {}).items()):
        for k, s in sorted(((m or {}).get("locations") or {}).items(), key=lambda kv: int(kv[0])):
            t = s.replace("\n", "")
            w = memcard_width(t)
            if w > MEMCARD_LOCATION_FIT:
                out.append("%s location %s: %d px on one line, the save list row holds %d, the port fits up to %d (%r)" % (
                    path, k, w, MEMCARD_LOCATION_PX, MEMCARD_LOCATION_FIT, t))
    return out


def main():
    """Command line entry."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("disc"); ap.add_argument("patch"); ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--strict-glyphs", action="store_true", help="do not accept glyphs borrowed from other files")
    a = ap.parse_args()
    patch = TP.load(a.patch)
    W.set_font(patch)
    global VERB_FIRST, STRICT_GLYPHS
    STRICT_GLYPHS = a.strict_glyphs
    VERB_FIRST = bool(patch.get("verbFirst"))
    bad = 0
    try:
        TP.check_disc(patch, a.disc)
    except C.CoreError as e:
        print("DISC: %s" % e)
        bad += 1
    proj = C.Project(C.Source(a.disc))
    proj.free_titles = bool(patch.get("freeTitles"))
    n = 0
    for path, d in sorted(patch["edits"].items()):
        if path not in proj.src.files:
            print("%s: not on the disc" % path)
            bad += 1
            continue
        for k, text in sorted(d.items(), key=lambda kv: int(kv[0])):
            i = int(k)
            n += 1
            if not 0 <= i < proj.count(path):
                print("%s #%s: no such dialogue" % (path, k))
                bad += 1
                continue
            errs = check_entry(proj, path, i, text)
            if errs:
                bad += 1
                print("%s #%d: %s" % (path, i, "; ".join(errs)))
            elif a.verbose:
                print("%s #%d: ok" % (path, i))
    for msg in check_encoded(proj, patch):
        print("ENCODED: %s" % msg)
        bad += 1
    for msg in pause_boxes(proj):
        print("PAUSE: %s" % msg)
        bad += 1
    for msg in memcard_locations(patch):
        print("MEMCARD: %s" % msg)
        bad += 1
    for note in NOTES:
        print("note:", note)
    if CONSOLE:
        print("console ISO: %d event title(s) longer than the console's layout (freeTitles: written whole for the native port, cut "
              "to the layout's letters in the console executable's data):" % len(CONSOLE))
        for c in CONSOLE:
            print("  warning:", c)
    print("%d entries checked, %d with problems" % (n, bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
