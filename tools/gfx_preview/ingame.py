"""adds the "In game" section to the preview page: captures of the port running a new language (animated WebP of the
headless frame dumps, and stills).  python3 ingame.py SCRATCH   (after menupage.py; run again to refresh)"""
import sys, base64, re, glob, io
from PIL import Image
S = sys.argv[1]
h = open(S + "/tombi_gfx.html", encoding="utf-8").read()
uri = lambda b, mime: "data:%s;base64,%s" % (mime, base64.b64encode(b).decode())

def still(path):
    im = Image.open(path).convert("RGB"); b = io.BytesIO(); im.save(b, "PNG", optimize=True)
    return uri(b.getvalue(), "image/png")

def row(key, word, src, cap, alt):
    return ('<div class="row big"><div class="lab"><span class="k">%s</span><span class="w">%s</span></div>'
            '<figure class="new shot"><img src="%s" alt="%s"><figcaption>%s</figcaption></figure></div>' % (key, word, src, alt, cap))

frame = lambda d, n: sorted(glob.glob("%s/%s/frame_*.png" % (S, d)))[n]
PL = "".join([
    '<p class="sub">The port running Polish as English plus a text patch (headless PC renders, not a device). A test: only these texts are translated.</p>',
    row("Title screen", "WCIŚNIJ START", still(S + "/v13/frame_000930.png"), "The capital Ś is drawn over an unused cell of the title font", "Title screen in Polish"),
    row("Title menu", "WCZYTAJ GRĘ", still(S + "/v13/frame_001050.png"), "Load game, on the carousel", "Title carousel in Polish"),
    row("Loading", "ŁADOWANIE", uri(open(S + "/pl_loading.webp", "rb").read(), "image/webp"), "Animated: the word pulses like the disc's NOW LOADING (draft drawing)", "Loading screen, the word pulsing"),
    row("First line", "Hej, ty z różowymi włosami!", still(frame("v7", 0)), "Dialogue font (16 px) with the Polish letters", "First dialogue line in Polish"),
    row("New event", "Stuletni mędrzec", uri(open(S + "/pl_event.webp", "rb").read(), "image/webp"), "Animated: the letters of the event title dance in (24 px font)", "Event title animation in Polish"),
])
EMPTY = '<p class="sub">No in-game captures for this language yet: only Polish runs in the port so far.</p>'
h = re.sub(r'<div class="sec" data-sec="ingame">.*?</div><!--/ingame-->', '', h, flags=re.S)
for m in list(re.finditer(r'<section class="panel" id="p(\w+)"', h))[::-1]:
    b = h.index('</section>', m.start())
    h = h[:b] + '<div class="sec" data-sec="ingame">' + (PL if m.group(1) == "pl" else EMPTY) + '</div><!--/ingame-->' + h[b:]
if 'data-sec="ingame" aria-pressed' not in h:
    h = h.replace('Select menu (plank and leaf)</button>', 'Select menu (plank and leaf)</button><button type="button" data-sec="ingame" aria-pressed="false">In game (new languages)</button>', 1)
    h = h.replace("[hidden]{display:none!important}", ".shot img{width:min(100%,640px);height:auto;image-rendering:pixelated}\n[hidden]{display:none!important}", 1)
open(S + "/tombi_gfx.html", "w", encoding="utf-8").write(h)
print(len(h), h.count('data-sec="ingame"'))
