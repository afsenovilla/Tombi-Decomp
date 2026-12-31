#!/usr/bin/env python3
"""Compiles src/*.c with the original GCC 2.7.2.SN.1 (Psy-Q, via DOSBox) and compares
the code with the game's byte for byte (masking relocations).

Each .c has in its first lines:
    // FUNC <addr_hex> <size> [MAIN0|X000|X001..X019]     (one function per file; overlays: src/x0nn/)
    // FLAGS -O2 -G0                            (optional)
    // CC gcc-2.8.1                             (optional: compiler other than the default gcc-2.7.2)
Usage:  tools/matchcheck.py [--mark] [--asm] [src/file.c ...]
  --mark  adds `// MATCHING <addr> <size>` to the ones that match (read by progress.py)
  --asm   leaves the generated assembly in build/<name>.s
`// CC <name>` selects the compiler of that file: here the CC1PSX of the same GCC version (CC1_BY_CC:
gcc-2.7.2 = Psy-Q 4.3, the default; gcc-2.8.1 = Psy-Q 4.4), in tools/ncheck.py old-gcc /opt/oldgcc/<name>-psx.
Environment: PSYQ_DIR (folder with CC1PSX.EXE, ASPSX.EXE, CPPPSX.EXE; default /opt/psyq/new)
             WORK (working folder for DOSBox; default /opt/psyq/w)
The SDK belongs to Sony: it is not committed to the repo.
"""
import os, re, shutil, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PSYQ = os.environ.get("PSYQ_DIR", "/opt/psyq/new")
WORK = os.environ.get("WORK", "/opt/psyq/w")
_aw = os.environ.get("ASPSX_WINE", "/opt/psyq/46/BIN/ASPSX.EXE")
# default: the Psy-Q 4.0 CC1PSX of tools/setup_psyq.sh (the public mkst/esa "4.3" CC1PSX does NOT reproduce the game:
# no stack frame in ObjGravityStep); /opt/psyq/cc43 is the older local copy of these notes, kept as a fallback
_cc = os.environ.get("CC1_WINE", "/opt/psyq/cc40/CC1PSX.EXE" if os.path.exists("/opt/psyq/cc40/CC1PSX.EXE")
                     else "/opt/psyq/cc43/CC1PSX.EXE")
CC1_WINE = _cc if (_cc != "0" and os.path.exists(_cc) and shutil.which("wine")) else None  # Win32 CC1PSX (Psy-Q 4.3+) via Wine instead of DOSBox
CC_DEFAULT = "gcc-2.7.2"  # the game's compiler; files with `// CC <other>` were built with a newer one
CC1_BY_CC = {"gcc-2.7.2": _cc, "gcc-2.8.1": os.environ.get("CC1_WINE_281", "/opt/psyq/cc44/CC1PSX.EXE")}
_np = os.environ.get("NATIVE_CPP", "/opt/oldgcc/gcc-2.7.2-psx/cpp")  # NATIVE_CPP=0: DOS CPPPSX as before
NATIVE_CPP = _np if (_np != "0" and os.path.exists(_np)) else None
ASPSX_WINE = _aw if (_aw != "0" and os.path.exists(_aw) and shutil.which("wine")) else None
GAME = os.path.join(ROOT, "game")
IMAGES = {"MAIN0": ("MAIN0.EXE", "exe"), "X000": ("AREA00/X000.BIN", "raw")}
RAW_BASE = {"X000": 0x800E8028}
# area overlays (notes/overlays.md): X0nn -> game/AREAnn/X0nn.BIN, all loaded at 0x800E8028; sources in src/x0nn/
OVERLAYS = ["X%03d" % n for n in (1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 13, 14, 16, 17, 18, 19)]
for _p in OVERLAYS:
    IMAGES[_p] = ("AREA%s/%s.BIN" % (_p[2:], _p), "raw")
    RAW_BASE[_p] = 0x800E8028
# SYSTEM code overlays (tools/sysovl.py): O0PTSUB0, D0SPSUB*, G0OVER, I0NFO* at 0x800E8028; sources in src/<prog lower>/
sys.path.insert(0, os.path.join(ROOT, "tools"))
import sysovl as _SO
for _p, (_path, _sha, _code) in _SO.SYSOVL.items():
    IMAGES[_p] = (_path, "raw")
    RAW_BASE[_p] = _SO.BASE
OVERLAYS = OVERLAYS + _SO.PROGS


def game_bytes(prog, addr, size):
    """Bytes of a function of the original game."""
    fn, kind = IMAGES[prog]
    d = open(os.path.join(GAME, fn), "rb").read()
    if kind == "exe":
        load = struct.unpack("<I", d[0x18:0x1C])[0]
        off = 0x800 + addr - load
    else:
        off = addr - RAW_BASE[prog]
    return d[off:off + size]


