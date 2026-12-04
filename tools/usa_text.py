#!/usr/bin/env python3
"""Text patches on the USA disc (Tomba!, SCUS-94236), first stage: the dialogue banks.

The USA disc has no *.WFM files: its WFM3 banks (the same format, tools/wfm_py.py) are sections of the GAM-compressed
area containers (AREAnn/A0xx.GAM, D*.GAM).  A container unpacks to the sections of the area's load list
(SYS/LDARnn.BIN: 20-byte entries, the type in the top byte of the word at +4, the size at +12) one after another,
4-aligned; a bank is a section of type 0xD0 + n.  Every USA bank has a PAL English twin with the same dialogues in the
same order (docs/USA.md "English text: USA vs PAL"), told apart by its number of dialogues (BANKS below), so the
"edits" of a text patch (PAL path -> {index: text}) apply to it as they are.

  usa_text.py list USA_FS                      the banks: file, offset, size, dialogues, glyphs, PAL twin
  usa_text.py dump USA_FS PAL_NAME [N]         the first N (all) dialogues of the bank paired with e.g. MFNT000B
  usa_text.py build USA_FS PATCH.json OUT_DIR  the patched files (containers repacked, load lists with the new sizes)
                                               under OUT_DIR, and a check that every edited dialogue reads back

Not done here (docs/STATUS.md): the event titles (the CFNT999B bank: its layout lists live in the overlays), the
sub-screens' banks of SYSTEM/DSPSUB*.BIN, the file table of SCUS_942.36 (the repacked containers change size), the
.tpatch form and the runtime side.
"""
import argparse, glob, json, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gam_py
import wfm_py as W

# dialogues in the bank -> the PAL English file with the same dialogues (every count is different)
BANKS = {136: "CFNT999B", 174: "MFNT000B", 118: "MFNT001B", 345: "MFNT010B", 461: "MFNT020B", 259: "MFNT030B",
         258: "MFNT040B", 318: "MFNT050B", 220: "MFNT060B", 213: "MFNT080B", 223: "MFNT090B", 275: "MFNT100B",
         267: "MFNT110B", 208: "MFNT130B", 227: "MFNT140B", 249: "MFNT160B", 290: "MFNT170B", 247: "MFNT180B",
         424: "MFNT190B"}
ENTRY = struct.Struct("<hBBIIIi")


def usa_charmap():
    """the PAL table plus the retouched USA glyphs (tools/wfm_charmap_usa.json), installed for wfm_py"""
    cm = W.charmap()
    cm.update(json.load(open(os.path.join(HERE, "wfm_charmap_usa.json"), encoding="utf-8")))
    return cm


class Bank:
    def __init__(self, rel, off, data):
        self.rel, self.off = rel, off
        self.w = W.decode(data)
        self.size = len(W.encode(self.w))
        if W.encode(self.w) != data[:self.size]:
            raise SystemExit("%s @%X: the bank does not round-trip" % (rel, off))
        self.pal = BANKS.get(len(self.w.dialogues))


def containers(fs):
    """{relative path: unpacked bytes} of the area files that hold a bank"""
    out = {}
    for f in sorted(glob.glob(os.path.join(fs, "AREA*", "*.GAM")) + glob.glob(os.path.join(fs, "AREA*", "*.000"))):
        raw = open(f, "rb").read()
        try:
            d = gam_py.unpack(raw) if raw[:4] == b"GAM\0" else raw
        except Exception:
            continue
        if b"WFM3" in d:
            out[os.path.relpath(f, fs).replace(os.sep, "/")] = d
    return out


def banks(fs):
    """[Bank] of every area container, and the unpacked containers"""
    usa_charmap()
    cont, out = containers(fs), []
    for rel, d in cont.items():
        o = d.find(b"WFM3")
        while o >= 0:
            out.append(Bank(rel, o, d[o:]))
            o = d.find(b"WFM3", o + 4)
    return out, cont


def fix_list(lst, area_rel, old, new):
    """the load list with the size of every bank section of `old` bytes (4-aligned) set to `new`; the count changed"""
    lst, n = bytearray(lst), 0
    for o in range(0, len(lst) - 19, 20):
        _, _, _, word, _, size, _ = ENTRY.unpack_from(lst, o)
        if word >> 28 == 0xD and size == (old + 3 & ~3):
            struct.pack_into("<I", lst, o + 12, new + 3 & ~3)
            n += 1
    return bytes(lst), n


