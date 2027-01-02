#!/usr/bin/env python3
"""Photographs of the unused content index: still frames and MP4 files of the movies, early room models and full-screen drawings.
tools/unused_gfx.py runs it with the sprites; like them, the results go to docs/unused/img/ and are never committed to master."""
import io
import os
import struct
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
ROOT = os.path.dirname(HERE)
IMAGES = {"pal": "game/disc/Tombi.bin", "jp": "game_jp/disc/tomba_jp.bin", "jpdemo": "game_jp_demo/disc.bin", "beta": "game_beta980203/disc.bin", "pp8": "game_prepre8/disc.bin"}
# name: (disc, movie, frame shown before it plays)
VIDEOS = {"bunmei": ("pal", "MOVIE/BUNMEI.STR", 200), "trailer": ("jpdemo", "MOVIE/TOMBA.STR", 30), "oldman-us": ("beta", "MOVIE/100US.STR", 120),
          "opening-pp8": ("pp8", "TOMBA/MOVIE/OPING.STR", 60)}
# name: (disc, movie, [(frame, caption)])
STILLS = {
    "still-wood": ("pal", "MOVIE/BUNMEI.STR", [(26, "The wood town in BUNMEI.STR")]),
    "still-stone": ("pal", "MOVIE/BUNMEI.STR", [(51, "The stone town in BUNMEI.STR")]),
    "still-iron": ("pal", "MOVIE/BUNMEI.STR", [(76, "The iron town in BUNMEI.STR")]),
    "still-united": ("pal", "MOVIE/BUNMEI.STR", [(180, "The reunited town in BUNMEI.STR")]),
    "still-trailer": ("jpdemo", "MOVIE/TOMBA.STR", [(735, "Purple Kokka birds in the mansion"), (780, "They sit on the eggs; plain sky"), (1232, "The GET!! label with a name"),
                                                    (225, "The jellyfish of the Mushroom Forest"), (825, "A cave with flat shading"), (865, "Trick Village")]),
}


def have(disc):
    """True when the image of a disc is here."""
    return os.path.exists(os.path.join(ROOT, IMAGES[disc]))


def movie(disc, name):
    """(image path, first sector, size) of a movie."""
    from audio import iso_files
    img = os.path.join(ROOT, IMAGES[disc])
    return (img,) + tuple(iso_files(img)[name])


def frame(disc, name, want):
    """One frame of a movie as a picture."""
    import str as psx
    for num, w, h, bs in psx.frames(*movie(disc, name)):
        if num >= want:
            return Image.frombytes("RGB", (w, h), bytes(psx.decode_frame(bs, w, h)))
    raise ValueError((name, want))


def still(name):
    """The drawing function of an entry of STILLS."""
    disc, mov, want = STILLS[name]

    def draw(pic):
        """Adds the frames."""
        for n, label in want:
            pic.add(label, frame(disc, mov, n).convert("RGBA"))
        pic.files = [mov]
    draw.disc = disc
    return draw


def videos(out):
    """Writes the MP4 files and their cover pictures: {name: {"src", "poster"}}."""
    import str as psx
    done = {}
    for k, (disc, mov, cover) in VIDEOS.items():
        if not have(disc):
            continue
        if not psx.to_mp4(*movie(disc, mov), os.path.join(out, "mov_%s.mp4" % k)):
            sys.exit("ffmpeg is needed for the movies")
        frame(disc, mov, cover).save(os.path.join(out, "mov_%s.jpg" % k), quality=88)
        done[k] = dict(src="mov_%s.mp4" % k, poster="mov_%s.jpg" % k)
    return done


