// FUNC 8002fc98 480 MAIN0
// MATCHING 8002fc98 480
// VERSION SLPS_01144 slps01144 80030D78 440
// VERSION BETA_980203 beta980203 80032550 440
#if defined(VERSION_SLPS_01144)
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern void ObjCullRegister(TObj *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void playerEffect4EStepA(TObj *);
extern void playerEffect4EStepC(TObj *);
extern void playerEffect4EStepD(TObj *);
extern void playerEffect4EStepB(TObj *);
extern int *PLAYER_EFFECT_4E_ANIM_TABLE[];
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_DRAW_DEPTH;
extern unsigned char DAT_8009c990;
extern unsigned short TICK_COUNT;

/* Second dispatcher of the type 0x4E effect, with its closing animation. */
void func_80030D78_slps01144(TObj *o)
{
    char c;
    ObjCullRegister(o);
    switch (o->step) {
    case 0:
        switch (o->subtype) {
        case 0:
            playerEffect4EStepA(o);
            break;
        case 1:
            playerEffect4EStepC(o);
            break;
        case 2:
            playerEffect4EStepD(o);
            break;
        }
        if ((TICK_COUNT & 3) == 0)
            SfxPlay2(3, 12);
        break;
    case 1:
        switch (o->state) {
        case 0:
            o->anim = (void *)PLAYER_EFFECT_4E_ANIM_TABLE[o->subtype * 3][o->b0c];
            AnimLoadDuration(o);
            o->visible = PLAYER_VISIBLE;
            c = PLAYER_DRAW_DEPTH;
            o->b6b = 0x7f;
            o->b0f = c - 1;
            if (DAT_8009c990 == 3)
                o->b6b = 0x40;
            o->state = o->state + 1;
            break;
        case 1:
            if (AnimAdvance(o)) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            }
            if (o->visible == 0) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            }
            break;
        }
        break;
    }
}
#endif
#elif defined(VERSION_BETA_980203)
// Beta version of PAL main0 8002FC98 (playerEffect4EDispatchB.c): SLPS_01144 C of src/playerEffect4EDispatchB.c (func_80030D78, twin score 0.960) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
extern void ObjCullRegister(TObj *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void playerEffect4EStepA(TObj *);
extern void playerEffect4EStepC(TObj *);
extern void playerEffect4EStepD(TObj *);
extern void playerEffect4EStepB(TObj *);
extern int *PLAYER_EFFECT_4E_ANIM_TABLE[];
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_DRAW_DEPTH;
extern unsigned char DAT_8009c990;
extern unsigned short TICK_COUNT;

/* Second dispatcher of the type 0x4E effect, with its closing animation. */
void func_80030D78_slps01144(TObj *o)
{
    char c;
    ObjCullRegister(o);
    switch (o->step) {
    case 0:
        switch (o->subtype) {
        case 0:
            playerEffect4EStepA(o);
            break;
        case 1:
            playerEffect4EStepC(o);
            break;
        case 2:
            playerEffect4EStepD(o);
            break;
        }
        if ((TICK_COUNT & 3) == 0)
            SfxPlay2(3, 12);
        break;
    case 1:
        switch (o->state) {
        case 0:
            o->anim = (void *)PLAYER_EFFECT_4E_ANIM_TABLE[o->subtype * 3][o->b0c];
            AnimLoadDuration(o);
            o->visible = PLAYER_VISIBLE;
            c = PLAYER_DRAW_DEPTH;
            o->b6b = 0x7f;
            o->b0f = c - 1;
            if (DAT_8009c990 == 3)
                o->b6b = 0x40;
            o->state = o->state + 1;
            break;
        case 1:
            if (AnimAdvance(o)) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            }
            if (o->visible == 0) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            }
            break;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern void ObjCullRegister(TObj *);
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void SfxPlay2(int, int);
extern void playerEffect4EStepA(TObj *);
extern void playerEffect4EStepC(TObj *);
extern void playerEffect4EStepD(TObj *);
extern void playerEffect4EStepB(TObj *);
extern int *PLAYER_EFFECT_4E_ANIM_TABLE[];
extern unsigned char PLAYER_VISIBLE;
extern unsigned char PLAYER_DRAW_DEPTH;
extern unsigned char DAT_8009c990;
extern unsigned short TICK_COUNT;

/* Second dispatcher of the type 0x4E effect, with its closing animation. */
void playerEffect4EDispatchB(TObj *o)
{
    char c;
    ObjCullRegister(o);
    switch (o->step) {
    case 0:
        switch (o->subtype) {
        case 0:
            playerEffect4EStepA(o);
            break;
        case 1:
            playerEffect4EStepC(o);
            break;
        case 2:
            playerEffect4EStepD(o);
            break;
        case 9:
            playerEffect4EStepB(o);
            break;
        }
        if (o->subtype != 9 && (TICK_COUNT & 3) == 0)
            SfxPlay2(3, 12);
        break;
    case 1:
        switch (o->state) {
        case 0:
            o->anim = (void *)PLAYER_EFFECT_4E_ANIM_TABLE[o->subtype * 3][o->b0c];
            AnimLoadDuration(o);
            o->visible = PLAYER_VISIBLE;
            c = PLAYER_DRAW_DEPTH;
            o->b6b = 0x7f;
            o->b0f = c - 1;
            if (DAT_8009c990 == 3)
                o->b6b = 0x40;
            o->state = o->state + 1;
            break;
        case 1:
            if (AnimAdvance(o)) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            }
            if (o->visible == 0) {
                o->b04 = 2;
                o->step = 0;
                o->state = 0;
            }
            break;
        }
        break;
    }
}
#endif
