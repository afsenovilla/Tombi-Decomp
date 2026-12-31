// FUNC 80119a4c 268 X014
// MATCHING 80119a4c 268
#include "TOBJ.H"
extern int angleFromDelta(int, int);
extern int SquareRoot0(int);

/* Checks if the defeated Evil Pig is near enough and in front of the bag that captures it. */
int bossCaptureBossInReach(TObj *o, TObj *p)
{
    unsigned char a;
    int dx, dy;

    if (p == 0)
        goto fail;
    if (p->b6a == 0)
        return 0;
    a = 0x40;
    if ((p->animFrame & 2) == 0)
        a = ((p->animFrame & 1) == 0) << 7;
    if ((unsigned char)(a - o->d8c + 0x20) > 0x40)
        return 0;
    dx = p->h->p.whole - o->h->p.whole;
    dy = p->y.p.whole - o->y.p.whole;
    a = angleFromDelta(dx, dy);
    o->wb0 = (unsigned char)a;
    o->d38 = a & 0xff;
    if ((unsigned char)(a - o->d8c + 0x20) > 0x40) {
    fail:
        return 0;
    }
    return SquareRoot0(dx * dx + dy * dy) < 0x29;
}
