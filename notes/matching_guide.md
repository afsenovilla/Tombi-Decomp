# Matching guide (for working autonomously)

Goal: write C in `src/<Name>.c` that, compiled with the original toolchain, produces **exactly**
the bytes of the function in the game. Verification: `tools/matchcheck.py` (masks relocations).

## Toolchain (already configured in matchcheck)
- **CC1PSX from Psy-Q 4.3** (GCC 2.7.2.SN.1, Win32 via Wine): `/opt/psyq/cc43/CC1PSX.EXE`, default flags `-O2 -G0`.
- CPPPSX 2.7.2 (DOSBox) for preprocessing; **ASPSX 2.86** (Wine) for assembling.
- The DOS CC1PSX we used at first has a different scheduler: do not use it (`CC1_WINE=0` for tests only).

### Fast native checker (`tools/ncheck.py`)
- old-gcc `gcc-2.7.2-psx` cc1 + maspsx 2.86 + GNU as, no Wine or DOSBox. Install with `tools/setup_native.sh`
  (old-gcc in `/opt/oldgcc`, maspsx in `/opt/maspsx`, `binutils-mipsel-linux-gnu`).
- Runs maspsx with `--expand-div` (signed `/` and `%` get ASPSX's `break 7/6` checks). Reproduces 989 of the 994
  verified functions in seconds: **use it to iterate**
  (`python3 tools/ncheck.py [--score] [--asm] src/<Name>.c`).
- `tools/matchcheck.py` (CC1PSX 4.3 via Wine + ASPSX 2.86) remains the **reference check**.
- Functions ported from psx_tomba include `include/tomba/` headers and are verified with ncheck.

### Per-file compiler (`// CC`)
- Some MAIN0 library-range code (0x8006xxxx..0x8007xxxx) was built with a **newer compiler** (GCC 2.8.1, Psy-Q 4.4):
  the tell-tale is an epilogue `jr $ra; addiu $sp` (filled delay slot) with s-regs saved, which 2.7.2 never emits.
- Mark such a file with a header line `// CC gcc-2.8.1` (the old-gcc release name; no line = `gcc-2.7.2`, the default).
  It is honored by every tool: `ncheck.py` (and so `build_full.py`/`build_report.py`) compile it with
  `/opt/oldgcc/gcc-2.8.1-psx` (installed by `tools/setup_native.sh`), `matchcheck.py` with the CC1PSX of that version
  (`CC1_BY_CC`: `gcc-2.8.1` -> `/opt/psyq/cc44/CC1PSX.EXE`, Psy-Q 4.4, override with `CC1_WINE_281`).
- To test a wip quickly without editing it: `OLDGCC=/opt/oldgcc/gcc-2.8.1-psx python3 tools/ncheck.py --score src/wip/X.c`
  (`OLDGCC` only replaces the default compiler; a `// CC` line always wins).
- Matched this way: FUN_8006911c, func_800692E8, FUN_80069390, func_800693C8, FUN_80069410, func_8006B020.
- **Most of the library is plain gcc-2.7.2 `-O2 -G0`** after all: the Psy-Q sources matched by psx_tomba (#21: libcd
  `c_011.c`, libetc `intr.c`/`intr_vb.c`/`vmode.c`/`vsync.c`, libgte `msc00.c`/`reg12.c`/`reg13.c`, libpress, libsnd
  `ssopenq.c`/`ut_rfb.c`/`ut_roff.c`/`vm_*.c`, libspu `spu.c`/`s_srmp.c`/`sr_gaks.c`) compile byte-identical for PAL with
  the default compiler and `ncheck` (maspsx 2.86 `--expand-div`); psx_tomba builds them with gcc-2.7.2-psx cc1
  `-O2 -G0 -mips1 -mcpu=3000 -funsigned-char` and maspsx `--aspsx-version=2.56` (ASPSX 2.56 = Psy-Q 4.0), no other
  compiler. The 2.8.1 files above remain the exception (a different library build), not the rule.
- **Porting from psx_tomba by bytes**: compile the whole psx_tomba file with the native pipeline, mask the relocations
  and search the masked bytes in `game/MAIN0.EXE`: the hit gives the PAL address and, from the retail `lui/addiu`
  pairs, the PAL address of every file-local `D_xxxxxxxx` extern (rename them; `game.h` globals keep their NTSC
  names, build_full resolves them from the retail bytes). Keep only the target function's definition (other definitions
  become prototypes, `inline` helpers stay as `static inline`, drop file-level `__asm__("nop")`).
  Tools: `tools/tomba_map.py <psx_tomba .c files>` (mapping listing) and `tools/tomba_port.py --batch <listing>`
  (ports every new unique hit, writes `src/<func>.c` on MATCH); `tools/progress.py` reports the matched library
  bytes apart ("Psy-Q matching"), they never enter the game-code percentage.
  `tomba_map.py --bin game/AREA00/X000.BIN` searches an overlay instead of MAIN0.EXE (psx_tomba `overlays/x00` is
  our X000). psx_tomba's headers move on: newer sets live in `include/tomba24` (psx_tomba 3aa3d19, PR #24) and a
  file opts in with a `// HEADERS tomba24` line (ncheck overlays that directory onto include/tomba for that file
  only); refreshing `include/tomba` in place breaks the hand-matched files that declare the same types locally.
  Re-run the mapping after each psx_tomba release: PRs #22-#24 (2026-10-09) gave 6 new functions (3.3 KB, cdLoadTask
  and execCoreOpcode among them); everything else they matched was already matched here (PAL variants included).
  NTSC sources that differ in PAL are a far better start than Ghidra: spawnEventTitle (FUN_8005aa74, score 76 → match)
  and moviePlayerTask (func_8001D6A4, score 24 → match) were closed that way in one session each.

