// FUNC 801129d0 528 X006
// MATCHING 801129d0 528
#include "TOBJ.H"
extern unsigned short GAME[];
extern unsigned short DAT_8009c960b;
extern int DAT_8009c960_w[];
extern unsigned char DAT_8009d0aa;
extern unsigned char DAT_8009d0c8;
extern unsigned char DAT_8009c93b;
extern void **TREASURE_CHEST_A3S9_ANIM_SETS[];
extern void **TREASURE_CHEST_ANIM_SETS[];
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern short FUN_80040278(TObj *, short, short); /* TileCollideAt */
extern void FUN_800202b4(TObj *); /* ObjCullRegister */

#define SETANIM(o) \
    o->wac = 1; \
    if (DAT_8009c960_w[0] == 0x30009) o->anim = TREASURE_CHEST_A3S9_ANIM_SETS[o->b0c & 0x7f][1]; \
    else o->anim = TREASURE_CHEST_ANIM_SETS[DAT_8009c960b * 4 + (o->b0c & 0x7f)][1]; \
    FUN_8001fe6c(o);

/* The treasure chest cannot be opened until something happens in its room. */
void treasureChestWaitForFlag(TObj *o)
{
    switch (o->step) {
    case 0:
        o->active = 4;
        o->y.p.whole += 4;
        if (GAME[0] == 0 && DAT_8009d0aa != 0) {
            SETANIM(o)
        }
        if ((GAME[0] == 4 || GAME[0] == 0xc) && DAT_8009d0c8 != 0) {
            SETANIM(o)
        }
        if (FUN_80040278(o, o->h->p.whole, o->y.p.whole + 0x10)) o->step++;
    case 1:
        if (DAT_8009c93b) {
            o->b04 = 2;
            o->step = 0;
        }
        FUN_800202b4(o);
        break;
    }
}
