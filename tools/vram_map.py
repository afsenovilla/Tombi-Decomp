#!/usr/bin/env python3
"""Writes docs/VRAM.md: the whole video memory of the game, file by file and room by room, from the load lists of the European disc.
Usage: python3 tools/vram_map.py [-o docs/VRAM.md]
Needs game/disc/fs (PAL).  The other discs are compared when they are extracted (game_usa/fs, game_beta980203/fs, game_jp/fs); without one of
them its column would be wrong, so the script stops and names it.  No picture is written."""
import glob
import hashlib
import os
import re
import sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import area000 as A  # noqa: E402
import vram  # noqa: E402

OTHERS = [("USA", "game_usa/fs"), ("Beta", "game_beta980203/fs"), ("Japan", "game_jp/fs")]
AREAS = ["Village of All Beginnings", "Dwarf Forest", "Dwarf Village", "Phoenix Mountain", "Haunted Mansion", "Baccus Village", "Beach", "Dwarf Forest (purified)",
         "Baccus Lake", "Mushroom Forest and Hidden Mansion", "Masakari Jungle", "Lumberjack Town", "Haunted Mansion (purified)", "Pig Island", "Evil Pig rooms", "",
         "Stonetown and Clock Tower", "Iron Town and Iron Castle", "Village of Civilization", "Hidden Village"]
SYS = {0: "Start-up, and always in memory", 1: "Start-up logo again", 2: "Title screen", 3: "Pause menu: items and events", 4: "Save and load screen, green", 5: "Save and load screen, pink",
       6: "Pause menu: status", 7: "Pause menu: map", 8: "Options screen", 9: "\"Now Loading\" picture", 94: "Publisher's card before the game"}
CUT = {61: "cut Lumberjack Town", 76: "cut Stonetown", 80: "cut Iron Town", 86: "interiors of the three cut towns"}      # docs/CIVILIZATION.md
FILES = {
    "A00000": "Small font, Tomba's vitality and score numbers, AP digits, puffs, sparks, signs, axe and boomerang", "A00001": "Palettes of A00000", "A00002": "Palettes of A00000 (small font)",
    "A10003": "Flashes, gems, bubbles, fruit, feather, umbrella, \"GET!!\", \"TRY AGAIN\", pig and water effects", "A10004": "Palettes of A10003", "A00005": "Palettes of the effects",
    "A00006": "Whoopee Camp logo", "A00007": "Palette of A00006", "A00100": "Whoopee Camp logo", "A00900": "The words \"Now Loading\" and a pig in two poses, with their palettes in the last row", "A00101": "Palette of A00100", "A00200": "Title landscape, left part",
    "A00201": "Palette of A00200", "A00202": "TOMBI! logo", "A00203": "Palette of the logo", "A00204": "Title font and buttons", "A00205": "Palettes of A00204", "A00206": "Palettes of A00204",
    "A00300": "Font, item icons and event icons", "A10301": "Menu boards: words, mood and body icons, hand, frames", "A00400": "Small font, frames, GAME and LOAD icons; TOMBI! wallpaper", "A00401": "Font",
    "DSPCLUT": "Palettes of the menus", "A00402": "Palette of the wallpaper", "A00500": "Small font, frames, GAME and LOAD icons; TOMBI! wallpaper", "A00501": "Font", "A00502": "Palette of the wallpaper",
    "A00600": "Font and item icons", "A10601": "Menu boards (as A10301)", "A00700": "Font", "A00701": "World map, with the cloud that hides its parts", "A00702": "Palette of the map",
    "A10703": "Menu boards (as A10301)", "A00800": "Font", "A00801": "Wallpaper of Tomba and pigs, small font, buttons", "A00802": "Palette of the wallpaper", "A00803": "Palettes of the options",
    "A00804": "Fonts and button pictures", "A00805": "Palettes of the options", "A09400": "\"Sony Computer Entertainment Europe Presents\"", "A09401": "Palette of A09400"}
FINDS = [("SYSTEM/A10003.GAM", "umbrella; GET!! label; frames 160-168 of the feather"), ("SYSTEM/A00000.GAM", "signboard with writing; letters of the debug font"),
         ("SYSTEM/A10301.000", "seven status words; body icon"), ("SYSTEM/A01800.000", "older dwarf sheet"), ("SYSTEM/A01900.000", "older dwarf sheet (first 256 columns)"),
         ("SYSTEM/A00014.000 (Japan)", "fat and thin body icons, tornado")]


