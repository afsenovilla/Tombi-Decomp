// FUNC 800f1308 368 X008
// MATCHING 800f1308 368
#include "TOBJ.H"
extern unsigned char TALK_POSE;
extern TObj *PLAYER_EXT;
extern int rand(void);
extern void ObjSetAnimFromTable(TObj *o);
extern void AnimJump(TObj *o, int a);
extern int AnimAdvance(TObj *o);

#define SETANIM(o, n)                                     \
    {                                                     \
        TObj *p = PLAYER_EXT;                           \
        p->animTimer = n;                                 \
        if (p->animFrame != n) {                          \
            p->animTimer = n;                             \
            ObjSetAnimFromTable(o);                              \
            AnimJump(o, 0);                           \
            PLAYER_EXT->animFrame = PLAYER_EXT->animTimer; \
        }                                                 \
    }

/* Plays the player's animation for the current talking pose. */
void playerAnimateTalkPose(TObj *o)
{
    switch (TALK_POSE) {
    case 1:
        if ((rand() & 0x3f) == 0)
            SETANIM(o, 0x4c);
        if (AnimAdvance(o) != 0)
            PLAYER_EXT->animFrame = 0xff;
        break;
    case 2:
        SETANIM(o, 0x4d);
        AnimAdvance(o);
        break;
    case 3:
        SETANIM(o, 0x4e);
        AnimAdvance(o);
        break;
    case 4:
        SETANIM(o, 0x4f);
        AnimAdvance(o);
        break;
    case 5:
        SETANIM(o, 0x4b);
        AnimAdvance(o);
        break;
    }
}
