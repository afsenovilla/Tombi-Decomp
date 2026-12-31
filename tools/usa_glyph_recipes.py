#!/usr/bin/env python3
"""Developer tool: the recipes of tools/usa_glyphs24.json.

The 24 px font of the event titles lacks letters on the USA disc that the PAL disc has in its other languages' files
(Z, j, i-acute, '-').  Each is written here as the PAL disc draws it, with pixels of the USA disc only: every row is cut
into a few column spans, each span a stretch of a row of a USA 24 px glyph moved sideways.  The JSON holds those
coordinates and no pixel: {char: [row, ...]}, row = [[source char, source row, dx, first column, end column], ...] ([] =
an empty row).  tools/usa_text.py add_missing builds the glyphs from it on the player's own USA disc.

  python3 tools/usa_glyph_recipes.py PAL_DATA USA_DATA [CHARS]     writes tools/usa_glyphs24.json and prints the spans
"""
import glob, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wfm_py as W
import usa_text as U

H, WD, CLUT = 24, 16, 4
norm = lambda R: tuple(0 if v == 10 else v for v in R)          # 0 and 10 are both background in this font


def usa_rows(pool):
    """Letters of the American fonts."""
    out = []
    for ch, d in sorted(pool.by.items()):
        g = d.get(H, {}).get(CLUT)
        if g is not None and g.width == WD:
            px = g.pixels()
            out += [(ch, r, norm(px[r * WD:(r + 1) * WD])) for r in range(H)]
    return out


def spans(target, rows):
    """the fewest spans (greedy, longest first from the left) that give the row `target`"""
    out, c = [], 0
    while c < WD:
        if not any(target[c:]):
            break
        if not target[c]:
            c += 1
            continue
        best = None
        for ch, r, R in rows:
            for dx in range(-10, 11):
                e = c
                while e < WD and 0 <= e - dx < WD and R[e - dx] == target[e]:
                    e += 1
                while e > c and not target[e - 1]:
                    e -= 1                      # a span ends on ink
                if e > c and (best is None or e - c > best[4] - best[3] or (e - c == best[4] - best[3] and abs(dx) < abs(best[2]))):
                    best = [ch, r, dx, c, e]
        if best is None:
            return None
        out.append(best)
        c = best[4]
    return out


def main():
    """Command line entry."""
    pal, usa = sys.argv[1], sys.argv[2]
    chars = sys.argv[3] if len(sys.argv) > 3 else "Zjí-"
    bs, _ = U.banks(usa)
    pool = W.GlyphPool()
    for b in bs:
        pool.add(b.w)
    pp = W.GlyphPool()
    for f in sorted(glob.glob(os.path.join(pal, "AREA0[0-3]", "CFNT999*.WFM"))):
        pp.add(W.decode(open(f, "rb").read()))
    rows, table = usa_rows(pool), {}
    for ch in chars:
        g = pp.by.get(ch, {}).get(H, {}).get(CLUT)
        if g is None or g.width != WD:
            raise SystemExit("%r: not a 16 px wide 24 px glyph of the PAL disc" % ch)
        px, rec = g.pixels(), []
        for r in range(H):
            sp = spans(norm(px[r * WD:(r + 1) * WD]), rows)
            if sp is None:
                raise SystemExit("%r row %d: a pixel value no USA glyph has there" % (ch, r))
            rec.append(sp)
        table[ch] = rec
        print("%r: %d spans in %d rows, longest row %d spans" % (ch, sum(map(len, rec)), sum(1 for x in rec if x), max(map(len, rec))))
    with open(os.path.join(HERE, "usa_glyphs24.json"), "w", encoding="utf-8") as f:
        f.write("{\n" + ",\n".join(' %s: [\n%s\n ]' % (json.dumps(ch, ensure_ascii=False), ",\n".join("  " + json.dumps(r, ensure_ascii=False) for r in rec))
                                   for ch, rec in table.items()) + "\n}\n")


if __name__ == "__main__":
    main()
