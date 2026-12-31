"""The game versions this repo builds from ONE shared src/ tree (sotn-decomp / psx_tomba multi-version scheme).

Each version is keyed by its lower-case disc serial. The reference version (PAL, sces01331) keeps the historical
layout (config/<prog>.yaml, asm/<prog>/, build/); every other version has config/<serial>/ (splat configs,
symbol_addrs_<prog>.txt, reuse.txt), asm/<serial>/<prog>/ and build/<serial>/. The C of every version lives in src/:
the build defines VERSION_<SERIAL> (tools/ncheck.py EXTRA_CPP) and a file can carry `#if defined(VERSION_SLPS_01144)`
branches (written by tools/version_share.py). See docs/JP.md, docs/JPDEMO.md and the README.

Per version: the game dir, the macro serial, the old names accepted by --version, and per program: (decomp.dev
category name, file name as passed to tools/xmatch.py, vram of xmatch offset 0, first file offset that belongs to
this program). The last field skips the X00 code that every JP area overlay repeats at its start (it is counted
once, in x00).
"""

JP_OVL = 0x800E9AF8   # retail JP overlay base (jal targets on prologues, like the demo estimate)
JP_SHARED = 0x2B680   # every JP X<nn>.BIN starts with these bytes of X00.BIN; the area part follows
USA_OVL = 0x800E7388  # retail USA overlay base (jal targets on X00 prologues; PAL 0x800E8028)
USA_SHARED = 0x2DE6C  # every USA X<nn>.BIN starts with these bytes of X00.BIN (like JP_SHARED)
# USA SYSTEM code overlays (SYSTEM/<NAME>.BIN, loaded at USA_OVL) -> the PAL module of tools/sysovl.py they pair with
USA_SYSOVL = {"dspsub": "d0spsub", "dspsub2": "d0spsub2", "dspsub3": "d0spsub3", "gover": "g0over",
              "info": "i0nfo", "info2": "i0nfo2", "info3": "i0nfo3", "optsub00": "o0ptsub0"}
# PAL Rev 0 (July 1998, MAIN0.EXE sha1 118459ce; SCES-01331 / SCES-01330, the Steam "Tomba! Special Edition" disc):
# the PAL Rev 1 layout (EXE/MAIN0..8.EXE, AREAnn/X0nn.BIN, SYSTEM/D0SPSUB.BIN ...) at other addresses. See docs/REV0.md.
REV0_OVL = 0x800E7B28  # overlay base (jal targets on X000 prologues; Rev 1 0x800E8028)
REV0_SHARED = 0x2DE38  # every Rev 0 X0nn.BIN starts with these bytes of X000.BIN (Rev 1 0x2DE7C)
REV0_SYSOVL = {p: p for p in ("d0spsub", "d0spsub2", "d0spsub3", "g0over", "i0nfo", "i0nfo2", "i0nfo3", "o0ptsub0")}
# JP SYSTEM code overlays (same names as USA, no GOVER on the JP disc), loaded at JP_OVL
JP_SYSOVL = {p: m for p, m in USA_SYSOVL.items() if p != "gover"}

REFERENCE = "sces01331"
SERIALS = {"sces01331": "SCES_01331", "slps01144": "SLPS_01144", "slpm80165": "SLPM_80165", "pcpx96084": "PCPX_96084",
           "beta980203": "BETA_980203", "scus94236": "SCUS_94236", "sces01331r0": "SCES_01331_R0"}
ALIASES = {"pal": "sces01331", "jp": "slps01144", "jpdemo": "slpm80165", "prepre8": "pcpx96084", "beta": "beta980203", "usa": "scus94236", "rev0": "sces01331r0", "palrev0": "sces01331r0"}
BETA_OVL = 0x800EDAA8  # overlay base of the 1998-02-03 English preview (jal targets on X00 prologues)

