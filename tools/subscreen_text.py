#!/usr/bin/env python3
"""Item names of the sub-screen lists (SYSTEM/DnSPSUB.BIN, DnSPSUB2.BIN, DnSPSUB3.BIN; n = language 0..8).

The inventory / pause lists do not read the WFM item names (MFNT #n): each sub-screen overlay keeps its own table of
glyph-id strings (s16; a character is latin-1 + 140 below 0x80 and + 74 from 0xC0; -3 then -1 end one; 0 pads to the
next string). So an item renamed in the dialogues keeps its old name in the lists unless it is renamed here too.

Edits (the "menus" section of a *.tombipatch.json, key "itemNames" under each of the three files):
  "itemNames": {"OLD": "NEW"}     every copy of OLD changes; in place when NEW fits the room of OLD, otherwise the pool
                                  of pointed strings around them is repacked (identical strings shared) and its pointers
                                  rewritten

  "placeNames": {"OLD": "NEW"}    DnSPSUB / DnSPSUB3 only: the place names of the warp list ("Usar" -> place popup,
                                  SUBSCREEN_POPUP_SUB_STRINGS), in the popup font (latin-1 - 32, 0xC0.. - 0x60, "\n" = the
                                  -3 line break, -1 ends one; tools/memcard_text.py encode). Every pointed copy of OLD
                                  changes; the pool of pointed place strings around them is repacked, pointers rewritten
  In "itemNames" a "\n" writes the -3 line break too.

  "eventNames": {"OLD": "NEW"}    DnSPSUB / DnSPSUB3: only the copies of OLD that the event list points to (its pointer table:
                                  the run of pointers that starts at the one to the first event name), applied before
                                  "itemNames", so an event name can differ from a place / item name with the same text
                                  ("Montaña de Fénix": the event "La Montaña del Fénix", the place "Montaña del Fénix")

  "eventDescriptions": {"E": TEXT}  DnSPSUB only: the hint of event E shown in the balloon of the event list (dialogue E of
  "itemDescriptions": {"I": TEXT}   the overlay's embedded WFM3 bank of 200 event hints; item I: the bank of 205 item texts
                                  of "Ver", in DnSPSUB and DnSPSUB3). TEXT as in the WFM edits ({BOX w h}{MOVE 0 0}...
                                  {WAIT}{CLEAR}); letters the bank lacks are borrowed from the disc's 16 px fonts. The bank
                                  is rewritten in its own room (it cannot grow: the list strings follow it)

  "popupFont": {"<glyph>": [u, v, w, h, flag]}   records of the small font's glyphs (0..0xA7) in the overlay's glyph
                                  table, for a language whose letters are cells of another size (apply_font);
                                  "cardChars" (as in DnSPSUB2) gives the glyph of each letter "placeNames" writes

  "statusLabels": {"Next": TEXT, "Normal": TEXT, "Frog": .., "Banana": .., "Crying": .., "Fat": ..,
                   "Dwarf Language": ..}   DnSPSUB only, the native port only: the Status page's words that are sprite
                                  frames of the areas' .GAM banks (letters of the sub-screen page, one bank per area and
                                  language, a frame cannot grow).  The words go, as list-font strings, into the padding of
                                  EXE/MAINn.EXE's header (status_block), and the port draws them in place of the frames

  "listChars": {"CHAR": glyph}    letters the list font lacks: the glyph id each is written with (the native port draws
                                  them over those glyphs' cells for a new language)

  Glyphs above latin-1 + 74: "¡" 332, "ª" 333, "¿" 337 (the list font has them; "¿Qué es esto?").

  subscreen_text.py dump FILE.BIN      prints the strings
"""
import re, struct, sys


class SubscreenError(Exception):
    """Error in the subscreen's texts."""
    pass


EXTRA = {"\u00a1": 332, "\u00aa": 333, "\u00bf": 337}      # ¡ ª ¿
EXTRA_CH = {g: c for c, g in EXTRA.items()}


USA = False    # the USA disc (Tomba!, SYSTEM/DSPSUB*.BIN): one English font, glyph = ASCII - 32 up to "?", ASCII - 33 from "A"
               # (no "@"), so 0 is the space as well as the padding; set by tools/usa_text.py while it applies a patch
USA_NEW = 0x400   # a patch's own letters there: glyph USA_NEW + k, cell k of the rows the port draws from v 56 of the page


def usa_chars(spec):
    """The USA glyphs of the letters a file's spec writes that the USA font lacks: USA_NEW + k, first the "listChars"
    letters in the order of their PAL glyph ids, then every other letter of the names (PAL's font has the accented
    Latin letters, the USA one does not) by code point.  tools/gfx_preview/usa_tbtx.py draws the cells in this order."""
    chars = [c for c, g in sorted((spec.get("listChars") or {}).items(), key=lambda cg: (cg[1], cg[0]))]
    rest = set()
    for key in ("eventNames", "itemNames", "statusLabels"):
        for text in (spec.get(key) or {}).values():
            rest.update(c for c in text if c != "\n" and not (32 <= ord(c) < 64 or 65 <= ord(c) <= 123))
    chars += sorted(rest - set(chars))
    return {c: USA_NEW + k for k, c in enumerate(chars)}