## Work cycle
1. `python3 tools/fn.py <addr>` → assembly (capstone) + Ghidra decompilation.
2. Write `src/<Name>.c`. Mandatory header `// FUNC <addr> <size> [MAIN0|X000]`; optional `// FLAGS -O2 -G0 ...`.
   Objects: `#include "TOBJ.H"` (include/tobj.h). Globals: `extern T DAT_xxxxxxxx;` (the name does not matter).
3. Iterate with `python3 tools/ncheck.py src/<Name>.c [--score] [--asm]`, then confirm with
   `WORK=/opt/psyq/w_<id> WINEPREFIX=/opt/wine python3 tools/matchcheck.py src/<Name>.c [--asm]`
   (`--asm` leaves the .s in `build/`; `--score` gives the distance, 0 = identical). One WORK dir per agent.
4. On `MATCH`: `... matchcheck.py --mark src/<Name>.c` (adds `// MATCHING addr size`); delete `src/wip/<Name>.c` if it existed.
5. If it does not match after ~6 genuinely different attempts: leave the best one in `src/wip/<Name>.c` (without MATCHING) and move on.

## Before starting a function
- **Check the size**: Ghidra cuts functions short when they have a jump table or a `j` to the epilogue. The real end is the
  `jr $ra` followed by the next `addiu $sp,-N`; put the real size in `// FUNC` (FUN_80121fe0: 312, not 144).
- Fragments (starting with an epilogue, using `$sN` without loading it, a stray `j`, <8 B) are not matchable: skip them.
  `notes/todo_match4.csv` lists the pending game functions with splat's boundaries (better than Ghidra's).
- **splat boundaries can also be wrong**: it cuts at jump tables (read the table from the binary: for X000 the file offset
  is `addr - 0x800E8028`) and sometimes merges several small functions. If the next entry is the rest of the same
  function, match the whole range (playerStepThrownOffBite = 172 + 600 B; chainedPartsBendSub0 = 856 B).
- **Brute force scheduling differences**: when only instruction order differs, a small script that tries scalar `X`
  vs array `X[]` per global plus permutations of the statements involved, scored with `ncheck --score`, usually
  finds the match in seconds (func_8002AC68, func_8004C1EC).
- Old wips written for the DOS compiler (char* and hand-computed offsets): it is usually worth rewriting them from scratch
  with TObj/switch; remove `-fno-delayed-branch` and `-g` from their FLAGS.

## Recipes by symptom (GCC 2.7.2 / CC1PSX 4.3)

### Order of global loads relative to stores (the most common)
gcc 2.7 decides aliasing via MEM_IN_STRUCT: a **scalar global** at a fixed address never conflicts with an
"in struct" access (`o->field`, array), so the scheduler **hoists** its load above those stores.
- The game reads the global **after** the stores → declare the global as an array and use `X[0]`
  (`extern int X[];`), or as a struct member (`extern G DAT; DAT.y`), or symbol+offset. This also makes
  a **store** to a global keep its order. (If the array is used 2+ times in the block, its address goes into a register.)
- The game **hoists** it → keep the scalar global and access the object through struct fields (TObj), not `*(short*)(p+off)`.
- Conversely: stores with `char*` casts/raw offsets make gcc reload globals after each store; with TObj
  fields they stay in a register (ObjSpawn).
- For sequential reads through a global pointer use `*DAT_ptr++` (`p[1]` counts as in-struct and gets hoisted).

### Accesses with the address in a register (`lui r; addiu r,lo; lhu 0(r)`)
- A single such access = **volatile at the point of use**: `*(volatile unsigned short *)&DAT` (a volatile extern is not enough),
  or `extern volatile unsigned short DAT[]` + `DAT[0]` (controller at `DAT_8009d670`). A literal address gives `lui+ori` and does not work.
- Two such reads that are not merged = `volatile unsigned short *k = &DAT;` used twice, assigned inside the branch where it is used.
- Base in an s-reg for several fields across calls = local pointer (`unsigned short *g = DAT; g[0]/g[1]`,
  `int *g = &G;` with the first read early in the source).
