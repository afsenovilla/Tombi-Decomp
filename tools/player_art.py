#!/usr/bin/env python3
"""Pictures for --player-art and the character choice (port2/runtime/guise.c): the player drawn as somebody else.

  tools/player_art.py MAP.json OUT.part
  tools/player_art.py MAP.json OUT.inc --disc-frames 253-282      (needs data/)

MAP.json: {"pictures": {name: PNG path relative to the map}, "frames": {"25": name, "9-24": [name, ...]}, "default": name}.
The PNGs are 64 x 64 RGBA facing right, at most 15 colours among them all, the feet on row 56 (from above: 53), the body centred on column 32
(column 61 and row 63 are not drawn).  A range takes the names of its list in turn, stretched over the range.

The .part file holds the pixels themselves and stays out of the repository.  The .inc is what goes in: where on the disc the
character's own sprites are, and per picture which of their pixels go where (the rest, drawn by hand, as palette numbers).
guise.c rebuilds the .part from it and the player's disc."""
import json, os, struct, sys
from PIL import Image

SIDE = 358                      # the views from above have their own 127 frames, after the side view's: "358" is the first
FRAMES, W, H = SIDE + 127, 60, 64
CELL = 64 * 64
SPR_LIST, SPR_FILE, SPR_X, SPR_Y, SPR_STRIDE = 4, "AREA00/B300.GAM", 64, 0, 128       # the 100 Year Old Man's sprites
CLUT_FILE, CLUT_WORD = "AREA00/CLUT04.GAM", 64


def rgb555(c):
    return c[0] >> 3 | (c[1] >> 3) << 5 | (c[2] >> 3) << 10


