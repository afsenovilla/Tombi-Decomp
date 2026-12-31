// FUNC 801346c8 1468 X003
// MATCHING 801346c8 1468
#include "gcd.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct { short v[6]; } V6;
typedef struct { void **p; int a, b; } T12;
extern T12 HIDING_SON_DEFS_ANIMS[];
extern TObj PLAYER;
#define P PLAYER
extern unsigned char D_8009D13E;
extern signed char GAME_PLAYER_MODE[];
extern unsigned char PLAYER_STATE, PLAYER_SUBSTATE;
extern short D_800A60EA[];
extern short DRAW_FROZEN;
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int showMessageBoxDirect(int, int, V6 *);
extern short FUN_80040278(TObj *, int, int); /* TileCollideAt */
extern void FUN_80026c50(int, int, int); /* addItemToInventory */
extern void setEventComplete(int, int);

/* Conversation with the son who plays hide-and-seek, to whom the player takes a food basket from his
 * father. */
void hidingSonTalk(TObj *o)
{
    V6 v;
    unsigned char s;

    switch (o->state) {
    case 0:
        s = GCD.bcdab;
        if (s != 1) break;
        if (P.d->p.whole != 0x5a) break;
        if ((unsigned short)(P.h->p.whole - 0xc58) >= 0x14) break;
        if ((unsigned short)(P.y.p.whole + 0x6f4) >= 0xa) break;
        if (PLAYER_STATE != 5) break;
        if (PLAYER_SUBSTATE != 0xb) break;
        v = *(V6 *)&o->a;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&GVARS.b3e)[0] = 1;
        GAME_PLAYER_MODE[0] = 2;
        ((unsigned char*)&GCD.bcfcd)[0] = 1;
        o->wbc = o->animFrame;
        o->animFrame = 1;
        o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[1];
        AnimLoadDuration(o);
        if (GCD.bce3b == s) {
            o->d90 = showMessageBoxDirect(5, 0, &v);
            o->state = 10;
        } else {
            o->d90 = showMessageBoxDirect(5, 0, &v);
            o->state = 1;
        }
        break;
    case 1:
        AnimAdvance(o);
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
        AnimLoadDuration(o);
        o->velX = -0x180;
        o->velY = -0x400;
        o->state++;
        break;
        }
    case 2:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x40;
        if (o->velY > 0) o->state++;
        if (!o->visible) o->state = 9;
        break;
    case 3:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x40;
        if (FUN_80040278(o, o->h->p.whole, o->y.p.whole)) {
            o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
            AnimLoadDuration(o);
            o->velX = -0x180;
            o->velY = -0x400;
            o->state = 2;
        }
        if (!o->visible) o->state = 9;
        break;
    case 9:
        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((unsigned char*)&GVARS.b3e)[0] = 0;
        D_800A60EA[0] = 0;
        o->animFrame = o->wbc;
        { unsigned char *c = &GCD.bcfca; *c = *c + 1; }
        DRAW_FROZEN = 0;
        o->b68 = 0;
        o->step = 0;
        o->state = 0;
        break;
    case 10:
        AnimAdvance(o);
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        if (D_8009D13E == 0) {
            o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
            AnimLoadDuration(o);
            v = *(V6 *)&o->a;
            o->d90 = showMessageBoxDirect(5, 2, &v);
            o->state = 11;
        } else {
            o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
            AnimLoadDuration(o);
            v = *(V6 *)&o->a;
            o->d90 = showMessageBoxDirect(5, 1, &v);
            o->state = 12;
        }
        break;
        }
    case 11:
        AnimAdvance(o);
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        o->state = 14;
        break;
        }
    case 12:
        AnimAdvance(o);
        {
        TObj *p = (TObj *)o->d90;
        if (p->b04 != 2) break;
        p->b04 = 3;
        FUN_80026c50(0x37, 1, 1);
        FUN_80026c50(0x37, 1, 1);
        o->state = 14;
        break;
        }
    case 14:
        o->timer = 200;
        setEventComplete(0x97, 0);
        o->state++;
        break;
    case 15:
        if (--o->timer <= 0) o->state = 1;
        break;
    }
}
