// FUNC 8012176c 240 X014
// MATCHING 8012176c 240
#include "TOBJ.H"
extern TObj *allocObjectLayer2(void);
extern int angleFromDelta(int, int);
extern unsigned short PLAYER_H_WHOLE[], PLAYER_Y_WHOLE[];

/* Creates a shot of the Evil Pig of the flower forest, aimed at the player. */
int spawnFlowerForestPigShot(TObj *p, int sub)
{
    TObj *o = allocObjectLayer2();
    short dx, dy;
    if (o != 0) {
        o->active = 1;
        o->type = 0x47;
        o->subtype = sub;
        o->b0c = 0;
        if (p->animFrame & 1) o->a.raw = (p->a.p.whole - 0x20) << 16;
        else o->a.raw = (p->a.p.whole + 0x20) << 16;
        o->y.raw = (p->y.p.whole - 4) << 16;
        o->b.raw = p->b.p.whole << 16;
        dx = PLAYER_H_WHOLE[0] - o->a.p.whole;
        dy = PLAYER_Y_WHOLE[0] - o->y.p.whole;
        return o->d38 = (unsigned char)angleFromDelta(dx, dy);
    }
}