def rooms():
    """Room names of the debug selection, [area][section], read from the port's list."""
    t = open(os.path.join(ROOT, "port2/runtime/main.c"), encoding="utf-8").read()
    t = t[t.index("port_dbg_sec[2][20][20] = {"):]
    t = t[t.index("{ {") + 2:t.index("}, {\n { \"Aldea\"")]
    return [re.findall(r'"([^"]*)"', g) for g in re.findall(r"\{([^{}]*)\}", t)]


def md5s(folder):
    """{md5 of a file: its name on that disc}"""
    out = {}
    for f in sorted(glob.glob(os.path.join(folder, "**", "*"), recursive=True)):
        if os.path.isfile(f) and os.path.getsize(f) < 1 << 20:
            out.setdefault(hashlib.md5(open(f, "rb").read()).hexdigest(), os.path.relpath(f, folder).split(";")[0])
    return out


def rect(r):
    """(x, y, w, h) of a load record, in VRAM words."""
    return r["arg"] & 0xFFFF, r["arg"] >> 16, r["w"], r["h"]


def stem(name):
    """A10301 for SYSTEM/A10301.000"""
    return name.split("/")[-1].split(".")[0]


def drawn(lst):
    """VRAM (512 x 1024 words) with only the records of one list, and the mask of what it covers."""
    v = np.zeros((512, 1024), "<u2")
    m = np.zeros((512, 1024), bool)
    for r in lst:
        if vram.is_grpx(r):
            x, y, w, h = rect(r)
            d = vram.resource(r["name"])
            if d is None or len(d) < w * h * 2:
                continue
            v[y:y + h, x:x + w] = np.frombuffer(d[:w * h * 2], "<u2").reshape(h, w)
            m[y:y + h, x:x + w] = True
    return v, m


def reloads(lists, names):
    """Which room's pages each character list (SYS 10 and up) brings back: {list: (share of equal words, area, section)}, comparing words at the same place."""
    room = []
    for ld, ls in lists.items():
        if ld != "SYS":
            for i, l in enumerate(ls):
                if i:
                    v, m = drawn(ls[0] + l)
                    room.append((int(ld[2:]), i - 1, v, m))
    out = {}
    for k, l in enumerate(lists["SYS"]):
        if k < 10 or k == 94 or not any(vram.is_grpx(r) for r in l):
            continue
        v, m = drawn(l)
        m &= v != 0
        n = max(1, int(m.sum()))
        out[k] = sorted(((round(float((rv[m] == v[m]).sum()) / n, 3), a, s) for a, s, rv, _ in room), key=lambda t: (-t[0], t[1], t[2]))[:4]
    return out


