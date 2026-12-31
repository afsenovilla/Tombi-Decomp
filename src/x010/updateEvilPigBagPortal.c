// FUNC 8011a778 1016 X010
// MATCHING 8011a778 1016
#include "spad.h"
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"

typedef struct { short x, y, w, h; } RECT;

static char D_8012F2A8[64] = {
    0, 0, -0x19, 0x1c, -0x18, 0x18, -0x16, 0x18, -0x14, 0x14, -0x12, 0x10, -0x10, 0x10, -0xe, 0xc,
    0x13, 0xd, 0x15, 9, 0x17, 9, 0x19, 5, 0x1b, 5, 0x1d, 1, 0x3f, 1, -1, 0x7f,
    0, 0, -0x67, 1, 0x3f, 0x4f, -0x21, 0x3e, -0x61, 0x32, 0x5f, 0x26, 0x1c, 0x1a, -6, 0xd,
    0x57, 1, 0x5f, 0x6b, -0x23, 0x5a, -9, 0x31, -0x4b, 0x1d, -8, 0x45, 0x5a, 0x4e, -0x64, 0x56,
};
extern short D_8012F2E8[];
extern void FUN_8005f3c0(RECT *, char *); /* LoadImage */
extern void FUN_80018cf0(TObj *); /* ObjListPush_1F800224 */
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void evilPigBagPortalOpen(TObj *);
extern void evilPigBagPortalEnter(TObj *);
extern void FUN_80018838(TObj *); /* ObjFreeDup */

/* Checks if the player is near enough to the object. */
static __inline__ int near(TObj *o)
{
    if (GVARS.playerLanded == 0)
        return 0;
    if ((unsigned short)(o->h->p.whole - (*(unsigned short*)((char*)&SPAD.i174 + 2))) >= 0x12d)
        return 0;
    return (unsigned short)(SPAD.s186 - (o->y.p.whole + 0x10)) < 0xc9;
}

/* Handler of an Evil Pig bag: it only exists once it was found, and the player can go in through it. */
void updateEvilPigBagPortal(TObj *o)
{
    RECT r;
    TObj *p;
    int dx, dy;

    switch (o->b04) {
    case 0:
        if (GCD.bd0ca == 0 || (GV2.bc3 & 0x10)) {
            o->b04 = 3;
            break;
        }
        o->b04++;
        o->b0a = 0x13;
        o->b6a = 0;
        o->active = 2;
        if (o->b0c == 0) {
            r.x = 0x80;
            r.y = 0x1fe;
            r.w = 0x10;
            r.h = 2;
            FUN_8005f3c0(&r, D_8012F2A8);
            o->box0 = 0x18;
            o->box1 = 0x30;
            o->box2 = 0x18;
            o->box3 = 0x32;
        } else {
            o->box0 = 0xa;
            o->box1 = 0x14;
            o->box2 = 0xe;
            o->box3 = 0x36;
        }
        o->d84 = 0;
        o->d88 = D_8012F2E8[o->b0c];
        o->d8c = 0;
        if (((unsigned char*)&GCD.bcf0c)[0] == 0) {
            o->step = 0;
            o->w74 = 0x800;
            o->w76 = 0x800;
            o->w78 = 0x800;
        } else {
            if (o->b0c == 0) {
                o->step = 2;
                o->active = 1;
            } else {
                o->step = 1;
                o->active = 2;
            }
            o->w74 = 0x1000;
            o->w76 = 0x1000;
            o->w78 = 0x1000;
        }
        break;
    case 1:
        if (o->b0c != 0) {
            p = (TObj *)o->d90;
            if (p->visible == 0)
                break;
            o->w74 = p->w74;
            o->w76 = p->w76;
            o->w78 = p->w78;
            dx = ((Fix16 *)&o->d30)->p.whole * o->w74;
            dy = ((Fix16 *)&o->d34)->p.whole * o->w74;
            o->h->raw = p->h->raw + (dx << 4);
            o->y.raw = p->y.raw + (dy << 4);
            o->visible = 1;
            FUN_80018cf0(o);
            switch (o->step) {
            case 0:
                if (o->b6a)
                    o->step++;
                break;
            case 1:
                if (o->b0c == 2) {
                    o->d88 -= 0x20;
                    if (o->d88 < -0x638) {
                        o->d88 = -0x638;
                        o->step++;
                    }
                } else {
                    o->d88 += 0x20;
                    if (o->d88 > 0x638) {
                        o->d88 = 0x638;
                        o->step++;
                    }
                }
                break;
            case 2:
                o->active = 1;
                break;
            }
        } else {
            FUN_800202b4(o);
            switch (o->step) {
            case 0:
                if (near(o))
                    o->step++;
                break;
            case 1:
                evilPigBagPortalOpen(o);
                break;
            case 2:
                evilPigBagPortalEnter(o);
                break;
            }
        }
        break;
    case 2:
        break;
    case 3:
        FUN_80018838(o);
        break;
    }
}
