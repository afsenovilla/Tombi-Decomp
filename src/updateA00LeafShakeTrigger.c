// FUNC 8012e4c4 1024 X000
// MATCHING 8012e4c4 1024
#include "spad.h"
#include "TOBJ.H"
typedef struct { TObj t; char pad[0xec - 0xc0]; } E;
extern TObj PLAYER;
extern E OBJECT_POOL_LAYER1[];
extern short SWAP_INDEX;
extern int isObjectInView(TObj *);
extern void spawnLeafShakeLeaves(int, int, int);
extern void SfxPlay2(int, int);
extern void spawnLayer3Object(int, int, int, int);
extern void freeObjectLayer2(TObj *);

/* Checks if the two objects touch. */
static __inline__ int Hit(TObj *o, TObj *p)
{
    if (o->subtype && (unsigned short)(p->b.p.whole - o->b.p.whole + 0x2d) >= 0x5b)
        return 0;
    if ((unsigned short)(p->a.p.whole - o->a.p.whole + (p->box0 + o->box0)) > p->box1 + o->box1)
        return 0;
    if ((unsigned short)(p->y.p.whole - o->y.p.whole + (o->box2 + p->box2)) > o->box3 + p->box3)
        return 0;
    o->b68 = 1;
    return 1;
}

/* What happens on contact: sound and falling leaves. */
static __inline__ void Act(TObj *o)
{
    SfxPlay2(0x39, 10);
    if (o->subtype == 0) {
        spawnLayer3Object(0x16, 0x154, -0xbe, 0);
        spawnLayer3Object(0x16, 0x17c, -0xbe, 0);
    } else {
        spawnLayer3Object(0x16, 0x352, -0x96, 0x5a);
    }
    o->timer = 0x78;
    o->step++;
}

/* Handler of a spot of area 0 where leaves fall when the player touches the plant. */
void updateA00LeafShakeTrigger(TObj *o)
{
    TObj *pl;
    E *e;
    switch (o->b04) {
    case 0:
        o->box0 = 0x19;
        o->box1 = 0x32;
        o->box2 = 0x19;
        o->box3 = 0x32;
        o->b04++;
        break;
    case 1:
        pl = &PLAYER;
        switch (o->step) {
        case 0:
            if (isObjectInView(o) == 0)
                break;
            if ((SPAD.s1f8 + SPAD.i198) & 1) {
                if (Hit(o, pl)) {
                    spawnLeafShakeLeaves(pl->a.p.whole, (short)(pl->y.p.whole - 0x10), pl->b.p.whole);
                    Act(o);
                }
            } else {
                e = OBJECT_POOL_LAYER1;
                for (SWAP_INDEX = 0; SWAP_INDEX < 4; SWAP_INDEX++, e++) {
                    if (e->t.active == 1 && Hit(o, &e->t)) {
                        spawnLeafShakeLeaves(e->t.a.p.whole, e->t.y.p.whole, e->t.b.p.whole);
                        Act(o);
                        break;
                    }
                }
            }
            break;
        case 1:
            if (--o->timer == -1)
                o->step = 0;
            break;
        }
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
