// FUNC 8012d518 340 X003
// MATCHING 8012d518 340
// VERSION SLPS_01144 x03 8012C6F0 304
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"

extern short probeCollisionAtDepthA(TObj *, short, short);
extern short TileCollideAt(TObj *, short, short);

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (o->b69 == 1) {
        o->b69 = 0;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        return 1;
    }
    return 0;
}

/* Checks if the winged pig hits the ceiling, the ground or the limits of its area. */
int func_8012C6F0(TObj *o)
{
    switch (o->velX & 7) {
    case 1:
    case 3:
        if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) return 1;
        break;
    case 5:
    case 7:
        if (land(o)) return 1;
        break;
    }
    if (o->animFrame & 1) {
        if (o->a.p.whole < o->wb6) return 1;
    } else {
        if (o->a.p.whole > o->wb8) return 1;
    }
    return 0;
}
#else
#include "TOBJ.H"

extern short probeCollisionAtDepthA(TObj *, short, short);
extern short TileCollideAt(TObj *, short, short);

/* Handles the landing on the ground. */
static __inline__ int land(TObj *o)
{
    if (o->b69 == 1) {
        o->b69 = 0;
        return 1;
    }
    if (TileCollideAt(o, o->h->p.whole, o->y.p.whole + 0x10)) {
        o->b69 = 0;
        return 1;
    }
    return 0;
}

/* Checks if the winged pig hits the ceiling, the ground or the limits of its area. */
int wingedForkPigCheckCollide(TObj *o)
{
    switch (o->velX & 7) {
    case 1:
    case 3:
        if (probeCollisionAtDepthA(o, o->h->p.whole, o->y.p.whole - 0x10)) return 1;
        break;
    case 5:
    case 7:
        if (land(o)) return 1;
        break;
    }
    if (o->animFrame & 1) {
        if (o->a.p.whole < o->wb6) return 1;
    } else if (o->y.p.whole < -0x46a) {
        if (o->wb8 - 0x14 < o->a.p.whole) return 1;
    } else {
        if (o->a.p.whole > o->wb8) return 1;
    }
    return 0;
}
#endif
