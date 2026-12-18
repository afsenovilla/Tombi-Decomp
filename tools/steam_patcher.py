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
import ctypes, os, re, shutil, subprocess, sys, threading
from concurrent.futures import ThreadPoolExecutor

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
# (Europe), Dutch, Swedish and Danish; auto = what the menu starts.  The patcher keeps it as it is (no option of its
# own since the menu has them: the user, 2026-12-10).
LANG_CODES = ("auto", "us", "en", "fr", "de", "it", "nl", "es", "pt", "sv", "da")

TEXT = {   # English; the other languages in tools/steam_patcher_text.py, shown as Windows is (the user, 2026-12-13)
    "title": "Tomba! Special Edition Patcher",
    "intro": "Steam's Play button still opens Limited Run's menu. When you start the game from it, the native Tombi "
             "port runs in place of Limited Run's emulator, full screen, with the options below, and its achievements "
             "reach Steam. Limited Run's language menu also lists the European disc's English, Dutch, Swedish and Danish. "
             "No game file is changed. Hold Shift while the game starts to play Limited Run's emulator; the Japanese "
             "game does too.",
    "intro.short": "Steam's Play button still opens Limited Run's menu; the game you start from it plays in the native "
                   "Tombi port. No game file is changed.",
    "tab.game": "Game", "tab.videos": "Movies", "tab.picture": "Picture",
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
                 "Italian, Dutch, Spanish, Portuguese, Swedish and Danish; English has them already.",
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
}


def _text(path, n=-1, enc="utf-8"):
    with open(path, encoding=enc, errors="replace") as f:
        return f.read(n)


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
    global _UI
    if _UI is None:
        from steam_patcher_text import TEXTS
        _UI = TEXTS.get(ui_language(), {})
    return _UI.get(key, TEXT[key]).format(*a)


class PatchError(Exception):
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
                    "--display-size", "%dx%d" % (w, h), "--save-dir", saves, "--frames", str(WS_FRAMES)] + extra + \
                   ["--poke", "900:IS_DEBUG_MODE_ENABLED:1", "--poke", "1250:GAME:%X:2" % a,
                    "--poke", "1250:GAME+2:%X:2" % sec, "--pad-script", "1000:start,1300:circle:3"]
            jobs.append((exe, args, saves, None))
    return jobs


def _run_job(args, cwd, procs, lock, stop):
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
            "res": int(res) if res in RES_CHOICES else 4,
            "prompts": s.get("prompts") if s.get("prompts") in PROMPTS else "auto",
            "lang": s.get("language") if s.get("language") in LANG_CODES else "auto",
            "crt": s.get("crt") if s.get("crt") in CRT_CHOICES else "off",
            "aa": s.get("aa") if s.get("aa") in AA_CHOICES else "off",
            "tf": s.get("texture_filter") if s.get("texture_filter") in TF_CHOICES else "off",
            "fps": s.get("fps") if s.get("fps") in FPS_CHOICES else "auto"}


def set_options(d, wide=True, spanish=True, gfx=True, videos="hd", res=4, prompts=None, lang=None,
                fixvid=False, ach=True, fastload=False, crt="off", aa="off", tf="off", fps="auto"):
    """lang None: the language Limited Run's menu last wrote stays."""
    if lang is None:
        lang = get_options(d)["lang"]
    path = os.path.join(d, PORT_DIR, INI)
    text = ("# written by the Steam patcher (tools/steam_patcher.py), read by version.dll (port2/steam/lrg_hook.c)\n"
            "mode=%s\naspect=%s\ninternal_res=%d\nspanish=%d\ngfx=%d\nvideos=%s\nfix_videos=%d\nprompts=%s\n"
            "language=%s\nachievement_popup=%d\nfast_load=%d\ncrt=%s\naa=%s\ntexture_filter=%s\nfps=%s\n"
            % ("port", "auto" if wide else "4:3", res if str(res) in RES_CHOICES else 4, bool(spanish), bool(gfx),
               videos if videos in VIDEOS else "hd", bool(fixvid),
               prompts if prompts in PROMPTS else "auto", lang if lang in LANG_CODES else "auto", bool(ach), bool(fastload),
               crt if crt in CRT_CHOICES else "off", aa if aa in AA_CHOICES else "off", tf if tf in TF_CHOICES else "off",
               fps if fps in FPS_CHOICES else "auto"))
    try:
        with open(path + ".new", "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        os.replace(path + ".new", path)
    except PermissionError as e:
        raise PatchError(tr("err.busy", INI)) from e


def restore(d, remove_port=False):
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


def gui(start_dir=None, pregen_now=False):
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
    for key in ("game", "videos", "picture"):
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
        for x in (cfix, fix_i):
            x.setVisible(cvid.currentData() == "hd")
    cvid.currentIndexChanged.connect(lambda _i: fix_shown())

    def wide_combo(cb):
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
    finish("picture")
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
            for k, cb in fx.items():
                cb.setCurrentIndex(max(cb.findData(o[k]), 0))
            i = cprompt.findData(o["prompts"])
            cprompt.setCurrentIndex(max(i, 0))
        for c in (cw, ces, cgfx, cvid, cfix, cres, cprompt, cach, cfast) + tuple(fx.values()):
            c.setEnabled(ok)

    def pick():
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
                if e.key() != Qt.Key_Escape:
                    super().keyPressEvent(e)

            def closeEvent(self, e):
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
            try:
                st["result"] = pregenerate(d, progress=lambda k, n: st.update(done=k), stop=stop)
            except OSError:
                st["result"] = (jobs, jobs)
        t = threading.Thread(target=work, daemon=True)
        timer = QTimer(w)

        def tick():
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
        refresh()
        msg = tr("ok.patch")
        if failed:
            msg += "\n\n" + tr("pregen.fail", failed, total)
        QMessageBox.information(w, tr("title"), msg)

    def run(action):
        d = path.text()
        try:
            o = {"wide": cw.isChecked(), "spanish": ces.isChecked(), "gfx": cgfx.isChecked(),
                 "videos": cvid.currentData(), "res": cres.currentData(), "prompts": cprompt.currentData(),
                 "fixvid": cvid.currentData() == "hd" and cfix.isChecked(), "ach": cach.isChecked(), "fastload": cfast.isChecked(),
                 "crt": fx["crt"].currentData(), "aa": fx["aa"].currentData(), "tf": fx["tf"].currentData(),
                 "fps": fx["fps"].currentData()}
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
                                                   ["%s=%s" % (k, o[k]) for k in ("crt", "aa", "tf", "fps")])]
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
    if not is_game_dir(d):
        print(tr("notgame"), file=sys.stderr)
        return 1
    last = [-1]

    def show(k, n):
        if n and k != last[0]:
            last[0] = k
            print(tr("pregen.n", k, n), flush=True)
    failed, total = pregenerate(d, progress=show)
    if failed:
        print(tr("pregen.fail", failed, total))
    return 0


if __name__ == "__main__":
    sys.exit(main())
