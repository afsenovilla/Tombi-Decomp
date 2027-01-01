#!/usr/bin/env python3
"""Builds the unused content index: docs/unused/*.html, static pages that open straight from disk.

  python3 tools/unused_wiki.py          write the pages
  python3 tools/unused_wiki.py --check  only check the data (ids, picture names, links)
  python3 tools/unused_wiki.py --site DIR   write the public copy (gh-pages `unusedcontent/`, docs/AGENT_GUIDE.md section 7): with the pictures, GIFs and sounds
                                            or sounds, links to the repository, and a chooser for the visitor's own pictures

Input: tools/unused_wiki_data.py (the entries), docs/unused/tables/gfx.json (where each picture is, tools/unused_gfx.py --meta) and
docs/unused/tables/functions.json (tools/unused_functions.py).  The pages hold no game graphics: they show docs/unused/img/ when
tools/unused_gfx.py has filled it from the reader's own disc."""
import html
import hashlib
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import unused_wiki_data as D    # noqa: E402

OUT = os.path.join(os.path.dirname(HERE), "docs", "unused")
REPO = "https://github.com/afsenovilla/Tombi-Decomp"
SURE = {"verified": "Verified unused", "inferred": "Unused, meaning inferred", "uncertain": "Uncertain", "dropped": "Dropped after the demo", "not unused": "Not unused"}
SURE_TIP = {"verified": "Checked in the disc's code and data: nothing reaches it. This is about its use: what it was meant to be can still be our reading", "inferred": "The facts are checked; what it was for, or part of its look, is our reading",
            "dropped": "Present in a demo disc and missing from the finished game", "uncertain": "It looks unused, but a use our tools cannot see is still possible", "not unused": "Listed because it is often taken for cut content"}
CLUT_SURE = {"table": "given by the game's sprite or icon table", "code": "set by the object's code", "model": "given by the 3D model that draws it",
             "match": "same drawing as one that the game shows with this palette", "guess": "chosen by eye among the palettes loaded with it", "borrowed": "taken from another room: the one that holds the drawing has none for it",
             "wrong": "what the game's table says, but wrong for this drawing",
             "tried": "only a test: the game does not use it here"}
PIC_TITLE = {"item-pipe-painted": "The icon in its right colours, painted by us", "item-pipe-pickup": "The object in the game world", "item-pipe": "The icon as the game's table colours it",
             "item-pipe-rows": "The icon with each of the menu's icon palettes", "event-icons": "In their right colours", "event-icons-table": "The wrong ones, as the game's table colours them"}
THEORY_LEVEL = {"disc": "Backed by the disc", "guess": "Our guess"}
GROUPS = [
    ("engine", "Engine", "Tasks, objects, collisions, camera and drawing helpers in the main program."),
    ("player", "Player library", "Tomba's own helpers. The library is linked into every area, so most appear 17 times."),
    ("area", "Areas", "Code of one area: event steps, one-shot triggers, people and objects."),
    ("civilization", "Civilization towns", "Talk and scenery code of the cut towns. Only what has no caller at all: the towns' other code has callers but never runs."),
    ("topdown", "Overhead rooms", "Code shared by the rooms seen from above."),
    ("script", "Scene script engine", "The older runner of the scene scripts and its operations."),
    ("menu", "Menus", "Inventory, memory card and options."),
    ("stub", "Empty functions", "Functions that do nothing, or only pass the call on."),
    ("library", "Sony libraries", "Psy-Q and BIOS routines the linker brought along and the game never calls."),
]


def esc(s):
    """HTML text, with `code` marks."""
    return re.sub(r"`([^`]+)`", r"<code>\1</code>", html.escape(str(s), quote=False))


def attr(s):
    """HTML attribute value."""
    return html.escape(str(s), quote=True)


def shell(page, title, lead, body):
    """One complete page."""
    def link(p, t):
        """One line of the menu."""
        return '<a href="%s.html"%s>%s</a>' % (p, ' class="on" aria-current="page"' if p == page else "", esc(t))
    nav = link("index", "Overview") + "".join("<p>%s</p>%s" % (esc(g), "".join(link(p, t) for p, t, _ in ps)) for g, ps in D.NAV)
    return """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>%s</title>
<link rel="stylesheet" href="wiki.css">
</head>
<body data-page="%s">
<a class="skip" href="#main">Skip to content</a>
<header><div class="bar"><a class="home" href="index.html">Tomba! unused content</a>
<button id="menu" type="button" aria-expanded="false" hidden>Sections</button>
<input id="q" type="search" placeholder="Search everything" aria-label="Search everything" autocomplete="off"></div></header>
<div id="results" hidden></div>
<div class="cols"><nav aria-label="Sections">%s</nav>
<main id="main">
<h1>%s</h1>
<p class="lead">%s</p>
%s
</main></div>
<script src="img/manifest.js"></script>
<script src="search.js"></script>
<script src="wiki.js"></script>
</body>
</html>
""" % (attr(title if page == "index" else title + " - Tomba! unused content"), page, nav, esc(title), esc(lead), body)


