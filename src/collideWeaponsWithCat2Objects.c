// FUNC 80045f00 1808 MAIN0
// MATCHING 80045f00 1808
#include "TOBJ.H"
#define U16(o, k) (*(unsigned short *)((char *)(o) + (k)))
#define S16(o, k) (*(short *)((char *)(o) + (k)))
#define PTR(o, k) (*(char **)((char *)(o) + (k)))
extern short LIST_COUNTER;
extern unsigned short ONSCREEN_OBJECT_COUNT;
extern short DAT_1f800246; /* CAT2_OBJECT_COUNT */
extern unsigned short CAT2_OBJECT_COUNT;
extern TObj **ONSCREEN_OBJECT_LIST;
extern TObj **CAT2_OBJECT_LIST;
extern int weaponOnHitGetResult(TObj *, TObj *);
extern void spawnImpactEffect(int, int, int, int);
extern void FUN_8001e4f0(int); /* playSFX */
extern void FUN_80125f04(TObj *, TObj *);
extern void weaponHitCat2Type01(TObj *, TObj *);
extern void weaponHitCat2Type02(TObj *, TObj *);
extern void FUN_80120a2c(TObj *, TObj *);
extern void weaponHitCat2Type0E(TObj *, TObj *);
extern void weaponHitCat2Type12(TObj *, TObj *);
extern void weaponHitCat2Type06(TObj *, TObj *);
extern void weaponHitCat2Type07(TObj *, TObj *);
extern void weaponHitCat2Type08(TObj *, TObj *);
extern void FUN_8011f844(TObj *, TObj *);
extern void FUN_8011ddc0(TObj *, TObj *);
extern void FUN_80126004(TObj *, TObj *);
extern void FUN_80125b88(TObj *, TObj *);
extern void FUN_80120ba0(TObj *, TObj *);
extern void FUN_8011ff64(TObj *, TObj *);
extern void FUN_8011f978(TObj *, TObj *);
extern void FUN_8011f7ec(TObj *, TObj *);
extern void FUN_80120564(TObj *, TObj *);
extern void FUN_8011d2dc(TObj *, TObj *);
extern void FUN_8011cba0(TObj *, TObj *);
extern void FUN_8011cff0(TObj *, TObj *);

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

/* Tests the player's weapons against the category 2 objects and runs the hit handler of each type and
 * area. */
void collideWeaponsWithCat2Objects(void)
{
    short n = ONSCREEN_OBJECT_COUNT;
    TObj **pp = ONSCREEN_OBJECT_LIST;
    TObj **qq;
    TObj *a, *b;

    if (DAT_1f800246 == 0)
        return;
    while (n != 0) {
        a = *pp++;
        n--;
        if (!(a->active & 1) || a->ba5 == 0)
            continue;
        qq = CAT2_OBJECT_LIST;
        for (LIST_COUNTER = CAT2_OBJECT_COUNT; LIST_COUNTER != 0;) {
            b = *qq++;
            LIST_COUNTER--;
            if (!(b->active & 1))
                continue;
            switch (b->type) {
            case 0:
                FUN_80125f04(a, b);
                break;
            case 1:
                weaponHitCat2Type01(a, b);
                break;
            case 2:
                weaponHitCat2Type02(a, b);
                break;
            case 10:
                FUN_80120a2c(a, b);
                break;
            case 11:
                col(a, b);
                break;
            case 4:
                col(a, b);
                break;
            case 14:
                weaponHitCat2Type0E(a, b);
                break;
            case 18:
                weaponHitCat2Type12(a, b);
                break;
            case 6:
                weaponHitCat2Type06(a, b);
                break;
            case 7:
                weaponHitCat2Type07(a, b);
                break;
            case 8:
                weaponHitCat2Type08(a, b);
                break;
            case 30:
                FUN_8011f844(a, b);
                break;
            case 16:
            case 26:
            case 28:
                col(a, b);
                break;
            case 39:
                FUN_8011ddc0(a, b);
                break;
            case 17:
                FUN_80126004(a, b);
                break;
            case 19:
                FUN_80125b88(a, b);
                break;
            case 33:
                FUN_80120ba0(a, b);
                break;
            case 40:
                FUN_8011ff64(a, b);
                break;
            case 41:
                FUN_8011f978(a, b);
                break;
            case 56:
                FUN_8011f7ec(a, b);
                break;
            case 58:
                FUN_80120564(a, b);
                break;
            case 59: case 60: case 61: case 62:
            case 63: case 64: case 65: case 66:
                FUN_8011d2dc(a, b);
                break;
            case 71:
                FUN_8011cba0(a, b);
                break;
            case 79:
                FUN_8011cff0(a, b);
                break;
            }
        }
    }
}
