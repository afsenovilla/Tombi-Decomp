// FUNC 8011ba34 660 X003
// MATCHING 8011ba34 660
#include "TOBJ.H"

extern unsigned char PLAYER[], PLAYER_VISIBLE[], PLAYER_STATE[], PLAYER_SUBSTATE[];
extern void *D_8013986C[];
extern short D_8007A1F0[], COS_TABLE[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern void FUN_8001e4f0(int); /* playSFX */
extern void playerLauncherTurnToward(TObj *, int, int);
extern int playerLauncherCheckReach(TObj *);

/* Moves the object by its angle and speed. */
static __inline__ void move(TObj *o)
{
    o->velY = (o->velV * D_8007A1F0[*(unsigned char *)&o->d8c]) >> 12;
    o->velX = (o->velV * COS_TABLE[*(unsigned char *)&o->d8c]) >> 12;
    if (o->animFrame == 0) {
        o->velX = -o->velX;
        o->velY = -o->velY;
    }
    o->h->raw += o->velX << 8;
    o->y.raw += o->velY << 8;
}

/* The launcher lunges at the player and holds them. */
void playerLauncherGrab(TObj *o)
{
    short v;

    switch (o->state) {
    case 0:
        playerLauncherTurnToward(o, 0, 0);
        if (playerLauncherCheckReach(o)) {
            o->state++;
            PLAYER[0] = 5;
            PLAYER_STATE[0] = 5;
            PLAYER_SUBSTATE[0] = 0x40;
            PLAYER_VISIBLE[0] = 0;
            o->wac = 2;
            o->anim = D_8013986C[0];
            AnimLoadDuration(o);
            o->velV = 0xe00;
            move(o);
        }
        break;
    case 1:
        FUN_8001e4f0(0x70);
        o->velV = 0x380;
        o->state++;
    case 2:
        move(o);
        v = o->velV;
        if (v < 0) {
            o->velV = v - 0x50;
            if (o->velV < -0x400) {
                o->velV = -0x400;
                o->state = 0;
                o->step++;
                o->h->p.whole = o->d30;
                o->y.p.whole = o->wb4;
            }
        } else {
            o->velV = v - 0x40;
        }
        AnimAdvance(o);
        break;
    }
}
