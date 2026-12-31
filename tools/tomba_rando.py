"""Tomba! Solo Randomizer seeds for the launcher's Randomizer page: the same fill as the game's library
(port2/ap/src/tomba_offline_rando.cpp), number for number, on the apworld's recorded logic (tomba_rando_data.py).

The launcher generates a seed here, shows its spoiler log and writes solo_randomizer.ini; the game's next new game
then plays that seed (its library makes the same placement from the seed and the options, and keeps them in the
save, so a save goes on playing its own seed).

    python tomba_rando.py <seed> <options>      prints the spoiler log (options: 1 open world, 2 Baron, 4 parasol)
"""
import os
import random

import tomba_rando_data as D

M64 = (1 << 64) - 1
OPEN_WORLD, START_BARON, START_PARASOL = 1, 2, 4
SETTINGS_FILE = "solo_randomizer.ini"
SPOILER_FOLDER = "Spoiler Log"


class Rng:
    """splitmix64, as the game's Rng: the same numbers everywhere"""

    def __init__(self, seed):
        self.s = (seed * 0x9E3779B97F4A7C15 + 0x632BE59BD9B4E019) & M64

    def next(self):
        """Next random number."""
        self.s = (self.s + 0x9E3779B97F4A7C15) & M64
        z = self.s
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & M64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & M64
        return z ^ (z >> 31)

    def below(self, n):
        """Random number below n."""
        return self.next() % n if n else 0

    def shuffle(self, v):
        """Shuffles a list."""
        for i in range(len(v), 1, -1):
            j = self.below(i)
            v[i - 1], v[j] = v[j], v[i - 1]


class Logic:
    """The randomizer's rules for a configuration."""
    def __init__(self, cfg):
        self.cfg = cfg
        self.row_by_name = [-1] * len(D.LOCATION_NAMES)
        for i, l in enumerate(cfg["locs"]):
            self.row_by_name[l[0]] = i
        self.counts = []
        self.region = []
        self.reached = []

    def eval(self, n):
        """Tells whether a rule is met with the items collected so far."""
        op, a, b = D.NODES[n]
        if op == 0:
            return True
        if op == 1:
            return self.counts[a] >= b
        if op == 2:
            row = self.row_by_name[a]
            return row >= 0 and bool(self.reached[row])
        if op == 3:
            return bool(self.region[a])
        if op == 4:
            return all(self.eval(D.CHILDREN[a + i]) for i in range(b))
        if op == 5:
            return any(self.eval(D.CHILDREN[a + i]) for i in range(b))
        return False

    def sweep(self, base, placed):
        """Collects everything that can be reached."""
        cfg = self.cfg
        self.counts = list(base)
        self.region = [0] * len(D.REGIONS)
        locs = cfg["locs"]
        self.reached = reached = [0] * len(locs)
        collected = [0] * len(locs)
        self.region[D.kMenuRegion] = 1
        changed = True
        while changed:
            changed = False
            for frm, to, rule in cfg["exits"]:
                if self.region[frm] and not self.region[to] and self.eval(rule):
                    self.region[to] = 1
                    changed = True
            for i, l in enumerate(locs):
                if not reached[i] and self.region[l[2]] and self.eval(l[3]):
                    reached[i] = 1
                    changed = True
                if reached[i] and not collected[i] and placed[i] >= 0:
                    collected[i] = 1
                    self.counts[placed[i]] += 1
                    changed = True


def _start_counts(cfg):
    """Items that the player starts with."""
    start = [0] * len(D.SYMBOLS)
    for s in cfg["start"]:
        start[s] += 1
    return start


