#!/usr/bin/env python3
"""Generator for the native port build (port/CMakeLists.txt drives it; see docs/PORT.md).

  gen_port.py sources OUTDIR [PROG...]
      Picks the src/*.c files of PROG (default MAIN0 X000): every game function, plus the Psy-Q files listed in
      LIB_KEEP (pure C helpers that never touch hardware).  Each file is copied through filter() into
      OUTDIR/src/<prog>/<stem>.c (src/ itself is never modified) and listed in OUTDIR/sources.cmake.
      Also writes OUTDIR/funcmap.c: retail address -> native function, used by the runtime to call through
      function pointers that live in retail data (object handler tables, task entry points, ...).

  gen_port.py link OUTDIR NM OBJLIST
      After compiling: reads the symbols of every object (NM = host nm, OBJLIST = file with one object per line)
      and resolves them against the retail symbol table (build/full/{main0,x000}.elf, made by
      tools/build_full.py):
        * an undefined name whose retail address starts a native function -> alias in OUTDIR/syms.ld;
        * an undefined name of code we do not have (Psy-Q, hardware) -> weak logging stub in OUTDIR/stubs.c
          (port/shims/*.c override them with real implementations);
        * every data name (undefined, or defined by a C file but living in the retail image) -> its retail
          address in OUTDIR/syms.ld, so native code and the retail data image agree on one copy.
"""
import os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
# the game version (PORT_VERSION, port/tools/portver.py): PAL unless set; another version points tools/units.py,
# tools/sysovl.py and tools/areas.py at its own files under the PAL program names
import portver as PV
PV.install()

# Psy-Q files compiled as they are: pure data-structure helpers (no GPU/GTE/SPU/CD register access).
LIB_KEEP = set("""
NextPrim IsEndPrim AddPrim AddPrims CatPrim TermPrim SetSemiTrans SetShadeTex SetPolyF3 SetPolyFT3 SetPolyG3
SetPolyGT3 SetPolyF4 SetPolyFT4 SetPolyG4 SetPolyGT4 SetSprt8 SetSprt16 SetSprt SetTile1 SetTile8 SetTile16 SetTile
SetLineF2 SetLineG2 SetLineF3 SetLineG3 SetLineF4 SetLineG4 SetDrawTPage SetDrawMove SetDrawLoad MargePrim
SetPriority SetDefDrawEnv SetDefDispEnv GetTPage GetClut
OpenTIM ReadTIM get_tim_addr
tolower setDrawSyncParams callObjectInteraction
""".split())
# functions defined `static` although a shared header declares them extern
STATIC_AFTER_EXTERN = ["getSfxVabOffset"]
# Game files that are really hardware drivers (pad/SIO bit-banging, memory card): replaced by shims.
GAME_SKIP_RE = re.compile(r"^(Pad[A-Z]\w*|_pad\w+|pad(Command|Get|Queue|Reset|Resolve|SetCmd)\w*|sioWaitRxReady|_version)$")


def translate_gte_define(d):
    """`#define gte_X(args) __asm__ volatile("...MIPS COP2..." : : "r"(a), ...)` -> the same macro in C on the
    software GTE of port/runtime/gte.c.  The macros are translated per file because several files define the same
    name with different store offsets."""
    m = re.match(r"\s*#\s*define\s+(gte_\w+)(\([^)]*\))?\s*(.*)$", d, re.S)
    name, params, body = m.group(1), m.group(2) or "", m.group(3)
    am = re.search(r"__asm__\s*(?:volatile)?\s*\((.*)\)\s*$", body, re.S)
    if not am:
        return "#define %s%s %s" % (name, params, body)
    inner = am.group(1)
    parts = inner.split(":")
    code = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', parts[0]))
    ops = []
    for sec in parts[1:3]:
        ops += [o.strip() for o in re.findall(r'"[^"]*"\s*\(([^)]*)\)', sec)]
    arg = lambda t: "(%s)" % ops[int(t.strip()[1:])]
    c, tmp, cnt = [], {}, [0]
    def newtmp(r):
        """Gives a new temporary variable for a register."""
        tmp[r] = "_t%d" % cnt[0]; cnt[0] += 1
        return tmp[r]
    for ins in re.split(r"[;\n]", code.replace("\\n", "\n")):
        ins = ins.strip()
        if not ins or ins == "nop": continue
        op, _, rest = ins.partition(" ") if " " in ins else ins.partition("\t")
        a = [x.strip() for x in rest.replace("\t", " ").split(",")]
        mm = lambda x: re.match(r"(-?\w+)\(\s*(%\d|\$\w+)\s*\)", x.replace(" ", ""))
        def addr(x):
            """C expression for the address of a memory operand."""
            q = mm(x); base = arg(q.group(2)) if q.group(2).startswith("%") else tmp[q.group(2)]
            return "((unsigned char *)%s + %s)" % (base, q.group(1))
        reg = lambda x: int(x.strip().lstrip("$"))
        if op == ".word": c.append("port_gte_op(%s);" % a[0])
        elif op == "lwc2": c.append("port_gte_mtc2(%d, *(unsigned long *)%s);" % (reg(a[0]), addr(a[1])))
        elif op == "swc2": c.append("*(unsigned long *)%s = port_gte_mfc2(%d);" % (addr(a[1]), reg(a[0])))
        elif op == "mtc2": c.append("port_gte_mtc2(%d, (unsigned long)%s);" % (reg(a[1]), arg(a[0])))
        elif op == "ctc2":
            src = arg(a[0]) if a[0].startswith("%") else tmp[a[0]]
            c.append("port_gte_ctc2(%d, (unsigned long)%s);" % (reg(a[1]), src))
        elif op == "mfc2": c.append("long %s = port_gte_mfc2(%d);" % (newtmp(a[0]), reg(a[1])))
        elif op == "cfc2": c.append("long %s = port_gte_cfc2(%d);" % (newtmp(a[0]), reg(a[1])))
        elif op == "lw":
            ad = addr(a[1]); c.append("long %s = *(long *)%s;" % (newtmp(a[0]), ad))
        elif op == "sra": c.append("%s = %s >> %s;" % (tmp[a[0]], tmp[a[1]], a[2]))
        elif op == "sw": c.append("*(long *)%s = %s;" % (addr(a[1]), tmp[a[0]]))
        else:
            return "#define %s%s PORT_GTE_UNSUPPORTED(\"%s\")" % (name, params, ins)
    return "#define %s%s do { %s } while (0)" % (name, params, " ".join(c))


def tied_asm_moves(outs, ins):
    """`asm("" : "=r"(a), "=r"(b) : "0"(x), "1"(y), "r"(z))` -> `a = x; b = y;` (the old gcc's register "move";
    outputs that are not tied to an input have no value in C either and are left alone)."""
    o = re.findall(r'"=?&?r"\s*\(\s*([^()]*(?:\([^()]*\))?[^()]*)\)', outs)
    i = re.findall(r'"(\d+)"\s*\(\s*([^()]*(?:\([^()]*\))?[^()]*)\)', ins)
    stmts = ["%s = %s;" % (o[int(k)].strip(), v.strip()) for k, v in i if int(k) < len(o) and o[int(k)].strip() != v.strip()]
    return " ".join(stmts) if stmts else ";"


RETAIL_DEF = re.compile(r"^(?!\s|extern\b|static\b|typedef\b|#|//)(?P<decl>(?:(?:const|volatile|unsigned|signed|struct|union|enum)\s+)*\w+(?:\s+\*+|\s+)\**)\s*"
                        r"(?P<name>\w+)\s*(?P<dims>(?:\[[^\]]*\]\s*)*)(?P<end>=(?!=)|;)")
RETAIL_NAME = re.compile(r"(?:D|DAT|PTR|PTR_DAT|jtbl)_[0-9A-Fa-f]{8}")


def retail_definition(line, retail):
    """A file-scope definition of a name that lives in the retail image (an initialized copy of retail data, or a
    variable the asm data defines too) becomes an extern declaration of the retail name plus, when it has an
    initializer, a copy under another name.  syms.ld binds the retail name to the retail address, which the ELF
    link also does for the defining object (gas keeps relocations against global symbols); a COFF object resolves
    references to its own definitions section-relative at assembly time, so the mingw build read and wrote the
    native copy in the defining file and the retail copy everywhere else (cdLoadTask read SYS/LD0SYS.BIN into
    queueLoadList's own D_80098c44 while the load-list pointers of the rest of the game named 0x80098C44: the
    unloaded lists read as 0 and the Windows build queued garbage file ids)."""
    m = RETAIL_DEF.match(line)
    if not m or m.group("decl").split()[0] in ("return", "goto", "case", "else", "if", "while", "for", "switch", "do"):
        return line
    n = m.group("name")
    if n in ("main",) or n.startswith("port_"): return line
    if not (n in retail or RETAIL_NAME.match(n)): return line
    decl, dims = m.group("decl"), m.group("dims").strip()
    ext = "extern %s %s%s;" % (decl.strip(), n, dims)
    if m.group("end") == ";":
        return ext + " /* PORT: retail copy */" + line[m.end():]
    return "%s %s port_copy_%s%s =%s" % (ext, decl.strip(), n, dims, line[m.end():])


KUSEG_ASSIGN_RE = re.compile(r"^(\s*[^=;]+?=\s*)(.+?)\s*&\s*(0x(?:00)?[fF]{6})\s*;\s*$")
KUSEG_LINK_STORE_RE = re.compile(r"^(\s*\*[^=;]*?=\s*)\(\s*(unsigned long|u_long|u32)\s*\)\s*(\w+)\s*;\s*$")
KUSEG_CAST_RE = re.compile(r"\(\(\s*\(\s*(u_long|unsigned long|unsigned int|u32|int|s32)\s*\)\s*(\w+)\s*\)\s*&\s*(0x(?:00)?[fF]{6})\s*\)")
def port_kuseg_mask(line):
    """The game keeps some RAM pointers masked with 0xFFFFFF (KUSEG: the primitive buffer pointer NEXT_PRIM /
    D_1f800164 computed from LOAD_BUFFER_ALT, compactOrderingTable's `hole`) and dereferences them.  The port maps
    the KUSEG mirror only when the host leaves 0x10000-0x1FFFFF free (Windows often does not: a block in use by the
    loader meant the game drew its packets over the host's heap), so for the port the mask is followed by
    `| 0x80000000`: the same byte through the KSEG0 view, which is always mapped.  Only pointer values are
    rewritten: an assignment whose right-hand side names LOAD_BUFFER_ALT, and a masked pointer-to-integer cast
    `(((u_long)p) & 0xFFFFFF)`; a masked integer (`(*(int *)&p->b04 & 0xffffff) == 0x23001`, SPU voice masks)
    stays as it is."""
    m = KUSEG_LINK_STORE_RE.match(line)
    if m:   # `*(unsigned long *)otz = (unsigned long)p;`: an ordering-table link; a KSEG0 pointer stored whole
            # would put 0x80 in the tag's length byte (a KUSEG pointer had 0 there), so store the 24-bit link
        return "%s((%s)%s & 0xFFFFFF); /* PORT: 24-bit link */" % (m.group(1), m.group(2), m.group(3))
    m = KUSEG_ASSIGN_RE.match(line)
    if m and "LOAD_BUFFER_ALT" in m.group(2):
        return "%s((%s) & %s) | 0x80000000u; /* PORT: KSEG0 instead of KUSEG */" % (m.group(1), m.group(2), m.group(3))
    return KUSEG_CAST_RE.sub(r"((((\1)\2) & \3) | 0x80000000u /* PORT: KSEG0 */)", line)


def brace_depth(line, depth, in_comment):
    """Brace depth after `line` (braces inside comments, string and character literals do not count)."""
    i, n = 0, len(line)
    while i < n:
        c = line[i]
        if in_comment:
            if line.startswith("*/", i): in_comment = False; i += 2; continue
            i += 1; continue
        if line.startswith("//", i): break
        if line.startswith("/*", i): in_comment = True; i += 2; continue
        if c in "\"'":
            j = i + 1
            while j < n and line[j] != c:
                j += 2 if line[j] == "\\" else 1
            i = j + 1; continue
        if c == "{": depth += 1
        elif c == "}": depth -= 1
        i += 1
    return depth, in_comment


def check_retail_rewrites(text, path):
    """A retail_definition rewrite inside a function body turns a local into a store through the retail symbol
    of the same name (a lib alias such as `h` = SfxPlay2: native code on both hosts, so the Windows build wrote
    the player's position pointer over SfxPlay2 when the player held a pig).  Stop the generation, since the
    link cannot tell such a reference from a legitimate one."""
    depth, in_comment = 0, False
    for i, line in enumerate(text.split("\n"), 1):
        if (depth > 0 or in_comment) and ("/* PORT: retail copy */" in line or " port_copy_" in line):
            sys.exit("gen_port: %s:%d: retail-named definition rewritten inside a block: %s" % (path, i, line.strip()))
        depth, in_comment = brace_depth(line, depth, in_comment)