USA_SMALL, USA_TALL = 0x800, 0xC00
# The USA disc's small 8x8 font (the place names of the warp popup; the page at VRAM (128,0)): digits 90.., "A".."F"
# 100.. (the hex digits' row), every other character ASCII + 74; -3 breaks a line, -3 -1 ends the string.  A patch's
# own letters: glyph USA_SMALL + k, 8x8 cell k of the rows the port draws from (160,0) of that page, or USA_TALL + k,
# 8x16 cell k there, for a language with "popupFont" (Armenian: one tall capital per letter).


def usa_small_chars(spec):
    """{letter: USA glyph} of the small font's own letters: "cardChars" in the order of their PAL glyphs (letters that
    share one share a cell), then the other letters of "placeNames" the USA font lacks, by code point."""
    base = USA_TALL if spec.get("popupFont") or spec.get("font") else USA_SMALL
    card = spec.get("cardChars") or {}
    cells = sorted(set(card.values()))
    chars = {c: base + cells.index(g) for c, g in card.items()}
    rest = set()
    for text in list((spec.get("placeNames") or {}).values()) + list((spec.get("messages") or {}).values()) + list((spec.get("locations") or {}).values()):
        text = re.sub(r"\{(?:0x[0-9A-Fa-f]+|\d+)\}", "", text)
        rest.update(c for c in text if c != "\n" and c not in chars and not 32 <= ord(c) <= 122)
    for k, c in enumerate(sorted(rest)):
        chars[c] = base + len(cells) + k
    return chars


def usa_small_encode(text, chars):
    """Turns a text into the American small font's glyphs."""
    out = []
    for c in text:
        o = ord(c)
        if c == "\n": out.append(-3)
        elif c in chars: out.append(chars[c])
        elif "0" <= c <= "9": out.append(90 + o - 48)
        elif "A" <= c <= "F": out.append(100 + o - 65)
        elif 32 <= o <= 122: out.append(o + 74)
        else: raise SubscreenError("character %r not in the USA disc's small font" % c)
    return b"".join(struct.pack("<h", g) for g in out)


