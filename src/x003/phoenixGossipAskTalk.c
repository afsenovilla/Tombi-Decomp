// FUNC 801301c0 396 X003
// MATCHING 801301c0 396
// VERSION SLPS_01144 x03 8012F3E0 396
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x003 801301C0 (x003/phoenixGossipAskTalk.c): 4 -> 2.
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern void *D_8013A368[];
extern void *D_8013A378[];
extern int showMessageBoxDirect(int, int, void *);
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TObj *o, void *a)
{
    o->anim = a;
    AnimLoadDuration(o);
}

/* Conversation with a character who asks if the player wants to see the Phoenix. */
void phoenixGossipAskTalk(TObj *o)
{
    TObj *p;
    unsigned char *k;

    switch (o->state) {
    case 0:
        o->b68 = 0;
        o->state++;
        break;
    case 1:
        if (o->b68 == 0) break;
        o->state++;
        GVARS.b3f = 1;
        GVARS.b42 = 1;
        PLAYER.obj.b04 = 5;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        o->d90 = showMessageBoxDirect(2, 0xd, &o->a);
        o->wac = 2;
        o->animFrame = o->b68 & 1;
        setAnim(o, D_8013A378[0]);
        break;
    case 2:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->wac = 0;
        o->anim = D_8013A368[0];
        o->state = 0;
        k = &GCD.bd00a;
        if (*k) {
            GVARS.b3f = 0;
            GVARS.b42 = 0;
            PLAYER.obj.b04 = 1;
            PLAYER.obj.step = 0;
            PLAYER.obj.state = 0;
        } else {
            *k = 1;
        }
        break;
    }
}
#else
#include "gcd.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

extern void *D_8013A368[];
extern void *D_8013A378[];
extern int showMessageBoxDirect(int, int, void *);
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);

/* Sets an animation of the object. */
static __inline__ void setAnim(TObj *o, void *a)
{
    o->anim = a;
    AnimLoadDuration(o);
}

/* Conversation with a character who asks if the player wants to see the Phoenix. */
void phoenixGossipAskTalk(TObj *o)
{
    TObj *p;
    unsigned char *k;

    switch (o->state) {
    case 0:
        o->b68 = 0;
        o->state++;
        break;
    case 1:
        if (o->b68 == 0) break;
        o->state++;
        GVARS.b3f = 1;
        GVARS.b42 = 1;
        PLAYER.obj.b04 = 5;
        PLAYER.obj.step = 0;
        PLAYER.obj.state = 0;
        o->d90 = showMessageBoxDirect(2, 0xd, &o->a);
        o->wac = 4;
        o->animFrame = o->b68 & 1;
        setAnim(o, D_8013A378[0]);
        break;
    case 2:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->wac = 0;
        o->anim = D_8013A368[0];
        o->state = 0;
        k = &GCD.bd00a;
        if (*k) {
            GVARS.b3f = 0;
            GVARS.b42 = 0;
            PLAYER.obj.b04 = 1;
            PLAYER.obj.step = 0;
            PLAYER.obj.state = 0;
        } else {
            *k = 1;
        }
        break;
    }
}
#endif
