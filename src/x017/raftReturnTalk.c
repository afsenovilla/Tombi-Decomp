// FUNC 80118110 544 X017
// MATCHING 80118110 544
#include "spad.h"
#include "TOBJ.H"
typedef struct { char c[12]; } B12;
typedef struct { void **p; int x, y; } AT3;
extern TObj PLAYER;
extern unsigned char DAT_8009c942;
extern unsigned char GAME_PLAYER_MODE;
extern AT3 RAFT_RETURN_NPC_DEFS_ANIMS[];
extern TObj *showMessageBoxDirect(int, int, B12 *);
extern void AnimJump(TObj *, int);
extern void AnimAdvance(TObj *);

/* Conversation with the character who offers the raft back to the Haunted Mansion. */
void raftReturnTalk(TObj *o)
{
    B12 v;

    switch (o->state) {
    case 0:
        if (o->b68 == 0)
            break;
        v = *(B12 *)&o->a;
        DAT_8009c942 = 1;
        GAME_PLAYER_MODE = 2;
        PLAYER.b04 = 5;
        PLAYER.step = 0;
        PLAYER.state = 0;
        o->anim = RAFT_RETURN_NPC_DEFS_ANIMS[o->subtype].p[2];
        AnimJump(o, 0);
        o->wbc = o->animFrame;
        o->animFrame = o->b68 & 1;
        switch (o->subtype) {
        case 0:
            o->d90 = (int)showMessageBoxDirect(2, 0x23, &v);
            break;
        case 1:
            o->d90 = (int)showMessageBoxDirect(2, 0x27, &v);
            break;
        }
        o->state = 1;
        break;
    case 1:
        AnimAdvance(o);
        if (((TObj *)o->d90)->b04 == 2) {
            ((TObj *)o->d90)->b04 = 3;
            o->state = 9;
        }
        break;
    case 9:
        SPAD.s1c6 = 0;
        DAT_8009c942 = 0;
        PLAYER.wb2 = 0;
        o->anim = RAFT_RETURN_NPC_DEFS_ANIMS[o->subtype].p[0];
        AnimJump(o, 0);
        o->animFrame = o->wbc;
        PLAYER.b04 = 1;
        PLAYER.step = 0;
        PLAYER.state = 0;
        o->b68 = 0;
        o->step = 1;
        o->state = 0;
        break;
    }
}
