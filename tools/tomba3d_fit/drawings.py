"""tools/tomba3d_fit: the drawings of the player's disc and their neighbours, to build/t3dfit (never committed),
and where the drops are that he shakes off (drops.txt)."""
import sys; sys.path.insert(0,'tools')
import anim,struct
sp=anim.Sprites(); an=anim.tombi_owner()['animations']
# drawings no script of that table has: the attacks (weaponSetPlayerAnimA / B / C: standing or running, then hanging or in the air;
# aiming level, half up and up), and those the code of single moves plays (swinging from the Grapple, turning on a glide...)
PLAYED=[((139,140,141,140),1),((142,143,144,143),1),((145,146,147,146),1),((148,149,150),0),((151,152,153),0),
    ((154,155,156,155),1),((157,158,159,158),1),((160,161,162,161),1),((163,164,165),0),((166,167,168),0),
    ((8,),0),((45,),0),((51,),0),((196,197),0),((201,202,203,204,205),0),((276,277),0),((320,321,322,323),0)]
an=an+[dict(id=-1-i,loop=0 if l else None,entries=[dict(frame=f) for f in e]) for i,(e,l) in enumerate(PLAYED)]
use={}
for a in an:
    for e in a['entries']: use.setdefault(e['frame'],[]).append(a.get('id',an.index(a)))
# (drawings only the code starts, from other tables: standing after a landing, reaching for a ledge, punches, swimming...)
EXTRA=[8,*range(43,47),50,51,52,106,107,108,116,*range(118,123),*range(139,169),196,*range(201,206),276,277,*range(320,324)]
used=sorted(set(use)|set(EXTRA));
N=128; X0,Y0=-64,-74
out=open('build/t3dfit/spr.raw','wb'); out.write(struct.pack('<4i',len(used),N,X0,Y0))
for f in used:
    out.write(struct.pack('<i',f)); out.write(anim.compose(sp,f,(X0,Y0,X0+N,Y0+N)).tobytes())
nb={}
for a in an:
    e=[x['frame'] for x in a['entries']]; L=a['loop'] is not None
    for i,f in enumerate(e):
        o=nb.setdefault(f,[-1,-1])
        for k,g in enumerate((e[i-1] if i or L else -1, e[(i+1)%len(e)] if i+1<len(e) or L else -1)):
            if o[k]<0 and g!=f: o[k]=g
for f in EXTRA: nb.setdefault(f,[g if g in EXTRA else -1 for g in (f-1,f+1)])
# the 20 of the rider of the motocross (area 6's own sprites, frames 25-44 of its table 0x36; src/x006/updateL3Type3BObject.c) are
# 370-389 here and in tomba3d_poses.inc.  They face left on the disc: turned over, as the poses are kept
RIDER=345
def rider():
    """Draws the player's frames when riding."""
    import vram,area000
    from PIL import Image
    x=open('game/AREA06/X006.BIN','rb').read(); base=0x800E8028
    word=lambda a: struct.unpack_from('<I',x,a-base)[0]
    row=lambda a: [tuple(area000.rgb555(v))+(255,) if v else (0,0,0,0) for v in struct.unpack_from('<16H',x,word(a)-base)]
    pal={0x7C09:row(0x8011F2CC),0x7C49:row(0x8011F2E0)}         # hair and arms, trousers: what the game puts at (144, 496)
    v=vram.ctx_get('AR06',1); tab=vram.parse_spr(next(d for r,d in area000.list_blocks('AR06',1) if r['kind']==0x36))
    for f in range(25,45):
        im=Image.new('RGBA',(N,N)); px=im.load()
        for p in reversed(tab[f]):
            at=(((p[5]+1)&15)*64)+((p[5]+1)>>4&1)*256*1024     # (the object adds 1 to the page)
            for b in range(p[9]):
                for a in range(p[8]):
                    o=2*(at+(p[1]+b)*1024+(p[0]+a>>2)); c=pal[p[2]][(v.d[o]|v.d[o+1]<<8)>>4*(p[0]+a&3)&15]
                    if c[3]: px[-(p[12]+a)-1-X0,p[13]+b-Y0]=c
        yield RIDER+f,im
ride=list(rider())
for f,im in ride: out.write(struct.pack('<i',f)); out.write(im.tobytes())
out.seek(0); out.write(struct.pack('<i',len(used)+len(ride))); out.close()
STEPS=[((25,26),1),((26,27),1),((27,28),1),((31,30,29,30,31,32,33,32),1),((37,38,37,39),1),((41,42,43,44),1)]
for e,_ in STEPS:
    for i,f in enumerate(e):
        for g in (e[i-1],e[(i+1)%len(e)]):
            o=nb.setdefault(RIDER+f,[-1,-1])
            if RIDER+g not in o and -1 in o: o[o.index(-1)]=RIDER+g
for a,b,c in ((34,28,35),(35,34,28),(36,28,37),(40,28,28)): nb[RIDER+a]=[RIDER+b,RIDER+c]
open('build/t3dfit/nbr.txt','w').write(''.join('%d %d %d\n'%(f,*nb[f]) for f in nb))
drops=[]
for f in range(340,346):
    im=anim.compose(sp,f,(X0,Y0,X0+N,Y0+N)).load(); left={(x,y) for x in range(N) for y in range(N) if im[x,y][3]}
    while left:
        q=[left.pop()]; g=[]
        while q:
            x,y=q.pop(); g.append((x,y))
            for p in [(x+i,y+j) for i in (-1,0,1) for j in (-1,0,1)]:
                if p in left: left.remove(p); q.append(p)
        xs=[x for x,_ in g]; ys=[y for _,y in g]
        if len(g)<9: drops.append((f,min(xs)+X0,min(ys)+Y0,max(xs)-min(xs)+1,max(ys)-min(ys)+1))
open('build/t3dfit/drops.txt','w').write(''.join('%d %d %d %d %d\n'%d for d in sorted(drops)))