def filter_src(text, dropped=None, retail=()):
    """Make matching-oriented C compile natively without changing what it does.  Names of functions whose body is
    top-level MIPS asm are appended to `dropped` (they need a C version in port/shims/).  `retail` names data that
    the retail image holds (see retail_definition)."""
    out, pend, toplevel = [], None, None
    depth, in_comment = 0, False      # brace depth outside comments and strings: 0 is file scope
    for line in text.split("\n"):
        at_file_scope = depth == 0 and not in_comment
        depth, in_comment = brace_depth(line, depth, in_comment)
        if toplevel is not None:      # inside a top-level asm block
            toplevel += "\n" + line
            if line.rstrip().endswith(");"):
                if dropped is not None: dropped += re.findall(r"\.globl\s+(\w+)", toplevel)
                for a, e in re.findall(r"(?:^|[\"\s;])(\w+)\s*=\s*([\w\s+\-]+?)\s*(?:\"|;|$)", toplevel):
                    ASM_ALIASES[a] = e       # symbol assignment in top-level asm, e.g. FILE_LINK_SIZES = FILE_LINKS + 4
                toplevel = None
            continue
        if re.match(r'(__asm__|asm)\s*\(\s*"', line):
            if line.rstrip().endswith(");"):
                if dropped is not None: dropped += re.findall(r"\.globl\s+(\w+)", line)
                # `.set NAME, D_800F2A82-2`: a name for another address.  Without it NAME had no address and became a
                # stub (ROWS_, the rows of the Japanese save list: drawn at positions read from the stub's code)
                for a, h, sign, k in re.findall(r"\.set\s+(\w+)\s*,\s*D_([0-9A-F]{8})\s*([+-])\s*(\w+)", line):
                    ASM_ALIASES[a] = "D_%08X" % (int(h, 16) + int(sign + k, 0))
            else:
                toplevel = line
            out.append(";/* PORT: top-level MIPS asm removed */")
            continue
        # old gcc accepts `static` after an extern declaration from a header; modern gcc does not
        line = re.sub(r"^static\s+(?=[\w\s\*]*\b(?:%s)\s*\()" % "|".join(STATIC_AFTER_EXTERN), "", line)
        # address-named static tables (initialized copies of retail data): make them global so the link step
        # binds the name to the retail address (the retail image is the one copy the game reads and writes)
        # (both at file scope only: a local declared on an unindented line, `int *h;` in ObjMotionStep, is a local
        # even when a retail symbol has its name: x000.full.ld PROVIDEs the lib aliases `f`, `g`, `h`, so the
        # Windows build wrote the player's x position pointer over SfxPlay2's code when the player held a pig)
        if at_file_scope:
            line = re.sub(r"^static\s+(?=[\w\s\*]*\b(?:D|DAT|PTR|PTR_DAT)_[0-9A-Fa-f]{8}\s*(?:\[[^\]]*\]\s*)*=)", "", line)
            line = retail_definition(line, retail)
        line = port_kuseg_mask(line)
        # old-gcc lvalue cast `(T *)x = v;`
        line = re.sub(r"^(\s*)\(\s*(\w+\s*\*+)\s*\)\s*(\w+)\s*=(?!=)", r"\1*(\2 *)&\3 =", line)
        if pend is not None:
            pend += "\n" + line.rstrip().rstrip("\\")
            if not line.rstrip().endswith("\\"):
                out.append(translate_gte_define(pend)); pend = None
            continue
        # local GTE macro definitions (inline MIPS COP2 asm) -> C on the software GTE
        if re.match(r"\s*#\s*define\s+gte_\w+", line):
            if line.rstrip().endswith("\\"): pend = line.rstrip().rstrip("\\")
            else: out.append(translate_gte_define(line))
            continue
        # register variables pinned to MIPS registers: drop the pin
        line = re.sub(r'\s*(?:__asm__|\basm)\s*\(\s*"\$?(?:[atvsk]\d|zero|at|gp|sp|fp|ra|\d+)"\s*\)(?=\s*[;=,]|\s*$)', "", line)
        # empty asm statements with outputs tied to inputs ("=r"(out) : "0"(in)): the old gcc's "move": out = in
        # (dropping them left `out` uninitialised when the two names differ, e.g. I0NFO3 func_800EAD48's player sprite)
        line = re.sub(r'\b(?:__asm__|asm)\s*(?:volatile\s*|__volatile__\s*)?\(\s*""\s*:((?:[^():]|\([^()]*\))*):((?:[^():]|\([^()]*\))*)(?::[^()]*)?\)\s*;',
                      lambda m: tied_asm_moves(m.group(1), m.group(2)), line)
        # empty asm statements with operands or clobbers inside a line (register allocation hints for the old gcc)
        line = re.sub(r'\b(?:__asm__|asm)\s*(?:volatile\s*|__volatile__\s*)?\(\s*""\s*:(?:[^()]|\([^()]*\))*\)\s*;', ";", line)
        # `lui %0,HI \n addiu %0,%0,LO` with one output: the address as a literal (resolved like every other literal)
        def lui_addiu(m):
            v = (int(m.group(1), 16) << 16) + int(m.group(2))
            return "%s = (void *)0x%08X;" % (m.group(3), v & 0xFFFFFFFF)
        line = re.sub(r'\b(?:__asm__|asm)\s*(?:volatile\s*|__volatile__\s*)?\(\s*"lui\s+%0\s*,\s*0x([0-9A-Fa-f]+)\\n\\t?addiu\s+%0\s*,\s*%0\s*,\s*(-?\d+)"\s*:\s*"=r"\s*\(\s*(\w+)\s*\)\s*\)\s*;',
                      lui_addiu, line)
        # `li %0,CONST` with one output (the old gcc made to reload a constant): the assignment
        line = re.sub(r'\b(?:__asm__|asm)\s*(?:volatile\s*|__volatile__\s*)?\(\s*"li\s+%0\s*,\s*(-?(?:0x[0-9A-Fa-f]+|\d+))"\s*:\s*"=r"\s*\(\s*(\w+)\s*\)\s*\)\s*;',
                      r'\2 = \1;', line)
        # asm statements with MIPS instructions or register clobbers (empty barriers asm("") are harmless)
        if re.match(r'\s*(__asm__|asm)\s*(volatile\s*)?\(\s*"[^"]', line) or \
           re.match(r'\s*(__asm__|asm)\s*(volatile\s*)?\(\s*""\s*:', line):
            # (inside a macro definition the line's continuation backslash must stay)
            line = ";/* PORT: MIPS asm removed */" + (" \\" if line.rstrip().endswith("\\") else "")
        out.append(line)
    return "\n".join(out)


def make_includes(outdir):
    """OUTDIR/inc: include/ with upper-case aliases (the game was built on DOS); OUTDIR/inc24 / inc26: the same with
    the `// HEADERS tomba24` / `tomba26` set overlaid onto tomba/ (as tools/ncheck.py does).  Symlinks only."""
    def link(src, dst):
        """Makes a symbolic link, in place of any old one."""
        if os.path.lexists(dst): os.remove(dst)
        os.symlink(src, dst)
    for name, overlay in (("inc", None), ("inc24", "tomba24"), ("inc26", "tomba26")):
        d = os.path.join(outdir, name)
        os.makedirs(os.path.join(d, "tomba"), exist_ok=True)
        inc = os.path.join(ROOT, "include")
        for f in os.listdir(inc):
            s = os.path.join(inc, f)
            if f == "tomba": continue
            for nm in ({f} if os.path.isdir(s) else {f, f.upper(), f.lower()}): link(s, os.path.join(d, nm))
        for f in os.listdir(os.path.join(inc, "tomba")):
            link(os.path.join(inc, "tomba", f), os.path.join(d, "tomba", f))
        if overlay:
            ov = os.path.join(inc, overlay)
            for f in os.listdir(ov):
                link(os.path.join(ov, f), os.path.join(d, "tomba", f))


_FULL_CHECKED = False
def check_full_fresh():
    """The matching build (build/full) is the generator's symbol table: a stale one (older than a source, a header
    or a function csv) pairs the tree's names with another tree's addresses and the port is built from bogus
    aliases and stubs (LOADED_SOUND_SET emitted as a function stub, 266 data names stubbed as overlay targets).
    Refuse unless PORT_STALE_FULL=warn (then only warn) is set in the environment."""
    global _FULL_CHECKED
    if _FULL_CHECKED: return
    _FULL_CHECKED = True
    full = PV.FULL
    lds = [os.path.join(full, f) for f in os.listdir(full)] if os.path.isdir(full) else []
    lds = [f for f in lds if f.endswith(".full.ld")]
    if not lds: sys.exit("gen_port: %s has no *.full.ld: run python3 tools/build_full.py%s -j 4 first"
                         % (os.path.relpath(full, ROOT), "" if PV.PAL else " --version " + PV.VER))
    # a matching build whose C partly fell back to asm (tools/build_full.py compile_failures.txt: most often the
    # psx_tomba headers include/tomba/psyq were missing) still matches by sha1, but the port would lose those
    # functions (USA: 126 stubs, dispatchTasks / openTask / initObjectPools among them, a crash at frame 0)
    rel = os.path.relpath(full, ROOT)
    if not os.path.isdir(os.path.join(ROOT, "include", "tomba", "psyq")):
        sys.exit("gen_port: include/tomba/psyq is missing (the PSY-Q headers of the psx_tomba files): run sudo "
                 "tools/setup_native.sh, then python3 tools/build_full.py%s -j 4 again"
                 % ("" if PV.PAL else " --version " + PV.VER))
    cf = os.path.join(full, "compile_failures.txt")
    if not os.path.exists(cf):
        print("WARNING: gen_port: %s has no compile_failures.txt (made by an older tools/build_full.py): cannot "
              "check that all its C compiled; rebuild it if the port has unexpected stubs" % rel, file=sys.stderr)
    else:
        bad = [l.strip() for l in open(cf) if l.strip()]
        if bad and os.environ.get("PORT_ALLOW_ASM_FALLBACK") != "1":
            sys.exit("gen_port: %d C files of %s did not compile and were linked from asm (%s, first: %s); the port "
                     "would lack their functions.  Fix the toolchain (sudo tools/setup_native.sh: old-gcc, maspsx, "
                     "include/tomba/psyq) and run python3 tools/build_full.py%s -j 4 again "
                     "(or PORT_ALLOW_ASM_FALLBACK=1 to build anyway)"
                     % (len(bad), rel, os.path.relpath(cf, ROOT), bad[0], "" if PV.PAL else " --version " + PV.VER))
    built = min(os.path.getmtime(f) for f in lds)
    newest, newest_path = 0, None
    for d, exts in (("src", (".c", ".h", ".s")), ("include", (".h", ".inc")), ("notes", (".csv",)), ("config", (".yaml",))):
        for dp, dirs, files in os.walk(os.path.join(ROOT, d)):
            dirs[:] = [x for x in dirs if x != "wip"]
            for fn in files:
                if not fn.endswith(exts): continue
                p = os.path.join(dp, fn)
                try: t = os.path.getmtime(p)
                except OSError: continue
                if t > newest: newest, newest_path = t, p
    if newest <= built: return
    msg = ("gen_port: build/full is STALE: %s is newer than build/full/*.full.ld (the matching build the port takes its "
           "retail addresses and names from).  A stale matching build pairs this tree's names with other addresses "
           "and produces bogus stubs.  Run: python3 tools/build_full.py -j 4  (must print every sha1 OK)"
           % os.path.relpath(newest_path, ROOT))
    if os.environ.get("PORT_STALE_FULL") == "warn":
        print("WARNING: " + msg, file=sys.stderr); print("WARNING: " + msg, file=sys.stderr)
        return
    sys.exit(msg + "\n(or PORT_STALE_FULL=warn to build anyway)")


def provides(prog):
    """{name: address} of the PROVIDE lines tools/build_full.py wrote for one program."""
    check_full_fresh()
    p = os.path.join(PV.FULL, PV.vprog(prog) + ".full.ld")
    if not os.path.exists(p): sys.exit("gen_port: %s missing: run python3 tools/build_full.py first" % p)
    return {m.group(1): int(m.group(2), 16) for m in re.finditer(r"PROVIDE\((\w+) = 0x([0-9A-Fa-f]+)\);", open(p).read())}


def object_refs(stems):
    """{stem: {name: address}} for the undefined names that tools/build_full.py renamed to name__ADDR in a file's
    linked object (the same name means different addresses in different files)."""
    objs = [os.path.join(ROOT, "build", "full", "obj", s + ".link.o") for s in stems]
    objs = [o for o in objs if os.path.exists(o)]
    out = {}
    for i in range(0, len(objs), 400):
        r = subprocess.run(["mipsel-linux-gnu-nm", "-A"] + objs[i:i + 400], capture_output=True, text=True).stdout
        for l in r.split("\n"):
            parts = l.split()
            if len(parts) == 3 and parts[1] == "U":
                m = re.match(r"(\w+?)__([0-9A-F]{8})$", parts[2])
                if m:
                    stem = os.path.basename(parts[0].rstrip(":"))[:-len(".link.o")]
                    out.setdefault(stem, {})[m.group(1)] = int(m.group(2), 16)
    return out


def load_fixes(ver=None):
    """{src path: [(old, new)]} of port/fixes.txt for the version the port is generated for.  A line
    `@version usa` (or several, `@version pal usa`; any tools/versions.py name or alias) makes the fixes after it
    apply only to those versions, `@version all` ends the section; fixes outside a section apply to every version."""
    import versions as V
    ver = ver or PV.VER
    out, only = {}, None
    for l in open(os.environ.get("PORT_FIXES_TXT") or os.path.join(ROOT, "port", "fixes.txt")):
        if not l.strip() or l.lstrip().startswith("#"): continue
        if l.startswith("@version"):
            names = l.split()[1:]
            if not names: sys.exit("gen_port: port/fixes.txt: %r names no version" % l.strip())
            only = None if names == ["all"] else {V.canon(n) for n in names}
            continue
        f, old, new = [x.strip() for x in l.rstrip("\n").split(" | ")]
        if only is not None and ver not in only: continue
        out.setdefault(f, []).append((old, new))
    return out


FIXES = {}
ASM_ALIASES = {}


OVL_BASE, OVL_END = PV.OVL_BASE, PV.OVL_END


_SYMS_CHECKED = False
def ensure_symbol_files():
    """config/symbol_addrs_<prog>.txt (PAL) are generated and git-ignored: tools/build_full.py writes them through
    tools/gen_symbols.py.  CI restores build/full from its cache and skips build_full, so they were missing there and
    the names they alone give were lost: src/x006/a06AddModelsBySection.c defines area6ScriptOp, a name no csv has,
    and its `// FUNC` line sits past the first 300 bytes area_syms reads; the APKs and exes got a stub for it and the
    go-kart race drew no course.  Missing: made here (gen_symbols.py, about 2 s; the same files without
    build/base's objects)."""
    global _SYMS_CHECKED
    if _SYMS_CHECKED or not PV.PAL: return
    _SYMS_CHECKED = True
    import units as UN
    need = [p for p in UN.BINS if not os.path.exists(os.path.join(ROOT, "config", "symbol_addrs_%s.txt" % p.lower()))]
    if not need: return
    print("gen_port: config/symbol_addrs_*.txt missing (%s; build/full from a cache?): running tools/gen_symbols.py"
          % " ".join(need[:4]), file=sys.stderr)
    import subprocess
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "gen_symbols.py")], cwd=ROOT, check=True,
                   stdout=subprocess.DEVNULL)


