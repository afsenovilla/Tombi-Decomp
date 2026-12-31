#!/usr/bin/env python3
"""Writes port2/runtime/ach_icon_parts.inc: where on the disc the pixels of the sprites that Steam's achievement icons
show are (docs/ACHIEVEMENTS.md "Icons without Steam").  Coordinates only: resource names, word offsets, sizes and
palette offsets.  The port reads the bytes from the player's own disc at run time (runtime/ach_icons.c).

  python3 tools/extract_sprites.py game/disc/Tombi.bin /tmp/ext --only sprites,animations
  python3 tools/ach_icon_table.py /tmp/ext [--check]

For every SPR frame below the tool rebuilds the VRAM the extractor used (tools/vram.py: the same load lists and tpage
offset as the frame's manifest), finds for every part the load record its texels and its palette came from, and writes
the record's name and the offsets in it.  --check redraws every frame from the table alone and compares it with the
extractor's PNG (they must be equal pixel for pixel).
"""
import json, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import area000 as A
import vram as V

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "port2", "runtime", "ach_icon_parts.inc")

# the winged fork pig's records (see pig_fly)
PIG_RECS = (("SYSTEM/A02600.000", 64, 0, 192, 256), ("AREA03/CLUT03.GAM", 128, 480, 256, 32))
# (label, extractor folder under spr/, frame): the SPR frames of the icons drawn from sprites
SPR = [
    ("pants", "AREA00/list00/spr34", 174),       # Shred Threads: the Flash Pants
    ("vitality", "AREA00/list00/spr34", 172),    # Cat's Nine Lives: the vitality ring "16"
    ("tomba", "AREA00/list00/spr34", 57, 1),     # Eventful Evening: Tomba standing (the HUD page next to the others: tpage + 1)
    ("pig_fire", "AREA14/list04/spr32", 0),      # the Evil Pigs, each in its own room of the pigs' area
    ("pig_ghost", "AREA14/list07/spr32", 0),
    ("pig_mouse", "AREA14/list02/spr32", 0),
    ("pig_storm", "AREA14/list01/spr32", 1),
    ("pig_water", "AREA14/list03/spr32", 0),
    ("pig_forest", "AREA14/list05/spr32", 0),
    ("pig_jungle", "AREA14/list06/spr32", 0),
    ("pig_real", "AREA14/list08/spr32", 50),
    # the port's own achievements (only game sprites: the user, 2026-12-17)
] + [("race_%d" % d, "AREA06/list01/spr33", 16 + d) for d in range(10)] + [
    ("race_min", "AREA06/list01/spr33", 26),       # the race timer's ' and "
    ("race_sec", "AREA06/list01/spr33", 27),
    # When Pigs Fly: a winged fork pig of the Lava Caves (the user: "uno de los cerdos voladores de la cueva").  The
    # extractor's VRAM guess for this table is wrong (tpage offset 5; the game draws it from page 1), so the frame is
    # resolved on the records a run of the Lava Caves shows there (PORT_VRAM_RAW dump, 2026-12-17): the pig's page
    # SYSTEM/A02600.000 at VRAM (64, 0), 192 words wide, its palette in AREA03/CLUT03.GAM at (128, 480)
    ("pig_fly", "AREA03/list03/spr35", 8, -4, PIG_RECS),      # flying, the fork held out
    # Seven Missing Dwarves: the rescued dwarves (red scarves) of the Dwarf Village, facing front, standing
    # (the user, 2026-12-18: "metes 7 iconos de enanos")
    ("dwarf", "AREA02/list02/spr37", 65),
]


def context(man):
    """Reads a sprite manifest: load list, index and palette of the sprite."""
    src = man["source"]
    ld = "AR" + man["load_list"].split()[0][4:]
    idx = int(man["load_list"].split()[-1])
    if src.get("context") == "resident":
        return V.resident_context(ld)
    return V.ctx_get(ld, idx, src.get("sys_list"))


def rec_at(v, x, y, w=1, h=1, extra=()):
    """The last load record that covers the word rect (x, y, w, h) whole (the entry's own records first)."""
    for name, rx, ry, rw, rh in extra:
        if rx <= x and x + w <= rx + rw and ry <= y and y + h <= ry + rh:
            return name, rx, ry, rw
    for name, rx, ry, rw, rh, kind in reversed(v.recs):
        if rx <= x and x + w <= rx + rw and ry <= y and y + h <= ry + rh:
            return name, rx, ry, rw
    return None


