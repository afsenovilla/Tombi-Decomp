#!/usr/bin/env python3
"""Draws the launchers' own pictures (stone, plank, window, leaves, the disc with a face): what both launchers show until
the player adds a disc, in the style of the game's Select menu and without a pixel of it.

  python3 tools/launcher_art.py           writes tools/launcher_drawn.py and the Android app's SkinDrawn.java
  python3 tools/launcher_art.py OUT.png   ... nothing: a sheet of the pieces, enlarged, to look at

Needs numpy and Pillow (the launchers do not: they read the packed result, launcher_skin.fallback / Skin.fallback).
After a change of a picture put the new checksum in tools/test_launcher_skin.py and RenderTest.java.
"""
import base64, os, sys, zlib

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
JAVA = os.path.join(HERE, "..", "port2", "android", "app", "src", "main", "java", "io", "github", "tombi", "port", "SkinDrawn.java")


def smooth(shape,sy,sx,seed):
    """Smooth noise that repeats at its edges."""
    r=np.random.RandomState(seed).rand(*shape); f=np.fft.fft2(r)
    ky=np.fft.fftfreq(shape[0])[:,None]; kx=np.fft.fftfreq(shape[1])[None]
    g=np.fft.ifft2(f*np.exp(-2*(np.pi**2)*((ky*sy)**2+(kx*sx)**2))).real
    g-=g.mean(); return g/g.std()
def ramp(v,cols):
    """Colours of a ramp by a value from 0 to 1."""
    cols=np.array(cols,float); i=np.clip(np.floor(v*len(cols)),0,len(cols)-1).astype(int); return cols[i]