def symbol_addrs(prog):
    """{name: address} of config/symbol_addrs_<prog>.txt (a function the matching build defines from C has no
    PROVIDE line of its own: func_801249E0 of drawObjectPolyFT4Strip.c)."""
    ensure_symbol_files()
    out = {}
    p = os.path.join(ROOT, "config", "symbol_addrs_%s.txt" % prog.lower())
    for l in (open(p) if os.path.exists(p) else ()):
        m = re.match(r"\s*(\w+)\s*=\s*0x([0-9a-fA-F]+)", l)
        if m: out[m.group(1)] = int(m.group(2), 16)
    return out


def data_names(prog):
    """{name: address} of notes/data_names_<prog>.csv (the globals the data-naming rounds named; address,name,...)."""
    p = os.path.join(ROOT, "notes", "data_names_%s.csv" % prog.lower())
    out = {}
    for l in (open(p) if os.path.exists(p) else ()):
        m = re.match(r"([0-9a-fA-F]{8}),(\w+)", l)
        if m: out.setdefault(m.group(2), int(m.group(1), 16))
    return out


def area_syms(prog):
    """{name: address} of an area overlay X0nn, as tools/ncheck.py resolves the names of src/x0nn/*.c: MAIN0's
    symbol files plus the overlay's own (config/symbol_addrs_x0nn.txt, notes/names_x0nn.csv, the names of
    notes/functions_x0nn.csv and notes/data_names_x0nn.csv, and the functions src/x0nn/ defines)."""
    ensure_symbol_files()
    syms, names = {}, {}
    for f in ("main0", prog.lower()):
        p = os.path.join(ROOT, "config", "symbol_addrs_%s.txt" % f)
        for l in (open(p) if os.path.exists(p) else ()):
            m = re.match(r"\s*(\w+)\s*=\s*0x([0-9a-fA-F]+)", l)
            if m: syms[m.group(1)] = int(m.group(2), 16)
        # (data_names_x0nn.csv: the area's named globals, TREASURE_CHEST_GUARD_DEFS; without them the names were
        # unknown here and gen2 stubbed them as functions: X003's initTreasureChestGuard read code bytes)
        for csvf in ("names_%s.csv" % f,) + (("functions_%s.csv" % f, "data_names_%s.csv" % f) if f != "main0" else ()):
            p = os.path.join(ROOT, "notes", csvf)
            for l in (open(p) if os.path.exists(p) else ()):
                m = re.match(r"([0-9a-fA-F]{8}),(?:\d+,)?(\w+)", l)
                if m:
                    a = int(m.group(1), 16)
                    if names.setdefault(m.group(2), a) != a: names[m.group(2)] = None
    d = os.path.join(ROOT, "src", prog.lower())
    for f in (sorted(os.listdir(d)) if os.path.isdir(d) else ()):
        if not f.endswith(".c"): continue
        m = re.search(r"//\s*FUNC\s+([0-9a-fA-F]+)", open(os.path.join(d, f), errors="replace").read(300))
        if m: syms[f[:-2]] = int(m.group(1), 16)
    for k, a in names.items():
        if a is not None: syms.setdefault(k, a)
    # a bare-letter alias of a named global (MOTOCROSS_COURSE_PATH_E, CEILING_DRIP_DROP_ANIMS_S: the D_8011F3F8e of
    # before the data names, whose address the name gave): the matching build PROVIDEs it at the global's address
    known = dict(data_names("main0")); known.update(syms)
    for n, a in provides(prog).items():
        m = re.match(r"(\w+)_[A-Za-z]$", n)
        if m and n not in syms and known.get(m.group(1)) == a: syms[n] = a
    # X000's name for a function the area shares byte for byte at the same address: the area csv names such
    # a function after its first masked twin, which can be another function (X009's 0x800F4E9C is X000's
    # playerSetAnimPairB, named playerSetAnimPairA like 0x800F4E68 next to it, so neither name resolved and
    # playerStep24Area9's call was stubbed)
    try:
        import areas as AR
        x0, own = AR.load("X000"), AR.load(prog)
        for l in open(os.path.join(ROOT, "notes", "functions_x000.csv")):
            m = re.match(r"([0-9a-fA-F]{8}),(\w+),(\d+)", l)
            if not m: continue
            a, n, size = int(m.group(1), 16), m.group(2), int(m.group(3))
            o = a - AR.BASE
            if 0 <= o and o + size <= len(own) and o + size <= len(x0) and own[o:o + size] == x0[o:o + size]: syms.setdefault(n, a)
    except (OSError, ImportError): pass
    return syms


def area_signatures(progs):
    """{prog: [(addr, word)] * 2}: two words of the area's own code that no other listed overlay has at that address,
    so the runtime can tell which area file is in RAM (all of them share X000's header word)."""
    import units as UN
    d = {p: open(os.path.join(ROOT, UN.BINS[p][0]), "rb").read() for p in progs}
    out = {}
    for p in progs:
        got = []
        # only words inside the area's own functions: the game never writes its code, while its data moves
        # (0x80115EA4, the first unshared word, is a variable: AREA09 rewrote it at frame 1508, the resident area
        # read as (none) and every dispatch of the treasure-chest handlers failed)
        code = sorted((u.addr - OVL_BASE, u.addr - OVL_BASE + u.size) for u in UN.units()[p] if u.addr >= PV.AREA_OWN)
        offs = [o for s, e in code for o in range(s, min(e, len(d[p]) - 3), 4)]
        for o in offs:
            w = d[p][o:o + 4]
            v = int.from_bytes(w, "little")
            # not a RAM / scratchpad address: port2 relocates such words of the loaded file (X001's old signature
            # word 0x801169D0, a function start, became its thunk and the area was never recognised: every
            # dispatch in AREA01 logged `no native code in (none)`)
            if 0x80010000 <= v < 0x80200000 or 0x1F800000 <= v < 0x1F800400: continue
            if w != b"\0\0\0\0" and all(d[q][o:o + 4] != w for q in progs if q != p):
                got.append((OVL_BASE + o, int.from_bytes(w, "little")))
                if len(got) == 2: break
        if len(got) < 2: sys.exit("gen_port: no signature words for " + p)
        out[p] = got
    return out


def area_plan(U, areas, ovls=()):
    """Which code of each area overlay the port compiles, and the dispatch table per area.
    A function of X000 is *shared* with area P when P's file has the same bytes over its whole range (same address,
    so the same jal targets and data addresses): P then runs X000's native code.  Everything else of P that has C
    is compiled with the prefix P_.  X000 functions that some area does not share are `varying`: their definition
    is renamed X000_<name> and every call by name goes through a dispatch thunk (port_resolve_call), which picks
    the native code of the area resident in RAM.
    Returns (vary {addr: X000 name}, compiled [(prog, unit)], areamap [(prog, addr, native name)])."""
    import units as UN
    blob = {}
    def data(p):
        """Reads the file of a program, once."""
        if p not in blob:
            fn = os.path.join(ROOT, UN.BINS[p][0])
            blob[p] = open(fn, "rb").read() if os.path.exists(fn) else None
        return blob[p]
    def same(p, a, n):
        """Checks if two programs hold the same bytes at an address."""
        x, y = data("X000"), data(p)
        o = a - OVL_BASE
        return x is not None and y is not None and o + n <= len(y) and x[o:o + n] == y[o:o + n]
    x0 = {u.addr: u for u in U["X000"] if not u.lib}
    vary = {}
    for a, u in x0.items():
        if any(not same(p, a, u.size) for p in areas): vary[a] = u.name
    # a SYSTEM overlay function starting at the same address: MAIN0 calls it by the X000 name while that overlay is
    # resident (drawCategory7Objects -> 0x800EC710 is I0NFO2's own function in AREA05/AREA08 section 0), so those
    # calls must dispatch too
    ovl_starts = set(u.addr for p in ovls for u in U[p])
    for a, u in x0.items():
        if a in ovl_starts: vary[a] = u.name
    compiled, amap = [], []
    for a, u in x0.items():
        if a in vary: amap.append(("X000", a, None))
    for p in areas:
        if data(p) is None: sys.exit("gen_port: %s missing (game/%s)" % (p, UN.BINS[p][0]))
        for u in U[p]:
            if u.lib or not (OVL_BASE <= u.addr < OVL_END): continue
            xu = x0.get(u.addr)
            if xu and xu.size == u.size and same(p, u.addr, u.size):
                if u.addr in vary: amap.append((p, u.addr, None))      # X000's native code (renamed X000_)
                continue
            if u.file and u.file.endswith(".c"):
                # the name the file defines (func_801167A0.c defines area6ScriptOp): X0nn_<unit name> would be the
                # thunk itself, and the dispatch would loop forever
                nm = UN.defined_name(u.file, os.path.basename(u.file)[:-2])
                compiled.append((p, u)); amap.append((p, u.addr, p + "_" + nm))
        if not PV.PAL:
            # another version's area units start at its own code (AREA_OWN; the X00 prefix is X000's, tools/units.py):
            # a varying X000 function of the prefix (one a SYSTEM overlay also starts at: USA playerAirSpinToFall
            # 0x800EDFA0, I0NFO2's topdownActorPatrolHStep) runs X000's code while this area is resident
            have = set(a for q, a, n in amap if q == p)
            for a, u in x0.items():
                if a in vary and a < PV.AREA_OWN and a not in have and same(p, a, u.size): amap.append((p, a, None))
    return vary, compiled, amap



