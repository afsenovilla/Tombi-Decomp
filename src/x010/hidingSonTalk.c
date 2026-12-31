// FUNC 8012d8e4 1352 X010
// MATCHING 8012d8e4 1352
#include "gcd.h"
#include "gv2.h"
#include "gvars.h"
#include "player.h"
#include "TOBJ.H"

typedef struct V { char c[12]; } V;
typedef struct { void **p; int pad[2]; } E12;
extern E12 HIDING_SON_DEFS_ANIMS[];
extern unsigned char D_8009D13E;
extern short DRAW_FROZEN;
extern TObj *showMessageBoxDirect(int, int, V *);
extern void AnimLoadDuration(TObj *);
extern void AnimAdvance(TObj *);
extern short TileCollideAt(TObj *, int, int);
extern void addItemToInventory(int, int, int);
extern void setEventComplete(int, int);

/* Conversation with the son who plays hide-and-seek, to whom the player takes a food basket from his
 * father. */
void hidingSonTalk(TObj *o)
{
    V v;

    switch (o->state) {
    case 0:
        if (o->b68 == 0)
            break;
        v = *(V *)&o->a;
        ((unsigned char*)&GV2.bb0)[0] = 2;
        ((unsigned char*)&GVARS.b42)[0] = 1;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 5;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        ((unsigned char*)&GCD.bcfcc)[0] = 1;
        o->wbc = o->animFrame;
        o->animFrame = o->b68 & 1;
        o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[1];
        AnimLoadDuration(o);
        if (GCD.bce3b == 1) {
            o->d90 = (int)showMessageBoxDirect(3, 0, &v);
            o->state = 10;
        } else {
            o->d90 = (int)showMessageBoxDirect(3, 0, &v);
            o->state = 1;
        }
        break;
    case 1: {
        TObj *p;

        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
        AnimLoadDuration(o);
        o->animFrame = 1;
        o->velX = -0x180;
        o->velY = -0x600;
        o->state++;
        break;
    }
    case 2:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x40;
        if (o->velY > 0) {
            o->state++;
        }
        break;
    case 3:
        AnimAdvance(o);
        o->h->raw += o->velX << 8;
        o->y.raw += o->velY << 8;
        o->velY += 0x40;
        if (TileCollideAt(o, o->h->p.whole, o->y.p.whole)) {
            o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
            AnimLoadDuration(o);
            o->velX = -0x180;
            o->velY = -0x600;
            o->state = 2;
        }
        if (o->visible == 0) {
            o->state = 9;
        }
        break;
    case 9: {
        unsigned char *c;

        ((unsigned char*)&GVARS.b42)[0] = 0;
        ((short*)&PLAYER.obj.wb2)[0] = 0;
        DRAW_FROZEN = 0;
        c = &GCD.bcfca;
        o->animFrame = o->wbc;
        ((unsigned char*)&PLAYER.obj.b04)[0] = 1;
        ((unsigned char*)&PLAYER.obj.step)[0] = 0;
        ((unsigned char*)&PLAYER.obj.state)[0] = 0;
        *c = *c + 1;
        o->b68 = 0;
        o->b04 = 3;
        o->step = 0;
        o->state = 0;
        break;
    }
    case 10: {
        TObj *p;

        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        if (D_8009D13E == 0) {
            o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
            AnimLoadDuration(o);
            v = *(V *)&o->a;
            o->d90 = (int)showMessageBoxDirect(3, 2, &v);
            o->state = 0xb;
        } else {
            o->anim = HIDING_SON_DEFS_ANIMS[o->subtype].p[0];
            AnimLoadDuration(o);
            v = *(V *)&o->a;
            o->d90 = (int)showMessageBoxDirect(3, 1, &v);
            o->state = 0xc;
        }
        break;
    }
    case 11: {
        TObj *p;

        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        o->state = 0xe;
        break;
    }
    case 12: {
        TObj *p;

        AnimAdvance(o);
        p = (TObj *)o->d90;
        if (p->b04 != 2)
            break;
        p->b04 = 3;
        addItemToInventory(0x37, 1, 1);
        addItemToInventory(0x37, 1, 1);
        o->state = 0xe;
        break;
    }
    case 14:
        o->timer = 200;
        setEventComplete(0x97, 0);
        o->state++;
        break;
    case 15:
        if (--o->timer <= 0) {
            o->state = 1;
        }
        break;
    }
}
