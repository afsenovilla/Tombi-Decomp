#!/usr/bin/env python3
"""Generates tools/wfm_charmap.json: glyph bitmap hash -> character, learned from the output of tools/wfm.py.

The WFM files carry no character codes, only bitmaps. `tools/wfm.py decode` (the TombaTools fork) recognises the bitmaps
by comparing them with the reference fonts it ships; this script copies that knowledge into a small table of hashes
(height, width, SHA-1 of the 4bpp bitmap -> character) so that tools/wfm_py.py and tools/text_editor.py need neither the
fork nor the original files at run time. The table holds hashes only, no bitmaps.

  tools/wfm.py decode                      # -> build/wfm
  python3 tools/wfm_charmap_gen.py [build/wfm] [-o tools/wfm_charmap.json]
"""
import argparse, glob, json, os, sys
import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wfm_py

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# the reference fonts have no 8 px lowercase z, so wfm.py labels its small glyph 'Z' (the 8 px font has two Z bitmaps: the
# full-height capital aef0ef9a0232 and this x-height one, used in "Pez", "azul", "Benzin"); relabel it by hand
OVERRIDES = {"8:8:b610f5095df5": "z",   # 8 px lowercase z (azul, Pez)
             "24:16:fe10decaa8c4": "x",  # 24 px lowercase x (PhoeniX, BoX, auX): the only x of the title font
             # the Steam PAL image (Rev 0, docs/STEAM.md section 1) redraws the face-button glyphs of the F/G/I/P/S
             # dialogue fonts as letters in the same slots: they still stand for the same buttons
             "16:12:17bf479f2306": "\u2715",   # A (cross)
             "16:12:718992f682a0": "\u25cb",   # B (circle)
             "16:12:4e5e03e86b2b": "\u25a1",   # X (square)
             "16:12:340ba62442be": "\u25b3"}   # Y (triangle)


def main():
    """Writes which character each glyph of the disc is."""
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("src", nargs="?", default=os.path.join(ROOT, "build", "wfm"))
    p.add_argument("-o", "--out", default=os.path.join(ROOT, "tools", "wfm_charmap.json"))
    a = p.parse_args()
    table, conflicts = {}, []
    # entries labelled by hand (accented letters, icons, ...) are kept; only the learned ones are refreshed
    if os.path.isfile(a.out):
        table.update(json.load(open(a.out, encoding="utf-8")))
    files = sorted(glob.glob(os.path.join(a.src, "*", "*", "dialogues.yaml")))
    for f in files:
        y = yaml.safe_load(open(f, encoding="utf-8"))
        for g in y.get("glyphs", []):
            ch = g.get("char")
            if not ch:
                continue
            k = wfm_py.glyph_key(g["height"], g["width"], bytes.fromhex(g["image"]))
            ch = OVERRIDES.get(k, ch)
            if table.setdefault(k, ch) != ch:
                conflicts.append((f, k, table[k], ch))
    table.update(OVERRIDES)
    for c in conflicts[:10]:
        print("conflict", c, file=sys.stderr)
    json.dump(dict(sorted(table.items())), open(a.out, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
    print("%d bitmaps -> %d characters (%d files, %d conflicts) -> %s"
          % (len(table), len(set(table.values())), len(files), len(conflicts), a.out))
    return 1 if conflicts else 0


if __name__ == "__main__":
    sys.exit(main())