def sources(outdir, progs, ovls=(), areas=()):
    """Writes the sources of the port, with the changes that the PC needs."""
    if not PV.PAL: return sources_version(outdir, progs, ovls, areas)
    FIXES.update(load_fixes())
    from units import units, defined_name
    U = units()
    files, files24, fmap = [], [], []
    make_includes(outdir)
    seen_names = {}
    picked = []
    for prog in progs:
        for u in U[prog]:
            if not u.file or not u.file.endswith(".c"): continue
            stem = os.path.basename(u.file)[:-2]
            if u.lib and stem not in LIB_KEEP and u.name not in LIB_KEEP: continue
            if GAME_SKIP_RE.match(stem): continue
            name = defined_name(u.file, stem)
            if name in seen_names:     # same function name in two programs (twin copies): keep the first
                continue
            seen_names[name] = u.addr
            picked.append((prog, u, stem, name))
    # overlay set: SYSTEM overlays (tools/sysovl.py) loaded at the same address as X000.  Every function such a
    # file defines (or that the overlay has as asm only) is renamed <PROG>_<name>, and the runtime dispatches
    # calls into the overlay region to that table while the overlay is resident (its header id at 0x800E8028).
    ovl_names = {}
    for prog in ovls:
        names = set()
        for u in U[prog]:
            names.add(u.name)
            if u.file and u.file.endswith(".c"):
                stem = os.path.basename(u.file)[:-2]
                names.add(defined_name(u.file, stem))
                picked.append((prog, u, stem, defined_name(u.file, stem)))
        ovl_names[prog] = names
    # area overlays X001..X019: their own code (not shared with X000) under the prefix X0nn_ (area_plan)
    vary, area_units, areamap = area_plan(U, areas, ovls) if areas else ({}, [], [])
    area_own = {}                      # prog -> {addr: native name}
    for prog, u in area_units:
        stem = os.path.basename(u.file)[:-2]
        area_own.setdefault(prog, {})[u.addr] = prog + "_" + defined_name(u.file, stem)
        picked.append((prog, u, stem, defined_name(u.file, stem)))
    # two units of one area with the same native name would share one definition (the linker keeps the one it
    # sees first) and the other address would run it: src/x011/stepFactoryNpcTalk.c defined `updateFactoryNpc`,
    # so updateFactoryNpc's call to stepFactoryNpcTalk was itself and AREA11 recursed until the stack ended
    for prog, names in area_own.items():
        by_name = {}
        for a, n in names.items(): by_name.setdefault(n, []).append(a)
        for n, addrs in by_name.items():
            if len(addrs) > 1:
                sys.exit("gen_port: %s: %s is the function name of %s: a file of src/%s/ defines another unit's function (fix the definition's name)"
                         % (prog, n, ", ".join("%08X" % a for a in sorted(addrs)), prog.lower()))
    asyms = {p: area_syms(p) for p in areas}
    x000_native = {}                   # varying X000 functions: addr -> X000_<name>
    refs = object_refs([(p[0].lower() + "__" + p[2]) if p[0] in ovl_names else p[2] for p in picked
                        if p[0] not in asyms])
    allp = list(progs) + [p for p in ovls if p not in progs]
    prov = {p: provides(p) for p in allp}
    canon = {}                         # name -> address everybody agrees on (MAIN0 first)
    for p in allp:
        for n, a in prov[p].items(): canon.setdefault(n, a)
    ovlmap = []
    out_texts, area_texts = {}, {}
    renamed = {}
    for prog, u, stem, name in picked:
        dst = os.path.join(outdir, "src", prog.lower(), stem + ".c")
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        dropped = []
        src = open(u.file, errors="replace").read()
        txt = filter_src(src, dropped, canon)
        check_retail_rewrites(txt, u.file)
        for old, new in FIXES.get(os.path.relpath(u.file, ROOT), []):
            if old not in txt: sys.exit("gen_port: port/fixes.txt: %r not found in %s" % (old, u.file))
            fix_audit(src, old, u.file)
            txt = txt.replace(old, new)
        if name in dropped:
            print("gen_port: %s is MIPS asm only: needs a port shim" % name)
        # names that mean another address in this file than in the rest of the game: rename them in this file
        ovl = prog in ovl_names
        area = prog in asyms
        defs = ""
        if area:
            ren = {}
            # the matching of an area file masks the jal targets: a wrong extern name passes it.  A function that
            # calls itself by name while its retail bytes hold no jal to its own address names another function
            # (X005's updateBacoTownNpc called itself for stepBacoTownNpcTalk and recursed until the stack ended)
            body = re.sub(r"/\*.*?\*/|//[^\n]*", "", src, flags=re.S)         # (not a mention in a comment)
            if re.search(r"^[ \t]+.*\b%s\s*\(" % re.escape(u.name), body, re.M):   # (u.name: the csv name; `name` may be a helper's)
                import areas as AR
                mm = re.search(r"^//\s*MATCHING\s+%08x\s+(\d+)" % u.addr, src, re.M | re.I)   # the file's own size (a csv may split the unit)
                try: W = AR.prog_words(prog, u.addr, max(u.size, int(mm.group(1)) if mm else 0))
                except Exception: W = []
                jals = set(((w & 0x3FFFFFF) << 2) | 0x80000000 for w in W if (w >> 26) == 3)
                if W and u.addr not in jals:
                    print("gen_port: WARNING %s calls itself by name, but its retail bytes hold no jal to %08X (its jal targets in the overlay: %s): a wrong extern name"
                          % (os.path.relpath(u.file, ROOT), u.addr, " ".join("%08X" % t for t in sorted(jals) if t >= OVL_BASE)))
            # an extern function the file calls under a name no symbol file knows, while the retail bytes jal to an
            # address no name of the file covers: the name is wrong (src/x003 called isObjectPastReferenceX
            # `isObjectBelowGround`, which the port could only stub)
            externs = set(re.findall(r"^extern\b[^;(]*?\b(\w+)\s*\(", body, re.M))
            addr_named = lambda n: re.match(r"(?:FUN|func)_([0-9A-Fa-f]{8})$", n)        # (its address is the name)
            unknown = sorted(n for n in externs if n not in asyms[prog] and n not in canon and not addr_named(n) and n not in native_defs()
                             and re.search(r"^[ \t]+.*\b%s\s*\(" % re.escape(n), body, re.M))
            if unknown:
                import areas as AR
                try: W = AR.prog_words(prog, u.addr, u.size)
                except Exception: W = []
                jals = set(((w & 0x3FFFFFF) << 2) | 0x80000000 for w in W if (w >> 26) == 3)
                named = set(asyms[prog].get(n) or canon.get(n) or (int(addr_named(n).group(1), 16) if addr_named(n) else None)
                            for n in re.findall(r"\b([A-Za-z_]\w*)\s*\(", body))
                unnamed = sorted(t for t in jals if t not in named)
                if unnamed:
                    print("gen_port: WARNING %s calls %s, a name no symbol file knows (stubbed); its retail bytes jal to %s without a name in the file"
                          % (os.path.relpath(u.file, ROOT), ", ".join(unknown), ", ".join("%08X" % t for t in unnamed)))
            # file-local helpers, of this version's branches only: a JP-only `static` copy of a helper the other
            # branch calls as an extern (src/x003/wingedForkPigFlyAcross.c, wingedForkPigGrabbedB.c) kept the PAL
            # call from being renamed X003_..., so it went to a stub returning 0 (the winged fork pigs never turned
            # at a wall)
            local = set(re.findall(r"^static\b[^;=(]*?\b(\w+)\s*\(", strip_versions(src, PV.MACRO), re.M))
            for n in set(re.findall(r"\b[A-Za-z_]\w*\b", src)):
                a = asyms[prog].get(n)
                if a is None or n in local: continue
                if a in area_own[prog]: defs += "#define %s %s\n" % (n, area_own[prog][a])
                elif canon.get(n) != a: ren[n] = a
        else:
            ren = dict(refs.get((prog.lower() + "__" + stem) if ovl else stem, {}))
            for n, a in prov[prog].items():
                if canon.get(n) != a and re.search(r"\b%s\b" % re.escape(n), src): ren.setdefault(n, a)
        if ovl:
            for n in ovl_names[prog]: ren.pop(n, None)
        defs += "".join("#define %s %s__%08X\n" % (n, n, a) for n, a in sorted(ren.items()))
        for n, a in ren.items(): renamed["%s__%08X" % (n, a)] = a
        if prog == "X000" and u.addr in vary:      # varying: callers go through the dispatch thunk of `name`
            x000_native[u.addr] = "X000_" + name
            defs += "#define %s X000_%s\n" % (name, name)
        if ovl:
            defs += "".join("#define %s %s_%s\n" % (n, prog, n) for n in sorted(ovl_names[prog])
                            if re.search(r"\b%s\b" % re.escape(n), src))
        def addr_of(n, ren=ren, area=area, prog=prog):
            """Address of a name, by the current program and area."""
            a = ren.get(n)
            if a is None and area: a = asyms[prog].get(n)
            if a is None: a = prov.get(prog, {}).get(n)
            return canon.get(n) if a is None else a
        txt = volatile_aliases(txt, addr_of)
        txt = '#include "port_prelude.h"\n%s#line 1 "%s"\n' % (defs, os.path.relpath(u.file, ROOT)) + txt
        hm = re.search(r"^//\s*HEADERS\s+(\S+)", src[:600], re.M)
        if hm and hm.group(1) != "tomba24": sys.exit("gen_port: unknown header set " + hm.group(1))
        (files24 if hm else files).append(dst)
        if ovl:
            if name not in dropped: ovlmap.append((prog, u.addr, prog + "_" + name))
        elif area: pass
        elif name not in dropped:
            # the other global functions the file defines (func_8011DE84.c: func_8011DF5C/E028/E0EC) have retail
            # addresses of their own (the matching build's symbols): an overlay table that holds one gets a native
            # function (the relocator's address map), not a jump to a retail address.  Of a varying X000 unit the
            # unit itself dispatches per area; its other functions are X000's code (no area has C of its own for
            # them: a differing area has the whole unit as asm)
            if u.addr not in x000_native: fmap.append((u.addr, name))
            syms = dict(symbol_addrs(prog)); syms.update(prov.get(prog, {}))
            # a name the matching build only PROVIDEs renamed (func_8011DF5C__8011DF60: the function lives 4
            # bytes past its name's address) is known under the renamed form; without it the table word
            # 0x8011DF60 of data_80138B98 stayed raw and the chained objects jumped to a retail address
            for k, a in prov.get(prog, {}).items():
                mm = re.match(r"(\w+?)__([0-9A-F]{8})$", k)
                if mm and mm.group(1) not in syms: syms[mm.group(1)] = a
            fmap.extend((syms[n], n) for n in _global_defs({u.file: txt})
                        if n != name and n not in dropped and n in syms and u.addr < syms[n] < u.addr + u.size)
        if area: area_texts.setdefault(prog, {})[dst] = txt
        else: out_texts[dst] = txt
    # X000 units without C that port2/runtime translates by hand (x000_handwritten.c): the function map entry a
    # table word relocates to, or, when the unit's bytes differ in some area, X000's side of the area dispatch
    if "X000" in progs:
        hand2 = handwritten_port2_funcs()
        for u in U["X000"]:
            n = hand2.get(u.addr)
            if u.file or not n or u.lib: continue
            if u.addr in vary: x000_native[u.addr] = n
            elif not any(a == u.addr for a, _ in fmap): fmap.append((u.addr, n))
    # arity of the area functions by address: a call from shared code (MAIN0, X000) to an address whose code differs
    # per area forwards as many arguments as the widest definition there takes
    arity_addr = {}
    for prog, t in area_texts.items():
        for n, k in _global_defs(t).items():
            a = asyms[prog].get(n)
            if a is not None and k > 0: arity_addr[a] = max(arity_addr.get(a, 0), k)
    # ... and of every MAIN0/X000 definition by address, for calls through another name of the same function
    # (FUN_800efc04() -> ObjSetAnimFromTable(o))
    ovl_texts, ovl_arity = {}, {}                   # SYSTEM overlays (their own names, by address, per overlay)
    for prog in ovls:
        addr_of_name = {}
        for u in U[prog]:
            addr_of_name[u.name] = u.addr
            if u.file and u.file.endswith(".c"): addr_of_name[defined_name(u.file, os.path.basename(u.file)[:-2])] = u.addr
        ovl_texts[prog] = {f: t for f, t in out_texts.items() if "/src/%s/" % prog.lower() in f}
        ovl_arity[prog] = {}
        for n, k in _global_defs(ovl_texts[prog]).items():
            a = addr_of_name.get(n)
            if a is not None and k > 0: ovl_arity[prog][a] = max(ovl_arity[prog].get(a, 0), k)
        for a, k in ovl_arity[prog].items(): arity_addr[a] = max(arity_addr.get(a, 0), k)
    base = {f: t for f, t in out_texts.items() if re.search(r"/src/(main0|x000)/", f)}
    for n, k in _global_defs(base).items():
        a = canon.get(n)
        if a is not None and k > 0: arity_addr[a] = max(arity_addr.get(a, 0), k)
    def fallback_for(table, arity=arity_addr):
        """Makes the function that gives how many arguments a name takes."""
        def fb(n):
            """How many arguments a name takes, by its address."""
            if isinstance(n, int): return arity.get(n, 0)      # an address (forward_short_calls' by_addr)
            a = table.get(n)
            if a is None:
                m = re.match(r"(?:func|FUN)_([0-9A-Fa-f]{8})$", n)
                a = int(m.group(1), 16) if m else None
            return arity.get(a, 0)
        return fb
    # the SYSTEM overlays overlap each other's addresses (and name their functions by address), so each one is
    # forwarded as its own group after the rest: its calls resolve among its own definitions first (the
    # `<PROG>_` renames), and an overlay address falls back to that overlay's arity, not another overlay's
    for prog in ovls:
        for f in ovl_texts[prog]: out_texts.pop(f)
    nfwd, gdefs = forward_short_calls(out_texts, None, fallback_for(canon))
    for prog in ovls:
        ovl_arity[prog].update({a: k for a, k in arity_addr.items() if not (OVL_BASE <= a < OVL_END)})
        nfwd += forward_short_calls(ovl_texts[prog], gdefs, fallback_for(canon, ovl_arity[prog]), prog + "_")[0]
        out_texts.update(ovl_texts[prog])
    for prog, t in area_texts.items():              # each area resolves names among its own definitions first
        nfwd += forward_short_calls(t, gdefs, fallback_for(asyms[prog]))[0]
        out_texts.update(t)
    for dst, txt in out_texts.items():
        if not os.path.exists(dst) or open(dst, errors="replace").read() != txt:
            open(dst, "w").write(txt)
    print("gen_port: %d short calls get the caller's incoming arguments (PORT_ARG)" % nfwd)
    with open(os.path.join(outdir, "sources.cmake"), "w") as f:
        f.write("set(PORT_GAME_SOURCES\n%s)\n" % "".join("  %s\n" % p for p in files))
        f.write("set(PORT_GAME_SOURCES_T24\n%s)\n" % "".join("  %s\n" % p for p in files24))
    with open(os.path.join(outdir, "funcmap.c"), "w") as f:
        f.write("/* generated by port/tools/gen_port.py */\n#include \"port_runtime.h\"\n")
        for a, n in fmap: f.write("extern void %s(void);\n" % n)
        f.write("const PortFunc port_funcmap[] = {\n")
        for a, n in sorted(fmap): f.write("  {0x%08X, (void *)%s, \"%s\"},\n" % (a, n, n))
        f.write("};\nconst int port_funcmap_count = %d;\n" % len(fmap))
        # overlay set: header id (first word of the file, at 0x800E8028 while resident) and the functions
        import sysovl
        ids = {}
        for prog in ovls:
            fn = os.path.join(ROOT, "game", sysovl.SYSOVL[prog][0])
            ids[prog] = int.from_bytes(open(fn, "rb").read(4), "little") if os.path.exists(fn) else 0
        hand = handwritten_ovl_funcs()
        for prog in ovls:                  # asm-only overlay functions translated by hand in port/runtime
            for u in U[prog]:
                n = prog + "_" + u.name
                if n in hand and not any(e[2] == n for e in ovlmap): ovlmap.append((prog, u.addr, n))
        for _, _, n in ovlmap: f.write("extern void %s(void);\n" % n)
        f.write("const PortOvlFunc port_ovlmap[] = {\n")
        for prog, a, n in sorted(ovlmap, key=lambda e: (ids[e[0]], e[1])):
            f.write("  {0x%02X, 0x%08X, (void *)%s, \"%s\"},\n" % (ids[prog], a, n, n))
        f.write("  {0, 0, 0, 0}\n};\nconst int port_ovlmap_count = %d;\n" % len(ovlmap))
        f.write("const PortOvl port_ovls[] = {\n%s  {0, 0}\n};\n" % "".join(
            "  {0x%02X, \"%s\"},\n" % (ids[p], p) for p in ovls))
        # area overlays: the area resident in RAM is recognised by signature words (area_signatures); per area
        # the native code of every varying address (port_lookup)
        alist = ["X000"] + list(areas) if areas else []
        ents = sorted(set((alist.index(p), a, n or x000_native.get(a)) for p, a, n in areamap
                          if (n or x000_native.get(a))))
        for n in sorted(set(e[2] for e in ents)): f.write("extern void %s(void);\n" % n)
        f.write("const PortAreaFunc port_areamap[] = {\n%s  {0, 0, 0}\n};\nconst int port_areamap_count = %d;\n" % (
            "".join("  {%d, 0x%08X, (void *)%s},\n" % e for e in ents), len(ents)))
        sigs = area_signatures(alist) if alist else {}
        f.write("const PortArea port_areas[] = {\n%s  {0, 0, {{0, 0}}}\n};\nconst int port_areas_count = %d;\n" % (
            "".join("  {%d, \"%s\", {%s}},\n" % (i, p, ", ".join("{0x%08X, 0x%08X}" % w for w in sigs[p]))
                    for i, p in enumerate(alist)), len(alist)))
        va = sorted(vary) + sorted(set(a for p, a, n in areamap))
        f.write("const unsigned int port_vary_addrs[] = {\n%s  0};\nconst int port_vary_count = %d;\n" % (
            "".join("  0x%08X,\n" % a for a in sorted(set(va))), len(set(va))))
    with open(os.path.join(outdir, "vary.txt"), "w") as f:
        for a in sorted(set(vary) | set(a for p, a, n in areamap)): f.write("%08X\n" % a)
    # symbol -> address table for the link step
    with open(os.path.join(outdir, "symaddr.txt"), "w") as f:
        for n, a in sorted(canon.items()): f.write("%s %08X\n" % (n, a))
        for n, a in sorted(renamed.items()): f.write("%s %08X\n" % (n, a))
        for prog in ovls:
            for u in U[prog]: f.write("%s_%s %08X\n" % (prog, u.name, u.addr))
        for prog in areas:
            for u in U[prog]: f.write("%s_%s %08X\n" % (prog, u.name, u.addr))
    with open(os.path.join(outdir, "asm_aliases.txt"), "w") as f:
        for n, e in sorted(ASM_ALIASES.items()): f.write("%s %s\n" % (n, e))
    with open(os.path.join(outdir, "unitnames.txt"), "w") as f:
        for prog in progs:
            for u in U[prog]: f.write("%08X %s\n" % (u.addr, u.name))
    with open(os.path.join(outdir, "libaddrs.txt"), "w") as f:      # Psy-Q code (hardware access): never interpreted
        for prog in progs:
            for u in U[prog]:
                if u.lib: f.write("%08X\n" % u.addr)
    with open(os.path.join(outdir, "ovl_funcnames.txt"), "w") as f:
        for prog in list(ovls) + list(areas):
            for u in U[prog]: f.write("%s\n" % u.name)
    code = []
    for prog in ("MAIN0", "X000"):
        for u in U[prog]: code.append((u.addr, u.addr + u.size))
    with open(os.path.join(outdir, "code_ranges.txt"), "w") as f:
        for a, e in sorted(code): f.write("%08X %08X\n" % (a, e))
    print("gen_port: %d sources (%s), %d mapped functions, %d overlay-set functions, %d per-file renames"
          % (len(files) + len(files24), " ".join(list(progs) + list(ovls) + list(areas)), len(fmap), len(ovlmap), len(renamed)))
    if areas:
        print("gen_port: areas: %d varying X000 functions, %d area functions compiled, %d area dispatch entries"
              % (len(vary), len(area_units), len(areamap)))


