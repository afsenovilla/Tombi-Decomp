// FUNC 8012f448 1312 X001
// MATCHING 8012f448 1312
// VERSION SLPS_01144 x01 8012DD24 1304
#if defined(VERSION_SLPS_01144)
extern char D_8013AF38[];   /* JP: other contents, the retail table at its JP address */
#define D_8013C94A D_8013AF38
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { unsigned short b0, b1, b2, b3, w1e, wac; int idx; void **anims; } E20;
typedef struct { Fix16 a, y, b; } FV;
extern E20 CHAIN_SEGMENT_ENEMY_DEFS[];
extern int SPR_DATA[];
extern char MOVE_TABLE_2[];
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern int rcos(int);
extern int rsin(int);
extern void spawnItemNotification(int, int);
extern void applyItemEffect(char *, FV *, int, int, int);
extern void applyAnimVelocityX(TObj *, int);
extern void freeObjectLayer2(TObj *);

/* Handler of what sits on the swinging stalks (updateSwingingRope) of room 1:1: a koma pig (subtype 0) or a
 * round fruit that hides an item (subtype 1). Moves with its stalk and falls when it is hit. */
void func_8012DD24(TObj *o)
{
    TObj *p;
    FV v;
    int a, s, t;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->b0d = 0;
        o->box0 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b0;
        o->box1 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b1;
        o->box2 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b2;
        o->box3 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b3;
        o->w1e = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].w1e;
        o->d3c = SPR_DATA[CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].idx];
        o->wac = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].wac;
        o->anim = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].anims[o->wac];
        AnimLoadDuration(o);
        if (o->d94)
            o->active = 3;
        else
            o->active = 1;
        o->b0a = 2;
        o->b68 = 0;
        o->d8c = 0;
        if (o->d90) {
            p = (TObj *)o->d90;
            while (p->d90)
                p = (TObj *)p->d90;
            *(TObj **)&o->wa8 = p;
            o->velX = o->h->p.whole - p->h->p.whole;
            o->velY = o->y.p.whole - p->y.p.whole;
        } else {
            *(TObj **)&o->wa8 = 0;
        }
        break;
    case 1:
        if (GVARS.b42) {
            ObjCullRegister(o);
            break;
        }
        if (ObjCullRegister(o) == 0) break;
        o->b0f = PLAYER.obj.b0f + 1;
        p = *(TObj **)&o->wa8;
        if (p == 0) break;
        if (o->b68) {
            p->b68 = 1;
            o->b68 = 0;
        }
        a = (p->d8c + 0x400) & 0xfff;
        s = (rcos(a) * o->velY) >> 12;
        t = rsin(a) * o->velY;
        o->h->p.whole = s + (p->h->p.whole + o->velX);
        o->y.p.whole = p->y.p.whole + (t >> 12);
        break;
    case 2:
        ObjCullRegister(o);
        switch (o->step) {
        case 0:
            p = (TObj *)o->d90;
            p->active = 1;
            p->d94 = 0;
            o->step = 1;
            o->state = 0;
            if (o->subtype == 0)
                spawnItemNotification(0, 6);
            break;
        case 1:
            if (o->state == 1) {
                o->state++;
                if (o->b6b != 0xff) {
                    v.a.p.whole = o->h->p.whole;
                    v.y.p.whole = o->y.p.whole;
                    v.b.p.whole = o->d->p.whole;
                    applyItemEffect(D_8013C94A + o->b6b * 6, &v, 0, 0, 1);
                }
            }
            break;
        case 2:
            switch (o->state) {
            case 0:
                o->velV = -0x400;
                o->movetab = MOVE_TABLE_2;
                o->animFrame &= 1;
                o->state++;
                break;
            case 1:
                applyAnimVelocityX(o, (unsigned short)(1 - o->animFrame));
                o->velV += 0x40;
                if (o->velV > 0x400)
                    o->velV = 0x400;
                o->y.raw += o->velV << 8;
                break;
            }
            if (o->animFrame & 1)
                o->d8c = (o->d8c + 0x14) & 0xff;
            else
                o->d8c = (o->d8c - 0x14) & 0xff;
            if (!o->visible)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"
typedef struct { unsigned short b0, b1, b2, b3, w1e, wac; int idx; void **anims; } E20;
typedef struct { Fix16 a, y, b; } FV;
extern E20 CHAIN_SEGMENT_ENEMY_DEFS[];
extern int SPR_DATA[];
#if defined(VERSION_SCUS_94236)  /* USA: the PAL pointers are other addresses; the retail table at its USA address */
extern char D_8013BC82[];
#define D_8013C94A D_8013BC82
#elif defined(VERSION_SCES_01331_R0)  /* PAL Rev 0: the PAL pointers are other addresses; the retail table at its Rev 0 address */
extern char D_8013C406[];
#define D_8013C94A D_8013C406
#else
static char D_8013C94A[50] = {
    0, 0, -0x24, -0x1b, 0x13, -0x80, 1, 1, 0, 0x10, 0, 0, 1, 1, 0, 0x10,
    0, 0, 1, 1, 0, 0x11, 0, 0, 1, 1, 0, 0x12, 0, 0, 1, 1,
    0, 0x13, 0, 0, 1, 1, 0, 0x14, 0, 0, 1, 1, 0, 0x15, 0, 0,
    -0x7d,
};
#endif
extern char MOVE_TABLE_2[];
extern void AnimLoadDuration(TObj *);
extern int ObjCullRegister(TObj *);
extern int rcos(int);
extern int rsin(int);
extern void spawnItemNotification(int, int);
extern void applyItemEffect(char *, FV *, int, int, int);
extern void applyAnimVelocityX(TObj *, int);
extern void freeObjectLayer2(TObj *);

/* Handler of what sits on the swinging stalks (updateSwingingRope) of room 1:1: a koma pig (subtype 0) or a
 * round fruit that hides an item (subtype 1). Moves with its stalk and falls when it is hit. */
void updateStalkHanger(TObj *o)
{
    TObj *p;
    FV v;
    int a, s, t;

    switch (o->b04) {
    case 0:
        o->b04++;
        o->b6b = o->animFrame;
        o->animFrame = 0;
        o->b0d = 0;
        o->box0 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b0;
        o->box1 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b1;
        o->box2 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b2;
        o->box3 = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].b3;
        o->w1e = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].w1e;
        o->d3c = SPR_DATA[CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].idx];
        o->wac = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].wac;
        o->anim = CHAIN_SEGMENT_ENEMY_DEFS[o->subtype].anims[o->wac];
        AnimLoadDuration(o);
        if (o->d94)
            o->active = 3;
        else
            o->active = 1;
        o->b0a = 2;
        o->b68 = 0;
        o->d8c = 0;
        if (o->d90) {
            p = (TObj *)o->d90;
            while (p->d90)
                p = (TObj *)p->d90;
            *(TObj **)&o->wa8 = p;
            o->velX = o->h->p.whole - p->h->p.whole;
            o->velY = o->y.p.whole - p->y.p.whole;
        } else {
            *(TObj **)&o->wa8 = 0;
        }
        break;
    case 1:
        if (GVARS.b42) {
            ObjCullRegister(o);
            break;
        }
        if (ObjCullRegister(o) == 0) break;
        o->b0f = PLAYER.obj.b0f + 1;
        p = *(TObj **)&o->wa8;
        if (p == 0) break;
        if (o->b68) {
            p->b68 = 1;
            o->b68 = 0;
        }
        a = (p->d8c + 0x400) & 0xfff;
        s = (rcos(a) * o->velY) >> 12;
        t = rsin(a) * o->velY;
        o->h->p.whole = s + (p->h->p.whole + o->velX);
        o->y.p.whole = p->y.p.whole + (t >> 12);
        break;
    case 2:
        ObjCullRegister(o);
        switch (o->step) {
        case 0:
            p = (TObj *)o->d90;
            p->active = 1;
            p->d94 = 0;
            o->step = 1;
            o->state = 0;
            if (o->subtype == 0)
                spawnItemNotification(0, 6);
            break;
        case 1:
            if (o->state == 1) {
                o->state++;
                if (o->b6b) {
                    v.a.p.whole = o->h->p.whole;
                    v.y.p.whole = o->y.p.whole;
                    v.b.p.whole = o->d->p.whole;
                    applyItemEffect(D_8013C94A + o->b6b * 6, &v, 0, 0, 1);
                }
            }
            break;
        case 2:
            switch (o->state) {
            case 0:
                o->velV = -0x400;
                o->movetab = MOVE_TABLE_2;
                o->animFrame &= 1;
                o->state++;
                break;
            case 1:
                applyAnimVelocityX(o, (unsigned short)(1 - o->animFrame));
                o->velV += 0x40;
                if (o->velV > 0x400)
                    o->velV = 0x400;
                o->y.raw += o->velV << 8;
                break;
            }
            if (o->animFrame & 1)
                o->d8c = (o->d8c + 0x14) & 0xff;
            else
                o->d8c = (o->d8c - 0x14) & 0xff;
            if (!o->visible)
                o->b04 = 3;
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
