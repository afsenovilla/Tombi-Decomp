#!/usr/bin/env python3
"""Patcher for the Steam "Tomba! Special Edition" (docs/STEAM.md section 7): a separate app, run once. Steam's Play
button still opens Limited Run's Tomba.exe and its menu; when a game is started from that menu, the native port runs
in place of Limited Run's emulator, full screen, with the options chosen here, and the achievements it unlocks reach
Steam.

What it adds to the game folder (steamapps/common/Tomba!); no file of the game is changed:

- version.dll (port2/steam/lrg_hook.c): Windows loads it from the game folder for Limited Run's SDL2.dll and it
  passes every call to the system's version.dll. Inside Tomba.exe it sees the menu start a language's game and runs
  the port on the same Steam disc image (t_data_u.car for English, t_data_e.car for French, German, Italian,
  Spanish and Portuguese; Japanese stays Limited Run's). Shift held when the game starts: Limited Run's emulator.
- TombiPort/: the port's game programs (tombi-pc-usa.exe, tombi-pc-rev0.exe and their SDL2.dll), the improved Spanish
  translation, the options (steam_hook.ini) and logs.  The port's memory cards are kept where Steam Cloud syncs this
  game's saves (<Saved Games>/Limited Run Games/Tomba/TombiPort/<game>, set by version.dll); older ones in
  TombiPort/saves are moved there the first time the game starts.
- After patching, the widescreen pictures of the rooms that have them (the strips beside the 4:3 picture, made by the
  port from the player's own disc) are made once for every room, with a progress bar, into the port's memory card
  folders (TombiPort/saves/<game>/ws_cache, the port's own cache: docs/PORT.md "Widescreen strips cache"), so no room
  stops for a moment the first time it is entered. Nothing of them is shipped: they come from the .car on this PC.
- Restore removes version.dll (TombiPort/ is kept unless asked: it holds the widescreen pictures and logs). A Tomba.exe replaced by
  the earlier bridge (Tomba_LRG.exe beside it) is put back by both.

    steam_patcher.py                     the window
    steam_patcher.py --status [DIR]      the found install(s) and their state, no change
    steam_patcher.py --patch DIR [--options wide,spanish,gfx,ach,res=4,videos=hd,prompts=xbox]   patch (no window)
    steam_patcher.py --restore DIR [--remove-port]
    steam_patcher.py --pregen DIR        make the widescreen pictures again (no other change)
    --no-pregen                          with --patch: patch only
    --payload DIR                        where version.dll and TombiPort/ are (default: bundled payload/)
"""
import ctypes, json, os, re, shutil, subprocess, sys, threading
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shader_presets as SHP   # RetroArch shaders, shared with the PC launcher (docs/PORT.md "RetroArch shaders")

HOOK = "version.dll"
HOOK_MARK = b"TOMBI_STEAM_HOOK "              # port2/steam/lrg_hook.c tombi_hook_mark
BRIDGE_MARK = b"TOMBI_STEAM_BRIDGE "          # the earlier Tomba.exe bridge (removed): undone when found
ORIGINAL = "Tomba_LRG.exe"
PORT_DIR = "TombiPort"
INI = "steam_hook.ini"
GAMES = ("tombi-pc-usa.exe", "tombi-pc-rev0.exe")
# Limited Run's movies with a typo burnt into their subtitles: the port makes a fixed copy in TombiPort/videos
# (--fix-lrg-video, runtime/lrg_video.c); the hook gives it to Limited Run's player and to the port (fix_videos=1)
FIX_VIDEOS = ("new_100_us.ogv",)
PACKAGE = 'packageName="Tomba! Special Edition"'
PROMPTS = ("auto", "playstation", "xbox", "nintendo", "keyboard")   # port2/shims/prompts.c --prompts
VIDEOS = ("hd", "subs", "disc")   # the movies: Limited Run's HD (--lrg-videos), the disc's with --subtitles, the disc's
# ini language= (lrg_hook.c forced_for): written by Limited Run's language menu, which the hook extends with English
# (Europe), Dutch, Swedish, Danish and Russian; auto = what the menu starts.  The patcher keeps it as it is (no option of its
# own since the menu has them: the user, 2026-12-10).
LANG_CODES = ("auto", "us", "en", "fr", "de", "it", "nl", "es", "pt", "sv", "da", "ru")

TEXT = {   # English; the other languages in tools/steam_patcher_text.py, shown as Windows is (the user, 2026-12-13)
    "title": "Tomba! Special Edition Patcher",
    "intro": "Steam's Play button still opens Limited Run's menu. When you start the game from it, the native Tombi "
             "port runs in place of Limited Run's emulator, full screen, with the options below, and its achievements "
             "reach Steam. Limited Run's language menu also lists the European disc's English, Dutch, Swedish and Danish, "
             "and Russian (a fan translation). "
             "No game file is changed. Hold Shift while the game starts to play Limited Run's emulator; the Japanese "
             "game does too.",
    "intro.short": "Steam's Play button still opens Limited Run's menu; the game you start from it plays in the native "
                   "Tombi port. No game file is changed.",
    "tab.game": "Game", "tab.videos": "Movies", "tab.picture": "Picture", "tab.shaders": "Shaders",
    "folder": "Game folder", "change": "Change…", "patch": "Patch", "repatch": "Patch again",
    "restore": "Restore the original",
    "none": "Tomba! Special Edition was not found in the Steam libraries. Pick its folder with \"Change…\".",
    "notgame": "This folder is not Tomba! Special Edition's (no gamedef.xml or Tomba.exe).",
    "st.original": "Not patched: the game plays in Limited Run's emulator.",
    "st.patched": "Patched: games started from Limited Run's menu play in the port (hook version {0}).",
    "st.legacy": "An earlier version of this patcher replaced Tomba.exe. Patch again or restore to put it back.",
    "st.broken": "Patched, but {0} is missing. Patch again.",
    "st.foreign": "There is a version.dll in the game folder that is not this patcher's (another mod?). "
                  "Remove it first.",
    "ok.patch": "Done. Start Tomba! from Steam and pick the language in Limited Run's menu as usual.",
    "ok.restore": "Restored: the game plays in Limited Run's emulator again.",
    "err.busy": "Cannot write {0}: close the game and try again.",
    "err.perm": "No permission to write in the game folder. Run the patcher as administrator.",
    "err.payload": "Files of the patcher are missing ({0}). Download it again.",
    "err.other": "Error: {0}",
    "pick": "Pick the Tomba! folder (steamapps/common/Tomba!)",
    "options": "Options",
    "o.wide": "Widescreen (your screen's shape)",
    "o.wide.tip": "The picture fills your screen's shape (16:9, 16:10, ultrawide…) instead of the PlayStation's 4:3 "
                  "with black bars at the sides: the rooms are shown wider. The extra pieces of the rooms are made "
                  "from your copy of the game when patching (the progress bar), so nothing of the game is downloaded."
                  "\nOff: the original 4:3 picture.",
    "o.es": "Improved Spanish translation",
    "o.es.tip": "Used when Spanish is picked in Limited Run's menu: a revised translation of the game's texts (accents "
                "and ñ, consistent names, corrected dialogue).\nOff: the game's original Spanish text.",
    "o.gfx": "Redrawn graphics",
    "o.gfx.tip": "The game's own graphics with words (NOW LOADING, LOAD / SAVE, TRY AGAIN…) redrawn in French, German, "
                 "Italian, Dutch, Spanish, Portuguese, Swedish and Danish; English has them already, and the Russian translation brings its own.",
    "o.videos": "Movies:",
    "v.hd": "Limited Run's HD movies",
    "o.fixvid": "Fix the English typo in the cutscene",
    "o.fixvid.tip": "The 100 year old man's English HD movie says \"Kuma Pigs\" (\"Koma Pigs\" in the game). A fixed "
                    "copy is made in TombiPort\\videos when patching and played instead; Limited Run's file is not "
                    "changed.",
    "v.subs": "Original movies with subtitles",
    "v.disc": "Original movies",
    "o.videos.tip": "HD: Limited Run's remastered movies, their subtitles burnt in. The movies they did not remaster "
                    "play from the disc with the port's subtitles.\nOriginal with subtitles: the disc's movies, the 100 "
                    "year old man with subtitles in the game's language in Limited Run's font.\nOriginal: the disc's "
                    "movies as they are.",
    "o.sqpix": "Square pixels in widescreen",
    "o.sqpix.tip": "Off, the picture has the shape it had on an old TV, as on the PlayStation. On, every pixel of the game is square.",
    "o.vsync": "VSync",
    "o.vsync.tip": "Waits for the display before showing each picture, so it is never torn. Off answers a little sooner, but the picture can tear as it moves.",
    "o.fastload": "Fast loading",
    "o.fastload.tip": "The port reads the game's files at once, but the game still takes one step a frame to load each file, so a room took two to three seconds behind the NOW LOADING screen. With this on the files load in a frame or two and the next room fades in straight away. Off: the original's loading, NOW LOADING screen included.",
    "o.ach": "Show achievements when you unlock them",
    "o.ach.tip": "Steam draws its achievement pop-up only in Limited Run's window, which stays hidden while the port "
                 "plays, so you would not see it. With this on, the port shows its own instead: the achievement's "
                 "name and icon from Steam, in Steam's language, with Steam's sound.\nAchievements unlock in Steam "
                 "either way; turn this off if you would rather play without pop-ups.",
    "o.res": "Internal resolution:",
    "o.res.tip": "How sharply the 3D is drawn. 1x is the PlayStation's own resolution; each step up draws it sharper "
                 "and asks more of the graphics card. 4x suits a 1080p screen, 8x a 4K one.",
    "o.crt": "CRT filter:",
    "c.off": "Off",
    "c.scanlines": "Scanlines",
    "c.aperture": "Aperture grille",
    "c.tv": "TV (curved)",
    "o.aa": "Anti-aliasing:",
    "o.tf": "Texture filtering:",
    "t.off": "Original (sharp)",
    "t.bilinear": "Smooth",
    "t.3d": "Smooth, 3D only",
    "o.fx.tip": "How the picture looks. CRT filter: the scan lines of a monitor; aperture grille adds a Trinitron's colour stripes; TV is a home set with a slot mask and a curved screen. Anti-aliasing smooths the edges of the 3D: FXAA is light (it needs an internal resolution of 2x or more), SSAA draws at twice the internal resolution and averages it down (heavier). Texture filtering smooths the textures; 3D only keeps the 2D sprites sharp.",
    "o.fps": "Frame rate:",
    "f.auto": "Auto (the screen's rate)",
    "f.off": "Same as the game",
    "o.fps.tip": "How many pictures a second the port shows. Auto matches your screen: the European versions run at 50 steps a second (the PAL console's speed), and on a 60 Hz or faster screen the in-between pictures are interpolated, so movement is smooth instead of jerking every few frames. The game keeps its speed. Same as the game shows one picture per step (the original's, which stutters on 60 Hz screens in the European versions).",
    "o.prompts": "Button icons in the texts:",
    "o.prompts.tip": "The buttons the game's texts and tutorials show (\"press ✕\"…). Auto changes them to the "
                     "controller or the keyboard you used last.",
    "p.auto": "Auto (whichever you used last)", "p.playstation": "PlayStation", "p.xbox": "Xbox", "p.nintendo": "Nintendo",
    "p.keyboard": "Keyboard (the keys in use)",
    "pregen": "Preparing files from the game (the fixed movie, the rooms' widescreen pictures, the achievements' "
              "pictures)…",
    "pregen.n": "Preparing files from the game: the fixed movie, the rooms' widescreen pictures, the achievements' "
                "pictures ({0} of {1})…",
    "pregen.fail": "{0} of {1} files could not be prepared now. Patch again to try once more (the rooms' pictures "
                   "are also made when they are first entered).",
    "o.note": "Your Limited Run saves and save states stay Limited Run's; the port keeps its own memory card "
              "next to them (Saved Games\\Limited Run Games\\Tomba\\TombiPort), so Steam Cloud keeps it too.",
    "lang.fr": "French", "lang.de": "German", "lang.it": "Italian", "lang.nl": "Dutch", "lang.es": "Spanish",
    "lang.pt": "Portuguese", "lang.se": "Swedish", "lang.dk": "Danish",
    # RetroArch shaders (the Shaders tab: ShadersTab)
    "sh.hint": "The same filters as RetroArch: libretro's official GLSL pack, downloaded separately (about 27 MB). "
               "The chosen shader replaces the CRT filter and the FXAA of the Picture tab. Press “{0}” to use it.",
    "sh.dl": "Download shaders", "sh.redl": "Download again", "sh.dling": "Downloading the shaders… {0}",
    "sh.ok": "{0} shaders ready.", "sh.fail": "Could not download them: {0}",
    "sh.needpatch": "Patch the game first: the shaders go into its TombiPort folder.",
    "sh.on": "Use a shader", "sh.cur": "Recommended", "sh.fav": "Favourites", "sh.all": "All shaders",
    "sh.favnone": "No favourites yet: choose a shader and press “☆ Add to favourites”.",
    "sh.addfav": "☆ Add to favourites", "sh.unfav": "★ Remove from favourites",
    "sh.allpick": "Another of the {0} shaders…", "sh.prev": "Preview with your game", "sh.params": "Shader settings",
    "sh.reset": "Defaults", "sh.noparams": "This shader has no settings.", "sh.busy": "Making the preview…",
    "sh.noprev": "No preview: patch the game first.", "sh.prevfail": "Could not make the preview.",
    "sh.off": "None", "shd.off": "The picture without a shader.",
    "sh.pixel_aa": "pixel_aa_fast", "shd.pixel_aa": "Sharp pixels without jagged edges. Retro Game Corps' pick for the PlayStation.",
    "sh.bandlimit": "bandlimit-pixel", "shd.bandlimit": "Smoothed pixels that do not shimmer in motion.",
    "sh.crt_1tap": "crt-1tap", "shd.crt_1tap": "Light CRT: simple scan lines.",
    "sh.zfast": "zfast-crt", "shd.zfast": "Light CRT with a curved screen and convergence (S-Video).",
    "sh.royale_pal": "crt-royale PAL", "shd.royale_pal": "crt-royale fed a PAL TV signal (r57shell): the colours and colour bleed of PAL composite video. Very heavy.",
    "sh.blurpi": "crt-blurPi", "shd.blurpi": "Soft CRT, made for modest hardware.",
    "sh.consumer": "crt-consumer", "shd.consumer": "Home TV, with mask and curvature. Heavy.",
    "sh.royale": "crt-royale", "shd.royale": "The most complete CRT. Very heavy: powerful graphics cards only.",
    "heavy.1": "Light", "heavy.2": "Medium", "heavy.3": "Heavy",
}


