#!/usr/bin/env python3
"""Draws the title screen's landscape wider, for the port's widescreen modes, and writes the result as a table of
picture coordinates (port2/runtime/title_wide.inc; docs/PORT.md "Title background").

The disc's landscape (SYSTEM/A00200.GAM + palette A00201.000, 320 x 240) gets 267 more columns on each side (32:9).
No pixel is invented: every margin pixel is one of the landscape's own pixels, and the table only says which one, so
the port builds the wide picture at run time from the user's disc.  The margins are a collage made by hand, step by
step (left() and right()): pieces of the landscape shifted or mirrored, joined along graph-cut seams or along the
outlines of bushes and hills, and the sky next to the picture's edges cross-faded.

Usage: python3 tools/title_wide.py [DATA_DIR] [--png OUT.png]     (needs numpy, Pillow and PyMaxflow)
"""
import struct, sys, os
import numpy as np, maxflow
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARGS = [a for a in sys.argv[1:] if not a.startswith('--')]
PNG = sys.argv[sys.argv.index('--png') + 1] if '--png' in sys.argv else None
if PNG in ARGS: ARGS.remove(PNG)
DATA = ARGS[0] if ARGS else os.path.join(ROOT, 'data')

def gam(p):
    """GAM unpacker: 16-bit flag words, bit 1 = (offset, length) copy, bit 0 = literal byte."""
    d=open(p,'rb').read(); assert d[:3]==b'GAM'
    size=struct.unpack('<I',d[4:8])[0]; out=bytearray(); i=8; left=0; fl=0
    while len(out)<size and i<len(d):
        if not left: fl=d[i]|d[i+1]<<8; i+=2; left=16
        left-=1
        if fl&1:
            off=d[i]; n=d[i+1]; i+=2
            for _ in range(n): out.append(out[-off])
        else: out.append(d[i]); i+=1
        fl>>=1
    return bytes(out[:size])
