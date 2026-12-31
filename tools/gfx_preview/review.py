import sys,struct; sys.path.insert(0,"/home/user/Tombi-Decomp/tools")
from gfx_es import cargando as C, cargar_guardar as G, tryagain as T
import area000 as A
from PIL import Image
S=sys.argv[1]; L=int(sys.argv[2]); BG=(29,43,34)
raw=open("/home/user/Tombi-Decomp/data/SYSTEM/A00900.000","rb").read()
pal=[((c&31)*8,((c>>5)&31)*8,((c>>10)&31)*8) for c in (struct.unpack_from('<H',raw,71*128+32+2*i)[0] for i in range(16))]; pal[0]=BG
g=C.image(raw,L); im=Image.new("RGB",(len(g[0]),len(g)))
for y,r in enumerate(g):
    for x,v in enumerate(r): im.putpixel((x,y),pal[v])
rows=[im.resize((im.width*6,im.height*6),Image.NEAREST)]
def vp(f,cx,cy):
    """Colours of a palette in a VRAM dump."""
    v=open(f,"rb").read(); return [BG]+[((c&31)*255//31,((c>>5)&31)*255//31,((c>>10)&31)*255//31) for c in (struct.unpack_from("<H",v,2*(cy*1024+cx+i))[0] for i in range(1,16))]
def wi(rect,p,sc):
    """Picture of a VRAM rectangle, enlarged."""
    x,y,w,h,ws=rect; i2=Image.new("RGB",(w*4,h))
    for i,wd in enumerate(ws):
        for k in range(4): i2.putpixel(((i%w)*4+k,i//w),p[(wd>>(4*k))&15])
    return i2.resize((w*4*sc,h*sc),Image.NEAREST)
p4=open("/home/user/Tombi-Decomp/data/SYSTEM/A00400.000","rb").read()
for r in G.build(p4,L): rows.append(wi(r,vp(S+"/v1/vram.bin",304,499),6))
gam=A.read_resource("SYSTEM/A10003","/home/user/Tombi-Decomp/data")
rows.append(wi(T.build(gam,L)[0],vp(S+"/v2/vram.bin",352,509),7))
W=max(r.width for r in rows); sh=Image.new("RGB",(W,sum(r.height+8 for r in rows))); y=0
for r in rows: sh.paste(r,(0,y)); y+=r.height+8
sh.save(S+"/review.png"); print(sh.size)