- Scratchpad struct with base in an s-reg (`lui/addiu sym+0x30`, the rest as `s1-0x30`): `extern S DAT_1f8000c0;` and fields.
- Two `lw` of the same field with no store in between: make ONLY the second read volatile (`*(T *volatile *)&s->f` or
  `*(volatile int *)&o->f`).

### Operand order (`addu`, `or`)
- ASPSX expansion: **literal** address `*(int *)(k + 0x801fd80c)` → `addu at,reg,at`; **extern symbol** → `addu at,at,reg`.
- `x << 2` instead of `x * 4` puts the base first; `(char *)o + idx + 0x64` versus `&arr[idx]`; base as `int`
  and `(T*)(x + code) + 1` keeps the source order. `a + (b+0x10)` ≠ `(a+b)+0x10`.
- `or` in the wrong order: use a different variable as the destination (`m = btn & 0xff0f; btn = a | m;`).
- Pattern `sll; addiu K; addu D` = `(int)&((struct{char pad[K]; int a[1];}*)D)->a[i]`.
- With CC1PSX 4.3, `int + (signed char)field` comes out with swapped operands and the source order does not fix it.

### Parameters (visible in the prologue)
- `move sN,a0` in the delay slot of the first `jal` = `unsigned char` parameter. Duplicate copies (`move s6,s1`),
  `move v1,a1 ... move s1,v1`, or `sll rX,aN,16` without `sra` = `short` parameter (write `x << 16` at the use).
- If `a0`/`a1` is not loaded for a call but still holds the parameter, the function **receives that argument**:
  pass it (`ObjSetAnimFromTable(o)`) and the register allocation gets fixed.
- `move a3,a0; move t0,a1` at the start of a leaf = an expanded `static __inline__` (or a0/a1 used as temporaries).
- An `int` parameter with `(short)` only at the use avoids the early extension. `char *` is read with `lbu`: use `signed char *` for `lb`.
- Address constant passed to a function: `extern char DAT_x[]` (not the literal).

### Branches, switch and shared tails
- `slti`/`bltz` on a value = comparison tree of a **switch**. Separate cases that go to the same body
  ≠ `case 1: case 2:`; add an impossible `case` (`case 99: break;`) or an empty `case 1: break;` to rebuild the tree.
  A 4-case sparse switch that is a jump table in the game: add a dummy `case N:` to force a tablejump.
- **Shared tail** (`j L` with the value in the delay slot and a common `sh/sw`) = the full statement written in
  **each branch** (cross-jumping): `if (a) o->x = 0xf0; else o->x = 0x50;`, a full call per branch, division in each branch.
- A case that jumps into the middle of another (with `sw` in the delay slot of the `j`) = `goto common` with a local assigned in both.
- Fallthrough without `j` = case without `break`. Identical consecutive blocks = duplicated code in the source.
- `bgez; negu; j; sra` = `x < 0 ? -x >> 16 : x >> 16` (shift inside each branch).
- `addiu` in the delay slot of a branch before the if = the full expression is computed before the if.
- `if (call() && inline_attr(o)) return 1;` for a call==0 that jumps straight to the next check.
- Temporaries shared between cases end up in t0/a3: declare them local to the block.

### Loops
- gcc rotates `for(;;){...; if(--n<1) break; ...}`. If the game has the test at the top and a `j` to the start: `loop:` + `goto loop`.
- `lh v0; move sN,v0` with a test on v0 and then `sll v0,n,16; bnez` = local `short n` with `while (n != 0)`.
- Loop pointer whose init comes after the hoisted constants = `e = &arr[i];` inside the loop; `-fno-strength-reduce` removes surplus givs.
- Two consecutive loops with "the same" pointer in different registers = two different variables.

### CSE, constants and types
- Unnecessary `andi x,0xffff` before a bit test = `t % 32 == 0`; use `(t & 0x1f) == 0` if it does not appear.
- A subtraction that gcc folds (`y-(v-8)` → `(y+8)-v`): temporary `unsigned short b = v - 8;` only in that branch.
- Field read after an `sh` of a constant chosen by a condition = two stores in if/else.
- `x ? 2 : 1` into a field = `if (c) *p = 2; else *p = 1;`. 0/1 results without `xori/andi` = inline returning `short`.
- Read the field into an `int` temporary before a truncated subtraction to keep `lhu`; `x %= 10` reuses the quotient of `short q = x/10`.
- Negative `char` constants: `*(signed char *)&o->field = -30;`.
- Hex values like `0x9e-0x74` form a single pp-number because of the `e-`: write the decimal value.
- `addPrim` with masks `0xff000000/0xffffff` = bitfield `struct {unsigned addr:24; unsigned len:8;}`.
- Same global read with `lhu` and with `lh`: two externs with different types and names (the name does not matter).

