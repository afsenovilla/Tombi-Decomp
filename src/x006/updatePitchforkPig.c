// FUNC 8011ed24 640 X006
// MATCHING 8011ed24 640
#include "spad.h"
#include "TOBJ.H"
extern char MOVE_TABLE_2[];
extern void *PITCHFORK_PIG_ANIMS[];
extern void *D_80122FBC;
extern char D_8012302C[];
extern char D_8012303C[];
extern char D_80123070[];
extern char D_80123084[];
extern char D_801230A8[];
extern char D_801230CC[];
extern char D_801230F0[];
extern char D_80123118[];
extern char D_80123134[];
static void *D_80122FC4[9] = {
    D_8012302C, D_8012303C, D_80123070, D_80123084,
    D_801230A8, D_801230CC, D_801230F0, D_80123118,
    D_80123134,
};
extern void FUN_8001fe6c(TObj *); /* AnimLoadDuration */
extern int FUN_8001fec0(TObj *); /* AnimAdvance */
extern void applyAnimVelocityX(TObj *, unsigned short);
extern void freeObjectLayer2(TObj *);
extern void cullObjectWideWindow(TObj *);

/* Sets the collision box of the object. */
static __inline__ void setbox(TObj *o, short a, short b, short c, short d)
{
    o->box0 = a;
    o->box1 = b;
    o->box2 = c;
    o->box3 = d;
}

/* Handler of a pig with a pitchfork that walks, attacks and faints. */
void updatePitchforkPig(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->b04++;
        o->w1e = 3;
        *(signed char *)&o->b0f = -0x10;
        o->b0a = 2;
        o->b0d = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        setbox(o, 0x10, 0x20, 0x10, 0x20);
        o->d3c = ((int*)&SPAD.i2d0)[0];
        o->anim = PITCHFORK_PIG_ANIMS[o->b0c];
        FUN_8001fe6c(o);
        break;
    case 1:
        cullObjectWideWindow(o);
        FUN_8001fec0(o);
        break;
    case 2:
        cullObjectWideWindow(o);
        switch (o->step) {
        case 0:
            o->b0b = 1;
            o->b0f = 4;
            o->active = 2;
            o->velV = -0x400;
            o->movetab = MOVE_TABLE_2;
            o->step++;
            o->anim = D_80122FC4[0];
            FUN_8001fe6c(o);
            break;
        case 1:
            if (o->velV > 0) {
                o->anim = D_80122FBC;
                FUN_8001fe6c(o);
                o->step++;
            }
        case 2:
            FUN_8001fec0(o);
            applyAnimVelocityX(o, 1 - o->animFrame);
            o->velV += 0x40;
            if (o->velV > 0x400)
                o->velV = 0x400;
            o->y.raw += o->velV << 8;
            if (!o->visible)
                o->b04++;
            break;
        }
        if (o->animFrame & 1)
            o->d8c = (o->d8c + 0x14) & 0xff;
        else
            o->d8c = (o->d8c - 0x14) & 0xff;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
