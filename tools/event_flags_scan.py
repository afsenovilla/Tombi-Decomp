#!/usr/bin/env python3
"""Every place of the PAL disc that starts, completes, writes or reads an event number (SCRIPT_FLAGS, 0x8009CDA4 + number).

  python3 tools/event_flags_scan.py            all numbers, one line each, then the places whose number is not a constant
  python3 tools/event_flags_scan.py 48 66      only these numbers
  python3 tools/event_flags_scan.py --disc usa (or jp, beta) [numbers]    the same search on another disc (tools/disc_fetch.sh)
Needs game/disc/fs.  Looks at the English program files: calls to the four event routines with the number followed back through the registers,
loads, stores and address constants inside the table, pointers to it in the data, and the event and flag operations of the scene scripts,
and the tables of the places that take the number from data (TABLES, item conditions)."""
import glob
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import unused_functions as U    # noqa: E402
import wss    # noqa: E402

FLAGS, COUNT = 0x8009CDA4, 200
CALLS = {0x8005A7A0: "award", 0x8005A8A8: "start", 0x8005A9A4: "complete", 0x8005AA60: "read"}
# other discs: folder, executable, load address of the overlays, SCRIPT_FLAGS, the four event routines
DISCS = {
    "usa": ("game_usa/fs", "SCUS_942.36", 0x800E7388, 0x8009C10C, (0x8001E118, 0x8001E220, 0x8001E31C, 0x8001E3D8)),
    "beta": ("game_beta980203/fs", "SLPS_011.44", 0x800EDAA8, 0x800A2884, (0x8001D87C, 0x8001D984, 0x8001DA80, 0x8001DB3C)),
    "jp": ("game_jp", "SLPS_011.44", 0x800E9AF8, 0x8009E94C, (0x8001C784, 0x8001C88C, 0x8001C988, 0x8001CA3C)),
}
# lists of {operation, number} steps of the scenes: program, address of the table of lists, how many, {operation: what it does}
TABLES = [("X000", 0x801396A0, 8, {9: "start", 10: "complete"}), ("X002", 0x8011C8E8, 3, {7: "start", 8: "complete"}),
          ("X004", 0x80131370, 6, {8: "start", 9: "complete", 10: "complete"}), ("X006", 0x8012037C, 7, {9: "start", 11: "complete"}),
          ("X013", 0x801181FC, 1, {6: "start", 7: "complete"})]
LOADS = {0x20: "lb", 0x21: "lh", 0x23: "lw", 0x24: "lbu", 0x25: "lhu"}
STORES = {0x28: "sb", 0x29: "sh", 0x2B: "sw"}


def lo(w):
    """Signed 16-bit immediate of an instruction."""
    return (w & 0xFFFF) - (0x10000 if w & 0x8000 else 0)


def step(R, w):
    """State after one instruction.  R maps a register to the set of constants it may hold; a register that is not in R is unknown."""
    op, rs, rt, rd, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31, w & 0xFFFF
    out, val = None, None
    if op == 15:
        out, val = rt, {imm << 16}
    elif op in (8, 9):
        out, val = rt, {(x + lo(w)) & 0xFFFFFFFF for x in R[rs]} if rs in R else None
    elif op == 13:
        out, val = rt, {x | imm for x in R[rs]} if rs in R else None
    elif op == 0:
        fn = w & 63
        if fn in (0x21, 0x25):
            out, val = rd, {(x + y) & 0xFFFFFFFF for x in R[rs] for y in R[rt]} if rs in R and rt in R else None
        elif fn not in (8, 0x18, 0x19, 0x1A, 0x1B, 0x11, 0x13):
            out = rd
    elif 8 <= op < 16 or 0x20 <= op < 0x28 or op in (16, 18):
        out = rt
    if not out:
        return R
    R = dict(R)
    if val and len(val) <= 64:
        R[out] = frozenset(val)
    else:
        R.pop(out, None)
    return R


def after_call(R):
    """State after a call: only the registers that a function must keep."""
    return {r: v for r, v in R.items() if r == 0 or 16 <= r < 24 or r in (28, 29, 30)}


