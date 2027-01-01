// FUNC 80124e88 960 X004
// MATCHING 80124e88 960
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

extern unsigned char PLAYER_ANIM_FRAME[]; /* byte view of (*(short*)&PLAYER.obj.animFrame) (debt) */
extern void *BITING_PLANT_ANIMS;

/* The biting plant closes its jaws on the player and carries them. */
void bitingPlantBiteCarry(TObj *o)
{
    unsigned char *k;

    switch (o->state) {
    case 0:
        switch (o->subtype) {
        case 0:
            o->d88 = 0;
            break;
        case 1:
            o->d88 = 0x10;
            (*(Fix16 **)&PLAYER.obj.h)->p.whole = o->h->p.whole;
            PLAYER.obj.y.p.whole = o->y.p.whole - 10;
            goto bf;
        case 2:
            o->d88 = -0x10;
        bf:
            o->b0f = PLAYER.obj.b0f + *(unsigned char *)&o->w7a;
            break;
        default:
            o->b6a = 0;
            goto L58;
        }
        o->b6a = 0;
    L58:
        o->b69 = 0;
        o->b6b = PLAYER_ANIM_FRAME[0] & 1;
        o->velH = 0x400;
        o->velX = 0x40;
        o->state++;
        o->w22 = 0;
        o->velY = 0;
        o->timer = 1 - o->b6b;
        break;
    case 1:
        o->velH -= o->velX;
        if (o->timer) o->velY -= o->velH;
        else o->velY += o->velH;
        o->d8c = ((o->velY >> 8) + o->d88) & 0xff;
        ((int*)&PLAYER.obj.d8c)[0] = o->d8c;
        if (o->velH > 0) goto check;
        o->velH = 0;
        o->state++;
        if (o->timer == 0) goto check;
        o->w22++;
        goto check;
    case 2:
        o->velH += o->velX;
        if (o->timer) o->velY += o->velH;
        else o->velY -= o->velH;
        o->d8c = ((o->velY >> 8) + o->d88) & 0xff;
        ((int*)&PLAYER.obj.d8c)[0] = o->d8c;
        if (o->velH < 0x400) goto check;
        o->velH = 0x400;
        o->state--;
        o->timer = 1 - o->timer;
        if (o->timer) goto check;
        o->w22++;
    check:
        if (o->w22 >= 3) o->state = 3;
        break;
    case 3:
        if (GAME.playerHealth == 0) {
            k = &PLAYER.obj.state;
            o->state = 6;
            *k = *k + 1;
            break;
        }
        if (o->subtype == 1) {
            { unsigned char *q = &PLAYER.obj.state; *q = *q + 1; }
            (*(short*)&PLAYER.obj.animFrame) = 1 - o->b6b;
        }
        o->state++;
        break;
    case 4:
        switch (o->subtype) {
        case 0:
            o->d8c = 0;
            o->anim = BITING_PLANT_ANIMS;
            o->b0a = 2;
            break;
        case 1:
            o->d8c = 0;
            o->b6a = 0;
            o->box2 = 0x20;
            o->box3 = 0x20;
            break;
        case 2:
            o->d8c = 0;
            break;
        }
        o->state++;
        break;
    case 5:
        o->y.p.whole += 2;
        if (o->y.p.whole >= o->d34) {
            o->y.raw = o->d34 << 16;
            o->step = 0;
            o->state = 0;
            if (o->subtype != 2) o->active = 1;
        }
        o->b0f = o->w7a;
        break;
    case 6:
        break;
    }
}