def chip(build):
    """The label that says which disc something comes from."""
    d = D.DISCS[build]
    return '<span class="tag disc %s" title="Disc it was taken from">%s <small>%s</small></span>' % d[:3]


def source(build, files):
    """The line under a picture or beside a sound: its disc and its files there."""
    names = list(dict.fromkeys(files))
    return '<p class="src">Taken from: %s %s</p>' % (chip(build), ", ".join("<code>%s</code>" % esc(n) for n in names[:3]) + (" and %d more" % (len(names) - 3) if len(names) > 3 else ""))


def clut_line(pals, icon=False):
    """The palettes to use, in one line: number, place in VRAM, file, and how we know."""
    use = [p for p in pals if p["sure"] not in ("tried", "wrong")]
    if not use:
        return ""
    lab = "Icon CLUT" if icon else "Best CLUT we found" if all(p["sure"] == "guess" for p in use) else "Right CLUT" if len(use) == 1 else "Right CLUTs"
    one = ["<code>%s</code>%s, %s" % (p["clut"], " at VRAM (%d, %d)" % tuple(p["xy"]) if p["xy"] else "", esc(p["src"])) for p in use]
    how = "; ".join(dict.fromkeys(CLUT_SURE[p["sure"]] for p in use))
    return '<p class="src">%s: %s%s (%s)</p>' % (lab, "; ".join(one[:4]), "; and %d more in the table" % (len(one) - 4) if len(one) > 4 else "", how)


def icons(e):
    """[(picture/frame, caption)] of an entry's small icons."""
    return [(e["icon"], "")] if isinstance(e["icon"], str) else e["icon"] or []


def icon_clut(icon, caption, gfx):
    """The palette line of an icon; says so when the disc's own table points at a wrong one."""
    pid, n = icon.split("/")
    g = gfx[pid]
    part = [p for p in g["parts"] if str(p["frame"]).split()[-1] == n]
    line = clut_line([dict(p, sure=part[0].get("clut_how", p["sure"])) for p in g["pals"] if p["clut"] == part[0]["clut"]], True) if part else ""
    if caption:
        line = line.replace("Icon CLUT", "%s: CLUT" % esc(caption))
    if part and "clut_table" in part[0]:
        line += '<p class="src wrong"><span class="tag wrongclut">Wrong CLUT on the disc</span> The game\'s table points at <code>%s</code> for this icon. It is shown here with the right one.</p>' % part[0]["clut_table"]
    return line


def discs_page(fns):
    """Every entry, sorted by the disc it comes from."""
    o = ['<p class="note">The label is the disc a thing was taken from and studied on. The same leftover can also be on other versions of the game; an entry says so when we compared them.</p>',
         '<p class="toc">%s</p>' % "".join('<a href="#d-%s">%s (%d)</a>' % (d[0], esc(d[1]), sum(e["build"] == b for e in D.ENTRIES)) for b, d in D.DISCS.items())]
    for b, d in D.DISCS.items():
        o.append('<section id="d-%s"><h2>%s <small>%s</small></h2><p class="lead">%s</p><dl class="bydisc">' % (d[0], esc(d[1]), d[2], esc(d[3])))
        for p, t, _ in D.PAGES:
            es = [e for e in D.ENTRIES if e["build"] == b and e["page"] == p]
            if es:
                o.append('<dt>%s (%d)</dt><dd><ul>%s</ul></dd>' % (esc(t), len(es), "".join('<li><a href="%s.html#%s">%s</a></li>' % (p, e["id"], esc(e["title"])) for e in es)))
            if p == "functions" and d[0] == "pal":
                o.append('<dt>%s (%d)</dt><dd><a href="functions.html">The full list</a></dd>' % (esc(t), len(fns)))
        o.append("</dl></section>")
    return "\n".join(o)