### Prologue, epilogue and frame
- With CC1PSX 4.3 the epilogue `j $31; addu $sp` (filled delay slot) does come out when only `$ra` is saved;
  with saved s-regs (library 0x8006xxxx) it cannot be reproduced with 4.3: that code was built with a newer compiler.
  Add `// CC gcc-2.8.1` (see "Per-file compiler" above) and recheck; if the score gets worse, it is not that.
- If the game loads a global before `addiu sp` or hoists a constant: store them in locals before the if (`n = g; c = 2;`).
- Frame without saves: an unused `char pad[16];` (16 B) or `char pad;` (8 B). 0x38/0x10 frames without saves are usually inlines.
- Declare locals at the start of the block (in the middle of a block gcc 2.7 has been seen to drop a statement).
- Some functions need `// FLAGS -O1 -G0` (base-reg `sw x,0(v0); sw y,4(v0)`) or `-O2 -G0 -fno-schedule-insns`.

### More recipes (third batch of agents)
- **Inlines everywhere**: copied box/collision code is a `static __inline__` helper; writing it as an inline fixes
  register allocation and tail merging (8012C8EC, 80029CB4). `addu v0,zero,zero` in the delay slot of each failing
  branch followed by `bnez v0` = inline returning a boolean (8012ED60). An inline returning 0/1 whose last test copies a
  variable first = a nested inline, e.g. `fin(r, D - y + 0x30)` with `short r` in the caller. The OT-insertion helper is
  an inline with 5 parameters like `FUN_8004fdc8(a, b, c, d, e)` (fixes the frame size).
- **Loops**: when the game does not hoist constants, write `label: ... if (n) goto label;` instead of do/while; a constant
  the game does hoist = a local assigned before the label (func_800491F0 170 -> 22).
- **Scratchpad addresses** used several times: declare an extern symbol (`extern short D_1F80019E;`) instead of a literal,
  which gcc CSEs into a register with `li/ori`; relocations are masked so the name does not matter.
- **Same global, two externs**: a second scalar name makes gcc reload it after field stores; `[0]` loads stay after field
  stores while scalars hoist; read into temps before the first store to fix the order of two loads (func_80134404).
- **Duplicated case tails** kept separate in the game = the full stores written in every case, not a variable stored after
  the switch. A comparison result computed per case and branched once (`slti; j L`) = a `short` flag + `goto tail`.
  A case that falls into another case's final store: invert the `if` in the other case so the store comes last.
- **Shared tail that is a call**: the full call is written in each branch. One store breaking cross-jumping: use a local
  copy of the pointer for that store only (`S *p = o; p->f = x;`).
- **Extra `move` copy** = an extra pseudo: copy into a temp right before use, give an inline parameter a narrower type,
  assign a ternary to an `int` before passing it as `short`, or declare the variable at function scope (8004E41C).
- **Player struct `D_8009C330`**: a local `p` only for the stores that reuse the old load; later stores as
  `((PL *)D_8009C330)->field`; raw byte stores where the game reloads the pointer. A `sb` through a global pointer
  forces a reload afterwards: order statements so each `sb` closes its group.
- **Small things**: `abs()` gives `bgez; nop; negu` exactly. `case 0 ... 12:` gives `slti 13; bltz`. An 8-byte frame with
  no saves can come from an explicit `(short)` cast on an expression. Pad frames are inconsistent: try several sizes.
  `int + (signed char)field` with swapped operands: copy/declare the int operand as `short`. A loop rereading a flag set by an
  interrupt (`D_8009BCDC`) is `extern volatile int`. `(short)(o->d30 - 2) + r` stops gcc reassociating a constant.
- **Hand-written GTE routines** (80022ABC, 80022630): `gte_*` asm macros, `stsxy3` with fixed offsets, the list parameter
  advanced as `long *f; n = *f++`, and `addPrim` as `t = *ot; *ot = p; p->tag = t | len;`.

### More recipes (fourth batch)
- **Check the wip's logic first** against the constants in delay slots (`beq ...; addiu v0,3` = `step = 3`): several old
  wips matched with a one-line logic fix.
- **Splat cuts big functions at jump tables**: merge the full range (8011D670, 80117CAC, 801236F0, 8012127C = 36+304+572 B)
  and add empty cases (`case 0: case 6: break;`) to recreate the tablejump.
- **Register copies**: an `addu rX,rY,zero` whose copy is used later = re-read the same expression from memory in C
  (`if (P->h <= o->h) o->h = P->h;`), not a local. A missing `move` after an inline result: `r = calc(); s = r; r = 0;`.
  Keep a sign extension in one register by reassigning: `g = n << 16; g >>= 16; g = 0x20 - g;`. Reuse a dead variable
  for a later value to swap two registers. A temp pointer at function scope fixes v0/v1 swaps in `*b++` copies.
- **Declarations**: prototype callees with their real `short` parameters (changes argument setup order). A dead
  `int one = 1` local can stop gcc hoisting a constant. Brute force int/short types of locals with `--score`.
