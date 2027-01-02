# Native port plan (PC first, Android later)

This is the plan for a native build of Tombi! made from the matched C in `src/`, plus a report on the first
prototype in `port/`. The matching build (`tools/build_full.py`) is not touched. The port only **reads** `src/` and
the matching build's outputs, and it never ships game data. The player supplies their own disc image.

## 1. Status of the prototype (milestone M0)

`port/` holds a CMake project. It compiles **all MAIN0 and X000 game C plus the SYSTEM overlays (1724 files)** for
x86 (i386) Linux. It links them with a small runtime and Psy-Q replacements, and the result runs headless from boot
through the title screen into gameplay in AREA00 (see "Milestone M1" below):

```
python3 tools/build_full.py -j 4                # once: the port takes retail addresses from it
cmake -S port -B build/port -G Ninja && cmake --build build/port -j 8
build/port/tombi --frames 500                   # from the repo root; reads game/MAIN0.EXE + game/disc/Tombi.bin
#   options: --exe PATH --disc PATH(.bin raw 2352, .cue naming the .bin, or .iso) --frames N
#            --realtime [--hz 50|60] (paced; 50 = PAL default, 60 = NTSC timing) --autostart N -v [-v]
#            --pad-script FRAME:BUTTONS[:LEN[xCOUNT/PERIOD]],...  --dump-frames DIR --dump-every N --pipe-frames FIFO
#            --no-interp --interp ADDR --trace-interp
#            --window [--viewer PATH]   SDL2 window + keyboard/controller (needs build/port/tombi-view)
#            --save FRAME:PATH --load PATH   save states (same binary)
#            --save-dir DIR   memory card tombi_mc0.mcd (card 1 only; default: next to the disc image)
#            --cache-dir DIR  the widescreen strips cache ws_cache/ (default: the --save-dir folder)
#            --menu FRAME:N   debug: open menu screen N during gameplay (4 = save screen, 5 = load screen)
#            -v -v prints every pad read ("[pad] frame F: game reads MASK"), -v -v -v the player x,y every vblank
build/port/tombi --frames 3600 --dump-frames shots --dump-every 100 \
    --pad-script 1000:start,1300:cross:3x45/30,3200:right:400   # title -> new game -> intro dialogue -> walk
```

What it does today, measured on the PAL Spanish disc:

1. It maps PS1 RAM and loads the user's `MAIN0.EXE` image, which supplies all retail data and BSS layout. It
   opens the disc image.
2. It runs the game's `main()` and the whole init sequence: `initGlobalState`, `initGraphics`, `SoundInit`,
   `MemCardInit`, `joypadInit`, `initTasks`, `startTask`, and the VBlank event.
3. It enters the main loop. Tasks run as coroutines (`ThreadTableRun` → `ChangeTh`).
4. The boot task `func_80019244` (states 9→10→11→0→1) runs to completion. The game loads `SYS/LD0SYS.BIN`, the
   boot logo `SYSTEM/A09400.GAM`, `SOUND/SND_INI.WVD`, and `SYSTEM/A0000x.GAM`, all through its own `cdLoadTask`
   and our sector reader. The boot logo fades in and out over about 450 frames, about 1,500 GPU packets per
   100 frames walk through the ordering tables, and the LZ decompressors and VRAM uploads run.
5. **The intro movies play** (`port2/`: software MDEC, see "MDEC movies" under M3): `moviePlayerTask` streams the
   STR file through the `St*` ring that the libcd shim fills from the disc image at double speed, `DecDCTvlc` /
   `DecDCTin` / `DecDCTout` decode it, and the game's own `mdecSliceCallback` LoadImages the 16-pixel columns.
   `--skip-movies` restores the old behaviour: `StGetNext` hands `MovieDecodeFrame` a sector header whose frame
   number is past the end, so `moviePlayerTask` takes its own "movie finished" path (`CdMix`, `StUnSetRing`,
   `exitTask`) at once.
6. **The title screen runs natively** (frame ~800): `titleSequenceTask` loads `SYSTEM/O0PTSUB0.BIN` and calls
   its entry points, which are now the overlay's own C (overlay set, §2.2). M0 stopped here.
7. **Start** (`--pad-script 1000:start`) starts a new game: `gameMainTask` loads AREA00 (`X000.BIN` and the area
   data, ~1100 sectors), the first room renders at frame ~1150 with its animated objects, the intro dialogue
   ("Hey, you with the pink hair!") runs and advances with Cross, the HUD appears, and the pad moves Tombi
   (walking right scrolls the camera). The run is deterministic (same inputs, same frames).

### Milestone M1: title screen and AREA00 gameplay

What made it work (all in `port/`, `src/` untouched, the matching build stays byte-identical):

- **Overlay set** (`gen_port.py`): `PORT_PROGS` now also lists `O0PTSUB0 G0OVER D0SPSUB D0SPSUB2 D0SPSUB3 I0NFO
  I0NFO2 I0NFO3` (tools/sysovl.py). Their C is compiled with every function the file defines renamed
  `<PROG>_<name>` (they overlap X000's addresses) and listed in `port_ovlmap` with the overlay's header id (the
  first word of the file: 0x31..0x38; X000 and all area files have 0x1D). `port_lookup` dispatches a call into
  0x800E8028..0x80140000 to the resident SYSTEM overlay's table when that id is at 0x800E8028, else to X000.
  MAIN0's calls into the overlay region are call thunks, so they dispatch with no change to MAIN0 code.
  Asm-only overlay functions can be written by hand as `<PROG>_<name>` in `port/runtime/ovl_*.c` (they join
  the table automatically): `O0PTSUB0_func_800E9F5C` (title menu glyphs) is the first.
- **MIPS interpreter fallback** (`runtime/mips_interp.c`, ~300 lines): any retail code address without native
  code (asm-only MAIN0 functions, unmatched overlay functions, per-area code of X001..X019) runs as the retail
  machine code where it lies in RAM. A jal to native code calls it with cdecl ($a0-$a3 plus four stack words);
  Psy-Q code without a shim is never interpreted (it would poke hardware) but stubbed. In the AREA00 run it
  handles `func_800416B8` (wall probe, ~300 calls per 3,000 frames). `--interp ADDR` forces an address through
  it, which checks a hand translation (the title glyphs render identically both ways); `--no-interp` turns it
  off. Overlay code that the game loaded is interpreted correctly by construction, so this is also the
  fallback for area overlays until their own C is compiled in (see "Missing" below).
- **Hand translations of hot asm-only MAIN0 functions** (`runtime/main0_handwritten.c`, from m2c drafts checked
  against the asm): `func_8002CF40` (message box object, 0xD10 bytes) and `func_800406E8` (floor probe).
  Remaining asm-only MAIN0 code: `func_800416B8` (1520 bytes), `func_8004AE7C` (1496), `func_80038184` (180),
  plus a few library-side ones (`func_8006A718`, `func_8006BAF8`, `func_8006BC08`).
- **Register-carried arguments, automatic** (`gen_port.py forward_short_calls`): a call passing fewer arguments
  than the callee's definition gets `PORT_ARG(i)` = the caller's own incoming argument i (110 call sites). This
  is what the R3000 code does when the caller leaves $aN untouched, and it works through chains of dispatchers
  because on i386 the slot is what the caller's caller pushed. Where $aN holds something else the fix goes in
  `port/fixes.txt` first (the pass then sees a full call): `updateAreaScreenEffect` (passes `&PLAYER`) and the
  cat-2/cat-4 collision callbacks of `collideCat2WithCat4Objects` ($a1 = the other object). Other wrong guesses
  will show up as crashes in other areas; the SIGSEGV handler now prints the native return addresses on the stack
  (`addr2line -f -e build/port/tombi ...`). The SYSTEM overlays are forwarded one overlay at a time, after
  MAIN0/X000 (as each area is): their functions are named by address and the overlays overlap, so a call resolves
  among the overlay's own definitions first (the `<PROG>_` renames must not hide it, which was the title →
  Options crash: `func_800E8B94()` → `func_800E8E44(sel)` read the cursor tile table with a stack word as
  `sel`). The first log line is `[port] build <git sha> <date>` (`port/cmake/build_id.cmake`, re-run on every
  build; the launcher shows the same id in its title and as the log header, from the bundled `build_id.txt`).
- Generator fixes uncovered by the newer src/: symbol assignments in top-level asm (`FILE_LINK_SIZES =
  FILE_LINKS + 4`), address-named `static` tables (moved into C by the data work) bound to their retail address,
  data names inside the overlay region, a GTE macro temp-name clash; `loadTIM` writes through a NULL CLUT rect
  (address 0 on the PS1; fixes.txt).
- `--pad-script` scripted pad input; `--pipe-frames` live raw-video output (below).

Screenshots of this run (PNG dumps): the title (frame 1000), the first room (1500), the intro dialogue (1300,
1800), the HUD (3000) and Tombi after walking right (3500).

**Missing / next:**

- **Sound**: libsnd/libspu are stubs (`SsSeqPlay`, `SsUtKeyOnV`, `SpuSetKey`, reverb ...), so no audio; nothing
  waits on sound status in AREA00, so gameplay is unaffected.
- **Area overlays other than X000**: per-area code (0x80115EA4..) runs in the interpreter when
  `GAME.selectedArea != 0` (calls dispatched through `port_lookup`). Native X000 shared-prefix code that calls a
  per-area function by name is still linked straight to X000's copy; the full fix is the plan below (compile
  each X0nn's own functions with an `X0nn_` prefix, route those names through thunks, track the resident area,
  e.g. from the load record or `GAME.selectedArea`).
- The decompiled-but-asm-only functions above (interpreted today). (MDEC movies and their XA audio: done in `port2/`.)
- The rest of the register-carried audit: `port/tools/arity_check.py` still lists the call sites; each guess
  that is wrong in some area needs a fixes.txt line.

**Video (M2 step 1, done):** `shims/gpu.c` is a software GPU. `DrawOTag` walks the OT like GPU DMA and decodes
every GP0 packet into an emulated 1024×512 VRAM: flat/gouraud/textured triangles and quads (top-left fill rule),
rectangles and sprites, lines and polylines, fill and VRAM copy, 4/8/15-bit texture pages with CLUTs, texture
windows, the four semi-transparency modes, modulation, drawing area/offset and the mask bit. `PutDrawEnv` applies
clip/offset/tpage and the `isbg` clear. The displayed frame is the `DISPENV.disp` rectangle (15 or 24 bit).

```
build/port/tombi --frames 900 --dump-frames shots --dump-every 25 [--dump-vram]   # PNG per 25th vblank
```

The boot logo ("Sony Computer Entertainment Europe / Presents") renders correctly, including its fade in/out.
The PNG writer is self-contained (stored deflate) because the runtime has no libc/zlib.

**Live view without a window toolkit:** `--pipe-frames PATH` writes every displayed frame as raw RGB24 on a
fixed 320x256 canvas, so any raw-video player is the window:

```
mkfifo /tmp/tombi.rgb
ffplay -f rawvideo -pixel_format rgb24 -video_size 320x256 -framerate 50 /tmp/tombi.rgb &
build/port/tombi --realtime --pipe-frames /tmp/tombi.rgb --pad-script 1000:start
```

**The window (M1, done): `--window`.** The game binary is i386 and freestanding (this host has the i386
`libSDL2-2.0.so.0` runtime but no 32-bit libc/crt or SDL headers), so the window is a separate host-native
process, `port/tools/view/tombi_view.c`, built as `tombi-view` when CMake finds SDL2 (`libsdl2-dev`); without
SDL2 the game still builds headless. `tombi --window` forks the viewer with three pipes: every displayed frame
(`"TBFR"`, width, height, RGB24 of the DISPENV area) on its stdin, the s16le 44.1 kHz audio stream on fd 3
(played through `SDL_QueueAudio`), and one u16 pad state per frame back on fd 4 (non-blocking, merged with a
`--pad-script` if any). `--window` implies `--realtime` (50 Hz); closing the window ends the game. Keys:
arrows, X/Z/S/D = Cross/Square/Triangle/Circle, Q/W/A/E = L1/R1/L2/R2, Return = Start, Backspace = Select,
F = 2x/3x, Escape = quit; an `SDL_GameController` maps to the same buttons. Verified under Xvfb (title screen,
Start and Cross through xdotool). `--viewer PATH` names another viewer binary.

```
build/port/tombi --window                    # title -> new game with the keyboard
build/port/tombi --window --load s.state     # from a save state
```

**Memory card (M1, done): `shims/card.c`.** One 128 KB raw card image, `tombi_mc0.mcd` (the layout every emulator
reads: 16 blocks of 8 KB, block 0 = header + directory), kept in memory and written through to `--save-dir`
(default: the directory of the disc image). A missing file starts as a formatted card. Only memory card 1 is
emulated: port 2 (`bu10:`, chan 0x10) answers as an empty slot (`_card_info`/`_card_load`/`_card_clear` raise the
BIOS "timeout" event of both card classes, every file call on it fails), so the load / save screens go straight to
card 1 (checked headless: Continue lists card 1's saves, the save screen's block list and "New block"). Older
versions emulated a second card, `tombi_mc1.mcd`: when that file holds Tombi! saves, the first start merges them into
card 1 (all or nothing: free blocks, a name card 1 already has goes in as the first free slot `TOMBA-NN` with the
title's slot digits rewritten, a save identical to card 1's is skipped), after copying both cards to
`backup/tombi_mcN-YYYYMMDD-HHMMSS.mcd`, then moves the file to `tombi_mc1.mcd.old` and logs `memory card 2 (...)
merged into card 1: N saves copied`; when they do not fit, both files stay untouched and a warning is logged at each
start. (The copy is not a `rename()`: the game's BIOS `rename` stub takes that name in the port's link.)
The save/load screen (`D0SPSUB2`) uses the BIOS card file system, so the shim provides the BIOS event table
(`OpenEvent`/`TestEvent`/`DeliverEvent`, the card being the only event source), `_card_info`/`_card_load`/
`_card_clear` that complete at once by raising the "I/O end" event of both the SwCARD and HwCARD classes, and
`open`/`read`/`write`/`lseek`/`close`/`erase`/`format`/`firstfile`/`nextfile` on `bu00:` / `bu10:` (create must fail
when the file exists: the game's writer creates, closes, then reopens for writing). The game saves at save
points (`openMenuScreen(4)` from the "¿Guardar DATOS?" message box); `--menu FRAME:N` opens that screen at a
vblank for tests. Verified headless: a save written from the save screen
(`--menu 2000:4 --pad-script 1000:start,1300:cross:3x45/30,2200:cross:3,2300:left,2400:cross:3`) creates
`BESCES-01331TOMBA-00` (1 block, "SC" title frame), and the title's Continue (`--pad-script
1000:right,1050:cross,1450:cross:3`) lists it as "Lv.1 Village of All Beginnings".

**Pacing: `--realtime`, `--hz 50|60`, `--show-fps`, `--stall FRAME:MS`.** One vblank every 1/hz s from the host
clock (default 50, PAL; 60 gives NTSC timing: the game logic runs 20% faster, as on an NTSC console, which is the
US/JP game's speed since PAL changed no game constant for 50 Hz: "60 Hz mode"; the picture stays the PAL
320x256 one; `--picture ntsc` opts into the experimental USA 320x224 picture: "NTSC picture"). `--window`
implies `--realtime` and honours `--hz`. The schedule is absolute (`port_vblank` in `shims/psyq.c`): vblank n is
due at `epoch + n/hz`, waited for with `port_sleep_until_us` (Linux: `clock_nanosleep` `TIMER_ABSTIME` to 200 µs
before the deadline, then a spin on `clock_gettime`; Windows: `timeBeginPeriod(1)` at start, then `Sleep(1)` is
measured eight times and the worst case + 0.5 ms (at least 2 ms) is the margin: `Sleep` to that long before the
deadline, then a spin on `QueryPerformanceCounter`; the log says `timer: Sleep(1) takes up to 1.9 ms` normally, 15-16
ms where the 1 ms resolution is not honoured, and the spin then covers it), so no rounding accumulates. A vblank more than one period late
(a slow frame, the viewer's pipe blocked) re-anchors the epoch: one vblank runs without waiting and the game
drops to real time, it never runs a burst of fast frames to catch up. The Windows `port_time_us` used to compute
`count * 1e6 / freq` in 64 bits, which overflows after about 30 minutes of uptime with a 10 MHz counter: from then
on the comparison was garbage and the game ran unpaced (event banners and music far too fast, or right, depending
on the machine's uptime); it now divides first.

**Audio keeps its own clock** (`shims/sound.c`, the "Audio" section of M3 below): with an audio device the
device's callback pulls the mixer, so audio time is what the device consumes and the sequencer (a 60 Hz tick of
735 samples, the console's) can neither speed up nor skip when the game thread is slow or stalls; without a
device the mixer runs 44100/hz samples per vblank (deterministic dumps). `port2/` no longer has the wall-clock
production and the "re-anchor after four frames" rule of the earlier `port/` sound.
**The viewer never blocks the game** (`tools/view/tombi_view.c`): an audio thread drains the audio pipe
unconditionally into a half-second ring buffer that the SDL callback pulls from (two frames of silence are put
ahead of the data at start and after an underrun; the callback skips ahead when more than six frames are queued and
the thread drops the oldest samples when the ring is full, so a stalled *player* costs audio, never game time), and
a video thread reads the frame pipe into a one-frame latest-wins mailbox that the main loop presents (vsync on where
available: `SDL_RenderPresent` then blocks for up to a display period, which must not reach the game; a 60 Hz
display shows 50 of its 60 presents with a new frame). The earlier viewer read a frame and then presented it, and
stopped reading audio while SDL held over four frames: both put the game on the display's and the audio device's
clocks through the pipes (1 MB each on Windows, 64 KB on Linux). `--viewer-arg --stats` logs frames received /
shown / skipped and the ring fill, drops and padding every second (`tombi-view:` lines). Every pipe read in the
viewer loops until the count is complete (`ReadFile` on an anonymous pipe returns as soon as any bytes are there: a
245 KB frame arrives in pieces); a header that is not `TBFR` is resynchronised by sliding to the next magic and
logged (`frame stream out of step`). Test hooks: `PORT_PIPE_CHUNK=N` caps every viewer read at N bytes, and
`--viewer-arg --dump DIR[:N]` writes every Nth received frame as `DIR/view_NNNNNN.ppm`, numbered like the game's
`--dump-frames` PNGs (first vblank = frame 1); with `PORT_PIPE_CHUNK=1000` under Xvfb, 1500 frames (Start at 1000)
give 15 of 15 dumped frames identical between the game and the viewer, on Linux and with the exe under Wine. `--show-fps` logs the
measured vblank rate and audio samples per second every second, `--show-fps 2` adds a histogram of the inter-vblank
intervals (`vblank intervals (ms:count) ...: 20-21:50 max 20.3 ms` is right; counts under 15 ms are vblanks run
without waiting after a late one, counts over 25 ms are the stalls that caused them); the normal exit (`port_quit`:
frame limit or viewer closed) prints the overall rate (`paced: N vblanks in T s`, from the first paced vblank, so
loading counts) and the tally of emulated accesses below 0x200000 (see "Windows build"). The launcher passes
`--show-fps 2 --viewer-arg --stats`, so a user's `tombi-port.log` carries both. `--stall FRAME:MS` sleeps MS ms
before that vblank (test hook). Measured under Xvfb with SDL's dummy audio device (which consumes about 4 %
fast: the `padded` counter grows by it), 1500 frames with Start at 1000, histogram per second: old viewer 25x18-19
+ 25x20-21 ms (the 18-19 bucket was 19.9 ms before the buckets rounded to the nearest ms), old viewer with a
simulated 60 Hz blocking present the same plus one 15-17 and one 22-24 per second, new viewer 50x20-21 with `0
skipped`; the exe under Wine with `--window` (Win32 `Sleep`/`QueryPerformanceCounter`, `CreatePipe`): 48-50x20-21
per second, 50.00 vblank/s. So on Linux and under Wine none of the three viewer-side suspects (audio
back-pressure, `Sleep` rounding, the vsync'd present) moves the vblank rate; on a Windows machine where it still
does, the histogram in the log says which second and by how much. Measured on Linux, `--realtime --show-fps --dump-audio`: 3000 frames take
60.03 s and write 2646205 samples (60.005 s); with `--stall 1500:600` they take 60.63 s and write 2646302 samples
(60.007 s): the rate reads 27.99 vblank/s in the stalled second, 49.99-50.01 before and after, never above 50.
Under wine, tombi.exe reports 50.00 vblank/s and 44100 samples/s. The event banner (`printEventMessage`, type
0x22 objects) is advanced once per game frame from `ThreadTableRun`; `vblankHandler` only counts vblanks, no
`VSyncCallback` is registered (logged with `-v`), so its speed is the pacing alone.

**Save states: `--save FRAME:PATH`, `--load PATH`** (`runtime/state.c`). A state is PS1 RAM, the scratchpad and
every writable mapping of the static binary (the runtime's globals, software VRAM, SPU, GTE and the coroutine
stacks of `threads.c`), taken and restored only from the main loop's vblank wait on the main thread, where the
process stack holds the same frames in every run. After the copy the command line is parsed again and this
run's file descriptors (disc, pipes, viewer) are put back; the vblank count continues from the saved frame,
so pad scripts of a continued run use the same frame numbers as the run that saved it. A hash of the
executable refuses states of another build (a state restored into a rebuilt binary put variables at the wrong
addresses). States are 16 MB. They make experiments cheap: a 300-frame probe from a state takes a few
seconds instead of replaying the minutes of boot, title and loading, and `-v -v` logs the player every 10
frames.

The GL backend (VRAM as a texture, CLUT lookup in the shader) is step 2 and reuses the same GP0 decoder.

### How the prototype is built (`port/`)

| Piece | Role |
|---|---|
| `tools/gen_port.py sources` | Picks the src files of MAIN0+X000 (game code plus pure Psy-Q prim helpers) and writes filtered copies to `build/port/gen/src`. The filter translates the per-file `gte_*` asm macros into C calls on the software GTE, drops MIPS register pins and asm statements, fixes old-gcc lvalue casts, and applies `port/fixes.txt`. It also writes `funcmap.c` (retail address → native function), the per-file renames (the same extern name means different addresses in different files, exactly as `build_full.py` resolves them), and the include trees (`HEADERS tomba24`, DOS upper-case names). |
| `tools/gen_port.py link` | After compiling, resolves every undefined name against the matching build. A name for a native function becomes a linker alias. A name for retail data becomes `name = 0x8009xxxx;` (also for data a C file defines, so native code and the retail image share one copy). A name for code we lack becomes a weak asm **call thunk** that asks the runtime at call time and logs it as a stub. `port/shims` override thunks by name or by address (`FUN_80063ffc` → `SetGeomScreen`). |
| `runtime/sys_linux_i386.c` | A freestanding runtime (raw syscalls, printf, 64-bit divide helpers). It maps one 2 MB RAM object at 0x80000000, 0x00010000 (KUSEG mirror) and 0xA0000000, plus the scratchpad and I/O page. Its **SIGSEGV trampoline** catches a call that lands on a retail address (function pointers stored in retail data) and redirects EIP to the native function, which is transparent with cdecl. Its SIGFPE handler applies the R3000 divide-by-zero results. |
| `runtime/threads.c` | BIOS `OpenTh/ChangeTh/CloseTh` as coroutines on native stacks (tiny i386 context switch). |
| `runtime/gte.c` | Software GTE: register file, RTPS/RTPT/NCLIP/AVSZ3/4/NCCS/NCCT/MVMVA, flags. |
| `runtime/main_port.c` | A C translation of `main()` (0x800163F4). It is the only game function still in asm, because Ghidra named it like library code. It also contains the loader and the command line. |
| `shims/gpu.c` | libgpu and a software GPU: OT walk, GP0 decoder and rasteriser into emulated VRAM, display readout, PNG frame dumps (`--dump-frames`). |
| `shims/psyq.c`, `pad.c`, `card.c`, `libc.c` | libapi/libetc (VSync pacing, callbacks), libgte matrix helpers, libcd (reads sectors by LBA from the user's .bin/.cue/.iso; the game seeks with its own file table), libpad (fills the PadInitDirect buffers from host input), the memory card (BIOS events and card file system on two .mcd images), and the libc subset. MDEC is `shims/mdec.c` (software decoder, `port2/`); sound is `sound.c`. |
| `tools/inventory.py`, `tools/arity_check.py` | The inventory below and the list of "register-carried argument" calls. |

The prototype is i386 because the game's structures hold 32-bit pointers. The build machine has no 32-bit libc,
so the runtime is freestanding (no SDL in this milestone). A host with `gcc-multilib` and SDL2 for i386 drops
`-ffreestanding -nostdlib` and links SDL normally.

## 2. Architecture

```
src/*.c (matching C, unchanged) ──gen_port.py filter──> build/port/gen/src ──host cc──┐
port/shims  (Psy-Q API on the host)  ─────────────────────────────────────────────────┤──> tombi (one binary)
port/runtime (memory, threads, GTE, CD, loader) ──────────────────────────────────────┘
user's disc image (.bin/.cue/.iso or extracted dir) ──read at run time──> RAM image + CD sectors
```

Rules:

- The matching build stays authoritative. The port never edits `src/`. Changes the port needs go through the
  filter, `port/fixes.txt` (exact text replacements per file, which fail loudly when the source changes) or
  `#ifdef PORT` blocks, used only when a fix is needed in the shared headers. Other agents keep renaming
  functions; the port follows them, because it resolves names by retail address.
- Ownership of data is "retail image first". The user's MAIN0.EXE is loaded as the data segment. Every C global
  that exists in the retail image is linked to its retail address, so layout, initial values and pointers
  between data stay exact. This is what makes the port work with decompiled C that still has hundreds of
  `D_8009xxxx` externs.
- There is one native function per retail function, and `funcmap` is the bridge. Any retail code address
  (function pointer in data, task entry, overlay jump table) is resolved through it. The SIGSEGV trampoline is
  the safety net in the prototype. For release builds, replace it with explicit translation at the few places
  that store or call code pointers: the 102 explicit `(*fp)()` calls plus the tables in data. Those tables can
  be patched once at load, because `funcmap` knows every address. This also removes the dependency on
  POSIX signals (Android-safe).

### 2.1 32-bit and fixed-address assumptions

| Assumption | Count | Handling |
|---|---|---|
| Pointers stored in 32-bit fields (structs, tables in retail data, `int` casts) | pervasive | **Phase 1 (now): a 32-bit host** (i386 Linux/Windows, armeabi-v7a Android), so pointers are 32 bits wide as on the PS1. **64-bit (done, Android arm64-v8a): the wasm2c build** ("64-bit builds: wasm2c" below): the game is compiled to wasm32, whose linear memory is the 32-bit address space, and translated back to C for the 64-bit host; no source change. (The alternatives, `PSXPTR(T)` offset macros in the headers as PSY-Z does with `OT_TYPE`, or an ILP32 ABI, were not needed.) |
| Hard-coded RAM addresses (`0x80xxxxxx` literals) | 4998 literals (0x8013: 1582, 0x8001: 832, 0x8012: 463, 0x8011: 384 ...); the 1032 `0x803Cxxxx` are constants, not addresses | RAM is mapped at its PS1 address (`MAP_FIXED`), so the literals stay valid. This is free on 32-bit Linux. On Windows use `VirtualAlloc` at 0x80000000 with `/LARGEADDRESSAWARE`. On Android, mmap at a fixed address is allowed but can collide; reserve early in `JNI_OnLoad`. |
| Scratchpad 0x1F800000 (`SPAD`, `TASK_C`, ...) | 913 literals plus named externs | Mapped at its address (16 KB including the I/O page, which is plain memory). |
| KUSEG / KSEG1 aliases (`ptr & 0xFFFFFF`, OT links) | e.g. `compactOrderingTable` | `gen_port.py` rewrites the game's KUSEG pointer masks to the KSEG0 view (`port_kuseg_mask`, see "Windows build": the mirror at 0x10000 is only a fallback). The same RAM object is mapped three times (memfd). Addresses below 0x10000 (BIOS area) are impossible, which is why `initTasks` reads the TCB table through `port_bios_tcb_table()` (fixes.txt). |
| Struct layout: `long long` / `double` alignment differs (i386 aligns 8-byte types to 4 inside structs, MIPS to 8) | rare | Audit with `STATIC_ASSERT_SIZEOF` on the shared structs (TObj and others) in the port build. |
| Semantics of the original compiler | everywhere | `-funsigned-char -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -O1`. Division by zero is trapped and emulated. |
| **Register-carried arguments**: a call passes fewer arguments than the callee reads, relying on `$a0-$a3` still holding a value | `arity_check.py`: 90 suspicious short calls in 60 files (some false positives, e.g. local names reused) | Fix each in `port/fixes.txt` (already done: `initLighting`→`applyLighting(o)`, `startTask(i, fn)`). This is the most important correctness audit; also check the opposite (callee declares fewer parameters than callers pass, like `startTask`). |
| Inline MIPS asm | 171 files: GTE macros (translated automatically), 3 top-level asm bodies (`_padChkVsync`, `FUN_8006bac4`, `CdRemove`: shimmed), register pins and `asm("")` barriers (dropped) | Done by the filter. |

### 2.2 Overlays

Every area overlay (X000..X019) and the SYSTEM overlays load at **0x800E8028**. X000 and all 16 area overlays
share their first 188 KB (about 300 object handlers), identical at the same addresses. The per-area code
starts at 0x80115EA4.

Plan:

- Link everything into one binary. The shared prefix is compiled once (X000's copy). Each overlay's own functions
  are compiled with a per-area prefix: the filter adds `#define func_80116000 X003_func_80116000` for every
  function the file defines that collides with another overlay. This works like the existing per-file renames
  in `gen_port.py`.
- **Dispatch tables per overlay.** `funcmap` becomes `{X000: [...], X001: [...], ...}`. The runtime tracks which
  overlay is resident: hook the overlay loader, since the file id comes from the load record, or compare the
  29-entry header table at 0x800E8028 against each overlay's table. `port_resolve_call` and the call thunks look
  up the current overlay first, then MAIN0. MAIN0 calls 332 distinct targets in the overlay region (`func_8011xxxx`
  externs). They are already compiled as thunks (398 in the prototype), so they turn into per-area dispatch
  without touching MAIN0 code.
- The overlay's data must still come from the file. The game's own CD load copies the overlay to 0x800E8028, so
  its data (tables, strings) lands where the native code expects it. The code bytes in RAM simply go unused.
- **Status (M1): done for the PAL variant-0 files.** The SYSTEM overlays are now split, largely matched and compiled into the port as an overlay set with per-overlay dispatch (§1 "Milestone M1"); the paragraphs below are the original plan. **Was the blocker:** `SYSTEM/O?PTSUB0.BIN` (options, 13 KB), `D?SPSUB*.BIN` (sub-screens),
  `G?OVER.BIN`, `I?NFO*.BIN` (inventory/info), plus the X1nn..X8nn language variants. These are about 91 MAIN0
  call targets. They need the same splat + matching treatment as the areas, or at least non-matching C for the
  port. Until then the title/options/menu screens cannot run natively. The prototype stops right there. A stopgap
  is a tiny MIPS interpreter for just these overlays (calls back into native code through `funcmap`), but
  decompiling them is cleaner.
- **O0PTSUB0 (title / options), first split done:** `config/o0ptsub0.yaml` (now part of the matching build, see tools/sysovl.py) splits
  it with `python3 -m splat split config/o0ptsub0.yaml --disassemble-all` into `asm/o0ptsub0/`. It is small:
  a 0x50-byte header (0x34 followed by 18 handler addresses into the overlay), then **27 functions, about
  3,300 instructions** (`func_800E8078` .. `func_800E9F5C`). MAIN0 reaches it through `func_800E8A14`,
  `func_800E8A2C`, `func_800E8A5C`, `func_800E8A94`, `func_800E972C` and `func_800E9D08`. Its outgoing calls are
  only MAIN0 helpers that the port already has natively (`playSFX`, `playSFXAndSetNote`, `keyOnSFX`,
  `updateSound`, `GetTPage`, `GetClut`, `SetDrawMode`, `addTilePrim`, `MulNegSin`/`MulCosDup`, `PadGetState`,
  `PadInfoAct`, `SsSetStereo/Mono`, `loadButtonConfig`) plus its own two most-called helpers `func_800E97F4`
  (25 calls) and `func_800E9798` (19). Next steps: (1) add it to the X-overlay workflow (symbol file
  `config/symbol_addrs_o0ptsub0.txt`, `[0x50, c, ...]` subsegments per function, m2c drafts, matching against
  `O0PTSUB0.BIN`; the language variants O1..O8 differ only in text, ±100 bytes); (2) for the port it only needs
  to compile, so non-matching C is enough at first; (3) give `gen_port.py` an "overlay set" so these
  functions are compiled with an `O0PTSUB0_` prefix and dispatched while that file is resident (§2.2 dispatch
  tables), since its addresses overlap the X000 functions. The same recipe then covers `G?OVER.BIN` (3 KB,
  game over), `I?NFO*.BIN` (inventory/info, 39-138 KB) and `D?SPSUB*.BIN` (sub-screens, 61-175 KB).

### 2.3 Psy-Q replacements

| Library | Game uses (see inventory) | Port design |
|---|---|---|
| libgpu | `GetClut` 109, `AddPrim` 87, `GetGraphType` 77, `SetSemiTrans` 63, `SetDrawMode` 62, `LoadImage` 41, `SetSprt`, `DrawOTag`, `ClearOTagR`, `PutDrawEnv`/`PutDispEnv`, `Move/Store/ClearImage` | The pure prim helpers (`AddPrim`, `SetPoly*`, `GetTPage`, `GetClut` ...) are compiled from their matched Psy-Q C as they are. **Renderer M2 (step 1 done, `shims/gpu.c`):** `DrawOTag` walks the OT (already done) and decodes the GP0 packets (POLY_F/FT/G/GT 3/4, SPRT, TILE, LINE, DR_MODE/TPAGE/AREA/OFFSET, fill/copy). Step 1 is a software rasteriser into the 1024×512 VRAM array, bit-exact and simple, shown with SDL as a texture; that is enough for PC. Step 2 is an OpenGL ES 3 / GL 3.3 backend: VRAM as an R16UI texture, palette lookup in the shader, semi-transparency modes via blending or framebuffer fetch, scaled internal resolution, widescreen by widening the projection (the game already has `initWideDisplayEnv`). The PCSX/Duckstation hardware renderers are the reference for texture-page and CLUT invalidation. |
| libgte | 171 files with GTE macros; `RotMatrix*`, `MulMatrix0`, `ApplyMatrix*`, `SetRot/TransMatrix`, `rsin/rcos/ratan2`, `SquareRoot0` | Software GTE in `runtime/gte.c` (done for the ops used). Later: an optional precise path that keeps sub-pixel float vertices next to the integer SXY (PGXP-style) for the GL renderer, plus the interpolation hooks (§3). |
| libspu / libsnd | `SsSeq*` (12/9/9/6...), `SsUtKeyOn/OffV`, `SsVabFake*`, `SpuSetReverb`, `SpuRead`... (library code is in MAIN0; much of it is matched Psy-Q C) | Emulate the **SPU**, not libsnd. Compile the matched libsnd/libspu C (the sequencer stays exact) and replace only the lowest layer (`_spu_*` register writes, SPU-RAM DMA) with a 24-voice software SPU: ADPCM decode, ADSR, pitch, reverb, mixed at 44.1 kHz into an SDL audio callback. The game's VAB/WVD data goes into a 512 KB SPU-RAM array. |
| libcd | `CdControl/F/B`, `CdRead`, `CdReadSync`, `CdSync`, `CdMix`, `CdRead2`/`St*` (movies) | Done for data: seeking uses the game's own table (`FILE_LINKS`, LBA+150 in BCD), and sectors are read from `.bin` (raw 2352) or `.iso`. Add CUE parsing, CHD later, and an "extracted folder" mode (LBA→file map built from the ISO directory at startup). XA audio and STR streaming go through the same reader. |
| MDEC (libpress) | `DecDCTin/out/vlc` (movies) | Done in `port2/shims/mdec.c`: software MDEC (BS v2/v3 VLC, dequantisation, IDCT, YCbCr→RGB) fed by the `St*` ring of `psyq.c`. `--skip-movies` reports the end of the stream instead. |
| libpad | `PadInitDirect`... (the game links Sony's driver as source: 30 `_pad*`/`pad*` files) | Done: the driver files are left out and the buffers are filled each VBlank. Host input comes from SDL2 GameController and keyboard; Android uses SDL's controller support plus an on-screen touch overlay. |
| Memory card | `InitCARD`, `StartCARD`, `_bu_init`, `_card_*`, `open/read/write` on `bu00:` | Back the BIOS file calls with a 128 KB `.mcd` file per slot (same format as emulators, so saves are portable). |
| libapi / BIOS | events, threads (`OpenTh/ChangeTh` ×6), critical sections, `SysEnqIntRP`, `FlushCache` | Done (coroutines, VSync event). |
| libc | `memcpy` 51, `memset` 22, `sprintf`, `printf`, `rand` | Done (`shims/libc.c`); with a real libc, map onto it. |

## 3. Timing and high frame rates

The game runs its logic in tasks woken by `ThreadTableRun` once per main-loop pass. The pass waits on the
VBlank counter (`0x1F8001E8 < 0x1F8001EA`), so on PAL it runs at 50 Hz or 25 Hz.

1. **M1: correct pacing (done).** Run the main loop at 50 Hz (PAL) or 60 Hz (NTSC timing option) from a host timer
   (`--realtime --hz 50|60`), with input sampled per VBlank. The game logic stays untouched.
2. **M5: interpolated rendering at the display rate (done as `--fps`, see "High frame rates" below; it went the
   screen-space way of the last-but-two point, on recorded draw lists, not the matrix hooks).** Keep the simulation
   at its native tick and render extra frames in between (the original plan):
   - Snapshot what the renderer needs after each logic tick. These are object positions and rotations (TObj
     position/velocity fields, `objectsOverlap`/`AnimAdvance` users), the camera/section scroll
     (`initSectionCamera` state), and the 2D layer offsets.
   - Hook the points where the game turns those into GTE input: `SetRotMatrix`/`SetTransMatrix` per object,
     the sprite position writes before `AddPrim`. Tag every primitive with (object id, vertex index). The port
     controls `SetTransMatrix`, the gte_* macros and the prim helpers, so this needs no game-code change.
   - Then, for a render at fraction t between ticks N−1 and N, rebuild the OT with interpolated matrices and
     positions. The cheaper variant interpolates the screen-space vertices of primitives tagged with the same
     key, which is what PGXP-based "60 fps" hacks do. Teleports (key not found, or delta above a threshold)
     snap instead of blending.
   - Animated sprite frames and UI do not interpolate. Only geometry and scroll positions do.
   - Pause, menus and the boot logo run at the native rate.

   Doing this inside the renderer abstraction (§2.3 GL backend) keeps it out of `src/`.
3. No separate "60 Hz logic" is needed: the PAL build kept the US game logic unchanged (no 50 Hz compensation; the
   play-time clock is the one exception), so `--hz 60` is the NTSC speed. See "60 Hz mode" below.

## 4. Android

- Use SDL2's `android-project` template (Gradle + NDK, `SDL_main`). `port/CMakeLists.txt` becomes an
  `add_library(main SHARED ...)` target. Rendering uses GLES 3, audio the SDL callback (AAudio/OpenSL inside SDL).
- Two ABIs in one APK: **armeabi-v7a** keeps the 32-bit pointer model of phase 1 natively; **arm64-v8a** is the wasm2c
  build ("64-bit builds: wasm2c"), required on 64-bit-only devices (Snapdragon 8 Gen 3 and newer, AYN Odin 2).
- Replace the signal-based SIGSEGV trampoline with load-time pointer translation, and use the host libc
  instead of the freestanding runtime.
- **Assets come from the user's own disc.** A first-run screen uses the Storage Access Framework to pick a
  `.bin/.cue`, `.iso` or `.chd` the user dumped. It is verified by SHA-1 of `EXE/MAIN0.EXE` (bec8dc5f...) and of
  the overlays, and copied or indexed into app storage. The APK ships no game data, no Sony SDK code and no
  BIOS. All Psy-Q functionality is reimplemented in `port/`.

### Status (M7: armeabi-v7a native, arm64-v8a wasm2c)

**arm64-v8a** (2026-11-03): the APK carries `lib/arm64-v8a` (libtombi.so = the wasm2c build of the same generated game
C + `port2/wasm/host*.c` + `runtime/sdl.c`, libmain.so = loader.c built for arm64, libSDL2.so, libtombidisc.so) next to
`lib/armeabi-v7a`; the workflow runs `port2/wasm/build.py --until w2c` (clang-18, wasi-libc, cached WABT) before Gradle
and the CMake `arm64-v8a` branch compiles `build/wasm/w2c` with the NDK. Android picks arm64 where the device has it.
Details, checks and open points in "64-bit builds: wasm2c" (M3 section). What follows describes the armeabi-v7a build;
the launcher, Java side, data extraction, saves and arguments are shared by both.

Built by `.github/workflows/android-apk.yml` (push to `port2/**` or manual): the runner's SDK/NDK, SDL2 2.30.11 from
its release source tarball, Gradle project `port2/android` around `port2/CMakeLists.txt` (`if(ANDROID)` branch).
Output: debug-signed `tombi-port-armeabi-v7a-debug.apk` artifact (first green run 41190558904: APK 2.1 MB, libtombi.so
4.7 MB, libSDL2.so, libmain.so; NDK r30, AGP 8.2.2, Gradle 8.5; gen2 reports 46 stubs vs 43 on i386 — 3 more
Psy-Q/libc names bionic lacks, to check on device). Like the Windows exe, the game code is generated
from the owner's disc (`GAME_FILES_URL`); the APK holds no game data files.

- **Layout.** `libmain.so` (`port2/android/loader.c`, the `SDL_main`) reserves `0x00100000 + 32 MB` (more when
  `libtombi.so`'s PT_LOAD span read from its ELF headers needs it; fallback bases 0x10000/0x200000/0x400000/0x800000,
  `port_check_layout` decides) in `JNI_OnLoad`, then `android_dlopen_ext(ANDROID_DLEXT_RESERVED_ADDRESS)` loads `libtombi.so` (the game, `-fPIC
  -marm`, `-Bsymbolic` so the game's Psy-Q `write`/`open` stubs and the printf shim win over bionic) into it, so
  `port_ram` stays below 16 MB (`port_check_layout`). No fixed 0x80000000 mapping is used by port2.
- **Null page.** `runtime/lowmem_arm.inc`: the SIGSEGV handler emulates A32 LDR/STR(B/H/SB/SH/D) and LDM/STM on
  `port_ram`; VFP loads and Thumb code are not covered (reported as a crash). Division by zero gets the R3000 result
  through `__aeabi_idiv`/`uidiv`/`idivmod`/`uidivmod`.
- **Coroutines.** `threads.c` has an ARM switch (r4-r11, lr, d8-d15); the watchdog reads `arm_pc/sp/fp`. SDL never runs
  on a task's stack: a task's vblank wait (`StGetNext`, `VSync`, the CD spin) reaches `port_vblank` on its coroutine
  stack, and on Android `SDL_PollEvent` -> `SDL_JoystickUpdate` calls Java, which ART aborts with sp outside the
  thread's stack (SIGABRT at frame 732 in the opening movie, build ee68aad). `port_host_call` (threads.c) runs the SDL
  entry points of `runtime/sdl.c` (pad poll, present, GL swap, refresh, panel window, stop), the panel's JNI
  registration and `port_quit`/`port_fatal`'s exit on the main thread's stack below its suspended frames, then returns
  to the task: same thread, same calls in the same order (the standard run with the intro movie is byte-identical).
- **Generator.** `gen2.py` with `PORT2_ARCH=arm` writes ARM thunks (and ARM branches for libc aliases such as MAIN0's
  memcpy, which lld cannot alias), parses `llvm-nm -A`, reads bionic's `libc.so` (`PORT2_LIBC`) and turns
  K&R declarations (`extern void f(o);`, which clang rejects) into `f()`. All 3150 game sources and the runtime
  were compiled locally with `clang --target=armv7a` before the first CI run.
- **Game source.** The player's own disc image, picked on the device (launcher, *Disco*) and **extracted there** by
  `libtombidisc.so` (`port2/android/disccheck.c`, the same layout and manifest as `tools/extract_data.py`, checked
  byte-identical on the PAL image) into the internal `files/data` (written as `files/data.tmp`, every file size-checked
  and renamed, `manifest.txt` last; renamed to `files/data` when complete); the game runs with `--data files/data`
  (the port's data/ mode: `--text-patch` and the panel read through the same CD layer). An image copied by an older
  version (`--disc`) still works. Without either `loader.c` shows a message box asking to pick the disc. Saves go to
  `files/saves` (the external files dir, passed as `--files-dir`, which `loader.c` removes before `port_main`), extra PC flags
  to `files/args.txt` (defaults: `--fullscreen --renderer soft --widescreen auto`: the pad fits the panel, e.g. 107 on a 20:9 phone; `--aspect 4:3` in args.txt for 4:3). Input: `TombiActivity` reads
  the controller itself (`dispatchKeyEvent` / `dispatchGenericMotionEvent`: Android key codes and axes through the
  launcher's button mapping, `PadMap.java`) and hands the 14 PS1 buttons to the game with `nativePadState`
  (registered by `runtime/sdl.c` at start; every press counts until the next vblank reads it); controller events then
  never reach SDL. Until the game has registered it (or if that fails) SDL's GameController reads the pad as before.
  Why: SDL's own Android mapping is built from `InputDevice.hasKeys` (`SDL_CreateMappingForAndroidController`): a
  shoulder button the device does not declare is left out (R1 did nothing on the AYN Thor's "Odin Controller"), and
  the L2 / R2 keys (`KEYCODE_BUTTON_L2` / `R2`, raw buttons 15 / 16) are never mapped; the port also ignored the
  trigger axes. Defaults: A cross, B circle, X square, Y triangle, L1 / R1 `BUTTON_L1` / `R1`, L2 / R2 the
  `BUTTON_L2` / `R2` keys or the `LTRIGGER` / `BRAKE`, `RTRIGGER` / `GAS` axes past half way, Start (or Menu), Select (or
  Back), the d-pad keys, the hat and the left stick. The log names every controller (`hasKeys` L1 R1 L2 R2, its axes)
  and each key / axis the first time it is pressed.
- **Button mapping.** Launcher *Opciones > Controles / Mapeo de botones*: the 14 PS1 buttons and five panel actions
  (previous / next tab, zoom out / in, hide / show the event: unbound by default; sent with `nativePanelKey`), each with
  its current controller source. A selects a row, then the next controller button, trigger or stick moved past half
  way from rest is bound (a source another row had is swapped onto it, so no button does two things); holding B for a
  second, Esc, the system back key or a touch cancels; *Restaurar por defecto* clears it. Saved as `padmap` (only the
  changed rows, `r1=k103,l2=a17+`: `kN` an Android key code, `aN+` / `aN-` an axis) and handed to `TombiActivity`
  as the intent extra `io.github.tombi.port.PADMAP`.
- **Launcher.** `LauncherActivity` (plain Canvas, "Selva" design, 1280x720 virtual space scaled to the panel) is the
  app's entry. Layout (2026-11-11 overhaul): a rail of icons down the left edge (*Jugar*, *Imagen*, *Mando*, *Extras*
  (PAL only), *Disco*, *App*; L1 / R1 or the d-pad move between them) and one flat page each, never deeper than one
  level: *Jugar* is the library (the cards on the left, the selected game with *¡A jugar!* and the essentials on the
  right: language, improved translation, aspect, skip intro); the other pages are rows drawn as switches, segments
  (aspect, renderer) or "◀ value ▶" (`LauncherView.row`). The Disc screen, the pad mapping, the custom buttons and the
  log open from a page and B returns to it; B on *Jugar* quits. *¡A jugar!* starts `TombiActivity` (SDLActivity subclass, own `:game` process, exits with the game)
  with the chosen flags as `argv[1..]`, which `loader.c` puts after its defaults and before `files/args.txt` (still
  read, so it overrides). *Opciones* (SharedPreferences): `--lang` 0/5/6/7/8, `--aspect auto|4:3|16:9|21:9`,
  `--cut-content`, `--debug-menu`, `--renderer soft|gl`, `--skip-intro`, `--hz 60`, `--fps off|auto|60|90|120|144|unlimited` (*Gráficos*), `--show-fps`, infinite
  lives/health (the `tools/port_mods.py` pokes). *Disco*: the player picks their own disc image on the device
  (SAF `ACTION_OPEN_DOCUMENT`, `.bin`/`.iso`/`.chd` or `.cue`+`.bin`): read in place through the provider's file
  descriptor (`/proc/self/fd/N`; a `.chd` is recognised by its magic) or, for a stream-only provider, copied to the
  cache first (size checked against `OpenableColumns.SIZE`); SHA-1 of `EXE/MAIN0.EXE`, then the extraction above
  (phases *Copiando / Comprobando / Extrayendo*, files done / total, Cancel with B; a truncated image or an unreadable
  sector fails with the reason). *Borrar datos…* (in-page confirmation) deletes `files/data`, the patches and caches,
  the saves only when ticked.
  **Archives** (`DiscArchive.java`, `port2/android/un7z.c`): the picked file is recognised by its first bytes. A `.zip`
  is streamed (`ZipInputStream`, any provider) and a `.7z` read in place (or copied to the cache first) by the LZMA
  SDK's 7z reader (`port2/third_party/lzma-7z`, public domain) with a streamed LZMA/LZMA2 decode of the block holding
  the image; the image inside (any folder; the `.cue`'s data track, else the largest `.bin`/`.img`/`.iso`/`.chd`) goes
  to `cache/import` after a free-space check (twice its size: it, then its files), phase *Descomprimiendo*, then is
  identified and extracted as a picked image and deleted. An archive of the disc's loose files (`SYSTEM.CNF`, no
  image: the game reads by sector number) is identified and refused naming the game; `.rar`, a file that is no disc
  image, an archive without an image or a `.cue` without its track each get their own message. The add flow has its
  own Disc screen (*Añadir juego* + the file name), so an error belongs to the file, not to the selected game.
- **Game library** (stage U2, `Library.java`). The launcher's home is *Tus juegos*: one card per disc added (logo,
  name, region, serial, status), *Añadir juego*, then *¡A jugar!* / *Opciones* / *Salir*; the focused card is the
  selected game (D-pad moves between cards and buttons by their position on screen; Start plays). Three looks,
  *Opciones > Juego > Estilo de la biblioteca*: *Carrusel* (cards in a row, buttons beneath), *Lista* (default: rows on
  the left, the selected game large on the right), *Portada* (the selected game's logo as the title, a tab per game).
  A picked image is identified by its boot executable (`disccheck.c` `nativeIdentify`: SYSTEM.CNF `BOOT`, its SHA-1;
  on the PAL discs `EXE/MAIN0.EXE`, which the boot exe loads): PAL SCES-01331 / SCES-01330 `bec8dc5f…` →
  `libtombi.so`, USA SCUS-94236 `81cbc79f…` → `libtombi_usa.so`, Japan SLPS-01144 `07d57769…` → `libtombi_jp.so`
  (docs/JP.md "Native port"; an APK built without that disc lists the game as recognised but without its library);
  an unknown disc or the PAL Rev 0 is refused with the reason. Each game
  is extracted into its own `files/games/<serial>/data` (the manifest also carries `serial` / `boot` / `boot_sha1`, as
  `tools/extract_data.py`, which `psyq.c` checks), its saves go to `files/saves` (PAL, as before) or
  `files/saves_usa` / `files/saves_jp`; the loader takes `--game-lib` / `--save-sub` from the launcher (`loader.c`; the armeabi-v7a low
  reservation is sized for the largest `libtombi*.so` of the APK). The card's logo is cut at run time from the
  player's own disc as the PC launcher does (`tools/game_library.py` `logo_sprites`, `Library.cutLogo`): the title
  overlay's sprite list `TITLE_LOGO_SPRITE_RECS` (the records with the CLUT at 128,510, up to x = -1) drawn from the
  8 bpp logo page with its CLUT (`SYSTEM/A00202.000` + `A00203.000` + `O0PTSUB0.BIN` PAL, `A00012.000` + `A00013.000`
  + `OPTSUB00.BIN` USA and Japan), saved as `files/games/<id>/logo.png`; without it the name in the title font. (A
  recognised disc the launcher does not extract reads its three files straight from the image when it is added:
  `disccheck.c` `nativeReadFiles`, .bin / .iso / .chd, also the temp image of a .zip / .7z before it is deleted.)
  Options per version: the USA and JP games get no game language, translations, NTSC switch, second-screen panel,
  cut content or button icons (all PAL-only in the port, docs/USA.md, docs/JP.md); `--aspect`, `--renderer`, `--fps`, `--skip-intro`, DualShock, vibration, the
  debug menu, infinite lives / vitality (`--poke-every 50:GAME+20:63:1`, `1:GAME+10:4:1`: named fields, the same for
  both builds) and save import / export (on `files/saves_usa/tombi_mc0.mcd`) stay. An install from before the library (`files/data`, or an image copied
  by an older version) becomes the PAL entry on the first start (a rename). *Disco y datos* shows the selected game
  (*Quitar este juego* removes its data and card, the saves stay). Build: the APK always has the PAL game; with the
  `GAME_FILES_URL_USA` secret `android-apk.yml` also runs `tools/build_full.py --version usa` and
  `port2/android/game_libs.py --version usa` (armeabi-v7a: port2/CMakeLists.txt `-DPORT_VERSION=usa`; arm64-v8a:
  `port2/wasm/build.py --version usa --until w2c` + the CMake arm64 branch) into `app/src/main/jniLibs/<abi>/libtombi_usa.so`
  (git-ignored); without the secret the step is skipped and a USA disc shows *No incluido en esta versión de la app*.
  **Renders on a PC**: `python3 port2/android/render/render.py OUT [--pal FS] [--usa FS] [--jp IMAGE] [--uilang 1]` draws the
  real `LauncherActivity` with Robolectric's native graphics (Android's Skia) at 1920x1080 (the library in its three
  looks, empty and with PAL / USA / Japan cards, the options per version, the disc screen, the dialog) and prints the
  checks of `RenderTest` (migration, key / touch navigation, arguments per version); aapt2, android-all and Robolectric
  come from Maven into `build/android-render` (~700 MB), no SDK install; `FS` = the `SYSTEM/` files of the player's
  own disc for the logos, `IMAGE` = the Japanese disc image (its logo read from it by the PC build of `disccheck.c`).
- **Launcher language.** *Opciones > Juego > Idioma del launcher*: Auto (the system's) / English / Español / Français /
  Deutsch / Italiano / Nederlands / Português / Svenska / Dansk (`res/values-xx/strings.xml`), saved as `uilang`,
  independent of the game language. Applied at once, without a restart: `LauncherActivity.getResources()` returns
  resources made for that locale (`createConfigurationContext`), so every string, Toast and dialog follows it and the
  rows are rebuilt on the next draw; no AppCompat needed (minSdk 23). Rows and buttons shrink a label that does not
  fit (`drawFit`) instead of running past the pill. The PC launcher has the same nine languages (`tools/i18n.py`;
  catalogs of fr/de/it/nl/pt/sv/da in `tools/port_launcher_lang.py`); names shared with the game (menus, places)
  follow the game's own text in each language.
- **Crash diagnosis without adb.** Everything goes to `tombi.log` in the app's **internal** files dir (`getFilesDir()`,
  the same path in both processes; Android 11+ hides `Android/data`): `TombiActivity` rotates it (`tombi.prev.log`),
  writes `[java]` lines (device, displays, arguments, uncaught exceptions, the UI thread's stack when it is blocked
  for 5 s) and passes the dir as `$TOMBI_LOG_DIR`; `loader.c` opens it first thing in `JNI_OnLoad` and logs every step
  fsync'd (reservation with `/proc/self/maps` on failure, dlopen + `dlerror`, argv, data/disc check, `port_main`
  args), `dup2`s stdout/stderr (the port's own log) into it, reports fatal signals (signal, fault address, registers,
  unwinder backtrace, code addresses on the stack, game symbol names) before chaining to debuggerd, and a watchdog
  logs frame milestones and the game thread's state after 10 s without a frame. Markers `running` (launcher, removed
  on a clean finish) and `crashed` (loader: signal, non-zero exit, start-up failure): on the next start the launcher
  shows *El juego se cerró inesperadamente* with the last 40 lines and *Copiar informe* / *Compartir* (ACTION_SEND) /
  *Exportar registro* (SAF `ACTION_CREATE_DOCUMENT`); *Opciones > Ver último registro* shows it any time.
  *Traducción mejorada* (default on in Spanish) passes `--text-patch files/patches/es_mejorada.tombipatch.json`
  (extracted from `assets/patches` when the APK carries it). Gamepad
  (D-pad, A, B/Back, Start) and touch; English + Spanish strings. Fonts Luckiest Guy (Apache 2.0, from the repo) and Nunito (OFL) are put in the APK by CI
  from google/fonts at a pinned commit into `assets/fonts` (not committed; OFL texts shipped with the APK artifact).
- **Beta releases / signing.** `gh workflow run android-apk.yml -f publish=true` creates the pre-release
  `android-beta-<run_number>` (not "Latest"; the APK renamed `tombi-port-android-beta-<n>.apk`). Optional release
  signing (zipalign + apksigner from the runner SDK) when all four secrets exist: `ANDROID_KEYSTORE_B64` (base64 of the
  keystore), `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`, `ANDROID_KEY_PASSWORD`; otherwise it stays debug-signed.
  Never commit a keystore.
- **PC builds unchanged**: same i386 disassembly, title smoke frames byte-identical, `--test-null` ok.
- **Touch controls** (`TouchPad.java`, added by TombiActivity over SDL's surface): d-pad (8 ways), the four face buttons
  (a finger between two neighbours presses both), L1 / L2 / R1 / R2, Select / Start; multi-touch, each finger keeps the
  control it went down on. The held buttons are ORed with the controller mapping's into `nativePadState`. Launcher,
  Controls page: "Touch controls" Off (the default since 2026-12-17: they show only when the player picks them) / Auto
  (shown while no physical controller is connected; a controller button or stick hides them, a touch brings them back
  only while no controller is connected, so a handheld's built-in one keeps them hidden) / Always, their opacity (20-100 %, default 60 %), their size (70-150 %)
  and "Move the touch controls" (`TouchEditActivity`: drag the six groups, d-pad, face buttons, L1+L2, R2+R1, Select,
  Start; saved as offsets in hundredths of the short side, pref `touch_layout`). By default Select sits under L1/L2 and
  Start under R2/R1 on the bottom edge; while a button is held the others of its kind fade. Four drawing styles
  (`EXTRA_TOUCH_STYLE`, pref `touch_style`). Renders: `render.py OUT --test touch --bg FRAME.png --touch-styles 0,1,2,3`.
- Not done yet: the arm64-v8a libraries have not run on a device yet (built in CI, the host code
  checked on x86-64 and under qemu-aarch64).
  Roadmap: `notes/roadmap.md` "Android".

## 5. Inventory

Generated by `python3 port/tools/inventory.py --md` (the counts include the 16 area overlays):

- Game C files: MAIN0 799, X000 523, and 304 to 546 per area overlay (7519 distinct files). There are 339 Psy-Q
  C files; the port keeps about 45 pure ones and replaces the rest.
- Psy-Q functions in MAIN0: 644 (305 without C). 107 are called directly from game C (table below). More are
  reached through Psy-Q internals that the port replaces wholesale.
- Inline asm or GTE macros: 171 files (36 distinct gte_* macros. Some names have different store offsets in
  different files, so they are translated per file). There are 3 top-level asm function bodies.
- Hard-coded addresses: 4998 `0x80xxxxxx` and 913 scratchpad literals. There are 102 explicit calls through
  function pointers, plus the object handler tables in retail data.
- **Overlay entry points:** every overlay starts with `0x1D` followed by a table of 29 absolute pointers
  (`0x800E9ECC`, ...) to `jal`/`j` entry stubs at file offset 0x1EA4. MAIN0 calls 332 distinct addresses in
  0x800E8028..0x80140000. 241 of them are function starts in at least one area overlay; the rest belong to the
  shared header or to the SYSTEM overlays.
- One game function is still in asm only: `main` (0x800163F4, 1396 bytes, translated by hand in
  `port/runtime/main_port.c`).
- Register-carried argument calls: 90 candidates (`port/tools/arity_check.py`).

Psy-Q functions called directly from game C (calls, programs):

| Function | Calls | Programs |
|---|---:|---|
| `GetClut` | 109 | MAIN0 X000 X001 X002 X003 X004 X006 X009 X010 X013 X017 |
| `AddPrim` | 87 | MAIN0 X000 X001 X002 X003 X004 X005 X006 X008 X009 X010 X011 X013 X014 X016 X017 X018 X019 |
| `GetGraphType` | 77 | MAIN0 X000 X001 X002 X003 X004 X005 X006 X008 X009 X010 X011 X013 X014 X016 X017 X018 X019 |
| `SetSemiTrans` | 63 | MAIN0 X006 |
| `SetDrawMode` | 62 | MAIN0 X000 X001 X002 X003 X004 X005 X006 X008 X009 X010 X011 X013 X014 X016 X017 X018 X019 |
| `rcos` | 56 | X001 X004 X006 X009 X010 |
| `rsin` | 56 | X001 X006 X009 X010 |
| `memcpy` | 51 | X000 X001 X002 X003 X004 X005 X006 X008 X009 X010 X011 X013 X014 X016 X017 X018 X019 |
| `LoadImage` | 41 | MAIN0 X002 X003 X004 X009 X010 X014 X016 |
| `SetRotMatrix` | 40 | MAIN0 X004 |
| `SetTransMatrix` | 40 | MAIN0 X004 |
| `SetDispMask` | 30 | MAIN0 |
| `ApplyRotMatrix` | 26 | MAIN0 X000 X004 X006 X014 |
| `RotMatrix` | 23 | MAIN0 X000 X003 X006 X009 X014 |
| `SetSprt` | 22 | MAIN0 |
| `memset` | 22 | MAIN0 |
| `MulMatrix0` | 20 | MAIN0 X000 X006 X014 |
| `SquareRoot0` | 18 | X003 X006 X009 X010 X014 |
| `EnterCriticalSection` | 15 | MAIN0 |
| `ExitCriticalSection` | 15 | MAIN0 |
| `RotMatrixX` | 13 | MAIN0 X000 X006 X009 X014 |
| `ratan2` | 13 | X006 X009 X010 |
| `RotMatrixY` | 12 | MAIN0 X000 X006 X009 |
| `SsSeqSetVol` | 12 | MAIN0 |
| `EnableEvent` | 9 | MAIN0 |
| `MoveImage` | 9 | X009 X010 |
| `OpenEvent` | 9 | MAIN0 |
| `SsSeqClose` | 9 | MAIN0 |
| `SsSeqStop` | 9 | MAIN0 |
| `ClearImage` | 7 | MAIN0 |
| `RotMatrixZ` | 7 | X006 X014 |
| `ApplyMatrixLV` | 6 | X000 X003 |
| `ApplyMatrixSV` | 6 | MAIN0 X006 X009 |
| `ChangeTh` | 6 | MAIN0 |
| `SetSprt8` | 6 | X006 |
| `SsSeqOpen` | 6 | MAIN0 |
| `SsSeqPlay` | 6 | MAIN0 |
| `SsSetMVol` | 6 | MAIN0 |
| `SetDrawLoad` | 5 | MAIN0 |
| `SsUtKeyOffV` | 5 | MAIN0 |
| `CdMix` | 4 | MAIN0 |
| `GetDrawEnv` | 4 | MAIN0 |
| `OpenTh` | 4 | MAIN0 |
| `PutDispEnv` | 4 | MAIN0 |
| `PutDrawEnv` | 4 | MAIN0 |
| `SsUtSetReverbDelay` | 4 | MAIN0 |
| `csqrt` | 4 | MAIN0 |
| `printf` | 4 | MAIN0 |
| `start` | 4 | X001 X009 |
| `CdControl` | 3 | MAIN0 |
| `CdControlF` | 3 | MAIN0 |
| `ChangeClearRCnt` | 3 | MAIN0 |
| `CloseTh` | 3 | MAIN0 |
| `DecDCTout` | 3 | MAIN0 |
| `DrawSync` | 3 | MAIN0 |
| `FlushCache` | 3 | MAIN0 |
| `SetDefDispEnv` | 3 | MAIN0 |
| `SetDefDrawEnv` | 3 | MAIN0 |
| `SetGeomScreen` | 3 | MAIN0 |
| `SsUtKeyOnV` | 3 | MAIN0 |
| `StoreImage` | 3 | MAIN0 |
| `SysDeqIntRP` | 3 | MAIN0 |
| `sprintf` | 3 | MAIN0 |
| `CdControlB` | 2 | MAIN0 |
| `ClearOTagR` | 2 | MAIN0 |
| `DecDCTin` | 2 | MAIN0 |
| `DecDCTinSync` | 2 | MAIN0 |
| `DecDCToutCallback` | 2 | MAIN0 |
| `DecDCTvlc` | 2 | MAIN0 |
| `DrawOTag` | 2 | MAIN0 |
| `GetGp` | 2 | MAIN0 |
| `InitCARD` | 2 | MAIN0 |
| `OpenTIM` | 2 | MAIN0 |
| `ReadTIM` | 2 | MAIN0 |
| `SetBackColor` | 2 | MAIN0 |
| `SetColorMatrix` | 2 | MAIN0 |
| `SetFarColor` | 2 | MAIN0 |
| `SetShadeTex` | 2 | MAIN0 |
| `SpuQuit` | 2 | MAIN0 |
| `SpuSetReverb` | 2 | MAIN0 |
| `SsUtSetReverbFeedback` | 2 | MAIN0 |
| `StClearRing` | 2 | MAIN0 |
| `StFreeRing` | 2 | MAIN0 |
| `StGetNext` | 2 | MAIN0 |
| `StUnSetRing` | 2 | MAIN0 |
| `StartCARD` | 2 | MAIN0 |
| `StopCARD2` | 2 | MAIN0 |
| `_bu_init` | 2 | MAIN0 |
| `_patch_card2` | 2 | MAIN0 |
| `bzero` | 2 | MAIN0 |
| `callObjectInteraction` | 2 | MAIN0 |
| `CdRead` | 1 | MAIN0 |
| `CdReadSync` | 1 | MAIN0 |
| `CdSync` | 1 | MAIN0 |
| `GetTPage` | 1 | MAIN0 |
| `RotTransPers` | 1 | MAIN0 |
| `SpuGetAllKeysStatus` | 1 | MAIN0 |
| `SpuIsTransferCompleted` | 1 | MAIN0 |
| `SpuRead` | 1 | MAIN0 |
| `SpuSetTransferStartAddr` | 1 | MAIN0 |
| `SsIsEos` | 1 | MAIN0 |
| `SsUtChangePitch` | 1 | MAIN0 |
| `SsVabClose` | 1 | MAIN0 |
| `SsVabFakeBody` | 1 | MAIN0 |
| `SsVabFakeHead` | 1 | MAIN0 |
| `SysEnqIntRP` | 1 | MAIN0 |
| `callback` | 1 | MAIN0 |

## 6. Milestones and effort

Estimates are for one experienced developer and assume the decomp keeps its current state.

| # | Milestone | Content | Effort |
|---|---|---|---|
| M0 | Headless prototype (**done**) | All MAIN0+X000 C compiled for the host, retail-image data model, thunks, coroutine tasks, software GTE, CD reads, pad buffers; boots to the title overlay | done |
| M1a | Title + AREA00 (**done**) | SYSTEM overlay set with dispatch, MIPS interpreter fallback, automatic register-carried arguments, scripted pad, raw-video pipe; title screen, new game, first room, dialogue, walking | done |
| M1 | Window + input + pacing (**done**) | SDL2 window in a host-native viewer process (`--window`), keyboard and game controller, 50/60 Hz pacing (`--hz`), audio through SDL; save states (`--save`/`--load`); `.cue` sheets as `--disc`; memory cards as 128 KB `.mcd` files | done |
| M2 | Software renderer | GP0 decoder + rasteriser (textured/gouraud/semi-transparent/dither), display area from DISPENV; the boot logo and AREA00 visible | 2–3 weeks |
| M3 | SYSTEM overlays | decompile (or non-matching C) O?PTSUB0, D?SPSUB*, G?OVER, I?NFO*; MDEC + STR movies or skip | 3–6 weeks |
| M4 | All areas | per-area symbol prefixing + overlay dispatch, fix register-carried calls and other ABI issues found by playing every area; correctness audit vs. an emulator (RAM diff per frame on the same inputs: compare the native build to PCSX/Duckstation traces) | 3–5 weeks |
| M5 | Sound | software SPU + libsnd on the console's tick, XA audio of the movies (**done** in `port2/`, "Audio" below) | 2–3 weeks |
| M6 | GL renderer + enhancements | GLES3/GL3 backend, internal resolution, widescreen, PGXP-style precision, **interpolated high frame rates** (`--fps`, both renderers: done) | 3–4 weeks |
| M7 | Android | SDL android project, armeabi-v7a (**APK builds in CI**, §4 "Status"), SAF disc import, touch controls; arm64-v8a through the wasm2c build (in the same APK since 2026-11-03) | 2 weeks (+3–4 weeks for 64-bit) |

**Main blockers today:**

- The SYSTEM overlays are compiled in (O0PTSUB0 25/27 matched, the rest largely); their missing functions run
  in the MIPS interpreter.
- MDEC/movies, SPU and the renderer are not written yet.
- The register-carried argument calls are forwarded automatically; wrong guesses must be fixed per area.
- The 32-bit pointer model rules out arm64 until phase 2.

## 7. Lessons from other projects

| Project | What it does | What we take |
|---|---|---|
| [PsyCross / Psy-X](https://github.com/OpenDriver2/PsyCross) (MIT; used by [REDRIVER2](https://github.com/OpenDriver2/REDRIVER2), grew out of the TOMB5 PC port's "emulator" layer) | Psy-Q-compatible headers; software libgte; libgpu over OpenGL with **emulated PSX VRAM**; **PGXP-Z** (precise GTE vertex cache, perspective-correct, Z-buffer); SPU over OpenAL (ADPCM, "SPU-AL"); libcd on BIN/CUE; SDL2 window and input; Emscripten target | This is the closest match to our design: game C unchanged, the Psy-Q API reimplemented. Our M2/M6 renderer follows the same split (VRAM texture + GP0 decoding + optional precise vertices). **Option:** link PsyCross as an external dependency (fetched by CMake, never vendored) instead of writing `shims/psyq.c` further. Its libgpu works at the API level, so our OT walk would be replaced by its `DrawOTag`. Check how its ordering tables and pointer widths fit our retail-image data model before switching. |
| [PSY-Z](https://github.com/Fancy2209/psyz) (spin-off of [sotn-decomp](https://github.com/Xeeynamo/sotn-decomp)'s psxsdk, reusing Sozud's psy-q-decomp) | A drop-in Psy-Q replacement for Linux/macOS, **32- and 64-bit**. It favours API compatibility over hardware accuracy. 64-bit needs `u_long*` OT pointers changed to an `OT_TYPE*` | For phase 2 (64-bit), adopt the same `OT_TYPE` convention in our headers behind `#ifdef PORT`, and reuse its approach of building the decompiled Psy-Q C itself where it is hardware-free (we already do this for about 45 prim helpers). |
| [sotn-decomp `src/pc`](https://github.com/Xeeynamo/sotn-decomp/tree/master/src/pc) | A PC build of the decomp from the same C. Each overlay is linked as its own unit with stubs (`ovl_stubs.c`, `stubs.c`), with platform files (`io.c`, `pc.c`) beside the game code | Confirms the "same src/, separate build, stub what is missing" approach. Stub every missing symbol automatically and report it; our generated thunks do this. |
| Wipeout Phantom Edition (fan source port of the PS1 Wipeout; [report](https://www.retrorgb.com/wipeout-phantom-edition-a-new-source-port-for-the-1995-original.html)) | Uncapped render rate with the simulation **decoupled from rendering through interpolation** | The model for M6: fixed logic tick, interpolated render state. Our variant hooks the GTE matrix and prim layer instead of rewriting the game's draw code. |
| Parasite Eve II PC (closed source, [news](https://ixbt.games/en/news/2026/09/14/spustia-27-let-modder-perenosit-parasite-eve-ii-na-pk-s-ulucsennoi-grafikoi-i-podderzkoi-vysokogo-razreseniia.html)) | Reported to recompile the PS1 code to a native Windows executable with higher-resolution assets | No code to study. It shows that static recompilation is an alternative where C is missing, for example for our SYSTEM overlays as a stopgap. |
| PS4/PS5 PS1 Classics 60 Hz patch ([report](https://www.techradar.com/news/sonys-ps-plus-classics-fix-has-only-made-things-worse)) | Converted PAL to 60 Hz by blending frames, which caused ghosting | A warning: never blend frames. Interpolate state, not images. |

No third-party code is copied into this repository. Any of these libraries would be fetched at configure time
under its own licence (PsyCross is MIT).

## Milestone M2 (in progress)

Done:
- **Area overlays native**: `gen_port.py area_plan` compiles X001..X019 (prefix `X0nn_`); functions whose bytes equal
  X000's run X000's code; X000 functions that differ in some area are renamed `X000_<name>` and reached through
  dispatch thunks. The resident area is recognised by two signature words (`port_areas`), looked up in
  `port_areamap`. Short calls are forwarded by the callee's address and by the widest definition across areas /
  SYSTEM overlays. AREA01 (debug select) runs with 0 interpreted calls; AREA00 frames unchanged.
- **Asm-only MAIN0 functions** `func_800416B8`, `func_8004AE7C`, `func_80038184` in C (`runtime/main0_handwritten.c`).
  `--check ADDR` runs each call interpreted and native on the same state and compares RAM/scratchpad/return
  (func_800416B8: 1182 calls, 0 differences; the other two are not reached in the tested runs, 80038184 has no caller).
- **Sound, first step**: `shims/sound.c` software SPU (ADPCM, ADSR, pitch, 24 voices) + high-level libsnd (VAB from
  SsVabFakeHead, SEQ sequencer, SsUtKeyOnV effects); `--dump-audio out.wav`. Title music matches tools/audio.py in pitch.
- `--poke FRAME:ADDR:VALUE[:SIZE]` (debug area select: `--poke 900:1F8001B4:1`), `-v` prints area/section/player x,y.
  port2 also takes `ADDR` as `NAME[+HEXOFF]` (`GAME+C`, `GAME+20`, `SCRIPT_FLAGS`, `PLAYER+98`, `GVARS`,
  `IS_DEBUG_MODE_ENABLED`: `port_addr_of_name` in `shims/psyq.c`), resolved to the release the build runs
  (`gen/version/port_version.h`); the launchers' mods use these, so they work in the USA build too.
- The BIOS kernel area (KUSEG 0..0xFFFF) is mapped to the RAM object (page 0 needs root / mmap_min_addr 0), so NULL
  reads see zeros as on a PS1 (fixes area 0 section 3).

- **Every room of the disc runs from the debug select** (96 of 96: all `ROOM_COUNTS` sections minus the 13 empty-load-list
  rooms, which crash in the real game too, see tools/psxemu/rooms.py `DOOR_ROOMS`). Contact sheet of frame 2000 of each
  run: the sweep script pokes `GAME.selectedArea/Section` (0x8009C960/2) at frame 1250 and presses Circle at 1300.
  Some sections are redirected by the game itself (AREA19 sections 0/1 load AREA02 0/1, as in tools/psxemu; 4:5, 4:12,
  4:17, 9:6 continue into another section). What was wrong, all in the generator/runtime:
  - AREA02 section 0 and AREA05/08 section 0 really load `I0NFO.BIN` / `I0NFO2.BIN` at the overlay base (the
    emulator does the same). MAIN0 calls those overlays' functions by the X000 name of the same address
    (`drawCategory7Objects` -> 0x800EC710), so X000 functions that share a start address with any SYSTEM overlay
    function are now "varying" and dispatched (gen_port.py `area_plan`).
  - `LoadClut`/`LoadClut2` were stubs (AREA02 backdrop drawn with CLUT 0).
  - Typed data aliases in area C (`D_1F8002DCx`, `DAT_1f800310p`, 41 names) were linked as call thunks; they now
    resolve to their address (AREA14).
  - The forwarding pass dropped forwarded arguments on `else f(...)` / `return f(...)` lines (its prototype rewrite
    took them for declarations), and per-file renamed callees (`#define fa fa__8013839C`) now get the arity of their
    address (AREA10 `updateL2Type1FObject` -> leaf butterfly).
  - Area dispatch entries named `X0nn_<unit name>` instead of the name the C file defines (`func_801167A0.c` defines
    `area6ScriptOp`): the thunk resolved to itself and looped forever (AREA06 hang).
  - Data that area C defines inside the overlay region is now bound to its retail address like MAIN0 data (X004's
    6-entry koma pig animation table was indexed past its end: garbage frames, a runaway sprite loop wrote 450 KB of
    primitives over the overlay; AREA04 sections 5, 6, 11).
- **Real-time audio**: `--pipe-audio FIFO` writes raw s16le stereo 44.1 kHz per vblank. FIFOs are opened read-write
  (no open-order deadlock with players) with 1 MB buffers, SIGPIPE is ignored, and audio is produced before video
  each vblank. Live: `ffplay -f s16le -ar 44100 -ac 2 a.fifo` next to the video `ffplay`; with `--realtime` the game
  is paced at 50 Hz, without it a blocking audio player paces the game. One ffmpeg process reading both FIFOs
  deadlocks (it interleaves inputs by timestamp and blocks on audio while the video FIFO is full), so use one
  consumer per FIFO (recording: two ffmpeg processes, then mux).
- Debug helpers: `--dump-ram FRAME:PATH` (2 MB RAM + 1 KB scratchpad, same layout as a tools/psxemu dump, for RAM
  diffs against the emulator), `--dump-packets FRAME` (every GP0 packet of that vblank), and the fault report names
  the interpreted function and pc.

Pending:
- **Walking AREA00 -> AREA02 (with one progress flag poked).** Sections 0/1/2 of AREA00 are one map
  (updateA00ScrollController: sec0 -> sec1 at x>=0x4ED,y<-0x95; sec1 exit 0 at x>=0xA46,y>=-0x122; sec1 exit 1 (the tree
  hollow) at x>=0x938,y>=-0x64 only when `0x8009CFED == 1`; sec1 -> sec2 at x>=0x9DD,y<-0x18F; sec2 exit 1 at
  y<-0x559,x<0x88C on plane 0x1C2); sec3 (elder's house, a00CameraController) exit 1 at x>=0x12B,y<-0xDB, exit 0 at
  x>=0x157,y>=-0x38. The exits fire as soon as the position test passes (tryStartItemInteraction needs no button).
  This run starts in the elder's house from the debug select, plays the elder's dialogue and event (the game drops
  Tombi into sec2), walks down to the blue egg in sec1, climbs the trunk, grabs the egg (lands on it) and throws it,
  and walks into the hollow; the hollow's flag (set by I0NFO3 `func_800E86AC`, i.e. later in the game) is poked:
  ```
  build/port/tombi --frames 6500 -v --poke 900:1F8001B4:1 --poke 4000:8009CFED:1 --pad-script 1000:start,1200:down,\
  1220:right:2x3/8,1350:circle,1900:cross:3x40/30,2300:cross:3x40/30,2700:right:400,3100:cross+right:30x8/60,\
  3600:right:100,3750:cross:25,3760:right:30,3850:square:5x20/40,3900:cross:25x10/50,4450:right:400
  ```
  The door transition loads AREA02 section 3 at frame 4563 (its I0NFO3 overlay, the same files as the debug select)
  and shows the "CLEAR 2000" event banner.
- **Why the hollow needs the flag (checked, no poke-free way through it).** `0x8009CFED` is written in one place,
  I0NFO3 `func_800E86AC`, the section handler of AREA02 section 3: that room is the underground tunnel network
  (I0NFO3 is its overlay: no jumping, the pad walks Tombi along the tunnels, a mine cart at the east end). Its
  five exits are position tests on the player (`D_800A6038`): exit 0 at x 0x448..0x478, y -0x474..-0x460
  (-> AREA02 sec 4), exit 1 at x<0x99, y -0x4FE..-0x47E (-> AREA02 sec 5), **exit 2 at x<0x99, y -0x2E8..-0x268
  sets the flag and leads to AREA00 sec 1 spawn 2, i.e. out of the hollow**, exit 3 at x 0x65F..0x6A7, y
  -0x2D0..-0x2BC (-> AREA01 sec 3), exit 4 at x 0x667..0x6AF, y -0x4B0..-0x497 (-> AREA04 sec 11). So the hollow
  is a one-way shortcut that the game opens from the tunnel side, later in the story. The tunnels to exits 1/2/4
  are themselves gated by event flags in I0NFO3 `func_800E847C` (`D_8009CE21`, `D_8009CE24`, `D_8009CE34`: one-way
  slopes at x 0x2FC..0x36F, 0x3B6..0x3E9, 0x510..0x5AB), so from the debug select only exit 3 is open. The
  spawn/exit tables are `D_80079A48[area][section]` (8 bytes: x, y, type, next area, section, spawn;
  `python3 port/tools/exits.py AREA [X0nn.BIN]` prints them); AREA00's are in X000 at 0x801384A8.
- **AREA00's other exits, measured in the port** (all three with the debug select only, `--poke 900:1F8001B4:1`):
  sec 1 exit 0 (x>=0xA46 at ground level, -> AREA00 sec 5 -> AREA10) is behind the hollow wall: walking right
  stops at x=2360 (`hollow0` run). sec 0 exit 0 (x>=0x4A2, -> sec 4, the white tower) is behind the purple bushes
  at x=1100 and the "fog" villager at x~1000 (his dialogue triggers on contact). The way up to sec 1 (x>=0x4ED,
  y<-0x95) is the hut: running jump from x~965 onto the lower bush (1100,-99), jump onto the balcony with the
  pink villager (1095,-147); the next ledge is the collision plane-1 floor at x 1096..1176, y -212 (player y
  -232), 7 px above Tombi's jump (peak -225 from the balcony); not solved (grab, bush bounce or another object).
  **The 7 px are not a port bug** (checked this round, see "Pad input and jump arc" below): the port's jump arc is
  the emulator's frame by frame, so the real game cannot reach the ledge with a plain jump either.
  sec 2 (above sec 1, reached by the trunk at x~2290 and the ledge with the white egg) has no static floor between
  y -500 and the house platform at -1360 (x 2064..2688): the climb is on objects (stone pillars at (2909,-432),
  a beam at (3040..3125,-619), a net, a vine); thorns at x>=3119 hurt; not solved either. `port/tools/colmap.py`
  draws a section's static floors from a `--dump-ram` image (per depth plane; objects are not in it).
- **AREA00 sec 0 from a new game, no poke (round 4): the hut ledge is reached, the way on is the "Clear the Fog" event.**
  Mechanics read in src/ and checked in the port: a bite grab needs Tombi *falling* (`wac`==1, set at the jump's peak
  in playerStepJump or when velY>0x400) and overlapping the object from above (`objectBoxOverlapSideFacing` < 3):
  komaPigContact / playerContactCat2Type08 then set `wac`=2, step 14 (playerStepBitten, Tombi rides the object), any
  other contact with a pig hurts him. Cross while holding = step 15 (playerStepBittenJump, the normal jump table
  `DAT_80115468[u]`, u = `GV2.bb3` + 4*dash, u=0 here: velY -976 -> 76 px); a *new* Cross/attack press during the jump
  throws the object (substep 2 freezes Tombi for the throw animation, no height gain; the throw also happens by itself
  near the floor) and the pig becomes a layer-1 projectile that kills what it hits. Holding without jumping eats the pig
  after ~30 frames. Type 0x0e objects (cat-2 type 14: the apple on the tree at (853,-236)) give velY -0x600 in
  playerBittenJumpType0E. The red bird at the hut is cat-2 type 8 (playerContactCat2Type08): touched from the side it
  grabs Tombi (step 0x40 playerStepGrabbedStruggle) and lifts him 1 px/vblank at x 1181 to y -393, then drops and hurts
  him; >10 new d-pad presses within 255 vblanks break free (the carry does not pass the x=1200 scroll wall). The hut
  balcony girl is a koma pig subtype 9 (type 2): she hurts on contact, so she is grabbed and thrown first.
  The ledge above the balcony (plane 1, y -212) is reached with **Up+Cross** (the lane jump into the background plane)
  from x 1164: Tombi lands at (1168,-232). Walking right onto the roof reaches x 1182, y -286, and the fog event starts
  (`a00IntroEventScroll` state 0: x>=0x49E, y<-0xE7 in section 0 -> `D_8009C966`=1, event 2 started, "CLEAR THE FOG 500"
  banner, frame 5480). The route (pad script, 50 Hz vblanks; save states replay it exactly, so it was built from
  states and then run from frame 0):
  ```
  build/port/tombi --frames 5760 -v -v -v --pad-script 1000:start:4,1504:cross:3x4/33,1736:select:3,1859:cross:3x18/43,\
      2700:right:150,2860:right+cross:30,2890:right:60,3010:right+cross:3,3062:cross:15,3080:cross:3,3160:right:300,\
      3160:cross:30x5/60,3610:right:100,3720:cross:3x40/25,4710:left:120,4840:right:60,4870:cross+right:40,4960:cross:40,\
      5010:cross:3,5020:right:30,5046:cross:30,5130:right:40,5175:up+cross:30,5210:right:100,5320:right+cross:30,5360:right:300
  ```
  Start, opening dialogue; walk to the first tree (x 227) and jump over it with Cross held (2860); fall onto the pig at
  x 338 (3010: grab at 3056), jump straight up holding it (3062) and throw it right (3080: it clears the pig on the
  stone pillar at (429,-140)); run right with jumps (the pillar is flipped onto, step 7/11, and the hill after it);
  the hooded villager's dialogue at x 998 (3720: Cross taps); back to x 929 and a running jump onto the lower bush
  (4870, swing on the hook, step 6), Cross onto the balcony (4960, Tombi at (1096,-147)); hop onto the girl (5010,
  grab at 5037), Cross (5046: jump + auto throw), walk to x 1164, Up+Cross (5175) onto the plane-1 ledge (1168,-232),
  Right+Cross (5320) onto the roof at (1182,-286) -> fog event. `--poke 900:1F8001B4:1` is not a movie skip: it opens
  the debug area select (the movie is skipped by Start). Sheets: scratchpad `port_r4/route_ledge.png` (grab, throw,
  balcony, ledge) and `port_r4/route_fog.png` (the event banner).
  **What gates sec 1:** updateA00ScrollController keeps `subtype`=1 (scroll clamped at x 1200, `animFrame`=0x4B0) until
  `D_8009C966`==3 or `GCD.bcda6`==0xFF; only then does x>=0x4ED, y<-0x95 switch to section 1. `D_8009C966` becomes 3 at
  the end of the fog event (`a00IntroEventScroll` state 4), which waits in state 1 for `GAME.area00_eventControl & 1` and
  `GVARS.b30`==3; `GVARS.b30`=3 is set by playerStepUseItem when **item 4** is used (`DAT_8009c941`==4), and the tornado
  (a00TornadoStep, spawned by `playerInitAreaHook` while `bcda6`!=0xFF) also needs eventControl bit 1 to leave `b30`=1. No
  writer of eventControl bit 1 is in src/ (it comes from an overlay / event script), so the item and the flag are the
  next things to find; the port runs every step of the route without a fault.
- **Walking AREA02 -> AREA01 (no progress flag poked):** from the debug select into AREA02 section 3, the tunnels
  lead to exit 3 and AREA01 section 3 at frame 2747:
  ```
  build/port/tombi --frames 3400 -v --poke 900:1F8001B4:1 --poke 1250:8009C960:2:2 --poke 1250:8009C962:3:2 \
      --pad-script 1000:start,1300:circle:3,1600:right:500,2110:up+left:340,2455:up+right:300
  ```
  AREA01 sec 3 (autumn village behind the hut) continues right to a cliff at x=2014 that Tombi climbs to y=-939;
  its exit 1 (x>=0x7FC, y>=-0x293, -> AREA01 sec 4) and exit 2 (x>=0xB4B after x>=0x821, -> AREA09) are beyond it;
  not reached yet.
- Talk button crash fixed on the way: `playerTryTalkToNpc` reads its counter through a second name of the same
  address (`D_1F80019Es`), which gcc kept in a register; such names are now declared volatile by the generator.
- Sound: reverb, libsnd details (voice priorities, NRPN loop counts); an SDL audio callback once there is a window.

### Pad input and jump arc (checked)

- **Scripted pad delivery is exact.** `readPadPort` runs once per vblank from `updatePadInput` (the game's main task,
  `ThreadWaitFrames(1)`), and `port_pad_vblank` fills the PadInitDirect buffer before the vsync callback of the same
  vblank, as the libpad driver does in the vblank interrupt. `-v -v` prints each read; a press held N vblanks is read N
  times in the title menu, in the memory card slot screen (title -> LOAD -> slot) and in the in-game save screen:
  ```
  build/port/tombi --frames 1700 -v -v --pad-script 1000:right:3,1050:start:3,1300:right:3,1400:left:1,1500:right:8,1600:left:8
  build/port/tombi --frames 2100 -v -v --menu 1700:4 --pad-script 1000:start:3,1300:cross:3,1600:cross:3,1800:right:3,1900:left:1,2000:right:8
  ```
  Right/Left of 3, 1 and 8 vblanks each move the slot cursor (frame dumps checked). The earlier observation (a 3-frame
  press not registering in the save prompt) was not reproducible; the one real hole was in `--window`: the viewer
  sampled the key state once per frame, so a tap shorter than a frame was never sent, and the game kept only the last
  sample drained in a vblank. Now the viewer latches a key or controller button pressed since its last sample
  (`tapped`), and `port_window_poll_pad` ORs every sample drained in the vblank into that vblank's state. Checked under
  Xvfb with xdotool (`Xvfb :77 &`, `DISPLAY=:77 build/port/tombi --window --realtime -v -v ...`, then `xdotool key Right`,
  `xdotool keydown Left; sleep 0.2; xdotool keyup Left`): a 12 ms tap is read once, a 200 ms hold 10 times, a 30 ms
  tap 3 times.
- **Jump arc = emulator.** `python3 port/tools/jumpcheck.py out.txt` plays, in tools/psxemu, a new game, the opening
  dialogue (`capture.TALK`) and three jumps in AREA00 sec 0 (standing; running; Cross held 30 vblanks) and logs the
  player x,y per frame. The same inputs in the port (Start at vblank 1000, the emulator's script offsets added):
  ```
  build/port/tombi --frames 3340 -v -v -v --pad-script 1000:start:4,1504:cross:3x4/33,1736:select:3,1859:cross:3x18/43,\
      2693:cross:3x4/33,2915:cross:3,3008:right:40,3048:right+cross:3,3051:right:90,3171:right:40,3211:right+cross:30,3241:right:60
  ```
  Both give y = -52,-56,-60,-63,-67,-70,-74,-77,-79,-82,-84,-86,-88,-90,-91,-92,-93,-94 (4 frames) ... -51,-52 for the
  standing jump (peak 42 px, 37 vblanks in the air), the identical running arc (-48 -> -90, x 123 -> 221), and with Cross
  held 66 px (-53 -> -118) onto the first tree at x 242; the emulator's trace only differs by single-frame glitches of
  its own (it slices vblanks by instruction count). So the port's physics (software GTE, fixed point, vblank pacing)
  match, and the sec0 hut ledge (85 px above the balcony vs the 78 px full jump) is not reachable by jumping in the
  real game either; the legit AREA00 route still needs another mechanic (a grab, a bounce or an object) or the sec2
  object climb. Not solved this round.
- **Save states replay exactly (checked).** The earlier observation (a run continued from a `--save` state taken in sec 0
  at frame 3160, Tombi idle at x 227, "does not walk on" when Right is held from 3180) was a misread, not a bug: the
  fresh run does not walk on either. At x 227 Tombi stands against the first tree (x 242) after the running jump, so
  Right alone never moves him; the jumpcheck run gets past it with the Cross-held jump at 3211. Verified with the
  fresh run (`--save 3160:s.state --dump-ram 3161:fresh.ram`) against `--load s.state --dump-ram 3161:load.ram`, same
  `--pad-script` (the jumpcheck prefix up to `3051:right:90`, then `3180:right:200`, and again with `3171:right:200`):
  the 2 MB RAM + scratchpad images at 3161 are byte-identical (`cmp`), and the `-v -v -v` x,y trace and the `-v -v`
  pad-read trace of frames 3161..3400 are identical (240 lines, `diff` empty). There is nothing game-observable outside
  the state: every writable mapping of the binary is in it (VRAM, SPU, GTE, coroutine stacks, pad edge state, CD
  position), and the runtime takes no anonymous mappings besides the PS1 memory.
- **Player sprite missing in the I0NFO rooms (fixed).** AREA02 sec 3 (underground tunnels) showed no Tombi, and
  `--dump-packets` had his two textured quads collapsed to a point. The black regions of that room are the room itself
  (tools/psxemu renders the same black; the rest of the frame, VRAM and the GP0 packet list match packet for packet).
  Cause in the generator: `gen_port.py` dropped every empty asm with operands as a register-allocation hint, but
  `asm("" : "=r"(out) : "0"(in))` with two different names is a move (the old gcc's `move`), and I0NFO/I0NFO2/I0NFO3
  `func_800EAD48` (the overlay's player draw, `drawPlayer` type 1..3) computed its slice table pointer from the
  uninitialised output. Tied outputs are now emitted as `out = in;` (`tied_asm_moves`); it also gives
  `padDirNextPort` (control/index) and one `clearObj = obj` their values. Checked: port frame 1800 of
  `--poke 900:1F8001B4:1 --poke 1250:8009C960:2:2 --poke 1250:8009C962:3:2 --pad-script 1000:start,1300:circle:3`
  against the emulator (`capture.base_state`, area 2 section 3, +140 vblanks): Tombi drawn at the same place; the
  jumpcheck trace in AREA00 is unchanged.

## Windows build (tombi.exe, tombi-view.exe, tombi-port.exe)

*Superseded: the Windows build of the native-pointer port is "M3: Phase 3" below (tombi2.exe, no fixed addresses);
this section documents what the fixed-address `port/` needed and why it was abandoned.*

The same freestanding i386 binary, cross-compiled with mingw-w64 on the Win32 API; `port/runtime/sys_win32_i386.c`
is the counterpart of `sys_linux_i386.c` (same `port_*` interface, picked by `port/CMakeLists.txt` from the platform).

```
sudo apt-get install gcc-mingw-w64-i686                 # cross compiler (Ubuntu); wine32 to try the result
curl -LO https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-devel-2.30.11-mingw.tar.gz && tar xzf SDL2-devel-2.30.11-mingw.tar.gz
cmake -S port -B build/port-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/cmake/mingw-i686.cmake \
      -DPORT_SDL2_MINGW=$PWD/SDL2-2.30.11/i686-w64-mingw32
ninja -C build/port-win                                  # -> build/port-win/tombi.exe, tombi-view.exe (needs SDL2.dll next to it)
wine build/port-win/tombi.exe --frames 600 --exe game/MAIN0.EXE --disc game/disc/Tombi.bin
python3 tools/port_launcher.py                          # the launcher (Qt/PySide6, tools/i18n.py); uses build/port-win/*.exe on Windows
```

- **Symbols.** The game is compiled with `-fno-leading-underscore -mno-ms-bitfields` so the generated tables (`syms.ld`,
  `thunks.S`, `funcmap.c`) are identical on both hosts; the few kernel32/winmm imports are declared in the runtime with
  their decorated names (`_CreateFileA@28`). `gen_port.py link` skips those undefined names and, for mingw, emits the call
  thunks as plain globals linked last (a COFF weak symbol with a body is not a definition for the mingw ld) and no `.type`.
  A game C file that *defines* a retail-named datum (`char D_80098c44[844] = {...}`, `fileLink FILE_LINKS[1119]`) is
  rewritten by `gen_port.py` (`retail_definition`) into `extern` of the retail name plus a copy named `port_copy_<name>`:
  the ELF link binds the defining object's own references to the `syms.ld` address, but a COFF object resolves them
  section-relative at assembly time, so before this the Windows build read SYS/LD0SYS.BIN into queueLoadList's native
  `D_80098c44` while the rest of the game read the (empty) lists at 0x80098C44, walked `queueLoadList(0)` through the
  kernel area, queued garbage file ids and asked the disc for lba 218357 (`CdRead failed`). `retail_definition`
  applies at file scope only (`filter_src` tracks the brace depth outside comments and strings): the matching
  sources also declare locals on unindented lines, and `int *h;` in `ObjMotionStep` (the object's x-position
  pointer, one line with the body) was rewritten to `extern int *h;` because `x000.full.ld` PROVIDEs the lib
  aliases `f`, `g`, `h` (`h` = SfxPlay2 at 0x8001E560, native code in the port). The store `h = o->h` then went
  to SfxPlay2's first bytes, `fault address=10006d5c (write)` at `ObjMotionStep+0x16` the first time the player
  bit a pig (`playerStepBitten` → `playerBiteHoldType02`). `check_retail_rewrites` stops the generation if a
  rewrite ever lands inside a block again. Checked: the 28 frames dumped every 200 vblanks of the 5760-frame
  AREA00 route below (pig grab at 3056) are identical between the Linux build and the exe under Wine.
- **Memory.** One 2 MB pagefile-backed section (`CreateFileMapping`) mapped with `MapViewOfFileEx` at 0x80000000 and
  0xA0000000 (the image is linked `--large-address-aware` and based at 0x10000000), the scratchpad/I/O page with
  `VirtualAlloc` at 0x1F800000. The KUSEG mirror at 0x00010000 is where Windows puts its own early allocations
  (the process parameters, the default heap, sometimes a thread stack), and the game *draws* through KUSEG pointers:
  the ordering tables and primitive buffers at 0x80090000-0x800CFFFF are reached masked with 0xFFFFFF (SetSprt,
  modelDrawFT4/GT3/GT4, drawObjectSpriteScaled, compactOrderingTable: 29 million such accesses in 4300 frames under
  `--no-kuseg`), so a block of that range in use by Windows meant the game wrote its packets over the host's heap
  and read them back through the KSEG0 view (garbage picture, then a jump to a wild pointer such as
  `eip=7fac06e8`, a heap word; Wine keeps its own data at 0x110000-0x1FFFFF, above the game's range, so it never
  showed). So when the range is not free, `start` runs the exe again with `CREATE_SUSPENDED`, reserves every free
  64 KB block of 0x10000-0x1FFFFF in the child with `VirtualAllocEx` before its loader has made a heap, resumes it
  and relays its exit code; the child (`PORT_KUSEG_CHILD=1` in its environment) releases the reservations in
  `port_setup_memory` and maps the mirror there (`-v` logs both steps). What still cannot be mapped is listed by the
  warning; `--kuseg-strict` stops there, `--no-kuseg` maps nothing and logs every emulated access (which code uses
  KUSEG), `--fake-kuseg` gives the game private memory instead of the mirror (reproduces the Windows failure under
  Wine: garbage packets, crash at frame 758). Page 0 cannot be mapped on Windows: accesses below 0x200000 that fault
  are emulated in the exception handler by copying the instruction into an executable scratch page with its memory
  operand rewritten to the KSEG0 address of the same byte (one exception per access, so only the stray NULL-pointer
  reads and the unmapped KUSEG blocks go this way).
- **The KUSEG mirror is not load-bearing any more.** On a real Windows 10 machine the relaunch still left blocks of
  0x10000-0x1FFFFF in use (the loader, a DLL or security software had them before `VirtualAllocEx` ran) and the game
  died in the title video exactly like `--fake-kuseg` under Wine: the video stuttered (one exception per packet word
  written through the unmapped blocks), the ordering table held a link `0x80d6a8a8` and `DrawOTag` crashed at frame
  758 after `[gpu] unknown GP0 command e8` (garbage packets). The fix is at generation time, `gen_port.py
  port_kuseg_mask` (in `filter_src`, so `src/` is untouched): the game keeps its primitive buffer pointer masked
  with 0xFFFFFF (`NEXT_PRIM` / `D_1f800164` / `G164` / `SPAD.p164 = (int)(LOAD_BUFFER_ALT + i * 0xc000) & 0xffffff`
  in 15 files) and `compactOrderingTable` masks the table pointer the same way; the port emits `(... & 0xFFFFFF) |
  0x80000000`, the same byte through the always-mapped KSEG0 view. Two things relied on the KUSEG pointer's zero top
  byte and are rewritten with it: the whole-word link store `*(unsigned long *)otz = (unsigned long)p;` (the
  modelDraw* / drawModelUnlit / otadd idiom, 36 sites: a KSEG0 pointer stored whole would put 0x80 into the tag's
  length byte, so the port stores the 24-bit link) and `compactOrderingTable`'s walk, which compares links with
  pointers and follows them (`fixes.txt`: 24-bit comparison, KSEG0 dereference). `DrawOTag` (shims/gpu.c) ORs
  0x80000000 into every link before following it, as before. Checked with `--no-kuseg` (now on Linux too: no mirror
  mapped, every access below 0x200000 emulated and tallied per site with its symbol by `port_low_report` at exit):
  **35,858,034 emulated accesses in 5000 frames (title + AREA00) before, 0 after**, and the 100 frames dumped every
  50 vblanks are identical to the previous build's; under Wine the exe passes 2500 frames with `--fake-kuseg` and
  with `--no-kuseg` (0 emulated accesses), same frames. The mirror and the relaunch stay as a fallback for code
  the rewrite does not know (a new idiom shows up as a non-zero `--no-kuseg` count, or on Windows as a slow
  game plus the tally in the log). The tally is now printed at every normal exit too (`port_quit`: frame limit
  reached, viewer closed), so a user's `tombi-port.log` ends with `N emulated accesses below 0x200000` and the
  sites; the full 5760-frame route (fog banner included) gives 0 on Linux with `--no-kuseg`, and under Wine 140 at
  three sites that are page-0 NULL reads (`playerCheckPerchLanding+0xac` address 3, `playerStepHurtKnockback`),
  not KUSEG. Blocks the warning lists as `committed` are Windows' own memory: an access there does not fault and
  is not counted, so a graphic corruption that appears on Windows only is checked with a run under `--no-kuseg`
  (every low access faults and is counted, with its site) rather than from the tally alone. The 28 frames dumped
  every 200 vblanks of the route are identical between the Linux build and the exe under Wine at 5760 frames
  (checked again after the viewer rewrite). The emulation itself (`port_low_emulate`, sys_common.c, shared by both runtimes)
  covers every ModRM-addressed instruction (any base/index/SIB/displacement, 8/16/32-bit, `lock`/segment/operand-size
  prefixes, `lea` excluded) and restarts a string instruction (`movs`/`stos`/`cmps`/`scas`/`lods`, with `rep`) with
  ESI/EDI moved to KSEG0. GP0 opcodes E7-FF and 03-1E are one-word nops to the GPU and are now skipped without
  touching state; an unknown command logs its frame and drops the rest of the packet.
- **The KUSEG range is guarded by default on Windows (no mirror).** A user's Windows 10 log after the mask rewrite
  showed 0 KUSEG accesses in the tally yet a picture that corrupted slowly: a sprite patch or a pig with a wrong
  CLUT, a room with every texture page wrong, event banner letters at random positions, then whole frames of garbage
  polygons; the same build is pixel-identical to Linux under Wine. The tally cannot see it: the warning listed
  `10000-60000, b0000, c0000` as `committed`, Windows' own memory (process parameters, the default heap), and a
  game access through a 0x000xxxxx pointer there does not fault, it reads and writes the heap silently (0xB0000-
  0xCFFFF is where the primitive buffers live). So `port_setup_memory` now maps nothing at 0x10000-0x1FFFFF
  unless `--kuseg-mirror` is given: every free block is reserved `PAGE_NOACCESS` (the blocks the relaunched parent
  reserved stay reserved), an access there faults into `low_access`, is served from KSEG0 by `port_low_emulate`
  and tallied with its site, and the blocks Windows had already committed are named at start (`KUSEG blocks
  committed by Windows before the game started: ...`, the only ones an unrewritten access could still touch
  silently). `--kuseg-mirror` is the old behaviour (map the RAM object where the range is free, `--kuseg-strict`
  needs it whole); `--no-kuseg` only adds logging; `--fake-kuseg` is unchanged. The MIPS interpreter
  (`runtime/mips_interp.c`), which runs the asm-only functions and the area overlays' code on plain host
  addresses, now translates every load/store in 0x10000-0x1FFFFF to KSEG0 itself (`port_interp_kuseg`, printed by
  `port_low_report` when non-zero), so an overlay's own `& 0xFFFFFF` never reaches host memory on any host. On
  Linux with `--no-kuseg` (the range is unmapped: checked in `/proc/PID/maps`) the 5760-frame AREA00 route, the
  6500-frame elder's-house / fog-banner run and the AREA02 -> AREA01 debug-select walk all count 0 accesses and 0
  interpreted translations, so the sites the user hits are off these routes; his next `tombi-port.log` lists them
  by symbol with the first address instead of corrupting the picture.
- **Calls to retail addresses.** The RAM is `PAGE_READWRITE` and the image `--nxcompat`, so a call into it is an access
  violation with EIP = the PS1 address; `AddVectoredExceptionHandler` rewrites EIP to the native function (the same
  trampoline as the Linux SIGSEGV handler); `EXCEPTION_INT_DIVIDE_BY_ZERO` gets the R3000 result. `__chkstk_ms` (stack
  probes for frames over 4 KB) is provided in asm; `port/runtime/sys_common.c` holds the printf and the 64-bit division
  helpers shared by both runtimes. The coroutines of `threads.c` are plain stack-switching asm and work unchanged. A fault prints the registers, the image base, the
  thread, the nearest native function of EIP and of every stack word inside the image (`port_sym_near`: funcmap,
  ovlmap, areamap, libmap, so shims too), the last call thunk `port_resolve_call` answered and, for an EIP equal to
  the fault address, that a bogus pointer was jumped to; the Linux handler prints the same (`port_dump_stack`,
  sys_common.c). `gen_port.py link` lists the retail-named data a game object still defines beside its syms.ld
  address (what `retail_definition` did not rewrite: only the `asm("D_80010000")` build-date strings today), since
  that is the pattern a COFF object binds to its own copy.
- **The image must not be relocated.** Every `call FUN_800xxxxx` to a function the port has no native symbol
  for is a rel32 to the syms.ld absolute address, computed at link time against the image base 0x10000000 (data
  references to those addresses are DIR32 immediates, for which ld emits no base relocation, so they survive). On
  Windows 10 the loader applied ASLR to the exe (binutils 2.36+ links `--dynamicbase` by default) and put it at
  0x0F2E0000: the game ran, since its RAM accesses were intact, until the first such direct call, `probeCollisionAtDepthA`
  → `call 800406e8`, which landed at 0x800406e8 + (0x0F2E0000 − 0x10000000) = `eip=7f3206e8`, outside the range
  the handler redirects ("a jump to a bogus address", the same registers every time: the same frame of the jump).
  Wine never relocates, so it never showed. The exe is now linked `--disable-dynamicbase`; as a fallback the handler
  computes `image_delta = __ImageBase − PORT_LINK_BASE` at start (a warning is printed when it is not zero, `-v`
  prints "image at its link base") and treats a fault at `eip = retail + delta` as the retail address (logged for the
  first 8, all with `-v -v`). Checked under Wine with a variant of the exe linked at 0x7F100000 (its end overlaps KUSER_SHARED_DATA at
  0x7FFE0000, so the loader has to relocate it, to 0x00120000; `sys_win32_i386.c` compiled with
  `-DPORT_LINK_BASE=0x7f100000ul`): without the fallback it dies in the jump exactly like the report (`eip=800406e8
  fault address=010606e8`, frame 2111), with it the game plays 3000 frames through the jump and logs
  `jump to 010606e8 = retail 800406e8 + image delta`. A fault report also lists the 8 call thunks resolved before the last one (`port_note_resolve`, sys_common.c,
  with the frame of each), and `-v -v -v` logs every thunk resolution; `-v -v` logs every redirect of a jump to a
  retail address.
- **The viewer.** `tombi_view.c` builds for both: on Windows it reads the frames from `GetStdHandle(STD_INPUT_HANDLE)`
  and gets the audio/pad pipe handles as `--audio-handle N --pad-handle N` (fds 3 and 4 cannot be inherited by number);
  `port_spawn` in the Win32 runtime makes the three pipes with `CreatePipe` and runs it with `CreateProcess`. New viewer
  options, passed through `tombi --viewer-arg X` (repeatable): `--scale 1..6`, `--fullscreen` (F11 toggles it), `--keys
  up=Up,cross=X,...` (SDL key names per PS1 button). The pad pipe is read with `PeekNamedPipe` (non-blocking).
- **Files.** `port_open/create/pread/pwrite/filesize` on `CreateFile/ReadFile/WriteFile` (OVERLAPPED offsets); the FIFO
  options (`--pipe-frames`, `--pipe-audio`) write plain files on Windows (use `--window`). `timeBeginPeriod(1)` + `Sleep`
  + a spin for the last millisecond pace the vblanks; `QueryPerformanceCounter` is the clock.
- **Status (checked under wine32 9.0).** The exe boots, maps the memory, loads MAIN0.EXE and the disc, performs the same
  CD reads as the Linux build over the first 1500 frames and reaches `titleSequenceTask`. Wine keeps its own data in
  0x110000-0x1FFFFF, so the KUSEG mirror is partial there (the warning lists the missing 64 KB blocks); the load-list
  walk reads a KUSEG pointer through KSEG0 (`fixes.txt`, queueLoadList), so this is harmless as far as tested;
  `--kuseg-strict` stops at the warning instead. The Linux build is unchanged (`cmake -S port -B build/port` as before).
- **Disc diagnostics.** `port_cd_open` tells raw (2352) from cooked (2048) images by the sync pattern `00 FF*10 00` or
  the ISO9660 PVD (the size alone misleads with a multi-track dump in one file), logs size and sector count, reads
  sector 16 and checks `CD001`. A failed read prints the file, offset, size, sector count, the OS error and "beyond
  the end of the image"; a Setloc outside the image names the `FILE_LINKS` id it came from (a garbage load record)
  or the parameter's address. `--trace-cd` logs every Setloc and sector read. A `.cue` is resolved relative to its
  own directory with either separator.
- **CI.** `.github/workflows/port-exe.yml`: job `game` (ubuntu, mingw) fetches the player's disc image from the
  `GAME_FILES_URL` secret like report.yml, runs `tools/build_full.py`, cross-compiles `tombi.exe`/`tombi-view.exe` and
  uploads them with `SDL2.dll`; job `launcher` (windows-latest) packs them with PyInstaller into `tombi-port.exe`
  (`--onefile --windowed`), uploads the artifacts `tombi-port-windows` and the artifact `bin-windows-port` that `release.yml` packs into the release zip;
  No game data is in any artifact (SDL2 licence: THIRD_PARTY_NOTICES.md).

### The launcher (tools/port_launcher.py, tombi-port.exe)

Qt (PySide6, Fusion style plus its own light / dark style sheet following the system colour scheme; `TOMBI_THEME=light|dark`
forces one) window with the tools/i18n.py catalogs of tombi-gfx/tombi-text; `tools/test_port_launcher.py` checks the
command lines it builds (headless, `QT_QPA_PLATFORM=offscreen`). *Play* tab: disc image (.bin/.cue/.iso/.chd; `EXE/MAIN0.EXE` is
read from its ISO9660 directory into the launcher's folder and checked against the SCES-01331 sha1
`bec8dc5f...`), save folder (`--save-dir`), window scale 1x/2x/3x, fullscreen, 50/60 Hz, "start a new game
automatically", a *Text patch* (see "Text patches in `data/`"), a Play button (runs `tombi.exe --exe MAIN0.EXE --disc ... --window --viewer-arg --scale N ...` with the
game's stderr in `tombi-port.log` next to the exe, shown in the window: the last 8 lines, with any earlier `[port]
warning` / `FATAL` lines kept above them), a *Copy log* button (the whole log file to the clipboard, for a bug
report) and the exact command line. *Mods* and
*Controls* tabs: see "Mods" and below. Settings are saved in `tombi-port.json` next to the exe. From a checkout it runs
`build/port-win/tombi.exe` (Windows) or `build/port/tombi` (Linux); the PyInstaller exe carries `tombi.exe`,
`tombi-view.exe` and `SDL2.dll` and unpacks them to its temporary folder on each run (PyInstaller onefile).

**Game library** (docs/PORT_VERSIONS_PLAN.md stage U2, `tools/game_library.py`): the *Play* page starts with a card
per disc the player added (*Añadir juego… / Add game…*, the last card; right click on a card: *Remove from the
library…*, which offers to delete its extracted folder too). A disc is identified by its boot executable: the
`BOOT` line of `SYSTEM.CNF` and that file's sha1 (the PAL discs boot SCES_013.31 / SCES_013.30, a loader of
`EXE/MAIN0.EXE`: their sha1 is MAIN0's `bec8dc5f…`; USA `SCUS_942.36` `81cbc79f…`; JP `SLPS_011.44` `07d57769…`
shows as recognised, "not supported yet", Play off; PAL Rev 0 likewise; another disc, e.g. Tomba! 2, is refused by
name). Each game is extracted once into its own folder next to the launcher: the first PAL disc keeps `data/` (an
older launcher's `data/` and disc path become the first entry, nothing is extracted again), the others
`data-<serial>/` (`data-scus94236/`, `data-sces01330/`). Settings: `games` (`serial`, `sha1`, `image`, `data`) and
`game` (the selected serial) in `tombi-port.json`; the other settings are shared. The card art is rebuilt from the
player's own disc the first time (`library/<serial>/logo.png`, `title.png`, `scene.png`, never in the repo): the logo
page and CLUT of the title list (PAL `SYSTEM/A00202.000` + `A00203.000`, USA/JP `A00012.000` + `A00013.000`) drawn
with the title overlay's own sprite list (`TITLE_LOGO_SPRITE_RECS` of O0PTSUB0 / OPTSUB00: 16-byte records with the
CLUT at 128,510, the list `titleLogoDraw` passes to `titleDrawSpriteRecs`), on the title landscape (A00200.GAM /
A00010.GAM); a disc without them shows its name. Looks: `library_view` = `grid` (cards with the title
screen, in as many columns as fit), `list` (default: rows with the logo) or `banner` (the selected game wide over the
landscape, small logo cards under it); `TOMBI_LIBRARY_VIEW` forces one. The disc's languages are drawn as small flags
beside the serial (`game_library.DISC_FLAGS`, `flag_pixmap`; Android `Library.flagsOf`). *Add game…* also takes a `.zip`
or `.7z` (`tools/disc_archive.py`: zipfile, and a small 7z reader on the standard library's `lzma`/`zlib`/`bz2`): the
image inside is unpacked once into `.unpack/` next to the launcher, identified, extracted and deleted; the same
messages as Android for loose files, `.rar` and the rest. `tools/extract_data.py` and `tools/game_library.py` take an
archive on the command line too.

Per version (`game_library.VERSIONS` `features`): PAL has everything; USA runs `tombi-pc-usa(.exe)` (checkout:
`build/port2-scus94236[-win]/tombi2`), JP `tombi-pc-jp(.exe)` (`build/port2-slps01144[-win]/tombi2`, the same
option set as USA, card folder `saves_jp`), and USA has no game language (English only), no text patch / improved translation
(the hook is `VERSIONS[...]["text_patches"]`, empty for USA/JP: a future retranslation goes there), no 50/60 Hz switch
(60 Hz, no `--hz`), no *Cut content* page, no title DEBUG entry (its carousel hook is PAL-only), no button-icon styles
(`--prompts` redraws the PAL fonts) and no texture dump (PAL layout); skip intro, autostart, keys, controller,
renderer, window, aspect, fps, texture packs and the mods of `port_mods.PORTABLE_MODS` stay: area select, start AP /
lives, infinite lives / vitality, unlock all events, debug menu (their `--poke`s name the field, `GAME+C`,
`IS_DEBUG_MODE_ENABLED`..., and the port resolves it to its release; U3). The other versions always run from their data
folder (no `--disc`). Each release has its own card (U3, as on Android): PAL `tombi_mc0.mcd` in the save folder (or the
port's default, next to `data/`), USA `saves_usa/tombi_mc0.mcd` under the save folder (or next to the launcher),
passed as `--save-dir` (`game_library.VERSIONS` `save_sub`; the launcher's save import / export / editor use the same
card). The USA save layout is docs/SAVE_FORMAT.md "USA saves".

*Graphics* tab: renderer, window scale, fullscreen, aspect, internal resolution, and *Mostrar FPS / Show FPS*
(default off: `--show-fps`, the on-screen counter; `--log-fps 2` is always passed so the rate goes to the log).

*Controls* tab (scrolled page, three cards, sized by the DPI scale so nothing is clipped at 100/125/150 %):
- *Button icons*: a combobox "Iconos de botones en los textos" — Auto (the controller or the keyboard, whichever was
  used last; no flag) / PlayStation / Xbox / Nintendo / Generic / Custom / Keyboard (`--prompts STYLE`; Custom also `--prompt-colors`, edited with *Personalizar
  botones…*, enabled only for Custom). The AYN Thor styles (`thor`, `thor-black`, `thor-white`) are Android only and
  not offered on PC; a saved PC setting holding one reads as Auto. The custom editor's presets still include the Thor
  palettes (just colours).
- *Keyboard*: a table of the 14 PS1 buttons with their keys (defaults = `runtime/sdl.c` `keymap`: arrows, X ✕, D ○,
  Z □, S △, Q L1, W R1, L2 / R2 none, Return Start, Backspace / Right Shift Select; under them the port's actions,
  A zoom out on / off, E fast forward: "Port actions" below). Click a key, press the new one
  (Esc cancels); a key bound to two buttons is flagged in red; *Restore defaults*. Only the keys that differ from the
  defaults are passed, as `--keys btn=Key,...` (so an untouched Select keeps Right Shift too).
- *Controller*: the PS1 pad photo with a leader line from each button to the controller button that drives it
  (clicking a button on the photo selects its row), a table of comboboxes (SDL GameController names: `a b x y`,
  `leftshoulder rightshoulder lefttrigger righttrigger`, `start back guide`, `dpup...`, `leftstick`, stick
  directions `leftx-`..., or none), a clash warning and *Restore defaults* (= `cbind_defaults()`). Only the
  differences are passed, as `--pad-map btn=src,...` (`btn=` unbinds). Below: the DualShock switch and the vibration
  intensity combobox (`--dualshock`, `--rumble N`).

The PC launcher does not pass `--launcher-exit` (see below): the Quit Game / back-to-launcher entries are for
handhelds; on PC the original pause menu is shown and the player just closes the game window (the launcher still
re-enables Play and raises its window when the game exits).

**Save import / export ("cross save").** *Importar partida… / Exportar partida…* in both launchers (PC: buttons under
the save folder; Android: right column of *Opciones*). They work on the card the game uses, `tombi_mc0.mcd` (PC: the
save folder, else next to the disc image / `data/`, USA: its `saves_usa/` subfolder; Android: `files/saves/`, USA
`files/saves_usa/`), a raw 128 KB image identical on both
platforms and readable by DuckStation/ePSXe (raw `.mcd`/`.mcr`). Import accepts whole cards (raw
`.mcd/.mcr/.mc/.srm/.ddf/.ps/.bin` starting with `MC`, DexDrive `.gme`, `.vgs/.mem`), which replace the card, and
single saves (`.mcs/.ps1/.mcb`, PS3 `.psv`), inserted into free blocks with new directory frames (link chain, XOR
checksum); a non-Tombi product code only warns. A single save whose name (`BESCES-01331TOMBA-00`...) is already on the
card asks *"Ya hay una partida «Ranura 00 · Ciudad Baco · 1:23 h» en la tarjeta. ¿Reemplazarla? … O guárdala en otra
ranura: Ranura 01."* (slot, the place Continue loads and the play time when the save's GAME block checks out; PS1
saves store no date; in Spanish the place is the improved translation's Map screen name of the save's area and
section, the same as the second screen's, otherwise an English area name): *Reemplazar* frees the old save's blocks
and writes the new one there first (any block count; nothing is written if it does not fit), *Guardar en otra
ranura* (only when the card has room and a free slot number: the save goes in as the first free
`BESCES-01331TOMBA-NN`, with the slot digits of its title rewritten too, so the game's load screen lists it in that
slot) or *Cancelar*. Every write first copies the card to `backup/tombi_mc0-YYYYMMDD-HHMMSS.mcd` next to it (the last
5 kept).
Export writes the whole card (default `tombi.mcd`); the PC launcher can also export one save as `.mcs`. Logic:
`tools/save_import.py` (PC, also a CLI: `import FILE CARD [--overwrite | --new-slot]`; tests `tools/test_save_import.py`) and
`SaveImport.java` (Android); the launchers only, never while the game runs. The Android launcher's dialogs (this one,
the results, the translation import) and the game's "back to the launcher?" question are `SelvaDialog.java`, drawn
in the launcher's style (`Skin.java`: a cream window, wooden buttons; D-pad + A, B = cancel, touch) instead of AlertDialogs.

**Edit save (PC launcher only).** *Editar partida… / Edit save…*, next to Import / Export, opens the save editor
([SAVE_EDITOR.md](SAVE_EDITOR.md), `tools/tombi_save_editor.py`) as a window of the launcher's own process on that same
`tombi_mc0.mcd` (`App.edit_save` -> `tombi_save_editor.host_in_qt`: the launcher's own QApplication, the editor a top-level
window transient for the launcher's, with its style sheet on itself only so each window keeps its look). In the launcher's interface language (the
editor has the same nine). Refused while the game runs; while the editor is open *Play* is refused (the game would
write the card the editor holds) and a save attempt while the game runs is refused in the editor too. *Save* writes the
card back in place after copying the old one to `tombi_mc0.mcd.YYYYmmdd-HHMMSS.bak`; the launcher's settings are not
touched. Closing the launcher closes the editor first (asking about unsaved edits). `tombi-port.exe` bundles
PySide6-Essentials (the launcher itself is Qt), the editor and its fonts (`port2-exe.yml`, the Windows and the Linux build).

## Mods (tools/port_mods.py)

Fuzzyness's mods (USA), the randomizer, the check tracker and the Archipelago client: `FUZZY_MODS.md`.

Every mod is a set of options of the port binary, assembled by the launcher (the *Mods* tab shows each one with its
description; the list, labels and the arguments live in `tools/port_mods.py`). Frames: the title screen is up before
vblank 1000 (`--pad-script 1000:start`), `initGameConfig` has run by 1100, the debug select is poked at 1250 and
confirmed with Circle at 1300 (the values of the room sweep). Addresses: `GAME` 0x8009C960 (include/tomba/game.h).

| Mod | Port options | Notes |
|---|---|---|
| Skip intro logos/movies (default off) | `--skip-movies` | the movies play by default (`port2/`); `--play-movies` is accepted and does nothing |
| 60 Hz | `--hz 60` | NTSC pacing (`--hz 50` otherwise); the picture stays PAL 320x256 (`--picture ntsc`: the experimental USA 320x224 layout) |
| Area select | `--poke 900:1F8001B4:1 --poke 1250:8009C960:A:2 --poke 1250:8009C962:S:2 --pad-script 1000:start,1300:circle:3` | area/section pickers from `ROOM_COUNTS` (names from README); rooms of `DOOR_ROOMS` are not offered |
| Start with N AP | `--poke 1100:8009C96C:N:4` | `GAME.playerAP` (drawHudAP) |
| Start with N lives | `--poke 1100:8009C980:N:1` | `GAME.playerLives` (drawHudLives) |
| Infinite lives | `--poke-every 50:8009C980:63:1` | new option: `--poke-every INTERVAL:ADDR:VALUE[:SIZE]` writes every INTERVAL vblanks |
| Infinite vitality | `--poke-every 1:8009C970:4:1` | `GAME.playerHealth`, 4 = full (initGameConfig) |
| Saving does not refill vitality (default off) | `--no-save-heal` | a loaded save keeps its saved vitality; see below |
| Proportional place names on the save list (default on) | `--memcard-mono` turns it off; `--memcard-prop GAP[,SPACE]` tunes it | see below; GAP 1, SPACE 4 by default |
| Unlock all events | `--poke 1100:8009CDA4:FF:1x130` | new `SIZExCOUNT` suffix of `--poke`: COUNT consecutive values; event flag bytes 0x8009CDA4 + id (notes/names.md "Event links"), 0xFF = completed |
| Custom keys | `--keys up=Up,cross=X,...` | *Controls* tab, Keyboard card: only the keys changed from the defaults |
| Button prompts (PlayStation / Xbox / Keyboard) | `--patch-tex prompts-SET.tbtx` | see below |

**Saving does not refill vitality (`--no-save-heal`).** Where the retail game refills Tombi's vitality around a save,
checked headless on the PAL build (vitality poked to 1 of 4 in GAME+0x10 and the player object's +0x98/+0x9A, saved at
the AREA06 s1 save sign with `--cut-content`, then loaded from the title's Continue): neither the save sign
(`updateL4Type1AObject`), the "Save DATA?" message box (`func_8002CF40`, `openMenuScreen(4)`), the menu task
(`inventoryScreenHandler`) nor the save writer (`memCardFillSaveData`, which copies GAME with the current vitality into the
file) touches it: after saving and back in the room the vitality is still 1, and the card holds 1. The refill is on
**load**: `memCardFileListStep` (D0SPSUB2) sub 10 copies the file's 0x988-byte game block into GAME and then sets
`GAME.playerHealth = GAME.playerMaxHealth` (PAL 0x800E8E30 `sb a0,-0x5AC(s4)`, s4 = GAME+0x5BC; USA DSPSUB2
0x800E8A50 in `func_800E7ECC`, the same statement). So every save, once loaded (Continue from the title or a load from
the save screen), starts at full vitality. The JP DSPSUB2 load copies the block and nothing else (no button-config or
health store after the copy at 0x800EB4D0..0x800EB584), so the Japanese game already keeps the saved vitality. Other
refills, unchanged by the mod: losing a life (`gameplayMainHandler` step 2), the golden bowl, healing spots, script op
0xA9 (`scriptOpHealPlayer`), the max-vitality raises. The mod is a port/fixes.txt guard on that store (the PAL file and,
in a `@version usa` section, the USA twin): with `--no-save-heal` the saved value stays unless it is 0 or above the
maximum (an edited card). Launchers: PC Mods page ("Saving does not refill vitality" / "Guardar no recupera la vida",
in `PORTABLE_MODS`), Android Extras page (`nosaveheal`, passed for every version by `cheatArgs`). Checked (PAL i386,
headless): without the flag the loaded save has vitality 4, with it 1 (GAME and PLAYER+0x98), and a standard run
without the flag gives frames byte-identical to the build without the change. USA and JP builds not run.

**Proportional place names on the save list (default on; `--memcard-mono` = retail, `--memcard-prop GAP[,SPACE]`).** The retail
`memCardDrawString` advances every glyph of `MEMCARD_FONT` by its 8-px cell, and the save-list place name
(`memCardDrawFileLocation`, mode 0, from x 64; the row frame's inner edge is x 293, so 229 px of ink) is monospaced.
In the 8x8 cells a wide letter fills columns 1-7 (ink + shadow), a narrow one sits in the middle ('i' 3-4, 'l' 2-4),
the space is empty. With the option, each glyph of a place name is drawn from its first opaque column and advances
by its opaque width + GAP; an empty glyph (space) advances SPACE. The spans are read from the font as it is in VRAM
(`runtime/mcprop.c`, `port_gpu_vram`, cached per glyph), so the port holds no glyph data. Hooks: port/fixes.txt on
`memCardDrawFileLocation` (turns it on around its call) and `memCardDrawString` (advance, x offset; a flag glyph keeps
its place relative to the glyph before it). Only the place names change: the messages, the footer and the empty-slot
label (`memCardDrawFileIcon`, the other mode-0 caller) keep the 8-px cells. GAP 1 leaves the wide letters at 8 px
(as retail) and only narrows the narrow ones (i, l, r, 1, punctuation) and the space; GAP 0 makes the shadow touch the next letter.
Measured (PAL, Spanish improved translation): "Cabaña del sabio centenario" 216 px mono, 189 gap 1, 212 gap 2;
the previous long names "Cámara del Anciano de 1.000.000 años" / "Cámara del Anciano de los 10.000 años" /
"Muros exteriores de la Isla de Cerdos" 288 / 296 / 296 mono, 247 / 251 / 251 gap 1 (do not fit), 217 / 221 / 221
gap 0 (fit). On by default since the Spanish place names are written for it ("Cabaña del Anciano centenario" is 232 px
monospaced, 206 proportional); `--memcard-mono` gives frames byte-identical to the retail spacing. No launcher switch; PAL only
(the USA / JP twins of the function are not hooked).

**Button prompts.** `tools/prompt_glyphs.py` draws our own glyph sets with Pillow (no third-party icon pack):
`port/assets/prompts/{playstation,xbox,keyboard}/<button>.png`, 16x16, 4 palette indices (0 transparent, 1 outline,
2 fill, 3 mid tone); the keyboard set is rendered from the key mapping (`pack SET OUT --keys up=Up,...`, the launcher
passes the *Controls* tab's keys). `pack` writes a TBTX file (`"TBTX"`, u32 count, then u16 x, y, w, h in VRAM
words/rows + w*h words) from the rects of `port/assets/prompts/manifest.json`, and the port's new option
`--patch-tex FILE` (`port/shims/gpu.c`) re-applies every rect after each `LoadImage` that overlaps it, so the game's
own upload of the font/HUD page is overwritten 1:1 in VRAM. The launcher packs `prompts-<set>.tbtx` next to itself
when a set other than PlayStation is chosen. **Open: the rects.** The manifest's rects are all `null` (the mechanism
is checked with a synthetic manifest: 14 patches applied, no fault); locating the game's glyph sprites — the tutorial
hints `updateA00TutorialHint` / `a00TutorialHintJumpMessage` (x000, "press X to jump" by button configuration), the
button-config screen of the SYSTEM overlays, the HUD/font pages of `tools/ui_cluts.py` and the `UiSpriteDef` table —
and filling in `rect` (x, y, w words, h rows) and `idx` (which CLUT entries are dark/light) per button is what is
left; `tools/gfx_editor.py` can show the pages. Until then the option changes nothing (pack returns 0 glyphs).
*Finding (why a fixed rect cannot work for the dialog icons):* message-box text, the tutorial hints included
(`updateA00TutorialHint` opens `showMessageBox(9, ...)`), draws every glyph through `drawMessageGlyph` ->
`loadMessageGlyph` (`FUN_8002df70`), which copies the glyph bitmap from the WFM3 font bank (`WFM3_DATA[bank]`, entry
`id`) into a free slot of a 60-entry LRU `GLYPH_CACHE` (slots of 4 words x 16 rows, laid out by `initSpriteSlots`) with
a `DR_LOAD` GP0 copy, not `LoadImage`. A button icon therefore lands in whichever slot is free and moves between
messages, and `--patch-tex` (hooked on `LoadImage`) never sees it. The workable route is to replace the glyph at its
source: either patch the WFM3 entries of the button glyphs in RAM after the font bank loads, or match the `DR_LOAD`
payload in `gpu.c` against the original glyph bitmaps and substitute ours. Both need the WFM3 ids of the button
glyphs (the message strings embed them as glyph codes), which are not identified yet.

**Controller-specific button prompts (port2, native; supersedes the TBTX route above for the message boxes).**
`port2/shims/prompts.c`: the four face-button glyphs ✕ ○ □ △ are the same 12 x 16 4 bpp bitmaps in all 369 WFM3 banks
(every language), so `loadMessageGlyph` (PORT2 block) hands each glyph and its glyph cache slot to `port_prompt_glyph`,
which recognises them by the FNV-1a of their pixels and returns one drawn by code. No game pixels are shipped. Every
style is drawn (PlayStation too): the disc sits on rows 3..14 of the glyph, 1 px lower than the game's own (rows
2..13, centred on the capitals), so it sits on the text line (2 px looked too low on device). What is drawn is the *physical* button that
gives that PS1 button with the current mapping: `runtime/sdl.c` derives it from the controller bindings (`--pad-map`
included), Android passes `--prompt-map cross=a,...` from PadMap. Styles (`--prompts
auto|playstation|xbox|nintendo|thor|generic`): PlayStation shapes; Xbox A/B/X/Y in the Xbox colours (green, red,
blue, yellow) on the dark disc; Nintendo = the letters by position (south B, east A, west Y, north X) in cream on
the dark disc, like a Switch Pro pad; Thor ("AYN Thor (arcoíris)" in the launchers, `--prompts thor`) = the same letters, white, on the
SNES-coloured discs of those handhelds (X deep blue, Y dark green, A red, B yellow); generic = a diamond with the
button's position lit. Auto: SDL's controller type on the PC (PS3/4/5 -> PlayStation, Xbox/Luna/Stadia/Shield ->
Xbox, Switch Pro/Joy-Con -> Nintendo, other -> generic, no controller -> PlayStation); on Android the controller name
(Xbox, DualShock/DualSense, "odin"/"ayn"/"thor"/"retroid" -> Thor with black buttons, Nintendo/Pro Controller/Joy-Con -> Nintendo).
*Colours:* PlayStation, Nintendo and generic use the font CLUT's own indices (0 transparent, 1..5 ink, 6 dark disc,
7 blue, 8 green, 9 pink, 10 red, 11..13 khaki rim, 14/15 cream). Xbox and Thor need colours it lacks, so they use a
port-only 16-colour CLUT (`port_prompt_clut`: the font CLUT's transparent, grey, disc, rim and cream entries kept, the
rest replaced by the Xbox / SNES colours and white). It is not in game VRAM: `loadMessageGlyph` marks the cache slot,
`drawMessageBox` / `drawMessageGlyphs` (PORT2 blocks) give that slot's sprites the CLUT id `PORT_CLUT_ID` = 0xFFFF
(bit 15 set, never a `GetClut` value), and the port GPU maps it to `GpuTex.cy = PORT_CLUT_Y` (512, past VRAM): the
software texel fetch (`gpu.c`) and the GL fragment shader (`gpu_gl.c`, the table compiled in as `pclut()` constants)
read the 16 colours from the table; texture packs and `--dump-draws` skip those sprites. The letters follow SDL's
names (with SDL's default label mapping a Switch pad's SDL "A" is its labelled A). Only the face buttons are glyphs;
L1/R1/START/SELECT and the d-pad arrows in the texts are words / arrows and stay. Debug: `--test-message FRAME:K:L`
opens `showMessageBox(K, L)` (AREA00: 4:4 / 4:5 / 4:6 / 4:9 are the "□/✕/○/△ to run" hints).

*Keyboard (`--prompts keyboard`, launchers: "Teclado (las teclas asignadas)" / "Keyboard (the keys in use)"; also
the Steam patcher).* Each icon is a key cap: an off-white key with a dark outline and a grey lower edge (port CLUT row
13: 1 outline, 2 top, 3 lower edge, 4 label) and on it the key that gives that PS1 button, so the hints and menus read
"Press the [Z] button..." with the default keys (X Cross, D Circle, Z Square, S Triangle) or whatever `--keys` binds.
`port_prompt_key[4]` (cross, circle, square, triangle; a wasm bridge variable like `port_prompt_src`) holds each key as
`runtime/sdl.c` (`keys_to_prompts`) reads it from its key map: the character the layout prints on it
(`SDL_GetKeyFromScancode`, so an AZERTY or Spanish layout gets its own letters; 5 x 7 letters, digits, punctuation, Ñ
Ç º), else `0x100 + scancode`: arrows, Return / keypad Enter, Backspace, Tab, Shift and Space as 7 x 7 symbols, F1..F9
as "F1".."F9", F10..F12 as "10".."12", other keys a two-letter name in the 3 x 5 font (CT Ctrl, AL Alt, ES Esc...).
Before SDL is up (headless runs) the keys are named from their scancodes (US names). The key ignores `--prompt-map`:
it shows the key, not a controller button. The message glyph is a 12 x 12 key on rows 3..14 (as the discs); a menu
icon is a square key in the original icon's bounding box. *Auto on the PC* (not Android, whose launcher picks the
style): no controller, or a game key pressed after the controller (`kb_last`), gives the keyboard style; a controller
button pressed after the keyboard gives the controller's style back (`prompts_update`, menu icons redrawn at their
next draw, a message box already open keeps its glyphs). Checked headless (soft renderer): title, options, config,
title load, the AREA00 run hints (English, improved Spanish), PAL i386 and wasm2c, USA i386 and wasm2c, `--window`
with the dummy video driver (auto with no controller -> keyboard). Not checked: switching with a real controller, the
GL renderer (the CLUT table is the same code path).

*Keyboard keys, second round (the user, 2026-12-13).* The key caps are drawn like the lettered styles' discs (dark
cap, khaki rim, cream label; port CLUT row 2): `keycap()` in `shims/prompts.c`. Sizes: message keys 13 x 13
(`kb_keyh`, `TOMBI_KB_KEYH=11..15` for comparisons), drawn as message pieces (glyph ids `0xF80 + key * 8 + piece`,
taken by `loadMessageGlyph`'s PORT2 hook from `port_kb_piece`) with their bottom on row 15, PAL 1 px higher
(`kb_raise`, `TOMBI_KB_RAISE`); menu icons in 12 px slots drawn 13 x 13 by `gpu.c` (`port_prompt_big_icon`, the
footers' keys grow to the left); the title's PRESS key a wide key 15 tall, the USA title's X 13 x 13. Labels: the
5 x 7 set for keys up to 13 px (D, M, N, V, W, 7, the slashes and * redrawn by hand), a hand-drawn 7 x 9 / 9 x 9 set
(`key7`, `key_sym9`) for the 15 px keys of the config pad; the X is always two straight crossing lines. Named keys
(Enter, Space, Shift, Tab, Esc, Ins, Home, PgUp, Del, End, PgDn, Ctrl, Alt, AltGr, Win, Menu, F1..F12) are wide keys
with the whole name (Spanish: INTRO, ESPACIO, MAYUS, INICIO, RE PAG, SUPR, FIN, AV PAG, MENU; no accents), written
by `runtime/kb_text.c` into the dialogue as pieces (box width counted with their advances). Arrows that mean a
direction become arrow keys; an arrow right before a face glyph ("Yes→✕") stays the game's arrow. Texts: "button"
becomes "key" (English, Spanish "tecla"; USA memory card / options / config footers too), the memory card's "block"
becomes "save" (all versions, English). Caps Lock cannot be bound, Start is always Return (port and PC launcher).
The other PAL languages (the user, 2026-12-13): key names per language in `wide_name` (French ESPACE, MAJ,
INSER, ORIGINE, SUPPR, FIN, ENTRÉE; German LEERTASTE, UMSCHALT, EINFG, POS1, BILD AUF/AB, ENTF, ENDE, STRG; Italian
SPAZIO, MAIUSC, CANC, FINE, INVIO; Dutch SPATIE; Portuguese ESPAÇO; Swedish MELLANSLAG; Danish MELLEMRUM; the rest
as in English). French, German, Italian, Dutch and Danish already say "key" (touche, Taste, tasto, toets, tast): only
the direction-pad phrases change ("@ sur le pavé directionnel" -> "@", "Richtungstaste" -> "Pfeiltaste", "tasto
direzionale" -> "freccia", "richtingtoets" -> "pijltjestoets", "retningstast" -> "piltast"), plus the English
leftovers (Italian title "BUTTON" -> "TASTO", Danish options "Button:" -> "Tast:") and the Dutch / Swedish / Danish
memory card "Knop / Knapp / Knap". Portuguese "botão" -> "tecla" with the feminine article ("o botão" -> "a tecla",
"o Botão de direcção" -> "as setas"; title "[INÍCIO] ou o BOTÃO" -> Enter key "ou a TECLA"; the title font's Ã is code
99, Í 109, the options' ã + 136 = 0xA3), Swedish "knapp(en)" -> "tangent(en)", "riktningsknapp" -> "piltangent". A
title word can start right after the X icon (Swedish "×KNAPPEN"). The disc's own Spanish title ("PULSA [START]
o  BOTÓN", Ó = code 115) now reads "o LA TECLA" too (it stayed "BOTÓN" in 0.9.9; the improved translation was fine). The dialogue rules were checked on every dialogue
with a glyph of each language (a harness over the disc's text, not committed) and in real runs (sign, title,
options, memory card). The testing languages (Polish, Armenian, Russian: English game + text patch) too: their
dialogue letters are in `kb_charmap.inc` (hashes learned by `tools/kb_charmap_learn.py` from the text patch
pipelines into `tools/kb_charmap_testlangs.json`), their rules follow the English ones in `RULES_B` (Polish przycisk
-> klawisz, "na krzyżaku" dropped after an arrow, krzyżak -> strzałka; Armenian կոճակ -> ստեղն, խաչաձև կոճակ ->
սլաք), the options / memory card words are in `TW_B` / `MC_B` (Armenian in the patch's own codes; PAL options draw
Ս as the Latin U, the same shape; the USA options font gets a drawn Ս for it, `USA_EXTRA_SMALL` in
`tools/menu_text.py`, rebuilt `hy_test_usa.tpatch` / `.tbtr`). The Armenian dialogue keys sit 1 px higher
(`port_text_armenian`, set by `tpatch.c` from the patch title; `kb_raise`), and on the USA disc the testing languages
get the PAL port's line spacing (13 + 2 px, `port_usa_line_extra` in port/fixes.txt; USA English keeps the disc's 13). The PAL
controls screen's left action plate grows to the left in 8 px steps when its word is wider than the disc's plate (Polish
"Specjalny"; port/fixes.txt, buttonConfigDrawText, as the USA screen's port fix does).
Checked headless: PAL EN / ES and USA, i386 = wasm2c pixel for pixel (title,
sign, save prompt, config, memory card). Not checked: the GL renderer, a device.

*The 16 px comma (2026-12-17).* The disc's 16 px fonts draw the comma as a 2 x 2 dot with one pixel of tail, a row
above the full stop: in the message boxes it reads as a full stop. `port_comma16` (runtime/panel_assets.c) recognises
that bitmap anywhere in its 8 x 16 cell (the improved translation moves it sideways) and redraws it as the full stop's
dot with a tail under the baseline; the message boxes take it through the same `port_prompt_glyph` hook of
loadMessageGlyph (shims/prompts.c), the panel and the achievements screen when they load the WFM banks (there in a 5 px
cell). Checked headless: the first dialogue of a new game in PAL English, German, improved Spanish and USA (i386), the
achievements screen; wasm2c Spanish and USA.

*Thor colour variants.* The AYN Thor comes with three button variants: black buttons with white letters, white
buttons with grey letters, and SNES-coloured ("rainbow") ones. `--prompts thor-black` (also `thor_black`), `thor-white`
(`thor_white`) and `thor` (`thor-rainbow`) draw the same Thor letters and positions on a near-black disc (port CLUT row
7), an off-white disc with mid-grey letters (row 8: shadow = the disc 30 % toward black, soft edge 35 % toward the
grey) or the SNES colours; launchers: "AYN Thor (negro / blanco / arcoíris)", en "black / white / rainbow". Android's
auto style picks `thor-black` for odin / ayn / thor / retroid pads: neither the controller name nor `Build.MODEL` tells
the variant, so black is the default and the others a manual choice. Android treats all three as label-mapped pads (A
east, B south). The Android `PROMPTS` list appends `thor-black`, `thor-white`, so saved indices keep their meaning.

*Custom buttons (`--prompts custom`).* `--prompt-colors a=RRGGBB:RRGGBB,b=...,x=...,y=...,sym=xbox|nintendo|ps`
gives each face button by position (a south, b east, x west, y north, as `--prompt-map`) a disc and a letter colour
and picks the symbols (Xbox letters A B X Y, Nintendo / Thor letters B A Y X, PlayStation shapes ✕ ○ □ △, all by
position); `prompts.c` builds port CLUT rows 9..12 from them at start-up (shadow = disc 30 % toward black, soft edge =
disc 35 % toward the letter) and draws the custom glyphs like the Thor ones (same letters, placement, `letter_fx`), in
the message boxes and the menu icons. Launchers: Android *Opciones → Controles → Personalizar botones…*: a page with
*Partir de* (presets: Thor negro / blanco / arcoíris, Xbox, Nintendo, PlayStation, GameCube, SNES (América), SNES PAL /
Super Famicom, Famicom, Pastel), *Símbolos*, one row per button and disc / letter (left / right step through a
24-swatch palette; A or a tap opens an editor with R G B and H S V rows and the swatch grid, touch or pad) and a live
preview drawn with the game's algorithm (`pcGlyph`, a Java copy of it, at integer scale); any change sets *Iconos de
botones* to *Personalizado* (appended to `PROMPTS`) and the launcher passes `--prompt-colors`. Android maps the pad by
labels for `custom` when the pad itself is a Thor / Nintendo one. PC launcher: *Personalizado* in the prompt styles and
a *Personalizar botones…* dialog (presets, symbols, `QColorDialog` per disc / letter, a preview drawn with QPainter;
`tools/prompt_custom.py` holds the presets and the same glyph algorithm, checked pixel-exact against a game frame). The
PlayStation shapes (PS style where the source icon is not on the page, custom with `sym=ps`) come from one function,
`ps_shape()`, in the message boxes and every menu icon slot: same 8 x 8 ring, 6 x 6 cross / square, 8 x 7 triangle,
placed on the 12 px disc exactly as in the message glyph; a slot whose disc is under 12 px gets the same shapes in a
hollow 6 x 6 box. The OpenGL renderer builds its port-CLUT lookup (`pclut()`) as a binary search: the former chain of
208 ifs gave one flat colour for rows 9..12 on Mesa llvmpipe (custom glyphs drawn as solid blocks). The
named styles are unchanged.

*Letter rendering (Xbox, Nintendo, Thor; message glyphs and menu icons alike).* The 6 x 8 letters keep their place
and get a 1 px drop shadow down-right (a disc pixel at +1,+1 of a letter pixel: the fill 30 % toward black) and a soft
edge (disc pixels still equal to the fill and 4-adjacent to the letter: the fill 35 % toward the letter colour: white
on Thor, the letter's own colour on the dark Xbox / Nintendo disc), letters on top (`letter_fx`). The extra colours
come from **several port CLUT rows**: `PORT_CLUT_ROWS` = 13 rows of 16 in `port_prompt_clut`, CLUT id `0xFFFF - row`
(row 0 the original table: generic / PlayStation fallback shapes; 1 Xbox; 2 Nintendo and every shoulder label; 3..6
Thor one per button: disc, shadow, soft edge, white; 7 Thor with black buttons, 8 Thor with white buttons, 9..12 custom, filled at start-up). `gpu.c` maps such an id to `GpuTex.cy = PORT_CLUT_Y`,
`cx = 16 * row`; the soft texel fetch reads `port_prompt_clut[cx + i]`, the GL shader's `pclut(tp.x + idx)` has all 208
entries compiled in (the shader is built after the arguments are read, so the custom rows are in it). The message glyph cache slots and the patched menu rects remember their row.

*Menu icons (title, options, button config, adjust screen, save / load).* Outside the message boxes the game draws its
button icons as sprites from texture pages it uploads with `LoadImage`: the title's "PRESS START or ✕ BUTTON" (page
384,0, a 16 x 16 ✕ at u 0 v 128), the options / adjust screen / button config screens of O0PTSUB0 ("✕ Button:CHANGE
OPTION", "○ Button:EXIT", the pad diamond of *CONFIG MENU*: page 512,0, ○ □ △ ✕ in 16 x 16 at u 0..63 v 144 and in
12 x 16 at u 64..111), and the save / load screens, in game (`openMenuScreen(4/5)`) and from the title's Load ("✕
Button:Select / ○ Button:Cancel": page 256,0, ○ □ △ ✕ in 12 x 12 at u 56..103 v 232). `prompts.c` keeps a table of
these 13 rects (VRAM words) with the FNV-1a of their texels; `gpu.c` calls `port_prompt_vram_upload` after every
`LoadImage` / GP0 upload (the host VRAM copy is fresh there, so no GL read-back), and an icon whose texels match is
saved and overwritten in VRAM by the glyph of the physical button (`mi_draw`: the disc in the original icon's bounding
box, 1 px lower where the rect has room, the same letters / colours as the message glyphs). PlayStation style copies the
game's own icon of the source button from the same row (so with the default mapping nothing is written at all; the
title page has only ✕, so a remapped title icon is drawn as a shape). The other styles are drawn in the port CLUT:
`gpu.c` gives every 4 bpp polygon / sprite whose texel box lies inside a patched rect the port CLUT
(`port_prompt_tex_clut`), whatever function drew it. A style or mapping change (controller hot-plug) re-draws the
patched rects on their next draw; an upload over a rect forgets it until the next upload that matches. Checked
headless (soft renderer; the GL renderer on the config screen) in all five styles and with a remapped PlayStation pad: title, options, config, adjust screen,
in-game save, title load. *Not covered / unverified:* the item / event / status / map sub-screens (D0SPSUB*) show no
button icons in the screens reached (status, event, map; the item screen was not reached headless); the game over and
I0NFO screens use message boxes (covered by the glyph path) but were not reached; other languages: the hashes were
taken from the English (PAL default) pages, a page whose icon texels differ is left unpatched (no harm); the GL renderer
path is the same `gpu.c` code but was not rendered here. The second-screen panel (`runtime/panel*.c`) draws no PS
button symbols. Text that names a button in words (START, SELECT, L1...) is left as it is, except the title's
"[START]" ("(START)", Portuguese "[INÍCIO]"): with every controller style but PlayStation it is drawn as a key cap as
wide as the word with START in it, the keyboard style's wide key (`port_title_key`, 2026-12-16, the user's pick of
four); PlayStation keeps the disc's word.

**DualShock (`--dualshock`, launchers: "Mando DualShock (analógico)", default off).** The original game supports the
analog pad: `setAnalogPadMode` switches a DualShock to analog, `readPadPort` keeps the left stick for pad type 7
(0x73), `playerDecodePadInput` turns it into three walking speeds and `setVelXFromPadLR` / `playerUpdateSpeedFromPad`
scale by it (menus see the d-pad bits the driver sets at the stick's ends); and vibration: `startPadVibration` /
`updatePadVibration` / `stopPadVibration` drive `PadSetAct` (small motor on/off, big motor 0..255) when Tombi is hurt,
grabbed, bitten, etc. With the option `shims/pad.c` reports 0x73 with the host's left stick (15 % dead zone, full at
90 %) and a held d-pad as the stick's end (in analog mode the game rebuilds the d-pad bits from the axes), and sends the
actuator bytes to `SDL_GameControllerRumble` (PC) or the controller's / device's vibrator (Android). Without it the pad is
the digital one as before (Android keeps its left-stick-as-d-pad default; with the option the stick is analog instead).

**Vibration intensity (`--rumble N`, launchers: "Intensidad de vibración" next to the DualShock option).** 0..200 %
(default 100, 0 = off) scales both motors in `runtime/sdl.c` (clamped to full): on the PC the small motor's 0xFFFF and
the big motor's level for `SDL_GameControllerRumble`; on Android the levels passed to `TombiActivity.rumble` (small
motor = 160 at 100 %), whose device vibrator uses `VibrationEffect.createOneShot` with that amplitude on API 26+ (on/off
before). The Android launcher steps 0/25/50/75/100/125/150/200 % ("Apagada"/"N %") and buzzes once at the new strength;
the PC launcher has the same choices in a combobox.

**Back to the launcher (`--launcher-exit`, passed by the Android launcher only; `runtime/launcher_exit.c`).** The retail
"EXIT GAME" / "SALIR" only goes back to the title. With the flag the Start pause menu gets a 4th entry under LOAD in
every language: "Back to Launcher", "RETOUR AU LAUNCHER", "ZUM LAUNCHER", "TORNA AL LAUNCHER", "NAAR LAUNCHER",
"VOLVER AL LAUNCHER", "VOLTAR AO LAUNCHER", "TILL LAUNCHERN", "TIL LAUNCHEREN", with the game's own Yes / No box and
the question "Return to the launcher?", "Retour au launcher?", "Zurück zum Launcher?", "Tornare al launcher?", "Terug
naar launcher?", "¿Volver al launcher?", "Voltar ao launcher?", "Till launchern?", "Til launcheren?" (pause state
`1F8003CD` = 4, port only, beside the retail 2 = quit and 3 = load; `port/fixes.txt` rules on `updatePauseMenu` /
`drawPauseMenu`). The menu frame grows 16 px down and, like the Spanish question boxes, as wide as the text (border
tiles moved, interior tiles stretched); the highlight bar covers the entry. The first entry, PAUSE (it resumes the game), reads "Continue" / "CONTINUAR" / "CONTINUER" / "WEITER" /
"CONTINUA" / "VERDER" / "FORTSäTT" (as the Swedish disc writes HäMTA) / "FORTSÆT" with the flag.

A testing language (Polski, Հայերեն: English plus a text patch whose `pauseStrip` replaces the strip's letters) cannot
use those words, since the codes below 0x40 are then the patch's letters. Its patch gives the entry and the question
itself: `menus."EXE/MAIN0.EXE"."pauseQuit": {"entry": "...", "question": "..."}`, written with the letters of
`pauseStrip` (`tools/pause_text.py` stores them in the EXE header's padding at 0x300, magic `PQLX`;
`port_tpatch_install_pause` reads them). Polish: "Koniec gry" / "Koniec gry?"; Armenian: "Փակել խաղը" /
"Փակել խաղը?". A patch with a strip and no `pauseQuit` has no 4th entry (and the cursor does not reach it). The first
entry stays as the patch wrote it. On the title the carousel entry and its box are English for these languages (the
title font and the glyph library have Latin letters only). Until 2026-12-04 these languages lost the 4th entry
altogether, so on Android the game could only be left by closing the app.

The pause font is a strip of 8x16 glyphs per language (`SYSTEM/A{n+1}0003.GAM`, v 144, addressed by MAINn's UV table)
holding only the letters that language's menus use. A letter of the current strip is drawn by the game (its code); any
other gets a code `0x40 +` index of a glyph built at run time from the user's disc and drawn as flat TILE runs in the
strip's own CLUT (`AREA00/CLUT01.GAM`, row 483 at x 352): the same letter from another language's strip (the nine
strips together have A-W, Y, Z and a-x but q), or for ü the 'u' with the marks of the Swedish 'ä', for W the 'M'
upside down, for a missing small letter the capital at the x-height of 'x'. No game pixels are in the repository.

The title carousel gets the entry's words in capitals right of OPTIONS (after DEBUG with `--title-debug`; the carousel
turns a little further for long words); Cross / Start opens the same question in a Yes / No box drawn in TILEs (the
HUD page with the pause frame is not in VRAM on the title; left / right choose, Circle cancels, the attract-mode
countdown is held while it is open). Choosing Yes saves nothing: on the PC the game exits with status 0 and
`tools/port_launcher.py`, which waits for the process, re-enables Play and raises its window; on Android
`TombiActivity.quitToLauncher()` (JNI, from the game thread) finishes the activity, whose `onDestroy` sends SDL_QUIT,
which the game's event pump turns into `port_quit(0)`: the `:game` process ends (it cannot run the game twice) and
LauncherActivity, under it in the task, shows again. Android Back (key or gesture; not a controller's Back, which is
the pad's Select) opens a "¿Volver al launcher?" / "Return to the launcher?" dialog (Yes: the same finish).

Crash card: every intentional end (the menu entries, the Back dialog, the activity finishing) writes the `clean`
marker and sets `port_clean_exit` / `TombiActivity.nativeCleanExit`, so `android/loader.c` logs but does not mark a
fault or exit status during the teardown, and `CrashLog.crashedLastRun` ignores the other markers. A `running` marker
left over counts as a crash only when the game was in the foreground (`background` marker from `onStop`): a swipe-away
or low-memory kill of the backgrounded game is not reported. Going back to the title in the game does not end the
process and touches no marker.

Checked on Linux: the pokes of a new game (AP 5000, 9 lives, both `--poke-every`, the 130 event bytes) run 400 vblanks
without a fault; a 1500-frame run with the title's Start stalls at vblank ~443 in this checkout (`sleepTask` loop after
the SYSTEM overlay read at lba 176314) with and without the mods, and also with the port as committed before this work,
so it is an environment/regression question of the base port, not of the mods (left open; see the report of this work).

### Left to do

- Run `tombi.exe` on real Windows again after the KUSEG rewrite (the first run on Windows 10 crashed in the title
  video through the partial mirror, see "The KUSEG mirror is not load-bearing any more"): the log should show no
  `[port] warning` about the mirror being load-bearing and no emulated-access tally at exit, and the title video
  should not stutter.
- The *button prompts* mod: the glyph rects of the manifest (see "Button prompts" above); the art and the
  `--patch-tex` mechanism are done.
- The stall at vblank ~443 noted above.

## M3: native-pointer port (`port2/`)

**Decision.** The fixed-address i386 runtime of `port/` (RAM mapped at 0x80000000, SIGSEGV call trampoline,
KUSEG mirror, MIPS interpreter) is abandoned as the way forward. The new port compiles the game C as ordinary C with
**native pointers and ordinary, relocatable global data**: no fixed addresses, no exception-handler tricks, no
mirror, no interpreter. Only the GTE, GPU, SPU, CD and pad are emulated, linked in-process (the shims of `port/`
are to be carried over, with SDL2 directly instead of the viewer process). This is the SotN / PsyCross model.
Phase 1 (this section) is the **generator** and a first build of all of MAIN0 + X000 that compiles and links with
zero undefined symbols. The area and SYSTEM overlays, the runtime and the shims are the next rounds.

### Design

`port2/tools/gen2.py` works in two steps, like `gen_port.py`, and reuses its source filter (it imports
`port/tools/gen_port.py` and swaps two functions):

1. **`sources`**: `gen_port.sources()` writes the filtered copies of the 1332 MAIN0+X000 files (GTE macros to C,
   asm dropped, per-file `name__ADDR` renames, PORT_ARG forwarding, `port/fixes.txt`) into `build/port2/gen/src`.
   Two of its rewrites are replaced:
   - *Retail-named data definitions* (`D_xxxxxxxx`, `DAT_`, `PTR_`, and any name the matching build PROVIDEs)
     become plain `extern` declarations. The one copy of every retail datum is the generated **data image**
     (below); a C initialiser is kept only as an unused `static port_copy_` so the text stays balanced.
   - *The OT-link idiom*: `*(u_long *)otz = (u_long)p;` becomes `port_otlink(p)` and `((u_long)p) & 0xFFFFFF`
     becomes `port_otaddr(p)` (both in `port2/include/port_prelude.h`). The KSEG0 `| 0x80000000` of `port/` is gone.

   Then the **address resolver** runs over every generated source and over copies of the include trees (headers
   are materialised as real files where they contain literals, never written through to `include/`): each
   `0x80xxxxxx` / `0xA0xxxxxx` / `0x1F80xxxx` literal outside comments and strings becomes
   `PORT_ADDR(port_a_<symbol>, offset)`: the native function starting at that address, the data symbol at (or the
   nearest one before) it, or the data-image blob plus offset. `PORT_ADDR` yields an integer, so the surrounding
   cast (`(int *)`, `(void (*)(u8 *))`) stays as written, also in static initialisers. `port2_syms.h` declares each
   symbol as `extern unsigned char port_a_X[] __asm__("X")`, which never conflicts with the game's own typed
   externs of `X`. Values `>= 0x80200000` (`0x803Cxxxx`) and round values (`0x80020000`) are constants, not
   addresses; `0x80000000` is the KSEG0 bit. A literal inside a natively compiled function (a handler entry that
   the matched C has as a label) resolves to the image bytes and is listed in `literals.txt` as a *label*.
   Scratchpad literals and `D_1F80xxxx` names resolve into `port_scratch[0x400]`; the SPAD/G164-style macros of
   `include/tomba` are rewritten in the header copies, so no override header is needed.

2. **`link`** (after compiling, from `nm` of all objects):
   - **Data image** `gen/data.c`, generated at build time from the user's `game/MAIN0.EXE` and `game/AREA00/X000.BIN`
     (game data: it stays in the build directory). RAM is one relocatable 2 MB array (`port_ram`, since phase 2;
     phase 1 had 9 arrays) with these regions aliased into it at their retail offsets, which keep the retail
     layout: `port_bios` (0x80000000, zero), `port_main0_image` (0x80010000, the EXE bytes), `port_main0_bss`,
     `port_x000_image` (0x800E8028, X000.BIN), `port_x000_bss`, `port_heap` (0x80140000..0x801FD800, the load
     buffers), `port_hiram` (0x801FD800, the E-table), `port_scratch`, `port_io` (0x1F801000, plain memory until the
     shims take the registers). Every aligned word of a data range that holds the address of a function start
     becomes `(unsigned int)&func` and one that holds the address of any RAM byte becomes `PORT_ADDR(region, off)`:
     relocations, so the image moves with the binary. Words inside code units are kept raw (switch jump tables and
     the unrolled-loop entries of the matched code, unused natively). One array per region rather than one C
     definition per symbol because the game's externs disagree on the type and size of the same address and
     interior pointers (`D_80098C48` into the table at `D_80098C44`) must keep working; peeling single symbols
     off into typed C definitions is possible later, one at a time.
   - **Aliases** `gen/syms.ld` (symbol assignments only, no addresses): every retail data name the objects reference
     becomes `name = port_<region> + offset;`, every renamed or address-named function (`fa__8013839C`,
     `FUN_80063ffc`) becomes `name = native;`.
   - **Stubs** `gen/stubs.c`: every function nobody defines (and that the 32-bit libc does not provide) gets
     `int name() { port_stub_hit("name"); return 0; }`, classified as Psy-Q/BIOS, game-asm (the pad driver files
     `gen_port` skips), *overlay-target* (an address in 0x800E8028..0x80140000 that is a function start in another
     overlay but not in X000: MAIN0 dispatches to it by address; the next round makes that an explicit switch on
     the resident overlay) or label. Nothing is resolved at run time: a function pointer in data is a relocation
     to the native function, a call through a literal is a call to the symbol.
   - `gen/report.txt` with the counts, `gen/literals.txt` (unresolved and label literals), `gen/literals_resolved.txt`.

**Pointer width.** Phase 1 is 32-bit (`-m32`, normal glibc, `-funsigned-char -fwrapv -fno-strict-aliasing
-fno-delete-null-pointer-checks -fno-omit-frame-pointer -O1`), because the game stores pointers in `int`/`u_long`
fields and in the data image's 32-bit words. The OT links are 24-bit in the GPU tag, and the game masks pointers with
`0xFFFFFF` when it links primitives: the binary is linked with `-Wl,-Ttext-segment=0x100000`, so the whole data
image sits below 16 MB and the mask is the identity (checked at start-up by `port_check_layout`; `tombi2` prints
`layout ok (below 16 MB)`). **64-bit later:** `port_otlink`/`port_otaddr` become an index into a primitive arena
(or the links stay 32-bit offsets from a base, as PSY-Z's `OT_TYPE`), and the data image needs pointer-holding words
widened, which means typed definitions for the structures that hold pointers; everything else of the generator is
width-independent.

### Phase 2: the game runs (title screen, AREA00 gameplay, SDL2 window)

`port2/` now boots the real game natively: `build/port2/tombi2` opens an SDL2 window (paced at 50 Hz, audio
through the SDL callback, keyboard / game controller on pad 1; `--headless` runs as fast as possible without one)
and reaches the title screen and AREA00 gameplay with the same inputs as `port/`:

```
python3 tools/extract_data.py game/disc/Tombi.bin data        # once: the game files the exe reads ("Running without the disc image" below; --disc IMAGE reads the image instead)
build/port2/tombi2 --headless --frames 1500 --dump-frames out --pad-script 1000:start      # title (frame 1000), AREA00 (1490)
build/port2/tombi2 --headless --frames 4000 --dump-frames out --pad-script 1000:start,1300:cross:3x45/30,3200:right:400
build/port2/tombi2 --window                                                                  # the same in a window
```

Every frame of those runs is byte-identical to the PNGs `port/` dumps for the same script (checked frame by frame
over the 4000-frame run), so the native-pointer build is a drop-in for the fixed-address one.

What was added over phase 1 (all of it in `port2/runtime`, `port2/shims`, `port2/tools/gen2.py`):

- **Runtime.** `main.c` has the game's `main()` in C (from `port/runtime/main_port.c`) on the `port_scratch`
  array and the command line; `threads.c` the coroutines (unchanged: plain stack switching, the task entry is a
  native pointer now); `sdl.c` the window (RGB24 streaming texture of the DISPENV area, every vblank), the audio
  device whose callback pulls the mixer, and the pad; `lowmem.c` a SIGSEGV handler for the game's reads and writes
  through null pointers (object fields of objects it has no pointer to yet: the BIOS kernel area on the PS1):
  the faulting instruction is re-executed against `port_ram` (the `port_low_emulate` of `port/`), and SIGFPE
  gives the R3000's division-by-zero result; `main0_handwritten.c` the five asm-only MAIN0 functions inside
  coarse units (message box, floor/wall probes, event actors) from `port/`, found by gen2 by their
  `func_XXXXXXXX(` definitions.
- **Shims** carried over on native pointers: `psyq.c` (CD reader with `.cue`, events, VSync, libgte helpers,
  the `St*` streaming ring of the movies), `mdec.c` (software MDEC), `gpu.c` (software GPU; `DrawOTag` follows native links, the image is below 16 MB), `sound.c`
  (software SPU with reverb and the CD input, libsnd on the console's 60 Hz tick, XA; `--dump-audio`), `card.c` (memory cards; the BIOS file system is
  `port_bu_open/read/...`: gen2 renames the game's calls so the host libc's `open`/`read` stay the host's),
  `pad.c`, `libc.c` (Psy-Q `rand`, quiet `printf`, the forward-byte `bcopy` lzDecompress relies on). The game
  objects link against the ordinary 32-bit glibc for everything else.
- **Overlay dispatch.** gen2 compiles the 16 area overlays and the 8 SYSTEM overlays with `gen_port`'s prefixes
  (`X0nn_`, `O0PTSUB0_`, ...) and their dispatch tables (`gen/funcmap.c`: `port_ovlmap`, `port_areamap`,
  `port_areas` with the signature words). Every function start of the overlay region, over all overlays (2010
  addresses), gets a thunk in `gen/thunks.S` (`pushl $addr; call port_resolve_call; addl $4,%esp; jmp *%eax`):
  `runtime/ovl.c` picks the native code of the resident overlay (header id for the SYSTEM set, signature words
  for the areas, X000's shared code as the fallback) with a small direct-mapped cache. Every name MAIN0 calls
  into the region (the 296 overlay-target stubs of phase 1, the 226 varying X000 functions, address names of
  overlay functions) is aliased to its thunk in `syms.ld`, and data words pointing at such addresses become
  `&port_thunk_XXXXXXXX`.
- **Relocation of CD reads.** A file the game reads into RAM arrives with retail pointers: `CdRead` relocates
  the load lists (`SYS/LD0SYS.BIN`, `SYS/LD0ARnn.BIN`: FILE_LINKS ids 0..19, read into MAIN0's data) and every
  file read into the overlay region (`port_relocate_overlay`): each aligned word outside the overlay's code ranges
  (`gen/addrmap.c`, from `units()`) that holds a RAM address becomes the native function (`port_addrmap`), the
  thunk (`port_thunkmap`) or the data pointer. Assets read into the heap / load buffers are left alone
  (relocating them corrupted the compressed spawn records). A load that lands at `0x80000000` (G?OVER's record)
  goes to the overlay buffer.
- **One RAM array.** The 2 MB of RAM is one `port_ram[0x80000]` in the retail layout (designated initialisers
  for the MAIN0 and X000 bytes, zero elsewhere); the region names of phase 1 are link-time aliases into it
  (`gen/regions.ld`), because a CD read may cross a region boundary (LD0SYS.BIN lands across the end of MAIN0's
  `.data` into its `.bss`). The scratchpad and the I/O page stay their own arrays.
- **Generator fixes found by running:** integer suffixes on address literals (`0x80000000u` was never matched);
  `p | 0x80000000` (an OT link back to a pointer) is the identity on native pointers and is rewritten to `| 0u`;
  the round literal `0x1F800000` (`PSX_SCRATCH`) is an address; round data words (`0x80040000`: flag halfwords
  of the animation tables at the start of MAIN0's data) are constants, not pointers (relocating them gave the
  player sprite the wrong cell and CLUT); duplicate area definitions (`X005_updateBacoTownNpc`,
  `X011_updateFactoryNpc`) are weak; `P_1F8003xx` names alias into the scratchpad.

`build/port2/gen/report.txt` after phase 2:

| | |
|---|---|
| Sources compiled | 3138 (MAIN0, X000, 16 areas, 8 SYSTEM overlays) + runtime + shims |
| Address literals | 938 resolved (3 labels inside native functions), **0 unresolved**, 300 constants skipped |
| Data image | 7540 pointer words to data, 749 to functions / thunks; 2423 words point into the overlay region at addresses that are no function start, 2698 into code interiors (jump tables, unrolled-loop entries) |
| Data aliases / function aliases | 3371 / 876 |
| Dispatch thunks | 2010 (514 names aliased to one) |
| Stubs | **92** (was 513): Psy-Q internals 82 (`PRNT_OBJ_*`, `SPRINTF_OBJ_*`, `_addque`, ... reached only from Psy-Q code we keep; 13 are hit at boot: `SetFogNear`, the `_SpuInit`/`SsSetTableSize`/reverb family), pad-driver internals 8 (`_padSioRW`, ...: `pad.c` provides the API above them), overlay labels 2 |
| Calls into the overlay region without native code in the 4000-frame run | 0 |
| Emulated null-pointer accesses in the 4000-frame run | a handful per spawn (`spawnObjectFromRecord` reading the previous object's position through `DAT_8009bd9c = 0`) |

Build: `cmake -S port2 -B build/port2 -G Ninja && cmake --build build/port2 -j 8` (needs `gcc-multilib`, the
32-bit `libsdl2-2.0-0` runtime library and `python3 tools/build_full.py` run once for the overlay link scripts;
Debian's per-architecture `SDL_config.h` is taken from the host's with the pointer size corrected, since only
the 32-bit library is needed). The game data (`game/`, `game/disc/`) is read at build time (the image) and at
run time (the disc).

### Phase 3: the Windows build (tombi2.exe, tombi-port.exe)

`port2/` has no fixed addresses, so the Windows build is a plain cross-compile of the same sources with
mingw-w64 (`i686-w64-mingw32-gcc`), linked against the normal mingw CRT and the SDL2 mingw development
tarball; nothing of the exception-handler / KUSEG / COFF-binding fights of `port/` ("Windows build" above)
remains. The user runs `tombi-port.exe` (the launcher) or `tombi2.exe` directly; we test it under wine.

```
cmake -S port2 -B build/port2-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=port2/cmake/mingw-i686.cmake \
      -DPORT_SDL2_MINGW=/path/to/SDL2-2.30.11/i686-w64-mingw32 && cmake --build build/port2-win -j 8
cp /path/to/SDL2-2.30.11/i686-w64-mingw32/bin/SDL2.dll build/port2-win/
wine build/port2-win/tombi2.exe --headless --frames 4000 --dump-frames out --pad-script 1000:start,1300:cross:3x45/30,3200:right:400
xvfb-run wine build/port2-win/tombi2.exe --window --frames 2600 --pad-script 1000:start
```

**Results under wine 9.0.** The 4000-frame headless run dumps 400 frames **byte-identical** to the Linux
build's (same script, every 10th frame compared); `--window` under Xvfb opens the SDL2 window and shows the
boot screens, the title and AREA00 gameplay at 50 Hz (the audio device is absent there; SDL reports it and
the game runs without sound). `--test-null` (below) passes: the null-page write lands in `port_ram` and
`100/0` gives the R3000's `-1`.

What the cross build needed (`port2/CMakeLists.txt` `if(WIN32)`, `port2/cmake/mingw-i686.cmake`,
`port2/tools/gen2.py`, `port2/runtime/{lowmem,threads,host_win32,sdl}.c`):

- **Symbol prefix.** Win32 C symbols carry a leading `_`. gen2's link step strips it from `nm` output and
  adds it back when it writes `syms.ld` / `regions.ld` (`_DAT_8009c971 = _port_main0_bss + 0x3971;`: the PE
  linker accepts the same symbol-assignment script) and `thunks.S` (`_port_thunk_XXXXXXXX`, `call
  _port_resolve_call`, no ELF `.type`). The asm-named declarations (`port2_syms.h`'s `port_a_X`, and the
  nine `extern u8 V asm("DAT_...")` aliases in the game's own sources) go through `PORT2_ASM(X)`, which
  prepends `__USER_LABEL_PREFIX__`, so one generated tree serves both targets. Stdcall imports (`_Name@N`,
  `__imp__Name`) are skipped, and the libc set comes from the mingw CRT archives (`libmsvcrt.a`,
  `libmingwex.a`). `threads.c`'s `port_ctx_switch` uses the same prefix macro for its asm label.
- **Layout below 16 MB.** The PE image is based at 4 MB with ASLR off (`--image-base 0x400000
  --disable-dynamicbase`), and the zero regions of the image (`port_scratch`, `port_io`) are emitted with
  an initialiser so they sit in `.data` right after `port_ram` instead of behind the runtime's 10 MB of
  `.bss` buffers (VRAM, PNG buffers, SPU RAM); `port_check_layout` prints `layout ok (below 16 MB)` as the
  second log line. (On Linux the same change moved nothing that matters.)
- **Fault handlers.** `lowmem.c` keeps one x86 operand decoder; on Windows a vectored exception handler
  (`AddVectoredExceptionHandler(1, ...)`) does what the SIGSEGV / SIGFPE handlers do: `EXCEPTION_ACCESS_VIOLATION`
  below 0x10000 re-executes the instruction against `port_ram` from a `VirtualAlloc`'d executable page,
  `EXCEPTION_INT_DIVIDE_BY_ZERO` yields `LO = rs < 0 ? 1 : -1`. Any other access violation prints the
  nearest native symbol, the return addresses inside the image and the emulated-access tally, then lets
  Windows end the process (the launcher shows those lines).
- **Coroutines.** The stack switching asm is the same; on Windows the TIB's stack base / limit (`fs:[4]`,
  `fs:[8]`) are set to the coroutine's stack on every switch (the main thread's saved on the first), since
  the exception dispatcher checks them (the game's tasks fault on null pointers on their own stacks). The
  stacks are static arrays, so gcc's `___chkstk_ms` probes touch real memory.
- **Host bits.** `host_win32.c`: `QueryPerformanceCounter` clock, `timeBeginPeriod(1)`, `Sleep()` to 2 ms before
  the deadline then yield (the vblank schedule of `psyq.c` is absolute, so the rounding does not accumulate);
  `_mkdir`, `fseeko64/ftello64`, backslashes accepted in the cue sheet and the save folder; `windows.h` is
  kept out of `main.c` (it claims the Psy-Q names `EnterCriticalSection` / `OpenEvent`). `libc.c`'s quiet
  `printf` is the CRT name itself (`__USE_MINGW_ANSI_STDIO` is set for the runtime objects only). No SDL2main:
  `tombi2.exe` is a console program with the plain `main()` (`SDL_SetMainReady`), the launcher runs it with
  `CREATE_NO_WINDOW` and captures stderr into `tombi-port.log`.
- **Options for the launcher / mods** (also on Linux): `--scale N`, `--fullscreen` (F11 toggles),
  `--keys up=Up,cross=X,...` (SDL key names), `--pad-map r1=rightshoulder,l2=lefttrigger,cross=a+b,...` (game controller:
  an SDL button or axis name, `leftx-` for a direction, or the raw joystick's `bN`, `aN+` / `aN-`, `hN.M`; it replaces that
  PS1 button's defaults; the triggers drive the port's actions `zoom` / `turbo` by default, past half way: "Port
  actions"), `--patch-tex FILE` (button prompts), `--show-fps [1|2]`,
  `--test-null` (fault-handler self-test: exit code 0 when both emulations work on this host). `--poke`,
  `--poke-every`, `--pad-script`, `--menu` were already there.
- **The window's size** (2026-12-16; the user's laptop: 2880 x 1800 at 200 % display scaling): the port is per-monitor
  DPI aware on Windows (`SDL_HINT_WINDOWS_DPI_AWARENESS` permonitorv2, `dpi_aware` in runtime/sdl.c), so it draws in
  the display's own pixels; before, Windows took the 3x window's 1701 x 960 as logical pixels, made it 3402 x 1920
  (cut on every side, bigger than the screen) and stretched the picture (blurred, CRT shader masks smeared).  The
  window is `--scale` times the display's scaling (`SDL_GetDisplayDPI` / 96), and never bigger than the desktop's
  usable area less a title bar (then the largest of the same shape: the log says "window A x B -> C x D").
- **`--show-fps [1|2]`** (the launchers' "Show FPS" / "Mostrar FPS") draws an on-screen counter in the top-left corner
  of the game picture (inside it, so also right with `--widescreen` / `--aspect`): white 3x5 digits on a
  semi-transparent dark box, drawn at window resolution after the frame (integer scale from the picture height, 2..8),
  updated twice a second (`runtime/fps_overlay.c`; drawn by `runtime/sdl.c` for `--renderer soft`, `shims/gpu_gl.c` for
  OpenGL / GL ES on Android). It shows the frames actually presented per second, `50 FPS`, or presented / vblank (game
  logic) rate when they differ, `25/50 FPS`. Main window only (not the second-screen panel), and not in `--dump-frames`
  PNGs (those are the PS1 frame). The once-a-second `[port] fps:` log line (and the `2` histogram) stays.
- **Build id.** `port/cmake/build_id.cmake` writes `gen/build_id.c`; the first log line is
  `[port2] build <sha>[+] <date>` (`+` = modified tree).

**Which controller** (2027-01-02; GitHub issue 9, dimx on the Steam forum: "the launcher recognizes my DirectInput gamepad and lets me
assign buttons, but it doesn't work in the game"). Every controller is opened and the game listens to the last one touched (`ctrl_add`,
`ctrl_use`, `ctrl_remove` in `runtime/sdl.c`); before, only the first of SDL's list, while the launcher reads them all. A joystick SDL has
no button names for gets a usual DirectInput pad's (`joy_name_buttons`; the launcher's `PadListener._name_buttons` gives the same): hat or
main axes = d-pad, buttons 1-4 = square cross circle triangle, 5-8 = L1 R1 L2 R2, 9 / 10 = Select / Start. Wheels, flight sticks and
throttles are left out. The launcher lets go of the pad when the game starts (a DirectInput pad is opened for one program at a time).
The log names every joystick found, used or not. To test without hardware: SDL's virtual joysticks
(`SDL_JoystickAttachVirtualEx`) from an `LD_PRELOAD` library that wraps `SDL_Init` and `SDL_PollEvent`.

**Launcher** (`tools/port_launcher.py`, same window as before: disc `.bin/.cue/.iso`, save folder, scale,
fullscreen, 50/60 Hz, *Mods* and *Controls* tabs from `tools/port_mods.py`, *Copy log*, build id in the title):
it runs `tombi2.exe --data <dir> --window --scale N [--fullscreen] --show-fps 2 [--save-dir DIR]` plus the
mods' options (`--keys` directly now: there is no viewer process). The disc check (MAIN0.EXE extracted and
sha1-compared) still runs before the first Play: it is how the launcher tells a wrong image apart; it is
followed by the one-time extraction of the disc into `data/` next to the launcher ("Running without the disc
image" below), after which the image is no longer needed.

**CI** `.github/workflows/port2-exe.yml`: the `game` jobs (ubuntu, one per platform and game version,
`gcc-mingw-w64-i686` for Windows; `.github/actions/game-setup`) fetch the owner's disc image like `report.yml`, run `tools/build_full.py` (the generator takes the retail addresses from the
matching build), cross-build `tombi2.exe` and upload it (artifacts `tombi-port-game-win-<version>`, `SDL2.dll` in the PAL one); job
`launcher` (windows-latest) runs `tombi2.exe --headless --test-null` on a real Windows, packs the launcher
with PyInstaller into `tombi-port.exe` (artifact `tombi-port-windows`: `tombi-port.exe`, `tombi2.exe`,
`SDL2.dll`, `THIRD_PARTY_NOTICES.md`) and uploads `tombi-port.exe` / the Linux `tombi-port` as artifacts `bin-windows-port` / `bin-linux-port`; `release.yml` puts
them in the release packages. No game data is in any artifact (the MAIN0/X000 bytes compiled into `tombi2.exe` come
from the owner's own disc, as the retail addresses of the matching build do).

**Running on Windows.** Download `tombi-port.exe` (or the `tombi-port-windows` artifact), start it, pick the
disc image (`.bin` or `.cue` of Tombi! PAL SCES-01331; it is extracted once into `data/` next to the exe,
then no longer needed), *Play*. `tombi-port.log` next to the exe (also *Copy log*) should begin with:

```
[launcher] build <sha>
[port2] build <sha> <date>
[port2] native pointers, 32-bit: data image 0055a000..00685f78, scratch 00547000, layout ok (below 16 MB)
[port] data: C:\...\data (2315 files, from manifest; 209341 sectors, MAIN0 sha1 bec8dc5f)
[port2] window 640x512 (scale 2), audio 44.1 kHz
[port2] game main: init done, entering the main loop
[port] frame 100: ...
```

What to look for: `layout NOT below 16 MB` (the loader relocated the image: report the two addresses), a
`[port2] access violation: eip=... (<symbol>+0x...) fault address=... (read|write, frame N, thread T)` line
with its stack (the first native-code bug on Windows: the symbol and frame number locate it), `[port2]
stub: <name>` lines beyond the 13 Psy-Q ones hit at boot, `[port] fps:` lines far from 50.00 (pacing), and
`emulated accesses to the BIOS kernel area` with a site count in the hundreds (a null-pointer path the
Linux runs never took). Without a window/audio device the log says so (`no audio device: ...`). To run the
game directly: `tombi2.exe --data data --window` (or `--disc Tombi.bin`) from a folder holding `SDL2.dll`; `tombi2.exe --headless
--test-null` checks the fault handlers alone (from the main thread and from a coroutine stack: a task's null
read, byte and dword writes, and a division by zero; exit code 0 when all pass).

**A silent hang** (the first real-Windows run stopped at frame ~3300 with no access-violation report and no
exit) is what the watchdog (`runtime/watchdog.c`) is for: a host thread that, when the vblank counter has not
advanced for 3 s, suspends the game thread (`SuspendThread` + `GetThreadContext`; `SIGUSR1` on Linux) and
prints `[port2] watchdog: no vblank for 3 s at frame N: eip=... (<symbol>+0x...) esp=... thread T; stack:
...`, then `watchdog: last shim calls (oldest first): vblank(N)@N ChangeTh(1)@N ... VSync/DrawSync/CdControl/
CdRead`, then the null-page tally, and lets the game run on (at most three reports per run). stderr is
unbuffered, so the launcher's log is complete up to the hang. What the report tells: `eip` inside a game
function (`FUN_...`, `player...`) with the same `eip` three times = a spin in game code (a wait loop whose
condition never comes on Win32: look at the last shim calls); `eip` "outside the game code" with
`port_sleep_us`/`Sleep` on the stack = the pacing sleep never returns (clock); `thread T` > 0 with a `ChangeTh`
as the last shim call and an `emulated accesses` tally that grew = the fault emulation on a coroutine stack
(the TIB-bounds path in `threads.c`); no watchdog line at all while the log stops = the process died or was
blocked outside the game thread (the audio callback, the window's message loop). `--stall FRAME:MS` with
MS >= 3000 is the self-test of the watchdog (`--headless --frames 120 --stall 100:4000`).

### Port-only C: the 12 sub-screen functions the decomp has not matched

The sub-screens (`D0SPSUB` inventory/status, `D0SPSUB2` memory card, `D0SPSUB3` the item menu) kept 12
functions as asm in the matching build (near-miss drafts in `src/wip/`, scheduling / register-allocation
differences only). `port/` fell back to the interpreter for them; `port2` has none, so the first real-Windows run
of the item menu logged `call to 800ec89c: no native code in D0SPSUB3` and showed a wrong, unclosable menu.
Byte identity is irrelevant for the port, so `gen2.py sources` now gives every fileless game function of a
SYSTEM overlay a **port-only source** (`port_only_sources`, before `gen_port`'s filter runs; the generated
file sits in `gen/portonly/<prog>/<name>.c` and `units()` is patched so gen_port picks it like a matched file):

- `src/wip/<prog>_<name>.c` when the draft exists (8 of D0SPSUB/D0SPSUB2, plus `d0spsub3_func_800EC89C.c`);
- else the **twin's** source (`notes/functions_<prog>.csv` "twin" column, or `PORT_TWINS` in gen2.py), with
  every address-named symbol (`func_`/`D_`/`DAT_`/`jtbl_`…`_XXXXXXXX`) moved to the overlay's own address. The
  map is read off the two retail images (`reloc_fields`: jal targets and lui/lo pairs, aligned on the masked
  instruction words), so no compiler and no notes are needed; a name reached through a field offset takes the
  shift of the nearest mapped address. D0SPSUB3's E8950 / EA540 / ED7BC are such copies of D0SPSUB's E89F8 /
  EA5E8 / EF538.
- `func_800EC89C` is a structural variant of D0SPSUB `subScreenItemListStep` (3424 vs 3488 bytes): the relocated draft
  with the three differences read from the disassembly (state 1 calls `func_800EC3F0(m)`, the confirm mask is
  0x5008, the cursor switch has no mode cases 4..7). It is committed as `src/wip/d0spsub3_func_800EC89C.c`.

`report.txt` lists them under `port-only C (not byte-matched)` (12). When a draft gets matched and moves to
`src/<prog>/`, the fallback stops applying by itself. A function still without C would reach
`port_resolve_call`'s `port_missing` (logs `no native code`, returns 0): none is left in the SYSTEM set.

The same round fixed a relocation ambiguity the drafts exposed: a SYSTEM overlay's own data word that points
into the overlay region was looked up in the X000 function table first, so D0SPSUB's icon table entry
`0x800FE13C` became `playerStepHazardRespawn` and `func_800EB2F4` walked off the primitive buffer (crash on the
Item/Status screen). For a SYSTEM overlay such a word is now one of its own functions (`port_ovlmap`), a label
inside one, or its data — never an X000 function or a thunk (`port_relocate_overlay`).

Verified (Linux and wine, frames byte-identical): `--menu 1700:0` / `3` (D0SPSUB), `4` (D0SPSUB2), `7`
(D0SPSUB3) from AREA00 render, close with Circle at 2300 (X000 reloaded), no `no native code` line.

### Watchdog, second test: "no game progress"

The real-Windows run of build 810e31e froze in AREA00 at frame ~1850 with the process alive: fps 47.6 instead
of 50, exactly 700 packets per frame for thousands of frames (the same ordering table drawn every vblank), the
task line unchanged, and no watchdog line because `port_frame` kept moving. The watchdog now also compares, once
a second, a signature of **where every coroutine last yielded** (`threads.c` keeps the return addresses above
`ChangeTh` on the task's stack at each switch away: `ThreadWaitFrames` <- the waiting game function <- its
caller) and of **the packets of the last `DrawOTag`** (`gpu.c`, an FNV hash). Unchanged for 3 s while vblanks
ran: `[port2] watchdog: no game progress for 3 s (frame N: V vblanks ran, S task switches ...); task 1 yields
from <sites>; task 2 ...; scratch: vbl a/b drawsync c pause p mode m` plus the last shim calls. Read it as:
the yield site of task 1 names the wait that never ends (a `CdSync`/`CdReadSync` poll, a message box, a
`DrawSync` loop...); `pad` is what the port delivers and what the game last read (a stuck button shows here); `S = 0` with `pause 8000` = the tasks are not run at all (the debug pause flag, pad bit
0x400 in debug mode); `vbl a/b` with `a < b` forever = the vblank event stopped counting. Self-test:
`--headless --realtime --frames 400 --poke-every 1:1F8001F0:8000:2` (the pause flag held) reports at 3 s with
task 1 at `ThreadWaitFrames <- queueSystemLoadList <- bootStartupTask`. Under wine the AREA00 route paced at
50 Hz does not reproduce the freeze; the next real-Windows log names the wait.

### The per-second fps line and the stall line (real-Windows slowdown diagnostics)

The real-Windows run of build 33b3c29 dropped from 50 to ~25 vblank/s once X000 was loaded (39-47 ms frames at
~600 packets) and then froze with nothing after a normal `fps:` line; under wine the same scene paces at 47-50.
Two readings were possible (the null-page emulation, which costs tens of µs per fault through a VEH exception,
or the software rasteriser / the display's vsync), so the `--show-fps` line (the launcher passes `--show-fps 2`)
now carries a breakdown and the fault count:

```
[port] fps: 49.99 vblank/s (frame 1211, 44096 audio samples/s) ms/frame: game 0.3 draw 9.8 present 0.0 wait 9.8; lowmem: 0
```

`ms/frame` is the average over that second: `draw` = inside `DrawOTag` (the OT walk and the rasteriser,
`shims/gpu.c`), `present` = `port_gpu_vblank` (the VRAM readout, the SDL texture upload and `SDL_RenderPresent`:
blocks on the display's refresh when the driver honours `PRESENTVSYNC`; wine need not), `wait` =
the pacing sleep, `game` = everything else (the game's C, the shims, the fault emulation). The four add up to the
frame period at 50 fps; below 50, `wait` is ~0 and the biggest of the other three is the cause. `lowmem: N` is the
number of emulated null-page accesses in that second (`runtime/lowmem.c`); when it is not 0 the line continues
with `top <symbol>+0x<off>-><fault address>:<count>` for the 3 busiest faulting instructions. On Linux the title
and AREA00 run at `lowmem: 0` every second (0 in 2500 frames), `draw` 0.5-1 ms on the title and 9-10 ms in AREA00
`game` 0.1-0.3 ms; a Windows line with `draw` at 30 ms says "the rasteriser is 3x slower in
that build / on that CPU", `present` at 15-30 ms says "the vsync of a 60 Hz display paces a 50 Hz game", `game` at
20 ms with `lowmem` in the thousands says "the fault emulation". The same count is in the exit tally (`N emulated
accesses ... (M writes)`) and in both watchdog reports.

The watchdog (`runtime/watchdog.c`) is a host thread with its own 1 s timer; it never depends on the game thread
ticking. When the vblank counter stops it first prints, by itself, `[port2] watchdog: main thread stuck for N s
(no vblank since frame F): thread T, last shim call <shim>(<arg>)@<frame>, lowmem N (M writes); task 1 yields
from <sites>; ...` (the coroutine that runs, the newest `port_trace` entry, where every task last yielded, the
fault count), and only then suspends the game thread (`SuspendThread` / `SIGUSR1`) for the `no vblank for 3 s at
frame N: eip=...` line with the stack. Every log line is unbuffered (`setvbuf(stderr, _IONBF)` plus an `fflush`
per `port_printf`; the launcher writes the exe's stderr straight to `tombi-port.log` and re-reads the file), and
the watchdog's lines are written with the raw `WriteFile` / `write` syscall on the stderr handle rather than the
CRT stream (`port_log_direct`, `runtime/main.c`), so a game thread stopped inside its own `fprintf`, in the
exception handler or in a lock cannot hold the report back. Self-tests: `--headless --realtime --frames 120
--stall 100:4000` (both stall lines), `--headless --realtime --frames 400 --poke-every 1:1F8001F0:8000:2` (no
progress), `--headless --test-null` (prints the `lowmem:` field as the fps line would show it).

### The OpenGL renderer (`--renderer gl|soft`)

The real-Windows run above spent 30-40 ms of every frame in `draw` (the software rasteriser of `shims/gpu.c`,
~600 packets per AREA00 frame), where the same scene costs 10-13 ms on the Linux machine; either way the
rasteriser was the biggest part of the frame. The GPU is now drawn by the host's GPU: `shims/gpu.c` keeps the
VRAM, the GP0 state and the decoder and hands every primitive to a **backend** (`shims/gpu_backend.h`): the
software rasteriser (`port_gpu_soft`, the code that was there, unchanged in its output) or OpenGL
(`port_gpu_gl`, `shims/gpu_gl.c`). `--renderer gl` is the default with a window; `--headless` stays on the
software backend unless `--renderer gl` is given (then a hidden SDL window carries the context, which is how the
frame dumps below were made under Xvfb). The launcher has a *Renderer: OpenGL / Software* row that passes
`--renderer`. When no GL context can be made (no driver, GL below 2.1, an incomplete framebuffer, a shader that
does not compile), the log says `[gpu] OpenGL renderer unavailable: using the software rasteriser` and the game
runs as before; the first lines name the driver (`[gpu] OpenGL: <renderer>, <version>, GLSL <v>`).

**VRAM / texture model.** VRAM is one 1024x512 RGBA8 texture that is also the colour attachment of a
framebuffer object, so the primitives are drawn *into VRAM* (the 5-bit channels of a PS1 word are the texture's
8-bit channels, k -> k*255/31 on upload and back by rounding on read-back; bit 15, the mask bit, is the alpha).
The fragment shader samples the 4/8-bit texture pages and their CLUTs, or the 15-bit pages, from that same
texture with PS1 semantics: the word is rebuilt from the four channels, the nibble / byte picked with
floor/mod arithmetic (exact on floats below 2^24), the texture window applied bit by bit, 0x0000 is transparent,
modulation is `(texel * colour) >> 7` clamped, flat / gouraud colours are quantised to 5 bits before they are
written, so VRAM keeps the 15-bit look and `StoreImage` reads back what the PS1 would. Rendering to a texture
that is also sampled is undefined in GL, so the backend tracks the rectangle drawn since the last
`glTextureBarrier` (ARB/NV_texture_barrier, present on every desktop driver) and issues one only when a batch
samples a page or CLUT inside it (a few per second in AREA00: 623 in the 3600-frame run; a batch's sampled
rectangles are kept as a short list, because the union of pages at y 0 and CLUTs at y ~500 would always cover
the frame buffers at x >= 384). The CPU mirror `vram[]` of gpu.c stays coherent through two hooks: a rectangle
the host writes (`LoadImage`, CLUTs, the texture patches, the GP0 A0 upload) is uploaded with
`glTexSubImage2D` at once; one the host reads (`StoreImage`, the frame readout of the PNG dumps, `--dump-vram`)
is read back with `glReadPixels` first. `MoveImage` and the GP0 80 copy are `glCopyTexSubImage2D`, fills (GP0
02, `ClearImage`, the DRAWENV `isbg` clear) are scissored clears. The two frame buffers of the game sit at
(384,256) and (704,256), the texture pages and CLUTs left of them and above, so the scheme never has to copy
VRAM around.

**Batching.** A `DrawOTag` builds one vertex array (28 bytes per vertex: position, colour, texel, CLUT x/y,
page x + depth, page y) and a list of operations; consecutive primitives with the same *state* (blend mode or
none, textured / raw / untextured, texture window, drawing area, mask bits, triangles or lines) share one
`glDrawArrays`; the page and CLUT are vertex attributes, so changing them does not break a batch. The list is
submitted at the end of the ordering table (one `glBufferData`, then the draw calls in order; fills and copies
are entries of the same list, so the order is the PS1's). The AREA00 scene is 32 draw calls per frame for ~600
packets. Semi-transparency: the four modes are GL blend states (mode 0: constant colour 0.5 on both factors;
1: ONE/ONE; 2: ONE/ONE with `GL_FUNC_REVERSE_SUBTRACT`; 3: constant 0.25 on the source), the alpha channel is
always written unblended (the mask bit of the new pixel); a textured semi-transparent batch is drawn twice,
first the texels with bit 15 clear (opaque, discard the others), then the ones with it set (blended), which is
the PS1 rule per texel. The mask check (`check_mask`) on opaque primitives is exact through destination alpha
(`ONE_MINUS_DST_ALPHA / DST_ALPHA`).

**Rasterisation.** The PS1 samples at the integer pixel positions, GL at pixel centres: polygon vertices are
moved by +0.5 and by -1/64 on both axes, so a centre exactly on an edge follows the PS1's top-left rule whatever
the driver's own tie rule is; sprites and rectangles are exact quads with the texel at the pixel centre; lines
are `GL_LINES` from the first to the last pixel centre (extended by half a pixel so the last pixel is drawn).
Texel coordinates of polygons round to nearest like the software rasteriser.

**Present.** With a window the backend blits the display area (`PutDispEnv` rectangle) from the VRAM texture
onto the window with a textured quad: the logical frame is 320 pixels wide for every mode (a 512-wide mode shows
at the same size, as the SDL path did), scaled to the largest integer multiple when the window is within 1/16 of that size (the launcher's 1x/2x/3x windows), else to the largest aspect-keeping fit (a window dragged bigger fills it; before 2026-11-05 it kept the integer scale and floated in borders), and centred
(a smaller window gets the fit); then `SDL_GL_SwapWindow`. Vsync is `SDL_GL_SetSwapInterval(1)`: the swap blocks
until the display's refresh, and since the pacing of `shims/psyq.c` is an absolute schedule its sleep shrinks by
what the swap took, so there is no double wait; the fps line shows the swap under `present` and the remainder
under `wait`. On a 60 Hz display a 50 Hz game sees a present of up to one refresh and the sum of `present` +
`wait` stays ~16-19 ms; a line far from 50 vblank/s with `present` at 20+ ms means the swap is blocking longer
than a refresh (a compositor, or a driver that waits two frames: try the software renderer, which keeps the
SDL_Renderer path, or run windowed). The 24-bit display mode (MDEC movies) goes through
the RGB24 readout and `port_window_frame` as before.

**Measured (Linux, Mesa llvmpipe under Xvfb: the GL "GPU" is itself software here, so the gain on a real GPU is
larger; the same 3600-frame script as above, `--show-fps`, paced at 50 Hz, measured on the ac40ab5 tree while the
HEAD tree did not reach the title, see Open points 7, since resolved: the frames of both trees are identical):**

| scene | before (software) | after (OpenGL) |
|---|---|---|
| title screen (frame ~1000) | `game 0.2 draw 1.2 present 2.6 wait 15.8` | `game 0.1 draw 0.5 present 2.2 wait 16.9` |
| AREA00, standing (frame ~1600) | `game 0.5 draw 12.1 present 2.9 wait 4.4` | `game 0.3 draw 2.7 present 2.4 wait 14.4` |
| AREA00, walking (frame ~3000) | `game 0.5 draw 13.2 present 2.8 wait 3.2` | `game 0.7 draw 1.6 present 2.2 wait 15.3` |

`draw` is now the decode + batching + the GL calls (and, under llvmpipe, part of the rasterisation);
`--renderer soft` on the same binary gives the old numbers (`draw 10-13`). Frame dumps (`--headless
--dump-frames`, every 10th frame of the 3600): the software backend is byte-identical to the build before the
split (360 of 360 frames); OpenGL against software is identical through the boot screens and the title (frames
100-1200: 0 pixels), and in AREA00 ~2 % of the pixels differ per frame (1609 of 81920 at frame 1490, 2059 at
3400; 1.08 % over the whole run): single pixels along polygon edges and texture seams where the PS1 integer
rasteriser and the GL one resolve a tie differently (a texel coordinate exactly on .5, a diagonal edge through
a pixel centre, the half-pixel line ends), never areas; the channel values differ by up to 255 there because they
are different texels, not rounding. To check a scene: `--headless --dump-frames A --pad-script ...` and the same
with `--renderer gl` under `xvfb-run`, then compare the PNGs.

**What is approximated** (the software backend has none of these): blending happens on the 8-bit texture values,
so a semi-transparent result can be one 5-bit step off the PS1's 5-bit arithmetic; the mask check on
semi-transparent primitives is not emulated (logged once); dithering is not emulated (neither was it in
software); lines are GL lines rather than the PS1's DDA (end pixels, odd slopes); the two passes of a textured
semi-transparent batch keep the per-texel rule but draw all the opaque texels of the batch before its
semi-transparent ones (two overlapping sprites in one batch that mix both kinds could blend in the other order;
a batch is broken by any state change); a texture page or CLUT that wraps round the VRAM edge is sampled with
`mod` but its barrier rectangle is clamped; a `LoadImage` that wraps is clipped. Requirements: OpenGL 2.1 with
`GL_ARB_framebuffer_object` (or the EXT one: both names are tried), GLSL 1.10; everything is loaded through
`SDL_GL_GetProcAddress` (no GLEW; Windows links `opengl32` only for SDL's sake). The shader is written for GLSL
1.10 / ES 1.00 (float arithmetic only, `highp` on ES), but ES contexts are untested and would need the
`UNSIGNED_SHORT_1_5_5_5_REV` upload replaced by a CPU swizzle.

**Windows.** The cross build links `-lopengl32`; the context is SDL's (`SDL_WINDOW_OPENGL`, double buffer, no
depth); on a machine without a GL driver (the CI runner's desktop: GDI's OpenGL 1.1) the context or the shaders
fail and the software path takes over, which `.github/workflows/port2-exe.yml` exercises with `--headless
--renderer gl` after the fault-handler test. What the first real-Windows log should show: `[gpu] OpenGL:
<vendor's renderer>, <version>` then `[gpu] renderer: OpenGL`, and fps lines with `draw` at 1-3 ms and
`present` below one refresh; if `draw` stays high the time is in the decode (the `game` and `lowmem` fields say
whether the fault emulation is back), if `present` is 30+ ms the swap waits for more than a refresh (see above).
### MDEC movies (`shims/mdec.c`, the `St*` ring of `shims/psyq.c`)

The intro and the cinematics are STR files: Mode 2 Form 1 video sectors (2048 bytes: a 32-byte header with the
frame number, the chunk index / count, the picture size, the quantisation scale and the bitstream version, then
2016 bytes of the frame) interleaved with Form 2 XA audio sectors.  All of Tombi!'s movies are 320x224; the first
boot movie and the cinematics are version 2 bitstreams, the 466-frame openings version 3.  The game's player
(`moviePlayerTask`, `startMovieStream`, `MovieDecodeFrame`, `mdecSliceCallback`, all its own C) is unchanged; what the
port supplies is the two Psy-Q layers under it:

- **Streaming** (`CdRead2`, `StSetRing`, `StSetStream`, `StGetNext`, `StFreeRing`, `StClearRing`, `StUnSetRing`
  in `psyq.c`).  The ring at `StSetRing(addr, 32)` has the library's own layout (32 sector headers, then 32 data
  slots of 2016 bytes; slot states 0 free, 1 wrap marker, 2 complete frame, 3 being assembled, 4 handed out), so
  the game's reader works on it untouched.  There is no CD interrupt: `port_st_vblank`, from every vblank, copies
  the sectors a double-speed drive reads in one vblank (300 / `port_hz`, 150 without `CdlModeSpeed`) from the disc
  image into the ring, skipping the audio sectors and the sectors that are not part of the stream.  When the game
  spins in `strNext` with no frame complete, `StGetNext` runs `port_vblank()` itself until one is (the vblank
  interrupt kept coming on the console), so a movie plays at the disc's pace: 30 frames per second for these
  files (8.75 video sectors per frame), the frame counter, the pad and the window all advancing meanwhile.  The
  stream ends when the sectors after the file are not STR sectors; the game stops on its own frame table three
  frames earlier (`DAT_80077f10`).  Start skips a movie as on the console (`MOVIE_SKIP_REQUEST`).
- **Decoding** (`mdec.c`).  `DecDCTvlc` turns the frame's bitstream into the MDEC's run-length codes (word 0 is
  the decode command `0x3800xxxx` with the word count the header announces, then 16-bit codes: `q << 10 | dc`, then
  `run << 10 | level`, `0xFE00` end of block, padded with `0xFE00` to 32 words), reading 16-bit little-endian
  words MSB first, the MPEG-1 AC table (run-major in the source), the version-3 differential DC (size codes, the
  difference in units of 4) and the escape code (6-bit run, 10-bit level).  `psyq.c` tells it the picture size of
  the frame it was handed (`port_st_frame_dims`), so it decodes exactly `(w/16)*(h/16)` macroblocks.  `DecDCTin`
  applies the mode bits as `MDEC_in` does (bit 27: 16-bit output, bit 25: bit 15 set, bit 26: signed) and
  `DecDCTout(buf, n)` produces the next `n` words: whole 16x16 macroblocks (Cr, Cb, Y1..Y4 in the stream; 128
  words each at 16 bits per pixel, 192 at 24), dequantised with the default tables and the scale of the DC code
  (`dc * qt[0]`, `(ac * qt[k] * q + 4) >> 3`, clamped to 11 bits), an integer separable IDCT (12-bit cosines),
  then YCbCr→RGB with one chroma sample per 2x2 pixels, +128 and clamped (5 bits per channel at 16 bits).  The DMA
  callback (`DecDCToutCallback`) runs when the words are there; a `DecDCTout` issued from inside it is queued and
  decoded next, so the game's slice chain (one 16x224 column per call, `LoadImage` to the frame buffer at
  384/704,272) completes synchronously inside the first call.  `DecDCTBufSize`, `DecDCTGetEnv` / `PutEnv`
  (quantisation tables) are there too; `DecDCTinSync` / `outSync` return at once.
- **Options and tests.**  `--skip-movies` (default off) keeps the old skip: `StGetNext` reports a frame past the
  end at once and `moviePlayerTask` finishes.  `--play-movies` is accepted and does nothing.  The movies log with
  `-v` (stream start, end) and `-v -v` / `--trace-cd` (every sector).  The decoder was checked frame by frame
  against the disc's movies: every frame of a version-2 and a version-3 file parses to exactly its 280 macroblocks
  with the bitstream consumed to its end padding, and the decoded pictures (the opening planet, the evil pigs,
  Tombi's face) have the expected colours.  The XA audio sectors go to the SPU's CD input ("Audio" below).
- **Pace.**  The ring is fed 150 sectors per second with `CdlModeSpeed` (75 without): a double-speed drive
  reads 300 KB/s, which is 150 sectors, and the XA audio proves it (37.8 kHz stereo 4-bit is one sector in
  eight at 150/s).  Until the audio round the ring was fed 300 sectors per second (a KB/s and sectors/s mix-up),
  so every movie ran at twice its speed: the LOGO movie (1012 sectors) now lasts 6.7 s, the openings 27.6 s,
  and the standard 3600-frame run reaches its second movie at frame 1056 instead of 904, its AREA00 music at
  1472; the pad script still skips the opening with Start and walks right from 3200 (frame dumps before 590
  are unchanged, later ones moved with the movies).

Building `port2` needs a fresh `build/full` (`python3 tools/build_full.py`; `gen_port.provides()` refuses a stale one,
Open points 7). `moviePlayerTask` is one of the 13 functions of that fix: without its `notes/names_main0.csv` row it
counted as library code and the movies were never even started.

### Movie subtitles: `--subtitles` (`runtime/movie_subs.c`, port only, opt-in)

The 100 year old man's movie (`MOVIE/100_<B,F,G,I,H,S,P,W,D>.STR` on the PAL disc, `MOVIE/100US.STR` on the USA disc)
is the only spoken movie, and the console shows it without subtitles. Limited Run's Steam release burns subtitles into
its own re-encoded videos (`assets/videos/new_100_*.ogv`); the English one says "Kuma Pigs", which no text of the game
uses. `--subtitles` draws them separately, over the picture, in the same font (Luckiest Guy, embedded:
`third_party/fonts/luckiest_guy.inc`, Apache 2.0, rasterised with `third_party/stb/stb_truetype.h`).

- The cues (`runtime/movie_subs_text.inc`) were written from each disc's own voice track, with the game's names
  (Koma Pigs, cochons Koma, Koma-Schweine, maiali Koma, Koma Varkens, Cerdos Koma, Porcos Koma, Koma-grisarna,
  komagrisene). `100US.STR` uses the English cues. The Japanese disc has no entry (no subtitles there).
- A movie playing a dubbed voice (`--movie-audio`, the testing languages' `<key>_intro.wav`) takes the cues of
  `SUB_DUBS` by that key (`port_movie_audio_lang`, shims/psyq.c): Polish and Armenian, written from the dubs; a dub
  with no entry shows none rather than the disc's. Luckiest Guy has no Armenian letters: a cue with any is drawn in
  Noto Sans Armenian Black (`third_party/fonts/noto_armenian_black.inc`, OFL) at 1.2 x the size.
- `shims/psyq.c` tells the module which stream starts (`CdRead2` → `port_subs_stream(lba, skipped)`, matched by LBA
  to the `SUB_MOVIES` file through `port_cd_file_range`), which frame is handed out (`StGetNext` →
  `port_subs_frame`) and when it ends (`port_st_stop`). The cue is picked by `(frame - 1) / 15` seconds.
- `port_subs_overlay(pic_w, pic_h, ...)` renders the current cue as RGBA at the size of the movie picture on the
  window (font size = picture height / 23, black outline and shadow, white letters, lines centred), drawn by the soft
  window path (`runtime/sdl.c` `overlays_soft`) and the GL path (`shims/gpu_gl.c` `overlay_swap`), centred at the
  bottom of the picture, `port_subs_margin` above its edge. The wasm2c build gets it through
  `port_wasm_subs_overlay` (`wasm/rt_wasm.c`, `wasm/host_sdl.c`).
- The 32-bit builds link no libm (a missing `ceilf` becomes a stub that returns 0), so `movie_subs.c` gives
  stb_truetype its own `STBTT_ifloor`/`iceil`/`sqrt`/`pow`/`fmod`/`cos`/`acos`/`fabs`.
- Options: PC launcher quick option "Subtitles in movies" (off by default), Android Options toggle (off), Steam
  patcher "Subtitles in the movies" (ini `subtitles=`, on by default, as Limited Run always shows them).

### End credits card (`runtime/movie_subs.c` `port_endcard_*`, port only, always on)

The ending movie (`END_EU.STR` on the PAL discs, `END_US.STR` on the USA disc) scrolls the staff along the bottom
and closes on a still card, "Developed by: WHOOPEE CAMP Co., Ltd." on black, then fades out.  The port adds one more
card after it, the port's own credit ("Decompilation & PC / Android port" / "Alberto F. Senovilla"), drawn as that
last card is: the role small, the name below in bold, white on black, at the movie's 320-wide resolution and blurred
as the MDEC pictures are, in Comic Neue Bold (`third_party/fonts/comic_neue_bold.inc`, SIL OFL 1.1, close to the
credits' own lettering).  Sizes and places are measured on each disc's last card (`END_CARDS`: PAL caps 9 / 9.8 px,
USA smaller, 7.6 / 9 px), so the new card's lines sit where the old card's were.

- No movie file is changed and nothing is drawn over the movie: `StUnSetRing` (`shims/psyq.c`, called by
  `moviePlayerTask` when a movie ends) calls `port_endcard_hold`, which, only for the ending movie and only when it
  was not skipped (`MOVIE_SKIP_REQUEST`), writes the card into the displayed frame with `LoadImage` (so every renderer,
  the widescreen copy and the arm64 build get it) and runs the vblanks of 0.25 s black, 0.6 s fade in, 3.6 s shown,
  0.6 s fade out, 0.25 s black (5.3 s) before the game goes on.
- The Japanese disc's ending (`ENDING.STR`, Japanese credits) gets no card.  Limited Run's own videos (`--lrg-videos`)
  leave the ending on the disc's picture, so the card follows it there too.
- Test: `--movie 1200:20` plays the ending from the title (PAL and USA id 20); the card is at vblanks ~4360..4624 (PAL)
  and ~4961..5279 (USA).

### Limited Run's HD movies: `--lrg-videos DIR` (`runtime/lrg_video.c`, port only, opt-in)

Tomba! Special Edition (Steam) ships the movies re-encoded at 1920x1080, 30 fps, Theora in Ogg (`assets/videos`):
the whole 320x224 disc picture stretched over the full height and pillarboxed (columns 180..1737). `--lrg-videos DIR`
shows those in place of the disc's picture; the game still plays the disc's stream, so its timing, the XA sound and
the end of each movie are unchanged.

- `gpu.c` `present_window`: while one plays (`port_lrgv_active`), the display area is read out (`port_gpu_frame`)
  and `port_lrgv_present` gives a substitute RGB frame, the HD picture alone (1558x1080), shown by the backend's
  `present_rgb` (GL: linear filtering for such a frame) in its own shape over the whole height of the window, whatever
  the aspect option (`port_window_fit_w`, `runtime/sdl.c`).  Until 2026-12-31 the frame was a 4:3 one with black round
  the picture (1646x1234), so bands stayed above and below, and with `--aspect square` its 1234 lines went to a
  320-wide frame: a narrow strip (dimx, Steam forum).
- The HD frame shown is the one at the movie's time: the disc frame the game took last (`StGetNext`, 15 per second,
  tracked by `movie_subs.c`) plus the vblanks since; the decoder only goes forward.
- Which disc movie is which file: `LRG_MOVIES`. Left on the disc's picture: the ending (Limited Run's has the
  Japanese credits), LOGO, BUNMEI, and the 100 year old man in Dutch, Swedish and Danish (no Limited Run version;
  `--subtitles` still applies to those). Limited Run's durations match the disc's within 0.2 s (checked: intro,
  100 year old man, MCC, BUNMEI2, SORA1).
- The English 100 year old man movie burns in "...stolen by the KUMA PIGS". In its frames 493..578 (`LRG_FIXES`)
  both lines are taken out (the white letters plus their outline and shadow, filled from LRG's own picture
  round the hole by a normalised blur) and drawn again with "Koma" by `movie_subs.c` `port_subs_draw_lrg_line`: the same
  font at 48 px em, a 3 px outline and a hard shadow drawn out 7 px below right, as measured on Limited Run's frame.
  Limited Run's files are never written. The hole, the pixels it is filled from and the new lines (as an alpha layer)
  are made once; each frame only fills the hole on a 4x4 grid (3 ms a frame on the PC build; doing it all each frame
  took 80 ms and the movie ran at about 10 fps on the user's PC).
- `--fix-lrg-video IN.ogv OUT.ogv` (not in the wasm2c build): a fixed copy for the Steam patcher. The Theora stream is
  decoded, the rows of the hole in `LRG_FIXES`' frames go through the same fix in RGB and back to YUV (only the 2x2
  blocks that changed), every frame is encoded again (libtheora's encoder, quality 56, fastest speed level; the
  English 100 movie: 937 frames in 36 s on the cloud container, 27.7 MB, PSNR 41 dB against Limited Run's) and the
  other streams (the Vorbis sound) are copied page by page (the decoded sound is identical). Prints `progress N/100`.
  `--lrg-fixed DIR`: a copy there is played as it is, in place of `--lrg-videos`' file. `--lrg-no-fix`: no fix at run
  time (the Steam hook: the patcher's copy, or Limited Run's movie as it is).
- libtheora + libogg (`third_party/theora`, `third_party/ogg`, BSD-3): the decoder in every build (CMake `port2chd`,
  `wasm/build.py`), the encoder in the CMake builds only (`--fix-lrg-video`); no libm needed.
- Options: the PC launcher's quick option "HD movies (Steam)" (shown when a Steam install is found, off by default);
  the Steam hook always passes `<game>\assets\videos`.

### Audio (`shims/sound.c`): the SPU, libsnd on the console's tick, XA

Round 3 of the port rewrite.  `sound.c` is a software SPU plus a re-implementation of the libsnd layer the game
calls, written against the matched libsnd/libspu C in `src/` and the SPU documentation; nothing of the
library's asm-only parts is interpreted.

- **Tick model.**  `SoundInit` calls `SsSetTickMode(SS_TICK60)`: on a PAL console libsnd then drives
  `SsSeqCalledTbyT` from a root-counter interrupt at exactly 60 Hz (0x204CC0 / 60 = 35280 counts at 4.2336 MHz,
  called every second interrupt; VSync only on NTSC), not from the 50 Hz vblank.  `_SsInitSoundSeq` turns a
  SEQ's tempo into `bpm = round(60e6 / tempo)` and a per-tick step `round(resolution * bpm * 10 / 3600)` in
  tenths of a MIDI tick (`_SsReadDeltaValue` scales every delta by 10), and `_SsSeqPlay` subtracts the step from
  the running delta once per tick, running the events whose time falls inside the tick.  The port does exactly
  that: the sequencer ticks every 735 samples of audio time, the step and the two roundings are libsnd's, so the
  tempo *and its rounding* are the console's (S_AR000: 87 bpm, step 116 = exact; S_TITLE: 115 bpm, step 153 =
  918 MIDI ticks/s where the nominal tempo says 920; all 36 SEQs are within 0.3 % of nominal, as on the console).
  Checked by a Python model of `_SsSeqPlay` over `S_AR000.SEQ`: the 1203 note-on events of the standard run land
  on the same 60 Hz tick as the model, and every note-on in a `-v -v` log (`... at sample N`) is on a 735-sample
  boundary.  NRPN loops (CC99 = 20 / 30 with the CC6 count, 127 = forever), the end-of-track `l_count`, the
  tempo meta event (`_SsSndTempo`'s truncation) and `SsSetReservedVoice` (the sequencer allocates below it,
  `_SsVmAlloc`'s priority rule) follow the library.
- **Gain.**  Voice volume is `_SsVmKeyOn` / `_SsVmKeyOnNow`'s: velocity x CC7 / 127, through the VAB master,
  program and tone volumes (`/ 16129` steps), the sequence volume, the tone / program / channel pans
  (`SsSetMono` folds them), then **squared** (`chL * chL / 16383`), and re-derived for the sounding notes when
  `SsSeqSetVol` changes (the game's fades).  `SsSetMVol(100, 100)` is the SPU main volume `0x81 * 100`
  (`SpuSetCommonAttr` is native: main and CD volumes), effects (`SsUtKeyOnV`) take the larger of their two
  volumes and the pan from their ratio as `SsUtKeyOnV` does.  The earlier mixer applied every volume linearly,
  so quiet notes were far too loud.
- **SPU.**  ADPCM (filters 0-4, shift > 12 read as 9, the loop-start / loop-end / repeat flags; the decoder is
  bit-identical to a plain Python decode of 2000 blocks of SND0000's bank), the ADSR with the hardware's step /
  shift / exponential rules, pitch 0x1000 = 44.1 kHz (clamped at 0x3FFF), key-off = release, no halving of the
  mix (the hardware sums and clamps), the main volume on the whole mix.  **Reverb** is the SPU's own algorithm
  (same-side / cross reflections, the four combs, the two all-pass stages, at 22.05 kHz on a work buffer of the
  mode's size), with Sony's ten preset register sets as `SpuSetReverbModeParam` loads them (the table is read
  out of MAIN0's libspu data; the ECHO / DELAY delay and feedback rewrites included), `SpuSetReverbDepth` as the
  output volume, `SpuSetReverbVoice` / `SpuSetReverb` as the game calls them (`setReverbMode`: voices 0-15 on,
  16-23 off, mode per area).  No noise generator or pitch modulation (the banks do not use them).
- **Clock, two modes.**  With an audio device (`--window`, `runtime/sdl.c`) the device's callback *pulls* the mixer
  (`port_sound_pull`): audio time is what the device consumes, nothing is produced from the wall clock, nothing
  is queued, dropped or skipped, and a slow or stalled game thread cannot change the tempo (the music keeps
  playing through a stall, as the console's interrupt-driven sequencer does).  The game thread's calls into the
  mixer (`SsSeq*`, `SsUt*`, `SpuSetKey`, the transfer, XA sectors) hold the device lock (`port_audio_lock` =
  `SDL_LockAudioDevice`), so they never run concurrently with the callback.  Without a device (headless,
  `--dump-audio`, a device that failed to open) `port_sound_vblank` mixes 44100/hz samples per vblank: the dump
  of the standard run is byte-identical run to run.  Tested under SDL's dummy audio driver with `--stall 500:600`:
  the device keeps consuming 44100 samples/s through the stall and the run ends normally.
- **XA audio of the movies.**  The `St*` ring (`psyq.c`) hands every Mode 2 Form 2 audio sector it reads to
  `port_sound_xa_sector` (honouring `CdlSetfilter` when `CdlModeSF` is set; `CdlMute` / `CdlDemute` mute the CD
  input), which decodes the CD-XA ADPCM (18 groups of 8 units of 28 4-bit samples per sector, the four filters,
  stereo as alternating units; bit-identical to `tools/audio.py`'s decoder, itself identical to ffmpeg's, over the
  126 audio sectors of LOGO.STR) into a FIFO at the stream's rate (37.8 kHz stereo here, 18.9 kHz / mono
  accepted, 8-bit not).  The mixer resamples it to 44.1 kHz linearly through the CD volume.  Playback starts
  once two sectors are queued and the FIFO is consumed at exactly the sector pace (2016 frames per audio sector,
  one sector in eight at 150 sectors/s), so the audio stays with the pictures; a FIFO that runs dry (a stalled
  ring) goes silent and re-primes.  The standard run plays 208 XA sectors with 0 underruns; `-v` reports the
  count at exit and each underrun with its frame.
- **What to look for in a Windows log.**  `[port2] window ... audio 44.1 kHz (device pulls the mixer)`: the
  device opened and the music is on the device's clock; `no audio device: ...` means the mixer runs per vblank
  and there is no sound.  The fps line's `N audio samples/s` is now what the device consumed in that second
  (44032 / 45056, 1024-frame blocks) and must stay near 44100 whatever `vblank/s` does; a value that keeps
  rising or falling with the vblank rate would mean the device callback is not the one producing audio.  Music
  that plays too fast is impossible from the pacing side now: the only remaining way is the device opening at
  a sample rate SDL did not convert (`SDL_OpenAudioDevice` is called with no allowed changes, so SDL resamples).
  The earlier symptom ("music speeds up" on a slow machine) came from the vblank-driven production: the mixer
  produced `(now - epoch) * 44100 / 1e6 - done` samples from the wall clock, and anything that made the wall
  clock jump (the 64-bit overflow in `port_time_us`, or a stall longer than the re-anchor window) produced a
  burst that the quarter-second ring dropped while the sequencer had already advanced through it, i.e. the
  music jumped ahead.  `[port] sound: XA underrun at sample N (frame F)` lines during a movie say the ring fell
  behind the device; `2 stub calls (1 distinct) ... FUN_800635e8` (SetFogNear) is the normal stub line now.

### Remastered music: `--music-pak ost.pak` (`shims/sound_remaster.inc`)

Tomba! Special Edition on Steam (Limited Run Games) ships a remastered soundtrack, `assets/ost.pak`: a zip of 49
WAVs, 16-bit stereo 48 kHz (docs/STEAM.md section 7, "Remastered music"). `--music-pak PATH` plays those songs in
place of the game's music sequences; without it (the default) nothing changes. The file is read from the player's
own install, never copied; the repository has only the table of which song is which (36 rows: a hash, a file name,
two loop points), made by `tools/remaster_music.py`.

- **Which song.** `SsSeqOpen` hashes the sequence's first 256 bytes (FNV-1a); the 36 `SOUND/S_*.SEQ` files are the
  same on the PAL, USA and Rev 0 discs (checked 2026-12-10). A sequence with a song is not played on the SPU voices:
  its song plays instead. The game still decides everything else, so the music changes exactly where the console's
  does (the purified mansion's 1000 year old man room has the hut's song, and leaving it starts the mansion's again,
  checked headless; Limited Run's emulator keeps the room's song there, a Steam forum report). Sound effects, the
  movies' XA audio, the 7 s jingle of the options files and the logo's two notes stay the SPU's.
- **Loops.** A song loops where its sequence loops (NRPN 20 / 30), in the WAV's frames: 25 WAVs are exactly the
  sequence's length up to its loop end, so the loop start is the sequence's; the others loop whole, with the start
  scaled by the tempo, or (The Mermaid's Singing Rock) at the frame where the WAV's own audio repeats. A sequence
  without a loop (Leaf Slider) plays its song once and then ends (`SsIsEos`). `tools/remaster_music.py` says which
  is which.
- **Volume.** The sequence volume (`SsSeqSetVol`: the area volumes and every fade) enters squared, as libsnd's voice
  gain does, then the main volume (`SsSetMVol`); mono mode mixes the two channels. `REMASTER_GAIN` 2.8 brings the
  songs to the loudness of the SPU's rendering of the same sequences (median of 11 areas, 2026-12-10).
- **Mixing.** Resampled 48 kHz to the device's rate (linear), added after the voices, the CD input and the reverb (the
  songs have their own), inside the same sample clock as the sequencer, so `--dump-audio` stays deterministic: the
  i386 and wasm2c builds wrote identical dumps (a new game, 12000 frames, the Village song looping five times).
- **Loading.** On `SsSeqOpen` the zip's entry is inflated with miniz (the copy libchdr ships) and decoded outside
  the audio lock; the last three songs stay in memory (a room change often goes back to the song it left).

Where it is offered: on Steam, Limited Run's own music switch in its Options menu, which the patcher's hook follows
(docs/STEAM.md section 7), and the PC launcher's quick option "Remastered music (Steam)", shown when a Steam install with `assets/ost.pak` is found
(next to the selected `.car`, or through Steam's library list). Not on Android yet.

### Running without the disc image: `data/` (`tools/extract_data.py`, `--data`)

**Why.** The port read everything (overlays, areas, sprites, music, the STR movies) by LBA straight from the
disc image: `CdRead` and the `St*` ring call `port_cd_read_sectors(lba, ...)`, which seeks in the `.bin`. The
game never reads the ISO9660 directory (it seeks to the `(LBA, size)` pairs of its own file table,
`tools/cdfiles.py`, `notes/cdfiles.md`), so the image had to be present at every run. Like other native PSX
ports, the player now extracts their own disc **once** into a `data/` folder and the executable reads files
from it; the image is only needed for that extraction (and `--disc` keeps working for tests).

**Extraction.** `python3 tools/extract_data.py <disc.bin|.cue|.iso> <data_dir>` (7 s for the PAL disc on
Linux; importable: `extract(image, out_dir, progress)`, `manifest_sha1(out_dir)`, `read_manifest`, and
`--check <data_dir>` verifies a folder) walks the ISO9660 directory of a raw (2352) or cooked (2048) image and
writes:

- every file at `data/<path>` (`AREA00/X000.BIN`, `EXE/MAIN0.EXE`, `SYSTEM/O0PTSUB0.BIN`, ...): Form 1 files
  as plain 2048-byte user data with their exact size (the tail padding of the last sector is zeros on the disc,
  checked for every file; the runtime zero-fills past the end), so `data/` is the same dump `tools/isoext.py`
  makes except for the movies;
- the files holding Mode 2 Form 2 sectors, `MOVIE/*.STR` (interleaved MDEC video and XA audio: 585 audio
  sectors in 4680 for the 100_x logos), as **raw 2352-byte sectors**, detected by the submode of every sector
  (and by the `.STR`/`.XA` extension), so the subheaders the ring skips audio by and the audio itself survive;
- the 256 sectors no directory entry covers (the system area and PVD at 0..22, the path tables and directories
  between files, the gap after `ZZZ/DUMMY.DAT`) as raw blobs `data/_disc/<lba>.raw`, so every one of the
  209341 sectors has an answer;
- `data/manifest.txt`: `tombi-data 1`, `sectors <n>`, `main0_sha1 <sha1 of EXE/MAIN0.EXE>`, `source <image>`,
  then one `file <lba> <sectors> <stored sector bytes 2048|2352> <file bytes> <path>` line per entry, sorted by
  LBA (2315 entries: 2287 files + 28 blobs).

The standard 3600-frame run traced with `--trace-cd` reads 2699 sectors, all inside directory entries except
the port's own PVD self-check (sector 16, in the first blob); the 1119 entries of MAIN0's file table all lie
inside files too, so no further "extra range" was needed beyond the gaps. `data/` is 443 MB (the image is
470 MB) and is gitignored.

**Runtime** (`shims/psyq.c`, "the data/ folder"). `port_cd_open_data(dir)` parses the manifest into an array
of ranges `{lba, sectors, stored, bytes, path}` and logs `[port] data: <dir> (<n> files, from manifest; <sectors>
sectors, MAIN0 sha1 <8 hex>)` (plus a note when the sha1 is not SCES-01331's). `port_cd_read_sectors(lba, count,
dst, bytes)` then maps every sector through a binary search over the ranges and reads the file at the
sector's offset: a 2352-stored range at `+24` for a 2048-byte read and `+12` for a 2340-byte raw read, exactly
as the image path does; a 2048-stored range at `sector * 2048`, and a raw read of such a sector is synthesised
(zero header and subheader, the data at `+12`, zeros after), which the ring takes as a Form 1 video sector as it
would from the disc. A sector past the end of its file or outside every range reads as zeros, with one log
line per request. `cd_raw` is set in data mode, so the `St*` ring asks for raw sectors and skips XA audio by
submode as with a raw image. Up to 8 files stay open (the game alternates between an area, the load lists and
a movie); the same code path serves `CdRead` and the ring. `cd_sector_count` comes from the manifest, so the
Setloc-outside-the-disc check is unchanged.

**Options.** `--data DIR` selects the folder (a missing `manifest.txt` is fatal with the hint to run
`extract_data.py`); `--disc IMAGE` reads the image as before. With neither, the port tries `data/manifest.txt`
in the current folder, then `data/` next to the executable (from `argv[0]`), then the old default
`game/disc/Tombi.bin`. The memory card goes next to the data folder (its parent: the exe's folder or the cwd)
when there is no `--save-dir` and no disc. Usage line: `tombi2 [--data DIR | --disc Tombi.bin|.cue|.iso] ...`.

**Verification.** Extracted from `game/disc/Tombi.bin`, the standard test
`--headless --frames 3600 --pad-script 1000:start,1300:cross:3x45/30,3200:right:400 --dump-frames DIR` run with
`--data data` and no `--disc` reaches the title, plays both movies, and walks in AREA00; its 360 dumped frames
are byte-identical to the `--disc` run's, and so are the 360 of the `--skip-movies` runs. The data run takes
the same 29 s as the disc run (headless).

**Launcher.** When the player picks a disc, the sha1 check of MAIN0.EXE runs as before and then, when
`data/` next to the launcher has no complete extraction for that MAIN0 (`manifest_sha1(data_dir) != sha`: none,
interrupted, or made from another disc), the extraction runs in the background with the status line showing
`Extracting the disc into <dir>... NN% (<file>)` (Play is disabled meanwhile). Play then runs
`tombi2.exe --data <dir> ...`; the disc field is optional once `data/` is valid (the status says so at start),
and `--disc` is used only while it is not. Strings in es/en/fr/de/it/pt. An interrupted extraction resumes
(files already present with the right size are not rewritten; each file is written to `.part` and renamed).

**CI.** `port2-exe.yml` extracts `data/` from the owner's disc on the Linux job (`extract_data.py`, then
`--check`, the manifest's sha1 and a `cmp` of MAIN0 and X000 against the ISO dump) and hands the Windows
smoke test a sample folder (manifest, MAIN0.EXE, the PVD blob: nothing beyond what the exe already embeds and
the ISO descriptors) to run `tombi2.exe --headless --data` on, plus `--data nonexistent` for the fatal
message. The full data path is exercised by the Linux test above, not in CI (the CI binary is a Windows build).

### Text patches in `data/` (`tools/data_patch.py`, launcher *Text patch*)

The launcher's *Play* tab has a *Text patch* checkbox and a `*.tombipatch.json` file (tombi-text "Generar parche",
`tools/text_patch.py`); the bundled `patches/es_mejorada.tombipatch.json` (improved Spanish, copied next to
tombi-port.exe on its first run) is the default file, off by default. On Play, with `data/` ready,
`data_patch.apply` makes `data/` match the setting:

* the originals of every file it touches (the WFMs and overlays the patch re-encodes, `EXE/MAIN1..8.EXE`,
  `manifest.txt`) are copied to `data/.orig/` first, with `state.json` (patch path, sha1, title); switching the
  patch off, choosing another one, or a re-extraction puts them back (`restore`). The same patch twice is a no-op;
* the patch is re-encoded from the pristine `data/` files (`text_core.Project` over the folder, the same code as
  `text_patch.py apply --files-out`: the WFMs it writes are byte-identical);
* checks: `data/` must be the PAL disc (MAIN0.EXE sha1 of the manifest), and the sha1 of the patch's original image
  is compared with the disc image named in the launcher when that is a `.bin`/`.iso` (hashed once, cached in
  `tombi-port.json`; not for a `.chd`, whose whole track would take minutes: then only MAIN0 is checked, and the
  status line says which);
* sizes: `manifest.txt` gets each patched file's new byte size (`cd_data_read_sector` reads a 2048-byte file up to
  the manifest size and zero-fills the rest of the sector). A file that still fits in its sectors keeps its LBA (the
  game reads whole sectors); the size entries of the file tables in `EXE/MAIN1..8.EXE` are updated too. A file that
  needs more sectors than the disc gave it (es_mejorada: `AREA02/MFNT020S.WFM` 32 -> 33, `AREA10/MFNT100S.WFM`,
  `AREA18/MFNT180S.WFM`, `AREA19/MFNT020S.WFM`) gets a new LBA after the last disc sector (a second manifest entry;
  `sectors` grows) and the tables of `EXE/MAIN1..8.EXE` point there: `--lang N` takes MAINn's file table from
  `data/` (`runtime/lang.c`). MAIN0's table is compiled into the port, so a grown file listed in MAIN0's table would
  still be read with its old sector count (`--lang 0`): that is reported as a warning (none of es_mejorada's are).
  `MAIN0.EXE` itself is never touched (it is the alignment base of `--lang`).

Command line: `python3 tools/data_patch.py apply data PATCH.tombipatch.json [--disc Tombi.bin]`, `restore data`,
`status data`. **Verified** on the real disc: apply / re-apply / off / CHD disc in the launcher's `sync_patch` (Tk stubbed),
`restore` gives a `data/` identical to the extraction (`diff -r`), `extract_data.py --check` passes on the patched
folder, and the standard test (`--data --lang 5`, 3600 frames) shows the patched AREA00 dialogue; the moved files
(AREA02/10/18/19) were not reached in a run.

### Free-form event titles (`spawnEventTitle`, `port_title_layout` in `shims/psyq.c`)

On the console an event title (the flying letter tiles, CFNT999 text N) gets one tile per record of its layout list
(`u8 0, s8 col, s8 row, u8 flags` in the overlays, `tools/title_layout.py`), and the "completed" banner (CFNT999 #0)
is made from two tables of the executable (K glyph ids and K positions). The lists are fixed-size overlay data, so a
translation could never be longer than the original title, and every per-area copy of a list must match it. The port
lays the tiles out itself (PORT2 block of `src/spawnEventTitle.c`; the objects, their fields, animation and timing are
the original's, the original loops are not reached):

* **Title:** the letters of the text. A title longer than its list carries a *layout tail* after its letters
  (written by `tools/text_core.py` for every edited title: `0xFFF1`, then one word per letter after the first: the
  spaces before it, `0x100` = line break; `wfm_py.title_tail` / `split_title_tail`, and `words_to_text` reads it back
  as spaces and `{NL}`). The console takes one letter per record of its list and never reads past them, so the tail
  costs it nothing. Lines are centred, a letter 20 px, a space 10 px, lines 28 px apart going up from the origin; a
  line wider than 310 px (the widest original line, *Fruta deliciosa*) wraps at its last space. A title without a tail (the disc's own) keeps its list,
  minus the hidden records (row >= 40: the surplus of a shorter title, which are no letters).
* **Banner** (`completed = 1`): CFNT999 #0 when it carries a tail, else the executable's table (`port_title_e0/ec` of
  the loaded MAINn, `runtime/lang.c`) without its hidden entries (y = 400); always one baseline (y 0), centred. As many
  tiles as the longer of title and banner: a tile with no title letter is the original's padding tile (type 2, starts
  at the origin), one with no banner letter leaves the screen. Fixed by this: MAIN0's code padded the banner to only 6
  tiles (`cnt < 6`, K of English), so with the Spanish table (K 11) `¡SUPERADO!` lost its last letters after every
  short title (`¡SUPERAD` after *¡Sonríe!*, `¡SUPERADO` after *Llorica*), and the tiles that came from the hidden row
  40 had not settled when their glide ended (`D`/`O` a few px low). *Pantalón de Charles* drew `Pantalon deCha`: not
  retail data, as this said until 2026-12-23, but `--lang` taking the English list ("Languages" below, step 2).
* Widescreen: the tiles still start past the wide frame's edge (`port_ws_cull + 160`), as before.
* `--title FRAME:ID:done` (debug) spawns the title as `setEventComplete` does (title, then the banner);
  `-v` logs `event title: N letters (free-form), banner K letters, T tiles`.

The text tools: a patch with `"freeTitles": true` (es_mejorada) may have titles longer than their lists
(`Project.free_titles`): `check_text_patch.py` lists them as *console ISO* warnings (the console's lists and banner
tables get the first letters of the text, laid out as the text says; the port shows the whole text). Without the flag
the old limits stay errors. The title list copies are matched one list per place (`title_layout.copies`: two titles of
the same length could both claim one subset list, AREA00/X500.BIN #86 / #107), and every copy of an edited title is
rewritten even when the I?NFO list already had the spacing (X500's *El adivino rojo* is on two lines).
Verified headless (AREA02 s0, whose I0NFO table has every event): scratchpad `event_titles_fixed.png`.

### CHD images (`tools/chd.py`)

The launcher and `extract_data.py` also take a MAME CHD (v5) CD image: `chd.ChdFile` decompresses track 1 on the fly
as a stream of 2352-byte (or 2048 for MODE1 / MODE2_FORM1 tracks) sectors, so the ISO9660 reader and the extraction
are unchanged. Codecs: `cdlz` (LZMA + deflate subcode), `cdzl` (deflate), `cdfl` (FLAC, a small pure-Python frame
decoder), `zlib`/`lzma`/uncompressed hunks, self-referencing hunks; sectors whose ECC chdman dropped get it
regenerated (Mode 2 Form 1 over a zeroed header); every hunk and the map are CRC-checked. Parent (delta) CHDs and
pre-v5 files are refused with a message (convert with `chdman copy` / `chdman extractcd`). The port binary itself
reads only `.bin`/`.iso`: a `.chd` always goes through `data/`. `python3 tools/chd.py info|tobin X.chd [OUT.bin]`.
**Verified**: chdman 0.264 `createcd` of `game/disc/Tombi.bin` (default codecs: 25937 cdlz + 231 cdzl hunks, no
cdfl chosen) extracts to a `data/` identical to the `.bin` extraction (same manifest, `diff -r`; 2 min in Python);
synthetic 1000-sector images (Mode 1 with valid ECC, sine "audio", random, zeros) through chdman with `-c cdzl`,
`cdlz`, `cdfl` and the default mix convert back byte-identical (`tobin`), which covers the FLAC decoder and the ECC
regeneration.

### Languages: `--lang N` (`port2/runtime/lang.c`)

**One disc, nine languages.** Both PAL discs carry the nine `MAIN0..8` executables and every language's data; only
the boot menu differs (SCES-01331: EN ES PT SV DA; SCES-01330: EN FR DE IT NL). The port has no boot menu: it starts the
MAINn you choose, so a single image of either disc plays all nine languages.

**The disc.** `SCES_013.31` is a language menu that boots one of `EXE/MAIN0.EXE` (English), `MAIN5` (Español),
`MAIN6` (Português), `MAIN7` (Svenska), `MAIN8` (Dansk). `MAIN1..4` (Français, Deutsch, Italiano, Nederlands) are on
the disc too, not in its menu: `--lang 1..4` plays them, and both launchers list all nine. The other PAL disc,
SCES-01330 ("Language set 1", boot menu EN/FR/DE/IT/NL), is byte-identical to SCES-01331 of the same revision except
SYSTEM.CNF and the boot file name (checked on Rev.1, 2026-11-04), so the port needs no second disc for those
languages, and an SCES-01330 Rev.1 image is accepted like an SCES-01331 one (same MAIN0.EXE sha1). The July 1998
**Rev.0** of either serial (MAIN0.EXE sha1 `118459ce...`, md5 `3edd55b0...`) is another build: 793 of its files differ
from Rev.1 (every area overlay by 68-108 bytes, the I*NFO* and SYSTEM overlays, the load lists, the H/I/W/D/P/B texts),
so the Rev.1 port does not run it. Rev.0 is its own version target (`-DPORT_VERSION=rev0`, docs/REV0.md, 2026-12-09:
plays headless on PC, i386 and wasm2c; the language overlays and text patches are still off there). The PC
launcher, tools/extract_data.py and the Android app still recognise a Rev.0 disc by that sha1 and refuse it (`s.rev0`,
`disc_rev0`) until they ship the Rev.0 build. The panel's own chrome (tab names, planks, labels) is in the
language of the game: English and Spanish at each `T("English", "Espa\xF1ol")` call site, the other seven from
`port2/runtime/panel_lang.inc`, generated by `tools/panel_lang.py` (one row per pair; `--check` matches the rows to
the sources); the names it shows come from that language's `D<n>SPSUB*` files.  "Who" gives an event's character only
in English and Spanish (`panel_givers.h`); the other languages show the hint instead.  A plank label wider than its
plank (a long word on the 3DS's 320 px panel) is drawn in the 8 px font, never cut. Every MAINn is the same program linked once with that language's data, so its code
and data move: MAIN5 is linked 0x18 bytes earlier from `0x8004D824` on (its `printInfoMessage` is 24 bytes
shorter) and 0x28 bytes later after its event-title tables (`0x80080330..`, 0x40 bytes bigger); its overlays
(`X5NN`, `O5PTSUB0`, `D5SPSUB*`, `I5NFO*`, `G5OVER`) are linked at `0x800E8050` instead of `0x800E8028` (the
region starts 8-aligned after MAINn's bss: +0x30 for MAIN6/8, +0x10 for MAIN7). Each MAINn carries its own file
table of 1119 entries (`notes/cdfiles.md`; the same order, 112 entries differ: the `LDn*` lists, the overlays, the
MFNT/CFNT text files, the `100_n` movie), MAIN5's 0x18 bytes earlier. The overlays' code is byte-identical modulo
the relink; their data differs only where text lives: title layout lists (`+0x40` in `X500`), menu strings
(`O5PTSUB0` +68 bytes), item and event names (`D5SPSUB3` +2.5 KB), the memory card screen (`D5SPSUB2`).
`tools/cdfiles.py dump` shows the tables; the alignment that found the rest is what the port computes at run time.

**What the port does.** The generated code is MAIN0's and names every datum by a MAIN0 / X0 offset
(`port_main0_image + off`, `port_x000_image + off`), so the port keeps that layout and brings the language in as
data (`port_lang_init`, `port_lang_overlay_loaded`):

1. `EXE/MAIN0.EXE` and `EXE/MAINn.EXE` are read by name (`port_cd_read_named`: the `data/` copy or the ISO9660
   directory of the image) and aligned: a monotonic map of 32-byte windows that match on the high halves of their
   words (so relinked pointers and immediates still match; a small number must match whole), anchored on windows
   with some information, confirmed over 256 bytes (64 when the delta is one the first of the two passes found),
   extended backwards over the pointer tables that cannot anchor. What does not match is a gap. Every word of
   MAIN0's data region whose MAINn version differs by more than the relink is replaced in the port's image: the
   file table (so every later read, the movies among them, is the language's), the message box sizes, the event
   title tables and lists. Pointers are translated back to MAIN0 addresses through the map, then made native as
   the overlay relocator does. A gap of the same size on both sides is copied in place; a gap that changed size is
   copied up to its first pointer and only when nothing points into it (the menu strings of `O?PTSUB0`, read at
   fixed offsets); otherwise MAIN0's bytes stay and the language's go to a "spill" that translated pointers reach
   (the title layout lists, reached through the per-event pointer table).
2. Every overlay read into the overlay region is composed over its MAIN0 twin (read with MAIN0's table entry of
   the same file id: the twin's code, needed by the dispatch signatures and the relocator's code ranges, and its
   data layout) with the language's data words copied in at the aligned offsets, the same gap rules, a spill per
   load (ring of 4). Load lists (`LDn*`) are relocated with the same translation. A word that is the same in
   both images is left alone, except a pointer into a gap that changed size (`same_word_moved`): the two are linked
   at different bases, so equal pointers can name different items (`La Torre de flores` took the places of `The
   Flower Tower`'s letters).  A round word (`0x80080000`, the end entry of an animation script: end flag, 8 frames) is
   no pointer unless the word before it is one (`round_constant`): taken for one, 416 scripts per language lost their
   end and lasted up to 16383 frames (0.9.15c to 0.9.18, every language but English).
3. Two things the C reads at fixed addresses changed size or value per language and get explicit handling under
   `#ifdef PORT2`: `printInfoMessage`'s box width constants (`port_lang_box_pad`, the `addiu` constants of each
   MAINn: 0x60/0x58/0x78 in MAIN0, 0x48/0x58/0x58 in MAIN5) and `spawnEventTitle`'s tile tables
   (`D_800804E0` / `D_800804EC`: 6 entries in MAIN0, 11 in MAIN5, 9 in MAIN6, 5 in MAIN7, found in MAINn after the
   anchor `00 00 B4 00 00 00 00 00`; the language's lists index up to their own count).

The log says what was done: `language 5 (Espanol): EXE/MAIN5.EXE aligned with MAIN0.EXE (50 chunks, 51 gaps, ...)`
and, per overlay, `file 338 composed over its MAIN0 twin (343952 vs 343888 bytes: ...)`; `-v` lists the gaps, `-v -v`
the translated pointers. `PORT_LANG_ONLY_LINKS=1` replaces the file table only and `PORT_LANG_RAW_OVL=1` leaves
the overlays as read, for diagnosis.

**Verified** (standard test, `--data data --lang N`, 3600 frames, no new stub, no fault): Spanish title
(`PULSA [START] o BOTÓN`, `JUEGO NUEVO`), AREA00 dialogue (`Eh, tú, ¡el del pelo rosa!` ...), the event title
`Anciano sabio centenario` on two lines with its fly-away, AP 0, walking; Português, Svenska, Dansk: title,
dialogue, event title and walking too. `--lang 0` is byte-identical (every dumped frame) to a run without the
option. The launcher offers the five languages of the boot menu (`Idioma del juego`, default from its own UI
language) and passes `--lang`.

**Limits.** A datum that changed size, is pointed to and is also read at a fixed offset shows MAIN0's version
(none found in what was tested). A chunk matched at a wrong delta would copy wrong words; the window rules were
tuned on the nine executables and the AREA00 overlays, other areas and the sub-screens (`D?SPSUB*`, `I?NFO*`)
have only been composed, not played through. Nothing of the alignment is stored: it is recomputed from the
player's own files at every start (about 0.2 s) and at every overlay load.

#### Text that lives inside an overlay: the item menu crash, the title menu, `port_lang_item`

The first real-Windows runs of `--lang 5` crashed on the item sub-screen (`D0SPSUB3_func_800ED7BC+0x31d`, a
write through a garbage pointer, 70 frames after the overlay load) and showed the title's third entry as
`JUEGO    OPCI`. Both are text inside an overlay read through a **fixed address**, which the composition above
cannot move:

- **The item-message bank.** `D0SPSUB3` carries a WFM3 message bank at `0x800EF600` (`D_1F8003A0 = D_800EF600`
  in `subScreenInitMenu`): a header, an offset table, the texts as u16 glyph codes, the glyph images. The
  Spanish bank is longer, so the alignment put its extra bytes in gaps and the composed image held MAIN0's
  bytes less those gaps with the language's offsets copied in: `subScreenOpenMessage` then read a script from
  the wrong place, `func_800ED7BC` wrote glyph records with its garbage (the write fault), `drawMessageBox` drew
  a box the size of the screen and the glyph buffer zeroed the overlay region (`no native code in (none)`).
  Headless it was the "EEEEE" box of frame 3817 below. A WFM3 bank is now copied **whole** at MAIN0's offset
  (`named_blobs`: the header carries no length, `port_wfm3_len` ends the bank at its last text or glyph image;
  the bytes it grows into must be a gap of the twin, never a matched chunk).
- **The relocator and glyph codes.** Independently of `--lang`, `port_relocate_overlay` turned the bank's text
  into garbage in every language: a pair of glyph codes `0x8008 0x8004` ("th") is the aligned RAM address
  `0x80088004`, so the English box read `Can't use-thiS he8e4`. The relocator (and lang.c's spill / `Bn`
  relocation) skip the words of a WFM3 bank.
- **A C-named table that changed size.** `TITLE_MENU_GLYPHS` (O0PTSUB0, the -3-ended glyph list of the title
  carousel) is 80 bytes in MAIN0 and 96 in MAIN5: copied in place up to MAIN0's size it lost `OPCIONES`' tail.
  Every map now keeps `Bn`, a copy of the language's image with its pointer words made native, and
  `port_lang_item(name)` answers with the item's `Bn` copy when its language version changed size (the gap it
  sits in, or an item that crosses a changed gap before the next pointer target); `port/fixes.txt` adds the
  call to `titleDrawMenuCarousel`. The same `Bn` rule serves pointers: a pointer into a chunk whose item
  crosses a changed-size gap resolves into `Bn` instead of the live image (`item_spills`), so a self-relative
  table reached by pointer is whole. The overlay map ring is keyed by file id: a reload of the same overlay
  reuses its map, spill and `Bn`, so pointers the game kept from the first load stay valid.

**The pause menu** (`drawPauseMenu`, Start in gameplay) read MAIN0's entry lists (`D_8008037c` .. `D_800803dc`,
`{x, y, glyph string}`, 0xFF-ended strings, -1-ended lists) and MAINn's glyph UV table (`D_80080300`, copied in
place as a same-size chunk) over MAINn's font page: `--lang 5` showed `MSmja` / `Aodl CSea` / `GiSU CSea` (English
glyph indices drawn with the Spanish UVs). The lists sit in a gap that changed size (148 bytes in MAIN0, 172 in
MAIN5) and move by different amounts inside it, so `port_lang_item`'s "same offset from the gap's head" picked
the wrong bytes. `port_lang_item` now first asks the code (`code_xref`): a `lui` + `addiu`/load pair of MAIN0
that forms the item's address, at instructions inside matched chunks, read back at the same instructions of
MAINn, gives the language's address of the item (Bn); the old rule stays the fallback. `port/fixes.txt` routes
the four lists and the UV table through it. `PAUSA / SALIR / CARGAR` (5), `PAUSA / SAIR / CARREGAR` (6),
`PAUS / AVBRYT / HäMTA` (7), `PAUSE / AFSLUT / INDLÆS` (8). Sweep (lui pairs into every changed-size gap of
MAIN0 and the AREA00 overlays): only these lists and the event-title tables (already `port_title_*`).
The Select menu of MAIN5 reads `Elmto / Evento / Estado / Mapa`: its glyphs are a strip of 8x16 cells at v 144 of the
HUD page (`SYSTEM/A60003.GAM`, tpage 0x14) holding just the letters the Spanish menus use, 31 of them plus the blank
cell, i.e. the whole 256-px row, with no `O` nor `b`. A text patch can write `Objetos` / `Eventos` (`tools/pause_text.py`,
`"menus": {"EXE/MAIN5.EXE": {"pause": {"Elmto": "Objetos", "Evento": "Eventos"}}}`: rewritten in its 8-byte slot, the entry's x moved to keep
the centre) with two codes past the strip, which `port/fixes.txt` draws for `--lang 5` from the strip itself: 0x20 `O`
= the `U` closed on top by its own rows 13..9 (a quad with v reversed), 0x21 `b` = the `d` mirrored (u reversed). No
texel is added and the box is unchanged (6 glyphs, like Evento / Estado); without such a patch nothing changes.

**Regression scripts** (headless, `--data`; three items are poked into the inventory, Triangle opens the item
sub-screen, Cross on the first item shows its message, Triangle closes it, then again):
```
build/port2/tombi2 --headless --frames 5600 --data data --lang 5 --poke 3000:8009D2A4:3:2 --poke 3000:8009D1A4:1:1 \
    --poke 3000:8009D1A5:2:1 --poke 3000:8009D1A6:3:1 --dump-frames out --dump-every 100 \
    --pad-script 1000:start,1300:cross:3x45/30,3400:triangle:3,3600:cross:3,3800:cross:3,3900:triangle:3,4500:triangle:3,4700:cross:3,4900:cross:3,5000:cross:3
```
and the same with `--lang 0`: D0SPSUB3 loads at 3420, the box reads `No se puede usar aquí.` / `Can't use this
here.` (frames 3900..4100), X000 is reloaded on the close, the second open draws the list again (5100), no
`no native code`, no fault. The title menu (a save in `--save-dir`, Start at 2000, Right twice): `--lang 5` shows
`OPCIONES` whole. `--title FRAME:ID` (debug, `port_title_add` in `shims/psyq.c`; `--movie FRAME:ID` likewise starts an FMV) spawns the event-title banner
of event ID of the current area at that vblank: `--lang 5 --title 3000:2` in AREA00 flies in `Despejar la
niebla` as `--lang 0` does `Clear the FOG`. The letters fly in, bob and tilt gently in place, then slide off.  They used to
swing all over the screen (every letter but one): libgte `MulMatrix0` loads its first matrix into the GTE
rotation register and `drawObjectModelCameraFixed` relies on that for the `ApplyRotMatrix` that follows; the
shim was pure C, so each letter's position was rotated by the previous letter's tilt.  `MulMatrix0` now runs
on the GTE and `ApplyMatrix`/`ApplyMatrixSV`/`ApplyMatrixLV` load RT as the retail code does. The standard test stays byte-identical (36 frames).

**Checked and not a port fault.** The white egg-shaped objects on the fences of the lake room (AREA00 section 1)
are what the retail renderer draws too (`tools/psxemu/capture.py rooms --area 00 --section 1`). The
`kernel-area access at playerCheckPerchLanding+0xae -> 3` lines are `GRABBED_OBJECT->type` read while the
word holds 1 (the game's own flag value): address 3 reads the BIOS kernel area on the console, the port's
emulation returns 0 as well. `gameState=02` in a log is the movie player (`moviePlayerTask`), not an item
pickup: the slow seconds a Windows log showed there (4 to 35 vblank/s, up to 1 s intervals) are the FMV of an
event; headless on Linux the two opening FMVs run at well under 1 ms a frame from the data folder, so that
stall is host I/O or presentation on that machine, still open.

#### Second real-Windows round of `--lang 5`: the chained-object jump, the carousel angle, the "stall" of a movie

- **`access violation: eip=8011df60 (execute)`** (frame 14319, under `updateMainObjects` from an X000 area
  function): not a reload or `--lang` fault but a table word the relocator never knew as a function.
  `data_80138B98` (`src/data/x000/D_80138908.c`, the chained-object placement handlers of `a00BuildPlacedObjectList`) holds
  the literal `0x8011DF60`: the second global function of `chainedPartPlaceChild.c`, `func_8011DF5C`, whose code the
  matching build places at `0x8011DF60` and PROVIDEs only under its renamed form `func_8011DF5C__8011DF60`.
  `gen_port` listed a unit's other global functions in the function map only when their bare name had an
  address, so this one was missing from `port_funcmap` / `port_addrmap`: the word stayed a label inside a code
  range ("code labels kept") in every language and every load, and the first chained object of that variant
  jumped to the retail address. `gen_port.py` now also takes the `name__ADDR` PROVIDEs of the program for a
  unit's other definitions; `port_addrmap` has `0x8011DF60 -> func_8011DF5C` (the audit's `label` column loses it).
  The real-Windows build of 652d9dc still printed `X000 loaded ... 32 function ... 2308 code labels kept` and
  crashed the same way (Linux builds of the same tree print `33 function ... 2307`: the extra one is this word),
  so that build's tables did not carry the entry. Two guards make the word independent of the PROVIDE names
  and of the build's tables agreeing: `x000_handwritten.c` defines `func_8011DF60` (a call of `func_8011DF5C`),
  which gen2's `AddrMap` takes as the native code of that address whatever `build/full` says, and
  `port_relocate_overlay` resolves a word of an area overlay through `port_funcmap` when `port_addrmap` misses
  it (`funcmap.c` is written at configure time, `addrmap.c` at link time), with a "stale gen tables?" line.
  The object is a chained three-part object of `updateA00L4Type06` (`T7468[b0c]`, subtype 2 variant 0: AREA00
  section 2 spawns one; sections 0, 1, 4 only subtypes 0 and 1); checked under gdb: after the X000 load the word
  holds the native `func_8011DF5C` and a call through it on that object returns.
- **The title carousel in Spanish** drew `...AR JUEGO    OPCIONES` with no arrow and OPCIONES off centre:
  `loopTitleScreen`'s target angles `D_8007DE98` are `{E4, AC, 74}` in MAIN0 and `{E4, 9C, 5C}` in MAIN5, and
  `0x5C - 0x74 = -0x18` is exactly MAIN5's relink delta, so `port_lang_init`'s "a partial reference moved by the
  relink" rule kept MAIN0's `0x74`: the carousel stopped at OPTIONS' angle and the glyphs covered the left arrow.
  The rule (and the overlay compose's) now applies only to words with a high half; two small numbers that
  differ by a delta are copied. The menu reads `GO ← OPCIONES` as the retail capture does (the clipped glyph at
  the left edge is the carousel's edge, retail shows it too).
- **The ~21 s "stall" with `gameState=02`** (`SPAD 0x1CC`, set only by `moviePlayerTask`) is an FMV: movie 4
  (`MOVIE/` file 316, 1104 sectors, 110 frames at 15 fps = 7.4 s), started by `updateA00ScrollController` case
  11 (`DAT_1f8001c6 = 2`, `MOVIE_ID = 4`), the same at the title (the LOGO movie, frames 600..900). The watchdog's
  "no game progress" line is expected there: a movie draws no ordering table and reads no file through CdRead.
  `--movie FRAME:ID` (debug, `port_movie_add`) starts a movie mid-game the way the scroll controller does;
  headless `--movie 3300:4` plays it in 368 vblanks (`--lang 0` and `5` alike, 3 sectors per vblank at
  `CdlModeSpeed`), i.e. the console's 7.4 s. The 1050 vblanks of the Windows log were not reproduced; a movie
  that cannot be skipped (`gameplayTick` lets Start skip ids 5, 7, 8 only) looks like a hang when its frames
  are not shown, so the next thing to check on that machine is the 24-bit display path of the GL backend.
- **Movie 4 is the game's own cutscene, checked against the retail code.** `A00_SCROLL_CONTROLLER_MODE_BY_SECTION[4]` = 9:
  in AREA00 section 4 (the inside of the stone tower; section 0's exit at x>=0x4A2 past the purple bushes and the egg at
  (1023,-160) leads there, Tombi appears at (168,-60)) case 9 starts the movie as soon as Tombi stands at x 0xF0..0x12B,
  y >= -0x40 (the tower's east wall, 72 px to the right of the entry) while event flag 4 (`SCRIPT_FLAGS[4]`, 0x8009CDA8)
  is 0; case 11 sets the flag to 0xFF itself (nothing else in X000 or MAIN0 writes flag 4), so it plays once per game.
  The movie: a broken fence, a pan up the cliff, the river-valley panorama (the view from the lookout). The retail MIPS
  code in `tools/psxemu` (room (0,4) from the debug select, Right held: `MOVIE_ID`=4, `DAT_1f8001c6`=2, flag 4 = 0xFF at
  x=240, then the fades 3/1/4/0) does exactly what the port does in `--lang 0` and `--lang 5` (stream at lba 134604, 107
  frames in 358 vblanks, the room comes back with the fade and the BGM; Right at x=240 is the wall on both, Left walks
  back). The Windows "stall after the chicks / the egg" is this cutscene, which that build drew black (fixed in 652d9dc);
  the 1050 vblanks of that log are its only open part (the `StUnSetRing` pace line now says whether the ring was fed).
- **"Tombi freezes in the air for ~3 s" at the village start (third Windows round, the chick / egg reports).**
  Reproduced headless and on the retail MIPS code (`tools/psxemu`, AREA00 section 0 from the debug select, a
  state saved at the first tree): a running jump from x~168 onto the tree crown (Right held, Cross 30 frames) lands
  at x 238/239, y -106. Landing at **x 239** (sub-pixel 239.97) retail walks up onto the crown (241,-110) and
  stands still 100 vblanks; landing at **x 238** (238.a3, the port's run) the walk step's tile response puts Tombi
  at (227,-96), the trunk's left edge, 1.1.1 with velY 547, where he hangs **103 vblanks** and then falls to the
  ground (227,-49). The retail code does exactly the same when the port's sub-pixel position is poked in one
  frame before touchdown (`psxchk/grab.py`: `w32:800A6048:00EC0300`, hang +87..+188, lands +207), so it is the
  game's own canopy-edge behaviour, not a port divergence; frame by frame (x, y, mode.step.state, ac, velY) the
  port and retail agree over the whole jump. The `playerCheckPerchLanding+0xae -> 3` kernel reads that fill the
  Windows log at those moments are `GRABBED_OBJECT->type` with the pointer holding 1 (a wall cling result of
  `playerProbeGrab`), read every frame from the perch / climb steps: the console's word at address 0 is
  `00000003h` (psx-spx, the "garbage area" the kernel leaves at 0..0Fh: `3C1A0000h` smashed to `00000003h`,
  `275A0C80h`, `03400008h`, 0), so the byte at 3 is 0 there too and the `== 0x14` compare fails on both.
- **The 1045-vblank movie of the Windows logs is movie 2, not movie 4.** `[port] st: ... 313 frames handed out in
  1045 vblanks (3135 sectors read)` is reproduced headless by `--movie 3300:2`: MOVIE_ID 2 is the cutscene
  `a00IntroEventScroll` state 4 starts when the fog event completes (`DAT_80077f10[2]` = 0x13C = 316 frames, the
  stream ends at frame 313 = 316 - 3 as `strNext` wants, 3.34 vblanks per frame = the 150 sectors/s pace). The
  title attract movie's count varies with when Start is pressed (245 or 531 frames: it is skipped), the LOGO is
  always 91/305. The end of a stream is the game's own frame count, deterministic on every host.
- **Register-carried arguments of a dispatcher took the arity of the wrong version.** `gen_port`'s
  `forward_short_calls` read a callee's parameter count from the first definition in its file; files with a demo
  (`VERSION_SLPM_80165`) or Japanese variant first gave the variant's count. `dispatchAreaItemUpdate(void)` (called
  by `updateHoodedOldMan` with `(o, &pos, 0)`) forwarded only `PORT_ARG(0), PORT_ARG(1)` to `a00SpawnL5Type7Child(p, q, c)`,
  whose demo form has two parameters: the layer-5 type-7 object the hooded old man spawns got a stack-garbage
  subtype `c` (the handler index of the chained-part tables at 0x80138B88/B98), harmless by luck on Linux,
  anything on Windows. `_blank_versions` now hides the `#if defined(VERSION_...)` / `#elif defined(VERSION_...)`
  branches before the definitions are scanned; one forwarded call changed (`a00SpawnL5Type7Child(PORT_ARG(0), PORT_ARG(1),
  PORT_ARG(2))`), 278 as before, the standard test stays byte-identical (36 frames). The `-v -v -v` player line
  now also prints `g=` (GRABBED_OBJECT) and `9e=` (the cling state).
- **Event-title letters** (`l8Type01MoveStep`, case 3: a vertical bob of `MulNegSinScaled(wb4, 4)` (under 3 px)
  and a tilt of `MulNegSinScaled(wb8, 0x80)` (8 degrees) at random phase steps 3..6 / 3..10 per frame; cases 8/9:
  the scatter with random spins): the port's `Rand`, `MulNegSinScaled` and `negsintab` (`0x8007A1F0`) are the
  game's own C and data, headless the letters fly in, hold with the bob and scatter; nothing wraps at 16 bits in
  the 32-bit build (`wb4`/`wb8` are masked to a byte by the game itself).

#### Third real-Windows round (d6aae42): the two null-pointer bursts

- **`X000+0xe8` / `+0xf6` writes to 0x14 / 0x10 are the retail game's own.** The offsets are inside
  `chainedPartPlaceChild`'s native code: its second function `func_8011DF5C` (retail `0x8011DF60`, `T7468[0]`), the
  placement handler of the **tail** part (`b0c` 0) of a subtype-2 `updateA00L4Type06` chain (AREA00 section 2,
  parts at x 2998..3103, y ~-710). The tail's `d94` (next part) is 0 by construction (gdb: every chain of sections
  0/1/2 ends in `d94=0`); subtypes 0 and 1 use `func_8011E028` / `func_8011E0EC` for the tail, which do not touch
  `d94`, but subtype 2's table holds DF60, and the retail MIPS (`build/full/x000.elf` 0x8011DFB8 `sw v0,20(a0)`,
  0x8011DFD4 `sw v0,16(a0)` with `a0 = lw 148(a2)`) stores through the null pointer too, into the BIOS garbage words
  at 0x10/0x14, and reads them back (`d34 = lh 22(a0)`, `d30 = lh 18(a0)`). The port's page-0 emulation gives the
  same values; the burst is "on screen" time (`FUN_800202b4`), not a reload fault. `port_sym_near` now names an
  area variant `X000:ADDR` (the PSX address of the variant the offset counts from) instead of the bare `X000`.
- **`X001+0x2a` reads of 2 (and AREA01 section 2's `+0x18`/`+0x1f`, 400 000 a run) were a port fault: the second
  object of the cat-2 x cat-4 collision dispatch.** `collideCat2WithCat4Objects` (and `collideCat5...` through it,
  `collideCat2ObjectsPairwise` likewise) call the area handlers as `f(o)`; the R3000 code has the other object in
  `$a1` (`lw a1,0(s1)` before the jump table), and the handlers take `(o, e)`. gen_port forwarded `PORT_ARG(1)`
  (stack garbage: the callers have no parameters) or nothing (`ropeChainsEnemyCollision(void)` forwards its own
  slots to `landOnSlopedBox(a, b)`): `b` was NULL, `collideEnemyWithTiltedBar` (seesaw planks) /
  `landOnSlopedBox` (rope chains) read `b->d` at page 0, and the collisions of enemies with seesaws, rope chains,
  breakable blocks etc. never happened (in AREA01 section 2 from the debug select Tombi stood at x -1 for the whole
  run; now he walks the room). `port/fixes.txt` passes `e` / `q` to all 15 such calls (MAIN0 was fixed for the
  first five already). The standard test stays byte-identical (36 frames).
- **The other `PORT_ARG(i)` past the caller's own parameters (188 call lines on a53d993), checked against the R3000
  code** (register dataflow at each `jal` in `build/full/*.elf`, and whether the retail callee reads that register on
  any path): 161 are safe: pure pass-throughs of the caller's own incoming registers (the area/section dispatchers,
  the collision thunks, whose callers do pass `(o, e)`), callees that never read the register (`sevenFriendsGoodLuckTalk`,
  `lostHatManTalk`, `a00L4Type18Active`, `blackCrowPerched`, `playerNormalModeDispatch`'s `p2` (no step function reads
  it), `drawCategory7Objects` -> 0x800EC710 = I0NFO2 `topdownDrawMapLayers(o)`, `removeItemFromInventory`, the boot logo
  `bootLogoSetSpriteBase`), `queueLoadList`'s `base` (the first record carries its address, a slot >= 0x80 or type
  0xF8; checked with gdb in AREA00/04 boots) and the SLPM demo branch of x009 `func_80120280`. 17 are fixed in
  `port/fixes.txt`: `weaponOnHitGetResult(o, p, r)` returns `r` for weapon types it does not handle (cat-3 type 3,
  AREA04's thrown breakable): after `boxesOverlapSigned`/`FUN_8004461c`/`boxesOverlapFlipAware` `$a2` is `lhu 22` of
  the second object (11 overlay handlers), after the inline box test the 32-bit `h` difference (`weaponHitCat2Type0E`,
  `weaponHitCat4Type00`, `weaponHitCat2Type07`); `memCardScreenUpdate`/`subScreenUpdate` return their argument on an
  unhandled menu state, the callers leave leftovers there, the port passes 0. Left as they were (10, all only for
  that thrown breakable): `resolveHitResultA/B/C/F/G`, `weaponHitCat2Type02/4Type39/5Object` and the inline `col()`
  of `collideWeaponsWith*`, whose `$a2` is whatever the previous handler of the loop or the overlay caller left
  (`boxesOverlapSide` leaves its first argument, a pointer). Standard test and area runs 0/1/3/4/9/10/14 unchanged.

#### AREA01 in Spanish: the twin that is one sector too big (`not composed`)

Build c522181 on real Windows crashed in AREA01 (`drawObjectSpriteRotScaled+0xf0`, fault address `803c0000`,
sprite pointers 0 then garbage) ~300 frames after `--lang: file 375: twin 360316 bytes, read 360408: not
composed`. `port_lang_overlay_loaded` refused when the twin's whole-sector size (X001: 360316 bytes = 176
sectors = 360448) exceeded the overlay region (360408 bytes); the language's X501 (360280 bytes) was then
loaded raw and the relocator translated its words with `port_lang_xlate_word`, i.e. with the *previous*
overlay's map (`ovl_cur`, X000's), so its own-region pointers became garbage. Headless (`--lang 5`, debug
select AREA01) the old build dies the same way at frame 1462 (`drawModelUnlit`, `signal 11`). The test is now
on the twin's real size against what was read (`copy0 = min(size0, bytes)`: the twin is copied up to that,
the rest zeroed), and the language's size is clipped to the read as well (MAIN1..3's X?01 are 360444..360480
bytes, more than the region: their tails are bss-sized padding). Every area overlay now composes under
`--lang 5` (one room per area: AREA00 338, AREA01/02/13 375, AREA03 470, AREA04 524, AREA05/08 601/704,
AREA06 631, AREA09 730, AREA11 1042, 6..10 chunks each, no fault) and X001 under `--lang 1..4` too. The areas
10, 14, 16..19 crash in `spawnObjectFromRecord` through the debug select with `--lang 0` as well (section 0 is
no room of theirs: the sweep's numbering, not a language fault).

The null writes of that run (`X000+0xe8` / `+0xf6` to addresses `0x14` / `0x10`, 428 each, one per frame for
8.5 s) are a chained-object placement handler (`updateChainedPartsObj` / `chainedPartPlaceChild` family: `q = o->d94; q->y = ...;
q->a = ...`, y at +0x14 before a at +0x10) whose child `d94` is NULL; "X000+off" names an area-variant function
(`port_sym_near` reports areamap entries by the area's name). See the gdb notes in the commit for what the
headless probes found.

#### Svenska / Dansk Select screen: the twin that is two sectors longer than the read

`--lang 7` / `--lang 8` crashed opening Select → Items (`D0SPSUB_subScreenDrawSprite+0x11` under
`subScreenDrawTabs`) after `--lang: file 39: twin 168236 bytes, language 164336, read 165888: not composed`.
The language's sub-screen overlay is *shorter* than its MAIN0 twin by whole sectors (D7SPSUB 164336 bytes = 81
sectors, D8SPSUB 166356 = 82, D0SPSUB 168236 = 83), so the twin was refused as longer than the read and the
language's overlay ran raw. Three fixes, all `--lang`-only:

1. `port_lang_overlay_loaded` copies the twin whole as long as it fits the overlay region (refused only past the
   region + one sector, or a language file longer than the read + one sector) and returns the bytes it composed;
   `CdRead` relocates that many (the twin's length when longer than the read).
2. A WFM3 bank left composed (the language's could not be put in place) that *measures longer than MAIN0's*
   in place gets MAIN0's bank back (`twin_bank`): D8SPSUB's second bank (`D_800F7B78` = `D_1F8003A4`, 21336 bytes)
   measured 71308 as a mix, so the relocator skipped every word after it as glyph codes (`D0SPSUB loaded: 0
   function, 9 data pointers relocated`) and the tab sprite tables stayed retail addresses. The C reads banks
   through `port_lang_item` (Bn), so the in-place copy only steers the relocator.
3. `queueLoadList` places a list's next file at `base + record size`, the language's size: the Map tab's data
   (the SYSTEM list: D?SPSUB, then the map) landed over the composed twin's last 3900 / 1880 bytes and
   `drawObjectSpriteScaled` faulted. `port_lang_rel_size` (`port/fixes.txt`) answers the twin's size for a file
   at the overlay start whose twin is longer, so the map loads at `0x80111154` as in English.

The file tables of MAIN1..8 against MAIN0 (twin with more sectors than the language's file): MAIN7 17 files
(39, 45, 50, 346, 377, 411, 472, 522, 591, 661, 772, 834, 857, 948, 1035, 1096, 1117), MAIN8 10, MAIN3 3, MAIN5 3
(411, 772, 1096), MAIN1/2/4/6 none. Checked headless with `--lang 1..4, 7, 8` (debug select AREA01: Select →
Items / Events / Status / Map, the Triangle item screen with a message, AREA02/04/06/09/13 with Select and
Triangle): no `not composed`, no fault, no new stub (AREA06's `X006_area6ScriptOp` stub is there in English too;
AREA17 section 0 crashes in every language, see above). English, Spanish and Portuguese frames are unchanged.

### Stats after the ending in the game's language (`runtime/stats_text.c`, port only, always on)

Every retail disc shows the screen after the ending (AP, Play Time, Events Found, Events Cleared) in English:
`drawGameStats` (X013) draws four lists of 8 x 16 glyph sprites, the same in every `X?13`.  `port/fixes.txt` asks
`port_stats_row` for each list: with `--lang 1`-`8` it is made from the port's own text (the font page the screen uses
has the whole of Latin-1 on PAL; its a-tilde and a-diaeresis cells are swapped).  The labels keep their right edge
(x 160); when one would start left of x 16 the labels and the numbers all move right.  English, the USA disc without a
testing language, the Japanese disc and the demos draw the disc's lists.  Polish needs no letter the page lacks;
Armenian and Russian take theirs from the memory card font of their graphics pack (`port_tex_patch_data`,
`shims/gpu.c`) and draw them as flat TILE runs, so without `--gfx-recipe` the labels stay in English.

To reach the screen headless (PAL): the debug area select to area D section 1, then step the scene's object to its 40th
command: `--poke 2000:800A7332:28:2 --poke 2000:800A7281:0` (USA: `800A6692`, `800A65E1`); it shows from about frame
2500.  AP is `8009C96C`, the play time `8009C968` in 1/50 s (USA: 0xC98 lower, 1/60 s).

### Testing languages (Polski, Հայերեն, Русский) in the launchers

Languages the disc does not have run as the English game plus three things (four with a dubbed intro). Both launchers offer them in the game
language list after the disc's nine, marked "(testing)": the PC launcher (`tools/port_launcher.py`, `TEST_LANGS`,
setting `test_lang`: `"pl"` / `"hy"` / `"ru"`, with `lang` 0) and the Android launcher (`LauncherActivity`, `LANG_N` -1 / -2 / -3,
`TEST_PATCH`, string `lang_testing`).

- the language's text patch, bundled with the launcher (`patches/<name>_test.tpatch`: next to the exe on PC, in the
  APK's `assets/patches` on Android) and applied in memory by the game: `--text-patch FILE.tpatch`. data/ stays
  original, so the text patch card is ignored while a testing language is chosen (`sync_patch`), and so is
  `translation.tpatch` (PC: `--no-translation-file`; Android: its `--text-patch` is not passed);
- the graphics recipe `patches/<name>_test.tbtr`, bundled the same way: `--gfx-recipe FILE`
  (`port2/shims/gfx_recipe.c`). The game rebuilds the graphics pack (the TBTK image of `--patch-tex`) at startup from
  the player's disc data: every run of texels is "copy N texels from this disc file, from this texel on" (about 96 %
  of the Polish pack, 90 % of the Armenian one) and the rest are short literal fragments (the strokes the generator
  drew that no disc file has). Each source file is checked by hash (FNV-1a); any mismatch or read error leaves the
  English graphics and logs `[gfx_recipe] ...`. No Python, Pillow or fonts on the player's side, so it works on every
  platform; like a `.tpatch`, the recipe is useless without the disc;
- `--gfx-loc`, which switches on the port's source rules for those graphics;
- optionally the dubbed audio of the old man's intro movie, `patches/<key>_intro.wav` (`pl_intro.wav` since 2026-12-04,
  `hy_intro.wav` since 2026-12-15), bundled the same way: `--movie-audio 100_B=FILE` on PAL Rev 1 and Rev 0,
  `--movie-audio 100US=FILE` on USA (below).

The saves are the English game's.

**Russian** (`patches/ru_test.*`, 2026-12-24) is not our wording: it is the 2011 fan translation by ExclusivE, made for the
USA disc (credits in THIRD_PARTY_NOTICES.md), put on the port's text slots. What it has of its own:

- `"glyphFont": "lang/ru_font.json"` in the translation JSON: the team's proportional dialogue letters (8, 16 and 24 px),
  used in place of the disc's for every character the file has (`wfm_py.py` `set_font` / `font_glyph`). A glyph's bitmap
  keeps rows of whole VRAM words and its header's width is only the advance. `tools/kb_charmap_gen.py` puts the 16 px ones
  in `kb_charmap.inc`, so the keyboard wording works (кнопка -> клавиша, `kb_text.c`);
- the menus' letters are ours, drawn by hand in the size of the disc's (`tools/cyrillic.py`): list, pop-up, options, title
  and memory card fonts. А, В, Е, К, М, Н, О, Р, С, Т, Х use the disc's Latin letters of the same shape;
- NOW LOADING is the translators' two words, ИДЁТ over ЗАГРУЗКА, as NOW sits over LOADING (`newlangs.py` `loading_top`; only
  ЗАГРУЗКА until 2027-01-02);
- the title logo says ТОМБА!: `tools/gfx_preview/logo_ru.py` draws the changed letters over the disc's logo (USA: the Б; PAL,
  whose logo says TOMBI!: Б, А and the "!" moved, with the sprite list of the menus key `"logo"`). The page is 8bpp at VRAM
  (256,0); nobody asked for its rect before, so `port_title_bg_mark` (`titlebg.c`) does with `--gfx-loc`. The small pale logos
  behind the load / save screens change the same way (`card_rects`: rects at VRAM (128,0) and (128,1), one per screen,
  asked for by the rules of the memory card screen's strings in `port/fixes.txt`).

**The Armenian title logo** says ԴՈՄՊԻ! on the PAL discs and ԴՈՄՊԱ! on the USA one (Tombi / Tomba), and so do the Armenian
texts since 2026-12-26 (Դոնպի in v0.9.17, Տոմբի before; `patches/lang/hy_glossary.md`): the translation JSON has the PAL
name, and its `"usaWords"` are the words `tools/usa_text.py` changes for the USA disc (`load_patch`).
`tools/gfx_preview/logo_hy.py` holds the outlines of the letters and of each logo's rim; the hair, the eyes, the "!" and the TM are the disc's own texels, found on its logo page by their
colours and moved (`DISC`: the places on each disc's art), and everything is drawn in the page's own CLUT. PAL reads it
with the wider sprite list (the menus key `"logo"`, as in Russian), USA with its own. The load / save backgrounds are
redrawn whole (`logo_ru.card` with `sheets`): the new logo at their size, softness and colours, the head and the "!" copied
from the picture itself. With the logo the Armenian pack is about 90 % copies of the disc's texels.

The names are the team's, never shortened: where one is wider than its place the port brings its letters closer
(`port_str_fit`, `port/fixes.txt`: item list, event list, right plates of the controls screen, pop-up menu; `port_mc_fit` /
`port_mc_trim`, `runtime/mcprop.c`: the save list, up to 35 letters; USA draws a place in proportional letters only when it
does not fit at 8 px each). In the files, `subscreen_text.py` lets the string pools share their free room (`_share_room`) and
`menu_text.py` moves the title's colour lists behind the options' strings when they grow.

There is no dubbed intro, and the achievement pop-up's heading stays in English (its font has no Cyrillic).

**`--movie-audio NAME=FILE.wav`** (`port2/shims/psyq.c`, repeatable, up to 8): the movie `MOVIE/NAME.STR` (or a whole
ISO path) plays FILE in place of its XA audio. FILE is a WAV, mono or stereo at any rate, 16-bit PCM or IMA ADPCM
(format 0x11: a quarter of the size, the quality class of the disc's own 4-bit XA; `ffmpeg -i in.wav -ar 37800 -c:a
adpcm_ima_wav out.wav`). The movie is found by name (the data folder's manifest or the ISO directory) and the file is
loaded when the first stream starts. Every XA sector the stream reads is replaced by the PCM of the same time span
(2016 stereo frames at 37800 Hz) through the same queue to the SPU's CD input (`port_sound_xa_pcm` in `sound.c`), so the
picture keeps the disc's interleave, the game's CD volume applies as before and a file shorter than the movie ends
in silence. The video sectors are untouched. `patches/pl_intro.wav` (until 2026-12-15 `pl_test.intro.wav`) is the owner's Polish dub of `100_B.STR`
(31.2 s, voice over the movie's music: the one audio file in the repository, by the owner's decision). Checked on PC
only (2026-12-04), headless with `--movie 3300:3` (MOVIE_ID 3 is the intro) and `--dump-audio`: 464 frames handed out
as without the option, no underrun, the dumped audio matches the file (correlation 0.9997 over the whole movie, a
constant 0.1 s after the stream start, no drift), the audio outside the movie is byte-identical; the IMA file against
the PCM one: 32 dB. Not listened to on a device.

**On the USA disc (Tomba!, SCUS-94236)** the same languages run over its one English game: the launchers offer
"English" and the testing languages for a USA game (PC: the language box of a USA game, the same `test_lang`
setting; Android: the row of a USA game, preference `lang_usa`) and pass the USA twins of the files,
`patches/<name>_test_usa.tpatch` and `.tbtr`, with `--gfx-loc`. They are made from the same translation JSON:

    python3 tools/usa_text.py tpatch data_usa patches/pl_test.tombipatch.json -o patches/pl_test_usa.tpatch
    python3 tools/gfx_preview/usa_tbtx.py OUT.tbtx pl data_usa
    python3 tools/tbtx_recipe.py data_usa OUT.tbtx -o patches/pl_test_usa.tbtr

(`data_usa/`: `bash tools/disc_fetch.sh USA`, then the extracted files.) No dubbed intro there: the dub was made for
the PAL disc's English movie. What is translated and how each screen was done: docs/STATUS.md, "USA disc, testing
languages".

Rebuilding a recipe after the generator or the patch changes (needs Pillow and the DejaVu fonts: `tools/port_fonts.py`
looks in `tools/fonts/`, filled by `bash tools/fetch_fonts.sh`, and the system's folders):

    python3 tools/gfx_preview/lang_tbtx.py OUT.tbtx pl data
    python3 tools/tbtx_recipe.py data OUT.tbtx -o patches/pl_test.tbtr      # checks the round trip

Format (TBTR) in the header of `tools/tbtx_recipe.py`. Checked on PC only (2026-12-03): the i386 build and the wasm2c
build (`build/wasm/tombi2w`, the Android arm64 code) give the same frames with `--gfx-recipe` as with the
`--patch-tex` pack it was made from, for both languages; the Android launcher's row and arguments in the Robolectric
render (`render.py --test testLang`). Not run on a device.

### Android: the update row installs the update (2026-12-04)

`LauncherActivity.checkUpdate()` asks GitHub's releases API (setting `checkupdates`); a newer release
puts a row under Play. Since 0.9.13b it asks in `onResume` when the last check is over an hour old (so coming back to
the app checks again, no restart needed), and the App page has a "Check for updates now" row whose status line shows
"Checking…", "You have the latest version (vX)" or "Could not check". The PC launcher has the same: a "Check for
updates now" button under the automatic checkbox, a note with the result, and an hourly `QTimer` check while it is
open. Both compare quick-fix letters (0.9.13a < 0.9.13b < 0.9.14). The row used to open the release page in the browser. Now `openUpdate()`:

- takes the release's APK: the asset whose name ends in `-android.apk` and whose URL starts with this repository's
  `releases/download/` (`apkAsset`, `updatePrefix`); a release without one opens the page as before;
- downloads it to the cache (`update.apk`), the row showing "Downloading X… N%" (`upd_downloading`);
- hands it to the system installer through a `PackageInstaller` session (`installUpdate`: no file provider, no
  storage permission; the manifest declares `REQUEST_INSTALL_PACKAGES`). The installer's answers come back to
  `onNewIntent` (`ACTION_UPDATE`, a `PendingIntent` to the launcher itself with `FLAG_ACTIVITY_SINGLE_TOP`):
  "pending user action" starts the system's confirmation screen (the first time Android also asks to allow installs
  from this app), a cancel puts the row back, any other failure (a different signing key, a broken file) opens the
  release page.

The update only installs over an app signed with the same key, i.e. the release workflow's signed APKs (the four
`ANDROID_KEY*` secrets); a debug-signed build ends in the release page.

Checked on PC only (`port2/android/render/render.py OUT --test testUpdate`, Robolectric): the asset rule (also
against the real v0.8.7 release JSON by hand), a 3 MB download from a local server byte for byte, the committed
installer session, the row's three texts (shots `update_*.png`), and the handling of cancel / failure / confirmation
/ a failed download. Not run on a device: the system installer's own screens are not covered by the test.

### A grown text patch over the area's music sequence (fixed 2026-12-04)

A sound set (MAIN0's sound set lists, `loadSoundSet`) is a WVD body read at a fixed address and its music sequence
(SEQ, type 0xB0) right after it, at 0x801F4244..0x801F7264 depending on the set. The body is only there until it is
sent to the SPU; the sequence stays while the area plays (`SsSeqOpen(SEQ_DATA[n])`, libsnd reads it from memory). The
area's own files are loaded afterwards from the area list's fixed start upwards (`queueLoadList`: the next file at
base + the list's size), then the area's WSS. In the first area (AREA00 sections 0-2, the highest of the game) the
English data ends at 0x801F0BD1 and the sequence starts at 0x801F5264: 18 KB free.

A text patch makes the event title font (`CFNT999B.WFM`, in every area's list) and the area's dialogue file bigger:
Polish +6..10 KB, Armenian +21..28 KB. In Armenian AREA00 then ended at 0x801F67D5: the dialogue file was read over
the sequence and the area had no music (`SsSeqOpen` on text; the player's report on the device, reproduced on PC
with `--dump-audio`).

Fix (`port2/shims/psyq.c` `cd_keep_seq`): with a text patch, a sequence read as a file of its own (it starts with
"pQES" and a `SEQ_DATA[]` entry points at the read buffer) is copied to the port's memory and `SEQ_DATA` points
there, so the area may grow up to 0x801FB000 (the Select screen's `StoreImage` buffer), 24 KB more. Without a patch
nothing changes (the English and Polish audio dumps are byte-identical to before). The sequences inside an area's
packed file (types 0xB2 / 0xB3 of the area list) are part of the area's own chain and are not touched.

Checked on PC only: `--dump-audio` of the first area, Armenian, i386 and wasm2c builds (identical, with music at the
English levels). A new language must keep each area under 0x801FB000 including its WSS: the simulation of the load
lists (the area list's first chain, then each section's chain) gives Armenian's highest end as 0x801F67D5.

### LZ overlap: `lzDecompress`'s copy must be a forward byte loop (fixed 2026-11-17)

`lzDecompress` (0x8003BAFC) copies a back-reference with Psy-Q's `bcopy` (0x8005BD24): `bcopy(dst - off, dst, n)`, a
forward byte loop, so a reference longer than its distance (`n > off`) repeats the last `off` bytes (how the packer
stores runs). `shims/libc.c` had that loop in its own `bcopy`, but `FUN_8005bd24` called it as `bcopy(s, d, n)` and
both GCC and clang know `bcopy` as a builtin: the call was compiled as a jump to `memmove`. With `memmove` an
overlapping copy writes the first `off` bytes right and then **the old contents of the load buffer** (the previous
file) instead of the repeated pattern. Most references of the game's files do not overlap, so almost everything
decoded right and the bug went unseen. Now `FUN_8005bd24` and `bcopy` use `psx_bcopy`, a loop through a volatile
pointer that neither compiler turns into `memcpy` / `memmove`. `PORT_LZ_MEMMOVE=1` (research) brings the old
behaviour back to compare frames.

How it was found: the Million-Year-Old Man's room (AREA02 s4) showed teal and dark specks over the floor and plants,
in both renderers. `PORT_PRIMLOG`: the picture is two sprites (256 + 104 x 224, tpage 0x82 / 0x84 = 8 bpp at VRAM
128,0, CLUT 0x7FC8 = 256 entries at 128,511); depth, CLUT row and blend bits were all right. The CLUT is the last row
of an LZ image loaded at 128,480 (256 x 32). Its entries 176..191 are sixteen 0000 words (32 bytes), packed as five zero
bytes and a 27-byte reference at distance 5: `memmove` left entries 181..191 with eleven stale words of an earlier
file (`3433 1122 2111 ...`), so the texels with those indices were drawn in garbage colours. The
reference (`tools/psxemu`, the game's own MIPS code) has 0000 in all sixteen, and so does the port now.

What the grey clear of that room is: the DrawEnv background colour 424242 (`isbg`) is part of the picture. Entries
176..191 are transparent (0000), about 3500 pixels of stones and floor per frame, and the clear colour shows through
them. With `--widescreen` the side strips are cleared black (the vignette's corners are opaque black), so the grey
is drawn as a flat rectangle under each of the picture's two sprites (`ws_under` in `shims/gpu.c`); the 4:3 columns
of a wide frame are byte-identical to the 4:3 frame.

Other rooms (sweep of the 96 debug-select rooms, frame 1700, `PORT_LZ_MEMMOVE=1` against the fix, frame and VRAM):

- Frames: only AREA02 s4 differs at frame 1700 (3019 pixels).
- The Flower Tower (AREA13 s0) differs in behaviour: with the fix the Sacred Fish falls with Tombi and "Sacred Fish
  Acquired!" shows (frames 1500..1660), as in the reference emulator; with `memmove` the fish was never spawned (an
  LZ-to-RAM file was decoded wrong).
- VRAM differs in 57 rooms, a few words to ~200, nearly all in the last row of a texture or CLUT block (rows 254 /
  255 / 511): all rooms of AREA00, AREA01, AREA04 and AREA05; AREA02 s4 s5; AREA03 s3; AREA06 s0; AREA08 s0 s2;
  AREA09 s0 s1 s2 s5 s6; AREA10 s0 s1 s4 s5 s8; AREA11 s1; AREA13 s0 s1; AREA14 s1 s4 s7. Checked against the
  reference emulator in AREA00 s3, AREA02 s4 s5, AREA04 s12, AREA05 s0, AREA09 s1, AREA10 s0 and AREA14 s1: every
  word that changed is now equal to the emulator's. Nothing of it was on screen at frame 1700, but any of those
  palette entries or texels can show in other moments of those rooms.
- The sweep compares one frame per room: other LZ-to-RAM data (models, object lists, scripts) may have been wrong
  in ways it does not see.

### Pointer audit and room sweep (`port2/tools/audit_pointers.py`, `port2/tools/sweep_areas.py`)

Two tools check what open point 1 is about: the retail code pointers the game jumps through.

**Static audit.** `python3 port2/tools/audit_pointers.py [--out FILE] [--all] [PROG...]` (needs `build/port2/gen`)
walks every image the game loads exactly as the relocator does (`port_relocate_overlay` for the overlays,
`emit_data` for MAIN0's data) and classifies each aligned word that lands inside code: `ok` (function start with
native code or a thunk that resolves here), `nonative` (start of a csv unit without native code: asm-only,
Psy-Q, dropped), `label-jtbl` / `label` (inside a function: a switch jump table, harmless, or a handler entry,
a crash when called), `gap` (code the function csv lacks), `thunk-data` (a data pointer the old relocator turned
into another overlay's thunk), `intable` (pointer tables inside code ranges), `round` (the `0x80NN0000` constants
of the C that fall in code), `data@fn` (a data pointer at another overlay's function start, relocated as data
since the per-overlay starts). Current build (`audit5.txt`): MAIN0 190 nonative (Psy-Q and asm-only starts in
MAIN0's tables), X000 0 nonative, 0 thunk-data for every image, 4 data@fn in X000 (20 in X002, 18 in X005:
animation pointers that happen to be another area's function start, left as data on purpose).

**Dynamic sweep.** `python3 port2/tools/sweep_areas.py --exe build/port2/tombi2 --data game/disc/fs --out DIR
[--jobs J] [--frames N] [AREA[:SECTION] ...]` runs every room of the debug select (`tools/psxemu/rooms.py`
`ROOM_COUNTS` minus `DOOR_ROOMS`) headless from the title: `--skip-movies --poke 900:1F8001B4:1`,
`GAME.selectedArea/Section` poked at frame 1250, Circle at 1300, then a generic pad script (walk right and
left, jump, attack, run+jump, up/down, 3600 frames) and greps each log for faults (`signal N`, access violation,
FATAL), `no native code`, stub calls, `dispatch ... port_missing`, watchdog lines and a non-zero exit. One
table row per room; `--out DIR` keeps `sweep_AA_SS.log` (cut at 4 MB while the process runs, which is then
killed: a fault report that re-entered the exit path wrote 1 GB and filled the disk). Paths must be absolute
or relative to the repo (the rooms run with `cwd` = repo root).

Sweep of the current build (Linux i386, `--jobs 4`, after the AREA06 2 fix below): **93 of 96 rooms clean, 96 rooms
enter their area**; AREA06 section 2 runs its 3600 frames clean at `--hz 50` and `--hz 60`. The three findings:
AREA06 sections 0 and 1 call the stub `X006_area6ScriptOp` once (frame 1424: `src/x006/a06AddModelsBySection.c`
defines `area6ScriptOp`, the csv names 0x801167A0 `a06AddModelsBySection`, so the generator finds no native code
for it; not a fault, still open), and AREA10 section 3 has a watchdog line (`no game progress for 3 s` at frame
2915) under four parallel jobs, the wall-clock measure under load that AREA01 section 1 showed in the sweep before
(listed until the watchdog counts vblanks instead). An earlier sweep: 95 of 96 clean (before the fixes below: 64
clean, 87 entered; the build before that: "69 ok", not comparable, 52 of those rooms never left the title).

- **AREA06 2 (`processObjectCollisions+0x28` fault at 0x00061682 and `call to 801194ac: no native code in X006`,
  frame 2804, both frame rates).** Neither is the cause. `emit_data` makes a run of MAIN0 region words that holds
  a word at no overlay's function start into data, but only skipped the thunk: the next test still turned a word of
  the run into a native function when one starts at that address. `D_8007DE38`, the per-area item -> message index
  tables `printInfoMessage` reads, holds `0x801228BC` for AREA06 (X006 data; X000's `playerInitAreaHook` starts
  there in every area), so the table became `&playerInitAreaHook`. When the scene sequence of section 2 gives Tombi
  an item (`X006_updateSceneSequence -> addItemToInventory -> printInfoMessage`) the game read host code as the
  message index, walked garbage text (`loadMessageGlyph: glyph 2311 of bank 0 out of range`) and `drawMessageGlyph`
  ran its slot past the 128 entries of `MESSAGE_GLYPHS` into `PLAYER` (`PLAYER.anim` = 0x61680, the fault) and the
  unlayered pool (an object's type byte became 6, whose MAIN0 handler `D_8007BF34[6]` = 0x801194AC is X002's
  `updateLightsOutDarkness` and the middle of `motocrossBikeJumpStepB` in X006). Found with gdb watchpoints on
  `PLAYER.anim` and the pool's type bytes. A word of a data run is now data, never a thunk or a native function
  (`gen2.py` `emit_data`); `audit_pointers.py` `walk_main0` applies the same rule.
- **The data-naming round of 145442a (61 of 96 rooms faulted; v0.2.0 96 clean).** Two generator gaps the D_<addr>
  names had hidden, since gen_port read the address from the name. (1) `area_syms` never read
  `notes/data_names_x0nn.csv`, so the 111 newly named area globals (`TREASURE_CHEST_GUARD_DEFS`, `SPEAR_PIG_ANIMS`,
  ...) and their bare-letter aliases (`MOTOCROSS_COURSE_PATH_E`, the old `D_8011F3F8e`) were unknown and gen2
  stubbed them as functions: the area code read stub code bytes as tables (`initTreasureChestGuard` in AREA03,
  the X009 / X011 / X017 / X018 NPC setups, X014's handler tables). (2) `volatile_aliases` grouped only `D_`
  names, so `LIST_COUNTER` / `LIST_COUNTER_S` (one scratchpad word, two types) lost their `volatile` and
  `playerTryTalkToNpc` looped past its list on Square (40 rooms, frame 2490). Now the area csv is read, the
  aliases are taken from the matching build's PROVIDEs, and `volatile_aliases` groups every extern by the
  address the generator resolves for it (`port/tools/gen_port.py`). A stubbed `*_DEFS` / `*_ANIMS` name in
  `build/port2/gen/stubs.c` is the sign of this class of bug: the psyq/bios stub list must hold only library
  names (27 at v0.2.0).

What the 32 rooms with findings had, and the root cause of each (all fixed in the generator or the runtime,
never in generated output):

- **AREA09 0/6, AREA14 1 (`no native code in (none)`), AREA14 2/3 (abort), AREA14 6/7 and AREA09 1 (bad sprite
  pointer in `drawObjectSprite`).** `port_relocate_overlay` turned every aligned word of an area overlay that
  holds a RAM address into a pointer, round words `0x80NN0000` included. The last entry of an animation script is
  `{index, 0, 0x8000 | duration}` and its second word reads as a RAM address for durations below 0x20
  (`0x80050000`): relocated, the end flag was gone, the chest of AREA09 advanced its anim into the pointer
  words that follow, `drawObjectSprite` took a garbage part count, drew 10000 packets and the primitive buffer
  overran the overlay region (the `-v` diagnostics added for this, below, showed the region id word and the
  whole X009 image overwritten by `E1000014`-style packets inside one frame). Round words of an overlay are
  constants now, as `emit_data` keeps them for MAIN0's data (the audit's `round` column: a flag word to both).
- **AREA06 1 (`AnimJump` fault, the region overwritten again).** `emit_data` gave a MAIN0 data word into the
  overlay region a dispatch thunk whenever some overlay starts a function there. `PTR_DAT_80080258`, the
  letterbox sprite lists of `drawLetterboxOverlay`, holds data pointers; the entry AREA06 uses, `0x801203D0`,
  is a function start of X003, so the game read thunk code as sprite entries until the primitive buffer covered
  the overlay region. Rule now: a run of consecutive region words with one that no overlay starts a function at
  is a table of data pointers, every word of it data (a handler table holds function starts only; the MAIN0
  tables hold 401 thunks after it, 2 runs changed). As a safety net the fault handlers (`lowmem.c`,
  `port_exec_from_ram`) dispatch a call that lands in RAM (a data pointer into the overlay region called after
  all) the way the thunk would, and log it once per address (`call into RAM at ... dispatched`); the stub
  summary counts them.
- **AREA10 0/4 (`updateLeafButterflyByArea+0x1d`).** The shared X000 function calls `fa` (X001's
  `updateLeafButterfly`) or `fb` (X010's, 0x80123D18) by alias name. gen2's link aliased `fb` into the data
  image because x000.full.ld PROVIDEs it (as data: an absolute symbol) and no csv names that address `fb`:
  AREA10 called the retail bytes. A bare name at a function start of some overlay that the data-naming rounds
  never named is a function (the per-file `name__ADDR` rule, without the rename requirement); one alias changed
  (`fb = port_thunk_80123D18`), `f1` (a Psy-Q alias used as a function) became a stub instead of a data alias.
- **AREA02 0-2, AREA19 0-2 (CD read into 0x801E0000).** `emit_data` kept every round word of MAIN0's data as a
  constant; the load lists of MAIN0 (`LDSYS_LOAD_LIST`, `LDAR_LOAD_LISTS`, `SOUND_SET_LOAD_LISTS`,
  `WSS_LOAD_LISTS`, `AREA_LOAD_LISTS`: records `{id, idx, type, ptr, size, pad, flags}` ended by id -1, the
  format of `SYS/LD0*.BIN`) hold destinations such as `0x801E0000`, where the AREA02/AREA19 sound set reads
  its 94 KB bank. The lists are walked from their tables and the `ptr` field of each record is relocated.
- **AREA11 1/2 (fault in `updateMainObjects`), AREA05 1/3 (exit -11).** `src/x011/stepFactoryNpcTalk.c`
  defined `updateFactoryNpc` and `src/x005/stepBacoTownNpcTalk.c` defined `updateBacoTownNpc`: the area
  matching masks jal targets, so a wrong function name passes it. The port mapped both addresses of each pair to
  one native function, the update function's talk step was itself, and the recursion ran the coroutine stack
  through RAM (AREA11: `ObjCullRegister` overflowed its list over the object handler table, whose entries
  became `&OBJECT_POOL`; AREA05: a plain segfault). The definitions carry their csv names now; gen_port refuses
  two units of one area with the same native name, warns when a function calls itself by name while its retail
  bytes hold no jal to itself, and warns when an area file calls an extern that no symbol file knows while the
  unit's bytes jal to an address no name of the file covers (which found the next item).
- **Stubs.** `func_8005BD88` (I0NFO2/I0NFO3 rooms) is MAIN0's `memcpy`: gen2 now aliases an address-named
  function to the libc symbol of its csv name (`func_8005BD88 = memcpy`). `isObjectBelowGround` (AREA03) was
  a name no symbol file knows, used by four `src/x003` files for the jal to `isObjectPastReferenceX`
  (0x8001F920): the sources name it. `FUN_80063cac` (AREA00 5) is libgte's `ScaleMatrix`, now native in
  `shims/psyq.c` from the retail asm (multu of the sign-extended element by the whole scale, low word, `>> 12`).
  The same guard found `playerSetAnimPairB` stubbed in X009's `playerStep24Area9`: the area csv names both
  0x800F4E68 and 0x800F4E9C `playerSetAnimPairA` (the first masked twin), so neither resolved; `area_syms`
  adds X000's name for every function the area shares byte for byte at the same address.

**Diagnostics added (`-v`).** When a dispatch finds no native code, ovl.c prints the region's id word, which
area signature words still match, and (`-v -v`, from a copy of the overlay region taken at every vblank) how
many words of the region changed since the vblank and the first/last of them: the difference between a swapped
overlay (a CD read, logged) and a buffer overrun (the two causes above).

### Widescreen: `--widescreen [16:9|21:9|32:9|auto]`, `--aspect 16:9|21:9|32:9|auto`

**auto** (`runtime/main.c` `port_ws_pad_for`): reads the desktop size of display 0 at startup (`port_display_size`
in `runtime/sdl.c`, SDL_GetDesktopDisplayMode; portrait reports are swapped) and sets
pad = round((320 * (W/H) / (4/3) - 320) / 2): 16:9 -> 53, 20:9 (2400x1080) -> 107, 21:9 -> 120, 32:9 -> 267.
Clamped to 0..267 (267 is the widest tested; narrower than 4:3, e.g. 5:4 or 1:1, gives 0 = 4:3 letterboxed).
`--display-size WxH` fakes the display for tests.  The window fit is unchanged: integer scale when it fits,
else exact aspect-preserving fit, centred, never stretched.  Default on Android (`android/loader.c`; `args.txt`
`--aspect 4:3` turns it off; `--aspect` now always resets the pad), opt-in on PC (launcher "Auto").
Checked: 1920x1080 -> 426 columns, 2400x1080 -> 534, 1280x960 and 1240x1080 -> 320, 3840x1080 -> 854; default PC
frames byte-identical.

**`--pixels tv|square`** (2026-12-31; dimx, Steam forum): `tv` (default) gives the wide frame the pixels of the 4:3 one, the
shape of an old TV, in every version.  `square`: lines * W / H columns shown one to one (224 lines: 398 at 16:9, 796 at
32:9; PAL's 256: 456, and at 32:9 the 267 limit leaves a bar at each side).  It does nothing at `--aspect 4:3`; at `auto` on a
4:3 display it is `--aspect square`.  Settings: PC launcher and Android "Square pixels in widescreen", Steam patcher
`square_pixels=1`; all off by default.
Only the wide shapes read it: `--aspect 4:3` is a TV's always and `--aspect square` always 1:1, also with `--zoom-out`, whose frame counts
as a wide one (until 2027-01-02 both gave the same picture under zoom, and `--pixels` changed them; dimx, Steam forum).

Off by default (with it off the standard regression stays byte-identical).  Done in the GPU shim and at the game's
culls, not in the GTE: the projection keeps its scale, so nothing is stretched; the frame just gets wider.

- **Wide plane** (`shims/gpu.c`): while the drawing area is a 320-wide, >= 200-line buffer at an x some DISPENV has
  shown (Tombi draws at x 384 and 704, y 256, and flips the display between them; a 320-wide target at any other x is
  a texture and is left alone), every primitive goes to a wide plane (2048x512; the copy of a buffer at x sits at
  columns 2x .. 2x + 320 + 2*pad - 1) with its X shifted by `pad` (`port_widescreen`: 53 for 16:9 = 426 columns, 120
  for 21:9 = 560, 267 for 32:9 = 854; at 32:9 the two buffers would overlap at 2x, so the copy of a buffer below
  x 512 starts at column 0 and the other at 1024: `ws_base()`) and the clip widened to match.  After every DrawOTag the 4:3 middle is copied back into VRAM
  (StoreImage, VRAM copies and textures made from the frame read it); LoadImage into a wide buffer is mirrored
  forward; full-buffer fills (GP0 02, DRAWENV isbg, ClearImage) clear the wide copy.  Frame dumps and the window show
  the wide copy; the window is sized for the wider aspect (`port_window_fit` with `port_window_fit_wide`; 24-bit
  movies and 512-wide modes stay 4:3).
- **Both renderers**: the software rasteriser draws into `wvram[]` (plot() writes through a target pointer); the
  OpenGL one into a second 2048x512 RGBA8 texture + FBO (`gpu_gl.c`: `Key.wide`, the vertex shader's `u_hw`,
  the `ws_*` hooks of `gpu_backend.h`: fill, copy down, upload, read back, present).
- **Culls** (`port/fixes.txt`, `port_prelude.h` `PORT_WSX` / `PORT_WSW` / `port_ws_cull` = pad, identity when off):
  the `x < 0x140` / `< 0x141` screen tests of the model drawers (modelDraw*, drawModel*, area 9 models) and sprite
  drawers (drawObjectSprite*, drawScreenSpriteObject, isQuadOnScreen, the i0nfo ones) become
  `(u16)(x + pad) < 0x140 + 2*pad`; the object on-screen tests (cullObjectToDrawList[Margin], ObjCullRegister,
  cullObjectPerspective[Wide]) get a margin too.  Ground, trees and objects then fill the side strips.  Note that
  `o->visible` feeds some object logic, so objects in the strips may be "active" earlier than on 4:3.
- **Object windows and edge spawns (2026-11-14)**: the object windows are in world units, and an object behind the
  screen plane moves less than one column per unit (measured: 0.81 in AREA00, 0.51 in AREA04 s0), so a margin of `pad`
  units let objects appear up to ~20 columns inside the strip.  The object windows (cullObjectToDrawList[Margin],
  ObjCullRegister, isObjectInView, isOnScreen) now take `PORT_WSO` = 2 * pad units (`port_prelude.h`), the AREA04
  perspective culls pad * k / 128 (k = the game's own depth ratio; its 4:3 margin assumes a projection that the
  measured one does not match).  isObjectInView also gates activation (KomaPigs, crawlers, spear pigs, eggs, flying
  bugs, AREA01 rope chains' drawing), so these start when the wide frame shows them.  The off-screen despawns
  (despawnObjectOffscreen[Margin]) keep their margin past the wide edges (+PORT_WSO), so nothing started in a strip is
  removed while it shows.  Per-object windows and spawn points at the 4:3 edges moved out by PORT_WSO: winged fork
  pigs (AREA03), the spiky lizards' reset window and their spawner (AREA03),
  AREA03's wind streaks and drifting translucent sprites, and AREA01's KomaPig drop-ins (they land 2 * pad units
  further out and walk in a little later; near the left room limit 0x3CA a left drop-in is skipped a little more
  often).  Gameplay timing changes only by that walk; nothing is spawned that the game would not spawn.
  Not changed: windows already wider than 16:9 needs (the spear pigs' [-224, 545), AREA06's [-200, 701)): widening
  the spear pigs' made one in AREA10 s0 start early and walk off before Tomba arrived (found by comparing runs), so
  activation windows are only widened where 4:3 + pad is not covered.  Gameplay positions, not screen tests: the
  jellyfish targets (AREA09), komaPigDropIn's "walked in" test, the rolling barrel's camera range.
- **Widescreen view limits** (`runtime/ws_exits.c` `VIEW`, 2026-12-14): on a frame wider than a room draws (32:9 most
  of all), the view camera (VIEW_CAMERA.pos[0], scratchpad 0xEC) is clamped at the end of `updateCameraScroll`
  (port/fixes.txt) so the wide frame's edge is where the 16:9 (or 4:3) frame's edge was at the room's limit, counted
  on Tomba's lane (1 unit = 1 column): the limit moves in by pad - edge pad.  Raising CAMERA_SCROLL.minX / maxX instead
  does not work: getCollisionPlaneAt drops the floor past minX - 0xAA and the 0x90 player clamp keeps Tomba from the
  exits.  `port_ws_side_margin` adds the same units to the player clamps, so he walks as far as on 4:3.  A row applies
  only when the frame's pad is wider than `drawn` (what the room draws past the 4:3 edge).  Measured with
  `tools/ws_survey.py` (WS=32:9 rooms + sweep) and the 16:9 frame at the limit above the 32:9 one, edges aligned.
  Not applied while the camera's window (CAMERA_SCROLL minX..maxX) is under 400 units wide (2026-12-21): such a window
  is an event's scripted pan, not a room (the narrowest VIEW room, the Phoenix Nest, is 590), and the pan waits until
  the camera reaches the window's end.  The Village's fog event (a00IntroEventScroll) pans 0x52E -> 0x4C0 in a
  0x4C0..0x52E window after its movie; at 32:9 the left limit held the camera at 1378 and the game never gave Tomba
  back.  Repro (PAL; Rev 0 with its addresses): debug select 0:0, Cross taps to close the talks, Tomba and the camera
  poked onto the roof (`800A6048:049E0000:4`, `800A604C:FEE20000:4`, `1F8000EC:04700000:4` for a few vblanks) so the
  event starts, then `8009C984:1:1` + `8009C930:3:1` for 5 vblanks (what the item does): CAMERA_SCROLL state goes 2 ->
  0 by vblank 3300 at 4:3 / 21:9 / 32:9 (it stayed in 2 at 32:9 before).
  The view limits, the balloons and the exits below count from the pad on the screen (`screen_pad`, 2026-12-23), not from
  `port_ws_cull`, which with the zoom action off (the launchers' default) is the zoom's wider one.  When the action
  changes the limit, the player clamps keep the old one until the camera gets to its new place (`held`).
- **A scripted actor that jumps out of the wide picture** (`port_ws_actor_fell`, `runtime/ws_exits.c`, called from
  `scriptActorJump` through port/fixes.txt; 2026-12-24).  A script can make an actor hop until `GetObjVisible` says it
  is gone, and asks only after a landing.  The object window is `PORT_WSO` wider on a wide frame, so Baron, crossing the
  Wobbly Wharf's bridge (AREA01 s2, script 0120.WSS), was still "visible" at his last landing, jumped past the end of the
  room's ground (x < 0), fell for ever, and the script never gave Tomba back.  Now, on a wide frame only, a jump is over
  once the actor is where `getCollisionPlaneAt` has no ground and 0x40 below the picture.  And that room's
  script asks with the 4:3 window (`port_ws_script_visible`, from op 0x8D in `execGameOpcode`): Baron is out of sight
  behind the hut by then at every width and wherever Tomba stands on the trigger (path x 336..470), and with the wide
  window he kept hopping there for 3 more seconds.  Control now comes back on the same frame as on 4:3.  Repro (PAL): debug select 1:2 on a
  new game, then hold Right from the entrance; before the fix Tomba stayed locked at every width
  from 16:9 up, with the zoom action on or off, and never at 4:3.
- **Widescreen exits** (`runtime/ws_exits.c`, `--ws-exits off` to compare; 2026-11-16): many side-view exits sit at
  the 4:3 screen edge when the camera is at its limit, so on a wide frame Tomba left the room well inside the picture.
  The exit tests are hard-coded in the area overlays; `tools/colview_exits.json` lists them (see "Collision view"),
  and its `"ws": [a, b]` marks the exits the port moves out by the pad (h0 / h1 + a / b * pad, at most 120 = 21:9's
  pad: wider, AREA00 s5 and AREA09 s0 went past what Tomba can reach).  In a room with such an exit, on that side only
  (port/fixes.txt, all `PORT2`; the matching build is untouched):
  - `tryStartItemInteraction` returns 0 (no exit) while Tomba is inside the 4:3 box but not inside the moved one
    (`port_ws_exit_hold`), so the exit fires at the same distance from the wide edge as on 4:3;
  - the camera clamps that keep him 150 (`cameraModeHandler6B`) / 0x90 (`cameraModeHandler6`, `updateCameraFollow`,
    `cameraClampAroundTarget`) units from the camera limit / centre add `PORT_WSL` / `PORT_WSR` (the pad there, else 0);
  - `getCollisionPlaneAt` carries the column at camera limit -/+ 0x80 on outwards (it returned nothing past -/+ 0xAA, so
    he fell short of the exit): `port_ws_whm_col` gives a copy with the floors, ceilings and filled blocks flat at their
    height at that edge pixel and without the walls (repeated as it was, a sloped piece and a wall came back every 8
    units: a sawtooth floor in AREA03 s1/s5).  The collision view draws that copy too (it is not in game RAM).
  In side view 1 unit is about 1 column at Tomba's depth (measured), so the pad in units is the pad in columns.
  Check: `python3 tools/ws_exit_sweep.py [--rooms A:S,...] [--all] [--ws 4:3,16:9,...]` puts Tomba 70 units inside
  each edge exit after the debug select and walks him out, reading `PORT_CVLOG=1` lines of the collision view
  (`CVLOG area section H Y D` per frame); a moved exit must reach the same room on the floor at every width.
  USA: `--version usa --exe build/port2-scus94236/tombi2 --data data_usa` (the USA copies of the clamps and of
  tryStartItemInteraction carry the same fixes since 2026-12-21; i386 only: the wasm2c build has no collision view).
  Walk limits are decided room by room, apart from the exits: a wide frame does not always mean wider limits.  The
  `WALK` table of `ws_exits.c` opens a side without a moved exit, per depth plane (lane), with the lane's scale in
  columns per unit: on a deeper lane the clamps' margin is scaled ((150 + pad) / scale - 150) so Tomba still reaches
  the wide edge.  On a WALK lane the WHM is carried on from the camera limit +- 0x80 like an exit side (the 4:3
  data's walls past it dropped); on the other lanes only past the room's own WHM end (+- 0xAA), so their walls stay.
  `OBST` raises the floor of the carried-on WHM over a span (an obstacle Tomba hops onto or over).  Rooms: AREA05
  s1/s3 right, both lanes; the back lane (0.835 column per unit) has the fountain as a 32-unit obstacle at H 306..346
  (the user's choice 2026-11-17: an obstacle to jump over, standing on it allowed; v0.5.9 let Tomba walk through it).
  Checked: front lane H 310 / 363 / 430 at 4:3 / 16:9 / 21:9, back lane 310 / 403 / 483, on the floor past the
  fountain.  AREA06 s2 right.  (A wider talk box for the AREA05 notice board, 2026-11-16, was dropped: the board is
  out of reach on the back lane and `--cut-content` moves its sign to the ground, so the change only widened that
  copy.)
  A lane that ends in a pit is not carried on as its edge column: AREA02 s1's back lane ends at the hatch down to the
  Underground Prison (a pit at x < 40, reached over the hut's roof; exit 1 fires in it at H < 30, Y >= -77).  With the
  exit moved and the column at the camera limit + 0x80 repeated (the pit plus the roof's left tip, a floor at -184)
  Tomba walked on air at the roof's height and never fell into the hatch (the user's report, 2026-11-17).  That exit
  keeps its 4:3 box and `LEDGE` (`ws_exits.c`) gives the lane, left of x 8, a plain block with its floor at -88 (the
  ground the fence stands on), so the pit stays where the picture has the hatch.
  Moved (each checked by a headless sweep that puts Tomba 70 units from the exit and walks him out, at 4:3, 16:9, 21:9
  and 32:9: same destination, on the floor; and reviewed room by room on renders): AREA02 s1 left (both lanes; the
  flowered village, AREA19 on the disc, runs as area 2 section 1 and so has it too), s5 right; AREA03 s1, s5 left;
  AREA04 s2 right; AREA05 s1, s3 left; AREA06 s1 right, s2 left (and its right side opened in `WALK`: the other
  agent's beach strips, ws_backdrop_mermaid.inc; not walk-tested: after the debug select the mermaid's dialogue never
  closes, so only the collision view was checked: floor to both wide edges); AREA18 s1 both sides (the left one once flag 0x8009CDED is
  set, as on 4:3).  Kept at 4:3 after review:
  - exits through a door, which stays where it is however wide the room gets: AREA00 s5, AREA01 s4, AREA03 s3,
    AREA09 s1, AREA10 s3 / s7 (left; the wall the door is in ended just past 4:3: "Trick Village's left end" below);
  - the AREA09 s4 / s5 stairs: the stair leaves the frame at the top or bottom edge about where the 4:3 edge was, so
    following its slope out to the wide edge took Tomba off the picture before the exit (tried: the repeated WHM column
    carried the slope on and the exits' Y tests were lowered; it worked, but he left the frame upwards);
  - rooms narrower than the wide frame (black or rock past the exit): AREA00 s3, AREA02 s2, s4, AREA04 s4-s18, AREA09
    s2, AREA11 s1, AREA16 s2, s3, s5, s6, AREA17 s3-s5, AREA18 s2;
  - edge exits the sweep could not reach (Tomba held by an event or dialogue after the debug select): AREA00 s4,
    AREA01 s1-s3, AREA03 s0, s2, s4, AREA04 s1, AREA06 s2, AREA09 s0, s3, AREA10 s2, s3 / s7 right, AREA19 s1; an exit
    moved out of Tomba's reach would trap him, so these wait for a check in play.
- **HUD** (`drawHud`, fixes.txt): lives, vitality and weapon move left by pad, the AP counter right by pad (anchored to
  the wide frame's edges).  Other HUDs (race, item gauges, menus) stay at their 4:3 place, centred.

- **Title background** (on by default; `--title-bg off`; `--title-bg FILE`, PNG / JPG): the title screen's landscape
  is 320 columns, so the margins of a wide frame were black.  They are now drawn from the landscape itself
  (`runtime/titlebg.c` `gen_pixels`, gated by the ordering-table node titleLogoDraw marks, fixes.txt):
  `runtime/title_wide.inc` is a run table of picture coordinates (267 columns per side, enough for 32:9; no pixels),
  and each margin pixel is the palette colour of the landscape pixel it names, read from VRAM (page at (0,0), CLUT at
  (128,511)), so the game's fades apply.  The table is used only when the FNV-1a hash of the page's 320 x 240 indices
  is the known one (PAL Rev 1 and USA share it; another picture logs "not the known landscape" and keeps the black
  margins).  `tools/title_wide.py` makes the table: a hand-made collage (pieces of the landscape shifted or mirrored,
  joined along graph-cut seams or the outlines of bushes and hills; the sky next to both edges cross-faded, each
  faded pixel being the sky pixel of the nearest colour); it needs numpy, Pillow and PyMaxflow and `--png` writes the
  wide picture for review.  `--title-bg FILE` still puts a user-supplied wide picture there instead (not shipped:
  game art): its full height is the game's 240 background rows, its centred 56.24 % the game's 320 columns (measured
  on a 2000x848 picture); wider than the picture is black.
  Either is written at the wide plane's rows (`WSS`: 128 up once `--zoom-out` is given, as both launchers always do).
- **Rewilded logo** (experimental, off by default; `--rewilded-logo`, PAL and USA): the port's own logo, "Tombi! Rewilded"
  ("Tomba! Rewilded" on the USA disc), in place of the disc's on the title screen (`runtime/rewilded.c`).  The logo is the
  port's drawing: `runtime/rewilded_logo.inc` holds outlines only (`tools/rewilded_logo.py` makes it from the two SVG
  files), painted at start-up into the title's logo page (8 bpp at VRAM (256,0), CLUT (128,510)) and drawn as one sprite
  through the game's own `titleDrawSpriteRecs`, so the bounce, `--fps` and the shaders apply; with OpenGL and
  `--internal-res` above 1 the sprite samples the drawing painted at that resolution (a `PortTexRep`, `gpu.c`).  A
  translation with a title logo of its own (Armenian, Russian) keeps it; the pale logos behind the load / save screens
  and the Japanese discs are not changed.  Launchers: PC "Patches and mods", Android "Extras", in one
  section with Tombi! 2's 3D models.
- **Scenery across a section change** (`runtime/ws_scenery.c`, 2026-12-31; dimx, Steam forum): the Village of All
  Beginnings and the Forest of 100 Flowers are one scrolling room cut in sections; walking over a boundary removes the objects of
  one section and creates the next one's.  Records with a negative section (~s) live in both s and s + 1: the game marks so
  what a 4:3 frame shows from the other side, so in a wider or zoomed-out frame a tower, pumpkins or plants vanished or
  popped up at the crossing.  With extra columns the scenery (layers 3, 4, 8, whole chains) within 230 + 1.5 * pad of a
  boundary lives in both sections too; the neighbour's part is created a vblank later and only while the pool
  keeps 24 objects free.  Boundaries: area 0 0|1 (X 0x4ED), area 1 0|1 (X 0xB6E).  Left out: area 0 1|2 (section 1 leaves 14
  objects free of 200), so vines can still pop there at 32:9 or zoomed out; actors and pickups anywhere.  Nothing
  changes at 4:3.  `-v` logs the free objects at each crossing; `--log-pop` compares what is drawn.
- **Background blocks** (`callAreaModelLinkHook`, fixes.txt -> `port_ws_area_model_link` in
  `runtime/main0_handwritten.c`): the area background is one model in RAM split into 80-unit-wide blocks; a per-area
  hook picks the blocks around the camera X each frame (nothing streams from CD).  The hook is run again with the camera
  X moved 2*pad+40 each way (in steps of at most 160 units, so 32:9 leaves no gap) and the extra blocks are merged into the list (cap 88), so the edges no longer pop in.  Drawing only.
  Areas 0, 1, 2, 3, 7, 9, 10 (2026-11-14: 9 and 10 added).  Some hooks also animate palettes / copy VRAM from
  counters kept in the list (AREA03 s2/s3, AREA09 s0, AREA10 s1/s5, AREA14 s3/s6): the extra runs fill a zeroed
  copy of the list and `port_ws_dry` (`shims/gpu.c`) turns LoadImage / MoveImage into no-ops while they run, so the
  uploads happen once, from the game's own run (AREA03 s2/s3 still run only their selection, area3_blocks).  AREA04
  s0-s3 select by a view-frustum test, not by camera X: its corners (x = +-z * 220 / 544) widen to
  220 + pad (fixes.txt, area4ScriptOpSetQuad).  AREA06 s0 (selects by GVARS+0x48, not the camera X; no pop seen), 13, 14, 18 (one
  block, the whole room) need nothing.
- **Room ends** (`runtime/ws_edge.c`, called from `port_ws_area_model_link`; `--ws-edge off|on|all`): a room's
  model stops where the 4:3 camera stops, so past its first / last sector a wide frame showed the clear colour (the
  ground and the tree line of the first room ended in mid-air on the left).  Once per room model and end, one extra
  sector is built in the model's own format (FT4 / GT4 packets) and added to the draw list while one of the end's four
  outermost sectors is listed (those four are then all listed: the game's own selection leaves the outermost out), so
  the game's drawer, GTE and culls draw it.  It carries the model on: every free edge of the end's silhouette that
  faces outwards is extruded along X in pieces of at most 80 units, keeping the edge's height, depth, colours and
  texture rows; along X the texture goes on at the polygon's texel density and wraps inside the tile that material
  uses in the room (the union of the U ranges of the polygons of the same page, palette and rows that share a texel
  column: 58 texels per 64 units of grass, 64 per leaf card).  Nothing is mirrored or stretched.  Extruded: an edge
  with nothing of the model further out at its depth and height, of a polygon that does not face sideways and is a
  surface that goes on (ground-like, |n.y| >= 0.5, starting a chain of three or more polygons joined edge to edge; or
  a polygon whose texture rectangle another polygon uses too: a tile).  The outermost ground edges give the end's
  line per depth; cards and risers count only at or past it (16 units of margin), so a house, a roof or a tree that
  stands inside the 4:3 picture keeps its outline.  Reach: 3 * pad + 96 units.  Enabled per (area, section, end)
  after a look at the result (`ROOMS`): AREA00 section 0, left end (17 edges, 143 quads at 21:9; the 4:3 centre of
  the frame stays pixel-identical, 4:3 runs untouched; software and OpenGL).  `--ws-edge all` turns it on for every
  room of the block-list areas (0, 1, 2, 3, 7), for checking the next rooms; `-v -v` lists the edges.
  **Props** (`PROPS`): a prop of the room stood again past its end: the model's polygons inside a box, on the given
  texture pages (and palette, when given), are copied into the end's sector moved by (dx, dy, dz), per range of strip
  widths.  The first room's big apple tree is round and 344 units wide, more than a 16:9 or 21:9 strip without
  hanging over the pig house; at 32:9 the whole tree (59 polygons) stands far enough out that its crown stops at the
  house.  (16:9 / 21:9 had a stand of bare trunks there, the apple tree's and the hut tree's, dropped 2026-11-17 at
  the user's request: seen from the back lane they were trunks standing in mid-air; the fence closes the way.)  (A box that cut the tree in depth left a flat dark crown: the front
  leaf clusters start at z -3.)
  **Forest of 100 Flowers, right entrance (AREA01 s1), right end** (2026-11-17; `ROOMS` flag `props_only`: nothing is
  extruded, only `PROPS`): the "stone house" with the cave door to the Dwarf Village is a hollow rock of the room's
  own model (page 0xe, palettes 780b front / 784b back, 91 polygons, x 4050..4305, front wall at z 45) on a straw
  platform that ends with the model at x 4347.  At 4:3 the frame ends on the rock's front; a wide frame showed its
  right side and the sky.  The whole rock is stood again 216 units to the right (432 too from 21:9 on), front flush
  with front, so the wall goes on; over the dark stone the door stands in, each copy gets the wall quad left of it
  (a copy has no door).  The planks and both fence rows are repeated every 64 units, the straw front every 43, and
  the planks' back row once more under the copies' wall (the wall's foot stands 2 units above the planks and the sky
  showed through).  At a right end a `PROPS` box is in world x.  In the wide frame the last 3 columns of the 4:3
  centre change (the rock's side face is now covered); 4:3 runs are untouched; the exit at H 4251 is the same.
- **3D room walls** (`runtime/ws_room3d.c`, called from `port_ws_area_model_link`; the approved rooms by default;
  `--ws-room3d on` = every room of its table, `--ws-room3d-rooms 4:10,4:11,...` = exactly those, `--ws-room3d off`;
  2026-11-17): the Haunted Mansion's side rooms AREA04 s10, s11, s15 and s19 (debug select sections A, B, F, 13) are
  real 3D: one WMD block each (table count 1, the list holds that one block; s19 is s10's model with every polygon
  gouraud and tinted, s11's model holds two rooms one above the other, y -1170..-810 purple and -330..30 green),
  drawn by `drawAreaModelList` / `drawModelUnlit` through an unrotated camera (VIEW_CAMERA identity, T = (-160, ty,
  544), H 544, OFX 160: screen x = 160 + 544 (x - 160) / (z + 544); ty 95 / 932 / 124 / 116).  Cause of the black
  sides: missing geometry, not a cull.  The stone wall facing the viewer ends on both sides in a straight vertical
  line of free polygon edges just past the 4:3 frame: x -45 / 375 at z 45 in s10 and s19 (screen x -29 / 359: 24 and
  14 black columns at 16:9), x 0 / 344 at z -45 in s11 (-14 / 361: 39 and 12), x 0 / 360 at z -45 in s15 (-14 / 378:
  39 and none at 16:9, 106 / 62 at 21:9).  Evidence: `PORT_WSXTRA=300` (culls 300 columns wider) draws the very
  same primitives (PORT_PRIMLOG line counts 203 / 175 / 196 / 215 with and without, frames identical), the model
  drawers' screen tests are already `PORT_WSX`, and the parsed model's x range is exactly those lines; nothing else
  (floor, ledge, objects) reaches the sides: the wall covers the whole height there.
  Method: per side, the wall's end is the line x carrying the most free front-facing vertical edges (edges of one
  polygon only, both vertices at that x, the polygon inwards; s11's door and grille boxes at x 1 / 346 lose to the
  wall's 760 units of edge).  From every edge the wall goes on outwards in its own plane as columns of facets (48
  units wide; the first line is the edge's own vertices, so no crack; the other vertices moved by a hash of row
  height and column, up to +-12 along x and a quarter of the shorter neighbouring row, at most 16, along y; a cell
  is a quad or two triangles), far enough to cover the frame at the wall's depth (16:9: 1-2 columns, 21:9: 2-3,
  32:9: 6).  Colours: the model's own flat per-polygon colours (the wall is faceted by colour, FT / equal-coloured
  GT): the facet next to an edge takes the colour of the polygon it continues, so the join is one more facet line
  and not a change of tone; the others the colour of an edge polygon at most two edges up or down the same run (each
  side and each of s11's two rooms keeps its own light: s10's right is darker than its left in the model).  Texture:
  the wall's page and palette (tpage 0xF, CLUT 0x784F), each facet its own piece of the stone tile (the UV box of
  the polygons using them, u 0-62 v 120-174, read from the model), unrotated or turned a quarter, 9 texels per 16
  units (measured median 0.51-0.57 texels per unit).  The block is in the model's format (FT3 / FT4 / GT3 / GT4
  groups, the kind of the polygon the colour comes from) and is added to the area list, so the game's drawer, GTE,
  NCLIP (winding copied from the edge's polygon), culls and ordering table draw it.  Rebuilt when the model's bytes,
  the strip width or the camera change (FNV key per frame).  Integers only, every random value a hash of the
  position in its own statement; a wider strip starts with the narrower one's columns.  Nothing mirrored, no object
  invented.  Checked (software, frames 100-2000 of the select run): default (flag off) 16:9 frames and 4:3 frames
  with the flag on byte-identical to before; with it on the 4:3 centre of every 16:9 frame identical, no black pixel
  left in the strips; AREA04 s0 and s12 identical on / off; 21:9 and 32:9 covered; OpenGL (xvfb) covered, its 4:3
  centre identical on / off (GL and software differ by the usual texture rounding, in the strips as in the centre);
  i386 = wasm2c whole frames (`build/wasm/tombi2w`: the four rooms at 16:9 and 21:9, 20 frames each, s10 at 32:9);
  walking out of s11 / s15 into the next room fine; s11's lower room only seen with a debug camera (ty forced to
  92).  To approve a room: `approved` = 1 in its ROOMS entry.  Weak points: the join is a straight vertical facet
  line (the model's own edge, outside 4:3); the new facets lie in one plane (the model's vertices wander +-8 in z,
  invisible with flat colours); at 32:9 the 6 columns show the grid's regular pitch a little.
  **The other twelve rooms** (2026-11-16; in `ROOMS` with `approved` = 0: previews, seen with `--ws-room3d on` or
  `--ws-room3d-rooms 4:5,4:17,4:18,...`): s4 Sunny Room, s5 / s17 / s18 the thief's rooms (s15's model in three
  tints), s6 Swimming Room, s7 Keyhole Room, s8 Hiding Room, s9 Room of Tribulation, s12 Trap Room, s13 Trick Room,
  s14 Sun Torch Stand, s16 Shadow Room (s4's model).  All sixteen rooms s4-s19 have the same structure (table count 1,
  one listed block, a front wall that ends on both sides in a vertical line of free edges: x 0 / 360 in s5, s17, s18,
  -41 / 360 in s4 and s16, 0 / 700 in s6, 0 / 640 in s7 and s13, -5 / 355 in s8, 0 / 464 in s9, 0 / 680 in s12,
  -45 / 375 in s14), but their cameras scroll (CAMERA_SCROLL minX..maxX 160..177 up to 160..530; s7, s8, s13 also in
  Y), so the missing wall shows at the camera limits: a whole black strip on the left at the left limit (39 columns
  at 16:9) and 16-43 black columns on the right at the right limit; s4's are white (its clear colour is white: 16
  columns at the right limit, no cull); s14 9-11 columns on the left.  The same code does them; what it gained:
  (1) the columns are counted for the camera of each frame (the block is rebuilt when the camera X changes; a wider
  need starts with the same columns, so nothing jumps while scrolling);  (2) a camera turned about Y: the rooms'
  camera turns a few degrees now and then (seen in s14 and s7 after the player stops past the camera limit:
  VIEW_CAMERA m00 4081-4095, m02 +-69..351) and the code used to give up on any rotation (strips black for those
  frames, in the four approved rooms as well); now a pure Y rotation (m00, m22 >= 3900) is taken and the columns are
  counted by projecting the outer line with the frame's matrix;  (3) s13's left end is not one wall: the front wall
  from y -520 to -187 at z -45, then the room's back wall (z 45-47, another palette) down to y -11, then a cut
  corner (a free slanting edge to (71, 60): a black triangle in the 4:3 picture too, bottom left at the lowest
  camera).  Edges one under the other count as one run only when they meet at the same depth (24 units), so each
  part goes on at its own depth with its own colours and row lines; a facet takes the page / palette / tile of the
  polygon its colour is from when that differs from the wall's; the line is carried on to the model's bottom along
  the cut corner and the corner itself is closed with one facet of the polygon that owns the slanting edge (the only
  thing drawn inside the 4:3 columns, and only at 16:9 or wider).  Checked (software, i386): the debug select run
  plus a flight to both camera limits of every AREA04 section 0-19 (`tools/ws_survey.py`-style sweep, 20 frames
  apart; s7, s8, s13 at three heights): no strip column of one flat colour left at 16:9 or 21:9; default-flag
  16:9 / 21:9 frames of s10, s11, s15, s19 and 4:3 frames of the twelve (with the flag) byte-identical to before;
  i386 = wasm2c on whole frames (354 frames at 16:9, all twenty sections and both limits; 74 at 21:9); OpenGL
  (xvfb) covers the strips in s5 and s13 at the spawn view.  Weak points: the join line as above; s13's low left
  corner is new wall where the game had a hole; the lower room of s11 and other story states were not visited; a
  rebuild per frame while the camera scrolls (parse + edge search, about a million integer steps).
- **Haunted Mansion exterior backdrop** (AREA04 s0-s3; fixes.txt `updateStormBackdrop`, `drawCategory7Objects`;
  with `--widescreen`, no flag; 2026-11-16): the trees and lake behind the mansion are eight 64-wide sprite columns
  on a 512-column cycle (`updateStormBackdrop` `place`: x = (column - scroll + rotY) mod 512; the column at 384..448
  is skipped, x > 448 wraps to x - 512), so they cover s - 64 .. s + 384 for s = 0..63: at 16:9 up to 53 columns of
  the purple clear colour in the left strip (17 at s0's spawn) and a few on the right, more at 21:9.  With
  widescreen no column is skipped, each is registered with its period (`port_ws_backdrop_period`, as AREA01 /
  AREA09) and the kind-4 drawer (`FUN_8011e778`, drawArea4Kind4Sprites) goes through `port_ws_cat7`, which draws a
  column again 512 to the left / right where that lands on the wide frame.  4:3 untouched; no flat column left in
  the sweeps of s0-s3 at 16:9 and 21:9.
- **3D room floors** (`runtime/ws_floor3d.c`, called from `port_ws_area_model_link` for GAME 18; preview, OFF by
  default; enabled by the same flags as the walls above: `--ws-room3d-rooms 18:1`, or `--ws-room3d on`; 2026-11-16):
  AREA18 s1, the Y crossing (debug select AREA 12 hex, section 1), is real 3D like the Mansion side rooms: one WMD
  block (245 polygons: 1 FT3, 58 GT3, 186 GT4, texture page 0xF), the same unrotated camera (T = (-160, 120, 544),
  H 544).  Cause of the sky beside the walls and under the floor at 16:9: missing geometry, not a cull
  (`PORT_WSXTRA=300 PORT_WSBLK=600` gives the very same frame; the model drawers' tests are already `PORT_WSX`).  The
  model is as wide as 4:3 needs: the two stone walls run from the tower (z 340) towards the viewer and end at
  x -65 / 385, z 135 (screen x -20 / 340: 33 sky columns per side at 16:9); the floor's rows end in free edges that
  run in depth: the path band and the dark grass behind it at x -65 / 385 (screen -85 at the band's front edge, -44 at
  z 55), the grass slope in front at x 3 / 317 (z -55..-95, screen -15..-30) and x 25 / 295 (z -95..-145).
  Method, read from the model per side: (1) the wall's end is the (x, z) carrying the most free vertical edges of
  quads running back and inwards (6 per side: the four brick rows, the foot row and the layer lying on it); each of
  them goes on towards the viewer along its own two edges (direction, the slope of the wall's top, the rows) with its
  texture starting again as at the model's own joint between the two wall segments, and the colours of its end; it
  stops at the near end of the floor polygon the wall ends on (z 55: the path passes in front of the wall).  (2) A
  floor row is a free edge at one x, polygon inwards, both ends outside the 4:3 picture; it goes on outwards as cells
  of the edge polygon's width with the edge's own heights and vertex colours at each depth, textured by the edge
  polygon's own mapping moved one period inwards: the period is how far the model goes on with that very mapping
  (the path: 180 units = four cells, so the path texture is laid again as a whole; the grass: one cell, repeated as
  the model repeats it).  (3) The row the wall now stands on is filled up to the wall's line only (one triangle).
  16:9 adds 13 polygons per side, 21:9 23.  The block is in the model's format (GT3 / GT4, the model's CLUT, page and
  command bits, winding from the camera-space sign of the source polygon) and is added to the area list; rebuilt when
  the model's bytes, the strip width or the camera change.  Integers only, no random values; nothing mirrored (the
  right arm of the path is the game's own mapping of that side), no object invented, only the model's texture pieces
  and colours.  Everything new lies outwards of edges that are outside the 4:3 picture.  Checked (software, select
  run with a walk left and right, frames 1400-2500): 4:3 with the flag on and the default 16:9 / 21:9 frames
  byte-identical to before; with it on the 4:3 centre of every 16:9 / 21:9 frame identical to the default one, no sky
  pixel left under the floor line in the 16:9 strips (2103 before); OpenGL (xvfb) the same, its 4:3 centre identical
  on / off; AREA04 s10 / s15 and AREA18 s2 identical.  To approve: `approved` = 1 in ROOMS of ws_floor3d.c.
  Weak points: at 21:9 and wider the walls end at z 55 (screen x -60 / 380), so beside them there is sky above the
  path, which runs on to the frame's edge with the grass in front of it (the walls would have to cross the path to
  reach the frame's edge); the path texture's own grassy left end shows once where the model ended (x -65 / 385:
  outside 16:9 except for a 5-column sliver, visible at 21:9) and again every 180 units at 32:9; the slope's last
  row (z -145..-195) is below the picture and is not extended.
  *Turned walls and floor light (2026-12-15, the user's calls at 32:9).*  At its near end (z 55) each wall now turns
  and runs outwards, parallel to the path, to the frame's edge (`turn_wall`): every wall polygon goes on from the
  corner with the heights it ends with, in pieces as long as the polygon, drawn with that polygon's own texture,
  palette and end colours, the texture starting again in each piece.  Each wall keeps its own stone: the lit left
  wall its beige bricks (u 0..90, palette 0x7813), the shaded right wall its weathered grey blocks (u 96..181,
  palette 0x7853).  Rejected on the way: the left bricks copied to the right, and the same in the right wall's tone
  (the user: replicate that wall's texture, do not assume it); alternate pieces run backwards show mirrored figures.
  The new floor cells' vertex colours vary with the position (`floor_light`, +- `FLOOR_SWING` / 256, 0 at the
  model's edge; half of it on the turned walls), so the one grass cell does not repeat the same tones along a wide
  strip.  To look at a texture, dump the VRAM words with `PORT_VRAM_RAW=FILE` and `--dump-vram` (the PNG drops bit
  15, which breaks 4-bit texels).  Checked (PAL, software, debug select): i386 = arm64 code at 4:3 / 16:9 / 21:9 /
  32:9, and the narrower frames equal the centre of the 32:9 one.
- **Evil Pig rooms** (`runtime/ws_pigs.c`, called from `port_ws_area_model_link`; previews, OFF by default;
  `--ws-pigs on` = every room of its table, `--ws-pigs-rooms 14:0,14:2,...` = exactly those, `--ws-pigs off`;
  2026-11-16): the Evil Pig battles are the eight rooms of AREA14 (overlay X014; debug select area E, sections 0-7:
  the select drops Tomba straight into the pig's intro talk, Cross walks through its pages and the fight starts; the
  section indexes `EVIL_PIG_ATTACK_HANDLERS`: 0 PhoenixMountain, 1 BaccusVillage, 2 TrickVillage, 3 LavaCaves,
  4 FlowerForest, 5 DeepJungle, 6 HauntedMansion, 7 the real Evil Pig).  Each is one WMD block, the whole room, drawn
  through an unrotated scrolling camera (H 544, screen x = 160 + 544 (x - cx) / (z + 544), cx / cy inside
  CAMERA_SCROLL minX..maxX / minY..maxY; s7's is pitched).  Surveyed by flying Tomba (`--sweep-x`, `--sweep-fly`) to
  both camera limits at every height, with `PORT_WSCLEAR=7C1F` (research, `shims/gpu.c`: the wide copy is cleared with
  that colour, so the pixels no primitive covers can be counted in the dumps): with the camera at a limit the wide
  frame looks past the model's end.  Uncovered strip pixels at 16:9 / 21:9, worst frame: s0 3914 / 17003 (black
  pieces between the rocks, both ends), s2 11106 / 26114 (a whole flat dark-blue strip, both ends), s5 1275 / 7996
  (the stone pillar that closes each end stops 5-15 columns short), s3 0 / 7028 and s6 0 / 12356 (only 21:9 and wider
  look past their ends); s1 none; s4 and s7 only their sky, which is the clear colour by design (the gradient and
  cloud cards span the frame).  Cause: missing geometry, not a cull: `PORT_WSXTRA=300` gives the same counts in every
  frame of the sweep.  (2026-12-25: at 32:9 s1 looks past both ends too; it is in the table since.)
  Method (the header of the file has every rule): per side, the model's end is its free polygon edges (edges of one
  drawn polygon; NCLIP-culled polygons do not count) at most 48 units inside the 4:3 frame's edge with nothing of the
  model drawn just outside them; from each the surface goes on outwards along x at the edge's depth as columns of
  facets (first line = the edge's own vertices, the others moved by a hash; column = the median reach of the end's
  polygons); a straight upright line of free edges is a cut wall and goes on whatever is behind it; an upright
  rectangle (a pillar block, a backdrop card) goes on as itself, same width and texture rectangle, so period and
  phase hold; other facets take the texture rectangle of an end polygon about a column wide (texel size kept, never
  mirrored, no see-through texels: the palette is read from VRAM) and gouraud colours of the end's vertices near
  them; run ends get a 96-unit skirt; the caves (s0, s2, s3, s6) get a rock wall of the same facets behind
  everything for the gaps left.  Every new vertex lies outside the 4:3 frustum of the camera at its limit, so
  nothing a 4:3 frame can show changes, and the gaps the game itself has (black between the rocks of s0, between
  the lava curtains of s3, under the floor's front edge of s2 with the camera at its lowest) stay as they are, also
  where they cross into the strip.  One extra block of 20-250 facets per side in the model's format (FT3 / FT4 /
  GT3 / GT4), rebuilt when the model's bytes, the strip width or the camera range change.
  Checked (software, the sweep: 833 frames per aspect; a played fight: Cross through the talk, then left / right
  with jumps, 245-392 frames): uncovered strip pixels with the camera at a limit 0 in s3, s5, s6 and at s2's right
  end at 16:9, 21:9 and 32:9; left: at most 249 in s0 and 346 in s2, only with the camera at its lowest, where the
  gap runs on from the 4:3 picture (the room's own); the 4:3 centre of every 16:9 and 21:9 frame identical on / off
  (magenta clear and normal); 4:3 runs identical on / off; default (no flag) = `--ws-pigs off` = the build before
  this (the main checkout's binary); i386 = wasm2c whole frames in the played fights at 16:9 and 21:9 (the five rooms, both limits reached);
  OpenGL (xvfb, 16:9, the five rooms flown to both limits): 0 uncovered strip pixels at the limits.  Gameplay is
  untouched (drawing only; the pig still picks teleport points on the 4:3 screen).  To approve a room: `approved`
  = 1 in its ROOMS entry.  Weak points: the continued rock is the end's own facets again, so at 21:9 / 32:9 the same
  texture rectangles show several times and some facets are stretched (s6's right end, s2's left wall); s5's
  pillar repeats its outermost block, vine included; at 32:9 the columns' regular pitch shows; a 4:3 gap that
  crosses the frame's edge ends on a straight line there when the camera rests at the limit.
- **Trick Village's left end** (`runtime/ws_trick.c`, called from `port_ws_area_model_link` for GAME 10 after the
  extra block runs; preview, OFF by default; `--ws-trick on` = every room of its table, `--ws-trick-rooms 10:3,10:7`
  = exactly those, `--ws-trick off`; 2026-11-17): AREA10 s3 (the cursed village: night, flooded) and s7 (the purified
  one), debug select area A sections 3 and 7.  One WMD model of 150 blocks (3633 / 3024 polygons), drawn through an
  unrotated scrolling camera (T = (-cx, -cy, 544), H 544; CAMERA_SCROLL minX..maxX 118..1860, minY..maxY -1200..-120).
  With the camera at its left limit a 16:9 frame showed 30 columns of sky (black in s3) beside the pink wall and the
  grass blocks under it, the whole height of the room (uncovered left-strip pixels, `PORT_WSCLEAR=7C1F`: 5493 at
  16:9, 16841 at 21:9, both sections).  Cause: missing geometry, not a cull and not an object window:
  `PORT_WSXTRA=300 PORT_WSBLK=600` draws the very same frame, and the parsed model ends there.  What the picture
  shows as a big pink round tower is not a cylinder in the model: it is the level's left wall with the door in it (the
  left exit "through a door" above).  Its side runs in depth (z -45..585) with a cove profile (x 22 at y -1160 down to
  0 at y -1016) under a flat top at y -1160, the grey stone "ribs" are the door's frame (jambs at z -45..-35 and
  35..45, a recess to x -33 between them), and the face towards the viewer (z -45) is five rows of one quad each, 50
  units wide, their left edge following the same profile (x -28, -34, -41, -46, -50, -50): with the camera at 118 the
  4:3 frame's edge is at x -29 there, so the face is exactly as wide as 4:3 needs.  Under it the wall of grass blocks
  (z -45, one quad of x -50..0 per row, 18 rows down to y -54), the stone at the bottom (z -75), and in front the
  see-through water sheets (z -85, x -50..5; from y -960 in s3, from -144 in s7) with their surface: all end on the
  line x -50 (screen x -23 at z -45, -39 at z -85).  Nothing round is cut, so nothing is closed round: the level ends
  in this wall, and the wall goes on.
  Method (the file's header has every rule), read from the model each time, no coordinates in the code: a free edge
  (of one polygon only) on the left of a polygon whose plane holds the x direction, both ends outside the 4:3 frustum
  of the camera at its left limit and at least one inside the wide one, is swept to the left in the polygon's plane
  with its heights, depths, vertex colours, command bits (the water stays see-through), page and palette.  The
  texture goes on with the polygon's own mapping (texels per unit from its edges along x: 0.96 the pink wall, 1.25
  the grass blocks, 0.56 the water) inside the tile that material uses (the union of the U ranges of its polygons
  that share a texel column: 184..253 pink, 144..207 grass, 192..255 water), and at the tile's end it does what the
  model does in that very row: the polygons following the edge's polygon inwards in its plane show whether the tile
  starts again (the water, every 109 units; 13 of the 18 grass rows) or is laid flipped (the other 5 grass rows, the
  top one among them, and the bottom stone: the model itself lays those tiles alternately flipped, as the 4:3 picture
  shows).  The pink face has no polygon beside it in its plane: its tile starts again, never flipped, from the column
  of the tile's far half that goes best with its first one (3 x 3 texels each side, squared differences over the
  rows; here the tile's own last column, 253).  A piece ends where a vertex reaches the tile's end, so the pieces do
  not depend on the strip's width.  Polygons whose texture rectangle holds see-through texels are left alone (the
  tree crown card at z -74, which covers the frame's top to screen x -165: a crown ends where it ends).  One block
  of FT4 / GT4 packets (37 quads in s7 at 16:9, 52 in s3 with the water, 78 at 21:9), rebuilt when the model, the strip width or
  the camera's limit change, added to the list while the camera is within two frame widths of the limit.  Integers
  only, no random values.
  Checked (software, i386; the debug select, then a flight to the left limit with the camera at y -1100, -1092 and -1048, and in s7 a
  walk off the ledge for the lower camera): uncovered left-strip pixels at the limit 0 at 16:9 and 21:9 in both sections; the
  4:3 centre of every 16:9 / 21:9 frame identical on / off (36 frames per section and aspect on the way to the
  limit, 49 of the lower walk); 4:3 runs with the flag on and the default 16:9 frames byte-identical to the build
  before this; AREA10 s1, s2, s5, AREA00 s0 and AREA09 s0 identical on / off; a 21:9 frame starts with exactly the
  16:9 columns and a 32:9 one with the 21:9 ones (rows clear of the HUD); OpenGL (xvfb, 16:9) covers the strip, its
  4:3 centre identical on / off; i386 = wasm2c whole frames (`build/wasm/tombi2w`: 36 frames per section at 16:9 and at 21:9, the 49 of the
  lower walk).  To approve a room: `approved` = 1 in ROOMS
  of ws_trick.c.  Weak points: the pink tile is not seamless when it starts again (its blotches touch its right
  edge and not its left), so the join at x -50 (7 columns inside the 16:9 strip) cuts two pale blotches on a
  straight line, faint at 1x and 2x, and at 21:9 / 32:9 the tile shows again every 72 units (the model's own way
  with this texture, flipped tiles, joins without a line but is a mirror); the grass rows that start again show the
  tile's own seam every 50 units, as the model does further right; at 32:9 the crown card ends at screen x -165 and
  left of it the wall's top edge (y -1160, its dark top row) stands against the sky; the camera's lower range in s3
  (under water) and its top (-1200) were not reached headless: the rows there are built by the same rule but were
  not seen; s3's lower rows were only seen from the ledge (the water's surface strip).
  **The mountain's right end** (the same file, 2026-11-17; previews, OFF by default: `--ws-trick-rooms 3:1,3:5` or
  `--ws-trick on`; from tools/ws_survey.py: "the cliff stops 7 columns before the wide edge"): AREA03 s1 (Stormy
  Mountain 2) and s5 (Phoenix Mountain 2, the same room purified), debug select area 3 sections 1 and 5.  One WMD model
  of 41 blocks, unrotated scrolling camera (H 544, CAMERA_SCROLL maxX 5430; at that end minY..maxY -2690..-2309).  With
  the camera at its right limit a 16:9 frame showed the clear colour (grey in s1, sky blue in s5) right of the cliff
  over the whole height, 7 to 19 columns wide and ragged, and the far rock card behind it.  Cause: missing geometry,
  not a cull: `PORT_WSXTRA=300 PORT_WSBLK=600` draws the very same frames, and the parsed model ends there.  The cliff
  is not a flat face but a relief: columns of facets about 45 units wide, alternately out (z -50) and in (z -60), the
  columns that turn away darker (the model's vertex colours), each half of the rock tile wide (page 0x10, CLUT 0x794F,
  u 0..45), so it repeats every two columns; its last line is a zigzag of free edges at x 5599..5616, while the 4:3
  frame's edge is at x 5575 there.  The straw ledges cut into it (the floor at y -2464, z -55..45; its fringe, a
  cut-out strip at z -45, and the lip under it, laid over the rock as a second layer of the same quads) end on
  x 5608.  Further up the mountain's top is a narrow tower with sky on both sides inside the 4:3 picture as well
  (the back wall at z 45 ends at x 5553..5569): nothing is cut there, nothing is added.
  Method: `ROOMS` has an `end` (the right end is read as the left end of the mirrored model, so every rule above is
  the same code) and a `relief` flag.  In a relief room, a free edge of a quad B whose plane does not hold x (the
  same tests: left of its polygon, outside the 4:3 frustum of the camera at its limit, inside the wide one; a second
  layer over the same quad does not count as a neighbour) is carried on with the model's own two columns: with I the
  quad's opposite edge and A the quad across it (J its far edge), one period further out (the median of O - J along
  x: 76 units) stand B moved by the period, unchanged, and A moved by the period with its far edge laid on the end's
  own vertices (no crack), each with its own texture rectangle and vertex colours; again every period until the wide
  frame is covered (16:9: one period, 33 quads; 21:9: two).  So the tile starts again where the model starts it, the
  row lines keep their zigzag and the light changes column by column as before.  The fringe (a plane that holds x)
  goes on by the sweep; in a relief room a cut-out is swept when the model itself lays it tile after tile (its
  neighbour in the plane shows the join), a tree's crown still ends where it ends.  Nothing mirrored, no random
  value, integers only.
  Checked (software, i386; the debug select, then `--sweep-x` / `--sweep-fly` to the right limit at five heights,
  fly -40 / -1250 / -1400 / -1550 / -1700 = camera y -2309 .. -2690): the cliff and the ledge reach the frame's edge
  at 16:9, 21:9 and 32:9; the 4:3 centre and the left strip of every 16:9 frame identical on / off (20 frames per run);
  4:3 runs with the flag and the default 16:9 / 21:9 frames byte-identical to the build before; the left end of both
  rooms, AREA03 s0 and AREA10 s1 identical with `--ws-trick on`; Trick Village's left end (AREA10 s3, s7; 16:9 and
  21:9 flights) byte-identical to the build before; a 21:9 and a 32:9 frame start with exactly the 16:9 columns (only
  the HUD, anchored to the frame's edges, differs); OpenGL (xvfb, 16:9) covers the strip, its 4:3 centre identical
  on / off; i386 = wasm2c whole frames (20 frames per flight: s1 at 16:9 and 32:9, s5 at 16:9 and 21:9; in s1's
  flight at fly -1250 one frame on the way, 1980, differs in an object of the room, a swinging orange arm, between
  the two builds before this change as well).  To approve a room: `approved` = 1 in ROOMS of ws_trick.c.
  **Higher up at the same end** (2026-11-17): flights at fly -1200 .. -1450 (the upper ledge with the second cave
  door, and the camera above it) show the relief and the upper ledge's straw closed by the code above.  One thing
  was still cut: the far rock (a card at z 290, a stair of strata) ends at x 5747, 5 columns short of a 16:9 frame,
  and only its lower row (an opaque tile) was swept; the row above (y -2570..-2455) is a cut-out, the stair's
  silhouette, alone in its plane, and was left "as it ends" although the polygon's edge cuts through its last step.
  In a relief room such a cut-out now goes on with the edge's own texel column (rho 0): the step runs on level and
  what is see-through stays see-through (1 more quad).  Checked: with the flag, the 16:9 / 21:9 frames at fly -40
  and -1250 identical to the build before in both rooms, at -1350 / -1450 different only in the step's columns
  (16:9: 7 columns, 24 rows); Trick Village's left end, AREA03 s0 and AREA10 s1 identical; 4:3 identical; i386 =
  wasm2c (s5 16:9 / 21:9, s1 16:9).  The mountain's top itself (the strata tower behind the upper ledge) ends
  inside the 4:3 frame on the right; nothing is added there.  Weak points: at 21:9 the step is 72 columns of level
  streaks; on the LEFT of the same views the tower's ragged left edge shows in the left strip (not this end's work).
  **The step taken back, the tower's left side carried on instead** (2026-11-17).  The user's verdict on the render
  above: "La montaña no está bien, es la parte de más a la izquierda la que tiene que prolongarse, no esa roca
  pequeñita (que debería ser tapada y en 4:3 realmente no se ve)."
  (1) The far rock's step is as the model ends it again (the `hold` rule is gone: a cut-out alone in its plane ends
  where it ends).  With the default flags the 16:9 frames differ from the build before only in those columns (x
  419..425, rows 213..235 at fly -1450; s1 and s5), so the last 7 columns beside the step show the sky.  Nothing in
  the model covers the rock there: its card ends at x 5747 and nothing else stands at that depth or in front of it
  right of the tower (the tower's back wall ends at x 5553..5569).
  (2) The left strip, a misreading, taken out again.  That round read "la parte de más a la izquierda" as the
  tower's LEFT side and added `far_wall()` (ROOMS `far`, a preview): the strata wall made 38 units wider in the left
  strip, its flanks and foot rebuilt.  The tower's left corner (x 5202..5228) is the mountain's real silhouette (a 4:3
  frame shows it about 30 units before the camera's limit), so that changed the picture on the way too, and it was
  not what the user meant.  `far_wall()` and its helpers are removed; the left strip shows the sky beside the corner
  again, as the model has it.
  **The strata wall carried on to the right** (2026-11-17; `wall()`, ROOMS `wall` = 1: a preview, OFF by default,
  `--ws-trick-rooms 3:1,3:5` or `--ws-trick on`; 2 = with the room).  The user then drew it: a mock-up of the 16:9
  view at the upper ledge in which the big layered wall with the cave door runs on to the right over the sky gap and
  the whole strip, the small far rock behind it ("que debería ser tapada"); "la parte de más a la izquierda" was this
  wall, left of the small rock, and they want it "bien hecho".
  Measured in the model: the wall is a card at z 45 standing on the upper straw ledge's back edge (y -2464), a grid
  of columns at x 5345 / 5407 / 5468 / 5529, each one tile (u 128..175 or 176..223 by rows, v 112..159, palettes
  0x7D49 / 0x7D09 by rows; 47 texels in 61 or 62 units), and a last narrower column stretched so its tile ends on the
  wall's end.  That end is a line of free edges, x 5569 at the top (y -2817) to 5553 (y -2604..-2544) and 5560 at
  the foot: no flank and no top face there (unlike the left corner), the card just stops.  With the camera at its
  right limit the 4:3 frame's edge is at x 5603 at that depth and the 16:9 one at 5661, so the wall ends 34 to 50
  units INSIDE the 4:3 picture and the gap shows the sky and the far rock (z 290).  The straw along the wall's foot
  (a cut-out strip, y -2476..-2466, over a strip of the wall's stone) ends at x 5560 too; the ledge's floor goes on
  to 5608 and was already swept from there.
  Method, read from the model each time: the wall's end = the free edges that do not run along x of the polygons of
  one depth lying inwards of them, with an end inside the 4:3 frustum of the camera at its limit and at most 96
  units from its edge (the depth that has most of them; a cut-out alone in its plane, the ladder, does not count; a
  layer over the same quad is not a neighbour).  Each edge is swept outwards in the wall's plane to the wide frame's
  edge, by the same code as the strips' sweep (`carry()`), with its heights, vertex colours, command bits, page and
  palette, in whole tiles: from the edge's own U, at the texels per unit of the plane's polygons that hold a whole
  tile (the median: 47 texels in 62 units), starting again at the tile's end as the model does one column further
  in.  So every band is level and goes on in its row's own tile and palette, the tile lines are parallel to the
  wall's end, and the vertex colours of the end go on (the darker row at y -2659 stays darker).  The straw strip
  goes on the same way (the model lays it tile after tile).  The foot follows the floor: the floor's edge at the
  wall's depth still drops 2 units between the wall's end and its own, so the foot's vertices go down by that, the
  stone under the straw 2 more behind the floor (without it a 1-pixel line of the stone's grey showed along the
  foot).  The model shows no top of this wall (none exists), so none is made: the top edge goes on level.  9 edges,
  21 quads at 16:9 (34 at 21:9, 58 at 32:9), in the same block.  The far rock is behind the wall (z 290 against 45)
  and is covered by the game's own ordering; Tomba and the characters on the ledge stand in front.
  **This changes columns inside the 4:3 part of a wide frame** (the gap, 47 columns: x 326..372 of a 16:9 frame),
  on purpose: the user asked for it.  Only with --widescreen: `port_ws_trick_blocks` returns at once without it.
  Checked (software, i386; s5 and s1, the debug select, `--sweep-x 1500:8:5700 --sweep-fly` -40 / -1250 / -1450 /
  -1700, 17 frames each; the flight ends over the upper ledge and Tomba drops onto it, so the last frames are the
  upper ledge's view): plain 4:3 with `--ws-trick-rooms` byte-identical to the build before; the default 16:9 and
  21:9 frames byte-identical to the build before (the preview is off); with the preview, the lower view (fly -40)
  identical to the default, the others different only in columns 326..425, rows 0..158 (the wall); the drop from
  above onto the ledge (35 frames, every camera height between the lower ledge and the upper one) and the walk back
  down the straw slope (`--sweep-x 1500:8:5700,~150,4900`, 33 frames, the camera 0 to 400 units before its limit)
  different only right of column 326 as well, the wall reaching the frame's edge in every one; Trick Village's left
  end (AREA10 s3, s7 at 16:9, s7 at 21:9), AREA03 s0, AREA10 s1 with `--ws-trick on` and the mountain's left end
  identical to the build before; s5 at 21:9 starts with exactly the 16:9 columns and 32:9 with the 21:9 ones (HUD
  aside; s1's rain depends on the frame's width); OpenGL (xvfb, 16:9) draws the wall, on / off different only right
  of column 326; i386 = wasm2c whole frames (`build/wasm/tombi2w`: 17 per flight, s5 at 16:9 and 21:9, s1 at 16:9, s5 with the default flags; the 33 of the walk back in s5; the 35 of the drop in s5 and s1).
  Weak points: the new columns are the wall's own tile laid again, so at 21:9 / 32:9 the same 62 units show two to
  five times side by side (the model's wall does the same every column); the first new tile starts at the old end,
  not on the grid's next line, because the model stretched its last column; the row y -2517..-2474 has its tile
  line 15 units further in than the other rows (its edge is at u 161..163, not at the tile's end); the vertex
  colours of the end are kept along x (the model changes them from column to column); the wall's top was not seen
  (the camera did not get above y -2690's view headless); the picture goes on but the collision does not; the LEFT
  strip of the same views shows the sky beside the tower's corner (the mock-up, drawn over the earlier preview, has
  wall there: that was far_wall's widening, see (2)); heights only seen by flying, the room was not played.
  Weak points: the copied columns repeat the last two exactly (same facets, 76 units further out: at 32:9 the pair
  shows three times); the first new column is narrower than the model's (33 units against 44: A is laid from the
  end's line to the copy of I); the straw fringe's swept strip is thinner than the model's ragged one for its first
  13 units; the floor goes on in the picture but the collision does not (the door is the exit: Tomba stops where he
  stopped at 4:3); the far rock card's lowest row (z 290) is swept too, hidden behind the cliff; heights only seen by
  flying, the room was not played.
- **Top-down map** (`runtime/ws_topdown.c`, fixes.txt hooks at the end of `topdownDrawMapLayers` /
  `overheadDrawMapLayers` and their USA / JP versions): the overhead background is the room's map picture (8 bpp TIM
  in RAM, scratch 0x1F800394) of which the game uploads a 384x288 window (12x9 tiles of 32 px, USA / JP 384x256) into
  fixed VRAM every frame and draws it as 5 SPRTs (2 in USA / JP): at most 32 px past 4:3 on each side, so the strips
  filled in 32-px pieces as the camera moved.  VRAM has no room for a wider window, so the same rects are reused
  within the frame: `port_ws_overhead_map` links into the map's ordering-table bucket, ahead of the game's packets,
  for the window one width left and one right (each clipped to the wide frame and the picture) a marker packet
  (len 2: GP0 no-ops 0x00575354, id) and copies of the game's DR_MODE + SPRT pairs moved by 384 px; `DrawOTag`
  (`shims/gpu.c`, `port_ot_mark_fn`) calls back at a marker, which uploads that window's picture pixels with
  `LoadImage` (both renderers, `--fps` and the texture tools see an ordinary upload); the last marker puts back what
  the game had uploaded.  The geometry is read from the game's own packets and checked against VRAM (the window's
  first row must equal the picture; else off, logged once).  The game's window is also cut at the picture's right /
  bottom edge (past it, it showed the wrapped next row: invisible on 4:3).  The tunnels (I0NFO3) are 3D blocks and
  were already covered by the block hook above.
  On OpenGL the windows are not uploaded (2026-12-24, the user: the frame rate dropped hard in Baccus Lake with the
  camera zoomed out, OpenGL and a CRT shader on a 4:3 handheld).  Each upload is the internal resolution squared times its
  size, sent into the texture being drawn to in the middle of the list; with `--zoom-out 64` the lake did 15 of them a
  frame on top of the game's own five.  A phone's tiled GPU has to store and reload its targets around each one.
  Now the whole picture is one texture of 8-bit indices, sent when the room's picture appears and by changed rows after that
  (`gpu_gl.c` `port_gl_map_texture`), and a marker gives the sprites after it their place in it
  (`port_strip_rep`, `PortTexRep.idx`); the colours are still looked up in the CLUT in VRAM.  The strips cost no upload:
  the same count as without the zoom.  The software renderer and a run with a texture pack keep the VRAM way;
  `PORT_WS_VRAM_STRIPS=1` forces it, to compare: frames equal byte for byte in the seven top-down rooms.
- **Top-down map edges** (`runtime/ws_topdown.c` `port_ws_topdown_begin` / `_end`, fixes.txt hooks in
  `drawGameplayScene` after the lighting and before the pause menu / fades / HUD): the game clamps its camera so the
  4:3 view stays inside the map picture, so at an edge the wide frame ran up to `pad` columns past it (black).  While
  the scene draws, everything in it moves `dx` columns, chosen each frame so the wide frame's edge meets the picture's
  edge (pictures at least as wide as the wide frame: Dwarf Village 448 px at 16:9, AREA05 864, AREA08 544), or so a
  picture narrower than the wide frame (but not than 4:3) is centred (Dwarf Village at 21:9, AREA19 s2 384 px: black
  columns on both sides, filled by "Top-down map margins" below when that preview is on);
  |dx| <= pad.  The objects move through the GTE (`gte.c` `port_gte_dx`, added to every RTPS / RTPT screen X between
  the two hooks, so their own screen culls see the moved position), the map through its SPRT packets in
  `port_ws_overhead_map` (the side windows are computed from the moved ones); the culls (`port_ws_cull`) keep
  pad + |dx| columns so what enters from the far edge is drawn.  Picture column c lies at screen x K - SCREEN_ORIGIN_X
  + c (K = -129 in PAL, learnt from the map packets), and dx needs the map to have drawn in the previous scene draw,
  else it is 0 (a room whose map is hidden, like the hut interiors shown on black, keeps the retail placement).  A
  message balloon that follows its speaker (`openMessageBox` anim != 0, the NPC dialogues) moves with the scene so its
  tail stays on the speaker (fixes.txt `drawMessageBox`, `port_ws_balloon_dx`); boxes at a screen position, the pause
  menu and the HUD stay put (anything else a room draws in 2D during the scene would stay put too; none showed in
  the checked rooms).  Game logic, camera and the 4:3 picture are untouched: every frame is the old frame moved by dx
  (checked pixel for pixel), identity without --widescreen and outside these rooms.
- **Top-down map margins** (`runtime/ws_topdown_gen.inc`, included by `ws_topdown.c`; previews, OFF by default:
  `--ws-topdown-gen on` = every room of its table `TG_ROOMS`, `off`; to approve a room, `approved` = 1 there): the
  top-down rooms whose picture does not reach the wide frame's edge.
  *Hidden Village* (AREA19 s2, `TG_MARGIN`): the map picture is 384 px wide, the 16:9 frame 426, so the centred map
  had 21 black columns on each side in every frame.  The picture is a rock pinnacle under a sky; both side edges cut
  only the sky (clouds) and the rock face under the pinnacle's outline.  A margin is built once per picture, at the
  first map draw, from the picture's own texels (palette indices of the TIM in RAM, nothing stored): the 96 columns
  at the edge are classed sky (blue, or near white above the outline) / rock (grey-brown, 90 % of its 9 x 9
  neighbourhood, reached from the edge along its row) / other (trees, palisade, houses: never a source); the outline
  (first rock row per column: row 120 at the left edge, 123 at the right) goes on straight with the slope of its last
  12 columns (0.83 rows per column on both sides); the margin is quilted in 16 x 16 blocks with 6 px overlap, outwards
  and top to bottom, each block the source block (same rows +- 40, further up by the outline's drop) whose overlap
  differs least and whose classes match the wanted ones, picked by a hash among those within 10 % of the best, with
  a price on re-used texels (without both, the far columns locked into a 10-px period); minimum-error cuts between
  blocks.  The join with the picture cannot be cut, the picture stays as it is: the overlap counts 4 / 3 / 2 / 1
  times towards the join, the row's mean tone difference (5 rows) fades over the block and the join column's own
  difference over 4 columns, sky over sky is feathered; changed pixels take the nearest palette colour the class
  uses.  No mirroring (the right edge is worked on in flipped coordinates and written back flipped).  Measured at
  the join (sum of |RGB| differences between the two columns at the join / between the picture's first two columns):
  sky 2.8 / 2.6 left and 5.8 / 3.8 right (one palette step is 8), rock 108 / 125 and 74 / 83 left (rows 140-300,
  300-496), 35 / 34 and 30 / 40 right.
  *Baccus Lake* (AREA08 s0 and s2, the same 544 x 448 picture; `TG_TABLE`, `ws_topdown_lake.inc`, 2026-12-14): wider
  than 16:9 the map had black bands (8 columns per side at 21:9, 156 at 32:9), and its side edges cut three trees and
  their reflections, which no quilting continues.  The margins (160 columns per side) were drawn offline and approved
  by the user as a picture (water continuing the row tones, the cut crowns completed from the map's whole trees, the
  top-left trunk, the reflections); every margin pixel is a copy of a pixel of the map, so the port stores no
  graphics, only where each run of pixels comes from: `TGL_RUNS`, words `len << 19 | sx << 9 | sy`, per row the left
  margin outermost column first, then the right margin from the join outwards.  `tgl_extend` checks the picture
  (FNV-1a of the palette and the pixels, `TGL_HASH`; any other picture keeps its black bands and logs it) and copies
  the runs into a widened picture, which the uploads use like the Hidden Village's.  The USA disc's picture is the
  same bytes.  The drawing scripts (Python, `build.py` and the run encoder `enc.py`) are not in the repository.
  *Hidden Village beyond 21:9* (`ws_topdown_village.inc`, 2026-12-14): `TG_MARGIN` stops at 90 columns, 32:9 needs
  236.  When the frame needs more than `TG_MAXM`, `port_ws_overhead_map` takes the picture's table from `TGL_TABS`
  (`tgl_max` / `tgl_extend`, the same run format and hash check as the lake): the pinnacle's two slopes going down
  under the sky, the left one lit and the right one in shadow, with an irregular outline (the user picked the
  drawing).  Sky: quilted copies; rock: texture quilted in brightness-rank space from the map's rock and toned row
  by row with the colours of the rock at that edge, so each pixel is still a palette index the map holds and the
  table stores where one such pixel is.  16:9 and 21:9 keep the `TG_MARGIN` margins.
  2026-12-15: the first columns of both margins are tone-matched to the picture's last column along the strata and
  fade out (the right margin started at the rows' average tone where the picture's rock brightens towards its edge:
  a straight vertical step the user pointed out); scripts `fix.py` / `fixl.py` next to the drawing's.
  `port_ws_overhead_map` hands the uploads a widened copy of the picture (`need` columns per side, `need` = half the
  missing width, even: 22 at 16:9, 88 at 21:9, at most 90, so 32:9 keeps black beyond them) and adds a batch for
  the game's own window (k = 0), which holds the right margin when the window starts at picture column 32; the
  centring (`dx`) is unchanged, so both margins show the same width and the margin scrolls with the map in both
  directions.  Block columns never depend on those further out: the 21:9 margin starts with the 16:9 columns.
  Integer only, fixed order; about 0.1 s at 16:9 and 0.35 s at 21:9 on the PC build (once per room entry; a hash of
  the palette and the two edge bands per frame tells a new picture).
  *Dwarf Village* (AREA02 s0 / AREA19 s0, `TG_TRIM`): no generator needed.  Its TIM is padded to whole tiles with 16
  black columns (448 wide, the picture is 432; 16 black rows at the bottom too), and the game stops its camera with
  the 4:3 view one column inside that padding (retail shows one black column at the right limit).  With the
  padding counted as picture, the wide frame showed the 16 columns.  The trailing black columns (CLUT colour 0 in
  every row) are dropped from the width, so `dx` stops the frame at the real edge (432 >= 426), and `dx` may pass
  `pad` by 2 columns in such a room (the 4:3 view's own column).  At 21:9 the 432 columns are centred.
  *Dwarf Village beyond the picture* (`ws_topdown_dwarf.inc`, 2026-12-15; a first version the user put on master
  to come back to: "not right yet"): 21:9 needs 64 columns per side and 32:9 212.  A `TG_TRIM` room whose trimmed
  picture has a table in `TGL_TABS` takes it (432 x 576; the picture has more than 512 rows, so this table's words
  are `len << 19 | sy << 9 | sx`, flag `yx`).  The drawing closes both sides with a wall of balloon trees like the
  map's own corners (three whole spheres of the map, recoloured by brightness rank and resized, piled up), finishes
  every balloon the edge cuts as one sphere (a hand-placed circle each; the hidden part is the sphere's own pixels
  mirrored), ends the right fence at a post (one more step of its own pattern, behind the balloons that touch it), carries the hut's shadow on and
  fills the rest with quilted leaf ground.  Scripts: project files `widescreen_32x9/dwarf_village/proto/`
  (`build7.py`, `CIRC.py`, `enc.py`; `E_v9.npy` is the drawing, `patch.py` re-encodes only the rows that changed), not in
  the repository.  The game draws the foreground balloons a second time as cut-outs (category 3 sprites), 2 columns
  right of and 4 rows above the picture's own ones: at the bottom right the margin continues what is on screen
  (`truth.py` takes it from a frame), not the picture.
  *The purified Dwarf Village* (`ws_topdown_dwarf_purified.inc`, the user approved the drawing 2026-12-15) is the
  same room and size with another picture (grass and cherry trees), so `tgl_extend` picks the table by the
  picture's hash among the tables of that size.  The drawing: cherry crowns with a scalloped edge closing the
  clearing, a strip of grass where the picture's edge is grass, the root and the shade of the top right tree
  carried on, the right fence ended at a post, the two posts the left edge cuts completed.  Every pixel is a copy
  of a picture pixel (guided quilting; the first six columns grown pixel by pixel from the edge so no straight
  seam shows).  The picture's two leftmost columns are one column stretched, a light line down the blossom once
  there is something beside it: the table's left rows hold `ins` = 2 more columns that replace them, written into
  the picture in the game's RAM too because the game's own window uploads from there (no run reads those columns;
  `hash2` is the picture once rewritten, so a rewritten picture is still recognised).  At 4:3 and 16:9 nothing
  is extended and the picture is left alone.  Scripts: project files
  `widescreen_32x9/dwarf_village_purified/proto/` (`buildp.py`, `enc.py`; `E_v1.npy` is the drawing).
  Checked (PAL, i386, software renderer; Hidden Village walked from the entry to the top and to both camera limits,
  27 frames, Dwarf Village flown to both limits): no black pixel in the margins; flag on = off outside the 21 margin
  columns in every frame; no flag = `off` = the build before this (AREA05 s0, AREA08 s0, AREA02 s0 / s3, AREA19 s2);
  4:3 identical with and without the flag; AREA05 / AREA08 identical on / off (not in the table); the 21:9 frames'
  centre equals the 16:9 frames; the C margin equals the Python prototype byte for byte; OpenGL: the margins equal
  the software renderer's.  Weak points: the sky is short of texels, so the right margin's clouds are soft
  repeats of the edge's; at 21:9 the far rock columns show dimples at a regular pitch on the left and the outline is a
  straight line for 88 columns; a camera position that showed the 4:3 view's black column at the Dwarf Village limit
  now shows picture there (16:9 only); AREA08 s0 shows one black column at its right limit with or without the flag
  (not looked into, not in the table).
- **Event titles** (`spawnEventTitle`, `l8Type01MoveStep`, `#ifdef PORT2`): the title tiles start at screen x 340
  (just past 4:3, inside the wide frame, where they popped into view) and left at x 480 (inside 21:9 / 32:9).  They
  now start `pad + 160` further right (the tiles sit up to ~150 either side of the title's x) and leave once past `320 + pad`; the fly-in speed is derived from the distance over
  the same 30 frames, so they land on the same frame.
- **Parked actors** (`runtime/ws_entrance.c`, fixes.txt `spawnPigGateSceneNpcs` / `pigGateDiscoveryScene`, 2026-11-14):
  an actor the game keeps just past a 4:3 edge for a scripted entrance showed waiting in the strip.  AREA02 s5 (Small
  Strange Room): Baron (SCRIPT_OBJECTS[1], x 340, z 0; 1 unit = 1 column there) sat 4 columns right of the picture
  until pigGateDiscoveryScene state 22/23 walks him to Tomba.  He is now parked `pad` units further right (as far
  past the wide edge as past the 4:3 one) and the walk covers the extra distance over the retail frame count (about
  1.6x the retail speed at 16:9, 2.3x at 21:9, 4x at 32:9; the walk animation advances once more on frames that move
  2+ units), so he arrives on the same frame and the script, its timers, events and flags run exactly as at 4:3
  (checked: the 4:3 centre of 16:9 and 32:9 frames equals the retail 16:9 run on every frame outside the walk; 4:3
  runs byte-identical).  Search over the 96 debug-select rooms (2200 frames each, 16:9; the 30 with a static camera
  looked at): one more case, AREA17 s5 (the engine room, raft return NPCs, updateRaftReturnNpc): two NPCs wait at x
  ~340 / ~384 right of the picture and walk in after the room's "CLEAR!" event (~frame 2150 of the select run); their
  walk is not in the overlay's NPC step (likely animation-driven), not fixed yet.  (They are sprites, not part of
  the picture: with the room's strips on they stand on the right strip's floor while they wait.)  AREA05 s1 / s3: an NPC half inside
  the 4:3 picture (x -14..18), not parked.  Only the select's default story flags were covered.
- **Room picture strips** (`runtime/ws_backdrop.c`, `shims/gpu.c` `ws_backdrop`; on by default with `--widescreen`
  since the user approved it on 2026-11-14, `--ws-backdrop off` disables it): AREA02 s5's background is one pre-rendered 320x224 8 bpp picture (VRAM
  page x 128, CLUT 128,511) drawn as two sprites (256 + 64 columns) at frame row 16, nothing past 4:3 (the strips
  showed the clear grey).  When the left sprite comes (signature + room checked) the strips of the wide copy are
  filled before the game draws it (so drums, actors and boxes stay on top).  `on` is a procedural redraw, made the
  way `shims/gfx_es.c` makes the Spanish graphics: drawn by code at run time, colours sampled from the user's
  picture in VRAM, no pixels shipped or copied (the source holds coordinates only: the bond, the floor line, where
  to sample).  Analysis of the picture: back wall in 18-row courses (mortar rows 13 + 18k, 2 rows), 27-column bricks
  in half bond (joints at x 22 / 49 even courses, 8 / 35 odd on the left; 242 / 269 / 296 and 256 / 283 on the
  right), floor from row 176; ivy is 2-4 px leaves over near-black gaps, 42 greens, the picture uses 191 colours.
  The room is a box, not an endless wall (the user's reading of the right corner): at x 297-302 the back wall
  turns towards the viewer (a narrow face whose mortar lines slant down-right, slopes 0.33 / 0.65 / 0.75 / 0.8 at
  rows 122 / 141 / 160 / 178) onto a lit front face (x 303-314) whose courses are 19.5 rows (x 1.083) with mortar at
  124 / 143.5 / 163 and its foot at 181; each of those rows lies on the line from the back wall's row (121 / 139 /
  157 / 176) through row 85, so the horizon is row 85; a least-squares fit of the slanted face puts the vanishing
  point at x 173 (horizon 72: the painted face is steeper than exact), the door's axis is x 160: VP (172, 85).
  Which plane the right side wall is (the user: "the right wall meets the floor at the wrong height against the
  corner"; it first started at the front face's plane, foot at row 184 at the edge): the slanted face's foot runs
  from the room corner (x 296.5, the dark vertical line, row 176) through the VP, and the dark ivy-covered wall right
  of the pillar (x 315-319) ends on the floor on the very same line (rows 190 / 193 at x 315 / 319), so the slanted
  face is the side wall and the lit front face (x 303-314, foot 181, with its shadow wedge on the floor x 303-314,
  rows 181-190) is a pillar standing out of it.  The right strip is that plane: foot row 193 at the edge, reaching
  the frame's bottom at X ~41.  The left corner is hidden by the trunk (back wall bricks show from x 22): x 19.5
  (the mirror of the right corner about the door's axis would be 23.5), foot row 187.6 at x 0, under the ivy that
  drapes onto the floor down to row ~194 there.  So both strips are side walls receding towards the camera: strip
  column X has the scale s = (E + X) / D (E: the edge column's centre from the VP, 147.5 / 171.5; D: the corner's,
  124.5 / 152.5), a pixel's back-wall height is 85 + (y - 85) / s, its place along the wall U = F (1 - 1/s) (F = 320
  px), the foot 85 + 90.5 s: courses taller, bricks wider, the mortar lines diverging from the VP, verticals
  vertical; the floor's texture and the foot use the same VP.  Light (the user: "take the room's lighting into
  account"), measured: one soft pool centred on the door, the floor 130 on the door's axis falling to ~82 at floor
  lateral |f| = |x - 172| / (y - 85) = 1.2 and lateral only (equal f keeps its tone from row 186 to 223); the back
  wall 130 by the arch, 50-65 by the edges; the pillar's front face (80) brighter than the back wall beside it (57),
  the slanted face ~0.7 of it; the wall beside the pillar (~30) and the left edge (~29) dark.  The strips first
  followed all of that (pillar / trunk shadows, dark foot and top, steep falloff) and the user found them "far too
  dark": now the walls only fall off gently towards the viewer (at most 14 %) with a soft corner at the foot, the
  floor follows a line fitted per side on the picture's floor (luminance against |f|, 0.6-1.15) carried on past the
  edge but at most 1/8 darker than at the edge, with a soft contact line at the walls' foot; the leaves take the
  same light.  Then `balance()` sets the level: per region (wall = non-green above the foot, floor = below it, ivy =
  green), the luminance of strip columns 4-13 is mapped (L' = m + (L - ms) k) onto the mean m and the spread
  (k = picture deviation / strip deviation, 0.75-2) of the picture's 40 columns next to the edge (wall rows 4-169,
  left 4-121 above the root; floor rows 196-223), each pixel's colour scaled by L' / L; the 15-bit conversion rounds
  (it truncated: ~9 % darker at these levels).  Measured on the port's 16:9 frame (strip / outer 10 columns /
  picture 40 columns): left wall 44 / 44 / 40, floor 84 / 82 / 81, ivy 61 / 62 / 64; right wall 47 / 47 / 48, ivy
  47 / 50 / 49, floor 83 vs 87 (the picture's floor without the drums); at 21:9 the outer columns are 79-104 % of
  the picture (left ivy 79 %); before this pass the walls were 24-26.  Generator: 32-bin colour ramps (brick faces,
  mortar, floor, ivy)
  and per-course brick tones next to each edge; bricks laid in wall coordinates by a hash of course / index (own
  tone, bevel lit top-left, mottling, grain, stains, the odd crack; joints and bevels at least a column wide);
  floor below the walls' foot = streak / slab / pebble value noise in floor coordinates (rows of equal depth stay
  horizontal, the texture grows towards the viewer) over the floor ramp at the fitted light.  No roots, by the
  user's decision: a sweep of generated roots drawn like the picture's root fan (tapered cubic curves shaded across)
  was rejected outright ("the roots you drew are horrible, never draw roots again"), so the left strip is side wall,
  floor and ivy only, and no root shape of any kind is to be drawn there again; the picture's own root ends at its
  edge (rows ~123-150 at x 0), where the edge ivy mass is kept dense down to the floor (rows 112-201) to cover the
  cut.  Ivy grown as
  stems (cascades of 3-6 stems hanging from the top of the side wall, every 22 back-wall columns along the wall so
  further apart towards the viewer, middle ones longest, long near the corner and here and there further out,
  short along the whole wall top; climbers from the wall's foot; branching; leaves sized by the wall's
  scale where they hang, relative to the edge's so they start as big as the picture's), plus a mass next to each edge as deep as the picture's own ivy on that row and in its
  tone; every leaf drawn one by one (tapered ellipse, 16 angles, lit top-left, rim shadow, grain), back leaves dark
  first, front leaves light last, the wall shadowed under them; the three columns next to the picture blended with
  its edge column; every pixel quantised to the nearest colour the picture uses.  Integers only (no float, no
  libm), seeds by position, so a 21:9 / 32:9 strip starts with the 16:9 columns and goes on without repeating;
  never two random draws in one argument list (gcc i386 evaluates arguments right to left, clang / wasm2c left to
  right: that made the first wasm2c strips differ).  Checked at 16:9 / 21:9 / 32:9: i386 = wasm2c = the standalone
  build (`cc -DWS_BACKDROP_MAIN`, see the file header), software = OpenGL (xvfb), the 4:3 centre unchanged, 4:3 runs
  identical (after the corner / light / roots pass: i386 = wasm2c whole frames at 16:9 and 21:9, 4:3 on = off, the
  4:3 centre unchanged; 32:9 only in the standalone build, OpenGL not re-run; after the no-roots / lighter pass:
  i386 = wasm2c whole frames at 16:9, 21:9 and 4:3 (frames 1600-2400), 4:3 on = off, the 4:3 centre unchanged, the
  standalone strips identical with gcc x86-64, gcc -m32 and clang at 16:9 / 21:9 / 32:9).  `--ws-backdrop mirror` keeps the first preview (the picture mirrored at its edge over 56 columns with
  the edge ivy laid over again), rejected by the user ("mirroring, not redrawing"); the first redraw continued the
  back wall flat into the strips, replaced by the side walls after "the room doesn't extend sideways, it closes like
  a box, judging by the angle of the corner".
- **More rooms with picture strips (previews, off by default; 2026-11-14)**: the system takes a per-room table
  (`ROOMS` in `runtime/ws_backdrop.c`, the generators in `runtime/ws_backdrop_rooms.inc`).  Every fixed-camera
  picture room found so far draws its 320 x 224 8 bpp picture with CLUT (128, 511): the left 256 columns are page
  (128, 0) rows 0-223 as one sprite at frame (0, 16) (h 224; the Iron Castle hall draws 256 x 256, clipped); the
  right 64 columns are page (256, 0) u 0-63 (AREA02 s5, AREA17 s3/s4) or are pieced together: four 64 x 32 pieces
  from page (128, 0) rows 224-255 (u 0 / 64 / 128 / 192 -> picture rows 0 / 32 / 64 / 96) and page (256, 0) for
  rows 128-223 (u 0 v 0 in AREA05, u 8 v 96 in the Dwarf Village); some rooms draw parts of the scene as further
  unscaled quads (texel 0 clear, the same CLUT): AREA05's tree tops / roof / fence (page 256: u 0-55 and 56-255 v
  112-215 -> rows 0-103; u 144-207 v 0-79 -> x 256, rows 24-103; the front bushes u 64-215 v 80-111 -> x 88, rows
  192-223), the village's hut (u 80 v 96 152 x 104 -> 44, 44), a stump (u 144 v 48 -> 4, 137), the jukebox (u 8 v
  200 -> 260, 116) and the front blossoms / balloons (u 8 v 8 192 x 32 -> 0, 192; u 8 v 48 128 x 40 -> 192, 184).
  The table lists those pieces (coordinates only) and `grab()` puts the picture together from VRAM with them, so the
  redraw samples what the player sees (`PORT_WS_BACKDROP_DUMP=FILE` writes it; the standalone build takes the room:
  `wsb 5:1 PIC.raw 53 OUT.ppm`).  gpu.c's hook now takes the strips' row count from the call (224) instead of the
  sprite's height.  AREA19 s1 (the blossom village) runs as area 2 s1 (GAME.area): its table entry names the game's
  numbers (`garea` / `gsec`) and `is()` tells the two pictures apart (over 60 % of the canopy's texels pink).
  Flags: by default only the approved rooms (`approved` in the table: AREA02 s5); `--ws-backdrop on` = every
  room in the table (previews too), `--ws-backdrop off` = none, `--ws-backdrop-rooms 2:5,5:1,...` = exactly those
  rooms (decimal area:section, the debug select's numbers; `all`), so the user can approve rooms one by one; a room
  becomes default by setting its `approved`.  Shared helpers: ramps of a region's texels (`samp_box` /
  `samp_edges`), a region map of the strip and `balance_regions()` (per region, the strip's columns 4-15 mapped onto
  the trimmed mean / spread of the picture's 32 columns next to the edge, or next to both edges for regions one edge
  is covered at: the village's jukebox), `emit()` (the join and the quantisation to the picture's colours), foliage
  `blob()`.  The rooms:
  - AREA05 s1 / s3 (the same picture: the house with the dry-stone wall), a frontal scene, every band continued
    sideways from what the picture has in its last columns (rows: wood 0-70, front fence 71-102, the wall 103-185,
    path 186-~200, bushes ~200-223).  Redrawn 2026-11-14 after the user rejected the first version (regular clone
    trees, big contrasted bluish stones, flat fence, visible joins, repeated bushes); wall and fence redone again the
    same day after a closer study of the picture (the user: shabby stones, the fence has two rails, not three):
    - the fence, as measured on the picture's sunlit stretch (x 250-292): two rails of 8 rows (71-78, 82-89: a lit
      top row, the board with grain along it, a darker lower row), the wood seen between them (79-81) and under the
      lower one (90-91), the path from 92; posts 5 columns wide (rows 71-93; the picture's at x 263-267 and ~296-300,
      i.e. one every 33 columns), dark left column, light right half, a shadow on the rails and the path to their
      left.  What looked like a third plank by each edge is a short low object standing in front of the fence (two
      boards, rows 80-87 / 93-100, dark blocks under them; x 0-26 on the left, 286-319 on the right, both cut by the
      edge, so the fence's top rail behind it makes three planks there): the strips end it in their first 2 columns
      and go on with the two-rail fence.  Rails, gaps and path are per-row ramps (rails: the sunlit stretch on the
      right, the shaded top rail at the edge, x 0-15, on the left; the path from lit orange texels next to the edge);
    - the wall, as studied on 8x zooms and measured (column runs between horizontal joints, row runs between vertical
      ones, the light profile across the stones): a lit coping (103-104, from the lit texels of those rows: the right
      edge lies in the object's shadow) over a joint row (105); then flat slabs of cream / pinkish limestone, median
      ~8-9 columns (left) / ~7 (right) by 4-5 rows incl. the joint, some 15-20 long, in irregular courses whose joints
      step, slant and drift, never a long ruled line; the mortar one texel of mid grey (the vertical joints darker,
      ~150, than the horizontal ones, ~160, some faint), each slab rounded like a pillow (lightest in its middle rows,
      the first row a little and the last one more below them, both end columns ~15 darker), often a white highlight
      on its top left; ~4 % pale blue-white slabs (lightest on top, neat rectangles 8-13 x 3-5) and ~3 % warm sandy
      ones.  Drawn as a skyline of stones laid outwards column by column (the first ones the picture's stones cut by
      the edge); so that no course runs on (the first version's brick-grid look: every new stone took the height of
      the free rows), a stone over or under the free rows that would end within 6 columns ends with them, a new
      stone's joint is never in line with the one just before it, a 1-2 row sliver goes to the stone over it; lengths
      scaled per side by the density of the picture's vertical joints next to that edge; then vertical joints slanted,
      some horizontal ones stepped, the courses drifting by a slow vertical offset (+-2 rows over ~20 columns, none at
      the join); the mortar the one-texel boundary of each stone; colours from the picture's stone cores (bluish ones
      left out) and the blue / warm stones' own measured colour and share; the foot's shade per row as measured;
    - the wood: the sky's ramp; a hazy back row; the tree cut by each edge continued (A5_ETREE: left near tree centre
      12 top 3, right hazy tree centre 309 top 1), its tier lines from the dark rows of the edge columns so the
      chevrons meet; then conifers outwards spaced by their widths (crowns 40-76 wide, tops -5..15, near / hazy mixed,
      the odd gap): each a dark crown shade, then tiers from the bottom up of needle clumps (ellipses along the
      drooping branch, lit on top, dark underside, needle gaps), the right flank in the light (as the picture's),
      uneven tier widths, sunlit patches on the clumps' tops, the odd clump missing and dark patches in the crown
      shade (the picture's holes); near trees matched in brightness / contrast to the picture's near conifer (x 252-288), hazy
      ones to the hazy one (x 298-320), then balance_regions() at the edge and a per-row tone match over the first 12
      columns;
    - the bushes: mounds 22-50 columns apart (tops 198-211, lumpy outline), the first one starting at the picture's
      bush top at the edge; leaf clusters on a jittered 6 x 5 grid, each lit from the top left, crevices, holes, bright
      leaves on top; then matched in brightness / contrast to the picture's bushes (contrast up to x2, the full range);
    - the sky: the ramp of both edges' sky texels (the clouds too, not only the white);
    - sharpness: per band (and per tree kind) a 3x3 blur of the strength that gives the strip the picture's own mean
      fine detail |L - box3(L)| next to the edge (the hazy trees, the path and the bushes are soft; the wall crisp);
      the hazy trees are blurred with the sky around them (soft tops).
    The stepping stones, ferns, barrels, bench, notice board, pipe and the low object by the fence are not continued.
    A wider strip (21:9, 32:9) starts with the same columns as the 16:9 one (stats measured on columns 1-53 only; the
    last column differs by the blur and the joint at the strip's end).  Weak points: the generated conifers are still
    more regular than the painted ones (cleaner, stripier chevrons; pure green rather than the picture's olive /
    yellow mix); at 8x the strip's slabs are a touch greyer and busier than the picture's (whose mortar reads lighter
    and whose stones more often have a white top), and its vertical joints are straighter.
  - AREA02 s1 (the Dwarf Village with the balloon trees), third version 2026-11-16 (`gen_vb`): made from the user's
    own picture at run time instead of hand-made procedures.  The second version (2026-11-15, procedural spheres,
    fence, palisade, trunks) was reviewed by the user point by point: the spheres cut by the edges were not continued
    and closed, the front ones not round, the fence "invented instead of looking at the fences literally next to it",
    the straw bank "practically a repeating texture", the ground needing a pass, the right trunks "blobs".  The
    approach now (the comment over `gen_vb` has every number):
    - **run-time texture synthesis (image quilting)** for everything that is a texture.  Each band (`VB_BANDS`, per
      side: rows, the picture columns it may copy from, rows to reflect into, block / overlap sizes) is filled
      outwards from the join in blocks of 9-24 columns.  A block is a window of the picture's own texels on the same
      rows (rails, the ledge's lip and the ground's perspective rows stay aligned; the back and the ground may shift
      up to 3 / 1 rows), chosen by the error of its overlap with what is already there: the first block against the
      picture's columns at the edge (so the texture continues with its phase), the next ones against the block before,
      and against the band above / below (overlap rows).  Among the windows within 1/8 of the best one is picked by a
      position hash; windows near the last three used are penalised, and where a band has a clear horizontal period
      (autocorrelation of its rows next to the edge, `vb_period`; the bank's straw: 12 columns) an off-phase window
      too.  The block is pasted along minimum-error boundary cuts (dynamic programming: vertical through the column
      overlap, horizontal through the row overlap), never over the picture.  Bands: the fence first (left x 0-43, the
      shaded stretch by the edge; right x 186-225 beside the jukebox, rows 108-137), then the trunks and haze above it
      (left x 0-43, right x 186-319, rows 90/96-109; the canopy hides the picture's rows above, so higher rows reflect
      the band's top 6 rows on the left, its top 2 on the right: the trunks go straight on up, no haze repeats as a
      band; on the right windows whose top row differs from the row 8 below weigh 8 times more, so no trunk's flat top
      or pale haze slab is copied), matched to the fence band's top rows so the trunks run down behind the posts; on
      the right the striped trunk cut by the edge first goes on for 12 columns with its own stripe period (the shift,
      5-24 columns, at which the picture's last 3 columns best match 3 earlier ones: 9) and the first block is cut
      into it; the ledge (its rows 138-143 on the left are a log, x 6-52: left out, taken from rows
      144-155), the bank (left x 0-215 without the barrel, right x 150-215 before the ladder), the ground (rows
      181-197 of x 0-99 for both sides: the right edge's ground is all under the jukebox, the ladder and the front
      sphere, and its only clean patch, x 214-261 rows 194-203, tiled visibly).  Objects never copied (`VB_EXCL`):
      the huts, the log, the bucket, the barrel, the stones and their track, the plank stack, the ladder, the jukebox
      and its lever;
    - **geometric completion of the spheres**.  The circles of the spheres cut by each edge, canopy and front, were
      fitted on the picture (outline points at 8x, then refined to the strongest colour step along the visible arc;
      `VB_PS`: left cream (11, 9.5) r 14, pink (14, 38) r 16, pink (2.5, 69.5) r 19, the dark lilac one behind seen in
      columns 0-3; right cream (296, -7) r 12, the lit one at the top right (337, -2) r 25 (its outline x 312 at rows
      0-3 leaning to x 318 at row 16), the light lump between the pink and the grey one (301, 34.5) r 20 (closing
      round in the strip's first column; its edge to the grey one, a 45-degree line, lies inside the circle, so the
      grey one never takes its texels across the edge, which had mirrored that line into an angular wedge), the grey
      one in the shade behind them (319, 18) r 22.5, (315.5, 60.5) r 22.5; front pink (28, 248) r 50, blue
      (295, 236) r 47; plus donors).  At run time each one's shading is fitted on its visible texels (inside 0.9 r,
      under no sphere in front, of its colour class): luminance = a + b (normal . light), the light direction fitted
      over all of them (30 candidates; it comes out from the front and upper right).  A completed sphere is drawn
      whole, in depth order: each hidden texel takes the residual texture (texel - model) of a texel of the same
      sphere (its reflection across the picture's edge first, so the grain runs on through the join; then the same
      direction nearer the centre, then mirrored, then rotated) on the model's tone at its own place, as a shift along
      the class's ramp; the rim takes its texture from just inside and fades softly into what is behind (the contact
      shade of the two new right edge spheres fades out over the strip's first 8 columns: the picture shows none at
      the join).  Two right-edge fixes after the user still saw a cut at the right join (2026-11-17, measured
      with `tools/ws_seam.py`, below): the lit cream sphere at the top right is fitted on a dim 43-texel rim, so its
      model ran up to a flat white dome (luminance 215, the ramp's top) right after the join; its model tone is now
      eased above its visible texels' 90th percentile - 8 (`VBS_CAP`: K + (L - K) / 4), so it goes on at the
      picture's tone with its grain; and the light cream sphere (315.5, 60.5) r 22.5, the lightest at the join
      (luminance 229), was cut 3 columns into the strip by a new blue sphere in front of it (a vertical outline over
      rows 45-75, the cut the user saw): no new sphere may stand in front of it now (`VBS_KEEP`; the new ones in the
      way move outwards as at the join), so it closes round at strip column ~18.  New spheres
      (far ones, three layers, the front row) are drawn the same way from a donor sphere of the picture of their class
      (scaled, texture rotated / mirrored by hash, tone by depth), with a contact shade (once per texel) on what is
      behind; a new one may reach the strip's first 3 columns only under an edge sphere in front of it (so the join
      shows exactly the picture's spheres), and one of which less than a fifth stays visible is left out (no slivers).
      The front row (revised after the coordinator's review: the completed pink sphere's hidden flank had taken the
      brown of the picture's rim and read as a separate dark wedge, and the new front spheres were blotchy brown-pink
      from the pink donor, of which only a rim-darkened cap is visible): a completed front sphere keeps its model's
      light, never more than 28 below its visible texels' mean, with only the texture's grain (+-20) from the texel
      reflected across the edge (else its other flank), blended over 12 columns from the exact continuation of the
      picture's texel so the join stays seamless; the new front spheres all take their grain from the best-seen front
      sphere (the blue one), are lit with the fitted light of the picture's front sphere of their class (the cream:
      lilac grey in the shade, warm on the lit right) and coloured on ramps made of the front spheres' own visible
      texels (no stones' greys, no rims' browns).  At the bottom left the completed pink front sphere (28, 248) r 50
      went on beyond the join as a pink wedge in front of the new cream spheres, cut off from the picture's pink by
      the picture's dark brown flank (x 0-15, luminance 40-100, darkest at x 0-3; its pink only from x ~16): the user
      read it as a stray pink piece where the cream sphere should go on.  Now (`VBS_EDGE`) it does not go on at all:
      the join is its outline and the picture's dark flank its rim.  The new cream sphere behind it (centre (-43,
      241) r 52 in picture texels, its outline meeting the join at row 211, where the picture's pink outline starts at
      row 213 of column 0) fills the strip right up to the join, so cream and pink meet on the join from row 213 to
      the bottom, the line the user marked on a 2x crop (a first version reflected the picture's edge texels into the
      strip's first 4 columns, fading over the next 4: it read as a dark gap with a vertical fade on the cream).
      That straight join read as a cut, so (`vb_edge`) the pink sphere's silhouette now goes on into the strip as an
      outline zone only: the arc of centre (33, 251) r 50 (through the point where the picture's outline meets the
      join, row 213.9, tangent to it there; 9 columns into the strip at the bottom row); the outline blended over 1.5
      texels; outside it a contact shade on the cream sphere (x 0.72 at the outline, gone after 5 texels), as the
      picture's own overlaps darken the rear sphere along a front sphere's outline.  Inside it the sphere's own pink
      (the user: "half a sphere, pink: draw the missing part in pink"; a first fill with the picture's dark brown
      flank, columns 0-3, read as a dark wedge): its tone fitted as a + b (normal . light) on its visible pink texels
      (x >= 16; the light found for all the spheres), never below its darkest pink (5th percentile of those texels,
      luminance 108), and towards the outline eased down to that darkest pink from the mean of its darker half (127)
      over 6 texels; colour and grain from a pink texel of the same row (x 16-31, by position) moved along the front
      pink ramp to that tone, keeping its offset from the fit.  The picture's own brown flank (x 0-15) stays as it is,
      so the strip's pink meets it at the join.  Only frame x 43-52, rows 229-239 change.
    Seam metric (`tools/ws_seam.py IMG --pad 53 [--y0 16]`, per row: the step between the picture's last 4 columns
    and the strip's first 4 against the picture's own 90th-percentile step between neighbouring 4-column groups
    in that row; per band: tone, contrast, gradient energy and stripe period of the strip's first columns against
    the picture's last ones; `--calib COL` scores the picture against itself, the noise floor).  Right join after
    the fixes: the join step is within the picture's own in the lit sphere (rows 0-16, 100 % of rows) and the
    canopy (16-78: 87 %, was 66 %; sphere (315.5, 60.5) 100 %, was 61 %); left over: rows 31-38, where the lump's
    own outline lies on the join (its rim darkens in the picture's columns 318-319 and the strip's column 0
    continues it), and the lower bands' texture checks, which the picture itself fails against its own next
    columns in about half the bands (busy, non-stationary picture: read the texture checks as a hint only).
    Nothing of the picture is stored: the tables are coordinates; every texel is read from VRAM when the room is
    entered (once per picture: the strips are cached by its hash).  Width-independent: the work canvas is the strip
    plus 64 columns, so a 21:9 strip starts with exactly the 16:9 one's columns (checked: 0 of 23744 texels differ).
    Weak points, bluntly (8x sheets): the left fence and trunks come from only 44 columns of picture (the hut starts at
    x 44), so at 21:9 and wider the same post groups and trunks recur (every ~30-50 columns, never side by side); the
    right bank (66 source columns) and the ground (from the left's patch) repeat a little too; the new spheres are
    cleaner and more evenly coloured than the painted ones (few donors: two cream, two pink, one blue in the canopy;
    the new front spheres share the blue one's grain, and the cream ones are a little greyer than the picture's) and
    their outlines are rounder and sharper; where the completed left front sphere meets the picture its first columns
    keep the picture's own dark shading; the right canopy's cream spheres are fitted on short arcs (the lit one's
    lower left, the lump's diagonal edge), so their size beyond the join is a plausible guess, made round and hidden
    behind the spheres in front.  Checked (headless): 16:9 and 21:9 in the game, i386 = wasm2c frames, default flags identical to the build
    before for AREA02 s1 (off) and the approved rooms; not checked on the device.
  - AREA19 s1 (the blossom village, 2026-11-17, `gen_cb`; off by default, preview with `--ws-backdrop-rooms 19:1`):
    redone the way AREA02 s1 was, after the user rejected the first procedural version (value-noise blossom, drawn
    fence and palisade).  The picture has the same layout and objects as AREA02 s1 (huts, fence, ledge, straw bank,
    ladder, jukebox) but everything left at the edges is a texture: a pink cherry-blossom canopy (light flower
    clusters above, darker and greyer low) with a brown-rimmed fringe over a grey rock band (blocky towers by the left
    edge, a ridge by the right one), a green ledge, green ground and a front row of blurred blossom bushes cut by the
    frame's bottom.  So every band is quilted at run time from the user's own picture with `vb_quilt` (no spheres,
    nothing drawn, nothing mirrored, the hut / chimney / pole / log / bucket / barrel / stones / stone pile / ladder /
    jukebox and its lever never copied: `CB_EXCL`).  Bands (`CB_BANDS`, measured on the picture at 4-10x): the fence
    (left x 0-43 rows 108-137, its first 9 columns the picture's own posts continued with their period so the post
    cut by the edge goes on; right x 186-255 rows 108-138); the canopy's lower part with the fringe and the rocks
    (rows 60-107, windows shifted up to 8 rows so the fringe goes on at the edge's height: ~row 98 at the left edge,
    ~104 at the right; only rows of the picture, never reflected) and its upper part (rows 0-59, from x 0-43 and
    192-319); the ledge in two bands, its lower rows (145-155, grass and dark lip) from x 0-215 and its top (rows
    136-144, where the left edge has the log) from the clean stretch between the hut's pole and the ladder (x
    192-213), so its edge under the fence is the picture's own (a first try reflected the lower rows upwards: a row
    of dark dots repeating every block); the straw bank; the ground; the front (redone 2026-11-15 after the user: "the joins at the BOTTOM are very
    noticeable", see below).  New in `vb_quilt`New in `vb_quilt` (per-band flags in `VbBand.st`, all off for AREA02 s1, whose strips
    stay byte-identical): `VBB_STRICT` (a window whose shifted rows leave the band's source rows is not taken: no
    reflected rows), `VBB_TIGHT` (the first block is the best match of the picture's columns at the edge, not one
    within 1/8 of it: on a stochastic texture the 1/8 pick showed a seam at the join), `VBB_SOFT` (objects in the
    overlap rows do not rule a window out: the jukebox's top would have barred every rock window at x 242-310),
    `VBB_FEATHER` (the cuts blended over 5 x 5 texels: in the blurred blossom a minimum-error cut between two smooth
    textures still read as an edge), `VBB_FAR` (on a stochastic texture the window that goes on from the one before
    has no overlap error at all, so the strips came out as runs of the picture's own columns, x 225-305 copied whole
    into the right canopy and the picture's columns 0-30 three times into the left one: such windows and those
    overlapping the last three are now taken only when nothing else fits, and windows within 96 columns of where they
    go are penalised), and the object table as a pointer (`vb_ex`).  The blurred bands' tone is matched
    at the join per row (`cb_tone`, means over rows +- 4: the strip's first 8 columns onto the picture's columns 2-9,
    fading out by column 64, and its first column onto the picture's last one, fading over 8 columns: the picture's
    edge columns are about 6 levels darker in the canopy and up to 40 in the left front valley, and the strip goes on
    from them).  Seam metric (`tools/ws_seam.py`, bands canopy 0-60 / lowcan 60-90 / rock 90-108 / fence / ledge /
    bank / ground / fronttop / front): every band's median join step is within the picture's own median step on both
    sides; rows within the picture's step: right 95 / 87 / 94 / 76 / 95 / 92 / 56 / 75 / 83 %, left 97 / 100 / 95 /
    100 / 94 / 92 / 87 / 67 / 69 % (the low ones: the right ground's 3 picture columns beside the jukebox's base are
    its shadow; the front's top rows cross the bushes' outline, where a row is grass on one side and blossom on the
    other).  Weak points, bluntly: at 21:9 and wider the left fence (44 source columns) repeats its post groups and
    the left rock towers recur (the front's: below); the picture's own brown twig dots in its last columns (right edge, rows 54-83) read as a dotted line at
    8x.
    The front, second version (2026-11-15).  The first one quilted the bushes in two bands (the top rows 186-217 /
    186-213 and the inside below, cut horizontally) on texels only: at the join the bush mass changed tone and
    whiteness, its scalloped top jumped (the right edge's bush, high against the jukebox's base, met a strip whose
    grass started at once), the left valley met a notch, the right bottom rows came out greyer-white, and the
    inside's horizontal cut showed.  Now: one band, rows 186-223 (source rows 186-223, any column, up to 6 rows of
    shift), on a grass underlay (rows 191-223 quilted from the clean grass of the central valley, x 60-99 rows
    188-195), with `VBB_OUTL`: (1) the bushes' outline (`vb_hcol`: per column the first row from 184 of three texels
    that are neither green nor dark) is scored: each window's outline, shifted, against the one already there over
    the 20 columns up to its overlap's end (squared row offsets, the 8 nearest twice), plus its next 6 new columns
    against the height and slope of the 2 nearest (so a valley's flat bottom goes on flat, a bush's flank goes on
    along its slope, no notch); (2) objects in the source's grass above the bushes (the stones over the bushes at x
    98-217, the barrel) no longer rule a window out: those texels are holes that keep the underlay's grass (only when
    the bush top under them is visible, at least 4 rows of grass between; a top the object touches still rules the
    window out), which opens the stretch under the stones to the quilt (before, only x 0-31 and 60-97 had whole
    windows, and the strip alternated between them); (3) at the picture's columns the feather counts them as the
    new block's (the first block's edge columns were blended 40 % into the grass under them: a grey column on the
    join).  Then `cb_warp`: the strip's columns 1-12 shifted up or down (rows 184 on, a column at a time, at most 6
    rows) so the outline starts at the picture's last height and goes on with its slope, easing into the strip's own
    by column 12 (the left edge: 213 flat for 5 columns, then up the other flank; the right: 189, down gently).
    `cb_ftone` (rows 181-223, replacing `cb_tone` there): per row (rows +- 2) and per kind (grass, blossom) the mean
    R, G, B of the strip's first 20 columns moved onto the picture's last 20, fully up to column 20, gone at 72 (the
    chroma, not only the lightness: the grey-white rows go pink as the edge is), then the strip's first 2 columns
    onto the picture's last 2 (rows +- 1, same kind only) easing out over 12 (the picture's last columns are darker
    in the right bush, b890a8 against f0b8e0: a light line on the join before).  ws_seam (bands ground /
    fronttop / front / bottom, right 181-190 / 190-206 / 206-214 / 214-224, left 181-196 / 196-208 / 208-216 /
    216-224): join step median right 22 / 8 / 14 / 14 (before 24 / 29 / 31 / 13), left 18 / 11 / 9 / 18 (before
    18 / 30 / 124 / 13); rows within the picture's step right 78 / 100 / 100 / 100 % (before 56 / 75 / 62 / 100),
    left 87 / 100 / 100 / 88 % (before 87 / 67 / 38 / 100).  What it still fails is the hand-over / tone / contrast
    of the top rows, where the strip's rows cross the bushes' outline (grass on one side of a row, blossom on the
    other): the right edge's 20 picture columns there are all blossom (the bush in front of the jukebox), the strip
    goes down into grass within ~15 columns.  Weak point: at 21:9 the front repeats source stretches (few clean
    bush windows: the jukebox, the stone pile's hidden tops).
    The left front, third pass (2026-11-15): the left strip's bushes sat lower (tops ~209-213) than the picture's
    left bushes (~196-205), a wide grass valley with loose pink bits on it.  The outline score only asked the strip to
    go on from the edge, and the edge is a valley (213 at picture columns 0-3), so every block stayed in it.  Now
    (left side only; the right strip is byte-identical): (1) `vb_otgt`, a target outline per strip column for
    `VBB_OUTL` bands (`cb_otgt`: the edge's own height for 4 columns, then up to 203 by column 14, then 201 +- 5, the
    picture's left bushes), scored on the window's strip columns (squared rows beyond the tolerance, `VB_TGTW`), and
    with a target the outline context skips a block's feathered outer column (grass-tinted, it read as grass and made
    the next block think the outline fell 2 rows a column); (2) the left front band's windows shift up to 10 rows (6
    before): the clean bush windows are few (picture x 0-95, 202-232; the stones and the jukebox hide the others), and
    lower ones lifted reach the picture's height; (3) `cb_warp` bends 8 columns on the left (12 before), so the edge's
    valley goes on ~6 columns and then rises; (4) `cb_clean` (rows 184 on, after the quilt): 8-connected blossom
    pieces under 40 texels that do not reach the bottom row go back to the grass underlay (a copy of the canvas
    before the front band) with their rim; grass enclosed by the bushes (a valley window lifted brings its grass in
    the reflected bottom rows) is filled, holes of 8+ texels with a 2-texel rim of the bushes' grey edge, from the
    blossom beside it (moved across by the hole's width, whole: per-column copies showed as streaks, copies from above
    brought the bush's top rim in), what is left with the mean of its blossom neighbours, and the filled texels and
    their 1-texel ring softened (3 x 3 mean, twice: a copied patch showed hard edges in the blurred bushes).  Left outline now (16:9,
    outer to join): 205-209 for 20 columns, 196-202 for 20, the valley's flank, 213 for the last 6 and the picture's
    first 4; at 21:9 / 32:9 the strip further out stays at 195-209 with a few shallow dips to ~213 (natural gaps).  ws_seam left (ground / fronttop / front / bottom): join median
    20 / 10 / 9 / 7 (before 18 / 11 / 9 / 18), rows within the picture's step 87 / 100 / 100 / 100 % (before 87 /
    100 / 100 / 88), fronttop and front now pass the texture checks (before: tone, contrast, hand-over); the bottom
    rows are still ~10 levels darker than the picture's (190 / 200; before 186) and fail the tone check.
    Checked (headless): standalone strips at 16:9 and 21:9 (21:9 starts with the 16:9 strip's columns: 0
    texels differ), the game at 16:9 and 21:9, i386 = wasm2c frames; AREA02 s1 / s5 and AREA05 s1 / s3 strips
    byte-identical to the build before; not checked on the device.
  - AREA11 s2 (the cave with the brick tower, 2026-11-15, `gen_cv`; off by default, preview with
    `--ws-backdrop-rooms 11:2`).  Drawn like the others: the 320 x 224 picture (left sprite page (128, 0), right
    columns page (256, 0) u 0-63) plus a quad of the tower's foot and door drawn again over the player (page 256 u
    64-151 v 0-79 -> picture (24, 128)).  Everything at the edges is rock: the ceiling and its light lip, the wall of
    rock pillars, the mossy floor, and on the right the dark shadow band along the wall's foot (rows ~180-208).  Every
    band is quilted from the user's picture (`CV_BANDS`: 28-row bands made bottom-up, each cut into the one below over
    8 rows, windows from any clean column shifted up to 4 rows, the floor from x 0-199 on the left and from the shadow's
    columns x 200-319 on the right, so the shadow band goes on; the tower and the three niches with their tan rims never
    copied: `CV_EXCL`).  New flag `VBB_EDGEW`: the overlap columns next to the new block weigh 4 (the 2 after them 2):
    on a busy texture the columns at the cut decide whether the join shows.  The 90-row bands of the first try showed
    vertical seams at both joins (a window has to match the edge over all its rows); 28-row bands fixed that.  Light
    (`cv_tone`): the strip's luminance per row (rows +- 16, all its columns) mapped onto the mean and spread of the
    picture's 40 columns next to the edge (the cave darkens towards its sides; windows from the lit middle came out
    far too light), then its first 8 columns' mean onto the picture's last 8 (fading by column 40), its first column
    onto the picture's last one (3/4 of the step, fading over 6).  ws_seam (bands of 28 rows): right 7/8 pass (the
    one failing is a tone check where the picture's last 16 columns are a dark cleft), left 6/8 (a tone / contrast check
    and a stripe-period check; every join step is within the picture's own).  Weak points: at 21:9 and wider the
    pillar rhythm of the blocks shows (a light pillar and a dark cleft per ~21 columns) and the ceiling's dark
    underside runs on as a long horizontal band on the left (it does continue the picture's ledge).
  - AREA09 s5 (the brick wall with the staircase, 2026-11-15, `gen_st`; off by default, preview with
    `--ws-backdrop-rooms 9:5`).  The picture, plus the stair drawn again over the player as two quads (page 256 u 64-255
    v 0-151 -> (0, 80), u 64-191 v 144-255 -> (192, 8)).  Measured: the rail's top row is yr(x) = 203.6 - 55 x / 90 at
    every column (a 16-column vertical profile of the stair matched along it), the marble stringer from yr + 35 to its
    lower edge at 73.3 - 0.013 x rows below the rail (the band widens slightly towards the bottom left), one step
    (22.5, 13.75), so four steps are exactly (90, 55) (that shift has less error than (89 / 91, 54 / 56)).  The strips:
    the wall quilted from the picture (28-row bands, windows of any clean column shifted up to 10 rows; the stair band
    and 2 rows round it, and the sconces with the core of their glow, never copied: `vb_exf`, a new optional exclusion
    function, and `ST_EXCL`), then relit: each copied texel times the light wanted where it lands over the light where
    it came from (`vb_srcmap`, a new optional map of where each texel was copied from; the light: the wall's luminance
    averaged over 17 x 17, stair and sconces out).  The light wanted: on the left, the edge's light per row with the
    edge sconce's glow (flame (26, 120)) falling off as S^2 / (S^2 + r^2), S 30, towards the edge's 20th percentile; on
    the right (mostly the wall in the stair's shadow, whose light runs in bands along the stair) the light of the edge
    column where the texel's line parallel to the stair meets it.  The stair: the picture's own four steps further in
    ((x + 90, y - 55) on the left, (x - 90, y + 55) on the right, eight steps where four leave x 8-300), rows below the
    rail scaled by the band's width at both places, so rail, balusters, steps and the stringer's lower edge go on along
    their own lines; its light per row of the cross-section matched at the edge.  Join: the wall's first 8 columns'
    mean per row onto the picture's last 8, its first column onto the last one.  Fixed on the way: the right strip had
    an orange line under the stringer (the edge light of the stair's rows was filled from above the rail; now from
    below), ghost glows at 21:9 (glow cores now excluded).  ws_seam: left 8/8 bands pass; right 5/8 (the three failing
    are the bands the diagonal stair crosses: the picture's last columns and the strip's first ones hold different
    shares of stair and wall by design; the joins on the stair are exact copies).  Weak points: the marble's cracks
    recur four steps apart in the strip (the copy); the stair copy comes from 90 columns in, lit a little differently
    (matched per row at the edge only).
  - AREA09 s3 (the treasure hall, 2026-11-16, `gen_th`; off by default, preview with `--ws-backdrop-rooms 9:3`).  A box
    room seen frontally: the back wall with the relief and the chandelier, and two side walls running towards the
    camera, each with an arched door (drawn again over the player as two quads: page 256 u 64-103 / 104-143 v 0-135 ->
    picture (0, 72) / (280, 72)), a beam along the top, a recessed plaster panel (the grey line under the beam is the
    recess's top), a wooden dado (a light ledge, a rail, a panel with a gold inlay, a base) and the floor's grey border
    with the red carpet.  Past the 4:3 edges there is only more of those side walls, nearer the camera.  Measured: both
    side walls vanish at (159.625, 117.25) (the row profiles of the edge columns matched against columns 58-68 /
    252-262 along the lines through the point, best fit on each side separately: (159.5, 117.25) and (159.75,
    117.25)).  A homothety about the vanishing point (on the screen) is a move along the depth (in the room): it maps
    every element parallel to the depth axis onto itself (the beam, the recess's top, the dado's rails and panel, the
    floor's border, the carpet's edge).  So the walls are rectified: column k of the rectified picture is the picture
    column at distance D(k) = de q^k from the vanishing point (de the edge's distance, q = (de - 1) / de, so one
    column per step at the edge; integer tables), its row j the picture row vy + (j - vy) D(k) / de (j is the row at
    the edge).  In those coordinates every element of the wall is a horizontal band and the move along the depth a
    plain shift, so `vb_quilt` continues the walls outwards as in the frontal rooms (rows kept on the beam, dado and
    floor bands; the plaster's windows may move along the rows, 24-row bands), the arches never copied, and the strip
    is mapped back: strip column X is at distance de + X (rectified column k with D(-k) = de + X), its rows j = vy +
    (y - vy) de / (de + X).  In the plaster's rows nearest texels both ways (bilinear halved its fine grain).  Below
    the plaster (the sill, the dado, the floor) the strip is not read from the quilted canvas but straight from the
    picture, in one step: the canvas texel nearest the strip texel gives the quilt's source (`vb_srcmap`, a rectified
    texel), the fractional offset is carried over, and that rectified position is mapped to the picture: the nearest
    rectified column (the wall's vertical lines, the slats and the panel frame, stay one texel wide) and linear along
    it (a line along the depth is the same rectified row in every column, so it keeps its slope), plus the join's
    tone correction (canvas after / before `th_join`).  The first version resampled twice (bilinear into the
    rectified picture, bilinear back), so the lower wall softened at the join: the slats' contrast halved, the
    inlay and the rail's highlight went wider and fainter, and the first strip columns showed as a faint vertical
    line through the rail and the panel (the user's marked regions next to both arches; ws_seam gradient energy on
    the panel rows: picture 7.2, strip 5.7 before, 7.2 / 6.7 after).  Between the edge and the arch there are only 14 clean columns of plaster and dado, so the
    windows also come from the other side wall's rectified columns, laid next to the wall's own in the screen's order
    (a texel keeps its left / right neighbours: not mirrored); the plaster's windows only from the 34 rectified
    columns nearest the edge (further in, the texels are magnified 1.5x or more).  Light: the plaster's local light
    (7 x 7) pulled towards the edge's light of its row, keeping 1/5 of its variation (the recess's mottling is larger
    in the middle of the wall, and the windows came out blotchy); then per row the strip's first 8 rectified columns'
    mean onto the picture's last 8 (fading by 40) and its first column onto the edge's (fading over 6).  0.2 s per
    room entry (pad 53; 0.4 s at 32:9).  The panel cut by the edge goes on to the end of the strip without a new
    frame and the recess without its near end: the picture does not show where they end (with the arch read as a
    semicircle the camera is wide-angle, f ~ 134 texels, and a panel as long as the back wall's would end ~260
    columns past the edge).  ws_seam (`beam:0-40;plA:46-88:310;plB:88-128:310;ledge:132-152;panel:152-203`): every
    join step within the picture's own (rows within it 85-100 %); the floor band (203-224) shows join steps on its
    first and last rows, where the dado's foot and the carpet's edge cross the join on a slant (the 8x crops show
    them going on).  Weak points: the plaster further out reads a little greyer and more mottled than right at the
    edge (it comes from the middle of the recess); the dado panel's vertical grain repeats every 6-9 columns (14
    source columns per wall); at 32:9 the outer plaster is magnified ~2x.  Checked (headless): standalone at pads 53,
    120 and 266 (a wider strip starts with the 16:9 one's columns: 0 texels differ), the game at 16:9 and 21:9,
    default flags (off) unchanged, the other rooms' strips byte-identical to the build before (pads 53 and 140; the
    only shared change is `vb_quilt`'s candidate buffer, 320 x 32 -> 320 x 128, which only lets larger bands run),
    i386 = wasm2c frames; not checked on the device.
    The cut at both joins of the lower wall (the user, after the one-step read: "it's the same as before"): every
    sloped line of the sill, rail, inlay and dado foot was about 1 row higher in the strip than its continuation (the
    edge rows fitted over picture columns 0-12, the strip's measured per column).  Two causes.  (1) The picture is not
    what is on the screen there: the arches are drawn again over the player as two quads of 40 x 136 pixels whose
    texture spans 39 x 135 texels (u 64-103 / 104-143, v 0-135), so the quad shows a slightly shrunk copy: the software
    renderer (texel at the pixel rounded half up) shows the edge columns one row lower from row 141 and the right
    quad one column further left from column 301, the OpenGL renderer (truncating like the PS1, half-pixel shift)
    from row 77 / its pixel 2.  `grab` now also records the over pieces' opaque texels (`pic_ov`, appended to the
    `PORT_WS_BACKDROP_DUMP` file; the standalone reads it when there, `WSB_GL=1` for the OpenGL model), and `gen_th`
    first rebuilds the picture as shown (`th_shown`, the active renderer from `port_gpu_is_gl`; matches the frames
    texel for texel in the edge columns, both renderers) and rectifies that.  (2) The two walls are not drawn alike:
    in the rectified rows the right wall's lines lie 0.3-0.6 row higher than the left's, and the quilt takes runs of
    the other wall's texels, each run half a row off.  `th_register` measures it at run time (per row from the sill
    down: the shift, at 1/16 row, of the right wall's luminance profile down its 13 edge columns that best matches
    the left's over +-4 rows, kept on edges, interpolated between, smoothed over 5 rows: -0.41 at the sill's top, -0.31
    at its foot, -0.38 at the rail, -0.5 at the inlay and lower rail, -0.56 at the dado's foot), and the other wall's
    texels are read that much lower / higher.  Steps at the join (strip columns 1-4 against the line's continuation,
    rows; left / right): before sill foot -1.27 / -0.59, ledge shadow -0.99 / -0.66, rail top -1.23 / -0.88, rail foot
    -1.09 / -0.55, inlay foot -0.81 / -0.77, lower rail top -0.99 / -0.60, lower rail foot -0.86 / -0.37, dado foot
    -0.73 / -0.13; after every line within +-0.3 row on both sides with the software renderer and within +-0.4 with
    OpenGL (sill top, a soft edge, +0.17 / -0.21), and no run of the strip off by more than the line's own pixel
    staircase (+-0.25-0.5); beam, recess line and plaster unchanged (within 0.2).  At OpenGL internal resolution > 1
    the HD picture's quads are a continuous stretch; the strips use the 1x model (within a fraction of a row).
  - AREA09 s4 (the rock wall with the stair down to the right, 2026-11-16, `gen_rw` in `runtime/ws_backdrop_rooms2.inc`;
    off by default, preview with `--ws-backdrop-rooms 9:4`).  Dropped twice before (below); redone with fresh eyes.
    The picture, plus the stair drawn again over the player as two quads (page 256 u 64-255 v 0-151 -> (0, 8), u
    64-191 v 144-255 -> (192, 120)).  A rock wall lit by five sconces, each on a rock mound, the mounds in a row along
    the stair one every (50, 30.5); the stair (rail, balusters, red treads, the marble stringer) from the top left to
    the bottom right, in perspective (the balusters 19.5 columns apart at the left edge, 25 at the right one, the
    stringer widening): the rail's top row yr(x) = 9.6 + 0.6167 x, the stringer's lower edge 71.6 + 0.032 x rows under
    it (column profiles); one step along the rail (20.4, 12.6) at the left edge, (24.5, 15.1) at the right one (2-D
    matches of the stair band against itself, per side: a single projective step for the whole stair left the treads,
    which lie deeper than the rail, misaligned).  The strips:
    - the wall: a new 2-D quilter (`rq_quilt`: block columns from the join outwards, each top to bottom; windows from
      a candidate list on a grid of 2, overlap error against the picture's edge columns or the canvas, minimum-error
      cuts both ways, never mirrored; windows near where they go or near the last four used penalised) run on the texels over their light (the wall's luminance averaged over 17 x 17, stair and sconces out),
      so a window from a sconce's glow and one from the shade join by their texture, not their light, then lit with the
      light wanted where it lands (the slow part of the first try, relit matching, is now one division per texel).  On
      the right the windows come only from the wall more than 52 rows over the rail with the sconces and their glow's
      core (radius 22) out: no mound or sconce is copied, so the strip has none and the mound row ends with the
      picture's last mound; the light wanted is the edge column's light of the row with the last sconce's glow
      (flame (283, 125)) falling off as S^2 / (S^2 + r^2), S 30, and in the rows of the mound cut by the edge (138 down)
      eased over 24 columns to the wall's light over it, so that mound closes.  On the left the windows come from the
      rock under the stringer, lit as the edge column where the texel's line parallel to the stair meets it (the
      shadow under the stringer runs along it); then per row (rows +- 16) the wall's luminance spread (its first 40
      columns) onto the picture's 32 columns next to the edge (x 0.8 .. 1.6: the left rock came out flatter);
    - the stair: the picture's own stair k steps further in (the fewest that land 3 columns inside), its rows under the
      rail scaled by the band's widths there and here (the stringer's lower edge goes on along its own line); on the
      stringer's face (34 rows under the rail on) the copies k and k + 1 are cross-faded over the 6 columns before k
      changes (the marble's shading is not periodic: hard seams every step before); on the left the source row is
      taken at the source column's own rail line, linear between the two nearest rows (+3/16 row, measured at the
      join), so the rail and the stringer's edges land within 0.25 row (nearest texels: up to 0.5 off); on the right
      nearest texels (there the picture is the stretched quad as shown, and interpolated rows made the rail 0.7 row
      thicker at the join);
    - the picture as shown: the stair's quads span one texel less than their pixels (191 / 127 texels over 192 / 128
      columns), so on the screen the right edge's stair is up to a column / row off the picture; the strips are made from
      the picture as the active renderer shows it (`th_shown`, gen_th's model; checked: the frame's picture matches it
      in every edge column);
    - the join: per row the wall's first 8 columns' mean RGB onto the picture's last 8 (fading by 40), its first column
      onto the picture's last one (fading over 6).
    Steps of the sloped lines across the joins (strip columns 1-8 against the line fitted on the picture's columns
    1-14, from the game frame, software renderer): left rail top -0.12..+0.25 row, stringer's lower edge -0.05..+0.26;
    right rail top -0.37..-0.02, rail bottom +0.24..+0.49 (columns 1-6; 7-8 cross a baluster).  ws_seam (right, bands
    0-40 / 40-80 / 80-120 / 100-140 / 140-180; left 12-80 / 90-130 / 130-170 / 170-224): every join step within the
    picture's own, all pass; the right bands the stair crosses (180-224) differ by design (stair against wall shares).
    0.5 s per room entry at 16:9 (both strips; 0.9 s at 32:9).  Width-independent (pad 120 starts with the pad 53
    strip: 0 texels differ).  With the OpenGL renderer (xvfb, `--window --renderer gl`) the right join measures the same; on the left
    the quad's own truncation (one row up from its row 5, one column left from its pixel 2) puts a 1-row kink in the
    picture's rail inside its first columns, so the line fit there is no reference; at 8x the rail goes on without a
    visible step.  Checked (headless): 16:9 and 21:9 in the game, i386 = wasm2c frames (identical), 4:3 identical with
    `--ws-backdrop on`, the default (off) identical to `--ws-backdrop off`, AREA09 s5 / s3 and AREA11 s2 strips
    byte-identical to the build before (pads 53 and 140); not checked on the device.  Weak points: the stringer's copies are 1-3 steps away, so its cracks recur every ~20 columns
    (softened where k changes); the right strip's wall is evenly lit (no further sconces) and a little greyer than
    the glow-warmed wall at the edge; the treads under the rail are copied with the rail's step, so at the strip's
    outer end they sit up to a texel off their own perspective.
  - AREA08 s1 / s3 (the lake, the same picture; looked at again 2026-11-16, not delivered).  How it is drawn (from
    `--dump-draws`): the water first (two quads of page 256, u 64-255 v 0-119 -> picture (0, 104), u 64-191 v 120-239
    -> (192, 104)), then the picture's two sprites over it (page 128 and page 256 u 0-63, texel colour 0 clear: the
    trees' feet, the pier and the near leaves stand in the water), then the light rays: a 4 bpp layer (pages 384 /
    448, CLUT (128, 510), 14 grey levels) drawn semi-transparent with B + F (checked against the frame).  `grab()` as
    it is would put the water over the trees' feet.  The rays come from one point above the frame, C = (30.25,
    -15.25) (fitted: the luminance gradient across the layer's rays is perpendicular to the line from C, residual 2 %;
    the left and the right rays fit the same point), and the glow round the source is round about G = (12, -44)
    (tone 25 to 50 texels from G, 0 from ~125).  A prototype (rays continued along their lines from C with their own
    fade, the glow by its radial profile, added B + F; the picture quilted in three bands) showed what is still
    missing: the near leaves (a big foreground spray at the left edge, rows 60-190; light-green leaves and the crown at
    the right edge, rows 0-140 and 175-215) are cut by both edges, and the picture has no clean leaf windows to go on
    with them without copying the same leaves next to themselves; the right edge's crown needs foliage from the top
    canopy (rows 0-45) taken at other rows.  Not delivered until that is solved.
  - AREA17 s1, the Iron Castle's entrance, done 2026-11-17, approved by the user and on by default (`ic_take`, `runtime/ws_backdrop_castle.inc`;
    its header has the measures): the row's own sky with noise clouds low over the horizon, the grass, the castle's copper
    skirt down to the grass (shaded as the edge's own copper), and the three chains the edges cut carried on with their
    own texels one link period back (the left big one down to the grass over a shadow). The strips are made for all 384
    rows and the frame's 224 handed wherever the game puts the picture. Checked on the PC (headless, soft renderer) at
    16:9, 21:9 and 32:9; 4:3 and the default 16:9 frames are unchanged. Weak points: the skirt in the strips is a plain
    dome (no plates or rivets); the left big chain ends flat on the grass. Not built with wasm2c, not tested on the
    device or GL.
    Second pass, 2026-12-15 (the user: "de 10"; `ic_ribs`, `WS_GEN_VERSION` 10): the plain dome is gone. Beside the
    castle three copper ribs a side fan from an apex at the picture's edge down to the grass (tables `IC_RB` apex row /
    feet row / ground width, boundaries = width thirds x t^0.75 with a bulge), each shaded as a cylinder (`IC_SH`) with
    the texture of the picture's own lobe (columns 32-59, rows 290-347, over its mean), rounded feet, the picture's
    rivet copied four times a side (`IC_RV`), a shadow on the grass, and the first 3 columns toned to the picture's edge
    texel. 12 samples a texel: one sample gave moire where the ribs are under a texel wide, and merging them there left
    a plain piece at the apex the user saw as "not drawn". This changes 16:9 too. i386 = arm64 code on the PC at 4:3
    (unchanged), 16:9, 21:9, 32:9 (PAL). Not run: USA, GL, a device. Rejected by the user: far mountains / a wooded
    ridge behind the endless field (leave the field as it is).
    Third pass the same day (`WS_GEN_VERSION` 11), after the user's circles on the left strip: the thin chain was
    hollow (only its dark outline was copied: `ic_chain` now takes its grey inside too) and cut 156 columns out (the
    link-period search stopped at 13 periods: now 47); the big left chain stopped on the horizon although the picture's
    shadow band falls 0.55 rows a column towards the viewer: the chain now goes on at its own 2 rows a column to the
    frame's bottom and the band is carried on until the chain lies on it; a chain texel needs two chain neighbours (loose
    specks); the sky is the edge column's most frequent sky colour (the row mean was a level darker: a line at the join),
    the cloud an edge cuts is closed as a lobed puff as defined as the picture's (the 9-row blur gave smears and a cut),
    and the first 24 sky columns take the difference left at the edge, fading out.
    Later passes the same day, closed by the user ("lo damos por terminado"; `WS_GEN_VERSION` 20): the chains hang
    (a sag growing with the square of the way out, then straight: the big left one 2 rows a column -> 1, the thin one
    1 -> 0.45) and are cut out cleanly (`ic_grey`, `ic_chain_clean`: neutral steel only, 6 of 9 neighbours, no bright
    rim; the mask is 2 columns wider than a link period so period ends keep their neighbours); the big left chain's
    shadow is the chain's own silhouette laid on the line measured on the picture's shadow (rows 353-362 at the edge,
    0.65 rows a column, 0.5-0.7 of the lit grass), growing wider towards the viewer as the user asked, and the ribs'
    grass shadow stays off the lit grass of the first columns; the puff that closes the cumulus cut by each edge starts
    from the edge rows' own amount and blotches and clears to white over 28 columns.  The clouds: the picture's sky is
    clear but for that one cumulus (`PORT_WS_BACKDROP_DUMP` writes this room's 320 x 384 picture); opaque shapes,
    mottled ones, lobed cumuli ("Super Mario"), billowed rims and a clear sky were all tried and the user chose the
    release's soft clouds: do not restyle them.
  - AREA11 s1, the Lumberjack Factory, done 2026-11-17, approved by the user and on by default (`gen_lf`, `runtime/ws_backdrop_factory.inc`; its
    header has the measures): sky from the picture's plain gradient; trees as ragged crowns lit from the upper left, their
    texels 8 x 8 windows of the picture's clean foliage chosen by overlap and tone, lit through the foliage's own colour
    ramp; the deck's front carried on at its 76-column period with the sand under it; left, the hut's eave to its corner
    and the brace's end; right, the 6 missing columns of the door's jamb, the shed's edge and its shadow, the deck and
    the trees behind. Checked on the PC (headless, soft renderer) at 16:9, 21:9 and 32:9; 4:3 and the default 16:9
    frames are unchanged. After the user's first look ("the cuts and joins show a lot"): the left strip's foliage starts from the picture's own
    edge columns and takes their tone and tree top, the deck's top is in the sun on both strips (it was wrapped with the
    hut's shadow), the right trees come up from behind the shed. 2026-11-17, from the device: the black line in the right jamb (the picture's columns 318-319 keep the broken rock's dark texels; `lf_fix` draws them again when the game draws the open door) and the strip's jamb ending at the picture's door foot (row 174, it went on to 183). Weak points: the rock's shadow
    on the sand ends at the 4:3 edge while the rock is whole. Not built with wasm2c yet, not tested on the device or GL.
  - AREA08 s1 / s3, Baccus Pier, done 2026-11-17 (`gen_pr` / `pr_take`, `runtime/ws_backdrop_pier.inc`; approved by the user on the
    game's captures and on by default since 2026-11-17; the look was settled on prototype renders, option by option).
    The picture's layers are read from VRAM (`pr_take`: the water quads' texels, the 4 bpp ray layer).  The strips:
    (1) the scene without the pier (its texels back to the water layer) goes on past each edge from the picture's
    other side, never mirrored, from the column that matches the edge column best (sum of absolute differences over
    offsets 1..69), its tone brought to the edge's over 28 columns; (2) a nearer tree right at each join, behind the
    leaves the edge cuts (the user asked for a tree that "connects with those leaves" and for it to be nearer): the
    big middle trunk (columns 188-223, rows 30-165) drawn 1.7 times nearer at the left and 1.5 at the right, scaled
    about the horizon (row 113); its bark is the trunk's 5 x 5 mean shading at that scale plus the bark's grain at the
    picture's own texel size (a plain enlargement showed horizontal bands, which the user rejected); its foot, which
    the pier's post hides in the picture, is bark of the clean rows above and meets the water in a U (0.16 of its
    width deep, a dark contact line; the user: "more like a U", "fill it up to the U"), the reflection below follows
    that curve; (3) the leaves cut by the edge are completed, each along its own axis: its texels are flood-filled in
    the picture (similar colours, 26 columns in), the axis is the direction of largest spread among 32, the width the
    5-95 % range across it, and it goes on as a lens (4.2 widths long, at most 16 columns past what is visible) in its
    own colours across its width; runs without a clear leaf get a short tip; (4) the light: the glow's radial profile
    about (12, -44) (the 15 % point of each ring of the ray layer) and the rays crossing an edge continued along their
    lines from (30.25, -15.25), added like the game's layer.  Rejected on the way (do not try again): loose leaves
    drawn in the strip without a tree behind them ("they make no sense", "they look like they are falling").
    Checked headless 2026-11-17: 16:9 / 21:9 / 32:9 in the game, i386 = wasm2c frames (16:9, 21:9), 4:3 identical
    with the flag, the default identical to `--ws-backdrop off`; not on the device, not on the GL renderer.  Weak
    points: both near trees are the middle trunk again (the original stays in the picture); at 32:9 the picture's
    trees repeat; the near trees' bark is smoother than the picture's.
  - Looked at in the same round (2026-11-16) and dropped, with the reason: AREA18 s2 (the witch's kitchen: rafters of
    a roof slope cut by both edges, a cupboard / shelf wall at the left and a bunch of grapes cut by the right edge:
    every edge holds objects, nothing to continue without inventing them; since done by continuing each object on its
    own lines, `gen_kt` below), AREA10 s8 (the wise man's room: its picture
    is a 256-column vignette with rounded black corners at frame column 32, not the hook's (0, 16) sprite), AREA11 s1
    (the cage scene: the hut's roof and its bracket cut by the left edge, the box's riveted door frame by the right
    one), AREA16 s3 / s6 (gears and blue beams cut by both edges; since done, below: the "beams" are two cog wheels), AREA17 s1 (a 384-row picture drawn from frame row
    -144: not the hook's layout), AREA17 s5 (the engine room: pipes and machines cut by both edges; since done
    below), AREA18 s1 (the Y crossing: not a picture; its walls and floor end just past 4:3: "3D room floors"
    above), AREA09 s4 again
    (the sconces stand on rock mounds spaced (50, 30.5) along the stair, not a multiple of its four steps (90, 56):
    the right strip would need a new mound and sconce copied from the picture's, a visible duplicate one period from
    the original; since done without copying any mound or sconce, above).  The re-scan of the 96 debug-select rooms at 16:9 found no other fixed-camera picture rooms than
    the ones listed here.  (It missed AREA06 s2, a fixed picture with flat clear-blue strips, and the scrolling
    pictures such as AREA06 s1: tools/ws_survey.py lists them; AREA06 s1 / s2 and AREA09 s2 since done, below.)
  - AREA09 s4 (the rock wall with the stair down to the right) was tried with the same generator and dropped: the left
    strip (the rock under the stair, windows translated along the stair) worked, but the right strip lies next to the
    row of sconce mounds along the stair, whose windows came out as dark shadow fragments; matching on relit texels
    fixed that but cost 8-20 s per room entry (the others take ~2 s); since done (above: matching on the texels over
    their light, 0.3 s).  Not attempted: AREA16 s4 (its picture is 672 rows,
    drawn as three 256-row sprite sets shifted by the camera: the hook only takes a picture whose left sprite is at
    frame row 16; since done, below), AREA08 s1 / s3 (a 4 bpp layer of near trees and translucent light rays over the 8 bpp picture, CLUT
    row 510: the rays converge on a point above the frame; looked at again, above), AREA16 s5 (the bell tower: pillars cut by both edges;
    since done, below).
    Checked (headless, 2026-11-15): the two new rooms at 16:9 and 21:9 (standalone and in the game), 4:3 identical with
    `--ws-backdrop on`, off by default (the clear colour), AREA02 s5 / s1, AREA05 s1 and AREA19 s1 strips byte-identical
    to the build before (standalone, pads 53 and 140), i386 = wasm2c frames; not checked on the device.
  - AREA17 s3 / s4 (the Iron Castle hall, 2026-11-16, `gen_hl`; off by default, preview with `--ws-backdrop-rooms
    17:3,17:4`; both sections show the same picture, so the same strips).  The left part is drawn 256 x 256 (clipped
    by the frame), the right 64 columns from page (256, 0); no piece is drawn again over the player (the vases are part
    of the picture).  A box hall: the back wall frontal (windows, the shield panel, the balustrade) and two side walls
    running towards the camera past the corner pilasters, each with a panel (a gold / copper frame, a narrow pane, a
    bolted bar, then a wide pane cut by the edge), the cornice above, the balustrade (handrail, slats, base) below and
    the tiled floor.  The earlier note ("the walls are oblique") was wrong: the camera is pitched up.  Measured: every
    vertical edge (the back wall's bars and frame, both pilasters, the side panels' bars and frames; 8 edges tracked to
    0.1 texel) meets at (153.04, -1921.1), each slope within 0.003 of the fit; the horizon at row 155.5 (where each
    side wall's handrail top and foot meet); the side walls' lines vanish at column 161 (left) / 160 (right, mirrored
    159) on it: the rectified cornice, frame, handrail top, base and foot level within 0.2 row per 10 columns (the
    walls run straight to the camera, like the treasure hall's).  So each side wall is rectified exactly: rectified row
    j = where the point's line to the wall's vanishing point meets the edge column (rows are the wall's lines), rectified
    column k = its position along the wall (the vertical through it, a line through the verticals' vanishing point,
    met with the line of row 100: affine in 1 / distance to the vanishing point), scaled so the slats' period (13.25)
    is 13 columns.  There the panel's frame and bar, the slats and the rails are an upright rectangle pattern.  The edge
    column is not a rectified column (the verticals lean 0.07 texel a row there): the rectified picture starts at k = -9
    (the edge at the top) and the texels between there and the edge on the lower rows are the band's own texels 13 (the
    floor 18) columns further in.  The strips: the cornice (rows 0-13), the handrail with the slats (129-184, one band:
    the slats on their period), the base (184-197) and the floor (197-224) quilted with `vb_quilt` in rectified
    coordinates from the wall's own columns (k -9..40, the floor -9..28: the vases and the corner never), then read from
    the picture in one step through the quilt's source map (bilinear with the fractions sharpened x2 about the middle:
    the slats' and rails' gradient energy next to the join 92-96 % of the picture's; plain bilinear 75-80 %).  The
    panels (rows 13-129) are framed panels side by side along the wall; rectified, from the corner outwards, each is
    its frame's rim and wide bevel (the side facing the camera: white rim, rounded corners), its pane, then its far
    side, the bronze bar with the two screws (that side's bevel faces away from the camera, only the bar's top shows),
    and the next panel's rim follows the bar at once.  The picture shows one panel whole by the corner (A) and the next
    (B) cut by the edge: B's thin bright rim, its bevel (dark: the metal reflects another way there, though it is the
    same bevel as A's gold one, mitred into the frame's top bevel the same way) and the first columns of its pane (lit
    grey).  Measured on rows 40-100 (gradient peaks, rectified columns, left / right wall): A's bar 12.37..16.29 /
    12.06..15.90 (its lit outer edge is B's rim), pane ..29.29 / ..29.52, the bevel's inner shadow ..31.9, bevel ..40.49
    / ..39.92, rim ..43.27 / ..43.01; B's rim 10.58..12.36 / 10.24..12.06, its dark bevel from about 1 / 0.5 (the lit
    pane's end is a soft reflection boundary, 0-2.3 depending on the row).  The rims' outer edges are 30.90 / 30.95
    columns apart (the inner ones 29.8: B's bevel looks 2 columns narrower, the frame's relief seen from another angle),
    so the period is 30.9 and the edge (k -7.3 on row 0, -5.2 on the pane's top row 28, -3.2 on row 60, 0 on row 100,
    +2.1 on row 128) cuts B's pane in its corner-side third on the upper rows and its bevel's start below.  The strip
    continues from exactly there: every texel is A's texel at the same offset in the unit (k + 30.9, + 61.8, ...: the
    same rectified row, read at its exact position, so every line, rounded corner and screw goes on), so at 16:9 it
    shows the rest of B's pane, B's bar with its screws, then the next panel whole (rim, bevel, pane) and its bar
    at the screen edge.
    The light (2026-11-16, `hl_light`; "falla en la iluminación": B's continued pane showed A's bright band by its bar
    and A's streaks, and the panel further out A's gold glare and bright pane).  The walls are polished metal lit by
    reflection, so each part's tone changes along the wall its own way; measured B against A at the same offset in the
    unit (rectified, left / right wall): the pane x1.3 / x0.9 (B 177-208 / 100-140 by the edge, A's flat part 125-160 /
    125-165; on the right B darkens downwards, 136 on row 40 to 107 on row 80, where A brightens 145 to 160), the
    bevel x0.05 / x0.3 (B's is black / dark brown, A's gold rising from 90 by the pane to a glare of 197 by the rim),
    the rim x0.8 / x0.85 (B 181-197, A 212-247), the frame's top member x1.2-1.4 / up to x2 (145-195 by the edge,
    110-130 by the corner: brighter towards the camera), the cornice level (25-36 all along).  A's pane is no flat tone
    either: +9 % by its bar (164 against 151 on row 60) and falling off into its inner shadow from k 27; B's lit pane
    ends about 1.5 / 1 column later than A's (its falloff 180, 171, 147, 108, 59 at k -2..2 on row 60, left).  So
    every panel texel is A's texel times a smooth light ratio (A's texture kept, its light replaced; integer, the same
    on every build): B's light over A's, both box-smoothed within the part (+-1 column, +-2 rows; the parts: bar,
    pane, the bevel's first 3 columns (the inner shadow), the rest of the bevel, rim) where B shows, held over the
    part from there (from the nearest row measured at that offset, else along the row; the inner shadow scaled as B's
    pane's level goes); on the pane B's level by the edge (its two brightest texels there, 9-row mean, held from the
    nearest row once the edge is past the pane) held flat across the pane over A's linear light (fitted on A's flat
    part, k 17.5-26.8), so A's bright side by its bar does not come back and its inner shadow does; the rim B's
    brightest texels over A's; B's bar (never shown) the rim's ratio, at most 1; where B does not show, the frame's
    gold on the pane's columns (the rounded corners, the bar's flare at the pane's foot) takes the bar's or the
    bevel's ratio by how gold A's light is; each channel within -20 / +25 % of the luminance ratio; the pane's end and
    the inner shadow meet smoothly (+-1 column), and B's pane's end is no brighter than its pane's level or its edge
    texel (no line down the pane by the join).  The panels further out follow the trend damped: the ratio to the power
    1.25 (C), then 1.375, a brightening held at B's (not on the inner shadow), never under 0.35 of A's light: C's bevel
    is a dim bronze (35-60) instead of A's gold glare, its pane B's level, its rim B's.  The rest to B's edge texel is
    added at the join, fading out over 3 columns (exact there).  Only the panels' rows change (rectified 13-129): the
    cornice, the handrail, the slats, the base and the floor are byte-identical.  Before that, A's texels were scaled
    per row by B's pane over A's pane only on B's pane and copied as they are further out.  Rejected
    versions: the third one took the unit as the window (B's dark bevel and lit pane, k -8..7) + A's bar, pane, bevel
    and rim, period 51, starting at the edge: right against the picture's half panel (B) it drew a whole new frame's rim
    and bevel instead of closing B first ("En el corte ya hay media ventana y has dibujado una entera pegada en lugar
    de cerrar la que ya hay antes de empezar otra"; rejected in review).  The second rounded to rectified texels and
    switched between a glass fill and the picture per texel: 1-texel steps on the rim and the glass (rejected).  The
    first continued the edge's colour along the wall's lines over the whole strip: a plain grey slab with no frame or
    screws (rejected).
    The handrail's lower edge (its shadow on the slats) is no line along the wall: it is all but level on the screen (row
    146.3, rising 0.03 a column inwards), so in rectified rows it drifts 2 rows along the wall and the quilt's windows
    from further in put it 0.9 row too high at the join; the windows' rows are moved so it lies on its own screen line
    at the source column and at the strip texel (fully at row 146, fading to none at 138 and 166).  Join steps (strip
    columns 1-4 against each line's continuation fitted over picture columns 0-12, rows; left / right): cornice -0.27
    (right: a soft line, within its noise), frame top -0.20, handrail top -0.17 / -0.07, handrail's lower edge -0.00 /
    +0.40 (before the fix -0.94 / -0.81), base top -0.24 / -0.13, base foot -0.34 / -0.29, foot -0.49 / -0.08; the
    8x crops show every line going on.  Tone per rectified band next to the join (strip columns 1-12 against the
    picture's 0-11): handrail and slats +-5, base +-5, floor within 6.  ws_seam (`cornice:0-13;frame:13-28;
    pane:28-110;fbot:110-129;rail:129-148;slats:148-184;base:184-197;floor:197-224`): the handrail and floor pass;
    the others fail its texture checks because the picture's 16 edge columns hold other elements (the black band and
    the bar next to the pane, the steep cornice lines across 4-column groups) and the slats' period widens outwards
    (perspective); in the panels' rows the line measure fits over picture columns 0-12, which hold B's pane's rounded
    corner and soft edges, so the 8x crops and per-column half-level crossings are the check there (the pane's top on
    the left wall: the picture's last columns 28.4-28.5, the strip's first 28.4).  Weak points: B's continuation is A's
    pane at B's tone (B's own pane further out is not visible); its bevel is dark and the next panels' are gold (A's),
    as the picture lights them; the frame's relief makes B's bevel 2 columns narrower than A's, the next panels are
    A's size; the panels and slats are the picture's own, so the strip repeats them (as the wall does).  0.02 s per room entry (pad 53, 266 alike).  Checked (headless, this version): the
    game at 16:9, 21:9 and 32:9 (a wider strip starts with the 16:9 one's columns: 0 texels differ), only panel-row
    strip texels changed against the previous version (the cornice, handrail, slats, base and floor byte-identical),
    the OpenGL renderer's strips = the software one's, 4:3 and default flags (off) unchanged, i386 = wasm2c frames
    (16:9, 21:9); not checked on the device.
  - AREA16 s3 / s6 (the gears room, 2026-11-16, `gen_gr` in `runtime/ws_backdrop_gears.inc`; off by default, preview
    with `--ws-backdrop-rooms 16:3,16:6`).  Both sections draw the same picture (pages (128, 0) / (256, 0) u 0-63, 256
    rows drawn; VRAM compared: identical).  What differs is the foreground: the two big blue shapes at the lower edges
    are cog wheels (rim, teeth, spokes; their hubs under the frame), in the picture and drawn again over the player as
    quads of page (256, 0) (u 64 v 0 144 x 144 at x 0, u 64 v 144 72 x 96 at x 244; s6 also u 184 v 216 64 x 40 at
    252, 184): at picture row 80 / 128 in s6 (on the picture's wheels) and 24 rows higher in s3 (rows 56 / 104), where
    the quads' wheels stand over the picture's and end at the quads' last row (200): the 4:3 picture of s3 already
    shows a doubled rim and a cut at row 200 (checked on the debug select's default flags only; a slip of the PAL disc, since put right: the third version below).  The quads' wheels
    are another render of the picture's (44 % of their texels equal the picture's under them); the right quad lies 3
    columns left of the picture's wheel and ends 4 columns before the edge, so the picture's own wheel shows in the
    last 4 columns (a dark sliver in the cut tooth, the game's).  The renderer draws the quads over a texel less than
    their pixels (as in the treasure hall); the generator reads the texels unmoved (at most 1 off), so its strips do
    not depend on the renderer.
    Measured: the left wheel's rim is a circle about (-34, 291), outer radius 182 (the 21 edge columns x 0-84 within
    1 row), the band unwrapped about it straight: inner edge 147.5 at 22-36 degrees from the vertical, 144 at 40, 142
    from 44, outer 182 to 42 degrees sagging to 174.5 at 52 (low-poly and in perspective); a tooth every 44 degrees
    (lit faces at 12-19 and 56-63 degrees, to radius 212, the side face towards the picture's centre), a spoke under
    each (a bar: the lit face's right edge is x = 11.5 - 0.458 (y - 161), the side face 7 columns right of it, its
    left edge off the picture: 18 wide assumed).  The right wheel: centre (389, 337) with the same radius (the edge at
    x 277-310), inner edge 142.5, the tooth cut by the edge with its side face at -24 .. -22 degrees (axis -18.5): the
    left wheel's arrangement the other way round.  The corbels (the sandstone arms): left top edge 47.5 + 0.09 x,
    lower edge 84.3 - 0.26 x, straight, 3 rows of underside; right top edge 55.5, lower edge 1 row a column over its
    last 12 columns (95 at the edge), 15 rows of dark underside; brick above and below both at the edges, so they
    stick out of the side walls.  The big grey gear at the top right is cut by a brick face at x 311 (not by the edge);
    the gear at the top left ends inside the picture.  The left wall's foot runs from (8, 186) to (48, 178) (a side
    wall, 0.2 rows a column).  No brick period: the wall's autocorrelation has no peak over 0.15 outside one row
    (irregular bricks, two wall planes), so the wall is quilted on overlap and not laid on a lattice.
    The strips, back to front: wall (`rq_quilt` on the texels over their light, sources with an even light only, so
    no gear shadow is copied; lit as the row's first wall texels from the edge) and floor (windows at most 10 rows
    off), the foot lines going on with their slope; the corbels' faces between their measured edges, quilted from
    both corbels' lit texels with a low value noise over the repeats: the left one to a root on the side wall 75
    columns out (past 16:9), starting at the tone of the picture's darker edge columns, its underside the picture's
    slid along the lower edge; the right one's brace runs on at its 45 degrees behind the wheel (a root 24 columns out
    read as a chopped wedge and was dropped), its underside the picture's tone by depth under the edge; the wheels: the
    left rim is the picture's rim next to the edge turned about the centre by the angle at which it matches itself
    best (`gr_join`: 17-34 degrees searched, 30.5 found, a facet period), its radii scaled by the band's edges there
    and here; the rim is low-poly, its facets' mean luminance runs from 69 to 101 over 3 degrees, so at the join the
    turned facet takes the picture's tone there and eases back to its own over 12 degrees of arc (a first version
    turned the rim a whole tooth period: a facet of another tone met the picture along the join, a vertical seam); the
    teeth are the picture's a tooth period on (the next tooth and spoke land at -28 degrees, 95 columns out: 21:9
    only); the spokes are bars along the measured edge textured with rim texels laid straight, at the visible spoke's
    mean colour and with its contrast (the spoke's face is smoother than the rim's: mean deviation 7.8 against 13),
    darker under the rim as in the picture, their side face the picture's slid along the bar; the right rim is the
    left wheel's rim turned onto it (its own clean rim is 12 degrees long) at the right rim's tone, the cut tooth's
    lit face the left tooth's turned onto it, its spoke the left one's the other way round.  The wheels' outlines are
    anti-aliased (`gr_cover`: 4 x 4 samples where a pixel's corners and centre disagree, the texel unblurred).  Every
    map is a rotation, a slide or a radial scale (no mirror).  s3: the wheel layer is drawn twice, at the picture's
    place and 24 rows higher down to row 200, as the picture shows it.
    Checked (headless, 2026-11-16): the game's strips = the standalone ones (`wsb 16:6 PIC.raw 53 OUT.ppm`) at 16:9
    and 21:9, both sections; a 21:9 frame holds the 16:9 frame (0 texels differ); 4:3 with the flag = without; default
    flags = the build before (not approved); the 12 other rooms' strips identical to the commit before (the standalone
    generators on each room's dumped picture, pads 53 and 120; whole frames against the build before for the first
    version); i386 = wasm2c whole frames (16:9, 21:9, 4:3); OpenGL strips = software strips; the standalone strips
    identical with gcc x86-64, gcc -m32 and clang, and a 32:9 strip starts with the 21:9 one; 0.06 s per room entry at
    16:9, 0.1 s at 21:9; not checked on the device.  Weak points: the left corbel's root, the right brace's length and the spokes' width are assumptions (nothing of
    them is in the picture); the wall is quilted without a lattice (see above) and without the side walls'
    perspective; the sandstone has few sources (about 2700 texels), so its quilt repeats (the noise hides most of it
    at 1x-2x); the right wheel's strip is built from the left wheel's texels; s3's strips repeat the picture's own
    doubled wheels and its cut at row 200; past 21:9 the right wheel goes on as a plain rim (no further tooth or
    spoke: the left wheel's next ones are drawn).
    Second version (2026-11-16), after the user's review: "En la sala de los engranajes aún hay que pulir mucho el
    aspecto, y el bloque color crema del que cuelga la cadena a la derecha no debería prolongarse así, no tiene
    sentido porque en 4:3 se ve que se corta por la base."  What changed:
    - the right corbel is a short block and is closed.  In the picture its lit face's lower edge falls 1 row a column
      (row 96.5 at the edge) and the dark underside below it ends on a level base at row 105.5, with wall under it
      (columns 308-319: the base line, then dark brick).  The first version read the falling edge as a brace and ran
      it on at 45 degrees through the whole strip.  Now the face goes on 9 columns, to where its lower edge reaches
      the base; there the block ends on the side wall it sticks out of (a vertical root, rows 55.5-105.5, the wall
      next to it shaded over 4 columns) and the wall goes on past it.  The left corbel was checked the same way: its
      two edges are straight to the picture's edge and nothing of its end is in the picture, so it keeps its root 75
      columns out (past 16:9; an assumption, as before);
    - the walls are the side walls, in perspective (`gr_side`).  The earlier note ("no brick period") was wrong: the
      back wall's row profile (mean luminance of the wall texels of columns 60-264, less its 9-row mean) has an
      autocorrelation of 0.59 / 0.64 at 7 rows and 0.53 / 0.61 at 14 (two windows), with mortar lines at rows 49 55 62
      68 75 81 88 95 101 109 115 122 129 136 143 150 157 164 172 (6.8 apart).  The floor's tile lines meet at (162,
      155) and so do the side walls' feet (0.2 rows a column; the corners at columns 47 and 273, foot row 178).
      Mapped back along the rays from that point, the left wall's visible texels (columns 0-46, rows 100-186) have
      their mortar lines at the back wall's phase (rows mod 7 = 3-4, both), the right wall's within a row: the
      courses run round the corners.  So a strip texel at dx columns from the vanishing point shows the back wall's
      brick of row 155 + (y - 155) xc / dx, at 320 (1 - xc / dx) columns along the wall (xc = 115 / 111; 320: the
      focal length, assumed, a 53 degree view): the courses are rays (at the top of the 16:9 strip they fall 0.7-1
      row a column, as the picture's own brick does at its top corners) and the bricks grow towards the viewer (rows
      x 1.4 at the join, x 1.9 at the 16:9 edge).  The mortar rows are found at run time (the profile's maxima); each
      course has its own list of clean stretches of the back wall (every row of the course a wall texel in even
      light, or any wall texel when there are fewer than 30 columns of those; a stretch's first 7 columns left out),
      laid end to end; a course without any takes the nearest one an even number of courses away.  Texels over
      their light, lit as each row's first wall texels from the edge, as before; bilinear;
    - the corbels' faces are laid from clean pieces of both faces (`gr_face`: 16 x 15 windows of lit sandstone found
      at run time, 5 in this picture, 14 x 13 apart with 2 texels of cross-fade, each column of pieces starting at
      its own row, every other use turned half round), each as its texels less its mean on the face's tone next to
      the edge.  The first version's quilt of 8 x 8 blocks under a value noise gave blotches without the stone's
      upright bands (larger blocks repeat one window: there are too few);
    - the corbels' edges and the walls' feet are anti-aliased (the left underside was a 12-column sawtooth);
    - the wheels' turned texels are taken between the four texels around the point when all four are lit faces
      (`gr_polar`; nearest before: a turned face came out as a speckle), with a quarter of their difference from the
      face 3 texels around given back.  The 5 x 5 high-pass deviation of the lit blue faces, s6: left strip 7.2
      (picture 8.1), right strip 8.6 (picture 8.4).
    Measured (5 x 5 high-pass deviation of the luminance, strip / picture next to it): corbel faces 9.8 / 9.5 left,
    8.5 / 9.5 right; wall 5.1 / 6.5 left, 4.9 / 6.7 right (the side walls' texels are magnified 1.4-1.9 x in rows);
    floor 5.4 / 7.2 left, 7.3 / 7.2 right (unchanged).
    Checked (headless, 2026-11-16): 4:3 with the flag and the default 16:9 run byte-identical to the build before
    (both sections); the 16:9 frame's centre = the 4:3 frame; the 21:9 frame holds the 16:9 frame (0 texels); the
    sixteen other rooms' 16:9 frames with `--ws-backdrop-rooms all` byte-identical to the build before (2:5 2:1 5:1
    5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4 16:5 18:2 6:1 6:2); the game's strips = the standalone generator's on
    the dumped picture (5-bit colours); OpenGL (xvfb) strips = software strips; i386 = wasm2c whole frames (4:3, 16:9,
    21:9); gcc x86-64 / gcc -m32 / -O0 / the undefined-behaviour and address sanitizers give the same strips, no
    report; 0.05 s per room entry at 16:9, 0.08 s at 21:9.  Not checked on the device.  Weak points: the focal
    length (the bricks' length on the side walls) is assumed; a course with one short clean stretch repeats it along
    the wall (40 columns); the side walls' light is the edge's row for row (no ray of its own, the gears' shadows do
    not go on); the left corbel's root is still an assumption and at 21:9 the two corbels end 75 and 9 columns out;
    the picture's dark first columns of the left corbel stay a soft upright band at the join; the right wheel's
    strip is still built from the left wheel's texels and the spokes' width is assumed; the floor is the first
    version's quilt (no tile line is carried into the strips: none reaches the edges clearly); s3 as before.
    Third version (2026-11-16; the review sheets' "v4"), after the user's review of the second: "Yo diría que aún
    puedes pulir más la sala de engranajes."  What changed:
    - s3's wheel quads are where the picture's wheels are (the PAL disc's slip, put right in every mode: "The gears
      room's wheels" under "NTSC picture" below), so s3 and s6 have the same picture and the generator's second wheel
      layer (the quads' wheels 24 rows up, cut at row 200) is gone; `ROOMS` lists s3's pieces at s6's rows;
    - the left corbel is closed 9 columns out, as the right one.  Measured: the corbels' tips are at columns 62 and
      256, 97.6 and 96.4 columns from the room's axis (159.6, the floor joints' vanishing column): mirror places.
      The right one's end is in reach (its lower edge meets its base 9 columns past the edge: 73 columns long), so
      the left one, in the same plane across the room, ends 9.3 columns past the left edge (the same length), on
      the side wall at the same depth.  The second version's root 75 columns out had no measure behind it and drew
      a wedge across the whole strip.  Its face: in the picture the first 5 columns are darker than the rest (mean
      luminance 128 against 165, a sharp upright step at column 5 on every row: the part next to the wall is in
      shade), so the 9 columns to the root are that shaded part going on: the face's own texels of columns 5-13 at
      the shaded columns' tone, rows scaled to the face's height there (`gr_lface`).  The second version eased from
      the dark columns to the lit tone over 12 columns, which left the "soft upright band".  The wall next to each
      root is shaded over 4 columns; no cast shadow is drawn (below);
    - the floor is drawn in perspective (`gr_floor`; the quilt is gone).  Its joints are straight lines of the
      picture: three fitted over 24-47 texels each (x = 457.3 - 1.877 y, 237.6 - 0.490 y, 14.6 + 0.912 y) meet at
      (159.6, 158.8) within 0.5 texel, a fourth and a fifth (fainter) lie within a texel of the same fan, 1.395
      columns apart per row under that point.  The slabs' grain is streaks across the room, so a floor texel's scale
      depends on its row only.  A strip texel takes the picture's floor texel of its own row a whole number of slabs
      towards the middle (a shear about the vanishing row, onto the one slab the picture shows whole, between the
      joints of slopes -0.490 and 0.905): the slabs, their joints (the next lines of the fan, each coming with its
      slab) and the grain go on at the picture's own scale, nothing magnified.  The floor is not a tiled texture
      (sheared a slab on, its texels correlate 0.45 with themselves), so a strip slab is another slab's stone and
      not a continuation texel for texel.  Each row's tone is the picture's floor next to that edge over the source
      slab's (9 rows' means; the floor is darker towards the wall and a little towards the left);
    - the side walls are laid from whole bricks (`gr_courses`).  The second version laid each course from that
      course's clean stretches end to end (a course with one stretch repeated it; stretches met in mid brick).  Now
      every course's clean columns are cut at its upright joints (the maxima of the course's column profile) and
      the stretches from joint to joint (7-30 columns) form one pool for the whole wall (37 in this picture); a
      strip course is bricks of the pool end to end, picked by a position hash (never one of the course's last two,
      nor the one beside it in the course above), each brick's rows scaled to the course's.  The texels are taken
      half as soft as bilinear (the picture's own side walls keep their mortar lines a texel wide) and the wall's
      grain is given back at one texel a pixel (`gr_grain`: wall texels less their row's 5-texel mean, so no mortar
      line in it).  The wall's light follows the wall's level lines (the rays) from the edge (`gr_wlight`) instead of
      the screen's rows.  Gear shadows: none is added.  The edges' wall is lighter above the corbels (85) than
      below (56-72) on both sides, which the light carries on; no shadow's outline is cut by an edge (the gears'
      shadows fall on the back wall, left and down of each gear), so nothing in the picture says where one would
      lie on the side walls;
    - the wheels: turned texels are taken cubic (Catmull-Rom over the 4 x 4 around the point when all are lit
      faces; the second version's bilinear plus a contrast term left swirls); the rims' outlines are one clean line
      (a texel of the picture's dark outline within 3 texels of the band's edge is taken further into the face: the
      left rim's underside had a comb of dark texels); the right rim is the left rim's texels 1.19 times as large
      both ways (the right rim is 40 texels wide, the left 33.5: the nearer wheel; the second version stretched
      them across the rim only, which drew the mottle out into streaks); the cut tooth's lit face takes only the
      inside of the left tooth's face from its sixth column on (the tooth's outline texels and its darker edge
      columns had left a dotted grey line 3 columns out);
    - the first three strip columns lean on the picture's edge texel of their row where both are the same
      material (110 / 180 / 230 of 256 the strip's), as in the first rooms.
    Measured (5 x 5 high-pass deviation of the luminance, strip / picture next to it, s6): wall 5.2 / 6.2 left, 5.3 /
    6.6 right (4.9 / 4.9 before); floor 8.1 / 7.5 left, 8.0 / 6.8 right (5.2 before on the left); wheels' lit faces
    7.1 / 7.7 left, 7.3 / 8.4 right.
    Checked (headless, 2026-11-16): s6 at 4:3 and with the default flags byte-identical to the build before; s3 at
    4:3 shows one wheel set (the fix; `--picture ntsc` frames of both sections identical to the build before); the
    16:9 frame's centre = the 4:3 frame and the 21:9 frame holds the 16:9 frame (0 texels, both sections); the
    seventeen other rooms' 16:9 frames with `--ws-backdrop-rooms all` byte-identical to the build before (2:5 2:1
    5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 17:5 16:4 16:5 18:2 6:1 6:2); the game's strips = the standalone
    generator's on the dumped picture (5-bit colours); OpenGL (xvfb) strips = software strips (0 texels); i386 =
    wasm2c whole frames (4:3, 16:9, 21:9, both sections); 0.03 s per room entry at 16:9, 0.05 s at 21:9.  Not
    checked on the device.  Weak points: the focal length (the bricks' length on the side walls) is still assumed;
    the side walls are still a little softer than the picture's (5.2 against 6.2-6.6); a strip slab of the floor is
    the picture's middle slab again (in a 16:9 strip its copies are 45-90 columns apart, not both in view; at 21:9
    two neighbouring strip slabs are the same stone); the left corbel's end is inferred from the symmetry, not
    seen; the right wheel's strip is still built from the left wheel's texels and the spokes' width is assumed;
    the left rim's strip is the picture's rim 30 degrees on, a darker and more mottled stretch than the one at
    the join (its tone is eased over 12 degrees, its mottle is not).
    2026-12-15 (32:9 review): the right wheel gets its next tooth and spoke a period (44 degrees) on; the left
    wheel's new teeth are a geometric tooth (`gr_ltooth`) whose lit face is the picture's tooth turned k periods and
    whose side face is that outline moved by a fixed depth offset (`GR_TDX`, `GR_TDY`); the rim's shadow on the top of
    the left wheel's spokes is a band by radius (138.5 to 152.5, over the rim's inner edge, `gr_lspokes`) in the
    picture's tone.  Not fixed: the game's right wheel quad lies 3 columns left of the picture's wheel and ends 4
    columns before the edge, so the picture's last 4 columns show a doubled dark sliver on the cut tooth.
  - AREA17 s2 (the Iron Castle main room, 2026-12-15, `WS_GEN_VERSION` 4; the user: "it pixelates the closer it is
    to the screen's edge").  The end walls' extensions are read from the picture's 52 end-wall columns, about 2x
    larger along the wall and 1.4x down it at the edge of a 32:9 frame (which shows 107 extension columns per side
    and does not scroll).  `im_bil` is now `up_sharp` along the wall and linear down it (sharpened down too, the
    balusters' edges came out as a comb); the strips keep the read's 15-bit colour (`im_direct`: the CLUT's nearest
    colour gave blocks); the wall's level edges (cornice, rail, foot: lines through the vanishing point) are drawn
    as lines, each row by its share of the two sides.  The user: "quite a lot better, can still be polished", accepted
    for now.  The detail is bounded by those 52 columns: more would mean drawing the walls anew at the strip's
    resolution.  Checked headless on PAL: i386 = arm64 code on the PC at 4:3 / 16:9 / 21:9 / 32:9, 4:3 unchanged.
    Not run: USA, GL, a device.
  - *The Witch's Hut beyond its picture* (AREA18 s2, 2026-12-15, `WS_GEN_VERSION` 3; the user rejected the plain
    strips at 32:9, "do not draw two empty strips, fill them with things that look as if they had always been there
    but hidden", and approved the drawing after twenty sketches).  The logic: the rafters are a truss in front of
    the camera and the hut goes on behind them at the picture's own scale.  Left: floor, wall, three shelves and
    the floor in front full of the picture's own things (books, plates, cups, jars, bottles, baskets hanging from
    the roof, the chest with the broom); the cupboard ends at the picture's edge.  Right: a clay chimney that rises
    from the rafter to the roof with a bulging side (the user drew its outline), a ledge with a recess that stands
    out as the picture's own, a bunch of white grapes on a peg, then two shelves (at other heights than the left
    ones, mostly books) and things on the floor.  The first 53 columns (16:9) change too.
    `ws_backdrop_kitchen_tab.inc` holds no pixels: each word names a run of picture texels (row, first column) and
    a tone (one of 244 gains per channel, /64), or leaves the run to the generator (`gen_kt`'s rafters and logs);
    `kt_runs` lays it over the generated strips when the picture's hash is `KT_HASH` (another picture keeps the
    generated strips), 267 columns per side (a wider frame keeps the generated texels beyond).  The chimney's top
    covers 399 texels of the picture's own top-right corner (columns 300-319, rows 15-50): `kt_fix`, kept in the
    strip cache next to the strips, drawn as 1 x 1 rectangles while the strips are shown (`ws_backdrop_patch` in
    shims/gpu.c: the game draws the picture's right sprite before the left one, so they go on with the strips;
    4:3 is untouched).  The drawing was composed offline from a dump of the picture (cut-outs moved, mirrored so
    the fire still lights them, scaled, toned by luminance) and encoded by matching every texel to a picture texel
    times a tone (at most one 5-bit level off in a run, 29,414 words).  Checked headless on PAL: the frame equals
    the encoded drawing texel for texel at 32:9 / 21:9 / 16:9, 4:3 equals the frame before the change, the same
    from the strip cache on disk, i386 = arm64 code on the PC at the four ratios.  Not run: USA, GL, a device.
  - 2026-12-15, the user's calls on the 32:9 strips of these rooms (`WS_GEN_VERSION` 2; all approved the same day):
    AREA16 s4 (Clock Tower entrance): seven more trees per side of different shapes (pointed and domed crowns) and
    heights instead of sky (`TwTree` table, `tw_halfw`, `tw_owner` front to back).  AREA16 s5 (the bell room): the
    sky quilting gave a repeated landscape; the strips are now a drawn view made from what the picture shows
    between its columns: the sky colour of each row, cloud puffs in two layers and a bank, a hill crest, a tree
    line, a meadow in ground coordinates (horizon row 147) and bushes as lobed clumps, in colours taken from the
    picture's own texels per class (`bt_class`, `bt_lists`, `bt_back`, `bt_bushes`).  AREA17 s3 / s4 / s5 and
    AREA16 s3 / s6: the walls showed blocky texels where the strip magnifies the picture; magnified reads now go
    through `up_sharp` / `up_adapt` (sharpened bicubic, smooth where flat) and a directional-median cleaned source
    (`dir_median`), blended in by the magnification (none under 1.25x, all from 2.25x) plus a position-hash grain.
    Later the same day, two of them again.  AREA16 s4: the strips' trees floated and their feet were cut and
    not joined to their trunks; now leaves hang to the ground under every crown (`tw_skirt`: the picture's texels
    under its own tree) and a tree's base is one piece from the picture's tree, for every tree, back to front
    (`tw_trunk`: the trunk's dark texels round the real trunk axis, rows 618-644 whole within 9 columns, every bark
    texel of both mounds, the foot's run on rows 645-648), each base a little different (turned left to right,
    shorter ends, more or fewer leaves); the shadow under the back tree by the left join ends as a point.  At the
    spawn camera the picture's row is the frame's row + 432.  AREA17 s5: past the join the side walls were the
    edge's 20 columns again and again, larger every block (soft texels, smeared bolt and rivets, a zoom tunnel:
    "it blurs and makes you dizzy"); they are now drawn at the strip's texel size (`en_wprof` / `en_wall_new`: the
    wall's colour by height read along the rays through the vanishing point, `en_streak`: vertical streaks as value
    noise along the wall, only the sizes a strip texel can show, `en_joint_gain`: plate joints every 46 texels, a
    grain), going over from the old read in strip columns 2-16.  `WS_GEN_VERSION` 9.
    Checked (PAL, software): strips of 53 / 120 columns equal the inner columns of the 267-column ones; i386 =
    arm64 code for the eight rooms at 4:3 / 16:9 / 21:9 / 32:9.
  - AREA16 s4 (the green tower, 2026-11-17, `gen_tw` / `tw_take` in `runtime/ws_backdrop_rooms2.inc`; off by default,
    preview with `--ws-backdrop-rooms 16:4`).  How the game draws it (`PORT_PRIMLOG`): one 672-row 8 bpp picture
    (CLUT (128, 511)) in three sets, each a 256-column sprite and the right 64 columns: rows 0-255 = page (128, 0) +
    page (512, 0) u 0-63, rows 256-511 = page (256, 0) + page (512, 0) u 64-127, rows 512-671 = page (384, 0) rows
    0-159 + page (384, 0) u 0-63 / 64-127 rows 160-239 (80 rows each).  All three sets are drawn every frame, shifted
    by the camera: the set k's left sprite at frame row T + 256 k, T the picture's top row on the frame.  In the room
    the camera rests at the bottom (T = -432: picture rows 448-671 on frame rows 16-239); when Tombi walks into the
    door it pans up the whole tower at 2 rows a frame to the clock (T = 8, overshooting to 6), back down a little,
    and the bell room (s5) follows.  The hook: `port_ws_backdrop` takes, before the usual (0, 16) test, any 256-wide
    sprite at x 0 of pages 128 / 256 / 384 with that CLUT when the room is 16:4 (an entry with h = TW_H, 672, in
    ROOMS; the usual loop never matches it), `tw_take` grabs the picture once per frame (the 7 pieces, `TW_P`; a hash
    against the last one, and the sky in both top corners as a signature), builds the 672-row strips when the picture
    changed and hands back the rows for frame rows 16-239; `shims/gpu.c` adds `port_ws_backdrop_dy` (0 for every other
    room) to the destination row, so the strips are written where the picture's rows are on the frame.  Checked
    against the standalone strips at 18 camera heights of the pan (T -432 .. 8) at 16:9 and 21:9: equal within the
    frame dump's colour rounding (7) at every one.  `PORT_WS_BACKDROP_DUMP` writes the 672-row picture; the standalone
    build takes it (`wsb 16:4 PIC.raw PAD OUT.ppm`).
    The picture, measured: sky (a vertical gradient, 96,128,224 at the top to 128,144,224 at row 336, one 5-bit step
    darker on the left; near-flat 8 bpp with a 2-colour dither) down to the clouds; cumulus at both edges (left: top
    361 at x 0, its peak at x 3-8, row 360; right: falling outwards, 398-402 at x 304-319, the dome's top at x 264,
    row 351); deciduous trees cut by both edges (left: the back tree's crown at the edge, top 440 at x 0 rising
    outwards about 1.2 rows a column (440, 441, 443, 445 at x 0-3); right: the tall tree's tip at x 310-319, top 415
    at x 314, 420 at x 319); the trees' foot at row ~640 (the foliage's drooping tips, a light strip of grass, then a
    grey band at rows ~642-649 behind the trunks' bases at x 12-50 / 256-301), grass to row 671 with olive specks and,
    at the right edge, the tree's shadow from row ~663.  The tower (x ~72-248), the bushes, the path and the trunks'
    bases are never a source (`TW_EX`).
    The trees, measured (the foliage's top per column, its flanks per row, the trunks' dark texels): left, the back
    tree is the one cut by the edge (its top 442-443 at x 0-2, 446-447 at x 4-10, then falling inwards: 450 at x 10,
    462 at 13, 474 at 23, sparse leaf tips with sky between), in front of it the front tree (trunk axis x 33; its top a
    dome at rows 484-488 over x 24-50; its right flank 503 at x 62, 520 at 70, 533 at 76, 547 at 84, 564 at 96, i.e.
    W (2t - t^2) with W 62, dm 100); right, the tall tree cut by the edge (a narrow spire: tip x 314 row 414, 419 at
    x 318; its left flank 421 at x 310, 455-460 at x 302-308, 484 at x 300: W 26, dm 170) and the front tree (trunk axis
    x 284, dome 484-488 over x 266-300; its left flank 506 at x 250, 526 at 246, 550 at 240, 568 at 232).  Both front
    crowns hang to the grey band (row 641); their trunks show as a dark core 7-10 columns wide between the leaves
    (rows ~576-634: left x 29-38, right x 276-291), then 5 rows of light leaf tips, then a dark brown foot on the grey
    band (rows 641-648: left x 16-52, right x 258-302).  The crowns' light (9 x 9 means of the foliage's luminance over
    eighths of the crown's height and fifths of its width): the top eighth 110-140, the next 80-130, the lower half in
    shade 50-70, the bottom eighth 60-74, the side towards the tower 10-30 lighter in the upper half (`TW_LIGHT`).
    The strips: the picture's texels are labelled (sky / cloud / foliage / ground, by colour, majority over 5 x 5);
    the strip has a target per texel: sky above the clouds' top, cloud under it, foliage inside a tree's crown, the
    ground from row 641 (644 where no crown stands, the horizon).  The clouds' top is a chain of round lumps (circle
    tops; the first through the picture's outline at the edge: left centre X -5 top 360 radius 26, right X -34 top 389
    radius 60; the next ones outwards by position hashes, radius 16-34, tops 344-379, slopes limited to 1.5 rows a
    column).  The trees (`TW_T`, back to front, X the strip column of the trunk's axis): left, the back tree completed
    (X 8, tip row 428, W 34, dm 140: its point and its outer half in the strip, its flank meeting the picture's at x 0
    on row 443), one more tree (X 60, tip 482, W 34, dm 112: shorter, its tip 54 rows lower, so a V of sky 30+ rows
    deep separates the two tips), and the picture's front tree's outer half (X -37, tip 484, W 38) in front of both;
    right, the tall tree completed (X 0, tip 412, W 26, dm 170: the spire's other half), one more tree (X 42, tip 466,
    W 33, dm 122: broader, a longer point; the V between it and the spire 56 rows deep), and the picture's front tree
    (X -35, tip 484, W 58).  A crown's half-width d rows under its tip is W (2t - t^2), t = d / dm (a point at the tip,
    2W / dm columns a row), from the widest row narrowing by a third to the foot at row 641 (the foliage hangs to the
    ground as in the picture), plus 14 lumps of 6-11 rows a flank (-3..+6 columns, by hashes, none in the 14 rows at
    the tip: the picture's outlines are steps of leaf clumps); a texel belongs to the front-most crown that holds it.
    Every foliage texel has a target light from `TW_LIGHT` at its place in its crown (rows in eighths, columns from the
    outer flank to the inner one, bilinear).  Sky above the clouds' highest top - 24: per row a texel of the 12 edge
    columns (hash), among their sky texels within one tone step of the row's middle, rows the clouds fill at the edge
    taking the nearest row of open sky.  Clouds and crowns: the 2-D quilter (`tw_quilt`, 14 x 14 blocks, 8 columns / 6
    rows of overlap, from both edges' clean parts; rows to 532 from windows at most 48 rows off, below from 160 rows
    off, where the low clouds of the open sky have no source near their own rows): cost = the overlap's colour error
    (a checkerboard of it) + 200000 x the share of the window's texels whose label is not the target's + 6 x the mean
    squared difference between the window's foliage light (`tw_gs`, 9 x 9 mean luminance of the picture's foliage) and
    the target light (subsampled 2 x 2; at the earlier 60000 the crowns spread over the V between the tips), windows
    next to their own source or the last four used penalised, picked among those within 1/8 of the best by a hash,
    pasted along minimum-error cuts.  The tall tree's spire is narrower than a window in its first 48 rows: there the
    crown's texels inside the outline are the picture's own leaves of the same row 7-9 columns towards the axis (moved,
    not mirrored; `tw_flank`).  The foot (rows 626-650) and the grass (646-671): slices 2-8 columns wide of the edges'
    clean columns, as before (never mirrored, the next slice the one whose neighbouring column matches), where no crown
    stands only from row 644 (the clouds come down to the grey band: the horizon).  The trunks (`tw_trunk`): the
    picture's trunk texels at the same rows, so the same perspective and scale, moved and never mirrored, only where no
    crown in front of the tree's own is: the dark core (rows 580-634: the source's dark or brown texels within 2-5
    columns of its axis, the first 10 rows thinning in by a hash; the leaves in front of it stay the crown's) and the
    foot (rows 641-648: per row the source's dark run through the axis, gaps of up to 2 grass texels bridged, at most
    9-22 columns either side).  The left back tree takes the right picture tree's trunk (x 284), the further left tree
    and the further right tree the left one's (x 33), so no trunk sits next to its own source.  Then the foliage's
    luminance mean and spread per row matched to the picture's 32 edge columns, now fading out over the first 32
    columns (over the whole strip it flattened the crowns' own light), the join (per row and class, the first 6
    columns' mean onto the picture's last 6, fading over 24), the clouds up to the leaves (a run of at most 10 sky
    texels next to leaves where the target is cloud takes the cloud texels beyond it, shifted by its length: the
    quilt's windows brought the sky round the picture's crowns, a blue rim along every flank), on sky / cloud the first
    column's difference to the edge column fading over 8, and the sky texels the quilt brought from other rows are the
    row's sky again.  Every pixel quantised to the picture's colours.  A structure depends on where it is (trees, lumps
    and the quilt's blocks by position, the analytic sky's last row from the outline over 512 columns), so 21:9 / 32:9
    strips start with the 16:9 columns (0 texels differ at pads 101, 120 and 267); at 21:9 the further trees show whole, at
    32:9 open sky with low clouds down to the grey band beyond them.  Generation (standalone, the whole picture analysed
    and both 672-row strips): 0.30-0.41 s at 16:9 (x86-64 and gcc -m32), 0.36-0.46 s at 21:9, 0.65-0.85 s at 32:9.
    Measured (ws_seam over two 224-row windows: rows 330-553 and the bottom view; join | picture's step, texture mean /
    contrast picture vs strip): left cloud 4 | 14 (202 / 208, 15 / 13), crown tops 32 | 70 (117 / 104, 53 / 49), crown
    32 | 78 (99 / 91, 42 / 37), low foliage 18 | 55 (59 / 60), foot 12 | 41, grass 11 | 16: all pass; right cloud 2 |
    25 (173 / 174, 40 / 29), crown tops 43 | 101 (107 / 112, 60 / 61), crown 37 | 94 (93 / 98, 55 / 54), low foliage
    22 | 50 (67 / 64), grass 9 | 13: pass; right foot 23 | 43 fails the 80 % rule at 75 % (79 % before; the same
    slices).  2x crops of the joins at three camera heights show no line.  Weak points: the further trees' outer
    flanks are steep in their lower third (the crowns hang to the ground); the spire's first 6 rows end at the join
    (narrower than 3 columns there); at 32:9 the low clouds over the open ground come from few source windows and
    repeat loosely.
    Rejected version (2026-11-17, the first one): the crowns' top as a chain of round lumps outwards from the edge
    (radius 30-50, tops 418-457), quilted foliage under it down to the foot: "La torre no está bien. Has multiplicado
    las copas de los árboles y has multiplicado los propios árboles enteros, pero ni les has puesto tronco ni has
    hecho que los árboles terminen en punta. Entonces queda antinatural. Hazlo bien. Fíjate en el árbol de al lado y
    hazlo bien." (a wall of crown lumps, no trunks, no tops narrowing to a point).  Now the tree cut by each edge is
    completed to its own point, at most one more tree stands beyond it, each crown tapers to a point and the trees
    stand on trunks made of the picture's trunk texels.
    Checked (headless): the game at 16:9 = the standalone at 71 camera heights of the pan (picture top rows 8-448: 0
    texels differ) and at 21:9 (pad 120) at 25, 4:3 frames identical with `--ws-backdrop-rooms 16:4` and to the build before, the default flags
    unchanged at 16:9 (the room is not approved), the other rooms' frames (2:5, 2:1, 5:1, 5:3, 19:1, 11:2, 9:5, 9:3,
    9:4, 17:3, 17:4 with `--ws-backdrop on`) identical to the build before, the OpenGL renderer's frames = the
    software one's (xvfb), standalone gcc x86-64 = gcc -m32 = clang, UBSan / ASan clean, i386 = wasm2c frames (16:9 and
    21:9, 176 frames each, the pan included); not checked on the device.
  - AREA18 s2 (the witch's kitchen, 2026-11-16, `gen_kt` in `runtime/ws_backdrop_kitchen.inc`; off by default, preview
    with `--ws-backdrop-rooms 18:2`).  Dropped in the first scan (below) because every edge holds objects; done now by
    continuing each of them on its own measured lines.  The left part is drawn 256 x 256 (clipped by the frame), the
    right 64 columns from page (256, 0); a 48 x 64 quad over the cauldron is animated and far from the edges.  An
    attic seen from inside: the two rafters of the truss next to the camera cross the upper corners, a log runs out
    through each top corner behind them, the cupboard's side stands under the left rafter, a bunch of grapes hangs
    under the right one.  Measured (i = columns in from the edge, both sides alike): the rafters are parallel bands
    (the lit band's edges fit rows 81.74 / 91.98 at the right edge with slopes 1.160 / 1.169 rows per column, 95.8
    with 1.163 at the left one; its width stays 9.8-10.3 rows over 50 columns, so no vanishing point: a translation
    along (6 columns, 7 rows)); the profile across a rafter averaged along that direction is the same next to the edge
    and 20-32 columns in, from edge row 55 (left) / 51 (right) to the lit band's lower edge; the log's lower edge
    (luminance 50) fits row 22.1 + 0.411 i / 12.1 + 0.432 i, a translation along (12, 5), with its shadow 14 rows under
    it; between log and rafter the roof's underside is the grit seen between the beams at the top of the picture
    (columns 122-158, rows 0-16: relative contrast 0.19 against 0.19 / 0.15 in the corners).  The floor has no
    boards: an even grit with no direction in its structure tensor (coherence 0-0.5 at row 206), lighter in a pool
    round the fire, 2-5 % darker every 8 columns towards the edges; so there is no plank line to continue, only the
    grain's size per row.  The cupboard's side is a frontal panel of vertical grain (columns 0-47, three rungs at
    columns 17-31, a lighter corner board at 40-47 and a dark edge at 48-49, its foot on row 181).  The grapes are one
    10 x 10 disc lit top-left: the two cut by the edge are the whole one (columns 302-311, rows 97-105) moved by (9, 3)
    and (9, 13), each missing only its rim column; the leaves above them end on the rafter's lower edge and the picture
    shows no stem (the bunch hangs from the rafter).  The dark band at the right wall's foot (rows 158-181) and on the
    floor beside it (rows 183-189) is the pot's shadow.
    The strips (every texel the picture's own, nothing mirrored): a rafter texel is the picture's texel 6 k columns
    in and 7 k rows up along its own line (k as large as the line's length in the picture allows: 42-54 columns, so the
    16:9 strip repeats nothing; the rafter's first three rows and the right lit band from nearer the edge), a log
    texel the one (12, 5) further in; each line keeps the tone it has at the edge (the mean of its texels there over
    the mean round the source), so the grain and every edge continue as the same lines, the upper and lower edges at
    their sub-row place (1/6 row).  Grit (roof, plaster, floor) is the picture's, taken in hashed cells from a clean
    box (the floor from its own row, so the grain keeps its perspective size) over the box's local mean, at the tone
    wanted there: the roof by its distance to the log and to the rafter as at the edge, the wall and the floor row by
    row as at the edge (evened out over 7-9 rows further out so a streak of the edge does not run on), the pot's shadow
    fading out over 22 columns, the floor falling off 0.35 % per column, at most 14 %.  The cupboard goes on for 6
    columns of its own grain and closes with its corner board's texels (in their order, at the panel's tone there) and
    its dark edge at column 16; nothing is put on it; beyond it the wall in the shade (the roof's grit at the panel's
    tone) down to the same foot.  The bunch: the two cut grapes get their rim column, one more grape (the whole one
    moved by (18, 9), touching both) closes the silhouette, the leaves go on under the rafter with its translation and
    end on it; no stem is drawn, as none shows in the picture.  Wider pads: the same functions of the place (the
    rafters run on to the frame's bottom at 109-112 columns, the roof outside them).
    Checked (2026-11-16): 0.014 s at 16:9 (standalone); the standalone strips identical with gcc x86-64, gcc -m32 and
    clang at 16:9 / 21:9 / 32:9; the 21:9 and 32:9 strips start with the 16:9 / 21:9 columns; in the game i386 = wasm2c
    whole frames at 16:9, 21:9 and 4:3 (frame 1900); OpenGL (xvfb) strips = software; 4:3 identical to the build
    before; with the default flags the room is unchanged (16:9 frame identical to the build before); the twelve other
    rooms' 16:9 frames with `--ws-backdrop on` identical to the build before (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4
    17:3 17:4 16:4).  `tools/ws_seam.py` on the picture sheared along the rafter (its lines as rows): the rafter's
    face passes on both sides (join 8 / 6 against the picture's own step 20 / 16), the lit band's tone and contrast
    match (241.2 / 241.2, deviation 3.0 / 2.4 right; 207 / 211, 27.8 / 24.0 left; its stripe check fails on the
    picture against itself too, the shear's rounding); the floor passes unsheared (join 14 / 9 against 32 / 25).
    Weak points: the roof outside the rafters is one even grit (the picture shows only 20-odd rows of it per corner,
    so no beam or purlin is invented there), plain at 21:9 and wider; what stands left of the cupboard is a guess
    (a wall in the shade), as is where the cupboard ends (16 columns out); the bunch's new grape is the picture's
    whole grape again, 18 columns from itself; not seen on the device.
  - AREA16 s5 (the bell tower, 2026-11-16, `gen_bt` in `runtime/ws_backdrop_belltower.inc`; off by default, preview
    with `--ws-backdrop-rooms 16:5`).  How the game draws it (`PORT_PRIMLOG`, 600 frames walking and jumping round the
    floor): unlike s4's, the picture does not move with the camera: one 256-row sprite of page (128, 0) at frame
    (0, 16) and the right 64 columns from page (256, 0) u 0-63 at (256, 16), every frame at the same place (rows 0-223
    show), so the usual hook takes it (ROOMS h = 256, as the Iron Castle hall).  Four unscaled-size quads of page
    (256, 0) are drawn again over the player: the clapper (48 x 80 from (72, 96) at picture (136, 0)), the bell (88 x
    96 from (64, 0) at (64, 0) and 96 x 96 from (152, 0) at (152, 0)) and the floor's near left part with the hole the
    left chain goes into (88 x 24 from (136, 104) at (0, 199)); only the last one touches an edge (rows 207-222 at
    column 0, the floor in shade).  Their UVs span one texel less than their size, so the frame shows them stretched
    by less than a texel (24 / 23 rows): the strips read the unstretched picture, as the other rooms' do.
    The picture, measured: a round tower seen from inside, the camera looking up a little.  Each edge cuts a square
    pillar that stands square to the view: its shaded inner face (24 columns, foreshortened) and, at the edge, the
    sunlit face that looks at the camera (cream at the left, luminance 221-243; burnt out to plain white 248 at the
    right): 12 columns of it at row 0, 5 at row 110, none from row 186.  The edge between the two faces is x = 11.9 -
    0.068 y (left) and 306.8 + 0.066 y (right) on rows 0-113 (fits within 0.25 column), the inner faces' far outlines
    37.0 - 0.054 y and 282.1 + 0.055 y: the verticals meet at about (160, -2200), the scene is symmetric about column
    159.4, and the inner face's far edge is at 0.834 of its near edge's distance to that column, so the pillar is 0.20
    of its distance deep.  The horizon is row 147: the capital's lines stand at rows 115.5 / 128 / 132 on the side
    pillars' lit faces and at 128 / 135.5 / 138 on the back pillars (the same lines 1.67 times further away), and the
    land's far edge is there.  Verticals and horizon give a focal length of 250-300 columns, so the lit face, as wide
    as the pillar is deep, is 56 +- 6 columns: its far edge is 44.0 + 0.0924 y columns out from the edge texel on both
    sides, inside a 16:9 strip down to row 97.  (A second estimate, the back pillars' two faces of 20 and 30 columns
    at 1.67 times the distance, gives 53-60.)  The capital's lines are level on the lit face and on the same rows at
    both sides (the face is parallel to the picture), so every row goes on with its own tone.  Under row 136 the lit
    face's edge bends outwards (the foot's curved corner): 0.10 columns a row at row 160, 0.28 at row 184, where it
    leaves the picture.  The floor is a disc: its far rim fits the ellipse centre (159, 216.1), half axes 168 x 32.4
    (the rim's rows at columns 0-319 within half a row), which ends 9 columns into the left strip and 8 into the
    right one.  The six-pillar ring that fits the four pillars' places would put its front pair inside the picture;
    they are not there, so nothing stands beyond the side pillars but the open view.  Neither chain is cut by an
    edge, and the bell is in the middle: the strips hold neither.
    The strips (per texel, the same at every width): inside the ellipse the floor (the texel of the three edge
    columns that lies on the same concentric ellipse, on the far rim's side, so the rim's dark ring and its light
    line go round the disc's end); else under the lit face's lower edge (from row 184 its last slope and bend:
    `bt_low256`) the shaded face; else, inside the
    far edge (`bt_far256`), the lit face; beyond it the open view.  Both edges of the lit face are drawn with a
    column's coverage (mixed, then the nearest of the picture's colours).  The lit face is lit stone: its light times the picture's own
    marble.  The light (`bt_face`, `bt_light`): per row the clean texels next to the edge (the run brighter than the
    mean of the edge texel and the darkest of 14 columns, less the two next to the boundary), their mean and spread; a
    strip row's light is the mean over +-2 rows of the rows that are the same tone within the row's own spread (3-14
    luminance steps), so a row's noise does not become a stripe and the capital's lines (rows 115-116, 128, 132) stay
    lines.  Away from the edge (over 8 columns) the foot's light band (rows 150-171, 243 at the edge) is held to 236,
    and under it (from row 173 at the left, where columns 0-2 show darker texels, 144-196) the light is the shaft's
    (rows 96-110, 226): those edge texels fade out as a shade in the corner.  The right face is burnt out at the edge
    (plain white, 7 columns): its light is a hot spot 14 steps over the clip at the edge that falls, over 18 columns
    (smoothstep), to the light the same face has on the left pillar (never over the right edge's own row tone, so the
    lines keep theirs); the stone shows again from about 6 columns out.  The stone (`bt_stone`, `bt_tex_block`): the
    marble of the side pillars' inner faces (not the mouldings' rows 111-141, not the left corner's dark groove), as
    texture over its own light (a texel's luminance over the mean of the 9 x 9 stone texels round it), laid twice as
    wide (those faces are foreshortened to 24 columns for the 56 the lit face has), quilted over the face in 10 x 10
    blocks (3 texels of overlap, cross-faded; the window that fits the blocks there, a used window and its
    neighbours penalised, one of the best by a hash; never mirrored) and lit again.  At the join the texture has the
    contrast the picture's lit columns have (the lit face's spread over its light against the stone's, about a
    quarter), rising over 12 columns to 0.45 of the shaded faces'.  The colour: that luminance (steps of 4) on the
    face's own colours (per step its most frequent one, the mean colour of the picture's stone of that luminance
    where it has none; the white face takes the cream one's below 240); in the first two columns, and on the white
    face's lines, the row's own texel when one is within 4 steps.  The shaded face under the lower edge is the same
    quilted stone in the light its three edge columns have per row.  (The first version drew the lit faces as their
    row tone plus noise: the white one came out a plain white block and the cream one a flat slab with a darker flat
    block and a line under row 173; the user: "El campanario está bien, pero en la parte dibujada a la derecha
    abajo tiene una textura rara, distinta al resto de la pared", then corrected to the bottom left.)
    The far edge widens as the
    inner face's outline does, x 1.25 for the nearer face: the capital's shelf (+5 / +6 columns on rows 114-134) and
    the foot (+8 at row 135 to +19 at row 178, then 0.9 a row); all of that lies outside a 16:9 strip.  The open view
    (`bt_block`): the picture's own views between the pillars (`bt_mask`: blue, green or the clouds' white texels,
    outside the floor, not next to any other, so the pillars' and chains' mixed outlines stay out), quilted in 14 x
    18 blocks on a fixed grid (4 columns and 2 rows of overlap), a block always from the same rows of the picture
    (the sky's gradient, the clouds' base and the horizon keep their rows), from the nearest rows above only where the
    picture shows nothing of those rows (under row 176), the window that fits the blocks already there (one of those
    within 1/8 of the best, by a hash; a window within 14 columns of the last one used on those rows is penalised),
    joined along the cut of least error through the overlap's columns; never mirrored (the left strip's blocks are
    laid in the picture's own direction).  At 16:9 that is only sky: a wedge 9 columns wide at row 0 that closes at
    row 97; at 21:9 the pillars stand whole with their shelves and feet and the land runs on behind them.
    Checked (headless): the game's 16:9 and 21:9 strips = the standalone's (52 frames each, 5-bit colours: 0 texels
    differ but where the player jumps over the right strip's first 9 columns) and every 21:9 frame holds the 16:9
    one; the standalone's pads 53 / 120 / 267 start with the same columns (0 differ); 4:3 frames
    identical with `--ws-backdrop-rooms 16:5` (23 frames) and the default flags unchanged at 16:9 (the room is not
    approved; 23 frames) against the build before; the other rooms' strips (2:5, 2:1, 5:1, 5:3, 19:1, 11:2, 9:5,
    9:3, 9:4, 17:3, 17:4, 16:4, pads 53 and 120, standalone on their dumped pictures) identical to the generators
    before; the OpenGL renderer's strips = the software one's (xvfb; the frames differ only inside the picture, where
    it draws the four stretched quads); i386 = wasm2c frames (16:9 and 21:9, 55 frames each, walking and jumping
    to both edges); standalone gcc x86-64 = gcc -m32 = clang (pads 1, 20, 53, 120, 267), UBSan / ASan clean.  Generation (standalone, both strips): 0.15 s at 16:9, 0.23 s at
    21:9, 0.33 s at 32:9.  `tools/ws_seam.py`: the join step is 4-6 (left) and 0 (right) on rows 0-172, under the
    picture's own step on every row; its texture bands do not apply here (the picture's columns next to the edge hold
    the edge between the two faces).  Not checked on the device.
    Weak points: the lit face's width rests on the focal length (56 +- 6 columns: the sky wedge could be 3-15
    columns wide at the top); how far the right face's burnt-out spot reaches (18 columns) and the light beyond it
    (the left face's) are a model, the picture shows only the 7 white columns; the stone's contrast away from the
    join (0.45 of the shaded faces') is a choice between the overexposed edge columns' and the shaded stone's; under
    row 173 the left face takes the shaft's light although its edge columns are darker there; the lower edge's bend
    is extrapolated 40 rows; wider strips: the sky
    repeats loosely (few windows of the same rows), the clouds are the picture's three views again and the fields
    under row 176 are the last rows of land repeated downwards.
  - AREA09 s1, the Lake (the beach with the cave in the cliff; 2026-11-17, `runtime/ws_backdrop_lake.inc`; off by
    default, preview with `--ws-backdrop-rooms 9:1`; from tools/ws_survey.py: "7 flat columns at the right edge at the
    right end").  A picture ending, not geometry: the beach is a 512 x 256 picture, CLUT (128, 510), two sprites at
    frame row 4 (the left half from page (896, 0), rows 32-255 only: above them the clear colour is the sky's; the
    right half from page (0, 256)), moved by the camera: the right half is at frame column 110 with the camera at its
    right limit and at 200 at the other end of this screen (then the room cuts to the island, a 640 x 512 mosaic of
    CLUT (128, 511)).  So at the right limit the picture ends 46 columns past the 4:3 frame: 7 columns short at 16:9
    (the clear colour over the whole height), 74 at 21:9.  Measured at the edge (strip rows = frame row - 16): sky to
    row 49, level tones without grain, with the top of a cloud on rows 39-49 that the edge cuts; the cliff's grass
    from row 50 to 64, about level; its rock, a mottled face without strata, to its foot on row 200; sand from 201;
    the foot's line comes down towards the edge 0.2 rows per column.  The edge cuts the cliff's face, which goes on.
    Its own grab (`lk_take`, called from `port_ws_backdrop` on the right half's sprite; the `ROOMS` row only names the
    room): the extension is made once with the Singing Rock's tools (`mb_band`: a band's tone at the edge carried on
    level plus its detail quilted from the picture's own texels, the edge's own columns first, the join's tone fading
    out; never mirrored): the sky as a smooth band (the cloud's top goes on level behind the grass), the grass and
    the rock as one band whose windows are the face right of the cave (columns 446-511, rows 50-186, each near its
    own row), the sand from its own rows; the rock comes down to the foot's line carried on at its slope, the sand
    under it.  Colours: the nearest of the picture's CLUT.  Each frame the right strip is the picture's columns and
    then the extension's, for the sprite's column; the left strip is not touched (`port_ws_backdrop_side`, new in
    `shims/gpu.c`: which strips a grab lays; 3 for every other room), and nothing is laid while the picture covers the
    frame.  Only as many columns as can ever show are made (pad - 46: 7 at 16:9, so 32:9 fits the quilter's canvas).
    Checked (software, i386, the select run at the right limit and a flight to the other end of the screen): no flat
    column left at 16:9 and 21:9; every 16:9 column but the 7 new ones identical on / off; the 21:9 frame holds the
    16:9 one; 4:3 with the flag and the default 16:9 / 21:9 frames byte-identical to the build before; the other
    rooms' 16:9 frames with `--ws-backdrop on` byte-identical (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 9:2 17:2 17:3 17:4
    17:5 16:3 16:4 16:5 16:6 18:2 6:1 6:2); OpenGL (xvfb): the new columns = the software ones (frame row 239
    differs, the game's own wash sprite); i386 = wasm2c whole frames (16:9, 21:9, 32:9); about 0.3 s more over a
    whole 16:9 run.  Weak points: at 21:9 and wider the rock shows
    the quilt's blocks in places (a few 18 x 14 blocks a tone apart), the grass' top runs level and straight, the
    cloud's top is a level streak and the cliff has no end (it leaves the frame); at 21:9 the left strip at the
    other end of the screen (64 columns left of the picture) is still the clear colour; `lk_take` uses the Singing
    Rock's buffers (`mm_src`), which that room then grabs again.
  - AREA09 s1, the Lake's island screen (the base of the Familiar Looking Mansion; 2026-11-17,
    `runtime/ws_backdrop_island.inc`; off by default, preview with `--ws-backdrop-rooms 9:1`, the beach's flag: the
    two are rows of the same room).  The room is one sprite world moved by the camera (CAMERA_SCROLL 160..1074): the
    beach picture at world columns 768..1279 and, at 0..639, the island, a mosaic of ten sprites of CLUT (128, 511),
    640 x 448 (`IS_P`; rows 448 on of its pages are the shore's wave tiles).  `updateAreaScrollB` (section 1) cuts
    between them: under player x 840 the screen fades and the camera is held at 480 or less; spawn point 1
    (`GAME.selectedSpawnPoint`, 0x8009C982) starts on the island.  The picture is exactly two 4:3 frames wide, so both
    ends of the screen are picture endings: 53 columns of the clear colour (the sky's) over the whole height at 16:9,
    on the left with the camera at 160 (standing at the mansion's doors) and on the right with it at 480 (swimming in
    from the beach).  The camera's height is fixed while playing (picture rows 220..443 on frame rows 16..239; a jump
    does not move it); only the first visit's pan up to the mansion shows the rows above.  The game draws a
    foreground ledge past the picture's left edge (quads of page (256, 0) from frame column -53 at the left limit,
    moving 1.5 times as fast as the picture): it stays in front of the strip.
    Measured (rows from 220): at the left edge the trunk's wall, lit evenly, to its foot on row 170, level; sand from
    171.  At the right edge the sky's gradient to row 77, a cloud whose last lump peaks 13 columns in and comes down
    to the edge, its body and the haze to row 133, the sea from 134.  Its own grab (`is_take`, called from
    `port_ws_backdrop` on the room's first backdrop sprite, the beach picture's right half, whose frame position
    gives the camera; it falls through to `lk_take` on the beach): the extensions are made once with the Singing
    Rock's `mb_band`, never mirrored: left, the wall as one band (windows: the wall over the doors, columns 0-199)
    and the sand from its own rows; right, the sky as a smooth band, the cloud as a band of its own texels whose top
    goes on in lumps (ellipse arcs, `is_lump`), the sea from its own rows.  The rows above 220 on the left
    (`is_gen_up`, made only when the camera first rises): the cap's grass and rock and the ledge under it go on level
    as bands, the crown of the tree the edge cuts closes round 16 columns out (an ellipse about its trunk, outline in
    lumps); on the right they are the clear colour, as in the picture.  Each frame the strips are those columns for
    the camera's place and height; the picture's own columns are left to the game's sprites.
    To reach the screens headless: `--poke 1250:8009C982:1:2` with the select (the island, camera at its left
    limit); the right end: the select's beach, `--sweep-x 1900:12:-600 --sweep-fly 0` (the flight ends over the
    water and the room cuts; the debug select's save cannot walk into the water).  `--sweep-x` takes `~N` (let the
    player go for N vblanks).
    Checked (software, i386): both ends covered at 16:9, 21:9 and 32:9; 4:3 with the flag and the default 16:9 / 21:9
    frames byte-identical to the build before (island both ends, beach); the beach's right end with the flag
    identical to the build before; the other rooms' 16:9 frames with `--ws-backdrop on` identical (2:5 2:1 5:1 5:3
    19:1 11:2 9:5 9:3 9:4 9:2 17:2 17:3 17:4 17:5 16:3 16:4 16:5 16:6 18:2 6:1 6:2); a 21:9 frame holds the 16:9 one
    and a 32:9 one the 21:9 one; OpenGL (xvfb): the strips are covered, the frame differs from the GL frame without
    the flag only in the strip, and from the software strip only where game objects are (the foreground ledge, 55
    pixels of a sprite on the right); i386 = wasm2c whole frames (both ends at 16:9, 21:9, 32:9; the left end with
    the camera raised); under 0.5 s once at room entry (0.12 and 0.45 s more over a whole run, two timings).  Weak points: the rows above 220 were only seen by flying
    (the first visit's pan was not reproduced headless), the tree's closed crown is a smooth lump and the cap's grass
    runs level and straight; (first round: past column 53 (21:9) the foreground ledge was cut by its own quad's
    edge; see the second round;) the wall has no end (it leaves the frame) and repeats the look of the wall over the
    doors; the cloud's
    lumps repeat every 136 columns; pads over 264 columns (32:9: 267) leave their last columns the clear colour; the
    collision does not go on (Tomba stops where he stopped at 4:3).
    **Second round, the left end** (2026-11-17; the user on the first one: "La playa está bien en la parte derecha, la
    izquierda no tanto porque el empalme se nota a la altura de la arena. Ahí arriba además hay un asset que flota,
    que se mueve cuando entras por esa puerta si no me equivoco y también hay que ajustarlo independientemente.").
    The right end is as it was (frames byte-identical).  *The sand.*  Measured on the 16:9 frame (rows of the frame):
    the mean tones of the strip and of the picture agreed within 2 levels on every row, so the join was texture and
    geometry: the picture's sand is two CLUT tones (231/222/189 and 239/231/198, a third, 222/214/189, at the wall's
    foot) dithered without a pattern, lighter down the rows and level along them near the edge (deviation 1.5-2.5
    per row), while the quilted strip had blocks (deviation 3-4.5: a patch of the lighter tone on rows 197-207, one
    of the darker on 199-218) and texels of a fourth, brighter tone that the picture only has further right; the
    wall's foot was one row lower than the picture's (row 186 against 185, level over the
    picture's first 13 columns), without the row of shade the picture has under it (row 186) and with
    two white texels beside the join.  Now (`is_sand`, in place of the sand's band) a strip texel is one of its
    own row's, or of the row above or under it, among the picture's first 10 columns (5 on the foot's rows, no other
    row there), chosen by a hash of its place: left of the rock on the sand and of its shade, so every row keeps its
    tones in the picture's proportions, the foot's shade row goes on level and nothing repeats as a block.  *The
    asset.*  It is the game's foreground ledge, an object sprite (`drawObjectSprite`, two quads of page (256, 0),
    texels (152..247, 0..151), found with `PORT_PRIMLOG` and a watchpoint on its packet): a ledge nearer than the
    picture, projected, so it moves 1.5 times as fast as the picture, with the grass on top and a shaded underside
    that comes down to the left.  Its sprite ends 53 columns left of the 4:3 frame with the camera at its left limit:
    at 4:3 it only shows during the first visit's pan, as a ledge that comes in from the frame's left edge, and
    while playing it is out of sight but for 13 texels in the corner.  At 16:9 those 53 columns are on screen: while
    playing, the underside's last 64 x 50 texels hung in the top left corner over the strip, in front of the
    picture's own ledge, whose lit rock and grass they cut on a slant: a dark wedge with nothing under it, and the
    picture's ledge ending in the air beside it.  Now, with the island's strips on, the object's quads are drawn
    as many columns left as the strip is wide (`port_ws_island_fg`, called from `drawObjectSprite` under `PORT2`; 0
    for every other sprite and with the strips off): the ledge keeps the place it has at 4:3 against the frame's
    left edge at every width, so it comes in from the edge during the pan and stays out of sight while playing, as
    the game shows it, and its sprite's cut edge is never on screen (21:9 and wider too).  It is 53 columns further
    left against the picture than at 4:3.  And the picture's ledge behind it now goes on to the frame's edge: one
    band of its own rows (`IS_LD`, picture rows 186..264: grass, the fringe the grass hangs over the rock, the lit
    rock, the shaded underside), made at room entry in a canvas of the picture's rows from 150 so the fringe and the
    rock under it are one piece on both sides of the play view's top row (before, the rows from 220 were the wall's
    band with the ledge's tone, in square blocks, under a grass edge cut straight on row 219); `is_gen_up` now makes
    the rows above 186 only.  The pan is reproduced headless: `--poke 1250:8009C982:1:2` with the select, then
    `--poke 1700:8009C982:0:2` and `--pad-script 1000:start,1300:circle:3,1800:left:700` (spawn point 0 on the
    island: `updateAreaScrollB` cuts to the beach and back, Tomba is left at the picture's right end and walks
    left; under x 200 the camera rises 342 rows, about vblanks 2050-2130, waits and is down again by 2290).  Checked
    (software, i386, the select at the left limit and that pan): 4:3 with the flag, and 16:9 / 21:9 without it,
    byte-identical to the build before (still and nine frames of the pan); the island's right end (17 frames of the
    flight, 16:9 and 21:9) and the beach's right end with the flag byte-identical; the other rooms' 16:9 frames with
    `--ws-backdrop on` identical (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4); the 21:9 frame holds the
    16:9 one and the 32:9 one the 21:9 one but for the foreground ledge's own texels (it keeps its place against the
    frame's edge, not against the picture); OpenGL (xvfb): the strip is the software one but where the ledge's
    sprite is; i386 = wasm2c whole frames (the still and nine frames of the pan at 16:9, 21:9 and 32:9); no measurable change at room entry (1.7-2.1 s for the whole select run either way).  Weak points:
    during the pan the foreground ledge shows its last 43 columns only, as at 4:3, and for a few frames its tip
    lies on the picture's ledge at the same height (a step in the grass 43 columns in); the fringe in the strip
    repeats the shapes of the picture's first 64 columns; the wall over the sand is as before (its foot runs
    straight, darker and busier than the picture's on rows 176-185).
  - AREA06 s2 and s1, the Mermaid's Singing Rock (2026-11-16, `runtime/ws_backdrop_mermaid.inc`; off by default,
    preview with `--ws-backdrop-rooms 6:1,6:2`)..  Neither was in the first scan (flat clear blue, 6394ff, in the
    strips, which reads as sky on one frame; tools/ws_survey.py found them)..  Both are outside the table's layout, so
    they have their own grab (`mm_take`, called from `port_ws_backdrop` like the green tower's `tw_take`; the `ROOMS`
    rows only carry the room and the approval). **s2 (the mermaid on her rock)** is a fixed 320 x 224 picture of the
    usual layout (CLUT (128, 511), page (128, 0) + 64 columns of page (256, 0)), but the game draws quads of the same
    pages over it (`drawArea6SpriteQuad`, objects of type 74): two cloud objects (six pieces; one piece runs from
    frame column -64 to 128, so the game itself carries that cloud 64 columns into the left strip) and three wave
    objects that show a loop of four pictures of the sea (phases 1 2 3 4 3 2, 35 / 15 / 20 / 30 / 20 / 15 vblanks;
    phase 4 is the picture itself; the quads cover the sea from column 0 to 317, opaque where the texel is not 0)..  The
    sea's tone changes with the phase by place, so a strip made from one phase shows a block next to the others: the
    strips are made once per phase (four pictures: the base picture with that phase's quads, `MM2_Q`), all with the
    same source texels, and the phase shown is read each frame from the wave objects (the first quad of their current
    frame, `mm2_phase`)..  A quad of w pixels spans w - 1 texels (software: rounded half up; OpenGL: truncated, as in
    the engine room): `mm_grab` samples the quads the same way, so the picture the strips are made from is the
    frame's, texel for texel, in every phase (the sea's 80 rows against the software frame every 6th frame of
    1884-1986: nothing differs but the sprites; the first version copied the quads' texels one to one, up to a row and
    a column off, which left the strip's tone off the picture's where a wash meets the edge)..  Measured: the horizon is
    the dark line on row 134, level; at the left edge the sea ends on the sand on row 185 (the shore is level there
    and falls to the right: row 186 at column 20, 190 at 70, 200 at 120, the same in every phase), the rock mound in
    the corner has its top line from row 204 at column 40 to row 215 at the edge (11 rows in 40 columns) with a lit
    rim of 3 rows over it; at the right edge the cloud is closed (it ends at column 316), the small rock's tail is cut
    on rows 171-175 (its ridge falls 6 rows in 8 columns, its waterline is row 176 with two rows of foam), the flat
    rock in the corner is under rows 211-213 (a wavy level top; its other end, in the picture, comes down 5 rows in 20
    columns and then steeply); the sky is a gradient of flat tones without grain whose streaks are arcs round (145,
    -62) at the left edge (a circle through (0, 33), (50, 83), (167, 110); 0.75 to 1.5 rows per column at the edge)
    and about level at the right one. **s1 (the beach)** is a 640 x 224 picture, CLUT (128, 510), three sprites from
    pages (576, 0), (704, 0) and (832, 0) at frame row 16, moved by the camera: its left edge is at frame column -2 at
    the room's left end, its right edge at column 320 at the right end (318 units)..  Only its two ends need content:
    `mm_take` keeps the 640 columns and the two extensions (made once) and fills the frame's strips from them for the
    sprite's column each frame (nothing when the picture covers the wide frame)..  Measured: sky to row 151, the sea to
    row 179, sand below, all level at the left end; the right end is the arch's pillar from row 0 to its foot: strata
    rising to the right (the long lit ridges at 0.58 rows per column at the top, 0.52 at row 64, 0.42 at the lip: the
    shear that lays them level, by matching the rock against itself 6, 12 and 20 columns further in; the short dark
    strokes between them are steeper, 0.8; the first version's 0.4 was the lowest ridges') down to the lip, the
    bulge's lower edge (the neck's first row is 163, level over the last 56 columns; the rock's last rows over it lie
    along the lip, not along the strata), a smooth dark neck, and the foot from its lit rim (row 178 at the edge,
    180-184 further in) to its underside (the sand's first row: 205 at the edge, 0.09 rows per column higher further
    in). The user on the first version (the edge's tone plus a translated window's detail cross-faded in; the pillar
    closed with the rock 56 columns in inside an outline drawn per texel): "La sirena se ve bien... hasta que te
    fijas. Luego se notan los dientes de sierra, la falta de integración suave y en general es bastante chapucero."
    and on s1: "El de la roca en la playa es bastante cutre, se nota muchísimo el empalme... pero muchísimo. Es
    prácticamente un copiar y pegar."  The second version (the same day) is built on one quilter, `mq_quilt`: a
    layer's source (the picture's columns next to the edge, in the layer's own space, never mirrored) is laid block by
    block from the join outwards; a block is the window whose overlap (columns towards the picture, rows above)
    differs least from what is there, on the texels and on their 5 x 3 mean (so a lit ridge is continued by a lit
    ridge); windows on top of ones used before cost more (no verbatim regrowth of the picture), windows from other
    rows cost more; pasted along the minimum-error cuts through both overlaps..  At the join the picture's own columns
    go on first (per row the ones that follow the place, up to 24 columns further in, where its last 3 columns are
    found again; the place steps between rows only where that pays) and the first blocks are cut against them, never
    in the first 4 columns, so no seam lies on the join's line..  A layer whose space is not the picture's (sheared, or
    counted between two lines) puts every block back as one piece of the picture: a column never slides against its
    neighbour, which is what tears one-texel strokes apart when a sheared copy is sheared back.
    - A band (sky, sea, sand: `mb_band`) is its tone + its detail.  The tone is the band's mean at the edge per row,
      carried level and eased over 40 columns into the mean of more rows (the sea's: the row's over the columns the
      windows come from, the open sea, so the wash round a rock the edge cuts does not run on as a level streak).
      The detail is the band's texels less the mean round them, quilted; the same map serves the four phases, each
      with its own texels.  The join's tone (the picture's last 4 columns against the strip's first 4) fades out
      over 16 columns.  The sky's detail is its texels less the row's mean over the whole width, smoothed over
      5 x 5: the picture's sky has no grain, so this melts the seams, and the CLUT gives it the picture's flat tones
      back with their own curved edges (the first version carried the tone level: straight bands); s2's left sky is
      quilted with the arcs laid level (a row is the arc that meets the edge on that row), so the streaks the edge
      cuts go on round their centre, fainter where the arcs come from under the horizon and further out.
    - s2's rocks: the mound's flank is quilted in rows counted from its top line and goes on down that line (a
      little steeper further out) until it leaves the frame 26 columns out; the flat rock is quilted level for 24
      columns and ends as its other end does (5 rows in 20 columns, then down; coverage per texel); both in blocks
      that move as one piece, so the lit rim, the wavy top and the grain are the picture's own texels' (no repeat
      every 40 columns, no copy of the last 44 columns); the small rock's tail is its last 8 columns again, 6 rows
      down its ridge, to the waterline (it ends 6 columns out), its foam fading out.
    - s1's pillar (`mp_gen`, four layers): the strata (rows sheared along the ridges, 144 columns of source, blocks
      of 18 x 14 with 14 columns of overlap), the rock's last 17 rows over the lip (level; the strata's strokes end
      in its shade: over its first 6 rows the lighter of the two shows), the neck (the edge's tone per row counted
      from the lip to the rim, its grain quilted) and the foot (rows counted from the rim to the sand, so the lit
      rim and the underside go on along their lines).  The join's tone (the picture's last 6 columns against the
      strip's first 6, 5 rows) fades out over 22 columns; where the edge cuts a smooth face the strip starts as
      smooth and gets its grain over 12.  The far outline is a smooth curve through a point per 16 rows (a
      slow wobble of under a column: 12 columns out at the top, 46 at its widest, a waist of 37 at the neck, the foot
      to 50 and round to its underside) drawn with sub-texel coverage against what lies behind; towards it the rock
      turns away (up to twice as much of it per column within 16 columns of the outline, the strata staying
      straight, as planes across a round pillar do) and falls into shade (to 0.4 at the outline over 28 columns,
      smoothly: the arch's other leg, on the far side of the light, is that dark).  Behind it the sky, sea and sand
      are the picture's columns 8 on (its far end, never in the same frame); the sand under the foot is quilted from
      the arch's own sand.
    Every colour is then the nearest of the picture's CLUT. Checked (2026-11-16, headless): 16:9 and 21:9 at both
    rooms (s2 in two phases, s1 at both ends); the 21:9 frames hold the 16:9 ones (0 texels differ: the quilts go
    outwards block column by block column); 4:3 identical to the build before; with the default flags both rooms are
    unchanged (16:9 frames identical to the build before); the other rooms' 16:9 frames with `--ws-backdrop on`
    identical to the build before (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4 16:5 18:2 and the previews
    16:3 16:6 17:5); OpenGL (xvfb): s1's strips = software (at 21:9 the sign, a sprite, stands inside the strip); s2's
    are made from the picture as OpenGL shows it (the quads truncated), so they differ from the software ones as the
    picture does; i386 = wasm2c whole frames (the eight 16:9 and 21:9 frames); made in 0.16 s (s1) / 0.16 s (s2, four
    phases) at 16:9, 0.22 / 0.25 s at 21:9, 0.38 / 0.52 s at 32:9 (PC, the i386 code)..  `tools/ws_seam.py`: s1 left
    passes in the three bands (sky, sea, sand); s1 right: the rock and the lip pass (the first version: the rock
    only), the neck's join passes but its mean is 12 lighter than the picture's last 16 columns (the foot's rim rises
    into the band), the foot's join passes (the stripe check fails); s2 left: the sky passes, every join passes, the
    sea fails the stripe check and the sand the contrast check (the picture's columns hold the shore); s2 right: every
    join passes, the texture checks fail where the picture fails against itself too (the text box, the cloud, the
    rocks). Weak points: the pillar's far outline and how far it reaches are a choice (the picture never shows them);
    its rock is quilted from 144 columns of the pillar, so a shape can be found twice by someone who looks for it;
    where the edge cuts a face the picture has only once (the smooth face on rows 96-130) the strip's first 12 columns
    are softer than the picture; the neck is plain (the edge's tone with its grain); s2's left sky is busier than the
    picture's away from the join (the arcs steepen as the circle says, which reads as rays); in three of the four
    phases the picture's own columns 318-319 are not covered by the wave quads (the game's), so two still columns
    stand between the moving sea and the moving strip; in a phase where a wash meets the edge its pattern goes on for
    8 columns and then ends (the map is phase 4's); under OpenGL some 130 texels of the picture's columns 1-5 differ
    from the truncated model in phases 1-3 (they only feed the tone); wider than 21:9 the sky, sea and sand behind the
    pillar wrap after 192 columns; the phase is read from the object pool (type 74, subtypes 2-4): another game
    version would need its own check; not seen on the device.
  Checked (headless, 2026-11-14): at 16:9 and 21:9 in the four rooms; 4:3 runs identical with `--ws-backdrop on` and
  off; with the default flags the new rooms are identical to `--ws-backdrop off`, and AREA02 s5 is identical to the
  build before the table; i386 = wasm2c strips; not checked on the device.
  - (AREA17 s5, 2026-11-17, from the device: the pipes the edges cut are front pieces, drawn by the game after the
    actors, so their strips are too: `en_ov` holds the strips' pipe texels and `ws_backdrop_over` (shims/gpu.c) draws
    them as runs of flat colour when the game draws the first front quad, through `be->rect`, so the OpenGL renderer
    and the --fps replays need nothing of their own.  A texture in VRAM was ruled out: the page that looks free after
    the debug select, (0, 256) 192 x 256, is loaded by a new game.  The right pipe's copied riveted rings are off,
    `EN_RINGS`.)
  - AREA17 s5 (the Iron Castle engine room, 2026-11-16, `gen_en` in `runtime/ws_backdrop_engine.inc`; off by default,
    preview with `--ws-backdrop-rooms 17:5`).  Dropped at first ("pipes and machines cut by both edges").  How it is
    drawn: the 256 + 64 column sprite pair (the hall's layout, 256 rows drawn) is only the room's box (back wall, side
    walls, beams, floor, the furnace); boilers, pipes, wheel, gears, hoses and coal are 19 more raw quads (CLUT 128,511,
    pages 128 / 256 / 384) drawn over it every frame, six of them animated by drawing other texels (steam, wheel,
    gears, the grate's glow; all inside columns 71-256).  A quad of w pixels spans w - 1 texels, so `en_take()` (called
    from `grab()` for this room only) puts the scene together as the renderer shows it (software: rounded half up;
    OpenGL: truncated), keeps the box alone (`en_bk`) and the quad of each texel (`pic_ov`); equal to the software
    frame's 4:3 columns outside the sprites and the animated quads.  The darkness before the power is on is a
    subtractive rectangle over the whole frame, which the wide plane already extends: the strips darken with the
    picture.  The two NPCs that wait right of the picture are sprites (they stand on the right strip's floor).
    Measured: the side walls' lines (beam edges, moulding, the rail at row 148, the foot, the pipe under the right
    beam) meet at (158, 155.6); the floor is iron plates, seams towards that point, 1.05 wide in f = (x - 158) / (y -
    155.6), its light flat past |f| 0.75 on the left (74-82), falling on the right (90 at f 1 to 62 at f 3).  The
    strips:
    - walls and floor in perspective from the box alone (no pipe or boiler copied): a column dx from the vanishing
      point shows the wall one step further along it (1 / dx' = 1 / dx + n c, a translation in the wall's plane; c =
      0.0016 left, 0.000826 right), rows scaled about the horizon by dx / dx' (bilinear), so every line to the
      vanishing point goes on exactly.  Left: the cut panel is closed by the wall's post (columns 3-13 of the strip)
      and the next panel starts; right: the 20 clean columns by the edge (beam, the pipe under it, the riveted plate:
      its bolt comes back once a block, a row of bolts along the wall).  A block's first columns are lit per row to
      meet the column before (fading over 24).  Below the rail the picture's walls are hidden (a bracket; the
      furnace's skirt, which ends at column 318): the one clean column goes on along the rays with the grain of the
      wall 83 rows higher.  Floor: the same row one plate further in, times the measured light at the target over the
      source;
    - the hoses along the back wall's foot go on along the side wall's foot (the rays);
    - left: the rust pipe (rows 91-125) and the grey pipe in front (145-182) reach the edge at the end of an elbow
      (outline and highlight still 0.3 row a column, flattening), so they finish the turn (1.45 rows over 10 columns)
      and run level with the cross-section they have at the edge, then turn up (below); the big grey pipe at the top
      (highlight at column 11, right limb at 24, as wide as the pipe beside it plus 4 columns) gets its left limb,
      round, down to where the elbow's outline re-enters at row 58;
    - right: the copper pipe is a three-piece elbow (upright, 46 degrees, 23 degrees) with a ring on each joint; the edge
      cuts the second ring and all but a wedge of the third piece.  The ring's top face, rim and groove go on along
      quarter ellipses to its end 8.5 columns out (where the groove meets the middle piece's lower outline, 167.5 -
      1.05 X), each band with its texels at the edge, darkening to the end as the first ring does; the third piece
      goes on along its upper outline (122 - 0.417 X), 38 rows high, with the middle piece's cross-section (its
      texels between the rings averaged by distance from its upper outline; the third piece's own seven rows at the
      edge agree with it within 8 levels), then turns back up (below);
    - the runs carry the grain of an upright stretch of the same pipe (texels less their column and row means, 3-column
      windows by a position hash).
    The first version (2026-11-16, commit 1173b8c) ran the three cut pipes level (the copper one at its 23 degrees)
    off the strip's outer edge, 53 columns of plain pipe at 16:9 and 120 at 21:9, with nothing on them.  Rejected by
    the user: "La sala de las tuberías se prolonga de una forma poco natural y aburrida."  Second version (same day):
    the runs become plumbing built from the picture's own parts, by translation only (never mirrored or turned).
    What makes that possible: a straight piece of pipe is shaded by its axis' direction alone and a ring by its
    plane's, whichever way the pipe bends, so a turn "back" (the picture's bend turned half round) is made of the
    same pieces in the same orientations, each one moved, not flipped.  The picture's own vocabulary is the offset
    the big grey pipe makes at the top left (down, across, down); each cut pipe now makes one and leaves through the
    top of the frame, as the picture's pipes leave through its top and bottom:
    - the rust pipe: 13 columns of run, a quarter turn as tight as its elbow in the picture (that elbow's outer
      outline is a circle of radius 33-34 about the inner corner (4, 127), i.e. no inner radius), then upright, 32
      columns wide as its stretch under the flange (the run is 35 rows high: the turn is that ellipse).  A texel of
      the turn takes the run's section at the edge and the upright section (columns 7-38, rows 141-146), each at its
      distance from the inner corner, weighed by where its normal points (|nx| : |ny|); the upright stretch keeps
      the picture's left and right.  Its flange is the picture's (columns 1-45, rows 133-140, the two bolts and the
      rounded ends, texel for texel), 7 rows from the turn as in the picture.  All of it is inside the 16:9 strip
      (columns 7-51);
    - the grey pipe: the same turn after 62 columns, 38 wide, with the upright grey pipe's section (columns 30-50,
      rows 88-107).  At 16:9 it is a run under the rust pipe; the turn shows from 18:9 on.  Its joints are the grey
      pipes' (a light line across, a paler texel before and a darker one after: the contrast measured on the upright
      pipe's joint at rows 111-113, x 1.1 / 1.22 / 0.94): every 28 columns on the run (the big pipe has its joint 21
      rows from its bend and is 29 wide; this one is 38), two on the upright stretch;
    - the copper pipe: measured, the bend is upright (39 wide, leaning 3 columns in 38 rows) - ring 1 (centre 291.5,
      164) - a 46 degree piece 40 thick - ring 2 (centre 309, 146) - the 23 degree piece.  It goes on with ring 2
      again 32 columns on and 13 rows up (the first place where all of the ring is in the strip; the third piece
      between the rings is then as long as the middle piece's long side, 26-28), a 46 degree piece through the two
      ring centres with the middle piece's section, ring 1 again 67 columns on and 49 rows up, and upright through
      the top (strip columns 23-61, the first piece's section and its mottle in 12-row stretches, two layers half a
      stretch apart).  The rings are the picture's texels between their digitised outlines (ring 2's last 8 columns
      are the strip's own end of it), bolts included; the pieces change under the rings' middle lines.  At 16:9 the
      strip's outer edge cuts the upright piece (31 of its 39 columns show), as the picture's left edge cuts the big
      grey pipe.
    Checks (headless, 2026-11-16, second version): the 4:3 run and the default 16:9 run byte-identical to the build
    before; the 4:3 centre of the 16:9 frame unchanged; the first 6 columns left of the picture unchanged, and the
    right join's columns but for the ring copy's tip (2 texels in the first column); the other thirteen rooms' 16:9
    frames with `--ws-backdrop on` byte-identical (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4 18:2); 21:9
    starts with the 16:9 columns (frame 2400, 0 texels differ); the game's strips = the standalone generator's on
    the dumped picture; OpenGL (xvfb) strips = the generator on the picture as OpenGL shows it; i386 = wasm2c whole
    frames at 16:9 and 21:9; gcc -m32 / gcc x86-64 / clang give the same strips; 0.01-0.03 s per build; the dark
    state (before the power is on) darkens the strips with the picture.  Not checked on the device.  Weak points:
    the upright stretches are a section plus grain, not texels (the copper one is the plainest: 100 rows by 39
    columns, cut by the 16:9 edge); the grey run is still 53 columns long at 16:9 (two joints on it); the turns are
    smooth (the rust elbow's seam and patch in the picture are not repeated); four copper rings sit close together
    (27-35 apart, the picture's spacing); the rings' ends at the lower right are blunt and dark and the second
    ring's hidden end has no bolt (twice now); the walls are as before (texels magnified 1.3-1.9 x, the right wall
    repeats its 20 columns with the bolt every block; the pipes now cover most of them at 16:9); sprites that stand
    in the strips are drawn over the strips' pipes; only the debug select's default state was seen.
    Third version (2026-11-16), after the user's review: "La sala de máquinas, aunque la trayectoria de las tuberías
    tiene muchísimo más sentido, hay que pulir el aspecto de las mismas."  The routes stay; what changed is how the
    new pipe looks:
    - texture: every new stretch is its section plus the picture's own painted mottle, texel for texel (`en_grain`,
      `en_grained`).  A tape per pipe is its clean upright stretches end to end, each texel less its stretch's
      shading (the column's and row's means): rust 20 wide (columns 5-24 by the floor, rows 208-223, and the stretch
      under the flange, rows 141-149, twice), grey 19 wide (the big pipe above and under its joint, the upright pipe
      over the rust elbow, the pipe by the floor: 71 rows), copper 38 wide (the upright piece, rows 188-223).  Along
      the pipe the tape's rows, across it the tape's columns, no scaling (so the picture's density); a pipe wider
      than the tape takes a second lane half a tape on; every other tile is the tape turned half round (a rotation);
      tiles overlap by 4 texels, cross-faded.  The second version took the same residue through 3-column windows by
      a position hash at 0.3 (grey, rust) / 0.6 (copper) of its strength: streaks across the pipe, no blotches.  The
      rust pipe's elbow is smoother than its stretch under the flange in the picture, so the run and the turn carry
      0.6 of the mottle and the upright stretch past the flange all of it;
    - the rust pipe's seam: in the picture its elbow starts at a seam (a light line across the pipe, an arc, column
      21 at mid height, with a rivet either side).  The strip's turn now starts at one too: the picture's seam turned
      half round (it bows the other way, as a turn the other way does), every texel as its luminance over the pipe's
      either side of it (`en_seam`), rows 96-115;
    - the copper rings: the second ring, cut by the edge, goes on with the first ring's own end (`en_ring`).  Both
      are the same fitting; the second is cut where its rim's lower line falls 1 row a column, which the first ring
      does at column 300, and there the two agree (the rim's upper line at row 138 for 137.5, the groove at 152 for
      151).  So the first ring's texels from column 301 on, 19 columns right and 17 rows up, are the second ring's
      next 15 columns: the rim, its second bolt (4-7 columns past the edge), the groove and the dark end round the
      pipe.  The second ring's top face (rows 128.5-137.5 at the edge; the first ring shows almost none) closes
      along a quarter ellipse over 7 columns.  Before, the bands were the edge's texels stretched along quarter
      ellipses to a point, darkened to a third: a dark claw without a bolt.  The ring's copy 32 columns on takes the
      same end (three complete rings with two bolts each at 16:9, the fourth cut by the strip's edge);
    - the grey run keeps its two joints (the grey pipes' own joints are such lines; the rings with bolts in the
      picture sit on elbows) and now has the grey pipes' mottle.
    Checked (headless, 2026-11-16): 4:3 with the flag and the default 16:9 run byte-identical to the build before,
    power on and before it; the 16:9 frame's centre = the 4:3 frame; the 21:9 frame holds the 16:9 frame (0
    texels); the sixteen other rooms' 16:9 frames with `--ws-backdrop-rooms all` byte-identical (the gears room's
    list above); the game's strips = the standalone generator's on the dumped picture; OpenGL (xvfb): drawn, its
    strips differ from the software ones as before (the scene is put together as each renderer shows it); i386 =
    wasm2c whole frames (4:3, 16:9, 21:9, both states); gcc x86-64 / gcc -m32 give the same strips; 0.01 s per room
    entry.  Not checked on the device.  Weak points: the sections under the mottle are still a mean section per
    pipe (a highlight does not wander along a new stretch as it does on the picture's long pipes); the rust tape is
    short (34 rows: nothing else of that pipe is clean), so the upright rust stretch is the same speckle five times
    over, turned; the turns have no seam at their far end and the grey turn (18:9 on) none at all; the seam is laid
    as a luminance ratio, not as texels; four copper rings still sit close together; the grey run is still 53
    columns long at 16:9; walls and sprites as before.
  - AREA17 s2 (the Iron Castle main room, 2026-11-17, `runtime/ws_backdrop_ironmain.inc`; off by default, preview
    with `--ws-backdrop-rooms 17:2`).  Not a fixed-camera room: one 640 x 224 picture (CLUT (128, 511): two sprites
    of 256 columns from pages (128, 0) and (256, 0), five pieces of 128 columns for columns 512-639) moved by the
    camera over 320 units, so the wide frame is covered in the middle of the room and showed a black strip at the
    end the camera rests at (the 16:9 survey, `tools/ws_survey.py sweep`).  Nothing is culled there
    (`PORT_WSXTRA=300` draws the same frames at both ends): the picture ends.  As the Singing Rock beach, the room
    has its own grab (`im_take`, called from `port_ws_backdrop`; the `ROOMS` row only names the room): it keeps the
    640 columns and the two extensions (made once per picture and strip width) and fills the frame's strips from
    them for the camera's position.
    Measured: a box room in one-point perspective, vanishing point (320, 162) (the end wall's cornice falls 14 rows
    in 50 columns, its rail and the balusters' white part stay level on rows 148 / 162, the baseboard's lines rise
    0.05 rows per column).  The picture's last 52 columns at each end are the room's end wall, seen along it from
    the corner (column 52) towards the viewer: depth is linear in 1 / u, u = 320 - x, rows are scaled by u / 268
    about the horizon.  On it, top to bottom: the dark ceiling, a gold parapet whose top line rises to a crest (level
    at the edge, 121 rows over the horizon at the corner's scale) with a hole every 0.0001418 of 1 / u (columns 36,
    23.8, 11: 12 to 13 columns apart, wider towards the viewer), a pink cornice with a joint per hole, a window in a
    dark frame (gold-faced members, a mullion; its near pane is what the edge cuts, 12 columns of it), a rail, a
    balustrade with the holes' period and phase (columns 46.5, 35.5, 23.5, 10.5), a baseboard, its shadow and the
    wooden floor.  The window, measured from the corner in periods of the wall: its dark casing 0.72 (columns
    44.5-52), a gold member 0.59 (38-44.5), a pane 1.02 (26-38), a mullion with its dark side 1.0 (13-26), then the
    pane the edge cuts (0.93 of it on columns 0-13).  No pier and no second window show on that wall: its one window
    is all the picture gives.  (The back wall's bay at the corner is closed by a pilaster, two grey plates with four
    rivets: the first version put one of those after the window.  The user's verdict, 2026-11-17: "El pilar
    remachado no está bien, continúa con ventanas.")
    The extensions (every texel the picture's own, bilinear, then the nearest of the picture's CLUT; nothing
    mirrored, each end from its own texels):
    - the wall's period: a point of the end wall, its shadow or the floor is the picture's point the smallest whole
      number of periods further along the wall, same height (a translation in 1 / u, the rows scaled about the
      horizon), so the holes, the cornice's joints, the rail, the balusters, the baseboard and the floor's shading
      and plank lines (which run to the vanishing point) go on with their period, phase and perspective, 5 to 22 %
      larger than their source at 16:9;
    - the parapet's top line stays at its crest (level along the wall: a line through the vanishing point; it
      leaves the frame 38 columns out), the gold under it stretched from each source column's own top line; the dark
      ceiling over it;
    - the window is closed in its own shape: one more column of pane, then its near member (the mullion's gold
      face), ending 5 columns out;
    - then the wall goes on with more windows (second version): the same window again and again, abutting, one dark
      casing post between two of them.  The bay is the window's length, from the corner to its near member's end
      (4.62 periods of the wall); a point of the window band (between the rail's upper edge and the cornice's lower
      edge) is the picture's point a whole number of bays further along the wall, same height, and past the
      picture's edge the first window's closure again.  So each window is the picture's: casing (columns 50 to 44.5;
      the corner's own two columns are left out, they hold the back wall's plate), gold member, pane, mullion with
      its bolts, pane, near member, 21 to 24 % larger than its source at 16:9 (rows; 1.5 times along the wall, as
      the perspective asks), the texels as they are: the light along the wall is the picture's own.  Under the
      windows the rail, the balusters and the baseboard go on at the wall's period and phase, over them the cornice
      and the parapet.  The 16:9 strip holds the first window's end, the post, the second window's gold member and
      pane and the start of its mullion; wider strips the rest of it and the next windows (21:9: its second pane, a second
      post and the third window's gold member).
    The gate and the doors are not repeated (their quads and the picture's are 58 columns and more from the ends).
    Checked (headless, 2026-11-17, camera flown to both limits with `--sweep-x`): 4:3 with the flag and the default
    16:9 run byte-identical to the build before, at both ends; the 16:9 frame's centre = the 4:3 frame; the 21:9
    frame holds the 16:9 frame; the game's strips = the standalone generator's (`wsb 17:2 PIC.raw 53 OUT.ppm`) at
    both ends, at 16:9 and 21:9, and 21 / 24 units away from the ends (extension and picture share the strip); the
    21:9 and 32:9 extensions start with the 16:9 columns; sixteen other rooms' 16:9 frames with `--ws-backdrop on`
    byte-identical (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4 6:1 6:2 17:5 16:3); OpenGL (xvfb): the
    strips = the software ones (the frames differ elsewhere exactly as without the strips); i386 = wasm2c whole
    frames (16:9, 21:9, both ends); gcc x86-64 / gcc -m32 / clang give the same strips; 0.014 s per room entry.
    `tools/ws_seam.py` is of little use here (its bands are level and the join cuts a window on purpose: the
    picture split against itself passes 1 band of 5); its median join steps are under the picture's own in the
    parapet, the rail and the floor at both ends.  Not checked on the device.
    Second version checked the same way (2026-11-17): 4:3 and the default 16:9 run byte-identical to the build
    before at both ends; 16:9 centre = 4:3; the 21:9 frame holds the 16:9 frame; the game's strips = the standalone
    generator's at 16:9 and 21:9, both ends; twelve other rooms' 16:9 frames with `--ws-backdrop on` byte-identical
    (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4); OpenGL (xvfb): the strips = the software ones; i386 =
    wasm2c whole frames (16:9 and 21:9, both ends); gcc x86-64 / gcc -m32 / clang the same strips; 0.01 s per room
    entry.  Not checked on the device.
    Weak points: what stands past the window is still an assumption (the picture shows one window on that wall and
    nothing after it: that the next one abuts, sharing a casing post, is the simplest reading), and so are the
    window's near member (the mullion's texels, not a view of that member from its own side) and the bay's length,
    which is not a whole number of the wall's periods (4.62: the balusters and the cornice's joints fall differently
    under each window); the cut pane is closed one column past the edge, though the back wall's windows have a wide
    middle pane between two narrow ones, so the end wall's may have been longer than drawn here; every window has
    the first one's highlights (the left end's gold member is bright in each); the new windows are magnified 1.5 times
    along the wall at 16:9 (2.5 times where the 21:9 strip ends), so they are softer than the picture's; the cornice has a joint on the join itself (its
    phase: the picture's is at column 13); the floor's texture repeats every period (15 to 19 columns), which the
    speckle hides at 1x and 2x.
    Third version (2026-11-17), after the user's marks on the right end at 16:9, which they confirmed for the left
    end too: "En el número 1, no tiene que haber líneas ahí, debe ser una sola franja uniforme. En el 2, ese empalme
    está muy mal hecho, le falta perspectiva y la unión en general es una chapuza. En el 3, el color es gris que
    tira hacia cada vez más oscuro, cuando debería ser más del color por el que empieza, no seguir oscureciéndose."
    (1 the band under the parapet's holes, 2 where the picture's cut window met the strip's, 3 the rail under the
    windows.)  Measured again, on the end wall rectified (periods from the corner against height):
    - the cornice's face has one joint on that wall, 3.31 periods from the corner (column 13; a rivet on each side
      of it on the right end), not one per hole: the second version repeated the picture's last period, so it drew
      that joint every period, and its light jumped at each repeat;
    - the window's members lean, their tops towards the corner: the first pane's two edges and the mullion's face
      move 0.16 periods (2 columns) over the window's height, 0.0046 periods per row of height, at both ends.  The
      second version cut its pieces on lines of constant depth (dead upright, one column wide, no blending) and
      stretched one column over the post;
    - the window is seen from its near side: after the corner a brown face (to 0.76 periods), that member's lit
      side (to 1.3), a pane, the mullion's face (2.3 to 2.8), its dark side (to 3.3), the second pane.  The second
      pane is whole at the picture's edge (4.28 periods: as wide as the first at mid height; the picture's last
      column is pane on every row, with no bolt), so what follows is a member's face, and the mullion's face with
      its bolts (the second version's closure) would have put a cut bolt on the join;
    - the rail is red-brown near the corner (130 / 75 / 53 left, 122 / 71 / 47 right) and grey-brown from 2.5
      periods on (109 / 89 / 77, 97 / 80 / 68), at one lightness: the picture's own last 22 columns are the grey the
      user saw, and the strip repeated it.
    What changed (`im_cornice`, `im_window`, the rail and parapet lines of `im_gen_side`):
    - the cornice's face (heights 78.4 to 91) is one band with no joint: the picture's two clean stretches of it,
      before the joint (2.2 to 3.08 periods) and after it (3.55 to the edge), laid one after the other and crossed
      over 0.1 periods, the far one's light levelled to the block at the picture's edge (a line fitted to the face's
      light over the columns 15-29).  The parapet over it keeps its holes at their period and phase; the last
      quarter of each period crosses over to the next one's texels, so no seam per period is left there either;
    - the window: the second pane goes on (the picture's last column) to the window's near edge, a line with the
      members' lean, 4.40 periods from the corner at height 45 (0.3 columns past the picture's edge at the pane's
      top, 3.4 at its foot), laid by each pixel's coverage (sub-texel, anti-aliased).  From that line the next
      window starts, one bay on (4.08 periods): its far member's brown face is the one post between the two
      windows (0.44 periods wide, both its edges leaning alike), then its lit side, pane, mullion, pane, exactly as
      the picture has them (a translation in 1 / u by whole bays, the rows scaled about the horizon: each member's
      lean, width and edges are the picture's, at the wall's perspective), and the same closure again.  Projected
      back (the strip rectified as the picture): the second window's pane and mullion edges are within 0.04 periods
      (half a column) of the first one's plus 4.08 on every height, the near edge fits 4.38 - 0.0046 (h - 45);
    - the rail keeps its texels and goes back to its colour near the corner over 1.5 periods (per channel, the mean
      of the columns 32-47 over the mean of the columns 1-12, 5 % lighter than the edge): 130 / 82 / 61 left,
      116 / 72 / 50 right from there on, constant.
    Checked the same way (2026-11-17): 4:3 with the flag and the default 16:9 run byte-identical to the second
    version's build, both ends; 16:9 centre = 4:3; the 21:9 frame holds the 16:9 frame and its extension starts with
    the 16:9 columns; the game's strips = the standalone generator's at 16:9 and 21:9, both ends; twelve other
    rooms' 16:9 frames with `--ws-backdrop on` byte-identical (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4
    16:4); OpenGL (xvfb): the strips = the software ones; i386 = wasm2c whole frames (16:9 and 21:9, both ends); gcc
    x86-64 / gcc -m32 / clang the same strips; 0.005 s per room entry.  Not checked on the device.
    Weak points now: the post between two windows is still a reading (the picture shows no near member: the far
    one's face, 0.44 periods of it, stands for both), and at the left end it is as dark as the corner it comes from
    (black at its foot); the pane's last 0 to 3 columns before the post repeat the picture's last column; the
    rail's red is a tint of the edge's grey texels, and the picture keeps its own grey stretch (22 columns) before
    it; the cornice's two stretches repeat every 1.5 periods (about 21 columns), which the speckle hides, and the
    picture's own joint stays where it is, 13 columns before the join; the bay (4.08 periods) is still not a whole
    number of the wall's periods; every window has the first one's highlights and is 1.2 times larger than its
    source; the floor repeats every period.  The second version's weak points about the near member, the bay of
    4.62 periods and the cornice's joint on the join no longer apply.
    Fourth version (2026-11-17), after the user's marks on both ends of the third at 16:9 (1 the strip's mullion, 2
    the post between the picture's window and the strip's): "El número 1 es correcto pero el 2 no, el 2 debería ser
    más como el 1 y encajar bien. Pongo imágenes de ambos lados."  So the post is gone, and what closes the
    picture's cut pane is a member like the mullion.  What the picture's own members say (both ends alike): the
    mullion is a face 0.5 periods wide (thin gold edge, a bolt at its head on the casing, the bolt reaching 0.3
    periods over the first pane's corner; a curled foot towards the viewer) with a dark side 0.5 periods wide
    towards the viewer; its face's far edge is 2.35 periods from the corner at height 45; the first pane is 0.94
    periods wide between rounded corners; the second is 0.9 wide at the picture's edge and still square there (no
    corner, no rim), and the edge's column holds no bolt, though a bolt starts 0.3 periods before its mullion: so
    the second pane is wider than the first, and the next mullion cannot stand less than 2.24 periods after the
    picture's.  The brighter gold member next to the corner is the far reveal of the window, seen only from this
    side: nothing like it can face the viewer at the near end, which is why the third version's post (that member's
    brown face) looked wrong.
    What changed (`im_window`, `im_measure`; the cornice, the rail and the rest are the third version's): the window
    is one glazed band, a mullion every 2.28 periods (`IM_WB`, the shortest bay the picture allows plus a quarter
    column).  A point of the band is the picture's point a whole number of bays towards the corner, same height (a
    translation in 1 / u, the rows scaled about the horizon), taken from the mullion's far edge (a leaning line,
    `IM_WM`, `IM_WS`) to the picture's last column: the mullion with its bolt, edge, dark side and foot, then the
    second pane, each with the picture's lean and width at the wall's perspective.  Where those texels end, the pane
    goes on (the picture's last column, up to 0.2 periods of it) and closes on the next mullion with the first
    pane's own end (0.26 periods before the mullion's edge: the rounded corners, the bolt's half over the pane),
    crossed over 0.08 periods and brought to the second pane's light (per channel, the mean of the columns 0-2 over
    the mean of the columns 27-30 at heights 30 to 60: about 1.35 left, 1.5 right; only between the pane's heights
    and not on the last 0.1 periods before the mullion).  The picture's own cut pane is closed the same way, so
    the join falls inside a pane, with pane on both sides of it on every row.  Bilinear, so no hard line anywhere;
    the casing over and under the panes comes with the same texels and meets the cornice and the rail at their
    heights.  The 16:9 strip holds the rest of the cut pane (4 to 7 columns), a mullion, a pane and the next
    mullion's face.
    Checked the same way (2026-11-17): 4:3 with the flag and the default 16:9 run byte-identical to the third
    version's build, both ends; 16:9 centre = 4:3; the 21:9 frame holds the 16:9 frame and its extension starts with
    the 16:9 columns; the game's strips = the standalone generator's at 16:9 and 21:9, both ends; twelve other
    rooms' 16:9 frames with `--ws-backdrop on` byte-identical (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4
    16:4); OpenGL (xvfb): the strips = the software ones; i386 = wasm2c whole frames (16:9 and 21:9, both ends); gcc
    x86-64 / gcc -m32 / clang the same strips; 0.02 s for the standalone generator, file output included.  Not
    checked on the device.
    Weak points now: the bay (2.28 periods) is a lower bound, not a measure (the picture shows one mullion per end
    and never the second pane's end), and it is not the wall's two periods, so the mullions drift against the
    balusters and the parapet's holes; the panes of the strip (1.2 periods) are wider than the first pane (0.94),
    as the picture's cut pane must be; every mullion and pane is the picture's one (the right end's two teal specks
    come back on each pane), 1.1 to 1.3 times larger than its source; the pane's last columns before a mullion
    repeat the picture's last column; the mullion's dark side keeps its width, though seen from nearer it would be
    up to 15 % narrower; the 16:9 frame ends inside the second mullion.  The third version's weak points about the
    post no longer apply; those about the rail, the cornice and the floor stand.
  - AREA09 s2 (the Haunted Mansion's grandfather clock room, 2026-11-17, `runtime/ws_backdrop_clock.inc`; off by
    default, preview with `--ws-backdrop-rooms 9:2`).  Not in the first scan (a scrolling picture: tools/ws_survey.py
    found a full black strip at each end of the room and at the spawn, which is the right end).  How it is drawn: one
    480 x 288 picture, CLUT (128, 511), rows 0-255 from pages (128, 0) / (256, 0), rows 256-287 from page (384, 0),
    four sprites moved by the camera 160 columns sideways and 64 rows up; clock, table, chairs, chandeliers, flames
    and the gem are objects.  Nothing is culled (`PORT_WSXTRA=200` draws the same frame): the picture ends, and the
    wide frame needs up to 53 more columns at each end.  Outside the table's layout, so it has its own grab and hook
    (`ck_take`, called from `port_ws_backdrop` on the 256 x 256 sprite of page 128, with `port_ws_backdrop_dy` for
    the rows; the `ROOMS` row only carries the room and the approval).  **What the ends are**: the room's side walls
    in perspective, not the back wall with its ornaments.  Measured: the picture's geometry is mirror-symmetric about
    column 239.5; all the side walls' mouldings meet at (239.5, 184.25) (five lines per side within 0.4 rows); in the
    wall's own space (1 / distance from the vanishing column, ray) the left wainscot's stiles are 0.000820 per column
    apart (columns 12 and 48, the next one 40 columns out; the same length as the back wall's panels for a focal
    length of about 380 columns); the vault meets each side wall along an ellipse in that space (apex at column
    24.5, fitted to 0.2 rows; the rib's other edge is the same curve at 0.923 of the distance, which shows the
    arch's nearer half 20 columns past the edge: it is symmetric); the floor's joints are 0.476 columns apart per row
    under the horizon.  The right wall is not the left one's mirror: a door with a lamp, a narrow panel before it, a
    long one after it cut 18 columns in, and no stile after the door.
    **The strips, first version** (2026-11-17): the left wall from the
    cornice to the floor was the wall itself one period deeper (`ck_deep`: the picture's texels through the
    perspective of the wall moved along its length, bilinear), the right wall's cornice and lunette the same way, and
    the right wall from the cornice down its last 6 columns' tone along the rays with a grain taken from the left
    panel through the same perspective.  The user's verdict: "se nota mucho el empalme".  Measured, per band, along
    the rays, the picture's first 10 columns against the strip's: no tone step to speak of (0 to 2 levels of 255),
    no moulding off its ray; what showed was the **texture**: the deeper wall is the picture enlarged 1.2 times in
    height and 1.43 to 1.54 in width (the derivative of the perspective map, not the 1.2 to 1.3 noted then), so the
    plaster's diagonal streaks, the wood's vertical ones and every moulding's edge were coarser and softer next to
    the picture's (detail left after a 3 x 3 mean, strip / picture, left / right wall: cornice 0.67 / 0.77, chair
    rail 0.78 / 0.54, skirting 0.84 / 0.65, lunettes 0.94 / 0.66, the left wall's plaster 0.62 to 0.88; the
    wainscot's column-to-column step 0.38 / 0.33); the frame line of the left wall's panel
    came out paler (the deeper wall shows it 38 columns further in, where it is paler); the lunettes were one flat
    CLUT colour next to the picture's speckle of three, 2 to 3 levels lighter.  **Second version** (same day, this
    entry's code): nothing that carries texture is enlarged.
    - *The rays' profile* (`ck_profile`, `ck_ray`): both walls from just over the cornice to the floor go on along
      their rays with the tone each ray has in the picture's first 8 columns (the right wall has no more before its
      panel's shadow and the door).  The columns cross a ray at different heights, so their texels are laid on a
      profile at quarter rows of the edge column (a tent of 0.75 row) and it is read by position: the cornice, the
      plaster's frame lines, the chair rail, the wainscot's inlay and the skirting leave the picture exactly where
      they are (by construction: no step, no kink; a ray fitted 0.4 rows off would be 0.09 rows off at the 16:9
      frame's edge) and as sharp as there, 1.0 to 1.22 times larger as the wall comes nearer.  Smoothed along the
      height only among bins within 6, then 3 levels (over 3, 8 and 20 rows), never across an edge: a ray's noise
      would be a line across the strip, a blotch of the plaster a band.  No tone correction is needed there (the
      profile is the join's tone); the wall darkens by 0.25 levels a column towards the left edge and the strip
      keeps the edge's tone (never darker).
    - *The plaster's grain, texel for texel* (`ck_grain`): a clean piece of the picture's plaster less its mean
      over 21 x 21 texels, laid in patches of 24 x 22 texels, each from its own place in the piece (an integer hash
      of the patch's place), cross-faded over 6 texels and scaled by the root of the weights (independent grains do
      not add up).  The walls': the left wall's panel (columns 1-62, rows 144-201), at 0.85 (its grain at the edge
      is weaker than its mean); used on the right wall too, not mirrored: in the picture both walls' streaks run the
      same way (lag-1 correlations down-left 0.80 / 0.82, down-right 0.71 / 0.72), and the right wall has only 12
      clean columns.  Only where the profile is even (no grain on a frame line).
    - *The wood's streaks* (`ck_streak`): cornice, chair rail, wainscot and skirting take the picture's texels on
      the same ray column by column (no enlargement across the streaks: a column is a column), less their mean over
      9 columns along the ray, from columns 4-35 (cornice: each side's own; rail and skirting: the left wall's) or
      24-41 (the wainscot's field between the left wall's two stiles); the cornice's at full strength, the others
      at 0.5 to 0.63, and only where the profile is even.
    - *The left wainscot's stiles* stay the deeper wall's (`ck_deep`, where its source is the picture's columns
      9.5-22.5: the stile and the ends of both panels' inlay), so the cut panel is closed at the measured period and
      phase and the next one starts; the right wainscot's panel runs on.
    - *The lunettes*: the deeper wall's tones, their mean over 7 x 7 texels, plus each side's own lunette grain
      (42 x 36 texels between the wall arch and the cornice) at 0.7, and the tone at the join per row (the picture's
      first 4 columns carried on by 3/4 of their step from the next 4, 3 levels at most, less the strip's first two
      columns; over 9 rows; halved every 32 columns).
    - Unchanged: the wall arch along its ellipse, the rib, the ceiling (the picture's own 72 columns further in),
      the floor (the same row whole tiles further in), and the per-ray tone correction wherever the deeper wall is
      still used.  Every colour is the nearest of the CLUT's; nothing is mirrored; no object is duplicated.
    **After**, the same measures (strip / picture, left / right): cornice 0.88 / 0.91, chair rail 0.88 / 0.73,
    skirting 0.80 / 0.84, lunettes 1.14 / 0.77, the left wall's plaster 0.77 (the 10 rows over the frame line) to
    1.09, the wainscot's step 0.49 / 0.50 (the right wall's plaster cannot be measured that way: the picture's
    first columns there hold its panel's shadow); in clean rectangles next to the join the texel detail (texel less
    its 4 neighbours' mean) is 1.94 (left strip) and 2.21 (right) for the picture's 2.16 on the walls, where it was
    1.64 and 2.55, and 1.79 / 1.30 for 1.34 / 1.14 in the lunettes, where it was 1.01 / 1.02 (the left one's excess
    is the CLUT: its tone sits between two colours); mean tone within 2 levels in every band on both sides (4 in
    the wainscot, where the measured columns of the picture hold the dark end of its inlay); at four times the
    contrast the wall and lunette joins cannot be placed by eye.
    **Third version, the right join only** (same day; the user boxed the right wall just past the door at 16:9: plaster,
    chair rail and wainscot).  Measured there along the rays, the picture's last 8 columns against the strip's first
    8, at 2x, 4x and 8x: every line stays on its ray (rail top, the shadow under it, both inlay lines, the groove, the
    skirting's highlight and the wall's foot within 0.1 rows across the join, no kink, no step) and the plaster's and
    the wood's tone are within 5 levels; what showed was **colour lost on the thin lines**, so the panel's frame
    looked as if it ended at the join: the wainscot's lower inlay line went from orange (150, 78, 24) to brown
    (134, 76, 46) and read as cut, the upper one kept only its top half (0.4 rows higher, 12 levels duller), the
    rail's top highlight went from (213, 163, 131) to (192, 162, 142) (a notch in the rail at the join), and the
    dark line at the wall's foot took the skirting's brown (16 levels).  The cause: `ck_profile` smooths the rays'
    profile among bins of the same *luma* within 4 and 10 rows, and the inlay's orange has the luma of the
    skirting's shoulder 4 rows below it, the rail's highlight that of the plaster, the foot's grey that of the
    skirting's shade.  The fix (right side only; the left strip is byte-identical): a bin is also left out when its
    red-less-blue differs by more than twice the luma threshold, and the panel's inlay lines (profile's red less
    blue over 96, between the rail and the skirting) take the speckle of the picture's own texels on that ray, one
    of its last 8 columns per strip column less the profile, so the lines go on dotted as they are in the picture
    instead of as a solid stroke.  After (means over 8 columns): lower inlay (139, 72, 22) for the picture's (148, 76,
    21), upper (151, 79, 24) for (151, 78, 22), rail top (204, 158, 126) for (205, 158, 127), foot within 6;
    the right wall reads as one panel running on.  Checked as below (4:3, default flags, the 12 other rooms, the
    left end and the left strip identical to the build before; 21:9 holds 16:9; strips = the standalone generator
    in software and OpenGL; i386 = wasm2c).  Not changed: the left strip has the same loss on its cut panel's upper
    inlay line ((142, 74, 17) to (127, 70, 40)), left as it is on the user's word.
    **Fourth version, the right join's real fault** (same day; the user on the third: "De hecho no lo has corregido,
    está igual").  The third version's "within 0.1 rows" was measured between the strip and the *picture*, and the
    frame does not show the picture there.  `PORT_PRIMLOG`: on every frame the game draws a quad of 32 x 128 pixels
    over the picture's columns 448-479, rows 160-287 (texture page (256, 0), texels 224-255 x 0-127: a copy of the
    wall past the door, cut out along the wall's foot, in front of Tombi), and its texture coordinates span 31 x 127
    texels over 32 x 128 pixels, so the rasteriser shows in its right half the picture's column before and in its
    lower half the row above: from row 225 (frame row 177, just over the chair rail's top) the frame has row 224
    twice and then every row one lower, from column 465 every column one further out; the picture's column 479 is
    never seen.  The strip went on from the picture underneath, so at the join every line under the rail stepped by
    one row less its slope: measured by registration (each column laid on the template of the picture's last 14
    columns along the ray, 1/16 row steps), rail top -0.80 rows, the shadow under it -0.70, upper / lower inlay
    -0.70 / -0.64, groove -0.61, skirting highlight -0.67, wall foot -0.41; cornice 0.00 / +0.02 (over the copy),
    and the left end, which has no such copy at its edge, +0.09 at most.  The fix (`ck_wall`): the right strip goes
    on from what is seen: under the ray through row 224 at the edge, its wall is the model's one row up and one
    column back (its first column is the picture's last, which the frame never shows), down to the foot's ray,
    where the copy is cut; under that the wall's foot and the floor in their place, as in the frame (the copy's
    cut leaves the foot's lower edge a hard stair; the strip's is now the same).  After: rail top +0.12, shadow
    +0.08, inlays +0.03 / +0.05, groove -0.02, skirting highlight -0.03, wall foot +0.09, each under the
    picture's own column-to-column change (0.12 to 0.38); luma along frame row 179: 110 118 123 137 | 140 149 156
    167 178 (was | 112 112 123 128 137).  Two more things, both ends: the rays' profile spreads each texel over
    half a row each way instead of 0.75 (the wall foot's dark line is the picture's (24, 8, 0) again, it was
    (41, 16, 8)), and the third version's hue gate and inlay speckle are on for the left wall too (its upper inlay
    line (145, 77, 22) for the picture's (146, 79, 19), was (133, 73, 39); the foot's grey no longer takes the
    skirting's brown: 20 levels of blue).  The OpenGL renderer maps the copy otherwise (one row lower from frame
    row 116 instead of 177: plaster only), the same from the rail down, and the join measures the same there
    (0.09 rows at most).  Weak points: the strip depends on the game drawing that copy (it did on all 1600 logged
    frames, walking the room's length, and until the picture's edge leaves the 16:9 frame); should the game ever
    leave it out, the right join would step by a row again; the camera-up case was not run.
    Checked (2026-11-17, headless): 16:9 at both ends; the game's strips = the generator's run on its own over the
    dumped picture (`PORT_WS_BACKDROP_DUMP`; 0 texels, software and OpenGL under xvfb, both
    ends); the 21:9 frames hold the 16:9 ones (0 texels; the 32:9 strips hold
    the 21:9 ones); 4:3 identical to the build before; with the default flags the room's 16:9 frames are identical
    to the build before; the other rooms' 16:9 frames with `--ws-backdrop on` identical to the build before (2:5
    2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4); i386 = wasm2c whole frames (4:3, 16:9 and 21:9 at both
    ends); made in about 50 ms at 16:9 and 21:9, 85 ms at 32:9 (most of it the two 21 x 21 means).  The fourth
    version, the same list again: 4:3 and the default flags' 16:9 identical to the build before at both ends (0
    texels), the 16:9 frames differ only in the strips' columns, the 21:9 frames hold the 16:9 ones and those the
    4:3 one, the 12 other rooms identical, the game's strips = the standalone generator's (also built for 64 bits),
    i386 = wasm2c whole frames (4:3, 16:9, 21:9, both ends), the OpenGL frames' strips = the software ones, the
    generator's time unchanged; the registration above at both ends, software and OpenGL.  Not checked in
    the game with the camera up (the lunettes and the arch were only looked at in the standalone picture), and
    `tools/ws_seam.py` still does not apply (it compares rows, which the sloped mouldings cross).  Weak points: the
    wainscot's wood is the strips' least like the picture (column-to-column step half the picture's at both
    joins: the streaks are damped on purpose, at full strength they read as corduroy; its source
    is 18 columns, so the pattern repeats every 18); the left wainscot's stiles are still the enlarged picture
    (softer at 8x); the mouldings' edges are the picture's edge profile up to 1.22 times larger at 16:9 (more on
    wider screens: the wall really is nearer, but a renderer would have drawn it as sharp); the plaster's large
    blotches (over 20 texels) do not go on, the strip's wall is evenly lit along each ray; the right wall's panel
    and wainscot run on to the frame's edge without a stile (that wall shows no period to measure: the dark
    column 12-15 columns in is its panel's own frame, not a stile); the grain patches are drawn from a 62 x 58
    piece, so a trained eye could find a patch twice on a 32:9 screen; where the left wall's big panel and both
    arches end is not in the picture: at 16:9 they run on, wider than that the arch comes down on the cornice 96
    columns out and the ceiling follows it down (a choice); the rib is drawn at the edge's thickness; not seen on
    the device.
  - AREA02 s2 (the Underground Prison, 2026-11-17, `gen_up` in `runtime/ws_backdrop_prison.inc`; off by default,
    preview with `--ws-backdrop-rooms 2:2`).  The room has two states and one picture.  X002
    `updateLightsOutDarkness` (layer type handler 0x801194AC) reads event 0xB3 "Where'd the Lights Go?" (`GCD.bce57`,
    0x8009CE57): while the event is open (1..3; entering the room from the debug select opens it, the dwarf calls from
    the cage) it holds `GAME.fadeScreenControl` 0x10 / amount 0xC0, which the game draws as one subtractive 320 x 256
    rectangle (C0 C0 C0) over the finished frame, bubbles excepted: every texel loses 24 of its 31 levels, so only the
    wall's lightest texels round the cage and the candle are left (the "vignette").  Once the event is done (0xFF) the
    rectangle is gone and the room is lit (the dwarf is out of the cage).  Picture, CLUT and VRAM pages are the same
    in both states (compared: only the frame buffers differ).  Recipe for the lit room, headless:
    `--skip-movies --poke 900:1F8001B4:1 --poke 1200:8009CE57:FF:1 --poke 1250:8009C960:2:2 --poke 1250:8009C962:2:2
    --pad-script 1000:start,1300:circle:3` (without the poke at 1200: the dark room).  The camera is fixed.
    At 16:9 the dark room's sides were black next to an all but black picture (fine); the lit room showed two black
    strips next to a lit rock wall.  The picture: one 320 x 224 picture drawn as the usual two sprites (page (128, 0),
    page (256, 0) u 0-63) at frame row 16, the cage's bars a quad over it inside the 4:3 columns.  A rock wall with
    the cage's niche (x 78-246, rows 70-190), a candle in a small niche right of it (flame (260, 106)), the ceiling in
    shade, the sandy floor.  Both edges are rock.  What the left edge cuts: a ledge (a lit band rows 64-73 over a
    dark line rows 74-75, level from x 0 to 62) and a dark rock face (rows 119-170, its outline from (0, 119) down to
    the right, one row per column at the edge, two further in); the right edge cuts nothing with a shape.
    The strips:
    - the rock: `rq_quilt` on the texels over their light (the luminance averaged over 17 x 17, cage and candle out),
      three bands per side (ceiling 0-62 and floor from windows near their own rows, the wall from any wall row
      22-172), blocks of 12 columns; never copied: the cage, the candle, the left cracks (x 21-62), the right X-shaped
      crack and the boulder under it (x 266-298), the dark face (they came back as rows of chevrons in the first try),
      and texels in too dark a light (the ceiling's shade lit 5 times over showed its 5-bit steps as flat pale-green
      patches: `UP_LM`); texels more than 1.13 times their light eased (to 1.44) so a bright light makes no flat white;
    - the right strip's light: the edge columns' light per row, falling off as the candle's light, S^2 / (S^2 + r^2),
      S 60, over an ambient 0.4 (fits the picture: about -25 % over its last 36 columns on the candle's row, and the
      left edge's level, 260 columns away); the first try's flat falloff left a second bright zone at 21:9;
    - the left strip, third version (the user on the second: "you could have done the left part better instead of
      only continuing what was there"; the first two ran the edge's rows on: a ruler-straight ledge line, level
      strata and a plain dark slab over the whole strip).  It is drawn as more of the cave's wall: blocks of 20 x 37
      from the whole wall (the thin cracks over the cage among them; never the cracks next to the strip, the right
      edge's X-shaped crack or the boulder: an X came back at once as a copy one knows again), lit with the wall's
      smooth light (17 x 17 at the edge, behind the dark face from the wall over it to the floor), the candle's
      falloff and a soft mottle (value noise, at most 12 %).  The edge's own rows (the mean of its 21 columns per
      row: the lit ledge, the floor's line; read up to 2 rows off, value noise, so they do not run level) hold at the
      join and hand over to that light within 32 columns;
    - what the left edge cuts ends inside the strip.  The ledge's line: in the picture it is level (row 75 for x 0-25,
      rows 74-75 for x 35-61, broken by the cracks at x 26-34, fading over x 58-69); the strip's columns take the
      line texels of picture columns 22..0 in their order, each as what it is of the rock over and under it, full for
      9 columns and gone by column 23 (`up_line`).  The dark face: its outline goes on up to the left (row 119 at
      the edge, one row per column, easing to level at row 109 by column 20, +- 1.5 rows of noise, 1/16-row
      coverage); it is filled with rock quilted from the face's own texels (6 x 8 blocks from its even lower part,
      rows 142-170, over their 7 x 7 light, 3/4 of the grain: the whole face's blotches came out as camouflage), lit
      with the face's light, the two rows under the outline darker as in the picture; it dissolves into the wall
      between columns 14 and 46.  No far outline: a rounded end (first version), a mound closed down to the wall's
      foot and a long wedge (second) all read as a dark opening in the wall at 21:9;
    - contrast per row matched to the picture's 32 edge columns (x 0.8 .. 1.5, about each texel's 9 x 9 mean), the
      join as in `gen_rw` (the first 8 columns' mean onto the picture's last 8, the first column onto the last one).
    The dark state with the strips on: the rectangle is widened with the frame like every full-screen fade, so the
    left strip is black and the right one keeps 269 dim texels (at most 33 of 255) where the candle's glow at the
    picture's edge goes on.  Measured: the face's outline across the join, first dark row per column: strip 116,
    117, 118 | picture 119, 120, 121 (no step); the ledge's line rows 74-75 on both sides.  ws_seam (bands 0-62 /
    62-100 / 100-140 / 140-172 / 172-224): every join step within the picture's own (>= 88 % of the rows); the "tone"
    checks of the right bands fail by design (the strip's 16 columns go on with the falloff: 180, 148 | 143, 136, 126
    per 8 columns on rows 100-140), the left ones (tone, contrast) where the face is.  0.2 s per room entry at
    16:9 (0.3 s at 21:9).  Checked (headless): 4:3 identical with the room on; default flags identical at 16:9 (lit
    and dark); the 21:9 frame holds the 16:9 one; the other rooms' frames identical to the build before with
    `--ws-backdrop on` (2:5 2:1 5:1 5:3 19:1 11:2 9:5 9:3 9:4 17:3 17:4 16:4, and 2:3); the OpenGL renderer's strips
    identical to the software one's (xvfb; lit and dark); i386 = wasm2c (the 16:9 lit and dark frames and the 21:9 lit
    one identical).  Not seen on the device.
    The right strip is byte-identical in the three versions.
    Weak points: the lit ledge ends rather squarely about 19 columns out (it reads as a shelf's end); the dark face
    has no far outline, it is a shaded bulge that dissolves; the left strip's wall comes mostly from the lit wall
    over the cage, so its grain is a little more streaked than the rock at the edge; a small flat patch (8 x 5, one
    palette colour) in the right strip at rows 144-149.
- **Sub-screens** (Select screens Objetos / Eventos / Estado / Mapa, memory card, options, button config, screen
  adjust).  The Select screens (`subScreenDrawTabs`, D0SPSUB / D0SPSUB3, `#ifdef PORT2`) call `port_ws_layout(left cut,
  right cut, below)` each frame; while it is set, `shims/gpu.c` spreads the textured primitives of the frame
  (`ws_layout_place`): pieces left of frame column 0x50 (the stone column, leaf buttons, first tab) move to the wide
  left edge, frame-chrome pieces right of 0x11A (the wooden bar's right end) to the wide right edge, and a chrome piece
  (a textured quad, i.e. the wooden bars, or a sprite with the stone CLUT 0x7812) that crosses a cut is repeated outwards
  over the strip it opened, clipped to that strip, so the bars and stone walls run the full width, tiled from the
  game's own pieces; everything else stays put and the pink content area just gets wider.  Below the bar (frame
  line 0x30) the map is left alone (its 3D view already fills the wide plane), and the status page widens its boxes
  (CLUT 0x79D2): left corners and edges to the wide left edge, right ones to the right edge, the middles tiled over the
  strips; its content moves half a strip towards its side (so it stays centred in the two upper boxes) and, in the
  full-width boxes from line 144 down, a whole strip left (left-aligned text keeps its margin).  Checked on the
  software and OpenGL renderers at 16:9 and 21:9.  The memory card logo
  wallpaper (`memCardDrawBackground`) and the options checkerboard (`optionsDrawFrame`, also button config and screen
  adjust) are drawn again a screen to each side (the drawing area clips them).
- **Spanish improved translation labels** (`runtime/subscreen_es.c`, hooked on every VRAM upload in `gpu.c`): with
  `--lang 5` (Spanish graphics on: not with `--no-gfx-es`) and a MAIN5.EXE whose pause list holds "Objetos"
  (es_mejorada: a `--text-patch` in memory or, as the PC launcher does it, written into data/; the check used to read
  only the in-memory patch, so the launcher's Select and Triangle screens kept "Elmto."), the sub-screen texture's
  "Elmto." tab and "Usar elmto" leaf become "Objetos" / "Usar objeto", composed in VRAM from the original artist's
  letters only, cut at run time from the pages of the other languages on the same disc (SYSTEM/A<n>0301.000, n =
  --lang + 1): the tab's O b j e from the Swedish "Objekt", t o from "Elmto.", s from "Estado"; the leaf's b j from
  the Swedish "Obj", e from "ordenar", t o from "elmto".  A letter carries its shaded edge (the texels near it that
  differ from the plank / leaf behind the text, a picture recovered from the languages with no letter there); the old
  text gives way to that picture, the new word keeps the original steps between letters that were neighbours and sits
  on the old baseline, centred.  The glyph table (both fonts, every letter of the five PAL languages, coordinates only)
  is `tools/subscreen_glyphs.json`, generated with `tools/subscreen_glyphs.py` (also `--atlas`: a PNG of every glyph
  cut from your disc, for inspection) into `runtime/subscreen_glyphs.h`; the texture and each source label are
  recognised by an FNV hash of its rect (any other data is left alone).  "Inventario" was not used: it does not fit the 64-px tab nor the leaf.
      Inside that arc the fill is now (the user's call, 2026-11-15) simply the sphere's tone right at the cut: picture
      columns 0-2 of the same row (from row 214 down), no gradient; the outline blend and the contact shade stay.

  **Free text in those fonts (2026-11-04).** `--subscreen-labels item=..,event=..,status=..,exit=..,map=..,use=..|..,view=..,sort=..`
  rewrites any of the eight labels (the five tabs, the three leaf buttons; `|` breaks the leaf's two lines) with
  `--lang 5`, UTF-8. The glyph table now takes letters from all nine language pages (38 tab letters, 30 leaf
  letters), and the alphabet is completed by our own hand-drawn letters in the same style
  (`tools/subscreen_extra_glyphs.py`: tab D G J L N P R T U X Y Z h q z, leaf C D F H I J K L M N P Q R W X Y Z f p
  q x y z; ours, not the disc's, so they can live in the repo), the tab ones painted with the shaded edge the disc's
  letters carry (the modal edge texel index of the disc letters: `sub_edge[]` in the generated header), the leaf
  ones plain white like the disc's. á é í ó ú ñ
  and their capitals are the base letter plus an acute / tilde mark above it (the dot of i / j dropped). Neighbours
  of one source word keep their original step; other pairs step by the ink width plus one. A letter no font has
  leaves every label as the disc writes it (logged). Without the option the item tab and the use leaf still follow
  the improved translation's "Objetos". `tools/subscreen_font.py --data data -o DIR` builds the same lettering as
  two TrueType fonts (Tombi Plank, Tombi Leaf; pixel outlines, ink only) on the owner's machine from their disc.
  Our letters also cover the digits, punctuation and the keyboard's symbols, the grave / diaeresis / cedilla marks
  (à è ì ò ù, ä ë ï ö ü, ç and capitals), and replace the disc's leaf U / u (turned 8 degrees left: `REPLACE`);
  marks above the leaf's u / U sit a few texels right (`MARK_SHIFT`). 130 characters per font.

**Pop-in check** (`--log-pop FILE`, `--sweep-x FRAME:STEP:X,X,...`, `tools/ws_popcheck.py`; research options,
`runtime/ws_poplog.c`): `--log-pop` writes, per frame, the screen-X / Y range of the primitives each object
(drawObject, layer 7) and each background block (drawAreaModelList) emitted; `--sweep-x` sets the player's X every
vblank, walking it through a list of positions (`=X` jumps), so a room scrolls end to end with the game running
(spawners, gravity, camera).  `ws_popcheck.py` lists what appeared or vanished inside the frame with at least 16
columns showing on its first / last frame (something scrolling in shows a sliver), tagged "strip" (reaches into the
side strips) or "4:3".  Run over the 52 scrolling side-view rooms the debug select enters (rooms of AREA00-04, 06, 09,
10, 14, 17 whose camera range is wider than a screen; top-down rooms and the tunnels are elsewhere), sweeping each
from its start to past both camera limits, 16:9, PC i386 and the wasm2c build (same counts): strip events (objects and
blocks; layer 7 is logged too but left out here: its 61 events are whole backdrop layers the game switches on / off at
once, the same at 4:3)

| area | sections swept | before | after | 4:3 events, widescreen off |
|---|---|---|---|---|
| AREA00 | 0-5 | 58 | 25 | 94 |
| AREA01 | 0-4 | 290 | 60 | 116 |
| AREA03 | 0-5 | 36 | 34 | 139 |
| AREA04 | 0-3, 5-7, 9, 13, 16 | 326 | 71 | 241 |
| AREA09 | 0-2 | 108 | 9 | 42 |
| AREA10 | 0-7 | 719 | 53 | 185 |
| AREA14 | 0-7 | 6 | 2 | 15 |
| AREA02 s4, AREA06 s0/s1, AREA17 s2 | | 0 | 0 | 0 |

Before, by source: AREA10 / AREA09 / AREA04 background blocks (hooks not widened: ~1000), AREA01 s2 rope chains
(isObjectInView: 228), AREA04 collectibles and other objects behind the screen plane (object windows one pad wide).
What is left: things that really appear / vanish in view (collected items, a layer-8 overlay of AREA04 that toggles as
a whole, AREA01 s2 / AREA10 s3 s7 blocks that the game selects by camera Y too, flickering in a row at the top edge,
the same at 4:3), blocks flickering every other frame at a thin polygon (AREA01 s0, AREA01 s2: a polygon seen edge
on, not a selection), and objects of room start / respawn frames.  The last column is the retail count of the same
metric inside the 4:3 picture (widescreen off): the PS1 game itself pops blocks and objects in near its edges, which
the wide frame now mostly hides.  Headless only; the device (AYN Thor) not checked.

**Pixel check (2026-11-14, second pass).**  `ws_popcheck.py` counts whole objects / blocks, so it cannot see a block
drawn in part (a polygon culled inside it, a sub-block selection).  Three checks that look at pixels instead:
- `tools/ws_popscan.py RUN`: every dumped frame against the previous dump, in 8x8 tiles; a tile no shift of the previous
  frame explains (camera step found first, then +-24 columns) is content that appeared, and the same backwards for
  content that vanished; frame edges, HUD rows and the boxes of the player and small objects (`--log-pop` now logs the
  player too) are left out.  Validated with a control run that puts the 4:3 culls back on a 16:9 frame
  (`PORT_WSXTRA=-53 PORT_WSBLK=-146`): AREA09 s0 at mid height 0 -> 312 strip events.  Animated scenery (flowers, the
  AREA04 fading wall, fast near layers) gives false events: look at its `--png` overlays.
- A reference run: research environment variables `PORT_WSXTRA=N` (every patched cull keeps N more columns,
  port_prelude.h `PORT_WSX`) and `PORT_WSBLK=N` (the block hooks' extra runs move N units further,
  `port_ws_area_model_link`), drawing only, so the game runs the same: with N large the frame shows everything the
  culls / block selection could still leave out, and every pixel that differs from the normal run is a miss.
- The 4:3 run of the same input: the middle 320 columns of the 16:9 frame against it.
Research options added for this: `--sweep-fly DY` (with `--sweep-x`: the player flies at a fixed height, DY units from
the sweep's start, as the debug menu's fly does, so a room is crossed at a steady speed at mid height in both
directions), `--dump-from N` (no frame dumps before vblank N), `PORT_PRIMLOG=F0:F1:FILE` (every primitive of those
vblanks: kind, texture page, CLUT, UV box and screen box, for finding which one went missing).
Results, 16:9, the 49 scrolling rooms of the sweep list (DOOR_ROOMS and top-down rooms out), flying start -> right end
-> left end at 30 and 110 units above the start: the reference run (`PORT_WSXTRA=300 PORT_WSBLK=600`) draws nothing in
the frame that the normal run misses (AREA01 s0-s2 and AREA10 s0/s3/s4 show a few hundred pixels over a whole sweep;
the ones looked at are the reference's own artefact: its far-off-screen polygons, not a missing piece); the middle 320
columns equal the 4:3 frame (HUD apart); i386 and wasm2c frames equal; the OpenGL renderer and `--fps 60` presents
give the same pixel-check result in the AREA09 s0 climb.  AREA09 s0 in particular (the room of the report): walking
sweep both ways, fly at 30 / 40 / 110 / 150 / 260 above the start, the climb at the start, i386 and wasm2c: no event
in the strips.  The straight vertical edges seen in that room are the rock blocks' and bush cards' own edges, the same
in the 4:3 picture.  What the pixel check still flags are the game's own switches, the same at 4:3: AREA03's cloud
quads (page 0x29) recycled five at a time, small pickups appearing.  Headless only; the device not checked.

Launcher: Play tab, "Imagen" 16:9 / 21:9 / 32:9.  Remaining: some far backdrop layers still end near the 4:3 edges (sky
colour in the top corners in AREA00), and any screen-space cull not matching the patterns above is untouched.

**NOW LOADING's packets (2026-12-23).** The loading screen and the debug text write their packets in a list of their own,
`D_800A2528`, 0x780 bytes a frame buffer; the sound driver's variables follow it (`BGM_SEQ_ID` is its first byte past the
end). 7 columns of pig tiles, drawn twice in the screen's first frame, just fit; the extra columns of the wide frame did
not and ran over them. 32:9 did it in every loading; 16:9 when leaving a top-down map, whose cull margin is wider. With
`BGM_SEQ_ID` lost the area's song is never closed: it plays on over the next area's sounds (noise) and doubles the
song on the way back. The side columns now have packets of their own (`port_loading_prim`, `port2/shims/gpu.c`). Anything
else drawn on that screen must keep to the 0x780 bytes. To check: `--dump-ram` after a few area changes, `BGM_SEQ_ID`
(PAL 0x800A3428) must be 0 or -1.

### Scenery past the 4:3 frame

`runtime/ws_fill.c` + the table `ws_fill.inc` (2026-12-24, from the user's screenshots).  The holly of the Forest of All
Beginnings (type 0x24) and the balloon canopies of the Forest of 100 Flowers (type 0x19) are scenery objects that stop
where the 4:3 camera stops.  Each table entry is one more of them (sections, palette, flip, turn, scale, place, order),
drawn after the game's own (`drawCategory3Objects`) by the game's drawer from a copy of a live object of that kind: no
object is allocated and no state changes.  WIDE entries show in any wide frame, ZOOM ones only with `--zoom-out`.

- Forest: hut entrance (0:2), right end: 30 holly leaves behind the last bush (sky showed there; WIDE, so 40 columns of
  sky at plain 16:9 are gone too).
- Forest of 100 Flowers, right entrance (1:1) and Wobbly Wharf (1:2), purified ones too (the game runs area 7 as 1):
  the big canopy sheets (subtype 7) end in a straight cut at the top; round clumps (subtype 6) go over it (ZOOM).  The
  wharf has no live subtype 6: its animation entry is the one before subtype 7's.  In rooms seen from the side
  (SPAD 0x1C8) the frame runs along z.
- Purified right entrance: seven flat grey quads of its model (colour CCCCCC) over the trees, above the 4:3 frame, are not
  drawn with the zoom on (`zoom_drop_flat`, shims/gpu.c).
- Evil Pig area 5 (14:4): its sky strip (one 512-column sprite) repeats at the sides, and with the zoom the clear colour
  takes the strip's first row's colour.  Its far balloon wall ended above the ground's falling edge at both ends of the
  room, and short of the sides at 32:9: it goes on down in its own brown and gets one more column (`evil5_wall`,
  shims/gpu.c).
- Second round (2026-12-25, the user: "a big piece is missing at the right in 100 Flowers", "keep looking for things to
  fix"): both ends of the 3D rooms looked at with the zoom on at 32:9.
  - 100 Flowers right entrance, right end: canopies over the rock with the cave door (WIDE and ZOOM), and the straw
    front under the platform goes on down (`PROPS`, ws_edge.c; it ended in mid-air).
  - 100 Flowers, main room: round clumps behind the canopies' flat tops; one quad of a tree crown whose four texture
    coordinates are the same texel (a flat pink patch over the hut) gets its neighbours' texture (`canopy_quad`,
    shims/gpu.c).
  - Stormy Mountain (3:0, 3:4): the cliff under the slope ended above the frame's bottom and the sky showed: its lowest
    polygons stand again further down (`PROPS`; `ROOMS` flag `whole`: the copies are listed all along the room).
  - Lava Caves (3:2): the wall of flames goes on to the right (type 0x39 in the table).
  - Haunted Mansion, west side (4:1, 12:1): a light blue square under the pier (the end of the water's model) is drawn as
    shaded wall (`inlet_quad`, shims/gpu.c).
  - Haunted Mansion's 3D rooms: a black band over the wall when the camera goes up; the wall goes on for two rows of
    facets over the model's top (`build_top`, runtime/ws_room3d.c; only with the zoom on).
  - Trick Room (4:13, 12:13), 32:9: a black strip at the top left, between the front wall's bottom edge and the back
    wall's top, once the camera goes down: the underside between the two goes on past the model's end (`build_side`,
    runtime/ws_room3d.c; with or without the zoom).
  - 100 Flowers, main room (1:0, 7:0), 32:9: sky showed at the left end of the dark forest far behind (its second panel
    stands once more before the first: `ROOMS` / `PROPS`; `ROOMS` field `from`: only once the camera is so far in that
    the first trees hide the copy's own end) and between its flat top and the canopies (round clumps, ZOOM).
  - The Phoenix's tower (3:3): the wall at the left end ended in a straight cut (21:9 and wider); it goes on (`ROOMS` field
    `line`, ws_edge.c: only the edges at that x are carried on, level).
  - The Evil Pig's tree stump cave (14:1): black at both sides at 32:9; it is in ws_pigs.c's table now.
  - 3:2, 3:3, 4:1, 12:1, 14:1 and the 100 Flowers canopies marked WIDE also change without `--zoom-out`, in wide frames only.
- Fourth pass (2026-12-25, the user: "one more pass in case something is left"): every 3D room swept again end to end at
  32:9, zoom on, two camera heights.  All but the last are `PROPS` / `ROOMS` entries of ws_edge.c (copies of the room's own
  polygons), so they show in wide frames without the zoom too.
  - Masakari River (10:1, 10:5), right end: the cliff right of the waterfall ended in a slant; it goes on.
  - Masakari Jungle (10:0, 10:4), start: the far trees hung over the sky; ground, undergrowth and trunks stand before the
    start too.
  - Stormy Mountain 2 (3:1, 3:5): two slots of sky as high as the frame between the far walls, and the front cliff that
    ended in steps in mid-air.
  - Wobbly Wharf (1:2, 7:2), far end: the blossom ended in a straight cut, because the GTE drops polygons nearer than
    H / 2; its last card stands once more, turned to face the camera (`tz` -256: a copy turned the other way is culled).
  - Evil Pig rooms (ws_pigs.c): the sides were made for the rows the camera shows without the zoom and stopped short
    above; the camera range now has the zoom's rows added.  An upright cut edge may lean up to 5 units (the right pillar of
    the blue cave, 14:2, had a dark gap beside it at the top, without the zoom too).
  - Evil Pig rooms again (the user: "the two at the bottom look odd at the left, a pattern repeated without sense"): in
    the rock, blue, lava and haunted mansion caves (14:0, 14:2, 14:3, 14:6) the facets repeated one strip of texture.
    There the sides are now closed with solid rock (`ROOMS` field `wall`, `WALLS`, `build_wall`, ws_pigs.c): a grid in
    the rock's own texture at the room's own scale, each row starting on the model's surface where a plane at the 4:3
    edge (up to 50 columns past it) cuts it, same depth and colour, with a relief of boulders and an uneven light, and
    turned back along that plane to the far backdrop (what a camera further in sees).  The grey cave gets a pile of
    faceted boulders in front (`build_pile`).  The game culls a quad by its first triangle, so a facet
    that is folded or turns over between two camera positions is laid as two triangles (`wall_quad`).  Under the lava
    cave's and the mansion's floors, whose ragged edge shows black in the frame's last rows, lies a strip of the same rock.
    The model handed to the drawer is a copy trimmed at the plane
    (`trim_model`; only polygons a 4:3 frame cannot show), its untextured kinds copied as they are (the lava cave's
    poles).  The mansion's far cloud rows stop short and get more tiles (`TILES`).  14:1 and 14:5 keep the facets.
    (A first version, the room's own mirror image, was rejected by the user: fill a side with what belongs there.)
  - Left as they are: the left end of Masakari River (the water falls off there by design), the river ends of 10:6, and
    the curved building against the sky in 0:5.

Checked, second round (software, headless): 21 scenes of these rooms + the first 12, zoom on, PAL and USA; the arm64 code on the PC =
i386 frame by frame; 4:3 without zoom equal to the build before in 13 rooms (started without `--widescreen`, which does
not take 4:3: with it the program only prints its usage); OpenGL at 1x looked at in 7 rooms, 32:9.
Not run: a device, the JP build.

Checked for the first round (software, headless, `--zoom-out 64`, 2026-12-24): the debug-select 3D rooms were flown through at two heights at
16:9 to find what was missing; then 12 scenes at 16:9 / 21:9 / 32:9 on the i386 builds, PAL and USA, and the arm64 code
on the PC = i386 frame by frame, PAL and USA.  Without `--zoom-out`: 4:3 and 16:9 frames equal to the build before,
except the holly at the hut entrance's right edge.  Not run: OpenGL, a device, the JP build.

### Joins of the turned sprites

`runtime/sprite_seams.c` (2026-12-25).  `drawObjectSpriteRotScaled` (the balloon canopies and other turned scenery) draws
a sprite of several parts and rounds each part's corners on its own.  Where two neighbours differ in length, their edges can miss each
other by less than a pixel: a few dots of sky at internal resolution 1, a hairline along the whole join at 5x.  Every
join that the next part does not cover by a full pixel gets a strip in the edge's own texels, drawn before the parts.
Joins that are covered get none: there the strip would show through the next part's transparent texels and make the
outline grow (an uncovered join may still add up to a pixel to an outline there).  The three hooks are rules of `port/fixes.txt`, PAL / JP and USA.

### Joins that do not close

`runtime/model_seams.c` (2026-12-25).  A crack one PS1 pixel wide in the trees of the Forest of 100 Flowers, drawn as a line
by a higher internal resolution.  Two causes in the room's own model:

- two polygons whose common edge is one to three units apart (4 pairs in 1:1);
- slivers that the model does have for such a join, but whose first triangle has no area: the game culls a quad by its
  first triangle, so they are never drawn (20 in 1:1, the tree beside the hut among them).

Both are laid again as triangles, both ways round, as one more block of the sector's draw list.  Built once per room;
`PORT_SEAMS_LOG=1` prints how many.  It covers the games whose rooms use the block list (areas 0-3, 7, 9, 10).

Rooms of those areas that have no model of their own list no block (the 100 Year Old Man's Hut, 0:3, a drawn picture).  `WMD_DATA` still
points at the last room's model there, at memory the new area has overwritten, so nothing may be read from it: with no
block listed `port_model_seams` returns at once.  Until v0.9.18a it read the table first, and entering the hut from the
Forest of 100 Flowers closed the game (2026-12-27).

Both run only in wide frames or with an internal resolution above 1: at 4:3 and 1 the picture is the original's.
Checked: 4:3 at 1 equal to the build before in 87 frames of 25 rooms; 20 rooms at 32:9 with the zoom, before and after;
a search for narrow gaps over a sweep of 1:1 (none left; the build before has them);
OpenGL at 5x in 1:0 and 1:1 (32:9 with the zoom; 1:1 at 4:3 too); the arm64 code on the PC = i386, PAL and USA, 40 frames each.  Not run: a device, the JP build.

### Zoom out: `--zoom-out ROWS[:BELOW]`

Added 2026-12-16 at the user's request (study: project files `vertical_extend/`).  ROWS more lines of picture above the
frame (BELOW under it, default 0; each at most 128), and the frame as many times wider (pad = round(((320 + 2 * pad) *
(rows + ROWS + BELOW) / rows - 320) / 2), rows 256 PAL / 224 NTSC, clamped to 1..267), so the same screen stays filled
and the camera looks further away.  The PC launcher ("Zoom out", Picture card: off, 1..4 = 16, 32, 48,
64 rows) and the Android launcher (Image page) pass it.  Off: every frame byte-identical (checked on five rooms at
4:3 and 16:9, 1900 frames each, against the build before).  Not with the 3DS renderer (its wide target is 1024 wide).

- `shims/gpu.c`: the wide plane takes the frame WSS = 128 rows higher (a buffer at y 256 sits at plane rows 128..383)
  and ROWS / BELOW more rows around it; the clip, the copy down, the host writes, the full-buffer fills, the frame
  readout, the presents (software and OpenGL) and the full-screen tiles / quads (fades) follow.  The 3D scene, the
  sprites and the room pictures simply draw there.
- Culls: the screen-Y tests of the same drawers as the widescreen X culls (`port/fixes.txt`, PORT_WSY / PORT_WSH in
  `port_prelude.h`; exactly the original test when off, signed or not).
- HUD: weapon, vitality and AP move up by ROWS, the lives counter down by BELOW (`drawHud`).
- Window: `runtime/sdl.c` makes the window ROWS + BELOW lines taller and `port_window_fit` keeps the 4:3 shape of
  the 256 (240) rows.  wasm2c: `port_zoom_top` / `port_zoom_bot` are bridge variables (`wasm/bridge_vars.h`).
- Rooms (`shims/gpu.c` `zoom_flat`, checked at the debug select's start point of the 77 rooms it loads, 2026-12-16):
  the user chose level 4 for the Village of All Beginnings and Forest of 100 Flowers rooms ("4 en todas"); in the
  rooms where the rows above show nothing of the room (the pre-rendered picture rooms, which the game letterboxes,
  the top-down maps, the Trick Room) the frame keeps its width and drops the rows, so the window shows bars and the
  picture keeps the other rooms' scale.  The plane's row shift (WSS) stays the same in every room.  Sheets: project
  files `vertical_extend/zoom_out/`.
- Top-down maps (2026-12-17; the user saw Baccus Village and the Dwarf Village "limited": they were in `zoom_flat`, so
  the zoom only added bars): AREA05 s0 / s2, AREA08 s0 / s2, AREA02 s0, AREA19 s0 / s2 now zoom out like the 3D rooms.
  The map picture is far taller than the frame (Baccus 608 rows), so `runtime/ws_topdown.c` `port_ws_overhead_map`
  draws the game's map window also moved kv = -2..2 window heights up / down (the batches are now (k, kv) pairs,
  marker id = slot * 32 + (kv + 2) * 5 + k + 2, 31 = put VRAM back), cut to the frame's rows [-top, rows + bot)
  (`port_ws_frame_rows`, shims/gpu.c).  At the picture's top / bottom edge the scene moves dy rows as it moves dx
  columns at the sides (`port_gte_dy` in the GTE's RTPS / RTPT screen Y, the map packets, a balloon that follows its
  speaker: `port_ws_balloon_dy`, fixes.txt `drawMessageBox`).  Checked headless, PAL, i386 software = arm64 code (28
  frames each, walking to the edges, of 5:0, 2:0, 8:0, 19:2, and 5:0 at `--zoom-out 64:64`, where dy reaches 25 at
  the bottom edge): no black rows, no seam row; at 4:3, 21:9 and 32:9 on i386.  Without `--zoom-out` the frames are
  byte-identical to before (5:0 at 4:3 and 16:9, 2:0 at 16:9, 17 frames each).  Not run: OpenGL, USA, a device; the
  map's top edge was not reached by the walk (the dy logic there is the bottom's mirrored).
- Objects and model blocks above and below the 4:3 frame (2026-12-24; the user: "when I zoom out the zones should load
  more things"): the scene was drawn over the taller frame, but the game still chose what to draw by its own height.
  The Y windows of the object culls (`cullObjectToDrawList`, `ObjCullRegister`, `isObjectInView`, `isOnScreen`, the
  despawns, `cullObjectPerspective(Wide)`, `cullObjectWideWindow`; `port/fixes.txt`) take PORT_ZOB / PORT_ZOH
  (`port_prelude.h`: twice the rows below, twice both, as things far from the camera are smaller), and
  `port_ws_area_model_link` runs the areas' block choice again with the camera moved up and down.  Zero without the zoom.
- Scenery the rooms do not have there: "Scenery past the 4:3 frame" below.
- Only in play (2026-12-16, the user: the save screen, the inventory, the main menu and the movies showed the rows
  above as a flat pink band): `zoom_room` turns the rows off unless the main task (task 0) is in the game (+0x48 =
  1, 1) in an area mode (+0x4C 1, 2, 4, 5, 6 of `gameplayStateDispatcher`; 0 loading, 3 the menu screens, 7 / 8 the
  transitions are off) and no movie stream runs (`port_movie_streaming`, psyq.c).  `-v` logs each switch.  Checked
  headless (i386 and arm64 identical): Lava Caves 3:2 play, the save screen, a movie in the area, the title.
  Out of play the frame also goes back to the screen's own width (`port_zoom_base_pad`, the pad before `--zoom-out`
  widened it; the user: the menus' tiled backgrounds must not get black bars), so menus, title and movies are the
  same frames as without `--zoom-out`; `openMenuScreen` / `openMenuScreenEx` call `port_zoom_update` so a menu lays
  itself out at that width from its first frame.
- Picture rooms with the rows drawn (2026-12-16; the brief: project files
  `vertical_extend/zoom_out/prerendered_rooms_brief.md`; the user approves each room, which then leaves `zoom_flat`):
  - How: a room whose strips exist for every row of its picture hands the rows from the frame's first one
    (`port_zoom_top`) instead of rows 16-239; `shims/gpu.c` leaves out the game's letterbox bars (two near-black
    320 x 16 tiles over the frame's rows 0-15 and 240-255) where the strips laid this frame cover those rows; rows the
    picture itself does not have come from the generator as `port_ws_band` (320-column rows, `port_ws_band_dy` from
    the sprite's row, laid into the wide plane with the strips, before the picture's sprites).
  - Iron Castle entrance (17:1, `ic_take` / `ic_gen`, on since the user's "opción B"): the picture is drawn from frame
    row -144, so the 80 rows above are its own and the strips'.  Under it, IC_BX = 16 rows are drawn (the strips' and
    the picture's own columns): the grass' row colour carried on with the slope of its last 16 rows (`ic_gcol`), the
    strips' grain, each column starting at the tone of the picture's lit grass above it; the chains by their link
    periods as in the strips; the right chain's shadow = the picture's own two links of it, which grow 1.28 times a
    link about (184, 327) (fitted on rows 377-383 against the rows a link back): the shadow at a point below is the
    picture's at that point's 1 / 1.28 (`ic_shade`, the darkening of a grass texel against its row's lit grass, from a
    point past the picture's edge one more link back).  The same shadow replaces what the right strip had on rows
    372-383 without the option too (the edge texels' tone fading out: a dark streak along each row).
    `PORT_ZOOM_NO_BELOW=1` (research) keeps the bar below.  i386 = arm64 code at 16:9, 32:9 and 4:3 (level 4);
    levels 1-3 and 21:9 looked at on i386.  Not run: USA, OpenGL, a device.
  - Clock Tower entrance (16:4, `tw_take` / `tw_extend`, on since the user's OK of v2): TW_TX = 80 rows of sky over
    the roof for the top of the camera's pan (T up to 8): each texel one of the first row pairs', picked per 4 x 2
    block with up to 8 columns of jitter (its own column alone gave vertical streaks), not the roof tip's columns.
    While the camera pans, the letterbox's rows show the picture's own.  At the foot, TW_BX = 16 rows under the
    picture (`tw_foot_px`, from the picture and the finished strips, so the same at every ratio): the path = the
    picture's own 1.3 times larger about the point its edges meet at, (157, 617.5); the two bushes the picture's end
    cuts = their own columns from row 661 on, darkening to 0.55, the edges ragged; the grass = whole rows again moved
    sideways (rows 656-671 left of the bushes, 666-671 in the shadow right of them, 668-671 in the slivers by the
    path).  Rows picked at random per block made the grass busier than the picture's; row 664 is still partly lit.
    i386 = arm64 code at 16:9, 32:9, 4:3 and along the pan (21 frames, level 4).  Not run: USA, OpenGL, a device.
  - Mermaid's Singing Rock beach (6:1, `mm_take` / `mm1_top`, on since the user's OK, 2026-12-16): MM_TX = 80 rows over the 640-column picture and both extensions, MM_BX = 16 under them (the hook's second
    part: `port_ws_band_h2` rows at `port_ws_band_dy2`, after the first in the same buffer).  The sky = the frame's
    own top rows again, texel for texel (rows 0-29 back and forth, each row 10 columns further, so nothing is a
    mirror image over the join; columns of the arch skipped).  Taking the streaks less each row's mean and adding
    one tone gave lines across the whole frame (the CLUT's flat tones flip by rows).  The arch's top = a cubic from
    where the picture cuts its outline (column 499) to where the right extension closes it (16 rows over the
    picture's corner), the rock the picture's own moved along the strata (46 columns, 27 rows), lit towards the
    outline as the picture's is; the 5 rows next to the picture start as its first row carried up that slope (a
    plain translation showed the join).  The sand = rows 218-223 again, each some columns aside.
    i386 = arm64 code at 16:9, 32:9, 4:3, levels 1-4, walking the whole room (57 frames).  Not run: USA, OpenGL, a
    device.
  - Clock Tower bell room (16:5, `bt_zoom` / `btx_build` in ws_backdrop_belltower.inc, on since the user's OK,
    2026-12-16): BX_T = 80 rows over the picture and the strips, BX_B = 16 under them.  Over it,
    whatever stands goes on along its own lines, which meet at (160, -2200): a texel is the frame's own of a row
    below on that line, 49 rows at a time (four links of the chain, 12.25 rows each), the stone in the light it has
    at the top (its light round the place over the light round the source: without it every 49 rows showed a step);
    the sky = the top rows' own texels (the picture's gets lighter downwards); the lit faces' far edges as the
    generator draws them (`bt_far256`); the back pillars, which the bell's lip hides on those rows, from their
    texels under the bell (rows 90-111) between their edges' lines; the bell's body to the frame's top: half width
    62.5 columns at the top row, narrowing 0.26 a row and rounding into the shoulder from 52 rows up, its colour
    across the body's own (rows 0-5), its mottling those rows' texels (the lip's gave bands).  Under it, each row is
    the frame's own row as far over the last, each part kept between its outlines (the disc's ellipse,
    `bt_low256`, `bt_far256`); the shaded foot, a few columns wide above, from the picture's foot texels (rows
    188-199).  Texels along the lines to the horizon's middle point bent the feet's outlines at the join.
    i386 = arm64 code at 4:3, 16:9, 21:9, 32:9, levels 1-4 and walking (30 frames).  Not run: USA, OpenGL, a device.
  - Lake beach (9:1, `lk_take`, `ws_backdrop_lake.inc`): on since the user's OK, 2026-12-16.  The picture is 512 x 256 and the frame shows its rows 12-235, so the rows the zoom
    uncovers are mostly its own: 12 above (over them the sky's first row again, which is the clear colour's tone) and
    20 below; under the strips' last row the sea's rows back up, each 2 columns further (9 turned the glints into
    streaks) and with the picture's tone at the join, and at the cliff's end the
    rock and the sand 80 columns and 16 rows back along the foot's line.  The bars go wherever the room's strips
    are (`port_ws_bars_off`).  Without the option too: the left half's first 20 rows have no texels and showed the
    game's clear colour (99, 206, 247) beside the right half's sky (99, 206, 239), a lighter rectangle; on a wide
    frame those rows are now the right half's tone (`lk_band`), at every camera position.
  - Mansion clock room (9:2, `ck_take`, `ws_backdrop_clock.inc`): on since the user's OK, 2026-12-16.  The picture is 480 x 288 from the frame's row -48 with the camera down, so 16 rows are missing
    above at level 4 and 16 below.  Above (`ck_top_make`): the vault with the light each column has on rows 0-5 and
    the vault's own mottling (texels of its middle less the mean of 13 round each); past the wall arch's end (32:9)
    the cornice and the wall come up into those rows as the frame's own first rows seen from nearer the vanishing
    point.  Below (`ck_bot_make`): the floor's texel is the picture's on its own ray on rows 280-284 (the median of
    the five, moved whole tiles sideways), with the two cross joints the rows fall on (293.3, 302.4: the joints are
    even steps of 1 / rows under the horizon); the walls' feet along their rays, the left wainscot's panels one
    period deeper.  The chandeliers are objects whose chains start in mid air at the picture's row 17, hidden over
    the 4:3 frame: they are left as they are (a first version drew them on up to the frame's top; the user: "terminan
    donde terminan, en su eje; continuarlas queda cómicamente mal", 2026-12-16).  The strips' ceiling was the picture's 72 columns
    again and again, which showed as blocks in the rows the zoom uncovers at 32:9: from 40 columns out it is the
    tiles' mean over one period with the vault's mottling (`WS_GEN_VERSION` 22; the rows seen without the option do
    not change at 16:9 with the camera at the door).
    Both rooms: i386 = arm64 code, 248 frames (4:3, 16:9, 21:9, 32:9, levels 1-4, no option, walking the rooms).
    Not seen: the clock room with its camera up (it never rose in these runs), USA, OpenGL, a device.  The Lake
    beach's left strip at 32:9 ended in a hard cut once the camera leaves the cave end, with or without the option:
    not at the picture but 128 columns out, where the game draws the island's mosaic over the strip.  Now the strip's
    last 64 columns come to the island's edge (`lk_bridge`: rows from 100 down rise up to 3, so the horizons meet,
    and each row takes the difference between the island's last 4 columns and its own, means over 5 rows;
    `WS_GEN_VERSION` 23).
  - Iron Castle side halls (17:3, 17:4: one picture, `hl_zrows` / `hl_zoom`, in gen_hl's file; on since the user's
    choice of option B, 2026-12-16): nothing of the room is in VRAM past the picture's 224 rows, so HL_ZT = 80 rows over
    and HL_ZB = 16 under the picture and both strips are drawn while gen_hl's tables are set, and kept in the cache
    with the strips (`hl_xs`, `hl_xc`).  The gold ribs over the corner pilasters: their edges are arcs of one centre
    (side-local (-55.5, 22), radii 93.5 / 116 / 127, fitted on rows 0-30 of both sides), so they go on as those arcs
    to 45 degrees and straight from there, with the picture's own texels at the same radius.  Under the rib the side
    wall by its rectified rows: the strips' generator (`hl_tex`) where it has them, the cornice's top side from the
    picture's same wall row, the grey wall by the distance to the rib.  Over the rib the back wall: the window frames
    end one row over the picture, plain grey wall from there (option A, the fluted strips going on up as pilasters,
    is HL_ZPIL 1).  The floor: a homothety (0.8) about the joints' vanishing point (159.5, 155.5).  The game draws
    the hall's left sprite 256 rows high (32 rows of its page past the picture): gpu.c stops it where the room's rows
    under the picture start (`ws_band_clip`).  i386 = arm64 code on the frames compared; not run: USA, GL, a device.
  - Iron Castle engine room (17:5, `en_zoom` in ws_backdrop.c, made at run time from the finished strips and the
    picture; on, 2026-12-16): everything the top row cuts runs straight up, so a texel is its own column's, one of
    its first rows picked by a position hash among those within 10 of the column's median luminance (rows taken back
    and forth repeated the rivets and seams); the beams at the top right go on along their slope (1.117 columns a
    row); the floor is a homothety (0.8) about (160, 154.5), the two front pipes straight down.  gpu.c: the texels
    drawn again over the actors and the picture's patches follow the picture when rows are laid over it
    (`ws_ov_dy`).
  - Witch's hut (18:2, `kt_zoom`, at run time; on, 2026-12-16): the seven straight things the top row cuts go on
    along their measured slopes (`KT_B`: the A frame's beams, the rafters, the short rafters only inside the A), the
    cork wall and the sand are texels from the 13 x 6 around the column near the local median, the baskets' strings
    go straight up, the lit right wall keeps its arc; the A frame's feet go on under the picture (`KT_F`).
  - Lake Mansion stairs (9:4 rock wall, 9:5 brick wall; `rw_zrows` / `st_zrows` in ws_backdrop_rooms2.inc; on,
    2026-12-16).  A second quilter, `zq_quilt`: rq_quilt turned a quarter, block rows from the frame outwards over
    every frame column (the strips' too), each window matched to the frame's own rows (never written) and to the
    block on its left, cut along minimum-error paths; a window used among the last 32 costs more (a band is many
    blocks from few windows, and a few bland ones came back as a grid).  Around it the `zr_*` helpers: the light
    wanted at every place (over the picture its first row's, averaged over more columns the further up; a sconce's
    glow the top cuts taken out and put back round its flame; in the strips the generator's own `rw_want` /
    `st_want`), the wall quilted on its texels over their light and lit, its contrast and tone matched to the
    frame next to it (the strips' wall is softer than the picture's), the cut flame closed with the next sconce's
    texels (9:4: 49 columns / 30 rows on; 9:5: 62 left / 36 down), the stair laid by whole steps as in the strips
    (`rw_zstair`: two steps at least under the picture, one being 15 rows; `st_zstair`: four steps, (90, 55)).  Each
    side of the stair is quilted from its own wall (lit / in the stair's shadow); the stair's rows hide where the two
    meet.  The rows are made in the generator and kept in the cache with the strips (`hl_xs` / `hl_xc`, the hall's
    arrays; `hl_zoom` serves the three generators; `WS_GEN_VERSION` 26).  The game draws the stair again over the
    actors as two quads that run 8 rows of their page past the picture's last row (the letterbox hid them: a white
    scrap under the brick stair): gpu.c stops such a quad where the rows under the picture start
    (`port_ws_front_piece`).  9:5 without the zoom too: the marble stringer's copies showed a step of tone every 90
    columns; the 45 columns before each now cross over to the next copy (`st_xfade`).
  - The cave with the brick tower (11:2; `cv_zrows` in ws_backdrop_rooms2.inc; on, 2026-12-16).  The tower and the
    niches stand inside the picture: over it there is only the ceiling's rock and under it the mossy floor, so both
    are quilted with `zq_quilt` (the ceiling from the picture's rows 0-39, the floor from its rows 190 on left of
    column 200: right of it the floor is under the wall's shadow).  `gen_cv` has no light of its own, so
    `zr_framelight` measures one (the frame's luminance over 17 x 17, picture and strips; the rows over the frame
    take its first row's, averaged over more columns the further up).  The quilter's windows only meet the frame
    along a straight row, which showed as a 1-row line on this rough rock: `zr_lit` now also brings the rows' first
    one onto the frame's edge row (their difference over 5 columns, fading over 4 rows), for the stairs rooms too
    (`WS_GEN_VERSION` 27).
  - The Lake Mansion treasure hall (9:3; `th_zrows` in ws_backdrop_rooms2.inc; on, 2026-12-16).  A box room seen
    frontally, so everything along the depth (the side walls and their beams, the wall over the beams, the floor,
    the carpet's edges) maps onto itself under a homothety about the vanishing point `gen_th` measured: a row over
    or under the frame is the frame read nearer that point, at (x, y) the texel of vp + ((x, y) - vp) / s.  Over the
    frame s goes by tiers of x 1.15, each tier's last 40 % crossing over to the next (a constant s keeps the
    plaster's grain; an s growing with the row drew it into streaks; one s of x 1.69 read the back wall); under it
    one x 1.15.  The back wall is frontal and the picture shows no ceiling: over the frame it goes on up by its
    columns between its two leaning lines (57 + 0.31 y, 262 - 0.31 y), with the chandelier's rod, which the
    picture's top cuts (it is in the picture, not an object).  The join's tone is carried along the lines through
    the vanishing point (per column it smeared the carpet's edge) and bounded (`WS_GEN_VERSION` 28).
  - The Lumberjack Factory (11:1; `lf_zrows` in ws_backdrop_factory.inc; on, 2026-12-16).  Everything stands inside
    the picture: over it only sky, under it sand.  The sky is the clear blue of the frame's top row, with the wisps
    of cloud the top cuts closing in 24 rows (what the first rows have over their own clear blue, turned over, a
    column further on per row, fading; turning the rows over whole brought their darker blue back as a band).  The
    sand is the frame's last 11 rows twice, slid sideways (61 columns, then 97 the other way) with each row's tone
    moved onto the last row's, crossing over in 3 rows at each seam (texels picked at random lost the sand's soft
    grain).  `WS_GEN_VERSION` 29.
  - The Small Strange Room (2:5; `sr_zrows` in ws_backdrop_rooms2.inc; on, 2026-12-16; rows over the frame only: the
    stepping stones hide nearly all the floor along the picture's last rows, so the letterbox stays under it).  The
    back wall's courses are stacked (a course is 16 rows of blocks 28 columns wide, half a block off the one under
    it; the top course's clean stretch, columns 92-231, slid by whole blocks, its light by column matched to the
    wall's own, which darkens towards the corners).  Each side wall goes on by its own period, two courses (32 rows
    at the corner x the column's scale): the frame's texel that many rows under, in the same column.  Every ivy
    curtain that crosses the frame's first row goes on up: its leaves down to where it ends, laid again drape over
    drape (the longest column within 8 sets the length).  Tried and dropped: a homothety for the side walls (no
    line to read in the wedge next to each corner; the corner's column drawn out along the lines), a quilted ivy
    (the fine-leaved strands' texture on the side walls' big leaves), the first rows turned over (lozenges at the
    join), each column at its own length (threads).  `zh_*` (the treasure hall's homothety, now generic) stays for
    box rooms.  Seen with the rows: the Evil Pig waits above the door, over the picture's top (the game's own
    actor, hidden by the frame without the option).  The user: "move that pig somewhere else" (2026-12-16).
    There were two: the pig with the halo (`SCRIPT_OBJECTS[8]`, spawned at y -256, lowered by
    `pigGateDiscoveryScene` state 2) and the first grey pig figure (`D_8009F378[0]`, hidden 240 rows over its
    place while its flag is not set).  Both are parked `port_zoom_rows_over()` rows higher (the option's rows + 16);
    the pig's descent covers the extra rows in the retail number of frames (`port_zoom_park_dy` /
    `port_zoom_drop_step`, runtime/ws_entrance.c, rules in port/fixes.txt; identity without the option).  The
    descent itself was not seen in a run (the scene needs the story's flags): its arithmetic was checked apart
    (201 frames, ending on the same row, for 0 to 144 rows).  `WS_GEN_VERSION` 30.
    2026-12-26: the other pig figures (hidden 300 rows up) are parked higher too, the USA spawn function
    (`func_80118D6C_scus94236`) has the same hooks, and the game's bottom bar stays drawn in the rooms without rows under
    the picture (`under` in `hl_zoom`), so nothing shows over the letterbox.
    2026-12-26, later (the user: remove the bottom bar by drawing what is missing): this room has its 16 rows under the
    picture too (`sr_floor`: windows of the picture's own clean floor, over the floor's mean colour by lateral place, laid in
    tiers and cut along the least visible line; the strips' floor is made with it as well, which was smoother than the
    picture's; the side walls and ivy go on by the strips' own canvas, `CVH`).  Both bars are left out with
    `--widescreen` alone as well (PAL), and the parked pigs go 16 rows higher there.  4:3 without zoom keeps the bars.
    `WS_GEN_VERSION` 33.
    2026-12-27 (the user, on a handheld with a 4:3 screen and the aspect on Auto): Auto that resolves to no columns
    (`port_ws_fill43`, 256-line picture only) leaves the bars out too: `ws_fill43` (shims/gpu.c) writes the same 16 rows
    over and under the picture into the 320-column frame.  A 4:3 chosen by name (`--aspect 4:3`) keeps the disc's bars.
    The Million Year Old Man's robe ends in a straight hem over the new floor: it is his whole sprite (48 rows, the
    staff's tip one row under the hem), the same as in his own room (2:4), not a cut.
  - Baccus Pier (8:1 and 8:3, the same picture; `pr_zrows` in ws_backdrop_pier.inc; on, 2026-12-16; rows over the
    frame only: the water layer ends with the picture and the pier is cut there, so the letterbox stays under it).
    Over the picture there is only the canopy, and in it the sun: the glow's centre G = (12, -44) and the rays'
    common point C = (30.25, -15.25) are both inside the rows.  The canopy is quilted (`zq_quilt`) from the frame
    without its light (the picture's rows 0-29, no trunk texel; a strip's texel with its glow taken off), then the
    light is added as the game adds its layer: the glow by `pr_light`'s radial profile and the rays of the picture's
    first row along their lines up to C.  The profile nearer than the picture reaches was wrong (the smoothing
    diluted the rings under 52 texels with empty ones): the layer holds its top value (200) along the picture's row
    0 out to 52 texels from G, so the profile is that value inwards - the leaves still show faintly in the sun, as
    in the picture's corner, and the strips' first rows next to the sun changed with it (also without the option).
    The thin light line along the join right of the sun is the layer's own shallow ray (rows 0-1 of the picture).
    `WS_GEN_VERSION` 31.
  - The top letterbox bar (2026-12-17, the user on the device: a black stripe between the rows above and the
    picture, in a beach and in the 100 Year Old Man's hut, "remove it, that's all"): the game's black 320 x 16
    tile over the frame's first 16 rows is left out in every room where the rows over the frame are shown (it was
    left out only where a room's strips cover it).  Those rows are the room's own, shown with the 64 over them;
    in a room with nothing there they are as blank as the 64.  The bottom bar is unchanged.
  - Baccus Village's Central Park, the house with the wall (5:1 and 5:3; `a5_zrows` in ws_backdrop_rooms2.inc; on,
    2026-12-16; rows over the frame only: the bushes are cut by the picture's last row, so the letterbox stays under
    it).  The picture's first row is nearly all sky (white along most of it), a few conifer tips and the house's roof,
    cut two courses of tiles up.  The sky is white (the strips' sky ramps' top) with soft grey cloud (their low end)
    where two octaves of noise run high, coming out of the first row's sky in 16 rows, wider row by row (a column's
    own texel carried up left 1-column streaks; the strips' a5_rank sky read as camouflage over 80 rows).  A conifer
    cut by the first row is closed: its first rows turned over, drawn in towards the middle of its run (a tip between
    a cone and a dome, 0.55 of the run high, 12 rows at most).  The roof goes on four courses (a course is 6 rows: the
    picture's first 12 rows repeated, the tiles' columns upright), its hips leaning in as measured (2 columns every 3
    rows; the hip's 3 columns carried along it), and ends in a ridge of round tiles, 4 rows (the tiles' tones by row,
    a joint every 9 columns).  The roof's height is a guess: the picture does not show where it ends.
    `WS_GEN_VERSION` 32.
  - The Mermaid's rock (6:2, Mermaid Singing Rock's second room; `mm2_top` in ws_backdrop_mermaid.inc, laid through
    `port_ws_band` like the beach's rows; on, 2026-12-16; rows over the frame only: the rocks are cut by the picture's
    last row, so the letterbox stays under it). Over the picture there is only sky, a gradient of flat tones with no
    grain: the rows are its tone carried on column by column from the frame smoothed (21 x 3) - the clear tone (the
    least of rows 0-12), darker with the rows as the sky is lighter 20-36 rows down (the dark zone round the arcs'
    centre goes on; damped), the columns' differences melting with the rows (a mean over k columns: the light beam of
    the left strip widens and fades) - then the picture's CLUT. The cloud in the top right corner is not the
    picture's: the game lays two quads of page (256, 0) over it, flat-topped 2 rows over the picture's first row (the
    texture ends there; found with PORT_PRIMLOG). It is closed with its own rows turned over, fading out in 14-34
    rows; the dent of sky in the texture's first rows is filled (it left a hole), and a faint darker streak stays
    where the quads' own first rows have it. The strips' cache is not touched (the rows are made when the room is
    entered).
  - Tried and left with bars: the gears rooms (16:3, 16:6: the rows over the picture are two giant gears of which it
    shows the rims only; three ways of drawing their bodies in a mock-up, none convincing) and the Iron Castle main
    room (17:2: the picture shows two rows of the ceiling over the central tower).
  - The user, 2026-12-16: every finished room goes on without waiting for a per-room approval (the option is
    experimental; he reviews while playing).
  - Research: `PORT_ZOOM_NOBARS=1` drops the two letterbox tiles with the zoom on (what a picture room has behind
    them).
  - Found on the way: at 32:9 (267 columns) the Singing Rock rooms (6:1, 6:2) had no strips at all (the plain clear
    blue): the quilter's canvas holds 264 columns and `mm_canvas` gave up.  Now the canvas is 264 and the last 3
    columns repeat.  The mermaid's room (6:2) and the gears room without exit (16:6) were not in `zoom_flat` (a blue
    / black band above with the option): added.
- **Sweep of the events and cutscenes at level 4 (2026-12-27).**  A research bot (a local patch, not in the repo) put
  Tomba on every object of every room the debug select loads, answered the dialogues and saved a picture of each scene, with a new game, with every event
  completed and with a mix of events (`--zoom-out 64`, 16:9, PAL, i386, software), and in the eight Evil Pig rooms at their highest places too.  Found and fixed:
  - Trick Village's Evil Pig (14:2): its whirl (type 0x43, 220 rows tall when grown) was freed with over 100 rows of it
    still in view; its limit goes up with the rows shown (port/fixes.txt), which leaves about what the 4:3 game shows.  Its small shot was already out of view.
  - The lava cave (14:3) and the flower room (14:5) with Tomba at the top: the hanging rock, the canopy and the two
    pillars ended in a straight cut under the frame's top.  Only with the zoom on, ws_pigs.c adds the cave's rock once more turned
    upwards (`COURSES`), the canopy's back row hanging in front of the cut (`HANGS`) and 108 units more of pillar (`LIFTS`).
  - The Haunted Mansion's side rooms (4:4-4:19, purified 12:4-12:19): the camera tilts while Up is held (and L1 / R1 + up / down), and
    ws_room3d.c gave up on any camera not turned about Y, so the room stood in a black frame (a thin wedge without the zoom at
    16:9, wide with it).  Any small turn is taken now: the columns are counted with the whole matrix at both ends of the wall.
  - Not the zoom's, left: the last room (14:7) ends short at both sides at 32:9 with or without it (the gold hill, the
    clouds); at 16:9 only a cloud's corner shows, with Tomba thrown to the top left.
  - Seen and not the zoom's: with a new game an object of 9:0 used outside the level leaves the display on raw VRAM; the same
    frame without the zoom.
  - Not covered: what the bot cannot reach by standing on an object (chases, long rides), the other levels, 4:3 / 32:9 but for the fixes.
- The option's text in both launchers says that in a few rooms the camera cannot move back and black bars show
  (`zoom_flat`).  The label said "experimental" until 2026-12-27.
- Not done: other camera heights than the start points, object activation windows in Y, the USA lives counter with
  BELOW.  Not loadable from the debug select (crash there without --zoom-out too): Lumberjack Town (11:0), Stonetown
  (16:0), Iron Town (17:0), Civilization Village (18:0), Pig Island Cave end (13:2).

### Port actions: L2 / R2 (2026-12-17)

The game reads neither L2 nor R2 (checked in the PAL code: no read of pad bits 0x100 / 0x200; L1 / R1 page the item and
event lists, move the map view and look up / down while held).  The user asked for port-only uses of them, bound
in the launchers' button mapping like the PS1 buttons:

- **`zoom`**: a press turns the zoom out on or off (`shims/gpu.c` `port_zoom_user_off`: off, `zoom_room` shows the
  screen without the zoom, as in the menus).  With the launchers' *Zoom out* option at a level, it starts on at that
  level; with the option off, the launchers pass `--zoom-out 64 --zoom-start off` (level 4, the user's choice for
  every room, set up but not shown until the first press; the window keeps the size of the screen without the zoom).
  Off in play, the culls (`port_ws_cull`) keep the zoom's width out of sight and only the frame and the layouts use
  the screen's (`port_prelude.h` `PORT_WS_HUD`: HUD, event titles): with the screen's width, what the game and the
  widescreen modules set up for the sides as the room loads was missing when it was turned on (the Village's hill,
  the Lake's cliff) until the next room.  Checked headless (i386 = arm64): off at 16:9 = the frames without
  `--zoom-out` (rooms 0:0 9:1 2:0 11:1 5:0; 3:0 differs only in the storm's fog wisps), turned on mid-room = on from
  the start, turned off mid-room = without zoom.  At 4:3 off can show a few more props at the sides (the Village's
  fence left of the sign), out of the original's culls.
- **`turbo`**: fast forward while held (`shims/psyq.c` paces at 3 x `--hz`; the schedule restarts on each change).
  The music sequencer runs with the game, so the music speeds up too, as in an emulator's fast forward.
  Presents are plain while held, so `--fps`'s recording is off too (`hfr_pause`, `shims/hfr.inc`): left on, it grew
  until memory ran out (a movie, 2026-12-23).

Defaults: keyboard A / E (L2 / R2's keys before), controller triggers (`lefttrigger` / `righttrigger`; on Android
the L2 / R2 key codes and the trigger axes), the touch controls' L2 / R2 buttons.  L2 / R2 themselves are unbound by
default (`--keys l2=A` / `--pad-map l2=lefttrigger` give them back).  A launcher save from before has L2 = A, R2 = E
and the triggers on L2 / R2 as old defaults: they read as unbound (`port_mods.saved_keys`,
`port_launcher.saved_pad_map`).

How the bits travel: `runtime/sdl.c` binds the targets `zoom` / `turbo` / `rewind` (`--keys`, `--pad-map`, `A_ZOOM`
0x10000 / `A_TURBO` 0x20000 / `A_REWIND` 0x40000 over the 16 PS1 bits; Android: `PadMap` targets 19 / 20 / 21 and `TouchPad` send them in
`nativePadState`'s int); `shims/pad.c` reads them each vblank with `port_window_poll_actions()` (a wasm import for the
arm64 build) and runs `port_actions_step`.  Headless tests: `--pad-script FRAME:zoom` / `FRAME:turbo:LEN` (`--realtime`
for the pacing).

### Rewind: the `rewind` action, `--rewind-mb N` (2026-12-18)

A third port action (the user asked for it after seeing it in Limited Run's edition, where the d-pad stops answering
after a rewind): while `rewind` is held the game goes back in time, one vblank per vblank, silent; let go and it plays
on from there.  Optional (the user, 2026-12-18: "no lo metas en la R"): unbound by default on the keyboard, the
controller and Android, no touch button; while nothing is bound to it the launchers pass `--rewind-mb 0`, so no
history is kept (the command line alone keeps the 64 MB default, for `--pad-script`).  Bound in both launchers' "Port actions" like zoom / turbo
(`--keys rewind=K`, `--pad-map rewind=SRC`, Android `PadMap` target 21, bit `A_REWIND` 0x40000).  Headless:
`--pad-script FRAME:rewind:LEN`.

How (`runtime/rewind.c`): the port runs the game natively, so a state is the list of what the game's future depends
on, each file naming its own part (`port_*_rw` -> `port_rw_add`): RAM, scratchpad and the I/O window; the tasks'
coroutine stacks and `th[]` (`threads.c`; the wasm2c build also copies the host's native coroutine stacks,
`port.ctx_save` / `ctx_load` in `wasm/host.c`); VRAM and the GPU's environments / texture state (`gpu.c`); the GTE
registers; the SPU, voices, banks and libsnd sequences (`sound.c`, under the audio lock; the remastered songs' slots
are found again after a restore); the CD's position / mode / callbacks and the vblank handlers (`psyq.c`); the BIOS
events and open card files (`card.c`; the card images are not part of it: saves stay); `rand()`'s seed; the Leftovers
plaque's steps.  Not part of it: the window, the renderer's textures, the widescreen strips (`ws_heap.c` builds them
again when the room changes; `port_ws_heap_vblank` is called right after a restore), the panel, the options, the
achievements.

A state is taken at one point only: `port_vblank` called by the main thread's pacing wait (not from `VSync`, the
movie spin or the end card: `port_vblank_nested`), with every task parked in `ChangeTh`, and not during a movie
stream, with a card file open, in the achievements screen or the debug menu, nor before the first area overlay
(`port_in_game`).  `ref` holds the newest state; each vblank the live state is compared with it in 256-byte blocks
and the changed ones go to a ring as their XOR, zero runs packed (a record that turns the newest state into the one
before).  Rewinding copies `ref` over the live state (only the blocks that differ), then each vblank undoes the newest
record into `ref` and copies again; the frame that runs from the restored state draws the picture.  With OpenGL,
VRAM in the state is the CPU mirror (what the host wrote); the rows that changed are uploaded again
(`port_gpu_vram_restored`).  The ring is `--rewind-mb` (default 64 MB; 0 = off, no state taken); the oldest records
go first.  The state is 6.9 MB (63 regions); measured 2026-12-18 headless in AREA00 s0 / s1 (i386): the software
renderer keeps about 40 KB a vblank (1545 vblanks, 31 s, in 61 MB), OpenGL about 18 KB (the frame is not in the
mirror: about 70 s); the comparison costs about 0.6 ms a vblank (3000 frames headless: 2.9 s without, 3.9 s with).

Achievements (`runtime/ach_record.inc`, the user's rule): the first rewind of a game sets flag 16 (`RF_REWOUND`) in
the save's record, and from then on that game cannot earn the speedruns, Running on Fumes, Ten-Second Bacon, Can't
Touch This, When Pigs Fly, By the Numbers, Overflowing and Signs? What Signs? (`REWIND_BLOCKS`); Leftovers and For
Whom the Bell Tolls stay.  What was earned stays earned; the GAME clock going back with a restore is not taken as
another save loaded (`port_ach_restored`).

Checked headless (2026-12-18, PAL, `--data`): AREA00 s1 walking left into s0 and back 120 / 300 vblanks (software and
OpenGL, 4:3 and 16:9): the positions retrace, the section changes back, and walking after the rewind works (the
d-pad answers); back 300 vblanks from just after the debug select's load rewinds into the "Now Loading" screen and
the room loads again with its widescreen sides.  `build/wasm/tombi2w` (the arm64 code) dumps the same frames as the
i386 build; the USA build (i386 and `build/wasm-usa/tombi2w`, addresses 0xC98 lower) rewinds the same way, with
identical frames on both.

### High frame rates: `--fps N|auto|unlimited` (both renderers, PC and Android)

The game logic keeps advancing once per vblank (50 Hz PAL; `--hz 60` = NTSC speed), so audio, physics and every timer
are unchanged; only the *presents* get their own clock: `--fps auto` = the display's refresh rate (60 if unknown or
headless), `--fps 60|90|120|144|N` = that many per second, `--fps unlimited` = as fast as they go with vsync off. 50 or
less, or `off`, is the old one-present-per-vblank path (the default). `--vsync off` (default on; PC launcher *VSync*, Steam patcher
`vsync=0`) presents without waiting for the display at any of these; the game keeps its speed (it is paced by a clock, not by the swap). `--fps60` (the earlier experimental OpenGL-only
switch) is now `--fps auto`. Launchers: PC *Graphics* page, card *Frame rate* (50 (original) / Auto / 60 / 90 / 120 /
144 / Unlimited); Android *Opciones → Gráficos → Frame rate* (same list; the old *60 fps* switch reads as Auto). The
code is `port2/shims/hfr.inc` (included by `gpu.c`) plus the snapshot / work-target helpers at the end of `gpu_gl.c`.

How it works:
- **Recording.** While `--fps` is on, every operation the GP0 decoder hands to the backend is also appended to the
  record of the current vblank, renderer-independent: polygons as whole packets (3 or 4 vertices), sprites, lines,
  fills, VRAM copies, host uploads *with their pixels*, the `--widescreen` wide-plane fills / copies / uploads, each
  with the GP0 state (drawing area, offset, blend mode, mask, texture window, plane) it was drawn with. A record starts
  with a snapshot of VRAM and the wide plane: software, a copy of `vram[]`/`wvram[]` (1 MB, 3 MB with widescreen);
  OpenGL, a GPU copy of the VRAM texture (and wide plane) per record slot. Four slots are kept.
- **Which frame is on display.** The game flips right after the vblank (`FlipFrame`: `PutDispEnv` + `DrawOTag`), so the
  pairing runs at the first present after it: the newest closed record that drew into the displayed area is the
  displayed frame C; when it changes, it is paired with the frame displayed before it, P.
- **Identity.** A primitive is "the same one" in P and C when its signature matches: kind, vertex count, flags, blend
  mode, plane, texture page and CLUT, and the texture coordinates of every vertex (a sprite: also its size). Positions
  are compared relative to the origin of each one's drawing area, so the two halves of the double buffer line up. The
  game's C moves GTE results through ordinary memory before they reach a packet, so a tag on the GTE output would not
  survive to the GPU (and models are instanced); the texture coordinates of a face are fixed by its model and are the
  stable part. Untextured primitives match by kind/flags and position alone.
- **Pairing** (about 50 µs a frame), in rounds of increasing distance so the closest candidate always wins: (1) same
  signature at the same place (scenery that did not move, the HUD, text); (2) same signature within 2, 6, 16, 40
  pixels, each vertex its own delta (3D faces turn and scale); (3) animated sprites (texture coordinates changed: a new
  animation frame) by page / CLUT / kind and a similar size within 4, 24 pixels, moved by their centre. Primitives
  whose texels were rewritten between P and C (a background streamed into a ring of texture columns as the camera
  moves, as Baccus village does: the same u/v then shows a different picture) only match in place; when they moved,
  they take the motion most of the other moved primitives share (the camera's). A primitive with no partner (it
  appeared this frame) is drawn where it is now; one that disappeared is not drawn.
- **No blend** for a frame where fewer than a quarter of the primitives found a partner (scene change, room load),
  where more primitives jumped further than any round allows than moved (camera cut, a teleport of everything), where
  nothing moved (no replay needed), for 24-bit frames (the movies), a blank display, while the `--debug-menu` overlay
  is drawn, and when the display size or plane changed. The presents then show the frame as the game drew it.
- **Replay.** A present at alpha (0 = P, 1 = C) replays C on its snapshot, each vertex at C + (P − C)·(1 − alpha), with
  the textures, colours, uploads and everything else from C. Software: into a work copy that `vram`/`wvram` (now
  pointers) are pointed at; OpenGL: into work targets that stand in for the VRAM texture / wide plane while the replay
  runs. Either way the normal present path (`present_window`, the frame dumps) then shows it, so widescreen, the 4:3 /
  square fit, `--show-fps` and the 24-bit path need nothing special. With `--internal-res` > 1 the OpenGL backend keeps
  the sub-pixel part of the interpolated positions (`port_gpu_subpx`), so a camera moving 1 px per frame still glides
  in half / quarter pixels; the software renderer and 1x work in whole pixels.
- **Clock.** `port_vblank` (psyq.c) calls `port_hfr_wait` instead of its pacing sleep: presents at the chosen rate until
  the next vblank is due, alpha from the time since the displayed frame came up over the time its predecessor was shown
  (one vblank at full rate; up to 3 when the game draws at 25 or 16.7 fps). The vblank comes first: an interpolated
  present starts only when what a replay and a swap take (running mean + 2 × mean deviation of each, as TCP estimates a
  round trip, plus ~1 ms) ends before the vblank is due, and on OpenGL only when the GPU has finished the previous one.
  The replay's GPU time is measured with a fence (`glFenceSync` / `glClientWaitSync`, GL 3.2 / ARB_sync / GLES 3; no
  `glFinish`, no readback); the swap of a replay the GPU has not finished by the deadline is not made (the frame is
  dropped) rather than the swap waiting for it. Every vblank still gets one present: when no blend fits, the newest frame
  as drawn (alpha 1, as without `--fps`), and nothing after it before the vblank (a blend would step back). A slow GPU
  thus falls back to the 50/60 Hz presents, never a slower game. Up to v0.0.14 the first present of each vblank was
  always a blend and only the replay's CPU submission time was counted: with a GPU-bound replay (an AMD integrated GPU
  at `--internal-res 4`, the swap blocking on the GPU queue) the logic ran at 40-50 vblanks/s, with bimodal intervals
  (many < 14 ms, many 25-45 ms). Also on OpenGL, when the work targets already hold the snapshot being replayed (every
  present after the first of a frame), only the rectangles the record writes (its drawing areas, fill / copy / upload
  destinations) are copied back from it instead of the whole VRAM (32 MB at 4x; the display area is about a seventh).
  Headless (no `--realtime`) runs use a virtual clock at the `--fps` rate. One logic frame of display latency is
  inherent (the blend runs between the last two finished frames), the same as the old present-at-vblank path.
- **The second-screen panel** (`--second-screen`) is its own window drawn from its own vblank hook: unaffected.

Measured (this VM: Xeon 2.8 GHz, Mesa llvmpipe for OpenGL, i.e. the GPU work is on the CPU too; AREA00 scrolling):
pairing 50-60 µs per new frame; a replay costs about what drawing the frame costs: software 5-9 ms (the frame itself
takes 7-9 ms here), OpenGL on llvmpipe 2.5-4.7 ms (on a real GPU this is the CPU cost of re-submitting ~500 primitives,
a fraction of a millisecond). Windowed under Xvfb at `--fps 120`: OpenGL 111-115 presents/s, 50.0 vblanks/s; software
~50 presents/s (one in-between frame per vblank: the rasteriser is the limit on this VM; the game speed stays 50.0).
The software rasteriser's edge functions were made incremental 32-bit (exactly the same pixels: 68 frame dumps of the
AREA00 run byte-identical to master) and the run got ~25 % faster, which helps both paths.

Smoothness, headless at `--fps 120` (2.4 presents per vblank), mean absolute difference between consecutive presents
(cv = its coefficient of variation: 0 = perfectly even motion; "repeats" = presents identical to the one before):

| scene | 50 fps shown at 120 Hz | `--fps 120` |
|---|---|---|
| AREA00 side-scrolling, walking right (soft and GL) | repeats 59 %, cv 1.20 | repeats 0 %, cv 0.32 |
| AREA02 s3 top-down tunnel, walking | repeats 59 %, cv 1.22 | repeats 0 %, cv 0.69 |
| AREA05 s0 Baccus village (3D, prerendered streamed background), walking diagonally, software 1x | repeats 59 %, cv 1.21 | repeats 21 %, cv 1.07 (the camera moves ~1 px a frame: no whole-pixel position in between) |
| the same, OpenGL `--internal-res 2` | (same) | repeats 0 %, cv 0.34 |
| AREA03 s0 dialogue with the event title flying in | repeats 59 %, cv 1.60 | repeats 0 %, cv 0.73 |
| item menu, message box text | static: presented as drawn (the cursor move is blended) | |
| synthetic camera cut (`PORT_HFR_TEST_CUT=3270:120`: every polygon from vblank 3270 on moved 120 px) | | detected, not blended: one jump, then blending resumes |
| room load (debug select, AREA03 s0 loading screen → room) | | detected as scene changes, not blended |
| boot logos / 24-bit frames | | presented as drawn (0 interpolated) |

Test hooks: `--dump-presents DIR[:FROM:TO]` writes every present of vblanks FROM..TO (at the internal resolution on
OpenGL with `--internal-res` > 1); `-v` prints each present's alpha, `-v -v` each pairing (static / moved / animated /
with the camera / new / jumped); the exit line `[fps] ...` sums presents, costs and the pairing shares; `--show-fps`
adds presents/s, the replay cost, the vblanks where no blend fitted, the dropped replays and the expected replay / swap
times to the fps line. `PORT_HFR_NOBLEND=1` makes the same presents without the blend
(for comparisons) and `PORT_HFR_TEST_CUT=FRAME:DX` moves every polygon by DX from FRAME on (a camera cut).

Known limitations:
- Screen-space blending: a polygon is moved linearly between its two projected positions; fast rotations close to
  the camera bend slightly in between (true for any screen-space method; the game gives no pre-projection data that
  survives to the GPU). Motion under one pixel per frame cannot be split at 1x (software renderer, or OpenGL at 1x).
- Identity by texture coordinates: identical faces near each other (repeated tiles, several copies of a model) are
  disambiguated only by distance; a fast object (> 40 px a frame) or one that changes texture page is drawn
  unblended where it is now; an animated sprite changing size by more than a third is treated as new.
- With the software renderer every in-between present re-rasterises the frame: it needs a CPU where a frame takes well
  under 1000 / fps ms (here ~1 in-between frame per vblank). OpenGL is the renderer to use for 90-144 Hz.
- OpenGL memory: four snapshots of the VRAM texture (and wide plane) at the internal resolution: 32 MB at 1x
  (+wide 64 MB), 4x that at 2x internal resolution. A record that grows past 400,000 operations is not used.
- One logic frame of latency (as before); render-to-texture effects are replayed from the newest frame, not blended.

Recommendation: keep the default at 50 (off) for now and offer Auto as the suggested choice for OpenGL; the PC and
Android launchers both default to 50.

### Fast loading: `--fast-load` (PC launcher, Android launcher and Steam patcher: off by default, the user's choice, 2026-12-18)

The port's CD answers every request at once (`CdRead`, `CdSync` and `CdReadSync` return complete), but the game's
loader task (`cdLoadTask`, every version but the Japanese one, which has its own reader) still moves one state a vblank:
Setloc, CdSync, CdRead, CdReadSync, unpack, upload, next file. That is 6 to 8 vblanks a file whatever its size, so a
room of 19 files (AREA03 s0 from the debug select) spent 130 vblanks (2.6 s at 50 Hz) behind the NOW LOADING screen,
reading 674 sectors (4.5 s of transfer alone on a double-speed PS1 drive, before the seeks). With `--fast-load`
(`port/fixes.txt`, `shims/psyq.c` `port_cdl_mark` / `port_cdl_wait`) a state that moved on is followed by the next one
in the same vblank; one that did not move (an empty queue, a retry) waits for the vblank as before (4096 steps in a row
at most), and so does the step after each file: one file a vblank, so the same room's files are in after 19 vblanks.
(A whole queue in one vblank broke the title screen and the message box borders on the i386 build after a boot with
`--skip-movies`, 2026-12-18: the game reuses a read buffer between files that another task empties a vblank later.) `displayLoadingScreen` then draws nothing: the NOW LOADING
screen would only flash for one vblank between two black ones.

Checked headless (2026-12-18): the 96 debug-select rooms of PAL, USA and Rev 0 (i386) light up 84-166 vblanks
sooner with the same picture once the shift is taken out (what differs is the phase of animated water, titles and
idle poses); the PAL arm64 code on the PC (`build/wasm/tombi2w`) gives the same frames as i386; `tools/ws_exit_sweep.py
--all` leads every edge exit to the same room. The Steam forum's "load times are the same or worse than on the PS1"
(2026-12-18) is about Limited Run's emulator; this is the port's answer to it.

### 60 Hz mode: `--hz 60` plays at the NTSC (US/JP) speed

**Result: the PAL build changed nothing in the game logic for 50 Hz.** Speeds, accelerations, gravity, jump tables,
frame counters, timers, animation script durations, camera speeds, the sequencer's tick and the music are the US
build's, frame for frame. A PAL console simply runs that logic 50 times a second instead of 60 (5/6 of the US speed,
music excepted: see below), so the PAL game running at 60 vblanks a second *is* the US game's timing. The only PAL
change tied to the frame rate is the play-time clock, which `--hz 60` corrects (below). Everything else that differs
is the 256-line PAL picture, text, and a handful of later bug fixes, which the 60 Hz mode keeps.

**How it was checked.**
- **Code, function by function** (`tools/ntsc_diff.py US_FS`, the USA disc extracted with `tools/isoext.py`): every PAL
  function with a size (main0, X000..X019, D0SPSUB*, I0NFO*, O0PTSUB0, G0OVER: 3,529 distinct functions, 8,580 with
  the X000 code every area overlay repeats) is looked up in the matching USA file by masked words (`tools/xmatch.py`
  masking). 3,330 have a masked twin; in a twin only relocations may differ, and the tool lists every other changed
  immediate (li, slti/sltiu/andi/xori, shift amounts, small lui, addiu on a non-address register, division magic
  numbers): 25 twins have one. The 199 without a twin are aligned against the USA bytes between their neighbours' twins
  and diffed instruction by instruction (43 differ only by relocations once aligned). Every listed difference was read;
  the full list is below.
- **No run-time PAL branch.** The game never reads the video mode: `GetVideoMode`'s variable (0x800981A0) is read only
  by libgpu/libsnd (`SetDefDrawEnv`, `PutDispEnv`, `SsSetTickMode`), no game code tests it, so a PAL scaling that would
  look the same in both builds does not exist.
- **Data** (`objdata`/gap comparison of every data object of MAIN0 and the overlays against the USA files, pointers
  masked; `tools/usa_compare.py` for the disc's load-list blocks): the animation scripts, object/handler tables, jump
  and speed tables, the shared X000 data block (one colour word differs) are byte-identical. What differs: sprite
  frame ids of the item descriptors (+5 frames in the PAL banks), text layout tables (the two-line letter positions of
  the PAL names), the X004 item-follow offsets (dx/dy only, the 7-frame durations are equal), 256-line coordinates.
  On the disc, the 88 SOUND files (all SEQ and WVD) and the MOVIE streams are identical; the APD placement blocks
  that differ move objects down by 24 / 52 lines (the taller PAL screen) or reorder two AREA04 records; two WHM
  collision blocks (AREA09 s1, AREA14) differ (level fixes).
- **The USA executable run side by side** (`tools/ntsc_check.py US_FS game_usa/tomba_us.bin OUT`): tools/psxemu
  boots SCUS_942.36 from the USA disc with the PAL HLE names moved to their USA addresses (twins), and plays the
  jumpcheck script (new game, opening dialogue, standing / running / Cross-held jump) next to MAIN0.EXE. Both reach
  the title at frame 905/906 and give the same arcs frame for frame (only the emulator's one-frame sampling glitches
  differ), and the port at `--hz 60` (`--skip-movies`, same script) gives the same arcs (identical to the USA run
  for the two standing jumps; the other two differ only where the emulator's sampling glitches).
- **50 vs 60 in the port.** The port's logic does not depend on the rate: every one of the 96 debug-select rooms run
  for 3,600 frames with the sweep pad script (walk, jump, attack, run+jump, up/down) at `--hz 50` and `--hz 60` gives
  the same per-frame player trace (`-v -v -v`, 0 differing frames in 345,600), and so do long random-input runs (below).
  Audio, the CD stream and the sequencer keep real time (they are clocked by `port_hz` or by audio samples), as on a
  console.

| Quantity | PAL console / port `--hz 50` | Port `--hz 60` | US (NTSC, 59.94 Hz), from its code / its run | Match |
|---|---|---|---|---|
| Standing jump (AREA00, jumpcheck) | 42 px, 37 frames = 0.740 s | 42 px, 37 frames = 0.617 s | 42 px, 37 frames = 0.617 s (emulated SCUS_942.36) | yes |
| Running jump | 98 px forward, 42 px high, 37 frames = 0.740 s | same frames = 0.617 s | same frames = 0.617 s | yes |
| Jump with Cross held (onto the first tree) | 65 px, 19 frames = 0.38 s | 0.317 s | 0.317 s | yes |
| Walk / run start (Right from standing) | 55 px in 40 frames, then 2 px/frame = 100 px/s | 120 px/s | 119.9 px/s (same per-frame profile) | yes |
| Gravity, jump tables, anim durations | per-frame tables identical to US | ×1.2 per second vs PAL | US per-frame values | yes |
| Race lap / best time (X006 `drawRaceHudLapTime`, `drawRaceHudBestTime`, `updateRaceMessageSprite`) | frames / 60 in both builds: the PAL clock shows 50/60 = 0.83 of real time | real time | real time (×0.999) | yes |
| Play-time clock (`GAME.totalTimePlayed`) | PAL divides by 50 / 3000 / 180000: real time | counter advances 500 per 600 vblanks (measured), PAL divisors: real time | US divides by 60 / 3600 / 216000: real time | yes |
| Music tempo (S_AR000: 87 bpm, step 116 tenth-ticks per tick) | 60.00 Hz root-counter tick (`SS_TICK60` on PAL): 87 bpm, 1.2 sequencer ticks per game frame | 87 bpm, 1 tick per frame | VSync tick at 59.94 Hz: 86.9 bpm, 1 tick per frame | yes (0.1 %) |
| FMV | same STR files, 150 sectors/s | same | same | yes |
| Frame rate | 50 | 60.00 | 59.94 | 0.1 % (deliberate) |

**What differs PAL vs NTSC (the complete list from `tools/ntsc_diff.py` and the data comparison).**
- *Frame-rate related:* only the play-time clock: `memCardDrawPlayTime` (D0SPSUB2), D0SPSUB2 `memCardFillSaveData` (the save
  list) and X013 `updateSceneSequence` (the ending's statistics) divide the frame counter by 50·60 / 50·3600 where the
  US divides by 60·60 / 60·3600. Not compensated in PAL: the race clock (frames / 60 in PAL too, so it runs slow at 50 Hz).
- *256-line picture:* screen centre and projection (`initGraphics` 128→112 in US, `computeCameraMatrix` /
  `drawObjectModelCameraFixed` / X006 `setupCameraMatrixFromObj` / X009 `scrollFollowRotatingPlane` 128 vs 120, the camera
  clamps of `updateCameraFollow` / `cameraClampAroundTarget` / `cameraModeHandler6` / `ObjCheckHeadCollision`
  −92/−144 vs −84/−136, `resetCameraScratchDefaults` / `initGameConfig`), HUD and menus (`drawHud`, `drawRaceHud`
  240→208, `drawScreenFade`, `drawLoadingSprites`, `printEventMessage`, `printInfoMessage`, the pause, title, options and
  sub-screen layouts, `drawLetterboxOverlay`, the backdrop / parallax sprites +0x180 / +0x40 on y in X000/1/4/6/9/10/14),
  movie height 0x110 vs 0x100 (`moviePlayerTask`, plus a decode timeout loop), the APD y offsets.
- *Text and languages:* the PAL item list (one column of 10, `subScreenMoveGridCursor*`, `subScreenItemListStep`, ...),
  the memory-card and options screens, the letter layout tables, MAIN0's language tables.
- *Logic fixes in the later PAL build (kept):* `updatePlayer` (one extra state test), `playerHandleHazardContact` (one
  AREA03/07 respawn point 0x44A,-0x414 vs 0x458,-0x3AC), `updateLeafButterflyByArea` (area 1 vs 3),
  `tryStartItemInteraction`, `collidePlayerWithCat5Object(s)` and `processObjectCollisions` (extra checks),
  `cameraEventScrollHandler` (a flag cleared), `l8Type01MoveStep` / `updateL8Type01Object` (the item model flying to the
  HUD: ease 1/4 vs 1/8 per frame and the step order), X002 `spawnPigGateSceneNpcs`, X004 `updateArea4ItemObj`, X009
  `jellyfishSwimB` / `jellyfishSink` (same work, other order), X011 bonsugee researcher talks, X013 scene code, I0NFO2
  `topdownMapObjHandler`, I0NFO3 `tunnelClampPlayerToGates`, the WHM fixes. These are content, not timing: the 60 Hz
  mode plays them as PAL has them.
- *Libraries:* libpad / multitap (`_pad*`, `PadGetState`, ...), the memory-card BIOS stubs, `_padSendCmdByte`; irrelevant
  to the port.

**What `--hz 60` does.** It paces the vblank at 60.00 Hz (`shims/psyq.c`); the game, the CD stream and the audio need
nothing else. The play time stays in 1/50 s: `port_play_time_tick` (`shims/psyq.c`, called under `#ifdef PORT2` from the
five places that count it: `gameplayMainHandler`, `areaMode2Handler`, `areaMode4Handler`, `areaMode5Handler`,
`areaMode6Handler`) skips every sixth increment at 60 Hz, so the save
screen, the ending and the second screen show real time and a save keeps the same units whichever rate it was played
at (checked: +600 per 600 vblanks at 50 Hz, +500 at 60 Hz). The rate is 60.00, not 59.94: on a 60 Hz display that is
one present per refresh, and the 0.1 % (one frame in 16.7 s, and the same on the music) is below anything a player
can notice. The launchers' *60 Hz (NTSC speed)* switch is this mode.

**Long runs.** Random pad scripts (walk, run, jump, attack, Circle, L1/R1, up/down; seeded) of 20,000 frames (5.5
minutes at 60 Hz) from the debug select into 12 rooms, at 50 and at 60 Hz, `-v -v -v` traces compared frame by frame:

| Start room (rooms the run reached) | Frames compared | Differing | Play time 50 Hz / 60 Hz (1/50 s) | Ratio |
|---|---|---|---|---|
| 0:0 village (0:0 1:0 1:1) | 20,000 | 0 | 17560 / 14634 | 0.8334 |
| 0:2 (0:0 0:2 1:0 1:2) | 20,000 | 0 | 17802 / 14835 | 0.8333 |
| 1:1 side-scrolling (1:0 1:1 2:0 3:0 3:1 4:0 4:1) | 20,000 | 0 | 15903 / 13253 | 0.8334 |
| 5:0 top-down town | 20,000 | 0 | 18271 / 15226 | 0.8333 |
| 6:0 race track | 20,000 | 0 | 18275 / 15230 | 0.8334 |
| 9:2 water (8:2 9:1 9:2 9:5) | 20,000 | 0 | 17783 / 14820 | 0.8334 |
| 10:4 jungle (10:4 9:2..9:5) | 20,000 | 0 | 16780 / 13984 | 0.8334 |
| 13:1 (13:0 13:1) | 20,000 | 0 | 17944 / 14954 | 0.8334 |
| 14:3 | 20,000 | 0 | 8689 / 7241 | 0.8334 |
| 17:2 (17:2 17:4) | 20,000 | 0 | 17872 / 14894 | 0.8334 |
| 19:1 (16:4 17:1 17:2 18:1 19:1) | 20,000 | 0 | 16393 / 13661 | 0.8333 |
| 4:5 (debug select into 5:5, 6:5, 7:5) | 3,079 | 0 | - | - |

Ratio 5/6 = real time kept in 1/50 s. The 4:5 run ends with the same fault at both rates (`queueLoadList`, after the
random L1/R1 presses of the debug mode moved the selection to area 7, which has no data); the only other log lines
are the wall-clock "no game progress for 3 s" watchdog warnings in static scenes of headless runs, at one rate or the
other, on frames that are identical. The sweep's AREA06 section 2 fault (frame 2804, `processObjectCollisions`, a
call to X006 0x801194AC with no native code) is also the same at both rates: a port bug of its own, not timing.

**Open.** Nothing in the game logic. A real NTSC console's 59.94 Hz is not reproduced (see above). The PAL-only logic
fixes are kept on purpose. The picture follows the USA build: see "NTSC picture" below.

#### NTSC picture: `--picture ntsc` draws the USA game's 320x224 screen

**Status: experimental, opt-in.** It was the default with `--hz 60` in 0.0.16 / 0.0.17 and was taken back: the
top-down areas (AREA02, AREA05...) draw the backgrounds, static objects and characters out of step (sprites above
the ground, duplicated background rows) and the movies flicker.

**Why.** The PAL build draws 256 lines (320x256, screen centre y 128) where the USA build draws 224 (320x224, centre
y 112), and a PAL TV stretches its 256 lines over the same 4:3 screen an NTSC TV fills with about 240: the same
46-pixel Tombi is 46/256 of the picture height on PAL and 46/240 on NTSC, so the PAL game looks 6.7 % squashed
("más retaco"), and every 2D element was moved down for the taller screen. Up to now the port showed the PAL 256-line
picture at 4:3 in both modes. With `--hz 60` (or `--picture ntsc` at any rate; `--picture pal` keeps the old picture)
the port now uses the USA build's value everywhere the PAL build changed it for the 256-line screen, through
`PORT_NTSC(pal, us)` (`port2/include/port_prelude.h`, `port_ntsc` set in `runtime/main.c`) in `port/fixes.txt`
(section "NTSC picture", each line names the USA function), plus `src/wip/d0spsub_func_800EFD6C.c` (the Status page
draft) and `runtime/titlebg.c`. The console build is unchanged (port-only substitutions; the wip draft is not built).

| What | PAL | USA / `--picture ntsc` |
|---|---|---|
| Draw / display areas (`initDisplay`), logo screens (`initWideDisplayEnv`) | 320x256, 640x512 | 320x224, 640x480 |
| Screen centre (`initGraphics` geometry offset) | 160, 128 | 160, 112 |
| Camera: view 128 / 120 lines above the camera point (`computeCameraMatrix`, `drawObjectModelCameraFixed`, scratch 0xF2 in `resetCameraScratchDefaults` / `initGameConfig`, X006 `setupCameraMatrixFromObj`, X009 `scrollFollowRotatingPlane`) | 128 | 120 |
| How far above the camera's top Tombi may go (`cameraClampAroundTarget`, `updateCameraFollow`, `cameraModeHandler6`, `ObjCheckHeadCollision`) | 0x90 / 0x5C | 0x88 / 0x54 |
| HUD lives row (`drawHud`, X006 `drawRaceHud`) | 240 | 208 |
| Fade rectangle (`drawScreenFade`), pause dim (`drawPauseMenu`) | 256 | 240 |
| Pause menu text / highlight / frame (`drawPauseMenu` and its tables) | | 16 lines up |
| Info message rows (`printInfoMessage`), event message (`printEventMessage`), "Now Loading" (`drawLoadingSprites`) | 212, 160, 160 | 180, 144, 128 |
| Cut-scene overlay (`drawLetterboxOverlay`) | +24 lines, black bars at 0 and 240 | no offset, no bars |
| Backdrop / parallax sprites (X000 `updateA00FarBackdropEast`, X001, X004 `updateStormBackdrop`, X006, X009, X010, X014) | +24 (+16) lines at spawn, X006/X010/X014 follow scratch 0x186 | no offset, scratch 0x17A (X004: the USA vertical parallax shift) |
| Title (`titleLogoDraw`, `loopTitleScreen`, carousel) | black band over the top 8 lines, landscape at 8, rows 160/208, carousel 184 | no band, landscape at 0, rows 144/192, carousel 168 (arrows 166) |
| Options / screen adjust / button config (O0PTSUB0 drawers) | | 16 lines up |
| Sub-screen: Status page (`subScreenDraw`, notes, "Next N" labels), map area / room names | | 16 lines up; names 216/232 -> 184/200 |
| Sub-screen item / event lists (D0SPSUB Select, D0SPSUB3 Triangle item screen: `subScreenItemListStep`, `subScreenDrawItemGrid` / `Names`, `subScreenMoveGridCursor`, event list...; slot tables patched as the menu opens, `port_ntsc_subscreen` in `runtime/ntsc.c`) | 10 rows a page (the 10th at 216 / 224), footer / arrows at 248, list backdrop at 128 | 8 rows a page, footer / arrows at 216, backdrop at 112 (the USA DSPSUB / DSPSUB3 tables); the port's event-page counter in the left column at 184, its arrows at 168 |
| Movies (`moviePlayerTask`) | VRAM rows 272.. | rows 256.. |

The window shows the 224 lines as a 4:3 picture (`port_window_fit`, `runtime/sdl.c`; the window opens at 320x240 times
the scale and the picture fills it).  Until 2026-12-31 it was 320 wide for 224 of 240 lines, 10:7, the same as square
pixels (dimx, Steam forum); on a TV the 320x224 dots are about 1.31:1 (320 dots take 48 of the line's 53 us, 224 of its
243 lines are drawn) and PAL's 320x256 about 1.39:1, both shown 4:3 here.  Its wide frames have the same pixels as the 4:3 one, like PAL's (426 columns at 16:9; until
2026-12-31 square ones, 398 columns): `--pixels square` below.  The
OpenGL blit, `--widescreen` (426x224 at 16:9), `--fps` and `--internal-res` take the frame size as it is. Not changed
(no visible effect or no USA counterpart): the off-screen culls (`y < 256` -> `y < 224` in the model / sprite
drawers), the memory card screens (top-anchored, they fit), the PAL
top-down map strips, the logo screens' background grey, the sub-screen map's scroll position (the map settles
lower than in the USA run; not traced yet).

**Disc data.** The PAL disc also moved object placements: 126 distinct APD placement records (load-record kinds
0x80..0x86, 21 blocks in 13 areas; mostly backdrop and scenery objects, 24 lines lower; AREA00 section 0-2 ones 44 /
52) differ from the USA disc's only in their y word. `tools/ntsc_apd.py US_FS USA.bin -o port2/runtime/ntsc_apd.inc`
lists them (numbers only: area, the eight PAL words, the USA y) and `port2/runtime/ntsc.c` gives a record the USA y
when `spawnObjectFromRecord` spawns from it and it still holds exactly those PAL words. Checked: the candles of the
elder's house (AREA00 section 3) are 10 px lower than in the USA run without it, within 1 px with it. AREA04
sections 0/1 are left as they are (PAL reorders two records and adds three: content, not the screen). The player
trace of the `tools/ntsc_check.py --port-script` run is identical with `--picture ntsc` and `--picture pal`.

**The gears room's wheels (a PAL slip the other way; always on with the PAL picture).** AREA16 section 3 (the gears
room before the repair) and section 6 (after it) draw the same picture, with its two blue cog wheels drawn again
over the player as layer-3 type 0x46 objects (`drawObjectSpriteParts`: quads of page (256, 0)).  On the PAL disc
section 3 shows them 24 rows above the picture's own wheels: doubled rims and a cut where the pieces end (row 200),
standing still (800 frames logged with `PORT_PRIMLOG`: the two quads at frame rows 72 / 120 on every one, where
section 6 has them at 96 / 144; nothing moves or animates them).  The placement records say why: the USA disc has
the same y in both sections (`AREA16/D305.GAM` / `D604.GAM`: 0xD0, 0xD0, 0x96), the PAL disc moved section 6's and
section 5's 24 lines down for its 256-line screen like every other room's (`D604.GAM`: 0xE8, 0xE8, 0xAE) and left
section 3's at the USA values (`D304.GAM`: 0xD0, 0xD0, 0x96).  The picture itself is drawn 24 rows lower on PAL in
both sections, so section 3's wheels miss it by exactly that.  With `--picture ntsc` (the USA layout) section 3
was right all along.  The fix (`pal_apd_fix` in `port2/runtime/ntsc.c`, the same hook in `spawnObjectFromRecord`):
with the PAL picture, a record of AREA16 holding exactly the eight words of one of those three gets section 6's y
as the game spawns from it; nothing else is touched and `--picture ntsc` is as before.  It is a bug fix, so it is
on in every mode (4:3 too) and has no switch.  Checked: section 3 at 4:3 shows one wheel set, on the picture's;
section 6 and the seventeen other picture rooms byte-identical; `--picture ntsc` frames of both sections
byte-identical to the build before; i386 = wasm2c.

**Checked against the USA executable** (tools/psxemu running SCUS_942.36 from the USA disc, the same pad script as
the port at `--hz 60`, frames aligned on Tombi's opening drop): the village opening frames are the same picture
(best vertical offset 0 px; the remaining per-pixel differences are the emulator's undithered rasteriser), the first
dialogue box, the Select popup, the Items page, the Status page and the map names line up, and Tombi standing is
46 px tall (hair tip y 154 to the feet y 199) in both. The title matches the USA layout (the logo and landscape are
the PAL art).

**Timing of the opening scene.** Anchored on Tombi's first falling frame (port frame 1153 of the
`--pad-script 1000:start:4` run, emulator frame 133 after START), the USA run and the port at `--hz 60` agree at
every offset (`tools/psxemu` draws one frame ahead of the state it logs at times, so +-1): the picture fades in
from +0 to about +20 with the straw-hat villager already up on his chimney, Tombi lands at +51 in both (y -52), the
first dialogue box opens at +59/+60, its text runs at the same pace. The PAL logic of this scene is the USA logic
frame for frame, and the room's objects only start once its CD loads are done: the port loads the room in 130
frames, a real drive takes longer, but that shifts the scene as a whole, not the villager against Tombi. A JP
(SLPS-01144) run was not possible (tools/psxemu has no HLE map for that executable), so a difference between JP and
the USA/PAL builds in this scene is not ruled out. The music is the same in real time at 50 and 60 Hz (116 of 116
note-ons of the title theme on the same sample offsets, `-v -v` logs): libsnd's `SsSetTickMode(SS_TICK60)` ticks
the sequencer 60 times a second on both consoles (PAL: root counter 2; NTSC: VSync, 59.94), so PAL Tombi! never had slower music.

### HD (plan; phase 1 prototyped): `--internal-res N`

Three phases, all on the OpenGL backend only (the software renderer stays the reference and keeps 1x):

1. **Internal resolution** (done, prototype): `--internal-res 1..8` (launchers offer 1, 2, 3, 4, 6, 8: 6x = 1440
   lines for 1440p, 8x = 1920 lines for 4K; the PC launcher's Graphics tab and the Steam patcher; the Android launcher
   offers 1-4x with OpenGL since 2026-12-16; ignored with `--renderer soft`).  Memory at 6x / 8x: the VRAM target 72 / 128 MiB and the wide plane
   144 / 256 MiB of GPU memory, host staging 218 / 386 MiB; `--fps` adds up to five more copies of both.  A GPU that
   reports GL_OUT_OF_MEMORY for the wide plane drops to the next factor (8 -> 6 -> 4), a failed host allocation too,
   and a failed `--fps` copy turns the in-between frames off (log lines `[gpu] OpenGL: ...`).  `shims/gpu_gl.c` allocates the VRAM target at (1024N)x(512N) and the wide plane
   at (2048N)x(512N).  The vertex shader already works in normalised coordinates, so only the viewport, the scissors
   (drawing area, fills) and the copies (MoveImage, GP0 80, wide plane -> VRAM) scale by N; polygons get N x N
   coverage and sub-pixel precision for free, lines are drawn N pixels thick.  Texture/CLUT reads stay on the PS1
   texel grid: each 15-bit word is read at the *centre sub-pixel* of its N x N block (sub-pixel N/2, `u_half`), the
   one whose centre is the native sample point when N is odd.  Host writes (LoadImage, CLUTs, `--patch-tex`) are
   uploaded replicated N x N; host reads (StoreImage, `port_vram()` readbacks, the 1x `frame_*.png` dumps) take the
   same centre sub-pixel, so the CPU still sees a native VRAM.  Mask bit and semi-transparency are unchanged.  The
   window blit samples the big target (linear min filter when the window is smaller).  `--dump-frames` also writes
   `hd_NNNNNN.png`, the display area at N x.  N = 1 is the old path bit for bit (GL dumps identical, software
   regression untouched).
   Result (AREA00, frames 2400/3400, N = 3): the 3D parts (ground and hills, bushes, the cut-stone hives, the
   signposts, fences) have clean edges and smooth texture mapping; the 2D sprites (Tombi, NPCs, the HUD, the title
   cards, the painted backdrop layers) are the same pixel art scaled up, with no seams between sprite tiles, no
   UV misalignment and no CLUT errors seen.  The 1x readback of the N = 3 run differs from the 1x run in 0-7 pixels
   per frame (polygon edge rounding), so game logic that reads VRAM is unaffected.  Headless llvmpipe: 3600 frames
   7.0 s at 1x, 32.5 s at 3x (about 4.6x the time for 9x the pixels).  Not done: render-to-texture effects that
   sample what was drawn at N x read only one sub-pixel per texel (DuckStation-style; no visible case in AREA00),
   24-bit (MDEC) frames stay 1x, mask check on semi-transparent primitives still unemulated.
2. **Texture replacement** by hash of the VRAM texture + CLUT: `--dump-textures DIR` writes each distinct
   (page rect, depth, CLUT) the frame samples as a PNG named by its hash; `--texture-pack DIR` swaps in a
   replacement of k x the size, sampled at k x the texel position in the shader (GL only).  Needs tracking of the VRAM
   regions a texture came from (LoadImage rectangles) and invalidation when they are overwritten; Tombi's palette swaps
   (the same 4-bit sheet with several CLUTs, CLUT animation) mean the key must include the CLUT contents, not its address.
3. **Pack generation**: dump with phase 2, upscale with AI (Real-ESRGAN pixel-art models, e.g. 4x
   `realesr-animevideov3` / pixel-art fine-tunes), then manual touch-ups with the gfx editor; alpha (0x0000 = transparent)
   and the semi-transparency bit must survive.  Packs are derived from the game, so they are not committed: only the
   scripts that build them.

### Graphics options: `--crt`, `--aa`, `--texture-filter` (OpenGL, port only, opt-in; 2026-12-16)

All three are off by default and then nothing changes (GL frame dumps at 1x and 4x identical to the build before,
2026-12-16).  They need the OpenGL renderer (`--renderer gl`); the software rasteriser ignores them.

- `--texture-filter bilinear|3d` (`shims/gpu_gl.c`, the VRAM fragment shader): bilinear over the four nearest texels,
  each decoded the PS1 way (page depth, CLUT, texture window), so it works on the 4/8-bit paletted pages.  Every vertex
  carries its primitive's texel box (`a_lim`: u/v min and max), the taps are clamped to it, so nothing bleeds in from the
  next texture of the page; transparent texels (0x0000) carry no weight and the pixel is drawn where the opaque ones
  cover at least half of it (cut-out edges stay binary: VRAM has no alpha); the semi-transparency class (bit 15) is the
  heaviest tap's.  `3d` leaves the 2D sprites sharp: GP0 rectangles and polygons whose texture is mapped without
  rotation or shear (|du/dy| and |dv/dx| below 0.02: Tombi, the NPCs and the HUD are drawn as such polygons).
- `--aa fxaa|ssaa`: FXAA is a pass at the internal resolution into a post target before the window blit (four diagonal
  lumas give the edge direction, the taps along it are averaged; the taps stay inside the display rectangle).  A pixel
  whose whole PS1 pixel (its N x N block) is one colour is left alone: that is pixel art or a texel, not a polygon edge
  (without this test the corners of the sprites' pixels were rounded, Tombi's pupils became crosses), so FXAA does
  nothing at 1x.  SSAA draws at twice the internal resolution (at most 8x) and the final pass averages a 4 x 4 box over
  each window pixel's footprint.  Movies get no FXAA.
- `--crt scanlines|aperture|tv`: the final pass onto the window (also the movies and the wide plane).  Each of the PS1's
  display lines is a beam whose height grows with its brightness (gaussian, in linear light, gamma 2), built from the
  line's colour (its source rows averaged: four reads, so at N x the line is the average of its N rows) and its
  neighbour's; across the line a sharpened linear read.  `aperture` adds R/G/B columns (3 window pixels, 6 from 2160
  lines up), `tv` a slot mask (dark row every 4, staggered per triad), a softer read, a slight barrel curvature and a
  vignette; all add a glow (one PS1 pixel around) and a brightness lift for the dark gaps.
- **OpenGL ES (Android)**: until 2026-12-16 the backend never started on a GL ES context: the VRAM texture was
  specified with `GL_UNSIGNED_SHORT_1_5_5_5_REV`, which ES does not take, the framebuffer came out incomplete and the
  software rasteriser took over (log: `VRAM framebuffer incomplete (0x8cd6)`).  On ES the words now go up as RGBA8
  (`tex_put_words`), and `runtime/sdl.c` asks for an ES 3.0 context on Android (RGBA8 render targets).  On a PC,
  `PORT_GL_ES=1` makes the same ES 3.0 context (Mesa), which is how this was tested: the i386 build and the arm64 code
  give identical window dumps on ES, and ES matches desktop GL within 8 levels per channel.  Not run on a device.
- Where they are chosen: the PC launcher's own *Filters* page (`_build_fx`, OpenGL only); the Steam patcher's
  three rows (`steam_hook.ini` keys `crt`, `aa`, `texture_filter`, passed on by `port2/steam/lrg_hook.c`); the Android
  launcher's own *Filters* page (`PG_FX`, the third tab; with the software renderer it shows only the renderer
  switch). The internal resolution (1-4x on Android) stays on the Picture / Graphics page.
- `--dump-window DIR` writes what the window shows (window_NNNNNN.png, with `--dump-every` / `--dump-from`);
  `PORT_DUMP_POST_VARIANTS=1` also writes the same frame through every `--crt` / FXAA combination (i386 build only:
  the wasm2c host does not pass the environment).  Recipe used: `xvfb-run -a -s "-screen 0 1920x1080x24"`, `--window
  --scale 4 --renderer gl --internal-res 4`, the D-Bus variables of docs/AGENT_GUIDE.md, debug select AREA00 s0,
  frame 1700.  The i386 build and the arm64 code on the PC (`build/wasm/tombi2w`) give identical window dumps.

### RetroArch shaders: `--shader PRESET.glslp|PRESET.slangp`, `--shader-param NAME=VALUE` (OpenGL, port only, opt-in; 2026-12-16)

The user asked for every RetroArch filter, downloadable as in RetroArch, with previews, parameters and a curated
selection (Retro Game Corps' PS1 picks).  `port2/shims/gpu_gl_shader.inc` (included by gpu_gl.c) loads libretro's
GLSL presets (`.glslp`, or one `.glsl` as a single pass) from the libretro glsl-shaders pack
(<https://buildbot.libretro.com/assets/frontend/shaders_glsl.zip>).  The pack is GPL: the user downloads it, the port
never ships it.  Slang presets (`.slangp`): "Slang presets and Hari's 1080p shaders" below.

- What it does, as RetroArch: a chain of passes (`shaders`, `shaderN`, `filter_linearN`, `wrap_modeN`,
  `scale_typeN` / `_x` / `_y` source|viewport|absolute, `scaleN` / `_x` / `_y`, `float_framebufferN`,
  `srgb_framebufferN`, `mipmap_inputN`, `frame_count_modN`, `aliasN`), LUT textures (`textures`, `NAME`,
  `NAME_linear`, `NAME_wrap_mode`, `NAME_mipmap`; PNGs read by texpack.c), `#reference` presets, and the uniforms
  MVPMatrix, FrameDirection, FrameCount, OutputSize, TextureSize, InputSize, Texture, Orig*, PassN*, PassPrevN*,
  Prev..Prev6 (a ring of earlier frames, kept only when a pass asks for one) and the aliases.  The `#pragma parameter`
  defaults, then the preset's values, then `--shader-param` set the parameters; the log lists them.
- Textures are exactly their picture's size, so TextureSize = InputSize and every `*TexCoord` attribute is the same
  0..1.  Row 0 of every texture is the picture's top (RetroArch's convention, so LUTs and bezels read the right way
  up); the last pass flips onto the window.  A last pass without its own scale draws straight onto the picture's
  rectangle in the window; one with a scale draws into a texture that is stretched onto it (`filter_linearN`, N =
  the number of passes, default linear).
- The input is the native frame: the source rectangle box-filtered down to the PlayStation's scan lines (`--internal-res`
  N gives N x N blocks, sampled linearly at their centres), which is what these shaders are written for.
- Never interlaced (2026-12-25, the user: with the zoom out the picture "flickers" under crt-royale-pal-r57shell):
  crt-royale and uborder's crt-nobody bezels take a picture of 289..576 lines for an interlaced one and draw every
  other line, the other half on the next frame; `--zoom-out` 48 and 64 make the PAL picture 304 / 320 lines tall.
  `sh_no_interlace` turns their `> 288.5` limit into `> 999.5` before compiling. The pack's other interlace tests start at
  400 lines, above the launchers' zoom levels. Measured in the Village of All Beginnings (OpenGL, 3x window, nine frames in a row): mean
  difference between two frames 31 levels before, 0.05-0.7 after, at both levels; without the zoom the same picture.
- GL ES: `#version 300 es` for shaders written for 1.30 or later, `#version 100` otherwise (RetroArch's rule), plus
  `precision highp float` in the fragment half, and every `lowp` / `mediump` in the source made `highp`
  (`sh_es_highp`, 2026-12-18: on ES mediump is 16-bit, and crt-royale-pal-r57shell came out teal / green on the
  AYN Thor; Mesa lowers mediump too, so `PORT_GL_ES=1` showed the same tint; with highp 12 presets give the desktop
  picture within 0.7 levels on average); each global `TYPE NAME = EXPR;` that nothing assigns later is made
  `#define NAME (TYPE(EXPR))` before compiling, the pass as written tried if that fails (`sh_es_globals`: GLSL ES
  wants constant initializers for globals, desktop GLSL does not; pal-r57shell.glsl has
  `bool USE_RAW = bool(USE_RAW_param);` and `static float RGB_y = Contrast_static/...;`); `clamp_to_border` becomes `clamp_to_edge`; float / sRGB targets fall
  back to RGBA8 when the driver cannot render to them.  Any error (a file, a compile or link log) is logged and the
  picture is drawn without the shader.  `--shader` wins over `--crt` / `--aa fxaa`.
- `PORT_SHADER_FROM=N` (testing, i386 build only): the shader from frame N on, so that a heavy one can be looked at far
  into the game on a software OpenGL.
- `--shader-preview SRC.png:OUT.png[:WxH]` (for the launchers' previews; with `--headless --renderer gl`): a native
  frame of the user's own game (`--dump-frames`) through the `--shader` preset into a W x H PNG, then the port exits
  (0 = written).  It runs at the end of gl_start, before the game (about 2 s for crt-royale under Xvfb).
- PC launcher (Filters page, `_build_shaders`; logic in `tools/shader_presets.py`, tests `tools/test_shader_presets.py`):
  "Download shaders" fetches libretro's pack into `<app>/shaders/glsl`; the curated picks (`CURATED`: pixel_aa_fast,
  bandlimit-pixel, crt-1tap, zfast-crt, crt-blurPi, crt-consumer, crt-royale, crt-royale-pal-r57shell; the last one
  replaced kawase_glow + zfast-crt at the user's request, 2026-12-16) are tiles with previews of the user's own game (Village of All Beginnings, debug select
  0:0, frame 1700, drawn once headless into `<app>/shaders/previews`, then each pick at 960 x 768 through
  `--shader-preview`; tiles show a part at half size, the big preview a part at 1:1); every other preset is in a list;
  the chosen one's `#pragma parameter`s are sliders (saved per preset in `shader_params`, passed as `--shader-param`,
  the big preview redrawn 0.7 s after the last change).  A pick of two presets is joined into
  `<app>/shaders/joined/<id>.glslp` (RetroArch's "append").  Favourites (the user, 2026-12-16): "☆ Add to favourites"
  beside the chosen shader's description keeps it (curated or from the pack) as a tile with its preview under
  "Favourites".  Settings: `shader` ("off", "cur:<id>" or a pack path), `shader_favs` (a list of those).
- Steam patcher (Shaders tab, `ShadersTab` in tools/steam_patcher.py; docs/STEAM.md section 7): the same pack, picks,
  favourites, list and sliders, the pack in `<game>/TombiPort/shaders/glsl`, the previews drawn by the patched port from
  the Steam `.car` (Rev 0 at 960 x 768, else USA at 960 x 720); the hook passes `--shader` / `--shader-param` from
  `steam_hook.ini`.
- Android launcher (Filters page, `fxShaderRows` / `fxSubPage` in LauncherActivity.java; `Shaders.java`, a Java copy
  of tools/shader_presets.py: the same curated list, parameter parsing and join): "Download RetroArch shaders" fetches
  the same pack into `filesDir/shaders/glsl` (HttpURLConnection + ZipInputStream, members outside the folder
  skipped); "RetroArch shader" cycles None, the favourites and the curated picks with left / right (the help line
  under the page is the focused pick's description); "Add to favourites" / "Remove from favourites" under it;
  "Favourites" lists them (A chooses one); "All shaders" lists the pack's folders, then a folder's presets (A chooses one);
  "Shader settings" lists the chosen preset's `#pragma parameter`s as "◀ value ▶" rows (its step, clamped), plus
  "Default values".  Prefs: `shader` ("" none, "cur:<id>" or a pack path), `sh_favs` (those, one per line), `shp:<choice>` the user's own values
  ("NAME=VALUE;..."); `gfxArgs` passes `--shader` / `--shader-param` (OpenGL only).  The joined preset the
  Java code writes is byte for byte the Python one, and the arm64 and i386 builds draw it identically to the PC
  launcher's preview; RenderTest shots `page_pal_fx_shader`, `_all`, `_folder`, `_params`.
- Android previews (the user, 2026-12-17; `ShaderPreview.java`, `port2/android/shaderprev.c` = libtombishader.so,
  loaded by the launcher process): the port's own gpu_gl_shader.inc compiled on its own against EGL + GL ES 3, a
  pbuffer context per preview, the same steps as `--shader-preview` (`tombi_shader_render`; LUT PNGs decoded by
  BitmapFactory through `ShaderPreview.png`).  The still is the PC's (debug select 0:0, frame 1700): "Prepare the
  previews" (shown while it is missing, PAL game only) starts TombiActivity once with `--headless --frames 1700
  --dump-frames filesDir/shaders/previews` (saves in `preview_saves`; a "clean" marker first, so the run's own end is
  not a crash); the game ends by itself.  With OpenGL ES on and the pack there, the Filters page's rows are narrower
  and a 4:3 panel on the right shows the focused row's preset (else the chosen one, with the user's values): the
  whole picture, drawn by the shader at the panel's size in screen pixels (2026-12-18: the user wanted all of Tombi,
  not a 1:1 part of a 3x picture); one worker thread draws only the latest asked for, cached as `<choice>_<sha1>.png`
  (the key holds the size and an engine revision; a new pack download clears them).  "Make the previews again" (last
  shader row, once the still exists) deletes the still and every preview and makes the still again.  Checked on the PC: the library (Mesa EGL, surfaceless) gives
  the port's ES `--shader-preview` byte for byte for none, crt-1tap (also with a parameter), zfast_crt_geo_svideo,
  pixel_aa_fast, crt-consumer and crt-royale-pal-r57shell; render.py `--shader-pack DIR --shader-still PNG` builds it
  for the PC and RenderTest draws real previews (`page_pal_fx_prev_need`, `_royale_pal`, `_cycle`, `_folder`).  Not
  run on a device (nor the headless still run in TombiActivity).
- New GL imports (gl_wasm.h, host_gl.c, GL_FUNCS): glUniform2f, glUniformMatrix4fv, glGetAttribLocation,
  glVertexAttrib4f, glGenerateMipmap.
- Tested under Xvfb (Mesa) in the Lava Caves (Phoenix Mountain, debug select 3:2), 4x window: zfast_crt_geo_svideo, crt-1tap, crt-blurPi,
  crt-consumer, crt-geom, crt-lottes, crt-royale (12 passes, 6 LUTs), pixel_aa_fast, kawase_glow (8 sRGB passes);
  the arm64 code (build/wasm/tombi2w) gives the same window as i386, GL ES (`PORT_GL_ES=1`) the same within
  precision (mean 0.1 level).  Not run on a device.

**The shader switch (2026-12-22, the user: the off button must not sit in the picker).**  The "None" tile / cycle
entry is gone; each UI has a "Use a shader" switch of its own, first in the shaders' section, and off hides every
other shader control (download, picks, list, preview, parameters; the user, same day). Off keeps the chosen preset and its
values; choosing a preset turns the switch on; turning it on with nothing chosen picks the first recommended one.
PC launcher: setting `shader_on` (missing = the old rule, a preset other than "off" means on; `shader_on()`), the big
preview shows the picture without a shader while it is off. Android: pref `shader_on` (same default), a toggle row
over "RetroArch shader"; `shaderSel()` is the kept preset, `shaderChoice()` what the game gets. Steam patcher: the
ini still says `shader=off` while it is off, and `shader_settings.json` keeps the pick as `sel`.

### Slang presets and Hari's 1080p shaders (OpenGL, port only, opt-in; 2026-12-25)

The user asked for Hari's 1080p shader pack (<https://github.com/Hari-82/Hari-1080p-Shaders-Pack>, GPL: downloaded by the
player, never shipped).  Its presets are `.slangp` over guest.r's CRT shaders (crt-guest-advanced, 13 passes and more).

- `port2/shims/gpu_gl_slang.inc` (included by gpu_gl_shader.inc) turns each `.slang` file (Vulkan GLSL) into plain GLSL
  as text, with no SPIR-V step: `#include`, the `#pragma stage` halves, the uniform and push-constant blocks (a struct
  plus one uniform per member), the varyings (matched by location), `set` / `binding`.  Desktop: the source's version;
  GL ES: `#version 300 es`, scalar swizzles, `fma`, `textureGather`, and on a second try integer literals beside
  floats.  `PORT_SLANG_DUMP=1` prints the source of a shader that fails.
- Semantics: Source, Original, OriginalHistoryN, PassOutputN, PassFeedbackN, aliases (and `<alias>Feedback`), LUTs, each with its
  `*Size`; MVP, OutputSize, FinalViewportSize, FrameCount, FrameDirection, the parameters.  Up to 512 parameters.
- A key written twice in one file: the first one counts, as in RetroArch (Hari's SLOT-A.params has gamma_c2 twice; the
  last one made the picture up to 16 levels darker).
- "05 - Upscaled Internal Resolution" presets get the picture at the internal resolution instead of the native frame
  (their path says so; `port_full_input = true` in any preset does the same).
- Which presets: 01 Standard, 02 NTSC, 03 Edge Smoothing, 05 Upscaled Internal Resolution, 07 Glass: 83.  Four more of
  v2.14 (02 - NTSC, 052 / 060 / 061 / 062) name a `.params` file the pack does not have and are left out.  Not offered: 04 Tate
  (vertical arcade screens) and 06 Bezels (they need two more packs of pictures and up to 100 passes).
- Download (`download_hari`; `Shaders.downloadHari` on Android): the release zip of v2.14 plus the 51 files of
  libretro's slang-shaders those presets use, from a fixed commit, into `shaders/glsl/hari` and
  `shaders/glsl/shaders_slang`.  A button of its own once RetroArch's pack is there; that pack's re-download keeps
  them.  Four curated picks: Aperture Grille, Slot Mask, NTSC and 4x (for an internal resolution of 4x or more).
- Compared with RetroArch 1.18 (glcore) on one frame at 1440 x 1080, 11 presets: at most 4 levels of difference for the aperture
  grille, slot mask, ScaleFX and xBR ones, 7 for glass, 17 for NTSC; PVM and the 05 folder have a mean of about 2 with
  isolated pixels further off (up to 90), whose cause was not looked for.
- Their interlace test starts at 375 lines, above the zoom levels, and the presets with it on use a mode that does not
  alternate lines (`interm = 4`): no flicker with the camera zoomed out.
- Hari's advice is integer scaling: at other sizes the mask can show a moire.

### Texture packs: `--dump-textures DIR`, `--texture-pack DIR` (port only, opt-in)

`port2/shims/texpack.c`. Both off by default: nothing runs and the output is byte-identical (checked with 36 frame
dumps of the usual 3600-frame pad script). Launcher: "Parches y mods" / "Patches and mods", card "Pack de texturas"
(pack folder, OpenGL only) and "Volcar texturas" (dumps to `texture_dump/` next to `data/`).

**What a texture is.** Every host write to VRAM (LoadImage, LoadClut, GP0 A0) is remembered as an *upload* with the
64-bit FNV-1a of its words. A textured primitive samples a box of its page (u/v bounding box after the texture window);
the smallest live upload holding that box is its texture, cut to the 256-texel page the primitive uses (levels upload
several pages in one 448-word LoadImage). Key = FNV-1a(upload hash, depth, offset/size of the page part in the upload,
CLUT words for 4/8-bit). So the same pixels + palette always get the same name, in any area, frame or VRAM position.
Fallback when no single upload holds the box (a page assembled from several uploads): the box itself, key
`sub_` + FNV-1a(depth, size, texels, CLUT). Boxes in VRAM the game draws into (drawing areas: frame buffers, render
targets) are never keyed; parts of an upload overwritten later become holes (boxes over them are not keyed by it).

**Dump layout.**
```
DIR/textures.jsonl              one JSON object per image (appended; stable across runs):
                                file, kind (upload|sub), depth (4|8|16), size [w,h] in texels, vram [x,y,w,h] in words,
                                page [x,y], origin [u,v] of the image in the page, clut [x,y] (-1 for 16-bit), area, section, frame
DIR/areaXX/<16 hex>.png         an upload-keyed texture (XX = GAME.currentArea in hex when first seen)
DIR/areaXX/sub_<16 hex>.png     a sub-box-keyed texture
```
PNG = RGBA8, colours k<<3|k>>2. Alpha: 0 = the word 0x0000 (transparent), 128 = STP bit set (semi-transparent when
the primitive is), 255 = opaque. Each name is written once (also skipped when the file already exists, so several runs
can fill one folder); at most 256 page/palette images per upload and 20000 per run. Every palette a page is drawn with
is its own image (a 4-bit level page often has ~20). Character sprites are uploaded per animation frame: one image each.

**Making a pack.** Copy the PNGs you want to change into a folder (any sub-folders; the area folders are only for
orientation: files are found by name, anywhere up to 8 levels deep) and redraw them at **the same size times an integer
1..16** (2x/4x/8x for HD; width and height with the same factor). Keep the alpha classes: alpha < 64 transparent,
64..191 semi-transparent texel (STP), >= 192 opaque; colours are full 8-bit (not reduced to 15 bits). PNG must be 8 bits
per channel (grey, RGB, RGBA, palette, grey+alpha), not interlaced. Run with `--renderer gl --texture-pack DIR` (best with
`--internal-res 4` for a 4x pack). Untouched files can be left out: the original texels are drawn.

**How it is drawn (OpenGL).** A replacement is its own GL texture (nearest); primitives using it carry it in their batch
state, and the fragment shader maps the texel (u, v) plus its sub-texel position into the image by its scale, so partial
boxes, flipped / scaled sprites, texture windows and 4/8/16-bit pages all line up. Texels outside the image fall back to
VRAM. A palette change (palette animation, flashes) gives a key the pack does not have: the original is drawn.

**Full dump from the disc files: `tools/dump_all_textures.py`** (launcher: card "Pack de texturas (HD)", button "Volcar
todas las texturas"; ~15 s, ~1400 images, ~14 MB). No game run: every GRPX page of every load list (read from `data/` through
`tools/area000`, the file table from `data/manifest.txt`) cut at its texture pages (4-bit: 64-word columns, 8-bit: 128 from the
upload's 64-aligned column, rows 0/256; bpp from `vram.pair_cluts`), and every WPP sprite frame, as **palette PNGs** (CLUT
indices + a representative palette) named `<descripcion>__r<16 hex>.png` in readable folders (`Zonas/NN Nombre/{Escenario,
Objetos y enemigos,Sprites/<file>}`, `Personajes/Tombi`, `Interfaz/..`, `Pantallas/..`, `Comun/..`) with `textures.jsonl` and
`LEEME.txt`. The `r` key is texpack.c's key without the CLUT: FNV-1a(FNV-1a of the words LoadImage receives, depth, page part);
the port tries the exact key first, then the `r` key (`use_any`). An `r` image saved as a palette PNG (any bit depth) is applied
with the **live** CLUT (one GL texture per palette seen, cached by CLUT hash), so one image covers every palette of the page;
an RGB/RGBA `r` image is drawn as is. Every SPR part (object/enemy atlases via `vram.infer_base`, WPP frames with their part
CLUT through `vram.wpp_clut`: Tombi's legs are row 481) is also written as its own crop `<label>__r<key>_U_V_W_H.png` with its
real palette (folders `<page> - sprites`, `Partes con su paleta`; ~13000 crops, ~1 min, ~70 MB); the loader pastes crops
(indices, or RGBA colours) over the `r` page image or the original indices read from VRAM, at the crops' scale. Any prefix ending in `__` is allowed before a key. Checked: a 2x pack of the static dump
with striped indices replaces scenery, Tombi, HUD and NPC sprites in AREA03:1 / AREA00:1 with correct colours; 422 of the 460
images the port dumped at run time in the title + 4 rooms have their `r` key in the static dump. Gaps: uploads the game builds
or modifies before LoadImage (e.g. AREA00 `A002` pages at 576,0, some 8-bit room backdrops such as AREA09:2) do not hash like
any disc file; for those `--dump-textures` while playing (exact per-palette keys) or `--runtime` (headless sweep of every
room / menu / item, slow) remain. The index of `--dump-textures` now also carries `upload` (hash) and `uprect`.

**Limits.** The software renderer only dumps. Textures the game generates by drawing (render-to-texture effects) and
MDEC movies are not textures here (the intro landscape is a movie). A replacement with partial alpha is thresholded, not
blended. Changing a texture's pixels by a sub-upload keeps the larger upload's key for boxes outside the changed part.
Debug: `TEXPACK_LOG=1` prints uploads, invalidations and unkeyed boxes.

### `--wings-glide JPDEMO_DIR --wings-pre9 PRE9_DIR`: the Japanese demo's top-down Charity Wings glide (2026-11-10)

Lost content restored as a reconstruction (docs/CUT_CONTENT.md "Lost: the top-down Charity Wings glide"), its own
switch (it does not need `--cut-content`): using the
Charity Wings in a top-down area runs I0NFO2 `topdownPlayerDropExitStep` (Tomba rises 20 ticks, fade, room left).
With the option, `port2/runtime/wings.c` swaps the player's sprite tables for that step: copies of the area's own
retail tables (`WPP_DATA[2]` and the player's `d3c`) with the three demo frames appended after the last entry (frames
77-79 of the demo's overhead Tomba, arm raised; WPP data from `JPDEMO_DIR/AREA08/D002.000` +0x3FA28, SPR parts from
`AREA08/D003.GAM` unpacked with the game's own `lzDecompress`), so every other object drawn from WPP slot 2 (Baron
riding along, the player's own other indexes) keeps its frames, with a port script (our frames 0 1 2 1, 8 ticks each), uploads the feather texels of the PrePre Vol. 9 resident item page
(`PRE9_DIR/TOMBA/A00002.GAM`, 4 bpp 256 px wide, frames at (224,104) 24x24, (200,80) 24x16, (216,64) 16x16; checked
byte for byte against the JP demo's copy `SYSTEM/A00000.GAM`, 512 px wide) over retail's at the same place of tpage
0x14 (VRAM 256,256), and draws them through retail's resident item table (frames 159-161, CLUT 0x7AD6) as one more
POLY_FT4 after the player's parts, one ordering-table slot nearer, turning like a
rotor (8 phases, 2 ticks each, the mirrored phases by swapping u). The quill end sits 1 px above the hand's top pixel
(hand at (22,2)/(22,1)/(22,1) of the frames, quill ends (2,22)/(2,14)/(7,14)). Hooks: `port_wings_begin` at
`topdownPlayerDropExitStep` state 0 (substep 0 = the wings), `port_wings_land` at `topdownPlayerLandStep` state 0 (the
drop from the sky into the destination area, the same glide down until the feet touch the ground; that step is the
arrival from above in every overhead area, which the wings flight is), `port_wings_draw` at the end of
`topdownDrawRotatedSprite`; the same three hooks in the other two overhead engines, I0NFO (AREA02 s0, the Dwarf
Village: `overheadPlayer*Step`, `overheadDrawRotatedSprite`) and I0NFO3 (the tunnels: `tunnelPlayer*Step`,
`tunnelDrawRotatedSprite`) (port/fixes.txt). The tables are restored once the player leaves the step they were set in.
**Side view** (2026-11-10): the same for the side-view player, with PrePre 9's orphan script 0x800124A8 (frames 282-284
of `PRE9_DIR/TOMBA/AREA01/A007.000`, parts of `TOMBA/AREA01/A008.GAM` +0x14A0: kneeling with the fist raised overhead,
10 ticks per frame, 282 283 284 283; the user's pick among the 20 orphan scripts): `port_wings_side_begin` at
`playerEventStepRiseFadeOut` state 0 (substep 0 = the wings), `port_wings_side_land` at `playerEventStepDropIn` state 0,
the retail air spin (`playerAirSpinToFall`) and the per-frame `PlayerSetAnimIfChanged(o, 4)` (the jump anim, which
put retail's jump frames back under the feather) skipped while it runs, `port_wings_draw` at the end of
`drawPlayerSpriteDefault` (WPP slot 0; the facing bit of the frame index mirrors the hand like the drawer does; fist top
at (20,7) / (21,7) / (13,7)). `wings.c` keeps the two sets in one table (`SETS[]`). Tables are restored when the step ends; after a room load (which
replaces both) nothing is written back. Launcher: *Cut content* page, own card with its checkbox and two disc-image
fields (JP demo, PrePre 9;
.bin/.cue/.iso/.chd, or inside a .zip/.7z like the game's); picking one checks the serial (SLPM-80165 / PCPX-96093)
and pulls just the files above (JP demo: `AREA08/D002.000`, `AREA08/D003.GAM`, `SYSTEM/A00000.GAM`; PrePre 9:
`TOMBA/A00002.GAM`, `TOMBA/AREA01/A007.000`, `TOMBA/AREA01/A008.GAM`) out of the image into `.wings/jpdemo/` and
`.wings/pre9/` next to the launcher (a file missing from an older extraction is pulled again at start when the image is still there)
(`extract_disc_files`, the same ISO walk as `extract_main0`; a .zip/.7z of the disc's loose files works too, its
members are taken as they are by `extract_archive_files`), with a status line under each field (checked and ready, or
why not; a path typed in is checked on Enter); the folders are passed only when the checkbox is on and both are there.
Android launcher: Options reorganised into six categories by topic (2026-11-10: *Game* with language, translation,
intro and the cheats; *Cut content*; *Picture and screen* = graphics + second screen; *Controls*; *Disc and saves*;
*Launcher and debug* with the launcher language, library style, debug menu and log; `LauncherView.optCats` /
`optGroups` / `group`, one method per row group). *Cut content* (one tick per cut-content item, the glide switch and the two
image rows; picking an image reads the files it needs through disccheck.c `nativeReadFiles`, or a .zip of loose files
through `DiscArchive.members`, into files/wings/<disc>/ after the serial check; the APK's arm64 game is the same
runtime/wings.c through wasm2c). The
files are the user's own discs, nothing is shipped; without them the step is the retail one. The early-title folder field was removed from the launcher (the
`--early-title` option stays in the port). Checked
headless in AREA08 section 0 and AREA02 section 0 (debug select 8:0 / 2:0, the dialogue dismissed, the item use started
with the pokes the panel's warp path uses: PLAYER+4..6 = 1, 0x30, 0 and GVARS_USE_ITEM_PENDING/ID = 1, 7): Tomba rises
with the feather spinning in the raised hand through the fade, and drops into the next room the same way. Not tested on the device (PC headless only); Android launcher not wired.

### Tombi! 2's 3D Tomba: `--tomba3d TOMBI2_DISC` (port only, opt-in; 2026-12-26)

Draws Tombi! 2's polygon Tomba in the place of the first game's sprite.  `TOMBI2_DISC` is the player's own Tombi! 2 disc
(the USA SCUS-94454, European SCES-02147 and Spanish SCES-02687 ones give the same frames: an image, 2352 or 2048 bytes a sector, or a folder with its extracted files); model and
texture are read from it at start and nothing of it is in the repository.  Without the option, or when the disc
cannot be read, the game draws its sprite.

- `runtime/tomba3d.c`: the disc reader; the model (21 parts, GT3 / GT4) and MAIN.EXE's part tree (found by signature).
- `runtime/tomba3d_poses.inc`: a pose for each of 344 drawings (WPP frames) the first game has of Tomba (285 of its scripts, 59 only its code starts:
  standing after a landing, reaching for a ledge, punches, swimming; `EXTRA` in the fit's drawings.py; 100 has none and keeps the pose before it): the turns of
  the 15 parts, place, eyes, mouth, open hands or fists.  They are fitted to the drawings by
  `tools/tomba3d_fit` (`run.sh` says how: the model is drawn as classes of colour over the drawing and turned joint by joint
  until the two agree; the second game's poses only say how joints bend; `views.txt` and `hints.txt` are the hand's part).
  Until 2026-12-26 each script was paired with the most alike animation of the second game: arms and faces did not
  match (the user: "los brazos no cuadran con la pose muchas veces y las expresiones faciales tampoco").
- The pose is the one of the drawing shown (`wanted()`), on its way to the next one's in the step's last four ticks; the
  model goes half the way to it each frame.  To another posture (`apart()`: a part turned by more than 56 degrees) it goes 0.85 of the way, and
  looks ahead only in the last two ticks and half way; turned round it is the other way at once: before, it was 2-4 frames behind the sprite in
  jumps, landings and turns (frame-by-frame review of the Phoenix Mountain run, 2026-12-26).  Blends are of quaternions; the arms blend by where each bone points, seen from
  the body (`mix_arm()`), and no arm or hand is turned about its own length (`arms()` in the fit and the table): before,
  the hands spun round the wrist between two drawings (climbing above all; the user, 2026-12-26).  The legs have a leg's
  joints (`tools/tomba3d_fit/legs.c`: the knee a hinge, the foot hardly turning on its shin, a hidden leg like the seen
  one): before, one foot danced in the jump (68 to 69: 65 degrees against the other's 30; the user, 2026-12-26).  Facing left the pose is mirrored, as the
  sprite.  Frames 346-355 (burnt) are other drawings darker, 339 (the skeleton) is 338 in green.
- The Japanese game has 366 drawings in another order: `drawing()` has the table between the two (found by comparing
  AREA00/A005.000 with the European A004.000).  About twenty drawings are only in that game; the pose before them stays.
- `PORT_T3D_SHOW=3200` starts script n at frame 3200 + 48 n, with or without `--tomba3d` (the player standing still).
- Hook: two lines of `port/fixes.txt` in `drawPlayerSpriteDefault`.  The sprite's parts are worked out and not linked; a
  marker packet takes the model's place in the ordering table (it must be under 16 MB: the primitive buffer, not .bss).
- `shims/gpu.c` `port_t3d_draw`: T1 leaves no VRAM free, so a 64 x 195 word rectangle at (0, 0) is swapped for the model's texture
  while its triangles are drawn, then put back.  With `--internal-res` the corners keep their part of a pixel.
  That is the software renderer.  On OpenGL the model has a texture of its own (`gpu_gl.c` `port_gl_model_texture`, found again by its
  contents, 64 kept; `PortTexRep.idx` 2, `u_reps` 3 in the shader) and VRAM is not touched, since 2026-12-26: the swap took a `glReadPixels` and
  two uploads into the texture being drawn into for every model of every picture, and at 4x a Snapdragon 8 Gen 2 (the user's Retroid
  Pocket Nova, 0.9.18, crt-royale) fell from 60 to about 20-28 pictures a second.  The pig's or bird's CLUT is read back from the GPU only when the GPU has drawn
  over it (`port_gl_mirror_fresh`).  **Never read VRAM back in the middle of a picture on OpenGL**: a PC hardly notices, a handheld does; the
  exit line of `-v` counts readbacks, uploads and model textures.  `PORT_T3D_VRAM=1` (i386 only) forces the swap, to compare; `PORT_GL_ES=1` runs the
  Android path on a PC.
- The look is brought near the first game's (the user's choice): `restyle()` in `tomba3d.c` recolours the palettes with the
  sprite's hair, skin and shorts colours, lifts the locks at the sides off the ears, takes the armlet off and makes the head
  a little bigger (`HEAD`).  The body, arms, legs, hands and feet are the second game's own meshes at their own size: the
  user turned down made ones (2026-12-26, "no rehagas los brazos y las piernas, solo adapta el movimiento").  The ponytail
  (parts 15, 16) is left out.
- The face is drawn (`draw_face()`) after the sprites: eight kinds of eyes and, as a rule, no mouth, a small hole, a
  wide one, a laugh or an open one (part 18, its chin lowered), each with or without teeth as the drawing has them (`B...`:
  the same texels with a palette whose teeth are black).  He has ONE eyebrow, right across both eyes (`brow()`; the user:
  "Tombi es unicejo"), arched over each: a straight one looks angry, so only `FROWN` has it.  Where the sprite's eyes pop out (drowning 61-64, knocks 283-294, 66-67) they are two balls over the
  head (`make_balls()`); which one goes with which drawing is in the poses' table.  A model
  built whole from scratch after the sprite was tried and rejected by the user (2026-12-26).
- `--fps` (`shims/hfr.inc`): the model's triangles keep their part of a pixel in the recording (`HF_SUB`), are only paired with the
  same face of the frame before, and the swap of its texture does not count as rewritten texels (it refused the
  blend of the whole picture).
- Launchers: one switch for all of Tombi! 2's 3D models since 2026-12-27 (the user: "Mete todos los modelos 3D en un mismo botón"),
  setting `models3d`: it passes `--tomba3d`, `--pigs3d` and `--birds3d`, each when its files are there.  Up to 0.9.18b each had its own
  switch: settings from then turn it on when any of the three was.  PC, *Mods* "The second game's 3D models" (`port_launcher.py` `WINGS_DISCS["tomba2"]`, texts in `port_launcher_t3d_lang.py`);
  Android, *Extras* (`LauncherActivity` `TOMBA2`).  Both pull MAIN.EXE and CD/TOMBA2.IDX / .DAT / .IMG out of the player's
  image (any release, checked by those files) and pass that folder.  `render.py --test tomba3d --discs DIR` runs the Android side.

- `runtime/tomba3d_drops.inc`: the drops of water of drawings 340-345, where he shakes himself dry (place and size only,
  found by `drawings.py`), drawn as flat white quads at the sprite's place.
- What the user said the drawings are (2026-12-26): 61-64 drowning (he cannot swim yet), eyes out and no teeth; 253-268 crying; 71-73 biting a pig, teeth seen; 188-191 and 280-282 laughing;
  130-134 bent forward and frowning; 340-345 shaking off water.

- The attacks (139-168) are among the drawings only code starts.  Their pose is taken whole at once, without a blend: the cord starts at
  the model's hand in the picture the weapon is thrown in.

**Weapons** (`runtime/weapons3d.c`, with the same option): the Grapple and the GrappleJack, which are sprites in the first game, are
drawn as models of the second game's resident set, in the colours of the first game's sprites.  The three boomerangs are
polygon models in the first game already and are left alone.  The flail keeps the first game's sprite and cord: it is a sprite in
the second game too (the user's choice, 2026-12-26; a made-up one, from the Doka Pin's ball, is in the branch's first commit).

- Grapple = part 13 (the second game's Grapple), thicker.  GrappleJack = part 21 (its Doka Pin, a spiked ball with a point), the point
  shortened and turned back, where the sprite has its claws.  The six spikes are longer and their blades cross (each was
  one flat blade, lost to sight from its edge).
- The cord is a tube made here, from the model's hand (`port_tomba3d_hand`) to the weapon: taut, waving or in coils by the hand, as the
  sprite's three drawings.  It is only there when the sprite's is.
- Hook: three lines of `port/fixes.txt` in `drawWeaponObject`; a marker packet as the model's own (`shims/gpu.c`
  `port_weapon_draw`), its triangles made when the list is drawn, once Tomba's hands are known.  Trails, sparks and the icon in the
  corner are the game's.

**The trousers and his hair** (2026-12-27, the user: "tombi tiene siempre el pantalón verde aunque realmente lleve otro equipado").  The
sprite never changes with the trousers put on; its palettes do: one for the head and arms (the player object's `+08`), one for
the trousers and legs (`+C4`), picked from `DAT_8007A024` by the Normal, Jumping, Dashing and Flash Pants (green, purple, grey, red); the
first one by the Jewels of Fire, Water and Wind (hair red, blue, green); both turn grey with the Psychic Fish and after biting one kind of enemy (`GCD.bcf06`, src/playerBittenJumpType03.c).  The marker
now carries those two palettes' ids, and `port_tomba3d_texture()` paints the model's palettes from the colours they have in VRAM
at that moment (`classify()`: each colour of the model's is a place between two tones of the sprite's hair, skin or cloth), so the model changes in
the same picture as the sprite.  With the Normal Pants the colours are exactly the ones it had before.  The cut of the shorts stays the model's.

**On the bike of the Motocross Course** (area 6 section 0, 2026-12-27).  There he is no player sprite but an object of layer 3
(type 0x3B, `src/x006/updateMotocrossRider.c`, its movements started by `motocrossBikeRide` and the jump steps) with 20 drawings
of his own, 25 to 44 of the area's sprite table 0x36: leaning on the bike, legs in the air, the jump, thrown forward, the
fall flat on it.  None is one of the biting ones.  Each has its pose, fitted the same way: drawings 370-389 of `tomba3d_poses.inc`
(`RIDER` = 345 more than the table's; the sprites look left, so `drawings.py` turns them over).  Hook: `port_tomba3d_rider()` in
`drawObjectSpriteRotScaled` (`port/fixes.txt`; category 3 is drawn there, not by area 6's own drawers), told by the type, the drawing and the
two palettes 0x7C49 / 0x7C09, which the game fills for the trousers and jewels as elsewhere.  The size is the
sprite's (`d64` and the distance), a little more because that drawer widens each part by a pixel and a half.
Test: `--poke 1250:8009C960:6:2 --poke 1250:8009C962:0:2`, cross every 40 frames from 1650 to 2590 for the talk, right held from 2620.

Not covered: the top-down towns and the other player types (turned sprites) keep the sprite; the
Charity Wings are not on the model.

### Tombi! 2's 3D pigs: `--pigs3d TOMBI2_DISC` (port only, opt-in; 2026-12-26)

Draws Tombi! 2's generic pig in the place of the first game's generic pigs, in the colours of each sprite.  The disc is the
same as `--tomba3d`'s (read by the same functions of `runtime/tomba3d.c`); without the option, or when the disc cannot be
read, the sprites are drawn.

- `runtime/pigs3d.c`: the model comes from area A00 of the second game (mesh group 22, poses group 23, the part tree found by
  its first values in BIN/A00.BIN).  The mesh is the disc's, unchanged (the user's choice, 2026-12-26: a version reshaped after
  the sprite is in commit e10f37b).  Its palettes are repainted from the 16 colours of the sprite's CLUT at the moment of drawing
  (`PINK` / `PURPLE`), so palette effects reach the model too.  `load_texture` changes three things in the texture: the vest is
  open down the front, it has no buttons, and the eyes have no dark line round them.
- The poses are kept and blended as quaternions: a blend of the disc's angles swings a part round between two poses that are
  nearly the same.  The port links no libm: `sqrtf` and the like compile and link, but call a stub and give NaN.
- A pig is known by its sprite bank, a sum over the rectangles of four frames: KOMA (areas 0, 1, 4, 7), MOUNT (area 3), TOWN (area 6,
  the motocross), WINGS (area 3 section 2, the only one drawn with wings; `wings()` spreads them for them to show face on, and the colours come from
  the body's palette whichever part of the sprite is first).  Another character in the same bank has another CLUT.
- `runtime/pigs3d_map.inc`: which poses stand for which frames.  A frame that is not listed (dust, other characters) stays a sprite.
  `fork` says how the fork is held (over the shoulder, level, upright on the ground), flat to the screen as in
  the sprite; `look`, how the head is turned on the body in each frame (pigs that look about; for the angry ones, `ANGRY`, how far apart the legs
  are); `sink`, how much lower it stands behind what is before it (the hole in the rock).  Face on and from behind the picture is turned over
  (`flip`), as the sprite is, not the pig: the fork stays on the sprite's side.  A pig Tomba lands on is under him, his way round, at once.  Creeping is no animation of
  the second game: `CREEP` in pigs3d.c has one line for each of the sprite's twelve drawings (twist, nod, hand, where each foot is),
  `creep()` puts the parts there and blends from one to the next; the near and far legs change sides with the pig.  Lying on the belly is not one
  either (its pig props itself on its arms): `LIE` / `lie()` in the same way, 31 drawings, with the body, the chin, the hands and the feet
  rested on the ground by the meshes' lowest points; in the map such a line has `LYING` and the first line of LIE.  Frames 102-105 are the crawl
  (`src/komaPigSubtype00Step.c`, state 5: the sleeping pig wakes and drags itself towards Tomba; the first pig of the game does it).  The open eye
  is painted anew in `load_texture` (`EYE`, four times as fine, under the palettes), because the second game's has a frowning lid; it goes over
  the forehead's and cheek's faces next to it (`over_eye`), so that it is round from the side too.  `SCALE` (0.162) makes
  the model as tall as the sprite, crown to feet, and `FORK_SIZE` the fork as long as the sprite's.  The second game's pig does not fly: `lean` tips it forward and keeps the head up and the fork level.
- Launchers: the one switch of the 3D models (above), from the same folder plus BIN/A00.BIN; a folder extracted
  before this still gives the 3D Tomba.  Picking the disc turns the switch on (PC: when files were missing).
- Hooks: `port/fixes.txt`, one line in each of the four `drawObjectSprite*` (the USA game's fourth is `func_80049994_scus94236.c`) and
  the two sprite drawers of area 6.  The sprite banks are the same in the PAL, USA and Japanese games.  A marker packet, as with
  `--tomba3d`; `shims/gpu.c` `t3d_tris` is shared by both.
- `--fps`: blended as `--tomba3d`'s triangles; a pig that is new or turned over since the picture before is not blended (`HF_SPUN`), a
  straight line between the two would fold it up.
- `PORT_PIG_LOG=1` prints each pig drawn; `PORT_PIG_SHOW=FRAME` holds the pigs still from FRAME and shows their bank's frames one after
  the other, 8 pictures each, with or without `--pigs3d`; `PORT_PIG_LIST=2,14,18` only those.

Not covered: the tribe with spears and shields of area 10 (another body) and the evil pigs keep their sprites.

### Tombi! 2's 3D Kokka bird: `--birds3d TOMBI2_DISC` (port only, opt-in; 2026-12-26)

Draws Tombi! 2's red Kokka bird in the place of the first game's (area 0 only, layer 2 type 8, `src/updateRedBird.c`; one in each
of sections 0, 1 and 2), in the colours of its sprite.  The disc is the same as `--tomba3d`'s, read by the same functions;
without the option, or when the disc cannot be read, the sprite is drawn.

- `runtime/birds3d.c`: the model comes from area A04 of the second game (mesh group 21, poses group 22, the part tree found by its first
  values in BIN/A04.BIN); group 20 is the blue bird (below).  The mesh is the disc's, unchanged.  The palettes are
  repainted from the sprite's CLUT at the moment of drawing, so the darker one it has behind Tomba reaches the model.
- `runtime/birds3d_map.inc`: a line for each of the sprite's drawings, with the poses that stand for it and what is turned besides (the way it
  faces, lean, look, neck and head, beak, wings let down, swung back or one held out, legs drawn up).  A line is where the figure is
  half way through that drawing's time; it goes from one to the next as quaternions, and over a few pictures when the script changes.  The eyes
  (seated, the feet) are put where the sprite has them.  The second game has no pose with the wings folded: they are let down by
  `FOLD` and made a little smaller.  Frames 74-81 have no line (unused by the game's scripts) and stay a sprite.
- Hook: `port/fixes.txt`, one line in `drawObjectSpriteRotatedFT4`, the drawer that only this bird uses; it calls `port_pigs3d_draw`,
  which asks the bird first.  A marker packet and `t3d_tris`, as the pigs.  `PORT_PIG_LOG=1` prints `BIRD` lines, `PORT_PIG_SHOW` /
  `PORT_PIG_LIST` work on it too.
- **The Haunted Mansion's blue Kokka bird** (2026-12-27; area 4, layer 2 type 0x1E, `src/x004/blackCrow*.c`): the same option draws the
  second game's blue bird, mesh group 20 of the same A04, with the same poses.  `birds3d.c` has a `Kind` for each bird (mesh, tree, texture
  rows, palettes, eyes, scale) and knows them by their sprite banks (`port_birds3d_is`).  Its drawings are in `runtime/birds3d_blue.inc`;
  the scripts of frames 16-23, 44-57, 70-72 and 83-104 are never started by the game's code and stay a sprite.  In flight its wings are longer
  than the sprite's, because the body is as big as the sprite's and the mesh is not changed.  A negative `JAW` shuts a pose's open beak.
  Its colours were measured on the screen against the sprite: `port_birds3d_draw` gives it a flatter vertex light than the red one's.
  Perched, the wings go all the way down (`FOLD` 182, the elbow bent back as much).  Tomba beside a perched one: area 4 section 2 with
  `--poke 1600:800A604E:FC60:2 --poke 1600:800A604A:258:2 --poke 1600:800A6052:168:2`; among flying ones: section 1, `FD20`, `2BC`, `168`.
- **The parrot of the Old Tree Hill** (2026-12-27; area 10 section 2, layer 2 type 0x4E, `src/x010/updateParrot.c`): the same option draws the
  second game's parrot (area A07, mesh group 31, poses group 32, the part tree from BIN/A07.BIN).  It has 9 parts against the Kokka's 16:
  they are put in the places of the same parts (`PARROT_AT`), with a neck of no length for `BOW` and `LOOK`.  Its drawings are 14-25 of a
  sprite bank whose first 14 are another character, which keeps its sprite (`runtime/birds3d_parrot.inc`).  Colours: its greens become the
  sprite's blue, the wings' reds its yellow and the tail its red; the second game's lids are painted open (`open_eyes`), the mesh is not
  changed.  Without BIN/A07.BIN only the parrot stays a sprite.  To see it: area A section 2 with
  `--poke F:800A604A:340:2 --poke F:800A604E:FEC0:2 --poke F:800A6052:B4:2` for F = 1602 to 1693 in steps of 13 (Tomba lands under it).
- Launchers: the one switch of the 3D models (above), from the same folder plus BIN/A04.BIN and BIN/A07.BIN; a folder extracted before this still gives the 3D Tomba
  and the pigs, and the disc is picked again for the bird.
  "Update 3D models" (2026-12-27; Android: under the disc's row once it was picked; PC: under its field) reads the files again from the
  image picked before, or asks for it when it cannot be read (Android remembers it only from this version on), and turns the
  switch on (PC: when files were missing).  On Android the disc's row says when models are missing, and turning the switch on without all the files does the same as the button.

### `--cut-content[=LIST]`: one switch per item (2026-11-10)

`port_cut_content` is a bit mask: `--cut-content=boatman,letter,board,berries,bubble,titles` picks items (1 boatman's
extra lines, 2 the AREA03 letter sign, 4 the AREA05 notice board + extra save points, 8 silver / golden berries, 16 the
big "?" bubble, 32 the event titles PAL left empty); `--cut-content` alone is every item (0xFF), `all` too. Each hook
in port/fixes.txt and runtime/main.c tests its own bit; the debug menu toggle sets 0 / 0xFF. The PC launcher's *Cut
content* page shows one checkbox per item (`cut_i_<name>` settings; a settings file saved with the old single switch
on means every item) and passes the plain switch when all are on. The early title (`--early-title`) and the wings glide
(`--wings-glide`) no longer need `--cut-content`.

### `--cut-content`: signs (notice board, extra save point) and the sign box fix

`--cut-content` (launcher: *Cut content* page) now also adds the CONGRATULATIONS text of the AREA05 notice board (the board itself can be read in the original game: checked by playing, 2027-01-01) and adds the AREA06
Mermaid's Singing Rock save point (docs/CUT_CONTENT.md, Restored). Both go through one port hook on sign set-up,
`port_cc_sign` (port2/runtime/main.c, rule in port/fixes.txt on `updateL4Type1AObject`): the board sign that
`spawnNpcSet09` places (AREA05 s1, depth 90; once thought out of reach) is moved to depth 117, within reach of the ledge the board stands on (walked at depth 144; until 2026-11-17 it was moved down to the ground under the board and read from the lower lane, which the user rejected: the board is read standing by it), and
`port_cc_saves` lists port signs spawned next to an existing sign (area, section, anchor subtype, offset, text group
and line; subtypes 0x40+i, their text set by `port_cc_sign_text`). `-v` logs each spawn/move, `-v -v` every sign set
up. Check: `--cut-content --skip-movies --poke 900:1F8001B4:1 --poke 1250:8009C960:5:2 --poke 1250:8009C962:1:2
--pad-script 1000:start,1300:circle:3,2400:left:20,2500:up:60,2540:square:3,2700:cross:3x10/150` (MISSING MOUSE, then
the event-46 title; add `--poke 1250:8009CEED:2:1` for CONGRATULATIONS + ADVENTURER WANTED and event 49); AREA06 s1:
`2100:right:68,2300:up:60,2340:square:3,2500:cross:3,2650:cross:3,...` saves a block named "La roca de la sirena".

Not tied to the option: `showMessageBox` is matched as `void` (on the console `$v0` still holds openMessageBox's box),
but `updateL4Type1AObject` keeps that box to see it close; natively it got NULL, so every sign stayed in its read
step after its text (its close code, and the events 0x25/0x2E/0x31 it starts, never ran). port/fixes.txt now makes the
port's `showMessageBox` return the box.

### `--noclip`: walk anywhere in the tunnels (port only, research)

`--noclip` turns off everything that stops or moves the player in the top-down tunnel engine (I0NFO3, AREA02 section 3):
wall tiles (`tunnelCollideMapTile`), the one-way gates (`tunnelClampPlayerToGates`), pushes from actors and objects
(`tunnelResolveNpcContact`), the slide zones (`tunnelCheckSlideZone`), the trigger tiles (`tunnelCheckTileTrigger`, so no
tunnel events start) and the five exits (`tunnelSectionStep`). The camera follows as usual. The hooks are `#ifdef PORT2`
in those files; the console build is unchanged. The player is still clamped to x 90..1750 by the engine; y is not
clamped (the map covers y -0x540..0). Square makes the walk faster (2.5 px a frame). Example, a full serpentine sweep
from the debug select:
```
build/port2/tombi2 --headless --noclip --skip-movies --frames 11100 -v --poke 900:1F8001B4:1 \
    --poke 1250:8009C960:2:2 --poke 1250:8009C962:3:2 \
    --pad-script 1000:start,1300:circle:3,1600:down+square:140,1750:left+square:370,2130:right+square:675,2815:up+square:48,...
```
(used for the B301.000 glyph sheet check, docs/CUT_CONTENT.md). It has no effect outside the I0NFO3 rooms.

### `--crawler-patrol`: the caterpillar's unused route (port only, research)

`--crawler-patrol` makes the green caterpillar of AREA01 s2 (Wobbly Wharf, X001 `updateSegmentedCrawler`) run the unreferenced
`segmentedCrawlerWander` instead of `segmentedCrawlerMove`. With the flag the caterpillar goes down, runs right to h 0x551, turns, runs left to h 0x118,
turns to face right and stops for good. Retail loops between the two limits on two lanes. The hook is two lines of
`port/fixes.txt`, and the game is unchanged without the flag. Background, renders and a GIF: docs/CUT_CONTENT.md "Unused patrol routes".
```
build/port2/tombi2 --window --crawler-patrol --skip-movies --poke 900:1F8001B4:1 --poke 1250:8009C960:1:2 \
    --poke 1250:8009C962:2:2 --pad-script 1000:start,1300:circle:3
```
The first caterpillar appears about 12 s after the room loads, in the canopy above the bridge. It walks above the normal view, so the debug
menu's Fly line helps to follow it.

### `--log-anim [FILE]` and `--log-anim-force CAT:TYPE,...`: animation-script logger (port only, research)

`--log-anim` watches the animation-script pointer of the game objects (TObj +0x24) after every main-pool update and in the animation helpers
(`AnimLoadDuration`, `AnimJump`, `AnimAdvance`, `AnimAdvanceWithBox`, `tickAnimationFixedRate`), and the frame every visible object draws
(`drawObject`). A pointer inside one of the unreferenced scripts of docs/CUT_CONTENT.md "Unreferenced animation scripts" prints `[anim] HIT`;
the first update of each object prints `[anim] OBJ` (slot address and position, for `--poke`). At exit every distinct script address and frame
per overlay / room / category / type goes to FILE (or to the log). `--log-anim-force CAT:TYPE,...` (implies `--log-anim`) also cycles every
object of those types through b04 1..3 x step 0..11, one combination every 110 frames, to run each branch of its update switch: the forced
states can do anything, research only. Code: `port2/runtime/animlog.c`, hooks in `port/fixes.txt`; the game is unchanged without the flags.
```
build/port2/tombi2 --headless --skip-movies --frames 5800 --poke 900:1F8001B4:1 --poke 1250:8009C960:9:2 --poke 1250:8009C962:0:2 \
    --pad-script 1000:start,1300:circle:3 --log-anim-force 2:21 --log-anim jelly.txt
```

### Collision view: `--show-collision` (port only, opt-in)

`port2/runtime/colview.c` draws the collision data over the game (launchers: *Mods* "Show collision" on the PC, the
*App* page on Android). In the game loop (`port_colview_tick`, called from `port_debug_tick`) it reads, for every path
position within 420 units of Tomba, the WHM column of his depth plane through the game's own `getCollisionPlaneAt`
(docs/FORMATS.md "WHM") and the boxes (`+0x6C..0x72`, as `boxesOverlapFlipAware` uses them) of the 200 objects of
layers 2-5 (`OBJECT_POOL`, `PORT_A_OBJECT_POOL` of `port_version.h`) and of Tomba. Each point is projected as
`drawObjectSprite` projects a sprite: the camera matrix at scratchpad 0xC0 (`VIEW_CAMERA`), the GTE's screen distance
and offset (control registers 26, 24, 25), path / depth mapped to x / z through the object's `+0x40` pointer (swapped
sections included). The vblank (`port_colview_draw`, shims/gpu.c) draws the segments with the debug overlay's fills,
clipped to the displayed picture (the fills go straight into VRAM: an unclipped one wrote into texture pages), the rows
`--zoom-out` adds included. With `--fps` every present draws them instead (`draw_overlays`, over the replayed picture
of an interpolated one; the debug menu too): the game flips right after the vblank, so a frame drawn into at the vblank
was never shown and the view only appeared while the fast forward (plain presents) was held. Each line also keeps where
it was on the previous tick's screen and goes back with the picture by the same fraction. There is no button: it is on
while the option is.

Colours: floors green, ceilings blue, walls pushing left red / right magenta, filled blocks yellow (their top edge),
other boundaries grey; boxes: Tomba white, layer 2 (enemies, NPCs) red, 3 orange, 4 (mechanisms, platforms) cyan,
5 (items) yellow. Only Tomba's plane is drawn (the other planes would sit off their scenery in the perspective). The
top-down sections (towns, CLM cell maps) have no WHM: only their boxes show. Verified headless (PAL) in AREA00 s1,
AREA01 s0/s2, AREA03 s1, AREA04 s0, AREA09 s0, AREA10 s0: the lines sit on the scenery's floors / walls and the boxes
on the sprites. Without the flag nothing runs.

Room exits: the side-view exit triggers are hard-coded tests in the area overlays (`tryStartItemInteraction(o, 1|2,
N)` in `updateAreaScroll` and friends, comparing the player's H / Y / D at scratchpad 0x168 / 0x16C / 0x170); there is
no exit data on the disc. `tools/colview_exits.json` lists the 163 boxes read from the C (area, sections, exit,
H / Y / D ranges, `null` = unbounded, extra condition text, source line); `python3 tools/colview_exits.py` turns it
into `port2/runtime/colview_exits.inc` (`--check` tells if it is stale). The view draws the finite edges of the
current section's boxes in orange with an "EXIT n" label ("EXIT n?" and a pale colour when the exit has extra
conditions: Up pressed, a flag, a purified area...; dimmed when Tomba's depth is outside the box's D range). This is
meant to see where an exit fires against the 16:9 frame. The top-down / tunnel exits (`func_800270A0`, map
coordinates) are not drawn yet. Verified headless (PAL) at 4:3 and 16:9 in AREA00 s0, AREA01 s0, AREA02 s5, AREA03 s0,
AREA05 s1, AREA09 s2.

### Debug menu: `--debug-menu` (port only, opt-in)

An in-game debug menu for testing (`port2/runtime/debugmenu.c`). Off by default; `--debug-menu` turns it on
(launcher: *Mods* page, "Debug menu" checkbox; Android: add `--debug-menu` to `files/args.txt`). **Select+L1+R1**
(pad or the mapped keys) or **F1** (`--window`) opens / closes it; Up/Down pick a line, Left/Right change a value
(L2 held: steps of 10), Cross applies, Triangle or Start closes. While it is open the game gets no buttons, and the
buttons held when it closes are kept from the game until released.

| Line | What it does |
|---|---|
| Noclip (walls) | the player's wall push is skipped (`port/fixes.txt` wraps `pushOutOfWallSegments`); floors and gravity stay, section scroll limits stay |
| Fly | `GVARS.b3e` (PAL 0x8009C93E, `updatePlayer` returns at once) is held; with the menu closed the d-pad moves Tomba in H / Y, L1/R1 in depth, Cross held = 4x; the camera follows; no collision |
| Infinite vitality / Max AP / Infinite lives | memory writes every vblank (`GAME.playerHealth` = max, `PLAYER+0x98` = `PLAYER_HEALTH` in gameplay only; AP 99999999; lives 99) |
| Max vitality 16 | `GAME.playerMaxHealth` and health = 16 |
| Give item N | `addItemToInventory(N, 1, 1)` from the game loop |
| Equip weapon N | `GAME.playerEquips.weapon` = N |
| Event N | X / Square / Circle: the progress byte `SCRIPT_FLAGS + N` (PAL 0x8009CDA4) = 1 / 0xFF / 0 (any room). L1 / R1: the game's `setEventStarted` / `setEventComplete` (banner, AP, jingle) — **only events of the current area**: another area's title crashes in `acquireSpriteSlot`, exactly as `--title N:start` does |
| Complete all events | the 0x82 flag bytes = 0xFF (the launcher's "Unlock all events", live) |
| Warp area / section / spawn, Warp now | `GAME.nextArea/nextSection/nextSpawnPoint` (GAME +0x434/+0x436/+0x440) and the main task's mode 7 (area transition), as `raceOfferRematch` does; every `ROOM_COUNTS` room, the cut towns (AREA11/16/17) included; the `DOOR_ROOMS` (empty load lists) are refused |
| Info overlay | frame, measured vblank rate, area-section, player H/Y/depth, vitality, active cheats, and the player's wall hits (`WALL HIT r AT h,y`, the collision readout) |
| Speed | normal / slow (each vblank ~2 periods: psyq.c re-anchors its schedule) / fast (`port_realtime` off: as fast as the host runs) |
| Cut content | `port_cut_content` toggled live; it applies from the next room load (PAL build only: the line is not there in the USA build) |

Launcher modifiers that are safe live, and are in the menu: infinite vitality, infinite lives, AP, all events,
`--cut-content` (next room). Not live (boot-time only): `--skip-intro`, `--hz`, the area select / title DEBUG
entry, `--lang`, `--widescreen`, `--renderer`, `--fps`, `--internal-res`.

Hooks, all inert without the flag: `shims/pad.c` (input), `shims/gpu.c` `port_gpu_vblank` (the overlay: GP0-02
style fills into the displayed frame before the present and the dump, so it shows on both renderers, in
`--widescreen` and in the PNG dumps; a built-in 5x7 font, no game graphics), `port/fixes.txt` `gameMainTask`
(`port_debug_tick`: the game's own functions run between two frames of the game loop, never from the vblank)
and `pushOutOfWallSegments`, `runtime/sdl.c` (F1). `PORT_DEBUG_WALLLOG=1` logs every wall hit of the player. `PORT_DEBUG_QUIET=1`
hides the menu's status line ("ITEM 5 GIVEN") for captures of what an action shows (`tools/site_shots.py`).

Verified headless (soft renderer; the overlay also on OpenGL under xvfb and with `--widescreen 16:9`):
- flag off: the standard run (`--pad-script 1000:start,1300:cross:3x45/30,3200:right:400`, 36 frames to 3600)
  is byte-identical to the build before (and with the flag on but the menu unused too);
- noclip: from the debug select in AREA00 section 1, walking right stops at the hollow wall x=2360 (wall hits
  logged) and with noclip on goes through to x=2538;
- fly: in AREA00 section 0 Tomba rises from y -53 to -253 and moves right to x 509 with the camera following;
- warp: AREA00 -> AREA01 section 0 and, with `--cut-content`, AREA11 section 1 (the cut town);
- infinite vitality (a `--poke` of the health to 1 shows 4/4), give item 5, event flag set, event 3 started with
  its "Take Me Home" banner and +1000 AP; slow 300 frames 10.3 s (normal 6 s for the same part), fast 500 frames 2.8 s (10 s).

**Every release (2026-11-09, stage U3).** The menu reads the retail data by name: `GAME`, `GVARS`, `PLAYER`,
`SCRIPT_FLAGS` (plus field offsets, the same in every release) are `PORT_A_*` constants of the build's
`gen/version/port_version.h`, which `port/tools/portver.py` takes from the version's full link (PAL GAME 0x8009C960 /
PLAYER 0x800A6038, USA 0x8009BCC8 / 0x800A5398). The scratchpad (task pointer 0x1F8001D4, debug-select flag
0x1F8001B4) has the same layout in both. The hooks it needs (`gameMainTask`, `pushOutOfWallSegments`,
`displayDebugScreen`) apply to the USA files too. So the USA build runs it (Cut content line left out). Checked
headless in the USA build: noclip, infinite vitality (a poke of the health to 1 shows 4/4), max AP, give item 5, warp
AREA00 -> AREA01, fly (y -52 -> -252), complete all events, the info overlay. The player-object health write is now
made in gameplay only: during a room load the USA game keeps load data where the player object is (PLAYER+0x98 read
2992 / -21242 there), and writing it every vblank broke AREA01's effects (crash in `updateOneShotSpriteEffect`). PAL:
the standard run, the same with `--debug-menu` unused, and a menu session (noclip, vitality, AP, item, warp) are
byte-identical to the build before (apart from the overlay's fps figure).

### Second screen: `--second-screen`, `--dump-panel DIR` (port only, opt-in)

A live "map + status" panel for dual-screen handhelds (AYN Thor...): the game stays on the main screen and never
pauses; `port2/runtime/panel.c` draws the panel from the game's RAM about 25 times a second, in the look of the game's own
sub-screen, with the game's graphics and fonts read from the user's disc when the panel starts (`runtime/panel_assets.c`;
nothing of them is in the repository). The panel is pixel art: a canvas in game pixels (about 414 x 360, the display / k)
scaled by an integer k with nearest neighbour (PC window and PNG dumps: in C; Android: the Presentation's view, whose
`Paint` has bitmap filtering turned off: `new Paint()` filters by default since Android 9, which blurred the canvas on
the AYN Thor). AYN Thor bottom screen 1240 x 1080: canvas 413 x 360, k = 3 (1239 x 1080, one spare column); 828 x 720:
k = 2; 640 x 480: k = 1. Everything in the canvas is drawn at whole multiples too: the game's sprites and WFM text at
1x, map markers at 2x (`PA_X2`: each texel and its outline a 2 x 2 block, never resampled), map pictures at whole
canvas pixels per picture pixel (or the mean of whole n x n blocks when zoomed out).
- Graphics: a private copy of the VRAM areas the sub-screen and the HUD use, filled from the same files the game uploads:
  `SYSTEM/A10301.000` (64,0: stone, wood planks, cream windows, Tomba face), `SYSTEM/A00300.000` (128,0: item icons at
  192,0, event icons at 256,0), `SYSTEM/A10003.GAM` / `SYSTEM/A00000.GAM` (256,256 / 320,256: the HUD's vitality fruit,
  lives, digits), `AREA00/CLUT01.GAM` (128,480) and the 48 x 31 palette block of `SYSTEM/D0SPSUB.BIN` +0x98B8 (288,480).
  The sprite rects are coordinates seen in the primitives the game sends (`--dump-draws`); the event icon of event k is the
  first part of frame `ICONS[k]` (D0SPSUB +0x1694C) of the sub-screen sprite bank `AREA19/A103.GAM` (tools/event_icons.py),
  the item icon n the cell (n % 15 * 16 + 8, n / 15 * 16 + 8) with CLUT row `ITEM_ICON_CLUTS[n]` (D0SPSUB +0x21C60).
- Sprites as the GPU draws a textured sprite: a texel whose CLUT colour is 0x0000 is not drawn, any other (STP set or
  not) is drawn opaque; map markers get a 1 px dark outline, Tomba's face drops its green box (CLUT 482 indices 2 3 5 6
  flooded from the border). Text pairs meet WCAG 4.5:1 (16 px) / 7:1 (8 px): dark text on cream, light text over
  wood / the side map with the game's 1 px dark outline (table in panel.c next to the colours).
- Versions: the addresses come from `runtime/panel_addrs.h` (`port2/tools/gen_panel_addrs.py`, PAL and USA columns); the USA
  build's files, text encoding and fonts are in docs/USA.md "Second-screen panel".
- Text: the game's WFM fonts (`AREA00/MFNT000L.WFM`, `MFNT001L`, `AREAnn/MFNTnn0L` until the alphabet is complete: 8 / 16 px;
  `CFNT999L.WFM`: the 24 px event-title letters; L = the `--lang` letter B F G I H S P W D). A WFM glyph is a bitmap with no
  character code: each is named by the SHA-1 of its image through `runtime/panel_charmap.h` (hashes only, generated from
  `tools/wfm_charmap.json` by `port2/tools/gen_panel_charmap.py`). No colon glyph exists: two dots, as the game does.
- Event browser (tab *Eventos*): every event with its icon and title, filters En curso / Hechos / Pendientes (not started:
  dimmed icon, "? ? ?") and a detail page (below). Places come from `runtime/panel_eventmap.h` (ids and coordinates only, generated by
  `port2/tools/gen_panel_events.py` from `tools/objects.py` room lists and the `setEventStarted` / `setEventComplete` call
  sites of `src/`; coverage per event in `docs/EVENTS_MAP.md`); unknown ones show *ubicación desconocida*.
  No text is cut with "...": a list row's title and place wrap (the place's next lines under its first letter, the
  room on its own line after "area -"), so rows are 30 px plus 16 a title line and 10 a place line more.
  Scrolling (2026-11-03; the events lists, the items grid and the Barón / *Alas de caridad* destinations share one
  scroller, `Scroll` in panel.c): the list is one strip of rows offset in canvas pixels; a finger drags it pixel for
  pixel once it has moved 8 px (less is a tap: select / open; a still 0.6 s press pins), the release flings it with the
  speed measured over the last frames drawn and a friction of 0.95 per vblank (time based: the same glide at the
  panel's 30 fps and at 60), clamped at both ends; a touch on a moving list only stops it. Rows are cut cleanly at the
  window's edges, a thin indicator (yellow thumb) sits on the right edge, no paging strips. The D-pad / keys move the
  selection and the strip scrolls just enough to keep it visible; *1 de N* stays. While a list moves the panel is
  drawn every vblank instead of every other one. Headless: `--panel-input drag@X0@Y0@X1@Y1[@N]` is a swipe with a move
  every vblank for N (8) vblanks then the release, e.g. `3060:tabr,3062:left,3200:drag@200@280@200@160@10` flings
  *Pendientes* (dump every 2 frames to see it glide and stop).
  Detail page (2026-11-03, laid out like the Items page's showcase): a top window with the event's icon at 3x (2x for
  the 24 px ones) on stone in a frame, the title in the 16 px font (wrapped) and under it the state (*En curso* /
  *Completado* / *Pendiente*, coloured), the red pin when it is tracked and *Oculto* when hidden; *Dónde*: the place
  plate (*Aquí* / *Esta zona* / *Otra zona*, as in the list) on its own line, the area (8 px) and the room (16 px) on
  lines of their own, wrapped, and *Ver en el mapa* when the Map tab can show its marker (the event is placed in the
  room Tomba is in, or a section sharing its model): it switches to the Map tab at zoom 2 or closer, centred on the
  marker, which hops for 4 s (the Map tab only draws the loaded room, so events elsewhere have no such plank);
  *Quién*: who gives it (`panel_givers.h`) unless that only repeats the title (`Lágrimas de flor`), else *Pista*: what
  starts it (a chest, an item, someone / something in the place); no window when there is neither (pending events
  show neither), and *Dónde* takes the width. At the bottom three planks twice as high: *Volver* (small), *Seguir* /
  *Dejar de seguir*, *Ocultar* / *Mostrar* (the pair in one label style: the 24 px letters when both fit, else the
  16 px font doubled, else 16 px). On the PC one muted line with the keys (Backspace, P, H) when it fits one line;
  none on Android. The route graph and Tomba's face are gone from it.
  Hiding: *Ocultar* (the selected event; *Mostrar* when it is hidden), a long press (0.6 s) on its row, `H` in the PC
  panel window, `--panel-input hide`; hidden events leave the lists, the Status tab's next goal and the map markers
  until *Ocultos: sí* (`V`, `showhidden`) lists them again, dimmed and marked *Oculto*. Kept in `panel_hidden.txt` next
  to the memory cards (`--save-dir`; Android `files/saves`), the event ids on one line. Event 0 *La pulsera del abuelo*
  is started by the intro and completed only by the ending's scene sequence (AREA13 s1, type 0x56, X013 op 7 arg 0,
  right before the ending stats screen: notes/secrets.md), so *En curso* all game long is the game's own state.
  Input: touch on
  Android (`nativePanelTouch` from the Presentation's view, canvas pixels), mouse in the PC window, keys typed in the PC
  panel window (arrows, Enter, Backspace, Q / E tabs; they do not reach the game); `--panel-input FRAME:ACTION,...`
  (up down left right ok back tabl tabr zoomout zoomin hide showhidden pin, `tap@X@Y`, `hold@X@Y` a long press,
  `drag@X0@Y0@X1@Y1[@N]` a swipe over N vblanks) for headless tests.
- Map tab (*Mapa* / *Cenital*, `runtime/panel_side.inc` + `panel_topdown.inc`), chosen by section:
  - Side view (every side-scrolling section): the room model the game has loaded (`WMD_DATA[0]`, scratch 0x1F800330;
    tools/room.py format) rasterised orthographically in C as the GPU draws it: texels / CLUTs / pages from a VRAM
    snapshot taken when the model is read, vertex colours modulating them (0x80 = 1.0, Gouraud), raw packets unlit,
    STP texels of semi-transparent packets 1/2 + 1/2, far polygons first by mean z, supersampled and box filtered when
    zoomed out. Behind it the area's far background: the frame as the game has drawn it once the ordering table's far
    slots (0..99) are done (`port_panel_sky_req` in `DrawOTag`, shims/gpu.c; one flag test when off), each band of
    strips repeated sideways, screen-fixed with slow parallax; sections with no far layer get the game's black.
    Not drawn: objects (signs, NPCs, enemies), effects. AREA00 3491 polygons, AREA01 s0 2702, AREA02 s3 2506.
  - Top-down (AREA05 s0/s2, AREA08 s0/s2, AREA19 s2 and the I0NFO sections AREA02 / AREA19 s0): the game's whole map
    picture, the 8 bpp TIM it keeps in RAM (`APD_DATA[15]`, scratch 0x1F800394, checked against the cell map
    `APD_DATA[14]`), world (x, y) = picture (x + 128, y - 40) (docs/CIVILIZATION.md).
  - Zoom: `PANEL_MAP_ZOOMS` (3) levels, 1 = the whole map fitted, the last = the game screen's framing (side 440
    world units, top-down 320 px across), geometric in between; zoomed levels follow Tomba, drag / arrows pan, OK
    re-centres. Buttons `- / +` drawn in the plank style with the sub-screen's own "<L1" / "R1>" glyphs
    (SYSTEM/A10301 u 56 / 80, v 206), "Zoom n/N"; keys PageDown / PageUp or - / + in the PC panel window;
    `--panel-input` actions `zoomout` / `zoomin`. Continuous zoom between level 1 and the last: a two-finger pinch on
    the Android second screen (`nativePanelPinch`, centred on the fingers' midpoint), the mouse wheel in the PC panel
    window (at the cursor), `--panel-input pinch@PERCENT@X@Y`; `- / +` then step to the next level out / in.
  - Textures: the VRAM snapshot is checked every 25 frames (outside loading screens) over the pages / CLUTs the
    model samples and refreshed when they changed (sections stream their textures into the same slots: a stale
    snapshot drew another section's ground as blue noise).
  - Picture cache (2026-11-03): the side view is no longer rasterised per frame. The panel runs on the game thread
    (`port_gpu_vblank`; the wasm2c module has no threads), and each moved view cost a full raster: 5-9 ms per panel
    frame when following Tomba / dragging, 16-30 ms at the middle zoom, on top of ~4 ms of chrome, every other vblank:
    the "petardeo" on the AYN Thor. Now the room is drawn once per zoom into tiles of 64 x 64 view pixels and every
    view is composed from them over the far background (~0.4 ms), the markers on top. Tiles are built on the game
    thread in slices of at most 1.5 ms a vblank (resumable between polygons): the view's tiles nearest its centre
    first, then a margin (half a view across, a quarter down), then the rest of the room while the cache is under
    3/4 of 24 MB (least recently used tiles go past 24 MB; AREA01 s0 at the closest zoom: 1293 tiles, 10.5 MB, about
    160 ms of slices on the PC). A tile not built yet shows the far background; after a zoom change the previous
    picture (and its markers) stays until the new view's tiles are there, at most 2 s. Same picture as the live
    raster: an image (model x world units per pixel) is anchored at the first view origin it was shown at and each
    tile is that view's raster clipped to the tile, so the snapped zoom levels are pixel for pixel the old output at
    any pan (checked on the PC against the old build, AREA01 s0 / AREA00 s0, panned at all three levels, i386 and
    wasm2c); only the continuous pinch scales (not pixel perfect anyway) differ, at ~1 % of the pixels on texel and
    polygon edges (float rounding of a translated origin). Texture refresh: tiles are keyed by the snapshot's
    generation, so a refresh rebuilds the view's tiles while the previous ones stay on screen (checked by forcing a
    refresh every 100 frames: same images). Not on disk: the textures come from live VRAM and the rebuild is cheap
    and sliced. The page header (stone, tabs: ~2.5 ms of pa_spr) is drawn once per title / tab names / canvas
    size and copied afterwards (every tab), and the map window draws only its rim (the view covers the inside). `--log-fps` / `--show-fps` print a `[panel] ms/render` line every 50 panel frames
    (mean / max, views composed, tiles built and the build slices' time per vblank).
  - Markers: the events panel_eventmap.h places in the section (and the sections sharing its model), icons at 2x
    outlined (pending ones as a silhouette); Tomba's face at 2x at PLAYER x / y, flipped to the side he faces (PLAYER
    +0xA6: 0 left, 2 right). Views under 200 canvas pixels high (the event page's graph) draw them at 1x.
  - Pixel perfect zoom: each level's scale is snapped to whole canvas pixels per world unit (1 / m) or whole world units
    per pixel (n; level 1 rounds up so the whole map fits): AREA05's picture (864 x 608) at 3 / 2 / 1 picture pixels per
    canvas pixel.
  - Far background: the capture has holes where the room hid the strips; each row's period is the smallest shift under
    which its drawn pixels agree (99.5 %), the holes are filled from the same column of the other periods and the row
    repeats past the capture with the capture's own phase (rows with no period are shown once, the clear colour
    around them); at the integer scale nearest the view's height, bottom aligned, centred where the camera was when
    it was taken, slow parallax. (Before: each band repeated its drawn span, so strips of one cloud layer came out cut
    and shifted.)
- Item tab (*Objetos*, `runtime/panel_items.inc`): the game's Triangle item sub-screen (D0SPSUB3 `subScreenItemListStep`)
  usable while the game runs. The player's items with their icons, names (`x NN` for counted ones) and descriptions (the
  sub-screen's own WFM3 message bank of `SYSTEM/DnSPSUB3.BIN`), grouped as the menu's sort lays them out (categories
  `D_800F67C8`, order `D_800F68E8[GAME.inventory.sortMode]`: keys, weapons, clothes and gear, key items, consumables;
  *Ordenar* runs the menu's sort entry), the in-use items marked as `subScreenDrawItemGrid` does. Confirming an item
  (tap the selected one, its action plank, Enter) does the menu's confirm path: the item's condition script
  (`D_800F665C[D_800F584C[item]]`, ops `subScreenCond*`), then `subScreenUseItem` (equip a weapon, change pants, toggle the
  umbrella / fish / jewels, eat, bells, `GVARS.useItemPending` for the room: chicks, tornado...) and its result's item
  popup; Baron / the Wings (7, 14) ask for a destination among the revealed regions and start the flight as state 3 does.
  While the menu is open the game does not run at all (the task runs menu mode 3, the area overlay is swapped for
  D0SPSUB3), and Triangle opens it only when `updatePauseMenu` allows (no pause or fade, select menu enabled, the player
  landed, idle, `playerMode` 1...). The tab evaluates the same checks live and greys an item with the reason (the menu's
  own message: *No se puede usar aquí.*, ...); a confirmed item is queued and runs in the game loop between two frames
  (`port/fixes.txt` gameMainTask -> `port_panel_tick`, next to the debug menu's actions), checked again there, through the
  game's own native functions (D0SPSUB3's handler and condition ops reference only MAIN0 data, so they run with the area
  overlay loaded). The tables are read from the user's `SYSTEM/D0SPSUB3.BIN` (checked against the known op addresses;
  another overlay disables the tab). Headless check: inventory poked at frame 3000, `--panel-input
  3060:tabr,3065:tabr,3070:tabr,3150:right,3160:ok,3300:right,3310:ok,3400:right,3403:right,3406:right,3420:ok`
  equips the wooden boomerang (HUD icon, *Equipada Bumerang madera*), puts on the jumping pants and eats a lunchbox
  (vitality 1 -> 4). Without `--second-screen` / `--dump-panel` nothing runs (frames byte-identical).
  Layout (2026-11-03, chosen among seven rendered trials): on the left a showcase of the selected item: its icon at 4x
  (`PA_X4`) in a stone frame, name, category, the description in the 16 px font, one status line (the last action's
  result for a while, else why it cannot be used now: shown once), *Ordenar* and the action plank (*Usar* / *Equipar* /
  *Poner* / *Quitar* / *Volar*) twice a plank high (`plank_h`: the 24-row plank cut in three, its plain middle rows
  tiled, nothing scaled), its label in the 24 px event-title letters when they have every letter (checked with
  `pa_has_glyphs`; shaded when the item cannot be used), else the 16 px font pixel doubled (`pa_text_scaled`). On the
  right every item, 3 per row, as its icon at 3x on stone (outlined; an in-use tick and the count on a red plate in the
  HUD's digits), the selected one on a cream plate in the game's blinking yellow frame. The grid scrolls continuously:
  drag / fling with inertia (the shared scroller, see the event browser), the thin scroll indicator on its right edge,
  and the D-pad / keys move the cursor with the grid following it. Headless: `--panel-input
  3060:tabr,3065:tabr,3070:tabr,3200:drag@290@300@290@150` scrolls it (the dump at 3300 shows the flung view); the
  other tabs' dumps are byte-identical to the previous build.
- Status tab (*Estado*, `runtime/panel_status.inc`; 2026-11-03, chosen among four rendered layouts, replacing the page
  with the area's route graph): a 2 x 2 dashboard of cream windows. *Vitalidad*: the HUD's fruit at 2x, lives, AP.
  *Equipado*: the weapon and the pants / suit (icons at 2x with names) and the accessories in use, as the item menu's
  in-use marks read them (`it_in_use`). *Progreso*: events completed of the pause menu's list (the count in the HUD's
  digits at 3x and a bar), regions revealed, items carried, play time. *Objetivo* (*Siguiendo* when tracked): the
  first in-progress event in nearest-first order: icon, title, its place plate, where, who / what starts it.
- Place plates (Status and the *En curso* list of the event tab): *Aquí* (green: the room Tomba is in), *Esta zona*
  (orange: another room of this area, the room's name shown), *Otra zona* (brown: area - room), *Cualquiera* (used
  from the item menu). The *En curso* list is sorted nearest first: tracked, this room (by distance to Tomba's x),
  this area, other areas, anywhere, unknown, the grandfather's bracelet last; the other filters keep the menu's order.
- 8 px font accents: the game draws its acute accents in the light edge shades (they vanished on the cream windows),
  its i-acute is smeared and u-acute is missing; at load the acute letters get a solid 2-row stroke, i-acute is the i
  with the accent in place of its dot, u-acute the u one row lower as the game's other accented letters.
- Without the files (another disc version) the panel still runs with flat colours and no glyphs, and logs which file failed.
- `--hud-bottom` (Android launcher: *HUD en la pantalla inferior*, default on when a secondary display exists; it is
  passed only with the second screen): while the panel is on (PC / headless: always; Android: while the Presentation polls
  the panel), the game's HUD (`drawHud`: vitality fruit, lives, AP, weapon icon, the exp gauges) is not drawn on the top
  screen: `port/fixes.txt` makes `drawHudIfShown` test `port_hud_hide` (`runtime/panel_hud.c`). Banners, dialogue,
  menus, the pause screens and cutscenes draw as before. The panel's status window shows the same HUD, the weapon icon
  included (the HUD object's own sprite frame, `drawHudWeaponIcon`). Without the flag `port_hud_hide` stays 0: the game's
  output is byte-identical (36 frames compared).
- Lives: the panel shows `GAME.playerLives - 1`, as `drawHudLives` does (the stored value counts the life being played).
- Loading mirror: until gameplay (no play time yet: intro, title, the load / new game menus), while the game draws its
  loading screen (`displayLoadingScreen`, between areas) and on the game over / ending screens (`gameStateDispatcher`'s
  state1 2 / 3), the panel shows the game's own NOW LOADING screen instead of the map: the 48 x 48 checkerboard tiles
  swapping every 15 frames and the pulsing logo (`drawLoadingSprites`, `drawNowLoadingSprite`), from
  `SYSTEM/A00900.000` and the sprite table at 0x800787F0 of the game's RAM. `port/fixes.txt` only records when those two
  functions last ran (`port_loading_frame`, `port_game_state`).

- Header: the area and room names of the game's own map screen (`MAP_AREA_NAMES[link.c]`, `MAP_ROOM_NAMES[link.c][link.d]`
  of the room's `MAP_LINKS` entry, `MAP_ROOM_LINK[area][section]`; AREA14 by section) and the play time.
- Layout: the wooden title bar (area name), three tabs (Estado / Eventos / Mapa (Cenital in top-down sections)), pink page in a stone border, cream windows.
- Status: see *Status tab* above (vitality, equipment, progress, next goal).
- Map graph (the event page's *Dónde*): the game's map graph seen from above (x, z of `MAP_NODES`), the routes
  (`MAP_AREA_ROUTES`) of each region the player has revealed (`D_8009D2C4[region]`) plus the current one, the event's
  room marked. Not drawn: the pause map's 3D terrain model, its icons.
- The tables come from the user's disc at start: `SYSTEM/D0SPSUB.BIN` for the graph (MAIN0 addresses), `SYSTEM/DnSPSUB.BIN`
  (n = `--lang`) for the names: that file is linked elsewhere, so each pointer table is the run of overlay pointers of the
  same length nearest to MAIN0's (checked on all nine languages). Strings: the sub-screen glyph ids (`tools/subscreen_text.py`).
  Labels are Spanish with `--lang 5`, English otherwise. Before a game starts (play time 0) it shows a waiting page.
- PC: `--second-screen` (with `--window`) opens a second window (window surface, no renderer: the game window may
  hold the GL context); closing it hides the panel, closing the game window quits. `--dump-panel DIR` writes
  `panel_NNNNNN.png` every `--dump-every` frames; `--panel-size WxH` is the display size (default 828x720; `1240x1080` = AYN Thor).
- Android: launcher option *Segunda pantalla: mapa y estado* (default on when `DisplayManager` lists a
  `DISPLAY_CATEGORY_PRESENTATION` display) adds `--second-screen`; `TombiActivity` shows an `android.app.Presentation`
  (not focusable: the controller stays with the game) whose view polls `nativePanelFrame` ~30 times a second and draws
  the canvas scaled by the largest integer that fits (nearest neighbour); displays added / removed while playing are followed, no second display changes nothing.
  The natives are registered by libtombi.so itself (`RegisterNatives` on the activity's class on the first panel frame),
  since loader.c loads it `RTLD_LOCAL`.
- Off: one flag test in `port_gpu_vblank`; verified headless: the standard run's 36 frames are byte-identical with and
  without `--dump-panel`.

### Open points / next

1. The "code labels kept" of a loaded overlay (2312 for X000, 2298 in the audit's `label-jtbl` column plus 9
   `label`) point inside units: nearly all are switch jump tables, harmless. The audit (above) finds 0 function
   starts without native code in X000 and 0 data pointers turned into a foreign thunk; the room sweep reaches
   96 of 96 rooms and 95 run clean (the causes of the 32 rooms it hit before are listed above; what is left is
   AREA01 1's watchdog line under load). The sweep's pad script walks, jumps and attacks for 3600 frames from
   the room's entry: what it does not reach (doors, dialogue, item use, the rooms of `DOOR_ROOMS`) is untested;
   the `round` rule of the relocator keeps a genuine `0x80NN0000` pointer of an overlay unrelocated (none is
   known; a fault at such an address in the report would be one). A function the game jumps to without a csv
   row (`func_8011E028` was one: the other global function of `chainedPartPlaceChild.c`) is split out in
   `notes/functions_x*.csv` or registered as `x000_handwritten.c` does (`woodenBranchBendMiddle`, `woodenBranchBendEnd`).
2. Assets are never relocated; a data file that carries absolute pointers (beyond the load lists) would show up
   as a bad pointer at use. The null-pointer emulation covers reads/writes of page 0 only; a fault elsewhere is
   reported with the nearest native symbols and the return addresses on the stack.
3. The Psy-Q stubs hit at boot are down to `SetFogNear` (the SPU-init / tick-mode / reverb setters are
   `sound.c`'s now); `ScaleMatrix` is native since the room sweep (AREA00 section 5 draws with it); the other
   unreached ones stay stubs.
4. 64-bit build: done through wasm2c ("64-bit builds: wasm2c" below): the OT links stay 24-bit offsets because the
   data image lies in the first 16 MB of the module's linear memory (`port_check_layout`; gen2 keeps the scratchpad and
   I/O arrays in .data there).
6. Windows: tested under wine only (frames identical, window shows the game); the first real-Windows run
   (build 2c9db85) booted and played AREA00 and hung silently at frame ~3300 while walking (no fault report,
   no exit; wine runs 4000 frames). The build after it carries the watchdog (above), re-reads the main thread's
   TIB stack bounds on every coroutine switch (a stale StackLimit restored after the stack had grown), makes
   `--test-null` fault from a coroutine stack too, and makes the sound ring strictly single-producer /
   single-consumer (no index shared for writing between the game thread and the audio callback). The next
   Windows log says where the game thread is when it stops.
5. Movies play with their XA audio (software MDEC, below; `--skip-movies` skips them as `port/` did); save
   states of `port/` (`--save/--load`) are not carried over.
7. **Resolved: the HEAD tree did not reach the title (268 overlay-target stubs, black screen).** It was not a
   name moving faster than the thunk aliasing but gen2's *link* step knowing data only by its address-name: the
   data-naming rounds gave the overlays' tables real names (`MAP_NODES`, `ITEM_NAME_STRINGS`, `BOOT_LOGO_SPRITE_DATA`,
   `PLAYER_ANIM_TABLE`, ...), and a named table whose retail address lies inside an X000 code unit (another
   overlay's data lives there; before it was `D_800FD418 = port_x000_image + 0x153F0`) no longer matched the
   `D_/DAT_/PTR_/jtbl_/P_` test, fell through to the "address inside X000 code, not a function start" branch and
   was emitted as a *function stub* (266 of the 268; the other 2, `FUN_80116fb8` / `func_801249E0`, are the
   genuine ones ac40ab5 had). O0PTSUB0's title tables were among them, so `titleSequenceTask` read stub code as
   data and never left step 0.3. One more, `PLAYER_ANIM_TABLE` at 0x800E8404, sits at a function start of I0NFO
   and was aliased to that address's dispatch thunk: with the stubs fixed the player's anim pointer became a thunk
   address and `AnimJump` faulted at frame 1150. The rule now (`full_symbol_kinds` in gen2.py): a name is data when
   the matching build never defines it in an executable section of any `build/full/*.elf` (it is PROVIDEd or in a
   data section everywhere), no program's function list gives that name to the address, and it is neither an
   address-named function (`FUN_`/`func_`) nor a prefixed overlay function; such a name aliases into the data
   image as the `D_` names did. A second, smaller regression came with the function-csv sync: 13 MAIN0 rows took
   their src names without the `names_main0.csv` row `apply_names.py` writes, and `tools/units.py` reads "named,
   no names row" as a Ghidra library signature (Psy-Q), so the port dropped their C (`moviePlayerTask`,
   `isOnScreen`, `setAnimation`, `spawnEventTitle`, ... as psyq/bios stubs); the rows are added. The two
   `port/fixes.txt` rules of this round (`NEG_SIN_TABLE`, the `g` macro) stay. Result: stubs 90 (psyq/bios 80,
   game-asm 8, overlay-target 2; ac40ab5: 91, the Psy-Q alias `f1` is no longer referenced), data aliases 3154, and
   the standard scripted run gives **360 of 360 dumped frames byte-identical** to the ac40ab5 build, through the
   title and AREA00 to frame 3600. The stale matching build that produced bogus stubs in the earlier diagnosis
   (`LOADED_SOUND_SET` as a function stub) can no longer be used: `gen_port.provides()` refuses when any file of
   `src/` (wip excluded), `include/`, `notes/*.csv` or `config/*.yaml` is newer than `build/full/*.full.ld`
   (`PORT_STALE_FULL=warn` turns it into a warning) and names the file and the command to run.

### 64-bit builds: wasm2c (`port2/wasm/`; Android arm64-v8a)

The game's structs and the retail data hold 32-bit pointers (2.1), so a native 64-bit build breaks layouts. The
64-bit build keeps the pointers 32-bit the way N64Recomp keeps a 32-bit guest: the same generated game C + runtime are
compiled for **wasm32** (clang `--target=wasm32-wasi`, wasi-libc), translated back to portable C with **wasm2c**
(WABT, pinned tag 1.0.36, cloned and built by the script) and compiled natively with a small host. The module's
linear memory is the game's 32-bit address space; every game pointer is a 32-bit offset into it, as on the PS1 and in
the i386 / armeabi-v7a builds. This is what the APK's **arm64-v8a** libraries are (64-bit-only devices: Snapdragon 8
Gen 3 and newer, the AYN Odin 2 ...); armeabi-v7a stays the native 32-bit build, both ABIs ship in one APK.

    python3 port2/wasm/build.py -j 4          # -> build/wasm/tombi2w (x86-64 Linux: SDL2 window, GL or soft, audio; or --headless)
    python3 port2/wasm/build.py --until w2c   # -> build/wasm/w2c: module + wasm2c runtime, what the arm64-v8a CMake branch compiles
    python3 port2/wasm/build.py --from native --headless-host --cc CC --native-flags "-O2 -static" --exe tombi2w-a64
                                              # the same host without SDL/GL (headless_stubs.py), e.g. for qemu-aarch64
    build/wasm/tombi2w --headless --frames 1500 --dump-frames out --pad-script 1000:start
    python3 port2/wasm/build.py --version usa --out build/wasm-usa   # the USA release (PORT_VERSION, docs/USA.md; needs
                                              # tools/build_full.py --version usa): its VERSION_ macro, inc26, port_version.h

Pipeline (`build.py`): `gen2.py sources` with `PORT2_ARCH=wasm` (the clang K&R fix-ups of the Android build) -> every
game/runtime file (and libchdr) to LLVM bitcode -> `gen2.py link` (llvm-nm; C dispatch thunks `gen/thunks.c` instead of
`thunks.S`; wasi-libc's symbol list; the GL imports of `gl_wasm.h` are not stubbed) -> `llvm-link` into one module ->
`apply_aliases.py` (wasm-ld takes no linker script: `syms.ld`'s function aliases become renames, its region offsets
GlobalAliases into `port_ram`; drops `signext` / `zeroext` / `noundef`, warns about void functions whose value is used)
-> wasm-ld (linear memory 128 MB, growing to 1 GB) -> wasm2c (`--num-outputs 8`) -> `patch_w2c.py` -> native cc with
the host files.

The host (`host.c`, `host_sdl.c`, `host_gl.c`; one source for x86-64 Linux and arm64 Android):
- **Coroutines** (runtime/threads.c): wasm2c's output runs on the native C stack, so the BIOS-thread switch is a host
  import (`port.ctx_switch`): `host.c` swaps native stacks with a few lines of asm per architecture (x86-64 and AArch64:
  callee-saved registers, x19-x29/lr/d8-d15 on arm64; bionic has no ucontext) and the module's `__stack_pointer` global
  (each coroutine's shadow stack is the top of its `stacks[]` slot). Zero cost in the game code. `port_host_call` runs
  SDL (JNI on Android) on the main native stack below its suspended frames, the contract of the 32-bit builds.
- **SDL**: `runtime/sdl.c` is compiled for the host, unchanged except three `#ifndef PORT2_WASM_HOST` around its variable
  definitions: `sdl_bridge.h` (force-included) turns every runtime variable it shares with the game (`bridge_vars.h`:
  `port_renderer`, `port_widescreen`, `port_window*`, the prompt and pad variables, `port_frame` ...) into a load/store
  through a pointer into linear memory, so its Android code (nativePadState / nativePadStick, rumble through Java,
  controller mapping) runs as in the armeabi-v7a build. Its entry points are wasm imports of module `port`
  (`wasm_compat.h`); the runtime functions it calls (log, fatal, quit, the panel's input, the fps overlay) are module
  exports (`rt_wasm.c`). The **audio callback** (SDL's thread) pulls the mixer through a second instance that shares the
  memory and the function table but has its own `__stack_pointer` (`patch_w2c.py` makes `call_indirect` pass the calling
  instance); the game thread holds the device lock around its mixer calls as before.
- **OpenGL / GLES**: `shims/gpu_gl.c` stays in the module; every GL call is an import (`gl_wasm.h`) that `host_gl.c`
  serves with the entry points SDL_GL_GetProcAddress gives for the context sdl.c made (pointers are linear addresses, a
  GLsync a handle). Internal resolution, widescreen, `--fps`/HFR fences, texture packs, prompts and overlays are the same
  code as on the 32-bit builds.
- **Android**: `port_main` is exported natively; `android/loader.c` (arm64) `dlopen`s libtombi.so without the low
  reservation and reads `port_frame` / `port_exit_status` / `port_clean_exit` through `port_wasm_var_ptr`. The launcher's
  "back to launcher" (`TombiActivity.quitToLauncher`) and the second-screen panel's JNI (`nativePanelFrame` ...) are on
  the host side of the bridge (`host_sdl.c`); the panel's touches/keys are queued and handed to the module at its next
  frame.
- **Null page**: wasm-ld `--global-base=65536` leaves nothing real below 64 KB and `patch_w2c.py` makes `MEM_ADDR` add
  `port_ram`'s linear address to any effective address below 0x10000 (one predictable branch per access). **Division by
  zero / INT_MIN/-1**: the wasm2c `DIV_S/REM_S/DIV_U/REM_U` macros give the R3000 results. Out-of-bounds accesses hit
  wasm2c's guard pages; no signal handler is installed (`WASM_RT_SKIP_SIGNAL_RECOVERY`), so a fault reaches the
  loader's crash report as on the 32-bit build.
- **Prototype mismatches** (K&R, calls with other arities, function pointers cast between types): one LLVM module, so
  FixFunctionBitcasts adapts what it can; the ~330 `*_bitcast_invalid` trap stubs it leaves are rewritten by
  `patch_w2c.py` to call the function through the stub's own type, and `call_indirect`'s type check is dropped.
- **libc**: wasi-libc; `host.c` serves the WASI preview1 subset it imports onto POSIX (one preopen "/" plus PWD).

**The "frame 1632 divergence" of the spike and what made the builds identical.** Three causes, none in the wasm2c
translation itself:
1. *x87 excess precision in the i386 build* (the 1632 one): the software rasteriser's attribute gradients
   (`shims/gpu.c`, float) rounded differently with the x87's 80-bit intermediates; a few texels per frame of scaled or
   textured primitives (the pulsing NOW LOADING logo first) moved. The runtime now uses SSE2 on i386 (`-msse2
   -mfpmath=sse`) and no build contracts multiply-adds (`-ffp-contract=off`); the game state was never affected.
2. *A void function whose value is used*: `showMessageBoxDirect` / `showMessageBoxDirectTimed` are matched as void but
   the console's `$v0` still holds openMessageBox's box, which `scriptOpShowMessageBox` (o->d90) and the I0NFO scenes
   keep. i386 had it by luck (eax), the wasm build got 0 and AREA01's room went on differently (port/fixes.txt now
   returns it, as for showMessageBox; `apply_aliases.py` lists any other such function: none left).
3. Defensive, no visible effect in the runs: game C with `-ftrivial-auto-var-init=zero` (an uninitialised local is 0,
   not LLVM undef: `scriptOpShowMessageBox`'s case 8 reads half of an uninitialised V6), and no `signext` / `zeroext` /
   `noundef` (the callee re-extends short / char arguments as gcc does; point 5: the calls' arguments keep theirs).
4. *A short return read as int* (found on the AYN Thor, fixed 2026-11-03): with every `signext` dropped, a function
   defined as returning `s16` handed back its raw 32-bit lane, and a caller whose prototype says `int` used it as is.
   `getScrollOffsetX` computes `r - 0x14` as `r + 0xFFEC`; `a00LinkAreaModelBlocks` (`extern int`) added that to the
   camera x, so whenever the AREA00 camera turned (Tombi grabbing the bending branch past the stone pillar, sec 0)
   its block range was past the end and the frame had no scenery models: sky, sprites and objects only, for ~10
   frames at a time. `apply_aliases.py` now keeps the return `signext` / `zeroext` of each *definition* (74): the
   callee extends as the R3000, gcc and ARM do; call sites still lose theirs. The i386 / armeabi-v7a builds never
   had it.
5. *A char / short argument read as int* (found by the user on Android, fixed 2026-12-23): the calls had lost their
   arguments' `signext` / `zeroext` too, so a call through a narrower prototype than the definition's passed the raw
   32-bit value. `playerStepFlipOntoObject` calls `MulNegSin(int, short)` as `(unsigned char, int)` with 0x110: the
   table was read at 0x110 instead of 0x10 and Tombi hung 26 units too low from AREA00's stacked rocks (46 under the
   top stone's y, 20 in the i386 build and in tools/psxemu). `apply_aliases.py` now keeps them on every call's
   arguments (the caller extends, as the R3000 code and gcc do); 316 arguments of direct calls reach a wider parameter
   (probeWallAt, probeCollisionAtDepthA / B, MulCos, spawnImpactEffect, ...).

**Checked** (2026-11-03): x86-64 wasm2c build vs i386 build, byte-identical dumped frames: the standard 6000-frame run
`1000:start,1300:start,1600:cross` into AREA00 gameplay 240/240 (every 25th frame); the room sweep's pad script from the
debug select in 17 rooms (areas 0 1 2 3 4 5 6 8 9 10 11 13 14 16 17 18 19) 72/72 each; GL window under xvfb (llvmpipe)
24/24; soft window 22/22; `--renderer gl --internal-res 2 --widescreen 16:9 --lang 5 --fps 100 --show-fps
--second-screen --dump-panel` 52/52 (game + panel); `--disc IMAGE.chd` 15/15. The AArch64 host (the same host.c,
clang `--target=aarch64-linux-gnu`, headless, run under qemu-aarch64): 6000-frame run 240/240 and AREA01 / AREA10
72/72 identical to the i386 build. Audio: through SDL's disk driver both builds' callbacks produce the same samples
(identical for the first 324 MB of output, after which the device-paced interleaving differs). CI (android-apk.yml)
builds the wasm2c step and an APK with lib/arm64-v8a and lib/armeabi-v7a (libtombi, libmain, libSDL2, libtombidisc
each; arm64 libtombi.so ~14.5 MB). Not yet run on an Android device.
Headless speed: ~170 fps vs ~160 fps for the i386 build (uncapped, soft renderer). Build: ~1 min bitcode, ~3-4 min
native compile of the ~48 MB of wasm2c C.

**A 64-bit PC build is now cheap**: `build/wasm/tombi2w` already is a working x86-64 Linux binary (SDL2 window, GL,
audio, pad); a Windows x64 one would need host.c's WASI layer on the Windows API (or mingw's POSIX subset) and the x64
switch for the Microsoft ABI (rdi/rsi/xmm6-15 callee-saved), not done.

Not done (next): running the arm64 APK on a device (the JNI paths of `host_sdl.c` and sdl.c's Android code are compiled
in CI only); CMake integration instead of `build.py` for the PC; the save-state and watchdog paths (stubs in
`rt_wasm.c`: no `--save/--load`, no watchdog thread; the Android loader has its own watchdog).

## Standalone (no launcher) mode

Goal: `tombi2` (PC and Android) runs from the player's disc image alone, with no `data/` folder and nothing prepared on
a PC. Everything the PC launcher (`tools/port_launcher.py`, `tools/port_mods.py`) does before Play, and where it lives now:

| Launcher step (Python) | Writes / passes | Native (C) |
|---|---|---|
| disc check: MAIN0.EXE extracted next to `tombi-port.json`, sha1 vs SCES-01331 | `MAIN0.EXE`, settings | Android launcher hashes MAIN0 itself; `tombi2` logs the MAIN0 sha1 of the image |
| extraction (`extract_data.py`) | `data/` (every file, `_disc/*.raw`, `manifest.txt`) | not needed: `--disc Tombi.bin\|.cue\|.iso` reads everything through the CD layer (sector reads by LBA and reads by name, `EXE/MAINn.EXE`; raw 2352 and cooked 2048 images; `.cue` -> its `.bin`; `.chd`) |
| `.chd` images (launcher decodes them in Python, `extract_data.chd`) | `data/` | native: `--disc Tombi.chd` (PC and Android) reads CHD v5 CDs from `chdman createcd` (codecs cdlz/cdzl/cdfl/cdzs) through vendored libchdr (`port2/third_party/libchdr`, BSD-3, pinned commit in `VENDORED.txt`, with the LZMA SDK / miniz / zstd / dr_flac copies it ships), see "CHD images" below |
| text patch "Traducción mejorada" (`data_patch.apply` = `text_patch` encoder + MAINn.EXE file tables, grown WFMs moved past the end of the disc) — Spanish only | patched files in `data/`, `data/.orig/` backups, `manifest.txt` | `--text-patch patches/es_mejorada.tombipatch.json` (or `.tpatch`): applied in memory at load time (`port2/shims/tpatch.c`) |
| English cut-content text (`en_cut_content.tombipatch.json`) with `--cut-content --lang 0` and no other text patch | same | automatic: `--cut-content` in English loads `en_cut_content.tpatch` from `--patch-dir DIR` (else `patches/` in the cwd or next to the exe); or pass it with `--text-patch` |
| Graphic redraws in the disc's languages (`gfx_es`: NOW LOADING, LOAD / SAVE, TRY AGAIN; patch key `portGfx`) | `data/port_gfx_es.tbtx` + `--patch-tex` (Spanish only) | native: with `--lang 1`-`8` (French, German, Italian, Dutch, Spanish, Portuguese, Swedish, Danish), `tombi2` builds that language's redraws itself at startup from the disc data (`--data` or `--disc`) with `port2/shims/gfx_es.c`, the C twin of `tools/gfx_es` (the same Pillow drawing, resampling and blur, Python's MT19937, set order and `math.dist` reimplemented): byte-identical TBTK to `gfx_es.build(..., lang=N)` for all eight (checked 2026-12-09 with gcc and clang, -O0 / -O2 / -O3, 32- and 64-bit), loaded in memory as `--patch-tex` rects (a `--patch-tex` file that provides the same rects wins, so the PC launcher's Spanish file still works) and drawn where `port_gfx_redraw` is set (port/fixes.txt). The quads of the loading word and of TRY AGAIN run to u0 + w / v0 + h, so at rest (no pulse) they are drawn texel for pixel (the game's own u0 + w - 1 doubled one column and one row). No pixels are shipped, no launcher is needed (Android, PC, any platform). `--no-gfx-es` keeps the English sprites. Until 2026-12-09 only Spanish was ported: the other seven were drawn in Python only (2026-12-01/02, reviewed on the preview page) and never reached the game. Check: header comment of `gfx_es.c` (standalone `-DGFX_ES_MAIN` build, `LANG` argument, vs `gfx_es.build`) |
| rebuilt cut towns (`civ_rebuild.py`, `civ_test_data.py`) | `civ_cache/maps`, `civ_cache/wfm`, `--civ-maps/--civ-wfm` | **not native yet** (only for the "Cut content" town buttons / `--civ-route`); same approach as `.tpatch` would work for the WFM banks, the maps need the generator in C |
| button-prompt glyphs (`prompt_glyphs.py`, mod) | `prompts-*.tbtx` + `--patch-tex` | not native (optional mod) |
| mods (`port_mods.py`) | flags only: `--skip-intro`, `--hz`, `--poke`, `--poke-every`, `--pad-script`, `--title-debug`, `--debug-menu`, `--civ-*` | already flags: any launcher can pass them |
| window options | `--window --scale --renderer --aspect --internal-res --fps --lang --save-dir --texture-pack --fullscreen --show-fps` | already flags |

**CHD images.** `port2/shims/cd_chd.c` opens the `.chd` with libchdr, reads the CHT2 (or CHTR) track metadata and
maps disc LBA n to CHD frame n of track 1 (plus its stored pregap when PGTYPE is `V...`); later tracks follow at their
4-frame padded offsets. Frames are 2448 bytes (2352 + 96 subcode), a hunk holds `hunkbytes / 2448` of them; one decoded
hunk is cached. Raw tracks are returned as stored (libchdr rebuilds sync/ECC), cooked MODE1/MODE2_FORM1 tracks as a
Mode 2 Form 1 sector (data at +24). Verified on the PAL image: `chdman createcd` of `Tombi.cue` -> `--disc Tombi.chd
--headless --frames 36` frames md5-identical to `--disc Tombi.bin`, and 600 frames with `--lang 5 --text-patch
patches/es_mejorada.tombipatch.json` identical too. The wasm build has no libchdr (`PORT_HAVE_CHD` unset: `.chd`
fails with a message). Android: the launcher copies the `.chd` as is; the MAIN0.EXE check for every format is C
(`port2/android/disccheck.c` -> `libtombidisc.so`, JNI `nativeMain0Sha1`, sharing `cd_chd.c`), replacing the old Java
ISO reader.

**`.cue` FILE fallback.** When the cue's `FILE "name"` is not next to it (renamed `.bin`, the PAL dump's
`"Tombi!.bin"` saved as `Tombi.bin`, different case, a copy saved under its SAF display name), the CD layer uses the
same name in another case, else `<cue name>.bin`, else the only `.bin`/`.img`/`.iso` in the folder. Before, such a cue
opened no image at all, so reads by name (`SYSTEM/D0SPSUB.BIN`: the second-screen names and map) failed.

**Android disc import.** The Disco screen shows a pill progress bar (accent fill with the buttons' shadow edge,
percentage, `224 / 680 MB` from `OpenableColumns.SIZE` summed over the picked files, phase Copiando…/Comprobando…,
redrawn at ~10 Hz), Cancel (B or the button) stops the copy and deletes the partial files, then a success/failure box.

**Text patches natively.** The JSON holds only our text; turning it into game files needs the WFM encoder and the glyph
pool of the disc's fonts. `tools/tpatch_build.py DATA_DIR X.tombipatch.json -o X.tpatch` runs the exact Python pipeline
(`data_patch.apply`) once on a developer's pristine `data/` and stores each rebuilt file as COPY runs of the disc's own
files, GLYPH ops (format v2: a glyph bitmap that is not a byte copy of a disc glyph, e.g. the glyphShift-moved ',' 'ú'
and 8 px accents, is built row by row from rows of the disc's glyphs with a horizontal shift, so no pixel is stored)
and LITERAL bytes that are only our own data (encoded text: word indices, pointer tables, sizes, table values). The build
fails if any literal run holds 8+ bytes found in the source files, and prints the literal bytes by kind (es_mejorada:
70363, 173 GLYPH ops; en_cut_content: 376); `--max-literal` caps literals per file. The
C side reads the sources from the player's disc, checks every source's and every result's sha1 (a different disc gets
no patch, never half of one) and serves the rebuilt files for their LBA ranges (incl. the post-disc LBA of grown files
that the patched MAINn.EXE points at) and for reads by name. `--text-patch X.tombipatch.json` uses `X.tpatch` next to
it and refuses it when it was compiled from another version of the JSON: **rebuild the `.tpatch` whenever the JSON
changes** (a user's own JSON patch must be compiled with `tpatch_build.py` too). Byte-exactness:
`tools/tpatch_check.py DISC X.tombipatch.json [--patched-data D]` dumps what tombi2 rebuilt (`TOMBI_TPATCH_DUMP=DIR`)
and compares it with `text_patch.py --files-out` and with `data_patch`'s patched `data/` (es_mejorada: 113/113
identical; en_cut_content: 4/4). Frames of the opening dialogue, `--disc` + `--text-patch` vs the launcher's patched
`data/`, are identical.

**Android.** CI copies `patches/*.tombipatch.json` and `*.tpatch` into `assets/patches/`; the Selva launcher extracts
them to `files/patches/` and passes `--disc`, `--text-patch files/patches/es_mejorada.tombipatch.json` (Spanish +
toggle), `--patch-dir files/patches` (English + cut content), `--lang N`.

### Your own translation file

A player's translation made with the translation editor (`tools/text_editor.py`, `tombi-text`) is a `*.tombipatch.json`
(our text only) plus the `.tpatch` compiled from it (`tools/tpatch_build.py`; the editor runs it from the player's own
disc: `tpatch_build.build_from_disc` reads only the Form 1 files a text patch needs into a temporary folder,
`slim_extract`, and `data_patch.apply(partial=True)`; the result is byte-identical to the build from a full `data/`:
es_mejorada 626971 bytes, `cmp` equal, about 4 minutes for a whole translation). Fixed names, next to the game's executable:

* `translation.tpatch` (or `translation.tombipatch.json`, which uses its `translation.tpatch` twin and refuses it when
  compiled from another version of the JSON). `tombi2` looks in the current folder, then in the folder of its own
  executable (`argv[0]`), and loads the first one found **before** every `--text-patch` (`runtime/main.c`
  `open_translation_file`). `--no-translation-file` skips the search.
* Priority: `shims/tpatch.c` gives each rebuilt file to the first patch that provides it; a later patch that rebuilds
  any file already provided is skipped whole (`[tpatch] X skipped: FILE is already provided by translation.tpatch
  (loaded first)`): half of two patches would mix WFMs with another patch's `MAINn.EXE` file tables. So the player's
  translation wins over the improved translation that a launcher passes with `--text-patch`, in any language.
  Check: `tools/test_translation_tool.py` (`PortTranslationFile`).
* PC launcher: *Import translation…* (the *Text patch* card) copies the chosen `*.tombipatch.json` (and its `.tpatch`
  twin when it sits beside it) or a `.tpatch` to those names next to `tombi-port` (the folder tombi2 runs in), and
  selects the new choice *Your translation*; a translation file that appears or changes there is selected by itself
  (it wins over the bundled improved translation until the player picks something else). With `data/`, the launcher
  applies the JSON to `data/` like any text patch (`data_patch`) and passes `--no-translation-file`; with only the
  `.tpatch`, or without `data/`, `data/` stays original and `tombi2` loads the file itself. Every other choice passes
  `--no-translation-file`. The card says which translation is active.
* Android: *Options → Data → Import translation…* (SAF `ACTION_OPEN_DOCUMENT`) checks the `TPCH` magic and copies the
  file to `files/translation.tpatch` (a `.tombipatch.json` is refused with a hint: it must be compiled first);
  `buildArgs` passes it as the first `--text-patch` (before es_mejorada, which tombi2 then skips). *Remove translation*
  deletes it.
* Verified (Linux, `--disc Tombi.bin --lang 5 --text-patch patches/es_mejorada.tombipatch.json`, the editor's
  installed `translation.tpatch` next to `build/port2/tombi2`, AREA00/MFNT000S #128 changed): the opening dialogue
  shows the edited line ("¡Hola, Tombi pelirrosa!"); with `--no-translation-file` it shows es_mejorada's.

## Nintendo 3DS (feasibility study, 2026-11-09)

Not a port yet: measurements to decide whether one is worth doing. Not run on an emulator or a 3DS (devkitPro's
package servers refuse the cloud container, so there is no libctru/citro3d build here).

- **CPU code.** The 3DS is a 32-bit ARM11 (ARMv6K, VFPv2), so the native 32-bit pointer model applies as on
  armeabi-v7a; no wasm2c.  All 3152 generated game sources (`PORT2_ARCH=arm gen2.py sources`) compile with Debian's
  `arm-none-eabi-gcc` 13.2 at `-march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -marm` and the game flags of
  CMakeLists.txt, 0 errors, 1.4 MB of code.  The runtime/shims were not tried (they need libctru in place of SDL2).
- **Memory layout.** 3DS homebrew loads at 0x00100000, the same base as the i386 link (`-Ttext-segment=0x100000`), so
  the "image below 16 MB" rule holds for code and port_ram (0x385000 in the i386 build).  The image is ~21 MB with
  bss (stacks, wvram_store, ops/vtx, frame_rgb ...): fits the 64 MB of an Old 3DS application, but the large render
  buffers would have to move to the heap or shrink.  There are no signals: the null-page handler (lowmem.c) needs
  another route (libctru's exception handler, or mapping page 0, which the 3DS kernel does not allow).
- **CPU cost per frame** (callgrind, i386 build, headless, AREA 1:0 gameplay, frames 1400..2600, `--dump-audio` so the
  SPU mixes): 31.8 M x86 instructions per frame, of which ~30.3 M are the software rasteriser (`soft_tri` 19 M,
  `texel` 9 M, soft_rect / soft_fill / render 2 M).  Game logic + GTE + SPU + the rest: **~1.5 M per frame**.
  Rough ARM11 estimate (x1.3 instructions, IPC ~0.5..0.7): game ~3..4 M cycles = ~13 ms on an Old 3DS (268 MHz),
  ~4-5 ms on a New 3DS (804 MHz), inside the 20 ms of a 50 Hz frame.  The current rasteriser would be ~60..80 M
  cycles: unplayable on Old, ~10-12 fps on New.
- **Rendering is the work.** The PICA200 has no fragment shaders, so gpu_gl.c (CLUT lookup in the shader over a VRAM
  texture) does not carry over; a citro3d backend needs a texture cache (texture page + CLUT decoded to RGBA on the
  CPU, invalidated by VRAM writes and by drawing into sampled areas) and fixed-function blending for the four PS1
  semi-transparency modes.  The alternative is a much faster software rasteriser (PCSX-ReARMed reaches full speed on
  New 3DS with its ARM software GPU; check its licence before borrowing).
- **Second screen.** The bottom screen (320x240 resistive touch) suits the panel. Since 2026-11-09 a canvas under 280
  rows has small layouts of the Status tab (page_status_small) and the Items tab (2x icons, 8 px font, Sort and the
  action on one row); Events and Map already fitted. Larger panels render pixel-identical.
- **Prior art** (read from the READMEs only, not from the code):
  - [CTR-3D](https://github.com/zando95/CTR-3D) (Crash Team Racing, the PS1 decomp CTR-ModSDK, GPL-3) is the model to
    follow: New 3DS only ("the original 3DS and 2DS do not have the CPU for it"), full speed by its README.  citro3d
    renderer `platform/n3ds/native_renderer_3ds.c`: VRAM decoded on the CPU into RGBA cells keyed by page, palette
    and VRAM-row freshness; the ordering table walked into GPU triangles, merged to ~20 draws a frame; OT order turned
    into a depth test; semi-transparent primitives drawn twice (opaque with depth writes, then blended).  Game on
    core 0, renderer worker on core 2, audio on core 3.  SPU voices on NDSP hardware channels 0-22, XA on 23
    ("software mixing on the ARM11 is not fast enough to be the primary path").  Bottom screen: the map, replayed
    from the UI primitives.  Its docs/3DS_PORT.md warns that Azahar hides the console's timing: fps only from hardware.
  - [pcsx-rearmed-3ds](https://github.com/gammermanbob-droid/pcsx-rearmed-3ds) and the libretro core: software GPU
    (Unai), many games at full speed on New 3DS; Old 3DS "just slower".
  - [Silent-Hill-3ds-port](https://github.com/Latsfort/Silent-Hill-3ds-port): an Old 3DS shell only, the renderer not
    written yet.
  For Tombi the CTR-3D route applies: libctru host in place of SDL2, a citro3d `GpuBackend` (gpu_backend.h) with the
  CPU texture cache, SPU voices on NDSP, New 3DS as the target.
- **The renderer model (`--renderer pica`, shims/gpu_pica.c, 2026-11-09).** The PS1 GPU mapped onto what the PICA200
  can do, written and checked on the PC before any 3DS code: a CPU texture cache (texture page + CLUT + texture window
  decoded to 256x256 RGBA8, the alpha holding the texel class: transparent / opaque / semi-transparent), triangles
  with a fixed-function state (texture replace or modulate x2, an EQUAL / NOTEQUAL alpha test on the classes, the
  four PS1 blend modes as blend equations; textured semi-transparent primitives drawn twice), batched by state.  The
  render target is the whole VRAM; vram[] is the CPU copy, kept in step by tracking the 16x1 cells the GPU drew
  into (read back only when a texture or CLUT is decoded from them); fills and VRAM copies are done on vram[] and
  written to the target.  Under it a "PicaDev" (texture upload, triangles with that state, fill, read, write): here
  `pd_ref`, a CPU reference with the PICA's rules; a 3DS build implements it with citro3d.
  Checked headless against `--renderer soft`, every 25th frame of 2900 in AREA 1, 2 and 5 (walk, jump): equal up
  to 8-bit rounding (max 9/255 per channel; no pixel off by more than 16).  The one exception is AREA 1's tree top:
  the game draws part of it with a CLUT and texture it rendered the frame before, and the result depends on wall
  time (one `--stall 2400:500` changes it in the software renderer too), so a slower renderer differs there.
  Per frame in AREA 1 gameplay: ~50 batches, ~240 triangles, ~1 texture decode, ~0.25 read-backs (16 pixels: the
  game reads a CLUT out of the frame it drew).  Not mapped: mask bits, dithering, the 24-bit display mode's
  present (read back as for the software renderer), --widescreen, --internal-res.
- **First build (2026-11-09).** `.github/workflows/3ds.yml` builds `tombi.3dsx` (artifact `tombi-3ds`, with the ELF for
  addr2line) on pushes to master / claude/** touching port2: port2/CMakeLists.txt with devkitPro's 3DS.cmake in the
  `devkitpro/devkitarm` image (devkitARM r68, gcc 16 with C17 forced, libctru 2.7.0, citro3d 1.7.1), SDL2 2.30.11 built
  from its release source with its N3DS backend (devkitPro packages only SDL 1.2).  gen2.py reads newlib, libm,
  libctru, citro3d and SDL2 as libraries (no stubs of their functions) and writes the overlay thunks without
  movw/movt.  On the console: `sdmc:/3ds/tombi/` holds the player's disc image (.chd/.bin/.iso, or a data/ folder),
  optional `args.txt` flags and `log.txt`; audio needs `sdmc:/3ds/dspfirm.cdc` (DSP1).  Not tried on hardware or
  an emulator yet; first run: software renderer, movies skipped, no second screen.  Open risks: the user exception
  handler (null-page accesses) needs a kernel that delivers user exceptions (Luma3DS does), the speed.
- **The GPU renderer runs (2026-11-10).** `--renderer pica` with the citro3d device (n3ds/pica_c3d.c) is the 3DS
  default.  In Azahar (CI job `emulate`: Xvfb + Mesa, frame / VRAM dumps through args.txt, printed in the job log) the
  title screen draws correctly and the VRAM matches the PC's; ~9x more frames than the software renderer in the same
  emulated time.  Orientations found with the start-up self test and the dumps: the projection maps VRAM y = 0 to
  clip +1; the scissor counts rows from the other edge (y' = 511 - y); textures are sampled with t = 1 - row / height
  (cache slots, staging writes and the render target alike).  Fixed on the way: .3dsx relocations (the runtime is
  -fPIC, check_3dsx.py fails the build otherwise), libsysbase as a library for gen2 (opendir), --renderer pica made no
  GL window.  Azahar does not fault on unmapped low addresses (it logs them), so the null-page handler is only
  exercised on hardware.  Not done: the bottom screen (panel), movies, audio on the DSP (SDL's ndsp needs dspfirm.cdc).
- **Speed and the bottom screen (2026-11-10).** The panel (loading mirror, then the tabs) is on the bottom screen at
  320x240 (n3ds/pica_c3d.c draws its canvas; touches through hidTouchRead).  Three measure / fix rounds in Azahar
  (the fps line now splits panel and sound out): 9 -> 19 vblank/s (integer division by CLZ steps: the ARM11 has no
  divide and the port's __aeabi_idiv looped 32 times), -> 25 (no per-pixel division in the panel: stepped sprite
  scale, / 255 by shifts), -> 50, full PAL speed (the loading mirror's tiled background cached; no upscale when the
  host shows the canvas).  Then ms/frame: game 2.5, draw ~5, panel ~4.4, sound ~3.4.  Panel dumps byte-identical
  through all of it.  Azahar's timing is not the console's: hardware numbers still to come.

### Nintendo 3DS: memory

A 3DS title's code + rodata + data + bss is loaded at 0x00100000 and must end below 0x04000000 (about 63 MB, on both
models), and it comes out of the application memory: 64 MB on an Old 3DS, 124 MB on a New 3DS when the title runs
as the .cia (port2/n3ds/tombi.rsf: `SystemModeExt: 124MB`, with the 804 MHz clock and the L2 cache; a .3dsx gets
whatever the Homebrew Launcher's host title has).  What the program image leaves, libctru splits between the heap and
the linear heap (the GPU's: the texture atlases, the staging arena): halves on an Old 3DS (about 20 MB each), the heap
capped to 24 MB unless the linear one would pass 32 MB, so on a New 3DS 32 MB linear and the rest (about 66 MB) heap.
The first log lines say what the console gave (`[3ds] New 3DS, title: application memory ...`).  The widescreen
generators' tables are on the heap only while a room uses them ("Widescreen tables on the heap" below); on an Old 3DS
`ws_need` (runtime/ws_heap.c) gives none, so the widescreen extensions are off there (the 5:3 frame stays), as in the
builds the user plays there.  n3ds/check_3dsx.py fails a 3DS image above 26 MB.  The CPU cannot write VRAM on a
console (only emulators allow it): the start screen draws into heap buffers (`gfxInit(..., false)`).

## Widescreen tables on the heap (2026-11-22)

The widescreen generators (the picture strips of `runtime/ws_backdrop.c` and its `ws_backdrop_*.inc`, the Evil Pig
rooms `ws_pigs.c`, `ws_room3d.c`, `ws_trick.c`, `ws_floor3d.c`, the Hidden Village's top-down margins in
`ws_topdown_gen.inc`) kept their work in static tables: 43 MB of bss, which a 3DS title cannot carry (its code, data
and bss come out of the console's application memory; v0.7.0 at 66 MB did not start, so these modules were inert on
the 3DS from v0.7.1 to v0.7.2).  `runtime/ws_heap.c` (`ws_heap.h`) now keeps them on the heap only while a room uses
them, on every platform (the PC tests cover the 3DS code path):

- A table that was `static T name[N][M]` is `static T (*name)[M]`; a function-local static table became a file-scope
  pointer `func__name` with a local `T (*const name)[M] = func__name` (the function's body is unchanged).  1 KB and
  larger in ws_backdrop (239 tables: bss 39.0 MB -> 48 KB), the polygon / packet tables and the model blocks of the
  other modules (their bss: a few KB each), every top-down margin table but the 512-byte `tgSet`.
- Each entry point first asks for the tables its code touches: `if (!ws_need_X()) return;`, the lists at the end of
  ws_backdrop.c's includes (`ws_need_grab`, `ws_need_gen_hl`, `ws_need_tw_build`, ...; `ROOM_TABS` / `GEN_TABS` in
  the small modules).  `python3 tools/ws_heap_check.py` checks the lists against the call graph (a function counts
  as reached where its name appears in a body); **run it after adding a table or a call to a generator**: a table
  missing from a list is a NULL pointer, in that room only.  `--lists` prints what the call graph asks for.
- Owners: `WS_GEN`, the work of one generation, freed when the call into the module returns (`port_ws_backdrop`,
  `port_ws_pigs_blocks`, ...); `WS_ROOM`, what later frames read (the room's picture taken from VRAM: `pic`,
  `tw_pic`, `mm_src`, `ck_src`, `im_src`, the pier's layers, the castle's; the lake's and the island's whole set,
  which builds in steps as the camera looks past each end; the model blocks the game draws; the widened top-down
  picture), freed when GAME area / section changes (`port_ws_heap_vblank`, from `VSync` in shims/psyq.c), a few
  vblanks late (the last ordering table of the old room is drawn after that vblank).  Before they go, every module's
  reset hook (`ws_on_room`) drops what depends on them: the strip buffers and their sums (`strip_sum`, `tw_sum`,
  `mm_sum`, ...), the done flags (`lk_made`, `is_up`, `pr_have_layers`), the model keys (`have_key`), the margins'
  picture key; so a room is made again on the way back (the same strips: the generators depend only on the picture
  and the width).  The camera ranges the pigs / trick modules learn ("wherever the camera has been") are not tables
  and stay as before.
- Out of memory: `ws_need` fails, `ws_heap_failed` is set and logged once ("[ws] heap: out of memory ..."), and every
  widescreen extension of that room stays off until the room changes.  `-v` logs each generation (`[ws] strips
  AREAaa sN: T ms, heap peak K KB`) and each room's peak when it is left.
- `PORT_WS_HEAP_POISON=1` (research, not in the wasm2c build) fills new tables with 0xA5 instead of zeroes: frames
  identical with it show that no code reads a table before writing it, so freeing and making a table again changes
  nothing.

Peak of the tables (16:9; the strip buffers and the generators' own malloc'd canvases come on top, as before) and the
generation time on the PC (i386, one core): green tower AREA16 s4 10.8 MB / 0.36 s (0.49 s at 21:9); Singing Rock
beach and the mermaid AREA06 s1 / s2 7.6 MB / 0.13 s; the Lake AREA09 s1 6.6 MB / 0.02 s; Baccus Pier AREA08 s1 / s3
5.0 MB / 0.01 s; Underground Prison AREA02 s2 3.2 MB / 0.19 s; gears AREA16 s3 / s6 2.8 MB; rock wall AREA09 s4
2.4 MB / 0.36 s; Hidden Village margins AREA19 s2 2.4 MB; Iron Castle hall AREA17 s3 / s4 2.1 MB; bell tower AREA16
s5 2.1 MB / 0.09 s; staircase wall AREA09 s5 1.4 MB / 1.7 s; treasure hall AREA09 s3 1.4 MB / 0.13 s; Dwarf Village
AREA02 s1 1.0 MB / 0.38 s, in blossom AREA19 s1 0.7 MB / 2.0 s; the cave with the tower AREA11 s2 0.7 MB / 0.6 s;
every other room below 1 MB and 0.1 s; Evil Pig rooms 0.4 MB, room3d 0.26 MB, trick 0.25 MB, floor3d 0.15 MB.

On the 3DS the rooms of `N3DS_OFF` (ws_backdrop.c) keep their strips off; everything else is on.  Until the strips
cache below that was six rooms (AREA19 s1, AREA09 s5, AREA11 s2, AREA02 s1, AREA09 s4, AREA16 s4: above 0.3 s on a
PC, 10 s to a minute on an Old 3DS, on every visit); now only the green tower (AREA16 s4), for its 10.8 MB.  The
3DS image grows by the code of these modules: +0.56 MB measured on clang armv6k objects (not devkitARM), against
25.26 MB for the last build and check_3dsx.py's 26 MB.  Not run on a console yet.

## Widescreen strips cache (2026-11-22)

Since the tables went to the heap (above) a room's strips were made again on every visit, and the slowest took up to
2 s on a PC (a visible freeze on the AYN Thor; 10 s to a minute on an Old 3DS, so six rooms stayed off there).  Two
changes, both giving the same strips byte for byte:

- **Faster generators.**  Profiled with callgrind on the standalone generator (`WS_BACKDROP_MAIN`, a picture dumped
  with `PORT_WS_BACKDROP_DUMP`): 60-90 % of the time of AREA19 s1, AREA09 s5 and AREA11 s2 went to `vb_excl` and
  `vb_srow` called for every texel of every candidate window of the quilter (`vb_quilt`).  `vb_quilt` now makes,
  once per band, the picture's exclusion map (`vb_exmap`; `vb_ex` / `vb_exf` do not change during a quilt), the
  reflected rows (`vb_sr`), a running count per row of the texels a window may not hold (`vb_bad`: the window test
  is two reads per row), and per block the list of target texels a window is compared with (`vb_tg`: `vb_get` once
  per block, not once per candidate; a candidate's error is a sum of integers, so the order does not matter).
  `rq_quilt` (AREA09 s4, AREA02 s2) takes the same target list; `tw_quilt` (AREA16 s4) its context texels as row
  lists and its early stop without a 64-bit division per row.  Standalone, i386, pad 53 (16:9): AREA19 s1 2174 ->
  187 ms, AREA09 s5 1831 -> 272, AREA11 s2 682 -> 126, AREA02 s1 396 -> 178, AREA09 s4 458 -> 135, AREA02 s2 225 ->
  137, AREA09 s3 162 -> 54, AREA16 s4 320 -> ~300.  Checked: the strip hashes of 16 dumped rooms at pads 1, 53, 120
  and 267 (and AREA09 s3 as the GL renderer draws it) identical to the code before.
- **The cache** (`runtime/ws_cache.c`, `ws_cache.h`).  Every path that keeps a result across frames goes through it:
  build()'s strip buffer (with AREA17 s5's front texels `en_ov` and AREA11 s1's `lf_fix`), the green tower's
  `tw_take`, the mermaid / beach `mm_take` (all four wave phases), `im_take`, `ic_take`, `ck_take`, the lake's two
  ends (`lk_take`, made as the camera first looks past each) and the island's strips with their upper rows
  (`is_take`, the upper rows a key of their own as they are made later).  The key: the path and its room, the strip
  width, a hash of every input the generator reads (the picture as grab() took it, its over pieces `pic_ov`, the
  pier's water and ray layers, the engine room's back layer, the whole picture and CLUT of the tall / wide ones),
  flags (`shown_gl` / `mm_gl`, the mirror preview, the lake's side, the island's canvas width) and the generators'
  version: `WS_GEN_VERSION` (ws_backdrop.c; bump it when an output changes on purpose) and the build stamp
  (`__DATE__ __TIME__`) of ws_backdrop.c, so a rebuilt generator never takes an older one's strips (a release build
  makes every room once again after an update).  Whether a room is on (approved / `--ws-backdrop on` / the rooms
  list) only decides whether its strips are drawn, not what they are, so it is no part of the key.  A result is kept
  only when its generation ran to the end (no heap failure, not all zero).
  - In memory: the last 8 results, at most 8 MB (2 MB on the 3DS), least recently used out first: A -> B -> A
    takes A's strips without a generation.  They survive the room change (they are no heap table).
  - On disk: `ws_cache/<path>_<area>_<sec>_<pad>_<flags>.bin` in the folder of the memory cards (`port_save_file`:
    `--save-dir`, which the Android app passes (its files folder); else next to the disc image or data/, which on the
    3DS is `sdmc:/3ds/tombi/` when the image or data/ is there); `--cache-dir DIR` puts `ws_cache/` in DIR instead
    (the Steam hook: the cards in Steam Cloud's folder, the cache in the game folder, docs/STEAM.md section 7).  One file per path, room, width and flags (a new key overwrites it: the folder holds
    at most one file per room and width, 47 KB for a 16:9 strip, 190 KB for the mermaid's four phases, 143 KB for the
    green tower).  Layout: a head (magic `TWSC`, format, version, area, section, pad, sum, flags, path name, part
    sizes), the parts, an FNV-1a checksum of both; any mismatch (another key, a short or longer file, a bad checksum,
    a read error) is a miss: the strips are made again and the file replaced (`-v`: "[ws] cache: ... does not
    match").  Written to `NAME.tmp` and moved over the old file: `renameat` (Linux, Android, wasm2c's WASI),
    `MoveFileExA` (Windows) - not `rename()`, which is the game's BIOS stub in the port's link; the 3DS writes the
    file in place (a torn file fails its checksum).
  - `--ws-cache off|mem|on` (default on), `--no-ws-cache` = off (every visit makes the strips, as before);
    `PORT_WS_CACHE=0/1/2` outside the wasm2c build.  `-v` prints each room's strips with "(made)", "(from the cache
    in memory)" or "(from the cache on disk)".
  - `--ws-as-gl`: the strips (and their keys) as `--renderer gl` makes them, whatever renderer runs: a headless run
    can fill the cache a later OpenGL game takes (the Steam patcher's pre-generation, docs/STEAM.md section 7).
  - On a hit no generator table is asked for: the green tower's room needs 0.4 MB instead of 10.8, the mermaid's
    1.1 MB instead of 7.6, the lake's nothing instead of 6.6 MB.


## Nintendo Switch (`port2/nx/`, 2026-12-22)

A homebrew program, `tombi.nro`, for consoles that run homebrew (Atmosphere). The Switch is a 64-bit ARM machine, so
it uses the same portable C as the Android arm64-v8a build ("64-bit builds: wasm2c" above), compiled with devkitA64 and
libnx, with the same native host (`port2/wasm/host*.c`, `port2/runtime/sdl.c`) over devkitPro's SDL2 and Mesa (OpenGL ES 3).

    python3 port2/wasm/build.py --until w2c        # build/wasm/w2c
    python3 port2/nx/build.py -j 4                 # build/nx/tombi.nro (+ tombi.elf, for the addresses of a crash log)
    python3 port2/wasm/build.py --version usa --out build/wasm-usa --until w2c && python3 port2/nx/build.py --version usa
                                                   # build/nx/games/tombi_usa.nro (also jp, rev0)
    python3 port2/nx/build.py --menu-preview DIR   # the menu's pages as PNG files, on the PC (SDL2_ttf, Pillow)

It needs devkitPro at `/opt/devkitpro` (`DEVKITPRO`); the docker image `devkitpro/devkita64` has every package it uses.
`.github/workflows/switch.yml` builds it in that image (artifact `tombi-switch`: the SD card's `switch/tombi/` folder
and `port2/nx/README.txt`); a release carries it as `tombi-port-<ver>-switch-experimental.zip` (since 0.9.15, marked experimental). The `.nro` holds the text patches and the menu's fonts in its romfs, no game data.

- **Discs.** The four games of the Android app: PAL Rev 1 (`tombi.nro`, with the menu), USA, Japanese and PAL Rev 0
  (`games/tombi_usa.nro`, `tombi_jp.nro`, `tombi_rev0.nro`: the same program around that release's module). The menu knows the disc by
  its game executable's SHA-1 (`android/disccheck.c` `identify_image`, the table of `Library.java`), shows the options that release has
  and has the homebrew loader start its `.nro` next (`envSetNextLoad`, `--nx-home MENU.nro --nx-play`); "back to the launcher" returns the same way. One
  program each, not one with four modules, because over the album there is no memory for them. Saves: `saves`, `saves_usa`,
  `saves_jp`, `saves_rev0`. The emulator has no next program: there each `.nro` is started by itself, with its disc in `settings.txt`.
- **Files.** `main_nx.c` (entry point: folder, log, menu loop, disc check, command line, crash log), `menu.c` (the menu
  with the Android launcher's look and texts, `gen_strings.py` takes them from its `strings.xml`), `nx_mem.c` (memory),
  `nx_audio.c` (sound), `nx_posix.h` (the POSIX calls newlib lacks; "/" is the SD card, "/romfs" the files in the .nro).
- **On the SD card**, all in `/switch/tombi/`: the disc image, `settings.txt`, `saves/`, `log.txt` (`log_prev.txt`: the
  start before) and an optional `args.txt`, extra command-line flags added after the menu's.
- **Memory.** Started over a game (R held) a program has about 3 GB, over the album some 400 MB. `nx_mem.c` gives the
  module the end of the heap (768 MB, or 144 MB over the album; there the picture is 1280x720 at 1x). With 380 MB in all, SDL,
  Mesa and the stacks took up to 221 of the 236 MB left (measured in the emulator with the heap cut to that size): tight,
  so the menu asks to start over a game.
  What follows is not mapped, which stands in for the guard pages: a check on every access is not needed.
- **Sound.** Not SDL's driver: that one waits until it sees each buffer "playing", and when the game keeps the core for
  longer than a buffer lasts it waits for ever (seen in the emulator: silence from the first movie on, then the
  game waiting for the sound). `nx_audio.c` has its own thread on the second core, above the game's priority.
- **Pad.** By place: B cross, A circle, Y square, X triangle, + Start, - Select, L / R, ZL / ZR; the left stick moves as the
  d-pad does unless "DualShock" is on. The button pictures in the game are the Switch's letters.
- **Screen.** 1280x720 in the hand, 1920x1080 docked, changed on the fly.
- **Achievement scene pictures**: made once before the first game, by a run without a screen, then the program starts
  itself again (`--nx-play`).
- **Crash log**: `[nx] CRASH ... pc 0x...`: `aarch64-none-elf-addr2line -fe tombi.elf 0x...` with the elf of that build.
- **Testing without a console**: Ryubing (a Ryujinx fork, Linux) under Xvfb with Mesa's lavapipe as Vulkan runs the
  `.nro`; it refuses to run as root, wants write access to the `.nro`, and homebrew needs no keys or firmware (an empty `prod.keys`
  avoids its first dialog). Its GDB stub (`enable_gdb_stub`) with `add-symbol-file tombi.elf -o 0x8500000` gives real
  backtraces. Speed there says nothing about the console's.
  One picture fault seen there and not on the PC: during the moving Whoopee Camp logo the 16 lines above and below the movie
  are black instead of white with `--renderer gl` (right with `--renderer soft`, and with OpenGL ES on the PC, which gets the
  same GL calls: a scissored white clear, then 64x896 uploads beside it). The wrong parts are 16 texels wide steps, as 4 KB pages
  of a tiled texture are, so it is taken for the emulator's texture tracking; not confirmed on a console.