def picture(pid, gfx, build):
    """One picture block: the sheet, its animations and where every part and palette is."""
    g = gfx[pid]
    o = ["<h4>%s</h4>" % esc(PIC_TITLE[pid]) if pid in PIC_TITLE else "", '<div class="pic" data-pic="%s"><div class="shots"></div><div class="missing">Picture not generated. Run <code>python3 tools/unused_gfx.py</code> with your own disc extracted.</div>' % pid,
         source(build, [p["file"] for p in g["parts"]] or g.get("files", [])), clut_line(g["pals"], pid == "item-pipe")]
    bad = [p for p in g["parts"] if "clut_table" in p]
    if bad:
        o.append('<p class="src wrong"><span class="tag wrongclut">Wrong CLUT on the disc</span> %d of these are shown with the right palette, not with the one of the game\'s table: %s.</p>'
                 % (len(bad), "; ".join("%s: %s, the table says %s" % (str(p["frame"]).split()[-1], p["clut"], p["clut_table"]) for p in bad)))
    if g["pals"]:
        o.append('<table class="pals"><caption>Palettes (CLUT)</caption><tr><th>CLUT</th><th>VRAM x, y</th><th>File and row</th><th>How we know</th><th>Colours</th></tr>')
        for p in g["pals"]:
            o.append('<tr data-clut="%s"><td><code>%s</code></td><td>%s</td><td>%s</td><td>%s</td><td class="sw"></td></tr>'
                     % (p["clut"], p["clut"], "%d, %d" % tuple(p["xy"]) if p["xy"] else "", esc(p["src"]), esc(CLUT_SURE.get(p["sure"], p["sure"]))))
        o.append("</table>")
    if g["parts"]:
        o.append('<details><summary>Where the pixels are (%d part%s)</summary><div class="scroll"><table><tr><th>Frame</th><th>File</th><th>VRAM page</th><th>u, v</th><th>Size</th><th>Depth</th><th>CLUT</th></tr>'
                 % (len(g["parts"]), "" if len(g["parts"]) == 1 else "s"))
        for p in g["parts"]:
            clut = "<code>%s</code>" % p["clut"] if p["clut_xy"] else esc("%s of %s" % (p["clut"], p["clut_src"]))
            o.append("<tr><td>%s</td><td>%s</td><td>%s</td><td>%d, %d</td><td>%d x %d</td><td>%d bpp</td><td>%s</td></tr>"
                     % (esc(str(p["frame"]).replace("frame ", "")), esc(p["file"]), "%d, %d" % tuple(p["page"]) if p["page"] else "", *p["uv"], *p["size"], p["bpp"], clut))
        o.append("</table></div></details>")
    if g["anims"]:
        o.append('<details><summary>Animations (%d)</summary><div class="scroll"><table><tr><th>Script</th><th>What it shows</th><th>Frames (ticks; one tick is one screen refresh: 1/50 s on the PAL disc, 1/60 s on the Japanese demos)</th></tr>' % len(g["anims"]))
        for a in g["anims"]:
            fr = " ".join("%s(%d)" % (n, t) for n, t in a["frames"]) if pid != "wings-glide" else "32 steps of 2 ticks"
            o.append("<tr><td><code>%s</code></td><td>%s</td><td>%s</td></tr>" % (esc(a["name"]), esc(a["note"]), fr))
        o.append("</table></div></details>")
    return "".join(o) + "</div>"


def related(ids):
    """Links to the other entries of the same story."""
    by = {e["id"]: e for e in D.ENTRIES}
    return "<p>Related: %s</p>" % ", ".join('<a href="%s.html#%s">%s</a>' % (by[i]["page"], i, esc(by[i]["title"])) for i in ids) if ids else ""


def entry(e, gfx):
    """One entry."""
    o = ['<article id="%s" data-disc="%s">' % (e["id"], D.DISCS[e["build"]][0])]
    if e["icon"]:
        o.append('<div class="icons">%s</div>' % "".join('<figure class="icon" data-icon="%s" title="Run tools/unused_gfx.py to see it">%s</figure>'
                                                         % (attr(i), "<figcaption>%s</figcaption>" % esc(c) if c and len(icons(e)) > 1 else "") for i, c in icons(e)))
    o.append('<h3><a href="#%s">%s</a></h3>' % (e["id"], esc(e["title"])))
    o.append('<p class="tags"><span class="tag %s" title="%s">%s</span>%s</p>'
             % (e["sure"].replace(" ", "-"), SURE_TIP[e["sure"]], SURE[e["sure"]], chip(e["build"])))
    o.append("<p>%s</p>" % esc(e["what"]))
    o += [icon_clut(i, c if len(icons(e)) > 1 else "", gfx) for i, c in icons(e)]
    o += [picture(p, gfx, e["build"]) for p in e["pics"]]
    if e["video"]:
        o.append('<div class="vid" data-vid="%s"><div class="missing">Movie not generated. Run <code>python3 tools/unused_gfx.py</code> with your own disc extracted.</div></div>' % e["video"])
    snd = e.get("sounds", ())
    for k in snd:
        f, n = k.split(":")
        f = f.split("/", 1)[1] if "/" in f else "SOUND/" + f
        o.append('<div class="snd" data-snd="%s"><span>%s</span><span class="missing">not generated: run <code>python3 tools/unused_gfx.py</code></span>%s</div>'
                 % (attr(k), "Sample %s" % n if len(snd) < 5 else "%s %s" % (f.split("/")[-1], n), source(e["build"], [f]) if len(snd) < 5 else ""))
    if e["table"]:
        head, rows = e["table"]
        o.append('<div class="scroll"><table><tr>%s</tr>%s</table></div>' % ("".join("<th>%s</th>" % esc(h) for h in head), "".join("<tr>%s</tr>" % "".join("<td>%s</td>" % esc(c) for c in r) for r in rows)))
    o.append("<dl>")
    for k, v in e["where"]:
        o.append("<dt>%s</dt><dd>%s</dd>" % (esc(k), esc(v)))
    o.append("<dt>%s</dt><dd>%s</dd>" % ("Evidence" if e["sure"] in ("not unused", "dropped") else "Why it is unused" if e["sure"] != "uncertain" else "What we checked", esc(e["evidence"])))
    if e["id"] in D.THEORY:
        level, text, see = D.THEORY[e["id"]]
        o.append('<dt>Theory</dt><dd class="theory"><p><span class="tag %s">%s</span> %s</p>%s</dd>' % ({"disc": "disc-backed"}.get(level, level), THEORY_LEVEL[level], esc(text), related(see)))
    st = [x for x in D.STORIES if any(e["id"] in ids.split() for _, ids in x[5])]
    if st:
        o.append('<dt>Part of</dt><dd>%s</dd>' % ", ".join('<a href="stories.html#%s">%s</a>' % (x[0], esc(x[1])) for x in st))
    for k, lab in (("purpose", "Notes"),):
        if e[k]:
            v = e[k][0].upper() + e[k][1:] if e[k][0].isalpha() else e[k]
            o.append("<dt>%s</dt><dd>%s</dd>" % (lab, esc(v if v.endswith((".", ")", "?")) else v + ".")))
    return "\n".join(o) + "</dl></article>"


