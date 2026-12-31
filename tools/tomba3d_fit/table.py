"""tools/tomba3d_fit: table.py POSES.txt [FRAME...] = write port2/runtime/tomba3d_poses.inc; table.py --back POSES.txt = the other way;
table.py --faces = the eyes and mouths below for the C tools."""
import math,os,re,sys
def rng(t):
    """Numbers of a list such as "1,4-6"."""
    o=set()
    for x in t.split(','):
        a,_,b=x.partition('-'); o|=set(range(int(a),int(b or a)+1))
    return o
EYES=[('POP',rng('61-64')),('WIDE',rng('66-67,283-289,291-292,294')),('CRY',rng('253-268')),('SQUINT',rng('232-233,340-345')),('SHUT',rng('54-56,331')),('JOY',rng('190-191,281-282')),
    ('FROWN',rng('45,130-134,139-147,193,195,231,276'))]
MOUTH=[('BOPEN',rng('61-64,233,283-287,291-292')),('OPEN',rng('281-282,294,336')),('TEETH',rng('190-191')),('LAUGH',rng('189,280,338')),('GRIN',rng('72-73,169,257')),
    ('BGRIN',rng('66-67,71,188,256,258-259,278,386-389')),('SMALL',rng('36-38,69-70,141,144,147,156,159,162,277,178,197,198,223,232,254-255,260-262,267-269,279,293,335,340-342'))]
HANDS=rng('52,61-64,106-108,118-122,201-205,320-323,71-94,101-104,109-117,125-129,136-138,192-195,206-214,223-227,250-252,281-287,290-292,294-319,329-334,338,340-345,53-59,219-221')
pick=lambda t,f,d: next((n for n,s in t if f in s),d)
INC='port2/runtime/tomba3d_poses.inc'
if sys.argv[1]=='--faces':
    E=['LIDDED','WIDE','POP','CRY','SQUINT','SHUT','JOY','FROWN']; M=['NONE','SMALL','GRIN','LAUGH','OPEN','TEETH','','','','','BGRIN','BLAUGH','BOPEN']
    open('build/t3dfit/faces.txt','w').write(''.join('%d %d %d\n'%(f,E.index(pick(EYES,f,'LIDDED')),M.index(pick(MOUTH,f,'NONE'))) for f in range(390)))
    sys.exit()
if sys.argv[1]=='--back':
    o=[]
    for l in open(INC):
        if l[0]!='{': continue
        v=[int(x) for x in re.findall(r'-?\d+',re.sub(r'[A-Z]+','0',l))]
        o.append(' '.join([str(v[0])]+['%.4f'%(x/127) for x in v[6:66]]+['%g'%(x/8) for x in v[4:6]]+['0'])+'\n')
    open(sys.argv[2],'w').write(''.join(o)); sys.exit()

# Multiplies two rotations.
def mul(a,b): return [a[0]*b[0]-a[1]*b[1]-a[2]*b[2]-a[3]*b[3],a[0]*b[1]+a[1]*b[0]+a[2]*b[3]-a[3]*b[2],a[0]*b[2]-a[1]*b[3]+a[2]*b[0]+a[3]*b[1],a[0]*b[3]+a[1]*b[2]-a[2]*b[1]+a[3]*b[0]]
def arms(P,nbr):
    """The drawings do not say how an arm is turned about its own bone, and what the fit chose changed from one to the next: the
    hands went round the wrist.  So no part of an arm turns about its bone (z): what the upper arm had goes to the forearm, then
    to the hand, and is dropped there, which leaves every bone where it was.  And the hand bends no more than BEND, near what
    it does in the drawings before and after."""
    BEND=(28,50); hand={}
    for f,q in P.items():
        for s in (2,5):
            for i in (s,s+1,s+2):
                w,z=q[i][0],q[i][3]; n=math.hypot(w,z) or 1; w,z=(w/n,z/n) if w or z else (1,0)
                q[i]=mul(q[i],[w,0,0,-z])
                if i<s+2: q[i+1]=mul([w,0,0,z],q[i+1])
            w,x,y,z=q[s+2]; n=math.sqrt(w*w+x*x+y*y); w,x,y=(v/n*(-1 if w<0 else 1) for v in (w,x,y))
            a=2*math.acos(min(1,w)); u=math.hypot(x,y) or 1; m=math.radians(BEND[f in HANDS]); a=min(a,m)
            hand[f,s]=[x/u*a,y/u*a]
    for _ in range(2):
        old=dict(hand)
        for f,s in hand:
            o=[old[g,s] for g in nbr.get(f,()) if (g,s) in old]
            if o: hand[f,s]=[old[f,s][k]*.5+sum(v[k] for v in o)/len(o)*.5 for k in (0,1)]
    for (f,s),(x,y) in hand.items():
        a=math.hypot(x,y); k=math.sin(a/2)/a if a else 0; P[f][s+2]=[math.cos(a/2),x*k,y*k,0]

o=["/* made by tools/tomba3d_fit (see there); frame, eyes, mouth, open hands, x, y, the parts' turns */\n"]
P={}; at={}
for l in open(sys.argv[1]):
    v=l.split(); q=[float(x) for x in v[1:]]; at[int(v[0])]=q[60:62]; P[int(v[0])]=[q[4*i:4*i+4] for i in range(15)]
arms(P,{int(l.split()[0]):[int(x) for x in l.split()[1:]] for l in open('build/t3dfit/nbr.txt')})
for f in sorted(P):
    r=[]
    for c in P[f]:
        m=sum(x*x for x in c)**.5; s=-1 if c[0]<0 else 1
        r.append('{%s}'%','.join(str(round(127*x/m*s)) for x in c))
    o.append('{%d,%s,%s,%d,%d,%d,{%s}},\n'%(f,pick(EYES,f,'LIDDED'),pick(MOUTH,f,'NONE'),f in HANDS,round(at[f][0]*8),round(at[f][1]*8),','.join(r)))
only=set(sys.argv[2:])          # (these frames; the others' lines stay as they are)
if only:
    old={l.split(',')[0][1:]:l for l in open(INC) if l[0]=='{'}
    o=o[:1]+[l if l.split(',')[0][1:] in only else old.get(l.split(',')[0][1:],l) for l in o[1:]]
open(INC,'w').write(''.join(o))
if os.path.exists('build/t3dfit/drops.txt'):
    open(INC.replace('poses','drops'),'w').write('/* made by tools/tomba3d_fit (drawings.py): frame, x, y, width, height */\n'+
        ''.join('{%s},\n'%','.join(l.split()) for l in open('build/t3dfit/drops.txt')))
