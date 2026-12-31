// FUNC 80130314 988 X000
// MATCHING 80130314 988
#include "gcd.h"
#include "TOBJ.H"
typedef struct { char pad[4]; unsigned char b4; } E;
extern E *BAIT_OBJECT[];
extern void *BITING_PLANT_ANIMS;
extern void spawnA00L5Type0CObject(Fix16 *);

/* One part of the biting plant eating the bait: swallows it with three swings. */
void bitingPlantEatBaitStep(TObj *o)
{
    Fix16 v[3];
    short d;
    switch (o->state) {
    case 0:
        switch (o->subtype) {
        case 0:
            o->d88 = 0;
            GCD.bd07b = 1;
            break;
        case 1:
            o->d88 = 0;
            BAIT_OBJECT[0]->b4 = 3;
            break;
        case 2:
            o->d88 = 0;
            break;
        }
        o->velH = 0x400;
        o->b6b = 0;
        o->b6a = 0;
        o->b69 = 0;
        o->timer = 1 - *((unsigned char *)o + 0x6b);
        o->w22 = 0;
        o->state++;
        o->velY = 0;
        o->velX = 0x40;
        break;
    case 1:
        o->velH = d = o->velH - o->velX;
        if (o->timer) {
            o->velY -= d;
        } else {
            o->velY += d;
        }
        o->d8c = ((o->velY >> 8) + o->d88) & 0xff;
        if (o->velH <= 0) {
            o->velH = 0;
            o->state++;
            if (o->timer != 0) o->w22++;
        }
        if (o->w22 >= 3) o->state = 3;
        break;
    case 2:
        o->velH = d = o->velH + o->velX;
        if (o->timer) {
            o->velY += d;
        } else {
            o->velY -= d;
        }
        o->d8c = ((o->velY >> 8) + o->d88) & 0xff;
        if (o->velH >= 0x400) {
            o->velH = 0x400;
            o->state--;
            o->timer = 1 - o->timer;
            if (o->timer == 0) o->w22++;
        }
        if (o->w22 >= 3) o->state = 3;
        break;
    case 3:
        switch (o->subtype) {
        case 0:
            o->anim = BITING_PLANT_ANIMS;
            o->d8c = 0;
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
    case 4:
        o->y.p.whole += 2;
        if (o->y.p.whole < o->d34 - 8) break;
        o->y.raw = (o->d34 - 8) << 16;
        o->timer = 0x14;
        o->state++;
        if (o->subtype == 1) {
            v[0].p.whole = o->h->p.whole;
            v[1].p.whole = o->y.p.whole - 0x10;
            v[2].p.whole = o->d->p.whole;
            spawnA00L5Type0CObject(v);
        }
        break;
    case 5:
        switch (o->subtype) {
        case 0:
            if (--o->timer == -1) o->b04 = 3;
            break;
        case 1:
            o->d8c = (o->d8c + 4) & 0xff;
            if (--o->timer == -1) o->b04 = 3;
            break;
        case 2:
            o->d8c = (o->d8c - 4) & 0xff;
            if (--o->timer == -1) o->b04 = 3;
            break;
        }
        break;
    }
}