# ---------------------------------------------------------------------------------------------------------------
# version branches (`#if defined(VERSION_SCUS_94236)` ...): the port of one version keeps that version's branch only
_VDEF = re.compile(r"(!?)\s*defined\s*\(?\s*(VERSION_\w+)\s*\)?")


def _version_cond(expr, macro):
    """True/False for a condition made only of [!]defined(VERSION_X) joined by || or && (no mixing), else None"""
    e = re.sub(r"/\*.*?\*/|//.*$", "", expr).strip()
    if not e or "VERSION_" not in e: return None
    while e.startswith("(") and e.endswith(")") and e.count("(") == 1: e = e[1:-1].strip()
    if "||" in e and "&&" in e: return None
    parts = re.split(r"\|\||&&", e)
    vals = []
    for prt in parts:
        prt = prt.strip()
        while prt.startswith("(") and prt.endswith(")") and prt.count("(") == 1: prt = prt[1:-1].strip()
        m = _VDEF.fullmatch(prt)
        if not m: return None
        v = m.group(2) == macro
        vals.append(not v if m.group(1) else v)
    return any(vals) if "||" in e else all(vals)


def strip_versions(text, macro):
    """text with the branches of `#if/#ifdef/#ifndef/#elif/#else` on VERSION_ macros that are not taken for `macro`
    (None: PAL, no version macro) blanked, and the directives of those decided conditionals blanked too; lines are
    kept (line numbers stay); conditionals on anything else are left as they are."""
    out = []
    stack = []      # per #if: [decided?, any branch taken, this branch active, parent active]
    active = True
    for line in text.split("\n"):
        d = line.strip()
        m = re.match(r"#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$", d)
        if m:
            kw, rest = m.group(1), m.group(2)
            if kw in ("if", "ifdef", "ifndef"):
                if kw == "if": c = _version_cond(rest, macro)
                else:
                    nm = rest.strip().split()[0] if rest.strip() else ""
                    c = (nm == macro if kw == "ifdef" else nm != macro) if nm.startswith("VERSION_") else None
                if c is None:
                    stack.append([False, False, True, active]); out.append(line if active else ""); continue
                stack.append([True, c, c, active]); active = active and c; out.append(""); continue
            if not stack: out.append(line); continue
            top = stack[-1]
            if kw == "elif":
                if not top[0]: out.append(line if top[3] else ""); continue
                c = _version_cond(rest, macro)
                if c is None: sys.exit("gen_port: strip_versions: a version #if chain continued by another condition: %s" % d)
                top[2] = c and not top[1]; top[1] = top[1] or c
                active = top[3] and top[2]; out.append(""); continue
            if kw == "else":
                if not top[0]: out.append(line if top[3] else ""); continue
                top[2] = not top[1]; top[1] = True
                active = top[3] and top[2]; out.append(""); continue
            if kw == "endif":
                stack.pop(); out.append("" if top[0] or not top[3] else line)
                active = top[3]; continue
        out.append(line if active else "")
    return "\n".join(out)


_AUDITED = set()


def fix_audit(src, old, path, macro=None):
    """port/fixes.txt branch audit: warn when a fix's text is found only in branches the build does not compile
    (a fix written against the PAL branch of a file whose version branch spells the code differently lands
    nowhere).  True when the text is in compiled code."""
    if "VERSION_" not in src: return True
    live = strip_versions(src, macro)
    if old in filter_src(live) or old in live: return True
    if (path, old) not in _AUDITED:
        _AUDITED.add((path, old))
        print("gen_port: WARNING port/fixes.txt: %r of %s is only in an inactive #if VERSION_ branch (%s build): no effect"
              % (old[:60], os.path.relpath(path, ROOT), macro or "PAL"))
    return False


def version_text(src):
    """the `// D.<SERIAL> value` directives of tools/units.py version_source applied (FLAGS/CC/HEADERS/AS)"""
    t = src
    for d in ("FLAGS", "CC", "HEADERS", "AS"):
        m = re.search(r"^//\s*%s\.%s\s+(.*)$" % (d, PV.SERIAL), t, re.M)
        if not m: continue
        t = re.sub(r"(?m)^//\s*%s\s.*$" % d, "", t)
        val = m.group(1).strip()
        t = re.sub(r"(?m)^//\s*%s\.%s\s.*$" % (d, PV.SERIAL), "" if val == "default" else "// %s %s" % (d, val), t)
    return t


def vdefined_name(path, stem, macro):
    """tools/units.py defined_name over the version's code only (a file whose version branch defines another
    name: src/updateA00FarBackdropWest.c builds the USA function as FUN_8012236c)"""
    t = strip_versions(version_text(open(path, errors="replace").read()), macro)
    if re.search(r"\b%s\s*\(" % re.escape(stem), t): return stem
    m = re.search(r"\.globl\s+(\w+)", t)
    if m: return m.group(1)
    names = re.findall(r"^([A-Za-z_][\w \t*]*?\b(\w+)\s*\([^;]*\)\s*(?:\n\s*)?\{)", t, re.M)
    names = [n for head, n in names if not head.startswith("static")] or [n for head, n in names]
    return names[0] if names else stem


def _nm(paths, nm="mipsel-linux-gnu-nm"):
    """Lists the symbols of many object files."""
    out = ""
    for i in range(0, len(paths), 400):
        out += subprocess.run([nm, "-A"] + paths[i:i + 400], capture_output=True, text=True).stdout
    return out


def version_objects():
    """{(version prog, addr): {"U": {name}, "D": {name: (type, value)}, "A": {name: value}}} of the linked objects
    of the version's full link (build/<ver>/full/obj/<prog>__<ADDR>.link.o): the names the object leaves undefined
    (`name__ADDR` when tools/build_full.py renamed one to the address it means in this object), the names it
    defines (renamed `name__ADDR` when another unit defines the same name) and its absolute symbols (scratchpad)"""
    d = os.path.join(PV.FULL, "obj")
    files = sorted(f for f in os.listdir(d) if f.endswith(".link.o") and not f.startswith("data_"))
    out = {}
    for l in _nm([os.path.join(d, f) for f in files]).split("\n"):
        m = re.match(r"(.*?\.link\.o):(?:([0-9a-f]{8})\s+(\w)|\s+(U))\s+(\S+)$", l)
        if not m: continue
        k = re.match(r"(\w+?)__([0-9A-F]{8})\.link\.o$", os.path.basename(m.group(1)))
        if not k: continue
        e = out.setdefault((k.group(1), int(k.group(2), 16)), {"U": set(), "D": {}, "A": {}, "L": set()})
        n = m.group(5)
        if m.group(4): e["U"].add(n); continue
        v, t = int(m.group(2), 16), m.group(3)
        if t in "aA": e["A"][n] = v
        elif t.isupper(): e["D"][n] = (t, v)
        elif RETAIL_NAME.match(n): e["L"].add(n)      # (a static table of the file: its address is the ELF's)
    return out


def prog_symbols(prog):
    """{name: address} of a version program: the PROVIDEs of its full link, then the globals its ELF defines"""
    out = dict(provides(prog))
    elf = os.path.join(PV.FULL, PV.vprog(prog) + ".elf")
    if os.path.exists(elf):
        for l in subprocess.run(["mipsel-linux-gnu-nm", elf], capture_output=True, text=True).stdout.split("\n"):
            w = l.split()
            if len(w) == 3 and w[1].isupper() and w[1] in "TDBRGSAW": out.setdefault(w[2], int(w[0], 16))
            elif len(w) == 3 and RETAIL_NAME.match(w[2]): out.setdefault(" local", {}).setdefault(w[2], set()).add(int(w[0], 16))
    return out


