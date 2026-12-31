#!/usr/bin/env python3
"""The port for the Nintendo Switch (homebrew): build/nx/tombi.nro (docs/PORT.md "Nintendo Switch").

  python3 port2/wasm/build.py --until w2c       # first: the game as portable C (build/wasm/w2c), as the Android arm64 build
  python3 port2/nx/build.py [-j N]              # -> build/nx/tombi.nro, build/nx/tombi.elf (for addr2line)
  python3 port2/nx/build.py --version usa       # -> build/nx/games/tombi_usa.nro: another release's game (usa, jp, rev0), from
                                                #    port2/wasm/build.py --version usa --out build/wasm-usa --until w2c;
                                                #    tombi.nro's menu starts the one of the player's disc
  python3 port2/nx/build.py --menu-preview DIR  # the menu's pages as PNG files, on the PC (needs SDL2_ttf, Pillow)

Needs devkitPro (DEVKITPRO, default /opt/devkitpro) with devkitA64, libnx, switch-sdl2, switch-sdl2_ttf and switch-mesa:
the docker image devkitpro/devkita64 has them all.  The .nro holds no game data: the player's own disc image is on the
SD card."""
import argparse, glob, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); P2 = os.path.dirname(HERE); ROOT = os.path.dirname(P2)
ap = argparse.ArgumentParser()
ap.add_argument("--out", default=os.path.join(ROOT, "build", "nx"))
ap.add_argument("--w2c", help="default: build/wasm/w2c, or build/wasm-VERSION/w2c")
ap.add_argument("--version", default="", choices=("", "usa", "jp", "rev0"), help="empty = PAL Rev 1, with the menu")
ap.add_argument("-j", type=int, default=os.cpu_count())
ap.add_argument("--menu-preview", metavar="DIR")
a = ap.parse_args()
NAME = "tombi" + ("_" + a.version if a.version else "")
if not a.w2c: a.w2c = os.path.join(ROOT, "build", "wasm" + ("-" + a.version if a.version else ""), "w2c")
OUT = os.path.abspath(a.out); GEN = os.path.join(OUT, "gen"); OBJ = os.path.join(OUT, "obj" + NAME[5:])
WASM = os.path.join(P2, "wasm"); CHDR = os.path.join(P2, "third_party", "libchdr")
FONTS = os.path.join(ROOT, "tools", "save_editor_assets", "fonts"); PATCHES = os.path.join(ROOT, "patches")
VERSION = open(os.path.join(ROOT, "VERSION")).read().strip()
RES = os.path.join(P2, "android", "app", "src", "main", "res")
for d in (GEN, OBJ): os.makedirs(d, exist_ok=True)
def sh(cmd):
    """Runs a command. Stops the build and shows its output if it fails."""
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode: sys.exit(" ".join(cmd)[:400] + "\n" + (r.stdout + r.stderr)[-6000:])
    return r.stdout
sh([sys.executable, os.path.join(HERE, "gen_strings.py"), RES, os.path.join(GEN, "nx_strings.new")])
if not os.path.exists(os.path.join(GEN, "nx_strings.h")) or \
        open(os.path.join(GEN, "nx_strings.new")).read() != open(os.path.join(GEN, "nx_strings.h")).read():
    shutil.copy(os.path.join(GEN, "nx_strings.new"), os.path.join(GEN, "nx_strings.h"))

