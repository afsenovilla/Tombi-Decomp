#!/usr/bin/env python3
"""Screenshots of the February 1998 prototype next to the same moments of the American game, for the unused content index.

  python3 tools/unused_shots.py [beta|usa|jp]  plays the builds (or one) in tools/psxemu from the start and keeps the pictures
                                               (jp: only the Map page with the island in the western sea)

The pictures go to build/unused_shots/ (never committed); tools/unused_media.py puts them in pairs.  Needs the discs of
tools/disc_fetch.sh BETA980203, USA and JP.  Every step is fixed, so the pictures are the same each time."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
OUT = os.path.join(os.path.dirname(HERE), "build", "unused_shots")
PAD = {"select": 1, "start": 8, "triangle": 0x1000, "up": 0x10, "right": 0x20, "down": 0x40, "left": 0x80, "circle": 0x2000, "cross": 0x4000, "square": 0x8000}
TITLE = {"beta": 4380, "usa": 4780}                 # frames from the start to the title screen
ROOM = {"beta": 0x800A2440, "usa": 0x8009BCC8}      # area and section of the game's own area select
# moments reached with the pad from the title: name -> [(button or None, frames)]; "shot" keeps the picture
SCRIPTS = {
    "title": [(None, 2)],
    "options": [(None, 30), ("right", 5), (None, 30), ("right", 5), (None, 30), ("cross", 5), (None, 75)],
    "dialogue": [(None, 30), ("cross", 5), (None, 570), ("cross", 5), (None, 280)],
}
# pages of the menu, opened in the Forest of All Beginnings
DOWN, OPEN = [("down", 5), (None, 20)], [(None, 20), ("select", 5), (None, 40)]
MENUS = {"status": OPEN + DOWN * 2 + [("cross", 5), (None, 100)], "map": OPEN + DOWN * 3 + [("cross", 5), (None, 140)]}
ROOMS = [(4, 0), (9, 1), (14, 0), (17, 1), (1, 4), (11, 2)]


def path(build, name):
    """File of one picture."""
    return os.path.join(OUT, "%s_%s.png" % (build, name))


def exact_edges():
    """Gives the emulator's triangles the console's rule for shared edges (the boxes of text show a loose line without it)."""
    import inspect
    import re
    import textwrap
    from psxemu import gpu
    src = textwrap.dedent(inspect.getsource(gpu.GPU._tri))
    flip = "        area = -area\n"
    test = "inside = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)"
    if flip not in src or test not in src:
        return
    src = src.replace(flip, flip + "        F = -1\n    else:\n        F = 1\n\n    def ok(w, ax, ay, bx, by):\n        dx, dy = F * (bx - ax), F * (by - ay)\n"
                      "        return (w > 0) | ((w == 0) & (dy < 0 or (dy == 0 and dx > 0)))\n")
    src = src.replace(test, "inside = ok(w0, x1, y1, x2, y2) & ok(w1, x2, y2, x0, y0) & ok(w2, x0, y0, x1, y1)")
    src = re.sub(r"    inside &= ~.*\n", "", src)
    ns = {}
    exec(compile(src, "tri", "exec"), gpu.__dict__, ns)
    gpu.GPU._tri = ns["_tri"]


def run(m, steps):
    """Presses the buttons of a script."""
    for button, n in steps:
        m.set_pad(PAD[button] if button else 0)
        m.run_frames(n, max_instr=4_000_000 * max(20, n))


def shot(m, build, name):
    """Keeps the picture on the screen."""
    x, y, w, h = m.frames[-1][0]["clip"]
    m.png_area(x, y, w, min(h, 512 - y)).convert("RGB").save(path(build, name))
    print(build, name, "frame", m.frame_count, flush=True)


def enter(m, build, room):
    """Opens a room with the game's area select and waits until it runs."""
    from psxemu import capture as C
    m.cpu.w16(ROOM[build], room[0])
    m.cpu.w16(ROOM[build] + 2, room[1])
    run(m, [(None, 2), ("circle", 3), (None, 1)])
    ready = 0
    for _ in range(500):
        m.run_frames(1, max_instr=6_000_000)
        ready += m.cpu.r16(C.GAME_TASK + 0x4C) in C.RUN_MODES and m.cpu.r16(C.GAME_TASK + 0x4E) == 1 and bool(m.cpu.r8(C.LOADED_FLAG))
        if ready >= 45:
            return
    raise RuntimeError("the room %d:%d does not start" % room)


def play(build):
    """Takes every picture of a build."""
    from psxemu import machine
    os.makedirs(OUT, exist_ok=True)
    exact_edges()
    m = machine.Machine(build=build)
    state = os.path.join(OUT, build + "_title.state")
    if not os.path.exists(state):
        m.render = False
        m.run_frames(TITLE[build], max_instr=TITLE[build] * 4_000_000)
        m.render = True
        m.save_state(state)
    for name, steps in SCRIPTS.items():
        if build == "usa" and name == "options":
            continue                                # the emulator does not draw the American option screen
        if not os.path.exists(path(build, name)):
            m.load_state(state)
            m.render = True
            run(m, steps)
            shot(m, build, name)
    chooser = os.path.join(OUT, build + "_select.state")
    if not os.path.exists(chooser):
        m.load_state(state)
        m.cpu.w8(0x1F8001B4, 1)                     # the debug switch both builds still obey
        run(m, [(None, 30), ("start", 5), (None, 160)])
        m.save_state(chooser)
    for name, steps in MENUS.items():
        if not os.path.exists(path(build, name)):
            m.load_state(chooser)
            m.render = False
            enter(m, build, (0, 1))
            m.render = True
            run(m, steps)
            shot(m, build, name)
    for room in ROOMS:
        name = "room_%02d_%d" % room
        if not os.path.exists(path(build, name)):
            m.load_state(chooser)
            m.render = False
            enter(m, build, room)
            m.render = True
            m.run_frames(2, max_instr=20_000_000)
            shot(m, build, name)


def play_jp():
    """The Map page of the Japanese game with the hand on the west coast, where the island is in view (every area marked as visited)."""
    from psxemu import machine
    if os.path.exists(path("jp", "island")):
        return
    os.makedirs(OUT, exist_ok=True)
    exact_edges()
    m = machine.Machine(build="jp")
    m.render = False
    m.run_frames(1600, max_instr=1600 * 4_000_000)
    m.cpu.w8(0x1F8001B4, 1)                         # the debug switch: area select
    run(m, [(None, 10), ("start", 5), (None, 160)])
    m.cpu.w16(0x8009E508, 0)
    m.cpu.w16(0x8009E50A, 1)
    run(m, [(None, 2), ("circle", 3), (None, 330), ("start", 6), (None, 40)] + DOWN * 3)
    for i in range(8):
        m.cpu.w16(0x8009EE6C + 2 * i, 0xFFFF)       # sections visited, by area
    run(m, [("circle", 5), (None, 140)])
    run(m, [s for b in ("left", "left", "left", "up", "up", "up", "up") for s in ((b, 4), (None, 70))])
    m.render = True
    m.run_frames(2, max_instr=12_000_000)
    shot(m, "jp", "island")


if __name__ == "__main__":
    for b in sys.argv[1:] or ("beta", "usa", "jp"):
        play_jp() if b == "jp" else play(b)
