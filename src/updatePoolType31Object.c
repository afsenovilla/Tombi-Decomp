// FUNC 8002e83c 624 MAIN0
// MATCHING 8002e83c 624
#include "TOBJ.H"
extern short COS_TABLE[];
extern short NEG_SIN_TABLE[];
extern void *POOL_TYPE31_ANIM;
extern unsigned short TICK_COUNT;
extern int UPDATE_OBJECT_INDEX;
extern TObj *ObjAlloc(void);
extern int Rand(void);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void ObjCullRegister(TObj *);
extern void ObjFree(TObj *);

/* Sets the start values of the object. */
static __inline__ void setup(TObj *p)
{
    p->b04 = 1;
    p->type = 0x31;
    p->animFrame = 1;
    p->active = 1;
    p->b0a = 0;
    p->b0b = 0;
    p->b0f = 0;
    p->w1e = 0x14;
    p->b0d = 1;
    p->w08 = ((p->b0c + 0x1fc) << 6) | 0x17;
    p->d3c = ((struct { char pad[0x2d8]; int v; } *)0x1F800000)->v;
    p->anim = POOL_TYPE31_ANIM;
    AnimLoadDuration(p);
}

/* Handler of type 0x31: scatters small particles in a circle around a point for a while. */
void updatePoolType31Object(TObj *o)
{
    TObj *p;
    int r;
    int s;

    switch (o->b04) {
    case 0:
        switch (o->subtype) {
        case 0:
            if ((TICK_COUNT + UPDATE_OBJECT_INDEX) & 1) {
                if (--o->timer == -1) {
                    o->b04 = 3;
                    break;
                }
                p = ObjAlloc();
                if (p != 0) {
                    r = Rand();
                    s = ((r & 1) << 11) + 0x800;
                    p->h->raw = o->h->raw;
                    p->y.raw = o->y.raw;
                    p->d->raw = o->d->raw;
                    p->h->raw += (COS_TABLE[r & 0xf0] * s) >> 4;
                    p->y.raw += (NEG_SIN_TABLE[r & 0xf0] * s) >> 4;
                    setup(p);
                }
            }
            break;
        case 1:
            setup(o);
            break;
        }
        break;
    case 1:
        ObjCullRegister(o);
        if (AnimAdvance(o) != 0) o->b04 = 3;
        break;
    case 2:
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