if a.menu_preview:
    from PIL import Image
    exe = os.path.join(OBJ, "menu_preview")
    flags = sh(["pkg-config", "--cflags", "--libs", "sdl2", "SDL2_ttf"]).split()
    sh(["cc", "-O2", "-I" + GEN, "-o", exe, os.path.join(HERE, "menu.c"), os.path.join(HERE, "menu_preview.c")] + flags + ["-lm"])
    os.makedirs(a.menu_preview, exist_ok=True)
    with tempfile.TemporaryDirectory() as sd:
        os.makedirs(os.path.join(sd, "switch", "tombi"))
        open(os.path.join(sd, "switch", "tombi", "Tombi! (Europe).chd"), "w").close()
        def disc(name):   # the image the menu opens with
            d = os.path.join(sd, "switch", "tombi")
            for f in glob.glob(os.path.join(d, "*.chd")): os.remove(f)
            open(os.path.join(d, name), "w").close()
        for name, keys in (("play", ""), ("picture", "R"), ("controls", "RR"), ("extras", "RRR"), ("disc", "da"),
                           ("usa", ""), ("jp", ""), ("jp_extras", "RRR"), ("rev0", "")):
            disc({"usa": "Tomba! (USA).chd", "jp": "Ore! Tomba (Japan).chd", "rev": "Tombi! (Europe, Rev 0).chd"}.get(name.split("_")[0][:3], "Tombi! (Europe).chd"))
            for lang in ("en", "es"):
                bmp = os.path.join(OBJ, "menu.bmp")
                sh([exe, sd, FONTS, lang, "720", bmp, keys + "_"])
                Image.open(bmp).convert("RGB").save(os.path.join(a.menu_preview, "nx_menu_%s_%s.png" % (name, lang)))
    sys.exit(0)

if not os.path.exists(os.path.join(a.w2c, "tombi.h")):
    sys.exit("no wasm2c output in %s: run python3 port2/wasm/build.py --until w2c first" % a.w2c)
DKP = os.environ.setdefault("DEVKITPRO", "/opt/devkitpro")   # (switch.specs reads it)
BIN = os.path.join(DKP, "devkitA64", "bin", "aarch64-none-elf-"); TOOLS = os.path.join(DKP, "tools", "bin")
LIBS = [os.path.join(DKP, "portlibs", "switch"), os.path.join(DKP, "libnx")]
ARCH = ["-march=armv8-a+crc+crypto", "-mtune=cortex-a57", "-mtp=soft", "-fPIE"]
CC = [BIN + "gcc", "-std=gnu17"] + ARCH + ["-g1", "-O2", "-ffunction-sections", "-fdata-sections", "-D__SWITCH__", "-w"] + \
     ["-I" + os.path.join(l, "include") for l in LIBS]
# wasm2c's module: no check on each access (nx_mem.c), the same floating point as every other build
W2C = ["-I" + os.path.join(HERE, "compat"), "-I" + a.w2c, "-I" + WASM, "-fno-strict-aliasing", "-fwrapv", "-ffp-contract=off",
       "-fno-omit-frame-pointer", "-DWASM_RT_USE_MMAP=1", "-DWASM_RT_MEMCHECK_GUARD_PAGES=1", "-DWASM_RT_SKIP_SIGNAL_RECOVERY=1",
       "-DWASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION=1", "-DWASM_RT_TRAP_HANDLER=port_w2c_trap"]
CHD = ["-DZSTD_DISABLE_ASM", "-DPORT_HAVE_CHD", "-I" + os.path.join(CHDR, "include"), "-I" + os.path.join(P2, "include")]
jobs = [(s, W2C) for s in sorted(glob.glob(os.path.join(a.w2c, "*.c"))) if os.path.basename(s) != "wasm-rt-mem-impl.c"]
jobs += [(os.path.join(WASM, f), W2C) for f in ("host.c", "host_sdl.c", "host_gl.c")]
jobs += [(os.path.join(HERE, "nx_mem.c"), W2C)]
jobs += [(os.path.join(P2, "runtime", "sdl.c"), ["-include", os.path.join(WASM, "sdl_bridge.h"), "-I" + WASM, "-I" + os.path.join(P2, "include")])]
jobs += [(os.path.join(HERE, f), ["-g", "-I" + GEN, '-DPORT_NX_VERSION="%s"' % VERSION, "-DPORT_NX_VER=NX_" + (a.version or "pal").upper()]) for f in ("main_nx.c", "menu.c", "nx_audio.c")]
jobs += [(os.path.join(P2, "android", "disccheck.c"), CHD + ["-DPORT_DISCCHECK_ONLY"])]
jobs += [(os.path.join(P2, "shims", "cd_chd.c"), CHD), (os.path.join(CHDR, "unity.c"), CHD),
         (os.path.join(CHDR, "src", "libchdr_codec_avhuff.c"), CHD)]