def _fill_once(cfg, rng):
    """Places the items; None when it does not work out."""
    locs = cfg["locs"]
    start = _start_counts(cfg)
    placed = [-1] * len(locs)
    empty = []
    for i, l in enumerate(locs):
        if l[4] >= 0:
            placed[i] = l[4]
        elif l[1]:
            empty.append(i)
    prog, useful, junk = [], [], []
    for sym, cls, count in cfg["pool"]:
        (prog if cls == 0 else useful if cls == 1 else junk).extend([sym] * count)
    total = sum(w for _, w in cfg["weights"])
    for _ in range(cfg["fillers"]):
        pick = rng.below(total)
        for sym, w in cfg["weights"]:
            if pick < w:
                junk.append(sym)
                break
            pick -= w
    if len(prog) + len(useful) + len(junk) != len(empty):
        return None
    logic = Logic(cfg)
    rng.shuffle(prog)
    filled = [0] * len(locs)
    while prog:
        item = prog.pop()
        base = list(start)
        for s in prog:
            base[s] += 1
        logic.sweep(base, placed)
        spots = [r for r in empty if not filled[r] and logic.reached[r] and not locs[r][6]]
        if not spots:
            return None
        row = spots[rng.below(len(spots))]
        placed[row] = item
        filled[row] = 1
    rest = [r for r in empty if not filled[r]]
    rng.shuffle(rest)
    rng.shuffle(junk)
    rest = [r for r in rest if locs[r][6]] + [r for r in rest if not locs[r][6]]   # std::stable_partition
    others = list(useful)
    j = 0
    for row in rest:
        if not locs[row][6]:
            break
        if j >= len(junk):
            return None
        placed[row] = junk[j]
        j += 1
        filled[row] = 1
    others += junk[j:]
    rng.shuffle(others)
    o = 0
    for row in rest:
        if filled[row]:
            continue
        placed[row] = others[o]
        o += 1
        filled[row] = 1
    logic.sweep(start, placed)
    if not all(logic.reached):
        return None
    return placed if logic.eval(cfg["goal"]) else None


class Seed:
    """A seed with its placed items."""
    def __init__(self, seed, options):
        self.seed, self.options = seed, options
        self.cfg = D.CONFIGS[options & (len(D.CONFIGS) - 1)]
        self.placed = None


def generate(seed, options):
    """the placement the game makes for this seed and these options (None if it can't be filled)"""
    s = Seed(seed, options)
    rng = Rng(((seed << 8) | options) & M64)
    for _ in range(200):
        s.placed = _fill_once(s.cfg, rng)
        if s.placed:
            return s
    return None


def _where(l):
    """Text with a location and its region."""
    name, region = D.LOCATION_NAMES[l[0]], "(%s)" % D.REGIONS[l[2]]
    return name if name.endswith(region) else "%s %s" % (name, region)


def playthrough(cfg, placed):
    """Shortest list of items needed to finish the game."""
    locs = cfg["locs"]
    start = _start_counts(cfg)
    logic = Logic(cfg)
    n = len(locs)

    def masked(use):
        """Placed items without the ones left out."""
        return [placed[i] if placed[i] >= 0 and (not locs[i][1] or use[i]) else -1 for i in range(n)]

    def spheres_of(use, all_items):
        """Items that can be reached at each step."""
        spheres, have = [], [0] * n
        while True:
            logic.sweep(start, masked(have))
            sphere, more = [], False
            for i in range(n):
                if have[i] or not locs[i][1] or not logic.reached[i] or placed[i] < 0:
                    continue
                if not use[i] and not all_items:
                    continue
                have[i] = 1
                more = True
                if use[i]:
                    sphere.append(i)
            if not more:
                break
            if sphere:
                spheres.append(sphere)
        return spheres

    prog = [1 if locs[i][1] and 0 <= placed[i] < D.kRealItems and D.ITEMS[placed[i]][2] == 0 else 0 for i in range(n)]
    full = spheres_of(prog, True)
    need = list(prog)
    for s in reversed(full):
        for r in reversed(s):
            need[r] = 0
            logic.sweep(start, masked(need))
            if not logic.eval(cfg["goal"]):
                need[r] = 1
    return spheres_of(need, False)


