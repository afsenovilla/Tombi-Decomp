#!/usr/bin/env python3
"""Layout of the event titles (CFNT999*.WFM, 24 px font): where each letter is drawn, found in the code overlays.

The WFM only holds the letters of a title (e.g. "Pulseradelabuelo"). The gaps between words and the line breaks are NOT in it:
they are in the overlays (AREAxx/X?NN.BIN, AREAxx/I?NFO*.BIN, SYSTEM/...; `?` = language variant 0..8, MAINn), one list of
4-byte records per title, one record per letter, in the order of the letters:

    u8 0 (unused), s8 col, s8 row, u8 flags

The engine (`spawnEventTitle`, FUN_8005aa74) puts letter i at x = col * 10, y = row * 14 (relative to the title origin) and
uses flags & 0xF as an index into two small tables (animation timing / colour group); bit 7 marks the first 11 letters of a
title that appear one after another (0x80 | i). A list ends with a record whose first byte is 0xFF. The lists of the
dialogues 2.. of the CFNT file are stored one after another (dialogue k = list k - 2), in every language the same way; the
event tables of the overlay point INTO them (at record 10 of each title: the first 10 letters are drawn from the records before
the pointer), so a list may be rewritten in place but not moved or made longer. Dialogues 0 and 1 (the "locked" titles) have none.

Geometry measured on all nine languages: letters are 2 columns (20 px) apart, a space adds 1 column (10 px), a line break goes
2 rows (28 px) down... lines are centred on column 0.
"""
import os, struct, sys

MIN_CHAIN = 8        # consecutive lists that must agree with the dialogue lengths to accept a block
FIRST = 2            # first dialogue that has a list


def parse_list(data, o):
    """Records of the list at byte offset o, or None if it does not look like one (no 0xFF terminator within 64 records)."""
    recs = []
    n = len(data)
    while o + 4 <= n:
        if data[o] == 0xFF:
            return recs
        if data[o] != 0 or len(recs) > 64:
            return None
        recs.append(struct.unpack_from("<bbbB", data, o)[1:])
        o += 4
    return None


def find_blocks(data, counts):
    """Offsets where the lists of the dialogues FIRST.. (lengths `counts`, from FIRST on) are stored one after another.
    Returns [(offset, number of lists that agree)] (usually one per overlay)."""
    found, o, n = [], 0, len(data)
    c0 = counts[0]
    while o + 4 * (c0 + 1) <= n:
        if data[o] == 0 and data[o + 4 * c0] == 0xFF:
            p, k = o, 0
            while k < len(counts):
                r = parse_list(data, p)
                if r is None or len(r) != counts[k]:
                    break
                p += 4 * (len(r) + 1)
                k += 1
            if k >= MIN_CHAIN:
                found.append((o, k))
                o = p
                continue
        o += 4
    return found


def read_lists(data, off, counts):
    """[(offset, [(col, row, flags)])] for the dialogues FIRST.. that agree with `counts`."""
    out, p = [], off
    for c in counts:
        r = parse_list(data, p)
        if r is None or len(r) != c:
            break
        out.append((p, r))
        p += 4 * (c + 1)
    return out


def counts_of(wfm):
    """Number of words of each title."""
    return [len(d.words) for d in wfm.dialogues[FIRST:]]


def all_lists(data, off):
    """Every list stored from `off` on, one after another, while they parse (the block is followed by other data)."""
    out, p = [], off
    while True:
        r = parse_list(data, p)
        if r is None or not r:
            break
        out.append((p, r))
        p += 4 * (len(r) + 1)
    return out


def align(counts, lists):
    """Order-preserving match of lists to dialogues by length (counts[i] for dialogue FIRST + i): {dialogue index: list index}.
    Longest common subsequence, so a title without a list is skipped instead of shifting all that follow."""
    n, m = len(counts), len(lists)
    best = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1],
                             best[i + 1][j + 1] + 1 if counts[i] == len(lists[j][1]) else 0)
    out, i, j = {}, 0, 0
    while i < n and j < m:
        if counts[i] == len(lists[j][1]) and best[i][j] == best[i + 1][j + 1] + 1:
            out[FIRST + i] = j
            i += 1
            j += 1
        elif best[i + 1][j] >= best[i][j + 1]:
            i += 1
        else:
            j += 1
    return out


