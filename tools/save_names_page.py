#!/usr/bin/env python3
"""The page with every place name of the save screen: each room beside the name its save gets, from your own disc.

  python3 tools/save_names_page.py                  # USA: build/port2-scus94236/tombi2 + data_usa (docs/USA.md)
  python3 tools/save_names_page.py --version jp     # first: Japan, only the saves (build/port2-slps01144/tombi2 + data_jp)
  python3 tools/save_names_page.py --page-only      # only the text again, with the pictures already made
  python3 tools/save_names_page.py --version pal --out /tmp/pal   # the European disc's pictures, to compare (no page)

Every room is opened from the debug area select, a save is forced there (--menu FRAME:4) and the row of the save list is
put under the picture of the room. Writes build/unusedsaves/: index.html, usa-AREA.webp and jp-AREA.webp (one column of rooms per area) and
usa.json (the rooms in each column, those that do not load and the names of the disc's list). They are game graphics:
never commit them to master. The page is published on its own, outside the site's menu, as `unusedsaves/` of the gh-pages
branch (docs/AGENT_GUIDE.md "Website").
"""
import argparse, html, json, os, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

from PIL import Image, ImageStat

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOMS = [6, 5, 6, 6, 20, 4, 3, 5, 4, 7, 9, 5, 20, 2, 8, 0, 7, 11, 3, 3]  # rooms of every area (area 15 is empty)
# binary, data folder, address of the area number, first line of the save row in the frame
VERSIONS = {"usa": ("build/port2-scus94236/tombi2", "data_usa", 0x8009BCC8, 70),
            "pal": ("build/port2/tombi2", "data", 0x8009C960, 86),
            "jp": ("build/port2-slps01144/tombi2", "data_jp", 0x8009E508, 94)}
EARLY = {(4, 5), (4, 12), (4, 17), (9, 6)}  # rooms Tombi leaves on his own (the thief throws him out, the slide ends)
W, H = 512, 452  # a cell: the room at 4:3 (384 lines) and the save row under it


JH = 141                 # height of a cell of the Japanese sheets: the save alone


def usa_names(path=os.path.join(ROOT, "data_usa", "SYSTEM", "DSPSUB2.BIN")):
    """The names the American save list has for every area and room, read from the disc's own table."""
    data, base, table = open(path, "rb").read(), 0x800E7388, 0x800F5C10
    word = lambda o: struct.unpack_from("<I", data, o)[0]

    def text(o):
        out = ""
        while (g := struct.unpack_from("<H", data, o)[0]) != 0xFFFF:
            # digits from 0x5A, A-F from 0x64, everything else ASCII + 0x4A; 0xFFFD breaks the line
            out += "" if g == 0xFFFD else chr(g - (0x2A if 0x5A <= g < 0x64 else 0x23 if 0x64 <= g < 0x6A else 0x4A))
            o += 2
        return " ".join(out.split())

    lists = [word(table - base + 4 * a) - base for a in range(20)]
    ends = sorted(set(lists)) + [table - base]
    return [[text(word(o) - base) for o in range(p, next(e for e in ends if e > p), 4)] for p in lists]


def run(ver, area, sec, out, menu):
    """Opens the room and saves in it from frame `menu`; the frames of `out`: the room before, the save list after."""
    exe, data, game, _ = VERSIONS[ver]
    os.makedirs(out + "/sv", exist_ok=True)
    cmd = [exe, "--data", data, "--headless", "--skip-movies", "--save-dir", out + "/sv",
           "--poke", "900:1F8001B4:1", "--poke", f"1250:{game:X}:{area:X}:2", "--poke", f"1250:{game + 2:X}:{sec:X}:2",
           "--frames", str(menu + 510), "--dump-frames", out, "--dump-every", "10",
           "--dump-from", str(menu - 100), "--pad-script", "1000:start,1300:circle:3," + (
               f"{menu + 250}:circle:4,{menu + 400}:triangle:4" if ver == "jp" else
               f"{menu + 250}:cross:4,{menu + 310}:left:4,{menu + 400}:cross:4")]
    if ver == "jp":     # --menu does not know the Japanese game's task: what openMenuScreen(4) writes
        for w in ("800A6120:0", "800A6132:4", "800A6136:0", "1F8003B8:2", "1F8003BA:0", "801FD84C:3", "801FD84E:0"):
            cmd += ["--poke", f"{menu}:{w}:2"]
    else:
        cmd += ["--menu", f"{menu}:4"]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    with open(out + "/log", "w") as log:
        try:
            subprocess.run(cmd, cwd=ROOT, env=env, stdout=log, stderr=log, timeout=90)
        except subprocess.TimeoutExpired:
            pass
    room, name = (f"{out}/frame_{f:06d}.png" for f in (menu - (30 if menu < 1600 else 100), menu + 500))
    if not os.path.exists(name):
        return None
    return Image.open(room).convert("RGB"), Image.open(name).convert("RGB")


