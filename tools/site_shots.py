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

PANEL = ["--second-screen", "--panel-size", "1240x1080", "--poke", "g1:SCRIPT_FLAGS:FF:1x130"]   # every event unlocked
# Events tab, Completed list, 70 rows down (a stretch of the list where many titles changed); the Items tab
EVENTS_70 = "1500:tabr,1520:right," + ",".join("%d:down" % (1540 + 3 * k) for k in range(1, 71))
ITEMS = "1500:tabr,1520:tabr,1540:tabr"

# One run of the game: (key, area (hex), section, extra arguments, pad script, both languages?,
#                       {frame: (file name, "frame" | "panel", output size)})
RUNS = [
    ("first43", "0", "1", [], WALK, False, {1600: ("wide-43", "frame", (960, 720))}),
    ("first169", "0", "1", ["--widescreen", "16:9"], WALK, False,
     {1600: ("wide-169", "frame", (1280, 720)), 1800: ("hero", "frame", (1280, 720))}),
    # the panel: the Events tab, Completed list, with every event unlocked (the launcher's mod) so the list is full
    ("panel", "0", "1", ["--widescreen", "16:9", "--second-screen", "--panel-size", "1240x1080",
                         "--poke", "g1:SCRIPT_FLAGS:FF:1x130", "--panel-input", "1700:tabr,1720:right"], WALK, True,
     {1800: ("panel", "panel", (1240, 1080))}),
    # the translation page: the same panel lists with the disc's Spanish text and with the improved translation
    ("tr-events-disc", "0", "1", PANEL + ["--lang", "5", "--no-translation-file", "--panel-input", EVENTS_70], STAND,
     False, {1850: ("tr-events-disc", "panel", (1240, 1080))}),
    ("tr-events-new", "0", "1", PANEL + ES + ["--panel-input", EVENTS_70], STAND, False,
     {1850: ("tr-events-new", "panel", (1240, 1080))}),
    ("tr-item-disc", "0", "1", PANEL + ["--lang", "5", "--no-translation-file", "--panel-input", ITEMS], STAND, False,
     {1850: ("tr-item-disc", "panel", (1240, 1080))}),
    ("tr-item-new", "0", "1", PANEL + ES + ["--panel-input", ITEMS], STAND, False,
     {1850: ("tr-item-new", "panel", (1240, 1080))}),
    ("blossom", "13", "1", ["--widescreen", "16:9"], STAND, False, {1800: ("room-blossom", "frame", (1280, 720))}),
    ("baccus", "5", "0", ["--widescreen", "16:9"], STAND, False, {1800: ("room-baccus", "frame", (1280, 720))}),
    ("pier", "8", "1", ["--widescreen", "16:9"], STAND, False, {1650: ("room-pier", "frame", (1280, 720))}),
    ("mansion", "4", "2", ["--widescreen", "16:9"], STAND, True, {1650: ("room-mansion", "frame", (1280, 720))}),
    ("mushroom", "9", "0", ["--widescreen", "16:9"], STAND, False, {1650: ("room-mushroom", "frame", (1280, 720))}),
    ("castle", "11", "2", ["--widescreen", "16:9"], STAND, False, {1650: ("room-castle", "frame", (1280, 720))}),
]
LAUNCHER_PAGES = ["play", "gfx", "controls"]


def run_game(run, es, out, tmp):
    from PIL import Image
    key, area, sec, extra, pad, _, shots = run
    d = os.path.join(tmp, key + ("-es" if es else ""))
    frames, panel, saves = (os.path.join(d, n) for n in ("f", "p", "s"))
    for p in (frames, panel, saves):
        os.makedirs(p)
    last = max(shots)
    cmd = [PORT, "--data", os.path.join(ROOT, "data"), "--headless", "--skip-movies", "--save-dir", saves,
           "--poke", "900:1F8001B4:1", "--poke", f"1250:8009C960:{area}:2", "--poke", f"1250:8009C962:{sec}:2",
           "--pad-script", pad, "--dump-frames", frames, "--dump-every", "50", "--frames", str(last + 50)]
    cmd += extra + (ES if es else [])
    if "--second-screen" in extra:
        cmd += ["--dump-panel", panel]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    subprocess.run(cmd, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
    done = []
    for frame, (name, kind, size) in shots.items():
        frame -= frame % 50
        src = os.path.join(panel if kind == "panel" else frames, f"{'panel' if kind == 'panel' else 'frame'}_{frame:06d}.png")
        if not os.path.exists(src):
            print(f"MISSING {name}: {src}", file=sys.stderr)
            continue
        im = Image.open(src).convert("RGB")
        if kind == "frame":
            im = im.resize(size, Image.LANCZOS)
        dst = os.path.join(out, name + ("-es" if es else "") + ".webp")
        im.save(dst, "WEBP", quality=90, method=6)
        done.append(dst)
    shutil.rmtree(d, ignore_errors=True)
    return done


def grab_launcher(out, tmp):
    """The PC launcher's pages with the PAL game in its library, English and Spanish (a child process per language)."""
    code = r'''
import sys, os
sys.path.insert(0, os.path.join(sys.argv[1], "tools"))
import port_launcher as L, i18n
root, out, d, lang = sys.argv[1:5]
import json
json.dump({"lang": 5 if lang == "es" else 0, "patch_on": lang == "es", "check_updates": False},
          open(os.path.join(d, "tombi-port.json"), "w"))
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
    for lang in ("en", "es"):
        d = os.path.join(tmp, "launcher-" + lang)
        os.makedirs(d)
        os.symlink(os.path.join(ROOT, "data"), os.path.join(d, "data"))
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", HOME=d, XDG_CONFIG_HOME=d)
        r = subprocess.run([sys.executable, "-c", code, ROOT, d, d, lang] + LAUNCHER_PAGES, env=env, timeout=300,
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


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "site", "media"))
    ap.add_argument("--only", help="comma-separated run keys (%s)" % ", ".join(r[0] for r in RUNS))
    ap.add_argument("--no-launcher", action="store_true")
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
        if not a.no_launcher and not only:
            for f in grab_launcher(a.out, tmp):
                print(os.path.relpath(f, ROOT))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
