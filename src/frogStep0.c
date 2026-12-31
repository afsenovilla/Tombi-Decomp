// FUNC 80133254 544 X000
// MATCHING 80133254 544
// VERSION SLPS_01144 x00 80131EF4 536
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern unsigned short GAME_SELECTED_SECTION;
extern unsigned short PLAYER_ANIM_FRAME;
extern void *FROG_ANIMS;
extern void *DAT_8013b184[];
extern void *DAT_8013b188[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern short TileCollideAt(TObj *, int, int);

/* First step of the frog: falls to the ground and starts moving. */
void func_80131EF4(TObj *o)
{
    short f;
    switch (o->state) {
    case 0:
        o->box0 = 8;
        o->box1 = 0x10;
        o->box2 = 8;
        o->box3 = 0x10;
        o->active = 2;
        {
            short x = o->h->p.whole;
            o->velY = -0x400;
            o->velX = x;
        }
        o->anim = DAT_8013b184[0];
        AnimLoadDuration(o);
        {
            unsigned short c = GAME_SELECTED_SECTION;
            unsigned char s = o->state;
            o->b68 = c;
            o->state = s + 1;
        }
    case 1:
        AnimAdvance(o);
        f = ((unsigned short *)o->anim)[2];
        o->animFrame = f;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (o->velY > 0)
            o->state = 2;
        break;
    case 2:
        AnimAdvance(o);
        f = ((unsigned short *)o->anim)[2];
        o->animFrame = f;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 0x20))) {
            o->animFrame = PLAYER_ANIM_FRAME ^ 1;
            o->anim = DAT_8013b188[0];
            AnimLoadDuration(o);
            o->state = 3;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 0x10))) {
            o->active = 1;
            o->state = 4;
        }
        break;
    case 4:
        if (AnimAdvance(o)) {
            o->anim = FROG_ANIMS;
            AnimLoadDuration(o);
            o->step = 1;
            o->state = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
extern unsigned short GAME_SELECTED_SECTION;
extern unsigned short PLAYER_ANIM_FRAME;
extern void *FROG_ANIMS;
extern void *DAT_8013b184[];
extern void *DAT_8013b188[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern short TileCollideAt(TObj *, int, int);

/* First step of the frog: falls to the ground and starts moving. */
void frogStep0(TObj *o)
{
    short f;
    switch (o->state) {
    case 0:
        o->box0 = 8;
        o->box1 = 0x10;
        o->box2 = 8;
        o->box3 = 0x10;
        o->active = 2;
        {
            short x = o->h->p.whole;
            o->velY = -0x400;
            o->velX = x;
        }
        o->anim = DAT_8013b184[0];
        AnimLoadDuration(o);
        {
            unsigned short c = GAME_SELECTED_SECTION;
            unsigned char s = o->state;
            o->w78 = 1;
            o->b68 = c;
            o->state = s + 1;
        }
    case 1:
        AnimAdvance(o);
        f = ((unsigned short *)o->anim)[2];
        o->animFrame = f;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (o->velY > 0)
            o->state = 2;
        break;
    case 2:
        AnimAdvance(o);
        f = ((unsigned short *)o->anim)[2];
        o->animFrame = f;
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 0x20))) {
            o->animFrame = PLAYER_ANIM_FRAME ^ 1;
            o->anim = DAT_8013b188[0];
            AnimLoadDuration(o);
            o->state = 3;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->y.raw += o->velY << 8;
        o->velY += 0x20;
        if (TileCollideAt(o, o->h->p.whole, (short)(o->y.p.whole + 0x10))) {
            o->active = 1;
            o->state = 4;
        }
        break;
    case 4:
        if (AnimAdvance(o)) {
            o->anim = FROG_ANIMS;
            AnimLoadDuration(o);
            o->step = 1;
            o->state = 0;
        }
        break;
    }
}
#endif