_pg=gam(os.path.join(DATA,'SYSTEM','A00200.GAM'))
IDX=np.frombuffer(_pg,np.uint8).reshape(256,len(_pg)//256)[:240,:320]
_c=np.frombuffer(open(os.path.join(DATA,'SYSTEM','A00201.000'),'rb').read()[:512],'<u2')
PAL=np.stack([(_c&31)<<3,((_c>>5)&31)<<3,((_c>>10)&31)<<3],-1).astype(np.uint8)

# ---- collage engine ----
RGB=PAL[IDX].astype(np.float32)
M=267; W=320+2*M; H=240
class Canvas:
    """Picture that remembers where each pixel comes from."""
    def __init__(s):
        s.sx=np.full((H,W),-1,np.int16); s.sy=np.full((H,W),-1,np.int16)
        s.sx[:,M:M+320]=np.arange(320)[None,:]; s.sy[:,M:M+320]=np.arange(H)[:,None]
        s.fixed=np.zeros((H,W),bool); s.fixed[:,M:M+320]=True; s.center=s.fixed.copy()
    def rgb(s):
        """Picture as RGB."""
        o=np.zeros((H,W,3),np.uint8); m=s.sx>=0
        o[m]=PAL[IDX[s.sy[m],s.sx[m]]]; return o
    def paste(s,sx0,sy0,w,h,dx,dy,flip=False,mask=None,force=None,hard=False,grad=True,noborder=False,tnew=None,told=None,edgek=3.0,freeborder=False):
        """dx is in picture coordinates (0 = picture's left edge; negative = left margin)."""
        X0=dx+M; ys,xs=np.mgrid[0:h,0:w]
        Y=ys+dy; X=xs+X0
        SX=(sx0+w-1-xs) if flip else (sx0+xs); SY=sy0+ys
        ok=(Y>=0)&(Y<H)&(X>=0)&(X<W)&(SX>=0)&(SX<320)&(SY>=0)&(SY<H)
        if mask is not None: ok&=mask
        Yc=np.clip(Y,0,H-1); Xc=np.clip(X,0,W-1)
        isset=np.zeros((h,w),bool); isset[ok]=s.sx[Yc[ok],Xc[ok]]>=0
        fixed=np.zeros((h,w),bool); fixed[ok]=s.fixed[Yc[ok],Xc[ok]]
        N=np.zeros((h,w,3),np.float32); N[ok]=RGB[SY[ok],SX[ok]]
        O=np.zeros((h,w,3),np.float32); mm=ok&isset; O[mm]=RGB[s.sy[Yc[mm],Xc[mm]],s.sx[Yc[mm],Xc[mm]]]
        D=np.sqrt(((O-N)**2).sum(-1)); D[~mm]=0
        # forced old: fixed, or set pixels on the border of the patch area next to set pixels outside
        full=np.zeros((H+2,W+2),bool); full[1:-1,1:-1]=s.sx>=0
        inpatch=np.zeros((H+2,W+2),bool); inpatch[Yc[ok]+1,Xc[ok]+1]=True
        outset=full&~inpatch
        if noborder: outset[1:-1,1:-1]&=~s.center
        nb=np.zeros_like(full); nb[1:,:]|=outset[:-1,:]; nb[:-1,:]|=outset[1:,:]; nb[:,1:]|=outset[:,:-1]; nb[:,:-1]|=outset[:,1:]
        bord=np.zeros((h,w),bool); bord[ok]=nb[Yc[ok]+1,Xc[ok]+1]
        fo=ok&fixed
        fn=ok&~isset
        if force is not None: fn|=ok&force&~fixed
        fo&=~fn
        if hard: new=ok&~fixed
        else:
            g=maxflow.Graph[float](); ids=g.add_grid_nodes((h,w))
            INF=1e9
            tn=np.zeros((h,w)) if tnew is None else np.array(tnew,float)
            to=np.zeros((h,w)) if told is None else np.array(told,float)
            # continuity with the fixed picture across its two edges (columns -1 / 320)
            for ex,cx in ((M-1,0),(M+320,319)):
                col=ex-X0
                if 0<=col<w:
                    cref=np.zeros((h,3),np.float32); yy=np.clip(np.arange(h)+dy,0,H-1); cref[:]=RGB[yy,cx]
                    okc=ok[:,col]
                    tn[:,col]+=np.where(okc,edgek*np.sqrt(((N[:,col]-cref)**2).sum(-1)),0)
                    to[:,col]+=np.where(okc&isset[:,col],edgek*np.sqrt(((O[:,col]-cref)**2).sum(-1)),0)
            tn+=np.where(bord&isset&ok&(not freeborder),2.0*D,0)
            tnew=tn; told=to
            g.add_grid_tedges(ids,np.where(fo,INF,0 if tnew is None else tnew),np.where(fn,INF,0 if told is None else told))  # source=old, sink=new
            # gradient weighting
            def gr(A,ax):
                d=np.zeros((h,w),np.float32)
                if ax==1: d[:,:-1]=np.sqrt(((A[:,1:]-A[:,:-1])**2).sum(-1))
                else: d[:-1,:]=np.sqrt(((A[1:,:]-A[:-1,:])**2).sum(-1))
                return d
            for ax in (0,1):
                Dq=np.roll(D,-1,ax); okq=np.roll(ok,-1,ax)
                if ax==0: okq[-1,:]=False
                else: okq[:,-1]=False
                setq=np.roll(isset,-1,ax)
                c=np.where(isset&setq,D+Dq,np.where(isset,2*D,np.where(setq,2*Dq,0)))
                if grad:
                    c=c/(1+0.02*(gr(O,ax)+gr(N,ax)))
                c=np.where(ok&okq,c+0.5,0).astype(np.float64)
                st=np.zeros((3,3)); st[(2,1) if ax==0 else (1,2)]=1
                g.add_grid_edges(ids,weights=c,structure=st,symmetric=True)
            g.maxflow(); new=g.get_grid_segments(ids)&ok   # True = sink side = new
            new|=fn; new&=~fo
        s.sx[Yc[new],Xc[new]]=SX[new]; s.sy[Yc[new],Xc[new]]=SY[new]
        return int(new.sum())
    def seams(s):
        """mask of pixels whose right/down neighbour comes from a non-adjacent source pixel"""
        a=np.zeros((H,W),bool)
        dxs=np.abs(np.diff(s.sx.astype(int),axis=1)); dys=np.diff(s.sy.astype(int),axis=1)
        a[:,:-1]|=(dxs!=1)|(dys!=0)
        dxs=np.diff(s.sx.astype(int),axis=0); dys=np.diff(s.sy.astype(int),axis=0)
        a[:-1,:]|=(dxs!=0)|(dys!=1)
        return a
    def save(s,path,scale=2,seams=False,crop=None):
        """Saves the picture."""
        o=s.rgb()
        if seams: o[s.seams()]=(255,0,255)
        im=Image.fromarray(o)
        if crop: im=im.crop(crop)
        im.resize((im.width*scale,im.height*scale),Image.NEAREST).save(path)

def poly(w,h,pts):
    """Mask of a polygon."""
    im=Image.new('1',(w,h),0); ImageDraw.Draw(im).polygon(pts,fill=1); return np.array(im,bool)
def box(w,h,x0=None,x1=None,y0=None,y1=None):
    """Mask of a rectangle."""
    m=np.zeros((h,w),bool); m[slice(y0,y1),slice(x0,x1)]=True; return m

def dil(m,n=1):
    """Makes a mask bigger."""
    for _ in range(n):
        o=m.copy(); o[1:]|=m[:-1]; o[:-1]|=m[1:]; o[:,1:]|=m[:,:-1]; o[:,:-1]|=m[:,1:]; m=o
    return m
GREEN=(RGB[:,:,1]-RGB[:,:,0]>24)&(RGB[:,:,1]-RGB[:,:,2]>24)
BLUE=(RGB[:,:,2]-RGB[:,:,1]>20)
def green(sx0,sx1,sy0,sy1,flip=False):
    """Mask of the leaves."""
    m=GREEN[sy0:sy1,sx0:sx1]; return m[:,::-1] if flip else m

FG=(RGB[:,:,2]<=76)&(RGB[:,:,1]-RGB[:,:,2]>=80)&(np.arange(H)[:,None]>190)

_f=FG.copy()
for k in (1,2,3): _f[:-k]&=FG[k:]
FG=_f

# ---- left margin ----
c=Canvas()
def P(sx0,sx1,sy0,sy1,dx,dy=None,flip=False,**k):
    """Pastes a piece of the title."""
    return c.paste(sx0,sy0,sx1-sx0,sy1-sy0,dx,sy0 if dy is None else dy,flip=flip,**k)
def fbox(sx0,sx1,sy0,sy1,fx0,fx1,fy0,fy1,flip=False):
    """Mask of a rectangle in the final picture's coordinates."""
    w=sx1-sx0;h=sy1-sy0; m=np.zeros((h,w),bool); m[max(fy0-sy0,0):max(fy1-sy0,0),max(fx0-sx0,0):max(fx1-sx0,0)]=True
    return m[:,::-1] if flip else m
def spoly(sx0,sx1,sy0,sy1,pts,flip=False):
    """Mask of a polygon in the original's coordinates."""
    m=poly(sx1-sx0,sy1-sy0,[(x-sx0,y-sy0) for x,y in pts]); return m[:,::-1] if flip else m
def left(stop=99):
    """Draws the left side."""
    c.paste(53,0,267,240,-267,0,hard=True)          # 1 wrap (dest = src - 320)
    # 2 from the low clouds down, left of -126: the wrap mirrored about -126.5 (dest = 67 - src), and again about -253.5
    P(194,320,60,240,-253,flip=True,force=fbox(194,320,60,240,194,320,86,240,True))
    P(306,320,60,240,-267,force=fbox(306,320,60,240,306,320,86,240))
    #   the foreground (grass wedge, hedge) of the same mirror up to the edge
    P(68,194,186,240,-126,flip=True,hard=True)
    # 2b the wrap's small mountain next to the edge (-45..-29): what is right of it, mirrored about -28.5
    P(292,320,100,132,-56,flip=True,force=fbox(292,320,100,132,292,311,106,128,True))
    if stop<5: return
    pr=np.zeros((H,W),bool); pr[:,M-215:M-40]=FG[c.sy[:,M-215:M-40],c.sx[:,M-215:M-40]]; c.fixed|=pr
    # 6 mid layer: the two bushes on their hill and plain (dest = src - 173); it equals the mirror of step 7 at -87
    dk=(GREEN&(RGB[:,:,0]<112))[144:216,6:186]; lm=np.ones((72,180),bool); lm[:34,:36]=dil(dk,1)[:34,:36]
    P(6,186,144,216,-167,force=spoly(6,186,144,216,[(8,212),(8,197),(10,190),(14,184),(22,180),(33,178),(31,149),(168,149),(168,175),(132,179),(102,187),(86,188),(86,212)])&lm&(dk|~fbox(6,186,144,216,6,42,144,178)),
      mask=spoly(6,186,144,216,[(7,214),(7,196),(9,189),(13,183),(22,178),(33,176),(29,144),(171,144),(171,176),(132,182),(102,190),(88,191),(88,214)])&lm)
    #   the mirrored big bush's tip and lower lobe in front of it (dest = 67 - src)
    g=green(222,264,146,202,True)&fbox(222,264,146,202,222,264,152,198,True)
    P(222,264,146,202,-196,flip=True,force=g,mask=dil(g,2)&~BLUE[146:202,222:264][:,::-1])
    #   river pixels left between that lobe and the hill: the hill's own pixels, a few columns right
    for y in range(178,200):
        for X in range(M-172,M-150):
            if BLUE[c.sy[y,X],c.sx[y,X]] or (RGB[c.sy[y,X],c.sx[y,X]][2]>110 and not GREEN[c.sy[y,X],c.sx[y,X]]):
                k=X
                while BLUE[c.sy[y,k],c.sx[y,k]] or RGB[c.sy[y,k],c.sx[y,k]][2]>110: k+=1
                c.sx[y,X]=c.sx[y,k+2]; c.sy[y,X]=c.sy[y,k+2]
    if stop<7: return
    # 7 mirror about the edge: hill, pale trees, pale forest, mist (src polygon)
    mp=[(0,124),(30,124),(30,133),(28,133),(28,146),(8,150),(7,174),(40,175),(78,184),(88,185),(88,212),(32,214),(32,226),(12,222),(12,241),(0,241)]
    fp=[(0,126),(3,126),(3,134),(12,134),(12,148),(5,152),(5,175),(40,180),(70,188),(86,189),(86,208),(30,209),(30,216),(11,216),(11,241),(0,241)]
    P(0,118,120,240,-118,flip=True,mask=spoly(0,118,120,240,mp,True),force=spoly(0,118,120,240,fp,True),noborder=True)
    # 8 the mountain's foot: its slope carried on
    P(0,7,112,120,-7,119,mask=poly(7,8,[(7,-1),(7,8),(-1,8)]),hard=True)
    # 9 the corner cloud mirrored, ragged join in the haze
    mk=np.zeros((119,30),bool); mk[:14,:]=True; mk[14:88,27:]=True; mk[88:,20:]=True
    P(0,30,0,119,-30,flip=True,noborder=True,mask=mk)
    c.fixed[:]=c.center

# ---- right margin ----
def deblue(X0,X1,y0,y1,d):
    for y in range(y0,y1):
        for X in (range(X0,X1) if d<0 else range(X1-1,X0-1,-1)):
            v=RGB[c.sy[y,X],c.sx[y,X]]
            if v[2]>110 and not c.fixed[y,X]:
                c.sx[y,X]=c.sx[y,X+d]; c.sy[y,X]=c.sy[y,X+d]
R2Y=74;R2F=76
def right(stop=99):
    """Draws the right side."""
    c.paste(0,0,267,240,320,0,hard=True)            # 1 wrap (dest = src + 320)
    # 2 from the low clouds down: the picture's right part (src 194..319) mirrored about 319.5, 445.5 and 571.5
    P(194,320,R2Y,240,320,flip=True,force=fbox(194,320,R2Y,240,194,320,R2F,240,True),noborder=True)
    P(194,320,60,240,446,force=fbox(194,320,60,240,194,320,86,240))
    P(305,320,60,240,572,flip=True,force=fbox(305,320,60,240,305,320,86,240,True))
    if stop<3: return
    #   no twin of the small mountain next to the edge (348..364): what is right of it, what is left of it, mirrored about 347.5 (dest = src + 56)
    P(292,320,100,132,348,force=fbox(292,320,100,132,292,309,104,130))
    # 3 from the forest down: the big bush made shorter (mirror about 299.5 from 330 on: dest = 599 - src), the open
    #   plain (src 194..224) folded three times, then the big bush again (dest = src + 272)
    P(194,280,124,240,320,flip=True,force=fbox(194,280,124,240,194,269,131,240,True))
    for k,x in enumerate((406,436,466)):
        P(194,224,124,240,x,flip=k%2==1,force=fbox(194,224,124,240,194,224,131,240))
    P(194,315,124,240,466,force=fbox(194,315,124,240,224,315,131,240))
    if stop<4: return
    pr=np.zeros((H,W),bool); pr[:,M+330:M+530]=FG[c.sy[:,M+330:M+530],c.sx[:,M+330:M+530]]; c.fixed|=pr
    # 4 a yellow hill with its bush between the two big bushes, mirrored (dest = 505 - src), over the river
    dk=(GREEN&(RGB[:,:,0]<112))[146:214,6:130]&fbox(6,130,146,214,31,96,146,181)
    d2=dk.copy(); d2[:-1]&=dk[1:]; d2[:-2]&=dk[2:]; d2[:,1:]&=dk[:,:-1]; d2[:,:-1]&=dk[:,1:]; d2[:7]=False
    for x in range(31,41): d2[:int(157+(40-x)**2*0.18)-146,x-6]=False
    dk=np.maximum.accumulate(d2,axis=0)&fbox(6,130,146,214,31,96,146,186)       # the bush: from its top edge down
    f=spoly(6,130,146,214,[(8,214),(8,197),(10,190),(14,184),(22,180),(33,178),(40,177),(96,182),(112,186),(122,191),(128,198),(128,214)])|dk
    P(6,130,146,214,376,flip=True,force=f[:,::-1],mask=dil(f,1)[:,::-1])
    #   both big bushes' tips and lower lobes in front of it (dest = 599 - src, dest = src + 272)
    g=green(222,264,146,202)&fbox(222,264,146,202,222,264,152,198)
    P(222,264,146,202,336,flip=True,force=g[:,::-1],mask=(dil(g,2)&~BLUE[146:202,222:264])[:,::-1])
    P(222,264,146,202,494,force=g,mask=dil(g,2)&~BLUE[146:202,222:264])
    for y in range(166,184):
        for X in range(M+468,M+494):
            v=RGB[c.sy[y,X],c.sx[y,X]]
            if v[1]-v[2]<25 and v[0]<130: c.sx[y,X]=c.sx[y-1,X]; c.sy[y,X]=c.sy[y-1,X]
    for y in range(180,199):
        for X in range(M+366,M+402):
            if BLUE[c.sy[y,X],c.sx[y,X]] and not c.fixed[y,X]: c.sx[y,X]=c.sx[y-1,X]; c.sy[y,X]=c.sy[y-1,X]
    deblue(M+360,M+385,178,200,1); deblue(M+488,M+512,178,200,-1)
    c.fixed[:]=c.center

# ---- sky next to the edges ----
SKYB=np.array([74,90,206],np.float32)
def reps():
    """Colours of the sky that can replace others."""
    cols={}
    for y in range(0,62):
        for x in range(320):
            cols.setdefault(int(IDX[y,x]),(y,x))
    n=np.bincount(IDX[:62].ravel(),minlength=256)
    ks=[k for k in sorted(cols) if n[k]>=40]; return np.array([PAL[k] for k in ks],np.float32),[cols[k] for k in ks]
def skyfade(side,k0=4,k1=40,y1=62,ty=8,clean=False):
    """Sky next to a picture edge: cross-fade from the picture mirrored about that edge (at the edge) to what the margin
    holds (k1 columns out).  Every faded pixel is the picture's sky pixel of the nearest colour."""
    C,R=reps()
    for k in range(1,k1):
        X=M-k if side<0 else M+319+k
        ms=k-1 if side<0 else 320-k
        u=min(max((k-k0)/float(k1-k0),0),1); t=u*u*(3-2*u)
        for y in range(y1):
            w=min(max((y1-y)/float(ty),0),1)
            a=RGB[c.sy[y,X],c.sx[y,X]]
            m=RGB[y,ms]
            if clean and y>=6: m=SKYB+(m-SKYB)*max(0,(9-y)/3.0) if y<9 else SKYB
            tt=1-(1-t)*w
            d=m*(1-tt)+a*tt
            if tt>=1 or np.abs(d-a).max()<4: continue
            if np.abs(d-m).max()<4 and not (clean and y>=6): c.sy[y,X]=y; c.sx[y,X]=ms; continue
            i=int(((C-d)**2).sum(1).argmin()); c.sy[y,X],c.sx[y,X]=R[i]
def reps2():
    """Same as reps, for the lower part."""
    ok=np.ones((98,320),bool); ok[85:,:60]=False; ok[85:,148:174]=False; ok[85:,290:312]=False
    n=np.bincount(IDX[:98][ok],minlength=256); cols={}
    for y in range(98):
        for x in range(320):
            if ok[y,x]: cols.setdefault(int(IDX[y,x]),(y,x))
    ks=[k for k in sorted(cols) if n[k]>=40]; return np.array([PAL[k] for k in ks],np.float32),[cols[k] for k in ks]
def vfade(y0=78,y1=93):
    """Right margin: above the horizon the wrap's sky (dest = src + 320), below it the mirrored picture; the two are
    cross-faded over rows y0..y1."""
    C,R=reps2()
    for X in range(M+320,W):
        for y in range(0,y1):
            ws=X-M-320
            if y<y0: c.sx[y,X]=ws; c.sy[y,X]=y; continue
            u=(y-y0+1)/float(y1-y0+1); v=u*u*(3-2*u)
            a=RGB[y,ws]; b=RGB[c.sy[y,X],c.sx[y,X]]
            d=a*(1-v)+b*v
            if np.abs(d-b).max()<4: continue
            if np.abs(d-a).max()<4: c.sx[y,X]=ws; c.sy[y,X]=y; continue
            i=int(((C-d)**2).sum(1).argmin()); c.sy[y,X],c.sx[y,X]=R[i]

# ---- build, check, write ----
left(); right()
# the small far mountain shows once, in the picture: where the margins repeat it (near -218 and 536), the horizon beside it
P(196,280,98,134,-284,force=fbox(196,280,98,134,249,275,103,130))
P(196,280,98,134,518,flip=True,force=fbox(196,280,98,134,249,275,103,130,True))
vfade()
skyfade(-1,clean=True); skyfade(1,4,40,y1=96,ty=6)
assert (c.sx>=0).all()
sx=c.sx.astype(int); sy=c.sy.astype(int)
runs=[]
for y in range(240):
    for x0,x1 in ((0,M),(M+320,2*M+320)):
        x=x0
        while x<x1:
            a,b=sx[y,x],sy[y,x]; n=1; flip=0
            if x+1<x1 and sy[y,x+1]==b and abs(sx[y,x+1]-a)==1:
                d=sx[y,x+1]-a; flip=1 if d<0 else 0
                while x+n<x1 and sy[y,x+n]==b and sx[y,x+n]==a+d*n: n+=1
            runs.append(n<<18|flip<<17|a<<8|b); x+=n
h=2166136261
for v in IDX.astype(np.uint8).tobytes():
    h=((h^v)*16777619)&0xFFFFFFFF
out=["/* Generated by tools/title_wide.py from the PAL disc's title landscape (docs/PORT.md \"Title background\"): picture",
"   coordinates only, no pixels.  Each word = len << 18 | flip << 17 | sx << 8 | sy: `len` margin pixels are the landscape's",
"   pixels of row sy from column sx on, to the right (flip 0) or to the left (flip 1).  Order: rows top to bottom; in a row",
"   the left margin (TW_M columns, outermost first), then the right margin (innermost first). */",
"#define TW_M %d"%M,"#define TW_HASH 0x%08xu   /* FNV-1a of the landscape's 320 x 240 palette indices */"%h,
"static const unsigned TW_RUNS[%d] = {"%len(runs)]
line=" "
for r in runs:
    t="0x%x,"%r
    if len(line)+len(t)>118: out.append(line); line=" "
    line+=t
out.append(line); out.append("};")
dst=os.path.join(ROOT,'port2','runtime','title_wide.inc')
open(dst,'w').write("\n".join(out)+"\n")
print('%s: %d runs, landscape hash %08x'%(dst,len(runs),h))
if PNG: c.save(PNG,1)
