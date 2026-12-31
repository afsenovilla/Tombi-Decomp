// FUNC 8003edb0 628 MAIN0
// MATCHING 8003edb0 628
// VERSION SLPM_80165 slpm80165 8003C14C 644
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8003EDB0 (updateL5Type0AItem.c): handler index from a 20-byte item table.
#include "TOBJ.H"
typedef struct { unsigned short a, b; } VP;
extern VP L5_TYPE0A_ITEM_VEL_TABLE[];
extern unsigned char REWARD_HANDLER_BY_SUBTYPE[];
extern void (*REWARD_HANDLERS[])(TObj *);
extern void initItemObject(TObj *);
extern int ObjCullRegister(TObj *);
extern short TileCollideAt(TObj *, int, int);
extern void ObjApplyVelocity(TObj *);
extern int AnimAdvance(TObj *);
extern void freeObjectLayer5(TObj *);

/* Handler of layer 5 type 0xA: an item that can start with a jump and falls to the ground. */
void updateL5Type0AItem(TObj *o)
{
    char pad;
    switch (o->b04) {
    case 0:
        initItemObject(o);
        o->active = 4;
        if (o->velV != 0) {
            o->wb4 = 1;
        } else {
            o->wb4 = 0;
        }
        o->timer = 30;
        o->b04++;
        break;
    case 1:
        if (!ObjCullRegister(o)) break;
        if (o->timer != 0 && --o->timer == 0) {
            o->active = 1;
        }
        if (o->b68 & 1) {
            o->b68 = 0;
            o->wb4 = 1;
            o->velH = L5_TYPE0A_ITEM_VEL_TABLE[o->animFrame].a;
            o->velV = L5_TYPE0A_ITEM_VEL_TABLE[o->animFrame].b;
        } else if (o->b69 & 1) {
            o->b69 = 0;
            if (o->velV <= 0x100) {
                o->wb4 = 0;
                o->active = 2;
            } else {
                o->velV = -o->velV / 4;
            }
        } else if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 8))) {
            o->active = 2;
            if (o->velV <= 0x100) {
                o->wb4 = 0;
                o->active = 2;
            } else {
                o->velV = -o->velV / 4;
            }
        }
        if (*(unsigned short *)&o->wb4) {
            ObjApplyVelocity(o);
            if (o->velV < 0x800) {
                o->velV += 0x20;
            }
            if (o->y.p.whole - ((short *)&o->d34)[1] >= -7) {
                o->wb4 = 0;
                o->velV = 0;
            }
        }
        AnimAdvance(o);
        break;
    case 2:
        REWARD_HANDLERS[REWARD_HANDLER_BY_SUBTYPE[o->subtype * 20]](o);
        break;
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#else
#include "TOBJ.H"
typedef struct { unsigned short a, b; } VP;
extern VP L5_TYPE0A_ITEM_VEL_TABLE[];
extern unsigned char REWARD_HANDLER_BY_SUBTYPE[];
extern void (*REWARD_HANDLERS[])(TObj *);
extern void initItemObject(TObj *);
extern int ObjCullRegister(TObj *);
extern short TileCollideAt(TObj *, int, int);
extern void ObjApplyVelocity(TObj *);
extern int AnimAdvance(TObj *);
extern void freeObjectLayer5(TObj *);

/* Handler of layer 5 type 0xA: an item that can start with a jump and falls to the ground. */
void updateL5Type0AItem(TObj *o)
{
    char pad;
    switch (o->b04) {
    case 0:
        initItemObject(o);
        o->active = 4;
        if (o->velV != 0) {
            o->wb4 = 1;
        } else {
            o->wb4 = 0;
        }
        o->timer = 30;
        o->b04++;
        break;
    case 1:
        if (!ObjCullRegister(o)) break;
        if (o->timer != 0 && --o->timer == 0) {
            o->active = 1;
        }
        if (o->b68 & 1) {
            o->b68 = 0;
            o->wb4 = 1;
            o->velH = L5_TYPE0A_ITEM_VEL_TABLE[o->animFrame].a;
            o->velV = L5_TYPE0A_ITEM_VEL_TABLE[o->animFrame].b;
        } else if (o->b69 & 1) {
            o->b69 = 0;
            if (o->velV <= 0x100) {
                o->wb4 = 0;
                o->active = 2;
            } else {
                o->velV = -o->velV / 4;
            }
        } else if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 8))) {
            o->active = 2;
            if (o->velV <= 0x100) {
                o->wb4 = 0;
                o->active = 2;
            } else {
                o->velV = -o->velV / 4;
            }
        }
        if (*(unsigned short *)&o->wb4) {
            ObjApplyVelocity(o);
            if (o->velV < 0x800) {
                o->velV += 0x20;
            }
            if (o->y.p.whole - ((short *)&o->d34)[1] >= -7) {
                o->wb4 = 0;
                o->velV = 0;
            }
        }
        AnimAdvance(o);
        break;
    case 2:
        REWARD_HANDLERS[REWARD_HANDLER_BY_SUBTYPE[o->subtype]](o);
        break;
    case 3:
        freeObjectLayer5(o);
        break;
    }
}
#endif