def spoiler(s):
    """the spoiler log, as the game writes it (Spoiler Log/<stem>-spoiler.txt)"""
    cfg, out = s.cfg, []
    out.append("Tomba! Solo Randomizer\nSeed: %d\n" % s.seed)
    for i, name in enumerate(D.CONFIG_OPTIONS):
        out.append("%s: %s\n" % (name, "on" if (s.options >> i) & 1 else "off"))
    out.append("\nStarting items:\n")
    for sym in cfg["start"]:
        out.append("  %s\n" % D.SYMBOLS[sym])
    spheres = playthrough(cfg, s.placed)
    out.append("\nPlaythrough:\n"
               "(only the items needed to win, in the order you can find them: everything in a\n"
               " step can be reached with the items of the steps before it)\n")
    out.append("\n0: {\n")
    for sym in cfg["start"]:
        if sym < D.kRealItems and D.ITEMS[sym][2] == 0:
            out.append("  Start: %s\n" % D.SYMBOLS[sym])
    out.append("}\n")
    for k, sphere in enumerate(spheres):
        out.append("\n%d: {\n" % (k + 1))
        for row in sphere:
            out.append("  %s: %s\n" % (_where(cfg["locs"][row]), D.SYMBOLS[s.placed[row]]))
        out.append("}\n")
    out.append("\n%d: {\n  A Real Evil Pig (Goal)\n}\n" % (len(spheres) + 1))
    out.append("\nLocations (by region):\n")
    rows = [i for i, l in enumerate(cfg["locs"]) if l[1] and s.placed[i] >= 0]
    rows.sort(key=lambda i: D.REGIONS[cfg["locs"][i][2]].encode("utf-8"))   # std::stable_sort with strcmp
    last = None
    for row in rows:
        l = cfg["locs"][row]
        if l[2] != last:
            out.append("\n%s\n" % D.REGIONS[l[2]])
            last = l[2]
        out.append("  %s: %s\n" % (D.LOCATION_NAMES[l[0]], D.SYMBOLS[s.placed[row]]))
    return "".join(out)


def random_seed():
    """Picks a random seed number."""
    return random.SystemRandom().randint(1, 999999999)


def seed_stem(seed, options):
    """File name of a seed."""
    return "seed%09d-options%d" % (seed, options)


def spoiler_path(folder, seed, options):
    """Path of a seed's spoiler file."""
    return os.path.join(folder, SPOILER_FOLDER, seed_stem(seed, options) + "-spoiler.txt")


def write_spoiler(folder, s):
    """Spoiler Log/<stem>-spoiler.txt; the other seeds' spoiler logs go (the game keeps only the newest one too)"""
    d = os.path.join(folder, SPOILER_FOLDER)
    os.makedirs(d, exist_ok=True)
    path = spoiler_path(folder, s.seed, s.options)
    for f in os.listdir(d):
        if f.endswith("-spoiler.txt") and os.path.join(d, f) != path:
            try:
                os.remove(os.path.join(d, f))
            except OSError:
                pass
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(spoiler(s))
    return path


def read_settings(folder):
    """solo_randomizer.ini: options for a random seed, and the generated seed with its options (0: none)"""
    st = {"options": OPEN_WORLD | START_BARON, "seed": 0, "seed_options": 0}
    try:
        for line in open(os.path.join(folder, SETTINGS_FILE), encoding="utf-8"):
            k, _, v = line.partition("=")
            if line.startswith("#") or not _:
                continue
            try:
                n = int(v.strip())
            except ValueError:
                continue
            if k.strip() == "options":
                st["options"] = n & 7
            elif k.strip() == "seed" and 0 <= n <= 999999999:
                st["seed"] = n
            elif k.strip() == "seed_options":
                st["seed_options"] = n & 7
    except OSError:
        pass
    return st


def write_settings(folder, options, seed, seed_options):
    """Saves the options and the seed."""
    with open(os.path.join(folder, SETTINGS_FILE), "w", encoding="utf-8", newline="\n") as f:
        f.write("# Solo Randomizer, written by the launcher's Randomizer page.\n")
        f.write("# options: 1 open world, 2 start with Baron, 4 start with Funky Parasol\n")
        f.write("options=%d\nseed=%d\nseed_options=%d\n" % (options & 7, seed, seed_options & 7))


if __name__ == "__main__":
    import sys
    import time
    t = time.time()
    s = generate(int(sys.argv[1]), int(sys.argv[2]))
    if not s:
        sys.exit("could not fill")
    text = spoiler(s)
    sys.stdout.write(text)
    sys.stderr.write("%.2f s\n" % (time.time() - t))
