#!/usr/bin/env python3
"""Every palette (CLUT) of the retail PAL disc, marked used / not seen from what the game really draws, plus a review page
for matching the rest by hand.

Inputs (both rebuilt from the user's disc, nothing of the game is in the repo):
  * the palette catalog of tools/clut_catalog.py (sources(): AREAnn/CLUTnn, small load-list CLUT blocks, TIM CLUTs, the
    heuristic scan), cut into 16-colour rows;
  * a draw capture of the native port (tools/gfx_capture.py run: title + every room of the debug select, walking, jumping and
    opening the menu): every textured primitive with the palette words it was drawn with.

Evidence per catalog row:
  exact     the 16 words were drawn (4 bpp draw, or one 16-entry slice of an 8 bpp draw's 256 colours);
  position  not drawn as is, but a draw in that area used the VRAM spot the row loads to (AREAnn/CLUTnn: 256 x 32 at
            128,480), with different colours: faded / flashing / colour-cycled at run time, or another CLUTnn of the area;
  manual    set by hand on the review page (exported JSON, `import`);
  none      never seen in the capture.  NOT proof of "never used": the sweep does not reach bosses, events, cutscenes,
            every enemy or every menu.
Captured palettes that match no catalog row (built or changed at run time) are listed too.

  python3 tools/clut_usage.py build OUT [--capture FILE] [--fs game/disc/fs]   clut_usage.json, summary.txt, review.html
  python3 tools/clut_usage.py import OUT MATCHES.json                          merge the page's export, rewrite the outputs

review.html is self-contained (open it in a browser): filters, swatches, the captured sprites drawn with the row's colours,
a free label and a status per row, kept in the browser and exported as JSON.  OUT holds game colours: keep it out of the repo.
"""
import argparse, base64, gzip, json, os, struct, sys, zlib
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import clut_catalog as CC
import gfx_capture as GC

CLUT_XY = (128, 480)
AREA_ALIAS = {7: 1, 12: 4}   # the game runs AREA07 / AREA12 as area 1 / 4 (their lists are copies)          # AREAnn/CLUTnn load position (256 x 32 words)
MAX_SPRITES = 4               # sprites shown per row on the page
MAX_PIX = 64 * 64

# Rows already identified elsewhere (docs/CIVILIZATION.md, tools/civ_sheets.py, the shared civ_towns sheet): starting labels
# for the review page.  (file, row of the file's 16-colour rows, label)
SEED = [
    ("AREA11/CLUT02.GAM", 4, "Cut Lumberjack Town: Lumberjack Factory Worker (TCRF colours)"),
    ("AREA11/CLUT02.GAM", 36, "Cut Lumberjack Town: male resident, old man (TCRF colours)"),
    ("AREA11/CLUT02.GAM", 68, "Cut Lumberjack Town: old man, cursed variant (TCRF colours)"),
    ("AREA16/CLUT07.GAM", 21, "Cut Stonetown: Female Stonetown Resident (by likeness)"),
    ("AREA16/CLUT07.GAM", 37, "Cut Stonetown: Stonetown boy (TCRF colours)"),
    ("AREA16/CLUT07.GAM", 53, "Cut Stonetown: Male Stonetown Resident, strongman (pixel-exact with TCRF)"),
    ("AREA17/CLUT03.GAM", 1, "Iron Town resident (side-view NPC; also the cut top-down town)"),
]


def area_of(name):
    p = name.replace("\\", "/").split("/")[0]
    return int(p[4:]) if p.startswith("AREA") and p[4:].isdigit() else None


