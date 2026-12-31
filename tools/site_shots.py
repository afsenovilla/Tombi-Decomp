#!/usr/bin/env python3
"""Screenshots of the website (site/), made from your own disc: nothing here is stored in master.

  python3 tools/site_shots.py [--out build/site/media] [--only NAME,...] [--no-launcher]

Runs the port headless (build/port2/tombi2 --data data) through the debug area select, picks one frame per shot,
scales it to the display shape (the PAL frame's pixels are not square) and writes WebP files; then grabs the PC
launcher's pages offscreen (Qt). The files go to build/site/media/ (git-ignored); tools/site_build.py writes the pages
around them and the result is published on the gh-pages branch, the only place the pictures live.

Shots with text in them are made twice: English, and Spanish with the improved translation (NAME-es.webp).
"""
import argparse, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = os.path.join(ROOT, "build", "port2", "tombi2")
ES = ["--lang", "5", "--text-patch", os.path.join(ROOT, "patches", "es_mejorada.tombipatch.json")]
WALK = "1000:start,1300:circle:3,1600:right:200"
STAND = "1000:start,1300:circle:3"

# The translation page and the Spanish graphics page: the game itself in Spanish, as the disc has it (its text, its
# graphics) and as the port shows it (improved translation, graphics redrawn by code); GFX_OFF changes the graphics alone
DISC_ES = ["--lang", "5", "--no-translation-file", "--no-gfx-es"]
GFX_OFF = ES + ["--no-gfx-es"]
UNLOCK = ["--poke", "g1:SCRIPT_FLAGS:FF:1x130"]                     # every event unlocked: the event list is full
NEW_GAME = "1000:start:3"                                           # title -> new game: loading sign, first dialogue
LOAD = "1000:right:3,1050:cross:3"                                  # title -> load game: the memory card screen
MENU = STAND + ",1700:select:3"                                     # the Select menu
ITEMS = MENU + ",1850:cross:3"                                      # ... its first entry: the item screen
EVENTS = MENU + ",1800:down:3,1850:cross:3," + ",".join("%d:r1:3" % (2000 + 40 * k) for k in range(9))   # page 10 / 14
# an item given through the debug menu (Select+L1+R1, 6 x down to "Give item", 4 x right = item 5, Cross, Triangle):
# the "obtained" message (PORT_DEBUG_QUIET keeps the menu's own status line out of the picture)
GIVE = (STAND + ",1700:select+l1+r1:3," + ",".join("%d:down:3" % (1735 + 15 * k) for k in range(6))
        + ",1830:right:3,1845:right:3,1860:right:3,1875:right:3,1900:cross:3,1950:triangle:3")
POPUP = (53, 96, 373, 256)                                          # the 16:9 frame's 4:3 middle, lower part
WIDE = ["--widescreen", "16:9"]
ZOOM = WIDE + ["--zoom-out", "64", "--second-screen", "--hud-bottom", "--panel-size", "1240x1080"]      # (no HUD over the picture)
F43 = (960, 720)
PROMPTS = (40, 190, 280, 250)                                       # the two "Button X: ..." lines of the load screen