def functions_page(fns):
    """The list of functions, by group."""
    o = ['<p class="src">All of them taken from: %s</p>' % chip("PAL retail (SCES-01331)"),
         '<p class="note">These are finished functions that no code calls and no table points at. Most are not cut features: the compiler copied them into the function that used them, or the '
         "linker brought a whole library. The interesting ones are explained in <a href=\"mechanics.html\">Code: mechanics and leftovers</a>. A call through a computed address would be invisible to this scan.</p>",
         '<p class="toc">%s</p>' % "".join('<a href="#g-%s">%s (%d)</a>' % (g, esc(t), sum(f["group"] == g for f in fns)) for g, t, _ in GROUPS)]
    for g, t, what in GROUPS:
        part = [f for f in fns if f["group"] == g]
        o.append('<section id="g-%s"><h2>%s</h2><p class="lead">%s</p><div class="scroll"><table class="fns"><tr><th>Function</th><th>What it does</th><th>Bytes</th><th>Address</th></tr>' % (g, esc(t), esc(what)))
        for f in part:
            at = "%s 0x%s" % tuple(f["at"][0])
            if len(f["at"]) > 1:
                at = "<details><summary>%s and %d more</summary>%s</details>" % (at, len(f["at"]) - 1, "<br>".join("%s 0x%s" % tuple(x) for x in f["at"][1:]))
            by = "<br><small>Only called by %s</small>" % ", ".join("<code>%s</code>" % esc(c) for c in f["callers"]) if f["callers"] else ""
            name = '<a href="../../%s">%s</a>' % (attr(f["src"]), esc(f["name"])) if f["src"] else esc(f["name"])
            o.append('<tr id="f-%s"><td><code>%s</code></td><td>%s%s</td><td>%s</td><td>%s</td></tr>' % (attr(f["name"]), name, esc(f["note"]), by, "{:,}".format(f["size"]), at))
        o.append("</table></div></section>")
    return "\n".join(o)


def memory_page():
    """The map of the video memory: docs/VRAM.md (tools/vram_map.py) as a page."""
    def inline(t):
        """Bold, code and links of one line."""
        t = esc(t)
        t = re.sub(r"`([^`]*)`", r"<code>\1</code>", t)
        t = re.sub(r"\*\*([^*]*)\*\*", r"<b>\1</b>", t)
        t = re.sub(r"\[([^\]]*)\]\(unused/([^)]*)\)", r'<a href="\2">\1</a>', t)
        return re.sub(r"\[([^\]]*)\]\(CUT_CONTENT.md\)", '<a href="scenery.html">Objects and scenery</a>', t)
    text = open(os.path.join(OUT, "..", "VRAM.md"), encoding="utf-8").read()
    text = re.sub(r" Written by `tools.*?by hand\.", "", text, flags=re.S).replace(', "Finds in the video memory", and, with pictures, in the [index of unused content](unused/index.html)', "")
    text = text.replace("are in the table of [", "are in [")
    o, toc, opened = [], [], False
    for b in text.split("\n\n")[1:]:
        ls = [x for x in b.strip("\n").split("\n") if x]
        if not ls:
            continue
        if ls[0].startswith("#"):
            h, t = ls[0].split(" ", 1)
            if h == "##":
                o.append("</section>" * opened + '<section id="%s"><h2>%s</h2>' % (slug(t), inline(t)))
                toc.append('<a href="#%s">%s</a>' % (slug(t), inline(t)))
                opened = True
            else:
                o.append('<h3 id="%s">%s</h3>' % (slug(t), inline(t)))
            ls = ls[1:]
        if ls and ls[0].startswith("|"):
            rows = [[inline(c.strip()) for c in x.strip("|").split("|")] for x in ls if not x.startswith("|--")]
            o.append('<div class="scroll"><table class="mem"><tr>%s</tr>%s</table></div>' % ("".join("<th>%s</th>" % c for c in rows[0]), "".join("<tr>%s</tr>" % "".join("<td%s>%s</td>" % (' class="nw"' if re.match(r"\(\d|\d+ x|<code>|same$|<b>differs", c) else "", c) for c in r) for r in rows[1:])))
        elif ls and ls[0].startswith("- "):
            o.append("<ul>%s</ul>" % "".join("<li>%s</li>" % inline(x) for x in re.split(r" - (?=\*\*)", " ".join(x.strip() for x in ls)[2:])))
        elif ls:
            o.append("<p>%s</p>" % inline(" ".join(ls)))
    return o[0] + '<p class="toc">%s</p>' % "".join(toc) + "\n".join(o[1:]) + "</section>" * opened


