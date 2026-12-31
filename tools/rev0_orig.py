#!/usr/bin/env python3
"""The original PAL Rev 0 disc against Steam's image of it (docs/REV0.md, "The original disc").

The Rev 0 build was made with Steam's t_data_e.car, where Limited Run edited files (docs/STEAM.md); a player's own Rev 0
disc has the original ones.  steam_edited(path) names the files that can differ, so that tools/tpatch_build.py and
tools/tbtx_recipe.py do not build a Rev 0 patch from them.

  python3 -I tools/rev0_orig.py REV0_DISC.bin REV0_FS REV1_FS OUT.bin

writes a copy of Steam's image with those edits undone, to test with: the palettes, the font pages and the boot file are
Rev 1's (Rev 0 and Rev 1 share them), the button glyphs of the dialogue fonts are Rev 1's drawn over Limited Run's
letters.  REV1_FS is SCES-01330's (tools/disc_fetch.sh SCES01330).  It is a reconstruction, not a dump: the dates of the
edited files are Steam's, and the hash is not the retail disc's."""
import collections, os, re, shutil, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

REV0_SHA1 = "118459cef9b3747f57b13a498c475ffb8ab512ec"      # EXE/MAIN0.EXE, the same on both
# (every edited file has a date of 2024 in the image's directory; the other 2024 files hold the same bytes as Rev 1)
PAGES = {"A00005.000", "A00300.000", "A00501.000", "A00600.000", "A00700.000", "A00800.GAM"} | {
    "A%d0%s.000" % (n, k) for n in (2, 3, 4, 6, 7) for k in ("301", "601", "703")}
FONT = re.compile(r"AREA\d\d/MFNT\d{3}[FGIPS]\.WFM$")
MAINN = re.compile(r"EXE/MAIN[12356]\.EXE$")                 # saved again by Limited Run; no edit was found in them


def steam_edited(path):
    """Tells whether the Steam edition changed a file."""
    p = path.upper()
    return bool(FONT.match(p) or MAINN.match(p) or re.match(r"AREA\d\d/CLUT\d\d\.GAM$", p) or p == "SCES_013.30"
                or (p.startswith("SYSTEM/") and p[7:] in PAGES))


def _tables():
    """Tables for the sectors' error codes."""
    edc, f, b = [], [0] * 256, [0] * 256
    for i in range(256):
        e = i
        for _ in range(8):
            e = (e >> 1) ^ (0xD8018001 if e & 1 else 0)
        edc.append(e)
        j = (i << 1) ^ (0x11D if i & 0x80 else 0)
        f[i], b[i ^ (j & 255)] = j & 255, i
    return edc, f, b


EDC, GF, GB = _tables()


def _ecc(s, major, minor, mult, inc):
    """Error correction code of a sector."""
    size, p, q = major * minor, bytearray(major), bytearray(major)
    for m in range(major):
        i, a, b = (m >> 1) * mult + (m & 1), 0, 0
        for _ in range(minor):
            t = s[12 + i]
            i = (i + inc) % size
            a, b = GF[a ^ t], b ^ t
        p[m] = GB[GF[a] ^ b]
        q[m] = p[m] ^ b
    return bytes(p + q)


def seal(s):
    """a raw Mode 2 Form 1 sector with its EDC / ECC computed again"""
    s, e = bytearray(s), 0
    for x in s[16:2072]:
        e = (e >> 8) ^ EDC[(e ^ x) & 255]
    s[2072:2076] = struct.pack("<I", e)
    head, s[12:16] = s[12:16], bytes(4)
    s[2076:2248] = _ecc(s, 86, 24, 2, 86)
    s[2248:2352] = _ecc(s, 52, 43, 86, 88)
    s[12:16] = head
    return bytes(s)


def glyph_places(d):
    """Places of the glyphs in a text file."""
    out = []
    for i in range(struct.unpack_from("<H", d, 14)[0]):
        o = struct.unpack_from("<H", d, 144 + 2 * i)[0]
        h, w = struct.unpack_from("<HH", d, o + 2)
        out.append((o, 8 + (w * h + 1) // 2))
    return out


def originals(rev0_fs, rev1_fs):
    """{path: original bytes} of the edited files whose bytes differ from Steam's"""
    def read(root, p):
        """Reads a file of a folder."""
        return open(os.path.join(root, *p.split("/")), "rb").read()
    paths = [os.path.relpath(os.path.join(d, f), rev0_fs).replace(os.sep, "/") for d, _, fs in os.walk(rev0_fs) for f in fs]
    paths = sorted(p for p in paths if steam_edited(p) and not MAINN.match(p))
    pairs = {p: (read(rev1_fs, p), read(rev0_fs, p)) for p in paths}
    seen = collections.defaultdict(collections.Counter)         # Limited Run's letter -> the disc's glyph
    for p, (a, b) in pairs.items():
        if FONT.match(p) and len(a) == len(b) and glyph_places(a) == glyph_places(b):
            for o, n in glyph_places(a):
                if a[o:o + n] != b[o:o + n]:
                    seen[b[o:o + n]][a[o:o + n]] += 1
    if len(seen) != 4 or any(len(v) != 1 for v in seen.values()):
        sys.exit("the button glyphs do not pair one to one: not these two discs?")
    glyph = {k: next(iter(v)) for k, v in seen.items()}
    out = {}
    for p, (a, b) in pairs.items():
        if FONT.match(p):                                       # (Rev 0's text, 22 of them differ from Rev 1's)
            new = bytearray(b)
            for o, n in glyph_places(b):
                new[o:o + n] = glyph.get(bytes(b[o:o + n]), b[o:o + n])
            a = bytes(new)
        if len(a) != len(b):
            sys.exit("%s: %d bytes, %d on Rev 1" % (p, len(b), len(a)))
        if a != b:
            out[p] = a
    return out


def main():
    """Rebuilds the original Rev 0 files from the Steam image."""
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    image, rev0_fs, rev1_fs, out = sys.argv[1:]
    new = originals(rev0_fs, rev1_fs)
    shutil.copyfile(image, out)
    n = 0
    with open(image, "rb") as f, open(out, "r+b") as w:
        def sector(i):
            """Reads a raw sector."""
            f.seek(i * 2352)
            return f.read(2352)

        def walk(lba, size, pre):
            """Lists the files of a disc folder, going into its subfolders."""
            d, o = b"".join(sector(lba + i)[24:2072] for i in range((size + 2047) // 2048)), 0
            while o < len(d):
                if not d[o]:
                    o = (o // 2048 + 1) * 2048
                    continue
                e, sz = struct.unpack_from("<I", d, o + 2)[0], struct.unpack_from("<I", d, o + 10)[0]
                name = d[o + 33:o + 33 + d[o + 32]]
                if name not in (b"\0", b"\1"):
                    p = pre + name.decode("latin-1").split(";")[0]
                    if d[o + 25] & 2:
                        yield from walk(e, sz, p + "/")
                    else:
                        yield p, e, sz
                o += d[o]
        root = sector(16)[24:]
        files = {p: (e, sz) for p, e, sz in walk(*struct.unpack_from("<I4xI", root, 158), "")}
        for p, data in new.items():
            e, sz = files[p]
            assert sz == len(data), p
            for i in range((sz + 2047) // 2048):
                s, part = bytearray(sector(e + i)), data[i * 2048:(i + 1) * 2048]
                if s[24:24 + len(part)] != part:
                    s[24:24 + len(part)] = part
                    w.seek((e + i) * 2352)
                    w.write(seal(s))
                    n += 1
    print("%s: %d files put back, %d sectors" % (out, len(new), n))


if __name__ == "__main__":
    main()
