#!/usr/bin/env python3
"""A graphics pack (--patch-tex TBTK file) as a recipe over the player's own disc: every texel run of the pack's rects
is written as "copy N texels from this file of the disc, from this texel on", and only the runs found nowhere on the
disc are kept as literals (short fragments of the letters the pack's generator drew itself).  The recipe (TBTR) is what
ships for a testing language (patches/<name>.tbtr): tombi2 --gfx-recipe FILE rebuilds the pack from the disc at
startup (port2/shims/gfx_recipe.c), on every platform, with no Python, Pillow or fonts.  Like a .tpatch, it is useless
without the disc.

  python3 tools/tbtx_recipe.py DATA_DIR PACK.tbtx -o OUT.tbtr      build (and check: the recipe run here gives the pack)
  python3 tools/tbtx_recipe.py DATA_DIR OUT.tbtr --run PACK.tbtx   rebuild the pack from a recipe

The packs come from tools/gfx_preview/lang_tbtx.py (build(out, lang, data, patch)).

TBTR, little endian:
  "TBTR", u32 version (1), u32 sources, u32 rects
  per source: u8 name length, the name in the disc ("SYSTEM/A10003.GAM"; a .GAM is unpacked first), u32 FNV-1a of the
              file's bytes (another disc revision: the recipe is not used)
  per rect:   8 x u16 x, y, w (16-bit words), h, key x, y, w, h; u32 key hash (as in TBTK); u32 bytes of ops
  ops, until the rect's w * 4 * h texels are made (4 bits each, the low nibble of a byte first):
     0x00..0x7F  n = byte + 1 literal texels, then (n + 1) / 2 bytes of them
     0x80 | s    copy from source s: u8 n - 1, u24 the first texel's index in the source
"""
import argparse, collections, hashlib, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import rev0_orig  # noqa: E402

# the files a pack's generator reads, and the same pages of the other languages (their letters and backgrounds)
SOURCES = (["SYSTEM/A00900.000", "SYSTEM/A00202.000", "SYSTEM/A00204.000", "SYSTEM/A00804.000", "SYSTEM/A00401.000", "SYSTEM/A00400.000",
            "SYSTEM/A00500.000"]
           + ["SYSTEM/A%d0301.000" % n for n in range(1, 10)] + ["SYSTEM/A%d0003.GAM" % n for n in range(1, 10)])
# the same for the USA disc (tools/gfx_preview/usa_tbtx.py): one language, the list font inside A00014
SOURCES_USA = ["SYSTEM/A00014.000", "SYSTEM/A00003.GAM", "SYSTEM/A00030.000", "SYSTEM/A00029A.000", "SYSTEM/A00021.000",
               "SYSTEM/A00023.000", "SYSTEM/A00012.000", "SYSTEM/A00017.000", "SYSTEM/A00019.000"]
GRAM = 6           # the shortest run worth a copy (5 bytes); shorter ones are literals
PER_GRAM = 64      # places remembered per gram


def fnv1a(data):
    """FNV-1a hash of some bytes."""
    h = 2166136261
    for c in data:
        h = ((h ^ c) * 16777619) & 0xFFFFFFFF
    return h


def texels(data):
    """bytes -> a string with one hex digit per 4-bit texel (the low nibble first)"""
    return "".join("%x%x" % (b & 15, b >> 4) for b in data)


def read_source(data_dir, name):
    """Reads a file of the data folder."""
    raw = open(os.path.join(data_dir, *name.split("/")), "rb").read()
    if name.endswith(".GAM"):
        import area000
        return raw, area000.gam_unpack(raw)
    return raw, raw


def read_pack(b):
    """Reads the pictures of a pack."""
    if b[:4] != b"TBTK":
        raise ValueError("not a TBTK pack")
    n, o, rects = struct.unpack_from("<I", b, 4)[0], 8, []
    for _ in range(n):
        head = struct.unpack_from("<8HI", b, o)
        o += 20
        w, h = head[2], head[3]
        rects.append((head, b[o:o + 2 * w * h]))
        o += 2 * w * h
    return rects