def rows_of(fs):
    """{hash: row} of the disc's 16-colour rows (same cut as clut_catalog.catalog)."""
    rows = {}
    for name, kind, off, w, words in CC.sources("pal", fs):
        for r in range(len(words) // w):
            for c in range(0, w - 15, 16):
                seg = words[r * w + c:r * w + c + 16]
                if len(set(seg)) < 2:
                    continue
                k = CC.h(seg)
                e = rows.setdefault(k, {"hash": k, "words": seg, "where": [], "evidence": "none", "rooms": [],
                                        "spots": [], "pos_rooms": [], "draws": 0, "sprites": [], "label": "", "status": ""})
                where = {"file": name, "kind": kind, "offset": off + (r * w + c) * 2, "row": r, "col": c}
                if kind == "clut":
                    where["vram"] = [CLUT_XY[0] + c, CLUT_XY[1] + r]
                elif kind.startswith("tim@"):
                    x, y = map(int, kind[4:].split(","))
                    where["vram"] = [x + c, y + r]
                e["where"].append(where)
    return rows


def room_name(d):
    return "title" if (d.area, d.section) == (0, 0) and d.frame < 1300 else "%02d:%d" % (d.area, d.section)


class Sprites:
    """Parts, palettes and sprites for the page.  A sprite is a list of parts, each drawn with its own palette, and a target
    (cx, cy): the parts that use that CLUT row are the ones a row of the page is tried on."""

    def __init__(self):
        self.parts, self.part_ix, self.pals = [], {}, {}

    def part(self, d):
        k = d.key()
        if k not in self.part_ix:
            w, h = d.w, d.h
            if w * h > MAX_PIX:
                sc = (MAX_PIX / (w * h)) ** 0.5
                w2, h2 = max(1, int(w * sc)), max(1, int(h * sc))
                idx = bytes(d.tex[int(y * h / h2) * d.w + int(x * w / w2)] for y in range(h2) for x in range(w2))
                w, h = w2, h2
            else:
                idx = bytes(d.tex)
            self.part_ix[k] = len(self.parts)
            self.parts.append([w, h, base64.b64encode(zlib.compress(idx, 9)).decode()])
        pk = CC.h(list(d.pal))
        self.pals.setdefault(pk, list(d.pal))
        return self.part_ix[k], pk

    def make(self, room, area, w, h, placed, target, base):
        """placed: [(Draw, x, y, flags)]; target (cx, cy)."""
        parts = []
        for d, x, y, fl, *sz in placed:
            i, pk = self.part(d)
            sw, sh = (sz + [None, None])[:2]
            parts.append([i, x, y, fl, pk, d.cx, d.cy, d.depth, sw or d.w, sh or d.h, d.semi])
        key = "%s|%d,%d" % (",".join("%d:%d:%d:%d" % tuple(p[:4]) for p in parts), target[0], target[1])
        return {"room": room, "col": "%d:%d" % (AREA_ALIAS.get(area, area), target[0]), "t": list(target), "base": base,
                "w": max(1, w), "h": max(1, h), "parts": parts, "id": "%08x" % zlib.crc32(key.encode())}

    def single(self, d, base):
        i, pk = self.part(d)
        w, h = self.parts[i][0], self.parts[i][1]
        return self.make(room_name(d), d.area, w, h, [(d, 0, 0, 0, w, h)], (d.cx, d.cy), base)


def load_objects(path):
    """(objects, {key hex: Draw}) of a clut_compose.py run."""
    with gzip.open(path, "rt") as f:
        o = json.load(f)
    draws = GC.load(os.path.join(os.path.dirname(path), o["draws"]))
    return o["objects"], {d.key().hex(): d for d in draws}, draws


def build(out, fs, capture, objects=None, refs=None):
    rows = rows_of(fs)
    SP = Sprites()
    objs, by_key = [], {}
    if objects:
        objs, by_key, draws = load_objects(objects)
        capture = objects
    else:
        draws = GC.load(capture)
    by_area_pos = defaultdict(list)      # (area, vram x, y) -> catalog rows of AREAarea/CLUT* at that spot
    for e in rows.values():
        for w in e["where"]:
            if w["kind"] == "clut" and area_of(w["file"]) is not None:
                by_area_pos[area_of(w["file"]), w["vram"][0], w["vram"][1]].append(e)
    runtime = {}
    for d in draws:
        if d.depth == 2 or not d.pal:
            continue
        slices = [(i, list(d.pal[i:i + 16])) for i in range(0, len(d.pal), 16)]
        for i, seg in slices:
            if len(set(seg)) < 2:
                continue
            k = CC.h(seg)
            e = rows.get(k)
            room = room_name(d)
            if e is not None:
                e["evidence"] = "exact"
                if room not in e["rooms"]:
                    e["rooms"].append(room)
                spot = [d.cx + i % 256, d.cy + i // 256] if d.depth == 1 else [d.cx, d.cy]
                if spot not in e["spots"]:
                    e["spots"].append(spot)
                e["draws"] += 1
                if d.depth == 0 and len(e["sprites"]) < MAX_SPRITES and d.w * d.h >= 16:
                    e["sprites"].append(SP.single(d, 0))
            else:
                r = runtime.setdefault(k, {"hash": k, "words": seg, "rooms": [], "spots": [], "draws": 0, "sprites": []})
                if room not in r["rooms"]:
                    r["rooms"].append(room)
                if [d.cx, d.cy] not in r["spots"]:
                    r["spots"].append([d.cx, d.cy])
                r["draws"] += 1
                if d.depth == 0 and len(r["sprites"]) < MAX_SPRITES and d.w * d.h >= 16:
                    r["sprites"].append(SP.single(d, 0))
                # a palette changed at run time still tells which VRAM row was in use
                if d.depth == 0:
                    for e2 in by_area_pos.get((d.area, d.cx, d.cy), ()):
                        if room not in e2["pos_rooms"]:
                            e2["pos_rooms"].append(room)
                        if len(e2["sprites"]) < MAX_SPRITES and d.w * d.h >= 16:
                            e2["sprites"].append(SP.single(d, 1))
    for fn, r, label in SEED:
        for e in rows.values():
            if not e["label"] and any(w["file"] == fn and w["kind"] == "clut" and w["row"] * 16 + w["col"] // 16 == r
                                      for w in e["where"]):
                e["label"] = label
    for e in rows.values():
        if e["evidence"] == "none" and e["pos_rooms"]:
            e["evidence"] = "position"
    # whole objects (clut_compose.py): replace the single parts by the objects that hold them
    if objs:
        by_pal, by_col_o = defaultdict(list), defaultdict(list)
        for o in objs:
            placed = [(by_key[k], p[1], p[2], p[3], p[4] if len(p) > 4 else None, p[5] if len(p) > 5 else None)
                      for p in o["parts"] for k in [p[0]] if k in by_key]
            if not placed:
                continue
            o["placed"] = placed
            o["n"] = len(placed)
            spots = {}
            for d, x, y, fl, *_ in placed:
                if d.depth == 0:
                    spots[d.cx, d.cy] = CC.h(list(d.pal))
            for (cx, cy), ph in spots.items():
                by_pal[ph].append((o, (cx, cy)))
                by_col_o[AREA_ALIAS.get(o["area"], o["area"]), cx].append((o, cy))
        def pick(cands, n):
            out, shapes = [], set()
            for o, t in sorted(cands, key=lambda c: -min(c[0]["n"], 40)):
                shp = (o["room"].split(":")[0], o["n"], o["w"] // 8, o["h"] // 8, t)
                if shp in shapes:
                    continue
                shapes.add(shp)
                out.append((o, t))
                if len(out) >= n:
                    break
            return out
        for e in list(rows.values()) + list(runtime.values()):
            c = pick(by_pal.get(e["hash"], ()), MAX_SPRITES)
            if c:
                e["sprites"] = [SP.make(o["room"], o["area"], o["w"], o["h"], o["placed"], t, 0) for o, t in c]
        for e in rows.values():
            if e["sprites"]:
                continue
            cands = []
            for w in e["where"]:
                a = area_of(w["file"])
                if w["kind"] == "clut" and a is not None:
                    x, y = w["vram"]
                    cands += [(o, (x, cy)) for o, cy in by_col_o.get((AREA_ALIAS.get(a, a), x), ()) if cy != y]
            by_y = defaultdict(list)
            for o, t in cands:
                by_y[t[1]].append((o, t))
            ys = sorted(by_y, key=lambda cy: min(abs(cy - w["vram"][1]) for w in e["where"] if "vram" in w))
            for cy in ys[:MAX_SPRITES]:
                (o, t), = pick(by_y[cy], 1)
                e["sprites"].append(SP.make(o["room"], o["area"], o["w"], o["h"], o["placed"], t, 2))
    # rows with no sprite of their own: the sprites the game drew in that area with another row of the same CLUT column
    # (same VRAM x, other y: the variants of one object are stacked there, e.g. rows 32 apart), shown with this row's colours
    by_col = defaultdict(list)
    for d in draws:
        if d.depth == 0 and d.pal and d.w * d.h >= 16:
            by_col[AREA_ALIAS.get(d.area, d.area), d.cx].append(d)
    for e in rows.values():
        if e["sprites"]:
            continue
        seen_y = set()
        for w in e["where"]:
            a = area_of(w["file"])
            if w["kind"] != "clut" or a is None:
                continue
            x, y = w["vram"]
            for d in sorted(by_col.get((AREA_ALIAS.get(a, a), x), ()), key=lambda d: abs(d.cy - y)):
                if d.cy == y or d.cy in seen_y or len(e["sprites"]) >= MAX_SPRITES:
                    continue
                seen_y.add(d.cy)
                e["sprites"].append(SP.single(d, 2))
            if len(e["sprites"]) >= MAX_SPRITES:
                break
    # every row that loads into each VRAM CLUT column of an area: the palettes a sprite of that column can be tried with
    columns = defaultdict(dict)
    for e in rows.values():
        for w in e["where"]:
            a = area_of(w["file"])
            if w["kind"] == "clut" and a is not None:
                columns["%d:%d" % (AREA_ALIAS.get(a, a), w["vram"][0])].setdefault(e["hash"], w["vram"][1])
    if refs:
        R = json.load(open(refs))
        for e in rows.values():
            k = {r[0] for r in R.get(e["hash"], ())}
            e["static"] = "data" if k & {"spr", "model"} else ("code" if k - {"alt-clut"} else ("alt-clut" if k else "none"))
            e["static_refs"] = R.get(e["hash"], [])[:6]
    data = {"parts": SP.parts, "pals": SP.pals, "columns": {k: [h for h, y in sorted(v.items(), key=lambda t: (t[1], t[0]))] for k, v in columns.items()},
            "disc": "PAL SCES-01331", "capture": os.path.basename(capture), "rows": sorted(rows.values(), key=sortkey),
            "runtime": sorted(runtime.values(), key=lambda r: (-r["draws"], r["hash"]))}
    write(out, data)


def dist(a, b):
    t = 0
    for x, y in zip(a, b):
        for s in (0, 5, 10):
            t += abs(((x >> s) & 31) - ((y >> s) & 31))
    return t


def sortkey(e):
    w = e["where"][0]
    return (w["file"], w["offset"])


def write(out, data):
    os.makedirs(out, exist_ok=True)
    json.dump(data, open(os.path.join(out, "clut_usage.json"), "w"))
    rows = data["rows"]
    count = defaultdict(int)
    for e in rows:
        count[e["status"] or e["evidence"]] += 1
    byfile = defaultdict(lambda: defaultdict(int))
    for e in rows:
        byfile[e["where"][0]["file"]][e["status"] or e["evidence"]] += 1
    L = ["PAL disc palette rows (16 colours, distinct): %d" % len(rows),
         "  " + ", ".join("%s %d" % kv for kv in sorted(count.items())),
         "captured palettes with no catalog row (run-time): %d" % len(data["runtime"]), "",
         "%-28s %6s %6s %6s %6s" % ("first file", "exact", "posit.", "none", "manual")]
    for f in sorted(byfile):
        c = byfile[f]
        man = sum(v for k, v in c.items() if k not in ("exact", "position", "none"))
        L.append("%-28s %6d %6d %6d %6d" % (f, c["exact"], c["position"], c["none"], man))
    open(os.path.join(out, "summary.txt"), "w").write("\n".join(L) + "\n")
    html = open(os.path.join(HERE, "clut_usage_page.html")).read()
    open(os.path.join(out, "review.html"), "w").write(html.replace("/*DATA*/null", json.dumps(data, separators=(",", ":"))))
    print("\n".join(L[:3]))
    print("wrote", os.path.join(out, "review.html"))


def do_import(out, path):
    data = json.load(open(os.path.join(out, "clut_usage.json")))
    m = json.load(open(path))
    marks = m.get("rows", m)
    n = 0
    for e in data["rows"]:
        v = marks.get(e["hash"])
        if v:
            e["status"], e["label"], e["fits"], e["nofits"] = v.get("status", ""), v.get("label", ""), v.get("fits", []), v.get("nofits", [])
            n += 1
    for r in data["runtime"]:
        v = marks.get(r["hash"])
        if v:
            r["label"], r["link"] = v.get("label", ""), v.get("link", "")
    print("imported %d marks" % n)
    write(out, data)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="c", required=True)
    s = sub.add_parser("build")
    s.add_argument("out")
    s.add_argument("--fs", default=os.path.join(ROOT, "game/disc/fs"))
    s.add_argument("--capture", default=GC.default_store())
    s.add_argument("--objects", help="clut_compose.py output: whole objects instead of single parts")
    s.add_argument("--refs", help="tools/clut_refs.py output: static references (sprite / model data, code)")
    s = sub.add_parser("import")
    s.add_argument("out")
    s.add_argument("matches")
    a = ap.parse_args(argv)
    if a.c == "build":
        if not a.objects and not os.path.isfile(a.capture):
            sys.exit("no capture at %s: run python3 tools/gfx_capture.py run first" % a.capture)
        build(a.out, a.fs, a.capture, a.objects, a.refs)
    else:
        do_import(a.out, a.matches)
    return 0


if __name__ == "__main__":
    sys.exit(main())