def resolve(ext, folder, fi, tpd=0, extra=()):
    """Finds a sprite's frame and returns its rectangle in the disc's files."""
    man = json.load(open(os.path.join(ext, "spr", folder, "manifest.json")))
    v = context(man)
    fr = man["frame_list"][fi]
    W, H = fr["size"]
    ox, oy = fr["origin"]
    parts = []
    for p in fr["parts"]:
        if p.get("blank"):
            continue
        tp = int(p["tpage"], 16) + man["tpage_offset"] + tpd
        cl = int(p["clut"], 16)
        if (tp >> 7) & 3:
            raise SystemExit("%s %d: not a 4 bpp part" % (folder, fi))
        px, py = (tp & 15) * 64, ((tp >> 4) & 1) * 256
        u, vv = p["uv"]
        if u + p["w"] > 256 or vv + p["h"] > 256:
            raise SystemExit("%s %d: part wraps the texture window" % (folder, fi))
        x0 = px + u // 4
        x1 = px + (u + p["w"] - 1) // 4
        r = rec_at(v, x0, py + vv, x1 - x0 + 1, p["h"], extra)
        cx, cy = (cl & 63) * 16, cl >> 6
        c = rec_at(v, cx, cy, 16, 1, extra)
        if not r or not c:
            raise SystemExit("%s %d: no single load record for a part" % (folder, fi))
        name, rx, ry, rw = r
        cname, crx, cry, crw = c
        parts.append(dict(res=name, stride=rw, off=(py + vv - ry) * rw + (x0 - rx), sh=u & 3, w=p["w"], h=p["h"],
                          x=ox + p["x"], y=oy + p["y"], cres=cname, coff=(cy - cry) * crw + (cx - crx)))
    return W, H, parts


def draw(W, H, parts):
    """The frame from the table alone (as runtime/ach_icons.c draws it): RGBA rows."""
    out = [[(0, 0, 0, 0)] * W for _ in range(H)]
    for p in parts:
        d = V.resource(p["res"])
        c = V.resource(p["cres"])
        pal = struct.unpack_from("<16H", c, p["coff"] * 2)
        for j in range(p["h"]):
            for i in range(p["w"]):
                n = p["sh"] + i
                wd = struct.unpack_from("<H", d, (p["off"] + j * p["stride"] + n // 4) * 2)[0]
                k = (wd >> (4 * (n & 3))) & 15
                X, Y = p["x"] + i, p["y"] + j
                if k and 0 <= X < W and 0 <= Y < H:
                    w = pal[k]
                    out[Y][X] = (V._c8(w & 31), V._c8(w >> 5 & 31), V._c8(w >> 10 & 31), 255)
    return out


def main():
    """Writes the C table with where each achievement icon is on the disc."""
    ext = sys.argv[1]
    check = "--check" in sys.argv
    names, rows, frames = [], [], []

    def nid(n):
        """Number of a file name in the table, added when new."""
        if n not in names:
            names.append(n)
        return names.index(n)
    for label, folder, fi, *tpd in SPR:
        W, H, parts = resolve(ext, folder, fi, *tpd)
        if check and len(tpd) > 1:
            print("%-11s %3dx%-3d %d parts: own records (not the extractor's VRAM: not compared)" % (label, W, H, len(parts)))
        elif check:
            from PIL import Image
            ref = Image.open(os.path.join(ext, "spr", folder, "frame_%04d.png" % fi)).convert("RGBA")
            mine = draw(W, H, parts)
            bad = sum(1 for y in range(H) for x in range(W)
                      if (ref.getpixel((x, y))[3] > 0) != (mine[y][x][3] > 0)
                      or (mine[y][x][3] and ref.getpixel((x, y))[:3] != mine[y][x][:3]))
            print("%-11s %3dx%-3d %d parts: %s" % (label, W, H, len(parts), "same" if not bad else "%d pixels differ" % bad))
        frames.append((label, W, H, len(rows), len(parts)))
        for p in parts:
            rows.append("    { %2d, %3d, %6d, %d, %3d, %3d, %4d, %4d, %2d, %5d },"
                        % (nid(p["res"]), p["stride"], p["off"], p["sh"], p["w"], p["h"], p["x"], p["y"], nid(p["cres"]),
                           p["coff"]))
    with open(OUT, "w") as f:
        f.write("/* Generated by tools/ach_icon_table.py: where on the disc the sprites of the achievement icons are\n"
                "   (coordinates only; the pixels are read from the player's disc at run time) */\n")
        f.write("static const char *const AIP_FILES[] = {\n%s\n};\n" % "\n".join('    "%s",' % n for n in names))
        f.write("/* file, stride (words), first word, first texel in it, w, h, x, y in the frame, palette file, its word */\n")
        f.write("static const AipPart AIP_PARTS[] = {\n%s\n};\n" % "\n".join(rows))
        f.write("/* w, h, first part, parts */\n")
        f.write("static const AipFrame AIP_FRAMES[] = {\n%s\n};\n"
                % "\n".join("    { %3d, %3d, %3d, %2d },   /* %s */" % (W, H, a, n, l) for l, W, H, a, n in frames))
    print("wrote", OUT, len(rows), "parts,", len(names), "files")


if __name__ == "__main__":
    main()