def cell(ver, area, sec, tmp):
    """The picture of one room, or None when the room does not load."""
    got = run(ver, area, sec, f"{tmp}/{area}-{sec}", 1900)
    # A scene or a slide may have moved Tombi out of the room by then: save as soon as the room is on screen.
    if got and ((area, sec) in EARLY or ImageStat.Stat(got[0].convert("L")).mean[0] < 18):
        got = run(ver, area, sec, f"{tmp}/{area}-{sec}-early", 1570)
    if not got:
        return None
    top = VERSIONS[ver][3]
    if ver == "jp":     # only the save: the page puts it under the American picture of the room
        return got[1].crop((0, top, 160, top + 44)).resize((W, JH), Image.LANCZOS)
    im = Image.new("RGB", (W, H))
    im.paste(got[0].resize((W, 384), Image.LANCZOS), (0, 0))
    im.paste(got[1].crop((30, top, 300, top + 36)).resize((W, H - 384), Image.LANCZOS), (0, 384))
    return im


AREAS = ["Village of All Beginnings", "Forest of 100 Flowers", "Dwarf Village", "Stormy Mountain and Lava Caves", "Haunted Mansion",
         "Baccus Village", "Go-kart race and Mermaid's Rock", "Forest of 100 Flowers, purified", "Baccus Lake",
         "Mushroom Forest and inside the mansion", "Masakari Jungle", "Lumberjack Factory", "Haunted Mansion, purified",
         "Flower Tower and ending", "Evil Pig areas", "", "Clock Tower", "Iron Castle", "Village of Civilization",
         "Dwarf Village, purified, and Hidden Village"]
ODD = [(13, 0, "The top of the Flower Tower. No dialogue in the English game mentions a Pig Island."),
       (13, 1, "The hut in the ending. Its area has only one name in the list, so the game runs past the end and reads the "
               "first name of the next area."),
       (9, 1, "The beach with the cave. It has the same name as the rooms inside the mansion.")]
CUT = [(11, 0), (16, 0), (17, 0)]
# The names of the Japanese save list and what they mean, by area and section, as the forced saves show them.
MANSION = [("マンション北側", "North Side of the Mansion"), ("マンション西側", "West Side of the Mansion"),
           ("マンション南側", "South Side of the Mansion"), ("マンション東側", "East Side of the Mansion"),
           ("日向の部屋", "Sunny Room"), ("盗賊小部屋１", "Thief's Small Room 1"), ("泳ぎの部屋", "Swimming Room"),
           ("鍵穴の部屋", "Keyhole Room"), ("潜りの部屋", "Diving Room"), ("試練の部屋", "Room of Trials"),
           ("笑いの部屋", "Laughing Room"), ("文明の部屋", "Civilization Room"), ("塞ぎの部屋", "Blocking Room"),
           ("からくりの部屋", "Trick Room"), ("太陽の聖火台", "Sacred Fire Stand of the Sun"),
           ("１０００年の部屋", "1000 Year Room"), ("日陰の部屋", "Shade Room"), ("盗賊小部屋２", "Thief's Small Room 2"),
           ("盗賊小部屋３", "Thief's Small Room 3"), ("泣きの部屋", "Crying Room")]
FLOWERS = [("百花の森", "Forest of a Hundred Flowers")] * 2 + [
    ("グラグラ桟橋", "Wobbly Pier"), ("高見ヤグラ", "Lookout Tower"), ("恵みの広場", "Plaza of Blessings")]
