#!/usr/bin/env python3
"""Functions of the PAL disc that nothing calls: rewrites docs/unused/tables/functions.json (names, addresses, sizes, comments).

Every function of MAIN0, the area overlays (X0nn) and the system overlays is known from the sources (`// FUNC` headers) and
notes/functions_*.csv.  A reference is a jal / j, a 32-bit pointer in the data, or a lui + addiu / ori / load / store pair.
Starting from the entry points and from every function the data points at, whatever cannot be reached is unused.  A name counts
only when every copy of it is unused (the player library is linked into each overlay).  Limit: an address computed at run time
from pieces is invisible to this scan, so "unused" means "no static reference".

  python3 tools/unused_functions.py            needs the PAL disc in game/disc/fs"""
import collections
import csv
import glob
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FS = os.path.join(ROOT, "game", "disc", "fs")
OUT = os.path.join(ROOT, "docs", "unused", "tables", "functions.json")
BASE = 0x800E8028
HEAD = re.compile(r"^// FUNC ([0-9a-fA-F]{8}) (\d+) (\S+)", re.M)
ENTRY_NAMES = ("main", "start", "__main", "_start", "bootStartupTask")
VERSIONS = re.compile(r"_(slps|scus|beta|slpm|pcpx|sces)\w+$")

# functions whose source comment does not say it
NOTES = {
    "applyTableVelocityXY": "Moves an object by a row (x, y speed) of a table chosen by its own counter.",
    "setObjectAltSpeedPolar": "Sets the object's second speed pair from an angle and a length.",
    "applyObjectSpeedX": "Adds the object's horizontal speed to its position.",
    "applyObjectAltSpeedX": "Adds the object's second horizontal speed to its position.",
    "resetAnimTimer": "Puts the object's animation counter back to its starting value.",
    "enqueueCdRead": "Adds a file to the queue of CD reads.",
    "func_80038184": "Script operation that stores a value: reads its operands from the script (a constant or another script variable) and writes them to a variable.",
    "_spu_FsetPCR": "Psy-Q libspu: sets the pitch of a sound processor voice (role from its name).",
}


def functions():
    """{unit: {address: (size, name, source path)}}; a finished source wins over a work-in-progress copy and over the CSV lists."""
    fn = {}
    paths = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c"), recursive=True), key=lambda p: ("/wip/" in p, p))
    for p in paths:
        m = HEAD.search(open(p, encoding="utf-8", errors="replace").read(600))
        if m:
            fn.setdefault(m[3], {}).setdefault(int(m[1], 16), (int(m[2]), os.path.basename(p)[:-2], os.path.relpath(p, ROOT)))
    for f in glob.glob(os.path.join(ROOT, "notes", "functions_*.csv")):
        unit = os.path.basename(f)[10:-4].upper()
        for r in csv.DictReader(open(f)):
            a = int(r["address"], 16)
            if a < 0x80010000 or (unit == "MAIN0" and a >= 0x80098000):
                continue
            F = fn.setdefault(unit, {})
            if a not in F and not any(b < a < b + F[b][0] for b in F if abs(b - a) < 20000):
                F[a] = (int(r["size"] or 0), r["name"], "")
    return fn


def image(unit):
    """(load address, bytes) of a program file."""
    if unit == "MAIN0":
        d = open(os.path.join(FS, "EXE", "MAIN0.EXE"), "rb").read()
        return struct.unpack_from("<I", d, 0x18)[0], d[0x800:]
    p = os.path.join(FS, "SYSTEM", unit + ".BIN")
    if not os.path.exists(p):
        p = glob.glob(os.path.join(FS, "AREA*", unit + ".BIN"))[0]
    return BASE, open(p, "rb").read()


def scan(fn):
    """(references of each function, functions the data or unknown code points at)."""
    refs, roots = {}, set()
    overlays = [u for u in fn if u != "MAIN0"]

    def resolve(unit, t):
        """Functions that live at address t as seen from a unit."""
        if t in fn[unit]:
            return [(unit, t)]
        if unit == "MAIN0":
            return [(o, t) for o in overlays if t in fn[o]]
        return [("MAIN0", t)] if t in fn["MAIN0"] else []
    for unit in fn:
        base, d = image(unit)
        n = len(d) // 4
        w = struct.unpack("<%dI" % n, d[:n * 4])
        known = bytearray(n)
        for a, (size, _, _) in fn[unit].items():
            i0, i1 = (a - base) // 4, min(n, (a - base + size) // 4)
            S, hi = refs.setdefault((unit, a), set()), {}
            if i0 < 0:
                continue
            for i in range(i0, i1):
                known[i] = 1
                x = w[i]
                op, imm = x >> 26, x & 0xFFFF
                if op in (2, 3):
                    S.update(resolve(unit, (base + 4 * i & 0xF0000000) | (x & 0x3FFFFFF) << 2))
                elif op == 15:
                    hi[x >> 16 & 31] = imm << 16
                elif (op in (9, 13) or op >= 32) and x >> 21 & 31 in hi:
                    h = hi[x >> 21 & 31]
                    S.update(resolve(unit, h | imm if op == 13 else h + (imm - 0x10000 if imm & 0x8000 else imm) & 0xFFFFFFFF))
        for i in range(n):
            if known[i]:
                continue
            if 0x80010000 <= w[i] < 0x80200000:
                roots.update(resolve(unit, w[i]))
            if w[i] >> 26 == 3:
                roots.update(resolve(unit, (base + 4 * i & 0xF0000000) | (w[i] & 0x3FFFFFF) << 2))
        if unit != "MAIN0":
            roots.add((unit, min(fn[unit])))
    d = open(os.path.join(FS, "EXE", "MAIN0.EXE"), "rb").read()
    roots.add(("MAIN0", struct.unpack_from("<I", d, 0x10)[0]))
    roots.update(("MAIN0", a) for a, v in fn["MAIN0"].items() if v[1] in ENTRY_NAMES)
    return refs, roots


