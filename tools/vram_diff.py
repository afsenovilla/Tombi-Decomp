#!/usr/bin/env python3
"""Finds the drawings in the video memory pages of one disc of the game that another disc does not have anywhere.

Two discs rarely keep a drawing at the same place, so the pages are not compared one against one. Every 8 x 4 texel window of every page
gets a hash, one in eight is kept (always the same ones, whatever the position), and a spot is "new" when the other disc has none of the
kept windows around it. Flat windows do not count.

Usage: python3 tools/vram_diff.py DISC_FS REFERENCE_FS[,MORE...] OUT_DIR [--min N] [--only TEXT]
Writes OUT_DIR/<page>.png (grey, the new spots bright, the rest dimmed) and prints the boxes. Nothing of it goes into the repository."""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import area000 as A     # noqa: E402

BW, BH, KEEP = 8, 4, 8
SKIP = (".STR", ".XA", ".DA", ".VB", ".VH", ".BIN", ".EXE", ".CNF", ".WVD", ".WSS", ".RAW", ".WFM")


def pages(fs):
    """Yields (name, texel indexes, h x w) for every file of a disc that can be a 256 line page of 16-colour texels."""
    for root, _, files in sorted(os.walk(fs)):
        for f in sorted(files):
            if f.upper().endswith(SKIP):
                continue
            p = os.path.join(root, f)
            d = open(p, "rb").read()
            try:
                d = A.gam_unpack(d) if d[:4] == b"GAM\0" else d
            except (ValueError, IndexError):
                continue
            if len(d) < 0x4000 or len(d) % 512 not in (0, 4, 8):
                continue
            d = d[:len(d) // 512 * 512]
            if len(d) % 0x4000 or len(d) > 0x40000:        # pages are 32 words wide or a multiple
                continue
            b = np.frombuffer(d, np.uint8).reshape(256, -1)
            yield os.path.relpath(p, fs), np.stack([b & 15, b >> 4], -1).reshape(256, -1)


def hashes(a):
    """Hash of every window of a page, and which ones are kept (not flat, and one in KEEP)."""
    a = a.astype(np.uint64)
    row = np.zeros((a.shape[0], a.shape[1] - BW + 1), np.uint64)
    for i in range(BW):
        row = row * np.uint64(16) + a[:, i:a.shape[1] - BW + 1 + i]
    h = np.zeros((a.shape[0] - BH + 1, row.shape[1]), np.uint64)
    for i in range(BH):
        h = (h ^ row[i:a.shape[0] - BH + 1 + i]) * np.uint64(0x9E3779B97F4A7C15)
        h ^= h >> np.uint64(29)
    step = a[:, 1:] != a[:, :-1]
    c = np.pad(np.cumsum(np.cumsum(step, 0), 1), ((1, 0), (1, 0)))
    n = c[BH:, BW - 1:] - c[:-BH, BW - 1:] - c[BH:, :-(BW - 1)] + c[:-BH, :-(BW - 1)]
    return h, (n >= 5) & (h % np.uint64(KEEP) == 0)


def blocks(new, known):
    """Boxes of 16 x 16 cells joined together where the new windows outnumber the known ones."""
    from scipy import ndimage
    size = (new.shape[0] // 16 + 1, new.shape[1] // 16 + 1)
    def count(m):
        """Counts the marks per cell."""
        y, x = np.nonzero(m)
        o = np.zeros(size, int)
        np.add.at(o, (y // 16, x // 16), 1)
        return o
    a, b = count(new), count(known)
    cell = (a >= 4) & (a > 2 * b)
    lab, _ = ndimage.label(cell, np.ones((3, 3)))
    out = []
    for i, s in enumerate(ndimage.find_objects(lab)):
        out.append((s[1].start * 16, s[0].start * 16, s[1].stop * 16, s[0].stop * 16, int((lab[s] == i + 1).sum())))
    return cell, out


def main(argv):
    """Command line."""
    least = int(argv[argv.index("--min") + 1]) if "--min" in argv else 2
    only = argv[argv.index("--only") + 1] if "--only" in argv else ""
    fs, refs, out = argv[:3]
    os.makedirs(out, exist_ok=True)
    have = []
    for r in refs.split(","):
        for _, a in pages(r):
            h, k = hashes(a)
            have.append(np.unique(h[k]))
    have = np.unique(np.concatenate(have))
    grey = np.array([0] + [60 + 13 * i for i in range(15)], np.uint8)
    for name, a in pages(fs):
        if only not in name:
            continue
        h, k = hashes(a)
        seen = have[np.minimum(np.searchsorted(have, h), len(have) - 1)] == h
        cell, bx = blocks(k & ~seen, k & seen)
        bx = [b for b in bx if b[4] >= least]
        if not bx:
            continue
        print("%-28s %4d x 256 texels, %3d new cells of %4d: %s" % (name, a.shape[1], cell.sum(), (k.any()) * a.shape[1],
              " ".join("%d,%d-%d,%d" % b[:4] for b in bx[:12])))
        g = grey[a]
        m = np.kron(cell, np.ones((16, 16), bool))[:256, :a.shape[1]]
        im = Image.fromarray(np.stack([np.where(m, g, g // 3)] * 2 + [np.where(m, g, g // 3 + 40)], -1).astype(np.uint8))
        ImageDraw.Draw(im).text((2, 2), "%s" % name, fill=(255, 255, 0))
        im.save(os.path.join(out, name.replace("/", "_") + ".png"))


if __name__ == "__main__":
    main(sys.argv[1:])
