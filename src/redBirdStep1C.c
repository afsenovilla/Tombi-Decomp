// FUNC 801320a8 204 X000
// MATCHING 801320a8 204
// VERSION SLPM_80165 x00 80127D70 204
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 801320A8 (redBirdStep1C.c): notification 1 (PAL 0).
#include "TOBJ.H"
extern void spawnItemNotification(int, int);
extern void AnimLoadDuration(TObj *);
extern void *DAT_8013ad40[];
extern void *DAT_8013ad44[];

/* Sets the collision box of the object. */
static __inline__ void set_box(TObj *o, short a, short b, short c, short d)
{
    o->box0 = a;
    o->box1 = b;
    o->box2 = c;
    o->box3 = d;
}

/* Red bird: bitten by the player, plays the animation of being held. */
void redBirdStep1C(TObj *o)
{
    switch (o->state) {
    case 0: {
        set_box(o, 0x14, 0x28, 0, 0x14);
        *(signed char *)&o->b0f = -7;
        o->b68 = 0;
        o->d8c = 0;
        spawnItemNotification(1, 6);
        o->state++;
        break; }
    case 3:
        o->wac = 4;
        o->anim = DAT_8013ad40[0];
        AnimLoadDuration(o);
        break;
    case 2:
    case 4:
    case 7:
        o->wac = 5;
        o->anim = DAT_8013ad44[0];
        AnimLoadDuration(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern void spawnItemNotification(int, int);
extern void AnimLoadDuration(TObj *);
extern void *DAT_8013ad40[];
extern void *DAT_8013ad44[];

/* Sets the collision box of the object. */
static __inline__ void set_box(TObj *o, short a, short b, short c, short d)
{
    o->box0 = a;
    o->box1 = b;
    o->box2 = c;
    o->box3 = d;
}

/* Red bird: bitten by the player, plays the animation of being held. */
void redBirdStep1C(TObj *o)
{
    switch (o->state) {
    case 0: {
        set_box(o, 0x14, 0x28, 0, 0x14);
        *(signed char *)&o->b0f = -7;
        o->b68 = 0;
        o->d8c = 0;
        spawnItemNotification(0, 6);
        o->state++;
        break; }
    case 3:
        o->wac = 4;
        o->anim = DAT_8013ad40[0];
        AnimLoadDuration(o);
        break;
    case 2:
    case 4:
    case 7:
        o->wac = 5;
        o->anim = DAT_8013ad44[0];
        AnimLoadDuration(o);
        break;
    }
}
#endif
