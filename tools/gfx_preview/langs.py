import sys, struct, base64, io, re
sys.path.insert(0, "/home/user/Tombi-Decomp/tools")
import importlib
from gfx_es import cargando as C
from PIL import Image
S = sys.argv[1]
raw = open("/home/user/Tombi-Decomp/data/SYSTEM/A00900.000", "rb").read()
pal = [None]+[((c&31)*255//31, ((c>>5)&31)*255//31, ((c>>10)&31)*255//31) for c in (struct.unpack_from('<H', raw, 71*128+32+2*i)[0] for i in range(1, 16))]
def png(g):
    """Picture of a grid of colour numbers."""
    im = Image.new("RGBA", (len(g[0]), len(g)))
    for y, r in enumerate(g):
        for x, v in enumerate(r):
            if v: im.putpixel((x, y), pal[v]+(255,))
    im = im.crop(im.getbbox()); im = im.resize((im.width*3, im.height*3), Image.NEAREST); b = io.BytesIO(); im.save(b, "PNG")
    return "data:image/png;base64,"+base64.b64encode(b.getvalue()).decode()
h = open(S+"/tombi_gfx.html").read()
for c, i in {"fr": 1, "de": 2, "it": 3, "nl": 4, "pt": 6, "sv": 7, "da": 8}.items():
    st = h.index(f'id="p{c}"'); en = h.index('class="row "', st); seg = h[st:en]
    imgs = re.findall(r'src="(data:[^"]+)"', seg)
    h = h[:st]+seg.replace(imgs[1], png(C.image(raw, i)))+h[en:]
open(S+"/tombi_gfx.html", "w").write(h)
