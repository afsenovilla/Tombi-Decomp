// FUNC 8012160c 272 X000
// MATCHING 8012160c 272
#include "TOBJ.H"
extern signed char A00_AP_BOX_SPARKLE_OFFSETS[];
extern int UPDATE_OBJECT_INDEX;
extern unsigned char TICK_COUNT;
extern void a00ApBox50kSparkleParticles(TObj *);
extern TObj *ObjAlloc(void);

/* Makes the 50,000 AP box give off sparkles. */
void a00ApBox50kSparkle(TObj *o)
{
    unsigned short u;
    TObj *n;
    unsigned int i;
    Fix16 *hp;

    u = o->timer + 1;
    o->timer = u;
    if ((u & 7) == 0)
        a00ApBox50kSparkleParticles(o);
    o->d88 = (o->d88 + 0x18) & 0xfff;
    u = o->w22 + 1;
    o->w22 = u;
    if ((u & 7) == 0 && (n = ObjAlloc()) != 0) {
        n->active = 1;
        n->type = 0x31;
        n->subtype = 1;
        hp = n->h;
        n->b0c = (TICK_COUNT + (char)UPDATE_OBJECT_INDEX) & 3;
        i = ((unsigned int)o->d88 >> 8) & 0x1fe;
        hp->raw = o->h->raw + A00_AP_BOX_SPARKLE_OFFSETS[i] * 0x10000;
        n->y.raw = o->y.raw + A00_AP_BOX_SPARKLE_OFFSETS[i + 1] * 0x10000;
        n->d->raw = o->d->raw + -0x100000;
    }
}
