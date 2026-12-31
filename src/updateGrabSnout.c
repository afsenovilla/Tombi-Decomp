// FUNC 8002e4b4 528 MAIN0
// MATCHING 8002e4b4 528
// VERSION SLPM_80165 slpm80165 8002E120 524
// VERSION SLPS_01144 slps01144 8002F43C 524
// VERSION SCES_01331_R0 sces01331r0 8002E468 488
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL main0 8002E4B4 (updateGrabSnout.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8002E4B4 (updateGrabSnout.c): inline GetClut, z written to +0x1a directly.
#include "spad.h"
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int x, int y);
extern char GRAB_SNOUT_ANIM[];
extern short PLAYER_H_WHOLE[];
extern unsigned short PLAYER_Y_WHOLE[];
extern unsigned short PLAYER_D_WHOLE[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern short MulNegSin(short a, short b);
extern void ObjFree(TObj *o);

/* Handler of type 0x20: the item notice that flies from the player to its place on the display. */
void updateGrabSnout(TObj *o)
{
    short v;
    switch (o->b04) {
    case 0:
        o->b04++;
        if (0 == 1 || 0 == 2) v = 0xa5;
        else v = 0x35;
        o->w1e = v;
        *(signed char *)&o->b0f = -9;
        o->b0a = 14;
        o->b0d = 0x81;
        o->w08 = ((o->b0c + 0x1f1) << 6) | (0x160 >> 4);
        o->animFrame = 0;
        o->anim = GRAB_SNOUT_ANIM;
        o->d3c = ((int*)&SPAD.i2d8)[0];
        o->d30 = PLAYER_H_WHOLE[0] << 16;
        o->y.p.whole = PLAYER_Y_WHOLE[0];
        o->b.p.whole = PLAYER_D_WHOLE[0];
        o->velV = -0xc00;
        o->timer = 1;
        o->wb4 = 0x80;
        o->wb6 = 0;
        o->wb8 = 100;
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        if (--o->timer == 0) {
            o->timer = 1;
            if (--*(unsigned short *)&o->wb4 == 0) o->b04++;
        }
        o->wb6 = (o->wb6 + 8) & 0xff;
        o->wb8 += 2;
        o->h->raw = o->d30 + (MulNegSin(o->wb6, 0x10) << 16);
        o->y.raw += o->velV << 4;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#elif defined(VERSION_SLPS_01144)
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int x, int y);
extern char GRAB_SNOUT_ANIM[];
extern short PLAYER_H_WHOLE[];
extern unsigned short PLAYER_Y_WHOLE[];
extern unsigned short PLAYER_D_WHOLE[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern short MulNegSin(short a, short b);
extern void ObjFree(TObj *o);

/* Handler of type 0x20: the item notice that flies from the player to its place on the display. */
void func_8002F43C(TObj *o)
{
    short v;
    switch (o->b04) {
    case 0:
        o->b04++;
        if (0 == 1 || 0 == 2) v = 0xa5;
        else v = 0x35;
        o->w1e = v;
        *(signed char *)&o->b0f = -9;
        o->b0a = 14;
        o->b0d = 0x81;
        o->w08 = GetClut(0x160, o->b0c + 0x1f1);
        o->animFrame = 0;
        o->anim = GRAB_SNOUT_ANIM;
        o->d3c = ((int*)&SPAD.i2d8)[0];
        o->d30 = PLAYER_H_WHOLE[0] << 16;
        o->y.p.whole = PLAYER_Y_WHOLE[0];
        o->b.p.whole = PLAYER_D_WHOLE[0];
        o->velV = -0xc00;
        o->timer = 1;
        o->wb4 = 0x80;
        o->wb6 = 0;
        o->wb8 = 100;
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        if (--o->timer == 0) {
            o->timer = 1;
            if (--*(unsigned short *)&o->wb4 == 0) o->b04++;
        }
        o->wb6 = (o->wb6 + 8) & 0xff;
        o->wb8 += 2;
        o->h->raw = o->d30 + (MulNegSin(o->wb6, 0x10) << 16);
        o->y.raw += o->velV << 4;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
#else
#include "spad.h"
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int x, int y);
extern char GRAB_SNOUT_ANIM[];
extern short PLAYER_H_WHOLE[];
extern unsigned short PLAYER_Y_WHOLE[];
extern unsigned short PLAYER_D_WHOLE[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern short MulNegSin(short a, short b);
extern void ObjFree(TObj *o);

/* Handler of type 0x20: the item notice that flies from the player to its place on the display. */
void updateGrabSnout(TObj *o)
{
    short v;
    switch (o->b04) {
    case 0:
        o->b04++;
        if (0 == 1 || 0 == 2) v = 0xa5;
        else v = 0x35;
        o->w1e = v;
        *(signed char *)&o->b0f = -9;
        o->b0a = 14;
        o->b0d = 0x81;
        o->w08 = GetClut(0x160, o->b0c + 0x1f1);
        o->animFrame = 0;
        o->anim = GRAB_SNOUT_ANIM;
        o->d3c = ((int*)&SPAD.i2d8)[0];
        o->d30 = PLAYER_H_WHOLE[0] << 16;
        o->y.p.whole = PLAYER_Y_WHOLE[0];
        o->d->p.whole = PLAYER_D_WHOLE[0];
        o->velV = -0xc00;
        o->timer = 1;
        o->wb4 = 0x80;
        o->wb6 = 0;
        o->wb8 = 100;
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        if (--o->timer == 0) {
            o->timer = 1;
            if (--*(unsigned short *)&o->wb4 == 0) o->b04++;
        }
        o->wb6 = (o->wb6 + 8) & 0xff;
        o->wb8 += 2;
        o->h->raw = o->d30 + (MulNegSin(o->wb6, 0x10) << 16);
        o->y.raw += o->velV << 4;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
#else
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8002E4B4 (updateGrabSnout.c): inline GetClut, z written to +0x1a directly.
#include "spad.h"
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int x, int y);
extern char GRAB_SNOUT_ANIM[];
extern short PLAYER_H_WHOLE[];
extern unsigned short PLAYER_Y_WHOLE[];
extern unsigned short PLAYER_D_WHOLE[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern short MulNegSin(short a, short b);
extern void ObjFree(TObj *o);

/* Handler of type 0x20: the item notice that flies from the player to its place on the display. */
void updateGrabSnout(TObj *o)
{
    short v;
    switch (o->b04) {
    case 0:
        o->b04++;
        if (GetGraphType() == 1 || GetGraphType() == 2) v = 0xa5;
        else v = 0x35;
        o->w1e = v;
        *(signed char *)&o->b0f = -9;
        o->b0a = 14;
        o->b0d = 0x81;
        o->w08 = ((o->b0c + 0x1f1) << 6) | (0x160 >> 4);
        o->animFrame = 0;
        o->anim = GRAB_SNOUT_ANIM;
        o->d3c = ((int*)&SPAD.i2d8)[0];
        o->d30 = PLAYER_H_WHOLE[0] << 16;
        o->y.p.whole = PLAYER_Y_WHOLE[0];
        o->b.p.whole = PLAYER_D_WHOLE[0];
        o->velV = -0xc00;
        o->timer = 1;
        o->wb4 = 0x80;
        o->wb6 = 0;
        o->wb8 = 100;
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        if (--o->timer == 0) {
            o->timer = 1;
            if (--*(unsigned short *)&o->wb4 == 0) o->b04++;
        }
        o->wb6 = (o->wb6 + 8) & 0xff;
        o->wb8 += 2;
        o->h->raw = o->d30 + (MulNegSin(o->wb6, 0x10) << 16);
        o->y.raw += o->velV << 4;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#elif defined(VERSION_SLPS_01144)
// VERSION SLPS_01144 slps01144 8002F43C 524
#if defined(VERSION_SLPS_01144)
#include "spad.h"
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int x, int y);
extern char GRAB_SNOUT_ANIM[];
extern short PLAYER_H_WHOLE[];
extern unsigned short PLAYER_Y_WHOLE[];
extern unsigned short PLAYER_D_WHOLE[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern short MulNegSin(short a, short b);
extern void ObjFree(TObj *o);

/* Handler of type 0x20: the item notice that flies from the player to its place on the display. */
void func_8002F43C(TObj *o)
{
    short v;
    switch (o->b04) {
    case 0:
        o->b04++;
        if (GetGraphType() == 1 || GetGraphType() == 2) v = 0xa5;
        else v = 0x35;
        o->w1e = v;
        *(signed char *)&o->b0f = -9;
        o->b0a = 14;
        o->b0d = 0x81;
        o->w08 = GetClut(0x160, o->b0c + 0x1f1);
        o->animFrame = 0;
        o->anim = GRAB_SNOUT_ANIM;
        o->d3c = ((int*)&SPAD.i2d8)[0];
        o->d30 = PLAYER_H_WHOLE[0] << 16;
        o->y.p.whole = PLAYER_Y_WHOLE[0];
        o->b.p.whole = PLAYER_D_WHOLE[0];
        o->velV = -0xc00;
        o->timer = 1;
        o->wb4 = 0x80;
        o->wb6 = 0;
        o->wb8 = 100;
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        if (--o->timer == 0) {
            o->timer = 1;
            if (--*(unsigned short *)&o->wb4 == 0) o->b04++;
        }
        o->wb6 = (o->wb6 + 8) & 0xff;
        o->wb8 += 2;
        o->h->raw = o->d30 + (MulNegSin(o->wb6, 0x10) << 16);
        o->y.raw += o->velV << 4;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
#else
#include "spad.h"
#include "TOBJ.H"
extern int GetGraphType(void);
extern short GetClut(int x, int y);
extern char GRAB_SNOUT_ANIM[];
extern short PLAYER_H_WHOLE[];
extern unsigned short PLAYER_Y_WHOLE[];
extern unsigned short PLAYER_D_WHOLE[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern short MulNegSin(short a, short b);
extern void ObjFree(TObj *o);

/* Handler of type 0x20: the item notice that flies from the player to its place on the display. */
void updateGrabSnout(TObj *o)
{
    short v;
    switch (o->b04) {
    case 0:
        o->b04++;
        if (GetGraphType() == 1 || GetGraphType() == 2) v = 0xa5;
        else v = 0x35;
        o->w1e = v;
        *(signed char *)&o->b0f = -9;
        o->b0a = 14;
        o->b0d = 0x81;
        o->w08 = GetClut(0x160, o->b0c + 0x1f1);
        o->animFrame = 0;
        o->anim = GRAB_SNOUT_ANIM;
        o->d3c = ((int*)&SPAD.i2d8)[0];
        o->d30 = PLAYER_H_WHOLE[0] << 16;
        o->y.p.whole = PLAYER_Y_WHOLE[0];
        o->d->p.whole = PLAYER_D_WHOLE[0];
        o->velV = -0xc00;
        o->timer = 1;
        o->wb4 = 0x80;
        o->wb6 = 0;
        o->wb8 = 100;
        AnimLoadDuration(o);
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        if (--o->timer == 0) {
            o->timer = 1;
            if (--*(unsigned short *)&o->wb4 == 0) o->b04++;
        }
        o->wb6 = (o->wb6 + 8) & 0xff;
        o->wb8 += 2;
        o->h->raw = o->d30 + (MulNegSin(o->wb6, 0x10) << 16);
        o->y.raw += o->velV << 4;
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
#endif
#endif
