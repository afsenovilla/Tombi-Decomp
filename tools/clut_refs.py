#!/usr/bin/env python3
"""Static CLUT references: which 16-colour palette rows of the PAL disc the game's data and code ask for (no game run).

For every load list (each room of every area, plus the SYS lists: title, menus, NPC atlases) the VRAM is replayed as the game
builds it (tools/vram.py area_context: resident SYS list 0 + area list 0 + room list + the SYS lists whose overlay the room
loads), then every palette reference of that context is resolved to the 16 words sitting at its VRAM spot:
  spr    the clut word of every part of every SPR table (load kinds 0x30..0x3F) of the lists (8 bpp parts: the 16 rows of the
         256-colour window);
  model  the clut word of every polygon of every WMD model (load kind 0x50 and the other model tables room.parse_wmd_ex reads);
  code   GetClut(x, y) / FUN_8005e420(x, y) with constant x and y anywhere in src/ (exact; read as 16 colours and as the 256 of an
         8 bpp backdrop, "code 8bpp"), and with y = constant + a variable
         (object colour / subtype / variant): the 16 rows from y up ("code+var", weaker);
  item   the item descriptors' CLUT (initItemObject, tools/sprclut.py), with their variant rows (modes 1 and 3);
  ui     tools/ui_cluts.py (HUD, menus, title: recorded from MAIN0 in the interpreter).
A row (catalog hash, tools/clut_catalog.py) is referenced when one of those spots holds exactly its 16 words in a context.

  python3 tools/clut_refs.py OUT.json [--usage clut_usage.json]

OUT.json: {hash: [[kind, context, "x,y", detail], ...]}.  With --usage (tools/clut_usage.py output) it also prints how the
static references compare with what the capture saw and with the hand marks (fits).  OUT holds no game data (hashes,
coordinates, file names); keep it out of the repo anyway with the rest of the CLUT work.
"""
import argparse, json, os, re, sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import area000 as A
import clut_catalog as CC
import vram as V

NUM = r"(0x[0-9a-fA-F]+|\d+)"
CALL = re.compile(r"\b(?:GetClut|FUN_8005e420)\(\s*" + NUM + r"\s*,\s*([^()]*?)\s*\)")
CONSTY = re.compile(r"^" + NUM + r"$")
VARY = re.compile(r"(?:^|\+)\s*" + NUM + r"\s*(?:\+|$)")


def word(x, y):
    return (y << 6) | (x >> 4)


def code_refs():
    """[(clut word, 'code' | 'code+var', file)] from src/."""
    out = []
    for dp, _, fns in os.walk(os.path.join(ROOT, "src")):
        for fn in fns:
            if not fn.endswith((".c", ".h")):
                continue
            t = open(os.path.join(dp, fn), errors="replace").read()
            for m in CALL.finditer(t):
                x = int(m.group(1), 0)
                ye = m.group(2).strip()
                c = CONSTY.match(ye)
                if c:
                    out.append((word(x, int(c.group(1), 0)), "code", fn))
                    continue
                v = VARY.search(ye.replace(" ", ""))
                if v and re.search(r"[A-Za-z_]", ye):
                    y0 = int(v.group(1), 0)
                    for dy in range(16):
                        out.append((word(x, y0 + dy), "code+var", fn))
    return out


def item_refs():
    out = []
    try:
        import sprclut
        descs, _ = sprclut.item_descs()
    except Exception as e:          # noqa: BLE001 - the descriptors need MAIN0 from the extracted disc
        print("items: skipped (%s)" % e)
        return out
    for d in descs:
        if d["clut"] is None:
            continue
        x, y = (d["clut"] & 0x3F) * 16, d["clut"] >> 6
        n = {1: 8, 3: 3}.get(d["mode"], 1)
        for dy in range(n):
            out.append((word(x, y + dy), "item", "desc %d" % d["desc"]))
    return out


def ui_refs():
    try:
        import ui_cluts
    except Exception:              # noqa: BLE001
        return []
    return [(word(*e["clut"]), "ui", e["page"]) for e in ui_cluts.ENTRIES]


def list_tables(ld, idx):
    """(spr tables, models) of one load list: [(name, kind, data)], including the blocks packed in another record's buffer
    (type 0xFFFFFFFF: the SPR tables and models of LD0SYS.BIN and the area lists, area000.list_blocks)."""
    spr, mdl = [], []
    for r, d in A.list_blocks(ld, idx):
        k = r["kind"] & 0xF0
        if k in (0x30, 0x50) and d and len(d) >= 8:
            (spr if k == 0x30 else mdl).append((r["name"], r["kind"], d))
    return spr, mdl


def table_refs(spr, mdl):
    """[(clut word, bpp, kind, name)] of SPR parts and model polygons."""
    out = []
    for name, k, d in spr:
        try:
            frames = V.parse_spr(d)
        except Exception:          # noqa: BLE001
            continue
        seen = set()
        for fr in frames:
            for p in fr:
                clut, tpage = p[2], p[5]
                key = (clut, tpage >> 7 & 3)
                if key not in seen:
                    seen.add(key)
                    out.append((clut, 8 if key[1] == 1 else 4, "spr", "%s (kind %02X)" % (name, k)))
    import room
    for name, k, d in mdl:
        try:
            polys = room.parse_wmd_ex(d, lenient=True)
        except Exception:          # noqa: BLE001
            continue
        seen = set()
        for cl, tp, cmd, *_ in polys:
            key = (cl, tp >> 7 & 3)
            if key not in seen and key[1] < 2:
                seen.add(key)
                out.append((cl, 8 if key[1] == 1 else 4, "model", "%s (kind %02X)" % (name, k)))
    return out


