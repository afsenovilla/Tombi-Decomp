// FUNC 80046610 1864 MAIN0
// MATCHING 80046610 1864
#include "TOBJ.H"
#include "gamestate.h"
#define U16(o, k) (*(unsigned short *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
#define PTR(o, k) (*(char **)((char *)(o) + (k)))
extern short LIST_COUNTER;
extern unsigned short ONSCREEN_OBJECT_COUNT;
extern short DAT_1f80024c; /* CAT4_OBJECT_COUNT */
extern unsigned short CAT4_OBJECT_COUNT;
extern TObj **ONSCREEN_OBJECT_LIST;
extern TObj **CAT4_OBJECT_LIST;
extern int weaponOnHitGetResult(TObj *, TObj *);
extern void spawnImpactEffect(int, int, int, int);
extern void FUN_8001e4f0(int); /* playSFX */

extern void weaponHitCat4Type00(TObj *, TObj *);
extern void weaponHitCat4Type39(TObj *, TObj *);
extern void weaponHitCat4Type03(TObj *, TObj *);
extern void func_8011DF3C(TObj *, TObj *);
extern void func_8011F330(TObj *, TObj *);
extern void func_8011F418(TObj *, TObj *);
extern void func_8011F41C(TObj *, TObj *);
extern void func_8011F518(TObj *, TObj *);
extern void func_8011F568(TObj *, TObj *);
extern void func_8011F5B4(TObj *, TObj *);
extern void func_8011FEC8(TObj *, TObj *);
extern void func_801202E4(TObj *, TObj *);
extern void func_801208C4(TObj *, TObj *);
extern void func_80120FC0(TObj *, TObj *);
extern void func_801213F0(TObj *, TObj *);
extern void func_80125868(TObj *, TObj *);
extern void func_801258E4(TObj *, TObj *);
extern void func_8012593C(TObj *, TObj *);
extern void weaponHitCat4Type02(TObj *, TObj *);
extern void func_80125994(TObj *, TObj *);
extern void weaponHitCat4Type01(TObj *, TObj *);
extern void func_80125AE4(TObj *, TObj *);
extern void func_80125FBC(TObj *, TObj *);

/* Checks if the two collision boxes overlap. */
static __inline__ short hit(TObj *a, TObj *b)
{
    short dx;
    if ((unsigned short)(U16(a->d, 2) - U16(b->d, 2) + 0x2d) >= 0x5b)
        return -1;
    dx = U16(a->h, 2) - U16(b->h, 2);
    if ((unsigned short)(dx + ((*(unsigned short*)&b->box0) + (*(unsigned short*)&a->box0))) > b->box1 + a->box1)
        return -1;
    if ((unsigned short)(((*(unsigned short*)&a->y.p.whole) - (*(unsigned short*)&b->y.p.whole)) + ((*(unsigned short*)&a->box2) + (*(unsigned short*)&b->box2))) > a->box3 + b->box3)
        return -1;
    LIST_COUNTER = 0;
    if (dx < 0)
        return 0;
    return 1;
}

/* Handles the hit of one weapon on one object. */
static __inline__ void col(TObj *a, TObj *b)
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
            if ((b->category & 0x7f) == 4)
                FUN_8001e4f0(6);
            else
                FUN_8001e4f0(7);
        }
    }
}

/* Tests the player's weapons against the category 4 objects and runs the hit handler of each type and
 * area. */
void collideWeaponsWithCat4Objects(void)
{
    short n = ONSCREEN_OBJECT_COUNT;
    TObj **pp = ONSCREEN_OBJECT_LIST;
    TObj **qq;
    TObj *a, *b;

    if (DAT_1f80024c == 0)
        return;
    while (n != 0) {
        a = *pp++;
        n--;
        if (!(a->active & 1) || a->ba5 == 0)
            continue;
        qq = CAT4_OBJECT_LIST;
        for (LIST_COUNTER = CAT4_OBJECT_COUNT; LIST_COUNTER != 0;) {
            b = *qq++;
            LIST_COUNTER--;
            if (!(b->active & 1))
                continue;
            switch (b->type) {
            case 0:
                weaponHitCat4Type00(a, b);
                break;
            case 1:
                weaponHitCat4Type01(a, b);
                break;
            case 3:
                weaponHitCat4Type03(a, b);
                break;
            case 4:
                if (GAME.selectedArea == 0) {
            case 2:
                    weaponHitCat4Type02(a, b);
                    break;
                }
                func_8011FEC8(a, b);
                break;
            case 5:
                func_80125AE4(a, b);
                break;
            case 0xb: case 0xc:
                func_801258E4(a, b);
                break;
            case 6: case 0x42: case 0x43:
                col(a, b);
                break;
            case 10:
                col(a, b);
                break;
            case 0x14:
                func_80125868(a, b);
                break;
            case 0x15:
                func_80125994(a, b);
                break;
            case 0xf:
                col(a, b);
                break;
            case 0x1c:
                func_801208C4(a, b);
                break;
            case 0x1d:
                func_8011DF3C(a, b);
                break;
            case 0x23:
                func_80125FBC(a, b);
                break;
            case 0x28:
                func_8011F5B4(a, b);
                break;
            case 0x1f:
                func_8011F568(a, b);
                break;
            case 0x2e:
                func_801202E4(a, b);
                break;
            case 0x2f:
                func_8012593C(a, b);
                break;
            case 0x24:
                func_8011F330(a, b);
                break;
            case 0x22:
                func_8011F418(a, b);
                break;
            case 0x33:
                func_80120FC0(a, b);
                break;
            case 0x34:
                func_8011F518(a, b);
                break;
            case 0x39:
                weaponHitCat4Type39(a, b);
                break;
            case 0x31:
                func_801213F0(a, b);
                break;
            case 0x1e:
                func_8011F41C(a, b);
                break;
            }
        }
    }
}
