// FUNC 801290f4 592 X009
// MATCHING 801290f4 592
#include "gvars.h"
#include "player.h"
/* debt: register asm("$6") for the player pointer in pushR (without it gcc swaps a2/a3 with the box1 copy and the shared sh 2(a2) tail is not cross-jumped; score 75). */
#include "TOBJ.H"
typedef struct { void **anims; int a; int b; } AT;
extern AT FLOWER_TEARS_SEEKER_DEFS_ANIMS[];
extern int AnimAdvance(TObj *);
extern void AnimLoadDuration(TObj *);
extern void flowerTearsSeekerPace(TObj *);
extern void flowerTearsSeekerTalk(TObj *);

/* Pushes the player to the left of the character. */
static __inline__ void pushL(short x, short w)
{
    if (x - w < (*(Fix16 **)&PLAYER.obj.h)->p.whole) (*(Fix16 **)&PLAYER.obj.h)->p.whole = x - w;
}

/* Pushes the player to the right of the character. */
static __inline__ void pushR(short w1, short w0, short x)
{
    register Fix16 *p asm("$6") = (*(Fix16 **)&PLAYER.obj.h);
    if (p->p.whole < x + (w1 - w0)) p->p.whole = x + (w1 - w0);
}

/* Runs the character who looks for the flower tears: walks, talks and pushes the player back. */
void stepFlowerTearsSeekerTalk(TObj *o)
{
    if (o->b0c == 0) {
        if ((o->active & 8) && GVARS.playerLanded && (unsigned short)(o->y.p.whole - (*(unsigned short*)&PLAYER.obj.y.p.whole) + 0x80) < 0x100) {
            if (o->animFrame & 1)
                pushL(o->h->p.whole, o->box0);
            else
                pushR(o->box1, o->box0, o->h->p.whole);
        }
        switch (o->step) {
        case 0:
            AnimAdvance(o);
            break;
        case 1:
            switch (o->state) {
            case 0:
                o->animFrame = 1;
                o->anim = FLOWER_TEARS_SEEKER_DEFS_ANIMS[o->subtype].anims[24];
                AnimLoadDuration(o);
                o->velX = -0x100;
                o->velY = 0;
                o->state++;
            case 1:
                AnimAdvance(o);
                o->h->raw += o->velX << 8;
                o->y.raw += o->velY << 8;
                if (o->visible == 0) o->state = 2;
                break;
            case 2:
                o->b04 = 2;
                break;
            }
            break;
        }
    } else {
        switch (o->step) {
        case 0:
            flowerTearsSeekerPace(o);
            break;
        case 1:
            flowerTearsSeekerTalk(o);
            break;
        }
    }
}
