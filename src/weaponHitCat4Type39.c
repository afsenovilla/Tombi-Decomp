// FUNC 800450e8 452 MAIN0
// MATCHING 800450e8 452
#include "TOBJ.H"
#define U16(o, k) (*(unsigned short *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
#define PTR(o, k) (*(char **)((char *)(o) + (k)))
extern unsigned short LIST_COUNTER;
extern int weaponOnHitGetResult(TObj *, TObj *);
extern void spawnImpactEffect(int, int, int, int);
extern void FUN_8001e4f0(int); /* playSFX */

/* Checks if the two collision boxes overlap. */
static __inline__ short hit(TObj *a, TObj *b)
{
    if ((unsigned short)(U16(a->d, 2) - U16(b->d, 2) + 0x2d) >= 0x5b)
        return -1;
    if ((unsigned short)((U16(a->h, 2) - U16(b->h, 2)) + ((*(unsigned short*)&b->box0) + (*(unsigned short*)&a->box0))) > b->box1 + a->box1)
        return -1;
    if ((unsigned short)(((*(unsigned short*)&a->y.p.whole) - (*(unsigned short*)&b->y.p.whole)) + ((*(unsigned short*)&a->box2) + (*(unsigned short*)&b->box2))) > a->box3 + b->box3)
        return -1;
    return 1;
}

/* Handles a weapon hitting an object of category 4 type 0x39: result by weapon, impact effect and sound. */
void weaponHitCat4Type39(TObj *a, TObj *b)
{
    int r;

    if (hit(a, b) >= 0) {
        r = 1;
        b->b68 = 1;
        b->b9e = 0;
        switch (weaponOnHitGetResult(a, b)) {
        case 1:
        case 7:
            r = 1;
            break;
        case 4:
        case 5:
        case 10:
            r = 1;
            a->b6a = 1;
            a->active = 2;
            a->wa8 = 0x4ff;
            break;
        case 0:
        case 3:
        case 9:
            r = 2;
            break;
        case 13:
            b->b68 = 0;
            r = -1;
            break;
        case 6:
        case 11:
        case 12:
            r = 2;
            a->b6a = 1;
            a->active = 2;
            a->wa8 = 0x4ff;
            break;
        case 2:
        case 8:
            r = 0;
            b->b9e = 1;
            b->b9f = 0;
            break;
        }
        if (r >= 0) {
            spawnImpactEffect(1, a->a.p.whole, a->y.p.whole, a->b.p.whole);
            FUN_8001e4f0((b->category & 0x7f) == 4 ? 6 : 7);
        }
        LIST_COUNTER = 0;
    }
}