def parse_expr(d, i):
    """Skips an expression of a PSY-Q object file."""
    b = d[i]; i += 1
    if b == 0x00: return i + 4
    if b in (0x02, 0x04, 0x06, 0x08, 0x0C): return i + 2
    if b >= 0x20:  # prefix binary operator
        i = parse_expr(d, i)
        return parse_expr(d, i)
    raise ValueError("expr op %02x" % b)


def obj_text(path):
    """Returns (.text bytes, list of (offset, type)) from a PSY-Q OBJ."""
    d = open(path, "rb").read()
    assert d[:3] == b"LNK"
    i = 4; sect = None; names = {}; code = bytearray(); relocs = []; base = 0
    while i < len(d):
        t = d[i]; i += 1
        if t == 0x00: break
        elif t == 0x10:
            sid = struct.unpack("<H", d[i:i + 2])[0]; n = d[i + 5]
            names[sid] = d[i + 6:i + 6 + n].decode(); i += 6 + n
        elif t == 0x1C:
            n = d[i + 2]; i += 3 + n
        elif t == 0x06:
            sect = names.get(struct.unpack("<H", d[i:i + 2])[0]); i += 2
        elif t == 0x02:
            n = struct.unpack("<H", d[i:i + 2])[0]; i += 2
            if sect == ".text":
                base = len(code); code += d[i:i + n]
            i += n
        elif t == 0x0A:
            ty = d[i]; off = struct.unpack("<H", d[i + 1:i + 3])[0]
            i = parse_expr(d, i + 3)
            if sect == ".text": relocs.append((base + off, ty))
        elif t == 0x2E: i += 1  # processor (07 = R3000)
        elif t == 0x08: i += 4
        elif t == 0x0E: i += 2  # section switch alias
        else:
            # XDEF/XREF/etc: no more code after this
            break
    return bytes(code), relocs


def mask(code, relocs):
    """Clears the parts of the code that the linker fills in."""
    c = bytearray(code)
    for off, ty in relocs:
        if off + 4 > len(c): continue
        w = struct.unpack("<I", c[off:off + 4])[0]
        w &= 0xFC000000 if ty == 0x4A else 0xFFFF0000
        c[off:off + 4] = struct.pack("<I", w)
    return bytes(c)


def header(src):
    """Address, size and program written in a source file."""
    txt = open(src).read()
    m = re.search(r"//\s*FUNC\s+([0-9a-fA-F]+)\s+(\d+)\s*(MAIN0|X0\d\d|%s)?(?!\w)" % _SO.PROG_RE, txt)
    f = re.search(r"//\s*FLAGS\s+(.*)", txt)
    if not m: return None
    return int(m.group(1), 16), int(m.group(2)), m.group(3) or "MAIN0", (f.group(1).strip() if f else "-O2 -G0")


def cc_of(src):
    """Compiler of a file: `// CC gcc-X.Y.Z` header line (old-gcc release name), default CC_DEFAULT."""
    m = re.search(r"^//\s*CC\s+(gcc-[0-9.]+)\s*$", open(src, errors="replace").read(), re.M)
    return m.group(1) if m else CC_DEFAULT


def cc1_for(cc):
    """Win32 CC1PSX for a non-default `// CC` (None: unavailable)."""
    p = CC1_BY_CC.get(cc)
    return p if (p and p != "0" and os.path.exists(p) and shutil.which("wine")) else None