- **Comparisons**: `X > (u16)Y` vs `(u16)Y > X` changes which operand lands in v0/v1. A comparison that computes the
  right-hand side first: write it reversed. `a == K || a == K+1` always folds to `addiu; sltiu`; for `beq; bne` write
  `if (a == K) goto L; if (a == K+1) { L: ... }`.
- **Copies of struct fields**: three consecutive ints as one block (`*(V3 *)&n->d30 = *(V3 *)&n->a`) keeps
  `lw lw lw sw sw sw`. Array of struct `D[i].f` in a loop gives `lui at` per access; separate arrays hoist the base.
- **Shared tails**: `mult` in each `j` delay slot with a shared `mfhi` tail = the division written in each branch. Two
  identical cases scheduled differently: write both in full and read the global as `[0]` in one. A switch jumping into
  another switch's calls: `case N: goto cN;` with labels inside the second switch. A merge block starting with `la`
  leaves a `nop` in the `j` slot: load the table through a local and put the shared code under a label in the second case.
- **Globals and order**: convert several globals to `[0]` at once to fix the order as a block; a `volatile` read needs
  the preceding store to be `volatile` too. A single raw-offset store makes gcc reload a scalar global after it.
- **Inlines**: a 0/1 assigned with branches (`beqz; addu v0,zero,zero` / `j; li v0,1`) = inline returning `short` with
  explicit `return 0` / `return 1`. Frame without saved regs, `move aN,a0` at entry or untruncated copies = (nested)
  `static __inline__`; each level adds frame and copies. Script VM: `p = (u8 *)(g->pc + (int)D_8009D60C)`.
- **Frames**: a frame bigger than the game's can come from `x = -o->f` inside if/else-if (copy the field to a local in
  each branch); a function saving only `$ra` with a bigger frame often needs its params passed straight to a call.

### Matching debt (workarounds to revisit)
Functions that match only thanks to a compiler hint rather than plain C; keep them to a minimum:
- `register int r asm("$17")`: func_800428C0. `__asm__ volatile("nop")` before a loop: func_8006A200.
  `register unsigned char *t asm("$3")` / `register int b asm("$5")` / `register int code asm("$2") = 0x54` plus an
  empty `__asm__("" : : "r"(t))` input keeping the pointer live: subScreenItemListStep and its D0SPSUB3 twin subScreenItemListStep
  (memory card menu step, confirm block).
