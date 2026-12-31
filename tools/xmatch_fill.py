#!/usr/bin/env python3
"""Adds to a tools/xmatch.py csv the PAL functions xmatch leaves out between two matched neighbours: the ones under its
20-byte floor (FlushCache, SetGeomScreen, the Psy-Q one-instruction getters) and the short ones whose masked words
occur more than once. Made for the PAL Rev 0 disc (docs/REV0.md), a build so close to Rev 1 that a run of functions
keeps its PAL order and only shifts: a PAL function F lying between two matched functions P and N of the same module
that moved by the same amount is placed at F + that amount when its masked words (xmatch's mask) are there.
Reads the csv, the PAL symbol files and the target files; writes OUT.csv (the input rows plus the new ones) and, with
--version, adds the new functions to config/<version>/symbol_addrs_<prog>.txt in tools/jpdemo_syms.py's line format
(lines already there, e.g. the pairings tools/demo_sweep.py installed, are kept; an address already listed is skipped).

  python3 -I tools/xmatch_fill.py build/sces01331r0/xmatch.csv build/sces01331r0/xmatch_filled.csv --version sces01331r0
"""
import csv, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xmatch import mask, words

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def pal_syms(mod, cache={}):
    """sorted [(address, size, name)] of the functions of config/symbol_addrs_<mod>.txt"""
    if mod not in cache:
        out = []
        p = os.path.join(ROOT, "config", "symbol_addrs_%s.txt" % mod)
        for line in (open(p) if os.path.exists(p) else ()):
            m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);.*type:func.*size:0x([0-9A-Fa-f]+)", line)
            if m: out.append((int(m.group(2), 16), int(m.group(3), 16), m.group(1)))
        cache[mod] = sorted(set(out))
    return cache[mod]


def pal_bytes(mod, a, s, cache={}):
    """the PAL bytes of a function, from the module's split config (its target file and vram)"""
    if mod not in cache:
        y = open(os.path.join(ROOT, "config", mod + ".yaml")).read()
        tp = re.search(r"target_path:\s*(\S+)", y).group(1)
        vram = int(re.search(r"vram:\s*(0x[0-9A-Fa-f]+)", y).group(1), 16)
        b = open(os.path.join(ROOT, tp), "rb").read()
        if b[:8] == b"PS-X EXE": b = b[0x800:]
        cache[mod] = (b, vram)
    b, vram = cache[mod]
    return b[a - vram:a - vram + s]


def main():
    """Fills the gaps in the list of functions found."""
    src, dst = sys.argv[1], sys.argv[2]
    rows = list(csv.DictReader(open(src)))
    n0 = len(rows)
    added = 0
    allowed = target_modules(sys.argv[sys.argv.index("--version") + 1]) if "--version" in sys.argv else {}
    vranges = version_ranges(sys.argv[sys.argv.index("--version") + 1]) if "--version" in sys.argv else {}
    repaired = []
    for target in sorted(set(r["target"] for r in rows)) if allowed else ():
        ok = allowed.get(os.path.basename(target))
        if ok is None: continue
        b = open(target, "rb").read()
        if b[:8] == b"PS-X EXE": b = b[0x800:]
        good = sorted((int(r["offset"], 16), r) for r in rows if r["target"] == target and r["module"] in ok)
        for r in [r for r in rows if r["target"] == target and r["module"] not in ok]:
            # a row of another program's module (xmatch pairs a short overlay thunk with MAIN0's DecDCTout, CdFlush...):
            # the function of this program's module between the neighbours, at the same shift, with the same words
            o, s = int(r["offset"], 16), int(r["size"])
            prev = [g for g in good if g[0] < o]; nxt = [g for g in good if g[0] > o]
            new = None
            for side in (prev[-1:] + nxt[:1]):
                go, gr = side
                if new: break
                d = go - int(gr["pal_addr"], 16)
                for a, sz, name in pal_syms(gr["module"]):
                    if a + d == o and sz == s:
                        fb = pal_bytes(gr["module"], a, sz)
                        if [mask(w) for w in words(b[o:o + s])] == [mask(w) for w in words(fb)]:
                            new = dict(r, module=gr["module"], name=name, pal_addr="0x%08X" % a,
                                       identical=str(int(b[o:o + s] == fb)))
                        break
            if new:      # (none: a function another overlay's C really has, e.g. x001's pushCat2ObjectOutOfCat4Type0A in X003)
                rows[rows.index(r)] = new
                repaired.append((r, new))
    rows = [r for r in rows if r["module"]]
    n0 = len(rows)
    for r, new in repaired:
        print("repaired %s +0x%s %s %s -> %s" % (os.path.basename(r["target"]), r["offset"][2:], r["module"], r["name"],
                                                 "%s %s" % (new["module"], new["name"]) if new else "(dropped)"))
    for target in sorted(set(r["target"] for r in rows)):
        b = open(target, "rb").read()
        if b[:8] == b"PS-X EXE": b = b[0x800:]
        mine = [r for r in rows if r["target"] == target]
        cov = bytearray(len(b))
        for r in mine:
            o = int(r["offset"], 16); cov[o:o + int(r["size"])] = b"\1" * int(r["size"])
        for o, s in vranges.get(os.path.basename(target), ()):     # the version's own files (`// VERSION` lines)
            cov[o:o + s] = b"\1" * s
        for mod in sorted(set(r["module"] for r in mine)):
            # only the PAL module(s) of this program: xmatch also pairs short overlay functions with MAIN0 ones
            # (func_80022154), and a fill between two such rows put MAIN0's DecDCTout into X004
            ok = allowed.get(os.path.basename(target))
            if ok is not None and mod not in ok: continue
            placed = {int(r["pal_addr"], 16): int(r["offset"], 16) for r in mine if r["module"] == mod}
            syms = pal_syms(mod)
            keys = sorted(placed)
            for a, s, name in syms:
                if a in placed or s < 4: continue
                prev = [k for k in keys if k < a]; nxt = [k for k in keys if k > a]
                if not prev or not nxt: continue
                p, n = prev[-1], nxt[0]
                dp, dn = placed[p] - p, placed[n] - n
                for d in sorted({dp, dn}):
                    o = a + d
                    if o < 0 or o + s > len(b) or any(cov[o:o + s]): continue
                    fb = pal_bytes(mod, a, s)
                    if len(fb) != s: continue
                    if [mask(w) for w in words(b[o:o + s])] != [mask(w) for w in words(fb)]: continue
                    cov[o:o + s] = b"\1" * s
                    rows.append({"target": target, "offset": "0x%X" % o, "module": mod, "name": name,
                                 "pal_addr": "0x%08X" % a, "size": str(s), "identical": str(int(b[o:o + s] == fb))})
                    added += 1
                    break
    with open(dst, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["target", "offset", "module", "name", "pal_addr", "size", "identical"])
        w.writeheader(); w.writerows(rows)
    print("%s: %d rows, %d added between matched neighbours" % (dst, len(rows), added))
    if "--version" in sys.argv:
        add_syms(sys.argv[sys.argv.index("--version") + 1], rows[n0:] + [n for _, n in repaired if n],
                 [r for r, n in repaired])