def load(path, pal=None):
    """(palette, {name: 64 x 64 palette numbers}, picture of each frame)"""
    m = json.load(open(path, encoding="utf-8"))
    fixed, pal = pal is not None, list(pal or [])
    pics, index = [], {}
    for name, png in m["pictures"].items():
        im = Image.open(os.path.join(os.path.dirname(path), png)).convert("RGBA")
        if im.size != (64, 64):
            sys.exit("%s: %dx%d, not 64x64" % (png, *im.size))
        out = bytearray(CELL)
        for y in range(H):
            for x in range(2, 2 + W):
                p = im.getpixel((x, y))
                if p[3] < 128:
                    continue
                c = rgb555(p) or 0x8000          # (0 is transparent on the console)
                if c not in pal:
                    if fixed:
                        sys.exit("%s: a colour the disc's palette lacks" % png)
                    pal.append(c)
                out[y * 64 + x] = pal.index(c) + 1
        index[name] = len(pics)
        pics.append(bytes(out))
    if len(pal) > 15:
        sys.exit("%d colours, 15 at most" % len(pal))
    table = [index[m["default"]] if m.get("default") else 0xFFFF] * FRAMES
    for key, names in m["frames"].items():
        a, b = (key.split("-") + [key])[:2] if "-" in key else (key, key)
        a, b = int(a), int(b)
        names = [names] if isinstance(names, str) else names
        for f in range(a, b + 1):
            table[f] = index[names[(f - a) * len(names) // (b - a + 1)]]
    return pal, pics, table


def part(pal, pics, table):
    d = b"PART" + struct.pack("<HH", FRAMES, len(pics)) + struct.pack("<16H", 0, *(pal + [0] * (15 - len(pal))))
    d += struct.pack("<%dH" % FRAMES, *table)
    for p in pics:
        for y in range(H):
            r = p[y * 64 + 2:y * 64 + 2 + W]
            d += bytes(a | b << 4 for a, b in zip(r[::2], r[1::2]))
    return d


def disc(first, last):
    """The palette, the parts (word offset, texel, w, h, column, row, cell) and the cells: the sprites facing right."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import animobj
    import vram as V
    gam = V.resource(SPR_FILE)
    pal = [c for c in struct.unpack_from("<15H", V.resource(CLUT_FILE), (CLUT_WORD + 1) * 2)]
    parts, cells = [], []
    for f, fr in enumerate(V.parse_spr(animobj.spr_table("AR00", 0, 0x33))[first:last + 1]):
        cell = bytearray(CELL)
        for u0, v0, _, u1, _, tpage, _, v2, w, h, _, _, dx, dy in fr:
            if not w or not h:
                continue
            tp = (tpage & 31) + 1
            x, y = (tp & 15) * 64 + u0 // 4 - SPR_X, (tp >> 4) * 256 + v0 - SPR_Y
            if u1 < u0 or v2 < v0 or u0 + w > 256 or not (0 <= x and x + (u0 % 4 + w - 1) // 4 < SPR_STRIDE and 0 <= y < 256):
                sys.exit("frame %d: a part this tool does not know" % (first + f))
            p = (y * SPR_STRIDE + x, u0 & 3, w, h, 31 - dx, 35 + dy, f)
            parts.append(p)
            put(gam, p, cell)
        cells.append(bytes(cell))
    return pal, parts, cells


def put(gam, p, cell):
    """One part into its cell, mirrored; what an earlier part drew stays under this one's clear pixels (guise.c: cells)."""
    off, sh, w, h, x, y, _ = p
    for j in range(h):
        for i in range(w):
            t = sh + i
            k = struct.unpack_from("<H", gam, (off + j * SPR_STRIDE + t // 4) * 2)[0] >> 4 * (t & 3) & 15
            if k and 0 <= x - i < 64 and 0 <= y + j < 64:
                cell[(y + j) * 64 + x - i] = k


def pack(cells, pics):
    """The pictures after the cells as copies from what is already there: 00nnnnnn n+1 palette numbers (two a byte),
    01nnnnnn / 10nnnnnn n+1 pixels from the last / the last but one distance back, 11nnnnnn with a new distance (3 bytes)."""
    data = b"".join(cells) + b"".join(pics)
    pos, end, out, lit = len(cells) * CELL, len(data), bytearray(), bytearray()
    seen, at = {}, 0
    rep = [1, 64]

    def flush():
        for i in range(0, len(lit), 64):
            c = lit[i:i + 64]
            out.append(len(c) - 1)
            c = c + b"\0" * (len(c) & 1)
            out.extend(a | b << 4 for a, b in zip(c[::2], c[1::2]))
        lit.clear()

    def match(d):
        n = 0
        while n < 64 and pos + n < end and data[pos + n] == data[pos + n - d]:
            n += 1
        return n
    while pos < end:
        while at + 4 <= pos:
            seen.setdefault(data[at:at + 4], []).append(at)
            at += 1
        a, b = match(rep[0]), match(rep[1])
        best, new = max(a, b), 0
        if best < 12:
            for q in reversed(seen.get(data[pos:pos + 4], ())[-3000:] + seen.get(data[pos:pos + 4], ())[:3000]):
                n = match(pos - q)
                if n > new:
                    new, d = n, pos - q
        if new >= 5 and new > best + 4:
            flush()
            out.append(0xC0 | new - 1)
            out += d.to_bytes(3, "little")
            rep = [d, rep[0]]
            pos += new
        elif best >= 3:
            flush()
            out.append((0x40 if a >= b else 0x80) | best - 1)
            if b > a:
                rep.reverse()
            pos += best
        else:
            lit.append(data[pos])
            pos += 1
    flush()
    return bytes(out)


def unpack(cells, n, d):
    out, i, rep = bytearray(b"".join(cells)), 0, [1, 64]
    end = len(out) + n * CELL
    while len(out) < end:
        k, c = d[i] >> 6, (d[i] & 63) + 1
        i += 1
        if not k:
            out += bytes(d[i + j // 2] >> 4 * (j & 1) & 15 for j in range(c))
            i += (c + 1) // 2
            continue
        if k == 2:
            rep.reverse()
        if k == 3:
            rep = [int.from_bytes(d[i:i + 3], "little"), rep[0]]
            i += 3
        for _ in range(c):
            out.append(out[-rep[0]])
    return bytes(out[len(cells) * CELL:])


def inc(path, frames):
    first, last = (int(x) for x in frames.split("-"))
    pal, parts, cells = disc(first, last)
    pal, pics, table = load(path, pal)
    d = pack(cells, pics)
    assert unpack(cells, len(pics), d) == b"".join(pics)

    def rows(v, n):
        return "".join("    %s,\n" % ",".join(str(x) for x in v[i:i + n]) for i in range(0, len(v), n))
    return ("/* Generated by tools/player_art.py from the drawings: where on the disc the character's sprites are and how the\n"
            "   player's pictures are put together from them (no pixels of the disc) */\n"
            "#define GA_FILE \"%s\"\n#define GA_STRIDE %d\n#define GA_CLUT_FILE \"%s\"\n#define GA_CLUT %d\n"
            "enum { GA_CELLS = %d, GA_PICTURES = %d, GA_FRAMES = %d };\n" % (SPR_FILE, SPR_STRIDE, CLUT_FILE, CLUT_WORD, len(cells),
                                                                            len(pics), FRAMES)
            + "/* first word, texel in it, w, h, column of its first texel (they go left), row, cell */\n"
            "static const u16 GA_PARTS[][7] = {\n%s};\n" % "".join("    {%s},\n" % ", ".join(str(x & 0xFFFF) for x in p) for p in parts)
            + "static const u8 GA_FRAME[GA_FRAMES] = {\n%s};\n" % rows(table, 30)
            + "static const u8 GA_DATA[] = {\n%s};\n" % rows(d, 32)), part(pal, pics, table)


if __name__ == "__main__":
    a = sys.argv[1:]
    if len(a) == 4 and a[2] == "--disc-frames":
        text, same = inc(a[0], a[3])
        open(a[1], "w").write(text)
        open(os.path.splitext(a[0])[0] + ".part", "wb").write(same)      # what guise.c must arrive at
        print("%s: %d bytes" % (a[1], len(text)))
    elif len(a) == 2:
        open(a[1], "wb").write(part(*load(a[0])))
    else:
        sys.exit(__doc__)