def sources_version(outdir, progs, ovls=(), areas=()):
    """sources() for a version other than PAL (port/tools/portver.py): every version unit with C is one native
    function.  A shared PAL file can build several units of a version (template reuse: one PAL file whose code has
    the same shape calls other targets per unit); it is compiled once per unit, each copy with the names its linked
    object resolved (tools/build_full.py renames `name__ADDR` per object): a name whose address is not the one the
    port links that name to is renamed `name__ADDR` in that copy, and a second definition of a name is renamed
    `name__ADDR` (the unit's address).  Inactive version branches are blanked before anything else (so the fixes
    and the address resolver only see the code the version compiles)."""
    FIXES.update(load_fixes())
    from units import units, defined_name
    U = units()
    make_includes(outdir)
    macro = PV.MACRO
    objs = version_objects()
    allp = list(progs) + [p for p in ovls if p not in progs] + [p for p in areas if p not in progs]
    psyms = {p: prog_symbols(p) for p in allp}
    canon = {}
    canon_prog = {}                    # name -> the program whose full link gave it (function or data: symkind.txt)
    for p in list(progs) + [p for p in ovls if p not in progs]:
        for n, a in psyms[p].items():
            if n != " local" and n not in canon: canon[n] = a; canon_prog[n] = p
    vary, area_units, areamap = area_plan(U, areas, ovls) if areas else ({}, [], [])
    # the units compiled, in order: base programs, SYSTEM overlays, areas
    picked = []
    for prog in progs:
        for u in U[prog]:
            if not u.file or not u.file.endswith(".c"): continue
            stem = os.path.basename(u.file)[:-2]
            if u.lib and stem not in LIB_KEEP and u.name not in LIB_KEEP: continue
            if GAME_SKIP_RE.match(stem) or GAME_SKIP_RE.match(u.name): continue
            name = vdefined_name(u.file, stem, macro)
            # a template file built for a function the port's runtime / shims define (USA SsInitHot from StopCARD.c,
            # CdSync from playerPushOutOfObjectBoxThunk.c): theirs
            if prog == "MAIN0" and u.lib is False and u.name != name and u.name in native_defs() and u.addr >= PV.LIB_FROM: continue
            picked.append((prog, u, stem, name, "base"))
    for prog in ovls:
        for u in U[prog]:
            if u.file and u.file.endswith(".c"):
                stem = os.path.basename(u.file)[:-2]
                picked.append((prog, u, stem, vdefined_name(u.file, stem, macro), "ovl"))
    for prog, u in area_units:
        stem = os.path.basename(u.file)[:-2]
        picked.append((prog, u, stem, vdefined_name(u.file, stem, macro), "area"))
    # native names: one per unit
    nuse0 = {}
    for prog, u, stem, name, kind in picked: nuse0[u.file] = nuse0.get(u.file, 0) + 1
    used, native, own = {}, {}, {}
    native_addr = {}                       # native name of a base program -> its address
    for prog, u, stem, name, kind in picked:
        base = name
        if kind != "base": base = prog + "_" + name
        elif prog == "X000" and u.addr in vary: base = "X000_" + name
        elif name == "main": base = "port_game_main"     # the version's main(): runtime/main.c calls it
        elif u.name != name and not re.match(r"(?:func|FUN)_[0-9A-Fa-f]{8}", u.name) and nuse0[u.file] > 1 and u.name not in native_defs():
            base = u.name                                 # a template file's copy: the version function's own name
        nm = base if used.get(base, u.addr) == u.addr else "%s__%08X" % (base, u.addr)
        used[nm] = u.addr; native[(prog, u.addr)] = nm
        if kind != "base": own.setdefault(prog, {})[u.addr] = nm
        else: native_addr[nm] = u.addr
    nuse = {}
    for prog, u, stem, name, kind in picked: nuse[u.file] = nuse.get(u.file, 0) + 1
    # the function that starts at an address of MAIN0 / the shared X000 code: its native name (or, without C, the
    # unit's name: a Psy-Q shim, a stub); a name the object resolved to such an address is defined to it directly
    func_at = {}
    for prog in ("MAIN0", "X000"):
        for u in U.get(prog, []): func_at.setdefault(u.addr, u.name)
    for (prog, a), nm in native.items():
        if prog in ("MAIN0", "X000"): func_at[a] = nm
    for a in vary: func_at.pop(a, None)                 # (per area: the dispatch thunk of the address)
    # the scratchpad names (`.set` in every object, config/<ver>/spad_remap.txt applied): one table for the version
    spad = {}
    for ob in objs.values():
        for n, v in ob["A"].items():
            if 0x1F800000 <= v < 0x1F800400: spad.setdefault(n, v)
    addr_named = re.compile(r"(?:D|DAT|func|FUN|jtbl|PTR|LAB|PTR_DAT)_([0-9A-Fa-f]{8})$")
    def effective(n):
        """the address the port links the plain name n to"""
        a = native_addr.get(n)
        if a is None: a = canon.get(n)
        if a is None: a = spad.get(n)
        if a is None and addr_named.match(n): a = int(addr_named.match(n).group(1), 16)   # (gen2: by its number)
        return a
    files, files24, files26, fmap, ovlmap = [], [], [], [], []
    out_texts, area_texts, ovl_texts = {}, {}, {}
    renamed = {}
    x000_native = {}
    stems_seen = set()
    for prog, u, stem, name, kind in picked:
        key = (prog.lower(), stem)
        dst = os.path.join(outdir, "src", prog.lower(), (stem if key not in stems_seen else "%s__%08X" % (stem, u.addr)) + ".c")
        stems_seen.add(key)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        dropped = []
        raw = open(u.file, errors="replace").read()
        src = strip_versions(version_text(raw), macro)
        txt = filter_src(src, dropped, canon)
        check_retail_rewrites(txt, u.file)
        whole = filter_src(raw) if FIXES.get(os.path.relpath(u.file, ROOT)) else ""
        for old, new in FIXES.get(os.path.relpath(u.file, ROOT), []):
            if old not in txt:          # only in another version's branch (also after the fixes before it): audit
                if old in whole:
                    fix_audit(raw, old, u.file, macro); whole = whole.replace(old, new); continue
                sys.exit("gen_port: port/fixes.txt: %r not found in %s" % (old, u.file))
            txt = txt.replace(old, new); whole = whole.replace(old, new)
        if name in dropped: print("gen_port: %s is MIPS asm only: needs a port shim" % name)
        nat = native[(prog, u.addr)]
        ob = objs.get((PV.vprog(prog), u.addr))
        psy = psyms[prog]
        if ob is None:
            # no object of the full link (one kept as asm only because its data overlap leaves one too): the names it
            # calls are the program's own symbols (its playerClingJumpRelease was a stub, not X001_playerClingJumpRelease)
            ob = {"U": set(), "D": {}, "A": {}, "L": set()}
            if kind != "base":
                body = re.sub(r"/\*.*?\*/|//[^\n]*", "", txt, flags=re.S)
                ob["U"] = {n for n in set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", body))
                           if n != name and n in psy and psy[n] in own.get(prog, {})}
        defs = {}
        if nat != name: defs[name] = nat
        if prog == "X000" and u.addr in vary: x000_native[u.addr] = nat
        # the other globals the object defines (helpers of a multi-function file, data)
        for n, (t, v) in ob["D"].items():
            mm = re.match(r"(\w+?)__([0-9A-F]{8})$", n)
            bn = mm.group(1) if mm else n
            if bn == name or bn in defs: continue
            if t == "T":
                a = u.addr + v
                if kind != "base": defs[bn] = "%s_%s__%08X" % (prog, bn, a)
                elif nuse[u.file] > 1 or mm or (bn in native_addr and native_addr[bn] != a): defs[bn] = "%s__%08X" % (bn, a)
                tgt = defs.get(bn, bn)
                if kind == "base":
                    fmap.append((a, tgt)); native_addr.setdefault(tgt, a)
                elif kind == "ovl": ovlmap.append((prog, a, tgt))
            elif nuse[u.file] > 1 and bn not in canon and not RETAIL_NAME.match(bn):
                defs[bn] = "%s__%08X" % (bn, u.addr)        # file data of a copy: its own
        # the names it refers to, at the addresses the matching link gave them
        refs = {}
        for n in ob["U"]:
            mm = re.match(r"(\w+?)__([0-9A-F]{8})$", n)
            if mm: refs[mm.group(1)] = int(mm.group(2), 16)
            elif n in psy: refs[n] = psy[n]
            elif n in canon: refs[n] = canon[n]
        for n in ob["L"]:                          # its static tables: where the ELF placed that name (when unique)
            mm = re.match(r"(\w+?)__([0-9A-F]{8})$", n)
            if mm: refs[mm.group(1)] = int(mm.group(2), 16); continue      # (a unit the link left out: tools/build_full.py)
            ls = psy.get(" local", {}).get(n, ())
            if len(ls) == 1: refs[n] = next(iter(ls))
        for n, v in ob["A"].items():               # scratchpad names (`.set`): only the ones the file declares
            if re.match(r"D_1F80[0-9A-Fa-f]{4}$", n) or re.search(r"extern[^;]*\b%s\b" % re.escape(n), src):
                refs.setdefault(n, v)
        for n, a in sorted(refs.items()):
            if n in defs or n == name: continue
            tgt = own.get(prog, {}).get(a)
            if tgt:
                if tgt != n: defs[n] = "%s /* @%08X */" % (tgt, a)    # (the annotation: PORT_ARG forwarding by address)
                continue
            eff = effective(n)
            if eff == a:
                # the address is right but the function there carries another native name (JP: the symbol file names
                # PAL's gameMainTask func_80019608_slps01144, and the shared C calls it by the PAL name)
                # Only when the native there is address-named (func_80019608_slps01144) or a shim: a native with a
                # proper name of its own is aliased by gen2's link (USA: `#define freeEffectObject ObjFree` reached
                # functions.h's `void freeEffectObject(s32*)` and clashed with the file's own ObjFree prototype)
                if a in func_at and func_at[a] != n and n not in native_defs() \
                        and (func_at[a] in native_defs() or not re.match(r"(?:func|FUN)_[0-9A-Fa-f]{8}", n)
                             and re.match(r"(?:func|FUN)_[0-9A-Fa-f]{8}", func_at[a])) \
                        and (kind == "base" or not (OVL_BASE <= a < OVL_END)):
                    defs[n] = "%s /* @%08X */" % (func_at[a], a)
                continue
            if eff is None:
                canon[n] = a; canon_prog[n] = prog      # a name only this object knows: its address
                continue
            if a in func_at and func_at[a] != n and (kind == "base" or not (OVL_BASE <= a < OVL_END)):
                defs[n] = "%s /* @%08X */" % (func_at[a], a); continue         # a function of MAIN0 / shared X000: by its own name
            defs[n] = "%s__%08X" % (n, a); renamed[defs[n]] = a; canon_prog[defs[n]] = prog
        dtxt = "".join("#define %s %s\n" % (n, t) for n, t in sorted(defs.items()))
        # the names this copy links (its renames, its object's references, then the version's tables): two names of
        # one address (LIST_COUNTER / LIST_COUNTER_S) become volatile, or playerTryTalkToNpc loops past its list
        def addr_of(n, defs=defs, refs=refs, psy=psy):
            if n in defs:
                m = re.search(r"__([0-9A-F]{8})$|@([0-9A-F]{8})", defs[n])
                if m: return int(m.group(1) or m.group(2), 16)
            if n in refs: return refs[n]
            a = psy.get(n) if n != " local" else None
            return effective(n) if a is None else a
        txt = volatile_aliases(txt, addr_of)
        txt = '#include "port_prelude.h"\n%s#line 1 "%s"\n' % (dtxt, os.path.relpath(u.file, ROOT)) + txt
        hm = re.search(r"^//\s*HEADERS\s+(\S+)", src[:800], re.M)
        hs = hm.group(1) if hm else None
        if hs not in (None, "tomba24", "tomba26"): sys.exit("gen_port: unknown header set " + hs)
        {None: files, "tomba24": files24, "tomba26": files26}[hs].append(dst)
        if name not in dropped:
            if kind == "ovl": ovlmap.append((prog, u.addr, nat))
            elif kind == "base" and not (prog == "X000" and u.addr in vary): fmap.append((u.addr, nat))
        if kind == "area": area_texts.setdefault(prog, {})[dst] = txt
        elif kind == "ovl": ovl_texts.setdefault(prog, {})[dst] = txt
        else: out_texts[dst] = txt
    # area dispatch: the area units' native names (deduplicated) replace area_plan's
    areamap = [(p, a, (own.get(p, {}).get(a) if n else None)) for p, a, n in areamap]
    # short calls (PORT_ARG): base programs together, each SYSTEM overlay and each area as its own group
    arity_addr = {}
    def native_arity(texts, rev, zero=False):
        """{address: parameters} of the definitions of texts: a file defines the name it spells (overheadPlayerHandler)
        and its header #defines it to the native name (I0NFO2_overheadPlayerHandler), whose address rev knows"""
        out = {}
        for f, t in texts.items():
            hdr = t[:max(0, t.find("#line 1 "))]
            ren = dict(re.findall(r"^#define (\w+) (\w+)", hdr, re.M))
            for n, k in _global_defs({f: t}).items():
                a = rev.get(ren.get(n, n))
                if a is None: a = rev.get(n)
                if a is not None and (k > 0 or zero): out[a] = max(out.get(a, 0), k)
        return out
    area_arity = {}
    for prog, t in area_texts.items():
        # (zero kept: an area function of no parameters overrides another area's arity at its address)
        area_arity[prog] = native_arity(t, {v: a for a, v in own.get(prog, {}).items()}, True)
        for a, k in area_arity[prog].items():
            if k > 0: arity_addr[a] = max(arity_addr.get(a, 0), k)
    ovl_arity = {}
    for prog, t in ovl_texts.items():
        ovl_arity[prog] = native_arity(t, {v: a for a, v in own.get(prog, {}).items()})
        for a, k in ovl_arity[prog].items(): arity_addr[a] = max(arity_addr.get(a, 0), k)
    for n, k in _global_defs(out_texts).items():
        a = native_addr.get(n, canon.get(n))
        if a is not None and k > 0: arity_addr[a] = max(arity_addr.get(a, 0), k)
    # a template copy defines its file's name under the unit's native one (`#define probeGrabPointInBoxA
    # probeGrabPointInBoxB`): its arity belongs to that address too (playerGrabCat4Type01 passed nothing)
    for a, k in native_arity(out_texts, {n: a for n, a in native_addr.items()}).items():
        arity_addr[a] = max(arity_addr.get(a, 0), k)
    def fallback_for(table, arity=arity_addr):
        """Makes the function that gives how many arguments a name takes."""
        def fb(n):
            """How many arguments a name takes, by its address."""
            if isinstance(n, int): return arity.get(n, 0)      # an address (forward_short_calls' by_addr)
            a = table.get(n)
            if a is None:
                m = re.match(r"(?:func|FUN)_([0-9A-Fa-f]{8})$", n) or re.match(r"\w+?__([0-9A-F]{8})$", n)
                a = int(m.group(1), 16) if m else None
            return arity.get(a, 0)
        return fb
    allnames = dict(canon); allnames.update(native_addr)
    nfwd, gdefs = forward_short_calls(out_texts, None, fallback_for(allnames))
    for prog, t in ovl_texts.items():
        ovl_arity[prog].update({a: k for a, k in arity_addr.items() if not (OVL_BASE <= a < OVL_END)})
        names = dict(allnames); names.update({v: a for a, v in own.get(prog, {}).items()})
        nfwd += forward_short_calls(t, gdefs, fallback_for(names, ovl_arity[prog]), prog + "_")[0]
        out_texts.update(t)
    for prog, t in area_texts.items():
        names = dict(allnames); names.update({v: a for a, v in own.get(prog, {}).items()})
        # the areas share their addresses: an address this area defines has this area's arity, not the largest of
        # every area's function there (Rev 0: X004's AnimAdvanceWithBox at 8011F5D8 took another area's 2)
        arity = dict(arity_addr); arity.update(area_arity.get(prog, {}))
        nfwd += forward_short_calls(t, gdefs, fallback_for(names, arity))[0]
        out_texts.update(t)
    for dst, txt in out_texts.items():
        if not os.path.exists(dst) or open(dst, errors="replace").read() != txt:
            open(dst, "w").write(txt)
    print("gen_port: %d short calls get the caller's incoming arguments (PORT_ARG)" % nfwd)
    for n, v in spad.items(): canon.setdefault(n, v)    # (symaddr.txt: gen2's link aliases them into port_scratch)
    # function or data, by what the program that gave the name has at its address (gen2's link otherwise guesses from
    # the overlay function starts: TITLE_MENU_GLYPHS, O0PTSUB0 data at 0x800E95E4, is X000's updateEggShellPiece)
    starts = {p: set(u.addr for u in U.get(p, [])) for p in allp}
    # an area shares X00's prefix only: the X00 functions from AREA_OWN on are AREA00's own (a00TornadoStep at
    # 0x80118CD8 made X017's WATERFALL_HINT_NPC_DEFS a function, linked to its dispatch thunk)
    for p in areas: starts[p] |= set(a for a in starts.get("X000", set()) if a < PV.AREA_OWN)
    # X00's link names the area functions its code calls by address (playerInitMode's FUN_801212a0 = X01's
    # playerInitAreaHook 0x801205D8): a function, reached through its dispatch thunk, not X000 image data
    area_starts = set(u.addr for p in areas for u in U.get(p, []) if u.addr >= PV.AREA_OWN)
    # ... but only for a function name: an X000 datum whose address another version's area uses for a function stays
    # data (Rev 0: KOMA_PIG anim D_8013A21C sits at 0x80139CB0, X001's checkPuppyRumorNpcTalk; made a function, it was
    # linked to the dispatch thunk and the Village's koma pig read the thunk's code as its animation: a crash on PC)
    area_fn = lambda n: bool(re.match(r"(?:FUN|func|thunk_FUN)_[0-9A-Fa-f]{8}$", n.split("__")[0])) or not re.match(
        r"(?:D|DAT|PTR|PTR_DAT|jtbl|data)_[0-9A-Fa-f]{8}$|[A-Z][A-Z0-9_]*$", n.split("__")[0])
    with open(os.path.join(outdir, "symkind.txt"), "w") as f:
        for n, a in sorted(list(canon.items()) + list(renamed.items())):
            p = canon_prog.get(n)
            if p is None or (p == "MAIN0" and OVL_BASE <= a < OVL_END): continue
            fn = a in starts.get(p, ()) or (p != "MAIN0" and a in starts["MAIN0"]) or (p == "X000" and a in area_starts and area_fn(n))
            f.write("%s %s\n" % (n, "F" if fn else "D"))
    write_tables(outdir, progs, ovls, areas, U, files, files24, files26, fmap, ovlmap, areamap, x000_native, vary,
                 canon, renamed, area_units)