def _text(path, n=-1, enc="utf-8"):
    """Reads the start of a text file."""
    with open(path, encoding=enc, errors="replace") as f:
        return f.read(n)


TEXT.update(SHP.HARI_TEXTS["en"])   # (Hari's shaders: the texts are the launchers')

def ui_language():
    """the language of the texts: TOMBA_PATCHER_LANG (tests), else Windows' display language (elsewhere the locale's);
    English when the patcher has no texts in it"""
    from steam_patcher_text import TEXTS, WIN_PRIMARY
    code = os.environ.get("TOMBA_PATCHER_LANG", "")
    if not code and os.name == "nt":
        try:
            code = WIN_PRIMARY.get(ctypes.windll.kernel32.GetUserDefaultUILanguage() & 0x3FF, "")
        except (AttributeError, OSError):
            code = ""
    if not code:
        import locale
        try:
            code = (locale.getlocale()[0] or "")[:2].lower()
        except ValueError:
            code = ""
    return code if code in TEXTS else "en"


_UI = None


def tr(key, *a):
    """Text in the user's language."""
    global _UI
    if _UI is None:
        from steam_patcher_text import TEXTS
        _UI = TEXTS.get(ui_language(), {})
    return _UI.get(key, TEXT[key]).format(*a)


class PatchError(Exception):
    """Error that stops the patcher, with its message."""
    pass