def main():
    """Compiles functions with the original compiler and compares them."""
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    mark = "--mark" in sys.argv; keep_asm = "--asm" in sys.argv
    files = args or sorted(os.path.join(ROOT, "src", f) for f in os.listdir(os.path.join(ROOT, "src")) if f.endswith(".c")) \
        if os.path.isdir(os.path.join(ROOT, "src")) else []
    jobs = []
    shutil.rmtree(WORK, ignore_errors=True); os.makedirs(WORK + "/inc")
    inc = os.path.join(ROOT, "include")
    if os.path.isdir(inc):
        for f in os.listdir(inc):
            if os.path.isfile(os.path.join(inc, f)): shutil.copy(os.path.join(inc, f), WORK + "/inc/" + f.upper())
    ninc = WORK + "/ninc"  # header tree for the native preprocessor (both name cases, subfolders kept)
    os.makedirs(ninc)
    if os.path.isdir(inc):
        for f in os.listdir(inc):
            p = os.path.join(inc, f)
            if os.path.isdir(p): shutil.copytree(p, os.path.join(ninc, f)); continue
            for nm in {f, f.upper(), f.lower()}: shutil.copy(p, os.path.join(ninc, nm))
    pre = ["mount c %s" % os.path.dirname(WORK), "mount d %s" % PSYQ, "c:", "cd %s" % os.path.basename(WORK)]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", XDG_RUNTIME_DIR="/tmp")
    bat = []
    CH = 20  # DOSBox fails with very long autoexecs: compile in batches
    def flush():
        """Runs the compiler with the functions collected so far."""
        if not bat: return
        open(WORK + "/run.conf", "w").write("[sdl]\nfullscreen=false\n[cpu]\ncycles=max\n[autoexec]\n" + "\n".join(pre + bat) + "\nexit\n")
        subprocess.run(["dosbox", "-conf", WORK + "/run.conf", "-noconsole"], env=env, timeout=600,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        del bat[:]
    for n, f in enumerate(files):
        h = header(f)
        if not h: print("SKIP (no // FUNC):", f); continue
        shutil.copy(f, "%s/F%d.C" % (WORK, n))
        flags = h[3]
        cc = cc_of(f)
        if cc != CC_DEFAULT and not cc1_for(cc):
            print("ERROR %s: no CC1PSX for // CC %s (CC1_BY_CC in tools/matchcheck.py, needs wine)" % (os.path.basename(f), cc))
            continue
        jobs.append((n, f, h, cc))
        wine_cc1 = CC1_WINE if cc == CC_DEFAULT else cc1_for(cc)
        if NATIVE_CPP:  # DOS CPPPSX only finds 8.3 header names (gamestate.h, include/tomba/...): preprocess natively
            subprocess.run([NATIVE_CPP, "-undef", "-D__GNUC__=2", "-DMIPSEL", "-I" + ninc, "-I" + ninc + "/tomba",
                            "-D_LANGUAGE_C", "-DVERSION_SCES_01331", f, "%s/F%d.I" % (WORK, n)], check=True)
        bat += ([] if NATIVE_CPP else [r"d:\CPPPSX.EXE -undef -D__GNUC__=2 -DMIPSEL -IC:\%s\INC F%d.C F%d.I" % (os.path.basename(WORK).upper(), n, n)]
                ) + ([] if wine_cc1 else [r"d:\CC1PSX.EXE -quiet %s F%d.I -o F%d.S" % (flags, n, n)]) + ([] if ASPSX_WINE else [r"d:\ASPSX.EXE -q F%d.S -o F%d.OBJ" % (n, n)])
        if len(jobs) % CH == 0: flush()
    flush()
    for n, f, h, cc in jobs:
        wine_cc1 = CC1_WINE if cc == CC_DEFAULT else cc1_for(cc)
        if wine_cc1:
            subprocess.run(["wine", wine_cc1, "-quiet"] + h[3].split() + ["F%d.I" % n, "-o", "F%d.S" % n], cwd=WORK,
                           env=dict(os.environ, WINEDEBUG="-all"), timeout=300, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if ASPSX_WINE:  # ASPSX 2.86 (Psy-Q 4.6) emits addiu for `li` (2.34 emits ori)
        wenv = dict(os.environ, WINEDEBUG="-all")
        for n, f, h, cc in jobs:
            subprocess.run(["wine", ASPSX_WINE, "-q", "F%d.S" % n, "-o", "F%d.OBJ" % n], cwd=WORK, env=wenv,
                           timeout=300, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ok = 0
    bad = sum(1 for f in files if header(f) and cc_of(f) != CC_DEFAULT and not cc1_for(cc_of(f)))
    for n, f, (addr, size, prog, _), cc in jobs:
        name = os.path.basename(f)
        obj = "%s/F%d.OBJ" % (WORK, n)
        if not os.path.exists(obj):
            print("SCORE %s 9999" % name if "--score" in sys.argv else "ERROR compiling: " + name); bad += 1; continue
        if keep_asm:
            os.makedirs(ROOT + "/build", exist_ok=True)
            shutil.copy("%s/F%d.S" % (WORK, n), ROOT + "/build/" + name.replace(".c", ".s"))
        code, rel = obj_text(obj)
        ref = game_bytes(prog, addr, size)
        if "--score" in sys.argv:  # permuter mode: distance between instruction sequences (0 = match)
            import difflib
            a = [mask(code, rel)[k:k + 4] for k in range(0, len(code), 4)]
            b = [mask(ref, rel)[k:k + 4] for k in range(0, len(ref), 4)]
            r = difflib.SequenceMatcher(None, a, b, autojunk=False)
            same = sum(x.size for x in r.get_matching_blocks())
            print("SCORE %s %d" % (name, (len(a) - same) + (len(b) - same)))
            continue
        if mask(code, rel) == mask(ref, rel) and len(code) == size:
            print("MATCH   %s  %08x %d" % (name, addr, size)); ok += 1
            if mark and "// MATCHING" not in open(f).read():
                t = open(f).read().splitlines()
                t.insert(1, "// MATCHING %08x %d" % (addr, size)); open(f, "w").write("\n".join(t) + "\n")
        else:
            bad += 1
            print("DIFF    %s  %08x  (ours %d B, game %d B)" % (name, addr, len(code), size))
            m1, m2 = mask(code, rel), mask(ref, rel)
            for k in range(0, max(len(m1), len(m2)), 4):
                a, b = m1[k:k + 4].hex(), m2[k:k + 4].hex()
                if a != b: print("   +%04x ours=%s game=%s" % (k, a, b))
    print("%d match, %d failed" % (ok, bad))
    sys.exit(1 if bad else 0)


main()
