"""two sections (game graphics / Select menu), each seen language by language"""
import sys, io, base64, re
S = sys.argv[1]; sys.path.insert(0, S + "/ll")
import menu as M
from PIL import Image
G = M.G
def uri(im):
    """Picture as text for a web page."""
    b = io.BytesIO(); im.save(b, "PNG"); return "data:image/png;base64," + base64.b64encode(b.getvalue()).decode()
CODE = {2: "fr", 3: "de", 4: "it", 5: "nl", 6: "es", 7: "pt", 8: "sv", 9: "da"}
SLOTS = [("tab", "item", "Tab: items"), ("tab", "event", "Tab: events"), ("tab", "status", "Tab: status"), ("tab", "map", "Tab: map"),
         ("tab", "exit", "Tab: exit"), ("leaf", "use", "Leaf: use item"), ("leaf", "view", "Leaf: view"), ("leaf", "sort", "Leaf: sort")]
es_a = Image.open(S + "/v4/frame_001950.png").convert("RGB"); es_b = Image.open(S + "/v5/frame_001950.png").convert("RGB")
ES_BOX = {("tab", "item"): (8, 24, 72, 48), ("leaf", "use"): (4, 50, 60, 89)}
def menu_html(n):
    """Menu rows of an option."""
    ch = {(f, s): (t, w) for f, s, t, w in M.CHANGES.get(n, [])}
    out = ""
    for font, slot, title in SLOTS:
        disc = G.FONTS[font]["labels"][slot][n].replace("|", " ")
        a = M.png(M.original(font, slot, n), M.PAL[font], 3)
        if (font, slot) in ch:
            text, why = ch[(font, slot)]; word = text.replace("|", " ")
            if n == 6:
                box = ES_BOX[(font, slot)]; a, b = (f.crop(box).resize(((box[2]-box[0])*3, (box[3]-box[1])*3), Image.NEAREST) for f in (es_a, es_b)); cap = "Port"
            else:
                b = M.png(M.compose(font, slot, n, text)[0], M.PAL[font], 3); cap = "Port (draft)"
            t = M.TIGHT.get((font, slot, n), 0)
            flag = "Disc: abbreviated. Port: the full word, not abbreviated"
            if n == 3 and slot == "sort": flag = "Disc: abbreviated. Port: not abbreviated, but another word"
            reword = not (why.startswith("the disc abbreviates") or why.startswith("already in the port"))
            if reword: flag = "Disc: not abbreviated. Port: another word"        # a wording change, not an abbreviation
            if t: flag += f"; letters set {t} texel{'s' if t > 1 else ''} closer to fit"
            why = why.replace("the disc abbreviates: ", "disc text: ").replace("already in the port (the disc says ", "already in the port (disc text: ")
            out += f'''<div class="row{"" if reword else " abbr"}"><div class="lab"><span class="k">{title}</span><span class="w">{word}</span><span class="flag{"" if reword else " ab"}">{flag}</span><span class="why">{why}</span></div>
<figure><img src="{uri(a)}" alt="{disc}"><figcaption>Disc</figcaption></figure><div class="arrow" aria-hidden="true">→</div>
<figure class="new"><img src="{uri(b)}" alt="{word}"><figcaption>{cap}</figcaption></figure></div>'''
        else:
            out += f'''<div class="row"><div class="lab"><span class="k">{title}</span><span class="w">{disc}</span><span class="flag">Not abbreviated: as on the disc, no change</span></div>
<figure><img src="{uri(a)}" alt="{disc}"><figcaption>Disc</figcaption></figure></div>'''
    return out
def menu_new(key):
    """Menu rows with the new texts."""
    out = ""
    for font, slot, title in SLOTS:
        text = M.NEW[key][(font, slot)]; word = text.replace("|", " ")
        en = G.FONTS[font]["labels"][slot][1].replace("|", " ")
        a = M.png(M.original(font, slot, 1), M.PAL[font], 3); b = M.png(M.compose(font, slot, 1, text)[0], M.PAL[font], 3)
        t = M.TIGHT.get((font, slot, 1), 0)
        flag = "Not abbreviated" + (f"; letters set {t} texel{'s' if t > 1 else ''} closer to fit" if t else "")
        M.TIGHT.pop((font, slot, 1), None)
        out += f'''<div class="row"><div class="lab"><span class="k">{title}</span><span class="w">{word}</span><span class="flag">{flag}</span><span class="why">disc text (English): "{en}"</span></div>
<figure><img src="{uri(a)}" alt="{en}"><figcaption>Disc (English)</figcaption></figure><div class="arrow" aria-hidden="true">→</div>
<figure class="new"><img src="{uri(b)}" alt="{word}"><figcaption>Port (draft)</figcaption></figure></div>'''
    return out
