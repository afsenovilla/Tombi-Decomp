// FUNC 80129ef8 2024 X009
// MATCHING 80129ef8 2024
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"

typedef struct V { char c[12]; } V;
extern TObj *SCRIPT_OBJECTS;
extern TObj PLAYER;
extern unsigned char PLAYER_STATE[], PLAYER_SUBSTATE[], PLAYER_STEP[];
extern unsigned short PLAYER_ANIM_FRAME[];
extern Fix16 *PLAYER_H;
extern short D_800A60EA[];
extern TObj *showMessageBoxDirect(int, int, V *);
extern void playerSetAnim(TObj *, short, short);
extern void npcSetAnim(TObj *, int, int);
extern void playSFX(int);
extern void SfxPlay2(int, int);
extern void setEventStarted(int, int, int);
extern void setEventComplete(int, int);

/* Conversation with the guard who wants to be an actor and practises faces, and tells where the mayor is. */
void aspiringActorGuardTalk(TObj *o)
{
    TObj *p = SCRIPT_OBJECTS;
    V v;

    switch (o->state) {
    case 0:
        if (((unsigned char*)&GCD.bce54)[0] == 0xff) {
            o->b04 = 3;
        }
        o->state++;
        break;
    case 1:
        if (p->b68 == 0)
            break;
        ((unsigned char*)&GVARS.b3f)[0] = 1;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        PLAYER.b04 = 5;
        PLAYER_SUBSTATE[0] = 0x64;
        PLAYER_STEP[0] = 0;
        p = &PLAYER;
        playerSetAnim(p, 0, 0);
        o->state++;
        if (((unsigned char*)&GCD.bce53)[0] == 1 && ((unsigned char*)&GV2.bb1)[0] == 1) {
            playSFX(0x20);
            playerSetAnim(p, 0x28, 0);
            o->w08 = 0x78;
            o->state = 4;
        }
        if (((unsigned char*)&GCD.bce53)[0] == 0xff) {
            o->state = 6;
            if (((unsigned char*)&GCD.bce54)[0] == 1 && ((unsigned char*)&GV2.bb1)[0] == 2) {
                SfxPlay2(0x25, 0x28);
                playerSetAnim(&PLAYER, 0x29, 0);
                o->w08 = 0x78;
                o->state = 8;
            }
        }
        break;
    case 2:
        v = *(V *)&p->a;
        p->d90 = (int)showMessageBoxDirect(2, 0, &v);
        npcSetAnim(p, 0x20, 0);
        playerSetAnim(&PLAYER, 0, 0);
        o->state++;
        break;
    case 3: {
        TObj *q = (TObj *)p->d90;

        if (q->b04 != 2)
            break;
        q->b04 = 3;
        o->w08 = 1;
        if (((unsigned char*)&GCD.bce53)[0] == 0) {
            o->w08 = 0xfa;
            setEventStarted(0xaf, 0, 0);
        }
        o->state = 0x14;
        if (((unsigned char*)&GV2.bb1)[0] == 1) {
            playSFX(0x20);
            playerSetAnim(&PLAYER, 0x28, 0);
            o->w08 = 0xc8;
            o->state = 0x12;
        }
        npcSetAnim(p, 0x14, 0);
        break;
    }
    case 4:
        if (--o->w08 > 0)
            break;
        playerSetAnim(&PLAYER, 0, 0);
        v = *(V *)&p->a;
        p->d90 = (int)showMessageBoxDirect(2, 1, &v);
        npcSetAnim(p, 0x20, 0);
        o->state++;
        break;
    case 5: {
        TObj *q = (TObj *)p->d90;

        if (q->b04 != 2)
            break;
        q->b04 = 3;
        setEventComplete(0xaf, 0);
        o->w08 = 0x12c;
        o->state = 0x14;
        npcSetAnim(p, 0x14, 0);
        break;
    }
    case 6:
        v = *(V *)&p->a;
        p->d90 = (int)showMessageBoxDirect(2, 2, &v);
        npcSetAnim(p, 0x20, 0);
        o->state++;
        break;
    case 7: {
        TObj *q = (TObj *)p->d90;

        if (q->b04 != 2)
            break;
        q->b04 = 3;
        o->w08 = 1;
        if (((unsigned char*)&GCD.bce54)[0] == 0) {
            o->w08 = 0xfa;
            setEventStarted(0xb0, 0, 0);
        }
        o->state = 0x14;
        if (((unsigned char*)&GV2.bb1)[0] == 2) {
            SfxPlay2(0x25, 0x28);
            playerSetAnim(&PLAYER, 0x29, 0);
            o->w08 = 0xc8;
            o->state = 0x13;
        }
        npcSetAnim(p, 0x14, 0);
        break;
    }
    case 8:
        if (--o->w08 > 0)
            break;
        playerSetAnim(&PLAYER, 0, 0);
        v = *(V *)&p->a;
        p->d90 = (int)showMessageBoxDirect(2, 3, &v);
        o->state++;
        npcSetAnim(p, 0x20, 0);
        break;
    case 9: {
        TObj *q = (TObj *)p->d90;

        if (q->b04 != 2)
            break;
        q->b04 = 3;
        setEventComplete(0xb0, 0);
        o->w08 = 0x78;
        o->state++;
        npcSetAnim(p, 0x14, 0);
        break;
    }
    case 10:
        if (--o->w08 > 0)
            break;
        p->active = 2;
        p->step = 1;
        p->state = 0;
        o->w08 = 0x50;
        o->state++;
        break;
    case 11:
        if (--o->w08 > 0)
            break;
        v = *(V *)&p->a;
        p->d90 = (int)showMessageBoxDirect(2, 4, &v);
        p->animFrame = 0;
        p->step = 0;
        p->state = 0;
        npcSetAnim(p, 0x20, 0);
        o->state++;
        break;
    case 12: {
        TObj *q = (TObj *)p->d90;

        if (q->b04 != 2)
            break;
        q->b04 = 3;
        o->w08 = 0xc8;
        p->step = 1;
        p->state = 0;
        o->state++;
        break;
    }
    case 13:
        if (--o->w08 <= 0) {
            o->w08 = 1;
            o->state = 0x14;
        }
        break;
    case 18:
        if (--o->w08 > 0)
            break;
        playerSetAnim(&PLAYER, 0, 0);
        o->w08 = 100;
        o->state = 4;
        break;
    case 19:
        if (--o->w08 > 0)
            break;
        playerSetAnim(&PLAYER, 0, 0);
        o->w08 = 100;
        o->state = 8;
        break;
    case 20:
        if (--o->w08 > 0)
            break;
        ((unsigned char*)&GVARS.b3f)[0] = 0;
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        D_800A60EA[0] = 0;
        PLAYER_STATE[0] = 1;
        PLAYER_SUBSTATE[0] = 0;
        PLAYER_STEP[0] = 0;
        p->b68 = 0;
        o->b04 = 1;
        o->step = 0;
        o->state = 0;
        break;
    case 21:
        PLAYER_ANIM_FRAME[0] = p->h->p.whole < PLAYER_H->p.whole;
        if (p->visible == 0) {
            PLAYER_STATE[0] = 1;
            ((unsigned char*)&GVARS.b3f)[0] = 0;
            ((unsigned char*)&GVARS.b42)[0] = 0;
            ((unsigned char*)&GVARS.b3e)[0] = 0;
            D_800A60EA[0] = 0;
            PLAYER_SUBSTATE[0] = 0;
            PLAYER_STEP[0] = 0;
            p->b04 = 3;
            o->b04 = 3;
        }
        break;
    }
}
