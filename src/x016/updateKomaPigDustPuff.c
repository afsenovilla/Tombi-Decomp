// FUNC 800eb0c8 468 X016
// MATCHING 800eb0c8 468
#include "TOBJ.H"
extern int DAT_1f8002d0;
extern unsigned short GAME;
extern unsigned char KOMA_PIG_DUST_PUFF_VARIANT_BY_AREA[], KOMA_PIG_DUST_PUFF_VARIANT_B_BY_AREA[];
extern void **KOMA_PIG_DUST_PUFF_ANIMS_BY_AREA[];
extern char MOVE_TABLE_0[];
extern void playSFX(int);
extern void AnimLoadDuration(TObj *);
extern void ObjFree(TObj *);
extern int AnimAdvance(TObj *);
extern void applyAnimVelocityX(TObj *, unsigned short);
extern int ObjCullRegister(TObj *);

/* Handler of the dust that the Koma pig raises. */
void updateKomaPigDustPuff(TObj *o)
{
    int a, v;
    switch (o->b04) {
    case 0:
        o->b04 = o->b04 + 1;
        v = DAT_1f8002d0;
        o->w1e = 1;
        *(signed char *)&o->b0f = -30;
        o->b0a = 0;
        o->movetab = MOVE_TABLE_0;
        o->d3c = v;
        if (o->subtype == 0) {
            a = 0x10;
            o->b0c = KOMA_PIG_DUST_PUFF_VARIANT_BY_AREA[GAME];
            o->timer = 0x5a;
        } else {
            a = 0x27;
            o->b0c = KOMA_PIG_DUST_PUFF_VARIANT_B_BY_AREA[GAME];
        }
        playSFX(a);
        o->anim = KOMA_PIG_DUST_PUFF_ANIMS_BY_AREA[GAME][o->b0c];
        AnimLoadDuration(o);
        break;
    case 1:
        if (o->subtype == 0) {
            if (AnimAdvance(o) != 0)
                o->b04 = 3;
            applyAnimVelocityX(o, 1 - o->animFrame);
            o->timer = o->timer - 1;
            if (o->timer == -1)
                o->b04 = 3;
        } else {
            if (AnimAdvance(o) != 0)
                o->b04 = 3;
        }
        if (ObjCullRegister(o) == 0)
            o->b04 = 3;
        break;
    case 2:
        o->b04 = o->b04 + 1;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
