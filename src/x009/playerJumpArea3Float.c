// FUNC 800f28a0 316 X009
// MATCHING 800f28a0 316
#include "TOBJ.H"
extern unsigned short GAME;
extern short GVARS_PLAYER_DRIFT_H, GVARS_PLAYER_DRIFT_Y;
extern TObj *PLAYER_EXT;
extern char PLAYER_FALL_ANIM[];
extern void ObjSetAnimFromTable(TObj *);
extern void AnimJump(TObj *, int);
extern void AnimAdvance(TObj *);
extern void setVelXFromPadLR(TObj *);
extern void adjustVelYFromPadDown(TObj *);
extern void ObjAddVelY7E(TObj *);
extern void playerFloatDirFromPad(TObj *);

/* Moves the player in the rooms of area 3 where the wind carries them, and in a normal fall elsewhere. */
void playerJumpArea3Float(TObj *o)
{
    TObj *p;
    unsigned short *q;
    if (GAME == 3 && GVARS_PLAYER_DRIFT_H != 0) {
        p = PLAYER_EXT;
        q = &p->animFrame;
        p->animTimer = 0x35;
        if (*q != 0x35) {
            p->animTimer = 0x35;
            ObjSetAnimFromTable(o);
            AnimJump(o, 0);
            PLAYER_EXT->animFrame = PLAYER_EXT->animTimer;
        }
    } else {
        o->anim = PLAYER_FALL_ANIM;
        AnimJump(o, 3);
    }
    AnimAdvance(o);
    *(volatile int *)&o->h->raw += GVARS_PLAYER_DRIFT_H * 0x80;
    o->y.raw += GVARS_PLAYER_DRIFT_Y * 0x80;
    setVelXFromPadLR(o);
    o->h->raw += o->velX * 0x100;
    o->timer--;
    if ((short)o->timer <= 0) {
        o->timer = 0;
        adjustVelYFromPadDown(o);
        ObjAddVelY7E(o);
    }
    playerFloatDirFromPad(o);
}