- Constant loaded as the address of a symbol (`D_31FFFF`): func_8005D4EC.
- Second extern name for the same global: func_8002A0FC, func_8002A258 (and others, see the source comments).
- `__asm__ volatile("")` barrier: func_80112C24. Jump-table data as `__asm__(".word")` (avoid: the full build links that data from the owner's .rodata; a00SectionScrollAdjust had it, now FUNC starts after the tables).
  `volatile` accesses to force order: func_801236F0. Second extern names also in func_800425C4, func_80047AF0,
  func_8002235C, func_80101938, func_8011AD98, charlesTalkCheck. Files holding several small functions merged by splat: chainedPartFrameTo80 (6),
  func_8011F288 (wip, 3).
  `volatile` stores pinning a sunk store (then permute the rest): func_80122724, func_8010E628.

### More recipes (fifth batch)
- **Check first**: `grep -il "^// FUNC <addr>" src/*.c`. Many wips (and five matches this batch) duplicated functions
  already matched under a psx_tomba name.
- **Per-local type brute force** (int/short/ushort/uchar, all locals together, plus `char pad[N]` sizes) closes many
  near-misses outright (FUN_8011116c, FUN_80043c74, FUN_80017b44 134→5).
- **Wrong callee prototype** changes delay slots and registers in the caller: check the callee's matched source or asm
  (`(void)` vs args, `int` vs pointer).
- **Twins/mirrors**: functions with the same opcode sequence or the same globals can share source
  (FUN_8004232c = FUN_8004245c, FUN_80028754 mirrors func_800285EC, box collision 800437E0/800480D4 vs 800482EC).
- **Chain**: scalar vs `X[0]` array per global group (`#define X X_A[0]`), then statement/store permutation,
  then ~400 random permutations for leftover register swaps (func_8001AEB4 56→0, func_8005B624, stopBgm).
- **Delay-slot copies**: `int t = (u8)expr; unsigned char d = t; if (t) ... d ...`; `lh; move; slti` is
  `short r = G; unsigned short v = r; if (r >= K)`; `andi 0xff` + two moves is
  `unsigned int c = (unsigned char)e` with a `short` and an `unsigned short` copy.
- **Same store in both beq and jal delay slots**: write the store again inside the if body (func_800FBDB4).
- **No CSE wanted**: write the full expression again in the test (`a->y - b->y`; `((unsigned)(hy + d) & 0xffff) < 0xc`).
- **Volatile forms**: `extern volatile T X;` gives plain `lui`+`sh`/`lhu` reloads; `*(volatile T *)&X` gives the `la`
  form; casting volatile away only at a compare (`*(unsigned short *)&X == K`) drops an `andi 0xffff`.
- Split `t = A[i] + j` into `t = A[i]; ...; t += j;` and read 2D tables through a row pointer (func_8003F200).
- Read-modify-write of a field (`o->animFrame &= 1`) at the start of the block fixes early load order.
- **Sunk store with an early constant** (func_80108168 / func_80107FCC / func_80108AD0): copy the statement order of the
  matched sibling func_80108708: `f = o->animFrame;` before the stores, zero stores, `b69`, then `S8(o,0xf) = -20`,
  `U8(o,0xa2) = 2`, `o->animFrame = f & 1` last. Look for a matched sibling before brute-forcing.

### More recipes (sixth batch: large functions)
- **ncheck now checks local `j` targets** (they are masked as relocations): a version whose `j` lands elsewhere used to
  print MATCH. Always set your own `WORK` dir for matchcheck; matchcheck compiles tomba-header files to an empty
  function, so ncheck is the reference for those.
- **Cross-jumping**: shared tails after differing constant loads (`li v0,K; j L`) come from writing the full statement
  sequence in every branch, never `goto` + variable. To keep identical tails apart, make them differ (second extern
  name for one callee/table, debt). Wrong-way sharing: write the inner choice as a `switch` with `return` per case.
- **Frame size**: a short local modified in an `if` adds 8 B per spot (use int temps); an inline reading the same
  struct-array field twice adds 8 B per repeat; `{char a[16]; {char b[16];}}` adds exactly 16 B.
- **Order pinning**: raw-offset stores (`S16(o,0x6c) = ...`) pin later loads, in-struct stores do not; a load moving
  above in-struct stores is a plain scalar extern; a store to another field between two reads forces a reload.
- **Hoisting**: gcc 2.7's loop pass decisions are visible with `-dL`; put statements that reuse a value next to each
  other. `-fno-expensive-optimizations` (FLAGS) when the game reloads `lui/addiu` of a symbol at every use.
- **Shapes**: `if (x) f(a,1,0); else f(a,0,0);` gives `beqz; move rX,zero; li rX,1`; `for(;n<6;n++)` when the branch to
  the test has the increment in its delay slot; `if(r>=n) m=r; else m=r+1;` vs `if(r<n) m=r+1; else m=r;` choose
  bnez+move vs beqz/j; repeated per-case code is a `static __inline__` (macros let jump threading merge trees).
- **Search**: hill-climb statement order (move one line to every position) calling ncheck's `build()` in-process
  (~0.15 s per variant); it beats exhaustive permutation.

### More recipes (seventh batch: register allocation and scheduling residue)
- **Read the allocator**: `cc1 -dl -dg` prints per pseudo "used N times across L insns", "dies in N places" and
  preferences. Global-alloc ranks by floor_log2(N)*N/L; a pseudo dying in more than one place never gets a
  local-alloc register. `-dS -dR` dumps show sched1/sched2 ready lists (a ready store always wins over ALU; only a
  dependency holds it back). `-dL` shows loop hoisting ("savings ... moved/not desirable"; threshold ~29, -3 per move).
- **Flip a priority tie without changing code**: reuse a variable for an earlier value (switch selector), move a
  last use earlier, write a cross-jumped tail out in full in every branch, `do {...} while (0)` around one statement
  (debt), read back a just-stored field (debt). Last resort: `register T x asm("$N")` (debt).
- **Preferences**: a parameter preferring a0 pushes other pseudos off a0; copying it into a `char *` used through raw
  offsets drops the preference. Param copies stay at the top only while consecutive; a promoted `short` param breaks
  the run.
- **CSE control**: write the second use as `a - -b`; reassign a temp before re-reading a field to keep both loads;
  the operand order of `&`/`|` between two globals decides which loads first; tree fold reassociates `x+(y+K)`,
  so put K in a variable.
- **Symbols**: ncheck now checks relocated addresses. "address of X differs" means a wrong extern name, wrong struct
  field offsets, or two globals swapped; psx_tomba ports carry NTSC names that must be renamed to PAL addresses.
- **Shapes**: `static __inline__` with direct `return 0/1` keeps branches where jump.c would emit a store-flag;
  `if (c0) goto ret0; ... if (cond) { ret0: return 0; }` for a shared return-0 block; real C loops (not goto loops)
  get loop-depth ref weighting.

### More recipes (eighth batch: area overlays X001..X019)
- **Overlays share families**: before writing an overlay function, compile every matched source of the same size (any
  overlay) at the target address and grep for siblings with the same jal targets; near-copies differ by a constant and
  are not flagged as twins. csv boundaries are often wrong: pieces start mid-function, miss jump-table-only epilogues,
  or are pure jump-table data (every word a 0x80xxxxxx pointer). Walk back to the real prologue and match the range.
- **Player object**: scalar globals 0x800A603C..0x800A6078 are fields of the player TObj `D_800A6038`; access them as
  struct fields to keep their order after struct stores.
- **Setters**: box/anim setters are small static inlines (`setbox(o,a,b,c,d)`, `setanim(o,n)`); the anim set as
  `do { o->anim = a; AnimLoadDuration(o); } while (0)` keeps the a0 copy after earlier stores.
- **Allocation without debt**: reuse an existing function-scope variable for a constant or index (`v = 1;`, `x = rand() & 3`);
  single-set block temps are allocated first; per-loop counters; `t = 8; t -= d;` instead of `t = 8 - d`; a
  short-lived variable per local value.
- **CSE/scheduling**: "only-set-once" temps are placed just before use (block-local temp for late loads, reuse a
  variable to keep a load early); `(p->y.raw >> 16)` breaks CSE of a field the game reloads; a store to another field
  between two stores to the same field keeps both; a label after a duplicated call stops CSE from following the jump;
  `(unsigned char)t == 1` stops CSE propagating the constant.
- **Control flow**: two identical blocks kept apart -> write the full tail in each copy (or reorder one copy's
  statements); fall-through case keeps its own tail copy (macro at end of every case); `set:` label in the last case
  with `o->wac = K; goto set;`; `for (i = 0; (e = &T[i])->x != 0xff; i++)` for a predicted-taken continue; default body
  after the switch with `return` per case; `if (!f()) goto zero; return 2;` keeps branches.
- **Search**: permute the first ~6 statements together with the scalar-vs-`[0]` choice per global; hill-climbing one line
  at a time stalls.

### More recipes (ninth batch: sub-screen overlays, register-allocation residues)
- **Block-scoped temporaries = local-alloc**: a pseudo gets a local-alloc qty only if it is local to one basic block and
  dies exactly once; a function-scope temp reused in two places (two halves of a function, `h %= 10` plus a later read)
  dies twice and goes to global alloc with a different register. Declare each half's temporaries in their own `{ }` block
  (`{ int h, t; unsigned char b; ... }`), including loop variables (`{ unsigned char *q; int k; short y = 0xC8; for ... }`):
  it fixes the s-register ranking too (per-half refs/length), see func_800EA5E8, func_800EB948, func_800EBE6C.
- **Digit splitting**: `h = n / 100; t = n / 10; b = t - h * 10; d[2] = n - t * 10; h %= 10; d[1] = b; d[0] = h;`
  (`b` narrower than int): a value held in a register and stored after the next chain is a temporary; `x %= 10` keeps
  the result in x's register (the final subu ties with the dying input). The 10^7 and 10^6 magic constants coincide,
  so `n / 1000000` reuses the `n / 10000000` mult; write `n / 10` before `n / 100` when the game loads 0x66666667 first.
- **Preheader order**: a hoisted invariant that comes FIRST in the preheader, before the for-init, is a block local
  (`short y = 0xC8`); a biv whose init comes AFTER the hoisted invariants is a giv (`D.x = 8 + k * 10`).
- **Operand order of a commutative op**: cse's fold_rtx moves a register with a KNOWN CONSTANT value (a pointer set to a
  symbol in the same extended block) to the second operand; the expander (expand_binop) swaps a REG second operand with a
  non-REG first one. A HImode sum that must stay first: store it in an `unsigned short s` first
  (`s = o->x + ow; o->x = s + o->ba;`, func_800EF538); a volatile base read that must stay first: read it into a
  pointer variable (`int off = ((int *)P334)[9]; char *p = P334; o->pA0 = p + off;`).
