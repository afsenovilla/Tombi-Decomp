#!/usr/bin/env python3
"""The "Tombi! Rewilded" / "Tomba! Rewilded" title logo (--rewilded-logo, port2/runtime/rewilded.c) as outlines.

  python3 tools/rewilded_logo.py TOMBI.svg TOMBA.svg [-o port2/runtime/rewilded_logo.inc]

The two SVG files are the port's own drawings (flat paths, one colour each, painted in order).  Their curves are cut
into straight pieces, thinned to TOL drawing units and written as coordinates; the port paints them at start-up at the
size it needs.  No picture is stored.  Needs numpy only.
"""
import argparse
import re

import numpy as np

TOL = 0.12         # units of the drawing (about 600 wide; a pixel of the title is 2.7 of them, 0.33 at 8x)
Q = 32             # coordinates in 1/32 unit


def contours(d):
    """the path's closed contours (absolute M L C Z only)"""
    tok = re.findall(r"[MLCZ]|-?\d*\.?\d+(?:e-?\d+)?", d)
    out, cur, i, cmd = [], [], 0, ""
    while i < len(tok):
        if tok[i] in "MLCZ":
            cmd = tok[i]
            i += 1
            if cmd == "Z":
                out.append(cur)
                cur = []
            continue
        n = 6 if cmd == "C" else 2
        v = [float(t) for t in tok[i:i + n]]
        i += n
        if cmd == "M":
            if cur:
                out.append(cur)
            cur, cmd = [(v[0], v[1])], "L"
        elif cmd == "L":
            cur.append((v[0], v[1]))
        else:
            p0, p1, p2, p3 = np.array(cur[-1]), np.array(v[:2]), np.array(v[2:4]), np.array(v[4:])
            for k in range(1, 9):
                t = k / 8
                q = (1 - t) ** 3 * p0 + 3 * t * (1 - t) ** 2 * p1 + 3 * t * t * (1 - t) * p2 + t ** 3 * p3
                cur.append((float(q[0]), float(q[1])))
    if cur:
        out.append(cur)
    return out


def thin(p):
    """Douglas-Peucker on an open run of points"""
    keep, todo = {0, len(p) - 1}, [(0, len(p) - 1)]
    while todo:
        a, b = todo.pop()
        if b - a < 2:
            continue
        d = p[b] - p[a]
        n = np.hypot(*d)
        r = p[a + 1:b] - p[a]
        e = np.abs(d[0] * r[:, 1] - d[1] * r[:, 0]) / n if n > 1e-9 else np.hypot(r[:, 0], r[:, 1])
        k = int(e.argmax())
        if e[k] > TOL:
            k += a + 1
            keep.add(k)
            todo += [(a, k), (k, b)]
    return p[sorted(keep)]


def ring(c):
    """Points of a closed outline, without repetitions."""
    p = np.array(c)
    if np.hypot(*(p[0] - p[-1])) < 1e-6:
        p = p[:-1]
    if len(p) < 3:
        return None
    far = int(np.hypot(*(p - p[0]).T).argmax())          # two halves, between two points far apart
    q = np.vstack([thin(p[:far + 1])[:-1], thin(np.vstack([p[far:], p[:1]]))[:-1]])
    x, y = q[:, 0], q[:, 1]
    if len(q) < 3 or abs(np.dot(x, np.roll(y, 1)) - np.dot(y, np.roll(x, 1))) / 2 < 0.15:
        return None
    return q


def emit(name, path):
    """Writes the shape of an SVG as a C table."""
    svg = open(path, encoding="utf-8").read()
    x0, y0, w, h = map(float, re.search(r'viewBox="([^"]*)"', svg).group(1).split())
    layers, pts = [], 0
    for fill, d in re.findall(r'<path[^>]*?fill="(#[0-9a-f]+)"[^>]*?\sd="([^"]*)"', svg):
        if len(fill) == 4:
            fill = "#" + "".join(c * 2 for c in fill[1:])
        rs = [r for r in map(ring, contours(d)) if r is not None]
        layers.append((int(fill[1:], 16), rs))
        pts += sum(map(len, rs))
    data = []
    for colour, rs in layers:
        data += [colour >> 16, colour >> 8 & 255, colour & 255, len(rs)]
        for r in rs:
            data.append(len(r))
            for x, y in r:
                data += [round((x - x0) * Q), round((y - y0) * Q)]
    lines, line = [], "   "
    for v in data:
        s = " %d," % v
        if len(line) + len(s) > 118:
            lines.append(line)
            line = "   "
        line += s
    lines.append(line)
    print("%s: %d layers, %d points, %.0f x %.0f" % (name, len(layers), pts, w, h))
    return "#define %s_W %d   /* the drawing's size, 1/%d unit */\n#define %s_H %d\n#define %s_LAYERS %d\n" % (
        name, round(w * Q), Q, name, round(h * Q), name, len(layers)) + \
        "static const short %s[] = {\n%s\n};\n" % (name, "\n".join(lines))


def main():
    """Command line entry."""
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tombi")
    ap.add_argument("tomba")
    ap.add_argument("-o", default="port2/runtime/rewilded_logo.inc")
    a = ap.parse_args()
    out = "/* made by tools/rewilded_logo.py: the outlines of the port's own title logos (no pixels).  Each layer: r, g, b,\n" \
          "   contours; each contour: points, then x, y (1/%d unit).  Painted in order, even-odd. */\n" % Q
    with open(a.o, "w", encoding="utf-8") as f:
        f.write(out + "#if PORT_VERSION_USA\n" + emit("RL_TOMBA", a.tomba) + "#else\n" + emit("RL_TOMBI", a.tombi) + "#endif\n")


if __name__ == "__main__":
    main()
