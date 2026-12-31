#!/usr/bin/env python3
"""Writes config/<version>/symbol_addrs_<prog>.txt (PAL names at demo/JP addresses) from a tools/xmatch.py csv.
Version slpm80165 (the demo, default) or slps01144 (--version slps01144; old aliases jpdemo / jp work too);
programs and bases come from tools/versions.py. PAL names are kept; a function without a PAL name gets the
version-only name func_<addr>_<serial>, like the shared src tree.

  python3 -I tools/xmatch.py game_jpdemo/SLPM_801.65 game_jpdemo/SYSTEM/X00.BIN --csv build/slpm80165/xmatch.csv
  python3 -I tools/jpdemo_syms.py build/slpm80165/xmatch.csv
  python3 -I tools/xmatch.py game_jp/SLPS_011.44 game_jp/SYSTEM/X*.BIN --csv build/slps01144/xmatch.csv
  python3 -I tools/jpdemo_syms.py build/slps01144/xmatch.csv --version slps01144

Needs the PAL files and symbols only to run xmatch; the generated symbol files are committed, so the demo report
(tools/build_report.py --version slpm80165) runs from the demo disc alone. See docs/JPDEMO.md.
"""
import csv, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from versions import VERSIONS, version_arg

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# demo file (as passed to xmatch) -> (symbol file, vram of xmatch offset 0)
TARGETS = {"SLPM_801.65": ("slpm80165", 0x80010000), "X00.BIN": ("x00", 0x800E7698)}
# Below these addresses the code is game code, where a tiny library piece (`*_OBJ_<offset>`, an inner label of a PAL
# library object) can only be a false pairing with a function epilogue; such rows would cut the real function short.
GAME_END = {"slpm80165": 0x80051000, "x00": 0xFFFFFFFF}


def main():
    """Writes the symbol files of a demo."""
    ver = version_arg(sys.argv)
    # file (as passed to xmatch) -> (symbol file, vram of xmatch offset 0, first offset of the program)
    TARGETS = {f: (prog, vram, start) for prog, (_, f, vram, start) in VERSIONS[ver]["progs"].items()}
    # only the programs whose file is in the csv: a csv of some files (e.g. the USA SYSTEM overlays) leaves the
    # symbol files of the others as they are
    rows = list(csv.DictReader(open(sys.argv[1])))
    seen_files = {os.path.basename(r["target"]) for r in rows}
    out = {mod: [] for f, (mod, _, _) in TARGETS.items() if f in seen_files}
    for r in rows:
        base = os.path.basename(r["target"])
        if base not in TARGETS: continue
        mod, vram, start = TARGETS[base]
        if int(r["offset"], 16) < start: continue
        out[mod].append((vram + int(r["offset"], 16), r["name"], int(r["size"]), r["module"], r["pal_addr"], r["identical"]))
    for mod, rows in out.items():
        seen, lines = set(), []
        for a, name, size, pm, pa, ident in sorted(rows):
            if re.fullmatch(r"\w+_OBJ_[0-9A-F]+", name) and a < GAME_END.get(mod, 0xFFFFFFFF):
                continue
            # generic PAL names (func_/FUN_<PAL address>) would clash with splat's names at demo addresses
            n = "func_%08X_%s" % (a, ver) if re.fullmatch(r"(func|FUN)_[0-9A-Fa-f]{8}", name) else name
            while n in seen: n += "_"
            seen.add(n)
            lines.append("%s = 0x%08X; // type:func size:0x%X  PAL %s %s%s" % (n, a, size, pm, pa, " identical" if ident == "1" else ""))
        p = os.path.join(ROOT, "config", ver, "symbol_addrs_%s.txt" % mod)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, "w").write("\n".join(lines) + "\n")
        print(p, len(lines))


if __name__ == "__main__":
    main()