def apply_places_usa(data, names, chars):
    """placeNames on the USA disc: {USA name: new name} (no trailing line break); the pools of pointed strings around
    them repacked, copies no pointer reaches rewritten where they fit."""
    global USA
    end = struct.pack("<2h", -3, -1)
    enc = {usa_small_encode(o, {}) + end: usa_small_encode(n, chars) + end for o, n in names.items()}
    d = bytearray(data)
    hits = sorted({i for i in range(0, len(d), 2) for k in enc if d[i:i + len(k)] == k and (i < 2 or d[i - 2:i] in (b"\xff\xff", b"\0\0"))})
    if not hits:
        raise SubscreenError("no place name found")
    was, USA = USA, True
    try:
        d = bytearray(_repack(d, hits, lambda o, body: enc.get(body, body)))
    finally:
        USA = was
    for old, new in enc.items():
        for i in range(0, len(d) - len(old) + 1, 2):
            if d[i:i + len(old)] == old and (i < 2 or d[i - 2:i] in (b"\xff\xff", b"\0\0")) and len(new) <= len(old):
                d[i:i + len(old)] = new + b"\xff\xff" * ((len(old) - len(new)) // 2)
    return bytes(d)


def apply_card_usa(data, spec, chars):
    """The memory card screen of the USA disc (SYSTEM/DSPSUB2.BIN): "messages" {i: TEXT} (its table has PAL's first 20)
    and "locations" {i: TEXT} (PAL's index i is the i-th distinct string of the table of 136, in address order), in the
    small font; PAL's button glyphs {0xA8..0xAB} are 197..200 here; the pools repacked, pointers rewritten."""
    import collections, re
    global USA
    d = bytearray(data)
    nw = len(d) // 4
    W = struct.unpack_from("<%dI" % nw, d)
    starts = [o for o in range(4, len(d) - 2, 4) if d[o - 2:o] in (b"\xff\xff", b"\0\0") and 90 <= struct.unpack_from("<h", d, o)[0] <= 200]
    c = collections.Counter(w - o for o in starts[::5] for w in set(W) if 0x80000000 <= w < 0x80200000)
    if not c:
        raise SubscreenError("overlay load address not found")
    base = c.most_common(1)[0][0]
    inside = lambda w: 0 <= w - base < len(d) and not (w - base) & 1
    msg = next((i for i in range(nw - 22) if all(inside(W[i + k]) for k in range(20)) and W[i + 20] == 0 and W[i + 21] == 0
                and all(W[i + k] < W[i + k + 1] for k in range(19))), None)
    was, USA = USA, True
    try:
        loc = next((i for i in range(nw - 136) if all(inside(W[i + k]) for k in range(136)) and len(set(W[i:i + 136])) > 100
                    and all(_is_str(d, w - base) for w in W[i:i + 136])), None)
    finally:
        USA = was
    if msg is None or loc is None:
        raise SubscreenError("memory card tables not found")
    end = struct.pack("<2h", -3, -1)

    def enc(text):
        """Turns a text into bytes."""
        text = text[:-1] if text.endswith("\n") else text
        out = b""
        for part in re.split(r"(\{(?:0x[0-9A-Fa-f]+|\d+)\})", text):
            if part.startswith("{") and part.endswith("}"):
                g = int(part[1:-1], 0)
                out += struct.pack("<h", g - 0xA8 + 197 if 0xA8 <= g <= 0xAB else g)
            else:
                out += usa_small_encode(part, chars)
        return out + end
    new = {}
    for k, text in (spec.get("messages") or {}).items():
        if int(k) < 20:
            new[W[msg + int(k)] - base] = enc(text)
    uniq = sorted(set(W[loc:loc + 136]))
    for k, text in (spec.get("locations") or {}).items():
        if int(k) < len(uniq):
            new[uniq[int(k)] - base] = enc(text)
    if not new:
        return bytes(d)
    # every pool of pointed strings that holds an edited one is room for all of them: the distinct strings, longest
    # first, go to the first pool with room (identical ones shared), so a text longer than its own pool fits
    was, USA = USA, True
    try:
        targets = {w - base for w in W if inside(w) and _is_str(d, w - base)}
    finally:
        USA = was
    # (_is_str stops at 64 glyphs: the format question, message 12, is longer and was left in English)
    targets = sorted(targets | {W[msg + k] - base for k in range(20)})
    bins, olds, i = [], [], 0
    while i < len(targets):
        j = i
        while j + 1 < len(targets) and targets[j + 1] - _strend(d, targets[j]) <= 4:
            j += 1
        pool = targets[i:j + 1]
        if any(o in new for o in pool):
            nxt = targets[j + 1] if j + 1 < len(targets) else len(d)
            bins.append([pool[0], _slack(d, _strend(d, pool[-1]), nxt) & ~3, pool[0]])
            olds += pool
        i = j + 1
    body = {o: new.get(o, bytes(d[o:_strend(d, o)])) for o in olds}
    where = {}
    for b in sorted(set(body.values()), key=lambda b: (-len(b), b)):
        for bn in bins:
            at = (bn[2] + 3) & ~3
            if at + len(b) <= bn[1]:
                where[b] = at
                bn[2] = at + len(b)
                break
        else:
            raise SubscreenError("the memory card texts do not fit: %d bytes of room in %d pools" % (sum(bn[1] - bn[0] for bn in bins), len(bins)))
    for start, stop, _ in bins:
        d[start:stop] = bytes(stop - start)
    for b, at in where.items():
        d[at:at + len(b)] = b
    for i, w in enumerate(W):
        if w - base in body:
            struct.pack_into("<I", d, 4 * i, base + where[body[w - base]])
    return bytes(d)


def _glyph_ok(x):
    """Tells whether a glyph number is valid."""
    return 0 <= x <= 90 or x >= USA_NEW


def _glyph_ch(x):
    """Character of a glyph."""
    if USA:
        if x >= USA_NEW:
            return next((c for c, g in CHARS.items() if g == x), "?")
        return "\n" if x == -3 else chr(x + 32) if x < 32 else chr(x + 33)
    return "\n" if x == -3 else EXTRA_CH[x] if x in EXTRA_CH else chr(x - 140) if x < 267 else chr(x - 74)   # 267: Á (not DEL)


CHARS = {}     # a patch's own letters -> glyph id ("listChars" of the file's spec: a language the disc lacks draws them
               # over cells of the list font's page, tools/gfx_preview/lang_tbtx.py; set by text_core while it applies)


STATUS_FRAMES = {"Next": 31, "Normal": 36, "Frog": 27, "Banana": 28, "Crying": 33, "Fat": 35, "Dwarf Language": 30}
STATUS_OFF, STATUS_MAGIC, STATUS_ROOM = 0x400, b"TSLB", 0x400       # in the PS-X EXE header's padding (0x7C..0x7FF)


def status_block(labels):
    """The "statusLabels" block: magic, then {frame, glyphs..., -3, -1} per word, then frame -1."""
    out = STATUS_MAGIC
    for k, text in sorted(labels.items()):
        if k not in STATUS_FRAMES:
            raise SubscreenError("statusLabels: %r is not one of %s" % (k, ", ".join(sorted(STATUS_FRAMES))))
        if "\n" in text or not text:
            raise SubscreenError("statusLabels: %r must be one line" % k)
        out += struct.pack("<h", STATUS_FRAMES[k]) + encode(text) + struct.pack("<hh", -3, -1)
    out += struct.pack("<h", -1)
    if len(out) > STATUS_ROOM:
        raise SubscreenError("statusLabels: %d bytes, the room is %d" % (len(out), STATUS_ROOM))
    return out


def apply_status(exe, labels):
    """EXE/MAINn.EXE with the block in its header padding."""
    if exe[:8] != b"PS-X EXE" or any(exe[STATUS_OFF:STATUS_OFF + STATUS_ROOM]) and exe[STATUS_OFF:STATUS_OFF + 4] != STATUS_MAGIC:
        raise SubscreenError("statusLabels: no room in the EXE header")
    blk = status_block(labels)
    return exe[:STATUS_OFF] + blk + bytes(STATUS_ROOM - len(blk)) + exe[STATUS_OFF + STATUS_ROOM:]


def encode(text):
    """Turns a text into glyphs."""
    out = []
    for c in text:
        o = ord(c)
        if c == "\n":
            out.append(-3)  # in-string line break
        elif c in CHARS:
            out.append(CHARS[c])
        elif USA:
            if 32 <= o < 64:
                out.append(o - 32)
            elif 65 <= o <= 123:
                out.append(o - 33)
            else:
                raise SubscreenError("character %r not in the USA disc's list font" % c)
        elif c in EXTRA:
            out.append(EXTRA[c])
        elif 32 <= o < 0x80:
            out.append(o + 140)
        elif 0xC0 <= o <= 0xFF:
            out.append(o + 74)
        else:
            raise SubscreenError("character %r not in the sub-screen font" % c)
    return b"".join(struct.pack("<h", g) for g in out)


def _end(data, o):
    """Offset of the -3, -1 terminator of the string starting at o."""
    while o + 4 <= len(data):
        if struct.unpack_from("<2h", data, o) == (-3, -1):
            return o
        o += 2
    raise SubscreenError("unterminated string")


def _wfm_spans(d):
    """[start, end) of the WFM3 dialogue banks embedded in the overlay (DnSPSUB / DnSPSUB3 carry the item and event
    descriptions of "Ver" as one). Their text is a stream of 0x80nn glyph words, so two of them side by side read as a
    word 0x80nn80nn: an address inside the overlay. Such words are never pointers and must not be rewritten."""
    spans, w = [], d.find(b"WFM3")
    while 0 <= w and w + 148 <= len(d):
        dpt, nd, ng = struct.unpack_from("<IHH", d, w + 8)
        end = w + dpt + 2 * nd
        try:
            for g in range(ng):
                gp = struct.unpack_from("<H", d, w + 144 + 2 * g)[0]
                cw, h = struct.unpack_from("<2H", d, w + gp)
                end = max(end, w + gp + 8 + (cw * 4 * h + 1) // 2)
            for i in range(nd):
                o = w + dpt + struct.unpack_from("<H", d, w + dpt + 2 * i)[0]
                while o + 2 <= len(d):
                    c = struct.unpack_from("<H", d, o)[0]
                    o += 2
                    if c in (0xFFFE, 0xFFFF):
                        break
                end = max(end, o)
        except struct.error:
            end = len(d)
        end = min(end, len(d))
        spans.append((w, end))
        w = d.find(b"WFM3", end)
    return spans


def _words(d):
    """The overlay's 32-bit words, those inside an embedded WFM3 bank read as 0 (never a pointer)."""
    words = list(struct.unpack_from("<%dI" % (len(d) // 4), d))
    for a, b in _wfm_spans(bytes(d)):
        for i in range(a // 4, min((b + 3) // 4, len(words))):
            words[i] = 0
    return words


def _base(d, anchor):
    """Load address of the overlay: the shift that turns the most pointer words into string starts."""
    import collections
    words = set(_words(d))
    offs = [o for o, _ in dump(d)]
    c = collections.Counter(w - o for o in offs[::5] for w in words if 0x80000000 <= w < 0x80200000 and (w - o) % 4 == 0)
    best = max(((sum(1 for o in offs if cand + o in words), cand) for cand, _ in c.most_common(10)), default=(0, 0))
    if best[0] < len(offs) // 2:
        raise SubscreenError("overlay load address not found (the names are not reached through pointers here)")
    return best[1]


def _is_str(d, o):
    """Tells whether there is a text at an offset."""
    if o & 1 or o + 2 > len(d):
        return False
    n = 0
    while o + 2 <= len(d) and n < 64:
        g = struct.unpack_from("<h", d, o)[0]
        if g == -1:
            return n > 1
        if not (g == -3 or ((0 <= g <= 200 or g >= USA_NEW) and (n or g) if USA else 160 <= g < 340)):
            return False
        o += 2; n += 1
    return False


def _blank(d, o):
    """The string at o has no letter (spaces, a line break)."""
    while o + 2 <= len(d) and d[o:o + 2] in (b"\0\0", b"\xfd\xff"):
        o += 2
    return d[o:o + 2] == b"\xff\xff"


def _strend(d, o):
    """End of a text."""
    while struct.unpack_from("<h", d, o)[0] != -1:
        o += 2
    return o + 2


def _slack(d, o, stop=None):
    """End of the room after offset o (just past a string): the -1 / 0 words the disc pads strings with ("-3, -1, -1, 0")."""
    while o + 2 <= len(d) and (stop is None or o < stop) and d[o:o + 2] in (b"\xff\xff", b"\0\0"):
        o += 2
    return o


def apply_names(data, names):
    """In place when every new name fits its room; otherwise the whole pool of pointed strings around the item names
    is repacked (identical strings shared, starts 4-byte aligned) and every pointer to it rewritten."""
    try:
        return _in_place(data, names)
    except SubscreenError as ex:
        if "does not fit" not in str(ex):
            raise
    d = bytearray(data)
    enc = {encode(o) + struct.pack("<2h", -3, -1): encode(n) + struct.pack("<2h", -3, -1) for o, n in names.items()}
    hits = sorted(i for k in enc for i in _finds(d, k) if _starts(d, i))
    if not hits:
        raise SubscreenError("no item name found")
    d = _repack(d, hits, lambda o, body: enc.get(body, body))
    # copies no pointer reaches (the room list's repeated slots) keep their place: rewritten where they fit
    return _in_place(bytes(d), names, lenient=True)


def _event_table(d, base):
    """Word offsets of the event list's pointer table: the run of in-file pointers that starts at the first pointer to the
    first event name (the string right after the "Habilidad" heading, dump index 3)."""
    strs = dump(d)
    first = next((o for i, (o, t) in enumerate(strs) if i and strs[i - 1][1] == "Habilidad"), None)
    if first is None and len(strs) > 3:     # the other languages: the same place (after Experience / Status / Ability)
        first = strs[3][0]
    if first is None:
        raise SubscreenError("event list not found")
    nw = len(d) // 4
    words = _words(d)
    try:
        i = words.index(base + first)
    except ValueError:
        raise SubscreenError("event list pointer table not found")
    j = i
    while j < nw and 0 <= words[j] - base < len(d):
        j += 1
    return range(i, j)


def apply_event_names(data, names):
    """eventNames: the copies of OLD that only the event list points to get NEW (pool repacked as in apply_names)."""
    d = bytearray(data)
    base = _base(bytes(d), 0)
    nw = len(d) // 4
    words = _words(d)
    table = _event_table(bytes(d), base)
    tset = set(table)
    enc = {encode(o) + struct.pack("<2h", -3, -1): encode(n) + struct.pack("<2h", -3, -1) for o, n in names.items()}
    hits = {}
    for k, body in enc.items():
        found = False
        for i in table:
            o = words[i] - base
            if bytes(d[o:o + len(k)]) == k:
                refs = [x for x in range(nw) if words[x] == words[i]]
                if any(x not in tset for x in refs):
                    raise SubscreenError("event name %r is shared with another list; split it first" % decode_body(k))
                hits[o] = body
                found = True
        if not found:
            raise SubscreenError("event name %r not found in the event list" % decode_body(k))
    return _repack(d, sorted(hits), lambda o, body: hits.get(o, body))


def decode_body(b):
    """Turns bytes into text."""
    g = struct.unpack_from("<%dh" % (len(b) // 2), b)
    return "".join(_glyph_ch(x) for x in g if x != -1)


def _share_room(pools, olds, news, over):
    """The strings of a pool that ran over (`over`: bytes needed, room) go to the room the other pools have left.  When all
    of them together are still too small, the new strings that gain a word by it lose the line break before their end (it
    moves the pen after the last letter: nothing is drawn there), from the last one back and no more of them than needed."""
    def place(short):
        """Finds room for the texts that do not fit in their place."""
        free, outs, moved, where, late = [], [], {}, {}, []
        for start, stop, pool in pools:
            out = bytearray()
            for o in pool:
                b = short.get(o, news[o])
                if b in where:
                    moved[o] = where[b]
                    continue
                if len(out) + len(b) > stop - start:
                    late.append((o, b))
                    continue
                moved[o] = where[b] = start + len(out)
                out += b + b"\0" * (-len(b) % 4)
            outs.append(out)
        for o, b in sorted(late, key=lambda x: -len(x[1])):
            if b not in where:
                for (start, stop, _), out in zip(pools, outs):
                    if len(out) + len(b) <= stop - start:
                        where[b] = start + len(out)
                        out += b + b"\0" * (-len(b) % 4)
                        break
                else:
                    return None
            moved[o] = where[b]
        return moved, outs
    short, got = {}, place({})
    for o in sorted(news, reverse=True):
        if got:
            break
        b = news[o]
        if b != olds[o] and len(b) % 4 == 2 and b.endswith(struct.pack("<2h", -3, -1)):
            short[o] = b[:-4] + b[-2:]
            got = place(short)
    if not got:
        raise SubscreenError("the item names need %d bytes, the pool has %d" % over)
    return got


def _repack(d, hits, new_body, base=None):
    """Repacks the pools of pointed strings around the offsets `hits` (new_body(offset, old body) -> body) and rewrites the
    pointers. A pool's room runs to the padding after its last string (the -1 / 0 words)."""
    base = _base(bytes(d), hits[0]) if base is None else base
    nw = len(d) // 4
    words = _words(d)
    targets = sorted({w - base for w in words if 0 <= w - base < len(d) and _is_str(d, w - base)})
    runs = set()
    for h in hits:
        if h not in targets:
            continue
        lo = hi = targets.index(h)
        # the pool: the run of pointed strings around it, each starting at most 4 bytes after the previous one ends
        while lo > 0 and targets[lo] - _strend(d, targets[lo - 1]) <= 4:
            lo -= 1
        while hi + 1 < len(targets) and targets[hi + 1] - _strend(d, targets[hi]) <= 4:
            hi += 1
        runs.add((lo, hi))
    pools = []                              # (start, end, the strings' offsets)
    for lo, hi in sorted(runs):
        nxt = targets[hi + 1] if hi + 1 < len(targets) else len(d)
        pools.append((targets[lo], _slack(d, _strend(d, targets[hi]), nxt) & ~3, targets[lo:hi + 1]))
    olds = {o: bytes(d[o:_strend(d, o)]) for _, _, pool in pools for o in pool}
    news = {o: new_body(o, b) for o, b in olds.items()}
    moved, outs, over = {}, [], None
    for start, stop, pool in pools:
        out, where = bytearray(), {}
        for o in pool:
            body = news[o]
            if body not in where:
                where[body] = start + len(out)
                out += body + b"\0" * (-len(body) % 4)
            moved[o] = where[body]
        if len(out) > stop - start:
            over = over or (len(out), stop - start)
        outs.append(out)
    if over:
        moved, outs = _share_room(pools, olds, news, over)
    # USA's name of an event not started yet is a string of spaces, which reads as padding: its pointer goes to the -1
    # of a new string, at a multiple of 4 as the port relocates (nothing is drawn, as before)
    for (start, stop, _), out in zip(pools, outs):
        for o in {w - base for w in words if start <= w - base < stop} - set(moved):
            if _blank(d, o):
                end = next((i for i in range(-start % 4, len(out), 4) if out[i:i + 2] == b"\xff\xff"), None)
                if end is None:
                    raise SubscreenError("no place for the empty name")
                moved[o] = start + end
    for (start, stop, _), out in zip(pools, outs):
        d[start:stop] = out + b"\0" * (stop - start - len(out))
    for i, w in enumerate(words):
        if w - base in moved:
            struct.pack_into("<I", d, 4 * i, base + moved[w - base])
    return bytes(d)


def _place_at(d, o):
    """Glyphs of the popup-font string at o (up to and with the -1), or None."""
    g = []
    while o + 2 * len(g) + 2 <= len(d) and len(g) < 80:
        c = struct.unpack_from("<H", d, o + 2 * len(g))[0]
        g.append(c)
        if c == 0xFFFF:
            return g if len(g) > 2 else None
        if not (c < 0xA8 or c == 0xFFFD):
            return None
    return None


def apply_font(data, records):
    """{"<glyph>": [u, v, w, h, flag]}: records of the overlay's glyph table (SUBSCREEN_FONT; the small font is glyphs
    0..0xA7, as in the memory card screen), for a language whose letters are cells of another size"""
    import memcard_text as MC
    d = bytearray(data)
    f = d.find(MC.FONT_SIG)
    if f < 0 or d.find(MC.FONT_SIG, f + 1) >= 0:
        raise SubscreenError("glyph table not found")
    for k, r in records.items():
        i = int(k, 0)
        if len(r) != 5 or not 0 <= i < 0xA8:
            raise SubscreenError("font record %s: [u, v, w, h, flag] of a glyph 0..0xA7" % k)
        d[f - 40 + 5 * i:f - 40 + 5 * i + 5] = bytes(r)
    return bytes(d)


def apply_places(data, names):
    """Changes the names of the places."""
    import memcard_text as MC
    d = bytearray(data)
    enc = {}
    for o, n in names.items():
        try:
            enc[tuple(MC.encode(o))] = tuple(MC.encode(n))
        except MC.MemcardError as ex:
            raise SubscreenError(str(ex))
    base = _base(bytes(d), 0)
    nw = len(d) // 4
    words = _words(d)
    strs = {}
    for w in set(words):
        o = w - base
        if 0 <= o < len(d) and not o & 1:
            g = _place_at(d, o)
            if g:
                strs[o] = tuple(g)
    hits = [o for o, g in strs.items() if g in enc]
    missing = set(enc) - {strs[o] for o in hits}
    if missing:
        raise SubscreenError("place name %r not found" % MC.decode(list(sorted(missing)[0])))
    targets = sorted(strs)
    runs = set()
    for h in hits:
        lo = hi = targets.index(h)
        while lo > 0 and targets[lo - 1] + 2 * len(strs[targets[lo - 1]]) <= targets[lo] <= targets[lo - 1] + 2 * len(strs[targets[lo - 1]]) + 6:
            lo -= 1
        while hi + 1 < len(targets) and targets[hi] + 2 * len(strs[targets[hi]]) <= targets[hi + 1] <= targets[hi] + 2 * len(strs[targets[hi]]) + 6:
            hi += 1
        runs.add((lo, hi))
    def per_run(d):                      # each run repacked in its own room: None when a run is too small
        moved = {}
        for lo, hi in sorted(runs):
            pool = targets[lo:hi + 1]
            start = pool[0]
            stop = pool[-1] + 2 * len(strs[pool[-1]])
            while stop + 2 <= len(d) and d[stop:stop + 2] == b"\xff\xff":
                stop += 2
            out, where = bytearray(), {}
            for o in pool:
                g = enc.get(strs[o], strs[o])
                if g not in where:
                    while (start + len(out)) & 3:
                        out += b"\xff\xff"
                    where[g] = start + len(out)
                    out += struct.pack("<%dH" % len(g), *g)
                moved[o] = where[g]
            if len(out) > stop - start:
                return None
            d[start:stop] = out + b"\xff" * (stop - start - len(out))
        return moved
    d0 = bytearray(d)
    moved = per_run(d)
    if moved is None:
        d = d0
        # every run of place strings touched is room for all of them: the unique strings, longest first, go to the first
        # run with room (identical ones shared), so a name longer than its own slot fits where another run has space
        bins, olds = [], []
        for lo, hi in sorted(runs):
            pool = targets[lo:hi + 1]
            start = pool[0]
            stop = pool[-1] + 2 * len(strs[pool[-1]])
            while stop + 2 <= len(d) and d[stop:stop + 2] == b"\xff\xff":
                stop += 2
            bins.append([start, stop, start])
            olds += pool
        where = {}
        for g in sorted({enc.get(strs[o], strs[o]) for o in olds}, key=lambda g: (-len(g), g)):
            for bn in bins:
                at = (bn[2] + 3) & ~3
                if at + 2 * len(g) <= bn[1]:
                    where[g] = at
                    bn[2] = at + 2 * len(g)
                    break
            else:
                raise SubscreenError("the place names do not fit: %d bytes of room in %d runs" % (sum(bn[1] - bn[0] for bn in bins), len(bins)))
        for start, stop, _ in bins:
            d[start:stop] = b"\xff" * (stop - start)
        for g, at in where.items():
            struct.pack_into("<%dH" % len(g), d, at, *g)
        moved = {o: where[enc.get(strs[o], strs[o])] for o in olds}
    for i, w in enumerate(words):
        if w - base in moved:
            struct.pack_into("<I", d, 4 * i, base + moved[w - base])
    return bytes(d)


def _prune_glyphs(w):
    """The bank without the glyphs no dialogue draws (text words 0x8000 + n, corner icons 0xC000 | n): glyph table
    rebuilt from the kept glyphs, words renumbered."""
    import wfm_py as W
    def walk(words, fn):
        """Goes through a text's words, calling a function for each glyph."""
        out, i = [], 0
        while i < len(words):
            v = words[i]
            if v in W.CTRL:
                na = W.CTRL[v][1]
                out += words[i:i + 1 + na]
                i += 1 + na
                continue
            out.append(fn(v))
            i += 1
        return out
    ng, used = len(w.glyphs), set()
    def mark(v):
        """Notes that a glyph is used."""
        if W.GLYPH_BASE <= v < W.GLYPH_BASE + ng:
            used.add(v - W.GLYPH_BASE)
        elif 0xC000 <= v < 0xF000 and (v & 0xFFF) < ng:
            used.add(v & 0xFFF)
        return v
    for d in w.dialogues:
        walk(d.words, mark)
    keep = [i for i in range(ng) if i in used]
    if len(keep) == ng:
        return w
    new = {o: n for n, o in enumerate(keep)}
    def remap(v):
        """New number of a glyph."""
        if W.GLYPH_BASE <= v < W.GLYPH_BASE + ng:
            return W.GLYPH_BASE + new[v - W.GLYPH_BASE]
        if 0xC000 <= v < 0xF000 and (v & 0xFFF) < ng:
            return (v & 0xF000) | new[v & 0xFFF]
        return v
    for d in w.dialogues:
        d.words = walk(d.words, remap)
    w.glyphs = [w.glyphs[i] for i in keep]
    base = 144 + 2 * len(w.glyphs)
    w.glyph_ptrs, blob = [], b""
    for g in w.glyphs:
        w.glyph_ptrs.append(base + len(blob))
        blob += g.raw()
    w.glyph_blob = blob
    return w


def apply_descriptions(data, edits, n_dialogues, pool=None):
    """eventDescriptions (n_dialogues 200) / itemDescriptions (205): dialogues of the embedded WFM3 bank re-encoded; the
    bank is written back in its own room, zero padded."""
    import wfm_py as W
    d = bytearray(data)
    for a, b in _wfm_spans(bytes(d)):
        try:
            w = W.decode(bytes(d[a:b]))
        except Exception:      # noqa: BLE001
            continue
        if len(w.dialogues) != n_dialogues:
            continue
        for k, text in sorted(edits.items(), key=lambda kv: int(kv[0])):
            i = int(k)
            if not 0 <= i < n_dialogues:
                raise SubscreenError("description %d: the bank has %d" % (i, n_dialogues))
            dl = w.dialogues[i]
            try:
                dl.words = W.text_to_words(w, text, dl.font, pool)
            except W.WfmError as ex:
                raise SubscreenError("description %d: %s" % (i, ex))
        new = W.encode(w)
        if len(new) > b - a:
            new = W.encode(_prune_glyphs(w))       # glyphs no text uses any more (the edited texts dropped them)
        if len(new) > b - a:
            new = W.encode(w, share=True)             # texts the bank repeats, stored once
        if len(new) > b - a:
            raise SubscreenError("the description bank needs %d bytes, its room is %d" % (len(new), b - a))
        d[a:b] = new + b"\0" * (b - a - len(new))
        return bytes(d)
    raise SubscreenError("no description bank of %d texts in this file" % n_dialogues)


def _finds(d, pat):
    """The even offsets of pat in d."""
    i = d.find(pat)
    while i >= 0:
        if not i & 1:
            yield i
        i = d.find(pat, i + 1)


def _starts(d, i):
    """A string starts at i: the word before it ends or pads another one ("Haunted Mansion" is not the end of "The
    Haunted Mansion")."""
    i -= 2
    while USA and i >= 0 and d[i:i + 2] == b"\0\0":          # a space there as well as the padding
        i -= 2
    if i < 0:
        return True
    g = struct.unpack_from("<h", d, i)[0]
    return not (_glyph_ok(g) if USA else 172 <= g <= 329 or g in EXTRA_CH)


def _in_place(data, names, lenient=False):
    """Every copy of each OLD rewritten where it is. lenient: copies that are gone (repacked) or too small are skipped."""
    d = bytearray(data)
    for old, new in names.items():
        pat = encode(old) + struct.pack("<2h", -3, -1)
        hits = [i for i in _finds(d, pat) if _starts(d, i)]
        if not hits and not lenient:
            raise SubscreenError("item name %r not found" % old)
        for i in hits:
            room = len(encode(old))
            j = _slack(d, i + room + 4)                       # the -1 / 0 padding after the terminator is room too
            room += j - (i + room + 4)
            body = encode(new)
            if len(body) > room:
                if lenient:
                    continue
                raise SubscreenError("%r does not fit in the room of %r" % (new, old))
            d[i:i + room + 4] = body + struct.pack("<2h", -3, -1) + b"\0" * (room - len(body))
    return bytes(d)


def dump(data):
    """[(offset, text)] of the list-font strings (3+ glyphs then -3, -1).  Linear: the next terminator and the next
    non-glyph word of every position are precomputed (the scan used to restart at each word)."""
    import array, bisect
    n = len(data) // 2
    h = array.array("h", bytes(data[:2 * n]))
    if sys.byteorder != "little":
        h.byteswap()
    ok = [_glyph_ok(x) for x in h] if USA else [172 <= x <= 329 or x in EXTRA_CH for x in h]
    nxt_bad = [n] * (n + 1)
    for i in range(n - 1, -1, -1):
        nxt_bad[i] = nxt_bad[i + 1] if ok[i] else i
    ends = [i for i in range(n - 1) if h[i] == -3 and h[i + 1] == -1]
    s, i = [], 0
    while i < n:
        if ok[i] and not (USA and h[i] == 0):          # (USA: a string never starts with a space; 0 is padding too)
            k = bisect.bisect_left(ends, i)
            if k == len(ends):
                break
            e = ends[k]
            if e - i >= 3 and nxt_bad[i] >= e:
                s.append((2 * i, "".join(_glyph_ch(x) for x in h[i:e])))
                i = e + 2
                continue
        i += 1
    return s

if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "dump":
        for o, t in dump(open(sys.argv[2], "rb").read()):
            print("@%X %s" % (o, t))
    else:
        print(__doc__)