- **Tools**: `-dl` dumps print `Register N used M times across L insns [in block B]` (refs and live length used by both
  allocators) and the post-sched1 order; `-dS` prints the backward list scheduler's ready lists (ties keep LUID order,
  so independent insns come out in source order).

### More recipes (tenth batch: sub-screen overlays, scheduler and allocator mechanics)
- **A load adjacent to its store = a scheduler stall**: sched1 never puts a load right before its consumer unless
  nothing else is ready. Every store before it that is IN-STRUCT (struct field / `X[0]`) is a predecessor of a later
  in-struct load with a varying address (`T[GAME.b30].a`), so those stores stay unready until the load is placed; a
  scalar store never conflicts with such a load and would fill the gap. So when the game shows `lhu v0; sh v0` with
  nothing between, declare the earlier byte stores as fields of a struct (subScreenUseItem case 0x84: D_8009CD98..9E).
- **"Birthing" constants**: a pseudo set exactly once (`li 3`, a load of a scalar) gets LAUNCH_PRIORITY when it
  becomes ready (sched.c adjust_priority) and lands right before its consumer; a pseudo with two sets keeps priority 1
  and sinks to the earliest free cycle (func_800ED0C4: `i1 = 3` moves `li 3` to the game's spot). The position of a
  `li` in the final code is then a sched2 hoist bounded by the register's previous use (`li v0,14` right after the
  `sb v0` that frees v0), so read a constant's position as "which register did it get", not as RTL order.
