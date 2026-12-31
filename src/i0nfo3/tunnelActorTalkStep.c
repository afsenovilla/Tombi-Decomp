// FUNC 800ed7a8 888 I0NFO3
// MATCHING 800ed7a8 888
#include "TOBJ.H"
#include "raw7.h"
typedef struct { short s[6]; } Pos6;
extern void AnimJump(TObj *o, int n);
extern void AnimAdvance(TObj *o);
extern void increaseMaxHealth(TObj *o);
extern int showMessageBoxDirect(int a, int b, Pos6 *p);
extern void printInfoMessage(int a, int b);
extern void setEventStarted(int e, int a, int b);
extern void setEventComplete(int a, int b);
extern short tunnelActorOpenDialogue(TObj *o);
extern unsigned char D_8009C942[];
extern unsigned char SCRIPT_FLAGS[];
extern unsigned char D_8009CE36;
extern unsigned char D_8009CFEC[];
extern unsigned char PLAYER_STATE[];
extern unsigned char PLAYER_SUBSTATE[];
extern unsigned char PLAYER_STEP[];
extern unsigned short PLAYER_ANIM_FRAME[];
extern unsigned char D_800A60E4[];
extern void **TUNNEL_ACTOR_ANIMS[][3];

/* The character turns to the player, talks and starts or completes its event; one of them raises the
 * maximum vitality. */
void tunnelActorTalkStep(TObj *o)
{
    Pos6 pos;
    short f;
    TObj *p;
    pos = *(Pos6 *)&o->a;
    switch (o->state) {
    case 0:
        PLAYER_STATE[0] = 1;
        PLAYER_SUBSTATE[0] = 2;
        PLAYER_STEP[0] = 0;
        D_800A60E4[0] = 3;
        PLAYER_ANIM_FRAME[0] |= 8;
        o->wb0 = o->animFrame;
        f = o->b69 + 3;
        o->animFrame = o->b69 - 1;
        o->anim = TUNNEL_ACTOR_ANIMS[o->subtype][0][f];
        AnimJump(o, 0);
        S16(o, 0xD2) = f;
        o->b68 = 2;
        o->state++;
        if (tunnelActorOpenDialogue(o) == 0) {
            o->b04 = 1;
            o->step = 0;
            o->state = 0;
        }
        break;
    case 1:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 == 2) {
            p->b04 = 3;
            goto done;
        }
        break;
    case 2:
        AnimAdvance(o);
        if (((TObj *)o->d90)->b04 == 2) {
            ((TObj *)o->d90)->b04 = 3;
            if (SCRIPT_FLAGS[o->wac] == 0) {
                setEventStarted(o->wac, 0, 0);
                o->timer = 0xC8;
            } else {
                o->timer = 2;
            }
            o->state++;
        }
        break;
    case 3:
        if (--o->timer <= 0) {
        done:
            D_8009C942[0] = 0;
            D_800A60E4[0] = 0;
            PLAYER_STATE[0] = 1;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
            o->b68 = 0;
            o->b6a = 0;
            o->step = 0;
            o->state = 0;
            o->animFrame = o->wb0;
        }
        break;
    case 4:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 == 2) {
            p->b04 = 3;
            if (D_8009CE36 != 0xFF) {
                setEventComplete(0x92, 0);
                o->timer = 0xC8;
            } else {
                o->timer = 2;
            }
            o->state = 3;
        }
        break;
    case 5:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 == 2) {
            p->b04 = 3;
            o->timer = 4;
            if (D_8009CFEC[0] == 0) {
                D_8009CFEC[0] = 1;
                increaseMaxHealth(p);
                printInfoMessage(0x15, 3);
                o->timer = 0x3C;
            }
            o->state++;
        }
        break;
    case 6:
        if (--o->timer <= 0) {
            o->d90 = showMessageBoxDirect(5, 3, &pos);
            o->state++;
        }
        break;
    case 7:
        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 == 2) {
            p->b04 = 3;
            o->timer = 4;
            o->state = 3;
        }
        break;
    }
}