def build(data_dir, pack):
    """Builds the recipe that makes the pictures from the disc."""
    srcs = []
    usa = os.path.exists(os.path.join(data_dir, "SCUS_942.36"))
    main0 = os.path.join(data_dir, "EXE", "MAIN0.EXE")
    rev0 = os.path.exists(main0) and hashlib.sha1(open(main0, "rb").read()).hexdigest() == rev0_orig.REV0_SHA1
    for name in (SOURCES_USA if usa else SOURCES):
        if rev0 and rev0_orig.steam_edited(name):
            continue        # other bytes on an original Rev 0 disc than in Steam's image
        raw, page = read_source(data_dir, name)
        srcs.append((name, fnv1a(raw), texels(page)))
    index = collections.defaultdict(list)
    for si, (_n, _h, s) in enumerate(srcs):
        for i in range(len(s) - GRAM + 1):
            places = index[s[i:i + GRAM]]
            if len(places) < PER_GRAM:
                places.append((si, i))
    used, body, stats = {}, [], [0, 0]
    for head, words in read_pack(pack):
        t, ops, i, lit = texels(words), bytearray(), 0, ""

        def flush():
            """Writes the pending literal data."""
            nonlocal lit
            while lit:
                part, lit = lit[:128], lit[128:]
                ops.append(len(part) - 1)
                part += "0" * (len(part) & 1)
                ops.extend(int(part[k + 1] + part[k], 16) for k in range(0, len(part), 2))
        while i < len(t):
            best, at = 0, None
            for si, p in index.get(t[i:i + GRAM], ()):
                s, n = srcs[si][2], GRAM
                while n < 256 and i + n < len(t) and p + n < len(s) and s[p + n] == t[i + n]:
                    n += 1
                if n > best:
                    best, at = n, (si, p)
            if best:
                flush()
                k = used.setdefault(at[0], len(used))
                ops += struct.pack("<BB", 0x80 | k, best - 1) + struct.pack("<I", at[1])[:3]
                i += best
                stats[1] += best
            else:
                lit += t[i]
                i += 1
                stats[0] += 1
        flush()
        body.append(struct.pack("<8HII", *head, len(ops)) + bytes(ops))
    out = bytearray(b"TBTR" + struct.pack("<III", 1, len(used), len(body)))
    for si, _k in sorted(used.items(), key=lambda x: x[1]):
        name = srcs[si][0].encode()
        out += struct.pack("<B", len(name)) + name + struct.pack("<I", srcs[si][1])
    return bytes(out + b"".join(body)), stats


def run(data_dir, recipe):
    """The pack a recipe makes from the disc in data_dir (what port2/shims/gfx_recipe.c does)."""
    if recipe[:4] != b"TBTR" or struct.unpack_from("<I", recipe, 4)[0] != 1:
        raise ValueError("not a TBTR recipe")
    nsrc, nrect = struct.unpack_from("<II", recipe, 8)
    o, srcs = 16, []
    for _ in range(nsrc):
        n = recipe[o]
        name = recipe[o + 1:o + 1 + n].decode()
        want = struct.unpack_from("<I", recipe, o + 1 + n)[0]
        o += n + 5
        raw, page = read_source(data_dir, name)
        if fnv1a(raw) != want:
            raise ValueError("%s is not the file the recipe was made from" % name)
        srcs.append(texels(page))
    out = bytearray(b"TBTK" + struct.pack("<I", nrect))
    for _ in range(nrect):
        head = struct.unpack_from("<8HII", recipe, o)
        o += 24
        end, total, t = o + head[9], head[2] * 4 * head[3], []
        while o < end:
            c = recipe[o]
            if c & 0x80:
                n, p = recipe[o + 1] + 1, int.from_bytes(recipe[o + 2:o + 5], "little")
                t.append(srcs[c & 0x7F][p:p + n])
                o += 5
            else:
                n = c + 1
                d = texels(recipe[o + 1:o + 1 + (n + 1) // 2])
                t.append(d[:n])
                o += 1 + (n + 1) // 2
        t = "".join(t)
        if len(t) != total:
            raise ValueError("a rect of the recipe makes %d texels, not %d" % (len(t), total))
        out += struct.pack("<8HI", *head[:9]) + bytes(int(t[k + 1] + t[k], 16) for k in range(0, total, 2))
    return bytes(out)


def main():
    """Command line entry."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("data")
    ap.add_argument("file", help="PACK.tbtx (build) or RECIPE.tbtr (--run)")
    ap.add_argument("-o", help="the recipe to write")
    ap.add_argument("--run", metavar="PACK", help="write the pack the recipe FILE makes")
    a = ap.parse_args()
    b = open(a.file, "rb").read()
    if a.run:
        open(a.run, "wb").write(run(a.data, b))
        return
    if not a.o:
        ap.error("-o OUT.tbtr")
    recipe, (lit, copied) = build(a.data, b)
    if run(a.data, recipe) != b:
        sys.exit("the recipe does not give the pack back")
    open(a.o, "wb").write(recipe)
    print("%s: %d bytes for a pack of %d; %d texels copied from the disc, %d literal (%.1f%%)"
          % (a.o, len(recipe), len(b), copied, lit, 100.0 * lit / max(1, lit + copied)))


if __name__ == "__main__":
    main()
