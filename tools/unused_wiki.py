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
             "match": "same drawing as one with a known palette", "guess": "chosen by eye among the palettes loaded with it"}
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
    nav = "".join('<a href="%s.html"%s>%s</a>' % (p, ' class="on" aria-current="page"' if p == page else "", esc(t)) for p, t, _ in [("index", "Overview", "")] + D.PAGES)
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


def picture(pid, gfx):
    """One picture block: the sheet, its animations and where every part and palette is."""
    g = gfx[pid]
    o = ['<div class="pic" data-pic="%s"><div class="shots"></div><div class="missing">Picture not generated. Run <code>python3 tools/unused_gfx.py</code> with your own disc extracted.</div>' % pid]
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


def entry(e, gfx):
    """One entry."""
    o = ['<article id="%s" data-sure="%s">' % (e["id"], e["sure"])]
    if e["icon"]:
        o.append('<div class="icon" data-icon="%s" title="Run tools/unused_gfx.py to see it"></div>' % attr(e["icon"]))
    o.append('<h3><a href="#%s">%s</a></h3>' % (e["id"], esc(e["title"])))
    o.append('<p class="tags"><span class="tag %s" title="%s">%s</span><span class="tag build">%s</span></p>'
             % (e["sure"].replace(" ", "-"), SURE_TIP[e["sure"]], SURE[e["sure"]], esc(e["build"])))
    o.append("<p>%s</p>" % esc(e["what"]))
    o += [picture(p, gfx) for p in e["pics"]]
    for k in e.get("sounds", ()):
        o.append('<div class="snd" data-snd="%s"><span>Sample %s</span><span class="missing">not generated: run <code>python3 tools/unused_gfx.py</code></span></div>' % (attr(k), k.split(":")[1]))
    o.append("<dl>")
    for k, v in e["where"]:
        o.append("<dt>%s</dt><dd>%s</dd>" % (esc(k), esc(v)))
    o.append("<dt>%s</dt><dd>%s</dd>" % ("Evidence" if e["sure"] in ("not unused", "dropped") else "Why it is unused" if e["sure"] != "uncertain" else "What we checked", esc(e["evidence"])))
    for k, lab in (("purpose", "Notes"),):
        if e[k]:
            v = e[k][0].upper() + e[k][1:] if e[k][0].isalpha() else e[k]
            o.append("<dt>%s</dt><dd>%s</dd>" % (lab, esc(v if v.endswith((".", ")", "?")) else v + ".")))
    return "\n".join(o) + "</dl></article>"


def functions_page(fns):
    """The list of functions, by group."""
    o = ['<p class="note">These are finished functions that no code calls and no table points at. Most are not cut features: the compiler copied them into the function that used them, or the '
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


def section_page(page, gfx):
    """The entries of one page, grouped."""
    es = [e for e in D.ENTRIES if e["page"] == page]
    groups = list(dict.fromkeys(e["group"] for e in es))
    o = []
    if len(es) > 6:
        o.append('<p class="toc">%s</p>' % "".join('<a href="#%s">%s (%d)</a>' % (slug(g), esc(g), sum(e["group"] == g for e in es)) for g in groups))
    for g in groups:
        o.append('<section id="%s"><h2>%s</h2>' % (slug(g), esc(g)))
        o += [entry(e, gfx) for e in es if e["group"] == g]
        o.append("</section>")
    return "\n".join(o)


def slug(s):
    """Anchor of a group title."""
    return "s-" + re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")


def index_body(fns):
    """The overview."""
    n = {p: sum(e["page"] == p for e in D.ENTRIES) for p, _, _ in D.PAGES}
    n["functions"] = len(fns)
    o = ['<div class="cards">']
    for p, t, what in D.PAGES:
        o.append('<a class="card" href="%s.html"><b>%s</b><span class="n">%s</span><span>%s</span></a>' % (p, esc(t), n[p], esc(what)))
    o.append("</div><section><h2>How sure each entry is</h2><dl class=\"legend\">")
    for k in SURE:
        o.append('<dt><span class="tag %s">%s</span></dt><dd>%s.</dd>' % (k.replace(" ", "-"), SURE[k], SURE_TIP[k]))
    o.append("""</dl></section>
<section><h2>Pictures and sounds</h2>
<p>This repository ships no game graphics or audio. The pages say where everything is (file, position, size, colour depth and palette), and a script draws it from your own disc:</p>
<pre>python3 tools/unused_gfx.py</pre>
<p>It needs Python with Pillow and the European disc extracted as the <a href="../../README.md">README</a> explains. The demo pictures appear when those discs are there too (<code>tools/disc_fetch.sh</code>). Reload the page afterwards.</p>
<p id="state" class="note" data-none="Pictures have not been generated on this computer yet."></p></section>
<section><h2>Reading a palette</h2>
<p>A CLUT is the row of 16 colours a sprite is drawn with. <code>0x780A</code> means VRAM x = (value &amp; 0x3F) x 16 and y = value &gt;&gt; 6, here 160, 480. Each area loads its own rows, so the same drawing takes other colours in another room.
Every entry says which file the row comes from and how we know it is the right one.</p></section>
<section><h2>What was searched</h2>
<p>The European disc (SCES-01331): every program file, the room placement records, the scene scripts, the dialogue banks, the sprite tables of the 20 areas and the sound banks. A thing is listed when no code, table or script reaches it.
References built at run time are the limit of the method, which is why some entries stay uncertain. The other discs were used to compare and for the demo section.</p></section>""")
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
    snd = man.pop("sounds")
    assert not set(gfx) - set(man), ("draw them first with tools/unused_gfx.py", set(gfx) - set(man))
    names = {n for m in man.values() for n in [m.get("sheet")] + [a["src"] for a in m["anims"]] + list((m.get("icons") or {}).values()) if n}
    names |= set(snd.values())
    man["sounds"] = snd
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
        assert e["page"] in pages and e["sure"] in SURE, e["id"]
        for p in e["pics"]:
            assert p in gfx, (e["id"], p)
        if e["icon"]:
            pid, n = e["icon"].split("/")
            assert pid in gfx, e["icon"]
            assert any(str(p["frame"]).split()[-1] == n for p in gfx[pid]["parts"]) or pid == "item-iron-wheel", e["icon"]
        if e["docs"]:
            assert os.path.exists(os.path.join(OUT, e["docs"][1])), (e["id"], e["docs"])
    used = {p for e in D.ENTRIES for p in e["pics"]} | {e["icon"].split("/")[0] for e in D.ENTRIES if e["icon"]}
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
        pages[p] = shell(p, t, lead, functions_page(fns) if p == "functions" else section_page(p, gfx))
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
    idx = [[e["title"], names[e["page"]], "%s.html#%s" % (e["page"], e["id"]), " ".join([e["what"], e["evidence"], e["purpose"] or "", " ".join("%s %s" % w for w in e["where"])]).replace("`", "")]
           for e in D.ENTRIES]
    idx += [[f["name"], names["functions"], "functions.html#f-%s" % f["name"], f["note"] + " " + " ".join("0x" + a for _, a in f["at"][:1])] for f in fns]
    with open(os.path.join(out, "search.js"), "w") as fh:
        fh.write("window.UNUSED_INDEX = [\n" + ",\n".join(json.dumps(x) for x in idx) + "\n];\n")
    if out != OUT:
        site_versions(out)
    print("%d pages, %d entries, %d functions" % (len(pages), len(D.ENTRIES), len(fns)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
