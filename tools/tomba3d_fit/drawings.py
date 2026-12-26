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