def flow(words):
    """State before every instruction of one function, following its branches (jump tables lead to every block nothing else leads to)."""
    n, state, todo = len(words), [None] * len(words), [0]
    state[0] = {0: frozenset([0])}
    targets, tables = set(), []
    for i, w in enumerate(words):
        if w >> 26 in (1, 4, 5, 6, 7):
            targets.add(i + 1 + lo(w))
        if w & 0xFC00003F == 8 and w >> 21 & 31 != 31:
            tables.append(i)
    heads = [i + 2 for i, w in enumerate(words) if (w & 0xFC00003F == 8 or w >> 26 == 2 or w & 0xFFFF0000 == 0x10000000) and i + 2 < n and i + 2 not in targets]

    def join(j, R):
        """Adds a state to a place and queues it if that changed something."""
        if not 0 <= j < n:
            return
        old = state[j]
        if old is None:
            state[j] = R
        else:
            m = {r: old[r] | R[r] for r in old if r in R and len(old[r] | R[r]) <= 64}
            if m == old:
                return
            state[j] = m
        todo.append(j)
    while todo:
        i = todo.pop()
        w, R = words[i], state[i]
        op = w >> 26
        jump = op in (1, 2, 3, 4, 5, 6, 7) or w & 0xFC00003E == 8
        if not jump:
            join(i + 1, step(R, w))
            continue
        if i + 1 >= n:
            continue
        if state[i + 1] is None or i + 1 not in targets:
            state[i + 1] = R if state[i + 1] is None else {r: state[i + 1][r] | R[r] for r in state[i + 1] if r in R}
        D = step(R, words[i + 1])
        if op == 3 or w & 0xFC00003F == 9:
            join(i + 2, after_call(D))
        elif op == 2 or w & 0xFC00003F == 8:
            if i in tables:
                for h in heads:
                    join(h, D)
        else:
            join(i + 1 + lo(w), D)
            if w & 0xFFFF0000 != 0x10000000:
                join(i + 2, D)
    return state


