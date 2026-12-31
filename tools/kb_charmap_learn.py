#!/usr/bin/env python3
"""Learns the 16 px dialogue glyphs the testing languages' text patches draw (Polish, Armenian: letters the disc has no
glyph of, made by wfm_py.GlyphPool._synth) for tools/kb_charmap_gen.py -> port2/runtime/kb_charmap.inc, so that
runtime/kb_text.c can read those dialogues (the keyboard's "key" instead of "button").  It runs a text patch pipeline
with GlyphPool._synth wrapped and records (height, width, sha1 of the 4bpp pixels) -> character.  Hashes only.

  python3 tools/kb_charmap_learn.py tools/kb_charmap_testlangs.json tools/text_patch.py apply game/disc/Tombi.bin \\
      patches/pl_test.tombipatch.json --files-out /tmp/out_pl
  python3 tools/kb_charmap_learn.py tools/kb_charmap_testlangs.json tools/usa_text.py build data_usa \\
      patches/pl_test.tombipatch.json /tmp/usa_pl
  (the same with hy_test), then python3 tools/kb_charmap_gen.py
"""
import json, os, runpy, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wfm_py as W


def main():
    """Learns which character each glyph is, from the port's fonts."""
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    out, argv = sys.argv[1], sys.argv[2:]
    seen = {}
    orig = W.GlyphPool._synth

    def synth(self, ch, h, clut):
        """Notes each glyph as it is made."""
        g = orig(self, ch, h, clut)
        if g is not None and h == 16:
            seen[W.glyph_key(g.height, g.width, g.image)] = ch
        return g

    W.GlyphPool._synth = synth
    sys.argv = argv
    try:
        runpy.run_path(argv[0], run_name="__main__")
    except SystemExit as e:
        if e.code not in (None, 0):
            raise
    table = json.load(open(out, encoding="utf-8")) if os.path.exists(out) else {}
    table.update(seen)
    with open(out, "w", encoding="utf-8") as f:
        json.dump(dict(sorted(table.items())), f, ensure_ascii=False, indent=0)
        f.write("\n")
    print("%d glyphs learned, %d in %s" % (len(seen), len(table), out))


if __name__ == "__main__":
    main()
