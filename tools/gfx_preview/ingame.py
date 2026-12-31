"""adds the "In game" section to the preview page: captures of the port running a new language (animated WebP of the
headless frame dumps, and stills).  python3 ingame.py SCRATCH   (after menupage.py; run again to refresh)"""
import sys, base64, re, glob, io
from PIL import Image
S = sys.argv[1]
h = open(S + "/tombi_gfx.html", encoding="utf-8").read()
uri = lambda b, mime: "data:%s;base64,%s" % (mime, base64.b64encode(b).decode())

def still(path):
    """Reads a capture as PNG text."""
    im = Image.open(path).convert("RGB"); b = io.BytesIO(); im.save(b, "PNG", optimize=True)
    return uri(b.getvalue(), "image/png")

def row(key, word, src, cap, alt):
    """One row of the page: the word before and after."""
    return ('<div class="row big"><div class="lab"><span class="k">%s</span><span class="w">%s</span></div>'
            '<figure class="new shot"><img src="%s" alt="%s"><figcaption>%s</figcaption></figure></div>' % (key, word, src, alt, cap))

webp = lambda n: uri(open(S + "/" + n + ".webp", "rb").read(), "image/webp")
frame = lambda d, n: sorted(glob.glob("%s/%s/frame_*.png" % (S, d)))[n]
def rows(k, note, title, load, talk, event, options=None):
    """Rows of one language."""
    return "".join([
        '<p class="sub">%s</p>' % note,
        row("Title screen", title[0], webp(k + "_title"), "Animated: the menu turns through its three entries and back (%s)" % title[1], "Title screen, the menu turning"),
        row("Options", options[0], webp(k + "_options"), "Animated: the options screens (%s)" % options[1], "Options screens") if options else "",
        row("Loading", load, webp(k + "_loading"), "Animated: the word pulses like the disc's NOW LOADING (draft drawing)", "Loading screen, the word pulsing"),
        row("First talk", talk[0], webp(k + "_talk"), "Animated: the whole opening talk (%s)" % talk[1], "Opening talk"),
        row("New event", event, webp(k + "_event"), "Animated: the letters of the event title dance in and leave (24 px font)", "Event title animation"),
    ])

NOTE = "The port running %s as English plus a text patch (headless PC renders, not a device). A test: only these texts are translated%s."
SECS = {
    "pl": rows("pl", NOTE % ("Polish", ""), ("WCIŚNIJ START", "the capitals Ś and Ę are drawn over unused cells of the title font"),
               "ŁADOWANIE", ("Hej, ty z różowymi włosami!", "dialogue font, 16 px, with the Polish letters built from the disc's"), "Stuletni mędrzec",
               options=("OPCJE", "text speed, sound, the screen adjust page; the capitals Ź, Ę and Ł are built from the options font's own letters")),
    "hy": rows("hy", NOTE % ("Armenian", ", and the wording needs a native speaker"), ("ՍԵՂՄԵՔ START", "capitals drawn from a free font on free space of the title font page, 12 px wide"),
               "ԲԵՌՆՈՒՄ", ("Հե՜յ, վարդագույն մազերով։", "letters drawn from a free monospaced font in the dialogue font's cell: a semibold with the grey fade of the disc's letters"), "Հարյուրամյա իմաստունը",
               options=("ԸՆՏՐԱՆՔՆԵՐ", "text speed, sound, the screen adjust page; the help lines' letters take two cells of the small font, one over the other, to be readable")),
}
EMPTY = '<p class="sub">No in-game captures for this language yet: only Polish and Armenian run in the port so far.</p>'
h = re.sub(r'<div class="sec" data-sec="ingame">.*?</div><!--/ingame-->', '', h, flags=re.S)
for m in list(re.finditer(r'<section class="panel" id="p(\w+)"', h))[::-1]:
    b = h.index('</section>', m.start())
    h = h[:b] + '<div class="sec" data-sec="ingame">' + SECS.get(m.group(1), EMPTY) + '</div><!--/ingame-->' + h[b:]
if 'data-sec="ingame" aria-pressed' not in h:
    h = h.replace('Select menu (plank and leaf)</button>', 'Select menu (plank and leaf)</button><button type="button" data-sec="ingame" aria-pressed="false">In game (new languages)</button>', 1)
    h = h.replace("[hidden]{display:none!important}", ".shot img{width:min(100%,640px);height:auto;image-rendering:pixelated}\n[hidden]{display:none!important}", 1)
open(S + "/tombi_gfx.html", "w", encoding="utf-8").write(h)
print(len(h), h.count('data-sec="ingame"'))