DWARF = [("ドワーフの集落", "Dwarf Settlement"), ("ドワーフの広場", "Dwarf Plaza")]
JAPAN = {
    0: [("始まりの村", "Village of Beginnings"), ("始まりの森", "Forest of Beginnings")]
       + [("１００年老人の小屋", "Hut of the 100 Year Old Man")] * 2 + [("納屋の裏", "Behind the Barn"), ("ふるいけ", "Old Pond")],
    1: FLOWERS, 7: FLOWERS,
    2: DWARF + [("地下ロウ", "Underground Prison"), ("地下迷宮内部", "Inside the Underground Maze"),
                ("億年老人の部屋", "Room of the 100 Million Year Old Man"), ("あやしい小部屋", "Suspicious Small Room")],
    3: [("風の谷", "Valley of Wind")] * 2 + [("マグマの洞くつ", "Magma Cave"), ("大トリの巣", "Nest of the Great Bird")]
       + [("風の谷", "Valley of Wind")] * 2,
    4: MANSION, 12: MANSION,
    5: [("バッカスの村", "Village of Bacchus"), ("中央公園", "Central Park")] * 2,
    6: [("ダートモトクロス", "Dirt Motocross")] + [("人魚の歌岩", "The Mermaid's Singing Rock")] * 2,
    8: [("バッカスの桟橋", "Pier of Bacchus"), ("バッカスの湖", "Lake of Bacchus")] * 2,
    9: [("キノコの森", "Mushroom Forest")] + [("屋敷", "Mansion")] * 5 + [("リーフスライダー", "Leaf Slider")],
    10: [("マサカリ族の密林", "Jungle of the Masakari Tribe"), ("泳ぎの川", "Swimming River"),
         ("老木の丘", "Hill of the Old Tree"), ("からくり村", "Trick Village")] * 2 + [("万年老人の部屋", "Room of the 10,000 Year Old Man")],
    11: [("木人の町", "Town of the Wood People"), ("木人の加工場", "Workshop of the Wood People"), ("かれいど", "Dried-up Well")],
    13: [("ブタ島外壁", "Pig Island, Outer Wall"), ("魔ブタエリア１", "Evil Pig Area 1")],
    14: [(f"魔ブタエリア{'１２３４５６７８'[i]}", f"Evil Pig Area {i + 1}") for i in range(8)],
    16: [("石人の町", "Town of the Stone People")] + [("時計台", "Clock Tower")] * 6,
    17: [("鉄人の町", "Town of the Iron People")] + [("鉄の城", "Iron Castle")] * 10,
    18: [("文明の町", "Town of Civilization"), ("さんさろ", "Three-Way Crossing"), ("魔女の小屋", "Witch's Hut")],
    19: DWARF + [("隠れ里", "Hidden Village")]}
STYLE = """:root{color-scheme:light dark;--bg:#f4f7f1;--fg:#1d2a22;--dim:#56665b;--card:#fff;--line:#d5dfd3;--acc:#c2347f}
@media(prefers-color-scheme:dark){:root{--bg:#141a16;--fg:#e8efe9;--dim:#9aaa9f;--card:#1e2621;--line:#334038;--acc:#f27db6}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.5 system-ui,sans-serif}
main{max-width:1200px;margin:auto;padding:20px 16px 60px}h1{font-size:1.8rem;line-height:1.2;margin:.3em 0}
h2{font-size:1.25rem;margin:2em 0 .5em}p{max-width:68ch;margin:.4em 0 .8em}span,figcaption p{color:var(--dim)}
.g{display:grid;grid-template-columns:repeat(auto-fill,minmax(min(100%,260px),1fr));gap:16px}
figure{margin:0;background:var(--card);border:1px solid var(--line);border-radius:10px;overflow:hidden}
.r.j{aspect-ratio:512/141;border-top:1px solid var(--line)}
.odd figure{border:2px solid var(--acc)}.r{aspect-ratio:512/452;background-repeat:no-repeat}
figcaption{padding:8px 12px 12px}figcaption p{margin:.3em 0 0;font-size:.93rem}figcaption span{font-size:.85rem;white-space:nowrap}
input{width:100%;max-width:420px;margin-top:32px;padding:10px 12px;font:inherit;color:inherit;background:var(--card);
border:1px solid var(--line);border-radius:8px}table{border-collapse:collapse;width:100%;max-width:760px}
th,td{text-align:left;padding:7px 10px 7px 0;border-bottom:1px solid var(--line);vertical-align:top}[hidden]{display:none!important}"""


