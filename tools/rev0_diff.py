#!/usr/bin/env python3
"""Code and text differences between PAL Rev 0 (game_rev0/fs, tools/disc_fetch.sh REV0) and the retail Rev 1 the
decomp is built on (game/, game/disc/fs). Reads only; prints. The findings are written up in docs/REV0_DIFF.md.

  python3 -I tools/rev0_diff.py funcs            every Rev 1 function whose code is not in Rev 0 (MAIN0, MAIN1..8,
                                                 the SYSTEM overlays and the area overlays of every language)
  python3 -I tools/rev0_diff.py diff MOD NAME    instruction diff of one function (MOD = main0, x000.., i0nfo..)
  python3 -I tools/rev0_diff.py text             dialogues that differ in the WFM text files (glyph-only changes,
                                                 the Steam LRG button redraws, are left out)

How functions are paired: each Rev 1 function of config/symbol_addrs_<mod>.txt is turned into a masked word sequence
(xmatch's mask: j/jal targets, lui immediates and non-$sp load/store/addiu/ori offsets zeroed) and looked for in the
Rev 0 file near the address the previous match predicts. A function that is not found is a real code difference; a
found one whose bytes differ only moved (relocation). The region of Rev 0 between the two found neighbours is the
Rev 0 counterpart used by `diff`.
"""
import os, re, struct, sys, difflib, collections

R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
G1, G1FS, G0 = os.path.join(R, "game"), os.path.join(R, "game", "disc", "fs"), os.path.join(R, "game_rev0", "fs")
OVL1, OVL0 = 0x800E8028, 0x800E7B28   # overlay base, Rev 1 / Rev 0
SYSOVL = ["d0spsub", "d0spsub2", "d0spsub3", "g0over", "i0nfo", "i0nfo2", "i0nfo3", "o0ptsub0"]
MEMOPS = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2a, 0x2b, 0x2e, 0x32, 0x3a}


def mask(w):
    """Leaves out the part of an instruction that the linker fills in."""
    op = w >> 26
    if op in (2, 3):
        return op << 26
    if op == 0x0F:
        return w & 0xFFFF0000
    if (op in MEMOPS or op in (8, 9, 0x0D)) and ((w >> 21) & 31) != 29:
        return w & 0xFFFF0000
    return w


def masked(b):
    """Instructions of a program without those parts."""
    n = len(b) // 4
    return [mask(w) for w in struct.unpack("<%dI" % n, b[:n * 4])]


def syms(mod, funcs_only=True):
    """Symbols of a program."""
    out = []
    for line in open(os.path.join(R, "config", "symbol_addrs_%s.txt" % mod)):
        m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);.*type:func.*size:0x([0-9A-Fa-f]+)", line)
        if m:
            out.append((int(m.group(2), 16), m.group(1), int(m.group(3), 16)))
    return sorted(set(out))


def names(paths):
    """Names by address."""
    d = {}
    for p in paths:
        if os.path.exists(p):
            for line in open(p):
                m = re.match(r"\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+);", line)
                if m:
                    d.setdefault(int(m.group(2), 16), m.group(1))
    return d


def exe(p):
    """Contents of an executable, without its header."""
    return open(p, "rb").read()[0x800:]


def align(mod, b0, base0, b1, base1, lo=0):
    """[(rev1 addr, name, size, rev0 addr or None, 'identical'|'reloc'|'DIFF', rev0 region)]"""
    m0, m1 = masked(b0), masked(b1)
    res, delta = [], base0 - base1
    for a, n, sz in syms(mod):
        if a < lo:
            continue
        i1, k = (a - base1) // 4, sz // 4
        if i1 < 0 or i1 + k > len(m1):
            continue
        pat, found = m1[i1:i1 + k], None
        for d in [delta] + [delta + s * 4 for r in range(1, 4096) for s in (r, -r)]:
            i0 = (a + d - base0) // 4
            if 0 <= i0 and i0 + k <= len(m0) and m0[i0:i0 + k] == pat:
                found = d
                break
        if found is None:
            res.append([a, n, sz, None, "DIFF", None])
            continue
        delta = found
        o0 = a + delta - base0
        res.append([a, n, sz, a + delta, "identical" if b0[o0:o0 + sz] == b1[i1 * 4:i1 * 4 + sz] else "reloc", None])
    for i, x in enumerate(res):   # Rev 0 region of a DIFF: from the end of the previous match to the next match
        if x[4] == "DIFF":
            p = next((y for y in reversed(res[:i]) if y[3]), None)
            q = next((y for y in res[i + 1:] if y[3]), None)
            x[5] = (p[3] + p[2] if p else None, q[3] if q else None)
    return res