def section_page(page, gfx):
    """The entries of one page, grouped."""
    es = [e for e in D.ENTRIES if e["page"] == page]
    groups = list(dict.fromkeys(e["group"] for e in es))
    o = []
    builds = [b for b in D.DISCS if any(e["build"] == b for e in es)]
    if len(builds) > 1:
        o.append('<p class="filter" hidden>Show: <button data-disc="" aria-pressed="true">All (%d)</button>%s</p>' % (len(es), "".join(
            '<button data-disc="%s" aria-pressed="false">%s (%d)</button>' % (D.DISCS[b][0], esc(D.DISCS[b][1]), sum(e["build"] == b for e in es)) for b in builds)))
    else:
        o.append('<p class="src">Everything on this page was taken from: %s</p>' % chip(builds[0]))
    if page == "demos":
        groups.sort(key=DEMO_ORDER.index)
    if len(es) > 3:
        o.append(contents([(slug(g), g, [e for e in es if e["group"] == g]) for g in groups]))
    for g in groups:
        o.append('<section id="%s"><h2>%s</h2>' % (slug(g), esc(g)))
        o += [entry(e, gfx) for e in es if e["group"] == g]
        o.append("</section>")
    if D.ELSEWHERE.get(page):
        by = {e["id"]: e for e in D.ENTRIES}
        o.append('<section class="elsewhere"><h2>On other pages</h2><p>These belong here too, but are explained with the disc or the code they come from.</p><ul class="links">%s</ul></section>' % "".join(
            "<li>%s %s</li>" % (entry_link(by[i]), chip(by[i]["build"])) for i in D.ELSEWHERE[page]))
    return "\n".join(o)


DEMO_ORDER = ["PrePre Vol. 8 (PCPX-96084)", "Hyper PlayStation Re-mix No. 12 (SLPM-80167)", "Japanese demo (SLPM-80165)", "Yoi Ko to Yoi Otona no PlayStation Taikenban Vol. 2 (PAPX-90023)",
              "PrePre Vol. 9 (PCPX-96093)", "Dengeki PlayStation D5 (SLPM-80186)"]       # from the oldest


def count(n):
    """"1 entry", "2 entries"."""
    return "%d %s" % (n, "entry" if n == 1 else "entries")


def entry_link(e):
    """A link to an entry, with its title."""
    return '<a href="%s.html#%s">%s</a>' % (e["page"], e["id"], esc(e["title"]))


def contents(groups):
    """The index at the top of a page: [(anchor, title, entries)]."""
    return '<div class="contents"><b>On this page</b><dl>%s</dl></div>' % "".join(
        '<dt><a href="#%s">%s</a></dt><dd>%s</dd>' % (a, esc(t), "".join('<a href="#%s">%s</a>' % (e["id"], esc(e["title"])) for e in es)) for a, t, es in groups)


def thumb(pic):
    """A small picture, filled in by wiki.js."""
    return '<span class="thumb" data-thumb="%s"></span>' % attr(pic) if pic else ""


def stories_page():
    """The cut quests and places: what happened, and every entry that is left of each one."""
    by = {e["id"]: e for e in D.ENTRIES}
    pages = {p: t for p, t, _ in D.PAGES}
    o = ['<p class="note">The texts put together what the discs say: titles, hints, lines and code. Where something is our reading and not written on a disc, the entry itself says so.</p>', '<div class="cards stories">']
    o += ['<a class="card" href="#%s">%s<b>%s</b><span>%s</span></a>' % (i, thumb(pic), esc(t), esc(short)) for i, t, pic, short, _, _ in D.STORIES]
    o.append("</div>")
    for i, t, pic, short, text, parts in D.STORIES:
        o.append('<section id="%s" class="story"><h2>%s</h2>%s%s<dl>' % (i, esc(t), thumb(pic), "".join("<p>%s</p>" % esc(x) for x in text)))
        for head, ids in parts:
            o.append('<dt>%s</dt><dd><ul class="links">%s</ul></dd>' % (esc(head), "".join("<li>%s <small>%s</small></li>" % (entry_link(by[x]), esc(pages[by[x]["page"]])) for x in ids.split())))
        o.append("</dl></section>")
    return "\n".join(o)


