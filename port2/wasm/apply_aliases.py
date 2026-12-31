#!/usr/bin/env python3
"""apply_aliases.py MERGED.ll SYMS.ld OUT.ll: the linker-script aliases of gen2.py (`a = b;`, `a = region + 0x10;`) on the
one-module IR of the wasm32 build (wasm-ld takes no linker script).  A name whose chain ends at a global variable
defined in the module becomes a GlobalAlias at that offset; any other (functions, libc names) is renamed to its
target at every use and its declaration dropped (calls keep their own function type: the wasm backend's
FixFunctionBitcasts adapts arity as the i386 ABI tolerated it)."""
import re, sys
ll_path, ld_path, out_path = sys.argv[1:4]
amap = {}
for l in open(ld_path):
    m = re.match(r"\s*([A-Za-z_][\w.$]*)\s*=\s*([A-Za-z_][\w.$]*)\s*(?:\+\s*(0x[0-9A-Fa-f]+|\d+))?\s*;", l)
    if m: amap[m.group(1)] = (m.group(2), int(m.group(3), 0) if m.group(3) else 0)
# the data image's word for the game's main (0x800163F4) points to runtime/main.c's main(argc, argv), which clang
# names __main_argc_argv on wasm32
amap.setdefault("main", ("__main_argc_argv", 0))
def resolve(n):
    """Follows an alias to the real symbol, adding up the offsets."""
    off, seen = 0, set()
    while n in amap and n not in seen:
        seen.add(n); t, o = amap[n]; off += o; n = t
    return n, off
txt = open(ll_path).read()
lines = txt.split("\n")
# what the module defines / declares
gdef, fdef, decl_line = set(), set(), {}
for i, l in enumerate(lines):
    m = re.match(r'@"?([^"\s=]+)"? = (.*)', l)
    if m:
        rest = m.group(2)
        if re.match(r"(?:\w+ )*external ", rest): decl_line[m.group(1)] = i
        elif " alias " in " " + rest: gdef.add(m.group(1))
        else: gdef.add(m.group(1))
        continue
    m = re.match(r'define [^@]*@"?([^"(\s]+)"?\(', l)
    if m: fdef.add(m.group(1)); continue
    m = re.match(r'declare [^@]*@"?([^"(\s]+)"?\(', l)
    if m: decl_line[m.group(1)] = i
rename, aliases, drop = {}, [], set()
for n in amap:
    if n in gdef or n in fdef: continue          # the module has its own definition (it wins, as with ld)
    if n not in decl_line: continue              # unreferenced
    base, off = resolve(n)
    if base in gdef:
        aliases.append("@%s = alias i8, getelementptr (i8, ptr @%s, i32 %d)" % (n, base, off) if off else "@%s = alias i8, ptr @%s" % (n, base))
        drop.add(decl_line[n])
    elif off == 0:
        rename[n] = base; drop.add(decl_line[n])
    else:
        sys.stderr.write("apply_aliases: %s = %s + %d: base not defined in the module\n" % (n, base, off))
# a rename target that is not declared anywhere (a libc name nobody else calls): declare it as the dropped one was
need = {}
for n, t in rename.items():
    if t not in decl_line and t not in fdef and t not in gdef: need.setdefault(t, decl_line[n])
out = [l for i, l in enumerate(lines) if i not in drop]
for t, i in need.items():
    out.append(re.sub(r'@"?[^"(\s]+"?(?=\()', "@" + t, lines[i], count=1) if lines[i].startswith("declare") else
               re.sub(r'^@"?[^"\s=]+"?', "@" + t, lines[i]))
out += aliases
# (never inside a string constant, c"...": an embedded font's bytes "@h" became "@SfxPlay2")
pat = re.compile(r'(?<= )(c"[^"]*")|@([A-Za-z_][\w$]*)(?![\w.$])')
res = pat.sub(lambda m: m.group(0) if m.group(1) or m.group(2) not in rename else "@" + rename[m.group(2)],
              "\n".join(out))