def stale(o, cmd):   # (the .d file: the headers a file includes; the .cmd file: how it was compiled)
    try:
        if open(o + ".cmd").read() != cmd: return True
        deps = open(o + ".d").read().replace("\\\n", " ").split(":", 1)[1].split()
        return any(os.path.getmtime(d) > os.path.getmtime(o) for d in deps)
    except OSError: return True
def run(j):
    """Compiles one file, if it is out of date."""
    s, f = j
    o = os.path.join(OBJ, os.path.basename(s) + ".o")
    cmd = CC + f + ["-c", s, "-o", o]
    if not stale(o, " ".join(cmd)): return o, None
    r = subprocess.run(cmd + ["-MMD", "-MF", o + ".d"], capture_output=True, text=True)
    if r.returncode: return o, s + ":\n" + r.stderr[-4000:]
    with open(o + ".cmd", "w") as fh: fh.write(" ".join(cmd))
    return o, None
res = list(ThreadPoolExecutor(a.j).map(run, jobs))
errs = [e for o, e in res if e]
if errs: sys.exit("\n".join(errs))
elf = os.path.join(OUT, NAME + ".elf")
cfg = dict(os.environ, PKG_CONFIG_LIBDIR=os.path.join(LIBS[0], "lib", "pkgconfig"), PKG_CONFIG_PATH="")
pk = subprocess.run(["pkg-config", "--static", "--libs", "SDL2_ttf", "sdl2"], env=cfg, capture_output=True, text=True, check=True).stdout.split()
sh([BIN + "g++", "-specs=" + os.path.join(DKP, "libnx", "switch.specs"), "-g"] + ARCH + ["-Wl,--gc-sections", "-o", elf] + [o for o, e in res] +
   ["-L" + os.path.join(l, "lib") for l in LIBS] + pk + ["-lnx", "-lm"])
# the files inside the .nro: the translations (our own text and tables, no game data) and the menu's fonts
rom = os.path.join(OUT, "romfs" + NAME[5:])
if os.path.isdir(rom): shutil.rmtree(rom)
os.makedirs(os.path.join(rom, "patches")); os.makedirs(os.path.join(rom, "fonts"))
# (NAME_usa, NAME_rev0: the compile for that release; the Rev 0 game finds it by itself beside NAME, the Japanese one has none)
TEXT = ["en_cut_content%s.tpatch", "pl_test%s.tpatch", "pl_test%s.tbtr", "hy_test%s.tpatch", "hy_test%s.tbtr"]
files = {"usa": [f % "_usa" for f in TEXT], "jp": []}.get(a.version, [f % s for f in TEXT + ["es_mejorada%s.tpatch"] for s in (("", "_rev0") if a.version else ("",))])
for f in files + (["pl_intro.wav", "hy_intro.wav"] if files else []):
    shutil.copy(os.path.join(PATCHES, f), os.path.join(rom, "patches"))
for f in ("LilitaOne-Regular.ttf", "Nunito-ExtraBold.ttf", "OFL-LilitaOne.txt", "OFL-Nunito.txt"): shutil.copy(os.path.join(FONTS, f), os.path.join(rom, "fonts"))
shutil.copy(os.path.join(ROOT, "THIRD_PARTY_NOTICES.md"), rom)
from PIL import Image
im = Image.open(os.path.join(ROOT, "tools", "icons", "port.png")).convert("RGBA").resize((256, 256))
bg = Image.new("RGBA", im.size, (0x2F, 0x6B, 0x3A, 255)); bg.alpha_composite(im)
bg.convert("RGB").save(os.path.join(OUT, "icon.jpg"), quality=92)
sh([os.path.join(TOOLS, "nacptool"), "--create", "Tombi! port", "Tombi-Decomp", VERSION, os.path.join(OUT, "tombi.nacp")])
nro = os.path.join(OUT, "games" if a.version else "", NAME + ".nro")
os.makedirs(os.path.dirname(nro), exist_ok=True)
sh([os.path.join(TOOLS, "elf2nro"), elf, nro, "--icon=" + os.path.join(OUT, "icon.jpg"), "--nacp=" + os.path.join(OUT, "tombi.nacp"), "--romfsdir=" + rom])
print("built %s (%.1f MB)" % (nro, os.path.getsize(nro) / 1e6))