# ---- geometry: text <-> records --------------------------------------------------------------------------------------

HIDDEN_ROW = 40     # surplus records of a title shorter than its list: row 40 = 560 px below the origin, far outside the 256 px screen

STEP, SPACE, ROW = 2, 1, 2     # columns per letter, extra columns per space, rows per line (rows are 14 px, columns 10 px)


def records_to_lines(recs):
    """[[letter counts and gaps]] of a list: per line a list of 0 (letter) / 1.. (spaces before the letter), plus None when the
    spacing is not a multiple of the standard step (the caller then keeps the original records)."""
    lines, cur, prev = [], [], None
    for col, row, _ in recs:
        if prev is not None and row != prev[1]:
            lines.append(cur)
            cur, prev = [], None
        if prev is None:
            cur.append(0)
        else:
            d = col - prev[0] - STEP
            if d < 0 or d % SPACE:
                return None
            cur.append(d // SPACE)
        prev = (col, row)
    lines.append(cur)
    return lines


def visible(recs):
    """The records of a list that are drawn on screen (the surplus ones of a shorter title sit at HIDDEN_ROW)."""
    return [r for r in recs if r[1] < HIDDEN_ROW]


def pad_records(recs, old):
    """recs (the letters) followed by hidden records up to the length of the original list `old`, whose flags they keep: spawnEventTitle
    makes one tile per record of the list and reads one glyph per record from the text, so the list size cannot change; the surplus
    tiles are put far below the screen (and the text is padded with a copy of a glyph, see Project.encode_edited)."""
    return list(recs) + [(0, HIDDEN_ROW, old[k][2]) for k in range(len(recs), len(old))]


def lines_to_records(lines, flags=None):
    """Records for lines given as in records_to_lines (gap before each letter; the first one is ignored). Flags come from `flags`
    (one per letter, e.g. the originals) or are 0."""
    recs, k, n = [], 0, len(lines)
    for li, gaps in enumerate(lines):
        row = -ROW * (n - 1 - li)
        width = STEP * len(gaps) + SPACE * sum(gaps[1:])
        col = -(width // 2)
        for j, g in enumerate(gaps):
            if j:
                col += SPACE * g
            recs.append((col, row, flags[k] if flags else 0))
            col += STEP
            k += 1
    return recs


# ---- text <-> lines ---------------------------------------------------------------------------------------------------

import re

LANG_N = "BFGIHSPWD"       # language letter of the CFNT/MFNT files -> digit n of MAINn / X?NN / I?NFO (EXE/MAINn.EXE, tools/cdfiles.py)
_ATOM = re.compile(r"\{[A-Za-z0-9]+(?::\d+| +-?\d+)*\}| |[^\r\n]")


def is_title_file(path):
    """Tells whether a file holds the events' titles."""
    return os.path.basename(path).upper().startswith("CFNT999")


def text_to_lines(text):
    """(lines, letters) of a title text: a letter is any character or {G:n}/{XXXX} tag; ' ' is a gap of one column and {NL} a line
    break (real line feeds are cosmetic). lines = [[gap before each letter]] as records_to_lines gives them; leading, trailing and
    empty lines are dropped."""
    lines, cur, gap, n = [], [], 0, 0
    for m in _ATOM.finditer(text):
        a = m.group(0)
        if a == " ":
            gap += 1
        elif a.upper() == "{NL}":
            if cur:
                lines.append(cur)
            cur, gap = [], 0
        else:
            cur.append(gap if cur else 0)
            gap = 0
            n += 1
    if cur:
        lines.append(cur)
    return lines, n


def lines_to_text(tokens, lines):
    """Text of a title: the letter tokens (one per glyph) laid out as `lines` says."""
    out, k = [], 0
    for li, gaps in enumerate(lines):
        if li:
            out.append("{NL}\n")
        for j, g in enumerate(gaps):
            out.append(" " * g if j else "")
            out.append(tokens[k])
            k += 1
    return "".join(out)


# ---- the layout of one language in a disc -----------------------------------------------------------------------------

class Layout:
    """Lists of one language: .recs[dialogue] = [(col, row, flags)], .where = (file, offset) they were read from."""

    def __init__(self, counts, data, off, name):
        self.counts, self.name, self.off = counts, name, off
        self.lists = all_lists(data, off)
        self.at = align(counts, self.lists)            # dialogue -> index in self.lists
        self.recs = {k: self.lists[j][1] for k, j in self.at.items()}

    def lines(self, k):
        """Lines in which a title is shown."""
        r = self.recs.get(k)
        r = visible(r) if r else r
        return records_to_lines(r) if r else None


def overlay_names(names, n):
    """Overlay files of language n among the file names of a disc (AREAxx/X?NN.BIN, I?NFO*.BIN, SYSTEM/...)."""
    rx = re.compile(r"(AREA\d\d|SYSTEM)/[XI]%d[A-Z0-9]*\.BIN$" % n, re.I)
    return sorted(x for x in names if rx.search(x))


def load_layout(read, names, path, wfm):
    """Layout for the CFNT file `path` (AREA19/CFNT999S.WFM) or None. read(name) -> bytes; names = every file name of the disc."""
    lang = os.path.splitext(os.path.basename(path))[0][-1:].upper()
    if lang not in LANG_N or len(wfm.dialogues) <= FIRST:
        return None
    n = LANG_N.index(lang)
    counts = counts_of(wfm)
    area = path.split("/")[0]
    cands = overlay_names(names, n)
    pref = [c for c in cands if c.upper().startswith(area.upper() + "/I")] + \
           [c for c in cands if c.upper().startswith("SYSTEM/I")] + cands
    for name in pref:
        try:
            data = read(name)
        except (OSError, KeyError):
            continue
        for off, k in find_blocks(data, counts):
            lay = Layout(counts, data, off, name)
            if len(lay.recs) >= MIN_CHAIN:
                return lay
    return None


def copies(read, names, wfm, lang, ref=None):
    """{overlay name: {dialogue: (offset, records)}}: every copy of the title lists of a language. An overlay holds the whole run
    from dialogue FIRST on (I?NFO*, most X?NN: find_blocks) and/or only the titles of its area with their own spacing
    (AREA01/X501.BIN, AREA00/X500.BIN: subset_lists, needs `ref`, the records known from the I?NFO blocks)."""
    n = LANG_N.index(lang)
    counts = counts_of(wfm)
    out = {}
    for name in overlay_names(names, n):
        try:
            data = read(name)
        except (OSError, KeyError):
            continue
        where = {}
        if ref:
            where.update(subset_lists(data, counts, ref))
        for off, _ in find_blocks(data, counts)[:1]:
            lay = Layout(counts, data, off, name)
            where.update({k: lay.lists[j] for k, j in lay.at.items()})
        # one list per place: the subset match pairs lists by length, so two titles of the same length could both claim one list
        # (AREA00/X500.BIN: #86 and #107, 13 letters each); keep the claim whose records equal the reference, else the lower dialogue
        byoff = {}
        for k in sorted(where):
            o = where[k][0]
            if o in byoff:
                j = byoff[o]
                if ref and ref.get(k) == where[k][1] and ref.get(j) != where[j][1]:
                    del where[j]
                    byoff[o] = k
                else:
                    del where[k]
            else:
                byoff[o] = k
        if where:
            out[name] = where
    return out


def patch_files(read, names, wfm, lang, new, ref=None):
    """Writes the new records ({dialogue: [(col, row, flags)]}, same lengths as the original lists) into every copy of the lists
    of the language (copies()), each copy keeping its own flags. Returns {file name: bytes} of the changed files."""
    out = {}
    for name, where in copies(read, names, wfm, lang, ref).items():
        data = read(name)
        buf = bytearray(data)
        for k, recs in new.items():
            if k not in where or len(where[k][1]) != len(recs):
                continue
            o = where[k][0]
            for (c, r, _), (_, _, f) in zip(recs, where[k][1]):     # this copy's own flags (animation order / colour group)
                buf[o:o + 4] = struct.pack("<Bbbb", 0, c, r, 0)[:3] + bytes([f & 0xFF])
                o += 4
        if bytes(buf) != data:
            out[name] = bytes(buf)
    return out


def _run_start(data, o):
    """Offset of the first list of the run of lists that holds the list at o: walks back over the lists that end right before
    (every start inside the previous list parses up to the same terminator, so its real start is the farthest one)."""
    while o >= 8 and data[o - 4] == 0xFF:
        m = 64
        while m and not (o - 4 * (m + 1) >= 0 and (lambda r: r is not None and len(r) == m)(parse_list(data, o - 4 * (m + 1)))):
            m -= 1
        if not m:
            break
        o -= 4 * (m + 1)
    return o


def subset_lists(data, counts, ref, min_anchor=2):
    """{dialogue: (offset, records)} of an overlay that holds only SOME of the lists, with their own spacing (AREA01/X501.BIN:
    45 titles of the area in dialogue order, most laid out differently from I?NFO's block; the area's code reads these, so an
    edit written only into I?NFO showed the new letters at the old places, e.g. "Objetos p / erdidos"). The run is found from
    lists equal to the reference (`ref`: {dialogue: records} known from the I?NFO block) and matched to the dialogues FIRST..
    (lengths `counts`) in order by length, an equal list weighing
    far more (weighted longest common subsequence), so equal lengths elsewhere cannot shift it. Not found: {}."""
    anchors = []
    for k, recs in ref.items():
        pat = b"".join(struct.pack("<Bbb", 0, c, r) + bytes([f & 0xFF]) for c, r, f in recs) + b"\xff"
        o = data.find(pat)
        while o >= 0:
            if o % 4 == 0 and (o < 4 or data[o - 4] == 0xFF or data[o - 4] != 0):
                anchors.append(o)
            o = data.find(pat, o + 1)
    out, done = {}, set()
    keys = list(range(FIRST, FIRST + len(counts)))
    for a0 in sorted(anchors):
        if a0 in done:
            continue
        start = _run_start(data, a0)
        run = all_lists(data, start)
        done.update(o for o, _ in run)
        if sum(1 for o, _ in run if o in anchors) < min_anchor:
            continue
        A, B = len(keys), len(run)
        def w(i, j):
            """Cost of using a record for a title."""
            r = run[j][1]
            return 0 if len(r) != counts[i] else (100 if r == ref.get(keys[i]) else 1)
        best = [[0] * (B + 1) for _ in range(A + 1)]
        for i in range(A - 1, -1, -1):
            for j in range(B - 1, -1, -1):
                x = w(i, j)
                best[i][j] = max(best[i + 1][j], best[i][j + 1], best[i + 1][j + 1] + x if x else 0)
        i = j = 0
        while i < A and j < B:
            x = w(i, j)
            if x and best[i][j] == best[i + 1][j + 1] + x:
                out[keys[i]] = run[j]
                i += 1
                j += 1
            elif best[i + 1][j] >= best[i][j + 1]:
                i += 1
            else:
                j += 1
    return out


# ---- the "completed" banner (CFNT999 dialogue 0) -----------------------------------------------------------------------------------
# The banner ("CLEAR!", ES "¡DESPEJADA!") is NOT drawn from the text of dialogue 0 (the engine never reads it). The first K letter tiles of
# the event title (records with flags 0x80 | i) fly to a row and show a glyph taken from two tables of EXE/MAINn.EXE (RAM 0x800804E0 area,
# the exact address differs per language): `u16 glyph[K]` (+ pad to 4 bytes) = glyph id (word & 0x7FFF of the CFNT999 bitmap list) of tile i,
# then `s16 x, s16 y [K]` = where tile i ends (centred row, 20 px apart). K = number of letters of the banner (6 B, 8 F, 10 G, 9 I, 9 H, 11 S,
# 9 P, 5 W, 6 D). In the original files table[i] = word i of dialogue 0, so editing the text alone changes nothing in game: the table must
# follow. Tiles beyond the new text length are sent off screen (y = 400).
BANNER_ANCHOR = bytes.fromhex("0000b40000000000")      # D_800804D8[4] = {0, 180, 0, 0}, the glyph table follows
BANNER_HIDDEN_Y = 400
HEADER = 0x800


def exe_name(lang):
    """Executable of a language."""
    return "EXE/MAIN%d.EXE" % LANG_N.index(lang)


def banner_find(exe):
    """(offset of the glyph table, K, offset of the position table) in the bytes of a MAINn.EXE, or None."""
    i = exe.find(BANNER_ANCHOR)
    if i < 0:
        return None
    t = i + 8
    for k in range(1, 16):
        s = t + ((2 * k + 3) & ~3)
        if s + 4 * k + 8 > len(exe):
            break
        if struct.unpack_from("<ii", exe, s + 4 * k) == (0, 500) and \
                all(struct.unpack_from("<h", exe, s + 4 * j + 2)[0] in (0, BANNER_HIDDEN_Y) for j in range(k)):
            return t, k, s
    return None


def banner_info(read, lang):
    """{'name', 'k', 'ids', 'xs', 'addr'} of the banner of a language (read(name) -> bytes of the disc file) or None."""
    if lang not in LANG_N:
        return None
    name = exe_name(lang)
    try:
        exe = read(name)
    except (OSError, KeyError):
        return None
    f = banner_find(exe)
    if f is None:
        return None
    t, k, s = f
    return dict(name=name, k=k, ids=list(struct.unpack_from("<%dH" % k, exe, t)),
                xs=[struct.unpack_from("<h", exe, s + 4 * j)[0] for j in range(k)],
                shown=sum(struct.unpack_from("<h", exe, s + 4 * j + 2)[0] != BANNER_HIDDEN_Y for j in range(k)), addr=0x80010000 + t - HEADER)


def banner_patch(read, lang, words, gaps):
    """{exe name: bytes} with the banner tables for the letters `words` (glyph words of dialogue 0, at most K) and `gaps` (spaces before each
    letter, 1 space = 10 px extra). Returns {} when the tables are not found or nothing changes."""
    info = banner_info(read, lang)
    if info is None or not words or len(words) > info["k"]:
        return {}
    exe = bytearray(read(info["name"]))
    t, k, s = banner_find(bytes(exe))
    xs = [0]
    for g in gaps[1:len(words)]:
        xs.append(xs[-1] + 20 + 10 * g)
    old = info["xs"]
    centre = (old[0] + old[-1]) / 2.0
    shift = int(round(centre - xs[-1] / 2.0))
    ids = [w & 0x7FFF for w in words]
    for j in range(k):
        if j < len(ids):
            gid, x, y = ids[j], xs[j] + shift, 0
        else:
            gid, x, y = ids[0], xs[-1] + shift, BANNER_HIDDEN_Y
        struct.pack_into("<H", exe, t + 2 * j, gid)
        struct.pack_into("<hh", exe, s + 4 * j, x, y)
    return {info["name"]: bytes(exe)} if bytes(exe) != read(info["name"]) else {}


def check(root):
    """Every CFNT file of a disc folder: layout found, text round trip with the layout (python3 tools/title_layout.py [FS_DIR])."""
    import text_core as C, wfm_py as W
    p = C.Project(C.Source(root))
    p.langs = set(C.LANG_NAMES)
    files = [n for n in p.src.names() if is_title_file(n)]
    ok = bad = missing = 0
    for n in files:
        lay = p.layout(n)
        if lay is None:
            missing += 1
            continue
        w = p.wfm(n)
        for i, d in enumerate(w.dialogues):
            t = p.original(n, i)
            good = p.words(n, i, t)[0] == d.words and (i not in lay.recs or p.title_problem(n, i, t) is None)
            ok += good
            bad += not good
    print("%d CFNT files, %d without layout, %d dialogues ok, %d bad" % (len(files), missing, ok, bad))
    return 0 if not bad and not missing else 1


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    sys.exit(check(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "game", "disc", "fs")))