def area_files():
    """Overlays of the areas in both revisions."""
    for f in sorted(os.listdir(os.path.join(R, "config"))):
        m = re.fullmatch(r"x0(\d\d)\.yaml", f)
        if m:
            yield "x0" + m.group(1), m.group(1)


def programs():
    """(label, module, rev0 bytes, rev0 base, rev1 bytes, rev1 base, lo): every program pair of the two discs."""
    ref = exe(os.path.join(G1, "MAIN0.EXE"))
    for n in range(9):   # MAINn (language n) against Rev 1 MAIN0's symbols, Rev 1 MAINn too (language-only differences)
        yield "MAIN%d" % n, "main0", exe(os.path.join(G0, "EXE", "MAIN%d.EXE" % n)), exe(os.path.join(G1, "MAIN%d.EXE" % n)), ref
    for mod in SYSOVL:
        for l in range(9):
            f = "SYSTEM/" + mod.upper().replace("0", str(l), 1) + ".BIN"
            yield f, mod, open(os.path.join(G0, f), "rb").read(), open(os.path.join(G1FS, f), "rb").read(), \
                open(os.path.join(G1FS, "SYSTEM", mod.upper() + ".BIN"), "rb").read()
    for mod, nn in area_files():
        for l in range(9):
            f = "AREA%s/X%d%s.BIN" % (nn, l, nn)
            if os.path.exists(os.path.join(G0, f)) and os.path.exists(os.path.join(G1FS, f)):
                yield f, mod, open(os.path.join(G0, f), "rb").read(), open(os.path.join(G1FS, f), "rb").read(), \
                    open(os.path.join(G1FS, "AREA%s" % nn, "X0%s.BIN" % nn), "rb").read()


def cmd_funcs():
    """Command "funcs": lists the functions that changed."""
    for label, mod, b0, b1n, ref in programs():
        base = 0x80010000 if mod == "main0" else OVL1
        base0 = 0x80010000 if mod == "main0" else OVL0
        lo = 0x80115000 if mod.startswith("x0") and mod != "x000" else 0   # X000's shared part is checked once
        d0 = {x[1] for x in align(mod, b0, base0, ref, base, lo) if x[4] == "DIFF"}
        d1 = {x[1] for x in align(mod, b1n, base, ref, base, lo) if x[4] == "DIFF"}
        rev = sorted(d0 - d1)
        if rev or d1 - d0:
            print("%-22s Rev 0 only: %s%s" % (label, ", ".join(rev),
                                              ("   (Rev 1 only: %s)" % ", ".join(sorted(d1 - d0))) if d1 - d0 else ""))


def module_files(mod):
    """Contents of a program in both revisions."""
    if mod == "main0":
        return exe(os.path.join(G0, "EXE", "MAIN0.EXE")), 0x80010000, exe(os.path.join(G1, "MAIN0.EXE")), 0x80010000
    if mod.startswith("x0"):
        nn = mod[2:]
        return (open(os.path.join(G0, "AREA%s/X0%s.BIN" % (nn, nn)), "rb").read(), OVL0,
                open(os.path.join(G1FS, "AREA%s/X0%s.BIN" % (nn, nn)), "rb").read(), OVL1)
    return (open(os.path.join(G0, "SYSTEM", mod.upper() + ".BIN"), "rb").read(), OVL0,
            open(os.path.join(G1FS, "SYSTEM", mod.upper() + ".BIN"), "rb").read(), OVL1)


