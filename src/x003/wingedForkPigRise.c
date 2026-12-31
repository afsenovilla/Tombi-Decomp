// FUNC 8012d914 340 X003
// MATCHING 8012d914 340
#include "TOBJ.H"

extern short NEG_SIN_TABLE[];
static short D_80135E40[16] = {
    0x78, 0x3c, 0x78, 0xb4, 0xb4, 0, 0x78, 0x3c,
    0xb4, 0x78, 0xb4, 0x78, 0x78, 0x3c, 0x78, 0xb4,
};
extern void *D_8013A708;
extern int AnimAdvance(TObj *);
extern void FUN_8001f8e4(TObj *); /* ObjSetFacingToPlayer */
extern int FUN_8001f9e0(void); /* Rand */
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */

/* The winged pig appears after a wait, rising. */
void wingedForkPigRise(TObj *o)
{
    switch (o->state) {
    case 0:
        if (--o->timer != -1)
            return;
        o->active = 3;
        o->timer = 0x78;
        o->wac = 0x1c;
        o->state++;
        break;
    case 1:
        o->ba7 += 2;
        o->y.raw += (short)(NEG_SIN_TABLE[o->ba7] << 2);
        AnimAdvance(o);
        if (--o->timer != -1)
            return;
        o->active = 1;
        o->state = 0;
        o->step++;
        FUN_8001f8e4(o);
        o->timer = D_80135E40[FUN_8001f9e0() & 0xf];
        if (o->timer == 0)
            o->wb4 = 0;
        else
            o->wb4 = 1;
        o->wac = 0x1c;
        break;
    default:
        return;
    }
    o->anim = D_8013A708;
    FUN_8001fe6c(o);
}