def version_ranges(ver):
    """{target file name: [(offset, size)]} of the functions the version builds from its own `// VERSION` files"""
    from versions import VERSIONS, canon
    import units as UM
    ver = canon(ver)
    progs = {prog: (os.path.basename(f), vram) for prog, (_, f, vram, start) in VERSIONS[ver]["progs"].items()}
    out = {}
    for (prog, a), (path, size) in UM.version_lines(VERSIONS[ver]["serial"]).items():
        if prog in progs and size:
            out.setdefault(progs[prog][0], []).append((a - progs[prog][1], size))
    return out


def target_modules(ver):
    """{target file name: set of PAL modules its functions come from} (an area overlay also holds X000's shared part)"""
    from versions import VERSIONS, canon, pal_prog
    ver = canon(ver)
    out = {}
    for prog, (_, f, vram, start) in VERSIONS[ver]["progs"].items():
        m = pal_prog(ver, prog)
        out.setdefault(os.path.basename(f), set()).update({m, "x000"} if m.startswith("x0") else {m})
    return out


def add_syms(ver, new, wrong=()):
    """Adds the new functions to the symbol files."""
    from versions import VERSIONS, canon
    ver = canon(ver)
    targets = {f: (prog, vram, start) for prog, (_, f, vram, start) in VERSIONS[ver]["progs"].items()}
    per = {}
    for r in new:
        base = os.path.basename(r["target"])
        if base not in targets: continue
        prog, vram, start = targets[base]
        if int(r["offset"], 16) < start: continue
        per.setdefault(prog, []).append((vram + int(r["offset"], 16), r))
    bad = {}                       # the lines of the repaired rows (another module's name): replaced
    for r in wrong:
        base = os.path.basename(r["target"])
        if base in targets:
            prog, vram, start = targets[base]
            bad.setdefault(prog, set()).add(vram + int(r["offset"], 16))
    for prog in bad: per.setdefault(prog, [])
    for prog, items in sorted(per.items()):
        p = os.path.join(ROOT, "config", ver, "symbol_addrs_%s.txt" % prog)
        lines = open(p).read().splitlines() if os.path.exists(p) else []
        # tools/jp_globals.py's block stays last, untouched (it rewrites from its BEGIN line to the end of the file)
        blk = next((i for i, l in enumerate(lines) if l.startswith("// BEGIN jp_globals")), len(lines))
        lines, tail = lines[:blk], lines[blk:]
        def at(l):
            """Address of a symbol line."""
            m = re.match(r"\s*\w+\s*=\s*0x([0-9A-Fa-f]+);", l)
            return int(m.group(1), 16) if m else None
        lines = [l for l in lines if at(l) not in bad.get(prog, ())]
        have = set(); names = set()
        for l in lines:
            m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);", l)
            if m: have.add(int(m.group(2), 16)); names.add(m.group(1))
        n_add = 0
        for a, r in items:
            if a in have: continue
            n = "func_%08X_%s" % (a, ver) if re.fullmatch(r"(func|FUN)_[0-9A-Fa-f]{8}", r["name"]) else r["name"]
            while n in names: n += "_"
            names.add(n); have.add(a)
            lines.append("%s = 0x%08X; // type:func size:0x%X  PAL %s %s%s" % (n, a, int(r["size"]), r["module"], r["pal_addr"],
                                                                         " identical" if r["identical"] == "1" else ""))
            n_add += 1
        def key(l):
            """Address of a symbol line, or -1, for sorting."""
            m = re.match(r"\s*\w+\s*=\s*0x([0-9A-Fa-f]+);", l)
            return int(m.group(1), 16) if m else -1
        open(p, "w").write("\n".join(sorted(lines, key=key) + tail) + "\n")
        print(p, "+%d" % n_add)


if __name__ == "__main__":
    main()