def timeline_page():
    """Every known version, from the table of docs/BUILDS.md, in the order they were built."""
    text = open(os.path.join(OUT, "..", "BUILDS.md"), encoding="utf-8").read().split("## Tomba! 2")[0]
    ids = {d[2]: d for d in D.DISCS.values()}
    o = ['<p class="note">The date is the one written inside the program of each disc. All are in the order they were built, which is not always the order in which they were sold.</p>',
         '<div class="scroll"><table class="builds"><tr><th>Built</th><th>Version</th><th>Serial</th><th>Languages</th><th>Came out</th><th>On this site</th></tr>']
    for line in text.split("\n"):
        c = [x.strip() for x in line.strip("|").split("|")]
        if not re.match(r"\| \d", line):
            continue
        serial = c[5].rstrip("#")
        key = "proto-us" if "prototype" in c[2] and c[3] == "NTSC" else c[5]
        d = ids.get(c[5]) or (D.DISCS["Prototype of 1998-02-03"] if key == "proto-us" else None)
        note = D.VERSION_NOTES.get(key, "")
        cls = ' class="here"' if d else ""
        o.append("<tr%s><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s%s</td></tr>" % (
            cls, c[1].split(" ")[0], esc(c[2].replace(" no. PlayStation", " no PlayStation")), esc(serial if serial != "–" else "none"), esc({"JP": "Japanese", "US": "English"}.get(c[4], c[4])), esc(c[6] if c[6] not in ("–", "") else "never sold" if "prototype" in c[2] else ""),
            '<a href="discs.html#d-%s">%s</a>. ' % (d[0], count(sum(D.DISCS[e["build"]][0] == d[0] for e in D.ENTRIES))) if d else "", esc(note)))
    o.append("""</table></div>
<section><h2>What changed on the way</h2><dl class="steps">
<dt>June 1997</dt><dd>PrePre Vol. 8: one village, with another look, other drawings of Tomba and its own enemies. The list of events already has 169 titles.</dd>
<dt>September 1997</dt><dd>Hyper Re-mix No. 12: the red Kokka birds arrive, and most of the village's lines are already the final ones.</dd>
<dt>October and November 1997</dt><dd>The Japanese demo, Taikenban Vol. 2, PrePre Vol. 9 with the Dwarf Village, and Dengeki D5. Tomba has been drawn again. Many items and events still have placeholder names.</dd>
<dt>December 1997</dt><dd>The Japanese game is finished. The maps of the three towns are already gone; their people and lines stay.</dd>
<dt>February 1998</dt><dd>The prototype: the Japanese game with a first English text.</dd>
<dt>March 1998</dt><dd>The American game, with a new text, different voices for each kind of character and longer movies.</dd>
<dt>July and August 1998</dt><dd>The European games, in nine languages over two discs, and a second edition of each a month later.</dd></dl></section>""")
    return "\n".join(o)


def about_page():
    """What the labels mean and how everything was found."""
    o = ['<section><h2>How sure each entry is</h2><dl class="legend">']
    for k in SURE:
        o.append('<dt><span class="tag %s">%s</span></dt><dd>%s.</dd>' % (k.replace(" ", "-"), SURE[k], SURE_TIP[k]))
    o.append("""</dl><p>An entry can also have a <b>Theory</b>: what the thing was for, or which cut event it belonged to. <span class="tag disc-backed">Backed by the disc</span> means that a text, title or script
on one of the discs says so; <span class="tag guess">Our guess</span> means that nothing confirms it.</p></section>
<section><h2>Where things come from</h2><p>Every entry, picture and sound carries the label of the disc it was taken from. The same leftover can also be on other versions of the game; an entry says so when we compared them.</p></section>
<section><h2>Reading a palette</h2>
<p>A CLUT is the row of 16 colours a sprite is drawn with. <code>0x780A</code> means VRAM x = (value &amp; 0x3F) x 16 and y = value &gt;&gt; 6, here 160, 480. Each area loads its own rows, so the same drawing takes other colours in another room.
Every entry says which file the row comes from and how we know it is the right one. When the disc points at a wrong one, the picture is shown with the right palette and the entry says so.</p></section>
<section><h2>Animations and sounds</h2><p>The animations run at the speed of the game: 50 steps per second on the European disc and 60 on the Japanese ones. The moves that the game plays once stop for a second on the last drawing before they start again. The fastest ones also have a slower copy, and its name says how much. The sounds are played at 22,050 Hz, because the disc does not say at which note each sample was recorded.</p></section>
<section><h2>What was searched</h2>
<p>The European disc (SCES-01331): every program file, the room placement records, the scene scripts, the dialogue banks, the sprite tables of the 20 areas, the whole video memory and the sound banks. A thing is listed when no code, table or script reaches it.
References built at run time are the limit of the method, which is why some entries stay uncertain. The other discs were used to compare, and for what only they have.</p></section>""")
    return "\n".join(o)


def slug(s):
    """Anchor of a group title."""
    return "s-" + re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")


FEATURED = ("story-civilization", "story-funga", "story-kokka", "story-graffiti", "story-tomba", "story-village")     # stories shown on the first page