# ---- finding the install
def steam_roots():
    roots = []
    if os.name == "nt":
        import winreg
        for hive, key, val in ((winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
                               (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath"),
                               (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Valve\Steam", "InstallPath")):
            try:
                with winreg.OpenKey(hive, key) as k:
                    roots.append(os.path.normpath(winreg.QueryValueEx(k, val)[0]))
            except OSError:
                pass
        roots.append(os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Steam"))
    else:
        roots += [os.path.expanduser(p) for p in ("~/.steam/steam", "~/.local/share/Steam")]
    out = []
    for r in roots:
        if os.path.isdir(r) and os.path.normcase(r) not in map(os.path.normcase, out):
            out.append(r)
    return out


def libraries(root):
    """The library folders of a Steam install (steamapps/libraryfolders.vdf "path" entries, and the install itself)."""
    libs = [root]
    try:
        vdf = _text(os.path.join(root, "steamapps", "libraryfolders.vdf"))
        for m in re.finditer(r'"path"\s+"([^"]+)"', vdf):
            libs.append(os.path.normpath(m.group(1).replace("\\\\", "\\")))
    except OSError:
        pass
    return libs


def is_game_dir(d):
    """Tells whether a folder holds the Steam edition."""
    try:
        return os.path.isfile(os.path.join(d, "Tomba.exe")) and \
            PACKAGE in _text(os.path.join(d, "gamedef.xml"), 400, "utf-8-sig")
    except OSError:
        return False


def app_id(d):
    """The Steam AppID of the game in folder d: the appmanifest of its library naming installdir 'Tomba!'."""
    apps = os.path.dirname(os.path.dirname(os.path.abspath(d)))     # .../steamapps
    name = os.path.basename(os.path.abspath(d))
    try:
        for f in os.listdir(apps):
            m = re.match(r"appmanifest_(\d+)\.acf$", f)
            if not m:
                continue
            txt = _text(os.path.join(apps, f))
            if re.search(r'"installdir"\s+"%s"' % re.escape(name), txt, re.I):
                return int(m.group(1))
    except OSError:
        pass
    return 0


def find_installs():
    """Looks for the game in Steam's libraries."""
    seen, out = set(), []
    for root in steam_roots():
        for lib in libraries(root):
            d = os.path.join(lib, "steamapps", "common", "Tomba!")
            if os.path.normcase(d) not in seen and is_game_dir(d):
                seen.add(os.path.normcase(d))
                out.append(d)
    return out


# ---- state
def _mark_version(path, mark):
    """The version number after mark in the file, None when the file lacks it (or is missing)."""
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError:
        return None
    i = data.find(mark)
    if i < 0:
        return None
    m = re.match(rb"(\d+)", data[i + len(mark):i + len(mark) + 8])
    return int(m.group(1)) if m else 0


def state(d):
    """('original' | 'patched' | 'legacy' | 'broken' | 'foreign', detail)."""
    if _mark_version(os.path.join(d, "Tomba.exe"), BRIDGE_MARK) is not None:
        return "legacy", ""
    hook = os.path.join(d, HOOK)
    if not os.path.isfile(hook):
        return "original", ""
    v = _mark_version(hook, HOOK_MARK)
    if v is None:
        return "foreign", ""
    if not any(os.path.isfile(os.path.join(d, PORT_DIR, g)) for g in GAMES):
        return "broken", os.path.join(PORT_DIR, GAMES[1])
    return "patched", str(v)


def describe(d):
    """Text with the state of an installation."""
    st, detail = state(d)
    return tr("st." + st, detail)


# ---- patching
def payload_dir():
    return os.path.join(getattr(sys, "_MEIPASS", os.path.dirname(os.path.abspath(__file__))), "payload")


def _copy(src, dst):
    """src -> dst through a temporary name, so a half-written dst never stays."""
    tmp = dst + ".new"
    try:
        shutil.copyfile(src, tmp)
        os.replace(tmp, dst)
    except PermissionError as e:
        try:
            os.remove(tmp)
        except OSError:
            pass
        if os.path.exists(dst) and os.access(os.path.dirname(dst), os.W_OK):
            raise PatchError(tr("err.busy", os.path.basename(dst))) from e
        raise PatchError(tr("err.perm")) from e


def _let_users_write(folder):
    """TombiPort/ must be writable by the player (settings, data, saves) even when the patcher ran elevated."""
    if os.name == "nt":
        subprocess.run(["icacls", folder, "/grant", "*S-1-5-32-545:(OI)(CI)M", "/Q"],
                       capture_output=True, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))


def _undo_bridge(d):
    """The earlier patcher replaced Tomba.exe with a bridge and kept Limited Run's as Tomba_LRG.exe: put it back."""
    exe, orig = os.path.join(d, "Tomba.exe"), os.path.join(d, ORIGINAL)
    if _mark_version(exe, BRIDGE_MARK) is not None:
        if not os.path.isfile(orig):
            raise PatchError(tr("st.broken", ORIGINAL))
        _copy(orig, exe)
    if os.path.isfile(orig) and _mark_version(exe, BRIDGE_MARK) is None:
        try:
            os.remove(orig)
        except OSError:
            pass
    for f in ("tombi-port.exe", "steam_appid.txt"):   # the bridge's launcher: not used any more
        try:
            os.remove(os.path.join(d, PORT_DIR, f))
        except OSError:
            pass


def patch(d, payload=None, options=None):
    """Installs the port in the game's folder."""
    payload = payload or payload_dir()
    hook, port_src = os.path.join(payload, HOOK), os.path.join(payload, PORT_DIR)
    if _mark_version(hook, HOOK_MARK) is None:
        raise PatchError(tr("err.payload", HOOK))
    if not any(os.path.isfile(os.path.join(port_src, g)) for g in GAMES):
        raise PatchError(tr("err.payload", PORT_DIR))
    if not is_game_dir(d):
        raise PatchError(tr("notgame"))
    if state(d)[0] == "foreign":
        raise PatchError(tr("st.foreign"))
    options = options or get_options(d)
    _undo_bridge(d)
    port = os.path.join(d, PORT_DIR)
    for root, _dirs, files in os.walk(port_src):
        dst = os.path.join(port, os.path.relpath(root, port_src))
        try:
            os.makedirs(dst, exist_ok=True)
        except PermissionError as e:
            raise PatchError(tr("err.perm")) from e
        for f in files:
            _copy(os.path.join(root, f), os.path.join(dst, f))
    _tidy(port, port_src)
    set_options(d, **options)
    _let_users_write(port)
    _copy(hook, os.path.join(d, HOOK))       # last: until here the game plays as before


# what earlier versions of the patcher left in TombiPort/ and the port no longer uses (it reads the .car itself):
# the extracted discs, the port launcher's settings and card art, the bridge's log
OLD_DIRS = ("library",)
OLD_FILES = ("tombi-port.json", "steam_bridge.log", "tombi-port.exe", "steam_appid.txt")


def _tidy(port, port_src):
    """Removes the leftovers of earlier versions from TombiPort/ (never saves/ nor the logs), and patches/ files the
    payload does not bring (earlier test patches)."""
    try:
        names = os.listdir(port)
    except OSError:
        return
    for n in names:
        p = os.path.join(port, n)
        if os.path.isdir(p) and (n in OLD_DIRS or n == "data" or n.startswith("data-")):
            shutil.rmtree(p, ignore_errors=True)
        elif os.path.isfile(p) and n in OLD_FILES:
            try:
                os.remove(p)
            except OSError:
                pass
    pd, keep = os.path.join(port, "patches"), os.path.join(port_src, "patches")
    if os.path.isdir(pd) and os.path.isdir(keep):
        for n in os.listdir(pd):
            if not os.path.exists(os.path.join(keep, n)) and os.path.isfile(os.path.join(pd, n)):
                try:
                    os.remove(os.path.join(pd, n))
                except OSError:
                    pass


# ---- the widescreen pictures, made once from the player's disc (the port's own ws_cache/, docs/PORT.md
# "Widescreen strips cache"): one headless run of the port per room, entered through the game's debug area select
# (CLAUDE.md "Debug area select"; GAME resolves to each release's address), with the strips made as the OpenGL
# renderer the hook asks for makes them (--ws-as-gl: the same keys and files, checked byte for byte on all rooms)
# and for the width the hook's --aspect auto gives on this screen (--display-size).  The rooms: ROOMS[] of
# port2/runtime/ws_backdrop.c (tools/test_steam_patcher.py checks the list against it).
WS_ROOMS = ((2, 5), (5, 1), (5, 3), (19, 1), (2, 1), (11, 2), (9, 5), (9, 3), (9, 4), (17, 3), (17, 4), (16, 4),
            (18, 2), (17, 5), (16, 5), (16, 3), (16, 6), (6, 2), (6, 1), (17, 2), (8, 1), (8, 3), (11, 1), (17, 1),
            (9, 2), (9, 1), (2, 2))
# (game program, disc image in assets/data, its memory card folder as the hook names it, extra arguments)
WS_GAMES = (("tombi-pc-rev0.exe", "t_data_e.car", "rev0", ["--lang", "5"]),
            ("tombi-pc-usa.exe", "t_data_u.car", "usa", []))
WS_FRAMES = 1800      # boot (no movies) 1000, area select 1300, the room drawn well before 1800 (all 27 checked)


def display_size():
    """The main screen's size in pixels (what the port's --aspect auto reads full screen); 1920x1080 elsewhere."""
    if os.name == "nt":
        try:
            u = ctypes.windll.user32
            try:
                u.SetProcessDPIAware()
            except (AttributeError, OSError):
                pass
            w, h = u.GetSystemMetrics(0), u.GetSystemMetrics(1)
            if w > 0 and h > 0:
                return w, h
        except (AttributeError, OSError):
            pass
    return 1920, 1080


def pregen_jobs(d, options=None):
    """The port runs that make every room's pictures: [(program, arguments, card folder)]; none in 4:3."""
    options = options or get_options(d)
    port = os.path.join(d, PORT_DIR)
    jobs = []
    exe = next((os.path.join(port, g) for g in GAMES if os.path.isfile(os.path.join(port, g))), None)
    for name in FIX_VIDEOS if options.get("fixvid") and exe else ():
        src, out = os.path.join(d, "assets", "videos", name), os.path.join(port, "videos", name)
        if os.path.isfile(src) and not os.path.isfile(out):
            jobs.append((exe, [exe, "--fix-lrg-video", src, out + ".part"], os.path.join(port, "videos"),
                         (out + ".part", out)))
    # the achievements' scene pictures (runtime/ach_scenes.c), for the pop-up and the Select screen; Steam's achievements
    # are always counted, so in 4:3 too.  Made again at every patch (pregenerate deletes the old ones first; the user,
    # 2026-12-18: generated by the patcher, with its wait notice, not in the background of the first game)
    for exe, car, sub, extra in WS_GAMES:
        exe, disc = os.path.join(port, exe), os.path.join(d, "assets", "data", car)
        if os.path.isfile(exe) and os.path.isfile(disc):
            saves = os.path.join(port, "saves", sub)
            jobs.append((exe, [exe, "--disc", disc, "--headless", "--save-dir", saves, "--cache-dir", saves] + extra +
                         ["--ach-scenes-make"], saves, None))
    if not options.get("wide"):
        return jobs
    w, h = display_size()
    for exe, car, sub, extra in WS_GAMES:
        exe, disc = os.path.join(port, exe), os.path.join(d, "assets", "data", car)
        if not (os.path.isfile(exe) and os.path.isfile(disc)):
            continue
        saves = os.path.join(port, "saves", sub)
        for a, sec in WS_ROOMS:
            args = [exe, "--disc", disc, "--headless", "--ws-as-gl", "--skip-movies", "--aspect", "auto",
                    "--display-size", "%dx%d" % (w, h), "--save-dir", saves, "--frames", str(WS_FRAMES)] + extra + (["--pixels", "square"] if options.get("sqpix") else []) + \
                   ["--poke", "900:IS_DEBUG_MODE_ENABLED:1", "--poke", "1250:GAME:%X:2" % a,
                    "--poke", "1250:GAME+2:%X:2" % sec, "--pad-script", "1000:start,1300:circle:3"]
            jobs.append((exe, args, saves, None))
    return jobs


def _run_job(args, cwd, procs, lock, stop):
    """Runs the port to prepare some files."""
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    with lock:
        if stop.is_set():
            return False
        try:
            p = subprocess.Popen(args, cwd=cwd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                 stdin=subprocess.DEVNULL, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        except OSError:
            return False
        procs.add(p)
    try:
        return p.wait(timeout=300) == 0
    except subprocess.TimeoutExpired:
        p.kill()
        p.wait()
        return False
    finally:
        with lock:
            procs.discard(p)


def pregenerate(d, options=None, progress=None, stop=None, workers=None):
    """Makes every room's widescreen pictures (pregen_jobs) a few runs at a time; progress(done, total) after each.
    stop: a threading.Event that ends it early (the runs going on are killed).  Returns (failed, total)."""
    jobs = pregen_jobs(d, options)
    stop = stop or threading.Event()
    for _exe, args, saves, _after in jobs:
        os.makedirs(saves, exist_ok=True)        # (the port makes ws_cache/ inside, not the card folder itself)
        if "--ach-scenes-make" in args:          # (made again: a picture left from an earlier run never stays)
            shutil.rmtree(os.path.join(saves, "ach_scenes"), ignore_errors=True)
    procs, lock = set(), threading.Lock()
    done, failed = [0], [0]
    n = workers or max(1, min(4, (os.cpu_count() or 2) // 2))

    def one(job):
        """Runs one job and counts it."""
        ok = _run_job(job[1], os.path.join(d, PORT_DIR), procs, lock, stop)
        if job[3]:                               # a file made under another name: in place only when whole
            try:
                os.replace(*job[3]) if ok else os.remove(job[3][0])
            except OSError:
                ok = False
        with lock:
            done[0] += 1
            failed[0] += not ok
        if progress:
            progress(done[0], len(jobs))
    if progress:
        progress(0, len(jobs))
    try:
        with ThreadPoolExecutor(n) as pool:
            list(pool.map(one, jobs))
    finally:
        with lock:
            stop.set()
            for p in list(procs):
                try:
                    p.kill()
                except OSError:
                    pass
    return failed[0], len(jobs)


# ---- options: TombiPort/steam_hook.ini, read by the hook each time a game starts
def _ini(d):
    out = {}
    try:
        with open(os.path.join(d, PORT_DIR, INI), encoding="utf-8") as f:
            for line in f:
                k, _, v = line.partition("=")
                out[k.strip()] = v.strip()
    except OSError:
        pass
    return out


# --internal-res factors offered (6x: 1440p, 8x: 1920 lines, for 4K screens); 4 stays the default
RES_CHOICES = ("1", "2", "3", "4", "6", "8")
# the port's graphics options (docs/PORT.md "Graphics options"): --crt, --aa, --texture-filter; "off" first
CRT_CHOICES = ("off", "scanlines", "aperture", "tv")
AA_CHOICES = ("off", "fxaa", "ssaa")
TF_CHOICES = ("off", "bilinear", "3d")
# --fps (docs/PORT.md "High frame rates"): auto = the screen's rate, the in-between pictures interpolated (the PAL
# game's 50 steps a second jerk on a 60 Hz screen otherwise: the Steam forum's "stuttering"); off = one per step
FPS_CHOICES = ("auto", "off")


def get_options(d):
    """{'wide', 'spanish', 'gfx', 'videos', 'fixvid', 'ach', 'res', 'prompts', 'lang'}: the ini's, or the defaults before the first patch."""
    s = _ini(d)
    res = s.get("internal_res", "4")
    return {"wide": s.get("aspect", "auto") != "4:3",
            "spanish": s.get("spanish", "1") != "0",
            "gfx": s.get("gfx", "1") != "0",
            "videos": s.get("videos") if s.get("videos") in VIDEOS else "hd",
            "fixvid": s.get("fix_videos", "0") != "0",
            "ach": s.get("achievement_popup", "1") != "0",
            "fastload": s.get("fast_load", "0") != "0",
            "vsync": s.get("vsync", "1") != "0",
            "sqpix": s.get("square_pixels", "0") != "0",
            "res": int(res) if res in RES_CHOICES else 4,
            "prompts": s.get("prompts") if s.get("prompts") in PROMPTS else "auto",
            "lang": s.get("language") if s.get("language") in LANG_CODES else "auto",
            "crt": s.get("crt") if s.get("crt") in CRT_CHOICES else "off",
            "aa": s.get("aa") if s.get("aa") in AA_CHOICES else "off",
            "tf": s.get("texture_filter") if s.get("texture_filter") in TF_CHOICES else "off",
            "fps": s.get("fps") if s.get("fps") in FPS_CHOICES else "auto",
            "shader": s.get("shader") or "off"}


def set_options(d, wide=True, spanish=True, gfx=True, videos="hd", res=4, prompts=None, lang=None,
                fixvid=False, ach=True, fastload=False, crt="off", aa="off", tf="off", fps="auto", shader="off", vsync=True, sqpix=False):
    """lang None: the language Limited Run's menu last wrote stays.  shader: a RetroArch preset ("off", "cur:<id>"
    or a path in the pack), its parameters from shader_settings.json."""
    if lang is None:
        lang = get_options(d)["lang"]
    path = os.path.join(d, PORT_DIR, INI)
    text = ("# written by the Steam patcher (tools/steam_patcher.py), read by version.dll (port2/steam/lrg_hook.c)\n"
            "mode=%s\naspect=%s\ninternal_res=%d\nspanish=%d\ngfx=%d\nvideos=%s\nfix_videos=%d\nprompts=%s\n"
            "language=%s\nachievement_popup=%d\nfast_load=%d\ncrt=%s\naa=%s\ntexture_filter=%s\nfps=%s\nvsync=%d\nsquare_pixels=%d\n"
            % ("port", "auto" if wide else "4:3", res if str(res) in RES_CHOICES else 4, bool(spanish), bool(gfx),
               videos if videos in VIDEOS else "hd", bool(fixvid),
               prompts if prompts in PROMPTS else "auto", lang if lang in LANG_CODES else "auto", bool(ach), bool(fastload),
               crt if crt in CRT_CHOICES else "off", aa if aa in AA_CHOICES else "off", tf if tf in TF_CHOICES else "off",
               fps if fps in FPS_CHOICES else "auto", bool(vsync), bool(sqpix)))
    text += shader_ini(d, shader)
    try:
        with open(path + ".new", "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        os.replace(path + ".new", path)
    except PermissionError as e:
        raise PatchError(tr("err.busy", INI)) from e


# ---- RetroArch shaders (tools/shader_presets.py, as the PC launcher's Filters page): libretro's GLSL pack downloaded
# by the player into TombiPort/shaders/glsl (GPL: never in the patcher), the chosen preset and its parameters in the
# ini for the hook (shader_preset= the file relative to TombiPort, shader_params= NAME=VALUE;...: --shader,
# --shader-param), the favourites and each preset's own parameter values in TombiPort/shader_settings.json
SHADER_SETTINGS = "shader_settings.json"
# the previews: one native frame of the player's own game, Village of All Beginnings (debug area select 0:0, as the
# launchers), then each preset through --shader-preview at 3x; the Rev 0 game first (the European disc, 320 x 256),
# else the USA one (320 x 240)
SH_PREVIEW_SIZE = {"rev0": (960, 768), "usa": (960, 720)}


def shader_valid(choice):
    """a choice that may go in the ini and on a command line: "off", "cur:<id>" or a .glslp path inside the pack"""
    if choice == "off":
        return True
    if choice.startswith("cur:"):
        return choice[4:] in SHP.CURATED_IDS
    p = choice.replace("\\", "/")
    return (p.endswith((".glslp", ".slangp")) and not p.startswith("/") and ".." not in p.split("/") and ":" not in p
            and re.fullmatch(r"[A-Za-z0-9_./ +()-]+", p) is not None)


def shader_settings(d):
    """{'favs': [choice...], 'params': {choice: {name: value}}, 'sel': the preset kept while the switch is off}"""
    try:
        with open(os.path.join(d, PORT_DIR, SHADER_SETTINGS), encoding="utf-8") as f:
            s = json.load(f)
    except (OSError, ValueError):
        s = {}
    favs = [x for x in s.get("favs") or [] if isinstance(x, str) and x != "off" and shader_valid(x)]
    params = {k: {n: float(v) for n, v in (p or {}).items() if re.fullmatch(r"\w+", n) and isinstance(v, (int, float))}
              for k, p in (s.get("params") or {}).items() if isinstance(k, str) and isinstance(p, dict)}
    sel = s.get("sel") if isinstance(s.get("sel"), str) and s.get("sel") != "off" and shader_valid(s.get("sel")) else ""
    return {"favs": favs, "params": params, "sel": sel}


def save_shader_settings(d, s):
    """Saves the shader options."""
    path = os.path.join(d, PORT_DIR, SHADER_SETTINGS)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".new", "w", encoding="utf-8", newline="\n") as f:
        json.dump({"favs": s.get("favs") or [], "params": s.get("params") or {}, "sel": s.get("sel") or ""}, f, indent=1)
    os.replace(path + ".new", path)


def shader_ini(d, choice):
    """the ini's shader lines: the choice (the patcher's), the preset file and parameter values (the hook's)"""
    port = os.path.join(d, PORT_DIR)
    if not shader_valid(choice or "off"):
        choice = "off"
    preset, args = (None, []) if choice == "off" else \
        SHP.port_preset(port, choice, shader_settings(d)["params"].get(choice))
    rel = os.path.relpath(preset, port) if preset else ""
    if rel.startswith("..") or '"' in rel:
        rel, args = "", []
    vals = [args[i + 1] for i in range(0, len(args), 2)]
    return "shader=%s\nshader_preset=%s\nshader_params=%s\n" % (choice, rel, ";".join(vals))


def shader_preview_game(d):
    """(program, disc, card folder, extra arguments) of the game the previews are drawn from, or None (not patched)"""
    port = os.path.join(d, PORT_DIR)
    for exe, car, sub, extra in WS_GAMES:
        exe, disc = os.path.join(port, exe), os.path.join(d, "assets", "data", car)
        if os.path.isfile(exe) and os.path.isfile(disc):
            return exe, disc, os.path.join(port, "saves", sub), list(extra), SH_PREVIEW_SIZE[sub]
    return None


def shader_source_cmd(game, out_dir):
    """Command that saves the frame used for the previews."""
    exe, disc, saves, extra, _size = game
    return [exe, "--disc", disc, "--headless", "--save-dir", saves, "--cache-dir", saves] + extra + \
        ["--frames", str(SHP.SOURCE_FRAME), "--skip-movies", "--poke", "900:IS_DEBUG_MODE_ENABLED:1",
         "--poke", "1250:GAME:0:2", "--poke", "1250:GAME+2:0:2", "--pad-script", "1000:start,1300:circle:3",
         "--dump-frames", out_dir, "--dump-every", str(SHP.SOURCE_FRAME), "--dump-from", str(SHP.SOURCE_FRAME)]


def shader_preview(d, choice, params, out):
    """Draws the preview of a choice into out (PNG); the still first if it is not there.  True when made."""
    game = shader_preview_game(d)
    if not game:
        return False
    port = os.path.join(d, PORT_DIR)
    pdir = SHP.previews_dir(port)
    os.makedirs(pdir, exist_ok=True)
    env = dict(os.environ, SDL_AUDIODRIVER="dummy")
    flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    src = SHP.source_frame_path(pdir)
    if not os.path.isfile(src):
        subprocess.run(shader_source_cmd(game, pdir), cwd=port, env=dict(env, SDL_VIDEODRIVER="dummy"), timeout=180,
                       capture_output=True, creationflags=flags)
        if not os.path.isfile(src):
            return False
    preset, pargs = SHP.port_preset(port, choice, params) if choice != "off" else (None, [])
    if choice != "off" and not preset:
        return False
    cmd = SHP.preview_cmd(game[0], ["--disc", game[1]], preset, pargs, src, out, size=game[4])
    r = subprocess.run(cmd, cwd=port, env=env, timeout=180, capture_output=True, creationflags=flags)
    return r.returncode == 0 and os.path.isfile(out)


def restore(d, remove_port=False):
    """Puts the original game back."""
    hook = os.path.join(d, HOOK)
    if _mark_version(hook, HOOK_MARK) is not None:
        try:
            os.remove(hook)
        except PermissionError as e:
            raise PatchError(tr("err.busy", HOOK) if os.access(d, os.W_OK) else tr("err.perm")) from e
    _undo_bridge(d)
    if remove_port:
        shutil.rmtree(os.path.join(d, PORT_DIR), ignore_errors=True)


def is_admin():
    """Tells whether the program has administrator rights."""
    try:
        return bool(ctypes.windll.shell32.IsUserAnAdmin())
    except (AttributeError, OSError):
        return True


def relaunch_elevated(args):
    """Windows: the same patcher again, elevated (UAC prompt), with args; True if it started."""
    exe = sys.executable
    params = " ".join('"%s"' % a for a in ([] if getattr(sys, "frozen", False) else [os.path.abspath(__file__)]) + args)
    return ctypes.windll.shell32.ShellExecuteW(None, "runas", exe, params, None, 1) > 32


# ---- the window
FLAGS = ("fr", "de", "it", "nl", "es", "pt", "se", "dk")   # the redrawn graphics' languages (--lang 1-8); names: tr("lang.*")


def icon_path():
    """The patcher's icon (the Android app's pig nose, tools/icons/steam_patcher.ico), bundled or in the checkout."""
    for base in (getattr(sys, "_MEIPASS", None), os.path.dirname(os.path.abspath(__file__))):
        p = base and os.path.join(base, "icons", "steam_patcher.ico")
        if p and os.path.isfile(p):
            return p
    return None


def flag_pixmap(code, QPixmap, QPainter, QColor, QRect, Qt, w=24, h=16):
    """A small flag drawn with plain shapes (no picture files), at twice the size for sharp high-DPI screens."""
    k = 2
    pm = QPixmap(w * k, h * k)
    pm.fill(Qt.transparent)
    p = QPainter(pm)
    p.setRenderHint(QPainter.Antialiasing)
    W, H = w * k, h * k

    def rect(x0, y0, x1, y1, col):
        """Fills a rectangle."""
        p.fillRect(QRect(round(x0 * W), round(y0 * H), round(x1 * W) - round(x0 * W), round(y1 * H) - round(y0 * H)),
                   QColor(col))
    if code == "fr":
        rect(0, 0, 1 / 3, 1, "#0055A4"), rect(1 / 3, 0, 2 / 3, 1, "#FFFFFF"), rect(2 / 3, 0, 1, 1, "#EF4135")
    elif code == "it":
        rect(0, 0, 1 / 3, 1, "#009246"), rect(1 / 3, 0, 2 / 3, 1, "#FFFFFF"), rect(2 / 3, 0, 1, 1, "#CE2B37")
    elif code == "de":
        rect(0, 0, 1, 1 / 3, "#000000"), rect(0, 1 / 3, 1, 2 / 3, "#DD0000"), rect(0, 2 / 3, 1, 1, "#FFCE00")
    elif code == "es":
        rect(0, 0, 1, 1 / 4, "#AA151B"), rect(0, 1 / 4, 1, 3 / 4, "#F1BF00"), rect(0, 3 / 4, 1, 1, "#AA151B")
    elif code == "nl":
        rect(0, 0, 1, 1 / 3, "#AE1C28"), rect(0, 1 / 3, 1, 2 / 3, "#FFFFFF"), rect(0, 2 / 3, 1, 1, "#21468B")
    elif code in ("se", "dk"):      # Nordic crosses
        bg, cross = ("#006AA7", "#FECC00") if code == "se" else ("#C8102E", "#FFFFFF")
        rect(0, 0, 1, 1, bg), rect(5 / 16, 0, 7 / 16, 1, cross), rect(0, 3 / 8, 1, 5 / 8, cross)
    elif code == "pt":
        rect(0, 0, 2 / 5, 1, "#006600"), rect(2 / 5, 0, 1, 1, "#FF0000")
        p.setPen(Qt.NoPen)
        p.setBrush(QColor("#FFE000"))
        r = H * 0.27
        p.drawEllipse(round(W * 2 / 5 - r), round(H / 2 - r), round(2 * r), round(2 * r))
    p.setPen(QColor(0, 0, 0, 70))
    p.setBrush(Qt.NoBrush)
    p.drawRect(0, 0, W - 1, H - 1)
    p.end()
    pm.setDevicePixelRatio(k)
    return pm


# the shader previews (as the PC launcher): the still drawn at 3x (960 x 768 or 720), the tiles show a part of it at
# 0.4x (Tombi and the sign), the big preview another part at 1:1 (as on a screen at 3x), sized to the tab
SH_TILE = (40, 380, 400, 320)
SH_TILE_SCALE = 0.4
SH_BIG = (40, 300, 520, 400)
SH_EXTRA_H = 220      # the window this much taller while the Shaders tab is shown


class ShadersTab:
    """The Shaders tab: download of libretro's pack, the recommended presets and the favourites as tiles with previews
    of the player's own game, every preset of the pack in a list, the chosen one's parameters as sliders (kept per
    preset in shader_settings.json).  The choice is written to the ini by Patch, as every other option."""

    def __init__(self, grid, path_edit, info, window):
        from PySide6.QtCore import Qt, QTimer
        from PySide6.QtWidgets import QHBoxLayout, QLabel, QProgressBar, QPushButton, QScrollArea, QVBoxLayout, QWidget
        self.path, self.window = path_edit, window
        self.on = False
        self.cur, self.settings, self.enabled, self.base_h, self.on_tab = "off", {"favs": [], "params": {}}, False, None, False
        self.jobs, self.busy, self.tiles, self.fav_tiles, self.loaded_for = [], False, {}, {}, None
        outer = QWidget()
        grid.addWidget(outer, 0, 0, 1, 3)
        grid.setRowStretch(0, 1)
        grid.setContentsMargins(0, 0, 0, 0)
        ov = QVBoxLayout(outer)
        ov.setContentsMargins(0, 0, 0, 0)
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        scroll.setFrameShape(scroll.Shape.NoFrame)
        scroll.setHorizontalScrollBarPolicy(Qt.ScrollBarAlwaysOff)
        ov.addWidget(scroll)
        inner = QWidget()
        scroll.setWidget(inner)
        self.scroll = scroll
        v = QVBoxLayout(inner)
        v.setContentsMargins(14, 12, 14, 12)
        v.setSpacing(8)
        # the switch first, on its own (the user, 2026-12-22): off hides everything else of the shaders and keeps
        # the chosen preset
        from PySide6.QtWidgets import QCheckBox
        self.on_box = QCheckBox(tr("sh.on"))
        self.on_box.setEnabled(False)
        self.on_box.toggled.connect(self.switch)
        v.addWidget(self.on_box)
        self.hint = QLabel(tr("sh.hint", tr("patch")))
        self.hint.setWordWrap(True)
        v.addWidget(self.hint)
        self.dl_row = QWidget()
        row = QHBoxLayout(self.dl_row)
        row.setContentsMargins(0, 0, 0, 0)
        self.dl = QPushButton()
        self.dl.clicked.connect(self.download)
        self.dl_lbl = QLabel("")
        self.dl_lbl.setStyleSheet("color: #6b6b6b;")
        self.dl_lbl.setWordWrap(True)
        row.addWidget(self.dl)
        row.addWidget(self.dl_lbl, 1)
        v.addWidget(self.dl_row)
        self.hari_row = QWidget()            # Hari's 1080p presets: a small download of its own, once the pack is there
        row = QHBoxLayout(self.hari_row)
        row.setContentsMargins(0, 0, 0, 0)
        self.hari = QPushButton(tr("hari.btn"))
        self.hari.clicked.connect(lambda: self.download(hari=True))
        lab = QLabel(tr("hari.hint"))
        lab.setStyleSheet("color: #6b6b6b;")
        lab.setWordWrap(True)
        row.addWidget(self.hari)
        row.addWidget(lab, 1)
        v.addWidget(self.hari_row)
        self.bar = QProgressBar()
        self.bar.setVisible(False)
        v.addWidget(self.bar)
        self.body = QWidget()
        v.addWidget(self.body)
        v.addStretch(1)
        self._build_body(QVBoxLayout(self.body))
        self.timer = QTimer(window)          # the worker threads' results, taken in the window's thread
        self.timer.timeout.connect(self._poll)
        self.timer.start(150)
        self.inbox = []
        self.param_timer = QTimer(window)
        self.param_timer.setSingleShot(True)
        self.param_timer.timeout.connect(lambda: self.want(self.eff(), True))

    def _title(self, text):
        """Creates a title."""
        from PySide6.QtWidgets import QLabel
        t = QLabel(text)
        t.setStyleSheet("font-weight: 600; margin-top: 6px;")
        return t

    def _tile(self, choice, text, tip):
        """Creates a shader's tile."""
        from PySide6.QtCore import QSize, Qt
        from PySide6.QtWidgets import QToolButton
        tb = QToolButton()
        tb.setCheckable(True)
        tb.setAutoExclusive(False)
        tb.setToolButtonStyle(Qt.ToolButtonTextUnderIcon)
        tw, th = int(SH_TILE[2] * SH_TILE_SCALE), int(SH_TILE[3] * SH_TILE_SCALE)
        tb.setIconSize(QSize(tw, th))
        tb.setFixedSize(tw + 12, th + 44)
        tb.setText(text)
        tb.setToolTip(tip)
        tb.setCursor(Qt.PointingHandCursor)
        tb.setStyleSheet("QToolButton { border: 1px solid #c9ccd3; border-radius: 6px; padding: 4px; background: #fafafa; }"
                         "QToolButton:hover { border-color: #1565c0; }"
                         "QToolButton:checked { border: 2px solid #1565c0; background: #e3eefb; }")
        tb.clicked.connect(lambda _=False, ch=choice: self.pick(ch))
        return tb

    def _build_body(self, b):
        """Creates the shader options."""
        from PySide6.QtCore import Qt
        from PySide6.QtWidgets import QComboBox, QGridLayout, QHBoxLayout, QLabel, QPushButton
        b.setContentsMargins(0, 0, 0, 0)
        b.setSpacing(8)
        b.addWidget(self._title(tr("sh.cur")))
        g = QGridLayout()
        g.setHorizontalSpacing(8)
        g.setVerticalSpacing(8)
        for i, cid in enumerate(SHP.CURATED_IDS):
            choice = "cur:" + cid
            heavy = next((x["heavy"] for x in SHP.CURATED if x["id"] == cid), 0)
            tb = self._tile(choice, tr("sh." + cid) + "\n" + (tr("heavy.%d" % heavy) if heavy else " "), tr("shd." + cid))
            g.addWidget(tb, i // 3, i % 3, Qt.AlignLeft)
            self.tiles[choice] = tb
        b.addLayout(g)
        b.addWidget(self._title(tr("sh.fav")))
        self.fav_grid = QGridLayout()
        self.fav_grid.setHorizontalSpacing(8)
        self.fav_grid.setVerticalSpacing(8)
        self.fav_grid.setColumnStretch(3, 1)                # (one or two favourites stay at the left, as the tiles above)
        b.addLayout(self.fav_grid)
        self.fav_none = QLabel(tr("sh.favnone"))
        self.fav_none.setWordWrap(True)
        self.fav_none.setStyleSheet("color: #6b6b6b;")
        b.addWidget(self.fav_none)
        b.addWidget(self._title(tr("sh.all")))
        self.all = QComboBox()
        self.all.setMaxVisibleItems(24)
        self.all.activated.connect(self._all_picked)
        b.addWidget(self.all)
        row = QHBoxLayout()
        self.desc = QLabel("")
        self.desc.setWordWrap(True)
        self.desc.setStyleSheet("color: #6b6b6b;")
        self.fav_btn = QPushButton()
        self.fav_btn.clicked.connect(self.fav_toggle)
        row.addWidget(self.desc, 1)
        row.addWidget(self.fav_btn, 0, Qt.AlignTop)
        b.addLayout(row)
        b.addWidget(self._title(tr("sh.prev")))
        self.prev = QLabel()
        self.prev.setFixedSize(SH_BIG[2], SH_BIG[3])
        self.prev.setAlignment(Qt.AlignCenter)
        self.prev.setWordWrap(True)
        self.prev.setStyleSheet("background: #1b1b1b; color: #d0d0d0; border-radius: 4px;")
        b.addWidget(self.prev)
        self.params_title = self._title(tr("sh.params"))
        b.addWidget(self.params_title)
        self.params = QGridLayout()
        self.params.setHorizontalSpacing(8)
        self.params.setVerticalSpacing(2)
        self.params.setColumnStretch(1, 1)
        b.addLayout(self.params)
        row = QHBoxLayout()
        row.addStretch(1)
        self.reset = QPushButton(tr("sh.reset"))
        self.reset.clicked.connect(self.reset_params)
        row.addWidget(self.reset)
        b.addLayout(row)

    # ---- state
    def d(self):
        return self.path.text()

    def port(self):
        """Folder of the port inside the game."""
        return os.path.join(self.d(), PORT_DIR)

    def choice(self):
        """what Patch writes in the ini: the chosen preset with the switch on, else off."""
        return self.cur if self.on and self.cur != "off" and shader_valid(self.cur) else "off"

    def load(self, choice):
        """the ini's choice and the settings file of the folder shown (refresh()); with the switch off the ini says
        "off" and the settings file keeps the chosen preset ("sel")"""
        self.settings = shader_settings(self.d())
        self.on = choice != "off" and shader_valid(choice)
        self.cur = choice if self.on else (self.settings.get("sel") or "off")
        self.loaded_for = self.d()

    def enable(self, ok):
        """Enables the shader options."""
        self.enabled = ok
        self.body.setEnabled(ok)
        self.on_box.setEnabled(ok)
        self.sync()

    def shown(self, on=True):
        """the tab shown (the window taller while it shows the shaders: the other tabs keep their own height) or left"""
        if on and self.base_h is None:
            self.base_h = self.window.height()
        self.on_tab = on
        if on:
            self.sync()
        self._fit()

    def _fit(self):
        """Adjusts the window's height."""
        from PySide6.QtCore import QTimer
        if self.base_h is None:
            return
        tall = self.on_tab and not self.body.isHidden()
        QTimer.singleShot(0, lambda: self.window.resize(self.window.width(), self.base_h + (SH_EXTRA_H if tall else 0)))

    def ready(self):
        """Tells whether there is a game with the shader pack."""
        return bool(self.d()) and SHP.pack_ready(self.port())

    def save(self):
        """Saves the options."""
        try:
            save_shader_settings(self.d(), self.settings)
        except OSError:
            pass             # (not patched yet and no write permission: kept for this session; Patch writes the ini)

    def sync(self):
        """Refreshes the controls."""
        ready = self.ready()
        on = self.on and self.cur != "off"
        self.on_box.blockSignals(True)
        self.on_box.setChecked(on)
        self.on_box.blockSignals(False)
        self.dl_row.setVisible(on)
        self.dl.setText(tr("sh.redl" if ready else "sh.dl"))
        patched = bool(self.d()) and shader_preview_game(self.d()) is not None
        self.hint.setText(tr("sh.hint", tr("repatch" if patched else "patch")))
        self.dl.setEnabled(self.enabled and patched and not self.bar.isVisible())
        if not patched:                      # (the pack goes into TombiPort/, the previews need the port)
            self.dl_lbl.setText(tr("sh.needpatch") if self.d() else "")
        elif self.dl_lbl.text() == tr("sh.needpatch"):
            self.dl_lbl.setText("")
        self.body.setVisible(ready and patched and on)
        hari = ready and SHP.hari_ready(self.port())
        self.hari_row.setVisible(ready and patched and on and not hari)
        self.hari.setEnabled(self.enabled and not self.bar.isVisible())
        self._fit()
        if not (ready and patched and on):
            return
        port = self.port()
        if self.cur != "off" and not all(os.path.isfile(p) for p in SHP.resolve(port, self.cur)[0] or [""]):
            self.cur = "off"
        presets = SHP.list_presets(port)
        self.all.blockSignals(True)
        self.all.clear()
        self.all.addItem(tr("sh.allpick", len(presets)), "")
        for p in presets:
            self.all.addItem(SHP.preset_name(p), p)
        self.all.setCurrentIndex(max(self.all.findData(self.cur), 0))
        self.all.blockSignals(False)
        for ch, tb in self.tiles.items():
            tb.setChecked(ch == self.cur)
            tb.setVisible(hari or not ch.startswith("cur:hari_"))
        self._favs_build()
        self.desc.setText(tr("shd." + (self.cur[4:] if self.cur != "off" else "off")) if self.cur.startswith("cur:")
                          or self.cur == "off" else self.cur)
        self._params_build()
        for ch in list(self.tiles) + list(self.fav_tiles):
            if hari or not ch.startswith("cur:hari_"):
                self.want(ch, False)
        self.want(self.eff(), True)

    def name(self, choice):
        """Name of a shader."""
        if choice.startswith("cur:"):
            return tr("sh." + choice[4:])
        return SHP.preset_name(choice.rsplit("/", 1)[-1])

    def _favs_build(self):
        """Creates the tiles of the favourite shaders."""
        from PySide6.QtCore import Qt
        for tb in self.fav_tiles.values():
            self.fav_grid.removeWidget(tb)
            tb.deleteLater()
        self.fav_tiles = {}
        port = self.port()
        favs = [x for x in self.settings["favs"] if SHP.resolve(port, x)[0]
                and all(os.path.isfile(p) for p in SHP.resolve(port, x)[0])]   # (still in the pack)
        for i, ch in enumerate(favs):
            tb = self._tile(ch, self.name(ch) + "\n ", ch if not ch.startswith("cur:") else tr("shd." + ch[4:]))
            tb.setChecked(ch == self.cur)
            self.fav_grid.addWidget(tb, i // 3, i % 3, Qt.AlignLeft)
            self.fav_tiles[ch] = tb
        self.fav_none.setVisible(not favs)
        self.fav_btn.setVisible(self.cur != "off")
        self.fav_btn.setText(tr("sh.unfav" if self.cur in favs else "sh.addfav"))

    def fav_toggle(self):
        """Adds the shader to the favourites, or removes it."""
        if self.cur == "off":
            return
        favs = self.settings["favs"]
        favs.remove(self.cur) if self.cur in favs else favs.append(self.cur)
        self.save()
        self.sync()

    def pick(self, choice):
        """Chooses a shader."""
        self.cur, self.on = choice, True       # (choosing one turns the switch on)
        self.settings["sel"] = choice
        self.save()
        self.sync()

    def eff(self):
        """the preset the game will use (the big preview shows it): the chosen one with the switch on, else off."""
        return self.cur if self.on else "off"

    def switch(self, on):
        """Turns the shader on or off."""
        self.on = bool(on)
        if on and self.cur == "off":              # nothing chosen yet: the first recommended one
            self.cur = self.settings["sel"] = "cur:" + SHP.CURATED_IDS[0]
            self.save()
        self.sync()

    def _all_picked(self, i):
        """Chooses a shader from the full list."""
        p = self.all.itemData(i)
        if p:
            self.pick(p)

    def user_params(self, choice=None):
        """Values that the user changed in a shader."""
        return dict(self.settings["params"].get(choice or self.cur) or {})

    def _params_build(self):
        """Creates the sliders of the shader's values."""
        from PySide6.QtCore import Qt
        from PySide6.QtWidgets import QLabel, QSlider
        while self.params.count():
            it = self.params.takeAt(0)
            if it.widget():
                it.widget().deleteLater()
        paths, cur = SHP.resolve(self.port(), self.cur)
        plist = SHP.parameters(paths) if paths else []
        user = self.user_params()
        self.reset.setEnabled(bool(plist))
        self.params_title.setVisible(self.cur != "off")
        self.reset.setVisible(self.cur != "off")
        if not plist:
            lab = QLabel(tr("sh.noparams") if self.cur != "off" else "")
            lab.setStyleSheet("color: #6b6b6b;")
            self.params.addWidget(lab, 0, 0, 1, 3)
            return
        r = 0
        for pname, label, dflt, lo, hi, step in plist:
            if hi <= lo:                                     # a heading ("=== GEOMETRY ===")
                h = QLabel(label.strip(" =-[]#"))
                h.setStyleSheet("color: #6b6b6b;")
                self.params.addWidget(h, r, 0, 1, 3)
                r += 1
                continue
            val = float(user.get(pname, cur.get(pname, dflt)))
            n = max(1, int(round((hi - lo) / step))) if step > 0 else 100
            sl = QSlider(Qt.Horizontal)
            sl.setRange(0, n)
            sl.setValue(int(round((val - lo) / (hi - lo) * n)))
            vl = QLabel("%g" % val)
            vl.setMinimumWidth(44)
            lab = QLabel(label or pname)
            lab.setToolTip(pname)
            lab.setMaximumWidth(250)

            def moved(k, pname=pname, lo=lo, hi=hi, n=n, vl=vl):
                """Changes a value of the shader."""
                x = round(lo + (hi - lo) * k / n, 6)
                vl.setText("%g" % x)
                self.settings["params"].setdefault(self.cur, {})[pname] = x
                self.save()
                self.param_timer.start(700)
            sl.valueChanged.connect(moved)
            self.params.addWidget(lab, r, 0)
            self.params.addWidget(sl, r, 1)
            self.params.addWidget(vl, r, 2)
            r += 1

    def reset_params(self):
        """Puts the shader's values back to their defaults."""
        self.settings["params"].pop(self.cur, None)
        self.save()
        self._params_build()
        self.want(self.eff(), True)

    # ---- the download (a worker thread; its news through self.inbox)
    def download(self, _checked=False, hari=False):
        port = self.port()
        try:
            os.makedirs(os.path.join(port, "shaders"), exist_ok=True)
        except OSError:
            from PySide6.QtWidgets import QMessageBox
            QMessageBox.warning(self.window, tr("title"), tr("err.perm"))
            return
        self.dl.setEnabled(False)
        self.hari.setEnabled(False)
        self.bar.setVisible(True)
        self.bar.setRange(0, 0)

        def prog(done, total):
            """Notes the progress of the download."""
            self.inbox.append(("prog", done, total))

        def work():
            """Worker thread: downloads the shaders."""
            try:
                (SHP.download_hari if hari else SHP.download_pack)(port, prog)
                _let_users_write(os.path.join(port, "shaders"))
                self.inbox.append(("dl", tr("sh.ok", len(SHP.list_presets(port)))))
            except Exception as e:            # (network, disk, a bad zip: said beside the button)
                self.inbox.append(("dl", tr("sh.fail", e)))
        threading.Thread(target=work, daemon=True).start()

    def _poll(self):
        """Shows what the worker threads have sent."""
        while self.inbox:
            m = self.inbox.pop(0)
            if m[0] == "prog":
                done, total = m[1], m[2]
                if total:
                    self.bar.setRange(0, 1000)
                    self.bar.setValue(int(done * 1000 / total))
                self.dl_lbl.setText(tr("sh.dling", "%d %%" % (done * 100 // total) if total else "%.1f MB" % (done / 1e6)))
            elif m[0] == "dl":
                self.bar.setVisible(False)
                self.dl_lbl.setText(m[1])
                self.sync()
            elif m[0] == "prev":
                self.busy = False
                _, choice, big, out = m
                if out:
                    self.show_preview(choice, big, out)
                elif big and choice == self.eff():
                    self.prev.setText(tr("sh.prevfail"))
                self._next()

    # ---- previews: the still of the player's game made once, then each choice (shader_preview)
    def want(self, choice, big):
        params = self.user_params(choice) if big else {}
        out = os.path.join(SHP.previews_dir(self.port()), SHP.preview_key(choice, params) + ".png")
        if os.path.isfile(out):
            self.show_preview(choice, big, out)
            return
        if not shader_preview_game(self.d()):
            if big:
                self.prev.setText(tr("sh.noprev"))
            return
        if big:
            self.prev.setText(tr("sh.busy"))
        self.jobs = [j for j in self.jobs if not (j[1] and big) and j[3] != out]   # (only the latest big one)
        self.jobs.append((choice, big, params, out))
        self._next()

    def _next(self):
        """Makes the next preview of the queue."""
        if self.busy or not self.jobs:
            return
        choice, big, params, out = self.jobs.pop(0)
        self.busy = True
        d = self.d()

        def work():
            """Worker thread: draws the preview."""
            try:
                ok = shader_preview(d, choice, params, out)
            except (OSError, subprocess.SubprocessError):
                ok = False
            self.inbox.append(("prev", choice, big, out if ok else None))
        threading.Thread(target=work, daemon=True).start()

    def show_preview(self, choice, big, path):
        """Shows a preview."""
        from PySide6.QtCore import QRect, Qt
        from PySide6.QtGui import QIcon, QPixmap
        pm = QPixmap(path)
        if pm.isNull():
            return
        if not big:
            tile = pm.copy(QRect(*SH_TILE)).scaled(int(SH_TILE[2] * SH_TILE_SCALE), int(SH_TILE[3] * SH_TILE_SCALE),
                                                   Qt.KeepAspectRatio, Qt.SmoothTransformation)
            for tb in (self.tiles.get(choice), self.fav_tiles.get(choice)):
                if tb is not None:
                    tb.setIcon(QIcon(tile))
        elif choice == self.eff():
            self.prev.setPixmap(pm.copy(QRect(*SH_BIG)))   # (1:1: the filter as it looks on a screen at 3x)


def gui(start_dir=None, pregen_now=False):
    """Opens the patcher's window."""
    from PySide6.QtCore import QRect, Qt, QTimer
    from PySide6.QtGui import QColor, QFont, QFontDatabase, QIcon, QPainter, QPixmap
    from PySide6.QtWidgets import (QApplication, QCheckBox, QComboBox, QFileDialog, QHBoxLayout, QLabel, QLineEdit,
                                   QMessageBox, QProgressDialog, QPushButton, QStyleFactory, QTabWidget, QGridLayout,
                                   QVBoxLayout, QWidget)
    if os.name == "nt":       # its own taskbar button and icon (not python's, nor none)
        try:
            ctypes.windll.shell32.SetCurrentProcessExplicitAppUserModelID("TombiPort.SteamPatcher")
        except (AttributeError, OSError):
            pass
    app = QApplication.instance() or QApplication(sys.argv)
    if ui_language() != "en":   # Qt's own words (OK, Cancel…) in the same language, when Qt has them
        from PySide6.QtCore import QLibraryInfo, QTranslator
        qt_tr = QTranslator(app)
        if qt_tr.load("qtbase_" + ui_language(), QLibraryInfo.path(QLibraryInfo.TranslationsPath)):
            app.installTranslator(qt_tr)
    app.setStyle(QStyleFactory.create("Fusion"))
    ico = icon_path()
    if ico:
        app.setWindowIcon(QIcon(ico))
    f = QFont(app.font())
    if os.name == "nt":
        fams = set(QFontDatabase.families())
        for fam in (("Yu Gothic UI", "Meiryo UI") if ui_language() == "ja" else ()) + ("Segoe UI Variable Text", "Segoe UI"):
            if fam in fams:
                f.setFamily(fam)
                break
    f.setPointSizeF(10)
    app.setFont(f)

    w = QWidget()

    def rich_tip(key):
        """the text as a tooltip that wraps (a plain one is one long line per paragraph)"""
        import html
        return "<p style='width: 380px'>%s</p>" % html.escape(tr(key)).replace("\n", "<br>")

    def info(key):
        """a round "i" mark whose text shows when the mouse rests on it"""
        b = QLabel("i")
        b.setFixedSize(20, 20)
        b.setAlignment(Qt.AlignCenter)
        b.setToolTip(rich_tip(key))
        b.setStyleSheet("QLabel { border: 1px solid #1565c0; border-radius: 10px; color: #1565c0; "
                        "font-weight: bold; font-style: italic; font-family: Georgia, serif; }"
                        "QLabel:disabled { border-color: #b0b0b0; color: #b0b0b0; }")
        return b

    def with_info(widget, key, indent=0):
        """Adds a control with a button that explains it."""
        row = QHBoxLayout()
        row.setSpacing(6)
        if indent:
            row.addSpacing(indent)
        widget.setToolTip(rich_tip(key))
        row.addWidget(widget)
        row.addWidget(info(key))
        row.addStretch(1)
        return row
    w.setWindowTitle(tr("title"))
    w.setFixedWidth(620)
    v = QVBoxLayout(w)
    v.setContentsMargins(22, 20, 22, 20)
    v.setSpacing(12)
    head = QLabel(tr("title"))
    hf = QFont(f)
    hf.setPointSizeF(15)
    hf.setBold(True)
    head.setFont(hf)
    v.addWidget(head)
    irow = QHBoxLayout()           # two lines, the whole story behind the "i" (the user chose tabs, 2026-12-16)
    intro = QLabel(tr("intro.short"))
    intro.setWordWrap(True)
    intro.setMinimumHeight(intro.heightForWidth(620 - 44 - 26) + 4)   # a wrapped label in a top-level layout: its height
    intro.setToolTip(rich_tip("intro"))
    irow.addWidget(intro, 1)
    irow.addWidget(info("intro"), 0, Qt.AlignTop)
    v.addLayout(irow)
    v.addWidget(QLabel(tr("folder")))
    row = QHBoxLayout()
    path = QLineEdit()
    path.setReadOnly(True)
    change = QPushButton(tr("change"))
    row.addWidget(path, 1)
    row.addWidget(change)
    v.addLayout(row)
    status = QLabel()
    status.setWordWrap(True)
    status.setTextInteractionFlags(Qt.TextSelectableByMouse)
    v.addWidget(status)
    # the options in three tabs: Game, Movies, Picture (the user's pick of four layouts, 2026-12-16)
    tabs = QTabWidget()
    pages = {}
    for key in ("game", "videos", "picture", "shaders"):
        pg = QWidget()
        g = QGridLayout(pg)
        g.setContentsMargins(14, 14, 14, 14)
        g.setHorizontalSpacing(12)
        g.setVerticalSpacing(12)
        g.setColumnStretch(2, 1)
        pages[key] = g
        tabs.addTab(pg, tr("tab." + key))

    def add_row(key, label, *ws, indent=0):
        """one row of a tab: a label (or None: the widget from the left edge), then the widgets, then the rest empty"""
        g = pages[key]
        r = g.rowCount()
        row = QHBoxLayout()
        row.setSpacing(6)
        if indent:
            row.addSpacing(indent)
        for x in ws:
            row.addWidget(x)
        row.addStretch(1)
        if label is not None:
            lab = QLabel(tr(label).rstrip(":："))
            g.addWidget(lab, r, 0)
            g.addLayout(row, r, 1, 1, 2)
            return lab
        g.addLayout(row, r, 0, 1, 3)
        return None

    def finish(key):
        """Pushes a page's controls to the top."""
        pages[key].setRowStretch(pages[key].rowCount(), 1)

    cw, ces, cgfx = QCheckBox(tr("o.wide")), QCheckBox(tr("o.es")), QCheckBox(tr("o.gfx"))
    cw.setToolTip(rich_tip("o.wide.tip"))
    ces.setToolTip(rich_tip("o.es.tip"))
    cgfx.setToolTip(rich_tip("o.gfx.tip"))
    add_row("game", None, cw, info("o.wide.tip"))
    add_row("game", None, ces, info("o.es.tip"))
    flags = []
    for code in FLAGS:                       # the redrawn graphics: the languages as flags
        fl = QLabel()
        fl.setPixmap(flag_pixmap(code, QPixmap, QPainter, QColor, QRect, Qt))
        fl.setToolTip(tr("lang." + code))
        flags.append(fl)
    add_row("game", None, cgfx, info("o.gfx.tip"), *flags)
    cprompt = QComboBox()
    for k in PROMPTS:
        cprompt.addItem(tr("p." + k), k)
    cprompt.setToolTip(rich_tip("o.prompts.tip"))
    add_row("game", "o.prompts", cprompt, info("o.prompts.tip"))
    cach = QCheckBox(tr("o.ach"))            # the port's own achievement pop-up, with why it is an option
    cach.setToolTip(rich_tip("o.ach.tip"))
    add_row("game", None, cach, info("o.ach.tip"))
    cfast = QCheckBox(tr("o.fastload"))      # --fast-load: the loader's steps in one go (the forum's "load times")
    cfast.setToolTip(rich_tip("o.fastload.tip"))
    add_row("game", None, cfast, info("o.fastload.tip"))
    finish("game")

    cvid = QComboBox()
    for k in VIDEOS:
        cvid.addItem(tr("v." + k), k)
    cvid.setToolTip(rich_tip("o.videos.tip"))
    add_row("videos", "o.videos", cvid, info("o.videos.tip"))
    cfix = QCheckBox(tr("o.fixvid"))             # shown with Limited Run's HD movies only
    cfix.setChecked(True)
    cfix.setToolTip(rich_tip("o.fixvid.tip"))
    fix_i = info("o.fixvid.tip")
    add_row("videos", None, cfix, fix_i, indent=24)
    finish("videos")

    def fix_shown():
        """Shows the video option that only applies to one choice."""
        for x in (cfix, fix_i):
            x.setVisible(cvid.currentData() == "hd")
    cvid.currentIndexChanged.connect(lambda _i: fix_shown())

    def wide_combo(cb):
        """Gives a list a minimum width."""
        cb.setMinimumWidth(200)
        return cb
    cres = QComboBox()
    for k in (8, 6, 4, 3, 2, 1):
        cres.addItem("%dx" % k, k)
    cres.setToolTip(rich_tip("o.res.tip"))
    add_row("picture", "o.res", wide_combo(cres), info("o.res.tip"))
    fx = {}                                     # CRT filter, anti-aliasing, texture filtering: one row each
    for key, label, items in (("crt", "o.crt", [("c." + k, k) for k in CRT_CHOICES]),
                              ("aa", "o.aa", [("c.off", "off"), (None, "fxaa"), (None, "ssaa")]),
                              ("tf", "o.tf", [("t." + k, k) for k in TF_CHOICES])):
        cb = QComboBox()
        for text, val in items:
            cb.addItem(tr(text) if text else val.upper(), val)
        cb.setToolTip(rich_tip("o.fx.tip"))
        add_row("picture", label, wide_combo(cb), info("o.fx.tip"))
        fx[key] = cb
    cfps = QComboBox()                          # --fps: smooth on screens faster than the game (PAL: 50 a second)
    for k in FPS_CHOICES:
        cfps.addItem(tr("f." + k), k)
    cfps.setToolTip(rich_tip("o.fps.tip"))
    add_row("picture", "o.fps", wide_combo(cfps), info("o.fps.tip"))
    fx["fps"] = cfps
    csq = QCheckBox(tr("o.sqpix"))              # --pixels square: the wide picture with square pixels, not a TV's
    csq.setToolTip(rich_tip("o.sqpix.tip"))
    add_row("picture", None, csq, info("o.sqpix.tip"))
    cvs = QCheckBox(tr("o.vsync"))              # --vsync: off = less delay, the picture may tear
    cvs.setToolTip(rich_tip("o.vsync.tip"))
    add_row("picture", None, cvs, info("o.vsync.tip"))
    finish("picture")
    sh = ShadersTab(pages["shaders"], path, info, w)
    tabs.currentChanged.connect(lambda i: sh.shown(tabs.widget(i) is pages["shaders"].parentWidget()))
    v.addWidget(tabs)
    note = QLabel(tr("o.note"))
    note.setWordWrap(True)
    note.setStyleSheet("color: #6b6b6b; font-size: 9pt;")
    note.setMinimumHeight(note.heightForWidth(620 - 44))
    v.addWidget(note)
    v.addSpacing(4)
    btns = QHBoxLayout()
    bpatch, brestore = QPushButton(tr("patch")), QPushButton(tr("restore"))
    for b in (bpatch, brestore):
        b.setMinimumHeight(36)
    btns.addStretch(1)
    btns.addWidget(brestore)
    btns.addWidget(bpatch)
    v.addLayout(btns)

    def refresh(msg=None):
        """Shows the state of the chosen folder."""
        d = path.text()
        ok = bool(d) and is_game_dir(d)
        st = state(d)[0] if ok else ""
        status.setText(msg or (describe(d) if ok else tr("notgame") if d else tr("none")))
        colour = {"patched": "#2e7d32", "original": ""}.get(st, "#b26a00")
        status.setStyleSheet("font-weight: 600; color: %s;" % colour if colour else "font-weight: 600;")
        status.setMinimumHeight(status.heightForWidth(620 - 44))
        bpatch.setEnabled(ok)
        bpatch.setText(tr("repatch") if st == "patched" else tr("patch"))
        bpatch.setDefault(True)
        brestore.setEnabled(ok and st in ("patched", "broken", "legacy"))
        if ok and not msg:
            o = get_options(d)
            cw.setChecked(o["wide"])
            ces.setChecked(o["spanish"])
            cgfx.setChecked(o["gfx"])
            cvid.setCurrentIndex(max(cvid.findData(o["videos"]), 0))
            cfix.setChecked(o["fixvid"] or not os.path.isfile(os.path.join(d, PORT_DIR, INI)))
            fix_shown()
            cres.setCurrentIndex(max(cres.findData(o["res"]), 0))
            cach.setChecked(o["ach"])
            cfast.setChecked(o["fastload"])
            cvs.setChecked(o["vsync"])
            csq.setChecked(o["sqpix"])
            for k, cb in fx.items():
                cb.setCurrentIndex(max(cb.findData(o[k]), 0))
            i = cprompt.findData(o["prompts"])
            cprompt.setCurrentIndex(max(i, 0))
            sh.load(o["shader"])
        sh.enable(ok)
        for c in (cw, ces, cgfx, cvid, cfix, cres, cprompt, cach, cfast, cvs, csq) + tuple(fx.values()):
            c.setEnabled(ok)

    def pick():
        """Asks for the game's folder."""
        d = QFileDialog.getExistingDirectory(w, tr("pick"), path.text() or "")
        if d:
            path.setText(os.path.normpath(d))
            refresh()

    def pregen(d, then=None):
        """pregenerate() in a thread behind a progress dialog; then(failed, total) when it ends."""
        jobs = len(pregen_jobs(d))
        if not jobs:
            if then:
                then(0, 0)
            return
        class Busy(QProgressDialog):   # no cancel button, and neither Esc nor closing stops it: it runs to the end
            over = False

            def keyPressEvent(self, e):
                """Ignores Escape while it works."""
                if e.key() != Qt.Key_Escape:
                    super().keyPressEvent(e)

            def closeEvent(self, e):
                """Does not close while it works."""
                e.accept() if self.over else e.ignore()
        dlg = Busy(tr("pregen"), None, 0, jobs, w)
        dlg.setWindowTitle(tr("title"))
        dlg.setWindowFlags(dlg.windowFlags() & ~Qt.WindowCloseButtonHint & ~Qt.WindowContextHelpButtonHint)
        dlg.setAutoClose(False)
        dlg.setAutoReset(False)
        dlg.setWindowModality(Qt.WindowModal)
        dlg.setMinimumDuration(0)
        dlg.setMinimumWidth(520)
        dlg.setValue(0)
        stop, st = threading.Event(), {"done": 0, "result": None}

        def work():
            """Worker thread: prepares the files."""
            try:
                st["result"] = pregenerate(d, progress=lambda k, n: st.update(done=k), stop=stop)
            except OSError:
                st["result"] = (jobs, jobs)
        t = threading.Thread(target=work, daemon=True)
        timer = QTimer(w)

        def tick():
            """Updates the progress bar."""
            dlg.setValue(min(st["done"], jobs - 1) if st["result"] is None else jobs)
            dlg.setLabelText(tr("pregen.n", st["done"], jobs))
            if st["result"] is not None:
                timer.stop()
                dlg.over = True
                dlg.close()
                if then:
                    then(*st["result"])
        timer.timeout.connect(tick)
        t.start()
        timer.start(200)

    def done_patch(failed, total):
        """Shows the result."""
        refresh()
        msg = tr("ok.patch")
        if failed:
            msg += "\n\n" + tr("pregen.fail", failed, total)
        QMessageBox.information(w, tr("title"), msg)

    def run(action):
        """Installs or removes the port."""
        d = path.text()
        try:
            o = {"wide": cw.isChecked(), "spanish": ces.isChecked(), "gfx": cgfx.isChecked(),
                 "videos": cvid.currentData(), "res": cres.currentData(), "prompts": cprompt.currentData(),
                 "fixvid": cvid.currentData() == "hd" and cfix.isChecked(), "ach": cach.isChecked(), "fastload": cfast.isChecked(), "vsync": cvs.isChecked(), "sqpix": csq.isChecked(),
                 "crt": fx["crt"].currentData(), "aa": fx["aa"].currentData(), "tf": fx["tf"].currentData(),
                 "fps": fx["fps"].currentData(), "shader": sh.choice()}
            if action == "patch":
                patch(d, options=o)
            else:
                restore(d)
        except PatchError as e:
            if str(e) == tr("err.perm") and os.name == "nt" and not is_admin():
                args = ["--" + action, d]
                if action == "patch":
                    args += ["--options", ",".join([k for k in ("wide", "spanish", "gfx", "fixvid", "ach", "fastload") if o[k]] +
                                                   ["res=%d" % cres.currentData(),
                                                                         "videos=" + cvid.currentData(),
                                                                         "prompts=" + cprompt.currentData()] +
                                                   ["%s=%s" % (k, o[k]) for k in ("crt", "aa", "tf", "fps")] +
                                                   ([] if o["vsync"] else ["vsync=off"]) + (["sqpix"] if o["sqpix"] else []) + ["shader=" + o["shader"]])]
                if relaunch_elevated(args + ["--then-window"]):
                    app.quit()
                    return
            QMessageBox.warning(w, tr("title"), str(e))
            refresh()
            return
        except OSError as e:
            QMessageBox.warning(w, tr("title"), tr("err.other", e))
            refresh()
            return
        refresh()
        if action == "patch":
            pregen(d, done_patch)
            return
        QMessageBox.information(w, tr("title"), tr("ok." + action))

    change.clicked.connect(pick)
    bpatch.clicked.connect(lambda: run("patch"))
    brestore.clicked.connect(lambda: run("restore"))
    found = [start_dir] if start_dir else find_installs()
    path.setText(found[0] if found else "")
    refresh()
    w.show()
    if pregen_now and found and is_game_dir(found[0]):
        QTimer.singleShot(0, lambda: pregen(found[0], done_patch))   # (patched by this elevated run just before)
    return app.exec()


def main(argv=None):
    """Command line entry."""
    a = list(sys.argv[1:] if argv is None else argv)
    payload = None
    if "--payload" in a:
        i = a.index("--payload")
        payload = a[i + 1]
        del a[i:i + 2]
    options = None
    if "--options" in a:                  # --options wide,spanish,gfx,res=4,videos=hd,prompts=xbox (the ones named on)
        i = a.index("--options")
        on = set(a[i + 1].split(",")) if i + 1 < len(a) else set()
        options = {k: k in on for k in ("wide", "spanish", "gfx", "fixvid", "ach", "fastload")}
        vid = next((x[7:] for x in on if x.startswith("videos=")), "hd")
        options["videos"] = vid if vid in VIDEOS else "hd"
        res = next((x[4:] for x in on if x.startswith("res=")), "4")
        options["res"] = int(res) if res in RES_CHOICES else 4
        options["prompts"] = next((x[8:] for x in on if x.startswith("prompts=")), None)
        for k, ok in (("crt", CRT_CHOICES), ("aa", AA_CHOICES), ("tf", TF_CHOICES)):
            val = next((x[len(k) + 1:] for x in on if x.startswith(k + "=")), "off")
            options[k] = val if val in ok else "off"
        fps = next((x[4:] for x in on if x.startswith("fps=")), "auto")
        options["fps"] = fps if fps in FPS_CHOICES else "auto"
        options["vsync"] = "vsync=off" not in on
        options["sqpix"] = "sqpix" in on
        shader = next((x[7:] for x in on if x.startswith("shader=")), "off")
        options["shader"] = shader if shader_valid(shader) else "off"
        del a[i:i + 2]
    then_window = "--then-window" in a
    if then_window:
        a.remove("--then-window")
    no_pregen = "--no-pregen" in a
    if no_pregen:
        a.remove("--no-pregen")
    if a and a[0] == "--pregen" and len(a) >= 2:
        return _pregen_cli(a[1])
    if a and a[0] == "--status":
        for d in a[1:] or find_installs():
            print("%s: %s" % (d, describe(d) if is_game_dir(d) else tr("notgame")))
        return 0
    if a and a[0] in ("--patch", "--restore") and len(a) >= 2:
        d = a[1]
        try:
            if a[0] == "--patch":
                patch(d, payload, options)
            else:
                restore(d, "--remove-port" in a)
        except (PatchError, OSError) as e:
            print(e, file=sys.stderr)
            if not then_window:
                return 1
        else:
            print(tr("ok." + a[0][2:]))
            if a[0] == "--patch" and not then_window and not no_pregen and _pregen_cli(d):
                return 1
        return gui(d, pregen_now=a[0] == "--patch" and not no_pregen) if then_window else 0
    return gui()


def _pregen_cli(d):
    """Prepares the files from the command line."""
    if not is_game_dir(d):
        print(tr("notgame"), file=sys.stderr)
        return 1
    last = [-1]

    def show(k, n):
        """Prints the progress."""
        if n and k != last[0]:
            last[0] = k
            print(tr("pregen.n", k, n), flush=True)
    failed, total = pregenerate(d, progress=show)
    if failed:
        print(tr("pregen.fail", failed, total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