VERSIONS = {
    "slpm80165": {
        "game": "game_jpdemo", "serial": "SLPM_80165",
        "progs": {"slpm80165": ("SLPM_801.65", "SLPM_801.65", 0x80010000, 0),
                  "x00": ("X00.BIN (SYSTEM)", "X00.BIN", 0x800E7698, 0)},
    },
    # PrePre Vol. 8 (PCPX-96084), Sony's Japanese demo compilation: the oldest known Tomba build (TOMBA/TOMBA.EXE,
    # one executable, no overlays). See docs/PREPRE8.md.
    "pcpx96084": {
        "game": "game_prepre8", "serial": "PCPX_96084",
        "progs": {"tomba": ("TOMBA.EXE (PrePre 8)", "TOMBA.EXE", 0x80010000, 0)},
    },
    # "Tomba! (Beta prototype) (1998-02-03)", CD-R "TOMBI NTSC Preview Version": English text, JP-style layout, boot
    # SLPS_011.44 (the JP serial, but a different executable). Serial-less, so the key is the build date. See
    # docs/BETA_980203.md.
    "beta980203": {
        "game": "game_beta980203", "serial": "BETA_980203",
        "progs": {"beta980203": ("SLPS_011.44 (beta 1998-02-03)", "SLPS_011.44", 0x80010000, 0),
                  "x00": ("X00.BIN (SYSTEM, beta)", "X00.BIN", BETA_OVL, 0)},
    },
    "slps01144": {
        "game": "game_jp", "serial": "SLPS_01144",
        "progs": dict([("slps01144", ("SLPS_011.44", "SLPS_011.44", 0x80010000, 0)),
                       ("x00", ("X00.BIN (AREA00)", "X00.BIN", JP_OVL, 0))]
                      + [("x%02d" % n, ("X%02d.BIN (AREA%02d)" % (n, n), "X%02d.BIN" % n, JP_OVL, JP_SHARED))
                         for n in (1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 13, 14, 16, 17, 18, 19)]
                      # SYSTEM code overlays: raw blobs at the area overlay base, see JP_SYSOVL
                      + [(p, ("%s.BIN (SYSTEM)" % p.upper(), "%s.BIN" % p.upper(), JP_OVL, 0)) for p in JP_SYSOVL]),
    },
    # USA retail "Tomba!" (SCUS-94236): the JP layout (two-digit X<nn>.BIN, shared X00 prefix). See docs/USA.md.
    "scus94236": {
        "game": "game_usa/fs", "serial": "SCUS_94236",
        "progs": dict([("scus94236", ("SCUS_942.36", "SCUS_942.36", 0x80010000, 0)),
                       ("x00", ("X00.BIN (AREA00)", "X00.BIN", USA_OVL, 0))]
                      + [("x%02d" % n, ("X%02d.BIN (AREA%02d)" % (n, n), "X%02d.BIN" % n, USA_OVL, USA_SHARED))
                         for n in (1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 13, 14, 16, 17, 18, 19)]
                      # SYSTEM code overlays: raw blobs at the area overlay base (PAL's at 0x800E8028), see USA_SYSOVL
                      + [(p, ("%s.BIN (SYSTEM)" % p.upper(), "%s.BIN" % p.upper(), USA_OVL, 0)) for p in USA_SYSOVL]),
    },
    # PAL Rev 0: programs named like USA / JP (main exe = the version key, x00 = X000.BIN, x01.. = X0nn.BIN with the
    # X000 prefix, the SYSTEM overlays under their PAL names), so the shared tools treat it like the other versions.
    "sces01331r0": {
        "game": "game_rev0/fs", "serial": "SCES_01331_R0",
        "progs": dict([("sces01331r0", ("MAIN0.EXE (Rev 0)", "MAIN0.EXE", 0x80010000, 0)),
                       ("x00", ("X000.BIN (AREA00, Rev 0)", "X000.BIN", REV0_OVL, 0))]
                      + [("x%02d" % n, ("X0%02d.BIN (AREA%02d, Rev 0)" % (n, n), "X0%02d.BIN" % n, REV0_OVL, REV0_SHARED))
                         for n in (1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 13, 14, 16, 17, 18, 19)]
                      + [(p, ("%s.BIN (SYSTEM, Rev 0)" % p.upper(), "%s.BIN" % p.upper(), REV0_OVL, 0)) for p in REV0_SYSOVL]),
    },
}

# PAL program whose src directory holds the shared C of a version program (main exe and X00 -> src/, xNN -> src/x0NN/)
def pal_prog(ver, prog):
    if prog in ("slps01144", "slpm80165", "tomba", "beta980203", "scus94236", "sces01331r0"): return "main0"
    if ver == "scus94236" and prog in USA_SYSOVL: return USA_SYSOVL[prog]
    if ver == "slps01144" and prog in JP_SYSOVL: return JP_SYSOVL[prog]
    if ver == "sces01331r0" and prog in REV0_SYSOVL: return prog
    return "x0" + prog[1:]


def pal_src_dir(ver, prog):
    """Source folder of the PAL program that corresponds to a version's."""
    p = pal_prog(ver, prog)
    return "src" if p in ("main0", "x000") else "src/" + p


def canon(v):
    """Canonical version key (serial) for a --version value (serial, SLPS_01144 style, or old alias jp/jpdemo)."""
    v = v.lower().replace("_", "")
    v = ALIASES.get(v, v)
    if v != REFERENCE and v not in VERSIONS:
        raise SystemExit("unknown version %r (known: %s; aliases %s)" % (v, ", ".join([REFERENCE] + list(VERSIONS)),
                                                                          ", ".join(ALIASES)))
    return v


def version_arg(argv, default="slpm80165"):
    """Canonical value of --version in argv (default: the demo, for the original demo-only command lines)."""
    return canon(argv[argv.index("--version") + 1]) if "--version" in argv else default
