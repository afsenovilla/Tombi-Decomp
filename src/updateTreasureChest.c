// FUNC 80113484 720 X000
// MATCHING 80113484 720
// Debt left: register asm index (tried ~200 temp/type/order forms: best 7, loads or v0/v1 swapped); one second extern name.
#include "TOBJ.H"
typedef void (*ObjFn)(TObj *);
typedef union { int w; struct { unsigned short a, b; } h; } Stage;
extern Stage DAT_8009c960; /* GAME */
extern Stage GAME; /* debt: second name; with one name CSE (follow-jumps) shares one la between .w and the else .h.a in the anim block, the game reloads; tried casts, switch, goto, ptr temp, inverted if */
extern unsigned char DAT_8009cf9d;
extern int DAT_1f8002e0[];
extern int DAT_1f8002d4[];
extern unsigned char TREASURE_CHEST_TPAGE_A1_EARLY[];
extern unsigned char TREASURE_CHEST_TPAGE_BY_AREA_VARIANT[];
extern void **TREASURE_CHEST_A3S9_ANIM_SETS[];
extern void **TREASURE_CHEST_ANIM_SETS[];
extern void treasureChestInitStatic();
extern void treasureChestInitCarried();
extern void treasureChestInitDropped();
static ObjFn DAT_80115d90[7] = {
    (ObjFn)treasureChestInitStatic, (ObjFn)treasureChestInitCarried, (ObjFn)treasureChestInitDropped, (ObjFn)treasureChestInitStatic,
    (ObjFn)treasureChestInitStatic, (ObjFn)treasureChestInitStatic, (ObjFn)treasureChestInitStatic,
};
extern void treasureChestIdle();
extern void treasureChestFollowCarrier();
extern void treasureChestSettleOnGround();
extern void treasureChestWaitForFlag();
extern void treasureChestFall();
static ObjFn DAT_80115dac[7] = {
    (ObjFn)treasureChestIdle, (ObjFn)treasureChestFollowCarrier, (ObjFn)treasureChestSettleOnGround, (ObjFn)treasureChestWaitForFlag,
    (ObjFn)treasureChestFall, (ObjFn)treasureChestIdle, (ObjFn)treasureChestIdle,
};
extern void treasureChestOpenLocked();
extern void treasureChestOpenCarried();
extern void treasureChestOpenLockedStatic();
extern void treasureChestOpenAnimOnly();
extern void treasureChestOpenFalling();
static ObjFn DAT_80115dc8[7] = {
    (ObjFn)treasureChestOpenLocked, (ObjFn)treasureChestOpenCarried, (ObjFn)treasureChestOpenLockedStatic, (ObjFn)treasureChestOpenAnimOnly,
    (ObjFn)treasureChestOpenFalling, (ObjFn)treasureChestOpenLockedStatic, (ObjFn)treasureChestOpenLocked,
};
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern void freeObjectLayer2(TObj *);

/* Handler of a treasure chest: still, falling or carried, and the ways of opening it. */
void updateTreasureChest(TObj *o)
{
    int ok;
    switch (o->b04) {
    case 0:
        o->w9a = 0;
        if (o->animFrame) {
            o->w9a = o->animFrame;
            o->animFrame = 0;
            ok = o->w9a == 1 && DAT_8009cf9d == 2;
            if (!ok) {
                o->b04 = 3;
                break;
            }
        }
        if (DAT_8009c960.w == 0x30009) {
            o->w1e = 10;
            o->d3c = DAT_1f8002e0[0];
        } else {
            if (DAT_8009c960.h.a == 1 && DAT_8009c960.h.b < 2)
                o->w1e = TREASURE_CHEST_TPAGE_A1_EARLY[o->b0c & 0x7f];
            else
                {
                /* debt: register asm; local-alloc otherwise gives the earlier-born index $2 */
                register int i asm("$3");
                i = o->b0c & 0x7f;
                o->w1e = TREASURE_CHEST_TPAGE_BY_AREA_VARIANT[DAT_8009c960.h.a * 4 + i];
            }
            o->d3c = DAT_1f8002d4[0];
        }
        o->b04++;
        o->b0d = 0;
        o->b6a = o->b0f;
        o->d30 = o->h->p.whole;
        o->d34 = o->y.p.whole;
        o->box0 = 0x10;
        o->box1 = 0x20;
        if (o->b0c == 1) {
            o->box2 = 0x11;
            o->box3 = 0x21;
        } else {
            o->box2 = 0xd;
            o->box3 = 0x1d;
        }
        *(signed char *)&o->b0f = -3;
        o->wac = 0;
        if (DAT_8009c960.w == 0x30009)
            o->anim = *TREASURE_CHEST_A3S9_ANIM_SETS[o->b0c & 0x7f];
        else
            o->anim = *TREASURE_CHEST_ANIM_SETS[GAME.h.a * 4 + (o->b0c & 0x7f)];
        FUN_8001fe6c(o);
        DAT_80115d90[o->subtype](o);
        break;
    case 1:
        DAT_80115dac[o->subtype](o);
        break;
    case 2:
        DAT_80115dc8[o->subtype](o);
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