def flat_room(v, polys, width=900):
    """A room's 3D model drawn flat from the front, over a plain colour, at most `width` wide."""
    import room
    im = Image.open(io.BytesIO(room.render(v, polys, 2))).convert("RGBA")
    if im.width > width:
        im = im.resize((width, im.height * width // im.width), Image.LANCZOS)
    return im


def pp8_room(key, label):
    """An early room of PrePre 8 (tools/prepre8.py ROOMS)."""
    def draw(pic):
        """Draws the room."""
        import jpdemo_rooms
        import prepre8
        import unused_gfx as G
        import vram
        fs = G.disc("pp8")
        v = vram.Vram()
        pages, model, a, b = prepre8.ROOMS[key]
        v.load(384, 480, 640, 32, G.load(fs, "AREA00/CLUT00.GAM"), "CLUT00", "clut")
        for n, x, y, w in prepre8.COMMON + pages:
            v.load(x, y, w, 256, G.load(fs, "AREA00/%s.GAM" % n), n)
        pic.add(label, flat_room(v, jpdemo_rooms.parse_wmd_demo(G.load(fs, "AREA00/%s.GAM" % model)[a:b])))
        pic.files = ["AREA00/%s.GAM" % model]
    draw.disc = "pp8"
    return draw


def demo_village(pic):
    """The village of the Japanese demo, and the European one to compare."""
    import jpdemo_rooms
    import room
    import unused_gfx as G
    ad = os.path.join(G.disc("jpdemo"), "AREA00")
    v, _ = jpdemo_rooms.context(ad, 0)
    pic.add("Japanese demo", flat_room(v, jpdemo_rooms.parse_wmd_demo(jpdemo_rooms.rd(os.path.join(ad, "D003.GAM")))))
    im = Image.open(io.BytesIO(room.room_image("AR00", 1, 2)[1])).convert("RGBA")
    pic.add("European game, to compare", im.resize((900, im.height * 900 // im.width), Image.LANCZOS))
    pic.files = ["AREA00/D003.GAM"]


demo_village.disc = "jpdemo"


PHOTOS = {k: still(k) for k in STILLS}
PHOTOS.update({"room-pond": pp8_room("house", "AREA00/DATA004.GAM"), "room-street": pp8_room("street", "AREA00/DATA003.GAM"),
               "room-pp8-village": pp8_room("village", "AREA00/DATA001.GAM"), "room-demo-village": demo_village})

# samples of the demos that no sound bank of the European, Japanese or American game holds: (disc, file, numbers of the samples, from 1)
SAMPLES = [("pp8", "SYSTEM/JOCHU", [2, 6, 12, 13, 20, 21, 22, 24, 25, 26, 28, 31, 32, 33, 34, 35]), ("pp8", "AREA00/S_AREA01", [1, 26, 29, 30]), ("pp8", "AREA00/ME", [3, 4]),
           ("jpdemo", "AREA08/SND002_.WVD", [36])]


def demo_samples(out):
    """Writes those samples as WAV files: {"disc/file:number": file}."""
    import audio
    import unused_gfx as G
    done = {}
    for name, f, want in SAMPLES:
        if not G.disc(name):
            continue
        p = os.path.join(G.disc(name), f)
        if f.endswith(".WVD"):
            hdr, body = audio.split_wvd(open(p, "rb").read())[0]
        else:
            hdr, body = open(p + ".VH", "rb").read(), open(p + ".VB", "rb").read()
        at = 0
        for k, size in enumerate(audio.parse_vab(hdr)["sizes"]):
            if k in want:
                fn = "%s_%s_vag%02d.wav" % (name, os.path.basename(f).split(".")[0], k)
                audio.write_wav(os.path.join(out, fn), [audio.decode_vag(body[at:at + size])[0]], 22050)
                done["%s/%s:%d" % (name, f, k)] = fn
            at += size if k else 0
    return done


def hyper_kokka(pic):
    """The 16 drawings of the Kokka bird of Hyper Re-mix No. 12 that the finished game replaced."""
    import unused_gfx as G
    import vram
    import wpp
    fs = G.disc("hyper12")
    d = G.load(fs, "AREA00/COCKA.WPP")
    offs = struct.unpack_from("<83I", d, 4)
    ws = struct.unpack_from("<16H", G.load(fs, "AREA00/CLUT01.GAM"), 16 * 512 + 192)
    pal = [G.rgba(w) for w in ws]
    for f in list(range(22, 30)) + list(range(34, 42)):
        px, w, h = vram.wpp_plane(wpp.wpp_decode(d[offs[f]:offs[f + 1]]))
        im = Image.new("RGBA", (w, h))
        im.putdata([pal[px[y][x]] if px[y][x] else (0, 0, 0, 0) for y in range(h) for x in range(w)])
        pic.add(f, im)
        pic.meta.append(dict(frame="frame %d" % f, file="AREA00/COCKA.WPP, entry %d" % f, page=None, uv=[0, 0], size=[w, h], bpp=4, clut="0x7C0E", clut_xy=[224, 496],
                             clut_src="AREA00/CLUT01.GAM row 16 column 6"))
    pic.pal(0x7C0E, ws, "AREA00/CLUT01.GAM row 16 column 6", "match")


hyper_kokka.disc = "hyper12"
PHOTOS["hyper-kokka"] = hyper_kokka

# the February 1998 prototype next to the American game: name -> [(picture of tools/unused_shots.py, what it is)]
PAIRS = {"beta-shot-title": [("title", "title")], "beta-shot-options": [("options", "options")], "beta-shot-dialogue": [("dialogue", "first talk")],
         "beta-shot-status": [("status", "Status page")], "beta-shot-map": [("map", "map at the start of a game")],
         "beta-shot-rooms": [("room_09_1", "the beach of the cave"), ("room_04_0", "North side of the mansion"), ("room_01_4", "Charity Square"), ("room_14_0", "first Evil Pig room"),
                             ("room_17_1", "Iron Castle entrance")]}


def pair(name):
    """The drawing function of an entry of PAIRS."""
    def draw(pic):
        """Adds the prototype's picture and, where there is one, the American game's."""
        import unused_shots
        for shot, label in PAIRS[name]:
            for build, who in (("beta", "Prototype"), ("usa", "American game")):
                if not os.path.exists(unused_shots.path(build, shot)) and not (build == "usa" and shot == "options"):
                    sys.exit("run tools/unused_shots.py first")
                if os.path.exists(unused_shots.path(build, shot)):
                    im = Image.open(unused_shots.path(build, shot)).convert("RGBA")
                    pic.add("%s: %s" % (who, label), im.resize((im.width * 3 // 2, im.height * 3 // 2), Image.LANCZOS))
        pic.files = ["screenshots"]
    draw.disc = "beta"
    return draw


PHOTOS.update({k: pair(k) for k in PAIRS})


def demo_places(pic):
    """The 100 place names of the menu of Hyper Re-mix No. 12, drawn with the letters of its own font."""
    import unused_gfx as G
    from demo_places import PLACES, ROOMS
    fs = G.disc("hyper12")
    d, font = G.load(fs, "SYSTEM/DSPSUB.BIN"), G.load(fs, "SYSTEM/SYS012.000")
    page = Image.new("1", (len(font) // 256 * 2, 256))
    page.putdata([x for b in font[:len(font) // 256 * 256] for x in (b & 15 == 1, b >> 4 == 1)])
    for label, a, b in (("Places 1 to 38", 0, 38), ("Places 39 to 75", 38, ROOMS), ("Regions 76 to 100", ROOMS, 100)):
        im = Image.new("RGBA", (148, (b - a) * 17 + 4), (24, 26, 34, 255))
        num = ImageDraw.Draw(im)
        for i in range(a, b):
            y, x, o = (i - a) * 17 + 5, 22, PLACES[i][4]
            num.text((2, y), "%d" % (i + 1), fill=(150, 156, 170, 255))
            while (c := struct.unpack_from("<H", d, o)[0]) < 0xFFF0:
                u, v, w, h, up = struct.unpack_from("<4Bb", d, 0x4444 + 5 * c)       # the two voicing marks go above the letter
                x -= w if up else 0
                im.paste((255, 255, 255, 255), (x, y + up), page.crop((u + 768, v, u + 768 + w, v + h)).convert("L"))
                x, o = x + w, o + 2
        pic.add(label, im.resize((im.width * 2, im.height * 2), Image.NEAREST))
    pic.files = ["SYSTEM/DSPSUB.BIN", "SYSTEM/SYS012.000"]


demo_places.disc = "hyper12"
PHOTOS["demo-places"] = demo_places


def remote_island(pic):
    """The island of the Japanese world map: in the movies of Look and See?!, close up, in the Map page, and both maps from above with their points."""
    import unused_map
    import unused_shots
    plain, turned = unused_map.island()
    for mov, n, label in (("NOZOITE1", 139, "Look and See?!, the island from the Watch Tower"), ("NOZOITE2", 64, "Later: pigs with a boat full of gold")):
        pic.add(label, frame("jp", "MOVIE/%s.STR" % mov, n).convert("RGBA").resize((480, 336), Image.LANCZOS))
    pic.add("The island, as drawn on the Japanese map", plain.convert("RGBA"))
    pic.add("Turned 45 degrees and smoothed", turned.convert("RGBA"))
    if not os.path.exists(unused_shots.path("jp", "island")):
        sys.exit("run tools/unused_shots.py jp first")
    im = Image.open(unused_shots.path("jp", "island")).convert("RGBA")
    pic.add("The Map page of the Japanese game, every area open", im.resize((640, 448), Image.NEAREST))
    for build, label in (("jp", "Japanese map from above, with its points and roads"), ("usa", "American map, the same points")):
        pic.add(label, unused_map.with_points(build).convert("RGBA"))
    pic.files = ["MOVIE/NOZOITE1.STR", "MOVIE/NOZOITE2.STR", "SYSTEM/A00024.000", "SYSTEM/SUBMAP.WMD", "SYSTEM/DSPSUB.BIN"]


def civ_map(pic):
    """The three towns of Civilization on both world maps, plain and with their outlines and names."""
    import unused_map
    for outlines in (False, True):
        for build, who in (("jp", "Japanese map"), ("usa", "American and European map")):
            pic.add(who + (", outlines drawn by us" if outlines else ""), unused_map.civilization(build, outlines).convert("RGBA").resize((582, 462), Image.LANCZOS))
    pic.files = ["SYSTEM/A00024.000", "SYSTEM/SUBMAP.WMD", "SYSTEM/DSPSUB.BIN"]


civ_map.disc = "jp"
PHOTOS["civ-map"] = civ_map
remote_island.disc = "jp"
PHOTOS["remote-island"] = remote_island
