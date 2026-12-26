"""tools/tomba3d_fit: the drawings of the player's disc and their neighbours, to build/t3dfit (never committed)."""
import sys; sys.path.insert(0,'tools')
import anim,struct
sp=anim.Sprites(); an=anim.tombi_owner()['animations']
use={}
for a in an:
    for e in a['entries']: use.setdefault(e['frame'],[]).append(a.get('id',an.index(a)))
used=sorted(use);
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
open('build/t3dfit/nbr.txt','w').write(''.join('%d %d %d\n'%(f,*nb[f]) for f in nb))