h = open(S + "/tombi_gfx.html").read()
# drop the stand-alone menu panel and its tab
if 'id="pmenu"' in h:
    a = h.index('<section class="panel" id="pmenu"'); b = h.index('</section>', a) + 10; h = h[:a] + h[b:]
h = re.sub(r'<button role="tab" id="tmenu"[^>]*>[^<]*</button>', '', h)
# every language panel: its rows become the "game" section, a "menu" section follows
for n, c in list(CODE.items()) + [(None, "pl"), (None, "hy")]:
    a = h.index(f'<section class="panel" id="p{c}"'); b = h.index('</section>', a); seg = h[a:b]
    seg = re.sub(r'<div class="sec" data-sec="menu"[^>]*>.*$', '', seg, flags=re.S)
    if 'data-sec="game"' not in seg:
        i = seg.index('</h2>') + 5; seg = seg[:i] + '<div class="sec" data-sec="game">' + seg[i:] + '</div>'
    menu = menu_html(n) if n else menu_new(c)
    seg += f'<div class="sec" data-sec="menu" hidden>{menu}</div>'
    h = h[:a] + seg + h[b:]
if 'class="sections"' not in h:
    h = h.replace('<nav class="tabs" role="tablist">', '<nav class="sections" aria-label="Which graphics"><button type="button" data-sec="game" aria-pressed="true">Game graphics</button><button type="button" data-sec="menu" aria-pressed="false">Select menu (plank and leaf)</button></nav>\n<nav class="tabs" role="tablist">', 1)
    h = h.replace("[hidden]{display:none!important}", ".sections{display:flex;flex-wrap:wrap;gap:0;border-bottom:2px solid var(--line)}.sections button{font:600 1rem var(--display);padding:10px 18px;border:0;border-bottom:3px solid transparent;margin-bottom:-2px;background:none;color:var(--mute);cursor:pointer}.sections button[aria-pressed=\"true\"]{color:var(--fg);border-bottom-color:var(--accent)}.sections button:focus-visible{outline:2px solid var(--accent);outline-offset:-2px}.sec{display:grid;gap:0}.why{font-size:.72rem;color:var(--mute)}.flag{font-size:.74rem;color:var(--mute)}.flag.ab{color:var(--accent);font-weight:500}\n[hidden]{display:none!important}")
    a = h.rindex('<script>'); b = h.index('</script>', a) + 9
    h = h[:a] + """<script>
const bs=[...document.querySelectorAll('.tabs button')],ss=[...document.querySelectorAll('.sections button')];
let lang='fr',sec='game';
try{lang=localStorage.getItem('lang')||lang;sec=localStorage.getItem('sec')||sec}catch(e){}
function paint(){
 if(!document.getElementById('p'+lang))lang='fr';
 bs.forEach(b=>{const on=b.dataset.l===lang;b.setAttribute('aria-selected',on);document.getElementById('p'+b.dataset.l).hidden=!on});
 ss.forEach(b=>b.setAttribute('aria-pressed',b.dataset.sec===sec));
 document.querySelectorAll('.sec').forEach(d=>{d.hidden=d.dataset.sec!==sec});
 try{localStorage.setItem('lang',lang);localStorage.setItem('sec',sec)}catch(e){}
}
bs.forEach(b=>b.onclick=()=>{lang=b.dataset.l;paint()});
ss.forEach(b=>b.onclick=()=>{sec=b.dataset.sec;paint()});
paint();
</script>""" + h[b:]
open(S + "/tombi_gfx.html", "w").write(h)
print(h.count('data-sec="menu"'), len(h))