# The i386 build (gcc) re-extends a short / char argument or return value where it is used; clang's wasm32 code trusts
# the other side's extension (`signext` / `zeroext`), and the game passes ints where the callee declares a short
# (K&R prototypes, aliases with other prototypes: drawNowLoading's pulse index got the unextended word, the frame-1632
# divergence).  Without the attributes the backend extends at the use, as gcc does.  `noundef` goes too: LLVM's
# FixFunctionBitcasts passes undef for the arguments a short call omits (the i386 build reads whatever is there).
# The return attribute of a *definition* stays: with it the callee extends its short / char result itself, as the
# R3000 (and gcc on i386, ARM's AAPCS) does.  Without it a caller that declares the function as returning int got
# the raw 32-bit lane: getScrollOffsetX (s16) computes `r - 0x14` as r + 0xFFEC, and a00LinkAreaModelBlocks
# (`extern int getScrollOffsetX(void)`) took that for a scroll of +65516: AREA00 lost its scenery models whenever the
# camera turned (Tombi grabbing the bending branch).  Callers still re-extend (the call sites lose the attribute).
# The arguments of a *call* keep theirs too: the caller extends (R3000 and i386 gcc both do), and a callee that declares
# the parameter as int does not.  Without it MulNegSin(int, short), called through an `unsigned char` prototype
# (playerStepFlipOntoObject's angle), got 0x110 for 0x10: Tombi hung 26 units under the top of AREA00's stacked rocks.
lines = res.split("\n")
n_ext = n_arg = 0
str_pat = re.compile(r'(?<= )c"[^"]*"')
attr_pat = re.compile(r'(?<= )(c"[^"]*")|\b(?:signext|zeroext|noundef) ')   # (string constants kept as they are)
# (up to the argument list of a call: `call signext i16 @f(`, `call i32 (ptr, ...) @f(`, `call void %5(`)
call_pat = re.compile(r'(\s+(?:%[\w.]+ = )?(?:tail |musttail |notail )?call .*?[@%][\w.$]+\()')
for i, l in enumerate(lines):
    if l.startswith("define "):
        at = l.find("@")
        head, tail = l[:at], l[at:]
        tail, k = re.subn(r"\b(?:signext|zeroext|noundef) ", "", tail)
        head, k2 = re.subn(r"\bnoundef ", "", head)
        lines[i] = head + tail; n_ext += k + k2
    elif (c := call_pat.match(l)):
        head, k = re.subn(r"\b(?:signext|zeroext|noundef) ", "", c.group(1))
        tail, k2 = re.subn(r"\bnoundef ", "", l[c.end():])
        lines[i] = head + tail; n_ext += k + k2; n_arg += len(re.findall(r"\b(?:signext|zeroext) ", tail))
    else:
        lines[i], k = attr_pat.subn(lambda m: m.group(1) or "", l); n_ext += k - len(str_pat.findall(l))
res = "\n".join(lines)
n_ret = len(re.findall(r"(?m)^define [^@\n]*\b(?:signext|zeroext) ", res))
# A function matched as void whose value a caller uses (the console's $v0 still held its last callee's result; the i386
# build gets eax by luck, the wasm build gets 0): each needs a port/fixes.txt rule like showMessageBox's.  Listed here.
voids = set(re.findall(r'^define [^@\n]*?\bvoid @([\w.$]+)\(', res, re.M))
used = set()
for body in re.split(r"\n(?=define )", res):
    for m in re.finditer(r'(%[\w.]+) = (?:tail |musttail |notail )?call [^@\n]*?\b(?:i\d+|ptr) (?:\([^)]*\) )?@([\w.$]+)\(', body):
        if m.group(2) in voids and re.search(re.escape(m.group(1)) + r"\b(?! =)", body[m.end():]): used.add(m.group(2))
if used: print("apply_aliases: WARNING: the value of void functions is used (port/fixes.txt them): " + " ".join(sorted(used)))
open(out_path, "w").write(res)
print("apply_aliases: %d signext / zeroext / noundef attributes dropped, %d definitions keep their return extension, "
      "%d call arguments theirs" % (n_ext, n_ret, n_arg))
print("apply_aliases: %d renames, %d data aliases, %d new declarations" % (len(rename), len(aliases), len(need)))
