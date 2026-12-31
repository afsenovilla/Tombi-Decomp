// FUNC 80104cd8 240 X010
// MATCHING 80104cd8 240
#include "TOBJ.H"
typedef struct { char p00[0x16]; short s16; char p18[0x2e - 0x18]; unsigned short s2e; char p30[0x40 - 0x30]; short *p40; char p44[0x70 - 0x44]; unsigned short s70; char p72[0x8c - 0x72]; unsigned int d8c; } PL;
extern PL *BITTEN_OBJECT;
extern int FUN_8001fddc(int a, int b); /* MulCos */
extern int FUN_8001fdac(int a, int b); /* MulNegSinScaled */

/* Places the bitten object around the player by the angle of the current animation frame. */
void playerPlaceBittenObject(TObj *o)
{
    int u = *(unsigned short *)((char *)o->anim + 4);
    int t;
    short r;
    PL *pl;
    o->d88 = u;
    if (o->animFrame & 1) {
        o->d88 = ((0x40 < u && 0xbf < u) ? 0x180 : 0x80) - u;
    }
    BITTEN_OBJECT->s2e = o->animFrame & 1;
    r = FUN_8001fddc((unsigned char)o->d88, (short)(BITTEN_OBJECT->s70 + 0x10));
    BITTEN_OBJECT->p40[1] = o->h->p.whole + r;
    pl = BITTEN_OBJECT;
    r = FUN_8001fdac((unsigned char)o->d88, (short)(pl->s70 + 0x10));
    pl = BITTEN_OBJECT;
    pl->s16 = o->y.p.whole + r;
    pl->d8c = (o->d88 - 0xc0) & 0xff;
}
