"""tools/tomba3d_fit: table.py POSES.txt [FRAME...] = write port2/runtime/tomba3d_poses.inc; table.py --back POSES.txt = the other way;
table.py --faces = the eyes and mouths below for the C tools."""
import re,sys
def rng(t):
    o=set()
    for x in t.split(','):
        a,_,b=x.partition('-'); o|=set(range(int(a),int(b or a)+1))
    return o
EYES=[('WIDE',rng('61-64,283-294,338')),('ANGRY',rng('131-134,254-268')),('SQUINT',rng('232-233,340-345')),('SHUT',rng('54-56,190-191,281-282,331')),('HALF',rng('193,195,231'))]
MOUTH=[('OPEN',rng('61-64,189-191,233,278,280-287,291-292,294,336,338')),('SMALL',rng('36-38,66-67,169,178,197,198,223,232,254-259,267-269,279,335,340-342')),('LINE',rng('188'))]
HANDS=rng('61-64,71-94,101-104,109-117,125-129,136-138,192-195,206-214,223-227,250-252,281-287,290-292,294-319,329-334,338,340-345,53-59,219-221')
pick=lambda t,f,d: next((n for n,s in t if f in s),d)
INC='port2/runtime/tomba3d_poses.inc'
if sys.argv[1]=='--faces':
    E=['LIDDED','WIDE','HALF','ANGRY','SQUINT','SHUT']; M=['NONE','SMALL','OPEN','LINE']
    open('build/t3dfit/faces.txt','w').write(''.join('%d %d %d\n'%(f,E.index(pick(EYES,f,'LIDDED')),M.index(pick(MOUTH,f,'NONE'))) for f in range(358)))
    sys.exit()
if sys.argv[1]=='--back':
    o=[]
    for l in open(INC):
        if l[0]!='{': continue
        v=[int(x) for x in re.findall(r'-?\d+',re.sub(r'[A-Z]+','0',l))]
        o.append(' '.join([str(v[0])]+['%.4f'%(x/127) for x in v[6:66]]+['%g'%(x/8) for x in v[4:6]]+['0'])+'\n')
    open(sys.argv[2],'w').write(''.join(o)); sys.exit()

o=["/* made by tools/tomba3d_fit (see there); frame, eyes, mouth, open hands, x, y, the parts' turns */\n"]
for l in sorted(open(sys.argv[1]),key=lambda l:int(l.split()[0])):
    v=l.split(); f=int(v[0]); q=[float(x) for x in v[1:]]
    fl=str(int(f in HANDS))
    p=[q[4*i:4*i+4] for i in range(15)]; r=[]
    for i in range(15):
        c=p[i]; m=sum(x*x for x in c)**.5; s=-1 if c[0]<0 else 1
        r.append('{%s}'%','.join(str(round(127*x/m*s)) for x in c))
    o.append('{%d,%s,%s,%s,%d,%d,{%s}},\n'%(f,pick(EYES,f,'LIDDED'),pick(MOUTH,f,'NONE'),fl,round(q[60]*8),round(q[61]*8),','.join(r)))
only=set(sys.argv[2:])          # (these frames; the others' lines stay as they are)
if only:
    old={l.split(',')[0][1:]:l for l in open(INC) if l[0]=='{'}
    o=o[:1]+[l if l.split(',')[0][1:] in only else old.get(l.split(',')[0][1:],l) for l in o[1:]]
open(INC,'w').write(''.join(o))
