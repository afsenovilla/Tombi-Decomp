#!/usr/bin/env python3
"""Lists what the Steam "Tomba! Special Edition" disc images (Limited Run Games, Carbon Engine) change against a retail
disc, file by file, and sorts each change into the kinds found so far (docs/STEAM.md).  Reads only; prints text.

  python3 -I tools/steam_diff.py RETAIL_FS STEAM_FS [--list]

RETAIL_FS / STEAM_FS are extracted disc trees (tools/isoext.py on the .car file: it is a plain raw 2352-byte image).
Kinds:
  palette      only colour 0x421F (pink) -> 0x22DE (orange) changed: the square button's colour in the font palettes
               (CLUTnn rows 16..24 entry 217 = VRAM (345, 496..504), SYSTEM/A00005.000 entry 9 of each palette);
               AREA14 CLUT01 / CLUT03 also have entries 6..15 of their last row (VRAM (304..319, 511)) 0x8000 -> 0
  buttons      a dialogue font (WFM3 bank, inside a GAM or a .WFM file) whose only changed glyph bitmaps are buttons
  font page    a 4 bpp page whose changed texels all lie in one small box (the "L1 R1" shoulder labels)
  placeholder  22 dots of the unused event title 135 (USA title bank) partly zeroed
  recompressed the GAM's data is the same, only the compressed stream differs
  other        anything else (executables, overlays, load lists, texts: see the doc)
"""
import argparse, collections, hashlib, os, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import area000  # noqa: E402


def tree(root):
    """Files of a folder."""
    out = {}
    for dp, _, fs in os.walk(root):
        for f in fs:
            p = os.path.join(dp, f)
            out[os.path.relpath(p, root).upper().replace(os.sep, "/")] = p
    return out


def load(p):
    """Contents of a file, unpacked."""
    d = open(p, "rb").read()
    return area000.gam_unpack(d) if d[:4] == b"GAM\0" else d


def glyphs(d):
    """[(bank offset, [glyph bitmap bytes])] of every WFM3 bank in d."""
    out, o = [], d.find(b"WFM3")
    while o >= 0 and o + 144 <= len(d):
        ng = struct.unpack_from("<H", d, o + 14)[0]
        gl = []
        for i in range(ng):
            gp = struct.unpack_from("<H", d, o + 144 + 2 * i)[0]
            h, w = struct.unpack_from("<HH", d, o + gp + 2)
            gl.append(bytes(d[o + gp:o + gp + 8 + (w * h + 1) // 2]))
        out.append((o, gl))
        o = d.find(b"WFM3", o + 4)
    return out


def classify(a, b):
    """Says in what two files differ."""
    if a == b:
        return "recompressed", ""
    if len(a) != len(b):
        ga, gb = glyphs(a), glyphs(b)
        ch = ["bank@%#x glyph %d" % (o, i) for (o, x), (_, y) in zip(ga, gb) for i, (p, q) in enumerate(zip(x, y))
              if p != q and collections.Counter(x)[p] > collections.Counter(y)[p]]   # a bitmap gone, not reordered
        if ga and len(ga) == len(gb) and ch:
            return "buttons", "%s; and the text (size %d -> %d)" % (", ".join(ch), len(a), len(b))
        return "other", "size %d -> %d" % (len(a), len(b))
    words = [(i, struct.unpack_from("<H", a, i)[0], struct.unpack_from("<H", b, i)[0])
             for i in range(0, len(a) - 1, 2) if a[i:i + 2] != b[i:i + 2]]
    if all(w[1:] == (0x802B, 0) for w in words):
        return "placeholder", "%d words of the unused event title 135 (dots) -> 0" % len(words)
    pink = [w for w in words if w[1:] == (0x421F, 0x22DE)]
    if pink and len(pink) >= len(words) - 10:
        return "palette", "%d words pink -> orange%s" % (len(pink), ", %d other" % (len(words) - len(pink))
                                                          if len(words) > len(pink) else "")
    ga, gb = glyphs(a), glyphs(b)
    if ga and len(ga) == len(gb):
        ch, covered = [], set()
        for (o, x), (_, y) in zip(ga, gb):
            cx, cy = collections.Counter(x), collections.Counter(y)
            for i, (p, q) in enumerate(zip(x, y)):
                if p != q and cx[p] > cy[p]:
                    ch.append("bank@%#x glyph %d" % (o, i))
                    p0 = o + struct.unpack_from("<H", a, o + 144 + 2 * i)[0]
                    covered.update(range(p0, p0 + len(p)))
        rest = [i for i in range(len(a)) if a[i] != b[i] and i not in covered]
        if ch:
            return "buttons", "%s%s" % (", ".join(ch), "; +%d other bytes" % len(rest) if rest else "")
    diff = [i for i in range(len(a)) if a[i] != b[i]]
    if diff[-1] - diff[0] < len(a) // 8 and len(diff) < 200:
        return "font page", "%d bytes between +%#x and +%#x" % (len(diff), diff[0], diff[-1])
    return "other", "%d bytes differ" % len(diff)


def main():
    """Command line entry."""
    ap = argparse.ArgumentParser()
    ap.add_argument("retail")
    ap.add_argument("steam")
    ap.add_argument("--list", action="store_true", help="print every changed file with its kind")
    a = ap.parse_args()
    ra, sa = tree(a.retail), tree(a.steam)
    only_r, only_s = sorted(set(ra) - set(sa)), sorted(set(sa) - set(ra))
    kinds = collections.defaultdict(list)
    for k in sorted(set(ra) & set(sa)):
        x, y = open(ra[k], "rb").read(), open(sa[k], "rb").read()
        if x == y:
            continue
        if k.endswith((".EXE", ".BIN", ".30", ".31", ".36")) or "." not in k:
            kinds["other"].append((k, "%d -> %d bytes, %s" % (len(x), len(y), hashlib.sha1(y).hexdigest()[:8])))
            continue
        kind, info = classify(load(ra[k]), load(sa[k]))
        kinds[kind].append((k, info))
    print("files: retail %d, Steam %d, only retail %d, only Steam %d, changed %d"
          % (len(ra), len(sa), len(only_r), len(only_s), sum(len(v) for v in kinds.values())))
    for kind in ("palette", "buttons", "font page", "placeholder", "recompressed", "other"):
        print("  %-12s %d" % (kind, len(kinds[kind])))
        if a.list:
            for k, info in kinds[kind]:
                print("    %s  %s" % (k, info))


if __name__ == "__main__":
    main()