def index_body(fns):
    """The overview."""
    n = {p: sum(e["page"] == p for e in D.ENTRIES) for p, _, _ in D.PAGES}
    n["functions"], n["discs"], n["stories"] = len(fns), len(D.DISCS), len(D.STORIES)
    n["memory"] = "%s files" % len(set(re.findall(r"`((?:SYSTEM|AREA\d\d)/[^`]*)` \| \(", open(os.path.join(OUT, "..", "VRAM.md"), encoding="utf-8").read())))
    n["timeline"], n["about"] = len(re.findall(r"(?m)^\| \d+ \|", open(os.path.join(OUT, "..", "BUILDS.md"), encoding="utf-8").read().split("## Tomba! 2")[0])), ""
    by = {x[0]: x for x in D.STORIES}
    o = ['<section><h2>Start with a story</h2><div class="cards stories">']
    o += ['<a class="card" href="stories.html#%s">%s<b>%s</b><span>%s</span></a>' % (i, thumb(by[i][2]), esc(by[i][1]), esc(by[i][3])) for i in FEATURED]
    o.append('</div><p><a href="stories.html">All %d stories</a></p></section>' % len(D.STORIES))
    for g, ps in D.NAV:
        o.append('<section><h2>%s</h2><div class="cards">' % esc(g))
        o += ['<a class="card" href="%s.html"><b>%s</b><span class="n">%s</span><span>%s</span></a>' % (p, esc(t), n[p], esc(what)) for p, t, what in ps]
        o.append("</div></section>")
    o.append('<section><h2>Where everything comes from</h2><p>Every entry, picture and sound carries the label of the disc it was taken from.</p><dl class="legend">')
    for b, d in D.DISCS.items():
        k = sum(e["build"] == b for e in D.ENTRIES)
        o.append('<dt>%s</dt><dd><a href="discs.html#d-%s">%s</a>%s. %s</dd>' % (chip(b), d[0], count(k), " and the %d functions" % len(fns) if d[0] == "pal" else "", esc(d[3])))
    o.append("""</dl></section>
<section><h2>Pictures and sounds</h2>
<p>This repository ships no game graphics or audio. The pages say where everything is (file, position, size, colour depth and palette), and a script draws it from your own disc:</p>
<pre>python3 tools/unused_gfx.py</pre>
<p>It needs Python with Pillow, ffmpeg for the movies, and the European disc extracted as the <a href="../../README.md">README</a> explains. The demo pictures appear when those discs are there too (<code>tools/disc_fetch.sh</code>). Reload the page afterwards.</p>
<p id="state" class="note" data-none="Pictures have not been generated on this computer yet."></p></section>""")
    return "\n".join(o)


SITE_PICTURES = """<section id="pictures"><h2>Pictures and sounds</h2>
<p>The pictures, animations and sounds were taken from the discs, each sprite with its own palette, by a script of the <a href="%s">Tombi-Decomp</a> project (<code>tools/unused_gfx.py</code>).
The game, its graphics and its sounds belong to their owners.</p></section>""" % REPO


def site_page(page, text):
    """A page of the public copy: links to the repository, not for search engines."""
    text = re.sub(r'href="\.\./\.\./([^"]+)"', r'href="%s/blob/master/\1"' % REPO, text)
    text = re.sub(r'href="\.\./([^"]+)"', r'href="%s/blob/master/docs/\1"' % REPO, text)
    text = text.replace('<link rel="stylesheet"', '<meta name="robots" content="noindex">\n<link rel="stylesheet"')
    if page == "index":
        text, n = re.subn(r"<section><h2>Pictures and sounds</h2>.*?</section>", lambda m: SITE_PICTURES, text, flags=re.S)
        assert n == 1
    return text


def version(path):
    """Short fingerprint of a file's content."""
    return hashlib.sha1(open(path, "rb").read()).hexdigest()[:8]


def site_versions(out):
    """Adds each script's and style sheet's fingerprint to its address in the public pages."""
    for f in sorted(os.listdir(out)):
        if f.endswith(".html"):
            p = os.path.join(out, f)
            text = open(p).read()
            for n in ("wiki.css", "wiki.js", "search.js", "img/manifest.js"):
                assert '"%s"' % n in text, (f, n)
                text = text.replace('"%s"' % n, '"%s?v=%s"' % (n, version(os.path.join(out, n))))
            with open(p, "w") as fh:
                fh.write(text)


def site_pictures(out, gfx):
    """Copies the pictures, GIFs and sounds of the manifest to the public copy.  It goes to gh-pages only."""
    man = json.load(open(os.path.join(OUT, "img", "manifest.json")))
    snd, vid = man.pop("sounds"), man.pop("videos")
    missing = {e["video"] for e in D.ENTRIES if e["video"]} - set(vid) | {k for e in D.ENTRIES for k in e.get("sounds", ())} - set(snd)
    assert not missing, ("make them first with tools/unused_gfx.py", missing)
    assert not set(gfx) - set(man), ("draw them first with tools/unused_gfx.py", set(gfx) - set(man))
    names = {n for m in man.values() for n in [m.get("sheet")] + [a["src"] for a in m["anims"]] + list((m.get("icons") or {}).values()) if n}
    names |= set(snd.values()) | {n for v in vid.values() for n in v.values()}
    man["sounds"], man["videos"] = snd, vid
    os.makedirs(os.path.join(out, "img"), exist_ok=True)
    for n in names:
        shutil.copyfile(os.path.join(OUT, "img", n), os.path.join(out, "img", n))
    text = json.dumps(man)
    for n in names:         # the address changes with the content, so a browser never mixes old pictures with new ones
        text = text.replace('"%s"' % n, '"%s?v=%s"' % (n, version(os.path.join(out, "img", n))))
    with open(os.path.join(out, "img", "manifest.js"), "w") as fh:
        fh.write("window.UNUSED_IMG = %s;\n" % text)
    print("%d pictures and sounds" % len(names))


