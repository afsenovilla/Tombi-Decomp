import sys, io, base64, re
sys.argv = [sys.argv[0], sys.argv[1]]
sys.path.insert(0, sys.argv[1] + "/ll")
import newlangs as N
S = sys.argv[1]
h = open(S + "/tombi_gfx.html").read()
def uri(im):
    """Picture as text for a web page."""
    b = io.BytesIO(); im.save(b, "PNG"); return "data:image/png;base64," + base64.b64encode(b.getvalue()).decode()
# the English originals: the first panel's "disc" images
st = h.index('id="pfr"'); seg = h[st:h.index('</section>', st)]
o = re.findall(r'src="(data:[^"]+)"', seg); orig = dict(loading=o[0], load=o[2], save=o[4], tryagain=o[6])
def row(title, word, src_o, src_n, cls=""):
    """One row of the page: the word before and after."""
    return f'''<div class="row {cls}"><div class="lab"><span class="k">{title}</span><span class="w">{word}</span></div>
<figure><img src="{src_o}" alt="English original"><figcaption>Disc (English)</figcaption></figure>
<div class="arrow" aria-hidden="true">→</div>
<figure class="new"><img src="{src_n}" alt="{word}"><figcaption>Port (draft)</figcaption></figure></div>'''
for key, sp in N.LANGS.items():
    im = N.build(key); w = sp['words']
    panel = f'''<section class="panel" id="p{key}" role="tabpanel" aria-labelledby="t{key}" hidden><h2>{sp['name']} <span class="tag">new language</span></h2>
<p class="sub">Not on the disc: a first draft. The words are mine and need a native speaker's check.</p>
{row("NOW LOADING", w[0], orig['loading'], uri(im['loading']), "big")}{row("LOAD", w[1], orig['load'], uri(im['load']))}{row("SAVE", w[2], orig['save'], uri(im['save']))}{row("TRY AGAIN", w[3], orig['tryagain'], uri(im['tryagain']))}</section>'''
    if f'id="p{key}"' in h:
        a = h.index(f'<section class="panel" id="p{key}"'); b = h.index('</section>', a) + 10; h = h[:a] + panel + h[b:]
    else:
        h = h.replace('</nav>', f'<button role="tab" id="t{key}" aria-controls="p{key}" data-l="{key}" class="newlang">{sp["name"]}</button></nav>', 1)
        a = h.index('<script>'); h = h[:a] + panel + "\n" + h[a:]
if ".newlang" not in h:
    h = h.replace("--display:", "--new:#8a4fd0;--display:", 1)
    h = h.replace("--accent:#6cc08a;", "--accent:#6cc08a;--new:#b794f0;")
    h = h.replace("[hidden]{display:none!important}", ".tabs button.newlang{border-color:var(--new);color:var(--new)}.tabs button.newlang[aria-selected=\"true\"]{background:var(--new);border-color:var(--new);color:var(--bg)}.tag{font:500 .7rem var(--body);letter-spacing:.06em;text-transform:uppercase;color:var(--new);border:1px solid var(--new);border-radius:999px;padding:2px 8px;vertical-align:middle}\n[hidden]{display:none!important}")
h = re.sub(r"let s='[a-z]+'", "let s='pl'", h)
open(S + "/tombi_gfx.html", "w").write(h)
print(h.count("newlang"), len(h))