def write_tables(outdir, progs, ovls, areas, U, files, files24, files26, fmap, ovlmap, areamap, x000_native, vary,
                 canon, renamed, area_units):
    """the generated tables of sources_version() (the same files sources() writes)"""
    import sysovl
    fm, fs = {}, set()
    for a, n in fmap:
        if a not in fm and n not in fs: fm[a] = n; fs.add(n)
    fmap = sorted(fm.items())
    om, seen = [], set()
    for e in ovlmap:
        if (e[0], e[1]) not in seen and e[2] not in seen: om.append(e); seen.add((e[0], e[1])); seen.add(e[2])
    ovlmap = om
    with open(os.path.join(outdir, "sources.cmake"), "w") as f:
        f.write("set(PORT_GAME_SOURCES\n%s)\n" % "".join("  %s\n" % p for p in files))
        f.write("set(PORT_GAME_SOURCES_T24\n%s)\n" % "".join("  %s\n" % p for p in files24))
        f.write("set(PORT_GAME_SOURCES_T26\n%s)\n" % "".join("  %s\n" % p for p in files26))
        f.write("set(PORT_VERSION_DEFS %s)\n" % PV.MACRO)
    with open(os.path.join(outdir, "funcmap.c"), "w") as f:
        f.write("/* generated by port/tools/gen_port.py */\n#include \"port_runtime.h\"\n")
        for a, n in fmap: f.write("extern void %s(void);\n" % n)
        f.write("const PortFunc port_funcmap[] = {\n")
        for a, n in fmap: f.write("  {0x%08X, (void *)%s, \"%s\"},\n" % (a, n, n))
        f.write("};\nconst int port_funcmap_count = %d;\n" % len(fmap))
        ids = {}
        for prog in ovls:
            fn = os.path.join(ROOT, "game", sysovl.SYSOVL[prog][0])
            ids[prog] = int.from_bytes(open(fn, "rb").read(4), "little") if os.path.exists(fn) else 0
        for _, _, n in ovlmap: f.write("extern void %s(void);\n" % n)
        f.write("const PortOvlFunc port_ovlmap[] = {\n")
        for prog, a, n in sorted(ovlmap, key=lambda e: (ids[e[0]], e[1])):
            f.write("  {0x%02X, 0x%08X, (void *)%s, \"%s\"},\n" % (ids[prog], a, n, n))
        f.write("  {0, 0, 0, 0}\n};\nconst int port_ovlmap_count = %d;\n" % len(ovlmap))
        f.write("const PortOvl port_ovls[] = {\n%s  {0, 0}\n};\n" % "".join(
            "  {0x%02X, \"%s\"},\n" % (ids[p], p) for p in ovls))
        alist = ["X000"] + list(areas) if areas else []
        ents = sorted(set((alist.index(p), a, n or x000_native.get(a)) for p, a, n in areamap
                          if (n or x000_native.get(a))))
        for n in sorted(set(e[2] for e in ents)): f.write("extern void %s(void);\n" % n)
        f.write("const PortAreaFunc port_areamap[] = {\n%s  {0, 0, 0}\n};\nconst int port_areamap_count = %d;\n" % (
            "".join("  {%d, 0x%08X, (void *)%s},\n" % e for e in ents), len(ents)))
        sigs = area_signatures(alist) if alist else {}
        f.write("const PortArea port_areas[] = {\n%s  {0, 0, {{0, 0}}}\n};\nconst int port_areas_count = %d;\n" % (
            "".join("  {%d, \"%s\", {%s}},\n" % (i, p, ", ".join("{0x%08X, 0x%08X}" % w for w in sigs[p]))
                    for i, p in enumerate(alist)), len(alist)))
        va = sorted(vary) + sorted(set(a for p, a, n in areamap))
        f.write("const unsigned int port_vary_addrs[] = {\n%s  0};\nconst int port_vary_count = %d;\n" % (
            "".join("  0x%08X,\n" % a for a in sorted(set(va))), len(set(va))))
    with open(os.path.join(outdir, "vary.txt"), "w") as f:
        for a in sorted(set(vary) | set(a for p, a, n in areamap)): f.write("%08X\n" % a)
    with open(os.path.join(outdir, "symaddr.txt"), "w") as f:
        for n, a in sorted(canon.items()): f.write("%s %08X\n" % (n, a))
        for n, a in sorted(renamed.items()): f.write("%s %08X\n" % (n, a))
        for prog in list(ovls) + list(areas):
            for u in U[prog]: f.write("%s_%s %08X\n" % (prog, u.name, u.addr))
    with open(os.path.join(outdir, "asm_aliases.txt"), "w") as f:
        for n, e in sorted(ASM_ALIASES.items()): f.write("%s %s\n" % (n, e))
    with open(os.path.join(outdir, "unitnames.txt"), "w") as f:
        for prog in progs:
            for u in U[prog]: f.write("%08X %s\n" % (u.addr, u.name))
    with open(os.path.join(outdir, "libaddrs.txt"), "w") as f:
        for prog in progs:
            for u in U[prog]:
                if u.lib: f.write("%08X\n" % u.addr)
    with open(os.path.join(outdir, "ovl_funcnames.txt"), "w") as f:
        for prog in list(ovls) + list(areas):
            for u in U[prog]: f.write("%s\n" % u.name)
    with open(os.path.join(outdir, "code_ranges.txt"), "w") as f:
        for a, e in sorted((u.addr, u.addr + u.size) for prog in ("MAIN0", "X000") for u in U[prog]):
            f.write("%08X %08X\n" % (a, e))
    print("gen_port: %d sources (%s; version %s), %d mapped functions, %d overlay-set functions, %d per-file renames"
          % (len(files) + len(files24) + len(files26), " ".join(list(progs) + list(ovls) + list(areas)), PV.VER,
             len(fmap), len(ovlmap), len(renamed)))
    if areas:
        print("gen_port: areas: %d varying X000 functions, %d area functions compiled, %d area dispatch entries"
              % (len(vary), len(area_units), len(areamap)))


def volatile_aliases(txt, addr_of=None):
    """One address under two data names in a file (D_1F80019E and its typed alias D_1F80019Es): gcc assumes distinct
    globals never alias, so a loop that decrements one and tests the other keeps the test in a register forever
    (playerTryTalkToNpc).  Every extern declaration of such names becomes volatile (both names, so the accesses keep
    their order).  Named globals are grouped by the address addr_of(name) gives them (tools/rename_data.py made
    D_1F80019E / D_1F80019Es LIST_COUNTER / LIST_COUNTER_S, or renamed only one of a pair): without it the data
    names made playerTryTalkToNpc loop past its list again (signal 11 on Square in 40 rooms of the sweep)."""
    groups = {}
    for full, addr in re.findall(r"\b((?:D|DAT)_([0-9A-Fa-f]{8})\w*)\b", txt):
        if "__" in full: continue
        groups.setdefault(addr.upper(), set()).add(full)
    if addr_of:
        for n in set(re.findall(r"\b[A-Za-z_]\w*\b", " ".join(re.findall(r"^[ \t]*extern\b[^;{(]*;", txt, re.M)))):
            if "__" in n or re.match(r"(?:D|DAT)_[0-9A-Fa-f]{8}", n): continue
            a = addr_of(n)
            if a is not None: groups.setdefault("%08X" % a, set()).add(n)
    names = set(n for g in groups.values() if len(g) > 1 for n in g)
    if not names: return txt
    def fix(m):
        """Changes the declaration of the names that need it."""
        decl = m.group(0)
        hit = [n for n in names if re.search(r"\b%s\b" % re.escape(n), decl)]
        if not hit: return decl
        if "," in decl:     # several declarators: one declaration each (`extern T *a, b[];` -> `extern T *a; extern T b[];`)
            parts = decl.rstrip().rstrip(";").split(",")
            m0 = re.search(r"(\**\s*)\b\w+\s*(?:\[[^\]]*\]\s*)*$", parts[0])
            if not m0: return decl
            spec = parts[0][:m0.start()]
            return " ".join(fix1(spec.rstrip() + " " + d.strip() + ";", hit) for d in [parts[0][m0.start():]] + parts[1:])
        return fix1(decl, hit)
    def fix1(decl, hit):
        """Changes one declaration."""
        for n in hit:
            decl = re.sub(r"(?<![\w*])(\*?\s*)\b(%s)\b(?=\s*(?:\[[^\]]*\])*\s*[;,=])" % re.escape(n),
                          lambda k: k.group(1) + "volatile " + k.group(2), decl)
        return decl
    return re.sub(r"^[ \t]*extern\b[^;{(]*;", fix, txt, flags=re.M)


def _blank(s):
    """comments and string/char literals replaced by spaces (positions kept)"""
    sp = lambda m: re.sub(r"[^\n]", " ", m.group(0))
    s = re.sub(r"/\*.*?\*/", sp, s, flags=re.S)
    s = re.sub(r"//[^\n]*", sp, s)
    s = re.sub(r'"(?:[^"\\\n]|\\.)*"', lambda m: '"' + " " * (len(m.group(0)) - 2) + '"', s)
    return re.sub(r"'(?:[^'\\\n]|\\.)*'", lambda m: "'" + " " * (len(m.group(0)) - 2) + "'", s)


def _blank_versions(s):
    """the other versions' definitions (`#if defined(VERSION_SLPM_80165)` ... `#elif defined(VERSION_...)` branches,
    the demo / Japanese variants with their own parameter lists) replaced by blank lines, so the arity of a
    function is that of the PAL definition (the `#else` branch, or an unconditional one)"""
    out, depth, skip = [], [], False
    for line in s.split("\n"):
        d = line.strip()
        if d.startswith("#if"):
            depth.append(bool(re.match(r"#\s*if\s+defined\s*\(\s*VERSION_", d)))
            skip = any(depth)
        elif d.startswith("#elif") and depth:
            depth[-1] = bool(re.match(r"#\s*elif\s+defined\s*\(\s*VERSION_", d))
            skip = any(depth)
        elif d.startswith("#else") and depth:
            depth[-1] = False
            skip = any(depth)
        elif d.startswith("#endif") and depth:
            depth.pop()
            skip = any(depth)
        out.append("" if skip else line)
    return "\n".join(out)


def _nparams(p):
    """How many parameters are in a list, or -1 when it is open."""
    p = p.strip()
    if p in ("", "void"): return 0
    if "..." in p: return -1
    depth, n = 0, 1
    for c in p:
        if c == "(": depth += 1
        elif c == ")": depth -= 1
        elif c == "," and depth == 0: n += 1
    return n


_DECL_PRE = re.compile(r"\s*(?:extern\s+|static\s+)?(?:const\s+|volatile\s+)*[A-Za-z_]\w*(?:\s+\w+)*[\s\*]+$")
_KEYWORDS = ("return", "else", "case", "do", "goto")


