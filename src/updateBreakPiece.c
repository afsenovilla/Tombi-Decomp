// FUNC 800eb6ac 580 X000
// MATCHING 800eb6ac 580
// VERSION SLPM_80165 x00 800EA03C 512
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800EB6AC (FUN_800eb6ac.c): no area 9 section 3 animation set.
#include "TOBJ.H"
extern unsigned short GAME;
extern unsigned short BREAK_PIECE_DEFS[];
extern void *MOVE_TABLE_0;
extern void **TREASURE_CHEST_A3S9_ANIM_SETS[];
extern void **TREASURE_CHEST_ANIM_SETS[];
extern unsigned short TICK_COUNT;
extern int UPDATE_OBJECT_INDEX;
extern void FUN_8001fe6c(TObj *);
extern void applyAnimVelocityX(TObj *, int);
extern void FUN_800202b4(TObj *);
extern void FUN_800187e4(TObj *);

/* Handler of a piece of a broken object, which flies off and disappears. */
void FUN_800eb6ac(TObj *o)
{
    unsigned short *p;
    unsigned short *g;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->timer = 0x3c;
        o->movetab = &MOVE_TABLE_0;
        p = &BREAK_PIECE_DEFS[o->subtype * 4];
        o->d8c = 0;
        o->b0d = 0;
        o->animFrame = 0;
        o->w22 = *p++;
        o->b6b = *p++;
        o->anim = TREASURE_CHEST_ANIM_SETS[GAME * 4 + o->b0c][o->b6b];
        o->velV = *p;
        FUN_8001fe6c(o);
        break;
    case 1:
        o->velV += 0x28;
        if (o->velV > 0x400)
            o->velV = 0x400;
        o->y.raw += o->velV << 8;
        if (o->w22 & 1)
            o->d8c = (o->d8c + 8) & 0xff;
        else
            o->d8c = (o->d8c - 8) & 0xff;
        applyAnimVelocityX(o, (unsigned short)o->w22);
        if (o->timer >= 0x1e || ((TICK_COUNT + UPDATE_OBJECT_INDEX) & 1))
            FUN_800202b4(o);
        if (--o->timer == -1)
            o->b04 = 2;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        FUN_800187e4(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern unsigned short GAME;
extern unsigned short BREAK_PIECE_DEFS[];
extern void *MOVE_TABLE_0;
extern void **TREASURE_CHEST_A3S9_ANIM_SETS[];
extern void **TREASURE_CHEST_ANIM_SETS[];
extern unsigned short TICK_COUNT;
extern int UPDATE_OBJECT_INDEX;
extern void FUN_8001fe6c(TObj *);
extern void applyAnimVelocityX(TObj *, int);
extern void FUN_800202b4(TObj *);
extern void FUN_800187e4(TObj *);

/* Handler of a piece of a broken object, which flies off and disappears. */
void updateBreakPiece(TObj *o)
{
    unsigned short *p;
    unsigned short *g;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->timer = 0x3c;
        o->movetab = &MOVE_TABLE_0;
        p = &BREAK_PIECE_DEFS[o->subtype * 4];
        o->d8c = 0;
        o->b0d = 0;
        o->animFrame = 0;
        o->w22 = *p++;
        o->b6b = *p++;
        g = &GAME;
        if (*(int *)g == 0x30009)
            o->anim = TREASURE_CHEST_A3S9_ANIM_SETS[o->b0c][o->b6b];
        else
            o->anim = TREASURE_CHEST_ANIM_SETS[*g * 4 + o->b0c][o->b6b];
        o->velV = *p;
        FUN_8001fe6c(o);
        break;
    case 1:
        o->velV += 0x28;
        if (o->velV > 0x400)
            o->velV = 0x400;
        o->y.raw += o->velV << 8;
        if (o->w22 & 1)
            o->d8c = (o->d8c + 8) & 0xff;
        else
            o->d8c = (o->d8c - 8) & 0xff;
        applyAnimVelocityX(o, (unsigned short)o->w22);
        if (o->timer >= 0x1e || ((TICK_COUNT + UPDATE_OBJECT_INDEX) & 1))
            FUN_800202b4(o);
        if (--o->timer == -1)
            o->b04 = 2;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        FUN_800187e4(o);
        break;
    }
}
#endif