# One run of the game: (key, area (hex), section, extra arguments, pad script, both languages?,
#                       {frame: (file name, "frame" | "sharp" | "panel" | "pixel", output size[, crop box in frame pixels])})
# area None: no debug select, the pad script drives the title screen
RUNS = [
    ("first43", "0", "1", [], WALK, False, {1600: ("wide-43", "frame", (960, 720))}),
    ("first169", "0", "1", ["--widescreen", "16:9"], WALK, False,
     {1600: ("wide-169", "frame", (1280, 720)), 1800: ("hero", "frame", (1280, 720))}),
    # the panel: the Events tab, Completed list, with every event unlocked (the launcher's mod) so the list is full
    ("panel", "0", "1", WIDE + ["--second-screen", "--panel-size", "1240x1080"] + UNLOCK + ["--panel-input", "1700:tabr,1720:right"], WALK, True,
     {1800: ("panel", "panel", (1240, 1080))}),
    ("panel-detail", "0", "1", WIDE + ["--second-screen", "--panel-size", "1240x1080"] + UNLOCK + ["--panel-input", "1700:tabr,1720:right,1740:down,1750:down,1760:ok"], WALK, True,
     {1800: ("panel-detail", "panel", (1240, 1080))}),
    ("panel-items", "0", "1", WIDE + ["--second-screen", "--panel-size", "1240x1080"] + UNLOCK + ["--panel-input", "1700:tabr,1720:tabr,1740:tabr"], WALK, True,
     {1800: ("panel-items", "panel", (1240, 1080))}),
    ("panel-status", "0", "1", WIDE + ["--second-screen", "--panel-size", "1240x1080"] + UNLOCK, WALK, True,
     {1800: ("panel-status", "panel", (1240, 1080))}),
    # the two screens together with "HUD on the bottom screen" on: the game picture with nothing over it
    ("screens", "0", "1", WIDE + ["--second-screen", "--hud-bottom", "--panel-size", "1240x1080"] + UNLOCK, WALK, True,
     {1800: ("screens-top", "frame", (1280, 720)), 1801: ("screens-bottom", "panel", (1240, 1080))}),
    ("tr-talk-disc", None, None, DISC_ES, NEW_GAME, False, {1300: ("tr-talk-disc", "frame", F43)}),
    ("tr-talk-new", None, None, ES, NEW_GAME, False, {1300: ("tr-talk-new", "frame", F43)}),
    ("tr-load-disc", None, None, DISC_ES, LOAD, False, {1200: ("tr-load-disc", "frame", F43)}),
    ("tr-load-new", None, None, ES, LOAD, False, {1200: ("tr-load-new", "frame", F43)}),
    ("tr-menu-disc", "0", "1", DISC_ES, MENU, False, {1800: ("tr-menu-disc", "frame", F43)}),
    ("tr-menu-new", "0", "1", ES, ITEMS, False,
     {1800: ("tr-menu-new", "frame", F43), 1950: ("gfx-sub-new", "frame", F43)}),
    ("gfx-sub-off", "0", "1", GFX_OFF, ITEMS, False, {1950: ("gfx-sub-disc", "frame", F43)}),
    ("tr-events-disc", "0", "1", DISC_ES + UNLOCK, EVENTS, False, {2400: ("tr-events-disc", "frame", F43)}),
    ("tr-events-new", "0", "1", ES + UNLOCK, EVENTS, False, {2400: ("tr-events-new", "frame", F43)}),
    ("order-disc", "0", "1", DISC_ES + WIDE + ["--debug-menu"], GIVE, False, {2000: ("order-disc", "frame", (960, 480), POPUP)}),
    ("order-new", "0", "1", ES + WIDE + ["--debug-menu"], GIVE, False, {2000: ("order-new", "frame", (960, 480), POPUP)}),
    # pre-rendered rooms at 16:9 without and with the generated side strips
    ("ws-blossom-off", "13", "1", WIDE + ["--ws-backdrop", "off"], STAND, False, {1700: ("ws-blossom-off", "frame", (1280, 720))}),
    ("ws-blossom-on", "13", "1", WIDE, STAND, False, {1700: ("ws-blossom-on", "frame", (1280, 720))}),
    ("ws-pier-off", "8", "1", WIDE + ["--ws-backdrop", "off"], STAND, False, {1700: ("ws-pier-off", "frame", (1280, 720))}),
    ("ws-pier-on", "8", "1", WIDE, STAND, False, {1700: ("ws-pier-on", "frame", (1280, 720))}),
    ("ws-hall-off", "9", "3", WIDE + ["--ws-backdrop", "off"], STAND, False, {1700: ("ws-hall-off", "frame", (1280, 720))}),
    ("ws-hall-on", "9", "3", WIDE, STAND, False, {1700: ("ws-hall-on", "frame", (1280, 720))}),
    ("ws-strange-off", "2", "5", WIDE + ["--ws-backdrop", "off"], STAND, False, {1700: ("ws-strange-off", "frame", (1280, 720))}),
    ("ws-strange-on", "2", "5", WIDE, STAND, False, {1700: ("ws-strange-on", "frame", (1280, 720))}),
    # the ultrawide slider of the Before & after page: one 32:9 frame each, hard pixels (the pier's 224 picture rows
    # only); the Village's left camera limit at 32:9 comes from the widescreen view limits (port2/runtime/ws_exits.c)
    ("uw-pier", "8", "1", ["--widescreen", "32:9"], STAND, False, {2000: ("uw-pier", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-village", "0", "0", ["--widescreen", "32:9"], STAND, False, {2000: ("uw-village", "pixel", (1708, 512), (0, 0, 854, 256))}),
    # the two top-down maps whose 32:9 margins are drawn tables (ws_topdown_lake.inc / ws_topdown_village.inc)
    ("uw-lake", "8", "0", ["--widescreen", "32:9"], STAND + ",1600:cross:4,1700:cross:4,1800:cross:4,1900:cross:4", False,
     {2000: ("uw-lake", "pixel", (1708, 512), (0, 0, 854, 256))}),
    ("uw-hidden", "13", "2", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-hidden", "pixel", (1708, 512), (0, 0, 854, 256))}),
    # the purified Dwarf Village's drawn margins (ws_topdown_dwarf_purified.inc) and the rooms of Stonetown, Iron
    # Town and the Civilization Village reviewed with the user at 32:9 on 2026-12-15 (224 picture rows where the
    # frame shows no more).  Not here, the user's call: the Clock Tower engines (16:3: the same picture as 16:6).
    # The Iron Castle engine room (17:5) is back since its walls are drawn at the strip's resolution
    ("uw-dwarf-pure", "13", "0", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-dwarf-pure", "pixel", (1708, 512), (0, 0, 854, 256))}),
    ("uw-clock-entrance", "10", "4", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-clock-entrance", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-clock-bell", "10", "5", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-clock-bell", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-clock-gears", "10", "6", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-clock-gears", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-castle-entrance", "11", "1", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-castle-entrance", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-castle-main", "11", "2", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-castle-main", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-castle-right", "11", "4", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-castle-right", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-castle-engine", "11", "5", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-castle-engine", "pixel", (1708, 448), (0, 16, 854, 240))}),
    ("uw-crossing", "12", "1", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-crossing", "pixel", (1708, 512), (0, 0, 854, 256))}),
    ("uw-hut", "12", "2", ["--widescreen", "32:9"], STAND, False, {1700: ("uw-hut", "pixel", (1708, 448), (0, 16, 854, 240))}),
    # the button prompts of the load screen in six icon styles (--prompts), cut out and enlarged
    ("prompt-playstation", None, None, ["--prompts", "playstation"], LOAD, True, {1200: ("prompt-playstation", "pixel", (960, 240), PROMPTS)}),
    ("prompt-xbox", None, None, ["--prompts", "xbox"], LOAD, True, {1200: ("prompt-xbox", "pixel", (960, 240), PROMPTS)}),
    ("prompt-nintendo", None, None, ["--prompts", "nintendo"], LOAD, True, {1200: ("prompt-nintendo", "pixel", (960, 240), PROMPTS)}),
    ("prompt-thor", None, None, ["--prompts", "thor"], LOAD, True, {1200: ("prompt-thor", "pixel", (960, 240), PROMPTS)}),
    ("prompt-thor-black", None, None, ["--prompts", "thor-black"], LOAD, True, {1200: ("prompt-thor-black", "pixel", (960, 240), PROMPTS)}),
    ("prompt-generic", None, None, ["--prompts", "generic"], LOAD, True, {1200: ("prompt-generic", "pixel", (960, 240), PROMPTS)}),
    # zoom out (--zoom-out 64, level 4) at the Iron Castle entrance, against the plain frame
    ("zoom-off", "11", "1", WIDE, STAND, False, {1700: ("zoom-off", "frame", (1280, 720))}),
    ("zoom-on", "11", "1", WIDE + ["--zoom-out", "64"], STAND, False, {1700: ("zoom-on", "frame", (1280, 720))}),
    # the zoom out slider of the Before & after page: level 4 only (tools/site_build.py ZOOM)
    ("zo-castle", "11", "1", ZOOM, STAND, False, {1700: ("zo-castle", "sharp", (1600, 900))}),
    ("zo-tower", "10", "4", ZOOM, STAND, False, {1700: ("zo-tower", "sharp", (1600, 900))}),
    ("zo-village", "0", "1", ZOOM, WALK, False, {1800: ("zo-village", "sharp", (1600, 900))}),
    ("zo-phoenix", "3", "4", ZOOM + ["--sweep-x", "1500:5:2350", "--sweep-fly", "-600"], STAND, False,      # (half way up)
     {2300: ("zo-phoenix", "sharp", (1600, 900))}),
    ("zo-flowers", "1", "0", ZOOM, STAND + ",1600:right:12", False, {1700: ("zo-flowers", "sharp", (1600, 900))}),
    ("zo-charity", "1", "4", ZOOM, STAND + ",1600:left:25", False, {1700: ("zo-charity", "sharp", (1600, 900))}),
    ("zo-jungle", "A", "0", ZOOM, STAND + ",1790:right:35", False, {1900: ("zo-jungle", "sharp", (1600, 900))}),
    ("zo-mansion", "4", "1", ZOOM, STAND + ",1600:right:40", False, {1700: ("zo-mansion", "sharp", (1600, 900))}),
    ("zo-mushroom", "9", "0", ZOOM, STAND, False, {1700: ("zo-mushroom", "sharp", (1600, 900))}),
    ("zo-crossing", "12", "1", ZOOM, STAND, False, {1700: ("zo-crossing", "sharp", (1600, 900))}),
    ("blossom", "13", "1", ["--widescreen", "16:9"], STAND, False, {1800: ("room-blossom", "frame", (1280, 720))}),
    ("baccus", "5", "0", ["--widescreen", "16:9"], STAND, False, {1800: ("room-baccus", "frame", (1280, 720))}),
    ("pier", "8", "1", ["--widescreen", "16:9"], STAND, False, {1650: ("room-pier", "frame", (1280, 720))}),
    ("mansion", "4", "2", ["--widescreen", "16:9"], STAND, True, {1650: ("room-mansion", "frame", (1280, 720))}),
    ("mushroom", "9", "0", ["--widescreen", "16:9"], STAND, False, {1650: ("room-mushroom", "frame", (1280, 720))}),
    ("castle", "11", "2", ["--widescreen", "16:9"], STAND, False, {1650: ("room-castle", "frame", (1280, 720))}),
]
LAUNCHER_PAGES = ["play", "gfx", "fx", "controls"]


def run_game(run, es, out, tmp):
    """Takes the pictures of the game."""
    from PIL import Image
    key, area, sec, extra, pad, _, shots = run
    d = os.path.join(tmp, key + ("-es" if es else ""))
    frames, panel, saves = (os.path.join(d, n) for n in ("f", "p", "s"))
    for p in (frames, panel, saves):
        os.makedirs(p)
    last = max(shots)
    cmd = [PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--skip-movies", "--save-dir", saves,
           "--pad-script", pad, "--dump-frames", frames, "--dump-every", "50", "--frames", str(last + 50)]
    if area is not None:                       # through the debug area select (None: the title screen's own flow)
        cmd += ["--poke", "900:1F8001B4:1", "--poke", f"1250:8009C960:{area}:2", "--poke", f"1250:8009C962:{sec}:2"]
    cmd += extra + (ES if es else [])
    if "--second-screen" in extra:
        cmd += ["--dump-panel", panel]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_DEBUG_QUIET="1")
    subprocess.run(cmd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
    done = []
    for frame, (name, kind, size, *crop) in shots.items():
        frame -= frame % 50
        src = os.path.join(panel if kind == "panel" else frames, f"{'panel' if kind == 'panel' else 'frame'}_{frame:06d}.png")
        if not os.path.exists(src):
            print(f"MISSING {name}: {src}", file=sys.stderr)
            continue
        im = Image.open(src).convert("RGB")
        if kind == "frame":
            if crop:
                im = im.crop(crop[0])
            im = im.resize(size, Image.LANCZOS)
        elif kind == "sharp":                  # the frame's pixels kept crisp, in the display shape
            im = im.resize((im.width * 6, im.height * 6), Image.NEAREST).resize(size, Image.LANCZOS)
        elif kind == "pixel":                  # a detail, enlarged with hard pixels
            im = im.crop(crop[0]).resize(size, Image.NEAREST)
        dst = os.path.join(out, name + ("-es" if es else "") + ".webp")
        im.save(dst, "WEBP", quality=90, method=6)
        done.append(dst)
    shutil.rmtree(d, ignore_errors=True)
    return done


# The sprites themselves, old and new, read from the game's VRAM while their screen is up (Spanish, redraws on): the
# page the game uploaded holds the disc's sprite, the port's redraw sits in free space of the same page, and both use
# the same palette.  (name, page origin in VRAM, (u, v, w, h) in page pixels, CLUT position)
ASSET_RUNS = [
    (None, NEW_GAME, 1100, [("asset-loading-disc", (0, 0), (0, 0, 112, 64), (16, 71)),
                            ("asset-loading-new", (0, 0), (0, 72, 108, 34), (16, 71))]),
    (None, LOAD, 1200, [("asset-load-disc", (64, 0), (168, 136, 40, 16), (304, 499)),
                        ("asset-save-disc", (64, 0), (168, 120, 40, 16), (304, 499)),
                        ("asset-load-new", (64, 0), (0, 160, 64, 16), (304, 499)),
                        ("asset-save-new", (64, 0), (0, 176, 72, 16), (304, 499))]),
    # TRY (40 wide) over AGAIN (56 wide): two sprites of the HUD page; the redraw is only in VRAM on the game over
    # screen, so it is made here by the generator itself ("gen") and coloured with the palette read from VRAM
    ("0", STAND, 1700, [("asset-tryagain-disc", (256, 256), [(184, 192, 40, 16), (184, 208, 56, 16)], (352, 509)),
                        ("asset-tryagain-new", "gen", None, (352, 509))]),
]


def run_assets(run, out, tmp):
    """Takes the pictures of the redrawn graphics."""
    import struct
    from PIL import Image
    area, pad, frame, sprites = run
    d = os.path.join(tmp, "assets-%d" % frame)
    os.makedirs(os.path.join(d, "f"))
    raw = os.path.join(d, "vram.bin")
    cmd = [PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--skip-movies", "--save-dir", d, "--pad-script", pad,
           "--dump-frames", os.path.join(d, "f"), "--dump-every", "50", "--dump-from", str(frame), "--dump-vram",
           "--frames", str(frame + 1)] + ES
    if area is not None:
        cmd += ["--poke", "900:1F8001B4:1", "--poke", f"1250:8009C960:{area}:2", "--poke", "1250:8009C962:1:2"]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_VRAM_RAW=raw)
    subprocess.run(cmd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
    if not os.path.exists(raw):
        print("MISSING the VRAM of frame %d" % frame, file=sys.stderr)
        return []
    vram = struct.unpack("<%dH" % (1024 * 512), open(raw, "rb").read())
    word = lambda x, y: vram[y * 1024 + x]
    done = []
    for name, origin, rects, (cx, cy) in sprites:
        if origin == "gen":                    # VUELVE A INTENTARLO from tools/gfx_es (the port's C twin draws the same)
            sys.path.insert(0, os.path.join(ROOT, "tools"))
            import gfx_es
            from gfx_es import tryagain
            _, _, ww, h, words = tryagain.build(gfx_es._gam(os.path.join(ROOT, "data"), "SYSTEM/A10003"))[0]
            index = lambda x, y: words[y * ww + x // 4] >> 4 * (x & 3) & 15
            parts = [(0, 0, ww * 4, h)]
        else:
            ox, oy = origin
            index = lambda x, y: word(ox + x // 4, oy + y) >> 4 * (x & 3) & 15
            parts = [rects] if isinstance(rects, tuple) else rects
        im = Image.new("RGBA", (max(p[2] for p in parts), sum(p[3] for p in parts)))
        y0 = 0
        for u, v, w, h in parts:
            for y in range(h):
                for x in range(w):
                    c = word(cx + index(u + x, v + y), cy)
                    if c:
                        im.putpixel((x, y0 + y), tuple((c >> s & 31) * 255 // 31 for s in (0, 5, 10)) + (255,))
            y0 += h
        box = im.getbbox()
        if box:
            im = im.crop(box)
        im = im.resize((im.width * 4, im.height * 4), Image.NEAREST)
        dst = os.path.join(out, name + ".webp")
        im.save(dst, "WEBP", lossless=True)
        done.append(dst)
    shutil.rmtree(d, ignore_errors=True)
    return done


def build_fonts(out):
    """The Select menu's two letterings as fonts (tools/subscreen_font.py: the disc's letters of all nine languages plus
    our own), for the website's "try it" box.  Needs fontTools."""
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "subscreen_font.py"), "--data",
                        os.path.join(ROOT, "data"), "-o", out], capture_output=True, text=True, timeout=600)
    if r.returncode:
        print("fonts not built (pip install fonttools?):\n" + r.stderr[-400:], file=sys.stderr)
        return []
    return [os.path.join(out, f) for f in ("TombiPlank.ttf", "TombiLeaf.ttf")]


def grab_3ds(out, tmp):
    """The 3DS start screen, drawn by the PC build with the disc's graphics (PORT_LAUNCHER_PREVIEW): top + bottom."""
    from PIL import Image
    d = os.path.join(tmp, "n3ds")
    os.makedirs(d)
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_LAUNCHER_PREVIEW=d)
    subprocess.run([PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--skip-movies", "--second-screen",
                    "--save-dir", d, "--frames", "50"], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                   timeout=300)
    done = []
    for part in ("top", "bottom"):
        src = os.path.join(d, "launcher_0_%s.png" % part)
        if not os.path.exists(src):
            print("MISSING the 3DS start screen (%s)" % part, file=sys.stderr)
            continue
        im = Image.open(src).convert("RGB")
        dst = os.path.join(out, "launcher-3ds-%s.webp" % part)
        im.resize((im.width * 3, im.height * 3), Image.NEAREST).save(dst, "WEBP", lossless=True)
        done.append(dst)
    return done


ANDROID_PAGES = {"lib_pal": "play", "page_pal_image": "picture", "page_pal_pad": "controls", "page_pal_extras": "extras"}


def grab_android(out):
    """The Android launcher's pages, drawn by the app's own code on the PC (port2/android/render/render.py: Java 17+,
    Maven, network; ~700 MB in build/android-render, deleted afterwards).  Slow: only with --android."""
    from PIL import Image
    done = []
    jp = os.path.join(ROOT, "game_jp", "disc", "tomba_jp.bin")       # the Japanese card with its logo, as extracted
    jp = ["--jp", jp, "--jp-ready"] if os.path.exists(jp) else []
    usa = os.path.join(ROOT, "game_usa", "fs")                       # bash tools/disc_fetch.sh USA: the card's own logo
    if os.path.isdir(usa):
        jp += ["--usa", usa]
    else:
        print("no game_usa/fs: the American card shows its name instead of its logo", file=sys.stderr)
    for lang, n in (("", "1"), ("-es", "2")):
        d = os.path.join(ROOT, "build", "android-shots" + lang)
        shutil.rmtree(d, ignore_errors=True)
        r = subprocess.run([sys.executable, os.path.join(ROOT, "port2", "android", "render", "render.py"), d,
                            "--pal", os.path.join(ROOT, "data"), "--uilang", n, "--test", "render"] + jp,
                           capture_output=True, text=True, timeout=3600)
        if r.returncode:
            print("Android render failed:\n" + (r.stdout + r.stderr)[-1500:], file=sys.stderr)
            continue
        for f in sorted(os.listdir(d)):
            if f[:-4] in ANDROID_PAGES:
                dst = os.path.join(out, "android-%s%s.webp" % (ANDROID_PAGES[f[:-4]], lang))
                Image.open(os.path.join(d, f)).convert("RGB").save(dst, "WEBP", quality=90, method=6)
                done.append(dst)
        shutil.rmtree(d, ignore_errors=True)
    shutil.rmtree(os.path.join(ROOT, "build", "android-render"), ignore_errors=True)
    return done


# The achievements page: every achievement's picture (media/ach/NN.webp, NN = list index + 1), made by the port from the
# disc (--ach-scenes-make, then --ach-icons-dump: 128 x 128 RGBA); the two still shown with their event icon (no picture
# yet: Seven Missing Dwarfs, Green Thumb) are cut from the achievements screen.  Then the screen itself (--am-test, Steam's
# achievements partly unlocked, the Phoenix selected) and, when xvfb-run is there, the pop-up in an OpenGL window.
AM_MASK = "%X" % sum(1 << i for i in range(31) if i not in (6, 17, 22, 28, 29, 30))
GAME_START = ["--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:0:2", "--poke", "1250:8009C962:1:2", "--pad-script", STAND]
POP_TEXT = {False: "Bring back the frog to the Ol' Pond.|Frog Friend", True: "Lleva la rana de vuelta al viejo estanque.|Esta Rana es mi Pana"}


def ach_shots(out, tmp):
    """Takes the pictures of the achievements."""
    from PIL import Image
    d = os.path.join(tmp, "ach")
    saves, icons = os.path.join(d, "s"), os.path.join(d, "icons")
    os.makedirs(icons)
    os.makedirs(os.path.join(out, "ach"), exist_ok=True)
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_DEBUG_QUIET="1")
    base = [PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--achievements", "--save-dir", saves]
    run = lambda cmd, e=env: subprocess.run(cmd, env=e, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=900)
    run(base + ["--ach-scenes-make"])
    run(base + ["--ach-icons-dump", icons])
    done = []
    for f in sorted(os.listdir(icons)):
        if f.startswith("art_"):
            dst = os.path.join(out, "ach", f[4:6] + ".webp")
            Image.frombytes("RGBA", (128, 128), open(os.path.join(icons, f), "rb").read()).save(dst, "WEBP", lossless=True)
            done.append(dst)
    for es in (False, True):
        am = os.path.join(d, "am-es" if es else "am")
        os.makedirs(am)
        run(base + ["--skip-movies", "--widescreen", "16:9"] + GAME_START + (ES if es else [])
            + ["--am-test", "1700:9:%s:427" % AM_MASK, "--am-dump", am, "--frames", "1800"])
        src = os.path.join(am, "am_001790.ppm")
        if os.path.exists(src):
            dst = os.path.join(out, "ach-screen" + ("-es" if es else "") + ".webp")
            Image.open(src).convert("RGB").save(dst, "WEBP", quality=92, method=6)
            done.append(dst)
    am = os.path.join(d, "am-all")                    # every one unlocked: the event icons of the two without a picture
    os.makedirs(am)
    run(base + ["--skip-movies", "--widescreen", "16:9"] + GAME_START + ["--am-test", "1700:4:3FFFFFFFFFFFFF:427", "--am-dump", am, "--frames", "1800"])
    src = os.path.join(am, "am_001790.ppm")
    if os.path.exists(src):
        im = Image.open(src).convert("RGB")
        px = im.load()
        for n in (5, 18):                              # list index 4 / 17: grid cell (index % 7, index / 7)
            if os.path.exists(os.path.join(out, "ach", "%02d.webp" % n)):
                continue
            cx, cy = (278, 147) if n == 5 else (220, 265)   # the cell's middle in the 16:9 dump (5 / 7 columns at 427)
            pts = [(x, y) for y in range(cy - 30, cy + 30) for x in range(cx - 30, cx + 30) if px[x, y] == (236, 206, 188)]
            if not pts:
                continue
            c = im.crop((min(p[0] for p in pts), min(p[1] for p in pts), max(p[0] for p in pts) + 1, max(p[1] for p in pts) + 1))
            c.putdata([(58, 36, 22) if p == (236, 206, 188) else p for p in c.getdata()])
            dst = os.path.join(out, "ach", "%02d.webp" % n)
            c.resize((128, 128), Image.NEAREST).save(dst, "WEBP", lossless=True)
            done.append(dst)
    if shutil.which("xvfb-run"):                       # the pop-up, drawn by the presenter: an OpenGL window's dump
        icon = Image.frombytes("RGBA", (128, 128), open(os.path.join(icons, "art_04.rgba"), "rb").read())
        open(os.path.join(d, "frog64.rgba"), "wb").write(icon.resize((64, 64), Image.LANCZOS).tobytes())
        wenv = dict(os.environ, SDL_AUDIODRIVER="dummy", DBUS_SESSION_BUS_ADDRESS="unix:path=/nonexistent",
                    DBUS_SYSTEM_BUS_ADDRESS="unix:path=/nonexistent")
        for es in (False, True):
            w = os.path.join(d, "pop-es" if es else "pop")
            os.makedirs(w)
            run(["xvfb-run", "-a", "-s", "-screen 0 1920x1080x24", PORT, "--data", os.path.join(ROOT, "data"), "--window",
                 "--scale", "3", "--renderer", "gl", "--widescreen", "16:9", "--skip-movies", "--achievements", "--save-dir",
                 saves, "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:0:2", "--poke", "1250:8009C962:5:2",
                 "--pad-script", STAND + ",1500:right:41", "--toast-test", "1640:%s|%s" % (POP_TEXT[es], os.path.join(d, "frog64.rgba")),
                 "--dump-window", w, "--dump-every", "1", "--dump-from", "1630", "--frames", "1860"] + (ES if es else []), wenv)
            # the Ol' Pond (0:5, where the frog is set free: the Frog Friend scene of ach_scenes.c), the pop-up dropping
            # in, staying and leaving: an animated WebP
            fs = sorted(f for f in os.listdir(w) if f.startswith("window_"))[::2]   # 25 pictures a second
            if fs:
                ims = [Image.open(os.path.join(w, f)).convert("RGB").resize((960, 540), Image.LANCZOS) for f in fs]
                dst = os.path.join(out, "ach-popup" + ("-es" if es else "") + ".webp")
                # (the window is dumped on the game's own pictures, fewer than the vblanks: each lasts its share of the
                # 230 vblanks at 50 a second, so the animation plays at the game's speed)
                ims[0].save(dst, "WEBP", save_all=True, append_images=ims[1:], duration=round(230 * 20 / len(ims)),
                            loop=0, quality=95, method=4)
                done.append(dst)
    return done


def grab_patcher(out, tmp):
    """The Steam patcher's window (its Game tab) with a made-up game folder, English and Spanish (offscreen Qt)."""
    code = r'''
import os, sys
sys.path.insert(0, sys.argv[1]); out, d = sys.argv[2], sys.argv[3]
import steam_patcher as SP
os.makedirs(d)
open(os.path.join(d, "gamedef.xml"), "w").write("<game %s/>" % SP.PACKAGE)
open(os.path.join(d, "Tomba.exe"), "w").write("x")
from PySide6.QtWidgets import QApplication, QLineEdit, QTabWidget
def shot(*a):
    app = QApplication.instance(); app.processEvents()
    for w in app.topLevelWidgets():
        if w.isVisible():
            e = w.findChild(QLineEdit); e.blockSignals(True)
            e.setText(r"C:\Program Files (x86)\Steam\steamapps\common\Tomba! Special Edition"); e.setCursorPosition(0)
            t = w.findChild(QTabWidget)
            for i in range(t.count()):
                t.setCurrentIndex(i); app.processEvents()
                w.grab().save(out % i)
    return 0
QApplication.exec = staticmethod(shot)
SP.gui(start_dir=d)
'''
    from PIL import Image
    done = []
    for lang in ("en", "es"):
        png = os.path.join(tmp, "patcher-%s-%%d.png" % lang)
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", TOMBA_PATCHER_LANG=lang)
        subprocess.run([sys.executable, "-c", code, os.path.join(ROOT, "tools"), png,
                        os.path.join(tmp, "patcher-" + lang, "Tomba! Special Edition")], env=env, timeout=120,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        # one picture per tab: Game (steam-patcher), Movies (-videos), Picture (-picture), Shaders (-shaders)
        for i, tab in enumerate(("", "-videos", "-picture", "-shaders")):
            if os.path.exists(png % i):
                dst = os.path.join(out, "steam-patcher" + tab + ("-es" if lang == "es" else "") + ".webp")
                Image.open(png % i).convert("RGB").save(dst, "WEBP", quality=92, method=6)
                done.append(dst)
    return done


def grab_launcher(out, tmp):
    """The PC launcher's pages with the PAL game in its library (the Randomizer's with the USA one, data_usa/), English and
    Spanish (a child process per language and game)."""
    code = r'''
import sys, os
sys.path.insert(0, os.path.join(sys.argv[1], "tools"))
import port_launcher as L, i18n
root, out, d, lang = sys.argv[1:5]
import json
cfg = {"lang": 5 if lang == "es" else 0, "patch_on": lang == "es", "check_updates": False}
if "rando" in sys.argv[5:]:                      # the American game, the only one with the randomizer
    cfg.update(games=[dict(serial="SCUS-94236", sha1=L.GL.USA_SHA1, image="", data="data-scus94236")], game="SCUS-94236",
               rando_mode="solo")
json.dump(cfg, open(os.path.join(d, "tombi-port.json"), "w"))
L.app_dir = lambda: d
L.newer_release = lambda *a, **k: None
i18n.set_language(lang, save=False)
app = L.make_app([])
w = L.App()
w.resize(1010, 720)
w.show()
for page in sys.argv[5:]:
    w.show_page(page)
    for _ in range(40):
        app.processEvents()
    for lab in w.findChildren(L.QLabel):          # the scratch folder's path is nothing to show
        if d in lab.text():
            lab.setText(lab.text().replace(d + os.sep, "").replace(d, ""))
    for _ in range(10):
        app.processEvents()
    w.grab().save(os.path.join(out, "launcher-%s%s.png" % (page, "" if lang == "en" else "-" + lang)))
'''
    from PIL import Image
    done = []
    sets = [("data", "data", LAUNCHER_PAGES)]
    if os.path.isdir(os.path.join(ROOT, "data_usa")):
        sets.append(("data_usa", "data-scus94236", ["rando"]))
    else:
        print("no data_usa/: the launcher's Randomizer page is not grabbed", file=sys.stderr)
    for lang, (src, name, pages) in ((g, s) for g in ("en", "es") for s in sets):
        d = os.path.join(tmp, "launcher-%s-%s" % (lang, src))
        os.makedirs(d)
        os.symlink(os.path.join(ROOT, src), os.path.join(d, name))
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", HOME=d, XDG_CONFIG_HOME=d)
        r = subprocess.run([sys.executable, "-c", code, ROOT, d, d, lang] + pages, env=env, timeout=300,
                           capture_output=True, text=True)
        if r.returncode:
            print("launcher grab failed:\n" + r.stderr[-800:], file=sys.stderr)
            continue
        for f in sorted(os.listdir(d)):
            if f.endswith(".png"):
                dst = os.path.join(out, f[:-4] + ".webp")
                Image.open(os.path.join(d, f)).convert("RGB").save(dst, "WEBP", quality=92, method=6)
                done.append(dst)
    return done


# The keyboard keys (improvements page): each screen as the disc draws it (PlayStation icons) and with the keyboard
# style; English from the American disc (Tomba!), Spanish from the European one with the improved translation.
# (scene, {version: (frame, pad / extra arguments)})
PORT_USA = os.path.join(ROOT, "build", "port2-scus94236", "tombi2")
SAVE_PROMPT = ["--skip-movies", "--pad-script", "1300:start,1400:circle,1500:circle,1620:cross:6", "--test-message", "1505:2:0"]
KEY_SCENES = [
    ("title", {"pal": (1300, ["--skip-movies"]), "usa": (1290, ["--skip-movies"])}),
    ("sign", {v: (f, ["--pad-script", "1300:start,1400:circle,1500:circle,1900:cross:6x40/45"])
              for v, f in (("pal", 2920), ("usa", 2880))}),
    ("save", {"pal": (1720, SAVE_PROMPT), "usa": (1720, SAVE_PROMPT)}),
    ("config", {"pal": (1950, ["--skip-movies", "--pad-script", "1250:right:8,1330:right:8,1420:start:8,1700:down:6,1740:down:6,1780:down:6,1840:cross:8"]),
                "usa": (1950, ["--skip-movies", "--pad-script", "1150:right:8,1230:right:8,1320:start:8,1600:down:6,1640:down:6,1680:down:6,1740:cross:8"])}),
    ("card", {"pal": (1750, ["--skip-movies", "--pad-script", "1250:right:8,1420:start:8"]),
              "usa": (1650, ["--skip-movies", "--pad-script", "1150:right:8,1320:start:8"])}),
]


def key_shots(out, tmp, jobs=4):
    """Takes the pictures of the keyboard symbols."""
    from PIL import Image
    if not os.path.exists(PORT_USA) or not os.path.isdir(os.path.join(ROOT, "data_usa")):
        print("keys: needs build/port2-scus94236/tombi2 and data_usa/ (the English pictures)", file=sys.stderr)
        return []

    def one(job):
        """Takes one picture of the keyboard symbols."""
        scene, ver, style = job
        frame, extra = dict(KEY_SCENES)[scene][ver]
        d = os.path.join(tmp, f"keys-{scene}-{ver}-{style}")
        os.makedirs(d)
        cmd = [PORT_USA if ver == "usa" else PORT, "--data", os.path.join(ROOT, "data_usa" if ver == "usa" else "data"),
               "--headless", "--save-dir", d, "--prompts", "playstation" if style == "disc" else "keyboard",
               "--dump-frames", d, "--dump-every", "10", "--frames", str(frame + 10)] + extra + (ES if ver == "pal" else [])
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", PORT_DEBUG_QUIET="1")
        subprocess.run(cmd, env=env, cwd=d, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        src = os.path.join(d, f"frame_{frame:06d}.png")
        if not os.path.exists(src):
            print(f"MISSING keys-{scene}: {src}", file=sys.stderr)
            return None
        dst = os.path.join(out, f"keys-{scene}-{style}" + ("-es" if ver == "pal" else "") + ".webp")
        Image.open(src).convert("RGB").resize(F43, Image.NEAREST).save(dst, "WEBP", quality=92, method=6)
        shutil.rmtree(d, ignore_errors=True)
        return dst

    todo = [(sc, v, st) for sc, _ in KEY_SCENES for v in ("pal", "usa") for st in ("disc", "new")]
    with ThreadPoolExecutor(jobs) as ex:
        return [f for f in ex.map(one, todo) if f]


def models3d_shots(out, tmp):
    """One moment of the cave 4:5 with the sprites and with Tombi! 2's 3D models, OpenGL at 4x (115 s measured in the cloud container, 2026-12-27).
    Needs xvfb and Tombi! 2 (bash tools/disc_fetch.sh T2_USA); the models that turn are tools/site_models.py's."""
    from PIL import Image
    disc = os.path.join(ROOT, "game_t2_usa", "fs")
    if not os.path.isdir(disc):
        print("MISSING m3d-*: bash tools/disc_fetch.sh T2_USA", file=sys.stderr)
        return []

    def one(name):
        """Takes one picture of the game."""
        d = os.path.join(tmp, name)
        os.makedirs(os.path.join(d, "f"))
        cmd = ["xvfb-run", "-a", PORT, "--data", os.path.join(ROOT, "data"), "--window", "--renderer", "gl", "--internal-res", "4",
               "--skip-movies", "--save-dir", d, "--pad-script", STAND, "--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:4:2",
               "--poke", "1250:8009C962:5:2", "--dump-frames", os.path.join(d, "f"), "--dump-every", "10", "--dump-from", "1640",
               "--frames", "1645"] + WIDE
        if name == "m3d-on":
            cmd += ["--tomba3d", disc, "--pigs3d", disc, "--birds3d", disc]
        env = dict(os.environ, SDL_AUDIODRIVER="dummy", PORT_DEBUG_QUIET="1", DBUS_SESSION_BUS_ADDRESS="unix:path=/nonexistent")
        env.pop("SDL_VIDEODRIVER", None)
        subprocess.run(cmd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        src = os.path.join(d, "f", "hd_001640.png")
        if not os.path.exists(src):
            print("MISSING %s: %s" % (name, src), file=sys.stderr)
            return None
        im = Image.open(src).convert("RGB")
        w, h = im.size                             # Tomba, the two pigs and the egg
        im = im.crop((int(w * .115), int(h * .215), int(w * .815), int(h * .915))).resize((1280, 720), Image.LANCZOS)
        dst = os.path.join(out, name + ".webp")
        im.save(dst, "WEBP", quality=88, method=6)
        return dst

    with ThreadPoolExecutor(2) as ex:
        return [f for f in ex.map(one, ("m3d-off", "m3d-on")) if f]


def main():
    """Command line entry."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "site", "media"))
    ap.add_argument("--only", help="comma-separated run keys (%s, keys, assets, fonts, 3ds, ach, m3d, patcher, launcher)" % ", ".join(r[0] for r in RUNS))
    ap.add_argument("--no-launcher", action="store_true")
    ap.add_argument("--android", action="store_true", help="also the Android launcher's pages (slow, needs Java + Maven)")
    ap.add_argument("-j", type=int, default=4)
    a = ap.parse_args()
    if not os.path.exists(PORT) or not os.path.isdir(os.path.join(ROOT, "data")):
        sys.exit("needs build/port2/tombi2 and data/ (bash tools/session_bootstrap.sh)")
    os.makedirs(a.out, exist_ok=True)
    only = set(a.only.split(",")) if a.only else None
    jobs = [(r, es) for r in RUNS if not only or r[0] in only for es in ((False, True) if r[5] else (False,))]
    tmp = tempfile.mkdtemp(prefix="site_shots_")
    try:
        with ThreadPoolExecutor(a.j) as ex:
            for files in ex.map(lambda j: run_game(j[0], j[1], a.out, tmp), jobs):
                for f in files:
                    print(os.path.relpath(f, ROOT))
        if not only or "assets" in only:
            for run in ASSET_RUNS:
                for f in run_assets(run, a.out, tmp):
                    print(os.path.relpath(f, ROOT))
        if not only or "keys" in only:
            for f in key_shots(a.out, tmp, a.j):
                print(os.path.relpath(f, ROOT))
        if not only or "fonts" in only:
            for f in build_fonts(a.out):
                print(os.path.relpath(f, ROOT))
        if not only or "3ds" in only:
            for f in grab_3ds(a.out, tmp):
                print(os.path.relpath(f, ROOT))
        if not only or "ach" in only:
            for f in ach_shots(a.out, tmp):
                print(os.path.relpath(f, ROOT))
        if not only or "m3d" in only:
            for f in models3d_shots(a.out, tmp):
                print(os.path.relpath(f, ROOT))
        if not only or "patcher" in only:
            for f in grab_patcher(a.out, tmp):
                print(os.path.relpath(f, ROOT))
        if a.android:
            for f in grab_android(a.out):
                print(os.path.relpath(f, ROOT))
        if (not a.no_launcher and not only) or (only and "launcher" in only):
            for f in grab_launcher(a.out, tmp):
                print(os.path.relpath(f, ROOT))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