- **Early load of a scalar**: a plain scalar global sinks next to its first use (priority 1, launched); a second
  extern name declared `volatile int` read into a block temp (`int x = D_80111128_v;`) keeps the `lui/lw` form and
  is placed early (func_800ED0C4, score 49 -> 30). `*(volatile *)&X` gives the `la` form instead.
- **Related-value base register**: `lui s2; addiu s2,&X.attr` + `sw v0,0xe(s2)` for another field of the same struct
  is cse's related-value rewrite: the later field must be a member of the SAME extern struct as the one whose
  address is in the register; fields the game stores with absolute `lui at; sh` are separate externs, otherwise gcc
  keeps the struct base in an extra s-reg across the loop (subScreenDraw: the Text struct keeps x/attr/font only;
  that fixed the frame 0x98/s5 -> 0x90/s0-s4).
- **One pointer per loop**: a function-scope `Slot *s` reused by eight loops is one pseudo with a huge live length
  (lowest priority, last s-reg); the game's s0/s1/s2 per loop means a block-scoped pointer per loop. Same for the
  `unsigned char *q; int i` of digit loops (memCardFillSaveData 359 -> 182; the index form `dg[i]` gives i -> t1).
- **gcc 2.8.1 sched.c** (same algorithm as 2.7.2) is readable at
  `raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-2.8.1/gcc/sched.c`; true_dependence canonicalizes a
  register address with its known constant (reg_known_value), so a `(mem (reg))` whose reg was set once to a
  symbol never conflicts with other symbols, while a pointer set twice conflicts with everything in-struct.

### More recipes (eleventh batch: operand order of `addu base,idx`, 2-set constants)
- **Where the index goes in `base + idx`** (gcc 2.7.2 expand, before any cse): an array/pointer index inside a
  dereference (`p[i].b`, `(p + i)->b`, EXPAND_SUM context) is expanded as `(plus (mult i 4) p)`: the MULT is put
  FIRST, so the addu is `addu idx,base` whatever cse knows. An assignment `p += i` / `q = p + i` / `(char *)p + (i << 2)`
  expands base-first `(plus p idx)`; cse then swaps it to idx-first only if `p` has a KNOWN CONSTANT value on that
  path (fold_rtx: "place any constant second"). So `addu v1,v1(base),v0(idx)` with the base materialised by `la`
  means the base pseudo was unknown to cse: a function-scope pointer set once (unknown after a jump table, but its
  `la` then lives in the prologue and it gets a1/s-reg), or two sets meeting at a join (x014
  hauntedMansionPigShotPickPoint: `p = A; if (c) p = B; p += i`). An in-block `Pal *t = D_X` is always known.
  subScreenUseItem (D0SPSUB, score 6) has `la v1; lhu a0,0(v1); addu v1,v1,v0` in one straight block, which no
  tested C shape gives (its header lists them); the plain array form gives `lhu a0,sym; lhu v0,sym+2(v0)`.
- **A constant that must share a register with a dying pointer**: write it as a second assignment of that pointer
  (`t = (unsigned char *)3; D_X = (int)t;`). A 2-set pseudo is not a "birthing" insn (sched.c birthing_insn_p needs
  REG_N_SETS == 1), so its `li` sinks to the earliest free cycle right after the pointer's last read instead of
  landing next to its first store; the pseudo then "dies in 2 places" and goes to global alloc (func_800ED0C4,
  49 -> 20). The remaining register residue there is local-vs-global: a local temp takes the hard reg the global
  pseudo would have had, so every pseudo the game put in a leftover register (a1) must be global too.
- **Dummy uses do not make a pseudo global for free**: `x & 0x100` on a byte is folded by the front end (no use
  survives to flow), `x >> 8` is not folded by cse or combine (extra insns), and sharing the variable with another
  block's loop changes that loop's giv registers.

## Git rules (several agents work at the same time)
- Only `master`, no branches or PRs. Small commits every 3 matches.
- The index is shared: **`git commit -m "..." -- <your paths>`** (a plain `git commit` takes whatever others have staged).
- `git pull --rebase origin master`; if the conflict is only in `src/wip` or `notes`: `git rebase --abort` and
  `git merge -X theirs origin/master`. Do not use `git stash -u` (there are untracked files from other agents).
- Use your own temporary directory (`/tmp/<id>`): the session scratchpad is shared.
- Do not rewrite `include/tobj.h` (create `include/<name8>.h`). Never commit the SDK, game binaries or raw decompilations.

## History (resolved)
- ASPSX 2.34 (DOS) emitted `ori` for `li`; ASPSX 2.86 is used instead. Versions 2.56/2.77/2.81 add nothing.
- The DOS CC1PSX placed `addiu sp` after the first global load; CC1PSX 4.3 fixes it (with the array recipe).
- `tools/permute.py` (random mutations, CPU only) got 1 hit out of 32 cases: only useful for type differences.
- `tools/ncheck.py` (native old-gcc + maspsx) replaces Wine/DOSBox for iteration; matchcheck is still the final check.
