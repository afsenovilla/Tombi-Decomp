import sys, struct, base64, io, re
sys.path.insert(0, "/home/user/Tombi-Decomp/tools")
from gfx_es import cargar_guardar as M
from PIL import Image
S = sys.argv[1]
v = open(S+"/v1/vram.bin", "rb").read()
pal = [None]+[((c&31)*255//31, ((c>>5)&31)*255//31, ((c>>10)&31)*255//31) for c in (struct.unpack_from("<H", v, 2*(499*1024+304+i))[0] for i in range(1, 16))]
p4 = open("/home/user/Tombi-Decomp/data/SYSTEM/A00400.000", "rb").read()
def png(rect):
    """Picture of a VRAM rectangle, as PNG text."""
    x, y, w, h, ws = rect; im = Image.new("RGBA", (w*4, h))
    for i, wd in enumerate(ws):
        for k in range(4):
            c = (wd >> (4*k)) & 15
            if c: im.putpixel(((i % w)*4+k, i//w), pal[c]+(255,))
    im = im.crop(im.getbbox()); im = im.resize((im.width*3, im.height*3), Image.NEAREST); b = io.BytesIO(); im.save(b, "PNG")
    return "data:image/png;base64,"+base64.b64encode(b.getvalue()).decode()
h = open(S+"/tombi_gfx.html").read()
for c, i in {"fr": 1, "de": 2, "it": 3, "nl": 4, "pt": 6, "sv": 7, "da": 8}.items():
    l, s = M.build(p4, i)
    st = h.index(f'id="p{c}"'); en = h.index('</section>', st); seg = h[st:en]
    imgs = re.findall(r'src="(data:[^"]+)"', seg)   # loading o/n, load o/n, save o/n, try o/n
    seg = seg.replace(imgs[3], png(l)).replace(imgs[5], png(s))
    h = h[:st]+seg+h[en:]
open(S+"/tombi_gfx.html", "w").write(h)
