#!/usr/bin/env python3
"""patch_w2c.py W2CDIR: what the PS1 code needs from wasm2c's generated module (tombi-impl.h), as the i386
runtime's fault handlers give it:
  - the null page: an effective address below 64 KB (nothing of the image lives there: wasm-ld --global-base=65536)
    is the same byte of port_ram (the BIOS area), as runtime/lowmem.c emulates it after a SIGSEGV;
  - division by zero (and INT_MIN / -1) gives the R3000 result instead of a trap (lowmem.c's SIGFPE handler);
  - call_indirect does not check the function type: the game calls through pointers with other prototypes and the
    native ABI (x86-64 SysV, AAPCS64: integer arguments in registers) tolerates the arity mismatch as i386 did."""
import os, re, sys
d = sys.argv[1]
p = os.path.join(d, "tombi-impl.h")
s = open(p).read()
def rep(old, new):
    """Replaces a text of the generated code. Stops if it is not there."""
    global s
    if old not in s: sys.exit("patch_w2c: pattern not found: " + old[:80])
    s = s.replace(old, new, 1)
rep("#define MEM_ADDR(mem, addr, n) &(mem)->data[addr]\n",
    "extern uint64_t port_w2c_low_base;   /* port2/wasm/host.c: linear address of port_ram */\n"
    "#define PORT_W2C_LOW(a) (UNLIKELY((uint64_t)(a) < 0x10000) ? (uint64_t)(a) + port_w2c_low_base : (uint64_t)(a))\n"
    "#define MEM_ADDR(mem, addr, n) &(mem)->data[PORT_W2C_LOW(addr)]\n")
rep("""#define CHECK_CALL_INDIRECT(table, ft, x)                \\
  (LIKELY((x) < table.size && table.data[x].func &&      \\
          func_types_eq(ft, table.data[x].func_type)) || \\
   TRAP(CALL_INDIRECT))""",
    """#define CHECK_CALL_INDIRECT(table, ft, x)                \\
  (LIKELY((x) < table.size && table.data[x].func) || \\
   TRAP(CALL_INDIRECT))""")
rep("""       ? TRAP(DIV_BY_ZERO)                                        \\
       : (UNLIKELY((x) == min && (y) == -1)) ? TRAP(INT_OVERFLOW) \\""",
    """       ? (ut)((x) < 0 ? 1 : -1)                                   \\
       : (UNLIKELY((x) == min && (y) == -1)) ? (ut)(min)          \\""")
rep("""  ((UNLIKELY((y) == 0))      \\
       ? TRAP(DIV_BY_ZERO)   \\
       : (UNLIKELY((x) == min && (y) == -1)) ? 0 : (ut)((x) % (y)))""",
    """  ((UNLIKELY((y) == 0))      \\
       ? (ut)(x)             \\
       : (UNLIKELY((x) == min && (y) == -1)) ? 0 : (ut)((x) % (y)))""")
rep("""#define DIV_U(x, y) DIVREM_U(/, x, y)
#define REM_U(x, y) DIVREM_U(%, x, y)""",
    """#define DIV_U(x, y) ((UNLIKELY((y) == 0)) ? (0 * (x) - 1) : ((x) / (y)))
#define REM_U(x, y) ((UNLIKELY((y) == 0)) ? (x) : ((x) % (y)))""")
open(p, "w").write(s)
# LLVM's FixFunctionBitcasts gives a direct call whose type it cannot adapt a stub that traps
# (`.Lname_bitcast_invalid`); the call goes to the function itself, through the stub's own type: the native ABI
# tolerates the mismatch as the i386 build does
stub_re = re.compile(r"^(\w[\w ]*?) (w2c_tombi_0x2EL(\w+?)_bitcast_invalid(?:0x2E\d+)?)\(w2c_tombi\* instance((?:, \w+ var_p\d+)*)\) \{\n  FUNC_PROLOGUE;\n(?:  [^\n]*\n)*?  UNREACHABLE;\n(?:  [^\n]*\n)*?\}", re.M)
nfix = 0
# the functions the module defines (declared in tombi-impl.h): a stub's target may only exist under the name of
# another export of the same function (wasi-libc's ftello is an alias of __ftello, which wasm2c names 0x5F_ftello)
defined = set(re.findall(r"\b(w2c_tombi_\w+)\(w2c_tombi\*", s))
def resolve(target):
    """Name of a function in the generated code."""
    for cand in ("w2c_tombi_" + target, "w2c_tombi_0x5F_" + target, "w2c_tombi_0x5F0x5F_" + target):
        if cand in defined: return cand
    tails = [n for n in defined if n.endswith("_" + target) and not n.endswith("_bitcast_invalid")]
    if len(tails) == 1: return tails[0]
    sys.exit("patch_w2c: no function for the stub target %s (candidates %s)" % (target, tails[:5]))
for f in sorted(os.listdir(d)):
    if not f.endswith(".c"): continue
    fp = os.path.join(d, f); c = open(fp).read()
    def fix(m):
        """Rewrites one function so that it calls its real target."""
        global nfix
        ret, name, target, params = m.group(1), m.group(2), m.group(3), m.group(4)
        target_fn = resolve(target)
        types = [x.strip().split()[0] for x in params.split(",") if x.strip()]
        names = [x.strip().split()[1] for x in params.split(",") if x.strip()]
        call = "((%s (*)(w2c_tombi*%s))&%s)(instance%s)" % (ret.replace("static ", ""), "".join(", " + t for t in types), target_fn, "".join(", " + n for n in names))
        nfix += 1
        return "%s %s(w2c_tombi* instance%s) {\n  %s%s;\n}" % (ret, name, params, "" if ret.endswith("void") else "return ", call)
    c2 = stub_re.sub(fix, c)
    if c2 != c: open(fp, "w").write(c2)
print("patch_w2c: %d bitcast_invalid stubs forward to their function" % nfix)
# an indirect call passes the CALLING instance, not the one stored in the table entry: the host runs the audio
# callback's mixer pull on a second instance (same memory and table, its own __stack_pointer; host.c), and the table
# entries all name the first one.  (Imported functions in the table ignore their instance argument.)
ind_re = re.compile(r"instance->w2c_T0\.data\[[^\]]+\]\.module_instance")
nind = 0
for f in sorted(os.listdir(d)):
    if not f.endswith(".c"): continue
    fp = os.path.join(d, f); c = open(fp).read()
    c2, k = ind_re.subn("instance", c)
    if k: open(fp, "w").write(c2); nind += k
print("patch_w2c: %d indirect calls pass the calling instance" % nind)
print("patch_w2c: tombi-impl.h patched (null page window, R3000 division, relaxed call_indirect)")