def scan_code(unit, base, d, names):
    """[(numbers or None, kind, unit, address, function)] of one program file."""
    out, words = [], struct.unpack("<%dI" % (len(d) // 4), d[:len(d) // 4 * 4])
    calls = CALLS
    inside = [False] * len(words)
    for a in sorted(names):
        first, size = (a - base) // 4, names[a][0] // 4
        if first < 0 or first + size > len(words) or not size:
            continue
        code = words[first:first + size]
        inside[first:first + size] = [True] * size
        state = flow(code)
        for i, w in enumerate(code):
            R, op, at = state[i], w >> 26, a + 4 * i
            rs, rt = w >> 21 & 31, w >> 16 & 31
            if R is None:
                if FLAGS & 0xFFFF <= w & 0xFFFF < (FLAGS & 0xFFFF) + COUNT and (op in LOADS or op in STORES or op == 9):
                    out.append((None, "NOT FOLLOWED", unit, at, names[a][1]))
                continue
            if op in (2, 3) and (w & 0x3FFFFFF) << 2 | 0x80000000 in calls:
                Q = step(R, code[i + 1])
                out.append((Q.get(4), calls[(w & 0x3FFFFFF) << 2 | 0x80000000], unit, at, names[a][1]))
            elif op in LOADS or op in STORES or op == 9 and rs and rs != 29:
                kind = "address" if op == 9 else "read" if op in LOADS else "write"
                hit = {x + lo(w) - FLAGS for x in R.get(rs, ()) if 0 <= x + lo(w) - FLAGS < COUNT}
                if hit:
                    out.append((hit, kind, unit, at, names[a][1]))
                elif rs not in R and FLAGS & 0xFFFF <= w & 0xFFFF < (FLAGS & 0xFFFF) + COUNT:
                    out.append((None, "%s of table + %d" % (kind, (w & 0xFFFF) - (FLAGS & 0xFFFF)), unit, at, names[a][1]))
    for i, w in enumerate(words):
        if not inside[i] and FLAGS <= w < FLAGS + COUNT:
            out.append(({w - FLAGS}, "pointer", unit, base + 4 * i, "data"))
    return out


def scripts():
    """Event and flag operations of the scene scripts (tools/wss.py resolves their operands)."""
    out = []
    kinds = {"AwardEvent": "award", "ReadFlag": "read", "WriteFlag": "write"}
    for p in sorted(glob.glob(os.path.join(U.FS, "AREA15", "*.WSS"))):
        code = wss.info(p)[5]
        for off, name, args in wss.calls([code[o] for o in sorted(code)]):
            if name in kinds:
                out.append(({args[0]} if args and isinstance(args[0], int) else None, kinds[name], os.path.basename(p), off, "%s%s" % (name, tuple(args[:2]))))
    return out


def tables():
    """Numbers that the scenes, the boss rooms and the item conditions take from data."""
    out = []
    for unit, table, count, ops in TABLES:
        base, d = U.image(unit)
        lists = struct.unpack_from("<%dI" % count, d, table - base)
        for a in sorted(set(lists)):
            stop = min([x for x in lists if x > a] + [table])
            for at in range(a, stop, 4):
                op, n = struct.unpack_from("<hh", d, at - base)
                if op in ops:
                    out.append(({n}, ops[op], unit, at, "scene steps"))
    base, d = U.image("X014")
    out += [({n}, "complete", "X014", 0x801256A8 + 2 * i, "boss rooms") for i, n in enumerate(struct.unpack_from("<8h", d, 0x801256A8 - base))]
    base, d = U.image("D0SPSUB")
    for at in range(0x800FF028, 0x800FFB18, 8):     # {next, operation, comparison, number, value}; operation 9 looks at an event
        nxt, op, how, n, val = struct.unpack_from("<hBBhh", d, at - base)
        if op == 9:
            out.append(({n}, "read", "D0SPSUB", at, "item conditions"))
    return out


def other_disc(name):
    """The code of another disc: functions are cut at every return, because their list is not at hand."""
    global FLAGS, CALLS
    folder, exe, over, FLAGS, routines = DISCS[name]
    CALLS = dict(zip(routines, ("award", "start", "complete", "read")))
    root, rows = os.path.join(U.ROOT, folder), []
    files = [os.path.join(root, exe)] + sorted(glob.glob(os.path.join(root, "SYSTEM", "*.BIN")))
    for p in files:
        d, base = open(p, "rb").read(), over
        if d[:8] == b"PS-X EXE":
            base, d = struct.unpack_from("<I", d, 0x18)[0], d[0x800:]
        words = struct.unpack("<%dI" % (len(d) // 4), d[:len(d) // 4 * 4])
        cuts = [0] + [i + 2 for i, w in enumerate(words) if w == 0x03E00008] + [len(words)]
        names = {base + 4 * a: (4 * (b - a), "code") for a, b in zip(cuts, cuts[1:]) if 0 < b - a < 8000}
        rows += scan_code(os.path.basename(p), base, d, names)
    return rows


def main(argv):
    """Command line."""
    rows, fn = [], {}
    if argv[:1] == ["--disc"]:
        rows, argv = other_disc(argv[1]), argv[2:]
    else:
        fn, rows = U.functions(), scripts() + tables()
    for unit in sorted(fn):
        try:
            base, d = U.image(unit)
        except (IndexError, OSError):
            continue
        rows += scan_code(unit, base, d, fn[unit])
    want = [int(x) for x in argv] or range(COUNT)
    for n in want:
        r = [x for x in rows if x[0] and n in x[0]]
        print("%3d: %s" % (n, "; ".join("%s %s %s" % (k, u, "%s 0x%X" % (f, a) if a else f) for _, k, u, a, f in r) or "nothing"))
    print("\nnumber not constant:")
    for _, k, u, a, f in rows:
        if _ is None or not any(0 <= x < COUNT for x in _):
            print("  %s %s %s 0x%X" % (k, u, f, a))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
