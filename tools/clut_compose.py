#!/usr/bin/env python3
"""Whole sprites for tools/clut_usage.py: the parts the game draws together, put back together.

The port's draw log (--dump-draws, tools/gfx_capture.py) holds every distinct textured part once.  With PORT_DRAWDUMP_PLACE
(port2/shims/drawdump.c) it also logs, for every Nth frame, where each part lands on screen and whether it is flipped.  The
parts of one frame whose screen boxes touch form an object (Tombi, a chest, an enemy...); every object keeps each part's
own palette, so a palette can be tried on the parts that really use it while the rest stay as the game drew them.

  run(exe, out, data)   drive the port through every room (debug select, the gfx_capture pad script) and write OUT
                        (gzip JSON: {"draws": capture file name, "objects": [...]}) next to the merged draw store OUT.drw.gz
Object: {"room": "AA:S", "area": n, "w", "h", "parts": [[draw key hex, x, y, flags, screen w, screen h], ...]} in draw order
(a part drawn stretched has a screen size other than its texture size).
"""
import gzip, json, os, struct, subprocess, sys, tempfile
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import gfx_capture as GC

PLC = struct.Struct("<6I")
MAX_PART = 96          # parts larger than this (backdrops, big tiles) are left out of objects
MAX_OBJ = 160          # an object never grows past this box
GAP = 1
ORDER_WINDOW = 2
EXTRA_ROOMS = [(7, s) for s in range(5)] + [(12, s) for s in range(20)]   # copies of AREA01 / AREA04 (not in rooms.ROOM_COUNTS)


def places(path):
    d = open(path, "rb").read()
    out = defaultdict(list)
    for m, fr, rec, sxy, swh, fl in PLC.iter_unpack(d[:len(d) // PLC.size * PLC.size]):
        if m != 0x31434C50:
            break
        sx, sy = struct.unpack("<hh", struct.pack("<I", sxy))
        sw, sh = struct.unpack("<hh", struct.pack("<I", swh))
        out[fr].append((rec, sx, sy, sw, sh, fl))
    return out


def objects(draws, frames):
    """Distinct objects {key: obj} of one room run."""
    found = {}
    seen_frames = set()
    for fr, pl in sorted(frames.items()):
        sig = hash(tuple(pl))
        if sig in seen_frames:
            continue
        seen_frames.add(sig)
        P = []
        for rec, sx, sy, sw, sh, fl in pl:
            if rec >= len(draws):
                continue
            d = draws[rec]
            if d.depth == 2 or d.w > MAX_PART or d.h > MAX_PART or sw > MAX_PART + 4 or sh > MAX_PART + 4:
                continue
            P.append((d, sx, sy, max(sw, 1), max(sh, 1), fl))
        n = len(P)
        par = list(range(n))
        box = [[p[1], p[2], p[1] + p[3], p[2] + p[4]] for p in P]

        def find(i):
            while par[i] != i:
                par[i] = par[par[i]]
                i = par[i]
            return i
        # the game draws an object's parts one after the other: only parts close in draw order and touching on screen join
        for i in range(n):
            for j in range(i + 1, min(n, i + 1 + ORDER_WINDOW)):
                ri, rj = find(i), find(j)
                if ri == rj:
                    continue
                pi, pj = P[i], P[j]
                if pi[1] > pj[1] + pj[3] + GAP or pj[1] > pi[1] + pi[3] + GAP or \
                   pi[2] > pj[2] + pj[4] + GAP or pj[2] > pi[2] + pi[4] + GAP:
                    continue
                bi, bj = box[ri], box[rj]
                nb = [min(bi[0], bj[0]), min(bi[1], bj[1]), max(bi[2], bj[2]), max(bi[3], bj[3])]
                if nb[2] - nb[0] > MAX_OBJ or nb[3] - nb[1] > MAX_OBJ:
                    continue
                par[rj] = ri
                box[ri] = nb
        groups = defaultdict(list)
        for i in range(n):
            groups[find(i)].append(i)
        for r, idx in groups.items():
            x0, y0, x1, y1 = box[r]
            parts = [[P[i][0].key().hex(), P[i][1] - x0, P[i][2] - y0, P[i][5], P[i][3], P[i][4]] for i in idx]
            k = json.dumps(parts)
            if k not in found:
                found[k] = {"w": x1 - x0, "h": y1 - y0, "parts": parts}
    return found


def _room(exe, data, a, s, every):
    fd, dp = tempfile.mkstemp(suffix=".drw")
    os.close(fd)
    fd, pp = tempfile.mkstemp(suffix=".plc")
    os.close(fd)
    env = dict(os.environ, PORT_DRAWDUMP_PLACE=pp, PORT_DRAWDUMP_EVERY=str(every), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    args = [] if a is None else ["--poke", "900:1F8001B4:1", "--poke", "1250:8009C960:%X:2" % a,
                                 "--poke", "1250:8009C962:%X:2" % s, "--pad-script", GC.PAD]
    cmd = [exe, "--headless", "--skip-movies", "--frames", str(1500 if a is None else GC.FRAMES), "--dump-draws", dp,
           "--data", data] + args
    try:
        try:
            subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=ROOT, env=env, timeout=900)
        except subprocess.TimeoutExpired:
            pass
        draws = GC.load(dp)
        objs = objects(draws, places(pp))
        name = "title" if a is None else "%02d:%d" % (a, s)
        for o in objs.values():
            o["room"] = name
            o["area"] = 0 if a is None else a
        return draws, objs
    finally:
        os.unlink(dp)
        os.unlink(pp)


def run(exe, out, data, jobs=8, every=10, log=print):
    rooms = [(None, 0)] + GC.rooms() + EXTRA_ROOMS
    alld, allo = [], {}
    with ThreadPoolExecutor(jobs) as ex:
        futs = [((a, s), ex.submit(_room, exe, data, a, s, every)) for a, s in rooms]
        for (a, s), f in futs:
            d, o = f.result()
            alld = GC.merge(alld + d)
            new = 0
            for k, v in o.items():
                if k not in allo:
                    allo[k] = v
                    new += 1
            log("%s %5d draws %5d objects (+%d)" % ("title" if a is None else "%02d:%d" % (a, s), len(d), len(o), new))
    GC.save(out + ".drw.gz", alld)
    with gzip.open(out, "wt") as f:
        json.dump({"draws": os.path.basename(out) + ".drw.gz", "objects": list(allo.values())}, f)
    log("%d draws, %d objects -> %s" % (len(alld), len(allo), out))


if __name__ == "__main__":
    import argparse
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--exe", default=os.path.join(ROOT, "build", "port2", "tombi2"))
    ap.add_argument("--data", default=os.path.join(ROOT, "data"))
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--every", type=int, default=10)
    ap.add_argument("--only", help="AREA:SECTION (test one room)")
    a = ap.parse_args()
    if a.only:
        ar, s = map(int, a.only.split(":"))
        d, o = _room(a.exe, a.data, ar, s, a.every)
        print(len(d), "draws", len(o), "objects")
        big = sorted(o.values(), key=lambda v: -len(v["parts"]))[:5]
        for v in big:
            print(v["w"], v["h"], len(v["parts"]))
    else:
        run(a.exe, a.out, a.data, a.jobs, a.every)