def main():
    """Writes the document."""
    out = sys.argv[sys.argv.index("-o") + 1] if "-o" in sys.argv else os.path.join(ROOT, "docs/VRAM.md")
    gone = [f for _, f in OTHERS if not os.path.isdir(os.path.join(ROOT, f))]
    if gone:
        sys.exit("not extracted: " + ", ".join(gone))
    lists, names = A.load_lists(), rooms()
    other = [(n, md5s(os.path.join(ROOT, f))) for n, f in OTHERS]
    pal = {f: h for h, f in md5s(os.path.join(ROOT, "game/disc/fs")).items()}
    every = {}
    for f in glob.glob(os.path.join(ROOT, "game/disc/fs/**/*"), recursive=True):
        if os.path.isfile(f) and os.path.getsize(f) < 1 << 20:
            every[os.path.relpath(f, os.path.join(ROOT, "game/disc/fs"))] = hashlib.md5(open(f, "rb").read()).hexdigest()
    del pal

    def same(name):
        """Cells of the three other discs: the name of the same file there, or 'differs'."""
        h = every.get(name)
        c = []
        for _, t in other:
            n = t.get(h)
            c.append("**differs**" if n is None else "same" if n == name else "`%s`" % n)
        return c

    def kind(r, l):
        """What a file is: palettes, 256 colour picture or 16 colour page."""
        if r["h"] <= 32:
            return "palettes"
        return "page"

    def room(a, s):
        """Name of a room."""
        t = names[a] if a < len(names) else []
        return t[s] if s < len(t) else "section %d" % s
    w = []
    w.append("# The video memory, file by file\n")
    w.append("Every file that the European game (SCES-01331) puts in video memory, where it goes, which room or screen needs it, and whether the American game (SCUS-94236), the beta of 1998-02-03 and the Japanese "
             "game (SLPS-01144) have the same file. Written by `tools/vram_map.py` from the load lists `SYS/LD0*.BIN`; do not edit by hand. The unused drawings found in these files are in "
             "[CUT_CONTENT.md](CUT_CONTENT.md), \"Finds in the video memory\", and, with pictures, in the [index of unused content](unused/index.html).\n")
    w.append("""## How it is laid out

The video memory is 1024 x 512 words of 16 bits. Places below are (x, y) and sizes are width x height **in words**. A 16 colour page holds 4 pixels per word (64 x 256 words = 256 x 256 pixels), a 256 colour
picture 2 pixels per word, and a palette colour takes one word.

| Place (words) | What is there |
|---|---|
| (0, 0) 64 x 128 | no room loads anything here; the logo, the title and "Now Loading" use it |
| (0, 128) 64 x 128 | the area's page `A000` |
| (64, 0) to (1023, 255) | the pages of the room: characters first (the character lists below bring them back after the menu), then scenery and backdrop |
| (0, 256) to (255, 511) | more pages of the room, the area's own pages (`A00x`), Tomba's current drawing |
| (128, 480) 256 x 32 | the room's palettes (`CLUTnn`): 16 blocks of 16 colours per row |
| (256, 256) 64 x 256 | `SYSTEM/A10003`, always loaded; its last 32 rows are covered by palettes |
| (320, 256) 64 x 256 | `SYSTEM/A00000`, always loaded; its last 32 rows are covered by palettes |
| (384, 256) to (1023, 511) | the two pictures sent to the screen, 320 x 256 each: (384, 256) and (704, 256) |

A palette number (CLUT) such as 0x7892 means x = (0x7892 & 0x3F) * 16, y = 0x7892 >> 6. A page number p means x = (p & 15) * 64, y = (p >> 4) * 256.
Files ending in `.GAM` are packed on the disc (`tools/gam_unpack.py`), the `.000` ones are not.
""")
    w.append("## Screens and menus\n")
    hdr = "| File | Place | Size | What | USA | Beta | Japan |\n|---|---|---|---|---|---|---|"
    dif = {}

    def row(r, what):
        """One table row; counts the files that differ."""
        x, y, ww, h = rect(r)
        c = same(r["name"])
        dif[r["name"]] = [k.startswith("**") for k in c]
        return "| `%s` | (%d, %d) | %d x %d | %s | %s |" % (r["name"], x, y, ww, h, what, " | ".join(c))
    for k in sorted(SYS):
        w.append("### List %d: %s\n\n%s" % (k, SYS[k], hdr))
        for r in lists["SYS"][k]:
            if vram.is_grpx(r):
                w.append(row(r, FILES.get(stem(r["name"]), "")))
        w.append("")
    w.append("## Character pages that come back after the menu\n")
    w.append("The pause menu overwrites the first pages of the room, so each room has a list in `SYSTEM/` that puts them back. \"Same as\" is the room whose pages have the same words at the same place, and how many of them.\n")
    w.append("| List | File | Place | Size | Same as | USA | Beta | Japan |\n|---|---|---|---|---|---|---|---|")
    rel = reloads(lists, names)
    for k, best in sorted(rel.items()):
        if best[0][0] >= 0.5:
            top = [b for b in best if b[0] >= best[0][0] - 0.0005]
            to = "; ".join("AREA%02d s%d %s" % (a, s, room(a, s)) for _, a, s in top[:2]) + (" (%.0f %%)" % (100 * best[0][0]) if best[0][0] < 0.999 else "")
        else:
            to = "**no room**: " + CUT.get(k, "not identified")
        for r in lists["SYS"][k]:
            if vram.is_grpx(r):
                x, y, ww, h = rect(r)
                c = same(r["name"])
                dif[r["name"]] = [q.startswith("**") for q in c]
                w.append("| %d | `%s` | (%d, %d) | %d x %d | %s | %s |" % (k, r["name"], x, y, ww, h, to, " | ".join(c)))
    w.append("\n## Rooms\n")
    for ld, ls in lists.items():
        if ld == "SYS":
            continue
        a = int(ld[2:])
        w.append("### AREA%02d: %s\n\n| Loaded for | File | Place | Size | What | USA | Beta | Japan |\n|---|---|---|---|---|---|---|---|" % (a, AREAS[a]))
        seen = {}
        for i, l in enumerate(ls):
            for r in l:
                if vram.is_grpx(r):
                    seen.setdefault((r["name"],) + rect(r), (r, []))[1].append("whole area" if i == 0 else "s%d %s" % (i - 1, room(a, i - 1)))
        for r, who in seen.values():
            w.append("| %s %s" % ("; ".join(who), row(r, kind(r, ls))))
        w.append("")
    names_all = sorted(dif)
    w.append("## Differences between the discs\n")
    w.append("| Disc | Files of the European game with the same contents | Files that differ |\n|---|---|---|")
    for j, (n, _) in enumerate(other):
        d = sum(dif[x][j] for x in names_all)
        w.append("| %s | %d | %d |" % (n, len(names_all) - d, d))
    w.append("""
What those differences are, from comparing the drawings with `tools/vram_diff.py` (it lists what a disc's pages have and the reference discs have nowhere):

- **USA**: the Tomba! title logo, the "TM" and some letters of the options page. No other drawing changes.
- **French, German, Italian and Dutch disc (SCES-01330)**: all 660 files are the same as on the European English and Spanish disc.
- **First European revision, as sold on Steam**: the button letters of five font pages, and one colour in the palettes that draw buttons. Those are changes of the Steam edition.
- **Beta of 1998-02-03**: older sparks and puffs, grass bushes of the jungle and of Phoenix Mountain, the skirt of a statue (AREA02/B501), a rock (AREA19/B002) and the title. All of them are earlier versions of drawings in use.
- **Japan**: the West redrew or retouched many drawings: darker outlines on characters (Evil Pigs, villagers, cherubs), palms, trees, grass, caterpillars, fires, the fish page. The poses are the same. The menu pages have Japanese
  words, and the fat and thin body icons that the Western page lost.

The demo discs have fewer files and other names, so they were compared drawing by drawing:

| Disc | What its pages have that no finished game has |
|---|---|
| PrePre Vol. 8 (PCPX-96084) | monkey with an umbrella, Yan, big man with a bundle, early old man, the first Kokka bird (purple), first vitality meter (dial from 8 to 1), first title landscape, earliest event icons |
| PrePre Vol. 9 (PCPX-96093) | dwarf sheet, axes, "AP" door, carved symbols, 84 drawings of Tomba |
| Japanese demo (SLPM-80165) and Dengeki PlayStation D5 (SLPM-80186) | start-up notice, earlier "you are here" marker of the map, older item and event icons. Both discs have the same drawings |
| Yoi Ko to Yoi Otona no PlayStation Taikenban Vol. 2 (PAPX-90023) | nearly the same as the Japanese demo |
| Hyper PlayStation Re-mix No. 12 (SLPM-80167) | first vitality meter and early icons, 96 % the same page as PrePre 8; older pieces of scenery |

## Unused drawings in the files above
""")
    w.append("| File | What |\n|---|---|")
    for f, t in FINDS:
        w.append("| `%s` | %s |" % (f, t) if "(" not in f else "| %s | %s |" % (f, t))
    w.append("\nThose in the room pages (bulbs, staffs, mask, pitchfork, gloves and others) are in the table of [CUT_CONTENT.md](CUT_CONTENT.md).")
    open(out, "w", encoding="utf-8").write("\n".join(w) + "\n")
    print(out, len(names_all), "files")
    for k, b in sorted(rel.items()):
        if b[0][0] < 0.98:
            print("list", k, [r["name"] for r in lists["SYS"][k] if vram.is_grpx(r)], b[:3])


if __name__ == "__main__":
    main()
