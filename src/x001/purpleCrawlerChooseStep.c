// FUNC 80128110 448 X001
// MATCHING 80128110 448
#include "spad.h"
#include "TOBJ.H"

extern unsigned short PLAYER_H_WHOLE[];
extern unsigned char PURPLE_CRAWLER_NEXT_STEP_TABLE_B[], PURPLE_CRAWLER_NEXT_STEP_TABLE[];
extern int Rand(void);

/* Checks if the object is outside the area around a point. */
static __inline__ int outside(TObj *o, short *c)
{
    if ((unsigned short)(o->y.p.whole - c[1] + 0xc8) > 0x190) return 2;
    return (unsigned short)(o->h->p.whole - c[0] + 0xf0) > 0x1e0;
}

/* Chooses what the purple crawler does next, by how far the player is. */
void purpleCrawlerChooseStep(TObj *o)
{
    short *c = &o->wb4;
    int r = outside(o, c);
    Fix16 *h;

    if (r) {
        o->w22 = 1;
        h = o->h;
        o->animFrame = h->p.whole > c[0];
        o->step = 1;
        if (r == 2) {
            if (o->y.p.whole > c[1]) o->step = 3;
            else if (c[4] == 1) o->step = 3;
            else o->w22 = 2;
        }
    } else {
        o->w22 = 0;
        o->step = 0;
        h = o->h;
        if ((unsigned short)(PLAYER_H_WHOLE[0] - h->p.whole + 0xf0) < 0x1e1
            && (unsigned short)((*(unsigned short*)((char*)&SPAD.i16c + 2)) - o->y.p.whole + 0xa0) < 0x141) {
            if (o->ba7) o->step = PURPLE_CRAWLER_NEXT_STEP_TABLE_B[Rand() & 0xf];
            else o->step = PURPLE_CRAWLER_NEXT_STEP_TABLE[Rand() & 0xf];
            if (o->step == 0) o->step++;
            o->animFrame = (short)PLAYER_H_WHOLE[0] < o->h->p.whole;
        }
    }
}