BAY=(np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])+.5)/16-.5
# Dither pattern.
def dith(h,w,a): return np.tile(BAY,(h//4+1,w//4+1))[:h,:w]*a

def stone(W=80,H=56,n=17,seed=21):
    """Draws the stone background."""
    rs=np.random.RandomState(seed); P=rs.rand(n,2)*[W,H]
    yy,xx=np.mgrid[0:H*2,0:W*2]/2+.25
    wx=smooth((H*2,W*2),9,9,seed+1)*1.3; wy=smooth((H*2,W*2),9,9,seed+2)*1.3
    def dist(P,X,Y):
        """Distance to the nearest points, with the picture's edges joined."""
        dx=X[...,None]-P[:,0]; dy=Y[...,None]-P[:,1]
        dx=(dx+W/2)%W-W/2; dy=(dy+H/2)%H-H/2; return dx,dy
    for _ in range(5):                          # even the cells out
        dx,dy=dist(P,xx,yy); k=(dx*dx+dy*dy*1.25).argmin(-1)
        for i in range(n):
            m=k==i; P[i]+= [dx[m][:,i].mean(),dy[m][:,i].mean()]
    P%= [W,H]
    dx,dy=dist(P,xx+wx,yy+wy); D=np.sqrt(dx*dx+dy*dy*1.25); s=np.sort(D,-1); k=D.argmin(-1)
    e=(s[...,1]-s[...,0])/2                      # to the joint
    h=1-np.exp(-np.clip(e-.7,0,None)/2.6)
    h=h*4.2+smooth(h.shape,2.2,2.2,seed+3)*.22
    gy=(np.roll(h,-1,0)-np.roll(h,1,0)); gx=(np.roll(h,-1,1)-np.roll(h,1,1))
    L=(-gx*-.55-gy*-.8); v=.47+L*.27+smooth(h.shape,1.6,1.6,seed+5)*.035+rs.uniform(-.05,.05,n)[k]
    v=np.where(e<.75,0.0,np.clip(v,.12,.97))
    v=v.reshape(H,2,W,2).mean((1,3)); kk=k[::2,::2]
    v=v+dith(H,W,.05)
    warm=[(62,46,44),(88,66,60),(112,86,76),(136,106,92),(158,128,110),(182,152,130),(206,180,156),(228,208,186)]
    lil =[(60,48,54),(84,70,80),(106,92,102),(128,114,124),(152,138,146),(176,162,166),(202,190,190),(226,216,212)]
    moss=[(54,50,40),(78,74,54),(100,96,68),(124,118,86),(148,142,106),(174,166,130),(200,192,156),(224,216,186)]
    t=rs.permutation(np.arange(n)%5); R=[warm,warm,lil,moss,warm]
    out=np.zeros((H,W,3))
    for j in range(5): out=np.where((t[kk]==j)[...,None],ramp(v,R[j]),out)
    return np.dstack([out,np.full((H,W),255)]).astype('uint8')

def bar(W=512,H=24,seed=2):
    """Draws the wooden bar."""
    y,x=np.mgrid[0:H,0:W].astype(float)
    bend=smooth((H,W),6,34,seed)*1.1
    for kx,ky in((132,9),(330,14),(455,8)):      # knots: the grain goes round them
        dx=(x-kx+W/2)%W-W/2; bend+= np.sign(y-ky+.01)*-2.2*np.exp(-(dx/9)**2-((y-ky)/4)**2)
    Y=y+bend
    line=np.random.RandomState(seed+9).rand(64)
    a=np.interp(Y.ravel()*1.25+12,np.arange(64),line).reshape(H,W)
    v=.60+(a-.5)*.42+smooth((H,W),.55,16,seed+3)*.085
    v+=np.interp(y,[0,3,9,17,23],[.02,.10,.05,-.08,-.24])
    for kx,ky in((132,9),(330,14),(455,8)):
        q=np.hypot((x-kx)/1.9,y-ky); v=np.where(q<1.3,.14,np.where(q<2.3,.36,v))
    cols=[(58,30,14),(92,50,22),(124,70,32),(152,90,42),(178,110,52),(202,132,66),(222,158,86),(240,188,116)]
    c=ramp(np.clip(v,0,.97),cols)
    al=np.full((H,W),255)
    c[0]=(74,40,18); c[1]=(246,204,134); c[2]=np.where((smooth((1,W),0.1,5,seed+4)[0]>0)[:,None],(232,176,104),c[2])
    # lower edge: a wavy break with chips
    ed=22.4+smooth((1,W),.1,5,seed+6)[0]*.55
    for x0,w,d in((60,17,3.4),(214,21,4),(300,11,2),(388,18,3.4)):
        t=np.clip(1-np.abs((np.arange(W)-x0-w/2)/(w/2)),0,1); ed-=np.where((np.arange(W)-x0)<w*.35,np.minimum(t*3,1),t**.8*1.25)*d
    ed=np.round(ed)
    for X in range(W):
        e=int(min(ed[X],23)); al[e+1:,X]=0; c[e,X]=(50,26,12); c[e-1,X]=(96,54,24)
    return np.dstack([c,al]).astype('uint8')

def window():
    """Draws the window's frame."""
    y,x=np.mgrid[0:24,0:24]+.5
    r=7.6; qx=np.abs(x-12)-(12-r); qy=np.abs(y-12)-(12-r)
    d=r-(np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0))   # depth from the edge
    out=np.zeros((24,24,4),'uint8'); out[...]=(255,238,222,255)
    for lim,c in((6.0,(250,226,200)),(5.0,(146,98,56)),(4.0,(206,170,116)),(3.0,(238,214,166)),(2.0,(250,234,194)),(1.0,(82,50,26))): out[d<lim,:3]=c
    lo=(x+y>24)&(d>=1)&(d<2); out[lo,:3]=(196,156,100)
    out[d<0.02]=0
    return out

def leaf():
    """Draws the leaf."""
    S=8; W,H=56,40
    Y,X=np.mgrid[0:H*S,0:W*S]/S+.5/S
    img=np.zeros((H*S,W*S,4))
    # base x,y, tip x,y, half width, bend, light
    L=[(28,24,28.5,2.5,6.2,.8,-.13),
       (21,21,.7,11.5,6.2,-2.2,-.04),(35,22,55.3,10.5,6.4,2.4,-.02),
       (22,24,13.5,.7,7.6,-2.2,.03),(35,24,41,.7,7.6,2.2,.05),
       (24,26,20.5,39.5,5.8,1.4,-.17),(33,26,37,39.5,5.8,-1.4,-.17),
       (18,15,2.8,33,7.8,3,-.03),(39,15,53.6,32.5,7.8,-3,-.01),
       (22,14,12.5,39.2,8.6,2.8,.04),(36,14,45.5,39.0,8.6,-2.8,.03),
       (30,13,27,38.6,8.8,-1.8,.08)]
    for bx,by,tx,ty,hw,bend,li in L:
        dx,dy=tx-bx,ty-by; q=np.hypot(dx,dy); ux,uy=dx/q,dy/q
        t=((X-bx)*ux+(Y-by)*uy)/q; s=(X-bx)*uy-(Y-by)*ux
        s=s-bend*4*t*(1-t)
        tt=np.clip(t,0,1); half=hw*(np.sin(np.pi*tt**.66)**.95)
        half=np.where((t<0)|(t>1),0,half); ins=half-np.abs(s); m=ins>0
        side=np.where(s*(1 if (-.5*uy+.8*ux)>0 else -1)>0,1,-1)
        v=.44+li+side*.045+(.10-.30*(np.abs(s)/np.maximum(half,.1))**2)+ (tt-.5)*.10
        vein=np.abs(((tt*q+np.abs(s)*.9)%4.2)-2.1)<.42
        v-=vein*.17*(np.abs(s)>.9)*(tt>.12)
        gl=((tt-.42)/.16)**2+((s/hw-(.45 if (-.5*uy+.8*ux)>0 else -.45))/.22)**2<1
        v+=gl*.17
        v=np.where(np.abs(s)<.6,v-.24,v)
        v=np.where(ins<.8,.06,v)
        sh=(ins>-1.1)&~m&(img[...,3]>0)&(t>0)&(t<1); img[sh,0]*=.72
        img[m,0]=v[m]; img[m,3]=1
    v=img[S//2::S,S//2::S,0]; v2=img[...,0].reshape(H,S,W,S); a=img[...,3].reshape(H,S,W,S).mean((1,3))
    w=img[...,3].reshape(H,S,W,S); m=(v2*w).sum((1,3))/np.maximum(w.sum((1,3)),1); v=.5*v+.5*m
    v=np.where(w[:,S//2,:,S//2]>0,v,m)
    cols=[(22,54,6),(34,78,10),(42,98,16),(60,126,20),(84,154,26),(114,182,34),(148,208,48),(192,230,84),(228,246,136)]
    c=ramp(np.clip(v*1.18+dith(H,W,.03),0,.99),cols)
    al=(a>.42)*255
    A=np.pad(al>0,1); edge=(al>0)&~(A[:-2,1:-1]&A[2:,1:-1]&A[1:-1,:-2]&A[1:-1,2:]); c[edge]=cols[0]
    c[al==0]=0
    return np.dstack([c,al]).astype('uint8')


def down(lab,S,cols):
    """Reduces a large drawing to 24x24 by the most frequent colour."""
    h=lab.reshape(24,S,24,S).transpose(0,2,1,3).reshape(24,24,-1); n=len(cols)
    cnt=np.stack([(h==i).sum(-1) for i in range(n)],-1).astype(float); return np.array(cols)[cnt.argmax(-1)]
def frame(c):
    """Draws a box's frame."""
    y,x=np.mgrid[0:24,0:24]; e=np.minimum(np.minimum(x,23-x),np.minimum(y,23-y)); f=e==0
    k=(np.minimum(x,23-x)+np.minimum(y,23-y))
    out=np.dstack([c,np.full((24,24),255)]); out[f|(k<2),:3]=(18,14,12); out[k<1]=0; return out.astype('uint8')
def bg():
    """Draws the green background of the faces."""
    y,x=np.mgrid[0:24,0:24]; return ramp(np.clip(.75-(y/30),0,.99),[(18,92,30),(26,112,38),(36,134,46)])
def disc(mood):
    """Draws a face for a mood."""
    S=8; y,x=np.mgrid[0:24*S,0:24*S]/S+.5/S; X,Y=x-12,y-12; r=np.hypot(X,Y); a=np.degrees(np.arctan2(-Y,X))%180
    cols=[None,(38,30,54),(150,158,190),(190,198,222),(220,226,240),(250,252,255),(196,176,226),(158,208,226),(236,196,216),(255,255,255),(200,30,40),(110,14,30),(255,140,150),(122,130,164)]
    b=bg(); lab=np.zeros(r.shape,int)
    lab[r<10.9]=1; m=r<9.9
    k=np.digitize(a,[12,26,40,52,66,84,110,124,140,152,166]); seq=[3,4,7,5,6,8,3,2,3,5,4,3]
    lab[m]=np.array(seq)[k][m]; lab[m&(r>9.1)&(Y>2)]=13
    ey=-2.6 if mood!=3 else -3.2
    for sx in(-1,1):
        ex=X-sx*3.6; e=Y-ey
        if mood==3:                                     # laughing: closed, arched
            q=np.hypot(ex/2.6,(e-1.2)/2.8); lab[(q<1)&(q>.52)&(e<1.0)]=1
        else:
            q=np.hypot(ex/2.7,e/3.6); lab[q<1.28]=1; lab[q<1]=9
            pu=np.hypot((ex-(-sx*.7 if mood==2 else .6))/1.15,(e-.5)/1.9)<1; lab[pu]=1
            if mood==2: lab[(q<1.45)&(e<-1.4-sx*ex*.55+.6)&(e>-1.4-sx*ex*.55-1.0)]=1; lab[(q<1.6)&(e<=-1.4-sx*ex*.55-1.0)]=4
    if mood==0: q=np.hypot(X,(Y-1.6)); lab[(q>3.6)&(q<4.8)&(Y>3.4)]=1
    if mood==2: q=np.hypot(X/1.3,(Y-8.4)); lab[(q>2.4)&(q<3.6)&(Y<7)]=1
    if mood==3:
        q=np.hypot(X/5.6,(Y-1.2)/6.6); lab[(q<1)&(Y>1.2)]=1; lab[(q<.8)&(Y>2.1)]=10; lab[(q<.8)&(Y>5)]=12
    c=np.array([(0,0,0) if i is None else i for i in cols]); o=down(lab,S,c); z=lab.reshape(24,S,24,S).transpose(0,2,1,3).reshape(24,24,-1); o=np.where(((z==0).mean(-1)>.5)[...,None],b,o)
    return frame(o)


def pieces():
    """in the order of launcher_skin.PIECES"""
    return [stone(), bar(), window(), leaf(), disc(0), disc(2), disc(3)]


def pack(pics):
    """zlib of: number of colours, their r g b, then every piece's pixels as colour numbers (0: transparent)"""
    px = np.concatenate([p.reshape(-1, 4) for p in pics])
    pal = sorted({tuple(int(v) for v in c[:3]) for c in px if c[3]})
    assert len(pal) < 256
    num = {c: i + 1 for i, c in enumerate(pal)}
    idx = bytes(num[tuple(int(v) for v in c[:3])] if c[3] else 0 for c in px)
    return base64.b64encode(zlib.compress(bytes([len(pal)]) + bytes(v for c in pal for v in c) + idx, 9)).decode()


def main(argv):
    """Command line entry: saves the pieces or a sheet with all of them."""
    pics = pieces()
    if len(argv) > 1:
        im = Image.new("RGB", (1560, 500), (58, 46, 44))
        for a, x, y, s in zip(pics, (20, 20, 480, 780, 1290, 1290, 1290), (20, 290, 20, 20, 20, 170, 320), (4, 3, 9, 8, 6, 6, 6)):
            q = Image.fromarray(a, "RGBA").resize((a.shape[1] * s, a.shape[0] * s), Image.NEAREST)
            im.paste(q, (x, y + (100 if s == 3 else 0)), q)
        im.save(argv[1])
        return 0
    data = pack(pics)
    with open(os.path.join(HERE, "launcher_drawn.py"), "w") as f:
        f.write('"""The launcher\'s own pictures, packed (written by launcher_art.py: do not edit)."""\nDATA = (\n')
        f.writelines('    "%s"\n' % data[i:i + 112] for i in range(0, len(data), 112))
        f.write(")\n")
    with open(JAVA, "w") as f:
        f.write("package io.github.tombi.port;\n\n/** The launcher's own pictures, packed (written by tools/launcher_art.py: do not edit). */\n"
                "final class SkinDrawn {\n    static final String DATA =\n")
        f.write("\n        + ".join(['        "%s"' % data[:112]] + ['"%s"' % data[i:i + 112] for i in range(112, len(data), 112)]))
        f.write(";\n}\n")
    print(len(data), "characters")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