def disasm(b, base, a, s, nm):
    """Text of a function's instructions."""
    import rabbitizer
    out, hi = [], {}
    for i in range(s // 4):
        pc = a + i * 4
        w = struct.unpack_from("<I", b, pc - base)[0]
        ins = rabbitizer.Instruction(w, vram=pc)
        t = re.sub(r"\s+", " ", ins.disassemble())
        op = ins.getOpcodeName()
        if ins.isJumpWithAddress():
            tg = ins.getInstrIndexAsVram()
            t = "%s %s" % (op, nm.get(tg, "%08X" % tg))
        elif ins.isBranch():
            t = re.sub(r"\. \+ 4 \+ \(.*\)$", "L%+d" % (ins.getBranchOffset() // 4), t)
        if op == "lui":
            hi[ins.rt] = ins.getProcessedImmediate() << 16
        elif op in ("addiu", "lw", "sw", "lh", "lhu", "sh", "lb", "lbu", "sb") and ins.rs in hi:
            full = (hi[ins.rs] + ins.getProcessedImmediate()) & 0xFFFFFFFF
            if full >= 0x80000000:
                t += "   ; =%s" % nm.get(full, "%08X" % full)
        out.append(t)
    return out


def cmd_diff(mod, name):
    """Command "diff": compares a function."""
    b0, base0, b1, base1 = module_files(mod)
    lo = 0x80115000 if mod.startswith("x0") and mod != "x000" else 0
    res = align(mod, b0, base0, b1, base1, lo)
    hit = [x for x in res if x[1] == name]
    if not hit:
        sys.exit("%s not in config/symbol_addrs_%s.txt" % (name, mod))
    a, n, sz, a0, st, reg = hit[0]
    if st != "DIFF":
        print("%s: %s (Rev 0 0x%08X)" % (name, st, a0))
        return
    s0, e0 = reg
    if e0 is None:
        e0 = s0 + sz
    r0mod = {"main0": "sces01331r0"}.get(mod, re.sub(r"^x0(\d\d)$", r"x\1", mod))
    n0 = names([os.path.join(R, "config", "sces01331r0", "symbol_addrs_%s.txt" % m) for m in ("sces01331r0", r0mod, "x00")])
    n1 = names([os.path.join(R, "config", "symbol_addrs_%s.txt" % m) for m in ("main0", mod)])
    print("Rev 0 0x%08X..0x%08X (%d bytes; the region between the matched neighbours), Rev 1 0x%08X (%d bytes)"
          % (s0, e0, e0 - s0, a, sz))
    for line in difflib.unified_diff(disasm(b0, base0, s0, e0 - s0, n0), disasm(b1, base1, a, sz, n1), "rev0", "rev1",
                                     n=2, lineterm=""):
        print(line)


def cmd_text():
    """Command "text": compares the texts."""
    sys.path.insert(0, os.path.join(R, "tools"))
    import wfm_py
    norm = lambda s: re.sub(r"\{G:\d+\}|[\u2715\u25b3\u25a1\u25cb]", "#", s)   # button glyphs (LRG redraws)
    seen = collections.OrderedDict()
    for d, _, fs in sorted(os.walk(G0)):
        for f in sorted(fs):
            if not f.endswith(".WFM"):
                continue
            rel = os.path.relpath(os.path.join(d, f), G0)
            a, b = open(os.path.join(G0, rel), "rb").read(), open(os.path.join(G1FS, rel), "rb").read()
            if a == b:
                continue
            wa, wb = wfm_py.decode(a), wfm_py.decode(b)
            ta = [wfm_py.words_to_text(wa, x.words, x.font).replace("\n", "|") for x in wa.dialogues]
            tb = [wfm_py.words_to_text(wb, x.words, x.font).replace("\n", "|") for x in wb.dialogues]
            if len(ta) != len(tb):
                seen.setdefault(("count", f, len(ta), len(tb)), []).append(rel.split("/")[0])
            for i, (x, y) in enumerate(zip(ta, tb)):
                if norm(x) != norm(y):
                    seen.setdefault((f[-5], f[:4], i, x, y), []).append(rel.split("/")[0])
    for k, where in seen.items():
        if k[0] == "count":
            print("%s: %d dialogues in Rev 0, %d in Rev 1 (%s)" % (k[1], k[2], k[3], ", ".join(where)))
        else:
            print("[%s %s #%d] %s\n   - %s\n   + %s" % (k[0], k[1], k[2], ", ".join(where), k[3], k[4]))


if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] not in ("funcs", "diff", "text"):
        sys.exit(__doc__)
    {"funcs": lambda: cmd_funcs(), "diff": lambda: cmd_diff(sys.argv[2], sys.argv[3]),
     "text": lambda: cmd_text()}[sys.argv[1]]()
