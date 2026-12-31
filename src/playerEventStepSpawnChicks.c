// FUNC 801231f4 336 X000
// MATCHING 801231f4 336
// VERSION SLPS_01144 x00 80121F7C 336
// VERSION SLPM_80165 x00 80103ACC 396
// VERSION BETA_980203 x00 80126A1C 336
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 801231F4 (playerEventStepSpawnChicks.c): 189 -> 239.
#include "tobj.h"
extern void f1(TObj *), f3(TObj *, int), f4(int, int, int), f5(int, int);

/* Event step of the player: plays an animation in which three chicks appear. */
void playerEventStepSpawnChicks(TObj *o)
{
    switch (o->state) {
    case 0:
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb6 = 0;
        f3(o, 0x22);
        o->state++;
    case 1:
        f1(o);
        if (*(unsigned short *)o->anim == 0xef) {
            f4(o->a.p.whole, o->y.p.whole, o->b.p.whole);
            f4((short)(o->a.p.whole + 1), (short)(o->y.p.whole - 2), o->b.p.whole);
            f4((short)(o->a.p.whole - 2), (short)(o->y.p.whole + 2), o->b.p.whole);
            f4((short)(o->a.p.whole + 2), o->y.p.whole, o->b.p.whole);
            f5(0, 4);
            o->state++;
        }
        break;
    case 2:
        f1(o);
        break;
    }
}
#elif defined(VERSION_SLPM_80165)
// Demo version of PAL x000 801231F4 (playerEventStepSpawnChicks.c): player animation change inline (PAL calls
// PlayerSetAnimIfChanged); frame id 0xf8 (PAL 0xbd).
#include "tobj.h"
extern TObj *D_8009C330_anim;
extern void func_800EDA04(TObj *);
extern void AnimLoadDuration(TObj *);
#define f3(o, n) {                                                   \
    TObj *p_ = D_8009C330_anim;                                       \
    p_->animTimer = (n);                                              \
    if (p_->animFrame != (n)) {                                       \
        func_800EDA04((TObj *)(o));                                   \
        AnimLoadDuration((TObj *)(o));                                   \
        D_8009C330_anim->animFrame = D_8009C330_anim->animTimer;      \
    }                                                                 \
}
extern void f1(TObj *), f4(int, int, int), f5(int, int);

/* Event step of the player: plays an animation in which three chicks appear. */
void playerEventStepSpawnChicks(TObj *o)
{
    switch (o->state) {
    case 0:
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb6 = 0;
        f3(o, 0x22);
        o->state++;
    case 1:
        f1(o);
        if (*(unsigned short *)o->anim == 0xf8) {
            f4(o->a.p.whole, o->y.p.whole, o->b.p.whole);
            f4((short)(o->a.p.whole + 1), (short)(o->y.p.whole - 2), o->b.p.whole);
            f4((short)(o->a.p.whole - 2), (short)(o->y.p.whole + 2), o->b.p.whole);
            f4((short)(o->a.p.whole + 2), o->y.p.whole, o->b.p.whole);
            f5(0, 4);
            o->state++;
        }
        break;
    case 2:
        f1(o);
        break;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 801231F4 (playerEventStepSpawnChicks.c): SLPS_01144 branch of src/playerEventStepSpawnChicks.c [-O2 -G0] (tools/demo_sweep.py)
// Japanese version of PAL x000 801231F4 (playerEventStepSpawnChicks.c): 189 -> 239.
#include "tobj.h"
extern void f1(TObj *), f3(TObj *, int), f4(int, int, int), f5(int, int);

/* Event step of the player: plays an animation in which three chicks appear. */
void playerEventStepSpawnChicks(TObj *o)
{
    switch (o->state) {
    case 0:
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb6 = 0;
        f3(o, 0x22);
        o->state++;
    case 1:
        f1(o);
        if (*(unsigned short *)o->anim == 0xef) {
            f4(o->a.p.whole, o->y.p.whole, o->b.p.whole);
            f4((short)(o->a.p.whole + 1), (short)(o->y.p.whole - 2), o->b.p.whole);
            f4((short)(o->a.p.whole - 2), (short)(o->y.p.whole + 2), o->b.p.whole);
            f4((short)(o->a.p.whole + 2), o->y.p.whole, o->b.p.whole);
            f5(0, 4);
            o->state++;
        }
        break;
    case 2:
        f1(o);
        break;
    }
}
#else
#include "tobj.h"
extern void f1(TObj *), f3(TObj *, int), f4(int, int, int), f5(int, int);

/* Event step of the player: plays an animation in which three chicks appear. */
void playerEventStepSpawnChicks(TObj *o)
{
    switch (o->state) {
    case 0:
        o->d8c = 0;
        o->velX = 0;
        o->velY = 0;
        o->wb6 = 0;
        f3(o, 0x22);
        o->state++;
    case 1:
        f1(o);
        if (*(unsigned short *)o->anim == 0xbd) {
            f4(o->a.p.whole, o->y.p.whole, o->b.p.whole);
            f4((short)(o->a.p.whole + 1), (short)(o->y.p.whole - 2), o->b.p.whole);
            f4((short)(o->a.p.whole - 2), (short)(o->y.p.whole + 2), o->b.p.whole);
            f4((short)(o->a.p.whole + 2), o->y.p.whole, o->b.p.whole);
            f5(0, 4);
            o->state++;
        }
        break;
    case 2:
        f1(o);
        break;
    }
}
#endif
