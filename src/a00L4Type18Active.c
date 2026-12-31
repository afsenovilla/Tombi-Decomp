// FUNC 8011f9e0 1924 X000
// MATCHING 8011f9e0 1924
#include "plx.h"
#include "gvars.h"
#include "TOBJ.H"
#include "player.h"

typedef struct { unsigned char p0[9]; unsigned char b9; } P8011F9E0;

extern P8011F9E0 *PLAYER_EXT;
extern Fix16 *PLAYER_H[];
#define PLAYER_H PLAYER_H[0]
extern void *A00_L4_TYPE18_ANIMS;
extern void *D_8013B150;
extern void *D_8013B154;
extern unsigned char PLAYER_STATE[], PLAYER_SUBSTATE[], PLAYER_STEP[];
#define PLAYER_STATE PLAYER_STATE[0]
#define PLAYER_SUBSTATE PLAYER_SUBSTATE[0]
#define PLAYER_STEP PLAYER_STEP[0]
extern unsigned char D_800A60A1_[];
#define D_800A60A1 D_800A60A1_[0]
extern unsigned char D_8009CEBF;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern short MulNegSinScaled(int, int);
extern void setEventStarted(int, int, int);

#define BOB() \
    o->d88 += 4; \
    o->y.p.whole = o->velX + MulNegSinScaled(o->d88 & 0xff, 4);

/* Step of the area 0 object of layer 4 type 0x18: carries the player sideways to its end point, and starts
 * an event. */
void a00L4Type18Active(TObj *o)
{
    TObj *p;
    unsigned char *k;

    switch (o->state) {
    case 0:
        o->d88 = 0;
        o->anim = A00_L4_TYPE18_ANIMS;
        o->velH = o->h->p.whole - PLAYER_H->p.whole;
        o->velV = 0;
        AnimLoadDuration(o);
        o->state++;
    case 1:
        o->h->p.whole++;
        PLAYER_H->p.whole = o->h->p.whole;
        p = (TObj *)o->d90;
        p->h->p.whole = PLAYER_H->p.whole - 6;
        BOB();
        AnimAdvance(o);
        AnimAdvance(p);
        if (o->h->p.whole >= 0x237) {
            k = &PLAYER_SUBSTATE;
            if (*k != 4) {
                p = (TObj *)o->d90;
                p->anim = D_8013B150;
                AnimLoadDuration(p);
                o->h->p.whole = 0x236;
                p->h->p.whole = o->h->p.whole - 5;
                o->b69 = 0;
                o->timer = 0x20;
                o->state++;
                PLAYER.obj.animFrame = 0;
                PLAYER_EXT->b9 = 0x14;
                PLAYER.obj.b9c = 1;
                PLAYER.obj.velX = 0x130;
                PLAYER_STATE = 6;
                D_800A60A1 = 0;
                PLAYER.obj.wb2 = 0;
                PLAYER.obj.velH = 0;
                PLAYER.obj.velV = 0;
                PLAYER.obj.velY = 0;
                *k = 4;
                PLAYER_STEP = 0;
            }
        }
        break;
    case 2:
        p = (TObj *)o->d90;
        AnimAdvance(o);
        AnimAdvance(p);
        BOB();
        if (D_800A60A1) {
            PLAYER_STATE = 5;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            o->timer = 0x3c;
            o->state = 3;
            o->velX = o->y.p.whole;
        }
        break;
    case 3:
        p = (TObj *)o->d90;
        AnimAdvance(o);
        AnimAdvance(p);
        BOB();
        o->velX++;
        if (--o->timer > 0) {
            if (o->timer == 0x14) {
                p = (TObj *)o->d90;
                p->anim = D_8013B154;
                AnimLoadDuration(p);
            }
        } else {
            p = (TObj *)o->d90;
            p->b0f = 0x1e;
            o->state++;
        }
    case 4:
        p = (TObj *)o->d90;
        AnimAdvance(o);
        AnimAdvance(p);
        BOB();
        if (PLAYER_SUBSTATE == 3) {
            o->timer = 0x3c;
            o->state++;
        }
        break;
    case 5:
        if (--o->timer == 0) {
            p = (TObj *)o->d90;
            p->y.p.whole += 4;
            o->timer = 0x3a;
            o->state++;
        }
        break;
    case 6:
        AnimAdvance((TObj *)o->d90);
        AnimAdvance(o);
        BOB();
        o->velX--;
        if (--o->timer > 0) {
            if (o->timer == 0x28) {
                setEventStarted(8, 0, 0);
                PLAYER_STATE = 5;
                PLAYER_SUBSTATE = 0;
                PLAYER_STEP = 0;
            }
            if (o->timer == 0x14) {
                p = (TObj *)o->d90;
                p->anim = D_8013B150;
                AnimLoadDuration(p);
                *(signed char *)&p->b0f = -10;
            }
        } else {
            (*(TObj **)&PLX.p611c)->b04 = 3;
            o->state++;
        }
        break;
    case 7:
        AnimAdvance((TObj *)o->d90);
        AnimAdvance(o);
        BOB();
        if (D_8009CEBF == 3) {
            o->timer = 0x3c;
            o->state++;
        }
        break;
    case 8:
        AnimAdvance((TObj *)o->d90);
        AnimAdvance(o);
        BOB();
        if (--o->timer == 0) {
            *(volatile unsigned short *)&PLAYER.obj.animFrame ^= 1;
            p = (TObj *)o->d90;
            p->animFrame ^= 1;
            o->state++;
        }
        break;
    case 9:
        AnimAdvance((TObj *)o->d90);
        AnimAdvance(o);
        o->h->p.whole--;
        PLAYER_H->p.whole = o->h->p.whole;
        p = (TObj *)o->d90;
        p->h->p.whole = PLAYER_H->p.whole + 6;
        BOB();
        if (o->h->p.whole < 0x129) {
            PLAYER.obj.animFrame = 1;
            PLAYER_EXT->b9 = 0xe;
            PLAYER.obj.b9c = 1;
            PLAYER.obj.velX = -0x100;
            PLAYER_STATE = 6;
            D_800A60A1 = 0;
            PLAYER.obj.velY = 0;
            PLAYER_SUBSTATE = 4;
            PLAYER_STEP = 0;
            o->timer = 0x40;
            o->state++;
        }
        break;
    case 10:
        p = (TObj *)o->d90;
        AnimAdvance(o);
        AnimAdvance(p);
        BOB();
        o->velX++;
        if (--o->timer > 0) {
            if (o->timer == 0x14) {
                p = (TObj *)o->d90;
                p->anim = D_8013B154;
                AnimLoadDuration(p);
            }
        } else {
            p = (TObj *)o->d90;
            p->b04 = 2;
            o->b04 = 2;
            PLAYER_STATE = 1;
            PLAYER_SUBSTATE = 0;
            PLAYER_STEP = 0;
            GVARS.b3f = 0;
        }
        break;
    }
}
