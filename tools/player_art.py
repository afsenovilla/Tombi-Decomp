#!/usr/bin/env python3
"""Pictures for --player-art (port2/runtime/guise.c): the player drawn as somebody else.

  tools/player_art.py MAP.json OUT.part

MAP.json: {"pictures": {name: PNG path relative to the map}, "frames": {"25": name, "9-24": [name, ...]}, "default": name}.
The PNGs are 64 x 64 RGBA facing right, at most 15 colours among them all, the feet on row 56, the body centred on column 32.
A range takes the names of its list in turn, stretched over the range.  Pictures of the disc stay out of the repository."""
import json, os, struct, sys
from PIL import Image

FRAMES, W, H = 358, 60, 64


def rgb555(c):
    return c[0] >> 3 | (c[1] >> 3) << 5 | (c[2] >> 3) << 10


def build(path):
    m = json.load(open(path, encoding="utf-8"))
    pal, pics, index = [], [], {}
    for name, png in m["pictures"].items():
        im = Image.open(os.path.join(os.path.dirname(path), png)).convert("RGBA")
        if im.size != (64, 64):
            sys.exit("%s: %dx%d, not 64x64" % (png, *im.size))
        out = bytearray()
        for y in range(H):
            row = []
            for x in range(W):
                p = im.getpixel((x + 2, y))
                if p[3] < 128:
                    row.append(0)
                    continue
                c = rgb555(p) or 0x8000          # (0 is transparent on the console)
                if c not in pal:
                    pal.append(c)
                row.append(pal.index(c) + 1)
            out += bytes(a | b << 4 for a, b in zip(row[::2], row[1::2]))
        index[name] = len(pics)
        pics.append(bytes(out))
    if len(pal) > 15:
        sys.exit("%d colours, 15 at most" % len(pal))
    default = index[m["default"]] if m.get("default") else 0xFFFF
    table = [default] * FRAMES
    for key, names in m["frames"].items():
        a, b = (key.split("-") + [key])[:2] if "-" in key else (key, key)
        a, b = int(a), int(b)
        names = [names] if isinstance(names, str) else names
        for f in range(a, b + 1):
            table[f] = index[names[(f - a) * len(names) // (b - a + 1)]]
    return (b"PART" + struct.pack("<HH", FRAMES, len(pics)) + struct.pack("<16H", 0, *(pal + [0] * (15 - len(pal))))
            + struct.pack("<%dH" % FRAMES, *table) + b"".join(pics))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    open(sys.argv[2], "wb").write(build(sys.argv[1]))