def check(gfx, fns):
    """Consistency of the data: stops at the first problem."""
    ids = [e["id"] for e in D.ENTRIES]
    assert len(ids) == len(set(ids)), "repeated id"
    pages = {p for p, _, _ in D.PAGES}
    for e in D.ENTRIES:
        assert e["page"] in pages and e["sure"] in SURE and e["build"] in D.DISCS, e["id"]
        for p in e["pics"]:
            assert p in gfx, (e["id"], p)
        for i, _ in icons(e):
            pid, n = i.split("/")
            assert pid in gfx, i
            assert any(str(p["frame"]).split()[-1] == n for p in gfx[pid]["parts"]) or pid == "item-iron-wheel", i
        if e["docs"]:
            assert os.path.exists(os.path.join(OUT, e["docs"][1])), (e["id"], e["docs"])
    for i, (level, _, see) in D.THEORY.items():
        assert i in ids and level in THEORY_LEVEL and set(see) <= set(ids), (i, set(see) - set(ids))
    for i, _, pic, _, _, parts in D.STORIES:
        assert i not in ids and (not pic or pic.startswith(("video:", "icons:")) or pic in gfx), (i, pic)
        assert set(" ".join(x for _, x in parts).split()) <= set(ids), i
    assert all(set(v) <= set(ids) for v in D.ELSEWHERE.values())
    used = {p for e in D.ENTRIES for p in e["pics"]} | {i.split("/")[0] for e in D.ENTRIES for i, _ in icons(e)}
    assert not set(gfx) - used, ("pictures no entry shows", set(gfx) - used)
    assert {f["group"] for f in fns} <= {g for g, _, _ in GROUPS}
    for f in fns:
        assert not f["src"] or os.path.exists(os.path.join(OUT, "..", "..", f["src"])), f["src"]


def main(argv):
    """Command line."""
    gfx = json.load(open(os.path.join(OUT, "tables", "gfx.json")))
    fns = json.load(open(os.path.join(OUT, "tables", "functions.json")))
    check(gfx, fns)
    if "--check" in argv:
        return 0
    pages = {"index": shell("index", "Tomba! unused content", "Everything found on the discs of Tombi! / Tomba! that the finished game never uses: what it is, where it is and how we know.", index_body(fns))}
    for p, t, lead in D.PAGES:
        pages[p] = shell(p, t, lead, {"functions": lambda: functions_page(fns), "memory": memory_page, "discs": lambda: discs_page(fns), "stories": stories_page, "timeline": timeline_page,
                                             "about": about_page}.get(p, lambda: section_page(p, gfx))())
    pages["sprites"] = shell("sprites", "This page was split", "The sprites are now on four pages.", '<ul class="links">%s</ul>' % "".join('<li><a href="%s.html">%s</a></li>' % (p, esc(t)) for p, t, _ in dict(D.NAV)["Pictures"]))
    out = OUT
    if "--site" in argv:
        out = argv[argv.index("--site") + 1]
        os.makedirs(out, exist_ok=True)
        for f in ("wiki.css", "wiki.js"):
            shutil.copyfile(os.path.join(OUT, f), os.path.join(out, f))
        pages = {p: site_page(p, text) for p, text in pages.items()}
        site_pictures(out, gfx)
    for p, text in pages.items():
        with open(os.path.join(out, p + ".html"), "w") as fh:
            fh.write(text)
    names = {p: t for p, t, _ in D.PAGES}
    idx = [[e["title"], names[e["page"]] + ", " + D.DISCS[e["build"]][1], "%s.html#%s" % (e["page"], e["id"]), " ".join([e["what"], e["evidence"], e["purpose"] or "", " ".join("%s %s" % w for w in e["where"]), " ".join(" ".join(r) for r in e["table"][1]) if e["table"] else "", e["build"], D.THEORY.get(e["id"], ("", ""))[1]]).replace("`", "")]
           for e in D.ENTRIES]
    idx = [[x[1], "Cut stories", "stories.html#" + x[0], x[3] + " " + " ".join(x[4])] for x in D.STORIES] + idx
    idx += [[f["name"], names["functions"] + ", European game", "functions.html#f-%s" % f["name"], f["note"] + " " + " ".join("0x" + a for _, a in f["at"][:1])] for f in fns]
    with open(os.path.join(out, "search.js"), "w") as fh:
        fh.write("window.UNUSED_INDEX = [\n" + ",\n".join(json.dumps(x) for x in idx) + "\n];\n")
    if out != OUT:
        site_versions(out)
    print("%d pages, %d entries, %d functions" % (len(pages), len(D.ENTRIES), len(fns)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