def comment(name, path):
    """The comment above the function in its source, as one line."""
    if name in NOTES:
        return NOTES[name]
    if not path:
        return ""
    t = open(os.path.join(ROOT, path), encoding="utf-8", errors="replace").read()
    block = r"/\*((?:[^*]|\*(?!/))*)\*/\s*\n(?:[A-Za-z_][^\n;{]*"
    m = list(re.finditer(block + r"\b%s\s*\()" % re.escape(VERSIONS.sub("", name)), t)) or list(re.finditer(block + r"\()", t))[:1]
    if not m:
        return ""
    s = " ".join(re.sub(r"(?m)^\s*\*+ ?", "", m[-1][1]).split())
    if "@brief" in s:
        s = s.split("@brief", 1)[1].strip()
        s = re.split(r" (?=[A-Z][a-z]+s? |@)", s, maxsplit=1)[0]
    return s


def group(name, unit, note):
    """Section of the page a function belongs to."""
    if "Psy-Q" in note or note.startswith(("BIOS call", "Compiler runtime", "C library", "Library function")) or name.startswith("psyq_"):
        return "library"
    if unit == "MAIN0" and re.match(r"(Set|Get|Dump|Draw|Cd|Ss|_Ss|Spu|_spu|Dec|Load|Store|Read|Add|Cat|Term|Margin|Next|Is[A-Z]|Open|Move|Clear|Reset|Marge)[A-Z]", name) \
            and not re.search(r"Object|Player|Task|Area|Camera", name):
        return "library"
    if re.match(r"stub|.*[Tt]hunk$", name) or note.startswith(("Does nothing", "Empty")):
        return "stub"
    if re.match(r"topdownA(11|16|17|18)|npcSet0[C-F]|npcSet10", name) or re.search(r"Stonetown|Lumberjack Town|Iron Town", note):
        return "civilization"
    if name.startswith(("scriptOp", "scriptR", "scriptL", "runScript", "opNop", "script", "func_80038184")):
        return "script"
    if unit in ("I0NFO", "I0NFO2", "I0NFO3"):
        return "topdown"
    if unit.startswith("D0SPSUB") or unit in ("G0OVER", "O0PTSUB0"):
        return "menu"
    if re.match(r"(player|weapon|setPlayer|isPlayer)", name):
        return "player"
    if unit == "MAIN0":
        return "engine"
    if unit == "X000" and re.match(r"(obj|object|anim|set|copy|event|check|get|clear|reset|init)", name):
        return "player"
    return "area"


def main():
    """Scans the disc and writes the list."""
    if not os.path.isdir(FS):
        sys.exit("game/disc/fs not found: extract your own PAL disc first (README.md)")
    fn = functions()
    refs, todo = scan(fn)
    todo, live = list(todo), set()
    while todo:
        x = todo.pop()
        if x not in live:
            live.add(x)
            todo += refs.get(x, ())
    callers = collections.defaultdict(set)
    for s, targets in refs.items():
        for t in targets:
            if t != s:
                callers[t].add(fn[s[0]][s[1]][1])
    names = collections.defaultdict(list)
    for unit in fn:
        for a in fn[unit]:
            names[fn[unit][a][1]].append((unit, a))
    out = []
    for name, where in names.items():
        if any(x in live for x in where):
            continue
        where.sort(key=lambda x: (x[0] != "MAIN0", x))
        size, _, src = fn[where[0][0]][where[0][1]]
        note = comment(name, src)
        out.append(dict(name=name, group=group(name, where[0][0], note), size=size, src=src, note=note,
                        at=[[u, "%08X" % a] for u, a in where], callers=sorted({c for x in where for c in callers[x]})))
    out.sort(key=lambda f: (f["at"][0][0] != "MAIN0", f["at"][0]))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as fh:
        fh.write("[\n" + ",\n".join(json.dumps(f) for f in out) + "\n]\n")
    print("%d functions, %d copies, %d bytes; without a comment: %d" % (len(out), sum(len(f["at"]) for f in out),
          sum(fn[u][int(a, 16)][0] for f in out for u, a in f["at"]), sum(not f["note"] for f in out)))
    print(dict(collections.Counter(f["group"] for f in out)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
