// FUNC 800f1308 368 X011
// MATCHING 800f1308 368
#include "TOBJ.H"
extern unsigned char TALK_POSE;
extern TObj *PLAYER_EXT;
extern int FUN_8005bdec(void); /* rand */
extern void FUN_800efc04(TObj *o); /* ObjSetAnimFromTable */
extern void FUN_8001fe94(TObj *o, int a); /* AnimJump */
extern int FUN_8001fec0(TObj *o); /* AnimAdvance */

#define SETANIM(o, n)                                     \
    {                                                     \
        TObj *p = PLAYER_EXT;                           \
        p->animTimer = n;                                 \
        if (p->animFrame != n) {                          \
            p->animTimer = n;                             \
            FUN_800efc04(o);                              \
            FUN_8001fe94(o, 0);                           \
            PLAYER_EXT->animFrame = PLAYER_EXT->animTimer; \
        }                                                 \
    }

/* Plays the player's animation for the current talking pose. */
void playerAnimateTalkPose(TObj *o)
{
    switch (TALK_POSE) {
    case 1:
        if ((FUN_8005bdec() & 0x3f) == 0)
            SETANIM(o, 0x4c);
        if (FUN_8001fec0(o) != 0)
            PLAYER_EXT->animFrame = 0xff;
        break;
    case 2:
        SETANIM(o, 0x4d);
        FUN_8001fec0(o);
        break;
    case 3:
        SETANIM(o, 0x4e);
        FUN_8001fec0(o);
        break;
    case 4:
        SETANIM(o, 0x4f);
        FUN_8001fec0(o);
        break;
    case 5:
        SETANIM(o, 0x4b);
        FUN_8001fec0(o);
        break;
    }
}