def page(out):
    """Writes index.html from usa.json and the pictures beside it."""
    d = json.load(open(f"{out}/usa.json"))
    names, areas = d["names"], {int(a): s for a, s in d["areas"].items()}

    def name(a, s):
        # the purified areas are saved with the numbers of the first ones (resolveAreaVariant)
        a = {7: 1, 12: 4}.get(a, 2 if a == 19 and s < 2 else a)
        return names[a][s] if s < len(names[a]) else names[a + 1][s - len(names[a])]

    jp = json.load(open(f"{out}/jp.json"))["areas"]

    def strip(a, s):
        """The save of the Japanese version, with its name written out and translated."""
        n, i, (j, t) = len(jp[str(a)]), jp[str(a)].index(s), JAPAN[a][s]
        y = 100 * i / (n - 1) if n > 1 else 0
        return (f'<div class="r j" role="img" aria-label="The same save in the Japanese version" style="background-image:'
                f'url(jp-{a:02}.webp);background-size:100% {100 * n}%;background-position:0 {y:.4f}%"></div>'
                f'<figcaption><b lang="ja">{j}</b><p>{html.escape(t)}</p></figcaption>')

    def card(a, s, note=""):
        n, i, t = len(areas[a]), areas[a].index(s), html.escape(name(a, s))
        y = 100 * i / (n - 1) if n > 1 else 0
        return (f'<figure data-n="{html.escape((name(a, s) + " " + " ".join(JAPAN[a][s])).lower())}"><div class="r" role="img" aria-label="The room and its save, {t}" style="background-image:'
                f'url(usa-{a:02}.webp);background-size:100% {100 * n}%;background-position:0 {y:.4f}%"></div>'
                f'<figcaption><b>{t}</b> <span>{a}:{s}</span>{f"<p>{html.escape(note)}</p>" if note else ""}</figcaption>{strip(a, s)}</figure>')

    odd = "".join(card(*o) for o in ODD)
    cut = "".join(f'<li><b>{html.escape(name(a, s))}</b> <span>{a}:{s}</span> · <b lang="ja">{JAPAN[a][s][0]}</b>, '
                  f'{html.escape(JAPAN[a][s][1])}</li>' for a, s in CUT)
    every = "".join(f'<section><h2>{html.escape(AREAS[a])}</h2><div class="g">{"".join(card(a, s) for s in areas[a])}</div></section>'
                    for a in sorted(areas))
    desc = "Every place name on Tomba!'s save screen, room by room, with the ones that don't match the place."
    text = f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tomba! save screen place names</title><meta name="description" content="{desc}">
<meta name="robots" content="noindex">
<meta property="og:title" content="Tomba! save screen place names"><meta property="og:description" content="{desc}">
<style>{STYLE}</style></head><body><main>
<h1>Tomba! save screen place names</h1>
<p>A save stores only two numbers, the area and the room. The save screen uses them to look up the place in its own list of names,
which is separate from the signs and the dialogue. That is why it can show names you never see anywhere else.</p>
<p>These pictures are from the American version. I forced a save in all {sum(map(len, areas.values()))} rooms that load, and each one shows the room with the name it got.
The European version in English shows the same names, except that "Large Keyhole Room" is just "Keyhole Room".</p>
<p>Under each one is the same save in the Japanese version, with its name and my translation. The same three names are odd there too,
and the Flower Tower is also "Pig Island".</p>
<section class="odd"><h2>Names that don't match the place</h2><div class="g">{odd}</div></section>
<section><h2>Names of places that were cut</h2><p>The list still has these three towns. Their rooms are empty, and the game crashes if you force your way in.</p><ul>{cut}</ul></section>
<input id="q" type="search" placeholder="Search a name" aria-label="Search a name"><div id="all">{every}</div>
</main><script>
const q = document.getElementById("q");
q.oninput = () => {{
  const v = q.value.trim().toLowerCase();
  for (const s of document.querySelectorAll("#all section")) {{
    let n = 0;
    for (const f of s.querySelectorAll("figure")) n += !(f.hidden = !f.dataset.n.includes(v));
    s.hidden = !n;
  }}
}};
</script></body></html>
"""
    with open(f"{out}/index.html", "w", encoding="utf-8") as f:
        f.write(text)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--version", choices=sorted(VERSIONS), default="usa")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "unusedsaves"))
    ap.add_argument("-j", type=int, default=os.cpu_count() or 2)
    ap.add_argument("--page-only", action="store_true")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    if a.page_only:
        return page(a.out)
    rooms = [(x, s) for x, n in enumerate(ROOMS) for s in range(n)]
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(a.j) as pool:
        got = dict(zip(rooms, pool.map(lambda r: cell(a.version, *r, tmp), rooms)))
    index = {"areas": {}, "missing": [list(r) for r in rooms if not got[r]]}
    for x in range(len(ROOMS)):
        secs = [s for s in range(ROOMS[x]) if got[x, s]]
        if not secs:
            continue
        h = got[x, secs[0]].height
        sheet = Image.new("RGB", (W, h * len(secs)))
        for i, s in enumerate(secs):
            sheet.paste(got[x, s], (0, h * i))
        sheet.save(f"{a.out}/{a.version}-{x:02}.webp", quality=84, method=6)
        index["areas"][x] = secs
    if a.version == "usa":
        index["names"] = usa_names()
    with open(f"{a.out}/{a.version}.json", "w") as f:
        json.dump(index, f)
    print(f"{a.version}: {sum(map(bool, got.values()))} rooms, missing {index['missing']}")
    if a.version == "usa":
        page(a.out)


if __name__ == "__main__":
    sys.exit(main())