def cmd_list(a):
    bs, _ = banks(a.fs)
    for b in bs:
        print("%-18s @%05X  %5d bytes  %3d dialogues  %3d glyphs  %s" % (b.rel, b.off, b.size, len(b.w.dialogues),
                                                                        len(b.w.glyphs), b.pal or "?"))
    print("%d banks in %d files" % (len(bs), len({b.rel for b in bs})))


def cmd_dump(a):
    bs, _ = banks(a.fs)
    b = next(b for b in bs if b.pal == a.name)
    for k, d in enumerate(b.w.dialogues[:a.n or None]):
        print("#%d %r" % (k, W.words_to_text(b.w, d.words, d.font)))


def cmd_build(a):
    patch = json.load(open(a.patch, encoding="utf-8"))
    edits = {}                                   # PAL base name -> {index: text} (the copies in other areas agree)
    for path, e in patch.get("edits", {}).items():
        edits.setdefault(os.path.splitext(os.path.basename(path))[0], {}).update({int(k): v for k, v in e.items()})
    bs, cont = banks(a.fs)
    pool = W.GlyphPool()
    for b in bs:
        pool.add(b.w)
    shifts = {int(h): v for h, v in patch.get("glyphShift", {}).items()}
    new, done, errors = {}, 0, []
    for b in bs:
        e = edits.get(b.pal)
        if not e or b.pal.startswith("CFNT"):    # (the titles: not yet, see the module text)
            continue
        for idx, text in sorted(e.items()):
            d = b.w.dialogues[idx]
            try:
                d.words = W.text_to_words(b.w, text, d.font, pool)
                done += 1
            except W.WfmError as ex:
                errors.append("%s (%s) #%d: %s" % (b.rel, b.pal, idx, ex))
        if shifts:
            W.shift_glyphs(b.w, shifts)
        new[(b.rel, b.off)] = W.encode(b.w)
    if errors:
        print("\n".join(errors[:40]))
        raise SystemExit("%d errors, nothing written" % len(errors))
    lists = {}
    for rel, d in cont.items():
        mine = sorted((b for b in bs if b.rel == rel and (rel, b.off) in new), key=lambda b: -b.off)
        if not mine:
            continue
        d = bytearray(d)
        lrel = "SYS/LDAR%s.BIN" % rel[4:6]
        lst = lists.get(lrel) or open(os.path.join(a.fs, lrel), "rb").read()
        for b in mine:
            data = new[(rel, b.off)]
            old, size = b.size + 3 & ~3, len(data) + 3 & ~3
            d[b.off:b.off + old] = data + b"\0" * (size - len(data))
            if size != old:
                lst, n = fix_list(lst, rel, b.size, len(data))
                if not n:
                    raise SystemExit("%s @%X: no entry of %d bytes in %s" % (rel, b.off, old, lrel))
        lists[lrel] = lst
        out = os.path.join(a.out, rel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        raw = open(os.path.join(a.fs, rel), "rb").read()
        packed = gam_py.pack(bytes(d)) if raw[:4] == b"GAM\0" else bytes(d)
        if raw[:4] == b"GAM\0" and gam_py.unpack(packed) != bytes(d):
            raise SystemExit("%s: the repacked container does not unpack to itself" % rel)
        open(out, "wb").write(packed)
        print("%-18s %7d -> %7d bytes (unpacked %d -> %d)" % (rel, len(raw), len(packed), len(cont[rel]), len(d)))
    for lrel, lst in lists.items():
        out = os.path.join(a.out, lrel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        open(out, "wb").write(lst)
    # read back: every edited dialogue of the written files decodes to the patch's text
    back, _ = banks(a.out)
    bad = 0
    for b in back:
        e = edits.get(b.pal) or {}
        if b.pal.startswith("CFNT"):
            continue
        for idx, text in e.items():
            d = b.w.dialogues[idx]
            if W.words_to_text(b.w, d.words, d.font).strip() != W.words_to_text(b.w, W.text_to_words(b.w, text, d.font, pool), d.font).strip():
                bad += 1
    print("%d dialogues written in %d banks; %d do not read back" % (done, len(new), bad))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list"); p.add_argument("fs"); p.set_defaults(f=cmd_list)
    p = sub.add_parser("dump"); p.add_argument("fs"); p.add_argument("name"); p.add_argument("n", nargs="?", type=int); p.set_defaults(f=cmd_dump)
    p = sub.add_parser("build"); p.add_argument("fs"); p.add_argument("patch"); p.add_argument("out"); p.set_defaults(f=cmd_build)
    a = ap.parse_args()
    a.f(a)


if __name__ == "__main__":
    main()