def contexts():
    """(label, Vram, list of the load lists in it) for every room of every area and every SYS list."""
    L = A.load_lists()
    for ld in sorted(L):
        if ld == "SYS":
            continue
        for idx in range(1, len(L[ld])):
            extra = V.sys_lists_for(ld, idx)
            v = V.area_context(ld, idx, extra=extra)
            yield "%s:%d" % (ld, idx), v, [(ld, 0), (ld, idx)] + [("SYS", k) for k in extra]
    for k in range(1, len(L["SYS"])):
        v = V.load_list(V.resident(V.Vram()), L["SYS"][k])
        yield "SYS:%d" % k, v, [("SYS", 0), ("SYS", k)]


def run(out, usage=None):
    glob = code_refs() + item_refs() + ui_refs()
    print("code/item/ui references: %d" % len(glob))
    refs = defaultdict(list)
    seen = set()
    for label, v, lists in contexts():
        tabs = []
        for ld_, i_ in lists:
            s, m = list_tables(ld_, i_)
            tabs += table_refs(s, m)
        # a constant GetClut(x, y) of the code is used for 4 bpp sprites and for the 8 bpp backdrops alike (GetClut(0x80, 0x1ff):
        # the 256 colours of the last row of the room's CLUTnn): both readings
        items = [(c, b, k, n) for c, b, k, n in tabs] + [(c, 4, k, n) for c, k, n in glob] + \
                [(c, 8, k + " 8bpp", n) for c, k, n in glob if k == "code"]
        for clut, bpp, kind, name in items:
            ws = v.palette(clut, 256 if bpp == 8 else 16)[2]
            x, y = (clut & 0x3F) * 16, clut >> 6 & 0x1FF
            for r in range(0, len(ws), 16):
                seg = list(ws[r:r + 16])
                if len(set(seg)) < 2:
                    continue
                h = CC.h(seg)
                key = (h, kind, label.split(":")[0], x + r, y)
                if key in seen:
                    continue
                seen.add(key)
                refs[h].append([kind, label, "%d,%d" % (x + r, y), name])
        print("%-8s %4d refs, %5d rows referenced so far" % (label, len(items), len(refs)), flush=True)
    if usage:
        alt_clut(refs, usage)
    json.dump(refs, open(out, "w"))
    print("rows referenced: %d -> %s" % (len(refs), out))
    if usage:
        compare(refs, usage)


ALIAS = {"AR07": "AR01", "AR12": "AR04"}


def alt_clut(refs, usage):
    """An area's CLUTnn.GAM files all load to the same 256 x 32 block (128, 480), and the area code swaps them at run time
    (day / night, before / after an event): a spot the data or code of the area asks for also refers to the row every other
    CLUTnn of the area puts there ("alt-clut")."""
    spots = set()
    for h, rs in refs.items():
        for kind, label, xy, name in rs:
            if kind in ("spr", "model", "code", "code 8bpp", "item"):
                spots.add((ALIAS.get(label.split(":")[0], label.split(":")[0]), xy))
    n = 0
    for e in json.load(open(usage))["rows"]:
        if e["hash"] in refs:
            continue
        for w in e["where"]:
            f = w["file"]
            if w["kind"] != "clut" or not f.startswith("AREA") or "vram" not in w:
                continue
            ld = ALIAS.get("AR" + f[4:6], "AR" + f[4:6])
            xy = "%d,%d" % tuple(w["vram"])
            if (ld, xy) in spots:
                refs[e["hash"]].append(["alt-clut", ld, xy, f])
                n += 1
                break
    print("rows referenced through another CLUTnn of their area: %d" % n)


def compare(refs, usage):
    d = json.load(open(usage))
    strong = {"spr", "model", "code", "code 8bpp", "item", "ui"}
    tab = defaultdict(lambda: defaultdict(int))
    for e in d["rows"]:
        kinds = {r[0] for r in refs.get(e["hash"], ())}
        st = "data/code" if kinds & strong else ("alt-clut" if "alt-clut" in kinds else ("code+var only" if kinds else "none"))
        ev = e["evidence"] if e["evidence"] != "position" else "none"
        tab[ev][st] += 1
        if e.get("fits"):
            tab["hand-picked (fits)"][st] += 1
    cols = ["data/code", "alt-clut", "code+var only", "none"]
    print("\n%-20s %10s %10s %14s %8s" % ("capture \\ static", *cols))
    for ev in ("exact", "none", "hand-picked (fits)"):
        print("%-20s %10d %10d %14d %8d" % (ev, *(tab[ev][c] for c in cols)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--usage")
    a = ap.parse_args()
    run(a.out, a.usage)


if __name__ == "__main__":
    main()