def _global_defs(texts):
    """Finds the functions and variables that the sources define."""
    out = {}
    for f, t in texts.items():
        for m in re.finditer(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(([^;{)]*(?:\([^)]*\)[^;{)]*)*)\)\s*\{", _blank(t), re.M):
            if m.group(1) in ("if", "while", "for", "switch", "return") or m.group(0).lstrip().startswith("static"): continue
            out.setdefault(m.group(1), _nparams(m.group(2)))
    return out


def forward_short_calls(texts, base_defs=None, fallback=None, prefix=None):
    """Register-carried arguments (see port/tools/arity_check.py): a call that passes fewer arguments than the
    callee's definition takes relies on $a0-$a3 still holding a value, most often the caller's own incoming
    argument.  Each missing argument i becomes PORT_ARG(i), the caller's incoming stack argument i (on i386 the
    slot exists even when the caller declares fewer parameters: it is what *its* caller pushed, so pass-through
    chains of dispatchers keep working).  The file's prototypes of the callee become unprototyped `f()`."""
    blank = {f: _blank(t) for f, t in texts.items()}
    vblank = {f: _blank_versions(t) for f, t in blank.items()}
    gdefs, ldefs = {}, {}
    own = {}
    for f, t in vblank.items():
        ldefs[f] = {}
        for m in re.finditer(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\(([^;{)]*(?:\([^)]*\)[^;{)]*)*)\)\s*\{", t, re.M):
            if m.group(1) in ("if", "while", "for", "switch", "return"): continue
            ldefs[f].setdefault(m.group(1), _nparams(m.group(2)))
            if not m.group(0).lstrip().startswith("static"): own.setdefault(m.group(1), _nparams(m.group(2)))
    gdefs = dict(base_defs or {}); gdefs.update(own)
    total = 0
    for f, t in blank.items():
        defs = dict(gdefs); defs.update(ldefs[f])
        edits, protos = [], set()
        macros = set(re.findall(r"^\s*#\s*define\s+(\w+)", t[max(0, t.find("#line 1 ")):], re.M))
        # the port's renames: a per-file address rename or a SYSTEM overlay prefix hides the definition the call
        # means; an area prefix (X0nn_) does not (texts of one area are forwarded together)
        # means; an area prefix (X0nn_) does not (texts of one area are forwarded together), nor the prefix of
        # the SYSTEM overlay whose texts are forwarded as a group (`prefix`)
        macros |= set(m.group(1) for m in re.finditer(r"^#define (\w+) (\w+)$", t[:max(0, t.find("#line 1 "))], re.M)
                      if not re.match(r"X0\d\d_", m.group(2)) and not (prefix and m.group(2) == prefix + m.group(1)))
        # per-file address renames (`#define fa fa__8013839C`): the arity of what that address is
        by_addr = dict((m.group(1), int(m.group(2), 16)) for m in
                       re.finditer(r"^#define (\w+) \1__([0-9A-F]{8})$", t[:max(0, t.find("#line 1 "))], re.M))
        # (another version: `#define n native /* @ADDR */`, a name its linked object resolved to that function;
        # read in the file's own text: blanking erased the comment, and with it every such call's forwarded
        # arguments in the USA / Rev 0 builds, e.g. updateStaticDecorModel's f1(o) lost o)
        raw = texts[f]
        by_addr.update((m.group(1), int(m.group(2), 16)) for m in
                       re.finditer(r"^#define (\w+) \w+ /\* @([0-9A-F]{8}) \*/$", raw[:max(0, raw.find("#line 1 "))], re.M))
        for m in re.finditer(r"(?<![\w.>])(\w+)\s*\(", t):
            n = m.group(1)
            if fallback and n not in ldefs[f] and n not in macros:
                fb = fallback(n)
                if fb > defs.get(n, 0): defs[n] = fb
            if fallback and n in by_addr and n not in ldefs[f]:
                # by its address itself: a name "func_ADDR" can be another function's name in the version's tables
                fb = fallback(by_addr[n])
                if fb > 0:
                    if defs.get(n, 0) <= 0 or n in macros: defs[n] = 0
                    defs[n] = max(defs[n], fb)
                    macros.discard(n)
            if defs.get(n, 0) <= 0 or n in macros: continue
            ls = t.rfind("\n", 0, m.start()) + 1
            pre = t[ls:m.start()]
            if (_DECL_PRE.match(pre) and pre.split()[0] not in _KEYWORDS) or re.match(r"\s*(extern|typedef)\b", pre):
                le = t.find("\n", m.start())
                if t[m.start():le if le >= 0 else len(t)].rstrip().endswith(";"): protos.add(n)
                continue
            i = m.end() - 1
            depth, k, empty, end = 0, 1, True, None
            for j in range(i, min(len(t), i + 4000)):
                c = t[j]
                if c == "(": depth += 1
                elif c == ")":
                    depth -= 1
                    if depth == 0: end = j; break
                elif c == "," and depth == 1: k += 1
                elif not c.isspace() and depth >= 1 and j > i: empty = False
            if end is None: continue
            k = 0 if empty else k
            if k >= defs[n]: continue
            edits.append((end, ("" if k == 0 else ", ") + ", ".join("PORT_ARG(%d)" % a for a in range(k, defs[n]))))
            protos.add(n)
        if not edits: continue
        total += len(edits)
        txt = texts[f]
        for pos, ins in sorted(edits, reverse=True):
            txt = txt[:pos] + ins + txt[pos:]
        for n in protos:
            # (not a statement: `else f(...);` / `return f(...);` would look like a declaration)
            txt = re.sub(r"(^[ \t]*(?!(?:else|return|case|do|goto)\b)(?:extern\s+)?[A-Za-z_][\w \t\*]*\b%s\s*)\([^;{()]*(?:\([^)]*\)[^;{()]*)*\)(\s*;)" % re.escape(n),
                         r"\1()\2", txt, flags=re.M)
            # declarations with several declarators: `extern void a(T *), n(T *);`
            txt = re.sub(r"^([ \t]*extern\b[^;={]*?[,\s\*]%s\s*)\([^;{()]*\)(?=[^;{]*;)" % re.escape(n), r"\1()", txt, flags=re.M)
        texts[f] = txt
    return total, gdefs


_NATIVE_DEFS = None
def native_defs():
    """the function names port2/runtime/*.c and port2/shims/*.c define (Psy-Q replacements such as SquareRoot0)"""
    global _NATIVE_DEFS
    if _NATIVE_DEFS is None:
        _NATIVE_DEFS = set()
        for d in ("runtime", "shims"):
            dp = os.path.join(ROOT, "port2", d)
            for fn in (sorted(os.listdir(dp)) if os.path.isdir(dp) else ()):
                if fn.endswith(".c"):
                    _NATIVE_DEFS.update(re.findall(r"^\w[\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{", open(os.path.join(dp, fn), errors="replace").read(), re.M))
    return _NATIVE_DEFS


def handwritten_port2_funcs():
    """{address: name} of the `func_XXXXXXXX(` definitions of port2/runtime/*.c: game functions translated by hand
    for the native port (main0_handwritten.c, x000_handwritten.c)."""
    out = {}
    d = os.path.join(ROOT, "port2", "runtime")
    for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if not f.endswith(".c"): continue
        for m in re.finditer(r"^\w[\w \t\*]*?\b((?:func|FUN)_([0-9A-Fa-f]{8}))\s*\([^;]*$", open(os.path.join(d, f)).read(), re.M):
            out.setdefault(int(m.group(2), 16), m.group(1))
    return out


def handwritten_ovl_funcs():
    """Overlay functions the port defines by hand (port/runtime/ovl_*.c): <PROG>_<name>(...) definitions."""
    out = set()
    d = os.path.join(ROOT, "port", "runtime")
    for f in os.listdir(d):
        if f.startswith("ovl_") and f.endswith(".c"):
            out |= set(re.findall(r"^\w[\w \t\*]*?\b([A-Z0-9]+_\w+)\s*\([^;]*$", open(os.path.join(d, f)).read(), re.M))
    return out


def link(outdir, nm, objlist):
    """Writes the tables that join the compiled port with the game's data."""
    import bisect
    syms = {}
    for l in open(os.path.join(outdir, "symaddr.txt")):
        n, a = l.split(); syms[n] = int(a, 16)
    code = [tuple(int(x, 16) for x in l.split()) for l in open(os.path.join(outdir, "code_ranges.txt"))]
    starts = [c[0] for c in code]

    def is_code(a):
        """Checks if an address is inside a function."""
        i = bisect.bisect_right(starts, a) - 1
        return i >= 0 and code[i][0] <= a < code[i][1]
    native_by_addr = {}
    for l in open(os.path.join(outdir, "funcmap.c")):
        m = re.match(r'\s*\{0x([0-9A-F]+), \(void \*\)(\w+)', l)
        if m: native_by_addr[int(m.group(1), 16)] = m.group(2)
    unitname = {}
    for l in open(os.path.join(outdir, "unitnames.txt")):
        a, n = l.split(); unitname.setdefault(int(a, 16), n)
    defined, undefined, data_defined, port_defined = set(), set(), set(), set()
    objs = [l.strip() for l in open(objlist) if l.strip()]
    r = ""
    for i in range(0, len(objs), 400):
        r += subprocess.run([nm, "-A"] + objs[i:i + 400], capture_output=True, text=True).stdout
    for l in r.split("\n"):
        parts = l.split()
        if len(parts) != 3: continue
        o, t, n = parts
        if t == "U":
            if "@" not in n and not n.startswith("__imp_"): undefined.add(n)   # Win32 imports (_Name@N) are the DLL's
            continue
        if t.isupper(): defined.add(n)
        if "/gen/src/" not in o:
            if t.isupper(): port_defined.add(n)
        elif t in "DBRCGS": data_defined.add(n)
    undefined -= defined
    ld, thunks = [], []
    funcnames = set(unitname.values()) | set(l.strip() for l in open(os.path.join(outdir, "ovl_funcnames.txt")))
    is_func_name = lambda n: n in funcnames or n.split("__")[0] in funcnames
    import sysovl
    ovl_re = re.compile(r"(?:%s|X0\d\d)_\w" % sysovl.PROG_RE)
    vp = os.path.join(outdir, "vary.txt")
    vary = set(int(l, 16) for l in open(vp) if l.strip()) if os.path.exists(vp) else set()
    data_name = lambda n: re.match(r"(?:D|DAT|PTR|PTR_DAT|jtbl)_", n)
    asm_alias = dict(l.rstrip("\n").split(" ", 1) for l in open(os.path.join(outdir, "asm_aliases.txt")) if l.strip())

    def addr_of(n):
        """Address of a symbol, by its table or by its name."""
        if n in syms: return syms[n]
        m = re.match(r"(?:func|FUN|D|DAT|jtbl|LAB|PTR|PTR_DAT)_([0-9A-Fa-f]{8})$", n)
        if not m:   # typed aliases of an address in the area C: D_1F8002DCx, DAT_1f800310p, D_8009C960A ...
            m = re.match(r"(?:D|DAT)_([0-9A-Fa-f]{8})[A-Za-z_]\w*$", n)
        return int(m.group(1), 16) if m else None
    for n in sorted(undefined):
        if n.startswith(("port_", "__", "_GLOBAL_OFFSET")): continue
        a = addr_of(n)
        if n in asm_alias:
            ld.append("%s = %s;" % (n, asm_alias[n])); continue
        if ovl_re.match(n):                # overlay-set function without native code: dispatch at call time
            thunks.append((n, a)); continue
        if a in vary and not data_name(n):  # a function that differs between the area overlays: dispatch
            thunks.append((n, a)); continue
        if a is not None and a in native_by_addr and native_by_addr[a] in defined:
            ld.append("%s = %s;" % (n, native_by_addr[a]))
        elif a is not None and unitname.get(a) in defined and unitname[a] != n:   # e.g. FUN_80063ffc -> SetGeomScreen shim
            ld.append("%s = %s;" % (n, unitname[a]))
        elif a is not None and (not is_code(a) or (0x800E8028 <= a < 0x80140000 and not is_func_name(n))) and \
                not (0x800E8028 <= a < 0x80140000 and n.startswith(("func_", "FUN_"))):
            # (inside the overlay region a name is data unless it names a function: the overlays share the region)
            ld.append("%s = 0x%08X;" % (n, a))
        else:
            thunks.append((n, a))
    # data a game C file defines but that lives in the retail image: use the retail copy
    twice = []
    for n in sorted(data_defined - port_defined):
        a = addr_of(n)
        # (inside the overlay region X000's code ranges say nothing about an area's data: D_80133B5C is a table
        # of X004 that X000 has code at)
        if a is not None and (not is_code(a) or (OVL_BASE <= a < OVL_END and data_name(n))) and \
                n not in native_by_addr.values():
            ld.append("%s = 0x%08X;" % (n, a)); twice.append(n)
    # Such a name is now defined twice: by the object and by syms.ld.  The ELF link binds every reference, the
    # defining object's own included, to the syms.ld address; a COFF object resolved its own references
    # section-relative at assembly time, so on Windows the defining file reads and writes its native copy while
    # the rest of the game uses the retail one (the queueLoadList bug of retail_definition).  retail_definition
    # rewrites the definitions it recognises; what is left here is a definition it did not (an asm("name")
    # label, a declaration over several lines, a header): list it so the Windows build can be checked.
    if twice:
        print("gen_port: %d retail-named data still defined by a game object (COFF binds the defining file's own "
              "references to its copy): %s" % (len(twice), " ".join(twice)))
    with open(os.path.join(outdir, "syms.ld"), "w") as f:
        f.write("/* generated by port/tools/gen_port.py: retail addresses and aliases */\n")
        f.write("\n".join(ld) + "\n")
    # code the port does not have natively: a weak thunk that asks the runtime at call time (function of the area
    # overlay loaded now, or a logging stub).  port/shims/*.c override them with strong definitions.
    with open(os.path.join(outdir, "thunks.S"), "w") as f:
        f.write("/* generated by port/tools/gen_port.py */\n.text\n")
        for i, (n, a) in enumerate(thunks):
            # .type is ELF only; a COFF weak symbol with a body in the same file is not a definition for the mingw
            # ld, so the Windows thunks are plain globals linked last (--allow-multiple-definition: shims win)
            f.write((".globl %s\n%s:\n" if "mingw" in nm else ".weak %s\n.type %s,@function\n%s:\n") % ((n, n) if "mingw" in nm else (n, n, n)))
            f.write("  pushl $.Lname%d\n  pushl $0x%08X\n  call port_resolve_call\n  addl $8, %%esp\n  jmp *%%eax\n" % (i, a or 0))
        # retail address -> native function for every unit the port defines by its own name (game C and shims):
        # the MIPS interpreter (runtime/mips_interp.c) calls these natively
        libmap = sorted((a, n) for a, n in unitname.items() if n in defined)
        f.write(".section .rodata\n.globl port_libmap\n.p2align 2\nport_libmap:\n")
        for i, (a, n) in enumerate(libmap): f.write("  .long 0x%08X, %s, .Llib%d\n" % (a, n, i))
        f.write(".globl port_libmap_count\nport_libmap_count: .long %d\n" % len(libmap))
        for i, (a, n) in enumerate(libmap): f.write('.Llib%d: .asciz "%s"\n' % (i, n))
        libs = sorted(int(l, 16) for l in open(os.path.join(outdir, "libaddrs.txt")) if l.strip())
        f.write(".globl port_libaddrs\nport_libaddrs:\n%s" % "".join("  .long 0x%08X\n" % a for a in libs))
        f.write(".globl port_libaddrs_count\nport_libaddrs_count: .long %d\n" % len(libs))
        for i, (n, a) in enumerate(thunks):
            f.write('.Lname%d: .asciz "%s"\n' % (i, n + (" [%s]" % unitname[a] if a in unitname and unitname[a] != n else "")))
    print("gen_port: %d retail addresses/aliases, %d call thunks" % (len(ld), len(thunks)))


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "sources":
        a[1] = os.path.abspath(a[1]); os.makedirs(a[1], exist_ok=True)
        import sysovl
        ps = [p.upper() for p in a[2:]] or ["MAIN0", "X000"]
        isarea = lambda p: re.match(r"X0\d\d$", p) and p != "X000"
        sources(a[1], [p for p in ps if p not in sysovl.SYSOVL and not isarea(p)], [p for p in ps if p in sysovl.SYSOVL],
                [p for p in ps if isarea(p)])
    elif a and a[0] == "link":
        link(a[1], a[2], a[3])
    else:
        sys.exit(__doc__)
