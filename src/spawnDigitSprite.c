// FUNC 80121a5c 132 X000
// MATCHING 80121a5c 132
#include "TOBJ.H"
extern TObj *ObjAlloc(void);

/* Creates a digit that floats at a position. */
TObj *spawnDigitSprite(unsigned char a, int x, int y, int z)
{
    TObj *p = ObjAlloc();

    if (p) {
        p->b0c = a;
        p->active = 1;
        p->type = 0x44;
        p->a.raw = x << 16;
        p->y.raw = y << 16;
        p->b.raw = z << 16;
    }
    return p;
}
