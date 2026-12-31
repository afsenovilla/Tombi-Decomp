import sys, struct, base64, io, re
sys.path.insert(0, "/home/user/Tombi-Decomp/tools")
import gfx_es, area000 as A
from gfx_es import tryagain as M
from PIL import Image
S = sys.argv[1]
v = open(S+"/v2/vram.bin", "rb").read()
pal = [None]+[((c&31)*255//31, ((c>>5)&31)*255//31, ((c>>10)&31)*255//31) for c in (struct.unpack_from("<H", v, 2*(509*1024+352+i))[0] for i in range(1, 16))]
gam = A.read_resource("SYSTEM/A10003", "/home/user/Tombi-Decomp/data")
def img(L, sc=3, bg=None):
    """Picture of the "try again" words in a language."""
    x, y, w, h, ws = M.build(gam, L)[0]; im = Image.new("RGBA", (w*4, h), bg or (0, 0, 0, 0))
    for i, wd in enumerate(ws):
        for k in range(4):
            c = (wd >> (4*k)) & 15
            if c: im.putpixel(((i % w)*4+k, i//w), pal[c]+(255,))
    if not bg: im = im.crop(im.getbbox())
    return im.resize((im.width*sc, im.height*sc), Image.NEAREST)
if len(sys.argv) > 2:      # preview one language big
    img(int(sys.argv[2]), 8, (29, 43, 34, 255)).save(S+"/ta.png"); sys.exit()
h = open(S+"/tombi_gfx.html").read()
for c, i in {"fr": 1, "de": 2, "it": 3, "nl": 4, "pt": 6, "sv": 7, "da": 8}.items():
    b = io.BytesIO(); img(i).save(b, "PNG"); u = "data:image/png;base64,"+base64.b64encode(b.getvalue()).decode()
    st = h.index(f'id="p{c}"'); en = h.index('</section>', st); seg = h[st:en]
    imgs = re.findall(r'src="(data:[^"]+)"', seg)
    h = h[:st]+seg.replace(imgs[7], u)+h[en:]
open(S+"/tombi_gfx.html", "w").write(h)
