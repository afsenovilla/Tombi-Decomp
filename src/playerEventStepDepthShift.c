// FUNC 80108168 464 X000
// MATCHING 80108168 464
// VERSION SLPS_01144 x00 80107E44 464
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
extern TObj *PLAYER_EXT;
extern int GAME[];
extern unsigned char GAME_DISABLE_SELECT_MENU, GVARS_PLAYER_LANDED;
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void AnimAdvance(TObj *);

/* Event step of the player: walks towards or away from the screen to another path. */
void playerEventStepDepthShift(TObj *o)
{
    unsigned char t;
    unsigned short u;
    switch (o->state) {
    case 0:
        B(PLAYER_EXT, 8) = o->active;
//PS
        u = o->animFrame;
        o->velX = 0x5a;
        o->active = 2;
        o->d8c = 0;
        o->velY = 0;
        o->b9c = 0;
        o->b9d = 0;
        o->b9e = 0;
        o->b9f = 0;
        B(o, 0xad) = 0;
        o->b69 = 0;
        *(signed char *)((char*)o+0xf) = -20;
        B(o, 0xa2) = 2;
        o->animFrame = u & 1;
        PlayerSetAnimIfChanged(o, 0x2b);
        o->state++;
    case 1:
        AnimAdvance(o);
        if (GAME_DISABLE_SELECT_MENU == 0)
            o->state++;
        break;
    case 2:
        AnimAdvance(o);
        o->d->p.whole += 5;
        o->velX -= 5;
        if (GAME[0] == 0x40001) {
            o->y.raw += -0x28000;
            if (o->y.p.whole < -0x20f)
                o->y.p.whole = -0x20f;
        }
        if (o->velX == 0) {
            *(signed char *)&o->b0f = -8;
            t = B(PLAYER_EXT, 8);
            o->b9c = 0;
            o->active = t;
            o->wb2 = 0;
            o->velX = 0;
            o->velY = 0;
            PLAYER_EXT->timer = 0;
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            o->timer = 0;
            GVARS_PLAYER_LANDED = 1;
        }
        break;
    }
}
#else
#include "TOBJ.H"
#define B(o, k) (*(unsigned char *)((char *)(o) + (k)))
extern TObj *PLAYER_EXT;
extern int GAME[];
extern unsigned char GAME_DISABLE_SELECT_MENU, GVARS_PLAYER_LANDED;
extern void PlayerSetAnimIfChanged(TObj *, int);
extern void AnimAdvance(TObj *);

/* Event step of the player: walks towards or away from the screen to another path. */
void playerEventStepDepthShift(TObj *o)
{
    unsigned char t;
    unsigned short u;
    switch (o->state) {
    case 0:
        B(PLAYER_EXT, 8) = o->active;
//PS
        u = o->animFrame;
        o->velX = 0x5a;
        o->active = 2;
        o->d8c = 0;
        o->velY = 0;
        o->b9c = 0;
        o->b9d = 0;
        o->b9e = 0;
        o->b9f = 0;
        B(o, 0xad) = 0;
        o->b69 = 0;
        *(signed char *)((char*)o+0xf) = -20;
        B(o, 0xa2) = 2;
        o->animFrame = u & 1;
        PlayerSetAnimIfChanged(o, 0x2b);
        o->state++;
    case 1:
        AnimAdvance(o);
        if (GAME_DISABLE_SELECT_MENU == 0)
            o->state++;
        break;
    case 2:
        AnimAdvance(o);
        o->d->p.whole += 5;
        o->velX -= 5;
        if (GAME[0] == 0x40001) {
            o->y.raw += -0x60000;
            if (o->y.p.whole < -0x20f)
                o->y.p.whole = -0x20f;
        }
        if (o->velX == 0) {
            *(signed char *)&o->b0f = -8;
            t = B(PLAYER_EXT, 8);
            o->b9c = 0;
            o->active = t;
            o->wb2 = 0;
            o->velX = 0;
            o->velY = 0;
            PLAYER_EXT->timer = 0;
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
            o->substep = 0;
            o->timer = 0;
            GVARS_PLAYER_LANDED = 1;
        }
        break;
    }
}
#endif
