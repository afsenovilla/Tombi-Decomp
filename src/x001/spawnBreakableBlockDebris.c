// FUNC 80118998 296 X001
// MATCHING 80118998 296
#include "TOBJ.H"
extern short COS_TABLE[];
extern short NEG_SIN_TABLE[];
extern TObj *FUN_80018448(void); /* ObjAlloc */

/* Creates the 32 pieces of a broken block. */
void spawnBreakableBlockDebris(short x, short y, int z)
{
    int i;
    TObj *e;
    int w;
    int j;

    for (i = 0; i < 32; i++) {
        e = FUN_80018448();
        if (e) {
            j = i >> 1;
            e->type = 0xe;
            e->active = 1;
            e->h->raw = x << 16;
            e->y.raw = y << 16;
            e->d->raw = z << 16;
            e->timer = 0x40;
            w = (i & 1) << 3;
            e->subtype = 1;
            e->b0c = 0;
            e->w22 = w;
            if (j & 1) e->w22 = w + 8;
            e->d84 = j << 4;
            e->animFrame = 1;
            e->d88 = 0;
            e->h->raw += COS_TABLE[e->d84] << 5;
            e->y.raw += NEG_SIN_TABLE[e->d84] << 5;
        }
    }
}
