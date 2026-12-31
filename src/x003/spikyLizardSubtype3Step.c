// FUNC 8012724c 576 X003
// MATCHING 8012724c 576
// VERSION SLPS_01144 x03 801260B0 576
// VERSION SCUS_94236 x03 8012659C 576
#include "camera.h"
#if defined(VERSION_SLPS_01144) || defined(VERSION_SCUS_94236)
// Japanese version of PAL x003 8012724C (x003/spikyLizardSubtype3Step.c): 160 -> 152.
#include "spad.h"
#include "TOBJ.H"

extern char D_80077D3C[];
extern unsigned char SPIKY_LIZARD_ANIM_BOXES[];
extern void *D_80139510;
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern void playSFX(int);
extern void applyFrameVelocityX(TObj *);
extern short probeWallAt(TObj *, short, short, short);
extern short isObjectPastReferenceX(TObj *);

/* Start of the fourth kind of spiky lizard: rolls towards one side with its sound. */
void spikyLizardSubtype3Step(TObj *o)
{
    unsigned char *b;

    switch (o->state) {
    case 0:
        o->b9c = 1;
        o->movetab = D_80077D3C;
        o->wac = 4;
        o->animFrame = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->state++;
        o->anim = D_80139510;
        b = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
        o->box0 = *b++;
        o->box1 = *b++;
        o->box2 = *b++;
        o->box3 = *b++;
        AnimLoadDuration(o);
    case 1:
        AnimAdvance(o);
        if (o->visible && ((SPAD.s1f8 + SPAD.i198) & 0x1f) == 0) playSFX(0x76);
        applyFrameVelocityX(o);
        if (probeWallAt(o, o->h->p.whole + 0x18, o->y.p.whole, 0)) {
            o->b9c = 2;
            o->state++;
        }
        break;
    case 2:
        if (o->visible && ((SPAD.s1f8 + SPAD.i198) & 0x1f) == 0) playSFX(0x76);
        AnimAdvance(o);
        o->y.p.whole++;
        probeWallAt(o, o->h->p.whole + 0x18, o->y.p.whole, 0);
        if (o->y.p.whole > CAMERA_SCROLL.maxY + 0x98) o->b04 = 3;
        break;
    }
    if (isObjectPastReferenceX(o) == 1 && o->visible == 0) o->b04 = 3;
}
#else
#include "spad.h"
#include "TOBJ.H"

extern char D_80077D3C[];
extern unsigned char SPIKY_LIZARD_ANIM_BOXES[];
extern void *D_80139510;
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern void playSFX(int);
extern void applyFrameVelocityX(TObj *);
extern short probeWallAt(TObj *, short, short, short);
extern short isObjectPastReferenceX(TObj *);

/* Start of the fourth kind of spiky lizard: rolls towards one side with its sound. */
void spikyLizardSubtype3Step(TObj *o)
{
    unsigned char *b;

    switch (o->state) {
    case 0:
        o->b9c = 1;
        o->movetab = D_80077D3C;
        o->wac = 4;
        o->animFrame = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->d8c = 0;
        o->state++;
        o->anim = D_80139510;
        b = &SPIKY_LIZARD_ANIM_BOXES[o->wac * 4];
        o->box0 = *b++;
        o->box1 = *b++;
        o->box2 = *b++;
        o->box3 = *b++;
        AnimLoadDuration(o);
    case 1:
        AnimAdvance(o);
        if (o->visible && ((SPAD.s1f8 + SPAD.i198) & 0x1f) == 0) playSFX(0x76);
        applyFrameVelocityX(o);
        if (probeWallAt(o, o->h->p.whole + 0x18, o->y.p.whole, 0)) {
            o->b9c = 2;
            o->state++;
        }
        break;
    case 2:
        if (o->visible && ((SPAD.s1f8 + SPAD.i198) & 0x1f) == 0) playSFX(0x76);
        AnimAdvance(o);
        o->y.p.whole++;
        probeWallAt(o, o->h->p.whole + 0x18, o->y.p.whole, 0);
        if (o->y.p.whole > CAMERA_SCROLL.maxY + 0xa0) o->b04 = 3;
        break;
    }
    if (isObjectPastReferenceX(o) == 1 && o->visible == 0) o->b04 = 3;
}
#endif
